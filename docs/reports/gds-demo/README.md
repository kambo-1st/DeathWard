> Linux fullscreen correction: [updated full package and small update](linux-fullscreen/README.md).

> Final packages: [10 December release and verification](final-20261210/README.md).

> Latest: [manual Play Trailer buttons](revision-9/README.md).

> Previous: [idle trailer mode](revision-8/README.md).

> Previous: [aligned first-steps card](revision-7/README.md).

> Previous: [top-right help and Q dynamite](revision-6/README.md).

> Previous: [demo objective and minimap removed](revision-5/README.md).

> Previous: [quiet entrance and bee guide correction](revision-4/README.md).

> Previous: [seed72, doubled density and no empty ordinary rooms](revision-3/README.md).

> Current delivery: [public names, doubled encounters and Linux/Windows packages](revision-2/README.md). Linux is primary; Windows is the requested backup. The original implementation evidence below is historical.

# Roughshod GDS preview — 2026-12-10

The user selected preparing the exhibition demo, then rejected seed 2 as boring.
**Seed 52 is the current native candidate. Human acceptance is pending.**

Run from the repository:

```sh
./scripts/run-gds-demo.sh
```

Add `--fullscreen` for borderless fullscreen, or `--mute` to skip audio-device
initialization. The executable also accepts `--gds-demo` directly. This mode
rejects personal `--save` paths and editor/review combinations. It creates a new
`gds-demo/session-*` directory below application data on every process launch.

## What is implemented

- Roughshod title, brief controls, direct canyon entry, pause, sound/fullscreen
  controls, death/retry and a completion screen.
- A confirmed New Visitor reset in pause, plus left Ctrl+Shift+F12 for the operator.
  Reconstructing the Game restores the campaign, inventory, donations, camera,
  visual/audio preferences and seed. Relaunch never resumes a previous visitor.
- Developer actions are blocked at dispatch and at the hotkey entry point.
  Normal development mode retains its tools and settings. Existing movement,
  eight-direction firing, universal dodge, health, damage and actor behavior stay.
- The boss reward must be collected; using the first-floor exit then completes
  the demo. No later-floor generation occurs through that exit. The HUD describes
  this one-floor objective instead of promising a multi-floor expedition.
- `assets/gds` contains the seed configuration and exact copies of the accepted
  preset/visual preference. The normal preset migration/load path is used,
  including the staged map settings. No test health, money or items are granted.

## Route choice

`variety-scan.txt` and `variety-scan-2.txt` inspect seeds 3–160 under the full
accepted preset. Seed 52 offers four ordinary combat behaviors with bounded
groups: a fire-filled Frowning Gaper room, two Round Worms, a Pooter and two
ordinary Gapers. The existing game models and controllers render these actors.
Treasure is a branch off the fire room; the shop branches from the last ordinary
combat room. The supported Monstro encounter uses the accepted boar presentation.

Displayed-room connections:

- Entrance 1 → 2 (fire room) or 3 (burrowers).
- 2 → treasure 8 and shooter room 4; 3 also joins 4.
- 4 → empty 6 → combat 5 → boss 9, with shop 7 off 5.

The target remains 5–10 minutes, **not a measured human completion time**.
Generation, room size, connection length and combat values were not changed to
increase variety. Earlier `route-candidates.txt` is historical initial scouting;
the later variety scans use the full staged preset.

## Verification

`tests/gds_tests.cpp` is an explicit graphics-desktop test, built as
`deathward_gds_tests`, following the existing input-test arrangement:

```sh
cmake --build build --target deathward_gds_tests deathward -j 4
./build/deathward_gds_tests docs/reports/gds-demo/screenshots
```

The final `visitor-check.log` passes actual Game/Renderer mouse and keyboard
controls, title/pause freezing, developer guards, death and victory restart,
full-state visitor resets, reset cancellation, operator reset and the ordinary
mode regression. The fresh demo and ordinary main-game serialized simulations
are identical after applying the same welcome notice. Resets repeat five times.

All 22 tested door/reward/exit/shop approaches pass grid reachability and actual
Simulation walking. Combat is cleared and doors unlocked **only in this fixture**;
the test is navigation evidence, not a human fight or difficulty verdict. Pedestal
clicks use the controller's reachable-edge target and require actual collection;
the exit check accepts its ordinary interaction threshold. The separate completion
check requires the ordinary boss reward before the real exit request can finish.

The first exploratory fixture omitted `rememberBalancePreset`, and the early
movement checks incorrectly required reaching solid/retargeted object centers.
Those fixture errors were corrected to match CLI loading and normal interaction
behavior; production navigation and collision were not relaxed.

`cli-guards.json` records rejection of four unsafe/incompatible launch combinations.
`protected-before.json` tracks 85 existing mechanics/preset/visual/trailer inputs;
the final audit records no changes. The pre-existing boss/test diff is preserved
in `preexisting.patch` and remains unchanged. The previous native executable is
preserved as `build/deathward-pre-gds`.

The title, controls, pause/reset, defeat, gameplay and completion views are saved
under `screenshots/`. Screenshots are native captures, not generated artwork.

## Packaging and open work

The native build and interactive launch work on the current Linux/WSL setup.
`scripts/package-gds-demo.py` prepares an offline ZIP only from a build configured
with `DEATHWARD_PACKAGED_ASSETS=ON`; it refuses overwrite and includes launchers,
operator instructions, controls, licenses and SHA-256 file/build manifests.
Its argument/syntax check passes; a completed package has **not** been produced.

The Windows attempt exposed two existing compiler blockers: incomplete
`dw::Event` instantiated in `std::deque`, and the MSVC nesting limit in the
mechanics parser. See `windows-blockers.txt` and `windows-build-local.log`.
The failing build was stopped; existing distributed packages were preserved.
No speculative gameplay/parser refactor is included. The current Linux executable
still has the ordinary development asset paths and is not a portable release.

Remaining: user review of seed 52, confirmation of the exhibition OS/hardware,
matching portable package/build fixes, target-PC offline/audio/focus/fullscreen
checks, two unfamiliar-player runs, measured duration and an hour of repeated
booth use. No Steam QR was invented. The previously documented later-floor shop
route and broader native parity remain open. No commit or publication was made.
