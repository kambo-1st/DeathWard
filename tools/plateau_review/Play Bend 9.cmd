@echo off
setlocal EnableExtensions
set "root=%~dp0"
cd /d "%root%" || goto fail
if /I "%~1"=="--linux" goto linux
if not exist "Windows\Release\deathward.exe" goto fail
if not exist "Windows\Corner\campaign.save" goto fail
if /I "%~1"=="--check" exit /b 0
set "run=%root%Sessions\bend-%RANDOM%-%RANDOM%"
mkdir "%run%" || goto fail
xcopy "%root%Windows\Corner\*" "%run%\" /E /I /Q /Y >nul || goto fail
set "audio="
if /I "%~1"=="--mute" set "audio=--mute"
cd /d "%root%Windows\Release" || goto fail
deathward.exe --short-dev --canyon-expedition --dev-map --seed 9 --save "%run%\campaign.save" %audio%
if errorlevel 1 goto fail
exit /b 0
:linux
wsl.exe -d Ubuntu --exec /bin/bash /mnt/e/Roughshod/canyon-transfer/plateau-join-28/Linux/play.sh Integrated 9 bend %2
if errorlevel 1 goto fail
exit /b 0
:fail
echo The road review could not start.
if /I not "%~1"=="--check" pause
exit /b 1
