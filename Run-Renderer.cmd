@echo off
setlocal
cd /d "%~dp0"
if not exist "build\clion-release\renderer_lab.exe" (
    powershell -NoProfile -ExecutionPolicy Bypass -File "tools\build.ps1"
    if errorlevel 1 (
        pause
        exit /b 1
    )
)
"build\clion-release\renderer_lab.exe"
if errorlevel 1 pause
