# Duke: selected bumblebee model

Checkpoint update, 2026-11-22: this delivery is included in the user-requested accepted model-replacement commit. Earlier next-step notes below describe the sequence at the time; the [current coverage and three-item queue](../first-floor-secondary-models/coverage.md) supersede them.

The user selected **A — Bumblebee** on 2026-11-22 ("A"). The unchanged owned `assets/animals/bumblebee.glb` now replaces ordinary Duke 67.0.0 in the main game. Its existing Fly and Attack clips drive presentation. The user accepted the integrated appearance ("ok, continue"); see `human-acceptance.json`. The accumulated visual work is included in this accepted checkpoint.

![Bumblebee in the generated boss room](entry.png)

## Presentation and retained gameplay

- Duke has a separate model instance from the smaller Pooter/Full Fly consumers. Its fixed scale uses the chosen preview's proportions: a 2.85 × radius span at the reference Fly pose. Wings extend beyond the unchanged collision body.
- Idle flight uses the actor's existing animation time. The three attack presentations use only `DukeRuntime.state/frame`, including capacity-held frames. The authored attack at phase .45 aligns with the existing cohort birth at source frame 20, stronger-fly birth at 18 and cohort release at 17. The visible post-AI frames are 21/19/18 because the controller increments after emitting the event.
- The pack attack includes a large ascent and body turn. During blending, `Root_M` retains Fly's translation/orientation while its descendant attack joints animate. Placement anchors that body joint above the physical actor. There is no new motion, timer, RNG or attack source in Simulation.
- Lit meshes, depth shadows, occlusion silhouettes, damage/status tint and shrink use the established asset path. The old procedural Duke body remains the load-failure fallback and is suppressed when the selected mesh loads. The original death removal and offspring remain; no new Death-clip delay is introduced.

HP **352**, radius **1.61538462**, drifting movement, source spawn/release/death payloads and capacity recovery are unchanged. The accepted preset retains all 78 fields, including **165% zoom**; eight-direction firing, mouse/keyboard controls, walking and universal dodge remain intact. No new preset or snapshot fields are added. This is a visual replacement, not additional full native actor acceptance.

![Flight and three swarm-event poses](phases.png)

## Verification

- Native game and animal-model test builds pass. The GLB hash matches the selected candidate; it is already included in native staging and web packaging. Browser execution was not tested.
- Existing `expedition_save_resume` and `recorded_duke_room_delivery` CTests pass. The first Duke test invocation used a stale executable and failed historical preset migration; after rebuilding it, `duke_boss_loop` passes, including 3,144 native controller states, 4,345 birth payloads, 304 releases, capacity recovery and three generated fight/reward/descent cases. See `focused-checks.log`, `duke-rebuilt-check.log` and `duke-ctest.log`.
- Actual Game/Renderer uses normal generated **seed 2/source 2012/displayed room 9** with normal health and the exact accepted preset. The recorded room includes its initial fly and obstacle arrangement.
- 156 sampled state/frame positions stay above the floor and attached to the body. The measured envelope at baseline radius is floor .231, top 5.585 and maximum full wingspan 6.033. Flight/held attack/freeze/shrink and independence from the smaller Pooter's model pass.
- **2,400 ticks** of drawn and undrawn actual Simulations serialize identically. All three naturally selected attack events are observed. Active boss/swarm/configuration save and same-build resume are exact.
- Real player bullets kill the boss and remaining swarm (58 shots in the automated route), then admit the original reward and floor exit. The first fixture stopped while occupying the reward footprint; moving it clear lets the existing deferred pedestal admission finish. Gameplay was not changed to bypass that guard. Cleared revisit and normal-health retry pass. Automated combat uses immunity and scripted player positioning only in the fixture.
- Pixel checks verify visible hit/freeze tint, flash reset and actual mesh occlusion outlines. A direct skeleton check verifies that the flight body anchor stays fixed while more than ten descendant joints retain the authored attack motion. Existing bumblebee and meerkat texture/rig/blend/rendered-skinning tests pass after the shared optional pose API extension.

Reproduce the focused main-game checks with `python3 docs/reports/first-floor-duke-models/run-review.py`. The screenshot FPS labels come from a sparse diagnostic render loop and are not performance measurements.

## Interactive review

The launched review opens paused in **displayed room 9**, at three full red hearts and 165% zoom. Resume and check the bee's size, flight, swarm attack motion and hit flash. Die and retry to return to this encounter. The game is muted.

```sh
./build/deathward --expedition --seed 2 --review-source-room 2012 --mute --save /home/kambo/.local/share/deathward/reviews/first-floor-duke-models/campaign.save
```

The previous accepted meerkat binary, save and balance directory are preserved under `/home/kambo/.local/share/deathward/reviews/first-floor-round-worm-models/accepted-build/`, with matching hashes in `manifest.json`. Strict cross-build save compatibility remains; no migration bypass was introduced.

## Candidate archive and remaining work

The [original sheet](candidates/pack-candidates.png) compares A bumblebee, B vulture and C eagle using actual owned GLBs. All 25 existing clips were checked. [Candidate hashes/durations](candidates/candidates.json) retain the preselection record; [selection.json](selection.json) records the subsequent A choice and current implementation state. The previews center each still for comparison and do not depict final root-motion playback.

Duke has scoped human visual acceptance; committing the accepted visual batches remains open. Monstro asset candidates are selected next, followed by remaining temporary models (including ordinary death-offspring Fly 13). The existing canyon terrain-shadow regression documented in the [meerkat report](../first-floor-round-worm-models/README.md), broader visual/performance checks, cross-build save migration and unfinished first-floor parity remain separate open work. No additional model or parity difference is selected here.
