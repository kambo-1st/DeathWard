# Roughshod — action variety, one boar

This30-second revision keeps28shots and the quick musical pacing, but uses **one boar appearance** near the end. Action now comes from eight encounters: powder-yard gunmen, buffalo, spiders, burrowing meerkats, the queen-bee swarm, mounted guns with explosive cover, ordinary red bees and the boar. Train, merchant, camp and upgrade-pickup moments remain.

Five new native-game captures supply the added variety. Four use editable trailer-only enemy/prop layouts in existing canyon rooms; the red-bee take uses the ordinary generated seed2/room3 encounter. Existing enemy models, AI, health, damage, eight-direction controls and real game speed remain unchanged. Helpers/HUD remain hidden through the existing separate capture renderer. No production code, asset, balance or save changes are made.

- `roughshod-30s-action.mp4`:1080p/30fps review movie.
- `roughshod-action-edit.blend`: editable timeline with musical markers and separate sound stems.
- `rooms.json` / `takes.json`: new encounter layouts and capture settings.
- `edit.json` / `make_edit.py`: source trims, sequence and24 actual action anchors, including23 matching sound cues.

Rebuild from the repository root:

```sh
python3 trailer/action-cut/capture_all.py
python3 trailer/action-cut/make_edit.py
python3 trailer/action-cut/render.py
/tmp/deathward-blender/blender --background --python trailer/action-cut/build_timeline.py
python3 trailer/action-cut/verify.py
python3 trailer/action-cut/review_frames.py
```

Keep the linked source media in `artifacts/trailer-action-cut/`, `artifacts/trailer-sync-cut/`, `artifacts/trailer-fort-cut/` and `artifacts/trailer-scene-cut/`. The Blender project uses relative links. Tracks2/3 are editable music/effects; track4 is the muted reference master. Earlier movies remain intact. Human pacing/appearance/listening review and an artifact checkpoint remain pending.
