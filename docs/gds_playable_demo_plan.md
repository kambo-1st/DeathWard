# Roughshod — GDS playable demo

Updated 2026-12-10 after the user selected preparation. The native exhibition mode is implemented; the requested public revision and Linux/Windows packages pass their focused checks. Human booth acceptance remains open.

## Current handoff

Ubuntu fullscreen correction: use the [updated Linux package or small update](reports/gds-demo/linux-fullscreen/README.md); the existing final Windows package remains unchanged.

- Linux is the primary booth platform; native Windows is the backup.
- Run `./scripts/run-gds-demo.sh`; add `--fullscreen` for the booth display.
- Seed72 uses the complete accepted165% preset,250% vegetation/helpers OFF,
  accepted movement/shooting and normal starting health. The requested public
  revision uses4× original ordinary enemies (double the previous multiplier),
  keeps only the entrance quiet and adds a fight to the former quiet site,
  hides enemy labels, uses
  Roughshod names and disables sacrifice. Five combat rooms contain32 ordinary
  enemies; treasure, shop, one boss and seven fireplaces remain. Bee aiming guides
  are hidden with Helpers OFF. The objective box and minimap are hidden; coin/key
  counts remain beside the hearts. Initial controls help is in the top-right box
  position; Q places dynamite without rotating the camera in game-fair mode.
- After60 seconds of inactivity, the accepted30-second trailer loops; input
  returns to a fresh title. PLAY TRAILER also starts it immediately from the
  title, pause or end menu and returns there without resetting a paused run.
  The timeout is editable in `assets/gds/attract.cfg`.
- Original preset/assets remain protected. Exhibition-only rules are documented
  in `assets/gds/README.md`; configuration changes apply on the next launch.
- Both platform builds, visitor/content checks, package integrity and local
  launches pass. Download paths and evidence are in
  [final packages](reports/gds-demo/final-20261210/README.md).
- Human difficulty/duration review, target-PC checks, two unfamiliar players and
  the one-hour booth rehearsal remain open.

See [operator guide](gds_operator_guide.txt) and [control card](gds_controls.txt).

## Aim

A visitor starts playing within 30 seconds, understands movement/shooting/dodge without a spoken explanation, and experiences a satisfying 5–10-minute run. Use the existing main game, one tested opening-floor seed, normal combat and one supported boss. Time the actual route before promising that session length. End after that boss and its reward; do not send visitors into later floors.

Keep the accepted movement, eight-direction firing, universal dodge, shooting/audio and balance. Begin with the complete accepted 165% preset, 250% vegetation and helpers OFF. Any hardware-specific presentation adjustment belongs to a separate demo configuration. Do not overwrite the developer's saves or preferences.

The official [GDS website](https://gdsprague.com/) lists 11–12 December 2026. If this is the intended edition, prioritize the minimum package and rehearsal below immediately. Booth acceptance, setup/access times, equipment and the target computer still need confirmation from the user's exhibitor arrangements. No organizer has been contacted.

## Initial review findings (historical; see current handoff above)

- `--expedition`, `--seed`, `--save` and `--balance-preset` already exist in `src/main.cpp`; they provide a starting point, not a finished exhibition mode.
- Ordinary expedition death/retry exists. A complete visitor reset must also reset the run, camera, selected settings and temporary progress after victory or abandonment.
- Developer mode currently defaults ON in `src/core/Game.hpp`, and F1 can toggle it. Public demo mode needs to gate its shortcuts and tuning/editor access, rather than merely hide the panel.
- The normal full-experience front end includes campaign/save-slot flows. The booth needs a short Roughshod-branded Play/Controls screen and direct canyon entry.
- The current Tuff/factory fixes are uncommitted and await human review. See [regression report](reports/boss-regression-fixes/README.md). The separate seed153, displayed-floor3 shop-route failure remains open. Do not claim it repaired; the proposed one-floor boundary excludes that witness. Test every accessible route in the chosen demo independently.
- At the initial review, the Windows executable and ZIP were dated 2026-10-03. This is superseded by the rebuilt and locally tested native Linux/Windows revision9 packages; target-PC acceptance remains open.
- Earlier native measurements fall below 60 FPS in crowded combat. Target-PC performance is unverified. Broad optimization remains deferred; first test the actual proposed demo and use existing presentation controls where necessary.

## Small deliveries and human checks

| Delivery | Concrete result | Human check before continuing |
| --- | --- | --- |
| GDS01 — playable route | Choose and walk one opening-floor seed with approachable early combat, an obtainable upgrade, useful pickups and one supported boss. Use ordinary main-game content; record the exact preset, seed and build. Inspect optional accessible rooms too. | Play it at normal health and damage. Confirm navigation, enemy readability, pacing and a useful upgrade. Record actual completion time and where guidance was needed. |
| GDS02 — visitor flow | Add a dedicated exhibition mode: Roughshod Play/Controls screen, direct entry, short control hints, death Retry, boss/reward completion screen and Play Again. Isolate demo saves/settings; provide an operator reset; prevent public access to cheats, editor and balance tools. | Start → fight → die → retry; then win → Play Again. Each new visitor gets identical starting health, inventory, map and camera. Try developer keys and confirm they cannot change the run. Normal development mode must retain its tools. |
| GDS03 — offline package | Produce a fresh native build for the actual station, with assets, preset, launcher, version/checksum and short operator instructions. Copy it to a clean folder and a backup USB. | Launch without network or build tools from a standard user account. Check audio, fullscreen/window focus, mouse capture and display resolution on the exhibition PC. |
| GDS04 — booth rehearsal | Exercise consecutive visitor sessions and the busiest accessible encounter. Prepare the printed control card, existing banner/trailer/screenshots and a verified destination for a QR code. Freeze the tested package. | Have at least two people unfamiliar with the game play without coaching; run repeated death/win/reset cycles and a one-hour station session. No crash, unreachable objective or progress/settings leaking to the next visitor. |

GDS01 should first test the existing generated floor. If its full route exceeds the desired session length, propose a smaller demo-only route using existing rooms; do not silently change production generation or combat values.

Completion requires the boss reward to be resolved before ending the demo. There must be no accidental descent into another floor. Keep the final score/thanks screen until Play Again or operator reset. Idle return and the attract-mode trailer are now implemented: held controls prevent timeout; 60 seconds without input clears the abandoned attempt. Manual PLAY TRAILER preserves a paused attempt.

## Control card

Teach one primary scheme first, retaining all accepted controls: **WASD** move, **right mouse button** shoot toward the cursor using the existing eight-direction aim, **Space** dodge, **Q** dynamite in game-fair mode, **E** interact, **Esc** pause. Explain the existing arrow-key firing alternative in the expanded controls screen. Verify the card against the final executable, including any collectible-specific prompts in the selected route. New controller support is outside this minimum delivery.

## Booth preparation

- Confirm the PC/OS/GPU, monitor resolution, keyboard/mouse, headphones, power and setup arrangements from the exhibitor confirmation.
- Keep the tested executable and backup locally; the demo must not require Wi-Fi.
- Use the existing [logo](artifacts/roughshod-logo-2026-12-07/), [banner](artifacts/roughshod-steam-banner-2026-11-19/) and [six screenshots](artifacts/roughshod-presentation-stills-2026-12-07/). The accepted [30-second trailer](../trailer/fort-scenes-v2/roughshod-30s-fort-scenes-v2.mp4) can loop on a separate screen.
- Use a QR code only after the actual Steam/project URL is supplied and verified. The [official Indie Expo page](https://gdsprague.com/index.php?action=indieexpo) describes a Steam event for participating games with active Steam pages; inclusion for Roughshod has not been confirmed.
- Observe whether visitors discover firing/dodge, find their route, obtain an upgrade and understand why they die. Ask what confused them and whether they want another run. Record brief feedback without collecting personal details by default.

The final packages preserve revision9 runtime assets and record committed source `68beafcb`. The booth laptops are ThinkPad T14 Gen 2 and T470; their performance remains unmeasured. See [laptop check and optional fallback](reports/gds-demo/final-20261210/laptop-check.md).

## Final preparation for 11 December

These are outstanding checks, not completed acceptance:

- [ ] Run the exact final package on the booth PC offline, from a normal user account. Check fullscreen, audio and focus loss; complete a normal-health run through boss reward and exit, then death/retry and New Visitor.
- [ ] Check automatic trailer start/wake and manual PLAY TRAILER/return. Leave repeated sessions running for an hour, including the busiest fight, and watch for stutter or resource growth.
- [ ] Ask two unfamiliar players to try it without coaching. With the map hidden, specifically watch route finding and whether the denser fights allow a satisfying first attempt. Record actual session length.
- [ ] Copy the tested Linux ZIP and Windows backup ZIP to USB. Extract and launch the backup; freeze those exact packages. The repo's Windows dist paths are symlinks to C: artifacts: copy the ZIP contents, not a Linux symlink.
- [ ] Prepare power, charger, display adapters, keyboard/mouse and audio; confirm setup time and booth equipment from the exhibitor arrangements. Set the booth OS to avoid sleep and notifications during play; schedule updates outside the event.
- [ ] Print controls and the Roughshod name. If a Steam/project destination is available, verify its QR code on a phone; no destination or QR has been supplied here. Keep a simple feedback sheet.

No additional gameplay feature is proposed before this rehearsal. Fix a reproduced blocker, then recheck the affected path; otherwise keep the accepted build frozen.

## Scope and next action

No additional Isaac parity, new enemy families, boss redesign, controller port, broad performance rewrite or unrelated asset cleanup is part of this proposal. Production gameplay, personal saves and accepted marketing masters remain protected.

**Next: complete the checklist above on the booth PC, then freeze the final packages.** GDS01/GDS02 have the native implementation and prior scoped checks; the density/naming/platform checks pass and are recorded separately. GDS03 has Linux and Windows packages; booth hardware acceptance remains pending. GDS04 remains unfinished. The preceding demo checkpoint is `a30d4018`; the user requested the idle/manual trailer checkpoint on 10 December. No push or publication is selected.
