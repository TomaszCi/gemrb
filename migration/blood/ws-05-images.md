# WS-05 Images, palettes, sprites

**Depends on:** WS-03 · **Unblocks:** 06, 08, 09

## Scope

| Source | Lines |
|---|---|
| `Palette.*`, `PalettedImageMgr.*`, `Sprite2D.*`, `SpriteSheet.h`, `Video/Pixels.*`, `Video/RLE.h` | ~1.5k |
| `ImageMgr.*`, `ImageFactory.*`, `ImageWriter.h`, `AnimationMgr.h`, `AnimationFactory.*`, `Animation.*` | ~1k |
| plugins `BMPImporter`, `BMPWriter`, `PNGImporter`, `MOSImporter`, `TISImporter`, `PVRZImporter`, `PLTImporter`, `BAMImporter` | ~2.2k |

## Design notes

- Each sprite owns its palette and 8-bit indexes or its RGBA bytes. Palette
  versions are the C++ content hashes. BAM runs expand at load time as in SDL.
  True color keys become zero alpha and keep their RGB values.
- PNG via the `image` package; BMP and IE formats hand-ported.
- For indexed PNG files a temporary palette puts the index in red. The sprite
  keeps the original colors and transparency.
- Look up BMP, MOS, PNG and PVRZ in that order. Cache the last texture page
  as owned DXT blocks so the mapped resource can close immediately.
- The caller supplies the clock, frame rate and random generator. Drawing,
  fonts, actor color changes and game caches belong to later workstreams.
- See Images in `blood/AGENTS.md` for D42 to D59. These fixes and decoder limits apply only to Blood.
- GPU upload is not here: WS-09 turns sprites into textures.

## Tests

`Test_BMPImporter` (param., 4 files), `Test_PVRZImporter` (5),
`Test_Palette` (5). Compare decoded sprites and playback with committed
vectors from the C++ importers and a controlled clock. Fixtures cover formats
absent from the demo. As in WS-03, there is no C++ bridge or `USE_BLOOD` shim
for this workstream (an exception to migration rule 4).

## Split

05a palette + sprite + blitters · 05b BMP/PNG/PVRZ · 05c MOS/TIS/PLT ·
05d BAM + animation factory.
