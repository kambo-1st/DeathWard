# Remaining 13 collectible visuals: two deliveries

User request: “yes time to finsih those those 13 can we do them in a two batches?” The previous accepted TNT/tonic/register batch is committed as `d06b1778`.

The remaining work is grouped into **seven items in batch06 and six in batch07**. This replaces the earlier batches-of-three cadence for these13. The established candidate-first workflow remains: choose a set, integrate the whole set in the main game, perform one combined human review, then commit the accepted batch. No new parity mechanics, item names, prices, pools or balance changes are selected.

| Delivery | Items | State |
| --- | --- | --- |
| Batch06: provisions and medical items | Lunch22, Dinner23, Dessert24, Rotten Meat26, Blood Bag119, IV Bag135, Yum Heart45 | Selected1A/2A/3B/4A/5B/6A/7B enabled, scoped human-accepted and committed as `d176e892` |
| Batch07: remaining stat/protection items | Sad Onion1, Book of Shadows58, Screw255, Wire Coat Hanger32, Squeezy196, Cancer trinket39 | [All A integrated](../first-floor-model-batch-07/integration/README.md); scoped human-accepted; included in checkpoint |

After both accepted deliveries, all23 currently audited collectible/trinket presentations will have an explicit visual decision and consistent supported producer rendering. This target is not a full first-floor/native-parity completion claim. Where a pack has no literal match, approve a suitable asset adaptation or an explicit retained authored symbol; do not silently replace it with an unrelated prop merely to reach23.

## Batch06 choices

**Selected:1A/2A/3B/4A/5B/6A/7B.** All seven are enabled and scoped human-accepted; see `human-acceptance.json`. See [main-game integration, checks and short human review](integration/README.md). Candidate evidence below is retained as the choice record.

| # | Item | A — recommended | B — alternative |
| --- | --- | --- | --- |
| 1 | Lunch22 | Provision sack | Woven basket |
| 2 | Dinner23 | Camp bowl | Camp cup |
| 3 | Dessert24 | Produce basket | Milk can |
| 4 | Rotten Meat26 | Worn ration sack | Cracked bone |
| 5 | Blood Bag119 | Medical pouch | Blood-tonic bottle |
| 6 | IV Bag135 | Tall infusion bottle | Broad infusion bottle |
| 7 | Yum Heart45 | Healing case | Healing flask |

[Food candidates1–4](candidates/food-candidates.png) · [Medical candidates5–7](candidates/medical-candidates.png). Each item also has a front/side detail image in `candidates/`.

These are actual original meshes/materials/UVs from the retained Town and Frontier packs, fitted for preview only. A is chosen for distinct silhouettes: an open provision sack, metal pan, filled basket, tied ration sack, flat medical pouch, tall infusion bottle and rounded healing case. This preserves visual separation between the medical effects and the already accepted Breakfast tonic. The meal/health/spoilage markings, IV tube and final gameplay fitting are integration work after selection; the previews do not pretend those additions already exist. Original source packs are unchanged.

## Finish each delivery

1. Integrate all selected models through the shared collectible/trinket display path, including their supported treasure, shop, spawned pickup and boss-reward producers. Keep recognition cues readable at the accepted165% zoom.
2. Preserve existing effects and acquisition semantics. In batch06 this includes passive health capacity/healing, Blood Bag Speed, IV Bag health-for-coins, and Yum Heart healing/recharge/active-item swap. Active use/drop displays need the same identity cues.
3. Verify the build, relevant existing suites, real pickup/use/payment paths, render-state immutability, and same-build save/retry/staged Apply with the unchanged complete preset. No new settings/schema or gameplay changes are needed for model replacement.
4. Open a direct, normal-health main-game review covering the whole selected batch. Test-only pickups are labelled and separate from ordinary item selection rules. Keep the review short; record scoped human appearance/interaction acceptance, then commit.

Batch07 follows the same boundaries for Tears/Shot Speed, invulnerability, soul-heart requests and held-trinket drop/swap. All A is selected and integrated; its scoped human appearance check is accepted.

## Evidence and limits

`candidates/export.py` exports14 complete original prefabs with source instance transforms, parts and hashes in `static-provenance.json`. `render.cpp` uses the game font, loader and scene lighting for28 front/side views with finite fitting/ground-bound checks. `choices.json` is the stable order for selection. Generated GLBs are under `/tmp/deathward-model-batch-06`; retained recipes reproduce them from repo-owned source packs.

```sh
/tmp/deathward-blender/blender --background --threads 2 --python-exit-code 1 --python docs/reports/first-floor-model-batch-06/candidates/export.py
python3 docs/reports/first-floor-model-batch-06/candidates/run.py
```

Batch06 enables seven selected models and is scoped human-accepted, committed as `d176e892`. The final six are selected as all A and integrated for batch07; the scoped human appearance check is accepted. Earlier gun/Miner01 acceptance and batch01 commit remain separate; Cape buffalo is accepted. Recorded unrelated regressions, web/performance work, cross-build migration and full native parity remain open.
