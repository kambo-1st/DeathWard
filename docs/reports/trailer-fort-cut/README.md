# Fort Mercy trailer revision

The user requested a 30-second trailer containing a few scenes from the fort. The preceding cut already ran 30 seconds. This revision replaces three repeated combat shots with the original Fort Mercy hub while retaining the same total length, musical cuts, remaining action anchors and title card.

Fort inserts: gate approach (3.63–5.47s), command courtyard (10.90–12.70s), and merchant wagon (18.20–20.03s). These total 5.47 seconds. All views use original scene assets and actors, ordinary walking/navigation and the existing morning lighting rig. The capture tool changes camera/staging and hides UI; it does not modify the production game or hub assets.

The [movie](../../../trailer/fort-cut/roughshod-30s-fort.mp4), [editable timeline](../../../trailer/fort-cut/roughshod-fort-edit.blend), and [reproduction instructions](../../../trailer/fort-cut/README.md) are retained separately from previous revisions.

`protected-inputs.json` records source, executable, original fort assets and user settings. `verification.json` records full movie decode, exact runtime, original-speed source bounds, fort walking/render checks, retained action/audio timing and protected-input equality. `contact-sheet.jpg` shows selected frames. Human review and the artifact checkpoint remain pending; unrelated gameplay parity and optimization work remain deferred.

## Verified result

The final MP4 decodes successfully:900 frames,30.00 seconds,1920×1080 at30fps,48kHz stereo. Audio measures−16.03LUFS and−2.41dBTP. All360 fort capture frames preserve the sampled player/character draw state and remain on walkable navigation. Thirteen retained focal actions and ten corresponding sounds pass alignment checks. All12 protected inputs and the prior synchronized movie retain their hashes. The Blender timeline contains17 picture strips and valid relative media links; final frames were visually inspected. Human review remains pending.
