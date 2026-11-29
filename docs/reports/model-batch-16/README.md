# Batch16 — surgeon, treatment counter and medical kit

**Retired at the user’s request, 2026-11-29.** The surgeon and both custom services have been removed from active gameplay. These candidates and selected assets are retained for possible future art use. The following integration/selection record is historical; see [removal status](../surgeon-removal/README.md).

Prepared 2026-11-29 after the user selected returning to the proposed game-model batch. **B/A/A selected by the user.** The models were integrated and technically checked, then removed from active gameplay at the user's request before appearance acceptance. That historical validation is recorded in [integration/README.md](integration/README.md). The original A/B comparison is retained below. The accepted trailer remains preserved in `c6778b08`; accepted shooting remains in `16855686`.

This batch originally replaced the existing Field Surgeon service, allocated from the fourth displayed floor onward (zero-based floor index 3). It was separate from the bounded opening-floor pass. Both that presentation and its procedural fallback are now removed.

## Selected models and original alternatives

| Existing role | A | B | Recommendation |
| --- | --- | --- | --- |
| 1. Surgeon | Frontier Salesman, original top hat and coat | Western Businessman, original shirt and waistcoat | **B** — clearer working-practitioner silhouette |
| 2. Treatment counter | Frontier plain field table | Western Town wooden desk | **A** — lighter field-treatment setting |
| 3. Medical kit | Compact Western Town suitcase01 | Larger Western Town suitcase02 | **A** — compact supplies case |

User selection: **B / A / A**. Both counter previews show case A only to make the furniture comparison consistent; the final combination follows the user's independent choices.

![Actual owned-model candidates](candidates/candidates.png)

[Side views](candidates/side.png). The historical preview caption “floor 3+” refers to internal indexing; the service first appears on displayed floor 4. These are native Raylib renders using `SkinnedModel`, `StaticPropModel`, `MissionLighting` and the game font, not concept images.

No dedicated doctor was found in the inspected PolygonWestern and PolygonWesternFrontier character sets. Both character options are explicitly proposed civilian adaptations, retaining their original bodies, clothes and prefab atlas. A small cream/teal medical badge on each case is an authored role cue, not an asset claimed to come from the packs. Bottle and cup are complete owned props. None of these choices grants an item effect or changes the service menu.

## Geometry, provenance and scope

- Eight candidate meshes: two full skinned characters and six intact static prefabs (two counters, two cases, bottle and cup).
- All original body/prop faces and source UVs remain. The humanoids reuse the established named Idle/Walk rig. The established converter normalizes weights, limits skin influences to four and removes Unity vertex-mask attributes; it performs no neck cut. The two outputs retain 2,088 and 2,042 triangles. Details, original FBX/atlas/prefab hashes and the small discarded-weight fractions are in [characters.json](candidates/characters.json).
- Complete static prefab parts, transforms, original bounds, uniform fitting and hashes are in [provenance.json](candidates/provenance.json). The table is turned 90 degrees before fitting. It measures about 2.10 × 0.80 × 1.40; the desk about 1.66 × 0.75 × 0.85 (width × height × depth). The table is deeper than the old procedural counter. Final live placement, approach clearance and service interaction still require integration checks; preview bounds are not collision acceptance.
- Characters are shown standing at 2.2 height. Medical cases rest on each counter's top in the preview. Cases have separate close-up cameras for readability; they are not human-sized in the game.
- The first inspected round table was too small for the arrangement and was replaced with the full Frontier table. Final A/B files below are the retained candidates.

## Historical candidate verification and reproduction

[Verification](candidates/verification.json) records six static ground/bounds checks, 20 bounded character animation samples and 12 final lit front/side views. Original and runtime triangle counts agree. The native preview build passes. Both final sheets were visually inspected for framing, grounded furniture and supported medical props.

At the candidate-only checkpoint, the protected-input comparison preserved 23 existing inputs, including the production executable, renderer/game/simulation sources, scene packs, existing model assets, revolver audio, complete 165% preset and visual settings. Current game vegetation remains 250% and optional helpers remain off. Preview-only work does not require a gameplay regression run, and no gameplay acceptance is claimed.

From the repository root:

```sh
/tmp/deathward-blender/blender --background --threads 2 --python-exit-code 1 \
  --python docs/reports/model-batch-16/candidates/export.py
python3 docs/reports/model-batch-16/candidates/run.py
# Historical candidate verification uses its pre-integration baseline.
# Current removal validation: python3 docs/reports/surgeon-removal/verify.py
```

The export script uses the retained Town/Frontier scene GLBs and original character packs under `/mnt/c/Users/bohus/My project/Assets`. Candidate GLBs go only to `/tmp/deathward-model-batch-16`; they are regenerable, not installed production assets. The native preview runner links the existing build objects into a separate temporary executable. Original Unity character/material/texture provenance is retained; keep access to the owned packs to regenerate after temporary-file cleanup.

## Next steps and remaining work

B/A/A selection is historical. See [integration/README.md](integration/README.md) for the former live-game validation and [removal status](../surgeon-removal/README.md) for current behavior. The surgeon-specific acceptance workflow is cancelled; the removal and archived art are included in the user-requested checkpoint. The old expedition save-compatibility fixture, other unselected visual variants, full native parity, browser/cross-build coverage and deferred optimization remain open.
