// SPDX-FileCopyrightText: 2026 Contributors to the GemRB project <https://gemrb.org>
//
// SPDX-License-Identifier: GPL-2.0-or-later

// The vectors for the stats of actors (T598 to T600 and parts of T577, T587, T591 and T595) that check single rules. WorldVectors.h includes this file.
//
// Each line is a case, "<inputs> = <results>", in the order of the cases of the test in Blood that has the same section. There are no random inputs, and the
// engine has the seed 1. If nothing else is said, a line is about a protagon at 600,900 whose named stats are set in the base and the modified set, and
// the tables are those of StartEngine. Files that a section names come before them.

#ifndef WORLD_VECTORS_6_H
#define WORLD_VECTORS_6_H

using Files = std::map<std::string, std::string>;
using StatValues = std::vector<std::pair<int, int64_t>>;

OPEN(WeightOf, &Inventory::Weight, int Inventory::*);
OPEN(StepStart, &Movable::timeStartStep, ieDword Movable::*);
OPEN(StepOf, &ToHitStats::babDecrement, int ToHitStats::*);

// What the effects of an actor do in place of their opcodes, which come with WS-12.
static std::function<void(Actor*)> instead;
// GameData::GetFist keeps the first table, or that there was none, for the whole program. With this set it looks again.
static bool looksForFists = false;

namespace GemRB {

void EffectQueue::ApplyAllEffects(Actor* target)
{
	if (instead) return instead(target);
	Original<void (*)(EffectQueue*, Actor*)>("_ZN5GemRB11EffectQueue15ApplyAllEffectsEPNS_5ActorE")(this, target);
}

// The same rules as there for games without the features of the enhanced editions, so with looksForFists only SetupFist is the code of the engine.
ResRef GameData::GetFist(int cls, int level)
{
	if (!looksForFists) return Original<ResRef (*)(GameData*, int, int)>("_ZN5GemRB8GameData7GetFistEii")(this, cls, level);
	const AutoTable table = LoadTable("fistweap", true);
	if (!table) return "FIST";
	return table->QueryField(table->GetRowIndex(fmt::to_string(cls)), std::min<int>(level, table->GetColumnCount() - 1));
}

}

// ar0100 in the engine of a game in a process of its own, as GameWorld makes it. So one section can have several games and sets of files.
template<typename FN>
static void InGame(const std::string& game, const Files& files, FN fn)
{
	InChild([&] {
		StartEngine(game, files);
		// the first actor loads the tables of the classes, which the cases use before they make one
		Actor {};
		StartWorld(1);
		Map* map = DemoArea();
		map->FillExplored(true);
		map->VisibleBitmap.fill(0xff);
		fn(map);
	});
}

static void Put(Actor* who, const StatValues& stats)
{
	for (const auto& entry : stats) who->BaseStats[entry.first] = who->Modified[entry.first] = ieDword(entry.second);
}

// All levels, also those that only IWD2 has
static void NoLevels(Actor* who)
{
	for (const int stat : levelslotsiwd2) Put(who, { { stat, 0 } });
}

static Actor* Protagon(Map* map, const StatValues& stats = {})
{
	Actor* who = AddCreature(map, "protagon", Point(600, 900));
	Put(who, stats);
	return who;
}

static Actor* Member(Map* map, const StatValues& stats = {})
{
	Actor* who = AddMember(map, Point(600, 900));
	Put(who, stats);
	return who;
}

static void Gone(Map* map, Actor* who)
{
	if (who->InParty) core->GetGame()->LeaveParty(who);
	map->RemoveActor(who);
	Events();
}

static int ClassOf(const std::string& name)
{
	for (const auto& entry : class2kits) {
		if (entry.second.className == name) return entry.first;
	}
	Fail(__LINE__);
	return 0;
}

static void GiveEffect(Actor* who, const char* name, ieDword parameter2)
{
	EffectRef ref { name, -1 };
	auto fx = EffectQueue::CreateEffect(ref, 0, parameter2, FX_DURATION_INSTANT_PERMANENT);
	if (!fx) Fail(__LINE__);
	who->fxqueue.AddEffect(std::move(fx));
}

static std::string Table(const std::string& text)
{
	return "2DA V1.0\n" + text;
}

static std::string Lower(std::string text)
{
	StringToLower(text);
	return text;
}

// The spells that were applied since the last call, "name level", to and by this actor
static std::string SpellsOn(const Actor* who)
{
	const std::string own = fmt::format(" on {} by {} level ", ObjectId(who), ObjectId(who));
	std::string text;
	for (const auto& event : seenEvents) {
		const size_t at = event.find(own);
		if (event.compare(0, 6, "spell ") != 0 || at == std::string::npos) continue;
		text += (text.empty() ? "" : ",") + event.substr(6, at - 6) + " " + event.substr(at + own.size());
	}
	seenEvents.clear();
	return text.empty() ? "-" : text;
}

static bool Says77()
{
	return Events().find("$77") != std::string::npos;
}

static void SaysOnly(Actor* who, Verbal line)
{
	// without this option the texts of actors are only heard
	core->GetDictionary().Set("Subtitles", 1);
	for (auto& text : who->StrRefs) text = ieStrRef::INVALID;
	who->StrRefs[line] = ieStrRef(77);
	if (who->PCStats) who->PCStats->SoundSet.Reset();
}

static std::string SlotsLine(const Actor* who)
{
	std::string text;
	for (int type = 0; type < who->spellbook.GetTypes(); ++type) {
		for (unsigned int level = 0; level < who->spellbook.GetSpellLevelCount(type); ++level) {
			const int count = who->spellbook.GetMemorizableSpellsCount(type, level, true);
			if (count) text += fmt::format(" {}/{}:{}", type, level, count);
		}
	}
	return text.empty() ? " -" : text;
}

static void Forget(Actor* who)
{
	for (auto& book : who->spellbook.*Get(PagesOf())) book.clear();
}

// Each level of the books with something in it: known spells, memorized spells and slots
static std::string BooksLine(const Actor* who)
{
	std::string text;
	const auto& books = who->spellbook.*Get(PagesOf());
	for (size_t kind = 0; kind < books.size(); ++kind) {
		for (size_t level = 0; level < books[kind].size(); ++level) {
			const auto& page = *books[kind][level];
			if (page.knownSpells.empty() && page.memorizedSpells.empty() && !page.SlotCount) continue;
			text += fmt::format("{}{}/{}:{},{},{}", text.empty() ? "" : " ", kind, level, page.knownSpells.size(), page.memorizedSpells.size(), page.SlotCount);
		}
	}
	return text.empty() ? "-" : text;
}

// The innate abilities, and the slots that came with them
static std::string AbilitiesLine(const Actor* who)
{
	std::string text;
	int slots = 0;
	for (const auto& page : (who->spellbook.*Get(PagesOf()))[2]) {
		for (const auto& spell : page->knownSpells) text += (text.empty() ? "" : ",") + Lower(Text(spell->SpellResRef));
		slots += page->SlotCount;
	}
	return fmt::format("{} {}", text, slots);
}

// ---- T600: derived stats ----

// Hard mode off, then on for another protagon, whose derived stats are made twice as only that counts the new levels. Abilities and saving throws 10, class 1, levels 3 (IE_LEVEL) and 5 (IE_LEVEL3), hit points 20 of 30, 100 experience, 50 gold.
// "game allegiance flags slot in the party": base stats that differ, difference of the base attack.
static void HardMode(Section& s)
{
	const auto line = [&](const std::string& game, int allegiance, ieDword flags, int slot) {
		InGame(game, {}, [&](Map* map) {
			std::array<Actor*, 2> people {};
			for (const bool hard : { false, true }) {
				core->GetGame()->HOFMode = false;
				Actor* who = Protagon(map);
				people[hard] = who;
				core->GetGame()->HOFMode = hard;
				auto& stats = who->BaseStats;
				for (const int stat : { IE_STR, IE_DEX, IE_CON, IE_INT, IE_WIS, IE_CHR, IE_SAVEVSDEATH, IE_SAVEVSWANDS, IE_SAVEVSPOLY, IE_SAVEVSBREATH, IE_SAVEVSSPELL }) stats[stat] = 10;
				for (const int stat : levelslotsiwd2) stats[stat] = 0;
				stats[IE_CLASS] = 1;
				stats[IE_LEVEL] = 3;
				stats[IE_LEVEL3] = 5;
				stats[IE_HITPOINTS] = 20;
				stats[IE_MAXHITPOINTS] = 30;
				stats[IE_XPVALUE] = 100;
				stats[IE_GOLD] = 50;
				stats[IE_SPECFLAGS] = 0;
				stats[IE_EA] = allegiance;
				stats[IE_MC_FLAGS] = flags;
				who->InParty = ieByte(slot);
				who->CreateDerivedStats();
				if (hard) who->CreateDerivedStats();
				// or the next one would count a member
				who->InParty = 0;
			}
			s.Line("{} {} {:x} {} = {} attack {}", game, allegiance, flags, slot, Changed(people[0]->BaseStats, people[1]->BaseStats), people[1]->ToHit.GetBase() - people[0]->ToHit.GetBase());
		});
	};
	line("bg2", EA_ENEMY, 0, 0);
	line("bg2", EA_CONTROLLABLE, 0, 0);
	line("bg2", EA_CONTROLLABLE + 1, 0, 0);
	line("iwd2", EA_ENEMY, 0, 0);
	line("bg2", EA_PC, 0, 1);
	line("bg2", EA_ENEMY, MC_HOF_UPGRADED, 0);
	line("bg2", EA_ENEMY, MC_NO_NIGHTMARE_MODS, 0);
}

// Own fistweap.2da. One protagon after another case: "class level selected" and in the last line "game class IE_SPECIFIC": the item, the weight of all, whether the row of buttons is made again.
// No PST: its creatures here have no slot for the magic weapon, and a fist ends the program.
// No item without a file: UseAsLibrary turns off the check that refuses it in a game, and taking it off ends the program.
static void Fists(Section& s)
{
	looksForFists = true;
	const auto line = [&](const std::string& inputs, Actor* who, bool selected) {
		who->Selected = selected;
		Events();
		who->CreateDerivedStats();
		const CREItem* fist = who->inventory.GetSlotItem(Inventory::GetFistSlot());
		const bool action = core->*Get(EventFlags()) & EF_ACTION;
		s.Line("{} = {} weight {} action {}", inputs, fist ? Lower(Text(fist->ItemResRef)) : "-", who->inventory.GetWeight(), int(action));
	};
	InGame("bg2", { { "fistweap.2da", Table("\n 0 1 2\n2 WDAGGER WDAGGER WSWORD\n") } }, [&](Map* map) {
		Actor* who = Protagon(map);
		const std::vector<std::array<int, 3>> cases { { 2, 1, 0 }, { 2, 2, 0 }, { 1, 2, 1 }, { 1, 2, 1 }, { 2, 1, 1 }, { 1, 2, 0 } };
		for (const auto& one : cases) {
			Put(who, { { IE_CLASS, one[0] }, { IE_LEVEL, one[1] } });
			line(fmt::format("{} {} {}", one[0], one[1], one[2]), who, one[2]);
		}
	});
	const auto game = [&](const std::string& name, int classId, int specific) {
		InGame(name, { { "fistweap.2da", Table("\n 0\n2 WDAGGER\n5 WSWORD\n") } }, [&](Map* map) {
			line(fmt::format("{} {} {}", name, classId, specific), Protagon(map, { { IE_CLASS, classId }, { IE_SPECIFIC, specific } }), false);
		});
	};
	game("bg2", 2, 5);
	looksForFists = false;
}

// bg2, a protagon without items whose quick weapons are all the slot 7 with the ability 0. "class": the first four after the derived stats, - for none.
static void QuickWeapons(Section& s)
{
	InGame("bg2", {}, [&](Map* map) {
		for (const char* name : { "PALADIN", "FIGHTER", "MAGE" }) {
			Actor* who = Protagon(map, { { IE_CLASS, ClassOf(name) } });
			who->CreateStats();
			for (auto& slot : who->inventory.*Get(SlotsOf())) slot = nullptr;
			who->PCStats->QuickWeaponSlots.fill(7);
			who->PCStats->QuickWeaponHeaders.fill(0);
			who->CreateDerivedStats();
			std::string text;
			for (int i = 0; i < 4; ++i) {
				const int slot = who->PCStats->QuickWeaponSlots[i];
				text += slot == Inventory::GetFistSlot() ? " fist" : slot == 0xffff ? " -" : fmt::format(" {}", slot);
			}
			s.Line("{} ={}", name, text);
			Gone(map, who);
		}
	});
}

// bg2, own mxsplwis.2da. Level 5, priest spells with 4, 0 and 1 slots for the levels 1 to 3. "class wisdom": slots with bonus after derived stats and a refresh.
static void BonusSpells(Section& s)
{
	InGame("bg2", { { "mxsplwis.2da", Table("0\n 1 2 3 4 5 6 7\n17 0 5 5 0 0 0 0\n18 2 3 1 0 0 0 0\n") } }, [&](Map* map) {
		Actor* who = Protagon(map);
		const std::vector<std::pair<const char*, int>> cases { { "CLERIC", 18 }, { "CLERIC", 17 }, { "FIGHTER", 18 } };
		for (const auto& one : cases) {
			Put(who, { { IE_CLASS, ClassOf(one.first) }, { IE_WIS, one.second }, { IE_LEVEL, 5 } });
			(who->spellbook.*Get(PagesOf()))[0].clear();
			for (const auto& page : std::vector<std::pair<int, int>> { { 0, 4 }, { 1, 0 }, { 2, 1 } }) {
				CRESpellMemorization* made = who->spellbook.GetSpellMemorization(0, page.first);
				made->SlotCount = made->SlotCountWithBonus = ieWord(page.second);
			}
			who->CreateDerivedStats();
			who->RefreshEffects();
			s.Line("{} {} ={}", one.first, one.second, SlotsLine(who));
		}
	});
}

// Strength 10, no kit, movement rate 10. bg2 "weight allegiance", then iwd2 "feats weight" with IE_FEATS3: the speed.
static void Loads(Section& s)
{
	InGame("bg2", {}, [&](Map* map) {
		Actor* who = Protagon(map);
		for (const auto& one : std::vector<std::pair<int, int>> { { 120, EA_PC }, { 121, EA_PC }, { 240, EA_PC }, { 241, EA_PC }, { 241, EA_GOODCUTOFF }, { 241, EA_GOODCUTOFF + 1 } }) {
			Put(who, { { IE_STR, 10 }, { IE_KIT, 0 }, { IE_MOVEMENTRATE, 10 }, { IE_EA, one.second } });
			who->inventory.*Get(WeightOf()) = one.first;
			s.Line("bg2 {} {} = {}", one.first, one.second, who->CalculateSpeed(false));
		}
	});
	InGame("iwd2", {}, [&](Map* map) {
		Actor* who = Protagon(map);
		for (const auto& one : std::vector<std::pair<int, int>> { { 0, 121 }, { 4, 121 }, { 4, 180 }, { 4, 181 }, { 4, 360 }, { 4, 361 }, { 2, 121 } }) {
			Put(who, { { IE_STR, 10 }, { IE_KIT, 0 }, { IE_MOVEMENTRATE, 10 }, { IE_FEATS3, one.first } });
			who->inventory.*Get(WeightOf()) = one.second;
			s.Line("iwd2 {} {} = {}", one.first, one.second, who->CalculateSpeed(false));
		}
	});
}

// pst, own walk and run scale in the row of the avatar, strength 10. "walk run running weight": the speed.
static void AvatarSpeeds(Section& s)
{
	InGame("pst", {}, [&](Map* map) {
		Actor* who = Protagon(map, { { IE_STR, 10 }, { IE_KIT, 0 } });
		AvatarStruct& row = const_cast<AvatarStruct&>(CharAnimations::GetAvatarStruct(who->BaseStats[IE_ANIMATION_ID] & 0xff));
		for (const int walk : { 0, 7 }) {
			for (const int run : { 0, 3 }) {
				for (const bool running : { false, true }) {
					for (const int weight : { 120, 121, 241 }) {
						row.WalkScale = walk;
						row.RunScale = run;
						who->SetInternalFlag(IF_RUNNING, running ? BitOp::OR : BitOp::NAND);
						who->inventory.*Get(WeightOf()) = weight;
						s.Line("{} {} {} {} = {}", walk, run, int(running), weight, who->CalculateSpeed(false));
					}
				}
			}
		}
	});
}

// bg2, a fighter whose level is 3 in the base and 0 in the modified set, without spells. "is it the first refresh": slots after it.
static void FirstRefresh(Section& s)
{
	InGame("bg2", {}, [&](Map* map) {
		Actor* who = Protagon(map);
		for (const bool first : { true, false }) {
			Put(who, { { IE_CLASS, ClassOf("FIGHTER") }, { IE_KIT, 0 } });
			who->BaseStats[IE_LEVEL] = 3;
			who->Modified[IE_LEVEL] = 0;
			Forget(who);
			if (first) who->SetInternalFlag(IF_INITIALIZED, BitOp::NAND);
			who->RefreshEffects();
			s.Line("{} ={}", int(first), SlotsLine(who));
		}
	});
}

// bg2, class 2, IE_MORALERECOVERYTIME 10, no breaking point. "intoxication morale time": the base morale after a refresh.
static void MoraleRecovery(Section& s)
{
	InGame("bg2", {}, [&](Map* map) {
		Actor* who = Protagon(map);
		for (const auto& one : std::vector<std::array<int, 3>> { { 0, 12, 40000 }, { 0, 10, 40000 }, { 0, 8, 40000 }, { 0, 12, 40001 }, { 24, 11, 40000 }, { 24, 10, 40000 }, { 24, 9, 40000 } }) {
			core->GetGame()->GameTime = one[2];
			Put(who, { { IE_CLASS, 2 }, { IE_INTOXICATION, one[0] }, { IE_MORALE, one[1] }, { IE_MORALERECOVERYTIME, 10 }, { IE_MORALEBREAK, 0 } });
			who->RefreshEffects();
			s.Line("{} {} {} = {}", one[0], one[1], one[2], who->BaseStats[IE_MORALE]);
		}
	});
}

// Two members of class 2 with the constitution 20 and 50 hit points at most, refreshed at 44001 and 44002. "game member time": the base hit points after a refresh with 5.
static void Healing(Section& s)
{
	for (const char* game : { "pst", "bg2" }) {
		InGame(game, {}, [&](Map* map) {
			for (int i = 0; i < 2; ++i) AddMember(map, Point(400 + 40 * i, 1000));
			for (int place = 0; place < 2; ++place) {
				Actor* who = core->GetGame()->GetPC(place, false);
				Put(who, { { IE_CLASS, 2 }, { IE_CON, 20 }, { IE_MAXHITPOINTS, 50 } });
				for (const int time : { 44001, 44002 }) {
					core->GetGame()->GameTime = time;
					who->RefreshEffects();
				}
				for (const int time : { 45000, 45001, 45003, 45060, 45900 }) {
					Put(who, { { IE_HITPOINTS, 5 } });
					core->GetGame()->GameTime = time;
					who->RefreshEffects();
					s.Line("{} {} {} = {}", game, place, time, who->BaseStats[IE_HITPOINTS]);
				}
			}
		});
	}
}

// bg2, hasted. "IE_IMPROVEDHASTE attacks": the number of attacks after a refresh.
static void Haste(Section& s)
{
	InGame("bg2", {}, [&](Map* map) {
		Actor* who = Protagon(map);
		for (const auto& one : std::vector<std::pair<int, int>> { { 0, 3 }, { 0, 4 }, { 1, 3 }, { -1, 3 }, { -1, 4 }, { 2, 3 } }) {
			Put(who, { { IE_STATE_ID, STATE_HASTED }, { IE_IMPROVEDHASTE, one.first }, { IE_NUMBEROFATTACKS, one.second } });
			who->RefreshEffects();
			s.Line("{} {} = {}", one.first, one.second, who->Modified[IE_NUMBEROFATTACKS]);
		}
	});
}

// Dexterity 10 and pick pockets 0. iwd2 with own subrace.ids and skillrac.2da and the race 2 "subrace", then "game race" with class 2 and no subrace: pick pockets after a refresh.
static void RaceSkills(Section& s)
{
	const Files files { { "subrace.ids", "IDS\n2 ELF\n0x20001 ELF_DROW\n" }, { "skillrac.2da", Table("0\n PICK OPEN FIND MOVE HIDE\nELF 10 0 0 0 0\nELF_DROW 30 0 0 0 0\n") } };
	InGame("iwd2", files, [&](Map* map) {
		Actor* who = Protagon(map);
		for (const int subrace : { 0, 1, 2 }) {
			Put(who, { { IE_RACE, 2 }, { IE_SUBRACE, subrace }, { IE_DEX, 10 }, { IE_PICKPOCKET, 0 } });
			who->RefreshEffects();
			s.Line("{} = {}", subrace, who->Modified[IE_PICKPOCKET]);
		}
	});
	for (const auto& one : std::vector<std::pair<const char*, int>> { { "bg2", 153 }, { "bg2", 154 }, { "pst", 153 }, { "iwd2", 153 } }) {
		InGame(one.first, {}, [&](Map* map) {
			Actor* who = Protagon(map, { { IE_CLASS, 2 }, { IE_RACE, one.second }, { IE_SUBRACE, 0 }, { IE_DEX, 10 }, { IE_PICKPOCKET, 0 } });
			who->RefreshEffects();
			s.Line("{} {} = {}", one.first, one.second, who->Modified[IE_PICKPOCKET]);
		});
	}
}

// bg2, a member of class 2. First with fatigue 2 who has not rested yet, at 100 hours: "hours": base fatigue, last rest in ticks. Then "constitution fatigue" for one who has just rested: fatigue after a refresh.
static void Tiredness(Section& s)
{
	InGame("bg2", {}, [&](Map* map) {
		Game* game = core->GetGame();
		Actor* who = Member(map, { { IE_CLASS, 2 }, { IE_FATIGUE, 2 } });
		who->Timers.lastRested = 0;
		who->Timers.lastFatigueCheck = 0;
		for (const int hours : { 100, 101, 102, 105, 106, 114 }) {
			game->GameTime = hours * core->Time.hour_size;
			who->RefreshEffects();
			s.Line("{} = {} {}", hours, who->BaseStats[IE_FATIGUE], who->Timers.lastRested);
		}
	});
	InGame("bg2", {}, [&](Map* map) {
		Actor* who = Member(map);
		for (const auto& one : std::vector<std::pair<int, int>> { { 16, 2 }, { 16, 0 }, { 25, 2 }, { 25, 5 }, { 25, 6 } }) {
			Put(who, { { IE_CLASS, 2 }, { IE_CON, one.first }, { IE_FATIGUE, one.second } });
			who->Timers.lastRested = who->Timers.lastFatigueCheck = core->GetGame()->GameTime;
			who->RefreshEffects();
			s.Line("{} {} = {}", one.first, one.second, who->Modified[IE_FATIGUE]);
		}
	});
}

// bg1, class 2 of level 1 with the constitution 16 and 5 of 50 hit points, whose last bonus was 2 and whose hit points have to be checked since the time 1. "time": base hit points, bonus.
static void NewCharacter(Section& s)
{
	InGame("bg1", {}, [&](Map* map) {
		Actor* who = Protagon(map);
		for (const int time : { 31500, 31501, 31502 }) {
			core->GetGame()->GameTime = time;
			Put(who, { { IE_CLASS, 2 }, { IE_LEVEL, 1 }, { IE_CON, 16 }, { IE_HITPOINTS, 5 }, { IE_MAXHITPOINTS, 50 } });
			who->Timers.lastConBonus = 2;
			who->Timers.checkHP = 1;
			who->Timers.checkHPTime = 1;
			who->RefreshEffects();
			s.Line("{} = {} {}", time, who->BaseStats[IE_HITPOINTS], who->Timers.lastConBonus);
		}
	});
}

// bg2, a thief. "kit level": the factor of a backstab in the derived stats.
static void Swashbuckler(Section& s)
{
	InGame("bg2", {}, [&](Map* map) {
		Actor* who = Protagon(map);
		const int swashbuckler = KIT_SWASHBUCKLER;
		for (const auto& one : std::vector<std::pair<int, int>> { { 0, 1 }, { 0, 5 }, { swashbuckler, 1 }, { swashbuckler, 5 }, { swashbuckler, 17 } }) {
			Put(who, { { IE_CLASS, ClassOf("THIEF") }, { IE_KIT, one.first }, { IE_LEVEL, one.second } });
			who->CreateDerivedStats();
			s.Line("{:x} {} = {}", one.first, one.second, who->BaseStats[IE_BACKSTABDAMAGEMULTIPLIER]);
		}
	});
}

// Natural armor class 10. "game bonus dexterity" where the effects give the bonus for the dexterity: the bonus and the total after a refresh. Then iwd2 with the dexterity 16 "state IE_FEATS1": the bonus.
static void ArmorBonuses(Section& s)
{
	const std::vector<std::pair<int, int>> third { { 0, 16 }, { 0, 4 }, { 2, 16 }, { 4, 16 }, { -2, 16 }, { -5, 16 }, { 3, 8 }, { 3, 4 }, { -1, 4 }, { -4, 4 }, { 5, 10 } };
	const std::vector<std::pair<int, int>> second { { 0, 17 }, { 2, 17 }, { -5, 17 }, { 2, 10 } };
	for (const char* game : { "iwd2", "bg2" }) {
		InGame(game, {}, [&](Map* map) {
			for (const auto& one : std::string(game) == "iwd2" ? third : second) {
				instead = [&one](Actor* actor) { actor->AC.SetDexterityBonus(one.first); };
				Actor* who = Protagon(map, { { IE_DEX, one.second } });
				who->AC.SetNatural(10);
				who->RefreshEffects();
				s.Line("{} {} {} = {} {}", game, one.first, one.second, who->AC.GetDexterityBonus(), who->AC.GetTotal());
				Gone(map, who);
			}
		});
	}
	InGame("iwd2", {}, [&](Map* map) {
		Actor* who = Protagon(map);
		for (const auto& one : std::vector<std::pair<int, int>> { { 0, 0 }, { STATE_BLIND, 0 }, { STATE_BLIND, 1 << 6 }, { STATE_BLIND, 1 << 5 } }) {
			Put(who, { { IE_DEX, 16 }, { IE_STATE_ID, one.first }, { IE_FEATS1, one.second } });
			who->RefreshEffects();
			s.Line("{:x} {:x} = {}", one.first, one.second, who->AC.GetDexterityBonus());
		}
	});
}

// iwd2. A fighter of level 5 with effects State:Diseased of these second parameters and a state: the number of attacks. Then with the own baatnfg.2da a monk of level 11 "levels of a fighter, equipped": number of attacks, attack bonus, step.
static void Attacks(Section& s)
{
	InGame("iwd2", {}, [&](Map* map) {
		struct Sick {
			std::vector<int> kinds;
			ieDword state;
		};
		for (const Sick& one : std::vector<Sick> { { {}, 0 }, { { 10 }, 0 }, { { 13 }, 0 }, { { 10, 13 }, 0 }, { { 11 }, 0 }, { { 10 }, STATE_HASTED } }) {
			Actor* who = Protagon(map);
			NoLevels(who);
			Put(who, { { IE_LEVEL, 5 }, { IE_CLASSLEVELSUM, 5 }, { IE_NUMBEROFATTACKS, 0 }, { IE_STATE_ID, one.state } });
			who->CreateDerivedStats();
			std::string text;
			for (const int kind : one.kinds) {
				GiveEffect(who, "State:Diseased", kind);
				text += fmt::format("{},", kind);
			}
			s.Line("{} {:x} = {}", text.empty() ? "-" : text, one.state, int(who->GetNumberOfAttacks()));
			Gone(map, who);
		}
	});
	std::string rows = "0\n BAB APR\n";
	for (int level = 1; level < 31; ++level) rows += fmt::format("{} 4 1\n", level);
	InGame("iwd2", { { "baatnfg.2da", Table(rows) } }, [&](Map* map) {
		Actor* who = Protagon(map);
		for (const auto& one : std::vector<std::pair<int, int>> { { 0, IW_NO_EQUIPPED }, { 0, 0 }, { 5, IW_NO_EQUIPPED }, { 5, 0 } }) {
			NoLevels(who);
			Put(who, { { IE_LEVEL, one.first }, { IE_LEVELMONK, 11 }, { IE_CLASSLEVELSUM, one.first + 11 }, { IE_NUMBEROFATTACKS, 0 } });
			who->inventory.SetEquipped(ieWordSigned(one.second), 0);
			who->CreateDerivedStats();
			const int attacks = int(who->GetNumberOfAttacks());
			s.Line("{} {} = {} {} {}", one.first, one.second, attacks, who->ToHit.GetBase(), who->ToHit.*Get(StepOf()));
		}
	});
}

// bg2, own luck.2da with a table that is read by a column of values, one by the names of its rows and one that is missing. A member of class 2 without fatigue bonus at the time 40001. "difficulty hard charisma strength": luck after a refresh.
static void BonusLuck(Section& s)
{
	const Files files {
		{ "luck.2da", Table("*\nFILE STAT CHECKCOL READCOL\nbyvalue CHR 1 2\nbyname STR -1 0\nnofile STR -1 0\n") },
		{ "byvalue.2da", Table("0\n A KEY LUCK\n12 5 10 3\n10 6 12 40\n7 7 10 80\n") },
		{ "byname.2da", Table("0\n LUCK\n10 100\n11 200\n") },
	};
	InGame("bg2", files, [&](Map* map) {
		Actor* who = Member(map);
		core->GetGame()->GameTime = 40001;
		for (const auto& one : std::vector<std::array<int, 4>> { { 1, 0, 10, 10 }, { 1, 0, 12, 11 }, { 1, 0, 13, 9 }, { 0, 0, 13, 9 }, { 4, 0, 13, 9 }, { 0, 1, 13, 9 } }) {
			core->GetGame()->HOFMode = one[1];
			core->GetDictionary().Set("Difficulty Level", one[0]);
			UpdateActorConfig();
			Put(who, { { IE_CLASS, 2 }, { IE_CHR, one[2] }, { IE_STR, one[3] }, { IE_LUCK, 0 }, { IE_INTOXICATION, 0 } });
			who->RefreshEffects();
			s.Line("{} {} {} {} = {}", one[0], one[1], one[2], one[3], int(who->Modified[IE_LUCK]));
		}
	});
}

// bg2, a member of class 2 at the time 40001, whose effects switch the icons 5, 7 and 39 on. "intoxication fatigue, second parameter of an effect Icon:Display": the icons, with - for those that are off.
static void Icons(Section& s)
{
	InGame("bg2", {}, [&](Map* map) {
		core->GetGame()->GameTime = 40001;
		instead = [](Actor* actor) {
			if (!actor->PCStats) return;
			for (const int icon : { 5, 7, 39 }) actor->PCStats->EnableState(PCStatsStruct::state_t(icon));
		};
		for (const auto& one : std::vector<std::array<int, 3>> { { 0, 0, -1 }, { 49, 0, -1 }, { 50, 0, -1 }, { 0, 30, -1 }, { 0, 0, 39 }, { 0, 0, 5 } }) {
			Actor* who = Member(map);
			if (one[2] >= 0) GiveEffect(who, "Icon:Display", one[2]);
			Put(who, { { IE_CLASS, 2 }, { IE_INTOXICATION, one[0] }, { IE_FATIGUE, one[1] } });
			who->RefreshEffects();
			std::string text;
			for (const auto& icon : who->PCStats->States) {
				if (icon.state != PCStatsStruct::InvalidState) text += fmt::format(" {}{}", icon.enabled ? "" : "-", int(icon.state));
			}
			s.Line("{} {} {} ={}", one[0], one[1], one[2], text);
			Gone(map, who);
		}
	});
}

// bg2. "allegiance, that of the last attacker, second parameter of State:Charmed, trigger" behind a trigger 7, with the flags 4: allegiance, effects that are left, flags of both triggers after a refresh.
static void Charm(Section& s)
{
	InGame("bg2", {}, [&](Map* map) {
		instead = [](Actor*) {};
		Actor* other = AddCreature(map, "protagon", Point(500, 900));
		for (const auto& one : std::vector<std::array<int, 4>> {
			     { EA_CHARMED, EA_PC, 1, 2 }, { EA_CHARMED, EA_GOODCUTOFF, 1, 2 }, { EA_CHARMED, EA_GOODCUTOFF + 1, 1, 2 }, { EA_CHARMEDPC, EA_ENEMY, 1, 2 }, { EA_CHARMEDPC, EA_EVILCUTOFF, 1, 2 },
			     { EA_CHARMEDPC, EA_EVILCUTOFF - 1, 1, 2 }, { EA_CHARMED, EA_PC, 1001, 2 }, { EA_CHARMED, EA_PC, 3, 2 }, { EA_CHARMED, EA_PC, 1, 3 } }) {
			Put(other, { { IE_EA, one[1] } });
			Actor* who = Protagon(map, { { IE_EA, one[0] } });
			GiveEffect(who, "State:Charmed", one[2]);
			who->objects.LastAttacker = other->GetGlobalID();
			auto& triggers = who->*Get(TriggersOf());
			triggers.clear();
			triggers.emplace_back(7);
			triggers.emplace_back(ieWord(one[3]));
			triggers.back().flags = 4;
			who->RefreshEffects();
			s.Line("{} {} {} {} = {} {} {} {}", one[0], one[1], one[2], one[3], who->Modified[IE_EA], who->fxqueue.GetEffectsCount(), triggers.front().flags, triggers.back().flags);
			Gone(map, who);
		}
	});
}

// bg2 at tick 700. "IE_HELD" for an actor whose step began at 3: when it began after a refresh.
static void NextStep(Section& s)
{
	InGame("bg2", {}, [&](Map* map) {
		Actor* who = Protagon(map);
		core->GetGame()->Ticks = 700;
		for (const int held : { 0, 1 }) {
			Put(who, { { IE_HELD, held } });
			who->*Get(StepStart()) = 3;
			who->RefreshEffects();
			s.Line("{} = {}", held, who->*Get(StepStart()));
		}
	});
}

// bg2, own gametime.2da with rounds of 2 seconds. A member of class 2 with fatigue 30 at 40001 who has not rested yet: the delay of the complaint after a refresh, and draws. Then three refreshes with the delay 2: whether he says his only line, that for Tired.
static void Complaint(Section& s)
{
	const Files files { { "gametime.2da", Table("0\n DURATION\nROUND_SECONDS 2\nTURN_SECONDS 60\nATTACK_ROUND 100\nFADE_RESET 150\nFADE_DEFAULT 20\nSTARTING_TIME 0\n") } };
	InGame("bg2", files, [&](Map* map) {
		Actor* who = Member(map);
		core->GetGame()->GameTime = 40001;
		Put(who, { { IE_CLASS, 2 }, { IE_FATIGUE, 30 } });
		who->Timers.lastRested = 0;
		Seed(6600);
		who->RefreshEffects();
		s.Line("delay = {} draws {}", who->Timers.fatigueComplaintDelay, Draws());
		SaysOnly(who, VCMap[Verbal::Tired]);
		who->Timers.fatigueComplaintDelay = 2;
		for (int i = 0; i < 3; ++i) {
			Events();
			who->RefreshEffects();
			s.Line("refresh {} = {}", i, int(Says77()));
		}
	});
}

// ---- T600 and T595: classes, kits and experience ----

static std::string ClassLine(const Actor* who)
{
	std::string levels;
	for (int i = 0; i < ISCLASSES; ++i) {
		const int level = int(who->GetClassLevel(i));
		if (level) levels += fmt::format("{}{}:{}", levels.empty() ? "" : ",", i, level);
	}
	return fmt::format("{} {}{} {} {}", who->GetActiveClass(), int(who->IsDualClassed()), int(who->IsDualInactive()), who->GetXPLevel(false), levels);
}

static Actor* PersonWith(Map* map, const StatValues& stats)
{
	Actor* who = Protagon(map, stats);
	who->CreateDerivedStats();
	Events();
	return who;
}

// "IE_MC_FLAGS first second level" of a fighter/mage in bg2; "class" with the levels 7 and 9 and the flag of a former mage; a barbarian of level 7 in bg2; "IE_SPECIFIC" in pst with class 2 and the levels 7, 4 and 5.
// The line: active class, whether there are two classes and the old one is off, average level, levels by class; for the classes that no player has also the answer of ApplyKit.
static void ClassLevels(Section& s)
{
	InGame("bg2", {}, [&](Map* map) {
		for (const auto& one : std::vector<std::array<int, 3>> {
			     { MC_WAS_FIGHTER, 9, 1 }, { MC_WAS_FIGHTER, 9, 9 }, { MC_WAS_FIGHTER, 9, 10 }, { MC_WAS_FIGHTER, 1, 2 }, { MC_WAS_MAGE, 1, 9 }, { MC_WAS_MAGE, 10, 9 }, { MC_WAS_MAGE, 9, 0 },
			     { MC_WAS_MAGE | MC_WAS_FIGHTER, 9, 1 }, { 0, 9, 2 }, { MC_EXPORTABLE, 9, 2 } }) {
			Actor* who = PersonWith(map, { { IE_CLASS, ClassOf("FIGHTER_MAGE") }, { IE_MC_FLAGS, one[0] }, { IE_LEVEL, one[1] }, { IE_LEVEL2, one[2] } });
			s.Line("{:x} {} {} = {}", one[0], one[1], one[2], ClassLine(who));
			Gone(map, who);
		}
		for (const int number : { 0, 99, 155 }) {
			Actor* who = PersonWith(map, { { IE_CLASS, number }, { IE_MC_FLAGS, MC_WAS_MAGE }, { IE_LEVEL, 7 }, { IE_LEVEL2, 9 } });
			const std::string text = ClassLine(who);
			s.Line("class {} = {} kit {}", number, text, int(who->ApplyKit(false, 0, 0)));
			Gone(map, who);
		}
		s.Line("barbarian = {}", ClassLine(PersonWith(map, { { IE_CLASS, ClassOf("FIGHTER") }, { IE_KIT, 0x401F }, { IE_LEVEL, 7 } })));
	});
	InGame("pst", {}, [&](Map* map) {
		for (const int specific : { 2, 3 }) {
			s.Line("nameless {} = {}", specific, ClassLine(PersonWith(map, { { IE_CLASS, 2 }, { IE_SPECIFIC, specific }, { IE_LEVEL, 7 }, { IE_LEVEL2, 4 }, { IE_LEVEL3, 5 } })));
		}
	});
}

// The innate abilities and their slots, for people who begin without any. bg2: a fighter "kit level flags of JoinParty" after joining and after joining again; how: the spells that are applied to a druid of level 15 who joins;
// "gained" and "lost" with a difference of levels for one fighter of level 3 with the kit 1 (ApplyKit), with its answer; a fighter/mage "kit IE_MC_FLAGS levels", and the last of them once and twice; the kit 1 that two classes of an own kitlist.2da share.
static void Kits(Section& s)
{
	InGame("bg2", {}, [&](Map* map) {
		const int fighter = ClassOf("FIGHTER");
		for (const auto& one : std::vector<std::array<int, 3>> { { 0, 1, JP_JOIN }, { 0, 9, JP_JOIN }, { 1, 1, JP_JOIN }, { 1, 3, JP_JOIN }, { 1, 9, JP_JOIN }, { 0x4000, 3, JP_JOIN }, { 1, 9, 0 } }) {
			Actor* who = PersonWith(map, { { IE_CLASS, fighter }, { IE_KIT, one[0] }, { IE_LEVEL, one[1] } });
			Forget(who);
			core->GetGame()->JoinParty(who, one[2]);
			const std::string once = AbilitiesLine(who);
			core->GetGame()->JoinParty(who, JP_JOIN);
			s.Line("join {:x} {} {} = {} again {}", one[0], one[1], one[2], once, AbilitiesLine(who));
			Gone(map, who);
		}
		Actor* who = PersonWith(map, { { IE_CLASS, fighter }, { IE_KIT, 1 }, { IE_LEVEL, 3 } });
		Forget(who);
		for (const auto& one : std::vector<std::pair<bool, int>> { { false, 3 }, { false, 3 }, { false, 0 }, { false, -2 }, { true, 3 }, { true, 0 } }) {
			const bool answer = who->ApplyKit(one.first, 0, one.second);
			s.Line("{} {} = {} {}", one.first ? "lost" : "gained", one.second, int(answer), AbilitiesLine(who));
		}
		Gone(map, who);
		const auto both = [&](int kit, ieDword flags, int first, int second) {
			Actor* made = PersonWith(map, { { IE_CLASS, ClassOf("FIGHTER_MAGE") }, { IE_KIT, kit }, { IE_MC_FLAGS, flags }, { IE_LEVEL, first }, { IE_LEVEL2, second } });
			Forget(made);
			return made;
		};
		const std::vector<std::array<int, 4>> cases { { 0, 0, 3, 5 }, { 1, 0, 3, 1 }, { 1, MC_WAS_FIGHTER, 9, 5 }, { 1, MC_WAS_FIGHTER, 4, 5 } };
		for (const auto& one : cases) {
			Actor* made = both(one[0], one[1], one[2], one[3]);
			const bool answer = made->ApplyKit(false, 0, 0);
			s.Line("two {:x} {:x} {} {} = {} {}", one[0], one[1], one[2], one[3], int(answer), AbilitiesLine(made));
			Gone(map, made);
		}
		Actor* made = both(1, MC_WAS_FIGHTER, 4, 5);
		for (int i = 0; i < 2; ++i) made->ApplyKit(false, 0, 0);
		s.Line("two twice = {}", AbilitiesLine(made));
	});
	InGame("how", {}, [&](Map* map) {
		Actor* who = PersonWith(map, { { IE_CLASS, ClassOf("DRUID") }, { IE_LEVEL, 15 } });
		core->GetGame()->JoinParty(who, JP_JOIN);
		s.Line("how = {}", SpellsOn(who));
	});
	const Files files { { "kitlist.2da", Table("*\n ROWNAME LOWER MIXED HELP ABILITIES PROF UNUSABLE CLASS\n0 RESERVE * * * * * * *\n1 A 1 1 1 CLABKIT2 1 0x1 4\n2 B 1 1 1 CLABKIT1 1 0x1 2\n") } };
	InGame("bg2", files, [&](Map* map) {
		Actor* who = PersonWith(map, { { IE_CLASS, ClassOf("FIGHTER_THIEF") }, { IE_KIT, 1 }, { IE_LEVEL, 3 }, { IE_LEVEL2, 2 } });
		Forget(who);
		const bool answer = who->ApplyKit(false, 0, 0);
		s.Line("shared = {} {}", int(answer), AbilitiesLine(who));
	});
}

static std::string SpellOf(int kind, int level)
{
	return Patched(Patched(ReadAll(RepoPath(formats + "spl/simple.spl")), 0x1c, kind, 2), 0x34, level);
}

// Own spells KIND0 to KIND7 of the kinds 0 to 7 and the level 2, of which the class table of a fighter (bg2) or druid (how) gives GA_KIND<n> at level n + 1. "game level": the books of a person without any after ApplyKit, type/level:known,memorized,slots.
// Then iwd2: POWER (kind 1, level 3) as FA_ and SONG (kind 5, level 1) as FS_ for a fighter: the books and what was applied; then ApplyKit takes them away from one who also has effects of POWER, SONG and OTHER: the books, what was applied, sources of the effects that are left.
static void Books(Section& s)
{
	for (const auto& one : std::vector<std::array<const char*, 3>> { { "bg2", "FIGHTER", "clabfi01" }, { "how", "DRUID", "clabdrui" } }) {
		Files files;
		std::string names;
		std::string row = "\nA1";
		for (int kind = 0; kind < 8; ++kind) {
			files[fmt::format("kind{}.spl", kind)] = SpellOf(kind, 2);
			names += fmt::format(" {}", kind + 1);
			row += fmt::format(" GA_KIND{}", kind);
		}
		files[std::string(one[2]) + ".2da"] = Table("****\n" + names + row + "\n");
		InGame(one[0], files, [&](Map* map) {
			for (int level = 1; level <= 8; ++level) {
				Actor* who = PersonWith(map, { { IE_CLASS, ClassOf(one[1]) }, { IE_KIT, 0 }, { IE_LEVEL, level } });
				Forget(who);
				who->ApplyKit(false, 0, 0);
				s.Line("{} {} = {}", one[0], level, BooksLine(who));
				Gone(map, who);
			}
		});
	}
	const Files files { { "power.spl", SpellOf(1, 3) }, { "song.spl", SpellOf(5, 1) }, { "clabfi01.2da", Table("****\n 1\nA1 FA_POWER\nA2 FS_SONG\n") } };
	InGame("iwd2", files, [&](Map* map) {
		const int fighter = ClassOf("FIGHTER");
		Actor* who = PersonWith(map, { { IE_CLASS, fighter }, { IE_KIT, 0 }, { IE_LEVEL, 1 } });
		Forget(who);
		Events();
		const bool given = who->ApplyKit(false, fighter, 1);
		s.Line("given = {} {} {}", int(given), BooksLine(who), SpellsOn(who));
		for (const char* name : { "POWER", "SONG", "OTHER" }) {
			auto fx = EffectQueue::CreateEffect(1, 0, 0, FX_DURATION_INSTANT_PERMANENT);
			fx->SourceRef = ResRef(name);
			who->fxqueue.AddEffect(std::move(fx));
		}
		const bool taken = who->ApplyKit(true, fighter, 0);
		std::string left;
		auto iter = who->fxqueue.GetFirstEffect();
		while (const Effect* fx = who->fxqueue.GetNextEffect(iter)) {
			if (fx->TimingMode != FX_DURATION_JUST_EXPIRED) left += " " + Text(fx->SourceRef);
		}
		s.Line("taken = {} {} {} left{}", int(taken), BooksLine(who), SpellsOn(who), left);
	});
}

// AddExperience(1000) for people with the wisdom 10. bg2, a fighter/mage "IE_MC_FLAGS levels experience": what is gained, up to the limit of the active class in xpcap.2da.
// Then iwd2 with 1000 experience "race subrace sex, stat:level of each class".
static void Experience(Section& s)
{
	const auto gained = [](Map* map, const StatValues& stats, int sum) {
		Actor* who = PersonWith(map, stats);
		Put(who, { { IE_WIS, 10 } });
		if (sum) Put(who, { { IE_CLASSLEVELSUM, sum } });
		const ieDword before = who->BaseStats[IE_XP];
		who->AddExperience(1000, 0);
		const int more = int(who->BaseStats[IE_XP] - before);
		Gone(map, who);
		return more;
	};
	InGame("bg2", {}, [&](Map* map) {
		for (const auto& one : std::vector<std::array<int, 4>> { { MC_WAS_FIGHTER, 9, 5, 2004900 }, { MC_WAS_FIGHTER, 9, 10, 2004900 }, { MC_WAS_FIGHTER, 9, 10, 2009900 }, { 0, 9, 5, 2004900 } }) {
			s.Line("{:x} {} {} {} = {}", one[0], one[1], one[2], one[3], gained(map, { { IE_CLASS, ClassOf("FIGHTER_MAGE") }, { IE_MC_FLAGS, one[0] }, { IE_LEVEL, one[1] }, { IE_LEVEL2, one[2] }, { IE_XP, one[3] } }, 0));
		}
	});
	InGame("iwd2", {}, [&](Map* map) {
		using Kind = std::array<int, 3>;
		const Kind human { 1, 0, 1 };
		const Kind dwarf { 4, 0, 1 };
		const int F = IE_LEVELFIGHTER;
		const int M = IE_LEVELMAGE;
		const int T = IE_LEVELTHIEF;
		const int C = IE_LEVELCLERIC;
		const std::vector<std::pair<Kind, StatValues>> cases {
			{ human, { { F, 9 } } },
			{ human, { { F, 9 }, { M, 1 } } },
			{ human, { { F, 10 }, { M, 5 }, { T, 1 } } },
			{ human, { { F, 10 }, { M, 5 }, { T, 4 } } },
			{ human, { { F, 10 }, { M, 7 }, { T, 4 }, { C, 1 } } },
			{ human, { { F, 10 }, { M, 3 }, { T, 1 } } },
			{ dwarf, { { F, 1 }, { M, 10 } } },
			{ dwarf, { { F, 3 }, { M, 10 }, { T, 1 } } },
			{ dwarf, { { F, 5 }, { M, 5 }, { T, 5 } } },
			{ dwarf, { { F, 5 }, { M, 5 }, { T, 1 } } },
			{ dwarf, { { M, 5 }, { T, 1 } } },
			{ dwarf, { { M, 5 }, { T, 4 } } },
			{ dwarf, { { F, 1 }, { M, 1 }, { T, 5 } } },
			{ { 2, 1, 1 }, { { M, 1 }, { C, 10 }, { T, 2 } } },
			{ { 2, 1, 2 }, { { M, 1 }, { C, 10 }, { T, 2 } } },
			{ { 2, 0, 2 }, { { M, 1 }, { C, 10 }, { T, 2 } } },
		};
		for (const auto& one : cases) {
			StatValues stats { { IE_CLASS, 5 }, { IE_RACE, one.first[0] }, { IE_SUBRACE, one.first[1] }, { IE_SEX, one.first[2] }, { IE_XP, 1000 } };
			for (const int stat : levelslotsiwd2) stats.emplace_back(stat, 0);
			std::string text;
			int sum = 0;
			for (const auto& level : one.second) {
				stats.push_back(level);
				text += fmt::format(" {}:{}", level.first, level.second);
				sum += int(level.second);
			}
			s.Line("{} {} {}{} = {}", one.first[0], one.first[1], one.first[2], text, gained(map, stats, sum));
		}
	});
}

// ---- T599: changes of stats ----

// bg2, SetBase of the morale. "scene old new breaking point": whether numbers were drawn. The section after it has what the panic did: state, chance to go berserk, actions, draws, events.
static void PanicStart(VectorFile& file)
{
	std::vector<std::string> panics;
	StartEngine("bg2");
	StartWorld(1);
	Map* map = DemoArea();
	Game* game = core->GetGame();
	GameControl* control = core->GetGameControl();
	struct Scene {
		std::string name;
		int before;
		int after;
		int limit;
	};
	{
		Section s(file, "the start of a panic", Section::ALL);
		for (const Scene& one : std::vector<Scene> { { "", 10, 5, 5 }, { "", 10, 3, 5 }, { "", 10, 6, 5 }, { "", 10, 0, 0 }, { "", 0, 3, 5 }, { "", 3, 4, 5 }, { "panic", 10, 3, 5 }, { "order", 10, 3, 5 }, { "action", 10, 3, 5 }, { "cutscene", 10, 3, 5 }, { "dialog", 10, 3, 5 }, { "override", 10, 3, 5 }, { "override flag", 10, 3, 5 }, { "override time", 10, 3, 5 } }) {
			Actor* who = Protagon(map, { { IE_MORALE, one.before }, { IE_MORALEBREAK, one.limit } });
			if (one.name == "panic") Put(who, { { IE_STATE_ID, STATE_PANIC } });
			if (one.name == "order" || one.name == "action") who->*Get(RunningAction()) = MakeOrder(63, 0, Point(), one.name == "order");
			if (one.name == "cutscene") control->SetScreenFlags(ScreenFlags::Cutscene, BitOp::OR);
			if (one.name == "dialog") control->SetDialogueFlags(DF_IN_DIALOG, BitOp::OR);
			game->StateOverrideFlag = one.name == "override" || one.name == "override flag";
			game->StateOverrideTime = one.name == "override" || one.name == "override time";
			Events();
			Draws();
			who->SetBase(IE_MORALE, one.after);
			const int draws = Draws();
			const std::string inputs = fmt::format("{} {} {} {}", one.name.empty() ? "-" : one.name, one.before, one.after, one.limit);
			s.Line("{} = {}", inputs, int(draws != 0));
			panics.push_back(fmt::format("{} = {:x} {} actions {} draws {}{}", inputs, who->BaseStats[IE_STATE_ID], who->BaseStats[IE_CHECKFORBERSERK], QueueOf(who), draws, Events()));
			control->SetScreenFlags(ScreenFlags::Cutscene, BitOp::NAND);
			control->SetDialogueFlags(DF_IN_DIALOG, BitOp::NAND);
			Gone(map, who);
		}
	}
	// No test in Blood reads this section yet: stage 8 brings the panic itself.
	Section s(file, "what a panic does", Section::ALL);
	for (const auto& line : panics) s.Line("{}", line);
}

// bg2, a blind protagon in panic with one waiting action. "old new breaking point": base and modified state, actions that wait.
static void PanicEnd(Section& s)
{
	InGame("bg2", {}, [&](Map* map) {
		for (const auto& one : std::vector<std::array<int, 3>> { { 4, 10, 5 }, { 5, 6, 5 }, { 6, 7, 5 }, { 2, 5, 5 }, { 10, 8, 5 }, { 10, 3, 5 }, { 6, 7, 0 }, { 7, 6, 0 } }) {
			Actor* who = Protagon(map, { { IE_MORALE, one[0] }, { IE_MORALEBREAK, one[2] }, { IE_STATE_ID, STATE_PANIC | STATE_BLIND } });
			who->AddAction(MakeOrder(63, 0, Point(), false));
			who->SetBase(IE_MORALE, one[1]);
			s.Line("{} {} {} = {:x} {:x} {}", one[0], one[1], one[2], who->BaseStats[IE_STATE_ID], who->Modified[IE_STATE_ID], who->GetActionQueue().size());
			Gone(map, who);
		}
	});
}

// "game hard allegiance driven": base and modified morale after a change from 10 to 24.
static void WhoHasMorale(Section& s)
{
	struct Case {
		const char* game;
		bool hard;
		int allegiance;
		bool driven;
	};
	for (const Case& one : std::vector<Case> { { "bg2", false, EA_PC, false }, { "bg2", false, EA_ENEMY, true }, { "bg2", true, EA_PC, false }, { "bg2", true, EA_PC, true }, { "bg2", true, EA_ENEMY, false }, { "pst", false, EA_PC, false }, { "pst", false, EA_ENEMY, false } }) {
		InGame(one.game, {}, [&](Map* map) {
			Actor* who = Protagon(map);
			core->GetGame()->HOFMode = one.hard;
			Put(who, { { IE_EA, one.allegiance }, { IE_SPECFLAGS, one.driven ? SPECF_DRIVEN : 0 }, { IE_MORALE, 10 } });
			who->SetBase(IE_MORALE, 24);
			s.Line("{} {} {} {} = {} {}", one.game, int(one.hard), one.allegiance, int(one.driven), who->BaseStats[IE_MORALE], who->Modified[IE_MORALE]);
		});
	}
}

// SetStat of an ability from 10. "game, second parameter of an effect MinimumBaseStats or -1 without one, value, stat": the modified ability, IF_REALLYDIED.
static void ZeroStats(Section& s)
{
	const auto lines = [&](const char* game, const std::vector<std::pair<int, int>>& cases) {
		InGame(game, {}, [&](Map* map) {
			for (const auto& one : cases) {
				for (const int stat : { IE_STR, IE_INT, IE_WIS, IE_DEX, IE_CON, IE_CHR }) {
					Actor* who = Protagon(map, { { stat, 10 } });
					if (one.first >= 0) GiveEffect(who, "MinimumBaseStats", one.first);
					who->SetStat(stat, one.second, 1);
					s.Line("{} {} {} {} = {} {}", game, one.first, one.second, stat, int(who->Modified[stat]), int(!!(who->GetInternalFlag() & IF_REALLYDIED)));
					Gone(map, who);
				}
			}
		});
	};
	lines("bg2ee", { { -1, 0 }, { 1, 0 }, { 0, 0 }, { 1, -2 }, { -1, 1 } });
	lines("iwd", { { -1, 0 } });
}

// pst, own luckbon.2da, whose rows have names of their own. SetStat of the wisdom "old new" with the luck 3: the modified luck.
static void WisdomLuck(Section& s)
{
	InGame("pst", { { "luckbon.2da", Table("0\n BONUS\n9 0\n8 1\n7 2\n6 5\n5 7\n") } }, [&](Map* map) {
		Actor* who = Protagon(map);
		for (const auto& one : std::vector<std::pair<int, int>> { { 1, 3 }, { 3, 1 }, { 4, 5 }, { 20, 2 } }) {
			Put(who, { { IE_WIS, one.first }, { IE_LUCK, 3 } });
			who->SetStat(IE_WIS, one.second, 1);
			s.Line("{} {} = {}", one.first, one.second, int(who->Modified[IE_LUCK]));
		}
	});
}

// bg2, SetBase of the hit points of an NPC with 30 at most whose only line is that for Hurt. "old new": whether he says it.
static void Hurt(Section& s)
{
	InGame("bg2", {}, [&](Map* map) {
		Actor* who = Protagon(map);
		SaysOnly(who, VCMap[Verbal::Hurt]);
		for (const auto& one : std::vector<std::pair<int, int>> { { 15, 9 }, { 11, 9 }, { 10, 9 }, { 11, 10 }, { 9, 8 }, { 5, 20 }, { 0x30000000, 9 }, { 0x60000000, 9 } }) {
			who->Timers.checkHP = 0;
			Put(who, { { IE_MAXHITPOINTS, 30 }, { IE_HITPOINTS, one.first } });
			Events();
			who->SetBase(IE_HITPOINTS, one.second);
			s.Line("{:x} {} = {}", one.first, one.second, int(Says77()));
		}
	});
}

// bg2, IE_MC_FLAGS is 0x60000000. "way value" with NewStat and then with NewBase: the answers and the modified values. Then "game": the base armor class after SetBase to 500.
static void LargeChanges(Section& s)
{
	InGame("bg2", {}, [&](Map* map) {
		Actor* who = Protagon(map);
		for (const auto& one : std::vector<std::pair<int, ieDword>> { { MOD_ADDITIVE, 0xC0000000 }, { MOD_MULTIPLICATIVE, 5 }, { MOD_PERCENT, 50 } }) {
			Put(who, { { IE_MC_FLAGS, 0x60000000 } });
			const int stat = who->NewStat(IE_MC_FLAGS, one.second, one.first);
			const ieDword modified = who->Modified[IE_MC_FLAGS];
			Put(who, { { IE_MC_FLAGS, 0x60000000 } });
			const int base = who->NewBase(IE_MC_FLAGS, one.second, one.first);
			s.Line("{} {:x} = {} {:x} {} {:x}", one.first, one.second, stat, modified, base, who->Modified[IE_MC_FLAGS]);
		}
	});
	for (const char* game : { "bg2", "iwd2" }) {
		InGame(game, {}, [&](Map* map) {
			Actor* who = Protagon(map);
			who->SetBase(IE_ARMORCLASS, 500);
			s.Line("{} armor = {}", game, who->BaseStats[IE_ARMORCLASS]);
		});
	}
}

// ---- T591: the first area and the party ----

// Without a file, as "NOITEM", an item cannot be made by CreateItemCore.
static CREItem* ItemOf(const char* name)
{
	auto item = new CREItem();
	item->ItemResRef = ResRef(name);
	return item;
}

// iwd2.cre of the tests without items and effects enters its first area. First "place number": one WDAGGER that many slots behind the first weapon, and the number of the file; then "number places first item": the number is set after the loading.
// The quick slots: "" the creature has no PCStats; "usual" the first weapons of the four sets, then the second ones; "empty" the same without that of the number, which is 0xffff.
// Results: the number afterwards, 1000 for the fists; the number of attacks after a refresh without effects.
static void FirstWeapon(VectorFile& file, const std::vector<std::string>& kinds, const std::string& name)
{
	Section s(file, name, Section::ALL);
	for (const std::string& quick : kinds) {
		InGame("iwd2", {}, [&](Map* map) {
			const std::string bytes = ReadAll(RepoPath(formats + "cre/iwd2.cre"));
			// the word behind the 50 slots
			const size_t place = At(bytes, 0x612) + 100;
			const auto enter = [&](int inFile, int number, const std::vector<int>& places, const char* first, bool hasMagic = false) {
				Actor* who = LoadActor(Patched(bytes, place, inFile, 2));
				DropScripts(who);
				who->fxqueue = EffectQueue();
				who->fxqueue.SetOwner(who);
				if (number >= 0) who->inventory.SetEquipped(ieWordSigned(number), 0);
				auto& slots = who->inventory.*Get(SlotsOf());
				const int melee = Inventory::GetWeaponSlot();
				for (int i = 0; i < 8; ++i) slots[melee + i] = nullptr;
				// the file has an item there, which goes before all weapons
				if (!hasMagic) slots[Inventory::GetMagicSlot()] = nullptr;
				for (size_t i = 0; i < places.size(); ++i) slots[melee + places[i]] = ItemOf(i ? "WDAGGER" : first);
				if (quick.empty()) {
					who->PCStats.reset();
				} else {
					who->CreateStats();
					for (int i = 0; i < 4; ++i) {
						who->PCStats->QuickWeaponSlots[i] = ieWord(melee + 2 * i);
						who->PCStats->QuickWeaponSlots[i + 4] = ieWord(melee + 2 * i + 1);
					}
					who->PCStats->QuickWeaponHeaders.fill(0);
					const int equipped = who->inventory.GetEquipped();
					if (quick == "empty" && equipped >= 0 && equipped < 8) who->PCStats->QuickWeaponSlots[equipped] = 0xffff;
				}
				map->AddActor(who, true);
				const int equipped = who->inventory.GetEquipped();
				who->RefreshEffects();
				const std::string text = fmt::format("{} attacks {}", equipped, int(who->GetNumberOfAttacks()));
				Gone(map, who);
				return text;
			};
			const std::string title = quick.empty() ? "" : quick + " ";
			for (const int item : { 0, 1, 2, 3, 4, 6 }) {
				for (int number = 0; number < 8; ++number) s.Line("{}{} {} = {}", title, item, number, enter(number, -1, { item }, "WDAGGER"));
			}
			for (const int number : { 0, 1, 7 }) s.Line("{}magic {} = {}", title, number, enter(number, -1, { 0 }, "WDAGGER", true));
			struct Case {
				int number;
				std::vector<int> places;
				const char* first;
			};
			for (const Case& one : std::vector<Case> { { 7, { 7 }, "WDAGGER" }, { 4, { 4 }, "WDAGGER" }, { 5, { 5 }, "WDAGGER" }, { 6, { 6 }, "WDAGGER" }, { 7, { 6 }, "WDAGGER" }, { 4, { 5 }, "WDAGGER" }, { 7, { 0, 7 }, "WDAGGER" }, { 5, { 0, 5 }, "WDAGGER" }, { 7, { 0, 7 }, "NOITEM" } }) {
				std::string places;
				for (const int item : one.places) places += fmt::format("{},", item);
				s.Line("{}set {} {} {} = {}", title, one.number, places, one.first, enter(7, one.number, one.places, one.first));
			}
		});
	}
}

// bg2, a protagon at 600,900 of whom the game knows that he is in ar0100, before that area is loaded. "member, had an area (IF_GOTAREA), dead (IF_REALLYDIED)": whether he is in the area, tiles of the search map with the mark of PCs but not that of NPCs.
static void MarksAfterLoading(Section& s)
{
	for (const auto& one : std::vector<std::array<bool, 3>> { { false, false, false }, { false, true, false }, { true, false, false }, { true, true, false }, { false, true, true } }) {
		InChild([&] {
			StartEngine("bg2");
			Game* game = StartWorld(1);
			Actor* who = gamedata->GetCreature(ResRef("protagon"));
			DropScripts(who);
			who->AreaName = ResRef("ar0100");
			who->SetPos(Point(600, 900));
			if (one[1]) who->SetInternalFlag(IF_GOTAREA, BitOp::OR);
			if (one[2]) who->SetInternalFlag(IF_REALLYDIED, BitOp::OR);
			if (one[0]) {
				game->JoinParty(who, 0);
			} else {
				game->AddNPC(who);
			}
			Map* map = DemoArea("ar0100", false);
			const Size size = map->tileProps.GetSize();
			int marks = 0;
			for (int y = 0; y < size.h; ++y) {
				for (int x = 0; x < size.w; ++x) {
					const int cell = map->tileProps.QueryTileProp(SearchmapPoint(x, y), TileProps::Property::SEARCH_MAP);
					if ((cell & (int(PathMapFlags::PC) | int(PathMapFlags::NPC))) == int(PathMapFlags::PC)) ++marks;
				}
			}
			s.Line("{} {} {} = {} {}", int(one[0]), int(one[1]), int(one[2]), int(who->GetCurrentArea() == map), marks);
		});
	}
}

// iwd2: the settings 5 of ES_0, 2 of EXPERTISE, 0 of POWERATTACK, 3 of ARTERIAL, 0 of HAMSTRING and 1 of RAPIDSHOT: the spells and their levels in the first area, and when he comes again. Then an own clabfi01.2da with AP_POWER, for a fighter who joins twice.
static void AreaAndPartySpells(Section& s)
{
	InGame("iwd2", {}, [&](Map* map) {
		Actor* who = CreatureOf("iwd2", "protagon");
		DropScripts(who);
		for (const auto& one : std::vector<std::pair<int, int>> { { 0, 5 }, { 3, 2 }, { 4, 0 }, { 5, 3 }, { 6, 0 }, { 7, 1 } }) who->PCStats->ExtraSettings[ModalFeat(one.first)] = one.second;
		for (const char* when : { "first", "again" }) {
			Events();
			map->AddActor(who, true);
			s.Line("{} = {}", when, SpellsOn(who));
			map->RemoveActor(who);
		}
	});
	InGame("iwd2", { { "clabfi01.2da", Table("****\n 1\nA1 AP_POWER\n") } }, [&](Map* map) {
		Actor* who = Protagon(map);
		for (int i = 0; i < 2; ++i) {
			Events();
			const int slot = core->GetGame()->JoinParty(who, JP_JOIN);
			s.Line("join {} = {} {}", i, slot, SpellsOn(who));
		}
	});
}

// ---- T598 and T577: creatures of files and areas ----

static std::string Field(std::string text, size_t size)
{
	text.resize(size, 0);
	return text;
}

// "game small large" as in the file, rabbit.cre of the demo or iwd2.cre: the portraits of the actor.
static void Portraits(Section& s)
{
	using Pair = std::pair<std::string, std::string>;
	const std::vector<std::pair<const char*, std::vector<Pair>>> games {
		{ "bg2ee", { { "NAMEM", "NAMEL" }, { "ABCDEFGM", "" }, { "M", "M" }, { "", "" }, { "NONE", "NONE" }, { "AB\xc3\xa9", "" }, { "AB\xe9", "" } } },
		{ "bg2", { { "NAMEM", "NAMEL" }, { "", "NAMEL" }, { "NAMEM", "" } } },
		{ "iwd2", { { "", "" } } },
	};
	for (const auto& game : games) {
		InGame(game.first, {}, [&](Map*) {
			const std::string bytes = ReadAll(RepoPath(std::string(game.first) == "iwd2" ? formats + "cre/iwd2.cre" : "demo/override/rabbit.cre"));
			for (const Pair& one : game.second) {
				const Actor* who = LoadActor(std::string(bytes).replace(0x34, 16, Field(one.first, 8) + Field(one.second, 8)));
				s.Line("{} {} {} = {} {}", game.first, Text(ResRef(one.first)), Text(ResRef(one.second)), Text(who->SmallPortrait), Text(who->LargePortrait));
			}
		});
	}
}

struct SpellPage {
	int level;
	int slots;
	int withBonus;
	int kind;
	int first;
	int count;
};

// rabbit.cre of the demo with other spells. Known ones are "name level kind".
static std::string WithSpells(const std::vector<std::tuple<std::string, int, int>>& known, const std::vector<SpellPage>& pages, const std::vector<std::string>& memorized)
{
	std::string bytes = ReadAll(RepoPath("demo/override/rabbit.cre"));
	const auto put = [&](size_t field, size_t count) {
		bytes = Patched(Patched(bytes, field, uint32_t(bytes.size())), field + 4, uint32_t(count));
	};
	put(0x2a0, known.size());
	for (const auto& one : known) bytes += Field(std::get<0>(one), 8) + Number(std::get<1>(one), 2) + Number(std::get<2>(one), 2);
	put(0x2a8, pages.size());
	for (const auto& one : pages) bytes += Number(one.level, 2) + Number(one.slots, 2) + Number(one.withBonus, 2) + Number(one.kind, 2) + Number(one.first, 4) + Number(one.count, 4);
	put(0x2b0, memorized.size());
	for (const auto& one : memorized) bytes += Field(one, 8) + Number(1, 4);
	return bytes;
}

// Each page of the wizard spells with known spells, memorized ones, slots and slots with bonus
static std::string PagesLine(const Actor* who)
{
	std::string text;
	for (const auto& page : (who->spellbook.*Get(PagesOf()))[1]) {
		text += fmt::format(" {} known", page->Level);
		for (const auto& spell : page->knownSpells) text += " " + Text(spell->SpellResRef);
		text += " memorized";
		for (const auto& spell : page->memorizedSpells) text += " " + Text(spell->SpellResRef);
		text += fmt::format(" slots {}/{}", page->SlotCount, page->SlotCountWithBonus);
	}
	return text;
}

// bg2. The page for the second level of wizard spells twice, first without slots and with the memorized spells ONE and THREE, then with 2 slots, 5 with bonus, and ONE. Known: ONE, TWO of the next level, THREE.
// Then two pages that both name the second of the memorized spells ONE, TWO, THREE.
static void PagesOfSpells(Section& s)
{
	InGame("bg2", {}, [&](Map*) {
		s.Line("twice ={}", PagesLine(LoadActor(WithSpells({ { "ONE", 1, 1 }, { "TWO", 2, 1 }, { "THREE", 1, 1 } }, { { 1, 0, 0, 1, 0, 2 }, { 1, 2, 5, 1, 2, 1 } }, { "ONE", "THREE", "ONE" }))));
		s.Line("shared ={}", PagesLine(LoadActor(WithSpells({}, { { 0, 2, 0, 1, 0, 2 }, { 1, 1, 0, 1, 1, 1 } }, { "ONE", "TWO", "THREE" }))));
	});
}

// An area with one actor, the creature <game>.cre of the tests with these flags, this state and the allegiance EA_NEUTRAL: iwd2.are of the tests for IWD2, which has the difficulty 1 for a small party, and ar0100 of the demo for the others, whose version has no difficulty.
static std::string AreaWith(const std::string& game, const std::string& name, ieDword flags, int margin, ieDword creatureFlags, ieDword state)
{
	const bool third = game == "iwd2";
	std::string bytes = WithoutTiles(ReadAll(RepoPath(third ? formats + "are/iwd2.are" : "demo/override/ar0100.are")));
	std::string creature = Patched(Patched(ReadAll(RepoPath(formats + "cre/" + game + ".cre")), 0x10, creatureFlags), 0x20, state);
	// nothing is written about the allegiance in pst, whose file has it elsewhere
	if (game != "pst") creature = Patched(creature, third ? 0x384 : 0x270, EA_NEUTRAL, 1);
	std::string actor(272, 0);
	actor.replace(0, 32, Field(name, 32));
	actor.replace(0x20, 8, Number(600, 2) + Number(900, 2) + Number(600, 2) + Number(900, 2));
	actor = Patched(actor, 0x28, flags);
	actor = Patched(actor, 0x2f, margin, 1);
	actor = Patched(actor, 0x38, 1234);
	actor = Patched(actor, 0x40, 0xffffffff);
	actor = Patched(actor, 0x44, 7);
	actor.replace(0x48, 8, Field("TALK", 8));
	actor = Patched(actor, 0x88, uint32_t(bytes.size()) + 272);
	actor = Patched(actor, 0x8c, uint32_t(creature.size()));
	const size_t header = third ? 0x64 : 0x54;
	bytes = Patched(Patched(bytes, header, uint32_t(bytes.size())), header + 4, 1, 2);
	return bytes + actor + creature;
}

// "game flags margin name area": IE_MC_FLAGS that are MC_SEENPARTY, MC_INVULNERABLE or MC_ENABLED, allegiance, IF_CLEANUP, talks, time of removal, dialog. Then "game state flags of the creature" in AR0201: the number of actors.
static void AreaActors(Section& s)
{
	const auto load = [](const std::string& bytes, const char* area) {
		const auto importer = GetImporter<MapMgr>(IE_ARE_CLASS_ID, Memory(bytes).release());
		Map* map = importer ? importer->GetMap(ResRef(area), true) : nullptr;
		if (!map) Fail(__LINE__);
		return map;
	};
	struct Case {
		ieDword flags;
		int margin;
		const char* name;
		const char* area;
	};
	for (const char* game : { "iwd2", "bg2" }) {
		InGame(game, {}, [&](Map* map) {
			// C++ divides by the number of members
			Member(map);
			for (const Case& one : std::vector<Case> {
				     { 0, 0, "Guard", "AR6104" }, { 2, 0, "Guard", "AR6104" }, { 4, 0, "Guard", "AR6104" }, { 8, 0, "Guard", "AR6104" }, { 14, 0, "Guard", "AR6104" }, { 0, 4, "Guard", "AR6104" }, { 0, 5, "Guard", "AR6104" },
				     { 8, 4, "Guard", "AR6104" }, { 0, 0, "Troll_11", "AR6104" }, { 8, 0, "troll_11", "ar6104" }, { 0, 0, "Troll_11", "AR6105" }, { 0, 0, "Troll_1", "AR6104" } }) {
				const auto actors = load(AreaWith(game, one.name, one.flags, one.margin, 0, 0), one.area)->GetAllActors();
				if (actors.size() != 1) Fail(__LINE__);
				const Actor* who = actors[0];
				s.Line("{} {} {} {} {} = {:x} {} {} {} {} {}", game, one.flags, one.margin, one.name, one.area, who->BaseStats[IE_MC_FLAGS] & (MC_SEENPARTY | MC_INVULNERABLE | MC_ENABLED), who->BaseStats[IE_EA],
				       int(!!(who->GetInternalFlag() & IF_CLEANUP)), who->TalkCount, who->Timers.removalTime, Lower(Text(who->GetDialog(GD_NORMAL))));
			}
		});
	}
	struct Dead {
		const char* game;
		ieDword state;
		ieDword flags;
	};
	for (const Dead& one : std::vector<Dead> { { "pst", STATE_DEAD, MC_REMOVE_CORPSE | MC_KEEP_CORPSE }, { "pst", STATE_DEAD, MC_REMOVE_CORPSE }, { "pst", STATE_DEAD, MC_KEEP_CORPSE }, { "pst", 0, MC_REMOVE_CORPSE }, { "bg2", STATE_DEAD, MC_REMOVE_CORPSE } }) {
		InGame(one.game, {}, [&](Map*) {
			s.Line("{} {:x} {:x} = {}", one.game, one.state, one.flags, load(AreaWith(one.game, "", 0, 0, one.flags, one.state), "AR0201")->GetAllActors().size());
		});
	}
}

// ---- T587: skills ----

// iwd2 with an own skillsta.2da: "number of the case": GetSkill of IE_TRAPS with this skill and the intelligence 14. The cases: the default value of the table, its rows, the skill.
// A first row that lacks a value which is needed has no vector: it is read outside of the list (D853).
static void SkillTable(Section& s)
{
	struct Case {
		const char* missing;
		const char* rows;
		int skill;
	};
	int number = 0;
	for (const Case& one : std::vector<Case> {
		     { "-1", "Disable_Device TRAPS INT 0", 12 }, { "-1", "Disable_Device TRAPS NOSTAT 0", 12 }, { "-1", "Alchemy ALCHEMY INT 0\nDisable_Device TRAPS INT", 0 }, { "0", "Alchemy ALCHEMY INT 0\nDisable_Device TRAPS INT", 0 },
		     { "-1", "Disable_Device TRAPS INT", 12 } }) {
		InGame("iwd2", { { "skillsta.2da", Table(fmt::format("{}\n STAT ABILITY UNTRAINED\n{}\n", one.missing, one.rows)) } }, [&](Map* map) {
			s.Line("{} = {}", number, Protagon(map, { { IE_TRAPS, one.skill }, { IE_INT, 14 } })->GetSkill(IE_TRAPS));
		});
		++number;
	}
}

// ---- the calls ----

static void StageSixVectors(VectorFile& file)
{
	const std::vector<std::pair<const char*, void (*)(Section&)>> sections {
		{ "hard mode", HardMode },
		{ "fists", Fists },
		{ "quick weapons by class", QuickWeapons },
		{ "bonus spells", BonusSpells },
		{ "speed with a load", Loads },
		{ "speed by the avatar", AvatarSpeeds },
		{ "the first refresh", FirstRefresh },
		{ "the recovery of the morale", MoraleRecovery },
		{ "hit points that come back", Healing },
		{ "attacks with haste", Haste },
		{ "skills by race", RaceSkills },
		{ "rest and fatigue", Tiredness },
		{ "hit points of a new character", NewCharacter },
		{ "the backstab of a swashbuckler", Swashbuckler },
		{ "armor bonuses", ArmorBonuses },
		{ "attacks", Attacks },
		{ "bonus luck", BonusLuck },
		{ "icons", Icons },
		{ "the end of a charm", Charm },
		{ "the next step", NextStep },
		{ "the complaint about fatigue", Complaint },
		{ "levels by class", ClassLevels },
		{ "kits", Kits },
		{ "books", Books },
		{ "experience", Experience },
		{ "the end of a panic", PanicEnd },
		{ "who has morale", WhoHasMorale },
		{ "zero stats", ZeroStats },
		{ "luck by wisdom", WisdomLuck },
		{ "hurt", Hurt },
		{ "large changes", LargeChanges },
		{ "marks after loading", MarksAfterLoading },
		{ "spells of feats and classes", AreaAndPartySpells },
		{ "portraits", Portraits },
		{ "pages of spells", PagesOfSpells },
		{ "actors of areas", AreaActors },
		{ "skill table", SkillTable },
	};
	for (const auto& section : sections) {
		Guarded(file, section.first, [&] {
			Section s(file, section.first, Section::ALL);
			section.second(s);
		});
	}
	Guarded(file, "the start of a panic", [&] { PanicStart(file); });
	Guarded(file, "first area", [&] { FirstWeapon(file, { "" }, "first area"); });
	// No test in Blood reads this section yet: stage 8 brings the quick slots, see World.first_entry.
	Guarded(file, "first area with quick slots", [&] { FirstWeapon(file, { "usual", "empty" }, "first area with quick slots"); });
}

static void KnownStageSix(VectorFile& file)
{
	// A single class of level 5 with 5000000 experience, for each class of the tables: what it has after AddExperience(1000), which is the limit of the class, and the limit in xpcap.2da
	Guarded(file, "known experience", [&] {
		Section s(file, "the limit of experience of a class of IWD2 (D848)", Section::ALL);
		InGame("iwd2", {}, [&](Map* map) {
			const AutoTable limits = gamedata->LoadTable("xpcap");
			for (int i = 0; i < 11; ++i) {
				const int classId = int(classesiwd2[i]);
				Actor* who = Protagon(map);
				NoLevels(who);
				Put(who, { { IE_CLASS, classId }, { int(levelslotsiwd2[i]), 5 }, { IE_CLASSLEVELSUM, 5 }, { IE_WIS, 10 } });
				who->CreateDerivedStats();
				Put(who, { { IE_XP, 5000000 } });
				who->AddExperience(1000, 0);
				const std::string& name = class2kits[classId].className;
				s.Line("{} {} has {} in the table {}", classId, name, who->BaseStats[IE_XP], limits->QueryField(name, "VALUE"));
				Gone(map, who);
			}
		});
	});

	Guarded(file, "known ability", [&] {
		Section s(file, "the bonus of a negative ability (D849)", Section::ALL);
		InGame("iwd2", {}, [&](Map* map) {
			Actor* who = Protagon(map);
			for (const int value : { 10, 1, 0, -1, -4 }) {
				Put(who, { { IE_STR, value } });
				s.Line("{} {}", value, who->GetAbilityBonus(IE_STR));
			}
		});
	});

	// rabbit.cre of the demo with this page and then one for the first level of wizard spells. "game kind level"
	Guarded(file, "known pages", [&] {
		Section s(file, "a page of spells without a place (D851)", Section::ALL);
		for (const char* game : { "bg2", "how" }) {
			InGame(game, {}, [&](Map*) {
				for (const auto& one : std::vector<std::pair<int, int>> { { 0, 16 }, { 0, 17 }, { 1, 65535 }, { 3, 0 }, { 4, 0 }, { 10, 0 }, { 11, 0 }, { 65535, 0 }, { 2, 16 } }) {
					const std::string bytes = WithSpells({}, { { one.second, 1, 1, one.first, 0, 1 }, { 0, 1, 1, 1, 1, 1 } }, { "ONE", "TWO" });
					s.Line("{} {} {} {}", game, one.first, one.second, CrashOrNot([&] { LoadActor(bytes); }));
				}
			});
		}
	});
}

#endif
