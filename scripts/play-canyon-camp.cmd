@echo off
setlocal
rem Copy the recorded entrance before opening it in the matching game.
set "bin=%~dp0cmake\Release"
set "source=%~dp0canyon-play-camp\camp.save"
if not exist "%bin%\deathward.exe" exit /b 1
if not exist "%source%" exit /b 1
set "audio="
if /i "%~1"=="--mute" set "audio=--mute"
set /a tries=0 >nul
:reserve
set /a tries+=1 >nul
if %tries% GTR 10 exit /b 1
set "session=%~dp0review-camp-%RANDOM%-%RANDOM%"
mkdir "%session%" 2>nul || goto reserve
set "save=%session%\campaign.save"
copy /b "%source%" "%save%" >nul || exit /b 1
start "" /D "%bin%" "%bin%\deathward.exe" --canyon-expedition --short-dev --save "%save%" %audio%
