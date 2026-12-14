# Timber · Crossing, lanterns and visibility

[Compare the deck](compare.html#hero-deck) · [Walk underneath](compare.html#hero-road) · [Inspect the outlaw](compare.html#coat-deck) · [Review all ten decisions](../review.html)

**Playable on Linux and Windows. Visual acceptance is open.** The bridge now follows the Dust Devils construction and sag using pieces of Roughshod’s Synty models. The comparison includes the previous Ridge build where the camera and actor match. No new models or textures were needed.

## Play it

On Windows open `%LOCALAPPDATA%\Roughshod\canyon-transfer\timber`. The main executable is `cmake\Release\deathward.exe`. The six shortcuts in the parent folder select distinct tests.

| Shortcut | What to try |
| --- | --- |
| Play Camp.cmd | Walk around the entrance fire. Compare the light on the player with [the controlled actor views](../firelight/compare.html#bee-near). |
| Play Crossing.cmd | Follow the track under the bridge. Take the west stair. Cross the deck and descend. Watch the transition from transparent to solid boards. |
| Play Canyon.cmd | Play the seed 42 expedition with the existing loadout. Take 1 → 5 beneath the bridge. Clear 5 and climb to 3. |
| Play Layout.cmd | Choose one of [eight editable layouts](../minimap/compare.html#layouts) for a fresh run. Keys 1 and 2 compare 110% with 111% on seed 42. |
| Play Wide Canyon.cmd | Open the map on seed 879 with 15 rooms at 150% size. |
| Play Stair.cmd | Resume a private copy of the fourth-floor stair test. Press Esc to walk. The earlier fights were skipped for this test. |

On Linux, from the repository root, start the quick crossing or the full expedition with one of these commands.

```sh
./build/timber/deathward --short-dev --canyon-crossing --seed 42 --fps-cap 60
./build/timber/deathward --short-dev --canyon-expedition --seed 42 --save "$PWD/build/timber/review.save"
```

[The launch guide](../../../short_development_mode.md#generated-cliffs-and-stair-forks) covers the other two routes. In the expedition, try **Game Tuning → Rooms → Size and routes**, change 110% to 111%, then use **Apply & rebuild floor**. Save the experiment to JSON and open it again or pass it to the next launch with `--overrides`. The board arrangement follows the generated terrain. This revision adds no gameplay settings. Use a matching executable and save because development snapshots include a build fingerprint.

## What changed

The reference is the sibling Dust Devils checkout at `ffc1a9f`. [The reference check](../../../../scripts/canyon-trestle-reference.mjs) executes the original `buildTrestle` deck loop, `bridgeY`, `range`, Three.js constructors, `lantern`, `glow` and `freezeLights`. The native [mesh builder](../../../../src/render/CanyonCrossingMesh.hpp) takes a tread from the existing staircase, plus an upright timber and a fastener from the bridge. It places 30 boards, 60 bolts, 14 posts, 14 collars, 36 rails and 12 braces. Each board measures 0.409 along the span with a pitch of 0.42. Its slope uses the source height samples 0.19 to either side. The end lamps rest on the post tops.

Dust Devils draws the individual lengths from 3.28 to 3.54 with `Math.random`. For repeatable geometry, both sides of the numerical test use the private stream seeded by `visualSeed ^ 0x4445434b`. This verifies the source distribution and construction given the same draws. The full browser uses its own sequence for all scenery, so individual board lengths can differ in the images. The Synty fastener has a five-sided outline where the source cylinder has six. Roughshod retains its ground, tracks, character shapes and animations.

| Check on each desktop | Result |
| --- | --- |
| Seeds 42, 72 and 255 | 498 source members. Largest difference in position, dimensions or angle below 0.00000071. Paint and counts matched. |
| Walking surface | 9,015 downward samples. Of these, 260 fell in the expected seams. Each had board support within 0.02 along the span. The largest measured height difference was 0.009637 or less. |
| Light response | 3,737 pixels brightened with one lantern. A second coincident lantern brightened 3,770 pixels relative to one. The covered pair and the following unlit frame matched their controls exactly. |

[Linux bridge output](linux-bridge.txt) · [Windows bridge output](windows-bridge.txt) · [Camera tests](../../../../tests/canyon_camera_checks.hpp)

The board height measurement concerns the walking surface. Animated boots move over a larger range. On the deck the player’s supporting sole measured −0.095 to +0.054 world units relative to the rendered timber. The test allows 0.11 in either direction. Inspect the boots at the ends of the bridge in motion.

The first probe also counted the tilted **end** of a board and reported an apparent drop of 0.153. The revised check independently derives the projection of each top face and tests every sampled position against that prediction. The seam samples use a neighbouring board as described above. The walking surface stays continuous. The first expanded character run applied the flat-floor shoe check to the stair. The repeated test uses the same stair lift rule as the earlier stair view.

The original renderer replaces both lantern sprites with a shared orange additive material during `freezeLights`. Roughshod now adds the two projected lights in linear colour before the lens, with scene depth and fog. Other styles keep their existing light path. The sprite test checks overlap, cover and frame reset. Differences in the models and in how the two renderers sample edges remain.

## Reading the comparisons

The [24 views](compare.html) include eight player shots and two models photographed at the same eight locations each. The two full frames show the deck and underpass. All other views use identical crops. Each image links to its original pixels. The source underpass uses the first draw with the intended fade. See the [earlier camera report](../camera/README.md) for the repeated draw issue. The HUD, typography and textures remain Roughshod’s.

The brightness readings use RGB weights 0.2126, 0.7152 and 0.0722 on a 0–255 scale. The signed difference is the mean of the seven-pixel surround minus the mean of the character mask. Positive means darker than the background. The following numbers compare the same Linux shots before and after the change with the browser reference.

| Signed difference | Dust Devils | Ridge | Timber Linux | Timber Windows |
| --- | ---: | ---: | ---: | ---: |
| [Player on deck](compare.html#hero-deck) | 19.33 | 37.64 | 29.46 | 29.77 |
| [Player in bridge shade](compare.html#hero-shade) | 49.44 | 61.46 | 54.97 | 55.41 |
| [Outlaw on deck](compare.html#coat-deck) | −2.21 | 49.06 | 4.38 | 4.87 |
| [Outlaw by lamp](compare.html#coat-lamp) | −8.69 | 38.62 | 6.46 | 7.13 |
| [Bee, bridge coordinates](compare.html#bee-camp) | 51.59 | 25.74 | 25.74 | 26.07 |

The [isolated exposure test](exposure.tsv) uses the **new** deck and lamps on both sides of the material change. Across eight views the neutral outlaw’s mean absolute body brightness error went from 30.114 to 2.865 on Linux and measured 2.830 on Windows. The same material factor applies at every location. Champion, hit and status colours keep their own rules. The two negative reference values above still have the opposite sign in Roughshod.

The bee’s body brightness differed by less than four points on average. The two fires are offset by 6.70 units because the start rooms have different dimensions. The table keeps the bridge fixed, which places only the Dust Devils ranged cowboy within the firelight. At [the same distance from each fire](../firelight/compare.html#bee-near) its contrast is 51.59 in Dust Devils, 51.37 on Linux and 51.81 on Windows. The [generated expedition camp](../camp/README.md) is playable separately. The player still contrasts more strongly on the west rim and less strongly on the stair. Review those transitions in motion. Animal scale still uses projected area across eight directions.

[All signed differences](summary.txt) · [Per-view data](readings.js) · [Browser check](browser.txt)

Both desktops passed the full cast checks. The first Linux capture stopped after 140 complete sets of images. A fresh run completed all 186 and the pose checks. The source cast measurements use the earlier pinned reference captures after verifying the locations, camera projections and roles. The player and two-model comparisons use fresh browser captures. The cast and camera tables below report absolute contrast. Use the signed readings above to tell which surface is brighter.

| Desktop | Cast | Player | Animation and contact |
| --- | --- | --- | --- |
| Linux | [186 views](actors-linux.md) | [8 views](camera-linux.md) | [Poses and contact](linux-poses.txt) |
| Windows | [186 views](actors-windows.md) | [8 views](camera-windows.md) | [Poses and contact](windows-poses.txt) |

## Gameplay checks

Eight canyon suites passed on [Linux](linux-suite.txt) and [Windows](windows-suite.txt). The separate ordinary visitor and tuning tests passed on [Linux](linux-gds.txt) and [Windows](windows-gds.txt). Both native applications opened the quick crossing, started and resumed the ordinary and wide expeditions, and loaded the prepared stair save on floor four. The rehearsals used muted, private sessions. Sound and frame rate were outside this check.

The [Linux](linux-maps.txt) and [Windows](windows-maps.txt) map checks include 212 minimap captures per platform and five atlas states. The [minimap pixels](map-pixels.txt) matched Ridge for all 212 captures on each desktop. The atlas has small differences across runs, including in the source renderer. The existing thresholds passed.

Across [17 recorded campaigns](replays.tsv) the two platforms matched on 103 floors, 740 fights, 1,253 visits, 4,050 actor observations and seven uses of alternate inputs. Each executable [reopened all 292 previews](restored.txt). The two tables matched the corresponding Ridge records. This covers the recorded paths. Difficulty and visual approval still need a player.

To jump to the fourth-floor encounter on Linux use `python3 scripts/canyon-review.py lastcast --short-dev`. On Windows use `py -3 scripts/canyon-review.py lastcast --short-dev --root "$env:LOCALAPPDATA\Roughshod\canyon-transfer\timber"` in PowerShell. Press **Esc**. Both native games resumed a private copy on floor four. The launcher prefers the verified Timber set and falls back to Ridge if needed. Pass `--root` to pick a specific version.

## Reproduce the checks

Use the main game and `deathward_gds_tests` built from the same source. Keep earlier snapshots in their own folder. The reference scripts require the sibling project with Three.js, Playwright and Chromium. The measurement scripts use Pillow and NumPy.

```sh
root=build/timber
game="$root/deathward_gds_tests"
"$game" --canyon-camera "$root/camera"
"$game" --canyon-visibility "$root/visibility"
node scripts/canyon-trestle-reference.mjs "$root/camera" ../test-isaac
node scripts/canyon-camera-reference.mjs "$root/camera" ../test-isaac
node scripts/canyon-actors-reference.mjs "$root/visibility" ../test-isaac
python3 scripts/canyon-camera-metrics.py "$root/camera"
```

Run the two native captures on Windows too. With the earlier Ridge camera and actor captures available, generate the paired review into a separate directory.

```sh
python3 scripts/canyon-trestle-report.py build/ridge build/timber \
  /mnt/c/Users/bohus/AppData/Local/Roughshod/canyon-transfer/timber build/trestle-review/views
cp docs/reports/dust-devils/trestle/compare.html build/trestle-review/
```

The [earlier lighting report](../lighting/README.md) describes the full cast and controlled material measurements. The [survey report](../survey/README.md) describes replay verification. Interactive approval remains open.
