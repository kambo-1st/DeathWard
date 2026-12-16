# Spurs · Outlaws on the west stair

[Compare 12 views](compare.html#stride) · [Canyon playtest](../review.html) · [Transfer decisions](../../../dust_devils_transfer.md)

**16 December 2026.** The first outlaw wears the Dust Devils red jacket, dark trim and turquoise scarf on the existing Western rig. Compare the [stair foot](compare.html#lower) and [mid-stride](compare.html#stride) with [the second outlaw climbing](compare.html#ascent). The second outfit stays unchanged. On Windows, open `E:\Roughshod\canyon-transfer\spurs\Play Pursuit.cmd` and press **Esc**. Try **Play Outlaws.cmd** for the live fight. On Linux run `python3 scripts/canyon-review.py --root build/spurs --site pursuit`.

## What changed behind the stair

The original Dust Devils road opens behind the outlaw. The expedition uses larger, configurable rooms. On seed 42 the side road between sites 4 and 5 moves away from the stair, leaving dark cliff behind the same pose. The earlier isolated crossing also has different surroundings. Comparing the character against only one of these backgrounds can give the wrong impression of how much the outfit matters.

The [game test](../../../../tests/canyon_actor_checks.hpp) now starts the actual nine-room expedition, fixes the camera and actors for each pose and exports the generator inputs. The [browser test](../../../../scripts/canyon-actors-reference.mjs) renders both the original scene at `ffc1a9f` and a second scene that uses the fitted room dimensions, road layout, seed and grid. The second scene uses [the source field and cliff generator](../../../../scripts/canyon-survey-reference.mjs) in separate modules. It receives no Roughshod triangles or rendered pixels. Dust Devils still supplies the characters, props, lighting and camera. Background objects can differ between games.

Each desktop has **42 expedition views** covering eight stair poses, eight deck and chute poses, ten underpass poses and sixteen visibility checks. In the fitted comparison, all eight stair poses agree on whether the figure is lighter or darker than its surroundings in both Quill and Spurs. The different background explains why ascent, mid-stride and return disagree with the original scene. At mid-stride the original gap is +0.074, the fitted gap is −20.224 and the new game measures −21.819 on Windows and −22.065 on Linux.

| Reference against the expedition | Opposite brightness order in Quill | In Spurs | Still different in Spurs |
| --- | ---: | ---: | --- |
| [Windows · original](win-floor.tsv) | 8 | 6 | Ascent, stride, return, east landing, chute top, fifth lantern step |
| [Linux · original](linux-floor.tsv) | 8 | 7 | Same six plus the standing outlaw beside the lantern |
| [Windows · fitted](win-survey.tsv) | 4 | 2 | East landing and chute top |
| [Linux · fitted](linux-survey.tsv) | 4 | 3 | East landing, chute top and standing beside the lantern |

## What changed on the actor

The [Original canyon shader](../../../../src/render/CanyonLight.hpp) applies the three pigments from Dust Devils `frontier.js` model 1 to the first healthy pursuer. The [asset check](../../../../scripts/canyon-outlaw-report.py) finds 319 whole jacket triangles and 45 scarf triangles on `thug_02.glb`, no partial triangles and none on `thug.glb`. The two hat swatches remain unchanged. Hit, champion and poison colours keep their overrides.

The following means cover only the **26 expedition views that changed**. Lower error is better. The jacket brings body brightness closer in 20 of those views on each desktop. The average difference in torso colour increases. The Synty jacket covers a different part of the figure from the Dust Devils fabric. This remains a visual choice to review.

| Desktop and reference | Body brightness error | Surrounding contrast error | Middle RGB error |
| --- | ---: | ---: | ---: |
| Windows · original | 4.950 → 2.762 | 8.227 → 7.375 | 4.421 → 7.603 |
| Linux · original | 4.979 → 2.749 | 8.448 → 7.357 | 4.359 → 7.549 |
| Windows · fitted | 4.933 → 2.738 | 7.322 → 6.338 | 4.374 → 7.522 |
| Linux · fitted | 4.966 → 2.725 | 7.575 → 6.369 | 4.311 → 7.469 |

[Measurements](measure.py) use display brightness from 0 to 255 with RGB weights 0.2126, 0.7152 and 0.0722. The gap is the mean in a seven-pixel border minus the mean inside the actor mask. A positive gap means the actor is darker. Middle RGB compares channel averages within the mask from 25% to 65% of its height. Errors are absolute differences from the corresponding browser result. The [viewer](compare.html) displays the signed gap. The underpass uses the browser frame that starts beneath the faded bridge.

The earlier crossing also has 92 matched views on [Windows](win-crossing.tsv) and [Linux](linux-crossing.tsv). Of those, 48 changed. The 44 control crops match exactly, including colour overrides and the second outfit. All actor masks and turn captures match byte for byte between native versions and between the two browser backgrounds. These checks cover specific cameras and poses. They leave visual approval open.

## Repeat the comparison

Use the current test harness with the Quill renderer from `1fdfa904` for the first capture pass. Keep the optional expedition argument in the harness for both passes. Use a separate directory for each combination. The example uses Linux. Capture the Windows views under the corresponding `win` names. Both use the same browser captures.

```bash
report=docs/reports/dust-devils/spurs
os=linux
for group in pursuit span underpass visibility outlaw outlaw-second firelight; do
  "$before" "--canyon-$group" "$root/base-$os/$group"
  "$after" "--canyon-$group" "$root/new-$os/$group"
done
for group in pursuit span underpass visibility; do
  "$before" "--canyon-$group" "$root/floor-$os/$group" --expedition
  "$after" "--canyon-$group" "$root/new-floor-$os/$group" --expedition
done
for group in pursuit span underpass visibility outlaw firelight; do
  flags=()
  case "$group" in pursuit|span|underpass) flags=("--$group") ;; esac
  node scripts/canyon-actors-reference.mjs "$root/base-linux/$group" ../test-isaac "${flags[@]}"
  if test -f "$root/new-floor-linux/$group/floor.json"; then
    node scripts/canyon-actors-reference.mjs "$root/new-floor-linux/$group" ../test-isaac --fit-basin "${flags[@]}"
  fi
done
for os in linux win; do
  for scene in floor survey crossing; do
    python3 "$report/measure.py" "$root" "$os" "$scene"
  done
done
python3 "$report/gallery.py" "$root"
```

## Gameplay and review checks

[Windows evidence](win.txt) · [Linux evidence](linux.txt) · [Launch instructions](../../../short_development_mode.md)

Both desktops passed the 26 canyon suites, campaign save checks, six walking routes, visitor flow, desktop tuning and five campaign replays. Seeds 42, 2, 15, 38 and 81 covered 32 floors, 229 fights and 388 public room visits per desktop. Enemy and floor exit records match Quill on all five seeds. The three seeds with detailed encounter traces also match on entry and clear records.

The river tests covered 16 boundary and 20 interior crossings. Three shots put out the entrance fire. A partial save retained the first hit and a spent save kept the fire out. Lit fires damaged the player and enemies, while extinguished fires caused no damage. The fireplace tests also cover 14 approaches in each state.

One packaging process stopped during Linux scene preparation and the first Windows launch. The private test window closed normally and its save matched the source. Linux scene preparation and the launcher checks ran again. Each desktop reopened 11 checkpoints and tested 24 launches on private copies, including the ten late-floor starts. The original saves and presets kept their checksums.

The offline review and the repository page passed navigation, comparison links and notes export at 390 and 1290 pixels wide. The jacket viewer passed both widths, both platform selectors, zoom and all 12 sets of crops. Repeating the browser visibility capture reproduced all 51 files exactly. Visual approval, including the different torso colour and remaining contrast differences, stays open.
