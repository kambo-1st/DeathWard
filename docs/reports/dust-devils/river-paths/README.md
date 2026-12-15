# River approaches on small floors

Open **`E:\Roughshod\canyon-transfer\creek`** for the rebuilt Windows game. **Play Boundary.cmd**, **Play River.cmd**, **Play Camp.cmd**, **Play Fireplaces.cmd** and **Play Stair.cmd** each open a private copy of a checkpoint. The first four use the [same starting scenes](../bend/README.md) as the previous review. Press **Esc** to resume. **Play Canyon.cmd** starts or resumes seed 42 with ordinary damage and progression.

On Linux use `python3 scripts/canyon-review.py --site inlet` for the boundary river. The other three sites are `ford`, `camp` and `fires`. Use `python3 scripts/canyon-review.py --landing --short-dev` for the west stair. Click the top of the stairs on the left and check that the upper encounter starts. This checkpoint skips the previous fights.

The [desktop checks](creek.txt) include five real launches per platform, the game and checkpoint hashes, 16 boundary crossings, 20 interior crossings, and the 75% walks on seeds 160, 172 and 183. On Linux the first stair window check stopped when the monitor failed to read a growing log on E:. Its separate rerun passed. The [23 paired captures](desktop.tsv) compare the two desktop builds. The largest mean absolute channel difference was 0.481 or less on a 0–255 scale. The earlier Windows `bend` review and its saves remain available.

All seven generated fireplaces and the campfire injured the player by one half-heart and a susceptible spider by 10 HP in isolated contact tests on each platform. Extinguishing the seven ordinary fireplaces prevented both injuries. The entrance campfire stays lit.

| Earlier bank on seed 61 | Repaired approach | After climbing |
| --- | --- | --- |
| [![Deep water at the foot](old.webp)](old.webp) | [![Continuous bank](approach.webp)](approach.webp) | [![Player reaches the plateau](ascent.webp)](ascent.webp) |

These are main game captures at 1280 × 800. The first two share the same camera and save setup. The first uses the terrain implementation from `17ff0768`. It reproduced the obstruction before any combat started. The last two use the repaired terrain. The game reopened the lower landing save and walked the running player to the upper fight. Human visual review is open.

The [Windows tests](windows.txt) passed the turn, stair, both river courses and fire checks. The [approach](windows-approach.webp) and [ascent](windows-ascent.webp) each differed from Linux by less than 0.37 per channel on average on a 0–255 scale. Both desktop launchers opened the saved approach.

## Cliff checks after the river changes

The [source comparison](../survey/README.md#reproduce) ran again on both builds with `--cliff-floor-audit`. It generated fresh Dust Devils images from `ffc1a9f` for each platform's camera and room measurements. The two sets of 36 reference images were pixel-identical. The resulting [Linux](../survey/linux-metrics.txt) and [Windows](../survey/windows-metrics.txt) measurement tables were byte-identical to their archived counterparts.

| Result across 36 views and 20 geometry comparisons | Linux | Windows |
| --- | ---: | ---: |
| Lowest cliff silhouette overlap | 99.991329% | 99.991329% |
| Highest mean absolute RGB error out of 255 | 0.432 | 0.368 |
| Highest 99th percentile channel error out of 255 | 7 | 6 |
| Largest nearest-vertex distance in either direction | 0.00002291 | 0.00002291 |

The dry terrain check disables river carving. Its RGB comparison excludes three pixels at the sand boundary. [Compared with the archived images](archived.tsv), 21 of the 22 Linux views in the [gallery](../survey/compare.html) matched exactly. In the 150% twelve-room view for seed 255, two adjacent pixels changed by one level in a single channel. A dash means the gallery did not archive that view. These checks cover dry cliffs. The river scenes above have their own captures and still need visual approval.

## What failed

In the smallest 10-tile rooms the west stair can project past the room edge. The perimeter river cut through its foot. The survey already protected the additional lookout stairs from flooding. The bank now follows both original timber approaches too, using the surveyed 2.35-unit radius and easing back to the riverbed by four units. The river planner, room centres and trail samples are unchanged.

On seed 273 the player could stop in the shallows on a click route to a locked room. The planned path cleared the deep channel by roughly 0.00001 vertical units at its closest sample. The usual 0.04-unit arrival tolerance allowed an early turn. The player now finishes that small step if the shortcut crosses deep water and the planned segment is clear. Manual controls, player radius and wading depth are unchanged.

## Evidence

The first [eight failing walks and reruns](walks.txt) cover seeds 18, 32, 45, 56, 61, 92 and 105 at 75% with ten tiles, plus seed 273 at 110% with 14–18 tiles. All eight reruns reached the final exit, covering 51 floors, 612 public room visits, 1,177 crossings and 114 lock payments. They walk the player with damage disabled and use a test command to clear fights. The [Linux tests](tests.txt) also exercised the 36 river layouts and fire contact.

The full baseline sweep on `17ff0768` found [14 failures in 960 walks](repaired.tsv). Eleven approached the west stair, two tried to collect guaranteed keys and one turned early on the way to a lock. All 14 reached the final exit after the repairs, covering 79 floors, 950 public visits, 1,821 crossings and 173 payments. The intermediate run on `e185588a` stopped after 442 logs and is excluded.

### Full route rerun

The Linux travel test from `093dfd11` completed all 960 walks. The counts for every seed and size matched the earlier tables below byte for byte. These are counts of visits, crossings, lock payments and keys. The checks at adjacent sizes also compare each public room, passage and lock across the two newly generated layouts. They allow the world coordinates to change.

| Seeds | Size and tile range | Walks | Floors | Visits | Crossings | Locks paid | Keys |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| [1–240](../routes/walks.tsv) | 75% with 10 tiles and 150% with 20 tiles | 480 | 2,820 | 34,204 | 65,708 | 6,274 | 7,234 |
| [241–480](../layouts/walks.tsv) | 110% and 111% with 14–18 tiles | 480 | 2,910 | 35,302 | 67,810 | 6,508 | 7,468 |
| Total | | 960 | 5,730 | 69,506 | 133,518 | 12,782 | 14,702 |

### Normal damage

The [17 normal-damage campaigns](replays.txt) used the earlier `17ff0768` gameplay. Fifteen completed both recording and replay. On seeds 2 and 15 the automated player died during recording, on floors six and eight respectively.

### Low-health fights

The original controller reproduced both deaths on the repaired banks. It entered seed 2's sixth-floor fight in room 7 with two half-hearts and seed 15's eighth-floor fight in room 8 with one. After the three usual approaches fail on simulation copies, the test player now looks ahead 38 ticks instead of 20. It still makes decisions every seven ticks. The simulation receives a single sequence of ordinary controls. Health, damage, enemy counts, collision, fight duration limits and production code remain unchanged.

[Linux and Windows both replayed the two expeditions](low-health.txt) from the start, covering 14 floors, 101 fights and 171 public room visits per platform. The test compares the full serialized state at each floor exit against that run's recording. The results show that both routes are playable with normal damage. They do not measure difficulty for a human player.

The [17 Linux campaigns](replays.tsv) combine 15 successful runs from the first batch with those two separate reruns on the same gameplay build. The first batch returned a failure status for the two deaths. Across the completed replays, the player cleared 740 fights on 103 floors and visited 1,253 public rooms. Ten fights required an alternative approach. Only the two above required the longer forecast. Nine campaigns ended on the last half-heart.

The [actor audit](cast.tsv) recorded 4,048 observations across 169 identities. Each observation had a model at its recorded tick. Visual quality and coverage of unobserved encounters remain open.

## Waterfall and guaranteed key

The subsequent [seed 123 check](key.txt) found a required key at ground height −0.236716 on floor four. The lowest walkable bed is −0.12. The waterfall had deepened the otherwise accessible shelf. Waterfall selection now accounts for the path from the room centre to the key. Even in a tight layout the additional pool depth tapers off before the key. Neither key placement nor the planner's random stream changes.

After this fix, the Windows and Linux travel tests each walked all five floors at 75% with ten tiles, visited 61 public rooms, collected 13 keys, and paid 11 locks in 118 crossings. The `creek` launchers include this change.

## Repeat

Run these commands from the repository root with a display available. Use a fresh output directory for the playable save.

```sh
cmake --build build --target deathward deathward_gds_tests deathward_canyon_travel_tests
ctest --test-dir build -R '^canyon_(river_key|river_stair|river_turn|ford|river_map|fire_walk|camp|six_floor_replay|eight_floor_replay)$' --output-on-failure
./build/deathward_gds_tests --canyon-bank build/landing
python3 scripts/canyon-review.py --root build --landing --short-dev
```

For the full route check, choose a new output directory on a drive with spare space. The following commands use the E: mount under WSL. Each comparison checks the full per-seed table.

```sh
out=$(mktemp -d /mnt/e/Roughshod/canyon-transfer/checks/repeat.XXXXXXXX)
python3 scripts/canyon-road-sweep.py "$out/extreme" --run build/deathward_canyon_travel_tests --jobs 4 > "$out/extreme.tsv"
python3 scripts/canyon-road-sweep.py "$out/fine" --fine --run build/deathward_canyon_travel_tests --jobs 4 > "$out/fine.tsv"
cmp "$out/extreme.tsv" docs/reports/dust-devils/routes/walks.tsv
cmp "$out/fine.tsv" docs/reports/dust-devils/layouts/walks.tsv
```
