# Short-development overrides proposal

Status: design proposal, updated 2026-12-13. The user selected adding optional
dynamite to the GDS testing map, then requested a simpler settings interface and
reusable overrides. Their latest requirements are direct text entry for values,
a completely different classic Windows-style appearance, and the ability to open
the editor in a separate desktop window. This document specifies that interface
and persistence contract; the editor and dynamite override are not implemented.

## First playable delivery

Add a short-development Overrides editor with one supported addition:
starting-room dynamite, entered directly as a number. Recommend 2 for the first
test; 0 disables the addition. Provide optional small-step spinner arrows, with
clear integer/range validation. Direct entry is required, not just fixed presets.
Use the existing ordinary dynamite pickup assets, collection and inventory rules.
An amount of 3 is a +2 bundle and a +1 stick, not a new pickup subtype. The final
supported amount range must be shown beside the field and validated against
placement/capacity limits; do not silently clamp or discard requested supply.

Keep seed 72 and the accepted GDS baseline. Ordinary GDS exhibition launches
remain unchanged unless a future request explicitly selects these overrides.

The first delivery includes a separate desktop window, direct numeric entry,
Apply, named Save/Load, CLI loading, and a visible list of active changes. It does
not require migrating every historical tuning control before dynamite is testable.

## Interface

Replace the short-dev entry point with **Open Overrides Editor**. Open a real
desktop window with its own title bar and normal minimize/maximize/close controls,
independent movement and resizing, and support for placement on another monitor.
Reopening focuses the existing editor for that game session. Closing the editor
does not close the game. Support both Linux and Windows.

Show the connected game session, selected baseline, seed and override profile at
the top. Provide named saved profiles and ordinary Open/Save As file dialogs,
rather than requiring users to type session-directory paths.

Proposed first screen:

```text
Roughshod Overrides                              _  []  X
File   Edit   View
Connected: Short-dev     Base: GDS     Seed: 72
Profile: Dynamite testing

ROOMS & PICKUPS
Setting                     Value        Base     Reset
Starting-room dynamite       [ 2      ]   0        [Reset]
Placed once per fresh floor at an accessible starting-room location.

YOUR CHANGES
Starting-room dynamite       0 -> 2

1 unapplied change
                  [Discard] [Apply changes] [Save overrides]
```

Use a completely distinct classic Windows 95/2000 utility style: light grey
panels, square bevelled borders, white inset text fields, dark standard UI text,
compact menu bars, and blue selection/focus highlights. Use a readable regular UI
font, not the game's decorative Western lettering. Preserve crisp alignment and
legible scaling on modern displays. No parchment, game HUD cards or Western art.

Every numeric setting supports typing a full value, selecting/replacing text,
copy/paste, decimals where appropriate, and Tab navigation. Optional small-step
spinners are supplementary. Enter validates the current field but never applies
the whole draft; Escape cancels the current field edit. Invalid fields show an
adjacent explanation and prevent Apply without losing the user's text. Use
checkboxes for booleans and labelled lists for enumerated choices. Display units
beside values and use aligned Setting / Value / Base / Reset columns.

Hide implementation identifiers and source parity notes under Advanced details.

As existing controls migrate, use these task groups:

- Player & shooting
- Enemies
- Rooms & pickups
- View & performance

Add search and a Changed only filter as the list grows. The summary of changes
and each setting's Reset-to-baseline action should be visible from the outset.
Legacy controls remain reachable through the game's Advanced tuning during
migration; do not claim that they already participate in the new override
workflow. The normal game artwork and HUD retain their existing style.

## Separate-window connection

Implement the editor as a desktop companion connected locally to one running
short-dev session. Keep the existing raylib game renderer and its window intact.
The specific desktop UI library is an implementation choice, to be checked for
Linux/Windows packaging before selection; this proposal adds no dependency yet.

The game supplies supported setting metadata, baseline values, current applied
values and a configuration revision. The editor holds its draft and sends a
validated Apply request. The game validates again and applies changes at a safe
simulation boundary, returning the actual accepted values or a specific error.
Bind the local connection to the launched session; never accidentally edit another
running game instance. No network service or account is required.

Opening or focusing the editor must not silently change the game's pause state.
Include an explicit Pause/Resume control and visible state so testing can continue
beside the editor. Text entry and shortcuts must not reach gameplay; clear held
movement/firing input when game focus is lost. Disconnects must be visible and
must not leave partially applied changes. Detect stale drafts if the game
configuration changed elsewhere before Apply.

## One editing workflow

1. Edit a draft. Nothing changes in the running game while a value is edited.
2. **Apply changes** updates supported live settings/additions. If a changed
   setting requires floor regeneration, the button instead says
   **Apply & rebuild floor**, with an explanation that encounters/pickups reset.
3. **Save overrides** writes the applied changes to a named file and updates
   its saved status. With unapplied changes, clearly ask the user to Apply or
   Discard those changes first; never silently save a different configuration.
4. **Load** previews a profile and its changes; Apply activates it.

Show Pending changes, Applied but unsaved, or Saved explicitly. Saving never
rebuilds the floor. Loading must not apply anything before validation succeeds.
The dynamite-only change must not call the existing full map regeneration path.

Keep an explicit reset-to-baseline action separate from resetting run progress.
The seed remains a run choice, visible beside the baseline, rather than an
unexplained side effect of loading a gameplay override.

## Reusable override files

Use a separate versioned JSON format containing only explicit changes against a
named baseline. Existing complete balance presets remain supported and unchanged.
Their current `overrides` field is relative to reference values; it must not be
mistaken for this proposed patch against the accepted GDS baseline.

Illustrative format (proposed, not an existing loadable file):

```json
{
  "schema_version": 1,
  "name": "Dynamite testing",
  "base": {
    "profile": "gds",
    "revision": "<baseline-revision>"
  },
  "settings": {},
  "room_additions": [
    {
      "id": "entrance-dynamite",
      "room": "entrance",
      "placement": "safe_floor",
      "pickup": "dynamite",
      "amount": 2
    }
  ]
}
```

Use a semantic entrance selector and room-relative placement rather than room
array indices, raw world coordinates or references to a temporary save. Include
the seed and resolved baseline identity in diagnostic run metadata for reproduction.

Save profiles outside ephemeral session folders in the platform's persistent
user-data directory, e.g. `deathward/overrides/dynamite-testing.json`. Show the
resolved path and allow copying/exporting it. Proposed launch option:

```sh
./build/deathward --short-dev --overrides /path/to/dynamite-testing.json
```

For the first version, support one override file per run, with explicit precedence:
game defaults -> selected baseline/preset -> override file. A base mismatch or
unknown field produces a clear error before changing the game, rather than
silently ignoring changes. Validate compatibility with existing preset and CLI
options; do not introduce implicit layering of several saved profiles.

Keep runtime actions such as Heal now, Refill inventory and Kill enemies in a
separate Debug actions area. Do not export them as recurring game rules.

## Seed and collection contract

- Generate the original map using its existing random sequences and settings.
- Add the requested pickups afterward, without consuming generation or loot RNG.
- Use a deterministic accessible placement search, avoiding bodies and passages.
  Report an unavailable placement; do not silently move it to another room.
- Track addition identity and delivered/collected state in the run save.
- Reapplying an unchanged override, revisiting or restoring a save does not refill
  a collected addition. Removing and re-enabling the same ID must not bypass this.
- A fresh run/floor reset starts a new delivery cycle. Edited amounts after
  collection take effect on a fresh floor; the UI states this explicitly.
- Preserve baseline map, enemy, existing pickup, shop and clear-reward choices.

## Moving an accepted experiment into the game

The override is explicit reusable data. Once accepted, its values or room-addition
rule can be reviewed and moved into a versioned game baseline/content profile.
Remove the now-redundant override as part of that change. Saving a test profile
alone does not alter shipped defaults or authorize applying it to every floor.

Before promotion, distinguish an entrance-specific rule from a general generation
rule. This proposal establishes an entrance refill experiment, not a universal
dynamite frequency policy.

## Checks for the first delivery

- Same seed/preset without overrides reproduces the original GDS floor exactly.
- With the override, the only initial gameplay differences are the declared
  pickups and their delivery metadata; existing RNG states and choices match.
- Actual pickup collection grants the configured amount, once.
- Repeat Apply, revisit, save/load, retry and new run follow the collection contract.
- UI Save/Load and fresh-process CLI loading reproduce the same configuration.
- Separate-window open/focus/close, movement across monitors, resizing and display
  scaling work on Linux and Windows. Closing it leaves the game running.
- Typing, decimals, clipboard, keyboard navigation and invalid-value feedback work;
  editor input does not trigger game movement, shooting or dynamite placement.
- Apply targets the connected session, rejects stale/invalid edits atomically,
  and preserves explicit pause state across focus changes and reconnects.
- Malformed/incompatible files leave both live state and existing files intact.
- Hidden helpers, accepted assets, combat balance and frozen GDS packages remain.

Next: implement the separate classic-style editor, the dynamite override and
persistent Save/Load, then review them beside the main game before migrating
the remaining tuning controls.
