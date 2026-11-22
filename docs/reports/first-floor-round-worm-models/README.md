# Round Worm: selected meerkat model

Checkpoint update, 2026-11-22: this delivery is included in the user-requested accepted model-replacement commit. Earlier next-step notes below describe the sequence at the time; the [current coverage and three-item queue](../first-floor-secondary-models/coverage.md) supersede them.

The user selected **B — Meerkat** on 2026-11-22 (“ok, B”). The owned animated meerkat now replaces ordinary Round Worm 244.0.0 in the main game. The user accepted the integrated appearance on 2026-11-22 ("nice awesome continue"); see `human-acceptance.json`. This and the preceding Western/headless visual work remain uncommitted.

The original `assets/animals/meerkat.glb` is reused unchanged, including its atlas, rig and existing clips. [Candidate comparison and provenance](candidates/README.md) are retained. There is no new generated art, model conversion, balance setting or save field in this batch.

## Presentation and retained gameplay

The standing body is approximately 1.12 world units tall at the existing 0.39 collision radius. Its scale stays fixed through the animation cycle:

- **DigOut 0–12:** existing `IdleStandingIn` blends into `IdleStanding` while the body emerges.
- **DigOut 12–30:** standing idle.
- **DigOut 30–48:** blend into the existing `Attack` clip, with its lunge aligned to the existing shot at frame 38; a capacity-delayed shot holds the same pose.
- **DigOut 48–61:** recover to standing.
- **DigIn 0–17:** use `IdleStandingOut` while sinking; Hidden renders no model.

These are presentation phases sampled from `RoundWormRuntime`, with clamped nonlooping endpoints. Rendering has no timers or RNG of its own and never emits a projectile. Pause, inactive rooms and held phase state do not advance the pose. The pack has no dedicated digging animation; the existing standing transitions and vertical emergence are the explicit visual adaptation.

The floor plane clips submerged geometry in the lit, shadow-depth and occlusion-silhouette passes, avoiding an underground outline or a flattened full-body silhouette. The clip uniform resets after each draw. Existing damage/status colours and glyphs, shrink and champion scale use the shared enemy-model path; the old procedural body remains the fallback when an asset cannot load.

Simulation, mechanics and presets are unchanged: HP 32, radius 0.39, hidden damage/collision gates, relocation, shot origin/speed/flight, attack admission/timing, player controls, universal dodge and all 78 accepted settings/165% zoom are retained. This is a visual replacement, not additional native actor acceptance.

![Emergence, standing, attack and burial phases](phases.png)

## Verification

- Native game builds. The existing meerkat file is already included in native staging and web packaging; its hash matches the selected preview. Web execution was not run.
- `round_worm_delivery` and `expedition_save_resume` pass, including the existing native numeric comparisons, phase/attack/hidden gates, three-size physical encounters, real projectile kills and persistence.
- The post-process graphics suite passes, including ordinary primitive occlusion outlines, UI, resize and resource reload after the silhouette shader change.
- Actual Game/Renderer uses naturally selected seed 47/source 505/displayed room 4: two Round Worms and 36 source rocks, normal starting health and the unchanged preset. No room/template forcing or map-setting change is needed. Earlier bounded searches did not find the room; extending the seed search found 47.
- Eleven emergence/attack/burial samples, hidden omission, standing size, held-phase/freeze pose and half-scale shrink pass. Clip endpoints hold the final source sample instead of looping to frame zero.
- Rendered and undrawn actual Simulations remain byte-identical after 480 ticks. Screenshots capture real emergence and firing. The test subsequently clears both actors with real player bullets, verifies empty revisits and retries with normal health and the retained target/preset. Immunity and player positioning are used only by the automated combat fixture.
- Same-build save/resume preserves every serialized field, including current phase. A separate prepared interactive save round-trips exactly and opens paused at normal health.
- Direct pixel checks verify floor clipping in color and depth, the actual post-process silhouette callback, and absence of clipping leakage into subsequent actors.

**Existing regression retained:** the broader lighting suite passes shared mesh/primitive shadows, batching, cache checks and mine 274/274 samples, but fails the old canyon 1866 terrain-shadow threshold at 95/228 samples. Rebuilding a separate test executable with the original `HEAD` MissionLighting shader reproduces the same 95/228 failure. See [current log](lighting.log), [baseline log](lighting-baseline.log) and [verification details](verification.json). This terrain-shadow issue is not fixed by the model delivery, and the complete lighting suite is not reported as passing.

Reproduce the focused Game/Renderer checks with `python3 docs/reports/first-floor-round-worm-models/run-review.py`. Gallery screenshots are phase-inspection fixtures; their FPS labels are not performance measurements.

## Interactive check

The separate save opens paused in **seed 47, displayed room 4**, at normal three-heart health and 165% zoom. Resume, approach the meerkats and check that they rise, give a readable shooting motion, disappear underground, then reappear. Shoot them to check the hit flash and final death. Retry returns to the same review room.

```sh
./build/deathward --expedition --seed 47 --review-source-room 505 --mute --save /home/kambo/.local/share/deathward/reviews/first-floor-round-worm-models/campaign.save
```

The accepted headless executable/save are preserved under `/home/kambo/.local/share/deathward/reviews/first-floor-headless-models/accepted-build/`. Existing strict build compatibility remains; cross-build save migration was not added.

## Remaining work

The meerkat visual has scoped human acceptance; this delivery is included in the accepted checkpoint. Boss asset candidates are selected next, beginning with Duke under the retained current preset, then other temporary enemy/prop models. The baseline canyon-shadow regression, broader visual/performance checks and the unfinished first-floor parity ledger remain separate open work.
