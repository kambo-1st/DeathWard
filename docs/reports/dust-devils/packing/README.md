# Enemy population changes on a cleared plateau

On seed 42, changing **Enemy population** from 1 to 4 could spawn an enemy exactly where the player stood. The player lost half a heart without moving. In the fixed build, the nearest enemy starts 2.69 world units away and the player still has three full hearts after five idle ticks.

[Compare the frames](compare.html) · [Previous distances](old.txt) · [Current distances](new.txt) · [All ten areas](../review.html)

## Play the case

1. Open `E:\Roughshod\canyon-transfer\packing\Play Crowd.cmd` or run `python3 scripts/canyon-review.py --root build/packing --site crowd` on Linux. Each launch copies a private save. Earlier encounters are skipped and the west plateau is already clear.
2. In **Game Tuning**, search for **Enemy population**. Type **4** and choose **Apply & rebuild floor**.
3. Resume with **Esc**. Look by the barrel. The cowboy should have room to move as the eight enemies appear. Normal damage stays on.

For the whole expedition use **Play Canyon.cmd** in the same folder. It uses its own save. The executable is `cmake\Release\deathward.exe`. The launcher supplies the expedition and tuning flags.

## Why the position changed

Game Tuning used to rebuild a room, choose a position for the player, and only then multiply its inhabitants. The west plateau has two enemies at population 1. Its third authored slot coincided with the player's saved position.

[Game Tuning](../../../../src/core/GameTuning.cpp) now sends the requested population to [the simulation](../../../../src/combat/Simulation.cpp). The replacement floor receives the existing simulation limits and the full encounter before the return point is chosen. The existing search keeps the requested point when it is safe, otherwise it takes the nearest qualifying floor cell. Each living enemy needs its radius plus 1.5 units of clearance. The source slot stays fixed.

A very crowded room can still lack a cell with that margin. The existing fallback prioritizes walkable ground so experimental resizes remain available. No immunity was added. The five-tick check covers this particular spawn, and later attacks can still hurt the player.

## Verification

- The [Game regression](../../../../tests/canyon_encounter_checks.hpp) forces the population change to fail at the enemy limit. The saved expedition bytes, applied profile and edit revision stay identical. Restoring the limit and applying the same draft succeeds. All eight enemies pass the distance check.
- The gallery uses the Linux game renderer with a fixed camera. Both runs begin in the same spot. The shared starting frame, immediate results and fifth ticks can be opened at full size.
- [Source comparison](reference.txt) uses Dust Devils at `ffc1a9f`. On each desktop 4,403 authored enemy positions across 259 seeds matched within 0.000008 world units. The earlier 366-floor generation check exercised crowded settings. The injury appeared during a live rebuild.
- [Linux](linux.txt) and [Windows](win.txt) each passed 13 selected suites, visitor and tuning checks, 14 launcher checks and five preview reloads. Four normal-damage replays covered 24 floors and 171 fights per platform. Seeds 42, 38 and 81 had identical exit and body records to Sole. Fire checks include damage to both sides, 14 lit approaches and 14 spent approaches.
- The first Linux run failed a 1920×1080 HUD check. The same test binary passed in isolation. That test now uses the existing four-corner framebuffer check after a resize. Linux passed the full rerun and Windows passed the revised atlas test after its initial 13 passes. The game binaries were unchanged by this test edit. The original cause remains unconfirmed.
- The snapshot guard caught the changed method declaration. The regenerated header digest passes with 236 records and 2,457 fields. Both [review pages](review.txt) passed navigation, image, note export and link checks at two widths.

Visual acceptance is pending. See the [transfer status](../../../dust_devils_transfer.md#implementation-status) for remaining differences.
