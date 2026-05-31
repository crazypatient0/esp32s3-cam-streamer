$ErrorActionPreference = "Continue"
$env:IDF_PATH = "D:\espidf"
$env:IDF_TOOLS_PATH = "D:\Espressif"
$env:IDF_PYTHON_ENV_PATH = "D:\Espressif\python_env\idf5.5_py3.11_env"
$env:PYTHONPATH = "D:\espidf\tools"
$env:PATH = "D:\espidf\tools;D:\Espressif\tools\cmake\3.30.2\bin;D:\Espressif\tools\ninja\1.12.1;D:\Espressif\tools\xtensa-esp-elf\esp-14.2.0_20241119\xtensa-esp-elf\bin;D:\Espressif\python_env\idf5.5_py3.11_env\Scripts;C:\Windows\system32;C:\Windows;C:\Windows\System32\Wbem;C:\Windows\System32\WindowsPowerShell\v1.0"

Set-Location "C:\Users\lucifer\Desktop\esp32s3_cam_260531"

$python = "D:\Espressif\python_env\idf5.5_py3.11_env\Scripts\python.exe"
$idfPy = "D:\espidf\tools\idf.py"

Write-Host "[BUILD] Building esp32s3_cam..." -ForegroundColor Yellow
& $python $idfPy build 2>&1 | Select-Object -Last 25
$rc = $LASTEXITCODE
if ($rc -ne 0) {
    Write-Host "BUILD FAILED: $rc" -ForegroundColor Red
    exit $rc
}
Write-Host "BUILD OK" -ForegroundColor Green
