# Grounded alternatives after skull/rat feedback

**Update:** H-A Frontier bandit + C-A wolf are now [integrated for human review](../grounded-integration/README.md). The candidate-stage notes below are historical; appearance acceptance remains pending.

The user rejected the floating skull and questioned the rat Charger, then selected preparing grounded alternatives ("ok, lets go!"). This revision presents six actual owned-pack models. No replacement choice, production mapping, gameplay value, preset or miner change is made here. Earlier provisional code is preserved; it is not accepted.

![Grounded alternatives](grounded-candidates.png)

| Choice | Role | Model | Assessment |
| --- | --- | --- | --- |
| H-A | Stationary Horf shooter | Frontier bandit | Recommended for a grounded Western sentry. Original character mesh/atlas, different from the player and existing enemy coats. Gun and aim pose still need fitting. |
| H-B | Stationary Horf shooter | Vulture | Clearly grounded, recognizable scavenger. Existing attack motion; emitting a projectile would remain a stylized animal behavior. |
| H-C | Stationary Horf shooter | Yellow snake | Desert creature with a strike. Long thin silhouette is less readable; no coiled idle or projectile-spitting clip. |
| C-A | Charger | Wolf | Recommended. Clear predator silhouette with existing Run/Attack clips. |
| C-B | Charger | Boar | A rush fits the shape, but the same model already presents Monstro. Ordinary size would distinguish it from the boss. |
| C-C | Charger | Goat | Head-first threat, distinct from existing enemies, with Run/Attack clips. It is the actual goat asset, not a claimed bighorn/sheep model. |

Recommendations are **H-A + C-A**, not selections. The bandit is shown in two idle views rather than pretending an unauthored aiming pose is ready. Any human-gun adaptation must fit the existing low projectile origin and collision body, not silently relocate projectiles or change gameplay. Vulture/snake use actual Idle/Attack samples; the Charger detail shows actual Idle/Run samples. Grounding/centering in stills is provisional presentation, not a verified motion adapter.

Larger comparisons: [Horf idle/action](horf-idle-attack.png), [Charger idle/run](charger-idle-run.png). Rings show current0.65/0.6 collision radii. Character height2 and animal longest idle span1.8 are presentation proposals; fixed scale is retained between sampled poses.

## Checks and provenance

The main-game C++ skinner/lighting/font render these six models and validates46 existing clips at five clamped phases:230 bounded samples. This preview check does not establish firing animation, visual acceptance, gameplay equivalence or performance. No full game rebuild/regression rerun is needed for this report-only revision.

`candidates.json` records source paths, SHA256s, actual clip names, limitations and unselected status. The Frontier bandit is the prior candidate export of `Character_Bandit_Male_01`, with original Frontier atlas and compatible Bandit Idle/Walk rig; reproduce it using `docs/reports/first-floor-gaper-models/candidates/export_candidates.py` if its temporary file is absent. Animals use existing runtime GLBs unchanged. No generated bitmap artwork or new runtime assets are used.

Recreate these previews with:

```sh
python3 docs/reports/first-floor-model-batch-01/grounded-candidates/run.py
```

## Remaining work

Explicit model choices for both enemies, then fit the chosen presentation to existing behavior and provide a combined main-game review. Miner01 remains a separate pending visual acceptance. The prior skull/rat integration is provisional and uncommitted; this revision does not reinstate either. Broader model coverage, the unchanged Charger23.3 bot failure, canyon-shadow regression, performance/native parity and cross-build save migration remain open.
