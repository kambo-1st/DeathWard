# Batch13 integration: retained lock and owned lantern support

The user selected1A/2A ("ok, lets go!"). The existing gold lock marker is retained byte-for-byte. The complete owned36-face Town wooden fence post replaces only the two existing entrance/exit supports through the main renderer's lighting and shadow passes. A failed asset load retains the old plain support.

The selected post retains the preview mesh exactly, fitted to the existing0.30-wide/2.4-high envelope. Its texture, UVs and all original faces are preserved; native staging and browser preload include it. [Export recipe](export.py) and `assets/props/scene-models/lantern-post.manifest.json` record the source. The original batch12 scene manifest remains untouched.

During integration, the canyon path was found to return before placing the existing lantern bodies, while still drawing their glow. Canyon generation now places that same existing Western lantern mesh at its two endpoints using the mine path's original heights. These cosmetic lamps are excluded from canyon mouse picking, preserving the old ground target. Corridor props, lock rules and gameplay collision are unchanged.

Native build and actual Game/Renderer checks pass: grounded bounds, lighting/shadows, exactly two canyon lamps with unchanged ground picking,120 movement steps with exact rendered/undrawn state equality, staged room sizes75/100/150%, retry and same-build save/resume. The runtime mesh matches the selected candidate and staged copy; the original source assets, full preset and recorded Simulation inputs retain their hashes. See [verification](verification.json) and [game log](game-review.log). This is a visual change with no new CLI fixture, inventory grant or gameplay rule. The human review uses a fresh normal seed2 entrance, the complete165% balance preset and current250% visual preference. The review preparation walks the player three units away from the spawn/post using ordinary movement, then pauses; it does not add actors or resources. Close-up captures use a separate diagnostic camera/state copy to inspect each endpoint. Original saves and the prior executable are preserved. Scoped human appearance acceptance is recorded in [human acceptance](../human-acceptance.json); this batch is included in the requested checkpoint. Browser runtime, broader variants/modes, full native parity and cross-build saves remain outside this review; optimization stays deferred.

```sh
/tmp/deathward-blender/blender --background --threads 2 --python-exit-code 1 --python docs/reports/first-floor-model-batch-13/integration/export.py
cmake --build build --target deathward -j6
python3 docs/reports/first-floor-model-batch-13/integration/run-review.py
```

The final fresh-process exact-state/rendered resume and prepared paused review pass. The interactive native game is launched with the normal seed2 entrance. The exact prepared save preserves the full165% preset, and the running game logs250% vegetation. Press Esc to resume. See [entrance close-up](entrance-close.png), [exit close-up](exit-close.png), [launch record](interactive-launch.json), [resume check](game-review-resume.log) and [preparation check](game-review-prepare.log). The user accepted this visual handoff and requested its commit.
