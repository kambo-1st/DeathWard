# Batch12: webs, reward pedestals and other physical bombs

2026-11-29. **A/A/A integrated and scoped human-accepted. Included in the requested checkpoint.** The accepted rock/spike/plate batch is committed as `c5b615a5`. The user selected **1A / 2A / 3A** ("Sorry do A/A/A"): retain the web, use the cut stump and use TNT bundles. See [integration evidence](integration/README.md).

![Six choices](candidates/candidates.png)

| Role | A | B | Recommendation |
| --- | --- | --- | --- |
| 1. Slowing web | Keep the actual current web | Two owned rope coils arranged as a snare | **A**: clearest existing cue. No literal web mesh was found in the retained-pack search. |
| 2. Reward pedestal | Complete cut tree stump | Complete flat stone | **A**: distinct frontier prop with a readable cut surface. |
| 3. Other physical bombs | Three owned TNT components, tied together | Complete compact TNT barrel | **A**: distinguishable from the accepted explosive scenery barrel. |

The accepted ordinary player/loose-pickup single dynamite stick stays. Row3 proposes a shared style for the other already-rendered physical bomb bodies, not a replacement for abstract warnings, beams or explosions. No new enemy or producer is enabled by these previews.

Details: [web front/side](candidates/web-detail.png), [pedestals with an item](candidates/pedestal-detail.png), [empty pedestals](candidates/pedestal-empty.png), [bomb front/side](candidates/bomb-detail.png), [five bomb payload cues per style](candidates/bomb-payloads.png). The existing bulb item is shown only for scale; the final ordinary hover transform stays in the main-game renderer.

## Sources and adaptations

Eight complete prefab exports were inspected in [the source sheet](candidates/inspection.png). [Source provenance](candidates/inspection-provenance.json) retains pack/manifest hashes, original placement parts and transforms. [Candidate provenance](candidates/provenance.json) records every output hash, source, bounds and adaptation.

- **1A** draws the existing Renderer web strands directly. It is retained authored geometry, not a newly found pack mesh.
- **1B** uses two complete 296-face Town `SM_Prop_Rope_01` bodies, rotated/overlapped and flattened to a 1.6 × 1.6 × .065 sample. It is explicitly a rope-snare substitution. Original rope material remains.
- **2A** uses all74 faces of Frontier `SM_Env_TreeStump_01`; **2B** uses all78 faces of Frontier `SM_Env_RockFlat_01`. Both are grounded, fitted to height.7 and contained within the existing radius1 eight-sided pedestal planes. This preserves the collision envelope for future integration; it does not claim the organic mesh surface exactly matches that envelope.
- **3A** reuses three complete 72-face original TNT components from the accepted batch09 derived stick. Its previous added fuse is omitted. Bindings, one new assembly fuse and payload paint are authored adaptations; the owned body faces are retained.
- **3B** retains the complete784-face Frontier `SM_Prop_Tnt_Barrel_01` body, with payload paint, dark hoop paint and an added fuse. Normal body size is .56 × .56 × .57 before fuse/cues.
- Both bomb families preview ordinary charcoal, red Super Troll, orange Hot with a static flame cue, blue Sad with paired marks, and low burgundy Brimstone with a red directional cross. The low variants compress the complete bodies; they are not original pack proportions. Runtime flame motion, fuse spark, carrying/flight and final per-producer fitting remain integration work.

The taller splintered stump, open half-barrel and stool were inspected but omitted as pedestal choices. The upright Rope03 loop was less suitable for a ground slowing tile.

## Scope to preserve after selection

| Path | Existing behavior and integration boundary |
| --- | --- |
| Sacrifice web | Keep the current site visibility, contact extent, slowing and destroyed removal. It remains nonblocking; no added damage or snare mechanics. |
| Power/reward/boss pedestals | Keep position, eight-sided collider, item hover, reward availability and spent/empty-body rules. Preserve collectible/active swaps and shared lit/shadow passes. |
| BossCharge | Fit the chosen body to the existing position, rotation and secondary scale. Preserve fuse, spark, kicked cue, countdown and blast warnings. Ordinary PlayerDynamite is excluded. |
| Supplied bombs | Preserve pickup, carried and thrown states, actor position/height, pickup cue, fuse state and warning rings. |
| Enemy physical bombs | Preserve bag/Troll size and variant cues, Hot/Sad/Brimstone identity, source motion and fuse. No spawn/payload rule changes. |
| Warning/effect-only paths | Keep delayed blast markers, detonated Hot fire, Brimstone beams and other nonphysical attack warnings procedural. They do not gain bomb bodies. |

Some bomb producers are outside the supported first-floor roster. A preview of their visual style does not enable them or certify native parity. Other unselected visual families, browser coverage, full native first-floor parity and cross-build saves remain unfinished. Optimization stays deferred.

## Verification and reproduction

[Verification](candidates/verification.json):13 exported candidate hashes, eight source exports, recorded complete-body/component counts, pedestal-plane assertions, grounded runtime bounds and26 lit renders pass. All seven sheets were visually inspected. The26 renders include12 base front/side views, four empty pedestal views and ten payload views; the ordinary bomb view is repeated in the payload sheet.

All18 recorded inputs match the pre-work snapshot, including production source/executable, source packs, accepted single TNT model and the complete165% preset. No gameplay suite is claimed for candidate-only work. Candidate meshes and harness binaries live in `/tmp`; editable recipes and rendered evidence remain here.

From the repo root, with the existing native build and Blender available:

```sh
/tmp/deathward-blender/blender --background --threads 2 --python-exit-code 1 --python docs/reports/first-floor-model-batch-12/candidates/inspect-export.py
python3 docs/reports/first-floor-model-batch-12/candidates/inspect.py
/tmp/deathward-blender/blender --background --threads 2 --python-exit-code 1 --python docs/reports/first-floor-model-batch-12/candidates/export.py
python3 docs/reports/first-floor-model-batch-12/candidates/run.py
python3 docs/reports/first-floor-model-batch-12/candidates/verify.py
```

Selection is complete. The user accepted the main-game handoff and requested the checkpoint plus continuation. Next: audit remaining visual scope. The verification above records the historical candidate-only stage; production integration has its own evidence.
