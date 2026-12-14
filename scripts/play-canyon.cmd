@echo off
setlocal
set "bin=%~dp0cmake\Release"
if not exist "%bin%\deathward.exe" exit /b 1
start "" /D "%bin%" "%bin%\deathward.exe" --canyon-expedition --seed 42 --short-dev --save "%~dp0review.save"
