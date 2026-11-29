# Roughshod — dynamic 30-second trailer

The revision uses three authored trailer rooms, sixteen short gameplay shots and the existing Roughshod end card. Picture cuts follow the supplied Southern Grit track's measured 132 BPM pulse. Most gameplay shots last two or four beats (about 0.9 or 1.8 seconds). The opening is a real chain reaction.

- `roughshod-dynamic-cut.mp4`: 1080p, 30 fps, H.264/AAC review export.
- `roughshod-dynamic-edit.blend`: editable Blender video timeline; picture, music and effects remain separate.
- `edit.json`:source in-points, shot lengths, small crop changes, soundtrack excerpt, gains and end-card controls.
- `rooms.json`: editable trailer actor/prop layouts in room-local X/Z coordinates.
- `takes.json`:room selection, controller, duration, camera zoom and angle.
- `beats.json`:measured musical cut positions and frame-rounding error.

The original slower cut is retained in `../first-cut/`.

## Trailer rooms

| Room | Cast and cover | Purpose |
|---|---|---|
| Powder yard | Six gunmen, two mounted guns, two TNT crates, two powder barrels and two rocks | Gunfire, crowd pressure, dodge and a chain reaction |
| Stampede | Two Cape buffalo, three gunmen, two bees, rocks and explosives | Charge-and-dodge action with several threats in view |
| Boar pit | Boar boss, two meerkats, three bees, cover and explosives | Jumps, volleys and close escapes |

These are explicitly staged trailer encounters built inside existing generated canyon shells. They are not added to ordinary floor generation. The capture tool spawns normal supported actors and existing destructible props, then supplies ordinary controls to the actual Simulation and Renderer. It does not change health, damage, enemy movement, firing cadence, invulnerability or simulation speed. Some takes include genuine player damage. The final selects exclude death. The short upgrade pickup uses the earlier genuine treasure-room take.

The camera follows the action with different zoom/angle settings; HUD and optional visual helpers are hidden. Combat telegraphs and effects remain. The soundtrack and event-timed game effects are mixed for the trailer. This is edited audio, not a recording of the system's live audio output.

## Editing

Open `roughshod-dynamic-edit.blend` in Blender's Video Editing workspace. Track 1 contains the trimmed original movies. Tracks 2 and 3 are separate music and effects stems. Track 4 is a **muted** mastered reference: mute tracks 2/3 before enabling it. The project uses relative paths to `../../artifacts/trailer-dynamic-cut/`, so retain that directory beside the repository. The end-card source remains separately editable in `docs/artifacts/roughshod-steam-banner-2026-11-19/roughshod-banner.blend`.

The JSON/FFmpeg render is the reference export, including precise master loudness processing. Changing source in-points also requires rebuilding the effects stem with `render.py`; the existing Blender sound stems match this cut.

```sh
python3 trailer/dynamic-cut/analyze_beats.py
python3 trailer/dynamic-cut/make_edit.py
python3 trailer/dynamic-cut/render.py
/tmp/deathward-blender/blender --background --python trailer/dynamic-cut/build_timeline.py
```

`make_edit.py` recreates the authored initial edit; skip it when preserving manual `edit.json` changes. Python dependencies: NumPy, SciPy, matplotlib, Pillow and imageio-ffmpeg. The project uses the local Blender 3.6 installation; substitute another Blender path if necessary.

To recapture the trailer rooms after changing `rooms.json` or `takes.json`:

```sh
python3 trailer/dynamic-cut/capture_all.py
```

This links a separate capture executable against the existing native build. It does not rebuild or replace `build/deathward`. Full source movies, cue logs, normal-health traces, placed-room manifests, source frames and mix intermediates are retained under the ignored `artifacts/trailer-dynamic-cut/` directory. The earlier treasure take is retained there too. Temporary capture campaigns live under `/tmp/roughshod-dynamic-trailer/` and do not replace user campaigns or presets.

Review status: pending the user's pacing and music judgement. The cut is a local review artifact; nothing has been published.
