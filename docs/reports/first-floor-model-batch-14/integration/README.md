# Batch14 A/A/A integration

The selected cup/token, miner hat and shop debris now use the main game's model rendering. Four runtime meshes are byte-identical to the accepted candidates; their source assemblies, fit adaptations and hashes are in [the runtime manifest](../../../../assets/props/support-models/detail-models.manifest.json).

## Result

- `CoinBeggarModel` renders the tin-finished cup at the right palm through the normal model/shadow passes. A source-hand offset keeps the smaller cup touching the hand instead of floating above the wrist. The token appears only in the existing `Nothing` and `PayPrize` phases; existing opacity follows departure timing.
- The original miner hat component appears only when `blastDestroyed` is true. Normal reward departure leaves no hat. The remnant is grounded and remains nonblocking.
- A destroyed supported shop now shows the owned low plank assembly. Its3.0×0.12×0.90 envelope is centered on the same footprint as the old three blocks, including the existing0.35 Z offset. Stock, blast damage, drops and collision release are unchanged.
- The character, crate and cart bodies remain the accepted assets. Old cup/token/hat/plank primitives remain only as load-failure fallbacks. Optional character outlines include the held cup/token but omit gone actors' remnants.
- Native staging copies all four assets; browser preload entries are included. No browser build was run.

## Combined interactive check

`--review-support-details --seed 6` uses the existing supported shop template and supplies one labelled test miner plus20 test coins. Health starts at6/6; the player keeps the usual three dynamite charges, full165% preset,250% vegetation and helpers OFF. The shop stock is ordinary stock, with its normal prices and effects.

1. Resume and walk up to the miner to see the cup and payment cue.
2. Place dynamite near the miner, then retreat to inspect his dropped hat.
3. Place dynamite beside the cart, then retreat to inspect the wooden remains. Retry restores the review if the first blast destroys both or the miner leaves after a reward.

The review starts near the counter so the miner and cart are both visible. Unsupported shop layouts report that a compatible seed is needed; they do not force a new destruction mechanic. Apply Map Changes ends the supplied fixture and keeps normal resize available; Retry reconstructs it. The review's prepared save and launch arguments are recorded in `interactive-launch.json`.

## Verification scope

[verification.json](verification.json) records completed checks. The focused `coin_beggar_delivery`, `beggar_explosion_delivery` and `shopkeeper_delivery` suites exercise the unchanged payment, outcome, damage, drop and collision rules. The actual Game/Renderer harness checks120 matching rendered/undrawn movement steps, normal contact/payment/payout/departure, saved payment state, real inventory dynamite destruction, revisit, retry, staged Apply and same-build/fresh-process resume.

The harness uses explicit actor positioning for contact and blast inspection; this is not a complete manual playthrough. Enlarged captures inspect attachment, payment, departure fade, the hat and debris through the real world renderer. Normal room captures retain the accepted camera settings. Scoped human appearance acceptance is recorded in [human-acceptance.json](../human-acceptance.json); included in the requested continuation checkpoint.

Initial harness issues are retained as evidence: a diagonal test placement overlapped the unchanged square NPC collider, and seed2 selected a shop without the currently supported destroyable keeper. The harness now chooses a reachable position and the review uses natural supported seed6. A separate fresh-process check initially read the checkpoint after Retry/Apply had overwritten it; the harness now copies the actual saved checkpoint before those operations. These corrections changed no simulation rules. The smaller cup's wrist attachment was adjusted after visual inspection.

Original source packs, Simulation/CoinBeggar definitions, the complete recorded presets and visual settings are hash-checked. The previous executable is preserved with a verified hash in `previous-build.json`; ordinary campaigns were not used for this review. This does not establish cross-build save migration or broader native parity. Optimization remains deferred.

Reproduction:

```sh
python3 docs/reports/first-floor-model-batch-14/integration/run-review.py
# Use the path written to integration/review-save-path.txt for --resume.
python3 docs/reports/first-floor-model-batch-14/integration/run-review.py --resume /path/to/campaign.save
python3 docs/reports/first-floor-model-batch-14/integration/verify.py
```

The editable export and staging commands are in [the asset notes](../../../../assets/props/support-models/detail-models.README.md). The previously requested visual-helper toggle is included in the same checkpoint with its own verification record; its separate human appearance verdict is not inferred from this model acceptance.
