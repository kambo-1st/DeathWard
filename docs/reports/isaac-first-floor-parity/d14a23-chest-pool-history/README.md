# D14a.23 — Golden-chest item-pool history

**D14a.24 follow-up:** ordinary golden collectible requests now also include Squeezy196. This older four-chest review deliberately excludes Squeezy at fixture birth, retaining the accepted two-item history demonstration; its overlay labels that scope. See [D14a.24](../d14a24-squeezy/README.md).

Selected on 2026-11-21 after accepted Wire Coat Hanger checkpoint `d44f6e4f`. The implementation adds expedition history to the existing supported golden-chest collectible pool. Developer verification passes; the user accepted the scoped main-game playtest (“nice it works!”). The accepted checkpoint is committed as `00d95846`. See [human-acceptance.json](human-acceptance.json).

## Playable check

```sh
build/deathward --expedition --seed 741 --review-chest-pool --mute --balance-preset /home/kambo/.local/share/deathward/reviews/first-floor-d14a23/campaign.save.balance/export.json --save /home/kambo/.local/share/deathward/reviews/first-floor-d14a23/manual/campaign.save
```

This explicit main-game review supplies four numbered golden chests and four test keys in displayed room1, with normal three-heart health/vulnerability and the unchanged165% user preset. Open them in numerical order: the first offers Wire Coat Hanger, the second Screw, and the next two use the supported treasure fallback: Sad Onion, then Book of Shadows. Walk onto the drops to collect them. Nearby drops may collect automatically after their existing admission delay. Retry rebuilds the examples with fresh history. Ordinary generation does not add these test chests or keys.

**TUNING → REWARDS → CHEST RULES → ITEM POOL HISTORY** switches between Source History and Previous Draws and displays remaining Hanger/Screw weight, temporary room exclusion and permanent removal. The switch applies to newly born chests. Existing chests keep their policy and Hanger-availability snapshot; opened contents never reroll. Switching modes does not erase history. Collection of supported items records permanent removal even while Previous Draws is selected, ready for subsequently born Source History chests.

The older `--review-wire-coat-hanger` remains a separately labelled stacking test that bypasses pool history for its two fixture births. This preserves its purpose of testing two copies without presenting them as normal repeated pool draws.

## Enabled behavior and boundaries

- A chest records its category, pool seed, availability and history policy at birth. The collectible preview does not consume the pool. Successful opening resolves against current history and consumes once, after admission/key checks. An unopened preview can change when other chests consume the shared pool.
- Each golden collectible starts with weight1; a committed draw subtracts0.4. Below0.1 it is permanently removed. The native selector uses fixed base weights and rejection/remapping against remaining weights, rather than renormalizing the reduced weights.
- A committed item is temporarily excluded for the current room. Entry/re-entry clears that temporary list. Collection permanently excludes the supported item, including collection through other existing producers. Those producers retain their own previously accepted selection policies; this is not a global replacement of every item pool.
- When no supported golden candidate can be selected, the same original seed is passed to the existing supported treasure subset. Exhausting that subset yields Breakfast25. Physical drops use the existing collection/effect path; active fallback items start charged like ordinary treasure grants and can swap the held active item.
- Blocked physical delivery and capacity retries retain the committed identity and do not consume another draw. Revisiting retains chest opening/delivery state. Apply and floor descent retain weights/permanent removals/build while resetting temporary room exclusions. Retry and new expeditions start fresh.

The bounded golden pool contains **Hanger32 and Screw255**. The bounded treasure fallback contains **Sad Onion1, Cricket's Head4, Brother Bobby8, Halo of Flies10, Yum Heart45, Mom's Eye55 and Book of Shadows58**, in preserved XML order. These are already-supported items. Full native pools, profile eligibility and unlock progression remain outside this delivery; a small supported pool exhausts much sooner than Isaac's complete pool.

## Source evidence

The installed Repentance1.7.9b executable is pinned to SHA256 `04469d0c3d3581936fcf85bea5f9f4f3a65b2ccf96b36310456c9626bac36dc6`. [source/manifest.json](source/manifest.json) records bounded disassembly and the capture scope. Reproduction: `scripts/isaac-reference/capture-chest-pool-history.py` with the existing native Python environment; `--check` compares regenerated evidence without rewriting it.

- **4,416 original-code numeric cases** exercise source RNG, fixed-weight scan, reduced-weight rejection/remapping, retry exhaustion, commit/noncommit, supported availability, removal masks, room exclusion and fallback requests. C++ compares selected ID, post-RNG and every retained weight/mask exactly.
- **240 stateful native transitions** execute sequences of draws, original room-reset and original permanent-removal helpers. C++ compares each input/output state and selected/fallback item.
- **Two native chest gate cases** distinguish preview flags1/copied RNG from opening flags0/actor RNG. The opening call, room-reset call and ordinary collection-removal call are preserved separately. The historical golden contents capture supplied preview mode; its raw category/seed tests remain valid, but it did not prove pool consumption.
- Native ordinary picker/wrapper: `0x700c60` / `0x7015e9`; temporary reset: `0x704a50`; removal: `0x701bd0`; chest gate: `0x6b1ed3`; opening call: `0x6bd660`. Exhausted pool8 requests pool0 with the same seed/flags. The capture supplies eligible-item checks true and the Bible gate false; full profile/query/callback/modifier logic is not executed.

The source helper was captured with actual entry omission when Hanger is disabled. Merely setting its base weight to zero is insufficient: the native exhausted-retry linear scan can still select an entry with remaining weight. The implementation and reference use the same bounded entry set.

## Configuration and verification

Schema67 (`d14a23-chest-pool-history-v67`) adds the strict boolean `source_chest_pool_history` to reference/resolved/overrides. Earlier schemas migrate enabled while preserving all previous resolved fields and the unchanged mechanics fingerprint `162eac0ee3e7f012`. Export/load/remember stores configuration; it does **not** export weights, owned items or a live expedition save. Loading preserves current history and stages map changes as before.

Verification passed:

- Main game build and six focused CTest suites: pool history, Hanger, Screw, golden chests, wooden loot and preset contract. See [ctest.log](ctest.log) and [focused-tests.log](focused-tests.log).
- Native4,416 kernels/240 state transitions/two chest gates; actual physical openings/collection at75%/110%/150% room sizes, refused openings, deferred capacity, fallback Breakfast/active effects, revisit, Apply and floor descent.
- Actual Game/Renderer physical walking opens the four examples as32/255/1/58, spends four keys, collects the first two once and records permanent removal. Mouse navigation/toggle, export/load with staged map edits, Apply, retry and remembered fresh startup pass. See [game-review.log](game-review.log), the reusable harness and before/opened/tuning screenshots.
- Four independent CLI launches load schema64, schema66, schema67 and custom67 presets at165% zoom/normal vulnerability. See [cli-loads.json](cli-loads.json).
- [preset-preservation.json](preset-preservation.json) verifies every prior resolved field is unchanged, with a byte-for-byte backup of the original export. The source export remains untouched.

The initial largest-size test tried to resize150% to151%, correctly hitting the existing allowed-range guard. The fixture now changes that boundary case to149%; gameplay limits were unchanged.

## Unfinished / next

The scoped human playtest is accepted and recorded in this checkpoint. Full native item-pool contents/profile/unlocks/modifiers/global RNG/factory/scheduler/physics, broader complete room/floor allocation, remaining special contents and live expedition save/resume remain unfinished. Fallback active birth uses the accepted charged treasure adapter, not a new claim of native factory acceptance. Canyon geometry/connections, universal dodge and eight-direction controls remain deliberate exceptions; pixel/performance work stays deferred.

Next proposed: checkpoint this delivery, then D14a.24 Squeezy196 in golden chests. Preserved XML confirms golden-pool membership and the fire-delay cache; exact Tears contribution, soul-heart spawning, acquisition and stacking need verification before implementation. Include live/export/load controls and a short main-game check. The user subsequently selected this continuation (“lest go!”); implementation follows this checkpoint. No unrelated bulk parity is resumed.
