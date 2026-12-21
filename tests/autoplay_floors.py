"""Drive real expeditions without a display and verify floor boundaries in the input recordings."""
import csv
import json
from pathlib import Path
import subprocess
import sys
import tempfile

exe = Path(sys.argv[1]).resolve()
parent = Path(sys.argv[2])
parent.mkdir(parents=True, exist_ok=True)
fixtures = Path(__file__).resolve().parents[1] / "docs" / "autoplay"


def run(*args, expected=0):
    proc = subprocess.run([exe, "--headless", *args], text=True, capture_output=True, timeout=180)
    assert proc.returncode == expected, (args, proc.stderr, proc.stdout[-600:])
    return proc


def table(path):
    with path.open(newline="") as stream:
        return list(csv.DictReader(stream))


def recorded(path):
    rows = table(path)
    event = rows.pop()
    assert len(rows) == int(event["tick"])
    assert all(int(row["tick"]) == tick and row["segment"] == "0" for tick, row in enumerate(rows, 1))
    for before, after in zip(rows, rows[1:]):
        if before["floor"] == after["floor"]:
            continue
        assert int(after["floor"]) == int(before["floor"]) + 1
        assert before["e"] == "1" and after["room"] == "1"
        assert after["golden_key"] == "0"
        for field in ("keys", "dynamite", "wallet", "upgrades", "active_item", "active_charge"):
            assert before[field] == after[field], field
    return rows, event["event"]


with tempfile.TemporaryDirectory(dir=parent) as tmp:
    root = Path(tmp)
    for args in [("0",), ("-1",), ("9",), ("2x",), ("2", "--autoplay-floor"),
                 ("all", "--encounters", "1")]:
        run("--autoplay-floors", *args, "--output", root / "bad", expected=2)
    run("--init-experiment", root / "preset")
    path = root / "preset" / "experiment.json"
    plan = json.loads(path.read_text())
    plan.update(worlds=[6], players=["expert"], risk="cautious", candidate="A.json", floors=2)
    for invalid in [0, 9, True, 2.5, "2", "everything"]:
        path.write_text(json.dumps({**plan, "floors": invalid}))
        run("--experiment", path, "--output", root / "bad", expected=2)
    assert not (root / "bad").exists()
    path.write_text(json.dumps(plan))
    run("--experiment", path, "--output", root / "paired", "--cpu-percent", "100")
    paired, = (root / "paired").glob("experiment-*")
    result, = table(paired / "pairs.csv")
    assert result["control_identical"] == "true"
    assert result["A_end_floor"] == result["B_floors_completed"] == result["A_floor_target"] == "2"
    assert result["B_outcome"] == "Floor completed" and result["failed"] == "0"
    trace = paired / result["A_trace"]
    frames, event = recorded(trace)
    assert frames[-1]["e"] == "1" and event == result["A_outcome"]
    visits = [row for row in table(paired / "rooms.csv") if row["side"] == "A"]
    assert {row["floor"] for row in visits if row["boss"] == "true"} == {"1", "2"}
    for floor in ("1", "2"):
        group = [r for r in frames if r["floor"] == floor]
        assert len(group) == sum(int(r["ticks"]) for r in visits if r["floor"] == floor)
        assert any(r["rmb"] == "1" for r in group)
        assert any(any(r[key] == "1" for key in "wasd") for r in group)
    run("--replay", paired, "--pair", "1", "--side", "A", "--cpu-percent", "100")
    assert "0 pending" in run("--resume-experiment", paired).stdout
    print("PASS two floors, WASD, cursor, inventory, room totals, replay and resume")

    # A separate, explicitly boosted fixture can exercise native victory,
    # including the final E press, without a debug skip or invincibility.
    run("--autoplay-floors", "all", "--seed", "37", "--cpu-percent", "100",
        "--overrides", fixtures / "floors" / "transitions.json", "--output", root / "full")
    full, = (root / "full").glob("batch-*")
    summary, = table(full / "summary.csv")
    totals, = table(full / "comparison.csv")
    frames, event = recorded(full / summary["trace"])
    assert event == summary["outcome"] == "Expedition completed"
    assert totals["expeditions_completed"] == "1"
    assert totals["floors_completed"] == summary["floors_completed"] == summary["floor_target"] == "4"
    assert {r["floor"] for r in frames} == {"1", "2", "3", "4"}
    assert frames[-1]["e"] == "1" and float(frames[-1]["health"]) > 0
    print("PASS four floors and final exit with the transition preset")

    # The two first-floor witnesses enter Temple Pass from opposite sides.
    for seed in (3, 13):
        folder = root / f"temple-{seed}"
        run("--autoplay-floor", "--seed", str(seed), "--cpu-percent", "100", "--output", folder)
        batch, = folder.glob("batch-*")
        attempt, = table(batch / "summary.csv")
        rows, event = recorded(batch / attempt["trace"])
        assert event == attempt["outcome"] == "Floor completed", attempt
        assert any(r["room"] == "2" and float(r["y"]) > 3 and r["rmb"] == "1" for r in rows)
        visits = [r["room"] for i, r in enumerate(rows) if not i or rows[i-1]["room"] != r["room"]]
        i = visits.index("2")
        assert visits[i-1:i+2] == ["1", "2", "6"], visits
    print("PASS Temple Pass via both approaches")

    # The complete regression sample is in docs/autoplay/floors/affected.json.
    # Exercise representative stairs, cover, automatic purchases and a canoe landing.
    original = json.loads((fixtures / "floors" / "affected.json").read_text())
    preset = fixtures / "reward-choice" / "choices.json"
    for seed, profile in [(60037289, "beginner"), (33748096, "expert"),
                          (29123219, "average"), (72300275, "beginner"), (43046510, "beginner")]:
        assert seed in original["worlds"]
        run("--autoplay-floor", "--seed", str(seed), "--autoplay-profile", profile,
            "--autoplay-risk", original["risk"], "--overrides", preset, "--output", root / str(seed),
            "--cpu-percent", "100")
        single, = (root / str(seed)).glob("batch-*/summary.csv")
        attempt, = table(single)
        assert attempt["outcome"] in ("Floor completed", "Defeated"), attempt
        if seed == 33748096:
            assert attempt["outcome"] == "Floor completed"
    print("PASS stairs, shot clearance, shop and bank regressions")

    # These three worlds previously hit the 120 second limit in four
    # distinct recordings. Preserve the two different configurations.
    for seed, room in [(42, "5"), (715, "2")]:
        run("--autoplay-floors", "all", "--seed", str(seed), "--cpu-percent", "100",
            "--output", root / str(seed))
        batch, = (root / str(seed)).glob("batch-*")
        attempt, = table(batch / "summary.csv")
        assert int(attempt["floors_completed"]) >= 2, attempt
        assert attempt["outcome"] in ("Defeated", "Expedition completed"), attempt
        rows, _ = recorded(batch / attempt["trace"])
        assert any(row["floor"] == "2" and row["room"] == room and row["rmb"] == "1"
                   for row in rows)
        if seed == 42:
            throws = [r for r in rows if r["goal"] == "Throwing a supplied bomb"]
            assert throws and all(r["rmb"] == "1" and r["place_dynamite"] == "0" for r in throws)
            assert any(r["goal"] == "Clearing the blast" and int(r["tick"]) > int(throws[0]["tick"])
                       for r in rows)
    print("PASS pursuing spawners on floor 2 and throwing supplied bombs on floor 3")

    menus = json.loads((fixtures / "targeting" / "menus.json").read_text())
    menus.update(worlds=[7], baseline="choices.json", candidate="choices.json")
    (root / "choices.json").write_bytes(preset.read_bytes())
    (root / "menus.json").write_text(json.dumps(menus))
    run("--experiment", root / "menus.json", "--output", root / "chase", "--cpu-percent", "100")
    chase, = (root / "chase").glob("experiment-*")
    pair, = table(chase / "pairs.csv")
    assert pair["matched_until_choice"] == "true" and pair["failed"] == "0"
    for side in ("A", "B"):
        assert pair[side + "_floors_completed"] == "2", pair
        rows, event = recorded(chase / pair[side + "_trace"])
        assert event == "Floor completed"
        assert any(row["floor"] == "2" and row["room"] == "5" and float(row["damage_dealt"]) > 0
                   for row in rows)
    print("PASS moving target on both branches of the two-offer experiment")

    # The first floor-2 lock shares part of its interaction zone with an
    # earlier open trail. Repeated E there sends the player the wrong way.
    run("--autoplay-floors", "2", "--seed", "207", "--cpu-percent", "100",
        "--output", root / "overlap")
    batch, = (root / "overlap").glob("batch-*")
    attempt, = table(batch / "summary.csv")
    rows, event = recorded(batch / attempt["trace"])
    assert event == "Floor completed"
    assert any(r["floor"] == "2" and r["room"] == "1" and r["goal"] == "Opening a locked passage"
               and r["e"] == "1" and int(r["keys"]) < int(prev["keys"])
               for prev, r in zip(rows, rows[1:]))
    print("PASS overlapping open and locked passages")
