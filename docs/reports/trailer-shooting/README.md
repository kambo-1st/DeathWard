# Trailer preparation: shooting presentation

The accepted story-prop batch is committed as `57bf237d`. The user switched focus to preparing a trailer, starting with smaller but visible projectiles and more realistic gun sounds. The proposed surgeon/counter/kit model batch is not selected.

## Enabled visual pass

Friendly Bullet projectiles now use a slim directional body and a bright warm tip. The default width is **35% of the old presentation**: the ordinary player's visual radius changes from0.28 to0.098, while its gameplay collision radius stays0.14. The short trail scales with the visual body. Existing item colours, projectile size modifiers, rail elongation and logical flight remain. Hostile attacks and special rocks/bones/hooks retain their existing presentation. Player muzzle flash and smoke are scaled to70% of their prior size; their timing and source particle assets remain.

Pause → **SHOT SIZE → LESS / MORE** adjusts width live in5% steps from15% to100%.100% restores the former width, not the former spherical shape. This setting is remembered in `visual.cfg` beside the chosen campaign, separately from balance presets. That file is the portable visual-settings export: copy it beside another campaign before launch to reuse the settings. Version5 loads prior v1–4 preferences with35% shot width while retaining their existing values. Invalid size values reject the configuration instead of partially applying it. The original user preferences and the complete165% balance export are untouched.

The accepted eight-direction aim/fire controls, universal dodge, movement, shot cadence, speed, range, damage, enemy HP and hit geometry are unchanged. No gameplay model or parity work is selected by this visual pass.

## Recorded revolver enabled

The supplied `trailer/Revolver Gun Shot.mp3` is identified. The same download includes its original WAV; that recording now drives gunfire after silence trimming, positional mono conversion and constant-gain preparation. It starts promptly, retains a1.241-second report/decay and uses subtle pitch variation. See [the audio integration and checks](audio/README.md) for the editable recipe, source hashes, actual shooting/mixer checks and audible main-game launch. The user accepted the combined shooting handoff; see [acceptance](human-acceptance.json).

## Validation

- Native main-game build passes.
- `canonical_shooting_integration` and`audio_presentation` pass (2/2).
- Actual Game/Renderer checks cover eight ordinary firing directions,240 identical rendered/undrawn simulation steps while changing shot size,15/35/100% widths,100/165% zoom, and1440×900/1024×640 windows.
- Actual pause-button clicks change only visual preferences. Full settings export/reload, v1–4 migration, invalid-value rejection, exact same-build campaign resume and final fresh-process rendered resume pass. The size row shares the top visual-style panel and stays clear of optional debug health controls.
- The original visual-pass audio check used the placeholder pack. The subsequent [recorded-revolver checks](audio/README.md) pass the real-device suite and360 identical active-audio/silent gameplay steps, plus30 rapid reports within voice/peak limits. Scoped human appearance/listening acceptance is recorded separately.
-233 protected combat/mechanics/balance/user preference inputs retain their hashes. The previous executable is backed up outside Git; see `previous-build.json`.
- The capture harness waits for window-resize events before capturing; its initial first-frame resize captures were replaced after visual inspection exposed incomplete viewport settling.

The user accepted the shooting handoff and selected trailer work. Browser/native-Windows checks, cross-build saves and the trailer itself remain unfinished. The earlier expedition legacy-save fixture remains open; optimization remains deferred. The accepted shooting pass is included in this checkpoint. The current audible handoff is recorded in `audio/interactive-launch.json`; the root `interactive-launch.json` preserves the earlier muted handoff. Resume with Esc and fire normally. Pause → SHOT SIZE adjusts visuals; Effects/Master adjust audio. The prior visual checks remain valid because the sound follow-up changes no renderer or combat source.
