# Model batch03: collectible candidates

The user selected continuation after accepted batch02 commit `84afa24d`. The user then selected **A/A/A**. The medicine case, coiled rope and cattle-skull relic are now enabled through their main-game pickup consumers. [Integration, review and checks](integration/README.md). The user accepted the main-game trio ("nice, look goo, next please!"); commit `d29e83fa` records that scoped acceptance. The candidate evidence below is retained.

![Actual owned-pack choices](candidates/candidates.png)

| Existing item | Recommended A | Alternative B | Integration requirement |
| --- | --- | --- | --- |
| Mom's Coin Purse195 | P-A compact leather medicine case, complete lid/body | P-B cloth pouch | Keep four-pill acquisition; use the same model in shop and spawned collectible paths. Case needs a subtle medical/pill cue; pouch also risks confusion with grab bags. |
| Whip Worm trinket27 | W-A coiled rope01 | W-B upright rope03 | Keep the Shot Speed modifier and drop/swap behavior. Rope01 is only0.05 high at preview scale; its final angle/tint must remain readable at165% zoom. Rope03 is narrow edge-on. |
| Cricket's Head4 | C-A cattle-skull relic | C-B mounted moose trophy | Keep damage/bullet-size behavior. Fit the pickup to the pedestal and spawned collectible paths; retain readable horns/face at gameplay scale. |

Selected: **P-A / W-A / C-A**. Labels describe the proposed visual; item identities, names, effects, selection, controls and saved presets remain unchanged. This is a static collectible proposal; the selected enemy models are unchanged.

[Case/pouch detail](candidates/purse-detail.png) · [rope detail](candidates/rope-detail.png) · [relic detail](candidates/relic-detail.png) · [remaining visual audit](visual-audit.md).

## Evidence

All six exports use retained Town prefabs with original mesh/material/UV content and complete instance transforms. The suitcase includes its lid. Prefab names, source/output hashes and parts are in `candidates/static-provenance.json`; candidate GLBs stay under `/tmp/deathward-model-batch-03`. No production asset was overwritten. The actual shared model loader and game lighting render twelve fitted front/side views; all load/bounds checks pass. The combined sheet was visually inspected. These checks do not establish final gameplay scale or actor acceptance.

```sh
/tmp/deathward-blender/blender --background --threads 2 --python-exit-code 1 --python docs/reports/first-floor-model-batch-03/candidates/export.py
python3 docs/reports/first-floor-model-batch-03/candidates/run.py
```

## Earlier batch and remaining work

A fresh paused main-game review of the mounted gun, accepted buffalo and seated miner was opened with the original165% preset, three hearts and20 labelled test coins. Its snapshot was verified through the actual Game save/resume path; launch metadata is in `../first-floor-model-batch-01/completion-review/interactive-launch.json`. The window subsequently closed cleanly and its save is retained. Gun/Miner01 acceptance and that batch's commit remain pending; a human question is open. Batch02 coffin/pump/eagle is accepted and committed.

Next: [batch04 owned-pack choices](../first-floor-model-batch-04/README.md) for Mom's Eye, orbiting flies and blue-fly helpers are ready; selection/integration are pending. The earlier batch remains separate. Other collectibles, Mom's Eye's incorrect onion fallback, remaining helper-fly visuals, earlier recorded regression failures, performance/web/native parity and cross-build save migration remain unfinished. No new parity mechanics are selected here.
