"""Integration check for native headless preset comparisons. No desktop required."""
import csv
import json
import math
from pathlib import Path
import runpy
import subprocess
import sys
import tempfile

exe = Path(sys.argv[1]).resolve()
parent = Path(sys.argv[2])
parent.mkdir(parents=True, exist_ok=True)


def run(*args, expected=0):
    result = subprocess.run([exe, "--headless", *args], capture_output=True, text=True)
    assert result.returncode == expected, (args, result.stderr, result.stdout[-800:])
    return result


def table(file):
    with file.open(newline="") as stream:
        return list(csv.DictReader(stream))


def compare(name, config):
    plan = root / "example" / "experiment.json"
    plan.write_text(json.dumps(config))
    run("--experiment", plan, "--output", root / name, "--cpu-percent", "100")
    batch, = (root / name).glob("experiment-*")
    summary, = table(batch / "pairs.csv")
    pair = json.loads((batch / "pair-1" / "result.json").read_text())
    assert summary["world"] == "42" and summary["behavior"] == "1"
    assert summary["player"] == "beginner" and summary["failed"] == "0"
    assert pair["start"]["layout"] and pair["start"]["population"] and pair["start"]["player"]
    report = (batch / "report.html").read_text(encoding="utf-8")
    data = json.loads(report.split('id="data">', 1)[1].split('</script>', 1)[0])
    assert len(data["pairs"]) == 1 and data["pairs"][0]["world"] == "42"
    rooms = table(batch / "rooms.csv")
    for side in "AB":
        trial = pair[side]
        assert trial["outcome"] == "Defeated"
        assert summary[side + "_outcome"] == trial["outcome"]
        assert (batch / trial["trace"]).is_file()
        assert json.loads((batch / trial["profile"]).read_text())["risk"] == "balanced"
        visits = [r for r in rooms if r["side"] == side]
        assert sum(int(r["deaths"]) for r in visits) == 1
        for key in ["combat", "lost", "spent", "charges", "ticks"]:
            assert sum(float(r[key]) for r in visits) == trial[key]
    return batch, pair


with tempfile.TemporaryDirectory(dir=parent) as tmp:
    root = Path(tmp)
    run("--init-experiment", root / "example")
    run("--init-experiment", root / "example", expected=2)
    path = root / "example" / "experiment.json"
    plan = json.loads(path.read_text())
    base = root / "example" / "A.json"
    original = base.read_bytes()
    run("--experiment", path, "--seed", "1", expected=2)
    for change in ({"worlds": [1, 1]}, {"behavior_seeds": []}, {"risk": "oops"},
                   {"players": ["average", "average"]}, {"worlds": [-1]}):
        path.write_text(json.dumps({**plan, **change}))
        run("--experiment", path, "--output", root / "invalid", expected=2)
    assert not (root / "invalid").exists()
    plan.update(worlds=[42], players=["beginner"])
    control, same = compare("control", {**plan, "candidate": "A.json"})
    assert same["identical"] and same["start"]["initial_hp_equal"]
    assert (control / same["A"]["trace"]).read_bytes() == (control / same["B"]["trace"]).read_bytes()
    test, pair = compare("changed", plan)
    assert (test / pair["A"]["trace"]).read_bytes() == (control / same["A"]["trace"]).read_bytes()
    assert not pair["start"]["initial_hp_equal"]
    hp = list(zip(pair["A"]["initial_hp"], pair["B"]["initial_hp"]))
    assert all(a == b or math.isclose(b, a * .9, rel_tol=1e-6) for a, b in hp)
    assert max(a for a, b in hp) == max(b for a, b in hp)
    assert base.read_bytes() == original
    manifest = json.loads((test / "manifest.json").read_text())
    assert len(manifest["changes"]) == 1 and "Ordinary enemy health" in manifest["changes"][0]
    print("PASS identical controls, HP change, paired seeds, inputs, room totals, reports and invalid plans")

    # Feed the exact recorded inputs to normal movement and mouse picking.
    run("--replay", test, "--pair", "1", "--side", "A", "--cpu-percent", "100")
    trace = test / pair["A"]["trace"]
    pristine = trace.read_bytes()
    lines = pristine.splitlines(keepends=True)
    data = lines[1].split(b",")
    data[3] = b"100"
    lines[1] = b",".join(data)
    trace.write_bytes(b"".join(lines))
    mismatch = run("--replay", test, "--pair", "1", "--side", "A", expected=1)
    assert "diverged at tick 1" in mismatch.stderr

    # A corrupted trace must invalidate the entire pair. Keep it as evidence.
    recovered = run("--resume-experiment", test, "--cpu-percent", "100")
    assert "0 pairs, 1 pending" in recovered.stdout
    assert next(test.glob("recovery-*/pair-1/A/autoplay/*.csv")).read_bytes() == b"".join(lines)
    assert next((test / "pair-1/A/autoplay").glob("*.csv")).read_bytes() == pristine
    assert "1 pairs, 0 pending" in run("--resume-experiment", test).stdout
    profile = test / "player-1.json"
    changed = json.loads(profile.read_text())
    changed["combat_ticks"] += 1
    profile.write_text(json.dumps(changed))
    run("--resume-experiment", test, expected=2)

    # Exercise the actual seed-105 trail and hold the profile and risk fixed.
    # An interrupted report with valid pairs should regenerate without playing.
    path.write_text(json.dumps({**plan, "worlds": [105]}))
    run("--experiment", path, "--output", root / "route", "--cpu-percent", "100")
    batch, = (root / "route").glob("experiment-*")
    summary, = table(batch / "pairs.csv")
    assert summary["A_outcome"] == summary["B_outcome"] == "Floor completed"
    receipt = batch / "pair-1" / "complete.json"
    before = receipt.stat().st_mtime_ns
    (batch / "report.html").unlink()
    result = run("--experiment", path, "--output", root / "route", "--cpu-percent", "100")
    assert "1 pairs, 0 pending" in result.stdout and (batch / "report.html").exists()
    assert receipt.stat().st_mtime_ns == before
    run("--replay", batch, "--pair", "1", "--side", "B", "--cpu-percent", "100")
    print("PASS seed 105, input replay, divergence detection, pair integrity and automatic resume")

    # A generated river-only route reaches the healing pedestal. Change only
    # the candidate to a shield and check the recorded keys and both replays.
    candidate = json.loads(original)
    candidate["settings"]["balance_patch"] = [
        {"op": "add", "path": "/overrides/treasure_collectible_pool", "value": 6},
        {"op": "replace", "path": "/resolved/treasure_collectible_pool", "value": 6},
    ]
    (root / "example" / "shield.json").write_text(json.dumps(candidate))
    path.write_text(json.dumps({**plan, "worlds": [715], "players": ["expert"], "risk": "cautious",
                                "candidate": "shield.json"}))
    run("--experiment", path, "--output", root / "items", "--cpu-percent", "100")
    batch, = (root / "items").glob("experiment-*")
    pair, = table(batch / "pairs.csv")
    for side, item in (("A", "45"), ("B", "58")):
        rows = table(batch / pair[side + "_trace"])
        assert pair[side + "_crossings"] == "1"
        assert pair[side + "_active_uses"] == "1"
        boarding = next(i for i, row in enumerate(rows) if row["canoe"] == "1")
        assert rows[boarding]["e"] == "1"
        assert all(row[k] == "0" for row in rows if row["goal"] == "Riding the canoe"
                   for k in ("w", "a", "s", "d", "e", "space", "rmb", "active_key", "place_dynamite"))
        press, = (r for r in rows if r["active_key"] == "1")
        assert press["active_item"] == item and press["active_charge"] == "0"
        assert any(r["reward_item"] == "isaac:collectible:" + item for r in rows)
        run("--replay", batch, "--pair", "1", "--side", side, "--cpu-percent", "100")
    print("PASS generated canoe, healing and shield traces and replays")

    # The reward comparison must reject single pedestals, tuning differences
    # and versioned plans that do not name a supported strategy.
    policy = {**plan, "version": 2, "comparison": "reward_choice", "worlds": [7, 42],
              "players": ["expert"], "baseline": "menu.json", "candidate": "menu.json"}
    menu = json.loads(original)
    menu["settings"]["balance_patch"] = [
        {"op": "add", "path": "/overrides/source_treasure_upgrade", "value": False},
        {"op": "replace", "path": "/resolved/source_treasure_upgrade", "value": False},
    ]
    (root / "example" / "menu.json").write_text(json.dumps(menu))
    for change in ({"baseline": "A.json", "candidate": "A.json"}, {"candidate": "B.json"},
                   {"comparison": "unknown"}, {"version": 1}):
        path.write_text(json.dumps({**policy, **change}))
        run("--experiment", path, "--output", root / "invalid", expected=2)
    assert not (root / "invalid").exists()
    path.write_text(json.dumps(policy))
    run("--experiment", path, "--output", root / "policy", "--cpu-percent", "100")
    batch, = (root / "policy").glob("experiment-*")
    assert (batch / "A.json").read_bytes() == (batch / "B.json").read_bytes()
    assert not json.loads((batch / "manifest.json").read_text())["control"]
    split, equal = table(batch / "pairs.csv")
    assert split["matched_until_choice"] == equal["matched_until_choice"] == "true"
    assert not equal["split_tick"] and (batch / equal["A_trace"]).read_bytes() == (batch / equal["B_trace"]).read_bytes()
    pair = json.loads((batch / "pair-1" / "result.json").read_text())
    profiles = [json.loads((batch / pair[k]["profile"]).read_text()) for k in "AB"]
    assert [p.pop("adaptive_rewards") for p in profiles] == [False, True]
    assert profiles[0] == profiles[1] and profiles[0]["adaptive_shop"]
    decisions = [pair[k]["choices"][0] for k in "AB"]
    assert [d.pop("key") for d in decisions] == [1, 2] and decisions[0] == decisions[1]
    split_at = int(split["split_tick"]) - 1
    rows = [table(batch / split[k + "_trace"]) for k in "AB"]
    assert rows[0][:split_at] == rows[1][:split_at]
    assert [r[split_at]["reward_item"] for r in rows] == decisions[0]["offers"]
    for side in "AB":
        run("--replay", batch, "--pair", "1", "--side", side, "--cpu-percent", "100")
    assert "2 pairs, 0 pending" in run("--resume-experiment", batch).stdout
    script = Path(__file__).resolve().parents[1] / "scripts" / "autoplay-reward-audit.py"
    # A trail can stall within 15 seconds. Neither the header nor the
    # terminal event belongs in the last 900 gameplay ticks.
    tail = runpy.run_path(str(script))["tail"]
    sample = [b"goal,x,z,shots,damage_dealt", b"Walking,1,1,0,0", b"Firing,2,2,1,3", b"Route stalled,,,,"]
    assert tail(sample)["sample_ticks"] == 2 and tail(sample)["dealt"] == 3
    assert tail(sample[:2] + [sample[2]] * 900 + sample[-1:])["shots"] == 900
    subprocess.run([sys.executable, script, batch], check=True)
    stats = json.loads((batch / "audit" / "audit.json").read_text())
    assert stats["all"]["menus"] == stats["all"]["pairs"] == 2
    assert stats["different_choices"]["pairs"] == 1
    assert len(table(batch / "audit" / "worlds.csv")) == 2
    assert table(batch / "audit" / "issues.csv") == []
    upgrade, = table(batch / "audit" / "upgrades.csv")
    assert upgrade["pairs"] == "1" and upgrade["item"] == decisions[0]["offers"][1]
    trace = batch / split["B_trace"]
    lines = trace.read_bytes().splitlines(keepends=True)
    lines[1] = lines[1].replace(b",0,", b",1,", 1)
    trace.write_bytes(b"".join(lines))
    audit = subprocess.run([sys.executable, script, batch], capture_output=True, text=True)
    assert audit.returncode and "diverged before" in audit.stderr
    print("PASS isolated reward choices, identical inputs up to the split, independent shop policy and replays")
