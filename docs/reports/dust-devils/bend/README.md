# Roughshod rivers and fire contact

**15 December 2026 · Main game review**

Open `E:\Roughshod\canyon-transfer\bend` on Windows. The game is in `cmake\Release\deathward.exe`. The launchers open private copies of saved games. Press **Esc** to resume. These inspection saves skip earlier encounters, and the river views clear the approach fight. A fresh campaign starts normally with **Play Canyon.cmd**.

| Windows launcher | Linux command | Scene |
| --- | --- | --- |
| Play Boundary.cmd | `python3 scripts/canyon-review.py --site inlet` | Seed 14, nine rooms. Walk back along the timber span and look across at the waterfall. |
| Play River.cmd | `python3 scripts/canyon-review.py --site ford` | Seed 42, fourteen rooms. The bridge crosses a bend near the entrance. |
| Play Falls.cmd | `python3 scripts/canyon-review.py --site falls` | Follow the interior river to its plunge pool. |
| Play Camp.cmd | `python3 scripts/canyon-review.py --site camp` | Seed 42, nine rooms. Touch the flame next to the wagon. |
| Play Fireplaces.cmd | `python3 scripts/canyon-review.py --site fires` | Seed 5, room five. Extinguish a fireplace and step into its ring. |

### Rebuild the Windows review

The [E: rebuild and launcher checks](windows-rebuild.txt) cover Boundary, River, Camp and Fireplaces. The launchers share a single native executable. Saves carry a build fingerprint. After a rebuild use the matching Release test executable to make fresh checkpoints. From the repository root in PowerShell, with a configured Windows build that has `BUILD_TESTING=ON` and `DEATHWARD_PACKAGED_ASSETS=ON`, run the following. Choose a new output directory to keep any existing play sessions.

```powershell
$cache = 'E:\Roughshod\canyon-transfer\work\cmake'
cmake --build $cache --config Release --target deathward deathward_gds_tests
if ($LASTEXITCODE) { throw 'Review build failed' }
.\scripts\stage-canyon-review.ps1 -ReleaseDirectory "$cache\Release" -OutputDirectory 'E:\Roughshod\canyon-transfer\bend-new'
```

The [new review](../river-paths/README.md) uses a separate output directory to keep the older stair save playable. For that cache, pass `-ReleaseDirectory 'E:\Roughshod\canyon-transfer\work\creek-build\Release'`. The staging script runs the river, site and stair checks, copies the runtime assets, supplies the scene launchers and eight editable layout presets, and publishes the folder only after all three checks pass. The entire folder can move together.

## Water and terrain

The previous trial shifted a southern room and cut a straight channel on selected links. That changed the river system. The generated canyon now calls Roughshod's [river planner](../../../../src/world/CanyonRiver.cpp) and shares its [bank and depth functions](../../../../src/world/CanyonTerrain.cpp) with the regular canyon. The river can follow the perimeter or bend through three basins. The entrance links use the throat between the gates because the transferred trail samples continue all the way to each room centre. Upper rooms, boss rooms and private sites are excluded from interior link selection.

The bridge is fitted across a local cross-section. The boundary span ends on a sandbar. The interior span runs between existing banks. The falls have their own placement against the canyon or a rock outcrop. The channel follows the actual terrain triangles. Two levels of subdivision where a triangle crosses the waterline soften angular cuts. The base water level is −0.045 and the wading allowance is 0.075. The darker channel blocks ground movement. The deck, stairs and shallow crossings preserve access.

| Dust Devils landmark | Roughshod boundary river |
| --- | --- |
| [![Source](../ford/deck-source.webp)](../ford/deck-source.webp) | [![Boundary](windows-shore-deck.webp)](windows-shore-deck.webp) |

| Interior bend | Interior waterfall |
| --- | --- |
| [![Bend](windows-ford.webp)](windows-ford.webp) | [![Falls](windows-ford-falls.webp)](windows-ford-falls.webp) |

The [source comparison](source.txt) replays the original landmark function at `ffc1a9f`. It checks 605 local component records, including colours and transforms, **before** fitting. The source rectangle is discarded. The [art adapter](../../../../src/render/CanyonFordMesh.hpp) aligns the boards and hardware to the span and places streaks and stones along the native curve. Water uses the source deep turquoise and a lighter wading colour. The final images intentionally differ in course, bank spacing, bridge length, angle and placement. These captures are for visual review. They do not establish pixel equality to Dust Devils.

## Fire contact

| Entrance campfire | Combat fireplaces |
| --- | --- |
| [![Wagon camp](windows-camp.webp)](windows-camp.webp) | [![Combat fires](windows-fires.webp)](windows-fires.webp) |

The wagon camp used to render flames independently of combat. An earlier test even required the player to stay unharmed while standing in them. The updated test failed against the earlier logic. The camp now uses the [same contact function](../../../../src/combat/EnvironmentActors.cpp) as breakable fireplaces and the same footprint as its visible ring. It remains lit during normal play. Flooded entrances suppress the flame and contact. It does not add another enemy, drop or room-clear requirement.

Normal contact costs one half-heart by default. A susceptible spider loses 10 HP. Player dodge, invulnerability after a hit, monster cooldowns, elevation, line of sight and fire reactions still apply. Extinguished fireplaces do no damage. **Game Tuning → Rooms → Doors and breakables → Fire contact damage** controls player damage. Zero disables it for the player. **Rooms → Size and routes → Canyon river** changes on floor rebuild. Both choices can be saved and loaded.

## Verification

| Check | Result | Evidence |
| --- | --- | --- |
| River planning and movement | 16 boundary and 20 interior layouts at 75%, 110%, 111% and 150%. The room centres match dry generation. The course matches the native planner on each platform. Tests exercised 5,482 deep and 1,622 shallow samples. | [Linux](linux-bridge.txt) · [Windows](windows-bridge.txt) |
| Save, walk and map | Both courses reopened from disk. The player crossed in both directions. The tests checked the bridge and water through discovery and restore, Apply, export, fresh launch and CLI priority. | [Linux](linux-sites.txt) · [Windows](windows-sites.txt) |
| Fire contact | The seed 42 entrance and seven seed 5 fireplaces took the player from 6 to 5 half-hearts and a spider from 20.8 to 10.8 HP. Spent fireplaces caused zero loss. Separate walking checks covered 14 lit and 14 spent approaches on seeds 5 and 81, plus immunity and dodge. | [Linux contacts](linux-scenes.txt) · [Windows contacts](windows-scenes.txt) · [Linux walks](linux-fires.txt) · [Windows walks](windows-fires.txt) |
| Camp and settings | 4,096 animation samples, pause, map, cooldown, disk restore, live and exported 0/1/3 half-hearts, resize at 75%, 150% and 110%. | [Linux](linux-camp.txt) · [Windows](windows-camp.txt) |
| Routes | 16 Linux runs through 98 floors, 1,191 public room visits and 2,212 crossings including 220 locks. This isolates navigation with combat skipped and damage disabled. | [Walks](walk.txt) |
| Normal damage | The seed 42 recording and replay cleared all seven floors, 49 fights and 84 room visits on each desktop. Both finished with one half-heart. The effect chain hit its generation limit six times during the run. The replay matched. | [Linux](linux-replay.txt) · [Windows](windows-replay.txt) |
| Dry terrain and trails | The Dust Devils movement comparison covered 839 moves across 15 paths, with maximum displacement error 0.000035. The road check matched 1,024 growth proposals and 16,060 survey samples over 264 roads. Maximum travel length drift across sizes was 0.171 on 528 directed walks. | [Movement](controls.txt) · [Roads](roads.txt) |
| Regression and launch | All 13 selected Linux suites passed after correcting the lamp test. The Windows camera rerun passed. Five Windows launchers opened private saves and left the original checksums intact. The Linux game opened in the boundary, camp and dry scenes. The snapshot schema check retained 236 records and 2,457 fields. | [Tests and reruns](regressions.txt) · [Launches](launches.txt) |

The [platform comparison](comparison.txt) covers 7,280 centreline samples. Maximum position difference was below 0.000008 on either axis. In ten matched 1280 × 800 Linux and Windows captures, the largest mean absolute colour difference was 0.386 on a 0–255 scale. At most 0.136% of pixels differed by more than 20 in any channel. Measurements use the original frames before WebP compression. This comparison checks the two Roughshod builds. The [Dust Devils source test](source.txt) checks the unfitted landmark separately. Human review of the fitted banks, falls and bridge is still open.

## What changed during testing

The initial boundary landing looked like a cut plateau and the cliff hid the cascade. The landing now tapers into the sand and the falls face the open bank. The first mesh refinement exhausted the stack, so subdivision is bounded to two levels. Walking tests exposed flooded stair approaches. Dry landings and shallow spillways now protect those routes. The seed 42 combat run initially died on floor seven. It subsequently cleared on both platforms.

Two random draws in one expression previously ran in different orders under GCC and MSVC. Explicit ordering preserves the Linux sequence. Older Windows builds can therefore produce a different interior bend for the same seed. The test for repeated resizes now starts each contact with a fresh player state to avoid carrying hit immunity into the next sample. The Windows test object needed rebuilding after the header changed. The camera test originally expected only the 14 lookout and trestle lamps. It now also checks the position and height of each of the four river lamps.

## Reproduce from the repository root

Use a graphical session for the game tests and the adjacent Dust Devils checkout for the source checks. The review commands write into a separate directory.

```sh
cmake --build build --target deathward deathward_canyon_travel_tests deathward_gds_tests
mkdir -p build/review/sites build/review/camp
./build/deathward_canyon_travel_tests --ford build/review/course.txt
./build/deathward_canyon_travel_tests --fires
./build/deathward_canyon_travel_tests
./build/deathward_gds_tests --canyon-ford build/review/sites
./build/deathward_gds_tests --canyon-sites build/review/sites
./build/deathward_gds_tests --canyon-camp build/review/camp
./build/deathward_gds_tests --canyon-camera
./build/deathward_gds_tests --canyon-completion 42
node scripts/canyon-ford-reference.mjs build/review/sites ../test-isaac
node scripts/canyon-motion-reference.mjs build/deathward_canyon_travel_tests ../test-isaac
node scripts/canyon-road-reference.mjs build/deathward_canyon_travel_tests ../test-isaac
```
