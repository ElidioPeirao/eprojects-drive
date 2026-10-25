@echo off

powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0ferramentas\preparar_envio.ps1" %*

pause

