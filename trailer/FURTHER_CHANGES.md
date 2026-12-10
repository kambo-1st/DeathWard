# Making further Roughshod trailer changes

## Start from the accepted cut

The user selected preserving and committing `fort-scenes-v2` on 29 November 2026. Its movie SHA-256 is `ed5881cb6f7309fcb5a36e2febcf1eeb8908894bb771e5f0db2dfd799d024d6d`.

Use [the preserved Blender project](fort-scenes-v2/roughshod-fort-scenes-v2-edit.blend) or [edit.portable.json](fort-scenes-v2/edit.portable.json). The latter uses committed source movies/events and writes a reconstruction into ignored `artifacts/`, preserving the accepted movie. `edit.json` retains the original capture paths for provenance.

Create a new named folder under `trailer/` for a new revision. Use new output, artifact and report paths. Keep this accepted movie, its source media, audio, configuration and timeline intact unless the user explicitly requests replacing that baseline. A requested revision can proceed without asking again for routine editing decisions.

## Retain these choices unless the requested change affects them

- Exactly **30 seconds / 900 frames**, 1920×1080, 30fps. The current edit has 28 shots and a 2.7-second title card; live shots last roughly 0.9–1.4 seconds.
- Actual game footage and owned 3D assets, with ordinary simulation speed. The current soundtrack is `southern-grit_short-03.wav`, starting at 3.65 seconds; edits follow the measured 132 BPM pulse and recorded action accents.
- **350% procedural canyon vegetation** for trailer capture. The ordinary game remains at 250%. Fort plants are fixed scene placements and do not multiply with that control.
- Exactly three 85% native dust-storm clips: Spider rush, Charge escape and Last gunfight dodge. Retain their per-take windows in `vegetation-350/takes.json` unless changing weather is selected.
- One boar appearance. Keep the varied spider, burrower, bee, mounted-gun, gunman and buffalo encounters.
- Fort inserts remain small scene moments, rather than wide fort views. The accepted view uses the gameplay-derived 255% camera offset `(9.019607843, 11.764705882, 9.019607843)`, default angle, 45° FOV and 1.04 crop.
- Keep UI, landing circles, aim rays, debug shapes and other helper geometry out of captures. Keep actual bullets, muzzle effects, shadows, steam and fires.
- Preserve the main game's controls, balance, user presets/saves and production assets. Use separate capture harnesses and temporary campaigns.

## Where to make each change

| Change | Source |
| --- | --- |
| Shot order, duration, in-point, crop | Copy `fort-scenes-v2/edit.portable.json` into the new revision as `edit.json`. |
| Music, effect levels, ducking, master loudness | The edit JSON's `music`, `effects` and `master` sections; `render.py` performs the mix. |
| Fort camera target, player path, initial ambient time | Copy `fort-scenes-v2/scenes.json`, `capture_hub.py`, `hub_capture.cpp` and `build_capture.py`. |
| Canyon seed, staged room, camera, vegetation, storm timing | Copy `vegetation-350/takes.json` and its capture wrappers; shared native capture source and room layouts are in `weather-cut/`. |
| Trailer encounter actors or cover | `weather-cut/rooms.json`; these are capture-only arrangements inside native canyon rooms. |
| Title card | The edit JSON's final `image` reference and its existing editable 3D art source. |

The scripts are repository-relative, but some paths inside them name their revision explicitly. When copying tools, update **all** old revision references: the output in edit JSON, `WORK`, report destination, Blender project filename, capture output folder, scene/take configuration path and temporary binary/save directory. Preserve source roots pointing at accepted media for reused shots. Use a new source root for recaptured shots. Do not rerun old `make_edit.py` generators over the accepted cut; they reconstruct earlier selections.

## Edit without recapturing

Blender 3.6.23 was used. Open the accepted project and immediately **Save As** into the new revision. All movies/stems use relative links to committed files. Channel 1 contains pictures; channels 2/3 contain music/effects; channel 4 is the muted mastered reference. Enable either the stems or the master, not both. Preserve the Standard view transform and neutral look for these already rendered images.

The JSON renderer is the reference for the exact mastered mix. It needs Python 3, NumPy, SciPy and imageio-ffmpeg. This command reconstructs the accepted movie from the preserved inputs without changing the accepted MP4:

```sh
python3 trailer/fort-scenes-v2/verify_archive.py
python3 trailer/fort-scenes-v2/render.py --edit trailer/fort-scenes-v2/edit.portable.json
```

Output: `artifacts/trailer-fort-scenes-v2/rebuild/roughshod-30s-fort-scenes-v2.mp4`. For a new edit, copy the renderer into the new folder, change its `WORK` destination, and pass the new edit JSON with a new output path.

`action_anchor` records the real source event and musical accent. `focus_event` aligns its audio cue with that accent. Moving a cut or in-point requires recalculating those fields; old anchors are not automatically valid. Avoid speeding up footage to hide timing problems.

## Recapture only what changes

Native capture requires the repository's Linux C++/raylib build and a working OpenGL display, such as WSLg. Follow the root README build instructions. The capture link scripts currently consume Unix Makefiles (`flags.make` and `link.txt`), so use that CMake generator in the chosen build directory. Rebuild the separate capture renderer against the current game objects; do not rely on stale `/tmp` object files after changing the game.

For canyon takes, keep the accepted full baseline preset at `docs/reports/isaac-first-floor-parity/d14a37-yellow-plate/baseline-export.json`. Record `visual.csv` to prove the actual vegetation/weather/camera values; a JSON setting alone does not establish what was rendered.

For Fort takes, allow the ordinary ambient simulation to run for **4.2 seconds** before recording, then use native `moveTo` navigation. The accepted source takes are 60 frames each. Selected source starts are train frame 8, merchant frame 1 and camp frame 5. Their timeline starts are 2.27, 8.63 and 12.70 seconds respectively.

Always review start/middle/end frames, not just one flattering still. The earlier failure came from matching camera numbers without recomposing the view: the engine was cropped, the wagon became transparent behind the player, and a tent replaced the actual camp as the subject. Keep the subject readable, the player out of occluders, and visible movement inside the selected cut. The merchant's accepted target height is deliberately lower to clear the foreground train roof; do not reset it merely because the other targets are higher.

## Check and preserve the new revision

Check complete video/audio decoding, duration/frame count, source ranges, media links and audio levels. The accepted mix measures −16.03 LUFS / −2.69 dBTP. For untouched footage/audio, compare source or encoded-clip hashes. For new captures, check normal navigation/health, unchanged state during drawing, helper suppression and actual visual settings. Watch the whole edit at normal speed and listen to the cuts; logs alone cannot establish visual acceptance.

Keep old verification evidence as historical evidence. `fort-scenes-v2/verify.py` is a comparison against the previous local cut and requires its ignored capture intermediates, which were removed in the user-authorized cleanup on 30 November 2026. That comparison requires restoring or recapturing its inputs; the portable `verify_archive.py` check remains usable. Do not weaken fixed historical expectations to make a deliberate new edit pass. Record the new scope and validation separately.

After the user's review, record the exact accepted movie hash and preserve its editable dependencies. Copy only the selected source movies, traces and audio stems into the revision's committed media folder, then relink the Blender project. `fort-scenes-v2/package_timeline.py` documents that relinking procedure; `archive-manifest.json` records this baseline's preserved files. A `.blend` with missing external clips is not an editable archive.

Stage an explicit file list. Leave raw frames, temporary binaries, cached encodes, Blender backups and unrelated working-tree changes out of the commit. Inspect total staged size and the largest files before committing; do not add the entire ignored `artifacts/` tree. Commit when requested. Publishing/pushing is a separate action.
