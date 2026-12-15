# Glint · how well the player and wildlife stand out

15 December 2026 · [Transfer plan](../../../dust_devils_transfer.md) · [Ten matched comparisons](compare.html) · [Playtest](../review.html)

On Windows open `E:\Roughshod\canyon-transfer\glint\Play Outlaws.cmd`. On Linux run `python3 scripts/canyon-review.py --root build/glint --short-dev --site outlaw`. Press Esc, follow the trail to the bridge and compare the hat and coat in sun and shadow. Try **Play Stair** to check player visibility on the way up. The [four river and fire launchers](four.txt) share the same executable.

[![Player and two pursuers on the trail](outlaw.png)](outlaw.png)

## What changed

The [previous comparison](../ochre/README.md) measured most animal models at only one spot. This run adds 40 views. Five animals take turns at the same eight spots, each with a different heading. Each spot has one heading, so this set cannot separate the effects of turning from those of changing location. The existing stationary bee comparisons and the separate measurements at equal distances from the campfire remain.

The [player](../../../../src/render/Renderer.cpp), ordinary [buffalo, honeybee and bumblebee](../../../../src/render/EnemyModels.hpp) now use fixed material adjustments in the existing canyon character shader. The linear light multipliers before fog are 1.38, 1.52, 1.20 and 0.855 respectively. These are fitted to Roughshod’s materials. The lighting equations and the comparison characters come from Dust Devils at `ffc1a9f`. The boar and queen shifted in both directions across the sample, so their materials stay unchanged.

The player adjustment skips the hurt flash and death. Enemy adjustments use exact monster identities and the existing guards for ordinary colours. They leave variants that share a mesh alone. The code restores the shader uniform after the draw. There are no per-location corrections, changes to ground colour or new saved settings. The [Sunrise dark ground archive](../sunrise/DARK_GROUND.md) remains available.

## Measurements

Each cell is a mean absolute difference from the corresponding source views on a 0–255 brightness scale. Body uses the character's own projected mask. Contrast is the difference between the average of a seven-pixel band around the mask and the body. The source uses upright characters for the same gameplay roles. Keep that difference in mind when judging a flying insect or a quadruped.

| Sample | Earlier Linux | Glint Linux | Glint Windows |
|---|---:|---:|---:|
| Player brightness, 8 views | 10.16 | 3.11 | 3.14 |
| Player contrast, 8 views | 11.76 | 8.50 | 8.74 |
| Animal brightness, 40 views | 12.91 | 9.62 | 9.58 |
| Animal contrast, 40 views | 15.56 | 14.46 | 14.41 |
| Firelight contrast, 20 views | 9.16 | 8.81 | 8.82 |

Results vary by location. On Linux, player contrast [below the bridge](compare.html#road) moved from 37.43 to 33.11 against a reference of 21.17. At the edge of its shadow the result reached 49.71 against 49.44. The [stair](compare.html#stairs) went the other way, from 14.75 to 7.52 against 24.50. The area behind the player there averages 71.40 compared with 93.85 in the source.

For the bumblebee, the fixed bridge coordinates give a contrast of 30.13 against 51.59, up from 26.63. At the [same distance from each actual campfire](compare.html#bee-near), contrast rose from 55.78 to 59.30 against the same target. The two camps have [different offsets from the crossing](../firelight/README.md). Check the wings, dark boards and buffalo silhouette in motion. Visual approval remains open.

[Measurements by animal](characters.txt) · [All 290 samples](contrast.tsv) · [Largest differences](summary.txt) · [Capture list](images.txt)

## West stair background

[![The original road and two fitted cliff profiles](stair-background.png)](stair-background.png)

A follow-up check separated the steps from their surroundings. The original source groups 17 treads and 20 fittings before instancing. A copy of that group projected into the same view marks the timber. Excluding two pixels around both player masks and one pixel around tread edges leaves 6,856 samples. Their mean brightness is 87.90 in Dust Devils, 89.27 on [Linux](linux-stair.txt) and 89.21 on [Windows](win-stair.txt). Among 566 nearby pixels outside the stair, brightness is 138.95, 61.14 and 61.29 respectively. The earlier label “dark boards” misidentified the main difference.

The lower pictures show the Dust Devils terrain renderer using Roughshod’s room dimensions and roads, with characters, scenery and stair timbers omitted. Its cliff mask covers 467 of those 566 pixels in the four-room crossing and 459 on the generated nine-room floor at 110%. On a different layout at 75% with fourteen rooms this drops to 75. All four fitted reference meshes were within 0.000023 world units of the corresponding uploaded Linux vertex sets in both directions. The fit changes the background. Brightening the boards would move them further from the reference. Keep the chosen room controls and materials. The silhouettes and shadows still need review in motion.

To reproduce, use the same test executables and a fresh directory. Capture `--canyon-camera` in its `linux` and `win` subdirectories and `--cliff-floor-audit` in `audit` on Linux. Run [the source capture](../../../../scripts/canyon-stair-reference.mjs) with Node on the Linux directory, then copy `stairs-source.png`, `stairs-source-mask.png` and `stairs-steps.png` into the Windows directory. Run [the fitted surveys](../../../../scripts/canyon-stair-surveys.py) with Python on the parent directory and [the measurements](../../../../scripts/canyon-stair-metrics.py) on each platform subdirectory, passing `linux` or `win` as its second argument. All three original comparison crops reproduced exactly.

## Gameplay and build checks

[Linux](linux.txt) and [Windows](win.txt) each passed the 24 selected canyon tests, 30 fire contact checks, five save reopenings and 13 launcher checks. The [Linux replays](linux-replay.txt) and [Windows replays](win-replay.txt) matched Ochre on 18 floors and 128 fights, including all 767 actor observations per platform. The [Linux game and editor](linux-gds.txt) and [Windows game and editor](win-gds.txt) also passed. [Build hashes and Windows scan](release.txt) identify the executables.

The [review page](../review.html) passed desktop and mobile checks including both note exports. On Windows open `E:\Roughshod\canyon-transfer\glint\Compare Characters.html` for the self-contained comparison. All 30 offline pairs decoded. The camera and enemy sets each include a view named `stairs`. The first combined table selected the enemy for this label. The corrected export checks the group and view together against the displayed readings. All 40 images matched a second lossless export.

## Repeat the comparison

Use the test code from this revision on both builds. For the Linux baseline use the earlier `3fe0c873` versions of `src/render/Renderer.cpp` and `src/render/EnemyModels.hpp` in a separate build. Capture the groups `camera`, `visibility`, `outlaw`, `firelight`, `actors` and `wildlife` with `deathward_gds_tests --canyon-GROUP ROOT/BUILD/GROUP` using each group name and the build directories `before`, `linux` and `win`.

Generate the source in each `before` group with `node scripts/canyon-actors-reference.mjs ROOT/before/GROUP ../test-isaac`, using `canyon-camera-reference.mjs` for the camera group. From the project root, set `root` to the capture directory and run the following commands.

```sh
reports=docs/reports/dust-devils
python3 "$reports/ochre/contrast.py" "$root" > "$root/contrast.tsv"
python3 "$reports/ochre/summary.py" "$root" contrast.tsv
python3 "$reports/glint/check.py" "$root/contrast.tsv"
```

[Capture script](capture.mjs) records the exact crop windows and verifies the lossless WebP exports. The first Linux run stopped with exit 143 after the firelight group. The interrupted outlaw group and the full cast were run again from the same binary.
