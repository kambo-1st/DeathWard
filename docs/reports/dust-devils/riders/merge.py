"""Count unresolved models in two disjoint seed surveys and the played campaigns."""
import csv
from collections import Counter
from pathlib import Path

root = Path(__file__).parent


def read(name):
    with (root / name).open(encoding="utf-8", newline="") as stream:
        return list(csv.DictReader(stream, delimiter="\t"))


def unresolved(rows, selection, count):
    names = {}
    counts = Counter()
    for row in rows:
        key = row["Identity"]
        if row[selection] == "procedural":
            names[key] = row["Mechanics name"]
            counts[key] += int(row[count])
    return names, counts


campaigns = read("cast.tsv")
names, played = unresolved(campaigns, "Native selection", "Observations")
print("Campaign observations", sum(int(r["Observations"]) for r in campaigns),
      "procedural", sum(played.values()), "identities", len(played))
surveys = []
for prefix, start in (("initial", 1), ("fresh", 65)):
    seeds = read(f"{prefix}-seeds.tsv")
    assert sorted(int(r["Seed"]) for r in seeds) == list(range(start, start + 64))
    roster = read(f"{prefix}-roster.tsv")
    identities, counts = unresolved(roster, "Selection", "Count")
    for key, name in identities.items():
        assert names.setdefault(key, name) == name
    total = sum(int(r["Actors"]) for r in seeds)
    assert total == sum(int(r["Count"]) for r in roster)
    assert sum(counts.values()) == sum(int(r["Procedural"]) for r in seeds)
    print(prefix, "floors", sum(int(r["Floors"]) for r in seeds), "actors", total,
          "procedural", sum(counts.values()), "identities", len(counts))
    surveys.append(counts)

first, fresh = surveys
with (root / "remaining.tsv").open("w", encoding="utf-8", newline="") as stream:
    writer = csv.writer(stream, delimiter="\t", lineterminator="\n")
    writer.writerow(["Identity", "Mechanics name", "Campaign observations",
                     "Seeds 1–64", "Seeds 65–128"])
    for key in sorted(names, key=lambda k: (-played[k], -first[k] - fresh[k], k)):
        writer.writerow([key, names[key], played[key], first[key], fresh[key]])
print("Distinct remaining identities", len(names), "new in the second survey",
      len(fresh.keys() - played.keys() - first.keys()))
