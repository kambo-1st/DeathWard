# Calico · Shadows under the player and enemies

[Compare seven scenes](compare.html) · [Play all ten checks](../review.html) · [Transfer plan](../../../dust_devils_transfer.md)

The previous build drew Roughshod’s directional shadows. It missed a second shadow that Dust Devils places directly under each character. Look between the boots on the [bridge deck](compare.html#coat-deck), where the longer sun shadow falls to the right.

On Windows open `E:\Roughshod\canyon-transfer\calico\Play Canyon.cmd`. To start in a fight, open **Play Pursuit.cmd** or **Play Outlaws.cmd** and press **Esc**. **Play Span.cmd** starts at the bridge. **Review.html** links to the offline comparisons. On Linux run `python3 scripts/canyon-review.py --site pursuit --short-dev`. Use the Original visual style.

## What changed

The [renderer](../../../../src/render/Renderer.cpp) uses the plane from Dust Devils `main.js` at `ffc1a9f`, functions `cowboy` and `shadow`. Its width is 5.4 times the character’s source scale, and its vertical offset is 0.012 times that scale. The player uses 0.354, ordinary enemies 0.322 and bosses 0.57. The [existing 128-pixel radial texture](../../../../src/render/ParticleEffects.cpp) matches the four alpha stops in `soft`. The [contact pass](../../../../src/render/PostProcess.cpp) uses the original #230f18 tint and 85% opacity. It tests against the scene depth without writing depth. The mask blends in linear light before the lens. Sun shadows and dust remain independent.

Roughshod keeps the Synty bodies, cloth colours, animations, terrain dimensions and wagon tracks. The adapted shadow follows the supporting layer, including the river footbridge. Actor visibility, champion opacity and size modifiers still apply. Props, mounted carts and hidden or buried enemies do not get standing shadows. This adds no tuning or save fields. Two experimental fabric colours were tested separately and left out after they increased the torso brightness error.

## What the pictures establish

We used the source renderer twice with the same seed 42, camera, actors and poses. The control hides only the two soft planes. All pose masks and eight-heading silhouettes remain identical. We also captured each desktop before and after the change. The [comparison](compare.html) offers all three pairs, including the weakest match.

| Mean absolute error on a 0–255 scale | Before | Linux | Windows |
|---|---:|---:|---:|
| Effect of the shadow around the enemy, 46 views | 3.623 | 0.672 | 0.670 |
| Effect around the player, 13 views | 2.357 | 0.914 | 0.913 |
| Whole enemy contrast, Linux | 11.70 | 15.65 | — |
| Whole enemy contrast, Windows | 11.42 | — | 15.25 |

The [enemy shadow measurement](contacts.tsv) takes a 72 × 52 pixel rectangle centred on the projected feet, excluding both character masks and their two-pixel margins. It compares the change in brightness at each shared pixel against the change in Dust Devils. The previous build had no contact layer. On each desktop 45 of 46 views improved. The [bee beside the lantern](compare.html#bee-lamp) got worse. The [player check](player.tsv) uses a separate 104 × 68 pixel window at the camera centre, including the player. All 13 improved. The 46 cases include repeated camera positions, eight idle and walking directions and colour controls.

**Whole-character contrast is still open.** We also measured the brightness of the seven-pixel surround minus the body, using each character’s actual silhouette. The [outlaw on the deck](compare.html#coat-deck) now reads lighter than the surrounding planks on all three renderers. At the [lantern](compare.html#coat-lamp) the sign went the other way. The Dust Devils gap is +4.67, Linux −6.13 and Windows −5.50. [Wagon tracks](compare.html#idle-0) are darker here than the original sand. [Camp foliage](../lanternlight/README.md) also differs. These affect the full contrast result even when the shadow itself is closer. Human readability in motion remains unverified.

## Reproduce

Use the `b5f44069` game test binary for `before` and `before-win`. Use the new binaries for `linux` and `win`. On each desktop run `deathward_gds_tests` with `--canyon-visibility`, `--canyon-firelight` and `--canyon-outlaw`, giving each command a separate output directory named after its mode under the corresponding build folder. From the repository root, with `out` set to the parent of the four folders, run

```sh
for group in visibility firelight outlaw
do
    node scripts/canyon-actors-reference.mjs "$out/before/$group" ../test-isaac
    node scripts/canyon-actors-reference.mjs "$out/before/$group" ../test-isaac --no-contact
done
python3 scripts/canyon-contact-report.py "$out" "$out/report"
ctest --test-dir build -R '^canyon_(dust|visibility|firelight|actors)$' --output-on-failure
```

The [automated renderer check](../../../../tests/canyon_dust_checks.hpp) samples the actual resolved mask for each scale, overlapping pairs, an opaque upper deck and an empty frame, before and after resizing. A first Linux compilation overlapped the test edit and missed the new assertions. The rebuilt binary printed both required passes. The initial Windows build session ended during compilation. After the worker exited, the incremental rebuild and scan completed. Both platforms used two-sample rendering. The fallback single-sample path and browser rendering have no new measurements.

## Playable build checks

The [Linux log](linux.txt) and [Windows log](win.txt) each record 26 passing canyon tests, six save checks, the visitor regression suite and 24 launches with private saves. Five campaign replays covered 32 floors, 229 fights and 388 public room visits on each desktop. All eleven selected checkpoints reopened. A session interruption cut short the Linux launcher check at Span. The remaining Span and Outlaws checks passed on rerun.

The [review page checks](checks.txt) cover all ten steps and both copies of the seven-scene gallery at two viewport widths. The [stair encounter](pursuit.png) comes from a scripted Windows capture. Its frame counter includes the capture workload and cannot be used to estimate gameplay performance.
