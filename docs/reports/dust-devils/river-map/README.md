# River discovery on the terrain map

**14 December.** Seed 42, 14 rooms, 110% scale. Open `%LOCALAPPDATA%\Roughshod\canyon-transfer\air\Play River.cmd` on Windows or run `python3 scripts/canyon-review.py --site ford` from the Linux checkout. Press **Esc**, then **M**.

| View | What to check |
| --- | --- |
| [Before walking across](river-approach.png) | Room 13 is hidden. There is no travel route to the far bank. |
| [Temporary developer reveal](river-reveal.png) | In the lower left, the wooden deck runs between two rooms. Water extends to both sides. The far bank remains unavailable for travel. Turn reveal off to restore the previous fog. |
| [After walking south over the bridge](river-map.png) | Only the explored strip is visible. Selecting room 5 shows the return route. |

The full map uses the same scene as the main game. The quick minimap keeps the Dust Devils route symbols. [Compare the two games at the bridge](../ford/compare.html#deck). The seed and room count above have an eligible river site. Other layouts can be dry.

## Automated checks

The [river scenario](../../../../tests/canyon_site_checks.hpp) now runs as `canyon_river_map` in CTest. It uses a private save and the actual game and renderer. It tests the river setting, rebuilding, export, opening the saved approach, temporary reveal, discovery, crossing in both directions and the map route. Without an output argument the test removes its own temporary directory.

[The image check](../../../../tests/canyon_atlas_checks.hpp) samples the full terrain photo and the GPU map texture after fog but before drawing the route. It projects three strips at deck centre and 2.8–3.6 units to each side. The score is the mean of the lesser of green and blue minus red. Water is positive and the wooden deck is negative. The fog itself scores +14. The test requires more than +20 on both sides and less than −35 in the middle when visible. It also checks the underlying terrain in all four states.

| Map state | West | Deck | East |
| --- | ---: | ---: | ---: |
| Before the crossing | 14 | 14 | 14 |
| Developer reveal | 89 | −160 | 77 |
| Reveal turned off | 14 | 14 | 14 |
| Both banks visited | 36 | −160 | 30 |

[Both desktops](checks.txt) produced the same scores. The before and restored map screenshots matched outside the FPS counter. The discovered view also matched the [Air build](../air/README.md) on each platform. A separate Windows gameplay frame at the bank differed from the earlier capture by one blue value at one pixel. The test code leaves the game and save format unchanged.

[Six Linux terrain and route checks](linux-routes.txt), [five Linux game checks](linux-atlas.txt) and [four Windows checks](windows.txt) passed. This covers one rendered river site. The separate [movement checks](../air/bank-motion.txt) cover 32 bridges. Human review of the banks, waterfall and approach remains open.

```sh
ctest --test-dir build -R '^canyon_(river_map|ford|atlas|rivers|roads)$' --output-on-failure
build/deathward_gds_tests --canyon-ford build/river-inspection
```
