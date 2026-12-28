# Short development from the GDS baseline

`--short-dev` uses the GDS first-floor game, menus and controls with FPS always
visible, existing developer tools enabled, and automatic idle takeover disabled.
Invincibility starts OFF. Manual Play Trailer remains available.
The desktop default is **60 FPS on both Linux and Windows**. In the pause menu,
the FPS LIMIT minus/plus buttons select 30, 60, 90, 120, 144, 165, 240 or 360 FPS;
**UNCAPPED** removes the game's rendering limit immediately. This setting
survives retries, New Visitor and manual trailer playback within the session.
It does not change simulation timing or combat values. The FPS counter shows
actual rendered frames; Uncapped can still be limited by hardware or driver settings.

Current source reuses deformed enemy poses across rendering passes by default.
The [Windows cache measurements](reports/short-development/pose-cache/README.md)
record the improvement and exact-image checks; the default FPS cap is unchanged.
It also skips animated models that cannot contribute to the camera or its
shadows. [Visibility measurements](reports/short-development/visibility/README.md)
show a large entrance gain and much smaller combat benefit, without changing
simulation or graphic quality.

The default is the accepted seed 72: a safe entrance, 32 ordinary enemies across
five combat rooms, shop, treasure and one boss. The accepted 165% zoom preset,
250% vegetation, helpers OFF, shooting, movement, dodge and audio remain.
It still finishes after the first-floor boss reward and exit.

## Launch

Build the current source, then on Linux:

```sh
./scripts/run-short-dev.sh
# Equivalent:
./build/deathward --short-dev
```

Windows, from the directory containing a current development executable:

```powershell
.\deathward.exe --short-dev
```

For performance testing, start uncapped or choose a numeric cap (1–1000; `0`
also means uncapped):

```sh
./build/deathward --short-dev --fps-cap uncapped
./build/deathward --short-dev --fps-cap 120
```

```powershell
.\deathward.exe --short-dev --fps-cap uncapped
```

The pause panel displays the corresponding `--fps-cap` argument for the next
launch. FPS is a rendering preference, separate from exported balance presets;
without this argument or a version-3 experiment, a new process starts at 60 FPS.
Version-3 experiments can select the cap; an explicit `--fps-cap` takes precedence.

From a Windows checkout, the launcher also accepts a custom build location:

```powershell
.\scripts\run-short-dev.ps1 -Executable 'C:\path\to\deathward.exe'
```

Optional arguments: `--fullscreen`, `--mute` / `--audio`, `--seed NUMBER`,
`--balance-preset FILE`, `--overrides FILE`, `--fps-cap N|uncapped`, `--style NAME`, `--sandstorm` and `--gds-data-dir DIRECTORY`. `--gds-demo` and
`--short-dev` are separate modes; do not combine them.

Every launch creates a new `short-dev/session-*` directory beside the ordinary
campaign location (`~/.local/share/deathward` on Linux). An explicit
`--gds-data-dir` changes the parent directory, still creating a fresh session.
Personal saves and existing booth sessions are not loaded or overwritten.
The frozen GDS release packages do not contain this new development option.

## Persistent canyon expedition

### Map tuning without restarting

For the M01 comparison, launch `E:\Roughshod\tuning\M01\Play 2x.cmd`. The 1x, 2x, 3x and 4x launchers use seed 72 and a new save each time. The multiplier controls ordinary groups. The canyon uses its own encounters, so even 4x can differ from the fair demo. Pass another seed as the first argument and an optional full path to a Game Tuning export as the second.

To see all three terrain features together, open `E:\Roughshod\tuning\M01\Play Terrain 34.cmd`. This uses the same 2× preset with seed 34. On the first floor, room 5 has an open vista and an extra high bridge connects room 4 to the plateau in room 6. With seed 72, the same settings raise room 6 and leave the other cliffs enclosed. No extra bridge appears on that layout.

On Linux, use a separate save for a fresh test. The seed belongs to the launch. Resuming a save restores its existing map and experiment.

```sh
session=$(mktemp -d "$HOME/roughshod-tuning.XXXXXXXX")
/home/kambo/workspace/DeathWard/build/deathward --short-dev --canyon-expedition --seed 72 --save "$session/campaign.save" --overrides /mnt/e/Roughshod/tuning/M01/Presets/Canyon-2x.json
```

In the game, press **Esc → Game Tuning**. The editor opens in a separate window. Type values, then use **Review** to check the draft.

| What you want to test | Action | Effect |
|---|---|---|
| Rendering, vegetation, scenery, zoom | **Apply changes** | Keeps the current floor. Resume to inspect the result. |
| Just the live edits from a mixed draft | **Apply live changes only** | Keeps the floor edits pending. |
| Room size, room count, connection length, rivers, plateaus, bridges or enemy population | **Apply & rebuild floor** | Regenerates on the same seed. Encounters and pickups reset. The player retains health, inventory and upgrades. |
| Switch experiments during play | **Open**, review and apply | Loading edits the draft. The button tells you if a rebuild is needed. |

Use **Save as** once all changes are applied. Keep this version 3 JSON for **Open** and `--overrides`. It includes the reset baseline, balance patch, sparse canyon options and View settings. No need to edit shipped files. This workflow covers the exposed settings. Changes to C++ rendering or generation code still require a new build.

For a changes-only file, open `E:\Roughshod\tuning\M01\Map changes.html` in a browser. The comparison page includes the 1x preset. If you started from another file, select that file first. Choose your edited export and click **Save diff**. To restore, select the same starting file and the diff, then **Save game preset**. The game opens the restored preset. The page checks both file fingerprints locally. The [standalone page](../tools/tuning/map-changes.html) in the repository takes both files as inputs.

Fresh canyon expeditions from the hub take the GDS player movement, fire rate, projectile speed, range, damage and luck unless a preset is already selected. The campaign keeps its own route scale, population and progression. Development canyon runs use the GDS route scale of 26%. The player and shooting changes leave the original GDS package untouched.

### Earlier review builds

Open `E:\Roughshod\canyon-transfer\rimrock\Play Canyon.cmd` to start or resume seed 42. Use the [cliff comparison](reports/dust-devils/rimrock/compare.html) to switch between Dust Devils in desktop Chrome and its software renderer. **Play Junction.cmd** opens [seed 42 at 110%](reports/dust-devils/shale/compare.html) and **Play Cutbank.cmd** opens [seed 879 at 150%](reports/dust-devils/cutbank/compare.html). Both disable the river only in that session. **Play Perch.cmd** opens a cleared plateau on seed 424. [Inspect the plateau mesh](reports/dust-devils/cornice/compare.html) on the same layout. Press **Esc**, walk to the stair lip and rotate the camera. [Compare the walls with Dust Devils](reports/dust-devils/strata/compare.html). **Play Ambush.cmd** opens a riverside fight with half a heart. **Play Late Floors.cmd** offers [ten later starts](reports/dust-devils/gauntlet/README.md#play).

Run `python3 scripts/canyon-review.py --list` to see the available starting points. Use an option from the list with the same command, for example `python3 scripts/canyon-review.py --site span`. Pass `--root` to select a specific build. Directories with full fight recordings still list the original fight keys.

**Play Northwest.cmd** opens a cleared route. Press **Esc**, then **M**. Select **Clearing 6** below the gold boss marker, read the destination and choose **Travel here** to walk there. [Compare the trail and its shadow](reports/dust-devils/sepia/compare.html) at the bend. [Compare the map lettering](reports/dust-devils/quill/compare.html) with the previous build and Dust Devils. Map and terrain exports show a short confirmation. The files are in the `maps` folder next to the active campaign save.

**Play Crossing.cmd** opens the seed 42 crossing. Walk the low road beneath the wooden span. Watch the hat and coat as you move through the rail shadows. The [lanterns](reports/dust-devils/wick/compare.html) fade with the boards while their glow stays visible. Take the stairs and look back from the deck. **Play Span.cmd** shows the generated crossing. [Compare the walk past the lantern](reports/dust-devils/kindling/compare.html#pass-3) on the same road. On Linux use `build/rimrock/deathward --short-dev --canyon-crossing --seed 42`.

**Play Boundary.cmd** starts beside the boundary waterfall. Rotate upstream and check the sandstone at the bend. [Compare the corrected bank](reports/dust-devils/eddy/compare.html). **Play Shore.cmd** and **Play River.cmd** start the boundary and interior bridge walks.

**Play Northwest.cmd** opens the post-boss map check. Press Esc, then M and select the pin below the boss. [Compare the dashed route and its shadow](reports/dust-devils/umber/compare.html) with the Dust Devils original at ten window sizes.

**Play Camp.cmd** starts beside the fire and wagon. Press **Esc** to resume. Aim at the flames and hold the right mouse button. In [the tested Windows scene](reports/dust-devils/felt/win-camp.webp) three hits extinguish the fire. The normal hit roll can change that count. Walk across the ring to check that it is safe. In the Original style, change vegetation in Game Tuning → View. A hidden plant should take its shadow with it. [Compare the fitted clearing, track and lantern](reports/dust-devils/mesquite/compare.html).

**Play Pursuit.cmd** opens the west stair encounter. Resume with **Esc**. Follow the red jacket from the rock to the boards. [Compare the first and second outfits](reports/dust-devils/spurs/compare.html) against both Dust Devils backgrounds. Check the shadows at the boots and between the boards. **Play Span.cmd** starts on the bridge approach, **Play Outlaws.cmd** opens a group fight and **Play Camp.cmd** starts near the fire. Use the Original visual style for the [contact shadow comparison](reports/dust-devils/calico/compare.html). On Linux use `python3 scripts/canyon-review.py --site pursuit --short-dev` and substitute `span`, `outlaw` or `camp` as needed.

**Play Descent.cmd** starts on the east plateau of seed 18 with the two encounters skipped for the test. Resume with **Esc**. Open the map with **M**, select [Clearing 5](reports/dust-devils/switchyard/descent-map.png) and press **Enter** once. The walk continues from the foot of the chute into the gap between the two rows of rocks. On Linux use `python3 scripts/canyon-review.py --site descent --short-dev`.

**Play Northwest.cmd** opens the cleared seed 42 boss room. Press **Esc**, then **M**. Select Clearing 6 below the gold boss marker, press **Enter** to walk there, then return to the boss room. [Compare the dashed road with Dust Devils](reports/dust-devils/inkwell/compare.html).

On Linux use `python3 scripts/canyon-review.py --root build/rimrock --site perch`. Replace `--site perch` with `--site northwest` for the post-boss trip. For the two dry floors replace `--site perch` with `--layout 42-9-110 --river off` or `--layout 879-15-150 --river off`. Use `--site ambush` or `--late 7` for the fights. Each checkpoint opens a private copy. Keep earlier saves with their original executables because each archive checks its build identity.

To check movement, try the [short crossing, three lookouts and first two floors](reports/dust-devils/motion/README.md). The three routes share the same player controls and firing cue. The 15-room experiment doubles ordinary groups. The default expedition uses one copy.

The [desktop report](reports/dust-devils/desktop/README.md) records the current Windows development build and launch path. From its Release directory, run `.\deathward.exe --canyon-expedition --seed 42` in PowerShell. Use a fresh save when changing development builds. On Linux, run the following command from the project directory.

```sh
./build/deathward --canyon-expedition --seed 42
```

This starts a run in the main game without the hub or the visitor reset. The [nine-room route](#generated-canyon-floor) is the first floor. Take the boss reward if you want it, then use **E** at **Next Floor**. The map starts unexplored on each new floor. Items, remaining health, coins, keys and dynamite travel with you. A golden key expires at the floor boundary. The last exit finishes the run.

Roughshod chooses four to eight floors from the seed. Seed 42 starts with nine rooms and grows by one each floor, ending with fifteen on floor seven. The opening shop sells items by contact. On later floors, bring keys and use **E** at the trader to inspect prices. **M** opens the map. **Q** places dynamite and **Space** dodges.

For a mid-run check of the pursuit boundaries, [load seed 5, floor 3 or 4](reports/dust-devils/containment/README.md#play-a-specific-fight). Watch the bees slide along the cliff or resume just as two enemies appear beside a closed gate. [Compare the screenshots](reports/dust-devils/containment/compare.html).

To start at the moment the doors close on a boss, [copy a fight checkpoint](reports/dust-devils/bosses/README.md#play-a-specific-fight). Seed 10, floor 3 opens the rail yard. Seed 42, floors 3, 5 and 7 open the ore train, bandit and miner. The [comparison page](reports/dust-devils/bosses/compare.html) shows the fights and matched Dust Devils character scales.

To start on floors 2–7 with earned health, money and upgrades, [copy one of the recorded seed 42 saves](reports/dust-devils/completion/README.md#play-a-later-floor). The replay test can regenerate them after a rebuild.

**Esc → Save and Quit** saves the active expedition. Repeat the command to resume in pause. The Linux default is `~/.local/share/deathward/canyon-expedition/campaign.save` with the usual data-directory overrides. Use a distinct `--save PATH` for a second run. Keep the executable that created the file. The build compatibility check protects an unfinished run from being loaded into a different simulation. Seed, preset and experiment arguments only initialize new expeditions.

### Developer map in a campaign

Add `--dev-map` to a hub or `--canyon-expedition` launch. A campaign keeps its story, mission board and return to town. This flag enables only the canyon atlas tools. Short development already includes them. Ordinary launches and the public GDS demo keep them off.

```sh
./build/deathward --hub black-creek --seed 715 --dev-map --save build/map-review/town.save
```

1. Leave for Redstone Canyon and press **M**. Tick **Dev / Reveal Map** to preview unvisited surface rooms. Closing the atlas restores normal fog. Hidden mine entrances still follow the Prospector’s Key rules.
2. Select another surface pin. **Teleport [T]** jumps straight to that room, including during combat. **Travel Here** or **Enter** still walks an eligible cleared route.
3. Teleporting uses normal room entry and saves the result. It leaves unfinished fights alive and preserves health, inventory and cooldowns. While riding the canoe, carrying a lit bomb, dodging or airborne, finish the action before teleporting.

Use a separate save to keep testing progress independent. Relaunching without `--dev-map` removes both tools even when resuming a save made in development.

### Changing the floor schedule

To try a population change in a cleared room, use `E:\Roughshod\canyon-transfer\packing\Play Crowd.cmd` or `python3 scripts/canyon-review.py --root build/packing --site crowd`. Search Game Tuning for **Enemy population**, enter **4**, then select **Apply & rebuild floor**. The game places the full encounter before selecting the player's return point. See the [west plateau comparison](reports/dust-devils/packing/compare.html).

```sh
./build/deathward --canyon-expedition --short-dev --seed 42 --fps-cap 60 --save build/exp-play/campaign.save
```

1. Pause and open **Game Tuning → Rooms → Size and routes**. Set **Rooms per floor** to the starting count. Leave **Grow on later floors** on for Roughshod’s increments, capped at fifteen, or turn it off for a fixed count. The help panel shows the applied schedule with the active floor in brackets.
2. Review and apply the draft. A change to the current layout or population rebuilds the floor. A change that only affects later floors keeps the current layout. Room dimensions and population have separate settings.
3. Save the experiment to JSON. Use `--overrides FILE` with `--short-dev` and a fresh save path to start another expedition with those settings. A resumed run keeps the settings applied at its last checkpoint.

Use [the expedition report](reports/dust-devils/expedition/README.md) to compare the two shops, the plateau restore and the final exit. The single-floor review below remains available for faster retries.

## Generated canyon floor

```sh
./build/deathward --short-dev --canyon-floor
```

This is the first playable generated floor. It uses seed 42 by default. Change it with `--seed NUMBER`. The two smaller reviews below keep their own layouts and room labels.

**A route to try on seed 42**

1. Start at the wagon in **1**. The ground trail toward the upper right runs under the bridge to **5**. The two groups overhead should stay idle.
2. Clear **5** and take the stairs to **3**. Cross to **4** and slide back down to **1**. Use **Ctrl+F5** and **Ctrl+F6** upstairs to save and reload in the same session with the same build and settings.
3. Visit the treasure in **8** and the shop in **7** from the entrance. The ground loop is **1 → 2 → 6 → 5 → 1**. Open **M** or click the minimap. **Dev Reveal Map** previews the layout. Click a cleared destination and press **Enter** to walk there.
4. Take the branch from **6** into **9**. Defeat the boss, collect the physical reward and use the exit to finish the review. For a faster inspection use **F2** for invulnerability and **Shift+F3** to clear a fight.

### Canyon map and HUD

**Route previews during a fight.** Start **Play Outlaws.cmd**. On Linux use `python3 scripts/canyon-review.py --site outlaw`. Press **Esc**, then **M**. Select the rightmost teal checkmark, **Treasure 8**. A dashed route should run through the entrance while **In Combat** stays disabled. Pressing Enter should leave [this view](reports/dust-devils/parchment/outlaws.png) open. In a quiet room, **Dev Reveal Map** can show routes to unvisited public rooms. **Preview Only** keeps those rooms out of automatic travel. [Compare the four previews](reports/dust-devils/parchment/compare.html).

[Compare the map and HUD with Dust Devils](reports/dust-devils/atlas/compare.html) or [open the numbered seed 42 export](reports/dust-devils/atlas/legend.png).

- Press **M** or click the floating map. The gold star shows your location, teal ticks mark cleared rooms and the white ring marks your selection. **Dev Reveal Map** previews the surface without recording a visit, opening doors or exposing hidden mine pockets. **M** or **Esc** returns to the game and clears reveal.
- After clearing both upper encounters, descend to the wagon. Select **Bandit Bluff** on the map. The dotted path returns through the road and west stairs. **Travel Here** or **Enter** starts the walk. Move, dodge or shoot to cancel. Travel does not spend keys.
- **Save Map** includes a numbered key. **Save Terrain** gives a clean survey. Both go into the current session’s `maps/` directory.
- Use **Space** and watch the slim gold meter refill under the hearts. Use **C** or click the button below the counters to use a charged item. [Compare the compact HUD](reports/dust-devils/pocket/compare.html) at the minimum window size. In the guardian fight, watch the unnamed red health bar at the bottom.

### Hidden mines

```sh
./build/deathward --short-dev --canyon-floor --seed 13 --overrides docs/reports/dust-devils/mines/mines.json --fps-cap 60
```

This seed and [11-room preset](reports/dust-devils/mines/mines.json) give nine surface rooms and two hidden rooms. The preset does not place an item or grant the player extra equipment. Other seeds and room counts can have fewer mines.

1. Open **M** and try **Dev Reveal Map**. Both entrances stay hidden. Close the map.
2. **Shift+I** grants one real Prospector’s Key for this test in short-dev generated canyons. It has its usual health, luck and key effects. Press **M** again. The two cream arches are entrances. Select one to inspect it. Walking and dynamite are still required.
3. From the start, take the right-hand branch on the full map to **clearing 2**. Clear it and walk to the cliff on its lower-right side. Use [the before and after frames](reports/dust-devils/mines/compare.html) to locate the spot. Stand close to the cliff, press **Q**, then step away. Walk into the exposed timber frame to enter. The first opening can be partly hidden by the near cliff. Rotate with the middle mouse button to see it from the other side.
4. Collect the three coins and avoid the four pits. **Ctrl+F5** saves and **Ctrl+F6** reloads this run in the current session. Walk back into the mine frame to return. The second mine is near **clearing 6** on the branch below clearing 2.
5. In **Game Tuning → Rooms → Special rooms and rewards**, turn off **Prospector’s Key marks mines** and Apply. This hides the symbols immediately without changing the map, the inventory or the opened entrances. Save the experiment to reuse this choice with `--overrides`.

### Shooting on the stairs

In the default nine-room canyon, take the road **1 → 5** under the bridge. Clear **5** and climb the west stairs to **3**. Wait until the upper fight starts, then back down a few steps. The seal is now at the foot of the stairs. The pursuer can follow you onto them. The stationary shooter can fire down while it has a clear view. The lip can shield you when you retreat farther down.

Hold the right mouse button over the pursuer to fire down the slope. At the original camera angle, **Up + Right** fires down these stairs and **Down + Left** fires up. The horizontal direction stays fixed. The game accounts for an active target's height only along that direction. There is no automatic fire. **Ctrl+F5** and **Ctrl+F6** can save and restore the active fight in this session. [See the measured exchange and screenshots](reports/dust-devils/encounters/README.md).

**Change the floor while playing**

Open **Esc → Game Tuning → Rooms → Size and routes**. Enter 9–15 rooms, 1–4 copies of each ordinary group, the nominal size range and the room scale in 1% steps. Use **Apply & rebuild floor**. A count change returns the player to the starting room. Live-only Apply leaves the floor draft pending. The generated floor starts at 1× population. The original booth mode retains its 4× multiplier.

Save the experiment from Game Tuning. Load it in a new session with the same seed.

```sh
./build/deathward --short-dev --canyon-floor --seed 42 --overrides /path/to/experiment.json
```

### Optional plateaus and high bridges

Generated canyons start with **Extra plateaus** and **Extra high bridges** enabled. Each eligible slot has a 65% chance of a plateau and each bridge slot has a 75% chance to try a crossing. Both require suitable terrain. Use **Game Tuning → Rooms → Elevated terrain** and **Apply & rebuild floor** to change the plateau settings. **High bridges** controls new wooden links and **Bridge designs** selects and weights the five families. The existing crossing and river bridges have their own rules. Turning **Extra plateaus** off and applying removes both additions. Save the settings as a named experiment to reuse them with `--overrides`. The [integration guide](plateau_integration.md) has the limits, review seeds and test commands.

### Canyon rivers and fire

**Bridge landing** — Open `E:\Roughshod\canyon-transfer\bridge-715\Play Bridge 715.cmd` on Windows. Press **Esc** to resume the walk across the bridge. Follow the boards to the canoe and press **E** to reach undiscovered room 8. Press **E** at the other shore to return, then walk back over the bridge. **Play Bridge 72.cmd** starts at a second crossing in cleared room 2. Each launcher copies a private checkpoint. Use **Play Seed 715.cmd** to start at the entrance.

Interior crossings favour existing trails with space to walk off both ends. On the canyon boundary, the bridge leads to a timber freight landing with a lantern, crates, sacks and a barrel. The landing belongs to the departure room. A valid canoe route can board there when the hull and turn have clearance. Otherwise it keeps its beach. A single river room gets a freight stop without a new route or reward.

**Animated rivers** — Open `E:\Roughshod\canyon-transfer\river-motion` on Windows. Watch `River Motion.mp4` or run **Play Canoe 715.cmd** and press **Esc**. Look for the current passing the canoe towards the bridge, slower highlights at the banks, descending streaks and foam at the cascade. **Play Canoe 72.cmd** shows the opposite flow direction. **Play River.cmd** and **Play Falls.cmd** show the interior river. **Play Boundary.cmd** opens the side inlet. Each checkpoint launcher uses a private save.

The animation uses the scene clock and the existing river course. The camera only selects visible stretches. The riverbed, wading limits, bridge and canoe travel use the same gameplay geometry. For a fixed-camera preview, add `--preview` after the output directory in the canoe test below. Each seed writes 72 frames of uncompressed RGBA in `river.rgba` at 1280 × 800 and 24 fps. Only the water animation advances in these frames.

**Canoe on seed 72** — Start **Play Canoe 72.cmd** for a private copy of a cleared room 2. Press **Esc** to resume, then **E** at the canoe beside the bridge. The camera follows the river to room 8. Step into the room or press **E** again at the shore to go back. On Linux, `python3 scripts/canyon-review.py --site canoe` opens the staged checkpoint. Use `build/deathward --canyon-expedition --short-dev --seed 72 --save "$HOME/roughshod-canoe-72.save"` for a separate run.

Boundary and interior rivers can have canoes between successive rooms with safe landings and a continuous stretch of water. A single river room gets no canoe. Clear the departure room first. Seals stop boarding and a locked passage costs the usual keys once, shared with the walking route. You can sail to an undiscovered room even without a direct passage. The room counts as visited when you land. Quitting during the ride saves your progress. Changing the room size or rebuilding the river recalculates both landings.

**First visit by canoe on seed 715** — On Linux, start with `build/deathward --canyon-expedition --short-dev --seed 715 --save "$HOME/roughshod-bridge-715.save"`. Cross the room 1 bridge and press **E** beside the moored canoe to reach room 8 directly.

Run `ctest --test-dir build -R '^canyon_canoe(s|_game)$' --output-on-failure` with a graphics display. Use `build/deathward_gds_tests --canoe <output-directory>` for the approach and boarding checkpoints (`bridge.save` and `canoe.save`) and five camera views per seed. Seed 72 uses the output directory and seed 715 uses its `seed-715` subdirectory.

On Windows open `E:\Roughshod\canyon-transfer\bend`. Start **Play Boundary.cmd** for the far bank and waterfall or **Play River.cmd** for the three-room stream. **Play Falls.cmd** starts next to the interior cascade. Press **Esc** to play. On Linux run `python3 scripts/canyon-review.py --site inlet --short-dev`, substituting `ford` or `falls` for the other two views. Each opens a private copy. These [review checkpoints](reports/dust-devils/bend/README.md) skip the approach fights.

Start a fresh campaign with `python3 scripts/canyon-review.py --layout 42-14-110`. **Canyon river** in **Rooms → Size and routes** enables the seeded native course. Light water permits wading. Deep water blocks movement outside the bridge. Use **Apply & rebuild floor** to change the setting and **Save** to export. Compare with `python3 scripts/canyon-review.py --layout 42-14-110 --river off`. The game accepts `--canyon-river on|off` for fresh expeditions and one-floor runs. An existing save keeps its own choice.

**Three-hit campfires** — Open `E:\Roughshod\canyon-transfer\campfire\Play Camp.cmd` for the entrance ring or **Play Fireplaces.cmd** for seven independent fires in room 5. Press **Esc**, point at the fire and shoot with the **right mouse button**. Each projectile knocks the flame back, scatters sparks and reduces its heat, light and crackle. The third leaves a brief grey plume and charred logs. Enemy bullets travel through lit campfires. After the last hit you can walk and shoot through the ring. Enemy targeting stays on enemies. The **Ambience** volume controls the crackle.

On Linux use `python3 scripts/canyon-review.py --site camp --short-dev` or substitute `fires`. Both kinds of flame cost half a heart by default. Change **Rooms → Doors and breakables → Fire contact damage** to adjust the amount. Setting zero protects the player. Enemy damage follows the fireplace rules. Room changes and saving preserve each fire's progress. A new run starts with fresh fires. Use `build/deathward_gds_tests --canyon-camp <output-directory>` to capture both checkpoints and the heat stages, and `build/deathward_audio_tests --campfire` to check the mixer.

For [dust at the elevated bridge](reports/dust-devils/air/compare.html), open `Play Dust.cmd` in the earlier **air** folder or run `python3 scripts/canyon-review.py drift --short-dev`.

### Combat barricades on seed 715

Open `E:\Roughshod\canyon-transfer\barricades\Play Timber.cmd` or **Play Rockfall.cmd** in the same folder. Each starts a private copy of the same approach to room 2. Press **Esc** and let the cowboy finish walking. Dodge back toward the entrance with **Space** and a movement key. Defeat the enemies or press **F3** to test the collapse. The entrance then stays open on revisits.

**Play Stairs.cmd** starts at the foot of the wooden stairs on seed 715 with the lower encounter cleared. Press **Esc** to walk up into room 3. Both the stairs and the raised bridge close with timber.

Each exit uses its own surface. Stairs, chutes, bridge decks, landings and mine frames get timber. Natural canyon gaps get silent rockfall, including the road below the trestle. The development switch changes the presentation on natural gaps only. Victory releases the combat seal immediately, while any separate key requirement remains. A discovered old mine also waits for victory.

To reproduce the comparison on Linux, run these commands from the repository root with a graphics display. The checkpoint must come from the same build as the game.

```sh
review=$(mktemp -d)
build/deathward_gds_tests --barricades "$review"
build/deathward --canyon-expedition --short-dev --save "$review/stairs.save"
for style in timber rockfall; do
    cp "$review/barricade.save" "$review/$style.save"
    build/deathward --canyon-expedition --short-dev --barricade "$style" --save "$review/$style.save"
done
```

### Generated cliffs and stair forks

The earlier cliff review uses the **bend** folder on E:. Keep each review's saves with its own build. The older C: review directory is no longer available on this machine.

To [compare the plateau scenes and the two types of fire](reports/dust-devils/beacon/compare.html), open `E:\Roughshod\canyon-transfer\bend\Play Heights.cmd`. Choices **1–5** visit the two ends of the bridge, the water tower, the loaded cart and the stone arch. **6** opens seed 5 in room 5 with seven active fireplaces. **7** opens the lit entrance fire, the same checkpoint as **Play Camp.cmd**. Each choice opens a private copy. Press **Esc** to play. On Linux use `python3 scripts/canyon-review.py --site fires` or substitute `camp`, `cart`, `tower`, `ruins`, `west` or `east`. The two fire checks use normal health. The five overlooks use test travel and clear their encounters for inspection.

Inspect the [minimap comparison](reports/dust-devils/sundial/compare.html). At 1368 pixels wide the map now starts at column 1177. Click it or press **M** to open the full terrain map. Press **Esc** to close it.

On this Windows machine, double-click `E:\Roughshod\canyon-transfer\bend\Play Canyon.cmd`. It runs the main game on seed 42. The equivalent PowerShell command is

```powershell
& "E:\Roughshod\canyon-transfer\bend\cmake\Release\deathward.exe" --canyon-expedition --seed 42 --short-dev --save "E:\Roughshod\canyon-transfer\bend\review.save"
```

On Linux, run `./build/bend/deathward --canyon-expedition --seed 42 --short-dev --save "$PWD/build/bend/review.save"`. Repeat the command to resume. Keep earlier saves with their matching build.

For a fresh run, open **Play Layout.cmd** in the **bend** folder. Choose **1** or **2** to start seed 42 with nine rooms at 110% or 111%. Keys 3–8 open larger layouts. **X** cancels. On Linux, run `python3 scripts/canyon-review.py --layout 42-9-110` or `python3 scripts/canyon-review.py --layout 42-9-111`. The [eight layouts](reports/dust-devils/minimap/compare.html#layouts) show the matching key and command. Each launch starts in a separate save directory and enables Game Tuning. To keep an edit, save a named experiment from the editor.

For the largest map, use **Play Wide Canyon.cmd** in the same Windows folder. On Linux run

```sh
./build/beacon/deathward --short-dev --canyon-expedition --seed 879 \
  --overrides build/beacon/presets/879-15-150.json --save "$PWD/build/beacon/wide-review.save"
```

This starts at the entrance with 15 sites at 150% size. Press **M** or click the top right map, then **Esc** to return. The [layout comparisons](reports/dust-devils/minimap/compare.html) include launch commands for all eight [editable profiles](reports/dust-devils/minimap/presets). Use a separate save for each experiment. Resuming a save restores its existing settings. These profiles start uncapped unless you add `--fps-cap 60`.

To walk around the entrance fire, open **Play Camp.cmd** in the **bend** folder or run `python3 scripts/canyon-review.py --site camp --short-dev` on Linux. Both start from a private copy. Press **Esc** if paused. The [comparison](reports/dust-devils/firelight/compare.html#bee-near) adds two test actors at measured distances.

For a short visibility check open **Play Crossing.cmd** beside those launchers. The Linux equivalent is `./build/beacon/deathward --short-dev --canyon-crossing --seed 42 --fps-cap 60`. It starts the crossing in its own short development session. Check the west stairs, underpass and deck against [the crossing comparisons](reports/dust-devils/trestle/compare.html). This route keeps your saved expedition separate.

Walk under the bridge, clear the room on the other side and take the west stair. Check the bend where the road splits. Cross the deck and try the descent. Pause and open **Game Tuning → Rooms → Size and routes**. Compare 110% and 111% with **Apply & rebuild floor**. Try a nominal span of 10 tiles at 75% for the narrow approach. Use **Save** for the experiment and **Open** or `--overrides` to reload. [Compare the generated cliffs](reports/dust-devils/survey/compare.html).

For a short [stair test](reports/dust-devils/routes/README.md), open **Play Stair.cmd** beside **Play Canyon.cmd**. On Linux, run `python3 scripts/canyon-review.py --landing --short-dev --root build/beacon`. It skips earlier fights to show seed 15 on the fourth floor at 150% with a nominal span of 20 tiles. Press **Esc** and walk left up the stairs. Each launch makes a separate copy.

For an immediate fight, use the matching launcher and saved encounters from the repository root. Start the fourth-floor fight on Linux with `python3 scripts/canyon-review.py lastcast --short-dev --root build/beacon`. In Windows PowerShell, run

```powershell
py -3 scripts/canyon-review.py lastcast --short-dev --root "$env:LOCALAPPDATA\Roughshod\canyon-transfer\beacon"
```

Press **Esc** to continue. Try `10-2-launch` to see the spider leave the nest or `15-7-boulder` for the split. Replace the name with `--list` for the full selection. Each launch uses a new copy. The older Outpost, Survey, Summit and Switchback saves require their original builds.

### Hives, hawks and runners

Use `python3 scripts/canyon-review.py tether --short-dev --root build/preserved-outpost` on Linux. For Windows, run this from the repository root in PowerShell with Python 3 installed.

```powershell
py -3 scripts/canyon-review.py tether --short-dev --root "$env:LOCALAPPDATA\Roughshod\canyon-transfer\outpost"
```

The launcher copies the chosen save into a fresh directory. Press **Esc** to resume. Try `hive` for the hive keeper, `bullrush` for the buffalo, `snowbound` for the jumping hare, `upheaval` for the stone stack and `tilt` for the mask. Use `--list` to browse the [292 keys](reports/dust-devils/outpost/launches.txt). Keep the Windows `--root` argument when switching fights.

To start at the entrance on this PC, double-click `%LOCALAPPDATA%\Roughshod\canyon-transfer\outpost\Play Canyon.cmd` or run the same command in PowerShell.

```powershell
& "$env:LOCALAPPDATA\Roughshod\canyon-transfer\outpost\cmake\Release\deathward.exe" --canyon-expedition --seed 42 --short-dev --save "$env:LOCALAPPDATA\Roughshod\canyon-transfer\outpost\review.save"
```

Open **Game Tuning** from pause to edit and export settings. [Compare the combat frames](reports/dust-devils/outpost/compare.html) and [read the test results](reports/dust-devils/outpost/README.md).

### Wheels, wings and carriers

Use `python3 scripts/canyon-review.py motherlode --short-dev` and press **Esc**. Watch the loaded wheels rise on the left. Try `boulder` to play through the split, `wildfire` for the jumping hare or `diveview` for the diving bird. Each launch uses a private copy. [Open all 48 comparisons](reports/dust-devils/riders/compare.html) or see [the coverage and remaining cases](reports/dust-devils/riders/README.md).

### Mine carts and hot coals

Use `python3 scripts/canyon-review.py brazier --short-dev` and press **Esc**. Follow the moving fire left of the player. Try `crosswind` for a closer view, `doused` for the spent ring, `bend` for the loaded cart just before a turn or `spark` for a hot coal in the air. Your inputs will change the outcome. The [18 before-and-after views](reports/dust-devils/freight/compare.html) follow identical inputs. [Play and verification notes](reports/dust-devils/freight/README.md) cover the cart scale and limits on curves.

### Leaps, throws and charges

Use `python3 scripts/canyon-review.py pitcher --short-dev` and press **Esc**. Look left of the player for a green coat lifting a clay pot. The rabbit crosses the fight. Try `bound` for the short jump, `skyward` for the high leap, `pounce` for the spider, `thunder` for the heavier buffalo and `flask` for the blue coat. Enable helpers in **Game Tuning → View** to compare the targeting circles. Each launch uses a private copy. [Generate the saves and compare the frames](reports/dust-devils/leaps/README.md).

### Fitted rail yards

Use `python3 scripts/canyon-review.py 38-3-boss --short-dev` and press **Esc** to play the repaired yard. The track now follows the open ground around the right bend and the lower loop. Use `10-3-boss` for the earlier layout that already fit. [Compare the four changed layouts](reports/dust-devils/rails/compare.html) or [recreate the saves](reports/dust-devils/rails/README.md#reproduce).

### The mask and the iron hatches

Run `python3 scripts/canyon-review.py mask --short-dev` and press **Esc**. Look left for the turquoise mask. Shoot the pursuer and track the two targets. Use `parting` to start after the split. Use `crank` for the iron hatch. The blue stone on top turns red when ordinary shots deal damage. Try `violet` to see the eagle take a hit as it charges. [Choose a starting point](reports/dust-devils/shells/README.md#play-a-fight) or [compare the two versions](reports/dust-devils/shells/compare.html). **Game Tuning → View** retains zoom, helper visibility and experiment export. [Recreate the checkpoints](reports/dust-devils/shells/README.md#reproduce) if the build changes.

### Burrowers, eagles and ore carts

Run `python3 scripts/canyon-review.py rise --short-dev` to begin before the burrower fires on floor 8. Press **Esc**. Try `talon` for the ordinary eagle, `violet` for a hit during the homing attack or `double` for opposing shots. In **Game Tuning → View**, switch helpers on or change the zoom and save the experiment. [Choose a starting point](reports/dust-devils/quills/README.md#play-a-fight) or [compare the two versions](reports/dust-devils/quills/compare.html). The launcher works with private copies. If the build or saves change, [recreate the checkpoints](reports/dust-devils/quills/README.md#reproduce) with matching executables.

### Cacti and spider nests

Run `python3 scripts/canyon-review.py open --short-dev`. Press **Esc** to watch the violet sack above the player release a spider. Use `rattle` to see a shake without a birth, `scuttle` for a walking cactus or `bud` to watch a scatter attack. [All 16 starting saves](reports/dust-devils/growths/README.md#play-a-fight) open in the main game using private copies. In **Game Tuning → View**, change zoom or helpers and save the experiment to reuse the settings. [Open the comparison gallery](reports/dust-devils/growths/compare.html).

### Stone wheels and traps

Run `python3 scripts/canyon-review.py axes --short-dev`. Press **Esc**. Look just below and to the right of the player. The orange tips point along the *next* four shots. Try `draw` for the moving blue fragments, `quake` for the jump or `ember` for the beam. [Choose from 13 moments](reports/dust-devils/wheels/README.md#play-a-fight) or [compare the two renderers](reports/dust-devils/wheels/compare.html). Each run uses a private copy. Use **Game Tuning → View** to change zoom and helpers, then save an experiment to reuse the settings.

### Iron guards and scavengers

Run `python3 scripts/canyon-review.py guard --short-dev`. Press **Esc** and circle the guard. Its iron plate blocks ordinary shots from the front. Aim at the red side. Try `pair` for the moment the ore separates, `hinge` to fight the original carrier or `rust` for the red bird. [All nine fights](reports/dust-devils/iron/README.md#play-a-fight) use a private copy of earned progress. **Game Tuning → View** controls zoom and helpers. You can export your settings from the same editor.

### Lanterns and stone spiders

Start with `python3 scripts/canyon-review.py lamp --short-dev` and press **Esc**. Look for the bright stone just above and to the right of the player. Step aside before the beam fires. Replace `lamp` with `return` to see the returning cart, `husk` to follow the splitting insect or `spurs` for the spider's four-way volley. In **Game Tuning → View**, turn helpers on to compare the guide lines with the bright stones on its back. Turn them off to judge the warning by itself. Each launch starts from a fresh copy. [See the 12 checkpoints](reports/dust-devils/lanterns/README.md#play-a-fight) or use `python3 scripts/canyon-review.py --list` for the full selection.

### Vegetation and campsite

Run `python3 scripts/canyon-review.py --site camp --short-dev` to begin beside the [seed 42 entrance fire](reports/dust-devils/camp/README.md). Press **Esc** and walk through the ring. Contact costs half a heart by default. [Compare the light](reports/dust-devils/camp/compare.html) as the player returns under the bridge.

The [entrance](reports/dust-devils/plants/entrance-roughshod.png) also has a stopped cart, sacks, a barrel, a lantern and a woodpile beside the tracks. Open **Esc → Game Tuning → View** and type a vegetation percentage. **Apply** updates the current scene. At 0% the rocks, cargo and tracks remain. At 250% the renderer uses one Dust Devils sampling pass. At 500% it includes a second plant pass. Save the experiment to carry this through `--overrides`. To check room size, change the scale under **Rooms** and choose **Apply & rebuild floor**. In the [comparison](reports/dust-devils/plants/compare.html), choose **Same terrain → Plants only** for the silhouettes or scroll down to see the playable camp at 75%, 110% and 150%.

### Temple Pass

Start a fresh nine-room floor with `./build/deathward --short-dev --canyon-floor --seed 3`. Leave the entrance toward the upper right. Climb the worn stone road between the lanterns into **2**, clear the fight and follow the paving through the arch. Turn toward the upper left and descend into **6**. Rockfalls seal both paths at the foot during the fight. You can return over the plateau after clearing the far room. Seed **13** approaches from the other side.

On floors with 9–14 rooms the generator can raise one ordinary two-exit bend with clear approaches to the south and west. The room count and connections stay the same. The generator reserves the outer banks and, on interior river seeds, the entrance routes for water and canoe landings. It makes the same reservations with rivers disabled so the pass stays put when you toggle water or resize the floor. Some layouts have no suitable bend. The 15-room floor keeps Sun Temple with one paved approach.

Run `./build/deathward_gds_tests --temple-pass` for the two-way movement, combat and checkpoint tests. Add a directory argument to save in-game screenshots on a machine with a display. For the WASD test, run `./build/deathward --headless --autoplay-floor --seed 13 --output build/temple-pass`. Autoplay computes short steering targets along the generated approach to handle the diagonal stretch before the climb. No manual waypoints are needed.

### Canyon terrain and cliff extension

The [canyon realism plan](canyon_realism_plan.md) records the seven landscape ideas, their priorities and the comparisons for each change.

Start with seed 3 above. On the way up Temple Pass, look along the back of the raised room. The surrounding cliffs extend toward the plateau. The plateau keeps its original size, surface and collision. Open **Esc → Game Tuning → View → Scenery → Cliff extension** and apply the change to compare both versions during the same encounter.

In the same group, **Background cliff lift** raises upper rock behind the rooms by up to **8%** by default. Try **0%** and **8%** without moving the player, then zoom out to see the upper shelves. The lift stays fixed in the world when you turn the camera. It protects nearby ground, approaches and room edges. Apply changes the rendered rock without resetting the fight. Game Tuning saves custom values as `view.background_cliff_percent` and uses 8% when an older file omits it.

Open **Esc → Game Tuning → View → Scenery**, or search for **creek**. New floors use **Creeks and slides**. This places up to one creek on a broad dry passage and one landslide at another cliff base. On seed 3, leave camp toward the trading post for A+ and take the trail from room 6 toward room 9 for the slide. Seed 72 has B between rooms 2 and 6.

| Creek A+ (erosion) | Creek B (dried mud) | After Apply |
|---|---|---|
| On | On | The floor seed picks the first surface. Additional creeks alternate between eroded sand and cracked clay. |
| On | Off | Every creek has eroded sand with a slightly darker center. |
| Off | On | Every creek has cracked clay. |
| Off | Off | Clear creek tint and gravel. Keep the same landslide. |

**Dry lake beds** lets some creeks widen into a small basin at one room edge. Turn it off to leave the underlying creek in place. The channel and basin avoid wagon tracks, rivers and the middle of the room. Search **creek** in the **View** tab to find the channel, bend and basin controls.

Use **Apply changes** to see a change on the current floor. **Dry creek beds** skips slides and by default selects roughly one in three eligible trails, up to three creeks per floor. Separate creeks never share a room. A single creek can follow two connected passages. **Landslides** shows only rockfalls, and **Original** disables all passage scenery. Ground detail controls the tint and cracks. Gravel remains visible with Ground detail off.

**Save** and **Open** retain `view.creek_erosion`, `view.creek_dried_mud`, `view.continuous_creeks` and `view.dry_lakes`. All default to on. The `view.passage_scenery` values 4–6 select Creeks and slides, Dry creek beds and Landslides. Existing v3 profiles with 0 or an omitted passage setting retain Original. IDs 1–3 keep the historical C1 previews.

#### Continuous dry creeks

**Esc → Game Tuning → View → Scenery → Continuous dry creeks** defaults to **On**. Press **Apply changes** to update the current floor. Off restores the original creek endings and leaves any dry lake, landslide and Wind arch in place.

On suitable floors, the first creek curves around the outside of a clearing and follows a second passage. Both sections share one surface and count as one creek. The bend needs two dry passages around a corner, away from room centers, roads and water. If the wider turn cannot fit, the generator tries a tighter one. If neither fits, it keeps the original channel.

Use **Creeks and slides** or **Dry creek beds** with at least one creek surface enabled. On seed 26 look in room 2 between rooms 8 and 6. On seed 42 look in room 6 between rooms 2 and 5. To jump there, press **M**, enable **Dev Reveal Map**, select the room and press **T**.

**Save** writes `"continuous_creeks": false` under `settings.view` when disabled. **Open** and `--overrides` both restore it. Profiles without this key inherit On. The setting leaves the selected passage mode and creek limit intact.

#### Mine approach

Go to **Esc → Game Tuning → View → Scenery → Mine approach**. The default is **On**. Use **Apply changes** to show or hide the mining equipment on the current floor. **Save** records `"mine_approach": false` under `settings.view` when disabled. **Open** and `--overrides` restore it. An omitted key uses On.

On floor three of seed 19, look for the gold pan in room 6, then stacked timber and a lantern in room 8. Seed 10 has the timber stack in room 7. [The two Windows launchers](canyon_realism_plan.md#f4-mine-approaches) start from separate paused checkpoints. Press **Esc** to resume.

Each group needs flat ground beside a cliff along a public approach to a rail yard. The props fade when they obscure the player and do not block movement or shots. The decorative ore cart and hoist have been removed. The smaller moving cart in the clearing is a ranged enemy. The switch leaves the boss room and its rails alone. Isolated decorative rail segments stay absent from the canyon in both settings.

#### Wagon wreck and flood debris

Open **Esc → Game Tuning → View → Scenery**. Both options default to **On**. Use **Apply changes** to compare in place without rebuilding the floor. Keep **Ground detail** enabled so the road and dry creek surfaces are visible.

| Setting | Where to look | Key under `settings.view` |
|---|---|---|
| Wagon wreck | An overturned wagon and spilled sacks outside a sharp bend on the existing wagon road. Try seed 34, room 5. | `wagon_wreck` |
| Flood debris | A fallen tree with a broken barrel at the edge of a dry creek. Try seed 72, near room 2. Requires an enabled dry creek style. | `flood_debris` |

Each option allows up to one scene per floor. The game skips sites that lack space or level, dry ground. The props are cosmetic and fade when they obscure the player. **Save** records disabled switches as `false`. **Open** and `--overrides` restore each independently. Older profiles inherit both options. See the [comparison and Windows shortcuts](canyon_realism_plan.md#wagon-wreck-and-flood-debris).

#### Riverbank washing station

Try floor 1 of seed 38 in room 2 below the bridge, or seed 34 in room 2 beside the canoe. Look for a sloping screen, gold pan and wooden box. The game places at most one station on a floor and skips banks without enough dry space beside shallow water. See the [matched views and Windows launchers](canyon_realism_plan.md#riverbank-washing-station).

Use **Esc → Game Tuning → View → Scenery → Prospector's wash** and **Apply changes** to show or hide the group in place. The default is **On**. The switch is independent of **Mine approach** and **Ground detail**. **Save** records `"prospector": false` under `settings.view` when disabled. **Open** and `--overrides` restore it. Profiles without this key inherit On.

#### Last night’s camp

Go to **Esc → Game Tuning → View → Scenery → Last night's camp**. Choose **Apply changes** to compare in place. The default is **On**. Look for a folding camp bed and a log with a cup on one end in a dry recess. The planner leaves unsuitable floors alone. This setting is independent of the starting campfire, other scenery switches and ground detail.

**Save** records `"overnight_camp": false` under `settings.view` when disabled. **Open** and `--overrides` restore it. Older profiles inherit On. See the [matched views and Windows launchers](canyon_realism_plan.md#last-nights-camp).

#### Cactus valley

Use **Esc → Game Tuning → View → Scenery → Cactus valley** and **Apply changes**. The preview starts **Off**. It finds one suitable dry room and groups cacti along its sandstone ledges. Floors without enough supported ledges stay unchanged. **Vegetation** adjusts the number of visible plants. At 0% the entire group disappears. **Save**, **Open** and `--overrides` use `settings.view.cactus_valley` when enabled.

[Compare the room](/mnt/e/Roughshod/canyon-transfer/cactus-valley/Compare.html) at `E:\Roughshod\canyon-transfer\cactus-valley\Compare.html`. Try `E:\Roughshod\canyon-transfer\cactus-valley\Play Fight 42.cmd` for live combat or `E:\Roughshod\canyon-transfer\cactus-valley\Play Valley 42.cmd` for a quiet inspection of the same ledge.

#### Dry river basin

Use **Esc → Game Tuning → View → Scenery → Dry river basin** and **Apply changes**. Start with **Ground detail** enabled and a passage setting that includes dry creeks. The switch starts off. It lets one creek end spread along the sandy edge of a dry combat room. A+ retains eroded sand and B shows cracked clay. Gravel uses the same rock model as the ford.

The small **Dry lake beds** switch and its size and chance controls still work independently. A creek that bends through a clearing can spread at either outer end. If neither bank fits, switching this on leaves the original floor visible. **Save**, **Open** and `--overrides` use `settings.view.dry_river_basin`. The default is omitted from exported profiles.

[Compare six playable examples](/mnt/e/Roughshod/canyon-transfer/dry-river-basin/Compare.html) at `E:\Roughshod\canyon-transfer\dry-river-basin\Compare.html`. Start with `E:\Roughshod\canyon-transfer\dry-river-basin\Play Basin 72.cmd` or `E:\Roughshod\canyon-transfer\dry-river-basin\Play Fight 72.cmd`. Both use a private save in room 6 with the basin enabled.

#### Collapsed canyon

Open **Esc → Game Tuning → View → Scenery → Collapsed canyon** and select **Apply changes**. The switch starts **On**. It can add one broken sandstone shelf with fallen slabs and a fan of small rocks at the edge of a dry combat room. Look along the back wall. Some floors have no suitable ledge.

The change is live. It leaves the floor layout, collision, aiming and combat unchanged. Switching it off records `"collapsed_canyon": false` under `settings.view` on **Save**. **Open** and `--overrides` restore that choice. Older presets without the field inherit **On**. The retired excavation switch is ignored.

#### Desert oasis (room)

D5 was skipped. The earlier preview remains available and defaults to Off.

Open **Esc → Game Tuning → View → Scenery → Desert oasis (room)** and select **Apply changes**. The preview starts **Off**. It looks for a dry cliff beside an ordinary encounter. The spring fills a shallow pool you can walk through at normal speed. The player can still shoot and dodge across the bank. If the floor has no suitable site, the setting stays enabled for later floors.

**Vegetation** controls the bank plants. Switch the oasis off to restore the dry ground cover. **Save** records `"desert_oasis": true` under `settings.view` when enabled. **Open** and `--overrides` restore it independently of **View → Vista scenes → Desert oasis**, which controls distant scenery.

[Compare the room with and without water](/mnt/e/Roughshod/canyon-transfer/desert-oasis/Compare.html) at `E:\Roughshod\canyon-transfer\desert-oasis\Compare.html`.

#### Eroded sandstone basin

D6 was skipped. The earlier preview remains available and defaults to Off.

Open **Esc → Game Tuning → View → Scenery → Eroded sandstone basin** and select **Apply changes**. The preview starts **Off**. Look along the cliff for worn sandstone ledges above the sand. The game skips sites where a passage, river, another room identity or nearby scenery would interrupt the formation. The floor stays flat.

This switch works without regenerating the floor. **Save** records `"eroded_sandstone": true` under `settings.view` when enabled. **Open** and `--overrides` restore it independently of **Collapsed canyon** and **Desert oasis (room)**.

[Compare the wall at different room sizes](/mnt/e/Roughshod/canyon-transfer/eroded-sandstone/Compare.html) at `E:\Roughshod\canyon-transfer\eroded-sandstone\Compare.html`.

#### Abandoned frontier settlement

Open **Esc → Game Tuning → View → Scenery → Abandoned frontier settlement** and select **Apply changes**. The switch starts **On**. The game places the boarded storefront and its well together on a suitable dry ledge above a combat room. They are scenery. The route and the fight stay the same.

**Save** records `"abandoned_settlement": false` under `settings.view` when disabled. **Open** and `--overrides` restore the setting. The switch applies live and works independently of Open vistas.

[Compare the room with and without the settlement](/mnt/e/Roughshod/canyon-transfer/abandoned-settlement/Compare.html) at `E:\Roughshod\canyon-transfer\abandoned-settlement\Compare.html`.

#### Ancient ruins

Open **Esc → Game Tuning → View → Scenery → Ancient ruins** and select **Apply changes**. This preview starts **Off**. Look for a sun emblem above two sandstone pillars on the far rim of an ordinary combat room. The opening is part of the scenery. It has no route or interaction.

The game looks for one dry shelf that can support the entire structure after placing other room scenery. The settlement keeps its location. If no suitable shelf remains, the floor stays as it was. Apply works without rebuilding the floor. **Save** records `"ancient_ruins": true` under `settings.view` when enabled. **Open** and `--overrides` restore it.

[Compare the room with and without the ruins](/mnt/e/Roughshod/canyon-transfer/ancient-ruins/Compare.html) at `E:\Roughshod\canyon-transfer\ancient-ruins\Compare.html`.

#### Wind-exposed plateau

Use **Esc → Game Tuning → View → Scenery → Wind-exposed plateau → Apply changes**. The switch starts **Off**. On seed 3, climb to Temple Pass and watch the sand cross the rock on either side of the paving. Signal Ridge, Smuggler’s Perch and Sun Temple use the same wind direction. Grass responds to the existing vegetation setting.

**Save** records `"wind_exposed_plateau": true` under `settings.view`. **Open** and `--overrides` restore it. Switching the effect on or off keeps the current encounter. Only a floor with a suitable elevated room will show a change. The setting works independently of Open vistas and leaves the trestle alone.

[View the matched comparisons](/mnt/e/Roughshod/canyon-transfer/wind-exposed-plateau/Compare.html) at `E:\Roughshod\canyon-transfer\wind-exposed-plateau\Compare.html`. To play with the effect enabled, open `E:\Roughshod\canyon-transfer\wind-exposed-plateau\Play Pass 3.cmd`.

#### Open vistas

In an expedition, use **Esc → Game Tuning → View → Scenery → Open vistas** and **Apply changes**. Open vistas defaults to **On**. Applying it rebuilds the visible terrain in place. Walk up to the sandstone rim to look down. Movement, shots and mouse targeting retain the original wall boundary.

Under **View → Vista scenes**, set **Vistas per floor** to **1** or **2**. Choose any combination of **Riverside cabin**, **Riverside ranch**, **Abandoned mine**, **Desert oasis** and **Deep canyon**. Only eligible outer walls open, and each scene can appear once per floor. Turning off all five closes every overlook. **Circling eagle** adds one decorative bird per floor with a suitable vista. It favours the deep canyon. Vegetation density affects plants on the banks.

**Wider overlooks** starts **On** under **View → Vista scenes**. It pulls back the side cliffs and far bank independently, including on floors with only one vista. A nearby route can limit one direction. Intimate keeps its compact footprint, and connected valleys keep their shared shape. Turn this off and choose **Apply changes** to see the previous cliffs without changing the room or restarting. **Save** records the off choice as `"vista_open_banks": false` under `settings.view`. The control is independent of Valley scale and Join nearby vistas.

**Vista chance** accepts a whole percentage from **0** to **100**. The floor seed determines a single threshold for the entire floor. At **100%** every floor with a suitable site opens. At **0%** every wall stays closed. Changing the chance and applying it again keeps the same sites and landscapes. **Vistas per floor** caps the number of openings on a floor that passes this check.

Try [the interactive frequency review](/mnt/e/Roughshod/canyon-transfer/vista-floors/Review.html) at `E:\Roughshod\canyon-transfer\vista-floors\Review.html` or run `E:\Roughshod\canyon-transfer\vista-floors\Play Cabin 43.cmd`. At the usual 110% room scale, seed 43 opens a ranch and a cabin at 76%. Enter 75% and choose **Apply changes** to close both. Return to 76% and set the cap to one to keep only the ranch. **Save**, **Open** and `--overrides` use `settings.view.vista_chance`. The default 100% is omitted from exports. Existing profiles keep their explicit choices.

**View → Vista scenes → Valley scale** applies live and exports as `settings.view.vista_scale`. Choose **Original** (0, default), **Intimate** (1), **Expansive** (2), **Varied** (3) or **Wide** (4). Intimate brings the landscape closer and raises its floor. Expansive makes the valley wider and deeper. Varied uses the floor seed to choose a size and alternates sizes when two overlooks fit. If a larger opening could expose nearby terrain or encroach on a protected route, that site retains Original. The room and camera stay put.

**Wide** gives the valley 12.5% more horizontal space at its original depth, where the terrain permits.

**Join nearby vistas** starts **On** under **View → Vista scenes**. With the cap at **2**, the generator looks for two rooms overlooking the same valley. It can select different rooms and move the openings along eligible cliffs. Two wet landscapes share a flowing creek. Beside a mine, the creek ends in a pool and the valley continues dry. The valley is scenery and adds no travel route.

The two scenes must have the same floor height. Deep canyon has a unique depth and Varied uses different depths, so those views stay independent. If the terrain or enabled scenes cannot support a pair, the generator keeps the independent views. The cap of **1** selects the first independent site, which can differ from either end of a shared valley.

Turn **Join nearby vistas** off and choose **Apply changes** to see the independent placement on the same map. **Save** records this as `"vista_join": false` under `settings.view`. Open the [paired comparison](/mnt/e/Roughshod/canyon-transfer/vista-pairs/Compare.html) at `E:\Roughshod\canyon-transfer\vista-pairs\Compare.html`. Run `E:\Roughshod\canyon-transfer\vista-pairs\Play From Start 87.cmd` to play the full floor.

[Compare the original, wider and connected views](/mnt/e/Roughshod/canyon-transfer/vista-join/Compare.html) at `E:\Roughshod\canyon-transfer\vista-join\Compare.html`. Run `E:\Roughshod\canyon-transfer\vista-join\Play Ranch 43.cmd` or `E:\Roughshod\canyon-transfer\vista-join\Play Cabin 43.cmd` to inspect opposite ends of one creek. Both launchers use a private save with the local fight cleared.

[Compare the three sizes and the ranch revision](/mnt/e/Roughshod/canyon-transfer/vista-depth/Compare.html) at `E:\Roughshod\canyon-transfer\vista-depth\Compare.html`. Use **1**, **2** and **3** for Original, Intimate and Expansive, **S** to drag a divider or **G** for all three. The new ranch has just the turning windmill. Earlier galleries show the retired water tower.

Under **View → Vista scenes** you can also turn **Chimney smoke**, **Distant campfire**, **Grazing horses** and **Ranch windmill** on or off separately. The four switches default to On within Open vistas. The two cabin effects need a cabin. The horses and windmill need a ranch with enough dry ground. To see the previous quiet version, uncheck all four and apply. These use `vista_chimney`, `vista_campfire`, `vista_horses` and `vista_windmill` in the same View export. [Compare the activity](/mnt/e/Roughshod/canyon-transfer/vista-life/Compare.html) at `E:\Roughshod\canyon-transfer\vista-life\Compare.html`.

The earlier **View → Vista scenes → Continuous sandstone** experiment stays off in the scale study. Enabling it bends the ledges along the far wall. Some streams turn behind a rock spur before coming back into view. The option starts off, applies live and exports as `settings.view.vista_ridges`. It only affects open vistas. [Compare the ridges](/mnt/e/Roughshod/canyon-transfer/vista-ridge/Compare.html) at `E:\Roughshod\canyon-transfer\vista-ridge\Compare.html`. Older settings that include the removed settlement still load. The editor discards the obsolete switch.

[Compare the scenes](/mnt/e/Roughshod/canyon-transfer/vista-scenes/Compare.html) at `E:\Roughshod\canyon-transfer\vista-scenes\Compare.html`. Try **seed 10, room 6** or **seed 2, room 5** with one scene selected. **Seed 5** at **150% room size** with both nominal size fields set to **20 tiles** shows two sites with the default selection. **Seed 42** stays enclosed at the standard development size. See the [Windows launchers](canyon_realism_plan.md#e-open-vistas).

**Save** records `open_vistas`, `vista_limit`, `vista_cabin`, `vista_ranch`, `vista_mine`, `vista_oasis`, `vista_canyon` and `vista_eagle` under `settings.view` when they differ from defaults. **Open** and `--overrides` restore the choices. Files without `open_vistas` inherit the enabled default. Save with Open vistas off to keep the walls enclosed.

#### Watering stop

Go to **Esc → Game Tuning → View → Scenery → Watering stop** and choose **Apply changes**. The default is **On**. Keep **Ground detail** enabled so the wagon road is visible. Look for a water trough with a hitching post beside the road on dry ground near the river. The game skips the stop if the approach is blocked, the shoulder is too small or the river is too far away.

**Save** records `"watering_stop": false` under `settings.view` when disabled. **Open** and `--overrides` restore it. Older profiles inherit On. See the [matched views and Windows launchers](canyon_realism_plan.md#watering-stop).

#### Riverbank plants

On seed 42, stand beside the bridge in camp. Go to **Esc → Game Tuning → View → Scenery → Riverbank plants** and choose **Apply changes**. The default On moves some grass within each river room into groups of low shrubs and tufts near the bank. Off restores the original grass. Both settings use the same vegetation density slider and leave the floor in place. This switch works independently of **Riverbank trails**, which controls footpaths.

Use **Save** and **Open** to keep the setting. The checkbox uses `view.riverbank_plants`. Turning it off writes `"riverbank_plants": false` under `settings.view`. An omitted key uses On.

#### Breakable cover

**Dried buffalo dung** is the default. In **Esc → Game Tuning → View → Scenery → Breakable cover**, choose **Pack rat nests** or **Tumbleweed clusters** to try another model. **Apply changes** switches every pile immediately, including damaged piles and debris. Save the experiment to use that choice on the next launch.

On seed 72, press **F12** once from the starting room for the pair beside the river in room 2. Room 6 has larger groups. Look for the same variation on a return visit. Shots strip the pile down and dynamite can clear it. The path opens once only debris remains.

Each hit kicks up dust and throws fragments in the direction of the shot. Nests shed wood splinters, tumbleweeds shed straw and buffalo dung breaks into dark crumbs. The final hit adds a larger burst. In **View**, the **Enemy hit effects** controls also set the contact effect for cover. **Enemy death effects** controls the extra burst when cover breaks. Setting either intensity to zero turns off that layer for both enemies and cover.

The editor field is `view.breakable_cover`. In an exported experiment, `settings.view.breakable_cover` uses 0 for pack rat nests, 1 for tumbleweeds and 2 for dried buffalo dung. Files without this field use the current default, including older exports that left out the original nest default. Existing saves keep their placement, health and reward state.

#### Loose stones

Use **Esc → Game Tuning → View → Scenery**. Both switches default to On. Press **Apply changes** to update the current floor. Save the experiment to reuse the selection on the next launch.

| Switch | Where to look | Saved value when disabled |
|---|---|---|
| Cliff stone fans | Seed 42, below the wall between the camp bridge and the arch. The larger rocks stay near the wall and smaller chips spread outward. | `"cliff_stones": false` |
| Riverbank stones | Seed 72, along the shore beside the waterfall bridge in room 2. A group has seven loose stones. | `"riverbank_stones": false` |

Both keys live under `settings.view`. Switching either off leaves the other groups in place. Switching both off restores the original stones. The groups are decorative and separate from landslides, dry creek gravel and solid rocks.

#### Trail placement

Go to **Esc → Game Tuning → View → Trail placement**. Leave **Scenery → Passage scenery** on **Creeks and slides** for the mixed floor. Use **Apply changes** to update the current floor. Use **Save** for a reusable experiment. **Reset this group** returns all nine controls to the loaded baseline.

| Control | Default | Effect |
|---|---|---|
| Wind arch | On | Allow one sandstone span above a dry trail with supporting cliffs on both sides. A floor may have none. |
| Mountain passes | Off | Wear a path down each existing incline and shape the edges into sandstone ledges. Keep the temple paving and existing slope grade. |
| Riverbank trails | Off | Follow the shoreline for at least eight world units where dry ground and bridge or boat clearance permit. |
| Creeks per floor | Automatic | Choose Off or a limit of 1, 2 or 3. Automatic allows one on a mixed floor and up to three in the creek-only preview. |
| Landslides per floor | Automatic | Choose Off or a limit of 1, 2 or 3. Automatic allows one on a mixed floor and all suitable sites in the landslide-only preview. |
| Creek reach into rooms | 100% | Enter 50–150% of the usual reach for the room size. The central half of the room stays clear. |
| Dry lake chance | 67% | Enter 0–100%. The default retains the two-in-three roll on existing seeds. At 100% every creek tries a basin. The Dry lake beds switch must be on. |
| Dry lake size | 100% | Enter 50–150% of the usual basin width and length. If neither end has space the creek stays narrow. |
| Extra road and river gap | 0 | Add 0–5 world units of clearance for creeks, their gravel and basins. Zero retains the original safety margins. |

The visual review rejected both C3 treatments. Leave **Mountain passes** and **Riverbank trails** off for the approved look. Archived previews can still enable them through the optional View JSON booleans `mountain_passes` and `riverbank_trails`. See the [canyon plan](canyon_realism_plan.md#c3-mountain-passes-and-riverbank-trails--rejected).

For a quick arch comparison, follow the wagon tracks out of camp on seed 42 toward room 2. Search **Wind arch**, clear the checkbox and press **Apply changes**. The arch and its shadow disappear while the floor stays in place. Save the result to export `"wind_arch": false` under `settings.view`. Reopen it in the editor or load the file with `--overrides`. An omitted key uses the default On. Original and the isolated passage previews suppress the arch.

The generator places creeks on separate room pairs, then tries slides on other trails. The arch checks the remaining trails, favoring a wagon road. Counts are upper limits. A narrow or wet floor may have fewer suitable sites. Changing these settings leaves encounters, movement, room sizes and roads in place.

For a quick comparison on seed 72, set both limits to **Up to 2**. The first creek runs between rooms 2 and 6 and the first landslide sits between rooms 5 and 6. Look for the extra creek between rooms 5 and 7 and the extra slide between rooms 2 and 8.

The View JSON fields are `trail_creek_limit`, `trail_landslide_limit`, `trail_reach_percent`, `trail_lake_chance`, `trail_lake_size_percent` and `trail_extra_gap`. The two limits use 0 for Off, 1–3 for explicit caps and 4 for Automatic. The exporter omits defaults. Previous presets keep their original placement rules.

Under **Rooms → Canyon terrain**, three switches shape the generated ground. Use **Rebuild floor** after changing the switches because they can affect walking paths.

| Control | Effect |
|---|---|
| Irregular room edges | Adds small pockets around dry clearings. |
| Layered rock shelves | Shapes ridges and gullies along the canyon. |
| Varied passage banks | Widens sections of the approaches between rooms. |

The three switches and Cliff extension default to on, including when opening an older experiment. To compare with the previous terrain, select Original passage scenery, set Background cliff lift to 0%, turn all four switches off and rebuild. Save the experiment to reuse it with `--overrides`. The two-, four- and five-room review layouts keep their original terrain.

### Shallow room slopes

In a generated expedition, open **Esc → Game Tuning → Rooms → Canyon terrain → Shallow room slopes**. Type a whole percentage from **0** to **100**. Choose **Rebuild floor** when ready to return to the entrance. Live-only Apply leaves the floor unchanged. The setting’s help shows which room received a slope or whether the floor had no suitable site.

**0%** keeps the original flat floor. **50%** halves the depth and height of the same formation. **100%** allows an 8 cm hollow and an 11 cm bank. A floor gets at most one patch in a dry ordinary combat room. The feature is independent of elevated rooms and the wind preview. **Save** records a nonzero value as `settings["canyon.room_relief"]`. **Open** or `--overrides` restores it. Older experiments keep flat rooms.

[Compare the three strengths](/mnt/e/Roughshod/canyon-transfer/room-relief/Compare.html) at `E:\Roughshod\canyon-transfer\room-relief\Compare.html`. Open `E:\Roughshod\canyon-transfer\room-relief\Play Fight 42.cmd` to test the bank during combat using a private copy of the inspection save.

### Elevated room size

On a generated canyon floor, open **Esc → Game Tuning → Rooms → Size and routes → Elevated room size**. Type a whole percentage from **75** to **150**. Choose **Apply & rebuild floor** to return to the entrance with the same seed and player build. This resets the floor's encounters and pickups. A live-only Apply leaves the size edit pending.

The percentage controls width and depth together for **Temple Pass**, **Sun Temple**, **Signal Ridge** and **Smuggler's Perch**. The cliffs, paving, cover and spawn points follow the new footprint. The width and grade of the approaches, plateau height and central trestle stay fixed. The ordinary **Room size** control is independent. A site that lacks clearance for enlargement keeps its original size. Select the field to see each room's applied percentage.

Use the field's **Reset** button or enter **100**, then rebuild to restore the original size. Experiments saved in Game Tuning carry `canyon.elevated_size` through `--overrides`. The default is omitted from the JSON, so older experiments use 100% as well.

Run `./build/deathward_gds_tests --elevated-size` to test both approaches at 75%, 100% and 150%, including combat and checkpoint restoration. Add an output directory to write playable experiments and screenshots of each size.

### Five elevated fights

**Signal Ridge** and **Smuggler’s Perch** have natural sand slopes with eroded banks. At **Sun Temple** and both entrances to **Temple Pass**, the paving continues over the rim and disappears into the sand partway down. Look for paired lanterns at the top. The central trestle keeps its wooden stairs, chute and timber barricades.

Use the [15-room experiment](reports/dust-devils/floor/fifteen.json) to play all five. The experiment sets ordinary groups to 2×. Lower **Enemy population** to 1 in Game Tuning for a quieter review.

```sh
./build/deathward --short-dev --canyon-floor --seed 42 --overrides docs/reports/dust-devils/floor/fifteen.json --fps-cap 60
```

On this map the bridge is between **3** and **4**, above the road between **5** and **6**. For the other three lookouts, take **1 → 2**. The sandy path west from **2** leads to **10** (Smuggler’s Perch). Return to **2**, go north to **7** and climb to **9** (Signal Ridge). Return to **7**, head west to **8** and climb to **11** (Sun Temple). All three paths work in both directions. Open **M** and select **Dev Reveal Map** to see the entire route.

Changing the room count changes the layout. The bridge pair is always present. Floors with 13, 14 and 15 rooms include one, two and three dead-end lookouts respectively. With a fixed room count and seed, changing the room size preserves the selected connections. The [lookout report](reports/dust-devils/lookouts/README.md) includes the map, captures and automated checks.

The generated layout uses Dust Devils connection spacing. The legacy route length control is hidden here. A saved experiment carries the settings. The Ctrl+F5 checkpoint carries current play progress separately. The [floor report](reports/dust-devils/floor/README.md) lists the evidence and remaining work.

## Comparing the cliffs

The [interactive comparison](reports/dust-devils/cliffs/compare.html) shows the original Dust Devils and native Roughshod walls from the same camera. Switch between the passage and the west plateau. The [audit report](reports/dust-devils/cliffs/README.md) includes gameplay views with props, measurements at four room sizes and commands for recreating the comparison. The following two commands open the playable reviews in Roughshod.

## Elevated crossing

[Compare the actors](reports/dust-devils/actors/compare.html) at the same camera angle before and after the size and stair adjustments. The left and right arrow keys cycle through 12 matched crops. In the game, watch the near boot on the west steps and the pursuers at the rail. The [15-room review](#five-elevated-fights) adds all three lookout stairways.

```sh
./build/deathward --short-dev --canyon-crossing
```

This opens the main game on the seed 42 crossing. It starts in room **1**.
The two ground rooms are quiet. Each upper room has eight enemies at the
default settings. Use **F2** for invincibility if you want to inspect the route.

1. Follow the tracks under the bridge toward the upper right of the starting
   view. Walk back and check that the deck fades and both groups stay idle.
2. In **3**, turn left toward the wooden stairs. Climb into **20**, clear it,
   then cross the bridge into **21**. Its fight starts separately. When both
   fights are clear the bridge on the minimap turns teal.
3. Pick up the reward. **Ctrl+F5** writes a separate `crossing.save` beside
   the current short-development session file. **Ctrl+F6** reloads it during
   play. The slot requires the same build, session, layout and balance settings.
   Game Tuning exports remain separate. The campaign is untouched.
4. Follow the painted chevrons downhill to **1**. Open **M**, select **21**
   and press **Enter**. The return walk uses **3 → 20 → 21**. Manual movement,
   dodging or firing cancels it.

The [room controls](#resize-the-clearings) resize the two ground clearings.
Changing the seed regenerates the mesa rims and heights from the Dust Devils survey. Changing the room dimensions leaves those profiles intact.
There is no boss or exit in this four-room review. To run the desktop checks
and save screenshots, use
`./build/deathward_gds_tests --canyon-crossing build/crossing-captures`.
The crossing models come from the Frontier and Town packs. The Blender
exporter is [scripts/export_canyon_crossing.py](../scripts/export_canyon_crossing.py).

### Player and camera comparison

[Inspect eight paired views](reports/dust-devils/camera/compare.html) or open the [measurements](reports/dust-devils/camera/README.md). In the seed 42 crossing, keep the default 165% zoom and walk from the sunny approach to the road beneath the bridge. The deck should fade before it hides the cowboy. Walk back and re-enter from the opposite direction.

On the west stairs, watch the boots and the contrast against the railing. The path follows a continuous slope underneath the individual steps. Try rotating the camera with the middle mouse button, zooming and clicking on the road and deck at the same spot. Press **K** to switch on the sandstorm, then again to return to the quiet drifting dust.

## Two-room canyon review

The [Dust Devils transfer](dust_devils_transfer.md) review runs in the main game on the two-room canyon.

```sh
./build/deathward --short-dev --canyon-junction
```

You start at the edge of a quiet clearing. Follow the pass toward the lower right.
The second clearing seals for one ordinary fight. Clear it and walk back, then
return to check that the enemies stay gone. Use the mouse wheel to zoom and
drag with the middle button to inspect both cliff faces. F2 toggles invincibility.

The saved 165% zoom matches the reference orthographic framing. The camera
looks down at 43° from a 45° diagonal and leads the moving player slightly.
Game Tuning → View changes vegetation live. 250% gives one reference pass
with Synty plants. Lower settings thin the plants and higher settings add a
second population. Neither changes rock placement or the wagon tracks.

### Try the map

1. Click the floating minimap or press **M**. The map pauses the fight. The
   minimap shows the next trail, while the full map hides unvisited terrain.
2. **Dev Reveal Map** previews the terrain. Select the second room. Travel
   stays disabled until you have visited and cleared it. **Esc** or **M**
   returns to play and resets reveal. In this mode **Left Ctrl + M** is
   the developer rescue shortcut.
3. Walk into the second clearing, open the map during combat and check both
   markers. Clear it, select the first clearing and press **Enter** or click
   **Travel Here**. WASD, shooting and dodge cancel automatic walking.
4. **Save Map** exports numbered terrain. **Save Terrain** exports a clean
   image. Both include the whole two-room survey at 3172 × 1984 in the
   current short-development session's `maps/` directory. Repeated exports
   use new filenames.

### Resize the clearings

Use **Esc → Game Tuning → Rooms → Size and routes**. Try 110% to 111%, then
75% and 150%. Choose **Apply & rebuild floor** to regenerate in place. The
entrance uses the minimum span on both axes. The second room uses the
maximum width and minimum depth. Automatic uses the pacing range. The pass
keeps the bend and edge gap from Dust Devils seed 42, rooms 1 and 11. The
ordinary route length control has no effect in this review. A different
`--seed` varies cliff noise and gameplay while retaining this reference path.

Save settings in Game Tuning and reload with
`--short-dev --canyon-junction --overrides FILE`. The review has no campaign
resume, boss, upper rooms or floor exit. Omit `--canyon-junction` for the
regular short-development floor.

To repeat the automated walk and capture the native views, use
`./build/deathward_gds_tests --canyon-junction build/junction-captures`
on a desktop with a graphics display. The test driver uses invincibility
during combat. Interactive play starts with normal health and damage.

## Tools

During play:

| Key | Action |
| --- | --- |
| F1 | Enable/disable developer shortcuts; disabling also clears invincibility |
| Backtick (`) | Show/hide the existing cheat panel |
| F2 / Shift+F2 | Toggle invincibility / heal |
| F3 / Shift+F3 | Kill enemies / clear the current room |
| F4 / Shift+F4 | Spawn test enemies / selected enemy |
| F10 | Collision debug display |
| F12 / Shift+F12 | Next room / restart current room |
| Ctrl+Shift+F12 | Fresh visitor/title reset |
| Escape | Pause; choose **GAME TUNING** |

Normal GDS controls remain: WASD, right mouse shooting, Space dodge and Q
dynamite. Opening developer tools does not automatically draw visual helpers.

## Experiment with gameplay rules

Pause and choose **GAME TUNING**. This opens a separate desktop window
inside the same game application. It stays closed until requested. Move it to
another monitor if useful; closing it leaves the game open.

The first migrated rule is **Extra dynamite chance** (0–100%, including decimals).
Type a number, review the changed-values summary, and press **Apply changes**.
The extra roll happens after the first clear of each eligible ordinary first-floor
combat room. It produces an ordinary collectible dynamite pickup, using normal
appearance, collection and item effects. Normal clear rewards are unchanged;
a normal dynamite reward suppresses the extra one. At 0%, only normal drops remain.
Already cleared rooms are never rerolled. The same seed gives the same room-local
rolls, so probabilities can be compared through real play.

The window now has seven tabs and global search. Player & weapons exposes movement,
fire rate, bullet speed/range/damage, Luck and ordinary dynamite. Enemies has a
role/model list with independent health, movement and attack controls; search also
accepts original controller names. Rooms groups size/routes, layouts,
doors, special-room rules and boss selection. Loot groups clear rewards, extra dynamite, pickup
timing, chests and treasure pool. Items has a list of public item names with passive,
active, companion, trinket and medicine controls. Shops & services separates stock,
prices, batteries/bags, donations, traveler and blood-machine rules. All 141 saved
balance fields are covered. View groups default zoom, vegetation, ground detail,
bullet appearance size, helper guides, visual style, sandstorm and the FPS cap
(including Uncapped). Each field has persistent help with units, baseline/applied values,
limits, small steps and the exact application timing. Search results navigate to
the actual field; Changed from baseline only filters across tabs.

Under **Game Tuning → View**, choose one of the three combat effects groups.

| Group | Standard particles | Additional effect |
|---|---|---|
| Dodge effects | 2 sand flecks per 60 Hz pulse | A soft 480 ms puff every fourth pulse, standing or moving |
| Enemy hit effects | 6 sparks per damaging hit | A 180 ms gold flash at the point of impact |
| Enemy death effects | 16 extra fragments per kill | A 340 ms orange flash on top of the hit |

Use **Intensity** from 0 to 100% to fade a group or turn it off. A **particle count**
of zero keeps its dust or flash. Dodge allows up to 8 flecks per pulse and each
enemy group allows up to 48 per event. **Size** and **lifetime** each range from
25 to 200%. Apply changes live, then use **Save as** to export the experiment.
Load it with `--overrides FILE` on a fresh run. The effects follow simulation time
and freeze on pause. They add no recoil, damage or collision.

Dynamite help shows the resulting fuse, radius in floor tiles and self-damage in
hearts. Automatic injury follows blast damage; Override allows half-heart steps.
Already lit charges retain their fuse, radius, damage and shielding. Enemy health
edits preserve injury proportions; selected/queued attacks keep their old settings.
The accepted fixed boar boss now appears in the TEST-options indicator. Changing
boss selection requires the explicit floor rebuild; it does not spawn a live boss.

Item effects require ownership. Apply never grants an item, heals the player or
refills an active charge. Existing shots, protection timers, paid service cycles
and resolved rewards retain their selected values. Help shows current ownership,
active charge, the Lookout Lantern's applied chance, donation jam threshold and
actual current shop-slot prices where relevant. These are **applied** read-only
values; they do not preview a pending draft. Price changes affect unsold stock;
stock/pool/shop-level changes require an explicit floor rebuild. Forced outcomes
have TEST labels and appear in Review. Offering controls remain disabled.

All fields edit one draft. Switching tabs retains it. Enter validates; Escape in
a numeric field restores its value on focus entry. **Reset** restores the selected
profile's baseline (for the accepted GDS profile: Speed 1.10 and zoom 165%). It does
not change the game until **Apply**. Review lists pending differences. Invalid
fields, including hidden tabs, prevent Apply. Closing the window discards pending
changes on reopening. Pause/Resume is explicit: typing does not move or fire, but
an unpaused game continues. File dialogs suspend the game loop until closed.

**Apply** updates this run and settings for retries, without an additional Remember
step. Existing bullets keep their birth settings; the current cooldown finishes
normally. Live edits do not regenerate the map or reroll earlier rewards. Imported
presets and room edits that change generation show **Apply & rebuild floor** with
an impact warning: encounters and pickups reset, player/build are retained. With
a mixed draft, **Apply live changes only** leaves generation edits pending. Room
scale and connection length use 1% steps; nominal range uses two-tile steps and
an Automatic/Custom selector. Group Reset edits the draft only. Reward checkboxes
allow normal random categories; they do not guarantee drops. Offering rooms stay
disabled, and forced test choices carry a persistent warning. Short-dev now uses
**Pause → Game Tuning** only; its old Advanced Tuning entry is retired. Ordinary
(non-short-dev) legacy tuning remains available.

**Open** reads a version-3 or version-2 experiment, a legacy balance preset or a version-1 dynamite
file into a draft. It never applies while loading. Legacy balance presets receive
the existing short-dev adaptation (sacrifice stays disabled), explained in the
import notice. Version-1 files still require their matching current balance preset.
Imported originals are never overwritten automatically; Save asks for a destination.

**Save / Save as** writes the complete applied experiment; it is unavailable while
changes are pending. Version 2 embeds the selected baseline and sparse differences,
including all migrated balance controls. The baseline stays
fixed when values change, making Reset predictable. Saving does not alter shipped
defaults. Version-3 experiments also contain the selected View preferences and their
immutable reset baseline. View Apply changes rendering without regenerating the
floor or editing combat. Files without a View section preserve current View values.
Older View sections without `combat_effects` use the standard effects above. Audio,
fullscreen and river generation keep their existing controls. Explicit CLI
`--fps-cap`, `--style` and `--sandstorm` take precedence over a loaded file.

Named files default to `deathward/overrides` beside the normal campaign location,
outside disposable session folders. Load the new single file on a later launch:

```sh
./build/deathward --short-dev --overrides '/absolute/path/experiment.json'
```

```powershell
.\deathward.exe --short-dev --overrides 'C:\absolute\path\experiment.json'
```

No accompanying `--balance-preset` is needed for versions 2 or 3. CLI loading leaves the
editor closed. Unsupported fields, corrupt baseline identities and incompatible
mechanics are rejected. The editor is based in part on the work of the
[FLTK project](https://www.fltk.org); notices ship in `assets/licenses`.

See the [migration plan](override_editor_tuning_migration.md) and
[original dynamite implementation evidence](reports/short-development/overrides/README.md).

## Tune and reuse settings

1. Pause and open **ADVANCED TUNING / PRESET**. Existing stat edits apply live;
   map settings remain staged until **APPLY MAP CHANGES**.
2. Applying a map edit regenerates encounters and pickups. The development
   profile reapplies the GDS population increase and retains the safe entrance.
3. Use **EXPORT** to save the complete selected preset to the displayed path.
   **USE NEXT EXPEDITION** selects it for retries/New Visitor within this session.
4. On another launch, explicitly load the exported file:

```sh
./build/deathward --short-dev --balance-preset '/absolute/path/export.json'
```

```powershell
.\deathward.exe --short-dev --balance-preset 'C:\absolute\path\export.json'
```

New Visitor resets progress and cheats using the remembered preset. Exported
balance settings cover the existing tuning controls; developer toggles are not
balance settings. Escape from an edited path cancels that edit; a second Escape
closes tuning and returns to pause.

The booth command `--gds-demo` retains its restricted actions, hidden FPS and
60-second idle trailer. Its 60 FPS limit stays fixed and it rejects `--fps-cap`.
No distribution ZIP is rebuilt by this feature.
