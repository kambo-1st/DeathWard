# Optional visual helpers

**Checkpoint, 2026-11-29:** included alongside accepted batch14 support details. Existing functional verification stands; batch14 acceptance does not imply a separately reported helper-toggle appearance verdict.

Accepted wooden endpoint posts are committed as `6a70a5ea`. The user confirmed the next change: one live, remembered toggle for visual guides, OFF by default.

Use **Pause → Visual helpers → Helpers ON/OFF**, or **Settings → Visual helpers** before launching. Pause changes apply immediately and use the existing automatic visual-preference save. Front-end Apply saves and Cancel/Escape restores the prior selection. `visual.cfg` version4 adds one boolean; versions1–3 retain their saved vegetation/ground/river values with helpers OFF. This remains a visual preference, separate from the78-field balance preset.

The toggle covers player/friendly/hover circles, coin and supplied-bomb pickup rings, aiming/movement destinations, predictive bomb-radius guides, story/quest/mission-board markers, generic reward orbs, closed-gate dots, dodge wire sphere, occlusion outlines, exit beam/rings/sphere and its HUD arrow. Debug collision/path shapes require both helpers ON and the existing debug control. The exit's visible text/button remains usable when the arrow is hidden.

Physical models, lock markers, lantern light, bullets and their trails/tethers, fuses, explosions, attack warnings, fire/creep, protection effects, health bars and HUD remain visible. The setting changes rendering only; it does not disable dodge, attacks, rewards or navigation.

Native game and input-test builds pass. The existing vegetation/input suite now also checks the real pause button, ON/OFF persistence, v3 migration and malformed flags. A separate actual Game/Renderer check preserves exact state over120 movement steps while toggling helpers, renders real shots/dynamite, checks same-build save, and exercises front-end mouse/keyboard/Apply/Cancel/Escape. See [verification](verification.json), [input log](input-tests.log) and [game/front-end log](game-review.log). Existing Simulation, selected post mesh and full165% balance preset retain their recorded hashes; vegetation remains250%.

[Helpers OFF](helpers-off.png) · [Helpers ON](helpers-on.png) · [Pause toggle](pause-toggle.png) · [Settings](front-settings.png)

The captures use a test harness and do not measure performance. Browser runtime and human appearance acceptance are not claimed. Original saves and the previous executable are preserved. The helper change is not yet committed.

Remaining model work is listed in [the post-batch13 audit](../first-floor-secondary-models/remaining-after-batch13.md), separating intentional retentions, small procedural details, other modes/variants and load-failure fallbacks. No further model replacement is selected by this report.

A fresh normal seed2 main-game review is running, initially paused, with helpers OFF,250% vegetation and the unchanged165% preset. Press Esc to resume, or use the pause button to compare. The separate review save preserves existing campaigns; see [launch record](interactive-launch.json).
