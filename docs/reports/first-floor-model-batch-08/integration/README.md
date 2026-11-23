# Batch08 A/A/A in the main game

The user accepted the recommended **1A / 2A / 3A** choices ("Yes, lets gho!"). The selected clay planter, open TNT box and red explosive barrel now replace the existing pot, source-TNT and powder-barrel bodies in the normal renderer. The selection is recorded separately in [selection.json](../selection.json). The user subsequently accepted the integrated handoff ("wwNice next batch!"); see [scoped human acceptance](../human-acceptance.json). The checkpoint commit remains pending.

![Combined main-game review](entry.png)

The shared `BreakableModels` loader supplies intact and broken meshes for each family through the normal lit, shadow and faded-occluder passes. Source prefab faces, UVs and materials remain in the intact assets. Runtime fitting scales the axes into the existing collision boxes, rather than enlarging the collider to fit the source art. Destroyed props use four separated sections cut from copies of the original mesh, fitted to a low footprint with a maximum body height of 0.12. Existing loading fallbacks remain.

The existing source TNT damage-state marks and fuse cue remain. The powder barrel retains its fuse and warning ring; its pack texture supplies a readable TNT label. Pot demolition rules, drop selection, projectile impacts, explosion damage/radius/timing, collision, navigation and save state are unchanged. No Simulation/world-mechanics implementation or balance preset is edited. There is no new tuning field or schema for this presentation change.

## Short interactive check

The main game opens seed2 in the entrance room at normal health and the unchanged 165% preset. This CLI review adds **three labelled test props**; normal generation does not receive them. Existing source pots/TNT and ordinary powder-barrel producers use the same new model mapping.

1. Resume and walk around the clay pot, TNT box and red barrel. They should sit on the ground and block movement.
2. Shoot the TNT box and barrel, then stay clear of their explosions. Use **B** to place ordinary inventory dynamite beside the clay pot and retreat.
3. Walk through the destroyed remnants. Retry restores all three props. Closing/reopening the prepared campaign resumes the same state paused; **Apply map changes** ends the test fixture while retaining the player/build, and retry recreates it.

The review starts with the usual three full hearts, three dynamite, no owned items or money, and no invulnerability. Small incompatible rooms omit the whole fixture instead of blocking resizing. The actual source sacrifice room remains separately accessible with `--review-sacrifice`; its four pots and TNT box also render through the new models.

```sh
build/deathward --expedition --seed 2 --review-breakable-models --mute --save /home/kambo/.local/share/deathward/reviews/first-floor-model-batch-08/campaign.save
```

This command uses the prepared campaign's complete saved preset. The original user export and prior campaigns are untouched. The previous executable is preserved outside the repository; see `previous-build.json`. Cross-build save migration remains outside this delivery.

## Verification

- Native game builds; all six GLBs are staged with matching hashes. Six corresponding web-preload entries are included, but a browser build has not been run.
- Four existing suites pass: `sacrifice_destructibles_delivery`, `sacrifice_spikes_delivery`, `player_dynamite`, and `yellow_plate_delivery`.
- The actual Game/Renderer harness loads all six meshes, checks unchanged collision-footprint containment and low grounded remnants, and preserves the complete serialized gameplay/RNG/preset state across drawing. Rendered and undrawn simulations agree after 120 steps.
- Actual player shots damage and detonate TNT/barrels. Ordinary inventory dynamite destroys the three prop families; destroyed collision clears. Revisit, exact same-build resume, retry and unrestricted staged map Apply pass.
- The separate-process resume check preserves all three destroyed props and the pending map edit. Its first harness attempt reused the campaign after the later retry/Apply tests had legitimately overwritten that checkpoint; the corrected harness copies the destruction snapshot before those tests. No gameplay save fix was needed.
- Generated review rooms at 75%, 100% and 150% sizes admit the fixture. The natural seed2 sacrifice arrangement still has four pots and one TNT box, using the same renderer without test-prop insertion.
- The combined scene and intact/broken detail captures were inspected. Original source-pack, Simulation-header and accepted-preset hashes remain unchanged.

Reproduction uses the retained `game-review.cpp` / `run-review.py`, `scripts/export_breakable_models.py` and `assets/props/breakable-models/manifest.json`. Source hashes, output hashes, original parts and the debris adaptation are recorded. Candidate GLBs in `/tmp` are not required to rebuild production assets.

**Unfinished:** checkpoint commit; other procedural pickup/prop/hazard families; browser coverage and broader first-floor parity. Optimization remains deferred. The user selected [batch09 loose hearts, coins and dynamite](../../first-floor-model-batch-09/README.md) next; its visual choices and integration remain separate.
