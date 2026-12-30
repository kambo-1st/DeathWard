# Rourke · W0 and W1 results

29 December 2026 · DeathWard working tree at `d8a4889` · Act I 1.1 · plan §4, W0/W1, V01/V02

## Executive summary

Blind Bend is playable in a separate native review executable. A grounded gun at the white stake can hit the approach. The pump step shelters the player, who can step sideways for a shot or walk around the shoulder. This is one flat, generated clearing with temporary markers. Human readability and fairness remain open.

**V01 is partial.** Two old, invisible colliders are now drawn and pickable on the flat witness. The promoted witness remains broken. Its ground rises above the entire pair. **V02 covers the local physical proof only.** No campaign outcome depends on this experiment.

## W0 verification and defects

I first linked a test entry point to the existing Linux game objects, before changing production source. I used the actual slot front end, Westbound cinematic advanced in time steps to Redstone, conductor, bed, conductor again, commander, Lost Survey (seed 715), case, letter, return, report, Rourke and his gate. Both testimony runs used Camp and the regular floor descent interaction. The initial comparison jumped between rooms and cleared fights. I repeated the route after the fix using the existing pathfinder and simulation steps to walk to each of those expedition objectives, with debug clears for unrelated fights. Probes then repositioned the player for repeatable measurements. This is assisted route coverage. It does not measure fight difficulty or uninterrupted campaign play.

Both sites had 11 rooms and two admitted halves. A separate seed search with explicit generated room counts found two entries on all 89 sampled floors. That search only selected leads. The following two are the hub witnesses. Floors are displayed numbers and rooms are array indices.

| Testimony seed | Floor / room | Floor visual seed | Objective XYZ | Cleft XZ |
|---|---|---|---|---|
| 1 | 3 / 7 | 13757245211066428519 | −44.792, 0.850, 28.405 | −39.897, 29.425 |
| 3 | 2 / 1 | 2092789425003139053 | −43.549, 5.408, −20.313 | −42.211, −15.495 |

### Flat site · reproduced and corrected

Before the fix the loaded Western scene had zero matching rock placements. Both centre picks missed. The separate evidence still drew. The player walked straight at each half and into the cleft from four units away. Each walk stopped after 2.288 units. A body could not fit the 0.6 gap. Thin sight and a normal round passed between the halves. The two centre lines stopped bullets despite the empty-looking ground.

After the fix the same scene has exactly two matching RockA placements. Shadow resources were active and the pair casts a visible shadow. These are measurements from the same three lanes before and after reload. Travel is the last observed forward displacement while the shot was alive, not an interpolated collision point.

| Lane X | Vertical scenery pick Y after fix | Sight | Walk | Shot travel |
|---|---|---|---|---|
| −41.047 | 2.700 | blocked | 2.288 | 2.660 |
| −38.747 | 2.295 | blocked | 2.288 | 2.660 |
| −39.897 | no rock | clear | 2.288 | 10.920 |

### Promoted site · reproduced, still fails

The objective centre is at Y 5.408. Terrain picks across the three lanes are at Y 4.552–4.561. Both boxes start at zero and end at or below 2.8. All three lines admit sight, 5.28 units of walking and roughly 10.99 units of shot travel. Reload reproduces this. A trial insertion before the plateau scenery pass lost the two exact matches. The final placement uses the physical bounds after decorative height processing. This leaves the underground pair underground. Moving just the art onto the plateau would depict cover that bullets ignore.

At both sites a projected left click from three units away opened the journal at distance 1.944. At the objective the prompt was `EXAMINE SITE` and interact opened the journal. Known-coordinate clicks can succeed even where the elevated evidence cannot be identified visually. I checked 165% zoom with helpers off and the 160% reference with helpers on at the site. The initial synthetic click was swallowed by the launch guard. A neutral update before the fresh press resolved that test issue. I used the local interaction prompt for the result, since the tutorial hint can still describe the earlier survey.

**Decision needed before any raised-site repair.** Matching physical bounds and evidence to the final promoted surface needs separate placement and reload validation. No such change was made. This site is unsuitable for the proof.

### Audit disposition

| Finding | Observation |
|---|---|
| B00 | Solid story geometry is reusable. The cleft demonstrably admits shots. Two sampled pairs provide no general fit guarantee. |
| B01 | The old variable site lacks both marks. The review adds the local pair only. Drain, reverse journey and mandatory traversal are deferred. |
| B02 | Grounded centres and controller acquisition were checked independently of projectile impacts. |
| B03 | Mouse selection can see a target behind stone. A review-only warning uses the body line. |
| B04 | Structural cover stops ordinary rounds and blast lines. Special flight and reflection have distinct rules. |
| B05 | The local contradiction is testable. Human timing and clarity remain open. |
| B06 | A windup can precede a blocked shot. No testimony, kill tracking, fired flag persistence or new text was added. |
| B07 | Confirmed missing loaded junction meshes. Corrected in the Western placement list. |
| B08 / Q03a | Flat collision and picking now agree at both centres. The raised surface mismatch remains. |
| X12 | Direct arena tests miss this branch. The new executable exercises the gate, generated room count, renderer and reload together. |

## W1 implementation and reuse

The opt-in executable prepares a disposable Redstone account, skips the introduction for quick play and uses the existing gate and seed 1. It selects the generated flat room after generation, clears it, suppresses the old evidence interaction and substitutes a single structural story box in memory. It rebuilds the normal walls and flight cover, seals the room and uses the existing debug scenario mode to keep it available after a kill. The review uses one ordinary grounded type 12 shooter (Horf controller, gun model), normal player controls, weapons, movement, occlusion, shadows and Western assets. No changes were made to spawn budgets or the procedural planner.

Relative to the clearing centre, the stake is at X 0, Z −4 and the step at X 0, Z +4. The shoulder spans X −2.3 to +0.6 and Z −1.1 to +1.1 from ground to height 2.95. The open firing point and exposed approach are at X +2.6 and +5 along the step line. The post and pump are offset, nonblocking primitives. The painted 1.6 × 1.44 pad uses normal floor movement. The check uses grounded centres at Y 0.85. Only this fixture checks the placement. Its rejection stops the review, and there is no evidence award in either case.

The existing game gets only the small Split Rock drawing correction. The temporary marker hook compiles exclusively for the review. The experiment makes no changes to generator topology, layout acceptance, difficulty, loot, encounter scheduling, saves or campaign rules. Interactive sessions use a fresh temporary directory removed on normal exit. Verification directories are retained. The review has no audio playback or final art.

## Files changed

| Path | Scope |
|---|---|
| `src/render/WesternScene.cpp` | Append only loaded junction Split Rock bounds after decorative processing, before drawing and picking. Leave the existing non-junction and unloaded branches alone. |
| `src/render/Renderer.cpp` | Review-only call in the world solids pass for depth-tested marks. |
| `CMakeLists.txt` | Native `deathward_rourke_review` target excluded from the default build. |
| `tests/rourke_review.cpp` | Slot and renderer verification, disposable encounter, input loop, physical checks and captures. |
| `docs/reports/rourke-w0-w1/` | PNG evidence linked below. |
| `Roughshod-Rourke-W0-W1-Results.md` | This report. |

The dedicated target keeps the proof out of normal startup and avoids editing Dungeon, existing broad suites or the campaign. The Windows launcher, packaged executables, comparison logs and temporary slot data live outside the repository. No existing planning or audit files were edited.

## Tests and observed results

| Check | Result |
|---|---|
| Linux and Windows Release builds | Normal game and opt-in target compiled. Linux used the existing CMake build. Windows used VS 2022 and packaged assets in the separate review workspace. |
| V01 generated slot, flat | Two centres, gap, projected click, interaction, save and reload passed. The foreground half entered the camera fade list before and after reload. |
| V01 generated slot, promoted | Diagnostic completed with buried cover and missing ground cue. Failed physical alignment. The diagnostic exit code alone is not an acceptance result. |
| V02 surface and visibility | Both centres stand clear. Body rays between marks are blocked both ways. Approach and lateral rays are open both ways. One loaded shoulder. Horizontal mesh hits at 3.388 and 3.375 units from the two marks. The collision box starts at 2.9 units, so the irregular placeholder has about half a unit of inset on these lines. |
| Player rounds | Directional shots in both directions, mouse-selected target and free aim from step all stopped with zero damage. The nearest sampled projectile centre was 0.240 from a box face. An aimed shot from the lateral point and a directional shot from the approach each did 11.2 damage. The test target was held still for these measurements. |
| Incoming rounds | No blind windup in 70 ticks. For each blocked direction, acquire in the open, move the target behind stone during windup and let the controller fire. Both hostile rounds reached within 0.450 of the face and did zero damage. Lateral and exposed targets each lost one half-heart. |
| Walk and flank | Direct walking stopped. Normal movement from step via the exposed side reached the stake within 0.2 units. |
| Blast and special attacks | Two real successive dynamite explosions survived with the same sight and route checks. God mode protected the test player for that test only. Ordinary rock blast clearance failed across the shoulder and passed on the open line. A piercing sixth round with reflection and split upgrades bounced without damaging the protected target. A synthetic wall-exempt hostile projectile crossed as expected. |
| Invalid geometry | Removing the shoulder and rebuilding walls failed the local validity check. No story claim exists to award. |
| Reset | Initial empty-room capture crashed with a stale selection. Reset now clears it and drawing guards the lookup. The regression selects the gun, resets empty, renders from the stake and restores a one-gun duel. |

The mouse test confirms that a selected gun can be physically unreachable. The warning reads **Target behind stone** when hovering that gun with blocked centre sight. The overhead camera may still show the gun. This warning is local to the review and does not predict every curved, special or edge shot. The input check separately presses an arrow to verify the real binding. The bidirectional projectile tests supply the exact horizontal bearings so camera yaw cannot turn a centre shot into a miss.

## Launch and first human playtest

Double-click **`F:\Roughshod\rourke-w0-w1\Play Blind Bend.cmd`**. Wait for the labelled room. If the game asks for focus, click inside it once. Play resumes automatically when the window regains focus. P toggles a separate manual pause. The executable is `F:\Roughshod\rourke-w0-w1\Windows\deathward_rourke_review.exe`. No campaign selection or save is required.

1. Stay on the marked step. Hover the gun at the stake, then hold the right mouse button over it. Watch where the rounds stop and whether the gun can return fire.
2. Walk toward the open side with WASD. In the starting view this is screen-right and slightly down, roughly along D then S. Keep aiming at the gun. Find where the line opens. To experience incoming fire, stop shooting and wait in the open.
3. Press F8 for a fresh duel. Let the gun start an attack in the open, then retreat onto the pad. Compare that with standing exposed. Walk close around the right edge to flank the gun.
4. Press F9 for the empty room. Stand on the white circle and aim back at the pad. Try walking straight through the stone. Place dynamite beside it with Q, move away, repeat, then inspect the shoulder. F8 restores the duel and inventory.
5. H hides or restores labels. R rotates the camera. Arrow keys fire relative to the camera. Space dodges, P pauses or resumes and Escape closes the review. F8 also recovers after death. Killing the gun leaves the review open.

For the first review, assess whether the step looks sheltered, whether the point where fire becomes possible feels fair and whether the flank is easy to find with labels hidden.

From the Linux repository root with a desktop display and the configured build, use the following commands.

```sh
cmake --build build --target deathward_rourke_review -j4
./build/deathward_rourke_review
```

To repeat only the instrumented checks, use new output directories. These modes need a graphics context even with the window hidden.

```sh
D=/mnt/f/Roughshod/rourke-w0-w1
./build/deathward_rourke_review --split "$D/repeat-flat"
./build/deathward_rourke_review --raised "$D/repeat-raised"
./build/deathward_rourke_review --verify "$D/repeat-bend"
```

## Captures and evidence

The flat comparison uses Linux frames. The review images use the Windows build. The helpers-on capture shows the flat ring at the player's feet. The equivalent raised view lacks that ring.

| Original invisible obstruction | Same generated site after correction | Promoted failure |
|---|---|---|
| ![No visible pair](docs/reports/rourke-w0-w1/original.png) | ![Two stones and their shadow](docs/reports/rourke-w0-w1/split.png) | ![Raised ground without visible stone](docs/reports/rourke-w0-w1/raised.png) |

| Protected step | Exposed approach | Empty reverse view |
|---|---|---|
| ![Duel from the step](docs/reports/rourke-w0-w1/step.png) | ![Exposed firing line](docs/reports/rourke-w0-w1/open.png) | ![Standing at the stake](docs/reports/rourke-w0-w1/stake.png) |

Full-size comparison paths include the following.

- Original flat view at `F:\Roughshod\rourke-w0-w1\w0-1\before.png`
- Corrected flat view at `F:\Roughshod\rourke-w0-w1\linux3-split\before.png`
- Camera fade at `F:\Roughshod\rourke-w0-w1\win4-split\before-fade.png`
- Raised evidence at `F:\Roughshod\rourke-w0-w1\win3-raised\reload-marker.png`
- Playable proof at `F:\Roughshod\rourke-w0-w1\win5-verify\step.png`, `F:\Roughshod\rourke-w0-w1\win5-verify\open.png` and `F:\Roughshod\rourke-w0-w1\win5-verify\stake.png`

Under `F:\Roughshod\rourke-w0-w1`, see `w01.log`, `w0.log` and `ready1.log` / `ready3.log` for pre-edit checks. Use `linux3-split.log` and `win4-split.log` for flat results, `linux3-raised.log` and `win3-raised.log` for promoted diagnostics and `linux5-verify.log` and `win5-verify.log` for the physical proof. Earlier attempts remain in scratch storage.

## Acceptance and remaining uncertainties

- **W0 investigation completed. V01 partially passes.** Both witnesses reproduce with Western assets and shadows loaded. The flat defect is corrected. The raised case remains a recorded failure. The old unloaded cube fallback and unrelated legacy scenes were checked in source only. No cross-version save compatibility claim is made.
- **W1 implemented. Local V02 passes.** Mouse pick, free aim, directional fire, direct damage, hostile windup, exposed approach, flank, blasts, special control and invalid candidate checks passed. An early test incorrectly expected B. The hub enters canyon mode with exhibition controls. Q reduced charges from three to two and started a 0.433-second remaining cooldown after two ticks. The Windows launcher opened a native window and accepted targeted F9, F8, H, P, P and Escape messages with clean exit. This is a startup and stability check. It cannot assess how the encounter feels.
- **Human review pending.** Visual clarity, warning usefulness, edge grazing, attack timing, the feel of switching sides and the difference between the rough mesh and box need playtesting. The fixed centre lines are verified. No claim covers every position on the pad, all player builds, arbitrary terrain, oil ignition or every attack.
- **Deferred.** No production reservation, new generator constraints, mandatory crossing, fired-event record, campaign dialogue, save migration, drain, return route, reward adjustment, finish art or later integration tests. No W2–W9 work, commit or push.

## W1 follow-up · unresponsive controls

A visible-window check reproduced a persistent pause. Losing focus during startup set the same flag as a deliberate P press. Returning focus did not clear it. The original smoke test had confirmed process exit without checking that the player moved. The review now suspends while unfocused, shows a prominent click prompt, resumes on return without consuming the click as a movement command, and preserves a deliberate P pause. The launcher and loading messages were updated. The change is confined to the review.

Windows verification used the actual launcher and captured the game window during a minimize and restore cycle. The player moved, Q changed inventory from three to two and placed a visible bundle, and F9 removed the gun and restored the starting inventory. Later focus loss displayed the click prompt. The Windows instrumented run separately passed arrow firing, mouse and projectile tests. Compare the earlier persistent pause at `F:\Roughshod\rourke-w0-w1\input-68.png` with active play at `F:\Roughshod\rourke-w0-w1\focus-120.png` and the new focus message at `F:\Roughshod\rourke-w0-w1\focus-119.png`. Window captures cannot establish what caused the original user's loss of control.
