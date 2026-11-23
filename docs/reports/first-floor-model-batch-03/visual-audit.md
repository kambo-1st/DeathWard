# Remaining first-floor visual audit

This is a repository consumer audit, not a claim about complete native item support or exhaustive live producer coverage. It covers21 currently supported comparison collectibles and2 trinkets in `assets/mechanics/items.mechanics`; legacy My Shadow/Skatole/1up and custom DeathWard items are outside this count. Full machine/shop/treasure pool acceptance is a separate task.

**All 23 bounded item presentations now use owned models.** All 23 have scoped human appearance acceptance, including [batch07's selected six](../first-floor-model-batch-07/integration/README.md), included in the requested checkpoint. Blue attack helpers remain a separate actor path.

The final13 were scheduled in [two deliveries of seven and six](../first-floor-model-batch-06/README.md). Batch06 is accepted and committed as `d176e892`; batch07 selected all A.

| Group | Current presentation | Recommendation |
| --- | --- | --- |
| Mom's Coin Purse195 | Complete owned case with pill badge | Integrated and scoped appearance accepted |
| Whip Worm27 | Owned coiled rope | Integrated and scoped appearance accepted |
| Cricket's Head4 | Owned cattle-skull relic | Integrated and scoped appearance accepted |
| Mom's Eye55 | Owned lamp with two-sided eye badge | Batch04 scoped appearance accepted |
| The Sad Onion1 | Owned vegetable bulb with neck/leaves/tear | Batch07 scoped appearance accepted |
| Halo of Flies10 | Mint owned bumblebee pair and orbiters | Batch04 scoped appearance accepted |
| Blue-fly helpers | Smaller blue owned honeybees | Batch04 scoped appearance accepted |
| Book of Shadows58 | Owned rolled ward scroll with seal | Batch07 scoped appearance accepted |
| Yum Heart45 | Owned green healing flask, including swapped active drops | Batch06 scoped appearance accepted |
| Breakfast25 | Owned Town tonic bottle with heart label | Batch05 scoped appearance accepted |
| Lunch22/Dinner23/Dessert24/Rotten Meat26 | Owned provision sack, camp bowl, milk can and worn ration sack | Batch06 scoped appearance accepted |
| Screw255, Wire Coat Hanger32 | Owned assembled hardware bolt / saddle stirrup | Batch07 scoped appearance accepted |
| Steam Sale64, BOGO Bombs250 | Owned cash register / TNT box with effect badges, shared across producers | Batch05 scoped appearance accepted |
| Blood Bag119, IV Bag135 | Owned blood tonic / infusion bottle with tube, including active drops | Batch06 scoped appearance accepted |
| Squeezy196 | Owned static rabbit toy | Batch07 scoped appearance accepted |
| Cancer trinket39 | Owned static crab charm | Batch07 scoped appearance accepted |

Loose heart/coin/dynamite/pill/card pickup cues and HUD glyphs are outside the23-item count. Existing asset-backed chest/key/battery/grab-bag/cart/coin machine/campfire/mine props and the accepted coffin/blood pump remain. Item art decisions do not authorize names, effects, pools, geometry or balance changes.

Selected replacements must retain all existing acquisition/price/stat/drop/save behavior, accepted controls and tuning, and use consistent mesh fitting in every supported producer. Subsequent selected batches03–07 are integrated and scoped human-accepted. The reported Bobby/Princess Charger/canyon-shadow regressions were resolved through test-fixture corrections in `6cc46964`. A [2026-11-23 code audit](../first-floor-secondary-models/coverage.md#visuals-outside-the-completed-replacement-scope) records remaining procedural pickup/prop/hazard paths outside this 23-item count. Subsequent batch08 props are human-accepted and batch09 loose pickups are integrated and scoped human-accepted; further choices remain unselected; optimization is deferred, and browser/native-parity/cross-build gaps remain open.
