# D14a.33 — sacrifice surroundings, first playable slice

The accepted first-two-offering interaction is committed as `2af7bc40`. The user requested continuation on2026-11-21. This is the first slice of the surrounding recorded13.7.0 arrangement, **not the completed nine-slot room**. The user accepted this scoped interactive slice on2026-11-21 ("nice aweomse now whats next?"). The checkpoint is not yet committed; full native acceptance remains open.

## Enabled gameplay

- The ordinary source1000 rock at(11,1) and source1940 web at(1,5) now surround the accepted central spike interaction. Both use the same uniformly scaled content coordinates, without changing canyon outlines, room sizes or corridors.
- Placement checks all nine recorded positions against finished terrain and passage clearance. The enabled rock must leave the center and web reachable from every passage. A failed fit omits both new objects and keeps the accepted central interaction; it never blocks testing resize. Future solid props still require their own combined navigation check before admission.
- The rock blocks walking and shots, survives ordinary gunfire, and ordinary inventory dynamite removes its collision. It reuses the existing ordinary source-rock path and suppresses the unrelated custom coin producer.
- The web uses the existing source-derived four-update contact cadence, square footprint and accepted-walking steady-speed adapter. Walking slows while touching it; universal dodge retains its accepted absolute speed. Dynamite removes the web and its effect expires normally. Fire/NPC/native status-scheduler parity is not newly claimed.
- Destroyed rock/web state survives room revisits. Testing **Apply map changes** regenerates the current floor and restores the arrangement while retaining health/build/configuration, as already required by D02. Retry starts a fresh room.
- Dedicated sacrifice sites now exclude unrelated randomized breakables. This fixes a D32 allocation leak that could add generic rocks/barrels alongside the recorded content.

## Preserved settings and boundaries

Existing TUNING → REWARDS → SOURCE ROOM LAYOUTS → SACRIFICE **ROOM** allocation governs the whole site and remains staged until Apply. SOURCE room layouts/props are required. Existing offering on/off/cost controls remain live and retain their meaning: disabling offerings does not remove surrounding scenery.

No tunable or schema change is introduced. Schema74 export/load/remember and older migrations retain the accepted map/view/combat settings. `previous-user-preset-v74.json` is an exact backup, with source path/hash in `preset-backup.json`; the original file is not overwritten. Default zoom remains165%. Configuration persistence is distinct from gameplay-save reconstruction.

The central spike seed and its two-offering penny sequence remain unchanged. New content has a separate DW descriptor-seed adapter, advancing the native singleton RNG once for every original slot, including deferred slots. Source floor selection, the native grid initialization wrapper and exact native geometry are not claimed.

## Source and checks

`capture-sacrifice-layout.py` reads the installed special-room STB13.7.0, checks all nine C++ slot identities/coordinates against it, and executes1,161 original RNG slot steps (129 seeds ×9). The main C++ suite compares those outputs. It reuses the D27 web evidence:896 native contact cases and1,440 player-motion states. The native web capture is reproducible with `--check`.

```sh
PYTHONPATH=/tmp/deathward-native-emulator python3 scripts/isaac-reference/capture-sacrifice-layout.py --check
PYTHONPATH=/tmp/deathward-native-emulator python3 scripts/isaac-reference/capture-secret-contents.py --check
```

Build, five focused CTest suites (the corrected sacrifice fixture passed on its focused rerun), generated75%/100%/150% sizes, actual Game/Renderer and unchanged77-field preset checks pass; see `validation.json`. Some neighboring size settings legitimately omit an incompatible site; testing regeneration remains available and returning to compatible settings restores it. Native bounded comparisons do not constitute full actor acceptance.

## Short human check

The review opens directly in seed2/displayed room5 with normal health and the accepted165% preset. Walk across the pale web to feel the slowdown, then step away. Shoot the ordinary rock: it should remain. Bomb either object, leave and return: it must stay removed. The accepted spike interaction still permits only two offerings.

```sh
build/deathward --expedition --seed 2 --review-sacrifice --mute --balance-preset /home/kambo/.local/share/deathward/reviews/first-floor-d14a32/campaign.save.balance/export.json --save /home/kambo/.local/share/deathward/reviews/first-floor-d14a33/interactive-review/campaign.save
```

## Remaining work

Six surrounding slots are still absent: four alternate rocks1002, TNT1300 and the yellow pressure plate4500.1. They are not rendered as inert lookalikes or substituted with ordinary props. The plate is a separate random reward/combat event, not a spike-off switch. Its outcome consumers and the alternate-rock/TNT behavior require their own verified integration.

Next proposal: commit this accepted slice, finish alternate-rock/TNT behavior with a short shoot/bomb/revisit check, then implement the pressure plate and verify the combined arrangement. Third-and-later sacrifice offerings, native floor selection/grid seeding/physics/status/save equivalence, ultra-secret room, map artifact and coherent complete-floor integration remain open. Pixel/performance work remains deferred.
