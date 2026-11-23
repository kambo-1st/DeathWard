# Batch09 — loose hearts, coins and dynamite

Selected by `a/a/a` on 2026-11-23. Main-game integration is enabled and the user accepted the combined visual handoff ("NIce awesome"). See [scoped acceptance](../human-acceptance.json). Included in the requested batches08–09 checkpoint. Batch08 is included in the same checkpoint.

- Full/half red hearts use the explicitly authored faceted meshes. Double hearts retain two full bodies; other health types retain their existing colours and collection rules. These hearts are the selected authored-art exception, not claimed pack assets.
- Money uses the complete owned Town poker-token geometry with gold/silver palettes and raised 1/5/10 values. Legacy money piles retain their existing bounded stack presentation and actual payout.
- Ordinary dynamite uses one complete72-face component from the Frontier TNT box plus an authored fuse. Single/double pickups, shop pickup actors, legacy chest supplies and placed/thrown player charges share the model. Fuse sparks, blast rings and gameplay are unchanged. Enemy/boss/supplied-bomb variants remain outside this selected ordinary-charge scope.

`src/render/PickupModels.hpp` produces immutable model instances for ordinary lighting and shadows. Existing primitive bodies remain load-failure fallbacks. Rendering reads the existing appearance, collection and flight clocks; it does not change collision, healing, currency, inventory, damage, fuse or RNG. No new tunable or save schema is needed. The original source packs and all78 accepted preset fields, including165% zoom, are retained.

Source meshes and provenance are in `assets/props/pickup-models/manifest.json`; `scripts/export_pickup_models.py` rebuilds all six assets with Blender. The source TNT component's geometry/UV/material signature is checked before normalization. Coins deliberately replace the poker-chip materials and add numerals. Native staging and web preload lists include the six assets; a browser build is not claimed.

## Interactive check

The dedicated main-game flag is `--review-pickup-models`. Seed2's entrance contains seven labelled actors: full/half hearts, penny/nickel/dime and single/double dynamite. The review has a clearly labelled3/6 test injury so both red hearts can be collected immediately. Ordinary expedition starting health remains6/6; there are no item, money, ammo or immunity grants. Other rooms remain playable.

1. Resume the paused review and walk over the pickups. Hearts heal2+1 half-units; coins pay1+5+10; dynamite adds1+2.
2. Press **B** to place ordinary dynamite, then step away. Check the new stick/fuse appearance.
3. Retry resets the review. Apply map changes stays available and ends the supplied fixture while retaining health/build/settings.

Current handoff save: `/home/kambo/.local/share/deathward/reviews/first-floor-model-batch-09/campaign.save`. The previous accepted executable is preserved in its `previous-build` directory; older review saves are untouched. The new handoff is prepared with the unchanged complete preset, then resumed paused. Cross-build live-save migration remains unfinished.

## Verification

- Native game build and focused regression results are retained in `build.log`, `test-build.log` and `ctest.log`. The initial six old executables rejected the newer `boss_duke` mechanics command; the selected test binaries were rebuilt against the current core. No gameplay correction was made for that stale-binary failure. Eight suites then passed; the older heart test incorrectly required no shared award record while trinket rewards remained enabled. Its assertion now verifies the retained disabled outcome cannot reroll/pay, and separately retains the all-disabled case. That suite passes in `heart-test-rerun.log`: nine passing focused suites in total.
- `game-review.cpp` links the actual Game/Renderer and checks all six meshes,120 rendered/undrawn simulation steps with exact serialized-state equality, actual walking/contact acquisition, exact once-only amounts, normal starting health, placed/thrown charge explosions, source appearance/drop, six typed-heart palettes, legacy chest bomb and generated shop rendering.
- The same harness checks75/100/150% room sizes, revisit, same-build resume, retry and unrestricted staged Apply. The collected checkpoint is copied before later retry/Apply writes, and separately reopened by a fresh process.
- Visual inspection caught a sideways coin numeral; the final transform keeps it upright and retains approximately the previous0.5-unit coin diameter. Existing collision radii were not changed.
- `verification.json` records the final results, source/preset hashes and staged assets. Screenshots include `entry.png`, `detail-0.png` through `detail-5.png`, collection, fuse/flight and restored state.

Reproduce the actual-game checks after building with `python3 docs/reports/first-floor-model-batch-09/integration/run-review.py`; the collected save path is written to `review-save-path.txt`. Pass `--resume <path>` for the separate-process check. `--prepare <new-save>` creates the paused interactive review without overwriting an existing save.

## Still unfinished

further procedural families (pills/card, poop/remnants, rocks, floor hazards and other unaudited visuals); broader gameplay/native-parity and cross-build save gaps. Optimization remains deferred. Next proposed visual selection: pills, the Temperance card and poop/remnants, with candidates shown before integration. This batch does not expand supported content or certify a fully asset-only game.
