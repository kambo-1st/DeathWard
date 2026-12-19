# Through the Canyon, second cut

The canoe appears once at 4.07–5.47 seconds. A run past the canyon campfire replaces the later canoe view at 23.63–24.53 seconds. Shot 24 keeps its original 27 frames of screen time and 287% zoom. Both shots have no recorded audio cues, so the existing mix carries over. The first cut and its sources are archived in `15d1e654`.

## Camera

The 24 canyon clips use the game's orthographic zoom, with a median of 291%. The values below come from the capture options and recorded camera spans. The 350% vegetation setting is separate.

| Shot | Zoom | Shot | Zoom |
| --- | ---: | --- | ---: |
| 01 Powder chain | 295% | 15 Mounted guns | 266% |
| 02 Spider rush | 322% | 16 Mesa duel | 277% |
| 03 Locomotive | 255%¹ | 17 Spiders | 330% |
| 04 Buffalo | 297% | 18 Ravine | 257% |
| 05 Canoe | 255% | 19 Hornet down | 340% |
| 06 Burrow ambush | 320% | 20 Charge escape | 313% |
| 07 Upgrade | 365% | 21 Rifle | 315% |
| 08 Swarm | 280% | 22 Burrowers | 315% |
| 09 Merchant | 255%¹ | 23 Boar | 285% |
| 10 Spiders close up | 350% | 24 Canyon campfire | 287% |
| 11 Powder yard | 271% | 25 Queen bee | 232% |
| 12 Gorge bridge | 225% | 26 Bluff | 256% |
| 13 Fort camp | 255%¹ | 27 Last gunfight | 266% |
| 14 Hornets | 308% | 28 Title | 1.035× push |

¹ The Fort uses the perspective camera at the 255% offset, with a 45° field of view and 1.04× crop.

## Rebuild from the archive

Run these commands from the repository root in WSL. Choose a new output directory. The scripts use the first cut's Python dependencies and Blender 4.5. The comparison checks the decoded picture and audio against the first cut. Use the same FFmpeg build as the original export for exact frame matching.

```bash
cut=trailer/canyon-cut-v2
out=/mnt/e/Roughshod/canyon-transfer/canyon-trailer-v2-review
python3 "$cut/rebuild.py" "$out"
python3 "$cut/compare.py" "$out"
"/mnt/c/Program Files/Blender Foundation/Blender 4.5/blender.exe" -b --factory-startup --python-exit-code 1 --python "$(wslpath -w "$out/Edit/timeline.py")"
```

The replacement was captured at seed 715, room index 0, with the original capture tool's `campfire` walk controller. Source frames 9 through 49 include seven extra frames on each end. Keep the Edit folder together for Blender.

The reviewed export is at `E:\Roughshod\canyon-transfer\canyon-trailer-v2\Roughshod-Canyon-v2-30s.mp4`. Its SHA-256 is `fb57dd73aac1f57f7232d3cba90e2d7547a46e036a3c3a81b5c3f678b050fc6c`. The frame comparison detected exactly the 27 replacements at zero-based indices 709–735. All other decoded frames and the entire audio track matched. Blender 4.5 reopened all 31 linked strips on Windows.
