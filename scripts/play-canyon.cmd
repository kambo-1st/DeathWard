@echo off
setlocal
set "bin=%~dp0cmake\Release"
if not exist "%bin%\deathward.exe" exit /b 1
rem Keep the game independent of a calling terminal that stops reading its output.
start "" /B /D "%bin%" "%bin%\deathward.exe" --canyon-expedition --seed 42 --short-dev --save "%~dp0review.save" >"%~dp0canyon.log" 2>&1
