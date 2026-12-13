# T01: tabbed tuning and self-contained experiments

Selected by the user on 13 December 2026 after the migration plan. This is the
first migration batch, not completion of all 142 catalogue entries. No commit,
push or exhibition-package rebuild is included.

## Delivered

The existing same-process FLTK desktop window now has seven tabs, cross-tab search,
Changed from baseline filtering, persistent field help and a pending-change review.
Eight working controls cover movement, fire rate, bullet speed/range/damage, Luck,
default zoom and the existing extra dynamite chance. Each has typed entry, small
steps, units, limits, exact timing and Reset to the selected baseline. Unmigrated
controls remain in Advanced Tuning, with explicit notices in the new tabs.

A shared draft survives tab/search navigation. Invalid values anywhere prevent
Apply and Save. Apply uses existing Game/Simulation consumers; it retains the
current firing cooldown and existing projectile birth settings. Ordinary live
changes preserve the floor, prior rewards and the separate Advanced map draft.
Apply also selects the applied configuration for session retries, so Remember is
not needed in this editor.

Version-2 experiments embed the full selected balance baseline and sparse JSON
patches plus the dynamite rule. The baseline is immutable across Apply and retries;
loading a new experiment explicitly selects its embedded baseline. One
`--short-dev --overrides FILE` recreates the applied experiment, including a custom
baseline and applied settings still edited through Advanced Tuning. Other visual
preferences and FPS remain separate until T05.

Open always stages a draft. It also accepts existing balance presets and version-1
dynamite overrides. Legacy balance imports retain short-dev's disabled sacrifice,
with an import notice; v1 files require their matching current balance preset.
Imported originals receive no automatic writes. Save requires an applied draft,
uses atomic replacement and defaults to the persistent overrides directory.

Imported generation changes are marked **Apply & rebuild floor** with a review
warning: encounters/pickups reset, player/build remain. Map controls and applying
only the live subset of a mixed imported draft belong to T02; this batch applies a
reviewed full import together. All generation fields are compared against the
existing consumer's rebuild criteria.

## Verification

- Linux production build and expanded actual-Game override suite pass. This covers
  immutable baseline/reset, independent player consumers, cooldown/projectile
  preservation, exact remaining simulation/RNG state, pending Advanced map edits,
  file round trips, old imports, a custom embedded baseline, retry retention,
  explicit map rebuild, incompatible mechanics/patches and stale-draft rejection.
- The original extra-dynamite rule tests still pass: seeded generation/rewards,
  threshold/order independence, normal-dynamite suppression, deferred delivery,
  collection, revisit/save/retry and booth isolation.
- Existing Linux GDS suite passes actual Game/Renderer visitor flow, controls,
  reward/exit, retry/reset, trailer, fullscreen, FPS and ordinary-mode regressions.
- Linux actual desktop checks exercise typed decimals, invalid range on another
  tab, search navigation, retained draft, review, Apply, classic Save/Open and the
  Changed filter. The exported file contains Speed 0.85, fire rate 2.25, zoom 175%
  and extra dynamite 35.5%, with the original selected baseline embedded.
- All 229 protected model/GDS inputs match the preceding manifest. The prior
  Linux/Windows executables are retained under the raw evidence directory.
- Windows production build, expanded override suite and existing GDS suite pass.
  The actual Windows window loads the Linux export, verifies baseline Reset and
  saves Speed 0.95 / fire rate 1.75 / zoom 190% / extra chance 42.5%; native Open
  stages the Linux file again before Apply. Closing the editor leaves the game
  running. The initial detached automation did not finish; the direct rerun checks
  target-window focus before typing and passes. No UI success is inferred from
  the incomplete attempt.
- The final Linux executable loads its UI export using only `--overrides` and
  shows the saved values with the original baseline. Full results and binary
  hashes are in verification.json. Human usability acceptance remains open.

An initial map regression fixture requested the already-selected 110% room scale;
it was corrected to 115%, with a separate 120% pending-map witness. Early X11 input
attempts missed controls during startup and one script failed to erase selected
search text; corrected checks inspect actual exported values. These were test
fixture/automation issues, not relaxed application guards.

Snapshot generation retains 236 records / 2457 fields. Existing development save
compatibility guards still reject snapshots from earlier source builds; no legacy
run-save migration is claimed. Fresh short-dev sessions remain isolated.

## Reproduce / review

```sh
cmake --build build --target deathward deathward_override_tests deathward_gds_tests -j6
./build/deathward_override_tests
./build/deathward_gds_tests
./build/deathward --short-dev --mute
# Pause -> OPEN OVERRIDES EDITOR
./build/deathward --short-dev --overrides '/absolute/path/experiment.json'
```

Human check: type Speed/fire rate, switch to View and Loot, edit zoom/drop chance,
then Review and Apply. Save once and relaunch with that single file. Reset should
use the selected baseline, not the last applied value. Close only the editor to
return to the same game.

Raw binaries, logs, experiments and OS captures are outside Git at
`C:/Users/bohus/AppData/Local/Roughshod/tuning-t01/`. See the
[plan](../../../override_editor_tuning_migration.md) and
[usage](../../../short_development_mode.md). Next is T02: room generation and
ordinary reward controls with the same draft/rebuild workflow.
