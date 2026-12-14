# Timber · Play the same canyon at two sizes

[Choose a layout](../minimap/compare.html#layouts) · [Compare the cliffs](../survey/compare.html) · [Review all ten decisions](../review.html)

Open `%LOCALAPPDATA%\Roughshod\canyon-transfer\timber\Play Layout.cmd` on Windows. Press **1** to start at 110%. Close the game, open the shortcut again and press **2** for 111%. Walk down the same track toward the bridge. Press **M** to see how the first branches line up. Each launch starts a private run. **X** closes the menu.

On Linux, use the commands below from the repository root. Replace the last argument with any layout from the table.

```sh
python3 scripts/canyon-review.py --layout 42-9-110
python3 scripts/canyon-review.py --layout 42-9-111
```

To test resizing without a restart, open **Esc → Game Tuning → Rooms → Size and routes**, adjust the scale and select **Apply & rebuild floor**. Save a named experiment to reuse the change. To resume an existing expedition, use its own save path. **Play Canyon.cmd** and **Play Wide Canyon.cmd** keep using their separate saves.

| Key | Layout | Rooms | Size | Seed |
| --- | --- | ---: | ---: | ---: |
| 1 | [42-9-110](../minimap/presets/42-9-110.json) | 9 | 110% | 42 |
| 2 | [42-9-111](../minimap/presets/42-9-111.json) | 9 | 111% | 42 |
| 3 | [72-10-75](../minimap/presets/72-10-75.json) | 10 | 75% | 72 |
| 4 | [13-11-110](../minimap/presets/13-11-110.json) | 11 | 110% | 13 |
| 5 | [15-12-150](../minimap/presets/15-12-150.json) | 12 | 150% | 15 |
| 6 | [38-13-75](../minimap/presets/38-13-75.json) | 13 | 75% | 38 |
| 7 | [83-14-111](../minimap/presets/83-14-111.json) | 14 | 111% | 83 |
| 8 | [879-15-150](../minimap/presets/879-15-150.json) | 15 | 150% | 879 |

![Eight Linux entrances in menu order, read left to right across each row](entrances.jpg)

These are reduced captures of the actual Linux launches, ordered left to right across each row. The first pair differs by one percentage point. The profiles keep the existing uncapped setting and 250% vegetation.

## Verification

- [Sixteen main-game launches](launches.tsv) used the Windows menu and Linux command, with sound muted. Every private save contained the selected expedition seed and the entire matching experiment, checked against the exported JSON. All sixteen games closed cleanly. The Windows cancel choice created no save. The tests left the 292 recorded checkpoints available.
- [Browser checks](browser.txt) covered the eight menu numbers, commands, download links and original Ridge map comparisons. An initial assertion expected a relative address. The browser resolved the link to a local file URL. The rerun checks the full URL.
- [The travel test](../../../../tests/canyon_travel_tests.cpp) repeats seeds 241–480 using the 14–18 tile range, first at 110% and again at 111%. It checks the public room types, floor seed, boss, ordered connections and initial locks before walking. Both entrance dimensions must resolve to the same nominal spans at the new scale. It walks to the keys, pays locks, visits every public room and descends through the exit. It clears encounters with a test command and protects the player. These runs measure traversal. The separate [17 campaign replays](../trestle/replays.tsv) cover normal damage.
- [The 480 runs](walks.tsv) cover 1,455 pairs of floors. Each desktop passed 2,910 floors, 35,302 public room visits, 67,810 crossings and 6,508 lock payments. The [full route logs](comparison.txt) matched across platforms after converting line endings. Each digest covers the sorted filenames with a newline before the contents. The Linux folder was `ember-linux` and the Windows folder was `ember`. The earlier [75% and 150% tests](../routes/README.md) used seeds 1–240. Reprocessing those logs reproduced the original table.

## Repeat the route check

After building `deathward_canyon_travel_tests`, run this from the repository root using a fresh log directory. On Windows choose the matching Release executable. Omit `--run` to validate an existing log directory.

```sh
python3 scripts/canyon-road-sweep.py --fine --jobs 4 --run build/deathward_canyon_travel_tests build/fine-walks
```

The playable tests use the same Timber executable, source art and balance. No visual approval has been recorded.
