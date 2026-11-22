# Model batch02: coffin, blood pump and eagle

The user selected **K-A / M-A / F-A** with **“A/A/A”** on 2026-11-22. All three are enabled in the main game. The user accepted the combined review ("Cool, I love it, commit!") and requested this checkpoint. See `human-acceptance.json`.

| Existing role | Selected presentation | Retained behavior |
| --- | --- | --- |
| Secret-room keeper | Upright owned coffin; fallen/open aftermath | Source slot, collision, dynamite destruction and once-only rewards |
| Blood donation machine | Owned quarry engine/crate with red reservoir and heart signs | Contact health cost, donation cycle, payouts, breakage and collision |
| Brother Bobby | Owned animated eagle | Following, eight-direction owner firing, independent shots/damage and item ownership |

The coffin replaces only the secret-room keeper. The shop merchant wagon is unchanged. The pump combines original pack geometry with authored pipe/sign attachments and a recolored bottle. Eagle flight uses original clips, with a saved-cooldown-driven firing pose.

[Main-game review, screenshots, checks and remaining work](integration/README.md).

![Selected models in the main game](integration/entry.png)

## Candidate evidence retained

[Original A/B sheet](candidates/candidates.png), [keeper detail](candidates/keeper-detail.png), [machine detail](candidates/machine-detail.png), [bird detail](candidates/familiar-detail.png). Alternatives were K-B grave, M-B tapped barrel, F-B vulture. Candidate-stage `verification.json` remains a historical record: no integration was present when those previews were produced. Current selection is recorded in `selection.json`.

Static candidate exports preserve prefab parts/materials/UVs/transforms; twelve lit views and 100 samples of twenty bird clips passed. Source provenance and reproduction scripts remain in `candidates/`. Production exports are now reproduced by `scripts/export_support_models.py`.

## Unfinished

Explicit mounted-gun/Miner01 acceptance and the separate batch01 commit; other familiar/collectible art decisions; the unchanged historical Bobby seed-witness failure, recorded Princess Charger23.3/canyon-shadow failures, web/performance validation, broader native parity and cross-build save migration. Cape buffalo already has scoped appearance acceptance. This art delivery does not enable unrelated parity mechanics.
