"""Write the seven connected-valley Windows launchers into a review directory."""

from argparse import ArgumentParser
from pathlib import Path

# The stage numbers match the generated review saves, in vista selection order.
SCENES = (
    ("Ranch", 43, 0), ("Cabin", 43, 1),
    ("Ranch", 100, 0), ("Mine", 100, 1),
    ("Cabin", 72, 0),
    ("Ranch", 87, 0), ("Oasis", 87, 1),
)

LAUNCHER = r"""@echo off
setlocal
set "bin=%~dp0..\barricades\cmake\Release"
set "game=%bin%\deathward-vista-join.exe"
set "stage=@stage@"
set "audio="
set "verify="
for %%a in (%*) do (
  if /I "%%~a"=="--mute" set "audio=--mute"
  if /I "%%~a"=="--check" set "verify=1"
)
set "source=%~dp0Checks\win@seed@\stage-%stage%.save"
if not exist "%game%" goto fail
if not exist "%bin%\assets\western\homestead.mesh" goto fail
if not exist "%bin%\assets\western\overlook.mesh" goto fail
if not exist "%bin%\assets\animals\eagle.glb" goto fail
if not exist "%bin%\assets\western\windmill.mesh" goto fail
if not exist "%bin%\assets\animals\horse.glb" goto fail
if not exist "%bin%\assets\animals\horse_grey.glb" goto fail
if not exist "%bin%\assets\props\campfire\campfire.glb" goto fail
if not exist "%source%" goto fail
for %%a in (gold-pan wood-box mine-timbers wagon-wreck spilled-sacks fallen-tree broken-barrel screening-table camp-bed log-seat camp-cup water-trough hitching-post) do if not exist "%bin%\assets\props\actor-models\%%a.glb" goto fail
:pickSession
set "session=%~dp0sessions\@seed@-%RANDOM%-%RANDOM%"
if exist "%session%\" goto pickSession
mkdir "%session%" || exit /b 1
copy /b "%source%" "%session%\campaign.save" >nul || exit /b 1
if defined verify (
  fc /b "%source%" "%session%\campaign.save" >nul || exit /b 1
  powershell.exe -NoProfile -NonInteractive -Command "$a=[Text.Encoding]::ASCII; $s=$a.GetString([IO.File]::ReadAllBytes($env:source)); $m=[regex]::Match($s,'(?s)ROUGHSHOD CANYON 3.{8}[a-f0-9]{64}.{8}([a-f0-9]{64})'); if (!$m.Success -or !$a.GetString([IO.File]::ReadAllBytes($env:game)).Contains($m.Groups[1].Value)) { Write-Error 'The preview save does not match the game build.'; exit 1 }"
  if errorlevel 1 exit /b 1
  echo Checked @seed@ stage %stage% in "%session%"
  exit /b 0
)
pushd "%bin%" || goto fail
"%game%" --short-dev --canyon-expedition --save "%session%\campaign.save" %audio% > "%session%\game.log" 2>&1
set "result=%errorlevel%"
popd
if "%result%"=="0" exit /b 0
echo Roughshod exited with code %result%.
echo Log saved to "%session%\game.log"
powershell.exe -NoProfile -NonInteractive -Command "Get-Content -LiteralPath (Join-Path $env:session 'game.log') -Tail 12"
pause
exit /b %result%
:fail
echo Missing preview game, model or checkpoint under %~dp0
if not defined verify pause
exit /b 1
"""


def main():
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("directory", type=Path, help="Vista review directory containing Checks")
    args = parser.parse_args()
    for _, seed, stage in SCENES:
        checkpoint = args.directory / "Checks" / f"win{seed}" / f"stage-{stage}.save"
        if not checkpoint.is_file():
            parser.error(f"Missing preview checkpoint {checkpoint}")

    for scene, seed, stage in SCENES:
        text = LAUNCHER.replace("@seed@", str(seed)).replace("@stage@", str(stage))
        target = args.directory / f"Play {scene} {seed}.cmd"
        target.write_bytes(text.replace("\n", "\r\n").encode("ascii"))


if __name__ == "__main__":
    main()
