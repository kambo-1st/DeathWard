# Walking around cover and through two floors

[Transfer decisions 7 and 8](../../../dust_devils_transfer.md#7-movement-shooting-and-combat) · [Player firing cue](../sound/README.md) · [Terrain comparison](../cliffs/compare.html)

## Try the movement

For a short check run `./build/deathward --short-dev --canyon-crossing --seed 42 --fps-cap 60`. Approach the west stair at an angle and hold toward one edge while climbing. Walk diagonally against the deck railing. Take the eastern chute down and try to reverse uphill. Move under the occupied deck and listen to a shot while strafing.

For the generated floor try `./build/deathward --short-dev --canyon-floor --seed 42 --overrides docs/reports/dust-devils/floor/fifteen.json`. This experiment includes all three lookouts and uses two copies of each ordinary group. Try walking beside a barrel or rock and clicking a point close to its edge. Change room size in **Game Tuning → Rooms**, apply the rebuild and try the same approach again. Use the same options with the Windows executable from the [desktop review](../desktop/README.md) and an absolute Windows path to the experiment.

For normal combat and floor transitions run `./build/deathward --canyon-expedition --seed 42 --save build/motion-review/campaign.save`. The same path resumes that run. Use a fresh path for a different run. The movement change leaves the normal controls, walking speed, damage, difficulty settings and experiment format intact.

## Matched movement

The [runner](../../../../scripts/canyon-motion-reference.mjs) reads `main.js` and `trail.js` from Dust Devils commit `ffc1a9f`. It executes the original `moveGround`, `constrain`, `stepFloor`, `bridgeY` and `elevation` functions. Seed 42 supplies the donor rims and heights. The selected 15-room floor supplies the ground ellipses and lookout origins, so both games operate on the same survey. The reference regenerates its eight cover positions from the donor's own layout. The [native check](../../../../tests/canyon_motion_checks.hpp) passes the same input displacements to the game's `Arena::move`. The two sides advance independently from each starting point.

| Test | Result |
| --- | --- |
| 839 inputs on 15 paths | Largest 3D separation 0.00003432 world units, below the 0.0002 test limit |
| Underpass and attempted reverse climb | Identical coordinates on every sample |
| Stair, stair edge, deck, railing and chute | Maximum separation below 0.00000036 |
| Lower cliff boundary | Maximum separation 0.00000136 |
| Three lookout approaches and slides against cover | The largest difference was at Smuggler’s Perch |

The source divides a displacement into steps up to 0.15 units, tries the diagonal first and slides on the free axis if blocked. It checks a 0.32 maximum height change and 0.4 terrain padding. The player follows the original circular projection at 1.45 units from lookout cover and the nearest survey ellipse outside a clearing. A click against that cover is constrained before pathfinding. Native room gates, pedestals, shops, pits, interactive props and collision radii still apply. The model's rock displacement affects appearance and shot traces. The player follows the survey edge used for steering. The sampled paths do not establish equality for every possible input, native object or terrain seed.

## What failed and what changed

- After the second treasure on floor two, a legal diagonal beside the pedestal stalled for 3,500 ticks. Taking X before Z had pushed the player into the pedestal. The test now independently walks that same diagonal, then walks the real return route with the collected item.
- The old square test around a lookout barrel caught the edge of the source's circular slide. An enclosing sphere now rules out impossible corner hits while retaining the complete swept body. The slide test caught this before the floor checks.
- A pursuer stopped at the top step because its body radius exceeded the reach of the stair lip. The actor now uses the same terrain padding as the player, as in the two calls to `moveGround`. The [encounter test](../encounters/README.md) still checks lockdown and downhill pursuit.
- The Sun Temple test player clicked a target beside a barrel. The target stood inside the circle reserved for walking. The first runs stalled and were stopped. Projecting the destination onto the circle restored the route. The [replay](fights.txt) cleared the room in 24 shots, returned down the stairs and revisited the cleared room.

## What the two runs establish

The [seed 42 opening](expedition.txt) starts an ordinary non-development expedition. It uses six half-hearts, one copy of each encounter, the saved default preset, real pickups, key payments and rewards. The test controller reads enemy positions and shots, selects eight-direction movements and supplies manual aim. No debug invulnerability, grants, forced room clears, warps or reloads are used. It clears 12 fights including two bosses, visits all 19 rooms and collects four items. It enters floor two with eight half-hearts and floor three with four. An exploratory continuation died in the first fight on floor three. This is evidence of two complete floors with normal damage. It does not establish a full unassisted win or human difficulty.

The separate [progression and route checks](../expedition/README.md) deliberately isolate travel and economy from combat. They include all seven floors for seed 42, normal campaign banking and 90 generated floors across five seeds and three sizes. The three older expedition test failures in the [baseline](../expedition/baseline.txt) are separate from the focused test selection here.

The [additional attempts](attempts.txt) with the same movement heuristic reached floor three on seeds 42, 13 and 2. On seeds 3 and 879 the nearest-target strategy timed out with enemies still spawning. In a separate diagnostic run the controller prioritized the spawner and had a longer time limit. It cleared both previously stalled fights, died in the next room on seed 3 and reached floor three on 879. The game rules and saved tuning were unchanged throughout. This suite retains the original two-floor seed 42 route. A separate [record and replay test](../completion/README.md) now checks an entire expedition with a different controller.

## Desktop evidence

- The [Linux results](linux.txt) and [Windows results](windows.txt) agree on the maximum deviation of all 15 paths. The [Linux selection](linux-tests.txt) passed 23 tests. All 12 Windows canyon tests passed. The [other Linux tests](linux-other.txt) include the unchanged GDS visitor flow, helper defaults, visibility, actor rendering and editor checks.
- [Linux](linux.txt) and [Windows](windows-main.txt) each opened a fresh game with the seed 13 experiment, closed it and reopened it in a new process using a conflicting seed. Both returned to the saved seed and settings. The saved bytes matched before and after within each platform.
- The [source checks](sources.txt) reverified the 4,403 spawn positions, 236 snapshot records and 2,457 fields. Both [Linux at 44.1 kHz](linux-sound.txt) and [Windows at 48 kHz](windows-main.txt) reproduced the reference firing cue with zero maximum mixer error at full and 35% effect volume. The 18 sampled control cues were unchanged.
- The [cliff measurements](../expedition/cliff-comparison.md) repeated after the movement change. All table rows matched the previous run across 18 image pairs, 11 surveys and both sets of decoration anchors. Minimum silhouette overlap was 99.990568%. The SHA-256 of the measurement rows, including their line endings, was `3d44174c33ca668c37e0e97e8e0b89ec934bfe245fef31f2fc46863655a999c8`.

The [initial failures](initial.txt) include two Windows build problems. An incremental MSBuild run reused objects containing the old terrain layout. The direct movement comparison passed but the game rejected encounters. Recompiling the immediate consumers restored the game tests. A separate close of the actual application then failed with exit code -1073741819. Rebuilding the indirect consumers, including the entry point that allocates the renderer, restored both clean exits. Use a fresh Windows build directory when changing shared layout headers. A test executable alone cannot verify the storage used in the main program.

## Repeat

```sh
cmake --build build --parallel 8 --target deathward deathward_canyon_travel_tests deathward_gds_tests
node scripts/canyon-motion-reference.mjs build/deathward_canyon_travel_tests ../test-isaac
build/deathward_gds_tests --canyon-expedition
build/deathward_gds_tests --canyon-floor build/movement-frames
ctest --test-dir build -R '^(canyon_travel|canyon_encounter|canyon_floor_sweep|canyon_crossing)$' --output-on-failure
```
