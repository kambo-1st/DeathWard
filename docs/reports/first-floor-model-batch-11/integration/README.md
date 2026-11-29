# Batch11 — A/A/A integrated in the main game

The user selected **A/A/A** on2026-11-29: the angular Town rock, assembled iron spike bed and yellow corrugated pressure plate. Seven runtime meshes now cover normal/gold-marked rocks, low rock debris, raised/spent spikes and raised/depressed plates. Existing poop and remnants remain unchanged.

The rock uses all210 original Town body faces, with authored dark crack/gold ore cues projected onto its actual surfaces. Debris retains the74-face owned small-rock group. Spike beds use the owned corrugated panel and complete board components plus the documented trimmed/capped fence-tip adaptation. Plates retain the owned corrugated panel with authored paint/base/fittings. The [standalone editable export](../../../../scripts/export_hazard_models.py) reads the unchanged original packs directly; [the manifest](../../../../assets/props/hazard-models/manifest.json) records source/output hashes and adaptations. No temporary candidate file is needed to regenerate production assets.

![Production meshes](models.png)

## Behavior preserved

`BreakableModels` now handles `CrackedRock` and `OreSeam`, including the existing dark/gold distinction. Bodies fit inside each actor's existing collision bounds; destroyed rocks use low, nonblocking debris. Existing pots, TNT and barrels keep their mappings. Rock shadows, lighting and faded player occlusion use the shared mesh passes. Procedural bodies remain asset-load fallbacks.

`FloorHazardModels` reads the existing sacrifice/plate state without modifying it. Spike geometry retracts when disabled or after the currently available two offerings; the contact test, payment, reward and saved state remain unchanged. Plates retain absent/idle/pressed distinctions and the footprint derived from `secretCellSize`; pressed surfaces remain visible, lower and dimmer. Existing web presentation stays untouched. Hazard meshes join the main-game lighting and shadow passes.

No gameplay source, input handling, Game setup, room generation, health cost, rewards, bomb rules or source outcomes changed. The full165% preset, speed/shooting values, universal dodge and eight-direction controls remain unchanged. This is visual integration, not new native parity.

## Interactive review

The existing **`--review-sacrifice --seed 2`** opens the naturally generated **displayed room5**, with all three selected families. It starts paused at normal6/6 health and three ordinary dynamite, with the complete165% preset. No supplied actors, extra currency, invulnerability or forced outcomes are added.

- **Rock:** bomb it and inspect the low debris; the cleared space remains walkable.
- **Yellow plate:** go around the central spikes to reach it. Clear nearby pots if needed, then walk onto the plate. This seed produces one existing donation machine; it must not repeat.
- **Spikes:** each of the first two offerings costs one full heart. After the second, the tips retract. Retry restores the natural room and starting health/resources.

```sh
build/deathward --expedition --seed 2 --review-sacrifice --mute --save /home/kambo/.local/share/deathward/reviews/first-floor-model-batch-11/campaign.save
```

![Natural room before use](entry.png)

The fresh save was prepared and the interactive executable launched; [launch details](interactive-launch.json) record its command, PID and hash. Existing campaigns and the earlier batch10 review were left intact. The prior executable is preserved at `/home/kambo/.local/share/deathward/reviews/first-floor-model-batch-11/previous-build/deathward-before-batch11`; see [previous-build.json](previous-build.json). Old live saves remain tied to their original build.

## Verification

- Native game and relevant test targets rebuilt. All five focused suites pass: `heart_rock_room`, `combat_rock_room`, `yellow_plate_delivery`, `sacrifice_destructibles_delivery`, `sacrifice_spikes_delivery`.
- Actual Game/Renderer: all seven meshes load; source rock bodies/debris fit unchanged colliders, hazard footprints follow existing geometry, and raised/spent heights remain bounded. Production close-ups and natural-room screenshots were inspected.
- 120 rendered/undrawn simulation steps have identical complete serialized gameplay, settings and RNG state. Individual draws also leave state unchanged.
- Ordinary shots leave the source rock intact; real starting-inventory dynamite destroys it and opens movement collision. Actual walking triggers the plate once, retaining the natural donation-machine result. Both real spike payments cost two half-hearts; the spent state does not charge again.
- Exact midpress and used-state save/reopen pass. A separate process restores exact destroyed-rock/spent-spike/spent-plate state, remaining health, rewards and staged map edits. Revisit, Retry and unrestricted staged Apply pass.
- Natural seed2 reviews at75%,100% and150% room scales load and render fitted rock/hazard geometry. Complete baseline preset equality passes at100%; the size probes change only their explicit room-size field.
- Seven output/staged hashes match. Original source packs/manifests, gameplay/room-generation files, Game setup, full accepted preset and the entire dung render block are unchanged. The preserved executable hash matches the pre-integration binary.

The first combined harness route crossed the central spikes while walking to the plate, spending one offering before its intended spike check. The harness now uses a safe waypoint around the existing trigger, as the human instructions specify. No production mechanics were changed. [Initial failure](initial-review-failure.log) is retained alongside the final passing log; it is not an open gameplay regression.

Evidence: [verification.json](verification.json), [five suites](ctest.log), [Game/Renderer](game-review.log), [fresh-process resume](game-review-resume.log), [handoff preparation](game-review-prepare.log), [build](build.log). The screenshot HUD FPS comes from intermittent scripted draws and is not a performance measurement.

Reproduce with `python3 docs/reports/first-floor-model-batch-11/integration/run-review.py`. The resulting executable supports `--resume <checkpoint>` and `--prepare <new-save>`; preparation refuses existing files. `verify-inputs.py` checks retained files, source/staged assets, the prior executable and completed evidence.

**Human appearance accepted,2026-11-29:** the user confirmed "coool, commit!" after the combined main-game handoff. [The acceptance record](../human-acceptance.json) is scoped to that visual review and does not claim exhaustive mechanics or full native parity. This accepted batch and its retained verification are included in the requested checkpoint. Other unselected visuals, browser coverage, full native first-floor parity and cross-build saves remain open. Optimization stays deferred.
