# Gauntlet · Late floors and combat saves

[Inspect the ambush and seven more fights](compare.html) · [All ten decisions](../review.html) · [Transfer plan](../../../dust_devils_transfer.md)

## Play

Open `E:\Roughshod\canyon-transfer\gauntlet\Play Ambush.cmd` and press Esc. On Linux run `python3 scripts/canyon-review.py --root build/gauntlet --site ambush`. The two birds start near the river. Watch the pale one as it approaches the player from the lower left. Try a dodge. The character has half a heart.

For the other checkpoints, open **Play Late Floors.cmd** in the same folder. On Linux replace `--site ambush` with `--late 7` or another digit from this table. The game opens paused on a private copy. Reopening the launcher resets just that attempt.

| Key | Start | Seed | Health |
| --- | --- | ---: | --- |
| 1, 2, 3 | Entrance to floor 5, 6 or 7 | 42 | Half a heart |
| 4, 5, 6 | Boss on floor 5, 6 or 7 | 42 | Half a heart |
| 7 | Floor 5, room 2, where the reload first diverged | 42 | Half a heart |
| 8 | Floor 5, room 8, where the test player needed a change of approach | 42 | Half a heart |
| 9 | Floor 6, room 7, with 13 initial threats | 2 | One heart |
| 0 | Floor 8, room 8, with six initial threats | 15 | Half a heart |

Each checkpoint includes the health, inventory and enemies earned on the route. No invincibility, free health, teleports or difficulty adjustments were used. The recorded player picked up some rewards and chose the first option when offered a choice. These runs give specific situations for review. They do not predict the health of a typical player.

**Keep existing saves with their original builds.** Stencil and its saves remain in `E:\Roughshod\canyon-transfer\stencil`. The archive schema and build fingerprint changed. Earlier saves lack some enemy state. The existing game compatibility check rejects a mismatched save and preserves it.

## A reload changed the fight

The [initial run](initial.txt) diverged on both systems after resuming seed 42, floor 5, room 2. A Linux diagnostic observed the first state difference after one step, a different position for enemy 4 after three, and a player discrepancy by step 143. The [archive generator](../../../../scripts/persistence/generate-fields.py) only visited fields declared directly on each class. It skipped the inherited clock, destination, momentum, destination flag, stuck counter, walk frame, walk axis and tick counter in five controllers. A round trip could reproduce the same bytes while losing those fields twice.

The generator now visits each base class, records the inheritance relationship in the schema and serializes the base before the derived fields. The [focused regression](../../../../tests/expedition_save_tests.cpp) failed with the earlier generator. It reads all eight fields back on Leech, Spitty, Vis, Knight and Brain. The generated archive contains 236 records, 2,457 declared fields and five base subobjects. Ordinary campaigns and canyon saves use the same archive.

The [encounter test](../../../../tests/canyon_completion_checks.hpp) now branches from a freshly loaded game, using the same simulation commands after resume. It compares survival, active room, clear state, health and position to within 0.00001 world units after every command, then compares the full serialized expedition at clear. All eight fights passed on both systems, including 1,772 steps in the original failure and 1,538 in the riverside ambush. Floor-exit snapshots also matched the corresponding uninterrupted recordings.

Two historical screenshot fixtures used actors that had already died on the recorded routes. The seed 2 split now shows both children on their shared birth tick, then the spider three ticks later. Seed 15 now checks the actual mirror volley and two frames of the bird attack. The actors, attacks and timing in the game are unchanged.

## How quickly can a player get hit?

The [150 entries](entries.tsv) cover all fights in seeds 42, 2 and 15. Each row represents an actual first step in the active encounter. The team can reproduce the tests from the commands below.

- No damage occurred on the entry step. All 150 began with dodge available. In 106 fights the idle player took damage within 180 ticks. A zero in the idle column means no hit during that observation.
- For each of eight directions the test released controls for 15 ticks, then held a direction for 45 ticks. A separate copy also tapped dodge on tick 16. The walking and dodge columns count directions with zero damage over the full second, including the initial wait. The tests used no firing.
- Every entry had at least two safe walking directions and four safe dodge directions. All eight worked in 90 walking tests and 125 dodge tests. These results cover the sampled entries and the first second only.
- The earliest idle hit was tick 32 at 60 ticks per second on seed 42, floor 7, room 5. Two walking directions and seven dodge directions avoided it for the first second. The gallery shows the loaded situation, tick 15 and tick 31. This remains a priority for human review.

[Linux evidence](linux.txt) · [Windows evidence](win.txt) · [Gallery checks](review.txt)

Each desktop passed 22 selected canyon suites, the exhibition regression and the expedition save tests. The five campaigns with seeds 2, 15, 38, 42 and 81 covered 32 floors, 229 fights and 388 public room visits per platform. Recorded actor and floor-exit results for 38, 42 and 81 match Stencil when excluding archive size. The first attempt to automate Linux window checks lacked the local Xlib package path. The rerun used the existing test tools. The first Windows recording with the extra ambush frames stopped during floor 4. After confirming that the process had ended, the recording was repeated from the start. The earlier failed tests and the new evidence are separate.

## Repeat the checks

Use a fresh output directory for each platform and matching game and test builds. Generate the saves locally. Each campaign records normal gameplay, then replays it.

```sh
out=$(mktemp -d /mnt/e/Roughshod/canyon-transfer/checks/late.XXXXXXXX)
for seed in 42 2 15; do
  build/deathward_gds_tests --canyon-pressure "$seed" "$out/canyon-play-$seed" > "$out/$seed.log" || exit 1
done
build/deathward_gds_tests --canyon-checkpoints "$out" scripts/canyon-late-slots.txt
ctest --test-dir build -R '^expedition_save_resume$' --output-on-failure
```

Use the equivalent Windows test executable for the second output directory. Pass the Windows directory as `-LateDirectory` to [the staging script](../../../../scripts/stage-canyon-review.ps1). For a clean Linux build, the three start saves are `floor-N.save` and the others are `floor-N-entry-R.save` in the corresponding seed folder. The [slot list](../../../../scripts/canyon-late-slots.txt) is in key order from 1 through 9, then 0. The ambush is `canyon-play-42/floor-7-entry-5.save`.

```sh
python3 docs/reports/dust-devils/gauntlet/verify.py "$linux_out" "$windows_out"
```

The verifier checks both entry tables, the earned saves, clear times and screenshot dimensions. Add `--output "$new_directory"` to write the measurements and lossless Windows images for the gallery. The route and character comparisons remain in the [transfer plan](../../../dust_devils_transfer.md#implementation-status). Visual equality, legibility during movement and human difficulty acceptance are still open.
