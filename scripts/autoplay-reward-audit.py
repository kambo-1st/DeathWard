"""Verify first-vs-scored autoplay recordings and rank worlds for replay."""
import argparse
from collections import Counter, defaultdict
import csv
import json
from pathlib import Path
import random
from statistics import mean


WINS, DEATH = ("Floor completed", "Expedition completed"), "Defeated"


def verify(root, pair):
    """Recheck the comparison from saved settings and actual inputs."""
    a, b = pair["A"], pair["B"]
    profiles = [json.loads((root / r["profile"]).read_text()) for r in (a, b)]
    if ([p.pop("adaptive_rewards") for p in profiles] != [False, True]
            or profiles[0] != profiles[1] or not pair.get("matched_until_choice")):
        raise ValueError("Profiles or starting conditions differ")
    split = pair.get("split_tick")
    left, right = [(root / run["trace"]).read_bytes().splitlines() for run in (a, b)]
    if not split and left != right:
        raise ValueError("Different recordings without a different choice")
    if split:
        # Header is line zero. Health and inventory already include the item
        # on the decision tick, so only compare the controls on that line.
        if left[:split] != right[:split]:
            raise ValueError("Traces diverged before the first different choice")
        controls = "w a s d mouse_x mouse_y rmb space e place_dynamite active_key".split()
        names = left[0].decode().split(",")
        commands = [dict(zip(names, row[split].decode().split(","))) for row in (left, right)]
        if any(commands[0][key] != commands[1][key] for key in controls):
            raise ValueError("Different controls on the decision tick")
        events = [next(e for e in r["choices"] if e["tick"] == split) for r in (a, b)]
        if (events[0]["offers"] != events[1]["offers"]
                or [row["reward_key"] for row in commands] != ["1", "2"]
                or [row["reward_item"] for row in commands] != events[0]["offers"]):
            raise ValueError("Offers, keys or grants differ from the recorded split")
    for run, rows in zip((a, b), (left, right)):
        if (len(rows) != run["ticks"] + 2 or rows[-1].split(b",")[-1].decode() != run["outcome"]
                or sum(room["ticks"] for room in run["visits"]) != run["ticks"]):
            raise ValueError("Trace length, final event or room accounting mismatch")
        if run["outcome"] not in (*WINS, DEATH):
            yield run, tail(rows)


def tail(rows):
    # These are symptoms from up to 15 seconds of the trace, not diagnoses.
    start = max(1, len(rows) - 901)  # Exclude the header even on a short run.
    recent = list(csv.DictReader([rows[0].decode(), *(line.decode() for line in rows[start:-1])]))
    goal, count = Counter(r["goal"] for r in recent).most_common(1)[0]
    return dict(sample_ticks=len(recent), main_goal=goal, goal_ticks=count,
                shots=sum(int(r["shots"]) for r in recent),
                dealt=round(sum(float(r["damage_dealt"]) for r in recent), 2),
                positions=len({(r["x"], r["z"]) for r in recent}))


def summary(pairs):
    groups = defaultdict(list)
    for p in pairs:
        groups[p["world"]].append(int(p["B"]["outcome"] in WINS) - int(p["A"]["outcome"] in WINS))
    result = dict(worlds=len(groups), pairs=len(pairs), menus=sum(p["A"]["menus"] > 0 for p in pairs),
                  splits=sum("split_tick" in p for p in pairs))
    if not pairs:
        return result
    for side in "AB":
        result[side] = dict(outcomes=Counter(p[side]["outcome"] for p in pairs),
                            half_hearts_lost=mean(p[side]["lost"] for p in pairs),
                            combat_seconds=mean(p[side]["combat"] for p in pairs) / 60)
    values = [(sum(row), len(row)) for row in groups.values()]
    result["delta_points"] = 100 * sum(total for total, _ in values) / len(pairs)
    result["B_only"] = sum(d > 0 for ds in groups.values() for d in ds)
    result["A_only"] = sum(d < 0 for ds in groups.values() for d in ds)
    if len(groups) > 1:
        # Keep all profiles and behavior seeds on a layout together. A subset
        # conditioned on a split may have different sample counts per world.
        rng = random.Random(20261219)
        samples = []
        for _ in range(2000):
            diffs, sizes = zip(*rng.choices(values, k=len(values)))
            samples.append(100 * sum(diffs) / sum(sizes))
        samples.sort()
        result["world_bootstrap_95_points"] = [samples[49], samples[1949]]
    return result


def by_upgrade(pairs):
    """Group by B's first different pick. Opposing offers vary by world."""
    groups = defaultdict(list)
    for pair in pairs:
        if "split_tick" in pair:
            event = next(e for e in pair["B"]["choices"] if e["tick"] == pair["split_tick"])
            groups[event["offers"][1]].append(pair)
    for key, group in sorted(groups.items()):
        differences = [(p["B"]["outcome"] in WINS) - (p["A"]["outcome"] in WINS) for p in group]
        yield dict(item=key, worlds=len({p["world"] for p in group}), pairs=len(group),
                   A_only=differences.count(-1), B_only=differences.count(1),
                   lost_delta=round(mean(p["B"]["lost"] - p["A"]["lost"] for p in group), 2),
                   combat_seconds_delta=round(mean(p["B"]["combat"] - p["A"]["combat"] for p in group) / 60, 2))


def audit(root, destination):
    manifest = json.loads((root / "manifest.json").read_text())
    if (manifest["config"].get("comparison") != "reward_choice"
            or (root / "A.json").read_bytes() != (root / "B.json").read_bytes()):
        raise ValueError("Expected a reward choice experiment with identical presets")
    worlds = defaultdict(list)
    pairs, issues = [], []
    for index in range(1, manifest["pairs"] + 1):
        folder = root / f"pair-{index}"
        if not (folder / "complete.json").is_file():
            raise ValueError(f"Pair {index} is incomplete or failed validation")
        pair = json.loads((folder / "result.json").read_text())
        try:
            for run, detail in verify(root, pair):
                issues.append(dict(pair=index, side="A" if run is pair["A"] else "B",
                                   world=pair["world"], player=pair["player"], behavior=pair["behavior"],
                                   floor=run.get("end_floor", 1), room=run["end_room"], outcome=run["outcome"], **detail))
        except ValueError as error:
            raise ValueError(f"Pair {index}: {error}") from error
        worlds[pair["world"]].append((index, pair))
        pairs.append(pair)
    scores = []
    for world, batch in worlds.items():
        runs = [p[k] for _, p in batch for k in "AB"]
        scores.append(dict(world=world, first_pair=batch[0][0], attempts=len(runs),
                           deaths=sum(r["outcome"] == DEATH for r in runs),
                           issues=sum(r["outcome"] not in (*WINS, DEATH) for r in runs),
                           boss_deaths=sum(r["outcome"] == DEATH and any(v["boss"] and v["deaths"]
                                            for v in r["visits"]) for r in runs),
                           mean_lost=round(mean(r["lost"] for r in runs), 2),
                           mean_combat_s=round(mean(r["combat"] for r in runs) / 60, 2)))
    scores.sort(key=lambda r: (-r["deaths"], r["issues"], -r["mean_lost"], r["world"]))
    data = {"all": summary(pairs), "different_choices": summary([p for p in pairs if "split_tick" in p]),
            "players": {name: summary([p for p in pairs if p["player"] == name])
                        for name in sorted({p["player"] for p in pairs})}}
    destination.mkdir(parents=True, exist_ok=True)
    tables = [
        ("worlds", scores, list(scores[0])),
        ("issues", issues, "pair side world player behavior floor room outcome sample_ticks main_goal "
                           "goal_ticks shots dealt positions".split()),
        ("upgrades", by_upgrade(pairs), "item worlds pairs A_only B_only lost_delta combat_seconds_delta".split()),
    ]
    for name, rows, columns in tables:
        with (destination / f"{name}.csv").open("w", newline="") as stream:
            writer = csv.DictWriter(stream, fieldnames=columns, lineterminator="\n")
            writer.writeheader()
            writer.writerows(rows)
    (destination / "audit.json").write_text(json.dumps(data, indent=2) + "\n")
    print(f"Verified {len(pairs)} pairs across {len(worlds)} worlds. {len(issues)} runs need review.")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("experiment", type=Path)
    parser.add_argument("--output", type=Path)
    args = parser.parse_args()
    audit(args.experiment, args.output or args.experiment / "audit")
