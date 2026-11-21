# D14a.26 — ordinary secret-room access

Selected on 2026-11-21 after the user requested committing accepted Latch Key and returning to D14a special rooms and complete-floor integration. Latch Key is committed as `781ce9af`.

## Delivery boundary

This small main-game delivery introduces discovery/access before the recorded room contents. Opening-floor canyon generation may reserve one compatible existing optional leaf as a peaceful secret room. It does not change the graph, dimensions, outlines, corridors or room count. No compatible site means no secret allocation; this is not native floor selection and never blocks testing resize. Required keys, objective indices, story roles, shop, treasure and boss stay outside it.

A solid cracked rock closure blocks movement, dodge and shots. An ordinary placed inventory-dynamite blast can reveal it from the adjacent room; keys and golden keys cannot. The minimap hides the room/link until discovery. Opening removes both passage closures and persists for the current floor. Once discovered, this secret passage stays usable during an uncleared ordinary encounter, including leave/re-entry; other combat seals stay intact. The canyon remains visibly continuous in the 3D view; native screen transitions/fog/door geometry are not introduced.

TUNING → REWARDS → LAYOUTS → SECRET ACCESS stages ON/OFF until Apply map changes. Schema 70 exports/loads/remembers the setting; schemas 1–69 migrate ON while preserving previous resolved fields. Apply resets floor discovery and returns a player inside the room to its outer neighbour, retaining their build/injury. Retry starts a fresh floor. The setting persists to later floors but this bounded allocation is opening-floor-only.

## Source evidence

`source/native-admission.csv` records 72 executions of installed Repentance 1.7.9b `CanBlowOpen` at 0x6dfe30, with supplied ordinary door/room fields and empty inventory. `source/manifest.json` pins the executable. `TryBlowOpen` is preserved as static caller context only. No source arithmetic is replaced by a mock. This verifies bounded admission, not native blast collision, door animation, RNG, room selection or the full actor.

## Verification

Build and five focused CTest suites pass: secret access, balance preset, ordinary keyed doors, inventory dynamite and room lock policy. The access suite exercises three sizes (75%/100%/150%), short/long routes (25%/200%), closed movement/dodge/projectile/key/navigation access, actual placed dynamite and retreat, physical entry/leave/revisit, invalid/distant/occluded explosions, an uncleared encounter and resident persistence, Apply safety, later-floor/OFF boundaries, schema migration and invalid presets. A resized layout without a compatible optional site is correctly omitted; the initial test incorrectly assumed a site would always remain and was corrected.

Actual Game/Renderer verifies the physical loop, mouse toggle, staged ON/OFF export/load/Apply, normal-health boundaries, retry and remembered startup. It caught an action-filter omission, now fixed. Visual inspection removed a duplicate closure: both interaction endpoints now share one outer stone barrier. Four fresh CLI loads pass (schemas 66/69/70 and 70 OFF). All 72 previous resolved preset fields are unchanged, including 165% zoom; the original preset is backed up and untouched. Evidence: `verification.json`, the test logs, `cli-loads.json`, `preset-preservation.json` and screenshots.

The user accepted the scoped access playtest on 2026-11-21 ("it works good! Commit and continue") and requested this commit. See `human-acceptance.json`. Full native equivalence remains open.

## Interactive check

The game launches directly outside the secret entrance with seed 4, displayed room 4, normal three-heart health and 165% zoom. Only the approach encounter is explicitly cleared for this access review; ordinary generation keeps it. No reward contents are invented. Press **B**, step away, then walk through the opening. Leave and return; the map’s `?` room should stay discovered. Retry starts outside the closed wall again.

```sh
build/deathward --expedition --seed 4 --review-secret-room --mute --balance-preset /home/kambo/.local/share/deathward/reviews/first-floor-d14a26/campaign.save.balance/export.json --save /home/kambo/.local/share/deathward/reviews/first-floor-d14a26/manual/campaign.save
```

See `interactive-latest.json` for the actual isolated review save and process. The setting is under **TUNING → REWARDS → LAYOUTS → SECRET ACCESS** and awaits **Apply map changes**. Disabled/no-site retry exits the review at the ordinary entrance; direct review launch requires a compatible site.

## Unfinished / next

1. Scoped human access check accepted; full native actor/geometry equivalence remains open.
2. Complete recorded secret 7.8.0 contents: all 12 source slots, native subtype resolution and access restrictions. This delivery deliberately contains no invented reward arrangement.
3. Super-secret 8.14.20, sacrifice 13.7.0 and ultra-secret 29.1.0 dependencies, including its unresolved collectible.
4. Assemble the recorded floor coherently and perform the entrance/shop/treasure/boss walkthrough.

Broad catalog expansion/Torn Photo is unselected. Full procedural generation, native actor/physics equivalence and gameplay save/resume are not certified. Pixel/performance work remains deferred.

## Subsequent continuation

This accepted access checkpoint is committed as `57ec85aa`. [D14a.27](../d14a27-secret-contents/README.md) now enables the complete twelve-slot secret-room arrangement for review when SOURCE and prop layouts are on. Its human acceptance and the remaining special-room/floor work are still open. The access-only notes above describe the original checkpoint.
