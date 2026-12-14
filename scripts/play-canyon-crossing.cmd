@echo off
setlocal
set "bin=%~dp0cmake\Release"
if not exist "%bin%\deathward.exe" exit /b 1
start "" /D "%bin%" "%bin%\deathward.exe" --short-dev --canyon-crossing --seed 42 --fps-cap 60
