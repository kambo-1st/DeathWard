@echo off
setlocal
rem Put this launcher beside Play Canyon.cmd in the matching review build.
set "bin=%~dp0cmake\Release"
if not exist "%bin%\deathward.exe" exit /b 1
set "source=%~dp0canyon-play-air\wind.save"
if not exist "%source%" exit /b 1
set /a tries=0 >nul
:reserve
set /a tries+=1 >nul
if %tries% GTR 10 exit /b 1
set "session=%~dp0review-dust-%RANDOM%-%RANDOM%"
mkdir "%session%" 2>nul || goto reserve
set "save=%session%\campaign.save"
copy /b "%source%" "%save%" >nul || exit /b 1
start "" /D "%bin%" "%bin%\deathward.exe" --canyon-expedition --short-dev --save "%save%"
