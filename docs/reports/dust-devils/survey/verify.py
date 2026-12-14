#!/usr/bin/env python3
"""Compare the two desktop canyon recording directories for this review."""

import hashlib
from pathlib import Path
import re
import sys

SEEDS = (1, 2, 3, 5, 10, 13, 14, 15, 38, 41, 42, 43, 69, 81, 82, 83, 879)
EVENTS = ("LEAP ", "SHELL ", "QUILL ", "GROWTH ", "FREIGHT ", "TRAIL ", "SCENE ", "STONE ",
          "ARMOR ", "YARD ", "BIRTH ", "ORBIT ")
GROUPS = {
    "floor": ("EXIT ", "REPLAY ", "RECORD ", "PASS replay ", "PASS record "),
    "actor": ("BODY\t",),
    "input": ("ALTERNATE ", "PLAN "),
    "preview": EVENTS,
}


def check(condition, message):
    if not condition:
        raise SystemExit(message)


def read_lines(path):
    data = path.read_bytes()
    return data.decode("utf-16" if data.startswith(b"\xff\xfe") else "utf-8-sig").splitlines()


def read_log(root, seed):
    lines = read_lines(root / f"canyon-play-{seed}.log")
    result = {}
    for name, prefix in GROUPS.items():
        result[name] = [line for line in lines if line.startswith(prefix)]
    return result


def compare(seed, group, left, right):
    if left == right:
        return
    for i, (a, b) in enumerate(zip(left, right), 1):
        if a != b:
            raise SystemExit(f"Seed {seed} {group} row {i} differs\n{a}\n{b}")
    raise SystemExit(f"Seed {seed} {group} has {len(left)} and {len(right)} rows")


def main():
    if len(sys.argv) != 3:
        raise SystemExit("Pass two directories containing canyon-play-SEED.log and canyon-play-SEED/")
    roots = [Path(p) for p in sys.argv[1:]]
    check(not roots[0].samefile(roots[1]), "Provide two different capture directories")
    expected = Path(__file__).resolve().parent.parent / "outpost" / "launches.txt"
    keys = expected.read_text().splitlines()
    check(len(keys) == len(set(keys)) == 292, "Expected the original 292 unique keys")
    for key in keys:
        seed, floor, name = key.split("-", 2)
        if name == "drift":
            relative = "canyon-play-air/wind.save"
        elif name == "camp":
            relative = "canyon-play-camp/camp.save"
        else:
            relative = f"canyon-play-{seed}/floor-{floor}-{name}.save"
        for root in roots:
            path = root / relative
            check(path.is_file() and path.stat().st_size > 0, f"Missing {path}")

    reopened = []
    for root in roots:
        rows = read_lines(root / "reopen.log")
        restored = [line for line in rows if line.startswith("RESUME ")]
        check([line.split()[1] for line in restored] == keys and
              f"PASS reopened {len(keys)} canyon previews" in rows,
              f"Checkpoint load list failed for {root}")
        reopened.append(restored)
    compare("all", "resumed encounters", *reopened)

    totals = [0] * 5
    print("seed\tfloors\tfights\tvisits\tactors\talternate inputs\t" +
          "\t".join(name + " SHA256" for name in GROUPS))
    for seed in SEEDS:
        left, right = [read_log(root, seed) for root in roots]
        hashes = []
        for name, rows in left.items():
            compare(seed, name, rows, right[name])
            hashes.append(hashlib.sha256(("\n".join(rows) + "\n").encode()).hexdigest())
        summary = [line for line in left["floor"] if line.startswith("PASS replay ")]
        recorded = [line for line in left["floor"] if line.startswith("PASS record ")]
        check(len(summary) == len(recorded) == 1 and
              recorded[0].replace("PASS record ", "PASS replay ") == summary[0],
              f"Seed {seed} needs one matching recording and replay per platform")
        match = re.fullmatch(rf"PASS replay seed {seed} floors (\d+) fights (\d+) visits (\d+)", summary[0])
        check(match, f"Unexpected summary for {seed}")
        counts = list(map(int, match.groups()))
        exits = [line for line in left["floor"] if line.startswith("EXIT ")]
        check(len(exits) == counts[0] * 2 and exits[:counts[0]] == exits[counts[0]:],
              f"Seed {seed} replay changed at least one floor")
        check(left["actor"], f"Seed {seed} has no actor data")
        counts += [len(left["actor"]), sum(s.startswith("ALTERNATE ") for s in left["input"])]
        totals = [x + y for x, y in zip(totals, counts)]
        print(seed, *counts, *hashes, sep="\t")
    check(totals[:3] == [103, 740, 1253], f"Different campaign coverage {totals[:3]}")
    print("total", *totals, sep="\t")


if __name__ == "__main__":
    main()
