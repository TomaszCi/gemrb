#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Contributors to the GemRB project <https://gemrb.org>
#
# SPDX-License-Identifier: GPL-2.0-or-later

"""Writes the images next to this script: the forms of each format that demo/ does not have.

expected/ holds what the C++ code gets wrong: .rgba files are the colors row by row from the top, .idx files the indexes.
"""

import random
import struct
import zlib
from pathlib import Path

HERE = Path(__file__).parent
GREEN = (0, 255, 0)


def write(path, data):
    path = HERE / path
    path.parent.mkdir(exist_ok=True, parents=True)
    path.write_bytes(data)


def expect(name, colors, indexes=None):
    write(f"expected/{name}.rgba", b"".join(bytes(c) for c in colors))
    if indexes is not None:
        write(f"expected/{name}.idx", bytes(indexes))


def rows(items, width):
    return [items[i : i + width] for i in range(0, len(items), width)]


def noise(rnd, count, limit=256):
    return [rnd.randrange(limit) for _ in range(count)]


def color(rnd, channels=3):
    return tuple(noise(rnd, channels))


# --- BMP


def bmp(size, bits, body, palette=b"", used=0, header=40, masks=None):
    offset = 14 + header + len(palette)
    out = struct.pack("<2s3I", b"BM", offset + len(body), 0, offset)
    out += struct.pack("<IiiHHIIiiII", header, *size, 1, bits, 3 if masks else 0, len(body), 2835, 2835, used, 0)
    extra = struct.pack("<4I", *masks) if masks else b""
    return out + extra.ljust(header - 40, b"\0") + palette + body


def bmp_rows(lines):
    return b"".join(line + bytes(-len(line) % 4) for line in reversed(lines))


def nibbles(line):
    line = line + [0] * (len(line) % 2)
    return bytes(a << 4 | b for a, b in zip(line[::2], line[1::2]))


def indexed_bmp(name, size, bits, colors, limit, short=False):
    rnd = random.Random(name)
    pixels = noise(rnd, size[0] * size[1], limit)
    pack = nibbles if bits == 4 else bytes
    table = b"".join(struct.pack("4B", b, g, r, a) for r, g, b, a in colors)
    body = bmp_rows([pack(line) for line in rows(pixels, size[0])])
    write(f"bmp/{name}.bmp", bmp(size, bits, body, table, len(colors) if short else 0))
    # an alpha of 0 is opaque, and so are the missing colors
    full = [(r, g, b, a or 255) for r, g, b, a in colors] + [(0, 0, 0, 255)] * (2**bits - len(colors))
    return pixels, [full[i] for i in pixels]


def bmps():
    rnd = random.Random("bmp")

    def colors(count, alpha=(0,)):
        return [color(rnd) + (rnd.choice(alpha),) for _ in range(count)]

    indexed_bmp("bit4", (10, 5), 4, colors(16, (0, 255, 90)), 16)
    indexed_bmp("bit8", (7, 4), 8, colors(256, (0, 255, 90)), 256)
    indexed_bmp("bit8_green", (6, 5), 8, [GREEN + (0,)] + colors(255), 3)
    # D43: C++ expects rows of 4 bytes, these have 8
    pixels, drawn = indexed_bmp("bit4_odd", (9, 3), 4, colors(16), 16)
    expect("bit4_odd", drawn, pixels)
    # D42
    pixels, drawn = indexed_bmp("bit4_short", (8, 4), 4, colors(5), 16, True)
    expect("bit4_short", drawn, pixels)
    pixels, drawn = indexed_bmp("bit8_short", (8, 4), 8, colors(20), 40, True)
    expect("bit8_short", drawn, pixels)

    pixels = [GREEN if i % 7 == 0 else color(rnd) for i in range(5 * 4)]
    write("bmp/bit24.bmp", bmp((5, 4), 24, bmp_rows([b"".join(bytes(c[::-1]) for c in line) for line in rows(pixels, 5)])))

    pixels = [(0, 255, 0, 255) if i % 7 == 0 else color(rnd, 4) for i in range(5 * 4)]

    def words(order):
        return bmp_rows([b"".join(bytes(c[i] for i in order) for c in line) for line in rows(pixels, 5)])

    bgra, rgba = (2, 1, 0, 3), (0, 1, 2, 3)
    bgra_masks = (0xFF0000, 0xFF00, 0xFF, 0xFF000000)
    write("bmp/bit32_v3.bmp", bmp((5, 4), 32, words(bgra), header=56, masks=bgra_masks))
    write("bmp/bit32_v5.bmp", bmp((5, 4), 32, words(rgba), header=124, masks=(0xFF, 0xFF00, 0xFF0000, 0xFF000000)))
    write("bmp/bit32_noalpha.bmp", bmp((5, 4), 32, words(bgra), header=56, masks=bgra_masks[:3] + (0,)))
    # green is only a color key without an alpha channel
    lines = [b"".join(bytes(c[2::-1]) for c in line) for line in rows(pixels, 5)]
    write("bmp/bit24_v5.bmp", bmp((5, 4), 24, bmp_rows(lines), header=124))
    # D44: the fourth byte has no meaning, and green is the color key
    write("bmp/bit32_plain.bmp", bmp((5, 4), 32, words(bgra)))
    expect("bit32_plain", [c[:3] + (0 if c[:3] == GREEN else 255,) for c in pixels])


# --- PNG


def chunk(kind, data):
    return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data))


def filtered(rnd, line, above, step):
    kind = rnd.randrange(5)
    out = [kind]
    for i, value in enumerate(line):
        a = line[i - step] if i >= step else 0
        b = above[i]
        c = above[i - step] if i >= step else 0
        p = a + b - c
        paeth = min((abs(p - a), 0, a), (abs(p - b), 1, b), (abs(p - c), 2, c))[2]
        out.append((value - (0, a, b, (a + b) // 2, paeth)[kind]) & 255)
    return bytes(out)


def png(name, size, depth, kind, samples, palette=None, alpha=None, interlaced=False):
    """samples: a tuple of numbers for each pixel"""
    rnd = random.Random(name)
    bits = depth * len(samples[0])
    image = rows(samples, size[0])
    passes = [(0, 0, 1, 1)]
    if interlaced:
        passes = [(0, 0, 8, 8), (4, 0, 8, 8), (0, 4, 4, 8), (2, 0, 4, 4), (0, 2, 2, 4), (1, 0, 2, 2), (0, 1, 1, 2)]
    data = b""
    for x, y, dx, dy in passes:
        above = None
        for line in image[y::dy]:
            text = "".join(f"{value:0{depth}b}" for pixel in line[x::dx] for value in pixel)
            text += "0" * (-len(text) % 8)
            line = [int(text[i : i + 8], 2) for i in range(0, len(text), 8)]
            if line:
                data += filtered(rnd, line, above or [0] * len(line), max(bits // 8, 1))
                above = line
    out = b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">2I5B", *size, depth, kind, 0, 0, interlaced))
    if palette:
        out += chunk(b"PLTE", b"".join(bytes(c) for c in palette))
    if alpha is not None:
        out += chunk(b"tRNS", alpha)
    packed = zlib.compress(data, 9)
    half = len(packed) // 2
    write(f"png/{name}.png", out + chunk(b"IDAT", packed[:half]) + chunk(b"IDAT", packed[half:]) + chunk(b"IEND", b""))


def pngs():
    rnd = random.Random("png")

    def indexes(count, limit):
        return [(i,) for i in noise(rnd, count, limit)]

    size = (11, 9)
    count = size[0] * size[1]
    palette = [color(rnd) for _ in range(256)]
    for alphas in (0, 1, 2, 256):
        # one alpha value makes index 0 the color key, whatever the value is
        alpha = bytes(noise(rnd, alphas)) if alphas else None
        png(f"alpha{alphas}", size, 8, 3, indexes(count, 256 if alphas == 256 else 5), palette, alpha)
    png("colors3", size, 8, 3, indexes(count, 3), palette[:3])
    png("interlaced", size, 8, 3, indexes(count, 256), palette, interlaced=True)
    png("interlaced_rgba", size, 8, 6, [color(rnd, 4) for _ in range(count)], interlaced=True)
    key = color(rnd)
    colors = [key if i % 5 == 0 else color(rnd) for i in range(count)]
    png("rgb_key", size, 8, 2, colors, alpha=struct.pack(">3H", *key))
    png("rgb16", size, 16, 2, [tuple(noise(rnd, 3, 65536)) for _ in range(count)])
    png("rgba16", size, 16, 6, [tuple(noise(rnd, 4, 65536)) for _ in range(count)])

    # D47
    for depth in (1, 2, 4):
        pixels = indexes(count, 2**depth)
        png(f"palette_bit{depth}", size, depth, 3, pixels, palette[: 2**depth])
        expect(f"palette_bit{depth}", [palette[i] + (255,) for (i,) in pixels], [i for (i,) in pixels])
    # D46
    for depth in (1, 2, 4, 8, 16):
        pixels = indexes(count, 2**depth)
        png(f"gray{depth}", size, depth, 0, pixels)
        gray = [v >> 8 if depth == 16 else v * 255 // (2**depth - 1) for (v,) in pixels]
        expect(f"gray{depth}", [(v, v, v, 255) for v in gray])
    for depth in (8, 16):
        pixels = [tuple(noise(rnd, 2, 2**depth)) for _ in range(count)]
        png(f"gray_alpha{depth}", size, depth, 4, pixels)
        expect(f"gray_alpha{depth}", [(v >> depth - 8,) * 3 + (a >> depth - 8,) for v, a in pixels])


# --- PVRZ

DXT1, DXT5 = 7, 11


def packed(data):
    return struct.pack("<I", len(data)) + zlib.compress(data, 9)


def pvr(size, kind, blocks, big=False, meta=b""):
    out = struct.pack(
        ">4sIQ9I" if big else "<4sIQ9I", b"\x03RVP" if big else b"PVR\x03", 0, kind, 0, 0, size[1], size[0], 1, 1, 1, 1, len(meta)
    )
    return out + meta + blocks


def random_blocks(name, size, kind):
    rnd = random.Random(name)
    count = ((size[0] + 3) // 4) * ((size[1] + 3) // 4)
    return bytes(noise(rnd, count * (8 if kind == DXT1 else 16)))


def dxt1(size, blocks):
    """The colors of a DXT1 texture, as C++ calculates them for a width that is a multiple of 4."""
    image = {}
    across = (size[0] + 3) // 4
    for at in range(0, len(blocks), 8):
        one, two, bits = struct.unpack_from("<HHI", blocks, at)
        a, b = [((c >> 11) * 8, (c >> 5 & 63) * 4, (c & 31) * 8) for c in (one, two)]
        colors = [a + (255,), b + (255,)]
        if one > two:
            colors.append(tuple((2 * p + q) // 3 for p, q in zip(a, b)) + (255,))
            colors.append(tuple((p + 2 * q) // 3 for p, q in zip(a, b)) + (255,))
        else:
            colors.append(tuple((p + q) // 2 for p, q in zip(a, b)) + (255,))
            colors.append((0, 0, 0, 0))
        left, top = at // 8 % across * 4, at // 8 // across * 4
        for i in range(16):
            image[left + i % 4, top + i // 4] = colors[bits >> 2 * i & 3]
    return [image[x, y] for y in range(size[1]) for x in range(size[0])]


def textures():
    size = (16, 12)
    for name, kind in (("dxt1", DXT1), ("dxt5", DXT5)):
        blocks = random_blocks(name, size, kind)
        write(f"pvrz/{name}.pvrz", packed(pvr(size, kind, blocks)))
        write(f"pvrz/{name}_plain.pvrz", pvr(size, kind, blocks))
        write(f"pvrz/{name}_big.pvrz", pvr(size, kind, blocks, big=True))
        write(f"pvrz/{name}_meta.pvrz", pvr(size, kind, blocks, meta=b"some metadata"))
    # D48
    size = (6, 8)
    blocks = random_blocks("narrow", size, DXT1)
    write("pvrz/narrow.pvrz", packed(pvr(size, DXT1, blocks)))
    expect("narrow", dxt1(size, blocks))
    # the pages of the files below
    for name, size, kind in (
        ("mos9001", (16, 16), DXT5),
        ("mos9002", (16, 16), DXT1),
        ("a2600n00", (128, 64), DXT1),
        ("a2600n12", (64, 64), DXT5),
        ("a010000", (64, 64), DXT1),
    ):
        write(f"pages/{name}.pvrz", packed(pvr(size, kind, random_blocks(name, size, kind))))


# --- MOS


def bgra(colors):
    return b"".join(struct.pack("4B", c[2], c[1], c[0], c[3] if len(c) > 3 else 0) for c in colors)


def mos(name, width, height, alphas=(0,), block=64):
    rnd = random.Random(name)
    across, down = (width + 63) // 64, (height + 63) // 64
    palettes, offsets, pixels = b"", b"", b""
    for y in range(down):
        for x in range(across):
            colors = [(GREEN if i == 3 else color(rnd)) + (alphas[i % len(alphas)],) for i in range(8)]
            palettes += bgra(colors + [color(rnd)] * 248)
            offsets += struct.pack("<I", len(pixels))
            pixels += bytes(noise(rnd, min(64, width - 64 * x) * min(64, height - 64 * y), 8))
    return struct.pack("<8s4H2I", b"MOS V1  ", width, height, across, down, block, 24) + palettes + offsets + pixels


def mos_v2(blocks):
    data = b"".join(struct.pack("<7I", *block) for block in blocks)
    return struct.pack("<8s4I", b"MOS V2  ", 20, 15, len(blocks), 24) + data


def moses():
    write("mos/square.mos", mos("square", 64, 64))
    write("mos/row.mos", mos("row", 65, 1))
    write("mos/packed.mos", b"MOSCV1  " + packed(mos("packed", 130, 70)))
    # C++ ignores the alpha, also that of green
    write("mos/alpha.mos", mos("alpha", 65, 1, (90, 0, 255, 100)))
    # page, source, size, destination; the last block lies on parts of the others
    write("mos/pages.mos", mos_v2([(9001, 0, 0, 12, 9, 0, 0), (9002, 1, 2, 8, 14, 12, 0), (9001, 5, 3, 9, 7, 8, 4)]))


# --- TIS


def tises():
    rnd = random.Random("tis")
    # index 9 is almost green
    greens = [{0: GREEN}, {0: GREEN, 7: GREEN}, {7: GREEN}, {7: (4, 78, 4), 9: (1, 200, 3)}, {}]
    tiles = b""
    for i, special in enumerate(greens):
        alpha = (0, 60, 255) if i == 4 else (0,)
        colors = [special.get(j, (5 + rnd.randrange(250),) + color(rnd, 2)) + (rnd.choice(alpha),) for j in range(256)]
        tiles += bgra(colors) + bytes(noise(rnd, 4096, 12))
    write("tis/tiles.tis", struct.pack("<8s4I", b"TIS V1  ", len(greens), 5120, 24, 64) + tiles)
    write("tis/bare.tis", tiles[:10240])
    # page, x, y; page 5 does not exist, and the last tile sticks out of its page
    blocks = [(0, 0, 0), (0, 64, 0), (12, 0, 0), (0, 30, 0), (5, 0, 0), (0xFFFFFFFF, 0, 0), (12, 0, 0), (12, 1, 0)]
    data = b"".join(struct.pack("<3I", *block) for block in blocks)
    write("tis/ar2600n.tis", struct.pack("<8s4I", b"TIS V1  ", len(blocks), 12, 24, 64) + data)
    write("tis/ar0100.tis", struct.pack("<9I", 0, 0, 0, 0xFFFFFFFF, 0, 0, 0, 0, 0))


# --- PLT


def plts():
    # all 256 intensities of each of the 8 color areas
    pixels = [(i & 255, i >> 8) for i in range(2048)]
    random.Random("plt").shuffle(pixels)
    write("plt/areas.plt", struct.pack("<8s8x2I", b"PLT V1  ", 64, 32) + b"".join(bytes(p) for p in pixels))


# --- BAM


def bam(key, colors, frames, cycles):
    """frames: width, height, origin and data, compressed if it is a list"""
    table = [n for cycle in cycles for n in cycle]
    palette_at = 24 + 12 * len(frames) + 4 * len(cycles)
    data_at = palette_at + 1024 + 2 * len(table)
    out = struct.pack("<8sHBB3I", b"BAM V1  ", len(frames), len(cycles), key, 24, palette_at, palette_at + 1024)
    data = b""
    for w, h, x, y, content in frames:
        plain = 0 if isinstance(content, list) else 1 << 31
        out += struct.pack("<2H2hI", w, h, x, y, data_at + len(data) | plain)
        data += bytes(content)
    first = 0
    for cycle in cycles:
        out += struct.pack("<2H", len(cycle), first)
        first += len(cycle)
    return out + bgra(colors) + struct.pack(f"<{len(table)}H", *table) + data


def bam_v2(blocks):
    out = struct.pack("<8s6I", b"BAM V2  ", 2, 2, len(blocks), 32, 56, 64)
    out += struct.pack("<2H2h2H", 10, 8, 4, -3, 0, 2) + struct.pack("<2H2h2H", 16, 9, 0, 6, 2, 2)
    out += struct.pack("<4H", 2, 0, 1, 1)
    return out + b"".join(struct.pack("<7I", *block) for block in blocks)


def bams():
    rnd = random.Random("bam")
    colors = [color(rnd) + (rnd.choice((0, 255, 100)),) for _ in range(256)]
    frames = [
        (6, 4, 3, -2, bytes(noise(rnd, 24, 8))),
        # 5 is the color key, and the number behind it counts the pixels after the first one
        (5, 3, -4, 7, [1, 5, 3, 2, 5, 0, 9, 200, 5, 1, 3, 4, 6, 7]),
        (4, 4, 0, 0, [7, 8, 5, 6, 1, 2, 5, 250]),
        (3, 2, 1, 1, [1, 2, 3, 4, 6, 7]),
    ]
    write("bam/v1.bam", bam(5, colors, frames, [[0, 1, 2, 3], [], [3, 3, 1]]))
    # D51, so it has no vectors
    frames = [(2, 1, i, 0, bytes([i, i + 1])) for i in range(3)]
    # the first frame of the empty cycle is behind the table
    data = bytearray(bam(200, colors, frames, [[1, 0], []]))
    struct.pack_into("<H", data, 24 + 12 * 3 + 4 + 2, 5000)
    write("bam/empty_cycle.bam", data)
    write("cycles.bam", bam(200, colors, frames, [[2, 0, 2], [], [9]]))

    # page, source, size, destination in the frame
    write("bam/v2.bam", bam_v2([(9001, 0, 0, 6, 8, 0, 0), (9002, 3, 1, 4, 7, 6, 1), (9002, 0, 0, 16, 5, 0, 0), (9001, 2, 9, 5, 4, 8, 5)]))


# --- Files with one unusual field, which C++ ignores


def read(path):
    return (HERE / path).read_bytes()


def patched(data, *fields):
    """fields: position, format and value"""
    data = bytearray(data)
    for at, form, value in fields:
        struct.pack_into("<" + form, data, at, value)
    return bytes(data)


def unusual_bmps():
    rnd = random.Random("unusual bmp")
    plain = read("bmp/bit8.bmp")
    write("unusual/planes.bmp", patched(plain, (26, "H", 3)))
    write("unusual/used300.bmp", patched(plain, (46, "I", 300)))
    for header in (24, 36):
        short = plain[: 14 + header] + plain[54:]
        write(f"unusual/header{header}.bmp", patched(short, (2, "I", len(short)), (10, "I", 14 + header + 1024), (14, "I", header)))
    masks = (0xFF0000, 0xFF00, 0xFF, 0xFF000000)
    for header in (56, 124):
        write(f"unusual/masks8_{header}.bmp", bmp((7, 4), 8, plain[54 + 1024 :], plain[54 : 54 + 1024], header=header, masks=masks))
        body = bmp_rows([bytes(GREEN) + bytes(noise(rnd, 12)) for _ in range(4)])
        write(f"unusual/masks24_{header}.bmp", bmp((5, 4), 24, body, header=header, masks=masks))
    whole = read("bmp/bit32_v3.bmp")
    write("unusual/masks_overlap.bmp", patched(whole, (54, "I", 0xFF00)))
    write("unusual/masks_same_alpha.bmp", patched(whole, (66, "I", 0xFF)))
    write("unusual/masks_zero.bmp", patched(whole, (54, "I", 0), (62, "I", 0)))


def unusual_files():
    unusual_bmps()
    # the header says less than the file has
    tiles = read("tis/tiles.tis")[: 24 + 3 * 5120]
    write("unusual/count1.tis", patched(tiles, (8, "I", 1)))
    write("unusual/section100.tis", patched(tiles, (8, "I", 3), (12, "I", 100)))
    write("unusual/size32.tis", patched(tiles, (8, "I", 3), (20, "I", 32)))

    write("unusual/block128.mos", mos("row", 65, 1, block=128))
    first, second, third = (9001, 0, 0, 12, 9, 0, 0), (9002, 1, 2, 8, 14, 12, 0), (9001, 5, 3, 9, 7, 8, 4)
    write("unusual/outside_page.mos", mos_v2([first, (9002, 10, 2, 8, 14, 12, 0), third]))
    write("unusual/no_width.mos", mos_v2([first, second, (9001, 5, 3, 0, 7, 8, 4)]))

    first, second, rest = (9001, 0, 0, 6, 8, 0, 0), (9002, 3, 1, 4, 7, 6, 1), [(9002, 0, 0, 16, 5, 0, 0), (9001, 2, 9, 5, 4, 8, 5)]
    write("unusual/outside_page.bam", bam_v2([first, (9002, 13, 1, 4, 7, 6, 1)] + rest))
    write("unusual/no_width.bam", bam_v2([(9001, 0, 0, 0, 8, 0, 0), second] + rest))
    write("unusual/count0.bam", patched(read("bam/v2.bam"), (16, "I", 0)))
    write("unusual/empty_v2.bam", struct.pack("<8s6I", b"BAM V2  ", 0, 0, 0, 0, 0, 0))
    colors = [color(random.Random("unusual bam"))] * 256
    frame = (2, 1, 0, 0, bytes([1, 2]))
    write("unusual/frame_without_size.bam", bam(5, colors, [(0, 3, 1, 2, []), frame], [[0, 1]]))
    # the numbers of the cycles are at offset 20, the frames at 12
    write("unusual/no_numbers.bam", patched(bam(5, colors, [frame], [[]]), (20, "I", 0)))
    write("unusual/no_frames.bam", patched(bam(5, colors, [], []), (12, "I", 0), (20, "I", 0)))

    for name, magic, data in (
        ("row.mos", b"MOSCV1  ", read("mos/row.mos")),
        ("v1.bam", b"BAMCV1  ", read("bam/v1.bam")),
        ("dxt1.pvrz", b"", read("pvrz/dxt1_plain.pvrz")),
    ):
        write(f"unusual/small_{name}", magic + patched(packed(data), (0, "I", 7)))
        write(f"unusual/large_{name}", magic + patched(packed(data), (0, "I", len(data) + 1000)))
        write(f"unusual/behind_{name}", magic + packed(data) + b"some bytes")
    for name in ("alpha2", "rgb16"):
        write(f"unusual/behind_{name}.png", read(f"png/{name}.png") + b"some bytes")


bmps()
pngs()
textures()
moses()
tises()
plts()
bams()
unusual_files()
