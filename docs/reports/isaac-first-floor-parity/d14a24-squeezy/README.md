# D14a.24 — Squeezy in golden chests

Selected on 2026-11-21 (“lest go!”) after accepted pool-history checkpoint `00d95846`. Squeezy196 is integrated into the main game; developer verification, actual Game/Renderer and CLI checks pass. The user accepted the scoped main-game playtest (“nice perfect! Continue”); the accepted delivery is committed as `3518a70a`. See [human-acceptance.json](human-acceptance.json).

## Playable check

```sh
build/deathward --expedition --seed 741 --review-squeezy --mute --balance-preset /home/kambo/.local/share/deathward/reviews/first-floor-d14a24/campaign.save.balance/export.json --save /home/kambo/.local/share/deathward/reviews/first-floor-d14a24/manual/campaign.save
```

The explicit review opens displayed room1 with one golden chest, one test key, normal three-heart health and the unchanged165% user preset. Shoot first, open the chest and collect Squeezy, then shoot again. Two full blue soul hearts appear nearby; walk onto both to add two soul hearts above the red health. Retry resets the check. The fixture selects an actual source category/pool seed and uses ordinary chest opening/history/drop/collection code; it does not force the final item after selection. Ordinary generation does not add its test chest/key.

With the accepted custom preset, zero/one/two copies produce approximately **1.92727 / 2.66114 / 3.09589 shots per second**; actual ten-second Simulation shooting gives **20 / 27 / 31 shots**. This is Squeezy's source-derived contribution around the user's accepted base, not a claim that the custom base equals Isaac's starting attributes. Shot speed, range, damage, movement, eight-direction input and universal dodge remain unchanged.

## Source verification

The installed Repentance1.7.9b executable is pinned to SHA256 `04469d0c3d3581936fcf85bea5f9f4f3a65b2ccf96b36310456c9626bac36dc6`. See [source/manifest.json](source/manifest.json), the CSV traces and `scripts/isaac-reference/capture-squeezy.py` (`--check` regenerates and compares without rewriting).

- Preserved `items.xml` defines passive196 with the `firedelay` cache and no achievement attribute. `itempools.xml` includes it in goldenChest with weight1, DecreaseBy0.4 and RemoveOn0.1, between Hanger32 and Screw255 in the supported subset. Absence of an achievement attribute is not full native profile eligibility acceptance.
- **480 original-code stat cases** execute the combined Squeezy/Hanger/Onion/Screw inventory queries and ordinary curve. Squeezy contributes **+0.4 raw Tears per copy**, before the nonlinear fire-delay curve; it is not a flat+0.4 shots/second. C++ actual Simulation stats match the source results across supplied bases and stacked copies.
- **64 original-code acquisition cases** execute item196's switch dispatch to`0x72bbda`, the new-pickup flag, RNG and both ordered spawn requests. Fresh acquisition requests **two5.10.3 full soul-heart actors**, ordinal0/1, with zero velocity and source free-position radius40. A nonfresh call emits none. The room-position helper and actor factory are hosted; their full implementation and native physics are not executed.
- **1,728 original-code pool cases** cover both availability controls, preview/commit, remaining weights, temporary/permanent exclusions and fallback requests using supported32/196/255 in XML order. C++ compares selected identity, post-RNG and every state field. Existing D14a.23 two-item kernels/sequences remain regression evidence with Squeezy explicitly excluded from those historical fixtures.

The ordinary stat contribution is read through native item-count helper`0x73b3b0`, integrated at`0x72fc21–0x72fc8c`; pickup dispatch is`0x72b944–0x72b995`, and source requests are`0x72bbda–0x72bc89`. Full cache/character/modifier/callback/native factory/seed/physics acceptance remains open.

## Enabled behavior and configuration

**TUNING → REWARDS → CHEST RULES → SQUEEZY** provides:

| Control | Default / testing range | Application boundary |
| --- | --- | --- |
| Chest availability | On / On–Off | New chest births; born chests retain availability |
| Tears effect |100% /0–200%,5% steps | Owned copies' future attacks; existing wait/bullets remain |
| Full soul-heart drops |2 /0–4,1-heart steps | Next Squeezy collection; pending/born drops retain count/timing |

Golden collectible requests now use the restricted **Hanger/Squeezy/Screw** subset. The accepted history rules remain: previews do not consume; opening commits once; collection permanently excludes the supported item; temporary room exclusions reset on entry. Disabling history uses fresh nonconsuming selection from the available supported entries. Complete golden/treasure pools remain unfinished. Historical `--review-chest-pool` intentionally retains its two-item example, and the Hanger stacking review excludes Squeezy for its two fixture births; neither changes ordinary generation.

Collecting Squeezy records the owned passive and queues physical soul hearts once. A dedicated DW item seed stream uses the captured xorshift request sequence; the initial seed remains an explicit adapter. Reachable canyon scatter substitutes for native free-position/physics. The existing soul-heart appearance/collection path supplies the amount, capacity admission, once-only health change and cleanup. Appearance speed is snapshotted at collection. Full health leaves the pickup on the floor; blocked terrain/capacity defers admission without changing identity or adding more requests.

Room travel retains pending/placed hearts in their room. Apply retains earned but undelivered requests and remaps their origin to the regenerated room; delivered pickups reset with the rest of the testing floor and are not recreated by restoring the owned item. Descent retains the owned effect, configuration, pool history and item RNG; old-floor physical/pending hearts are left behind. Retry/new expeditions clear owned state/history and retain the configured defaults. Rebuilding an owned build never invokes the fresh-acquisition gifts.

Schema68 (`d14a24-squeezy-v68`) adds `squeezy: {available, tears_strength, soul_hearts}` to reference/resolved/overrides. Older presets migrate to enabled/100%/two hearts. Exact additive catalog migration from`162eac0ee3e7f012` to`cb96b1960c3b4872` preserves all previous fields; arbitrary mismatched content is still rejected before application. Export/load/remember stores configuration, not a live expedition save. Map edits remain staged and Apply remains unrestricted.

The pickup uses original editable low-poly geometry in `src/render/Renderer.cpp`; no source bitmap artwork is imported.

## Verification

The main game builds and all eight focused CTest suites pass: Squeezy, chest history, Hanger, Screw, golden chests, wooden chests, preset contract and heart gameplay. See [ctest.log](ctest.log), [focused-tests.log](focused-tests.log) and [squeezy-tests.log](squeezy-tests.log). This includes actual stat consumers, three dynamic room sizes, key/opening/history, physical soul-heart timing/collection, full-health refusal and later admission, current firing wait/emitted attacks, independent controls, stacked items, capacity retry, Apply, floor descent and schema67→68 migration/rejection. Actual Game/Renderer physical walking, one-key opening, Squeezy pickup, both heart collections, ten-second shooting, mouse tuning, export/load with staged map edits, Apply, retry and remembered startup pass; see [game-review.log](game-review.log) and the reusable harness/screenshots. Four separate CLI loads (schemas66,67,68 and custom68) retain165% zoom and normal vulnerability; see [cli-loads.json](cli-loads.json). [preset-preservation.json](preset-preservation.json) records exact prior-field preservation and a byte-for-byte backup; the original export is untouched.

## Unfinished / next

The scoped human playtest is accepted and recorded in this checkpoint. Complete golden/treasure item pools, full native profile/unlocks/cache/callback/global RNG/factory/physics, broader complete room/floor allocation, remaining special contents and live expedition save/resume remain unfinished. Canyon shapes/connections, eight-direction firing and universal dodge remain explicit exceptions. Pixel/performance work stays deferred.

Next proposed: D14a.25 Latch Key343 in golden chests. Preserved XML confirms golden-pool membership, the Luck cache and two soul half-heart units. Verify the exact Luck contribution, key acquisition, stacking and health behavior before implementing live/export/load controls and a short main-game check. The user subsequently selected D14a.25 ("ok, continue"); see [Latch Key progress](../d14a25-latch-key/README.md). No unrelated bulk parity is resumed.
