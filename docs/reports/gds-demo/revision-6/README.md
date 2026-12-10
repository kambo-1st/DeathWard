# Game-fair help and Q placement — 2026-12-10

The initial35-second controls hint now occupies the former objective-box
rectangle in the top-right corner. It no longer covers the dynamite inventory.
The map and one-floor objective remain hidden; coins/keys stay beside hearts.
The visible help panel captures mouse input, and that region returns to world
input when the hint expires.

Q places dynamite in exhibition mode. It is included in the title/pause
held-input guard and no longer rotates the exhibition camera. The controls
screen and packaged control card show Q. Ordinary mode retains Q rotation and
B placement.

The visitor suite exercises real Q press/hold/release, one spent charge and live
bomb, unchanged camera offset, inactive demo B, and ordinary Q/B behavior.
Linux and Windows builds and visitor suites pass, including the new input
checks. Both packages pass CRC/manifests with414 identical runtime assets. All85
protected inputs remain unchanged. The Linux Q-placement capture was visually
inspected; the packaged demo is running with audio.

Current output suffix:20261210-r6. Prior packages are retained. Next: human review
of the relocated help and Q placement, followed by the full booth rehearsal.
No commit or push is included.
