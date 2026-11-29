# Roughshod — 350% trailer vegetation

This revision raises procedural canyon vegetation from 300% to 350%. All ten gameplay takes are recaptured. The 30-second edit, 28 shots, single boar appearance, camera settings, three dust-storm windows and sound timing stay the same.

The train, merchant and camp inserts reuse the preceding footage unchanged. Fort plants are authored scene placements; the procedural canyon density control does not multiply them. The ordinary game's 250% preference is preserved.

- `roughshod-30s-vegetation-350.mp4`: 1080p/30fps review movie.
- `roughshod-vegetation-350-edit.blend`: editable timeline with separate music/effects stems.
- `takes.json`: explicit 350% capture settings and retained weather windows.
- `edit.json`: cuts, source paths, crops and action/audio anchors.

From the repository root:

```sh
python3 trailer/vegetation-350/capture_all.py
python3 trailer/vegetation-350/render.py
/tmp/deathward-blender/blender --background --python trailer/vegetation-350/build_timeline.py
python3 trailer/vegetation-350/verify.py
python3 trailer/vegetation-350/review_frames.py
```

Capture reuses `trailer/weather-cut/capture.cpp` and its separate binary; `capture_all.py` builds it if missing. Room layouts remain in `trailer/weather-cut/rooms.json`. Production source/executable and saved settings remain intact.

Keep `artifacts/trailer-vegetation-350/` and the three referenced hub take folders in `artifacts/trailer-weather-cut/` with the relative-link Blender project. The existing title-card image and music retain their repository paths. Tracks 2/3 are editable stems; track 4 is the muted reference master. Previous movies and editable projects remain intact. Human visual review is pending.
