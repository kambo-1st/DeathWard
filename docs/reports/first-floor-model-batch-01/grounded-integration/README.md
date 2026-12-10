# Grounded model batch: Frontier bandit and wolf

**Historical rejected Horf implementation:** the user rejected the bandit for stationary Horf and selected A mounted gun. [Current mounted-gun integration](../mounted-gun/README.md) supersedes this implementation. The following results describe the old bandit build. Its renderer sources are retained in `retired-renderer`; its old harness requires that historical source state. Wolf and Miner01 remain unchanged and separately pending.

The user continued the recommended **H-A Frontier bandit + C-A wolf** pair ("ok, lets go!"). Both are now integrated in ordinary gameplay and a combined main-game review. The floating skull and rat mappings are removed. Miner01 is unchanged and still awaits its separate visual acceptance. This batch is uncommitted; the last accepted model checkpoint is `645c9889`.

![Current main-game review](entry.png)

| Actor | Current presentation | Gameplay retained |
| --- | --- | --- |
| Horf12.0.0 | Original Frontier bandit mesh/atlas; grounded low stance; complete owned town revolver | HP32, radius0.65, stationary controller, acquisition and Shoot frame4, projectile birth height0.69, damage/speed/flight/RNG |
| Charger23.0.0 | Original wolf GLB with existing Idle/Walk/Run clips | HP64, radius0.6, existing walking/charge/recovery/contact/collision behavior |
| Coin beggar | Existing Miner01 seated on an owned crate | Prior donation/prize/departure/destruction and body rules unchanged |

The bandit is byte-identical to the displayed candidate. It retains its original Idle/Walk clips; a deterministic rig adjustment supplies bent legs and a low right-hand grip. Two-bone arm placement and palm orientation hold the original revolver at the knuckles. Recoil and flash consume the saved Horf firing frame, including the actual fired gate; no render clock fires shots or advances AI. The held barrel height is0.69 before/after recoil; the visual muzzle is offset0.18 sideways and0.5117 forward from the unchanged actor-center projectile birth. These attachment offsets and the recoil are presentation adaptations, not new projectile geometry.

The wolf keeps its original model/animation bytes, fitting the existing ordinary body radius. Run is selected only during the existing Charging state. No speed, HP, damage, aiming/input, universal dodge or accepted preset values change. The shared color/shadow/outline paths handle both models and the gun; hit/status tints and Freeze/shrink remain per actor.

Close-ups: [side/grip](bandit-detail-1.png), [firing cue](bandit-detail-2.png), [wolf charge](wolf-dashing.png).

## Playable handoff

The review opens paused in **displayed room1**, at normal three-heart health, accepted165% zoom, with20 labelled test coins. It deliberately assembles the two enemy controllers and existing beggar in one ordinary canyon room; it is not a native source-room template or a floor-selection claim.

```sh
./build/deathward --expedition --seed 2 --review-model-batch --mute --save /home/kambo/.local/share/deathward/reviews/first-floor-model-batch-01/grounded/campaign.save
```

Resume and check the bandit's shooting pose and the wolf's rush. The miner remains available for donation testing. Retry restores the complete normal-health review. Applying pending map edits restores ordinary generation while keeping player/build; Retry recreates the fixture. Small entrance rooms omit the complete test fixture instead of blocking resize. The handoff uses a separate save and leaves earlier review saves and the user's remembered preset intact.

Ordinary expeditions receive the same selected visuals wherever those exact actors are produced; the CLI only supplies convenient direct access and test coins.

## Verification

- Native build and the actual Game/Renderer harness pass after the final grip correction.900-step rendered/undrawn Simulation comparison retains complete encoded state, including RNG and preset fields.
- Both unchanged controllers reach their real firing/charge states. Real player projectiles kill both actors; HP/radius, Freeze pose holding, half-scale shrink, per-draw hit flash/reset and all three occlusion silhouettes pass.
- Seven bandit firing-frame samples verify the low barrel attachment. Resting samples reach exactly(-0.18,0.69,0.5117) relative to the ordinary actor floor; frame4 recoil raises the visible muzzle to0.7735. Side/front/firing and actual-game captures were inspected. This is an adapted firing pose, not an authored native animation.
- Twenty beggar phase samples, natural contact payment/prize/departure, body release, exact same-build mid-payment resume, real inventory-bomb destruction and revisit checks pass. Retry restores normal health and the unchanged preset; staged map Apply retains its existing reset boundary.
- Four unchanged-core suites pass: Horf, yellow plate, coin beggar and beggar explosions. The previously observed Princess Charger23.3 starting-kit bot failure remains recorded in the parent report; ordinary23.0 is directly exercised here. No unrelated variant behavior is changed.
- All five active asset files match their native runtime staging hashes. The source combat/world/mechanics files are unchanged. Web asset entries are supplied, but no web build/playtest, broad performance acceptance or cross-build save migration is claimed.

See `game-review.log`, `regressions.log`, `verification.json`, `runtime-assets.json` and `interactive-launch.json`. Reproduce the actual-game check with `python3 docs/reports/first-floor-model-batch-01/grounded-integration/run-review.py`; `--prepare SAVE` creates a separate pristine paused save and refuses to overwrite one.

## Authoring

`provenance.json` records the exact candidate bandit, unchanged wolf and revolver source/output hashes. `scripts/export_sentry_revolver.py` extracts the original Western town revolver body, cylinder, hammer and trigger, restoring recorded child transforms. Mesh/material/UV/scale remain original; it is not an invented primitive gun. Reproduce the character through the recorded Frontier candidate exporter. The rejected skull remains historical authoring evidence but has no runtime enemy mapping.

## Remaining work

Human visual acceptance of the bandit/wolf, separate Miner01 acceptance, then commit the accepted batch. All15 identities in the bounded supported opening-floor combat inventory have asset mappings;13 were previously accepted and these2 await review. This does not complete full Isaac parity or all props/variants.

Next proposed batch after acceptance: secret-room keeper, blood machine and Brother Bobby, beginning with owned-pack candidates together. Other familiar/collectible art decisions, the recorded Charger23.3 and canyon-shadow regressions, broader performance/native parity and cross-build save migration remain open.
