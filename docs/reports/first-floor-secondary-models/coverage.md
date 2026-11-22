# Opening-floor model coverage

Current supported opening-floor source pool plus identified boss/morph/prop/yellow-plate combat producers. Not the complete XML roster, other floors, legacy/test configurations, all variants or full gameplay parity.

The 20 supported source records contain 383 slots and six ordinary combat identities; all six already have accepted pack models. Identified secondary producers expand this bounded combat inventory to 15 identities: 13 now mapped, two still procedural. This is a model inventory, not a first-floor completion percentage.

| Identity | Actor | Current visual | Spawn path | Status |
| --- | --- | --- | --- | --- |
| 10.1.0 | Gaper | Thug01 | ordinary source rooms | accepted |
| 10.0.0 | Frowning Gaper | Thug02 | ordinary source rooms | accepted |
| 11.0.0 | Gusher | matching headless Thug01/02 | Gaper death morph | accepted |
| 11.1.0 | Pacer | matching headless Thug01/02 | Gaper death morph | accepted |
| 12.0.0 | Horf | procedural fallback | yellow-plate ambush | needs candidate choice |
| 13.0.0 | Fly | small muted honeybee | Duke death offspring; other enabled fly producers | accepted |
| 14.0.0 | Pooter | bumblebee | ordinary source rooms; Fly/dung morph | accepted |
| 18.0.0 | Attack Fly | honeybee | ordinary source rooms; Duke; yellow plate | accepted |
| 20.0.0 | Monstro | wild boar | alternate opening boss | accepted |
| 23.0.0 | Charger | procedural fallback | yellow-plate ambush | needs candidate choice |
| 67.0.0 | Duke | large bumblebee | configured opening boss | accepted |
| 85.0.0 | Spider | red spider | pot/keeper offspring; yellow plate; retained Spider encounters | accepted |
| 222.0.0 | Ring Fly | cooler-tinted honeybee | yellow-plate ambush | accepted |
| 244.0.0 | Round Worm | meerkat | ordinary source rooms | accepted |
| 249.0.0 | Full Fly | rust-tinted bumblebee | ordinary source rooms | accepted |

The two remaining combat choices are **Horf12** and **Charger23**, both reachable through yellow-plate ambushes. Show owned-pack candidates before selecting their new silhouettes. Source Dart Fly256 is still unsupported and omitted; adding its art would not authorize its gameplay. Other floors, test/legacy configurations and unselected variants are outside this count.

Separate prop/NPC review remains: the secret-room keeper, coin beggar, blood machine, familiars and collectible symbols use dedicated presentation paths. Some are deliberately authored frontier geometry, so procedural does not automatically mean rejected or temporary. Preserve readable pickup cues while agreeing on replacements. Existing asset-backed chests, keys, shop cart, donation machines, campfire, mine portal, grab bags and batteries remain.

Accepted human visual checks do not certify native actor behavior or full first-floor parity. The user accepted the secondary flies and requested the accumulated Western/headless/meerkat/boss/fly checkpoint; those changes are included in this commit. The existing canyon-shadow regression, broader performance testing and cross-build save migration remain open.

## Next batch of three

The user requested batches of three on 2026-11-22. Proposed next visual batch:

1. **Horf12** — replace the stationary shooter fallback, preserving its firing cue and collision.
2. **Charger23** — replace the rushing enemy fallback, preserving its movement and attack cues.
3. **Coin beggar** — replace the procedural seated traveller with an owned-pack character while preserving payment, prize and departure cues.

Present owned-pack candidate sets for all three together. After model choices, integrate the three visuals into ordinary gameplay, provide a combined main-game check, then commit the accepted batch. No new model is chosen or implemented by this queue, and the batch preference does not authorize unselected parity mechanics. The remaining secret-room keeper, blood machine, familiars and collectible symbols need their own later scope/asset decisions.
