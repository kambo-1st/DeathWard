# D14a.31 — ordinary coin-beggar destruction

Selected by the user on2026-11-21 ("lest go!"). Accepted D14a.30 is committed as `bd64a966`. Main-game implementation and developer verification pass. The user accepted the scoped playtest ("nice commit and contonue") and requested its commit; see human-acceptance.json.

Ordinary dynamite now kills a living coin beggar and immediately removes his physical body. Ordinary bullets do not. An unpaid donation animation cannot produce a later gift after destruction; already resolved gifts remain. Destruction resolves drops exactly once. Repeated explosions, leaving/re-entering, or later tuning changes cannot reroll them or resurrect the actor. A small discarded hat is visual debris without collision.

## Source evidence

Pinned installed Repentance1.7.9b executable SHA256 `04469d0c3d3581936fcf85bea5f9f4f3a65b2ccf96b36310456c9626bac36dc6`.

`capture-beggar-explosions.py` executes90 source damage/state gates,4,102 ordered destruction results and eight floor-flag updates. The explosion bit is required and the damage amount does not control destruction; the existing destroyed state is rejected. Native removal records flag bit0 at game+0x1822c. DeathWard records `floorBeggarDestroyed`; only the native bit update is verified here, not its reset or eligibility consumers. Apply and next-floor generation reset the DeathWard floor state. Future angel/devil eligibility consumers remain outside this delivery.

Destruction uses its own selector: a1-in5 branch requests a trinket or pill, then sequential1% ordinary/golden chest gates, otherwise mixed coin/heart/key/bomb batches with the source draw order and heart-driven batch reduction. Original numeric decisions, variants and pickup seeds are compared directly. Relevant trinket modifiers are supplied absent; throwing placement and actor factory calls are hosted. The accepted beggar RNG history uses shifts1/11/6; initial native actor RNG setup remains unverified. Do not claim full native initialization, modifier, collision or factory acceptance.

The existing bounded trinket pool(Whip Worm27/Cancer39), pill color/effect system, ordinary/golden chests and ordinary pickup subtype resolution admit physical drops. These remain the documented partial profile/pool adapters; no broader item catalog is added. Golden keys and armed/golden bomb subtypes use their established actors when resolved.

## Configuration and persistence

TUNING → REWARDS → LAYOUTS → COIN BEGGAR → DESTRUCTION provides independent destruction/drop switches and labeled test outcomes. Default behavior uses source decisions. Changes affect future explosions; a resolved drop retains its type/subtype/seed despite later edits or capacity/placement delays. The destruction reset does not change donation controls, and the donation reset does not change destruction controls.

Schema73 exports/loads/remembers the additional fields within `coin_beggar`; schema72 and earlier presets migrate to source defaults. All accepted player, shooting, enemy, map and view settings must remain unchanged. Paid-cycle state, source actors and destroyed state persist through ordinary revisits. Apply deliberately resets floor actors while retaining tuning/build and already resolved queued rewards, including those still held behind a full queue. Next floors and retry retain configuration and start fresh floor flags/actors. Configuration persistence is separate from full live-game saves.

## Verification

Build, eight focused CTest suites and actual Game/Renderer pass. Actual Simulation matches4,102 native ordered destruction results plus90 source gates/eight flag updates. Tests cover every category, all actor phases, zero-damage and repeated blasts, pre-blast cover, canceled/unaffected donation boundaries, physical collection, deferred placement/capacity, three generated sizes, revisit, Apply and next-floor state, schema72→73 migration and invalid atomic export. The rendered check covers mine reveal/WASD travel, actual inventory dynamite, unforced source heart/key drops, collecting the key, revisit, mouse controls, export, loading changed settings, Apply, retry and remembered startup. All previous user values, including165% zoom, remain unchanged; only three destruction fields are added. See validation.json and the logs.

This check exposed a live-load omission inherited from D14a.30: the parsed coin_beggar object was not copied into the live preset. It now is, and the regression resets both donation and destruction settings before reloading. Visual inspection also caught overlapping heart/key placement; both the beggar queue and the shared heart/coin placement now respect existing pickup footprints. Three generated room tests check mixed-drop separation.

## Human check

Reveal the mine with dynamite and enter. Place dynamite near the seated beggar, then retreat. Collect usable drops and leave/re-enter: the beggar remains gone, the old spot is walkable, and drops do not repeat. Retry after death is available. Player settings and165% zoom are retained.

## Unfinished

Full native destruction/drop acceptance; full item/card/trinket/pill/profile/modifier/factory/RNG/physics/scheduler/live-save equivalence. Floor-flag consumers, map-revealing artifact, remaining special rooms and coherent full-floor integration remain open. Pixel/performance work stays deferred.

## Run the interactive review

```sh
build/deathward --expedition --seed 159 --review-beggar-explosions --mute --balance-preset /home/kambo/.local/share/deathward/reviews/first-floor-d14a31/campaign.save.balance/export.json --save /home/kambo/.local/share/deathward/reviews/first-floor-d14a31/interactive-review/campaign.save
```

This seed naturally produces a heart and key when the untouched beggar is bombed. At full red health the heart remains on the ground; the key can be collected. No forced reward or test money is added. The review clears only the surface approach, as the accepted hidden-mine review does. Next proposed after acceptance: commit this checkpoint, then the recorded sacrifice-room dependency before the coherent full-floor walkthrough. Broader catalog expansion remains separate.
