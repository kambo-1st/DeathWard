# Remaining first-floor visual audit

This is a repository consumer audit, not a claim about complete native item support or exhaustive live producer coverage. It covers21 currently supported comparison collectibles and2 trinkets in `assets/mechanics/items.mechanics`; legacy My Shadow/Skatole/1up and custom DeathWard items are outside this count. Full machine/shop/treasure pool acceptance is a separate task.

**Seventeen of these23 item presentations now use owned models:**10 accepted from earlier batches, plus the seven human-accepted provision/medical displays in [batch06](../first-floor-model-batch-06/integration/README.md). Six remain authored/fallback for batch07. Blue attack helpers are a separate actor path.

The remaining13 are now scheduled in [two deliveries of seven and six](../first-floor-model-batch-06/README.md). Batch06 is enabled and scoped human-accepted; batch07 choices remain pending.

| Group | Current presentation | Recommendation |
| --- | --- | --- |
| Mom's Coin Purse195 | Complete owned case with pill badge | Integrated and scoped appearance accepted |
| Whip Worm27 | Owned coiled rope | Integrated and scoped appearance accepted |
| Cricket's Head4 | Owned cattle-skull relic | Integrated and scoped appearance accepted |
| Mom's Eye55 | Owned lamp with two-sided eye badge | Batch04 scoped appearance accepted |
| The Sad Onion1 | Handmade onion | Keep recognizable bulb until an appropriate owned part or an explicitly approved alternative is identified; vegetable crates are combined meshes, not isolated onion assets |
| Halo of Flies10 | Mint owned bumblebee pair and orbiters | Batch04 scoped appearance accepted |
| Blue-fly helpers | Smaller blue owned honeybees | Batch04 scoped appearance accepted |
| Book of Shadows58 | Handmade book/generic spawned form | Batch07 candidate decision pending |
| Yum Heart45 | Owned green healing flask, including swapped active drops | Batch06 scoped appearance accepted |
| Breakfast25 | Owned Town tonic bottle with heart label | Batch05 scoped appearance accepted |
| Lunch22/Dinner23/Dessert24/Rotten Meat26 | Owned provision sack, camp bowl, milk can and worn ration sack | Batch06 scoped appearance accepted |
| Screw255, Wire Coat Hanger32 | Dedicated procedural metal shapes | Retain clear shapes unless a suitable owned asset is selected |
| Steam Sale64, BOGO Bombs250 | Owned cash register / TNT box with effect badges, shared across producers | Batch05 scoped appearance accepted |
| Blood Bag119, IV Bag135 | Owned blood tonic / infusion bottle with tube, including active drops | Batch06 scoped appearance accepted |
| Squeezy196 | Handmade stress-toy face | Candidate decision remains; behavior unchanged |
| Cancer trinket39 | Brass double-scroll charm | Retain pending explicit choice |

Loose heart/coin/dynamite/pill/card pickup cues and HUD glyphs are outside the23-item count. Existing asset-backed chest/key/battery/grab-bag/cart/coin machine/campfire/mine props and the accepted coffin/blood pump remain. Item art decisions do not authorize names, effects, pools, geometry or balance changes.

The three proposed replacements must retain all existing acquisition/price/stat/drop/save behavior, accepted controls and tuning, and use consistent mesh fitting in every supported producer. The initial audit did not change production consumers. Subsequent selected batches03–05 are integrated; batch05 is scoped human-accepted. Remaining visual work, existing Bobby witness/Princess Charger/canyon-shadow regressions, web/performance/native parity and cross-build save migration stay open.
