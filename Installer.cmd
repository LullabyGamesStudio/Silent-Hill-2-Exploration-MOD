@echo off
setlocal
set "SH2_EXPLORATION_TARGET=%~1"
"%SystemRoot%\System32\WindowsPowerShell\v1.0\powershell.exe" -STA -NoLogo -NoProfile -ExecutionPolicy Bypass -File "%~dp0Installer.ps1"
set "installResult=%errorlevel%"
if not "%installResult%"=="0" if "%~1"=="" pause
exit /b %installResult%
