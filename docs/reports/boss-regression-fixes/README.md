# Tuff route and Peep regression fixes

Selected by the user after accepted custom-boss removal commit `fc6a3930`. This work addresses the two recorded failures without changing the accepted player controls, user preset or source balance values.

## Tuff objective route

The seed22/internal floor2/displayed room11 witness contains Tuff19.2 and its two809 bomb-supplier statues. One supplier at(-28,90) placed its solid body beside the objective at(-27,91). A point overlap check considered that diagonal corner clear, but the swept movement footprint could not reach it. No coarse or fine-grid goal was reachable; removing breakable cover did not help. This is a supplier-placement problem, not a reason to relax collision or change room shape.

Supplier planning now temporarily reserves the actual bodies together and checks the entry, exit, objective, reward and door approaches before accepting each location. Rejected candidates advance through the existing deterministic candidate list. Both suppliers and their rules remain; temporary reservations are removed before creating actors or returning a failed placement. The regression checks exact endpoints, every physical route segment, actual walking to the boss-room objective and exit/descent at75%,100% and150% room scale.

The walking fixture explicitly supplies the earlier story prerequisite, which belongs to another room, and uses debug clearance/invulnerability to isolate navigation from combat. Clicking beside a supplied bomb can legitimately target the pickup first; the fixture repeats the ground click after collection. It does not teleport through the tested routes or establish human fight/balance acceptance.

Investigation also exposed a regression introduced by the preceding removal: segmented, Loki and Hornfel constructors called the generic Boss factory, which now creates Monstro. They consequently inherited an unrelated Monstro component. These specialized constructors now start from a plain actor and set their own boss identity. Tests reject mixed controller state. Generic/legacy boss requests still use Monstro, and custom bosses stay retired.

## Peep combat test

The original bot circles the room origin regardless of the boss's new position, firing while moving. Its trace lands only168 damage in the first135 seconds despite369 shots; the unchanged standing-shot probe lands624 damage in10 seconds. Current projectile range/travel and movement inheritance make the old orbit-and-aim bot ineffective.

The test bot now follows the current body, stops to fire within reach, and avoids committed landings, nearby hostile projectiles, creep and detached eyes. It retains the original six half-heart units,24 internal damage, no bombs, no invulnerability and150-second limit. This is the historical direct-Simulation test kit, **not** the main game's11.2 internal starting damage or proof of native/human balance. No Peep production code, source values, player aiming, movement, dodge, shooting or damage values are changed.

## Validation and remaining work

Native build passes. Across the initial run and focused reruns, **11 of12 suites pass**: segmented bosses, Loki, Hornfel, Peep components, canyon bosses, seeded opening bosses, Monstro loop, Duke loop, expedition services, save/resume and destruction. Loki/Hornfel/Tuff reward fixtures now explicitly select an active expedition profile; their old empty Mine profiles incorrectly expected expedition payouts after the preceding removal changed that policy. Reward assertions remain intact.

The new Tuff regression fails against reconstructed parent `fc6a3930` and passes against the current build. Its full suite also passes. Peep's three forms finish in37.58/34.23/36.20 seconds with3/1/1 half-heart units remaining, using the historical test kit described above.

**Still failing:** `floor_progression` passes the original seed22 witness, then reaches a separate shop-navigation failure at seed153/internal floor2/room8 (displayed floor3/room9). Its entry and counter approach are individually clear; the normal grid cannot connect them. A0.5-unit diagnostic grid reaches all200 goal anchors. Removing movement bodies or breakables alone does not repair the normal path. The same diagnostic output is byte-identical against parent `fc6a3930`, so this is a pre-existing pathfinder/terrain-sampling issue, not the Tuff placement regression. It remains open; no navigation or room-shape changes are included here. Next proposed work is a bounded repair for this shop route, followed by a main-game check.

Evidence:

- `ctest.log`: original12-suite run, including failures before fixture corrections and the newly exposed shop witness.
- `fixture-tests.log`: passing Loki/Hornfel rerun; intermediate Tuff click-target assertion failure is historical.
- `segmented-final-test.log`: final complete Tuff CTest, including all three actual walking/descent cases.
- `parent-verification.json`, `tuff-parent.log`, `seed153-parent.log`, `seed153.log`: parent failure and unchanged shop diagnostic.
- `verification.json`: aggregated suite results, final source hashes and92 protected-input checks. The full165% preset,250% vegetation/helpers OFF, accepted shooting, all mechanics assets and trailer remain unchanged. Snapshot headers/fields are unchanged; the pre-change executable is preserved outside the repository.

For reproduction, `run-checks.py` builds and runs the selected suites; it still reports the open shop failure. `verify-parent.py` reconstructs the three parent production objects in a separate temporary archive and reruns the focused before/after diagnostics without replacing the main build. Earlier exploratory scripts/logs record discovery steps, not additional acceptance.

The user requested committing these existing fixes on10 December as part of the final repository checkpoint. No new human boss handoff acceptance is inferred. Broader native parity, complete-floor human acceptance and cross-build save migration remain unfinished; optimization remains deferred.
