"""Standard-library checks for the batch driver, with no game or personal saves."""
from pathlib import Path
import json
import subprocess
import sys
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "tools"))
import act1_headless as runner


class BatchTests(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name)
        self.binary = self.root / "game"
        self.binary.write_bytes(b"test")
        self.sha = runner.digest(b"test")
        self.spec = dict(version=1, hero="eleanor", seed=3, oil="save", report="amend",
                         max_ticks=500000, stuck_ticks=480, start="review checkpoint")
        self.start = self.root / "eleanor.fixture"
        self.start.write_bytes(b"checkpoint")

    def test_seed_selection(self):
        self.assertEqual(runner.seeds(["0,3-5", "4", "12"]), [0, 3, 4, 5, 12])
        for bad in ["-3", "7-2", str(2**64), "3,"]:
            with self.assertRaises(ValueError):
                runner.seeds([bad])

    def execute(self, status, spec=None, start=None):
        def simulate(command, **kwargs):
            folder = command[-1].parent
            self.assertNotIn("DISPLAY", kwargs["env"])
            self.assertEqual((folder / "start.save").read_bytes(), b"checkpoint")
            row = dict(actor="eleanor", floor=2, room=7, phase="combat", ticks=890)
            event = dict(row, event="layout", map={"rooms": [3]}, geometry=11)
            (folder / "events.jsonl").write_text(json.dumps(event) + '\n{"room":')
            if status == "timeout":
                raise subprocess.TimeoutExpired(command, 1)
            if status == "crash":
                return SimpleNamespace(returncode=-11)
            runner.write(folder / "result.json", dict(row, status=status, reason="test"))
            return SimpleNamespace(returncode=0)

        batch = self.root / status
        batch.mkdir()
        with patch.object(runner.subprocess, "run", side_effect=simulate):
            return runner.run(self.binary, batch, (spec or self.spec, start or self.start), 1, self.sha)

    def test_watchdog_crash_and_last_location(self):
        for stop, expected in (("timeout", "wall_timeout"), ("crash", "crash")):
            result = self.execute(stop)
            self.assertEqual(result["status"], expected)
            self.assertEqual(runner.location(result), "eleanor F2 R7 combat")
            self.assertEqual(result["geometry"], {"eleanor/2": 11})

    def test_replay_preserves_start_and_rejects_drift(self):
        row = self.execute("death")
        case = self.root / "death" / row["key"]
        spec, start = next(runner.cases(SimpleNamespace(replay=case)))
        self.assertEqual(spec, row["case"])
        self.assertEqual(start.read_bytes(), self.start.read_bytes())
        start.write_bytes(b"changed")
        self.assertEqual(self.execute("retry", spec, start)["status"], "error")
        self.assertEqual(self.start.read_bytes(), b"checkpoint")

    def test_compare_like_for_like_and_separate_terrain(self):
        old = self.execute("death")
        new = dict(old, status="complete", room=9, geometry={"eleanor/2": 12},
                   layouts={**old["layouts"], "eleanor/3": "extra"})
        diff = runner.compare([new], [old])[old["key"]]
        self.assertEqual(diff["changed_layouts"], [])
        self.assertEqual(diff["changed_geometry"], ["eleanor/2"])
        self.assertEqual(diff["only_after"], ["eleanor/3"])
        self.assertIn("status", diff["changed"])
        for field in ("report", "oil", "checkpoint", "max_ticks", "stuck_ticks"):
            other = dict(new, case={**new["case"], field: "changed"})
            self.assertEqual(runner.compare([other], [old]), {})

    def test_campaign_completion_is_separate(self):
        solo = self.execute("complete")
        campaign = dict(solo, case={"hero": "campaign"}, status="death", completed=["rourke"])
        rates = runner.rates([solo, campaign])
        self.assertEqual(rates["campaign"]["completed"], 0)
        self.assertEqual(rates["eleanor"]["completed"], 1)

    def test_floor_coverage_uses_observed_layouts_once_per_case(self):
        early = self.execute("death")
        self.assertFalse(runner.reached_fourth(dict(early, floor=4)))
        later = dict(early, layouts={"rourke/4": "a", "eleanor/4": "b"})
        diff = runner.compare([later], [early])[early["key"]]
        self.assertFalse(diff["fourth_before"])
        self.assertTrue(diff["fourth_after"])
        campaign = dict(later, case={"hero": "campaign"}, completed=["rourke"])
        self.assertEqual(runner.rates([campaign])["campaign"]["fourth"], 1)

    def test_combat_metrics_read_legacy_traces_without_editing_baseline(self):
        case = self.root / "eleanor-3"
        traces = case / "run" / "autoplay"
        traces.mkdir(parents=True)
        events = [dict(event="fight", trace="a.csv"), dict(event="cleared"), dict(event="note")]
        (case / "events.jsonl").write_text("".join(json.dumps(e) + "\n" for e in events))
        trace = traces / "a.csv"
        trace.write_text("tick,segment,room,shots,health_lost,damage_dealt,event\n"
                         "1,0,1,1,0,3.5,\n2,0,1,0,1,0,\n2,0,,,,,Encounter cleared\n")
        previous = runner.combat_stats(case)
        self.assertEqual(previous, dict(fights=1, clears=1, notes=1, shots=1,
                                        damage_dealt=3.5, health_lost=1))
        current = dict(previous, health_lost=0)
        pairs = {case.name: {}}
        runner.compare_combat([dict(key=case.name, combat=current)], self.root, pairs)
        self.assertEqual(pairs[case.name]["combat"], dict(before=previous, after=current))
        self.assertEqual(runner.combat_stats(case), previous)
        trace.unlink()
        self.assertIsNone(runner.combat_stats(case))

    def test_automatic_baseline_uses_newest_full_match(self):
        row = self.execute("death")
        second = dict(row, key="eleanor-12", case={**row["case"], "seed": 12})
        args = SimpleNamespace(baseline="auto", output=self.root, replay=None)
        for name, rows in (("01", [row, second]), ("02", [row, second]), ("03", [row])):
            folder = self.root / name
            folder.mkdir()
            runner.write(folder / "summary.json", dict(rows=rows, build={"watchdog": 1}))
        (self.root / "04").mkdir()  # Incomplete batch.
        baseline, pairs = runner.previous(args, [row, second])
        self.assertEqual(baseline, str(self.root / "02"))
        self.assertEqual(len(pairs), 2)
        self.assertFalse(runner.compare([dict(row, watchdog=10)], [row]))

    def test_progression_failure_includes_case_and_location(self):
        row = self.execute("progression")
        results = dict(rows=[row], rates=runner.rates([row]), baseline=None)
        text = runner.summary(self.root, results)
        self.assertIn("0/1 completed", text)
        self.assertIn("progression at eleanor F2 R7 combat  (eleanor-3)", text)

    def test_changed_binary_does_not_run(self):
        self.binary.write_bytes(b"rebuilt")
        row = self.execute("complete")
        self.assertEqual(row["status"], "error")
        self.assertIn("Executable changed", row["reason"])


if __name__ == "__main__":
    unittest.main()
