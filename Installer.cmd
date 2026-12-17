@echo off
setlocal
set "SH2_EXPLORER_GAME=D:\Games\Silent.Hill.2.Director.Cut"
if not "%~1"=="" set "SH2_EXPLORER_GAME=%~1"
"%SystemRoot%\System32\WindowsPowerShell\v1.0\powershell.exe" -NoLogo -NoProfile -ExecutionPolicy Bypass -File "%~dp0Installer.ps1" -GameDir "%SH2_EXPLORER_GAME%"
set "installResult=%errorlevel%"
if "%~1"=="" pause
exit /b %installResult%
