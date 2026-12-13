# T03: Enemy and dynamite tuning

Selected by the user on 13 December 2026 after the T02 handoff. This delivery
migrates existing controls into the same-process desktop window; it does not
change default balance, controllers, assets, controls, CPU animation or the frozen
exhibition packages. No commit or push is included.

## Delivered

Enemies now has a list on the left and only the selected role's controls on the
right. Global search also matches the original controller names. Eighteen typed
percentage controls cover ordinary health, Western pursuers, red spiders,
attacking honeybees, shooting bumblebees, death-burst red bees, burrowing meerkats,
the wild boar boss and queen bee boss. Percentage steps are one point; validation
uses the existing consumer ranges. Higher attack **delay** means slower firing.
100% is the existing controller's standard value; Reset restores the selected
profile baseline, which can differ from 100%.

Player & weapons groups Movement and shooting separately from Dynamite. Ordinary
dynamite exposes fuse, radius, damage, Automatic/Override self-damage in half-heart
steps, and the historical rock-shielding rule. Persistent help and Review display
the actual derived fuse seconds, radius in floor tiles (centre to edge), and player
hearts. These results call the existing InventoryBombTuning functions. Changing
blast damage can change the automatic radius/self-damage. Lit charges retain all
birth settings, including shielding; special item bombs retain their own rules.

Rooms / Boss selection replaces the three independent flags with one named
choice: the supported seeded boar/queen pool, fixed wild boar, fixed queen bee or
legacy floor-profile choice. It requires the existing explicit floor rebuild;
live-only Apply leaves it pending. The legacy option uses the existing floor
profile and does not restore retired custom bosses. Imported flag combinations
stay intact through no-op load/save and baseline Reset. Equivalent effective
choices with different imported flags are still disclosed in Review.

Fixed boss choices have TEST labels and join the existing persistent warning.
The accepted GDS baseline already fixes the wild boar, so it displays one active
test option on opening; this is disclosure of the existing setting, not a change
to the boss. Explicit zero dynamite self-damage also receives a warning.

The shared draft, group Reset, live-only/full Apply, one-file Save/Open/CLI and
retry baseline remain. Enlarged help accommodates dependent dynamite results.
No free enemies, items or dynamite are granted by the editor. The original
Advanced Tuning panel remains for T04/T05 settings.

## Verification

The expanded actual-Game override test exercises all eighteen enemy consumers
and every dynamite value. Injured active and resident enemies/bosses keep their
health fraction, with ordinary/boar/queen health changed independently. Queen
children receive their intended velocity scaling. After normalizing only intended
health, offspring velocity and configuration changes, the encoded simulation is
exactly equal: AI phases, queued shots, lit charges, player, floor, rewards and RNG
are retained. A real newly placed charge receives the selected fuse, damage,
radius, half-heart injury and shielding. Derived help matches that charge.

The same test validates bounds/half-heart steps, Automatic conversion, files and
retry, live-only deferral of boss selection, actual queen/boar generation after
rebuild, and all eight legacy flag combinations through file and Reset. T01/T02
and original extra-dynamite checks remain in the suite. Existing GDS regression
checks cover actual Game/Renderer visitor/input/reward/exit, retry, trailer,
fullscreen, tuning and FPS. Selected existing dynamite/Pooter/Full Fly/Round Worm
suites check birth policies, attack timing and phase transitions. Final platform
results and executable hashes are in verification.json.

Actual Linux desktop checks use the enemy list, search, typed percentages,
Auto/Override hearts, derived help, Review, Apply, classic Save, group Reset and
staged boss choice. The exported experiment contains ordinary HP70%, shooting
bee movement45% / bullet speed50% / delay150%, dynamite fuse200% / radius150% /
damage150 / self-damage0.5 hearts, and rock shielding enabled. Windows loads this
single Linux file, edits a separate experiment and exercises native Save/Open.
A fresh final Linux CLI reload and the Windows handoff are recorded separately.
Human usability acceptance remains open.

Two pre-existing test assumptions needed adaptation: a generic reset loop tried
to feed the hidden Automatic sentinel into a numeric input, and a forced-option
count omitted the newly exposed fixed boss. The corrected checks follow the
actual mode reset and account for the existing baseline choice. Numeric negative
injury remains invalid. No game validator was relaxed. The first Windows UI pass used a Linux list-row
coordinate and selected meerkat cycle speed instead of boar health; a synthetic
arrow also left injury on Override. Export inspection caught both. The final
Windows check uses search for the boar and explicit mouse choices for injury,
saves both Override and Automatic, then reloads and saves the original settings
for exact comparison. Initial incomplete captures/results remain historical. Initial Linux preview
captures precede moving the derived dynamite summary out of the pending-setting
count into its own Review section; the final build/Windows review uses that fix.

Snapshot generation retains 236 records / 2457 fields. All 229 protected inputs
are checked against the preceding manifest. Pre-T03 binaries are preserved in
`C:/Users/bohus/AppData/Local/Roughshod/tuning-t03/before/`; raw logs, experiments
and screenshots use the parent directory. Existing old-run snapshot compatibility
guards remain; no legacy save migration or broader gameplay parity is claimed.

## Human review

```sh
./build/deathward --short-dev
# Pause -> OPEN OVERRIDES EDITOR -> Enemies
./build/deathward --short-dev --overrides '/absolute/path/experiment.json'
```

The current Windows run is paused with Enemies / Common health open. After the
explicitly requested final editor checks, the saved original experiment was
restored exactly; no test settings remain applied.

Select Shooting bumblebee, lower Movement and increase Attack delay. Apply, close
the editor and play an ordinary encounter with that enemy. For dynamite, compare
the displayed result before placing a new charge. Boss choice belongs to Rooms
and explicitly rebuilds the floor. Save the applied experiment to reuse it.

Next in the [plan](../../../override_editor_tuning_migration.md): **T04—Items and
services**, including remaining item effects, shop prices/stock and service rules.
