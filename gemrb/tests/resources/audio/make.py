#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Contributors to the GemRB project <https://gemrb.org>
#
# SPDX-License-Identifier: GPL-2.0-or-later

"""Writes the sounds and playlists next to this script: the forms that demo/ does not have.

ogg/stereo.ogg comes from stereo_ogg.c, which needs libvorbisenc:
    cc stereo_ogg.c -lvorbisenc -lvorbis -logg -o /tmp/stereo_ogg && /tmp/stereo_ogg > ogg/stereo.ogg
"""

import random
import struct
from pathlib import Path

HERE = Path(__file__).parent


def write(path, data):
    path = HERE / path
    path.parent.mkdir(exist_ok=True, parents=True)
    path.write_bytes(data)


# --- ACM


class Bits:
    def __init__(self):
        self.value = 0
        self.count = 0

    def put(self, value, bits):
        self.value |= value << self.count
        self.count += bits

    def data(self):
        return self.value.to_bytes((self.count + 7) // 8, "little")


# number of the filling method -> how one or more rows are written; all but these end the sound
PREFIXED = {17: 3, 18: 2, 20: 4, 21: 3, 23: 5, 24: 4, 26: 5, 27: 4}
PAIRED_ZEROS = {17, 20, 23, 26}
PACKED = {19: (5, 27, 3), 22: (7, 125, 3), 29: (7, 121, 2)}
METHODS = [0, *range(3, 17), *PREFIXED, *PACKED]


def column(rnd, bits, method, rows):
    bits.put(method, 5)
    if method == 0:
        return
    if method <= 16:
        for _ in range(rows):
            bits.put(rnd.randrange(1 << method), method)
        return
    if method in PACKED:
        size, codes, per_code = PACKED[method]
        for _ in range(0, rows, per_code):
            bits.put(rnd.randrange(codes), size)
        return
    row = 0
    while row < rows:
        if rnd.random() < 0.4:
            bits.put(0, 1)
            row += 2 if method in PAIRED_ZEROS else 1
        elif method in PAIRED_ZEROS and rnd.random() < 0.3:
            bits.put(1, 2)
            row += 1
        elif method == 23:
            code = rnd.choice([0b0011, 0b1011, None])
            if code is None:
                bits.put(0b111 | rnd.randrange(4) << 3, 5)
            else:
                bits.put(code, 4)
            row += 1
        elif method == 24:
            if rnd.random() < 0.5:
                bits.put(0b001 | rnd.randrange(2) << 2, 3)
            else:
                bits.put(0b011 | rnd.randrange(4) << 2, 4)
            row += 1
        else:
            size = PREFIXED[method]
            ones = 2 if method in PAIRED_ZEROS else 1
            bits.put((1 << ones) - 1 | rnd.randrange(1 << (size - ones)) << ones, size)
            row += 1


def acm(seed, levels, rows, blocks, methods=METHODS, short=0, rate=22050, channels=1, wavc=False):
    rnd = random.Random(seed)
    bits = Bits()
    for block in range(blocks):
        # the first block fills the whole table of values, later ones reuse what they do not fill
        bits.put(15 if block == 0 else rnd.randrange(3, 16), 4)
        bits.put(rnd.randrange(1, 40), 16)
        for _ in range(1 << levels):
            column(rnd, bits, rnd.choice(methods), rows)
    samples = (rows << levels) * blocks - short
    data = struct.pack("<IIHHH", 0x01032897, samples, channels, rate, rows << 4 | levels) + bits.data()
    if wavc:
        head = struct.pack("<4s4sIIIHHHH", b"WAVC", b"V1.0", samples * 2, len(data), 28, channels, 16, rate, 0)
        data = head + data
    return data


for levels in range(11):
    write(f"acm/levels{levels}.acm", acm(levels, levels, 1 + levels % 5 if levels > 6 else 9 - levels, 3 if levels > 6 else 12))
for method in METHODS:
    write(f"acm/method{method:02}.acm", acm(100 + method, 2, 7, 6, [method], short=5))
write("acm/rows6.acm", acm(200, 5, 6, 4))
write("acm/mono.wavc", acm(202, 6, 8, 4, wavc=True))
write("acm/stereo.wavc", acm(203, 7, 16, 6, channels=2, rate=44100, wavc=True, short=2))
# a method that ends the sound in the third block
rnd_bits = Bits()
rnd_ = random.Random(204)
for block in range(3):
    rnd_bits.put(15, 4)
    rnd_bits.put(9, 16)
    for pass_ in range(8):
        column(rnd_, rnd_bits, 25 if (block, pass_) == (2, 5) else 6, 0 if (block, pass_) == (2, 5) else 4)
write("acm/stopped.acm", struct.pack("<IIHHH", 0x01032897, 160, 2, 22050, 4 << 4 | 3) + rnd_bits.data())


# --- WAV


def chunk(name, data):
    return name + struct.pack("<I", len(data)) + data


def wav(channels, bits, frames, seed, rate=22050, tag=1, fact=False, extra=b"", tail=b"", align=None):
    rnd = random.Random(seed)
    size = channels * bits // 8
    data = bytes(rnd.randrange(256) for _ in range(frames * size))
    fmt = struct.pack("<HHIIHH", tag, channels, rate, rate * size, size, bits) + extra
    body = b"WAVE" + chunk(b"fmt ", fmt) + (chunk(b"fact", struct.pack("<I", frames)) if fact else b"")
    body += chunk(b"data", data) + tail
    return b"RIFF" + struct.pack("<I", len(body)) + body


write("wav/mono16.wav", wav(1, 16, 3000, 1))
write("wav/stereo16.wav", wav(2, 16, 3000, 2, rate=44100))
write("wav/mono8.wav", wav(1, 8, 3001, 3, rate=11025))
write("wav/stereo8.wav", wav(2, 8, 3000, 4))
write("wav/fact.wav", wav(1, 16, 500, 5, fact=True))
write("wav/long_fmt.wav", wav(1, 16, 500, 6, extra=b"\0\0"))
write("wav/tail.wav", wav(2, 16, 700, 7, tail=chunk(b"LIST", b"INFOsome text here!!" * 100)))
for frames in (1, 1023, 1024, 1025, 5000):
    write(f"wav/frames{frames}.wav", wav(2, 16, frames, 10 + frames))
write("wav_bad/adpcm.wav", wav(1, 4, 500, 20, tag=17))
write("wav_bad/bits24.wav", wav(1, 24, 500, 21))
write("wav_bad/channels0.wav", b"RIFF" + struct.pack("<I", 40) + b"WAVE" + chunk(b"fmt ", struct.pack("<HHIIHH", 1, 0, 22050, 0, 0, 16)) + chunk(b"data", b"abcd"))
write("wav_bad/channels3.wav", wav(3, 16, 500, 22))
write("wav_bad/no_data.wav", wav(1, 16, 10, 23).replace(b"data", b"dat_"))


# --- Ogg


def ogg_crc(page):
    crc = 0
    for byte in page:
        crc ^= byte << 24
        for _ in range(8):
            crc = (crc << 1 ^ (0x04C11DB7 if crc & 0x80000000 else 0)) & 0xFFFFFFFF
    return crc


def claim_frames(data, frames):
    """Changes the position of the last page, which is the length of the sound, and its checksum."""
    at = data.rindex(b"OggS")
    page = bytearray(data[at:])
    page[6:14] = struct.pack("<q", frames)
    page[22:26] = bytes(4)
    page[22:26] = struct.pack("<I", ogg_crc(page))
    return data[:at] + bytes(page)


write("ogg_bad/claims20.ogg", claim_frames((HERE / "ogg/stereo.ogg").read_bytes(), 10))


# --- MUS

MUS = {
    "loop": "LOOP\r\n4\r\nA1                          @TAG LA\r\nB1        \t                  @TAG LB\r\nC1            LOOP   A1        @TAG LC\r\nD1\r\n",
    "tags": "tags   \n5\nA B A @TAG end\nB LOOP C @TAG EA\nC\nD D @TAG ED\nE A @TAG\n",
    "ending": "Ending\n3\nA1\nA2\nA3 @TAG end\n",
    "spaces": "spaces\t \n3\nSPC1 @TAG SPC2\n \tX1  @TAG  end\nX2\t@TAG\tY\n",
    "mx9000": "mx9000\n2\nmx9000a @TAG mx9000z\nmx9000b mx9000a @TAG end\n",
    "mx0000": "mx0000\n2\nMX0000A\nmx0000b mx0000b @TAG mx0000c\n",
    "missing": "missing\n2\nA NOWHERE Z\nB NOWHERE Z @TAG end\n",
    "one": "one\n1\nA @TAG end\n",
}
for name, text in MUS.items():
    write(f"music/{name}.mus", text.encode())
MUS_BAD = {
    "empty": b"",
    "name_only": b"name",
    "negative": b"x\n-1\nA\nB\n",
    "zero": b"x\n0\nA\n",
    "many": b"x\n1000\nA\nB @TAG end\n",
    "text": b"x\nx\nA\n",
    "long": b"n" * 40 + b"\n2\n" + b"a" * 40 + b" " + b"b" * 40 + b" " + b"c" * 40 + b" @TAG " + b"d" * 40 + b"\nB\n",
    "bytes": b"\xff\xfe\n1\n\xc3\x28 @TAG \xff\n",
    "counted": b"x\n2 #\nA\nB\n",
}
for name, data in MUS_BAD.items():
    write(f"music_bad/{name}.mus", data)
