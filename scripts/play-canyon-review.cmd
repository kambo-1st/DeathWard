@echo off
setlocal
rem Keep these choices in decision order with scripts/canyon-review.py.
echo.
echo    ROUGHSHOD     Canyon playtest
echo.
echo    1   Cliffs         Smuggler's Perch
echo    2   Ground         Campfire, plants and wagon tracks
echo    3   Routes         Interior river crossing
echo    4   Elevation      Plateau bridge
echo    5   Camera         Wind and haze
echo    6   Characters     Outlaw on the stairs
echo    7   Combat         Lower landing
echo    8   Progression    Floor 3 rail yard
echo    9   Map            Northwest trail
echo    0   HUD            First guardian
echo.
echo    L   Later floors   Floor starts, bosses and close calls
echo.
echo Press Esc in the game to resume a private copy.
choice /c 1234567890LX /n /m "Choose a number, L for later floors, or X to exit: "
if errorlevel 13 exit /b 1
if errorlevel 12 exit /b 0
if not errorlevel 1 exit /b 0
set "slot=%errorlevel%"
if "%slot%"=="1" set "scene=Perch"
if "%slot%"=="2" set "scene=Camp"
if "%slot%"=="3" set "scene=River"
if "%slot%"=="4" set "scene=Span"
if "%slot%"=="5" set "scene=Dust"
if "%slot%"=="6" set "scene=Pursuit"
if "%slot%"=="7" set "scene=Stair"
if "%slot%"=="8" set "scene=Rail Yard"
if "%slot%"=="9" set "scene=Northwest"
if "%slot%"=="10" set "scene=Guardian"
if "%slot%"=="11" set "scene=Late Floors"
if not exist "%~dp0Play %scene%.cmd" (
  echo Missing checkpoint launcher for %scene%.
  exit /b 1
)
set "audio="
if /i "%~1"=="--mute" set "audio=--mute"
call "%~dp0Play %scene%.cmd" %audio%
exit /b %errorlevel%
