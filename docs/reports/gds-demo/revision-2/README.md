# GDS exhibition revision — public names, density and two platforms

User requests: hide enemy names, rename visible Isaac content, disable sacrifice,
double room enemies; Linux is the booth platform and Windows is a native backup.

## Implementation

- `assets/gds/demo.cfg` v2 selects seed 52 and two initial ordinary copies.
  The normal enemy factory/placement checks allocate unique IDs and protect
  terrain, existing bodies and door approaches. Existing bodies remain. Bosses,
  environmental actors and owned components are excluded. Room revisits and
  later births do not multiply again. The selected floor remains one boss.
- Exhibition setup disables both sacrifice room generation and payments before
  creating the floor. The original accepted preset JSON remains byte-identical;
  all other preset values, player combat/controls and presentation remain.
- `assets/gds/presentation.txt` supplies public item, trinket, card, pill and stat
  wording. It is applied before text layout, including uppercase notices and
  descriptions. Canonical IDs, mechanics files and ordinary research UI remain.
  Enemy hover labels and the boss name disappear; health bars remain.
- MSVC needs the complete Event type before `deque<Event>`; definition ordering
  is corrected. The large mechanics dispatch is split into bounded lambdas to
  avoid MSVC C1061. Accepted/rejected commands and shared trailing-data validation
  stay the same. No content/field values change. The Composite shader is split
  into two adjacent literals below MSVC's string limit; joined shader bytes match
  exactly (see `shader-literal.json`).
- The snapshot generator was run with the project's original Clang 14 pairing.
  `SnapshotFields.hpp` is byte-identical (SHA-256
  `50a363b00e7c2c35a8d4e0c4e930673aa3d5d37fcacdf48a871826a5fb2a5564`).
  Only the reviewed Simulation header hash changes. This does not claim old
  live saves load across builds: their existing build-identity guard still applies.
- Windows compilation uses bounded `/MP` parallelism in addition to MSBuild's
  project jobs. The generic Windows packaging filter now keeps the bundled GDS
  visual configuration. The dedicated GDS packager keeps all GDS configuration.

## Validation / delivery status

Both GCC/Linux and VS2022/Windows builds pass. On each platform the actual
Game/Renderer visitor suite passes movement/firing, public wording, hidden-action
guards, pause, death/retry, exact repeated visitor reset, normal boss reward and
first-floor completion. All22 geometry approaches pass actual walking with combat
cleared only in the test fixture. The catalog/parser contract suite passes,
including unknown-command and trailing-data rejection.

Seed52 has nine rooms: ordinary initial enemies increase7→14, with one boss and
seven fireplaces retained. Original bodies, HP, positions and player attributes
are preserved; new actor IDs are unique and bodies do not overlap terrain or each
other. The ordinary main-game control matches the demo snapshot after only the
documented population/sacrifice/welcome overrides. No sacrifice room is generated.
All26 source collectible/trinket names are covered by the public wording audit.
The resolved demo preset revision is `2eb73527e4fd1c8a`.

Final packages (relative to repository root):

- Linux primary: `dist/roughshod-gds-linux-x64-20261210-r2.zip` (120,965,316 bytes).
- Windows backup: `dist/roughshod-gds-windows-x64-20261210.zip` (119,536,642 bytes).

Both archives pass CRC and421-file checksum manifests. Their414 runtime asset
files are identical. Fourteen inactive Linux staging leftovers, including the
retired surgeon, are excluded; originals remain. The superseded undelivered Linux
candidate package/ZIP was removed after its hash was checked against this turn's
package record; it is not the final delivery.

Linux launches from the packaged directory with `/tmp` as its working directory,
loads local assets and initializes audio. The final package is left open for human
review. The Windows ZIP was extracted onto C: and launches from an unrelated
working directory, with a responding Roughshod window and working audio device;
its normal window-close request completes. Windows imports only operating-system
DLLs, with no external MSVC runtime dependency. Native rendering captures were
inspected on both platforms. This is not a target-booth-machine or listening test.

All85 prior protected inputs and the snapshot field schema remain unchanged.
Evidence: `platform-checks.json`, final package JSON/manifests, visitor/content
logs, `package-validation.json`, `package-assets-comparison-final.json`, platform
screenshots and package launch logs. Initial compiler/test-fixture and staging
regeneration failures remain in their historical logs; final checks above pass.

The main Linux build is now configured with executable-relative packaged assets.
Windows uses VS2022 x64 with the static C++ runtime. A standalone Linux rebuild
and package is available through `scripts/build-gds-linux.sh`; the existing
`scripts/build-windows.sh -SkipPackage` plus `scripts/package-gds-demo.py` prepares
its Windows counterpart. The latter requires a built Release runtime directory.

## Remaining human work

Review the doubled seed52 encounters at ordinary health; check difficulty and
actual completion time. Rehearse the Linux package on the exhibition PC, audio,
fullscreen/focus, repeated reset/death/win, offline operation and a sustained
session. Windows is a backup, not evidence that a different PC/GPU has been tested.
Full historical parity, later floors and optimization remain separate. No commit,
push or public distribution is part of this request.

## Rebuild

Linux: `./scripts/build-gds-linux.sh /absolute/path/to/new-output-directory`.
It creates an isolated Release build by default. `ROUGHSHOD_BUILD_DIR` and `JOBS`
can select the build directory and bounded concurrency.

Windows from WSL:

```sh
./scripts/build-windows.sh -BuildDirectory 'C:\Users\bohus\AppData\Local\Roughshod\gds-build' -SkipPackage -Jobs 4
python3 scripts/package-gds-demo.py --platform windows \
  --runtime /mnt/c/Users/bohus/AppData/Local/Roughshod/gds-build/cmake/Release \
  --output dist/roughshod-gds-windows-next
```

Windows PowerShell can invoke `scripts/build-windows.ps1` directly. Native build
requires VS2022 Desktop C++ and CMake; playing the package requires neither.
Do not edit staged sources during a build. Re-run the focused visitor/content
checks and package launch after changes. Preserve accepted gameplay/preset inputs.
