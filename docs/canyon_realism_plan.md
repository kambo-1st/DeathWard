# Making Roughshod feel like a real canyon

The floor should feel like a journey through one landscape. Keep the rooms for encounters and progression, but make it harder to tell where one room ends and the next begins just by looking at the cliffs.

This plan records the 21–22 December 2026 brainstorm and the work that followed it. The original starting point was **A + B + C**. The order below is a recommendation. Unfinished ideas still need a separate decision before implementation.

## Priorities and progress

| Priority | Direction | Visual impact | Gameplay risk | Current state |
|---|---|---|---|---|
| 1 | [A. Organic room boundaries](#a-organic-room-boundaries) | Very high | Medium | First pass in game. Irregular dry clearings and side pockets. |
| 2 | [B. Continuous geological formations](#b-continuous-geological-formations) | Very high | Medium | Shared ridges, shelves and gullies in game. Check how well a single formation reads across several rooms. |
| 3 | [C. Natural transitions](#c-natural-transitions-between-rooms) | Very high | Medium | C1 and C3 rejected. C2 active with approved landslides and alternating A+ and B creek beds. C4 Wind arch A is active and switchable on generated floors. |
| 4 | [F. Environmental continuity](#f-environmental-continuity) | High | Low | F1 plants and F2 stones are on and independently switchable. F3 dry creek continuity is next. |
| 5 | [E. Open vistas](#e-open-vistas) | Very high | Medium | Proposed. The background height adjustment alone does not open a vista. |
| 6 | [D. Geographical identities](#d-geographical-identities) | High | Low | Proposed. Existing camps and landmarks can supply props. |
| 7 | [G. Subtle elevation within ordinary rooms](#g-subtle-elevation-within-ordinary-rooms) | High | High | Proposed. Separate from the existing elevated rooms. |

## A. Organic room boundaries

Break up recognizable circles and ovals. Give a clearing a steep side and a more open side. Use rock fingers, shallow alcoves, uneven recesses and occasional isolated formations. Keep the configured room envelope and a protected combat area.

**In game.** Irregular room edges add asymmetric pockets to eligible dry rooms. The original central fighting space remains available. Water, elevated sites and protected entrances limit where the generator can carve. A separate system for isolated outcrops is still an idea.

**Review.** Compare an ordinary fight, the shop approach and a boss room from the entrance and from the far wall. Check that the landmarks differ even when the room sizes match.

## B. Continuous geological formations

Imagine a long sandstone ridge running through three neighboring rooms, splitting to let a trail through. The player sees different sides of the same formation on the way around it.

**In game.** A common field shapes shelf contours, tilted layers and shallow gullies across the floor. At elevated sites the surrounding rock extends toward the platform. Keep the platform footprint, incline, walking surface and combat space fixed.

**Approved height treatment.** Keep low ledges and room edges at their restored heights. Raise upper background rock by **up to 8%** along the normal scenic direction. Protect neighboring sightlines because a ridge behind one room can stand in front of the next. The rock stays in world space when the camera turns. This is a visual adjustment to the uploaded rock mesh. Collision, aiming and elevation keep the surveyed heights.

**Review.** Follow one recognizable band of rock from two neighboring encounters and across a connecting path. Check Temple Pass from both inclines. Stand near the foreground lip on seeds 3 and 72, then rotate the camera and compare the player's head, feet and the nearby path.

## C. Natural transitions between rooms

Keep the passage centerline, gate planes, encounter triggers and barricades functional. Give each route an appearance that makes sense for the terrain on either side.

| Connection | Appearance |
|---|---|
| Dry creek bed | Gravel, eroded banks and scattered stones |
| Rock arch | Natural sandstone overhead with clearance for the camera |
| Landslide | Broken rocks, uneven terrain and a readable route through the debris |

The current generator varies side cuts, asymmetric banks and turning shelves along eligible trails. The existing elevated approaches use sand slopes or worn paving.

### C1. Gorges and valleys · rejected

**Decision, 22 December 2026.** The visual review rejected both narrow gorges and open valleys. Keep the original cliff geometry and the approved **8%** background cliff lift. Mixed banks (C1) combines the two rejected looks. The experimental controls and captures remain available for reference.

#### Historical comparison

In the C1 review, **Original** was the default. **Mixed banks (C1)** measures both banks at three sections along each eligible dry trail. The narrower half get darker, steeper gorge walls where sightlines permit. The remaining trails get lower, brighter shelves and sparser plants. If only one path qualifies, the cutoff is eight world units. **Narrow gorges** and **Open valleys** apply one look to all eligible paths for comparison.

This changes apparent width. The playable surface, path width, encounter gates and elevation remain fixed. Short paths, secret approaches, the central crossings, raised entrances and wet routes are excluded from selection. The effect tapers near water and raised sites. Some gorge views show mostly a change in shading because the player needs a clear line of sight.

Open `E:\Roughshod\canyon-transfer\canyon-passages-c1\Compare.html` or `/mnt/e/Roughshod/canyon-transfer/canyon-passages-c1/Compare.html`. The 14 views each show four native game captures with the same camera and player position, staged for comparison. Start with **03** for the gorge at gameplay zoom, **04** for the reverse angle, **10** for the valley and **14** for the river. Press Space to flip versions or D for side by side.

- `E:\Roughshod\canyon-transfer\canyon-passages-c1\Play Mixed.cmd` starts seed 3. Follow the wagon tracks from camp for a valley. Continue through Temple Pass to room 6 and head toward room 9 for a gorge.
- `E:\Roughshod\canyon-transfer\canyon-passages-c1\Play River.cmd` starts seed 72. Follow the shop trail from room 5 to room 7.

### C2. Dry creek beds and landslides

**Decision, 22 December 2026.** Keep the approved landslide and two dry creek surfaces. A+ keeps the soft banks of A and darkens the interior by up to 5%. B uses warm dried mud with fine cracks. The pale center from the early preview is retired. All three treatments retain the original cliffs, the 8% background lift and the existing vegetation.

By default, **Creeks and slides** places at most one creek and one separate landslide per floor. **Dry creek beds** skips slides and selects up to one creek per three eligible trails, rounded up, with a maximum of three. No two creeks share a room. Both modes try broad paths first. The seed picks A+ or B for the first creek with equal probability. Additional creeks alternate between the enabled surfaces. Rejected paths leave no deposit and consume no turn.

Each channel must extend at least 1.25 world units inside both room bounds. The reach scales with room size. The central half of each room along both axes stays clear. Check the whole sediment and gravel footprint against the wagon road, both river types and wet ground, including the banks. Shorten an end if needed. Reject a crossing through the middle of the trail. Gravel avoids the encounter seals even when a seal moves to a fork.

**Dry lake beds** is on by default. With the original settings each accepted creek has a two-in-three chance to try a small basin at one end. If neither end has space, leave the channel alone. The basin uses the same eroded sand or cracked clay and Synty gravel as the channel. The floor stays flat and walkable. The terrain, river route, road and encounter geometry stay unchanged.

Open **Esc → Game Tuning**, search for **creek** and select **View**. Toggle **Creek A+ (erosion)**, **Creek B (dried mud)** or **Dry lake beds** and press **Apply changes**. Clearing both surfaces removes the creek and its basin while preserving the mixed floor's slide. **Original** removes all passage effects. The [tuning guide](short_development_mode.md#canyon-terrain-and-cliff-extension) covers live changes, exports and older profiles.

**Live tuning.** Use **View → Trail placement** for independent creek and landslide limits, reach, basin chance and size, and extra road and river clearance. See [settings and ranges](short_development_mode.md#trail-placement). On a floor with both creek surfaces and sandstone, the renderer uses an extra grayscale mask for the slide. Other floors retain the two original layers.

- Open `E:\Roughshod\canyon-transfer\canyon-trail-controls\Compare.html` for the [landslides and controls comparison](/mnt/e/Roughshod/canyon-transfer/canyon-trail-controls/Compare.html).
- Run `E:\Roughshod\canyon-transfer\canyon-trail-controls\Play Creek 72.cmd` for the original density. Run `E:\Roughshod\canyon-transfer\canyon-trail-controls\Play Two Creeks and Two Landslides.cmd` to see a second slide on the way from room 2 to room 8 and an extra creek on the way from room 5 to room 7.
- Run `E:\Roughshod\canyon-transfer\canyon-trail-controls\Play Without Landslides.cmd` for the same mixed floor with slides disabled.

The previous placement review remains available at these paths.

- `E:\Roughshod\canyon-transfer\canyon-dry-lakes\Play Creek 3.cmd` shows A+ at the edge of room 1 toward the trading post in room 7. Compare with `E:\Roughshod\canyon-transfer\canyon-dry-lakes\Play No Lakes.cmd`.
- `E:\Roughshod\canyon-transfer\canyon-dry-lakes\Play Creek 72.cmd` shows cracked clay in room 6 toward room 2. The slide is between rooms 5 and 6.
- `E:\Roughshod\canyon-transfer\canyon-dry-lakes\Play Creek 122.cmd` shows a creek stopping short of the river in room 5 toward room 6.
- `E:\Roughshod\canyon-transfer\canyon-dry-lakes\Play Alternating.cmd` shows B between rooms 2 and 6 and A+ between rooms 5 and 7. The other three former creek sites stay sandy.
- The [dry lakes comparison](/mnt/e/Roughshod/canyon-transfer/canyon-dry-lakes/Compare.html) shows the previous placement, longer channels and optional basins. The [earlier creek gallery](/mnt/e/Roughshod/canyon-transfer/canyon-creeks/Compare.html) and [surface designs](/mnt/e/Roughshod/canyon-transfer/creek-surfaces/Compare.html) remain archived.

### C3. Mountain passes and riverbank trails · rejected

**Decision, 22 December 2026.** Skip both treatments. Keep the existing slopes, temple paving and shorelines. Leave both C3 switches off by default. The approved C2 creeks and landslides stay active.

#### Historical comparison

The preview uses the existing inclines and the dry banks of both river types. The room graph, elevation, bridge location, water, boat stops, encounter seals and 8% background lift stay in place. These are visual treatments only. No new navigable connection or river crossing is implied.

- **Mountain passes** give the existing sandstone shoulders uneven ledges. At the bottom the slope extends under the inset ground plane. The packed sand continues down the incline and fades on the approach to the clearing. Paving remains on the Sun Temple and on both approaches to Temple Pass. Signal Ridge and Smuggler’s Perch keep their unpaved slopes.
- **Riverbank trails** sample both sides of the actual water surface. The trail bends inland where there is room, checks dry ground between samples and stops at obstructions. Each side can keep up to two stretches of at least eight world units. The river can have no trail at all on a crowded floor. Reserve the bridge, pier and boat stops, wagon road, creeks and landslides. Small groups of the existing Synty rock mark the edges.
- The archived C3 launchers explicitly turn both settings **on**. To restore the approved look in a preview session, clear both switches under **Esc → Game Tuning → View → Trail placement** and choose **Apply changes**.

Open [the C3 gallery](/mnt/e/Roughshod/canyon-transfer/canyon-passages-c3/Compare.html) at `E:\Roughshod\canyon-transfer\canyon-passages-c3\Compare.html` or `/mnt/e/Roughshod/canyon-transfer/canyon-passages-c3/Compare.html`. Use the arrow keys to step through 23 matched 1440 × 900 views. Space flips before and after, S shows a slider, and D shows both images. Native game captures use staged cameras and player positions. Compare **01–04** for both sides of Temple Pass, **07–12** for the three standalone rises, **13–17** for the outer river and **18–23** for the inner river.

| Windows launcher | Where to look |
|---|---|
| `E:\Roughshod\canyon-transfer\canyon-passages-c3\Play Temple Pass.cmd` | Seed 3, room 1 through room 2 to room 6. Try both directions. |
| `E:\Roughshod\canyon-transfer\canyon-passages-c3\Play Three Ascents.cmd` | Seed 3, 15 rooms. Head from room 1 to 11 for the temple, 2 to 9 for the ridge or 6 to 10 for the perch. |
| `E:\Roughshod\canyon-transfer\canyon-passages-c3\Play River 72.cmd` | Outer river. Walk to the bridge in room 2, then take the boat to room 8. |
| `E:\Roughshod\canyon-transfer\canyon-passages-c3\Play River 122.cmd` | Inner river. Compare the bridge in room 1 with the bend at the room 2 boat stop. |
| `E:\Roughshod\canyon-transfer\canyon-passages-c3\Play River 42.cmd` | Inner river, room 7 near the wagon. |
| `E:\Roughshod\canyon-transfer\canyon-passages-c3\Play River 715.cmd` | Outer river, room 8 boat landing. |

### C4. Sandstone arches

**Decision, 22 December 2026.** Keep A, the Wind arch. Enable it by default in **Creeks and slides**. Under **Esc → Game Tuning → View → Trail placement**, toggle **Wind arch** and choose **Apply changes**. Save and reopen the experiment to reuse the setting. The [tuning guide](short_development_mode.md#trail-placement) covers the JSON switch and older presets.

The renderer fits at most one span per generated floor. Dry wagon cuts take priority, then other eligible dry passages. The opening adjusts to the surveyed trail on each side. Both feet must enter sandstone. The placement check reserves the encounter seals, water, ford, boat stops, raised approaches and existing creek and landslide sites. Unsuitable layouts keep open sky. The arch casts a shadow and fades near the player. It adds no collision, navigation, projectile or mouse targeting surface.

- Open [the generated floor comparison](/mnt/e/Roughshod/canyon-transfer/wind-arch/Compare.html) at `E:\Roughshod\canyon-transfer\wind-arch\Compare.html` for 23 matched views. Use Space to flip, S for the slider or D for both.
- Run `E:\Roughshod\canyon-transfer\wind-arch\Play Arch 42.cmd` and follow the tracks from room 1 to 2. The same floor with the arch disabled starts from `E:\Roughshod\canyon-transfer\wind-arch\Play Original 42.cmd`.
- Other layouts are `E:\Roughshod\canyon-transfer\wind-arch\Play Arch 3.cmd` (1 to 8), `E:\Roughshod\canyon-transfer\wind-arch\Play Arch 8.cmd` (5 to 7) and `E:\Roughshod\canyon-transfer\wind-arch\Play Arch 715.cmd` (1 to 7). The launchers use separate saves. The development build uses the checkbox. The number keys below belong only to the archived study.

**Next.** Review the new approaches, sightlines and combat readability in play. The [F1 comparison](#f-environmental-continuity) follows the wagon road from the river through the Wind arch.

#### Historical comparison

**22 December 2026.** The separate preview uses the existing wagon road between rooms 1 and 2 on seed 42. Each design has hand-shaped cross sections fitted to the same pair of shelves. The game renders the rock with the canyon materials, lighting and shadows. Where the rock would cover the player, a small area around the character fades. The rest of the span and its shadow remain. The regular game and generator are unchanged.

- Open [the comparison](/mnt/e/Roughshod/canyon-transfer/canyon-passages-c4/Compare.html) at `E:\Roughshod\canyon-transfer\canyon-passages-c4\Compare.html`. Use the arrows for 11 matched views, Space for before and after, and G for the grid. Views 03–04 use 165% zoom, 05–07 show the player under or behind the rock and 08–10 show the underside and joins. The gallery uses staged player positions and cameras.
- Run `E:\Roughshod\canyon-transfer\canyon-passages-c4\Play Arches.cmd`. Follow the wagon tracks out of camp toward room 2. The preview starts on A. The number keys below switch the rock in place in both the game and gallery. Each game launch uses a separate save. The choice lasts for the session.

| Key | Design | What to check |
|---|---|---|
| 0 | Original | Compare the original shelves and the light on the wagon tracks. |
| 7 | A · Wind arch | A narrow swept span. Check the silhouette against both banks. |
| 8 | B · Rock window | A deep shelf with a wide shadow. Check the return view through the opening. |
| 9 | C · Twin fins | Two offset spans with daylight between them. Check the overlapping shadows. |

## D. Geographical identities

Choose an environmental identity independently of the gameplay role. A shop or a fight might occupy the same kind of valley. Use existing Synty assets wherever possible and compose a small scene that tells a story.

- Abandoned mining excavation
- Dry river basin
- Cactus valley
- Collapsed canyon
- Desert oasis
- Eroded sandstone basin
- Abandoned frontier settlement
- Ancient ruins
- Buffalo grazing ground
- Wind-exposed plateau

## E. Open vistas

Occasionally let a room open onto a much larger space. Possible views include a deep inaccessible canyon, a distant waterfall, another raised room across a ravine, a far railway bridge or the continuation of a river. Use natural drops and existing collision boundaries to prevent unintended travel. Keep reachable routes visually distinct from distant scenery.

## F. Environmental continuity

Let a feature influence the surrounding rooms. Thicken vegetation near water. Accumulate fallen stones beneath cliffs. Carry a dry creek across several fights. Introduce mining equipment gradually on the approach to a mine. Keep a single wagon road connecting related locations.

### F1. Riverbank vegetation

**22 December 2026 · B integrated.** The positive review was taken as approval of the recommended B treatment. Use **Esc → Game Tuning → View → Scenery → Riverbank plants** to switch between the fuller groups and the original placements. Apply live, save or reopen a profile. Omitted values default to On. See the [tuning guide](short_development_mode.md#riverbank-plants). The switch is independent of the C3 trails.

**Earlier comparison.** On river floors the preview moves some inland grass within the same room to small groups along the actual waterline. It reuses Synty shrubs, leafy crowns and grass. Gaps protect bridge approaches, boat landings, trails and gates. A keeps up to two plants per group. B fills out the same groups with more low shrubs and grass, up to six plants. The Off setting in the game restores the original placement.

- Open [the comparison](/mnt/e/Roughshod/canyon-transfer/river-vegetation-f1/Compare.html) at `E:\Roughshod\canyon-transfer\river-vegetation-f1\Compare.html`. There are 19 matched viewpoints at 1440 × 900. Press Space for before and after, G for all three or use the arrow keys to step through the views. Views 06–09 follow seed 42 from the bridge through the Wind arch to the dry clearing.
- Play the interior river with `E:\Roughshod\canyon-transfer\river-vegetation-f1\Play Bank 42.cmd` or the outer river with `E:\Roughshod\canyon-transfer\river-vegetation-f1\Play Bank 72.cmd`. The seed 42 bridge is in room 1. On seed 72 follow the wagon road to room 2. Additional layouts use `E:\Roughshod\canyon-transfer\river-vegetation-f1\Play Bank 122.cmd` and `E:\Roughshod\canyon-transfer\river-vegetation-f1\Play Bank 715.cmd`.
- The isolated launchers start on B at 165% zoom and 250% vegetation. Use **0** for Original, **7** for A or **8** for B while playing. Rebuilding the scenery can briefly pause rendering. The keys are session-only. The ordinary vegetation slider remains exportable. The main game uses the checkbox instead of the preview keys.

**Checks.** Evidence is in `E:\Roughshod\canyon-transfer\river-vegetation-f1\Checks`. The four Linux floors retained their plant counts at 0%, 100%, 250%, 350% and 500%. At 250%, A and B moved 20 and 39 of 585 plants on seed 42, 4 and 10 of 575 on 72, 23 and 44 of 618 on 122, and 11 and 19 of 607 on 715. Leaves are extra meshes attached to shrubs. Rendering cost remains unmeasured.

The first control used a different capture program and showed discrepancies in wide views. Repeating the comparison with the same camera and checks linked to the ordinary renderer gave 11 exact Original frames and eight within one 8-bit level. The dry clearing matched exactly in all three modes. Switching back restored the first view exactly on three Linux seeds and within one channel level at one pixel on 715. On Windows, both sampled seeds restored exactly and matched the Linux placement records. Switching preserved serialized expedition state. For seeds 42 and 72, Linux and Windows autoplay matched the Wind arch build's traces on each platform at 10,872 and 10,957 ticks.

**Integration checks.** The updated game with the new checkbox launches from `E:\Roughshod\canyon-transfer\stone-deposits-f2\Play Plants 42.cmd`. The real Linux editor applied Off, On and Off, reloaded its exports and restored its baseline without replacing the floor. All 128 combinations of the seven scenery switches round-tripped. Nine Linux suites and the Windows override and elevated-room suites passed. Counts at all five tested density settings matched the initial study.

Against the archived B preview, ten of the 19 integrated frames matched exactly and five differed by at most two channel levels. Four seed 42 road views differed near the arch in both On and Off. Across all 19 views the change from Off to On matched the change from Original to B within two 8-bit levels. Switching back restored 15 views exactly and four within one level. A separate check with the original Wind arch cameras matched all 11 arch-enabled views exactly. The 11 arch-disabled controls matched within one level. See the F2 checks folder for the raw comparisons.

### F2. Loose stones beneath cliffs and beside water

**22 December 2026 · Selected mix integrated.** Use B beneath cliffs and A on riverbanks. Under **Esc → Game Tuning → View → Scenery**, use **Cliff stone fans** or **Riverbank stones**. Both default to On and apply live. The [tuning guide](short_development_mode.md#loose-stones) documents the export keys and example locations. Original rock scatter, vegetation, encounter geometry, road and river controls stay separate.

**Earlier comparison.** The study keeps the approved F1 plants fixed. It finds exposed sandstone faces and the actual waterline, then fits low Synty rocks to the dry floor. The larger stones sit near the wall. Along the river the groups spread lengthwise. Space is reserved around the wagon tracks, campsite, crossings, landings, trails, room gates, obstacles and elevated approaches. The extra stones are decorative. The number keys below belong only to the earlier study.

- Open [the comparison](/mnt/e/Roughshod/canyon-transfer/stone-deposits-f2/Compare.html) at `E:\Roughshod\canyon-transfer\stone-deposits-f2\Compare.html`. Use Space for before and after, G for all three and the arrow keys to step through 16 matched views. Views 01–04 follow the camp wall. Views 09–10 and 12–16 show both river types.
- Run `E:\Roughshod\canyon-transfer\stone-deposits-f2\Play Stones 42.cmd` and look between the camp bridge and the arch. On `E:\Roughshod\canyon-transfer\stone-deposits-f2\Play Stones 72.cmd` compare the camp wall, the room 2 waterfall bridge and the landing in room 8.
- **0** restores the F1 study baseline. **7** selects A, seven stones per deposit. **8** selects B, the same stones with a fan of smaller chips. The preview starts on B. Both launchers use separate saves. These keys are session-only. Visual regeneration can cause a brief hitch.

**Checks.** In `E:\Roughshod\canyon-transfer\stone-deposits-f2\Checks`, the tests recorded 19 cliff and six bank sites on seed 42 (175 or 683 stones) and 16 cliff and two bank sites on seed 72 (126 or 498 stones). Each mode retained all original placements and the serialized game state. Windows and Linux agreed on site and stone counts. Recorded coordinates differed by less than 0.00001 world units. Switching back to 0 restored the sampled first frame exactly on each platform and seed. Each headless autoplay trace matched its platform's Wind arch baseline. Frame time and human judgment of density remain open.

**Integration checks.** See `E:\Roughshod\canyon-transfer\continuous-creeks-f3\Checks\stone-check.log`. On seed 42 the selected groups use 551 cliff stones and 42 riverbank stones. Seed 72 has 454 and 14. Both sets match the reviewed placement and height records exactly. Each independent switch preserved the other set. The two restored approaches matched exactly. The editor applied and exported all four combinations, then reset the original floor in place. Linux autoplay on seeds 42 and 72 matched the preceding gameplay traces.

**Next.** F3 will study how a dry creek can continue across adjoining clearings with the existing placement controls and road and river exclusions.

## G. Subtle elevation within ordinary rooms

Small depressions, eroded banks, gentle slopes and raised rocky edges can add depth inside an encounter. This carries the greatest gameplay risk. Before adopting it, verify footing, enemy navigation, projectile height and hit detection, dodges, pickups and line of sight from both directions. Keep this independent of the existing raised sites.

## How to compare the current game

Start a short development expedition with seed 3 for Temple Pass or seed 72 for the river. See the [game tuning guide](short_development_mode.md#canyon-terrain-and-cliff-extension).

| Setting | Default | When it changes |
|---|---|---|
| Rooms → Canyon terrain → Irregular room edges | On | Rebuild floor |
| Rooms → Canyon terrain → Layered rock shelves | On | Rebuild floor |
| Rooms → Canyon terrain → Varied passage banks | On | Rebuild floor |
| View → Scenery → Cliff stone fans and Riverbank stones | Both on | Apply live and export independently |
| View → Scenery → Riverbank plants | On | Apply live, independent of riverbank trails |
| View → Scenery → Cliff extension | On | Apply live |
| View → Scenery → Background cliff lift | 8% | Apply live, 0–8% |
| View → Scenery → Passage scenery | Creeks and slides | Apply live, Original for no passage effects |
| View → Scenery → Creek A+ and Creek B | Both on | Apply live, independently |
| View → Scenery → Dry lake beds | On | Apply live without relocating the creek |
| View → Trail placement → Mountain passes and Riverbank trails | Off, on in C3 previews | Apply live and export independently |
| View → Trail placement → Creeks and landslides per floor | Automatic | Independent Off or limits of 1–3 |
| View → Trail placement → Reach, lake chance, lake size, extra gap | 100%, 67%, 100%, 0 | Apply live and export |

To isolate the lift, switch between **0% and 8%** without moving the player. To see the earlier terrain, choose Original, use 0%, switch off the four terrain and extension controls and rebuild. Save the experiment in Game Tuning and reload it with `--overrides`. The two-, four- and five-room review layouts retain their original heights.

## Review evidence and constraints

- The original room, ridge and passage study is at `E:\Roughshod\canyon-transfer\wild-canyon\Compare.html` or `/mnt/e/Roughshod/canyon-transfer/wild-canyon/Compare.html` in WSL.
- The accepted background comparison is at `E:\Roughshod\canyon-transfer\background-cliffs\Compare.html` or `/mnt/e/Roughshod/canyon-transfer/background-cliffs/Compare.html` in WSL. It includes 45 selected pairs from 94 captures per version.
- The preview compared 34,623 player positions at four yaw angles and the standard pitch. All 692,460 ray results matched the restored heights. This samples five layouts, including seed 3 with 15 rooms. Other angles and layouts need their own checks.
- C1 evidence lives in `E:\Roughshod\canyon-transfer\canyon-passages-c1\Checks`. The first visibility test found an extra rock hit at shoulder height on seed 72. Extending the height guard to adjacent terrain samples fixed it. The final 3,628,080 comparisons across three preview modes, four camera directions and five layouts found zero new rock hits before fading. Coverage is limited to the sampled paths and standard pitch.
- Windows autoplay matched the prior 8% build's gameplay summaries and tick counts on seed 3 in all four modes (13,624 ticks) and seed 72 in Mixed (10,957 ticks). Windows override and elevated-room checks and five Linux suites passed.
- [C2](#c2-dry-creek-beds-and-landslides) evidence is under `E:\Roughshod\canyon-transfer\canyon-passages-c2\Checks`. The first creek appeared as a short dark patch. The revision tapers the sand into the clearings and gathers gravel around bends. The gallery contains 14 matched viewpoints at 1440 × 900. Six overlapping Original frames matched the earlier review byte for byte. Across seeds 3, 72, 13 and 42 plus a 15-room seed 3 floor, the original terrain vertices and vegetation counts stayed identical in all four C2 settings.
- The wagon track test checks 12 layouts at 75%, 110% and 150% room scale. All six focused Linux suites and the Windows override and elevated-room suites passed. Linux and Windows autoplay each completed seeds 3 and 72 on Original, Creeks and slides, Dry creek beds and Landslides. On each platform, all four traces matched byte for byte for each seed. The two Windows traces also matched the earlier Windows build. This earlier comparison predates the selected A+ and B surfaces.
- The earlier A+ and B build is under `E:\Roughshod\canyon-transfer\canyon-creeks`. In 14 matched Linux renderer comparisons, A+ and B differed from the design captures by at most one 8-bit step in four color components per frame. Both landslide views matched exactly across every creek switch combination. Turning both off restored all seven creek views to the Original ground. Seed 72 in Dry creek beds mode produced B, A+, B, A+, B across five placements. See `Checks/frames.log`.
- The two real editor checkboxes passed all four live combinations with exact profile round trips. Six Linux suites and the Windows override and elevated-room suites passed. With both styles on and both off, the Linux and Windows autoplay traces matched the previous C2 build on each platform for seeds 3 and 72. See `Checks/ui.log`, `Checks/ctest-creeks.log` and `Checks/autoplay.log`.
- The lake and spacing checks are in `E:\Roughshod\canyon-transfer\canyon-dry-lakes\Checks`. The placement sweep covered 12 seeds, 9 and 15 rooms, and 75%, 110% and 150% scales. All 72 layouts passed the creek footprint, room entry and spacing checks. The two river types appeared on 42 boundary and 30 interior layouts. Creek-only mode placed 136 channels and 63 basins. The wagon test also forced a road and a wet cell across an existing channel and confirmed complete rejection.
- Six Linux suites and the Windows override and elevated-room suites passed. All eight Linux and Windows autoplay traces for seeds 3 and 72 with both surfaces on and both off matched the previous C2 traces on their respective platforms. The Linux editor applied and exported all eight switch combinations without replacing the floor. Search **creek** to show the three toggles in one view. The unfiltered list may require scrolling.
- The new gallery has 38 game captures from 16 matched viewpoints. The lake at the opposite end of the trail is visible in the corner of two views. The local comparison excludes that corner. The basin-free views on seeds 42 and 122 matched with the lake switch on and off to within one 8-bit level. Visual review of the revised placement remains open.
- Trail tuning evidence is in `E:\Roughshod\canyon-transfer\canyon-trail-controls\Checks`. The default counts matched all 72 prior layout records. Six additional configurations per layout passed clearance, entry, spacing, limit and material selection checks. The Linux native editor applied two named limits and four typed values, saved and reopened them and reset to the original baseline without replacing the live floor.
- The gallery compares slides, creek reach and lake size. The first slide on seed 72 matched pixel for pixel after increasing both limits to two. The two creek views matched the creek-only preview exactly. Returning to the original settings matched five prior views within one 8-bit step. The three overlapping lake gallery frames also matched within one step. See `E:\Roughshod\canyon-transfer\canyon-trail-controls\Checks\gallery.log`.
- All six focused Linux suites and the Windows override and elevated-room suites passed on the trail tuning build. Across both platforms the eight default and disabled traces matched the earlier C2 baseline. The two additional runs with both limits set to 2 on seed 72 matched each platform's default trace for all 10,957 ticks.
- C3 evidence is in `E:\Roughshod\canyon-transfer\canyon-passages-c3\Checks`. The real editor applied all four switch combinations, reloaded their exports and reset the group without replacing the floor. All eight autoplay runs on seeds 3 and 72 (both switches off and both on, Linux and Windows) matched the previous C2 trace for the same platform. Seven of eight disabled views were pixel-identical to the earlier build. One pixel in the wide seed 3 bridge view differed by a single channel level.
- Nine of eleven focused Linux suites passed. Coverage includes 12 ground and wagon track layouts, both river types, canoe travel, the ford, seals and boot contact on both slope variants. The Windows override and elevated-room suites passed. The two Linux failures reproduce with the pre-C3 sources. Seed 6, 15 rooms, 110% shows 22 exposed deep samples behind the falls in `canyon_river_map`. Seed 81, 10 rooms, 119% shows two invalid terrain edges in `canyon_river_seams`. Both remain open. No river mesh repair is included in this preview.
- C4 sources and checks are in `E:\Roughshod\canyon-transfer\canyon-passages-c4\Checks`. The four meshes intersect both banks and stay between the gates. On a 0.1-unit grid of accessible player centers, minimum sampled overhead clearance was 3.35 units for A, 3.05 for B and 3.06 for C. At four camera headings, all 3,794 arch hits among 14,640 body-ray tests were on meshes enabled for the local fade. These samples cover this one site. See `scene.tsv`.
- Both native renderers switched all four options using raylib key events. The gallery has 44 Linux frames at 1440 × 900. With the arches hidden, nine views matched the original renderer exactly and two differed by at most one 8-bit channel level. Windows also rendered all 44 frames. On each platform the preview and control completed seed 42 in 10,872 autoplay ticks with identical gameplay traces. The headless check covers simulation only. See `verify.log`, `windows-render-check.log` and `browser.log`.
- Wind arch integration checks are in `E:\Roughshod\canyon-transfer\wind-arch\Checks`. The placement sweep used 12 seeds, 9 and 15 rooms, and 75%, 110% and 150% room scale. Of 72 layouts, 33 had a suitable site. The lowest sampled soffit over walkable ground was 2.88 units. Both feet entered their banks. The native editor applied Off, On and Off without replacing the floor and restored the baseline on Reset. Each saved setting reloaded correctly.
- The integrated A matched ten of the eleven seed 42 study views exactly. The other differed by one 8-bit channel level. For seeds 42, 3, 8 and 715 the off-on-off render test restored the original approach pixel for pixel. On Linux and Windows the control, enabled and disabled runs completed seeds 42, 3 and 72 with identical per-platform gameplay traces. Seed 72 is the no-site case at the default scale.
- Nine focused Linux suites passed, including the new arch checks in `canyon_wagon_tracks` and all 64 switch combinations in `development_overrides`. The Windows override and elevated-room suites passed. The Windows renderer restored the original seed 42 approach pixel for pixel after switching the arch on and off. The two pre-existing C3 river issues above remain outside this change.
- For future work, preserve the room graph, seed behavior, configurable sizes, encounters, rewards, both river types, elevated sites and navigation. Keep an exportable fallback. Compare identical seeds, player positions and camera angles before integrating a new visual experiment.
- The [Dust Devils transfer](dust_devils_transfer.md) records the source decisions. The [older rock formation prototype](canyon_rock_formations_plan.md) is archived separately.
