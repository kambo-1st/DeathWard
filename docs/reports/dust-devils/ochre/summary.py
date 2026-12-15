"""Summarize matched actor brightness, surroundings and local contrast."""
import csv
from pathlib import Path
import statistics
import sys

with (Path(sys.argv[1]) / sys.argv[2]).open() as stream:
    rows = list(csv.DictReader(stream, delimiter="\t"))
for group in ["camera", "visibility", "outlaw", "firelight", "actors"]:
    samples = [row for row in rows if row["group"] == group]
    for tag in ["before", "linux", "win"]:
        def difference(key):
            return [abs(float(r["source_"+key]) - float(r[tag+"_"+key])) for r in samples]

        errors = difference("gap")
        reversed_views = [r["view"] for r in samples
                          if float(r["source_gap"]) * float(r[tag+"_gap"]) < 0]
        print(f"{group:10} {tag:7} {len(samples)} views   mean absolute error in body "
              f"{statistics.mean(difference('body')):.3f}, surround {statistics.mean(difference('surround')):.3f}, "
              f"contrast {statistics.mean(errors):.3f}, within 3 levels {sum(v<=3 for v in errors)}, "
              f"direction reversed {len(reversed_views)}")
        largest = sorted(range(len(errors)), key=errors.__getitem__, reverse=True)[:5]
        print("   largest differences", ", ".join(samples[i]["view"]+f" {errors[i]:.2f}" for i in largest))
        if reversed_views:
            print("   reversed", ", ".join(reversed_views))
