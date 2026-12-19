# Roughshod — Through the Canyon

This trailer was captured from checkpoint `d69aea8e`. The accepted Fort scenes v2 archive and the in-game attract video remain in place. The [movie](Roughshod-Canyon-30s.mp4) and [editable timeline](Edit/Roughshod-Canyon.blend) are archived here. The Windows copy lives in `E:\Roughshod\canyon-transfer\canyon-trailer\Roughshod-Canyon-30s.mp4`. Its SHA-256 is `363c4a1136820171a262e3176ebb014d95f3f11adc9dffbce4d2b2018d86ae78`.

Open `Edit/Roughshod-Canyon.blend` in Blender 4.5. Move the entire Edit folder together. Channel 1 has 27 fresh game clips and the existing title card. Channels 2 and 3 hold the music and game effects. Mute both before enabling the mastered reference on channel 4. The MP4 uses the FFmpeg loudness pass and is the playback reference. The Blender title animation and crop interpolation can differ slightly.

The cut keeps the 132 BPM soundtrack, 30 fps and 30-second running time. The river journey, bridge dodge, mesa duel, ravine and bluff use the current game. The combat setups also include staged encounters on generated terrain. The capture harness controls player input and camera framing, uses disposable campaigns and hides HUD and combat guides. Simulation advances twice per recorded frame at 60 Hz. The three Fort shots use the previous framing and 4.2-second preroll. The canyon uses 350% vegetation and three storm windows. The last dodge enters the storm ramp two frames before full strength. Only the trailer mix boosts the short player shot against the music.

## Rebuild

Run from the repository root with the Linux Unix Makefiles build, OpenGL display, Python 3.10+, NumPy, SciPy and imageio-ffmpeg. The capture tools read the existing Fort and weather-cut controllers. They generate isolated C++ sources under `build/canyon-trailer-check` and link against the game objects. The included selection data lets you skip scouting.

```bash
cmake --build build --target deathward -j4
cut=trailer/canyon-cut
python3 "$cut/build.py"
for scene in train fort-merchant camp; do python3 "$cut/fort.py" "$scene"; done
python3 "$cut/takes.py" --record
python3 "$cut/render.py"
out=/mnt/e/Roughshod/canyon-transfer/canyon-trailer-review
python3 "$cut/package.py" "$out"
python3 "$cut/verify.py" "$out"
"/mnt/c/Program Files/Blender Foundation/Blender 4.5/blender.exe" -b --factory-startup --python-exit-code 1 --python "$(wslpath -w "$out/Edit/timeline.py")"
```

For changes to individual scenes, edit `takes.py` and the cue list in `plan.py`. Run `python3 trailer/canyon-cut/takes.py` without `--record` to scout the runs before rebuilding `select.json` and `edit.json` with `plan.py`. Check the captured event times and frame choices when gameplay changes. The video starts at `source_first` in the simulation. Each shot starts at `in_frame` in that video. Source logs preserve the simulation clock.

To re-edit from the packaged footage without recapturing, copy the exported `Edit/media` directory to `build/canyon-trailer-check/media`. Use the repository's `edit.json` with `render.py`. The exported JSON refers to the portable files.

## Review evidence

The Windows package includes `Preview.jpg`, `Shot-sheet.jpg`, source traces and `Edit/verification.json`. Full decoding confirmed 900 frames at 1920 × 1080 with 48 kHz stereo. Measured loudness was −16.06 LUFS with a peak of −4.48 dBTP. The largest timing error across 22 marked actions was 16.22 ms rounded up. Blender reopened all 31 strips with relative links. The original 123-file archive passed its verifier. The user requested a checkpoint of this cut before removing the second canoe shot. Run `sha256sum -c archive.sha256` in this directory to verify the archived media.
