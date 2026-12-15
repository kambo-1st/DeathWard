@echo off
setlocal
set "bin=%~dp0cmake\Release"
if not exist "%bin%\deathward.exe" exit /b 1
echo.
echo    ROUGHSHOD     Late floors
echo.
echo    Seed 42       Start     Boss
echo    Floor 5         1         4
echo    Floor 6         2         5
echo    Floor 7         3         6
echo.
echo    Close calls   Seed    Floor    Room
echo         7          42       5       2
echo         8          42       5       8
echo         9           2       6       7
echo         0          15       8       8
echo.
echo Press Esc to resume with the original health and items.
echo Open this menu again for a fresh attempt.
choice /c 1234567890X /n /m "Choose a number, or X to exit: "
if errorlevel 12 exit /b 1
if errorlevel 11 exit /b 0
if not errorlevel 1 exit /b 0
set "slot=%errorlevel%"
if "%slot%"=="10" set "slot=0"
set "source=%~dp0late\%slot%.save"
if not exist "%source%" exit /b 1
set "audio="
if /i "%~1"=="--mute" set "audio=--mute"
set /a tries=0 >nul
:reserve
set /a tries+=1 >nul
if %tries% GTR 10 exit /b 1
set "session=%~dp0review-late-%slot%-%RANDOM%-%RANDOM%"
mkdir "%session%" 2>nul || goto reserve
set "save=%session%\campaign.save"
copy /b "%source%" "%save%" >nul || exit /b 1
start "" /B /D "%bin%" "%bin%\deathward.exe" --canyon-expedition --short-dev --save "%save%" %audio% >"%session%\game.log" 2>&1
