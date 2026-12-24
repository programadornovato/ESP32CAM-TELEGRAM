@echo off
rem =====================================================================
rem  compilar.bat : compila el firmware y deja firmware\firmware.bin
rem  (un solo archivo para grabar en 0x0 con https://esptool.spacehuhn.com)
rem
rem  Usa el arduino-cli que trae el Arduino IDE 2 y un core ESP32 3.3.13
rem  instalado aparte en C:\xz\esp32cam (no toca la configuracion de tu IDE).
rem =====================================================================
setlocal
set "ROOT=%~dp0"
set "CLI=%LOCALAPPDATA%\Programs\Arduino IDE\resources\app\lib\backend\resources\arduino-cli.exe"
set "CFG=C:\xz\esp32cam\arduino-cli.yaml"
set "FQBN=esp32:esp32:esp32cam:PartitionScheme=huge_app,CPUFreq=240,FlashMode=qio,FlashFreq=80"
set "BUILD=C:\xz\esp32cam\build"
set "OUT=%ROOT%firmware"

if not exist "%CLI%" (
    echo [ERROR] No encuentro arduino-cli. Instala el Arduino IDE 2.
    exit /b 1
)
if not exist "%CFG%" (
    echo Preparando arduino-cli en C:\xz\esp32cam ...
    mkdir "C:\xz\esp32cam" 2>nul
    > "%CFG%" echo board_manager:
    >>"%CFG%" echo   additional_urls:
    >>"%CFG%" echo     - https://espressif.github.io/arduino-esp32/package_esp32_index.json
    >>"%CFG%" echo directories:
    >>"%CFG%" echo   data: C:/xz/esp32cam/data
    >>"%CFG%" echo   downloads: C:/xz/esp32cam/downloads
    >>"%CFG%" echo   user: C:/xz/esp32cam/user
)
"%CLI%" --config-file "%CFG%" core list | findstr /C:"esp32:esp32" >nul
if errorlevel 1 (
    echo Instalando el core ESP32 3.3.13 (solo la primera vez, unos minutos^)...
    "%CLI%" --config-file "%CFG%" core update-index || exit /b 1
    "%CLI%" --config-file "%CFG%" core install esp32:esp32@3.3.13 || exit /b 1
)

echo Compilando...
"%CLI%" --config-file "%CFG%" compile --fqbn %FQBN% --build-path "%BUILD%" --warnings default "%ROOT%fuente\ESP32CAM_TELEGRAM"
if errorlevel 1 (
    echo [ERROR] La compilacion fallo.
    exit /b 1
)

if not exist "%OUT%" mkdir "%OUT%"
copy /Y "%BUILD%\ESP32CAM_TELEGRAM.ino.merged.bin" "%OUT%\firmware.bin" >nul || exit /b 1
echo.
echo Listo: %OUT%\firmware.bin  (grabar en 0x0)
endlocal
exit /b 0
