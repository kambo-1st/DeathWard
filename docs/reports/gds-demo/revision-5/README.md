# Demo HUD cleanup — 2026-12-10

The GDS demo no longer draws the “ONE-FLOOR DEMO” objective panel or the
minimap. Coin/key counts remain readable in the existing hearts panel. The
former map area accepts world mouse input. Ordinary game mode retains its
objective panel and map.

This changes presentation/input coverage only. The quiet entrance, five fights
with32 ordinary enemies, single boss, seed72, accepted preset and bee helper
behavior remain.

Both platform builds and the existing Game/Renderer visitor suites pass, including
resets, navigation, enemy counts, bee guides and normal-mode regression. All85
protected inputs retain their original hashes. The `03-play.png` captures record
the presentation; the Linux capture was visually inspected.
`package-validation.json` records final package integrity when complete.
Current output names use `roughshod-gds-{linux,windows}-x64-20261210-r5.zip`.
Previous packages are retained. The interactive launch is recorded separately.

Next: human review of the cleaner HUD and a full booth playthrough. No commit
or push is included.
