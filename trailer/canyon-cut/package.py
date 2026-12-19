"""Bundle only the selected takes, with portable Blender media and simulation logs."""

import hashlib
import json
import shutil
import sys
from pathlib import Path

here = Path(__file__).resolve().parent
repo = here.parents[1]
folder = Path(sys.argv[1]).resolve()
edit = folder / "Edit"
config = json.loads((here / "edit.json").read_text())
movie = repo / config["output"]
work = movie.parent


def copy(src, dst):
    dst.parent.mkdir(exist_ok=True, parents=True)
    shutil.copyfile(src, dst)
    assert hashlib.sha256(dst.read_bytes()).digest() == hashlib.sha256(src.read_bytes()).digest()


for shot in config["shots"]:
    if "take" not in shot:
        copy(repo / shot["image"], edit / "media/title.png")
        shot["image"] = "media/title.png"
        continue
    source = repo / shot["source_root"] / shot["take"]
    target = edit / "media" / shot["take"]
    shot["source_root"] = "media"
    for f in (
        "video.mp4",
        "actions.csv",
        "room-layout.csv",
        "shot.txt",
        "room.txt",
        "events.csv",
        "trace.csv",
        "visual.csv",
    ):
        if (source / f).exists():
            copy(source / f, target / f)
    meta = json.loads((source / "capture.json").read_text())
    if "options" in meta:
        options = meta["options"]
        for key in ["out", "stage"]:
            options.pop(key, None)
    meta.pop("command", None)
    (target / "capture.json").write_text(json.dumps(meta, indent=2) + "\n")

copy(here / "timeline.py", edit / "timeline.py")
config["output"] = "../" + movie.name
config["music"]["original"] = config["music"].pop("file")
config["stems"] = ["sound/" + name + ".wav" for name in ["effects", "music", "master"]]
(edit / "edit.json").write_text(json.dumps(config, indent=2, ensure_ascii=False) + "\n")
if "--media-only" not in sys.argv:
    for name in ["music.wav", "effects.wav", "master.wav", "sound-events.json"]:
        copy(work / "edit" / name, edit / "sound" / name)
    copy(movie, folder / movie.name)
    (edit / "README.txt").write_text("""ROUGHSHOD   /   THROUGH THE CANYON
Open Roughshod-Canyon.blend in Blender 4.5. Keep the Edit folder together.
Channel 1 holds the picture. Channels 2 and 3 hold the music and game effects.
For the mastered mix, mute both stems and unmute channel 4.
The original exported MP4 is one folder above this project.
The game checkpoint is d69aea8e. Capture scripts live in trailer/canyon-cut.
""")
