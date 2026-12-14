"""Audit rendered actor choices in complete canyon expedition replays."""
import argparse
from collections import defaultdict
import csv
from pathlib import Path
import re


def audit(logs, out):
    groups = defaultdict(list)
    samples = []
    seeds = set()
    fights = floors = visits = 0
    for log in logs:
        lines = log.read_text(encoding="utf-8", errors="replace").splitlines()
        final = re.fullmatch(r"PASS replay seed (\d+) floors (\d+) fights (\d+) visits (\d+)", lines[-1])
        if not final or final[1] in seeds or lines.count(lines[-1].replace("replay", "record")) != 1:
            raise ValueError(f"{log} must contain one complete, distinct record and replay")
        seeds.add(final[1])
        floors += int(final[2])
        fights += int(final[3])
        visits += int(final[4])
        actors = set()
        for line in lines:
            if not line.startswith("BODY\t"):
                continue
            _, seed, depth, room, tick, entity, identity, asset, name = line.split("\t")
            key = (depth, room, entity, identity)
            if seed != final[1] or key in actors or not asset or asset == "MISSING":
                raise ValueError(f"{log} has an invalid or duplicate observation {line}")
            actors.add(key)
            samples.append((seed, depth, room, tick, entity, identity, asset, name))
            groups[(identity, name, asset)].append((seed, depth, room, tick))
        if not actors:
            raise ValueError(f"{log} is missing the actor audit")

    out.mkdir(parents=True, exist_ok=True)
    with (out / "samples.tsv").open("w", newline="", encoding="utf-8") as file:
        writer = csv.writer(file, delimiter="\t", lineterminator="\n")
        writer.writerow(["Seed", "Displayed floor", "Displayed room", "First combat tick",
                         "Entity", "Identity", "Native selection", "Mechanics name"])
        writer.writerows(samples)
    with (out / "cast.tsv").open("w", newline="", encoding="utf-8") as file:
        writer = csv.writer(file, delimiter="\t", lineterminator="\n")
        writer.writerow(["Identity", "Mechanics name", "Native selection", "Observations", "Active at entry",
                         "First seed", "Floor", "Room", "First combat tick"])
        for identity, name, asset in sorted(groups, key=lambda k: (k[2] != "procedural", -len(groups[k]), k[0])):
            group = groups[(identity, name, asset)]
            writer.writerow([identity, name, asset, len(group), sum(row[3] == "0" for row in group), *group[0]])
    remaining = [len(g) for k, g in groups.items() if k[2] == "procedural"]
    print(f"{len(seeds)} seeds, {floors} floors, {visits} visits, {fights} fights")
    print(f"{len(samples)} observations, {len(samples) - sum(remaining)} with models, "
          f"{sum(remaining)} procedural across {len(remaining)} identities")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", type=Path)
    parser.add_argument("logs", nargs="+", type=Path, help="logs from deathward_gds_tests --canyon-completion SEED")
    args = parser.parse_args()
    audit(args.logs, args.output)
