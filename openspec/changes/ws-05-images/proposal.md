# WS-05 images, palettes and animations of the Blood migration

## Why

The game formats (WS-06), the renderer (WS-09) and the movies (WS-08) need palettes, sprites and the image formats of the
Infinity Engine. Blood needs the same pixels as the C++ importers, without a window or a video driver.

## What Changes

- Fill `gemrb.image`: colors, palettes with their version, sprites, blend functions and sprite sheets.
- Read BMP, PNG, MOS, PVRZ, TIS, PLT and BAM, and write BMP.
- Load an image or a palette by its name through the service `Resources`.
- Animations: cycles of a BAM or of tiles, played with a clock that the caller gives.
- Fixtures for the forms that `demo/` does not have, written with Python.
- Test vectors of the C++ importers for these fixtures and for every image in `demo/` and `gemrb/`.
- Document the known differences D50 to D67, and what replaces the C++ classes, in `blood/AGENTS.md`.

## Known differences from C++

Blood has the correct behaviour. The C++ code keeps the defect. All were found by reading the C++ code. T232 confirms
those with a defined result by a run.

| Id | C++ behaviour | Blood behaviour |
|---|---|---|
| D50 | a BMP with a color table shorter than its depth allows takes the bytes behind the table as colors | the missing colors are opaque black |
| D51 | rows of a 4 bit BMP are one byte short if its width is odd, which shifts the rows of some widths | the pixels are right |
| D52 | a 32 bit BMP without masks has red and blue swapped | the colors are right |
| D53 | a BMP with 16 bits gives no sprite, a negative height is used as a size, and masks that are not whole bytes give wrong colors | it is refused |
| D54 | a gray PNG, with or without alpha, gives undefined pixels | it is read as gray |
| D55 | a PNG with a palette and less than 8 bits gives packed bytes as pixels | the pixels are right |
| D56 | a PVRZ whose width is not a multiple of 4 is read with rows of blocks that are too short | the pixels are right |
| D57 | a MOS V2 or BAM V2 whose PVRZ page is missing crashes | it is logged, and the block stays transparent, as in TIS files |
| D58 | files that are cut off, or have tables, blocks or tiles outside of the file or image, are read or written with undefined results | the file is refused; a frame of a BAM or a tile whose own data is cut off is missing |
| D59 | a BAM cycle with a frame number that does not exist reads outside of the frames | this frame is missing |
| D60 | a PLT pixel with a color area above 7 reads outside of the palettes | the file is refused |
| D61 | a frame rate of 0 or above 1000 divides by zero | 0 stands still, above 1000 is one frame per millisecond |
| D62 | an animation that is not drawn for more than 65535 frames continues at a wrong frame | the frame is right |
| D63 | mirroring an animation of true color sprites, as those of BAM V2, crashes | it is mirrored |
| D64 | images can have any size that fits into memory | images above 32 million pixels, BAMs above 67108864 pixels in total and compressed data above 256 MiB are refused |
| D65 | a PNG with defects that libpng only warns about, such as a damaged or misplaced `tRNS`, is read | it is refused |
| D66 | a TIS with PVRZ pages can have tiles of any size | only 64 by 64 is accepted, the size of all tiles in the games |
| D67 | a BMP whose data offset lies inside of its header or color table takes these bytes as pixels | it is refused if the offset lies inside of the header; inside of the color table, the colors from the offset on are opaque black |

## Out of scope

- Any change of the C++ engine, and exports for the C++ engine (decision below).
- Drawing: textures, blitting, `ConvertFormatTo`, scaling, and the blending pipeline and masks that only the SDL 1.2 driver uses (WS-09).
- `BAMFontManager`, which builds a font from the cycles (WS-10).
- `Tile`, `TileOverlay` and the cache of palettes (WS-11, WS-16).
- The table `animfps`, which names the frame rate of a BAM (WS-04). The caller passes the rate.
- `RGBModifier`, which belongs to actors (WS-11), and the debug function `AnimationMgr::GetPalette`.

## Decisions

The user asked to take the recommended option instead of being asked. These were taken:

- **Bridge:** none, as the user decided for WS-03. This deviates from rule 4 of `migration/blood/README.md`.
- **Comparison with C++:** committed vectors, as in WS-01 to WS-03, instead of a shim built with `USE_BLOOD`, which `ws-05-images.md` planned.
- **C++ tests:** the vector program runs the C++ importers, which had no tests for PNG, MOS, TIS, PLT and BAM. All of it is
  compiled once per round, and the GoogleTests run once.
- **RLE sprites:** decoded when the file is read. `SDLVideoDriver::CreateSprite` does this for all sprites already, so a second form in
  Blood would be dead code. This deviates from the design notes of `ws-05-images.md`.
- **True color:** RGBA bytes only. A color key of a true color image becomes alpha 0 when it is read, with the color kept.
- **Palettes:** each sprite owns its palette. Caches compare `version()`, which has the value of C++.
- **PNG:** decoded by the package `image`. It gives only RGBA, so for images with a palette the decoder gives it a palette in which the color is the index.
- **C++ defects:** fixed only in Blood, as before.
- **Cut off BMP files:** `sample_v3.bmp` and `sample_v5.bmp` hold 320 of their 400 bytes of pixels. `decode_bmp` refuses them (D58); `bmp_palette` reads only the
  header and the colors, so the ported GoogleTest, which only asks for the palette, passes.
- **Unusual files** (first review): fields that C++ ignores are ignored in Blood too, so that no file of a game or mod is lost. Limits and strict PNG checks stay, as D64 and D65.
- **Numbers:** requirements start at R60, scenarios at T200 and differences at D50. WS-04 runs at the same time and continues at R38, T117 and D26.
- **Shared files:** the vector code is in a file of its own, and the notes in `blood/AGENTS.md` in a section of its own, so that both branches merge.
- **Order of formats:** BMP, MOS, PNG, PVRZ. In C++ it is the order in which the file system lists the plugins.
