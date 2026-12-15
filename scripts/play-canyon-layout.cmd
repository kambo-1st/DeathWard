@echo off
setlocal
set "bin=%~dp0cmake\Release"
if not exist "%bin%\deathward.exe" (
  echo Missing game executable in "%bin%".
  exit /b 1
)
set "river="
if /i "%~n0"=="Play Junction" (
  set "layout=42-9-110"
  set "river=--canyon-river off"
  goto profile
)
if /i "%~n0"=="Play Cutbank" (
  set "layout=879-15-150"
  set "river=--canyon-river off"
  goto profile
)
echo.
echo    ROUGHSHOD     Canyon layouts
echo.
echo       Rooms     Scale     Seed
echo    1      9      110%%       42
echo    2      9      111%%       42
echo    3     10       75%%       72
echo    4     11      110%%       13
echo    5     12      150%%       15
echo    6     13       75%%       38
echo    7     14      111%%       83
echo    8     15      150%%      879
echo.
echo Each choice starts a private run. Use Esc for Game Tuning.
choice /c 12345678X /n /m "Choose 1-8, or X to exit: "
if errorlevel 10 exit /b 1
if errorlevel 9 exit /b 0
if not errorlevel 1 exit /b 0
for /f "tokens=%errorlevel%" %%i in ("42-9-110 42-9-111 72-10-75 13-11-110 15-12-150 38-13-75 83-14-111 879-15-150") do set "layout=%%i"
:profile
set "profile=%~dp0presets\%layout%.json"
if not exist "%profile%" (
  echo Missing experiment "%profile%".
  exit /b 1
)
for /f "tokens=1 delims=-" %%s in ("%layout%") do set "seed=%%s"
set "audio="
if /i "%~1"=="--mute" set "audio=--mute"
set /a tries=0 >nul
:reserve
set /a tries+=1 >nul
if %tries% GTR 10 exit /b 1
set "session=%~dp0review-layout-%layout%-%RANDOM%-%RANDOM%"
mkdir "%session%" 2>nul || goto reserve
rem Keep the game independent of a calling terminal that stops reading its output.
start "" /B /D "%bin%" "%bin%\deathward.exe" --canyon-expedition --seed %seed% --short-dev --overrides "%profile%" %river% --save "%session%\campaign.save" %audio% >"%session%\game.log" 2>&1
