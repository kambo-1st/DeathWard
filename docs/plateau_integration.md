# Optional plateaus and high bridges

**28 December 2026 · Main game defaults.** Extra plateaus, extra high bridges and open vistas start enabled. Presets that omit these options inherit the new defaults. An explicit `false` keeps that option off. The gallery and test results below describe the earlier opt-in build.

Run `E:\Roughshod\tuning\M01\Play Terrain 34.cmd` to see a high bridge from room 4 to room 6 and an overlook in room 5. On seed 72 the plateau occupies room 6, which rules out the original ground-level overlook there. Both layouts use the same 2× preset.

The campaign reload check on seed 715 caught a second-floor problem in Rourke’s story. The loader surveyed bare terrain before accounting for quiet rooms and door locks. It raised room 6 instead of room 7 and lost the bridge to room 4. Floors with added plateaus now reconstruct the original room assignments and locks before replaying the saved survey. The checkpoint still owns current doors, rewards and combat progress. The test logs are in `E:\Roughshod\tuning\M01\Checks\Terrain-defaults`.

## 28 December · Roadside shelf correction

The bend in `E:\Roughshod\canyon-transfer\IMG_20261228_092447.jpg` is on seed 9 between rooms 6 and 2. Open `E:\Roughshod\canyon-transfer\plateau-join-28\Compare.html` to compare four matched camera angles. Press Space to switch between builds. Run `E:\Roughshod\canyon-transfer\plateau-join-28\Play Bend 9.cmd` to start at the photographed position in a fresh copy of the review checkpoint. Room 6 is cleared for inspection. Use `E:\Roughshod\canyon-transfer\plateau-join-28\Play Expedition 9.cmd` for the whole floor from the entrance. The older launchers below retain the previous build.

The bank used to taper twice at the next clearing. The contour turned back while the entire wall lost height, pinching the lower ledge down toward the sand. The revised pass checks nearby native rock, turns the strata along the clearing and merges the exposed surfaces. The terrain mesh and bank collision use the same cut. Rock placement is recalculated against the revised terrain. The default switches, room sizes and plateau height settings are unchanged.

The seed 9 regression samples 25 points along the ledge, checks the player's position on the road and checks collision on the shelf. The sampled heights changed from 1.11–2.40 to 2.25–2.39 world units. The four matched views with plateaus disabled are pixel-identical before and after the correction. Evidence is under `E:\Roughshod\canyon-transfer\plateau-join-28\Checks`.

### Rebuilding the bend checkpoint

The [review files](../tools/plateau_review) preserve the launcher, preset, checkpoint helper and Windows compatibility check. Keep game binaries and generated saves in the review directory on E. Each launch copies the checkpoint to a new session.

Build the game first. Link `tools/plateau_review/Corner.cpp` in place of the game entry point using the finished game's objects, libraries and build flags. Run the helper beside the executable and assets. Pass a new output directory and the absolute path to `Presets/Integrated.json`. The helper creates the checkpoint and tests a reload at the bend. Place the resulting save and its balance directory under `Windows/Corner` or `Linux/Corner` for the matching platform.

The first Windows helper linked stale objects. It could read its own save, but the game rejected that save. Relinking after the game build and regenerating the checkpoint fixed the mismatch. Run `E:\Roughshod\canyon-transfer\plateau-join-28\Checks\LauncherFix\Verify.ps1` to check the Windows build and schema identifiers, then launch `E:\Roughshod\canyon-transfer\plateau-join-28\Play Bend 9.cmd` and confirm the game resumes. The launcher's `--check` option alone only checks paths.

## 27 December · Morning review

Open [the offline gallery](/mnt/e/Roughshod/canyon-transfer/plateau-integration/Compare.html) at `E:\Roughshod\canyon-transfer\plateau-integration\Compare.html`. Use the arrows to change views. Hold Space to see the reference, or drag the slider to compare the same world coordinates. **Off check** compares the pre-integration executable with the final Linux build. The other views compare settings within the new build.

| Start | Windows path |
|---|---|
| Room 2, live barricade and a bridge to room 3 | `E:\Roughshod\canyon-transfer\plateau-integration\Play Start Here 9.cmd` |
| The same floor from the entrance | `E:\Roughshod\canyon-transfer\plateau-integration\Play Expedition 9.cmd` |
| Same settings with the master switch off | `E:\Roughshod\canyon-transfer\plateau-integration\Play Original 9.cmd` |
| Room 2 without an extra bridge | `E:\Roughshod\canyon-transfer\plateau-integration\Play Plateau 9.cmd` |
| First natural road into room 2, no extra bridge | `E:\Roughshod\canyon-transfer\plateau-integration\Play Barricade 9.cmd` |
| Three promoted rooms on one floor | `E:\Roughshod\canyon-transfer\plateau-integration\Play Three Plateaus 3.cmd` |
| Small ordinary rooms at 75% | `E:\Roughshod\canyon-transfer\plateau-integration\Play Small Rooms 45.cmd` |
| Large ordinary rooms at 150% | `E:\Roughshod\canyon-transfer\plateau-integration\Play Large Rooms 80.cmd` |
| River floor | `E:\Roughshod\canyon-transfer\plateau-integration\Play River 72.cmd` |

**F10** toggles the player collision diagnostic. Cyan marks the limit for the player’s centre. Red marks the blocked side. The white circle shows the player footprint. It uses movement probes on the current elevation and fills in progressively. Use **M** for the map. The review launchers enable the developer map tools. The ordinary controls remain unchanged.

The launchers use the native game at `E:\Roughshod\canyon-transfer\plateau-integration\Windows\Release\deathward.exe`. Each launcher creates a separate save under `E:\Roughshod\canyon-transfer\plateau-integration\Sessions`. The bridge launchers clear the departure room and start by the first plank. The room and gate launchers start a live encounter. The full expedition and original comparison start at the entrance. The review shortcuts require a new save and `--short-dev --canyon-expedition`. They do not reposition a resumed player. The game’s existing build identity check for old live saves still applies.

## Five bridge designs

The generator measures the floor after the room graph, water, existing bridges, encounter layouts and original loot have been placed. It surveys eligible endpoints, rejects conflicts and checks that an extra route cannot shorten access to special rooms or bypass required combat on the way to them. It builds individual spans, planks, rails, posts and supports from the selected geometry. A higher weight cannot rescue an unsuitable route.

| Design | Example | Windows path |
|---|---|---|
| A · Offset | Seed 9, rooms 2–3, one offset run | `E:\Roughshod\canyon-transfer\plateau-integration\Play Bridge A 9.cmd` |
| B · Turning | Seed 45, rooms 6–9, two runs on one shoulder | `E:\Roughshod\canyon-transfer\plateau-integration\Play Bridge B 45.cmd` |
| C · Long trestle | Seed 1, rooms 6–9, over an independent road | `E:\Roughshod\canyon-transfer\plateau-integration\Play Bridge C 1.cmd` |
| D · Short | Seed 242, rooms 4–8, one direct run | `E:\Roughshod\canyon-transfer\plateau-integration\Play Bridge D 242.cmd` |
| E · Multi-span | Seed 39, rooms 6–9, three runs and two rock seats | `E:\Roughshod\canyon-transfer\plateau-integration\Play Bridge E 39.cmd` |

These examples select one family and set both chances to 100%. C also uses 15 rooms, 85% ordinary size, 26% connection length, 110% plateau height, 95 units maximum length and 30% maximum grade. Its deck is about 61 units long. It is an intentionally rare case. No C span occurred in the first 1,000-floor mixed survey at the normal grade and length limits.

## Settings and rollback

Use **Esc → Game Tuning → Rooms** in a development canyon. Search for **plateau** or **bridge**. Save the named experiment to reuse its settings. Seed remains a separate argument.

| Group | Settings | Defaults |
|---|---|---|
| Elevated terrain | Extra plateaus, automatic count, manual limit, chance per slot, minimum separation, height | On, automatic, 1, 65%, 8 units, 100% |
| High bridges | Extra high bridges, manual limit, chance per slot, maximum length, maximum grade | On, 1, 75%, 65 units, 20% |
| Bridge designs | A–E can each be disabled or weighted from 0 to 500. Zero excludes that family. | All allowed with weight 100 |

Automatic counts use the generated floor size. Floors with 9–10 rooms allow one additional plateau, 11–12 allow two, and 13–15 allow three. The bridge cap is one below 13 rooms and two from 13 rooms onward. Manual limits allow 0–3 and 0–2 respectively. Terrain, reservations, chance and access checks can reduce either count to zero.

**To restore the previous terrain, turn off Extra plateaus and use the full Apply action.** The rebuild removes both additions even if the bridge switch and all its weights remain on. Turning off only Extra high bridges keeps the new rooms. The mandatory high crossing, native elevated sites, stairs, river bridges, boats and original floor layout have independent rules.

Live-only Apply leaves the generated map alone. Full Apply uses the existing floor rebuild workflow. It retains the player's build and inventory and regenerates the floor, including discovery and encounters. It does not roll play history back. Use a fresh launch for a clean comparison.

The review assets and presets live in `E:\Roughshod\canyon-transfer\plateau-integration`. Append `--linux` to a launcher command to use WSLg with the local checkout's assets. To start from the repository with an isolated save, use

```sh
cd /home/kambo/workspace/DeathWard
session=$(mktemp -d)
./build/deathward --short-dev --canyon-expedition --dev-map --seed 9 \
  --overrides /mnt/e/Roughshod/canyon-transfer/plateau-integration/Presets/Integrated.json \
  --save "$session/campaign.save"
```

## Verification

The local records are under `E:\Roughshod\canyon-transfer\plateau-integration\Checks`. The tests cover the following stages.

| Stage | What was exercised |
|---|---|
| P1 · Selection | One local chance roll per eligible slot. Counts scale with floor size. Initial, special, secret, river and existing raised rooms are excluded. Export and parse cover the 21 additional fields. |
| P2 · Terrain | Native room pockets shape the outline. The rim, graded road, landing cuts, visible barricades and collision use the surveyed terrain. Large decorative bodies reserve space around trails, gates, occupants and loot. |
| P3 · Direct spans | A and D were generated in complete simulations, walked both ways and checked through pathfinding and save restoration. |
| P4 · Independent layers | A generated C was walked in both directions. The test seals the upper encounter, then checks movement and a shot along the road below. |
| P5 · Rock seats | B and E were walked through every turn in both directions, including pathfinding and save restoration. |
| P6 · Gameplay | 100 generated simulations. 142 promoted rooms on 90 floors, 383 gate checks with fast movement, 2,746 occupant and pickup checks. Each promoted case steps combat, clears the room and restores a save. The expert bot completed seed 9 in 15,967 ticks and a separate two-floor run in 27,531 ticks. |
| P7 · Integration | 1,000 terrain layouts at 100% slot chances, with 9–15 rooms, room scales of 75%, 100%, 110% and 150%, and several connection lengths. 1,410 promoted rooms, 80,092 registered solid props and 101 additional bridges. 103 floors correctly produced no eligible site. The sweep checked centres, gate approaches, limits and traversal. It does not establish visual perfection or exhaustive pickup reachability. |

The broad survey generated 15 offset, 55 turning, 14 short and 17 multi-span routes. A separate 100-seed simulation sweep with only C allowed and its review settings produced one trestle, on seed 1. The seven Linux suites covered the new features, travel, canoes, fireplaces and expedition saves. The first headless run stalled on the uphill approach to room 2 because the bot tested a horizontal destination at the previous height. Its local queries now use the walking surface on that layer. The successful run used the normal simulated controls.

All 14 launcher argument sets reached an unblocked player position in a hidden Linux startup check. The test harness set the window to hidden and exited after three frames. The Windows command files also passed their path and argument checks. The gallery has 46 pairs. A script verified their links, navigation and reference-image toggle.

The native Windows release passed the five design cases, seed 9 disabled and the full first-floor autoplay. Both operating systems finished in 15,967 ticks with identical controls, room sequence and health. Only the vertical coordinate differed in 15 trace records, by less than 0.000001 world units. The gallery was rendered on Linux. Native Windows verification was headless. Human visual acceptance remains open.

An initial parallel Windows compile exhausted compiler memory. An incremental build then reused stale object files because the staged files kept their original WSL timestamps. The final build explicitly refreshed those inputs, reran CMake, regenerated the build ID and compiled the changed translation units. See `E:\Roughshod\canyon-transfer\plateau-integration\Checks\Windows-refresh.log`, `E:\Roughshod\canyon-transfer\plateau-integration\Checks\Native-designs.txt` and `E:\Roughshod\canyon-transfer\plateau-integration\Checks\Input-comparison.txt`. The local source backup is `E:\Roughshod\canyon-transfer\plateau-integration\Checks\Source\plateau.patch`, relative to commit `e36e3668`.

### Disabled comparisons

- A separate 100-seed test compared default generation with the master off, extra bridges enabled, both chances at 100%, maximum manual limits and maximum grade, length and height. The serialized gameplay states were identical on every seed.
- The original executable and final Linux build produced 36 equal serialized gameplay snapshots across seeds 9, 3, 45, 80, 72 and 71 after normalizing only the build identity. All 24 image pairs use 1280 × 800. Nineteen PNGs are byte-identical. Eight pixels in the other five frames differ by one level per affected colour channel. A repeat of the original executable alone varied on three pixels.
- Ten Game Tuning cases checked disabled → live-only → enabled → disabled → enabled. The compared arena, trails, terrain heights, residents, hazards and pickups matched on both returns. Seed 71 had no fit. The tests also compared the active save with a new encoding after loading.
- These checks distinguish initial generation from a live floor rebuild, which retains the player's inventory. Each screenshot pair is a sample from the real renderer. Camera distance and view are fixed within each pair.

### Repeating the checks

```sh
cd /home/kambo/workspace/DeathWard
cmake --build build --parallel 4 --target deathward deathward_plateau_tests deathward_canyon_travel_tests deathward_expedition_save_tests
ctest --test-dir build -R '^(canyon_travel|canyon_fire_walk|canyon_canoes|canyon_plateaus|canyon_plateau_bridges|canyon_plateaus_disabled|expedition_save_resume)$' --output-on-failure
./build/deathward_plateau_tests survey 1 1000
./build/deathward_plateau_tests disabled 1 100
./build/deathward_plateau_tests designs
p=/mnt/e/Roughshod/canyon-transfer/plateau-integration/Presets
./build/deathward_plateau_tests "$p/Integrated.json" 1 100
./build/deathward_plateau_tests "$p/C.json" 1 100 15
./build/deathward --headless --seed 9 --overrides "$p/Integrated.json" --autoplay-floors 2 --output "$(mktemp -d)"
```
