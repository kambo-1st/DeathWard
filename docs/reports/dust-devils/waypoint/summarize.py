"""Combine marker, trail and quick-map measurements from both desktop builds."""
import csv
import json
import statistics
import sys
from pathlib import Path


root = Path(sys.argv[1])
output = Path(__file__).parent


def read(file):
    with file.open() as stream:
        return list(csv.DictReader(stream, delimiter="\t"))


def write(file, header, rows):
    with (output / file).open("w", newline="") as stream:
        sheet = csv.writer(stream, delimiter="\t", lineterminator="\n")
        sheet.writerow(header.split())
        sheet.writerows(rows)


def main():
    buttons, trails = [], []
    for system, folder in (("win", "win-boxes"), ("linux", "boxes")):
        for group in ("rim", "center", "rim-extra", "center-extra"):
            def load(metric):
                return read(root / folder / f"{group}-{metric}.tsv")

            for row in load("buttons"):
                name = row["View"]
                # Width alone does not distinguish the two 1280px cases.
                image = json.loads((root / folder / group / (name + ".json")).read_text())
                width, height = image["width"], image["height"]
                buttons.append([system, group, name, width, height, row["State"],
                                int(row["Markers"]), int(row["Pixels"]),
                                *(float(row[key]) for key in ("Max center delta", "Max size delta",
                                                              "Old RGB error", "New RGB error"))])
            for mode in ("", "isolate-"):
                old, new = load(mode + "before"), load(mode + "after")
                assert len(old) == len(new) == 15
                for a, b in zip(old, new):
                    assert a["View"] == b["View"] and a["Projection error"] == b["Projection error"]
                    trails.append([system, group, a["View"], mode[:-1] or "original",
                                   *(float(record[key]) for key in ("Overlap", "Light overlap", "Mean RGB error")
                                     for record in (a, b))])
    assert len(buttons) == len(trails) == 240
    assert max(max(row[8:10]) for row in buttons) <= 1/64
    write("buttons.tsv", "system group view width height state markers pixels max_center max_size old_error new_error",
          buttons)
    write("trails.tsv", "system group view method old_overlap new_overlap old_light new_light old_error new_error",
          trails)
    for system in ("win", "linux"):
        rows = [r for r in buttons if r[0] == system]
        print(system, "markers", sum(r[6] for r in rows), "max deltas", max(r[8] for r in rows), max(r[9] for r in rows))
        for size in ["all"] + sorted(set((r[3], r[4]) for r in rows)):
            part = [r for r in rows if size == "all" or tuple(r[3:5]) == size]
            print(size, [round(statistics.mean(r[k] for r in part), 4) for k in (10, 11)],
                  "improved", sum(r[11] < r[10] for r in part), "/", len(part))
        for mode in ("original", "isolate"):
            part = [r for r in trails if r[0] == system and r[3] == mode]
            print(mode, "worst", min(part, key=lambda r: r[5]), "averages",
                  [round(statistics.mean(r[k] for r in part), 6) for k in range(4, 10)])
    if "--mini" in sys.argv:
        quick = []
        for system, folder in (("win", "win-gpu"), ("linux", "gpu")):
            for group in ("range", "snap"):
                ink = json.loads((root / folder / group / "metrics.json").read_text())["ink"]
                assert len(ink) == 192
                quick.extend([[system, group, *row] for row in ink])
            rows = [r for r in quick if r[0] == system]
            print(system, len(rows), "minimap minimum", min(r[5] for r in rows))
        write("mini.tsv", "system group view background error overlap crop_error", quick)


if __name__ == "__main__":
    main()
