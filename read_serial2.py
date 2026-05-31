import serial
import time

try:
    port = serial.Serial('COM38', 115200, timeout=1)
    print("Connected to COM38 at 115200 baud")
    
    # Wait for data
    start = time.time()
    lines = []
    while time.time() - start < 30:
        try:
            line = port.readline()
            if line:
                decoded = line.decode('utf-8', errors='replace')
                print(repr(decoded))
                lines.append(decoded)
        except Exception as e:
            print(f"Read error: {e}")
            break
    
    port.close()
    print(f"\nTotal lines: {len(lines)}")
except Exception as e:
    print(f"Error: {e}")
