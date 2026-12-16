# Rimrock playtest

**Correction, 16 December.** This report uses a fitted sand plane at 0. The [original Dust Devils ground box](../ground-contact/README.md) exposes more of the lowest shelf. The 101-pixel figure applies only to the fitted comparison.

[Plan](../../../dust_devils_transfer.md) · [Playtest notes](../review.html) · [Cliff comparison](compare.html) · [Settings test](README.md#fresh-experiment-and-resume)

Use **Play Canyon.cmd** in `E:\Roughshod\canyon-transfer\rimrock` for a normal run. In that folder, **Review.html** offers optional checkpoints and a notes export. Entries below distinguish measured differences from questions that require playing. No human acceptance is recorded for Rimrock.

| Decision | What the checks cover | What remains to judge |
| --- | --- | --- |
| 1. Cliffs | [Desktop reference](README.md) at 42 cameras, caps, rim closure, room size and reload | 101 pixels differ with fitted sand. See the corrected source comparison above. The game seals rim gaps with extra faces. Check shading and the joins on turns. |
| 2. Scenery | [Placement](../mesquite/README.md), [Roughshod sand and tracks](../ochre/README.md), camp and spent fire | Look for floating props, crowded approaches or abrupt transitions. |
| 3. Layout | [Dust Devils connection lengths](../routes/README.md#road-lengths), 40 generated floors, locks and one-way routes | Check how long it takes to move between fights. Automatic connection spacing is intentional. |
| 4. Elevation and rivers | 16 boundary and 20 interior rivers, wading, stair contact, deck, road and descent | Inspect the waterfall joins, bridge shoulders and visibility under the span in motion. |
| 5. Camera | 900 stair views, zoom, lanterns and dust simulation | Check how quickly foreground objects fade while turning and whether dust obscures threats. |
| 6. Characters | 30 actor cases, 1,440 poses, [earlier paired contrast measurements](../spurs/README.md) | The earlier outfit check found contrast reversals near the lantern and landings. Check these with the current lighting. |
| 7. Combat | Uphill and downhill shooting within a fight, sealed encounters, cover, movement, dodge, [firing audio](audio.txt) | Listen while moving and firing. Check whether enemies are easy to hit on the stairs. |
| 8. Progression | Normal-damage replays, shops, six rail yards, save, reward, exit and retry | Check difficulty and gate placement in later fights. **Play Late Floors.cmd** offers ten starting points. |
| 9. Maps | Discovery, hidden mines, locks, travel and PNG exports. [Rimrock compared with Chrome](maps/README.md) on the same routes. | The GPU browser comparison failed 155 of 384 minimap crops per platform. Check small dashes, shadows and fog, especially when the window is small. |
| 10. HUD | Half-heart damage, pickups, item charge, dodge, boss damage and both map controls | Check whether the attack gesture and counters are legible with helpers off. |

The browser comparisons use the selected Dust Devils source at `ffc1a9f`. The hub and booth modes have separate layouts. A high rock overlap measures the silhouette only. It cannot certify identical shading, animation, maps or gameplay.

## Test results

All [40 canyon tests](suite.tsv) passed on Windows and Linux. The original run covered 26 tests. Windows repeated two timeouts on unchanged executables. The [expedition test](settings.txt) ran directly on each desktop. The final group of 13 passed on the first attempt. The table lists elapsed time for successful CTest runs. Test durations include parallel execution and are unsuitable for comparing performance.

The [selected gameplay results](gameplay.txt) agree on both systems. The travel driver walked 16 configurations spanning 98 floors, 1,191 room visits and 2,212 crossings per platform. It skips combat to test navigation, locked approaches and key payments. The separate campaign replays exercise combat. Neither can judge the feel of a fight or the clarity of a warning.

To run the same suite after building the test targets use `ctest --test-dir build -R '^canyon_' --output-on-failure`. The Windows build also needs `-C Release`. The [audio comparison](../../../../scripts/canyon-shot-reference.mjs) runs independently with `node scripts/canyon-shot-reference.mjs ../test-isaac`.
