# Model batch10 — pills, Temperance and poop

Accepted batches08–09 are committed as **`4046e367`**. On 2026-11-24 the user selected **A / A / keep existing**. The square medicine flask (all13 colour identities) and pale two-cup Temperance card are now integrated in the main game. **Existing poop and remnants remain unchanged; neither replacement candidate is enabled.** Build, two focused suites and actual Game/Renderer checks pass. The user accepted the combined main-game appearance review on 2026-11-29 ("nice I love ti!"); [acceptance is recorded](human-acceptance.json). This accepted batch is included in the requested checkpoint. See [integration and controls](integration/README.md) and [recorded selection](selection.json).

The original candidate sheet and provenance below remain as decision evidence.

![Six model choices](candidates/candidates.png)

| # | Existing role | A | B |
| --- | --- | --- | --- |
| 1 | Held pills | Owned square medicine flask: Town Bottle06 with colour bands | Owned slim medicine vial: Town Bottle07 with colour bands |
| 2 | Temperance card | Owned Card02 body with authored pale paper, XIV and two cups | Same owned card body with authored dark paper, XIV and blood drop |
| 3 | Poop and remnants | Three overlapping owned DustPileSmall01 meshes adapted to brown manure, with small mesh crumbs | Explicitly authored faceted coiled poop with a grounded base and small crumbs |

**Historical candidate recommendation: 1A / 2A / 3B (superseded by the user’s A/A/keep-existing selection).** The square flask has more space for colour identification, the pale two-cup card gives Temperance a distinct visual identity, and the custom coil reads most clearly as poop. **3B is a custom mesh, not an asset-pack model.** If retaining pack geometry is the priority for this family, choose3A. The source catalog search did not find a literal pill or poop mesh; the bottle/mound candidates are openly labelled adaptations, not claims about original pack semantics.

[Medicine details](candidates/medicine-detail.png) · [Temperance details](candidates/temperance-detail.png) · [Poop and remnant details](candidates/poop-detail.png) · [Original source inspection](candidates/inspection.png).

## Preserved integration boundaries

- **Pills:** retain the seeded13-colour identity map, two-tone and spotted distinctions, unknown/identified state, held slot, use/drop controls, source outcomes, stat/health effects, shop prices, birth/collection clocks and persistence. The previews use the existing blue/white colour2 as an example. All13 colour/spot variants are now integrated; production colour2 preserves the original white/blue ordering. A bottle is consumed through the current pill controls; it does not become an automatic healing potion or a permanent health upgrade. Bottle06/07 avoid reusing the existing accepted health-up Bottle05 and provision Bottle01/02/04 silhouettes.
- **Temperance:** keep the same card identity, XIV name, shared pill/card slot, use/drop controls, shop offer and single-use blood-machine spawning. Preserve the existing machine, donations, prices, rewards and saving. The original diamond-pip face is replaced by explicit authored face art; XIV/TEMPERANCE use the game's DeathWard Display font, converted into editable mesh geometry. Both sides are decorated; no new card effect is implied.
- **Poop:** retain `DungFootprintScale=1.3125`, `DungHeightScale=1.05` and `DungRemnantFootprintScale=.70`. The candidates match the accepted source414 sample width/depth1.28938 and height1.155. The example crumbs are only about.044 high and remain separate. The user retained the existing geometry, shared bounds, health-dependent damaged presentation and nonblocking destroyed remnants; no candidate integration is required. Do not change placement, shot/contact collision, durability, rewards, fly interactions, source content or accepted doorway access.
- Keep the entire user preset,165% zoom, controls, source balance, unrestricted staged Apply, retry and same-build live saves. No new tunables, pool expansion, gameplay parity work or optimization is selected by this art continuation.

The two selected model families are integrated and checked; the combined main-game review is now scoped human-accepted. Candidate geometry checks are distinct from the integration evidence and human acceptance.

## Provenance and checks

`candidates/inspect-export.py` exports14 complete original prefabs from the retained Town GLB/manifest: seven bottles, three cards and four dust piles. The original shapes/materials were visually inspected before making the six choices. Bottle06/07 were chosen for clear differences from existing upgrade props; Card02 provides the complete card body; the flatter dust pile is an explicit manure adaptation. Original source01/02 card pips and source03 picture art are visible in the inspection sheet and are not being misrepresented as Temperance artwork.

`candidates/export.py` produces eight meshes in `/tmp/deathward-model-batch-10`: two bottles, two cards, two intact poop options and two remnant options. Owned bodies retain their source geometry; bands, card symbols, frames and lettering are authored additions. The mound reuses three whole source meshes with brown materials; the coil and its crumbs are authored geometry. The final coil includes a broad ground-contact base and corrected outward face winding.

`candidates/provenance.json` and `inspection-provenance.json` retain source/prefab/part and output hashes. `render.cpp` uses the actual game model loader, lighting and font to show12 front/side views, including both remnant states. Bounds/ground checks pass and the final screenshots were inspected. The candidate-stage `verification.json` records unchanged production inputs at preview time; the later integration intentionally changes the renderer and executable. Current retained-input and gameplay checks are in [integration/verification.json](integration/verification.json). Human appearance acceptance is recorded separately; no browser or exhaustive mechanics acceptance is claimed.

```sh
/tmp/deathward-blender/blender --background --threads 2 --python-exit-code 1 --python docs/reports/first-floor-model-batch-10/candidates/inspect-export.py
python3 docs/reports/first-floor-model-batch-10/candidates/inspect.py
/tmp/deathward-blender/blender --background --threads 2 --python-exit-code 1 --python docs/reports/first-floor-model-batch-10/candidates/export.py
python3 docs/reports/first-floor-model-batch-10/candidates/run.py
```

Still unfinished: other unselected procedural families and full first-floor parity/cross-build gaps. Existing poop is deliberately retained. The user requested the accepted checkpoint and next candidate batch. Optimization remains deferred.
