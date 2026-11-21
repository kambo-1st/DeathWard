# D14a.30 — ordinary coin beggar in the main game

Scoped main-game playtest accepted, 2026-11-21. Accepted cliff-fitted hidden mines with automatic walk-in travel are committed as `cb204fa9`. This next selected dependency adds ordinary coin beggar6.4.0, the first source slot in recorded super-secret8.14.20, beside the existing blood machine. The user accepted the playtest ("nice it works, whats next?"). This checkpoint is committed as `bd64a966`; full native equivalence remains open. See `human-acceptance.json`.

The player walks up to donate one coin, steps away to stop, and collects physical gifts. A collectible gift makes the traveler depart. The original source cells and singleton seed order are retained: beggar(4,3)/ordinal0, blood machine(8,3)/ordinal1. Both use the existing uniform canyon placement. No surface entrance or minimap disclosure is added.

TUNING → REWARDS → LAYOUTS → COIN BEGGAR changes donation availability, cost in single-coin steps, animation speed in5% steps and explicitly labeled testing outcomes. Edits affect the next donation; a paid cycle retains its settings. Schema72 exports/loads/remembers these controls, migrating1–71 with the source default. Apply resets current-floor actors while retaining settings/build/pool history; retry starts fresh actors with applied settings. Existing map edits remain staged. The accepted player/enemy/shooting/map/view values must remain unchanged.

## Source evidence and bounded adapters

Pinned installed Repentance1.7.9b executable SHA256: `04469d0c3d3581936fcf85bea5f9f4f3a65b2ccf96b36310456c9626bac36dc6`.

- `capture-coin-beggar.py`: 3,619 original donation-counter decisions, 517 reward category/food/seed/departure decisions, 15 supplied contact gates and five payment requests. Bumbo/alternate pools/modifier gates are off. Contact/cosmetic throwing/factory and pool result endpoints are hosted.
- `capture-beggar-pool.py`: 414 original numeric pool kernels with the six supplied eligible items22/23/24/25/26/195. Weight1/decrease.5/remove.1, temporary seen masks and acquisition removal are retained in the bounded pool. The complete source pool contains27 items; this is **not full native pool selection**.
- `extract-beggar-animation.py`: installed animation metadata, no source sprite art. At30fps: PayNothing28, PayPrize28, Prize31 with reward event28, Teleport22 with disappearance event13. DeathWard uses an explicit active-room clock; full source animation scheduler equivalence is unverified.
- `source-food-pool.json`: preserved XML gives all five food items `maxhearts=2`, `hearts=4`. They use the existing Breakfast health-grant path: one full red-heart container, up to two full red hearts healed. Other player stats/controls stay unchanged.

The source donation counter increases per coin. Three independent draws(4,4,2) set its comparison threshold; a successful decision resets the counter to2 or3. The later Prize event independently selects heart/key/bomb, food/card, or pool10. Do not replace this with one fixed percentage per coin.

Physical appearance, contact/placement, room clock, initial actor RNG/counter state and bounded item eligibility are canyon adapters. Ordinary heart/key/bomb subtype resolution reuses the existing supported source profile. The card category uses the sole currently supported Temperance card; native card subtype selection is **not reproduced**. The original editable seated frontier traveler and food tins use game-native procedural geometry.

## Verification

Build and seven focused CTest suites pass. Actual Simulation matches3,619 native donation decisions,517 reward decisions and414 supported pool kernels. All payout categories, paid-cycle snapshots, physical contact/food collection/departure collision, three generated sizes, inactive-room/revisit preservation, Apply/next-floor retention and schema71→72 migration/invalid rejection pass. Actual Game/Renderer verifies bomb discovery, WASD mine travel, contact donation, return/revisit, mouse tuning, export/load/Apply/retry and fresh remembered startup. Captured images were inspected. All74 earlier user fields, including165% zoom, remain unchanged; only coin_beggar is added. An actual review retry exposed accumulating test funds; it now tops up to20 instead. See validation.json and the captured logs.

## Short human check

The review starts by the accepted concealed mine with at least20 explicitly labeled test coins and normal health. Bomb ahead, retreat, then walk through the revealed opening. Walk up to the seated traveler to donate; step away to stop. Gifts appear beside him and food/collectible gifts end donations. The blood machine remains the separate health-donation actor. Default source outcomes can take several coins.

## Unfinished

Unverified actor/reward/profile edge cases; beggar explosion/destruction/drop behavior; the remaining21 pool items and full card pool; native factory/profile/modifier/global pool/physics/scheduler/live-save equivalence. The map-revealing artifact, remaining special rooms and coherent complete-floor integration remain open. This checkpoint does not mark D14a or complete8.14.20 native behavior accepted. Pixel/performance work stays deferred.

## Run the interactive review again

```sh
build/deathward --expedition --seed 159 --review-coin-beggar --mute --balance-preset /home/kambo/.local/share/deathward/reviews/first-floor-d14a30/campaign.save.balance/export.json --save /home/kambo/.local/share/deathward/reviews/first-floor-d14a30/interactive-review/campaign.save
```

The review only adds enough test funds to reach20; it does not add another20 on every retry. Ordinary expeditions receive no test money. Both source actors are enabled in compatible ordinary generated super-secret rooms.

## Next proposed delivery

Commit this accepted checkpoint, then D14a.31: verify and implement ordinary beggar explosion/destruction/drop behavior in the main game, with live/export/load controls and a short bomb/collect/revisit check. This status request does not select the next implementation. Broader collectible expansion stays separate from the remaining special-room and complete-floor work.

D14a.31 follow-up: its stronger changed-value reload check found and fixed a live-load omission for coin_beggar. D14a.30 export/CLI/remembered values were present, but Load failed to copy them into the live preset. Both donation and destruction controls now reload correctly; see the D14a.31 report.
