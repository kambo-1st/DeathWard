@echo off
setlocal
rem Put this launcher beside Play Canyon.cmd in the matching review build.
set "bin=%~dp0cmake\Release"
if not exist "%bin%\deathward.exe" exit /b 1
set "site=ford"
if /i "%~n0"=="Play Boundary" set "site=inlet"
if /i "%~n0"=="Play Shore" set "site=shore"
if /i "%~n0"=="Play Falls" set "site=falls"
if /i "%~n0"=="Play Camp" set "site=camp"
if /i "%~n0"=="Play Crowd" set "site=crowd"
if /i "%~n0"=="Play Fireplaces" set "site=fires"
if /i "%~n0"=="Play Route" set "site=route"
if /i "%~n0"=="Play Northwest" set "site=northwest"
if /i "%~n0"=="Play Descent" set "site=descent"
if /i "%~n0"=="Play Pursuit" set "site=pursuit"
if /i "%~n0"=="Play Perch" set "site=perch"
if /i "%~n0"=="Play Ambush" set "site=ambush"
if /i "%~n0"=="Play Span" set "site=span"
if /i "%~n0"=="Play Chute" set "site=chute"
if /i "%~n0"=="Play Dust" set "site=dust"
if /i "%~n0"=="Play Guardian" set "site=guardian"
if /i "%~n0"=="Play Rail Yard" set "site=rail-yard"
if /i "%~n0"=="Play Tether" set "site=tether"
if /i "%~n0"=="Play Outlaws" set "site=outlaw"
set "source=%~dp0sites\%site%.save"
set "audio="
if /i "%~1"=="--mute" set "audio=--mute"
if not exist "%source%" exit /b 1
set /a tries=0 >nul
:reserve
set /a tries+=1 >nul
if %tries% GTR 10 exit /b 1
set "session=%~dp0review-%site%-%RANDOM%-%RANDOM%"
mkdir "%session%" 2>nul || goto reserve
set "save=%session%\campaign.save"
copy /b "%source%" "%save%" >nul || exit /b 1
rem Keep the game independent of a calling terminal that stops reading its output.
start "" /B /D "%bin%" "%bin%\deathward.exe" --canyon-expedition --short-dev --save "%save%" %audio% >"%session%\game.log" 2>&1
