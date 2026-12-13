# Dust Devils → Roughshod decisions

**All ten design decisions are agreed.** This document records the intended result. Implementation and playtesting are still ahead. Where an earlier recommendation in the [technical handoff](../../test-isaac/ROUGHSHOD-TRANSFER.md) at `694e14e` differs, follow the decisions here.

**Project-wide asset rule.** Use the existing Synty assets wherever possible throughout the transfer. Model choice and placement are separate decisions. For example, a Synty cactus can be placed using Dust Devils' spacing and grouping rules.

| Area | Decision |
| --- | --- |
| 1. Canyon terrain and cliff formations | **Dust Devils 1:1** with Roughshod's configurable room dimensions as the sole exception |
| 2. Ground surface, vegetation and environmental details | Roughshod ground and tracks. Dust Devils vegetation density and placement, rock and debris placement, and prop scene composition using existing Synty assets wherever possible. |
| 3. Room shapes, layout and connections | Dust Devils outlines, branching, loops, winding paths, connection lengths and seamless traversal. Roughshod configurable room sizes and counts, combat lockdown, clearing and special rooms. |
| 4. Elevation, stairs and bridges | Dust Devils elevated rooms, plateaus, stairs, bridges, roads underneath and one-way descents. Synty models wherever possible. Roughshod combat and rewards. |
| 5. Camera, lighting and atmosphere | Dust Devils orthographic view, angle, follow, lighting, colour grading, haze, dust and foreground fading. Roughshod zoom and rotation controls, shadows and sandstorms. |
| 6. Character models and animations | Roughshod's Synty models, proportions and animations. Dust Devils' character scale relative to the scenery, visibility and contrast. |
| 7. Movement, shooting and combat | Roughshod controls, dodge, combat balance and bullet appearance. Dust Devils player firing sound, terrain traversal and obstacle sliding. Shots between elevations stay within the same active encounter (option C). |
| 8. Enemies and progression | Roughshod enemies, balance, economy, rewards and progression. Dust Devils placement on elevated terrain. Encounters stay separate. |
| 9. Map, exploration and navigation | Dust Devils quick minimap, full-screen terrain map, discovery, route selection and walking. Roughshod combat restrictions, locks and secret rooms. |
| 10. HUD and interface | Dust Devils layout, minimap, dodge meter and boss bar. Roughshod hearts, inventory, item charge, typography and developer tools. Hide enemy names and default visual helpers to off. |

## 1. Canyon terrain and cliff formations

**Selected for planning.** Use Dust Devils at `ffc1a9f` as the reference for the continuous canyon contours, irregular ledges, sandstone bands, cliff profiles, plateau caps and the way walls meet the ground and follow a passage into a clearing. Reproduce the formation rules and appearance at the chosen room dimensions. Roughshod supplies the dimensions only. Seed 42 is a visual reference, with no assumption that the two generators place identical rooms for the same seed.

References include the [canyon pass](../../test-isaac/Canyon-pass.png), [plateau close-up](../../test-isaac/Plateau-Rooms.png), [terrain survey](../../test-isaac/Dust-Devils-42-Terrain.png), `trail.js` (`survey`, `field`, `rimDistance`) and `canyon.js` (`basin`, `mesa`).

### Room size controls to retain

- Keep **Game Tuning → Rooms → Size and routes**. Automatic uses the pacing profile. Custom chooses nominal room spans from 10 to 20 tiles in two-tile steps. Width and depth may differ.
- Apply the existing 75–150% room scale in one percentage point steps after choosing nominal dimensions. Preserve fractional canyon dimensions, the minimum span and separate boss sizing rules. The current [GDS preset](../assets/gds/preset.json) selects 14–18 nominal tiles and 110% scale.
- Keep typed edits pending until **Apply & rebuild floor**. Rebuild in the running game and retain the settings through retry, Save/Open and `--overrides`.

### Proposed first visual check

Use two connected rooms of unequal size. Fit the Dust Devils clearings to the chosen dimensions and generate the surrounding cliffs as one continuous surface. Keep the rock layer proportions consistent as the rooms change size. Build each plateau wall and cap from the same rim so the two surfaces share their edge.

Compare the junction at 75%, 110% and 150%, then change 110% to 111% to check fine control. Inspect the joins from several angles and walk both ways. Look for cracks, abrupt changes in width, visible seams at the entrance, collision snags and unintended shortcuts. Check that the encounter activates and clears once. Review this junction before expanding to a whole floor.

This decision covers the terrain at a passage mouth. Decision 3 covers the route network, connection length and transitions between encounters. Decision 4 covers playable upper levels.

## 2. Ground surface, vegetation and environmental details

| Detail | Selected approach |
| --- | --- |
| Ground texture and colour | Keep Roughshod's ground surface and palette beneath the Dust Devils cliffs. |
| Vegetation | Use existing Synty models wherever possible. Match Dust Devils' placement, clustering and density. |
| Rocks and debris | Use existing Synty models wherever possible. Match how Dust Devils groups and scatters them, especially along canyon edges. |
| Wagon tracks and trails | Keep Roughshod's worn trails and wheel tracks. Room connectivity is covered in decision 3. |
| Environmental props | Follow Dust Devils' approach to composing small scenes. Build each scene entirely from existing Synty assets wherever possible. |

Group related objects around a small event that players can read at a glance. For example, place a tipped crate beside a stopped wagon and scatter its cargo near the opening. At a campsite, arrange firewood and a lantern around the fire. Use Dust Devils' `landmark` and `campsite` scenes as composition references. Collision, destructible cover, shop interactions and rewards are separate gameplay decisions.

For visual comparison, use the [Dust Devils canyon pass](../../test-isaac/Canyon-pass.png) and [Roughshod ground and tracks](reports/trailer-shooting/zoom-100.png). Compare how much space the plants occupy and where the gaps fall. Different model sizes can make the same number of plants look much denser.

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

Movement through an open connection should feel continuous. Keep Roughshod's rules for when a room seals, how it clears and which rewards have already been collected.

## 4. Elevation, stairs and bridges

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

### Proposed crossing check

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

### Proposed camera check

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

Keep Roughshod's skeletal animation and blending, including the upper-body firing pose while moving. Use the [Dust Devils canyon pass](../../test-isaac/Canyon-pass.png) to judge character height relative to crates, rocks and paths. Keep each model's proportions intact when adjusting its visual scale. Gameplay collision and hit detection are separate decisions.

### Proposed character check

At the default camera angle and zoom, compare the player's silhouette against sunlit sand, a shaded cliff and dense vegetation. Check that the player and enemies remain easy to distinguish while moving and firing. Watch the feet on stairs and the bridge deck for floating or sinking.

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

### Proposed encounter check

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

### Proposed encounter check

Walk under an occupied bridge, then enter one upper room by the stairs. Verify that only its enemies engage and that they stay within the encounter. Clear the room and check the normal Roughshod reward rules. Revisit after a save and reload to check that no second reward or perk selection appears.

## 9. Map, exploration and navigation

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

### Quick minimap

**Preserve the Dust Devils visual style 1:1.** Use the [minimap in the canyon pass](../../test-isaac/Canyon-pass.png), `#map` in `index.html` and `mapView()` in `main.js` at `ffc1a9f` as the visual reference. The diagram floats directly over the scenery with a transparent background and a subtle dark shadow. Keep it free of panels, borders, labels and enemy dots.

- Match the original upper-right placement and square footprint. Use 11% of the viewport width, clamped to 77–155 logical pixels, with a 3% right margin and a top offset of 3.5% of the viewport height plus 47 logical pixels.
- Keep the isometric projection and fit the diagram to the discovered area as it grows. Draw curved sand-coloured trails (`#FFE2AD`) with the original 3-on, 2-off dash pattern and thin dark outlines (`#45251B`) around the room markers.
- Show trails from visited rooms to their immediate neighbours. Further paths stay hidden. The [full terrain map](../../test-isaac/Dust-Devils-42-Map.png) keeps unexplored terrain under fog.

Use circles for ground rooms and triangles for elevated rooms. Highlight the current room in gold (`#FFCD55`) and enlarge its circle. Use teal (`#49EADA`) for cleared rooms, red (`#FF4A26`) for the uncleared boss and cream for other rooms. Show the bridge symbol when the player reaches either road approach. It stays gold until both upper rooms are clear, then turns teal.

Apply Roughshod's secret-room visibility rules to both maps. Hide concealed connections too, so a stray trail cannot give away a hidden mine. Keep the exhibition HUD and frozen GDS builds unchanged.

### Proposed navigation check

Compare the minimap side by side with Dust Devils at the same viewport size, first near the entrance and again after exploring the crossing. Check the footprint, trail curves and dashes, marker shapes, colour and readability against bright sand and dark cliffs.

At the seed 42 crossing, enter room 3 and check the bridge symbol before climbing. Clear 20 and 21 and check that the symbol turns teal only after the second clear. Descend to 1 and select 21 on the full map. The route must go through 3 and 20, respecting the one-way descent.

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

### Proposed HUD check

In short development, compare the HUD against Dust Devils at the same window size. Check that the FPS display and help text leave the minimap visible and clickable. Resize the window and check again with a full row of hearts, inventory counters and a charged item.

Take half a heart of damage, dodge, collect supplies and use the item. Check each indicator against the actual game state. During a boss fight, verify that the bar tracks damage and disappears on defeat. Confirm that enemy names stay hidden and that visual helpers appear only when enabled. Check the separate GDS booth mode still shows its original HUD.
