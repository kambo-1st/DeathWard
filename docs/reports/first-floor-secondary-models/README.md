# Secondary fly models and remaining coverage

Checkpoint update, 2026-11-22: this delivery is included in the user-requested accepted model-replacement commit. Earlier next-step notes below describe the sequence at the time; the [current coverage and three-item queue](../first-floor-secondary-models/coverage.md) supersede them.

The user accepted wild-boar Monstro and requested continuation with the remaining models. Ordinary Fly13 and Ring Fly222 now use the existing owned honeybee mesh and embedded Fly animation. Ordinary Fly uses a smaller muted appearance; Ring Fly uses a cooler material tint. The accepted Attack Fly is unchanged. Tints multiply the original yellow texture, so the Ring Fly reads olive rather than blue.

Only two model-selection entries change in this batch. Simulation, collision radii, HP, speed, AI, spawn RNG, attacks, control mapping, universal dodge and the accepted165% preset are unchanged. The shared model is posed/scaled/tinted for each draw; existing shadow, occlusion, status and hit-flash handling applies. No new asset bytes, tunable or schema is introduced.

## Verified

- Main build and four focused suites pass: buzzing flies, yellow plate, Duke loop and expedition save/resume. See `build.log` and `regression-tests.log`.
- Actual main-game Duke, seed2/displayed room9: scripted real shots defeat the ordinary boss and naturally produce two ordinary Fly13 children. This preparation temporarily uses fixture immunity, then disables it before handoff. It does not force spawn identities/RNG or change balance. The encounter also contains Attack Flies.
- Actual main-game sacrifice room, seed10/displayed room2: physical walking triggers its naturally selected yellow plate and delivers three Ring Flies. Normal six-half-heart health is retained; no invulnerability/debug scenario is enabled. The fixture can use real inventory dynamite if access is obstructed and places the player at a checked viewing point after the wave appears.
- Rendering changes no serialized gameplay/preset state;120 subsequent Simulation ticks match a copy that was not drawn for each witness. Active offspring save/resume and normal retry preserve settings. Retry regenerates the room, so the plate must be triggered again; it does not automatically recreate this prepared wave.
- The shared honeybee comparison verifies reset pose/scale and is visually inspected alongside actual encounter captures. [Comparison](fly-comparison.png), [Ring ambush](ring-ambush.png), [Duke offspring](duke-offspring.png).

Reproduce with `python3 docs/reports/first-floor-secondary-models/run-review.py 10`. The `--find` mode searches ordinary generated floors for a natural Ring Fly plate; the first matching current-preset seed is10. The initial search fixture incorrectly required a sacrifice review on seeds without a compatible site; corrected to inspect ordinary floors without imposing that review target. This was a fixture issue, with no gameplay change.

## Playable review

The dedicated saved review opens paused with three Ring Flies already present. Resume and check their appearance and movement. The existing health/balance and165% zoom are retained.

```sh
./build/deathward --expedition --seed 10 --review-sacrifice --mute --save /home/kambo/.local/share/deathward/reviews/first-floor-secondary-models/ring/campaign.save
```

A separate ordinary-fly checkpoint is prepared just after scripted Duke defeat:

```sh
./build/deathward --expedition --seed 2 --review-source-room 2012 --mute --save /home/kambo/.local/share/deathward/reviews/first-floor-secondary-models/fly/campaign.save
```

These are separate same-build review saves. Previous accepted Monstro binary/save/preset are preserved under `first-floor-monstro-models/accepted-build`; existing user saves and remembered presets are not overwritten. Preparation commands take a new save path: `/tmp/deathward-secondary-models/game-review --prepare PATH ring 10` or `... --prepare PATH fly 2` after compiling the harness.

## Remaining work

The user accepted these two fly visuals and requested this commit; see `human-acceptance.json`. The [bounded coverage inventory](coverage.md) lists13 mapped combat identities and two remaining choices: **Horf12** and **Charger23**. Next batch of three: Horf, Charger and the coin beggar. Show all three sets of owned-pack candidates together, then integrate the choices for a combined main-game review. NPCs, props, familiars and collectible-symbol retention/replacement decisions need a separate pass. The accumulated accepted visual work is included in this checkpoint. Broader performance testing, the existing canyon-shadow regression, cross-build save migration and full first-floor/native parity remain unfinished; none is claimed by this visual delivery.
