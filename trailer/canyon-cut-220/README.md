# Through the Canyon at 220% median zoom

[Play the archived trailer](Roughshod-Canyon-220-30s.mp4) · [Compare both zooms](Zoom-comparison.mp4) · [Open the Blender project](Edit/Roughshod-Canyon.blend)

Run `sha256sum -c archive.sha256` in this directory to verify the archived delivery.

The one-canoe edit and soundtrack are unchanged. Each of the 24 canyon shots was recorded again in the game with its V2 zoom multiplied by 220/291 and rounded to the nearest percentage point. The middle two settings are 217% and 223%. Their median is 220%. The bridge uses 170%, the river 193% and the pickup 276%. The three Fort shots keep their 255% perspective framing and 1.04× crop. The title card stays separate.

The Windows review folder is `E:\Roughshod\canyon-transfer\canyon-trailer-220`. Play `Roughshod-Canyon-220-30s.mp4` for the clean trailer or `Zoom-comparison.mp4` to see V2 on the left and the wider cut on the right. The comparison shows the median and individual zooms. `Zoom.csv` lists the settings and frame ranges. Keep `Edit` together for Blender 4.5.

## Rebuild

Use the Linux build and dependencies in [the original capture notes](../canyon-cut/README.md). The campfire metadata comes from [V2](../canyon-cut-v2/README.md). Choose an empty output directory. The side-by-side comparison reads the original V2 delivery on E.

```bash
base=trailer/canyon-cut
cut=trailer/canyon-cut-220
out=/mnt/e/Roughshod/canyon-transfer/canyon-trailer-220-review
python3 "$base/build.py"
python3 "$cut/capture.py"
python3 "$cut/assemble.py" "$out"
python3 "$cut/compare.py" /mnt/e/Roughshod/canyon-transfer/canyon-trailer-v2 "$out"
"/mnt/c/Program Files/Blender Foundation/Blender 4.5/blender.exe" -b --factory-startup --python-exit-code 1 --python "$(wslpath -w "$out/Edit/timeline.py")"
```

The capture checks the recorded orthographic span every frame and compares the simulation, actions and sound events with V2. Assembly checks the sound stems, cue list and master. The comparison checks the decoded soundtrack and both sets of measured camera spans. Only the standalone comparison carries zoom labels. The game and in-game video remain unchanged.
