"""Conform new native takes to the V2 cut. Leave the archives and their renders untouched."""

from pathlib import Path
import json
import shutil
import subprocess
import sys
from capture import base, here, jobs, repo, takes, work
import render

destination = Path(sys.argv[1]).resolve()
if destination.exists() and any(destination.iterdir()):
    raise SystemExit("Use a new delivery directory to keep the previous edit intact.")

config = json.loads((base / "edit.json").read_text())
config["output"] = "build/canyon-trailer-220/Roughshod-Canyon-220-30s.mp4"
config["title"] += " (220% median)"
shots = config["shots"]
assert shots[23]["take"] == "24-boat"
shots[23].update(name="Past the campfire", take="24-campfire", source_first=9, in_frame=7)
canyon = {job["output"]: job for job in jobs}
assert len(canyon) == 24
for shot in shots[:-1]:
    name = shot["take"]
    if name not in canyon:
        assert name in {"train", "fort-merchant", "camp"}
        shot["source_root"] = "trailer/canyon-cut/Edit/media"
        continue
    job = canyon[name]
    assert job["first"] == shot["source_first"]
    shot["source_root"] = str((takes.work / "media").relative_to(repo))
    meta = json.loads((takes.work / "media" / name / "capture.json").read_text())
    assert meta["code"] == 0 and meta["options"]["zoom"] == job["zoom"]
    assert meta["first"] == job["first"] and meta["stop"] == job["stop"]
assert [s["take"] for s in shots[:-1] if s["take"].endswith("-boat")] == ["05-boat"]

work.mkdir(parents=True, exist_ok=True)
(work / "edit.json").write_text(json.dumps(config, indent=2, ensure_ascii=False) + "\n")
for script in ("timeline.py", "package.py"):
    shutil.copyfile(base / script, work / script)
render.WORK = work / "edit"
sys.argv = ["render.py", "--edit", str(work / "edit.json")]
render.main()
for name in ["music.wav", "effects.wav", "master.wav", "sound-events.json"]:
    assert (render.WORK / name).read_bytes() == (base / "Edit/sound" / name).read_bytes(), name
subprocess.run([sys.executable, work / "package.py", destination], check=True)
subprocess.run([sys.executable, base / "verify.py", destination], check=True)
