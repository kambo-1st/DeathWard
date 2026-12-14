"""Verify the same viewport, public graph, pixels and limits on both desktops."""
import argparse
import json
from pathlib import Path
import runpy
import shutil
import numpy as np


HERE = Path(__file__).resolve().parent
helpers = runpy.run_path(str(HERE.parent / "minimap/verify.py"))
check, read, compare, passes, summary = (helpers[k] for k in ("check", "read", "compare", "passes", "summary"))
# One width per layout from each sweep in the gallery, plus the same half-pixel
# case for every layout. Statistics and pass conditions use all views.
layouts = ["42-9-110", "42-9-111", "72-10-75", "13-11-110", "15-12-150",
           "38-13-75", "83-14-111", "879-15-150"]
snaps = [768, 968, 1118, 1368, 1417, 1917]
controls = [640, 700, 701, 1111, 1409, 1410]


def states(widths):
    return {f"{tag}-{view}-{w}" for tag in layouts for view in ("entry", "upper") for w in widths}


def load(p):
    return json.loads(p.read_text())


def graph(root, case):
    state = load(root / (case + ".json"))
    state.pop("box")
    return state


def verify(linux, windows, timber, baseline, publish):
    totals = []
    gallery = {}
    rows = ["series\tcase\tbackground\told_error\told_overlap\told_crop\terror\toverlap\tcrop"]
    photos = []
    for group, previous, cases in (
        ("snap-map", baseline, states(snaps)),
        ("range-map", timber / "range-map", states(controls)),
        ("map", timber / "map", {"start", "road", "climb", "half", "clear", "all",
                                  "w640", "w1024", "w1440", "w1920"}),
    ):
        left, right = linux / group, windows / group
        desktop = [load(base / "metrics.json") for base in (left, right)]
        check(desktop[0]["ink"] == desktop[1]["ink"], group + " different desktop readings")
        for data in desktop:
            check(data["viewport"] < .00001, group + " CSS bounds")
        measurements = {(case, bg): readings for case, bg, *readings in desktop[0]["ink"]}
        check(len(desktop[0]["ink"]) == len(measurements) == len(cases)*2, group + " missing measurements")
        pairs = []
        for case in sorted(cases):
            check(graph(left, case) == graph(previous, case), group + " changed input " + case)
            if group == "snap-map":
                current = load(left / (case + ".json"))["box"][0]
                old = load(previous / (case + ".json"))["box"][0]
                check(current % 1 == .5 and int(current+.5) == int(old+.5)+1, case + " snap")
            for bg in ("sand", "dark"):
                key = case + "-" + bg
                source = key + "-source.png"
                native = key + "-roughshod.png"
                target, before, actual = left / source, previous / native, left / native
                ref, old, image = map(read, (target, before, actual))
                for root in (right, previous):
                    check(np.array_equal(ref, read(root / source)), key + " reference changed")
                check(np.array_equal(image, read(right / native)), key + " desktop pixels differ")
                a, b = compare(ref, old, bg), compare(ref, image, bg)
                check(b == measurements[case, bg], key + " stale readings")
                check(passes(b), key + " outside existing limits")
                pairs.append((a, b))
                rows.append("\t".join(map(str, (group, case, bg, *a, *b))))
                if group == "map":
                    continue
                tag, view, width = case.rsplit("-", 2)
                idx = layouts.index(tag)
                if int(width) not in {1368, snaps[idx % 6], controls[idx % 6]}:
                    continue
                gallery[key] = [a, b]
                for path, suffix in ((target, "source"), (before, "timber"), (actual, "sundial")):
                    photos.append((path, key + "-" + suffix + ".png"))
        totals.extend(pairs)
        summary(group, pairs)
        print("  Maximum CSS rectangle delta", max(s["viewport"] for s in desktop))
    summary("Overall", totals)
    check(len(totals) == 404, "incomplete comparison")
    if publish:
        (HERE / "views").mkdir(exist_ok=True)
        for file, name in photos:
            shutil.copyfile(file, HERE / "views" / name)
        (HERE / "pairs.tsv").write_text("\n".join(rows) + "\n")
        script = "const pairs=" + json.dumps(gallery, separators=(",", ":")) + ";\n"
        (HERE / "pairs.js").write_text(script)
    print("PASS 404 cases on both desktops,", len(gallery), "gallery selections")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for key in ["linux", "windows", "timber", "baseline"]:
        parser.add_argument(key, type=Path)
    parser.add_argument("--publish", action="store_true")
    verify(**vars(parser.parse_args()))
