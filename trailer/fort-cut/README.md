# Roughshod — 30 seconds with Fort Mercy

The complete movie, including its title card, is exactly **30 seconds**. Three repeated canyon shots are replaced by **5.47 seconds of Fort Mercy**: the gate approach, the command courtyard and the merchant wagon. The preceding movie was also 30 seconds; this revision adds scene variety without extending it.

- `roughshod-30s-fort.mp4`: finished 1080p/30 fps review movie.
- `roughshod-fort-edit.blend`: editable timeline, source trims, musical markers and separate music/effects stems.
- `edit.json`: all shot durations, source paths, crop settings, retained action timing and audio settings.
- `fort-shots.json`: editable camera positions and ordinary player walking destinations.

Fort footage uses the actual `assets/redstone` scene through the main game's HubWorld, object/character animation and Renderer. The temporary capture renderer uses the existing story morning lighting, hides UI/helpers, and leaves production source and executable intact. Doors, navigation, residents, cloth flags, fire and player animation remain native to the scene. Each captured frame checks that drawing leaves the sampled player/character state unchanged. No new fort gameplay or combat is implied.

All earlier versions remain available. The new cut retains the measured musical cut points and 13 focal combat/pickup actions; 10 matching sounds remain precisely aligned. The fort shots run at their original speed and use the music bed without fabricated combat sounds.

From the repository root:

```sh
python3 trailer/fort-cut/capture_all.py
python3 trailer/fort-cut/render.py
/tmp/deathward-blender/blender --background --python trailer/fort-cut/build_timeline.py
python3 trailer/fort-cut/verify.py
```

Keep `artifacts/trailer-fort-cut/` and the reused `artifacts/trailer-sync-cut/` source takes with the project. Blender's media links are relative. Tracks 2/3 are editable music/effects; track 4 is a muted mastered reference. The JSON renderer provides the reference audio normalization. No commit or publication is performed by these scripts.

Final human pacing, appearance and listening approval remains pending.
