# Character scale and footing in the canyon

[Live Linux frame](crossing.png) · [Compare 12 sets of three views](compare.html) · [Play the crossing](../../../short_development_mode.md#elevated-crossing) · [Review the camera](../camera/README.md)

Run `./build/deathward --short-dev --canyon-crossing --seed 42 --fps-cap 60`. Take the west stairs, turn around on them and watch the player's feet and the approaching pursuers. On the deck, check the space between the health strips and the heads. For all three lookout stairways, use the [15-room launch](../../../short_development_mode.md#five-elevated-fights). Human review is open.

## How to read the pictures

Each triplet uses the same 320 × 240 crop of a 1280 × 800 frame. Left is the running Dust Devils game at `ffc1a9f`, centre is Roughshod before the adjustments to actor size and footing, right is Roughshod after them. The [capture script](../../../../scripts/canyon-actors-reference.mjs) uses the source actors spawned by `main.js`, sets the actual `frontier.js` pose, stops the clock and places each actor at the corresponding crossing coordinates. The test removes the other opponents for that view. It records the [source](donor.json), [previous](before.json) and [current](actors.json) dimensions, plus isolated masks and eight views at 45° increments. Both engines independently compute the elevation and camera. Each mask is rendered separately so a rail or a prop cannot change the measured size.

The donor has standing melee, ranged and boss characters. Roughshod keeps the Synty characters and [Polyperfect animal rigs](../../../../assets/animals/README.md), animation timing, proportions, relative size of variants, champion and shrink effects. The [actor renderer](../../../../src/render/EnemyModels.hpp) applies one uniform fit at the reference pose and uses it throughout motion. It restores the prior scale outside the canyon. The new presentation changes neither the hit volumes nor the way a shot selects a target.

| Comparison | Result |
| --- | --- |
| Standing player | 2.399046 world units. The [eight player comparisons](../camera/compare.html) also measure the floor projection and the visibility under the bridge. |
| Two standing pursuers | 2.012926 units, including the step and deck samples. The slimmer Synty silhouettes occupy 71–81% of the reference area. Headless versions inherit their original body's scale. |
| Upright meerkat | 2.314683 units standing. The fur was almost indistinguishable from the sand. Its local contrast increased from 0.8 to 47.2, compared with 56.5 in the reference. |
| Spider, buffalo, two bees, boar, queen and stationary sentry | The area summed over eight directions is between 99.79% and 100.50% of the reference role. A particular direction can differ more. |

See the [original](before.md) and [adjusted](after.md) results. For those seven unlike shapes we used the square root of the ratio of reference pixels to original pixels. An area comparison accommodates the long boar, the short spider and the broad wings while preserving their shape. This is an adaptation. The figures do **not** establish exact visual parity. The final column is the residual area-based factor, a diagnostic that is not applied a second time. Contrast measures the absolute difference in mean display luma between the masked region and a seven-pixel border, on a 0–255 scale. The player's stair contrast improved from 10.5 to 14.5. The reference measures 24.5. The shadowed stair rail still needs a visual check.

## Boots and boards

The collision surface is a smooth ramp. The stair model has separate horizontal treads. During the first walking check a boot reached more than half a unit into the boards. [CanyonFooting](../../../../src/render/CanyonFooting.hpp) now moves the render origin up by the support needed under the posed sole, using the plane through the tread centres. Using just the lowest point on each shoe produced visible jumps when the foot rolled. Sampling the full sole reduced the largest observed change from 0.143 to 0.0843 units per sample. On flat ground the adjustment is zero.

The [independent check](../../../../tests/canyon_actor_checks.hpp) intersects vertical rays through the animated soles with the triangles of the actual wooden boards. Each row covers 121 frames of the player and a pursuer. Numbers are the lowest and highest signed clearance of the supporting shoe. Negative values indicate overlap. The planted sole can cross a step. Moving the whole body cannot bend the boot around an edge.

| Route | Player | Pursuer |
| --- | ---: | ---: |
| West up | −0.1063 to +0.0669 | −0.1063 to +0.0890 |
| Deck | −0.0972 to +0.0453 | −0.0572 to +0.0108 |
| West down | −0.1028 to +0.0328 | −0.1064 to +0.1054 |
| Slide | −0.0730 to −0.0077 | −0.0730 to −0.0077 |
| Signal Ridge | −0.1165 to +0.0717 | −0.1191 to +0.1053 |
| Smuggler’s Perch | −0.1067 to +0.0632 | −0.1096 to +0.0965 |
| Sun Temple | −0.0934 to +0.0520 | −0.0964 to +0.0846 |

The [raw results](checks.txt) cover 1,694 actor samples on those routes. The separate 840-pose test exercises 14 enemy variants across the 11 skinned slots. It checks identical bone transforms, vertex positions and normals with the fit turned off and on, plus containment by the bounds used for camera and shadow visibility. The stationary sentry is a separate static asset. The 12 comparison renders each require identical simulation snapshots before and after the frame. The later-floor procedural bosses have no equivalent in this sample. Review of those appearances, dense groups and player readability in motion remains open.

## Repeat the measurements

Run from the Roughshod root with the sibling Dust Devils checkout and its installed browser dependencies.

```sh
cmake --build build --parallel 10 --target deathward deathward_gds_tests
build/deathward_gds_tests --canyon-actors build/actors
node scripts/canyon-actors-reference.mjs build/actors ../test-isaac
python3 scripts/canyon-actor-metrics.py build/actors
ctest --test-dir build -R '^(canyon_camera|canyon_actors|canyon_encounter)$' --output-on-failure
```

The previous frames preserve the build before this change. A rerun measures the current code. The gallery crops and numerical summaries are included here so inspecting them needs no local browser automation or running game.
