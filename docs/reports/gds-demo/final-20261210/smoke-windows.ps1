$ErrorActionPreference='Stop'
$root='C:\Users\bohus\AppData\Local\Roughshod\gds-build'
$game='C:\Users\bohus\AppData\Local\Roughshod\gds-packages\roughshod-gds-windows-x64-20261210-final\game'
$log="$root\final-package-smoke.log"
$p=Start-Process "$game\deathward.exe" -ArgumentList @('--gds-demo','--fullscreen','--gds-data-dir',"$root\final-package-smoke-data") -WorkingDirectory $env:TEMP -RedirectStandardOutput $log -RedirectStandardError "$root\final-package-smoke.err" -PassThru
$nativeHandle=$p.Handle # Keep the process handle so ExitCode remains available after CloseMainWindow.
$watch=[Diagnostics.Stopwatch]::StartNew()
while($watch.Elapsed.TotalSeconds -lt 10) {
  Start-Sleep -Seconds 1
  $p.Refresh()
  if($p.HasExited){break}
  if((Get-Content $log -Raw) -match 'GDS: Attract trailer started'){break}
}
$data=Get-Content $log -Raw
$result=@{pid=$p.Id;executable="$game\deathward.exe";working_directory=$env:TEMP;alive=(!$p.HasExited);window_title=$p.MainWindowTitle;responding=$p.Responding;idle_reset=($data -match 'GDS: Idle visitor reset');trailer_started=($data -match 'GDS: Attract trailer started');audio_initialized=($data -match 'AUDIO: Device initialized successfully')}
if(!$p.HasExited) { $result.close_requested=$p.CloseMainWindow(); $result.closed=$p.WaitForExit(15000); if($result.closed){$p.Refresh();$result.exit_code=$p.ExitCode} }
$result | ConvertTo-Json | Set-Content "$root\final-package-smoke.json"
if(!$result.alive -or !$result.audio_initialized -or !$result.closed -or $result.exit_code -ne 0){exit 1}
