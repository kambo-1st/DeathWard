"""Rebuild the one-canoe cut using the archived footage and the new campfire take."""

import json
import shutil
import subprocess
import sys
from pathlib import Path

here = Path(__file__).resolve().parent
repo = here.parents[1]
base = here.parent / "canyon-cut"
work = repo / "build/canyon-trailer-v2"
work.mkdir(parents=True, exist_ok=True)
destination = Path(sys.argv[1]).resolve()
if destination.exists() and any(destination.iterdir()):
    raise SystemExit("Use a new delivery directory to keep the previous edit intact.")

config = json.loads((base / "edit.json").read_text())
config["output"] = "build/canyon-trailer-v2/Roughshod-Canyon-v2-30s.mp4"
for shot in config["shots"]:
    if "take" in shot:
        shot["source_root"] = "trailer/canyon-cut/Edit/media"
change = config["shots"][23]
assert change["take"] == "24-boat" and change["frames"] == 27
change.update(
    name="Past the campfire",
    take="24-campfire",
    source_first=9,
    in_frame=7,
    source_root="trailer/canyon-cut-v2",
)
names = [s.get("take", "") for s in config["shots"]]
assert [s for s in names if s.endswith("-boat")] == ["05-boat"]

# Give the existing render and package scripts their own work directory.
(work / "edit.json").write_text(json.dumps(config, indent=2, ensure_ascii=False) + "\n")
for script in ("timeline.py", "package.py"):
    shutil.copyfile(base / script, work / script)
sys.path.insert(0, str(base))
import render

render.WORK = work / "edit"
sys.argv = ["render.py", "--edit", str(work / "edit.json")]
render.main()
subprocess.run([sys.executable, work / "package.py", destination], check=True)
subprocess.run([sys.executable, base / "verify.py", destination], check=True)
