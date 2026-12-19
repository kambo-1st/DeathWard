#!/usr/bin/env python3
"""Record the unchanged Fort Mercy hub through the capture-only HUD-free renderer."""

import argparse, json, subprocess, time
from pathlib import Path
import imageio_ffmpeg

ROOT = Path(__file__).resolve().parents[2]
p = argparse.ArgumentParser()
p.add_argument("shot")
p.add_argument("--frames", type=int, default=60)
p.add_argument("--preview", action="store_true")
a = p.parse_args()
config = json.loads((ROOT / "trailer/fort-scenes-v2/scenes.json").read_text())
shot = config["shots"][a.shot]
out = ROOT / "build/canyon-trailer-check/media" / (a.shot + ("-preview" if a.preview else ""))
out.mkdir(exist_ok=True, parents=True)
spec = out / "shot.txt"
spec.write_text(
    "".join(
        k + " " + (" ".join(map(str, v)) if isinstance(v, list) else str(v)) + "\n"
        for k, v in shot.items()
        if k != "description"
    )
)
width, height = (960, 540) if a.preview else (1920, 1080)
cmd = [
    str(ROOT / "build/canyon-trailer-check/hub"),
    "--spec",
    str(spec),
    "--out",
    str(out),
    "--frames",
    str(a.frames),
    "--width",
    str(width),
    "--height",
    str(height),
]
start = time.monotonic()
with (out / "capture.log").open("w") as log, (out / "encode.log").open("w") as enc_log:
    encoder = subprocess.Popen(
        [
            imageio_ffmpeg.get_ffmpeg_exe(),
            "-y",
            "-v",
            "warning",
            "-f",
            "rawvideo",
            "-pix_fmt",
            "rgba",
            "-s",
            f"{width}x{height}",
            "-r",
            "30",
            "-i",
            "pipe:0",
            "-an",
            "-c:v",
            "libx264",
            "-threads",
            "4",
            "-crf",
            "12",
            "-preset",
            "fast",
            "-pix_fmt",
            "yuv420p",
            "-movflags",
            "+faststart",
            str(out / "video.mp4"),
        ],
        stdin=subprocess.PIPE,
        stderr=enc_log,
        start_new_session=True,
    )
    try:
        r = subprocess.run(
            [*cmd, "--video-fd", str(encoder.stdin.fileno())],
            cwd=ROOT,
            pass_fds=(encoder.stdin.fileno(),),
            stdout=log,
            stderr=subprocess.STDOUT,
            start_new_session=True,
        )
    finally:
        encoder.stdin.close()
    code = encoder.wait()
    (out / "capture.json").write_text(
        json.dumps(
            {
                "shot": shot,
                "command": cmd,
                "frames": a.frames,
                "capture_returncode": r.returncode,
                "encoder_returncode": code,
                "elapsed_seconds": time.monotonic() - start,
            },
            indent=2,
        )
        + "\n"
    )
    if r.returncode or code:
        raise SystemExit(f"Capture failed: {out}/capture.log")
print(out, flush=True)
