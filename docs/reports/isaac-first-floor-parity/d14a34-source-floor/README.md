# D14a.34 — supported complete ordinary rooms

Selected 2026-11-21 after accepted live resume (`f4e7d5ff`). Enabled in the main game. Developer checks pass. The user accepted this scoped main-game delivery on2026-11-21 ("Nice it works!"); this checkpoint is committed with its acceptance record. See `human-acceptance.json`.

Eligible ordinary combat/quiet rooms on the opening canyon floor receive one complete supported record. The 18-record pool preserves all 341 source slots, including grid/actor slots in pickup seed sequencing. Existing canyon room roles, geometry and connections are retained. Supported content is allocated together instead of overlaying an independent heart layer on generic encounters.

The source extractor pins the installed Basement STB hash; run `python3 scripts/isaac-reference/extract-source-floor-pool.py --check`. `source-pool.json` preserves complete source records. Source shape/doors constrain eligibility only; they do not impose Isaac room geometry.

Uniform placement is tested against finished canyon terrain, doors, grids and routes before the weighted choice. Incompatible records are filtered; a room with no fitting record is safely empty. No partial roster or generic replacement is inserted and testing resize stays available. Mandatory DeathWard progression keys remain a separate accessible exception.

TUNING → map controls → WHOLE ROOM CONTENTS is staged until Apply. Source combat rooms, source layouts and source props must also be enabled. Schema75 exports/loads/remembers the setting; earlier presets migrate enabled while retaining their previous values. Direct historical Simulation fixtures default off. Later floors, tutorial and other themes keep their previous allocation.

Limitations: this is a bounded role/terrain-filtered source-content pool, not native full-floor selection frequencies, descriptor ordering or initial RNG. Existing pickup subtype/profile, source AI/physics and special-room limitations remain. Full Fly704 and mixed414 are outside this13×7 metadata pool; the legacy mode retains them. Cross-build live saves remain incompatible: the accepted executable and old live save were preserved before changes; see `previous-build.json`. No new optional catalog expansion is selected.

Remaining: broader native pools/selection and special-room coverage, unsupported pickup/profile outcomes, cross-build save migration and full parity. Pixel/performance work remains deferred.

## Verification

- Pinned STB extraction checks all18 records/341 original singleton slots.
- Six focused CTest suites pass: complete source contents, live resume, preset contract, ordinary props, rock combat rooms and heart/rock placement. The completed coverage check exercises31 floors at75%/100%/150% settings and fixed natural quiet-room witnesses:120 reserved rooms, seven complete omissions, all18 records and1,603 slots. Actual enemies/fire/grids and supported chest/heart/coin admission match source cells; no unrelated layer is added. Door/key access, legacy-off behavior, scope exclusions, resize, serialization and identical continued combat pass.
- Actual Game/Renderer checks staged edits, Apply, schema74 migration, schema75 on/off export, invalid-load rollback and same-process restore. A separate process verifies paused restore, draft application, retry, remembered settings and a new expedition. The initial button/footer overlap was found in the rendered screenshot and corrected; `tuning-staged.png` is the inspected final arrangement.
- All77 prior resolved user settings match, including Speed1.1 and zoom165. The original preset remains byte-identical (hash in `validation.json`).
- Ordinary seed2 completes a continuous main-game walkthrough: treasure, a shop heart bought with earned money, Duke, Screw255 and descent into floor2. No debug grants/teleports or custom ore demolition were used. Fifteen milestone snapshots restore exactly. Total simulated time276.067s; this is an automated integration check, not human pressure acceptance or a performance benchmark.

`ctest.log`, `coverage-ctest.log`, `state-tests.log`, `game-review.log`, `fresh-process.log`, `walkthrough.log` and `validation.json` contain the evidence. The existing native numeric selector/descriptor and actor consumers are reused; this delivery does not claim new complete native AI/physics verification.

## Human check

The accepted handoff launched a fresh normal-health expedition using seed2 and the unchanged accepted preset. `interactive.json` records the command/save/PID. There is no direct-room teleport or test inventory. The surface layout includes:

| Displayed room | Recorded contents |
| --- | --- |
|2|1.51.0: two Frowning Gapers, two rocks, four poop grids|
|3|1.108.0: four ordinary Gapers, nine rocks|
|4|1.633.0: two ordinary Gapers, seven fireplaces, eight rocks|
|6|1.4.0: two ordinary Gapers, seventeen rocks|
|7/8/9|Existing shop / treasure / Duke respectively|

Play a few ordinary rooms and continue through the shop, treasure and boss. Check that obstacles and enemies feel like deliberate arrangements and that exits stay accessible. The map setting may be switched off and applied to recover the previous allocation for comparison. Loading old presets defaults the new setting on; historical direct-room review seeds may need the setting off.

The new save is `/home/kambo/.local/share/deathward/reviews/first-floor-d14a34/campaign.save`. Close/reopen with the command in `interactive.json` to resume. This does not overwrite the accepted D18 save. That older live snapshot needs its preserved executable; `previous-build.json` records its path, hash and resume command. Cross-build snapshot migration is still unfinished.

## Proposed next step

Commit this accepted checkpoint, then integrate the already implemented Full Fly1.704.0 and mixed Pooter/Attack Fly/poop1.414.0 records into the whole-room allocator. They currently remain available only in legacy allocation. Their source dimensions remain content metadata; fitting must preserve the canyon outlines, dynamic sizing, accepted controls and settings. The subsequent "ok, lets go!" selects this continuation after the checkpoint commit. Broader native eligibility/frequency/seed parity, special-room gaps and cross-build saves remain unfinished.
