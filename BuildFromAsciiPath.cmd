@echo off
setlocal

cd /d "%~dp0"

if /I "%CD%"=="D:\TPSArenaDemo" goto :build

powershell -ExecutionPolicy Bypass -File ".\Tools\CopyToAsciiPath.ps1" -DestinationRoot "D:\TPSArenaDemo"
if errorlevel 1 goto :error

:build
cd /d "D:\TPSArenaDemo"

powershell -ExecutionPolicy Bypass -File ".\Tools\BuildEditor.ps1"
if errorlevel 1 goto :error

powershell -ExecutionPolicy Bypass -File ".\Tools\OpenEditor.ps1"
if errorlevel 1 goto :error

echo.
echo TPSArenaDemo setup finished at D:\TPSArenaDemo.
exit /b 0

:error
echo.
echo ASCII path setup failed. Check the error above.
exit /b 1
