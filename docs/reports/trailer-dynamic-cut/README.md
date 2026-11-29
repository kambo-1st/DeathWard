# Dynamic trailer revision — 2026-11-29

The user requested: “Must more dynamic! Try to cut into a beet. Create a spefici rooms for a trailer!” The earlier long takes have been replaced with a 30-second cut containing 16 short gameplay shots and the Roughshod end card. Human pacing and listening acceptance remain pending.

The editable deliverable and reproduction instructions are in [`trailer/dynamic-cut`](../../../trailer/dynamic-cut/README.md). The preview is [`roughshod-dynamic-cut.mp4`](../../../trailer/dynamic-cut/roughshod-dynamic-cut.mp4); the Blender timeline is [`roughshod-dynamic-edit.blend`](../../../trailer/dynamic-cut/roughshod-dynamic-edit.blend).

## What changed

Three explicit trailer layouts supply dense encounters using existing actors and props. The powder yard combines six gunmen, two mounted guns, two TNT crates and two powder barrels. Its recorded dynamite hit creates a five-explosion chain reaction. The stampede layout produces recorded buffalo charges and universal dodges. The boar arena supplies real jumps and hostile volleys. Existing canyon shells retain their terrain; actor and prop positions are authored in room-local coordinates and checked against collision. No new enemy behavior or balance multiplier is introduced.

Sixteen gameplay selects last 0.9–1.87 seconds. The title occupies the final 3.63 seconds. The musical pulse is measured from the supplied Southern Grit WAV: autocorrelation estimates 132.17 BPM at the analysis hop resolution, consistent with the 132 BPM grid. Cuts snap to nearby measured transients, with the tempo grid retained in quiet passages. At 30 fps, maximum rounding error is 16.22 ms. [`beat-cuts.png`](beat-cuts.png) shows the onsets and cuts.

The first clip starts on the recorded explosion event. Other short shots show rushes, dodges, a real upgrade pickup, pressure from gunmen and boss attacks. The footage runs at original game speed: 60 simulation ticks per second captured at 30 fps. Camera framing/angle and several small editorial crops differ between takes. HUD and optional helpers are hidden; actual combat effects/telegraphs remain. This is a staged montage, not a recording of a naturally allocated uninterrupted floor.

## Verification

`verification.json` records all four completed 1080p takes, authored actors, normal starting health, selected living-frame ranges, exact 900-frame/30-second output, decoded audio levels and executable hash. Every captured frame compared serialized game/preset/RNG state before and after drawing. The final MP4 is decoded in full. `timeline-media.json` checks the editable project links. `protected-inputs.log` retains the passing 233-input shooting/preset/source check. [`contact-sheet.jpg`](contact-sheet.jpg) samples all 17 shots.

The custom layouts and controller remain outside `src/`; the shipped game executable and normal generator are unchanged. Some takes sustain real player damage, and one exploratory preview died; no death frame is selected for the final cut. Sound is mixed from real event timestamps plus the user's music, not captured from the system audio device. Master loudness processing is documented in `render.py` and `edit.json`.

The editable Blender project uses original video sources plus separate music/effects stems. The JSON renderer is the reference for exact loudness matching. Manual visual pacing and listening review are still required; no Steam upload or public release has occurred. The original slower first cut is retained separately.
