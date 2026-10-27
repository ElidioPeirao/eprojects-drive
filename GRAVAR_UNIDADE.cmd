@echo off
setlocal
set "DRIVE_PORT=COM6"
if not "%~1"=="" set "DRIVE_PORT=%~1"
echo EPROJECTS DRIVE 1.0.19
echo Feche Upload e Monitor Serial antes de continuar.
echo Porta: %DRIVE_PORT%
pause
"D:\EPROJECTS_Bluetooth_ESP32\RESTO\ferramentas\cli\arduino-cli.exe" --config-file "%~dp0ferramentas\arduino-cli.yaml" upload --fqbn "esp32:esp32:esp32:PartitionScheme=huge_app" --port "%DRIVE_PORT%" --input-dir "%~dp0instalacao\principal" "%~dp0firmware\NextionBluetooth"
if errorlevel 1 (
 echo Falha na gravacao. Consulte a mensagem acima.
) else (
 echo Firmware 1.0.19 enviado. Mantenha a IHM 1.0.14 ja instalada; nao precisa reenviar o display.
)
pause
