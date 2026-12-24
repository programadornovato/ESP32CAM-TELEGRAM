@echo off
rem monitor.bat : abre el monitor serie a 115200 (salir con Ctrl+C)
rem Uso: monitor.bat COM5   (si no pones el puerto, te lo pregunta)
setlocal
set "CLI=%LOCALAPPDATA%\Programs\Arduino IDE\resources\app\lib\backend\resources\arduino-cli.exe"
set "PORT=%~1"
if "%PORT%"=="" (
    "%CLI%" board list
    set /p PORT=Escribe el puerto ^(ejemplo COM5^): 
)
"%CLI%" monitor -p %PORT% -c baudrate=115200
endlocal
