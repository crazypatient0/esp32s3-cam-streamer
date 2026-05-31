#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"
#include "esp_log.h"
#include "esp_wifi.h"
#include "esp_event.h"
#include "esp_netif.h"
#include "esp_netif_types.h"
#include "nvs_flash.h"
#include "esp_camera.h"

// ================== WiFi Config ==================
#define WIFI_SSID     "1905"
#define WIFI_PASS     "65732978"

// ================== Camera Pins (ESP32-S3 WROOM) ==================
#define CAM_PIN_PWDN  -1
#define CAM_PIN_RESET  -1
#define CAM_PIN_XCLK   15
#define CAM_PIN_SIOD    4
#define CAM_PIN_SIOC    5
#define CAM_PIN_D7      16
#define CAM_PIN_D6      17
#define CAM_PIN_D5      18
#define CAM_PIN_D4      12
#define CAM_PIN_D3      10
#define CAM_PIN_D2       8
#define CAM_PIN_D1       9
#define CAM_PIN_D0      11
#define CAM_PIN_VSYNC    6
#define CAM_PIN_HREF     7
#define CAM_PIN_PCLK    13

// ================== HTTP Server ==================
#define HTTP_PORT      80
#define JPEG_BUF_SIZE  65536

static const char *TAG = "espcam";
static SemaphoreHandle_t s_semph_get_ip = NULL;
static char s_bssid_str[18] = {0};
static char s_ip_str[32] = {0};
static int s_server_sock = -1;

// ================== WiFi Event Handler ==================
static void handler(void *arg, esp_event_base_t event_base, int32_t event_id, void *event_data)
{
    if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_CONNECTED) {
        wifi_event_sta_connected_t *ev = (wifi_event_sta_connected_t *)event_data;
        snprintf(s_bssid_str, sizeof(s_bssid_str), "%02x:%02x:%02x:%02x:%02x:%02x",
                 ev->bssid[0], ev->bssid[1], ev->bssid[2],
                 ev->bssid[3], ev->bssid[4], ev->bssid[5]);
        printf("[WIFI] connected BSSID=%s ch=%d\n", s_bssid_str, ev->channel);
    } else if (event_base == IP_EVENT && event_id == IP_EVENT_STA_GOT_IP) {
        ip_event_got_ip_t *ev = (ip_event_got_ip_t *)event_data;
        snprintf(s_ip_str, sizeof(s_ip_str), IPSTR, IP2STR(&ev->ip_info.ip));
        printf("[IP] %s gw " IPSTR "\n", s_ip_str, IP2STR(&ev->ip_info.gw));
        if (s_semph_get_ip) xSemaphoreGive(s_semph_get_ip);
    } else if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_DISCONNECTED) {
        printf("[WIFI] disconnected, reconnecting...\n");
        esp_wifi_connect();
    }
}

// ================== Camera Init ==================
static esp_err_t camera_init(void)
{
    camera_config_t cfg = {
        .pin_pwdn     = CAM_PIN_PWDN,
        .pin_reset    = CAM_PIN_RESET,
        .pin_xclk     = CAM_PIN_XCLK,
        .pin_sccb_sda = CAM_PIN_SIOD,
        .pin_sccb_scl = CAM_PIN_SIOC,
        .pin_d7       = CAM_PIN_D7,
        .pin_d6       = CAM_PIN_D6,
        .pin_d5       = CAM_PIN_D5,
        .pin_d4       = CAM_PIN_D4,
        .pin_d3       = CAM_PIN_D3,
        .pin_d2       = CAM_PIN_D2,
        .pin_d1       = CAM_PIN_D1,
        .pin_d0       = CAM_PIN_D0,
        .pin_vsync    = CAM_PIN_VSYNC,
        .pin_href     = CAM_PIN_HREF,
        .pin_pclk     = CAM_PIN_PCLK,
        .xclk_freq_hz = 20000000,
        .ledc_timer   = LEDC_TIMER_0,
        .ledc_channel = LEDC_CHANNEL_0,
        .pixel_format = PIXFORMAT_JPEG,
        .frame_size   = FRAMESIZE_VGA,  // 640x480 — safe for internal RAM
        .jpeg_quality = 12,
        .fb_count     = 1,
        .fb_location  = CAMERA_FB_IN_DRAM,
        .grab_mode    = CAMERA_GRAB_WHEN_EMPTY,
    };

    esp_err_t err = esp_camera_init(&cfg);
    if (err != ESP_OK) {
        printf("[CAM] init failed: %d\n", err);
        return err;
    }

    // Configure sensor
    sensor_t *s = esp_camera_sensor_get();
    if (s) {
        s->set_brightness(s, 0);    // -2 to 2
        s->set_contrast(s, 0);       // -2 to 2
        s->set_saturation(s, 0);    // -2 to 2
        s->set_whitebal(s, 1);       // 0 or 1
        s->set_awb_gain(s, 1);       // 0 or 1
        s->set_wb_mode(s, 0);        // 0-4
        s->set_exposure_ctrl(s, 1);  // 0 or 1
        s->set_aec2(s, 0);           // 0 or 1
        s->set_ae_level(s, 0);       // -2 to 2
        s->set_aec_value(s, 300);     // 0-1200
        s->set_gain_ctrl(s, 0);       // 0 or 1
        s->set_agc_gain(s, 0);        // 0-30
        s->set_gainceiling(s, (gainceiling_t)0);  // 0-6
        s->set_bpc(s, 0);             // 0 or 1
        s->set_wpc(s, 1);             // 0 or 1
        s->set_raw_gma(s, 1);         // 0 or 1
        s->set_lenc(s, 1);            // 0 or 1
        s->set_hmirror(s, 0);         // 0 or 1
        s->set_vflip(s, 0);           // 0 or 1
        s->set_dcw(s, 1);             // 0 or 1
        s->set_colorbar(s, 0);        // 0 or 1
    }

    printf("[CAM] init OK\n");
    return ESP_OK;
}

// ================== HTTP Stream ==================
static void send_jpeg(int client_sock, camera_fb_t *fb)
{
    char header[256];
    int header_len = snprintf(header, sizeof(header),
        "HTTP/1.1 200 OK\r\n"
        "Content-Type: image/jpeg\r\n"
        "Content-Length: %d\r\n"
        "Access-Control-Allow-Origin: *\r\n"
        "Cache-Control: no-cache, no-store\r\n"
        "\r\n",
        fb->len);

    send(client_sock, header, header_len, 0);
    int sent = 0;
    while (sent < fb->len) {
        int n = send(client_sock, fb->buf + sent, fb->len - sent, 0);
        if (n <= 0) return;
        sent += n;
    }
}

static void send_html(int client_sock)
{
    const char *html =
        "HTTP/1.1 200 OK\r\nContent-Type: text/html\r\n\r\n"
        "<html><head><title>ESP32-CAM</title></head><body>"
        "<h1>ESP32-S3 Camera</h1>"
        "<img src=\"/cam.jpg\" style=\"max-width:100%%;\"/>"
        "<p><a href=\"/cam.jpg\">Refresh JPEG</a></p>"
        "</body></html>";
    send(client_sock, html, strlen(html), 0);
}

static void http_server_task(void *pvParameters)
{
    char rxbuf[1024];

    while (1) {
        if (s_server_sock < 0) {
            vTaskDelay(pdMS_TO_TICKS(500));
            continue;
        }

        struct sockaddr_in cli_addr;
        socklen_t clilen = sizeof(cli_addr);
        int client_sock = accept(s_server_sock, (struct sockaddr *)&cli_addr, &clilen);
        if (client_sock < 0) {
            vTaskDelay(pdMS_TO_TICKS(100));
            continue;
        }

        // Read HTTP request
        int n = recv(client_sock, rxbuf, sizeof(rxbuf) - 1, 0);
        if (n > 0) {
            rxbuf[n] = 0;

            if (strstr(rxbuf, "GET /cam.jpg") || strstr(rxbuf, "GET /jpg")) {
                camera_fb_t *fb = esp_camera_fb_get();
                if (fb && fb->len > 0) {
                    send_jpeg(client_sock, fb);
                    esp_camera_fb_return(fb);
                }
            } else if (strstr(rxbuf, "GET /jpgstream")) {
                // MJPEG streaming
                int streaming = 1;
                while (streaming) {
                    camera_fb_t *fb = esp_camera_fb_get();
                    if (fb && fb->len > 0) {
                        char part_header[64];
                        int hl = snprintf(part_header, sizeof(part_header),
                            "--frame\r\nContent-Type: image/jpeg\r\nContent-Length: %d\r\n\r\n",
                            fb->len);
                        send(client_sock, part_header, hl, 0);
                        send(client_sock, fb->buf, fb->len, 0);
                        send(client_sock, "\r\n", 2, 0);
                        esp_camera_fb_return(fb);
                    }
                    vTaskDelay(pdMS_TO_TICKS(50));
                }
            } else {
                send_html(client_sock);
            }
        }

        shutdown(client_sock, SHUT_RDWR);
        close(client_sock);
    }
}

static void start_http_server(void)
{
    struct sockaddr_in serv_addr;
    s_server_sock = socket(AF_INET, SOCK_STREAM, 0);
    if (s_server_sock < 0) {
        printf("[HTTP] socket failed\n");
        return;
    }

    int opt = 1;
    setsockopt(s_server_sock, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    memset(&serv_addr, 0, sizeof(serv_addr));
    serv_addr.sin_family = AF_INET;
    serv_addr.sin_addr.s_addr = INADDR_ANY;
    serv_addr.sin_port = htons(HTTP_PORT);

    if (bind(s_server_sock, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) < 0) {
        printf("[HTTP] bind failed\n");
        close(s_server_sock);
        s_server_sock = -1;
        return;
    }

    if (listen(s_server_sock, 5) < 0) {
        printf("[HTTP] listen failed\n");
        close(s_server_sock);
        s_server_sock = -1;
        return;
    }

    printf("[HTTP] listening on port %d\n", HTTP_PORT);
    xTaskCreate(&http_server_task, "http", 8192, NULL, 4, NULL);
}

// ================== WiFi Connect ==================
static int wifi_connect(void)
{
    wifi_scan_config_t sc = { 0 };
    sc.show_hidden = 0;

    printf("[SCAN] scanning for %s...\n", WIFI_SSID);
    esp_err_t err = esp_wifi_scan_start(&sc, true);
    if (err != ESP_OK) {
        printf("[SCAN] error: %d\n", err);
        return -1;
    }

    uint16_t n = 20;
    static wifi_ap_record_t ap[20];
    memset(ap, 0, sizeof(ap));
    esp_wifi_scan_get_ap_records(&n, ap);

    int best = -1;
    int8_t best_rssi = -100;
    printf("[SCAN] found %d APs:\n", n);
    for (int i = 0; i < n; i++) {
        printf("  %2d: %-32s rssi:%3d ch:%2d BSSID=%02x:%02x:%02x:%02x:%02x:%02x\n",
               i, ap[i].ssid, ap[i].rssi, ap[i].primary,
               ap[i].bssid[0], ap[i].bssid[1], ap[i].bssid[2],
               ap[i].bssid[3], ap[i].bssid[4], ap[i].bssid[5]);
        if (strcmp((char *)ap[i].ssid, WIFI_SSID) == 0 && ap[i].rssi > best_rssi) {
            best_rssi = ap[i].rssi;
            best = i;
        }
    }

    if (best < 0) {
        printf("[SCAN] no %s found!\n", WIFI_SSID);
        return -1;
    }

    printf("[SCAN] best: idx=%d rssi=%d BSSID=%02x:%02x:%02x:%02x:%02x:%02x ch=%d\n",
           best, ap[best].rssi,
           ap[best].bssid[0], ap[best].bssid[1], ap[best].bssid[2],
           ap[best].bssid[3], ap[best].bssid[4], ap[best].bssid[5],
           ap[best].primary);

    wifi_config_t cfg = { 0 };
    strncpy((char *)cfg.sta.ssid, WIFI_SSID, sizeof(cfg.sta.ssid) - 1);
    strncpy((char *)cfg.sta.password, WIFI_PASS, sizeof(cfg.sta.password) - 1);
    cfg.sta.bssid_set = 0;
    cfg.sta.threshold.authmode = WIFI_AUTH_WPA2_PSK;
    cfg.sta.pmf_cfg.capable = true;
    cfg.sta.pmf_cfg.required = false;

    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &cfg));
    ESP_ERROR_CHECK(esp_wifi_connect());

    if (xSemaphoreTake(s_semph_get_ip, pdMS_TO_TICKS(15000)) == pdTRUE) {
        printf("[WIFI] SUCCESS! BSSID=%s IP=%s\n", s_bssid_str, s_ip_str);
        return 0;
    } else {
        printf("[WIFI] TIMEOUT\n");
        return -1;
    }
}

static void wifi_init_sta(void)
{
    ESP_ERROR_CHECK(nvs_flash_init());
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    esp_netif_create_default_wifi_sta();

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_start());

    ESP_ERROR_CHECK(esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID, &handler, NULL));
    ESP_ERROR_CHECK(esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP, &handler, NULL));
}

// ================== Main ==================
void app_main(void)
{
    printf("\n[BOOT] ESP32-S3 Camera Streamer\n");

    // Init camera first
    if (camera_init() != ESP_OK) {
        printf("[BOOT] camera init FAILED, halting\n");
        while (1) vTaskDelay(pdMS_TO_TICKS(1000));
    }

    // Init WiFi
    s_semph_get_ip = xSemaphoreCreateBinary();
    wifi_init_sta();

    if (wifi_connect() == 0) {
        printf("[BOOT] WiFi up! IP=%s\n", s_ip_str);
        start_http_server();
        printf("[BOOT] Stream ready: http://%s/cam.jpg\n", s_ip_str);
    } else {
        printf("[BOOT] WiFi FAILED\n");
    }

    while (1) {
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}
