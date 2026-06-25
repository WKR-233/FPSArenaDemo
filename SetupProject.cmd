@echo off
setlocal

cd /d "%~dp0"

powershell -ExecutionPolicy Bypass -File ".\Tools\CopyFirstPersonTemplate.ps1"
if errorlevel 1 goto :error

powershell -ExecutionPolicy Bypass -File ".\Tools\BuildEditor.ps1"
if errorlevel 1 goto :error

powershell -ExecutionPolicy Bypass -File ".\Tools\OpenEditor.ps1"
if errorlevel 1 goto :error

echo.
echo FPSArenaDemo setup finished.
exit /b 0

:error
echo.
echo Setup failed. Check the error above.
exit /b 1
