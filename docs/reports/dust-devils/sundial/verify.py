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


def desktop_deltas(left, right, case):
    """Keep routes, topology, ground coordinates and discovery exact.

    Only sampled elevations and their projected vertical coordinates may
    vary slightly between the two native compilers. Work on fresh JSON data.
    """
    def split(state):
        samples = [p for link in state["links"] for p in link["points"]]
        heights = [p.pop("height") for p in samples]
        vertical = [p.pop("v") for p in samples]
        for pair in state["route"]:
            check(len(pair) == 2, case + " invalid walking point")
            vertical.append(pair.pop())
        return heights, vertical

    a, b = split(left), split(right)
    check(left == right, case + " desktop layout, discovery or route differs")
    deltas = []
    for x, y, limit, field in zip(a, b, (1e-6, 1e-4), ("height", "projected y")):
        delta = np.abs(np.asarray(x) - np.asarray(y)).max(initial=0)
        check(delta < limit, f"{case} desktop {field} delta {delta}")
        deltas.append(delta)
    return deltas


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
        deltas = []
        for case in sorted(cases):
            current, other, old = (load(root / (case + ".json")) for root in (left, right, previous))
            # The previous executable used different CSS bounds. Everything
            # else in its test fixture must still match the Linux run exactly.
            old_x = old["box"][0]
            old["box"] = current["box"]
            check(current == old, group + " changed input " + case)
            if group == "snap-map":
                x = current["box"][0]
                check(x % 1 == .5 and int(x+.5) == int(old_x+.5)+1, case + " snap")
            deltas.append(desktop_deltas(current, other, case))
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
        height, y = np.max(deltas, axis=0)
        print(f"  {len(deltas)} desktop pairs, maximum height delta {height:.9f}, vertical delta {y:.7f} px")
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
