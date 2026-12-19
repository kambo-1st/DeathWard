"""Conform the approved beat grid to newly observed 60 Hz simulation events."""

from pathlib import Path
import json, csv
from takes import here, work

edit = json.loads((here.parent / "fort-scenes-v2/edit.portable.json").read_text())
edit["title"] = "Roughshod — Through the Canyon"
edit["output"] = "build/canyon-trailer-check/Roughshod-Canyon-30s.mp4"
# Match the much quieter short oscillator to the soundtrack, in the trailer mixer only.
edit["effects"].update(player_shot_db=24, player_shot_gain=0.53, accent_shot_gain=0.96)
# (label, run, marker, nearest source frame, camera zoom, yaw offset)
cues = [
    ("Powder chain", "demolition", 8, 68, 295, -0.12),
    ("Spider rush", "spiders", 5, 93, 322, -0.48),
    None,
    ("Run down by buffalo", "stampede", 4, 83, 297, -0.28),
    ("Ride the canyon river", "boat", None, 84, 255, -0.12),
    ("Burrow ambush", "burrows", 18, 56, 320, 0.43),
    ("Claim the upgrade", "treasure", 9, 31, 365, -0.46),
    ("Into the swarm", "swarm", 5, 25, 280, -0.17),
    None,
    ("Spiders at close range", "spiders", 0, 31, 350, 0.47),
    ("Powder yard firefight", "crossfire", 8, 178, 271, 0.23),
    ("Over the gorge", "bridge", 4, 20, 225, -0.21),
    None,
    ("Hornet attack", "red-bees", 0, 78, 308, 0.37),
    ("Mounted-gun crossfire", "sentries", 18, 62, 266, -0.21),
    ("Duel on the mesa", "mesa", 4, 35, 277, 0.12),
    ("Cut through the spiders", "spiders", 5, 216, 330, 0.18),
    ("Ambush in the ravine", "ravine", 4, 35, 257, -0.48),
    ("Hornet down", "red-bees", 5, 123, 340, -0.56),
    ("Charge escape", "stampede", 2, 143, 313, -0.16),
    ("Rifle at the ready", "crossfire", 4, 70, 315, -0.46),
    ("Burrowers return", "burrows", 5, 162, 315, -0.55),
    ("Boar landing", "boar", "boss_landing", 292, 285, 0.32),
    ("Ride through the bend", "boat", None, 214, 287, -0.63),
    ("Under the queen bee", "swarm", 5, 199, 232, -0.37),
    ("Bluff escape", "bluff", 4, 62, 256, -0.55),
    ("Last gunfight dodge", "crossfire", 4, 261, 266, 0.18),
    None,
]
jobs = []
at = 0
for i, (shot, decision) in enumerate(zip(edit["shots"], cues, strict=True)):
    if "take" not in shot:
        continue
    shot["source_root"] = "build/canyon-trailer-check/media"
    frames = shot["frames"]
    if decision:
        title, name, kind, near, zoom, yaw = decision
        folder = work / "scout" / name
        output = f"{i+1:02d}-{name}"
        shot.update(name=title, take=output, crop_zoom=1)
        anchor = shot.pop("action_anchor")
        beat = anchor["musical_accent_seconds"]
        shot.pop("focus_event", None)
        if kind is not None:
            rows = csv.DictReader(
                (folder / ("events.csv" if isinstance(kind, int) else "actions.csv")).open()
            )
            event = min(
                [float(row["time"]) for row in rows if row["kind"] == str(kind)],
                key=lambda t: abs(t * 30 - near),
            )
            assert abs(event * 30 - near) < 1.1, (name, event, near)
            hit = int(event * 30 + 0.002)
            start = hit - (round(beat * 30) - at)
            on_screen = (at + hit - start) / 30
            anchor.update(
                name=title,
                take=output,
                kind=kind,
                source_event_seconds=event,
                source_event_frame=hit,
                source_in_frame=start,
                cut_frame=at,
                visible_action_seconds=on_screen,
                visual_error_ms=(on_screen - beat) * 1000,
            )
            shot["action_anchor"] = anchor
            if isinstance(kind, int):
                shot["focus_event"] = dict(
                    kind=kind, source_time=event, nudge_seconds=beat - ((at - start) / 30 + event)
                )
        else:
            start = near - frames // 2
        if "dust_storm" in shot:
            start = {1: 79, 19: 129, 26: 248}[i]
            # Preserve the three exact storm windows. Use the closest combat accent inside each.
            hit_time = (at + hit - start) / 30
            assert abs(hit_time - beat) <= 1 / 60, name
            anchor.update(
                source_in_frame=start,
                visible_action_seconds=hit_time,
                visual_error_ms=(hit_time - beat) * 1000,
            )
            shot["focus_event"]["nudge_seconds"] = beat - ((at - start) / 30 + event)
        first = max(0, start - 7)
        stop = start + frames + 7
        shot["in_frame"] = start - first
        shot["source_first"] = first
        jobs.append(dict(name=name, first=first, stop=stop, output=output, yaw=yaw, zoom=zoom))
    at += frames
assert at == 819
(here / "select.json").write_text(json.dumps(jobs, indent=2) + "\n")
(here / "edit.json").write_text(json.dumps(edit, indent=2, ensure_ascii=False) + "\n")
