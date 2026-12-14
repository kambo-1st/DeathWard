# Banks · river contact and roads

**Playable in the main game on Linux and Windows, 14 December.** Open `%LOCALAPPDATA%\Roughshod\canyon-transfer\banks\Play River.cmd` or run `python3 scripts/canyon-review.py --site ford`. Press **Esc**. Walk from clearing 5 to 13, holding diagonally against one rail until the path opens onto sand. Try the opposite rail on the way back. After visiting both banks, open **M** and select the return route. Each launch uses a private copy of the saved expedition. Earlier builds retain their own saves.

[Compare the source and main game](../ford/compare.html#deck) · [Check the map](../ford/river-map.webp) · [Change and export river eligibility](../river/README.md)

## The rail exit

[The original comparison](before.txt) found 33 diagonal paths that departed from Dust Devils at a rail end. A movement step is at most 0.15 units before projection. Where the last bridge circle meets the bank, projection onto the bank can make the displacement longer. Roughshod then tested the straight chord between the two points. Its midpoint could lie just outside either walkable curve. Rejecting that chord caused an unwanted sideways correction.

[Movement](../../../../src/world/Dungeon.cpp) now uses the projected endpoint of that single step at the water's edge. Both endpoints must lie in the surveyed walkable area. The displacement is bounded by twice the step size. The full segment is still tested against gates, obstacles, pedestals, carts and changes of floor. Pathfinding and unprojected moves keep the water and terrain sweeps. The seed 42, 14-room, 150% regression checks the exit after 80 inputs, including the formerly rejected step 71.

[The reference runner](../../../../scripts/canyon-motion-reference.mjs) executes `inside`, `constrain`, `stepFloor` and `moveGround` from Dust Devils at `ffc1a9f`. It supplies the same ground survey and movement inputs to both games. This tests movement for configurable Roughshod layouts. The comparison does not imply identical floor graphs. [Linux](linux.txt) and [Windows](windows.txt) each passed the following checks.

* Eight bridges at 75%, 110%, 111% and 150%. All 159,840 quarter-unit samples inside the sheet matched the source. Of these, 134,953 were blocked and 24,887 were on the walking strip or its approaches. The only open samples at midstream were on the bridge.
* All 12,800 steps on 192 paths stayed within 0.0002 units of the source. Maximum displacement error fell from 0.112857 to 0.000037 units. The earlier 839 movement inputs across the trestle, stairs, cover and chute still passed.
* 96 complete crossing walks, 128 lateral moves and returns, 128 checks of combat seals from both directions and 64 locked routes. The map return after loading the saved game also passed.
* A fresh [scene comparison](screens.txt) matched 605 source components. All three source frames and all four native views on each desktop matched their earlier captures outside the FPS counter. Native images are compared with the previous build **on the same desktop**. Windows and Linux rasterization differ. The [existing cliff precision limits](../ford/README.md#cliff-silhouette) and differences in shading and props remain.

## Original canyon missions

The older boundary and interior rivers retain their generator. A road could aim through a shop cart or use a temporary treasure location. [The planner](../../../../src/world/CanyonRoad.cpp) now uses the pedestal's final footprint in its private navigation copy. It prefers ordinary through roads in seeded order. If none fit, it may end on the gate side of the occupied centre. It still rejects unsafe terrain, including river shoulders.

[Seeds 0–111](roads.tsv) retained identical terrain and river fingerprints against `bf1d8489`. All 96 existing repeatable roads matched. Eleven roads that changed after pedestal placement now repeat. Three additional layouts gained roads. Seeds 15 and 27 still omit the optional track. All 112 replans match. The table uses 64-bit FNV-1a on native Linux values. Terrain includes heights, floor cells, river kind, room indices and river point positions and widths. Road includes room and passage indices, point positions, widths and distance along the track. Room entries are one-based room number followed by the numeric kind.

The old bank and dungeon tests started or ended inside a solid fixture. The tests now require access to the bank from the room entry and an interior or interaction point, including the return. Passage tests prove that both approaches work before sealing a room. Fixture centres stay solid. The 14 road cases, five boundary rivers, six interior rivers and generated dungeon checks passed on both desktops.

## Regressions and remaining review

[13 Linux suites](ctest.txt) passed. [Recordings and replays](replays.txt) for seeds 42, 43 and 5 matched the previous River build across 18 floors, 128 fights, 217 visits and 700 actor records. Columns are previous Linux, current Linux, previous Windows and current Windows. Nonempty event groups use SHA-256 with a newline per row. The [earlier 17-seed run](../ford/replays.tsv) belongs to Ford. [Fresh launches, restored river choice and exported settings](launches.txt) passed on both desktops.

The visual check at play speed remains open. On the expedition map, **River crossing** permits the bridge where a suitable southbound trail exists. It does not force a new connection. The scan found 400 suitable links in 1,680 layouts. Dust Devils uses a fixed pair. For a known wet start use `python3 scripts/canyon-review.py --layout 42-14-110`. For the dry control append `--river off`.

## Repeat the checks

Use a fresh output directory and the donor checkout with its dependencies installed.

```sh
ctest --test-dir build -R '^(canyon_(junction|crossing|encounter|atlas|floor|mines|expedition|roads|rivers|ford|travel|fire_walk)|generated_dungeons)$' --output-on-failure
node scripts/canyon-motion-reference.mjs build/deathward_canyon_travel_tests ../test-isaac --ford
node scripts/canyon-motion-reference.mjs build/deathward_canyon_travel_tests ../test-isaac
build/deathward_gds_tests --canyon-ford build/bank-review
node scripts/canyon-ford-reference.mjs build/bank-review ../test-isaac
```
