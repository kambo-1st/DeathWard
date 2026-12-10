param([string]$Root='C:\Users\bohus\AppData\Local\Roughshod\gds-build')
$ErrorActionPreference='Stop'
$cmake='C:\Program Files\CMake\bin\cmake.exe'
$env:CL='/MP4'
$result=@{}
& $cmake --build "$Root\cmake" --config Release --parallel 2 --target deathward deathward_gds_tests deathward_trailer_tests
$result.build=$LASTEXITCODE
if($LASTEXITCODE){$result | ConvertTo-Json | Set-Content "$Root\final-checks.json";exit $LASTEXITCODE}
& "$Root\cmake\Release\deathward_gds_tests.exe" "$Root\final-screenshots"
$result.visitor=$LASTEXITCODE
if($LASTEXITCODE){$result | ConvertTo-Json | Set-Content "$Root\final-checks.json";exit $LASTEXITCODE}
& "$Root\cmake\Release\deathward_trailer_tests.exe" --audio
$result.trailer=$LASTEXITCODE
$result | ConvertTo-Json | Set-Content "$Root\final-checks.json"
exit $LASTEXITCODE
