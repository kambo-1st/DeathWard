# Model batch 01: skull Horf, rat Charger and Miner01 beggar

**Next review ready:** [six grounded alternatives](grounded-candidates/README.md), recommended H-A Frontier bandit + C-A wolf. Explicit choices remain pending; only candidate previews/reports changed in this follow-up.

**Human feedback:** the floating skull is rejected as too much, and the rat Charger choice is questioned. This batch is paused for explicit replacement choices; neither enemy visual is accepted. Miner01 remains a separate pending review. The provisional code and current review still show these candidates; nothing from this batch is committed. See `human-feedback.json`.

The user's “lets go!” continues the recommended **A/A/A** set from the candidate handoff. All three replacements are enabled in the main game. Their appearance still needs human acceptance; this batch is uncommitted. The previous accepted model checkpoint is `645c9889`.

![Combined main-game review](entry.png)

| Actor | Owned asset and presentation | Retained gameplay |
| --- | --- | --- |
| Ordinary Horf12.0.0 | Original Western cattle skull; small hover, tilt and warm firing cue peak at existing Shoot frame4 | HP32, radius0.65, stationary grounded actor, acquisition/cooldown/shot timing and projectile path |
| Ordinary Charger23.0.0 | Original animated rat; Idle/Walk/Run chosen from current locomotion/charge state | HP64, radius0.6, existing walk/charge speed, collision, contact damage and recovery |
| Coin beggar | Frontier Miner01, seated on the original Western crate; hand-attached cup, payment motion, sit-to-stand/departure | Existing0.96×0.96 body, donation cost/RNG, payout timing, solid-until-frame13 and Gone-frame22, bomb drops and revisit state |

The models participate in the shared lit, shadow and occlusion paths. Enemy flashes, champion/status tint, Freeze and shrink remain per actor. Presentation samples existing saved state and never advances Simulation. The Horf skull has no authored animation; the beggar uses existing Idle/Walk and an adapted cinematic seated pose. Neither adaptation claims a new source animation or exact native actor equivalence. The existing procedural destruction hat and original collectible/pickup cues remain.

## Short interactive check

The combined review opens **displayed room1**, with three full hearts, no god mode, the accepted165% zoom and20 labelled test coins. It uses the real game, controllers, projectiles and donation system. This deliberately assembled test encounter is not a native room template or a floor-selection claim.

1. Resume and fight the floating skull and rat. Check silhouettes, shooting/charge motion and hit flashes.
2. Walk into the seated miner to donate. Observe the existing payout and departure.
3. Retry after death, or through the existing retry action, to repeat the room. Bombing the miner is optional.

```sh
./build/deathward --expedition --seed 2 --review-model-batch --mute --save /home/kambo/.local/share/deathward/reviews/first-floor-model-batch-01/campaign.save
```

The handoff save is prepared paused at normal health with the accepted preset. Applying pending map changes restores the ordinary generated floor and retains player/build; Retry recreates the demonstration. Very small entrance rooms can omit the complete fixture rather than block resize. Ordinary expeditions never inject these test actors or coins; their normal Horf/Charger/beggar producers receive the same models automatically.

## Verification

- Native build passes. The main-game Game/Renderer harness checks both unchanged controllers,900-step rendered/undrawn state equality, real-projectile kills, per-draw flash reset, Freeze/shrink and all three occluded silhouettes.
- Twenty beggar phase samples stay bounded. Actual contact exercises payment, a natural prize/departure and body release; same-build mid-payment save/resume is exact. The real inventory-bomb path still destroys the beggar. Retry restores the complete normal-health fixture and accepted preset; pending Apply preserves its existing regeneration boundary.
- Five focused CTests pass: Horf, coin beggar, beggar explosions, yellow plates and expedition save/resume. The post-process suite also passes.
- **One broader suite remains failing:** `charger_variants` fails its synthetic starting-kit bot for Princess23.3 after60s. Its ordinary23.0, drowned23.1 and dank23.2 bot cases pass. This suite links only unchanged core/test/mechanics code, not the renderer or new review; see `charger-regression-scope.json`. No unrelated Charger behavior was changed. The selected ordinary rat also passes the actual main-game charge/real-shot checks.
- Candidate-stage evidence is retained: five animal/runtime suites,36 rigged clips and180 clamped samples across the candidates. The selected miner is byte-identical to its preview export; rat bytes are unchanged. Native runtime asset copies are checked against source hashes. Web preload entries are added; a web build/playtest is not claimed.

Reproduce the actual-game checks with `python3 docs/reports/first-floor-model-batch-01/run-review.py`. `--prepare SAVE` creates a new paused review save and refuses to overwrite an existing one. Main checks use isolated temporary saves and never overwrite the user's remembered preset. See `verification.json`, `game-review.log`, `regressions.log` and `post-process.log` for scoped results.

## Assets and authoring

[Original candidate sheet](candidates/batch-candidates.png), [candidate choices](candidates/candidates.json) and [character source provenance](candidates/character-provenance.json) are preserved. All images are actual owned 3D asset renders, with no image-generation artwork.

- `assets/npcs/coin-beggar/manifest.json` records the owned Frontier mesh/atlas, compatible Bandit rig, conversion and output hashes. The candidate exporter can reproduce Miner01; only the selected GLB is packaged.
- `scripts/export_actor_props.py` extracts unchanged `skull` and `crate` nodes from the existing Western GLB; `assets/props/actor-models/manifest.json` records hashes.
- `assets/animals/rat.glb` is reused without re-exporting or changing clips.
- The accepted previous executable/save checkpoint is backed up under `first-floor-secondary-models/accepted-build` in the local review directory. Save compatibility remains build-scoped; this is not cross-build migration.

## Remaining work

Human review of these three visuals, then the accepted batch commit. This completes model mappings for the15 identities in the bounded supported opening-floor combat inventory;13 were previously accepted and these final2 are awaiting review. It does not mean every Isaac enemy, prop or first-floor mechanic is complete.

Next proposed batch: secret-room keeper, blood machine and Brother Bobby familiar, starting with owned-pack candidates together. Other familiar/collectible art decisions, the unchanged Charger23.3 bot failure, previously recorded canyon-shadow regression, broader performance/native parity and cross-build save migration remain open.
