# Roughshod —300% vegetation and selected dust storms

The30-second/28-shot action edit is retained, with one boar appearance. All gameplay takes are recaptured at300% vegetation. Three clips use the existing native dust-storm effect at85% strength: Spider rush, Charge escape and Last gunfight dodge. Other selected clips stay clear. Weather and vegetation affect rendering only.

All three Fort Mercy scene inserts use the same camera offset/FOV as the gameplay red-bee take:255% game zoom, default game yaw/pitch,45° FOV and1.04 editorial crop. Their previous custom angles and moving camera offsets are removed. The train, merchant and camp subjects remain. Fort plants are fixed authored placements; the game's density control increases procedural canyon vegetation.

- `roughshod-30s-weather.mp4`:1080p/30fps review movie.
- `roughshod-weather-edit.blend`: editable timeline with music/effects stems.
- `takes.json`: vegetation and per-take weather windows.
- `scenes.json`: common Fort camera and subject positions.
- `edit.json`: preserved cuts/actions and three storm clip annotations.

From repository root:

```sh
python3 trailer/weather-cut/build_capture.py
python3 trailer/weather-cut/capture_all.py
python3 trailer/weather-cut/capture_hub.py train
python3 trailer/weather-cut/capture_hub.py fort-merchant
python3 trailer/weather-cut/capture_hub.py camp
python3 trailer/weather-cut/render.py
/tmp/deathward-blender/blender --background --python trailer/weather-cut/build_timeline.py
python3 trailer/weather-cut/verify.py
python3 trailer/weather-cut/review_frames.py
```

The separate capture binaries preserve production source/executable and saved preferences. All footage, CSV traces and audio stems reside in `artifacts/trailer-weather-cut/`; keep this directory with the relative-link Blender project. The title-card image and supplied music retain their existing repository paths. Tracks2/3 are editable music/effects; track4 is the muted mastered reference. Previous movies remain intact. Human appearance, storm readability and pacing review remains pending.
