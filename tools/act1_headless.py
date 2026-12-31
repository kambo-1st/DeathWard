#!/usr/bin/env python3
"""Run the real Act I review executable in disposable, independent processes."""
import argparse
from collections import Counter
from concurrent.futures import ThreadPoolExecutor
import csv
from datetime import datetime, timezone
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import time

ROOT = Path(__file__).resolve().parents[1]
FIXTURES = ROOT / "tests" / "act1"
HEROES = ("rourke", "eleanor", "mercer", "campaign")
TARGET = "deathward_rourke_review"


def local_path(value):
    if os.environ.get("WSL_DISTRO_NAME") and len(value) >= 3 and value[1:3] in (":\\", ":/"):
        value = subprocess.check_output(["wslpath", "-u", value], text=True).strip()
    return Path(value)


def output_root():
    scratch = Path("F:/Roughshod" if os.name == "nt" else "/mnt/f/Roughshod")
    return (scratch if scratch.exists() else ROOT / "build") / "act1-tests" / "batches"


def read(path):
    return json.loads(path.read_text(encoding="utf-8"))


def write(path, data):
    tmp = path.with_suffix(".tmp")
    tmp.write_text(json.dumps(data, indent=2, sort_keys=True) + "\n", encoding="utf-8")
    tmp.replace(path)


def digest(data):
    return hashlib.sha256(data).hexdigest()


def build(folder, batch, jobs):
    cmake = shutil.which("cmake")
    if not cmake:
        raise RuntimeError("CMake unavailable. Set PATH or supply --binary")
    log = batch / "build.log"
    with log.open("wb") as stream:
        def invoke(*args):
            if subprocess.call([cmake, *args], cwd=ROOT, stdout=stream, stderr=subprocess.STDOUT):
                raise RuntimeError(f"Build failed. See {log}")
        if not (folder / "CMakeCache.txt").exists():
            invoke("-S", ROOT, "-B", folder, "-DCMAKE_BUILD_TYPE=Release")
        invoke("--build", folder, "--config", "Release", "--target", TARGET, "-j", str(jobs))
    return folder / ("Release/" + TARGET + ".exe" if os.name == "nt" else TARGET)


def checkout():
    def git(*args):
        return subprocess.check_output(["git", *args], cwd=ROOT, text=True,
                                       stderr=subprocess.DEVNULL).strip()
    try:
        return {"commit": git("rev-parse", "HEAD"), "changes": git("status", "--short")}
    except (OSError, subprocess.CalledProcessError):
        return {}


def seeds(values):
    picked = {}
    for value in values:
        for part in value.split(","):
            lo, sep, hi = part.partition("-")
            first, last = int(lo), int(hi if sep else lo)
            if not 0 <= first <= last < 2**64 or last - first >= 10000:
                raise ValueError(f"Invalid seed range {part}")
            picked.update(dict.fromkeys(range(first, last + 1)))
    return list(picked)


def cases(args):
    if args.replay:
        spec = read(args.replay / "case.json")
        if spec["hero"] not in HEROES or type(spec["seed"]) is not int:
            raise ValueError("Invalid replay")
        yield spec, args.replay / "start.save"
        return
    for seed in seeds(args.seeds):
        for hero in dict.fromkeys(args.heroes):
            spec = dict(version=1, hero=hero, seed=seed, oil=args.oil, report=args.report,
                        max_ticks=args.max_ticks, stuck_ticks=args.stuck_ticks)
            if hero in ("eleanor", "mercer"):
                spec["start"] = "review checkpoint" if args.checkpoints == FIXTURES else "provided checkpoint"
            else:
                spec["start"] = "fresh Fort"
            yield spec, args.checkpoints / (hero + ".fixture")


def capture(path):
    # A kill can leave an incomplete final line. Keep the last confirmed location.
    last, layouts, geometry = {}, {}, {}
    if path.exists():
        with path.open("rb") as stream:
            for line in stream:
                try:
                    row = json.loads(line)
                except (ValueError, UnicodeError):
                    continue
                last = {key: row[key] for key in ("actor", "phase", "stage", "floor", "room",
                        "ticks", "notes", "health", "position") if key in row}
                if row["event"] == "layout":
                    data = json.dumps(row["map"], sort_keys=True).encode()
                    key = f"{row['actor']}/{row['floor']}"
                    layouts[key] = digest(data)
                    if "geometry" in row:
                        geometry[key] = row["geometry"]
    return last, layouts, geometry


def combat_stats(folder):
    """Use the same trace columns for new runs and pre-existing baselines."""
    counts = dict(fights=0, clears=0, notes=0, shots=0, damage_dealt=0.0, health_lost=0.0)
    try:
        with (folder / "events.jsonl").open("rb") as stream:
            for line in stream:
                event = json.loads(line)
                kind = event["event"]
                if kind in ("cleared", "note"):
                    counts["clears" if kind == "cleared" else "notes"] += 1
                if kind != "fight":
                    continue
                counts["fights"] += 1
                trace = folder / "run" / "autoplay" / Path(event["trace"]).name
                with trace.open(newline="", encoding="utf-8", buffering=262144) as f:
                    reader = csv.reader(f)
                    header = next(reader)
                    ix = [header.index(k) for k in ("shots", "damage_dealt", "health_lost")]
                    for row in reader:
                        if row[2]:  # Skip the terminal Session event.
                            counts["shots"] += int(row[ix[0]])
                            counts["damage_dealt"] += float(row[ix[1]])
                            counts["health_lost"] += float(row[ix[2]])
    except (OSError, ValueError, IndexError, KeyError, StopIteration, csv.Error):
        return None  # An interrupted or archived run may lack the trace.
    counts["damage_dealt"] = round(counts["damage_dealt"], 3)
    return counts


def run(binary, batch, case, timeout, expected):
    saved, start = case
    spec = dict(saved)
    key = f"{spec['hero']}-{spec['seed']}"
    folder = batch / key
    folder.mkdir()
    t0 = time.monotonic()
    result = {}
    try:
        write(folder / "case.json", spec)
        if digest(binary.read_bytes()) != expected:
            raise ValueError("Executable changed during batch. Run again with a stable build")
        if spec["hero"] in ("eleanor", "mercer"):
            data = start.read_bytes()
            if "checkpoint" in spec and digest(data) != spec["checkpoint"]:
                raise ValueError("Replay checkpoint has changed")
            spec["checkpoint"] = digest(data)
            (folder / "start.save").write_bytes(data)
            write(folder / "case.json", spec)
        env = os.environ.copy()
        for name in ("DISPLAY", "WAYLAND_DISPLAY"):
            env.pop(name, None)
        with (folder / "game.log").open("wb") as log:
            proc = subprocess.run([binary, "--act1-case", folder / "case.json"], cwd=binary.parent,
                                  stdout=log, stderr=subprocess.STDOUT, stdin=subprocess.DEVNULL,
                                  timeout=timeout, env=env)
        if proc.returncode:
            status = "error" if proc.returncode == 1 else "crash"
            result = dict(status=status, reason=f"Exit {proc.returncode}, see game.log")
        else:
            result = read(folder / "result.json")
            if not result.get("status"):
                raise ValueError("Missing result status")
    except subprocess.TimeoutExpired:
        result = dict(status="wall_timeout", reason=f"Watchdog after {timeout}s")
    except (ValueError, OSError) as exc:
        result = dict(status="error", reason=str(exc))
    last, layouts, geometry = capture(folder / "events.jsonl")
    if "ticks" not in result:
        result.update(last)
    row = dict(case=spec, key=key, layouts=layouts, geometry=geometry, watchdog=timeout,
               seconds=round(time.monotonic() - t0, 3), **result)
    if result["status"] in ("death", "complete", "timeout", "stuck", "controller", "navigation", "progression"):
        row["combat"] = combat_stats(folder)
    write(folder / "outcome.json", row)
    print(f"{key}  {row['status']}  {location(row)}  {row['reason']}", flush=True)
    return row


def location(row):
    actor = row.get("actor", row["case"]["hero"])
    if "floor" in row:
        return f"{actor} F{row['floor']} R{row['room']} {row['phase']}"
    return f"{actor} {row.get('phase', 'startup')} stage {row.get('stage', '?')}"


def reached_fourth(row):
    # A continuous run counts once, even when several riders reach this floor.
    return any(key.endswith("/4") for key in row["layouts"])


def rates(rows):
    return {hero: {"completed": sum(r["status"] == "complete" for r in group),
                   "fourth": sum(map(reached_fourth, group)), "attempts": len(group),
                   "outcomes": dict(Counter(r["status"] for r in group))}
            for hero in HEROES if (group := [r for r in rows if r["case"]["hero"] == hero])}


def compare(rows, old, old_watchdog=None):
    before = {r["key"]: r for r in old}
    changes = {}
    for row in rows:
        prev = before.get(row["key"])
        if not prev or prev["case"] != row["case"]:
            continue
        if prev.get("watchdog", old_watchdog) != row.get("watchdog"):
            continue
        a, b = prev["layouts"], row["layouts"]
        g, h = prev.get("geometry", {}), row.get("geometry", {})
        fields = ("status", "reason", "actor", "phase", "stage", "floor", "room", "ticks", "health",
                  "notes", "decisions", "completed", "position")
        changes[row["key"]] = dict(
            fourth_before=reached_fourth(prev), fourth_after=reached_fourth(row),
            before=prev["status"], after=row["status"], previous_location=location(prev),
            location=location(row), changed=[k for k in fields if row.get(k) != prev.get(k)],
            changed_layouts=sorted(k for k in a.keys() & b.keys() if a[k] != b[k]),
            changed_geometry=sorted(k for k in g.keys() & h.keys() if g[k] != h[k]),
            only_before=sorted(a.keys() - b.keys()), only_after=sorted(b.keys() - a.keys()))
    return changes


def previous(args, rows):
    if args.baseline == "none":
        return None, {}
    if args.baseline != "auto":
        paths = [local_path(args.baseline) / "summary.json"]
    elif args.replay:
        # A finished case is replayable even if the rest of the batch was interrupted.
        folder = args.replay
        if (folder / "outcome.json").exists():
            return str(folder.parent), compare(rows, [read(folder / "outcome.json")],
                                               read(folder.parent / "build.json")["watchdog"])
        paths = [folder.parent / "summary.json"]
    else:
        paths = sorted(args.output.glob("*/summary.json"), reverse=True)
    best = None, {}
    for path in paths:
        if not path.exists() and args.baseline == "auto":
            continue
        old = read(path)
        matches = compare(rows, old["rows"], old["build"]["watchdog"])
        if len(matches) == len(rows) or args.baseline != "auto":
            return str(path.parent), matches
        if len(matches) > len(best[1]):
            best = str(path.parent), matches
    return best


def compare_combat(rows, baseline, comparison):
    # Read old traces only for matched cases, never during baseline selection.
    for row in rows:
        key = row["key"]
        if key not in comparison or not row.get("combat"):
            continue
        old = combat_stats(Path(baseline) / key)
        if old is not None:
            comparison[key]["combat"] = {"before": old, "after": row["combat"]}


def summary(batch, results):
    lines = ["Act I headless", "Independent starts use Fort checkpoints for Eleanor and Mercer.",
             "Only campaign counts a continuous Act I clear.", ""]
    for hero, counts in results["rates"].items():
        n, total = counts["completed"], counts["attempts"]
        lines.append(f"{hero:9} {n}/{total} completed ({100*n/total:.1f}%)"
                     f"   {counts['fourth']}/{total} reached floor 4")
    failures = {}
    for row in results["rows"]:
        if row["status"] != "complete":
            group = (row["status"], location(row))
            failures.setdefault(group, []).append(row["key"])
    if failures:
        lines.extend(["", "Most frequent stops"])
        for (status, where), keys in sorted(failures.items(), key=lambda item: -len(item[1]))[:8]:
            suffix = f" and {len(keys)-4} more" if len(keys) > 4 else ""
            lines.append(f"{status} at {where}  ({', '.join(keys[:4])}{suffix})")
        lines.append("Bot outcomes alone do not prove a game defect.")
    if results["baseline"]:
        pairs = results["comparison"]
        changed = [key for key, c in pairs.items() if c["changed"]]
        maps = [key for key, c in pairs.items() if c["changed_layouts"] or c["changed_geometry"]]
        wins = lambda side: sum(c[side] == "complete" for c in pairs.values())
        lines += ["", f"Compared with {results['baseline']}",
                  f"{len(pairs)} matched. Completions {wins('before')} -> {wins('after')}. "
                  f"{len(changed)} changed results. {len(maps)} cases with map changes."]
        if pairs:
            def survival(side):
                counts = Counter(pair[side] for pair in pairs.values())
                fourth = sum(pair["fourth_" + side] for pair in pairs.values())
                return (f"{fourth} reached floor 4, {counts['death']} deaths, "
                        f"{counts['timeout']} timeouts, {counts['wall_timeout']} watchdogs")
            lines.append(f"{survival('before')} -> {survival('after')}")
        combat = [c["combat"] for c in pairs.values() if "combat" in c]
        if combat:
            def totals(side):
                stats = Counter()
                for c in combat:
                    stats.update(c[side])
                return (f"{stats['clears']}/{stats['fights']} fights cleared, "
                        f"{stats['health_lost']:g} health lost, {stats['notes']} notes")
            lines.append(f"{len(combat)} trace pairs  {totals('before')} -> {totals('after')}")
        for key in list(dict.fromkeys(changed + maps))[:8]:
            c = pairs[key]
            fields = ", ".join(c["changed"])
            lines.append(f"{key}  {c['before']} {c['previous_location']} -> {c['after']} {c['location']}"
                         + (f"  ({fields})" if fields else "")
                         + (f"  layout {', '.join(c['changed_layouts'])}" if c["changed_layouts"] else "")
                         + (f"  geometry {', '.join(c['changed_geometry'])}" if c["changed_geometry"] else ""))
    lines += ["", f"Details and replays in {batch}"]
    return "\n".join(lines) + "\n"


def positive(value):
    n = int(value)
    if not 0 < n <= 2**31 - 7:
        raise argparse.ArgumentTypeError("Expected a positive 32-bit value")
    return n


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--seeds", nargs="+", default=["3"], help="e.g. 3 12 20-25 or 3,12")
    parser.add_argument("--heroes", nargs="+", choices=HEROES, default=HEROES)
    parser.add_argument("--oil", choices=("save", "spend"), default="save")
    parser.add_argument("--report", choices=("amend", "draft"), default="amend")
    parser.add_argument("--jobs", type=positive, default=3)
    parser.add_argument("--max-ticks", type=positive, default=500000)
    parser.add_argument("--stuck-ticks", type=positive, default=480)
    parser.add_argument("--timeout", type=positive, help="Watchdog seconds per case (default 1800)")
    parser.add_argument("--output", type=local_path, default=output_root(), help="Parent for a new timestamped batch")
    parser.add_argument("--checkpoints", type=local_path, default=FIXTURES)
    parser.add_argument("--replay", type=local_path, help="Reuse a case directory's exact inputs")
    parser.add_argument("--baseline", default="auto", help="Prior batch, auto (most matches, newest first), or none")
    parser.add_argument("--build-dir", type=local_path, default=ROOT / "build")
    parser.add_argument("--binary", type=local_path, help="Skip build and use this executable")
    parser.add_argument("--fail-on-death", action="store_true")
    args = parser.parse_args()
    if args.timeout is None:
        args.timeout = read(args.replay.parent / "build.json")["watchdog"] if args.replay else 1800
    args.output = args.output.resolve()
    if args.baseline not in ("auto", "none"):
        read(local_path(args.baseline) / "summary.json")
    todo = list(cases(args))
    batch = args.output / datetime.now(timezone.utc).strftime("%Y%m%dT%H%M%S.%fZ")
    batch.mkdir(parents=True)
    print(f"Act I batch {batch}", flush=True)
    binary = args.binary.resolve() if args.binary else build(args.build_dir.resolve(), batch, args.jobs)
    meta = dict(checkout=checkout(), binary=str(binary), sha256=digest(binary.read_bytes()),
                watchdog=args.timeout, count=len(todo))
    write(batch / "build.json", meta)
    with ThreadPoolExecutor(max_workers=args.jobs) as pool:
        rows = list(pool.map(lambda case: run(binary, batch, case, args.timeout, meta["sha256"]), todo))
    baseline, comparison = previous(args, rows)
    compare_combat(rows, baseline, comparison)
    results = dict(version=1, build=meta, baseline=baseline, comparison=comparison, rows=rows, rates=rates(rows))
    report = summary(batch, results)
    (batch / "summary.txt").write_text(report, encoding="utf-8")
    write(batch / "summary.json", results)
    print(report)
    accepted = {"complete"} if args.fail_on_death else {"complete", "death"}
    return int(any(r["status"] not in accepted for r in rows))


if __name__ == "__main__":
    try:
        sys.exit(main())
    except (OSError, ValueError, RuntimeError, KeyError) as error:
        sys.exit(f"Act I runner failed. {error}")
