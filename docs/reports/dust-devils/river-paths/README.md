# River approaches on small floors

The Windows [four-scene review](../bend/README.md) remains available on E: with its original executable and matching saves. This is a separate follow-up build. For the compact west stair on Windows use `E:\Roughshod\canyon-transfer\work\Play Stair.cmd`. On Linux run `python3 scripts/canyon-review.py --root build/flow --landing --short-dev`. Press Esc, click the top of the stairs on the left, and check that the upper encounter starts. This checkpoint skips the previous fights.

| Earlier bank on seed 61 | Repaired approach | After climbing |
| --- | --- | --- |
| [![Deep water at the foot](old.webp)](old.webp) | [![Continuous bank](approach.webp)](approach.webp) | [![Player reaches the plateau](ascent.webp)](ascent.webp) |

These are main game captures at 1280 × 800. The first two share the same camera and save setup. The first uses the terrain implementation from `17ff0768`. It reproduced the obstruction before any combat started. The last two use the repaired terrain. The game reopened the lower landing save and walked the running player to the upper fight. Human visual review is open.

The [Windows tests](windows.txt) passed the turn, stair, both river courses and fire checks. The [approach](windows-approach.webp) and [ascent](windows-ascent.webp) each differed from Linux by less than 0.37 per channel on average on a 0–255 scale. Both desktop launchers opened the saved approach.

## What failed

In the smallest 10-tile rooms the west stair can project past the room edge. The perimeter river cut through its foot. The survey already protected the additional lookout stairs from flooding. The bank now follows both original timber approaches too, using the surveyed 2.35-unit radius and easing back to the riverbed by four units. The river planner, room centres and trail samples are unchanged.

On seed 273 the player could stop in the shallows on a click route to a locked room. The planned path cleared the deep channel by roughly 0.00001 vertical units at its closest sample. The usual 0.04-unit arrival tolerance allowed an early turn. The player now finishes that small step if the shortcut crosses deep water and the planned segment is clear. Manual controls, player radius and wading depth are unchanged.

## Evidence

The first [eight failing walks and reruns](walks.txt) cover seeds 18, 32, 45, 56, 61, 92 and 105 at 75% with ten tiles, plus seed 273 at 110% with 14–18 tiles. All eight reruns reached the final exit, covering 51 floors, 612 public room visits, 1,177 crossings and 114 lock payments. They walk the player with damage disabled and use a test command to clear fights. The [Linux tests](tests.txt) also exercised the 36 river layouts and fire contact.

The [17 normal-damage campaigns](replays.txt) used the earlier `17ff0768` gameplay. Fifteen completed both recording and replay. On seeds 2 and 15 the automated player died during recording, on floors six and eight respectively. Those results remain open. The larger route sweeps and the replay of the updated game are separate checks.

## Waterfall and guaranteed key

The subsequent [seed 123 check](key.txt) found a required key at ground height −0.236716 on floor four. The lowest walkable bed is −0.12. The waterfall had deepened the otherwise accessible shelf. Waterfall selection now accounts for the path from the room centre to the key. Even in a tight layout the additional pool depth tapers off before the key. Neither key placement nor the planner's random stream changes.

After this fix, the Windows and Linux travel tests each walked all five floors at 75% with ten tiles, visited 61 public rooms, collected 13 keys, and paid 11 locks in 118 crossings. This last change is in source and the Linux main build. The Windows scene launchers retain the executables used to create their saves.

## Repeat

Run these commands from the repository root with a display available. Use a fresh output directory for the playable save.

```sh
cmake --build build --target deathward deathward_gds_tests deathward_canyon_travel_tests
ctest --test-dir build -R '^canyon_(river_key|river_stair|river_turn|ford|river_map|fire_walk)$' --output-on-failure
./build/deathward_gds_tests --canyon-bank build/landing
python3 scripts/canyon-review.py --root build --landing --short-dev
```
