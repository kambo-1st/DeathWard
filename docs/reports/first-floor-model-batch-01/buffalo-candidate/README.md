# Buffalo candidate for Charger

**Selected:** the user chose "yes use a Cape buffalo". [Current integration and main-game review](../buffalo-integration/README.md) supersede the candidate-stage notes below; human appearance acceptance remains pending.

The user asked whether a bison would suit the Charger better than the wolf. The owned pack contains `assets/animals/buffalo.glb`, labelled `Buffalo-cape` in `animals.selection.json` and using `Buffalo_Cape_COL_2k.png`. No American bison asset was found in the local animal inventory. This is a Cape buffalo candidate, not a claim that a bison model exists.

![Actual buffalo and wolf](buffalo-vs-wolf.png)

The buffalo's heavier body and horns communicate a head-first charge more clearly than the wolf. It is a good visual candidate for the role, although the Cape buffalo identity differs from an American bison. The model has 22 exported clip entries, including duplicate source exports; Idle, Walk, Run and Attack load and sample through the game's skinner. Death and transition clips are also present in the GLB. These are original pack meshes/textures/clips, not generated artwork.

The preview compares both models at the current wolf's 1.8 idle horizontal span, fixed between idle/run poses, with the existing radius0.6 body shown as a ring. Four actual C++ skinner/lighting renders pass and were inspected. This does not verify a complete gameplay animation adapter or constitute visual acceptance. Reproduce with `python3 docs/reports/first-floor-model-batch-01/buffalo-candidate/run.py`.

No production mapping, balance, preset or running review changed. The mounted gun, wolf and Miner01 review remains available. Next: choose whether this Cape buffalo satisfies the intended replacement, then fit its existing clips to the Charger and run the combined main-game check. Keep speed, HP, collision and controls unchanged. Human batch acceptance/commit, other art and the previously recorded regression/performance/parity/save gaps remain unfinished.
