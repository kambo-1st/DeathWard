# Short-development gameplay overrides

2026-12-13. First integrated delivery; human gameplay/editor acceptance is pending.

## What changed

The user asked for real gameplay experiments on the accepted GDS floor, saved as
explicit overrides, and corrected the earlier fixed-supply/companion-app idea.
The implementation is one game process with an optional second desktop window.
There is no separate editor executable or IPC service. The UI uses classic grey,
bevelled controls, regular text, keyboard entry and a keyword search. Open it from
short-dev Pause → Open Overrides Editor; close it independently of the game.

The first setting, `room_clear.extra_dynamite_chance`, accepts 0–100 percent,
including decimals. It is an extra room-clear roll, not an inventory refill or
preplaced entrance pickup. At 0% normal behavior remains. First clears of eligible
ordinary first-floor combat rooms can earn one ordinary collectible dynamite;
normal dynamite awards suppress redundant bonuses. Normal rewards resolve first.
The independent room-local stream leaves generation, loot and enemy RNG intact.
Revisits/Apply cannot reroll earlier rooms. Earned decisions, including deferred
placements, survive snapshots and probability changes. Retry reuses the seed and
retains the selected chance. A higher threshold admits more of the same rolls.

Edit → Apply → Save is explicit. Load previews a draft. Invalid values, stale
drafts and mismatched file baselines cannot modify live state. Saved documents
contain only changes from the baseline, plus its revision and a profile name.
Atomic replacement preserves existing files on a failed save. Active rules survive
Advanced Tuning/Remember/retry; externally loaded files still require their matching
baseline. Changing an active baseline invalidates an open draft and requires refresh.

## Use it

```sh
./build/deathward --short-dev
# Example experiment against the accepted baseline:
./build/deathward --short-dev --overrides docs/reports/short-development/overrides/more-dynamite-50.json
```

The checked Windows development build is in
`C:/Users/bohus/AppData/Local/Roughshod/override-editor/bin/Release/deathward.exe`.
It accepts the same arguments; the example also exists in the parent raw evidence
folder. CLI loading leaves the editor closed. Named UI exports default to the
persistent user-data `deathward/overrides` directory, outside short-dev sessions.

Pause remains explicit. With the editor focused, keyboard/mouse actions are not
forwarded into combat; an unpaused game continues. File dialogs suspend the game
loop until closed. Closing the editor discards any unapplied draft on reopening.
Other controls remain in Advanced Tuning. Other drop triggers and future categories
are not implemented by this delivery.

## Validation and findings

- Native GCC/Linux and MSVC/Windows builds.
- Actual Game/Simulation rule suite: five accepted GDS combat rooms; exact complete
  state/RNG equality with a no-override control after removing only declared bonus
  state; 0/25/25.5/75/100 values, threshold/order/retry stability, ordinary collection,
  no retroactive or repeated awards, snapshot restore, full-queue deferral and
  normal-dynamite suppression. Invalid/duplicate/oversized/versioned documents and
  incompatible/stale Apply preserve state/files. Booth mode cannot open/apply.
- Existing actual Game/Renderer GDS suite covers 20 walked approaches, population,
  bee helpers, controls, visitor reset, rewards/exit, fullscreen, FPS, advanced
  tuning, staged map rebuild and remembered-preset reset. Its old tuning-click
  coordinate was updated for the new, smaller Advanced button.
- Actual OS window checks: editor and game share a process, remain independently
  visible, and accept typed decimal values, invalid 101, Escape, clipboard,
  Apply, Save and Load-as-draft. Windows starts via `--overrides` with 50%; saved
  UI files on both platforms contain 25.5. A fresh Linux process loads that UI export
  without opening the editor; the final default-folder Save writes 25.5 under user
  data. Captures are retained beside this report.
- Linux's initial desktop-backed chooser stalled in this WSL environment. The
  shipped Linux editor uses FLTK's in-process classic file picker; Save/Load then
  passed. The relative preset filename also overrode the requested default folder;
  it was corrected to an absolute user-data path. Windows retains native dialogs.
- Initial Linux desktop automation was unreliable during WSLg window resizing;
  isolated X11 input checks used a private Xvfb display. Its software-rendering
  FPS is not a game performance measurement. No system packages were installed.

Seed 72 room-local extra rolls (displayed room numbers):

| Room | Roll percent |
| --- | ---: |
| 2 | 82.4022 |
| 3 | 99.5080 |
| 4 | 71.1146 |
| 5 | 42.3540 |
| 6 | 85.9637 |

Thus 50% adds dynamite in room 5 in this fixed seed, while 100% covers each eligible
clear (unless normal dynamite already covers it). A finite seeded run is not an
estimate of the probability; this reproducibility is intentional for comparisons.

## Preservation and limits

All 229 protected model/GDS inputs match the preceding checkpoint (see
`protected-input-verification.json`). Models, accepted preset, 250% vegetation, helpers OFF, shooting, CPU skinning,
ordinary controls and frozen GDS packages are preserved. The old Linux/Windows
executables are retained under the raw folder's `before/`. Existing development
snapshot compatibility checks reject earlier builds; no old-save migration is
claimed. Short-dev launches fresh isolated sessions. No commit/push is made here.

Metadata, profile parsing, UI and gameplay handlers are separate. The registry
supports adding later selected settings without a companion application, but
this is not a completed migration of every balance control. Human review of the
editor and normal combat-drop experience is the next step.

FLTK 1.4.4 and nlohmann/json 3.11.3 are pinned by URL/hash in CMake. FLTK is used
unchanged; its static-linking exception and both license texts/attribution are
included under `assets/licenses`. Full binaries, logs and additional captures are
outside Git in `C:/Users/bohus/AppData/Local/Roughshod/override-editor`.
