# Canyon combat on stairs

[Play the nine-room route](../../../short_development_mode.md#shooting-on-the-stairs) or [open the 15-room layout](../../../short_development_mode.md#five-elevated-fights). Human review is open.

![Arrival at Outlaw Heights](arrival.png)

## What changes during a fight

A two-way stair belongs to the upper fight after the player crosses the lip. The seal closes at its foot. Enemies can pursue the player down the stairs and either side can fire back. The road underneath, the next mesa across the bridge and the one-way chute keep their own boundaries. Entering a new encounter swaps the active residents and clears old projectiles. Only the active group can be targeted.

The mouse now permits a lower aim point. Arrow keys keep their exact horizontal direction and account for height only when an active target lies on that bearing. The stationary shooter's existing 30 Hz damped arc keeps its horizontal speed, gravity and launch timing. The extra vertical speed equals the height difference divided by the displacement from one unit of initial vertical velocity over the flight time. This uses the same recurrence as the live shot. The terrain trace includes both sides of the raised surfaces.

| Observation | Evidence |
| --- | --- |
| The player walked from room 1 through the occupied underpass and finished the ground fight at six half-hearts. | [Encounter log](checks.txt) |
| The player entered room 3, retreated to the seal and dodged. The pursuer followed onto the stairs. Room 4 remained untouched. | [Retreat](retreat.png) |
| The player saved and reloaded on the stairs during combat. Player health, projectile count and enemy positions agreed over 20 further ticks. | [Encounter log](checks.txt) |
| Both directions worked with arrow-key pairs and right mouse. A single shot dealt 11.2 damage and return fire cost one half-heart. Launch speed was 8.4 and configured reach was 11. | [Uphill](uphill.png) · [Downhill](downhill.png) |
| The lip blocked sight and both sides took zero damage through it. | [Occluded shot](lip.png) |

The exchange check places the existing stationary actor on the upper or lower step to isolate both directions. It uses the real controller, input, scenery picker, projectile flight and damage code. In regular play that actor starts on a plateau. The arrival and pursuit checks use normal placement, no invulnerability and no room jumps. The longer floor regression uses test invulnerability and jumps to each lookout's parent before climbing. It tests completion and revisits, leaving normal difficulty for playtesting.

## Placement

The melee and ranged pair retains Roughshod's original two-body group size. The roster choice of one pursuer and one stationary shooter gives each upper encounter both kinds of pressure. The existing population control supports one to four copies. The first bodies take the available positions in source order. The ordinary safe placement sampler handles excess bodies or an unsafe position. Native models, health, cooldowns and damage come from Roughshod. No random draws from the donor affect loot.

[The reference runner](../../../../scripts/canyon-encounter-reference.mjs) executes Dust Devils `main.js` at `ffc1a9f`, including `populate()` and the lookout cover sites, with the original `trail.js` terrain and constraint functions. The test substitutes empty scene objects for graphics and compares positions relative to each room centre. Seeds 0–255 and three high unsigned values give 4,403 positions across 1,295 upper rooms. The maximum coordinate error was below 0.000008 world units. This comparison checks the placement function independently of native safety checks.

On the generated 15-room seed 42 floor with four copies, all 17 available slots were occupied at their authored positions and 23 additional bodies used native placement. All 24 lookout bodies had click routes from their landings. The eight cover sites are solid Synty rocks and barrels. Their native collision boxes differ from the donor's radial constraints.

![Signal Ridge with native cover and two pairs](ridge.png)

The initial regression stalled on Signal Ridge because the test player kept firing into cover. A subsequent run exposed that firing cancelled its click order. The upper navigation graph now includes corners around solid props and points inside the rim bends. The automated player moves into sight before firing. [The floor replay](floor.txt) records the successful clears, with internal room indices starting at zero.

## Reproduce

```sh
cmake --build build --parallel 10 --target deathward deathward_gds_tests
./build/deathward_gds_tests --canyon-encounter build/encounter-review
node scripts/canyon-encounter-reference.mjs build/deathward_gds_tests ../test-isaac
./build/deathward_gds_tests --canyon-floor build/encounter-floor
ctest --test-dir build -R '^canyon_(crossing|encounter|floor|floor_sweep)$' --output-on-failure
```

[Linux regression results](suite.txt) · [18 cliff comparisons](cliff-check.md) · [Transfer decisions](../../../dust_devils_transfer.md)
