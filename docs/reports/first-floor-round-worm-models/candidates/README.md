Historical candidate comparison. **B was selected and integrated**; see [the current delivery report](../README.md).

# Round Worm: owned-asset candidates

The user accepted the matching Western headless forms on2026-11-22 (“nice continue”) and selected the next proposed Round Worm asset candidates. The previous headless/Western work remains uncommitted. This checkpoint prepares the model choice; no Round Worm rendering or gameplay mapping has changed yet.

![Actual owned models in idle and attack poses](pack-candidates.png)

| Choice | Owned model | Existing clips | Fit and remaining adaptation |
| --- | --- | --- | --- |
| A — Desert snake | `assets/animals/snake_yellow.glb` | Attack, Death, Idle, Slither | Strong desert-threat identity, but the original body is long and low. Even its attack stays low; it needs a raised/coiled pose and footprint work. Red is also an existing texture variant. |
| **B — Meerkat (recommended)** | `assets/animals/meerkat.glb` | Attack, Death, IdleFloor, IdleStanding, IdleStandingIn, IdleStandingOut, Run, Walk | Best existing upright silhouette and standing transitions for a stationary burrower. Its attack crouches/lunges; synchronization with the shot needs review. Its friendlier appearance is an art tradeoff for the user to choose. |
| C — Rat | `assets/animals/rat.glb` | Attack, Death, Idle, Idle2, Run, Walk | Scrappy burrowing alternative, but the original shooting-height silhouette is low and the tail extends beyond the body. Needs a raised shooting pose or an explicit visual adaptation. |

None of these three assets has a dedicated digging clip. This is verified against the actual GLBs, not inferred from the catalog. The retained DigIn/DigOut visibility can drive emergence and burial; source animations should be reused before adding custom poses. The gallery presents existing clips only, without pretending that this synchronization is already implemented.

The circle in every panel is the existing0.39 physical radius. Preview sizes are provisional: snake1.55 longest horizontal span, meerkat1.12 standing height, rat1.30 longest horizontal span. The same per-model scale is used in idle and attack, with no pose-by-pose enlargement. The snake's source attack has vertical root movement; it is shown as authored. These choices do not change collision geometry or actual gameplay size.

## Verification and reproduction

- All three existing `deathward_animal_model_tests` runs pass:18 named clips total, sampled at start/middle/end, embedded textures, skinning, blending, repeatable independent clocks and rendering. Logs are in `candidates/`.
- The candidate renderer uses actual `SkinnedModel` and `MissionLighting`, the owned GLBs and the game's font. It also samples all18 clips through the enemy-model skinner. These are rendered3D asset previews, not generated concept art.
- `candidates/candidates.json` records each file hash and original GLB animation durations. Runtime sampling uses the existing raylib adapter; neither the source duration nor this preview proves native combat animation timing.
- Reproduce the sheet with `python3 docs/reports/first-floor-round-worm-models/candidates/run.py`. It compiles a standalone review entry point against the existing game objects and does not replace the main executable or alter a save.

## Next integration after the visual choice

Use the selected model in ordinary244.0.0 encounters and recorded source505 while retaining HP32, radius0.39, movement/relocation, projectile origin/velocity, universal dodge, eight-direction controls and all78 accepted settings/165% zoom. Drive presentation from existing `RoundWormRuntime`: emergence over12 source frames, shot event at38, DigIn after61, then17 frames to Hidden. Pause, Freeze, hidden omission, damage flashes, shadows, outlines and save/resume need checks in the actual main-game renderer. Source timing and attack admission must remain owned by Simulation.

Visual selection, model integration and a short main-game human check remain unfinished. Boss replacements, other temporary visuals, broader performance checks and the first-floor parity ledger follow separately.
