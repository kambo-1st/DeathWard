# D14a.25 — Latch Key in golden chests

**Committed, 2026-11-21:** accepted Latch Key is `781ce9af`. The user selected a return to special rooms/full-floor integration; the subsequent Torn Photo proposal is superseded and remains unselected. Current work: `../d14a26-secret-access/README.md`.

Selected on 2026-11-21 (“ok, continue”) after accepted Squeezy checkpoint `3518a70a`. Main-game implementation, developer checks, actual Game/Renderer and separate CLI loads pass. The user accepted the scoped main-game playtest ("nice it works! Whats next?"); see [human-acceptance.json](human-acceptance.json). The accepted delivery is recorded in this checkpoint.

## Source verification

Pinned installed Repentance1.7.9b executable SHA256 `04469d0c3d3581936fcf85bea5f9f4f3a65b2ccf96b36310456c9626bac36dc6`. See [source/manifest.json](source/manifest.json) and `scripts/isaac-reference/capture-latch-key.py`; `--check` compares regenerated evidence without rewriting it.

- Preserved XML identifies passive343, Luck cache, `soulhearts=2`, and goldenChest membership (weight1, decrease0.4, removal threshold0.1). The supported golden order is32/196/255/343. Absence of an achievement attribute does not establish complete native profile eligibility.
- **40 original-code Luck cases** execute the count helper and additive cache slice at`0x739c75–0x739cba`: **+1 Luck per copy**, across supplied bases and counts. The supplied prior item46 contribution is zero; full cache/modifier/callback behavior remains outside this slice.
- **32 original-code health cases** execute the common fresh-acquisition gate at`0x72b689–0x72b752` and ordinary health APIs using a supplied item metadata record with the XML two soul units at offset0x60. Ordinary red capacities0/6/20/24 and available soul capacity are covered. Fresh acquisition directly grants **two soul half-heart units (one full soul heart)**; a nonfresh call grants none. This does not execute XML parsing, the full collectible wrapper or special character policies.
- **64 original-code acquisition cases** execute the real item343 dispatch at`0x72c43b`, its fresh flag, item RNG and **two5.30.0 unresolved key spawn requests**, ordinal0/1, zero velocity, radius40 free-position requests. Nonfresh calls produce none. The room-position helper and actor factory are hosted; their physics and callback behavior are not established.
- **1,088 original-code key-resolver cases** execute`0x6b48b0` for the request seeds and a supplied seed matrix. Subtype0 resolves through the existing ordinary-profile selector:49/51 single keys,1/51 golden keys, and1/51 single keys with the charged-key unlock gate off. Source subtype0 is not a collectible subtype. The rare golden outcome uses the already enabled golden-key actor; expedition seed168 verifies real Latch Key acquisition and golden-key collection at99 ordinary keys. Full unlock/profile/modifier/factory behavior remains open.
- **3,456 original-code pool cases** exercise all three availability flags, preview/commit, reduced weights, exclusions and fallback requests in the four-entry supported subset. Complete pools and profile gates remain unfinished.

## Enabled design and boundaries

The collectible uses ordinary golden-chest opening, supported pool history and physical collection. It adds owned Luck, grants soul health immediately and queues physical keys, including resolved rare golden outcomes. Keys use existing source timing, inventory cap99, reachable canyon placement and once-only collection. This distinction matters: the soul heart is granted directly; the keys must be picked up.

**TUNING → REWARDS → CHEST RULES → LATCH KEY**:

| Control | Default / testing range | Application boundary |
| --- | --- | --- |
| Chest availability | On / On–Off | New chest births retain their selected availability |
| Luck effect |100% /0–200%,5% steps | Owned copies immediately affect future Luck consumers |
| Key drops |2 /0–4,1-key steps | Next acquisition; queued/born keys retain identity/count |
| Soul half-hearts |2 /0–4,1-half-heart steps | Next acquisition; never replays already granted health |

Source values remain separate from custom testing overrides. The dedicated item RNG seed is a DW adapter; its ordered xorshift requests follow the captured source. Canyon scatter replaces source free-position/physics. Room travel retains pending/placed keys in their rooms. Apply preserves owned effect, health and undelivered earned requests (remapped to regenerated room centers); previously delivered floor pickups reset without a regrant. Descent retains owned effects/configuration/RNG/history, leaving old-floor drops behind. Retry begins fresh inventory/history with configured defaults. These are configuration controls, not a live expedition save implementation.

Schema69 (`d14a25-latch-key-v69`) adds `latch_key: {available, luck_strength, keys, soul_half_hearts}`. Exact additive catalog migration from`cb96b1960c3b4872` to`8585a1cbaea89574` retains previous fields; arbitrary content mismatches remain rejected atomically. Older presets supply the new defaults. The user’s source preset must remain untouched, including165% zoom, accepted movement/shooting/combat, canyon size/range/routes and universal dodge.

The Latch Key collectible reuses the owned Synty key mesh in the ordinary lit/shadowed scene pass. The old two-item history fixture and Hanger/Squeezy reviews deliberately retain their historical supported subsets for fixture births only; ordinary generation uses the new availability settings.

## Review and remaining work

The direct check uses `--expedition --seed 741 --review-latch-key --mute`, one golden test chest and one test key in displayed room1, normal three-red-heart health and the preserved165% user preset. A source category/pool seed selects the upgrade through ordinary code; no post-selection forced item. Ordinary generation does not insert these test resources.

The main game builds. All ten focused CTest suites pass: Latch Key, Squeezy, chest history, Hanger, Screw, golden chests, wooden chests, preset contract, heart gameplay and ordinary keys. See [ctest.log](ctest.log). The additional rare-golden acquisition/collection case also passes in [latch-key-tests.log](latch-key-tests.log). Three dynamic sizes (75%,110%,150%) cover physical chest opening, upgrade acquisition, both key collections and revisit persistence. Capacity/deferred birth, full key inventory, direct soul-health limits, owned modifiers, Apply/descent and invalid preset rejection are checked.

Actual Game/Renderer walking, chest opening, owned Luck/direct soul health/physical keys, mouse controls, export/load with staged map edits, Apply, retry and remembered fresh startup pass: [game-review.log](game-review.log). [Four separate CLI loads](cli-loads.json) cover schemas66/68/69 and custom69. [Preset preservation](preset-preservation.json) confirms all previous resolved fields are identical, the original export remains untouched and a byte-identical backup is retained. Screenshots show the owned key model and readable tuning controls. Performance measurements remain deferred; screenshot FPS is not a benchmark.

```sh
build/deathward --expedition --seed 741 --review-latch-key --mute --balance-preset /home/kambo/.local/share/deathward/reviews/first-floor-d14a25/campaign.save.balance/export.json --save /home/kambo/.local/share/deathward/reviews/first-floor-d14a25/manual/campaign.save
```

Open the chest, collect the Latch Key upgrade, then collect its two nearby keys. The review shows Luck0→1, one full soul heart added, one opening key spent and two dropped keys collected. Retry resets the check. See `interactive-latest.json` for the current launch.

The first developer run caught the missing subtype0→resolved-key adapter; this was fixed using the existing native-verified resolver and covered by the resolver matrix, physical key checks and rare golden case. No reward was silently replaced to make the test pass.

Scoped human acceptance and the user-requested checkpoint are recorded. Complete golden/treasure pools, native profile/cache/callback/global RNG/factory/physics, broader complete floor allocation, remaining special content and live expedition save/resume remain unfinished. Retained canyon shapes/connections, eight-direction controls and universal dodge are deliberate exceptions. Pixel/performance work remains deferred. Next proposed: commit D14a.25, then D14a.26 Torn Photo341 in golden chests. Preserved XML confirms its golden-pool membership and Tears/Shot Speed cache flags. Verify numeric effects, stacking and cache order before enabling live/export/load controls and a short main-game shooting check. This new slice remains unselected; no unrelated implementation is authorized.

The user selected committing Latch Key and returning to D14a’s remaining special rooms and complete-floor integration. This supersedes the proposed Torn Photo continuation; no broader collectible expansion is selected.
