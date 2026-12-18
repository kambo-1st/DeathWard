# Roughshod weapon models

The player carries **A, the Western lever-action rifle**. The visible bullet, trail, flash and smoke start at the upper barrel tip. [PlayerGunfire](../src/render/PlayerGunfire.hpp) records that point in the world when the shot appears, so turning or running leaves the shot behind. Ordinary rounds travel in a straight line at a steady speed from the muzzle to the original range endpoint. Movement at launch still affects their direction. A level shot angles slightly down because the rifle sits above the gameplay origin.

The change is visual. Hit detection and range still use the original gameplay origin. Sound, damage, firing cadence and eight-way aim are unchanged.

B–D are available art assets for future use. There is no weapon selection menu.

![Four existing Synty guns rendered at the same scale](reference/synty-long-guns.png)

| Choice | Weapon | Source model | Complete prefab | Current use |
| --- | --- | --- | --- | --- |
| A | Western lever-action rifle | [SM_Wep_Rifle_01](../assets/town/source/Models/SM_Wep_Rifle_01.fbx) | [Western Town](../assets/town/source/Prefabs/Weapons/SM_Wep_Rifle_01.prefab) | Player, two hands |
| B | Long Frontier rifle | [SM_Wep_Rifle_02](../assets/frontier/source/Models/SM_Wep_Rifle_02.fbx) | [Frontier](../assets/frontier/source/Prefabs/Weapons/SM_Wep_Rifle_02.prefab) | Available |
| C | Double-barrel shotgun | [SM_Wep_Shotgun_01](../assets/town/source/Models/SM_Wep_Shotgun_01.fbx) | [Western Town](../assets/town/source/Prefabs/Weapons/SM_Wep_Shotgun_01.prefab) | Available |
| D | Sawn-off shotgun | [SM_Wep_Shotgun_02](../assets/town/source/Models/SM_Wep_Shotgun_02.fbx) | [Western Town](../assets/town/source/Prefabs/Weapons/SM_Wep_Shotgun_02.prefab) | Available, no shoulder stock |

Western Town also supplies [Revolver 01](../assets/town/source/Prefabs/Weapons/SM_Wep_Revolver_01.prefab) and [Revolver 02](../assets/town/source/Prefabs/Weapons/SM_Wep_Revolver_02.prefab). The former player gun remains in the repository as [revolver.glb](../assets/props/actor-models/revolver.glb) with its [source manifest](../assets/props/actor-models/revolver-manifest.json). Frontier includes a [chain gun](../assets/frontier/source/Prefabs/Weapons/SM_Wep_ChainGun_01.prefab) and a [stack of rifles](../assets/frontier/source/Prefabs/Weapons/SM_Wep_Rifle_Stack_01.prefab) for scenery.

## Reproducing A

From the repository root, run `python3 scripts/export_canyon_lantern.py rifle`. This extracts the receiver, trigger, lever, slide and hammer from the existing Town scene with the original atlas. The [manifest](../assets/props/actor-models/rifle.manifest.json) records the source parts and hashes. The original Synty pack licences apply.

[PlayerModel](../src/render/PlayerModel.cpp) fits the rifle at 110% of its source scale relative to the character. It uses both hands from the [bandit's firing clip](../assets/bandit/README.md), carries the gun across the body and places the flash at the upper barrel. Future models need their own grip positions, barrel tip and stock fit. The [player model tests](../tests/player_model_tests.cpp) check hand placement, arm lengths, aim and held fire.
