#!/usr/bin/env bash
# Run from the repository root with the Linux Makefile build of deathward_gds_tests.
set -euo pipefail
report=docs/reports/dust-devils/rails
run=$(mktemp -d build/rail-survey.XXXXXX)
echo "Writing fresh observations under $run"
ln -s ../assets "$run/assets"
(
    cd build
    dir=CMakeFiles/deathward_gds_tests.dir
    flags=$(sed -n 's/^CXX_\w* = //p' "$dir/flags.make" | tr '\n' ' ')
    # Resolve the same definitions, headers, objects and libraries as the main-game test.
    eval /usr/bin/c++ "$flags" -O0 -c "../$report/layouts.cpp" -o "../$run/layouts.o"
    sed -e "s@$dir/tests/gds_tests.cpp.o@../$run/layouts.o@" \
        -e "s@ -o deathward_gds_tests @ -o ../$run/layouts @" "$dir/link.txt" | sh -e
)
"$run/layouts" "$run"
