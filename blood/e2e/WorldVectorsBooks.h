// SPDX-FileCopyrightText: 2026 Contributors to the GemRB project <https://gemrb.org>
//
// SPDX-License-Identifier: GPL-2.0-or-later

// The vectors for spell books that "spell books in <game>" does not reach (T670 and T671). WorldVectors.h includes this file after WorldVectors6.h.
//
// A book in a line is that of BookLine, and "list" is that for the action bar: name:level:type:count:slot:header:target:range:projectile:time:form:icon:targets:text, with slot - for a spell that was chosen.

#ifndef WORLD_VECTORS_BOOKS_H
#define WORLD_VECTORS_BOOKS_H

OPEN(SorcererOf, &Spellbook::sorcerer, int Spellbook::*);

// A spell of gemrb/tests/resources/world with another text for its name, kind and level
static std::string OwnSpell(const char* base, int text, int kind, int level)
{
	return Patched(Patched(Patched(ReadAll(RepoPath(std::string("gemrb/tests/resources/world/") + base + ".spl")), 0x08, text), 0x1c, kind, 2), 0x34, level);
}

// The spells of all sections here. The texts are "$" and the number (WorldStrings). SPWI104 has the text of SPWI101, SPPR103 has no headers, SPCL101 has the number of SPIN101, and there are the numbers 0 for WSONG and 2101 also for SPPR101 in the same book of domains.
static Files OwnSpells()
{
	return {
		{ "spwi101.spl", OwnSpell("wmagic1", 36, 1, 1) },
		{ "spwi102.spl", OwnSpell("wmagic1", 39, 1, 1) },
		{ "spwi103.spl", OwnSpell("wmagic2", 50, 1, 1) },
		{ "spwi104.spl", OwnSpell("wpoint", 36, 1, 1) },
		{ "spwi201.spl", OwnSpell("wmagic2", 55, 1, 2) },
		{ "sppr101.spl", OwnSpell("wpray1", 57, 2, 1) },
		{ "sppr103.spl", Patched(OwnSpell("wpray1", 58, 2, 1), 0x68, 0, 2) },
		{ "sppr201.spl", OwnSpell("wpray2", 60, 2, 2) },
		{ "spin101.spl", OwnSpell("winnate", 38, 4, 1) },
		{ "spcl101.spl", OwnSpell("winnate", 37, 4, 1) },
		{ "wsong.spl", OwnSpell("wsong", 42, 5, 1) },
	};
}

static const std::vector<const char*> ownNames = { "SPWI101", "SPWI102", "SPWI103", "SPWI104", "SPWI201", "SPPR101", "SPPR103", "SPPR201", "SPIN101", "SPCL101", "WSONG" };

static std::string PagesText(const Spellbook& book)
{
	return BookLine(book, book.*Get(PagesOf()));
}

static std::string ListText(Spellbook& book)
{
	std::string list;
	SpellExtHeader entry;
	for (int i = 0; book.GetSpellInfo(entry, 0xffff, i); ++i) {
		const std::string slot = entry.slot == ieDword(-1) ? "-" : fmt::format("{}", entry.slot);
		list += fmt::format(" {}:{}:{}:{}:{}:{}:{}:{}:{}:{}:{}:{}:{}:{}", entry.spellName, entry.level, entry.type, entry.count, slot, entry.headerindex, entry.Target, entry.Range, entry.Projectile, entry.CastingTime, entry.SpellForm,
		                    Text(entry.memorisedIcon), entry.TargetNumber, ieDword(entry.strref));
	}
	return list.empty() ? " -" : list;
}

static int Learn(Spellbook& book, const char* name, int memo, unsigned int classes, unsigned int kit = 0, int level = -1)
{
	const Spell* spell = gamedata->GetSpell(ResRef(name), true);
	if (!spell) Fail(__LINE__);
	return book.LearnSpell(spell, memo, classes, kit, level);
}

// Books that begin with three levels of two slots for every type of page. Without memorizing (SetBookType): type 1 in bg2, 0 and 3 in how, 0, 5 and 7 in iwd2. Inputs 670 for bg2, 6701 for how, 6702 for iwd2.
// 2000 steps, each draws the step 0 to 20, a spell 0 to 10 of ownNames, a type (0 to the last), a level 0 to 2, a number 0 to 5 and a flag 0 to 1:
//   0 to 2 learn    the spell, memorized if "number" is odd, the class mask 1 << type for IWD2 (else 0), with flag the level for IWD2 (else -1)       3 memorize  the known spell "number" of the page, with flag as usable
//   4 slots         sets the number of slots of the page to "number" % 4, with flag then adds "number" to those with bonus (0 doubles them)
//   5 and 6 cast    the spell, which uses it up with flag       7 cast  the spell with one of the numbers in ids, by "number" + 6 * flag
//   8 deplete       the highest spell of the type               9 charge  all       10 fill  the book of the type like one without memorizing
//   11 remove       the spells with that number                 12 unmemorize  by name, only used up with flag, with the flags "number" % 3
//   13 charge       the spell in the type                       14 charge  the first uncharged spell, without the types in the mask "number" and with "level" as the level (0 is any)
//   15 choose       with flag the names spell, spell + "number" and spell again, else what is known in the type and in the type "number" % types, without the spell
//   16 count        by name in the type, or with flag in all: CountSpells with "number" % 2 as flag, GetMemorizedSpellsCount with it as real; then in the type
//   17 know         by name in the type, or with flag in all, with the level or for an odd number any; then by a number in ids, as in 7
//   18 remove       the known spell "number" of the page        19 remove  by name, with flag only the known ones       20 unmemorize  the spell "number" of the page
// "number step spell type level number flag = answer book", then "| list", its size for the type, and the place of the spell in it for the type and for all.
// ClearSpellInfo comes after 9 and 10, as C++ can keep an old list there (D901).
static void MoreSpellSteps(VectorFile& file, const std::string& game, uint64_t seed, int sorcerer)
{
	InGame(game, OwnSpells(), [&](Map*) {
		static const std::array<int, 12> ids { 101, 1101, 1103, 2101, 2102, 2201, 3101, 4101, 5101, 0, 1000, 3000 };
		Section s(file, "more of spell books in " + game);
		Inputs in { seed };
		Spellbook book;
		const int types = book.GetTypes();
		const bool third = book.IsIWDSpellBook();
		book.SetBookType(sorcerer);
		for (int i = 0; i < types; ++i) {
			for (int level = 0; level < 3; ++level) book.SetMemorizableSpellsCount(2, i, level, false);
		}
		for (int n = 0; n < 2000; ++n) {
			const int step = in.pick(0, 20);
			const int which = in.pick(0, int(ownNames.size()) - 1);
			const ResRef name(ownNames[which]);
			const int type = in.pick(0, types - 1);
			const int level = in.pick(0, 2);
			const int number = in.pick(0, 5);
			const bool flag = in.pick(0, 1);
			const int id = ids[number + 6 * flag];
			std::string answer = "-";
			if (step < 3) {
				answer = fmt::format("{}", Learn(book, ownNames[which], number % 2, third ? 1 << type : 0, 0, third && flag ? level : -1));
			} else if (step == 3) {
				const auto known = book.GetKnownSpell(type, level, number);
				if (known) answer = fmt::format("{}", int(book.MemorizeSpell(known, flag)));
			} else if (step == 4) {
				book.SetMemorizableSpellsCount(number % 4, type, level, false);
				if (flag) book.SetMemorizableSpellsCount(number, type, level, true);
			} else if (step == 5 || step == 6) {
				answer = fmt::format("{}", int(book.HaveSpell(name, flag ? HS_DEPLETE : 0)));
			} else if (step == 7) {
				answer = fmt::format("{}", int(book.HaveSpell(id, HS_DEPLETE)));
			} else if (step == 8) {
				answer = fmt::format("{}", int(book.DepleteSpell(type)));
			} else if (step == 9) {
				book.ChargeAllSpells();
				book.ClearSpellInfo();
			} else if (step == 10) {
				book.CreateSorcererMemory(type);
				book.ClearSpellInfo();
			} else if (step == 11) {
				book.RemoveSpell(id);
			} else if (step == 12) {
				answer = fmt::format("{}", int(book.UnmemorizeSpell(name, flag, uint8_t(number % 3))));
			} else if (step == 13) {
				book.ChargeSpell(name, type);
			} else if (step == 14) {
				const auto spell = book.FindUnchargedSpell(number, level);
				if (spell) {
					answer = Text(spell->SpellResRef);
					book.ChargeSpell(spell);
				}
			} else if (step == 15) {
				std::vector<ResRef> names;
				if (flag) names = { name, ResRef(ownNames[(which + number) % ownNames.size()]), name };
				book.SetCustomSpellInfo(names, name, 1 << type | 1 << number % types);
			} else if (step == 16) {
				answer = fmt::format("{} {} {} {}", book.CountSpells(name, flag ? 0xffffffff : type, number % 2), book.GetMemorizedSpellsCount(name, flag ? -1 : type, number % 2), book.GetMemorizedSpellsCount(type, number % 2),
				                     book.GetMemorizedSpellsCount(type, level, number % 2));
			} else if (step == 17) {
				answer = fmt::format("{} {} {}", int(book.KnowSpell(name, flag ? -1 : type, number % 2 ? -1 : level)), int(book.KnowSpell(id)), int(book.HaveSpell(id, 0)));
			} else if (step == 18) {
				const auto known = book.GetKnownSpell(type, level, number);
				if (known) answer = fmt::format("{}", int(book.RemoveSpell(known.get())));
			} else if (step == 19) {
				book.RemoveSpell(name, flag);
			} else {
				const auto spell = book.GetMemorizedSpell(type, level, number);
				if (spell) answer = fmt::format("{}", int(book.UnmemorizeSpell(spell)));
			}
			const std::string list = ListText(book);
			SpellExtHeader entry;
			s.Line("{} {} {} {} {} {} {} = {} {} | list{} size {} at {} {}", n, step, name, type, level, number, int(flag), answer, PagesText(book), list, book.GetSpellInfoSize(1 << type), book.FindSpellInfo(entry, name, 1 << type),
			       book.FindSpellInfo(entry, name, 0));
		}
	});
}

// An own splspec.2da with the flags 128 (not copied) for SPWI102, 130 for SPIN101 and 2 for SPWI101. The source has the book of the type 1 without memorizing, the slots 2 and 1 more as bonus in the first level of the types 0 to 2, and knows and has memorized SPWI101, SPWI102, SPPR101, SPIN101 and SPCL101 (iwd2: in the types 1, 1, 0, 2, 2), SPPR101 used up.
// The copy had SPWI201 and a list of chosen spells before. "game": the book of the copy and its list, then with SPWI101 memorized twice more, which only a book without memorizing takes; the book of the source.
static void Copies(Section& s)
{
	Files files = OwnSpells();
	files["splspec.2da"] = Table("*\n FLAGS AMOUNT BONUS_LIMIT\nSPWI102 128 0 0\nSPIN101 130 0 0\nSPWI101 2 0 0\n");
	for (const char* game : { "bg2", "how", "iwd2" }) {
		InGame(game, files, [&](Map* map) {
			Actor* source = Protagon(map);
			Actor* copy = Protagon(map);
			for (Actor* who : { source, copy }) {
				Forget(who);
				who->spellbook.*Get(SorcererOf()) = 0;
			}
			Spellbook& book = source->spellbook;
			book.SetBookType(2);
			for (int type = 0; type < 3; ++type) {
				book.SetMemorizableSpellsCount(2, type, 0, false);
				book.SetMemorizableSpellsCount(1, type, 0, true);
			}
			for (const auto& one : std::vector<std::pair<const char*, int>> { { "SPWI101", 1 }, { "SPWI102", 1 }, { "SPPR101", 0 }, { "SPIN101", 2 }, { "SPCL101", 2 } }) Learn(book, one.first, 1, 1 << one.second);
			book.HaveSpell(ResRef("SPPR101"), HS_DEPLETE);
			Spellbook& other = copy->spellbook;
			other.SetMemorizableSpellsCount(1, 1, 1, false);
			Learn(other, "SPWI201", 1, 2);
			other.SetCustomSpellInfo({ ResRef("SPWI103") }, ResRef(), 0);
			other.CopyFrom(source);
			s.Line("{} copy = {} | list{}", game, PagesText(other), ListText(other));
			std::string answers;
			for (int i = 0; i < 2; ++i) answers += fmt::format("{} ", int(other.MemorizeSpell(other.GetKnownSpell(1, 0, 0), true)));
			s.Line("{} more = {}{}", game, answers, PagesText(other));
			s.Line("{} source = {}", game, PagesText(book));
		});
	}
}

static Files Iwd2Lists()
{
	Files files = OwnSpells();
	files["listspll.2da"] = Table("*\n L0 L1 L2 L3 L4 L5 L6 NAME\n0 1 0 0 0 0 1 2 SPWI101\n1 2 0 0 0 0 3 2 SPWI201\n2 0 1 1 1 2 0 0 SPPR101\n3 0 2 3 0 0 0 0 SPPR201\n4 0 0 0 0 0 0 0 SPWI102\n");
	files["listdomn.2da"] = Table("*\n L0 L1 L2 L3 L4 L5 L6 L7 L8 NAME\n0 2 1 0 0 0 0 0 0 0 SPPR201\n1 0 0 1 0 0 0 0 0 0 SPWI101\n");
	files["listmage.2da"] = Table("*\n L0 L1 L2 L3 L4 L5 L6 L7 L8 NAME\n0 1 1 1 1 1 1 1 1 1 *****00\n");
	files["listinnt.2da"] = Table("*\n NAME\n0 SPIN101\n");
	files["listsong.2da"] = Table("*\n NAME\n0 WSONG\n");
	files["listshap.2da"] = Table("*\n NAME\n0 SPCL101\n");
	return files;
}

// iwd2 with own lists of spells. "name memorized classes kit level": what LearnSpell answers for a book with the levels 0 to 3 in each type, one slot in each, the first and the second time, and the book. SPWI103 is in no list.
// Then "first": SPWI101 for the bards at the level 3, then for bards and sorcerers at the same level, whose list says level 0.
static void Iwd2Learning(Section& s)
{
	InGame("iwd2", Iwd2Lists(), [&](Map*) {
		const auto slots = [](Spellbook& book) {
			for (int type = 0; type < book.GetTypes(); ++type) {
				for (int level = 0; level < 4; ++level) book.SetMemorizableSpellsCount(1, type, level, false);
			}
		};
		// without the slots, or each line would have 44 pages of them
		const auto text = [](const Spellbook& book) {
			std::string text;
			for (const auto& pages : book.*Get(PagesOf())) {
				for (const auto& page : pages) {
					if (page->knownSpells.empty() && page->memorizedSpells.empty()) continue;
					text += fmt::format(" {}/{}:{}:", page->Type, page->Level, page->SlotCount);
					for (const auto& spell : page->knownSpells) text += fmt::format("{}.{}.{},", spell->SpellResRef, spell->Level, spell->Type);
					text += "+";
					for (const auto& spell : page->memorizedSpells) text += fmt::format("{}{},", spell->SpellResRef, spell->Flags ? "" : "-");
				}
			}
			return text.empty() ? " -" : text;
		};
		struct Case {
			const char* name;
			int memo;
			unsigned int classes;
			unsigned int kit;
			int level;
		};
		for (const Case& one : std::vector<Case> {
			     { "SPWI101", 1, 0x21, 0, -1 }, { "SPWI101", 0, 0x21, 0, -1 }, { "SPWI101", 1, 0x60, 0, -1 }, { "SPWI101", 1, 0x40, 0, -1 }, { "SPWI101", 1, 0x20, 0, 2 }, { "SPWI101", 1, 0x21, 0, 3 },
			     { "SPWI201", 1, 0x21, 0, -1 }, { "SPWI201", 1, 0x60, 0, -1 }, { "SPWI201", 1, 0x60, 0, 2 }, { "SPPR101", 1, 0x06, 0, -1 }, { "SPPR101", 1, 0x18, 0, -1 }, { "SPPR101", 1, 0x14, 0, 0 },
			     { "SPPR101", 1, 0x61, 0, -1 }, { "SPPR101", 1, 0, 0, -1 }, { "SPPR201", 1, 0x06, 0, -1 }, { "SPPR201", 1, 0x06, 0x8000, -1 }, { "SPPR201", 1, 0x06, 0x10000, -1 }, { "SPPR201", 1, 0x06, 0x18000, 0 },
			     { "SPPR201", 1, 0x06, 0x20000, -1 }, { "SPPR201", 1, 0x02, 0x8000, -1 }, { "SPPR201", 1, 0x06, 0x8000, 0 }, { "SPWI101", 1, 0x21, 0x20000, -1 }, { "SPWI101", 1, 0x21, 0x4000, -1 },
			     { "SPWI102", 1, 0x60, 0, -1 }, { "SPWI102", 1, 0x60, 0, 1 }, { "SPWI103", 1, 0x21, 0, -1 }, { "SPWI103", 0, 0x21, 0, 2 }, { "SPIN101", 1, 0x21, 0, -1 }, { "SPIN101", 0, 0, 0, 2 }, { "WSONG", 1, 0x21, 0, -1 },
			     { "WSONG", 0, 0x21, 0, -1 }, { "SPCL101", 1, 0x21, 0, -1 }, { "SPCL101", 1, 1 << IE_IWD2_SPELL_SHAPE, 0, -1 }, { "SPIN101", 1, 1 << IE_IWD2_SPELL_SONG, 0, -1 } }) {
			Spellbook book;
			slots(book);
			const int first = Learn(book, one.name, one.memo, one.classes, one.kit, one.level);
			const std::string once = text(book);
			const int second = Learn(book, one.name, one.memo, one.classes, one.kit, one.level);
			s.Line("{} {} {:x} {:x} {} = {}{} again {}{}", one.name, one.memo, one.classes, one.kit, one.level, first, once, second, text(book));
		}
		Spellbook book;
		slots(book);
		const int first = Learn(book, "SPWI101", 0, 1, 0, 3);
		const int second = Learn(book, "SPWI101", 1, 0x21, 0, 3);
		s.Line("first = {} {}{}", first, second, text(book));
	});
}

// An own class table of a fighter: GA_ for SPIN101, SPCL101, SPWI101 and SPPR101 at level 1, then at level 2 RA_ with "entry". "game entry": the book after ApplyKit for the levels 1 and 2, then when it takes the abilities of both levels away.
static void TakenAbilities(Section& s)
{
	for (const char* game : { "bg2", "iwd2" }) {
		for (const char* entry : { "RA_3101", "RA_2101", "RA_1101", "RA_101", "RA_4101", "RA_3102", "RA_5101", "RA_SPIN101" }) {
			Files files = OwnSpells();
			files["clabfi01.2da"] = Table(fmt::format("****\n 1 2\nA1 GA_SPIN101 {}\nA2 GA_SPCL101 ****\nA3 GA_SPWI101 ****\nA4 GA_SPPR101 ****\n", entry));
			InGame(game, files, [&](Map* map) {
				const bool third = std::string(game) == "iwd2";
				const auto fighter = [&](int level) {
					Actor* who = Protagon(map);
					NoLevels(who);
					Put(who, { { IE_CLASS, ClassOf("FIGHTER") }, { IE_KIT, 0 }, { third ? IE_LEVELFIGHTER : IE_LEVEL, level } });
					who->CreateDerivedStats();
					Forget(who);
					return who;
				};
				Actor* who = fighter(2);
				// what the abilities of a class do not give: a spell in each of the other books that the numbers name
				for (int type = 0; type < 5 && third; ++type) Learn(who->spellbook, type == 0 || type == 3 ? "SPWI101" : "SPPR101", 0, 1 << type);
				who->ApplyKit(false, third ? ClassOf("FIGHTER") : 0, 2);
				const std::string given = PagesText(who->spellbook);
				who->ApplyKit(true, third ? ClassOf("FIGHTER") : 0, 0);
				s.Line("{} {} = {} taken {}", game, entry, given, PagesText(who->spellbook));
			});
		}
	}
}

struct BonusPage {
	int slots;
	int bonus;
	int memorized;
};

// Slots, bonus and memorized spells of the levels 0 to 5: all but the last have names of their own, A, B, C and so on, of which each second one is used up.
static const std::vector<BonusPage> bonusPages { { 2, 2, 4 }, { 1, 3, 3 }, { 3, 1, 3 }, { 0, 2, 1 }, { 2, 0, 3 }, { 1, 4, 5 } };

static void GivePages(Actor* who, const std::vector<BonusPage>& pages)
{
	Forget(who);
	for (int type = 0; type < 2; ++type) {
		for (size_t level = 0; level < pages.size(); ++level) {
			const BonusPage& one = pages[level];
			CRESpellMemorization* page = who->spellbook.GetSpellMemorization(type, unsigned(level));
			page->SlotCount = ieWord(one.slots);
			page->SlotCountWithBonus = ieWord(one.slots + one.bonus);
			for (int i = 0; i < one.memorized; ++i) {
				auto spell = MakeHolder<CREMemorizedSpell>();
				spell->SpellResRef = ResRef(std::string(1, char('A' + i)));
				spell->Flags = i % 2 ? 0 : 1;
				page->memorizedSpells.push_back(std::move(spell));
			}
		}
	}
}

// The names of the memorized spells of each level, "-" for none, first for the type 0 and then for 1
static std::string BonusText(const Actor* who)
{
	std::string text;
	for (int type = 0; type < 2; ++type) {
		text += type ? " /" : "";
		for (const auto& page : (who->spellbook.*Get(PagesOf()))[type]) {
			text += " ";
			if (page->memorizedSpells.empty()) text += "-";
			for (const auto& spell : page->memorizedSpells) text += spell->SpellResRef.c_str() + std::string(spell->Flags ? "" : "'");
		}
	}
	return text;
}

struct BonusEffect {
	const char* name;
	ieDword parameter1;
	ieDword parameter2;
	int slot;
	int timing;
};

static void AddBonus(Actor* who, const BonusEffect& one)
{
	EffectRef ref { one.name, -1 };
	auto fx = EffectQueue::CreateEffect(ref, one.parameter1, one.parameter2, ieWord(one.timing));
	if (!fx) Fail(__LINE__);
	fx->InventorySlot = one.slot;
	who->fxqueue.AddEffect(std::move(fx));
}

// With recording on, RemoveEquippingEffects only writes down that it was called.
static bool EndEffects(Actor* who, size_t slot)
{
	recording = false;
	const bool answer = who->fxqueue.RemoveEquippingEffects(slot);
	recording = true;
	return answer;
}

static const std::array<const char*, 2> bonusNames { "PriestSpellSlotsModifier", "WizardSpellSlotsModifier" };

// The pages of bonusPages for the types 0 and 1, whose bonus stays as nothing is refreshed. An effect with the slot 4 and the timing 2 "opcode (0 priest, 1 wizard) parameter 1, parameter 2 as hexadecimal numbers" ends with RemoveEquippingEffects(4): what it answers and what is left.
// how and iwd2 have only the cases with parameter 2 = 1. No 0x200 with the number of levels: see D902. Then lists of effects: "two" of one item, "slots": of 4, 5 and 4 with another timing, "all" with every slot, "other": another opcode.
static void BonusEnds(Section& s)
{
	for (const char* game : { "bg2", "how", "iwd2" }) {
		InGame(game, {}, [&](Map* map) {
			Actor* who = Protagon(map);
			const auto line = [&](const std::string& title, const std::vector<BonusEffect>& effects, size_t slot) {
				who->fxqueue = EffectQueue();
				who->fxqueue.SetOwner(who);
				GivePages(who, bonusPages);
				for (const auto& one : effects) AddBonus(who, one);
				const bool answer = EndEffects(who, slot);
				const std::string first = BonusText(who);
				const bool again = EndEffects(who, slot);
				s.Line("{} {} = {}{} again {}{}", game, title, int(answer), first, int(again), BonusText(who) == first ? " same" : " other");
			};
			const std::vector<std::pair<ieDword, ieDword>> cases {
				{ 0, 0 }, { 1, 0 }, { 2, 0 }, { 6, 0 }, { 7, 0 }, { 0xffffffff, 0 }, { 0, 0x200 }, { 1, 0x200 }, { 3, 0x200 }, { 5, 0x200 }, { 7, 0x200 }, { 0xffffffff, 0x200 },
				{ 1, 1 }, { 2, 1 }, { 3, 1 }, { 0, 1 }, { 0xffffffff, 1 }, { 1, 2 }, { 1, 0x3f }, { 4, 0x20 }, { 1, 0x40 }, { 1, 0x201 }, { 2, 0x80000001 }
			};
			for (int opcode = 0; opcode < 2; ++opcode) {
				for (const auto& one : cases) {
					if (std::string(game) != "bg2" && one.second != 1) continue;
					line(fmt::format("{} {:x} {:x}", opcode, one.first, one.second), { { bonusNames[opcode], one.first, one.second, 4, FX_DURATION_INSTANT_WHILE_EQUIPPED } }, 4);
				}
			}
			line("two", { { bonusNames[0], 1, 1, 4, FX_DURATION_INSTANT_WHILE_EQUIPPED }, { bonusNames[0], 1, 0x21, 4, FX_DURATION_INSTANT_WHILE_EQUIPPED } }, 4);
			const std::vector<BonusEffect> several { { bonusNames[0], 1, 1, 4, FX_DURATION_INSTANT_WHILE_EQUIPPED }, { bonusNames[0], 1, 0x20, 5, FX_DURATION_INSTANT_WHILE_EQUIPPED }, { bonusNames[1], 1, 1, 4, FX_DURATION_INSTANT_PERMANENT } };
			line("slots", several, 4);
			line("all", several, 0xffffffff);
			line("other", { { "StrengthModifier", 1, 1, 4, FX_DURATION_INSTANT_WHILE_EQUIPPED } }, 4);
		});
	}
}

// "encoding = names": five spells NAME0 to NAME4 with these names as hexadecimal bytes of an own dialog.tlk are learned in this order in bg2, "-> numbers" is the order of the book. The string 1 of the file ends with a line feed for "lines", so each string loses its own.
// The kind of a string is 1, for "tags" 5, whose tags are replaced: FOO is "z". For "missing" the kind of the second and of the fourth is 0, and such a text is empty.
static void NamesOfKnownSpells(Section& s)
{
	Files files;
	for (int i = 0; i < 5; ++i) files[fmt::format("name{}.spl", i)] = OwnSpell("wmagic1", i + 2, 1, 1);
	struct Case {
		const char* title;
		const char* encoding;
		std::array<std::string, 5> names;
	};
	const std::vector<Case> cases {
		{ "plain", "CP1252", { "Bless", "bless", "Bless 2", "Bless", "" } },
		// LATIN CAPITAL S WITH CARON is 8a and U+0160, E WITH ACUTE c9 and U+00C9, the euro sign 80 and U+20AC, Y WITH DIAERESIS 9f and U+0178, A WITH GRAVE c0 and U+00C0
		{ "western", "CP1252", { "\x8a", "\xc9", "\x80", "\x9f", "\xc0" } },
		{ "central", "CP1250", { "\x8c", "\xc9", "\xe6", "\xaf", "\xd3" } },
		{ "cyrillic", "CP1251", { "\xc0", "\xa8", "\xff", "\x80", "\xb8" } },
		// U+FF21, U+1F525, U+00E9, U+4E00, z
		{ "utf", "UTF-8", { "\xef\xbc\xa1", "\xf0\x9f\x94\xa5", "\xc3\xa9", "\xe4\xb8\x80", "z" } },
		// U+015A, U+0141 and U+00D3 with an a behind them, z, U+0179
		{ "polish", "CP1250", { "\x8c" "a", "\xa3" "a", "\xd3" "a", "z", "\x8f" } },
		// U+4E9C, U+4E00, U+65E5, U+3042, U+FF71
		{ "japanese", "SJIS", { "\x88\x9f", "\x88\xea", "\x93\xfa", "\x82\xa0", "\xb1" } },
		{ "missing", "CP1252", { "Aa", "Ba", "Ca", "Da", "0" } },
		{ "lines", "CP1252", { "Fire\n", "Fire", "Fire\n", "Fir\n", "Fire" } },
		{ "tags", "CP1252", { "<FOO>", "m", "z", "<BAR>", "A" } },
	};
	InGame("bg2", files, [&](Map*) {
		for (const Case& one : cases) {
			const std::string title = one.title;
			std::vector<TlkString> strings { { 1, "", "zero" }, { 1, "", title == "lines" ? "one\n" : "one" } };
			for (int i = 0; i < 5; ++i) strings.push_back({ uint16_t(title == "tags" ? 5 : title == "missing" && i % 2 ? 0 : 1), "", one.names[i] });
			core->TLKEncoding.encoding = one.encoding;
			core->GetTokenDictionary()["FOO"] = u"z";
			core->strings = OpenTlk(MakeTlk(strings));
			Spellbook book;
			std::string text;
			for (int i = 0; i < 5; ++i) Learn(book, fmt::format("NAME{}", i).c_str(), 0, 0);
			for (const auto& name : one.names) text += " " + Hex(name);
			text += " ->";
			for (const auto& spell : (book.*Get(PagesOf()))[1][0]->knownSpells) text += fmt::format(" {}", spell->SpellResRef.c_str()[4]);
			s.Line("{} {} ={}", one.title, one.encoding, text);
		}
	});
}

// GA_ for five spells of the innate kind and then a song in the class table of a fighter, or of a druid for how, whose texts "$<number>" go up and down. "game": the book after ApplyKit.
static void ClassAbilitiesByName(Section& s)
{
	for (const char* game : { "bg2", "how", "iwd2" }) {
		Files files;
		std::string rows = "****\n 1\n";
		const std::array<int, 5> texts { 50, 70, 60, 50, 80 };
		for (int i = 0; i < 5; ++i) {
			files[fmt::format("name{}.spl", i)] = OwnSpell("winnate", texts[i], 4, 1);
			rows += fmt::format("A{} GA_NAME{}\n", i, i);
		}
		files["wsong.spl"] = OwnSpell("wsong", 42, 5, 1);
		rows += "A5 GA_WSONG\n";
		const bool druid = std::string(game) == "how";
		files[druid ? "clabdrui.2da" : "clabfi01.2da"] = Table(rows);
		InGame(game, files, [&](Map* map) {
			const bool third = std::string(game) == "iwd2";
			Actor* who = Protagon(map);
			NoLevels(who);
			Put(who, { { IE_CLASS, ClassOf(druid ? "DRUID" : "FIGHTER") }, { IE_KIT, 0 }, { third ? IE_LEVELFIGHTER : IE_LEVEL, 1 } });
			who->CreateDerivedStats();
			Forget(who);
			who->ApplyKit(false, third ? ClassOf("FIGHTER") : 0, 1);
			s.Line("{} = {}", game, PagesText(who->spellbook));
		});
	}
}

// Each name as hexadecimal bytes in the level 0 of all books, known and memorized, without a file. "game name": the numbers that KnowSpell finds, "/" and those of HaveSpell; "after" is how many books know it after RemoveSpell of the number -5.
// The numbers: 0 to 4 * 1000 + 0, 1, 5, 12, 101 and 999, then -5, -1, -101, -999, 5000 and 5101. From -1000 on C++ reads outside of its list of books.
static void NumbersInNames(Section& s)
{
	std::vector<int> numbers;
	for (int thousand = 0; thousand < 5; ++thousand) {
		for (const int rest : { 0, 1, 5, 12, 101, 999 }) numbers.push_back(thousand * 1000 + rest);
	}
	for (const int other : { -5, -1, -101, -999, 5000, 5101 }) numbers.push_back(other);
	for (const char* game : { "bg2", "how", "iwd2" }) {
		InGame(game, {}, [&](Map*) {
			for (const std::string& name : std::vector<std::string> { "SPWI101", "SPWI-5", "SPWI-101", "SPWI 12", "SPWI+12", "SPWI012", "SPWI0x1", "SPWI12A", "SPWI1999", "SPWI", "SPW", "S\xc9WI101", "SPWI1\xc9", "SPWI\xc9" "1", "SPWI5\xe9\xe9" }) {
				Spellbook book;
				for (int type = 0; type < book.GetTypes(); ++type) {
					CRESpellMemorization* page = book.GetSpellMemorization(type, 0);
					auto known = MakeHolder<CREKnownSpell>();
					known->SpellResRef = ResRef(name);
					known->Type = ieWord(type);
					page->knownSpells.push_back(std::move(known));
					auto memorized = MakeHolder<CREMemorizedSpell>();
					memorized->SpellResRef = ResRef(name);
					memorized->Flags = 1;
					page->memorizedSpells.push_back(std::move(memorized));
				}
				std::string knows;
				std::string has;
				for (const int number : numbers) {
					if (book.KnowSpell(number)) knows += fmt::format(" {}", number);
					if (book.HaveSpell(number, 0)) has += fmt::format(" {}", number);
				}
				book.RemoveSpell(-5);
				s.Line("{} {} ={} /{} after {}", game, Hex(name), knows.empty() ? " -" : knows, has.empty() ? " -" : has, book.GetTotalKnownSpellsCount());
			}
		});
	}
}

// As "bonus slots that end" with other pages: more spells than slots with the bonus, a bonus below 0, no slots, and as many spells as slots.
static void BonusEndsWithFewSlots(Section& s)
{
	const std::vector<BonusPage> pages { { 2, 1, 5 }, { 4, -3, 3 }, { 4, -3, 5 }, { 0, 0, 3 }, { 1, -1, 2 }, { 0, 3, 5 }, { 2, 2, 2 }, { 1, 2, 2 } };
	InGame("bg2", {}, [&](Map* map) {
		Actor* who = Protagon(map);
		for (int opcode = 0; opcode < 2; ++opcode) {
			for (const auto& one : std::vector<std::pair<ieDword, ieDword>> { { 9, 0 }, { 3, 0 }, { 2, 0x200 }, { 1, 0xff }, { 2, 0xff }, { 4, 0xff }, { 0, 0xff }, { 0xffffffff, 0xff } }) {
				who->fxqueue = EffectQueue();
				who->fxqueue.SetOwner(who);
				GivePages(who, pages);
				AddBonus(who, { bonusNames[opcode], one.first, one.second, 4, FX_DURATION_INSTANT_WHILE_EQUIPPED });
				EndEffects(who, 4);
				s.Line("{} {:x} {:x} ={}", opcode, one.first, one.second, BonusText(who));
			}
		}
	});
}

// bg2, a member in ar0100 with two memorized wizard spells in one slot and one of a bonus, which an item in slot 4 gives; an effect of slot 5 and a permanent one of slot 6. He comes back (RespawnNameless) in "area": his area, the memorized spells, and the effects that are left as slot:timing.
static void NamelessBonus(Section& s)
{
	for (const char* area : { "AR0110", "AR0100" }) {
		Files files = OwnSpells();
		files["ar0100.ini"] = fmt::format("[nameless]\ndestare={}\npoint=[500.600]\npartyarea=AR0110\npartypoint=[520.620]\nstate=36\n", area);
		InGame("bg2", files, [&](Map* map) {
			Actor* who = AddMember(map, Point(600, 1000));
			Forget(who);
			who->fxqueue = EffectQueue();
			who->fxqueue.SetOwner(who);
			who->spellbook.SetMemorizableSpellsCount(1, 1, 0, false);
			who->spellbook.SetMemorizableSpellsCount(1, 1, 0, true);
			for (const char* name : { "SPWI101", "SPWI102" }) Learn(who->spellbook, name, 1, 0);
			AddBonus(who, { bonusNames[1], 1, 1, 4, FX_DURATION_INSTANT_WHILE_EQUIPPED });
			AddBonus(who, { "StrengthModifier", 0, 0, 5, FX_DURATION_INSTANT_WHILE_EQUIPPED });
			AddBonus(who, { "StrengthModifier", 0, 0, 6, FX_DURATION_INSTANT_PERMANENT });
			delete map->INISpawn;
			map->INISpawn = new IniSpawn(map, ResRef("ar0100"));
			endsEquipping = true;
			map->INISpawn->RespawnNameless();
			endsEquipping = false;
			std::string text;
			for (const auto& spell : (who->spellbook.*Get(PagesOf()))[1][0]->memorizedSpells) text += " " + Text(spell->SpellResRef);
			text += " effects";
			auto iter = who->fxqueue.GetFirstEffect();
			while (const Effect* fx = who->fxqueue.GetNextEffect(iter)) {
				if (fx->TimingMode != FX_DURATION_JUST_EXPIRED) text += fmt::format(" {}:{}", fx->InventorySlot, fx->TimingMode);
			}
			s.Line("{} = {}{}", area, Text(who->AreaName), text);
		});
	}
}

// The creature files of each game: "known", how many of them have another book or level than their page, then CreateSorcererMemory for each book, which goes by the book and the level of the spell.
static void FilledCreatures(Section& s)
{
	for (const char* game : { "bg1", "bg2", "iwd", "iwd2", "pst" }) {
		InGame(game, {}, [&](Map*) {
			for (const char* kind : { "cre", "chr" }) {
				Actor* who = LoadActor(ReadAll(RepoPath(formats + kind + "/" + game + "." + kind)));
				int known = 0;
				int others = 0;
				for (const auto& book : who->spellbook.*Get(PagesOf())) {
					for (size_t level = 0; level < book.size(); ++level) {
						for (const auto& spell : book[level]->knownSpells) {
							++known;
							if (spell->Type != book[level]->Type || spell->Level != level || book[level]->Level != level) ++others;
						}
					}
				}
				for (int type = 0; type < who->spellbook.GetTypes(); ++type) who->spellbook.CreateSorcererMemory(type);
				s.Line("{} {} known {} others {} memorized {}", game, kind, known, others, who->spellbook.GetTotalMemorizedSpellsCount());
			}
		});
	}
}

// The number of slots of one level of the wizards after each count in turn, "base" or "bonus" count = slots/with the bonus. They have 16 bits.
static void SlotsThatWrap(Section& s)
{
	InGame("bg2", {}, [&](Map*) {
		Spellbook book;
		for (const auto& one : std::vector<std::pair<bool, int>> {
			     { true, 5 }, { false, 2 }, { true, 3 }, { false, 4 }, { true, -5 }, { false, 1 }, { true, -5 }, { false, 7 }, { false, 65535 }, { true, 3 }, { false, -1 }, { true, 65535 }, { true, 70000 }, { false, 70000 },
			     { true, 0 }, { true, -70000 }, { false, -70000 }, { true, 65536 }, { false, 65536 }, { true, 4 }, { false, 40000 }, { true, 0 }, { false, 2 } }) {
			book.SetMemorizableSpellsCount(one.second, 1, 0, one.first);
			s.Line("{} {} = {}/{}", one.first ? "bonus" : "base", one.second, book.GetMemorizableSpellsCount(1, 0, false), book.GetMemorizableSpellsCount(1, 0, true));
		}
	});
}

// The class table of a fighter has only RA_2102 at level 1. "game remove": the book of one who knew SPWI101 and SPWI102 as a wizard, after ApplyKit gives the abilities (0) or takes them away (1).
static void TakenAgain(Section& s)
{
	for (const char* game : { "bg2", "iwd2" }) {
		Files files = OwnSpells();
		files["clabfi01.2da"] = Table("****\n 1\nA1 RA_2102\n");
		InGame(game, files, [&](Map* map) {
			const bool third = std::string(game) == "iwd2";
			for (const bool remove : { false, true }) {
				Actor* who = Protagon(map);
				NoLevels(who);
				Put(who, { { IE_CLASS, ClassOf("FIGHTER") }, { IE_KIT, 0 }, { third ? IE_LEVELFIGHTER : IE_LEVEL, 1 } });
				who->CreateDerivedStats();
				Forget(who);
				for (const char* name : { "SPWI101", "SPWI102" }) Learn(who->spellbook, name, 0, third ? 1 << IE_IWD2_SPELL_WIZARD : 0);
				who->ApplyKit(remove, third ? ClassOf("FIGHTER") : 0, 0);
				s.Line("{} {} = {}", game, int(remove), PagesText(who->spellbook));
			}
		});
	}
}

// iwd2: SPWI105 with the level 0 in its file, and in listspll.2da the level 1 for bards and sorcerers and 2 for wizards. "classes": the pages after learning it once and then twice, without memorizing
static void LearningLevelZero(Section& s)
{
	Files files = Iwd2Lists();
	files["spwi105.spl"] = OwnSpell("wmagic1", 36, 1, 0);
	files["listspll.2da"] += "5 1 0 0 0 0 1 2 SPWI105\n";
	InGame("iwd2", files, [&](Map*) {
		for (const unsigned int classes : { 0x21, 0x60, 0x41 }) {
			Spellbook book;
			const int first = Learn(book, "SPWI105", 0, classes);
			const std::string once = PagesText(book);
			const int second = Learn(book, "SPWI105", 0, classes);
			s.Line("{:x} = {} {} again {} {}", classes, first, once, second, PagesText(book));
		}
	});
}

// bg2, own mxsplwis.2da. Levels of the priests with "slots/with the bonus" 4/4, 0/0, 0/3, 1/1, 3/5: the slots with the bonus after BonusSpells for each wisdom from 15 on.
static void SlotsOfAbilities(Section& s)
{
	InGame("bg2", { { "mxsplwis.2da", Table("0\n 1 2 3 4 5 6 7\n16 3 1 4 1 5 9 2\n17 0 5 5 1 1 1 1\n18 -1 2 7 0 6 1 8\n") } }, [&](Map*) {
		for (const int wisdom : { 16, 17, 18 }) {
			Spellbook book;
			const std::vector<std::pair<int, int>> pages { { 4, 4 }, { 0, 0 }, { 0, 3 }, { 1, 1 }, { 3, 5 } };
			for (size_t level = 0; level < pages.size(); ++level) {
				CRESpellMemorization* page = book.GetSpellMemorization(0, unsigned(level));
				page->SlotCount = ieWord(pages[level].first);
				page->SlotCountWithBonus = ieWord(pages[level].second);
			}
			book.BonusSpells(0, wisdom);
			std::string text;
			for (unsigned int level = 0; level < pages.size(); ++level) text += fmt::format(" {}/{}", book.GetMemorizableSpellsCount(0, level, false), book.GetMemorizableSpellsCount(0, level, true));
			s.Line("{} ={}", wisdom, text);
		}
	});
}

// bg2, a book with SPWI101 and SPWI102 in two of three slots, of which SPWI101 is used up, and one more SPWI101 without a slot in the next level. The player has chosen a list of SPPR101; then "change": the list for the action bar and the pages after it.
static void ChosenListAndChanges(Section& s)
{
	InGame("bg2", OwnSpells(), [&](Map* map) {
		Actor* other = Protagon(map);
		Forget(other);
		const std::vector<std::pair<const char*, std::function<void(Spellbook&)>>> changes {
			{ "nothing", [](Spellbook&) {} },
			{ "SetMemorizableSpellsCount", [](Spellbook& book) { book.SetMemorizableSpellsCount(4, 1, 0, false); } },
			{ "SetMemorizableSpellsCount-bonus", [](Spellbook& book) { book.SetMemorizableSpellsCount(1, 1, 0, true); } },
			{ "ClearBonus", [](Spellbook& book) { book.ClearBonus(); } },
			{ "LearnSpell", [](Spellbook& book) { Learn(book, "SPWI103", 0, 0); } },
			{ "LearnSpell-memorized", [](Spellbook& book) { Learn(book, "SPWI103", 1, 0); } },
			{ "HaveSpell", [](Spellbook& book) { book.HaveSpell(ResRef("SPWI102"), 0); } },
			{ "HaveSpell-deplete", [](Spellbook& book) { book.HaveSpell(ResRef("SPWI102"), HS_DEPLETE); } },
			{ "DepleteSpell", [](Spellbook& book) { book.DepleteSpell(1); } },
			{ "UnmemorizeSpell", [](Spellbook& book) { book.UnmemorizeSpell(ResRef("SPWI102"), false); } },
			{ "UnmemorizeSpell-deplete", [](Spellbook& book) { book.UnmemorizeSpell(ResRef("SPWI102"), true); } },
			{ "ChargeSpell", [](Spellbook& book) { book.ChargeSpell(ResRef("SPWI101"), 1); } },
			{ "ChargeAllSpells", [](Spellbook& book) { book.ChargeAllSpells(); } },
			{ "CreateSorcererMemory", [](Spellbook& book) { book.CreateSorcererMemory(1); } },
			{ "RemoveSpell", [](Spellbook& book) { book.RemoveSpell(ResRef("SPWI102")); } },
			{ "RemoveSpell-known", [](Spellbook& book) { book.RemoveSpell(ResRef("SPWI102"), true); } },
			{ "RemoveSpell-number", [](Spellbook& book) { book.RemoveSpell(2102); } },
			{ "RemoveSpell-other", [](Spellbook& book) { book.RemoveSpell(ResRef("SPWI104")); } },
			{ "CopyFrom", [&](Spellbook& book) { book.CopyFrom(other); } },
		};
		for (const auto& one : changes) {
			Spellbook book;
			book.SetMemorizableSpellsCount(3, 1, 0, false);
			for (const char* name : { "SPWI101", "SPWI102" }) Learn(book, name, 1, 0);
			book.HaveSpell(ResRef("SPWI101"), HS_DEPLETE);
			CRESpellMemorization* page = book.GetSpellMemorization(1, 1);
			for (int i = 0; i < 2; ++i) {
				auto spell = MakeHolder<CREMemorizedSpell>();
				spell->SpellResRef = ResRef("SPWI101");
				spell->Flags = 0;
				page->memorizedSpells.push_back(std::move(spell));
			}
			book.SetCustomSpellInfo({ ResRef("SPPR101") }, ResRef(), 0);
			one.second(book);
			std::string names;
			SpellExtHeader entry;
			for (int i = 0; book.GetSpellInfo(entry, 0xffff, i); ++i) names += fmt::format(" {}", entry.spellName);
			s.Line("{} = list{} pages {}", one.first, names.empty() ? " -" : names, PagesText(book));
		}
		Spellbook book;
		book.SetMemorizableSpellsCount(3, 1, 0, false);
		Learn(book, "SPWI101", 1, 0);
		auto spell = MakeHolder<CREMemorizedSpell>();
		spell->Flags = 1;
		book.GetSpellMemorization(1, 0)->memorizedSpells.push_back(std::move(spell));
		s.Line("spells without a name = {}", book.CountSpells(ResRef(), 1, 0));
	});
}

// "game kind level": what learning a spell with this kind and level in its file answers, and the book.
static void KindsAndLevels(Section& s)
{
	for (const char* game : { "bg2", "how" }) {
		Files files;
		for (int kind = 0; kind < 8; ++kind) {
			for (const int level : { 0, 1, 9 }) files[fmt::format("kind{}{}.spl", kind, level)] = OwnSpell("wmagic1", 36, kind, level);
		}
		InGame(game, files, [&](Map*) {
			for (int kind = 0; kind < 8; ++kind) {
				for (const int level : { 0, 1, 9 }) {
					Spellbook book;
					const int answer = Learn(book, fmt::format("KIND{}{}", kind, level).c_str(), 0, 0);
					s.Line("{} {} {} = {} {}", game, kind, level, answer, PagesText(book));
				}
			}
		});
	}
}

// bg2: "source copy", the masks of the books without memorizing. The source knows SPPR101 and SPWI101 with two slots for each; the pages of the copy after ChargeAllSpells.
static void CopiesOfSorcerers(Section& s)
{
	InGame("bg2", OwnSpells(), [&](Map* map) {
		for (const auto& one : std::vector<std::pair<int, int>> { { 2, 0 }, { 0, 2 }, { 2, 1 }, { 3, 2 } }) {
			Actor* source = Protagon(map);
			Actor* copy = Protagon(map);
			Forget(source);
			source->spellbook.*Get(SorcererOf()) = one.first;
			copy->spellbook.*Get(SorcererOf()) = one.second;
			for (int type = 0; type < 2; ++type) source->spellbook.SetMemorizableSpellsCount(2, type, 0, false);
			for (const char* name : { "SPPR101", "SPWI101" }) Learn(source->spellbook, name, 0, 0);
			copy->spellbook.CopyFrom(source);
			copy->spellbook.ChargeAllSpells();
			s.Line("{} {} = {}", one.first, one.second, PagesText(copy->spellbook));
			Gone(map, source);
			Gone(map, copy);
		}
	});
}

// bg2, a spell with three headers of "levels". The header n has the form n + 1, the icon ICON<n>, the target n + 2, n targets, the range 0x100 + n, the casting time 0x10100 + n and the projectile n + 5, and the spell has the icon SPELLICO: the entry of the list.
static void HeadersOfEntries(Section& s)
{
	Files files;
	const std::vector<std::array<int, 3>> cases { { 1, 1, 1 }, { 0, 0, 0 }, { 0, 0, 1 }, { 0, 1, 0 }, { 1, 0, 1 }, { 0, 0, 2 }, { 9, 0, 0 } };
	for (size_t i = 0; i < cases.size(); ++i) {
		std::string bytes = OwnSpell("wmagic1", 36, 1, 1);
		bytes.replace(0x3a, 8, "SPELLICO");
		for (int n = 0; n < 3; ++n) {
			const size_t at = 114 + 40 * n;
			bytes = Patched(bytes, at, n + 1, 1);
			bytes.replace(at + 4, 8, "ICON" + std::to_string(n) + std::string(3, '\0'));
			bytes = Patched(bytes, at + 12, n + 2, 1);
			bytes = Patched(bytes, at + 13, n, 1);
			bytes = Patched(bytes, at + 14, 0x100 + n, 2);
			bytes = Patched(bytes, at + 16, cases[i][n], 2);
			bytes = Patched(bytes, at + 18, 0x10100 + n);
			bytes = Patched(bytes, at + 38, n + 5, 2);
		}
		files[fmt::format("head{}.spl", i)] = bytes;
	}
	InGame("bg2", files, [&](Map*) {
		for (size_t i = 0; i < cases.size(); ++i) {
			Spellbook book;
			book.SetMemorizableSpellsCount(1, 1, 0, false);
			Learn(book, fmt::format("HEAD{}", i).c_str(), 1, 0);
			s.Line("{} {} {} ={}", cases[i][0], cases[i][1], cases[i][2], ListText(book));
		}
	});
}

// iwd2, the class table of a fighter with "first second" at level 1: the pages after ApplyKit. FS_ does not learn a song that is memorized, FA_ learns an ability again.
static void AbilitiesForTheirNames(Section& s)
{
	for (const auto& one : std::vector<std::pair<const char*, const char*>> { { "GA_WSONG", "FS_WSONG" }, { "GA_SPIN101", "FS_SPIN101" }, { "GA_SPIN101", "FA_SPIN101" }, { "FS_WSONG", "FS_WSONG" }, { "FA_SPIN101", "FA_SPIN101" }, { "FS_SPIN101", "****" } }) {
		Files files = OwnSpells();
		files["clabfi01.2da"] = Table(fmt::format("****\n 1\nA1 {}\nA2 {}\n", one.first, one.second));
		InGame("iwd2", files, [&](Map* map) {
			Actor* who = Protagon(map);
			NoLevels(who);
			Put(who, { { IE_CLASS, ClassOf("FIGHTER") }, { IE_KIT, 0 }, { IE_LEVELFIGHTER, 1 } });
			who->CreateDerivedStats();
			Forget(who);
			who->ApplyKit(false, ClassOf("FIGHTER"), 1);
			s.Line("{} {} = {}", one.first, one.second, PagesText(who->spellbook));
		});
	}
}

// bg2, one with a book of priests and one of wizards without memorizing, with 1 slot and 3 with the bonus in each: SPPR101 is memorized and used up, SPWI101 only known. "hours": the pages after Rest.
static void BooksAfterRest(Section& s)
{
	InGame("bg2", OwnSpells(), [&](Map* map) {
		Actor* who = AddMember(map, Point(600, 1000));
		Forget(who);
		who->spellbook.*Get(SorcererOf()) = 2;
		for (int type = 0; type < 2; ++type) {
			who->spellbook.SetMemorizableSpellsCount(1, type, 0, false);
			who->spellbook.SetMemorizableSpellsCount(2, type, 0, true);
			Learn(who->spellbook, type ? "SPWI101" : "SPPR101", type == 0, 0);
		}
		who->spellbook.HaveSpell(ResRef("SPPR101"), HS_DEPLETE);
		s.Line("0 = {}", PagesText(who->spellbook));
		who->Rest(8);
		s.Line("8 = {}", PagesText(who->spellbook));
	});
}

// Own tables of bonus spells. "game class": the slots with the bonus of a caster of level 5 with 4 slots in the first level of each book, after a refresh with effects that make the wisdom 14 to 15, the intelligence 12 to 14 and the charisma 16 to 19.
static void BonusSpellsByStat(Section& s)
{
	const std::string rows = Table("0\n 1 2 3 4 5 6 7 8 9\n12 1 0 0 0 0 0 0 0 0\n14 2 0 0 0 0 0 0 0 0\n15 3 0 0 0 0 0 0 0 0\n16 4 0 0 0 0 0 0 0 0\n19 5 0 0 0 0 0 0 0 0\n");
	const std::vector<std::pair<const char*, int>> second { { "CLERIC", IE_LEVEL }, { "DRUID", IE_LEVEL }, { "MAGE", IE_LEVEL }, { "FIGHTER", IE_LEVEL } };
	const std::vector<std::pair<const char*, int>> third { { "BARD", IE_LEVELBARD }, { "CLERIC", IE_LEVELCLERIC }, { "DRUID", IE_LEVELDRUID }, { "PALADIN", IE_LEVELPALADIN }, { "RANGER", IE_LEVELRANGER }, { "SORCERER", IE_LEVELSORCERER }, { "WIZARD", IE_LEVELMAGE }, { "FIGHTER", IE_LEVELFIGHTER } };
	for (const char* game : { "bg2", "iwd2" }) {
		const bool isThird = std::string(game) == "iwd2";
		InGame(game, { { isThird ? "mxsplbon.2da" : "mxsplwis.2da", rows } }, [&](Map* map) {
			for (const auto& one : isThird ? third : second) {
				Actor* who = Protagon(map);
				NoLevels(who);
				Put(who, { { IE_CLASS, ClassOf(one.first) }, { IE_KIT, 0 }, { one.second, 5 }, { IE_INT, 12 }, { IE_WIS, 14 }, { IE_CHR, 16 } });
				who->CreateDerivedStats();
				Forget(who);
				for (int type = 0; type < who->spellbook.GetTypes(); ++type) who->spellbook.SetMemorizableSpellsCount(4, type, 0, false);
				who->fxqueue = EffectQueue();
				who->fxqueue.SetOwner(who);
				AddBonus(who, { "WisdomModifier", 1, 0, 4, FX_DURATION_INSTANT_WHILE_EQUIPPED });
				AddBonus(who, { "IntelligenceModifier", 2, 0, 4, FX_DURATION_INSTANT_WHILE_EQUIPPED });
				AddBonus(who, { "CharismaModifier", 3, 0, 4, FX_DURATION_INSTANT_WHILE_EQUIPPED });
				who->RefreshEffects();
				s.Line("{} {} {} {} {} ={}", game, one.first, who->GetStat(IE_INT), who->GetStat(IE_WIS), who->GetStat(IE_CHR), SlotsLine(who));
				Gone(map, who);
			}
		});
	}
}

// iwd2, SPWI105 of level 0 that is known at level 3 already, "classes second-classes": learned again without a level it is looked for in all levels of the book. The second mask has two bits, as with one bit MemorizeSpell of C++ reads the page of level 65535 and crashes.
static void LevelZeroElsewhere(Section& s)
{
	Files files = Iwd2Lists();
	files["spwi105.spl"] = OwnSpell("wmagic1", 36, 1, 0);
	files["listspll.2da"] += "5 1 0 0 0 0 1 2 SPWI105\n";
	InGame("iwd2", files, [&](Map*) {
		for (const auto& one : std::vector<std::pair<unsigned int, unsigned int>> { { 0x20, 0x60 }, { 0x1, 0x21 } }) {
			Spellbook book;
			const int first = Learn(book, "SPWI105", 0, one.first, 0, 3);
			const int second = Learn(book, "SPWI105", 0, one.second);
			s.Line("{:x} {:x} = {} {} {}", one.first, one.second, first, second, PagesText(book));
		}
	});
}

// The file of an item of gemrb/tests/resources/world with only these effects while it is worn { opcode, target, parameter 1, parameter 2 }, and with none in its abilities
static std::string WornWith(const std::string& name, const std::vector<std::array<uint32_t, 4>>& effects)
{
	std::string bytes = WorldItem(name);
	for (size_t i = 0; i < size_t(uint8_t(bytes[0x68])); ++i) bytes = Patched(bytes, At(bytes, 0x64) + i * 0x38 + 30, 0, 4);
	bytes = Patched(Patched(Patched(bytes, 0x6a, uint32_t(bytes.size())), 0x6e, 0, 2), 0x70, uint32_t(effects.size()), 2);
	for (const auto& fx : effects) {
		bytes += Number(fx[0], 2) + Number(fx[1], 1) + Number(0, 1) + Number(fx[2]) + Number(fx[3]) + Number(FX_DURATION_INSTANT_WHILE_EQUIPPED, 1) + std::string(5, 0) + Number(100, 1) + std::string(29, 0);
	}
	return bytes;
}

static const char* const wisdomTable = "2DA V1.0\n0\n 1 2 3 4 5 6 7 8 9\n10 0 0 0 0 0 0 0 0 0\n13 1 0 0 0 0 0 0 0 0\n18 1 0 0 0 0 0 0 0 0\n";

// WMORE is WRING with 2 slots of the first level for priests and wizards, and WPLAINH is WHELM without effects. The real effects apply here.
// "who": the pages of a member with 1 slot in the first two levels of both books, then with both things on, with all slots filled, and without the helmet, and "list" is what he has of a list with SPWI102 only.
// Then the ring comes off. "sorcerer" chooses freely in both books. "cleric" has the wisdom 18, which gives one more slot of the first level.
static void WornBonusSlots(Section& s)
{
	Files files = OwnSpells();
	files["mxsplwis.2da"] = wisdomTable;
	// the opcodes 3e and 2a of bonusNames
	files["wmore.itm"] = WornWith("wring", { { 0x3e, 1, 2, 1 }, { 0x2a, 1, 2, 1 } });
	files["wplainh.itm"] = WornWith("whelm", {});
	InGame("bg2", files, [&](Map* map) {
		for (const std::string kind : { "member", "sorcerer", "cleric" }) {
			Actor* who = AddMember(map, Point(600, 1000));
			Forget(who);
			who->fxqueue = EffectQueue();
			who->fxqueue.SetOwner(who);
			NoLevels(who);
			Put(who, { { IE_CLASS, 2 }, { IE_LEVEL, 5 }, { IE_WIS, 10 } });
			if (kind == "cleric") Put(who, { { IE_CLASS, 3 }, { IE_LEVELCLERIC, 5 }, { IE_WIS, 18 } });
			Spellbook& book = who->spellbook;
			book.*Get(SorcererOf()) = kind == "sorcerer" ? 3 : 0;
			for (int type = 0; type < 2; ++type) {
				for (int level = 0; level < 2; ++level) book.SetMemorizableSpellsCount(1, type, level, false);
			}
			for (const char* name : { "SPPR101", "SPPR103", "SPPR201", "SPWI101", "SPWI102", "SPWI201" }) Learn(book, name, 0, 0);
			recording = false;
			const auto line = [&](const char* title) { s.Line("{} {} = {}", kind, title, PagesText(book)); };
			line("before");
			Wear(who, "r:wmore h:wplainh");
			who->inventory.EquipItem(SlotOf("r"));
			who->inventory.EquipItem(SlotOf("h"));
			line("worn");
			if (kind == "sorcerer") {
				book.ChargeAllSpells();
			} else {
				for (auto& pages : book.*Get(PagesOf())) {
					for (const auto& page : pages) {
						for (size_t n = 0; !page->knownSpells.empty() && page->memorizedSpells.size() < page->SlotCountWithBonus; ++n) {
							if (!book.MemorizeSpell(page->knownSpells[n % page->knownSpells.size()], true)) Fail(__LINE__);
						}
					}
				}
			}
			book.SetCustomSpellInfo({ ResRef("SPWI102") }, ResRef(), 0);
			line("filled");
			who->inventory.RemoveItem(SlotOf("h"));
			line("without the helmet");
			s.Line("{} list without the helmet ={}", kind, ListText(book));
			who->inventory.RemoveItem(SlotOf("r"));
			line("without the ring");
			s.Line("{} list without the ring ={}", kind, ListText(book));
			recording = true;
		}
	});
}

// The creature files of EquippedInFiles, of which bg2 is a cleric with the wisdom 18 and iwd2 also has the level 5 of a cleric and the wisdom 13, and a table of bonus slots. "game number things": his book after loading, then after a refresh.
static void BooksAndThings(Section& s)
{
	for (const std::string game : { "bg2", "iwd2" }) {
		InGame(game, { { "mxsplwis.2da", wisdomTable }, { "mxsplbon.2da", wisdomTable } }, [&](Map*) {
			for (const int number : { 0, -1 }) {
				for (const char* things : { "w0:wsword", "w1:wdagger", "-" }) {
					std::string bytes = CreatureWith(game, things, number, 0);
					bytes = game == "bg2" ? Patched(Patched(bytes, 0x273, 3, 1), 0x23b, 18, 1) : Patched(bytes, 0x8d, 5, 1);
					Actor* who = LoadActor(bytes);
					s.Line("{} {} {} = {}", game, number, things, PagesText(who->spellbook));
					who->RefreshEffects();
					s.Line("{} {} {} refreshed = {}", game, number, things, PagesText(who->spellbook));
				}
			}
		});
	}
}

static void BookVectors(VectorFile& file)
{
	Guarded(file, "books steps bg2", [&] { MoreSpellSteps(file, "bg2", 670, 1 << 1); });
	Guarded(file, "books steps how", [&] { MoreSpellSteps(file, "how", 6701, 1 << 0 | 1 << 3); });
	Guarded(file, "books steps iwd2", [&] { MoreSpellSteps(file, "iwd2", 6702, 1 << 0 | 1 << 5 | 1 << 7); });
	const std::vector<std::pair<const char*, void (*)(Section&)>> sections {
		{ "copies of spell books", Copies },
		{ "learning spells in iwd2", Iwd2Learning },
		{ "abilities taken by number", TakenAbilities },
		{ "bonus slots that end", BonusEnds },
		{ "names of known spells", NamesOfKnownSpells },
		{ "class abilities by name", ClassAbilitiesByName },
		{ "numbers in names", NumbersInNames },
		{ "bonus slots with few of them left", BonusEndsWithFewSlots },
		{ "the nameless one loses bonus spells", NamelessBonus },
		{ "creatures that memorize all", FilledCreatures },
		{ "counts of slots that wrap", SlotsThatWrap },
		{ "abilities taken again", TakenAgain },
		{ "learning a spell of level 0 in iwd2", LearningLevelZero },
		{ "bonus slots of abilities", SlotsOfAbilities },
		{ "a chosen list and changes of the book", ChosenListAndChanges },
		{ "learning each kind and level", KindsAndLevels },
		{ "copies of books without memorizing", CopiesOfSorcerers },
		{ "headers of entries for the action bar", HeadersOfEntries },
		{ "abilities learned for their names", AbilitiesForTheirNames },
		{ "books after a rest", BooksAfterRest },
		{ "bonus spells by class and stat", BonusSpellsByStat },
		{ "a spell of level 0 known at another level", LevelZeroElsewhere },
		{ "bonus slots of worn items", WornBonusSlots },
		{ "books of creatures with items", BooksAndThings },
	};
	for (const auto& section : sections) {
		Guarded(file, section.first, [&] {
			Section s(file, section.first, Section::ALL);
			section.second(s);
		});
	}
}

static void KnownBooks(VectorFile& file)
{
	// bg2, a copy of a book with two times SPWI101 in 2 slots. The copy casts one; then the source is charged.
	Guarded(file, "known books copy", [&] {
		Section s(file, "a copied book shares its spells (D900)", Section::ALL);
		InGame("bg2", OwnSpells(), [&](Map* map) {
			Actor* source = Protagon(map);
			Actor* copy = Protagon(map);
			Forget(source);
			source->spellbook.SetMemorizableSpellsCount(2, 1, 0, false);
			Learn(source->spellbook, "SPWI101", 1, 0);
			source->spellbook.MemorizeSpell(source->spellbook.GetKnownSpell(1, 0, 0), true);
			copy->spellbook.CopyFrom(source);
			copy->spellbook.HaveSpell(ResRef("SPWI101"), HS_DEPLETE);
			s.Line("copy casts: source {}", PagesText(source->spellbook));
			s.Line("copy casts: copy {}", PagesText(copy->spellbook));
			source->spellbook.ChargeAllSpells();
			s.Line("source rests: copy {}", PagesText(copy->spellbook));
		});
	});

	// bg2: a list is made, then the spells go without a new one. "case": the book, the list
	Guarded(file, "known books list", [&] {
		Section s(file, "an old list for the action bar (D901)", Section::ALL);
		InGame("bg2", OwnSpells(), [&](Map* map) {
			for (const bool charges : { false, true }) {
				Spellbook book;
				book.SetBookType(2);
				book.SetMemorizableSpellsCount(1, 1, 0, false);
				Learn(book, "SPWI101", 1, 0);
				ListText(book);
				book.SetMemorizableSpellsCount(0, 1, 0, false);
				if (charges) {
					book.ChargeAllSpells();
				} else {
					book.CreateSorcererMemory(1);
				}
				s.Line("{} {} | list{}", charges ? "ChargeAllSpells" : "CreateSorcererMemory", PagesText(book), ListText(book));
			}
			Actor* who = Protagon(map);
			Forget(who);
			who->spellbook.SetMemorizableSpellsCount(1, 1, 0, false);
			who->spellbook.SetMemorizableSpellsCount(1, 1, 0, true);
			for (const char* name : { "SPWI101", "SPWI102" }) Learn(who->spellbook, name, 1, 0);
			ListText(who->spellbook);
			AddBonus(who, { bonusNames[1], 1, 1, 4, FX_DURATION_INSTANT_WHILE_EQUIPPED });
			EndEffects(who, 4);
			s.Line("RemoveEquippingEffects {} | list{}", PagesText(who->spellbook), ListText(who->spellbook));
		});
	});

	// bg2, an effect with parameter 2 = 0x200 for a book of that many levels ends. "levels parameter 1": levels afterwards
	Guarded(file, "known books bonus", [&] {
		Section s(file, "a bonus for one level behind the last one (D902)", Section::ALL);
		InGame("bg2", {}, [&](Map* map) {
			for (const auto& one : std::vector<std::pair<int, ieDword>> { { 2, 1 }, { 2, 2 }, { 2, 3 }, { 0, 0 }, { 17, 16 }, { 17, 17 } }) {
				Actor* who = Protagon(map);
				Forget(who);
				if (one.first) who->spellbook.GetSpellMemorization(1, one.first - 1);
				AddBonus(who, { bonusNames[1], one.second, 0x200, 4, FX_DURATION_INSTANT_WHILE_EQUIPPED });
				const auto end = [&] { EndEffects(who, 4); };
				const std::string crash = CrashOrNot(end);
				if (crash == "no crash") end();
				s.Line("{} {} {} {}", one.first, one.second, crash, who->spellbook.GetSpellLevelCount(1));
				Gone(map, who);
			}
		});
	});

	// iwd2 with the lists of "learning spells in iwd2". "name classes level" for a book that knows the spell at the level "known" as a bard
	Guarded(file, "known books learning", [&] {
		Section s(file, "learning a spell of iwd2 without a place for it (D903)", Section::ALL);
		Files files = Iwd2Lists();
		files["spwi105.spl"] = OwnSpell("wmagic1", 36, 1, 0);
		InGame("iwd2", files, [&](Map*) {
			struct Case {
				const char* name;
				unsigned int classes;
				int known;
				int level;
			};
			// The first one reads the page behind the last one. New memory gets a pattern, or what lies there by chance decides whether that crashes.
			mallopt(M_PERTURB, 0x5a);
			// not SPWI105 with 1, 0 and -1: C++ reads outside of its memory there, and crashes in most runs only
			for (const Case& one : std::vector<Case> { { "SPWI201", 0x21, 0, 0 }, { "SPWI201", 0x21, 1, 1 }, { "SPWI105", 1, -1, -1 } }) {
				Spellbook book;
				if (one.known >= 0) Learn(book, one.name, 0, 1, 0, one.known);
				s.Line("{} {:x} {} {} {}", one.name, one.classes, one.known, one.level, CrashOrNot([&] { Learn(book, one.name, 1, one.classes, 0, one.level); }));
			}
		});
	});

	// "game" with SPWI101, and in the book a spell NOFILE that has no file: learning, with ORDERED_KNOWN_SPELLS in bg2
	Guarded(file, "known books file", [&] {
		Section s(file, "learning beside a spell without a file (D904)", Section::ALL);
		for (const char* game : { "bg2", "how" }) {
			InGame(game, OwnSpells(), [&](Map*) {
				Spellbook book;
				auto spell = MakeHolder<CREKnownSpell>();
				spell->SpellResRef = ResRef("NOFILE");
				spell->Type = 1;
				spell->Level = 0;
				book.GetSpellMemorization(1, 0)->knownSpells.push_back(spell);
				s.Line("{} {}", game, CrashOrNot([&] { Learn(book, "SPWI101", 0, 0); }));
			});
		}
	});

	// "level": SetMemorizableSpellsCount of bg2
	Guarded(file, "known books slots", [&] {
		Section s(file, "slots for a level that no book has (D905)", Section::ALL);
		InGame("bg2", {}, [&](Map*) {
			for (const unsigned int level : { 16, 17, 100 }) {
				Spellbook book;
				s.Line("{} {}", level, CrashOrNot([&] { book.SetMemorizableSpellsCount(1, 1, level, false); }));
			}
		});
	});

	// bg2, three levels of the wizards (1) or priests (0) with 2 slots, and an effect with parameter 2 = 0x200. "opcode parameter 1": the slots with the bonus after the opcode did its work;
	// then with 4 slots with the bonus and 4 spells in each level the memorized spells of each level after the effect has ended. Parameter 1 = 0 crashes in the opcode of the priests.
	Guarded(file, "known books one level", [&] {
		Section s(file, "a bonus for one level takes from the next one (D902)", Section::ALL);
		InGame("bg2", {}, [&](Map* map) {
			for (int opcode = 0; opcode < 2; ++opcode) {
				for (const ieDword parameter1 : { 1, 2, 3 }) {
					Actor* who = Protagon(map);
					who->fxqueue = EffectQueue();
					who->fxqueue.SetOwner(who);
					GivePages(who, { { 2, 0, 0 }, { 2, 0, 0 }, { 2, 0, 0 } });
					AddBonus(who, { bonusNames[opcode], parameter1, 0x200, 4, FX_DURATION_INSTANT_WHILE_EQUIPPED });
					who->fxqueue.ApplyAllEffects(who);
					std::string slots;
					for (int level = 0; level < 3; ++level) slots += fmt::format(" {}", who->spellbook.GetMemorizableSpellsCount(opcode, level, true));
					GivePages(who, { { 2, 2, 4 }, { 2, 2, 4 }, { 2, 2, 4 } });
					EndEffects(who, 4);
					std::string left;
					for (int level = 0; level < 3; ++level) left += fmt::format(" {}", who->spellbook.GetMemorizedSpellsCount(opcode, level, false));
					s.Line("{} {} slots{} left{}", opcode, parameter1, slots, left);
					Gone(map, who);
				}
			}
		});
	});

	// iwd2, SPPR101 learned without memorizing into each book of a caster, with a slot in the level 0: the slots of the book afterwards. Songs are book 9 and the innate abilities book 8.
	Guarded(file, "known books paladin", [&] {
		Section s(file, "a spell of a paladin brings a slot (D906)", Section::ALL);
		InGame("iwd2", OwnSpells(), [&](Map*) {
			for (int type = 0; type < 11; ++type) {
				Spellbook book;
				book.SetMemorizableSpellsCount(1, type, 0, false);
				Learn(book, "SPPR101", 0, 1 << type);
				s.Line("{} {} {}", type, book.GetMemorizableSpellsCount(type, 0, false), book.GetMemorizableSpellsCount(type, 0, true));
			}
		});
	});

	// bg2, each of three levels of the wizards has "slots, slots with the bonus, memorized"; the effects "parameter 1/parameter 2" of one item end: how many spells each level has left
	Guarded(file, "known books own slots", [&] {
		Section s(file, "spells go that still have a slot (D907)", Section::ALL);
		InGame("bg2", {}, [&](Map* map) {
			struct Case {
				BonusPage page;
				std::vector<std::pair<int, int>> effects;
			};
			for (const Case& one : std::vector<Case> { { { 1, 3, 3 }, { { 1, 2 } } }, { { 1, 3, 3 }, { { 3, 2 } } }, { { 2, -1, 4 }, { { -3, 1 } } }, { { 1, 3, 2 }, { { 1, 2 }, { 1, 2 } } }, { { 1, 3, 4 }, { { 1, 2 }, { 1, 2 } } }, { { 1, 5, 6 }, { { 1, 1 }, { 1, 3 }, { 1, 7 } } }, { { 2, 4, 5 }, { { 1, 0 }, { 1, 3 } } }, { { 1, 4, 5 }, { { 3, 1 }, { -1, 1 } } }, { { 1, 4, 5 }, { { -1, 1 }, { 3, 1 } } }, { { 3, 2, 4 }, { { 0, 4 } } } }) {
				Actor* who = Protagon(map);
				who->fxqueue = EffectQueue();
				who->fxqueue.SetOwner(who);
				GivePages(who, { one.page, one.page, one.page });
				std::string effects;
				for (const auto& fx : one.effects) {
					AddBonus(who, { bonusNames[1], ieDword(fx.first), ieDword(fx.second), 4, FX_DURATION_INSTANT_WHILE_EQUIPPED });
					effects += fmt::format(" {}/{:x}", fx.first, fx.second);
				}
				EndEffects(who, 4);
				std::string left;
				for (int level = 0; level < 3; ++level) left += fmt::format(" {}", who->spellbook.GetMemorizedSpellsCount(1, level, false));
				s.Line("{} {} {}{} ={}", one.page.slots, one.page.slots + one.page.bonus, one.page.memorized, effects, left);
				Gone(map, who);
			}
		});
	});

	// iwd2 with the lists of "learning spells in iwd2": a spell learned three times without memorizing. "name classes kit level": how many times it is known, in which book and level
	Guarded(file, "known books again", [&] {
		Section s(file, "a known spell is learned again if its list has another level (D908)", Section::ALL);
		InGame("iwd2", Iwd2Lists(), [&](Map*) {
			struct Case {
				const char* name;
				unsigned int classes;
				unsigned int kit;
				int level;
			};
			for (const Case& one : std::vector<Case> { { "SPWI201", 0x60, 0, -1 }, { "SPWI201", 0x60, 0, 2 }, { "SPWI102", 0x60, 0, 1 }, { "SPPR201", 0x06, 0x8000, 0 }, { "SPWI201", 0x20, 0, -1 } }) {
				Spellbook book;
				for (int i = 0; i < 3; ++i) Learn(book, one.name, 0, one.classes, one.kit, one.level);
				s.Line("{} {:x} {:x} {} = {}", one.name, one.classes, one.kit, one.level, PagesText(book));
			}
		});
	});

	// iwd2 reads the books before the things, and the best weapon refreshes the actor. The creature of "books of creatures with items" with the equipped number -1 and WDAGGER in the second place: own slots and slots with bonus in the first level of the cleric. The bonus for the ability is 1.
	Guarded(file, "known books twice", [&] {
		Section s(file, "the bonus slots for an ability count twice after loading (D959)", Section::ALL);
		InGame("iwd2", { { "mxsplbon.2da", wisdomTable } }, [&](Map*) {
			Actor* who = LoadActor(Patched(CreatureWith("iwd2", "w1:wdagger", -1, 0), 0x8d, 5, 1));
			const auto line = [&](const char* title) {
				const CRESpellMemorization* page = who->spellbook.GetSpellMemorization(1, 0);
				s.Line("{} = {}/{}", title, page->SlotCount, page->SlotCountWithBonus);
			};
			line("loaded");
			who->RefreshEffects();
			line("refreshed");
		});
	});
}

#endif
