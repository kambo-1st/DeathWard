# Cape buffalo Charger enabled

**Scoped human acceptance:** Cape buffalo was previously accepted. The user has now explicitly accepted the mounted gun and seated Miner01 (“Yes, both looked good”). All three are included in the requested model checkpoint; see [acceptance](../human-acceptance.json). Earlier verification and launch notes follow.

The user selected the Cape buffalo ("yes use a Cape buffalo"). Ordinary Charger23.0.0 now uses the exact owned `assets/animals/buffalo.glb` shown in the candidate comparison. The mounted gun Horf and seated Miner01 are unchanged. The complete trio is now scoped human-accepted.

![Current main-game review](entry.png)

The buffalo retains the existing 1.8 idle visual span, original textures and Idle/Walk/Run clips. Its existing Charging state selects Run; its saved actor clock and movement select the remaining poses. No new attack or movement controller is introduced. The first render exposed an enlarged loader ground offset due to the model's small source units; the Charger adapter now replaces that offset with 0.025 world-unit reference clearance, retaining the authored stride motion and champion/shrink scaling.

HP64, radius0.6, speed, charge/recovery/contact rules, collision and RNG are unchanged. All accepted player controls, universal dodge and the complete 165% preset remain intact. The asset already belongs to native staging and the web animal preload list; no additional export or asset modification was needed.

## Review

The main game opens paused in displayed room1, at normal three-heart health, with the mounted gun, buffalo and miner together. Resume and check the buffalo's walk and rush. There are 20 labelled test coins for the miner; Retry restores this fixture. Applying map changes retains its existing regeneration boundary and resize remains unrestricted.

```sh
./build/deathward --expedition --seed 2 --review-model-batch --mute --save /home/kambo/.local/share/deathward/reviews/first-floor-model-batch-01/cape-buffalo/campaign.save
```

This uses a fresh separate save. Previous review saves and the remembered preset are preserved. The CLI only supplies the review fixture; ordinary expeditions use the same buffalo visual whenever ordinary Charger23 is produced.

## Verification

- Native build and actual Game/Renderer harness pass after the ground-offset correction. A 900-step rendered/undrawn comparison retains exact simulation/RNG/preset state; existing Horf firing and Charger rushing both execute.
- Twenty-four idle/walk/run body samples retain ground contact and the body over its original collider. Sampled minimum mesh height ranges from -0.00201 to 0.02523 world units. [Idle](buffalo-detail-0.png), [walk](buffalo-detail-1.png), [run](buffalo-detail-2.png) and [actual charge](buffalo-dashing.png) captures are available; idle/run/actual charge were visually inspected.
- Real projectiles kill both enemies. HP/radius, Freeze/shrink, per-draw hit-flash reset, and all three occlusion silhouettes pass. Twenty beggar poses, natural donation/prize/departure, body release, inventory-bomb destruction and revisit persistence pass.
- Exact same-build mid-payment resume, normal-health retry and pending-map Apply pass. The new handoff is verified to resume paused without advancing gameplay. All six active asset hashes match staging; the buffalo is byte-identical to the selected candidate.
- Combat/world/mechanics and Charger test sources remain unchanged. The four focused core suites passed in the preceding mounted-gun checkpoint; they were not repeated for this asset substitution. Web build/playtest and broad performance testing were not performed.

See `game-review.log`, `verification.json`, `runtime-assets.json` and `interactive-launch.json`. Reproduce with `python3 docs/reports/first-floor-model-batch-01/buffalo-integration/run-review.py`; the resulting harness supports `--prepare SAVE` for a fresh paused snapshot and refuses to overwrite an existing file.

## Remaining work

The model review is accepted and included in this checkpoint. All15 bounded supported combat identities and all23 audited collectible/trinket displays have scoped appearance acceptance. Next: repair the recorded Cancer/Yum/Whip test fixtures, then ordinary floor integration. Existing Bobby/Princess Charger23.3/canyon-shadow regressions, broader performance/web/native parity and cross-build migration remain open.
