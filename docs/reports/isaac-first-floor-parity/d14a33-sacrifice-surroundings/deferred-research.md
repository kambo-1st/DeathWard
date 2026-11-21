# Deferred source leads — not gameplay acceptance

The initial D33 investigation identified distinct behavior dependencies. These addresses are navigation aids in the pinned executable, not a verified port:

- Pressure plate4500.1 maps to native grid20. Outcome routine0x8dc6e0 branches on variant1, seeds a local5/9/7 RNG from grid+0x14, and divides between reward and enemy-event paths. The first branch includes pickups, machines, a collectible pool and grid consumers; the other depends on stage/stage type and existing room enemies. Update/state4 and post-clear behavior still need complete execution. Do not replace this plate with a toggle for the sacrifice spikes.
- TNT1300 has native update0x6ee310, hit0x6ee720, destruction0x6ee780. The hit routine advances a bounded0–4 state with an additional probabilistic step; its update has a short countdown. Existing DeathWard generic powder barrels use different HP/fuse/blast behavior and must not be relabelled source TNT. Blast arguments, factory/drop flags, frame order, queue ownership and chain demolition remain to verify together.
-1002 is explicitly “Alt Rock” in the installed registry, distinct from ordinary1000 and tinted rocks. Stage/backdrop appearance, destruction and drop branches must be established before enabling the four corresponding slots.

The first playable slice therefore enables only the existing verified ordinary-rock and web consumers. It preserves all source metadata and does not reroll, substitute or pretend to implement the deferred slots.
