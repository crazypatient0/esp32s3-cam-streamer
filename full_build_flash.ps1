$ErrorActionPreference = "Continue"
$env:IDF_PATH = "D:\espidf"
$env:IDF_TOOLS_PATH = "D:\Espressif"
$env:IDF_PYTHON_ENV_PATH = "D:\Espressif\python_env\idf5.5_py3.11_env"
$env:PYTHONPATH = "D:\espidf\tools"
$env:PATH = "D:\espidf\tools;D:\Espressif\tools\cmake\3.30.2\bin;D:\Espressif\tools\ninja\1.12.1;D:\Espressif\tools\xtensa-esp-elf\esp-14.2.0_20241119\xtensa-esp-elf\bin;D:\Espressif\python_env\idf5.5_py3.11_env\Scripts;C:\Windows\system32;C:\Windows;C:\Windows\System32\Wbem;C:\Windows\System32\WindowsPowerShell\v1.0"
$msysKeys = @('MSYSTEM','MINGW_PREFIX','MINGW_PACKAGE_PREFIX','MINGW_CHOST',
              'MSYSTEM_CARCH','MSYSTEM_CHOST','MSYSTEM_PREFIX',
              'MSYS_ENV_ID','MSYS_PSYNTAX','MSYS_TIP',
              'PYTHONUSERSITE','MSYS_NO_CODEPAGE')
foreach ($key in $msysKeys) {
    [System.Environment]::SetEnvironmentVariable($key, $null, 'Process')
}

Set-Location "C:\Users\lucifer\Desktop\esp32s3_cam_260531"

$python = "D:\Espressif\python_env\idf5.5_py3.11_env\Scripts\python.exe"
$idfPy = "D:\espidf\tools\idf.py"
$port = "COM4"

# Full clean and set target first
Write-Host "[1/4] Full clean..." -ForegroundColor Yellow
& $python $idfPy fullclean 2>&1 | Select-Object -Last 3

Write-Host "[2/4] Set target esp32s3..." -ForegroundColor Yellow
& $python $idfPy set-target esp32s3 2>&1 | Select-Object -Last 5

Write-Host "[3/4] Building..." -ForegroundColor Yellow
& $python $idfPy build 2>&1 | Select-Object -Last 25
$rc = $LASTEXITCODE
if ($rc -ne 0) {
    Write-Host "BUILD FAILED: $rc" -ForegroundColor Red
    exit $rc
}
Write-Host "BUILD OK" -ForegroundColor Green

Write-Host "[4/4] Flashing to $port..." -ForegroundColor Yellow
& $python $idfPy -p $port flash 2>&1 | Select-Object -Last 20
$rc2 = $LASTEXITCODE
if ($rc2 -ne 0) {
    Write-Host "FLASH FAILED: $rc2" -ForegroundColor Red
    exit $rc2
}
Write-Host "FLASH OK" -ForegroundColor Green
