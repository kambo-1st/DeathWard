$ErrorActionPreference='Continue'
$cmake='C:\Program Files\CMake\bin\cmake.exe'
$root='C:\Users\bohus\AppData\Local\Roughshod'
$env:CL='/MP6'
& $cmake -S "$root\gds-build\source" -B "$root\gds-build\cmake" -DBUILD_TESTING=ON "-DFETCHCONTENT_SOURCE_DIR_RAYLIB=$root\gds-build\cmake\_deps\raylib-src" "-DFETCHCONTENT_SOURCE_DIR_FLTK=$root\override-editor\fltk-1.4.4" "-DFETCHCONTENT_SOURCE_DIR_NLOHMANN_JSON=$root\override-editor\json-3.11.3" "-DCMAKE_RUNTIME_OUTPUT_DIRECTORY=$root\tuning-t05\bin" *> "$root\tuning-t05\windows-final-configure.log"
if($LASTEXITCODE){exit $LASTEXITCODE}
& $cmake --build "$root\gds-build\cmake" --config Release --parallel 2 --target deathward deathward_override_tests deathward_gds_tests *> "$root\tuning-t05\windows-final-build.log"
$LASTEXITCODE | Set-Content "$root\tuning-t05\windows-final-build-exit.txt"
if($LASTEXITCODE){exit $LASTEXITCODE}
& "$root\tuning-t05\verified-tests.ps1"
