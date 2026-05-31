$env:IDF_PATH = "D:\espidf"
$env:IDF_TOOLS_PATH = "D:\Espressif"
$env:IDF_PYTHON_ENV_PATH = "D:\Espressif\python_env\idf5.5_py3.11_env"
$env:ESP_ROM_ELF_DIR = "D:\Espressif\tools\esp-rom-elfs\20241011"
$env:PATH = "D:\Espressif\python_env\idf5.5_py3.11_env\Scripts;D:\espidf\tools;D:\Espressif\tools\cmake\3.30.2\bin;D:\Espressif\tools\ninja\1.12.1;D:\Espressif\tools\xtensa-esp-elf\esp-14.2.0_20241119\xtensa-esp-elf\bin;D:\Espressif\tools\riscv32-esp-elf\esp-14.2.0_20241119\riscv32-esp-elf\bin;C:\Windows\system32;C:\Windows;C:\Windows\System32\Wbem;C:\Windows\System32\WindowsPowerShell\v1.0"

$msysKeys = @('MSYSTEM','MINGW_PREFIX','MINGW_PACKAGE_PREFIX','MINGW_CHOST','MSYSTEM_CARCH','MSYSTEM_CHOST','MSYSTEM_PREFIX','MSYS_ENV_ID','MSYS_PS1','MSYS_TIP','PYTHONUSERSITE')
foreach ($key in $msysKeys) {
    [System.Environment]::SetEnvironmentVariable($key, $null, 'Process')
}

Set-Location "C:\Users\lucifer\Desktop\esp32s3_cam_260531"
$python = "D:\Espressif\python_env\idf5.5_py3.11_env\Scripts\python.exe"
$idfPy = "D:\espidf\tools\idf.py"

& $python $idfPy -p COM40 monitor 2>&1