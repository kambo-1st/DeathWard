# Remaining first-floor visual audit

This is a repository consumer audit, not a claim about complete native item support or exhaustive live producer coverage. It covers21 currently supported comparison collectibles and2 trinkets in `assets/mechanics/items.mechanics`; legacy My Shadow/Skatole/1up and custom DeathWard items are outside this count. Full machine/shop/treasure pool acceptance is a separate task.

**Ten of these23 item presentations now use owned models:** seven accepted displays (eagle8, key343, medicine case195, rope27, cattle skull4, eye lamp55 and mint bee pair10), plus the accepted TNT box250, tonic25 and register64. The other13 use authored primitives or generic fallbacks. Blue attack helpers are a separate actor path. See [batch05 integration](../first-floor-model-batch-05/integration/README.md).

| Group | Current presentation | Recommendation |
| --- | --- | --- |
| Mom's Coin Purse195 | Complete owned case with pill badge | Integrated and scoped appearance accepted |
| Whip Worm27 | Owned coiled rope | Integrated and scoped appearance accepted |
| Cricket's Head4 | Owned cattle-skull relic | Integrated and scoped appearance accepted |
| Mom's Eye55 | Owned lamp with two-sided eye badge | Batch04 scoped appearance accepted |
| The Sad Onion1 | Handmade onion | Keep recognizable bulb until an appropriate owned part or an explicitly approved alternative is identified; vegetable crates are combined meshes, not isolated onion assets |
| Halo of Flies10 | Mint owned bumblebee pair and orbiters | Batch04 scoped appearance accepted |
| Blue-fly helpers | Smaller blue owned honeybees | Batch04 scoped appearance accepted |
| Book of Shadows58, Yum Heart45 | Handmade book/heart on pedestal, generic spawned forms | Preserve recognizable symbols; unify item presentation across producers before claiming complete visual coverage |
| Breakfast25 | Owned Town tonic bottle with heart label | Batch05 scoped appearance accepted |
| Lunch22/Dinner23/Dessert24/Rotten Meat26 | Handmade provision tins | Distinct food cues remain a visual decision |
| Screw255, Wire Coat Hanger32 | Dedicated procedural metal shapes | Retain clear shapes unless a suitable owned asset is selected |
| Steam Sale64, BOGO Bombs250 | Owned cash register / TNT box with effect badges, shared across producers | Batch05 scoped appearance accepted |
| Blood Bag119, IV Bag135 | Generic red parcel; IV pole addition | Future medical item presentation; do not reuse the pump itself as the item |
| Squeezy196 | Handmade stress-toy face | Candidate decision remains; behavior unchanged |
| Cancer trinket39 | Brass double-scroll charm | Retain pending explicit choice |

Loose heart/coin/dynamite/pill/card pickup cues and HUD glyphs are outside the23-item count. Existing asset-backed chest/key/battery/grab-bag/cart/coin machine/campfire/mine props and the accepted coffin/blood pump remain. Item art decisions do not authorize names, effects, pools, geometry or balance changes.

The three proposed replacements must retain all existing acquisition/price/stat/drop/save behavior, accepted controls and tuning, and use consistent mesh fitting in every supported producer. The initial audit did not change production consumers. Subsequent selected batches03–05 are integrated; batch05 is scoped human-accepted. Remaining visual work, existing Bobby witness/Princess Charger/canyon-shadow regressions, web/performance/native parity and cross-build save migration stay open.
