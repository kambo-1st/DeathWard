# Model batch05: BOGO Bombs, Breakfast and Steam Sale

The user accepted batch04 and requested its commit plus continuation ("nice, commit nad next!"). Eye lamp55, mint Halo10 bumblebees and blue honeybee helpers are committed as `f9b79ac9`. The user then selected **A/B/A**: TNT box, tonic bottle and cash register. Main-game consumers are enabled; [integration and checks](integration/README.md). Candidate evidence below is retained as the choice record.

![Actual owned-pack candidates](candidates/candidates.png)

| Existing item | Recommended A | Alternative B | Integration requirement |
| --- | --- | --- | --- |
| BOGO Bombs250 | B-A Frontier TNT box | B-B Frontier TNT detonator | Keep the passive rule: newly created ordinary single-dynamite pickups become doubles; existing pickups retain their quantity. Fit a compact collectible and add a readable paired-bomb cue. The detonator must not suggest a new remote-detonation action. |
| Breakfast25 | F-A Town milk can | F-B Town bottle05 as a tonic | Keep the existing red-heart capacity/healing effect and boss-reward admission gate. Add a small food/health cue, especially for the bottle. No active-item behavior. |
| Steam Sale64 | S-A Town cash register | S-B Town poker chip01 as a discount token | Preserve current price reductions, stacking, payment and remaining-stock updates. Add a clear sale/discount mark so it does not resemble another interactive shop machine or loose money. |

Recommendation: **A/A/A**. The TNT box clearly contains explosives, the milk can fits Breakfast and the register gives Steam Sale a distinct Western silhouette. Final fitting and cue details require integration after selection. Names, effects, pools, prices, gameplay controls and accepted tuning remain authoritative.

[TNT choices](candidates/bombs-detail.png) · [Breakfast choices](candidates/breakfast-detail.png) · [Steam Sale choices](candidates/sale-detail.png).

## Evidence and scope

Six complete original prefabs are exported from the retained Town/Frontier libraries. Original mesh/material/UV content and complete source instance transforms remain; the token is tilted45 degrees for readability. Twelve front/side views render through the shared C++ model loader, game font and scene lighting. All load, finite-fit and ground-bound checks pass. The combined and detail sheets were visually inspected. These previews do not certify final165% gameplay readability or interaction acceptance.

Source/output hashes and parts are recorded in `candidates/static-provenance.json`; `candidates/verification.json` records the scoped checks. Temporary GLBs remain under `/tmp/deathward-model-batch-05`; reproduction does not depend on preserving that directory. No source pack, runtime mapping, gameplay/preset value or active review save is changed by this preview.

```sh
/tmp/deathward-blender/blender --background --threads 2 --python-exit-code 1 --python docs/reports/first-floor-model-batch-05/candidates/export.py
python3 docs/reports/first-floor-model-batch-05/candidates/run.py
```

## Next and unfinished

The user subsequently selected [two deliveries of seven and six](../first-floor-model-batch-06/README.md) for the remaining13 visuals. The first seven candidate pairs are ready; their model choice/integration remains pending.

Selected B-A/F-B/S-A. The combined main-game check uses the retained165% zoom. Scoped human appearance acceptance is recorded in `human-acceptance.json`; this batch is committed as `d06b1778`. The supported item audit now has10 asset-backed displays out of23; all ten have scoped human appearance acceptance. This bounded art inventory is not a first-floor completion percentage.

The earlier gun/Miner01 appearance acceptance and batch01 commit remain separate; Cape buffalo is accepted. Remaining collectible decisions, recorded Whip content-fingerprint/Bobby seed-witness/Charger23.3/canyon-shadow failures, broader performance/web checks, cross-build migration and full native/first-floor parity remain open. No additional parity mechanics are selected here.
