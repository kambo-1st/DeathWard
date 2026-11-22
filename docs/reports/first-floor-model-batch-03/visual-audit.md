# Remaining first-floor visual audit

This is a repository consumer audit, not a claim about complete native item support or exhaustive live producer coverage. It covers21 currently supported comparison collectibles and2 trinkets in `assets/mechanics/items.mechanics`; legacy My Shadow/Skatole/1up and custom DeathWard items are outside this count. Full machine/shop/treasure pool acceptance is a separate task.

**Five of these23 item presentations now use owned models:** accepted Brother Bobby8 (eagle) and Latch Key343 (key), plus selected medicine case195, rope27 and cattle-skull relic4 (scoped appearance accepted). The other18 use authored primitives or generic fallbacks. Readable symbols can be retained by choice.

| Group | Current presentation | Recommendation |
| --- | --- | --- |
| Mom's Coin Purse195 | Handmade purse in shop; generic spawned-item display | Next candidate: owned compact case or sack, with pill cue and consistent producer rendering |
| Whip Worm27 | Handmade leather coil | Next candidate: owned coiled rope; verify small-size readability |
| Cricket's Head4 | Handmade head on treasure pedestal; generic spawned-item display | Next candidate: owned cattle-skull relic or moose trophy |
| Mom's Eye55 | Falls through the treasure's generic onion shape | Dedicated eye/rear-vision visual needed; no correction implemented in this audit |
| The Sad Onion1 | Handmade onion | Keep recognizable bulb until an appropriate owned part or an explicitly approved alternative is identified; vegetable crates are combined meshes, not isolated onion assets |
| Halo of Flies10 | Primitive fly pair plus procedural orbiting actors | Future friendly-fly model batch; preserve orbit/block/contact geometry and distinguish enemy bees |
| Blue-fly helpers | Primitive blue bodies/wings | Future helper-fly presentation; separate runtime path from enemy models |
| Book of Shadows58, Yum Heart45 | Handmade book/heart on pedestal, generic spawned forms | Preserve recognizable symbols; unify item presentation across producers before claiming complete visual coverage |
| Breakfast25; Lunch22/Dinner23/Dessert24/Rotten Meat26 | Handmade provision tins | Low priority; distinct food cues are a decision, not automatically missing mechanics |
| Screw255, Wire Coat Hanger32 | Dedicated procedural metal shapes | Retain clear shapes unless a suitable owned asset is selected |
| Steam Sale64, BOGO Bombs250 | Price tag / paired dynamite on brass card; some generic spawned forms | Preserve discount/dynamite readability; review producer consistency |
| Blood Bag119, IV Bag135 | Generic red parcel; IV pole addition | Future medical item presentation; do not reuse the pump itself as the item |
| Squeezy196 | Handmade stress-toy face | Candidate decision remains; behavior unchanged |
| Cancer trinket39 | Brass double-scroll charm | Retain pending explicit choice |

Loose heart/coin/dynamite/pill/card pickup cues and HUD glyphs are outside the23-item count. Existing asset-backed chest/key/battery/grab-bag/cart/coin machine/campfire/mine props and the accepted coffin/blood pump remain. Item art decisions do not authorize names, effects, pools, geometry or balance changes.

The three proposed replacements must retain all existing acquisition/price/stat/drop/save behavior, accepted controls and tuning, and use consistent mesh fitting in every supported producer. The initial audit did not change production consumers. The subsequent A/A/A selection is now integrated; see `integration/README.md`. Remaining visual work, existing Bobby witness/Princess Charger/canyon-shadow regressions, web/performance/native parity and cross-build save migration stay open.
