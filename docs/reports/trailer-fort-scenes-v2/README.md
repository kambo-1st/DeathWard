# Fort trailer scenes: diagnosis and revision

The user rejected the three Fort inserts. The preceding revision matched camera parameters without adequately recomposing the subjects for that view. The train was mostly outside the frame, the merchant's wagon became transparent when the player walked behind it, and the camp view emphasized an outer tent with the actual wagons and fires pushed away. All three cuts were brief and mostly inside the ambient characters' initial four-second idle pause.

Three new captures use the original Redstone/Fort Mercy scene:

| Timeline | Revised moment | Change |
| --- | --- | --- |
| 2.27–3.20 s | Beside the steaming locomotive | Full engine silhouette; the player walks along its visible side and rail workers have passed the initial idle pause. |
| 8.63–9.53 s | Approach the trading wagon | Player approaches from open ground, wagon stays opaque, foreground roof is reduced to the edge. Camera target height is lowered to clear the roof. |
| 12.70–13.63 s | Between wagons and cookfires | Actual camp interior, animated fires and visible movement through the gap between tents; no central foreground tree. |

The fixed camera offset remains the preceding gameplay-derived 255% view, with the same angle, 45° FOV and 1.04 crop. Target/position and player routes change. Ambient simulation advances normally for 4.2 seconds before recording. Native actors, lighting, steam, fires, pathfinding and collisions are retained. No moving-train or trade transaction is fabricated; these are traversal moments in the existing scene.

The [new movie](../../../trailer/fort-scenes-v2/roughshod-30s-fort-scenes-v2.mp4), [editable timeline](../../../trailer/fort-scenes-v2/roughshod-fort-scenes-v2-edit.blend) and [reproduction instructions](../../../trailer/fort-scenes-v2/README.md) are retained separately. `before-after.jpg` compares the same cut midpoints; `shot-continuity.jpg` shows each revised cut's first, middle and last frames. Those frames and full-resolution capture images were visually inspected.

Checks passed: all three captures complete with native walkable positions and unchanged state across rendering; the player remains in frame and moves 5.400 / 3.723 / 5.357 metres within the respective selected cuts. All 25 other encoded clips have exactly the same hashes as the previous movie's inputs. Cut timings are unchanged, and all audio stems/events retain their hashes. The 350% canyon vegetation, three dust-storm clips and single boar appearance are preserved. Final media fully decodes at 900 frames / 30.00 seconds / 1920×1080 / 30fps, with stereo 48kHz audio at −16.03 LUFS / −2.69 dBTP. The 28-strip Blender timeline/media links, all 12 protected inputs and previous movie hash pass.

Evidence: `verification.json`, `timeline-media.json`, `decode.log`, `contact-sheet.jpg`, `before-after.jpg`, `shot-continuity.jpg` and per-take capture/trace/visual records under `artifacts/trailer-fort-scenes-v2/`. The user accepted preserving this version on 29 November 2026; `human-acceptance.json` records the request. Production code/assets/user preferences and earlier trailer revisions remain intact. This requested checkpoint includes the trailer and its preservation instructions; no unrelated gameplay/optimization change is included.

The accepted Blender timeline has been relinked to 13 committed source movies and three audio stems under `trailer/fort-scenes-v2/source-media/`. Its 17 unique media dependencies, including the tracked title image, no longer use ignored or external locations. `archive-timeline-media.json` records the links. `edit.portable.json` and `verify_archive.py` support reconstruction and preservation checks on a fresh checkout. See [further-change instructions](../../../trailer/FURTHER_CHANGES.md).
