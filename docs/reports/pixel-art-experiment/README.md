# Pixel-art rendering experiment

After accepting the quest cleanup, the user requested committing the checkpoint and trying a pixel-art shader as an experiment. Accepted gameplay/visual/cleanup work is committed as `1ff5dde5`. No new gameplay delivery is selected by this rendering experiment.

The existing `Retro 3D` composite in `src/render/PostProcess.cpp` already provides world-only integer pixel blocks, reduced colour precision and a static Bayer dither. It bypasses the original smoothing/bloom composite. The HUD renders afterward at full resolution. This is a pixelated treatment of the existing3D scene, not hand-drawn sprite artwork. No new shader or source edit was needed; no default style or balance preset was changed.

Original/Retro scripted renders use the same seed1, camera, frame and current user preset. Both launches exited successfully, screenshots were inspected, and no shader fallback was reported. See `original.png`, `retro.png` and `comparison.json`. The current user preset includes Speed1.1, Shot Speed1.05 and zoom165; these user overrides are retained.

The interactive experiment starts in the safe entrance of an ordinary expedition, with muted audio and its own campaign save. Escape opens the pause menu; the **VISUAL STYLE** button cycles session styles, including **Original** and **Retro3D**. A normal launch without `--style` returns to Original.

```sh
build/deathward --expedition --seed 1 --style retro --mute --balance-preset /home/kambo/.local/share/deathward/reviews/first-floor-d02/campaign.save.balance/export.json --save /home/kambo/.local/share/deathward/reviews/pixel-art-experiment/campaign.save
```

Remaining: human preference/readability check in motion. The experiment is not a new permanent visual direction; D14a.3 Round Worm and the remaining recorded-floor content stay unfinished.
