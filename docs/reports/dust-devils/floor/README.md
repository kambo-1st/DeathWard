# First generated canyon floor

**Linux review, 13 December 2026.** The [transfer plan](../../../dust_devils_transfer.md) now has a playable generated opening floor. This is a review milestone. Visual acceptance, further elevation work, complete map behaviour and campaign integration remain open.

```sh
./build/deathward --short-dev --canyon-floor
```

[Walkthrough and Game Tuning controls](../../../short_development_mode.md#generated-canyon-floor) · [Cliff comparison](../cliffs/compare.html) · [Automated checks](../../../../tests/canyon_floor_checks.hpp)

![Seed 42 entrance with wagon and native ground](entrance.png)

## Route on seed 42

![The terrain survey with developer reveal enabled](map.png)

- **1 → 5** follows the trail under the occupied bridge. The stairs from **5** lead to **3**, the deck leads to **4** and the one-way chute returns to **1**.
- **1 → 2 → 6 → 5 → 1** is the ground loop. Room **6** has a swarm of twenty bees at the normal population setting. The exhibition multiplier produced eighty during early testing. Generated floors now default to one copy. Both fixed reviews and the existing booth mode keep their own settings.
- **7** is the shop, **8** holds the treasure and **9** is the [boss encounter](boss.png). The exit requires collecting the boss reward. This mode ends after the first floor.

The capture harness draws selected frames and skips rendering during the walk. Its FPS indicator includes this gap and asset initialization. It does not measure live gameplay speed.

## Implementation and evidence

[Generation](../../../../src/world/CanyonPlan.hpp) uses Dust Devils `trail.js` at `ffc1a9f` for frontier growth, loops, grid spacing, jitter, bends and widths. The room budget and service roles are Roughshod adaptations. The two upper encounters count toward the total. The generator reserves reachable leaves for the boss, shop and one or two upgrades and selects a vertical link for the trestle. It shifts entire rows and columns as the user changes room dimensions. [Terrain and connections](../../../../src/world/CanyonJunction.cpp) share one basin. Roads use separate lengths and endpoints so the last point of one road cannot paint a track to the start of another.

The fixed [cliff audit](../cliffs/README.md) was repeated after the survey and sand shader changes. All ten camera comparisons and eight geometry checks passed. The results only cover the controlled fixtures. The generated plan has a different room budget, layout and contents from the original seed 42 Dust Devils map.

The integration test walks from one door approach to the other under the bridge, accumulates actual player movement clipped to the two room envelopes and checks that the far encounter activates. The underpass length changed by less than 0.013 world units across the four tested sizes.

| Scale | Walked between room edges |
| --- | ---: |
| 75% | 14.0391 |
| 110% | 14.0313 |
| 111% | 14.0310 |
| 150% | 14.0262 |

- The test visits every room through its physical approach, uses automatic map travel around the loop, checks the upper save slot, takes the boss reward and reaches the exit. The final run cleared every encounter with ordinary firing and test invulnerability. Earlier checks skipped some fights using developer clearance. The final run fired 12 shots in **5**, 12 in **3**, 20 in **4**, 12 in **2**, 51 in **6** and 98 in **9**. The boss notice showed the tactical warning without the controller name. Difficulty without invulnerability and shop transactions remain open.
- In the running game the test changes room count from 9 to 15, checks staged and live-only application, saves a 15-room 2× experiment and reloads it on retry and in a new game instance. The [larger survey](map-fifteen.png) excludes a detached mine pocket. Secret rooms consume part of the room budget. Their absence from the public map must not disclose a gap in its numbering.
- A separate run built 28 floors with a mix of seeds, all seven counts, four population levels and minimum and maximum nominal room spans. The pathfinder checked 360 surface connections. It tested both directions except for the one-way chute and temporarily lifted locks for geometry checks. These are path checks, separate from the seed 42 gameplay walk.
- The 15-room test exposed the legacy 2,200-prop cutoff. It could drop most of the second vegetation pass. The canyon uses the bounded sample count for each clearing instead. The live renderer reported 0 plants at 0%, 1,781 at 250% and 3,595 at 500%. Every room had scenery at each of those settings. Matching the complete Dust Devils placement distribution is a separate check.
- The initial survey applied the gameplay fog at a distance of 300 units. The resulting cliffs appeared solid orange. The renderer now follows `main.js` → `surveyMap` and disables this haze and gameplay distance culling for the atlas, frames the shadow camera to the survey and keeps the grid edge out of view.
- A sharp diagonal across the starting sand persisted with postprocessing disabled. Rendering the material layers separately isolated it to the broad ground noise. [GroundSurface](../../../../src/render/GroundSurface.cpp) now adds neighbouring grid offsets as integers before hashing. The existing sand palette, tracks and ordinary renderer remain in place.

## Larger layout

The [newest layout and route](../lookouts/README.md) include three further elevated fights. The initial 15-room map and trace on this page predate that change. The same saved experiment loads the new layout.

The [saved 15-room experiment](fifteen.json) uses 2× population. Its saved frame cap is uncapped. This example overrides it for the current launch.

```sh
./build/deathward --short-dev --canyon-floor --seed 42 --overrides docs/reports/dust-devils/floor/fifteen.json --fps-cap 60
```

## Recorded checks

The [playthrough trace](playthrough.txt) uses zero-based room indices internally. Add one for the map numbers on the default route. The [28-floor table](routes.csv) lists every seed, scale, population and number of passages checked. All [five focused suites](suite.txt) and the standard booth regression passed. The desktop executable also opened the exported 15-room experiment via `--overrides`, drew 1,781 plants at 250% and closed cleanly. The campaign schema check still reports 236 records and 2,457 fields.

## Reproduce

```sh
cmake --build build --parallel 10 --target deathward_gds_tests deathward deathward_override_tests deathward_canyon_appearance_tests
./build/deathward_gds_tests --canyon-floor build/floor-review
./build/deathward_gds_tests --canyon-floor-sweep
./build/deathward --short-dev --canyon-floor --seed 42 --overrides build/floor-review/fifteen.json
ctest --test-dir build -R '^(canyon_visual_geometry|development_overrides|canyon_junction|canyon_crossing|canyon_floor)$' --output-on-failure --parallel 2
./build/deathward_gds_tests
```

## Remaining work

The [lookout revision](../lookouts/README.md) adds seeded mesas and three further elevations. More varied upper encounters still need work. The lookout revision also verifies sampled closed routes and key payment. Check angled approaches manually. Test shots in one encounter spanning a slope, mine access and an artifact revealing hidden rooms. The original game only provided an eligibility flag for such an artifact. Its item and acquisition rules remain unspecified. The [ground dressing review](../dressing/README.md) compares vegetation and debris with the donor. The complete generated survey, interface, atmosphere and scene appearance still need review. The review uses an isolated save slot. Normal campaign continuation, later floors and verification on Windows remain open.
