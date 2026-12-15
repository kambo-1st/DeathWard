"""Audit the colour changes against pinned Dust Devils roles and the previous Linux build."""
import csv
from pathlib import Path
from statistics import mean
import sys

with Path(sys.argv[1]).open() as stream:
    rows = list(csv.DictReader(stream, delimiter="\t"))
samples = {(r["group"], r["view"]): r for r in rows}
assert len(samples) == len(rows) == 290
affected = {"honeybee", "buffalo", "bumblebee"}


def values(group, key, build):
    return [float(r[build + "_" + key]) for r in group]


def error(group, key, build):
    return mean(abs(ref - measured) for ref, measured in
                zip(values(group, key, "source"), values(group, key, build)))


print("Sample               Count       Body MAE              Contrast MAE")
print("                             Ochre  Linux Windows    Ochre  Linux Windows")
for label in ("player", "buffalo", "honeybee", "bumblebee", "queen", "boar"):
    group = [r for (category, name), r in samples.items()
             if (category == "camera" if label == "player" else
                 category == "wildlife" and name.startswith(label + "-"))]
    assert len(group) == 8
    print(f"{label:21} {len(group):4}",
          *[f"{error(group, key, build):7.2f}" for key in ("body", "gap")
            for build in ("before", "linux", "win")])
    if label in affected or label == "player":
        for build in ("linux", "win"):
            assert error(group, "body", build) < error(group, "body", "before"), (label, build)
    else:
        assert values(group, "body", "before") == values(group, "body", "linux"), label

controls = [row for (category, name), row in samples.items()
            if category == "actors" and name not in affected]
assert len(controls) == 183
changed = [r["view"] for r in controls if r["before_body"] != r["linux_body"]]
print("Other Linux cast views with changed body readings", changed)
assert not changed
print("PASS eight measurements per subject, reference role comparisons and unchanged Linux controls")
