#!/usr/bin/env bash
# Run from repository root with a matching Linux Makefile build.
set -euo pipefail
out=$(mktemp -d build/canyon-catalog.XXXXXX)
ln -s ../assets "$out/assets"
(
    cd build
    dir=CMakeFiles/deathward_gds_tests.dir
    flags=$(sed -n 's/^CXX_\w* = //p' "$dir/flags.make" | tr '\n' ' ')
    eval /usr/bin/c++ "$flags" -O0 -c ../docs/reports/dust-devils/outpost/catalog.cpp -o "../$out/catalog.o"
    sed -e "s@$dir/tests/gds_tests.cpp.o@../$out/catalog.o@" \
        -e "s@ -o deathward_gds_tests @ -o ../$out/catalog @" "$dir/link.txt" | sh -e
)
"$out/catalog" "$out/campaign.save" | sed -n '/^Requested/,$p'
