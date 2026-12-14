# Grass, scrub and sandstone

[Compare the scenes](compare.html) · [Generated entrance](entrance-roughshod.png) · [At the wagon](wagon-roughshod.png) · [Transfer decisions](../../../dust_devils_transfer.md)

**14 December 2026.** The previous generator stretched a single patch of grass across the whole room. On large starts that left 30 of 32 camps bare. Now three of those camps are bare. The original Dust Devils starts still have more shrubs close to the fire. The different room outlines, tracks, asset silhouettes and distribution need visual review.

## Play the review

From the repository on Linux, run

```sh
python3 scripts/canyon-review.py camp --short-dev
```

On Windows use `py -3 scripts\canyon-review.py camp --short-dev` with the local transfer build. **Esc** resumes the private campaign copy. Walk from the fire to the bridge. Check the banks beside the wheel tracks and how much space the grass leaves around the fire. For a fresh campaign use `./build/deathward --canyon-expedition --seed 42 --short-dev`. For the four-room comparison use `./build/deathward --short-dev --canyon-crossing`.

In **Game Tuning → View**, 250% gives one plant pass. Set vegetation to 0% to see the rocks, cargo and tracks alone or 500% to include the extra pass. **Apply** changes vegetation immediately. Under **Rooms**, change the size and apply the rebuild. Save the experiment to load on another run with `--overrides`. The sampling change adds no new settings. The existing controls and default remain.

## Coverage

[All 208 samples](population.csv) · [Breakdown by layout and size](population.md) · [Original game probe](../../../../scripts/canyon-plant-source.mjs) · [Production sampling](../../../../src/world/CanyonJunction.cpp)

The [browser probe](../../../../scripts/canyon-source-review.mjs) runs Dust Devils at `ffc1a9f` with a repeatable cosmetic random stream. It records the original game’s plants without replacing its rooms or changing the sequence of draws. The seed 42 trace repeated exactly. We compared 16 seeds with two Roughshod layouts at three sizes, before and after the change. The camp sample counts plant roots within seven world units of the ring. The passage sample covers the 20 × 18 rectangle centred beneath the bridge. These counts describe the scenery, independent of how much the camera can see. Roughshod excludes roots blocked by rocks, crossings, wheel tracks and cargo.

| Scene | Mean plants at the passage | Mean plants by the fire | Mean grass clumps by the fire |
| --- | ---: | ---: | ---: |
| Original Dust Devils | 9.50 | 5.44 | 2.50 |
| Fixed crossing, 110% | 4.06 → 9.62 | 1.12 → 3.19 | 1.12 → 3.19 |
| Generated floor, 75% | 4.06 → 6.19 | 4.81 → 5.44 | 2.00 → 2.00 |
| Generated floor, 110% | 3.62 → 7.50 | 1.88 → 3.19 | 1.25 → 2.81 |
| Generated floor, 150% | 4.81 → 10.50 | 0.12 → 2.19 | 0.12 → 2.19 |

The fixed seed 42 crossing now has nine plants at the passage and three near the fire, matching the original counts. Near the source fire, two are shrubs. Roughshod has three grass clumps instead. On the generated seed 42 floor at 110%, passage plants increased from one to ten while plants near the fire decreased from two to one. Across all 96 current layouts, every passage has plants. Seven fire rings have no plants inside the sample radius.

### How room size changes the sample

* Dust Devils’ `canyon.js` tries 125 positions in a rectangle with half-spans 12.4 and 8.7. Every fourth trial can place grass outside the inner 68%, away from both central axes. Roughshod now keeps the central rectangle, clips it where a room is narrower, and samples the added area separately at the original rate per unit area. Overlapping positions in the extension are discarded. The rock groups and floor pebbles share this cosmetic stream.
* The original `thicket()` assigns shelf samples to the closest room centre. As a room grows, its centre moves away from the bridge. The nearest centre can then belong to an upper mesa that cannot plant the bank. Roughshod now subtracts the additional distance to the elliptical boundary along the ray through each sample. At the source dimensions this reduces to the original distance. This is a room-size adaptation. No global density increase or forced plant was used.
* [75%](resize-75-roughshod.png) · [110%](resize-110-roughshod.png) · [150%](resize-150-roughshod.png). At 75% the cart sits 14.42 units from the ring. At 110% and 150% it sits eight units away. The compact view crops the cart. The original south start in `main.js` places the wagon at (+6.8, +6.86) and fire at (−4, −5.7), also across the road. Roughshod keeps the existing solid wagon and its placement checks. The player reached the ring without damage in each rebuilt room. The ring and woodpile cleared solid props.

## What the pictures measure

[22 views](coverage.csv) · [Camera settings](views.json) · [Placement exclusions](anchors.csv) · [Linux](linux-metrics.txt) · [Windows](windows-metrics.txt) · [Cross-platform images](desktops.txt) · [Gallery controls](gallery.txt)

**Before & after** uses the preceding Roughshod build and this one. **Original scene** compares full gameplay with the [existing Dust Devils captures](../camp/README.md#source-and-placement). **Same terrain** uses the [controlled source renderer](../../../../scripts/canyon-cliff-reference.mjs). It uses the Roughshod layout and the same camera, cosmetic stream and size adaptations in the JavaScript sampler. It hides actors, bridge, camp and cargo to expose the vegetation. Select **Plants only** to show the masks.

The 11 controlled surveys agree on 13,806 proposals to within 0.000008 world units in position. Roughshod retains 11,847 after clearance checks. Across the 22 views the combined visible plant area is 99.68% of the controlled render. Median overlap of occupied 40 × 40 pixel cells is 85.96%. Matching total area does not establish a match at each spot.

The generated underpass is the largest shortfall. In the passage rectangle Roughshod excludes three low shrubs along the tracks. The image has 13,179 plant pixels against 16,535 in the controlled source, or 79.7%. Synty silhouettes also change pixel coverage. The paint and wheel marks stay Roughshod’s. All 22 mask measurement rows match across desktops. The 16 full-colour desktop pairs differ by at most 0.209/255 in mean absolute RGB error, excluding the FPS strip in gameplay captures. Individual pixels differ more.

## Regression checks

[Linux suite](linux-suite.txt) · [Windows suite](windows-suite.txt) · [Linux walk and resize](linux-checks.txt) · [Windows walk and resize](windows-checks.txt) · [Launcher](launcher.txt) · [Windows resume](windows-resume.txt)

Both builds passed all 19 selected tests. The Windows shell disconnected from the last CTest command. The completed native CTest log supplied the 19 individual results. The expanded camp test then ran again on both systems after the resize assertions were added. It used the real override rebuild and rechecked the saved camp and motion trace. The launcher lists 49 checkpoints. The two native games reopened the camp, dust, pursuer and boss examples. These checks do not include the [known road and river failures](../critters/baseline.txt) or the [earlier expedition failures](../expedition/baseline.txt).

[Replay summary](replay-checks.txt) · [Linux](linux-replays.txt) · [Windows](windows-replays.txt) · [Western scenery](assets.txt) · [Actor visibility](pose-cache.txt) · [Particle rendering](particles.txt)

Seven seeds completed 41 floors, 294 fights and 497 room visits. The replay summaries on each desktop are byte-identical to the previous camp build, as are the 1,599 observed actor records. There are still 255 procedural observations across 69 identities. This sampling does not establish full encounter or model coverage.

[Cliff audit](cliffs.txt) · [Differences from the previous build](rock-change.txt)

The strict comparison with the preceding measurement table caught one change. The west 110% mean RGB error rose from 0.307 to 0.308 out of 255. Roughshod’s ground accumulates soil around placed stones, including in the terrain capture. The 18 native rock masks, 11 uploaded vertex exports and plateau placement file remain byte-identical. Minimum source overlap remains 99.990568%. A repeat reproduced all measured rows. One colour image in the repeat differed by one channel level. The original comparison thresholds passed without changes.

## Reproduce

Use the adjacent Dust Devils checkout with Playwright, a configured native build, NumPy, Pillow and SciPy. Run from the repository root.

```sh
cmake -S . -B build
cmake --build build --parallel 6 --target deathward deathward_gds_tests deathward_canyon_appearance_tests
build/deathward_canyon_appearance_tests --plants build/brush-linux.txt
for s in 42 1 2 3 5 10 13 22 36 52 72 73 76 129 255 879; do
  node scripts/canyon-plant-source.mjs build/brush-witness ../test-isaac "$s" || exit 1
done
python3 scripts/canyon-plant-windows.py build/brush-witness build/brush-linux.txt build/brush-current.csv
build/deathward_gds_tests --canyon-dressing build/brush-scenes
node scripts/canyon-cliff-reference.mjs build/brush-scenes ../test-isaac
python3 scripts/canyon-dressing-metrics.py build/brush-scenes
build/deathward_gds_tests --canyon-camp build/canyon-play-camp
build/deathward_gds_tests --canyon-dust build/canyon-play-air
python3 scripts/canyon-review.py camp --short-dev
```

The previous counts are preserved in [population.csv](population.csv). The optional `--before` input takes a raw export from the previous sampler. To recreate the combat checkpoints, use seeds 5, 10, 42 and 879 in the [current expedition commands](../lanterns/README.md#reproduce). Keep old saves with their own builds. The gameplay and source comparisons still need human review.
