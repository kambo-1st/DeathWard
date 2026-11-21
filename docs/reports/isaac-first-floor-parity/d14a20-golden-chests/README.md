# D14a.20 — locked golden chests

Selected on 2026-11-20 by “yes you are right, lets go!” after scoped acceptance of D14a.19. That golden-key checkpoint is committed as `4f456be6`. Golden chests are enabled in the main game and scoped human-accepted on2026-11-20 (“nice itgs working, what next?”); see [acceptance](human-acceptance.json). The checkpoint commit remains pending. Full native equivalence is not claimed.

A naturally selected opening-floor template `1.87.0` supplies one golden chest and no enemies or other source contents. Touching it with no key leaves it closed. One ordinary key opens it once; an owned golden key opens it without consuming finite stock, including at zero keys. Opening and resolved contents persist on room revisit. The owned chest model, small scale, lid hinge, lighting/shadows, solid collision and navigation are retained, with a gold material.

## Human check

Launch recorded seed741 with the preserved165% preset:

```sh
build/deathward --expedition --seed 741 --review-golden-chest --mute --balance-preset /home/kambo/.local/share/deathward/reviews/first-floor-d14a20/campaign.save.balance/export.json --save /home/kambo/.local/share/deathward/reviews/first-floor-d14a20/manual/campaign.save
```

The review starts directly in displayed room6 at normal health, zero keys and no golden-key effect. The chest is naturally generated; only the two clearly labelled loose test keys are added by this CLI flag. They are absent in ordinary expeditions.

1. Walk into the gold chest before collecting either key: it stays closed.
2. Collect **ORDINARY TEST KEY**, then touch the chest: it opens and spends one key. Collect the contents; leave/revisit if desired.
3. Close the review and rerun the command above for a fresh chest (Retry also works after death). Collect **GOLD TEST KEY** instead and touch the chest: it opens with no finite-key cost.

Tuning → Rewards → After Clear → Golden Chests provides opening on/off and key cost0–5, one key per step. These apply immediately to unopened chests. Opened state and already resolved loot remain fixed. Export, Load Preset and Use Next Expedition include both controls. Existing map edits remain pending until Apply. Apply regenerates floor contents while retaining owned player resources/configuration; it does not recreate the two review test keys. A size change can select a different source room, including no template87; restore the recorded map or retry with the recorded preset for this check. Resize remains unrestricted.

## Source evidence and limits

[Capture manifest](source/manifest.json), [contents trace](source/native-contents.csv) and [opening trace](source/native-opening.csv) come from the preserved installed Repentance1.7.9b executable, SHA256 `04469d0c3d3581936fcf85bea5f9f4f3a65b2ccf96b36310456c9626bac36dc6`. Reproduce using `scripts/isaac-reference/capture-golden-chests.py` in the existing native-reference Python environment.

- 544 original golden-chest content branches execute native RNG/weighted choice/batch queries with supplied DropRNG state and ordinary empty inventory. C++ agrees on category, ordered requests, each drop seed, final RNG state and collectible-pool request seed.
- Native category weights are trinket10, ordinary chest1, golden chest1, card10, collectible20 and pickup batches58. Batch count is2–6; the retained native modifier draw and subsequent coin/heart/key/bomb requests preserve their order.
- 24 opening comparisons cover finite counts0/1/2/5/98/99, golden ownership on/off and opened/closed subtype. The original UseKey path proves the selected one-key/free-gold rule. This slice starts after an assumed-absent bypass trinket query and ends before TryOpenChest; earlier physical callbacks and the complete opening wrapper remain unverified.
- [Recorded room](source/source-room.json) is read from the preserved `01.basement.stb`. The existing eligible433-template selector, descriptor-derived seed and original spawn-slot sequencing select it. Canyon placement and floor allocation are retained adaptations; this is not native floor frequency or geometry acceptance.
- The native collectible resolver is **hooked**, recording pool8 and returning supported Screw255. It does not execute native pool selection/depletion. The actual supported collectible is Screw, with its existing Tears/Shot Speed effect. [Pool8 inventory](source/golden-pool.json) records the remaining source entries.

The enabled runtime keeps the native category weights but uses existing bounded downstream pools: Screw for collectibles, Cancer/Whip Worm for trinkets, and Temperance for cards. Ordinary subtype resolution reuses the previously verified ordinary resolver with its existing profile gates. Gold-key outcomes and Troll/Megatroll bombs use their accepted actors; bomb fuse/pursuit use the existing bag-bomb controls. The bag golden-key toggle controls the bag producer only; chest golden-key admission is independent. Nested wooden chests retain the earlier pickup-batch-only adaptation. No new golden-chest clear-reward chance is enabled.

Birth/opening delay remains the accepted DeathWard chest timing (.8s/.4s), with deterministic reachable scatter and a persistent solid body. Native animation/physics, full modifiers, global RNG, complete card/trinket/item pools, depletion and factory callbacks are unfinished.

## Verification

- Main executable and focused targets build.
- Six focused suites pass: golden chests, ordinary chests, preplaced chest layouts, golden keys, shop bags and preset contracts.
- Actual Simulation checks cover all six native categories, real Screw collection/stat changes, ordinary/golden nested chests, no duplicate payout, deferred-capacity seed preservation, rare golden keys/bombs, blocked/dead/birth/disabled guards, custom costs, and closed/open walk/dodge collision.
- Schema64 strictly validates reference/resolved/override controls, migrates earlier presets with opening enabled/cost1, and rejects malformed/conflicting values without partial application.
- Actual Game/Renderer verification covers no-key refusal, ordinary/golden test-key collection and spending, mouse-operated controls, export/load/remember, pending map edits, Apply/revisit/retry and fresh remembered startup. Screenshots are preserved alongside the harness.
- Natural source87 works at75% with a10-tile room range and100% with a14–18-tile range (seed741, displayed room6). The150%/20-tile witness legitimately omits source87; restoring100%/14–18 live regenerates it. This is two positive natural layouts plus an absence/resize check, not three positive source selections.
- Four fresh CLI processes load schemas62/63/64/custom64 with165% zoom, normal vulnerability and both chest controls verified; see [CLI results](cli-loads.json).
- [Focused suites](ctest.log), [final chest regression](final-ctest.log) and [actual Game verification](game-verification.log) record completion. A failed early harness assumed source87 survived every1% map edit; the corrected check tests retained state, restores the recorded map, then inspects its newly generated chest. This was a harness indexing failure, not a production crash.

`review-preset.json` preserves every previous resolved setting and adds only the new defaults. `test-custom-preset.json` is the actual staged-map export from verification; `test-control-preset.json` restores recorded map geometry while retaining the changed chest controls for CLI testing. Neither changes the original D14a.19 user export.

## Remaining work / next proposal

The scoped playtest is accepted; this delivery's commit remains pending. The golden-chest collectible/card/trinket pools, source opening/lifecycle/physics, complete source floor allocation, other special rooms/milestone items and live expedition save/resume are unfinished. Pixel/performance work remains deferred.

The recommended next small delivery is D14a.21, the ordinary wooden-chest outcome selector: its current always-pickup-batches policy is still an explicit adaptation. This is a proposal, not selection or automatic bulk continuation.
