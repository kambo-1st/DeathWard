#!/usr/bin/env python3
"""Walk the two extreme canyon sizes and summarize the physical crossings."""
import argparse
from concurrent.futures import ThreadPoolExecutor
from functools import partial
from pathlib import Path
import re
import subprocess

CASES = [(seed, percent) for seed in range(1, 241) for percent in (75, 150)]


def collect(case, *, logs, run):
    seed, percent = case
    name = f"{seed}-{percent}.log"
    log = logs / name
    if run:
        command = [str(run), "--walk", str(seed), str(percent), "10" if percent == 75 else "20"]
        with log.open("xb") as file:
            subprocess.run(command, stdout=file, stderr=subprocess.STDOUT, check=True)
    lines = log.read_text().splitlines()
    result = re.fullmatch(r"PASS (\d+) scale ([\d.]+) floors (\d+) visited (\d+) crossings (\d+) locked (\d+) keys (\d+)",
                          lines[-1] if lines else "")
    if not result or int(result[1]) != seed or float(result[2]) != percent / 100:
        raise ValueError(f"{name} did not finish its requested walk")
    count, rooms, crossings, locks, keys = map(int, result.groups()[2:])
    floors = [row for row in lines if row.startswith("WALK ")]
    if not 4 <= count <= 8 or count != len(floors) or crossings < rooms - count or locks > keys:
        raise ValueError(f"{name} has inconsistent campaign totals")
    for number, row in enumerate(floors, 1):
        if not row.startswith(f"WALK seed {seed} floor {number} scale {percent / 100:.6f} "):
            raise ValueError(f"{name} missing floor {number}")
    return seed, percent, count, rooms, crossings, locks, keys


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("logs", type=Path, help="directory of recorded walks")
    parser.add_argument("--run", type=Path, help="launch the travel test executable into a new directory")
    parser.add_argument("--jobs", default=2, type=int)
    args = parser.parse_args()
    if args.jobs < 1:
        parser.error("--jobs must be positive")
    if args.run:
        args.run = args.run.resolve(strict=True)
        args.logs.mkdir(parents=True)
    with ThreadPoolExecutor(max_workers=args.jobs) as executor:
        rows = list(executor.map(partial(collect, logs=args.logs, run=args.run), CASES))
    print("seed\tpercent\tfloors\tpublic visits\tcrossings\tlocks\tkeys")
    for row in rows:
        print(*row, sep="\t")
    print("total", len(rows), *(sum(column) for column in list(zip(*rows))[2:]), sep="\t")
