# Move Advanced Tuning into the desktop editor

T01–T05 are implemented and accepted; see the [T01](reports/short-development/tuning-t01/README.md), [T02](reports/short-development/tuning-t02/README.md), [T03](reports/short-development/tuning-t03/README.md), [T04](reports/short-development/tuning-t04/README.md) and [T05](reports/short-development/tuning-t05/README.md) reports. The user accepted the final T05 handoff ("ok, nice done!"). The migration is complete and included in the user-requested checkpoint.

Design proposal, 2026-12-13. Requested after the first dynamite override delivery.
This document records the migration design and its deliveries. The existing editor is
the starting point: same application, separate optional window, classic desktop
appearance, typed values, explicit Apply and named files.

## The proposed screen

Use seven top-level tabs. Profiles, search, help and pending changes stay in the
same position when switching tabs.

| Tab | Groups |
| --- | --- |
| Player & weapons | Movement; shooting; dynamite |
| Enemies | Common health; enemy selector; boss tuning |
| Rooms | Size and routes; room contents; doors; special rooms; boss selection |
| Loot | Room-clear drops; pickup timing; chests; treasure pool |
| Items | Passive items; active items; companions; trinkets; medicine |
| Shops & services | Stock; prices; batteries and bags; donations; traveler; blood machine |
| View | Camera; scenery; readability; style and weather; performance |

Do not reproduce the current chains of small navigation buttons. Short tabs show
group boxes; Enemies and Items use one searchable list on the left and the selected
enemy/item's settings on the right. Keep selections when switching tabs. Identify
enemies by their Roughshod model/name and behavior; source controller names remain
searchable aliases. A small preview can help where labels alone are ambiguous.
Use the existing public item names from `assets/gds/presentation.txt`. Where a
rule is relevant to two tabs, offer a link to its single authoritative control
rather than presenting two independently editable versions.

```text
Roughshod — Game tuning
Profile: More dynamite       [Open…] [Save] [Save as…]
Base: GDS accepted settings   Seed: 72   Paused   [Resume game]
Search all settings: [                    ]  [ ] Changed only

[Player & weapons][Enemies][Rooms][Loot][Items][Shops & services][View]

SHOOTING
Fire rate         [ 1.93  ] shots/second       Next shots    [Reset]
Bullet speed      [ 1.05  ] stat               Next shots    [Reset]
Bullet range      [ 6.50  ] tiles              Next shots    [Reset]

Bullet speed
How quickly bullets travel. Higher values reach targets sooner.
This does not change firing frequency or maximum distance.
Applies to new shots; bullets already flying keep their speed.
Base: 1.05   Applied: 1.05   Allowed: 0.10–3.00   Step: 0.01

2 pending changes: fire rate, bullet speed                 [Review]
[Discard pending]                [Apply changes (2)] [Close]
Applied; unsaved / Saved to: <clickable file path>
```

The values above illustrate the loaded GDS baseline, not universal reference
defaults. For example, Reset must restore this profile's Speed 1.10 and zoom 165%,
not the old panel's hardcoded Speed 1.00 and zoom 160%.

## Information every control must provide

Each setting needs all of these fields before it is considered migrated:

1. A plain name and a one-sentence explanation visible beside/below the control.
2. Its unit and what increasing/decreasing it does. Distinguish an interval
   (higher means slower attacks) from a rate (higher means faster attacks).
3. Baseline, currently applied and draft values. Show baseline/applied in the
   persistent help area to avoid crowding every row with numbers.
4. Allowed range, small keyboard/spinner step and any meaningful automatic mode.
5. When it takes effect, plus what happens to existing actors, shots or rewards.
6. Dependencies and meaningful interactions, such as ownership of an item,
   discounts, disabled content or health changes that retain injury proportion.
7. Whether it is a normal rule, a historical comparison or a forced test outcome.

The selected/focused control updates a persistent help pane. Mouse hover may
repeat this information, but help must not require hovering. Search matches names,
descriptions, categories and old labels; results show their tab and navigate to
the actual setting. Invalid text remains editable and has a local explanation.
Nothing is silently clamped or applied while typing. Tab/Shift+Tab, Ctrl+A/C/V,
Enter validation and Escape cancellation remain.

Use checkboxes for simple on/off rules and labelled dropdowns for choices. Do not
expose magic values: `-1` becomes **Automatic** or **Use earned shop level**;
room range `0/0` becomes **Use generation defaults**. Display health in hearts
with half-heart steps, preserving the underlying integer units. Distinguish full
ward-heart drops from ward half-heart health grants.

For multipliers, show percentages with a precise description of their reference.
An extra drop probability of 25% is different from a chance multiplier of 25%.
Do not label a multiplier as the final probability. Show the effective chance
separately where the game can calculate it. Bullet motion must not require engine
world-units-per-second arithmetic from the user.

Use one-point steps for percentage controls where their existing domain permits
it. Room scale and route length retain 1% steps. Nominal room range currently has
two-tile increments; explain this instead of pretending arbitrary values are
supported. Generation chooses a range first, then room scale applies.

## One editing workflow

All controls edit a shared draft. Switching tabs never applies or loses it.
Use visible timing labels, not just colors:

- **Live after Apply:** movement, prices, zoom, current enemy health where supported.
- **Next event:** new shots, next AI phase, future clear, next donation or pickup.
  The help must name the exact event rather than saying only “live”.
- **Rebuild floor:** size, routes, generated contents, stock/pools and boss choice.
- **Next run only:** only if an actual setting requires it; no invented restart
  requirement for settings that already support regeneration.

With only live/event edits, show **Apply changes (N)**. With generation edits,
show **Apply & rebuild floor (N)** and an inline impact summary: encounters and
pickups reset; player/build are retained. Also offer **Apply live changes only**
when both kinds are pending; the remaining generation draft stays visible.
There is one common Apply area, not separate buttons scattered through each tab.
Do not block regeneration after exploration or require an application restart.
The explicit rebuild button is the action; routine testing needs no extra approval
dialog. Validation failures retain the entire draft and leave live state intact.

The pending-change review lists `setting: old → new`, timing, and any dependent
effects. Example: dynamite damage can also change automatic blast radius and
automatic self-damage, so show the resulting values together. Group reset changes
the draft only. “Reset everything” belongs in the menu, away from routine Apply.
No tuning operation grants inventory, revives enemies, refills active items or
rerolls earned rewards unless it is an explicitly labelled existing test action.

## Profiles without competing Save/Export/Remember buttons

Use **Open**, **Save**, **Save as**. Opening any supported format loads a draft
and previews differences; it never partially applies values during file loading.
The file path and Pending / Applied unsaved / Saved state stay visible.

- **Apply** changes this run and the settings used for retries in this session.
  This replaces the extra “Use next expedition” step inside the new editor.
- **Save** writes the complete applied experiment. It is unavailable while there
  are unapplied changes, with a clear reason. Applying does not silently overwrite
  an existing file.
- One file must recreate the experiment on a later launch, including the selected
  baseline, rule overrides and selected display preferences. Keep separate sections
  internally, while presenting one file to the user.
- Existing `--balance-preset` files and version-1 dynamite overrides remain readable.
  Import old formats into a draft; never overwrite the originals on import.
- A versioned experiment format should embed the selected full baseline/preset
  with its identity and sparse override values. It must not depend on a second file
  in an old session folder. Keep `--overrides FILE` as the ordinary launch path.
- Unsupported fields or a genuinely incompatible mechanics contract produce an
  actionable error. Never quietly discard settings or relabel them compatible.

The baseline must become an immutable session/profile object. Currently
`overrideBaseRevision()` derives from the mutable `balancePreset`; directly
reusing that behavior for migrated tuning would make every applied stat change
change the baseline underneath the override. Keep base, draft and applied state
distinct. Show actual effective short-dev settings, including mode adaptations;
the shipped preset file alone does not include every GDS adaptation.

## What goes where, including unusual controls

The [setting catalogue](override_editor_setting_catalogue.md) accounts for all
**141 leaf settings in the current version-75 balance export**, plus the existing
extra-dynamite rule. It provides proposed names, help and application timing.
Some fields combine into one understandable control: the three boss-selection
flags become one dropdown, and the two room-range values share an Auto/Custom
selector. This is coverage accounting, not a plan to display 142 rows at once.

Keep historical policies and forced outcomes in a clearly labelled **Test options**
group inside the relevant tab, initially collapsed and searchable. Preserve them
for experiments, but distinguish “Normal random result” from “Force two coins”.
Show a persistent “Forced outcomes active” indication if one is selected. Plain
probability/price/speed rules remain in the main groups.

Current GDS restrictions, including disabled sacrifice, remain effective. If an
old control cannot affect this mode, show why and its current status; do not make
an apparently working checkbox that has no effect, or silently re-enable it.
Reintroducing retired services/bosses is outside this UI migration.

Current health, keys, coins, active-item charge, donation bank and generated-room
facts are read-only context, not preset values. Developer actions such as Heal or
Kill enemies remain separate commands. Room geometry, eight-direction controls,
universal dodge and accepted combat balance stay unchanged by moving the UI.

## Small reviewable deliveries

| Delivery | Work | Human check |
| --- | --- | --- |
| T01 — Window and first complete profile | Seven tabs, search, help pane, one shared draft; move player/shooting, default zoom and existing extra-dynamite rule; versioned import/save/CLI round trip | Edit Speed, fire rate, zoom and drop chance; switch tabs; confirm no change before Apply; save and relaunch one file |
| T02 — Rooms and rewards | Room range/scale/routes, layouts, doors, special-room controls, ordinary reward gates, chests; common rebuild review | Resize after exploring with small steps; map stays unchanged until rebuild; pickups reset only as explained; completed clears never reroll on live Apply |
| T03 — Enemies and dynamite | Regular/boss health, existing movement/attack controls, boss selector, dynamite fuse/radius/damage | Slow one controller without changing the others; injury proportion stays; existing bullets/lit dynamite retain promised values |
| T04 — Items and services | All remaining passive/active/companion/trinket/medicine settings, shop prices/stock, donations and forced outcomes | Owned-item effects work through gameplay; no free resources; price versus generation changes are clear; disabled features explain themselves |
| T05 — Finish migration | Move selected visual/performance controls into View, complete catalogue coverage, remove short-dev's old tuning entry point | Find every migrated control by search; load an old preset; reproduce a saved experiment on both platforms |

T01 must not create placeholder sliders that do nothing. Unmigrated categories
say what remains in the old panel during the transition; the old entry point stays
until all its supported settings have an equivalent. Moving non-balance visual/FPS
preferences is a separate final batch, with their own persistence semantics retained
unless the unified experiment explicitly overrides them.

## Implementation and verification requirements

- Extend the shared registry with tab/group, value type, unit conversion,
  default/applied/draft readers, validation, description, timing, dependencies,
  search aliases and setting status. Reuse actual game validators and consumers.
- Replace the old boolean navigation state with tab and selected-category IDs for
  this window. Reuse existing Game/Simulation handlers rather than duplicating
  balance arithmetic in the UI.
- Validate and resolve the complete draft before changing the game. A failed
  import/rebuild cannot leave a partial mix of settings. Apply live-only must not
  consume generation edits.
- Keep probability streams and seeded generation behavior unchanged except for
  the selected rule. Opening/searching/editing/cancelling must preserve exact state.
- Each migrated field needs help and a meaningful consumer check. Test distinctive
  behaviors (shots in flight, injured enemy health, pending loot, room regeneration,
  items not owned), rather than duplicating one test per trivial text widget.
- Verify draft retention across tabs, typed decimals, invalid input, search,
  dependency explanations, baseline reset, one-file Save/Load/CLI, retry retention,
  and independent window close on Linux and Windows.
- Read-only health/context must never be serialized as configuration. Forced test
  outcomes must round-trip explicitly, with their warning still visible on reload.
- Retire the old short-dev entry point in T05 after full field coverage; include
  this change in the final human review. Ordinary/non-short-dev tooling retains its legacy UI.

Evidence inspected: `Renderer::balancePanel`, `GameTuning.cpp`,
`BalancePreset.hpp/.cpp`, the current version-75 export and component tuning
headers, `GameOverrides.cpp`, `OverridesEditor.cpp`, and public GDS names.
Catalogue wording is a migration specification; final consumer edge cases must
be confirmed in the corresponding delivery before wiring a control.
