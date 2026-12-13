# T02: Rooms and rewards in the desktop editor

Selected on 13 December 2026 by “continue in a plan”. The same-process classic
window now exposes Rooms and Loot in smaller groups. This delivers T02; enemy,
dynamite, item, service and remaining View migration are still T03–T05. The old
Advanced Tuning entry point remains until those controls have replacements.
No commit, push or frozen exhibition-package rebuild is included.

## What changed

- **Rooms:** room scale and connection length in 1% steps, Automatic/Custom
  nominal range in two-tile steps, layout policies, prop rewards/fire damage,
  door policy/key cost, hidden-room generation, treasure-room policy and boss reward.
- **Loot:** ordinary clear-reward gates, extra dynamite chance, heart appearance
  speed, locked-chest permission/key cost, chest birth policies and treasure pool.
- Boolean rules use checkboxes; policies use named choices. Group selection and
  group Reset share the existing cross-tab search, help, draft and Apply controls.
  Health is displayed in half-heart increments; percentages hide float noise.
- Offering rooms show **Disabled in this mode**, with an explanation. The editor
  cannot re-enable the exhibition restriction. Forced layout/item choices say
  **TEST**; selected forced options and zero-cost access show a persistent warning.
  Historical policies are explicitly named comparison choices. These choices
  stay beside the relevant rule, rather than in a separate collapsed test group.

A reward gate permits that category in the normal random process; it does not
promise a drop. Existing earned rewards are never rerolled by a live Apply.
Coin gating also affects future layout generation; already placed coins remain
until an explicit rebuild. New emitted hearts use the selected appearance speed;
layout hearts start idle. Existing chests retain creation-time loot policies.
Locked-chest permission and cost are checked at the next opening attempt.

All edits remain a draft. With mixed live and generation edits, **Apply live
changes only** applies the live subset and leaves the map draft visible. **Apply
& rebuild floor** performs the existing unrestricted testing regeneration after
validation: encounters and pickups reset, player health/inventory/build remain.
Group Reset changes only the draft. Save stays disabled until all pending edits
are applied or discarded. One version-2 experiment includes the full baseline
and differences, and loads through the existing `--overrides FILE` argument.

Combined live/map Apply previously constructed the new floor before updating
creation-time coin/chest/heart policies. It now supplies those policies to the
existing separate-floor construction, restoring them if construction fails.
A combined Apply is checked against applying the same live subset followed by
rebuild, with exact resulting snapshot equality. No generation formula or RNG
stream changes are introduced by this migration.

## Verification

The expanded actual-Game override suite covers invalid whole-draft rejection,
two-tile and half-heart validation, Automatic conversion, unchanged drafts,
exact live-only floor/reward/player/enemy/RNG preservation, combined/sequential
rebuild equality, retained player inventory/injury, reset encounters, v2 save and
retry, original chest birth policies, and real disabled/re-enabled locked-chest
opening with its selected key cost. T01 and original dynamite-rule checks remain.
The existing GDS suite exercises visitor, controls, reward/exit, retry/reset,
trailer, fullscreen, tuning and FPS behavior. See verification.json for final
platform results and executable hashes.

Actual desktop checks use typed room/route values, reward checkboxes, chest cost,
search between groups, live-only Apply followed by explicit rebuild, Save/Open,
group reset and Automatic range. The Linux export records 111% room scale,
27% routes, 12–16 nominal tiles, coin clears disabled and a two-key chest cost.
Final Linux CLI reload shows those exact values; repeated tab navigation retains
stable layout. Windows loads this same file, then tests a separate saved revision.
A disabled offering control is visually checked. Human usability acceptance is
still pending; automated UI checks do not replace it.

An early test assumed the accepted range was Automatic. It actually starts at
14–18 nominal tiles, so the test now compares against the loaded baseline.
Desktop checking found and fixed percentage display noise (27.000002%) and a
negative scroll offset that shifted controls after navigation. A Home-key menu
probe did not select Automatic; the actual dropdown uses Up/Enter in the final
check. Windows startup initially missed opening the editor. Its Save automation did not
observe the dialog, but Save completed to the default experiment path; that actual
file was copied to the evidence directory and its resolved values verified.
Focus-checked native Open is verified separately.
No success is inferred from those incomplete probes.

Snapshot generation retains 236 records / 2457 fields. Existing development save
compatibility guards still apply; no migration of old run snapshots is claimed.
Accepted assets, presets, controls, default gameplay values and frozen packages
remain. Raw binaries, logs, experiments and OS captures are outside Git at
`C:/Users/bohus/AppData/Local/Roughshod/tuning-t02/`; the pre-T02 executables are
preserved in its `before/` directory.

## Review

```sh
cmake --build build --target deathward deathward_override_tests deathward_gds_tests -j6
./build/deathward_override_tests
./build/deathward_gds_tests
./build/deathward --short-dev
# Pause -> OPEN OVERRIDES EDITOR -> Rooms
./build/deathward --short-dev --overrides '/absolute/path/experiment.json'
```

The fresh Windows handoff is paused on Rooms / Size and routes, with accepted
defaults and sound enabled. It uses an isolated review session.

Try a one-point room/route change plus a reward change in Loot. Use live-only:
only the reward setting applies. The room edit remains pending until you choose
rebuild. Save the applied experiment, then load it using the single-file command.

Next in the [plan](../../../override_editor_tuning_migration.md): **T03—Enemies
and dynamite**, including the combined boss selector and precise timing help.
