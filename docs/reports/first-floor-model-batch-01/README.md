# Accepted mounted gun, Cape buffalo and seated miner

The user explicitly confirmed the mounted-gun Horf and seated Miner01 with “Yes, both looked good.” Cape buffalo was already accepted. All three are included in the requested model checkpoint; see [human acceptance](human-acceptance.json).

Ordinary Horf12 uses the complete owned Frontier mounted gun. Its fixed carriage, aiming upper assembly and saved-frame recoil/flash retain the existing stationary AI and projectile rules. Ordinary Charger23 uses the original animated Cape buffalo with corrected world-space ground clearance. The coin beggar uses owned Miner01 seated on the original Western crate, with interaction-driven payment and departure poses.

HP, collision, movement, attack/payment timing, rewards, controls and the complete 165% preset remain unchanged. The active models have no rejected floating-skull, rat, bandit or wolf mappings.

The [current integration report](buffalo-integration/README.md) contains the 900-step rendered/undrawn state comparison, grounded poses, firing/charging, real-projectile kills, miner interaction/destruction, outlines, same-build save/retry/Apply checks and runtime hashes. The native build also passes with the accepted final collectible batch.

Source recipes are `scripts/export_mounted_gun.py`, `scripts/export_actor_props.py` and [the original Miner01 conversion](candidates/export_candidates.py). Source/output hashes and original parts are recorded beside the runtime assets. Only current integration captures and required recipes are included in this checkpoint; superseded local experiment captures are retained in the workspace.

All 15 combat identities in the supported opening-floor inventory have scoped human appearance acceptance. All 23 audited collectible/trinket displays are also accepted. This is bounded visual coverage, not full native actor/first-floor equivalence. Next: the recorded stale test-fixture repairs, then ordinary floor integration. Bobby/Charger/canyon regressions, broader web/performance checks, cross-build save migration and native parity remain open.
