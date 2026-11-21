# D14a.29 — concealed old-mine portals

Selected by the user's correction on2026-11-21: secret rooms must not be visible from the start; randomly assign an entrance to a non-boss room, reveal it by bombing a particular place, and enter the hidden room through an old-mine portal. This **supersedes D14a.26–28 surface-corridor access**. It is the user's DeathWard design, not a claim of native Isaac connection geometry.

## Current behavior

- Ordinary and super-secret rooms are absent from the normal map. Discovery and visiting do not grant the map-revealing artifact capability. The map retains the surface floor's bounds; an off-map room cannot reveal itself through map scaling or a distant player dot. Inside a hidden room, the map's player marker remains at its surface entrance.
- Hidden rooms occupy separated pockets outside the surface scene's draw range. Their old surface corridors are not carved or rendered. Ordinary room positions and required surface routes remain intact.
- Each allocated hidden room receives a deterministic, seed-random host among ordinary non-boss surface rooms. The exact bomb spot is fitted against finished terrain, pickups, keys, neighbouring entrances and reachable approaches. Both portal ends must fit. Host/spot selection repeats for the same seed/settings.
- Before discovery there is no mine model, frame collider, map icon, cracked-wall hint or hidden-door mouse target. A bomb elsewhere does nothing. An ordinary dynamite blast reaching the selected spot, with the existing line-of-sight rules, reveals the mine.
- Walk into the revealed mine to travel automatically; E is optional. A matching mine provides automatic return. Clicking the entrance remains supported. Both directions preserve discovery, pickups, machines, destroyed props and resident encounters. Escape/return during unfinished combat remains supported. Arrival does not bounce the player back; the camera snaps with its existing framing.
- The model is the existing owned Frontier `SM_Env_Mine_Entrance_01`, extracted from its scene asset library with the original materials and UVs. Two new dark triangles form the recessed entrance. The visible timber uses shared picking/collision geometry; it appears only after discovery. A player standing on newly revealed timber is moved to the safe approach.
- SECRET ACCESS and SUPER-SECRET ACCESS retain their independent, staged **Apply map changes** behavior. Existing live dynamite controls govern the revealing blast. Export/load/remember remain schema71; **all74 resolved fields in the accepted D14a.28 preset are unchanged**. No walking, shooting, dodge, HP, damage or zoom changes are introduced.

## Interactive check

### Cliff-fitting follow-up, 2026-11-21

The user rejected the freestanding entrance. Its old placement required a 2.3m clear radius around the whole model, leaving it detached from the rock. Placement now finds the finished ground/cliff contour, aligns with the local wall, and checks five positions across the doorway before accepting a site. Sharp corners and loose interior cover are rejected. The timber sits across the cliff foot; the approach remains reachable. This uses the retained canyon contour, without carving a visible clue before discovery.

The owned model is uniformly reduced from 3.8m to **2.8m wide** (26.3% smaller), with height2.247m and depth0.688m. Shared frame collision/picking bounds shrink with it. The dark opening sits within the timber just ahead of the rock, avoiding rock showing through the entrance. Both surface and return portals use this fit. Seeded hosts remain unchanged; the fitted bomb positions change.

The three focused suites pass, including ordinary access at75/100/150%, super-secret content/machine witnesses at three sizes, and a new geometric regression that requires rock within45cm behind five points across each frame while retaining a clear approach. The collision check distinguishes natural cliff collision from newly revealed timber. Actual Game/Renderer checks pass for real bomb discovery, rendered mouse entry, return, camera snap, contents/persistence, export/load, Apply and retry. The rendered surface and return entrances were inspected at the retained165% zoom. Evidence is in [`cliff-fit/`](cliff-fit/); the earlier screenshots remain unchanged for comparison.

The user acknowledged this fit ("ok, cool") and selected automatic walk-in travel next. The deferred map artifact, coin beggar and broader special-room/full-floor work below are unchanged.

### Automatic travel follow-up, 2026-11-21

Selected by "do a transition automatically no need for a pressing E". A revealed ready mine now transitions when the player moves inward through its front opening, using ordinary movement. The landing remains outside that threshold. Holding movement through arrival cannot immediately retrigger the same portal; release movement or walk away to re-arm it. Idle proximity, sideways movement and concealed entrances do not activate it. Clicking/explicit interaction remain available, ordinary doors retain their current controls, and the existing room-entry path preserves contents/combat/camera behavior. No preset fields or user balance settings change.

Build and all three focused suites pass. Ordinary mine access at75/100/150% and super-secret access verify walk-in travel, held-input/idle protection, concealed-spot rejection, return, combat escape and retained click commands. The dedicated actual Game/Renderer check uses WASD in both directions without E or a mouse door command, then verifies contents, camera snap, click re-entry, staged settings, export/load, Apply and retry. See [`automatic-travel/`](automatic-travel/) for evidence. Human acceptance of automatic travel remains pending.

The dedicated review starts near the otherwise unmarked super-secret bomb spot in seed159, displayed surface room4. Its destination is hidden room5. This starting position and review instruction are explicit test assistance; ordinary expedition launches provide neither.

1. Press **B**, then move back to avoid the blast.
2. Walk into the mine that appears. Travel is automatic; the room remains absent from the ordinary map.
3. Inside, inspect/use the blood machine, then walk into the return mine. Re-entry preserves its state.
4. Death retry returns to the concealed-entrance review. Apply regenerates the floor, resets discovery and safely returns the player outside while keeping the player/build.

```sh
build/deathward --expedition --seed 159 --review-super-secret-room --mute --balance-preset /home/kambo/.local/share/deathward/reviews/first-floor-d14a29/campaign.save.balance/export.json --save /home/kambo/.local/share/deathward/reviews/first-floor-d14a29/interactive-review/campaign.save
```

Normal launch uses the same preset with `--review-super-secret-room` omitted. The review keeps three full hearts, ordinary dynamite inventory, god mode off and165% zoom. It clears only the approach encounter without rewards.

## Validation

- Main-game build passes. `secret_access_delivery`, `secret_contents_delivery` and `super_secret_delivery` pass. Access checks cover deterministic non-boss assignment, hidden map/capability boundary, no surface connection, no early hint/interaction/collision, wrong-place bombs, real dynamite discovery, timber collision, portal travel/return, no bounce, combat escape/resident persistence and safe Apply.
- Existing secret contents still pass native numeric comparisons and gameplay checks for pits, webs, keeper, coins and revisit persistence at75%,100% and150%. The super-secret suite retains blood payment/payout/destruction/persistence and preset checks across its three size witnesses.
- Actual Game/Renderer checks pass: no mine model before discovery, real dynamite action, correct reveal, actual mouse click into the mine, camera snap, health payment, return interaction, revisit, mouse staging, export/load, Apply, death retry and remembered startup.
- `before.png`, `revealed.png`, `inside.png` and `tuning.png` capture the actual game. See `validation.json` and the saved logs for final results. Both desktop runtime copying and web asset packaging include the mine model; a web build was not run.

## Remaining work

The user accepted the current mine behavior ("nice commit and continue") and requested this checkpoint commit. See `human-acceptance.json`. A concrete **map-revealing artifact is not added**: the visibility boundary is reserved for it, and all ordinary players remain concealed. The optional artifact-selection question is unanswered; the default is to defer that item rather than silently add to a reward pool.

The previous optional hidden-room allocation still needs a compatible spare leaf; this change randomizes its entrance host, not native floor-selection frequency. Incompatible allocation/placement can be omitted without blocking map resizing. Coin beggar6.4.0, complete recorded8.14.20 contents, sacrifice/ultra-secret rooms and coherent full-floor integration remain open. Full native factory/profile/actor/save-resume equivalence and pixel/performance acceptance remain unfinished.
