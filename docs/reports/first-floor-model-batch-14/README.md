# Batch14: beggar details and shop debris

The user selected **A/A/A**. The tin cup and token cue, original miner hat and low owned plank debris are now integrated. See [the main-game review and verification](integration/README.md). The user accepted the combined main-game appearance check on2026-11-29 (“ok, nice continue!”); included in the requested continuation checkpoint. Accepted batch13 remains committed as `6a70a5ea`; the previously requested visual-helper toggle is included in the checkpoint with its own verification record. The comparisons below preserve the candidate-stage evidence.

![Front views](candidates/candidates.png)

[Side views](candidates/side.png) show the same six choices from another angle. These are enlarged lit previews; hand attachment and ordinary gameplay presentation are shown in the integration report.

| Role | A | B | Recommendation |
| --- | --- | --- | --- |
| 1. Beggar cup and brief token cue | Complete owned cup with an explicit opaque tin finish, plus the already accepted gold token | Current procedural cup and gold sphere | A |
| 2. Hat left after the beggar is destroyed | The hat component from the accepted Miner01 model | Current procedural hat | A |
| 3. Destroyed shop's wooden remnants | Complete owned plank assembly fitted low | Current three plain wooden blocks | A |

## Provenance and fitting

- **Cup:** Town `SM_Prop_Cup_01`, all64 original faces, UVs and original material retained in the candidate GLB. Its source material is transparent glass; the candidate renderer deliberately applies an opaque gray tin finish. This is a material adaptation, not an unchanged source appearance. Uniform fitting stays within the previous0.28×0.165×0.28 envelope; the resulting body is narrower than the old cup.
- **Token cue:** existing accepted `coin-1.glb`, all256 faces, uniformly reduced to a0.13 maximum span. It replaces only the brief visual sphere in the existing `PayPrize`/`Nothing` phases if selected; it is not a new collectible, payment or payout mechanic.
- **Hat:** the complete separate upper component of the existing `miner_01.glb`,97 welded position keys/190 original faces. Connectivity is used only to classify the component; original render vertices, UV seams and material remain. It is detached as a static remnant and uniformly fitted inside the previous0.76×0.25×0.76 envelope. It is not a newly authored hat or a replacement for the worn miner model.
- **Debris:** Frontier `SM_Prop_Quarry_Planks_03`, complete186-face assembly with original UV/material. An explicit nonuniform fit makes it3.0×0.12×0.90, matching the existing overall remnant envelope. The low fallen plank section is a visual substitution for the current three blocks; no intact cart/cover object or new collision is proposed.

Every B option retains the current code-drawn appearance. Poop, webs, the gold lock and other previously retained visuals are separate decisions and are not revisited here.

## Checks and reproduction

The preview executable checks all four loaded meshes against their intended bounds and ground plane, then renders six choices from two angles through the existing mission lighting. The exporter retains exact source/output hashes and source parts in [provenance.json](candidates/provenance.json). [verification.json](candidates/verification.json) records the native preview result and unchanged source/production/settings inputs.

```sh
/tmp/deathward-blender/blender --background --threads 2 --python-exit-code 1 \
  --python docs/reports/first-floor-model-batch-14/candidates/export.py
python3 docs/reports/first-floor-model-batch-14/candidates/run.py
python3 docs/reports/first-floor-model-batch-14/candidates/verify.py
```

Generated meshes/executable are under `/tmp/deathward-model-batch-14*`. Editable export/render recipes, source provenance and comparison images remain here. The candidate-stage work did not rebuild production or alter runtime mappings. The subsequent selected integration is documented separately and preserves gameplay, collision, controls, the complete165% preset and250% vegetation. Broader roster/mode coverage and full first-floor parity remain separate; optimization remains deferred.

A/A/A is now selected and integrated through the normal lighting/shadow/occlusion paths with preserved attachment, fading, saved phases and destruction rules. [The combined main-game review](integration/README.md) is ready; scoped human appearance is accepted; included in the requested continuation checkpoint. Candidate verification records pre-integration hashes and is historical; use the integration verifier against the current production build.
