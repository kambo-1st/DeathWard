# Batch13: lock markers and lantern supports

Accepted batch12 is committed as `de811ab6`. The user selected the recommended1A/2A: retain the current lock marker and use the owned wooden lantern support. Integration and review evidence are recorded in [the integration report](integration/README.md). The candidate material below records the earlier comparison stage.

![Front views](candidates/candidates.png)

[Side views](candidates/side.png) show the same choices from another angle.

| Role | A | B | Recommendation |
| --- | --- | --- | --- |
| 1. Locked-door marker | Keep the existing gold cube marker | Fixed owned gold key symbol | A: retain the current cue; B may resemble a collectible key |
| 2. Entrance/exit lantern support | Complete owned wooden fence post | Keep the current plain six-sided post | A |

The key is the existing Synty Generic `SM_Gen_Prop_Key_01` from `assets/pickups/key/key.glb`, rotated vertically and tinted gold. It is explicitly a symbol substitution, not a newly discovered padlock. No literal padlock was found in the retained Town/Frontier manifests or the available Generic source pack. In this preview it is fixed, with no pickup bob or gameplay behavior. The current marker includes a small sphere inside its cube; its visible silhouette is a box.

The fence post is the complete Town `SM_Bld_FencePost_01` prefab, part `part_0137`, with all36 source faces, UVs and material retained. It is fitted to the current maximum0.30 width and2.4 height. Both support previews retain the536-face existing production lantern, fitted at its current height; the lantern is context, not a new replacement. Only the existing entrance/exit supports are proposed.

## Why two rows

The active remaining primitive prop paths are the locked-passage cue and the entrance/exit supports in `src/render/Renderer.cpp`. Supply-cache wall/gate drawing remains as legacy code, but current `prepareBreakables` does not generate those kinds. The surgeon allocation in `src/world/FloorDressing.cpp` begins at floor3. Neither belongs in this opening-floor replacement batch. Removed corridor posts, arrows and supply caches must stay removed.

Poop and web retention were already selected. Bomb warnings, glow, exit rings, beams, HUD and other effects remain functional presentation. This bounded audit does not cover every enemy variant, later floor, story/tutorial path or legacy configuration, and does not establish complete first-floor parity.

## Checks and reproduction

Four choices have eight lit front/side views and candidate bounds/ground checks. The complete post and retained lantern exports match their recorded hashes. All14 recorded production, binary, source and preset inputs remain unchanged by candidate preparation. This snapshot follows the separately requested250% vegetation default change; that setting is not a batch13 art choice. See [verification](candidates/verification.json), [source provenance](candidates/provenance.json) and [input snapshot](candidates/unchanged-inputs.json).

```sh
/tmp/deathward-blender/blender --background --threads 2 --python-exit-code 1 --python docs/reports/first-floor-model-batch-13/candidates/export.py
python3 docs/reports/first-floor-model-batch-13/candidates/run.py
```

Temporary meshes and the preview executable are generated under `/tmp/deathward-model-batch-13*`; editable recipes and preview images are retained here. At this earlier candidate stage no production mapping was enabled. The selected A/A integration now preserves lock rules, endpoint positions, collision, controls and the full165% balance preset; see the integration report above for the canyon lantern-body correction and current review status. Browser, full native parity and cross-build save gaps remain open; optimization remains deferred.
