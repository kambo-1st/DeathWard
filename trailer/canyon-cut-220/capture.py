"""Re-record the 24 canyon shots of the one-canoe edit with a 220% median."""

from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import argparse
import csv
import json
from statistics import median
import sys

here = Path(__file__).resolve().parent
repo = here.parents[1]
base = here.parent / "canyon-cut"
work = repo / "build/canyon-trailer-220"
sys.path.insert(0, str(base))
import takes

jobs = json.loads((base / "select.json").read_text())
for job in jobs:
    if job["output"] == "24-boat":
        new = json.loads((here.parent / "canyon-cut-v2/24-campfire/capture.json").read_text())
        job.update(
            name=new["name"],
            output="24-campfire",
            first=new["first"],
            stop=new["stop"],
            zoom=new["options"]["zoom"],
            yaw=new["options"]["yaw"],
        )
assert len(jobs) == 24 and sum(job["name"] == "boat" for job in jobs) == 1
previous = median(job["zoom"] for job in jobs)
assert previous == 291
for job in jobs:
    job["zoom"] = round(job["zoom"] * 220 / previous)
assert median(job["zoom"] for job in jobs) == 220


def capture(job):
    takes.take(**job)
    src = takes.work / "media" / job["output"]
    with (src / "visual.csv").open() as f:
        rows = list(csv.DictReader(f))
    assert len(rows) == job["stop"] - job["first"]
    assert all(abs(float(row["fovy"]) - 3564 / job["zoom"]) < 0.001 for row in rows)
    # Zoom must not change the simulation, including on the boat and the bridge.
    old = (
        here.parent / "canyon-cut-v2" if job["name"] == "campfire" else base / "Edit/media"
    ) / job["output"]
    for file in ("trace.csv", "events.csv", "actions.csv"):
        assert (src / file).read_bytes() == (old / file).read_bytes(), (job["output"], file)


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--jobs", type=int, default=3)
    parser.add_argument("names", nargs="*")
    args = parser.parse_args()
    work.mkdir(exist_ok=True, parents=True)
    (work / "select.json").write_text(json.dumps(jobs, indent=2) + "\n")
    selected = [j for j in jobs if not args.names or j["output"] in args.names]
    # Start the longest simulation early.
    selected.sort(key=lambda j: j["output"] != "25-swarm")
    with ThreadPoolExecutor(args.jobs) as pool:
        list(pool.map(capture, selected))
