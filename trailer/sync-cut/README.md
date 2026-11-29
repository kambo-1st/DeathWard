# Roughshod — synchronized action cut, clean capture

This 30-second revision aligns 16 visible actions to musical accents, rather than checking only cut boundaries. It also removes the boar's warning circle, enemy targeting rays and wire guides from the trailer capture. The earlier two cuts remain intact.

- `roughshod-synchronized.mp4`: 1080p/30 fps review movie.
- `roughshod-sync-edit.blend`: editable Blender timeline with cut and HIT markers, separate music/effects stems and a muted mastered reference.
- `edit.json`: trims, exact focal actions, audio nudges and mix controls.
- `music-accents.json`: indexed accents in the supplied Southern Grit music.
- `rooms.json` / `takes.json`: the three authored trailer rooms and their capture settings.

## Synchronization

The opening blast, player shots/dodges, upgrade pickup, an enemy hit and three boar landings are placed on measured accents. Most actions occur one beat into the shot, allowing a brief visible setup. Footage plays at its original speed. Source in-points move; the game is not sped up or slowed down.

`make_edit.py` selects actual audio events or recorded boss-lift transitions. The displayed action frame lands within one 30 fps frame of its musical target. Matching game sounds receive a small sub-frame timing nudge; unrelated effects are quieter so they compete less with the pulse. No extra gunshot or explosion is fabricated. The music excerpt and 30-second duration stay the same.

## Clean capture

`build_capture.py` creates a temporary copy of `Renderer.cpp`, suppresses its enemy-warning draw call and circle/wire-sphere primitives, and links that copy into the standalone capture tool. The source file in `src/`, normal game executable, normal room generation, user presets and game balance stay unchanged. Real models, shadows, projectiles, trails, sparks and impacts remain. This is a trailer-only presentation choice.

All four clean takes are checked against the previous takes' gameplay traces. The trace must match exactly. Capturing also checks serialized state before/after every rendered frame. Before/after stills are retained in `docs/reports/trailer-sync-cut/helper-removal.jpg`.

## Rebuild and edit

From the repository root:

```sh
python3 trailer/sync-cut/capture_all.py
python3 trailer/sync-cut/make_edit.py
python3 trailer/sync-cut/render.py
/tmp/deathward-blender/blender --background --python trailer/sync-cut/build_timeline.py
python3 trailer/sync-cut/verify.py
```

The earlier genuine treasure pickup take is reused; it already has no guide overlays. Retain `artifacts/trailer-sync-cut/` with the repository: the Blender project links relatively to the source movies and sound stems there. Track 1 is picture, tracks 2/3 are edited music/effects, and track 4 is a muted mastered reference. Mute 2/3 before enabling 4. The JSON renderer remains the reference for exact audio synchronization and master loudness; rebuilding `make_edit.py` replaces manual `edit.json` changes.

Dependencies are the existing native build, Python 3 with NumPy/SciPy/imageio-ffmpeg, and Blender for the editable timeline. Only local review files are created. Human synchronization/appearance/listening review remains pending.
