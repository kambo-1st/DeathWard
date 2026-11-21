# D14a.27 — recorded ordinary secret-room contents

Accepted checkpoint committed as `476bddaf`. The next partial special-room delivery is [D14a.28](../d14a28-super-secret/README.md).

The user accepted D14a.26 with “it works good! Commit and continue”. That access checkpoint is committed as `57ec85aa`. This continuation fills the compatible secret room with recorded source **7.8.0**, in the main game. The user accepted this scoped playtest on2026-11-21 ("nice commit and continue") and requested its checkpoint commit; see `human-acceptance.json`.

## Enabled scope

All twelve original singleton slots are preserved together: four corner pits (3000), four cobwebs (1940), one keeper (17.0.0 source slot) and three random-subtype coin slots (5.20.0). They use one uniform spatial adapter against finished canyon terrain. The arrangement neither reshapes the room nor changes its physical connections. Three generated sizes pass; an incompatible size omits the complete contents, retaining the previously accepted access-only room. It never blocks testing resize or independently moves a pickup to hide a failed placement.

The twelve-slot RNG sequence includes grids and keeper before the three coins resolve. The original ordinary coin resolver is now also checked with native room type7. All three coins start idle and collectible on entry; collection/revisit retains their identity and once-only state. No unrelated enemies, cache or custom coins are added. The room stays peaceful.

Pits exclude grounded movement, click paths and universal dodge. Flyers, sight and ordinary shots pass above them. Floor triangles and the sand underlay are cut away, with visible inner walls and a bottom; they are not flat black decals. Their dimensions/depth and the keeper's physical footprint are canyon adaptations. The keeper reuses our editable bone-actor geometry with a Western hat; it shares the existing five-source-HP explosion/reward path and live keeper settings. Ordinary shots do not destroy it. Destroyed keeper/web state and pending/paid drops persist on current-floor revisit.

Webs apply a four-frame slow request through an active30Hz polling adapter. **The native strength .75 is friction, not a direct75% walking-speed multiplier.** Original player physics/steering/Slow execution confirms a steady ratio about43.614% at Speed1,42.630% at the accepted Speed1.1, and30.340% at Speed2. DeathWard uses this ratio for ordinary walking, preserving immediate stopping and absolute universal dodge speed/immunity. The ratio's source Speed input clamps at2 for custom settings above the ordinary source cap; the custom base pace itself is unchanged. The visible web footprint uses the verified strict21/40-cell square admission. Existing3D blast/line checks clear nearby webs; native Destroy is preserved, but the complete native explosion/fire caller is not certified.

## Configuration and preset preservation

No preset fields or numeric tunables are added. Existing schema70 **SECRET ACCESS**, **SOURCE LAYOUTS**, and source **FIRE / POOP** layout mode enable the complete arrangement together. Their changes remain staged until **Apply map changes**. SOURCE/layouts OFF retains access without inserting partial contents; SECRET ACCESS OFF removes the allocation. The existing keeper controls apply live to future hits/rewards; already-resolved drops never reroll. Export/load/remember/retry/floor boundaries reuse those existing fields.

All73 resolved fields from the user's D14a.26 preset are unchanged, including165% default zoom, Speed1.1, shooting, Damage, HP, room range and26% route length. Original D25/D26 exports are untouched and hashed in `preset-preservation.json`. Apply resets this floor's discovery/content state and relocates the player outside the reclosed room safely; later floors retain configuration but do not allocate this opening-floor room. Gameplay save/resume remains separate unfinished work.

## Source and verification

`source/room.json` is extracted directly from the pinned installed `00.special rooms.stb`; its hash and the executable hash are in `source/manifest.json`. It matches the recorded floor's7.8.0 descriptor. `capture-secret-contents.py` executes native RNG, whole coin resolution in room type7, web admission and bounded player Slow physics; `capture-secret-keeper.py` checks variant0 through the original keeper drop selector. C++ consumes **8,391 supplied native comparisons**:1,548 slot steps,387 coin outcomes,896 web admission cases,1,440 player movement states and4,120 keeper decisions.

Build and five focused suites pass: secret contents, secret access, preplaced coins, keeper and preset contract. Tests cover75%/100%/150% generated sizes, actual dodge exclusion, fly/shot paths, visible pit depth, walking/Slow/dodge, all three coin collections, ordinary placed dynamite, keeper drops, destroyed web persistence, revisit, Apply and omitted/disabled/later-floor cases. See `contents-tests.log` and `regressions.log`.

Actual Game/Renderer passes the entry/collection/destruction/revisit loop, mouse-staged toggle, export/load/Apply, retry and remembered startup. Four fresh CLI preset loads (66/69/70/OFF70) pass with normal health and165% zoom. Screenshots were inspected; pit-wall winding was corrected so the openings show their interiors. Test corrections accepted the navigation API's safe partial route and counted coins collected incidentally during movement checks; the production code was not weakened to satisfy those expectations.

Reproduce:

```sh
/tmp/deathward-native-d14a12-env/bin/python scripts/isaac-reference/capture-secret-contents.py --check
/tmp/deathward-native-d14a12-env/bin/python scripts/isaac-reference/capture-secret-keeper.py --check
ctest --test-dir build -R '^(secret_contents_delivery|secret_access_delivery|shopkeeper_delivery|balance_preset_contract|preplaced_coin_layout)$' --output-on-failure
python3 docs/reports/isaac-first-floor-parity/d14a27-secret-contents/verify-game.py 4
```

## Short human check

```sh
build/deathward --expedition --seed 4 --review-secret-room --mute --balance-preset /home/kambo/.local/share/deathward/reviews/first-floor-d14a27/campaign.save.balance/export.json --save /home/kambo/.local/share/deathward/reviews/first-floor-d14a27/manual/campaign.save
```

The review starts in displayed room4 outside hidden room2, with normal three-heart health and your165% preset. Press **B**, step away, then enter. Collect the three coins, walk through a web, and try the pit edges. A second dynamite beside the keeper destroys it and nearby webs; retreat before it explodes. Leave and return to check persistence. Retry begins outside the concealed entrance again. Only the approach encounter is cleared for this explicit review; ordinary generation retains it.

## Unfinished / next

- D14a.27 scoped human acceptance is recorded. Native complete actor/animation/status scheduling, grid/factory/physics, explosion/fire interactions and fully unlocked pickup/keeper profiles remain unaccepted.
- This is bounded content allocation with a DW descriptor seed, not native secret-room eligibility/frequency/placement or the recorded floor's exact seed/order. Native source shape/door metadata does not replace the retained canyon geometry/connections.
- Next small special-room delivery: recorded super-secret8.14.20 and its access/slot-machine dependencies. Then sacrifice13.7.0 and ultra-secret29.1.0, including the unresolved collectible.
- Coherent recorded-floor assembly and an entrance/shop/treasure/boss walkthrough remain unfinished. Full procedural floor selection and gameplay save/resume remain separate. Torn Photo/broad catalog expansion stays unselected; pixel/performance work stays deferred.
