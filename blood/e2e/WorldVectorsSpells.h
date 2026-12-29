// SPDX-FileCopyrightText: 2026 Contributors to the GemRB project <https://gemrb.org>
//
// SPDX-License-Identifier: GPL-2.0-or-later

// The vectors for the rules of spells (T611, T672 and T673) that "spells in <game>" does not reach. WorldVectors.h includes this file.
//
// Each line is a case, "<inputs> = <results>", in the order of the cases of the test in blood/world/spells_tests.blood that has the same section. There are no
// random inputs, and only the wild mages draw, with the seed 1. The spells are files that SpellFile makes, in Blood spell_file does the same. Every case works on a copy of its
// spell, as GetEffectBlock changes it (D950).

#ifndef WORLD_VECTORS_SPELLS_H
#define WORLD_VECTORS_SPELLS_H

struct FileEffect {
	int opcode;
	int target;
	int timing;
	ieDword duration;
};

struct FileAbility {
	int hostile = 0;
	int target = 1;
	int range = 0;
	int level = 0;
	int time = 0;
	int projectile = 0;
	std::vector<FileEffect> effects;
};

struct SpellFile {
	int kind = IE_SPL_WIZARD;
	ieDword flags = 0;
	int graphics = 0;
	int primary = 0;
	int perLevel = 0;
	int constant = 0;
	bool second = false; // SPL V2.0
	std::vector<FileAbility> abilities;
	std::vector<FileEffect> own;
};

// An effect of version 1: power 2, parameters 5 and 6, any chance, saving throw bonus 3. The secondary type of the spell is 4 and its level 3.
static std::string FileEffectBytes(const FileEffect& fx)
{
	return Number(fx.opcode, 2) + Number(fx.target, 1) + Number(2, 1) + Number(5, 4) + Number(6, 4) + Number(fx.timing, 1) + Number(0, 1) + Number(fx.duration, 4) + Number(100, 1) + Number(0, 1) + std::string(8, '\0') + Number(0, 4) + Number(0, 4) + Number(0, 4) + Number(3, 4) + Number(0, 2) + Number(0, 2);
}

static std::string Bytes(const SpellFile& spell)
{
	const size_t start = spell.second ? 0x82 : 0x72;
	std::string head(start, '\0');
	const auto put = [&](size_t at, uint32_t value, int size) { head.replace(at, size, Number(value, size)); };
	head.replace(0, 8, spell.second ? "SPL V2.0" : "SPL V1  ");
	put(0x18, spell.flags, 4);
	put(0x1c, spell.kind, 2);
	put(0x22, spell.graphics, 2);
	put(0x25, spell.primary, 2);
	put(0x27, 4, 1);
	put(0x28, spell.perLevel, 4);
	put(0x2c, spell.constant, 4);
	put(0x34, 3, 4);
	put(0x64, uint32_t(start), 4);
	put(0x68, uint32_t(spell.abilities.size()), 2);
	put(0x6a, uint32_t(start + 40 * spell.abilities.size()), 4);
	put(0x6e, 0, 2);
	put(0x70, uint32_t(spell.own.size()), 2);
	if (spell.second) {
		put(0x72, spell.perLevel, 1);
		put(0x73, spell.constant, 1);
	}
	std::string abilities;
	std::string effects;
	for (const auto& fx : spell.own) effects += FileEffectBytes(fx);
	for (const auto& one : spell.abilities) {
		abilities += Number(1, 1) + Number(one.hostile, 1) + Number(0, 2) + std::string(8, '\0') + Number(one.target, 1) + Number(0, 1) + Number(one.range, 2) + Number(one.level, 2) + Number(one.time, 4) + std::string(8, '\0');
		abilities += Number(uint32_t(one.effects.size()), 2) + Number(uint32_t(effects.size() / 48), 2) + Number(0, 4) + Number(one.projectile, 2);
		for (const auto& fx : one.effects) effects += FileEffectBytes(fx);
	}
	return head + abilities + effects;
}

static Spell SpellOf(const std::string& name)
{
	const Spell* spell = gamedata->GetSpell(ResRef(name), true);
	if (!spell) Fail(__LINE__);
	return *spell;
}

// opcode>target power(parameters) timing duration, saving throw bonus, variable flag, schools, source, flags, slot, projectile, level of the spell and of the caster, caster, place
static std::string WholeEffect(const Effect& fx)
{
	return fmt::format("{}>{} {}({},{}) t{} d{} b{} v{} q{}/{} s{}/{} f{:x} i{} j{} l{}/{} c{} @{}", fx.Opcode, fx.Target, fx.Power, fx.Parameter1, fx.Parameter2, fx.TimingMode, fx.Duration, int32_t(fx.SavingThrowBonus), fx.IsVariable,
			   fx.PrimaryType, fx.SecondaryType, Text(fx.SourceRef), fx.SourceType, fx.SourceFlags, fx.InventorySlot, fx.Projectile, fx.SpellLevel, int32_t(fx.CasterLevel), IdOrNumber(fx.CasterID), Str(fx.Pos));
}

static std::string WholeEffects(const EffectQueue& queue)
{
	std::string text;
	auto iter = queue.GetFirstEffect();
	while (const Effect* fx = queue.GetNextEffect(iter)) text += (text.empty() ? "" : ", ") + WholeEffect(*fx);
	return text.empty() ? "-" : text;
}

// What goes to the projectile, and what C++ applies to the caster at once
static std::string BlockLine(Spell& spell, Scriptable* caster, int index, int level, int projectile)
{
	std::string own;
	appliedEffects = [&](const Actor*, const EffectQueue& queue) { own += WholeEffects(queue); };
	const EffectQueue queue = spell.GetEffectBlock(caster, Point(700, 900), index, level, projectile);
	appliedEffects = nullptr;
	Events();
	return fmt::format("{} ; {}", WholeEffects(queue), own.empty() ? "-" : own);
}

// ---- T672: blocks of effects ----

// 258 and 259 override their target in some of the games (Sequencer:Activate, SummonCreature2), and 195 is the tint of the screen that pst leaves alone.
static const std::vector<FileEffect> MIXED { { 12, 2, 1, 0 }, { 15, 1, 0, 100 }, { 17, 0, 3, 100 }, { 258, 1, 4, 50 }, { 259, 1, 9, 50 }, { 12, 1, 10, 7 }, { 195, 2, 0, 60 }, { 44, 5, 0, 33 } };
static const std::vector<FileEffect> OWN { { 15, 2, 0, 100 }, { 12, 0, 1, 0 }, { 44, 5, 4, 30 } };

// FEAT_ENCHANTMENT, FEAT_EVOCATION, FEAT_NECROMANCY and FEAT_TRANSMUTE of splfocus.2da of iwd2
static const std::array<int, 4> focusStats { 105, 106, 107, 108 };

// Two abilities, for the levels 0 and 5. Only the second is hostile.
static SpellFile BlockSpell(int kind, ieDword flags = 0, int primary = 0)
{
	SpellFile spell;
	spell.kind = kind;
	spell.flags = flags;
	spell.primary = primary;
	spell.abilities = { { 0, 1, 30, 0, 1, 6, MIXED }, { 4, 1, 60, 5, 1, 10, { { 12, 2, 1, 0 }, { 15, 1, 0, 200 } } } };
	spell.own = OWN;
	return spell;
}

static Files BlockFiles()
{
	SpellFile simple = BlockSpell(IE_SPL_WIZARD, SF_SIMPLIFIED_DURATION);
	simple.perLevel = 3;
	simple.constant = 4;
	SpellFile second = simple;
	second.flags = 0x4000;
	second.second = true;
	SpellFile large = BlockSpell(IE_SPL_WIZARD);
	large.abilities[0].effects = { { 15, 2, 0, 100000000 }, { 15, 2, 0, 3 } };
	Files files { { "simple1.spl", Bytes(simple) }, { "simple2.spl", Bytes(second) }, { "large.spl", Bytes(large) }, { "hostile.spl", Bytes(BlockSpell(IE_SPL_WIZARD, SF_HOSTILE)) } };
	for (int kind = 0; kind <= 5; ++kind) files[fmt::format("kind{}.spl", kind)] = Bytes(BlockSpell(kind));
	for (const int primary : { 1, 2, 4, 6, 9 }) files[fmt::format("school{}.spl", primary)] = Bytes(BlockSpell(IE_SPL_INNATE, 0, primary));
	return files;
}

struct BlockCase {
	const char* name;
	int index;
	int level;
	StatValues stats;
	int modifier = -1; // parameter 2 of an effect SpellDurationModifier with 200, or none
	char caster = 'm'; // a member, a door or nobody
	int projectile = 0;
};

// "game name index level projectile caster stats effect"
static void Blocks(Section& s)
{
	const auto run = [&](const std::string& game, const Files& tables, const std::vector<BlockCase>& cases) {
		Files files = BlockFiles();
		files.insert(tables.begin(), tables.end());
		InGame(game, files, [&](Map* map) {
			Actor* who = Member(map);
			const Actor::stats_t clean = who->Modified;
			const Door* door = map->TMap->GetDoor(0);
			for (const auto& one : cases) {
				who->Modified = clean;
				who->fxqueue = EffectQueue();
				who->fxqueue.SetOwner(who);
				std::string stats;
				for (const auto& entry : one.stats) {
					who->Modified[entry.first] = ieDword(entry.second);
					stats += fmt::format("{}{}:{}", stats.empty() ? "" : ",", entry.first, entry.second);
				}
				if (one.modifier >= 0) {
					EffectRef ref { "SpellDurationModifier", -1 };
					who->fxqueue.AddEffect(EffectQueue::CreateEffect(ref, 200, one.modifier, FX_DURATION_INSTANT_PERMANENT));
				}
				Scriptable* caster = one.caster == 'm' ? static_cast<Scriptable*>(who) : one.caster == 'd' ? const_cast<Door*>(door) : nullptr;
				Spell spell = SpellOf(one.name);
				s.Line("{} {} {} {} {} {} {} {} = {}", game, one.name, one.index, one.level, one.projectile, one.caster, stats.empty() ? "-" : stats, one.modifier, BlockLine(spell, caster, one.index, one.level, one.projectile));
			}
		});
	};
	const StatValues longer { { IE_SPELLDURATIONMODMAGE, 50 }, { IE_SPELLDURATIONMODPRIEST, 150 } };
	std::vector<BlockCase> cases { { "KIND1", 0, 1, {} }, { "KIND1", 1, 5, {} }, { "KIND1", 1, 5, {}, -1, 'm', 77 }, { "KIND1", -1, 5, {} }, { "KIND1", -1, 5, longer }, { "HOSTILE", 0, 1, {} }, { "KIND1", 0, 1, longer, -1, 'd' }, { "KIND1", 0, 1, longer, -1, 'n' }, { "KIND1", -1, 1, {}, -1, 'n' } };
	for (const char* name : { "KIND0", "KIND1", "KIND2", "KIND3", "KIND4", "KIND5" }) cases.push_back({ name, 0, 1, longer });
	cases.push_back({ "LARGE", 0, 1, { { IE_SPELLDURATIONMODMAGE, 250 } } });
	cases.push_back({ "LARGE", 0, 1, { { IE_SPELLDURATIONMODMAGE, -50 } } });
	// the modifier 2, for songs, is D956
	for (const char* name : { "KIND5", "KIND3" }) {
		for (const int modifier : { 0, 1 }) cases.push_back({ name, 0, 1, longer, modifier });
	}
	cases.push_back({ "KIND1", 0, 1, {}, 2 });
	// the index is the level for these
	for (const char* name : { "SIMPLE1", "SIMPLE2" }) {
		for (const int level : { 0, 1, 20 }) cases.push_back({ name, level, level, {} });
		cases.push_back({ name, 7, 7, longer });
		cases.push_back({ name, -1, 7, {} });
	}
	auto schools = cases;
	for (const char* name : { "SCHOOL1", "SCHOOL2", "SCHOOL9" }) {
		for (const int value : { 0, 1, 2, 9 }) schools.push_back({ name, 0, 1, { { 100, value }, { 101, value } } });
	}
	schools.push_back({ "SCHOOL1", -1, 1, { { 100, 1 } } });
	schools.push_back({ "SCHOOL1", 0, 1, { { 100, 1 } }, -1, 'd' });
	// the first school has the stat 0, which is none
	run("bg2", { { "splfocus.2da", Table("0\n STAT SLOT1 SLOT2\nNONE 0 2 4\nONE 100 2 4\nTWO 101 7 300\n") } }, schools);

	// SKIP_FX_IDX is the place of the effect that stays. KIND4 is not in the table.
	auto fixed = cases;
	for (const char* name : { "KIND1", "KIND2", "KIND3", "KIND4", "KIND5" }) {
		for (const int level : { 1, 9 }) fixed.push_back({ name, 0, level, {} });
	}
	fixed.push_back({ "KIND1", 1, 9, {} });
	fixed.push_back({ "KIND1", -1, 9, {} });
	fixed.push_back({ "KIND2", -1, 9, {} });
	fixed.push_back({ "HOSTILE", 1, 9, {} });
	run("pst", { { "spldurat.2da", Table("0\n BASE PER_LEVEL SKIP_FX_IDX DELAY MAX\nkind1 10 5 -1 7 40\nkind2 20 1 1 0 0\nKIND3 0 5 6 0 25\nKIND5 9 0 -1 0 0\n") } }, fixed);

	auto feats = cases;
	for (const char* name : { "SCHOOL1", "SCHOOL4", "SCHOOL6", "SCHOOL9" }) {
		for (const int value : { 0, 1, 2 }) {
			StatValues stats;
			for (const int stat : focusStats) stats.emplace_back(stat, value);
			feats.push_back({ name, 0, 1, stats });
		}
	}
	run("iwd2", {}, feats);
}

// Whatever C++ does by the number of an opcode: a spell with 512 effects for the caster, one for each opcode. Those that go to the projectile are "other target". Then spells with one of the opcodes.
// "two abilities" has nothing in the first ability and damage and Cure:Death in the second, "simple" has it with SF_SIMPLIFIED_DURATION too, and "own" has them in the spell itself.
static void Opcodes(Section& s)
{
	for (const char* game : { "bg1", "bg2", "how", "iwd", "iwd2", "pst" }) {
		InGame(game, {}, [&](Map* map) {
			Actor* who = Member(map);
			Spell all;
			all.ext_headers.resize(1);
			for (ieDword opcode = 0; opcode < 512; ++opcode) {
				Effect fx;
				fx.Opcode = opcode;
				fx.Target = FX_TARGET_SELF;
				all.ext_headers[0].features.push_back(fx);
			}
			std::string others;
			std::string taming;
			std::string damage;
			const EffectQueue queue = all.GetEffectBlock(who, who->Pos, 0, 1);
			auto iter = queue.GetFirstEffect();
			while (const Effect* fx = queue.GetNextEffect(iter)) others += fmt::format(" {}", fx->Opcode);
			for (const Effect& fx : all.ext_headers[0].features) {
				Spell one;
				one.ext_headers.resize(1);
				one.ext_headers[0].features.push_back(fx);
				if (one.ContainsTamingOpcode()) taming += fmt::format(" {}", fx.Opcode);
				if (one.ContainsDamageOpcode()) damage += fmt::format(" {}", fx.Opcode);
			}
			s.Line("{} other target{}", game, others);
			s.Line("{} taming{}", game, taming);
			s.Line("{} damage{}", game, damage);
			EffectRef cure { "Cure:Death", -1 };
			EffectQueue::ResolveEffect(cure);
			for (const char* kind : { "two abilities", "simple", "own" }) {
				Spell spell;
				spell.ext_headers.resize(2);
				if (kind[0] == 's') spell.Flags = SF_SIMPLIFIED_DURATION;
				auto& effects = kind[0] == 'o' ? spell.casting_features : spell.ext_headers[1].features;
				for (const int opcode : { 12, cure.opcode }) {
					Effect fx;
					fx.Opcode = opcode;
					effects.push_back(fx);
				}
				s.Line("{} {} = damage {} taming {}", game, kind, int(spell.ContainsDamageOpcode()), int(spell.ContainsTamingOpcode()));
			}
			Events();
		});
	}
}

// ---- T673: levels, distances and times ----

// Three abilities for the levels 0, 5 and 9 with the ranges 30, 60 and 100 and the times 9, 4 and 12
static SpellFile Growing(int target, ieDword flags = 0)
{
	SpellFile spell;
	spell.flags = flags;
	spell.abilities = { { 0, target, 30, 0, 9, 0, {} }, { 0, target, 60, 5, 4, 0, {} }, { 0, target, 100, 9, 12, 0, {} } };
	return spell;
}

// "game name visual range of the caster, level" for a member of class 1, or a door: target of the first ability after loading, distance.
// SPWI207 (knock) is for an area in splspec.2da of bg2 and iwd2, and SPIN103 for the dead in pst.
static void Distances(Section& s)
{
	SpellFile none;
	const Files files { { "grows.spl", Bytes(Growing(1)) }, { "dead.spl", Bytes(Growing(3)) }, { "simple.spl", Bytes(Growing(1, SF_SIMPLIFIED_DURATION)) }, { "spwi207.spl", Bytes(Growing(1)) }, { "spin103.spl", Bytes(Growing(1)) }, { "spin108.spl", Bytes(Growing(2)) }, { "none.spl", Bytes(none) } };
	for (const char* game : { "bg2", "pst", "iwd2" }) {
		InGame(game, files, [&](Map* map) {
			Actor* who = Member(map);
			NoLevels(who);
			for (const char* name : { "GROWS", "DEAD", "SIMPLE", "SPWI207", "SPIN103", "SPIN108", "NONE" }) {
				const Spell spell = SpellOf(name);
				const std::string target = spell.ext_headers.empty() ? "-" : fmt::format("{}", spell.ext_headers[0].Target);
				for (const auto& one : std::vector<std::pair<int, int>> { { 200, 0 }, { 200, 1 }, { 200, 4 }, { 200, 5 }, { 200, 12 }, { 14, 9 }, { 45, 9 }, { 0, 9 } }) {
					Put(who, { { IE_CLASS, 1 }, { IE_LEVEL, one.second }, { IE_LEVELMAGE, one.second }, { IE_CLASSLEVELSUM, one.second }, { IE_VISUALRANGE, one.first } });
					s.Line("{} {} {} {} = target {} distance {}", game, name, one.first, one.second, target, spell.GetCastingDistance(who));
				}
				s.Line("{} {} door = distance {}", game, name, spell.GetCastingDistance(map->TMap->GetDoor(0)));
			}
			Events();
		});
	}
}

static std::string CasterLevels(Actor* who)
{
	std::string text;
	for (int kind = 0; kind <= 5; ++kind) text += fmt::format(" {}:{}:{}:{}", kind, int32_t(who->GetBaseCasterLevel(kind)), int32_t(who->GetBaseCasterLevel(kind, 1)), int32_t(who->GetCasterLevel(kind)));
	return text + fmt::format(" any {}", int32_t(who->GetAnyActiveCasterLevel()));
}

// "game class flags" with the levels 7, 5 and 3: for each kind of spell the level without bonus, the same without the average, and with the bonus. Then the level for any spell.
// iwd2 has "class:level" for up to two classes instead, and their sum.
static void CasterLevelLines(Section& s)
{
	for (const char* game : { "bg1", "bg2", "how", "pst" }) {
		InGame(game, {}, [&](Map* map) {
			const auto line = [&](int classId, ieDword flags, const StatValues& more) {
				// see D954
				if (classId > 0 && classId < int(levelStats.size()) && levelStats[classId - 1].empty()) return;
				Actor* who = Protagon(map, { { IE_CLASS, classId }, { IE_KIT, 0 }, { IE_MC_FLAGS, flags }, { IE_SPECIFIC, 0 }, { IE_LEVEL, 7 }, { IE_LEVEL2, 5 }, { IE_LEVEL3, 3 } });
				Put(who, more);
				who->ResetMC();
				std::string text;
				for (const auto& entry : more) text += fmt::format(" {}:{}", entry.first, entry.second);
				s.Line("{} {} {:x}{} ={}", game, classId, flags, text, CasterLevels(who));
				Gone(map, who);
			};
			for (const int classId : { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 130 }) line(classId, 0, {});
			// a mage who was a fighter or a cleric, before and after he has more levels than there
			for (const int flag : { MC_WAS_FIGHTER, MC_WAS_CLERIC }) {
				const int classId = flag == MC_WAS_FIGHTER ? 7 : 14;
				line(classId, flag, {});
				line(classId, flag, { { IE_LEVEL2, 9 } });
				line(classId, flag, { { IE_LEVEL, 2 }, { IE_LEVEL2, 2 } });
			}
			for (const int classId : { 1, 2, 3 }) line(classId, 0, { { IE_CASTINGLEVELBONUSMAGE, 2 }, { IE_CASTINGLEVELBONUSCLERIC, -3 } });
			line(2, 0, { { IE_SPECIFIC, 2 } });
		});
	}
	InGame("iwd2", {}, [&](Map* map) {
		const auto line = [&](const std::vector<std::pair<int, int>>& levels, const StatValues& more) {
			Actor* who = Protagon(map);
			NoLevels(who);
			std::string text;
			int sum = 0;
			for (const auto& one : levels) {
				Put(who, { { levelslotsiwd2[one.first], one.second }, { IE_CLASS, int(classesiwd2[one.first]) } });
				text += fmt::format(" {}:{}", one.first, one.second);
				sum += one.second;
			}
			Put(who, { { IE_CLASSLEVELSUM, sum } });
			Put(who, more);
			for (const auto& entry : more) text += fmt::format(" stat {}:{}", entry.first, entry.second);
			s.Line("iwd2{} ={}", text, CasterLevels(who));
			Gone(map, who);
		};
		for (int i = 0; i < 11; ++i) line({ { i, 7 } }, {});
		line({ { ISCLERIC, 3 }, { ISDRUID, 5 } }, {});
		line({ { ISPALADIN, 3 }, { ISRANGER, 5 } }, {});
		line({ { ISMAGE, 3 }, { ISBARD, 5 } }, {});
		line({ { ISBARD, 3 }, { ISSORCERER, 5 } }, {});
		line({ { ISCLERIC, 3 }, { ISMAGE, 5 } }, { { IE_CASTINGLEVELBONUSMAGE, 2 }, { IE_CASTINGLEVELBONUSCLERIC, 1 } });
	});
}

static constexpr int WILD_MAGE = 0x4000 + 30;

// One protagon of bg2 with lvlmodwm.2da of gemrb/tests/resources/world, whose modifier is 0 before each line. "level class kind feedback": the level, the modifier that stays, the draws, the events and the token LEVELDIF.
// "again": the next question after a modifier that is not 0, which leaves it out.
static void WildMages(Section& s)
{
	InGame("bg2", {}, [&](Map* map) {
		Actor* who = Protagon(map, { { IE_KIT, WILD_MAGE }, { IE_MC_FLAGS, 0 } });
		Events();
		Seed(1);
		auto& tokens = core->GetTokenDictionary();
		const auto line = [&](int level, int classId, int kind, int feedback, bool again) {
			Put(who, { { IE_CLASS, classId }, { IE_LEVEL, level } });
			core->GetDictionary().Set("Effect Text Level", feedback);
			UpdateActorConfig();
			if (!again) who->WMLevelMod = 0;
			tokens["LEVELDIF"] = u"-";
			Draws();
			const int answer = int32_t(who->GetCasterLevel(kind));
			s.Line("{} {} {} {} {} = {} modifier {} draws {}{} token {}", level, classId, kind, feedback, again ? "again" : "new", answer, who->WMLevelMod, Draws(), Events(), Utf8(tokens["LEVELDIF"]));
		};
		for (const int level : { 0, 1, 2, 3, 5, 6, 11, 12, 21, 40 }) {
			for (int i = 0; i < 4; ++i) {
				line(level, 1, IE_SPL_WIZARD, FT_ANY, false);
				if (who->WMLevelMod) line(level, 1, IE_SPL_WIZARD, FT_ANY, true);
			}
		}
		for (int i = 0; i < 4; ++i) line(2, 1, IE_SPL_WIZARD, FT_ANY & ~FT_STATES, false);
		// other kinds of spells, and a fighter with the kit
		for (const int kind : { 0, 2, 3, 4, 5 }) line(2, 1, kind, FT_ANY, false);
		line(2, 2, IE_SPL_WIZARD, FT_ANY, false);
		// the bonus of the stat comes to it, but the row of the table is that without it
		Put(who, { { IE_CASTINGLEVELBONUSMAGE, 3 } });
		for (int i = 0; i < 3; ++i) line(2, 1, IE_SPL_WIZARD, FT_ANY, false);
	});
}

// "game spell level of the cleric": the level for the kinds 1, 2 and 4, with a sum of levels of 9
static void Boons(Section& s)
{
	for (const char* game : { "iwd2", "bg2" }) {
		InGame(game, {}, [&](Map* map) {
			Actor* who = Protagon(map);
			for (const char* name : { "SPIN263", "SPIN271", "spin265", "SPIN262", "SPIN272", "SPIN2", "SPIN26", "SPIN1263", "SPWI263", "" }) {
				for (const int level : { 0, 3 }) {
					NoLevels(who);
					Put(who, { { IE_CLASS, game[0] == 'b' ? 3 : 5 }, { IE_CLASSLEVELSUM, 9 }, { IE_LEVEL, level }, { IE_LEVELCLERIC, level } });
					who->SetSpellResRef(ResRef(name));
					s.Line("{} {} {} = {} {} {}", game, *name ? name : "-", level, int32_t(who->GetCasterLevel(1)), int32_t(who->GetCasterLevel(2)), int32_t(who->GetCasterLevel(4)));
				}
			}
			Events();
		});
	}
}

// "game name level mental speed, effect": the ticks of the cast (CastSpell on the caster). The level 0 is that of the caster, who has the level 6. The effect is "parameter 2:parameter 1" of CastingSpeedModifier.
// GROWS has the times 9, 4 and 12 at the levels 0, 5 and 9, and SIMPLE the first for all.
static void CastingTimes(Section& s)
{
	const Files files { { "grows.spl", Bytes(Growing(1)) }, { "simple.spl", Bytes(Growing(1, SF_SIMPLIFIED_DURATION)) } };
	struct Limit {
		int kind;
		int value;
	};
	for (const char* game : { "bg2", "iwd2", "pst" }) {
		InGame(game, files, [&](Map* map) {
			Actor* who = Member(map);
			NoLevels(who);
			Put(who, { { IE_CLASS, 1 }, { IE_LEVEL, 6 }, { IE_CLASSLEVELSUM, 6 } });
			const auto line = [&](const char* name, int level, int speed, const Limit* limit) {
				who->fxqueue = EffectQueue();
				who->fxqueue.SetOwner(who);
				if (limit) {
					EffectRef ref { "CastingSpeedModifier", -1 };
					who->fxqueue.AddEffect(EffectQueue::CreateEffect(ref, limit->value, limit->kind, FX_DURATION_INSTANT_PERMANENT));
				}
				who->Modified[IE_MENTALSPEED] = speed;
				who->SetSpellResRef(ResRef(name));
				s.Line("{} {} {} {} {} = {}", game, name, level, speed, limit ? fmt::format("{}:{}", limit->kind, limit->value) : "-", who->CastSpell(who, false, false, true, level));
				Events();
			};
			for (const char* name : { "GROWS", "SIMPLE" }) {
				for (const int level : { 0, 1, 5, 9, 20 }) {
					for (const int speed : { -3, 0, 2, 9, 20 }) line(name, level, speed, nullptr);
				}
			}
			// pst has no such effect
			if (game[0] != 'p') {
				for (const Limit& limit : std::vector<Limit> { { 2, 0 }, { 2, 3 }, { 2, 5 }, { 2, 9 }, { 2, 10 }, { 2, 12 }, { 2, -1 }, { 1, 3 }, { 0, 3 } }) {
					for (const int level : { 1, 5, 9 }) {
						for (const int speed : { 0, 2, -3 }) line("GROWS", level, speed, &limit);
					}
				}
			}
			Door* door = map->TMap->GetDoor(0);
			for (const char* name : { "GROWS", "SIMPLE" }) {
				door->SetSpellResRef(ResRef(name));
				for (const int level : { 0, 9 }) s.Line("{} {} {} door = {}", game, name, level, door->CastSpell(who, false, false, true, level));
			}
			Events();
		});
	}
}

// ---- T611: glow and sounds, special spells, books ----

// An own cgtable.2da of 13 rows. "game graphics kind ticks sex": number of the sound after loading, the effect with its projectile, and the sound.
// bg1 has neither feature for casting sounds, bg2 both, how only CASTING_SOUNDS and pst only CASTING_SOUNDS2.
static void Glows(Section& s)
{
	const std::vector<const char*> sounds { "*", "0", "5", "9", "10", "12", "99", "100", "255", "256", "-1", "-2", "300" };
	std::string rows = "*\n RESREF SOUND EFFECT\n";
	for (size_t i = 0; i < sounds.size(); ++i) rows += fmt::format("R{} GLOW{} {} *\n", i, i, sounds[i]);
	Files files { { "cgtable.2da", Table(rows) } };
	const std::vector<int> graphics { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 65535 };
	for (const int number : graphics) {
		for (int kind = 0; kind <= 5; ++kind) {
			SpellFile spell;
			spell.graphics = number;
			spell.kind = kind;
			files[fmt::format("g{}k{}.spl", number, kind)] = Bytes(spell);
		}
	}
	for (const char* game : { "bg1", "bg2", "how", "pst" }) {
		InGame(game, files, [&](Map* map) {
			Actor* who = Member(map);
			Events();
			const auto line = [&](int number, int kind, int ticks, int sex) {
				const Spell spell = SpellOf(fmt::format("G{}K{}", number, kind));
				EffectQueue queue;
				queue.SetOwner(who);
				spell.AddCastingGlow(&queue, ticks, sex);
				auto iter = queue.GetFirstEffect();
				const Effect* fx = queue.GetNextEffect(iter);
				s.Line("{} {} {} {} {} = {} {} j{}{}", game, number, kind, ticks, sex, spell.CastingSound, EffectsLine(queue), fx->Projectile, Events());
			};
			for (const int number : graphics) line(number, IE_SPL_WIZARD, 60, SEX_MALE);
			for (const int number : { 2, 5 }) {
				for (const int ticks : { 0, 1, 2, 3, 4 }) {
					for (const int sex : { SEX_MALE, SEX_FEMALE }) line(number, IE_SPL_WIZARD, ticks, sex);
				}
			}
			for (int sex = 0; sex <= 10; ++sex) line(5, IE_SPL_WIZARD, 60, sex);
			for (int kind = 0; kind <= 5; ++kind) line(5, kind, 60, SEX_FEMALE);
		});
	}
}

// An own splspec.2da with a row for each combination of flags. "game name state": what CheckSpecialSpell says to a protagon who can speak, who is silenced, and who is silenced with the feat Subvocal Casting or the state Vocalize.
static void SpecialSpells(Section& s)
{
	std::string rows = "0\n FLAGS AMOUNT LIMIT\n";
	const std::vector<int> flags { 0, 1, 2, 3, 4, 5, 6, 7, 8, 32, 64, 128, -1 };
	for (size_t i = 0; i < flags.size(); ++i) rows += fmt::format("FLAG{} {} 0 0\n", i, flags[i]);
	for (const char* game : { "bg2", "iwd2" }) {
		InGame(game, { { "splspec.2da", Table(rows) } }, [&](Map* map) {
			for (const char* state : { "speaks", "silenced", "feat", "vocalize" }) {
				Actor* who = Protagon(map, { { IE_FEATS1, 0 }, { IE_FEATS2, 0 }, { IE_FEATS3, 0 }, { IE_STATE_ID, 0 } });
				if (state[0] != 's' || state[1] != 'p') who->Modified[IE_STATE_ID] = STATE_SILENCED;
				if (state[0] == 'f') who->SetFeat(Feat::SubvocalCasting, BitOp::OR);
				if (state[0] == 'v') who->SetSpellState(SS_VOCALIZE);
				s.Line("{} {} = silenced {}", game, state, int(who->CheckSilenced()));
				for (size_t i = 0; i <= flags.size(); ++i) {
					const ResRef name(fmt::format("FLAG{}", i));
					s.Line("{} {} {} = {} {}", game, name, state, gamedata->GetSpecialSpell(name), gamedata->CheckSpecialSpell(name, who));
				}
				Gone(map, who);
			}
		});
	}
}

static const Files SPELL_LISTS {
	{ "listspll.2da", Table("0\n BARD CLERIC DRUID PALADIN RANGER SORCERER WIZARD NAME\n0 0 2 0 0 3 0 0 SPAAA\n1 1 1 1 1 1 1 1 SPBBB\n2 0 0 0 0 0 5 6 SPCCC\n3 0 0 0 0 0 0 0 SPDDD\n4 9 8 7 6 5 4 3 SPEEE\n5 4 4 4 4 4 4 4 SPFFF\n") },
	{ "listmage.2da", Table("0\n A B C D E F G H I NAME\n0 7 7 7 7 7 7 7 7 7 SPCCC\n") },
	{ "listdomn.2da", Table("0\n A B C D E F G H I NAME\n0 0 3 0 0 0 0 0 0 1 SPAAA\n1 1 1 1 1 1 1 1 1 1 **CCC\n2 2 2 0 0 0 0 0 0 0 SPEEE\n3 0 4 5 0 0 0 0 0 0 SPEEE\n") },
	{ "listinnt.2da", Table("0\n NAME\n0 SPINN\n1 SPFFF\n") },
	{ "listsong.2da", Table("0\n X NAME\n0 1 SPSNG\n1 1 SPTWO\n") },
	{ "listshap.2da", Table("0\n NAME\n0 SPSHP\n1 SPTWO\n2 SPINN\n") },
};

// Own lists. "name level classes kit": the book and the level that FindSpellType gives.
static void BooksOfSpells(Section& s)
{
	InGame("iwd2", SPELL_LISTS, [&](Map*) {
		const auto importer = GetImporter<ActorMgr>(IE_CRE_CLASS_ID);
		const auto line = [&](const char* name, int before, unsigned int classes, unsigned int kit) {
			ieWord level = before;
			const int type = importer->FindSpellType(ResRef(name), level, classes, kit);
			s.Line("{} {} {:x} {:x} = {} {}", name, before, classes, kit, type, level);
		};
		for (const char* name : { "SPAAA", "spbbb", "SPCCC", "SPDDD", "SPEEE", "SPFFF", "SPINN", "SPSNG", "SPSHP", "SPTWO", "SPGONE", "**CCC" }) {
			for (const unsigned int classes : { 0x0, 0x1, 0x2, 0x12, 0x20, 0x40, 0x60, 0x7f, 0x80, 0x700 }) line(name, 9, classes, 0x8000);
		}
		// 0x18000 has two bits, and the highest one counts. 0x1000000 is behind the last domain.
		for (const char* name : { "SPAAA", "SPEEE" }) {
			for (const unsigned int kit : { 0x8000, 0x10000, 0x18000, 0x20000, 0x800000, 0x1000000 }) {
				for (int level = 0; level <= 4; ++level) line(name, level, 0x2, kit);
			}
		}
	});
}

// ---- files that no game has ----

// Icons, saving throws, flags, tables and levels that only own files reach. Each line says what it is about.
static void UnusualFiles(Section& s)
{
	SpellFile plain;
	plain.abilities = { { 0, 1, 30, 0, 1, 0, { { 12, 2, 1, 0 } } }, { 0, 1, 60, 1, 1, 0, {} } };

	// The last letter of the icon, and the bits SF_IGNORE_DIFFICULTY and SF_LIMIT_EFFECT_STACKING of the saving throw
	const std::vector<std::pair<std::string, uint32_t>> icons { { "SPWI101B", 0x2000001 }, { "B", 0x800001 }, { "", 0x2800000 }, { "SPWI101C", 1 } };
	Files files;
	for (size_t i = 0; i < icons.size(); ++i) {
		std::string bytes = Bytes(plain);
		bytes.replace(0x3a, 8, icons[i].first + std::string(8 - icons[i].first.size(), '\0'));
		// behind the head and two abilities
		bytes.replace(0x72 + 2 * 40 + 36, 4, Number(icons[i].second, 4));
		files[fmt::format("icon{}.spl", i)] = bytes;
	}
	for (const char* game : { "bg1", "bg2", "bg2ee" }) {
		InGame(game, files, [&](Map*) {
			for (size_t i = 0; i < icons.size(); ++i) {
				const Spell spell = SpellOf(fmt::format("ICON{}", i));
				s.Line("{} icon {} saving throw {:x} = {} {:x}", game, icons[i].first.empty() ? "-" : icons[i].first, icons[i].second, Text(spell.SpellbookIcon), spell.ext_headers[0].features[0].SavingThrowType);
			}
		});
	}

	// Both flags for the target, a second ability from level 1 on for a caster below it, and what "glows of casts" does not show
	files = { { "splspec.2da", Table("0\n FLAGS AMOUNT LIMIT\nBOTH 96 0 0\nAREA 32 0 0\nDEAD 64 0 0\n") } };
	for (const char* name : { "both", "area", "dead", "near" }) files[std::string(name) + ".spl"] = Bytes(plain);
	InGame("bg2", files, [&](Map* map) {
		Actor* who = Member(map);
		for (const char* name : { "BOTH", "AREA", "DEAD", "NEAR" }) s.Line("{} target {}", name, SpellOf(name).ext_headers[0].Target);
		for (const int bonus : { 0, 1, -3 }) {
			Put(who, { { IE_CLASS, 1 }, { IE_LEVEL, 0 }, { IE_VISUALRANGE, 200 }, { IE_CASTINGLEVELBONUSMAGE, bonus } });
			s.Line("level 0 and {} = distance {}", bonus, SpellOf("NEAR").GetCastingDistance(who));
		}
		EffectQueue queue;
		queue.SetOwner(who);
		SpellOf("NEAR").AddCastingGlow(&queue, 5, SEX_MALE);
		auto iter = queue.GetFirstEffect();
		const Effect* fx = queue.GetNextEffect(iter);
		s.Line("glow target {} chance {} to {} at {}", fx->Target, fx->ProbabilityRangeMin, fx->ProbabilityRangeMax, Str(fx->Pos));
		Events();
	});

	// A delay above 16 bits, and a spell with SF_SIMPLIFIED_DURATION that has a fixed duration too
	files = BlockFiles();
	files["spldurat.2da"] = Table("0\n BASE PER_LEVEL SKIP_FX_IDX DELAY MAX\nKIND2 20 1 -1 70000 0\nSIMPLE1 10 5 -1 7 0\n");
	InGame("pst", files, [&](Map* map) {
		Actor* who = Member(map);
		for (const char* name : { "KIND2", "SIMPLE1" }) {
			for (const int index : { 0, -1 }) {
				Spell spell = SpellOf(name);
				s.Line("{} {} = {}", name, index, BlockLine(spell, who, index, 1, 0));
			}
		}
	});

	// The order of the classes
	InGame("iwd2", {}, [&](Map* map) {
		for (const auto& pair : std::vector<std::pair<int, int>> { { ISDRUID, ISPALADIN }, { ISRANGER, ISSHAMAN }, { ISMAGE, ISSORCERER } }) {
			Actor* who = Protagon(map);
			NoLevels(who);
			Put(who, { { levelslotsiwd2[pair.first], 3 }, { levelslotsiwd2[pair.second], 5 }, { IE_CLASS, int(classesiwd2[pair.first]) }, { IE_CLASSLEVELSUM, 8 } });
			s.Line("{}:3 {}:5 ={}", pair.first, pair.second, CasterLevels(who));
			Gone(map, who);
		}
	});

	// Lists without columns, a spell of a domain that is switched off, and one whose name begins with a number, which is behind the columns of the domains
	files = SPELL_LISTS;
	for (const char* list : { "listsong.2da", "listshap.2da" }) files[list] = Table("0\n NAME\nSPAAA\n");
	files["listmage.2da"] = Table("0\n A B C D E F G H I NAME\n0 7 7 7 7 7 7 7 7 7 3GUARD\n");
	files["listspll.2da"] = Table("0\n BARD CLERIC DRUID PALADIN RANGER SORCERER WIZARD NAME\n0 0 2 0 0 3 0 0 **CCC\n1 0 2 0 0 0 0 0 3GUARD\n");
	files["listdomn.2da"] = Table("0\n A B C D E F G H I NAME\n0 3 3 3 3 3 3 3 3 3 **CCC\n1 3 0 0 0 0 0 0 0 3 3GUARD\n");
	InGame("iwd2", files, [&](Map*) {
		for (const char* name : { "**CCC", "3GUARD", "SPAAA" }) {
			for (const unsigned int kit : { 0x8000, 0x800000, 0x1000000, 0x2000000 }) {
				ieWord level = 2;
				const int type = GetImporter<ActorMgr>(IE_CRE_CLASS_ID)->FindSpellType(ResRef(name), level, 2, kit);
				s.Line("{} {:x} = {} {}", name, kit, type, level);
			}
		}
	});

	// Modifiers for each level up to 130, and for two levels with a default of 4
	std::string rows = "0\n 1\n";
	for (int i = 1; i <= 130; ++i) rows += fmt::format("{} {}\n", i, i);
	for (const std::string& table : { rows, std::string("4\n 1\n1 1\n2 0\n") }) {
		InGame("bg2", { { "lvlmodwm.2da", Table(table) } }, [&](Map* map) {
			Actor* who = Protagon(map, { { IE_CLASS, 1 }, { IE_KIT, WILD_MAGE }, { IE_MC_FLAGS, 0 } });
			for (const int level : { 0, 1, 2, 3, 50, 51, 127, 128, 129, 200 }) {
				Put(who, { { IE_LEVEL, level } });
				who->WMLevelMod = 0;
				Events();
				const int answer = int32_t(who->GetCasterLevel(IE_SPL_WIZARD));
				s.Line("{} modifiers, level {} = {} modifier {}{}", table == rows ? 130 : 2, level, answer, who->WMLevelMod, Events());
			}
		});
	}
}

// ---- wild mages who cast, and casters whose stats changed ----

OPEN(SpellCastOf, &Scriptable::SpellCast, int (Scriptable::*)(bool, Scriptable*, int));
OPEN(OrientationOf, &Movable::Orientation, orient_t Movable::*);

// A mage with the kit asks for the distance, again without a new cast, casts with his own level, and casts with a given one. Each starts with the seed 1 to 80.
// The own effect of the spell tells the level of the cast, and "draws" are all numbers of SpellCast, also those that are not for the level.
static void WildCasts(Section& s)
{
	SpellFile grows = Growing(1);
	grows.own = { { 12, 1, 1, 0 } };
	const Files files { { "grows.spl", Bytes(grows) }, { "lvlmodwm.2da", Table("0\n 1 2 3 4\n1 0 -1 1 2\n2 -2 1 0 3\n3 -3 4 -1 0\n4 1 0 0 -4\n5 -5 1 0 2\n") } };
	for (const char* game : { "bg2", "iwd2" }) {
		InGame(game, files, [&](Map* map) {
			Actor* who = Member(map);
			NoLevels(who);
			who->SetSpellResRef(ResRef("GROWS"));
			const auto cast = [&](int given) {
				std::string level;
				appliedEffects = [&](const Actor*, const EffectQueue& queue) {
					auto iter = queue.GetFirstEffect();
					while (const Effect* fx = queue.GetNextEffect(iter)) {
						if (fx->Opcode == 12) level = fmt::format("{}", int32_t(fx->CasterLevel));
					}
				};
				Draws();
				const int ticks = (who->*Get(SpellCastOf()))(false, who, given);
				appliedEffects = nullptr;
				return fmt::format("{} level {} draws {}", ticks, level, Draws());
			};
			int seed = 0;
			for (int level = 1; level <= 5; ++level) {
				Put(who, { { IE_CLASS, 1 }, { IE_KIT, WILD_MAGE }, { IE_MC_FLAGS, 0 }, { IE_VISUALRANGE, 200 }, { IE_LEVEL, level }, { IE_LEVELMAGE, level }, { IE_CLASSLEVELSUM, level } });
				for (int i = 0; i < 4; ++i) {
					who->WMLevelMod = 0;
					for (const char* when : { "distance", "again" }) {
						Seed(++seed);
						Draws();
						const unsigned int distance = SpellOf("GROWS").GetCastingDistance(who);
						s.Line("{} {} {} = {} modifier {} draws {}", game, level, when, distance, who->WMLevelMod, Draws());
					}
					who->WMLevelMod = 0;
					Seed(++seed);
					s.Line("{} {} own level = {}", game, level, cast(0));
					Seed(++seed);
					s.Line("{} {} level 9 = {}", game, level, cast(9));
				}
			}
			Events();
		});
	}
}

// What the other sections have only with one value: numbers of projectiles, base stats that are not the modified ones, bits of the byte for hostile abilities, directions of a caster,
// spldurat.2da in a game that does not use it, and levels below 0.
static void OtherCasts(Section& s)
{
	const std::vector<std::string> named { "WMAGIC1", "WMAGIC2", "WMAGIC3", "WPRAY1", "WPRAY2", "WINNATE", "WSONG", "WPOINT", "KIND1" };
	Files files = BlockFiles();
	files["grows.spl"] = Bytes(Growing(1));
	files["simple.spl"] = Bytes(Growing(1, SF_SIMPLIFIED_DURATION));
	files["none.spl"] = Bytes(SpellFile());
	files["lvlmodwm.2da"] = Table("0\n 1\n5 7\n5 7\n5 7\n5 7\n5 7\n");
	files["spldurat.2da"] = Table("0\n BASE PER_LEVEL SKIP_FX_IDX DELAY MAX\nKIND2 20 1 -1 7 0\nFIELD 20 1 -1 0 0\n");
	// an effect whose field IsVariable is 9 in the file, for a row that has no delay
	SpellFile field;
	field.abilities = { { 0, 1, 30, 0, 1, 0, { { 15, 2, 0, 100 } } } };
	std::string bytes = Bytes(field);
	bytes.replace(0x72 + 40 + 44, 2, Number(9, 2));
	files["field.spl"] = bytes;
	for (int bits = 0; bits < 8; ++bits) {
		SpellFile attack;
		attack.abilities = { { bits, 1, 30, 0, 1, 0, { { 12, 2, 1, 0 } } } };
		files[fmt::format("attack{}.spl", bits)] = Bytes(attack);
	}
	for (const char* game : { "bg1", "bg2", "how", "iwd2", "pst" }) {
		InGame(game, files, [&](Map* map) {
			Actor* who = Member(map);
			NoLevels(who);
			for (const std::string& name : named) {
				std::string text;
				for (const auto& header : SpellOf(name).ext_headers) text += fmt::format(" {}", header.ProjectileAnimation);
				s.Line("{} projectiles {} ={}", game, name, text);
			}

			const StatValues mage { { IE_CLASS, 1 }, { IE_KIT, 0 }, { IE_MC_FLAGS, 0 }, { IE_VISUALRANGE, 200 }, { IE_LEVEL, 5 }, { IE_LEVELMAGE, 5 }, { IE_CLASSLEVELSUM, 5 } };
			// the first number is the base stat, the second the modified one
			const auto with = [&](const char* text, int stat, int base, int modified) {
				Put(who, mage);
				who->BaseStats[stat] = base;
				who->Modified[stat] = modified;
				who->WMLevelMod = 0;
				const int wizard = int32_t(who->GetCasterLevel(IE_SPL_WIZARD));
				const int priest = int32_t(who->GetCasterLevel(IE_SPL_PRIEST));
				who->WMLevelMod = 0;
				s.Line("{} {} {} {} = levels {} {} distance {}", game, text, base, modified, wizard, priest, SpellOf("GROWS").GetCastingDistance(who));
				Put(who, { { stat, 0 } });
			};
			with("mage bonus", IE_CASTINGLEVELBONUSMAGE, 1, 2);
			with("cleric bonus", IE_CASTINGLEVELBONUSCLERIC, 3, 4);
			with("kit", IE_KIT, WILD_MAGE, 0);
			with("kit", IE_KIT, 0, WILD_MAGE);
			with("sight", IE_VISUALRANGE, 10, 20);

			for (int bits = 0; bits < 8; ++bits) {
				Spell spell = SpellOf(fmt::format("ATTACK{}", bits));
				const EffectQueue queue = spell.GetEffectBlock(who, who->Pos, 0, 1, 0);
				auto iter = queue.GetFirstEffect();
				s.Line("{} hostile {} = flags {:x}", game, bits, queue.GetNextEffect(iter)->SourceFlags);
			}

			for (const int orientation : { 0, 3, 8, 15 }) {
				who->*Get(OrientationOf()) = orient_t(orientation);
				lastSound = AudioPlaybackConfig();
				EffectQueue queue;
				queue.SetOwner(who);
				Spell spell = SpellOf("KIND1");
				spell.CastingSound = 5;
				spell.AddCastingGlow(&queue, 60, SEX_MALE);
				std::string text;
				for (int i = 0; i < MAX_ORIENT; ++i) {
					const auto other = core->GetAudioSettings().ConfigPresetDirectional(SFXChannel::Casting, who->Pos, orient_t(i));
					if (lastSound.direction == other.direction) text += fmt::format(" {}", i);
				}
				s.Line("{} direction {} ={}", game, orientation, text);
			}
			who->*Get(OrientationOf()) = orient_t(0);

			for (const char* name : { "KIND2", "FIELD" }) {
				Spell spell = SpellOf(name);
				s.Line("{} {} = {}", game, name, BlockLine(spell, who, 0, 1, 0));
			}

			for (const int level : { -1, 0, 1 }) s.Line("{} NONE {} index {}", game, level, SpellOf("NONE").GetHeaderIndexFromLevel(level));
			Put(who, { { IE_MENTALSPEED, 0 } });
			who->SetSpellResRef(ResRef("SIMPLE"));
			for (const int level : { -5, -1 }) s.Line("{} SIMPLE {} = {}", game, level, (who->*Get(SpellCastOf()))(false, who, level));
			Events();
		});
	}
}

// ---- the calls ----

static void SpellVectors(VectorFile& file)
{
	const std::vector<std::pair<const char*, void (*)(Section&)>> sections {
		{ "blocks of effects", Blocks },
		{ "opcodes of spells", Opcodes },
		{ "distances of spells", Distances },
		{ "levels of casters", CasterLevelLines },
		{ "levels of wild mages", WildMages },
		{ "levels with a boon", Boons },
		{ "times of casts", CastingTimes },
		{ "glows of casts", Glows },
		{ "special spells", SpecialSpells },
		{ "books of spells", BooksOfSpells },
		{ "unusual files of spells", UnusualFiles },
		{ "casts of wild mages", WildCasts },
		{ "other casts", OtherCasts },
	};
	for (const auto& section : sections) {
		Guarded(file, section.first, [&] {
			Section s(file, section.first, Section::ALL);
			section.second(s);
		});
	}
}

static void KnownSpells(VectorFile& file)
{
	// A spell of the first school with a focus of 1 (2 more for the saving throw) and durations of 200 percent, whose block is asked for three times, as CreateProjectile does it for a cast that gives several projectiles.
	// "number of the question = duration, saving throw bonus" of the second effect, which goes to the caster, and of the third
	Guarded(file, "known spell blocks", [&] {
		Section s(file, "a block of effects that is asked for again (D950)", Section::ALL);
		SpellFile file1 = BlockSpell(IE_SPL_WIZARD, 0, 1);
		InGame("bg2", { { "again.spl", Bytes(file1) }, { "splfocus.2da", Table("0\n STAT SLOT1 SLOT2\nNONE 0 2 4\nONE 100 2 4\n") } }, [&](Map* map) {
			Actor* who = Member(map);
			who->Modified[IE_SPELLDURATIONMODMAGE] = 200;
			who->Modified[100] = 1;
			Spell spell = SpellOf("AGAIN");
			for (int i = 1; i <= 3; ++i) {
				spell.GetEffectBlock(who, who->Pos, 0, 1);
				const auto& effects = spell.ext_headers[0].features;
				s.Line("{} = {} {} and {} {}", i, effects[1].Duration, effects[1].SavingThrowBonus, effects[2].Duration, effects[2].SavingThrowBonus);
			}
		});
	});

	// A wild mage of bg2 with the level 1 and this modifier, and a member who casts a spell without abilities
	Guarded(file, "known spell levels", [&] {
		Section s(file, "a cast without an ability for the level (D951)", Section::ALL);
		for (const int modifier : { 0, -1, -2 }) {
			InGame("bg2", { { "grows.spl", Bytes(Growing(1)) }, { "lvlmodwm.2da", Table(fmt::format("0\n 1\n1 {}\n2 {}\n", modifier, modifier)) } }, [&](Map* map) {
				Actor* who = Member(map, { { IE_CLASS, 1 }, { IE_LEVEL, 1 }, { IE_KIT, WILD_MAGE } });
				who->SetSpellResRef(ResRef("GROWS"));
				s.Line("modifier {} {}", modifier, CrashOrNot([&] { who->CastSpell(who, false, false, true, 0); }));
			});
		}
		InGame("bg2", { { "none.spl", Bytes(SpellFile()) } }, [&](Map* map) {
			Actor* who = Member(map);
			who->SetSpellResRef(ResRef("NONE"));
			s.Line("no abilities {}", CrashOrNot([&] { who->CastSpell(who, false, false, true, 1); }));
			Spell spell = SpellOf("NONE");
			s.Line("block of the first ability {}", CrashOrNot([&] { spell.GetEffectBlock(who, who->Pos, 0, 1); }));
		});
		// the level need not be below 1, nor the caster a wild mage
		InGame("bg2", { { "grows.spl", Bytes(Growing(1)) }, { "lvlmodwm.2da", Table("0\n 1\n1 -4\n2 -4\n3 -4\n") } }, [&](Map* map) {
			const auto line = [&](const char* text, const StatValues& stats) {
				Actor* who = Member(map, { { IE_CLASS, 1 }, { IE_LEVEL, 3 } });
				Put(who, stats);
				who->SetSpellResRef(ResRef("GROWS"));
				s.Line("{} {}", text, CrashOrNot([&] { who->CastSpell(who, false, false, true, 0); }));
			};
			line("level 3 and the modifier -4", { { IE_KIT, WILD_MAGE } });
			line("level 3 and the bonus -4", { { IE_CASTINGLEVELBONUSMAGE, -4 } });
			line("level 3 and the bonus -3", { { IE_CASTINGLEVELBONUSMAGE, -3 } });
			s.Line("index for the level -1 = {}", SpellOf("GROWS").GetHeaderIndexFromLevel(-1));
		});
	});

	Guarded(file, "known spell modifiers", [&] {
		Section s(file, "a wild mage without modifiers in lvlmodwm.2da (D952)", Section::ALL);
		for (const char* table : { "0\n 1\n1 2\n", "0\n\n" }) {
			InGame("bg2", { { "lvlmodwm.2da", Table(table) } }, [&](Map* map) {
				Actor* who = Protagon(map, { { IE_CLASS, 1 }, { IE_LEVEL, 1 }, { IE_KIT, WILD_MAGE } });
				s.Line("columns {} {}", table[3] == '1' ? 1 : 0, CrashOrNot([&] { who->GetCasterLevel(IE_SPL_WIZARD); }));
			});
		}
	});

	// A protagon with a class whose number no row of classes.2da has, between those of other classes
	Guarded(file, "known spell classes", [&] {
		Section s(file, "the level of a class without a row in classes.2da (D954)", Section::ALL);
		for (const char* game : { "bg1", "bg2", "how", "pst" }) {
			InGame(game, {}, [&](Map* map) {
				for (int classId = 1; classId < int(levelStats.size()); ++classId) {
					if (!levelStats[classId - 1].empty()) continue;
					s.Line("{} {} {}", game, classId, CrashOrNot([&] { Protagon(map, { { IE_CLASS, classId }, { IE_LEVEL, 7 } })->GetCasterLevel(IE_SPL_WIZARD); }));
				}
			});
		}
	});

	// FindSpellType takes the logarithm of kit / 0x8000 and makes it an int. That is minus infinity for each kit before the first of a cleric.
	Guarded(file, "known spell kits", [&] {
		Section s(file, "the book of a spell for a kit below 0x8000 (D955)", Section::ALL);
		InGame("iwd2", SPELL_LISTS, [&](Map*) {
			for (const unsigned int kit : { 0x0, 0x4000 }) {
				const int column = static_cast<int>(std::log2(kit / 0x8000));
				ieWord level = 2;
				const int type = GetImporter<ActorMgr>(IE_CRE_CLASS_ID)->FindSpellType(ResRef("SPAAA"), level, 2, kit);
				s.Line("{:x} column {} = {} {}", kit, column, type, level);
			}
		});
	});

	// GetEffectBlock compares the kind of the spell with the number of a book (IE_SPELL_TYPE_SONG is 3, IE_SPL_SONG 5).
	// "kind = duration" of the second effect, 100 in the file, for a caster with SpellDurationModifier of 200 percent for songs
	Guarded(file, "known spell songs", [&] {
		Section s(file, "the duration of a psionic spell and of a song with the modifier for songs (D956)", Section::ALL);
		InGame("bg2", BlockFiles(), [&](Map* map) {
			Actor* who = Member(map);
			EffectRef ref { "SpellDurationModifier", -1 };
			who->fxqueue.AddEffect(EffectQueue::CreateEffect(ref, 200, 2, FX_DURATION_INSTANT_PERMANENT));
			for (const int kind : { 3, 5 }) {
				Spell spell = SpellOf(fmt::format("KIND{}", kind));
				spell.GetEffectBlock(who, who->Pos, 0, 1);
				s.Line("{} = {}", kind, spell.ext_headers[0].features[1].Duration);
			}
		});
	});

	// AddSpellFocusBonus takes any stat of splfocus.2da as the place in the list of all stats
	Guarded(file, "known spell focus", [&] {
		Section s(file, "a stat of splfocus.2da behind the last one (D957)", Section::ALL);
		InGame("bg2", {}, [&](Map* map) {
			const size_t count = Member(map)->Modified.size();
			for (const char* stat : { "255", "256", "300" }) s.Line("{} = place {} of {}", stat, core->TranslateStat(stat), count);
		});
	});

	// SPGONE is in listdomn.2da only
	Guarded(file, "known spell lists", [&] {
		Section s(file, "a spell of a domain that is not in listspll.2da (D953)", Section::ALL);
		for (const char* name : { "SPAAA", "SPGONE" }) {
			Files files = SPELL_LISTS;
			files["listdomn.2da"] = Table(fmt::format("0\n A B C D E F G H I NAME\n0 0 3 0 0 0 0 0 0 1 {}\n", name));
			s.Line("{} {}", name, CrashOrNot([&] {
				       StartEngine("iwd2", files);
				       GetImporter<ActorMgr>(IE_CRE_CLASS_ID);
			       }));
		}
		// only the names, so C++ loads nothing: IsDomain then reads the list of the domains for each row of the empty or longer list of the spells
		const std::string names = Table("0\n NAME\n0 SPAAA\n");
		for (const char* list : { "listdomn.2da", "listspll.2da" }) {
			Files files = SPELL_LISTS;
			files["listmage.2da"] = names;
			files["listdomn.2da"] = names;
			files[list] = names;
			InChild([&] {
				StartEngine("iwd2", files);
				const auto importer = GetImporter<ActorMgr>(IE_CRE_CLASS_ID);
				s.Line("{} without levels {}", list, CrashOrNot([&] {
					ieWord level = 0;
					importer->FindSpellType(ResRef("SPAAA"), level, 2, 0x8000);
				}));
				if (list != std::string("listspll.2da")) return;
				ieWord level = 0;
				const int type = importer->FindSpellType(ResRef("SPAAA"), level, 2, 0x8000);
				s.Line("{} without levels = {} {}", list, type, level);
			});
		}
	});
}

#endif
