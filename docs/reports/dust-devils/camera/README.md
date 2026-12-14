# Canyon camera, character and crossing

**Playable Linux review, 13 December 2026.** [Open the eight-view comparison](compare.html) · [Walk the route](../../../short_development_mode.md#elevated-crossing) · [Review the plan](../../../dust_devils_transfer.md)

Run `./build/deathward --short-dev --canyon-crossing --seed 42 --fps-cap 60`. Walk beneath the trestle, take the west stairs, clear the two upper encounters and come down the chute. Check the boots, the player's outline against the stair rail and the visibility of the road underneath. Press **K** to test a [sandstorm](storm.png). The same renderer runs on the [generated floor](../../../short_development_mode.md#generated-canyon-floor).

## What the camera measures

The comparison runs [the full donor game](../../../../../test-isaac/main.js) at `ffc1a9f` in Chromium and the [main Roughshod renderer](../../../../tests/canyon_camera_checks.hpp) in a 1280 × 800 Linux test window. It places each idle player at matching coordinates relative to the centre of the seed 42 bridge, facing local +Z, then centres the camera. The two games compute elevations independently. The reference render uses a frozen clock and seeded cosmetic randomness. Its canvas excludes the HTML interface. Roughshod's frame includes its actual HUD. Room dimensions, ground colour, tracks, character proportions, native assets and encounter contents differ by design.

The source player is 2.399046 units tall in the standing pose. Roughshod's original skinned figure measured 2.03382, about 15.2% shorter. The [player loader](../../../../src/render/PlayerModel.cpp) measures the animated mesh at the first idle frame and fits its height and soles only on canyon maps. Hand attachments follow the same scale. The simulation still places the actor centre 0.85 above the floor. The original size is restored outside the transfer. Idle, walking, moving while firing, dodge and death use the same local skeletal poses as the original mixer over 145 sampled frames.

The 165% setting gives a 34.56 × 21.6 orthographic field at this resolution. The reference angles are 45° around the character and 43° down. Checks cover the 0.63 movement lead, exponential follow at 7.5, 12 rotation and zoom combinations for picking overlapping surfaces and byte-identical crossing saves before and after the eight renders.

## Player visibility

[The lighting shader](../../../../src/render/CanyonLight.hpp) uses the source `frontier.js` view-dependent edge light, albedo lift and 0.78 roughness for characters, with the shared sun, sky, fog and Roughshod shadows. The native body has a narrower outline and a different hat and clothing. Physical height and the projection of the floor under the actor are the geometric comparisons. The [boot contact check](../actors/README.md#boots-and-boards) measures the additional rendering offset over sloped boards.

Each bounds column below counts the isolated white mask above 50% coverage. The reference includes its own accessories. The native mask omits the held prop. Contrast is the absolute difference in mean display luma between that mask and the surrounding seven pixels on a 0–255 scale. This is a local visibility diagnostic, sensitive to the railing, shadows, props and clothing. It is not a pass threshold.

| View | Dust Devils bounds | Roughshod bounds | Source contrast | Native contrast |
| --- | --- | --- | ---: | ---: |
| sun | 38 × 80, 1921 px | 32 × 76, 1444 px | 51.3 | 61.7 |
| road | 38 × 80, 1921 px | 32 × 76, 1444 px | 21.2 | 42.4 |
| stairs | 38 × 80, 1921 px | 32 × 77, 1445 px | 24.5 | 14.5 |
| deck | 38 × 80, 1921 px | 32 × 76, 1444 px | 19.3 | 37.6 |
| west | 38 × 80, 1921 px | 32 × 76, 1444 px | 49.4 | 72.3 |
| shade | 38 × 80, 1921 px | 32 × 76, 1444 px | 49.4 | 61.8 |
| scrub | 38 × 80, 1921 px | 32 × 76, 1444 px | 53.6 | 47.6 |
| chute | 38 × 80, 1921 px | 32 × 76, 1444 px | 14.8 | 31.0 |

- Maximum absolute difference in height was 0.00000078.
- Maximum absolute difference in sole was 0.24745140.
  - stairs includes a 0.247452 unit boot adjustment over the collision surface.
  - chute includes a 0.085328 unit boot adjustment over the collision surface.
- Maximum absolute difference in floor was 0.00000012.
- Maximum absolute difference in eye was 0.00000175.
- Maximum absolute difference in span was 0.00000038.
- Maximum absolute difference in width was 0.00000137.
- Maximum absolute difference in alpha was 0.00000000.
- Maximum absolute difference in projected floor position in pixels was 0.00013299.

## Bridge visibility

Dust Devils `fadeTrestle` sets opacity 0.19 and disables depth writes when the feet are below 1.6, the lateral offset is less than 7 and the longitudinal position is strictly between −6 and 2. The reference camera uses these same bounds. When the player rotates the camera, Roughshod tests sight lines through the actual mesh to the body, head and shoulders instead. A shader readback verified opaque, 19% bridge and 22% ordinary foreground blending. Depth-write status in the native manifest reflects the selected opaque or translucent pass. It is not a driver-state readback.

The source put an opaque bridge over the player when it first drew the approach and then drew the [road](road-source.png). The original material reported 0.19 even on a repeated frame. Starting a fresh instance [beneath the bridge](road-source-under.png) made the player visible with those same values. The slider lets you see both captures. Roughshod preserves the visible player on [entry and return](road-roughshod.png). Reproducing the order-dependent obstruction would defeat the agreed visibility requirement.

## Walking surfaces and weather

The [woodwork](../../../../src/render/CanyonCrossingMesh.hpp) uses the Frontier bridge and two complete timber components from Synty's Town staircase. The source `buildTrestle()` and `lookout()` determine the 17 main steps, 16 steps per lookout, landings, rail spacing and seven downhill planks. The old full prefab had a long extra landing and close spindles. Criss-crossed quarry planks by themselves left gaps under the player. They now sit under the chute. The stone lookout uses the tread shape with the source stone palette and solid riser dimensions. Synty lanterns follow the actual upper surface of the bridge rails.

Across seeds 42, 72 and 255, five lanes per surface produced 31,290 vertical ray probes. All deck and chute points had direct support. Of the stair probes, 330 crossed an intentional seam between treads. Every seam had a board within 0.02 along the lane. The largest absolute differences from the continuous walking profile were 0.076 on the bridge, 0.073 on the chute, 0.221 on the west stairs and 0.238 on the lookout steps. The source also walks a continuous incline over individual steps. A new [animated check](../actors/README.md#boots-and-boards) samples both the hero and a pursuer against the boards. Support on seven paths came within 0.120 units at the loaded foot. Flat shoes still intersect some steps.

The first weather regression failed even after letting the emitters age. The storm screen effect worked but the terrain check discarded all world gusts. Projecting each sample onto the current road, ramp or deck before the terrain check restored 47 gusts in the test at six seconds, and zero when switched off. Ambient motes stayed at 140 throughout. The radial sprite uses the source alpha stops. The native version uses deterministic initial positions and an analytic drift so pause and reload preserve the scene. The donor uses frame-by-frame integration.

## Verification

The [native checks](crossing-checks.txt) include the shielded and open views, ambient dust, storm transition and five sampling lanes. The first stair probe treated every visible seam as missing support. The final check records the exact seam count and rejects any position without a board within one 0.02 sample. The first weather run had no gusts at zero or six seconds. The terrain projection fix passed the same six-second check.

The Linux build and 12 focused tests passed, including generated floors, resizing, room encounters, shots, movement, overrides and terrain. The original 18 matched cliff frames still passed at a minimum 99.990568% rock-mask overlap, with 11 geometry comparisons. Separate player model, particle and Western asset checks passed, including 22,305 placements. The persistence schema still has 236 records and 2,457 fields. The comparison page loaded all eight views and their masks in Chromium. A live Linux session opened at seed 42, then closed cleanly.

The first separate visitor regression stopped at the manual short-development trailer assertion. An isolated rerun of the unchanged executable passed the full sequence including manual playback, paused-state restoration and normal-mode regression. The first failure's cause is unconfirmed. No trailer code changed.

## Limits and reproduction

Human review is open, especially at the west stair rail and against dense brush. The scrub frame shows sparse vegetation. The separate [dressing comparison](../dressing/compare.html) isolates the heavier patches. The camera check measures the player. See the [enemy and boss comparisons](../actors/compare.html) for the corresponding role measurements. Extended play and human review remain open.

```sh
cmake --build build --parallel 10 --target deathward deathward_gds_tests
build/deathward_gds_tests --canyon-camera build/camera
node scripts/canyon-camera-reference.mjs build/camera ../test-isaac
python3 scripts/canyon-camera-metrics.py build/camera
ctest --test-dir build -R '^canyon_camera$' --output-on-failure
```

[Source capture](../../../../scripts/canyon-camera-reference.mjs) · [Measurement script](../../../../scripts/canyon-camera-metrics.py) · [Native measurements](camera.json) · [Donor measurements](donor.json)
