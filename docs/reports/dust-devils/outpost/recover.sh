#!/usr/bin/env bash
# Run from the repository root with a matching Linux Makefile build.
# Only this temporary driver receives the diagnostic. The original run must
# still stop with the expected message after the two alternate copies clear.
set -euo pipefail
unset CANYON_CONTINUE
follow=0
case "${1:-}" in
    --continue) export CANYON_CONTINUE=1 ;;
    --follow) export CANYON_CONTINUE=1; follow=1 ;;
    "") ;;
    *) exit 2 ;;
esac
out=$(mktemp -d build/canyon-recovery.XXXXXX)
report=docs/reports/dust-devils/outpost
styles=$report/styles.tsv
if [[ $follow == 1 ]];then
    awk 'NR==FNR {s[$1]=$2;next} FNR>1 {s[$1]=s[$1] "," $4; used[$1]=1}
         END {for(n in used) print n, s[n]}' "$styles" "$report/follow.tsv" | sort -n >"$out/styles.tsv"
    styles=$out/styles.tsv
fi
ln -s ../assets "$out/assets"
cp tests/gds_tests.cpp "$out/"
python3 - "$out" "$report" <<'PY'
from pathlib import Path
import sys
tmp, report = map(Path, sys.argv[1:])
src = Path("tests/canyon_completion_checks.hpp").read_text()
mark = "        require(!s.dead&&s.roomClear&&!s.godMode&&door.open(),"
assert src.count(mark) == 1
(tmp / 'canyon_completion_checks.hpp').write_text(src.replace(mark, (report / 'recovery.inc').read_text() + mark))
PY
(
    cd build
    dir=CMakeFiles/deathward_gds_tests.dir
    flags=$(sed -n 's/^CXX_\w* = //p' "$dir/flags.make" | tr '\n' ' ')
    eval /usr/bin/c++ -I../tests "$flags" -O0 -c "../$out/gds_tests.cpp" -o "../$out/driver.o"
    sed -e "s@$dir/tests/gds_tests.cpp.o@../$out/driver.o@g" \
        -e "s@ -o deathward_gds_tests @ -o ../$out/driver @" "$dir/link.txt" >"../$out/link.txt"
    grep -Fq -- "-o ../$out/driver " "../$out/link.txt"
    sh -e "../$out/link.txt"
)
echo "Diagnostic logs under $out" >&2
xargs -n2 -P4 sh -c '
    out=$1
    seed=$2
    export CANYON_RECOVERY_STYLE=$3
    if "$out/driver" --canyon-completion "$seed" >"$out/$seed.log" 2>&1;then
        test -n "$CANYON_CONTINUE" && grep -q "^PASS replay " "$out/$seed.log" || exit 1
    else
        grep -q "^FAIL Canyon junction:" "$out/$seed.log" || exit 1
    fi
    grep -q "^RECOVERY" "$out/$seed.log"
' recovery "$out" <"$styles"
if [[ -n ${CANYON_CONTINUE:-} ]]; then
    printf 'Seed\tLast recorded floor\tOutcome\n'
    while read -r seed style;do
        sed -n "s/^RECOVERY/$seed/p" "$out/$seed.log" >"$out/$seed.tsv"
        awk -v n="$seed" '$1==n' "$report/recovery.tsv" >"$out/expected.tsv"
        if [[ $follow == 1 ]];then
            awk -v n="$seed" '$1==n' "$report/follow.tsv" >>"$out/expected.tsv"
        fi
        cmp "$out/expected.tsv" "$out/$seed.tsv"
        floor=$(awk '/^RECORD / {f=$3} END {print f}' "$out/$seed.log")
        printf '%s\t%s\t%s\n' "$seed" "$floor" "$(grep -E '^(PASS replay|FAIL )' "$out/$seed.log")"
    done <"$styles"
    exit 0
fi
printf 'Seed\tFloor\tRoom\tInput pattern\tExtra ticks\tHP before\tHP after replay\n'
while read -r seed style;do
    expected=$(awk -F '\t' -v seed="$seed" '$1==seed {print $5}' "$report/wider-runs.tsv")
    grep -Fxq "$expected" "$out/$seed.log"
    sed -n "s/^RECOVERY/$seed/p" "$out/$seed.log"
done <"$styles"
