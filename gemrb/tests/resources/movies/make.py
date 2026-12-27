#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Contributors to the GemRB project <https://gemrb.org>
# SPDX-License-Identifier: GPL-2.0-or-later

"""Synthetic WS-08 clips. Only names listed in MovieVectors.h are C++ inputs."""
import gzip
import random
import re
from collections import Counter
from pathlib import Path
from struct import pack

HERE = Path(__file__).resolve().parent
MVE = b'Interplay MVE File\x1a\0\x1a\0\0\x01\x33\x11'
manifest = ['clip width height frames period(s) channels rate samples/frame intent']


def words(*values):
    return pack('<%dH' % len(values), *values)


def ints(*values):
    return pack('<%dI' % len(values), *values)


def save(name, data):
    (HERE / (name + '.mve')).write_bytes(data)


class Bits:
    def __init__(self):
        self.data = bytearray()
        self.n = 0

    def put(self, value, size):
        assert 0 <= value < 1 << size
        rest = value
        while size:
            offset = self.n % 8
            if not offset:
                self.data.append(0)
            take = min(8 - offset, size)
            self.data[-1] |= (rest & ((1 << take) - 1)) << offset
            self.n += take
            rest >>= take
            size -= take
        return value

    def finish(self):
        return bytes(self.data) + bytes(-len(self.data) % 4)


def transform(frame, mode):
    # 16000 Hz. 22 bands for DCT, 25 for stereo RDFT.
    b = Bits()
    rdft = mode == 'rdft'
    if not rdft:
        b.put(0, 2)
    for channel in range(2 if mode == 'dct' else 1):
        for v in (1024 + frame * 128, 256 + frame * 32):
            b.put(23, 5)
            b.put(0 if mode == 'mono' else v, 23)
            b.put(channel, 1)
        b.put(0, 8 * (25 if rdft else 22))
        for _ in range(2 if rdft else 1):
            b.put(31, 5)  # 64 groups of eight
            b.put(0, 4)
    return ints(960 if mode == 'mono' else 1920) + b.finish()


def bundle(b, i, values, width):
    blocks = width // 8
    units = [blocks, blocks // 2, blocks * 64, width, blocks, blocks, blocks, blocks, blocks * 48]
    b.put(len(values), (units[i] + 511).bit_length())
    if not values:
        return
    if i in (6, 7):
        assert len(values) == 1
        b.put(values[0], 11)  # positive inter DC includes zero sign
        return
    if i != 3:
        b.put(0, 1)
    for v in values:
        if i == 0:
            # VLC 1 with fill promoted to symbol zero.
            k = [6, 0, 1, 2, 3, 4, 5, 7, 8, 9].index(v)
            b.put([0, 1, 3, 5, 7, 9, 11, 13, 15, 19][k], [1, 4, 5][min(k, 2)])
        elif i == 2:
            b.put(v >> 4, 4)
            b.put(v & 15, 4)
        elif i == 3:
            b.put(v, 8)
        else:
            b.put(abs(v), 4)
            if i in (4, 5) and v:
                b.put(int(v < 0), 1)


def plane(width, height, p, f, bars, bad):
    b = Bits()
    b.put(0x611, 12)  # tree 1, explicit list, one symbol, 6
    b.put(0, 22 * 4)
    w, h = width // 8, height // 8
    bench = width > 32
    ended = set()
    for y in range(h):
        types, sub, colors, patterns, xs, ys, intra, inter, runs = sources = [[] for _ in range(9)]
        extra = []
        x = 0
        while x < w:
            color = (40 + 25 * f + 6 * x + 3 * y) % 220 if not p else 70 + 40 * p + f
            code = 6
            if bars:
                color = 128 if p else (16 if x < 2 else 235)
            elif bad == 'early':
                code = 0 if f or not x + y else 2 if (x, y) == (1, 0) else 6
            elif bench:
                color = 70 + 15 * f + 20 * p
                code = ([6, 8, 6, 8] if not f else [6, 8, 2, 0])[x % 4]
                if x == 0 and not p:
                    code = 7 if f else 5
            elif not p and y == 0:
                code = [[9, 8, 3, 5], [2, 4, 7, 6], [1, None, 6, 6], [0, 2, 8, 6]][f][x]
            elif not p and y == 1 and f == 2 and x == 0:
                types.append(1)
                x += 2
                continue
            types.append(code)
            if code in (2, 4, 7):
                xs.append(-8 if x or bad == 'motion' else 8)
                ys.append(0)
            if code == 1:
                sub.append(8)
                x += 1
            if code in (1, 8):
                colors.extend([color, color + 25])
                patterns.extend([85, 170] * 4)
            elif code == 6:
                colors.append(color)
            elif code == 9:
                colors.extend(range(64))
            elif code == 3:
                runs.extend([15] * 4)
                colors.extend([70, 90, 110, 130])
                extra.append((0xf0, 8))
            elif code == 4:
                extra.extend([(0, 7), (0, 3), (8, 4), (0, 2)])  # add one at (0,0)
            elif code in (5, 7):
                (intra if code == 5 else inter).append(100 if code == 5 else 12)
                extra.extend([(4, 4), (8, 10), (0, 15), (0, 4)])  # AC[1] = +8
            x += 1
        for i, values in enumerate(sources):
            if i not in ended:
                bundle(b, i, values, width)
                if not values:
                    ended.add(i)
            else:
                assert not values
        for value, n in extra:
            b.put(value, n)
    return b.finish()


def container(packets, w, h, *sound):
    # sound is the rate and the flags of the only track.
    frames = len(packets)
    track = ints(1920) + words(*sound) + ints(0) if sound else b''
    pos = 44 + len(track) + 4 * (frames + 1)
    offsets = []
    for n, packet in enumerate(packets):
        offsets.append(pos | int(n % 4 == 0))
        pos += len(packet)
    data = b'BIKi' + ints(pos - 8, frames, max(map(len, packets)), frames, w, h, 30, 1, 0, int(bool(track)))
    return data + track + ints(*offsets, pos) + b''.join(packets)


def bink(name, mode='dct', size=(32, 32), frames=4, bad=''):
    w, h = size
    channels = {'mono': 1, 'none': 0}.get(mode, 2)
    packets = []
    for n in range(frames):
        f = n % 4
        fault = bad if n == 1 or bad == 'early' else ''
        audio = transform(f, mode) if channels else b''
        if bad == 'count' and n in (1, 2):  # part of a second block, and more than two blocks
            audio = ints([1924, 4000][n - 1]) + audio[4:]
        if fault == 'spare':
            audio += bytes(4)
        if fault == 'cut':
            audio = audio[:-4]
        planes = [plane(w >> bool(p), h >> bool(p), p, f, name == 'luma', fault) for p in range(3)]
        video = ints(len(planes[0]) + 4) + b''.join(planes) + bytes(4)  # bit-reader lookahead
        if fault == 'bundle':
            video = video[:18]
        length = len(audio) + (len(video) + 4 if fault == 'larger' else 0)
        packets.append((ints(length) + audio if channels else b'') + video)
    flags = 0x4000 | (channels == 2) * 0x2000 | (mode != 'rdft') * 0x1000
    data = container(packets, w, h, *([16000, flags] if channels else []))
    if frames == 4:
        save(name, data)
    if bad in ('', 'count', 'spare'):
        intent = 'raw/pattern/run/intra; motion/residue/inter/fill; scaled checker; skip/motion/pattern/fill'
        if frames == 60:
            intent = 'intra/fill/pattern then inter/motion/skip, repeat every four'
        if name == 'luma':
            intent = 'neutral black/white halves'
        if bad:
            intent = {'count': 'packets 2 and 3 state 1924 and 4000 bytes, but hold 1920',
                      'spare': 'packet 2 has 4 bytes behind its block'}[bad]
        manifest.append(f'{name} {w} {h} {frames} 1/30 {channels} {16000 if channels else 0} {480*channels} {mode} {intent}')
    return compact(data, len(data) - sum(map(len, packets)), 0) if frames == 60 else data


def seg(op, body=b'', version=0):
    assert len(body) <= 65000
    return words(len(body)) + bytes([op, version]) + body


def chunk(kind, *segments):
    body = b''.join(segments)
    return words(len(body), kind) + body


def sound(flags, n, bad):
    silence = flags == 0 and n == 1
    if flags == 0:
        data, length = bytes([0, 128, 255]), 3
    elif flags == 6:
        data, length = words(32766) + bytes([10, 137, 137, 137]), 10
    elif flags == 7:
        data, length = words(32766, 32769) + bytes([10, 246, 255, 1]), 12
    else:
        data, length = pack('<4h', n + 1, -500 - n, 30000, -31000), 8
    if bad == 'compressed':
        data = data[:-1]
    packet = seg(9 if silence else 8, words(n, 1, length) + (b'' if silence else data))
    return seg(8, words(n, 2, 4) + b'junk') + packet


def video(rgb, codes, values, n):
    def pixels(*args):
        return words(*args) if rgb else bytes(args)

    main = bytearray()
    motion = bytearray() if rgb else main
    for i, code in enumerate(codes):
        if code in (2, 3, 4):
            motion.append(0x80 if code == 4 else 0)
        elif code == 5:
            main += bytes([248, 0])
        elif code == 7:
            main += pixels(1, 2) + bytes([85, 170]) * 4
        elif code == 8:
            main += (pixels(1, 3) + bytes([15, 240])) * 4
        elif code == 9:
            main += pixels(1, 2, 3, 4) + bytes([228]) * 16
        elif code == 10:
            main += (pixels(1, 2, 3, 4) + bytes([27]) * 4) * 4
        elif code in (11, 12, 13):
            main += pixels(1, 2, 3, 4) * {11: 16, 12: 4, 13: 1}[code]
        elif code == 14:
            main += pixels(values[i % len(values)])
        elif code == 15:
            main += pixels(2, 3)
    if rgb:
        main = words(len(main) + 2) + main + motion
    return seg(17, words(0, 0, 0, 0, 0, 0, int(n > 0)) + main)


def interplay(name, rgb=False, flags=3, frames=4, bad=''):
    bars = name in ('bars', 'green')
    w, h = (640, 480) if frames == 60 else (32, 16 if bars else 32)
    palette = seg(12, words(1, 4) + bytes([63, 0, 0, 0, 63, 0, 0, 0, 63, 63, 63, 63]))
    setup = chunk(2, seg(10, words(w, h, 0)), seg(5, words(w // 8, h // 8, 2, int(rgb)), 2),
                  seg(2, ints(0xffffffff if bad == 'timer' else 20000) + words(2)),
                  b'' if rgb else palette)
    audio = chunk(0, seg(3, words(0, flags, 22050) + ints(900001 if bad == 'storage' else 1024), 1))
    data = MVE + setup + audio
    for frame in range(frames):
        n = frame % 4
        fault = bad if n == 1 else ''
        values = [1, 2, 3, 4]
        prefix = sound(flags, n, fault)
        if frames == 60:
            codes = ([14, 15, 7, 14] if n % 4 == 0 else [0, 4, 15, 14]) * 1200
            values = [31 + n, 992, 32767, 1024 + n]
        elif bars:
            codes = [14] * 8
            values = [992, 31, 31744, 32767] if rgb else values
        elif n == 0:
            codes = list(range(7, 16)) + [14] * 7
        elif n == 1:
            codes = [0] * 15 + [14]
            prefix += seg(0x42, b'ext')
            if not rgb:
                prefix += seg(12, words(1, 1) + bytes([33, 22, 11]))
        else:
            codes = [2, 3, 4, 5, 1, 0, 0, 0] + [14] * 8
            values = [n, 1, 3, 4]
        if fault == 'opcode':
            codes[0] = 6
        if fault == 'under':
            codes[0] = 5  # 8 pixels before the picture
        if fault == 'over':
            codes[-1] = 2  # 8 pixels behind it
        if fault == 'palette':
            prefix += seg(12, words(254, 2) + bytes(6))
        if fault == 'segment':
            prefix += words(90, 0x42)
        mapping = seg(15, bytes(a | b << 4 for a, b in zip(codes[::2], codes[1::2])))
        if bad == 'map' or (n == 3 and not bars and frames == 4):
            mapping = b''
        body = b'' if bad == 'map' and n == 0 else video(rgb, codes, values, n)
        data += chunk(3, prefix, mapping, body, seg(7))
    data += chunk(5, seg(0))
    if frames == 4:
        save(name, data)
    if not bad:
        intent = '7..15; copy+fill; 23451000+fills; reuse map'
        if bars:
            intent = 'green/blue/red/white' if rgb else 'red/green/blue/white; second packet silent'
        elif frames == 60:
            intent = 'fill/dither/checker then delta/motion/dither/fill'
        elif not rgb:
            intent += '; second display recolors index 1'
        manifest.append(f'{name} {w} {h} {frames} 1/25 {1+(flags&1)} 22050 { {0:3,3:4,6:5,7:6}[flags]} {intent}')
    return compact(data, len(MVE + setup + audio), len(chunk(5, seg(0)))) if frames == 60 else data


def solo():
    # No sound, so the second chunk already shows a picture. The first one equals those of bars.
    palette = seg(12, words(1, 4) + bytes([63, 0, 0, 0, 63, 0, 0, 0, 63, 63, 63, 63]))
    data = MVE + chunk(2, seg(10, words(32, 16, 0)), seg(5, words(4, 2, 2, 0), 2), seg(2, ints(20000) + words(2)), palette)
    for n in range(5):
        colors = [1 + (i + n) % 4 for i in range(4)]
        data += chunk(3, seg(15, bytes([0xee] * 4)), video(False, [14] * 8, colors, n), seg(7))
    save('solo', data + chunk(5, seg(0)))
    manifest.append('solo 32 16 5 1/25 0 0 0 bars that move one step per picture; the setup is one chunk')


def compact(data, start, tail):
    # All 60 frame offsets remain in the Bink header. Store one four-frame cycle.
    end = len(data) - tail
    length = (end - start) // 15
    cycle = data[start:start+length]
    assert cycle * 15 == data[start:end]
    return words(start, length & 65535, length >> 16) + data[:start] + cycle + data[end:]


class Dice:
    """Seeded choices. Only random() is guaranteed to give the same values in every version of Python."""
    def __init__(self, seed):
        self.random = random.Random(seed).random
        self.used = Counter()

    def below(self, n):
        return int(self.random() * n)

    def noise(self, b, size):
        return b.put(self.below(1 << size), size)

    def pick(self, kind, options):
        # One of the options that came up least, so that a small clip has all of them.
        least = min(self.used[kind, o] for o in options)
        options = [o for o in options if self.used[kind, o] == least]
        choice = options[self.below(len(options))]
        self.used[kind, choice] += 1
        return choice

    def check(self, kind, options):
        missing = [o for o in options if not self.used[kind, o]]
        assert not missing, (kind, missing)


def tree_table(name):
    text = (HERE.parents[3] / 'gemrb/plugins/BIKPlayer/binkdata.h').read_text()
    text = re.sub(r'//.*', '', text.split(name + '[16][16] =')[1].split(';')[0])
    return [int(v, 0) for v in re.findall(r'\w+', text)]


TREE_BITS, TREE_LENS = tree_table('bink_tree_bits'), tree_table('bink_tree_lens')


class Tree:
    def __init__(self, b, dice):
        self.symbols = list(range(16))
        self.table, explicit = dice.pick('tree', [(t, e) for t in range(16) for e in (0, 1)])
        b.put(self.table, 4)
        if not self.table:
            return
        if b.put(explicit, 1):
            rest = self.symbols
            self.symbols = [rest.pop(dice.below(len(rest))) for _ in range(dice.noise(b, 3) + 1)]
            for v in self.symbols:
                b.put(v, 4)
            self.symbols += rest
            return
        for level in range(dice.noise(b, 2) + 1):
            size = 1 << level
            merged = []
            for i in range(0, 16, 2 * size):
                pair = self.symbols[i:i+size], self.symbols[i+size:i+2*size]
                while all(pair):
                    merged.append(pair[dice.noise(b, 1)].pop(0))
                merged += pair[0] + pair[1]
            self.symbols = merged

    def put(self, b, value):
        i = self.table * 16 + self.symbols.index(value)
        b.put(TREE_BITS[i], TREE_LENS[i])


def coefficients(b, dice, code):
    # The decoder keeps a list of coefficients, of groups of 4 and of groups of 16. Each bit plane goes through it.
    residue = code == 4
    items = [(4, 0), (24, 0), (44, 0)] + ([(0, 2)] if residue else [(1, 3), (2, 3), (3, 3)])
    left = dice.noise(b, 7) + 1 if residue else 0
    planes = dice.noise(b, 3) + 1 if residue else b.put(dice.below(10), 4)
    nonzero = 0
    for bit in reversed(range(planes)):
        for _ in range(nonzero):
            if dice.noise(b, 1):
                left -= 1
                if not left:
                    return
        i = 0
        front = []
        while i < len(items):
            first, mode = items[i]
            if not b.put(int(dice.random() < .35), 1):
                i += 1
                continue
            if mode == 1:
                items[i] = first, 2
                items += [(first + 4 * k, 2) for k in (1, 2, 3)]
                continue
            if mode == 0:
                items[i] = first + 4, 1
            else:
                items.pop(i)
            for k in range(first, first + (1 if mode == 3 else 4)):
                if mode != 3 and dice.noise(b, 1):
                    front.insert(0, (k, 3))
                    continue
                if not residue:
                    dice.noise(b, bit)
                dice.noise(b, 1)
                nonzero += residue
                left -= 1
                if residue and not left:
                    return
        items = front + items
    if not residue:
        b.put(dice.pick(code, range(16)), 4)


def varied_plane(b, dice, w, h, kinds):
    cols, rows = w // 8, (h + 7) // 8
    calm = len(kinds) < 3  # few kinds of blocks, so that bundles are long
    lines = []
    scaled = set()
    for y in range(rows):
        sources = [[] for _ in range(9)]
        types, sub, colors, patterns, xs, ys, intra, inter, runs = sources
        extra = []
        x = 0
        while x < cols:
            if y % 2 and (x, y - 1) in scaled:
                types.append(1)
                x += 2
                continue
            large = 1 in kinds and not y % 2 and x + 1 < cols and y + 1 < rows and dice.below(3) == 0
            if large:
                types.append(1)
                scaled.add((x, y))
                code = dice.pick('scaled', [3, 5, 6, 8, 9])
                sub.append(code)
            else:
                code = dice.pick('block', [k for k in kinds if k != 1])
                types.append(code)
            if code in (2, 4, 7):
                for at, size, out in ((x, cols, xs), (y, rows, ys)):
                    low, high = max(-15, -8 * at), min(15, 8 * (size - 1 - at))
                    out.append(low + dice.below(high - low + 1))
            count = {6: 1, 8: 2, 9: 64}.get(code, 0)
            if code == 3:
                extra.append((dice.pick('pattern', range(16)), 4))
                i = 0
                while i < 63:
                    run = 1 + dice.below(min(16, 64 - i))
                    same = dice.below(2)
                    runs.append(run - 1)
                    extra.append((same, 1))
                    count += 1 if same else run
                    i += run
                count += i == 63
            if code in (4, 5, 7):
                extra.append(code)
            if code in (5, 7):
                (intra if code == 5 else inter).append(0)  # see below
            if code == 8:
                patterns.extend(dice.below(256) for _ in range(8))
            colors.extend(dice.below(256) for _ in range(count))
            x += 1 + large
        lines.append((sources, extra))

    trees, high = {}, []
    for i in (0, 1, 2, 3, 4, 5, 8):
        if i == 2:
            high = [Tree(b, dice) for _ in range(16)]
        trees[i] = Tree(b, dice)
    units = [cols, cols // 2, cols * 64, cols * 8, cols, cols, cols, cols, cols * 48]
    have, ended, last = [0] * 9, set(), 0
    for y in range(rows):
        for i in range(9):
            if i in ended or have[i]:
                continue
            # A bundle has the values of one or more rows.
            bits = (units[i] + 511).bit_length()
            values = []
            for sources, _ in lines[y:]:
                if values and not (calm or dice.below(3) == 0) or len(values) + len(sources[i]) >= 1 << bits:
                    break
                values += sources[i]
            b.put(len(values), bits)
            have[i] = len(values)
            if not values:
                ended.add(i)
            elif i in (6, 7):
                if dice.noise(b, 11 - (i == 7)) and i == 7:
                    dice.noise(b, 1)
                for k in range(1, len(values)):
                    if k % 8 == 1:
                        size = b.put(dice.pick('delta', [0, 3, 6, 8]), 4)
                    if size and dice.noise(b, size):
                        dice.noise(b, 1)
                dice.used['long dc', i] += len(values) > 9
            else:
                same = i != 3 and len(set(values)) == 1 and (len(values) < 33 and dice.below(3) > 0)
                if i != 3:
                    b.put(int(same), 1)
                dice.used['repeat', i] += same and len(values) > 1
                k = 0
                while k < (1 if same else len(values)):
                    v = values[k]
                    lengths = {12: 4, 13: 8, 14: 12, 15: 32}
                    fits = [s for s, n in lengths.items() if i < 2 and not same and k and values[k:k+n] == [values[k-1]] * n]
                    if fits:
                        s = dice.pick('run', [min(fits, key=lambda s: (dice.used['run', s], -s))])  # the longest of the least used
                        trees[i].put(b, s)
                        k += lengths[s]
                        continue
                    if i == 2:
                        high[last].put(b, v >> 4)
                        last = v >> 4
                        trees[i].put(b, v & 15)
                    elif i == 3:
                        trees[i].put(b, v & 15)
                        trees[i].put(b, v >> 4)
                    elif same:
                        b.put(abs(v), 4)
                    else:
                        trees[i].put(b, abs(v))
                    if i in (4, 5) and v:
                        b.put(int(v < 0), 1)
                    k += 1
        sources, extra = lines[y]
        for i in range(9):
            have[i] -= len(sources[i])
        for item in extra:
            if item in (4, 5, 7):
                coefficients(b, dice, item)
            else:
                b.put(*item)
    b.put(0, -b.n % 32)


# Where the bands of the sound end, in Hz. The last one ends with the block.
BANDS = [100, 200, 300, 400, 510, 630, 770, 920, 1080, 1270, 1480, 1720, 2000, 2320, 2700, 3150, 3700, 4400,
         5300, 6400, 7700, 9500, 12000, 15500]


def varied_sound(dice, rate, dct):
    # One stereo block with noise in every band.
    b = Bits()
    n = (1024 if rate < 44100 else 2048) * (1 if dct else 2)
    half = (rate * (1 if dct else 2) + 1) // 2
    ends = [2 * (f * (n // 2) // half) for f in BANDS if f < half] + [n]
    if dct:
        b.put(0, 2)
    for channel in range(2 if dct else 1):
        for _ in range(2):
            b.put(4 + dice.below(8), 5)
            dice.noise(b, 24)
        for _ in ends:
            b.put(6 + dice.below(24), 8)
        i = 2
        while i < n:
            groups = 1
            if b.put(dice.below(2), 1):
                groups = [2, 3, 4, 5, 6, 8, 9, 10, 11, 12, 13, 14, 15, 16, 32, 64][dice.noise(b, 4)]
            end = min(n, i + 8 * groups)
            width = b.put(dice.below(6), 4)
            for i in range(i, end):
                if width and dice.noise(b, width):
                    dice.noise(b, 1)
                    dice.used['band', next(k for k, e in enumerate(ends) if i < e)] += 1
            i = end
    dice.check('band', range(len(ends)))
    return ints((n - n // 16) * (4 if dct else 2)) + b.finish()


def varied_bink(name, dice, w, h, rate, dct, plans):
    # plans has the kinds of blocks for the luma of each picture. Only the first two pictures have sound.
    packets = []
    for f, kinds in enumerate(plans):
        audio = varied_sound(dice, rate, dct) if f < 2 else b''
        b = Bits()
        b.put(0, 32)
        for p in range(3):
            varied_plane(b, dice, w >> bool(p), h >> bool(p), kinds)
        packets.append(ints(len(audio)) + audio + b.finish() + bytes(4))
    data = container(packets, w, h, rate, 0x6000 | dct * 0x1000)
    save(name, data)
    manifest.append(f'{name} {w} {h} 4 1/30 2 {rate} {960 if rate < 44100 else 1920}*2 {"dct" if dct else "rdft"} '
                    f'{len(plans)} pictures of varied blocks; no sound in pictures 3 and 4')
    return data


def varied_interplay(name, dice, rgb, flags, version):
    w, h = 48, 32
    count = w * h // 64
    # Codes 7 to 10 have variants. The order of the first two colors of a group, or the high bit of the first, selects them.
    kinds = [(k,) for k in (0, 1, 2, 3, 4, 5, 11, 12, 13, 14, 15)]
    kinds += [(7, 0), (7, 1), (8, 0), (8, 1, 0), (8, 1, 1), (9, 0, 0), (9, 0, 1), (9, 1, 0), (9, 1, 1),
              (10, 0), (10, 1, 0), (10, 1, 1)]
    kinds += [(2, 0), (3, 0), (4, 0), (5, 0)]  # more motion
    data = MVE + chunk(2, seg(10, words(w, h, 0)), seg(5, words(w // 8, h // 8, 2, int(rgb)), 2),
                       seg(2, ints(4000) + words(10)), seg(12, words(1, 254) + bytes(dice.below(256) for _ in range(762))))
    data += chunk(0, seg(3, words(0, flags, 22050) + ints(1024), version))
    channels = 1 + (flags & 1)
    for f in range(4):
        codes, main, motion = [], bytearray(), bytearray()

        def raw(n):
            main.extend(dice.below(256) for _ in range(n))

        def pixels(n, reverse=None):
            values = [dice.below(65536 if rgb else 256) for _ in range(n)]
            if reverse is not None:
                if rgb:
                    values[0] = values[0] & 32767 | reverse << 15
                else:
                    values[:2] = sorted(values[:2], reverse=reverse)
                    values[1] -= reverse and values[0] == values[1]
            main.extend(words(*values) if rgb else bytes(values))

        for i in range(count):
            kind = (0,) if f == 1 and i in (0, count - 1) else dice.pick('kind', kinds)
            code = kind[0]
            at = i // (w // 8) * 8 * w + i % (w // 8) * 8
            if code in (2, 3, 4, 5):
                vectors = {}
                for v in range(65536 if code == 5 else 256):
                    if code == 5:
                        dx, dy = (v & 255) - 128, (v >> 8) - 128
                    elif code == 4:
                        dx, dy = v % 16 - 8, v // 16 - 8
                    else:
                        dx, dy = (8 + v % 7, v // 7) if v < 56 else ((v - 56) % 29 - 14, 8 + (v - 56) // 29)
                        if code == 3:
                            dx, dy = -dx, -dy
                    x = at % w + dx
                    if 0 <= at + dy * w + dx <= (h - 7) * w - 8:
                        side = (x > w - 8) - (x < 0)
                        body = pack('2b', dx, dy) if code == 5 else bytes([v])
                        vectors.setdefault((side, code < 4 and v > 55), []).append(body)
                if vectors:
                    options = vectors[dice.pick(code, sorted(vectors))]
                    (motion if rgb and code != 5 else main).extend(options[dice.below(len(options))])
                else:
                    code = 1
            elif code == 7:
                pixels(2, kind[1])
                raw(2 if kind[1] else 8)
            elif code == 9:
                pixels(2, kind[1])
                pixels(2, kind[2])
                raw([16, 4, 8, 8][2 * kind[1] + kind[2]])
            elif code in (8, 10):
                colors, flag_bytes = (2, 2) if code == 8 else (4, 4)
                for group in range(2 if kind[1] else 4):
                    pixels(colors, kind[group + 1] if group < len(kind) - 1 else None)
                    raw(flag_bytes * (1 + kind[1]))
            elif code > 10:
                pixels({11: 64, 12: 16, 13: 4, 14: 1, 15: 2}[code])
            codes.append(code)
        body = words(len(main) + 2) + main + motion if rgb else main
        size = 2 * channels * (4 + f)
        pcm = bytes(dice.below(256) for _ in range(size // 2 + channels if version and flags & 4 else size))
        data += chunk(3, seg(8, words(f, 1, size) + pcm), seg(12, words(1 + f, 3) + bytes(dice.below(64) for _ in range(9))),
                      seg(15, bytes(a | b << 4 for a, b in zip(codes[::2], codes[1::2]))),
                      seg(17, words(0, 0, 0, 0, 0, 0, dice.pick('swap', [0, 1])) + body), seg(7))
    dice.check('kind', kinds)
    save(name, data + chunk(5, seg(0)))
    manifest.append(f'{name} {w} {h} 4 1/25 {channels} 22050 {channels}*(4..7) all codes but 6, all variants of 7..10, '
                    'motion past both sides')


if __name__ == '__main__':
    dct = bink('dct')
    bink('rdft', 'rdft')
    bink('mono', 'mono')
    bink('silent', 'none')
    bink('luma', size=(32, 16))
    index = interplay('index')
    interplay('rgb', True)
    interplay('bars', flags=0)
    interplay('green', True)
    interplay('delta1', flags=6)
    interplay('delta2', flags=7)
    every = list(range(10))
    dice = Dice(1)
    blocks = varied_bink('blocks', dice, 48, 40, 22050, True, [[1, 3, 5, 6, 8, 9], every, [5, 7], every])
    varied_bink('blocks2', dice, 64, 48, 44100, False, [[1, 3, 5, 6, 8, 9], [0], [2], every])
    for kind, options in [('tree', [(t, e) for t in range(16) for e in (0, 1)]), ('scaled', [3, 5, 6, 8, 9]),
                          ('pattern', range(16)), (5, range(16)), (7, range(16)), ('run', [12, 13, 14, 15]),
                          ('delta', [0, 3, 6, 8]), ('long dc', [6, 7]), ('repeat', [0])]:
        dice.check(kind, options)
    dice = Dice(2)
    # Flag 4 means compressed sound only from version 1 on.
    varied_interplay('wrap8', dice, False, 6, 0)
    varied_interplay('wrap16', dice, True, 7, 1)
    # The near vectors of code 2 only go to the right, and those of code 3 to the left.
    for code, near in [(2, 1), (3, -1), (4, 0), (5, 0)]:
        dice.check(code, [(0, False), (near, False)] + [(side, code < 4) for side in (-1, 1)])
    solo()
    save('crop', blocks[:20] + ints(44, 36) + blocks[28:])
    save('noend', index[:-len(chunk(5, seg(0)))])
    bink('early', 'none', (64, 32), bad='early')
    bink('count', bad='count')
    bink('spare', 'rdft', bad='spare')
    for fault in ['bundle', 'motion', 'larger', 'cut']:
        bink(fault, bad=fault)
    for fault in ['map', 'opcode', 'palette', 'segment', 'compressed', 'timer', 'storage', 'under', 'over']:
        interplay(fault, flags=6 if fault == 'compressed' else 3, bad=fault)
    save('shortb', dct[:18])
    save('shortm', index[:28])
    save('zerom', index[:44] + words(0) + index[46:])
    save('bigm', index[:44] + words(512, 512) + index[48:])
    for name, pos, value in [('zero', 20, 0), ('rate', 28, 0), ('denom', 32, 0), ('many', 8, 1000001),
                             ('order', 64, 80), ('outside', 60, len(dct)+10), ('big', 20, 4097),
                             ('max', 12, 16)]:
        save(name, dct[:pos] + ints(value) + dct[pos+4:])
    save('bikf', b'BIKf' + dct[4:])
    # Two full track descriptors and a second empty audio packet per frame.
    positions = [int.from_bytes(dct[i:i+4], 'little') & ~1 for i in range(56, 76, 4)]
    offsets = [pos + 12 + 4*i for i, pos in enumerate(positions)]
    offsets[0] |= 1
    tracks = b''.join(dct[i:i+4]*2 for i in (44, 48)) + ints(0, 1)
    two = dct[:4] + ints(offsets[-1]-8, 4, int.from_bytes(dct[12:16], 'little')+4) + dct[16:40]
    two += ints(2) + tracks + ints(*offsets)
    for start, end in zip(positions, positions[1:]):
        split = start + 4 + int.from_bytes(dct[start:start+4], 'little')
        two += dct[start:split] + ints(0) + dct[split:end]
    save('two', two)
    save('mov', b'\0\0\0\x14ftypqt  ' + bytes(8))
    save('wbm', bytes.fromhex('1a45dfa3') + b'webm')
    # Bencher functions cannot request Fs. Embed gzip data for untimed setup.
    header = (HERE / 'make.py').read_text().splitlines()[1:3]
    lines = [line.replace('#', '//', 1) for line in header]
    lines.extend(['', '// Generated by gemrb/tests/resources/movies/make.py', 'namespace gemrb.movie', ''])
    for name, data in [('benchb', bink('benchb', size=(640, 480), frames=60)),
                       ('benchm', interplay('benchm', True, frames=60))]:
        encoded = gzip.compress(data, compresslevel=9, mtime=0).hex()
        lines.append(f'priv const {name.upper()}: str = "{encoded}"')
    (HERE.parents[3] / 'blood/movie/inputs_tests.blood').write_text('\n'.join(lines) + '\n')
    manifest.extend([
        '',
        'Blood only (never open these with the C++ plugins)',
        'T531 mov wbm bikf two: unsupported formats or track count',
        'T533 silent: no track descriptors or lengths',
        'T537 mono: mono DCT with zero coefficients',
        'T549 noend: index without the chunk that ends the stream',
        'T550 crop: blocks with a size of 44x36 in its header',
        'T551 early: the first picture skips block 0 and moves block 1 of each plane, the others skip all',
        'T544 shortb shortm: recognized header cut short',
        'T544 zero zerom rate denom order outside big bigm storage max timer: invalid setup',
        'T544 many: 1000001 pictures, refused because their index does not fit in the file. The limit of 1000000 itself is not tested',
        'T545 bundle motion larger cut: broken second Bink packet',
        'T545 segment palette map opcode compressed under over: broken second Interplay display',
    ])
    (HERE / 'manifest.txt').write_text('\n'.join(manifest) + '\n')
