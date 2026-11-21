# D14a.36 — sacrifice alternate rocks and TNT

Selected by the user on2026-11-21 after accepted D14a.35 (`e5a9814a`). Main-game integration and developer verification pass. The user accepted the scoped delivery and requested its commit and continuation on2026-11-21 ("nice, commit and continue"). Full native acceptance remains open.

## Enabled scope

Recorded13.7.0 now adds all four1002 alternate rocks and the1300 TNT. These surround the accepted ordinary rock, web and central two-offering spikes. The4500.1 yellow random-event plate remains absent. All nine original slot identities and RNG ordinals are preserved.

The four alternate rocks use the ordinary Basement pot branch. They block walking/shots and require demolition. Their supported outcome is nothing, one/two physical coins or one/two ordinary hostile Spiders. Exact source outcome/count RNG is retained; existing physical pickup admission and ordinary Spider consumers handle birth. Pots resolve once at destruction, preserve pending outcomes under capacity pressure and cannot repay after revisiting or reopening. The existing PROP REWARDS switch affects future rolls; it does not cancel already resolved drops.

TNT uses a separate typed prop, not the historical powder barrel. Native damage advances a four-stage counter by one per ordinary bullet, with the native additional1/3 step; bullet damage does not change that counter. A demolition hit completes it. Collision opens at state4; detonation follows three30Hz updates (0.1s). Its source100 damage/75-coordinate radius uses the established outgoing ×3.2 and11/260 spatial adapters. Player damage is two half-heart units; universal dodge and Book immunity remain effective. The blast demolishes neighboring eligible props and arms other source TNT. A saturated event queue retains a due explosion until admission; it cannot vanish or duplicate. Historical barrels retain their existing behavior.

All six solid props share a uniform finished-terrain fit. The combined collision must leave passage routes to the center and web accessible. Incompatible arrangements are omitted together, leaving the accepted central interaction and unrestricted testing resize available. Source canyon shapes and connections are retained.

## Configuration and persistence

No new tuning field/schema is introduced: existing schema75 SACRIFICE ROOM/source-layout controls govern allocation until Apply; PROP REWARDS is live for future outcomes. All78 accepted preset fields, including zoom165%, are retained. Applied/draft/remembered settings keep their existing boundaries. Apply resets floor props/outcomes while retaining the player/build and expedition identity; retry starts fresh.

Live snapshots now include source prop outcomes, delivery cursor, damage counter and fuse. The accepted prior executable is preserved outside the repository; see `previous-build.json`. Old snapshots still require their matching executable: cross-build migration is unfinished. This delivery does not overwrite the user's original preset or previous save.

## Source evidence and limits

`capture-sacrifice-rocks-tnt.py` executes150 supplied TNT hit cases,15 update/countdown cases, three rejected rock hit calls and4,096 original alternate-rock outcome cases against the hash-pinned installed1.7.9b executable. Native explosion-argument construction is executed to its world-call boundary (100 damage,75 radius,flags0x1004). The original rock destruction, TNT initialization and rare-drop branches are archived. See `source/manifest.json` and the CSVs.

The supported ordinary profile explicitly disables Quarter/Swallowed Penny availability for pots, and unsupported TNT trinket availability. Rare profile/catalog outcomes remain unfinished; they are not replaced with custom coins or rerolled. Held-modifier branches are outside this slice. Source global RNG acquisition and native grid constructor seeds are not reproduced: the retained room descriptor ordinal seed and DW combat random draw are explicit adapters. Source thrown-Spider arrival/pickup scatter, native grid-radius/ray selection and complete scheduler/factory/collision acceptance remain open. The current 3D blast visibility and accepted physical birth adapters are retained.

```sh
PYTHONPATH=/tmp/deathward-native-emulator python3 scripts/isaac-reference/capture-sacrifice-rocks-tnt.py --check
ctest --test-dir build --output-on-failure -R 'sacrifice_(destructibles|spikes)_delivery'
```

## Verification and short human check

Build, five focused CTest suites, all native comparisons, generated75%/100%/150% sizes and actual Game/Renderer checks pass. Real inventory dynamite opens the cluster; a three-TNT fixture chains and demolishes its terminal rock exactly once. Runtime countdown checks pass at30/60/120Hz partitions. Queue pressure retains due blasts/drops. Mid-fuse live snapshot trajectories remain identical; a separate process restores destroyed TNT and staged map edits. Original user preset SHA256 is unchanged and all78 schema75 fields match the accepted export. See `validation.json`.

The first shooting-test assertion counted emitted bullets, including bullets still in flight. It was corrected to count actual impact transitions: low/high bullet damage produces the same two-to-four impacts. This was a harness correction, not a production shooting change.

The main game opens seed2/displayed room5, at normal health, paused for handoff. Resume, inspect the four clay pots and red TNT box, then bomb the bottom cluster. TNT should detonate; nearby pottery should break. Ordinary shots should leave pots intact. After opening access, gunfire can detonate TNT too. Leave/revisit and close/reopen: destroyed props must remain destroyed. Retry restores fresh props.

```sh
build/deathward --expedition --seed 2 --review-sacrifice --mute --save /home/kambo/.local/share/deathward/reviews/first-floor-d14a36/campaign.save
```

## Remaining work

Scoped human acceptance is recorded in `human-acceptance.json`. Next selected: the yellow random-event plate and its supported event consumers, followed by the combined nine-slot check. Later sacrifice offerings, rare/profile outcomes, full native special-room/actor/floor equivalence and cross-build save migration remain unfinished. Pixel/performance work stays deferred.
