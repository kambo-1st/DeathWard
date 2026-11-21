# D14a.28 — super-secret access and preplaced blood machine

**Access superseded by the user:** [D14a.29 hidden mines](../d14a29-hidden-mines/README.md) replaces the visible canyon corridor with a concealed bomb-revealed mine portal. Content verification below remains historical evidence.

Selected by “nice commit and continue” after D14a.27 acceptance. The accepted ordinary secret-room contents are committed as `476bddaf`. This small main-game delivery adds a second hidden room and the blood-machine slot from recorded **8.14.20**. It is **partial content integration**: the room's coin beggar6.4.0 remains missing. The earlier plan's “slot-machine” shorthand was incorrect; this record contains a beggar and a blood-donation machine6.2.0.

## Playable check

Seed159 with the preserved user preset opens in displayed room1 outside hidden room5. The ordinary secret is a separate hidden room2. Start at three full red hearts, three dynamite, zero test money and god mode off. The explicit review flag clears only the approach encounter without rewards; ordinary generation retains its encounters.

1. Press **B** to place dynamite by the cracked wall, then step back.
2. Enter the opened passage. Touch the red blood machine once, then move away: it takes half a red heart and resolves its normal source payout.
3. Leave and revisit. The same machine and its state remain; no duplicate actor or new seed is supplied.
4. Optional: bomb the machine and revisit to check that destruction persists. Escape → Retry starts the same review again after death.

```sh
build/deathward --expedition --seed 159 --review-super-secret-room --mute --balance-preset /home/kambo/.local/share/deathward/reviews/first-floor-d14a28/campaign.save.balance/export.json --save /home/kambo/.local/share/deathward/reviews/first-floor-d14a28/interactive-review/campaign.save
```

The isolated schema71 preset retains all73 prior resolved fields, including165% zoom, Speed1.1,100% room size,7–9 range,26% routes and accepted shooting/combat. Original exports are not overwritten. See `cli-validation.json` and `preset-manifest.json`.

## Enabled behavior and boundaries

- Existing canyon graph, room count, outlines and physical corridors are retained. Ordinary secret allocation runs first, unchanged. A distinct compatible optional leaf becomes super-secret, preferring greater graph depth. Required objectives, keys, shop, treasure, boss and through-routes cannot be hidden. A floor with no second compatible leaf simply omits this allocation; it does not block Apply or silently replace the ordinary secret. This is not native floor selection or a guarantee that every floor has both rooms.
- The shared hidden-door path blocks movement, navigation, shots and key admission until ordinary dynamite reveals it. Minimap discovery, uncleared-combat escape and revisit state reuse the accepted access implementation.
- SOURCE room layouts plus SOURCE props enable the supported blood-machine slot. Both original slot positions are checked against finished terrain with one uniform content scale, independently of canyon size/shape. If the fit fails, access remains without the machine. The beggar slot is retained in source evidence and RNG order; no substitute actor is spawned there.
- Ordinal0 at(4,3) is beggar6.4.0; ordinal1 at(8,3) is blood machine6.2.0. Both singleton RNG steps are consumed. The machine is admitted once on entry at its fixed adapted position; blocked admission retries without rerolling. Destruction does not allow respawning. Current-room state advances only while active, as in the existing machine implementation.
- Donation costs, cycle timing, normal payouts, Blood Bag/IV Bag break outcomes, collision and blast drops reuse D14a.9/.12. The existing live machine controls remain effective at their documented future-cycle/explosion boundaries.
- **TUNING → REWARDS → ROOM LAYOUTS → SUPER-SECRET ACCESS** is independent of SECRET ACCESS. It is staged until **Apply map changes**. Export/load/remember use schema71; schemas1–70 migrate enabled. Invalid references/settings/overrides are rejected atomically. Apply resets floor actors/discovery while preserving the expedition/player/build; it returns the player outside a reclosed hidden room. Retry retains settings, and later floors retain the setting without allocating this opening-floor content.

## Evidence

- `scripts/isaac-reference/capture-super-secret-access.py`:96 supplied original CanBlowOpen cases at0x6dfe30, including type8 in either direction, ordinary secret adjacency, boss exclusions and state/substate gates. Full factory, animations, geometry and floor generation are not covered.
- `scripts/isaac-reference/capture-super-secret-slots.py`: pinned special-room STB and entities XML identities, plus258 original singleton slot RNG steps. The C++ suite compares all258 results. Recorded descriptor spawn seed2681287266 remains separate from the DW-generated descriptor seed.
- Main-game build, actual Game/Renderer check and four fresh CLI loads (schemas69/70/71 and super-secret OFF71) pass. Game checks cover actual dynamite action, physical entry, health payment, payout, revisit, mouse staging, export/load, Apply, retry and remembered startup. `inside.png`, `donated.png` and `tuning.png` show the actual renderer.
- Six focused CTest suites pass: super-secret delivery, secret contents, secret access, Temperance, blood-machine explosions and balance-preset contract. Physical entry/payment/payout/revisit/destruction/Apply pass at75% (seed48),100% (seed159) and150% (seed163). Different seeds are deliberate: key/objective reservations can make a particular resized floor ineligible; omission remains safe. See `validation.json` and `size-validation.log`.

## Remaining work

Human acceptance of this slice is pending. **Next dependency: coin beggar6.4.0**, including verified donation gates, payment/RNG, supported rewards, persistent state and live/export/load controls. Only then can this recorded room's two contents be called complete. Sacrifice13.7.0, ultra-secret29.1.0 and its unresolved collectible, coherent recorded-floor allocation and a complete-floor human walkthrough remain unfinished. Broader catalog expansion/Torn Photo is unselected.

DW optional-leaf allocation/depth preference, uniform canyon placement, descriptor seed derivation, direct machine initialization, collision/contact/reward placement and supported profile gates remain explicit adapters. Full native beggar/machine factory/actor/profile/floor/save-resume equivalence is not claimed. Pixel/performance work remains deferred.
