"""Check the exact changed range and soundtrack against the archived trailer."""

from pathlib import Path
import csv
import json
import statistics
import subprocess
import sys
import imageio_ffmpeg

root = Path(__file__).resolve().parent
original = root.parent / "canyon-cut/Roughshod-Canyon-30s.mp4"
delivery = Path(sys.argv[1])
movie = delivery / "Roughshod-Canyon-v2-30s.mp4"
ffmpeg = imageio_ffmpeg.get_ffmpeg_exe()


def decode(path, stream):
    cmd = [
        ffmpeg,
        "-v",
        "error",
        "-xerror",
        "-threads",
        "3",
        "-i",
        path,
        "-map",
        stream,
        "-f",
        "framemd5",
        "-",
    ]
    lines = subprocess.check_output(cmd, text=True).splitlines()
    return [line for line in lines if line and not line.startswith("#")]


def compare(before, after):
    assert len(before) == len(after) == 900
    changes = [i for i in range(len(after)) if before[i] != after[i]]
    assert changes == list(range(709, 736)), (len(changes), changes[:8], changes[-8:])
    print("Only frames 709 through 735 changed, counting from zero.")


compare(decode(original, "0:v:0"), decode(movie, "0:v:0"))
old_audio = decode(original, "0:a:0")
assert old_audio and old_audio == decode(movie, "0:a:0")
print("Decoded audio is identical.")
edit = delivery / "Edit"
shots = json.loads((edit / "edit.json").read_text())["shots"]
zooms = []
canoes = []
for shot in shots[:-1]:
    p = edit / shot["source_root"] / shot["take"]
    cap = json.loads((p / "capture.json").read_text())
    if "options" not in cap:
        continue
    zoom = cap["options"]["zoom"]
    with (p / "visual.csv").open() as f:
        assert all(abs(float(frame["fovy"]) - 3564 / zoom) < 0.001 for frame in csv.DictReader(f))
    zooms.append(zoom)
    if cap["options"]["mode"] == "boat":
        canoes.append(shot["take"])
assert canoes == ["05-boat"]
print("Canyon zoom range and median", min(zooms), max(zooms), statistics.median(zooms))
vf = r"select=eq(n\,709)+eq(n\,722)+eq(n\,735),scale=640:360,tile=3x1:padding=2:color=black"
subprocess.run(
    [
        ffmpeg,
        "-v",
        "error",
        "-y",
        "-threads",
        "3",
        "-i",
        movie,
        "-vf",
        vf,
        "-frames:v",
        "1",
        "-q:v",
        "2",
        delivery / "Campfire.jpg",
    ],
    check=True,
)
