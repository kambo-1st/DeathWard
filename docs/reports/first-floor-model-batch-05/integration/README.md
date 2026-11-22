# TNT box, tonic bottle and sale register in the main game

Selected **B-A/F-B/S-A** with **“A/B/A”**. The three owned models are enabled through the shared collectible renderer. Build, three focused suites and actual Game/Renderer interaction checks pass. The user accepted the main-game review and requested this checkpoint; see `../human-acceptance.json`.

## Short human check

The main game opens paused in seed2/displayed room1, with three full red hearts and the complete unchanged165% preset. Press Escape to resume and walk over the three labelled test pickups:

- **TNT box:** BOGO Bombs; future ordinary single-dynamite pickups become doubles. Existing pickups retain their original quantity.
- **Heart-labelled tonic:** Breakfast; adds one red-heart container and heals up to two hearts. It remains a passive collectible and keeps the active-item slot.
- **Cash register:** Steam Sale; applies the existing shop discount. It is a pickup, not a new interactive machine.

No effects, items, money or extra dynamite are granted before acquisition. These extra pickups exist only in the explicit CLI review. The same models appear in ordinary producers. Retry restores the normal-health review; map changes remain staged until Apply. Apply resets the fixture floor pickups while retaining the owned build and health.

```sh
./build/deathward --expedition --seed 2 --review-supply-models --mute --balance-preset docs/reports/isaac-first-floor-parity/d14a37-yellow-plate/baseline-export.json --save /home/kambo/.local/share/deathward/reviews/first-floor-model-batch-05/campaign.save
```

An existing save resumes. `interactive-launch.json` records the prepared paused handoff and binary hash; preparation refuses to overwrite an existing save. The exact handoff command uses its prepared saved preset.

[Entry](entry.png) · [TNT detail](detail-0.png) · [tonic detail](detail-1.png) · [register detail](detail-2.png) · [BOGO shop](bogo-shop.png) · [register shop](sale-shop.png) · [tonic boss pedestal](tonic-boss-pedestal.png).

## Implementation and verification

`scripts/export_supply_collectibles.py` preserves complete original Frontier TNT-box and Town bottle05/register geometry, UVs and materials. Uniform fitting retains the existing item anchors. Small authored mesh badges identify the paired dynamite, health and discount effects. Source packs are unchanged; `supply-collectibles.manifest.json` records the exact parts, transforms and hashes. No raster generation or image editing is involved.

`CollectibleModels.hpp` adds only exact collectible IDs250/25/64. The existing shared visitor covers treasure/boss pedestals, ordinary/upgraded shops and spawned collectibles, including the existing boss-reward admission gate. Models use scene light/depth passes; original fallback primitives remain if loading fails. The existing native asset directory staging and three new web preload entries package the models. No Simulation rules, tuning fields, schema, prices, source values or controls changed.

- Native build and `source_shop_collectibles`, `source_shop_stock`, `screw_boss_reward` CTests pass. The staged Renderer/GameTuning/main sources also compile against index-only headers, independently of the pending batch01 working changes.
- Actual Game/Renderer loads all three models with bounded fitting and unchanged unselected identities. Detailed models,165% entry, ordinary/upgraded shops and the boss pedestal were visually inspected.
- 240 Simulation steps match an undrawn clone exactly, including serialized state/RNG/presets; every Game capture verifies that drawing changes no gameplay state.
- Actual click/contact pickup tests preserve once-only acquisition. The tonic adds2 half-heart capacity and heals4 half-hearts while preserving the active item, movement and damage. Existing single-bomb actors remain single; a new ordinary actor becomes double and pays2 once. Register pickup retains the existing15→7 and5→3 ordinary price rules.
- Four real shop-purchase cases cover BOGO/Sale at ordinary and upgraded shop levels, with exact original prices and once-only acquisition. Existing fixed offering/level controls expose these branches; this is not native selection-frequency acceptance.
- A supplied Breakfast boss-reward choice remains unavailable during combat. A harness-only clear exposes the real admitted pedestal, then ordinary collection pays once. This checks admission/rendering/collection, not a new full live boss-defeat acceptance.
- Same-build save/resume, fresh normal-health Retry and staged Apply retain their established boundaries and the complete preset. Three runtime asset hashes match their source outputs.

```sh
python3 docs/reports/first-floor-model-batch-05/integration/run-review.py
ctest --test-dir build --output-on-failure -R '^(source_shop_collectibles|source_shop_stock|screw_boss_reward)$'
```

## Next and unfinished

This selected batch is human-accepted and included in its requested checkpoint. The bounded21-collectible/two-trinket audit now has10 accepted asset-backed displays and13 authored/fallback displays. Next proposed work: owned-pack candidates for another three items; no additional model choice or mechanics change is selected.

Earlier gun/Miner01 acceptance and batch01 commit remain separate; Cape buffalo is accepted. Recorded Whip content-fingerprint/Bobby seed-witness/Charger23.3/canyon-shadow failures, broader performance/web checks, cross-build migration and full native/first-floor parity remain open. These focused passes do not close those unrelated gaps.
