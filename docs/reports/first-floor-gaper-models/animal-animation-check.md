# Existing animal animation check

The user selected candidate A (Thug02) for Frowning Gaper and reminded us that the animal assets already include animations. The actual shipped GLBs were rechecked, rather than relying only on the catalog.

- **98 runtime GLBs, 784 exported clips.** Counts include shared clips repeated across textured variants; these are not 784 unique actions.
- **Boar: 20 named clips**, including Idle, Walk, Run, Attack, Death, IdleToRun, IdleToWalk, RunToIdle and WalkToIdle, with variants/case aliases.
- **Wolf: 6 clips:** Idle, Walk, Run, Attack, Death and Howl.

The complete names and source durations read from the GLB animation accessors are in `animal-animation-inventory.json`. Boar's IdleToRun transition is about 0.333 seconds, Run 0.542 seconds and Attack 1.083 seconds. Wolf's Run is 0.5 seconds and Attack 3.333 seconds; animation duration alone does not define an enemy's attack timing or speed.

Both assets passed the existing actual C++ `deathward_animal_model_tests`: embedded texture/skeleton, every clip at start/middle/end, bounded skinning, locomotion blending, repeatable independent clocks and rendered poses. See `animal-boar.log` and `animal-wolf.log`. This run checked 26 named clips across the two candidate models; it did not replay all 784 clips.

The earlier wording about needing a matching animation was imprecise. The pack already supplies animations we can reuse. For a future animal enemy, choose and synchronize existing clips with that enemy's current activation, attack and death states first. New authoring is needed only if an actual missing pose is demonstrated. Geometry fitting and event timing remain integration work; they do not imply missing source animations. No animal AI or combat animation state machine was changed by this check.
