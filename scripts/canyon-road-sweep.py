#!/usr/bin/env python3
"""Walk the extreme canyon sizes or compare consecutive size settings on new seeds."""
import argparse
from concurrent.futures import ThreadPoolExecutor
from functools import partial
from pathlib import Path
import re
import subprocess

CASES = [(seed, percent) for seed in range(1, 241) for percent in (75, 150)]
FINE = [(seed, percent) for seed in range(241, 481) for percent in (110, 111)]


def collect(case, *, logs, run):
    seed, percent = case
    name = f"{seed}-{percent}.log"
    log = logs / name
    if run:
        spans = {75: ["10"], 150: ["20"], 110: ["14", "18"], 111: ["14", "18"]}
        command = [str(run), "--walk", str(seed), str(percent), *spans[percent]]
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


def check_resize(logs, rows):
    """Compare every public room, passage and lock before walking the route."""
    for a, b in zip(rows[::2], rows[1::2]):
        seed, _, count = a[:3]
        if seed != b[0] or a[2:] != b[2:]:
            raise ValueError(f"{seed} different route totals at 110% and 111%")
        previous = []
        for percent in (110, 111):
            lines = (logs / f"{seed}-{percent}.log").read_text().splitlines()
            layouts = [line.split() for line in lines if line.startswith("LAYOUT ")]
            if len(layouts) != count:
                raise ValueError(f"{seed} missing layouts at {percent}%")
            for floor, (_, width, depth, *graph) in enumerate(layouts, 1):
                # The game stores two world units per nominal tile.
                spans = [float(size) * 50 / percent for size in (width, depth)]
                tiles = tuple(round(size) for size in spans)
                if any(n not in (14, 16, 18) or abs(n-s) > .0001 for n, s in zip(tiles, spans)):
                    raise ValueError(f"{seed} floor {floor} entrance size at {percent}%")
                if percent == 110:
                    previous.append((tiles, graph))
                elif previous[floor-1] != (tiles, graph):
                    raise ValueError(f"{seed} floor {floor} changed schedule, dimensions or public graph")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("logs", type=Path, help="directory of recorded walks")
    parser.add_argument("--run", type=Path, help="launch the travel test executable into a new directory")
    parser.add_argument("--jobs", default=2, type=int)
    parser.add_argument("--fine", action="store_true", help="seeds 241–480, 14–18 tiles at 110%% and 111%%")
    args = parser.parse_args()
    if args.jobs < 1:
        parser.error("--jobs must be positive")
    if args.run:
        args.run = args.run.resolve(strict=True)
        args.logs.mkdir(parents=True)
    with ThreadPoolExecutor(max_workers=args.jobs) as executor:
        rows = list(executor.map(partial(collect, logs=args.logs, run=args.run), FINE if args.fine else CASES))
    if args.fine:
        check_resize(args.logs, rows)
    print("seed\tpercent\tfloors\tpublic visits\tcrossings\tlocks\tkeys")
    for row in rows:
        print(*row, sep="\t")
    print("total", len(rows), *(sum(column) for column in list(zip(*rows))[2:]), sep="\t")
