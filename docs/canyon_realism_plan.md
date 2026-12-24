# Making Roughshod feel like a real canyon

The floor should feel like a journey through one landscape. Keep the rooms for encounters and progression, but make it harder to tell where one room ends and the next begins just by looking at the cliffs.

This plan records the 21–22 December 2026 brainstorm and the work that followed it. The original starting point was **A + B + C**. The order below is a recommendation. Unfinished ideas still need a separate decision before implementation.

## Priorities and progress

| Priority | Direction | Visual impact | Gameplay risk | Current state |
|---|---|---|---|---|
| 1 | [A. Organic room boundaries](#a-organic-room-boundaries) | Very high | Medium | First pass in game. Irregular dry clearings and side pockets. |
| 2 | [B. Continuous geological formations](#b-continuous-geological-formations) | Very high | Medium | Shared ridges, shelves and gullies in game. Check how well a single formation reads across several rooms. |
| 3 | [C. Natural transitions](#c-natural-transitions-between-rooms) | Very high | Medium | C1 and C3 rejected. C2 active with approved landslides and alternating A+ and B creek beds. C4 Wind arch A is active and switchable on generated floors. |
| 4 | [F. Environmental continuity](#f-environmental-continuity) | High | Low | F1 plants, F2 stones, F3 continuous creeks and [F4 mine approaches](#f4-mine-approaches) are on and independently switchable. [Wagon wreck and flood debris](#wagon-wreck-and-flood-debris) accepted. [Prospector’s wash](#riverbank-washing-station) accepted. [Last night’s camp](#last-nights-camp) accepted. [Watering stop](#watering-stop) accepted. |
| 5 | [E. Open vistas](#e-open-vistas) | Very high | Medium | Five landscapes and E6 Signs of life are integrated. E7 was removed and E8 stays off by request. E9 offers three sizes and a single ranch windmill. E10 measured 700 floors at `6471ae9b`. [Wider, connected valleys](/mnt/e/Roughshod/canyon-transfer/vista-join/Compare.html) accepted. Open vistas remains off by default. |
| 6 | [D. Geographical identities](#d-geographical-identities) | High | Low | D1 Cactus Valley accepted, off by default. D2 Dry river basin is next. |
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

By default, **Creeks and slides** places at most one creek and one separate landslide per floor. **Dry creek beds** skips slides and selects up to one creek per three eligible trails, rounded up, with a maximum of three. Independent creeks never share a room. With [F3](#f3-one-dry-creek-through-three-rooms) enabled, the first creek may follow a second passage. Both modes try broad paths first. The seed picks A+ or B for the first creek with equal probability. Additional creeks alternate between the enabled surfaces. Rejected paths leave no deposit and consume no turn.

Each channel must extend at least 1.25 world units inside both room bounds. The reach scales with room size. The central half of each room along both axes stays clear. Check the whole sediment and gravel footprint against the wagon road, both river types and wet ground, including the banks. Shorten an end if needed. Reject a crossing through the middle of the trail. Gravel avoids the encounter seals even when a seal moves to a fork.

**Dry lake beds** is on by default. With the original settings each accepted creek has a two-in-three chance to try a small basin at one end. If neither end has space, leave the channel alone. The basin uses the same eroded sand or cracked clay and Synty gravel as the channel. The floor stays flat and walkable. The terrain, river route, road and encounter geometry stay unchanged.

Open **Esc → Game Tuning**, search for **creek** and select **View**. Toggle **Creek A+ (erosion)**, **Creek B (dried mud)**, **Continuous dry creeks** or **Dry lake beds** and press **Apply changes**. Clearing both surfaces removes the creek and its basin while preserving the mixed floor's slide. **Original** removes all passage effects. The [tuning guide](short_development_mode.md#canyon-terrain-and-cliff-extension) covers live changes, exports and older profiles.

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

### D1 · Cactus Valley · 24 December 2026

**Accepted on 24 December.** [Open the matched views](/mnt/e/Roughshod/canyon-transfer/cactus-valley/Compare.html) at `E:\Roughshod\canyon-transfer\cactus-valley\Compare.html`. Use **Space** to flip, **S** to drag the divider and **G** for both. Compare the room from above and then check the occupied ledge at 165% and 192% zoom.

| Windows launcher | Where to look |
|---|---|
| `E:\Roughshod\canyon-transfer\cactus-valley\Play Fight 42.cmd` | Room 5 with the encounter active. Check enemies against the plants and the route along the wall. |
| `E:\Roughshod\canyon-transfer\cactus-valley\Play Valley 42.cmd` | Same clearing after the fight. Compare the different heights and spacing of the groups. |
| `E:\Roughshod\canyon-transfer\cactus-valley\Play Valley 10.cmd` | Room 6. Look down the ledge toward the dry creek. |
| `E:\Roughshod\canyon-transfer\cactus-valley\Play Valley 2.cmd` | Room 8. Check the treasure room and pedestal. |
| `E:\Roughshod\canyon-transfer\cactus-valley\Play Valley 72.cmd` | Room 5. A sparser clearing with three groups. |
| `E:\Roughshod\canyon-transfer\cactus-valley\Play Large 5.cmd` | Room 2 at 150% size with both nominal room size fields set to 20 tiles. |

Each launcher uses a separate inspection save. The [live View setting](short_development_mode.md#cactus-valley) defaults to Off. Turning it on tries dry, ground-level clearings in a seeded order and accepts at most one with room for at least three groups. The entrance, boss, secret, river, raised and open vista rooms are excluded. Tall stems need a supported ledge beyond the walkable boundary. Low growth can spill onto the sandy edge. The original plants and props have priority, including vegetation hidden at the current density.

The first version had sparse pairs with arms often hidden at 45°. This revision groups the three Western cactus models with young stems, desert grass and low bushes. Existing vegetation thresholds control visibility. No new collision bodies, damage, loot or map markers are added.

[Six focused tests](/mnt/e/Roughshod/canyon-transfer/cactus-valley/Checks/tests.log) cover live changes, zero and maximum vegetation, restoration, View export and the vista, canoe and ground regressions. [Linux and Windows checks](/mnt/e/Roughshod/canyon-transfer/cactus-valley/Checks/verify.log) compare plant positions and thresholds, original scenery, reloads, targeting and boss frames. [Gallery controls](/mnt/e/Roughshod/canyon-transfer/cactus-valley/Checks/gallery.log) and [launcher save copies](/mnt/e/Roughshod/canyon-transfer/cactus-valley/Checks/launchers.log) have separate checks.

All six Windows views and five of six Linux views restored exactly after switching the setting off. On Linux seed 72, one green channel differed by 1/255 at pixel (799, 702) on two runs. The [original](/mnt/e/Roughshod/canyon-transfer/cactus-valley/Checks/linux72-restore/0-a0.png) and [restored](/mnt/e/Roughshod/canyon-transfer/cactus-valley/Checks/linux72-restore/restored-a0.png) frames are preserved.

### D2 · Dry river basin · next

**Proposed.** The current generator already adds small scalloped lake beds to some approved channels. Preserve those beds, their frequency and size controls and the F3 creek bend. Give one suitable clearing a more distinct identity using a broader deposit on the sandy edge. Keep this experiment independently switchable and exportable.

Follow one accepted dry creek into a shallow fan of gravel and cracked mud near a room edge. Leave the centre, wagon road, actual water and approach lanes clear. Keep the existing A+ and B colours and avoid changing collision height.

After D2, revisit the remaining room themes listed above with matched views. A distant mine or oasis does not count as a playable room identity. Leave boss rooms untouched and skip sites without believable support.

## E. Open vistas

Occasionally let a room open onto a much larger space. Possible views include a deep inaccessible canyon, a distant waterfall, another raised room across a ravine, a far railway bridge or the continuation of a river. Use natural drops and existing collision boundaries to prevent unintended travel. Keep reachable routes visually distinct from distant scenery.

### E6 · Signs of life · 24 December 2026

**Integrated.** [Compare the quiet and inhabited views](/mnt/e/Roughshod/canyon-transfer/vista-life/Compare.html) at `E:\Roughshod\canyon-transfer\vista-life\Compare.html`. Use **Space** to flip, **S** to drag the divider and **G** for both. The player views use the normal camera. The close look moves the camera over the rim for inspection only.

| Windows launcher | Look for |
|---|---|
| `E:\Roughshod\canyon-transfer\vista-life\Play Ranch 10.cmd` | Room 6. The wind pump beside the water tower, two horses and a fence. [Watch the ranch](/mnt/e/Roughshod/canyon-transfer/vista-life/Checks/winranch10/Life.mp4). |
| `E:\Roughshod\canyon-transfer\vista-life\Play Cabin 2.cmd` | Room 5. Smoke drifts out of the stone flue. A fire burns on the dry bank. [Watch the cabin](/mnt/e/Roughshod/canyon-transfer/vista-life/Checks/wincabin2/Life.mp4). |
| `E:\Roughshod\canyon-transfer\vista-life\Play Ranch 2.cmd` | Opposite bank orientation. |
| `E:\Roughshod\canyon-transfer\vista-life\Play Cabin 10.cmd` | Check the chimney against the rock wall. |
| `E:\Roughshod\canyon-transfer\vista-life\Play Large Ranch 5.cmd` | Room 6 at 150% size with a second vista in room 2. |

Each launcher uses a copy of an inspection save with the local encounter cleared. The first four select a single composition. The last leaves all five eligible. The [four controls](short_development_mode.md#open-vistas) are independent. The master remains off by default. The mine and deep canyon stay deserted and the oasis keeps its existing planting and water.

The first rim capture showed distance fog turning the horses orange. Distant actors now use the same height-based haze as the lower valley. The mill tower joins the fixed shadow bake. The rotor uses the original axle and turns independently of that bake. Horses and the fire ring use contact shadows. The distant flames use the town fire attachment transforms. These cosmetic actors have no interaction, sound, damage, pathfinding or gameplay light slots.

**Verification.** Early review captures caught a fog uniform declared in the depth shader. Both builds were corrected and recaptured. [Seven Linux tests passed](/mnt/e/Roughshod/canyon-transfer/vista-life/Checks/tests.log), covering vistas, shadows, settings, Cactus Valley, the ford, camp and soil. [Five Windows and Linux comparisons](/mnt/e/Roughshod/canyon-transfer/vista-life/Checks/verify.log) matched placement after reload, simulation state apart from the view override and 2,520 targeting rays. Boss views matched exactly. Switching off all four effects restored the original player view with one exception. On Windows, seed 10 at the ranch differed by one red level in one pixel. Both silent clips decoded all 175 frames. [Browser checks](/mnt/e/Roughshod/canyon-transfer/vista-life/Checks/gallery.log) covered 35 pairs and all comparison controls. [All five launchers](/mnt/e/Roughshod/canyon-transfer/vista-life/Checks/launchers.log) verified their assets and private save copies.

### E7 · Rejected on 24 December 2026

The frontier settlement was removed at the user's request. Keep the five approved vista compositions. The shared Western assets remain available elsewhere.

### E8 · Continuous sandstone · 24 December 2026

**Previous terrain selected.** The player preferred the original walls and creek. The experiment remains off, including in E9. [Open the archived views](/mnt/e/Roughshod/canyon-transfer/vista-ridge/Compare.html) at `E:\Roughshod\canyon-transfer\vista-ridge\Compare.html`. Start with **Whole valley** and press **Space** to compare the rear ledges. **Downstream · 165%** shows the river from the playable rim. The wide, reverse and close views use inspection cameras.

| Windows launcher | Look for |
|---|---|
| `E:\Roughshod\canyon-transfer\vista-ridge\Play Ranch 10.cmd` | Room 6. The creek turns behind a spur on the right. |
| `E:\Roughshod\canyon-transfer\vista-ridge\Play Cabin 2.cmd` | Room 5. The creek bends to the left. |
| `E:\Roughshod\canyon-transfer\vista-ridge\Play Oasis 2.cmd` | The pool narrows as it leaves the valley. |
| `E:\Roughshod\canyon-transfer\vista-ridge\Play Deep Canyon 10.cmd` | Dry, layered gorge. |
| `E:\Roughshod\canyon-transfer\vista-ridge\Play Mine 2.cmd` | The boarded mine and the ledges above it. |
| `E:\Roughshod\canyon-transfer\vista-ridge\Play Large Ranch 5.cmd` | Room 6 at 150% size, with a second vista in room 2. |

Each launcher copies a private inspection save with a cleared local encounter. Open vistas and Continuous sandstone are enabled for these saves. Both switches remain off by default. [Game Tuning](short_development_mode.md#open-vistas) applies the new control live and saves it in the view profile.

The far side of the valley uses two projecting ridges and a saddle. They reshape the existing sandstone triangles before the ledges are cut. The near rim and the site selection stay fixed. A seeded subset of wet valleys also gains a bend. Water, foam and plants follow the same channel, and the foreground rock hides part of the continuous stream depending on the camera. The mine and deep canyon keep their dry floors. The playable river system is unchanged.

**Verification.** [Seven Linux tests passed](/mnt/e/Roughshod/canyon-transfer/vista-ridge/Checks/tests.log). With the option off and on, 15 seed and size combinations gave the same nine overlooks and six enclosed floors. Checks cover the playable rim, buried water ends, current direction, moving highlights, dry banks, shadow rendering, 4,096 settings combinations and legacy imports. [Six cases on both platforms](/mnt/e/Roughshod/canyon-transfer/vista-ridge/Checks/verify.log) preserved the simulation apart from the view override. All 3,024 targeting comparisons and all boss frames matched. Switching back restored the original player frames except for one pixel differing by one blue level on Linux at the seed 10 ranch. [Browser checks](/mnt/e/Roughshod/canyon-transfer/vista-ridge/Checks/gallery.log) covered 48 pairs. [Six launchers](/mnt/e/Roughshod/canyon-transfer/vista-ridge/Checks/launchers.log) passed their file and private save checks.

### E9 · Valley scale and the ranch · 24 December 2026

**Ready for visual review.** [Compare the three sizes](/mnt/e/Roughshod/canyon-transfer/vista-depth/Compare.html) at `E:\Roughshod\canyon-transfer\vista-depth\Compare.html`. **Ranch before & after** compares the previous two towers with the single turning windmill at the original scale. The ranch no longer places a water tower. The shared Synty asset remains available for other locations. Open vistas and E8 both stay off by default. The review saves turn on Open vistas only.

| Valley scale | Opening width | Reach from rim | Drop to bank | Drop into deep canyon |
|---|---:|---:|---:|---:|
| Original | 48 | 41 | 11.25 | 19.5 |
| Intimate | 38.4 | 33.2 | 7.65 | 13.26 |
| Expansive | 60 | 50.75 | 15 | 26 |

All dimensions are in world units. The width and reach describe the outer terrain cut. The sandstone shoulders narrow the visible opening. Deeper layers pick up additional haze. Buildings, horses and the playable room retain their size. The smaller bank recesses the wall behind the porch. The mine frame can step forward if its back posts land on the rock toe. Both sizes use their own bank contacts, water level and shadow coverage. The windmill still responds to its own switch.

**Varied** alternates sizes in a stable seed order after selecting sites. If the large cut would reach a neighbouring room, protected path, waterway, another overlook or an exposed edge of the sand plane, the original size remains. Seed 10, room 6 demonstrates this fallback. The gallery also includes room 6 of seed 5 at 150% size, where only the second overlook has space to expand.

| Windows launcher | Review |
|---|---|
| `E:\Roughshod\canyon-transfer\vista-depth\Play Intimate Ranch 2.cmd` | Room 5, near bank and single windmill |
| `E:\Roughshod\canyon-transfer\vista-depth\Play Expansive Ranch 2.cmd` | Same rim with more distance to the barn |
| `E:\Roughshod\canyon-transfer\vista-depth\Play Expansive Deep Canyon 2.cmd` | Lowest terraces and the circling eagle |
| `E:\Roughshod\canyon-transfer\vista-depth\Play Varied 5.cmd` | Small ranch in room 6 and wide oasis in room 2 |

The gallery gives the path for each selected size. Each launcher copies a private save with the local encounter cleared. [Game Tuning](short_development_mode.md#open-vistas) lets you apply the size live and save the choice for later runs.

**Verification.** [Seven Linux tests passed together](/mnt/e/Roughshod/canyon-transfer/vista-depth/Checks/tests.log). [Six Windows and Linux comparisons](/mnt/e/Roughshod/canyon-transfer/vista-depth/Checks/verify.log) covered live changes, restored profiles, save reloads, the two-site fallback and 6,048 matching targeting rays. The simulation matched apart from the view override. All boss frames matched exactly. Reverting the size restored the original player view except for two pixels differing by one colour level in Linux seed 5. [The gallery check](/mnt/e/Roughshod/canyon-transfer/vista-depth/Checks/gallery.log) covered 48 matched triples and the ranch comparison. [All 11 launchers](/mnt/e/Roughshod/canyon-transfer/vista-depth/Checks/launchers.log) passed their asset and private save checks.

The first short-bank probe exposed unsupported porches and a missing headframe. The placement corrections above passed the subsequent tests. An early incremental override test crashed after linking stale game objects. Rebuilding the dependent objects resolved it. Human scale approval remains open.

### E10 · Vista frequency and placement · 24 December 2026

**Measured and ready for review.** [Open the interactive comparison](/mnt/e/Roughshod/canyon-transfer/vista-floors/Review.html) at `E:\Roughshod\canyon-transfer\vista-floors\Review.html`. Start with **Cabin · 43** at **Player · 165%**. Switch between 75% and 76%, then lower the cap to one. The cabin closes and the ranch in room 2 stays visible. **Space** compares with the original wall. The grid below the pictures lets you inspect individual seeds at seven room sizes.

**Recommendation.** Keep the chance at **100%** and the cap at **two** when Open vistas is enabled. At the usual 110% room scale, suitable terrain already limits openings to 39 of 100 first floors. A 50% chance reduces that to 17. Larger rooms support more openings. Use [Vista chance](short_development_mode.md#open-vistas) to reduce frequency without widening the terrain cut or moving a room. Open vistas remains **off by default** pending review. E8 stays off and the valley scale stays Original.

| Room scale | Nominal tiles | Enclosed | One vista | Two vistas |
|---:|---:|---:|---:|---:|
| 75% | 10 | 96 | 4 | 0 |
| 75% | 14–18 | 86 | 14 | 0 |
| 100% | 14–18 | 63 | 33 | 4 |
| **110%** | **14–18** | **61** | **32** | **7** |
| 125% | 14–18 | 40 | 43 | 17 |
| 150% | 14–18 | 25 | 44 | 31 |
| 150% | 20 | 6 | 49 | 45 |

Each row covers the same first-floor seeds 1–100 with nine rooms, route length 0.26, all five landscapes, Original scale, 100% chance and a cap of two. These are sample counts. The [700 measurements](/mnt/e/Roughshod/canyon-transfer/vista-floors/Checks/floors.csv) matched the [previous placements](/mnt/e/Roughshod/canyon-transfer/vista-floors/Checks/baseline.csv) by room, composition, lip and outward direction at CSV precision. The [427 vistas](/mnt/e/Roughshod/canyon-transfer/vista-floors/Checks/distribution.log) included 86 cabins, 83 ranches, 76 mines, 93 oases and 89 canyons. All 104 two-vista floors had distinct, separate scenes. No site occupied the entrance, a secret room or a boss room. All 377 floors without safe sites remained enclosed.

| Windows launcher | Where the private save opens |
|---|---|
| `E:\Roughshod\canyon-transfer\vista-floors\Play Ranch 43.cmd` | Room 2, first vista at 76% |
| `E:\Roughshod\canyon-transfer\vista-floors\Play Cabin 43.cmd` | Room 6, second vista at 76% |
| `E:\Roughshod\canyon-transfer\vista-floors\Play Cabin 72.cmd` | Room 6, one vista at 71% |
| `E:\Roughshod\canyon-transfer\vista-floors\Play Enclosed 42.cmd` | Room 2, no safe site even at 100% |

Each save enables Open vistas at its seed's threshold with a cap of two. The local encounter is cleared for inspection. The controls in the HTML replay the measurements and matched Windows captures. Use Game Tuning to change the game.

**Verification.** [Seven Linux tests passed](/mnt/e/Roughshod/canyon-transfer/vista-floors/Checks/tests.log). [Windows and Linux checks](/mnt/e/Roughshod/canyon-transfer/vista-floors/Checks/verify.log) covered seeds 42, 43 and 72 across six settings. All 10,080 targeting comparisons and eight save reloads passed. The encoded simulation matched after excluding the View override. Closing all sites removed the vista shadows, streams and actors. Of [84 image pairs expected to match](/mnt/e/Roughshod/canyon-transfer/vista-floors/Checks/pixels.tsv), 67 matched exactly. The other 17 differed by one colour level in at most ten pixels per pair, including some Linux boss frames. [All four launchers](/mnt/e/Roughshod/canyon-transfer/vista-floors/Checks/launchers.log) passed their asset and private-copy checks. The [browser review](/mnt/e/Roughshod/canyon-transfer/vista-floors/Checks/gallery.log) decoded all 66 captures.

To repeat the full scan from the repository root, run `/home/kambo/workspace/DeathWard/build/deathward_canyon_travel_tests --vista-distribution 1 100`. The regular vista test checks the same rules on a smaller sample. Next after review is **D2 · Dry river basin**.

### Wider and connected valleys · 24 December 2026

**Accepted on 24 December.** [Open the matched views](/mnt/e/Roughshod/canyon-transfer/vista-join/Compare.html) at `E:\Roughshod\canyon-transfer\vista-join\Compare.html`. Start with **43 · Ranch and cabin → Overhead**. Press **1** for the E10 terrain, **2** for Wide and **3** to enable connections too. Press **S** to drag a divider across the image. The gallery also includes both player views, a side angle and boss-room controls.

**Wide** increases the outer opening from 48 to 54 world units and its reach from 41 to 45.875. The bed stays at its original depth. Each site can fall back to its previous size independently. **Join nearby vistas** is a separate live [Game Tuning setting](short_development_mode.md#open-vistas). Existing profiles keep Original scale and separate sites. The switches and private review saves leave the original gameplay graph, targeting mesh and encounter boundaries intact.

After both sites are chosen, the renderer checks whether their facing directions, depth and separation support a shared lower valley. The proposed cut must stay inside the surveyed sandstone and clear rooms, routes, both river types, hidden entrances and raised shelves. If it fits, both ends use the same height field across the dividing ridge. A wet pair uses one spring and a continuous strip of water with downstream highlights. Beside a mine, the stream ends in a pool and the shared bank continues dry. The shared valley remains inaccessible.

| Windows launcher | What to inspect |
|---|---|
| `E:\Roughshod\canyon-transfer\vista-join\Play Ranch 43.cmd` | Room 2, upstream waterfall and windmill |
| `E:\Roughshod\canyon-transfer\vista-join\Play Cabin 43.cmd` | Room 6, lower bend of the same creek |
| `E:\Roughshod\canyon-transfer\vista-join\Play Ranch 100.cmd` | End of the wet bank beside the dry wash |
| `E:\Roughshod\canyon-transfer\vista-join\Play Mine 100.cmd` | The mine side of the same valley |
| `E:\Roughshod\canyon-transfer\vista-join\Play Cabin 72.cmd` | A single tight site that retains Original |
| `E:\Roughshod\canyon-transfer\vista-join\Play Ranch 87.cmd` | Two incompatible sites retain the dividing cliffs |
| `E:\Roughshod\canyon-transfer\vista-join\Play Oasis 87.cmd` | Check the wider oasis on the opposite side |

**Coverage.** In [the 104 two-site floors from E10](/mnt/e/Roughshod/canyon-transfer/vista-join/Checks/pairs.csv), 159 of 208 openings had room to widen. Twenty pairs joined, including 11 continuous creeks. The remaining 84 kept their dividing rock. The sweep sampled the shared bed and water centre lines and checked the orientation of the water strips. It found no breaks or reversed sections. The subsequent seed 100 review exposed a pointed end on the dry side. The final version rounds the terminal pool. This change only affects a wet bank joined to a dry one.

**Verification.** [All seven focused tests passed](/mnt/e/Roughshod/canyon-transfer/vista-join/Checks/tests-last.log). Rechecking the nine mixed pairs after rounding the pool reproduced the same placements and terrain checks. [Native runs](/mnt/e/Roughshod/canyon-transfer/vista-join/Checks/verify.log) covered Windows seeds 43, 72, 87 and 100 plus Linux seed 43. All 4,536 targeting comparisons and nine save reloads passed. The encoded simulation matched after excluding the View override. Ten of [13 control image pairs](/mnt/e/Roughshod/canyon-transfer/vista-join/Checks/pixels.csv) matched exactly. The others differed by a single colour level in one or two pixels. Seed 72 initially seemed likely to widen. The placement check confirmed it had to retain the original bank. The [browser checks](/mnt/e/Roughshod/canyon-transfer/vista-join/Checks/gallery.log) covered 111 captures in 37 matched triples and all [seven Windows launchers](/mnt/e/Roughshod/canyon-transfer/vista-join/Checks/launchers.log) passed their asset and private-copy checks.

**Windows preview repair.** The final pool change invalidated five preview saves for seeds 43, 72 and 87. The original launcher checks verified files and copies but missed the build mismatch. After a rebuild, regenerate all preview saves with the matching Windows review executable. The [seven launcher checks](/mnt/e/Roughshod/canyon-transfer/vista-join/Checks/startup/verified.log) now check the saved build ID against the executable. An [old checkpoint failed that check](/mnt/e/Roughshod/canyon-transfer/vista-join/Checks/startup/rejected.log) as expected. Running [Play Ranch 43.cmd](/mnt/e/Roughshod/canyon-transfer/vista-join/Play%20Ranch%2043.cmd) opened [the paused ranch on floor 1](/mnt/e/Roughshod/canyon-transfer/vista-join/Checks/startup/game.png). Each launch writes `E:\Roughshod\canyon-transfer\vista-join\sessions\<session>\game.log` and shows the log path if startup fails.

To recreate the seven Windows launchers after exporting the checkpoints, run `python3 /home/kambo/workspace/DeathWard/scripts/vista-join-launchers.py /mnt/e/Roughshod/canyon-transfer/vista-join` in WSL. The generated files matched all seven tested launchers byte for byte. The executable, saves and review images stay on E:.

### Five landscapes · 24 December 2026

**Preview 5 was accepted on 24 December.** [Open the matched views](/mnt/e/Roughshod/canyon-transfer/vista-scenes/Compare.html) at `E:\Roughshod\canyon-transfer\vista-scenes\Compare.html`. Use the arrow keys to change scenes, **Space** to restore the enclosing wall and **G** to compare both. Seeds 10 and 2 also have the approved valley at the same camera. Seed 5 shows two different overlooks on a single larger floor.

| Windows launcher | What to inspect |
|---|---|
| `E:\Roughshod\canyon-transfer\vista-scenes\Play Mine 10.cmd` | Room 6. The blocked entrance sits in its original Synty rock surround. A timber tower, shed and stockpile share the yard. No tracks or mining carts. |
| `E:\Roughshod\canyon-transfer\vista-scenes\Play Oasis 10.cmd` | Room 6. The normal animated spring widens into a pool below desert trees and reeds. |
| `E:\Roughshod\canyon-transfer\vista-scenes\Play Canyon 10.cmd` | Room 6. Look down past the sandstone towers toward the dry channel and watch the eagle circle. |
| `E:\Roughshod\canyon-transfer\vista-scenes\Play Mine 2.cmd` | Room 5. Check the tunnel against the opposite cliff orientation. |
| `E:\Roughshod\canyon-transfer\vista-scenes\Play Oasis 2.cmd` | Room 5. Sunlit pool and planted far shore. |
| `E:\Roughshod\canyon-transfer\vista-scenes\Play Canyon 2.cmd` | Room 5. Check the rock layers at the rim and the far side of the drop. |
| `E:\Roughshod\canyon-transfer\vista-scenes\Play Two vistas 5 - Ranch.cmd` | Room 6 on a 150% floor with the nominal room range fixed at 20 tiles. |
| `E:\Roughshod\canyon-transfer\vista-scenes\Play Two vistas 5 - Oasis.cmd` | Room 2 on that same layout. |

Each launcher copies a private save with the local fight cleared. The first six isolate one landscape for inspection. The last two leave all five eligible. [The editor controls](short_development_mode.md#open-vistas) apply in place and save with the View profile. The master stays off by default. When enabled the floor gets up to two distinct landscapes from the selected set. Placement uses a private seeded draw after the rim checks. The cuts require separate rooms and nonoverlapping footprints. The original ground, movement, targeting, rivers, routes, secret sites and boss areas retain their gameplay boundaries. A single optional animated eagle favours the deep canyon.

The first mine render failed the footing check. The portal now follows the actual rock toe until both posts have support. The first oasis used pine clumps with some trunks in the water. It now uses separate desert trees with bank clearance. After changing the trees, two older test binaries rejected the new asset table. The rebuilt [six focused Linux suites](/mnt/e/Roughshod/canyon-transfer/vista-scenes/Checks/final-tests.log) pass, including the two simultaneous shadow maps and currents, live limit reduction, scene preferences and export. The moving-camera test found zero changed shadow samples out of 87,567 at each step. The earlier playable-river map issue below remains separate.

[Eight Windows and Linux comparisons](/mnt/e/Roughshod/canyon-transfer/vista-scenes/Checks/verify.log) matched placement and 252 targeting rays per case on each platform. Saves reopened and simulation was unchanged apart from the View profile. The boss frame at 165% and the restored wall matched the original frame on each platform. The [gallery check](/mnt/e/Roughshod/canyon-transfer/vista-scenes/Checks/gallery.log) loaded 60 image pairs. The [Windows launcher checks](/mnt/e/Roughshod/canyon-transfer/vista-scenes/Checks/launchers.log) verified private save copies. Performance on the exhibition laptops remains unverified.

### Matching the playable river · 23 December 2026

**Preview 4 was accepted and committed as `8d24fb5d`.** It keeps the valley and buildings from preview 3. [Compare the two creek treatments](/mnt/e/Roughshod/canyon-transfer/open-vistas-4/Compare.html) at `E:\Roughshod\canyon-transfer\open-vistas-4\Compare.html`. Press **R** for a side-by-side view with the [playable river at the seed 72 bridge](/mnt/e/Roughshod/canyon-transfer/open-vistas-4/Images/river.png). Press **R** again to return to the two creek versions. **Space** switches between the two panels. The gallery uses still frames. The launchers show the moving water.

| Windows launcher | Look for |
|---|---|
| `E:\Roughshod\canyon-transfer\open-vistas-4\Play Valley 10.cmd` | Current passing the barn from shadow into sunlight |
| `E:\Roughshod\canyon-transfer\open-vistas-4\Play Valley 2.cmd` | Opposite direction of flow below the cabin |
| `E:\Roughshod\canyon-transfer\open-vistas-4\Play Valley 72.cmd` | Waterfall, spray and the bend at the western rim |
| `E:\Roughshod\canyon-transfer\open-vistas-4\Play Valley 34.cmd` | Shallows along the northern bank |

The first creek used shader stripes that bent with the channel, a broad shallow gradient and static foam. The creek and the playable ford now share `canyonWaterPalette`, the reflections from `layoutFord` and the scene-clock animation in `RiverMotion`. The current runs from the cliff spring toward the outlet on either bank. Moving highlights have straight edges and shrink at the wrap. Eleven streaks descend the rock face and 44 foam pieces bob at the base.

The creek remains inaccessible. Its banks supply a visual depth ramp in place of a playable depth field. The narrower setting uses 71% highlight size, keeps the fixed landscape shadow and limits the orange distance haze over water. Nothing is added to the navigable river, boat routes or collision model.

An [initial corner sweep](/mnt/e/Roughshod/canyon-transfer/open-vistas-4/Checks/banks-first.log) found that highlights could cross a bend by up to 0.49 metres. The course now reserves room for the corners using the nearest segment on either bank. [Repeating the 20-second sweep](/mnt/e/Roughshod/canyon-transfer/open-vistas-4/Checks/banks.log) sampled 600 poses per seed with no vertices outside the tested banks. The [terrain regression](/mnt/e/Roughshod/canyon-transfer/open-vistas-4/Checks/vistas-final.log) checks both directions, corner placement, structures and the closed fallback. [Six Linux comparisons of the playable ford](/mnt/e/Roughshod/canyon-transfer/open-vistas-4/Checks/ford.log) across seeds 10, 2 and 72 found four identical frames and two with one pixel differing by one level.

[Renderer checks](/mnt/e/Roughshod/canyon-transfer/open-vistas-4/Checks/render.log) verified movement in all three groups of vertices, exact return to the same pose at the same clock time, shadow stability and cleanup when switched off. Seed 10 has 340 highlights, 65 of them pale mint. The canoe and soil suites passed, as did [ford geometry](/mnt/e/Roughshod/canyon-transfer/open-vistas-4/Checks/terrain.log). The existing `canyon_river_map` failure on seed 6, 15 rooms at 110%, still reports 22 exposed deep samples behind the playable falls. This predates the vista work. The original river terrain is unchanged.

[Sunlit water samples on seed 72](/mnt/e/Roughshod/canyon-transfer/open-vistas-4/Checks/palette.log) show the effect of removing the orange haze over the creek. The most frequent RGB in the sampled patch moved from (95, 120, 115) to (60, 113, 115). The bridge patch measured (49, 109, 114). The art and animation are shared. Local light, depth and shadow still vary by location.

[Windows and Linux checks on seed 10](/mnt/e/Roughshod/canyon-transfer/open-vistas-4/Checks/verify10.log) and the corresponding checks on [2](/mnt/e/Roughshod/canyon-transfer/open-vistas-4/Checks/verify2.log), [72](/mnt/e/Roughshod/canyon-transfer/open-vistas-4/Checks/verify72.log) and [34](/mnt/e/Roughshod/canyon-transfer/open-vistas-4/Checks/verify34.log) matched the sites and 252 targeting rays per overlook. Saves reopened successfully. The original view returned exactly on disable, and boss views at normal zoom were identical. [Seed 42](/mnt/e/Roughshod/canyon-transfer/open-vistas-4/Checks/verify42.log) stayed closed on both platforms. The [fixed-camera bank sample](/mnt/e/Roughshod/canyon-transfer/open-vistas-4/Checks/motion.log) varied by at most four levels in a channel. The [gallery controls](/mnt/e/Roughshod/canyon-transfer/open-vistas-4/Checks/browser.log) and [four Windows save copies](/mnt/e/Roughshod/canyon-transfer/open-vistas-4/Checks/launchers.log) passed their checks.

### The creek below · 23 December 2026

**Preview 3 is retained for comparison.** [Open the 16 matched views](/mnt/e/Roughshod/canyon-transfer/open-vistas-3/Compare.html) at `E:\Roughshod\canyon-transfer\open-vistas-3\Compare.html`. Press **Space** to switch between the previous dry ravine and the new valley, **G** for both, or **Full valley ↗** for a wider view of the current seed. **Play shadow test** shows the approach at 192%.

Each launcher starts a private copy of a short-development save at 165% with the local fight cleared. Walk toward the rim and back. Try a turn with the camera to check the joins.

| Windows launcher | Where to look |
|---|---|
| `E:\Roughshod\canyon-transfer\open-vistas-3\Play Valley 10.cmd` | Room 6. Look across the bend toward the waterfall, barn and water tower. |
| `E:\Roughshod\canyon-transfer\open-vistas-3\Play Valley 2.cmd` | Room 5. The cabin porch faces the water. Zoom out to see the two ends of the rim. |
| `E:\Roughshod\canyon-transfer\open-vistas-3\Play Valley 72.cmd` | Room 6. Check the western ledge against the barn and the far bank. |
| `E:\Roughshod\canyon-transfer\open-vistas-3\Play Valley 34.cmd` | Room 5. Check the cabin and the northern rim. |

The [flat valley floor](/mnt/e/Roughshod/canyon-transfer/open-vistas-3/Checks/area.log), measured from the sand triangles before water and props, is 2.19–2.34 times its previous area across these four seeds. Sandstone shelves frame the bend. Rocks and clumps of plants follow the banks, with sparser growth on dry ground. Vegetation follows the existing density setting. The creek uses the ford's waterfall pieces, angular moving highlights, descending streaks and faceted foam. The foam here is static. The creek and buildings are scenery below the room. They add no routes, boat stops, combat space or changes to playable rivers.

There are two seeded arrangements using the existing Synty assets. A cabin has a porch and woodpile. A barn has a raised water tank. The building and each yard prop must pass a 25-point check for flat, dry ground. Unsupported pieces are skipped. The [terrain tests](/mnt/e/Roughshod/canyon-transfer/open-vistas-3/Checks/vista-test.log) found six cabins and three barns across 15 layouts. Six layouts stayed enclosed. Tight zoom can crop the roof. The ends of the rim and how the buildings sit against the cliffs still need visual review.

**Verification.** [Autoplay](/mnt/e/Roughshod/canyon-transfer/open-vistas-3/Checks/simulation.log) matched the previous preview through floor completion on seeds 10, 72 and 2. The [locked camera animation check](/mnt/e/Roughshod/canyon-transfer/open-vistas-3/Checks/water.log) compares 0 and 1.25 seconds with identical camera and player positions. An earlier pair with different targets was discarded. [Shadow checks](/mnt/e/Roughshod/canyon-transfer/open-vistas-3/Checks/shadows.log) and the [seed 10 approach](/mnt/e/Roughshod/canyon-transfer/open-vistas-3/Checks/motion.log) found no large jumps in the sampled bank. [Ford, road and override tests](/mnt/e/Roughshod/canyon-transfer/open-vistas-3/Checks/related.log) also passed.

Windows and Linux [captures](/mnt/e/Roughshod/canyon-transfer/open-vistas-3/Checks/visual.log) matched the sites and 252 targeting rays per active site. Normal boss views were identical. One Windows pixel changed by one level after disabling the view on seed 2 and matched on repeat. A Linux wide boss view on [seed 34](/mnt/e/Roughshod/canyon-transfer/open-vistas-3/Checks/visual-repeat34.log) differed by two levels at one pixel and matched on repeat. The [seed 2 repeat](/mnt/e/Roughshod/canyon-transfer/open-vistas-3/Checks/visual-repeat2.log) still fails strict equality at the wide angle. [Unchanged-setting controls](/mnt/e/Roughshod/canyon-transfer/open-vistas-3/Checks/wide-controls.log) reproduce the same one-level differences at the same pixels. The [gallery](/mnt/e/Roughshod/canyon-transfer/open-vistas-3/Checks/browser.log) and [launcher save copies](/mnt/e/Roughshod/canyon-transfer/open-vistas-3/Checks/launchers.log) passed their checks.

### Sandstone and shadows · 23 December 2026

The revised preview uses the same shelf heights, colour bands and ledge proportions as the surrounding canyon. The sand below the drop uses the room's ground texture, grain and soil colour. The ridges curve down from the existing rim. Each adjoining pair of triangles shares the contour cuts even when their edges run in opposite directions. A smoother slope at the lip reduces a long crease visible on seed 72. Some narrow rock facets remain visible at oblique angles.

The original shadow camera followed the player. Its 38-unit coverage ended across the far bank, so moving a few steps could cut a dark wedge out of the sand. The revised renderer draws fixed rock shadows into a separate 1536 × 1536 depth texture once per terrain build on floors with an overlook. Both banks stay in its projection. The rim blends into the existing player shadows. Turning the option off frees the texture.

**Review the revised rim**

- [Compare the first and revised previews](/mnt/e/Roughshod/canyon-transfer/open-vistas-2/Compare.html) at `E:\Roughshod\canyon-transfer\open-vistas-2\Compare.html`. The first view shows seed 10 at 192%. **Play shadow test** holds the camera still while cycling through four player positions from 7 to 1.5 metres behind the lip and back. Press Space to switch versions, G to see both, or the arrow keys to change views.
- `E:\Roughshod\canyon-transfer\open-vistas-2\Play Rim 10.cmd` starts in room 6 near the reported shadow edge. Walk toward the rim and back. The launcher starts at 165%. Zoom to 192% to match the first gallery view.
- `E:\Roughshod\canyon-transfer\open-vistas-2\Play Rim 2.cmd` faces the wash directly in room 5. Turn around to see the ledges beneath the player.
- `E:\Roughshod\canyon-transfer\open-vistas-2\Play Rim 72.cmd` looks along the western rim of room 6.
- `E:\Roughshod\canyon-transfer\open-vistas-2\Play Rim 34.cmd` shows the northern side of room 5 above the wreck.

Each launcher creates a private copy of a development save with the local fight cleared and the preview enabled. In a regular expedition the [live setting](short_development_mode.md#open-vistas) still defaults to Off. Visual approval is pending.

**Checks on the revised rim.** The [fixed-camera test](/mnt/e/Roughshod/canyon-transfer/open-vistas-2/Checks/motion.log) measured a 340 × 325 patch of the far bank on seed 10 at 192% zoom. Across four player positions, 12,121 of 110,500 pixels in the first Windows preview varied by more than 32 levels in a colour channel. The revised Windows and Linux captures both had zero such pixels. The largest change was four levels. The original maximum was 65. The figures apply only to the sampled bank.

The [geometry suite](/mnt/e/Roughshod/canyon-transfer/open-vistas-2/Checks/vista-test.log) checks shared cuts, projected area, the sand opening and protected areas. An early bend in the near wall dipped under intact sand. Moving that bend away from the rim fixed the failing case. Nine of fifteen layouts opened onto the ravine, and the other six kept their original walls. [Autoplay](/mnt/e/Roughshod/canyon-transfer/open-vistas-2/Checks/simulation.log) matched the first preview's full input traces on seeds 10, 72 and 2 through completion at 11,524, 10,957 and 5,258 ticks.

The [renderer test](/mnt/e/Roughshod/canyon-transfer/open-vistas-2/Checks/shadows.log) follows the approach and retreat, checks that the depth texture stays allocated during movement and verifies release on disable. The [soil test](/mnt/e/Roughshod/canyon-transfer/open-vistas-2/Checks/soil.log) covers all 17 styles with ground detail on and off. The gallery test opened 32 images and exercised the shadow loop. The four Windows launchers passed their private save copy checks.

Windows and Linux [matched the four sites](/mnt/e/Roughshod/canyon-transfer/open-vistas-2/Checks/visual.log) and 252 targeting rays per site. Disabling the preview restored the original frame exactly at all four overlooks. Boss views at gameplay zoom matched, and all differences in wide shots lay outside the boss boundaries. The first Windows comparison on seed 42, which has no overlook, failed strict equality on two shrub pixels by at most two colour levels. [Repeated captures with the same setting](/mnt/e/Roughshod/canyon-transfer/open-vistas-2/Checks/repeat42-pixels.log) also varied by up to two levels. The [repeat on/off comparison](/mnt/e/Roughshod/canyon-transfer/open-vistas-2/Checks/visual-repeat.log) passed strict equality on both platforms. Evidence is under `E:\Roughshod\canyon-transfer\open-vistas-2\Checks`.

### First dry ravine preview · 23 December 2026

[Open vistas](short_development_mode.md#open-vistas) is an independent, live, exportable switch. Leave it off to retain the accepted enclosing cliffs. This first study covers a deep dry canyon. Distant waterfalls, railway bridges and views into another playable room remain ideas.

The renderer tries nine directions on eligible ground-level outer clearings. It favours the far side of the normal camera and looks for a continuous rock shelf, a clear approach and space behind the lip. It skips the entrance, raised and special rooms, hidden routes, boss room, roads and both river types. It accepts at most one site per floor. The choice depends on the actual generated layout and consumes no gameplay random draws.

The near edge retains the original contact surface. Only the displayed sandstone descends into the ravine, about twelve metres deep. Reusing the floor’s mesa triangles and the Synty rock mesh gives the far side smaller outcrops and debris. Plants rooted on the removed shelves and their attached leaves are hidden as a group. The original room graph, collision field and interaction surfaces remain intact. Toggling the effect restores the same layout without regenerating the floor.

The first version revealed the flat backdrop three metres below ground. The preview moves it beneath the deepest shelf on a floor with a vista. The first rim also hid the valley at gameplay zoom. Narrowing the ledge and keeping some contrast below the normal fog limit made the far wall visible. The 8% background lift elsewhere remains unchanged.

**First Windows preview**

- [16 matched views](/mnt/e/Roughshod/canyon-transfer/open-vistas/Compare.html) at `E:\Roughshod\canyon-transfer\open-vistas\Compare.html`. Press Space to switch between the original and the preview, G for both, and the arrows to change cameras.
- `E:\Roughshod\canyon-transfer\open-vistas\Play Vista 2.cmd` starts facing across the wash in room 5. Try turning the camera halfway around to see the drop back toward the ledge.
- `E:\Roughshod\canyon-transfer\open-vistas\Play Vista 72.cmd` looks along the western rim of room 6.
- `E:\Roughshod\canyon-transfer\open-vistas\Play Vista 34.cmd` shows the northern side of room 5.
- `E:\Roughshod\canyon-transfer\open-vistas\Play Vista 10.cmd` gives an oblique view in room 6.

Each launcher copies a private inspection save with Open vistas enabled and the local encounter cleared. Use `--mute` for silent playback. Seed 42 at 110% room scale shows the fallback in the gallery. No site fits there. At 150% a different shelf qualifies.

**Checks.** Windows and Linux builds passed. Across seeds 2, 10, 34, 42 and 72 at 75%, 110% and 150% room scale, nine layouts had a suitable shelf and six stayed enclosed. The geometry test checks clearance, movement into the rim, the bounds of the sand mask and conflicts with a road or river. The existing wagon and scenery suite passed. The override suite covered all 64 combinations of the five scenes and the vista switch. Linux autoplay with the switch enabled matched the previous gameplay traces through floor completion on seeds 2, 42 and 72 at 5,258, 10,872 and 10,957 ticks.

Both platforms chose the same coordinates on the four preview floors. Each checkpoint reloaded on clear ground, and all 252 scenery picks per site matched across four camera angles. Turning the switch off restored the original gameplay frame exactly. Seed 42 at 110% matched with the switch on and off. The gallery test opened all 32 images and exercised the controls. The launcher checks verified private save copies. The native capture program loaded the saves directly.

The initial sand cut split triangles across the whole floor and shifted the colour of the ground in the seed 34 boss room. The shader now clips just the patch beneath the ravine, keeping the original sand vertices and shore colours. The final gameplay views of all four boss rooms matched pixel for pixel on each platform. At the wider camera setting, seeds 2 and 34 matched across the entire frame. The wide view on seed 10 also sees the neighbouring cliff. On seed 72 one or two pixels near the top changed by one colour level. All differences fell outside the projected boss room bounds. See [visual measurements](/mnt/e/Roughshod/canyon-transfer/open-vistas/Checks/visual.log) and [trace hashes](/mnt/e/Roughshod/canyon-transfer/open-vistas/Checks/simulation.log) in `E:\Roughshod\canyon-transfer\open-vistas\Checks`. Visual approval is pending.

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

**Checkpoint.** Commit `85f5f960` includes the approved canyon work through F2. Nine focused Linux tests and the Windows override and elevated-room suites passed. Windows autoplay also matched its previous traces for both seeds. The committed scenery is playable with `E:\Roughshod\canyon-transfer\continuous-creeks-f3\Play Stones 42.cmd` or `E:\Roughshod\canyon-transfer\continuous-creeks-f3\Play Stones 72.cmd`.

### F3. One dry creek through three rooms

**23 December 2026 · B integrated and accepted.** Use **Esc → Game Tuning → View → Scenery → Continuous dry creeks**. The switch defaults to On, applies live and survives Save and Open. The [tuning guide](short_development_mode.md#continuous-dry-creeks) explains the export key and fallback.

- [Compare the live switch](/mnt/e/Roughshod/canyon-transfer/creek-bends/Compare.html) at `E:\Roughshod\canyon-transfer\creek-bends\Compare.html`. Use **Space** for before and after or **G** for both. The gallery keys only affect this page.
- Start `E:\Roughshod\canyon-transfer\creek-bends\Play Creek 26.cmd` for the clay bend in room 2. Start `E:\Roughshod\canyon-transfer\creek-bends\Play Creek 42.cmd` for the gravel bend in room 6. These launchers use the main game and separate saves.

One creek can span two passages. The first creek keeps its original material. A second passage must be unused and reach a room without another creek. Disabling continuous creeks restores the original endpoints. Off or zero creek limits prevent extensions. The earlier preview used only Automatic placement. The integrated version also respects manual limits, reach and setbacks.

**Integration checks.** See `E:\Roughshod\canyon-transfer\creek-bends\Checks`. The placement sweep matched B on all 72 runs, including stone positions, channel widths and sediment strengths. It also checked 11 variations per run. Of the 60 nine-room seeds at 110%, 25 had a bend. The editor applied Off, On and Off, reloaded exported profiles and reset the original floor. The save comparison verifies the exported settings separately, then checks the remaining serialized gameplay state. Of 32 matched Linux captures, 27 agreed exactly and five differed by one 8-bit level in at most four color components. The first Linux view on each seed returned exactly when disabled. All 16 Windows frames matched the earlier review. On the Windows switch back to Off, seed 26 matched exactly and seed 42 differed by one level in one component. Both platforms reproduced their original gameplay traces for seeds 26 and 42, including a separate seed 42 run with the exported Off profile.

**22 December 2026 · Earlier comparison.** On a suitable corner, extend one existing creek through a second dry passage. The wash follows the outside of the shared clearing and keeps the original clay or gravel surface. The room center, road, river, landslides, arch, elevation and hidden passages stay protected. The original plants and stone groups keep their positions. The study uses Automatic creek placement and leaves other limits alone.

- Open [the 16 matched views](/mnt/e/Roughshod/canyon-transfer/continuous-creeks-f3/Compare.html) at `E:\Roughshod\canyon-transfer\continuous-creeks-f3\Compare.html`. Views 01 and 02 show the two surfaces. Press **G** for the grid, **Space** for before and after, or use the arrow keys to advance.
- Run `E:\Roughshod\canyon-transfer\continuous-creeks-f3\Play Creek 26.cmd` for the clay bend in room 2 between rooms 8 and 6. Run `E:\Roughshod\canyon-transfer\continuous-creeks-f3\Play Creek 42.cmd` for the gravel bend in room 6 between rooms 2 and 5. Each launcher creates a separate save. Press **M**, enable **Dev Reveal Map**, select the room and press **T**.
- In the preview, **0** restores the committed scenery, **7** selects A (tight bend) and **8** selects B (sweeping bend, initial view). B blends the approach on both sides of the corner. If no smooth path fits, the preview tries the tighter turn. If neither fits, it keeps the original creek. These comparison keys are temporary. Switching can briefly pause rendering.

**Checks.** In `E:\Roughshod\canyon-transfer\continuous-creeks-f3\Checks`, the sweep found a bend on 25 of the first 60 nine-room seeds at 110%. Twelve more runs varied room size and count on seeds 26 and 42. The first test incorrectly rejected zero-strength samples where B fades the old ends. The corrected check permits zero and rejects the opposite material. Across 72 runs, 32 had room for B. All passed the protected center, road, water and continuity checks.

The renderer compared 12 views per seed on Linux and four per seed on Windows. The first frame on each seed and platform returned exactly after switching back. The two seeds retained all 14,178 and 13,277 scenery placements respectively and the same serialized gameplay state. After an interrupted capture process, a separate seed 26 rerun matched 34 of 37 frames exactly. The other three differed by one level in three color components each. Headless autoplay matched the committed per-platform traces on both seeds, finishing in 12,544 and 10,872 ticks. These traces check simulation only.

### F4. Mine approaches

**23 December 2026 · Current version.** The decorative ore cart and the entire hoist setup are removed. A rock wall alone gives the pulley no job to do. The approach keeps the existing timber stack, crate and lantern. A pan and open wooden box can appear in the preceding clearing. Both groups need clear ground at a cliff along a public route to the rail yard. The planner skips hidden and locked passages.

**Decoration principle.** Start with a location and an event that could plausibly have happened there. Check how the objects arrived, what they were used for and where they would have come to rest. Leave the space clear when the terrain does not explain the scene.

**Leave the boss room unchanged.** Its connected rails, entrances, pits, encounter and rewards stay in place until the planned move underground. The approach has no siding. Ordinary canyon scenery also omits isolated decorative rail segments, even when Mine approach is off. The wagon road stays in place. The new props fade when they hide the player, cast shadows and have no collision or interaction.

**Esc → Game Tuning → View → Scenery → Mine approach** defaults to **On**. Apply it live, then use Save and Open to reuse the setting. The optional key is `settings.view.mine_approach`. See the [tuning guide](short_development_mode.md#mine-approach).

- [Decoration ideas and in-game comparison](/mnt/e/Roughshod/canyon-transfer/mine-supplies/Ideas.html) at `E:\Roughshod\canyon-transfer\mine-supplies\Ideas.html`. The Game change tab compares the same view on seed 19. The other tabs show 15 model previews and 514 source FBX filenames from Frontier, Western and Town, excluding dedicated collision folders.
- `E:\Roughshod\canyon-transfer\mine-supplies\Play Mine 10.cmd` starts at the timber stack in room 7. `E:\Roughshod\canyon-transfer\mine-supplies\Play Mine 19.cmd` starts beside the pan in room 6 and also accepts `timbers` for room 8. Both start from isolated floor-three saves with the inspection rooms cleared. Press **Esc** to resume.
- **Follow-up.** The [wagon and debris](#wagon-wreck-and-flood-debris), [washing station](#riverbank-washing-station), [sheltered camp](#last-nights-camp) and [watering stop](#watering-stop) are in the game.

**Checks.** Windows and Linux captures on seeds 10 and 19 put the remaining equipment at the same positions and elevations as the previous build. Toggling the setting left the boss views identical. At the former hoist site the largest difference was one color level on one Linux view. All three Windows checkpoints reopened. The six-layout Linux rail check passed including blocked, secret and flattened controls. The test translation unit used `-O0` with release game objects. See `E:\Roughshod\canyon-transfer\mine-supplies\Checks`.

**Historical cliffside revision.** The earlier comparison at `E:\Roughshod\canyon-transfer\mine-worksites\Compare.html` shows the now-retired loaded cart under a hoist. The following evidence describes that build.

**Enemy identification.** The smaller cart still visible in the open on seed 10 is a ranged enemy. View 7 shows this actor in both versions. The combat check below the comparison hides the room’s residents for one frame to isolate the static props. The enemy model and behavior are unchanged.

**Cliffside checks.** See `E:\Roughshod\canyon-transfer\mine-worksites\Checks`. The 16 pairs use the same camera and player positions in the two builds. The browser check covers full-size images, controls, four window sizes and the combat example. A clean Blender 4.5 export reproduced all five Frontier meshes byte for byte.

Both platforms rendered the same five pieces on seed 10 and eight on seed 19, with matching positions and heights. Turning the equipment off again restored the original pixels on both seeds. The wide yard views include the approach in the upper right, where the relocated hoist is visible beyond the encounter. Seed 13 had no yard and its Windows frames matched exactly with either setting. All five Windows checkpoints reopened on clear ground. The two Linux autoplay traces matched the earlier integration through defeat on floor three (32,455 and 21,121 ticks respectively).

The six-layout rail test passed on Windows and Linux, including a flat-ground control and checks for blocked sites and hidden passages. The Linux override suite also passed. After interruptions during the Linux test build, the separate Linux rail check used an unoptimized test translation unit with the release game objects. The playable game builds retain their release settings.

**Earlier A integration.** `E:\Roughshod\canyon-transfer\mine-approach\Compare.html` records the version with a second cart beside a crate. The following evidence belongs to that earlier version.

**Checks.** Evidence lives in `E:\Roughshod\canyon-transfer\mine-approach\Checks`. The browser check covered 32 images and the controls. All six Windows checkpoints reopened. The live editor check covered Apply, file round trips and Reset. Windows and Linux captures preserved the original scenery placements and serialized simulation. With the switch on and off, the seed 19 yard matched exactly. The seed 10 wide view also showed part of the approach in the upper right. Changes above one color level stayed within that area on both platforms.

The rail clearance test initially compared the rendered cliffs with an older mesh that omitted cliff extensions. The corrected test builds the same canyon twice, with and without the rail yard, and checks that the pit cuts leave the rock faces intact. The game’s boss geometry and logic did not change. The placement checks cover six layouts, occupied ground, secret approaches and floors without a yard. Rail clearance passed on Windows and Linux. All 11 selected Linux suites passed after the correction, including the separate seed 10 campaign recording and replay. Windows also passed the override and elevated-room suites. A clean Blender 4.5 export reproduced all four added models byte for byte.

Linux and Windows autoplay matched the earlier F3 traces byte for byte on each platform through defeat on floor three. Seed 10 ended in room 2 after 32,455 ticks and seed 19 in room 12 after 21,121 ticks. These runs check simulation up to defeat. They do not prove a complete playthrough.

**Earlier A/B study.** `E:\Roughshod\canyon-transfer\mine-approach-f4\Compare.html` shows the original proposals including the discarded short siding. The old comparison keys and the extra equipment in B were preview-only.

### Wagon wreck and flood debris

**23 December 2026 · Accepted.** Two independent scenery options are on by default. Each needs a visible surface with enough room for both models. Selection uses the existing floor geometry and consumes no random draws. There is at most one of each scene per floor. Terrain, roads, rails, water, other props and gameplay collision stay as generated.

- **A · Wagon wreck.** Compare headings on either side of a bend in the single painted road. Try the outside shoulder, leaving the worn surface open. The overturned Frontier wagon has all four wheels. A Western sack cluster sits by the torn side of its frame. These shoulders are level, so the spill shows where the sacks fell from the wagon. There is no downhill simulation or added track.
- **B · Flood debris.** Follow the actual sampled path of a dry creek. A dead Frontier tree lies along the outer bank with a broken Town barrel caught between its branches. The middle of the wash stays open. The planner excludes lake lobes when finding a bend. It can use either dry creek style and the second passage of a continuous creek. It adds no reeds or live river props.

Reject sites on uneven ground, in water, near a gate or landing, inside the boss or hidden rooms, or where existing solids, plants or mine equipment would overlap. Reserve the higher vegetation tiers too. The paired props cast shadows and fade when they hide the player. They have no pickup, movement or shot collision. See the [live switches and export keys](short_development_mode.md#wagon-wreck-and-flood-debris).

**Review on Windows**

- [16 matched views](/mnt/e/Roughshod/canyon-transfer/canyon-stories/Compare.html) at `E:\Roughshod\canyon-transfer\canyon-stories\Compare.html`. Use Space to toggle and the arrow keys to change views. The 32 PNGs are native game captures at 1440 × 900. Seed 14 shows a floor that rejects both scenes.
- `E:\Roughshod\canyon-transfer\canyon-stories\Play Both 34.cmd` starts by the wreck in room 5. Pass `creek` to start in room 6 near the approach to the second scene.
- `E:\Roughshod\canyon-transfer\canyon-stories\Play Wagon Wreck.cmd` uses seed 17, room 5. `E:\Roughshod\canyon-transfer\canyon-stories\Play Flood Debris.cmd` uses seed 72, room 2. Each launch copies a private inspection save with the local fight cleared. All support `--mute`.

**Checks.** Windows and Linux builds, live settings, JSON and visual preference round trips, canyon wagon tracks and six rail yard layouts passed. All four inspection saves reopened on each platform. Switching the scenes on and off retained the simulation snapshot and existing placements. The before/after Linux autoplay traces are byte-identical through floor completion on seeds 42 and 72 (10,872 and 10,957 ticks). A mesh intersection test exposed the first barrel placement clipping a branch. Both revised pairs have zero intersecting edges.

The Windows and Linux prop coordinates agree within one 32-bit floating-point step. The wide seed 34 boss camera sees the adjacent approach, and the normal camera catches its corner. The nearest new model bounds are 2.84 units outside the room. Comparing the projected room polygon isolated every changed pixel to the exterior in both wide views and in the normal Linux view. Seeds 17 and 72 had identical boss captures with the switches on and off. Evidence is under `E:\Roughshod\canyon-transfer\canyon-stories\Checks`.

### Riverbank washing station

**23 December 2026 · C accepted.** Prospector’s wash adds at most one working spot on a canyon floor. The low end of the Synty Frontier screening table points toward the shallows. The gold pan sits beside it and the supply box stays inland. The group casts shadows and fades if it obscures the player. It adds no collision, loot, cart or track. Use the [independent live switch](short_development_mode.md#riverbank-washing-station) to compare the same bank.

The planner finds the waterline on both sides of the actual river. It checks the game’s wading limit at three points across the outlet and two depths into the river. It needs a low, continuous bank, dry support under the equipment and room to stand. Keep clear of the bridge, falls, canoe landings, rises, paths, room objectives, other scenery and plants. Boss, hidden, shop, power-up and service rooms stay excluded. When no site fits, leave the floor alone. In particular, seed 72 has a usable shelf in a power-up room, so it remains empty of washing equipment.

**Windows review**

- [16 matched views](/mnt/e/Roughshod/canyon-transfer/prospector/Compare.html) at `E:\Roughshod\canyon-transfer\prospector\Compare.html`. Press Space for before and after, G for both, and the arrows to change views.
- `E:\Roughshod\canyon-transfer\prospector\Play Prospector 34.cmd` starts beside the canoe in room 2.
- `E:\Roughshod\canyon-transfer\prospector\Play Prospector 38.cmd` starts below the bridge in room 2.
- `E:\Roughshod\canyon-transfer\prospector\Play Prospector 8.cmd` starts by the rocky bank in room 5.

Each launcher copies a private inspection save with local combat cleared. Use `--mute` for silent playback.

**Checks.** Windows and Linux builds passed. The native renderer placed all three pieces at identical coordinates on the two platforms for seeds 8, 16, 34 and 38. All four inspection saves reopened on both platforms. Across these sites the maximum sampled foot height difference was 0.00483 world units. The boss views were pixel-identical across the switch. Seed 42 has a fitting bare bank in the terrain test, but with scenery present it skips the station. Seeds 17, 42 and 72 show no changes in the rendered controls. These examples demonstrate stations on through-room rivers. Placement on a boundary river remains unconfirmed.

The live toggle restored the original images exactly. The override and canyon travel suites passed. Linux autoplay on seeds 42 and 72 matched the previous wagon and debris build through floor completion, including trace hashes. Captures, placement logs and browser checks are under `E:\Roughshod\canyon-transfer\prospector\Checks`.

### Last night’s camp

**23 December 2026 · D accepted.** In an ordinary clearing, a traveller left a folding cot against the sandstone and a cup on the end of a split log. The three Frontier models form a single group. There is no additional fire, loot, cart, track or gameplay collision. The group casts shadows and fades if it obscures the player. See the [live switch and export setting](short_development_mode.md#last-nights-camp).

The planner samples 128 directions around each eligible room. It tries three distances from the cliff and five bed angles at each point. It checks rock height behind the whole bed and along one side. The cot and log need dry, level support, with an open approach at the other end. The group stays away from other scenes, higher density plants, roads, water, entrances and objectives. It skips the starting area, campfire room, raised rooms, special rooms, hidden rooms and boss. At most one site is chosen per floor. If none fits, the floor stays as it was.

The first version aligned every bed with the room perimeter. Bare terrain had space on 13 of 15 seeds, yet none of those 15 floors could fit the whole camp after scenery placement. Allowing the cot to turn along the local face and checking more positions retained the existing plants and rocks. The [source mesh measurements](/mnt/e/Roughshod/canyon-transfer/last-night/Checks/contact.log) record the cup base against the log’s split surface for both orientations.

**Windows review**

- [16 matched views](/mnt/e/Roughshod/canyon-transfer/last-night/Compare.html) at `E:\Roughshod\canyon-transfer\last-night\Compare.html`. Use Space to toggle, G for both views and the arrows to change cameras.
- `E:\Roughshod\canyon-transfer\last-night\Play Camp 14.cmd` starts by the cactus in room 2.
- `E:\Roughshod\canyon-transfer\last-night\Play Camp 17.cmd` starts within sight of the wreck in room 5.
- `E:\Roughshod\canyon-transfer\last-night\Play Camp 42.cmd` starts by the sandstone ledge in room 2.

Each launcher copies a private inspection save with local combat cleared. Use `--mute` for silent playback. Seed 72 in the gallery shows the unchanged control.

**Checks.** Windows and Linux builds, the 16 combinations of the four scenery controls, preference and JSON round trips, and the 12 terrain cases in `canyon_wagon_tracks` passed. Linux autoplay on seeds 42 and 72 retained the previous build’s exact traces through floor completion at 10,872 and 10,957 ticks. Native captures on seeds 14, 17, 34, 38 and 42 matched prop coordinates across platforms. Each inspection save reopened with clear footing, and all six sampled cot feet touched the ground. The boss views were unchanged on Windows and differed by at most one colour level on Linux. See `E:\Roughshod\canyon-transfer\last-night\Checks` for placement measurements, browser checks and simulation hashes.

### Watering stop

**23 December 2026 · E accepted.** A Synty Town trough and hitching post share a dry shoulder between the existing wagon road and the river. The water surface is part of the original trough mesh. The longer wooden rail runs beside a horse-sized space facing the trough. The [live switch](short_development_mode.md#watering-stop) hides both pieces and their shadows together. The stop also disappears when Ground detail hides the road.

The planner follows the road and samples the actual ground toward the river, requiring water within eight metres of the trough. It rejects cliffs, raised ground, gates, special rooms, boat landings, bridge approaches, waterfalls and occupied sites. Both models need dry support. The standing area needs clear space and an open approach from the road. Earlier decorations have priority. There is at most one stop per floor, and there is no fallback if the road and river do not meet. The models add no collision, horse, loot or new tracks.

**Windows review**

- [16 matched views](/mnt/e/Roughshod/canyon-transfer/watering-stop/Compare.html) at `E:\Roughshod\canyon-transfer\watering-stop\Compare.html`. Press Space to switch, G to compare both versions and the arrows to change cameras.
- `E:\Roughshod\canyon-transfer\watering-stop\Play Watering Stop 34.cmd` starts by the crossing in room 1.
- `E:\Roughshod\canyon-transfer\watering-stop\Play Watering Stop 4.cmd` shows the approach from the road in room 5.
- `E:\Roughshod\canyon-transfer\watering-stop\Play Watering Stop 38.cmd` starts beside the shrubs in room 5.
- `E:\Roughshod\canyon-transfer\watering-stop\Play Watering Stop 42.cmd` shows the starting camp in room 1.
- `E:\Roughshod\canyon-transfer\watering-stop\Play Watering Stop 22.cmd` shows the rail on the opposite side to seed 38 in room 5.

Each launcher copies a private inspection save with local combat cleared. Use `--mute` for silent playback. Seed 72 has no suitable site. Its comparison frames matched exactly on each platform.

**Checks.** Windows and Linux builds passed. Linux tests covered 32 combinations of the five scenery switches, JSON and preference round trips and 13 terrain cases. Autoplay on seeds 42 and 72 matched the previous camp build through floor completion at 10,872 and 10,957 ticks. The five stops had identical coordinates across platforms, dry footing and clear approaches. Each save reopened with the player on clear ground. The first sampled water was 2.75 to 4.5 metres away.

Boss room views matched exactly on Windows. The first Linux run on seed 22 exceeded the one-level image tolerance at a single pixel. The same two-level variation appeared between two captures with the stop disabled. Taking the boss view before the gameplay view produced an exact boss comparison with the original threshold. See `E:\Roughshod\canyon-transfer\watering-stop\Checks` for [the initial measurement](/mnt/e/Roughshod/canyon-transfer/watering-stop/Checks/initial-22.log), [repeated camera controls](/mnt/e/Roughshod/canyon-transfer/watering-stop/Checks/control-22.log) and [the six final comparisons](/mnt/e/Roughshod/canyon-transfer/watering-stop/Checks/visual.log).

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
| View → Scenery → Continuous dry creeks and Mine approach | Both on | Apply live and export independently |
| View → Scenery → Wagon wreck and Flood debris | Both on | Apply live and export independently. Both require Ground detail. |
| View → Scenery → Open vistas | Off | Apply live and export. The creek valley requires a suitable outer wall. |
| View → Vista scenes → Vista chance | 100% | Apply live and export. One seeded threshold per floor, from 1 to 100. Set 0% to close every overlook. |
| View → Vista scenes → Vistas per floor | 2 | Apply live and export. A cap of 1 keeps the first suitable site. |
| View → Vista scenes → Valley scale | Original | Apply live and export. Wide keeps the original valley depth. |
| View → Vista scenes → Join nearby vistas | Off | Apply live and export. Requires two compatible sites. |
| View → Vista scenes → Continuous sandstone | Off | Apply live and export. Requires Open vistas. |
| View → Scenery → Watering stop | On | Apply live and export independently. Requires Ground detail, a wagon road and nearby river water. |
| View → Scenery → Last night's camp | On | Apply live and export independently. Requires a sheltered dry recess. |
| View → Scenery → Prospector's wash | On | Apply live and export independently. Requires a low bank with wadeable water. |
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
