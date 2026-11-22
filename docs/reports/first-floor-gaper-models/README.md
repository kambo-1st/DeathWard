# Western Gaper character models

Checkpoint update, 2026-11-22: this delivery is included in the user-requested accepted model-replacement commit. Earlier next-step notes below describe the sequence at the time; the [current coverage and three-item queue](../first-floor-secondary-models/coverage.md) supersede them.

**Current selection:** the user rejected the miner and selected **A — Thug 02** from the actual pack previews. The selected mesh is now integrated and verified in the main game; the user accepted its integrated appearance on 2026-11-22 (see `human-acceptance.json`). Rejected-miner evidence is retained under `rejected-miner/`. See `human-feedback.json`. Existing animal animations were also [rechecked](animal-animation-check.md).

The accepted insect batch is committed as `2a61a029`. The user selected its commit and the next model replacements: ordinary Gaper and Frowning Gaper. Both Western character skins are now enabled in the main game; Thug02 now has scoped human appearance acceptance; broader family acceptance remains open.

| Actor | Owned pack mesh | Presentation |
| --- | --- | --- |
| Ordinary Gaper 10.1.0 | Western Frontier `Character_Thug_Male_01` | Burgundy coat/top hat, unarmed pursuit posture |
| Frowning Gaper 10.0.0 | Western Frontier `Character_Thug_Male_02` (candidate A) | Brown clothing, dark hat and beard; stooped head/torso lifts with existing Head progress |

The original meshes, UVs and texture are retained; the existing Idle/Walk clips are retargeted onto their compatible named skeleton. Source hashes and conversion details are in [the asset directory](../../../assets/enemies/western/README.md). No AI-generated or downloaded replacement art is used. Native staging and the web preload list include both GLBs; only the native build was exercised.

The previously accepted mesh lighting, shadows, occlusion outlines, damage/status colors and shrink handling are reused. Idle uses the held/slowed actor animation clock; walking uses the existing Gaper walk phase. Thug 02’s Frowning posture consumes `eyeOpenness`, preserving the existing 20-frame Head progression and force transition. It does not advance or replace that state machine. Actor height is approximately two world units at the existing radius 0.6; feet remain on the floor.

Simulation/mechanics files, physical radius, health, incoming damage, outgoing damage, spawning, routing, controls and all 78 accepted preset fields are unchanged. There are no new tunables or save fields. The strict existing build fingerprint still requires a separate review save; the prior accepted insect executable/save were preserved under `/home/kambo/.local/share/deathward/reviews/first-floor-asset-models/accepted-build/`.

## Verification

- The selected A mesh is byte-for-byte identical to the preview; manifest/source/native staging hashes match. Main game and animal-model test targets build successfully.
- The prior Gaper/Frowning gameplay suites passed; this follow-up changes only the selected visual asset, mapping and packaging. The actual Game/Renderer, pose and save checks below were rerun with Thug02.
- `gaper_gameplay` and `frowning_room_delivery` pass, covering existing movement/activation, physical rooms, real projectile kills and the retained headless lifecycle.
- Actual Game/Renderer loads natural seed 2/source 47 and source 51 pairs with normal three-heart health and unchanged preset. Every member uses the expected pack model, with HP 32 and radius 0.6 retained.
- Full serialized gameplay/configuration state is identical before and after rendering at entry and after 90 simulation ticks. Frowning reaches its existing final Head frame 19 / openness 1.
- Walking and 0/50/100% activation produce distinct poses. Frozen pose, floor contact, bounded geometry, visual shrink, hidden/dead omission, visible damage flash and shared-material isolation pass.
- Eighty samples across the two preserved clips of each model have finite bounded skinning and valid ground placement.
- Same-build live resume matches exactly; retry retains the direct source-room target and all accepted settings.
- [Model/activation inspection](models-and-activation.png), [ordinary encounter](room-47.png) and [Frowning encounter](room-51.png) were inspected. The red collision circles appear only in the inspection fixture. Screenshot FPS labels are not measurements of gameplay performance.

Reproduce with `python3 docs/reports/first-floor-gaper-models/run-review.py`. The preceding insect review's fallback assertion now uses still-unmapped Flaming Gaper, since ordinary Gaper is intentionally mapped by this delivery.

## Interactive review

The prepared normal-health save opens paused in seed 2, displayed room 2, source 51. Resume and approach the two Thug02 enemies; check their wake pose, pursuit, hits and visibility at the retained 165% zoom.

```sh
./build/deathward --expedition --seed 2 --review-source-room 51 --mute --save /home/kambo/.local/share/deathward/reviews/first-floor-gaper-models/thug02/campaign.save
```

The same generated floor contains ordinary Gapers in source 47/displayed room 6. A separate fresh direct review can be opened without altering the first save:

```sh
./build/deathward --expedition --seed 2 --review-source-room 47 --mute --balance-preset docs/reports/isaac-first-floor-parity/d14a37-yellow-plate/baseline-export.json --save /home/kambo/.local/share/deathward/reviews/first-floor-gaper-models/thug02/ordinary/campaign.save
```

## Remaining work

The user accepted integrated Thug02 and selected continuation. Both headless outcomes—Gusher 11.0.0 and Pacer 11.1.0—are the next visual batch; the earlier note naming only Gusher was incomplete. Ordinary Gaper and broader family visual acceptance remain separate. Both headless forms are now enabled for human review; see [the headless-model report](../first-floor-headless-models/README.md). Other Gaper variants, other enemy identities, temporary props/pickups, broader visual/performance acceptance and the unfinished first-floor parity ledger remain open. This is a two-identity presentation delivery, not complete Gaper-family or native parity acceptance.
