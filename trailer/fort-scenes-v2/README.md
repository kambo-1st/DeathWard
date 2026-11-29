# Roughshod — revised Fort scene inserts

This revision replaces the three weak hub inserts in the 350% trailer. The previous framing cut off the locomotive, showed a fading merchant wagon behind the player, and selected an outer tent rather than the actual camp. The original captures also ran mostly inside the townspeople's initial four-second idle pause.

The new inserts show the full locomotive and its steam, an unobstructed approach to the trading wagon, and movement between the actual camp wagons and cookfires. Camera target/position and player routes are recomposed; the existing 255% camera offset, angle, 45° FOV and 1.04 editorial crop are retained. The merchant camera's target height is adjusted to clear the foreground train roof. Ambient simulation runs for 4.2 seconds before capture, at its normal speed.

The original Fort scene assets, native navigation, actor animation and collisions remain. No new town geometry, interaction, combat or moving-train sequence is fabricated. The separate capture harness leaves the production game and user settings intact.

- `roughshod-30s-fort-scenes-v2.mp4`: revised 1080p/30fps movie.
- `roughshod-fort-scenes-v2-edit.blend`: editable video timeline and audio stems.
- `scenes.json`: selected camera targets, routes and preroll.
- `preview-candidates.json`: earlier composition candidates; the final choices are in `scenes.json`.
- `edit.json`: the three new source selections in the existing 30-second cut.

All 25 other picture clips remain identical, including 350% canyon vegetation, three dust-storm shots and one boar appearance. Cut timing and audio are retained. The preserved timeline now links to committed clips/stems in `source-media/` and the existing tracked title image. `edit.portable.json` reconstructs this cut using those preserved inputs. The original `edit.json` and capture instructions below retain their historical `artifacts/` paths.

From the repository root:

```sh
python3 trailer/fort-scenes-v2/build_capture.py
python3 trailer/fort-scenes-v2/capture_hub.py train --frames 60
python3 trailer/fort-scenes-v2/capture_hub.py fort-merchant --frames 60
python3 trailer/fort-scenes-v2/capture_hub.py camp --frames 60
python3 trailer/fort-scenes-v2/render.py
/tmp/deathward-blender/blender --background --python trailer/fort-scenes-v2/build_timeline.py
python3 trailer/fort-scenes-v2/verify.py
python3 trailer/fort-scenes-v2/review_frames.py
python3 trailer/fort-scenes-v2/review_comparison.py
```

Capture links the existing HUD/helper-free weather-cut renderer. Older movies and projects remain intact. The user accepted preserving this version on 29 November 2026; see the acceptance record and `trailer/FURTHER_CHANGES.md`.

For the accepted archive and instructions for new revisions, start with [further changes](../FURTHER_CHANGES.md). Run `python3 trailer/fort-scenes-v2/verify_archive.py` for a check that does not require ignored capture intermediates.
