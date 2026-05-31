import subprocess, sys

# Try to reset ESP32-S3 via esptool
result = subprocess.run([
    'D:\\Espressif\\python_env\\idf5.5_py3.11_env\\Scripts\\python.exe',
    '-m', 'esptool',
    '--chip', 'esp32s3',
    '--port', 'COM40',
    '--before', 'default_reset',
    '--after', 'hard_reset',
    'chip_erase'
], capture_output=True, text=True, timeout=30)

print('STDOUT:', result.stdout)
print('STDERR:', result.stderr)
print('Return code:', result.returncode)