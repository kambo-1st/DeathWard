"""Scout or record native 60 Hz runs. Render selected frames only, keeping contiguous handles."""

import argparse, json, subprocess, time
from pathlib import Path
from concurrent.futures import ThreadPoolExecutor
import imageio_ffmpeg

here = Path(__file__).resolve().parent
root = here.parents[1]
work = root / "build/canyon-trailer-check"
shots = {
    t["name"]: t
    for t in json.loads((here.parent / "vegetation-350/takes.json").read_text())["takes"]
}
rooms = json.loads((here.parent / "weather-cut/rooms.json").read_text())["rooms"]
rooms["bees"] = {
    "player": [-4, 2],
    "props": [],
    "actors": [[14, 0, 1, -1], [14, 0, 4, -3], [14, 0, 1, 4], [249, 0, -3, -4], [249, 0, 4, 0]],
}
shots["red-bees"]["stage"] = "bees"
for name, role in [("boat", "boat"), ("bridge", "bridge"), ("trail", "trail")]:
    shots[name] = dict(name=name, mode=role, seconds=9 if role == "boat" else 4)
for name in ["mesa", "bluff", "campfire", "ravine"]:
    shots[name] = dict(name=name, mode="walk" if name == "campfire" else "dodge", seconds=3)
# Seed, room index, zoom, camera yaw offset, stage centre relative to room.
settings = {
    "mesa": (715, 2, 258, 0.12, 0, 0),
    "bluff": (72, 3, 242, -0.55, 0, 0),
    "campfire": (715, 0, 260, 0.18, 0, 0),
    "ravine": (715, 4, 272, -0.48, 0, 0),
    "boat": (715, 0, 245, 0, 0, 0),
    "bridge": (715, 0, 228, -0.21, 0, 0),
    "trail": (715, 0, 218, 0.32, 0, 0),
    "demolition": (715, 4, 255, -0.12, 0, 0),
    "spiders": (2, 1, 300, -0.48, 0, 0),
    "crossfire": (42, 1, 265, 0.23, 0, 0),
    "boar": (9, 4, 245, 0.25, 0, 0),
    "burrows": (72, 4, 310, 0.43, 0, 0),
    "stampede": (715, 4, 265, -0.3, 0, 0),
    "swarm": (42, 4, 285, -0.48, 0, 0),
    "red-bees": (72, 1, 275, 0.37, 0, 0),
    "sentries": (715, 1, 274, 0.78, 0, 0),
    "treasure": (715, 7, 300, 0, 0, 0),
}


def take(name, first=0, stop=None, output=None, yaw=None, zoom=None):
    spec = shots[name]
    seed, room, z, y, dx, dz = settings[name]
    preview = output is None
    out = work / ("scout" if preview else "media") / (output or name)
    out.mkdir(parents=True, exist_ok=True)
    width, height = (640, 360) if preview else (1920, 1080)
    args = dict(
        mode=spec["mode"],
        seed=seed,
        room=room,
        out=out,
        frames=stop or round(30 * spec["seconds"]),
        width=width,
        height=height,
        zoom=zoom or z,
        yaw=y if yaw is None else yaw,
        dx=dx,
        dz=dz,
        first=first,
        stride=21 if preview else 1,
    )
    for k in ("storm", "storm-start", "storm-end"):
        if k in spec:
            args[k] = spec[k]
    if "stage" in spec:
        stage = rooms[spec["stage"]]
        lines = (
            [["player", *stage["player"]]]
            + [["prop", *p] for p in stage["props"]]
            + [["enemy", *e] for e in stage["actors"]]
        )
        args["stage"] = out / "room.txt"
        args["stage"].write_text("".join(" ".join(map(str, line)) + "\n" for line in lines))
    cmd = [str(work / "capture")] + [a for k, v in args.items() for a in ("--" + k, str(v))]
    start = time.monotonic()
    with (out / "capture.log").open("w") as log, (out / "encode.log").open("w") as enc:
        if preview:
            result = subprocess.run(cmd, cwd=root, stdout=log, stderr=subprocess.STDOUT)
        else:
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
                    "1920x1080",
                    "-r",
                    "30",
                    "-i",
                    "pipe:0",
                    "-an",
                    "-c:v",
                    "libx264",
                    "-threads",
                    "3",
                    "-crf",
                    "12",
                    "-preset",
                    "veryfast",
                    "-pix_fmt",
                    "yuv420p",
                    "-movflags",
                    "+faststart",
                    str(out / "video.mp4"),
                ],
                stdin=subprocess.PIPE,
                stderr=enc,
            )
            fd = encoder.stdin.fileno()
            try:
                result = subprocess.run(
                    cmd + ["--video-fd", str(fd)],
                    cwd=root,
                    pass_fds=(fd,),
                    stdout=log,
                    stderr=subprocess.STDOUT,
                )
            finally:
                encoder.stdin.close()
            assert encoder.wait() == 0, name
    (out / "capture.json").write_text(
        json.dumps(
            dict(name=name, first=first, stop=args["frames"], options=args, code=result.returncode),
            default=str,
            indent=2,
        )
        + "\n"
    )
    print(
        output or name,
        round(time.monotonic() - start, 1),
        (out / "capture.log").read_text().splitlines()[-1],
        flush=True,
    )
    if not preview:
        assert (
            result.returncode == 0
            and len((out / "visual.csv").read_text().splitlines()) == 1 + stop - first
        ), name


if __name__ == "__main__":
    p = argparse.ArgumentParser()
    p.add_argument("--record", action="store_true")
    p.add_argument("--jobs", type=int, default=2)
    p.add_argument("names", nargs="*")
    args = p.parse_args()
    with ThreadPoolExecutor(args.jobs) as pool:
        if not args.record:
            list(pool.map(take, args.names or settings))
        else:
            jobs = [
                job
                for job in json.loads((here / "select.json").read_text())
                if not args.names or job["output"] in args.names
            ]
            list(pool.map(lambda job: take(**job), jobs))
