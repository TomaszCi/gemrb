#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Contributors to the GemRB project <https://gemrb.org>
#
# SPDX-License-Identifier: GPL-2.0-or-later

"""Writes the game files next to this script: the versions of each format that the repository does not have.

Every field has another value. <file>.txt lists them, one "field value" per line, in the order of the file.
expected/ is not written here. It holds what the C++ writers make of these files, see blood/e2e/FormatVectors.h.
"""

import random
import struct
from pathlib import Path

HERE = Path(__file__).parent
INTS = {"u8": "B", "u16": "H", "u32": "I", "i8": "b", "i16": "h", "i32": "i"}
WIDTHS = {"res": 8, "var": 32}
SHAPES = {"point": "2h", "point32": "2i", "region": "4H", "box": "4H"}


class Record:
    """Fields of a layout such as "u16 kind; res icon; u8*3 levels; -4; u32 @offset".

    -4 are reserved bytes, filled with noise. Fields with @ are not listed as they are: they say where or how many, or are listed in another form.
    """

    def __init__(self, rnd, layout, **fixed):
        self.fields = []
        self.values = {}
        used = set()
        for part in filter(None, (p.strip() for p in layout.split(";"))):
            if part[0] == "-":
                self.fields.append(("bytes", None, bytes(rnd.randrange(1, 256) for _ in range(int(part[1:])))))
                continue
            kind, name = part.split()
            kind, _, count = kind.partition("*")
            plain = name.lstrip("@")
            for i in range(int(count or 1)):
                key = f"{plain}.{i}" if count else plain
                self.fields.append((kind, key, name[0] == "@"))
                self.values[key] = 0 if name[0] == "@" and kind in INTS else self.unique(rnd, kind, used)
        for name, value in fixed.items():
            self.set(name, value)

    @staticmethod
    def unique(rnd, kind, used):
        while True:
            value = Record.random(rnd, kind)
            if value not in used:
                used.add(value)
                return value

    @staticmethod
    def random(rnd, kind):
        if kind in INTS:
            size = struct.calcsize(INTS[kind]) * 8
            return rnd.randrange(1, 2**size) if kind[0] == "u" else rnd.randrange(-(2 ** (size - 1)), 0)
        if kind in ("res", "var") or kind.startswith("text"):
            size = {"res": rnd.randrange(5, 9), "var": rnd.randrange(9, 33)}.get(kind) or min(int(kind[4:]), 20)
            return "".join(rnd.choice("abcdefghijkmnpqrstuvwxyzABCDEFGHJKLMNPQRSTUVWXYZ") for _ in range(size))
        if kind in ("point", "point32"):
            return (rnd.randrange(1, 3000), rnd.randrange(1, 3000))
        if kind in ("region", "box"):
            return tuple(rnd.randrange(1, 900) for _ in range(4))
        return bytes(rnd.randrange(1, 256) for _ in range(int(kind[5:])))

    def set(self, name, value):
        if isinstance(value, list):
            for i, item in enumerate(value):
                self.set(f"{name}.{i}", item)
            return
        assert name in self.values, name
        self.values[name] = value

    def pack(self, reserved=True):
        out = b""
        for kind, key, extra in self.fields:
            if key is None:
                out += extra if reserved else bytes(len(extra))
                continue
            value = self.values[key]
            if kind in INTS:
                out += struct.pack("<" + INTS[kind], value)
            elif kind == "box":
                x, y, w, h = value
                out += struct.pack("<4H", x, y, x + w, y + h)
            elif kind in SHAPES:
                out += struct.pack("<" + SHAPES[kind], *value)
            elif kind in WIDTHS or kind.startswith("text"):
                out += value.encode().ljust(WIDTHS.get(kind) or int(kind[4:]), b"\0")
            else:
                out += value
        return out

    def size(self):
        return len(self.pack())

    def lines(self, at=""):
        out = []
        for kind, key, extra in self.fields:
            if key is None or extra:
                continue
            value = self.values[key]
            if kind in ("region", "box"):
                value = "{},{} {}x{}".format(*value)
            elif kind in SHAPES:
                value = "{},{}".format(*value)
            elif isinstance(value, bytes):
                value = value.hex()
            out.append(f"{at}{key} {value}".rstrip())
        return out


def listed(name, records):
    """The lines of a list of records, or of records with a list of their own."""
    out = []
    for i, record in enumerate(records):
        record, children = record if isinstance(record, tuple) else (record, [])
        out += record.lines(f"{name}.{i}.")
        for child, items in children:
            out += listed(f"{name}.{i}.{child}", items)
    return out


def write(path, data, lines=None):
    path = HERE / path
    path.parent.mkdir(exist_ok=True, parents=True)
    path.write_bytes(data)
    if lines is not None:
        path.with_name(path.name + ".txt").write_text("".join(line + "\n" for line in lines))


# --- EFF

EFFECT_V1 = """
u16 opcode; u8 target; u8 power; u32 parameter1; u32 parameter2; u8 timing; u8 resistance; u32 duration; u8 probability_max; u8 probability_min;
res resource; u32 dice_thrown; u32 dice_sides; u32 save_type; u32 save_bonus; u16 is_variable; u16 save_for_half
"""
EFFECT_V2 = """
bytes8 @signature; u32 opcode; u32 target; u32 power; u32 parameter1; u32 parameter2; u16 timing; u16 timing_high; u32 duration; u16 probability_max; u16 probability_min;
res resource; u32 dice_thrown; u32 dice_sides; u32 save_type; u32 save_bonus; u16 is_variable; u16 save_for_half; u32 primary_type; u32 unknown;
u32 min_level; u32 max_level; u32 resistance; u32 parameter3; u32 parameter4; u32 parameter5; u32 parameter6; res resource2; res resource3;
point32 source; point32 position; u32 source_type; res source_name; u32 source_flags; u32 projectile; i32 slot; var variable; u32 caster_level;
u32 first_apply; u32 secondary_type; -60
"""


def effect_v1(rnd, **fixed):
    return Record(rnd, EFFECT_V1, **fixed)


def effect_v2(rnd, signature=bytes(8), **fixed):
    return Record(rnd, EFFECT_V2, **{"signature": signature, **fixed})


def effects():
    rnd = random.Random("eff")
    write("eff/v1.eff", (e := effect_v1(rnd)).pack(), e.lines())
    for name, fixed in (("v2", {"is_variable": 0}), ("variable", {"is_variable": 1, "opcode": 187})):
        e = effect_v2(rnd, b"EFF V2.0", **fixed)
        write(f"eff/{name}.eff", b"EFF V2.0" + e.pack(), e.lines())
        write(f"eff/{name}.clean", b"EFF V2.0" + e.pack(reserved=False))


# --- ITM and SPL

ITEM = """
bytes8 @signature; u32 name; u32 identified_name; res replacement; u32 flags; u16 kind; u32 usability; text2 animation; u8 min_level; u8 unknown1;
u8 min_strength; u8 unknown2; u8 min_strength_bonus; u8 kits.0; u8 min_intelligence; u8 kits.1; u8 min_dexterity; u8 kits.2; u8 min_wisdom; u8 kits.3;
u8 min_constitution; u8 proficiency; u8 min_charisma; u8 unknown3; u32 price; u16 max_stack; res icon; u16 lore; res ground_icon; u32 weight;
u32 description; u32 identified_description; res description_icon; u32 enchantment;
u32 @abilities_at; u16 @ability_count; u32 @effects_at; u16 @first_effect; u16 @effect_count
"""
ITEM_PST = "; res dialog; u32 dialog_name; u16 wield_color; bytes26 unknown"
ITEM_IWD2 = "; bytes16 unknown"
ITEM_ABILITY = """
u8 kind; u8 id_required; u8 location; u8 alt_dice_sides; res icon; u8 target; u8 target_count; u16 range; u8 projectile_type; u8 alt_dice_thrown;
u8 speed; u8 alt_damage_bonus; u16 thac0_bonus; u16 dice_sides; u16 dice_thrown; i16 damage_bonus; u16 damage_type; u16 @effect_count; u16 @first_effect;
u16 charges; u16 charge_depletion; u32 recharge_flags; u16 projectile; u16*3 melee_animation; u16 arrow; u16 bolt; u16 bullet
"""
SPELL = """
bytes8 @signature; u32 name; u32 identified_name; res completion_sound; u32 flags; u16 kind; u16 exclusion_school; u16 priest_type; u16 casting_graphics;
u8 unknown1; u16 primary_type; u8 secondary_type; u32 unknown2; u32 unknown3; u32 unknown4; u32 level; u16 unknown5; res icon; u16 unknown6;
u32 unknown7; u32 unknown8; u32 unknown9; u32 description; u32 identified_description; u32 unknown10; u32 unknown11; u32 unknown12;
u32 @abilities_at; u16 @ability_count; u32 @effects_at; u16 @first_effect; u16 @effect_count
"""
SPELL_IWD2 = "; u8 time_per_level; u8 time_constant; bytes14 unknown13"
SPELL_ABILITY = """
u8 form; u8 hostile; u8 location; u8 unknown; res icon; u8 target; u8 target_count; u16 range; u16 level; u32 casting_time; u16 dice_sides;
u16 dice_thrown; u16 damage_bonus; u16 damage_type; u16 @effect_count; u16 @first_effect; u16 charges; u16 charge_depletion; u16 projectile
"""


def with_abilities(rnd, path, header, abilities):
    """Header, two abilities, then the effects: 1 of the header, 2 and 1 of the abilities."""
    own = [effect_v1(rnd, target=2)]
    lists = [[effect_v1(rnd), effect_v1(rnd)], [effect_v1(rnd)]]
    header.set("abilities_at", header.size())
    header.set("ability_count", 2)
    header.set("effects_at", header.size() + 2 * abilities[0].size())
    header.set("effect_count", 1)
    first = 1
    for ability, items in zip(abilities, lists):
        ability.set("effect_count", len(items))
        ability.set("first_effect", first)
        first += len(items)
    data = b"".join(r.pack() for r in [header, *abilities, *own, *lists[0], *lists[1]])
    entries = [(a, [("effects", items)]) for a, items in zip(abilities, lists)]
    write(path, data, header.lines() + listed("abilities", entries) + listed("effects", own))


def items_and_spells():
    for name, signature, extra in (("v1", b"ITM V1  ", ""), ("pst", b"ITM V1.1", ITEM_PST), ("iwd2", b"ITM V2.0", ITEM_IWD2)):
        rnd = random.Random("itm" + name)
        # a dagger, for the finesse flag; a melee ability, and a launched one without a projectile
        header = Record(rnd, ITEM + extra, signature=signature, kind=0x10, max_stack=1)
        abilities = [Record(rnd, ITEM_ABILITY, kind=1), Record(rnd, ITEM_ABILITY, kind=4, target_count=0, projectile=0, arrow=0, bolt=0, bullet=0)]
        with_abilities(rnd, f"itm/{name}.itm", header, abilities)
    # the flag says that the duration is in unknown2 and unknown3
    for name, signature, extra, flags in (
        ("v1", b"SPL V1  ", "", 0), ("simple", b"SPL V1  ", "", 0x40), ("iwd2", b"SPL V2.0", SPELL_IWD2, 0xC000),
    ):
        rnd = random.Random("spl" + name)
        header = Record(rnd, SPELL + extra, signature=signature, flags=flags)
        abilities = [Record(rnd, SPELL_ABILITY, target=5), Record(rnd, SPELL_ABILITY, target=4, target_count=0, projectile=0)]
        with_abilities(rnd, f"spl/{name}.spl", header, abilities)


# --- PRO

PROJECTILE = """
bytes8 @signature; u16 kind; u16 speed; u32 flags; res firing_sound; res arrival_sound; res travel_vvc; u32 spark_color; u32 ext_flags; u32 text; u32 pulse;
u16 color_speed; u16 shake; u16 ids_value; u16 ids_type; u16 ids_value2; u16 ids_type2; res failure_spell; res success_spell; -172;
u32 travel_flags; res image; res shadow; u8 sequence; u8 shadow_sequence; u16 light_z; u16 light_x; u16 light_y; res palette; bytes7 gradients; u8 smoke_speed;
bytes7 smoke_gradients; u8 aim; u16 smoke_animation; res*3 trail_images; u16*3 trail_speeds; -172
"""
PROJECTILE_AREA = """
u32 flags; u16 trigger_radius; u16 explosion_radius; res sound; u16 delay; u16 fragment_animation; u16 fragment_projectile; u8 explosion_count;
u8 explosion_kind; u16 explosion_color; u16 explosion_projectile; res vvc; u16 cone_width; -2; res spread; res secondary; res area_sound; u32 area_flags;
u16 dice_count; u16 dice_size; point tile; -180
"""


def projectiles():
    for name, kind, fixed in (("none", 1, {}), ("single", 2, {}), ("area", 3, {"cone_width": 90}), ("cone", 3, {"cone_width": 400, "tile": (0, 0)})):
        rnd = random.Random("pro" + name)
        header = Record(rnd, PROJECTILE, signature=b"PRO V1.0", kind=kind)
        area = Record(rnd, PROJECTILE_AREA, **fixed) if kind == 3 else None
        write(f"pro/{name}.pro", header.pack() + (area.pack() if area else b""), header.lines() + (area.lines("area.") if area else []))


def join(header, *parts, gap=0):
    """The header and its sections. A section is a list of records or bytes, and the fields for its place and its count."""
    data = b""
    for content, at, count in parts:
        data += b"\xEE" * gap
        header.set(at, header.size() + len(data))
        if count:
            header.set(count, len(content))
        data += content if isinstance(content, bytes) else b"".join(r.pack() for r in content)
    return header.pack() + data


# --- CRE

CARRIED_ITEM = "res name; u16 expired; u16*3 usages; u32 flags"
KNOWN_SPELL = "res name; u16 level; u16 kind"
SPELL_PAGE = "u16 level; u16 slots; u16 slots_with_bonus; u16 kind; u32 @first; u32 @count"
MEMORIZED_SPELL = "res name; u32 flags"
IWD2_SPELL = "u32 index; u32 total; u32 remaining; -4"
IWD2_PAGE = "u32 slots; u32 slots_with_bonus"

CREATURE = """
bytes8 @signature; u32 long_name; u32 short_name; u32 flags; u32 xp_value; u32 xp; u32 gold; u32 state; i16 hit_points; u16 max_hit_points;
u32 animation; u8*7 colors; u8 effect_version; res small_portrait; res large_portrait; u8 reputation;
"""
ARMOR = "i16 armor_class; i16 ac_crushing; i16 ac_missile; i16 ac_piercing; i16 ac_slashing; i8 thac0; u8 attack_rate;"
RESISTANCES = """
i8 resist_fire; i8 resist_cold; i8 resist_electricity; i8 resist_acid; i8 resist_magic; i8 resist_magic_fire; i8 resist_magic_cold; i8 resist_slashing;
i8 resist_crushing; i8 resist_piercing; i8 resist_missile;
"""
SKILLS = """
u8 set_traps; u8 lore; u8 lockpicking; u8 stealth; u8 traps; u8 pickpocket; u8 fatigue; u8 intoxication; i8 luck; u8*21 proficiencies; u8 tracking; -32;
u32*100 texts; u8*3 levels; u8 gender; u8 strength; u8 strength_extra; u8 intelligence; u8 wisdom; u8 dexterity; u8 constitution; u8 charisma;
u8 morale; u8 morale_break; u8*1 hated_races; u8 morale_recovery; -1; u32 kit_value; res*5 scripts;
"""
AD_D = CREATURE + "u8 hide_in_shadows; -2;" + ARMOR + "i8 save_death; i8 save_wands; i8 save_poly; i8 save_breath; i8 save_spell;" + RESISTANCES
KIND = """
u8 allegiance; u8 general; u8 race; u8 class; u8 specific; u8 sex; -5; u8 alignment; u16 global_id; u16 local_id; var script_name;
"""
SPELL_TABLES = "u32 @known_at; u32 @known_count; u32 @pages_at; u32 @page_count; u32 @memorized_at; u32 @memorized_count;"
TABLES = "u32 @slots_at; u32 @items_at; u32 @item_count; u32 @effects_at; u32 @effect_count; res dialog"
PST = """
bytes36 pst_unknown; u32 overlay_offset; u32 overlay_size; u32 xp_mage; u32 xp_thief; u16*10 internals; i8*4 death_counters; var kill_var; u8 dialog_range;
u8 personal_space; -1; u8 color_count; u32 appearance; u16*7 pst_colors; bytes10 color_places; -16; u16*2 pst_words; -1; u8 species; u8 team; u8 faction;
"""
IWD = """
u8 hidden; u8 sets_death_var; u8 counts_kill; u8 iwd_byte; u16*5 internals; var kill_var; var kill_counter; u16 auto_save; u16 saved_x; u16 saved_y;
u16 saved_face; bytes15 iwd_unknown;
"""
IWD2_SKILLS = """
i8 resist_magic_damage; -4; u8 fatigue; u8 intoxication; i8 luck; -34; u8 total_level; u8*11 levels; -22; u32*64 texts; res specifics_script;
res area_script; u8 enchantment; -3; u32*3 feats; -12; u8*26 proficiencies; -38; u8*16 skills; -50; u8 challenge_rating; u8*8 hated_races; u8 subrace; -1;
u8 gender; u8 strength; u8 intelligence; u8 wisdom; u8 dexterity; u8 constitution; u8 charisma; u8 morale; u8 morale_break; u8 morale_recovery; -1;
u32 kit_value; res*5 scripts;
"""
CREATURES = {
    "bg1": AD_D + "u8 detect_illusions;" + SKILLS + KIND + SPELL_TABLES + TABLES,
    "bg2": AD_D + "u8 detect_illusions;" + SKILLS + KIND + SPELL_TABLES + TABLES,
    "pst": AD_D + "u8 free_proficiencies;" + SKILLS + PST + KIND + SPELL_TABLES + TABLES,
    "iwd": AD_D + "u8 detect_illusions;" + SKILLS + IWD + "bytes3 iwd_unknown2;" + KIND + SPELL_TABLES + TABLES,
    "iwd2": CREATURE + "-1;" + ARMOR + "i8 save_death; i8 save_wands; i8 save_poly;" + RESISTANCES + IWD2_SKILLS + IWD
    + "u8 translucency; -1; u8 special_flags; -3; u8 skill_points; -124;" + KIND + "u16 class_copy; u32 class_mask;"
    + "u32*63 @pages_at; u32*63 @page_sizes; u32*9 @domains_at; u32*9 @domain_sizes; "
    + "u32 @innates_at; u32 @innate_count; u32 @songs_at; u32 @song_count; u32 @shapes_at; u32 @shape_count;" + TABLES,
}
CREATURE_SIGNATURES = {"bg1": b"CRE V1.0", "bg2": b"CRE V1.0", "pst": b"CRE V1.2", "iwd": b"CRE V9.0", "iwd2": b"CRE V2.2"}
SLOTS = {"bg1": 38, "bg2": 38, "pst": 46, "iwd": 38, "iwd2": 50}
# values that the rules of the engine accept
SANE = {
    "state": 0, "hit_points": 23, "max_hit_points": 31, "animation": 0x6100, "attack_rate": 8, "allegiance": 129, "general": 1, "race": 3, "class": 2,
    "specific": 101, "sex": 4, "alignment": 0x12, "strength": 17, "strength_extra": 61, "intelligence": 9, "wisdom": 13, "dexterity": 15,
    "constitution": 14, "charisma": 10, "morale": 11, "morale_break": 5, "morale_recovery": 7,
}


def creature(name, version, reverse=False):
    rnd = random.Random("cre" + name)
    head = Record(rnd, CREATURES[version], signature=CREATURE_SIGNATURES[version], effect_version=int(version not in ("bg1", "pst")))
    for key, value in SANE.items():
        if key in head.values:
            head.set(key, value)
    if version == "iwd2":
        head.set("levels", [0, 0, 0, 0, 5, 0, 0, 0, 6, 0, 0])
        head.set("total_level", 11)
    else:
        head.set("levels", [6, 1, 12])
    items = [Record(rnd, CARRIED_ITEM) for _ in range(3)]
    slots = [0xFFFF] * SLOTS[version]
    # an amulet, the last slot of the backpack, and one between
    slots[6], slots[21], slots[SLOTS[version] - 1] = 1, 0, 2
    inventory = Record(rnd, f"u16*{len(slots)} slots; i16 equipped; u16 equipped_ability", slots=slots, equipped=2, equipped_ability=1)
    make = effect_v2 if head.values["effect_version"] else effect_v1
    # they wait for a time that is far away, so that nothing changes them
    effects = [make(rnd, is_variable=0, opcode=opcode, timing=4, duration=0x70000000 + opcode, save_type=opcode) for opcode in (10, 44)]
    lines, sections = [], []
    if version == "iwd2":
        pages = b""
        for i in range(75):
            # spells of a bard, a cleric, a domain, and one innate ability, song and shape
            spells = [Record(rnd, IWD2_SPELL, index=n, total=n + 2, remaining=n + 1) for n in {0: [1, 2], 10: [3], 63: [4], 72: [0], 73: [1], 74: [2]}.get(i, [])]
            page = Record(rnd, IWD2_PAGE)
            at = head.size() + len(pages)
            if i < 72:
                kind, n = ("page", i) if i < 63 else ("domain", i - 63)
                head.set(f"{kind}s_at.{n}", at)
                head.set(f"{kind}_sizes.{n}", len(spells))
            else:
                kind = ("innate", "song", "shape")[i - 72]
                head.set(f"{kind}s_at", at)
                head.set(f"{kind}_count", len(spells))
            pages += b"".join(r.pack() for r in spells) + page.pack()
            lines += page.lines(f"iwd2_pages.{i}.") + listed(f"iwd2_pages.{i}.spells", spells)
    else:
        known = [Record(rnd, KNOWN_SPELL, level=level, kind=kind) for level, kind in ((0, 0), (0, 0), (2, 1))]
        memorized = [Record(rnd, MEMORIZED_SPELL, flags=flags) for flags in (1, 0, 1)]
        spell_pages = [
            Record(rnd, SPELL_PAGE, level=0, kind=0, slots=3, slots_with_bonus=4, first=0, count=2),
            Record(rnd, SPELL_PAGE, level=2, kind=1, slots=1, slots_with_bonus=2, first=2, count=1),
        ]
        sections += [(known, "known_at", "known_count"), (spell_pages, "pages_at", "page_count"), (memorized, "memorized_at", "memorized_count")]
        lines += listed("known_spells", known) + listed("spell_pages", [(spell_pages[0], [("spells", memorized[:2])]), (spell_pages[1], [("spells", memorized[2:])])])
    sections += [([inventory], "slots_at", None), (items, "items_at", "item_count"), (effects, "effects_at", "effect_count")]
    if version == "iwd2":
        fields = head.size()
        head.set("slots_at", fields + len(pages))
        head.set("items_at", fields + len(pages) + inventory.size())
        head.set("item_count", 3)
        head.set("effects_at", fields + len(pages) + inventory.size() + 60)
        head.set("effect_count", 2)
        data = head.pack() + pages + inventory.pack() + b"".join(r.pack() for r in items + effects)
    else:
        data = join(head, *(reversed(sections) if reverse else sections), gap=5 if reverse else 0)
    return data, head.lines() + lines + inventory.lines() + listed("items", items) + listed("effects", effects)


QUICK = "u16*4 quick.weapons; u16*4 quick.weapon_abilities; res*3 quick.spells; u16*{0} quick.items; u16*{0} quick.item_abilities"
CHARACTERS = {v: "bytes8 @signature; var name; u32 @creature_at; u32 @creature_size; " + QUICK.format(5 if v == "pst" else 3) for v in ("bg1", "bg2", "pst", "iwd")}
CHARACTERS["iwd2"] = """
bytes8 @signature; var name; u32 @creature_at; u32 @creature_size; u16*8 quick.weapons; u16*8 quick.weapon_abilities; res*9 quick.spells; u8*9 quick.spell_kinds; -1;
u16*3 quick.items; u16*3 quick.item_abilities; res*9 quick.innates; res*9 quick.songs; u32*9 quick.buttons; -26; var sound_folder; res sound_set;
u32*16 extra_settings; -56
"""
CHARACTER_SIGNATURES = {"bg1": b"CHR V1.0", "bg2": b"CHR V2.0", "pst": b"CHR V1.2", "iwd": b"CHR V1.0", "iwd2": b"CHR V2.2"}


def quick_iwd2(record):
    """A button has a spell, an innate ability or a song."""
    for i in range(9):
        record.set(f"quick.spells.{i}", record.values[f"quick.spells.{i}"] if i < 4 else "")
        record.set(f"quick.innates.{i}", record.values[f"quick.innates.{i}"] if 4 <= i < 7 else "")
        record.set(f"quick.songs.{i}", record.values[f"quick.songs.{i}"] if i >= 7 else "")
        record.set(f"quick.spell_kinds.{i}", i + 1 if i < 4 else 0)
        record.set(f"quick.buttons.{i}", 20 + i)


def spell_lists():
    """The lists of the spells of IWD2, which has numbers instead of names in creatures. Levels are those of the 7 classes."""
    (HERE / "tables").mkdir(exist_ok=True)
    for name, rows in {
        "listinnt": ["INNA"], "listsong": ["SONG"], "listshap": ["SHAP"], "listspll": ["SPLL"], "listmage": ["*****"], "listdomn": ["*****"],
    }.items():
        with open(HERE / "tables" / f"{name}.2da", "w") as f:
            columns = " ".join(f"L{i}" for i in range(9 if name in ("listmage", "listdomn") else 7)) + " " if name[4:] in ("spll", "mage", "domn") else ""
            f.write(f"2DA V1.0\n*\n {columns}NAME\n")
            for i in range(5 if rows[0][0] != "*" else 1):
                f.write(f"{i} {(('2 ' if i == 3 else '1 ') * len(columns.split()))}{rows[0]}{i:02}\n")


def creatures():
    for version in CREATURES:
        data, lines = creature(version, version)
        write(f"cre/{version}.cre", data, lines)
        head = Record(random.Random("chr" + version), CHARACTERS[version], signature=CHARACTER_SIGNATURES[version])
        if version == "iwd2":
            quick_iwd2(head)
        head.set("creature_at", head.size())
        head.set("creature_size", len(data))
        write(f"chr/{version}.chr", head.pack() + data, head.lines() + ["creature." + line for line in lines])
    write("cre/reversed.cre", *creature("reversed", "bg2", reverse=True))


# --- ARE

AREA_1 = "bytes8 @signature; res wed; u32 last_save; u32 flags; -48; u16 kind; u16 rain; u16 snow; u16 fog; u16 lightning; -2;"
AREA_2 = """
u32 @actors_at; u16 @actor_count; u16 @region_count; u32 @regions_at; u32 @spawns_at; u32 @spawn_count; u32 @entrances_at; u32 @entrance_count;
u32 @containers_at; u16 @container_count; u16 @item_count; u32 @items_at; u32 @vertices_at; u16 @vertex_count; u16 @ambient_count; u32 @ambients_at;
u32 @variables_at; u32 @variable_count; -4; res script; u32 @explored_size; u32 @explored_at; u32 @door_count; u32 @doors_at; u32 @animation_count;
u32 @animations_at; u32 @tile_count; u32 @tiles_at; u32 @songs_at; u32 @rest_at;
"""
AREA_3 = "u32 @notes_at; u32 @note_count; u32 @traps_at; u32 @trap_count; res*2 dreams;"
AREAS = {
    "bg": AREA_1 + AREA_2 + AREA_3 + "-56",
    "pst": AREA_1 + AREA_2 + "-4;" + AREA_3 + "-52",
    "iwd": AREA_1 + AREA_2 + AREA_3 + "-56",
    "iwd2": AREA_1 + "u32 difficulty; -12;" + AREA_2 + AREA_3 + "-56",
}
SONGS = "u32*10 songs; res*2 day.ambients; u32 day.volume; res*2 night.ambients; u32 night.volume; u32 reverb; -60"
REST = """
-32; u32*10 rest.texts; res*10 rest.creatures; u16 rest.creature_count; u16 rest.difficulty; u32 rest.duration; u16 rest.walk_distance;
u16 rest.follow_distance; u16 rest.maximum; u16 rest.enabled; u16 rest.day_chance; u16 rest.night_chance; -56
"""
ACTOR = """
var name; point position; point destination; u32 flags; u16 spawned; u8 letter; u8 difficulty_margin; -4; u32 orientation; u32 removal_time;
u16 walk_distance; -2; u32 schedule; u32 talk_count; res dialog; res*6 scripts; res creature_name; u32 @creature_at; u32 @creature_size;
"""
TRAP_FIELDS = "u16 trap_detection; u16 trap_removal; u16 trapped; u16 trap_detected; point launch;"
REGION = """
var name; u16 kind; box bounds; u16 @vertex_count; u32 @first_vertex; u32 trigger_value; u32 cursor; res destination; var entrance; u32 flags; u32 text;
""" + TRAP_FIELDS + "res key; res script; point use_point;"
TALK = "res sound; point talk_position; u32 dialog_name; res dialog"
REGIONS = {
    "bg": REGION + "-36;" + TALK,
    "pst": REGION + "-36;" + TALK,
    "iwd": REGION + "point32 other_point; -28;" + TALK,
    "iwd2": REGION + "point32 other_point; -28;" + TALK,
}
SPAWN = """
var name; point position; res*10 @creatures; u16 @creature_count; u16 difficulty; u16 frequency; u16 method; u32 duration; u16 walk_distance;
u16 follow_distance; u16 maximum; u16 enabled; u32 schedule; u16 day_chance; u16 night_chance; -56
"""
ENTRANCE = "var name; point position; u16 face; bytes66 unknown"
CONTAINER = "var name; point position; u16 kind; u16 lock_difficulty; u32 flags;" + TRAP_FIELDS + """
box bounds; u32 @first_item; u32 @item_count; res script; u32 @first_vertex; u16 @vertex_count; -2; -32; res key; -4; u32 open_fail; -56
"""
DOOR = """
var name; res id; u32 flags; u32 @open_at; u16 @open_count; u16 @closed_count; u32 @closed_at; box open_bounds; box closed_bounds; u32 @open_cells_at;
u16 @open_cell_count; u16 @closed_cell_count; u32 @closed_cells_at; u16 hit_points; u16 armor_class; res open_sound; res close_sound; u32 cursor;
""" + TRAP_FIELDS + "res key; res script; u32 discovery; u32 lock_difficulty; point*2 open_points; u32 locked_text;"
LINKED_32 = DOOR + "var linked; u32 name_text; res dialog"
LINKED_24 = DOOR + "text24 linked; u32 name_text; res dialog; -8"
DOORS = {"bg": LINKED_32, "pst": LINKED_24, "iwd": LINKED_32, "iwd2": LINKED_24}
VARIABLE = "var name; -8; u32 value; -40"
AMBIENT = """
var name; point position; u16 radius; -2; u32 pitch_variance; u16 volume_variance; u16 volume; res*10 @sounds; u16 @sound_count; -2; u32 interval;
u32 interval_variance; u32 schedule; u32 flags; -64
"""
ANIMATION = """
var name; point position; u32 schedule; res image; u16 sequence; u16 frame; u32 flags; i16 height; u16 transparency; u16 start_range; u8 start_chance;
u8 skipped_cycles; res palette; u32 unknown
"""
TILE = "var name; res id; u32 flags; u32 open_at; u16 open_count; u16 closed_count; u32 closed_at; -48"
NOTE = "point position; u32 text; u16 location; u16 color; u32 id; -36"
NOTE_PST = "point32 position; text500 label; u32 read_only; u32*5 unknown"
TRAP = "res projectile; u32 @effects_at; u16 @effects_size; u16 kind; u32 ticks; point position; -2; u8 target; u8 owner"


def polygon(rnd, count):
    return [(rnd.randrange(1, 2000), rnd.randrange(1, 2000)) for _ in range(count)]


def named(record, field, count):
    """The first names of a list with place for 10."""
    names = [record.values[f"{field}.{i}"] for i in range(count)]
    record.set(field, names + [""] * (10 - count))
    return [f"{field}.{i} {name}" for i, name in enumerate(names)]


def area(version, path):
    rnd = random.Random("are" + version)
    big = version == "iwd2"
    # the map of the demo game, whose creatures and pictures the C++ code needs
    head = Record(rnd, AREAS[version], signature=b"AREAV9.1" if big else b"AREAV1.0", wed="AR0100", flags=1, kind=0x21, script="", dreams=["dreamA", "dreamB"])
    if big:
        head.set("difficulty", 0x0B0A)
    songs = Record(rnd, SONGS, reverb=3)
    rest = Record(rnd, REST)
    rest.set("rest.creature_count", 7)
    lines = head.lines() + songs.lines() + rest.lines()

    vertices = []

    def place(record, field, points):
        """Appends the points to the vertices, and sets where they are and how many."""
        at, count = field
        record.set(at, len(vertices))
        record.set(count, len(points))
        vertices.extend(points)

    def points_of(at, points):
        return [f"{at}.{i} {x},{y}" for i, (x, y) in enumerate(points)]

    # one creature inside of the file, and one of the folder cre
    inside, inside_lines = creature("actor" + version, "bg2" if version == "bg" else version)
    actor_layout = ACTOR + ("res area_script; -120" if big else "var alternate_name; -96")
    actors = [
        Record(rnd, actor_layout, flags=0, orientation=4, position=(410, 420), destination=(430, 440)),
        Record(rnd, actor_layout, flags=1, orientation=12, position=(510, 520), destination=(530, 540), creature_name="BG2" if version == "bg" else version.upper()),
    ]
    actor_lines = actors[0].lines("actors.0.") + ["actors.0.creature." + line for line in inside_lines] + actors[1].lines("actors.1.")

    regions = [Record(rnd, REGIONS[version], kind=kind) for kind in (1, 2)]
    containers = [Record(rnd, CONTAINER, kind=kind) for kind in (2, 4)]
    items = [Record(rnd, CARRIED_ITEM) for _ in range(3)]
    containers[0].set("item_count", 2)
    containers[1].set("item_count", 1)
    containers[1].set("first_item", 2)
    doors = [Record(rnd, DOORS[version], id=name, flags=flags) for name, flags in (("DOOR0001", 0x4A3), ("doorB", 0x7C2))]

    container_lines, door_lines, region_lines = [], [], []
    for i, record in enumerate(containers):
        points = polygon(rnd, 4 - 4 * i)
        place(record, ("first_vertex", "vertex_count"), points)
        container_lines += record.lines(f"containers.{i}.") + points_of(f"containers.{i}.outline", points)
        container_lines += listed(f"containers.{i}.items", items[:2]) if i == 0 else listed(f"containers.{i}.items", items[2:])
    for i, record in enumerate(doors):
        door_lines += record.lines(f"doors.{i}.")
        for field, count in (("open", 4), ("closed", 3), ("open_cell", 2), ("closed_cell", 1)):
            points = polygon(rnd, count)
            at = field + "_at" if "cell" not in field else field + "s_at"
            place(record, (at, field + "_count"), points)
            door_lines += points_of(f"doors.{i}.{field}" + ("s" if "cell" in field else "_outline"), points)
    for i, record in enumerate(regions):
        # C++ wants the corner of the bounds as the only point
        points = polygon(rnd, 5) if i == 0 else [record.values["bounds"][:2]]
        place(record, ("first_vertex", "vertex_count"), points)
        region_lines += record.lines(f"regions.{i}.") + points_of(f"regions.{i}.outline", points)

    spawns = [Record(rnd, SPAWN, method=1) for _ in range(2)]
    spawn_lines = []
    for i, record in enumerate(spawns):
        names = named(record, "creatures", 3 + i)
        record.set("creature_count", 3 + i)
        spawn_lines += record.lines(f"spawns.{i}.") + [f"spawns.{i}.{line}" for line in names]
    ambients = [Record(rnd, AMBIENT, flags=1, interval=17 + i, interval_variance=5 + i) for i in range(2)]
    ambient_lines = []
    for i, record in enumerate(ambients):
        names = named(record, "sounds", 2 + i)
        record.set("sound_count", 2 + i)
        ambient_lines += record.lines(f"ambients.{i}.") + [f"ambients.{i}.{line}" for line in names]
    entrances = [Record(rnd, ENTRANCE) for _ in range(2)]
    variables = [Record(rnd, VARIABLE) for _ in range(2)]
    animations = [Record(rnd, ANIMATION, flags=flags, height=height) for flags, height in ((0x1, 5), (0x21, -7))]
    tiles = [Record(rnd, TILE) for _ in range(2)]
    if version == "pst":
        notes = [Record(rnd, NOTE_PST, label=text, read_only=i) for i, text in enumerate(("first note", "second note"))]
    else:
        notes = [Record(rnd, NOTE, location=1, color=color) for color in (3, 6)]
    traps = [Record(rnd, TRAP, owner=owner, kind=kind) for owner, kind in ((0, 4), (3, 9))]
    trap_effects = [[effect_v2(rnd, is_variable=0, opcode=opcode) for opcode in (12, 25)] for _ in traps]
    explored = bytes(rnd.randrange(256) for _ in range(EXPLORED))

    # the first four sections are always there, and without counts
    size = head.size()
    head.set("songs_at", size)
    head.set("rest_at", size + songs.size())
    head.set("explored_at", size + songs.size() + rest.size())
    head.set("explored_size", EXPLORED)
    data = songs.pack() + rest.pack() + explored
    for i, (record, content) in enumerate(zip(traps, trap_effects)):
        record.set("effects_at", size + len(data))
        record.set("effects_size", 264 * len(content))
        data += b"".join(r.pack() for r in content)
    actors[0].set("creature_at", size + len(data))
    actors[0].set("creature_size", len(inside))
    data += inside
    corners = b"".join(struct.pack("<2h", *p) for p in vertices)
    head.set("vertex_count", len(vertices))
    for content, at, count in (
        (traps, "traps_at", "trap_count"), (animations, "animations_at", "animation_count"), (ambients, "ambients_at", "ambient_count"),
        (actors, "actors_at", "actor_count"), (corners, "vertices_at", None), (doors, "doors_at", "door_count"), (regions, "regions_at", "region_count"),
        (items, "items_at", "item_count"), (spawns, "spawns_at", "spawn_count"), (containers, "containers_at", "container_count"),
        (variables, "variables_at", "variable_count"), (entrances, "entrances_at", "entrance_count"), (tiles, "tiles_at", "tile_count"),
        (notes, "notes_at", "note_count"),
    ):
        head.set(at, size + len(data))
        if count:
            head.set(count, len(content))
        data += content if isinstance(content, bytes) else b"".join(r.pack() for r in content)
    lines += actor_lines + region_lines + spawn_lines + listed("entrances", entrances) + container_lines + door_lines + ambient_lines
    lines += listed("variables", variables) + listed("animations", animations) + listed("tiles", tiles)
    lines += listed("notes", notes) + listed("traps", [(t, [("effects", e)]) for t, e in zip(traps, trap_effects)]) + [f"explored {explored.hex()}"]
    write(path, head.pack() + data, lines)


# the size of the map in the demo game
EXPLORED = 236


def areas():
    for version in AREAS:
        area(version, f"are/{version}.are")


# --- WED

WED = "bytes8 @signature; u32 @overlay_count; u32 @door_count; u32 @overlays_at; u32 @walls_at; u32 @doors_at; u32 @door_tiles_at"
WALLS = "u32 @polygon_count; u32 @polygons_at; u32 @vertices_at; u32 @groups_at; u32 @indexes_at"
OVERLAY = "u16 width; u16 height; res tileset; u16 unique_tiles; u16 movement; u32 @tiles_at; u32 @indexes_at"
WED_TILE = "u16 @first; u16 @count; u16 secondary; u8 overlays; u8 speed; -2"
WED_DOOR = "res name; u16 closed; u16 @first_tile; u16 @tile_count; u16 @open_count; u16 @closed_count; u32 @open_at; u32 @closed_at"
POLYGON = "u32 @first; u32 @count; u8 flags; u8 height; u16 @x; u16 @right; u16 @y; u16 @bottom"


def wed():
    rnd = random.Random("wed")
    head = Record(rnd, WED, signature=b"WED V1.3")
    walls = Record(rnd, WALLS)
    sizes = ((11, 2), (2, 1))
    overlays = [Record(rnd, OVERLAY, width=w, height=h, tileset=name) for (w, h), name in zip(sizes, ("AR0100", "AR0110"))]
    lines, tables = [], []
    for i, (record, (w, h)) in enumerate(zip(overlays, sizes)):
        tiles, indexes = [], []
        lines += record.lines(f"overlays.{i}.")
        for n in range(w * h):
            count = 3 if n == 1 else 1
            tile = Record(rnd, WED_TILE, first=len(indexes), count=count, secondary=40 + n if n in (1, 2) else 0xFFFF, overlays=2 if n == 3 else 0, speed=9 * (n == 1))
            own = [rnd.randrange(200) for _ in range(count)]
            indexes += own
            tiles.append(tile)
            lines += tile.lines(f"overlays.{i}.tiles.{n}.") + [f"overlays.{i}.tiles.{n}.indexes.{k} {v}" for k, v in enumerate(own)]
        tables.append((b"".join(t.pack() for t in tiles), struct.pack(f"<{len(indexes)}H", *indexes)))

    # flags: 1 base line, 2 dither, 4 hover, the last two are of the door
    shapes = [(0x01, 4), (0x04, 6), (0x00, 2), (0x00, 3), (0x02, 5), (0x08, 4), (0x05, 5), (0x01, 3)]
    polygons, corners, polygon_lines = [], [], []
    for i, (flags, count) in enumerate(shapes):
        points = polygon(rnd, count)
        x, y, w, h = 100 + i, 200 + i, 50 + i, 0 if i == 3 else 60 + i
        polygons.append(Record(rnd, POLYGON, first=len(corners), count=count, flags=flags, x=x, right=x + w, y=y, bottom=y + h))
        corners += points
        polygon_lines += polygons[-1].lines(f"wall_polygons.{i}.") + [f"wall_polygons.{i}.bounds {x},{y} {w}x{h}"]
        polygon_lines += [f"wall_polygons.{i}.vertices.{k} {px},{py}" for k, (px, py) in enumerate(points)]
    doors = [Record(rnd, WED_DOOR, name="WedDoorA", closed=1), Record(rnd, WED_DOOR, name="WedDoorB", closed=0)]
    door_tiles = [3, 5, 7]
    doors[0].set("tile_count", 2)
    doors[1].set("first_tile", 2)
    doors[1].set("tile_count", 1)
    groups = [[0, 1, 2], [1, 3, 5]]
    group_table = struct.pack("<4H", 0, 3, 3, 3)
    indexes = struct.pack("<6H", *groups[0], *groups[1])

    size = head.size()
    head.set("overlay_count", 2)
    head.set("door_count", 2)
    head.set("overlays_at", size)
    head.set("walls_at", size + 48)
    head.set("doors_at", size + 48 + walls.size())
    at = size + 48 + walls.size() + 52
    for record, (tiles, table) in zip(overlays, tables):
        record.set("tiles_at", at)
        record.set("indexes_at", at + len(tiles))
        at += len(tiles) + len(table)
    head.set("door_tiles_at", at)
    at += 6
    walls.set("polygon_count", 6)
    walls.set("polygons_at", at)
    # two polygons for each state of the first door, and none for the second
    doors[0].set("open_count", 1)
    doors[0].set("closed_count", 1)
    doors[0].set("open_at", at + 6 * 18)
    doors[0].set("closed_at", at + 7 * 18)
    doors[1].set("open_at", at + 6 * 18)
    doors[1].set("closed_at", at + 6 * 18)
    at += 8 * 18
    walls.set("groups_at", at)
    walls.set("indexes_at", at + 8)
    walls.set("vertices_at", at + 20)
    data = b"".join(r.pack() for r in [*overlays, walls, *doors]) + b"".join(a + b for a, b in tables) + struct.pack("<3H", *door_tiles)
    data += b"".join(p.pack() for p in polygons) + group_table + indexes + b"".join(struct.pack("<2h", *p) for p in corners)
    door_lines = doors[0].lines("doors.0.") + ["doors.0.tiles.0 3", "doors.0.tiles.1 5", "doors.0.open_polygons.0 6", "doors.0.closed_polygons.0 7"]
    door_lines += doors[1].lines("doors.1.") + ["doors.1.tiles.0 7"]
    group_lines = [f"wall_groups.{g}.{i} {v}" for g, group in enumerate(groups) for i, v in enumerate(group)]
    write("wed/walls.wed", head.pack() + data, lines + door_lines + polygon_lines + group_lines)


# --- GAM

GAME_1 = "bytes8 @signature; u32 time; u16 formation;"
GAME_2 = """
u32 gold; u16 viewed_by; u16 weather; u32 @party_at; u32 @party_count; -8; u32 @others_at; u32 @other_count; u32 @variables_at; u32 @variable_count;
res world_map_area; u32 current_link; u32 @journal_count; u32 @journal_at;
"""
GAME_3 = """
u32 reputation; res master_area; u32 control_status; u32 expansion; u32 @familiars_at; u32 {0}; u32 @location_count; u32 real_time; u32 @plane_at;
u32 @plane_count;
"""
EE = "u32 zoom; res encounter_area; res current_world_map; res current_campaign; u32 familiar_owner; text20 encounter_entry"
GAME = GAME_1 + "u16*5 formations;" + GAME_2 + GAME_3.format("@locations_at")
GAMES = {
    "bg1": GAME + "-52", "bg2": GAME + "-52", "tob": GAME + "-52", "iwd": GAME + "-52", "ee": GAME + EE,
    "iwd2": GAME_1 + "u16*5 formations;" + GAME_2 + GAME_3.format("hard_mode") + "-52",
    "pst": GAME_1 + "-10;" + GAME_2 + "u32 @maze_at; u32 reputation; res other_area; u32 @kill_vars_at; u32 @kill_var_count; u32 @beasts_at; res master_area; -64",
}
GAME_SIGNATURES = {
    "bg1": b"GAMEV1.1", "bg2": b"GAMEV2.0", "tob": b"GAMEV2.1", "iwd": b"GAMEV1.1", "ee": b"GAMEV2.0", "iwd2": b"GAMEV2.2", "pst": b"GAMEV1.1",
}
GAME_CREATURES = {"bg1": "bg1", "bg2": "bg2", "tob": "bg2", "iwd": "iwd", "ee": "bg2", "iwd2": "iwd2", "pst": "pst"}
MEMBER_1 = """
u16 selected; u16 party_order; u32 @creature_at; u32 @creature_size; res creature_name; u32 orientation; res area; point position; point view_position;
u16 modal_state; i16 happiness; u32*24 interactions;
"""
MEMBER_2 = """
var name; u32 talk_count; u32 best_killed_name; u32 best_killed_xp; u32 away_time; u32 join_date; u32 unknown; u32 chapter_kill_xp; u32 chapter_kills;
u32 total_kill_xp; u32 total_kills; res*4 favourite_spells; u16*4 favourite_spell_counts; res*4 favourite_weapons; u16*4 favourite_weapon_counts;
res sound_set;
"""
MEMBER = MEMBER_1 + QUICK.format(3) + ";" + MEMBER_2
QUICK_IWD2 = "".join(f"u16 quick.{field}.{i}; u16 quick.{field}.{i + 4};" for field in ("weapons", "weapon_abilities") for i in range(4)) + """
res*9 quick.spells; u8*9 quick.spell_kinds; -1; u16*3 quick.items; u16*3 quick.item_abilities; res*9 quick.innates; res*9 quick.songs; u32*9 quick.buttons;
"""
MEMBERS = {
    "bg1": MEMBER, "bg2": MEMBER, "tob": MEMBER, "ee": MEMBER, "iwd": MEMBER + "var sound_folder",
    "iwd2": MEMBER_1 + QUICK_IWD2 + MEMBER_2 + "var sound_folder; u32*16 extra_settings; -130",
    "pst": MEMBER_1 + QUICK.format(5) + ";" + MEMBER_2,
}
MEMBER_SIZES = {"bg1": 0x160, "bg2": 0x160, "tob": 0x160, "ee": 0x160, "iwd": 0x180, "iwd2": 0x340, "pst": 0x168}
JOURNAL = "u32 text; u32 time; u8 chapter; u8 unknown; u8 section; u8 group"
LOCATION = "res area; point position"
ROOM = "u32 override; u32 valid; u32 accessible; u32 trapped; u32 trap_kind; u16 walls; u32 visited"
MAZE = "u32 maze.width; u32 maze.height; point32*4 maze.places; u32 maze.trap_count; u32 maze.initialized; u32*2 maze.unknown"


def game(version):
    rnd = random.Random("gam" + version)
    head = Record(rnd, GAMES[version], signature=GAME_SIGNATURES[version], viewed_by=1)
    if version == "iwd2":
        head.set("hard_mode", 1)
    size = head.size()
    people = [Record(rnd, MEMBERS[version], selected=i % 2, party_order=order, orientation=2 + i, modal_state=0) for i, order in enumerate((0, 1, 0))]
    for i, record in enumerate(people):
        assert record.size() == MEMBER_SIZES[version], (version, record.size())
        record.set("quick.weapons", [35 + n for n in range(8 if version == "iwd2" else 4)])
        if version == "iwd2":
            quick_iwd2(record)
    # the name of a creature in the folder cre
    people[2].set("creature_name", "BG2" if version in ("tob", "ee") else version.upper())
    data = b""
    people_lines = []
    party = 2 * MEMBER_SIZES[version]
    content = []
    for i in range(2):
        inside, lines = creature(f"{version}member{i}", GAME_CREATURES[version])
        people[i].set("creature_at", size + party + sum(map(len, content)))
        people[i].set("creature_size", len(inside))
        content.append(inside)
        people_lines += people[i].lines(f"party.{i}.") + [f"party.{i}.creature.{line}" for line in lines]
    people_lines += people[2].lines("others.0.")
    head.set("party_at", size)
    head.set("party_count", 2)
    data = people[0].pack() + people[1].pack() + b"".join(content)

    def add(at, count, records):
        nonlocal data
        head.set(at, size + len(data))
        if count:
            head.set(count, len(records))
        data += b"".join(r.pack() for r in records)

    add("others_at", "other_count", people[2:])
    lines = head.lines() + people_lines
    if version == "pst":
        rooms = [Record(rnd, ROOM) for _ in range(64)]
        maze = Record(rnd, MAZE)
        add("maze_at", None, rooms + [maze])
        lines += listed("maze.rooms", rooms) + maze.lines()
    variables = [Record(rnd, VARIABLE) for _ in range(3)]
    add("variables_at", "variable_count", variables)
    lines += listed("variables", variables)
    if version == "pst":
        kills = [Record(rnd, VARIABLE) for _ in range(2)]
        add("kill_vars_at", "kill_var_count", kills)
        lines += listed("kill_vars", kills)
    journal = [Record(rnd, JOURNAL) for _ in range(2)]
    add("journal_at", "journal_count", journal)
    lines += listed("journal", journal)
    if version == "pst":
        beasts = Record(rnd, "bytes260 beasts")
        add("beasts_at", None, [beasts])
        lines += beasts.lines()
    else:
        familiars = Record(rnd, "res*9 familiars; -4; -324")
        add("familiars_at", None, [familiars])
        lines += familiars.lines()
    if version in ("bg2", "tob", "ee"):
        for at, count, name in (("locations_at", "location_count", "locations"), ("plane_at", "plane_count", "plane_locations")):
            places = [Record(rnd, LOCATION) for _ in range(2)]
            add(at, count, places)
            lines += listed(name, places)
    if version == "iwd2":
        data += bytes(4)
    write(f"gam/{version}.gam", head.pack() + data, lines)


def games():
    for version in GAMES:
        game(version)


# --- WMP

WORLD_MAP = """
res background; u32 width; u32 height; u32 number; u32 name; u32 unknown1; u32 unknown2; u32 @area_count; u32 @areas_at; u32 @links_at; u32 @link_count;
res icons; u32 flags; bytes124 unknown3
"""
MAP_AREA = """
res name; res area; var script_name; u32 status; u32 icon; point32 position; u32 caption; u32 tooltip; res load_screen; u32 first_link.0; u32 link_count.0;
u32 first_link.1; u32 link_count.1; u32 first_link.2; u32 link_count.2; u32 first_link.3; u32 link_count.3; -128
"""
MAP_LINK = "u32 area; var entrance; u32 distance; u32 directions; res*5 encounters; u32 encounter_chance; -128"


def world_maps():
    rnd = random.Random("wmp")
    maps = [Record(rnd, WORLD_MAP, background=name, icons="MAPICON0") for name in ("AR0100", "AR0110")]
    areas = [[Record(rnd, MAP_AREA, status=status, icon=icon) for icon, status in enumerate((1, 6, 15)[: 3 - i])] for i in range(2)]
    links = [[Record(rnd, MAP_LINK, area=n) for n in range(2 - i)] for i in range(2)]
    at = 16 + 2 * 184
    link_at = at + 5 * 240
    lines = []
    for i, record in enumerate(maps):
        for n, entry in enumerate(areas[i]):
            entry.set("first_link", [0, 1, 0, 0])
            entry.set("link_count", [1, 0, 0, n % 2])
        record.set("area_count", len(areas[i]))
        record.set("areas_at", at)
        record.set("links_at", link_at)
        record.set("link_count", len(links[i]))
        at += 240 * len(areas[i])
        link_at += 216 * len(links[i])
        lines += record.lines(f"maps.{i}.")
        lines += listed(f"maps.{i}.areas", areas[i]) + listed(f"maps.{i}.links", links[i])
    records = maps + areas[0] + areas[1] + links[0] + links[1]
    write("wmp/two.wmp", b"WMAPV1.0" + struct.pack("<2I", 2, 16) + b"".join(r.pack() for r in records), lines)


# --- STO

STORE = """
bytes8 @signature; u32 kind; u32 name; u32 flags; u32 sell_markup; u32 buy_markup; u32 depreciation; u16 steal_chance; {0}; bytes8 unknown1;
u32 @categories_at; u32 @category_count; u32 @items_at; u32 @item_count; u32 lore; u32 id_price; res rumours_tavern; u32 @drinks_at; u32 @drink_count;
res rumours_temple; u32 rooms; u32*4 room_prices; u32 @cures_at; u32 @cure_count; bytes36 unknown2
"""
STORES = {
    "v0": (b"STORV0.0", STORE.format("u16 capacity")), "v1": (b"STORV1.0", STORE.format("u16 capacity")), "v11": (b"STORV1.1", STORE.format("u16 capacity")),
    "v9": (b"STORV9.0", STORE.format("-2") + "; u32 capacity; bytes80 unknown3"),
}
STORE_ITEM = "res item.name; u16 item.expired; u16*3 item.usages; u32 item.flags; u32 stock; i32 supply"


def stores():
    for version, (signature, layout) in STORES.items():
        rnd = random.Random("sto" + version)
        head = Record(rnd, layout, signature=signature, kind=3, flags=0x4000)
        if version == "v9":
            head.set("capacity", 45)
        pst = version == "v11"
        item = STORE_ITEM + ("; i32 trigger; bytes56 unknown" if pst else "")
        # the supply: limited, endless, and for the version of GemRB the number of a trigger
        items = [Record(rnd, item, stock=stock, supply=supply) for stock, supply in ((0, 0), (5, 1), (6, -1), (7, 3))]
        if pst:
            for record, trigger in zip(items, (0, -1, 2, 4)):
                record.set("trigger", trigger)
        drinks = [Record(rnd, "res rumour; u32 name; u32 price; u32 strength") for _ in range(2)]
        cures = [Record(rnd, "res spell; u32 price") for _ in range(2)]
        categories = [Record(rnd, "u32 kind") for _ in range(3)]
        data = join(head, (drinks, "drinks_at", "drink_count"), (cures, "cures_at", "cure_count"), (categories, "categories_at", "category_count"), (items, "items_at", "item_count"))
        lines = head.lines() + listed("items", items) + listed("drinks", drinks) + listed("cures", cures)
        write(f"sto/{version}.sto", data, lines + [f"categories.{i} {c.values['kind']}" for i, c in enumerate(categories)])


# --- DLG

DIALOG = """
bytes8 @signature; u32 @state_count; u32 @states_at; u32 @transition_count; u32 @transitions_at; u32 @state_triggers_at; u32 @state_trigger_count;
u32 @transition_triggers_at; u32 @transition_trigger_count; u32 @actions_at; u32 @action_count
"""
STATE = "u32 text; u32 first_transition; u32 transition_count; u32 @trigger"
TRANSITION = "u32 flags; u32 text; u32 journal; u32 @trigger; u32 @action; res dialog; u32 state"


def dialogs():
    # has text 1, trigger 2, action 4, end 8, journal 16
    for name, extra in (("bg2", "; u32 flags"), ("plain", "")):
        rnd = random.Random("dlg" + name)
        head = Record(rnd, DIALOG + extra, signature=b"DLG V1.0")
        texts = {
            # the third is empty, so its state has no trigger
            "state_triggers": ['True()\r\nGlobal("a","GLOBAL",1)\r\n', 'Global("d","GLOBAL",4)', ""],
            "transition_triggers": ['Global("b","GLOBAL",2)\n', 'True()Global("e","GLOBAL",5)'],
            "actions": ['SetGlobal("c","GLOBAL",3)\nSetGlobal("f","GLOBAL",6)', 'SetGlobal("g","GLOBAL",7)'],
        }
        commands = {
            "state_triggers": [["True()", 'Global("a","GLOBAL",1)'], ['Global("d","GLOBAL",4)'], []],
            "transition_triggers": [['Global("b","GLOBAL",2)'], ["True()", 'Global("e","GLOBAL",5)']],
            "actions": [['SetGlobal("c","GLOBAL",3)', 'SetGlobal("f","GLOBAL",6)'], ['SetGlobal("g","GLOBAL",7)']],
        }
        # the order of the triggers is not that of the states
        states = [Record(rnd, STATE, first_transition=f, transition_count=n, trigger=t) for f, n, t in ((0, 2, 1), (2, 1, 2), (3, 2, 0))]
        transitions = [Record(rnd, TRANSITION, flags=flags, trigger=t, action=a, state=s) for flags, t, a, s in (
            (0x17, 0, 1, 2), (0x01, 7, 7, 1), (0x00, 9, 9, 0), (0x0B, 1, 9, 0), (0x14, 9, 0, 1),
        )]
        at = head.size() + 3 * 16 + 5 * 32
        head.set("state_count", 3)
        head.set("states_at", head.size())
        head.set("transition_count", 5)
        head.set("transitions_at", head.size() + 3 * 16)
        table, tail = b"", b""
        text_at = at + 8 * sum(map(len, texts.values()))
        for kind, entries in texts.items():
            head.set(f"{kind}_at", at + len(table))
            head.set({"state_triggers": "state_trigger_count", "transition_triggers": "transition_trigger_count", "actions": "action_count"}[kind], len(entries))
            for text in entries:
                table += struct.pack("<2I", text_at + len(tail), len(text))
                tail += text.encode()
        lines = head.lines()
        for i, state in enumerate(states):
            lines += state.lines(f"states.{i}.")
            lines += [f"states.{i}.trigger.{n} {c}" for n, c in enumerate(commands["state_triggers"][state.values["trigger"]])]
        for i, record in enumerate(transitions):
            flags = record.values["flags"]
            lines += record.lines(f"transitions.{i}.")
            if flags & 2:
                lines += [f"transitions.{i}.trigger.{n} {c}" for n, c in enumerate(commands["transition_triggers"][record.values["trigger"]])]
            if flags & 4:
                lines += [f"transitions.{i}.actions.{n} {c}" for n, c in enumerate(commands["actions"][record.values["action"]])]
        lines += [f"order.{i} {s}" for i, s in enumerate((2, 0, 1))]
        data = head.pack() + b"".join(r.pack() for r in states + transitions) + table + tail
        write(f"dlg/{name}.dlg", data, lines)


# --- CHU

WINDOW = "u16 id; -2; region frame; u16 has_background; u16 @control_count; res background; u16 @first_control; u16 flags"
CONTROL = "u32 id; region frame; u8 @kind; -1"
CONTROLS = {
    0: ("button", """res button.image; u8 button.cycle; u8 button.flags; u8 button.unpressed; u8 button.x1; u8 button.pressed; u8 button.x2; u8 button.selected;
        u8 button.y1; u8 button.disabled; u8 button.y2"""),
    1: ("progress", """res progress.background; res progress.bar; res progress.knob; u16 progress.steps; u16 progress.cycle; point progress.knob_position;
        point progress.cap_position"""),
    2: ("slider", """res slider.background; res slider.knob; u16 slider.cycle; u16 slider.frame; u16 slider.grabbed_frame; point slider.knob_position;
        u16 slider.step; u16 slider.step_count"""),
    3: ("edit", """res edit.background; res edit.focused; res edit.unfocused; res edit.cursor; u16 edit.cycle; u16 edit.frame; point edit.position; point edit.caret;
        res edit.font; -2; var edit.text; u16 edit.max_length"""),
    5: ("text_area", "res text_area.font; res text_area.initials_font; bytes4 text_area.color; bytes4 text_area.initials; bytes4 text_area.background; u16 text_area.scrollbar"),
    6: ("label", "u32 label.text; res label.font; bytes4 label.color; bytes4 label.background; u16 label.alignment"),
    7: ("scrollbar", "res scrollbar.image; u16 scrollbar.cycle; u16*6 scrollbar.frames; u16 scrollbar.text_area"),
    9: ("unknown", ""),
}


def windows():
    rnd = random.Random("chu")
    parts = {0: [0, 1, 2, 3], 1: [5, 6, 7, 9]}
    head_size = 8 + 12
    windows = [Record(rnd, WINDOW, control_count=len(kinds), first_control=4 * i, has_background=0) for i, kinds in parts.items()]
    table_at = head_size + 2 * 28
    at = table_at + 8 * 8
    table, data, lines = b"", b"", []
    for i, kinds in parts.items():
        lines += windows[i].lines(f"windows.{i}.")
        for n, kind in enumerate(kinds):
            name, layout = CONTROLS[kind]
            control = Record(rnd, CONTROL + ";" + layout, kind=kind)
            # names of the demo game, which the C++ code needs
            for key, value in {
                "button.image": "BTNSQR", "progress.background": "AR0110", "progress.bar": "AR0100", "progress.knob": "CAROT", "slider.background": "AR0110",
                "slider.knob": "CAROT", "edit.cursor": "CAROT", "edit.font": "NORMAL", "text_area.font": "NORMAL", "text_area.initials_font": "INITIALS", "label.font": "INFOFONT", "scrollbar.image": "SCRLBAR1", "scrollbar.text_area": 0xFFFF, "text_area.scrollbar": 0xFFFF,
                "slider.step_count": 10, "progress.steps": 4, "edit.frame": 0, "edit.cycle": 0, "slider.frame": 1, "slider.grabbed_frame": 0, "scrollbar.cycle": 0,
                "scrollbar.frames": [0, 1, 2, 3, 4, 5], "button.cycle": 0, "progress.cycle": 0,
            }.items():
                if key in control.values or f"{key}.0" in control.values:
                    control.set(key, value)
            control_bytes = control.pack()
            table += struct.pack("<2I", at + len(data), len(control_bytes))
            data += control_bytes
            prefix = f"windows.{i}.controls.{n}."
            own = control.lines(prefix)
            lines += own[:2] + [f"{prefix}kind {name if kind != 9 else 'unknown 9'}"] + own[2:]
    write("chu/all.chu", b"CHUIV1  " + struct.pack("<3I", 2, table_at, head_size) + b"".join(w.pack() for w in windows) + table + data, lines)


if __name__ == "__main__":
    effects()
    items_and_spells()
    projectiles()
    spell_lists()
    creatures()
    areas()
    wed()
    games()
    world_maps()
    stores()
    dialogs()
    windows()
