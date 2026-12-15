@echo off
setlocal
rem The eight comparison layouts use named, editable game experiments.
set "bin=%~dp0cmake\Release"
set "profile=%~dp0presets\879-15-150.json"
if not exist "%bin%\deathward.exe" exit /b 1
if not exist "%profile%" exit /b 1
rem Keep the game independent of a calling terminal that stops reading its output.
start "" /B /D "%bin%" "%bin%\deathward.exe" --canyon-expedition --seed 879 --short-dev --overrides "%profile%" --save "%~dp0wide-review.save" >"%~dp0wide-canyon.log" 2>&1
