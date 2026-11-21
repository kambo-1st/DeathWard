# D18 dependency: live expedition save/resume

Selected after the user accepted the continuous first-floor walkthrough: **“Nice it works! Commit and continue.”** The accepted D14a.33/full-floor checkpoint is committed as `1ba92ae5`. This delivery adds persistence to the normal game; it does not select more props/items or certify full Isaac parity.

**Scoped human acceptance recorded on 2026-11-21:** “nice it works, commit!” The user accepted the main-game save/resume check and requested this checkpoint commit. Full native parity and cross-build migration remain open.

## Behavior

- Closing the window or choosing **Save and quit** saves the live expedition. Opening the same campaign restores it **paused**; press **Keep going / Esc**.
- Current floor/room, terrain and corridors, player injury/build/resources, enemy runtime states, emitted attacks, timers, RNG streams, pending rewards, collected pickups, shop purchases, opened doors/chests, destroyed scenery and special-room state are serialized explicitly.
- Applied tuning, unapplied map edits and remembered next-expedition settings are distinct snapshot fields. A pending resize still requires **Apply map changes**. The applied default zoom is restored; temporary camera gestures and held input commands are reset.
- Existing milestone checkpoints now contain the live snapshot, with an additional checkpoint every ten simulated seconds. Clean exit always saves the current state. A crash can lose progress after the last successful checkpoint.
- `--expedition` does not replace an already restored run. An explicitly supplied `--balance-preset` still requests the usual live/staged configuration changes; omit it when checking exact restoration of live tuning.
- **Retreat**, death resolution and victory still end the expedition. Retry remains available during the existing death workflow. The save-slot menu offers “Resume floor …” and does not replay the story intro for a resumable expedition.

## Save integrity and compatibility

Campaign format15 embeds the snapshot and pending summary in the same existing checksum/fsync/atomic-replace transaction. There is no second state file that can drift from the campaign. Serialization writes individual values/containers, never object memory, padding, addresses or handles. Counts and allocation are bounded; restored room/terrain references and identity are validated before publishing the candidate.

The snapshot includes a field-schema identifier, a conservative game-source/compiler build identity and the mechanics fingerprint. **This initial format requires the same compatible build and mechanics.** Changed builds are rejected with the original save preserved; cross-version migration is not implemented. This is deliberate fail-closed behavior, not a promise that a developer save survives future code edits. Existing campaign formats1–14 remain readable; their summary-only interrupted runs cannot recover actor state that was never stored.

The generated field visitor covers232 reachable types/2426 declared fields. Explicit exceptions: immutable mechanics are rebound by fingerprint plus the saved regular-HP override; consumed audio is discarded; collision/attractor lookup caches and a static floor-name pointer are rebuilt. All mutable simulation collections, timers, queues and private RNG state are included. Applied HP is not reapplied to live actor injury during loading.

`SnapshotHeaders.txt` makes a changed persistent header fail configuration until the field generator is reviewed/regenerated. The ordinary build does not require Clang Python bindings. Development regeneration uses matching Python `clang` bindings/libclang, for example:

```sh
PYTHONPATH=/tmp/dw-resume-tools LIBCLANG_FILE=/usr/lib/llvm-14/lib/libclang.so.1 python3 scripts/persistence/generate-fields.py
```

Use `--check` for a read-only consistency check. Review added types and explicit exclusions when regenerating; a raw pointer is rejected by the generator.

## Verification

Developer checks pass: four focused CTest suites; four recorded encounter round trips with matching subsequent states; actual Game/Renderer and separate-process resume; fifteen exact full-floor milestone restores through floor2; and actual CLI/window close, including a failed write that kept the application open and previous checkpoint intact. See `validation.json` and accompanying logs. The core suite compares exact serialized state and subsequent tick-by-tick combat after loading, including the selected source414/51/505/47 rooms. It also exercises atomic-write failure, corruption, truncation, incompatible schema, wrong expedition identity, slot presentation, explicit retreat and legacy interrupted recovery.

`game-review.cpp` links actual main-game objects, exercises Game/Renderer lifecycle and reloads a fixture in a separate process. Its setup includes explicit state fixtures; those are persistence tests, not natural gameplay/native parity evidence. The accepted ordinary full-floor driver is separately reused to check the floor-two resume boundary.

Observed final integration-fixture save:898,767bytes and48.8ms clean-close transaction on this machine. This is one observation, not a performance acceptance or a worst-case bound.

## Human check

1. Play an ordinary expedition; take damage, collect a pickup or buy something.
2. Choose **Save and quit**, then reopen the same `--save` path.
3. Press **Keep going / Esc** and check your room, hearts, inventory and changed room contents. A second reopen should keep them too.

The interactive launch manifest records the review save and exact command. Reopen the current review from the repository with:

```sh
build/deathward --expedition --mute --save /home/kambo/.local/share/deathward/reviews/first-floor-d18/campaign.save
```

The user's original165% preset remains unchanged.

## Still unfinished

Cross-build migration, exhaustive actor/status and crash/fault coverage, and performance acceptance remain open. This does not complete D18/D20 or full native parity. Next proposed gameplay integration is coherent source-floor allocation/content using the already enabled actors/items; broader source pools/economy and remaining special-room/collectible scope remain separate deliveries. Pixel/performance work remains deferred beyond recording this save's observed cost.
