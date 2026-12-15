# Homing · walking to a room’s map pin

15 December 2026 · [Transfer plan](../../../dust_devils_transfer.md) · [Playable review](../review.html)

## Try it

Open `E:\Roughshod\canyon-transfer\homing\Play Route.cmd` on Windows. On Linux run the following command at the repository root.

```sh
python3 scripts/canyon-review.py --root build/homing --short-dev --site route
```

1. Resume with **Esc**, press **M**, select **Bandit Bluff** and press **Enter**. Watch the climb and the bridge crossing.
2. Walk a few steps away from the centre. Press **M** and click **Travel Here** with the current room selected. The cowboy should walk back to the pin.
3. Choose **Entrance** for the return. Check the one-way drop, then interrupt another walk with a movement key.

The route save starts after six clears on seed 42. Each shortcut makes a private copy. Keep the executable that created any previous live save. **Play Canyon.cmd** starts the main expedition. The river and fire scenes remain under **Play Boundary**, **Play River**, **Play Camp** and **Play Fireplaces**.

## How it works

In Dust Devils at `ffc1a9f`, the itinerary in `trail.js` includes the current site even when there are no links. The atlas permits that selection. The walk in `main.js` targets each successive room centre. In Relay the button was disabled for the current site and most ground trips stopped at a room entrance.

[CanyonRoute.hpp](../../../../src/world/CanyonRoute.hpp) ports the original half-unit, eight-direction search with separate deck and ground states, elevation and cover checks, a 1.12 distance weight, the 4,000-pop limit and 0.18-unit smoothing samples. It uses Roughshod’s fitted survey and body height. [Game.cpp](../../../../src/core/Game.cpp) checks the segments against the actual solids, barriers and water before walking them. A partial trail does not establish arrival. Roughshod can reroute to a clear pin, use an approach when the pin is blocked, or walk to the stair foot and plan again. Combat, locked passages, hidden mines and manual interruption still apply. The selected route is transient. No new settings or save fields are needed.

## Checks

* The [reference runner](../../../../scripts/canyon-motion-reference.mjs) executes the pinned Dust Devils JavaScript against the same seed 42 survey. [Linux](motion-linux.txt) and [Windows](motion-win.txt) matched 14 route lengths and 25 waypoints within 0.0000002 world units. The samples include an uphill attempt against the chute and cover on three lookouts. The 839 movement samples stayed within 0.000035 units. This comparison covers the original search before applying Roughshod’s physical restrictions.
* The [Linux arrival survey](arrivals.tsv) repeats [Relay’s ten seeds and three size settings](../relay/README.md#evidence). After clearing each floor with damage disabled, a diagnostic copy ran the actual game update loop with each public destination in order and the exit last. It checked the destination room, an idle controller and arrival within 0.1 units of every unoccupied pin. All 30 seed and size runs logged their final pass. The outer job returned signal 15 after writing the totals. Each of the 186 floor records and its expected route count was checked separately.
* The game reached 2,268 destinations across 5,760 passage legs in 3,203,642 ticks. The first implementation reached 1,627 of 1,733 clear centres. Routing around generated obstacles brought this to 1,733. The other 535 destinations had blocked centres and were checked for room arrival. A separate instrumented controller run matched the game’s per-floor counts and ticks. It used the survey path 4,581 times and the native fallback 1,180 times. One extra planning step was needed to reach a stair foot.
* The [input test](../../../../tests/canyon_completion_checks.hpp) reopens a save and uses **M**, the mouse and **Travel Here**. Checks also cover combat and hidden mine restrictions. [Linux](linux.txt) and [Windows](win.txt) each ran 13 selected tests. Separate normal-damage replays of seeds 2, 38, 42 and 81 cover 24 floors and 171 fights per desktop. For seeds 38, 42 and 81, the 767 actor observations and 36 recorded or replayed exits matched Relay on each desktop.

To compare the route algorithm directly, run this from the repository root with the Dust Devils checkout and its installed Three.js dependency available.

```sh
node scripts/canyon-motion-reference.mjs build/deathward_canyon_travel_tests ../test-isaac
```

Both desktops also passed all 30 fire contact checks, reopened five saved encounters and launched 13 private reviews. The launch checks cover both rivers, the two fire scenes and the route. The original review saves remained unchanged.

## What changed on screen

Open `sites\shore-unvisited.png` in the Windows `relay` and `homing` folders. The selected room’s **Travel Here** button now lights up gold. Every changed pixel in that pair falls inside the button, between (176, 717) and (313, 767) on the 1280 × 800 frame. Dust Devils enables this choice through `atlas.js` lines 113–116 when the itinerary exists and combat is over.

The [26 Windows pairs](captures.tsv) compare Homing with Relay. The largest mean absolute RGB difference was 0.6124 out of 255 in the boundary river map. Excluding the button area reduced its contribution to 0.0357 or less over the same canvas. The [26 desktop pairs](desktops.tsv) compare the current Windows and Linux captures. Differences include the live counter, the water and edge pixels. The [original Dust Devils map comparison](../minimap/atlas.html#map) remains available for visual review.

## Remaining review

On seed 15 at 150% size, floor eight, the [longest route calculation](timing.txt) took 157 ms during the concurrent survey. Three repeats measured 105–132 ms. An instrumented repeat spent 97 ms in the native route to the centre from room index 5 to 2. A brief pause is possible on large floors. These are Linux wall-clock samples with other work running. Check movement and responsiveness in play.
