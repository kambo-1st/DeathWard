# GDS-based short development, 2026-12-12

This records the initial handoff. The subsequent [adjustable FPS limit](fps/README.md)
adds live controls and `--fps-cap`; the hashes below belong to the initial version.

Base source: `f3f68117`. The user requested development based on GDS with FPS,
then explicitly selected enabling developer tools.

`--short-dev` uses the GDS session/reset/first-floor implementation. FPS appears
on gameplay, title, pause, tuning and trailer screens. Developer shortcuts are
enabled initially, without invincibility; pause exposes Tuning / Export Preset.
Idle takeover is disabled and manual trailer return preserves the paused run.
The existing 60 FPS desktop cap remains on both platforms. The user's observed
60 FPS is capped; this handoff is not a laptop performance benchmark.

Linux and Windows Release builds and actual Game/Renderer suites pass:

- Exact initial snapshot equality with GDS, including its 165% preset, safe
  entrance, 32 ordinary enemies, single boss and seven environmental actors.
- Normal booth developer-action guards, visitor/reset/reward/exit, 20 walked
  approaches, Q controls and helper visibility regressions.
- F1, F2, backtick and F12 input; clean retry; tuning opened by mouse, path
  editing and Escape routing; live stats and staged map Apply.
- Map Apply preserves the population multiplier against ordinary generation
  at the new size. An initial assertion incorrectly assumed the old total of
  32: 110% to 111% selects different fitting layouts, giving 40 ordinary
  enemies. Per-room comparison confirms four copies and an open, empty entrance.
- Full preset export/loading, remembered visitor-reset baseline, idle
  title/pause preservation and manual trailer return with an exact snapshot.
- Linux native fullscreen resolution/window restoration remains covered.
- CLI help and conflicting-mode/personal-save/session-directory rejection pass.

Windows game PID 17136 was launched with `--short-dev` from
`C:\Users\bohus\AppData\Local\Roughshod\gds-build\cmake\Release\deathward.exe`.
Its window reported `Roughshod | Short development`, remained responsive, and
initialized WASAPI audio. `Play-Short-Dev.cmd` beside it provides a local launcher.
It uses `%~dp0deathward.exe --short-dev %*`; it is not a new distribution package.

Complete logs and captures remain under
`C:\Users\bohus\AppData\Local\Roughshod\short-dev-checks`:
`linux-verified-build.log`, `linux-verified-tests.log`,
`windows-final-build.log`, `windows-tests-final.log`, `handoff.json`,
`handoff-stdout.log`, and `linux-images` / `windows-images`.
Compact passing results, CLI evidence and hashes are retained here. The pause
and tuning views were inspected on both platforms; human tool review is pending.

No gameplay assets, accepted presets, trailer archive or frozen GDS packages
were changed. No ZIP, commit or push was requested for this new mode.
Existing broader parity/navigation/performance gaps remain outside this change.

See [usage and preset workflow](../../short_development_mode.md).
