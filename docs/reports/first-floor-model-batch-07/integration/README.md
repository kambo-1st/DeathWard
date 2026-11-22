# Final six selected models in the main game

User selection: **all A**, recorded in [selection.json](../selection.json). Five collectibles and one trinket now use the selected owned assets through the existing shared display path.

| Existing item | Selected appearance | Existing behavior retained |
| --- | --- | --- |
| Sad Onion 1 | Vegetable bulb with leaves and tear mark | Ordinary Tears contribution |
| Book of Shadows 58 | Rolled ward scroll with seal | Three-charge active; existing protection duration/recharge |
| Screw 255 | Bolt assembled from two machine parts | Tears and Shot Speed |
| Wire Coat Hanger 32 | Saddle stirrup charm | Ordinary Tears contribution |
| Squeezy 196 | Static rabbit toy | Tears; two physical soul-heart pickups |
| Cancer trinket 39 | Static crab charm | Held Tears bonus; ordinary drop/swap rules |

Names, source values, item pools, prices, collision, controls, eight-direction firing, universal dodge and the complete accepted 165% preset are unchanged. Rabbit/crab are static item representations, not new animal actors. Item acquisition still changes the existing stats: base movement and shooting have not been retuned.

## Short human check

The review starts paused in **seed 2, displayed room 1**, with three full red hearts, no pre-owned items and no extra currency. Press Escape and walk over the six labelled pickups. Inspect their size and readability at 165% zoom.

- The bulb, bolt and stirrup retain their passive stat effects.
- The rabbit produces two blue hearts; collect them normally.
- The scroll is Book of Shadows. Press **C** with the supplied preset to use its protection. It starts fully charged for this review.
- The crab occupies the trinket slot. Press **U** to drop it; walk away and return to collect it again.

Retry restores the six pickups. Map edits remain staged until Apply. Apply clears review pickups while retaining the owned build, active slot, trinket and current health. Small rooms may omit a fixture that cannot fit completely; resizing remains available.

```sh
./build/deathward --expedition --seed 2 --review-final-models --mute --balance-preset docs/reports/isaac-first-floor-parity/d14a37-yellow-plate/baseline-export.json --save /home/kambo/.local/share/deathward/reviews/first-floor-model-batch-07/campaign.save
```

The prepared save resumes paused. `interactive-launch.json` records the launch and hashes; preparation refuses to overwrite an existing save.

[Combined room](entry.png) · [bulb](detail-0.png) · [scroll](detail-1.png) · [bolt](detail-2.png) · [stirrup](detail-3.png) · [rabbit](detail-4.png) · [crab](detail-5.png) · [rabbit's soul hearts](squeezy-hearts.png) · [active protection](ward-active.png) · [dropped scroll](ward-dropped.png) · [dropped crab](crab-dropped.png) · [swapped crab](crab-swapped.png) · [treasure scroll](ward-treasure.png) · [dropped pedestal scroll](ward-pedestal.png) · [boss bolt](bolt-boss-reward.png).

## Implementation and evidence

`scripts/export_final_collectibles.py` rebuilds the retained candidate sources, preserves selected original component/prefab geometry and materials, and fits them to existing item anchors. The bulb gains a connected neck/leaves and tear marks; the scroll gains a ward seal; the bolt gains a head slot. The rabbit, crab and stirrup retain their original shapes without extra geometry. `assets/pickups/collectible-models/final-collectibles.manifest.json` records source/output hashes, transformations and authored additions. Source pack files are untouched.

`CollectibleModels.hpp` maps only the six selected typed IDs. Existing shared rendering covers their supported treasure, shop, boss-reward, spawned-pickup, active-drop and trinket paths, with scene lighting and shadows. Source item eligibility is unchanged; model support does not add an item to a pool. Existing fallback art remains for load failure. Native directory staging and six web-preload declarations include the assets; a browser build was not run.

- Native build passes. Six runtime asset hashes match staged copies and recorded outputs.
- Four CTests pass: `book_of_shadows`, `squeezy_delivery`, `wire_coat_hanger_delivery`, `screw_boss_reward`.
- `cancer_trinket` passes native arithmetic, appearance gates, slot/drop/swap/revisit/Apply/floor lifecycle and natural producer cases, then fails its legacy-save migration fixture with **Invalid save collection size**. All 271 audited compiler dependencies and direct source fixtures match accepted commit `d176e892`; see `cancer-fixture-inputs.json`. This is an unchanged-input failure, not a passing suite or a historical binary rerun. No persistence code was changed.
- Actual Game/Renderer checks load and fit all six models, compare 240 simulation steps with and without rendering, and assert captures never mutate complete gameplay/RNG/preset state.
- Real click/contact collection preserves passive stats and once-only acquisition. The rabbit admits two physical soul hearts, which heal four soul half-units through ordinary contact. Ward activation, held-input protection, active swap/drop and spent-charge recollection pass. Crab collection, drop, contact gating, recollection and swap with Whip Worm pass.
- Existing Book treasure, dropped-active pedestal and Screw boss-reward consumers are exercised. These supplied producer checks are not frequency/pool acceptance.
- Current-game save/resume retains active protection, charge and complete state exactly. Retry restores the fixture and preset; staged Apply retains all six owned effects/slots without replaying delivered gifts. A subsequent same-build save/resume passes.

```sh
python3 docs/reports/first-floor-model-batch-07/integration/run-review.py
ctest --test-dir build --output-on-failure -R '^(squeezy_delivery|wire_coat_hanger_delivery|screw_boss_reward|cancer_trinket|book_of_shadows)$'
```

## Next and unfinished

All 23 bounded collectible/trinket presentations now have owned models enabled. All 23 have scoped human appearance acceptance; these final six are now scoped human-accepted and included in the requested model checkpoint. This is visual coverage, not full first-floor/native-parity completion.

The user also explicitly accepted the earlier mounted gun and Miner01; their batch joins this checkpoint with the previously accepted Cape buffalo. The Cancer legacy-save fixture, previous Yum/Whip/Bobby/Charger/canyon regression gaps, broader performance/web checks, cross-build migration and full native parity remain unresolved.
