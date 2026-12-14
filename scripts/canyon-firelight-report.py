"""Pair full scene captures by the entrance fire, independent of room dimensions."""
from pathlib import Path
import argparse
import json
import math
import runpy

helpers = runpy.run_path(str(Path(__file__).with_name("canyon-trestle-report.py")))
read, capture, export, check = (helpers[k] for k in ("read", "capture", "export", "check"))


def review(linux, windows, output):
    output.mkdir(parents=True, exist_ok=True)
    records = []
    donor = read(linux, "donor")
    ports = {"linux": read(linux, "actors"), "windows": read(windows, "actors")}
    cases = {who + "-" + site for site in ("near", "side", "middle", "edge", "far")
             for who in ("coat", "bee")}
    for series in (donor, *ports.values()):
        check(len(series) == 10 and {r["name"] for r in series} == cases, "incomplete series")
        check(all(r["ring"] == series[0]["ring"] for r in series), "moving ring")
    print("Signed contrast by site · Dust Devils, Linux, Windows")
    for i, row in enumerate(donor):
        name = row["name"]
        view = ports["linux"][i]
        entry = dict(name=name, offset=[view["x"], view["z"]],
                     radius=round(math.hypot(view["x"], view["z"]), 3))
        # One identical unscaled rectangle anchored to the reference feet.
        x, y = map(round, row["feet"])
        box = x-168, y-156, x+168, y+76
        check(box[0] >= 0 and box[1] >= 0 and box[2] <= 1280 and box[3] <= 800, name + " crop")
        for platform in ("source", "linux", "windows"):
            actor = row if platform == "source" else ports[platform][i]
            if platform != "source":
                check(all(view[k] == actor[k] for k in ("x", "z", "playerX", "playerZ")), name+" stance")
            check(actor["role"] == row["role"] and actor["name"] == name, name+" role")
            check(math.dist(actor["feet"], row["feet"]) < .003 and abs(actor["floor"]) < .00001,
                  name+" alignment")
            root = windows if platform == "windows" else linux
            engine = "source" if platform == "source" else "roughshod"
            values = {"ring": actor["ring"], "feet": actor["feet"]}
            for state in ("lit", "away"):
                frame, bounds, measurement = capture(root, name, engine, away=state == "away")
                check(box[0] <= bounds[0] and box[1] <= bounds[1] and box[2] >= bounds[2] and
                      box[3] >= bounds[3], name+" actor outside crop")
                filename = export(output, "-".join((name, platform, state)), frame.crop(box))
                values[state] = dict(file=filename, **measurement)
            change = round(values["lit"]["body"] - values["away"]["body"], 3)
            if name.endswith("-near"):
                check(change > 1, name+" missing local light on "+platform)
            if name.endswith("-far"):
                check(abs(change) < .1, name+" light outside falloff on "+platform)
            values["change"] = change
            entry[platform] = values
        records.append(entry)
        print(name, *(entry[p]["lit"]["gap"] for p in ("source", "linux", "windows")))
    (output.parent / "readings.js").write_text("const samples = " + json.dumps(records, indent=1) + ";\n")
    print("PASS 10 matched views, 3 renderers, 2 light states, 60 lossless crops")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for key in ("linux", "windows", "output"):
        parser.add_argument(key, type=Path)
    review(**vars(parser.parse_args()))
