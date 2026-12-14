# Ford · The river crossing

**Playable in the main canyon expedition on Linux and Windows.** For the newer build with a river switch, see [River controls](../river/README.md). The waterfall, banks and bridge use the Dust Devils landmark. Roughshod selects a suitable road in its own expedition graph. The original game always has a fixed pair of rooms at the river. Our procedural layouts can be dry. Visual review remains open.

[Compare five views](compare.html#deck) · [See the discovered return path](river-map.webp) · [Review all ten decisions](../review.html)

## Walk across

* On Windows, run `%LOCALAPPDATA%\Roughshod\canyon-transfer\ford\Play River.cmd`. The [launcher](../../../../scripts/play-canyon-ford.cmd) makes a private copy of the matching save.
* On Linux, run `python3 scripts/canyon-review.py --site ford` from the checkout. The command finds the matching game and save. To recreate the checkpoint, use the test command below with the matching build and its sites directory.
* Press **Esc**. Follow the tracks from clearing 5 to the treasure room, number 13. Look upstream toward the falls and walk along both edges of the bridge. Try leaving the deck sideways. Open **M** after crossing and select the return route. Water beside the planks should be visible through the discovered strip. Unexplored banks remain hidden.
* The checkpoint skips earlier fights. Invincibility is off. For a fresh run, use `python3 scripts/canyon-review.py --layout 42-14-110` or load [the exported experiment](42-14-110.json) with seed 42. Under **Game Tuning → Rooms → Size and routes**, change the size to 111%, apply and rebuild, and save a named experiment to repeat it. River placement follows the seed and layout. There is no new tuning field.

## How it fits the terrain

Dust Devils at `ffc1a9f` supplies the straight road between room indices 12 and 14 in `trail.js`, the channel cut and planting exclusion in `canyon.js`, and the waterfall and bridge in `main.js` under `landmark(12)`. The comparison scripts read that revision directly through Git.

* **Site.** [The planner](../../../../src/world/CanyonPlan.hpp) chooses an existing southbound dead end. It keeps the original facing-edge distances from the 26-unit source link as the room dimensions change. It reserves space for the banks, rocks, other rooms, raised crossing and stairs at the smallest size. It avoids the boss and start and consumes the original trail random draws. A hidden entrance cannot expose a river route. This ground bridge is separate from the [elevated crossing](../trestle/README.md).
* **Surface.** [The channel](../../../../src/world/CanyonFord.hpp) cuts the same continuous terrain as the rooms. The cut extends 15.4 units along the stream and 4.28 across on either side of centre. The visible sheet is 34 by 9.4. The source keeps plants out to 18 and 4.4. The initial placement test flagged 128 decoration anchors on the outer 0.30 of the sheet. The revised check allows that source shoreline strip only for dressing. Keys, breakables and gameplay props must stay out of blocked water.
* **Walking.** The surveyed path has a half-width of 2.08. The player and grounded pursuers share it. The [native water queries](../../../../src/world/CanyonRiver.cpp) report the sheet under the bridge for placement and check the survey along long movement segments. They preserve the original centre rule for body clearance. Clearing, payment, sealed passages, discovery and map travel continue to use the ordinary passage.
* **Appearance.** [The scene](../../../../src/render/CanyonFordMesh.hpp) uses existing bridge pieces, Synty rock geometry and lamp assets. The water, highlights and waterfall use the source shapes. The ground, tracks, actors and shadow buffer remain Roughshod's. The exact model silhouettes, overall lighting and characters in the three gameplay pairs differ.

## What was measured

| Check | Result |
| --- | --- |
| [Linux](linux-travel.txt) and [Windows](windows-travel.txt) layout selection | 400 qualifying links in 1,680 layouts per desktop. Seeds 1–240, 9–15 rooms, at 75%, 110%, 111% and 150%. The landing stayed on the same room through each resize. A separate [512-seed scan](wide-scan.txt) included those layouts and found 864 crossings in 3,584 layouts. |
| Movement and locks | Per desktop, 32 built arenas, 64 directed crossings and 64 closed routes. Player and larger ground body checks covered rail clearance, open water and long steps. On seed 42 the approach gap measured 6.68686 at all four sizes. Log indices start at zero. |
| [Linux](linux-sites.txt) and [Windows](windows-sites.txt) playable checkpoint | Real save, quit, reopen, walk in both directions. The destination was unavailable before discovery and the return route used the bridge. [Linux launches](launch.txt) also reached rendered frames through the site and layout shortcuts. |
| [Broader travel](walks.txt) | 32 Linux route runs, 196 floors, 2,380 room visits and 4,528 passage traversals. These runs skip combat. The [road comparison](roads.txt) includes 528 directed walks with maximum drift below 0.171. |
| [Landmark checks](scene-results.txt) | On both desktops all 605 pieces matched the source order, class and colour. Maximum local transform error below 0.00000048. The [source](ford-source.tsv) and [native](ford.tsv) rows contain class, packed colour, position XYZ, size XYZ, yaw and roll. The two native tables match after line ending conversion. |
| Game regressions | [Linux](linux-gds.txt) and [Windows](windows-gds.txt) visitor, controls and tuning checks passed. [Four focused tests](fire-tests.txt) passed, including live fireplace contact and monster fire reactions. The older boundary and interior generator keeps its own rules. Its [two previously failing road and river fixtures](../critters/baseline.txt) are separate from the survey bridge. |

The landmark comparison supplies the same seeded cosmetic stream to the source landmark and the native mesh. The 605 records comprise 343 water elements, 171 rocks, 21 planks, 42 fittings, ten posts, ten collars, four rails and four lamps. The [slider checks](browser.txt) cover 360 and 1,440 pixel windows.

### Cliff silhouette

The isolated comparison feeds the same room and path survey into the original cliff code. It hides dressing and uses two views per size. The threshold is 99.99% overlap, mean channel error at most 1 of 255, 99th percentile at most 8, and maximum nearest vertex distance in either direction of 0.00005. Vertex counts differ. The largest measured distance was 0.00003323.

* Chromium with SwiftShader exposed four subpixel bits. Five of eight masks passed per platform. The floor views at 110%, 111% and 150% missed the threshold. [Linux results](linux-swiftshader.txt) and [Windows results](windows-swiftshader.txt) retain the misses.
* Using the same native captures and Chromium with the Vulkan backend at eight subpixel bits, all eight comparisons passed on both desktops. Minimum overlap measured [99.998599% on Linux](linux-vulkan.txt) and [99.998949% on Windows](windows-vulkan.txt). Both runs used the same tolerances. The slider uses the latter backend for the isolated cliffs.

These checks measure the channel silhouette and the interior colour of the rock. They leave the full scene, shoreline fit, lamp brightness and water readability for visual review.

## Combat and recovery

The 17 [recordings and replays](replays.tsv) on each platform cover 103 floors and 740 fights with ordinary damage. The [verification script](../survey/verify.py) matched all floor results, 4,077 actor records, seven alternate inputs, preview events and restored states across platforms. The first Windows seed 42 log interleaved a diagnostic and a rejected input. A [repeat with separate output streams](seed42.txt) matched all 35 original save files byte for byte. It also checks the [saved encounters](restored.txt) against the original 292 unique keys. That list excludes the separate river checkpoint and stair landing.

Different approach lengths changed a few encounters' timing. The first run missed a split enemy, the buffalo then died before its old capture tick, and a wheel fight ended before the expected screenshot. [Earlier failures and final captured poses](preview-timing.txt) are retained. The test now follows a split pair from birth, requires both buffalo poses, finds an exposed shield at frame 22 and requires the wheel to be charging. Other preview times and IDs were updated for the recorded encounters. The combat simulation receives the same inputs during replay. No actor is placed or kept alive to create these poses.

The [separate legacy tests](legacy-tests.txt) still fail the seed 4 three-room road and seed 1 bank path. [Earlier runs](../critters/baseline.txt) show both failures before the transfer. The legacy mission river setting and the generated expedition crossing have different owners in this build. The expedition currently chooses by site eligibility alone.

## Reproduce the checks

Use a fresh output folder, a graphics display and the dependencies described in the [survey report](../survey/README.md). The reference scripts read the separate Dust Devils checkout. The default browser run retains the three misses above. Run the Vulkan comparison separately and keep the original logs.

```sh
ctest --test-dir build -R '^canyon_ford$' --output-on-failure
build/deathward_gds_tests --canyon-ford build/river-sites
node scripts/canyon-ford-reference.mjs build/river-sites ../test-isaac
build/deathward_gds_tests --cliff-ford-audit build/river-cliff
node scripts/canyon-cliff-reference.mjs build/river-cliff ../test-isaac
python3 scripts/canyon-cliff-metrics.py build/river-cliff
```

```sh
build/deathward_gds_tests --cliff-ford-audit build/river-cliff-vk
node scripts/canyon-cliff-reference.mjs build/river-cliff-vk ../test-isaac --vulkan
python3 scripts/canyon-cliff-metrics.py build/river-cliff-vk
```

The [renderer log](rasterizers.txt) records both precisions. The final water query revision produced identical camera manifests, masks and native geometry buffers to the prior pass. The final metrics use those same donor captures. Each of the five comparison pairs is stored as lossless WebP at 1280 × 800.
