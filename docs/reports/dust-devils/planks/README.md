# River footbridges, 15 December

[Compare the boots on both rivers](compare.html) · [Playtest all ten decisions](../review.html) · [Transfer plan](../../../dust_devils_transfer.md)

## Play

On Windows open `E:\Roughshod\canyon-transfer\planks`. The launchers share `cmake\Release\deathward.exe`. Each checkpoint starts with a private save. Press **Esc** to continue. Earlier builds and their saves stay together in their own directories.

On Linux use `python3 scripts/canyon-review.py --root build/planks --site ford` from the repository. Substitute a site from the table.

| Windows | Linux | Check |
| --- | --- | --- |
| Play River.cmd | `ford` | On seed 42, cross the interior river beside the wagon. Stop in the middle, change direction and walk onto both banks. |
| Play Boundary.cmd | `inlet` | On seed 14, walk from the waterfall and sandbar across the longer span. Look for a sudden rise or dip at either landing. |
| Play Shore.cmd | `shore` | Start at the other end of the boundary bridge. |
| Play Camp.cmd | `camp` | Touch the entrance fire on seed 42. A hit costs one half-heart. |
| Play Fireplaces.cmd | `fires` | On seed 5 touch a lit fire, extinguish it and touch the same spot. |
| Play Route.cmd | `route` | Press **M** and select **Bandit Bluff**. Press **Enter**, then travel back to **Entrance**. |

**Play Layout.cmd** starts a fresh expedition. Choices **1** and **2** use the same seed at 110% and 111%. Choice **8** uses 15 rooms at 150%. Use **Esc → Game Tuning → Rooms** for typed changes. River settings still wait for a floor rebuild and can be saved as an experiment. The [Ink review](../ink/README.md) lists the earlier map comparisons and Linux layout commands.

## Measurements

The river bridge is separate from the elevated trestle. In Dust Devils `ffc1a9f`, the boards in `main.js` have centres at 0.058 and thickness 0.13. Their tops sit at 0.123. Roughshod fits the span to each river and keeps the original walkable plane. The previous renderer positioned boots at that plane and hid part of the feet.

The [contact code](../../../../src/render/CanyonFooting.hpp) now uses the [same dimensions as the fitted boards](../../../../src/render/CanyonFordMesh.hpp). The render offset follows the animated sole and eases onto the apron. It supports the centre of the stance as the trailing foot leaves the bridge. The 0.4-unit transition and 0.15-unit stance allowance are rendering choices for the Roughshod rigs. Grounded animal rigs keep their authored stride and hop relative to the deck. Flying and elevated actors retain their own height. The simulation, walking paths, wading limit, camera, attack and collision geometry are unchanged.

The [regression test](../../../../tests/canyon_actor_checks.hpp) takes 60 poses per second in both directions at speed 5. It casts rays from the actual player and pursuer boot vertices against the 21 fitted plank meshes. A supporting foot below the wood has negative clearance. The test measures sole clearance in the interior, checks the largest frame-to-frame change in render offset along the whole walk and checks the unmodified stance one unit beyond each end. It also checks camera and shadow bounds, a spider with a nonzero hop, a flying bee and the same two creatures above the bridge.

| River | Poses per actor | Lowest player clearance before | Lowest pursuer clearance before | Largest absolute error after, both actors | Largest change per frame after |
| --- | ---: | ---: | ---: | ---: | ---: |
| Interior | 192 | −0.166686 | −0.142118 | <0.000003 | 0.041955 |
| Boundary | 324 | −0.166939 | −0.142117 | <0.000002 | 0.041979 |

The baseline measurements used Linux. Both current builds passed the same limits. The first fixture incorrectly expected the enemy model's native floor offset to be zero. After correcting that comparison, both original crossings failed for actual boot clipping. The first correction met the contact limit but changed player height by 0.061 on one frame. Accounting for the stance kept the transition under the original 0.05 limit. [Baseline and intermediate readings](baseline.txt) include those failures.

## Visual evidence

[Interior comparison](compare.html#ford) · [Boundary comparison](compare.html#shore) · [Linux](linux.txt) · [Windows](win.txt)

The [browser reference](../../../../scripts/canyon-ford-reference.mjs) ran the original Dust Devils landmark and rock functions. All [605 records](source.txt) retained their exact component types and colours. The largest local transform difference was below 0.000001 on both platforms. This check precedes fitting the art to each native river. The review reuses the [source frame](../ford/deck-source.webp) after checking it against the fresh capture.

The [frame check](verify.py) compares 14 pairs per platform before and after the change. It excludes the changing FPS counter. At a threshold of more than 12 levels in any colour channel, every changed pixel fell inside the actor and shadow crop in the three bridge views. The waterfall and three map views on each river had no differences over that threshold. The first comparison incorrectly assumed the two landing frames were on distant dry ground. Both walks stop within the transition, and the atlas also puts its FPS counter on the left. The check now accounts for those positions and tests the unaffected areas separately.

The close-ups retain the exact pixels from gameplay. The full-scene previews use WebP. The reference bridge spans a straight channel. Course, room size, ground, fitted span and Synty models differ here. The numerical checks cover the sampled walking poses. Review running, dodging, diagonal steps and the transition at normal playing speed before visual acceptance.

## Playable build checks

The [Windows](win.txt) and [Linux](linux.txt) builds each passed 20 tests. Seeds 42, 38 and 81 replayed 18 floors and 128 fights on each platform. The exit and campaign summaries matched Ink. Both builds reopened all five combat checkpoints. The fire checks measured a half-heart of player damage and 10 HP of spider damage on lit fireplaces, with no damage after extinguishing them.

On each system the checks opened 11 saved scenes including Boundary, River, Camp and Fireplaces, then started layouts 1 and 8. The original saves retained their hashes. Windows Defender reported no detections on the new game executable or its two test binaries. The review page and both galleries passed at 390 and 1290 pixels, including all ten decisions, note export and both platforms' bridge frames.

The dry cliff checks ran separately with no actors. The [Linux](cliff-linux.md) and [Windows](cliff-win.md) results matched the previous Creek audit on each platform. Across 36 views the minimum silhouette overlap with Dust Devils was 99.991329%. The largest nearest-vertex distance across 20 surveys was 0.00002291 world units. The small raster and geometry differences remain measurable.

## Reproduce

From the repository, with the matching game and test build, the adjacent Dust Devils checkout and the [browser dependencies](../sundial/README.md), run the following in a graphical session. Use a separate output directory per build and platform.

```sh
out=$(mktemp -d /mnt/e/Roughshod/canyon-transfer/checks/footbridge.XXXXXXXX)
build/deathward_gds_tests --canyon-ford "$out"
node scripts/canyon-ford-reference.mjs "$out" ../test-isaac
ctest --test-dir build -R '^canyon_(river_map|ford|actors|fire_walk|river_stair|river_turn|river_key)$' --output-on-failure
build/deathward_gds_tests --cliff-floor-audit "$out/cliffs"
node scripts/canyon-cliff-reference.mjs "$out/cliffs" ../test-isaac
python3 scripts/canyon-cliff-metrics.py "$out/cliffs"
```

Set `before` to the corresponding Ink output directory. Run `python3 docs/reports/dust-devils/planks/verify.py "$before" "$out" linux` or substitute `windows` for the native Windows captures. Use `--publish` to regenerate the comparison images. See the [campaign and staging instructions](../silhouette/README.md#reproduce-the-checks) for the other saves. The Linux runner was interrupted during seed 38. After confirming the processes had exited, the remaining 13 tests and the whole seed 38 recording and replay ran again.
