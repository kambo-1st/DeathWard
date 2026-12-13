# T05 — View and the completed tuning migration

Selected after the user's acceptance of T04 on 13 December 2026. The same-process,
optional classic desktop window now covers all 141 serialized balance leaves,
the extra-dynamite rule and seven separate View preferences. Included in the
user-requested checkpoint; no push.

## Delivered

View has five groups: Camera, Scenery, Readability, Style and weather, Performance.
Default zoom stays in balance; vegetation (0–500%), ground detail, friendly bullet
appearance width (15–100%), helper guides, 17 named visual styles, sandstorm and
FPS are separate presentation settings. Percentages have one-point steps. FPS
uses a named Limited/Uncapped selector and a typed 1–1000 cap. Uncapped disables
the numeric entry and removes the requested limiter; it does not promise a rate.

Each field uses the shared draft, persistent help, baseline/applied values,
Review, group Reset and explicit Apply. Live-only Apply also applies View while
retaining any pending generation changes. Vegetation rebuilds the scene's visual
cache; none of these seven preferences rebuilds room geometry or edits combat.
Bullet width is appearance only and affects already flying bullets visually.
Sandstorm uses the existing rendering blend. CPU animation remains unchanged.

New version-3 experiments save all seven selected View fields and their immutable
reset baseline in separate sections. They retain the existing embedded balance
baseline and sparse balance patch. Version-1 rules, version-2 experiments and old
balance presets remain readable; their absent View section retains current View
values and its selected baseline. Save/Open, retry and one-file `--overrides`
loading preserve the selected presentation. An explicit short-dev `--fps-cap`,
`--style` (or `--cel-shading`) or `--sandstorm` wins over the loaded file.

Short-dev Pause now has **Game Tuning**. The old Advanced Tuning button and the
editor's old-panel shortcut are removed. A legacy short-dev OpenBalance action
redirects to the desktop window. Ordinary/non-short-dev legacy tuning remains.
The pause FPS quick controls remain usable and survive retry; external display
changes invalidate a stale editor draft. GDS booth restrictions remain.

Audio and fullscreen keep their platform controls. Canyon-river generation stays
with its existing hub/CLI control because it changes the generated map. Current
health, inventory, camera orientation, cheats and one-off commands are not preset
rules. See the [complete catalogue](../../../override_editor_setting_catalogue.md).

## Verification

The actual-Game override suite checks pure drafts, all seven real owners, strict
v3 parsing, overflow/fraction/type rejection, named choices, old-file imports,
immutable baseline, Reset, stale edits, retry, Uncapped and mixed map/live Apply.
After normalizing the experiment metadata, a View-only Apply retains an exactly
equal encoded simulation, including health, inventory, flying shots, collision,
geometry, pending outcomes and RNG.

The Game/Renderer suite verifies the new entry through mouse input, legacy action
redirection, actual vegetation-cache refresh (0 to 1046 plants in its fixture),
bullet/style consumers and exact simulation equality. Existing bee helper OFF/ON,
visitor/input/reset, FPS, trailer, fullscreen and map/population checks remain.
Native OS-window checks exercise typed controls, search, choices, invalid input,
Apply, group Reset and native Save/Open; exported JSON is checked, not just clicks.
Fresh CLI checks compare the complete saved document, including precedence and
unchanged reset baseline. Platform outcomes and hashes are in verification.json.

Initial Linux automation clicked left of the checkbox; the exported JSON caught
it. Corrected coordinates passed unchanged production code. The first snapshot
check lacked its development Python/libclang paths; the existing local toolchain
then verified the unchanged schema. The CLI test caught the old short-dev option
allowlist rejecting style; it now permits the selected presentation flags only
in short-dev and preserves booth restrictions.

An initial Windows incremental build retained old GameTuning/GameQuest objects
after the Game layout changed. The new executable failed before producing test
results; an event-log address and link map located corrupted Game-owned data at
destruction. The affected objects were invalidated and rebuilt. Prior review
executables/processes were not overwritten. For staged Windows builds after Game
header changes, rebuild all Game-dependent units (or use a clean build); do not
trust the earlier incremental executable. Failed attempts and diagnostics remain
alongside successful evidence on C:.

## Human check and handoff

The final review opens paused in **View → Scenery**, with accepted settings restored:
165% zoom, 250% vegetation, 35% bullet width, ground detail on, helpers off, Original
style, no storm and 60 FPS. Change vegetation or FPS, Apply, then Save as a named
experiment. Reopen that file or launch with `--short-dev --overrides FILE`.

The user accepted the T05 handoff ("ok, nice done!"). T01–T05 implementation and
human review are complete;
this is not a claim that unrelated first-floor parity or deferred work is finished.
The prior T04 review executable remains unchanged and available. Frozen booth packages and accepted assets
are preserved. Raw evidence lives under
`C:/Users/bohus/AppData/Local/Roughshod/tuning-t05`; only compact selected evidence
belongs in this report directory.
