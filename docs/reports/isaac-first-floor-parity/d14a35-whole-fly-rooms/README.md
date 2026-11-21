# D14a.35 — whole-room flying encounters

Selected after accepted D14a.34 (`5edf597a`). Enabled in the main game; developer checks pass. The user accepted the scoped integration and requested this checkpoint commit on2026-11-21 ("nice commit it..."). See `human-acceptance.json`.

The existing Full Fly1.704.0 (two Full Flies) and mixed1.414.0 (eight Pooters, twelve Attack Flies, twenty poop grids) join the whole-room allocator. The pinned source pool now contains20 records and383 original singleton slots. No enemy balance/AI or catalog changes are selected.

Source shape5/13×14 and shape8/26×14 remain metadata. Original door positions are preserved in `source-pool.json`; selection projects them onto canyon cardinal sides and uses an explicit any-shape numeric query. This is an adapter, not native shape/floor selection parity. Each record is uniformly centered and checked against finished terrain before the weighted draw. Flying actors use the existing flight mask above the accepted wider poop; player doorway routes remain separately checked. Incompatible complete records are omitted without blocking resize.

Existing WHOLE ROOM CONTENTS and SOURCE/layout controls stage generation until Apply. All existing enemy tunables, schema75 export/load/remember, retry/floor/live-save boundaries remain. Old live snapshots still require their matching executable; `previous-build.json` preserves the D14a.34 build and resume command.

Remaining: full native pool/frequency/seed/profile/actor equivalence, remaining special contents and cross-build save migration. Pixel/performance work remains deferred.

## Verification and scope

The extractor verifies20 pinned records and383 source slots. The allocation suite covers33 generated floors,128 reserved rooms, all20 records and1,600 admitted slots, with seven complete omissions. Three additional flying-room fixtures exercise real projectile kills, source poop destruction/revisit, identical continued state after restore, unrestricted resizing and next-floor setting retention. These fixtures use explicit god mode/positioning for collision testing; they do not establish native pressure parity.

Seven focused suites now pass: source allocation, Full Fly behavior, mixed-fly native force comparisons, two legacy mixed-room geometry sizes, live save/resume and native numeric room selection. `ctest.log` includes an initial harness failure: the new test called a launch-only review helper after resizing an active room. The corrected direct active-room assertion passes in `coverage-ctest.log`; no production resize change was needed. `state-tests.log` preserves the completed coverage output.

Actual Game/Renderer checks both natural encounters at the accepted100% room scale, independently edits the existing Full Fly/Pooter/Attack Fly controls, then checks export/load/remember, Apply smaller/back and retry. All78 schema75 resolved values match D14a.34 before the explicit test edits, and the original user export remains byte-identical. Separate-process mixed-room resume retains the roster, tuning and pending map edits. See `game-review.log`, `fresh-process.log` and the inspected screenshots.

The ordinary seed2 walkthrough now includes the two Full Flies, collects treasure, visits the shop, defeats Duke, collects Screw and descends to floor2 at normal health without debug grants/teleports. Fourteen milestone restores match. This route reached the shop with four coins and full red health and made no purchase; it is not another shop-purchase acceptance. The user subsequently accepted the scoped main-game handoff; this does not establish exhaustive native pressure parity.

## Human handoff

Primary review: seed207, naturally selected1.414.0 in displayed room4, with the original100% room-size/7–9 range/165% zoom preset. A fresh zero-tick save is prepared through the actual Game API so reopening starts paused at normal health: press Resume to fight. Death retry returns to the same naturally generated encounter. This is a direct-entry review, not a forced template or altered inventory. `interactive.json` records the exact command and save.

Secondary review: seed2/source704/displayed room4 uses the same settings and WHOLE ROOM CONTENTS mode. It remains part of ordinary generation; no review flag is needed for it to be selected. The dense mixed record is rarer at the accepted room size because its whole footprint must fit the finished canyon; unsupported rooms never receive a partial roster. Do not interpret this bounded, fit-filtered pool as native floor frequency or shape selection.

The accepted integration is included in this checkpoint. Next proposed: remaining recorded sacrifice-room alternate rocks/TNT, then the yellow plate. This commit request does not select new implementation. Broader native room-selection work, remaining special-room contents, profile/actor equivalence and cross-build saves remain open; optional catalog expansion is not resumed automatically.
