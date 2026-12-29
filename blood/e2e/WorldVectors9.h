// SPDX-FileCopyrightText: 2026 Contributors to the GemRB project <https://gemrb.org>
//
// SPDX-License-Identifier: GPL-2.0-or-later

// The vectors for the equipment in the world (T660 to T663) and stores (T609). WorldVectors.h includes this file.
//
// Each line is a case, "<inputs> = <results>". The engine has the seed 1 when a game starts; "seed" in a comment tells where it is set again. The actors are those of
// CreatureOf for iwd2 and pst and protagon.cre of the demo for the others. Items are those of tests/resources/world, RUBY and FIST of the demo, and the files that a
// section names. Effects are only recorded: "effects on" when equipment gives its effects, "effects off slot" when they go.
// The fists are FIST in all games, as GameData::GetFist keeps the answer of the first engine; the tables of the games name others.
//
// Things that an actor has are "<place>:<item>*<charges>/<charges>^<flags>" with a space between them. Without "*" there is one charge, those that are not named are 0. The flags (hexadecimal) are added to
// those of the file. Places: w<n> weapon n (iwd2: set n), s<n> the other hand (iwd2: of set n), q<n> quiver, a armor, h head, m magic weapon, i<n> quick item, r the first ring, b<n> pack.
// An item without a file is put there without charges and flags. All other slots are empty, but for the fists.
// "ItemLine" is NAME*charges/charges/charges:flags:expiry:weight:largest stack, "InventoryLine" the equipped number and header, the weight and slot=ItemLine.

#ifndef WORLD_VECTORS_9_H
#define WORLD_VECTORS_9_H

#include <sys/prctl.h>

OPEN(AttackStanceOf, &Actor::AttackStance, char Actor::*);
OPEN(AttackKinds, &Movable::AttackMovements, std::array<ieWord, 3> Movable::*);
OPEN(ReadTreasure, &Interface::ReadRandomItems, bool (Interface::*)());

using ByteChanges = std::vector<std::array<uint32_t, 3>>;

static std::string WorldItem(const std::string& name)
{
	return ReadAll(RepoPath("gemrb/tests/resources/world/" + name + ".itm"));
}

// A copy of an item with other values, { place in the file, value, size }
static std::string ItemWith(const std::string& name, const ByteChanges& changes)
{
	std::string bytes = WorldItem(name);
	for (const auto& change : changes) bytes = Patched(bytes, change[0], change[1], int(change[2]));
	return bytes;
}

// The same with another item in its place when it breaks
static std::string ReplacedBy(std::string bytes, const std::string& replacement)
{
	return bytes.replace(0x10, 8, Field(replacement, 8));
}

// The place of a value of an extended header in the file of an item
static uint32_t HeaderPlace(const std::string& name, int header, int field)
{
	return At(WorldItem(name), 0x64) + header * 0x38 + field;
}

static int SlotWith(int type)
{
	for (int slot = 0; slot < int(core->GetInventorySize()); ++slot) {
		if (core->QuerySlotType(slot) & type) return slot;
	}
	Fail(__LINE__);
	return 0;
}

static int SlotOf(const std::string& place)
{
	const bool sets = core->HasFeature(GFFlags::HAS_WEAPON_SETS);
	const int n = place.size() > 1 ? std::stoi(place.substr(1)) : 0;
	switch (place[0]) {
		case 'w':
			return Inventory::GetWeaponSlot() + (sets ? 2 * n : n);
		case 's':
			return sets ? Inventory::GetWeaponSlot() + 2 * n + 1 : SlotWith(SLOT_SHIELD);
		case 'q':
			return QuiverSlot() + n;
		case 'a':
			return Inventory::GetArmorSlot();
		case 'h':
			return Inventory::GetHeadSlot();
		case 'm':
			return Inventory::GetMagicSlot();
		case 'i':
			return Inventory::GetQuickSlot() + n;
		case 'r':
			return SlotWith(SLOT_RING);
		case 'b':
			return Inventory::GetInventorySlot() + n;
		default:
			Fail(__LINE__);
			return 0;
	}
}

// The number of the equipped weapon at a place, "-" for the fists
static int NumberOf(const std::string& place)
{
	if (place == "-") return IW_NO_EQUIPPED;
	return place[0] == 'w' ? std::stoi(place.substr(1)) : SlotOf(place) - Inventory::GetWeaponSlot();
}

struct Thing {
	std::string place;
	std::string name;
	int charges;
	int second;
	ieDword flags;
};

static std::vector<Thing> ThingsOf(const std::string& text)
{
	std::vector<Thing> things;
	std::istringstream words(text);
	for (std::string word; words >> word;) {
		if (word == "-") continue;
		const size_t colon = word.find(':');
		const size_t star = word.find('*');
		const size_t slash = word.find('/');
		const size_t flags = word.find('^');
		things.push_back({ word.substr(0, colon), word.substr(colon + 1, std::min(star, flags) - colon - 1),
				   star == std::string::npos ? 1 : std::stoi(word.substr(star + 1)), slash == std::string::npos ? 0 : std::stoi(word.substr(slash + 1)), flags == std::string::npos ? 0 : ieDword(std::stoul(word.substr(flags + 1), nullptr, 16)) });
	}
	return things;
}

// Gives an actor these things and nothing else. Nothing is equipped yet.
static void Wear(Actor* who, const std::string& text)
{
	Inventory& inventory = who->inventory;
	inventory.SetEquipped(IW_NO_EQUIPPED, 0);
	for (auto& slot : inventory.*Get(SlotsOf())) slot = nullptr;
	who->SetupFist();
	for (const Thing& thing : ThingsOf(text)) {
		const int slot = SlotOf(thing.place);
		if (slot < 0) Fail(__LINE__);
		if (!gamedata->GetItem(ResRef(thing.name), true)) {
			inventory.SetSlotItem(ItemOf(thing.name.c_str()), slot);
			continue;
		}
		inventory.SetSlotItemRes(ResRef(thing.name), slot, thing.charges);
		CREItem* item = inventory.GetSlotItem(slot);
		// making an item can change the charges, for example fill up those that are 0
		item->Usages = { ieWord(thing.charges), ieWord(thing.second), 0 };
		item->Flags |= thing.flags;
	}
}

static void WearAndHold(Actor* who, const std::string& text, const std::string& weapon, int header = 0)
{
	Wear(who, text);
	who->inventory.SetEquippedSlot(ieWordSigned(NumberOf(weapon)), ieWord(header));
}

// The letters of weapon, other hand and helmet; the types of the weapon and the ranged weapon, stance of attack, chances of the kinds of attack
static std::string FigureLine(const Actor* who)
{
	const auto letters = [](const AnimRef& ref) {
		const std::string text = Text(ref);
		return text.empty() ? std::string("-") : text;
	};
	const CharAnimations* anims = who->GetAnims();
	const auto& kinds = who->*Get(AttackKinds());
	return fmt::format("figure {} {} {} types {} {} attack {} {}/{}/{}", letters(who->WeaponRef), letters(who->ShieldRef), letters(who->HelmetRef), anims ? int(anims->WeaponType) : -1, anims ? int(anims->RangedType) : -1,
			   int(who->*Get(AttackStanceOf())), kinds[0], kinds[1], kinds[2]);
}

// Slot/header of the eight quick weapons
static std::string QuickLine(const Actor* who)
{
	if (!who->PCStats) return "quick -";
	std::string text = "quick";
	for (int i = 0; i < MAX_QUICKWEAPONSLOT; ++i) text += fmt::format(" {}/{}", who->PCStats->QuickWeaponSlots[i], who->PCStats->QuickWeaponHeaders[i]);
	return text;
}

// ---- T660: random treasure ----

// RUBY in the place of the gold of a game, and an item that is not more than a placeholder: neither names nor type nor header. WNAMED has a name, WTYPED a type.
static Files TreasureItems()
{
	const std::string gold = ReadAll(RepoPath("demo/override/ruby.itm"));
	const ByteChanges nothing { { 0x08, 0xffffffff, 4 }, { 0x0c, 0xffffffff, 4 }, { 0x1c, 0, 2 }, { 0x68, 0, 2 } };
	const std::string empty = ItemWith("wring", nothing);
	return { { "misc07.itm", gold }, { "copper.itm", gold }, { "wempty.itm", empty }, { "wnamed.itm", Patched(empty, 0x0c, 7) }, { "wtyped.itm", Patched(empty, 0x1c, 10, 2) } };
}

// The own tables. A cell has at most 8 letters, so WSCROLL*10 is WSCROLL* and keeps the charges. The rows of those with a prefix are named by it: the first one of RNDTREAS is RNDTRE01. RNDEQUIP has the odds of two dice, as its first column is "2".
static const char* const treasureTable = "*\n 1 2 3\n1 RUBY WSWORD WSCROLL*10\n2 25 1000 0\n3 NOFILE NOFILE WSWORD\n4 RNDMAG01 RNDMAG01 RNDMAG02\n5 RNDTRE05 RNDTRE05 RNDTRE05\n6 NO_DROP * no_drop\n7 WDART*20 1*10 4*5\n8 WEMPTY WNAMED WTYPED\n";
static const char* const equipTable = "*\n 2 3 4 5 6\n1 WRING WBOOTS WHELM WSHIELD WARMOR\n2 WRING WBOOTS WHELM WSHIELD\n";
static const char* const magicTable = "*\n 1\n1 RNDSCR01\n2 WWAND\n";
static const char* const scrollTable = "*\n 1 2\n1 WDART*5 RUBY*2\n";
static const char* const namedTable = "*\n 1 2\nRT_ONE_L UP UP\nRT_ONE_M WSWORD UP\nRT_ONE_R WSHIELD WHELM\nRT_TWO_V UP RUBY\nRT_SIX_X UP WDART*3\nRT_SEV_L UP2 RUBY\nRUP UP RUBY\nCHAIN RT_ONE_R RT_ONE_R\nMONEY 7 70\n";
static const char* const furyTable = "*\n 1\nRT_ONE_L WQUEST\n";

// An item of a file, as each file has them
static std::string FileItem(const std::string& name, int expired, const std::array<int, 3>& charges, ieDword flags)
{
	return Field(name, 8) + Number(expired, 2) + Number(charges[0], 2) + Number(charges[1], 2) + Number(charges[2], 2) + Number(flags);
}

// The tables above as files: RNDEQUIP, RNDMAGIC, RNDSCROL, RNDTREAS and RNDWEP (the one of equipment) for bg1 and bg2, RNDTRES for how and iwd, RT_NORM and RT_FURY for iwd2; pst has the table that comes with it. RNDTRES and RT_NORM are the table with the own names.
// "game name charges/charges/charges expired flags": six items in a row are read (Interface::ReadItem) with the seed 1 at the hour 5, "-" if there is no item: ItemLine, draws. Of the items in the table of pst only COPEAR, SILEAR, STILETTO, AGOODY and BOLT01 have files, copies of WRING.
// In iwd2 "fury" follows, where the tables are read again with Nightmare Mode 1.
static void Treasure(Section& s)
{
	const std::vector<std::string> prefixed { "RNDTRE01", "RNDTRE02", "RNDTRE03", "RNDTRE04", "RNDTRE05", "RNDTRE06", "RNDTRE07", "RNDTRE08", "RNDTRE09", "RNDEQU01", "RNDEQU02", "RNDMAG01", "rndscr01", "RNDWEP01" };
	const std::vector<std::string> named { "RT_ONE_L", "RT_ONE_M", "RT_ONE_R", "RT_TWO_V", "RT_SIX_X", "RT_SEV_L", "RUP", "CHAIN", "MONEY" };
	const std::vector<std::string> shipped { "RNDTRE01", "RNDTRE04", "RNDTRE05", "RNDTRE06", "RNDTRE07" };
	for (const char* game : { "bg1", "bg2", "how", "iwd", "iwd2", "pst" }) {
		const std::string name = game;
		Files files = TreasureItems();
		std::vector<std::string> rows = named;
		if (name == "bg1" || name == "bg2") {
			rows = prefixed;
			files["rndequip.2da"] = files["rndwep.2da"] = Table(equipTable);
			files["rndmagic.2da"] = Table(magicTable);
			files["rndscrol.2da"] = Table(scrollTable);
			files["rndtreas.2da"] = Table(treasureTable);
		} else if (name == "how" || name == "iwd") {
			files["rndtres.2da"] = Table(namedTable);
		} else if (name == "iwd2") {
			files["rt_norm.2da"] = Table(namedTable);
			files["rt_fury.2da"] = Table(furyTable);
		} else {
			rows = shipped;
			for (const char* one : { "copear", "silear", "stiletto", "agoody", "bolt01" }) files[std::string(one) + ".itm"] = WorldItem("wring");
		}
		InGame(game, files, [&](Map*) {
			core->GetGame()->GameTime = 5 * core->Time.hour_size;
			const auto read = [&](const std::string& title, const std::string& item, int expired, const std::array<int, 3>& charges, ieDword flags) {
				Seed(1);
				std::string text;
				for (int i = 0; i < 6; ++i) {
					const auto stream = Memory(FileItem(item, expired, charges, flags));
					const std::unique_ptr<CREItem> made(core->ReadItem(stream.get()));
					text += " " + ItemLine(made.get());
				}
				s.Line("{} {} {}/{}/{} {} {:x} ={} draws {}", title, item, charges[0], charges[1], charges[2], expired, flags, text, Draws());
			};
			for (const auto& row : rows) read(name, row, 0, { 3, 0, 0 }, 0);
			for (const char* one : { "NOFILE", "WEMPTY", "WNAMED", "WTYPED", "WWAND" }) read(name, one, 0, { 3, 0, 0 }, 1);
			// the gold with a second charge, as money of the row of a table has none
			const std::string gold = name == "pst" ? "COPPER" : "MISC07";
			read(name, gold, 0, { 100, 0, 0 }, 0);
			read(name, gold, 0, { 100, 50, 7 }, 0);
			read(name, "WWAND", 2, { 9, 50, 1 }, 8);
			read(name, "WWAND", 255, { 0, 0, 0 }, 0);
			read(name, "WWAND", 300, { 0, 0, 0 }, 0);
			if (name != "iwd2") return;
			core->GetDictionary().Set("Nightmare Mode", 1);
			(core->*Get(ReadTreasure()))();
			for (const char* one : { "RT_ONE_L", "RT_ONE_M" }) read("iwd2 fury", one, 0, { 3, 0, 0 }, 0);
		});
	}
}

// ---- T660: the equipped weapon in the file of a creature ----

// <game>.cre of the tests without effects and only with these things, which have one charge and the flags 1. The number and header of the equipped weapon as they are in the file.
static std::string CreatureWith(const std::string& game, const std::string& things, int number, int header)
{
	std::string bytes = ReadAll(RepoPath(formats + "cre/" + game + ".cre"));
	// where the file has the places of the slots and the items, the number of items and that of effects, and how many slots
	struct Layout {
		size_t slots;
		size_t items;
		size_t effects;
		int count;
	};
	const Layout layout = game == "iwd2" ? Layout { 0x612, 0x616, 0x622, 50 } : game == "pst" ? Layout { 0x35c, 0x360, 0x36c, 46 } : Layout { 0x2b8, 0x2bc, 0x2c8, 38 };
	const size_t slots = At(bytes, layout.slots);
	for (int i = 0; i < layout.count; ++i) bytes = Patched(bytes, slots + 2 * i, 0xffff, 2);
	const std::vector<Thing> all = ThingsOf(things);
	bytes = Patched(Patched(Patched(bytes, layout.items, uint32_t(bytes.size())), layout.items + 4, uint32_t(all.size())), layout.effects, 0);
	for (size_t n = 0; n < all.size(); ++n) {
		bytes += FileItem(all[n].name, 0, { 1, 0, 0 }, 1);
		for (int i = 0; i < layout.count; ++i) {
			if (int(core->QuerySlot(i + 1)) == SlotOf(all[n].place)) bytes = Patched(bytes, slots + 2 * i, uint32_t(n), 2);
		}
	}
	bytes = Patched(bytes, slots + 2 * layout.count, uint32_t(number) & 0xffff, 2);
	return Patched(bytes, slots + 2 * layout.count + 2, uint32_t(header), 2);
}

// CreatureWith, loaded and not in an area. "game number/header things": InventoryLine, draws, events. With -1 the best weapon is taken. In iwd2 the numbers 1 to 6 are halved. The fists come last.
// NOFILE has no file, and stays as the games here have no table of treasure but pst, where it goes.
static void EquippedInFiles(Section& s)
{
	const std::string weapons = "w0:wdagger w1:wsword w2:wtwohan";
	const std::vector<std::string> best { weapons, "-", "b0:wsword", "w1:wdagger", "w0:wbow w1:wdagger q0:warrow", "w0:wbow q0:warrow", "w0:wdart", "w0:wcursed w1:wtwohan", "w1:wcursed w0:wsword", "w0:wtwohan w1:wsword", "w0:NOFILE w1:wdagger", "m:wsword w0:wdagger", "a:warmor w3:wsword" };
	for (const char* game : { "bg2", "iwd2", "pst" }) {
		InGame(game, {}, [&](Map*) {
			const auto line = [&](int number, int header, const std::string& things) {
				Events();
				Seed(1);
				const Actor* who = LoadActor(CreatureWith(game, things, number, header));
				s.Line("{} {}/{} {} = {} draws {}{}", game, number, header, things, InventoryLine(who->inventory), Draws(), Events());
			};
			for (const int number : { 0, 1, 2, 3, 4, 5, 6, 7, 1000, -2, -24, 500, 32767, -32768 }) line(number, 0, weapons);
			line(0, 1, weapons);
			line(0, 9, weapons);
			for (const auto& things : best) line(-1, 0, things);
			line(-1, 1, weapons);
		});
	}
}

// ---- T660: the first area ----

// The copies of items for the first area. WBOWS is a bow for WARROW, as WBOW has no kind of ammunition and gets that of bolts. WHELMS is WHELM without the flag for critical hits. WLIGHT is WARMOR with the letters 2A in place of 4A.
static Files WornItems()
{
	const auto letters = [](std::string bytes, const char* text) { return bytes.replace(0x22, 2, text); };
	return {
		{ "wbows.itm", ItemWith("wbow", { { HeaderPlace("wbow", 0, 50), 1, 2 } }) },
		{ "whelms.itm", ItemWith("whelm", { { 0x18, 4, 4 } }) },
		{ "wlight.itm", letters(WorldItem("warmor"), "2A") },
	};
}

// WSWORD in the version of pst, whose items have the color of the weapon (5) behind the header
static std::string ColoredSword()
{
	std::string bytes = WorldItem("wsword").replace(0, 8, "ITM V1.1");
	bytes = Patched(Patched(bytes, 0x64, At(bytes, 0x64) + 40), 0x6a, At(bytes, 0x6a) + 40);
	return bytes.insert(0x72, std::string(8, 0) + Number(0xffffffff) + Number(5, 2) + std::string(26, 0));
}

// An actor who was in no area yet has these things and the number of the equipped weapon (a place, "-" for the fists) and its header, then comes into ar0100 (Map::AddActor).
// "stats": he has PCStats, whose quick weapons are the places w0 to w3 (iwd2: also s0 to s3 behind them), all others 65535, with the header 0; "held": the same, but the first one is the place of the equipped weapon, as the game keeps it for ammunition (only for places that are no weapons); "none": he has none. The seed is 1.
// "game stats weapon/header things": InventoryLine, QuickLine, FigureLine, the base values of IE_COLORS and IE_ARMOR_TYPE, draws, events. The color is 77 before.
static void FirstEquipment(VectorFile& file, const std::string& game)
{
	Section s(file, "gear in the first area in " + game, Section::ALL);
	struct Case {
		const char* things;
		const char* weapon;
		int header;
	};
	std::vector<Case> cases {
		{ "-", "-", 0 },
		{ "w0:wsword", "w0", 0 },
		{ "w0:wsword", "-", 0 },
		{ "w0:wsword", "w1", 0 },
		{ "w0:wdagger w1:wsword", "w1", 0 },
		{ "w0:wdagger", "w0", 1 },
		{ "w0:wdart*20", "w0", 0 },
		{ "w0:wtwohan", "w0", 0 },
		{ "w0:wbows q0:warrow*20", "w0", 0 },
		{ "w0:wbows q0:warrow*20", "q0", 0 },
		{ "w0:wbows q0:warrow*20 q1:warrow*7", "q1", 0 },
		{ "w0:wbows", "w0", 0 },
		{ "w0:wbow q0:warrow*20", "w0", 0 },
		{ "w0:wbow q0:warrow*20", "q0", 0 },
		{ "w0:wsword q0:warrow*20", "q0", 0 },
		{ "w0:wsword w1:wbows q0:warrow*20", "w0", 0 },
		{ "m:wsword w0:wdagger", "m", 0 },
		{ "m:wsword w0:wdagger", "w0", 0 },
		{ "w0:wsword a:warmor", "w0", 0 },
		{ "a:wlight r:wring", "-", 0 },
		{ "w0:wcursed", "w0", 0 },
		{ "w0:wcursed w1:wsword", "w1", 0 },
		{ "w0:NOFILE", "w0", 0 },
		{ "a:NOFILE w0:wsword", "w0", 0 },
		{ "b0:wsword b1:warmor i0:wpotion*3", "-", 0 },
	};
	if (game != "pst") {
		for (const Case& one : std::vector<Case> { { "w0:wsword s0:wshield", "w0", 0 }, { "w0:wsword s0:wdagger", "w0", 0 }, { "s0:wshield", "-", 0 }, { "w0:wtwohan s0:wshield", "w0", 0 }, { "w0:wbows q0:warrow*20 s0:wshield", "q0", 0 }, { "w1:wsword s1:wshield", "w1", 0 },
							   { "h:whelm", "-", 0 }, { "h:whelms w0:wsword a:warmor", "w0", 0 }, { "m:wsword w0:wdagger s0:wshield", "m", 0 } }) {
			cases.push_back(one);
		}
	} else {
		cases.push_back({ "w0:wcolor", "w0", 0 });
		cases.push_back({ "w0:wsword w1:wcolor", "w0", 0 });
	}
	Files files = WornItems();
	if (game == "pst") files["wcolor.itm"] = ColoredSword();
	InGame(game, files, [&](Map* map) {
		for (const std::string stats : { "stats", "held", "none" }) {
			for (const Case& one : cases) {
				if (stats == "held" && (one.weapon[0] == 'w' || one.weapon[0] == '-')) continue;
				Actor* who = game == "bg2" ? gamedata->GetCreature(ResRef("protagon")) : CreatureOf(game, "protagon");
				DropScripts(who);
				Wear(who, one.things);
				who->inventory.SetEquipped(ieWordSigned(NumberOf(one.weapon)), ieWord(one.header));
				who->SetBase(IE_COLORS, 77);
				who->PCStats.reset();
				if (stats != "none") {
					who->CreateStats();
					who->PCStats->QuickWeaponSlots.fill(0xffff);
					who->PCStats->QuickWeaponHeaders.fill(0xffff);
					for (int i = 0; i < 4; ++i) {
						who->PCStats->QuickWeaponSlots[i] = ieWord(SlotOf(fmt::format("w{}", i)));
						who->PCStats->QuickWeaponHeaders[i] = 0;
						if (game != "iwd2") continue;
						who->PCStats->QuickWeaponSlots[i + 4] = ieWord(SlotOf(fmt::format("s{}", i)));
						who->PCStats->QuickWeaponHeaders[i + 4] = 0;
					}
					if (stats == "held") who->PCStats->QuickWeaponSlots[0] = ieWord(SlotOf(one.weapon));
				}
				Events();
				Seed(1);
				map->AddActor(who, true);
				s.Line("{} {} {}/{} {} = {} {} {} color {} armor {} draws {}{}", game, stats, one.weapon, one.header, one.things, InventoryLine(who->inventory), QuickLine(who), FigureLine(who),
				       who->BaseStats[IE_COLORS], who->BaseStats[IE_ARMOR_TYPE], Draws(), Events());
				Gone(map, who);
			}
		}
	});
}

// ---- T661: attacks and armor ----

// The copies of armor and shields: WARM<type> of WARMOR and WSHD<type> of WSHIELD with another type of item. The types in itemdata.2da of iwd2 have the failures and penalties that the rules use; 2 and 12 of the two themselves have no row.
static Files ArmorItems()
{
	Files files = WornItems();
	for (const int type : { 60, 61, 62, 63, 64, 65, 66, 67, 68 }) files[fmt::format("warm{}.itm", type)] = ItemWith("warmor", { { 0x1c, uint32_t(type), 2 } });
	for (const int type : { 41, 47, 49, 53 }) files[fmt::format("wshd{}.itm", type)] = ItemWith("wshield", { { 0x1c, uint32_t(type), 2 } });
	return files;
}

// iwd2, a protagon at 600,900 whose levels are only these. "levels of a fighter/of a monk, rapid shot (spell state 88), weapon/header things": GetNumberOfAttacks, which is the double number, then the base of the attack bonus and the step between two attacks. IE_NUMBEROFATTACKS is 0.
static void SecondWeapon(Section& s)
{
	struct Case {
		int fighter;
		int monk;
		bool rapid;
		const char* things;
		const char* weapon;
		int header;
	};
	InGame("iwd2", ArmorItems(), [&](Map* map) {
		Actor* who = Protagon(map);
		for (const Case& one : std::vector<Case> {
			     { 5, 0, false, "w0:wsword", "w0", 0 },
			     { 5, 0, false, "w0:wsword s0:wdagger", "w0", 0 },
			     { 5, 0, false, "w0:wsword s0:wshield", "w0", 0 },
			     { 5, 0, false, "w0:wsword s1:wdagger", "w0", 0 },
			     { 5, 0, false, "s0:wdagger", "-", 0 },
			     { 5, 0, false, "m:wsword s0:wdagger", "m", 0 },
			     { 11, 0, false, "w0:wsword s0:wdagger", "w0", 0 },
			     { 20, 0, false, "w0:wsword s0:wdagger", "w0", 0 },
			     { 5, 0, true, "w0:wsword", "w0", 0 },
			     { 5, 0, true, "-", "-", 0 },
			     { 5, 0, false, "w0:wbows q0:warrow*20", "q0", 0 },
			     { 5, 0, true, "w0:wbows q0:warrow*20", "q0", 0 },
			     { 5, 0, true, "w0:wbows", "w0", 0 },
			     { 5, 0, false, "w0:wdart*20", "w0", 0 },
			     { 5, 0, true, "w0:wdart*20", "w0", 0 },
			     { 5, 0, true, "w0:wdagger", "w0", 0 },
			     { 5, 0, true, "w0:wdagger", "w0", 1 },
			     { 20, 0, true, "w0:wbows q0:warrow*20", "q0", 0 },
			     { 0, 11, false, "-", "-", 0 },
			     { 0, 11, true, "w0:wdart*20", "w0", 0 },
			     { 0, 11, false, "w0:wsword", "w0", 0 },
			     { 0, 11, false, "a:warm60", "-", 0 },
			     { 0, 11, false, "a:warm67", "-", 0 },
			     { 0, 11, false, "a:warm65", "-", 0 },
			     { 0, 11, false, "a:warmor", "-", 0 },
			     { 0, 11, false, "s0:wshd41", "-", 0 },
			     { 0, 11, false, "s0:wshd47", "-", 0 },
			     { 0, 11, false, "s0:wshield", "-", 0 },
			     { 0, 11, false, "s1:wshd47", "-", 0 },
			     { 0, 11, false, "m:wsword", "m", 0 },
			     { 5, 11, false, "-", "-", 0 },
			     { 5, 11, false, "a:warm60", "-", 0 },
			     { 5, 11, false, "w0:wsword s0:wdagger", "w0", 0 },
		     }) {
			NoLevels(who);
			Put(who, { { IE_LEVELFIGHTER, one.fighter }, { IE_LEVELMONK, one.monk }, { IE_CLASSLEVELSUM, one.fighter + one.monk }, { IE_NUMBEROFATTACKS, 0 } });
			WearAndHold(who, one.things, one.weapon, one.header);
			std::fill(who->spellStates.begin(), who->spellStates.end(), 0);
			if (one.rapid) who->SetSpellState(SS_RAPIDSHOT);
			const int attacks = int(who->GetNumberOfAttacks());
			s.Line("{}/{} {} {}/{} {} = {} {} {}", one.fighter, one.monk, int(one.rapid), one.weapon, one.header, one.things, attacks, who->ToHit.GetBase(), who->ToHit.*Get(StepOf()));
		}
	});
}

// The own wspatck.2da of bg2: attacks for the stars, by levels. A negative number is a half less, so -1 is a half attack and 2 are two.
static const char* const starsTable = "0\n 1 2 3 4 5 6 7 8 9 10 11 12 13\n0 0 0 0 0 0 0 0 0 0 0 0 0 0\n1 0 0 0 0 0 0 -1 -1 -1 -1 -1 -1 1\n2 -1 -1 -1 -1 -1 -1 1 1 1 1 1 1 -2\n3 -1 -1 -1 -1 -1 -1 1 1 1 1 1 1 -2\n4 -1 -1 -1 -1 -1 -1 1 1 1 1 1 1 -2\n5 1 1 1 1 1 1 -2 -2 -2 -2 -2 -2 2\n";

// bg2, a protagon whose IE_NUMBEROFATTACKS is 2 before. "own table wspatck.2da or none, class, level, kit, stars of the weapon (stat 90 for WSWORD, 104 for WBOWS, 96 for WDAGGER, 106 for WDART), first parameter of the state, weapon/header things":
// base and modified IE_NUMBEROFATTACKS after a refresh and GetNumberOfAttacks. "none" has only the cases with a state or 5 stars. The states: 0 nothing; 1 the spell state 90 (Tenser's transformation); 2 an effect AttacksPerRoundModifier with the second parameter 1, as a launcher has, and the modified value 4; 3 the modified value goes to 5 without an effect.
// WOLDFIST is WSWORD with the proficiency 254, WNOPROF with 255. IE_KIT is 0x4000 for no kit.
static void Stars(Section& s)
{
	struct Case {
		const char* className;
		int level;
		int stars;
		int state;
		const char* things;
		const char* weapon;
	};
	const std::vector<Case> cases {
		{ "FIGHTER", 1, 0, 0, "w0:wsword", "w0" },
		{ "FIGHTER", 1, 1, 0, "w0:wsword", "w0" },
		{ "FIGHTER", 1, 2, 0, "w0:wsword", "w0" },
		{ "FIGHTER", 7, 1, 0, "w0:wsword", "w0" },
		{ "FIGHTER", 7, 2, 0, "w0:wsword", "w0" },
		{ "FIGHTER", 13, 5, 0, "w0:wsword", "w0" },
		{ "FIGHTER", 40, 7, 0, "w0:wsword", "w0" },
		{ "FIGHTER", 13, 8, 0, "w0:wsword", "w0" },
		{ "THIEF", 13, 1, 0, "w0:wsword", "w0" },
		{ "THIEF", 13, 2, 0, "w0:wsword", "w0" },
		{ "FIGHTER", 7, 0, 1, "w0:wsword", "w0" },
		{ "MAGE", 13, 0, 1, "w0:wsword", "w0" },
		{ "FIGHTER", 7, 2, 0, "w0:wsword s0:wdagger", "w0" },
		{ "FIGHTER", 7, 0, 0, "w0:wsword s0:wdagger", "w0" },
		{ "THIEF", 7, 2, 0, "w0:wsword s0:wdagger", "w0" },
		{ "FIGHTER", 7, 2, 0, "w0:wsword s0:wshield", "w0" },
		{ "FIGHTER", 7, 2, 0, "w0:wbows q0:warrow*20", "q0" },
		{ "FIGHTER", 7, 2, 2, "w0:wbows q0:warrow*20", "q0" },
		{ "FIGHTER", 7, 2, 2, "w0:wsword", "w0" },
		{ "THIEF", 7, 2, 2, "w0:wsword", "w0" },
		{ "FIGHTER", 7, 0, 2, "w0:wsword", "w0" },
		{ "FIGHTER", 7, 2, 3, "w0:wsword", "w0" },
		{ "THIEF", 7, 2, 3, "w0:wsword", "w0" },
		{ "FIGHTER", 7, 0, 3, "w0:wsword", "w0" },
		{ "FIGHTER", 7, 2, 0, "w0:wdart*20", "w0" },
		{ "FIGHTER", 7, 2, 0, "w0:woldfist", "w0" },
		{ "FIGHTER", 7, 2, 0, "w0:wnoprof", "w0" },
		{ "MONK", 7, 2, 0, "-", "-" },
		{ "MONK", 13, 2, 0, "w0:wsword", "w0" },
	};
	for (const bool table : { true, false }) {
		Files files = WornItems();
		files["woldfist.itm"] = ItemWith("wsword", { { 0x31, 254, 1 } });
		files["wnoprof.itm"] = ItemWith("wsword", { { 0x31, 255, 1 } });
		if (table) files["wspatck.2da"] = Table(starsTable);
		InGame("bg2", files, [&](Map* map) {
			for (const Case& one : cases) {
				// without the table the stars do nothing
				if (!table && !one.state && one.stars != 5) continue;
				Actor* who = Protagon(map, { { IE_CLASS, ClassOf(one.className) }, { IE_LEVEL, one.level }, { IE_KIT, KIT_BASECLASS }, { 90, one.stars }, { 96, one.stars }, { 104, one.stars }, { 106, one.stars }, { IE_NUMBEROFATTACKS, 2 } });
				WearAndHold(who, one.things, one.weapon);
				if (one.state == 2) GiveEffect(who, "AttacksPerRoundModifier", 1);
				instead = [&one](Actor* actor) {
					if (one.state == 1) actor->SetSpellState(SS_TENSER);
					if (one.state == 2) actor->Modified[IE_NUMBEROFATTACKS] = 4;
					if (one.state == 3) actor->Modified[IE_NUMBEROFATTACKS] = 5;
				};
				who->RefreshEffects();
				s.Line("{} {} {} {} {} {} {} = {} {} {}", table ? "own" : "none", one.className, one.level, one.stars, one.state, one.weapon, one.things, who->BaseStats[IE_NUMBEROFATTACKS], who->Modified[IE_NUMBEROFATTACKS], int(who->GetNumberOfAttacks()));
				instead = nullptr;
				Gone(map, who);
			}
		});
	}
}

// Natural armor class 10, dexterity and wisdom of a protagon with things of ArmorItems. "game levels of a monk, dexterity, wisdom, state, things": the bonuses of dexterity and wisdom and the total after a refresh without effects. In bg2 the class and level are those of protagon.cre, and the cases with the dexterity 30 are left out.
static void ArmorLimits(Section& s)
{
	struct Case {
		int monk;
		int dexterity;
		int wisdom;
		ieDword state;
		const char* things;
	};
	std::vector<Case> cases;
	for (const char* things : { "-", "a:warmor", "a:warm60", "a:warm61", "a:warm62", "a:warm63", "a:warm64", "a:warm65", "a:warm66", "a:warm67", "a:warm68", "s0:wshd41", "s0:wshd47", "s0:wshd49", "s0:wshd53", "s0:wshield", "s1:wshd47", "a:warm67 s0:wshd41", "b0:warm65" }) {
		cases.push_back({ 0, 30, 18, 0, things });
		cases.push_back({ 5, 30, 18, 0, things });
	}
	cases.push_back({ 0, 14, 10, 0, "a:warm62" });
	cases.push_back({ 0, 12, 10, 0, "a:warm65" });
	cases.push_back({ 0, 4, 10, 0, "a:warm65" });
	cases.push_back({ 5, 4, 4, 0, "a:warm67" });
	cases.push_back({ 0, 30, 18, STATE_BLIND, "a:warm60" });
	cases.push_back({ 5, 17, 18, 0, "-" });
	cases.push_back({ 5, 17, 18, 0, "a:warm65" });
	for (const char* game : { "iwd2", "bg2" }) {
		InGame(game, ArmorItems(), [&](Map* map) {
			for (const Case& one : cases) {
				// the table of bg2 ends at 25, and armor limits nothing there
				if (std::string(game) == "bg2" && one.dexterity == 30) continue;
				Actor* who = Protagon(map, { { IE_DEX, one.dexterity }, { IE_WIS, one.wisdom }, { IE_STATE_ID, one.state } });
				if (std::string(game) == "iwd2") {
					NoLevels(who);
					Put(who, { { IE_LEVELFIGHTER, 5 - one.monk }, { IE_LEVELMONK, one.monk }, { IE_CLASSLEVELSUM, 5 }, { IE_FEATS1, 0 }, { IE_FEATS2, 0 }, { IE_FEATS3, 0 } });
				}
				WearAndHold(who, one.things, "-");
				who->AC.SetNatural(10);
				who->RefreshEffects();
				s.Line("{} {} {} {} {:x} {} = {} {} {}", game, one.monk, one.dexterity, one.wisdom, one.state, one.things, who->AC.GetDexterityBonus(), who->AC.GetWisdomBonus(), who->AC.GetTotal());
				Gone(map, who);
			}
		});
	}
}

// Inventory::ProvidesCriticalAversion. The flag that toggles critical hits (0x2000000) is on WHELM, WTARMOR, WTSWORD, WTRING and WTSHIELD, not on WHELMS and the others. ^40 is the flag of an equipped item, which an actor who enters an area gives only to his weapon.
static void Aversion(Section& s)
{
	Files files = WornItems();
	for (const auto& one : std::map<std::string, std::string> { { "wtarmor", "warmor" }, { "wtsword", "wsword" }, { "wtring", "wring" }, { "wtshield", "wshield" } }) {
		files[one.first + ".itm"] = ItemWith(one.second, { { 0x18, At(WorldItem(one.second), 0x18) | 0x2000000, 4 } });
	}
	for (const char* game : { "bg2", "iwd2", "pst" }) {
		InGame(game, files, [&](Map* map) {
			Actor* who = Protagon(map);
			for (const auto& one : std::vector<std::pair<const char*, const char*>> {
				     { "-", "-" },
				     { "h:whelm", "-" },
				     { "h:whelms", "-" },
				     { "h:NOFILE", "-" },
				     { "s0:wtshield", "-" },
				     { "s0:wtshield^40", "-" },
				     { "s0:wshield^40", "-" },
				     { "a:warmor", "-" },
				     { "a:wtarmor", "-" },
				     { "a:wtarmor h:whelm", "-" },
				     { "w0:wsword", "w0" },
				     { "w0:wtsword", "w0" },
				     { "w0:wtsword", "-" },
				     { "w0:wsword w1:wtsword", "w0" },
				     { "r:wtring", "-" },
				     { "r:wtring^40", "-" },
				     { "r:wring^40", "-" },
				     { "b0:wtarmor^40", "-" },
				     { "b0:whelms", "-" } }) {
				// pst has no slots for them
				if (std::string(game) == "pst" && (one.first[0] == 'h' || one.first[0] == 's' || std::string(one.first).find(" h:") != std::string::npos)) continue;
				WearAndHold(who, one.first, one.second);
				s.Line("{} {} {} = {}", game, one.second, one.first, int(who->inventory.ProvidesCriticalAversion()));
			}
		});
	}
}

// ---- T662: things over time ----

// WMUCH is WWAND with 100 charges in the first header, which is charged again as the second one is; WDAYS the same without that flag. WWAND itself charges only the second one, up to 3.
// bg2. "hours charges/charges" with ChargeAllItems for WWAND, WMUCH and WDAYS in the pack, "all" the same with 0 hours; then "rest hours" with Actor::Rest and "party" with Game::RestParty(NoCheck, -1, 1): the charges of each.
static void Charged(Section& s)
{
	const uint32_t charges = HeaderPlace("wwand", 0, 34);
	const uint32_t recharge = HeaderPlace("wwand", 0, 38);
	const uint32_t first = At(WorldItem("wwand"), recharge);
	const Files files { { "wmuch.itm", ItemWith("wwand", { { charges, 100, 2 }, { recharge, first | IE_ITEM_RECHARGE, 4 } }) }, { "wdays.itm", ItemWith("wwand", { { charges, 100, 2 }, { recharge, first & ~uint32_t(IE_ITEM_RECHARGE), 4 } }) } };
	InGame("bg2", files, [&](Map* map) {
		Actor* who = Member(map);
		const auto line = [&](const std::string& title, int one, int two, const std::function<void()>& run) {
			Wear(who, "b0:wwand b1:wmuch b2:wdays b3:NOFILE a:warmor");
			for (int i = 0; i < 3; ++i) who->inventory.GetSlotItem(SlotOf(fmt::format("b{}", i)))->Usages = { ieWord(one), ieWord(two), 9 };
			run();
			std::string text;
			for (int i = 0; i < 3; ++i) {
				const auto& left = who->inventory.GetSlotItem(SlotOf(fmt::format("b{}", i)))->Usages;
				text += fmt::format(" {}/{}/{}", left[0], left[1], left[2]);
			}
			s.Line("{} {}/{} ={}", title, one, two, text);
		};
		for (const int hours : { 0, 1, 2, 8, 24, 200 }) {
			for (const auto& left : std::vector<std::pair<int, int>> { { 0, 0 }, { 95, 2 }, { 100, 3 }, { 120, 5 } }) line(fmt::format("{}", hours), left.first, left.second, [&] { who->inventory.ChargeAllItems(hours); });
		}
		for (const int hours : { 1, 4, 7, 8, 9 }) line(fmt::format("rest {}", hours), 0, 0, [&] { who->Rest(hours); });
		line("party", 0, 0, [&] { core->GetGame()->RestParty(RestChecks::NoCheck, -1, 1); });
	});
}

// Items that break when their time is over: WLAST is WSWORD and WGONE is WRING, which break to WBROKEN; WDARTS is WDART, which breaks to it too.
// A member and an NPC at 500,900 have the things, of which only the first one has an expiry: that number behind 255 (0: none). The time starts at the hour 10 and AdvanceTime goes on by the ticks; "game hour" tells how many an hour has. "game weapon ticks hour things": InventoryLine of both, draws, events.
// Then "loaded", where WGONE of the member has an expiry of 2 days in a file that is read at the hour 5: the hours when he does not have it any more, going on one hour at a time.
static void Expiry(Section& s)
{
	const Files files { { "wlast.itm", ReplacedBy(WorldItem("wsword"), "WBROKEN") }, { "wgone.itm", ReplacedBy(WorldItem("wring"), "WBROKEN") }, { "wdarts.itm", ReplacedBy(WorldItem("wdart"), "WBROKEN") } };
	struct Case {
		const char* things;
		const char* weapon;
		int ticks;
		int hour;
	};
	for (const char* game : { "bg2", "iwd2", "pst" }) {
		InGame(game, files, [&](Map* map) {
			Game* time = core->GetGame();
			const int hour = core->Time.hour_size;
			Actor* member = Member(map);
			Actor* other = AddCreature(map, "protagon", Point(500, 900));
			s.Line("{} hour = {}", game, hour);
			for (const Case& one : std::vector<Case> {
				     { "b0:wgone", "-", hour, 0 },
				     { "b0:wgone", "-", hour, 10 },
				     { "b0:wgone", "-", hour, 11 },
				     { "b0:wgone", "-", hour, 12 },
				     { "b0:wgone", "-", hour - 1, 11 },
				     { "b0:wgone", "-", 3 * hour, 12 },
				     { "b0:wring", "-", hour, 11 },
				     { "b0:NOFILE", "-", hour, 11 },
				     { "w0:wlast w1:wdagger", "w0", hour, 11 },
				     { "w0:wlast w1:wdagger", "w1", hour, 11 },
				     { "w0:wlast", "w0", hour, 11 },
				     { "w0:wdarts*5 w1:wdagger", "w0", hour, 11 },
				     { "w0:wdarts*5 b0:wgone", "w0", hour, 11 },
				     { "m:wlast w0:wdagger", "m", hour, 11 },
				     { "r:wgone w0:wsword", "w0", hour, 11 } }) {
				time->GameTime = 10 * hour;
				for (Actor* who : { member, other }) {
					WearAndHold(who, one.things, one.weapon);
					who->inventory.GetSlotItem(SlotOf(ThingsOf(one.things)[0].place))->Expired = one.hour ? ieWord(one.hour + 255) : 0;
				}
				Events();
				Seed(1);
				time->AdvanceTime(one.ticks);
				s.Line("{} {} {} {} {} = {} and {} draws {}{}", game, one.weapon, one.ticks, one.hour, one.things, InventoryLine(member->inventory), InventoryLine(other->inventory), Draws(), Events());
			}
			time->GameTime = 5 * hour;
			Wear(member, "-");
			Wear(other, "-");
			const auto stream = Memory(FileItem("WGONE", 2, { 1, 0, 0 }, 1));
			member->inventory.SetSlotItem(core->ReadItem(stream.get()), SlotOf("b0"));
			int hours = 5;
			while (hours < 200 && member->inventory.GetSlotItem(SlotOf("b0"))->ItemResRef == "WGONE") {
				time->AdvanceTime(hour);
				++hours;
				if (member->inventory.IsSlotEmpty(SlotOf("b0"))) break;
			}
			s.Line("{} loaded = {}", game, hours);
		});
	}
}

// Two members, of whom the second, with these things, leaves; the first has WRING in his pack. "game returned things": the answer of LeaveParty, InventoryLine of the first and of the one who left, then what lies at the feet of the first (whose place is 600,900), events. WQUEST is critical (^100 with the flags of its file).
// The rule of C++ in bg1, how and iwd is a defect, see D897: the lines of these are in the known differences. bg2, iwd2 and pst move nothing.
static void LeavingLines(Section& s, const std::vector<const char*>& games)
{
	for (const char* game : games) {
		InGame(game, {}, [&](Map* map) {
			for (const bool returned : { true, false }) {
				for (const char* things : { "b0:wquest", "b0:wquest b1:wring b2:wsword", "w0:wsword b0:wquest^8", "b0:wquest b1:wring^8" }) {
					Actor* first = Member(map);
					Actor* second = AddMember(map, Point(500, 900));
					Wear(first, "b0:wring");
					Wear(second, things);
					Events();
					const int answer = core->GetGame()->LeaveParty(second, returned);
					const std::string events = Events();
					s.Line("{} {} {} = {} {} and {} pile {}{}", game, int(returned), things, answer, InventoryLine(first->inventory), InventoryLine(second->inventory), Pile(map, Point(600, 900)), events);
					Gone(map, second);
					// without the critical items, which C++ would look for a new owner for without an end
					core->GetGame()->LeaveParty(first, false);
					Gone(map, first);
				}
			}
		});
	}
}

static void Leaving(Section& s)
{
	LeavingLines(s, { "bg2", "iwd2", "pst" });
}

// The store of a bag: v1.sto of the tests with the type of a bag (4), without what it buys, and with these items, each once with the flags 1
static std::string BagWith(const std::vector<std::string>& items)
{
	std::string bytes = Patched(ReadAll(RepoPath(formats + "sto/v1.sto")), 8, uint32_t(StoreType::BG2Cont));
	bytes = Patched(Patched(Patched(bytes, 0x30, 0), 0x34, uint32_t(bytes.size())), 0x38, uint32_t(items.size()));
	for (const auto& item : items) bytes += FileItem(item, 0, { 1, 0, 0 }, 1) + Number(1) + Number(0);
	return bytes;
}

static std::string BagLine(const char* name)
{
	std::string text;
	for (const STOItem* item : gamedata->GetStore(ResRef(name))->items) text += fmt::format("{}{}*{}", text.empty() ? "" : ",", Text(item->ItemResRef), item->AmountInStock);
	return text.empty() ? "-" : text;
}

// bg2. A chest at 600,900 is locked with the key WRING, "no key" has none, "open" is not locked, "quest" has WQUEST, which is not movable. Two members and an NPC with things; the bags WBAG (WSWORD, WRING, WQUEST, WRING) and WBAG2 (WRING) are as in their files for each line.
// "way who first second NPC": the answer for the one who opens (0, 1, 2), then InventoryLine of all three and the items of both bags, events. The ways: "keep", "remove" and "quest" (also removes) Highlightable::TryUnlock, "chest" Container::TryUnlock.
static void KeysInBags(Section& s)
{
	struct Case {
		const char* way;
		int who;
		std::array<const char*, 3> things;
	};
	const Files files { { "wbag.sto", BagWith({ "WSWORD", "WRING", "WQUEST", "WRING" }) }, { "wbag2.itm", WorldItem("wbag") }, { "wbag2.sto", BagWith({ "WRING" }) } };
	InGame("bg2", files, [&](Map* map) {
		for (const Case& one : std::vector<Case> {
			     { "keep", 0, { "-", "-", "-" } },
			     { "keep", 0, { "b0:wring", "-", "-" } },
			     { "keep", 0, { "b0:wbag", "-", "-" } },
			     { "keep", 0, { "-", "b0:wbag", "-" } },
			     { "keep", 0, { "-", "-", "b0:wbag" } },
			     { "keep", 2, { "b0:wbag", "-", "-" } },
			     { "keep", 2, { "-", "-", "b0:wbag" } },
			     { "remove", 0, { "b0:wring", "-", "-" } },
			     { "remove", 0, { "b0:wring b1:wbag", "-", "-" } },
			     { "remove", 0, { "b0:wbag", "-", "-" } },
			     { "remove", 0, { "-", "b0:wbag", "-" } },
			     { "remove", 0, { "b0:wbag", "b0:wring", "-" } },
			     { "remove", 0, { "b0:wbag b1:wbag2", "-", "-" } },
			     { "remove", 1, { "-", "-", "b0:wbag" } },
			     { "remove", 2, { "-", "-", "b0:wbag" } },
			     { "quest", 0, { "b0:wquest", "-", "-" } },
			     { "quest", 0, { "b0:wquest b1:wbag", "-", "-" } },
			     { "quest", 0, { "b0:wbag", "-", "-" } },
			     { "chest", 0, { "b0:wring", "-", "-" } },
			     { "chest", 0, { "-", "b0:wbag", "-" } },
			     { "chest", 0, { "-", "-", "-" } },
			     { "no key", 0, { "b0:wbag", "-", "-" } },
			     { "open", 0, { "-", "-", "-" } } }) {
			InChild([&] {
				const std::vector<Actor*> actors { Member(map), AddMember(map, Point(500, 900)), AddCreature(map, "protagon", Point(550, 900)) };
				for (size_t i = 0; i < actors.size(); ++i) Wear(actors[i], one.things[i]);
				Container* chest = map->AddContainer("chest", 2, Box(580, 880, 40, 40));
				const std::string way = one.way;
				chest->Flags = way == "open" ? 0 : CONT_LOCKED;
				if (way != "no key") chest->KeyResRef = ResRef(way == "quest" ? "WQUEST" : "WRING");
				Events();
				const Highlightable* locked = chest;
				const bool answer = way == "keep" || way == "remove" || way == "quest" ? locked->TryUnlock(actors[one.who], way != "keep") : chest->TryUnlock(actors[one.who]);
				s.Line("{} {} {}, {}, {} = {} {} and {} and {} bags {} {}{}", way, one.who, one.things[0], one.things[1], one.things[2], int(answer), InventoryLine(actors[0]->inventory), InventoryLine(actors[1]->inventory),
				       InventoryLine(actors[2]->inventory), BagLine("wbag"), BagLine("wbag2"), Events());
			});
			for (const char* bag : { "wbag.sto", "wbag2.sto" }) remove((core->config.CachePath + "/" + bag).c_str());
		}
	});
}

// ar0100 of the demo without its tiles and actors, in which these containers replace its own one. All are copies of that one without corners: type, and items as { name, expired, charges, flags }.
struct Stored {
	const char* name;
	int expired;
	std::array<int, 3> charges;
	ieDword flags;
};

static std::string AreaWithContainers(const std::vector<std::pair<int, std::vector<Stored>>>& containers)
{
	std::string bytes = Patched(WithoutTiles(ReadAll(RepoPath("demo/override/ar0100.are"))), 0x58, 0, 2);
	std::string record = bytes.substr(At(bytes, 0x70), 0xc0);
	record = Patched(Patched(record, 0x50, 0), 0x54, 0, 2);
	std::string records;
	std::string items;
	uint32_t count = 0;
	for (size_t i = 0; i < containers.size(); ++i) {
		std::string one = record;
		one.replace(0, 32, Field(fmt::format("box{}", i), 32));
		one = Patched(Patched(one, 0x20, uint32_t(600 + 40 * i), 2), 0x22, 900, 2);
		one = Patched(one, 0x24, uint32_t(containers[i].first), 2);
		one = Patched(Patched(one, 0x40, count), 0x44, uint32_t(containers[i].second.size()));
		records += one;
		for (const Stored& item : containers[i].second) items += FileItem(item.name, item.expired, item.charges, item.flags);
		count += uint32_t(containers[i].second.size());
	}
	bytes = Patched(Patched(bytes, 0x70, uint32_t(bytes.size())), 0x74, uint32_t(containers.size()), 2);
	bytes = Patched(Patched(bytes, 0x76, count, 2), 0x78, uint32_t(bytes.size() + records.size()));
	return bytes + records + items;
}

// "game number of the container name type": place, InventoryLine; then the draws. First the container of ar0100 of the demo ("demo area"), then at the hour 5 with the seed 1 "own area": a chest (2) with WSWORD, WARROW and an item without a file, a pile (4) with two stacks of WARROW, which stay apart,
// RNDTRE01 and RNDTRE05 and gold with a second charge, an empty chest, and a chest with WRING, which expires after 2 days, and an undroppable WWAND (8).
// Each game has the own table of treasure above in RNDTREAS, RNDTRES and RT_NORM, but only pst has rows with these names; bg2 lacks the other tables, and the rows of how and iwd2 are "1" to "8". The gold of pst is COPPER, so MISC07 is no gold there.
static void ContainersOfAreas(Section& s)
{
	for (const char* game : { "bg2", "how", "iwd2", "pst" }) {
		Files files = TreasureItems();
		files["rndtreas.2da"] = files["rndtres.2da"] = files["rt_norm.2da"] = Table(treasureTable);
		InGame(game, files, [&](Map* map) {
			const auto lines = [&](const char* title, const Map* area) {
				for (size_t i = 0; i < area->TMap->GetContainerCount(); ++i) {
					const Container* box = area->TMap->GetContainer(i);
					s.Line("{} {} {} {} {} = {} {}", game, title, i, Text(box->GetScriptName()), box->containerType, Str(box->Pos), InventoryLine(box->inventory));
				}
			};
			lines("demo area", map);
			core->GetGame()->GameTime = 5 * core->Time.hour_size;
			const std::string bytes = AreaWithContainers({
				{ 2, { { "WSWORD", 0, { 1, 0, 0 }, 1 }, { "WARROW", 0, { 60, 0, 0 }, 0 }, { "NOFILE", 0, { 1, 0, 0 }, 0 } } },
				{ 4, { { "WARROW", 0, { 10, 0, 0 }, 0 }, { "WARROW", 0, { 12, 0, 0 }, 0 }, { "RNDTRE01", 0, { 1, 0, 0 }, 0 }, { "RNDTRE05", 0, { 1, 0, 0 }, 0 }, { "MISC07", 0, { 100, 50, 0 }, 0 } } },
				{ 2, {} },
				{ 2, { { "WRING", 2, { 0, 0, 0 }, 0 }, { "WWAND", 0, { 20, 1, 0 }, 8 } } },
			});
			Seed(1);
			const Map* area = LoadArea(bytes);
			const int draws = Draws();
			lines("own area", area);
			s.Line("{} own area draws = {}", game, draws);
		});
	}
}

// bg2. Items fall at places ("x,y:item*charges^flags", from left to right), then MoveVisibleGroundPiles to 700,1000. "explored": whether all is explored or nothing. The piles that are left, those that were made first come first: place and items. WARROW stacks to 40, RUBY to 5, WSWORD to 1.
static void Piles(Section& s)
{
	const std::vector<std::string> cases {
		"-",
		"600,900:warrow*10",
		"600,900:warrow*10 700,1000:warrow*5",
		"600,900:warrow*30 700,1000:warrow*25",
		"600,900:warrow*40 700,1000:warrow*40",
		"600,900:warrow*30 650,900:warrow*30 700,1000:warrow*30",
		"600,900:warrow*10 600,900:warrow*10 700,1000:warrow*5 700,1000:warrow*39",
		"600,900:warrow*40 700,1000:warrow*3 700,1000:warrow*4",
		"600,900:wsword 700,1000:wsword",
		"600,900:wsword 600,900:ruby*3 600,900:wsword 700,1000:wring 700,1000:ruby*4",
		"600,900:ruby*5 650,900:wsword 650,900:ruby*2 700,1000:wring 700,1000:wsword 700,1000:ruby*1",
		"600,900:warrow*10^8 700,1000:warrow*5",
		"600,900:warrow*10 700,1000:warrow*5^8",
		"600,900:warrow*10^8 700,1000:warrow*35",
		"600,900:wdagger*2 600,900:wdagger*4 600,900:wring 700,1000:wdagger*3",
	};
	InGame("bg2", {}, [&](Map* map) {
		const auto things = [](const std::string& text) {
			std::vector<std::pair<Point, Thing>> all;
			for (const Thing& thing : ThingsOf(text)) {
				const size_t comma = thing.place.find(',');
				all.emplace_back(Point(std::stoi(thing.place.substr(0, comma)), std::stoi(thing.place.substr(comma + 1))), thing);
			}
			return all;
		};
		for (const bool explored : { true, false }) {
			for (const auto& one : cases) {
				// nothing depends on them there
				if (!explored && &one - cases.data() > 2) continue;
				map->FillExplored(explored);
				for (const auto& thing : things(one)) {
					auto item = new CREItem();
					if (!CreateItemCore(item, ResRef(thing.second.name), thing.second.charges, 0, 0)) Fail(__LINE__);
					item->Flags |= thing.second.flags;
					map->AddItemToLocation(thing.first, item);
				}
				Events();
				map->MoveVisibleGroundPiles(Point(700, 1000));
				std::string text;
				for (size_t i = 0; i < map->TMap->GetContainerCount();) {
					Container* pile = map->TMap->GetContainer(i);
					// the container of the area
					if (pile->containerType != IE_CONTAINER_PILE) {
						++i;
						continue;
					}
					text += fmt::format(" {}:", Str(pile->Pos));
					while (pile->inventory.GetSlotCount()) {
						CREItem* item = pile->RemoveItem(0, 0);
						text += " " + ItemLine(item);
						delete item;
					}
					if (!map->TMap->CleanupContainer(pile)) Fail(__LINE__);
				}
				s.Line("{} {} ={}{}", int(explored), one, text, Events());
			}
		}
	});
}

// pst with an own ini file: the nameless one comes back at 500,600 in the area. A member at 600,900 has the things, dies and comes back (IniSpawn::RespawnNameless). "area things": area, place, hit points, stance, InventoryLine, FigureLine, the variables of the game, draws (seed 1), events. The ini file sets the variable Died to 1, but pst keeps only variables that are there already, which is so in the cases with things.
// For the other area all effects of equipment go first (slot 4294967295). They do not come back, as he was in an area before.
static void NamelessReturns(Section& s)
{
	Files files;
	for (const char* area : { "AR0100", "AR0110" }) files[Lower(area) + "s.ini"] = fmt::format("[nameless]\ndestare={}\npoint=[500.600]\npartyarea={}\npartypoint=[520.620]\nstate=36\n[namelessvar]\nDied=1\n", area, area);
	for (const char* area : { "AR0100", "AR0110" }) {
		for (const char* things : { "-", "w0:wsword", "w0:wsword a:warmor r:wring" }) {
			// each has its own engine, as a process that is forked from a running one can wait for ever for its ambient sounds
			InGame("pst", files, [&](Map* map) {
				Actor* who = Member(map);
				WearAndHold(who, things, ThingsOf(things).empty() ? "-" : "w0");
				IniSpawn spawn(map, ResRef(std::string(area) + "s"));
				// pst takes no new variables, only those that the game has
				if (*things != '-') core->GetGame()->locals["Died"] = 0;
				who->Die(nullptr);
				Events();
				Seed(1);
				spawn.RespawnNameless();
				const int draws = Draws();
				const std::string events = Events();
				s.Line("{} {} = {} {} {} {} {} {} variables {} draws {}{}", area, things, Text(who->AreaName), Str(who->Pos), who->BaseStats[IE_HITPOINTS], int(who->GetStance()), InventoryLine(who->inventory), FigureLine(who),
				       Variables(core->GetGame()->locals), draws, events);
			});
		}
	}
}

// ---- T663: using things and who may ----

// Copies of WWAND, whose first header has 10 charges, with the depletion (0 nothing, 1 it breaks, 2 it breaks without a sound, 3 for the day) as the number behind the name: WUSE<n>, and WBRK<n> which breaks to WBROKEN. WFREE1 has a header without charges. These stack to 1 and so count only the first charges; WLOOSE does not stack, and its second header is depleted for the day.
static Files UsedItems()
{
	const uint32_t depletion = HeaderPlace("wwand", 0, 36);
	Files files { { "wfree1.itm", ItemWith("wwand", { { HeaderPlace("wwand", 0, 34), 0, 2 }, { depletion, 1, 2 } }) }, { "wbrkd.itm", ReplacedBy(WorldItem("wdart"), "WBROKEN") } };
	files["wloose.itm"] = ItemWith("wwand", { { 0x38, 0, 2 }, { HeaderPlace("wwand", 1, 36), 3, 2 } });
	for (uint32_t n = 0; n < 4; ++n) {
		const std::string bytes = ItemWith("wwand", { { depletion, n, 2 } });
		files[fmt::format("wuse{}.itm", n)] = bytes;
		files[fmt::format("wbrk{}.itm", n)] = ReplacedBy(bytes, "WBROKEN");
	}
	return files;
}

// ChargeItem of a protagon who is a member (selected) or not. "game selected silent expend slot/header weapon things": InventoryLine, stance, the next one and whether it follows, draws (seed 1), events. The stance before is IE_ANI_READY.
// Then "itemanim" in bg2 with the own itemanim.2da, which gives WUSE0 the stance 2 and WUSE3 0.
static void Using(Section& s)
{
	struct Case {
		bool selected;
		bool silent;
		bool expend;
		const char* slot;
		int header;
		const char* weapon;
		const char* things;
	};
	std::vector<Case> cases;
	for (const char* things : { "i0:wuse0*2", "i0:wuse0*1", "i0:wuse1*2", "i0:wuse1*1", "i0:wuse2*1", "i0:wuse3*2", "i0:wuse3*1", "i0:wbrk1*1", "i0:wbrk2*1", "i0:wbrk0*1", "i0:wfree1*0", "i0:wuse1*0", "i0:wuse0*0" }) {
		cases.push_back({ false, false, true, "i0", 0, "-", things });
		cases.push_back({ false, true, true, "i0", 0, "-", things });
	}
	for (const Case& one : std::vector<Case> {
		     { true, false, true, "i0", 0, "-", "i0:wuse1*2" },
		     { true, false, true, "i0", 0, "-", "i0:wbrk1*1" },
		     { true, true, false, "i0", 0, "-", "i0:wbrk1*1" },
		     { false, false, false, "i0", 0, "-", "i0:wuse1*1" },
		     { false, false, false, "i0", 0, "-", "i0:wuse1*0" },
		     { false, false, true, "i0", 1, "-", "i0:wuse1*1" },
		     { false, false, true, "i0", 2, "-", "i0:wuse1*1" },
		     { false, false, true, "i0", 5, "-", "i0:wuse1*1" },
		     { false, false, true, "i0", 0, "-", "i0:wloose*2" },
		     { false, false, true, "i0", 1, "-", "i0:wloose*2/2" },
		     { false, false, true, "i0", 1, "-", "i0:wloose*2/1" },
		     { false, false, true, "i0", 0, "-", "i0:wpotion*2" },
		     { false, false, true, "i0", 0, "-", "i0:wpotion*1" },
		     { false, false, true, "i0", 1, "-", "i0:wscroll*3" },
		     { false, false, true, "i0", 0, "-", "i0:NOFILE" },
		     { false, false, true, "i0", 0, "-", "-" },
		     { false, false, true, "w0", 0, "w0", "w0:wdart*2 w1:wdagger" },
		     { false, false, true, "w0", 0, "w0", "w0:wdart*1 w1:wdagger" },
		     { false, true, true, "w0", 0, "w0", "w0:wdart*1 w1:wdagger" },
		     { false, true, true, "w0", -2, "w0", "w0:wdart*2 w1:wdagger" },
		     { false, true, true, "w0", -1, "w0", "w0:wsword w1:wdagger" },
		     { false, true, true, "w0", 0, "w0", "w0:wbrkd*1 w1:wdagger" },
		     { false, true, true, "w1", 0, "w0", "w0:wdagger w1:wbrkd*1" },
		     { false, true, true, "w0", 0, "w0", "w0:wbrk1*1 w1:wdagger" },
		     { false, true, true, "q0", 0, "q0", "w0:wbows q0:warrow*1 w1:wdagger" },
		     { false, true, true, "q0", 0, "q0", "w0:wbows q0:warrow*1 q1:warrow*5" },
		     { false, true, true, "q0", 0, "q0", "w0:wbows q0:warrow*2" },
		     { false, false, true, "i0", 0, "w0", "i0:wbrk1*1 w0:wdart*5" },
		     { false, true, true, "m", 0, "m", "m:wbrk1*1 w0:wdagger" } }) {
		cases.push_back(one);
	}
	const auto line = [&](Map* map, const std::string& game, const Case& one) {
		Actor* who = one.selected ? Member(map) : Protagon(map);
		core->GetGame()->SelectActor(who, one.selected, SELECT_QUIET);
		WearAndHold(who, one.things, one.weapon);
		who->SetStance(IE_ANI_READY);
		CharAnimations* anims = (who->*Get(AnimsOf())).get();
		anims->nextStanceID = 0;
		anims->autoSwitchOnEnd = false;
		Events();
		Seed(1);
		who->ChargeItem(SlotOf(one.slot), one.header, nullptr, nullptr, one.silent, one.expend);
		const int draws = Draws();
		const std::string events = Events();
		s.Line("{} {} {} {} {}/{} {} {} = {} stance {} {} {} draws {}{}", game, int(one.selected), int(one.silent), int(one.expend), one.slot, one.header, one.weapon, one.things, InventoryLine(who->inventory),
		       int(who->GetStance()), int(anims->nextStanceID), int(anims->autoSwitchOnEnd), draws, events);
		Gone(map, who);
	};
	for (const char* game : { "bg2", "iwd2", "pst" }) {
		Files files = UsedItems();
		for (const auto& file : WornItems()) files.insert(file);
		InGame(game, files, [&](Map* map) {
			for (const Case& one : cases) line(map, game, one);
		});
	}
	Files files = UsedItems();
	files["itemanim.2da"] = Table("0\n ANIMATION\nWUSE0 2\nWUSE3 0\n");
	InGame("bg2", files, [&](Map* map) {
		for (const char* things : { "i0:wuse0*2", "i0:wuse1*2", "i0:wuse3*2" }) {
			for (const bool silent : { false, true }) line(map, "itemanim", { false, silent, true, "i0", 0, "-", things });
		}
	});
}

static std::string SlotInfoLine(const ItemExtHeader& info)
{
	const std::string name = Text(info.itemName);
	return fmt::format("{} slot {} header {} charges {} of depletion {} attack {} target {}/{} range {} projectile {}", name.empty() ? "-" : name, info.slot, info.headerindex, info.Charges, info.ChargeDepletion, info.AttackType, info.Target,
			   info.TargetNumber, info.Range, info.ProjectileAnimation);
}

// GetItemSlotInfo, before which all values are 0. bg2, a member with things. First "place header", then "button -1" for the number of a quick button: 9, 11, 12, 10 and 31 are the quick items 1 to 5, as are 60 to 64. Their slot/header are i0/1, i1/65535, i2/0 and 65535/65535 for the others. The buttons of weapons (16 to 19) end the program, so nothing may ask for them. Last "nobody" without PCStats.
static void SlotInfo(Section& s)
{
	InGame("bg2", WornItems(), [&](Map* map) {
		Actor* who = Member(map);
		Wear(who, "i0:wwand*7 i1:wpotion*2 i2:NOFILE w0:wsword w1:wdagger*3 q0:warrow*20 a:warmor");
		who->inventory.GetSlotItem(SlotOf("i0"))->Usages = { 7, 2, 1 };
		const auto info = [&](int which, int header) {
			ItemExtHeader made {};
			who->GetItemSlotInfo(&made, which, header);
			return SlotInfoLine(made);
		};
		for (const char* place : { "i0", "i1", "i2", "w0", "w1", "w2", "q0", "a" }) {
			for (const int header : { 0, 1, 2, 3 }) s.Line("{} {} = {}", place, header, info(SlotOf(place), header));
		}
		auto& stats = *who->PCStats;
		stats.QuickItemSlots.fill(0xffff);
		stats.QuickItemHeaders.fill(0xffff);
		const std::vector<std::pair<const char*, int>> items { { "i0", 1 }, { "i1", 0xffff }, { "i2", 0 } };
		for (size_t i = 0; i < items.size(); ++i) {
			stats.QuickItemSlots[i] = ieWord(SlotOf(items[i].first));
			stats.QuickItemHeaders[i] = ieWord(items[i].second);
		}
		for (const int button : { ACT_QSLOT1, ACT_QSLOT2, ACT_QSLOT3, ACT_QSLOT4, ACT_QSLOT5, ACT_IWDQITEM, ACT_IWDQITEM + 1, ACT_IWDQITEM + 2, ACT_IWDQITEM + 4 }) s.Line("{} -1 = {}", button, info(button, -1));
		who->PCStats.reset();
		s.Line("nobody -1 = {}", info(ACT_QSLOT1, -1));
	});
}

// An effect in the queue of an actor, which only the questions about items read
struct Refusal {
	const char* opcode;
	const char* item;
	int type;
	int text;
	int forbids;
};

static void Refuse(Actor* who, const Refusal& one)
{
	EffectRef ref { one.opcode, -1 };
	auto fx = EffectQueue::CreateEffect(ref, one.text, one.type, FX_DURATION_INSTANT_PERMANENT);
	if (!fx) Fail(__LINE__);
	fx->Resource = ResRef(one.item);
	fx->SourceRef = ResRef(one.item);
	fx->Parameter3 = one.forbids;
	fx->IsVariable = one.text + 1;
	who->fxqueue.AddEffect(std::move(fx));
}

static std::string RefusalsText(const std::vector<Refusal>& refusals)
{
	std::string text;
	for (const Refusal& one : refusals) text += fmt::format("{}{}/{}/{}/{}/{}", text.empty() ? "" : ",", one.opcode, one.item, one.type, one.text, one.forbids);
	return text.empty() ? "-" : text;
}

// bg2. Effects "opcode/item/second parameter/text/third parameter": the item is the resource and the source, the first parameter is the text, IsVariable one more. Then the item and the type of the question: the text of Disabled, or -1.
static void DisabledItems(Section& s)
{
	struct Case {
		std::vector<Refusal> refusals;
		const char* item;
		int type;
	};
	const Refusal item { "CantUseItem", "WSWORD", 0, 100, 0 };
	const Refusal type { "CantUseItemType", "", 20, 200, 0 };
	const Refusal usability { "Usability:ItemUsability", "WSWORD", 0, 300, 1 };
	const Refusal allowed { "Usability:ItemUsability", "WSWORD", 0, 400, 0 };
	InGame("bg2", {}, [&](Map* map) {
		for (const Case& one : std::vector<Case> { { {}, "WSWORD", 20 }, { { item }, "WSWORD", 20 }, { { item }, "wsword", 5 }, { { item }, "WRING", 20 }, { { type }, "WRING", 20 }, { { type }, "WSWORD", 10 }, { { usability }, "WSWORD", 20 }, { { usability }, "WRING", 20 }, { { allowed }, "WSWORD", 20 },
							   { { usability, type, item }, "WSWORD", 20 }, { { usability, type }, "WSWORD", 20 }, { { allowed, usability }, "WSWORD", 20 } }) {
			Actor* who = Protagon(map);
			for (const Refusal& refusal : one.refusals) Refuse(who, refusal);
			s.Line("{} {} {} = {}", RefusalsText(one.refusals), one.item, one.type, int(who->Disabled(ResRef(one.item), one.type)));
			Gone(map, who);
		}
	});
}

// Copies of WRING that ask for something: WNEED<ability> 15 of it, WNEEDSTR 18 and 50 of the exceptional strength, WNEEDLVL level 5; WNOBODY cannot be used by any class. 00AX2H94 is WNEEDDEX with the name of the item that iwd2 forgets. WTWOHAN of the tests asks for the strength 14.
// "game stats effects item": 1 for Unusable, else 0. The stats that are not named: abilities 10, IE_STREXTRA 0, level 1, class fighter, IE_CANUSEANYITEM 0; the effects are as in the section above, and only bg2 has them.
// The own itemabil.2da of iwd2 has the rows WNEEDSTR 1, WNEEDDEX 1, WNEEDLVL 1, WNOBODY 1, WNEEDINT 0 and nothing for the others; "shipped" is the one of the tests, with WSWORD 0, WTWOHAN 1 and WSCROLL 1.
static void UnusableItems(Section& s)
{
	const auto asks = [](uint32_t place) { return ItemWith("wring", { { place, 15, 1 } }); };
	Files files {
		{ "wneedstr.itm", ItemWith("wring", { { 0x26, 18, 1 }, { 0x28, 50, 1 } }) },
		{ "wneedint.itm", asks(0x2a) },
		{ "wneeddex.itm", asks(0x2c) },
		{ "wneedwis.itm", asks(0x2e) },
		{ "wneedcon.itm", asks(0x30) },
		{ "wneedchr.itm", ItemWith("wring", { { 0x32, 15, 2 } }) },
		{ "wneedlvl.itm", ItemWith("wring", { { 0x24, 5, 2 } }) },
		{ "wnobody.itm", ItemWith("wring", { { 0x1e, 0xffffffff, 4 } }) },
		{ "00ax2h94.itm", asks(0x2c) },
	};
	const Refusal forbids { "Usability:ItemUsability", "WRING", 0, 300, 1 };
	const Refusal allows { "Usability:ItemUsability", "WNOBODY", 0, 300, 0 };
	const Refusal forbidsNobody { "Usability:ItemUsability", "WNOBODY", 0, 300, 1 };
	const Refusal allowsDexterity { "Usability:ItemUsability", "WNEEDDEX", 0, 300, 0 };
	struct Case {
		StatValues stats;
		std::vector<Refusal> refusals;
		const char* item;
	};
	const std::vector<Case> cases {
		{ {}, {}, "WRING" },
		{ {}, { forbids }, "WRING" },
		{ { { IE_CANUSEANYITEM, 1 } }, { forbids }, "WRING" },
		{ {}, {}, "WNOBODY" },
		{ { { IE_CANUSEANYITEM, 1 } }, {}, "WNOBODY" },
		{ {}, { allows }, "WNOBODY" },
		{ {}, { forbidsNobody }, "WNOBODY" },
		{ { { IE_CANUSEANYITEM, 1 } }, { allowsDexterity }, "WNEEDDEX" },
		{ {}, {}, "WNEEDSTR" },
		{ { { IE_STR, 18 } }, {}, "WNEEDSTR" },
		{ { { IE_STR, 18 }, { IE_STREXTRA, 49 } }, {}, "WNEEDSTR" },
		{ { { IE_STR, 18 }, { IE_STREXTRA, 50 } }, {}, "WNEEDSTR" },
		{ { { IE_STR, 19 } }, {}, "WNEEDSTR" },
		{ {}, {}, "WNEEDINT" },
		{ { { IE_INT, 15 } }, {}, "WNEEDINT" },
		{ {}, {}, "WNEEDDEX" },
		{ { { IE_DEX, 15 } }, {}, "WNEEDDEX" },
		{ {}, {}, "WNEEDWIS" },
		{ { { IE_WIS, 15 } }, {}, "WNEEDWIS" },
		{ {}, {}, "WNEEDCON" },
		{ { { IE_CON, 15 } }, {}, "WNEEDCON" },
		{ {}, {}, "WNEEDCHR" },
		{ { { IE_CHR, 15 } }, {}, "WNEEDCHR" },
		{ {}, {}, "WNEEDLVL" },
		{ { { IE_LEVEL, 4 } }, {}, "WNEEDLVL" },
		{ { { IE_LEVEL, 5 } }, {}, "WNEEDLVL" },
		{ {}, {}, "00AX2H94" },
		{ { { IE_DEX, 15 } }, {}, "00AX2H94" },
		{ {}, {}, "WTWOHAN" },
		{ { { IE_STR, 14 } }, {}, "WTWOHAN" },
		{ {}, {}, "WSWORD" },
	};
	const auto lines = [&](const std::string& title, const std::string& game) {
		InGame(game, files, [&](Map* map) {
			for (const Case& one : cases) {
				// the opcode is only in bg2
				if (game != "bg2" && !one.refusals.empty()) continue;
				Actor* who = Protagon(map, { { IE_CLASS, ClassOf("FIGHTER") }, { IE_STR, 10 }, { IE_STREXTRA, 0 }, { IE_INT, 10 }, { IE_DEX, 10 }, { IE_WIS, 10 }, { IE_CON, 10 }, { IE_CHR, 10 }, { IE_CANUSEANYITEM, 0 }, { IE_LEVEL, 1 } });
				Put(who, one.stats);
				std::string stats;
				for (const auto& stat : one.stats) stats += fmt::format("{}{}:{}", stats.empty() ? "" : ",", stat.first, stat.second);
				if (game == "iwd2") Put(who, { { IE_CLASSLEVELSUM, who->BaseStats[IE_LEVEL] } });
				for (const Refusal& refusal : one.refusals) Refuse(who, refusal);
				const Item* item = gamedata->GetItem(ResRef(one.item));
				if (!item) Fail(__LINE__);
				s.Line("{} {} {} {} = {}", title, stats.empty() ? "-" : stats, RefusalsText(one.refusals), one.item, int(who->Unusable(item) != HCStrings::count));
				Gone(map, who);
			}
		});
	};
	lines("bg2", "bg2");
	lines("pst", "pst");
	lines("iwd2 shipped", "iwd2");
	files["itemabil.2da"] = Table("0\n CHECK\nWNEEDSTR 1\nWNEEDDEX 1\nWNEEDLVL 1\nWNOBODY 1\nWNEEDINT 0\n");
	lines("iwd2 own", "iwd2");
}

// ---- the calls ----

// ---- the inventory (T607, T663) ----

OPEN(WeighAll, &Inventory::CalculateWeight, void (Inventory::*)());

// Items for the inventory in the way of the small tests of Blood: copies of the items of the world with other values
static Files CarriedItems()
{
	return {
		{ "zbow.itm", ItemWith("wbow", { { 0xa4, 1, 2 } }) },
		{ "zkeen.itm", ItemWith("wbow", { { 0xa4, 1, 2 }, { 0x60, 3, 4 }, { 0x98, 0x20001, 4 } }) },
		{ "zbreak.itm", ReplacedBy(WorldItem("wsword"), "WBROKEN") },
		{ "zthief.itm", ItemWith("wsword", { { 0x1e, 0x400000, 4 } }) },
		{ "zbolt.itm", ItemWith("warrow", { { 0xa4, 0, 2 }, { 0xa6, 1, 2 } }) },
		{ "zquiet.itm", ItemWith("wwand", { { 0x96, 2, 2 } }) },
		{ "zday.itm", ItemWith("wwand", { { 0x96, 3, 2 } }) },
		{ "zstay.itm", ItemWith("wwand", { { 0x96, 0, 2 } }) },
		{ "zswap.itm", ReplacedBy(WorldItem("wwand"), "WBROKEN") },
		{ "zfree.itm", ItemWith("wwand", { { 0x94, 0, 2 } }) },
		{ "zknown.itm", ItemWith("wwand", { { 0x73, 1, 1 }, { 0xab, 2, 1 } }) },
		{ "zplain.itm", ItemWith("whelm", { { 0x18, 4, 4 } }) },
		{ "ztoggle.itm", ItemWith("warmor", { { 0x18, 0x2000004, 4 } }) },
		{ "zcharm.itm", ItemWith("wring", { { 0x18, 0x2000004, 4 } }) },
		{ "misc07.itm", ItemWith("wdart", { { 0x38, 60000, 2 } }) },
		{ "itemanim.2da", Table("0\n ANIM\nZQUIET 3\n") },
	};
}

// "NAME*5" as an item that is read from a file with this many charges (1 without a number), the other charges and the flags 0
static CREItem* CarriedItem(const std::string& text)
{
	const size_t star = text.find('*');
	const auto stream = Memory(FileItem(text.substr(0, star), 0, { star == std::string::npos ? 1 : std::stoi(text.substr(star + 1)), 0, 0 }, 0));
	CREItem* item = core->ReadItem(stream.get());
	if (!item) Fail(__LINE__);
	return item;
}

static std::vector<std::string> SplitBy(const std::string& text, char separator)
{
	std::vector<std::string> parts;
	std::istringstream stream(text);
	for (std::string part; std::getline(stream, part, separator);) parts.push_back(part);
	return parts;
}

// The member of InventorySteps, bare: all abilities 18, no gold, no items, not even fists. Then "35=WSWORD 11=WARROW*5" comes straight into these slots, and this number is the equipped one with the header 0.
// The quick weapons 0 to 3 are the weapon slots (iwd2: the first one of each set) with the header 0, the others 65535. No letters of weapon, shield and helmet, armor type 0.
static Actor* Dressed(Map* map, const std::string& items, int equipped)
{
	Actor* who = AddMember(map, Point(600, 900));
	for (const int ability : { IE_STR, IE_DEX, IE_CON, IE_INT, IE_WIS, IE_CHR }) who->BaseStats[ability] = 18;
	who->BaseStats[IE_GOLD] = who->BaseStats[IE_ARMOR_TYPE] = 0;
	who->Modified = who->BaseStats;
	who->WeaponRef = who->ShieldRef = who->HelmetRef = AnimRef();
	Inventory& inventory = who->inventory;
	auto& slots = inventory.*Get(SlotsOf());
	std::fill(slots.begin(), slots.end(), nullptr);
	inventory.*Get(ExclusionsOf()) = 0;
	if (items != "-") {
		for (const auto& part : SplitBy(items, ' ')) slots[std::stoi(part)] = CarriedItem(part.substr(part.find('=') + 1));
	}
	const int step = core->HasFeature(GFFlags::HAS_WEAPON_SETS) ? 2 : 1;
	for (int i = 0; i < MAX_QUICKWEAPONSLOT; ++i) {
		who->PCStats->QuickWeaponSlots[i] = i < 4 ? ieWord(Inventory::GetWeaponSlot() + step * i) : 0xffff;
		who->PCStats->QuickWeaponHeaders[i] = i < 4 ? 0 : 0xffff;
	}
	inventory.SetEquipped(ieWordSigned(equipped), 0);
	(inventory.*Get(WeighAll()))();
	who->weaponInfo[0] = who->weaponInfo[1] = WeaponInfo();
	inventory.CacheAllWeaponInfo();
	return who;
}

// The word of a step is its name and numbers behind colons, 0 if they are left out. <n> is a slot, <item> as in CarriedItem, <name> an item or "-" for all, flags are hexadecimal.
// Preparations, with the answer "-":
//   flags:<n>:<flags> sets them, clear:<n>:<flags>     usages:<n>:a/b/c     expired:<n>:<number>     quick:<weapon>:<slot>:<header> the quick weapon
//   stat:<stat>:<value> base and modified     excluded:<number>     letters:<shield>:<helmet>     hand:1 the other hand was used last     stance:<stance>:<AttackStance>     selected:<0 or 1>
// What is asked for or done:
//   equip:<n>     set:<number>:<header>:<without effects> SetEquippedSlot     unequip:<n>:<remove curse>     best:<flags>     break:<n>     look nothing
//   take:<n>:<count> RemoveItem: ItemLine     add:<item>:<n>:<type of slot, 0 is any> AddSlotItem, n is -1 for what is worn and -3 for the pack: its number and, if not 2, what is left; single: the same without the flag of stacks
//   charge:<n>:<header>:<silent>:<expend> ChargeItem     recharge:<hours>     deplete:<also weapons>     new:<name>:a/b/c:<expiry> CreateItemCore: ItemLine
//   drop:<n>:<flags>, n is -1 for the first that can go     dropall:<name>:<flags>     destroy:<name>:<flags>:<count>     count:<name>:<stacks>
//   why:<n>:<two hands>:<ranged> the number of WhyCantEquip, 200 for none     blocked:<n>     launcher:<type> FindRangedWeapon and FindTypedRangedWeapon     steal FindStealableItem     exclusion:<n> GetEquipExclusion     averts ProvidesCriticalAversion
//   list:<first>:<count> GetEquipmentInfo: "name.slot.header*charges" and if there are more     resolve:<hour>, check:<hour> the time of items     usable EnforceUsability: the text over the head
//   copy a new actor gets a CopyFrom of him: InventoryLine of the copy
static std::string CarryStep(Map* map, Actor* who, const std::string& word)
{
	std::vector<std::string> parts = SplitBy(word, ':');
	parts.resize(5);
	const std::string name = parts[0];
	const auto n = [&](size_t i) { return parts[i].empty() ? 0 : std::stoi(parts[i]); };
	const auto hex = [&](size_t i) { return parts[i].empty() ? 0 : ieDword(std::stoul(parts[i], nullptr, 16)); };
	const auto ref = [&](size_t i) { return parts[i] == "-" ? ResRef() : ResRef(parts[i]); };
	const auto usages = [&](size_t i) {
		std::array<int, 3> numbers {};
		const auto texts = SplitBy(parts[i], '/');
		for (size_t c = 0; c < 3; ++c) numbers[c] = std::stoi(texts[c]);
		return numbers;
	};
	const auto yes = [](bool answer) { return std::string(answer ? "1" : "0"); };
	Inventory& inventory = who->inventory;
	const Point place(600, 900);

	if (name == "flags" || name == "clear") {
		inventory.ChangeItemFlag(n(1), hex(2), name == "flags" ? BitOp::OR : BitOp::NAND);
	} else if (name == "usages") {
		const auto numbers = usages(2);
		for (size_t c = 0; c < 3; ++c) inventory.GetSlotItem(n(1))->Usages[c] = ieWord(numbers[c]);
	} else if (name == "expired") {
		inventory.GetSlotItem(n(1))->Expired = ieWord(n(2));
	} else if (name == "quick") {
		who->PCStats->QuickWeaponSlots[n(1)] = ieWord(n(2));
		who->PCStats->QuickWeaponHeaders[n(1)] = ieWord(n(3));
	} else if (name == "stat") {
		Put(who, { { n(1), n(2) } });
	} else if (name == "excluded") {
		inventory.*Get(ExclusionsOf()) = n(1);
	} else if (name == "letters") {
		who->ShieldRef = AnimRef(parts[1]);
		who->HelmetRef = AnimRef(parts[2]);
	} else if (name == "hand") {
		who->usedLeftHand = n(1);
	} else if (name == "stance") {
		who->SetStance(n(1));
		who->*Get(AttackStanceOf()) = char(n(2));
	} else if (name == "selected") {
		core->GetGame()->SelectActor(who, n(1), SELECT_QUIET);
	} else if (name == "equip") {
		return yes(inventory.EquipItem(n(1)));
	} else if (name == "set") {
		return yes(inventory.SetEquippedSlot(ieWordSigned(n(1)), ieWord(n(2)), n(3)));
	} else if (name == "unequip") {
		return yes(inventory.UnEquipItem(n(1), n(2)));
	} else if (name == "best") {
		return yes(inventory.EquipBestWeapon(n(1)));
	} else if (name == "break") {
		inventory.BreakItemSlot(n(1));
	} else if (name == "take") {
		return ItemLine(inventory.RemoveItem(n(1), n(2)));
	} else if (name == "add" || name == "single") {
		CREItem* item = CarriedItem(parts[1]);
		if (name == "single") item->Flags &= ~IE_INV_ITEM_STACKED;
		const int answer = inventory.AddSlotItem(item, n(2), n(3) ? n(3) : -1);
		return answer == ASI_SUCCESS ? "2" : fmt::format("{} {}", answer, ItemLine(item));
	} else if (name == "charge") {
		who->ChargeItem(n(1), n(2), nullptr, nullptr, n(3), n(4));
	} else if (name == "recharge") {
		inventory.ChargeAllItems(n(1));
	} else if (name == "deplete") {
		return fmt::format("{}", inventory.DepleteItem(n(1)));
	} else if (name == "new") {
		const auto numbers = usages(2);
		CREItem item;
		return CreateItemCore(&item, ref(1), numbers[0], numbers[1], numbers[2], ieWord(n(3))) ? ItemLine(&item) : "-";
	} else if (name == "drop") {
		return yes(inventory.DropItemAtLocation(unsigned(n(1)), hex(2), map, place));
	} else if (name == "dropall") {
		return yes(inventory.DropItemAtLocation(ref(1), hex(2), map, place));
	} else if (name == "destroy") {
		return fmt::format("{}", inventory.DestroyItem(ref(1), hex(2), n(3)));
	} else if (name == "count") {
		return fmt::format("{}", inventory.CountItems(ref(1), n(2)));
	} else if (name == "why") {
		return fmt::format("{}", int(inventory.WhyCantEquip(n(1), n(2), n(3))));
	} else if (name == "blocked") {
		return yes(inventory.IsSlotBlocked(n(1)));
	} else if (name == "launcher") {
		return fmt::format("{} {}", inventory.FindRangedWeapon(), inventory.FindTypedRangedWeapon(n(1)));
	} else if (name == "steal") {
		return fmt::format("{}", inventory.FindStealableItem());
	} else if (name == "exclusion") {
		return fmt::format("{}", inventory.GetEquipExclusion(n(1)));
	} else if (name == "averts") {
		return yes(inventory.ProvidesCriticalAversion());
	} else if (name == "list") {
		std::vector<ItemExtHeader> list(n(2));
		const bool more = inventory.GetEquipmentInfo(list, n(1), n(2));
		std::string text;
		for (const auto& info : list) {
			if (!info.itemName.IsEmpty()) text += fmt::format("{}.{}.{}*{} ", Text(info.itemName), info.slot, info.headerindex, info.Charges);
		}
		return text + "more " + yes(more);
	} else if (name == "resolve") {
		inventory.ResolveItemExpiry(n(1));
	} else if (name == "check") {
		inventory.CheckExpiry(n(1));
	} else if (name == "usable") {
		who->overHead.SetText(u"");
		inventory.EnforceUsability();
		return "\"" + Shown(who->overHead.GetText()) + "\"";
	} else if (name == "copy") {
		auto copy = new Actor();
		copy->creVersion = who->creVersion;
		copy->BaseStats = who->BaseStats;
		copy->Modified = copy->BaseStats;
		copy->inventory.CopyFrom(who);
		return InventoryLine(copy->inventory);
	} else if (name != "look") {
		Fail(__LINE__);
	}
	return "-";
}

// Slot, magic, range, type, flags of the item, proficiency, backstab, flags, critical range and factor, the bonus of damage and of THAC0 of the launcher, the header with which it hits; only the slot and the flags of the item if there is no such header
static std::string WeaponLine(const WeaponInfo& wi)
{
	if (!wi.item) return fmt::format("{} none", wi.slot);
	if (!wi.wflags) return fmt::format("{} {:x} none", wi.slot, wi.itemflags);
	return fmt::format("{},{},{},{},{:x},{},{},{:x},{},{},{},{},{}", wi.slot, wi.enchantment, wi.range, wi.itemtype, wi.itemflags, wi.prof, int(wi.backstabbing), wi.wflags, wi.critrange, wi.critmulti, wi.launcherDmgBonus, wi.launcherTHAC0Bonus,
			   wi.extHeader ? int(wi.extHeader - wi.item->GetExtHeader(0)) : -1);
}

struct Carry {
	std::string game;
	std::string items;
	int equipped;
	std::string before;
	std::string steps;
};

// Each case is a new member, Dressed, for whom the steps "before" run in silence, and then the seed is 1. Then one line for each of the steps: "game equipped | items | before | step = answer, InventoryLine; hands right:left (GetUsedWeapon) exclusions", what "more" adds, the pile at his feet, which goes with it, draws, events.
template<typename MORE>
static void Carrying(Section& s, const std::vector<Carry>& cases, MORE more)
{
	for (const std::string game : { "bg1", "bg2", "iwd2", "pst" }) {
		if (std::none_of(cases.begin(), cases.end(), [&](const Carry& one) { return game == one.game; })) continue;
		InGame(game, CarriedItems(), [&](Map* map) {
			for (const Carry& one : cases) {
				if (game != one.game) continue;
				InChild([&] {
					Actor* who = Dressed(map, one.items, one.equipped);
					for (const auto& step : SplitBy(one.before, ' ')) {
						if (step != "-") CarryStep(map, who, step);
					}
					Pile(map, Point(600, 900));
					Events();
					Seed(1);
					for (const auto& step : SplitBy(one.steps, ' ')) {
						const std::string answer = CarryStep(map, who, step);
						const int draws = Draws();
						const std::string events = Events();
						int right = -1;
						int left = -1;
						who->inventory.GetUsedWeapon(false, right);
						who->inventory.GetUsedWeapon(true, left);
						s.Line("{} {} | {} | {} | {} = {} {}; hands {}:{} {}{} pile {} draws {}{}", game, one.equipped, one.items, one.before, step, answer, InventoryLine(who->inventory), right, left, who->inventory.*Get(ExclusionsOf()), more(who),
						       Pile(map, Point(600, 900)), draws, events);
						Events();
						Draws();
					}
				});
			}
		});
	}
}

static std::string NoMore(const Actor*)
{
	return "";
}

static std::string Looks(const Actor* who)
{
	return fmt::format(" {} armor {} hand {}", FigureLine(who), who->BaseStats[IE_ARMOR_TYPE], int(who->usedLeftHand));
}

// More: both weapons (WeaponLine), QuickLine, FigureLine, the armor type and usedLeftHand
static void CarryingWeapons(Section& s)
{
	const std::vector<Carry> cases {
		{ "bg2", "35=WDAGGER*3", 1000, "stance:7:5", "equip:35 equip:35" },
		{ "bg2", "35=WDAGGER*3", 1000, "stance:7:5 quick:0:35:1", "equip:35 equip:35" },
		{ "bg2", "11=WARROW*5 35=ZBOW 36=ZKEEN", 1000, "-", "equip:35 launcher:2 launcher:1" },
		{ "bg2", "11=WARROW*5 36=ZKEEN", 1000, "-", "equip:36" },
		{ "bg2", "11=WARROW*5", 1000, "-", "equip:11" },
		{ "bg2", "11=WARROW*5 35=WBOW", 1000, "-", "equip:11" },
		{ "bg2", "35=WSWORD", 1000, "-", "equip:35" },
		{ "bg2", "35=ZTHIEF", 1000, "-", "equip:35" },
		{ "bg2", "9=WDAGGER*1 35=WSWORD", 0, "-", "look" },
		{ "bg2", "9=WSHIELD 35=WSWORD", 0, "-", "look" },
		{ "bg2", "9=WDAGGER*1 34=WTWOHAN 35=WSWORD", -1, "-", "look set:0:3" },
		{ "bg2", "10=FIST 35=WSWORD", 0, "-", "set:2:1" },
		{ "bg2", "10=FIST 35=WSWORD", 0, "-", "set:99:1" },
		{ "bg2", "35=WSWORD", 1000, "-", "set:0:0:0" },
		{ "bg2", "35=WSWORD", 1000, "-", "set:0:0:1" },
		{ "bg2", "1=WARMOR 6=WHELM 18=WSWORD", 1000, "-", "equip:1 equip:6 equip:1 equip:6 equip:18 equip:19" },
		{ "iwd2", "11=WARROW*5 43=WSWORD 45=WBROKEN 46=WDAGGER*1 47=ZBOW 49=ZTHIEF", 1000, "-", "look equip:45 equip:11 equip:47 set:3:0" },
		{ "pst", "11=WARROW*5 43=ZBOW", 1000, "-", "equip:11" },
	};
	Carrying(s, cases, [](const Actor* who) { return fmt::format(" weapons {} and {} {}{}", WeaponLine(who->weaponInfo[0]), WeaponLine(who->weaponInfo[1]), QuickLine(who), Looks(who)); });
}

// KillSlot. More: FigureLine, the armor type and usedLeftHand
static void CarryingTakenOff(Section& s)
{
	const std::vector<Carry> cases {
		{ "bg2", "6=WHELM 7=WRING 9=WSHIELD 18=WRING", 1000, "letters:D1:H1 excluded:3", "take:18 take:9 take:6 take:7" },
		{ "bg2", "1=WARMOR", 1000, "stat:219:3", "take:1" },
		{ "bg2", "1=WARMOR", 1000, "stat:219:2", "take:1" },
		{ "bg2", "10=FIST 35=WSWORD 36=WSWORD", 0, "-", "take:35" },
		{ "bg2", "10=FIST 35=WSWORD 36=WSWORD", 0, "-", "take:36" },
		{ "bg2", "10=FIST 34=WSWORD 35=WBROKEN 36=WSWORD", -1, "-", "take:34" },
		{ "bg2", "10=FIST 34=WSWORD 35=WSWORD", -1, "-", "take:35" },
		{ "bg2", "10=FIST 11=WARROW*5 12=WARROW*5 35=ZBOW 36=WSWORD", -24, "-", "take:11" },
		{ "bg2", "10=FIST 11=WARROW*5 35=ZBOW 36=WSWORD", -24, "-", "take:11" },
		{ "bg2", "10=FIST 11=WARROW*5 12=ZBOLT*5 35=ZBOW 36=WSWORD", -24, "-", "take:11" },
		{ "bg2", "10=FIST 11=WARROW*5 12=WARROW*5 35=ZBOW 36=WSWORD", -24, "-", "take:12" },
		{ "bg2", "10=FIST 11=WARROW*5 35=ZBOW", -24, "-", "take:11" },
		{ "bg2", "10=FIST 11=WARROW*5 35=ZBOW 36=WSWORD 37=ZBOW", -24, "-", "take:35" },
		{ "bg2", "10=FIST 11=WARROW*5 35=ZBOW 36=WSWORD", -24, "-", "take:35" },
		{ "bg2", "10=FIST 11=WARROW*5 35=ZBOW 36=WSWORD", -24, "-", "take:36" },
		{ "bg2", "10=FIST 35=WSWORD", 0, "-", "take:35" },
		{ "bg2", "18=WBAG", 1000, "selected:1", "take:18" },
		{ "bg2", "18=WBAG", 1000, "selected:0", "take:18" },
	};
	Carrying(s, cases, Looks);
}

// BreakItemSlot. More: as above. WBROKEN comes in the place of ZBREAK. The last cases tell which hand decides that there is no replacement: that of usedLeftHand.
static void CarryingBroken(Section& s)
{
	const std::vector<Carry> cases {
		{ "bg2", "18=ZBREAK", 1000, "-", "break:18" },
		{ "bg2", "35=ZBREAK", 0, "-", "break:35" },
		{ "bg2", "35=ZBREAK 36=WSWORD", 0, "-", "break:35" },
		{ "bg2", "35=ZBREAK 36=WDART*5", 1, "-", "break:35" },
		{ "bg2", "34=ZBREAK 36=WSWORD", -1, "-", "break:34" },
		{ "bg2", "35=WSWORD 36=WBROKEN", 0, "-", "break:35" },
		{ "bg2", "11=WARROW*5 35=ZBOW 36=WBROKEN", -24, "-", "break:11" },
		{ "pst", "43=ZBREAK 44=WSWORD", 0, "-", "break:43" },
		{ "pst", "22=ZBREAK", 1000, "-", "break:22" },
		{ "bg2", "9=ZBREAK 10=FIST 35=WDART*5", 0, "hand:0", "break:9" },
		{ "bg2", "9=ZBREAK 10=FIST 35=WDART*5", 0, "hand:1", "break:9" },
		{ "bg2", "9=WDART*5 10=FIST 35=ZBREAK", 0, "hand:0", "break:35" },
		{ "bg2", "9=WDART*5 10=FIST 35=ZBREAK", 0, "hand:1", "break:35" },
	};
	Carrying(s, cases, Looks);
}

// EquipBestWeapon with each of the flags 0 to 7 (1 melee, 2 ranged, 4 force)
static void CarryingBest(Section& s)
{
	std::vector<Carry> cases;
	for (const auto& one : std::vector<std::pair<const char*, int>> {
		     { "35=WBROKEN 36=WSWORD 37=WTWOHAN", 1000 },
		     { "35=WBROKEN 38=WSWORD", 0 },
		     { "35=WBROKEN 38=WDART*5", 0 },
		     { "35=WBROKEN 37=WDART*5", 0 },
		     { "35=WBROKEN 36=WSWORD", 1 },
		     { "11=WARROW*5 35=ZBOW 36=WBROKEN", 1000 },
		     { "11=WARROW*5 35=ZBOW 36=WSWORD", 1 },
		     { "14=WARROW*5 35=ZBOW 36=WSWORD", 1 },
		     { "11=WARROW*5 35=ZBOW 36=WSWORD", 1000 },
		     { "35=WSWORD", 0 },
		     { "35=WSWORD 38=WCURSED", 3 },
		     { "35=WSWORD 38=WCURSED", 0 },
		     { "35=WDART*5 36=WCURSED", 1 },
		     { "10=FIST", 0 },
		     { "34=WSWORD 35=WTWOHAN", -1 } }) {
		for (int flags = 0; flags < 8; ++flags) cases.push_back({ "bg2", one.first, one.second, "-", fmt::format("best:{}", flags) });
	}
	Carrying(s, cases, NoMore);
}

// ChargeItem of an item in the pack. The stance is 1 before and the one for attacks 11. ZQUIET, ZDAY and ZSTAY are the wand with the depletion 2, 3 and 0, and ZQUIET has the stance 3 in the own itemanim.2da. More: the stance, the next one and whether it follows
static void CarryingUsed(Section& s)
{
	const std::vector<Carry> cases {
		{ "bg2", "18=WWAND", 1000, "usages:18:2/2/0 selected:1 stance:1:11", "charge:18:0:0:1" },
		{ "bg2", "18=WWAND", 1000, "usages:18:2/2/0 selected:1 stance:1:11", "charge:18:1:0:1" },
		{ "bg2", "18=WWAND", 1000, "usages:18:1/2/0 selected:1 stance:1:11", "charge:18:0:0:1" },
		{ "bg2", "18=WWAND", 1000, "usages:18:1/2/0 selected:1 stance:1:11", "charge:18:0:1:1" },
		{ "bg2", "18=WWAND", 1000, "usages:18:2/1/0 selected:1 stance:1:11", "charge:18:1:0:1" },
		{ "bg2", "18=WWAND", 1000, "usages:18:2/0/0 selected:1 stance:1:11", "charge:18:1:0:1" },
		{ "bg2", "18=ZQUIET", 1000, "usages:18:1/2/0 selected:1 stance:1:11", "charge:18:0:0:1" },
		{ "bg2", "18=ZDAY", 1000, "usages:18:1/2/0 selected:1 stance:1:11", "charge:18:0:0:1" },
		{ "bg2", "18=ZSTAY", 1000, "usages:18:1/2/0 selected:1 stance:1:11", "charge:18:0:0:1" },
		{ "bg2", "18=ZSWAP", 1000, "usages:18:1/2/0 selected:1 stance:1:11", "charge:18:0:0:1" },
		{ "bg2", "18=WWAND", 1000, "usages:18:1/2/0 selected:1 stance:1:11", "charge:18:0:0:0" },
		{ "bg2", "18=WWAND", 1000, "usages:18:0/2/0 selected:1 stance:1:11", "charge:18:0:0:0" },
		{ "bg2", "18=ZFREE", 1000, "usages:18:1/2/0 selected:1 stance:1:11", "charge:18:0:0:1" },
		{ "bg2", "18=WWAND", 1000, "usages:18:1/1/1 selected:1 stance:1:11", "charge:18:2:0:1" },
		{ "bg2", "18=WWAND", 1000, "usages:18:1/1/1 selected:1 stance:1:11", "charge:18:-1:0:1" },
		{ "bg2", "18=WWAND", 1000, "usages:18:1/1/1 selected:1 stance:1:11", "charge:18:-2:0:1" },
		{ "bg2", "18=WSCROLL", 1000, "usages:18:3/2/1 selected:1 stance:1:11", "charge:18:1:0:1" },
		{ "bg2", "18=WSCROLL", 1000, "usages:18:1/2/1 selected:1 stance:1:11", "charge:18:1:0:1" },
		{ "bg2", "18=WDART", 1000, "usages:18:3/0/0 selected:1 stance:1:11", "charge:18:-2:0:1" },
		{ "bg2", "18=WDART", 1000, "usages:18:3/0/0 selected:1 stance:1:11", "charge:18:-1:0:1" },
		{ "bg2", "18=WDART", 1000, "usages:18:3/0/0 selected:1 stance:1:11", "charge:18:0:0:1" },
		{ "bg2", "18=WWAND", 1000, "usages:18:2/2/0 selected:0 stance:1:255", "charge:18:0:0:1 charge:19:0:0:1" },
	};
	Carrying(s, cases, [](Actor* who) {
		const CharAnimations* anims = who->GetAnims();
		return fmt::format(" stance {} {} {}", int(who->GetStance()), int(anims->nextStanceID), int(anims->autoSwitchOnEnd));
	});
}

// More: IE_ENCUMBRANCE. The stats of "stat" are IE_CLASS (232) and IE_GOLD (45).
static void CarryingRest(Section& s)
{
	std::vector<Carry> cases {
		// stacks and places
		{ "bg2", "18=WDART*15", 1000, "-", "add:WDART*5:18" },
		{ "bg2", "18=WDART*15", 1000, "-", "add:WDART*6:18" },
		{ "bg2", "18=WDART*20", 1000, "-", "add:WDART*5:18" },
		{ "bg2", "18=WDAGGER*1", 1000, "-", "add:WDART*5:18" },
		{ "bg2", "18=WSWORD", 1000, "-", "add:WSWORD:18" },
		{ "bg2", "19=WDART*18", 1000, "-", "add:WDART*5:-3" },
		{ "bg2", "18=WDART*18", 1000, "-", "add:WDART*5:-3" },
		{ "bg2", "18=WDART*18 19=WBAG 20=WBAG 21=WBAG 22=WBAG 23=WBAG 24=WBAG 25=WBAG 26=WBAG 27=WBAG 28=WBAG 29=WBAG 30=WBAG 31=WBAG 32=WBAG 33=WBAG", 1000, "-", "add:WDART*5:-3" },
		{ "bg2", "-", 1000, "-", "add:WQUEST:-1" },
		{ "bg2", "18=WDART*5", 1000, "-", "single:WDART*5:18" },
		{ "bg2", "-", 1000, "-", "add:WRING*0:-1:16 add:WRING*0:-1:16 add:WRING*0:-1:16" },
		{ "bg2", "-", 1000, "quick:1:65535", "add:WSWORD:-1:256 add:WSWORD:-1:256 add:WSWORD:-1:256" },
		{ "bg2", "-", 1000, "-", "add:WBAG:18 add:WBAG:19" },
		{ "bg2", "9=WSHIELD", 1000, "-", "add:WTWOHAN:35 add:WSWORD:35" },
		{ "bg2", "-", 1000, "-", "add:WTWOHAN:9" },
		// a part of a stack
		{ "bg2", "18=WDART*5", 1000, "-", "take:18:0" },
		{ "bg2", "18=WDART*5", 1000, "-", "take:18:1" },
		{ "bg2", "18=WDART*5", 1000, "-", "take:18:4" },
		{ "bg2", "18=WDART*5", 1000, "-", "take:18:5" },
		{ "bg2", "18=WDART*5", 1000, "-", "take:18:9" },
		{ "bg2", "18=WSWORD", 1000, "-", "take:18:7 take:18:0" },
		// refusals
		{ "bg2", "-", 1000, "-", "why:9:0:1 why:9:1:0 why:35:1:1 why:1:1:1" },
		{ "bg2", "9=WSHIELD", 1000, "-", "why:9:0:0 why:9:0:1 why:9:1:0 why:35:1:0 why:38:1:0 why:35:0:1 why:34:1:0 why:18:1:1 blocked:34 blocked:35 blocked:38 blocked:9" },
		{ "bg2", "9=WSHIELD", 1000, "flags:9:2000000", "why:9:0:1" },
		{ "bg2", "9=WTWOHAN", 1000, "-", "why:9:0:0 why:9:1:1 why:35:0:0" },
		{ "bg2", "35=WTWOHAN", 1000, "-", "why:9:0:0" },
		{ "bg2", "9=WTWOHAN 34=WSWORD", 1000, "-", "why:9:0:0 why:35:0:0 why:38:0:0 why:34:0:0 why:11:0:0 why:18:1:0" },
		{ "iwd2", "43=WTWOHAN", 1000, "-", "why:44:0:0 why:46:0:0 why:45:1:0 why:46:1:0 why:50:1:0 why:42:1:1" },
		{ "iwd2", "44=WSHIELD 50=WSHIELD", 1000, "-", "why:43:1:0 why:43:0:1 why:45:1:0 why:49:1:0 why:44:0:1 why:50:0:1" },
		{ "iwd2", "44=WSHIELD 45=WSWORD 50=WSHIELD", 1000, "-", "blocked:42 blocked:43 blocked:44 blocked:45 blocked:46 blocked:49 blocked:50" },
		{ "pst", "9=WSHIELD", 1000, "-", "why:43:1:1 why:46:1:1 why:9:1:1" },
		// the time of items
		{ "bg2", "6=WHELM 18=WBAG", 1000, "expired:6:0 expired:18:0", "resolve:10" },
		{ "bg2", "6=WHELM 18=WBAG", 1000, "expired:6:1 expired:18:1", "resolve:10" },
		{ "bg2", "6=WHELM 18=WBAG", 1000, "expired:6:2 expired:18:2", "resolve:0" },
		{ "bg2", "6=WHELM 18=WBAG", 1000, "expired:6:255 expired:18:255", "resolve:10" },
		{ "bg2", "6=WHELM 18=WBAG", 1000, "expired:6:256 expired:18:256", "resolve:10" },
		{ "bg2", "6=WHELM 18=WBAG", 1000, "expired:6:289 expired:18:289", "resolve:10" },
		{ "bg2", "6=WHELM 18=WBAG", 1000, "-", "check:9999" },
		{ "bg2", "6=WHELM 18=WBAG", 1000, "expired:6:289", "check:33 check:34" },
		{ "bg2", "6=WHELM 18=WBAG", 1000, "expired:6:289", "check:35" },
		{ "bg2", "6=WHELM 18=WBAG", 1000, "expired:6:255", "check:0" },
		{ "bg2", "6=WHELM 18=WBAG", 1000, "expired:6:256", "check:0" },
		// what a fighter cannot use
		{ "bg2", "1=WARMOR 7=WRING 20=WBAG", 1000, "stat:232:1", "usable" },
		{ "bg2", "18=WARMOR", 1000, "stat:232:1", "usable" },
		// dropping
		{ "bg2", "18=WDART*1 20=WDART*2", 1000, "flags:18:40 flags:20:40", "dropall:WDART dropall:WBAG" },
		{ "bg2", "7=WRING 10=FIST 18=WBAG 34=WBROKEN 35=WSWORD", 1000, "flags:7:8 stat:45:250", "dropall:-" },
		{ "bg2", "-", 1000, "stat:45:250", "dropall:-" },
		{ "bg2", "-", 1000, "-", "dropall:-" },
		// destroying and counting
		{ "bg2", "10=FIST 18=WDART*5 20=WDART*5 21=WSWORD 22=WTWOHAN", 1000, "-", "count:WDART:1 count:WDART:0 count:WSWORD:1 count:-:0 count:-:1 count:WBAG:1" },
		// copies
		{ "bg2", "7=WRING 18=WDART*5 35=WBROKEN 36=WDAGGER*2", 1000, "set:1:1:1", "copy look" },
		{ "bg2", "7=WRING 9=WSHIELD 18=WDART*5 34=WSWORD 35=WBROKEN 36=WDAGGER*2", -1, "-", "copy look" },
		{ "bg2", "9=WTWOHAN 35=WBROKEN", 1000, "-", "copy" },
		{ "iwd2", "42=WSWORD 43=WBROKEN 44=WSHIELD 45=WDAGGER*2", -1, "-", "copy" },
		// abilities of what is worn
		{ "bg2", "0=WWAND 15=WWAND 18=WWAND 35=WSWORD", 1000, "flags:0:1 usages:0:7/2/0", "list:0:9" },
		{ "bg2", "0=WWAND", 1000, "flags:0:1 usages:0:7/2/0", "list:0:1 list:0:2 list:1:1 list:0:0 list:2:0" },
		{ "bg2", "0=ZKNOWN", 1000, "flags:0:1 usages:0:7/2/0", "list:0:9" },
		{ "bg2", "0=ZKNOWN", 1000, "clear:0:1 usages:0:7/2/0", "list:0:9" },
		{ "bg2", "0=ZFREE", 1000, "flags:0:1 usages:0:7/2/0", "list:0:9" },
		// critical hits
		{ "bg2", "6=WHELM", 1000, "flags:6:40", "averts" },
		{ "bg2", "6=ZPLAIN", 1000, "-", "averts" },
		{ "bg2", "1=WARMOR", 1000, "flags:1:40", "averts" },
		{ "bg2", "1=ZTOGGLE", 1000, "-", "averts" },
		{ "bg2", "7=ZCHARM", 1000, "-", "averts" },
		{ "bg2", "7=ZCHARM", 1000, "flags:7:40", "averts" },
		{ "bg2", "7=WRING", 1000, "flags:7:40", "averts" },
		{ "bg2", "18=ZCHARM", 1000, "flags:18:40", "averts" },
		{ "bg2", "6=WHELM 7=ZCHARM", 1000, "flags:7:40", "averts" },
		// exclusions, with and without a slot
		{ "bg2", "6=WHELM 7=WRING 18=WBOOTS", 1000, "-", "equip:7 exclusion:-1 equip:6 exclusion:-1 equip:18 exclusion:-1 exclusion:7 exclusion:6 exclusion:20" },
		// what a thief can take
		{ "bg2", "18=WSWORD", 1000, "-", "steal" },
		{ "bg2", "18=WSWORD", 1000, "flags:18:40", "steal" },
		{ "bg2", "18=WSWORD", 1000, "flags:18:2", "steal" },
		{ "bg2", "36=WSWORD", 0, "-", "steal" },
		{ "bg2", "36=WSWORD", 1, "-", "steal" },
		{ "bg2", "6=WHELM", 1000, "-", "steal" },
		{ "bg2", "18=WQUEST", 1000, "-", "steal" },
		{ "bg2", "-", 1000, "-", "steal" },
		// charging and emptying
		{ "bg2", "0=WWAND 18=WWAND", 1000, "usages:0:1/0/0 usages:18:1/0/0", "recharge:2" },
		{ "bg2", "0=WWAND 18=WWAND", 1000, "usages:0:1/0/0 usages:18:1/0/0", "recharge:0" },
		{ "bg2", "0=WWAND 18=WWAND", 1000, "usages:0:1/2/0 usages:18:1/2/0", "recharge:2" },
		{ "bg2", "0=WWAND 18=WWAND", 1000, "usages:0:1/0/0 usages:18:1/0/0", "recharge:3" },
		{ "bg2", "0=WWAND 18=WWAND", 1000, "usages:0:1/0/0 usages:18:1/0/0", "recharge:9" },
		{ "bg2", "0=WWAND 18=WWAND", 1000, "usages:0:1/5/0 usages:18:1/5/0", "recharge:1" },
		{ "bg2", "18=WWAND", 1000, "usages:18:9/8/7", "deplete:0" },
		{ "bg2", "18=WWAND", 1000, "flags:18:100 usages:18:9/8/7", "deplete:1" },
		{ "bg2", "18=WSWORD", 1000, "usages:18:9/8/7", "deplete:0" },
		{ "bg2", "18=WSWORD", 1000, "usages:18:9/8/7", "deplete:1" },
		{ "bg2", "18=WSHIELD", 1000, "usages:18:9/8/7", "deplete:1" },
		{ "bg2", "18=WWAND", 1000, "flags:18:8 usages:18:9/8/7", "deplete:0" },
		{ "bg2", "18=WWAND", 1000, "clear:18:20 usages:18:9/8/7", "deplete:1" },
		// new items
		{ "bg2", "-", 1000, "-", "new:WWAND:-1/5/5:0 new:WDART:-1/5/5:2 new:WDART:7/5/6:0 new:WDART:0/5/6:0 new:NOSUCH:1/0/0:0" },
	};
	// cursed and undroppable things, which are equipped
	for (const char* game : { "bg2", "bg1" }) {
		cases.push_back({ game, "35=WSWORD", 0, "flags:35:40", "unequip:35 unequip:36:1" });
		cases.push_back({ game, "35=WSWORD", 0, "flags:35:1040", "unequip:35 unequip:35:1" });
		cases.push_back({ game, "18=WSWORD", 0, "flags:18:1040", "unequip:18" });
		cases.push_back({ game, "35=WSWORD", 0, "flags:35:48", "unequip:35:1" });
		cases.push_back({ game, "18=WSWORD", 0, "flags:18:48", "unequip:18" });
		cases.push_back({ game, "35=WSWORD", 0, "flags:35:1048", "unequip:35" });
	}
	for (const auto& one : std::vector<std::pair<const char*, const char*>> { { "40", "drop:35" }, { "48", "drop:35" }, { "48", "drop:35:8" }, { "1040", "drop:35" }, { "40", "drop:35:100" }, { "140", "drop:35:100" }, { "40", "drop:10" }, { "40", "drop:34" }, { "40", "drop:20" }, { "40", "drop:99" }, { "40", "drop:-1" } }) {
		cases.push_back({ "bg2", "7=WRING 10=FIST 18=WBAG 34=WBROKEN 35=WSWORD", 0, std::string("flags:7:8 flags:35:") + one.first, one.second });
	}
	for (const char* step : { "destroy:WDART:0:7", "destroy:WDART:0:5", "destroy:WDART:0:0", "destroy:WDART:0:99", "destroy:-:200:0", "destroy:-:0:0", "destroy:WBAG:0:0" }) {
		cases.push_back({ "bg2", "10=FIST 18=WDART*5 20=WDART*5 21=WSWORD 22=WTWOHAN", 1000, "-", step });
	}
	Carrying(s, cases, [](const Actor* who) { return fmt::format(" encumbrance {}", who->BaseStats[IE_ENCUMBRANCE]); });
}

// ---- T663: what is asked about an item, with the inputs of items_tests.blood ----

// UseCharge. An item with one magic ability (kind 3, location 3), then one with four abilities, of which the third is the first for melee and the fourth is a bow, each with one charge in the file and its own depletion (0 to 3), then one without abilities.
// "stack charges depletion ability a/b/c = answer without use, answer with use a/b/c": charges and depletion are those of the file, "-" for the other two items.
static void AskedCharges(Section& s)
{
	const auto line = [&](const Item& item, const std::string& title, int which, std::array<ieWord, CHARGE_COUNTERS> counters) {
		const std::string before = fmt::format("{}/{}/{}", counters[0], counters[1], counters[2]);
		const int peek = item.UseCharge(counters, which, false);
		const int use = item.UseCharge(counters, which, true);
		s.Line("{} {} {} = {} {} {}/{}/{}", title, which, before, peek, use, counters[0], counters[1], counters[2]);
	};
	const auto set = [](ITMExtHeader& header, int kind, int location, int charges, int depletion) {
		header.AttackType = ieByte(kind);
		header.Location = ieByte(location);
		header.Charges = ieWord(charges);
		header.ChargeDepletion = ieWord(depletion);
	};
	for (const int stack : { 0, 20 }) {
		for (const int charges : { 5, 0 }) {
			for (const int depletion : { 0, 1, 2, 3 }) {
				Item item;
				item.MaxStackAmount = ieWord(stack);
				item.extHeaders = std::vector<ITMExtHeader>(1);
				set(item.extHeaders[0], 3, 3, charges, depletion);
				for (const int before : { 2, 1, 0 }) line(item, fmt::format("{} {} {}", stack, charges, depletion), 0, { ieWord(before), 8, 9 });
			}
		}
		Item item;
		item.MaxStackAmount = ieWord(stack);
		item.extHeaders = std::vector<ITMExtHeader>(4);
		set(item.extHeaders[0], 3, 3, 1, 0);
		set(item.extHeaders[1], 3, 3, 1, 1);
		set(item.extHeaders[2], 1, 1, 1, 2);
		set(item.extHeaders[3], 4, 1, 1, 3);
		for (int which = -2; which < 5; ++which) line(item, fmt::format("{} -", stack), which, { 1, 1, 1 });
	}
	const Item bare;
	for (int which = -2; which < 3; ++which) line(bare, "0 -", which, { 2, 3, 4 });
}

// An effect on the one who asks: opcode, resource, source, the parameters 1 to 3, IsVariable, timing (11 has ended). 180 is CantUseItem, 181 CantUseItemType and 319 Usability:ItemUsability, which only bg2 of these games has.
struct Ban {
	int opcode;
	const char* resource;
	const char* source;
	int64_t first;
	int second;
	int third;
	int variable;
	int timing;
};

static void Banned(Actor* who, const std::vector<Ban>& bans)
{
	who->fxqueue = EffectQueue();
	who->fxqueue.SetOwner(who);
	for (const Ban& ban : bans) {
		auto fx = std::make_unique<Effect>();
		fx->Opcode = ieDword(ban.opcode);
		fx->Resource = ResRef(ban.resource);
		fx->SourceRef = ResRef(ban.source);
		fx->Parameter1 = ieDword(ban.first);
		fx->Parameter2 = ieDword(ban.second);
		fx->Parameter3 = ieDword(ban.third);
		fx->IsVariable = ieWord(ban.variable);
		fx->TimingMode = ieWord(ban.timing);
		who->fxqueue.AddEffect(std::move(fx));
	}
}

// "opcode:resource:source:parameters 1 to 3:IsVariable:timing"
static std::string BansText(const std::vector<Ban>& bans)
{
	std::string text;
	for (const Ban& ban : bans) text += fmt::format("{}{}:{}:{}:{}:{}:{}:{}:{}", text.empty() ? "" : ",", ban.opcode, *ban.resource ? ban.resource : "-", *ban.source ? ban.source : "-", ban.first, ban.second, ban.third, ban.variable, ban.timing);
	return text.empty() ? "-" : text;
}

// "game effects = the text of Actor::Disabled for WSWORD of the type 20", -1 for none
static void AskedBans(Section& s)
{
	const Ban item { 180, "wsword", "", 11, 0, 0, 0, 0 };
	const Ban type { 181, "", "", 12, 20, 0, 0, 0 };
	const Ban use { 319, "", "wsword", 0, 0, 1, 13, 0 };
	const auto ended = [](Ban ban) {
		ban.timing = 11;
		return ban;
	};
	const std::vector<std::vector<Ban>> cases {
		{},
		{ item },
		{ type },
		{ use },
		{ use, type, item },
		{ use, type },
		{ { 180, "WBOW", "", 11, 0, 0, 0, 0 } },
		{ { 180, "WBOW", "wsword", 11, 0, 0, 0, 0 } },
		{ { 181, "wsword", "", 12, 21, 0, 0, 0 } },
		{ { 319, "wsword", "WBOW", 0, 0, 1, 13, 0 } },
		{ { 319, "", "wsword", 0, 0, 0, 13, 0 } },
		{ { 319, "", "wsword", 0, 0, 2, 13, 0 } },
		{ ended(item) },
		{ ended(type) },
		{ ended(use) },
		{ { 180, "wsword", "", -1, 0, 0, 0, 0 }, type },
	};
	for (const char* game : { "bg1", "bg2", "how", "iwd2", "pst" }) {
		InGame(game, {}, [&](Map* map) {
			Actor* who = Member(map);
			for (const auto& bans : cases) {
				Banned(who, bans);
				s.Line("{} {} = {}", game, BansText(bans), int32_t(who->Disabled(ResRef("WSWORD"), 20)));
			}
		});
	}
}

// Someone of class 2 without a kit, lawful good, with level 5 and all abilities 10. These stats are only the modified ones.
static bool CanUse(Actor* who, const Item& item, const StatValues& stats)
{
	Put(who, { { IE_CLASS, 2 }, { IE_KIT, 0 }, { IE_MC_FLAGS, 0 }, { IE_LEVEL, 5 }, { IE_CLASSLEVELSUM, 5 }, { IE_STREXTRA, 0 }, { IE_CANUSEANYITEM, 0 }, { IE_ALIGNMENT, 0x11 } });
	for (const int ability : { IE_STR, IE_DEX, IE_CON, IE_INT, IE_WIS, IE_CHR }) Put(who, { { ability, 10 } });
	for (const auto& stat : stats) who->Modified[stat.first] = ieDword(stat.second);
	return who->Unusable(&item) == HCStrings::count;
}

static std::string StatsText(const StatValues& stats)
{
	std::string text;
	for (const auto& stat : stats) text += fmt::format("{}{}:{}", text.empty() ? "" : ",", stat.first, stat.second);
	return text.empty() ? "-" : text;
}

// An item with the name WSWORD, this usability (hexadecimal) and this lowest level: "game effects usability level = can he use it (CanUse), and with IE_CANUSEANYITEM"
static void AskedPermits(Section& s)
{
	const std::vector<std::vector<Ban>> cases {
		{},
		{ { 319, "", "wsword", 0, 0, 0, 0, 0 } },
		{ { 319, "", "WSWORD", 0, 0, 2, 0, 0 } },
		{ { 319, "", "WSWORD", 0, 0, 1, 0, 0 } },
		{ { 319, "", "WBOW", 0, 0, 0, 0, 0 } },
		{ { 319, "", "WBOW", 0, 0, 1, 0, 0 } },
		{ { 319, "", "WSWORD", 0, 0, 0, 0, 11 } },
	};
	for (const char* game : { "bg1", "bg2", "how", "iwd2", "pst" }) {
		InGame(game, {}, [&](Map* map) {
			Actor* who = Member(map);
			for (const auto& bans : cases) {
				Banned(who, bans);
				for (const auto& wanted : std::vector<std::pair<ieDword, int>> { { 0, 5 }, { 0xffffffff, 5 }, { 0xffffffff, 6 } }) {
					Item item;
					item.Name = ResRef("WSWORD");
					item.UsabilityBitmask = wanted.first;
					item.MinLevel = ieByte(wanted.second);
					const bool plain = CanUse(who, item, {});
					s.Line("{} {} {:x} {} = {} {}", game, BansText(bans), wanted.first, wanted.second, int(plain), int(CanUse(who, item, { { IE_CANUSEANYITEM, 1 } })));
				}
			}
		});
	}
}

// An item with this name that asks for level, STR/extra strength, DEX, CON, INT, WIS and CHR: "game name level STR/extra DEX CON INT WIS CHR stats = can he use it (CanUse)".
// WTWOHAN and WSCROLL have 1 in itemabil.2da of iwd2, WSWORD has 0 and WBOW no row.
static void AskedMinimums(Section& s)
{
	struct Case {
		std::array<int, 8> wants;
		StatValues stats;
	};
	std::vector<Case> cases {
		{ { 5, 0, 0, 0, 0, 0, 0, 0 }, {} },
		{ { 6, 0, 0, 0, 0, 0, 0, 0 }, {} },
		{ { 6, 0, 0, 0, 0, 0, 0, 0 }, { { IE_LEVEL, 6 }, { IE_CLASSLEVELSUM, 6 } } },
		{ { 0, 18, 50, 0, 0, 0, 0, 0 }, { { IE_STR, 18 }, { IE_STREXTRA, 50 } } },
		{ { 0, 18, 51, 0, 0, 0, 0, 0 }, { { IE_STR, 18 }, { IE_STREXTRA, 50 } } },
		{ { 0, 17, 51, 0, 0, 0, 0, 0 }, { { IE_STR, 18 }, { IE_STREXTRA, 50 } } },
		{ { 0, 18, 51, 0, 0, 0, 0, 0 }, { { IE_STR, 19 }, { IE_STREXTRA, 50 } } },
		{ { 0, 17, 51, 0, 0, 0, 0, 0 }, { { IE_STR, 17 }, { IE_STREXTRA, 50 } } },
	};
	const std::vector<std::pair<int, int>> abilities { { 1, IE_STR }, { 3, IE_DEX }, { 4, IE_CON }, { 5, IE_INT }, { 6, IE_WIS }, { 7, IE_CHR } };
	for (const auto& ability : abilities) {
		std::array<int, 8> wants {};
		wants[ability.first] = 10;
		cases.push_back({ wants, {} });
		wants[ability.first] = 11;
		cases.push_back({ wants, {} });
		StatValues others;
		for (const auto& other : abilities) {
			if (other != ability) others.emplace_back(other.second, 25);
		}
		cases.push_back({ wants, others });
		cases.push_back({ wants, { { ability.second, 11 } } });
	}
	const auto line = [&](Actor* who, const char* game, const char* name, const Case& one) {
		const auto& w = one.wants;
		Item item;
		item.Name = ResRef(name);
		item.MinLevel = ieByte(w[0]);
		item.MinStrength = ieByte(w[1]);
		item.MinStrengthBonus = ieByte(w[2]);
		item.MinDexterity = ieByte(w[3]);
		item.MinConstitution = ieByte(w[4]);
		item.MinIntelligence = ieByte(w[5]);
		item.MinWisdom = ieByte(w[6]);
		item.MinCharisma = ieByte(w[7]);
		s.Line("{} {} {} {}/{} {} {} {} {} {} {} = {}", game, name, w[0], w[1], w[2], w[3], w[4], w[5], w[6], w[7], StatsText(one.stats), int(CanUse(who, item, one.stats)));
	};
	for (const char* game : { "bg1", "bg2", "how", "iwd2", "pst" }) {
		InGame(game, {}, [&](Map* map) {
			Actor* who = Member(map);
			for (const Case& one : cases) line(who, game, "WTWOHAN", one);
			// a level and a wisdom that are too high
			for (const char* name : { "wscroll", "WSWORD", "WBOW", "00AX2H94" }) {
				line(who, game, name, cases[1]);
				line(who, game, name, { { 0, 0, 0, 0, 0, 0, 11, 0 }, {} });
			}
		});
	}
}

// CheckUsability of an item of this type and with these bits for classes and kits (hexadecimal): "game type classes kits stats = can he use it". The race is 1, he is lawful good, and all that is not named is 0. The classes of a dual class come from CreateDerivedStats.
static void AskedClasses(Section& s)
{
	struct Case {
		int type;
		ieDword classes;
		ieDword kits;
		StatValues stats;
	};
	const auto lines = [&](const char* game, const std::vector<Case>& cases) {
		InGame(game, {}, [&](Map* map) {
			Actor* who = Member(map);
			for (const Case& one : cases) {
				NoLevels(who);
				Put(who, { { IE_CLASS, 0 }, { IE_KIT, 0 }, { IE_MC_FLAGS, 0 }, { IE_LEVEL, 0 }, { IE_LEVEL2, 0 }, { IE_LEVEL3, 0 }, { IE_MAGICDEVICE, 0 }, { IE_FACTION, 0 }, { IE_SPECIFIC, 0 }, { IE_CHR, 10 }, { IE_RACE, 1 }, { IE_ALIGNMENT, 0x11 } });
				Put(who, one.stats);
				if (game == std::string("bg2")) {
					who->CreateDerivedStats();
					who->Modified = who->BaseStats;
				}
				Item item;
				item.ItemType = ieWord(one.type);
				item.UsabilityBitmask = one.classes;
				item.KitUsability = one.kits;
				s.Line("{} {} {:x} {:x} {} = {}", game, one.type, one.classes, one.kits, StatsText(one.stats), int((who->*Get(UsabilityOf()))(&item) == HCStrings::count));
			}
		});
	};

	// paladin 64, sorcerer 512, wizard 1024, cleric 4; the kits Mystra 4, evoker 0x800, Ilmater 0x8000. Types: wand 35, scroll 11, sword 20
	const auto third = [](std::initializer_list<int> levels, int kit, int skill = 0) {
		StatValues stats { { IE_CLASS, 7 } };
		for (const int level : levels) stats.emplace_back(level, 3);
		if (kit) stats.emplace_back(IE_KIT, kit);
		if (skill) stats.emplace_back(IE_MAGICDEVICE, skill);
		return stats;
	};
	const int paladin = IE_LEVELPALADIN;
	const int sorcerer = IE_LEVELSORCERER;
	const int wizard = IE_LEVELMAGE;
	const int cleric = IE_LEVELCLERIC;
	std::vector<Case> cases {
		{ 20, 0, 0, third({ paladin }, 0) },
		{ 20, 64, 0, third({ paladin }, 0) },
		{ 20, 64, 0, third({ paladin, sorcerer }, 0) },
		{ 20, 64 | 512, 0, third({ paladin, sorcerer }, 0) },
		{ 20, 0, 4, third({ paladin }, 4) },
		{ 20, 0, 1, third({ paladin }, 4) },
		{ 20, 512, 4, third({ paladin, sorcerer }, 4) },
		{ 20, 64, 4, third({ paladin, sorcerer }, 4) },
		{ 20, 1024, 0x800, third({ wizard, cleric }, 0x8800) },
		{ 20, 1024, 0x8800, third({ wizard, cleric }, 0x8800) },
		{ 20, 1024 | 4, 0, third({ wizard, cleric }, 0x8800) },
		{ 20, 0, 0x80010000, third({ wizard, cleric }, 0x8800) },
		// Use Magic Device
		{ 35, 64, 4, third({ paladin }, 0, 1) },
		{ 11, 64, 4, third({ paladin }, 0, 1) },
		{ 20, 64, 4, third({ paladin }, 0, 1) },
		{ 35, 64, 4, third({ paladin }, 0) },
		{ 11, 64, 4, third({ paladin }, 0) },
		{ 35, 64, 4, third({ paladin }, 4, 1) },
		{ 35, 64, 4, third({ paladin }, 1, 1) },
	};
	lines("iwd2", cases);

	// fighter 0x800, thief 0x400000, both at once 0x20000; the kit 1 is one of the fighters
	const auto classes = [](int cls, int kit, int flags, int first, int second) {
		return StatValues { { IE_CLASS, cls }, { IE_KIT, kit }, { IE_MC_FLAGS, flags }, { IE_LEVEL, first }, { IE_LEVEL2, second } };
	};
	const ieDword fighter = 0x800;
	const ieDword thief = 0x400000;
	const ieDword both = 0x20000;
	const int was = MC_WAS_FIGHTER;
	lines("bg2", {
			     { 20, 0, 0, classes(2, 0, 0, 5, 0) },
			     { 20, fighter, 0, classes(2, 0, 0, 5, 0) },
			     { 20, thief, 0, classes(2, 0, 0, 5, 0) },
			     { 20, 0, 1, classes(2, 1, 0, 5, 0) },
			     { 20, 0, 0xf0, classes(2, 1, 0, 5, 0) },
			     { 20, 0, 1, classes(2, 0, 0, 5, 0) },
			     { 20, both, 0, classes(9, 0, 0, 5, 5) },
			     { 20, fighter | thief, 0, classes(9, 0, 0, 5, 5) },
			     { 20, thief, 0, classes(9, 1, was, 5, 3) },
			     { 20, fighter | both, 0, classes(9, 1, was, 5, 3) },
			     { 20, 0, 1, classes(9, 1, was, 5, 3) },
			     { 20, both, 0, classes(9, 1, was, 5, 6) },
			     { 20, thief, 0, classes(9, 1, was, 5, 6) },
			     { 20, 0, 1, classes(9, 1, was, 5, 6) },
		     });

	// the third value is the faction, or the person
	std::vector<Case> persons;
	for (const auto& one : std::vector<std::array<int, 3>> { { 0, 0, 0x1000 }, { 0, 0, 0x4000 }, { 2, 0, 0x4000 }, { 2, 0, 0x1000 }, { 2, 0, 0x40000000 }, { 0, 2, 0x40000000 }, { 0, 3, 0x40000000 }, { 0, 3, 0x800000 }, { 4, 0, 0x4000 }, { 99, 99, 0x40004000 } }) {
		persons.push_back({ 20, ieDword(one[2]), 0, { { IE_CLASS, 2 }, { IE_FACTION, one[0] }, { IE_SPECIFIC, one[1] } } });
	}
	lines("pst", persons);
}

// bg2, GetItemSlotInfo. The slots 1 to 4 have WWAND 7/8/9, FOUR 4/5/6 (WDART with its ability four times), NOTHING without a file and WRING. The quick items are the slots 1, 2, 0, 3 and none with the abilities 1, 0, 0, 0 and none.
// "slot n ability = SlotInfoLine", then "button n", then the same after he has no ability chosen, and without PCStats
static void AskedSlots(Section& s)
{
	std::string four = WorldItem("wdart");
	const size_t start = At(four, 0x64);
	const std::string ability = four.substr(start, 0x38);
	if (four.size() != start + 0x38) Fail(__LINE__);
	for (int i = 0; i < 3; ++i) four += ability;
	InGame("bg2", { { "four.itm", Patched(four, 0x68, 4, 2) } }, [&](Map* map) {
		Actor* who = Member(map);
		Wear(who, "-");
		auto& slots = who->inventory.*Get(SlotsOf());
		const std::vector<std::pair<const char*, std::array<ieWord, CHARGE_COUNTERS>>> things { { "WWAND", { 7, 8, 9 } }, { "FOUR", { 4, 5, 6 } }, { "NOTHING", { 1, 1, 1 } }, { "WRING", { 1, 1, 1 } } };
		for (size_t i = 0; i < things.size(); ++i) {
			slots[i + 1] = ItemOf(things[i].first);
			slots[i + 1]->Usages = things[i].second;
		}
		const auto info = [&](int which, int header) {
			ItemExtHeader made {};
			who->GetItemSlotInfo(&made, which, header);
			return SlotInfoLine(made);
		};
		who->PCStats->QuickItemSlots = { 1, 2, 0, 3, 0xffff };
		who->PCStats->QuickItemHeaders = { 1, 0, 0, 0, 0xffff };
		for (const auto& one : std::vector<std::pair<int, int>> { { 1, 0 }, { 1, 1 }, { 1, 2 }, { 0, 0 }, { 3, 0 }, { 4, 0 }, { 2, 2 }, { 2, 3 }, { 2, 4 } }) s.Line("slot {} {} = {}", one.first, one.second, info(one.first, one.second));
		const std::array<int, 5> buttons { ACT_QSLOT1, ACT_QSLOT2, ACT_QSLOT3, ACT_QSLOT4, ACT_QSLOT5 };
		for (size_t i = 0; i < buttons.size(); ++i) s.Line("button {} = {}", i, info(buttons[i], -1));
		who->PCStats->QuickItemHeaders.fill(0xffff);
		s.Line("no ability chosen, button 0 = {}", info(ACT_QSLOT1, -1));
		who->PCStats.reset();
		s.Line("nobody, button 0 = {}", info(ACT_QSLOT1, -1));
		s.Line("nobody, slot 1 0 = {}", info(1, 0));
	});
}

// An effect whose values for GetEffectBlock are all others
static std::unique_ptr<Effect> BlockEffect(int opcode, int target)
{
	auto fx = std::make_unique<Effect>();
	fx->Opcode = ieDword(opcode);
	fx->Target = ieDword(target);
	fx->CasterLevel = 3;
	fx->Projectile = 44;
	fx->SourceFlags = 0xff;
	fx->InventorySlot = 9;
	fx->Pos = Point(1, 2);
	fx->Parameter1 = ieDword(opcode + 100);
	// as the file of an item gives them
	fx->SourceType = 1;
	fx->SourceRef = ResRef("WSWORD");
	return fx;
}

static std::string BlockText(const Effect& fx)
{
	return fmt::format("{}:{} {} {} {} {:x} {} {} {} {},{} {}", fx.Opcode, fx.Target, Id(fx.CasterID), fx.CasterLevel, fx.Projectile, fx.SourceFlags, fx.SourceType, Text(fx.SourceRef), fx.InventorySlot, fx.Pos.x, fx.Pos.y, fx.Parameter1);
}

// GetEffectBlock of an item with the equipping effects 20:1 and 21:2 (opcode:target), the melee ability 30:2 31:1 32:3 33:1 34:0 with the recharge flags 20801, and the magic one 40:2 with the flags 5; in "bg2 own" ITEM_CASTERLEVEL is 7 in miscrule.2da.
// "game ability slot projectile x,y = what is left for the target; own: all effects of the ability afterwards, as C++ changes them in place", events. Effects are "opcode:target caster level projectile flags type source slot place parameter 1".
// Then "game opcode target = ..." for an item with one equipping effect whose target the engine can change.
static void AskedEffects(Section& s)
{
	const auto line = [&](Actor* who, const Item& item, const std::string& title, int which, int slot, int pro, const Point& place) {
		Events();
		const EffectQueue queue = item.GetEffectBlock(who, place, which, slot, ieDword(pro));
		std::string left;
		auto iter = queue.GetFirstEffect();
		while (const Effect* fx = queue.GetNextEffect(iter)) left += (left.empty() ? "" : "; ") + BlockText(*fx);
		std::string own;
		if (which < int(item.extHeaders.size())) {
			for (const auto& fx : which < 0 ? item.equipping_features : item.extHeaders[which].features) own += (own.empty() ? "" : "; ") + BlockText(*fx);
		}
		s.Line("{} = {} own: {}{}", title, left.empty() ? "-" : left, own.empty() ? "-" : own, Events());
	};
	for (const std::string title : { "bg2", "bg2 own", "iwd2", "pst" }) {
		Files files;
		if (title == "bg2 own") files["miscrule.2da"] = Table("0\n VALUE\nDEFAULT_AC 10\nITEM_CASTERLEVEL 7\n");
		InGame(title.substr(0, title.find(' ')), files, [&](Map* map) {
			Actor* who = Member(map);
			const auto ask = [&](int which, int slot, int pro, const Point& place) {
				Item item;
				item.Name = ResRef("WSWORD");
				item.WieldColor = 0xffff;
				item.extHeaders = std::vector<ITMExtHeader>(2);
				item.extHeaders[0].AttackType = item.extHeaders[0].Location = 1;
				item.extHeaders[0].RechargeFlags = 0x20801;
				item.extHeaders[1].AttackType = item.extHeaders[1].Location = 3;
				item.extHeaders[1].RechargeFlags = 5;
				for (const auto& one : std::vector<std::pair<int, int>> { { 20, 1 }, { 21, 2 } }) item.equipping_features.push_back(BlockEffect(one.first, one.second));
				for (const auto& one : std::vector<std::pair<int, int>> { { 30, 2 }, { 31, 1 }, { 32, 3 }, { 33, 1 }, { 34, 0 } }) item.extHeaders[0].features.push_back(BlockEffect(one.first, one.second));
				item.extHeaders[1].features.push_back(BlockEffect(40, 2));
				line(who, item, fmt::format("{} {} {} {} {},{}", title, which, slot, pro, place.x, place.y), which, slot, pro, place);
			};
			ask(0, 7, 55, Point(700, 900));
			ask(1, -1, 6, Point(3, 4));
			ask(-1, 3, 0, Point(600, 900));
			ask(2, 3, 0, Point(600, 900));
		});
	}
	// Sequencer:Activate is 258 in bg2, and SummonCreature2 is 259 in how and iwd2
	for (const char* game : { "bg2", "how", "iwd2" }) {
		InGame(game, {}, [&](Map* map) {
			Actor* who = Member(map);
			for (const int opcode : { 258, 259 }) {
				for (const int target : { 1, 3 }) {
					Item item;
					item.WieldColor = 0xffff;
					item.equipping_features.push_back(BlockEffect(opcode, target));
					line(who, item, fmt::format("{} {} {}", game, opcode, target), -1, 3, 0, Point(600, 900));
				}
			}
		});
	}
}

// "opcode:target parameters 1 to 3 timing lowest/highest probability place type source" of the equipping effects of an item
static std::string BonusText(const std::string& name)
{
	const Item* item = gamedata->GetItem(ResRef(name), true);
	if (!item) Fail(__LINE__);
	std::string text = fmt::format("proficiency {}", item->WeaProf);
	for (const auto& fx : item->equipping_features) {
		text += fmt::format("; {}:{} {} {} {} {} {}/{} {},{} {} {}", fx->Opcode, fx->Target, int32_t(fx->Parameter1), int32_t(fx->Parameter2), int32_t(fx->Parameter3), fx->TimingMode, fx->ProbabilityRangeMin, fx->ProbabilityRangeMax, fx->Pos.x, fx->Pos.y, fx->SourceType, Text(fx->SourceRef));
	}
	return text;
}

// Copies of WSWORD with names that give them a bonus: "game name = BonusText". C++ has read zzweaps.2da before, with the items of the demo. In pst ZZ05WE is pst.itm of the tests, whose version has no bonus.
static void AskedBonuses(Section& s)
{
	const std::vector<std::string> names { "ZZ05WE", "ZZ14WE", "ZZ20WE", "ZZ39WE", "ZZ56WE", "ZZ65WE", "ZZR7WE", "ZZN1WE", "ZZJ9WE", "ZZ_9WE", "zzr5we", "ZZR12", "ZZRWE" };
	for (const std::string game : { "bg1", "bg2", "how", "iwd2", "pst" }) {
		Files files;
		for (std::string name : names) {
			for (char& c : name) c = char(::tolower(int(c)));
			files[name + ".itm"] = WorldItem("wsword");
		}
		if (game == "pst") files["zz05we.itm"] = ReadAll(RepoPath(formats + "itm/pst.itm"));
		InGame(game, files, [&](Map*) {
			s.Line("{} WSWORD = {}", game, BonusText("WSWORD"));
			for (const auto& name : names) s.Line("{} {} = {}", game, name, BonusText(name));
		});
	}
}

// ---- T609: stores, with the inputs of stores_tests.blood ----

// "ITM V1" of the type 0 with the weight 3, a lore of 10 and no names but the numbers 0. The abilities are magic with one empty effect, { charges, recharge flags }.
static std::string TradeItem(int stack, const std::vector<std::pair<int, int>>& abilities)
{
	std::string bytes(0x72 + abilities.size() * 0x38 + 48, 0);
	bytes.replace(0, 8, "ITM V1  ");
	bytes = Patched(Patched(Patched(Patched(bytes, 0x18, 4), 0x38, stack, 2), 0x42, 10, 2), 0x4c, 3);
	bytes = Patched(Patched(Patched(bytes, 0x64, 0x72), 0x68, uint32_t(abilities.size()), 2), 0x6a, uint32_t(0x72 + abilities.size() * 0x38));
	for (size_t i = 0; i < abilities.size(); ++i) {
		const size_t place = 0x72 + i * 0x38;
		// without an effect an ability has no charges
		bytes = Patched(Patched(Patched(Patched(bytes, place, 3, 1), place + 0x1e, 1, 2), place + 0x22, abilities[i].first, 2), place + 0x26, abilities[i].second);
	}
	return bytes;
}

// ZZBOW has no abilities. ZZROD has one with 10 charges and one with 5, which a store fills up. ZZARROW is a stack of 20. ZZNONE is WRING without the identified name, ZZOTHER without the other one. ZZBAG and ZZINNER are WBAG. ZZGONE has no file.
static Files TradedItems()
{
	return {
		{ "zzbow.itm", TradeItem(0, {}) },
		{ "zzrod.itm", TradeItem(0, { { 10, 0 }, { 5, IE_ITEM_RECHARGE } }) },
		{ "zzarrow.itm", TradeItem(20, { { 0, 0 } }) },
		{ "zznone.itm", ItemWith("wring", { { 0x0c, 0xffffffff, 4 } }) },
		{ "zzother.itm", ItemWith("wring", { { 0x08, 0xffffffff, 4 } }) },
		{ "zzbag.itm", WorldItem("wbag") },
		{ "zzinner.itm", WorldItem("wbag") },
		{ "nobag.itm", WorldItem("wbag") },
	};
}

static std::unique_ptr<CREItem> Piece(const char* name, const std::array<ieWord, CHARGE_COUNTERS>& usages, int stack = 0, ieDword flags = IE_INV_ITEM_IDENTIFIED, int weight = 3)
{
	std::unique_ptr<CREItem> item(ItemOf(name));
	item->Usages = usages;
	item->MaxStackAmount = stack;
	item->Flags = flags;
	item->Weight = weight;
	return item;
}

// An entry of a stock as a file gives it, with the weight -1. The largest stack is that of ZZARROW or 0.
struct Offer {
	const char* name;
	std::array<ieWord, CHARGE_COUNTERS> usages;
	int stock;
	int supply;
	ieDword flags;
};

static std::unique_ptr<Store> Shop(int type, ieDword flags, const std::vector<Offer>& offers)
{
	auto store = std::make_unique<Store>();
	store->Type = StoreType(type);
	store->Flags = StoreActionFlags(flags);
	for (const Offer& offer : offers) {
		const auto piece = Piece(offer.name, offer.usages, offer.name == std::string("ZZARROW") ? 20 : 0, offer.flags, -1);
		auto entry = new STOItem(piece.get());
		entry->AmountInStock = offer.stock;
		entry->InfiniteSupply = offer.supply;
		store->items.push_back(entry);
	}
	return store;
}

// Gives an entry the trigger !True()
static void HideOffer(Store& store, int entry)
{
	auto condition = MakeHolder<Condition>();
	condition->triggers.push_back(GenerateTrigger("!True()"));
	store.items[entry]->triggers = std::move(condition);
	store.HasTriggers = true;
}

// The file of a store without names, drinks and cures
static std::string ShopFile(const char* version, int type, ieDword flags, int lore, const std::vector<Offer>& offers, int trigger = 0)
{
	const bool third = version == std::string("V9.0");
	std::string bytes(third ? 240 : 156, 0);
	bytes.replace(0, 8, std::string("STOR") + version);
	bytes = Patched(Patched(Patched(Patched(Patched(bytes, 8, type), 0x10, flags), 0x34, uint32_t(bytes.size())), 0x38, uint32_t(offers.size())), 0x3c, lore);
	for (const Offer& offer : offers) {
		// the expiry of 9 does not come into the store
		bytes += FileItem(offer.name, 9, { offer.usages[0], offer.usages[1], offer.usages[2] }, offer.flags) + Number(offer.stock) + Number(offer.supply);
		if (version == std::string("V1.1")) bytes += Number(&offer == &offers.back() ? trigger : 0) + std::string(56, 0);
	}
	return bytes;
}

// bg2, AcceptableItemType of a store that buys the kinds 7 and 9. "type of the store, its flags, kind and flags of the item, 1 if the party has it, SELLABLE_CRITS_NO_CONV = actions" (flags and actions hexadecimal)
static void TradingAccepts(Section& s)
{
	struct Case {
		int type;
		ieDword store;
		ieDword kind;
		ieDword item;
		bool party;
		bool feature;
	};
	const ieDword known = IE_INV_ITEM_IDENTIFIED;
	const ieDword plain = known | IE_INV_ITEM_DESTRUCTIBLE;
	const ieDword critical = IE_INV_ITEM_CRITICAL;
	const ieDword stolen = IE_INV_ITEM_STOLEN;
	const ieDword stuck = IE_INV_ITEM_UNDROPPABLE;
	const ieDword both = 3;
	const ieDword fence = 0x1000;
	const ieDword crits = 0x8000;
	InGame("bg2", {}, [&](Map*) {
		for (const Case& one : std::vector<Case> {
			     { 0, both, 7, plain, true, false },
			     { 0, both, 7, plain & ~known, true, false },
			     { 0, both, 7, plain | IE_INV_ITEM_UNSTEALABLE, true, false },
			     { 0, both, 7, plain | stuck, true, false },
			     { 0, both, 7, (plain | stuck) & ~known, true, false },
			     { 0, both, 7, known, true, false },
			     { 0, 1, 7, plain, true, false },
			     { 0, 2, 7, plain, true, false },
			     { 0, 0, 7, plain, true, false },
			     { 0, both, 8, plain, true, false },
			     { 0, both, 8, plain, false, false },
			     { 0, both, 9, plain, true, false },
			     { 0, both, 7, plain | stolen, true, false },
			     { 0, both | fence, 7, plain | stolen, true, false },
			     { 0, both, 7, plain | critical, true, false },
			     { 0, both | crits, 7, plain | critical, true, false },
			     { 0, both, 7, plain | critical, true, true },
			     { 0, both, 7, plain | critical | IE_INV_ITEM_CONVERSABLE, true, true },
			     { 0, 1, 7, plain | critical, true, true },
			     { 0, both, 7, known | critical, true, true },
			     { 0, both, 7, plain | critical | stolen, true, true },
			     { 0, both, 8, plain | critical, true, true },
			     { 0, both, 7, plain | critical | stuck, true, true },
			     { 0, both, 8, known | critical | stolen, false, false },
			     { 0, 1, 7, plain | critical, false, true },
			     { 3, both, 7, known, true, false },
			     { 4, both, 7, known | critical | stolen, true, false },
			     { 5, both, 7, known | critical | stolen, true, false },
			     { 6, both, 7, known | critical | stolen, true, false },
			     { 4, both, 8, plain, true, false },
			     { 4, 1, 7, plain | critical, true, true },
		     }) {
			const auto store = Shop(one.type, one.store, {});
			store->purchased_categories = { 7, 9 };
			if (one.feature)
				core->SetFeature(GFFlags::SELLABLE_CRITS_NO_CONV);
			else
				core->ClearFeature(GFFlags::SELLABLE_CRITS_NO_CONV);
			s.Line("{} {:x} {} {:x} {} {} = {:x}", one.type, one.store, one.kind, one.item, int(one.party), int(one.feature), uint32_t(store->AcceptableItemType(one.kind, one.item, one.party)));
		}
	});
}

// bg2, AddItem. A store with the flag 4000 has an endless ZZROD*9/9/0, 2 of ZZBOW and ZZARROW with this size and stock; "hidden" is an entry with the trigger !True(), -1 for none. The item is "name*charges:flags:largest stack:weight".
// "size stock hidden item = " and for each entry "NAME*charges:flags stock supply weight:largest stack". Then a store without flags, with a lore of 10 and the capacity 1 has a ZZROD*3/5/0, and gets two that it has to identify and to fill up.
static void TradingSales(Section& s)
{
	const auto stock = [](const Store& store) {
		std::string text;
		for (const STOItem* item : store.items) {
			text += fmt::format("{}{}*{}/{}/{}:{:x} {} {} {}:{}{}", text.empty() ? "" : "; ", Text(item->ItemResRef), item->Usages[0], item->Usages[1], item->Usages[2], item->Flags, item->AmountInStock, item->InfiniteSupply, item->Weight, item->MaxStackAmount, item->triggers ? ":t" : "");
		}
		return text;
	};
	const auto sold = [](const CREItem& item) { return fmt::format("{}*{}/{}/{}:{:x}:{}:{}", Text(item.ItemResRef), item.Usages[0], item.Usages[1], item.Usages[2], item.Flags, item.MaxStackAmount, item.Weight); };
	InGame("bg2", TradedItems(), [&](Map* map) {
		// C++ needs someone who looks at the store
		Member(map);
		const ieDword known = IE_INV_ITEM_IDENTIFIED;
		const auto line = [&](int size, int count, int hidden, std::unique_ptr<CREItem> item) {
			const auto store = Shop(0, 0x4000, { { "ZZROD", { 9, 9, 0 }, 1, -1, known }, { "ZZBOW", { 0, 0, 0 }, 2, 0, known }, { "ZZARROW", { ieWord(size), 0, 0 }, count, 0, known } });
			if (hidden >= 0) HideOffer(*store, hidden);
			const std::string title = sold(*item);
			store->AddItem(item.get());
			s.Line("{} {} {} {} = {}", size, count, hidden, title, stock(*store));
		};
		for (const auto& one : std::vector<std::array<int, 3>> { { 5, 2, 5 }, { 5, 2, 1 }, { 5, 2, 6 }, { 5, 2, 10 }, { 5, 2, 11 }, { 5, 2, 0 }, { 1, 2, 7 }, { 0, 2, 7 }, { 0, 2, 0 } }) line(one[0], one[1], -1, Piece("ZZARROW", { ieWord(one[2]), 0, 0 }, 20));
		line(5, 2, -1, Piece("ZZROD", { 1, 1, 0 }));
		line(5, 2, -1, Piece("ZZBOW", { 0, 0, 0 }));
		line(5, 2, -1, Piece("ZZGONE", { 4, 1, 0 }, 0, known, 7));
		line(5, 2, 2, Piece("ZZARROW", { 7, 0, 0 }, 20));
		line(5, 2, 2, Piece("ZZARROW", { 1, 0, 0 }, 20));
		line(5, 2, 0, Piece("ZZROD", { 1, 1, 0 }));

		const auto store = Shop(0, 0, { { "ZZROD", { 3, 5, 0 }, 1, 0, known } });
		store->Lore = 10;
		store->Capacity = 1;
		for (const int charges : { 3, 4 }) {
			const auto item = Piece("ZZROD", { ieWord(charges), 0, 7 }, 0, 0);
			item->Expired = 40;
			const std::string title = sold(*item);
			store->AddItem(item.get());
			s.Line("own {} = {}", title, stock(*store));
		}
	});
}

// bg2: "type flags ShopsRechargeItems name a/b/c = a/b/c" after RechargeItem, then "type lore flags of ZZROD = flags" after IdentifyItem
static void TradingRecharge(Section& s)
{
	struct Case {
		int type;
		ieDword flags;
		bool all;
	};
	InGame("bg2", TradedItems(), [&](Map*) {
		const auto line = [&](const Case& one, const char* name, const std::array<ieWord, CHARGE_COUNTERS>& usages) {
			if (one.all)
				core->SetFeature(GFFlags::SHOP_RECHARGE);
			else
				core->ClearFeature(GFFlags::SHOP_RECHARGE);
			const auto item = Piece(name, usages);
			Shop(one.type, one.flags, {})->RechargeItem(item.get());
			s.Line("{} {:x} {} {} {}/{}/{} = {}/{}/{}", one.type, one.flags, int(one.all), name, usages[0], usages[1], usages[2], item->Usages[0], item->Usages[1], item->Usages[2]);
		};
		for (const bool all : { false, true }) {
			for (const int type : { 0, 3, 4, 5, 6 }) {
				for (const ieDword flags : { 0, 0x4000 }) line({ type, flags, all }, "ZZROD", { 2, 2, 2 });
			}
			line({ 0, 0, all }, "ZZROD", { 12, 6, 0 });
			line({ 0, 0, all }, "ZZGONE", { 2, 2, 2 });
		}
		for (const auto& one : std::vector<std::array<int, 3>> { { 0, 9, 0 }, { 0, 10, 0 }, { 0, 11, 0x20 }, { 0, 0, 1 }, { 3, 10, 0 }, { 4, 99, 0 }, { 5, 99, 0 }, { 6, 10, 0 }, { 4, 99, 1 } }) {
			const auto item = Piece("ZZROD", { 2, 2, 2 }, 0, ieDword(one[2]));
			const auto store = Shop(one[0], 0, {});
			store->Lore = one[1];
			store->IdentifyItem(item.get());
			s.Line("{} {} {:x} = {:x}", one[0], one[1], one[2], item->Flags);
		}
		const auto unknown = Piece("ZZGONE", { 2, 2, 2 }, 0, 0);
		const auto store = Shop(0, 0, {});
		store->Lore = 100;
		store->IdentifyItem(unknown.get());
		s.Line("0 100 0 ZZGONE = {:x}", unknown->Flags);
	});
}

// Files (ShopFile) with 4 of ZZROD*1/2/3, none of ZZARROW*6, 2 of ZZBOW with a supply of 1, ZZNONE and ZZOTHER, all without flags: "game version type flags lore = StockLine", then the weight:largest stack of each.
// Then files with two of ZZBOW, the second one with a supply and, in version 1.1, the number of a text with triggers: "game version supply trigger = StockLine"
static void TradingLoads(Section& s)
{
	struct Kind {
		const char* name;
		int type;
		ieDword flags;
		int lore;
	};
	const std::vector<Kind> kinds { { "ashop", 0, 0, 9 }, { "bshop", 3, 0x4000, 10 }, { "cbag", 4, 0x4000, 99 }, { "dbag", 5, 0, 10 } };
	const std::vector<Offer> offers { { "ZZROD", { 1, 2, 3 }, 4, 0, 0 }, { "ZZARROW", { 6, 0, 0 }, 0, 0, 0 }, { "ZZBOW", { 0, 0, 0 }, 2, 1, 0 }, { "ZZNONE", { 0, 0, 0 }, 1, 0, 0 }, { "ZZOTHER", { 0, 0, 0 }, 1, 0, 0 } };
	struct Hidden {
		const char* name;
		const char* version;
		int supply;
		int trigger;
	};
	const std::vector<Hidden> hidden { { "aold", "V0.0", 7, 0 }, { "bold", "V0.0", -1, 0 }, { "cnew", "V1.0", 7, 0 }, { "dthird", "V9.0", 7, 0 }, { "epst", "V1.1", 7, 8 }, { "fpst", "V1.1", 0, 8 }, { "gpst", "V1.1", 7, 0 } };
	Files files = TradedItems();
	for (const Kind& kind : kinds) files[std::string(kind.name) + ".sto"] = ShopFile("V1.0", kind.type, kind.flags, kind.lore, offers);
	for (const Hidden& one : hidden) {
		files[std::string(one.name) + ".sto"] = ShopFile(one.version, 0, 0, 0, { { "ZZBOW", { 0, 0, 0 }, 1, 0, 1 }, { "ZZBOW", { 0, 0, 0 }, 1, one.supply, 1 } }, one.trigger);
	}
	for (const char* game : { "bg2", "iwd2", "pst" }) {
		InGame(game, files, [&](Map*) {
			for (const Kind& kind : kinds) {
				const Store* store = gamedata->GetStore(ResRef(kind.name));
				if (!store) Fail(__LINE__);
				std::string weights;
				for (const STOItem* item : store->items) weights += fmt::format(" {}:{}", item->Weight, item->MaxStackAmount);
				s.Line("{} V1.0 {} {:x} {} = {} weights{}", game, kind.type, kind.flags, kind.lore, StockLine(*store), weights);
			}
			for (const Hidden& one : hidden) {
				const Store* store = gamedata->GetStore(ResRef(one.name));
				if (!store) Fail(__LINE__);
				s.Line("{} {} {} {} = {}", game, one.version, one.supply, one.trigger, StockLine(*store));
			}
			s.Line("{} no file = {}", game, gamedata->GetStore(ResRef("nostore")) ? "a store" : "none");
		});
	}
}

// One piece of an item out of the bag of a member (TakePartyItemNum with 1, which adds the flag 2): ItemLine of what the other one gets, "-" for nothing. No action of the engine asks a bag for more than one.
static std::string OutOfBag(Actor* taker, const char* name)
{
	Wear(taker, "-");
	auto action = Action::MakeAction();
	action->string0Parameter = StringParam(name);
	action->int0Parameter = 1;
	GameScript::TakePartyItemNum(taker, action);
	Events();
	return ItemLine(taker->inventory.GetSlotItem(SlotOf("b0")));
}

// bg2, a member has only the bag ZZBAG, whose file has 2 of ZZBOW, ZZINNER (a bag with ZZGONE), 7 of ZZARROW*1, 3 of ZZBOW and a ZZROD*4 with an endless supply. "bag name = CountItems with bags, the trigger StoreHasItem", then "take name = OutOfBag, the stock (StockLine)" one after the other.
static void TradingBags(Section& s)
{
	Files files = TradedItems();
	files["zzbag.sto"] = ShopFile("V1.0", 4, 0, 0, { { "ZZBOW", { 0, 0, 0 }, 2, 0, 1 }, { "ZZINNER", { 0, 0, 0 }, 1, 0, 1 }, { "ZZARROW", { 1, 0, 0 }, 7, 0, 1 }, { "ZZBOW", { 0, 0, 0 }, 3, 0, 1 }, { "ZZROD", { 4, 0, 0 }, 1, 1, 1 } });
	files["zzinner.sto"] = ShopFile("V1.0", 4, 0, 0, { { "ZZGONE", { 0, 0, 0 }, 1, 0, 1 } });
	InGame("bg2", files, [&](Map* map) {
		Actor* who = Member(map);
		Actor* taker = Protagon(map);
		const std::vector<const char*> names { "ZZBOW", "ZZARROW", "ZZROD", "ZZINNER", "ZZGONE" };
		const auto asked = [&](const char* bag) {
			Wear(who, std::string("b0:") + bag);
			for (const char* name : names) {
				Trigger trigger;
				trigger.resref0Parameter = ResRef(bag);
				trigger.resref1Parameter = ResRef(name);
				s.Line("{} {} = {} {}", bag, name, who->inventory.CountItems(ResRef(name), true, true), GameScript::StoreHasItem(who, &trigger));
			}
		};
		asked("ZZBAG");
		asked("NOBAG");
		s.Line("take ZZBOW out of NOBAG = {}", OutOfBag(taker, "ZZBOW"));
		Wear(who, "b0:ZZBAG");
		for (const char* name : { "ZZGONE", "ZZBOW", "ZZBOW", "ZZBOW", "ZZARROW", "ZZARROW", "ZZROD", "ZZROD", "ZZINNER" }) {
			const std::string got = OutOfBag(taker, name);
			s.Line("take {} = {}, {}", name, got, StockLine(*gamedata->GetStore(ResRef("ZZBAG"))));
		}
		asked("ZZBAG");
	});
}

static void StageNineVectors(VectorFile& file)
{
	const std::vector<std::pair<const char*, void (*)(Section&)>> sections {
		{ "treasure", Treasure },
		{ "gear in files", EquippedInFiles },
		{ "armed with a second weapon", SecondWeapon },
		{ "armed with stars", Stars },
		{ "armed with limits of armor", ArmorLimits },
		{ "armed against critical hits", Aversion },
		{ "belongings charged by a rest", Charged },
		{ "belongings that expire", Expiry },
		{ "belongings of one who leaves", Leaving },
		{ "belongings and keys in bags", KeysInBags },
		{ "belongings in containers of areas", ContainersOfAreas },
		{ "belongings in piles that move", Piles },
		{ "belongings of the nameless one", NamelessReturns },
		{ "handling a use", Using },
		{ "handling slots", SlotInfo },
		{ "handling disabled items", DisabledItems },
		{ "handling unusable items", UnusableItems },
		{ "carrying weapons in the hands", CarryingWeapons },
		{ "carrying what is taken off", CarryingTakenOff },
		{ "carrying what breaks", CarryingBroken },
		{ "carrying the best weapon", CarryingBest },
		{ "carrying what is used", CarryingUsed },
		{ "carrying the rest", CarryingRest },
		{ "asking for charges", AskedCharges },
		{ "asking what forbids an item", AskedBans },
		{ "asking what permits an item", AskedPermits },
		{ "asking what an item demands", AskedMinimums },
		{ "asking classes and kits", AskedClasses },
		{ "asking quick items", AskedSlots },
		{ "asking for effects", AskedEffects },
		{ "asking for bonuses in names", AskedBonuses },
		{ "trading what a store accepts", TradingAccepts },
		{ "trading what is sold", TradingSales },
		{ "trading filling up", TradingRecharge },
		{ "trading files of stores", TradingLoads },
		{ "trading bags", TradingBags },
	};
	for (const auto& section : sections) {
		Guarded(file, section.first, [&] {
			Section s(file, section.first, Section::ALL);
			section.second(s);
		});
	}
	for (const char* game : { "bg2", "iwd2", "pst" }) Guarded(file, fmt::format("gear in the first area in {}", game), [&] { FirstEquipment(file, game); });
}

// "crash", "stop" where error() ends the program, or "goes on", in a process of its own that leaves nothing behind for the program that collects crashes, which takes long
static const char* EndOf(const std::function<void()>& run)
{
	fflush(nullptr);
	const pid_t child = fork();
	if (child == 0) {
		prctl(PR_SET_DUMPABLE, 0);
		_exit(std::string(StopOrNot(run)) == "stop" ? 3 : 0);
	}
	int status = 0;
	if (child < 0 || waitpid(child, &status, 0) != child) Fail(__LINE__);
	if (WIFSIGNALED(status)) return "crash";
	return WEXITSTATUS(status) == 3 ? "stop" : "goes on";
}

static void KnownStageNine(VectorFile& file)
{
	// The item of a random table that ends the program: iwd2 with the own rt_norm.2da, whose RT_BAD_L goes UP to a row that is not there, and whose NONE gives between 1 and 0 of an item; RT_ONE_L goes up to a row that is there
	Guarded(file, "known treasure", [&] {
		Section s(file, "random treasure that ends the program (D895)", Section::ALL);
		Files files = TreasureItems();
		files["rt_norm.2da"] = Table("*\n 1 2\nRT_ONE_L UP UP\nRT_ONE_M WSWORD WSWORD\nRT_BAD_L UP UP\nNONE WDART*0 WDART*0\n");
		InGame("iwd2", files, [&](Map*) {
			for (const char* name : { "RT_ONE_L", "RT_BAD_L", "NONE" }) {
				s.Line("{} {}", name, EndOf([&] {
					       const auto stream = Memory(FileItem(name, 0, { 1, 0, 0 }, 0));
					       delete core->ReadItem(stream.get());
				       }));
			}
		});
	});

	// CreatureWith a sword as first weapon and these numbers of the equipped one comes into his first area. "stats number": how it ends (EndOf). With stats he has PCStats, all of whose quick weapons are the first one.
	for (const std::string game : { "bg2", "iwd2", "pst" }) {
		Guarded(file, "known numbers of weapons in " + game, [&] {
			Section s(file, "the number of an equipped weapon that is outside of the inventory in " + game + " (D896)", Section::ALL);
			InGame(game, {}, [&](Map* map) {
				for (const bool stats : { false, true }) {
					for (const int number : { 0, 3, 5, 7, 8, 20, 500, 1000, 32767, -2, -24, -60, -32768 }) {
						const std::string bytes = CreatureWith(game, "w0:wsword", number, 0);
						s.Line("{} {} {}", int(stats), number, EndOf([&] {
							       Actor* who = LoadActor(bytes);
							       DropScripts(who);
							       who->PCStats.reset();
							       if (stats) {
								       who->CreateStats();
								       who->PCStats->QuickWeaponSlots.fill(ieWord(Inventory::GetWeaponSlot()));
								       who->PCStats->QuickWeaponHeaders.fill(0);
							       }
							       map->AddActor(who, true);
						       }));
					}
				}
			});
		});
	}

	// The lines of the section "belongings of one who leaves" for the games that take the critical items of the one who leaves. C++ takes all others and leaves these with him.
	Guarded(file, "known things of one who leaves", [&] {
		Section s(file, "critical items of one who leaves (D897)", Section::ALL);
		LeavingLines(s, { "bg1", "how", "iwd" });
		// the only member leaves, so there is nobody to take what he has
		InGame("bg1", {}, [&](Map* map) {
			Actor* who = Member(map);
			for (const char* things : { "-", "b0:wquest", "b0:wring" }) {
				Wear(who, things);
				s.Line("the last one {} {}", things, HowItEnds([&] { core->GetGame()->LeaveParty(who); }));
			}
		});
	});

	// An item in the other hand that has no file: "game things" when the weapon w0 is equipped
	Guarded(file, "known other hand", [&] {
		Section s(file, "an item without a file in the other hand (D898)", Section::ALL);
		for (const char* game : { "bg2", "iwd2" }) {
			InGame(game, {}, [&](Map* map) {
				Actor* who = Protagon(map);
				for (const char* things : { "w0:wsword s0:wshield", "w0:wsword s0:NOFILE", "w0:wtwohan s0:NOFILE" }) s.Line("{} {} {}", game, things, EndOf([&] { WearAndHold(who, things, "w0"); }));
			});
		}
	});

	// bg2, ChargeItem (silent) of an item for the day that has no charges left, in the header "header" of the "things" of UsedItems: InventoryLine
	Guarded(file, "known charges", [&] {
		Section s(file, "an item for the day without charges that is used (D899)", Section::ALL);
		InGame("bg2", UsedItems(), [&](Map* map) {
			Actor* who = Protagon(map);
			for (const auto& one : std::vector<std::pair<const char*, int>> { { "i0:wuse3*1", 0 }, { "i0:wuse3*0", 0 }, { "i0:wloose*2/1", 1 }, { "i0:wloose*2/0", 1 } }) {
				Wear(who, one.first);
				who->ChargeItem(SlotOf("i0"), one.second, nullptr, nullptr, true);
				s.Line("{} {} {}", one.first, one.second, InventoryLine(who->inventory));
			}
		});
	});

	// as "carrying the rest": 70000 pieces of gold are dropped. A stack counts up to 65535.
	Guarded(file, "known gold on the ground", [&] {
		Section s(file, "gold that a stack cannot count is lost (D885)", Section::ALL);
		Carrying(s, { { "bg2", "-", 1000, "stat:45:65535", "dropall:-" }, { "bg2", "-", 1000, "stat:45:70000", "dropall:-" } }, NoMore);
	});

	// C++ reads zzweaps.2da with the first item that has no proficiency in its file, here WPLAIN: "name = BonusText". The two others are copies of WSWORD with the proficiency 7, and RUBY and FIST, which come with the game of the demo, have it too.
	Guarded(file, "known bonus", [&] {
		Section s(file, "the bonus in the name of the first item (D882)", Section::ALL);
		const std::string sword = ItemWith("wsword", { { 0x31, 7, 1 } });
		const auto known = [](const char* name) { return Patched(ReadAll(RepoPath(std::string("demo/override/") + name)), 0x31, 7, 1); };
		InGame("bg2", { { "zz05we.itm", sword }, { "zz14we.itm", sword }, { "wplain.itm", ItemWith("wsword", { { 0x31, 0, 1 } }) }, { "ruby.itm", known("ruby.itm") }, { "fist.itm", known("fist.itm") } }, [&](Map*) {
			for (const char* name : { "ZZ05WE", "WPLAIN", "ZZ14WE" }) s.Line("{} = {}", name, BonusText(name));
		});
	});

	// iwd2 without itemabil.2da: "name = how it ends (EndOf)" when someone asks if he can use it. The last one is never looked up.
	Guarded(file, "known missing table", [&] {
		Section s(file, "no itemabil.2da in IWD2 (D884)", Section::ALL);
		InGame("iwd2", {}, [&](Map* map) {
			if (!UnlinkFile(core->config.GamePath + "/override/itemabil.2da") || gamedata->LoadTable("itemabil", true)) Fail(__LINE__);
			Actor* who = Member(map);
			for (const char* name : { "WTWOHAN", "WBOW", "00AX2H94" }) {
				Item item;
				item.Name = ResRef(name);
				s.Line("{} = {}", name, EndOf([&] { CanUse(who, item, {}); }));
			}
		});
	});

	// "game name = dialog, number of its name" of items with and without a row in itemdial.2da
	Guarded(file, "known dialogs", [&] {
		Section s(file, "the dialog of an item without a row in itemdial.2da (D886)", Section::ALL);
		for (const char* game : { "bg2", "iwd2" }) {
			InGame(game, {}, [&](Map*) {
				for (const char* name : { "RUBY", "WSWORD", "WRING" }) {
					const Item* item = gamedata->GetItem(ResRef(name), true);
					s.Line("{} {} = {} {}", game, name, Text(item->Dialog), int32_t(item->DialogName));
				}
			});
		}
	});

	// bg2, an item in this slot is taken out (RemoveItem): "slot name = how it ends (EndOf)"
	Guarded(file, "known worn item", [&] {
		Section s(file, "a worn item without a file that is taken (D887)", Section::ALL);
		InGame("bg2", {}, [&](Map* map) {
			for (const int slot : { 1, 6, 7, 9, 11, 15, 18, 34, 35 }) {
				for (const char* name : { "WRING", "NOFILE" }) {
					s.Line("{} {} = {}", slot, name, EndOf([&] {
						       Actor* who = Dressed(map, "10=FIST", 1000);
						       (who->inventory.*Get(SlotsOf()))[slot] = ItemOf(name);
						       who->inventory.RemoveItem(slot);
					       }));
				}
			}
		});
	});

	// bg2, GetItemSlotInfo for the header 0 of a slot of an empty inventory: "slot = how it ends (EndOf)". It has 39 slots.
	Guarded(file, "known slots", [&] {
		Section s(file, "a slot behind the inventory is asked for its item (D889)", Section::ALL);
		InGame("bg2", {}, [&](Map* map) {
			Actor* who = Member(map);
			Wear(who, "-");
			for (const int slot : { 0, 38, 39, 77 }) {
				s.Line("{} = {}", slot, EndOf([&] {
					       ItemExtHeader made {};
					       who->GetItemSlotInfo(&made, slot, 0);
				       }));
			}
			s.Line("slots {}", who->inventory.GetSlotCount());
		});
	});

	// bg2, someone holds this (Dressed, which ends in CacheAllWeaponInfo): "equipped | items = how it ends (EndOf)"
	Guarded(file, "known launcher", [&] {
		Section s(file, "ammunition or a thrown weapon without a launcher (D888)", Section::ALL);
		InGame("bg2", CarriedItems(), [&](Map* map) {
			for (const auto& one : std::vector<std::pair<const char*, int>> { { "11=WARROW*5", -24 }, { "10=FIST 11=WARROW*5", -24 }, { "11=WARROW*5 35=WBOW", -24 }, { "11=WARROW*5 35=ZBOW", -24 }, { "10=WRING 11=WARROW*5", -24 }, { "35=WDART*5", 0 }, { "9=WDART*5", 1000 }, { "9=WDART*5 10=FIST", 1000 }, { "9=WDART*5 35=WSWORD", 0 }, { "9=WDART*5 35=WSHIELD", 0 } }) {
				s.Line("{} | {} = {}", one.second, one.first, EndOf([&] { Dressed(map, one.first, one.second); }));
			}
		});
	});

	// bg2, a member has only the bag ZZBAG with these entries, and gives one piece of ZZARROW. "entries = OutOfBag, the stock (StockLine)". The other numbers of pieces cannot be shown, as nothing in the engine asks a bag for more than one.
	Guarded(file, "known pile in a bag", [&] {
		Section s(file, "a part of a pile out of a bag (D893)", Section::ALL);
		Files files = TradedItems();
		files["zzbag.sto"] = ShopFile("V1.0", 4, 0, 0, { { "ZZARROW", { 5, 0, 0 }, 2, 0, 1 } });
		InGame("bg2", files, [&](Map* map) {
			Actor* taker = Protagon(map);
			Wear(Member(map), "b0:ZZBAG");
			s.Line("before {}", StockLine(*gamedata->GetStore(ResRef("ZZBAG"))));
			for (int i = 0; i < 3; ++i) {
				const std::string got = OutOfBag(taker, "ZZARROW");
				s.Line("take 1 = {}, {}", got, StockLine(*gamedata->GetStore(ResRef("ZZBAG"))));
			}
		});
	});

	// bg2, a backpack full of ZZARROW*20 but for the first place with ZZARROW*n. The store has 3 of ZZARROW*6, of which 2 are bought (AddStoreItem): "n = answer, the first place, the stock (StockLine)"
	Guarded(file, "known pile that fits in part", [&] {
		Section s(file, "a pile that is bought and fits only in part (D890)", Section::ALL);
		InGame("bg2", TradedItems(), [&](Map* map) {
			Actor* who = Member(map);
			for (const int size : { 8, 14, 16, 20 }) {
				const ieDword flags = IE_INV_ITEM_IDENTIFIED | IE_INV_ITEM_MOVABLE | IE_INV_ITEM_STACKED;
				Wear(who, "-");
				auto& slots = who->inventory.*Get(SlotsOf());
				const int first = SlotOf("b0");
				for (int i = first; who->inventory.InBackpack(i); ++i) slots[i] = Piece("ZZARROW", { ieWord(i == first ? size : 20), 0, 0 }, 20, flags).release();
				const auto store = Shop(0, 0, { { "ZZARROW", { 6, 0, 0 }, 3, 0, flags } });
				store->items[0]->PurchasedAmount = 2;
				const int answer = who->inventory.AddStoreItem(store->items[0], StoreActionType::BuySell);
				s.Line("{} = {}, {}, {}", size, answer, ItemLine(slots[first]), StockLine(*store));
			}
		});
	});

	// bg2, a store with one ZZBOW, which everybody sees or which has the trigger !True(), is asked for the size of its stock without a party and with one member: "members hidden = how it ends (EndOf)"
	Guarded(file, "known hidden offer", [&] {
		Section s(file, "an entry with a trigger while nobody looks at the store (D894)", Section::ALL);
		InGame("bg2", TradedItems(), [&](Map* map) {
			for (const int members : { 0, 1 }) {
				if (members) Member(map);
				for (const bool hidden : { false, true }) {
					const auto store = Shop(0, 0, { { "ZZBOW", { 0, 0, 0 }, 1, 0, 1 } });
					if (hidden) HideOffer(*store, 0);
					s.Line("{} {} = {}", members, int(hidden), EndOf([&] { store->GetRealStockSize(); }));
				}
			}
		});
	});
}

#endif
