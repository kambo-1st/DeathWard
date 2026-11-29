# Selected story and hub props

Batch15 A/A/A uses four unchanged candidate exports: `survey-case.glb`, `story-map.glb`, `evidence-revolver.glb` and `mission-board.glb`. See [the source manifest](story-props.manifest.json) for complete owned Town prefab assemblies, face counts, source hashes, UV/material provenance and fitted bounds. Suitcase02 was not selected and is not staged.

The suitcase and curled map are assembled in `StoryPropModels::survey`; the map rests at the case's top bound. Story evidence uses the same map at65% scale. Dry Creek adds the owned revolver at80% scale on the ground beside it. Railway Cutting retains four authored spent-shell cylinders; Survey Camp and Split Rock retain their authored survey markings, now beside the map. These small cues are explicit authored exceptions, not claimed pack meshes.

The board uses the original complete message-board model and its existing notice textures. An instance of the already accepted owned fence post mounts the intact board45cm above the unchanged hub mission marker; this makes its support explicit on uneven rock/step sites. The post is fitted to1.25m tall with a0.24m widest footprint and overlaps the rear of the board. The marker Y comes from the navigation terrain. The marker's picking box, interaction distance, mission/quest gating and existing walkability remain unchanged. Both town lighting and shadow passes draw it; the case and evidence use the corresponding expedition passes. Load failures retain the old procedural presentation.

Rebuild from the repository root:

```sh
/tmp/deathward-blender/blender --background --threads 2 --python-exit-code 1 \
  --python docs/reports/model-batch-15/candidates/export.py
python3 docs/reports/model-batch-15/integration/stage-assets.py
cmake --build build --target deathward -j 3
```

Native staging uses the existing scene-model directory copy. Browser preload entries include all four meshes; browser execution has not been verified in this batch.
