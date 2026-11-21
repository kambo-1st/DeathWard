# Complete first-floor checkpoint

**The continuous main-game loop works in the automated walkthrough.** Seed2 completed entrance → combat → treasure → earned-money shop purchase → Duke → Screw reward → floor2, with the unchanged user preset and normal health. The user accepted the scoped walkthrough on2026-11-21 ("Nice it works! Commit and continue") and selected live save/resume next. No production gameplay or balance values changed for this audit.

This checkpoint was selected on2026-11-21 to prioritize the integrated experience. The remaining Isaac parity target stays unchanged; optional content expansion follows this checkpoint rather than blocking its review.

## What was demonstrated

| Step | Result |
| --- | --- |
| Ordinary start | Displayed room1, six half hearts, zero coins, three dynamite; no direct-room review flag or debug mode. |
| Combat and physical travel | All four surface combat rooms cleared through ordinary shooting, movement and dodge. Corridors traversed physically; no teleport or kill-all. |
| Treasure | Mom's Eye55 collected in displayed room8 through pedestal contact. |
| Shop | Displayed room7: bought one full red heart for3earned coins; money10→7, health2→4 half hearts. |
| Boss/reward | Duke of Flies67 defeated in room9; Screw255 collected. |
| Descent | Ordinary exit/`Game::update` advanced to floor2. Both items, four half hearts, ten coins, six keys and two bombs remained. |

The successful route took439.2simulation seconds. This is an automated driver measurement, not a human completion-time estimate. The driver inspects world state and supplies legal movement/eight-direction attacks/dodge/contact inputs to the real Game-owned Simulation. Rendering, checkpointing and descent use actual Game/Renderer code. No enemies/items/currency were granted or killed through debug helpers. It does not replace human feel/UI acceptance, a full mouse-input replay, performance testing or native equivalence.

`walkthrough.log`, `validation.json` and milestone screenshots preserve the result. Earlier attempts and their driver corrections are recorded in `attempts.json`; they are not disguised as passes.

## Concrete blocker list

**No functional blocker to the uninterrupted seed2 route was reproduced.** The user accepted that scoped milestone; it is committed as `1ba92ae5`.

1. **Historical blocker, now addressed by the D18 save/resume delivery.** See [live resume](../d18-live-resume/README.md); its scoped human acceptance is recorded on 2026-11-21. The following evidence describes the pre-D18 build: A copy of the real pending checkpoint reopened as an interrupted summary at floor2, with no live Simulation. `Game::close` resolves a live expedition as retreat/death; startup `CampaignStore::recover` resolves pending summaries as interrupted. Existing saves store journal/campaign information, not enough state to reconstruct the current health, rooms, actors, purchases and pickups. Preset loading remains configuration persistence. This is the next functional implementation priority after the full-floor check; it is a D18 dependency, not another optional prop.
2. **Complete source-floor content acceptance remains open.** In this seed only ordinary room3 uses the recorded two-Gaper formation; rooms2/4/6 use the existing generated enemy mixes. The successful shop purchase also used retained DeathWard ore/drop economy. The first native-clear/pickup-only driver attempt reached the shop with2coins. Neither case proves a native drop/affordability defect, and this audit does not claim Isaac economy parity. Source allocation, eligible pools and coherent recorded-floor composition need a separate bounded integration delivery using the already enabled actors/items.

The first item blocked stop-and-resume in this archived audit. The second still blocks a full source-content claim. Neither should be represented as an unimplemented basic entrance-to-descent loop.

## Human checkpoint

Launch starts at the entrance, with the unchanged165% zoom preset. This is the normal game, not an isolated feature room.

1. Explore, collect the **P** treasure and visit the **S** shop. Earn coins through rooms/destructible scenery and make a purchase when affordable. The sacrifice plate is optional.
2. Defeat the **B** boss and collect its pedestal reward.
3. Use the exit; confirm **FLOOR2** and retained hearts/items/inventory.

```sh
build/deathward --expedition --seed 2 --mute --balance-preset /home/kambo/.local/share/deathward/reviews/first-floor-d14a32/campaign.save.balance/export.json --save /home/kambo/.local/share/deathward/reviews/complete-floor-walkthrough/interactive/campaign.save
```

Current builds include D18 live resume; follow its dedicated check. This archived launch originally predated that capability. Death retry is the existing accepted behavior; it was not newly exercised by the successful full-route attempt.

## Reproduce the automated audit

```sh
python3 docs/reports/isaac-first-floor-parity/complete-floor-walkthrough/run-audit.py 2
```

The helper links the current main-game objects and uses a unique temporary campaign. `user-preset.json` is a byte-identical backup of the user's selected preset; its hash and source path are in `validation.json`. The original preset remains untouched. This checkpoint includes the previously accepted, uncommitted D14a.33 rock/web changes on top of `2af7bc40`.

## Remaining scope and order

Next selected: live save/resume after this accepted continuous-floor checkpoint. Follow with coherent source-floor allocation/content. Preserve the remaining D01–D20 requirements: unfinished sacrifice props/offerings, other special rooms/outcomes, map artifact, broader actor/item coverage, procedural eligibility/counts, alternate opening floors and full native equivalence. Pixel/performance work remains deferred. D14a.33 and this accepted checkpoint are committed as `1ba92ae5`; this audit does not complete D14 or D20.
