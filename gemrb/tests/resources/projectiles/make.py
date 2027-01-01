#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Contributors to the GemRB project <https://gemrb.org>
#
# SPDX-License-Identifier: GPL-2.0-or-later

"""Writes the files next to this script: projectiles that GemRB does not bring for each game, and the pictures of those that it does.

blood/e2e/WorldVectorsProjectiles.h uses them. projectl.ids has their numbers for BG2, as the other games have own names for all of them.
"""

import shutil
import struct
from pathlib import Path

HERE = Path(__file__).parent

# bits of ext_flags and of travel_flags, see Projectile.h
ITERATION, CYCLE, RANDOM, DELAY = 0x400, 0x400000, 0x40, 0x10000000
COLOUR, TINT, LIGHT, TRANS, TIMELESS = 1, 8, 0x40, 0x80, 0x4000

# numbers of projectl.ids. GemRB names the one of the scorcher.
BOLT, FENCE, SCORCH = 630, 622, 108

# frames in a cycle for the animations 0x11 to 0x14 of avatars.2da
FRAMES = {"PF03": 3, "PF08": 8, "PF09": 9, "PF12": 12}


def write(name, data):
    path = HERE / name
    path.parent.mkdir(exist_ok=True)
    path.write_bytes(data)


def projectile(name, speed=20, flags=2, sounds=("", ""), ext=0, travel=0, image="", aim=0, light=(0, 0, 0), trails=(), area=None):
    """A PRO file. light: its strength, width and height. trails: (name, speed) for each. area: see explosion."""
    data = bytearray(0x300 if area else 0x200)
    data[:8] = b"PRO V1.0"

    def text(at, value):
        data[at : at + len(value)] = value.encode()

    struct.pack_into("<HHI", data, 0x08, 3 if area else 2, speed, flags)
    text(0x10, sounds[0])
    text(0x18, sounds[1])
    struct.pack_into("<I", data, 0x2C, ext)
    struct.pack_into("<I", data, 0x100, travel)
    text(0x104, image)
    struct.pack_into("<HHH", data, 0x116, *light)
    data[0x133] = aim
    for i, (trail, every) in enumerate(trails):
        text(0x136 + 8 * i, trail)
        struct.pack_into("<H", data, 0x14E + 2 * i, every)
    if area:
        data[0x200 : 0x200 + len(area)] = area
    write(name + ".pro", bytes(data))


def explosion(flags=0, trigger=96, radius=96, delay=6, count=3, kind=255, color=7, each=79):
    """The part of a PRO file for its area. each: the projectile for each target, one above its number in projectl.ids."""
    return struct.pack("<IHH8xHHHBBHH", flags, trigger, radius, delay, 0, 0, count, kind, color, each)


def effect(opcode, first, second, target):
    """An effect in an area file."""
    data = bytearray(0x108)
    struct.pack_into("<IIIIIH", data, 8, opcode, target, 1, first, second, 1)
    # the probability from 0 to 100
    struct.pack_into("<HH", data, 0x24, 100, 0)
    return bytes(data)


def area_with_traps(name, traps):
    """An area with the map AR0100 and nothing else. traps: (kind, place, owner, size of its effects)."""
    effects = effect(12, 5, 2, 2) + effect(17, 3, 1, 1)
    # everything that is not there points at zeros
    empty = 0x11C
    at = empty + 0x200
    effects_at = at + 0x1C * len(traps)
    data = bytearray(at)
    data[:14] = b"AREAV1.0AR0100"
    for offset in (0x54, 0x5C, 0x60, 0x68, 0x70, 0x78, 0x7C, 0x84, 0x88, 0xA0, 0xA8, 0xB0, 0xB8, 0xBC, 0xC4):
        struct.pack_into("<I", data, offset, empty)
    struct.pack_into("<I", data, 0xC0, empty + 0x100)
    struct.pack_into("<II", data, 0xCC, at, len(traps))
    for kind, (x, y), owner, size in traps:
        data += struct.pack("<8sIHHIHHHBB", b"", effects_at, size, kind, 0, x, y, 0, 0, owner)
    write(name + ".are", bytes(data + effects))


def gift(opcode, target, first=0, second=0, power=0, dice=(0, 0), save=0, duration=0):
    """An effect of a spell or an item, at once and for ever, or for a duration. target: 1 is the one who casts, 2 the one who is hit."""
    return struct.pack("<HBBIIBBIBB8sIIIII", opcode, target, power, first, second, 0 if duration else 1, 0, duration, 100, 0, b"", *dice, save, 0, 0)


def spell(name, text, abilities, kind=1, level=3, flags=0, own=(), target=1, folder="casting", reach=30):
    """An SPL file. text: the number of its name. abilities: (level of the caster, time, projectile, effects). own: the effects of the cast itself. reach: its range in feet."""
    head = struct.pack("<8sII8sIHIHBHBIIIIH", b"SPL V1  ", text, text, b"DONE", flags, kind, 0, 5, 0, 0, 0, 0, 0, 0, level, 0)
    head = head.ljust(0x64, b"\0") + struct.pack("<IHIHH", 0x72, len(abilities), 0x72 + 40 * len(abilities), 0, len(own))
    effects = list(own)
    rows = b""
    for needed, time, number, gifts in abilities:
        # the file has one more than projectl.ids
        rows += struct.pack("<BBBB8sBBHHIHHHHHHHHH", 1, 0, 0, 0, b"", target, 1, reach, needed, time, 0, 0, 0, 0, len(gifts), len(effects), 0, 0, number + 1)
        effects += gifts
    write(f"{folder}/{name}.spl", head + rows + b"".join(effects))


def item(name, kind, abilities):
    """An ITM file that no class may use. abilities: (charges, what happens without them, effects). 1 breaks the item, and 3 waits for the next day."""
    head = struct.pack("<8sII8sIHI", b"ITM V1  ", 1, 1, b"", 0x44, kind, 0xFFFFFFFF)
    head = head.ljust(0x64, b"\0") + struct.pack("<IHIHH", 0x72, len(abilities), 0x72 + 56 * len(abilities), 0, 0)
    effects = []
    rows = b""
    for charges, end, gifts in abilities:
        rows += struct.pack("<BBBB8sBBHBBBBHHHhHHHHHIH12x", 3, 0, 3, 0, b"", 1, 1, 50, 0, 0, 0, 0, 0, 0, 0, 0, 0, len(gifts), len(effects), charges, end, 0, BOLT + 1)
        effects += gifts
    write(f"casting/{name}.itm", head + rows + b"".join(effects))


def casting():
    """Spells and items that launch projectiles, and own tables for wild surges and for the spells of a rest."""
    # the numbers are those of any projectile, with the ones of this folder behind them
    write("casting/projectl.ids", (HERE / "projectl.ids").read_bytes().rstrip() + b"\n630 BOLT\n")
    projectile("casting/bolt", 20, image="FCYCLE")
    shot = [gift(12, 2, 0, 0x80000, dice=(3, 6), save=1), gift(17, 1, 3, 1)]
    strong = [gift(12, 2, 0, 0x80000, dice=(5, 6), save=1), gift(17, 1, 5, 1)]
    blessing = [gift(17, 1, 8), gift(17, 2, 2)]
    help_ = [gift(17, 2, 2)]
    hostile, sanctuary, outdoors, mastery, trigger, silent = 0x400, 0x200, 0x2000, 0x4000, 0x8000, 0x2000000
    # names like these have numbers in scripts
    spell("spwi301", 9001, [(1, 4, BOLT, shot), (9, 2, BOLT, strong)], flags=hostile, own=[gift(17, 1, 1)])
    spell("spwi302", 9002, [(1, 4, BOLT, help_)])
    spell("sppr301", 9003, [(1, 4, BOLT, blessing)], kind=2)
    spell("spin301", 9004, [(1, 0, BOLT, help_)], kind=4, level=1)
    spell("spcl301", 9005, [(1, 4, BOLT, help_)], kind=5)
    spell("cwall", 9006, [(1, 4, FENCE, help_)])
    # 32 is Cure:Death, which no surge touches
    spell("ctame", 9007, [(1, 4, BOLT, [gift(32, 2)])])
    spell("chla", 9008, [(1, 4, BOLT, help_)], flags=mastery)
    spell("ctrigger", 9009, [(1, 4, BOLT, help_)], flags=trigger)
    spell("coutdoor", 9010, [(1, 4, BOLT, help_)], flags=outdoors)
    spell("csilent", 9011, [(1, 4, BOLT, help_)], flags=silent)
    spell("cquiet", 9012, [(1, 4, BOLT, help_)])
    spell("cbreak", 9013, [(1, 4, BOLT, help_)], flags=sanctuary)
    spell("cbare", 9014, [(1, 4, BOLT, [])])
    # the number 108 gets a damage if it has none
    spell("cscorch", 9015, [(1, 4, SCORCH, help_)])
    spell("cscorch2", 9016, [(1, 4, SCORCH, shot)])
    spell("cscorch0", 9017, [(1, 4, SCORCH, [])])
    # chain mail and a large shield, whose failures and penalties are in itemdata.2da
    for name, kind in ("carmor", 62), ("cshield", 47):
        thing = bytearray((HERE.parent / "world" / f"w{name[1:]}.itm").read_bytes())
        struct.pack_into("<H", thing, 0x1C, kind)
        write(f"casting/{name}.itm", bytes(thing))
    # for the range of an answer to a hit
    spell("cnear", 9031, [(1, 4, BOLT, help_)], reach=5)
    spell("ctouch", 9032, [(1, 4, BOLT, help_)], reach=0)
    # what an image casts on itself: resistances, whose second parameter 1 sets the number, so that it counts once
    spell("mislead", 9033, [(1, 4, BOLT, [gift(27, 1, 11, 1)])])
    spell("projimg", 9034, [(1, 4, BOLT, [gift(28, 2, 12, 1, duration=3)])])
    spell("simulacr", 9035, [(1, 4, BOLT, [gift(27, 2, 13, 1), gift(28, 1, 14, 1)])])
    # for the dead: the projectile does not follow its target
    spell("cdead", 9018, [(1, 4, BOLT, help_)], target=3)
    for i, name in enumerate(["hlight", "hgreat", "hall", "hrest", "hself"]):
        spell(name, 9020 + i, [(1, 4, BOLT, help_)], kind=2, level=1)

    write("casting/splspec.2da", b"2DA V1.0\n*\n FLAGS AMOUNT BONUS_LIMIT\nCQUIET 2 0 0\nHREST 8 0 0\nHALL 24 4 12\nHLIGHT 8 5 3\nHGREAT 8 12 0\nHSELF 8 3 0\nNOFILE 8 9 0\n")
    codes = ["SPPR301", "CBARE", "0.3", "1.620", "2.1", "2.2", "4.1", "5", "6.-20", "6.4", "7", "8.50", "8.1", "+HLIGHT", "3.2", "3.1", "1.622", "SPWI301", "0.1", "3.4"]
    # the others are for surges that roll again
    more = ["SPPR301", "0.2", "8.50", "CBARE", "6.4", "5", "2.1", "+HLIGHT", "4.1", "SPWI302", "1.620"]
    rows = codes + [more[i % len(more)] for i in range(98 - len(codes))] + ["DUMMY"]
    write("casting/wildmag.2da", ("2DA V1.0\n*\n SPELL STRREF COMMENT\n" + "".join(f"{i + 1} {code} {5001 + i} *\n" for i, code in enumerate(rows))).encode())

    # codes without a number, and a table without the other rows
    write("broken/wildmag.2da", ("2DA V1.0\n*\n SPELL STRREF COMMENT\n" + "".join(f"{i + 1} {code} {5001 + i} *\n" for i, code in enumerate(["0", "1", "2", "3", "4", "6", "8", "3.1", "5"]))).encode())
    spell("spwi301", 9001, [(1, 4, 620, shot)], flags=hostile, folder="broken")
    # Three projectiles, and effects for the caster also for the target. The stat 102 of the caster, a feat, gives a bonus for the saving throw.
    lasting = [gift(12, 2, 0, 0x80000, dice=(3, 6), save=1, duration=100), gift(17, 1, 3, 1, duration=100)]
    write("focus/wildmag.2da", b"2DA V1.0\n*\n SPELL STRREF COMMENT\n1 0.3 5001 *\n2 2.1 5002 *\n")
    write("focus/splfocus.2da", b"2DA V1.0\n0\n STAT SLOT1 SLOT2\nNONE 102 2 4\n")
    spell("spwi301", 9001, [(1, 4, 620, lasting)], flags=hostile, folder="focus")

    fire, warmth = gift(12, 2, 0, 0x80000, power=3, dice=(2, 6)), gift(17, 1, 9)
    item("uwand", 35, [(5, 1, [fire, warmth]), (1, 3, [fire])])
    # its level is too high for everybody
    item("ustrange", 35, [(5, 1, [gift(12, 2, 0, 0x80000, power=60, dice=(2, 6))])])
    # it casts at the level of its first parameter
    item("uscroll", 11, [(1, 1, [gift(146, 2, 2)])])
    item("upotion", 9, [(1, 1, [warmth])])
    item("uforever", 10, [(0, 0, [fire])])
    item("uday", 10, [(1, 3, [fire])])
    item("unothing", 10, [])


def picture(name, cycles, frames):
    """Each cycle has the same frame of one pixel this many times."""
    table = 24 + 12
    palette = table + 4 * cycles
    lookup = palette + 1024
    pixel = lookup + 2 * frames
    # the highest bit: not packed
    data = b"BAM V1  " + struct.pack("<HBBIII", 1, cycles, 0, 24, palette, lookup) + struct.pack("<HHhhI", 1, 1, 0, 0, 0x80000000 | pixel)
    data += struct.pack("<HH", frames, 0) * cycles
    data += b"".join(bytes((i, i, i, 0)) for i in range(256)) + bytes(2 * frames) + b"\x01"
    write(name.lower() + ".bam", data)


def frames_of(name, cycles, frames):
    """Each frame of 3 x 4 pixels is a picture of its own with another center."""
    count = cycles * frames
    at_cycles = 24 + 12 * count
    palette = at_cycles + 4 * cycles
    lookup = palette + 1024
    pixels = lookup + 2 * count
    data = b"BAM V1  " + struct.pack("<HBBIII", count, cycles, 0, 24, palette, lookup)
    data += b"".join(struct.pack("<HHhhI", 3, 4, i // frames - 3, i % frames + 5, 0x80000000 | pixels + 12 * i) for i in range(count))
    data += b"".join(struct.pack("<HH", frames, frames * i) for i in range(cycles))
    data += b"".join(bytes((i, i, i, 0)) for i in range(256))
    data += struct.pack(f"<{count}H", *range(count)) + b"\x01" * 12 * count
    write(name + ".bam", data)


def animation(name, image, first, hold, last, duration=0xFFFFFFFF, flags=8, transparency=0, offset=(0, 0, 0)):
    """A VVC file. first, hold and last: the cycles from 1 on, 0 for none. offset: x, y and z."""
    data = bytearray(0x1EC)
    data[:8] = b"VVC V1.0"
    data[8 : 8 + len(image)] = image.encode()
    struct.pack_into("<I", data, 24, transparency)
    struct.pack_into("<I", data, 32, flags)
    struct.pack_into("<ii", data, 40, *offset[:2])
    struct.pack_into("<I", data, 52, 15)
    struct.pack_into("<i", data, 76, offset[2])
    struct.pack_into("<I", data, 92, duration)
    struct.pack_into("<II", data, 104, first, hold)
    struct.pack_into("<I", data, 144, last)
    write(name + ".vvc", bytes(data))


BAM, VVC, VEF, TABLE = range(4)


def compound(name, *lists):
    """A VEF file with two lists of entries: (kind, name, start, length), with None for one without an end."""
    data = b"VEF V1.0"
    at = 24
    for entries in lists:
        data += struct.pack("<II", at, len(entries))
        at += 224 * len(entries)
    for entries in lists:
        for kind, image, start, length in entries:
            data += struct.pack("<IIII8sI", start, 0, length or 0, kind, image.encode(), length is None).ljust(224, b"\0")
    write(name + ".vef", data)


def pictures():
    """Animations that are made of others, and pictures for drawn projectiles."""
    for name, cycles, frames in [("moves", 16, 3), ("shade", 16, 2), ("pillar", 4, 3), ("long", 1, 40), ("ef03tpr3", 1, 20), ("phases", 3, 4), ("loop", 1, 5)]:
        frames_of("pictures/" + name, cycles, frames)
    animation("pictures/once", "PHASES", 1, 2, 3, 6, offset=(3, -4, 5))
    # it repeats
    animation("pictures/again", "PHASES", 0, 2, 0, flags=9, transparency=2)
    write("pictures/rows.2da", b"2DA V1.0\n*\n X Y RES DELAY DURATION\n0 5 6 LOOP 0 30\n1 7 8 ONCE 4 40\n2 0 0 AGAIN 2 20\n")
    compound("pictures/both", [(BAM, "LOOP", 0, None), (VVC, "ONCE", 10, 10)], [(VVC, "AGAIN", 5, 9), (BAM, "NOFILE", 100, 5)])
    compound("pictures/inner", [(VEF, "BOTH", 2, 40)], [(TABLE, "ROWS", 1, 40)])
    # a table that is a VEF file, and nothing before the end of the first one
    compound("pictures/named", [(TABLE, "BOTH", 0, 12)], [])
    compound("pictures/odd", [(BAM, "LOOP", 0, None), (7, "LOOP", 6, 5)], [])
    compound("pictures/lost", [(BAM, "LOOP", 0, None), (BAM, "NOFILE", 3, 5)], [])
    compound("pictures/empty", [], [])
    # D967
    compound("pictures/saysvef", [(VEF, "LOOP", 0, None)], [])
    compound("pictures/saystab", [(TABLE, "LOOP", 0, None)], [])
    compound("pictures/itself", [(VEF, "ITSELF", 0, None)], [])
    write("pictures/wrong.vef", b"VEF V2.0" + bytes(16))
    write("pictures/cut.vef", (HERE / "pictures/both.vef").read_bytes()[:300])


def sparks():
    """The colors of sparks. Those of the demo are all the same. The last color is a number, and the last row has none for the end. Only for the Blood tests: C++ keeps the table of the first game that a program loads, here the demo."""
    lines = ["2DA V1.0", "0", " START FADE1 FADE2 FADE3 FADE4"]
    for row in range(13):
        colors = [f"RGB({row * 16 + 1},{column * 40 + 2},{250 - row * 10})" for column in range(4)] + [hex(0x80FF0000 + row * 0x101)]
        lines.append(" ".join([f"ROW{row}"] + colors[:4 if row == 12 else 5]))
    write("colors/sprklclr.2da", ("\n".join(lines) + "\n").encode())


def overlays():
    """The pictures that overlay.2da names: with three phases, some with only one, and those of the seven eyes with directions."""
    names = {"ORSPHEB", "OWNEE"}
    for game in ("bg2", "bg2ee", "how", "iwd2"):
        rows = (HERE.parents[2] / "unhardcoded" / game / "overlay.2da").read_text().split("//")[0].splitlines()[3:]
        names |= {row.split()[1] for row in rows if row.strip()} - {"*"}
    for i, name in enumerate(sorted(names)):
        cycles = 9 if name.startswith("SEYES") else 1 if i % 4 == 0 else 3
        frames_of("overlays/" + name.lower(), cycles, 2)


def main():
    projectile("arrow", 60, travel=COLOUR | TINT, image="ARARROW", aim=9)
    projectile("magicmis", 40, sounds=("TRA_02", ""), travel=LIGHT | TRANS, image="SPMAGMIS", light=(128, 64, 48))
    # the first trail shows once, and its length holds the projectile at its target
    projectile("fdelay", 30, sounds=("FIRE", "ARRIVE"), ext=DELAY, image="FCYCLE", trails=[("TRAILA", 0), ("TRAILB", 3)])
    projectile("ftime", travel=TIMELESS, image="FCYCLE")
    projectile("fcycle", ext=CYCLE | RANDOM, image="FCYCLE", aim=5)
    projectile("ftrail", image="FCYCLE", trails=[("TRAILA", 2)])
    projectile("itself/itself", ext=ITERATION)
    # one for each row of areapro.2da
    for kind in range(19):
        projectile(f"kind{kind}", 30, image="FCYCLE", area=explosion(kind=kind))
    projectile("plain", area=explosion())
    # TRIGGER, as the traps of thieves
    projectile("snare", area=explosion(flags=4, delay=3, count=1))

    # WALL
    projectile("fence", ext=0x8000, area=explosion(trigger=160, radius=60, delay=10, count=5))

    # two members have traps. Then a number that is 0, one above the highest, an owner that is not there, a size that is no multiple, and a cloud, which waits for nobody.
    both = 2 * 0x108
    area_with_traps("trapped", [
        (622, (600, 900), 0, both), (622, (800, 900), 1, 0x108), (0, (500, 800), 0, 0), (60000, (520, 820), 1, both), (622, (1000, 900), 4, both),
        (622, (700, 700), 0, both + 1), (602, (1000, 700), 0, both),
    ])

    casting()
    pictures()
    sparks()
    overlays()

    for name, cycles, frames in [
        ("ARARROW", 9, 1), ("SPMAGMIS", 1, 4), ("MFMISST", 1, 4), ("SPLIGHTB", 9, 2), ("LIGHTNT", 9, 2), ("SPAGSCHO", 5, 3), ("ASCORCT", 5, 3), ("SPSCORCH", 5, 3),
        ("SPDIMDR1", 1, 3), ("SPDIMDR2", 1, 5), ("SPCOMTRV", 3, 4), ("FLMSTRK", 3, 6), ("FCYCLE", 5, 4), ("TRAILA", 1, 5), ("TRAILB", 1, 2),
        # what flies out of explosions, and what shows in their centers
        ("SPFLAMES", 9, 3), ("SPHORPUF", 3, 4), ("SPICESTM", 4, 3), ("WEBENTD", 3, 3), ("WEBENTH", 2, 3), ("SPCCOLDL", 5, 3), ("SPCSPRA3", 1, 3), ("SPRING", 1, 3), ("FIREBAA", 5, 3),
        ("CLOUDKA", 3, 3), ("COCOLDT", 9, 3), ("SPFIREPI", 1, 3), ("SPBOOM", 1, 3), ("SPCOMEX1", 1, 3), ("SPCOMEX2", 1, 3), ("FIREBAX", 1, 3), ("WOFIREX", 9, 3),
    ]:
        picture(name, cycles, frames)
    for name, frames in FRAMES.items():
        picture(name, 80, frames)
    # the colors that the vectors have for every game, see `palettes` in WorldVectors.h
    shutil.copy(HERE.parents[3] / "demo/override/pal16.png", HERE / "mpalette.png")


if __name__ == "__main__":
    main()
