# Monstro: selected wild boar

Checkpoint update, 2026-11-22: this delivery is included in the user-requested accepted model-replacement commit. Earlier next-step notes below describe the sequence at the time; the [current coverage and three-item queue](../first-floor-secondary-models/coverage.md) supersede them.

The user selected **A — Wild boar** on 2026-11-22 ("A"). The unchanged owned `assets/animals/boar.glb` now replaces ordinary Monstro20.0.0 in the main game. The user accepted the integrated appearance ("nice continue with a rest"); see `human-acceptance.json`. The accumulated visual work is included in this accepted checkpoint.

![Wild boar in the generated boss room](entry.png)

## Presentation and retained gameplay

The selected model retains its original geometry, texture, rig and clips. Its reference idle span is 3.8, matching the candidate preview. Scale stays fixed throughout animation; the posed body is centered over the existing collider and its lowest point is grounded before the existing graphical jump height is added once.

- **Idle:** existing Idle clip, driven by actor animation time.
- **Spit:** existing Attack clip supplies the head-jab cue, aligned to the original volley at frame21. It then recovers to Idle. Capacity-held volleys retain their pose.
- **Short hop:** blend into a Run stride for takeoff/flight, then recover after the existing landing. The source 6–22 intangible window and existing lift remain unchanged.
- **Large jump:** the same running posture provides takeoff and airborne leg poses; descent and landing read the existing JumpUp/JumpDown frames. The landing volley still occurs at frame34.

The boar has no authored jump or spit clip. Reusing these postures with Monstro's existing graphical lift is an explicit visual adaptation. Rendering introduces no movement timer, attack source or RNG. Projectiles retain their original actor-based origin, rather than being relocated to the model's snout. Death keeps the original removal/reward timing; no new Death-clip delay is added.

HP **800**, radius **1.84615385**, movement, collision/intangibility, jump/volley scheduling, damage, controls and universal dodge remain intact. Lit meshes, depth shadows, occlusion silhouettes, hit/status tint and shrink use the existing asset path. The procedural body remains the load-failure fallback. No new gameplay setting or save field is introduced.

![Idle, spit, hop, ascent, descent and landing poses](phases.png)

## Verification

- Native game builds. The source and staged boar GLBs match the selected candidate's hash. The asset is already included in native staging and web packaging; browser execution was not tested.
- `monstro_boss_loop`, `duke_boss_loop` and `expedition_save_resume` CTests pass, covering existing bounded native kernels, attack windows, generated fight/reward/descent cases and snapshots. See `focused-checks.log`.
- The existing boar runtime test passes all20 exported clips, texture, skeleton, blending, independent poses and rendered skinning. Alternate exported takes are included in that count.
- Actual Game/Renderer enters the ordinarily generated seed2 boss room, displayed room9. All186 sampled controller frame positions remain centered with their feet at the existing lift plus .025 ground clearance. The maximum body height is2.816 and maximum planar span4.361 in this sample; no frame changes physical radius.
- The actual short hop, spit, jump ascent, descent and landing-volley phases all occur. Drawn and undrawn actual Simulations remain byte-identical over **2,400 ticks**, including attacks, RNG and configuration.
- Capacity-held attack, frozen idle/attack, visual shrink and independence from Duke's model pass. Pixel checks verify damage/freeze tint, flash reset and actual mesh occlusion silhouettes.
- Same-build active boss/projectile/preset save/resume is exact. Real player bullets clear the boss in77 shots along the automated route, then admit the original reward and exit. Cleared revisit and retry at normal health pass. Immunity and scripted positioning are confined to the automated combat fixture.

Reproduce with `python3 docs/reports/first-floor-monstro-models/run-review.py`. Screenshot FPS labels come from a sparse diagnostic render loop and are not performance measurements. Details and hashes are in [verification.json](verification.json).

## Dedicated interactive review

The review is running, muted and paused, in **displayed room9** at three full red hearts and **165% zoom**. Resume and check the boar's size, jump posture, volley cue and hit flash. Retry returns to this encounter.

```sh
./build/deathward --expedition --seed 2 --review-room 9 --mute --save /home/kambo/.local/share/deathward/reviews/first-floor-monstro-models/campaign.save
```

The separate [review preset](review-preset.json) changes only `duke.enabled` to false so the existing enabled Monstro is selected. All other accepted settings are retained. The original Duke configuration files match their preserved copies byte-for-byte; see [preset-check.json](preset-check.json). This does not overwrite the user's remembered boss choice.

The accepted Duke binary, save and balance directory are preserved under `/home/kambo/.local/share/deathward/reviews/first-floor-duke-models/accepted-build/`, with hashes in `manifest.json`. Its old window was closed through its normal window-close/save path before launching this review. Cross-build save migration remains unfinished; compatibility guards were not bypassed.

## Remaining work

Monstro has scoped human visual acceptance. Committing the accepted visual batches remains open. The remaining-model audit and ordinary Fly13 continuation are selected next. Broader visual/performance checks, the existing canyon terrain-shadow regression recorded in the [meerkat report](../first-floor-round-worm-models/README.md), cross-build migration and unfinished first-floor parity remain separate open work.

The [candidate comparison](candidates/README.md), [original sheet](candidates/pack-candidates.png) and [selection](selection.json) are retained. No additional model or parity difference is selected by this delivery.
