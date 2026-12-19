"""Decode the delivery, check frame ranges against the capture traces, and export a preview."""

from pathlib import Path
import csv, hashlib, json, re, subprocess, sys
import imageio_ffmpeg as ff

folder = Path(sys.argv[1]).resolve()
edit = folder / "Edit"
config = json.loads((edit / "edit.json").read_text())
movie = edit / config["output"]
shots = config["shots"]
assert len(shots) == 28 and sum(s["frames"] for s in shots) == 900 and config["fps"] == 30
storms = []
errors = []
poster = []
shots_of_boar = 0
frame = 0
logs = []
for i, s in enumerate(shots):
    n = s["frames"]
    poster.append(frame + n // 2)
    if "take" not in s:
        assert (edit / s["image"]).is_file()
        assert frame == 819 and n == 81
        continue
    f = edit / s["source_root"] / s["take"]
    a = s["in_frame"]
    rows = list(csv.DictReader((f / "visual.csv").open()))
    source = ff.count_frames_and_secs(str(f / "video.mp4"))
    assert source[0] == len(rows) and a + n <= len(rows), s["take"]
    selected = rows[a : a + n]
    first = s.get("source_first", 0) + a
    trace = list(csv.DictReader((f / "trace.csv").open()))[first : first + n]
    assert len(trace) == n and all(float(t["hp"]) > 0 for t in trace)
    assert all(
        int(x["frame"]) == first + j and x["vegetation_percent"] == "350"
        for j, x in enumerate(selected)
    )
    if "storm" in rows[0]:
        assert all(int(x["vegetation_instances"]) > 0 for x in selected)
        weather = [float(x["storm"]) for x in selected]
        assert max(weather) == s.get("dust_storm", 0)
        if max(weather):
            storms.append(s["take"])
        assert json.loads((f / "capture.json").read_text())["code"] == 0
    else:
        assert s["take"] in ["train", "fort-merchant", "camp"] and s["crop_zoom"] == 1.04
        assert all(t["walkable"] == "1" and t["draw_state_unchanged"] == "1" for t in trace)
        assert any(float(t["speed"]) > 0 for t in trace)
        assert all(r["fovy"] == "45" and abs(float(r["offset_y"]) - 11.7647) < 0.001 for r in rows)
    shots_of_boar += int("boar" in s["take"])
    if "action_anchor" in s:
        anchor = s["action_anchor"]
        kind = anchor["kind"]
        events = csv.DictReader(
            (f / ("events.csv" if isinstance(kind, int) else "actions.csv")).open()
        )
        assert any(
            r["kind"] == str(kind) and float(r["time"]) == anchor["source_event_seconds"]
            for r in events
        )
        assert anchor["cut_frame"] == frame and anchor["source_in_frame"] == first
        assert first <= anchor["source_event_frame"] < first + n
        error = (
            abs(
                (frame + anchor["source_event_frame"] - first) / 30
                - anchor["musical_accent_seconds"]
            )
            * 1000
        )
        assert error <= 1000 / 60
        errors.append(error)
    logs.append(dict(shot=s["take"], start=frame, frames=n, source_frames=len(rows)))
    frame += n
assert storms == ["02-spiders", "20-stampede", "27-crossfire"] and shots_of_boar == 1
events = json.loads((edit / "sound/sound-events.json").read_text())
player = [r for r in events if r["kind"] == 0]
assert player and all(
    r["asset"].endswith("canyon-shot-48000.f32") and r["pitch"] == 1 for r in player
)
assert sum(r["focus"] for r in events) == len(errors) - 1
cmd = [ff.get_ffmpeg_exe(), "-hide_banner", "-xerror", "-threads", "3", "-i", str(movie)]
probe = subprocess.run(
    cmd + ["-af", "loudnorm=I=-16:LRA=11:TP=-1.5:print_format=json", "-f", "null", "-"],
    capture_output=True,
    check=True,
    text=True,
).stderr
loudness = json.loads(re.findall(r"\{[^{}]+\}", probe)[-1])
assert abs(float(loudness["input_i"]) + 16) < 0.5 and float(loudness["input_tp"]) < -1.5
assert (
    "1920x1080" in probe
    and "30 fps" in probe
    and "48000 Hz, stereo" in probe
    and "Duration: 00:00:30.00" in probe
)
assert ff.count_frames_and_secs(str(movie)) == (900, 30.0)
vf = (
    "select="
    + ("+".join(f"eq(n\\,{n})" for n in poster))
    + ",scale=416:234,tile=4x7:padding=3:margin=3:color=0x171317"
)
subprocess.run(
    cmd
    + [
        "-y",
        "-loglevel",
        "error",
        "-filter_threads",
        "2",
        "-vf",
        vf,
        "-frames:v",
        "1",
        "-q:v",
        "2",
        str(folder / "Shot-sheet.jpg"),
    ],
    check=True,
)
vf = (
    "select="
    + ("+".join(f"eq(n\\,{n})" for n in [2, 142, 362, 485, 687, 857]))
    + ",scale=640:360,tile=2x3:padding=3:margin=3:color=0x171317"
)
subprocess.run(
    cmd
    + [
        "-y",
        "-loglevel",
        "error",
        "-filter_threads",
        "2",
        "-vf",
        vf,
        "-frames:v",
        "1",
        "-q:v",
        "2",
        str(folder / "Preview.jpg"),
    ],
    check=True,
)
report = dict(
    checkpoint="d69aea8e",
    sha256=hashlib.sha256(movie.read_bytes()).hexdigest(),
    frames=900,
    seconds=30,
    live_shots=len(logs),
    weather=storms,
    anchors=len(errors),
    max_error_ms=max(errors),
    lufs=float(loudness["input_i"]),
    dBTP=float(loudness["input_tp"]),
    events=len(events),
    player_shots=len(player),
)
print(report)
report["clips"] = logs
(edit / "verification.json").write_text(json.dumps(report, indent=2) + "\n")
