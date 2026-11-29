# Action synchronization and clean trailer capture

The user requested tighter synchronization and pointed out remaining helpers, including the circle around the boar.

This revision keeps the three authored rooms and 30-second duration. It shifts source in-points to align 16 focal actions with musical accents: explosions, player shots/dodges, the pickup, an enemy hit and three boar landings. Most clips show a short setup before the action. The previous edit aligned cuts, but many actions inside those shots occurred away from the accents.

The new movie is [`roughshod-synchronized.mp4`](../../../trailer/sync-cut/roughshod-synchronized.mp4). The editable timeline and reproduction instructions are in [`trailer/sync-cut`](../../../trailer/sync-cut/README.md). Both earlier movies and their media remain intact.

## Capture changes

The ordinary helpers toggle did not control the enemy-warning pass responsible for the boar ring and mounted-gun aiming rays. `build_capture.py` generates a temporary renderer copy with that pass omitted and circle/wire-sphere drawing suppressed. It links only the separate capture executable; production renderer source and the shipped game executable are preserved.

The resulting four takes have byte-identical gameplay/event traces to the preceding version. Before/after stills in [`helper-removal.jpg`](helper-removal.jpg) visibly confirm the ring/ray removal. Actual model bodies, shadowing, bullets, physical effects and trails remain. `capture-renderer.json` records source/copy hashes and the precise presentation-only changes. Normal gameplay presentation has not been changed by this trailer-specific renderer.

## Synchronization changes

`action-sync.json` links every focal event to its source timestamp/frame, new in-point and musical accent. At 30 fps the maximum visible-frame rounding error is 16.22 ms. Three landing anchors come from actual boar lift-to-ground transitions. The other 13 anchors have matching real game audio cues; only those cues receive sub-frame timing nudges. Other effects are quieter, with less music ducking, to make the pulse and focal actions clearer.

Footage remains at original speed. Game firing/movement/health values are unchanged. There are no invented shots or explosions. The Blender project contains cut markers plus HIT markers and separately editable music/effects stems; the JSON renderer remains the reference for exact synchronization and master loudness.

`verification.json` records the full movie decode, source-range/trace checks, action/audio alignment and unchanged game binary. `protected-inputs.log` retains the 233-input source/preset check. Human synchronization, appearance and listening review remain pending.
