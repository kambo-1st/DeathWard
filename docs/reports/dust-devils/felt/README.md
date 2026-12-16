# Extinguishing the entrance fire and checking both outlaw models

16 December 2026 · Roughshod canyon expedition · [Review all ten areas](../review.html)

## Try it

Open `E:\Roughshod\canyon-transfer\felt\Play Camp.cmd` on Windows. On Linux run `python3 scripts/canyon-review.py --root build/felt --short-dev --site camp`. Resume with Esc. Aim at the flames near the wagon and hold the right mouse button. Three hits put out this instance of the fire. Walk across the stones, leave the room and return. For seven ordinary fires use **Play Fireplaces.cmd** or `--site fires`. Each launcher opens a private copy. Use the checkpoints supplied with this build.

[Windows fire before and after](win-camp.webp) · [Linux fire before and after](linux-camp.webp) · [Character comparison](compare.html)

## What went wrong

The entrance fire had contact damage and its own flame and light. The projectile system had no target there. Earlier contact tests manually set the spent flag on ordinary fireplaces. They never required a real shot to cause that transition. The [regression on Prism](prism-fire.txt) shows 17 rounds fired at the entrance with the flame still burning. All 14 other instances went out after three or four shots.

The [entrance fixture](../../../../src/combat/CanyonCampfire.hpp) now lives in the ordinary room resident list. It keeps the original stone ring, position, radius and Dust Devils light. The native fireplace owns projectile hits, health, spent state and contact cooldowns. Its fixed identity leaves the seeded actor sequence alone. The entrance still grants no bonus loot. Ordinary fireplace rewards and the editable fire damage setting are unchanged. The renderer suppresses the extra town particle emitter and removes the flame, halo and light on the last hit.

### Gameplay checks

- [Walk and shoot test](../../../../tests/canyon_travel_tests.cpp) fires at the seed 42 entrance and seven fireplaces each on seeds 5 and 81. After a room change, the player walks over the ring and a susceptible spider stands on it. Neither takes damage. Lit contact still costs one half-heart with default settings. A dodge and the normal hurt cooldown still protect the player.
- [Game and renderer test](../../../../tests/canyon_camp_checks.hpp) fires at the launch position, reopens a disk save after one hit, finishes the fire and reopens another save. Both desktops recorded three shots, a light intensity of 15 before and zero after. Contact damage of zero, one and three half-hearts also survived export and application.
- [Saved scene tests](../../../../tests/canyon_site_checks.hpp) check lit and spent contact separately for eight fires and both targets. A lit fire reduced player health from six half-hearts to five and spider HP from 20.8 to 10.8. Spent contact changed neither.

The [Windows](win.txt) and [Linux](linux.txt) logs include the 26 canyon suites, save checks and five campaign replays per desktop. The replays covered 32 floors, 229 fights and 388 public room visits. The 1,298 actor records, 150 recorded encounter entries, eight clears after reload and floor exit gameplay summaries matched Prism on each platform. Each floor snapshot grew by 1,656 bytes for the saved fireplace. Earlier checkpoints stay with their original builds.

All 24 launcher probes passed on each desktop. Both versions of the ten-step review and the 11-view comparison passed at widths of 390 and 1290 pixels. During simultaneous Linux launch checks, the separate menu test missed the Uncapped button. The unchanged executable passed the complete menu test after the Linux launchers closed. Both results are in the Linux log.

## Visibility of the second outlaw

Dust Devils uses the same pale head for both pursuers. Roughshod retains two Synty rigs with different atlas coordinates. Only `thug_02.glb` had the pale felt. The [asset check](../../../../scripts/canyon-outlaw-report.py) identifies 178 vertices and 80 complete triangles on that rig, and 262 vertices and 110 complete triangles on `thug.glb`. Every selected vertex belongs to the head. Both use the same existing mix of the source bone colour into their original hat material. The mix is a Roughshod art choice.

The [Windows](win-poses.tsv) and [Linux](linux-poses.tsv) tables compare each character with the seven-pixel margin around its own projected mask. Positive gap means a darker character than the background. The figures below are mean absolute errors on a scale of 0–255. The first 42 views retain the Prism survey. The four stair poses are a separate check.

| Comparison | Windows, Prism → Felt | Linux, Prism → Felt |
|---|---:|---:|
| Body brightness, 42 views | 5.107 → 3.679 | 5.084 → 3.656 |
| Background gap, 42 views | 10.675 → 9.412 | 10.891 → 9.645 |
| Body brightness, four bridge and chute poses | 16.936 → 1.948 | 16.933 → 1.946 |
| Background gap, same four poses | 20.997 → 7.742 | 20.620 → 7.535 |
| Body brightness, four stair poses | 18.143 → 2.559 | 17.874 → 2.687 |
| Background gap, same four poses | 7.880 → 9.804 | 7.326 → 10.377 |

**Still open.** Contrast direction now agrees on the [west span](compare.html#west-span). Four survey views remain reversed on both desktops, namely the [east landing](compare.html#east-end), [chute top](compare.html#top-mark), [lantern](compare.html#coat-lamp) and [walk past the lantern](compare.html#pass-5). On the separate stair test, [ascent](compare.html#ascent) and [return](compare.html#return) now have reversed contrast. The local background, including the cliff and vegetation, differs visibly. The 16 new Linux turn views also show improved body brightness and worse gap error. Keep these differences open for play review.

The same input and pose gave identical masks for 85 Windows pairs and 105 Linux pairs. Only the eight second-outlaw stair and bridge windows and the additional 17 normal Linux turn and recovery windows changed. Hit, champion and poison colours stayed intact on the paired tests. The new Windows second-outlaw turn set has no earlier counterpart. Its baseline columns are blank.

## Reproduce

Run `deathward_canyon_travel_tests --fires` and `deathward_gds_tests --canyon-camp <output-directory>` with matching game assets. The camp test also captures the lit and spent views. To regenerate the [comparison](compare.py), set `platform` to `linux` or `win`, and point `old` and `current` to the corresponding Prism and Felt game test executables. Use a shared capture folder. The Linux baseline for `outlaw-second` includes the new test selector with the Prism renderer. Use that selector only on the current Windows build.

```bash
for group in camera visibility span underpass pursuit firelight outlaw outlaw-second
do
    if [ "$platform" = linux ] || [ "$group" != outlaw-second ]
    then
        "$old" "--canyon-$group" "$out/base-$platform/$group"
    fi
    "$current" "--canyon-$group" "$out/new-$platform/$group"
done
"$current" --canyon-camp "$out/new-$platform/camp"
```

From the Roughshod root, use the adjacent Dust Devils checkout at the pinned source revision `ffc1a9f`. Both outlaw turn sets share the same source role, positions and headings.

```bash
node scripts/canyon-camera-reference.mjs "$out/base-linux/camera" ../test-isaac
for group in visibility firelight outlaw
do
    node scripts/canyon-actors-reference.mjs "$out/base-linux/$group" ../test-isaac
done
for group in span pursuit underpass
do
    node scripts/canyon-actors-reference.mjs "$out/base-linux/$group" ../test-isaac "--$group"
done
python3 docs/reports/dust-devils/felt/compare.py "$out" ../test-isaac
```
