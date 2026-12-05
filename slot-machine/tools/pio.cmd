@echo off
rem Chay PlatformIO tu venv rieng trong thu muc goc project.
setlocal
cd /d "%~dp0.."
set "PIO=%LOCALAPPDATA%\slot-machine\pio-venv\Scripts\pio.exe"
if not exist "%PIO%" (
  echo [!] PlatformIO chua duoc cai. Chay: py -3.12 tools\setup_pio.py
  exit /b 1
)
"%PIO%" %*
