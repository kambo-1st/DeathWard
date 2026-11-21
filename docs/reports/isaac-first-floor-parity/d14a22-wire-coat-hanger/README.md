# D14a.22 — Wire Coat Hanger in golden chests

**Follow-up:** this accepted checkpoint is committed as `d44f6e4f`. Selected [D14a.23](../d14a23-chest-pool-history/README.md) now supersedes its ordinary fixed collectible selection with opening-time pool history. The two-copy Hanger CLI review explicitly bypasses history for its stacking fixture; the effect/controls remain unchanged.

Selected on 2026-11-21 after the user accepted wooden-chest loot. The accepted D14a.21 checkpoint is `e70aa317`. D14a.22 is enabled in the main game, developer-verified and scoped human-accepted (“OK, COOL, NEXT”). This checkpoint records the accepted delivery; it is not full native acceptance.

## Playable check

```sh
build/deathward --expedition --seed 741 --review-wire-coat-hanger --mute --balance-preset /home/kambo/.local/share/deathward/reviews/first-floor-d14a22/campaign.save.balance/export.json --save /home/kambo/.local/share/deathward/reviews/first-floor-d14a22/manual/campaign.save
```

The explicit review opens displayed room1, with two golden chests, two test keys and normal three-heart health/vulnerability. Shoot before opening a chest, collect its Hanger and shoot again; repeat with the second chest. Each chest spends one key. A nearby drop can collect automatically after its ordinary birth delay. The review overlay shows owned copies and effective Tears. Retry resets the examples. The examples/test keys are CLI fixtures; ordinary generation gains the item through its existing golden-chest producer without those extra fixtures.

With the copied user preset: zero/one/two copies give approximately **1.92727 / 2.99470 / 3.76337 shots per second**. Range, shot speed, movement, damage, health and eight-direction controls remain unchanged. This accepted custom base remains separate from Isaac's base attributes.

**TUNING → REWARDS → CHEST RULES → WIRE COAT HANGER** exposes availability and Tears effect strength (0–200%, 5% steps). Availability affects future chest births only; existing chest contents, emitted drops and owned items retain identity. Disabled availability leaves Screw as the supported collectible outcome. Strength changes the contribution of owned copies for future attacks, preserving the current firing wait and already emitted projectiles. Neither option changes chest category odds, key cost, chest shape or collision.

## Source verification and limits

Evidence uses the installed **Repentance1.7.9b** executable pinned to SHA256 `04469d0c3d3581936fcf85bea5f9f4f3a65b2ccf96b36310456c9626bac36dc6` and its preserved XML. See [source/manifest.json](source/manifest.json), CSV traces and bounded disassembly.

- Item32 is passive, uses the `firedelay` cache and requires **achievement139** in `items.xml`. `achievements.xml` identifies the unlock entry. The unlock condition and live native profile progression are not implemented or claimed verified. DeathWard's default-enabled availability is an explicit supported-content override.
- Native inventory queries combine Hanger and Sad Onion at **+0.7 raw Tears per copy**, then Screw at +0.5, before the ordinary nonlinear fire-delay curve. It is not a flat +0.7 shots/second. **540 original-code cases** cover supplied bases, 0/1/2/5/8 Hangers, 0/1/3 Onions and 0/1/2 Screws; the actual Simulation consumer matches.
- Pool8 XML includes Hanger32 and Screw255 in that order, each weight1, DecreaseBy0.4, RemoveOn0.1. **524 original first-draw/weighted-scan cases** match a supplied two-entry eligible pool, stopping before native profile filtering and depletion. This remains a restricted pool, not the complete native golden-chest pool or its history. Capture output separately retains source metadata and these adapter limits.
- The existing golden-chest raw selector and native request/seed comparisons stay unchanged. Its captured pool hook still returns255; production now resolves that pool request's seed through the supported32/255 adapter at chest birth. Existing wooden/nested delivery and physical collectible collection are reused.
- Hanger, Onion, Screw and ordinary pill tear contributions use one curve; Cancer applies afterward. Source-like contributions are adapted around the accepted editable base. Full character/cache/callback/modifier and native frame quantization acceptance remain open.

Editable low-poly pickup geometry lives in `src/render/Renderer.cpp`; no generated bitmap asset is needed. The item is registered as a passive in `assets/mechanics/items.mechanics` and shares the existing once-only physical collection path without replacing held active items.

## Configuration and validation

Schema66 (`d14a22-wire-coat-hanger-v66`) adds `wire_coat_hanger: {available, tears_strength}` to reference/resolved/overrides. It validates all fields before application. Earlier presets receive enabled/100% defaults; exact additive catalog migration from `6e7b8382ade04b60` to `162eac0ee3e7f012` retains every previous resolved field. Arbitrary content changes still fail. See [preset-preservation.json](preset-preservation.json).

Availability/strength propagate through live apply, staged map loading, unrestricted Apply, successful floor descent, retry, export and remembered next-expedition startup. Configuration persistence remains distinct from live expedition saves.

Verification:

- Main game builds. Five focused CTest suites pass: Hanger, Screw, golden chests, wooden loot and preset contract.
- Native540+524 comparisons; actual effects/stacking, retained active item, emitted attacks/current wait, three dynamic room sizes, drop admission, capacity retry without reroll, once-only collection, map rebuild and floor descent.
- Additional real ten-second shooting measurements check zero/one/two copies against the effective rate; see `hanger-tests.log`.
- Actual Game/Renderer: physical movement opens both chests; one/two pickups update only Tears; mouse tuning, export/load, staged Apply, retry and fresh remembered startup pass. See `game-review.log`, `game-review.cpp`, `verify-game.py` and screenshots.
- Four independent CLI starts load schema64, schema65, schema66 and custom66 presets with165% zoom and normal vulnerability. See `cli-loads.json` and `check-cli.py`.

During harness development a90-tick observation collected the nearby drop before its screenshot, while the first shortened observation attempted collection before the existing0.85s admission gate. The final harness observes the emitted model, then waits through that unchanged gate. No gameplay timing was changed to accommodate those checks.

## Unfinished / next

The user accepted the short shooting check. The next proposed slice is golden-chest pool depletion, pending explicit selection; secret-room discovery is another offered option. Full golden item-pool eligibility/unlock progression/depletion, source global RNG/factory/physics, broader complete room/floor allocation, remaining special contents and live expedition save/resume remain unfinished. Full native actor/cache equivalence is not claimed. Canyon geometry/connections, universal dodge and eight-direction controls remain explicit exceptions; pixel/performance work is still deferred. No unrelated bulk parity is resumed.
