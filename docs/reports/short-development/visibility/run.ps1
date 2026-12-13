param([string]$Name,[string]$Binary='profile',[int]$Room=-1,[int]$Width=1440,[int]$Height=900,[int]$Frozen=0,[int]$Detail=1,[int]$Gpu=1,[int]$Samples=420,[int]$Visibility=1,[int]$Fixed=0)
$ErrorActionPreference='Stop'
$root='C:\Users\bohus\AppData\Local\Roughshod\short-dev-visibility'
$out=Join-Path $root 'runs'
New-Item -ItemType Directory -Force $out | Out-Null
if (!(Test-Path "$root\assets")) {New-Item -ItemType Junction -Path "$root\assets" -Target 'C:\Users\bohus\AppData\Local\Roughshod\gds-build\cmake\Release\assets' | Out-Null}
$prefix=Join-Path $out $Name
if(Test-Path "$prefix.csv"){throw "Existing profile: $prefix"}
$sampler=Start-Process nvidia-smi.exe -ArgumentList @('--query-gpu=timestamp,utilization.gpu,utilization.memory,clocks.current.graphics,clocks.current.memory,power.draw,temperature.gpu','--format=csv','-lms','200') -RedirectStandardOutput "$prefix.gpu.csv" -RedirectStandardError "$prefix.gpu-errors.log" -WindowStyle Hidden -PassThru
try {
    $args=@($prefix,$Room,$Width,$Height,$Frozen,$Detail,$Gpu,$Samples,$Visibility,$Fixed)
    $p=Start-Process "$root\$Binary.exe" -ArgumentList $args -WorkingDirectory $root -RedirectStandardOutput "$prefix.log" -RedirectStandardError "$prefix.errors.log" -PassThru
    $handle=$p.Handle
    $cpu=[IO.StreamWriter]::new("$prefix.cpu.csv");$cpu.WriteLine('utc_ms,process_cpu_ms')
    $watch=[Diagnostics.Stopwatch]::StartNew()
    try {
        while(!$p.HasExited){
            $cpu.WriteLine("$([DateTimeOffset]::UtcNow.ToUnixTimeMilliseconds()),$($p.TotalProcessorTime.TotalMilliseconds)")
            if($watch.Elapsed.TotalSeconds -gt 120){$p.CloseMainWindow() | Out-Null;throw 'Profile exceeded 120 seconds'}
            Start-Sleep -Milliseconds 200;$p.Refresh()
        }
    } finally {$cpu.Dispose()}
    $p.WaitForExit();$p.Refresh()
    if($p.ExitCode){throw "Profile exited $($p.ExitCode): $prefix.errors.log"}
    Get-Content "$prefix.json"
} finally {Stop-Process -Id $sampler.Id -ErrorAction SilentlyContinue}
