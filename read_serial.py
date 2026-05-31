import serial, time, sys, os, ctypes

# Try to open port with exclusive access
for attempt in range(3):
    try:
        port = serial.Serial('COM40', 115200, timeout=30)
        print('Connected to COM40')
        break
    except PermissionError:
        print(f'COM40 in use, attempt {attempt+1}/3, waiting...')
        time.sleep(2)
else:
    print('Failed to open COM40 after 3 attempts')
    sys.exit(1)

time.sleep(3)  # wait for ESP boot

start = time.time()
while time.time() - start < 20:
    if port.in_waiting > 0:
        data = port.read(port.in_waiting)
        text = data.decode('utf-8', errors='replace')
        print(text)
    time.sleep(0.2)

port.close()
print('--- Done ---')