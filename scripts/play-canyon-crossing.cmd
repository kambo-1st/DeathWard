@echo off
setlocal
set "bin=%~dp0cmake\Release"
if not exist "%bin%\deathward.exe" exit /b 1
rem Keep the game independent of a calling terminal that stops reading its output.
start "" /B /D "%bin%" "%bin%\deathward.exe" --short-dev --canyon-crossing --seed 42 --fps-cap 60 >"%~dp0canyon-crossing.log" 2>&1
