# Quiet entrance and bee guides — 2026-12-10

The user clarified that the starting room should be the only quiet ordinary room,
and reported an aiming guide still visible on bees.

Exhibition setup now leaves room1 empty and already clear, with its normal open
exits/accounting. The five other ordinary rooms retain8/8/4/4/8 enemies:32 total,
plus the existing boss and seven fireplaces. Seed72, multiplier4, shop, treasure,
geometry, preset, combat values and visitor flow are retained. The other former
quiet site remains a fight; the removed service stays removed.

Both shooting-bee variants (internal identities14 and249) had a legacy aimed ray
and marker in `drawMonsterWarning`, which bypassed the visual-helper setting.
Renderer now passes that setting through the warning path. Those bee guides are
hidden with Helpers OFF, and available with Helpers ON. Animated attack poses
and actual projectiles remain. This is presentation-only and also applies outside
the exhibition; ordinary enemy AI/damage/attack timing do not change.

Linux and Windows builds and actual Game/Renderer visitor suites pass. Checks
cover the quiet entrance/no other empty ordinary rooms, exact populations,
placement, reset/death/retry, ordinary-control state equivalence, reward/exit and
20 actually walked approaches with encounters cleared only in the test fixture.
The real warning renderer draws0 pixels for each bee with Helpers OFF, and124/104
pixels with Helpers ON on both platforms. Rendering leaves the serialized combat
state unchanged. Captures and logs are retained alongside this report.

Current packages: `dist/roughshod-gds-linux-x64-20261210-r4.zip` and
`dist/roughshod-gds-windows-x64-20261210-r4.zip`. See package manifests/CRC checks,
platform logs and interactive launch record. Previous packages are historical.

Next: human review of the quiet start and bee encounter, followed by the remaining
booth-PC/duration rehearsal. No commit/push/publication is included.
