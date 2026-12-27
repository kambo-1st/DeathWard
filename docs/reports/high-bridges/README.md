# High canyon bridge studies

[Open the offline comparison](Compare.html) and select A through E or Current. Switch cameras to compare the approaches, supports and road underneath. Side by side accepts any pair. Space shows Current while held.

The five approved **visual designs** are preserved here with their [native capture source](../../../tools/high_bridges/Source/bridges.cpp). They use the existing Synty crossing parts, lamps and boulders. The number of planks follows the length of each span. Measurements below run horizontally between end posts and exclude the walk across a sandstone landing.

| Study | Timber spans in world units | Boards | Construction |
|---|---:|---:|---|
| Current | 12 | 30 | Existing high bridge |
| A | 18.4 | 45 | Offset approaches and bracing into the cliff |
| B | 16.6 + 6.4 | 58 | Turn on a sandstone outcrop |
| C | 24.2 | 59 | Long trestle with two support frames straddling a road |
| D | 9.2 | 23 | Short span with a single rail on each side |
| E | 5.5 + 7.9 + 7.0 | 52 | Two outcrops and three spans |

The captures use the game renderer at 1440 × 900 on seed 72 with the GDS preset from 0f9ff540. The player stands on the west lip. The three views use yaw and pitch of 45° and 43°, 5° and 19°, and 0° and 70°. Each design moves the cliff edges and actors **in the capture process only**. The intermediate outcrops are hand placed. These photos do not test collision, navigation or encounter behavior. The game generator and river crossings remain unchanged.

## Reproduction and checks

Run from the repository root with a Linux CMake Makefiles build of deathward and a graphics display. The rebuild needs an empty output directory. It links a separate executable in temporary RAM storage using the existing native game objects. The script patches temporary copies of two renderer files. The browser check needs Playwright and Chromium.

```sh
python3 tools/high_bridges/check.py
node tools/high_bridges/check.cjs
bash tools/high_bridges/rebuild.sh /dev/shm/roughshod-bridge-replay
diff -qr docs/reports/high-bridges/Frames /dev/shm/roughshod-bridge-replay/Frames
```

The Python check verifies the dimensions, uniqueness and construction measurements for all 18 frames. The browser check verifies full-resolution links, all views, comparison controls, keyboard interactions and six viewport widths. The archived logs keep only the relevant measurements. Native image identity can vary across graphics drivers.
