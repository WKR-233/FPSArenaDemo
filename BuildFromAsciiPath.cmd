@echo off
setlocal

cd /d "%~dp0"

powershell -ExecutionPolicy Bypass -File ".\Tools\CopyToAsciiPath.ps1" -DestinationRoot "D:\FPSArenaDemo"
if errorlevel 1 goto :error

cd /d "D:\FPSArenaDemo"

powershell -ExecutionPolicy Bypass -File ".\Tools\CopyFirstPersonTemplate.ps1"
if errorlevel 1 goto :error

powershell -ExecutionPolicy Bypass -File ".\Tools\BuildEditor.ps1"
if errorlevel 1 goto :error

powershell -ExecutionPolicy Bypass -File ".\Tools\OpenEditor.ps1"
if errorlevel 1 goto :error

echo.
echo FPSArenaDemo setup finished at D:\FPSArenaDemo.
exit /b 0

:error
echo.
echo ASCII path setup failed. Check the error above.
exit /b 1
