# First-floor owned-asset model replacement

The user selected replacing the temporary Isaac-like models with models from the owned asset pack. The accepted gameplay checkpoint is already committed as `4bf3bce4`. This is a presentation delivery; further parity mechanics are not being resumed.

## First batch accepted

| Existing actor | Shipped Polyperfect asset | Visual distinction |
| --- | --- | --- |
| Ordinary Spider 85.0.0 | `assets/animals/spider_red.glb` | Red ground spider, Idle/Walk blend follows existing motion |
| Ordinary Attack Fly 18.0.0 | `assets/animals/honeybee.glb` | Slender honeybee, animated flight |
| Ordinary Pooter 14.0.0 | `assets/animals/bumblebee.glb` | Rounder yellow/black bumblebee, animated flight |
| Ordinary Full Fly 249.0.0 | `assets/animals/bumblebee.glb` | Broader silhouette and rust-red material tint |

These are the existing textured, rigged assets documented in [the animal pack](../../../assets/animals/README.md). No generated images, new downloaded assets or replacement gameplay actors are involved. The mappings live in [EnemyModels.hpp](../../../src/render/EnemyModels.hpp); the same skins apply wherever those exact identities spawn, including offspring. Other variants/identities keep their existing visuals.

The normal main-game renderer now draws these meshes in its lit, shadow and occlusion passes. Existing warning indicators, status/champion glyphs and collision geometry remain. Damage flashes are per draw and cannot stain another instance of the shared mesh. Pooter retains the existing windup indicator; the pack's Attack clip is not yet synchronized to its firing event. Actor animation time preserves pause, inactive-room and Freeze behavior. Visual scale follows existing radius/champion/shrink values without writing to them. Missing assets retain the procedural fallback.

No balance/schema/save-format or input changes. All 78 accepted preset fields, including 165% default zoom, remain identical. No new user tunable was added. Authored skin choices are renderer data, not source parity values.

## Verification

- Main game and post-process test build passed.
- Actual Game/Renderer: seed 207, source 414, displayed room 4. All eight Pooters and twelve Attack Flies use owned meshes.
- Full serialized expedition/configuration state is identical before/after rendering, both at entry and after 90 simulation ticks.
- Four real factory-created actor identities: bounded animated geometry, ground contact, exact frozen pose, shrink and hidden/dead visibility passed.
- Image comparisons verify visible damage flash, no shared-material leakage and outlines around occluded animated meshes.
- Existing post-process regression passed, including primitive outlines, grading, fog, resize and resource reload.
- Same-build live save/resume preserves the encounter and accepted preset.
- Focused Spider/Pooter/Full Fly gameplay regressions are recorded in `regression-tests.log`.

Run the graphics/integration checks with `python3 docs/reports/first-floor-asset-models/run-review.py`. [Natural room](natural-mixed-room.png) and [four-model inspection](models-and-collision.png) are captured from the actual C++ renderer. The latter is a labelled presentation fixture; its red circles show unchanged gameplay radii and are not added to ordinary gameplay. The screenshots were inspected for floor contact, silhouettes and shadows. The user subsequently accepted this scoped visual delivery; this does not establish a performance budget or acceptance of the remaining roster.

## Interactive check

The review uses the ordinary generated encounter, normal three-heart health and the accepted preset. The prepared save opens paused; resume, move/shoot/dodge and check that the two insect silhouettes remain distinguishable. Retry returns directly to the same generated room.

```sh
./build/deathward --expedition --seed 207 --review-source-room 414 --mute --save /home/kambo/.local/share/deathward/reviews/first-floor-asset-models/campaign.save
```

The prior accepted executable and save are preserved under `/home/kambo/.local/share/deathward/reviews/first-floor-d14a37/accepted-build/`, with hashes in `preservation.json`. Cross-build save migration remains unfinished; the new review uses a separate save.

## Remaining work

1. First-batch scoped human acceptance is recorded in `human-acceptance.json`; broader visual/performance acceptance remains open.
2. Gaper/Frowning Gaper: choose and integrate distinguishable Western pack characters, including readable activation/movement poses. The original Western `Characters.fbx` libraries were found in `/mnt/c/Users/bohus/My project/Assets/`.
3. Round Worm: choose a suitable asset/pose that preserves its emergence and shot telegraph. The pack's long straight snake is not a drop-in upright burrower.
4. Duke/Monstro and other reachable enemy identities: choose appropriate boss/actor silhouettes, preserve all their attack/phase cues, then review in the main game.
5. Inventory any remaining temporary props/pickups separately; existing asset-backed chests, keys, shop cart, donation machines, campfire and mine portal already use the established rendering path.

Only the first four identities above have been replaced. Full visual conversion, broader actor/variant coverage, performance acceptance and the remaining first-floor parity ledger are unfinished.
