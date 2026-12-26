#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Contributors to the GemRB project <https://gemrb.org>
#
# SPDX-License-Identifier: GPL-2.0-or-later

"""Writes the small game next to this script: a KEY file and BIF archives of each form.

expected/ holds the compressed archives as they are after decompression.
"""

import struct
import zlib
from pathlib import Path

HERE = Path(__file__).parent
TABLE, TILES, SCRIPT = 0x3F4, 0x3EB, 0x3EF


def tiles(name):
    return bytes(i ^ ord(name[-1]) for i in range(128))


def bif(name, filler=b"filler"):
    # the data of the file "<name> file" is the last part, so that every cut damages it
    file = f"{name} file".encode()
    start = 20 + 2 * 16 + 20
    out = struct.pack("<8s3I", b"BIFFV1  ", 2, 1, 20)
    out += struct.pack("<3I2H", 0, start, len(filler), TABLE, 0)
    out += struct.pack("<3I2H", 1, start + len(filler) + 128, len(file), TABLE, 0)
    out += struct.pack("<4I2H", 1 << 14, start + len(filler), 2, 64, TILES, 0)
    return out + filler + tiles(name) + file


def packed(data):
    name, body = b"packed.bif\0", zlib.compress(data, 9)
    return b"BIF V1.0" + struct.pack("<I", len(name)) + name + struct.pack("<2I", len(data), len(body)) + body


def blocks(data, size=1000):
    out = b"BIFCV1.0" + struct.pack("<I", len(data))
    for at in range(0, len(data), size):
        block = data[at : at + size]
        body = zlib.compress(block, 9)
        out += struct.pack("<2I", len(block), len(body)) + body
    return out


def key():
    archives = [b"data\\Plain.bif\0", b"\\data\\Packed.bif\0", b"data:Blocks.bif\0", b"data\\Missing.bif\0"]
    entries = [
        (b"PLAINA", TABLE, 0, 1),
        (b"PLAINT", TILES, 0, 1 << 14 | 3),
        (b"PACKEDA", TABLE, 1, 1),
        (b"PACKEDT", TILES, 1, 1 << 14),
        (b"BLOCKSA", TABLE, 2, 1),
        (b"BLOCKST", TILES, 2, 1 << 14),
        (b"LOSTA", TABLE, 3, 1),
        (b"NOMEMBER", TABLE, 0, 7),
        (b"TWICE", TABLE, 1, 1),
        (b"Twice", TABLE, 0, 1),
        (b"", TABLE, 0, 1),
        (b"PLAINA", 0x999, 1, 1),
        (b"ai", SCRIPT, 0, 1),
        (b"LONGNAME", TABLE, 0, 1),
    ]
    names = b"".join(archives)
    at = 24 + 12 * len(archives)
    out = struct.pack("<8s4I", b"KEY V1  ", len(archives), len(entries), 24, at + len(names))
    for name in archives:
        out += struct.pack("<2I2H", 0, at, len(name), 1)
        at += len(name)
    out += names
    for name, kind, archive, member in entries:
        out += struct.pack("<8sHI", name, kind, archive << 20 | member)
    return out


def write(path, data):
    path = HERE / path
    path.parent.mkdir(exist_ok=True, parents=True)
    path.write_bytes(data)


large = bif("blocks", b"0123456789" * 250)
write("chitin.key", key())
write("data/plain.bif", bif("plain"))
write("data/packed.cbf", packed(bif("packed")))
write("cd1/data/PLAIN.BIF", bif("cd1"))
write("cd1/data/blocks.bif", blocks(large))
write("lang/Plain.bif", bif("lang"))
write("expected/packed.cbf", bif("packed"))
write("expected/blocks.bif", large)
