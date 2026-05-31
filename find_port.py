import subprocess

# Find process using COM40
result = subprocess.run(['netstat', '-ano'], capture_output=True, text=True)
for line in result.stdout.split('\n'):
    if 'COM40' in line or '40:TCP' in line.upper():
        print(line)

# Also search for ESP-related processes
result2 = subprocess.run(['tasklist'], capture_output=True, text=True)
for line in result2.stdout.split('\n'):
    if 'python' in line.lower() or 'idf' in line.lower() or 'esptool' in line.lower():
        print(line)