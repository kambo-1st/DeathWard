# Short-development override editor

Updated 2026-12-13. The first delivery is implemented and checked on Linux and
Windows; human review remains pending. See the [verification report](reports/short-development/overrides/README.md). The user corrected two earlier design assumptions:
this is **one application with a separate window opened on request**, and the
first feature is **extra random dynamite after room clears**, not a fixed supply
in the entrance.

## Purpose: real gameplay experiments

The user explicitly clarified that overrides are for experimenting with actual
rules in ordinary gameplay. Integrate each setting into its normal production
consumer: reward selection, enemy controller, weapon behavior or generation.
A forced inventory refill or an isolated review fixture is not a substitute for
a selected gameplay-rule override. Baseline defaults stay intact; the applied
profile records intentional differences that can later become reviewed defaults.

## First playable delivery

Pause short-dev and choose **Open Overrides Editor**. A separate movable,
resizable desktop window opens in the game process. It stays closed until
requested, can be placed beside the game or on another monitor, and closing it
leaves the game running. Linux and Windows are supported.

Use a classic Windows 95/2000 utility appearance: grey panels, square bevelled
borders, white text fields, regular readable UI text and blue selections. The
normal game keeps its existing artwork and HUD. The first implementation uses
FLTK's classic desktop controls; it adds no companion executable or IPC service.

The first setting is **Extra dynamite chance**, entered as a percentage from
0 to 100, including decimals. Optional +/- controls change it in one-point steps.
Search accepts keywords such as dynamite, bomb, probability or room clear.

```text
Roughshod Overrides                              _  []  X
File   Edit
Short development | Seed: 72 | Paused          Resume game
Profile: Dynamite testing                  Search: dynamite

Rooms & pickups    Extra dynamite chance     [25.5] %
                   Base: 0                   Reset
                   Extra roll after first ordinary room clears.

YOUR OVERRIDES
Extra dynamite chance: 0 -> 25.5
Already cleared rooms are never rerolled.

Pending changes                Discard  Apply changes  Save overrides
```

Typing, copy/paste, Ctrl+A, Tab navigation and Escape cancellation are required.
Enter validates a field without applying the whole draft. Invalid values remain
visible with an explanation and cannot be applied. Name and save profiles with
ordinary file dialogs in a persistent overrides folder outside session saves.

## Probability semantics

- 0% retains existing drops. It does not disable normal dynamite rewards.
- At each eligible first clear of an ordinary first-floor combat room, the
  configured percentage gives a separate chance of one extra ordinary dynamite
  pickup. Normal rewards still resolve unchanged.
- If the normal clear award already selects collectible dynamite, do not add a
  redundant bonus. At 100%, an eligible clear therefore supplies dynamite through
  either its normal award or this bonus; it does not guarantee two drops.
- Exclude the entrance, bosses, shops, treasure rooms, special-room objectives,
  tutorials and debug scenarios, using the existing ordinary-clear eligibility.
- Use a separate deterministic seed derived from floor seed, room identity and a
  fixed policy tag. Never advance generation, ordinary loot or enemy RNG.
- Snapshot the chance, roll, pickup seed and delivery status at that first clear.
  Revisits, repeated Apply and save restoration cannot reroll or duplicate it.
- Apply affects future clears. Earlier completed rooms do not gain retroactive
  rewards, even if the setting changes from 0% to 100%.
- Placement/capacity failures retain the original pending outcome and retry
  delivery without rerolling. Changing the setting does not cancel an earned
  pending reward. Use ordinary pickup appearance, collection and item effects.
- Fresh attempts repeat the same room-local roll for the same seed. A higher
  percentage admits more of those fixed rolls, independently of discovery order.

Other triggers, such as breakables, chests and preplaced room pickups, are future
extensions. This first setting does not change all dynamite sources globally.

## Editing and persistence

Edit a draft, then Apply. Saving writes the applied configuration; pending changes
must be applied or discarded first. Load validates a file and previews it as a
new draft. A loaded file never applies silently. Show Pending, Applied unsaved,
and Saved clearly, together with the actual saved path.

Saving a named override stores only explicit changes against the selected,
versioned baseline. Existing complete balance presets remain separate and
supported. Their historical overrides field is relative to reference values,
not this new patch against the accepted GDS setup.

```json
{
  "format": "roughshod.overrides",
  "schema_version": 1,
  "name": "Dynamite testing",
  "base": {"profile": "gds", "revision": "<baseline-revision>"},
  "settings": {"room_clear.extra_dynamite_chance": 25.5},
  "room_additions": []
}
```

Usage:

```sh
./build/deathward --short-dev --overrides /path/to/dynamite-testing.json
```

Loading overrides does not open the editor. The default saved-file directory is
`deathward/overrides` under the platform's persistent user-data directory.
Use one override file per run: game defaults -> selected baseline/preset ->
overrides. Reject unsupported fields, invalid values and mismatched baselines
before changing live state. Preserve previous files on failed saves.

The editor reads authoritative values from the game and sends an explicit Apply
request on the same thread at a normal update boundary. Reject stale drafts if
another control changed the game configuration. Opening/focusing the window does
not change pause state; expose Pause/Resume explicitly. Clear held gameplay input
on focus loss so typing cannot cause movement, firing or dynamite placement.

Keep immediate debug commands such as Heal now or Kill enemies distinct from
exported gameplay rules. For future map settings, clearly label the action
**Apply & rebuild floor** when encounters and pickups will be regenerated.

## Extension contract

The user explicitly expects this editor to grow. Build the first dynamite probability feature
through the same extension points that later settings will use; keep the first
release small without hardcoding the entire editor around dynamite.

- Define settings in a shared registry with stable IDs, category, readable label,
  type, units, validation constraints, baseline/current values, help text and
  application policy. The game owns their meaning and authoritative validation.
- Generate ordinary numeric fields, checkboxes and choice lists from that
  metadata. New ordinary settings should not require copying UI, Apply or
  persistence code. Allow dedicated editors for richer data such as room layouts
  through an explicit extension point when that need actually arises.
- Give game-side settings handlers a common validation/application interface.
  Declare whether a change affects future actions, updates existing state or
  requires rebuilding the floor; expose that distinction consistently in the UI.
- Reuse the changed-values summary, per-setting reset, search/filter, dirty-state
  tracking and file operations across all categories. Keep future room additions as
  structured entries with stable IDs and once-only delivery metadata.
- Version override documents and expose the game's supported settings through
  the shared registry; reject unsupported or incompatible
  changes explicitly rather than ignoring them. Add migrations for intentional
  format changes so saved experiments remain usable.
- Keep rendering/UI, game application interface, override data and gameplay handlers
  separate. Test ordinary validation/serialization without needing the desktop
  window; verify application through the actual game.

Future categories can cover player/shooting, enemies, rooms/pickups and
view/performance. This is provision for growth, not authorization to migrate all
controls now or build a plugin framework. Deliver the dynamite path end to end
before extending its scope.

## Promotion into game defaults

An accepted override can be reviewed and moved into a versioned default game
profile. Saving a test does not change shipped defaults. The rule and its
percentage remain explicit, so adoption can be reviewed independently of the
GDS seed or a particular run save.

## Required checks

- Same seed/preset without overrides reproduces the accepted GDS floor.
- Enabled overrides preserve all original generated state, normal reward choices
  and shared RNG state, apart from declared bonus decisions/pickups.
- Check 0%, 100%, intermediate/decimal percentages, room-order independence and
  normal-dynamite suppression, plus ordinary appearance and collection.
- Repeat Apply, revisit, snapshot restore, changed probabilities, pending delivery
  and fresh retry obey the first-clear contract.
- Save/Load and fresh-process CLI loading reproduce the same configuration.
- The window opens only on request, belongs to the game process, resizes and closes
  independently, and accepts actual keyboard/clipboard input on Linux and Windows.
- Invalid/stale edits preserve live state; invalid saves preserve prior files.
- Frozen GDS packages, accepted models and existing combat values remain intact.

Next: review this first rule in the main game, then extend the same editor to
other manually selected rules.

Follow-up, 2026-12-13: the user requested a clear, tabbed design for moving
Advanced Tuning / Presets into this window, with proper information for every
control. The [migration design](override_editor_tuning_migration.md) and
[complete setting catalogue](override_editor_setting_catalogue.md) describe that
next stage. This follow-up is design work; the wider migration is not implemented.
