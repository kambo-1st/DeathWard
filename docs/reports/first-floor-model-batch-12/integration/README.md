# Batch12 A/A/A integrated

2026-11-29. The selected **current web / cut-stump pedestal / TNT bundles** are enabled in the main game. Developer checks pass. The user accepted the combined handoff ("Nice it works! commit and contionue"); [scoped human acceptance](../human-acceptance.json) is included in the requested checkpoint.

![Main-game handoff](entry.png)

The native review opens paused in seed2, displayed room8, **The Sun Reliquary**, at normal6/6 health, three inventory dynamite and the complete accepted165% preset. Its pedestal/reward are naturally generated. Two labelled unlit carry/throw bombs are supplied only by `--review-scene-models`; they are not added to ordinary room generation. The fixture uses the existing supplier factory for valid actor IDs/rules, then removes the two temporary supplier actors. It advances one ordinary setup tick; no supplier remains in the reviewed room.

Unpause, walk to the stump to collect its normal reward, then walk over a labelled bundle. **Picking it up lights its normal fuse. Fire to throw it, or use Place to put it down, then move away.** Retry restores the review and normal health after death. Apply map changes ends the supplied fixture and preserves the player/build; resize is not blocked. Existing webs remain in the natural sacrifice room; their renderer block is byte-identical to the accepted checkpoint.

```sh
build/deathward --expedition --seed 2 --review-scene-models --mute --save /home/kambo/.local/share/deathward/reviews/first-floor-model-batch-12/campaign.save
```

This path has a prepared paused campaign with the full user preset. The original campaign and exports are untouched. [Launch record](interactive-launch.json) records the exact argv/process/binary. [Previous executable](previous-build.json) remains preserved separately; cross-build save migration is not claimed.

## Implementation

Six runtime meshes are exported by [the standalone recipe](../../../../scripts/export_pedestal_bomb_models.py): the complete74-face owned Frontier stump, and five TNT bundles made from three complete72-face owned components each. Bindings, fuse, payload paint, Sad marks and Brimstone cross are explicitly authored adaptations. Hot's flame stays in the runtime effect path. Original packs and accepted ordinary single TNT model remain unchanged.

`PedestalModel` preserves existing reward visibility, ground height and spent-body rules. The stump fits inside the unchanged radius1/height.7 octagonal collider. The existing item hover/collection geometry and rewards are retained.

`BombModels` feeds the same immutable instances to lighting and shadow passes and supplies matching transformed fuse endpoints. Ordinary, red Super Troll, Hot, Sad and low crossed Brimstone bodies retain their existing identity cues. Boss charges retain their saved yaw/secondary scaling and red palette. Supplied bombs retain pickup/carried/thrown states and the above-hat carried offset. The existing .18 ordinary/.30 bag-bomb ground offsets place resting bodies on the floor. Supplied ordnance from inactive rooms is no longer drawn into the current room. No simulation, fuse, flight, blast, inventory or source actor rule changes.

Detonated Hot fire, Brimstone beams and delayed blast-marker warnings stay in their existing effect paths; they emit no physical bundle. Ordinary player/loose pickup dynamite keeps its accepted batch09 model. Load-failure primitive bodies remain fallbacks. Native staging and the browser asset list include all six meshes; browser execution is not tested.

## Evidence

- [Native build](build-final.log) passes. [Initial focused suites](ctest.log) pass supplied bombs, enemy payloads, bag bombs and Screw rewards. Treasure's27 generated collection cases and16-direction movement/dodge/click/collision checks passed before an outdated hardcoded catalog hash failed. [Unchanged-input evidence](stale-treasure-fixture.json) confirms this assertion also mismatches `c5b615a5`'s catalog (`fd4d1164aa46305e`, versus the old `6e7b8382ade04b60`). The test now checks supported migration into the current catalog and keeps unrelated-content rejection. [Treasure retest](treasure-retest.log) passes. No game rules were changed to resolve it.
- [Actual Game/Renderer harness](game-review.cpp), [run log](game-review.log): six loaded meshes, fitted bounds and spark endpoints; natural treasure collection/solid empty pedestal; automatic walking pickup; actual fire/Place inputs; unchanged carried fuse and inventory; exactly one supplied detonation and disappearance; room revisit; five physical enemy styles plus boss charge; effect-only exclusions;240 total rendered/undrawn steps with exact full state equality;75/100/150% room sizes; retry and unrestricted staged Apply.
- [Fresh-process resume](game-review-resume.log) exactly restores the carried fuse, collected pedestal, complete run state and pending map edit. [Prepared handoff](game-review-prepare.log) restores the fresh paused review with normal health and all78 preset fields unchanged.
- [Verification](verification.json) checks all six source/staged mesh hashes, complete retained bodies,94 unchanged gameplay/source/preset inputs, the previous executable and unchanged web rendering. No performance optimization or new parity mechanic is included.

Views: [collected stump](pedestal-collected.png), [carried](carried.png), [flight](thrown.png), [after detonation](detonated.png), [retained natural web](retained-web.png), [small](small.png), [large](large.png). [Payload coverage](payloads.png) deliberately uses a test-only Loki owner to exercise existing bomb factories; this is not the human handoff or a new opening-floor encounter. Its effect-lifecycle fixture also remains separate from ordinary generation.

Reproduce the exporter with Blender, build the native target, then run `python3 docs/reports/first-floor-model-batch-12/integration/run-review.py`. The harness's `--prepare <new-save>` creates a fresh review, while `--resume <saved-checkpoint>` verifies the exact state recorded by the normal harness. `verify-inputs.py` checks retained inputs/staging after the recorded tests.

Next: requested checkpoint, then audit the remaining visual scope. Other unselected visual paths (including cache walls/gates and unaudited actors/effects), full native first-floor parity, broader browser coverage and cross-build saves remain unfinished. Optimization stays deferred.
