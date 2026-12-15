# Canyon launchers and travel on seed 42

Open `E:\Roughshod\canyon-transfer\wayfinder` on Windows. The game is `cmake\Release\deathward.exe`. Use the launchers to open specific checkpoints. Each launch makes a separate copy of the save. Press **Esc** to resume.

| Windows | Linux argument to `python3 scripts/canyon-review.py` | Scene |
| --- | --- | --- |
| Play Boundary.cmd | `--site inlet` | Boundary river and waterfall |
| Play River.cmd | `--site ford` | Interior stream near the wagon |
| Play Camp.cmd | `--site camp` | Lit entrance fire |
| Play Fireplaces.cmd | `--site fires` | Seven destructible fireplaces |
| Play Route.cmd | `--site route` | First floor with six rooms cleared |

In **Play Route**, press **M** and select **Bandit Bluff** at the right end of the upper bridge. Press **Enter** or choose **Travel Here**. Once there, open the map again and select **Entrance**. The first path goes around to the stairs and crosses the deck. The return goes down the one-way chute.

[![Selection in the playable build](checkpoint.png)](checkpoint.png)

The check starts with normal health and damage. It plays recorded campaign commands until the player returns to Entrance, quits and reopens that save. It then uses M, pointer clicks and Enter in the game. Both trips finished with six clears, six half-hearts and no invincibility. The launchers enable short-development controls for review.

## Matched destinations

The previous full map drew three translucent strokes behind the dashes. This made a heavy, uneven border at bends. The current renderer follows `atlas.js` and `index.html` at Dust Devils `ffc1a9f`. It keeps the 1586 × 992 projection, the five-unit cream stroke, six on and eleven off, rounded ends, miter joins and a single blurred shadow one pixel below the combined shape. The renderer reuses a texture bounded by the selected route. Deselecting hides it. Changing the room, path, terrain, survey or viewport invalidates it. Movement and the numbered PNG export retain their existing paths.

| View | Dust Devils on the same terrain | Earlier Roughshod | Current Roughshod |
| --- | --- | --- | --- |
| Ascent at 1280 × 800 | [![Source climb](climb-1280-source.png)](climb-1280-source.png) | [![Earlier climb](climb-1280-before.png)](climb-1280-before.png) | [![Current climb](climb-1280-linux.png)](climb-1280-linux.png) |
| Return at 640 × 480 | [![Source return](return-640-source.png)](return-640-source.png) | [![Earlier return](return-640-before.png)](return-640-before.png) | [![Current return](return-640-linux.png)](return-640-linux.png) |

These controlled frames use four cleared rooms to isolate selection. The playable save above has six. Each build supplies its own survey photograph and world coordinates to the original JavaScript, Three.js camera and browser CSS. The test reassigns the three task indices for the nine-room floor. The original task names and browser controls remain visible. The reference checks presentation on this graph, not the original game's entire floor.

For each of three paths at five window sizes, subtract the unselected frame from the selected one in each renderer. Within the bounds of the projected route plus 16 pixels, exclude all pin outlines. A pixel counts if any channel changes by more than 12 in either direction. Overlap is intersection divided by union. Mean error averages absolute differences between RGB changes on that union. The light-only column counts positive changes above 12 to separate most of the stroke from the shadow. No image alignment, scaling or colour adjustments were applied.

| Measure over 15 cases | [Earlier Linux](before.tsv) | [Current Linux](linux.tsv) | [Current Windows](win.tsv) |
| --- | ---: | ---: | ---: |
| 1280 × 800 ascent overlap | 85.25% | 97.42% | 97.42% |
| Lowest overlap including shadow | 62.59% | 84.36% | 84.58% |
| Lowest light-only overlap | 64.85% | 95.36% | 95.36% |
| Largest mean RGB error | 32.16 | 2.40 | 2.38 |

All 15 paths improved in both overall overlap and colour error against the Linux baseline from `ef29c356`. The 159, 43 and 102 projected points agreed with the source within 0.000077 map units. An additional attempt to reuse the Linux input file on Windows correctly failed the identical-input check. A link height differed by 0.000000477 and its projection by 0.0000305 units. Each platform used a fresh matching browser reference for the table.

**Open visual differences** include faint shadow edges, particularly at 640 × 480, pin antialiasing and the small-window panel dimensions. The measurements exclude pin and panel appearance. Roughshod retains its type, objectives and room names. Human visual review remains open.

## Verification

[Windows](win.txt) and [Linux](linux.txt) each passed 14 focused tests. The four requested scenes and Route opened in actual game windows and closed with the original save hashes intact. Windows also launched Stair. Each of the seven lit fireplaces and the campfire cost the player one half-heart and a susceptible spider 10 HP in contact tests. Spent fireplaces caused no damage. All 404 quick minimap comparisons per platform passed again, with minimum overlap of 90.749% and maximum mean error of 3.995. The five full map states retained at least 99.845% fog overlap.

An earlier stale test binary interpreted the new flag as an output directory and ran the default demo checks. The test program now rejects unknown long options. The rebuilt travel test generated the checkpoint and verified the trip on each platform.

### Reproduce the route comparison

Run from the repository root with a built game, a graphical session, the adjacent Dust Devils checkout and the existing [browser comparison dependencies](../sundial/README.md). Use a new capture directory.

```sh
out=$(mktemp -d /mnt/e/Roughshod/canyon-transfer/checks/routes.XXXXXXXX)
build/deathward_gds_tests --canyon-routes "$out"
node scripts/canyon-atlas-reference.mjs "$out" ../test-isaac --routes
python3 scripts/canyon-route-metrics.py "$out" --baseline docs/reports/dust-devils/wayfinder/before.tsv
build/deathward_gds_tests --canyon-travel-review "$out/trip"
```

The [staging script](../../../../scripts/stage-canyon-review.ps1) requires a fresh destination and generates the checkpoints with the test executable from the same build. Keep each release with its own saves. The earlier `creek` build remains independent.
