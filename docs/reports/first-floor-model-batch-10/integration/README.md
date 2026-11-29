# Batch10 — selected flask and Temperance integration

The user selected **A / A / keep existing** on 2026-11-24. Ordinary pill pickups now use the complete owned Town Bottle06 with colour labels; Temperance uses the complete owned Card02 body with the selected pale two-cup face. **Existing poop, health-dependent damage presentation and destroyed crumbs are retained exactly.** Neither poop candidate is enabled.

Fourteen runtime meshes cover all thirteen saved pill colours and Temperance. Two-sided labels preserve the original solid, split and spotted identities; they do not reveal the shuffled effect. Both card faces use XIV and TEMPERANCE in the game font. Pack bodies, authored additions, original hashes and editable export recipes are recorded in [the asset manifest](../../../../assets/props/medicine-models/manifest.json) and [export script](../../../../scripts/export_medicine_models.py).

These models use shared main-game scene lighting and shadow passes across room drops, the Coin Purse producer, swapped/dropped items and shop card stock. Existing primitives remain load-failure fallbacks. The saved actor drives birth/collection movement and shrink/fade. Contact bounds, unknown/identified state, held slot, use/drop input edges, effects, prices and Temperance's existing blood-machine outcome are unchanged. No Simulation or gameplay source was edited. The full accepted 165% preset, universal dodge and eight-direction controls remain.

![All thirteen pill colours and Temperance](all-colours.png)

## Interactive main-game check

The game was launched paused at **seed2 / displayed room1**, with three labelled test flasks (colours2,5,10) and Temperance. Normal health is6/6, with the ordinary starting three dynamite, no extra money, no pre-owned effects and no invulnerability. All pills start unidentified. This supplied entrance-room fixture is explicitly CLI-only; ordinary runs only receive the visual replacement.

1. Resume and walk over a flask. It enters the held slot without applying or revealing its effect.
2. **F** uses the held pill/card; **H** drops it. Walking over another pickup swaps it. Leave a dropped item and return to collect it again.
3. Use Temperance to create its existing blood machine. Retry restores the fresh review. Staged map Apply remains unrestricted and ends the supplied fixture.

```sh
build/deathward --expedition --seed 2 --review-medicine-models --mute --save /home/kambo/.local/share/deathward/reviews/first-floor-model-batch-10/campaign.save
```

The fresh review save contains the complete accepted preset. Existing campaigns were not overwritten. The prior executable is preserved at `/home/kambo/.local/share/deathward/reviews/first-floor-model-batch-10/previous-build/deathward-before-batch10`; old live saves remain tied to their original build. The current launch command, process and binary hash are in [interactive-launch.json](interactive-launch.json).

![Main-game entrance](entry.png)

## Verification

- Native game and both relevant test targets rebuilt successfully. `coin_purse_pill_delivery` and `temperance_delivery` pass (2/2).
- The actual Game/Renderer harness loads all14 meshes and checks their fitted bounds; the lit colour sheet was inspected. All13 identities are collected by actual walking and used through existing input, retaining hidden effects until use and preventing repeat consumption.
- 120 steps of rendered/undrawn full serialization match exactly. Drawing does not mutate settings, gameplay or RNG.
- Actual swapping, drop contact blocking, leave/re-enter collection and one-card/one-machine creation pass. The ordinary Purse producer creates four pills; birth/drop and inactive-room clocks pass. Natural seed6 shop stock charges its actual card price once.
- Exact same-build save/reopen and a separate-process held/identified-pill, used-machine and staged-map resume pass. Retry resets the fixture; Apply retains player health and removes supplied fixture actors. Size0.75/1/1.5 reviews render successfully.
- All14 runtime/staged asset hashes match the manifest. Original pack GLBs/manifests, the complete accepted preset, Simulation header, dung constants, BreakableModels and PickupModels are unchanged. The entire `breakableModel` function, including intact/damaged/broken dung, is byte-identical to checkpoint4046e367. The preserved previous binary matches its candidate-era hash.

Reproduction: `python3 docs/reports/first-floor-model-batch-10/integration/run-review.py`; the executable also supports `--resume <checkpoint>` and `--prepare <new-save>` (refuses overwrite). Run `verify-inputs.py` for the source, staging and evidence checks. See [verification.json](verification.json), [game-review.log](game-review.log), [fresh-process log](game-review-resume.log), [CTests](ctest.log) and [build log](build.log).

**Human appearance accepted, 2026-11-29:** after the interactive rerun, the user confirmed "nice I love ti!". See [the scoped acceptance record](../human-acceptance.json). This records appearance approval, not exhaustive mechanics or full native parity acceptance.

**Checkpoint:** this accepted batch is included in the user-requested commit. Other unselected procedural families, browser coverage, full native first-floor parity and cross-build save migration remain open. Optimization remains deferred. Retaining the existing poop is a completed user choice, not a pending replacement.
