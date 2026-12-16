# Switchyard · Walking all the way to Clearing 5

On two large layouts the player stopped at the bottom of the chute, about 27 units short of the selected map pin. The player now walks around the rocks after landing. A single selection is enough.

## Try the trip

Open `E:\Roughshod\canyon-transfer\switchyard\Play Descent.cmd` or run `python3 scripts/canyon-review.py --site descent --short-dev` on Linux. Press **Esc**, then **M**. Click the lower checkmark and press **Enter** once. Watch the cowboy pass the landing and walk into the gap near the river.

This checkpoint skips the two encounters at the ends of the chute. It opens a private copy of a paused save on seed 18 with nine rooms, size 150% and a fixed width setting of 20 tiles. **Play Canyon.cmd** starts or resumes the normal seed 42 campaign. **Review.html** in the same folder covers all ten decisions.

## What changed

When the initial path could only reach a doorway, the map controller counted entering the correct room as reaching its centre. On seeds 18 and 172 a second request from the landing found a clear ground route. [The controller](../../../../src/core/Game.cpp) now checks the route again after this fallback if the centre is free. Occupied pins retain their existing approach. No new settings, changes to collision, teleports or extra input are involved.

| Check | Before | After |
| --- | --- | --- |
| Linux walk through 354 floors | 3,263 of 3,265 free pins reached | 3,265 of 3,265 within 0.1 units |
| Seed 18, first floor regression | Stopped 26.648 units short | 0.0128 units short in 478 ticks |
| Seed 172, first floor | 26.682 units short in the sweep | 0.0300 units short in 479 ticks in the focused test |

The [before and after sweep](arrivals.tsv) ran 20 seeds at 75%, 110% and 150%. It copied each cleared floor into the actual game, walked to public rooms in index order and returned to the boss room. It used debug clears and invulnerability to isolate navigation. Of 4,284 destinations over 10,770 connections, 1,019 had occupied pins. For those we checked arrival in the right room and a complete stop. On 352 floors the counts and total elapsed ticks were unchanged. The two changed floors took 19 and 51 extra ticks across their round trips.

The permanent [floor checks](../../../../tests/canyon_floor_checks.hpp) start at the centre of the plateau. The [checkpoint test](../../../../tests/canyon_site_checks.hpp) reopens a save and sends real map inputs. It records the selection, landing and final position and verifies clear count, keys and travel state. Its first attempt sent M during the resume guard. The test now waits for input readiness. Both desktops reached the same position in 478 ticks. [Failure traces and final checks](checks.txt)

## Matched map views

| Dust Devils map code | Roughshod on Linux | Roughshod on Windows |
| --- | --- | --- |
| [![Dust Devils on the seed 18 survey](descent-source.png)](descent-source.png) | [![Reopened Linux save](descent-linux.png)](descent-linux.png) | [![Windows map selection](descent-map.png)](descent-map.png) |

The [reference renderer](../../../../scripts/canyon-atlas-reference.mjs) used Dust Devils at `ffc1a9f`, the seed 18 graph and the same Roughshod terrain capture at 1280 × 800. The run selected the lower clearing and the current room in turn. This isolates map rendering. It does not compare the underlying landscapes. The objective text and typography belong to each game.

The [27 projected points](reference.json) agreed within 0.00013 survey pixels. The [route measurement](../../../../scripts/canyon-route-metrics.py) subtracted each unselected view, masked pins and used the existing 12-level threshold. Across 657 changed pixels, mean absolute RGB error was 0.862 out of 255. Overlap was 97.56% with the shadow and 95.61% for the light stroke. The source and native shadows still differ.

The Linux input capture matched the reopened view below the top 24 rows. The Windows capture differed from Linux there at 501 pixels by at most six levels per channel. The frame counter in these scripted captures has no timing significance.

To repeat the measurement from the repository root, use the saved [graph](drop-1280.json), [native control](drop-1280-off-roughshod.png) and [browser control](drop-1280-off-source.png). The 27-point count applies to this seed only. The standard seed 42 test retains its 43-point check.

```python
import json, runpy, shutil, tempfile
from pathlib import Path

folder = Path("docs/reports/dust-devils/switchyard")
name = "drop-1280"
meta = json.loads((folder / "reference.json").read_text())[name]
assert meta["points"] == 27
tools = runpy.run_path("scripts/canyon-route-metrics.py")
tools["ROUTES"]["drop"] = 27
with tempfile.TemporaryDirectory() as output:
    root = Path(output)
    for path in folder.glob("drop-1280*"):
        shutil.copyfile(path, root / path.name)
    for app, side in [("linux", "roughshod"), ("source", "source")]:
        shutil.copyfile(folder / f"descent-{app}.png", root / f"{name}-atlas-{side}.png")
    print(tools["measure"](root, root, name, meta))
```

## Campaign and build checks

[Linux](linux.txt) and [Windows](win.txt) each passed 26 canyon tests, save and visitor checks, 11 reopened previews and 21 launch checks. Five normal-damage campaigns per desktop covered 32 floors, 229 fights and 388 public room visits. Recorded encounter bodies, exits and the available entry and resumed-clear records matched Inkwell. The contact checks include a lit fire taking one half-heart from the player and ten HP from a spider.

The separate [movement comparison](../../../../scripts/canyon-motion-reference.mjs) passed 14 routes and 839 movement samples on each desktop. It checks the source search and movement before Roughshod handles native obstacles. The campaign checks do not establish visual parity or human difficulty acceptance.

[Review all ten areas](../review.html) · [Transfer plan](../../../dust_devils_transfer.md)
