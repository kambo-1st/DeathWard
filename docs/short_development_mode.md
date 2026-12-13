# Short development from the GDS baseline

`--short-dev` uses the GDS first-floor game, menus and controls with FPS always
visible, existing developer tools enabled, and automatic idle takeover disabled.
Invincibility starts OFF. Manual Play Trailer remains available.
The desktop default is **60 FPS on both Linux and Windows**. In the pause menu,
the FPS LIMIT minus/plus buttons select 30, 60, 90, 120, 144, 165, 240 or 360 FPS;
**UNCAPPED** removes the game's rendering limit immediately. This setting
survives retries, New Visitor and manual trailer playback within the session.
It does not change simulation timing or combat values. The FPS counter shows
actual rendered frames; Uncapped can still be limited by hardware or driver settings.

Current source reuses deformed enemy poses across rendering passes by default.
The [Windows cache measurements](reports/short-development/pose-cache/README.md)
record the improvement and exact-image checks; the default FPS cap is unchanged.
It also skips animated models that cannot contribute to the camera or its
shadows. [Visibility measurements](reports/short-development/visibility/README.md)
show a large entrance gain and much smaller combat benefit, without changing
simulation or graphic quality.

The default is the accepted seed 72: a safe entrance, 32 ordinary enemies across
five combat rooms, shop, treasure and one boss. The accepted 165% zoom preset,
250% vegetation, helpers OFF, shooting, movement, dodge and audio remain.
It still finishes after the first-floor boss reward and exit.

## Launch

Build the current source, then on Linux:

```sh
./scripts/run-short-dev.sh
# Equivalent:
./build/deathward --short-dev
```

Windows, from the directory containing a current development executable:

```powershell
.\deathward.exe --short-dev
```

For performance testing, start uncapped or choose a numeric cap (1–1000; `0`
also means uncapped):

```sh
./build/deathward --short-dev --fps-cap uncapped
./build/deathward --short-dev --fps-cap 120
```

```powershell
.\deathward.exe --short-dev --fps-cap uncapped
```

The pause panel displays the corresponding `--fps-cap` argument for the next
launch. FPS is a rendering preference, separate from exported balance presets;
without this argument, a new process starts at 60 FPS.

From a Windows checkout, the launcher also accepts a custom build location:

```powershell
.\scripts\run-short-dev.ps1 -Executable 'C:\path\to\deathward.exe'
```

Optional arguments: `--fullscreen`, `--mute` / `--audio`, `--seed NUMBER`,
`--balance-preset FILE`, `--fps-cap N|uncapped` and `--gds-data-dir DIRECTORY`. `--gds-demo` and
`--short-dev` are separate modes; do not combine them.

Every launch creates a new `short-dev/session-*` directory beside the ordinary
campaign location (`~/.local/share/deathward` on Linux). An explicit
`--gds-data-dir` changes the parent directory, still creating a fresh session.
Personal saves and existing booth sessions are not loaded or overwritten.
The frozen GDS release packages do not contain this new development option.

## Tools

During play:

| Key | Action |
| --- | --- |
| F1 | Enable/disable developer shortcuts; disabling also clears invincibility |
| Backtick (`) | Show/hide the existing cheat panel |
| F2 / Shift+F2 | Toggle invincibility / heal |
| F3 / Shift+F3 | Kill enemies / clear the current room |
| F4 / Shift+F4 | Spawn test enemies / selected enemy |
| F10 | Collision debug display |
| F12 / Shift+F12 | Next room / restart current room |
| Ctrl+Shift+F12 | Fresh visitor/title reset |
| Escape | Pause; use **TUNING / EXPORT PRESET** on the right |

Normal GDS controls remain: WASD, right mouse shooting, Space dodge and Q
dynamite. Opening developer tools does not automatically draw visual helpers.

## Tune and reuse settings

1. Pause and open **TUNING / EXPORT PRESET**. Existing stat edits apply live;
   map settings remain staged until **APPLY MAP CHANGES**.
2. Applying a map edit regenerates encounters and pickups. The development
   profile reapplies the GDS population increase and retains the safe entrance.
3. Use **EXPORT** to save the complete selected preset to the displayed path.
   **USE NEXT EXPEDITION** selects it for retries/New Visitor within this session.
4. On another launch, explicitly load the exported file:

```sh
./build/deathward --short-dev --balance-preset '/absolute/path/export.json'
```

```powershell
.\deathward.exe --short-dev --balance-preset 'C:\absolute\path\export.json'
```

New Visitor resets progress and cheats using the remembered preset. Exported
balance settings cover the existing tuning controls; developer toggles are not
balance settings. Escape from an edited path cancels that edit; a second Escape
closes tuning and returns to pause.

The booth command `--gds-demo` retains its restricted actions, hidden FPS and
60-second idle trailer. Its 60 FPS limit stays fixed and it rejects `--fps-cap`.
No distribution ZIP is rebuilt by this feature.
