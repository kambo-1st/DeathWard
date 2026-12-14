#!/usr/bin/env bash
# Run from the repository root with the Linux Makefile build of deathward_gds_tests.
set -euo pipefail
report=docs/reports/dust-devils/shells
# Arguments select a block of 64 seeds and the replay roster to compare.
first_seed=${1:-1}
samples=${2:-"$report/samples.tsv"}
[[ $first_seed =~ ^[1-9][0-9]{0,8}$ && -f $samples ]] || {
    echo "Usage: $0 [first-positive-seed [samples.tsv]]" >&2
    exit 2
}
run=$(mktemp -d build/shell-survey.XXXXXX)
echo "Writing fresh observations under $run"
ln -s ../assets "$run/assets"
(
    cd build
    dir=CMakeFiles/deathward_gds_tests.dir
    flags=$(sed -n 's/^CXX_\w* = //p' "$dir/flags.make" | tr '\n' ' ')
    # Resolve the same definitions, headers, objects and libraries as the main-game test.
    eval /usr/bin/c++ "$flags" -O0 -c "../$report/initial.cpp" -o "../$run/initial.o"
    sed -e "s@$dir/tests/gds_tests.cpp.o@../$run/initial.o@" \
        -e "s@ -o deathward_gds_tests @ -o ../$run/initial @" "$dir/link.txt" | sh -e
)
for offset in 0 16 32 48
do
    first=$((first_seed+offset))
    "$run/initial" "$run" "$first" "$((first+15))" >"$run/$first.log" 2>&1 &
    pids+=("$!")
done
failed=0
for pid in "${pids[@]}"; do wait "$pid" || failed=1; done
python3 "$report/initial.py" "$run" "$run" "$samples" "$first_seed"
exit "$failed"
