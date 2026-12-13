$ErrorActionPreference='Stop'
$root='C:\Users\bohus\AppData\Local\Roughshod\tuning-t05'
foreach($name in @('override','gds')) {
 $p=Start-Process "$root\bin\Release\deathward_${name}_tests.exe" -NoNewWindow -Wait -PassThru -WorkingDirectory "$root\bin\Release" -RedirectStandardOutput "$root\windows-verified-$name.log" -RedirectStandardError "$root\windows-verified-$name-errors.log"
 $p.ExitCode|Set-Content "$root\windows-verified-$name-exit.txt"
 if($p.ExitCode -ne 0){exit $p.ExitCode}
}
