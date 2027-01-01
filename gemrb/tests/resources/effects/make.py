#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Contributors to the GemRB project <https://gemrb.org>
#
# SPDX-License-Identifier: GPL-2.0-or-later

"""Writes the files next to this script: spells, items and effects for BG2, with few opcodes, and the files in bodies, places and spells.

blood/e2e/WorldVectorsEffects.h and blood/world/effect_services_tests.blood use them. Those in bodies are for ApplyEffect, in blood/e2e/WorldVectorsOpcodes.h and blood/world/opcode_bodies_tests.blood.
Those in places are for the opcodes of movement, pictures and texts, in the same header and blood/world/opcode_places_tests.blood.
Those in spells are for the opcodes of spells, summoned monsters and familiars, in the same header and blood/world/opcode_spells_tests.blood.
Those in lists are for static charges, lists, wishes and tables of monsters, in the same header and blood/world/opcode_effects_tests.blood.
Those in area are for traps, lists of projectiles and texts, in the same header and blood/world/opcode_area_tests.blood.
"""

import struct
from pathlib import Path

HERE = Path(__file__).parent

CHARISMA, CONSTITUTION, FATIGUE, MARK, DIMENSION_DOOR, SPELL_HIT = 6, 10, 93, 100, 124, 141
DAMAGE, STRENGTH, CREATE_MAGIC, REVEAL_AREA, CREATE_INVENTORY, AID = 12, 44, 111, 117, 122, 129
LEARN, ADD_SPELL, SET_TRAP = 147, 171, 252
# kinds of targets
SELF, PRESET, PARTY = 1, 2, 3
# timings
LIMITED, PERMANENT, WORN, DELAYED = 0, 1, 2, 4
# kinds of resistance
RESISTED, ALWAYS = 1, 3
LEVEL = 3
# the number of snare.pro in ../projectiles/projectl.ids
SNARE = 621


def effect(opcode, amount, target=PRESET, timing=LIMITED, duration=3, kind=0, chance=(100, 0), resistance=ALWAYS, save=0, levels=(0, 0), power=LEVEL, resource=b""):
    """The 48 bytes of version 1. kind: the second parameter. levels: from and to, in the place of the dice."""
    return struct.pack("<HBBiIBBIBB8sIIIIHH", opcode, target, power, amount, kind, timing, resistance, duration, *chance, resource, levels[1], levels[0], save, 0, 0, 0)


def spell(name, abilities, own=(), flags=0, times=(0, 0)):
    """abilities: (level, number of the projectile, effects) for each. own: the effects of the spell itself. times: rounds for each level and at the start, for the flag 0x40."""
    head = bytearray(0x72)
    head[:8] = b"SPL V1  "
    struct.pack_into("<IIQIH", head, 0x08, 0xFFFFFFFF, 0xFFFFFFFF, 0, flags, 1)
    # school and secondary type
    struct.pack_into("<HB", head, 0x25, 2, 5)
    struct.pack_into("<II", head, 0x28, *times)
    struct.pack_into("<I", head, 0x34, LEVEL)
    struct.pack_into("<II", head, 0x50, 0xFFFFFFFF, 0xFFFFFFFF)
    effects_at = len(head) + 40 * len(abilities)
    struct.pack_into("<IHIHH", head, 0x64, len(head), len(abilities), effects_at, 0, len(own))
    data, table = bytes(head), b"".join(own)
    for level, projectile, effects in abilities:
        # the number in the file is one above that of projectl.ids
        data += struct.pack("<B3x8xBBHHI8xHH4xH", 1, 1, 1, 30, level, 3, len(effects), len(table) // 48, projectile + 1)
        table += b"".join(effects)
    (HERE / name).write_bytes(data + table)


def item(name, model, effects):
    """The header of an item of ../world with these effects while it is worn, and without abilities."""
    head = bytearray((HERE.parent / "world" / model).read_bytes()[:0x72])
    struct.pack_into("<IHIHH", head, 0x64, len(head), 0, len(head), 0, len(effects))
    (HERE / name).write_bytes(bytes(head) + b"".join(effects))


def table(name, columns, rows, folder="places"):
    lines = [f"{row} {' '.join(str(value) for value in values)}" for row, values in rows]
    (HERE / folder / name).write_text("\n".join(["2DA V1.0", "*", " " + " ".join(columns), *lines]) + "\n")


def places():
    """Tables with the pictures of ../projectiles/pictures, lists of texts, and a spell that moves its target to the saved place, as its ability (emove) and as its own effects (emoveown)."""
    moves = [
        effect(MARK, 1, SELF, PERMANENT), effect(DIMENSION_DOOR, 0, SELF, PERMANENT, kind=2), effect(MARK, 2, SELF, PERMANENT), effect(DIMENSION_DOOR, 0, timing=PERMANENT, kind=2),
        effect(MARK, 3, timing=PERMANENT), effect(SPELL_HIT, 0, timing=PERMANENT, kind=2), effect(MARK, 4, SELF, PERMANENT),
    ]
    spell("places/emove.spl", [(1, 0, moves)])
    spell("places/emoveown.spl", [(1, 0, [])], moves)

    # a name that is missing, a star, two animations of their own (VVC) and five files with pictures only
    names = ["LOOP", "*", "ONCE", "LONG", "PHASES", "NOFILE", "AGAIN", "EF03TPR3"]
    table("shtable.2da", ["RESREF"], [(i, [names[i % 8]] if i not in (32, 33, 34) else []) for i in range(40)])
    table("cgtable.2da", ["RESREF", "SOUND", "EFFECT"], [(f"ROW{i}", [names[i % 8], i % 5, names[(i + 3) % 8]]) for i in range(20)])
    kinds = ["CRIT", "SMALL", "MEDIUM", "LARGE"] + [f"{kind}{size}" for kind in ("FIRE", "SPARK", "ICE", "ACID", "DIS") for size in "SML"]
    table("damage.2da", ["MAIN", "SPARKS", "GRADIENT", "BLEND"], [(kind, [names[i % 8], names[(i * 3 + 2) % 8], (47, -1, 19)[i % 3], i % 2]) for i, kind in enumerate(kinds)])

    table("etable.2da", ["STRREF"], [(i, [14011 + i]) for i in range(4)])
    for name, texts in (("esrc", [14021, 14022, 14023]), ("enotext", [])):
        (HERE / "places" / f"{name}.src").write_bytes(struct.pack("<I", len(texts)) + b"".join(struct.pack("<II", text, 1) for text in texts))

    # the palettes of two pictures as spell hits: 256 colors and one pixel
    for name, step in (("loop1", 3), ("phases3", 5)):
        colors = b"".join(bytes([i * step & 255, 255 - i, i, 0]) for i in range(256))
        (HERE / "places" / f"{name}.bmp").write_bytes(
            struct.pack("<2sIIIIiiHHIIiiII", b"BM", 54 + 1024 + 4, 0, 54 + 1024, 40, 1, 1, 1, 8, 0, 4, 0, 0, 256, 0) + colors + bytes(4)
        )
    # the name that the protection from a text looks for
    (HERE / "places" / "spconfus.bam").write_bytes((HERE.parent / "projectiles" / "pictures" / "loop.bam").read_bytes())


def creature(name, script="", worth=0, experience=0, points=2, weapon=None, effects=(), known=()):
    """The rabbit of the demo with these fields. weapon: the slot in use, with a sword in the second one for weapons. known: (name, level, kind) of each known spell, which is memorized once."""
    data = bytearray((HERE.parents[3] / "demo" / "override" / "rabbit.cre").read_bytes())
    struct.pack_into("<II", data, 0x14, worth, experience)
    struct.pack_into("<HH", data, 0x24, points, points)
    struct.pack_into("<32s", data, 0x280, script.encode())
    data[0x33] = 0  # effects of 48 bytes
    if weapon is not None:
        slots_at = struct.unpack_from("<I", data, 0x2B8)[0]
        struct.pack_into("<h", data, slots_at + 20, 0)
        struct.pack_into("<h", data, slots_at + 76, weapon)
        struct.pack_into("<II", data, 0x2BC, len(data), 1)
        data += struct.pack("<8sHHHHI", b"WSWORD", 0, 1, 0, 0, 1)
    struct.pack_into("<II", data, 0x2C4, len(data), len(effects))
    data += b"".join(effects)
    struct.pack_into("<II", data, 0x2A0, len(data), len(known))
    data += b"".join(struct.pack("<8sHH", spell.encode(), level, kind) for spell, level, kind in known)
    struct.pack_into("<II", data, 0x2A8, len(data), len(known))
    data += b"".join(struct.pack("<HHHHII", level, 2, 2, kind, i, 1) for i, (_, level, kind) in enumerate(known))
    struct.pack_into("<II", data, 0x2B0, len(data), len(known))
    data += b"".join(struct.pack("<8sI", spell.encode(), 1) for spell, _, _ in known)
    (HERE / "spells" / name).write_bytes(data)


def iwd2_creature(name, weapon, effects, pages, cleric):
    """A wizard 5 in the format 2.2, with a dagger in the second set of weapons. weapon: the number in use. cleric: his levels as one. pages: number (wizard 54 to 62, innate 72) to the spells (place in the list, all, not yet cast)."""
    data = bytearray(0x62E)
    data[:0x33] = (HERE.parents[3] / "demo" / "override" / "rabbit.cre").read_bytes()[:0x33]
    data[:8] = b"CRE V2.2"
    struct.pack_into("<HH", data, 0x24, 20, 20)
    # levels: all, cleric, wizard
    data[0x8A], data[0x8D], data[0x95] = 5 + cleric, cleric, 5
    struct.pack_into("<64I", data, 0xAC, *[0xFFFFFFFF] * 64)
    data[0x266:0x26C] = bytes([10] * 6)
    # neutral, a human, wizard, male
    data[0x384:0x388] = bytes([128, 1, 1, 11])
    data[0x389] = 1
    struct.pack_into("<32s", data, 0x394, name.upper().encode())
    for i in range(75):
        spells = pages.get(i, [])
        # the offsets and the counts of 63 pages of the classes, then of 9 domains, then both for innate spells, songs and shapes
        at, count = (0x3BA + 4 * i, 0x4B6 + 4 * i) if i < 63 else (0x5B2 + 4 * (i - 63), 0x5D6 + 4 * (i - 63)) if i < 72 else (0x5FA + 8 * (i - 72), 0x5FE + 8 * (i - 72))
        struct.pack_into("<I", data, at, len(data))
        struct.pack_into("<I", data, count, len(spells))
        data += b"".join(struct.pack("<4I", *spell, 0) for spell in spells) + struct.pack("<2I", *[sum(spell[1] for spell in spells)] * 2)
    slots = [0xFFFF] * 50
    slots[11] = 0
    struct.pack_into("<I", data, 0x612, len(data))
    data += struct.pack("<50HhH", *slots, weapon, 0)
    struct.pack_into("<II", data, 0x616, len(data), 1)
    data += struct.pack("<8sHHHHI", b"WDAGGER", 0, 0, 0, 0, 1)
    struct.pack_into("<II", data, 0x61E, len(data), len(effects))
    data += b"".join(effects)
    (HERE / "spells" / name).with_suffix(".cre").write_bytes(data)


def spells():
    """Creatures with more and less experience, the tables of the summoned monsters, two kinds of familiars with their later ones, creatures that their effects teach, and lists of spells."""
    for i, experience in enumerate((0, 10, 1000, 3000)):
        creature(f"emon{i}.cre", f"EMON{i}", 50, experience)
    # with one to three columns and rows
    monsters = [["EMON0"], ["EMON1", "SPFIREPI"], ["EMON2", "*", "SPBOOM"], ["EMON3", "NOFILE", "SPBOOM"], ["NOFILE", "SPFIREPI"]]
    for name, columns, rows in (
        ("monsum01", 1, (0,)), ("monsum02", 2, (1, 2)), ("monsum03", 3, (1, 2, 3)), ("anisum01", 1, (1, 2, 3)), ("anisum02", 2, (4,)), ("anisum03", 3, (3, 0)), ("esummon", 2, (1, 3, 2)),
    ):
        table(f"{name}.2da", ["MONSTER", "HIT", "AREAHIT"][:columns], [(i, (monsters[row] + ["*", "*"])[:columns]) for i, row in enumerate(rows)], "spells")

    # the name of the later one has the first six letters
    for name, later, points in (("EFAMA", "EFAMA25", 20), ("EFAMILAR", "EFAMIL25", 12)):
        creature(f"{name.lower()}.cre", name, 100, points=points)
        creature(f"{later.lower()}.cre", later, 200, points=2 * points)

    # 4 takes the roll for learning away. LPLAIN gets on the page that the file has for LHIGH, and the others on new ones.
    teaching = [effect(LEARN, 4, timing=PERMANENT, resource=b"LABJURE"), effect(LEARN, 4, timing=PERMANENT, resource=b"LPLAIN"), effect(ADD_SPELL, 0, timing=PERMANENT, resource=b"LINNATE")]
    for name, weapon in (("eteach", -1), ("eteach2", 1)):
        creature(f"{name}.cre", name.upper(), weapon=weapon, effects=teaching, known=[("LCONJURE", 2, 1), ("LHIGH", 1, 1)])
    # In IWD2 LABJURE is known already, LPLAIN comes behind LHIGH and LPRAY behind LABJURE. The third one is a cleric too, whose pages get both, and has LINNATE. 2 is the second set of weapons.
    teaching.append(effect(LEARN, 4, timing=PERMANENT, resource=b"LPRAY"))
    book = {54: [(0, 2, 1)], 55: [(3, 1, 1)], 56: [(2, 1, 1)]}
    for name, weapon, innate, cleric in (("iteach", -1, {}, 0), ("iteach2", 2, {}, 0), ("iteach3", -1, {72: [(0, 1, 0)]}, 3)):
        iwd2_creature(name, weapon, teaching, book | innate, cleric)

    for name, names in (("espllist", ["LABJURE", "*", "LPRAY", "NOFILE", "LABJURE"]), ("esplone", ["LINNATE"]), ("esplnone", [])):
        table(f"{name}.2da", ["SPELL"], [(i, [spell]) for i, spell in enumerate(names)], "spells")


def lists():
    """Spells that a mark tells apart, by the level and for the caster, the one of a static charge, tables of wishes and the table of the tables of monsters."""
    for i in (1, 2, 3):
        spell(f"lists/emark{i}.spl", [(1, 0, [effect(MARK, i), effect(MARK, 100 + i, SELF)]), (9, 0, [effect(MARK, 10 + i)])])
    # the enhanced editions put a B behind the first seven letters of the source
    shock = [(1, 0, [effect(DAMAGE, 1, kind=4 << 16, levels=(4, 1), timing=PERMANENT)]), (5, 0, [effect(DAMAGE, 20, kind=4 << 16, levels=(4, 2), timing=PERMANENT)])]
    spell("lists/estaticb.spl", shock)

    # the lowest and the highest wisdom. Everybody gets a wish of the first two
    wishes = [("EMARK1", 3, 8), ("EMARK2", 9, 14), ("EMARK3", 12, 16)]
    for name, rows in (("ewishall", [(spell_name, 0, 25) for spell_name, _, _ in wishes]), ("ewishany", [("EMARK1", 0, 25)]), ("ewish1", wishes[1:2]), ("ewish3", wishes), ("ewishno", []), ("ewishec", [("ECAST", 0, 25)])):
        table(f"{name}.2da", ["RESREF", "MIN", "MAX"], list(enumerate(rows)), "lists")
    table("smtables.2da", ["TABLE"], [(i, [name]) for i, name in enumerate(("ESUMMON", "MONSUM03", "NOFILE", "ANISUM01"))], "lists")


def area():
    """Traps with the projectile that waits (snare.pro), and the spells of their failures, an F behind the first seven letters. Then limits of traps, a list of projectiles and one of texts."""
    for i, name in enumerate(("etrap", "etraplng", "spcl9trp")):
        spell(f"area/{name}.spl", [(1, SNARE, [effect(MARK, 20 + i)]), (9, SNARE, [effect(MARK, 30 + i), effect(FATIGUE, 1)])])
    for i, name in enumerate(("etrapf", "etraplnf", "spcl9trf")):
        spell(f"area/{name}.spl", [(1, 0, [effect(MARK, 40 + i), effect(MARK, 50 + i, SELF)])])
    # the spell of a thief that sets one
    spell("area/ethief.spl", [(1, 0, [effect(SET_TRAP, 0, timing=PERMANENT, resource=b"ETRAP"), effect(MARK, 60, timing=PERMANENT)])])

    # the other kits and classes have the 2 of the second line
    (HERE / "area" / "traplimt.2da").write_text("2DA V1.0\n2\n LIMIT\nTHIEF 4\nKIT_ONE 6\nKIT_TWO 1\n")
    table("eclear.2da", ["PROJECTILE"], [("SNARE", [SNARE]), ("KIND2", [602])], "area")
    table("etexts.2da", ["STRREF"], [(i, [14041 + i]) for i in range(5)], "area")


def main():
    # by level: others only, both with a chance and a saving throw, and the party
    spell("emix.spl", [
        (1, 0, [effect(MARK, 1, timing=PERMANENT), effect(FATIGUE, 1)]),
        (5, 0, [
            effect(FATIGUE, 2, SELF, duration=5), effect(FATIGUE, 4, resistance=RESISTED), effect(MARK, 2, SELF, PERMANENT), effect(MARK, 3, chance=(49, 0)),
            effect(MARK, 4, chance=(100, 50)), effect(FATIGUE, 8, save=1),
        ]),
        (9, 0, [effect(FATIGUE, 1, SELF, PERMANENT), effect(MARK, 5, PARTY, DELAYED, 7), effect(FATIGUE, 16, timing=PERMANENT)]),
    ])
    # its durations go by the level
    spell("esimple.spl", [(1, 5, [effect(FATIGUE, 2), effect(MARK, 6, SELF), effect(MARK, 7, timing=DELAYED)])], [effect(FATIGUE, 1), effect(MARK, 8, PARTY)], 0x40, (2, 3))
    # without an ability
    spell("eown.spl", [], [effect(FATIGUE, 4), effect(MARK, 9, PARTY, PERMANENT)])
    # for apply_effect_item: on the caster, for good, and on the target
    spell("ecast.spl", [(1, 0, [effect(FATIGUE, 27, SELF, duration=100), effect(FATIGUE, 1, timing=PERMANENT), effect(MARK, 10, timing=PERMANENT)])])
    # permanent changes to undo: adding and setting. The one with a duration only ends, and the second ability is not looked at.
    for kind in (0, 1):
        for i, amount in enumerate((0, 3, -3)):
            effects = [effect(FATIGUE, amount, timing=PERMANENT, kind=kind), effect(FATIGUE, 20, duration=100), effect(MARK, 11, timing=PERMANENT)]
            spell(f"eundo{3 * kind + i}.spl", [(1, 0, effects), (5, 0, [effect(FATIGUE, 7, timing=PERMANENT)])])
    # a permanent change that can be resisted and saved against
    spell("eundo6.spl", [(1, 0, [effect(FATIGUE, 3, timing=PERMANENT, resistance=RESISTED, save=1)])])

    # a charm of a mage in PST that lasts for good
    spell("echarm.spl", [(1, 0, [effect(CHARISMA, 2, timing=PERMANENT)])])

    item("ering.itm", "wring.itm", [
        effect(FATIGUE, 1, SELF, WORN), effect(FATIGUE, 2, timing=WORN), effect(MARK, 1, timing=WORN), effect(FATIGUE, 4),
    ])
    item("ehelm.itm", "whelm.itm", [
        effect(FATIGUE, 8, SELF, WORN, chance=(100, 40)), effect(FATIGUE, 16, timing=WORN, chance=(60, 0)), effect(MARK, 2, SELF, WORN), effect(FATIGUE, 32, timing=WORN, resistance=RESISTED),
    ])
    item("econ.itm", "wring.itm", [effect(CONSTITUTION, 1, SELF, WORN)])

    (HERE / "eplain.eff").write_bytes(effect(FATIGUE, 2, resistance=RESISTED, save=1, levels=(2, 9), power=2))
    # version 2: school 3, levels 4 to 6, a source, a place, a slot, caster level 7, first_apply 1 and secondary type 6
    (HERE / "efull.eff").write_bytes(
        b"EFF V2.0" + b"EFF V2.0"
        + struct.pack("<IIIiIHHIHH", MARK, SELF, 5, 9, 1, LIMITED, 0, 8, 20, 10)
        + b"SPWI102\0" + struct.pack("<IIIIHHIIIII", 0, 0, 2, 1, 0, 1, 3, 0, 4, 6, RESISTED) + struct.pack("<4I", 11, 12, 13, 14)
        + b"SPWI103\0" + b"SPWI104\0" + struct.pack("<4iI", 21, 22, 23, 24, 2) + b"SPWI101\0" + struct.pack("<IIi32xIII60x", 0x400, 15, 3, 7, 1, 6)
    )

    # the effects that ApplyEffect applies: their own timing does not count, the first two can fail, the strength can be resisted and saved against
    for name, data in {
        "ebstr": effect(STRENGTH, 3, chance=(59, 0), resistance=RESISTED, save=1),
        "ebaid": effect(AID, 2, chance=(100, 30)),
        "ebdam": effect(DAMAGE, 4, kind=2 << 16, levels=(3, 2)),
        "ebitem": effect(CREATE_INVENTORY, 1, resource=b"WPOTION"),
        "ebarea": effect(REVEAL_AREA, 1),
        "ebmagic": effect(CREATE_MAGIC, 0, resource=b"WSWORD"),
    }.items():
        (HERE / "bodies" / f"{name}.eff").write_bytes(data)
    # WBOW has no kind of ammunition and takes bolts. This one takes arrows: the word 50 of its ability.
    bow = bytearray((HERE.parent / "world" / "wbow.itm").read_bytes())
    struct.pack_into("<H", bow, struct.unpack_from("<I", bow, 0x64)[0] + 50, 1)
    (HERE / "bodies" / "wbows.itm").write_bytes(bow)
    places()
    spells()
    lists()
    area()


if __name__ == "__main__":
    main()
