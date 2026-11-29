# Roughshod — faster scene cut

Exactly30 seconds, with28 shots instead of17. Live shots last roughly0.9–1.4 seconds. Train/railway workers, the merchant wagon and the settler camp replace fort gate/courtyard views. The three scene inserts last about one second each; the remaining footage retains real combat, pickup and dodge actions at original game speed. The title card lasts2.70 seconds.

- `roughshod-30s-scenes.mp4`: review movie,1080p/30fps.
- `roughshod-scene-edit.blend`: editable timeline with separate music/effects stems.
- `edit.json`: all source paths, trims, crops and audio settings.
- `scenes.json`: train/camp camera staging and ordinary walking destinations.
- `make_edit.py`: reproducible2–3beat sequence with24 actual action anchors and21 matching sound cues.

The new train/camp footage uses the existing capture-only tool from `trailer/fort-cut`: original HubWorld/navigation/actors, morning lighting, no HUD/helpers. The merchant and combat takes are reused unchanged. Production game, scene assets and user settings are preserved. The sources remain in `artifacts/trailer-scene-cut/`, `artifacts/trailer-fort-cut/` and `artifacts/trailer-sync-cut/`; keep these with the relative-link Blender project.

Rebuild from repository root:

```sh
python3 trailer/fort-cut/build_capture.py
python3 trailer/scene-cut/capture.py train
python3 trailer/scene-cut/capture.py camp
python3 trailer/scene-cut/make_edit.py
python3 trailer/scene-cut/render.py
/tmp/deathward-blender/blender --background --python trailer/scene-cut/build_timeline.py
python3 trailer/scene-cut/verify.py
python3 trailer/scene-cut/review_frames.py
```

Blender tracks2/3 contain editable music/effects; track4 is the muted mastered reference. The JSON renderer remains the reference for audio mastering. Earlier movies remain intact. Human pacing, appearance and listening review remains pending.
