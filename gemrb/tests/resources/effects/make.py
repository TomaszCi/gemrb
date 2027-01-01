#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Contributors to the GemRB project <https://gemrb.org>
#
# SPDX-License-Identifier: GPL-2.0-or-later

"""Writes the files next to this script: spells, items and effects for BG2, with few opcodes, and the effects in bodies.

blood/e2e/WorldVectorsEffects.h and blood/world/effect_services_tests.blood use them. Those in bodies are for ApplyEffect, in blood/e2e/WorldVectorsOpcodes.h and blood/world/opcode_bodies_tests.blood.
"""

import struct
from pathlib import Path

HERE = Path(__file__).parent

CHARISMA, CONSTITUTION, FATIGUE, MARK = 6, 10, 93, 100
DAMAGE, STRENGTH, CREATE_MAGIC, REVEAL_AREA, CREATE_INVENTORY, AID = 12, 44, 111, 117, 122, 129
# kinds of targets
SELF, PRESET, PARTY = 1, 2, 3
# timings
LIMITED, PERMANENT, WORN, DELAYED = 0, 1, 2, 4
# kinds of resistance
RESISTED, ALWAYS = 1, 3
LEVEL = 3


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


if __name__ == "__main__":
    main()
