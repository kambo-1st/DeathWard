# An outlaw on the west stair

[Compare eight views](compare.html) · [See the fight](pursuit.png) · [All ten areas](../review.html) · [Transfer status](../../../dust_devils_transfer.md#implementation-status)

Open `E:\Roughshod\canyon-transfer\footholds\Play Pursuit.cmd` on Windows. On Linux run `python3 scripts/canyon-review.py --root build/footholds --site pursuit`. Press **Esc**. Look at the outlaw walking down the stairs and rotate the camera to see the boots behind the near rail. Each launch uses a private save. **Play Stair.cmd** still starts at the quiet lower landing on seed 61.

The [new checkpoint](../../../../tests/canyon_completion_checks.hpp) branches from the normal seed 42 campaign on entering the upper fight. The player backs down the flight until the first outlaw reaches the boards. Both characters keep their earned positions, health and equipment, and the gate stays shut. The capture test reopens the paused save and checks the pursuer moves downhill over the next 20 ticks. The review does not give the player invulnerability or extra items.

## What changed

The [Western humanoids](../../../../src/render/EnemyModels.hpp) now use the same [two-leg adjustment](../../../../src/render/CanyonFooting.hpp) as the player. The existing clips set the pose. A foot that intersects a tread moves up as its knee bends. The two segments keep their lengths and the boot keeps its orientation. The renderer caches the corrected pose and vertical offset together for the shadow and colour passes. It leaves the original continuous movement surface, health, targeting and collision bodies alone.

The correction applies to humanoids on the west stair and the three lookout flights. The independent rail actors, wildlife and flying enemies keep their existing motion. The renderer can skin an affected pose twice. The pose cache counts one new pose for that actor, and the extra CPU time for the second skinning pass has not been measured. No balance field, preset or player setting changed.

## Contact measurements

The [test](../../../../tests/canyon_actor_checks.hpp) walks four Synty rigs in both directions. It measures the original smooth support on the authored pose, then the corrected pose at the same time and position. Vertical rays at low vertices test the visible board triangles independently of the leg solver. A pose counts as overlapping if a vertex is more than 0.001 world units inside a board.

| Flight | Poses over boards | Overlaps before | Overlaps after |
|---|---:|---:|---:|
| West | 538 | 348 | 0 |
| First lookout | 563 | 464 | 0 |
| Second lookout | 563 | 464 | 0 |
| Third lookout | 563 | 466 | 0 |

Both [Linux](linux-contact.txt) and [Windows](win-contact.txt) measured 2,336 poses including 109 outside the board footprint. The worst overlap fell from 0.128033 to less than 0.000001 world units. The largest change in vertical correction between successive samples was 0.125636. All 109,792 bone length checks and 288 switches between actors sharing a mesh passed on each platform.

This samples vertices along the centre of each flight. It cannot certify every triangle, heading or transition near a rail. A boot can still appear to hover. The separate survey of the curved bridge and downhill slide still measures player overlaps up to 0.095 and 0.073 units. Those surfaces remain open. Check the motion in play before accepting the visuals.

## Matched views

The [source probe](../../../../scripts/canyon-actors-reference.mjs) executes Dust Devils at `ffc1a9f`. The two games use the same west stair coordinates, camera, heading and fraction of their own walk cycle. The earlier capture hook tied pose phase to heading. That is valid for the eight-direction turntable. On this flight there are only two headings. The final reference cycles through all eight phases independently. The [measurements](views.txt) check the projected collision anchor and the floor height. They do not assert identical joint positions across different character models.

The before column uses Linux with Watershed's renderer and the added capture mode. Both flat controls and two of the six stair views had identical pixels in the two Linux builds. Four stair views changed. The 32 gallery windows preserve their original 212 × 162 pixels. Windows has current and reference views. The previous Windows build did not have this capture mode.

To reproduce, use the matching `deathward_gds_tests` for the build on each desktop. Start each command with a fresh output directory and run the reference from the repository root.

```sh
build/deathward_gds_tests --canyon-pursuit "$out/actors"
node scripts/canyon-actors-reference.mjs "$out/actors" ../test-isaac --pursuit
build/deathward_gds_tests --canyon-treads "$out/contact"
build/deathward_gds_tests --canyon-travel-review "$out/sites"
```

The last command writes the campaign saves for the pursuit and the earlier map trip. Keep them with the same game build. The Windows staging script adds the pursuit launcher to the review.

## Verification and limitations

The [Linux](linux.txt) and [Windows](win.txt) runs each passed 19 selected suites and the visitor and overrides checks. Four campaign replays covered 24 floors and 171 fights per platform. The recorded enemy and exit rows for seeds 42, 38 and 81 matched Watershed on each platform. The 30 fireplace contact checks on each desktop include injury to the player and enemies at lit fires and no injury at spent fires.

Both platforms reopened the pursuit at tick 223 with six half-hearts. Over 20 ticks the outlaw moved downhill from z = −7.02388 to −7.5931. The [review pages](review.txt) passed navigation, image and link checks at widths of 390 and 1290 pixels.

The [Linux player comparison](player.txt) found identical positions and corrections in 5,172 samples. All 78 centre crops of 240 × 220 pixels matched Watershed exactly. Full frames differed by 1,056,734 pixels in total, including the frame counter and differences outside the player crop in the river views. Full-frame equality remains unverified.

All 16 launch cases passed on Linux. On Windows the first 15 passed in sequence. The last case, **Play Layout.cmd → 8** (seed 879, 15 rooms, 150%), opened an unresponsive window. It failed to close within 60 seconds and the private test process had to be stopped. Two isolated retries passed, including a responsive window after eight seconds. An earlier Windows recording of seed 42 was interrupted on floor seven. A fresh run completed all seven floors and 49 fights. The causes of those two interruptions remain unknown.
