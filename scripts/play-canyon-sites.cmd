@echo off
setlocal
set "bin=%~dp0cmake\Release"
if not exist "%bin%\deathward.exe" exit /b 1
echo.
echo    ROUGHSHOD     Plateau and fireplace review
echo.
echo    Seed 42 - quiet overlooks, earlier rooms skipped
echo     1   West end of the bridge
echo     2   East end of the bridge
echo     3   Water tower
echo     4   Cart and cargo
echo     5   Stone arch
echo.
echo    Fire contact
echo     6   Seven live fireplaces   - seed 5, fifth room
echo     7   Lit entrance campfire   - seed 42, first room
echo.
echo A private copy opens paused. Press Esc to play.
choice /c 1234567X /n /m "Choose 1-7, or X to exit: "
if errorlevel 9 exit /b 1
if errorlevel 8 exit /b 0
if not errorlevel 1 exit /b 0
for /f "tokens=%errorlevel%" %%i in ("west east tower cart ruins fires camp") do set "site=%%i"
if not defined site exit /b 1
set "source=%~dp0sites\%site%.save"
if not exist "%source%" exit /b 1
set "audio="
if /i "%~1"=="--mute" set "audio=--mute"
set /a tries=0 >nul
:reserve
set /a tries+=1 >nul
if %tries% GTR 10 exit /b 1
set "session=%~dp0review-site-%site%-%RANDOM%-%RANDOM%"
mkdir "%session%" 2>nul || goto reserve
set "save=%session%\campaign.save"
copy /b "%source%" "%save%" >nul || exit /b 1
rem Keep the game independent of a calling terminal that stops reading its output.
start "" /B /D "%bin%" "%bin%\deathward.exe" --canyon-expedition --short-dev --save "%save%" %audio% >"%session%\game.log" 2>&1
