# Tuning migration: complete setting/help catalogue

Design copy, 2026-12-13. Companion to [the migration plan](override_editor_tuning_migration.md).

Coverage: 141 serialized leaf settings from the current version-75 balance export,
plus the existing extra-dynamite override: **142 fields accounted for**. These
are not 142 visible rows: boss flags and room bounds combine into named controls.

T01–T04 implement every balance leaf below, including Items and Shops & services;
see the [T04 report](reports/short-development/tuning-t04/README.md). The actual
registry supplies consumer-checked help. T05 adds seven separate stored View
preferences (eight controls), documented below.
T04 clarifications: item eligibility is captured at new golden-chest birth; enabled
battery/bag controls gate collection/purchase, not stock creation; golden-key bag
drops can remain pending while disabled. Paid service cycles keep their selected
rules. Offering controls are read-only and disabled in short development.
Current values, mode eligibility, ranges and limits must come from the live game
and its validators. Do not copy reference defaults or an old exported preset
over the accepted baseline. Apply timing means *after explicit Apply*, never typing.

Each control also gets the baseline/applied/draft values, limits, small step,
dependencies and reset behavior specified in the main plan. Internal field IDs
below are for implementation/search coverage; the visible UI uses the plain labels.

Forced outcome controls use named TEST choices in their relevant groups, with
a persistent warning and group-qualified Review entries. They remain searchable. No setting is allowed to become a no-op placeholder.

## Player & weapons

### Movement and shooting

| Setting / stored field | Unit or control | Explanation | Takes effect |
| --- | --- | --- | --- |
| **Movement speed**<br>`player_speed` | Speed stat | How quickly the player walks. Higher is faster; it does not change enemy speed or dodge rules. | Next movement step after Apply. |
| **Fire rate**<br>`tears_per_second` | Shots/second | How often the weapon fires before owned-item effects. Higher fires more often; bullet travel speed and range remain separate. | New firing cycles; the current cooldown finishes normally. |
| **Bullet speed**<br>`shot_speed` | Shot-speed stat | How quickly bullets travel. Higher reaches targets sooner without increasing firing rate or maximum range. | New shots; flying bullets retain their speed. |
| **Bullet range**<br>`range_tiles` | Logical tiles | Maximum bullet travel distance before landing. Higher reaches farther without increasing bullet speed. These are adapted gameplay tiles, not screen pixels. | New shots; flying bullets retain their range. |
| **Bullet damage**<br>`player_damage` | Damage stat | Base damage per shot before owned-item effects. Higher reduces the number of hits enemies need; enemy health is separate. | New attacks; flying bullets retain their damage. |
| **Luck**<br>`player_luck` | Luck stat | Changes supported chance-based rewards and item effects. It is not a percentage or a guarantee of loot. Show effective chance where a specific rule exposes one. | Future relevant rolls; existing outcomes stay fixed. |

### Dynamite

| Setting / stored field | Unit or control | Explanation | Takes effect |
| --- | --- | --- | --- |
| **Fuse duration**<br>`inventory_bombs.fuse_multiplier` | Percent + resulting seconds | Time between placing dynamite and its explosion. Higher gives more time to escape; 100% uses the calibrated fuse. | Newly placed charges; lit charges keep their fuse. |
| **Blast radius**<br>`inventory_bombs.radius_multiplier` | Percent + resulting radius | Scales the radius derived from dynamite damage. Higher reaches farther; show the resolved radius alongside damage. | Newly placed charges. |
| **Blast damage**<br>`inventory_bombs.damage` | Damage points | Damage to enemies. This also selects the automatic base radius and automatic self-damage, so show both dependent results. | Newly placed charges. |
| **Self-damage**<br>`inventory_bombs.self_damage_half_hearts` | Automatic or hearts in 0.5 steps | Automatic derives player injury from blast damage. A number explicitly overrides that injury; 0 means no self-damage. | Newly placed charges; existing charges keep their selected damage. |
| **Rocks shield other rocks**<br>`inventory_bombs.rocks_block_blast` | On/off | Enables the historical rock-to-rock shielding comparison. Off lets nearby plain rocks break together; walls still obstruct blasts. | Newly created charges; existing charges retain their selected shielding policy. |

## Enemies

### Common health

| Setting / stored field | Unit or control | Explanation | Takes effect |
| --- | --- | --- | --- |
| **Ordinary enemy health**<br>`regular_health_multiplier` | Percent | Scales regular enemy health. Living enemies retain their remaining-health proportion. Bosses and player hearts are separate. | Living enemies and future spawns after Apply. |

### Enemy-specific controls

| Setting / stored field | Unit or control | Explanation | Takes effect |
| --- | --- | --- | --- |
| **Chaser movement (Gaper)**<br>`gaper_movement_multiplier` | Percent | Changes this pursuer controller only; current momentum settles normally. Higher means faster movement. | Next steering update; preserve current actor state. |
| **Spider movement**<br>`spider_movement_multiplier` | Percent | Changes burst drive without restarting its current target or idle timing. Higher means faster movement. | Next steering update; preserve current actor state. |
| **Waking chaser movement (Frowning Gaper)**<br>`frowning_movement_multiplier` | Percent | Changes this controller without resetting its awakening state or ordinary chasers. Higher means faster movement. | Next steering update; preserve current actor state. |
| **Attacking insect movement (Attack Fly)**<br>`attack_fly_movement_multiplier` | Percent | Changes ordinary attacking insects. Boss-spawned offspring and death-burst insects have separate settings. Higher means faster movement. | Next steering update; preserve current actor state. |
| **Wandering shooter movement (Pooter)**<br>`pooter_movement_multiplier` | Percent | Changes this wandering shooter controller without changing its shot speed or attack delay. Higher means faster movement. | Next steering update; preserve current actor state. |
| **Death-burst insect movement (Full Fly)**<br>`full_fly.movement` | Percent | Changes movement while alive; the death volley has a separate speed setting. Higher means faster movement. | Next steering update; preserve current actor state. |
| **Wandering shooter bullet speed**<br>`pooter_shot_speed_multiplier` | Percent | How fast newly selected shooter attacks travel. Higher means faster bullets, not more frequent attacks. | Next attack; current attacks and flying shots keep their settings. |
| **Wandering shooter attack delay**<br>`pooter_attack_interval_multiplier` | Percent | Time between attacks. Higher means a longer wait and fewer attacks; 50% is half the normal delay. | Next attack scheduling; do not restart a current attack. |
| **Death-burst bullet speed**<br>`full_fly.shot_speed` | Percent | Speed of the bullets released when this enemy dies. Higher makes the death burst spread faster. | New death volleys; already emitted bullets keep their speed. |
| **Burrowing shooter cycle speed**<br>`round_worm.cycle_speed` | Percent | Speed of the hide/emerge/attack cycle. Higher advances phases faster without changing bullet travel speed. | At the next phase boundary. |
| **Burrowing shooter bullet speed**<br>`round_worm.shot_speed` | Percent | Speed of its newly selected attack. Higher makes bullets travel faster, without speeding up the hide/emerge cycle. | At emergence; current attacks retain their settings. |

### Boss tuning

| Setting / stored field | Unit or control | Explanation | Takes effect |
| --- | --- | --- | --- |
| **Jumping boss (Monstro) health**<br>`monstro.health` | Percent | Scales this boss type only. An injured boss keeps the same remaining-health proportion. | Living/resident bosses and future spawns after Apply. |
| **Jumping boss (Monstro) movement**<br>`monstro.movement` | Percent | Changes movement for this boss controller, without switching the boss or restarting its fight. | Live controller updates; preserve current fight state. |
| **Swarm boss (Duke) health**<br>`duke.health` | Percent | Scales this boss type only. An injured boss keeps the same remaining-health proportion. | Living/resident bosses and future spawns after Apply. |
| **Swarm boss (Duke) movement**<br>`duke.movement` | Percent | Changes movement for this boss controller, without switching the boss or restarting its fight. | Live controller updates; preserve current fight state. |
| **Jumping boss bullet speed**<br>`monstro.shot_speed` | Percent | Changes newly selected volleys. Higher means faster bullets. | Next selected volley; current queued volley settings remain. |
| **Swarm boss offspring speed**<br>`duke.fly_speed` | Percent | Changes offspring movement, independently of ordinary attacking insects. Existing offspring velocities and pending birth impulses are adjusted. | Existing offspring and future births after Apply. |

## Rooms

### Size and routes

| Setting / stored field | Unit or control | Explanation | Takes effect |
| --- | --- | --- | --- |
| **Room size scale**<br>`room_size_scale` | Percent; 1-point steps | Scales generated canyon rooms after their nominal size has been selected. Higher makes rooms bigger; this retains the canyon shape system. | Rebuild floor. |
| **Minimum generated room size**<br>`room_min_half_tiles` | Nominal tiles; 2-tile steps or Auto | Lower bound of the size range before Room size scale. Display full tiles, not the stored half-span number. Minimum cannot exceed maximum. | Rebuild floor; pair with maximum and Auto/Custom selector. |
| **Maximum generated room size**<br>`room_max_half_tiles` | Nominal tiles; 2-tile steps or Auto | Upper bound of the size range before Room size scale. Larger allows larger rooms, subject to the existing generator and supported range. | Rebuild floor; pair with minimum. |
| **Connection length**<br>`route_length_scale` | Percent; 1-point steps | Changes the length of routes between rooms. This does not adjust passage width. | Rebuild floor. |

### Contents and doors

| Setting / stored field | Unit or control | Explanation | Takes effect |
| --- | --- | --- | --- |
| **Whole-room content selection**<br>`source_floor_contents` | On/off; comparison option | Uses supported complete room layouts for opening-floor contents. Off selects the older composition path. This is not a switch to rectangular Isaac room geometry. | Rebuild floor. |
| **Recorded combat formations**<br>`source_combat_room` | On/off; comparison option | Enables the supported opening-floor recorded combat formations in compatible rooms. Explain interaction with whole-room contents and layout controls. | Rebuild floor. |
| **Preplaced pickup layouts**<br>`room_heart_layouts` | Off / Supported layouts / Full-and-half test | Selects preplaced pickup/layout content, including supported coins, keys, chests and obstacles. The historical field name mentions hearts but its scope is broader. The test pair forces a fixture. | Rebuild floor; distinct from rewards after clearing. |
| **Breakable-prop layouts**<br>`room_props.layouts` | Legacy / Supported layouts / Test both | Selects supported fire and breakable pile placements. Test both inserts the existing review arrangement; it is not a random spawn chance. | Rebuild floor. |
| **Fire contact damage**<br>`room_props.fire_damage_half_hearts` | Hearts; 0.5 steps | Player health lost on ordinary fire contact. Breakable piles remain harmless on contact. | Future fire hits. |
| **Breakable destruction drops**<br>`room_props.rewards` | On/off | Allows normal rewards from future destruction of supported breakables. It does not refill destroyed props or reroll earlier drops. | Future destructions. |
| **Room-lock policy**<br>`source_room_locks` | Current rules / Legacy comparison | Chooses the existing stage-dependent lock policy. Does not change the canyon connection shapes. | Rebuild floor. |
| **Keys per locked door**<br>`keyed_door_cost` | Whole keys | How many ordinary keys opening a locked door costs. Zero is an intentional free-door experiment; existing open doors stay open. | Future unlocking attempts. |
| **Treasure reward style**<br>`source_treasure_upgrade` | Collectible pedestal / Legacy choices | Chooses the supported single collectible reward or the older relic-choice presentation. Does not grant an item on Apply. | Rebuild floor. |

### Special rooms and boss selection

| Setting / stored field | Unit or control | Explanation | Takes effect |
| --- | --- | --- | --- |
| **Hidden mine-room access**<br>`source_secret_rooms` | On/off | Enables supported secret-room generation/access. Entrances remain hidden until discovered through the normal dynamite mechanic. | Rebuild floor. |
| **Second hidden-room access**<br>`source_super_secret_rooms` | On/off | Enables the supported second hidden-room category and its contents. It does not reveal the room automatically. | Rebuild floor. |
| **Offering-room generation**<br>`source_sacrifice_rooms` | On/off; mode status | Controls offering-room generation in modes that support it. GDS restrictions remain in effect; show Disabled in GDS instead of a misleading active control. | Rebuild floor in supported modes; no automatic GDS re-enable. |
| **Boss selection: seeded pool**<br>`seeded_bosses` | Part of one Boss selection dropdown | Chooses the currently supported seeded opening-boss pool. Display the boss selected by the current seed when known. | Rebuild floor. |
| **Boss selection: jumping boss**<br>`monstro.enabled` | Part of one Boss selection dropdown | Selects the supported fixed jumping boss. Resolve the mutually exclusive boss flags together. | Rebuild floor. |
| **Boss selection: swarm boss**<br>`duke.enabled` | Part of one Boss selection dropdown | Selects the supported fixed swarm boss. Include the existing broader floor-pool choice without resurrecting retired bosses. | Rebuild floor. |
| **Boss reward**<br>`boss_reward_item` | Named supported items | Selects the existing supported boss reward. Use Prairie Tonic / Gunsmith's Bolt names rather than numeric item IDs. | Rebuild floor; no replacement of an already earned reward through a live edit. |

## Loot

### Room-clear rewards

| Setting / stored field | Unit or control | Explanation | Takes effect |
| --- | --- | --- | --- |
| **Red-heart clear rewards**<br>`red_heart_clear_rewards` | On/off | Allows this category through the existing random reward rules. On is not a guaranteed drop; existing pickups and completed rolls remain. | Future eligible reward decisions; explain any existing regeneration-dependent preplaced effects. |
| **Coin clear rewards**<br>`coin_clear_rewards` | On/off | Allows this category through the existing random reward rules. On is not a guaranteed drop; existing pickups and completed rolls remain. | Future eligible reward decisions; explain any existing regeneration-dependent preplaced effects. |
| **Key clear rewards**<br>`key_clear_rewards` | On/off | Allows this category through the existing random reward rules. On is not a guaranteed drop; existing pickups and completed rolls remain. | Future eligible reward decisions; explain any existing regeneration-dependent preplaced effects. |
| **Dynamite clear rewards**<br>`bomb_clear_rewards` | On/off | Allows this category through the existing random reward rules. On is not a guaranteed drop; existing pickups and completed rolls remain. | Future eligible reward decisions; explain any existing regeneration-dependent preplaced effects. |
| **Chest clear rewards**<br>`chest_clear_rewards` | On/off | Allows this category through the existing random reward rules. On is not a guaranteed drop; existing pickups and completed rolls remain. | Future eligible reward decisions; explain any existing regeneration-dependent preplaced effects. |
| **Trinket clear rewards**<br>`trinkets.clear_rewards` | On/off | Allows this category through the existing random reward rules. On is not a guaranteed drop; existing pickups and completed rolls remain. | Future eligible reward decisions; explain any existing regeneration-dependent preplaced effects. |
| **Extra dynamite chance**<br>`room_clear.extra_dynamite_chance` | Percent probability, 0–100 | Extra chance of one ordinary dynamite pickup at an eligible first clear. Normal rewards remain; a normal dynamite award suppresses the extra one. This is independent of Luck. | Future first ordinary first-floor combat clears; no revisit/Apply rerolls. |

### Pickup timing and chests

| Setting / stored field | Unit or control | Explanation | Takes effect |
| --- | --- | --- | --- |
| **Heart appearance speed**<br>`red_heart_appearance_speed` | Percent multiplier | Speed of the red-heart appearance animation. Higher makes new hearts become collectible sooner; it does not change the healing amount. | New hearts only; existing hearts retain their birth timing. |
| **Locked-chest opening**<br>`golden_chests.enabled` | On/off | Allows opening the supported locked chests. This does not spawn chests or open them automatically. | Future opening attempts. |
| **Locked-chest key cost**<br>`golden_chests.key_cost` | Whole keys | Keys required to open a locked chest. The existing golden-key rule still permits free opening. | Future opening attempts. |
| **Wooden-chest loot policy**<br>`source_wooden_chest_loot` | Current rules / Previous comparison | Chooses the supported ordinary chest contents policy. Existing chest contents already selected remain fixed. | New chests, using the existing creation-time policy. |
| **Chest item-pool history**<br>`source_chest_pool_history` | Current history / Previous draws | Uses existing item-pool exclusions and remaining weights. Opening consumes a draw; collection permanently excludes that item; room entry clears temporary exclusions. | New chest policy selection; never clear current history as a side effect of Apply. |

### Treasure pool

| Setting / stored field | Unit or control | Explanation | Takes effect |
| --- | --- | --- | --- |
| **Treasure collectible pool**<br>`treasure_collectible_pool` | Named pool / Named forced item | Chooses the supported treasure item pool or an explicitly forced item. This changes future generated offerings, not items already owned. | Rebuild floor. |

## Items

### Passive items

| Setting / stored field | Unit or control | Explanation | Takes effect |
| --- | --- | --- | --- |
| **Quicksilver Bulb firing effect**<br>`sad_onion_strength` | Percent strength | Scales the owned item's firing-stat contribution. Does not grant the item; range and bullet speed remain independent. | Owned effect on new firing cycles; current cooldown and flying shots remain. |
| **Frontier Relic damage effect**<br>`cricket_head_strength` | Percent strength | Scales the owned item's damage contribution. Does not grant a copy or change ordinary enemy health. | New attacks; existing projectiles retain damage. |
| **Lookout Lantern chance multiplier**<br>`moms_eye_chance_multiplier` | Percent multiplier + effective chance | Scales the Luck-dependent backward-shot probability, clamped to 0–100%. This value is not itself the final probability. Additional copies do not stack this chance. | Next volley while the item is owned. |
| **Gunsmith's Bolt firing effect**<br>`screw.tears_strength` | Percent strength | Scales the firing-stat contribution of each owned copy; bullet speed is a separate effect. | New firing cycles. |
| **Gunsmith's Bolt bullet-speed effect**<br>`screw.shot_speed_strength` | Percent strength | Scales the bullet-speed contribution of each owned copy. Range remains separate. | New shots. |
| **Lucky Stirrup chest eligibility**<br>`wire_coat_hanger.available` | On/off | Allows this supported item in newly created chests. Turning it off does not remove owned copies or their effects. | New chests. |
| **Lucky Stirrup firing effect**<br>`wire_coat_hanger.tears_strength` | Percent strength | Scales the firing-stat contribution from owned copies. | New firing cycles; current cooldown and flying shots stay fixed. |
| **Rabbit Charm chest eligibility**<br>`squeezy.available` | On/off | Allows this supported item in new chest selections; owned copies remain. | New chests. |
| **Rabbit Charm firing effect**<br>`squeezy.tears_strength` | Percent strength | Scales the firing-stat contribution from owned copies. | New firing cycles. |
| **Rabbit Charm ward-heart drops**<br>`squeezy.soul_hearts` | Whole full-heart pickups | Number of full ward-heart pickups granted when the item is collected. This is a pickup count, not half-heart health units. | Future collection; already queued drops retain their count. |
| **Prospector's Key chest eligibility**<br>`latch_key.available` | On/off | Allows the supported item in new chest selections. Existing owned copies remain. | New chests. |
| **Prospector's Key Luck effect**<br>`latch_key.luck_strength` | Percent strength | Scales the Luck contribution of owned copies. Does not itself create extra key drops. | Owned effect after Apply, following the current stat consumer. |
| **Prospector's Key drops**<br>`latch_key.keys` | Whole keys | Number of ordinary key pickups granted when the item is collected. | Future collection; pending drops remain fixed. |
| **Prospector's Key ward health**<br>`latch_key.soul_half_hearts` | Hearts; 0.5 steps | Ward health granted on collection. The stored count is half-hearts, unlike Rabbit Charm's full-heart pickup count. | Future collection; do not retroactively grant health. |
| **Red Elixir movement effect**<br>`temperance.blood_bag_strength` | Percent strength | Scales the movement bonus from owned copies. This does not refill health or grant the item. | Owned movement effect after Apply. |

### Active items

| Setting / stored field | Unit or control | Explanation | Takes effect |
| --- | --- | --- | --- |
| **Restorative Flask healing**<br>`yum_heart.healing` | Hearts; 0.5 steps | Red health restored on using the flask, limited by available capacity. Applying this value does not heal immediately. | Next use. |
| **Restorative Flask recharge**<br>`yum_heart.recharge` | Charges per clear | Charge gained for each eligible first combat clear. This does not refill current charge; item capacity is unchanged. | Future eligible clears. |
| **Use active item key**<br>`yum_heart.binding` | Supported key choices | One action for the currently held active item. Use a labelled key dropdown, retaining conflict checks and eight-way combat controls. | After Apply; no item activation from editing the field. |
| **Ward Scroll protection duration**<br>`book_of_shadows.duration` | Seconds | Length of protection granted by using the held scroll. Universal dodge remains separate. | Next use; do not restart an active protection timer. |
| **Ward Scroll recharge**<br>`book_of_shadows.recharge` | Charges per clear | Charge gained on eligible first combat clears, up to capacity. No free refill on Apply. | Future eligible clears. |
| **Blood Bargain cooldown**<br>`temperance.iv_cooldown` | Seconds | Minimum wait between uses of the held health-for-coins item. Lower allows more frequent use; this is an interval. | Future uses; preserve an already committed use/cycle. |

### Companions

| Setting / stored field | Unit or control | Explanation | Takes effect |
| --- | --- | --- | --- |
| **Eagle Companion follow speed**<br>`brother_bobby.movement` | Percent | How quickly the owned companion follows. Its controller is separate from enemy and player movement. | Existing companion movement after Apply. |
| **Eagle Companion shot delay**<br>`brother_bobby.interval` | Percent | Time between companion shots. Higher means slower firing; this is not shots per second. | Next companion attack scheduling. |
| **Eagle Companion shot damage**<br>`brother_bobby.damage` | Percent | Scales companion bullet damage. It remains separate from player weapon upgrades. | New companion shots. |
| **Eagle Companion bullet speed**<br>`brother_bobby.shot_speed` | Percent | How quickly companion bullets travel; does not increase its firing frequency. | New companion shots. |
| **Bee Guard orbit speed**<br>`halo_of_flies.orbit_speed` | Percent | Speed at which owned protective companions move around the player. | Existing orbit updates after Apply. |
| **Bee Guard orbit size**<br>`halo_of_flies.orbit_radius` | Percent | Distance of the protective orbit from the player. Higher spreads the orbit farther out. | Existing orbit updates after Apply. |
| **Bee Guard contact size**<br>`halo_of_flies.contact_radius` | Percent | Collision/contact footprint of protective companions. Larger affects interception/contact coverage; gaps can still allow shots through. | Future contact checks after Apply. |

### Trinkets and medicine

| Setting / stored field | Unit or control | Explanation | Takes effect |
| --- | --- | --- | --- |
| **Iron Crab firing bonus**<br>`trinkets.cancer_strength` | Percent strength | Scales the extra firing rate while held; dropping the trinket removes its contribution. | New firing cycles while held. |
| **Rawhide Cord bullet-speed bonus**<br>`trinkets.whip_strength` | Percent strength | Scales the bullet-speed bonus while held. It does not increase range or firing rate. | New shots while held. |
| **Drop trinket key**<br>`trinkets.binding` | Supported key choices | Chooses the existing trinket-drop binding. Editing a binding does not drop the held item. | After Apply. |
| **Medicine Case pill count**<br>`pills.purse_count` | Whole pickups | Number of pills released by a new Medicine Case purchase/collection through its ordinary item path. | Future item trigger; already queued drops retain identities/count. |
| **Medicine stat-effect strength**<br>`pills.stat_strength` | Percent strength | Scales supported consumed stat-pill contributions. It is distinct from pickup count and does not reveal unidentified colors. | Existing supported stat consumer; verify current consumed-stat recalculation when wiring. |
| **Medicine use/drop keys**<br>`pills.binding` | Supported paired bindings | Chooses the supported use/drop key pair for the shared consumable slot. Do not edit use and drop into conflicting bindings. | After Apply; no immediate use/drop. |

## Shops & services

### Stock and prices

| Setting / stored field | Unit or control | Explanation | Takes effect |
| --- | --- | --- | --- |
| **Shop heart-stock policy**<br>`source_shop_heart` | Current offer / Legacy shop comparison | Selects the supported opening-floor heart offer policy or the older menu behavior. Availability is not a price setting. | Rebuild floor. |
| **Shop key offer**<br>`source_shop_key` | On/off | Allows the ordinary key offer under the supported shop-stock policy. | Rebuild floor. |
| **Shop stock selection**<br>`source_shop_variation` | Varied supported stock / Fixed pair | Chooses supported category variation or the earlier fixed stock arrangement. | Rebuild floor. |
| **Shop collectible pool**<br>`shop_collectible_pool` | Named pool / Named forced item | Chooses the supported random collectible pool or an explicit fixed-item test. Forced choices are labelled as such. | Rebuild floor. |
| **Shop level**<br>`shop_level_override` | Use earned level / 0–4 | Uses earned donation progression or explicitly overrides the generated stock level. This does not edit the donation bank or unlock history. | Rebuild floor. |
| **Red-heart price**<br>`shop_heart_price` | Whole coins | Base purchase price before applicable discounts. Purchase still requires normal health capacity/contact rules. | Existing unsold offers after Apply. |
| **Ward-heart price**<br>`shop_soul_heart_price` | Whole coins | Base purchase price before discounts; collection remains subject to ward-health capacity. | Existing unsold offers after Apply. |
| **Key price**<br>`shop_key_price` | Whole coins | Base price before discounts; inventory limits remain. | Existing unsold offers after Apply. |
| **Dynamite price**<br>`shop_bomb_price` | Whole coins | Base price before discounts; it does not change explosion damage or grant ammunition. | Existing unsold offers after Apply. |
| **Collectible price**<br>`shop_upgrade_price` | Whole coins | Base collectible price before item discounts. Does not replace already sold stock. | Existing unsold offers after Apply. |
| **Trader's Favor discounts**<br>`steam_sale_discounts` | On/off | Allows the price effect from owned discount items. Turning this on does not grant the item; show resolved price beside base price. | Remaining stock after Apply. |
| **Blood Contract price**<br>`temperance.card_price` | Whole coins | Base shop price for the supported contract consumable. Item/service effects have separate settings. | Unsold offers after Apply. |

### Batteries and grab bags

| Setting / stored field | Unit or control | Explanation | Takes effect |
| --- | --- | --- | --- |
| **Battery collection**<br>`batteries.enabled` | On/off | Allows normal battery collection/purchase. A compatible active item below capacity is still required. | Future collection attempts. |
| **Battery charge gain**<br>`batteries.charges` | Whole charges | Charge added by a battery, capped by the held active item's capacity. Applying this does not add charge. | Future battery collections. |
| **Battery price**<br>`batteries.price` | Whole coins | Base battery purchase price before discounts. Does not bypass active-item requirements. | Unsold offers after Apply. |
| **Grab-bag purchases**<br>`grab_bags.enabled` | On/off | Allows ordinary grab-bag purchases and their normal contents path. Does not insert or open bags. | Future purchases. |
| **Grab-bag price**<br>`grab_bags.price` | Whole coins | Base purchase price before discounts; contents remain seeded. | Unsold offers after Apply. |
| **Golden keys from bags**<br>`grab_bags.golden_keys` | On/off | Admits supported golden-key bag drops. Disabling does not revoke a golden key already held. | Future drop admission; document existing pending-drop behavior. |
| **Bag hazard fuse**<br>`grab_bags.bomb_fuse` | Percent multiplier | Fuse length for lit bombs created by bag contents. These are distinct from placed inventory dynamite. | New hazard births. |
| **Bag moving-hazard speed**<br>`grab_bags.bomb_movement` | Percent multiplier | Movement speed of the supported moving bomb hazard. Does not change ordinary inventory dynamite. | New hazard births. |

### Donation register

| Setting / stored field | Unit or control | Explanation | Takes effect |
| --- | --- | --- | --- |
| **Register donations**<br>`coin_donation.enabled` | On/off | Allows the ordinary walk-up coin donation interaction. Does not change the existing bank. | Future donation starts. |
| **Register destruction**<br>`coin_donation.destructible` | On/off | Allows the existing destructive interaction. Destroyed registers remain destroyed. | Future destructive hits. |
| **Register interaction speed**<br>`coin_donation.cycle_speed` | Percent | Speed of the donation interaction cycle. Higher completes cycles sooner; not a larger donation amount. | Next interaction cycle; confirm committed-cycle preservation in consumer test. |
| **Register jam chance multiplier**<br>`coin_donation.jam_scale` | Percent multiplier | Scales the normal jam chance. It is not the final percentage chance. A jam already established remains until the normal reset. | Future jam decisions. |
| **Register jam test**<br>`coin_donation.outcome` | Normal random / Never jam / Jam next | Explicit forced test policy. Do not describe Never jam as natural probability calibration; expose the active override visibly. | Future donation decision; never unjam by changing the menu alone. |

### Traveler donations

| Setting / stored field | Unit or control | Explanation | Takes effect |
| --- | --- | --- | --- |
| **Traveler donations**<br>`coin_beggar.enabled` | On/off | Allows ordinary walk-up donations to the supported traveler. No free gift on Apply. | Next donation. |
| **Traveler donation cost**<br>`coin_beggar.cost` | Whole coins | Coins charged per donation. Zero is an explicit free-donation experiment. | Next donation; paid cycles keep their cost. |
| **Traveler interaction speed**<br>`coin_beggar.cycle_speed` | Percent | Speed of donation animation/cycle; higher completes the interaction sooner. | Next donation cycle; an already paid cycle remains fixed. |
| **Traveler reward test**<br>`coin_beggar.outcome` | Normal random / Named forced outcome | Chooses a normal seeded gift or an explicitly forced result through the ordinary interaction. Does not grant a gift immediately. | Next donation; committed outcomes remain fixed. |
| **Traveler destruction**<br>`coin_beggar.destructible` | On/off | Allows dynamite destruction of the traveler; ordinary bullets retain existing behavior. | Future destructive hits; no resurrection. |
| **Traveler destruction drops**<br>`coin_beggar.blast_rewards` | On/off | Allows normal drops on future destruction of the traveler. | Future destruction; existing drops retain identity. |
| **Traveler destruction test**<br>`coin_beggar.blast_outcome` | Normal random / Named forced drop | Forces a supported destruction result for a test when explicitly selected. | Future destruction; never repeat on revisit. |

### Shopkeeper and blood machine

| Setting / stored field | Unit or control | Explanation | Takes effect |
| --- | --- | --- | --- |
| **Shopkeeper wagon destruction**<br>`keeper.destructible` | On/off | Allows dynamite destruction of the supported keeper wagon. Remaining stock retains the existing sale rules. | Future destructive hits; no restoration of destroyed wagon. |
| **Shopkeeper destruction drops**<br>`keeper.rewards` | On/off | Allows the supported keeper destruction rewards. Unsupported item drops remain unsupported. | Future destruction. |
| **Shopkeeper destruction test**<br>`keeper.outcome` | Normal random / Named forced result | Explicitly selects nothing, coins, enemies or the supported discount item through destruction. | Future destruction; earlier drops remain fixed. |
| **Blood-machine health cost**<br>`temperance.health_cost` | Hearts; 0.5 steps | Health paid per donation through the normal service rules. Zero is a deliberate free-payment experiment. | Next donation; paid cycles remain fixed. |
| **Blood-machine interaction speed**<br>`temperance.cycle_speed` | Percent | Speed of the donation cycle. Higher advances the interaction faster. | Next cycle; preserve a paid cycle's selected parameters. |
| **Blood-machine coin payout**<br>`temperance.payout_scale` | Percent multiplier | Scales ordinary coin payout amount. This is separate from the chance to break or reward an item. | Next donation outcome; pending rewards remain fixed. |
| **Blood-machine break chance**<br>`temperance.break_scale` | Percent multiplier | Scales normal chance of a terminal item payout/break. Do not present this multiplier as the final probability. | Next outcome roll; no repair or reroll. |
| **Blood-machine outcome test**<br>`temperance.outcome` | Normal random / Coins / Named item | Explicit test override for the next supported outcome, including Red Elixir or Blood Bargain. No immediate resource grant. | Next donation outcome. |
| **Blood-machine destruction**<br>`blood_machine_explosions.destructible` | On/off | Allows the supported dynamite destruction path. It does not restore machines already broken. | Future destructive hits. |
| **Blood-machine destruction drops**<br>`blood_machine_explosions.rewards` | On/off | Allows supported heart/coin drops from destruction; this path does not award the donation-break items. | Future destruction. |
| **Blood-machine destruction test**<br>`blood_machine_explosions.outcome` | Normal random / Nothing / Heart / Coins | Explicitly forces a supported destruction drop for an experiment. | Future destruction; existing drops stay fixed. |
| **Offering interaction**<br>`sacrifice.enabled` | On/off; mode status | Allows supported offerings in modes containing the room. Keep the existing GDS-disabled state visible; do not imply complete offering-sequence support. | Next contact in supported mode; no automatic GDS re-enable. |
| **Offering health cost**<br>`sacrifice.health_cost` | Hearts; 0.5 steps | Health cost per supported offering. The existing implementation covers only its documented initial offerings. | Next contact in supported mode; paid offerings stay fixed. |

## View

### Camera

| Setting / stored field | Unit or control | Explanation | Takes effect |
| --- | --- | --- | --- |
| **Default zoom**<br>`default_zoom_percent` | Percent; 1-point steps | Camera zoom used now and for a fresh attempt. Higher zooms in. Use current camera zoom may copy the current value into the draft without changing gameplay. | Camera after Apply; retained for retry and saved experiment. |

### Presentation and performance — T05

These settings apply to rendering after explicit Apply; none rebuilds the floor.
They live in version-3 experiments separately from the 141 balance fields.

| Group | Stored field / control | Range and meaning |
| --- | --- | --- |
| Scenery | `view.vegetation_percent` | 0–500%, one-point steps; rebuilds visual decoration cache, preserves gameplay geometry. |
| Scenery | `view.ground_detail` | On/off ground dressing; collision and room generation remain unchanged. |
| Readability | `view.shot_size_percent` | 15–100%, one-point steps; friendly bullet appearance, including flying shots; hit geometry, speed and range remain unchanged. |
| Readability | `view.visual_helpers` | Optional guides/lines/circles, default off; attacks and hit geometry remain unchanged. |
| Style and weather | `view.style` | 17 named existing styles, saved by slug rather than enum number. |
| Style and weather | `view.sandstorm` | Existing visual dust storm, blending in/out while rendering advances; no AI or collision effects. |
| Performance | `view.fps_mode`, `view.fps_cap` | Limited with typed 1–1000 FPS cap, or Uncapped (stored 0). Requested limit, not a promised rate; simulation keeps its fixed timing. |

Four fields use `VisualSettings`; style/weather use their existing Game owners,
and the FPS cap uses the short-dev Exhibition owner. A separate immutable View
baseline supplies Reset. A new experiment saves all seven fields and the baseline.
Old balance/v1/v2 imports retain current View values and its selected baseline.
Explicit CLI FPS/style/sandstorm flags override loaded experiment values.

Audio and fullscreen remain existing platform controls. Canyon-river generation
retains its existing hub/CLI control because it changes the generated map; it is
not a visual preference. Runtime camera orientation, current health/inventory,
cheats and developer actions remain outside saved experiments.

## Context and actions are separate

Current player hearts, inventory, current active charge, donation bank/history,
current boss, room counts and effective damage/fire rate are read-only context.
Commands such as Heal, clear room, grant item or teleport are not exported rules.

View preferences and the FPS cap remain outside the 141-field balance export;
version-3 experiments carry them in their own section.

Source anchors: `src/core/BalancePreset.hpp/.cpp`, `src/core/GameTuning.cpp`,
`src/render/Renderer.cpp` (`balancePanel`), the component tuning headers,
`assets/gds/presentation.txt`, and the version-75 expanded preset. Some existing
controls have interactions beyond their old panel labels; their consumer checks
are migration requirements, not reasons to remove the controls.
