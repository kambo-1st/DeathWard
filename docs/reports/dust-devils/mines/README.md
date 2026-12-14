# Old mines on a generated floor

[Inspect the six comparisons](compare.html) · [Play the route](../../../short_development_mode.md#hidden-mines) · [Room preset](mines.json)

The transfer plan keeps Roughshod's secret rooms. These frames compare two states of the same game. For a comparison against Dust Devils, see the [map and HUD review](../atlas/README.md).

```sh
./build/deathward --short-dev --canyon-floor --seed 13 --overrides docs/reports/dust-devils/mines/mines.json --fps-cap 60
```

## What to look for

Press **M** before taking an item. Even **Dev Reveal Map** omits both entrances. Close the map, press **Shift+I** once and reopen it. The two cream arches are old mines. Select one to read its status. A teal arch means the entrance has opened. A gold arch shows the mine you are in. The **On foot** label means that even an open mine needs a walk through its doorway.

| Surface room | Approach on seed 13 at 110% | Inside |
| --- | --- | --- |
| Clearing 2 | [Stand by the near cliff](mine-before.png), use **Q**, move clear and [walk through the opening](mine-opened.png). Rotate the camera with the middle button if the cliff hides the door. | [Four pits, webs, keeper and three coins](mine-pit.png). The player has picked up the first coin here. |
| Clearing 6 | [Stand by the far cliff](deep-before.png) and repeat at the [second doorway](deep-opened.png). | [A beggar and a blood machine](deep-inside.png). |

The preset chooses **11 total rooms**, with nine on the surface for this seed. It grants no equipment. The native generator can use spare eligible leaves for mines. Shop, treasure, boss and required key sites keep their roles. A different seed or count can have one or no eligible mine. The default nine-room seed 42 is a separate route.

## Item choice

The original visibility check accepted a revealing-artifact flag without binding it to an owned item. I chose the existing **Prospector’s Key** for that role. The collectible keeps its original benefits and golden-chest source. This choice adds no item to any pool. A consumable key, an unopened chest and developer reveal do not grant the effect. The test shortcut grants the actual item including its benefits, once, only in short-dev generated canyons. Ordinary **I** still grants the selected debug item.

**Game Tuning → Rooms → Special rooms and rewards → Prospector’s Key marks mines** changes both maps immediately. The default is on. A version 3 experiment stores an opt-out as `canyon.mine_map` set to `false`. Reset restores the default. Changing the setting preserves the current seed, geometry, discovery, inventory and opened entrances.

Only the above-ground door location is projected. On a small screen, a marker can shift away from another pin and a short line points to the exact opening. Neither a secret path nor the isolated pocket stretches the survey. Seeing an arch grants no visit, clear credit, extra fog, unlock or travel. With the effect off, visiting a mine leaves the surface map focused on its host.

## Linux checks

- The game test starts in the main game with seed 13. It places a test golden chest with contents seed 2048 and supplies a key to unlock it. The normal chest and collectible actors grant the item. The test compares minimap pixels, full map pins, fog, enter-key behaviour, the live switch, file round-trip, reload and retry. A separate input check uses **Shift+I** twice and verifies one copy.
- The test jumps to and clears each host using developer tools to isolate the doorway. It walks to the cliff, uses **Q**, withdraws, walks through, holds movement to check for a bounce, saves inside with **Ctrl+F5**, returns and reloads with **Ctrl+F6**. Both doors work in both directions. Three ordinary coins survive as money across save and revisit. The two machine types are present. This test does not make a purchase or play the two host battles.
- The generated terrain initially skipped the native pit cutouts. The visible mesh now shares the pit clipping pass with the original canyon. All 36 interior samples meet the collision footprint and the bottom at −2.4. Sixteen adjacent samples retain the surface. [Inspect the corrected floor](mine-pit.png).
- The first seed search used a layout from before the lookout reservations. It did not supply the expected two mines. Seed 13 at eleven rooms exercises both. A separate search found that seed 879 at fifteen rooms exhausted 4,096 attempts. The generator now continues the same random stream for up to 65,536 attempts. Earlier successes keep their first valid layout.
- The first extended sweep rejected two minimum-size cases. The chute approach on seed 13 landed beyond a lateral gate, allowing a path around the loop. The waypoint now follows the approach into the room. Seed 879 had no valid wagon anchor among six preferred sites. A deterministic search now fits the whole group around the clearing before accepting a site. Neither fix changes trail length or consumes a generation draw.
- The repeat passed **40 floors, 526 open passage checks, 40 complete camps and 5,664 wall-to-cap joins**. It checks sealed exits, locked passages and the placement of map controls with and without the mine effect at six sizes. The [18 cliff comparisons](../lookouts/metrics.md) retained at least 99.9905% rock overlap. The [20 minimap comparisons](../atlas/metrics.json) retained a mean crop error of 0.394 on the 0–255 scale. The smallest measured fog overlap was 99.846%.

All 18 selected CTest targets passed on Linux. The graph test covered 401 seeds at seven room counts and four sizes, or 11,228 layouts. The separate GDS, packaged player model and Western asset checks passed. The snapshot generator still reports 236 records and 2,457 fields. The comparison page loaded all six pairs at 1280 and 375 pixels.

## Repeat the checks

```sh
cmake --build build --parallel 10 --target deathward deathward_gds_tests canyon_formation_samples deathward_canyon_appearance_tests deathward_latch_key_tests deathward_secret_access_tests deathward_secret_contents_tests deathward_super_secret_tests
build/deathward_gds_tests --canyon-mines build/mine-review
ctest --test-dir build -R '^(canyon_(visual_geometry|floor_sweep|resize|mines)|latch_key_delivery|secret_access_delivery|secret_contents_delivery|super_secret_delivery)$' --output-on-failure
```

See the [cliff](../cliffs/README.md) and [atlas](../atlas/README.md) reports for source comparison commands. The FPS readout in the captured frames includes the automation and capture work. It is not a gameplay benchmark.

## Still open

Human approval of the artifact choice and doorway visibility, especially the first opening behind the near cliff. The colour and outline of the pits are visible in the capture and still need visual review. The assisted doorway test leaves an unassisted round trip, later floors, campaign continuity and Windows checks open.
