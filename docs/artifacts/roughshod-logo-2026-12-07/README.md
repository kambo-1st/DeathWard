# Roughshod wordmark

Quick logo using the same DeathWard Display font as the accepted Roughshod banner. Cream lettering and a dark burgundy extrusion adapt its title treatment for a transparent background. This is vector artwork drawn directly from the existing font outlines.

- `roughshod-logo.png`: transparent 2400 × 436 image, ready to place over a background.
- `roughshod-logo.svg`: scalable outlined artwork with named letters and separate face/shadow groups; no installed font or external image dependency.
- `settings.json`: editable wording, colours, shadow offset, padding and export width.
- `build_logo.py`: reproduces both outputs using fontTools and Pycairo.

From the repository root:

```sh
python3 docs/artifacts/roughshod-logo-2026-12-07/build_logo.py
```

The builder verifies the source font hash against the banner's recorded font. The font and its licence remain at `assets/ui/deathward-display/`. Original banner, game assets and presets are unchanged. Outputs total about 126 KiB.

PNG transparency, clear edge padding, nine SVG letter outlines and absence of external SVG resources were checked; the rendered wordmark was visually inspected. This is a new proposal pending the user's appearance acceptance. A square icon and platform-specific export package are not included.
