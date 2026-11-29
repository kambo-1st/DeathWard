# Batch15: tutorial, story and town props

Batch14's cup/token, dropped miner hat and shop debris have scoped human acceptance. Continuing the replacement audit now reaches existing tutorial/story/hub props, **outside the ordinary first-floor pass**. The user selected **A/A/A**. The selected models are now enabled; see [integration and verification](integration/README.md). The user accepted the combined appearance handoff; see [scoped acceptance](human-acceptance.json). This batch is included in the requested checkpoint. The comparisons below preserve the earlier candidate stage.

![Three model choices](candidates/candidates.png)

[Side views](candidates/side.png) show the same six options. Recommend **A/A/A**.

| Existing role | A | B |
| --- | --- | --- |
| Survey records case in the tutorial | Complete owned Suitcase01 with owned Map02 | Complete owned Suitcase02 with the same map |
| Story evidence display | Owned map and a grounded owned revolver for Dry Creek | Keep the current low box, paper and procedural evidence |
| Town mission board | Complete owned MessageBoard, including its original notices | Keep the current single post and blank paper panel |

The cases and map are explicitly assembled for this role; the pack does not supply a named survey-records prefab. Both cases are laid on their broad sides and fitted uniformly, preserving their complete geometry. The map is curled, so its vertical relief is retained rather than flattened. The Dry Creek revolver rests beside the map on the ground. This does not grant a weapon or change the evidence interaction. Railway Cutting's spent-shell cue and the other story site's survey markings still need distinct presentation during integration; the preview is the Dry Creek example only.

All five meshes come from the retained Town pack: `SM_Prop_Suitcase_01`, `SM_Prop_Suitcase_02`, `SM_Prop_Map_02`, `SM_Prop_MessageBoard` and `SM_Wep_Revolver_01`. The exporter preserves the complete selected prefab assemblies, source faces, UVs, materials and relative part transforms. [Provenance](candidates/provenance.json) records source/output hashes and fitting. No new bitmap art is used. Noticeboard lettering is original pack texture content, not newly authored mission text.

[Verification](candidates/verification.json) covers five native-loaded meshes, fitted bounds/ground contact, twelve lit views, full source face counts, and18 unchanged source/production/settings inputs. The game binary, full165% preset,250% vegetation and helpers-OFF preference remain unchanged. These isolated previews do not establish live scene placement or human acceptance.

After model selection, integrate the shared lighting/shadow presentation while preserving the existing click targets, interaction distances, walkability and quest state. Check survey recovery/read-letter/revisit, all existing story evidence variants, and the mission board in each supported hub with correct ground height and facing. Then provide one combined main-game review before acceptance and commit. The thin owned board also needs its mounting and visibility checked at the actual hub locations.

Other remaining scope includes the later-floor surgeon/table, unaudited enemy/familiar variants and legacy/custom paths. Previously retained poop, webs and lock, approved authored hearts, visual effects and load-failure fallbacks remain separate. This batch adds no new rooms, mechanics or parity claims. Optimization stays deferred.

Reproduce from the repository root:

```sh
/tmp/deathward-blender/blender --background --threads 2 --python-exit-code 1 \
  --python docs/reports/model-batch-15/candidates/export.py
python3 docs/reports/model-batch-15/candidates/run.py
python3 docs/reports/model-batch-15/candidates/verify.py
```

Editable recipes and images stay here; generated candidate GLBs are under `/tmp/deathward-model-batch-15`. A/A/A is selected, integrated and scoped human-accepted. The checkpoint includes the retained validation evidence and records the open legacy save-compatibility failure. Next proposed work is owned-pack candidates for the later-floor surgeon, treatment counter and medical kit; it is not selected yet.
