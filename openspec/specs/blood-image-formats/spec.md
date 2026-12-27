# blood-image-formats Specification

## Purpose

Read game images, tiles and textures through Blood resources and write BMP files compatible with the engine.

## Requirements

### Requirement: R53 Reading BMP
The `gemrb.image` package SHALL read BMP files with 4, 8, 24 and 32 bits, and the palettes of those with 4 and 8 bits.

#### Scenario: T150 The tests of the C++ importer
- **GIVEN** the 4 files of `gemrb/tests/resources/BMPImporter`
- **WHEN** a Blood test with the name of the GoogleTest opens each and asks for its palette
- **THEN** each has a readable header, and only `sample_8bit.bmp` has a palette

#### Scenario: T151 BMP files equal C++
- **GIVEN** the vectors of every BMP in `demo/`, `artwork/`, `gemrb/unhardcoded/`, the saved game and the fixtures: 4 bits with even widths, 8 bits with and without green as the first color, 24 bits with green pixels and padded rows, and 32 bits with 56 and 124 bytes of header, with masks in both orders, without an alpha mask
- **WHEN** a Blood test reads the same files
- **THEN** all sprites are equal, and so are the palettes of `bmp_palette`, which repeat the 16 colors of a 4 bit file and are opaque
- **AND** the files of D42 to D44 give the pixels that `make.py` drew, also one that declares 20 colors with more bytes before its pixels (D42), and ones with headers of 56 and 124 bytes without masks (D44)

#### Scenario: T152 Damaged BMP files
- **GIVEN** a valid file of each depth
- **WHEN** a Blood test cuts it at every length, and changes the signature, the header size to 12, the compression to 1, the depth to 1 and 16, the height to a negative number, a mask to one of 10 bits, and the size to one whose product overflows
- **THEN** each is refused with `BadImage`, and nothing traps

### Requirement: R54 Writing BMP
The package SHALL write sprites as BMP files with 24 bits, byte for byte as C++.

#### Scenario: T153 Written files equal C++
- **GIVEN** the vectors of the files that C++ writes for sprites with widths from 1 to 5, indexed and RGBA, and mirrored in both directions
- **WHEN** a Blood test writes the same sprites
- **THEN** the bytes are equal, and reading them gives the colors of the sprite

### Requirement: R55 PNG
The package SHALL read all forms of PNG, and SHALL keep the indexes of those with a palette.

#### Scenario: T154 PNG files equal C++
- **GIVEN** the vectors of every PNG in `demo/`, `artwork/`, `platforms/` and `gemrb/tests/minimal/`, and of the fixtures: palettes with 0, 1, 2 and 256 alpha values and with 3 colors, RGB with a transparent color, 16 bits, and interlaced files with a palette and in true color
- **WHEN** a Blood test reads the same files
- **THEN** all sprites are equal: a palette with exactly one alpha value has the color key 0, and a short palette repeats its colors

#### Scenario: T155 Gray and small depths
- **GIVEN** fixtures with a palette of 1, 2 and 4 bits, and gray ones with 1, 2, 4, 8 and 16 bits and with alpha, for which C++ has no result (D46, D47)
- **WHEN** a Blood test reads them
- **THEN** they give the indexes and colors that `make.py` drew

#### Scenario: T156 Damaged PNG files
- **GIVEN** a fixture with a palette and one in true color
- **WHEN** a Blood test cuts each at every length up to its last data chunk, flips a bit in the data, in `PLTE` and in the signature, and removes `PLTE`
- **THEN** each is refused with `BadImage`, and nothing traps

### Requirement: R56 PVRZ
The package SHALL read PVRZ textures with DXT1 and DXT5, whole or in part.

#### Scenario: T157 The tests of the C++ importer
- **GIVEN** the 5 tests of `gemrb/tests/PVRZImporter/Test_PVRZImporter.cpp`
- **WHEN** they run in Blood under their names
- **THEN** all pass

#### Scenario: T158 Textures and parts equal C++
- **GIVEN** the vectors of the 7 textures in `demo/` and of the fixtures with random blocks: DXT1 and DXT5, compressed and not, with a big-endian header and with metadata; for each the whole texture and 50 random parts, and parts that are empty or stick out
- **WHEN** a Blood test reads the same parts
- **THEN** all are equal, and empty ones and those that stick out give nothing
- **AND** the texture with a width of 6 (D48) gives the pixels that `make.py` calculated

#### Scenario: T159 Damaged PVRZ files
- **GIVEN** a compressed and an uncompressed fixture
- **WHEN** a Blood test cuts it at every length, and changes the signature, the format, the channel type, each of the 4 counts, and the size to one that is negative or needs more blocks than there are
- **THEN** each is refused with `BadImage`, and nothing traps

### Requirement: R57 MOS
The package SHALL read MOS V1, compressed or not, and MOS V2, which takes its pixels from PVRZ files.

#### Scenario: T160 MOS files equal C++
- **GIVEN** the vectors of every MOS in `demo/` and `gemrb/`, and of the fixtures: V1 with a size of 64 by 64, 65 by 1 and 130 by 70 and with green pixels, and V2 with blocks from two pages that overlap
- **WHEN** a Blood test reads the same files, with the pages from a layer of `Resources`
- **THEN** all sprites are equal

#### Scenario: T161 Damaged MOS files
- **GIVEN** a fixture of each version
- **WHEN** a Blood test cuts it at every length, changes the numbers of columns and rows, moves a block out of the image, and removes a page
- **THEN** the first ones are refused with `BadImage`; without the page it is logged, the blocks of the other page are right and the rest is transparent (D49)

### Requirement: R58 Tiles
The package SHALL read the tiles of TIS files with a palette for each tile and with PVRZ pages.

#### Scenario: T162 Tiles equal C++
- **GIVEN** the vectors of all tiles of the two TIS files in `demo/`, and of the fixtures: without a header, and with tiles whose palette has green at index 0, at 0 and 7, at 7, almost green twice, and alpha values
- **WHEN** a Blood test reads the same tiles
- **THEN** all sprites are equal, including the indexes that were moved to the color key

#### Scenario: T163 Tiles that are missing
- **GIVEN** a fixture with 3 tiles, whose last one is cut off by one byte
- **WHEN** a Blood test reads the tiles 1, 2, 3 and 2 again
- **THEN** the first is right, the others are 64 by 64 with index 0 and an empty palette, and one error is logged for all
- **AND** a file that is cut in its header, and one with another version, are refused with `BadImage`

#### Scenario: T164 Tiles from PVRZ pages
- **GIVEN** the vectors of the fixtures `ar2600n.tis` and `ar0100.tis`, with a header and without one, whose tiles use the pages 0 and 12, a missing page and the page 0xFFFFFFFF
- **WHEN** a Blood test reads the tiles, with the pages `a2600n00`, `a2600n12` and `a010000` from a layer of `Resources`
- **THEN** all are equal, and the tiles of missing pages are transparent

### Requirement: R59 PLT
The package SHALL read PLT files and color them with gradients.

#### Scenario: T165 Colored sprites equal C++
- **GIVEN** the vectors of a PLT fixture with all 8 color areas and all 256 intensities, for each of the 4 types of palettes, 8 colors with different bytes, one of them above the number of gradients, and the gradients of `gemrb/unhardcoded/bg1/mpal256.bmp`
- **WHEN** a Blood test colors it in the same way
- **THEN** all sprites are equal

#### Scenario: T166 Damaged PLT files
- **GIVEN** the PLT fixture
- **WHEN** a Blood test cuts it at every length, changes the signature, makes the size overflow, and sets a color area to 8
- **THEN** each is refused with `BadImage`, and nothing traps

### Requirement: R60 Loading by name
Packages SHALL load images and palettes by name through the service `Resources`, without knowing the format.

#### Scenario: T167 Formats and errors
- **GIVEN** a layer of `Resources` with `a` as PNG and MOS, `b` as a damaged BMP and as PNG, `c` as a damaged BMP, `d` in all four formats, `e` only as PVRZ, `f` as PNG and PVRZ, and a palette as BMP with 4 bits and as PNG
- **WHEN** a Blood test loads each name as an image, `none` with and without `silent`, and the palettes
- **THEN** `a` is the MOS, `b` is the PNG with one logged error, `d` is the BMP, `e` is the whole texture, `f` is the PNG, `c` and `none` give nothing, `silent` logs nothing, the palettes equal those of the files and are named, and a true color image, as BMP and as PNG, gives a palette without colors

### Requirement: R65 Unusual files
Decoders SHALL ignore the fields that C++ ignores, so that every file that C++ reads with a defined result is read, outside of D42 to D59.

#### Scenario: T177 Unusual files equal C++
- **GIVEN** the vectors of fixtures, each of which differs from a valid file in one point:
  - BMP: 3 planes, 300 used colors, headers of 24 and 36 bytes, compression 3 with 8 and 24 bits, masks that overlap and masks that are 0
  - TIS: a count of 1 with 3 tiles, a section length of 100 and a tile size of 32 with palettes
  - MOS V1 with a block size of 128; MOS V2 and BAM V2 with a block that sticks out of its page and one without width; BAM V2 with a block count of 0
  - compressed MOS, BAM and PVRZ with a wrong stored size and with bytes behind the data
  - PNG with bytes behind `IEND`
  - BAM V1 with a compressed frame without size, and with table offsets of 0 for empty tables
- **WHEN** a Blood test reads the same files
- **THEN** all sprites, frames and cycles are equal: a block outside of its page stays transparent, and the compressed frame without size is missing

#### Scenario: T178 Limits
- **GIVEN** a complete file of each format with more than 32 million pixels, a BAM above 67108864 pixels in total, a compressed file whose content is one byte above 256 MiB, a PNG with a damaged checksum of `tRNS`, a TIS with pages and a tile size of 32, and a BMP with a data offset of 0
- **WHEN** a Blood test reads them
- **THEN** each is refused with `BadImage` (D56 to D59)
