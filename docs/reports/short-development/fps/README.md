# Adjustable short-dev rendering limit

Requested after the initial short-dev handoff exposed the existing 60 FPS cap.
The change is restricted to `--short-dev`; ordinary play and the GDS booth
retain their existing limit and reject the new CLI override.

Pause offers live minus/plus presets of 30, 60, 90, 120, 144, 165, 240 and 360
FPS, plus a direct Uncapped button. The loop wraps through Uncapped. Custom
numeric caps step to the nearest preset in the selected direction.

`--short-dev --fps-cap uncapped` removes the game-imposed frame delay;
`--fps-cap 0` is equivalent. Integers 1–1000 are accepted. Missing, malformed,
negative, excessive and overflowing values are rejected before creating a
session. The default stays 60. Driver/display settings and actual rendering
cost can still limit performance.

The cap lives in transient development settings, survives New Visitor/retry
and manual trailer return, and is separate from gameplay/balance serialization.
The pause panel displays the argument to reuse on another launch. No simulation
clock, movement or combat value changed.

## Verification

Linux and Windows Release builds and actual Game/Renderer suites pass. Tests
exercise the mouse controls, preset cycle, custom 75 FPS stepping, invalid-value
guard, exact paused-state equality, remembered cap and GDS action restrictions.
The existing visitor, reset, reward/exit, 20 walked approaches, helpers,
tuning/export/load and ordinary controls regressions remain covered.

Six empty render frames took about 0.200 seconds at 30 FPS on both platforms.
With Uncapped, they took about 0.023 seconds on Linux and 0.009 on Windows.
These are frame-delay checks, not whole-game or laptop performance benchmarks.
An initial run with both desktop suites active missed the small plus-button
click on Linux; an isolated run passed without changing code or the test.
Both pause-menu captures were inspected.

Full logs/captures are in
`C:\Users\bohus\AppData\Local\Roughshod\short-dev-fps-checks`:
`linux-build.log`, `linux-tests.log` (initial failure),
`linux-isolated-tests.log`, `windows-checks.log`, and platform image folders.
Compact passing results, CLI checks and final hashes are retained here.

The Windows development executable is
`C:\Users\bohus\AppData\Local\Roughshod\gds-build\cmake\Release\deathward.exe`.
The handoff launches it with `--short-dev --fps-cap uncapped`;
`Play-Short-Dev-Uncapped.cmd` beside it repeats that command. Actual session
details are in `handoff.json` and the launch logs. Human performance comparison
in a busy room remains the next check.

No assets, balance presets, trailer archive or frozen distribution ZIPs were
changed. This feature and the preceding short-dev mode remain uncommitted.
