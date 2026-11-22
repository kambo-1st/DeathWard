# Seven provision and medical models in the main game

Selected **1A/2A/3B/4A/5B/6A/7B**. The original Town/Frontier models now replace seven supported item displays. This is the first of the user's final two visual batches; the user accepted the main-game review and requested this checkpoint (see `../human-acceptance.json`).

| Existing item | Selected display | Retained effect |
| --- | --- | --- |
| Lunch22 | Open provision sack | One red-heart container, up to two hearts healing |
| Dinner23 | Camp bowl with meal | Same existing health-capacity/healing effect |
| Dessert24 | Milk can | Same existing health-capacity/healing effect |
| Rotten Meat26 | Tied ration sack with worn-food mark | Same existing health-capacity/healing effect |
| Blood Bag119 | Blood-tonic bottle with drop label | Existing capacity, healing and Speed increase |
| IV Bag135 | Infusion bottle with compact tube | Existing active health payment, coin payout and cooldown |
| Yum Heart45 | Green healing flask with heart label | Existing active one-heart heal and four-charge cycle |

Names, source values, item pools, prices, collision, controls, eight-way firing, universal dodge and all accepted preset settings remain unchanged. Picking up Blood Bag still increases walking Speed as its existing item effect; the base preset has not been accelerated.

## Short human check

The fresh review opens paused in seed2/displayed room1, at normal three-heart health and the complete165% preset. Press Escape, then walk over the seven named test pickups. Inspect their size/readability. The food and Blood Bag effects are passive; **C** (or your configured active-item key) uses IV Bag/Yum Heart. Pick IV Bag, use it to pay health for coins, then pick Yum Heart and use it to heal. The old active stays at the swap position with its charge; walk away and return to swap back.

The CLI fixture supplies seven pickups, including a fully charged Yum Heart offering, without pre-owning an item or granting extra health/money/dynamite. Retry restores the fixture. Map changes remain staged until Apply; Apply resets floor pickups and retains the owned build/health/active slot. If a very small regenerated room cannot fit the full set safely, the fixture omits it without blocking resize.

```sh
./build/deathward --expedition --seed 2 --review-provision-models --mute --balance-preset docs/reports/isaac-first-floor-parity/d14a37-yellow-plate/baseline-export.json --save /home/kambo/.local/share/deathward/reviews/first-floor-model-batch-06/campaign.save
```

The prepared save resumes paused; `interactive-launch.json` records the actual launch, binary hash and full preset source. Preparation refuses to overwrite an existing save.

[Entry](entry.png) · [Lunch](detail-0.png) · [Dinner](detail-1.png) · [Dessert](detail-2.png) · [ration sack](detail-3.png) · [Blood tonic](detail-4.png) · [IV bottle](detail-5.png) · [Yum flask](detail-6.png) · [dropped IV](iv-dropped.png) · [dropped Yum](yum-dropped.png) · [Yum treasure](yum-treasure.png) · [IV swap pedestal](iv-pedestal.png).

## Implementation and checks

`scripts/export_provision_collectibles.py` retains complete original bodies/materials/UVs and authored instance transforms. Uniform fitting adapts existing collectible anchors. Small mesh labels identify grain/dairy/spoilage/blood/healing; a compact tube distinguishes IV Bag. Authored meal contents sit within the intact source gold pan. Source packs are untouched; `assets/pickups/collectible-models/provision-collectibles.manifest.json` records exact parts, hashes and additions.

`CollectibleModels.hpp` maps only the seven selected IDs. Its existing shared producer visitor handles supported loose items and pedestals, including swapped active items and their saved charge/contact state. No new item is enabled in a shop/boss pool. Existing fallback geometry remains if a model fails to load. Native directory staging and seven web-preload entries package the GLBs. CLI wiring adds only the explicit seven-item review and pickup names.

- Native build passes. The staged Renderer/GameTuning/main sources also compile against index-only headers independently of pending batch01 changes. `coin_beggar_delivery`, `temperance_delivery` and `screw_boss_reward` CTests pass.
- `yum_heart` passes53 native healing comparisons,15 charge comparisons and its actual-use/recharge/swap/revisit/floor checks, then fails its older save-migration fixture with **Unexpected data in save**. All267 audited compiler dependencies/direct source fixtures/preset inputs match `d06b1778`; see `yum-fixture-inputs.json`. This is not a passing CTest or a separate historical-binary run. The fixture remains open; no production persistence code was changed.
- Actual Game/Renderer loads all seven models, checks fitting and exact240-step rendered/undrawn state/RNG/preset equality. Capture calls assert rendering does not mutate state. Models and the combined165% view were visually inspected.
- Actual walking/contact checks isolate each food offering and verify once-only +2 half-heart capacity/+4 healing while preserving active charge, pace and damage. Blood Bag retains its existing capacity/healing and +0.3 Speed.
- Actual input activates IV and Yum; held input does not repeat. The old active drops at the swap point, retains charge and prevents immediate swap-back. Leaving/returning recollects it. Existing treasure and dropped-active pedestal displays are covered using a supplied existing Yum pool choice.
- Same-build save/resume, Retry and staged Apply are covered by `game-review.cpp`; exact final results and asset staging hashes are recorded in `verification.json`. This visual review does not certify native selection frequencies or unsupported producer pools.

```sh
python3 docs/reports/first-floor-model-batch-06/integration/run-review.py
ctest --test-dir build --output-on-failure -R '^(yum_heart|temperance_delivery|coin_beggar_delivery|screw_boss_reward)$'
```

## Next and unfinished

This seven-item batch is scoped human-accepted and included in its requested checkpoint. The audit has17 accepted owned-model item displays. Next: candidate previews for the final six. **Six** authored/fallback displays remain for batch07: Sad Onion1, Book of Shadows58, Screw255, Wire Coat Hanger32, Squeezy196 and Cancer trinket39. Their candidate/model choices remain pending.

The earlier gun/Miner01 acceptance and batch01 commit are separate. The Yum legacy-save fixture, recorded Whip fingerprint/Bobby seed-witness/Charger23.3/canyon-shadow failures, broader web/performance checks, cross-build migration and full native first-floor parity remain open.
