# Canyon expeditions in Roughshod

Linux · 13 December 2026 · Decisions 3, 8 and 9 · [Transfer plan](../../../dust_devils_transfer.md)

Run `./build/deathward --canyon-expedition --seed 42` for the persistent route. [Launch options, controls and saved experiments](../../../short_development_mode.md#persistent-canyon-expedition) include a separate path for testing. The normal hub, story and exhibition modes have their own launch paths.

## What to try

1. Visit the trading wagon in room 7. Check the [seven-coin offer](shop-before.png), [sold state](shop-after.png) and whether an unaffordable purchase leaves the item in place.
2. Climb the west stairs. Quit in the middle of the encounter and reopen the same save. Check the [upper room](plateau-resumed.png) and that the neighbours stay quiet.
3. Defeat the guardian in room 9, take the reward and press **E** at the exit. Inspect the [second floor](second.png) and the [later trader](second-shop.png). Later shops and treasure rooms use the native key policy. The guardian reward is optional in the expedition. The single-floor review still requires it.
4. The [last map](last-map.png) starts with fresh fog. Inspect the [resume screen](resume.png), [final exit](last-exit.png) and [victory screen](victory.png). The captures use a progression test with assistance. Its completion time is unsuitable as a difficulty measurement.

## Where the rules come from

`ExpeditionPlan` still supplies floor count, floor seeds, profiles and growth. The canyon builder supplies the terrain and paths at the configured room dimensions. Each floor has its own enemies, seals, chests, pickups, map and eligible special sites. The existing first-floor mine reservations stay on the opening floor. Room count, population and room dimensions remain separate. The experiment field `canyon.growth` defaults to true. A false value repeats the selected room count. The editor displays the effective schedule and saves a changed policy to v3 JSON.

The new mode uses the accepted starting preset, one population copy and the normal health system. It keeps Roughshod’s combat, currency, room rewards, items, native floor transition and campaign ledger. No idle reset or visitor action can replace a live expedition. The original shorter reviews remain available. This is a free expedition in the main game. The scripted town and witness campaigns retain their existing layouts.

## Gameplay checks

**Latest movement check.** The [two-floor replay](../motion/README.md) extends the opening run below. It collects the optional upgrades and nearby hearts on foot and tests the diagonal return beside the second treasure. This changes the route, items and health totals relative to the earlier recording.

**Earlier normal-damage run.** [The opening run](expedition.txt) uses a fresh non-development Game, six starting half-hearts and seed 42. The test visits all nine rooms, walks the underpass, stairs, bridge and chute, and clears all six encounters including the boss. Movement uses click paths and eight directions. Attacks aim at hostile bodies. The test never changes health, grants items, teleports, clears a room by command or reloads. A first attempt standing still to fire died on the east plateau. Choosing movement to avoid enemies and incoming shots succeeded. The player had three half-hearts at the boss clear and seven after taking the reward and entering floor two. The automated player can read enemy and projectile positions directly. Human play and difficulty remain open.

**Progression and economy.** A separate [assisted test](expedition.txt) walks to the opening shop with no money. After refusal, the fixture adds forty one-coin pickups. Collecting them buys the Medicine Case for seven coins. It remains sold on reload. The later trader sells three dynamite for fifteen coins, once. The test isolates combat with room jumps and debug clears, then walks to rewards and presses E at every exit. It checks all seven floor seeds, nine through fifteen rooms, retained inventory, golden-key expiry, the campaign record and non-duplicated payments. The test bank receives 52 coins once after 22 spent. A retry checks the fixed eleven-room export, two enemy copies, a real descent and one death record.

**Travel.** [The physical route test](travel.txt) uses seeds 3, 13, 2, 42 and 879 for four through eight floors. At 75%, 110% and 150% size it visited 1,092 public rooms across 90 floors, crossed 2,019 links, collected 231 guaranteed keys and paid 201 locks. It uses invulnerability and clears combat by command while testing movement, seals, door payment and descent. Every crossing uses the player’s walk path. Secret rooms have their [own checks](../mines/README.md). [Additional checks at eleven seeds](gates.txt) covered 216 floors and 5,004 crossings. Those samples overlap the route test.

## Save and resume

The campaign store records the applied experiment, all mutable simulation data and the native pending record. The generated mesh stays out of the save. On load the game checks build, mechanics, seed and floor identity, reconstructs the immutable canyon, then checks room centres, passages and the floor grid. Encounters, purchases, health, timers and discovery come from the checkpoint. Older and incompatible builds retain their original compatibility guard.

| Checkpoint | Floor | Snapshot bytes | Exact vertex positions checked |
| --- | ---: | ---: | ---: |
| Paid purchase | 1 | 141,383 | 925,350 |
| Live plateau fight | 1 | 141,701 | 925,350 |
| Third entrance | 3 | 165,670 | 866,748 |
| Last entrance | 7 | 177,914 | 1,236,534 |

A new Game re-encoded all four snapshots exactly. [Separate Linux processes](native.txt) reopened those four saves plus a seed 13 experiment, in that file’s case starting from the [mine preset](../mines/mines.json). Each second process received seed 879. The saved seed took precedence. Closing from pause left the complete file byte-identical. The native log includes the outer campaign file size, which differs from the snapshot inside it.

## Issues found during the checks

- A new reward pedestal could block a walk already in progress. The game now checks the remaining segments when it becomes solid and replans affected walks.
- A curved trail could end just outside the room-entry threshold. Unlocked ground destinations now allow for both the threshold and the final movement tolerance. A fine local route prevents the coarse pathfinder from taking a long detour through other encounters.
- On small floors, a locked branch could seal the approach to the west stairs. Moving the trail endpoint initially broke the connection-length test. Only the physical seal, marker and lock interaction now move past the fork. The [seed 42 underpass](resize.txt) measured 14.0262–14.0391 units at 75%, 110%, 111% and 150%.
- A long trader description overlapped the price. The later shop now fits text to the available space. Saved region labels also follow the native floor variant after restore.

## Regression results

The final [Linux test list](suite.txt) has 22 passes out of 25, including every canyon test. Each of the other three also fails in the [pre-transfer comparison](baseline.txt). I compiled the original core and tests from `e20c8aa9` separately and used the same runtime assets. The existing failures concern item pool coverage, a seed 0 room centre and a legacy save fixture. I left those systems and assertions intact. The direct expedition save and service tests both pass.

The [resize trace](resize.txt) includes payment with a two-key requirement. The [18-view cliff comparison](cliff-comparison.md) repeated after the final gate change. Minimum mask overlap was 99.990568% and the largest sampled vertex discrepancy was 0.00001666 units. [Minimap and HUD measurements](atlas.txt) repeated with mean whole-crop error 0.394 on the 255-point channel scale. These are sampled measurements. They do not establish an exact pixel match. [Player, assets and GDS checks](other.txt) also passed during this work.

One desktop test window closed before the capture script could inspect it. I repeated the five fresh-process save checks successfully on a private X display using the final build. [The live review](entrance.png) ran separately on the normal desktop at 1440 × 900. On this workstation the matching executable and test save can be reopened together with

```sh
./build/roughshod-expedition-review --canyon-expedition --short-dev --seed 42 --fps-cap 60 --save build/exp-play/campaign.save
```

The executable is an untracked copy in the build directory. It shares the runtime asset directory. SHA-256 `c546f9ea7f95212c633bf1bd50a05a3aa4348f3f2daef2cec2ef76ea62eb1f37`.

## Repeat the checks

```sh
cmake --build build --parallel 8 --target deathward deathward_gds_tests deathward_canyon_travel_tests
./build/deathward_gds_tests --canyon-expedition build/exp-review
./build/deathward_canyon_travel_tests
ctest --test-dir build -R '^(canyon_floor|canyon_floor_sweep|canyon_resize|expedition_save_resume|expedition_services)$' --output-on-failure
```

The capture directory contains test campaign files. Copy one to a fresh location before reopening it with `--canyon-expedition --save PATH`. Use the same build. These checks cover Linux. The full seven-floor playthrough without assistance, human visual approval and Windows validation are still open.
