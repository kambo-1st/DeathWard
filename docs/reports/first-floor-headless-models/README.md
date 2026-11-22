# Matching Western headless forms

Checkpoint update, 2026-11-22: this delivery is included in the user-requested accepted model-replacement commit. Earlier next-step notes below describe the sequence at the time; the [current coverage and three-item queue](../first-floor-secondary-models/coverage.md) supersede them.

The user accepted integrated Thug02 and selected continuation on 2026-11-22: “ok, nice it looks good, now continue”. This batch replaces the related Gusher11.0.0 and Pacer11.1.0 bodies in the main game. The user accepted this visual batch on 2026-11-22 ("nice continue"); see `human-acceptance.json`. The work is included in this accepted checkpoint.

Both existing outcomes now retain their parent's outfit: ordinary Gaper uses the cropped Thug01, and Frowning Gaper uses cropped Thug02. Standalone Gusher/Pacer use Thug01/Thug02 respectively. Flaming Gaper's headless outcome keeps its procedural appearance until that variant receives its own selected model.

The owned meshes are cut and capped above the collar, retaining their original atlas, skin weights and existing Idle/Walk clips. They inherit the **full character's scale** even on a cold load after resume, so their legs and torso do not enlarge when the head disappears. Gusher retains its continuous ten-frame particle cue, now attached to the animated neck; Pacer retains the lower-arm posture. These cues do not emit or retime gameplay attacks. See [the comparison image](models-and-morphs.png) and [the asset/conversion notes](../../../assets/enemies/western/README.md).

`Enemy::visualOrigin` is presentation-only metadata captured on successful lethal morph and included by the snapshot field generator. It preserves clothing across inactive rooms and live save/resume. There are no additional RNG draws, balance controls or mechanics-file changes. Existing IDs, HP, physical bodies, damage, morph odds, timers, projectile physics, movement, eight-direction controls and universal dodge remain intact. All78 accepted preset fields, including165% zoom, are retained.

The established strict build/schema check remains in place. The accepted Thug02 executable/save were preserved under `/home/kambo/.local/share/deathward/reviews/first-floor-gaper-models/accepted-thug02-build/`; this delivery uses a separate review save. Cross-build save migration remains unsupported.

## Verification

- Native game build and runtime asset staging pass; manifest hashes match all four character files. The two accepted full-character files were not re-exported. Web preload entries are updated, but web execution was not tested.
- Five focused CTest suites pass: lethal morph/immunity, headless family, Gaper family, Frowning room delivery, and expedition save/resume. The mortality regression explicitly checks origin through all ordinary/Frowning/Flaming source choices and revisit, alongside unchanged RNG consumption, HP, timers and final kills.
- Actual Game/Renderer checks cover both generated seed2 pairs (source47 and51), both child outcomes from each parent, exact serialized-state immutability during rendering, and exact save/resume of the morphed actors. Controlled source RNG inputs are labelled fixtures, not changed production probabilities.
- Cold and warm model caches agree. Headless heights are about1.53m for Thug01 and1.59–1.62m for Thug02 versus approximately2m for the full character, with inherited body scale and ground contact. Walking, Freeze and half-scale shrink checks pass. Eighty samples of the retained clips have finite bounded geometry and a valid neck attachment.
- Real-projectile checks cover final kills of both headless variants after the controlled morphs. Separate ordinary source47/source51 seed2 clears exercised the unchanged death outcome (neither pair transformed in those scripted traces). Native full actor equivalence is not inferred from these presentation checks.
- Initial screenshots captured the legitimate hit flash and obscured the coat colours. Final captures wait for the flash to expire; no gameplay flash behavior was changed.

Reproduce with `python3 docs/reports/first-floor-headless-models/run-review.py`; `--find` searches a bounded set of generated floors for a natural real-projectile morph without immunity or forced RNG. That helper uses scripted player placement/aiming, not a human gameplay recording. `--prepare SAVE [SEED]` creates a separate pristine paused source51 review with normal health and the accepted preset. Logs and screenshots sit beside this report.

## Interactive review

A fresh normal-health review opens paused in seed4/source51/displayed room3 at165% zoom. Resume and shoot a Thug02 to inspect the transformation, outfit continuity, motion and final death. The first source-seeded morph in the scripted three-shot witness became a Pacer; Gusher is the other unchanged random outcome. Some Gapers die directly under the existing50% rule.

```sh
./build/deathward --expedition --seed 4 --review-source-room 51 --mute --save /home/kambo/.local/share/deathward/reviews/first-floor-headless-models/campaign.save
```

The [natural morph capture](natural-morph.png) shows the live result. This checkpoint was found with scripted player placement/aiming and ordinary projectiles, normal health, no immunity, no forced RNG and unchanged damage. The interactive save starts before combat, not at that scripted checkpoint.

## Remaining work

The headless visual batch has scoped human acceptance; this delivery is included in the accepted checkpoint. Round Worm owned-asset candidates are now selected, followed by bosses and remaining temporary enemies/props. Other Gaper variants, broader visual/performance checks and the unfinished first-floor parity ledger remain open; this does not resume bulk parity work.
