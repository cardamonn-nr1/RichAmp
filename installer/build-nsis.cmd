@echo off
setlocal EnableDelayedExpansion
cd /d "%~dp0"
if not exist Maintenance.exe (
  echo Missing prebuilt Maintenance.exe. Rebuild the helper using build.py on Linux.
  exit /b 1
)
where makensis.exe >nul 2>nul
if not errorlevel 1 (
  makensis.exe /WX setup.nsi
  exit /b !errorlevel!
)
if exist "%ProgramFiles(x86)%\NSIS\makensis.exe" (
  "%ProgramFiles(x86)%\NSIS\makensis.exe" /WX setup.nsi
  exit /b !errorlevel!
)
if exist "%ProgramFiles%\NSIS\makensis.exe" (
  "%ProgramFiles%\NSIS\makensis.exe" /WX setup.nsi
  exit /b !errorlevel!
)
echo NSIS not found. Install NSIS 3.11 or newer.
exit /b 1
