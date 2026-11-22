# Model batch04: Mom's Eye and friendly flies

The user accepted batch03's medicine case, rope and skull ("nice, look goo, next please!"). That scoped trio is committed as `d29e83fa`. The user then selected **A/A/A** for this batch: eye lamp, defensive bumblebees and smaller blue honeybee helpers. Main-game integration and developer checks pass; the user accepted the main-game appearance and interaction check; [current implementation and checks](integration/README.md). Candidate evidence below is retained as the selection record.

![Actual owned-model candidates](candidates/candidates.png)

| Existing identity | Recommended A | Alternative B | Required integration |
| --- | --- | --- | --- |
| Mom's Eye55 | E-A Town oil lamp | E-B Frontier framed keepsake | Add a readable eye/rear-shot cue and replace the incorrect onion fallback across supported item displays. Preserve the existing backward-shot effect and item name. |
| Halo of Flies10 | H-A animated bumblebee pair | H-B animated honeybee pair | Fit both the collectible display and actual defensive orbitals. Preserve orbit paths, shot interception, ownership and saved state. |
| Blue-fly attack helpers | B-A smaller animated honeybee | B-B smaller animated bumblebee | Fit the existing helper actor and add clear blue identification. Preserve acquisition, targeting, damage and consumption. |

Recommendation: **A/A/A**. The lamp has a clear silhouette, and using the rounder bumblebee for defense and smaller honeybee for attack distinguishes the two helper roles. This is a visual recommendation, not a claim that the original props represent an eye or that the pictured yellow bees are blue.

## What the preview establishes

The sheet uses the actual retained models, original materials/textures, shared C++ model loaders, game font and game lighting. The lamp includes both original parts and their complete transforms. Both insects have57 joints and the existing `Attack`, `Death`, `Fly`, `IdleA` and `IdleB` clips. Ten unique clips were sampled at five phases each, repeated in the two preview configurations per insect:20 loaded-clip evaluations/100 bounded pose samples. Twelve lit views load and render successfully; the combined and detail images were visually inspected.

[Lamp/frame detail](candidates/eye-detail.png) · [defensive pair detail](candidates/halo-detail.png) · [attack helper detail](candidates/blue-flies-detail.png).

The colored ground rings are **preview role markers only**. They are neither production effects nor changed collision areas. Friendly coloring, final scale, orbit/attack animation anchoring and the eye cue remain integration work. Reusing enemy insect meshes requires a deliberate friendly palette; multiplying their yellow textures by blue is not sufficient to produce reliably blue helpers. Keep original shared assets unchanged and isolate any selected ally appearance from enemy materials.

No production mappings, model bytes, gameplay values, presets or active review saves changed for this preview. Static candidates are reproducibly exported under `/tmp/deathward-model-batch-04`; [source provenance](candidates/static-provenance.json) and [verification](candidates/verification.json) record the inputs and outputs. Candidate output geometry is not committed as runtime content before selection.

```sh
/tmp/deathward-blender/blender --background --threads 2 --python-exit-code 1 --python docs/reports/first-floor-model-batch-04/candidates/export.py
python3 docs/reports/first-floor-model-batch-04/candidates/run.py
```

## Next and unfinished

Selected E-A/H-A/B-A. The verified combined main-game check is open at the retained165% zoom. Scoped human acceptance is recorded in `human-acceptance.json`; this batch is committed as `f9b79ac9`. The subsequent [BOGO Bombs, Breakfast and Steam Sale batch](../first-floor-model-batch-05/README.md) is integrated and human-accepted as A/B/A.

Batch01 mounted-gun/Miner01 appearance acceptance and its commit remain separate and pending; Cape buffalo is already accepted. Other collectible art, recorded Whip content-fingerprint/Bobby seed-witness/Charger23.3/canyon-shadow failures, broader performance/web checks, cross-build save migration and full native/first-floor parity remain open. This visual batch does not select additional parity mechanics.
