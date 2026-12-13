# Enemy camera/shadow visibility filtering — 13 December 2026

This continues the committed pose-cache checkpoint `6f0a0d34`. The renderer now
skips animated asset models only when neither their complete animation envelope
nor its extrusion away from the sun can intersect the camera view. Enemy AI,
combat, collisions, animation clocks and room activation remain unchanged.

**Result: the Windows entrance improves from 116.1 FPS in the preserved
committed pose-cache binary to 180.7 FPS in both filtered repeats, about 56%.**
The live combat view shows little consistent improvement: its preserved baseline
is 132.7 FPS, versus 131.6/138.1 FPS with filtering. Linux and Windows image,
shadow, resize, state and existing GDS regressions pass. The user subsequently
requested the current-work checkpoint: implementation, tests, evidence and the
initial overrides proposal are committed as `eaf6ea36`. No push was requested.

## Measurements

Native Windows Release, Ryzen 5 5600X / RTX 4070 Ti SUPER. Sixteen sequential
runs completed 420 sampled frames each, excluding 120 warmup draws.

| Workload, same executable with pose cache ON | Visibility OFF | Visibility ON |
| --- | ---: | ---: |
| Live entrance, two repeats | 117.4 / 113.9 FPS | 180.7 / 180.7 FPS |
| Live room 3, two repeats | 133.1 / 133.5 FPS | 131.6 / 138.1 FPS |
| Room 3, identical fixed simulation steps | 131.3 FPS | 134.2 FPS |
| Room 3, identical frozen state | 137.8 FPS | 149.7 FPS |

The preserved committed control binary reruns at 116.1/132.7 FPS for entrance/
combat. These differ from the preceding profiling session's absolute timings;
the new same-session controls are the appropriate comparison. Live measurements
include desktop/driver variation and time-dependent enemy motion. No reliable
large combat-room FPS gain is claimed. The fixed-step pair has exactly matching
initial and final expedition hashes across 420 identical updates (7.614 →
7.453 ms/frame). The frozen pair also preserves identical complete state.

At the entrance, animated asset models/deformations fall **29 → 10**. In the
live combat view they fall only **25 → approximately 23**, explaining the smaller
benefit. The conservative test deliberately retains uncertain shadow contributors
and does not remove models merely because cliffs might obscure them.

Detailed cached/filtered animation sampling plus deformation costs 0.943 ms at
the entrance and 2.751 ms in room 3. Rendering submits in 4.403/6.481 ms in those
detailed runs. Instrumented timings are attribution, not headline FPS controls.
Remaining CPU skinning accounts for substantial work, especially in combat.
The user explicitly chose to retain CPU deformation after discussing GPU
skinning. No GPU conversion is selected; keep the cache and visibility filtering.

## Geometry and shadow guarantees

`SkinnedModel` computes a conservative envelope at load time. For every joint,
it bounds clip-local translation lengths and component scales, composes these
along the skeleton, and includes the furthest influenced vertex transformed
through the inverse bind matrix. Nonnegative skin weights are bounded by their
maximum sum; bones without influenced vertices are also included for joint
effects. The envelope covers interpolated clips and the humanoid joint tilts.
Ordinary locomotion uses the same idle/walk clip slots as its renderer; special
controllers use all clips. Invalid envelopes retain the original rendering path.

`EnemyModels` transforms that envelope with the existing placement rules,
including champion/shrink scale, flight, lift, grounded boss recentring,
root-anchored bosses, burrowing offsets and headless neck effects. An outward
numeric tolerance covers matrix/grounding rounding. No per-frame pose sampling,
vertex deformation or GPU upload is required to calculate these bounds.

`ActorVisibility` uses the actual perspective/orthographic camera and render
aspect ratio. Its six-plane tests reject only boxes that cannot intersect the
view. A 64-pixel guard band exceeds the current quarter-resolution bloom,
antialiasing and outline support. The shadow test intersects those planes with
an indefinitely extruded box along the sun's shadow direction, padded by one
world unit for the existing 4×4 shadow filter and rounding. It assumes no ground
height. False positives are deliberately retained, including offscreen casters
whose rays might reach a visible receiver at any height.

The existing 65-unit room selection remains the outer set. All loaded model
identities and procedural rendering are preserved; the new filter removes only
irrelevant asset draws and their attached neck-effect/outline pose requests.
Static mounted guns and unsupported bounds fail open. There is no scene-depth
occlusion heuristic and no current-room-only shortcut.

## Validation and method

The graphics suite adds envelope containment checks for the existing 28 actors
and 11 animated slots, plus an explicit offscreen shadow caster. Removing that
caster demonstrably removes a visible shadow; enabling filtering preserves the
image exactly. A second, irrelevant caster produces no deformation and no image
change. Full-game comparisons cover entrance, combat and boss rooms across two
camera angles, two zoom factors and both helper states (24 cases), then three
window sizes including a tall aspect ratio. Existing pose-cache, reload, overflow,
moving-frame and actual GDS visitor/control/tuning/FPS checks remain in use.

An initial envelope assertion caught subpixel rounding at a grounded boss's
minimum Y. The outward tolerance fixes the bound itself; the exact comparison
was not weakened. Initial failed evidence remains in the raw directory.

Both platforms pass all 24 full-scene comparisons exactly: 274 actor exclusions
and 58 shadow-only retentions accumulated across these camera cases. They also
pass exact images/state at 960×600, 900×1100 and 1920×1080. The independent
offscreen caster witness produces a visible spider shadow and remains identical
with filtering enabled. Existing model-cache/120-step moving-render checks and
the complete GDS visitor/control/tuning/FPS suite pass on both platforms.

Benchmarks use the preceding cache harness with the cache always ON and a
same-binary visibility OFF/ON switch. Warmup is 120 static draws followed by
420 sampled frames. Live runs retain ordinary health/AI/audio; fixed-step and
frozen pairs compare identical gameplay states. Detailed CPU/GPU scopes are
inclusive and are not additive; GPU query intervals may contain CPU submission
gaps. Default graphics remain 1440×900, 165% zoom, 250% vegetation, helpers OFF
and four-sample MSAA. No graphics, balance or assets are reduced.

Raw binaries, captures, logs and CSVs:
`C:\Users\bohus\AppData\Local\Roughshod\short-dev-visibility`.
The preceding executable/control binaries are retained in `before/`; earlier
profiling evidence and frozen GDS packages remain separate and preserved.
Run the updated `deathward_pose_cache_tests` and `deathward_gds_tests` on a
graphics-capable desktop. `build.py`, the emitted `build.cmd`, `batch.ps1` and
`summarize.py` reproduce the Windows comparisons without modifying production
source for instrumentation. The later requested checkpoint is recorded above;
raw binaries and captures remain outside Git.

`verification.json` confirms all 229 protected model/GDS inputs and 365 prior
profiling artifacts remain exact, all 16 runs complete, and both paired-state
checks pass. The tested implementation hashes match the final source and Windows
staging. A fresh native Windows handoff is open with `--short-dev --fps-cap uncapped`;
its window responds and WASAPI initializes. Human appearance acceptance remains
pending.
