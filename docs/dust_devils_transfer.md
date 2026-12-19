# Dust Devils → Roughshod decisions

**All ten design decisions are agreed.** This document records the intended result. All ten areas are playable in the main game. Visual approval and the remaining differences listed below are still open. Where an earlier recommendation in the [technical handoff](../../test-isaac/ROUGHSHOD-TRANSFER.md) at `694e14e` differs, follow the decisions here.

**Project-wide asset rule.** Use the existing Synty assets wherever possible throughout the transfer. Model choice and placement are separate decisions. For example, a Synty cactus can be placed using Dust Devils' spacing and grouping rules.

| Area | Decision |
| --- | --- |
| 1. Canyon terrain and cliff formations | **Dust Devils 1:1** for dry canyon and cliff formations, fitted to Roughshod's configurable room dimensions. Roughshod owns river generation, bed, both bank profiles and wading. |
| 2. Ground surface, vegetation and environmental details | Roughshod ground and tracks. Dust Devils vegetation density and placement, rock and debris placement, and prop scene composition using existing Synty assets wherever possible. |
| 3. Room shapes, layout and connections | Dust Devils outlines, branching, loops, winding paths, connection lengths and seamless traversal. Roughshod configurable room sizes and counts, combat lockdown, clearing and special rooms. |
| 4. Elevation, stairs and bridges | Dust Devils elevated rooms, plateaus, stairs, bridges, roads underneath and one-way descents. Synty models wherever possible. Roughshod combat and rewards. Fit the Dust Devils wooden footbridge, waterfall, water palette, glints, rocks and foam to both Roughshod river types. |
| 5. Camera, lighting and atmosphere | Dust Devils orthographic view, angle, follow, lighting, colour grading, haze, dust and foreground fading. Roughshod zoom and rotation controls, shadows and sandstorms. |
| 6. Character models and animations | Roughshod's Synty models, proportions and animations. Dust Devils' character scale relative to the scenery, visibility and contrast. |
| 7. Movement, shooting and combat | Roughshod controls, dodge, combat balance and bullet appearance. Dust Devils player firing sound, terrain traversal and obstacle sliding. Shots between elevations stay within the same active encounter (option C). |
| 8. Enemies and progression | Roughshod enemies, balance, economy, rewards and progression. Dust Devils placement on elevated terrain. Encounters stay separate. |
| 9. Map, exploration and navigation | Dust Devils quick minimap, full-screen terrain map, discovery, route selection and walking. Roughshod combat restrictions, locks and secret rooms. |
| 10. HUD and interface | Dust Devils layout, minimap, dodge meter and boss bar. Roughshod hearts, inventory, item charge, typography and developer tools. Hide enemy names and default visual helpers to off. |

## Current playable review

**Test the ten decisions in one build.** Open `E:\Roughshod\canyon-transfer\waypoint\Play Review.cmd` and choose **1–9** or **0** for decision 10. **L** opens the later floors. On Linux run `python3 scripts/canyon-review.py --step 1` through `--step 10`. Resume with Esc. Each launch makes a private copy. Open **Review.html** in the Waypoint folder for the matching screenshots and optional notes export. See [checkpoints and replay evidence](reports/dust-devils/waypoint/review.md).

**16 December · [Waypoint](reports/dust-devils/waypoint/README.md)** is the latest combined build. Start with `E:\Roughshod\canyon-transfer\waypoint\Play Canyon.cmd` or `build/waypoint/deathward --canyon-expedition --seed 42 --short-dev`. For the map use **Play Northwest.cmd**, Esc, M, Clearing 6 and Enter. [Compare the markers](reports/dust-devils/waypoint/compare.html) or open **Compare Maps.html** in the build folder. Each build has its own save files.

**16 December · [Duster](reports/dust-devils/duster/README.md)** keeps the Projection terrain and maps and adjusts only the two regular Western pursuers in canyon mode. Open `E:\Roughshod\canyon-transfer\duster\Play Pursuit.cmd` and resume with Esc. Try **Play Span.cmd** and **Play Chute.cmd** or open **Compare Characters.html** for nine side-by-side views. On Linux run `python3 scripts/canyon-review.py --root build/duster --site pursuit`. [Twelve focused tests](reports/dust-devils/duster/suite.tsv) passed per platform. Projection remains available with its own saves.

**16 December · [Projection](reports/dust-devils/projection/README.md)** has the corrected dry cliff contact and the Glass maps in one main-game build. Launch `E:\Roughshod\canyon-transfer\projection\Play Canyon.cmd` or `build/projection/deathward --canyon-expedition --seed 42 --short-dev`. The Windows folder also offers **Play Boundary.cmd**, **Play River.cmd**, **Play Camp.cmd**, **Play Fireplaces.cmd**, **Compare Cliffs.html** and **Compare Characters.html**. Use this build's own saves. Both platforms passed [all 40 canyon tests](reports/dust-devils/projection/README.md#game-checks) and five campaign replays. Rimrock remains available with the older ground, more late-floor shortcuts and the ten-question review.

**16 December · All ten areas are playable in [Rimrock](reports/dust-devils/rimrock/README.md).** Open `E:\Roughshod\canyon-transfer\rimrock\Play Canyon.cmd` for the integrated expedition. On Linux use `build/rimrock/deathward --canyon-expedition --seed 42 --short-dev`. Use the saves supplied with this build. **Review.html** in the Windows folder opens ten checks and exports notes. [Implementation and evidence by decision](#implementation-status).

**16 December · [Glass map review](reports/dust-devils/glass/README.md).** Open `E:\Roughshod\canyon-transfer\glass\Play Northwest.cmd`, press Esc and M, select Clearing 6 and press Enter. **Compare Maps.html** in the same folder switches between Chrome, Rimrock and Glass. On Linux run `python3 scripts/canyon-review.py --root build/glass --site northwest`. Glass is a separate build of the main game with its own saves. Seven focused tests and the round trip passed on both platforms.

**Rimrock verification on Windows and Linux.** Each passed [all 40 canyon tests](reports/dust-devils/rimrock/acceptance.md#test-results) (two Windows timeouts passed on retry) and five campaign replays covering 32 floors, 229 fights and 388 room visits. The [Linux](reports/dust-devils/rimrock/linux.txt) and [Windows](reports/dust-devils/rimrock/win.txt) logs include crossings, navigation, HUD and fire damage. On each desktop three hits extinguished the entrance fire. All 14 other tested fires went out as well. Use **Play Camp.cmd** or **Play Fireplaces.cmd** to try it. Visual approval remains open.

### What remains

- **Cliffs.** The [source ground comparison](reports/dust-devils/projection/README.md) now measures 97 pixels of unequal rock coverage on Windows and 98 on Linux in 43,008,000 pixels across 42 views, down from 109,644. Each differs by one of the two samples. Exact shading and silhouettes remain open. The extra faces that seal the rim stay in place. SwiftShader gives one complete rock-to-sand change where desktop Chrome and both native builds agree. Check the rock edge, boots and props at play speed.
- **Character visibility.** [Duster](reports/dust-devils/duster/README.md) matches which is brighter, the actor or its surroundings, for 42/42 fitted views on both desktops. Three were previously reversed. The lantern and deck are near ties. Four differences persist against the original room layout. The clothing is closer in whole-body brightness, but its outline has stronger contrast than the reference and the middle of the body is darker. Check [these scenes](reports/dust-devils/duster/people-review.png) in motion.
- **Maps.** [Waypoint](reports/dust-devils/waypoint/README.md#measurements) passes all 384 minimap comparisons per platform against desktop Chrome. The minimum overlap is 96.24%. Full-map marker error improved in 84 small and medium views and increased slightly in 36 views at 1920 pixels and wider. Excluding both selection rings, the weakest 640 × 480 route overlaps by 83.15% including shadow and 93.98% for the bright line alone. [Glass](reports/dust-devils/glass/README.md) recorded 164 failed minimap samples against the software browser. Review the markers, shadows and fog in play.
- **Play review.** The ten [checks by decision](reports/dust-devils/review.html) cover scenery, both Roughshod river types with bridges and waterfalls, stairs, movement, firing sound, HUD cues, map navigation and later fights. The automated replays cannot decide whether these look, sound or feel right. Use the Waypoint copy of **Review.html** for frames captured in the current game. The repository page also links to older comparisons.

### What to check in one playthrough

Start with **Play Canyon.cmd**. This starts the main executable in canyon expedition mode with a dedicated save. The regular hub and the GDS booth route still use their original layouts. The optional launchers below open specific situations without advancing that save. See the [checks by decision](reports/dust-devils/rimrock/acceptance.md) for what the tests already cover.

1. Shoot the campfire and walk through its spent ring. Leave camp for the first fight. Check the firing sound, character visibility, controls and HUD while dodging.
2. Follow the tracks through a passage and onto the stairs. Watch where the cliff meets the upper floor and how the character reads under the bridge. Check the waterfall and the approaches to the footbridge.
3. After clearing a second room, press **M** and travel back. Look for an unreadable marker or path. Return to the cleared room and continue toward the boss.
4. Collect the boss reward and descend. Check the pacing of the next fight and whether health, items and money carry over.

<details>
<summary>Optional focused checks and comparison images</summary>

**Outlaws on the west stair.** Open **Play Pursuit.cmd**, press **Esc** and follow the red jacket from the rock to the boards. **Play Outlaws.cmd** opens the live encounter. [Compare the first and second outfits](reports/dust-devils/spurs/compare.html#stride). The two upper views show how the road behind the stairs changes when Dust Devils generates the cliffs using Roughshod’s room sizes. The lower views show Quill and Spurs in the same actual expedition.

**Map lettering and travel.** Open **Play Northwest.cmd**, press **Esc**, then **M**. Select **Clearing 6** below the gold boss marker and press **Enter**. Try the return trip. [Compare the dashed trail at the bend](reports/dust-devils/sepia/compare.html#win-outbound-640x480). [Switch between Dust Devils, Felt and Quill](reports/dust-devils/quill/compare.html). The same six preview routes now have automated checks for the order of every room entered on foot.

**Shoot the campfire.** Open **Play Camp.cmd**, press **Esc** and hold the right mouse button while aiming at the flames. In this save three hits put out the fire. Walk through the stones, leave the room and come back. The ring should remain safe. [See the Windows frames](reports/dust-devils/felt/win-camp.webp) or [the Linux frames](reports/dust-devils/felt/linux-camp.webp). **Play Fireplaces.cmd** opens seven ordinary fires. Earlier builds such as [Prism](reports/dust-devils/prism/README.md) left the entrance burning indefinitely.

**Cliff lighting.** In **Play Junction.cmd** follow the bend, then inspect the stair lip in **Play Perch.cmd**. [Compare the screenshots](reports/dust-devils/rimrock/compare.html#mouth-110). The reference browser allocates four samples per pixel when Dust Devils requests two. The Original canyon view now uses that measured coverage where supported. The [sand boundary at the shelves](reports/dust-devils/relief/compare.html#shelves-110-outline) includes Roughshod’s textured ground. [Prism](reports/dust-devils/prism/compare.html) shows the earlier change to averaging light before lens filtering.

**Light at the trestle.** Open **Play Crossing.cmd** and walk underneath, then up the stairs. [Compare the four lanterns](reports/dust-devils/wick/compare.html). The housing and glass now fade with the deck, while their glow stays visible. The measured colour difference at the fixtures fell in all 21 matched views on each platform.

**Combat previews.** Open **Play Outlaws.cmd**, press **Esc**, then **M** and select the rightmost checkmark. [Treasure 8](reports/dust-devils/parchment/outlaws.png) shows the route through the entrance. Pressing Enter keeps the map open. [Compare four routes with Dust Devils](reports/dust-devils/parchment/compare.html). All 476 projected points on each desktop matched within 0.000083 survey pixels. The artwork still differs at stroke and shadow edges.

**Plateau mesh.** [Switch between Dust Devils, Pocket and Cornice](reports/dust-devils/cornice/compare.html). Turn on **Mesh** to inspect the top faces and **Wall columns** to see where their edges meet the cliff. [All 840 source triangles](reports/dust-devils/cornice/caps.tsv) match in order on the 56 sampled plateaus. Cornice adds 1,685 narrow triangles along the outer edges to keep all 2,637 wall joins closed. The separate collision mesh retains the earlier subdivision.

[Cliff rendering](reports/dust-devils/rimrock/README.md) · [Character contrast](reports/dust-devils/spurs/compare.html#stride) · [Map shadows](reports/dust-devils/sepia/compare.html) · [Quick map](reports/dust-devils/tracer/compare.html) · [Compact HUD](reports/dust-devils/pocket/compare.html)

| What still needs a decision in play | Start here |
| --- | --- |
| River joins, cliff edges and bridge visibility while moving | **Play Perch.cmd**, **Play Boundary.cmd**, **Play River.cmd**, **Play Span.cmd** |
| Character contrast at the lantern, wagon and stair | **Play Crossing.cmd**, **Play Camp.cmd**, **Play Pursuit.cmd** |
| Route readability and map shadows | **Play Outlaws.cmd**, **Play Northwest.cmd** and [the route comparison](reports/dust-devils/sepia/compare.html) |
| Compact HUD, attack cues and late combat | **Play Guardian.cmd**, **Play Ambush.cmd**, **Play Late Floors.cmd** |

</details>

<details>
<summary>Previous playable builds and evidence, through Pocket</summary>

**16 December · Pocket.** [Hearts and supplies](reports/dust-devils/pocket/README.md) keeps the counters and flask readable at small sizes. In the 640 × 480 stress test a full flask previously showed three visible segments. Both desktops now show four. Both passed the 1024 × 640 minimum window check. The earlier Windows build remains at `E:\Roughshod\canyon-transfer\pocket\Play Canyon.cmd`.

**16 December · Kindling.** All ten areas are playable together in [Kindling](reports/dust-devils/kindling/README.md). Open `E:\Roughshod\canyon-transfer\kindling\Play Canyon.cmd` to play. Open **Review.html** in the same folder for ten checks and notes. Keep previous saves with their own build. Windows and Linux each passed 28 selected canyon tests, 24 launch checks and five campaign replays covering 32 floors and 229 fights. Exact visual parity and human approval remain open.

**Light under the bridge.** Open **Play Crossing.cmd** and walk the low road beneath the wooden span. [Compare the player](reports/dust-devils/kindling/compare.html) and [step past the lantern](reports/dust-devils/kindling/compare.html#pass-3). The renderer now blends the planks in linear light over the contact shadows, before the lantern glow. Mean colour error on the five source bridge masks fell by 11% on both platforms. The stationary outlaw at the lantern, one of ten walking poses and the bee still need visual review.

**Boundary river correction in Eddy.** [Slide between the matched renders](reports/dust-devils/eddy/compare.html). The bridge axis previously cut through the winding cliff and painted sand triangles on the rock. The renderer now uses the bank that shaped each vertex. The sampled material errors fell from 73,253 to zero on 16 boundary layouts. All 36 [terrain fingerprints](reports/dust-devils/eddy/surveys.tsv) match Umber. On Windows, **Review\water\compare.html** compares the current spillways with Dust Devils and replays both bridge walks at gameplay speed.

**Umber** changes the round ends and edges of full-map dashes. Across 120 matched views, mean RGB error fell from 0.981 to 0.834 out of 255. Six views had higher error. Combined overlap improved in 110 views and fell in ten. [Results and exceptions](reports/dust-devils/umber/README.md). The [Mesquite](reports/dust-devils/mesquite/README.md) ground, scenery and shadows remain in use.

**Play Camp.cmd** starts beside the wagon and fire. [Compare the fitted ground and shadows](reports/dust-devils/mesquite/compare.html). The source shadow contribution is closer in all 22 views on both platforms. The final brightness error on affected pixels increased by about 1.5 levels. The original ground, wheel tracks and models remain selected.

**Play Pursuit.cmd** and **Play Span.cmd** open the stair and bridge checks. [Calico](reports/dust-devils/calico/compare.html) added contact shadows under characters. [Removing one shrub in Dust Devils](reports/dust-devils/mesquite/compare.html#coat-lamp) did not explain the reversed contrast at the lantern. Mesquite preserves the earlier character colours and scale.

**[Switchyard](reports/dust-devils/switchyard/README.md) travel check.** **Play Descent.cmd** opens a test save on the east plateau with both fights skipped. Press Esc, then M. Select [Clearing 5](reports/dust-devils/switchyard/descent-map.png) below the gold marker and press Enter once. The player should walk past the landing to the gap in the rocks. On Linux run `python3 scripts/canyon-review.py --site descent --short-dev`. Keep earlier saves with their own builds.

[Compare character visibility](reports/dust-devils/lanternlight/compare.html) or open `E:\Roughshod\canyon-transfer\lanternlight\compare.html`. Two shrubs explain 55–56% of the difference in background brightness beside the outlaw at camp. The earlier [44 matched views per desktop](reports/dust-devils/lanternlight/README.md) used the Inkwell build. Calico corrected the contrast direction on the deck. At the lantern the outlaw now appears lighter than the background, while the Dust Devils character appears darker.

**16 December · [Inkwell](reports/dust-devils/inkwell/README.md)** adds the [northwest route comparison](reports/dust-devils/inkwell/compare.html). For the post-boss checkpoint, open **Play Northwest.cmd** and press Esc, then M. Select Clearing 6 directly below the boss marker, press Enter, then take the road back to the boss room. All nine rooms are cleared and the boss reward is collected. The offline **Review.html** offers all ten checks and exports notes. Keep earlier saves with their own builds.

The full-map edge gradient now shades the preview and its shadow as well as the terrain. Colour error fell in all 60 matched northwest views. On the shaded portion the mean fell from 2.634 to 1.162 out of 255. The overlap of the route and shadow improved in 34 full views, stayed level in eight and fell in 18. The 60 center previews and all 120 unselected views matched Shale outside the live frame counter. Shadow edges and visual approval remain open.

**16 December · [Shale](reports/dust-devils/shale/README.md) runs all ten areas together.** Open `E:\Roughshod\canyon-transfer\shale\Play Canyon.cmd` for the campaign. **Play Junction.cmd** opens the [seed 42 comparison](reports/dust-devils/shale/compare.html) at 110% and **Play Cutbank.cmd** opens seed 879 at 150%. These two launches turn off the river for that session. **Play Perch.cmd** opens the cleared seed 424 plateau. Press Esc to resume. **Review.html** in the same folder includes the comparisons and a place to record feedback on each decision.

**All 23 dry layouts now match the source vertex positions exactly on both platforms.** The [previous 11 differences](reports/dust-devils/shale/change.tsv) came from rounding the road samples at the stairs and chute. All 94,932 wall entries match in order. Across 56 plateaus the [cap check](reports/dust-devils/shale/caps.tsv) confirmed all 840 source facets retain their diagonals. Roughshod splits the perimeter at every wall join. That changes triangle counts and shifts some edges by up to 0.00000907 world units. The lowest silhouette overlap in the 42 views was 99.9913%. [Visual differences and outstanding checks](reports/dust-devils/shale/README.md#what-remains) remain open.

**15 December · All ten areas run together in [Gauntlet](reports/dust-devils/gauntlet/README.md).** Start with `E:\Roughshod\canyon-transfer\gauntlet\Play Canyon.cmd`. The [Windows](reports/dust-devils/gauntlet/win.txt) and [Linux](reports/dust-devils/gauntlet/linux.txt) results each cover 22 selected suites and five campaigns spanning 32 floors, 229 fights and 388 public room visits. Both Roughshod river types are playable. Walking into a lit fire cost the player half a heart and a spider 10 HP. Spent fires did neither.

[Compare the late fights](reports/dust-devils/gauntlet/compare.html). **Play Ambush.cmd** opens the fastest attack observed across 150 entries. Press Esc to resume. Standing still costs the last half heart after 0.53 seconds. **Play Late Floors.cmd** offers ten starts. Choose **7** for the fight that previously changed after loading or **0** for floor eight. Restoring inherited enemy movement fixed the divergence. Eight fights now match all the way to the clear on both systems. Balance is unchanged. **Keep older saves with their original builds.** [Stencil](reports/dust-devils/stencil/README.md) remains available.

[Compare the full-map routes](reports/dust-devils/stencil/compare.html). Open `Play Route.cmd`, press Esc and M, then select Bandit Bluff. Look at the pale dashes on the stairs and trestle. Colour error fell in all 30 standard views. Three views on each platform lost a little line and shadow overlap. The [measurements](reports/dust-devils/stencil/README.md#standard-views) identify each one.

[Watch both crossings and compare the waterfalls](reports/dust-devils/current/compare.html). The transferred river now uses Dust Devils’ constant turquoise surface with individual reflections. The [frozen views](reports/dust-devils/current/checks.txt) show no changes above one channel level on either platform. Both bridge round trips passed. The interior falls meet the back wall. On the boundary river, the channel stays open past a separate rock outcrop. Check how that outcrop reads from the side. The [crossing checks](reports/dust-devils/current/README.md) cover 16 boundary and 20 interior examples per platform.

[Compare the jacket in 21 views](reports/dust-devils/denim/compare.html). The same Synty player now wears the original Dust Devils teal on the coat and sleeves. The average difference in brightness between player and surroundings is closer on the fitted west stair. The coloured edges are stronger than the reference. Review that tradeoff in motion.

| Priority | What remains | Quick check in the same folder |
| --- | --- | --- |
| 1 | Character visibility against the west cliff, on the deck and beside firelight | Open `Play Pursuit.cmd`, press Esc and turn as the outlaw approaches. Compare with `Play Camp.cmd`. |
| 2 | Visual approval of river joins, waterfalls, bridges and movement at gameplay speed | Walk both bridges in `Play River.cmd` and `Play Shore.cmd`. Check the outlets in `Play Falls.cmd` and `Play Boundary.cmd`. |
| 3 | Map strokes and shadows, HUD legibility and difficulty in the last three floors | Open `Play Route.cmd` and press M. Try `Play Guardian.cmd`, `Play Ambush.cmd` and keys 7–0 in `Play Late Floors.cmd`. |

Use `Review.html` beside the launchers to record feedback on all ten decisions. [The detailed list](#implementation-status) includes the remaining visual comparisons. The [four fitted cliff comparisons](reports/dust-devils/brim/geometry.md) measured at least 99.9957% overlap. That metric only covers the rock silhouette in those views. The [dust recheck](reports/dust-devils/brim/dust.md) found identical lit locations on the primary renderer, with five of 9,891 brightness values differing by more than one level. The alternate browser renderer still fails all eight comparisons. Exact visual parity and human approval remain open.

**15 December · [Brim player visibility](reports/dust-devils/brim/README.md)**

Open `E:\Roughshod\canyon-transfer\brim\Play Canyon.cmd` for seed 42. **Play Stair.cmd** starts at the lower landing. **Play Pursuit.cmd** opens a fight on the west stair. Press **Esc**, climb halfway and turn. On Linux run `python3 scripts/canyon-review.py --root build/brim --short-dev --landing` or replace `--landing` with `--site pursuit`. Open **Review.html** beside the Windows launchers for all ten areas. Decision 6 includes [the 17-view comparison](reports/dust-devils/brim/compare.html).

The [survey control](reports/dust-devils/brim/compare.html#fit) puts the original Dust Devils character against the cliff generated from Roughshod’s room dimensions. At the same west stair position the signed brightness gap changes from +24.50 to −1.10 in Dust Devils. Brim measures +6.62 on Linux and +6.87 on Windows. The new Synty hat uses the original felt, edge and hatband colours. The average across eight camera positions is closer. This straight-on angle still loses the edge of the hat against the cliff. Character visibility, the two river approaches, map lines, dust edges, balance and human approval remain open. See the [status table](#implementation-status).

The [Linux](reports/dust-devils/brim/linux.txt) and [Windows](reports/dust-devils/brim/win.txt) builds each passed 22 selected suites and four campaign replays over 24 floors and 171 fights. The interrupted Linux batch needed a separate rerun for the actor test. The [comparison and playtest pages](reports/dust-devils/brim/review.txt) passed offline checks. The [dust masks](reports/dust-devils/brim/dust.md) still differ by 1.59–1.77% against the original Chromium renderer.

**15 December · [Footwork bridge and chute](reports/dust-devils/footwork/README.md)**

Open `E:\Roughshod\canyon-transfer\footwork\Play Canyon.cmd` for the expedition or `Review.html` beside it for all ten areas. **Play Span.cmd** starts on the raised bridge. **Play Chute.cmd** starts just above the first gold arrow. Press **Esc**. On Linux use `python3 scripts/canyon-review.py --root build/footwork --site span` or change the final word to `chute`. [Compare the two builds and Dust Devils](reports/dust-devils/footwork/compare.html).

Each platform passed 19 selected suites including a corrected camera check. The [Linux](reports/dust-devils/footwork/linux.txt) and [Windows](reports/dust-devils/footwork/win.txt) results include 24 floors and 171 fights each. A Windows launch stalled writing a display log message. [All 22 launch checks and six stress repeats](reports/dust-devils/footwork/startup.txt) passed with independent log files. The [status table](#implementation-status) tracks remaining review. The largest measured player visibility shortfall in this camera set is on the west stair. Contrast near the lamp and campfire, dust edges, map lines, visual approval and difficulty review are still open.

**15 December · [Footholds stair pursuit](reports/dust-devils/footholds/README.md)**

All ten areas run together in Footholds. On Windows open `E:\Roughshod\canyon-transfer\footholds\Play Canyon.cmd` for the expedition or `Play Pursuit.cmd` for a live stair fight. On Linux use `python3 scripts/canyon-review.py --root build/footholds --site pursuit`. Press **Esc**. Look at the outlaw walking down the steps. [Compare eight positions](reports/dust-devils/footholds/compare.html) or open `Review.html` beside the Windows launchers for all ten areas.

The [Windows](reports/dust-devils/footholds/win.txt) and [Linux](reports/dust-devils/footholds/linux.txt) results each include 19 passing suites, four replays over 24 floors and 171 fights, and fire damage checks for the player and enemies. The remaining measured differences include foot contact on the curved bridge and downhill slide, [character contrast](reports/dust-devils/lamplight/compare.html), dust edges and map strokes. The river joins, traversal, combat difficulty and interface still need visual or play review. See the [status table](#implementation-status).

**Windows reliability remains open.** The 15-room layout at 150% size hung once during the launch checks. Two isolated retries passed. An interrupted seed 42 recording also passed on retry. See [verification and limitations](reports/dust-devils/footholds/README.md#verification-and-limitations).

**15 December · [Watershed waterfall joins](reports/dust-devils/watershed/README.md)**

Start `E:\Roughshod\canyon-transfer\watershed\Play Canyon.cmd` for the expedition or open `Review.html` in that folder for the ten decisions. **Play Falls.cmd** opens the interior waterfall and **Play Boundary.cmd** opens the outer bank. On Linux run `python3 scripts/canyon-review.py --root build/watershed --site falls` or substitute `inlet`. Resume with **Esc**. Look behind the waterfall as you rotate. The [four-angle comparison](reports/dust-devils/watershed/compare.html) includes both rivers, the previous build and the Dust Devils reference.

The rounded end of the interior river used to show through behind the waterfall. An overhang made of the original cliff faces now hides that stretch where it ends outside the playable space. All 17 selected suites passed on both platforms. Visual approval is pending. See the [status table](#implementation-status) for outstanding differences.

**15 December · [Packing live population rebuild](reports/dust-devils/packing/README.md)**

All ten areas are playable together. Start `E:\Roughshod\canyon-transfer\packing\Play Canyon.cmd` for the expedition or open `E:\Roughshod\canyon-transfer\packing\Review.html` for the ten scenes and notes export. The [status table](#implementation-status) tracks open checks including riverbanks, stair contact, character contrast at the deck and campfire, dust edges and route drawing. Visual approval is pending.

**Play Crowd.cmd** skips earlier encounters and opens a cleared plateau. On Linux use `python3 scripts/canyon-review.py --root build/packing --site crowd`. In **Game Tuning → Rooms → Size and routes**, change **Enemy population** to **4** and choose **Apply & rebuild floor**. Press **Esc**. The [matched frames](reports/dust-devils/packing/compare.html) show why the cowboy used to lose half a heart immediately. He now starts 2.69 units from the nearest enemy in this case.

**15 December · [Sole stair contact](reports/dust-devils/sole/README.md)**

All ten areas can be played together. Start with `E:\Roughshod\canyon-transfer\sole\Play Canyon.cmd` for a fresh run or open `E:\Roughshod\canyon-transfer\sole\Review.html` to jump to a specific decision and export notes. The [status table](#implementation-status) separates measured results from open checks. Visual approval is still pending. Known differences include the contrast around the deck and campfire, edges of dust and lines on both maps.

For the latest change, use **Play Stair.cmd** or `python3 scripts/canyon-review.py --root build/sole --short-dev --landing`. Resume with **Esc**. Move toward the flag, dodge diagonally beside each rail and turn the camera on the way down. The [comparison](reports/dust-devils/sole/compare.html) covers the previous build, the two desktop builds and the Dust Devils reference. Of 4,500 player poses above the boards, 3,183 used to intersect a step by over 0.001 units. Both desktops now measured zero over that threshold. Watch for a visible hitch or raised boot on the last step. Enemy feet, the chute and the bridge deck still have separate contact tolerances.

**15 December · [Thread full-map routes](reports/dust-devils/thread/README.md)**

On Windows open `E:\Roughshod\canyon-transfer\thread\Review.html` for all ten scenes, or start **Play Canyon.cmd** for a fresh run. Use **Play Route.cmd** for the map. On Linux run `python3 scripts/canyon-review.py --root build/thread --short-dev --site route`. Resume with **Esc**, press **M** and select **Bandit Bluff**. Check the dashes at the stair fork and on the upper bridge. Press **Enter** to travel. Try the return trip from **Outlaw Heights**.

The [comparison](reports/dust-devils/thread/compare.html) covers three routes at five sizes on both platforms. Average overlap including shadows reached 96.82% on Linux and 96.86% on Windows. The 640-pixel light stroke on the return trip and the 1920-pixel descent remain weaker in some measurements. The [status table](#implementation-status) tracks all ten areas.

**15 December · [Boardwalk stair visibility](reports/dust-devils/boardwalk/README.md)**

On Windows open `E:\Roughshod\canyon-transfer\boardwalk\Review.html` for the ten-area review. For a fresh run use **Play Canyon.cmd**. For the stairs use **Play Stair.cmd**, or on Linux run `python3 scripts/canyon-review.py --root build/boardwalk --short-dev --landing`. Resume with **Esc**. Dodge beside the near railing. Turn the camera and watch the treads. Check the bridge from above and the road below in **Play Crossing.cmd**.

The [matched viewer](reports/dust-devils/boardwalk/compare.html) opens at the moment the whole stair used to fade. The reference camera now keeps the stairs solid. Camera rotation can fade a single obstructing handrail. All 900 visibility samples on each desktop kept the boards opaque, and 12 camera and zoom combinations passed on the deck and road. The [status table](#implementation-status) tracks remaining differences and visual review.

**15 December · [Switchback diagonal stair slides](reports/dust-devils/switchback/README.md)**

Open `E:\Roughshod\canyon-transfer\switchback\Review.html` for all ten areas. **Play Canyon.cmd** starts a fresh expedition. **Play Stair.cmd** opens the landing. On Linux run `python3 scripts/canyon-review.py --root build/switchback-stairs --short-dev --landing`. Resume with **Esc**. Approach each rail at an angle and dodge. Try coming down diagonally and sliding past the bottom on the sand.

The [diagonal viewer](reports/dust-devils/switchback/compare.html) opens at the troublesome last board. Across 32 diagonal paths the number of poses with a sampled vertex inside a rail or post fell from 112 to zero. The deepest board overlap fell from 0.262 to 0.125 world units. That residual contact and whether the sideways pose adjustment reads naturally are open for review. See the [status table](#implementation-status) for all ten decisions.

**15 December · [Foothold stair landings](reports/dust-devils/foothold/README.md)**

Open `E:\Roughshod\canyon-transfer\foothold\Review.html` for all ten scenes. Use **Play Stair.cmd** or `python3 scripts/canyon-review.py --root build/foothold --short-dev --landing` for the landing. Press **Esc**, move toward the flag and dodge onto the steps. Check the return and both rails.

The largest change in vertical correction dropped from 0.398 to 0.272 world units per tick across 40 paths. Both desktop builds retained the same positions and timing at 2,900 samples. [Diagonal approaches](reports/dust-devils/foothold/README.md#diagonal-approaches) exposed boot and rail overlap. The two experimental corrections are outside this playable build. The [review table](#implementation-status) tracks the other open checks.

**15 December · [Tracer quick map and ten-step review](reports/dust-devils/tracer/README.md)**

Open `E:\Roughshod\canyon-transfer\tracer\Review.html` to see the ten current Windows scenes and export notes. Start **Play Canyon.cmd** in the same folder for a fresh expedition. To see the minimap on the cleared crossing use **Play Route.cmd** or `python3 scripts/canyon-review.py --root build/tracer --short-dev --site route` on Linux. Press **Esc**, then **M**, choose **Bandit Bluff** and press **Enter**.

Both desktops passed 13 selected tests and 13 launcher checks each. Four replays per desktop covered 24 floors and 171 fights. The [implementation table](#implementation-status) lists the remaining visual differences and play checks. All ten areas are playable. Visual approval is still open.

**15 December · [Spur travel across elevations](reports/dust-devils/spur/README.md)**

On Windows open `E:\Roughshod\canyon-transfer\spur\Play Canyon.cmd`. For the cleared bridge trip open **Play Route.cmd**. On Linux run `python3 scripts/canyon-review.py --root build/spur --short-dev --site route`. Resume with **Esc**, press **M**, select **Bandit Bluff** and press **Enter**. Try the return to **Entrance**. Check responsiveness at the stair foot and after the crossing. The [ten-area review](reports/dust-devils/review.html) now uses the same build name in the commands and exported notes.

On seed 15 at 150% size, the longest measured floor-eight planning update fell from 93.8 to 9.9 ms. Two earlier floors still had updates above 16.7 ms. The [Linux movement traces](reports/dust-devils/spur/traces.tsv) matched Homing across 2,268 trips on 186 cleared floors. The [visual checks](#implementation-status) remain open.

**15 December · [Homing map travel](reports/dust-devils/homing/README.md)**

On Windows open `E:\Roughshod\canyon-transfer\homing\Play Route.cmd`. On Linux run `python3 scripts/canyon-review.py --root build/homing --short-dev --site route`. Resume with **Esc**, press **M**, select **Bandit Bluff** and press **Enter**. Walk a few steps across the top. Press **M** and click **Travel Here** without changing the selection. Check the return to the centre, then select **Entrance** for the descent.

The [Linux game survey](reports/dust-devils/homing/arrivals.tsv) reached 2,268 destinations on 186 cleared floors. All 1,733 clear centres were reached. The other 535 had an obstruction at the centre. This is a navigation check with combat skipped. [All ten areas](reports/dust-devils/review.html) remain available for visual review. Use the matching older build for an existing save.

**15 December · [Relay travel across cleared rooms](reports/dust-devils/relay/README.md)**

On Windows open `E:\Roughshod\canyon-transfer\relay\Play Route.cmd`. On Linux run `python3 scripts/canyon-review.py --root build/relay --short-dev --site route`. Resume with Esc, press M and select Bandit Bluff. Return to Entrance by the chute. Use the original build for any earlier live saves.

Automatic travel now recovers when a room centre is blocked or the staircase is too far from the player for a direct approach. The movement controller finishes a tight turn when turning early would catch a solid obstacle. The [Linux survey](reports/dust-devils/relay/routes.tsv) found four stops on 186 floors before the fixes and reached 2,268 of 2,268 destinations afterward. Combat was skipped in this survey. Visual approval of the [ten playable areas](reports/dust-devils/review.html) remains open.

**15 December · [Glint player and wildlife visibility](reports/dust-devils/glint/README.md)**

On Windows open `E:\Roughshod\canyon-transfer\glint\Play Outlaws.cmd` or `Compare Characters.html` beside it. On Linux run `python3 scripts/canyon-review.py --root build/glint --short-dev --site outlaw`. The [four river and fire launchers](reports/dust-devils/glint/four.txt) use this build. The [earlier dark sand](reports/dust-devils/sunrise/DARK_GROUND.md) remains available.

[Compare ten views](reports/dust-devils/glint/compare.html). The player's average brightness difference from Dust Devils fell from 10.16 to 3.11 levels on Linux and measured 3.14 on Windows. The buffalo, honeybee and bumblebee use their own material response. [Forty animal comparisons](reports/dust-devils/glint/characters.txt) include the unchanged boar and queen. The [Linux](reports/dust-devils/glint/linux.txt) and [Windows](reports/dust-devils/glint/win.txt) checks cover 24 selected tests and three campaign replays. Review the [cliff behind the stairs](reports/dust-devils/glint/README.md#west-stair-background), [shadow below the bridge](reports/dust-devils/glint/compare.html#road), camp and deck. Visual parity remains open.

**15 December · [Ochre ground colour and character visibility](reports/dust-devils/ochre/README.md)**

On Windows open `E:\Roughshod\canyon-transfer\ochre\Play Outlaws.cmd`. On Linux run `python3 scripts/canyon-review.py --root build/ochre --short-dev --site outlaw`. Follow the two pursuers along the wheel tracks, then check the player under the bridge. [Play Boundary, River, Camp and Fireplaces](reports/dust-devils/ochre/four.txt) use the same Windows executable. The [ten-decision playtest](reports/dust-devils/review.html) now uses Ochre.

[Compare seventeen scenes](reports/dust-devils/ochre/compare.html). The ground retains Roughshod’s daylight colour and takes the active Dust Devils light, shadows and fog. Across 186 enemy views, the average contrast error fell from 21.59 on the previous Linux build to 2.60 on Linux and 3.09 on Windows. The [remaining differences](reports/dust-devils/ochre/summary.txt) include the bee by the fire, buffalo, honeybee, player below the bridge and deck. [Linux](reports/dust-devils/ochre/linux.txt) and [Windows](reports/dust-devils/ochre/win.txt) each passed 24 selected tests, 30 fire contact checks, and campaign replays over 18 floors and 128 fights. All ten areas are playable. [Visual acceptance](#implementation-status) is open.

**15 December · [Sunrise ground and prop lighting](reports/dust-devils/sunrise/README.md)**

On Windows open `E:\Roughshod\canyon-transfer\sunrise\Play Dust.cmd`, then try `Play Outlaws.cmd` on the dark track. On Linux run `python3 scripts/canyon-review.py --root build/sunrise --short-dev --site dust`, then repeat with `--site outlaw`. The Sunrise build remains available. [Play Boundary, River, Camp and Fireplaces](reports/dust-devils/sunrise/four.txt) all open the same verified executable with separate saves.

[Compare twelve scenes](reports/dust-devils/sunrise/compare.html). Ground, foliage and props now follow the same sunlight, sky and fog as the canyon walls. Roughshod’s soil texture, base colours, tracks and shadows remain. The player separates better from the low road in the matched comparison, but the pursuer blends into the dark trail. [Windows](reports/dust-devils/sunrise/win.txt) and [Linux](reports/dust-devils/sunrise/linux.txt) passed 23 selected tests each, 30 fire contact checks each and the same 18 floors and 128 fights. All ten areas are playable. [Visual review](#implementation-status) remains open.

**15 December · [Footfall stair landings](reports/dust-devils/footfall/README.md)**

On Windows open `E:\Roughshod\canyon-transfer\footfall\Play Stair.cmd`. On Linux run `python3 scripts/canyon-review.py --root build/footfall --short-dev --landing`. Press **Esc**, run toward the flag and tap **Space** just before the steps. This save opens on seed 61, floor one, beside the boundary river. [Compare the slide and both running directions](reports/dust-devils/footfall/compare.html) on the west stair and Smuggler’s Perch.

The Footfall build remains available. [Play Boundary, River, Camp and Fireplaces](reports/dust-devils/footfall/four.txt) use the same Windows executable. The [Linux](reports/dust-devils/footfall/linux.txt) and [Windows](reports/dust-devils/footfall/win.txt) checks cover 23 selected canyon tests, 30 fire contact cases and 18 floors with 128 fights per desktop. All ten areas are playable. [Visual acceptance](#implementation-status) remains open, including bank and stair contact, lighting, character visibility, firing cues, encounter difficulty and map readability.

**15 December · [Sundown guardian attack](reports/dust-devils/sundown/README.md)**

On Windows open `E:\Roughshod\canyon-transfer\sundown\Play Guardian.cmd`. On Linux run `python3 scripts/canyon-review.py --root build/sundown --short-dev --site guardian`. Press **Esc**. Look for the boar turning toward you and lowering its snout before the volley. Try dodging on the gesture. [Compare the windup, release and recovery](reports/dust-devils/sundown/compare.html) with the earlier build and with Visual Helpers enabled.

The earlier Sundown review is still available. **Play Boundary.cmd**, **Play River.cmd**, **Play Camp.cmd** and **Play Fireplaces.cmd** share the [same executable](reports/dust-devils/sundown/four.txt). All ten areas have playable implementations. The [open checks](#implementation-status) include river and stair landings, lighting and silhouettes, enemy cues, movement and difficulty in play, and map and HUD readability. A passing replay does not settle those visual decisions.

Both [Windows](reports/dust-devils/sundown/win.txt) and [Linux](reports/dust-devils/sundown/linux.txt) passed the 23 selected canyon tests and 30 fire contact checks. Each replayed 18 floors and 128 fights across seeds 38, 42 and 81. The [boar attack](reports/dust-devils/sundown/timing.txt) still releases 13 shots on tick 138. The ring contributed zero pixels with guides off on both desktops.

**15 December · [Compass HUD and map access](reports/dust-devils/compass/README.md)**

On Windows open `E:\Roughshod\canyon-transfer\compass\Play Guardian.cmd`. On Linux run `python3 scripts/canyon-review.py --root build/compass --short-dev --site guardian`. Press **Esc**, click **Canyon Trails [M]** at bottom right, close the map and try the item at bottom left. [Compare the first item](reports/dust-devils/compass/compare.html#full-640) and [the compact boss fight](reports/dust-devils/pocket/compare.html).

The [four river and fire launchers](reports/dust-devils/compass/four.txt) remain in the Compass directory. The inventory, map button and minimap passed real pointer checks at five window sizes on each desktop. Both builds passed 23 canyon tests, the separate GDS checks and the three campaign replays. The [recorded fight](reports/dust-devils/compass/guardian.png) shows the gold ring that prompted the Sundown check.

**15 December · [Ledger map exports and playable builds](reports/dust-devils/ledger/README.md)**

On Windows open `E:\Roughshod\canyon-transfer\ledger`. **Play Boundary.cmd**, **Play River.cmd**, **Play Camp.cmd** and **Play Fireplaces.cmd** start the [four private scenes](reports/dust-devils/ledger/four.txt). **Play Route.cmd** opens seed 42 after six clears. Resume with **Esc**, press **M** and choose **↓ MAP** or **↓ TERRAIN**. On Linux run `python3 scripts/canyon-review.py --root build/ledger --short-dev --site route` or substitute `inlet`, `ford`, `camp` or `fires`.

[Compare the Ledger PNGs](reports/dust-devils/ledger/compare.html#west) against Bedrock, the Dust Devils canvas and the other desktop. Both exports are opaque. The numbered map now joins the stairs and descent to the road at their forks. Text, edge coverage and the appearance of the fitted legend still need visual review.

[Linux](reports/dust-devils/ledger/linux.txt) and [Windows](reports/dust-devils/ledger/win.txt) each passed the 23 selected tests, 13 launch checks and 30 fire contact checks. Replays of seeds 38, 42 and 81 covered 18 floors and 128 fights. All ten areas are playable. The [remaining review list](#implementation-status) includes river and stair contact, scenery and lighting, character contrast in motion, later-floor difficulty and UI readability.

**15 December · [Bedrock Windows rebuild and river seams](reports/dust-devils/bedrock/README.md)**

Open `E:\Roughshod\canyon-transfer\bedrock`. Each [launcher](reports/dust-devils/bedrock/four.txt) uses the rebuilt game and a private copy of the scene. Press **Esc** to play. On Linux run `python3 scripts/canyon-review.py --root build/bedrock --short-dev --site inlet` and substitute the site below.

* **Play Boundary.cmd** (`inlet`) starts by the waterfall. Follow the sandstone beside the falling water. **Play River.cmd** (`ford`) starts by the wagon on the winding stream. Walk both ways on the timber deck and rotate the camera. [Compare the two crossings and the dry cliffs](reports/dust-devils/bedrock/compare.html#shore).
* **Play Camp.cmd** (`camp`) starts beside the entrance fire. **Play Fireplaces.cmd** (`fires`) starts near seven breakable fires. Check contact before and after putting one out.

The Bedrock bank repair passed all 78 mesh checks and left zero background pixels in 256 diagnostic frames on each desktop. Both builds passed the 23 selected canyon tests. Visual approval remains open.

**15 December · [Horizon Windows rebuild and map edges](reports/dust-devils/horizon/README.md)**

Open `E:\Roughshod\canyon-transfer\horizon` and run **Play Boundary.cmd**, **Play River.cmd**, **Play Camp.cmd** or **Play Fireplaces.cmd**. Each [verified launcher](reports/dust-devils/horizon/four.txt) starts the same rebuilt game with a private save. Press **Esc** to play. On Linux use `python3 scripts/canyon-review.py --root build/horizon --short-dev --site inlet` and substitute `ford`, `camp` or `fires`.

Press **M** near the waterfall and check the end of the bridge. [Compare the map edges](reports/dust-devils/horizon/compare.html#west) with Waterline and the browser. The four river discovery checks clear the existing 99.7% overlap threshold. Both platforms passed all 21 canyon tests for Horizon, including the river survey.

**15 December · [River map and fire checks](reports/dust-devils/waterline/README.md)**

Open `E:\Roughshod\canyon-transfer\waterline-four` on Windows. The four launchers use one rebuilt executable and separate copies of the saved scenes. Press **Esc** to play.

* **Play Boundary.cmd** starts beside the waterfall. Press **M** and check the far end of the wooden bridge at the left edge of the map.
* **Play River.cmd** opens the interior crossing beside the wagon. Compare the map with developer reveal on and off.
* **Play Camp.cmd** starts by the entrance campfire. **Play Fireplaces.cmd** opens the room with seven breakable fires. Check contact before and after putting one out.

The [map comparison](reports/dust-devils/waterline/compare.html) includes discovery, the numbered key and clean terrain exports. The Waterline and Stride builds and their saves remain available.

**15 December · [Stride on both rivers](reports/dust-devils/stride/README.md)**

Open `E:\Roughshod\canyon-transfer\stride` on Windows. The four river and fire launchers retain their locations in the game. On Linux run `python3 scripts/canyon-review.py --root build/stride --site ford`. Press **Esc** to continue.

* **Play River.cmd** starts beside the wagon. Stand still facing across the bridge, then press Space. [Watch the dodge frame by frame](reports/dust-devils/stride/compare.html#ford).
* **Play Boundary.cmd** starts by the waterfall. **Play Shore.cmd** starts at the other end. [Compare the first running step](reports/dust-devils/stride/compare.html#shore) by selecting **Running start**.
* **Play Camp.cmd** opens the entrance fire. **Play Fireplaces.cmd** opens the seven breakable fires.

Running, dodging and the fit of each landing still need visual approval.

**15 December · [River footbridge contact](reports/dust-devils/planks/README.md)**

Open `E:\Roughshod\canyon-transfer\planks` on Windows. On Linux use `python3 scripts/canyon-review.py --root build/planks --site ford`. Press **Esc** to continue. Earlier review folders retain their original executable and saves.

* **Play River.cmd** opens by the wagon on seed 42. Walk onto the planks and return to the fire. [Check both landings and the middle of the bridge](reports/dust-devils/planks/compare.html#ford).
* **Play Boundary.cmd** opens across the water near the falls on seed 14. Walk back along the deck. [Compare the player’s feet at the two ends](reports/dust-devils/planks/compare.html#shore).
* **Play Camp.cmd** and **Play Fireplaces.cmd** still open the entrance fire and the seven breakable fires. **Play Route.cmd** opens the same six-clear map review.

The [ten-decision playtest](reports/dust-devils/review.html) uses this build. The close-ups show the actual Roughshod character. Both river courses keep the Dust Devils board dimensions across the span and fit the length to the native banks. Human review of the landing transition remains open.

**15 December · [Ink review for Windows and Linux](reports/dust-devils/ink/README.md)**

Open `E:\Roughshod\canyon-transfer\ink` on Windows or run `python3 scripts/canyon-review.py --root build/ink --site route` on Linux. Press **Esc** to continue. Each launcher uses a private copy of its own save. The earlier [Silhouette build](reports/dust-devils/silhouette/README.md) remains separate.

* **Play Route.cmd** starts after six clears on seed 42. Check the room outlines and trail shadows, then press **M** and select **Bandit Bluff** at the right end of the upper bridge. Press **Enter** and travel back to **Entrance** from there. [Compare the quick map](reports/dust-devils/ink/compare.html) in play and against sand and dark cliffs. Colour error fell in all 404 controlled comparisons. Pixel overlap fell slightly in seven. [Compare the full map controls](reports/dust-devils/markers/compare.html) in the earlier Markers build.
* **Play Boundary.cmd**, **Play River.cmd**, **Play Camp.cmd** and **Play Fireplaces.cmd** cover both original Roughshod river types, the campfire and seven extinguishable fireplaces.
* **Play Outlaws.cmd** opens a recorded encounter with two pursuers on seed 42. Check their hats in motion, then [compare the two desktop builds and Dust Devils](reports/dust-devils/silhouette/compare.html). The 29 views show closer overall contrast and a remaining difference on timber and open ground.

[Review the ten decisions](reports/dust-devils/review.html) with the matching launchers, screenshots and exportable notes. Human visual acceptance remains open.

**15 December · [Windows and Linux river review](reports/dust-devils/river-paths/README.md)**

Open `E:\Roughshod\canyon-transfer\creek` on Windows. The five launchers listed below and **Play Stair.cmd** include the fixes for flooded stair approaches, the early turn into deep water and waterfall pools over guaranteed keys. Existing sessions in the earlier `bend` folder still use their original executable. [Compare the two desktop builds](reports/dust-devils/river-paths/desktop.tsv) or [see the bank before and after on seed 61](reports/dust-devils/river-paths/README.md).

All [17 normal-damage campaigns](reports/dust-devils/river-paths/replays.tsv) now have successful Linux replays. The two initial failures on seeds 2 and 15 passed separately [on Linux and Windows](reports/dust-devils/river-paths/README.md#low-health-fights) after changing the test player's dodge planning. Both desktop builds passed the [36 dry-cliff views and 20 geometry comparisons](reports/dust-devils/river-paths/README.md#cliff-checks-after-the-river-changes) against Dust Devils at `ffc1a9f`. The repaired Linux build passed [all 960 route checks across 5,730 floors](reports/dust-devils/river-paths/README.md#full-route-rerun) with combat skipped.

**15 December · [Roughshod rivers and fire contact](reports/dust-devils/bend/README.md)**

The main canyon expedition uses the original Roughshod seed choice between a winding, three-room stream and a boundary river. The old straight crossing trial is retired. Water follows the terrain, with the Dust Devils waterfall, timber bridge, lanterns and surface details fitted locally. The entrance campfire now uses the same contact damage as a lit fireplace. Visual approval of both courses remains open.

Linux and Windows passed [36 river layouts, the seven-floor replay and fire contact checks](reports/dust-devils/bend/README.md#verification). The player lost one half-heart and a susceptible spider lost 10 HP at the entrance. Extinguished fireplaces caused no damage. The [boundary](reports/dust-devils/bend/windows-shore-falls.webp) and [interior](reports/dust-devils/bend/windows-ford.webp) captures show the two courses in the main game.

The review launchers copy the relevant checkpoint before starting. On Linux use `python3 scripts/canyon-review.py --site inlet --short-dev`. Press **Esc** to resume.

| Windows | Linux site | What to check |
| --- | --- | --- |
| Play Boundary.cmd | `inlet` | Look towards the waterfall and walk back over the lit bridge. |
| Play River.cmd | `ford` | Cross the bend beside the entrance wagon. Light water permits wading. |
| Play Falls.cmd | `falls` | Inspect the cascade and its pool in the outer basin. |
| Play Camp.cmd | `camp` | Walk into the fire beside the wagon and watch the hearts. |
| Play Fireplaces.cmd | `fires` | Test a lit fireplace and its extinguished ring. |

Use **Game Tuning → Rooms → Size and routes → Canyon river**. The rule waits for Apply and can be exported. A fresh expedition accepts `--canyon-river on|off`. A saved run keeps its choice. The [dust comparison](reports/dust-devils/air/compare.html#start) remains available separately.

<details>
<summary>Superseded straight river trials · Ford through Air, 14 December</summary>

These builds used a fixed rectangular river on selected southbound links. Their map, motion and replay measurements apply only to that retired layout.

**[River discovery check](reports/dust-devils/river-map/README.md), 14 December.** Linux and Windows now test the rendered water on both sides of the deck, the [temporary reveal](reports/dust-devils/river-map/river-reveal.png), restoring the fog and the [return route](reports/dust-devils/river-map/river-map.png). Opening the map or using developer reveal cannot unlock the unvisited bank. The river remains a required part of terrain, placement, movement and discovery wherever a crossing is generated.

**[Air and river review](reports/dust-devils/air/README.md), 14 December.** The Air build keeps the river in the terrain and on the discovered map. [All 605 pieces](reports/dust-devils/air/ford-source.txt), [159,840 water samples and 12,800 steps](reports/dust-devils/air/bank-motion.txt) passed on both desktops. The [river map and seven-floor replay](reports/dust-devils/air/screen-replay.txt) matched Banks outside the live FPS display. [Compare dust at four sizes](reports/dust-devils/air/compare.html#start) or use `Play Dust.cmd` beside `Play River.cmd`. Linux uses `python3 scripts/canyon-review.py drift --short-dev`. Visual approval and the alternate renderer difference remain open.

**River movement and settings, 14 December.** [Compare the two banks, bridge and channel](reports/dust-devils/ford/compare.html#deck) or [read the checks and open questions](reports/dust-devils/ford/README.md). On Windows open `%LOCALAPPDATA%\Roughshod\canyon-transfer\air\Play River.cmd`. On Linux run `python3 scripts/canyon-review.py --root build/air --site ford`. Press **Esc**, cross the bridge to the treasure room, then open **M** and check the return path. This short review skips earlier battles. To start from the entrance use `python3 scripts/canyon-review.py --layout 42-14-110`.

**[Banks review](reports/dust-devils/banks/README.md).** Hold diagonally against either bridge rail until you reach the sand. The original comparison found 33 paths that lost part of a step near the bank. After the fix, Linux and Windows each matched Dust Devils on 159,840 water samples and 12,800 movement steps within the 0.0002-unit tolerance. Both passed the seal, lock and return checks. The original boundary and interior river tests also pass. All 112 sampled terrain and river fingerprints stayed unchanged. [Replay results](reports/dust-devils/banks/replays.txt) matched the earlier River build across 18 floors and 128 fights. Human review of the banks in motion remains open.

The river belongs to the terrain, walking, water checks and terrain map. It uses a qualifying existing southbound link. The scan found 400 suitable links in 1,680 layouts. The selected bank remained stable at 75%, 110%, 111% and 150% size. This differs from the fixed river pair in Dust Devils. The regular Roughshod boundary and interior rivers retain their separate generator.

**[River controls](reports/dust-devils/river/README.md).** Use **Game Tuning → Rooms → Size and routes → River crossing**. The rule waits for Apply and can be exported. A fresh expedition accepts `--canyon-river on|off`. A saved run keeps its own choice. The default matched the previous review across all 605 pieces and four native views outside the FPS counter. Three repeat campaigns on Linux and Windows matched the original 18 floors and 128 fights.

**Earlier Ford verification.** Each platform passed [64 river walks and 64 closure checks](reports/dust-devils/ford/linux-travel.txt), including long steps into water, and [the map return route](reports/dust-devils/ford/river-map.webp) after loading a save. All [605 landmark records](reports/dust-devils/ford/scene-results.txt) matched the source classes, colours and placement tolerances. The [cliff audit](reports/dust-devils/ford/README.md#cliff-silhouette) passed eight of eight views with eight-bit subpixel precision and five of eight with four-bit precision. On the original Ford build, the [17 replays](reports/dust-devils/ford/replays.tsv) matched across 103 floors and 740 fights, and all [292 checkpoints](reports/dust-devils/ford/restored.txt) reopened on both platforms. Visual approval remains open.

</details>

<details>
<summary>Beacon · earlier plateaus and fire contact review</summary>

**Beacon · plateaus and fire contact, 14 December.** [Compare the five plateaus](reports/dust-devils/beacon/compare.html#cart) or [read the test results](reports/dust-devils/beacon/README.md). On Windows open `%LOCALAPPDATA%\Roughshod\canyon-transfer\beacon\Play Heights.cmd`. Choose **4** to see the loaded cart, **6** for seven combat fireplaces or **7** for the decorative entrance camp. Press **Esc** to play. On Linux run `python3 scripts/canyon-review.py --site fires` or substitute `cart` or `camp`. The two fire types share the stone ring. Only the combat fireplaces deal damage.

The source checks cover 49 placement and geometry records, 20 glow sprites and five camera positions. Both desktops also passed the 36 cliff comparisons and 20 geometry checks. The lowest silhouette overlap was 99.9913%. [The stone arch](reports/dust-devils/beacon/compare.html#ruins) is farther from the map origin on this layout. Select **Dust Devils · same lighting distance** to see the effect of that difference. Model silhouettes, lighting in play and visual acceptance of all ten decisions remain open.

**Main game.** Start `Play Canyon.cmd` beside `Play Heights.cmd` or run `./build/beacon/deathward --canyon-expedition --seed 42 --short-dev --save "$PWD/build/beacon/review.save"`. Each build has its own saves. [Review all ten decisions](reports/dust-devils/review.html) and export the notes before closing the page.

**Gameplay checks.** Beacon matched the prior [17 campaign replays](reports/dust-devils/beacon/replays.tsv) on both desktops across 103 floors and 740 fights. All [292 saved encounters](reports/dust-devils/beacon/restored.txt) reopened on each platform. The [fire walks](reports/dust-devils/beacon/walks.txt) lost half a heart at each of 14 lit fireplaces and none after extinguishing them. Fire damage and the swarm spider exception remain unchanged.

</details>

<details>
<summary>Sundial · previous minimap build</summary>

**Sundial · minimap, 14 December.** Open [the comparison at 1368 pixels](reports/dust-devils/sundial/compare.html). Switch between Sundial and Timber. The one-pixel shift is fixed. The native renderer still has antialiasing and shadow differences. Both desktops passed [404 comparisons](reports/dust-devils/sundial/README.md) with the source CSS and SVG on matching graphs. The original 212 cases remain in the test. The additional 192 exposed the shift.

**Windows** — open `%LOCALAPPDATA%\Roughshod\canyon-transfer\sundial\Play Layout.cmd` and choose **1** for seed 42. For a persistent run use **Play Canyon.cmd**. **Linux** — run `python3 scripts/canyon-review.py --layout 42-9-110 --root build/sundial`. Click the upper-right map or press **M**. Use **Esc** to return. The eight exported experiments keep the same seeds and settings on both systems. [Launch commands](short_development_mode.md#generated-cliffs-and-stair-forks).

**Sundial gameplay checks.** Linux and Windows matched across [17 replays](reports/dust-devils/sundial/replays.tsv) covering 103 floors and 740 fights. Both reopened [292 checkpoints](reports/dust-devils/sundial/restored.txt). In a [focused Linux game window](reports/dust-devils/sundial/README.md#gameplay-and-saves), the minimap click and **M** produced identical terrain views below the FPS strip. **Esc** returned to play both times.

[Review all ten decisions](reports/dust-devils/review.html) in a browser. Each section links the relevant comparisons. Use **Export notes** before closing the tab to keep your ratings and comments. The page starts with every decision unreviewed and sends nothing.

</details>

<details>
<summary>Timber and Ridge comparisons, earlier playable builds</summary>

**Timber · one percentage point, 14 December.** Open `%LOCALAPPDATA%\Roughshod\canyon-transfer\timber\Play Layout.cmd` and choose **1** or **2** to start seed 42 at 110% or 111%. Each launch uses a new save. [Eight entrances and Linux commands](reports/dust-devils/layouts/README.md) · [Choose a layout](reports/dust-devils/minimap/compare.html#layouts). All sixteen desktop launches preserved the selected run seed and exported settings. The [new route checks](reports/dust-devils/layouts/walks.tsv) cover seeds 241–480. Both platforms walked the same 2,910 floors and paid 6,508 locks. Combat was skipped in these checks. No balance or rendering changes were made for this review.

**Timber · campfire, 14 December.** Compare [the same distances from each fire](reports/dust-devils/firelight/compare.html#bee-near) and [the measurements](reports/dust-devils/firelight/README.md). On Windows open `%LOCALAPPDATA%\Roughshod\canyon-transfer\timber\Play Camp.cmd`. On Linux run `python3 scripts/canyon-review.py camp --short-dev --root build/timber`. Press **Esc** if paused. The playable entrance is quiet. The comparison adds test actors to measure the light.

**Timber · bridge and lanterns, 14 December.** Start with [the deck and underpass](reports/dust-devils/trestle/compare.html). Choose **Roughshod · Ridge** to see the previous version. The [crossing report](reports/dust-devils/trestle/README.md) records the source replay, checks and differences that still need visual review. Open **Play Crossing.cmd** for the short test or **Play Canyon.cmd** for the expedition. Each build has its own saves. Ridge at `c77d6e0e` remains available.

**Ridge · lighting and visibility, 14 December.** Start at [the deck](reports/dust-devils/lighting/compare.html#actors-deck), then check [the player on the stair](reports/dust-devils/lighting/compare.html#camera-stairs) and [the bee](reports/dust-devils/lighting/compare.html#actors-bumblebee). The [194 comparisons](reports/dust-devils/lighting/README.md) include Windows and Linux captures at the same floor points. Open **Play Crossing.cmd** in the Ridge folder for the live crossing. Both the normal expedition and the separate inspection shortcuts are listed below.

**Ridge · minimap at gameplay size, 14 December.** [Compare eight playable layouts](reports/dust-devils/minimap/compare.html) or open the [terrain map and HUD](reports/dust-devils/minimap/atlas.html#map). The previous painter missed the limits on 26 of the 192 extra crops. All 212 comparisons now pass on both desktops. [The report](reports/dust-devils/minimap/README.md) records the remaining differences in fine edges and shadows.

For the largest layout, open `Play Wide Canyon.cmd` beside the Windows game shortcut or [use the Linux launch command](short_development_mode.md#generated-cliffs-and-stair-forks). Seed 879 starts with 15 rooms at 150%. Use **M** or click the minimap. Check how the paths read as you leave the [camp](reports/dust-devils/minimap/wide-play.png). Each comparison comes with its own editable experiment.

**Generated cliffs and stair forks, 14 December.** Open [22 generated views](reports/dust-devils/survey/compare.html). Try **Previous build** on the first two views to see where the side road used to cut into the plateau. Roughshod now clears the floor in Dust Devils' order and follows the road into the stair when a public branch exists. The [measurements and remaining checks](reports/dust-devils/survey/README.md) include all 36 views, 20 geometry comparisons and the failures that led to the change. Human visual acceptance remains open.

On Windows, double-click `%LOCALAPPDATA%\Roughshod\canyon-transfer\timber\Play Canyon.cmd`. On Linux, run `./build/timber/deathward --canyon-expedition --seed 42 --short-dev --save "$PWD/build/timber/review.save"`. Try the opening passage under the bridge, the bend into the west stair and the one-way drop. Use **Game Tuning → Rooms** to compare 110% with 111%, then try a compact floor at 75%. The [launch guide](short_development_mode.md#generated-cliffs-and-stair-forks) keeps this build's save separate.

**Stair landings and connection lengths, 14 December.** [Play the repaired west stair](reports/dust-devils/routes/README.md) using **Play Stair.cmd** beside the main shortcut or `python3 scripts/canyon-review.py --landing --short-dev --root build/timber` on Linux. Press **Esc** and walk left up the stairs. This inspection save skips earlier fights. A solid pile blocked the foot of the stairs on seed 15, floor 4 at 150%. The placement check now protects the entire approach. All [480 route tests](reports/dust-devils/routes/walks.tsv) passed. The [source comparison](reports/dust-devils/routes/README.md#road-lengths) covers 1,024 growth proposals and 264 ground roads. Room sizes remain adjustable.

Timber’s Linux and Windows builds [matched all 17 campaigns](reports/dust-devils/trestle/replays.tsv) over 103 floors, 740 fights, 1,253 room visits and 4,050 actor observations. Seven fights used alternate inputs. Both builds [reopened 292 saved moments](reports/dust-devils/trestle/restored.txt). The campaign and restore records also matched [Ridge](reports/dust-devils/minimap/README.md). All ten areas remain open for human review.

</details>

<details>
<summary>Previous Outpost build and its recorded fights</summary>

**Hives, hawks and runners, 14 December.** All ten areas are playable. This build covers the remaining catalog entries using existing models. Human visual review and wider gameplay verification are still open. [Compare 20 combat moments and 48 reference views](reports/dust-devils/outpost/compare.html) or open the [coverage report](reports/dust-devils/outpost/README.md).

**Windows shortcut.** Double-click `%LOCALAPPDATA%\Roughshod\canyon-transfer\outpost\Play Canyon.cmd` to open seed 42. The equivalent PowerShell command below uses the same separate save. Repeat it to resume. The previous executable and its saves remain in the parent directory.

```powershell
& "$env:LOCALAPPDATA\Roughshod\canyon-transfer\outpost\cmake\Release\deathward.exe" --canyon-expedition --seed 42 --short-dev --save "$env:LOCALAPPDATA\Roughshod\canyon-transfer\outpost\review.save"
```

For an immediate fight, use `python3 scripts/canyon-review.py tether --short-dev --root build/preserved-outpost` on Linux and press **Esc**. Look for the bird separating from its handler in the lower left. Try `hive` to see the loaded keeper or `bullrush` to check the buffalo at close range. The [play instructions](short_development_mode.md#hives-hawks-and-runners) include Windows and the [292 available checkpoints](reports/dust-devils/outpost/launches.txt).

**Character coverage.** The [direct spawn audit](reports/dust-devils/outpost/catalog.tsv) found 47 more assignments. All 219 direct spawns use loaded models. The other six entries belong to parent actors. The two initial placement surveys now cover **22,873 actors across 775 floors** with zero procedural bodies, down from 94. Keep checking later transformations, pose contact, silhouette and lighting in play.

**Campaign checks.** All 28 selected tests passed on [Linux](reports/dust-devils/outpost/linux-suite.txt) and [Windows](reports/dust-devils/outpost/windows-suite.txt). The same 17 [recordings and replays](reports/dust-devils/outpost/campaigns.txt) covered 103 floors, 1,253 public room visits and 740 fights on each platform. All 4,106 [observations](reports/dust-devils/outpost/samples.tsv) used models.

**Wider search.** The selected runs overlap eight of the [41 Linux seeds](reports/dust-devils/outpost/wider-runs.tsv). The original test player finished 10, died in nine and timed out in 22, matching the previous build. All 28 timed-out fights, including six later in the same campaigns, [cleared with different inputs](reports/dust-devils/outpost/README.md#wider-campaign-checks). With those test-only detours, 24 campaigns replayed through the exit and 17 ended in defeat. The detours leave the original bot and game rules unchanged. Check the difficulty in person before making any balance changes.

</details>

**Play the full expedition** with `./build/deathward --canyon-expedition --seed 42 --short-dev`. Use **Game Tuning** from pause to change and export settings. [Launch and save instructions](short_development_mode.md#persistent-canyon-expedition) · [Generated cliffs](reports/dust-devils/survey/compare.html) · [Fixed cliffs](reports/dust-devils/cliffs/compare.html) · [Map and HUD comparison](reports/dust-devils/atlas/compare.html)

<details>
<summary>Earlier playable milestones and comparison galleries</summary>

**Wheels, wings and carriers, 14 December.** Start `python3 scripts/canyon-review.py motherlode --short-dev` and press **Esc**. Look left of the player for a load of ore rising above its shadow. Try `boulder` just before the split and `pebbles` one frame later. [Compare 26 combat pairs and 22 scale checks](reports/dust-devils/riders/compare.html) or open the [evidence and limitations](reports/dust-devils/riders/README.md).

**Campaign checks.** All nine [recordings and replays](reports/dust-devils/riders/campaigns.txt) cover 54 floors, 657 public room visits and 388 fights per platform. The earlier [seed 15 difference](reports/dust-devils/rails/actor-differences.txt) traced back to the order in which the compilers drew two random values for a projectile. With explicit draw order, the Linux and Windows summaries and all 2,155 actor records agree. [Seed 15 evidence](reports/dust-devils/leaps/README.md#seed-15). The two older [road and river failures](reports/dust-devils/critters/baseline.txt) remain separate.

**Character coverage at that checkpoint.** The [cast audit](reports/dust-devils/riders/README.md#coverage) now finds loaded models for all 2,155 actor observations in those nine campaigns, up from 2,136. Separate initial placement surveys covered **22,873 actors across 775 floors**. Seeds 1–64 still had 49 procedural placements, down from 176. Seeds 65–128 added 45, including five previously unseen identities. The [26 remaining identities](reports/dust-devils/riders/remaining.tsv) cover these samples only. Other seeds and later transformations can add more.

**Mine carts and hot coals, 14 December.** Start `python3 scripts/canyon-review.py brazier --short-dev` and press **Esc**. Look left of the player for the moving fire. Use `doused` to see the same cart after the flame goes out, `bend` for the loaded cart entering a turn or `spark` for a coal landing. [Slide between 18 combat pairs](reports/dust-devils/freight/compare.html) or open the [measurements and limitations](reports/dust-devils/freight/README.md).

**Leaps, throws and charges, 14 December.** Start `python3 scripts/canyon-review.py pitcher --short-dev` and press **Esc**. Look left of the player for the green coat and watch for the rabbit approaching from below. Try `skyward` for the high jump, `pounce` for the spider and `thunder` for the heavier buffalo. [Compare 18 fight frames and seven scale views](reports/dust-devils/leaps/compare.html) or read the [measurements and remaining checks](reports/dust-devils/leaps/README.md). Check whether the throwing arm and landing are clear with helpers off.

**Rail yards, 14 December.** Start `python3 scripts/canyon-review.py 38-3-boss --short-dev` and press **Esc**. [Compare the four repairs](reports/dust-devils/rails/compare.html) or open the [measurements and remaining checks](reports/dust-devils/rails/README.md). The earlier survey found 3,830 raised track samples outside the openings. The repeat found zero in 73,962 measurements. The original cliffs remain intact. Human review is open for gate placement and fight pace on the shorter paths.

**The mask and the iron hatches, 14 December.** Start `python3 scripts/canyon-review.py mask --short-dev` and press **Esc**. Look left of the player. Follow the turquoise horns as the pursuer splits. Use `parting` to see the two targets immediately or `crank` to watch a shield change. [Compare the split and armored bodies](reports/dust-devils/shells/compare.html).

**Burrowers, eagles and ore carts, 14 December.** Start `python3 scripts/canyon-review.py rise --short-dev` and press **Esc**. Look by the cliff below and to the right of the player. Watch the meerkat rise, fire three shots and disappear underground. Try `talon` to see an eagle attack or `double` for the two-ended cart. [Compare 15 combat moments and seven scale references](reports/dust-devils/quills/compare.html) or [choose a starting save](reports/dust-devils/quills/README.md#play-a-fight). Human approval remains open, especially for the small attack cues and the hit flash in `violet`.

**Cacti and spider nests, 14 December.** Start `python3 scripts/canyon-review.py open --short-dev` and press **Esc**. Look just above the player for a violet sack. Watch the eggs brighten, then follow the spider as it lands. Try `scuttle` for the walking cactus or `bud` for the red buds beside the wagon tracks. [Compare 12 combat moments before and after, three steps of a hatch and six scale references](reports/dust-devils/growths/compare.html) or [choose a save](reports/dust-devils/growths/README.md#play-a-fight). The [checks](reports/dust-devils/growths/README.md#checks-and-limits) cover both desktop builds. Visual review remains open.

**Stone wheels and traps, 14 December.** Start `python3 scripts/canyon-review.py axes --short-dev` and press **Esc**. Look just below and to the right. The orange tips rotate toward the next volley while the last shots move away. Try `draw` for suction or `ember` for the beam. [Compare 13 combat moments and ten Dust Devils scale views](reports/dust-devils/wheels/compare.html) or [select a checkpoint](reports/dust-devils/wheels/README.md#play-a-fight). Both desktops exercised 16 mechanisms in 512 states and reopened all 13 saves. The [first helper check and corrected reruns](reports/dust-devils/wheels/README.md#checks-and-limitations) are recorded. The [18 cliff comparisons](reports/dust-devils/wheels/cliffs.txt) retained the previous measurements. Human review remains open.

**Iron guards and scavengers, 14 December.** Run `python3 scripts/canyon-review.py guard --short-dev` and press **Esc**. Circle the guard to see which side is protected. Try `pair` for the split or `rust` for the red diving bird. [Compare nine fights and twelve size references](reports/dust-devils/iron/compare.html) or [read the measurements and limits](reports/dust-devils/iron/README.md).

**Lanterns and stone spiders, 14 December.** Start with `python3 scripts/canyon-review.py lamp --short-dev`. Press **Esc** to see the beam fire. Try `return` for the moving cart or `spurs` for the four-way attack. [Compare 12 combat moments and 18 size references](reports/dust-devils/lanterns/compare.html) or [choose a starting save](reports/dust-devils/lanterns/README.md#play-a-fight). Check whether the attack is readable before the shot and whether the cart stands out against the ground. The launcher offers 59 combat checkpoints, the entrance fire and the dust crossing. All 27 [focused checks](reports/dust-devils/lanterns/README.md#regression-checks) passed on both desktops. The [cliff measurements](reports/dust-devils/lanterns/cliffs.txt) matched the previous review. Human approval remains open.

**Plants around the fire and underpass, 14 December.** [Open the image comparison](reports/dust-devils/plants/compare.html) or [play the entrance](reports/dust-devils/plants/README.md#play-the-review) with `python3 scripts/canyon-review.py camp --short-dev`. Press **Esc** and follow the wheel tracks to the bridge. After resizing, 29 of 32 large starts had grass near the fire, up from two. All 96 sampled underpasses had vegetation. The source and Roughshod still differ in the mix of plants and in how much space the paths leave clear.

**Entrance fire, 14 December.** [Play beside the wagon](reports/dust-devils/camp/README.md#play-the-review) with `python3 scripts/canyon-review.py camp --short-dev`. Press **Esc**. Walk through the ring and return from the road. [Compare the two directions and three isolated flame views](reports/dust-devils/camp/compare.html). This milestone included the camp, the airborne dust and 47 encounter checkpoints. Windows and Linux passed the 18 focused checks and seven campaign replays. Visual approval remains open.

**Earlier wind review, 14 December.** Run `python3 scripts/canyon-review.py drift --short-dev` on Linux. Look over the cliff for the faint gold particles, then press **Esc**. Open the map with **M**. [Play the expedition](reports/dust-devils/dust/README.md#play-the-review) or [compare the two scenes and four particle views](reports/dust-devils/dust/compare.html). The source and native position traces match on both desktops. The antialiased edges differ and visual approval remains open. The old review binaries and saves are preserved locally. The dust review shows the earlier crossing before the entrance fire was added.

**Canyon expedition, 14 December.** Start with `python3 scripts/canyon-review.py blaze` and press **Esc**. Look for the two pursuers on the right. Their flames follow them and go out when they lose their heads. Use `burst` to see the masked thrower wind up by the bridge and `ink` for the violet swarm. [Play the seven encounters](reports/dust-devils/ash/README.md#play-a-fight) or [compare the two versions and inspect the poses](reports/dust-devils/ash/compare.html). The [cliff rerun](reports/dust-devils/ash/cliffs.txt) retained at least 99.990568% overlap across 18 views. Visual acceptance remains open.

**Cargo and weak spots.** On Linux, run `python3 scripts/canyon-review.py carrier` and press **Esc**. [Resume the ore carriers on floor 8](reports/dust-devils/cargo/README.md#play-a-fight) or [compare seven encounters and nine scale checks](reports/dust-devils/cargo/compare.html). Watch the ore come off each carrier and move on its own. Seed 5 has bees with powder crates at the bridge. Seed 10 has a buffalo whose rose patch follows its vulnerable spot.

**Seed 5, ground enemies.** [Play three encounters](reports/dust-devils/critters/README.md#play-a-fight) or [compare the two versions](reports/dust-devils/critters/compare.html). In the canyon expedition, a cockroach now scurries out of the split at the gate. Rats wander across the road in room 7 on floor 3, and a smaller rat pursues the player by the bridge on floor 5. These are review choices using the existing Polyperfect rigs. The adult rat's tail extends beyond its contact radius. The art and readability still need human approval.

**Seed 5, sealed encounters.** [Start directly in room 6 or at the split near the gate](reports/dust-devils/containment/README.md#play-a-specific-fight) or [compare the two fights and three scale references](reports/dust-devils/containment/compare.html). Floor 3's orbiting enemies can fly over props and slide along the canyon edge. Floor 4's split now places both children on the active side. Attacks that pass through props stop at cliffs and closed gates. The bee and spider rigs replace six procedural variants. Their attack guides follow the helpers setting. The player still needs to judge clarity, movement and difficulty.

**Later bosses.** [Play a fight immediately](reports/dust-devils/bosses/README.md#play-a-specific-fight) or [compare the previous bodies with the new ones](reports/dust-devils/bosses/compare.html). Seed 42 now uses the Synty ore train, Frontier bandit and miner on floors 3, 5 and 7. Seed 10 has a riding and walking encounter on floor 3. Its earlier save could finish uninterrupted but failed to reopen. The generated grid now survives rail setup. The [report](reports/dust-devils/bosses/README.md) records the two rejected pit renders, the restored cliff check and the contrast differences. Human review remains open.

**Full expeditions.** The [first five runs](reports/dust-devils/completion/README.md), [rail yard](reports/dust-devils/bosses/README.md) and [seed 5](reports/dust-devils/containment/README.md) cover 41 floors, 497 public room visits and 294 fights on each desktop. The test player won four through eight floors with normal health, damage and rewards. A second game replayed each input without the planner and matched every exit snapshot within each build. Human difficulty review remains open.

**Movement and survival.** [Play the crossing or follow the two-floor route](reports/dust-devils/motion/README.md). The source and native player positions differed by at most 0.000035 world units across 839 inputs. Seed 42 now clears the first 19 rooms and 12 fights, including both bosses, with normal damage in the automated check. The test enters floor three with four half-hearts. The first test player died in the next fight. The later full-run check uses a different controller with the same game rules.

**Desktop review, 13 December 2026.** [Play on Linux or Windows and compare the same cliff](reports/dust-devils/desktop/README.md). Both main executables passed all 12 canyon tests. On Windows we repeated the source comparisons for 18 cliff views, eight camera views, 12 character views, the minimap, atlas and HUD. The smallest measured cliff overlap was 99.990568% on both platforms. Each executable resumed a seed 13 expedition with exported settings in a fresh process. Visual approval, listening and human play on the later floors remain open.

**Enemy scale and footing.** [Compare 12 sets of three views](reports/dust-devils/actors/compare.html) or [read the measurements](reports/dust-devils/actors/README.md). Upright characters use the original Dust Devils role heights. Seven differently shaped models use average projected area over eight directions, an adaptation for the retained Roughshod model proportions. The stair check covers both directions, the bridge, the slide and all three lookouts. Local poses match across 840 samples. Boots still cross some steps by up to 0.1192 world units in the sample. Visual approval remains open.

**Persistent expedition, Linux, 13 December 2026.** Run `./build/deathward --canyon-expedition --seed 42` to play seven floors. Add `--short-dev` for live tuning. [Launch, resume and resize](short_development_mode.md#persistent-canyon-expedition) or [inspect the gameplay evidence](reports/dust-devils/expedition/README.md). The opening route passed with three starting hearts, normal damage, all six fights and the boss reward. A separate assisted run tested every descent, both shop types and the final campaign payment. The new mode has its own save. The original hub and GDS routes remain available. Full-run difficulty and human visual approval remain open.

**Generated floor, Linux, 13 December 2026.** Run `./build/deathward --short-dev --canyon-floor` for the [nine-room route](short_development_mode.md#generated-canyon-floor). The [floor report](reports/dust-devils/floor/README.md) records gameplay, room and population controls, and outstanding differences. Use the [seed 42 map](reports/dust-devils/atlas/legend.png) to find the shop, treasure, bridge and boss. The automated player walked to all nine rooms, cleared all six encounters including the boss with ordinary attacks and test invulnerability, collected the reward and finished the floor. The broader transfer and human acceptance remain open.

**Map and HUD.** [Compare 26 paired views](reports/dust-devils/atlas/compare.html) or open the [map measurements](reports/dust-devils/atlas/README.md). The minimap uses the original SVG projection, colours, bridge and dashes. The full map uses the source camera, reveal mask and directed route with native objectives. The [playable review](short_development_mode.md#canyon-map-and-hud) includes the dodge meter, active item, heart row and unnamed boss bar. The native strokes and masks differ slightly at the edges. Human approval remains open.

**Hidden mines.** [Play seed 13](short_development_mode.md#hidden-mines) or [compare six pairs of gameplay frames](reports/dust-devils/mines/compare.html). The existing Prospector’s Key now supplies the revealing ability on generated floors. This choice is adjustable in Game Tuning. Both maps show the two surface entrances only while the artifact is owned and its map effect is enabled. Dynamite, walking through the door, collecting the hidden coins, saving inside and walking back passed in the main game. The [mine report](reports/dust-devils/mines/README.md) records the first failed cases, the fixes and the expanded 40-floor check. Human review of the item choice and entrance visibility remains open.

**Five elevated encounters.** The [15-room seed 42 review](short_development_mode.md#five-elevated-fights) adds Signal Ridge, Smuggler’s Perch and Sun Temple. The [lookout report](reports/dust-devils/lookouts/README.md) includes the route, the Synty scenes, live encounter tests and design choices. All 259 sampled seeds match the source heights, offsets and single-precision outline points. The graph and edge-gap check now covers 11,228 layout generations across 401 seeds. Human review remains open.

**Player audio.** Every launch route now uses the Dust Devils player shot, including hub expeditions, Western Mine and GDS. [The source and mixer checks](reports/dust-devils/sound/README.md) matched the original oscillator after the existing limiter on Linux and Windows at two volume settings. All 18 other cue comparisons passed. Other device rates use resampling. Human listening is open.

**Stair combat, option C.** [The two-way firing check](reports/dust-devils/encounters/README.md) covers a manual exchange up and down the same incline, the solid lip and the neighbouring encounter. The 17 positions on the five upper rooms matched `main.js` at each of 259 seeds. The [playable route](short_development_mode.md#shooting-on-the-stairs) starts in the main game. Sight lines, difficulty and silhouettes still need human review.

**Camera and character review.** [Compare eight pairs at the crossing](reports/dust-devils/camera/compare.html) or open the [measurements and limitations](reports/dust-devils/camera/README.md). The standing player now measures 2.399046 world units at the reference zoom. The projection of the floor under the actor differs by less than 0.00014 pixels at the sampled positions. The rendered body now follows the wood under the shoes on sloping approaches. The bridge fades to 19% below the deck, including when returning from sunlight. Synty wood pieces now follow the source tread and rail spacing. The sandstorm once again produces gusts in the crossing. The narrower player silhouette, contrast against the west railing and the separate enemy models still need review.

**Cliff audit.** [Compare the two engines interactively](reports/dust-devils/cliffs/compare.html) or open the [expanded measurements](reports/dust-devils/lookouts/metrics.md). Eighteen views and eleven surveys passed the [original comparison thresholds](reports/dust-devils/cliffs/README.md). Rock-mask overlap was at least 99.9905% in the sampled views. These now include the three generated lookouts and a road bend. The expanded floor check passed 5,664 wall-to-cap edge checks over 40 floors. The comparison isolates sandstone and the lens. Asset fit, ground dressing and complete-scene appearance still require review.

For isolated comparisons, run `./build/deathward --short-dev --canyon-crossing` for the [elevated crossing](short_development_mode.md#elevated-crossing) or use `--canyon-junction` for the [two-room junction](short_development_mode.md#two-room-canyon-review). All three run in the main game. The existing short-development and booth floors remain available.

</details>

</details>

### Implementation status

| Area | Available in the reviews | Still to check or build |
| --- | --- | --- |
| 1–3 | [Projection](reports/dust-devils/projection/README.md) draws the original first shelf on dry ground, retaining the native bed, pits and walking surface. [Rimrock](reports/dust-devils/rimrock/README.md) follows the original two-sample request on the desktop GPU. [Relief](reports/dust-devils/relief/README.md) matched the software browser sample count. [Prism](reports/dust-devils/prism/README.md) applies the source order for averaging light at edges and verifies 23 dry surveys on both desktops. [Cornice](reports/dust-devils/cornice/README.md) restores the original cap triangulation and checks the rim at 24 headings. [Mesquite](reports/dust-devils/mesquite/README.md) applies the source scenery shadows to visible Synty roots. [Shale](reports/dust-devils/shale/README.md) keeps the same precision through stair and chute approaches. [Cutbank](reports/dust-devils/cutbank/README.md) keeps trail samples in double precision for the field. [Strata wall comparisons](reports/dust-devils/strata/README.md) add three generated floors that exposed a subdivision error. [Bank and cliff coverage on both desktops](reports/dust-devils/bedrock/README.md#terrain-coverage). [Interior and boundary rivers, falls and bridge](reports/dust-devils/bend/README.md), continuous cliff mesh, 9–15 rooms, stable branches and loops across resizes, winding roads with Roughshod tracks. The source road survey order and stair fork passed [36 matched views and 20 geometry comparisons](reports/dust-devils/survey/README.md#measurements) on both platforms. Source plant and rock sampling, Synty foliage, a wagon and a lit campsite. Sampled closed routes and two-key payment passed. [528 directed ground walks](reports/dust-devils/routes/linux-roads.txt) measured a maximum change under 0.171 world units after resizing. | Review the [interior overhang and open boundary in motion](reports/dust-devils/current/compare.html) and the [four earlier stills](reports/dust-devils/watershed/compare.html). Check [bank contact and approaches](reports/dust-devils/bend/README.md) at play speed. Review [the bend into the stair](reports/dust-devils/survey/compare.html), [plant spacing and the compact camp](reports/dust-devils/plants/compare.html), small scenes and angled approaches by hand. Review [Ochre’s ground colour and wagon tracks](reports/dust-devils/ochre/compare.html#coat-track) at gameplay zoom. [240 more seeds](reports/dust-devils/layouts/README.md) kept the same public routes, room types and locks at 110% and 111%. |
| 4 | Seeded variable mesas, stairs, underpass, [30 individual sloped planks and 136 fittings and supports](reports/dust-devils/trestle/README.md), and a one-way descent. The 13–15 room layouts have one to three additional stair approaches and independent encounters. [Stair and chute clearance](reports/dust-devils/routes/README.md) now includes the ground approach and slope. [Forty stair traversals](reports/dust-devils/footfall/README.md#measurements) test both landings with the live controller. | Check the [slide transition](reports/dust-devils/foothold/compare.html), visibility and decoration near the stone arch. Check the [new knee motion and descent](reports/dust-devils/sole/compare.html). All 72 player paths passed the tread test and all 32 diagonal paths passed the rail test. The [four Western humanoid rigs](reports/dust-devils/footholds/README.md) cleared the treads in the measured poses. Review the [pursuit](reports/dust-devils/footholds/pursuit.png) in motion. The [bridge and chute check](reports/dust-devils/footwork/README.md) passed for 1,256 movement poses on each desktop. Check the one-way descent in motion, especially the standing roll. Check [stair visibility](reports/dust-devils/boardwalk/compare.html) along both rails as the camera turns, especially just above the lower landing. |
| 5–6 | [Duster](reports/dust-devils/duster/README.md) compares both Western outfits across the 42 views plus headings and campfire states. [Projection](reports/dust-devils/projection/README.md#character-visibility) repeats all 42 expedition poses in desktop Chrome and both current builds. [Spurs](reports/dust-devils/spurs/README.md) checks outfit brightness on the generated floor against two Dust Devils backgrounds. [Felt](reports/dust-devils/felt/compare.html) covers both Western outlaw hats. [Wick](reports/dust-devils/wick/README.md) applies the source lantern materials to the fitted Synty lights. [Kindling](reports/dust-devils/kindling/compare.html) corrects the order and colour space of the 19% bridge fade. [Calico](reports/dust-devils/calico/README.md) adds Dust Devils contact shadows while retaining Roughshod’s directional shadows. [Glint](reports/dust-devils/glint/README.md) covers the player and five animals at eight locations each. [Ochre](reports/dust-devils/ochre/README.md) restores the daylight colour of the soil and measures 250 views per desktop. [Sunrise](reports/dust-devils/sunrise/README.md) extends the source climate to ground and props. Matched camera, upright heights, floor projection, motion lead and bridge fade. [186 enemy views and eight player views](reports/dust-devils/lighting/compare.html) on both desktops, including [four later characters](reports/dust-devils/bosses/README.md), [the orbiting bee and spiders](reports/dust-devils/containment/README.md), [six ground variants](reports/dust-devils/critters/README.md), [twelve variants of flying enemies, carriers and chargers](reports/dust-devils/cargo/README.md), [sixteen views of throwers, pursuers and summons](reports/dust-devils/ash/README.md), [18 views of lanterns, insects and spiders](reports/dust-devils/lanterns/README.md), [12 views of guards and airborne enemies](reports/dust-devils/iron/README.md), [ten views of stone hazards](reports/dust-devils/wheels/README.md), [six views of cacti and nests](reports/dust-devils/growths/README.md), [seven views of burrowers, eagles and carts](reports/dust-devils/quills/README.md), [nine views of the split pursuer and armored enemies](reports/dust-devils/shells/README.md) and [seven jumping, throwing and charging enemies](reports/dust-devils/leaps/README.md). [Wheels, wings and carriers](reports/dust-devils/riders/README.md) add 22 scale checks and [hives, hawks and runners](reports/dust-devils/outpost/README.md) add 48. [Carts and hot coals](reports/dust-devils/freight/README.md) have separate combat comparisons. Retained native animation, zoom, rotation, shadows and weather. | Check [the stair, deck and underpass](reports/dust-devils/denim/compare.html) and the [camp](reports/dust-devils/lanternlight/compare.html) in play. The [stair background](reports/dust-devils/brim/compare.html#fit) follows the fitted survey. The player and one firelit view still differ from the original scene. Review movement, stair contact, silhouettes, gates and lighting in play. Animal scale uses an area comparison. The operator uses the ranged height. [Contrast](reports/dust-devils/lighting/README.md) and [dust edge values](reports/dust-devils/air/README.md) differ across renderers. The [pursuer at 29 positions and headings](reports/dust-devils/silhouette/compare.html#coat-deck) now has a pale hat and a darker coat. [Duster](reports/dust-devils/duster/README.md) measures close calls at the lantern and deck in both renderers. The comparison separates the original bridge-relative view from the actual campfire location. The [dust trajectories](reports/dust-devils/dust/README.md#source-and-timing) matched at four frame schedules. Check rigid wheels on bends, cargo and weak spots while turning, the throwing gesture and whether the five coat colours are distinct enough. Check the [new silhouettes and attached gear](reports/dust-devils/outpost/compare.html) in crowds. |
| 7 | [Felt](reports/dust-devils/felt/README.md) makes the entrance fire a shootable Roughshod fireplace. Lit contact, normal shots, room changes, partial damage and extinguished saves are tested. The player follows the Dust Devils survey edge, circular lookout cover and diagonal-first slide. Manual arrow-key and mouse shots reach an active target in either direction on an open stair. Native damage, shot speed, range and dodge remain. A solid lip stops shots. The only audio change is the player firing cue rendered from the source oscillator. | Review the firing cue, stair sight lines and movement in play. |
| 8 | Seeded four-to-eight-floor expeditions, configurable room growth, two shop types, native rewards, inventory carry, retry and disk resume. [Eight loaded battles](reports/dust-devils/gauntlet/README.md#a-reload-changed-the-fight) now match uninterrupted play through clear. [Live population changes](reports/dust-devils/packing/README.md) check the full encounter before placing the player. Normal-damage replays cover [all five expedition lengths](reports/dust-devils/river-paths/replays.tsv), [the rail yard](reports/dust-devils/bosses/README.md#combat-and-saves) and [two sealed fights](reports/dust-devils/containment/README.md). [2,820 floor walks at the size limits](reports/dust-devils/routes/walks.tsv) plus [2,910 at adjacent sizes](reports/dust-devils/layouts/README.md) with fights skipped for the routing tests. | Review [rail gate placement and timing](reports/dust-devils/rails/README.md) in the fitted yards. Review [the riverside ambush and later fights](reports/dust-devils/gauntlet/compare.html), especially the final three floors and [the two low-health fights](reports/dust-devils/river-paths/README.md#low-health-fights). The separate hub story still uses its existing layout. |
| 9 | [Waypoint](reports/dust-devils/waypoint/README.md) corrects compact marker heights and click targets. [Glass](reports/dust-devils/glass/README.md) applied desktop Chrome sampling to both overlays. All 120 selected trails improved in mean colour error and combined overlap. [Rimrock](reports/dust-devils/rimrock/maps/README.md) tests the minimap and selected trail against both the desktop GPU and software browser. [Sepia](reports/dust-devils/sepia/README.md) checks the selected trail at ten sizes and keeps all 384 quick map crops unchanged on each desktop. [Quill](reports/dust-devils/quill/README.md) checks the six displayed routes against the rooms entered by the walking controller. [Parchment](reports/dust-devils/parchment/README.md) separates previewing the trail from walking it during combat and temporary developer reveal. [Switchyard](reports/dust-devils/switchyard/README.md) fixes travel after landing. All 3,265 unobstructed pins passed the [354-floor check](reports/dust-devils/switchyard/arrivals.tsv). [Northwest road](reports/dust-devils/inkwell/README.md) checks both directions after the boss reward and 60 matched previews near the map edge. [404 minimap comparisons and five gameplay views](reports/dust-devils/tracer/README.md#quick-map) across 9–15 rooms, [five terrain map states](reports/dust-devils/minimap/atlas.html#map), temporary reveal, a 159-point ascent, walking, six control sizes and [clean and numbered PNG exports](reports/dust-devils/ledger/README.md) with opaque backgrounds and one stroke per branch. The [five original fog states and four river views](reports/dust-devils/horizon/README.md) have minimum overlap of 99.815% and 99.791% respectively. The Prospector’s Key maps hidden mine entrances. Both mine trips, save, return and retry passed. | Review readability, shadows, fog, travel and entrance visibility by hand. The following older figures use the software browser. The lowest [quick map overlap](reports/dust-devils/tracer/compare.html) was 94.353%. The largest mean colour error on the drawn pixels was 2.766 out of 255. The [northwest trip at 640 × 480](reports/dust-devils/sepia/compare.html#linux-outbound-640x480) overlaps the original by 88.31% overall and 83.94% in the shaded region. The shaded ridge route at this size is weaker at 82.84%. At widths from 1280 up, the lowest measured overall overlap is 95.85%. |
| 10 | [Pocket](reports/dust-devils/pocket/README.md) checks the hearts, supply counts, held item, charge, dodge and unnamed boss bar at six sizes. Half-heart damage, supply collection, item use and boss defeat passed. [Compass](reports/dust-devils/compass/README.md) keeps both map buttons available with inventory. All 14 button placements per desktop match the source right and bottom edges. The [animated boar's ring](reports/dust-devils/sundown/README.md) follows Visual Helpers. | Review [compact inventory and boss readability](reports/dust-devils/compass/compare.html#loaded-640), especially 12 hearts and charged items. Check the [boar's gesture](reports/dust-devils/sundown/compare.html) during a fight with helpers off. |

**Ground dressing.** The [current 11 surveys](reports/dust-devils/mesquite/sites.tsv) agree with the fitted source on all 13,799 anchors and 2,925 scenery shadow positions and widths. The older Plants figures below describe the earlier layouts. [Slide between the two renderers](reports/dust-devils/plants/compare.html) or read the [placement and coverage audit](reports/dust-devils/plants/README.md). The default 250% setting represents one Dust Devils pass. All 13,806 proposals matched the adapted source order, room, kind, zone and position within 0.000008 world units on 11 controlled layouts. Native clearance checks retained 11,847. Plant coverage ranged from 79.7% to 106.2% of the reference in 22 matched frames. Synty silhouettes and partially buried props differ. Human approval remains open. The [first comparison](reports/dust-devils/dressing/README.md) predates the resize correction.

The canyon lens now uses the reference contact shading, glow, sixteen shadow samples for haze, and tone curve. The renderer retains Roughshod’s native shadow buffer, ground and tracks. The original seed 42 passage provides the bend and edge gap. Other seeds vary cliff noise and encounters within that same pair of clearings.

The crossing now replays the original survey to generate each seed’s rims, heights and deck profile. Roughshod’s room dimensions determine the ground approaches. The [seed 42 placement check](reports/dust-devils/cliffs/README.md#plateau-rocks-and-cacti) matches 347 rock and 11 cactus anchors with repeatable cosmetic draws. [See the west landing](reports/dust-devils/cliffs/west.png). Each upper fight pairs a native pursuer and stationary shooter at the selected population multiplier. Additional copies use the remaining source positions before the native placement fallback. The fixed four-room layout has no floor exit.

## 1. Canyon terrain and cliff formations

Use Dust Devils at `ffc1a9f` as the reference for the continuous canyon contours, irregular ledges, sandstone bands, cliff profiles, plateau caps and the way walls meet the ground and follow a passage into a clearing. Reproduce the formation rules and appearance at the chosen room dimensions. Roughshod supplies the dimensions only. Seed 42 is a visual reference, with no assumption that the two generators place identical rooms for the same seed.

References include the [canyon pass](../../test-isaac/Canyon-pass.png), [plateau close-up](../../test-isaac/Plateau-Rooms.png), [terrain survey](../../test-isaac/Dust-Devils-42-Terrain.png), `trail.js` (`survey`, `field`, `rimDistance`) and `canyon.js` (`basin`, `mesa`).

### Room size controls to retain

- Keep **Game Tuning → Rooms → Size and routes**. Automatic uses the pacing profile. Custom chooses nominal room spans from 10 to 20 tiles in two-tile steps. Width and depth may differ.
- Apply the existing 75–150% room scale in one percentage point steps after choosing nominal dimensions. Preserve fractional canyon dimensions, the minimum span and separate boss sizing rules. The current [GDS preset](../assets/gds/preset.json) selects 14–18 nominal tiles and 110% scale.
- Keep typed edits pending until **Apply & rebuild floor**. Rebuild in the running game and retain the settings through retry, Save/Open and `--overrides`.

[Rimrock startup and retry checks](reports/dust-devils/rimrock/README.md#fresh-experiment-and-resume) passed on Windows and Linux. A fresh campaign loads the requested experiment. A resumed campaign keeps the settings applied at its last save. Use a fresh save path to try a different preset from the command line.

### First visual check · sampled wall and cap positions passed, extra edge closure and visual review open

**16 December · [Dry ground integration](reports/dust-devils/projection/README.md).** The native renderer now draws the first shelf as the original triangle fan over sand at −0.05. Five direct comparisons of the raw shelf triangles passed, along with all 23 positive vertex sets and 19 ordered wall streams. The two-sample desktop comparison improved in every view. See the [three comparisons](reports/dust-devils/projection/compare.html). The coverage and colour differences above remain open.

**16 December · [Ground contact correction](reports/dust-devils/ground-contact/README.md).** The desktop check below used a fitted ground plane. The pinned game uses a box with its top at −0.05. Before the dry ground integration, Roughshod showed less stone at the base in every measured dry view. Use `--source-ground` for direct comparison and keep the plane as a separate control.

**16 December · [Desktop GPU check](reports/dust-devils/rimrock/README.md).** The earlier reference used SwiftShader. Dust Devils requests two samples. SwiftShader grants four while desktop Chrome grants two on the review GPU. Rimrock uses the actual source request and resolves the count granted by the driver. With fitted sand in desktop Chrome, the number of pixels with unequal coverage fell from 42,322 to 101. Colour error fell in all 42 views on both platforms. Against SwiftShader the number rose from 23,004 to 42,794. The [comparison](reports/dust-devils/rimrock/compare.html) preserves both references. Keep the existing sealed plateau edges for the playtest. Visual acceptance remains open.

**16 December · [Cliff outline check](reports/dust-devils/contour/README.md).** The Windows and Linux captures agree on the number of rock samples in every pixel. Against the fitted browser reference, 23,004 pixels have a different count across 42 views. No pixel changed from fully covered to fully uncovered or vice versa. The five dry basin views with the original Dust Devils triangles still differ, so retain the closed Roughshod floor. [Compare the normal and isolated views](reports/dust-devils/contour/compare.html). This check leaves the Relief game unchanged.

**16 December · Relief.** [The browser framebuffer](reports/dust-devils/relief/driver.txt) has four samples per pixel on the reference system. The Original canyon view now matches that count on both desktops. [The 42-view comparison](reports/dust-devils/relief/README.md) shows that the mean absolute colour error at sharp interior edges fell from 2.388 to 0.745 on Windows and 2.667 to 1.264 on Linux, out of 255. The geometry and all silhouette masks are unchanged. The one-pixel band across the sand boundary improved in 41 Windows and 35 Linux views. The remaining views have higher error. [Compare the screenshots](reports/dust-devils/relief/compare.html#mouth-110).

**16 December · Prism.** [The render test](reports/dust-devils/prism/README.md) verifies that the Original style decodes each colour sample before averaging it. The [Linux](reports/dust-devils/prism/linux-cliffs.md) and [Windows](reports/dust-devils/prism/win-cliffs.md) measurements retain exact positive-height vertex sets on 23 dry surveys and all [840 cap faces](reports/dust-devils/prism/caps.tsv) in order. Relative to Wick, error on high-contrast rock edges fell from 2.85 to 2.67 on Linux and 2.60 to 2.39 on Windows. The extra rim faces, residual lighting errors and small silhouette differences remain. [Compare the four junction sizes](reports/dust-devils/prism/compare.html#mouth-75).

[Cornice](reports/dust-devils/cornice/compare.html) uses the source top faces plus an outer strip. Across 24 angles the strip closes [seven rim gaps on Windows](reports/dust-devils/cornice/win-rim.tsv) and [five on Linux](reports/dust-devils/cornice/linux-rim.tsv). The same one-pixel notch touches the background at the open base on both platforms. This test isolates the west plateau on seed 42. The [Windows](reports/dust-devils/cornice/win-cliffs.md) and [Linux](reports/dust-devils/cornice/linux-cliffs.md) comparisons cover 23 surveys and 42 matched cameras each. The 42 silhouettes did not change from Pocket. All 112 [interior mask differences](reports/dust-devils/cornice/outline.tsv) per desktop are on the Roughshod side, where the source has background within 0.041 pixels of an upper edge. The largest mean absolute colour difference within the rock was 0.432 levels out of 255.

[Shale](reports/dust-devils/shale/README.md) compares 42 dry views on 23 layouts, including the three [wall failures](reports/dust-devils/strata/compare.html) missed by the earlier set. The sampled vertex positions and ordered wall entries match exactly. The earlier [Shale cap](reports/dust-devils/shale/caps.tsv) split the original top triangles at the shared boundary. Keep the [Bedrock checks](reports/dust-devils/bedrock/README.md#terrain-coverage) for shared edges on dry shelves and both Roughshod river types. Check the actual shapes, light and silhouette in play.

Use two connected rooms of unequal size. Fit the Dust Devils clearings to the chosen dimensions and generate the surrounding cliffs as one continuous surface. Keep the rock layer proportions consistent as the rooms change size. Build each plateau wall and cap from the same rim so the two surfaces share their edge.

Compare the junction at 75%, 110% and 150%, then change 110% to 111% to check fine control. Inspect the joins from several angles and walk both ways. Look for cracks, abrupt changes in width, visible seams at the entrance, collision snags and unintended shortcuts. Check that the encounter activates and clears once. Review this junction before expanding to a whole floor.

This decision covers the terrain at a passage mouth. Decision 3 covers the route network, connection length and transitions between encounters. Decision 4 covers playable upper levels.

## 2. Ground surface, vegetation and environmental details

The [Sunrise dark ground archive](reports/dust-devils/sunrise/DARK_GROUND.md) preserves the earlier red-brown sand, its playable build, comparison images and a tested source patch. The current daylight colour stays selected.

**Scenery shadows, 16 December.** [Mesquite](reports/dust-devils/mesquite/README.md) attaches one soft ground shadow to each accepted low shrub, four-rock cluster, grass tuft and cactus. It also shades wagons and elevated cover. No shadow remains when a root is excluded. In [22 controlled views](reports/dust-devils/mesquite/views.tsv) the error in the shadow contribution fell from 6.00 to 3.44 out of 255. The earlier palette and wheel marks remain. Final brightness and visibility differ.

**Daylight colour, 15 December.** [The material check](reports/dust-devils/ochre/README.md#what-the-tests-prove) compares Roughshod's ground swatch, soil texture and wagon wear in the two lighting paths. An inversion of the [reference earth response](reports/dust-devils/ochre/earth.json) recovers the original full-sun colour within one level in all 17 styles with detail on and off at the starting climate. Review the [interior river](reports/dust-devils/ochre/ford.png), [boundary river](reports/dust-devils/ochre/shore-falls.png) and [entrance fire](reports/dust-devils/ochre/camp.png) with shadows and the lens active.

The [cart and cargo comparison](reports/dust-devils/beacon/compare.html#cart) shows the fitted Synty cart, its load, lantern and four barrels in the original lookout arrangement. The entrance ring uses the normal fireplace hit rules. The [burned-out ring](reports/dust-devils/felt/win-camp.webp) remains visible after the flame goes out. The earlier Beacon build had a cosmetic camp. [Fire contact checks](reports/dust-devils/beacon/README.md#fire-contact) cover both player damage and the exceptions for monsters.

| Detail | Selected approach |
| --- | --- |
| Ground texture and colour | Keep Roughshod's ground surface and palette beneath the Dust Devils cliffs. |
| Vegetation | Use existing Synty models wherever possible. Match Dust Devils' placement, clustering and density. |
| Rocks and debris | Use existing Synty models wherever possible. Match how Dust Devils groups and scatters them, especially along canyon edges. |
| Wagon tracks and trails | Keep Roughshod's worn trails and wheel tracks. Room connectivity is covered in decision 3. |
| Environmental props | Follow Dust Devils' approach to composing small scenes. Build each scene entirely from existing Synty assets wherever possible. |

Group related objects around a small event that players can read at a glance. For example, place a tipped crate beside a stopped wagon and scatter its cargo near the opening. At a campsite, arrange firewood and a lantern around the fire. Use Dust Devils' `landmark` and `campsite` scenes as composition references. Collision, destructible cover, shop interactions and rewards are separate gameplay decisions.

For visual comparison, use the [Dust Devils canyon pass](../../test-isaac/Canyon-pass.png) and [Roughshod ground and tracks](reports/trailer-shooting/zoom-100.png). Compare how much space the plants occupy and where the gaps fall. Different model sizes can make the same number of plants look much denser.

**Entrance camp, 14 December.** The [source scene](reports/dust-devils/camp/README.md#source-and-placement) and both seed 42 entrances use the same local offset. The ring and woodpile remain Synty assets. Smaller or obstructed sites can use the existing placement search. In this historical build the fire was cosmetic. The current entrance ring deals contact damage. The [game tests](reports/dust-devils/camp/README.md#gameplay-checks) walked both directions under the bridge and through the ring. Room roles, damage, gameplay fireplaces and collisions remain unchanged.

**Vegetation and room sizes, 14 December.** [The population study](reports/dust-devils/plants/README.md#coverage) compares 16 original Dust Devils starts with the fixed crossing and nine-room floor at three sizes. The source sampling window now stays around the start as the clearing grows. Larger rooms extend the sampling area separately. The [22 controlled views](reports/dust-devils/plants/coverage.csv) include camps and underpasses, with matched camera, terrain and random draws. On the nine-room floor the tracks exclude three shrubs in the passage. Its vegetation covers 79.7% of the reference area. [The small room](reports/dust-devils/plants/resize-75-roughshod.png) leaves the cart across the road, partly outside the frame when standing at the fire. The player reached the fire at all three sizes. The Synty silhouettes, distribution near the ring and smaller composition still need visual approval.

## 3. Room shapes, layout and connections

| Feature | Selected approach |
| --- | --- |
| Irregular room outlines | Dust Devils |
| Room dimensions | Roughshod, configurable as described in decision 1 |
| Number of rooms per floor | Roughshod, configurable |
| Branching paths and loops | Dust Devils |
| Winding connections between rooms | Dust Devils |
| Connection length | Dust Devils |
| Seamless movement between rooms | Dust Devils |
| Combat lockdown and room clearing | Roughshod |
| Secret rooms and special rooms | Roughshod |

Use Dust Devils' `trail.js` (`plan` and `survey`) and the [seed 42 map](../../test-isaac/Dust-Devils-42-Map.png) as references for the spacing, bends and length of connections. Lay Roughshod's worn ground and wagon tracks along those paths. When comparing different room sizes, check the distance the player actually walks between clearing edges.

The [road comparison](reports/dust-devils/routes/README.md#road-lengths) runs the original growth and survey functions against the main game. It separates the source gap between room edges from the distance along a collision-checked walk. Seven layout sizes at four settings passed the sampled checks. Roughshod still reserves its own special rooms and retries proposals without a loop.

Movement through an open connection should feel continuous. Keep Roughshod's rules for when a room seals, how it clears and which rewards have already been collected.

## 4. Elevation, stairs and bridges

Keep the original Roughshod boundary and interior river algorithms on the generated floor. Do not move rooms or change trails to fit a landmark. The water mesh and movement tests use the same carved triangles, native water level and maximum wading depth. Keep the Dust Devils spillway and footbridge on both courses, separate from the elevated trestle. Preserve accessible stair approaches, combat gates, key payments and discovery. Check the [rendered map, actual walks and native river samples](reports/dust-devils/bend/README.md) whenever changing terrain or navigation.

| Feature | Selected approach |
| --- | --- |
| Elevated combat rooms | Dust Devils 1:1, with each upper room acting as its own encounter |
| Plateau heights and shapes | Dust Devils |
| Stairs and ascent | Dust Devils |
| Bridges connecting plateaus | Dust Devils |
| Walkable roads underneath bridges | Dust Devils |
| One-way downhill descents | Dust Devils |
| Bridge and staircase models | Existing Synty assets wherever possible |
| Combat and rewards on elevated platforms | Roughshod |

### Crossing check · tested on both desktop builds, visual review open

[Eddy](reports/dust-devils/eddy/README.md) keeps the boundary cliffs above the waterline in sandstone as the channel bends. The regression checks raised and low faces independently, with the original 78 seam surveys, wading, bridge and navigation tests. Both courses retain their Roughshod beds and movement profiles and the fitted Dust Devils waterfall, bridge and foam. Inspect [the view from behind the waterfall](reports/dust-devils/eddy/compare.html) and both banks in motion.

[Footwork](reports/dust-devils/footwork/compare.html) uses the fitted plank and bolt positions, raised arrow faces and the original upper-layer rule from Dust Devils. At 121 centre positions each, player and pursuer overlap fell below 0.000001 world units. The separate movement test measured up to 0.000366449 units of overlap. Both [Windows](reports/dust-devils/footwork/win-contact.txt) and [Linux](reports/dust-devils/footwork/linux-contact.txt) passed the 0.001 limit. The earlier test sampled uphill when a ray fell through a chute seam. A repeat with the earlier Linux renderer and the corrected lateral ray confirmed the original maxima.

[Watershed](reports/dust-devils/watershed/README.md) keeps the native bed underneath the sandstone where the spillway faces the end of the channel. The [render checks](reports/dust-devils/watershed/frames.txt) found no exposed deep water among 15,732 samples at 17 covered ends per platform. Three shallow bank samples remained visible. Three other layouts keep water open beside another clearing. Check the join at the back and the sides in [four rotated views](reports/dust-devils/watershed/compare.html). The source uses a straight channel. The placement and shape of Roughshod’s two rivers remain distinct.

[Sole](reports/dust-devils/sole/README.md) measures individual treads against the rendered player. The worst measured overlap on the stairs fell from 0.125 to below 0.000001 world units. The peak change in vertical correction rose from 0.283 to 0.285 units per tick. The continuous collision ramp, coordinates and clip timing matched Thread on the measured routes. The two rotated-camera sequences in the [viewer](reports/dust-devils/sole/compare.html) show what the handrails cover.

[Boardwalk](reports/dust-devils/boardwalk/README.md) follows the material ownership in Dust Devils `buildTrestle` and `fadeTrestle` at the source camera angle. Only the raised span uses the 19% opacity rule. The two sides of each incline are drawn separately so Roughshod’s rotated camera can fade an obstructing rail while leaving the surface visible. The 5,172 landing samples match Switchback exactly on both platforms. This resolves the recorded transparency defect. The remaining small boot overlap is a separate issue.

[Switchback](reports/dust-devils/switchback/README.md) adds both diagonal dodge directions at both ends of all four stairs. The drawn rig turns and tucks in beside a post. The lower landing continues to support a trailing leg around the corner. A separate pose test passes beside the last board on sand. The collision ramp and gameplay positions stay unchanged. These checks cover 2,272 diagonal poses, 2,900 centreline poses and 104 passes on flat ground. Vertex checks can miss intersections between edges.

[Foothold](reports/dust-devils/foothold/README.md) reduces the sudden rise and drop during a dodge. Peak lift while sliding fell from 0.626 to 0.518 units. The worst active overlap on entry increased from 0.108 to 0.120 and on exit fell from 0.107 to 0.103. The original 40 paths cover the centreline. In [32 additional diagonal runs](reports/dust-devils/foothold/diagonal.tsv) the correct landing was reached every time. In that build the trailing boot could enter the last board by 0.262 when the centre moved past the side. The rail check detected intersections in 112 of 2,272 poses.

[Footfall](reports/dust-devils/footfall/README.md) measured 2,900 poses on all four stairs in both directions. The original Dust Devils elevation function matched the collision ramp to within 0.000000477 world units. The renderer now tilts Roughshod’s moving dodge partway into the slope. The deepest [active slide overlap](reports/dust-devils/footfall/comparison.txt) fell from 0.290 to 0.108 units. A running boot can still enter the edge of a board by 0.125. The 24 running crops on Linux matched the preceding build exactly.

The [riverbank check](reports/dust-devils/bedrock/compare.html#ford) covers four views at each of 32 points along both bridges. It tests the land beneath the water separately so that the surface animation cannot hide a gap. The linear bank subdivisions apply to the terrain and water renderers. The simulation retains its original river contact planes.

The [movement check](reports/dust-devils/stride/README.md#measurements) adds 28 crossings with real simulation inputs to the fixed-speed survey. It exposed a heavy first step and a loss of the support height during a standing dodge. After the correction the largest running change in render offset was 0.045677 world units per tick. The [60 matched frames](reports/dust-devils/stride/pixels.txt) retain identical positions and dodge clocks. The underlying slide animation still changes pose abruptly.

The earlier foot-placement check covered the upper trestle, stairs and chute. It missed the river bridges, where the plank tops are 0.123 world units above the collision plane. The [river check](reports/dust-devils/planks/README.md#measurements) now casts rays from the actual animated boots against all 21 fitted planks on both types of river. It checks landings independently of on-deck contact, plus ground and airborne rig height and camera/shadow bounds. The correction only affects rendering.

In Beacon, [inspect the two bridgeheads, tower, cart and stone arch](reports/dust-devils/beacon/compare.html#west). The comparison includes the original source layout and the earlier Roughshod build. Windows choices 1–5 in **Play Heights.cmd** open the same places with the current encounter cleared. Use the main expedition for the live fights.

In Timber, compare [the bridge](reports/dust-devils/trestle/compare.html#hero-deck) with [the road underneath](reports/dust-devils/trestle/compare.html#hero-road). The board tops followed the walking surface within 0.01 world units across three seeds. The Synty fasteners have a different silhouette. Check the lamps, the boot contact and the transition between the two levels in motion.

Use the [Dust Devils seed 42 crossing](../../test-isaac/Plateau-Rooms.png) as the reference. The numbers below are labels on that map.

- Walk between rooms 3 and 1 under the bridge in both directions. Neither upper encounter should activate.
- Climb from 3 to 20, cross the bridge to 21, then return by the same route. The deck and the road below must remain independently walkable where they overlap.
- Descend from 21 to 1. The chute only works downhill. The longer route from 1 through 3 and 20 still reaches 21.
- Clear an upper encounter, collect its reward, save upstairs and reload. Descend and revisit to verify that the room stays cleared and the reward pays only once.

## 5. Camera, lighting and atmosphere

| Feature | Selected approach |
| --- | --- |
| Camera projection | Dust Devils orthographic view |
| Default camera angle | Dust Devils, looking down at 43° from a 45° diagonal |
| Smooth camera following | Dust Devils, including the slight lead in the direction of movement and smooth height changes |
| Adjustable zoom and rotation | Roughshod controls and saved default zoom |
| Lighting and colour grading | Dust Devils |
| Shadows | Roughshod |
| Atmospheric haze | Dust Devils |
| Dust particles | Dust Devils |
| Sandstorms | Roughshod |
| Foreground obstacle fading | Dust Devils, including fading the bridge when it obscures the player below |

Use the [Dust Devils canyon pass](../../test-isaac/Canyon-pass.png) for the visual comparison. The camera defaults and follow behaviour are in `main.js` at `ffc1a9f`. The chosen lighting and grading apply over Roughshod's ground texture and base colour from decision 2.

### Camera check · eight matched views, visual review open

**Bridge and camp, 15 December.** [Lamplight](reports/dust-devils/lamplight/compare.html) repeats 44 matched measurements on Watershed. Only the outlaw on the bridge deck changed from brighter than the surroundings in Dust Devils to darker in Roughshod. The [camp control](reports/dust-devils/lamplight/compare.html#coat-middle) switches the point light on and off at the same pose. The difference in the two backgrounds persists. Keep the existing lighting while reviewing the silhouettes in motion.

**Ground and props, 15 December.** [The controlled comparison](reports/dust-devils/sunrise/lighting.tsv) measures the main game’s terrain, instanced scenery and individual prop shaders against the Dust Devils earth material. Across 14,000 facets per material the largest interior error before grading is one level per channel on each desktop. The final image still depends on the native ground palette, shadows, fog, animation and lens. Check the [low road and scrub](reports/dust-devils/sunrise/compare.html) together.

**Material and grading check, 14 December.** [The controlled test](reports/dust-devils/lighting/README.md#isolating-light-from-the-art) runs the actual source character paint, climate and lens against the main game's actor shader and lens. At 14,000 identical facets per desktop, the largest difference before grading was 1/255. After grading the largest difference was 7/255 inside the facets and 22/255 including their edges. This test isolates light and fog from clothing, occlusion and additional fires. Full-scene contrast remains open.

**Firelight check, 14 December.** [Source and native measurements](reports/dust-devils/camp/README.md#image-checks) matched all 782,336 transform, halo and light values. Isolated bright-pixel overlap measured 96.94–99.09% across both desktops. Halo edges and the response of Roughshod’s materials still differ. The full views retain the configured room dimensions and ground.

**Atmosphere check, 14 December.** The [source loop](../scripts/canyon-dust-reference.mjs) and [native implementation](../src/core/CanyonDust.hpp) agreed on 6,882,960 coordinates per desktop, including 1,349 wraps. Both use the new horizontal coordinate in the sine step, then reset past the boundary. The 140 particles move while paused and freeze in the atlas. A dedicated random stream supplies repeatable initial draws. Clouds are carried in canyon saves, independently of simulation and presets. The [original comparison](reports/dust-devils/dust/README.md#image-comparison) used two native samples. [Four coverage samples per dust sprite](reports/dust-devils/air/README.md) now give at most 0.0223 pixels of centre error and 1.77% absolute intensity error on eight SwiftShader views. The alternate llvmpipe reference samples the texture half a pixel off-centre. It fails the same thresholds in all eight views. Check the effect in play with the separate Roughshod storm on and off.

Walk up the stairs, cross the deck and follow the road underneath. Check that the player stays visible and keeps the same apparent size at a fixed zoom. Rotate and zoom at both heights, then verify that mouse targeting still selects the intended surface. Compare ambient dust with a separately enabled Roughshod sandstorm.

## 6. Character models and animations

| Feature | Selected approach |
| --- | --- |
| Player model | Roughshod / Synty |
| Enemy models | Roughshod / Synty |
| Animal models | Roughshod / Synty |
| Boss models | Roughshod / Synty |
| Walking and running animations | Roughshod |
| Shooting and aiming animations | Roughshod |
| Dodge and death animations | Roughshod |
| Character proportions | Roughshod |
| Character size relative to surroundings | Dust Devils |
| Character visibility and contrast | Dust Devils |

**16 December · [Outfit contrast](reports/dust-devils/duster/README.md).** The two regular Synty pursuers retain their meshes, heights and animation. [Windows](reports/dust-devils/duster/win.txt) and [Linux](reports/dust-devils/duster/linux.txt) now match the brightness order of the fitted reference on the east landing, at the chute and under the lantern. The full set includes 92 camera samples plus ten repeated with the campfire out. Identical pose masks and unchanged hit, champion and poison controls passed. Outline contrast, background and mid-body differences remain. [Compare nine views](reports/dust-devils/duster/people-review.png).

**16 December · Outlaws on the expedition floor.** [Spurs](reports/dust-devils/spurs/compare.html) applies the original fabric, trim and scarf colours to the first Synty outlaw. The second keeps the earlier outfit. The new test repeats eight stair poses and another 34 bridge, lantern and road views on seed 42. The Dust Devils generator also runs with the expedition’s room sizes and roads. All eight stair poses agree on which is brighter, the actor or the surroundings, when the terrain inputs match. That was true before and after the clothing change. The original, wider road still gives different results for three stair poses. [Measurements and limitations](reports/dust-devils/spurs/README.md).

**16 December · Western outlaws.** The two Synty rigs have separate hat materials. [Felt](reports/dust-devils/felt/README.md) applies the existing pale colour to the second one. Compare [the landing](reports/dust-devils/felt/compare.html#east-end) and [the ascent](reports/dust-devils/felt/compare.html#ascent). Body brightness is now closer to the source in all eight changed bridge and stair poses on both desktops. The contrast with the local background is worse on three of the four changed stair poses. Check the different stair surroundings and shadows before making another character material change.

**Character check after the lens change, 16 December.** The same 37 of 42 views retain the source brightness order. Across all 42 the mean absolute error in surrounding brightness minus body brightness went from 10.501 to 10.891 on [Linux](reports/dust-devils/prism/linux-poses.tsv) and 10.281 to 10.675 on [Windows](reports/dust-devils/prism/win-poses.tsv). The [five exceptions](reports/dust-devils/prism/compare.html#coat-lamp) need review against the character materials and surrounding scene.

**Crossing lamps, 16 December.** [Wick](reports/dust-devils/wick/README.md) keeps the Synty lanterns and uses the original glass emission, housing colour and 19% deck fade. [Matched captures](reports/dust-devils/wick/frames.tsv) show smaller error at the fixtures on both platforms. All 42 character masks stayed identical to Parchment on each desktop. The background and body brightness order agrees with Dust Devils in 37 of 42 views. The [sixth walking pose](reports/dust-devils/wick/compare.html#pass-5), east landing and bee moved slightly farther from the source. Contrast and readability in motion remain open.

**Contact shadows, 16 December.** The Original canyon view uses the scaled plane, falloff, tint and opacity from Dust Devils `main.js` at `ffc1a9f`. The supplementary layer tests against scene depth and leaves the existing sun shadows intact. [Actor measurements](reports/dust-devils/calico/contacts.tsv) compare the same poses with and without the layer. The isolated shadow error fell from 3.62 to 0.67 levels. The whole-body contrast error increased from 11.70 to 15.65 on Linux and from 11.42 to 15.25 on Windows. The [bee beside the lantern](reports/dust-devils/calico/compare.html#bee-lamp) remains the weakest shadow match. Check the [wagon track](reports/dust-devils/calico/compare.html#idle-0) in motion.

**Jacket visibility, 15 December.** [Denim](reports/dust-devils/denim/README.md) replaces Brim’s 1.60 light multiplier with the source character response and applies the original fabric colour to the existing Western jacket. Eight headings at the west stair, five positions beside the fire and eight route cameras show lower average body brightness error. The [colour comparison](reports/dust-devils/denim/compare.html) also shows the differences in trim, silhouettes and local edge contrast. The Linux player silhouettes, hurt and death frames, and recorded game states stayed unchanged in the measured checks.

**West stair and player materials, 15 December.** [Brim](reports/dust-devils/brim/README.md) keeps the Synty hat and uses five paints from `frontier.js` on its existing 116 faces. A separate response for the remaining Western material lowers average body brightness error from 3.31 to 2.50 on Linux and 2.57 on Windows. Across eight directions the trim alone improves the upper edge comparison against the matched cliff and worsens the whole-body contrast comparison. Check the [turns](reports/dust-devils/brim/compare.html#turn-0) in motion, especially the direction facing the rail. The player still differs from the original in coverage, posture and colour. Visual approval is pending.

**Enemy contact on stairs, 15 December.** [The Footholds comparison](reports/dust-devils/footholds/compare.html) varies the source walk phase independently of the heading on the west stair. Across four flights the new Synty knee adjustment reduced overlaps beyond 0.001 from 1,742 to zero over 2,336 sampled poses per desktop. The 288 switches between actors sharing a mesh restored each pose and its height. The change is confined to the humanoid renderer. The [player controls](reports/dust-devils/footholds/player.txt) cover 5,172 unchanged Linux samples and 78 matched centre windows.

**Synty stair motion, 15 December.** [The player](reports/dust-devils/sole/README.md) retains the original clip and applies a leg adjustment after mixing on stairs. Across 243,084 bone measurements per platform, the largest length change was under 0.000002. Inspect the knees, boots and rail visibility in motion. The extra pose work on affected frames has yet to be profiled.

**Visibility after correcting the soil, 15 December.** [The latest measurements](reports/dust-devils/ochre/summary.txt) repeat all 186 enemy views. Across the 16 separate coat and bee samples the average absolute contrast error fell from 27.00 to 12.80 on Linux and 12.45 on Windows. The [player in scrub](reports/dust-devils/ochre/compare.html#scrub) is close to the source. The [low road](reports/dust-devils/ochre/compare.html#road) moved farther away. Compare the body and its surroundings separately before adjusting either. The bumblebee at the camp is close in body brightness while the ground differs. The honeybee shows the opposite pattern.

**Visibility after the lighting change, 15 December.** The earlier 173 of 186 Linux views and 172 of 186 Windows views within three levels of the source describe the earlier lighting. [Sunrise measurements](reports/dust-devils/sunrise/contrast.tsv) show weaker separation in the scrub and a reversal of contrast on the track. The low road moved closer to the reference. Recheck the outlaw, bee and player over Roughshod soil in motion and repeat the broader set before accepting visibility.

**Pursuer visibility, 15 December.** The [new measurements](reports/dust-devils/silhouette/README.md) include eight locations, five distances from a campfire and sixteen poses. The hat uses the Dust Devils head pigment on the existing Synty felt. The mean absolute error in local contrast fell from 15.77 to 9.85 on Linux and 9.51 on Windows across all 29 views. Across the original eight locations alone the error rose from 9.30 to 10.82 and 10.61. The [lantern comparison](reports/dust-devils/silhouette/compare.html#coat-lamp) now matches the faded state of the bridge. The [entrance road](reports/dust-devils/silhouette/compare.html#coat-camp) has the largest remaining difference. Check both pursuers in motion before accepting the change.

**Timber visibility, 14 December.** [The same two models at eight locations each](reports/dust-devils/trestle/compare.html#coat-lamp) separate clothing brightness from the local ground and lighting. The neutral outlaw received one material correction. The bee kept its previous exposure. The lamp glow now blends before the lens in linear colour. The [bridge coordinates](reports/dust-devils/trestle/compare.html#bee-camp) put only the Dust Devils ranged cowboy within the light. The [fire-relative comparison](reports/dust-devils/firelight/compare.html#bee-near) brings the Roughshod bee’s contrast within 0.23 points of that role on both desktops. The [outlaw 3.25 units from the fire](reports/dust-devils/firelight/compare.html#coat-middle) still differs by about 24 points against the local background.

**Earlier Ridge visibility review, 14 December.** The [comparison page](reports/dust-devils/lighting/compare.html) sorts by the largest local contrast differences. It records both character and background brightness. The [player on the stair](reports/dust-devils/lighting/compare.html#camera-stairs) reads darker against a darker surface than in the source. The [enemy on the deck](reports/dust-devils/lighting/compare.html#actors-deck) reads darker against a brighter surface. Keep their remaining differences separate from the controlled material results. Check both in motion. Projected area is still an approximation for unlike animal shapes.

**Pack attribution.** The human characters and Western scenery use Synty. Roughshod’s [existing animated animal catalog](../assets/animals/README.md) comes from Polyperfect. This includes the bees, spiders, boar and buffalo. Use Synty first. The Western, Town and Frontier sources here have no matching rigged animals for these roles. The animal choices are a disclosed adaptation for review.

Keep Roughshod's skeletal animation and blending, including the upper-body firing pose while moving. Use the [Dust Devils canyon pass](../../test-isaac/Canyon-pass.png) to judge character height relative to crates, rocks and paths. Keep each model's proportions intact when adjusting its visual scale. Gameplay collision and hit detection are separate decisions.

### Character check · player, enemy and stair samples measured, visual review open

[Kindling](reports/dust-devils/kindling/README.md) compares five matched views of the faded deck plus ten new walking poses. At [pose six](reports/dust-devils/kindling/compare.html#pass-5), hiding the reference shrub changes contrast from −3.24 to +2.80. This explains roughly half the difference there. Removing the shrub worsens the match while stationary and at the preceding pose. Keep the existing clothing and plant choices until a more general difference is established.

In [Wheels, wings and carriers](reports/dust-devils/riders/compare.html), compare the ore load with the smaller wheels after it breaks. Check that the wing motion in `diveview` and the opening stones in `unfurl` remain visible during a fight.

In the [leap and throw gallery](reports/dust-devils/leaps/compare.html), compare the raised arm and the empty hand after release. Follow the two rabbits from the high leap to landing. Check the longer legs of the spider and whether the russet buffalo reads as the heavier charger. The orange coat and pale rabbit have controlled views only. Visual acceptance remains open.

For the [split and armor comparison](reports/dust-devils/shells/compare.html), try `mask`, `parting` and `crank`. Keep helpers off and turn the camera to check whether the lid color stays readable. The coat and mask together match the source pursuer’s standing height. The empty coat keeps the original character scale. The spider and six armored variants use area over eight directions. The gallery uses controlled views for the heavy stamp and rolling iron hatch. Additional games captured the [stamp](reports/dust-devils/shells/stamp.png) and [rolling hatch](reports/dust-devils/shells/wheels.png) in combat. [Measurements and limitations](reports/dust-devils/shells/README.md#visual-checks) include the white flash and violet eagle correction.

In the [ranged enemy comparison](reports/dust-devils/quills/compare.html), follow `rise` through `below` to check the ground and shadow when the meerkat dives. Compare both cart ends in `double`. Check the eagle over the bones with helpers off first. The upright meerkat matches the reference standing height. The eagles and carts use area over eight directions. [Measurements and limitations](reports/dust-devils/quills/README.md#visual-checks) include the white damage flash before a homing shot.

For the [cacti and nests](reports/dust-devils/growths/compare.html), compare `rattle` with `open` while helpers are off. Only one leads to a birth. Check the idle cactus against the dark trail and watch where the walking cactus meets the insect's back. All six models use the ranged reference's average projected area over eight directions. Their heights and shapes differ.

For the [stone hazards](reports/dust-devils/wheels/README.md), check the three close tips in `fan`, the change of direction in `axes` and the jump against the distant sandstone in `quake`. Use helpers off first. Compare the same warnings with the guides on. The source supplies a ranged actor for measuring size and contrast. The gameplay and models are Roughshod’s.

For the guards, compare the plate and exposed ore while turning. At the split, look for the separate hopping stone and the armoured coat left behind. The [nine new fights](reports/dust-devils/iron/README.md#play-a-fight) include both events and three bird colours. The reflecting guard and the paired shooter have controlled views only in that gallery.

At the default camera angle and zoom, compare the player's silhouette against sunlit sand, a shaded cliff and dense vegetation. Check that the player and enemies remain easy to distinguish while moving and firing. Watch the feet on stairs and the bridge deck for floating or sinking.

**Signal callers, returning carts and stone spiders.** The [new gallery](reports/dust-devils/lanterns/compare.html) compares the model changes in motion at recorded combat ticks. The [measurements](reports/dust-devils/lanterns/README.md#size-and-readability) use the Dust Devils ranged or pursuer role. The callers and cart match the ranged height but have different projected widths. For the animals, the reference is the average silhouette area at eight directions. Test the cart in shadow, the floating spider and the five new windups with helpers off. A bouncing rock now receives a projectile at its rendered elevation again, subject to the existing high-bounce immunity.

## 7. Movement, shooting and combat

| Feature | Selected approach |
| --- | --- |
| WASD movement | Roughshod |
| Click-to-move | Roughshod |
| Movement speed and responsiveness | Roughshod, including immediate stopping |
| Universal dodge | Roughshod |
| Eight-direction shooting | Roughshod |
| Automatic shooting | Keep disabled |
| Bullet speed, range and damage | Roughshod |
| Bullet appearance | Roughshod |
| Player firing sound | Dust Devils. This is the only audio change. |
| Shooting between elevations | Option C. Allow both directions within the same active encounter only. |
| Movement across stairs and bridges | Dust Devils |
| Sliding along obstacles | Dust Devils |
| Health, damage and immunity | Roughshod |
| Dynamite mechanics | Roughshod |
| Combat lockdown | Roughshod |

### Encounter check · movement, slope exchange and reference audio tested, human review open

At the west stair and deck, move diagonally into the edge and then follow it. Try clicking next to a barrel on an upper lookout, then turn and walk away from a collected upgrade. The [movement check](reports/dust-devils/motion/README.md) includes the old floor-two pedestal snag, a Sun Temple destination beside cover and the original source slide around the three lookouts.

Within one active encounter, check that the player and enemies can exchange shots up and down an unobstructed slope. Solid terrain still blocks shots. Keep Roughshod's manual eight-direction aim and existing range and damage rules.

At the [seed 42 crossing](../../test-isaac/Plateau-Rooms.png), the road below and the upper rooms belong to separate encounters. A shot from the road must leave the upper groups asleep and unharmed. The same restriction applies from above. Being visible across a height difference does not make a separate encounter a valid target.

Compare the player firing cue with `main.js` in Dust Devils at `ffc1a9f`. Keep Roughshod's bullet visuals, impacts, enemy sounds, music and other audio.

## 8. Enemies and progression

| Feature | Selected approach |
| --- | --- |
| Enemy roster and behaviour | Roughshod |
| Enemy health and damage | Roughshod |
| Enemy movement speed | Roughshod |
| Enemy population and difficulty | Roughshod, configurable |
| Enemy placement on elevated terrain | Dust Devils |
| Enemy pursuit between rooms | Disabled. Enemies stay with their own encounter. |
| Bosses and boss mechanics | Roughshod |
| Health and pickups | Roughshod |
| Collectibles and upgrades | Roughshod |
| Shops, currency and economy | Roughshod |
| Room-clear rewards | Roughshod |
| Three-perk selection after encounters | Excluded |
| Floor progression | Roughshod |

Use Dust Devils as the reference for where enemies stand on upper terrain. Roughshod determines which enemies appear, how many spawn and how they fight. Each upper room follows the same encounter and reward rules as its ground-level counterpart.

### Population during a live rebuild

The [west plateau regression](reports/dust-devils/packing/README.md) places all eight enemies before choosing a return point. A failed population change leaves the original expedition and editor revision intact. On both platforms 4,403 authored positions across 259 seeds matched Dust Devils within 0.000008 world units. Very crowded rooms without a clear cell still fall back to walkable terrain.

### Expedition check · all five lengths tested with normal damage

[Gauntlet](reports/dust-devils/gauntlet/README.md) samples 150 entries on seeds 42, 2 and 15. No entry step dealt damage. After a quarter-second pause, at least two of eight walking directions and four dodge directions avoided damage for the first second in every sample. These checks cover reaction time and save consistency. Human difficulty review is still open.

[Seed 42](reports/dust-devils/expedition/README.md) uses the normal Roughshod expedition plan and the new terrain on every floor. The [stair combat review](reports/dust-devils/encounters/README.md) and [hidden mine review](reports/dust-devils/mines/README.md) cover the encounter boundaries and the artifact. The [record and replay test](reports/dust-devils/completion/README.md) covers all 84 public rooms and 49 encounters of this seed through the final campaign payment. Follow this route for manual acceptance.

Walk under an occupied bridge, then enter one upper room by the stairs. Verify that only its enemies engage and that they stay within the encounter. Clear the room and check the normal Roughshod reward rules. Revisit after a save and reload to check that no second reward or perk selection appears.

## 9. Map, exploration and navigation

**16 December · [Waypoint](reports/dust-devils/waypoint/README.md)** measures the original button boxes before and after route selection. Cleared and current markers follow their taller text line on compact screens. Drawing and pointer selection use the same ellipse. The 600 marker layouts per platform matched the measured browser boxes within 0.001 pixels. Glyphs, large-screen outlines and trail shadows still differ. The [route table](reports/dust-devils/waypoint/trails.tsv) keeps the historical circular mask alongside the measurement that excludes both selection rings.

| Feature | Selected approach |
| --- | --- |
| Quick minimap | Dust Devils 1:1, always visible during play in the upper right. Click to open the full map. |
| Full-screen terrain map | Dust Devils 1:1, drawn from the actual floor |
| Fog of war | Dust Devils |
| Room discovery | Dust Devils, reveal on entry before the encounter clears |
| Room markers and completion status | Dust Devils |
| Interactive destination selection | Dust Devils |
| Route visualization | Dust Devils |
| Automatic walking to explored rooms | Dust Devils |
| Travel restrictions during combat | Roughshod |
| Locked doors and key requirements | Roughshod |
| Hidden secret rooms | Roughshod, including the revealing artifact |
| Developer reveal of the entire map | Dust Devils, temporary and separate from discovery |
| Clean and numbered PNG map exports | Dust Devils, available in development |
| Map shortcut | M opens and closes the full map. Escape closes it. Move the developer rescue shortcut off M. |

**Full-map controls and walking.** [Quill](reports/dust-devils/quill/compare.html) keeps Roughshod’s lettering and samples each glyph inside the output pixel. The map and terrain buttons confirm which PNG was saved. The six [route tests](../tests/canyon_atlas_checks.hpp) set up cleared rooms on a separate copy of seed 42. Each walk must agree with the preview's ordered passages, finish in the selected room, stop and leave the clear count alone. The tests compare the visited rooms. Local detours around obstacles can differ from the painted line.

**Full-map previews.** [Inkwell](reports/dust-devils/inkwell/compare.html) checks the source gradient above the route but below the pins. [Measurements](reports/dust-devils/inkwell/routes.tsv) cover the previously missed shaded region and the central routes separately. [Stencil](reports/dust-devils/stencil/README.md) uses the source SVG dimensions, dash lengths and CSS sizing. The native renderer now measures partial pixel coverage along each stroke before drawing its shadow. The [paired views](reports/dust-devils/stencil/compare.html) compare the previous build, the new one and Dust Devils. Stroke edges and shadows still differ. The minimap and map export retain separate drawing paths.

### Quick minimap

**Preserve the Dust Devils visual style 1:1.** Use the [minimap in the canyon pass](../../test-isaac/Canyon-pass.png), `#map` in `index.html` and `mapView()` in `main.js` at `ffc1a9f` as the visual reference. The diagram floats directly over the scenery with a transparent background and a subtle dark shadow. Keep it free of panels, borders, labels and enemy dots.

- Match the original upper-right placement and square footprint. Use 11% of the viewport width, clamped to 77–155 logical pixels, with a 3% right margin and a top offset of 3.5% of the viewport height plus 47 logical pixels.
- Keep the isometric projection and fit the diagram to the discovered area as it grows. Draw curved sand-coloured trails (`#FFE2AD`) with the original 3-on, 2-off dash pattern and thin dark outlines (`#45251B`) around the room markers.
- Show trails from visited rooms to their immediate neighbours. Further paths stay hidden. The [full terrain map](../../test-isaac/Dust-Devils-42-Map.png) keeps unexplored terrain under fog.

Use circles for ground rooms and triangles for elevated rooms. Highlight the current room in gold (`#FFCD55`) and enlarge its circle. Use teal (`#49EADA`) for cleared rooms, red (`#FF4A26`) for the uncleared boss and cream for other rooms. Show the bridge symbol when the player reaches either road approach. It stays gold until both upper rooms are clear, then turns teal.

Apply Roughshod's secret-room visibility rules to both maps. Hide concealed connections too, so a stray trail cannot give away a hidden mine. Keep the exhibition HUD and frozen GDS builds unchanged.

### Navigation check · travel verified, visual differences remain

**Desktop Chrome, 16 December.** [Glass](reports/dust-devils/glass/README.md) redraws the SVG overlays on the desktop browser’s four-sample grid. The [minimap](reports/dust-devils/glass/mini.tsv) improved in all 384 comparisons per platform. The [bright trail and shadow](reports/dust-devils/glass/routes.tsv) have a mean combined overlap of 96.22% across 120 views. The original software browser comparison regressed. Use Glass for the current desktop map check and Rimrock to compare with the earlier build.

**Trail bends, 16 December.** [Sepia](reports/dust-devils/sepia/README.md) joins the outside edges of a dash at one point before drawing the full map. The original source uses an SVG miter join. Across [120 comparisons](reports/dust-devils/sepia/routes.tsv), mean RGB error dropped from 0.834 to 0.799 on a 255-point scale. Overlap rose in 47 views, fell in 46 and stayed the same in 27. The dashed line and shadow still differ from the browser, especially at small sizes. [Compare the windows](reports/dust-devils/sepia/compare.html).

**Preview and travel, 16 December.** [Parchment](reports/dust-devils/parchment/README.md) uses the source neighbour order, directed chute and visited-room search for the full map. The location card keeps the site description during combat. An encounter seal blocks automatic walking while still allowing an explored route to be drawn. Developer reveal also previews unvisited public destinations. Locked doors and hidden mine links remain excluded. The drawing follows the walkable route when one exists. [Eight measurements](reports/dust-devils/parchment/routes.tsv) cover four previews on two desktops. The [live Linux selection](reports/dust-devils/parchment/outlaws.png) stayed open after pressing Enter during combat.

[Umber](reports/dust-devils/umber/README.md) checks the source SVG and native route with and without selection. Across the 96 full views at widths of at least 1280, the minimum combined overlap was 95.91%. The remaining shadow differences are visible in the [magnified comparison](reports/dust-devils/umber/compare.html). Map pin selection and walking are unchanged.

[Switchyard](reports/dust-devils/switchyard/README.md) fixes a one-way drop on seeds 18 and 172 at 150% size. The map used to stop about 27 units short of the chosen pin. The player now replans from the landing when the pin is clear. The [Dust Devils map](reports/dust-devils/switchyard/descent-source.png) and [Linux map](reports/dust-devils/switchyard/descent-linux.png) share the same seed 18 survey. All 27 route points agree within 0.00013 survey pixels. The stroke and shadow overlap is 97.56% on this trip.

[Tracer](reports/dust-devils/tracer/README.md) shares the outside corner where a quick-map dash goes around a bend. Against the original Dust Devils SVG, mean colour error fell from 1.222 to 1.149 out of 255 across 404 matched views. Nine cases had higher error. [Compare the largest differences](reports/dust-devils/tracer/compare.html), including losses in overlap.

[Spur](reports/dust-devils/spur/README.md) reduces the cost of the native detour around obstacles on elevated routes. It retains the original Dust Devils route search, gate checks and tie order. Review the [repeat measurements](reports/dust-devils/spur/repeat.tsv) alongside [whole controller timings](reports/dust-devils/spur/timing.tsv).

[Homing](reports/dust-devils/homing/README.md) adds the Dust Devils route search and the option to walk back to the current room’s pin. The [Linux](reports/dust-devils/homing/motion-linux.txt) and [Windows](reports/dust-devils/homing/motion-win.txt) samples compare 14 routes against the original JavaScript. Generated rooms can still need a native detour around obstacles, water or locked approaches. Check the turns and responsiveness at larger room sizes.

[Relay](reports/dust-devils/relay/README.md) adds return trips for seeds 2, 81 and 5 to the generated floor checks. Each starts at a different position in an already cleared room and checks arrival without paying a lock or repeating a fight.

**Numbered and clean maps, 15 December.** [Ledger](reports/dust-devils/ledger/README.md) uses the Dust Devils export branches, gold crossing and radial shading. On the four river layouts, the marked trail overlap against the browser rose from 67.52–82.08% to 95.90–96.40%. All 88 pin and legend numbers per desktop cleared the inner rim check. The comparison uses the same terrain photograph in each pair and excludes the custom lettering from the colour score. Check the [narrowest legend](reports/dust-devils/ledger/legend.png) and the [branch junctions](reports/dust-devils/ledger/compare.html#key).

**River discovery and the export key, 15 December.** In [Stride](reports/dust-devils/stride/atlas-before.txt), three boundary bridges extended outside the map, six reached under the numbered key and fog hid the centre of 18 spans while their room was active. [Waterline](reports/dust-devils/waterline/README.md) reveals each crossing with its host room using the seven-unit trail width. It keeps the terrain scale, shifts the camera west in whole pixels when necessary and stacks the key labels where an eastern bank needs space. These are accommodations for Roughshod’s native rivers. They create no new room, connection or travel destination. The [side-by-side captures](reports/dust-devils/waterline/compare.html) still need review. Waterline’s eastern bank had 99.445% fog overlap with the browser, below the original suite’s 99.7% threshold.

**Map edges, 15 December.** [Horizon](reports/dust-devils/horizon/README.md) keeps the blur contributions outside the image through the intermediate passes and uses the browser’s measured horizontal line coverage. The [eastern bank](reports/dust-devils/horizon/compare.html#key) reached 99.827% overlap. All four river views passed on both platforms. Grid error decreased at five tested viewport sizes. Small differences in edges, shadows, text and the fit of controls remain visible. Exact rendering parity and visual approval remain open.

[Compare the minimap side by side](reports/dust-devils/ink/compare.html) with Dust Devils at the same viewport size, first near the entrance and again after exploring the crossing. Check the footprint, trail curves and dashes, marker shapes, colour and readability against bright sand and dark cliffs.

In the original 21-room crossing fixture, enter room 3 and check the bridge symbol before climbing. Clear 20 and 21 and check that the symbol turns teal only after the second clear. Descend to 1 and select 21 on the full map. The route must go through 3 and 20, respecting the one-way descent.

[Quick map edges and shadows](reports/dust-devils/ink/README.md) now follow the measured SVG circle subdivision and shadow rounding more closely. The menu and gameplay tests cover 404 controlled quick map comparisons per desktop and five overlays on actual scenes. The Windows and Linux controlled minimap pixels matched one another. Against Dust Devils the mean colour error fell from 2.09 to 1.22 out of 255. Check the [largest remaining colour difference](reports/dust-devils/ink/compare.html#83-14-111-upper-968-dark) and the [largest overlap loss](reports/dust-devils/ink/compare.html#38-13-75-entry-701-sand).

[Full map controls and markers](reports/dust-devils/markers/README.md#measurements) share screen coordinates for drawing and clicks. On the nine-room first floor, [Play Route.cmd](reports/dust-devils/thread/README.md) tests the climb to **Bandit Bluff**, the one-way chute and the return from **Outlaw Heights**. Both platforms passed automatic walking after reopening the save. At 1280 × 800 the measured ascent overlap including the shadow reached 98.54% on [Linux](reports/dust-devils/thread/linux-routes.tsv). At 640 × 480 the return trip rose from 85.92% to 91.26% on Linux and from 86.13% to 91.48% on [Windows](reports/dust-devils/thread/win-routes.tsv). That test excludes pins and controls. The light stroke alone overlaps less on the 640-pixel return, and combined coverage still differs on the 1920-pixel descent. Outline, fog and panel differences need visual review.

Click the minimap and press M separately. Verify that neither action fires, moves the player or triggers rescue. Check that automatic walking respects locks and seals, never spends keys automatically and stops on combat or manual input. Toggle developer reveal on and off and confirm that discovery and secret-room visibility return to their previous state.

## 10. HUD and interface

| Feature | Selected approach |
| --- | --- |
| Overall visual style | Dust Devils' minimalist gameplay HUD |
| HUD positioning | Dust Devils |
| Minimap | Dust Devils 1:1, including the visual details in decision 9 |
| Health hearts | Roughshod, including half hearts and ward hearts |
| Dodge cooldown indicator | Dust Devils meter driven by Roughshod's universal dodge cooldown |
| Coins, keys and dynamite | Roughshod counts, restyled to match the compact HUD |
| Active item and charge | Roughshod item and charge state, restyled to match the compact HUD |
| Boss health bar | Dust Devils bar driven by the current Roughshod boss's health |
| Enemy names | Hidden |
| Typography | Roughshod's existing game font |
| Developer tools and FPS | Keep Roughshod's short-development tools, Game Tuning window and FPS display |
| Visual helpers | Off by default, still available through Game Tuning |

Use the [Dust Devils gameplay view](../../test-isaac/Canyon-pass.png) and the HUD styles in `index.html` at `ffc1a9f` for placement. Keep Roughshod's hearts at the upper left with the slim gold dodge meter below. Leave the upper right clear for the floating minimap. Centre the red boss bar near the bottom during a boss fight and omit the name. The display reads Roughshod's current values, including changes made through Game Tuning.

### HUD check · automated checks passed, visual review open

The [inventory comparison](reports/dust-devils/pocket/compare.html) shows Pocket, Kindling and the original source layout. Choose **Minimum window** for the smallest supported desktop view. Check red and ward hearts, the charge segments and the ready colour. Use the item by clicking its lower right corner. The activation should leave the player in place. The [pixel checks](reports/dust-devils/pocket/inventory.tsv) cover both platforms.

The [guardian replay](reports/dust-devils/sundown/timing.txt) follows Roughshod’s first boar attack on seed 42. The generic warning state lasts 66 controller frames. Release occurs on frame 21. When the original Synty attack is available in the canyon, the ring follows Visual Helpers through windup and recovery. The fallback model retains the warning. Check whether the gesture and warning sound are clear at game speed.

The [lower-right map shortcut](reports/dust-devils/compass/README.md#cause-and-fix) previously disappeared after collecting the first item. The build strip is now below the boss meter at the left. The browser comparison uses the original 186 × 40 button, with 2.6vw and 4vh margins. Roughshod shortens it when it would overlap a boss bar or trinket button on a compact screen. The [Windows](reports/dust-devils/compass/win-hud-reference.tsv) and [Linux](reports/dust-devils/compass/linux-hud-reference.tsv) measurements show this exception on the loaded 640 × 480 view.

In short development, compare the HUD against Dust Devils at the same window size. Check that the FPS display and help text leave the minimap visible and clickable. Resize the window and check again with a full row of hearts, inventory counters and a charged item.

Take half a heart of damage, dodge, collect supplies and use the item. Check each indicator against the actual game state. During a boss fight, verify that the bar tracks damage and disappears on defeat. Confirm that enemy names stay hidden and that visual helpers appear only when enabled. Check the separate GDS booth mode still shows its original HUD.
