# Silhouette review, 15 December

[Ten decisions](../review.html) · [Compare 29 matched views](compare.html) · [Transfer plan](../../../dust_devils_transfer.md)

## Play the rebuilt game

On Windows open `E:\Roughshod\canyon-transfer\silhouette`. The launchers use one native release build in `cmake\Release\deathward.exe`. Each copies the selected save to its own session. Press **Esc** to continue. Earlier review folders keep their own builds.

On Linux use `python3 scripts/canyon-review.py --root build/silhouette --short-dev --site inlet` from the repository. Substitute the site in the table for `inlet`.

| Windows | Linux site | What to check |
| --- | --- | --- |
| Play Boundary.cmd | `inlet` | Follow the boundary river from its waterfall across the bridge. |
| Play River.cmd | `ford` | Cross the interior river by the wagon. |
| Play Camp.cmd | `camp` | Walk into the entrance fire on seed 42. Check for half a heart of damage. |
| Play Fireplaces.cmd | `fires` | Walk into a burning fireplace on seed 5, put it out and repeat. |
| Play Outlaws.cmd | `outlaw` | Watch the two pale hats coming from the upper right as you move. |

The [other six checkpoints](../markers/README.md#play) use the same commands with the new folder. The playtest page identifies the source build in the screenshot link title. It reuses six Markers frames. Two matched exactly, and the remaining four differed by at most three levels per colour channel. The new captures show the camp, route, guardian and pursuer.

[![Two pursuers approaching in the first-floor encounter](outlaw.png)](outlaw.png)

## What changed in the game

The reference pursuer has a light head and a dark coat. Raising the exposure over the entire Synty character left the hat dark and washed out the jacket. [EnemyModels](../../../../src/render/EnemyModels.hpp) now uses the Dust Devils `frontier.js` bone colour `#f6d8a1` on the felt of the ordinary canyon pursuer's hat. [CanyonLight](../../../../src/render/CanyonLight.hpp) mixes that pigment into the original swatch at 214/255 strength before lighting. The strength is an art choice. The hatband, clothes, model and animation remain Roughshod's. No new gameplay or tuning field was added.

The [mesh check](../../../../scripts/canyon-outlaw-report.py) found 178 head vertices and 80 complete triangles on the selected swatch of the original 2048-pixel atlas. No triangle crossed the selection boundary. Hit flash, champion colour, poison and recovery were checked separately. Play Outlaws resumes seed 42 on floor 1, room 5, tick 36 with two live threats and six half-hearts. It comes from the same played route as the boss encounter.

## Matched captures

[Readings](readings.tsv) · [Mean absolute errors](measures.txt) · [Bridge deck](compare.html#coat-deck) · [Lantern](compare.html#coat-lamp) · [Entrance road](compare.html#coat-camp)

The [capture script](../../../../scripts/canyon-actors-reference.mjs) runs Dust Devils at `ffc1a9f`. The games share the camera projection and foot position for each comparison. The fire series uses distance from each game's own campfire. The gallery shows identical 280 × 196 windows from the 1280 × 800 frames. All eight standing headings and eight walking headings use the existing animations. The moving poses sample successive eighths of each walk cycle.

The table reports mean absolute differences from the source on a 0–255 brightness scale. Local contrast is the mean of the seven-pixel surround minus the mean of the actor mask. Internal contrast is the standard deviation inside the mask. The top quarter uses the occupied height of each character. The previous column uses Linux from `82016872` with the additional capture hooks.

| Measurement | Previous Linux | Linux | Windows |
| --- | ---: | ---: | ---: |
| Top quarter, 29 views | 73.20 | 11.59 | 11.51 |
| Whole character, 29 views | 8.53 | 3.50 | 3.46 |
| Internal contrast, 29 views | 13.97 | 2.23 | 2.23 |
| Local contrast, 29 views | 15.77 | 9.85 | 9.51 |
| Local contrast, eight original locations | 9.30 | 10.82 | 10.61 |

**Still open.** The eight original locations got worse on the last metric. The entrance road differs by over 23 levels, and local contrast still reverses sign at the lantern and on the upper deck. The [lantern](compare.html#coat-lamp) reference used to retain an opaque deck after a previous capture. A fresh source scene now shows the bridge faded to 0.19 with depth writes disabled. The reference local contrast changes from −8.69 to +4.67. Both readings are retained. The art treatment needs human review in motion.

## Verification and limitations

[Linux results](linux.txt) · [Windows results](win.txt) · [Windows build checks](windows-build.txt)

The two native builds ran the same 15 focused tests. Seed 42, 38 and 81 campaign summaries cover 18 floors and 128 fights on each platform. The first test processes stopped between seeds after finishing seed 42. The remaining seeds ran separately. Both builds reopened all five recorded moments. Each of the seven lit fireplaces removed one half-heart from the player and 10 HP from the test spider. Extinguished fireplaces did no damage. The campfire caused the same injuries as a burning fireplace.

The Linux capture test initially linked an older object with the previous exposure correction. Those measurements were discarded and the test rebuilt. The pre-change Windows captures cover the locations and fire series. Previous Windows heading captures are unavailable. The heading and effect comparisons against an earlier build therefore use Linux. The current Windows build checks the three effects and return to the original colour.

The first Windows package wrote `outlaws.save` while the launcher expected `outlaw.save`. The staging script now uses the same singular site ID as the Linux and Windows launchers. All eleven tested launchers on both platforms opened and closed the game with their source saves unchanged. The checks used muted audio. A fresh Windows package from the fixed script matched the first corrected package across 482 files, including all 18 launchers and 18 saves. The playtest page and its notes export were checked at widths of 1290 and 390 CSS pixels, along with all 29 comparison views on each platform.

Microsoft Defender quarantined an intermediate Windows test executable for the previous appearance, `work\markers-build\Release\deathward_gds_tests.exe`, as `Trojan:Win64/Injector.LM!MTB`. Its cause remains unknown. The file stayed quarantined. No antivirus settings changed. The new game and both test executables were built in a separate clean Release tree. Custom Defender scans reported no detection for these three files. The playable directory contains the game executable and no test binaries. The game hash matches the scanned release executable.

## Reproduce the checks

Use the [recording instructions](../markers/README.md#generate-matching-saves) with the current game and matching tests in a fresh directory per platform. Add `42-1-outlaw` to the checkpoint list. On Linux copy `$out/canyon-play-42/floor-1-outlaw.save` to `$root/sites/outlaw.save`. The [Windows staging script](../../../../scripts/stage-canyon-review.ps1) includes the new save when available.

For a new actor comparison, run the matching test binary in each build with `--canyon-visibility`, `--canyon-firelight` and `--canyon-outlaw`. Give each mode its own output directory under `linux` or `win` named after the mode without the prefix. The previous Linux captures in `before` use the new test harness with the earlier renderer. The two retained previous Windows groups are in `before-win`. With those folders under `$out`, run the reference and report from the repository root.

```sh
for group in visibility firelight outlaw; do
    node scripts/canyon-actors-reference.mjs "$out/before/$group" ../test-isaac
done
python3 scripts/canyon-outlaw-report.py "$out" "$out/gallery/views"
```
