@echo off
setlocal
rem Use the live WSL checkout, including local geometry edits.
wsl.exe -d Ubuntu --cd /home/kambo/workspace/DeathWard --exec env PATH=/home/kambo/.local/bin:/usr/local/bin:/usr/bin:/bin python3 tools/act1_headless.py %*
set "result=%errorlevel%"
if "%~1"=="" pause
exit /b %result%
