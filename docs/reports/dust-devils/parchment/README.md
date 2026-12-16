# Route previews during combat

**Open `E:\Roughshod\canyon-transfer\parchment\Play Outlaws.cmd`** or use `python3 scripts/canyon-review.py --root build/parchment --site outlaw` on Linux. Press Esc, then M. Select the rightmost checkmark, Treasure 8. The route runs down the road to the entrance and turns right. The location card says **Cleared** and the button says **In Combat**. Enter should leave the [map open](outlaws.png). Press M again to resume the fight.

[Switch between the browser, Linux and Windows](compare.html) · [Measurements](routes.tsv) · [Playtest checklist](../review.html)

## What changed

Previously the map used the automatic walking route for drawing. Entering combat erased the line and replaced every location description with a travel warning. The same issue hid the preview to an unvisited room in developer reveal.

The map now follows the distinction between destination selection in Dust Devils `atlas.js` and travel in Roughshod. [CanyonMap](../../../../src/core/CanyonMap.hpp) uses the breadth-first search in `trail.js` at `ffc1a9f`, preserving neighbour order, the visited filter and the downhill direction of the chute. A legal walk takes precedence so its preview shows the route the player will actually take. Otherwise the map can draw the public route through a temporary encounter seal. In developer reveal the search can also reach unvisited public rooms.

[Game input](../../../../src/core/Game.cpp) still computes a fresh travel route. Neither combat nor developer reveal authorizes travel to an uncleared room. Locked doors and hidden mine links are excluded. The revealing artifact still marks only the physical mine entrance. A hidden mine remains reachable on foot through its opened portal. The inspection state is temporary. There are no new settings or save fields.

## Evidence

On each desktop, all **476 projected points** matched the original browser search to within 0.000083 pixels on the 1586 × 992 survey. The four comparisons use seed 42, its real graph, controlled discovery and an identical terrain image within each pair. The browser independently projects the world geometry, selects the pin and computes the route. The [reference script](../../../../scripts/canyon-atlas-reference.mjs) supplies the public graph with the active combat seal removed for drawing only. The reference keeps its original task text and ride policy. Roughshod retains its place names, objectives, typography and locked travel policy.

| Preview | Points | Test |
| --- | ---: | --- |
| [West stair](compare.html#combat) | 102 | The route follows the stairs and low road during combat. Locking the stairs hides the route. |
| [East chute](compare.html#chute) | 43 | The direct downhill path reaches the entrance. |
| [Reverse trip](compare.html#descent) | 159 | The preview reaches the unvisited east mesa via the road, stairs and deck. |
| [Guardian](compare.html#boss) | 172 | The original neighbour order resolves two equal-length paths via room index 4. |

The [native checks](../../../../tests/canyon_atlas_checks.hpp) click the pins and disabled ride control, then test position, pending movement, discovery and the restored fog mask. The [mine check](../../../../tests/canyon_mine_checks.hpp) covers the artifact. A separate Linux run used the actual Outlaws save, Esc, M, the Treasure 8 pin and Enter. The 1440 × 900 screenshots before and after Enter had identical PNG bytes. SHA-256 was `063eaf35922f24324d0d58ac8d05f9f98d3dc0a143d153134408e579ddf45d57`.

The gallery preserves full RGB frames. Mean absolute RGB error in the four map fields was 0.526–0.739 levels out of 255. This excludes the top 25 rows, lower controls and task area using the [existing measurement](../../../../scripts/canyon-atlas-metrics.py). The shared survey isolates the overlay and does not measure underlying terrain parity. Stroke edges, fog and shadows still differ. The original source enables travel in developer reveal. Roughshod displays **Preview Only** for a visible but unvisited destination.

**Earlier failures.** The first check expected the other three-link route to the guardian. Running the original itinerary on the exported graph established the tie order. The first pointer event also arrived before the exhibition startup guard received a neutral frame. The test now waits for input readiness and checks selection, route and status separately. An initial live capture returned black frames during loading. The successful run waited for the scene to draw. The comparison viewer now handles changes of URL fragment without a page reload.

The unchanged control scenes also have direct checks against Cornice. On each desktop all twenty minimap images and five native fog masks matched byte for byte. Across the five existing atlas views all pixels matched outside the FPS readout and the location card. Each platform passed the 26 canyon suites, including 16 boundary and 20 interior river crossings, 14 lit and 14 spent fireplace approaches, and the original GDS visitor checks. Five campaigns per desktop covered 32 floors, 229 fights and 388 public room visits.

## Reproduce

Run the following on each platform from the project root using the corresponding native test executable. Substitute `win` for `linux` on Windows and use the desktop executable and its assets. Keep both output folders under the same evidence directory for the final command.

```sh
out=/path/to/evidence
build/deathward_gds_tests --canyon-atlas "$out/after-linux"
node scripts/canyon-atlas-reference.mjs "$out/after-linux" ../test-isaac
node scripts/canyon-atlas-reference.mjs "$out/after-linux" ../test-isaac --inspect
python3 scripts/canyon-atlas-metrics.py "$out/after-linux"
python3 docs/reports/dust-devils/parchment/check.py "$out" "$out/gallery"
```

[Linux results](linux.txt) · [Windows results](win.txt)
