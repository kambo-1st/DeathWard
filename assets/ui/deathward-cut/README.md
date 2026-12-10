# DeathWard Cut — distinct third candidate

The user requested committing the previous traced candidate, then keeping its
silhouette style while making a distinct design. That checkpoint is preserved
as `149fea6b`. This new candidate is complete and developer-verified, remains
uncommitted, and was rejected by the user as too large a departure. The next candidate returns to DeathWard Block with only subtle letter-specific edits.

- **Font:** `DeathWardCut-Regular.otf`, genuine OpenType CFF.
- **Preview:** `specimen.png`, rendered from the finished OTF.
- **Comparison:** `comparison.png`, archived traced Block above, new Cut below.
- **Rebuild:** `build_font.py`, with `fonttools`, `pillow`, `shapely==2.1.2`.

## New construction

The alphabet and digits are newly drawn polygonal structures on a common design
grid. Reference images and traced outlines are not inputs to glyph generation.
Only the comparison renderer reads the archived Block font. The Anton-derived
Rough font provides the OpenType base and glyphs outside this iteration.

The heavy, angular, irregular silhouette remains. The new design changes the
letter structures: A aperture/crossbar, unequal B bowls without bracket feet,
chamfered D/O, a short inset G bar, new P/R counters and R leg, a diagonal S
spine, a diagonal W, dotted zero, diagonal four and crossed seven. Widths,
sidebearings and independently generated edge wear also differ. There is no
background, additional outline or bitmap mask.

The 36 base drawings produce 62 glyphs: A–Z, a–z capital variants with different
edge wear, and 0–9. This remains an all-caps display candidate. Other glyphs retain
the first Anton-derived candidate's shapes. Complete language-specific styling
and production typography are outside this iteration's verification scope.
Anton's attribution and license remain in the font metadata and `OFL.txt`.

## Verification and remaining work

All 62 redesigned glyphs differ from the archived trace. The OTF and all tables
reload; all 978 mapped characters rasterize through FreeType. New glyphs also
render at 16/24/48/96/220 pixels. The actual bundled `stb_truetype` loads the CFF
font and rasterizes all 94 non-space printable ASCII glyphs. Both final previews
were visually inspected. Source Anton and both previous candidates retain their
verified hashes. See `manifest.json` and `validation.json`.

Status: rejected as too large a stylistic departure. Retained only for comparison.
This delivery only creates the font artifact; existing UI fonts, gameplay,
presets, renderer and build configuration are unchanged.
