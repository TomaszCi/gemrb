# WS-05 Images, palettes, sprites

**Depends on:** WS-03 · **Unblocks:** 06, 08, 09

## Scope

| Source | Lines |
|---|---|
| `Palette.*`, `PalettedImageMgr.*`, `Sprite2D.*`, `SpriteSheet.h`, `Video/Pixels.*`, `Video/RLE.h` | ~1.5k |
| `ImageMgr.*`, `ImageFactory.*`, `ImageWriter.h`, `AnimationMgr.h`, `AnimationFactory.*`, `Animation.*` | ~1k |
| plugins `BMPImporter`, `BMPWriter`, `PNGImporter`, `MOSImporter`, `TISImporter`, `PVRZImporter`, `PLTImporter`, `BAMImporter` | ~2.2k |

## Design notes

- `Sprite2D` keeps both forms: 8-bit paletted (+ RLE for BAM) and RGBA. Palette
  identity matters (version counter used for caches) — keep that behavior.
- PNG via the `image` package; BMP and IE formats hand-ported.
- GPU upload is not here: WS-09 turns sprites into textures.

## Tests

`Test_BMPImporter` (param., 4 files), `Test_PVRZImporter` (5),
`Test_Palette` (5). Add: decode every BAM/MOS/TIS in `demo/` → pixel hash equal
to the C++ decoder (differential, via the C++ shim built with `USE_BLOOD`).

## Split

05a palette + sprite + blitters · 05b BMP/PNG/PVRZ · 05c MOS/TIS/PLT ·
05d BAM + animation factory.
