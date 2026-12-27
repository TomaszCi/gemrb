## Code changes

- `blood/image/`: the package `gemrb.image`, with `caps: [.Env, .Fs]`, which its dependency `gemrb.res` needs. It depends on `gemrb.geom`, `gemrb.hash`, `gemrb.log`, `gemrb.res`,
  `gemrb.rng`, `gemrb.streams` and the Blood package `image`. One file per area, each with its `_tests.blood`:
  `color`, `palette`, `sprite`, `blend`, `bmp`, `png`, `pvrz`, `mos`, `tis`, `plt`, `bam`, `animation`, and `image` for loading by name.
- `package.lock`: the package `image`.
- `blood/e2e/ImageVectors.h`: the vectors of this workstream. `Vectors.cpp` only includes it before `main` and calls it there.
- `gemrb/tests/resources/images/`: fixtures and the `make.py` that writes them.
- `gemrb/tests/resources/foundations/images.txt`, `animations.txt` and `known_differences_images.txt`: the vectors.
- `blood/AGENTS.md`: a section "Images" with D50 to D63 and the replacements. `migration/blood/ws-05-images.md`: the deviations.

No file of the C++ engine changes.

## Interface

The tests use these names. All are in `gemrb.image`.

| Blood | C++ |
|---|---|
| `Color { r, g, b, a }`, all `u8`, `Copy` and `Eq`; `packed() -> u32`; `GREEN` | `Color` |
| `Palette.new(named: bool = false)`, `Palette.gradient(color, back)`, `Palette.from_colors(colors: [Color], named: bool = false)` | constructors of `Palette` |
| `Palette.color(index: u8)`, `set_color(index: u8, color)`, `copy_colors(at: u64, colors: [Color])`, `set_translucent_shadow(bool)`, `version() -> u32`, `is_named()`; `Eq` compares versions | methods of `Palette` |
| `Sprite { bounds: Region, mirror_x: bool, mirror_y: bool, .. }` with public bounds and mirroring | `Sprite2D`, `Frame`, `renderFlags` |
| `Sprite.indexed(bounds, move pixels: Vec<u8>, move palette, color_key: Option<u8>)`, `Sprite.rgba(bounds, move pixels: Vec<u8>)` | `CreateSprite` |
| `Sprite.pixel(p: Point) -> Color`, `is_transparent(p)`, `has_transparency()`, `to_rgba() -> Vec<u8>` | `GetPixel`, `IsPixelTransparent`, `HasTransparency`, `GetIterator` |
| `Sprite.palette() -> Option<view Palette>`, `set_palette(move palette)`, `color_key() -> Option<u8>`, `set_color_key(Option<u8>)`, `indices() -> Option<[u8]>` | the methods of these names, `LockSprite` |
| `tint(by, color)`, `greyscale(color)`, `sepia(color)` | `ShaderTint`, `ShaderGreyscale`, `ShaderSepia` |
| `blend(src, dst, with_alpha: bool)`, `blend_add(src, dst)`, `blend_src(src, dst)`, `blend_dst(src, dst)`, `blend_one_minus_dst(src, dst)`, which return the new `dst` | `ShaderBlend`, `ShaderAdditive`, `ShaderSrc`, `ShaderDst`, `ShaderOneMinusDst` |
| `SpriteSheet.new(move sprite)`, `add(key: u32, region) -> Option<Region>`, `region(key: u32) -> Option<Region>`, `sprite()` | `SpriteSheet`, `MapSheetSegment` |
| `decode_bmp(reader) -> Sprite`, `encode_bmp(sprite) -> Vec<u8>`, `decode_png(bytes: [u8]) -> Sprite` | `BMPImporter`, `BMPWriter`, `PNGImporter` |
| `bmp_palette(reader) -> Option<Palette>`, which does not look at the pixels | `BMPImporter::GetPalette` |
| `Pvrz.open(reader)`, `size() -> Size`, `region(region) -> Option<Sprite>`; private `block_pixel_mask(region, grid, x, y) -> u16` | `PVRZImporter` |
| `decode_mos(reader) -> Sprite` | `MOSImporter` |
| `TileSet.open(name: str, reader, headerless_pages: bool = false)`, `tile(index: u32) -> Sprite`, `animation(indexes: [u16], mut rng) -> Animation` | `TISImporter`, `HAS_EE_EFFECTS` |
| `Plt.open(reader)`, `sprite(kind: u32, colors: [u32; 8], gradients: [Palette]) -> Sprite` | `PLTImporter`, `GetPalette256` |
| `decode_bam(reader) -> Bam` | `BAMImporter` |
| `Bam.frame(index: u64, cycle: u64 = 0) -> Option<view Sprite>`, `frame_at(index: u64)`, `frame_count()`, `cycle_count()`, `cycle_size(cycle: u64)`, `cycle(cycle: u64, fps: f32, mut rng) -> Option<Animation>` | `AnimationFactory` |
| `Frame { sprite: u32, bounds, mirror_x, mirror_y }`, `Copy`: the number of the sprite in its `Bam` or `TileSet`, and how to draw it | `Animation::frame_t` |
| `Animation.new(frames: Vec<Option<Frame>>, fps: f32, mut rng)`, `DEFAULT_FPS` | `Animation` |
| `Animation.next_frame(now: u64, frozen: bool)`, `last_frame(now, frozen)`, `synced_next_frame(master)`, `current_frame()`, `frame(index: u64)`, each `-> Option<Frame>` | the methods of these names, with `GetMilliseconds` and `IsFreezed` as parameters |
| `Animation.set_frame(index: u64)`, `frame_index()`, `frame_count()`, `mirror(x: bool, y: bool)`, `add_area(other)`, `is_active()`; fields `area`, `fps`, `active`, `once`, `reversed`, `pausable`, `end_reached` | `animArea`, `flags`, `playReversed`, `gameAnimation`, `endReached` |
| `load_image(name, silent: bool = false) -> Option<Sprite>`, `load_palette(name) -> Option<Palette>`, both only need `Resources` and `std.Log` | `GetResourceHolder<ImageMgr>`, `GameData::GetPalette` |

A decoder that refuses a file fails with `BadImage`. `load_image` logs it and tries the next format.
`frame_index()` is the position before `reversed` is applied, as `frameIdx`.

## Decisions

- **Fixtures instead of random files on both sides.** A Python script writes each form once, with seeded random content; the C++ program
  and the Blood tests read the same files. That needs no writer for each format in two more languages.
- **What the vectors hold.** For each sprite its bounds, the hash of the RGBA bytes that `ReadRGBA` gives, whether it can be transparent, its color key, the version of its
  palette and the hash of its indexes. For each cycle its frame numbers.
- **The clock of animations.** `ImageVectors.h` compiles `Animation.cpp` a second time under another name, with a clock it can set.
- **PNG with a palette.** The bytes are copied with a `PLTE` in which color `i` is `(i, 0, 0)` for all indexes of the depth, and without `tRNS`. The red channel of the result is the index.
  This keeps interlacing, filters and checksums in the package `image`. The real `PLTE` and `tRNS` are read by `gemrb.image`.
- `TileSet` and `Pvrz` borrow their `Reader`, so the resource stays open as long as they are used.
- Pages of PVRZ files are loaded through `Resources`, and the last one is kept, as in C++.

## Risks

- The package `image` limits the number of pixels. An image above its limit is refused. The images of the games are far below it.
- PVRZ with DXT1, MOS V2, TIS with pages and PLT are not in `demo/`. The fixtures cover them, and the C++ code reads the same files.

## How to run

Build the C++ side once per round, and only the program for the vectors:

```sh
cmake --build build/blood-check/cpp --target blood_vectors
```

These do not depend on each other, so they can run at the same time:

```sh
blood check
blood lint
blood test --guard
python3 blood/e2e/vectors_e2e.py build/blood-check/cpp/gemrb/blood_vectors
xvfb-run -a ctest --test-dir build/blood-check/cpp --output-on-failure -j4   # once, at the end
```
