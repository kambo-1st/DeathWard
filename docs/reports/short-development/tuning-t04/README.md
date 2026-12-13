# T04 — Items and services in Game Tuning

Selected by the user after accepting T03 on 13 December 2026. This delivery adds
79 controls to the existing same-process classic desktop window. All 141 serialized
version-75 balance leaves now have editor coverage, plus the extra-dynamite rule.
No defaults, art, gameplay controls or frozen exhibition packages are changed.
No commit or push is included.

## Delivered

Items uses a left-hand list with public Roughshod names. Search also accepts stored
IDs and the older source names. The controls cover passive stat contributions,
active healing/protection/recharge, companions, trinkets, medicine, Red Elixir and
Blood Bargain. The existing supported key choices have named dropdowns. Percentage
multipliers have one-point steps; health uses half-heart steps. Rabbit Charm's
whole ward-heart pickup count is distinguished from Prospector's Key's health grant.

Shops & services separates stock/pool/level generation, live base prices, batteries,
grab bags, donation registers, travelers, shopkeeper destruction and blood-machine
payments/destruction. Earned shop progression is a named option, with forced levels
marked TEST. Offering payment/cost remain read-only because short-dev disables them.
Forced service results are named TEST choices with a persistent indicator and
qualified Review entries. Zero traveler/blood-machine costs receive test warnings.

All fields use the existing shared draft, group Reset, explicit live/full Apply,
Save/Open and one-file `--overrides` workflow. Stock generation requires the labelled
floor rebuild; live-only Apply leaves generation differences pending. A combined
Apply now installs chest eligibility before resize creates new chests, with rollback
on construction failure, matching live-then-map order. Existing chests retain their
birth eligibility. Disabled golden-key bag drops remain pending rather than rerolling.

Persistent help explains ownership, reference values, direction, timing and existing
object behavior. Read-only context shows owned copies/current active charge and timers,
actual effective Lookout Lantern probability, the donation threshold over discrete
roll slots, and current unsold shop-slot prices. These are labelled **Applied**;
they do not pretend to forecast a pending draft. Applying never grants ownership,
health, charges, currency, medicine or a forced reward immediately.

## Verification

The actual-Game override suite checks coverage of all 141 serialized leaves and all
79 T04 rows; bounds, read-only restrictions, named review entries and self-contained
file round trips; pure drafts; live versus staged shop changes; and the real consumers.
With a deliberately granted test kit, owned stats change independently, while applying
and restoring settings produces an exact pre-edit encoded state: inventory, health,
charge, protection/cooldown timers, flying shots, actors, pending rewards and RNG.
Ordinary active use, first-clear recharge, battery collection, owned shop discounts
and once-only purchases consume the edited values. A real paid donation completes
under its old rules; the next payment uses the edited forced jam. Retry retains the
experiment without granting the test kit. Combined and live-then-map Apply snapshots
match exactly. Existing item/service and GDS suites provide additional regressions.

Platform results, binary hashes and protection checks are recorded in verification.json.
Actual OS-window checks cover list/search navigation, typed values, half-heart
validation, a cross-tab draft, named service outcomes, Review, Apply, Save/Open,
group Reset, staged stock, disabled offerings and applied context. Exported JSON is
checked, not just screenshots. Initial automation issues (an unsupported shortcut
helper signature, asynchronous file visibility and a missing resumed-script variable)
are retained separately from the completed checks. A missed synthesized title input
required a real Play click/held Escape before the Windows editor check. UI review
also shortened cramped item labels, disabled the offering cost spinner, and replaced
slashes in medicine key labels: FLTK otherwise interprets them as nested menus.
The final native-window test verifies the exported medicine binding; a final spacing
check moves timing text clear of dropdowns in list pages. No game
validator was relaxed.

Raw logs, experiments, scripts and pre-T04 executables are under
`C:/Users/bohus/AppData/Local/Roughshod/tuning-t04/`. Small representative screenshots
are retained here. Existing T01–T03 work and personal/booth data remain intact.

## Review and next step

Open pause → Game Tuning in `--short-dev`. Select Items and an item, or Shops &
services and a group; type a value, Review, Apply, then Save as to a named file.
Item effects require actually obtaining that item through play. Use a separate
experiment for testing and Reset to recover its selected baseline.

Human T04 usability acceptance remains open. T05 is next: migrate selected visual
and performance preferences into View and the experiment file, then remove the
short-dev Advanced Tuning entry point. The legacy panel remains available until
that migration is complete. This delivery does not claim complete native-game parity
or change the deferred GPU animation strategy.
