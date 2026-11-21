# D14a.21 — ordinary wooden-chest loot

Selected on2026-11-21 (“ok, lets go!”), following scoped golden-chest acceptance. D14a.20 is committed as `f95b2f13`. This delivery replaces the simplified wooden-chest pickup-only selector in the main game. The user accepted the scoped playtest on2026-11-21 (“cool, its awesome, whats next?”); see [acceptance](human-acceptance.json). This delivery's commit remains pending; complete native equivalence is not claimed.

Ordinary wooden chests now resolve pickup bundles, a pill, a trinket, another wooden chest or a golden chest. The source outcome weights, ordered requests and seed advancement are retained. The owned chest model, small scale, lid animation, free touch opening, solid collision and eight-direction controls remain unchanged. Contents resolve once on actor admission, survive later tuning edits and room revisits, and wait with their original identity when placement/capacity is blocked.

## Short human check

```sh
build/deathward --expedition --seed 741 --review-wooden-chests --mute --balance-preset /home/kambo/.local/share/deathward/reviews/first-floor-d14a21/campaign.save.balance/export.json --save /home/kambo/.local/share/deathward/reviews/first-floor-d14a21/manual/campaign.save
```

This runs the main game at the retained165% zoom, normal health and normal vulnerability. The explicit review flag adds five labelled test chests and two test keys in the entrance room. Their seeds demonstrate the five source outcomes; their placement/frequency and starting keys are **test fixtures**, not native floor-selection claims. Ordinary expeditions do not add this group or the test keys.

- Walk into the labelled chests to open them freely.
- Collect the pill; use the existing **F** binding (or the exported alternative binding).
- **WOOD INSIDE** and **GOLD INSIDE** produce nested chest actors using the same accepted model/scale. The golden child needs a key under the accepted golden-chest rules.
- Leave/revisit: opened chests do not repay. Retry after death rebuilds the fixture. Closing and rerunning the command also starts a fresh check.

Tuning → Rewards → After Clear → **Chest Rules** has **Wood Loot: Source / Previous**. It changes future wooden-chest births immediately. Existing closed/open chests retain their policy and resolved contents; golden-chest rules are independent. Export, Load Preset and Use Next Expedition preserve the switch in schema65. Earlier schemas migrate to the selected source rules while retaining every prior resolved setting. Map edits remain staged until Apply; unrestricted Apply resets floor actors and removes the review group while preserving the owned build/configuration. Retry recreates the fixture with the selected policy.

## Native evidence

[Capture script](../../../../scripts/isaac-reference/capture-wooden-chests.py), [manifest](source/manifest.json), [ordered trace](source/native-contents.csv) and [assembly](source/contents.asm) use installed Repentance1.7.9b, executable SHA256 `04469d0c3d3581936fcf85bea5f9f4f3a65b2ccf96b36310456c9626bac36dc6`.

The original variant50 branch executes its RNG, weighted selector, batch counts and ordinary modifier queries in544 supplied DropRNG cases. Its append callback records requests instead of creating world actors. No collectible-pool calls occur in this ordinary empty-inventory capture. C++ matches every category, ordered request, drop seed and final RNG state.

| Outcome | Native weight |
| --- | ---: |
| Trinket | 10 |
| Wooden chest | 1 |
| Golden chest | 1 |
| Pill | 10 |
| Pickup bundles | 78 |

The ordinary bundle count is `max(2, next % 4)`: two bundles for three of the four count-roll outcomes, three for the remaining one. Each bundle retains the ordinary coin35/heart20/key15/bomb30 selection and per-request seeds. This replaces the previous always-bundles/50:50 two-or-three-bundle adaptation. The Source/Previous override retains that historical policy only when explicitly selected.

Downstream resolution remains bounded: existing ordinary subtype gates, the existing13 pill colors/14 supported health-stat effect pool, Cancer/Whip Worm trinkets, and the accepted bounded golden-chest consumers. Golden-key and Troll/Megatroll requests use their existing physical actors. Troll/Megatroll fuse/pursuit use the shared accepted bag-bomb controls; native global MT conversion remains the previously documented seed adapter. Unsupported profile/modifier/pool behavior is not silently claimed as implemented.

## Integration and verification

- Source selection applies to ordinary clear-award, preplaced and nested wooden chests. Existing room eligibility, descriptor seeds, source31's rock enclosure and clear-award odds remain unchanged.
- Runtime checks cover all five categories, physical pill collection/use/identification, nested wooden/golden actors, rare golden keys/Troll/Megatroll bombs, once-only payout, capacity-delayed seed preservation and future-birth tuning boundaries.
- Nested placement now checks the full solid chest admission footprint before accepting a scatter candidate, including characters and physical pickups. A reproduced crowded-review failure kept retrying a pickup-sized point that could never fit the child chest. The new check chooses another valid point while retaining the same request. Geometry/scale and ordinary movement collision are unchanged.
- The initial preplaced-room regression exposed a missing wooden Troll-bomb dispatch; it is corrected and covered by explicit rare-outcome cases.
- Actual Game/Renderer verification covers five test outcomes, physical movement/collection and the queued pill-use action, nested actors, mouse tuning, export/load/remember, staged Apply, revisit, retry and fresh startup. The harness waits for the queued use action to execute in a game update.
- Source31 regression fixtures cover75%/10-tile range,110%/14–18-tile range and150%/20-tile range, including real rock demolition, source placement, loot and revisit. These existing natural witnesses supplement the explicitly seeded five-chest review.
- Preset tests cover schema64 migration,65 roundtrip, reference/type/override rejection, and retention across Apply/floors/retry. Four fresh CLI processes load63/64/65/custom65 at165% zoom.

See `verification.json`, `ctest.log`, `game-verification.log`, `cli-loads.json` and the preserved screenshots for final results. The source64 user export remains untouched; `review-preset.json` adds only the new source-policy default. `test-custom-preset.json` contains the staged-map test export; `test-control-preset.json` restores the recorded map while retaining the changed wooden policy.

## Remaining work and next proposal

The scoped human review is accepted; this delivery's commit remains pending. Full pill/trinket/collectible pools and depletion, special chest modifiers/stages, native opening wrappers/timing/physics/global RNG, broader floor allocation and live expedition save/resume remain unfinished. Pixel/performance work stays deferred.

Next proposed: commit D14a.21, then D14a.22 Wire Coat Hanger (item32) as another supported golden-chest collectible. The preserved item XML identifies its fire-delay cache and achievement139; preserved golden-chest pool8 includes it. Verify the exact native effect, stacking and acquisition eligibility before enabling it, then provide live/export/load support and a short shooting comparison. The current collectible branch remains restricted to Screw. This proposal is not selected and does not authorize broader item parity.
