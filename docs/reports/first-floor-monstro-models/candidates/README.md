Historical candidate comparison. **A was selected and integrated**; see [the current delivery report](../README.md).

# Monstro: owned asset candidates

The user accepted the integrated bumblebee Duke on 2026-11-22 ("ok, continue") and selected the next proposed Monstro asset comparison. No Monstro model replacement is selected or enabled yet. The accepted preset still selects Duke; candidate preparation does not alter it or the running game.

![Actual owned models in idle and existing action poses](pack-candidates.png)

| Choice | Owned asset | Existing clips and fit |
| --- | --- | --- |
| **A — Wild boar (recommended)** | `assets/animals/boar.glb` | Strong frontier silhouette with a bulky body and tusks. Twenty exported clips, including Attack and alternate locomotion takes. No jump or spit clip: the existing attack can provide a windup, while jumping needs a pose adaptation driven by the retained controller. |
| **B — Grizzly bear** | `assets/animals/bear_grizzly_wild.glb` | Heavier body and existing AttackBite/AttackSwipe cues. Seven exported clips. No jump or spit clip; fitting the leap and landing still requires adaptation. |
| **C — Brown rabbit** | `assets/animals/rabbit_brown.glb` | Distinct oversized rabbit silhouette and existing RabbitJumpUp/RabbitLookOut clips. Seven exported clips. Strongest existing jump-animation option, but no attack/spit clip and a slimmer body with long ears; the volley cue needs adaptation. |

None is a complete animation match for Monstro. The boar recommendation prioritizes the Western boss silhouette; the rabbit is the closest existing jump-clip fit. The actual 98 shipped animal GLBs were inspected for clip names: only the two rabbit variants have RabbitJumpUp; dolphin has SwimJump, and none has a named spit clip. Clip names alone do not establish functional animation acceptance. Source rabbit animation files also preserve Jump Up/Jump Walk; existing assets should be reused before authoring new animation.

## Preview and verification scope

The sheet uses actual owned GLBs, the game's SkinnedModel, MissionLighting and font. Each model has one fixed scale across both poses, fitted to a longest planar idle span of 3.8. Each still is centered horizontally and grounded for comparison; original joint poses remain. The circle is Monstro's unchanged physical radius, **1.84615385**. This is an appearance comparison, not a final collision fit or gameplay jump trajectory.

All **34 exported clips** pass actual animal runtime checks of embedded textures, skeleton compatibility, skinning, blending and independent poses. The preview renderer separately checks all 34 through the enemy-model skinner at clamped start/middle/end. Counts include alternate exported takes, not 34 distinct combat actions. [candidates.json](candidates.json) records source file hashes, clip names/durations and retained boss timings; logs are alongside it.

Reproduce with:

```sh
python3 docs/reports/first-floor-monstro-models/candidates/run.py
```

This builds a separate preview executable under `/tmp/deathward-monstro-candidates`, using current game objects. It does not replace the main executable, edit assets or modify a campaign save.

## Next delivery after choice

Integrate the selected visual for ordinary Monstro20.0.0 and provide a dedicated main-game review. Preserve HP800/radius1.84615385, the short-hop controller, large jump, spit at frame21, large landing at32 and landing volley at34, current projectile origins/admission, collision/intangibility, RNG and source-derived timing. Presentation follows the existing runtime and visual lift; new art must not move or resize the physical boss or fire attacks itself. Preserve eight-direction controls, universal dodge and the accepted player/map/view settings. The dedicated review must not overwrite the user's remembered Duke selection.

Visual choice, integration and human review remain unfinished. Accepted Western/headless/meerkat/Duke work remains uncommitted. Other temporary models, the baseline canyon-shadow regression, broader visual/performance checks, cross-build save migration and unfinished first-floor parity remain separate open work. This candidate comparison does not select another parity difference.
