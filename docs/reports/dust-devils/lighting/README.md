# Character visibility and canyon lighting

14 December 2026 · [Compare 194 views](compare.html) · [Review the ten decisions](../review.html) · [Transfer plan](../../../dust_devils_transfer.md)

## What to inspect in the game

Use [Play Canyon](../../../short_development_mode.md#generated-cliffs-and-stair-forks) for ordinary play. For the crossing used in these measurements, open `%LOCALAPPDATA%\Roughshod\canyon-transfer\ridge\Play Crossing.cmd` on Windows or run the Ridge game with `--short-dev --canyon-crossing --seed 42 --fps-cap 60`. Leave helpers off, start at the foot of the west stair and follow the rail onto the deck. Check how easily you can pick out the hat and coat in motion. Static comparisons on their own cannot confirm that.

[Linux game view](crossing.png) · [Both desktop launches](launches.txt). The launch tests used muted audio and separate data directories. The Windows test waited for a campaign save that this short review does not create, then confirmed the game window and a clean exit. Its 67-second timestamp includes that wait.

* [West stair](compare.html#camera-stairs). The player has less contrast against the boards in Roughshod. The average character and surrounding brightnesses are 56.5 and 70.9 on Linux, against 69.4 and 93.9 in Dust Devils. Brightening the whole player would reduce the difference on this stair.
* [Deck](compare.html#actors-deck) and [outlaw](compare.html#actors-outlaw). The source character is lighter than the local background. The retained character is darker. This occurs in two of the 186 enemy views on both platforms. The reference has a pale head and the Roughshod model wears a dark hat. The nearby lighting and rails also differ.
* [Bumblebee](compare.html#actors-bumblebee). The bee has lower contrast. Its average brightness differs from the reference role by just three levels on Linux, while its surroundings differ by almost 29. The source has a fire and plants beside the reference character. Matching a single brightness number by darkening the insect would affect it throughout the game.

This pass leaves the art and live lighting unchanged. **The controlled material comparison passed. Character visibility is still open.** The biggest differences need to be judged in motion against the retained ground, props, shadows and character designs.

## What was measured

The main game's renderer captured the player in eight views and 186 enemy poses on Linux and Windows. Each one uses its own silhouette mask. The reference captures use Dust Devils at `ffc1a9f`, the same floor point, projected feet and reference role. On the two faded bridge views the reference comparison uses the [separate underpass capture](../camera/README.md#bridge-visibility). Enemy references represent roles. They do not contain Roughshod’s pack models.

[The gallery](compare.html) uses identical crop coordinates for the three images in each view. It shows the original pixels at their native size when space permits. The two zoom modes and the brightness numbers make it possible to spot a dark actor on a dark background, even when its height is right. [Browser checks](gallery.txt) cover all 582 crops, both desktop choices, chart links, filters and navigation.

Brightness is measured on the displayed image with the same RGB weights as the earlier checks. The surrounding band extends seven pixels from the mask. We recorded both the size and direction of the difference. On Linux 173 of the 186 enemy views were within three levels of the source contrast. On Windows 172 were. One of eight player views met that description per desktop. These counts describe the samples. They are not acceptance thresholds. [Full breakdown](visibility.txt)

| Capture | Linux | Windows |
| --- | --- | --- |
| Player, camera, bridge fade | [Eight views](camera-linux.md) | [Eight views](camera-windows.md) |
| Enemy height, pose, area and contrast | [186 views](actors-linux.md) | [186 views](actors-windows.md) |
| Lighting and fog | [Summary](linux.txt) · [per chart](linux.json) | [Summary](windows.txt) · [per chart](windows.json) |

The existing pose and projection tests passed on both platforms. They compare upright height, soles, ground projection, specific airborne and detached states, and the total projected area of broad or low bodies across eight directions. The area tests retain intentional size variants. The gallery's raw area percentage includes those variants. Matching the total area is a proxy for scale when silhouettes differ. It does not imply matching height or shape from every direction.

## Isolating light from the art

[The native check](../../../../tests/canyon_light_checks.hpp) draws 25 rows of colour on identical flat surfaces with eight orientations at five camera depths. Seven distances from the world origin, including the climate clamp and a position beyond it, are tested at 45° and 135° yaw. Each desktop therefore draws 14,000 coloured facets per pass. The [browser driver](../../../../scripts/canyon-light-reference.mjs) reads the same triangle vertices and colour bytes, uses the original character paint, runs the source `lighting()` function and captures both sides of the actual `lens()` pass. The game uses its existing MissionLighting actor shader and PostProcess. The test removes occluders, additional fires and actor-specific colour adjustments.

The maximum error across sun, sky, fog and intensity inputs was less than 0.00000036. The [native inputs](targets.json) and [source outputs](source.json) are recorded. The [measurement script](../../../../scripts/canyon-light-metrics.py) compares all pixels, then separately measures the inside of each 32-pixel square after omitting three pixels along its edges. There are 28,392,000 interior channel samples per desktop and pass.

| RGB error on a 0–255 scale | Linux | Windows |
| --- | ---: | ---: |
| Mean before grading, inside | 0.0268 | 0.0268 |
| Largest before grading, anywhere | 1 | 1 |
| Mean after grading, inside | 0.1385 | 0.1892 |
| Largest after grading, inside | 7 | 7 |
| Mean after grading, whole frame | 0.1693 | 0.2091 |
| Largest after grading, anywhere | 22 | 22 |

Compare the [start before grading](charts/45-0-source.png) with [Linux](charts/45-0-linux.png) and [Windows](charts/45-0-windows.png), then the [outer canyon after grading](charts/135-136-graded-source.png) with [Linux](charts/135-136-graded-linux.png) and [Windows](charts/135-136-graded-windows.png). These results cover the sampled surfaces. Edge and grading differences remain.

The first driver read the paint bytes at the wrong vertex offset. An opaque-alpha check and uniform-row check now catch that. A second trial rendered straight to the browser canvas and produced large fog errors. That path mixes fog in display space. The actual source lens first draws into a linear half-float target. The corrected driver reads that same target and then records the graded canvas. No production shader was adjusted to fit either faulty trial.

## Repeat

Use a graphics desktop, a current build of `deathward_gds_tests`, the sibling Dust Devils checkout with Three.js and Playwright's Chromium, and Python with NumPy and Pillow. Use fresh output directories for each platform. Run the three native commands with the corresponding Windows executable for the Windows directory. With identical view lists the same source pose captures are suitable for both platforms. Compare each lighting run against its own exported triangles.

```sh
r=build/light-review
mkdir -p "$r/camera" "$r/actors" "$r/light"
./build/deathward_gds_tests --canyon-camera "$r/camera"
./build/deathward_gds_tests --canyon-actors "$r/actors"
./build/deathward_gds_tests --canyon-light "$r/light"
node scripts/canyon-camera-reference.mjs "$r/camera" ../test-isaac
node scripts/canyon-actors-reference.mjs "$r/actors" ../test-isaac
node scripts/canyon-light-reference.mjs "$r/light" ../test-isaac
python3 scripts/canyon-camera-metrics.py "$r/camera"
python3 scripts/canyon-actor-metrics.py "$r/actors"
python3 scripts/canyon-light-metrics.py "$r/light"
```

[The comparison exporter](../../../../scripts/canyon-visibility-report.py) takes the Linux directory, Windows directory and output directory. It writes the cropped views and readings for the page. The full-size game captures and all charts remain in the local build directories.
