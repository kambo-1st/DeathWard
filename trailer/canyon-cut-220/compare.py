"""Matched V2 and 220% playback with the two recorded zoom settings above each shot."""

import csv
import json
from pathlib import Path
from statistics import median
import subprocess
import sys
import tempfile
import imageio_ffmpeg

old, new = (Path(arg).resolve() for arg in sys.argv[1:])
ffmpeg = imageio_ffmpeg.get_ffmpeg_exe()
layouts = [json.loads((folder / "Edit/edit.json").read_text()) for folder in (old, new)]
movies = [(d / "Edit" / cfg["output"]).resolve() for d, cfg in zip([old, new], layouts)]
ass = """[Script Info]
ScriptType: v4.00+
PlayResX: 1920
PlayResY: 606
ScaledBorderAndShadow: yes

[V4+ Styles]
Format: Name, Fontname, Fontsize, PrimaryColour, SecondaryColour, OutlineColour, BackColour, Bold, Italic, Underline, StrikeOut, ScaleX, ScaleY, Spacing, Angle, BorderStyle, Outline, Shadow, Alignment, MarginL, MarginR, MarginV, Encoding
Style: Head,DejaVu Sans,30,&H00ECE8FA,&H000000FF,&H00000000,&H00000000,-1,0,0,0,100,100,1,0,1,0,0,5,0,0,0,1
Style: Setting,DejaVu Sans,28,&H008CBFFA,&H000000FF,&H00000000,&H00000000,0,0,0,0,100,100,0,0,1,0,0,5,0,0,0,1

[Events]
Format: Layer, Start, End, Style, Name, MarginL, MarginR, MarginV, Effect, Text
"""


def timestamp(frame):
    # Events are active from the first PTS at or after the listed time.
    cs = frame * 100 // 30
    return f"0:00:{cs//100:02d}.{cs%100:02d}"


def caption(text, x, first, last, style, alignment):
    return f"Dialogue: 0,{timestamp(first)},{timestamp(last)},{style},,0,0,0,,{{\\an{alignment}\\pos({x},33)}}{text}\n"


actual = [[], []]
frame = 0
report = []
for n, pair in enumerate(zip(layouts[0]["shots"], layouts[1]["shots"], strict=True), 1):
    a, b = pair
    assert all(
        a.get(k) == b.get(k)
        for k in ("take", "frames", "in_frame", "source_first", "name", "crop_zoom")
    )
    stop = frame + a["frames"]
    settings = []
    for j, (folder, shot) in enumerate(zip((old, new), pair)):
        if "take" not in shot:
            label = "TITLE"
        else:
            d = folder / "Edit" / shot["source_root"] / shot["take"]
            meta = json.loads((d / "capture.json").read_text())
            if "options" in meta:
                zoom = meta["options"]["zoom"]
                with (d / "visual.csv").open() as f:
                    assert all(
                        abs(float(r["fovy"]) - 3564 / zoom) < 0.001 for r in csv.DictReader(f)
                    )
                actual[j].append(zoom)
                label = f"{zoom}%"
            else:
                label = "FORT   /   255%"
                assert (old / "Edit/media" / a["take"] / "video.mp4").read_bytes() == (
                    d / "video.mp4"
                ).read_bytes()
        settings.append(label)
        ass += caption(label, 930 + 960 * j, frame, stop, "Setting", 6)
    report.append([n, a["name"], frame, stop - 1, *settings])
    frame = stop
assert (
    frame == 900
    and [len(v) for v in actual] == [24, 24]
    and [median(v) for v in actual] == [291, 220]
)
assert all(round(a * 220 / 291) == b for a, b in zip(*actual))
assert [s.get("take") for s in layouts[1]["shots"] if s.get("take", "").endswith("-boat")] == [
    "05-boat"
]
ass += caption("V2     /     291% MEDIAN", 30, 0, 900, "Head", 4)
ass += caption("WIDE     /     220% MEDIAN", 990, 0, 900, "Head", 4)
with (new / "Zoom.csv").open("w", newline="") as out:
    table = csv.writer(out)
    table.writerow(["shot", "name", "first_frame", "last_frame", "v2", "wide"])
    table.writerows(report)


def audio(movie):
    cmd = [ffmpeg, "-v", "error", "-xerror", "-i", movie, "-map", "0:a:0", "-f", "s16le", "-"]
    return subprocess.check_output(cmd)


sound = audio(movies[0])
assert sound and sound == audio(movies[1])
print("Matched shot ranges, 24 scaled zooms, unchanged Fort clips, identical audio", flush=True)
comparison = new / "Zoom-comparison.mp4"
with tempfile.TemporaryDirectory() as tmp:
    Path(tmp, "labels.ass").write_text(ass)
    vf = (
        "[0:v]scale=960:540:flags=lanczos[left];[1:v]scale=960:540:flags=lanczos[right];"
        "[left][right]hstack=inputs=2,pad=1920:606:0:66:0x201c1a,drawbox=x=959:y=0:w=2:h=ih:c=0x201c1a:t=fill,ass=labels.ass[v]"
    )
    subprocess.run(
        [
            ffmpeg,
            "-v",
            "error",
            "-y",
            "-threads",
            "2",
            "-i",
            movies[0],
            "-threads",
            "2",
            "-i",
            movies[1],
            "-filter_complex_threads",
            "3",
            "-filter_complex",
            vf,
            "-map",
            "[v]",
            "-map",
            "1:a:0",
            "-c:v",
            "libx264",
            "-threads",
            "5",
            "-crf",
            "17",
            "-preset",
            "veryfast",
            "-pix_fmt",
            "yuv420p",
            "-c:a",
            "copy",
            "-movflags",
            "+faststart",
            comparison,
        ],
        check=True,
        cwd=tmp,
    )
assert imageio_ffmpeg.count_frames_and_secs(str(comparison)) == (900, 30.0)
vf = r"select=eq(n\,5)+eq(n\,142)+eq(n\,357)+eq(n\,687),scale=1440:454,tile=1x4"
subprocess.run(
    [
        ffmpeg,
        "-v",
        "error",
        "-y",
        "-threads",
        "3",
        "-i",
        comparison,
        "-vf",
        vf,
        "-frames:v",
        "1",
        "-q:v",
        "2",
        new / "Zoom-comparison.jpg",
    ],
    check=True,
)
