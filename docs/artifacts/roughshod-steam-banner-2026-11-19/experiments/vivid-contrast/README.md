# Vivid contrast experiment

Separate experiment based on accepted revision 8, committed as `780de3cb`.
The accepted banner and its editable scene remain unchanged two folders above.

This version uses Filmic's High Contrast look, exposure +0.45 (previously +0.30),
and saturation 1.08. All scene objects, materials, lights, camera, grain and
wheel tracks remain from the accepted master. The grade operates on its 3D
render; no new painted image or generated asset is used.

- `roughshod-vivid.png`: full 2560 × 1440 render.
- `roughshod-vivid.blend`: packed editable experiment; press F12 to render.
- `roughshod-vivid-preview.png`: 1280 × 720 draft.
- `thumbnail-320x180.png`: small-size readability check.
- `settings.json`, `build_variant.py`: editable settings and rebuild script.
- `variant.json`: source hash and changes relative to the accepted master.

In Blender, edit **Color Management → Look / Exposure** and the compositor node
**VIVID · saturation**. Saturation 1.0 removes the color boost; restoring Medium
High Contrast and exposure +0.30 restores the original grade.

Rebuild from the repository root:

```sh
/tmp/deathward-blender/blender --background --threads 12 --python docs/artifacts/roughshod-steam-banner-2026-11-19/experiments/vivid-contrast/build_variant.py
```

Use `-- --preview` for the small draft or `-- --save-only` to save the editable
variant without rendering. Substitute another Blender 3.6 installation if needed.

Full-size and thumbnail renders were inspected, saved color controls were verified, and the accepted master's file hashes remain unchanged. Human visual comparison is pending. This experiment has not replaced the accepted
master or been committed. Steam-specific crops remain unfinished.
