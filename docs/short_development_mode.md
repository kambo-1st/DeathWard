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
without this argument or a version-3 experiment, a new process starts at 60 FPS.
Version-3 experiments can select the cap; an explicit `--fps-cap` takes precedence.

From a Windows checkout, the launcher also accepts a custom build location:

```powershell
.\scripts\run-short-dev.ps1 -Executable 'C:\path\to\deathward.exe'
```

Optional arguments: `--fullscreen`, `--mute` / `--audio`, `--seed NUMBER`,
`--balance-preset FILE`, `--overrides FILE`, `--fps-cap N|uncapped`, `--style NAME`, `--sandstorm` and `--gds-data-dir DIRECTORY`. `--gds-demo` and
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
| Escape | Pause; choose **GAME TUNING** |

Normal GDS controls remain: WASD, right mouse shooting, Space dodge and Q
dynamite. Opening developer tools does not automatically draw visual helpers.

## Experiment with gameplay rules

Pause and choose **GAME TUNING**. This opens a separate desktop window
inside the same game application. It stays closed until requested. Move it to
another monitor if useful; closing it leaves the game open.

The first migrated rule is **Extra dynamite chance** (0–100%, including decimals).
Type a number, review the changed-values summary, and press **Apply changes**.
The extra roll happens after the first clear of each eligible ordinary first-floor
combat room. It produces an ordinary collectible dynamite pickup, using normal
appearance, collection and item effects. Normal clear rewards are unchanged;
a normal dynamite reward suppresses the extra one. At 0%, only normal drops remain.
Already cleared rooms are never rerolled. The same seed gives the same room-local
rolls, so probabilities can be compared through real play.

The window now has seven tabs and global search. Player & weapons exposes movement,
fire rate, bullet speed/range/damage, Luck and ordinary dynamite. Enemies has a
role/model list with independent health, movement and attack controls; search also
accepts original controller names. Rooms groups size/routes, layouts,
doors, special-room rules and boss selection. Loot groups clear rewards, extra dynamite, pickup
timing, chests and treasure pool. Items has a list of public item names with passive,
active, companion, trinket and medicine controls. Shops & services separates stock,
prices, batteries/bags, donations, traveler and blood-machine rules. All 141 saved
balance fields are covered. View groups default zoom, vegetation, ground detail,
bullet appearance size, helper guides, visual style, sandstorm and the FPS cap
(including Uncapped). Each field has persistent help with units, baseline/applied values,
limits, small steps and the exact application timing. Search results navigate to
the actual field; Changed from baseline only filters across tabs.

Dynamite help shows the resulting fuse, radius in floor tiles and self-damage in
hearts. Automatic injury follows blast damage; Override allows half-heart steps.
Already lit charges retain their fuse, radius, damage and shielding. Enemy health
edits preserve injury proportions; selected/queued attacks keep their old settings.
The accepted fixed boar boss now appears in the TEST-options indicator. Changing
boss selection requires the explicit floor rebuild; it does not spawn a live boss.

Item effects require ownership. Apply never grants an item, heals the player or
refills an active charge. Existing shots, protection timers, paid service cycles
and resolved rewards retain their selected values. Help shows current ownership,
active charge, the Lookout Lantern's applied chance, donation jam threshold and
actual current shop-slot prices where relevant. These are **applied** read-only
values; they do not preview a pending draft. Price changes affect unsold stock;
stock/pool/shop-level changes require an explicit floor rebuild. Forced outcomes
have TEST labels and appear in Review. Offering controls remain disabled.

All fields edit one draft. Switching tabs retains it. Enter validates; Escape in
a numeric field restores its value on focus entry. **Reset** restores the selected
profile's baseline (for the accepted GDS profile: Speed 1.10 and zoom 165%). It does
not change the game until **Apply**. Review lists pending differences. Invalid
fields, including hidden tabs, prevent Apply. Closing the window discards pending
changes on reopening. Pause/Resume is explicit: typing does not move or fire, but
an unpaused game continues. File dialogs suspend the game loop until closed.

**Apply** updates this run and settings for retries, without an additional Remember
step. Existing bullets keep their birth settings; the current cooldown finishes
normally. Live edits do not regenerate the map or reroll earlier rewards. Imported
presets and room edits that change generation show **Apply & rebuild floor** with
an impact warning: encounters and pickups reset, player/build are retained. With
a mixed draft, **Apply live changes only** leaves generation edits pending. Room
scale and connection length use 1% steps; nominal range uses two-tile steps and
an Automatic/Custom selector. Group Reset edits the draft only. Reward checkboxes
allow normal random categories; they do not guarantee drops. Offering rooms stay
disabled, and forced test choices carry a persistent warning. Short-dev now uses
**Pause → Game Tuning** only; its old Advanced Tuning entry is retired. Ordinary
(non-short-dev) legacy tuning remains available.

**Open** reads a version-3 or version-2 experiment, a legacy balance preset or a version-1 dynamite
file into a draft. It never applies while loading. Legacy balance presets receive
the existing short-dev adaptation (sacrifice stays disabled), explained in the
import notice. Version-1 files still require their matching current balance preset.
Imported originals are never overwritten automatically; Save asks for a destination.

**Save / Save as** writes the complete applied experiment; it is unavailable while
changes are pending. Version 2 embeds the selected baseline and sparse differences,
including all migrated balance controls. The baseline stays
fixed when values change, making Reset predictable. Saving does not alter shipped
defaults. Version-3 experiments also contain the seven selected View preferences and their
immutable reset baseline. View Apply changes rendering without regenerating the
floor or editing combat. Older files preserve current View values. Audio,
fullscreen and river generation keep their existing controls. Explicit CLI
`--fps-cap`, `--style` and `--sandstorm` take precedence over a loaded file.

Named files default to `deathward/overrides` beside the normal campaign location,
outside disposable session folders. Load the new single file on a later launch:

```sh
./build/deathward --short-dev --overrides '/absolute/path/experiment.json'
```

```powershell
.\deathward.exe --short-dev --overrides 'C:\absolute\path\experiment.json'
```

No accompanying `--balance-preset` is needed for versions 2 or 3. CLI loading leaves the
editor closed. Unsupported fields, corrupt baseline identities and incompatible
mechanics are rejected. The editor is based in part on the work of the
[FLTK project](https://www.fltk.org); notices ship in `assets/licenses`.

See the [migration plan](override_editor_tuning_migration.md) and
[original dynamite implementation evidence](reports/short-development/overrides/README.md).

## Tune and reuse settings

1. Pause and open **ADVANCED TUNING / PRESET**. Existing stat edits apply live;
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
