# Model batch08: pots, TNT crates and powder barrels

The user selected continuation of visual replacement in batches on 2026-11-23 ("ok, so lets go, do it again in the batches...") and then accepted the recommended **1A / 2A / 3A** ("Yes, lets gho!"). All three are integrated in the main game; see [implementation and verification](integration/README.md). The subsequent "wwNice next batch!" records scoped human acceptance of that handoff in [human-acceptance.json](human-acceptance.json). The checkpoint commit remains pending. Optimization stays deferred. Candidate evidence below is retained as the selection record.

![Batch08 actual pack candidates](candidates/candidates.png)

| # | Existing prop | A — recommended | B — alternative |
| --- | --- | --- | --- |
| 1 | Breakable pots (`BasementAltRock`) | Frontier clay planter02, without a plant | Town handled camp pot01 |
| 2 | Shootable TNT crates (`SourceTnt`) | Frontier open TNT box with visible sticks | Frontier closed crate02; needs an explosive marking and fuse |
| 3 | Powder barrels (`PowderBarrel`) | Frontier red TNT barrel with its original label | Town single wooden barrel01; needs an explosive marking and fuse |

Recommendation: **1A / 2A / 3A**. These give pottery, shootable crates and explosive barrels distinct silhouettes and visible materials. The B choices are complete original props; the proposed warning markings/fuses are not yet present in their previews. The selected BOGO Bombs collectible also uses a compact TNT-box model with its own passive-item badge; final scene fitting must preserve the distinction between that floating upgrade and a solid TNT prop.

[Pots: front/side](candidates/pots-detail.png) · [TNT: front/side](candidates/tnt-detail.png) · [Barrels: front/side](candidates/barrels-detail.png).

## Integration after selection

1. Fit the three selected meshes to the existing prop bounds and ground anchors, using the ordinary scene lighting, shadows and occlusion paths. Keep player/projectile collision, source placement, navigation and the accepted 165% preset unchanged. These previews use normalized comparison sizes; final gameplay sizing is still pending.
2. Preserve pots' demolition-only behavior and rewards; source TNT's four damage states and delayed detonation; powder-barrel health/fuse/blast behavior. Add readable damage/fuse cues and low nonblocking destroyed remnants without changing the underlying timing, drops or saved state. Reuse accepted controls; no new tuning fields are required for a presentation-only replacement.
3. Verify the existing destructible checks and actual Game/Renderer paths, including demolition, chains, destroyed-state revisit and same-build resume. Offer one short combined main-game visual check, then record scoped acceptance and commit when requested.

The existing first-floor sacrifice arrangement contains source pots/TNT. Powder barrels use a separate legacy/custom producer, so a combined direct review may need a clearly labelled barrel fixture rather than claiming it is part of the recorded sacrifice room. This visual batch does not expand native source content or change which props a normal floor selects.

## Evidence and reproduction

The final six candidates are complete original prefab meshes/materials/UVs from `assets/frontier/town.glb` and `assets/town/town.glb`, exported with their retained prefab instance transforms. No generated raster art is used. `candidates/static-provenance.json` records all nine inspected exports, source hashes, original parts and output hashes; `choices.json` identifies the final six. The C++ preview uses the game loader, font and lighting, checks finite uniform fitting and grounding, and renders front/side views for each final choice. The combined sheet was visually inspected. This is a candidate/code/file check, not gameplay collision or human acceptance.

Inspection ruled out Frontier PlantPot01/04 with their cacti, the wooden PlantPot03 tub for the recommended clay choice, and Town Barrel02's multi-barrel cluster. Frontier PlantPot02 and Town Barrel01 provide the intended single objects. The retained inspection sheet documents that source names alone were insufficient.

```sh
/tmp/deathward-blender/blender --background --threads 2 --python-exit-code 1 --python docs/reports/first-floor-model-batch-08/candidates/export.py
python3 docs/reports/first-floor-model-batch-08/candidates/inspect.py
python3 docs/reports/first-floor-model-batch-08/candidates/run.py
```

Candidate GLBs and the temporary preview executables live under `/tmp/deathward-model-batch-08*` and can be regenerated from these recipes and the retained source packs. They are not production assets. At the candidate checkpoint, the production renderer, model mappings, Simulation header, executable, both pack libraries and accepted preset hashes were unchanged; see `candidates/verification.json`. No gameplay save was touched by that preview. The subsequent selected production changes are documented in the integration report.

**Next:** [batch09 loose health/money/dynamite visual choices](../first-floor-model-batch-09/README.md), selected by the user's continuation. Batch08 is included in this checkpoint. Other procedural pickup/prop/hazard families, broader model coverage and full first-floor parity remain unfinished. Optimization remains deferred.
