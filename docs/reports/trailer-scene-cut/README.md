# Faster scene trailer revision

The user clarified that the inserts should show scenes around the fort rather than the fort itself, and requested quicker pacing. The revised30-second movie replaces gate/courtyard footage with the train and railway workers, merchant wagon and settler camp. Shots rise from17 to28; live clips now last about0.9–1.4 seconds, with three brief scene inserts and a2.70-second title card.

The [movie](../../../trailer/scene-cut/roughshod-30s-scenes.mp4) and [editable timeline](../../../trailer/scene-cut/roughshod-scene-edit.blend) are retained with [source/edit instructions](../../../trailer/scene-cut/README.md). Actual gameplay speed stays unchanged. Twenty-four actions and21 matching sound cues are aligned to measured musical accents. Existing footage is reused, with two new original-scene captures; no production game or asset changes are required.

`verification.json` records runtime, streams, pacing, source bounds, action/audio timing, sampled hub render-state/navigation checks, protected-input equality and preserved earlier movies. `contact-sheet.jpg` contains final-movie frames. Human review and an artifact checkpoint remain pending. Deferred optimization and unrelated gameplay work remain outside this revision.

Final checks pass:30.00s/900frames/1080p,28picture strips,24action anchors and21aligned sounds. Audio measures−16.03LUFS/−1.87dBTP. Both new90-frame captures preserve sampled draw state and walkable movement;12protected inputs and both preceding movies retain their hashes. Blender media links pass and final-movie frames were visually inspected. Human review remains pending.
