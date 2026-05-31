$ErrorActionPreference = "Continue"

# Unset ALL MSYS/MINGW variables (key trick to avoid MSYS check)
$msysKeys = @('MSYSTEM','MINGW_PREFIX','MINGW_PACKAGE_PREFIX','MINGW_CHOST',
              'MSYSTEM_CARCH','MSYSTEM_CHOST','MSYSTEM_PREFIX',
              'MSYS_ENV_ID','MSYS_PS1','MSYS_TIP',
              'PYTHONUSERSITE')
foreach ($key in $msysKeys) {
    [System.Environment]::SetEnvironmentVariable($key, $null, 'Process')
}

$env:IDF_PATH = "D:\espidf"
$env:IDF_TOOLS_PATH = "D:\Espressif"
$env:IDF_PYTHON_ENV_PATH = "D:\Espressif\python_env\idf5.5_py3.11_env"
$env:PYTHONPATH = "D:\espidf\tools"
$env:ESP_ROM_ELF_DIR = "D:\Espressif\tools\esp-rom-elfs\20241011"

# Full toolchain PATH - Xtensa for ESP32-S3
$env:PATH = (
    "D:\espidf\tools;" +
    "D:\Espressif\tools\cmake\3.30.2\bin;" +
    "D:\Espressif\tools\ninja\1.12.1;" +
    "D:\Espressif\tools\riscv32-esp-elf\esp-14.2.0_20241119\riscv32-esp-elf\bin;" +
    "D:\Espressif\tools\xtensa-esp-elf\esp-14.2.0_20241119\xtensa-esp-elf\bin;" +
    "D:\Espressif\tools\idf-git\2.44.0\cmd;" +
    "D:\Espressif\python_env\idf5.5_py3.11_env\Scripts;" +
    "C:\Windows\system32;C:\Windows;C:\Windows\System32\Wbem;C:\Windows\System32\WindowsPowerShell\v1.0"
)

Set-Location "C:\Users\lucifer\Desktop\esp32s3_cam_260531"

$python = "D:\Espressif\python_env\idf5.5_py3.11_env\Scripts\python.exe"
$idfPy = "D:\espidf\tools\idf.py"

Write-Host "=== ESP32-S3 OV5640 Camera Build & Flash ===" -ForegroundColor Cyan

# Detect ESP32-S3 on COM port (CH343 USB Serial on COM38)
$pythonScript = @"
import serial.tools.list_ports
ports = list(serial.tools.list_ports.comports())
for p in ports:
    if 'CH343' in p.description or '303A' in p.hwid:
        print(p.device)
"@

$port = $null
try {
    $portOutput = & $python -c $pythonScript 2>$null
    $port = ($portOutput -split "`n") | Where-Object { $_ -match 'COM\d+' } | Select-Object -First 1
} catch {}

if (-not $port) {
    $port = "COM38"
}

Write-Host "Using port: $port"
Write-Host ""

# Step 1: Full clean
Write-Host "[1/4] Full clean..." -ForegroundColor Yellow
& $python $idfPy fullclean 2>&1 | Select-Object -Last 2

# Step 2: Set target esp32s3
Write-Host ""
Write-Host "[2/4] Setting target to esp32s3..." -ForegroundColor Yellow
& $python $idfPy set-target esp32s3 2>&1 | Select-Object -Last 3

# Step 3: Build
Write-Host ""
Write-Host "[3/4] Building..." -ForegroundColor Yellow
& $python $idfPy build 2>&1 | Select-Object -Last 30
$rc = $LASTEXITCODE
if ($rc -ne 0) {
    Write-Host "BUILD FAILED: exit $rc" -ForegroundColor Red
    exit $rc
}
Write-Host "BUILD OK" -ForegroundColor Green

# Step 4: Flash
Write-Host ""
Write-Host "[4/4] Flashing to $port..." -ForegroundColor Yellow
& $python $idfPy -p $port flash 2>&1 | Select-Object -Last 30
$rc2 = $LASTEXITCODE
if ($rc2 -ne 0) {
    Write-Host "FLASH FAILED: exit $rc2" -ForegroundColor Red
    exit $rc2
}
Write-Host "FLASH OK" -ForegroundColor Green

# Done - no monitor auto-open (user handles serial monitor themselves)
Write-Host ""
Write-Host "Done. Use 'idf.py -p $port monitor' to view serial output." -ForegroundColor Cyan
