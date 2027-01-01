// SPDX-FileCopyrightText: 2026 Contributors to the GemRB project <https://gemrb.org>
//
// SPDX-License-Identifier: GPL-2.0-or-later

// The vectors for the names of the opcodes (T726), lists of effects (T727 to T729) and lists of texts (T730), resistances (T731 to T734), the queue (T735 to T738), what the world calls (T739 to T743), and T625 for D1004 to D1015, D1017, D1019, D1145 to D1147 and D1149. WorldVectors.h includes this file behind WorldVectorsTick.h.

#ifndef WORLD_VECTORS_EFFECTS_H
#define WORLD_VECTORS_EFFECTS_H

#include "SrcMgr.h"

// Like OPEN, for a member whose type is private.
struct TextsOf {
	friend auto Get(TextsOf);
};
template<typename TAG, typename T, T MEMBER>
struct OpenedPrivate {
	friend auto Get(TAG) { return MEMBER; }
};
template struct OpenedPrivate<TextsOf, decltype(&SrcVector::strings), &SrcVector::strings>;

// The time in all sections of this file
static constexpr ieDword EFFECT_TIME = 1000;

// The world of a game with its own opcodes: the first engine of the process, the demo, may have filled the list.
static Map* EffectWorld(const std::string& game, uint64_t seed, const Files& files = {})
{
	Map* map = GameWorld(game, seed, files);
	Globals::Get().Init(true);
	core->GetGame()->GameTime = EFFECT_TIME;
	return map;
}

// Each number below 512: number, name in small letters without signs ("-" for none), flags, text.
static void OpcodeNames(VectorFile& file, const std::string& game)
{
	EffectWorld(game, 1);
	Section s(file, "effect names in " + game);
	const auto& opcodes = Globals::Get().Opcodes;
	for (size_t i = 0; i < opcodes.size(); ++i) {
		std::string name;
		for (const char* c = opcodes[i].Name; c && *c; ++c) {
			if (isalnum(uint8_t(*c))) name += char(::tolower(uint8_t(*c)));
		}
		s.Line("{} {} {} {}", i, name.empty() ? "-" : name, opcodes[i].Flags, ieDword(opcodes[i].Strref));
	}
}

// RandomEffects, then for each effect: duration 998..1004, first parameter 0..3 (0 adds 100), second parameter 0..3 (2 adds 3, 3 adds 6), school 0..3,
// secondary type 0..3, level of the caster 8..12. If none has ended, the timing 11 becomes 1.
static EffectQueue DatedEffects(Inputs& in, bool hasEnded)
{
	EffectQueue queue = RandomEffects(in);
	auto iter = queue.GetFirstEffect();
	while (Effect* fx = queue.GetNextEffect(iter)) {
		fx->Duration = EFFECT_TIME + ieDword(in.pick(-2, 4));
		if (in.pick(0, 3) == 0) fx->Parameter1 += 100;
		const int shift = in.pick(0, 3);
		if (shift > 1) fx->Parameter2 += 3 * ieDword(shift - 1);
		fx->PrimaryType = in.pick(0, 3);
		fx->SecondaryType = in.pick(0, 3);
		fx->CasterLevel = in.pick(8, 12);
		if (!hasEnded && fx->TimingMode == FX_DURATION_JUST_EXPIRED) fx->TimingMode = FX_DURATION_INSTANT_PERMANENT;
	}
	return queue;
}

static const Effect* EffectAt(const EffectQueue& queue, int place)
{
	auto iter = queue.GetFirstEffect();
	const Effect* fx = nullptr;
	for (int i = 0; i <= place; ++i) fx = queue.GetNextEffect(iter);
	return fx;
}

static std::string TimingsOf(const EffectQueue& queue)
{
	std::string text;
	auto iter = queue.GetFirstEffect();
	while (const Effect* fx = queue.GetNextEffect(iter)) text += fmt::format("{}{}", text.empty() ? "" : ",", fx->TimingMode);
	return text.empty() ? "-" : text;
}

// Inputs 7271, 500 times: DatedEffects, then opcode 0..3 (0 is any), parameter 1 -2..3 (-1 is any), parameter 2 -1..2 (-1 is any), resource and source 0..2 of
// effectNames ("" is any), opcode for the rest 1..3, place 0..8, current value -3..3, time ahead 0..4 of 0, 1, 3, 0xfffffc18 and 0xffffffff, x and y 1..99.
// First "number count order": the order is that of the effect at the place, or of none.
// Then 6 lines, each for a fresh copy: "number change" and "timing:parameter 1:parameter 3:place:source" of each effect. The changes: remove by parameter 2 and
// resource, remove those that lower the current value, remove what ends by then, remove what is not permanent; move the first effect to x,y, set all sources to x,y.
static void EffectCounts(VectorFile& file)
{
	EffectWorld("bg2", 1);
	Section s(file, "effect counts");
	Inputs in { 7271 };
	for (int n = 0; n < 500; ++n) {
		const EffectQueue queue = DatedEffects(in, true);
		const int any = in.pick(0, 3);
		EffectRef counted { "", any ? any : -1 };
		const ieDword first = in.pick(-2, 3);
		const ieDword second = in.pick(-1, 2);
		const ResRef resource(effectNames[in.pick(0, 2)]);
		const ResRef source(effectNames[in.pick(0, 2)]);
		EffectRef ref { "", in.pick(1, 3) };
		const int place = in.pick(0, 8);
		const ieDword current = in.pick(-3, 3);
		const ieDword ahead = std::vector<ieDword> { 0, 1, 3, 0xfffffc18, 0xffffffff }[in.pick(0, 4)];
		const int x = in.pick(1, 99);
		const int y = in.pick(1, 99);
		s.Line("{} {} {}", n, queue.CountEffects(counted, first, second, resource, source), queue.GetEffectOrder(ref, EffectAt(queue, place)));
		for (int change = 0; change < 6; ++change) {
			EffectQueue copy = queue;
			switch (change) {
				case 0: copy.RemoveAllEffectsWithParamAndResource(ref, second, resource); break;
				case 1: copy.RemoveAllDetrimentalEffects(ref, current); break;
				case 2: copy.RemoveExpiredEffects(ahead); break;
				case 3: copy.RemoveAllNonPermanentEffects(); break;
				case 4: copy.ModifyEffectPoint(ref, x, y); break;
				default: copy.ModifyAllEffectSources(Point(x, y)); break;
			}
			std::string text;
			const EffectQueue& rest = copy;
			auto iter = rest.GetFirstEffect();
			while (const Effect* fx = rest.GetNextEffect(iter)) text += fmt::format(" {}:{}:{}:{}:{}", fx->TimingMode, fx->Parameter1, fx->Parameter3, Str(fx->Pos), Str(fx->Source));
			s.Line("{} {}{}", n, change, text);
		}
	}
}

// Inputs 7281, seed 7281, 500 times: DatedEffects without ended ones on a protagon, level 0..3, flags 0..15, kind 0..3, level of the dispel 5..16, place of the dispeller 0..8.
// "number removed" with the timings after RemoveLevelEffects and its events. "number dispelled" with the timings of the same list after DispelEffects instead, and "draws".
static void EffectLevels(VectorFile& file)
{
	Map* map = EffectWorld("bg2", 1);
	Actor* who = AddCreature(map, "protagon", Point(600, 900));
	core->GetDictionary().Set("EnableRollFeedback", 1);
	Events();
	Seed(7281);
	Section s(file, "effect levels");
	Inputs in { 7281 };
	for (int n = 0; n < 500; ++n) {
		EffectQueue queue = DatedEffects(in, false);
		EffectQueue copy = queue;
		const ieDword level = in.pick(0, 3);
		const ieDword flags = in.pick(0, 15);
		const ieDword kind = in.pick(0, 3);
		const ieDword dispel = in.pick(5, 16);
		const int place = in.pick(0, 8);
		queue.RemoveLevelEffects(level, flags, kind, who);
		s.Line("{} removed {}{}", n, TimingsOf(queue), Events());
		copy.DispelEffects(EffectAt(copy, place), dispel);
		s.Line("{} dispelled {} draws {}", n, TimingsOf(copy), Draws());
	}
}

// All fields that the port has, in the order of its Effect and LiveEffect.
static std::string WholeEffect(const Effect* fx)
{
	if (!fx) return "none";
	return fmt::format("{} {} {} {} {} {} {} {} {}/{} {} {} {} {} {} {} {} {} {} {} {} {} {} {} {} {} {} {} {} {} {} {} {} {} {} {} {} {} {} {}", fx->Opcode, fx->Target, fx->Power, fx->Parameter1, fx->Parameter2, fx->TimingMode,
			   fx->Resistance, fx->Duration, fx->ProbabilityRangeMax, fx->ProbabilityRangeMin, Text(fx->Resource), fx->DiceThrown, fx->DiceSides, fx->SavingThrowType,
			   fx->SavingThrowBonus, fx->IsVariable, fx->IsSaveForHalfDamage, fx->PrimaryType, fx->MinAffectedLevel, fx->MaxAffectedLevel, fx->Parameter3, fx->Parameter4,
			   fx->Parameter5, fx->Parameter6, Text(fx->Resource2), Text(fx->Resource3), Str(fx->Source), Str(fx->Pos), fx->SourceType, Text(fx->SourceRef), fx->SourceFlags, fx->Projectile,
			   fx->InventorySlot, fx->CasterLevel, fx->FirstApply, fx->SecondaryType, fx->CasterID, fx->RandomValue, fx->SpellLevel, fx->SecondaryDelay);
}

// Whether C++ gives the length of a summoned creature right (D1010, D1011).
static bool HasRightLength(const std::string& game, const Effect& fx)
{
	return fx.TimingMode == FX_DURATION_ABSOLUTE && (game != "pst" || fx.SourceFlags & SF_SIMPLIFIED_DURATION);
}

// Inputs 7291, 300 times: opcode 0..3 (0 is 187, Variable:StoreLocalVariable, which PST does not have) or else 1..300, timing 0..14 (13 is 0x1000, 14 is 0x1001), whether it
// ends in the next tick 0..3 (0 does) or else after 1..400 ticks, resources 1 to 3 and source 0..2 of effectNames, simplified duration 0..1, then the other fields of WholeEffect
// but the places 1..999 in its order, opcode and two parameters 1..999 of the new effects. Lines: "number made", with the timing, "number copy", "number unsummon"
// ("known" where C++ is wrong), "number saved 0 or 1".
static void EffectCopies(VectorFile& file, const std::string& game)
{
	EffectWorld(game, 1);
	Section s(file, "effect copies in " + game);
	Inputs in { 7291 };
	for (int n = 0; n < 300; ++n) {
		auto fx = std::make_unique<Effect>();
		fx->Opcode = in.pick(0, 3) ? in.pick(1, 300) : 187;
		const int timing = in.pick(0, 14);
		fx->TimingMode = timing < 13 ? timing : timing == 13 ? FX_DURATION_ABSOLUTE : FX_DURATION_ABSOLUTE + 1;
		fx->Duration = EFFECT_TIME + ieDword(in.pick(0, 3) ? in.pick(1, 400) : 1);
		for (ResRef* name : { &fx->Resource, &fx->Resource2, &fx->Resource3, &fx->SourceRef }) *name = ResRef(effectNames[in.pick(0, 2)]);
		fx->SourceFlags = in.pick(0, 1) ? SF_SIMPLIFIED_DURATION : 0;
		for (ieDword* field : { &fx->Target, &fx->Power, &fx->Parameter1, &fx->Parameter2, &fx->Resistance, &fx->DiceThrown, &fx->DiceSides, &fx->SavingThrowType, &fx->SavingThrowBonus,
					&fx->PrimaryType, &fx->MinAffectedLevel, &fx->MaxAffectedLevel, &fx->Parameter3, &fx->Parameter4, &fx->Parameter5, &fx->Parameter6, &fx->SourceType, &fx->Projectile,
					&fx->CasterLevel, &fx->FirstApply, &fx->SecondaryType, &fx->CasterID, &fx->RandomValue, &fx->SpellLevel, &fx->SecondaryDelay }) {
			*field = ieDword(in.pick(1, 999));
		}
		for (ieWord* field : { &fx->ProbabilityRangeMax, &fx->ProbabilityRangeMin, &fx->IsVariable, &fx->IsSaveForHalfDamage }) *field = ieWord(in.pick(1, 999));
		fx->InventorySlot = in.pick(1, 999);
		fx->Source.x = in.pick(1, 999);
		fx->Source.y = in.pick(1, 999);
		fx->Pos.x = in.pick(1, 999);
		fx->Pos.y = in.pick(1, 999);
		EffectRef ref { "", in.pick(1, 999) };
		const ieDword first = in.pick(1, 999);
		const ieDword second = in.pick(1, 999);
		s.Line("{} made {}", n, WholeEffect(EffectQueue::CreateEffect(ref, first, second, fx->TimingMode).get()));
		s.Line("{} copy {}", n, WholeEffect(EffectQueue::CreateEffectCopy(fx.get(), ref, first, second).get()));
		const bool isKnown = (fx->TimingMode & 0xff) == FX_DURATION_INSTANT_LIMITED && !HasRightLength(game, *fx);
		s.Line("{} unsummon {}", n, isKnown ? "known" : WholeEffect(EffectQueue::CreateUnsummonEffect(fx.get()).get()));
		EffectQueue queue;
		queue.AddEffect(std::move(fx));
		s.Line("{} saved {}", n, queue.GetSavedEffectsCount());
	}
}

// An SRC file: the number of its texts, the text and the weight of each.
static std::string TextFile(const std::vector<std::pair<int, int>>& texts)
{
	std::string bytes = Number(uint32_t(texts.size()));
	for (const auto& one : texts) bytes += Number(uint32_t(one.first)) + Number(uint32_t(one.second));
	return bytes;
}

// "name = text:weight ..." for each file, without what a cut off file does not have, as those texts are whatever was in the memory. Then seed 7301, and "name draws" with 40 texts and
// the draws of those whose weights are all 1.
static void TextLists(VectorFile& file)
{
	const std::string even = TextFile({ { 100, 1 }, { 101, 1 }, { 102, 1 }, { 103, 1 }, { 104, 1 } });
	const std::map<std::string, std::string> files {
		{ "even.src", even }, { "one.src", TextFile({ { 200, 1 } }) }, { "mixed.src", TextFile({ { 300, 3 }, { 301, 0 }, { 302, 7 } }) }, { "same.src", TextFile({ { 400, 5 }, { 401, 5 } }) },
		{ "empty.src", TextFile({}) }, { "cut.src", even.substr(0, 4 + 2 * 8) }, { "cut2.src", even.substr(0, 4 + 2 * 8 + 4) }, { "cut3.src", even.substr(0, 3) },
	};
	StartEngine("pst", files);
	StartWorld(1);
	Section s(file, "lists of texts", Section::ALL);
	for (const auto& entry : files) {
		const std::string name = entry.first.substr(0, entry.first.find('.'));
		const SrcVector list { ResRef(name) };
		const auto& texts = list.*Get(TextsOf());
		const size_t whole = entry.second.size() < 4 ? 0 : (entry.second.size() - 4) / 8;
		std::string line;
		for (size_t i = texts.size() - whole; i < texts.size(); ++i) line += fmt::format(" {}:{}", ieDword(texts[i].ref), texts[i].weight);
		s.Line("{} ={}", name, line);
	}
	Seed(7301);
	for (const char* name : { "even", "one" }) {
		const SrcVector list { ResRef(name) };
		std::string line;
		for (int i = 0; i < 40; ++i) line += fmt::format(" {}", ieDword(list.RandomRef()));
		s.Line("{} draws {}{}", name, Draws(), line);
	}
}

// ---- resistances (T731 to T734) ----

OPEN(SpellStatesOf, &Actor::spellStates, std::vector<ieDword> Actor::*);
OPEN(SpellRows, &GameData::spellProt, std::vector<IWDIDSEntry> GameData::*);

static bool isReached = false;
static int Reached(Scriptable*, Actor*, Effect*)
{
	isReached = true;
	return FX_APPLIED;
}

// EffectWorld where all opcodes only write down that they were reached, without a text. Their flags are the real ones.
static Map* ResistanceWorld(const std::string& game)
{
	Map* map = EffectWorld(game, 1);
	for (auto& opcode : Globals::Get().Opcodes) {
		if (opcode) opcode = EffectDesc(opcode.Name, Reached, opcode.Flags, opcode.opcode);
	}
	core->GetDictionary().Set("EnableRollFeedback", 1);
	return map;
}

// The number of an opcode in this game, or -1. ResolveEffect would give that of the demo for a name that the game does not have.
static int OpcodeNumber(const std::string& name)
{
	const auto& opcodes = Globals::Get().Opcodes;
	for (size_t i = 0; i < opcodes.size(); ++i) {
		if (opcodes[i].Name && stricmp(opcodes[i].Name, name.c_str()) == 0) return int(i);
	}
	return -1;
}

// The first application: "goes on", or what CheckResistances says.
static std::string Resistance(Scriptable* owner, Actor* target, Effect& fx)
{
	EffectQueue queue;
	queue.SetOwner(owner);
	isReached = false;
	const int result = queue.ApplyEffect(target, &fx, 1);
	// what waits for its time is not expired
	if (isReached || fx.TimingMode != FX_DURATION_JUST_EXPIRED) return "goes on";
	if (result != FX_ABORT && result != FX_NOT_APPLIED) Fail(__LINE__);
	return result == FX_ABORT ? "aborted" : "not applied";
}

static void AddNamed(Actor* who, const char* name, ieDword first, ieDword second, ieDword third, bool hasEnded)
{
	const int number = OpcodeNumber(name);
	if (number < 0) return;
	EffectRef ref { "", number };
	auto fx = EffectQueue::CreateEffect(ref, first, second, hasEnded ? FX_DURATION_JUST_EXPIRED : FX_DURATION_INSTANT_PERMANENT);
	if (!fx) Fail(__LINE__);
	fx->Parameter3 = third;
	who->fxqueue.AddEffect(std::move(fx));
}

static ieDword PickOf(Inputs& in, const std::vector<int64_t>& values)
{
	return ieDword(values[in.pick(0, int(values.size()) - 1)]);
}

// Inputs 7311, seed 7311, 300 times: opcode 0..6 of "opcodes", target 0..7 (0 is nobody), kind of target 0..2, level 1..12, for the lowest and for the highest level 0..1
// (1 has a limit) and -1..12, random value 0..99, chance 0..5 (0 is the stat of the owner), then for the chance from and to 0..99 each: the chances 1 and 2 have the
// random value there. Owner 0..3 (0 is a door, 1 nobody), its strength 0..100, dice 0..4, sides 0..8, is_variable 0..2, level of the caster 0..12, parameter 1 -5..10, parameter 2 0..4,
// half 0..1, resource 0..3 of "resources". "number answer parameter1 dice half from-to draws".
static void EffectChances(VectorFile& file, const std::string& game)
{
	Map* map = ResistanceWorld(game);
	Actor* who = AddCreature(map, "protagon", Point(600, 900));
	Actor* other = AddCreature(map, "protagon", Point(640, 900));
	Events();
	Section s(file, "effect chances and dice in " + game);
	const char* const opcodes[] = { "Damage", "CurrentHPModifier", "MaximumHPModifier", "StrengthModifier", "LuckModifier", "PlaySound", "State:Charmed" };
	const char* const resources[] = { "", "SPWI101", "NEGATIVE", "negx" };
	Seed(7311);
	Inputs in { 7311 };
	for (int n = 0; n < 300; ++n) {
		Effect fx;
		fx.Opcode = OpcodeNumber(opcodes[in.pick(0, 6)]);
		fx.TimingMode = FX_DURATION_INSTANT_PERMANENT;
		Actor* target = in.pick(0, 7) ? who : nullptr;
		fx.Target = in.pick(0, 2);
		const int level = in.pick(1, 12);
		Put(who, { { IE_LEVEL, level }, { IE_LEVEL2, 0 }, { IE_LEVEL3, 0 }, { IE_CLASSLEVELSUM, level } });
		for (ieDword* limit : { &fx.MinAffectedLevel, &fx.MaxAffectedLevel }) {
			const bool isLimited = in.pick(0, 1);
			const int value = in.pick(-1, 12);
			*limit = isLimited ? value : 0;
		}
		fx.RandomValue = in.pick(0, 99);
		const int chance = in.pick(0, 5);
		fx.ProbabilityRangeMin = in.pick(0, 99);
		fx.ProbabilityRangeMax = in.pick(0, 99);
		if (chance == 0) {
			fx.ProbabilityRangeMin = 100;
			fx.ProbabilityRangeMax = IE_STR;
		} else if (chance == 1) {
			fx.ProbabilityRangeMin = fx.RandomValue;
			fx.ProbabilityRangeMax = 100;
		} else if (chance == 2) {
			fx.ProbabilityRangeMin = 0;
			fx.ProbabilityRangeMax = fx.RandomValue;
		} else if (chance > 3) {
			fx.ProbabilityRangeMin = 0;
			fx.ProbabilityRangeMax = 100;
		}
		const int owned = in.pick(0, 3);
		Scriptable* owner = owned == 0 ? static_cast<Scriptable*>(map->TMap->GetDoor(size_t(0))) : owned == 1 ? nullptr : other;
		Put(other, { { IE_STR, in.pick(0, 100) } });
		fx.DiceThrown = in.pick(0, 4);
		fx.DiceSides = in.pick(0, 8);
		fx.IsVariable = in.pick(0, 2);
		fx.CasterLevel = in.pick(0, 12);
		fx.Parameter1 = in.pick(-5, 10);
		fx.Parameter2 = in.pick(0, 4);
		fx.IsSaveForHalfDamage = in.pick(0, 1);
		fx.Resource = ResRef(resources[in.pick(0, 3)]);
		const std::string answer = Resistance(owner, target, fx);
		s.Line("{} {} {} {} {} {}-{} draws {}{}", n, answer, int32_t(fx.Parameter1), fx.DiceThrown, fx.IsSaveForHalfDamage, fx.ProbabilityRangeMin, fx.ProbabilityRangeMax, Draws(), Events());
	}
}

// Inputs 7321, seed 7321, 400 times: opcode 0..3 of "opcodes" (Sequencer:Activate is StrengthModifier where the game does not have it), for Protection:Opcode and then
// for Protection:Opcode2 0..5 (1 is about this opcode, 2 about the next one, 3 has ended, others are none), SS_ANTIMAGIC 0..7 (0 has it), STATE_ANTIMAGIC 0..5 (0 has it) and the same
// before the refresh 0..7 (0 has it, 1 does not, others are no refresh), magic resistance 0..3 (0 is -5) and 0..40 in IWD2, else 0..120, caster 0..3 (0 is the target, 1 nobody), timing 0..10,
// resistance 0..1 (1 is 1) and 0..4, level of the caster 0..15, random value 0..99, feat of the caster 0..2. "number answer draws".
static void EffectResistance(VectorFile& file, const std::string& game)
{
	Map* map = ResistanceWorld(game);
	Actor* who = AddCreature(map, "protagon", Point(600, 900));
	Actor* caster = AddCreature(map, "protagon", Point(640, 900));
	Events();
	Section s(file, "effect resistance in " + game);
	const char* const opcodes[] = { "Damage", "StrengthModifier", "Sequencer:Activate", "LuckModifier" };
	Seed(7321);
	Inputs in { 7321 };
	for (int n = 0; n < 400; ++n) {
		Effect fx;
		const int number = OpcodeNumber(opcodes[in.pick(0, 3)]);
		fx.Opcode = number < 0 ? OpcodeNumber("StrengthModifier") : number;
		fx.ProbabilityRangeMax = 100;
		who->fxqueue = EffectQueue();
		who->fxqueue.SetOwner(who);
		for (const char* name : { "Protection:Opcode", "Protection:Opcode2" }) {
			const int kind = in.pick(0, 5);
			if (kind > 0 && kind < 4) AddNamed(who, name, 0, fx.Opcode + (kind == 2), 0, kind == 3);
		}
		auto& states = who->*Get(SpellStatesOf());
		std::fill(states.begin(), states.end(), 0);
		if (in.pick(0, 7) == 0) who->SetSpellState(SS_ANTIMAGIC);
		Put(who, { { IE_STATE_ID, in.pick(0, 5) == 0 ? STATE_ANTIMAGIC : 0 } });
		Actor::stats_t previous = who->Modified;
		const int before = in.pick(0, 7);
		if (before < 2) {
			previous[IE_STATE_ID] = before == 0 ? STATE_ANTIMAGIC : 0;
			who->PrevStats = &previous[0];
		}
		const bool isNegative = in.pick(0, 3) == 0;
		const int resistance = in.pick(0, game == "iwd2" ? 40 : 120);
		Put(who, { { IE_RESISTMAGIC, isNegative ? -5 : resistance } });
		const int by = in.pick(0, 3);
		fx.CasterID = by == 0 ? who->GetGlobalID() : by == 1 ? 0 : caster->GetGlobalID();
		fx.TimingMode = in.pick(0, 10);
		const bool canResist = in.pick(0, 1);
		const int kind = in.pick(0, 4);
		fx.Resistance = canResist ? FX_CAN_RESIST_CAN_DISPEL : kind;
		fx.CasterLevel = in.pick(0, 15);
		fx.RandomValue = in.pick(0, 99);
		const int feat = in.pick(0, 2);
		Put(caster, { { IE_FEATS1 + (int(Feat::SpellPenetration) >> 5), feat ? 1 << (int(Feat::SpellPenetration) & 31) : 0 }, { IE_FEAT_SPELL_PENETRATION, feat } });
		const std::string answer = Resistance(caster, who, fx);
		who->PrevStats = nullptr;
		s.Line("{} {} draws {}{}", n, answer, Draws(), Events());
	}
}

// Inputs 7331, 500 times. The target: rolls 1..20 five times, saving throws -2..12 in IWD2, else 0..20, five times, luck -2..2, class 0..5 of "classes", kit 0..9 (0 is none,
// 1 the plain one, then the bits 6 to 13), level and second level 0..12, race 0..3 (1..4), levels of a thief 0..3, monk 0..3 (less 2), feat for improved evasion 0..1. The caster 0..3 (0 is the target, 1 nobody): class and kit in
// the same way, level 0..3. The effect: opcode 0..2 (0 is StrengthModifier, else Damage), school 0..9, saving throws 0..2 (0 is one of 0..4, 1 is 0..31, 2 is none, 0..31 is drawn), more bits 0..7 (0 has them),
// bonus -6..6, parameter 1 0..31, kinds of damage 0..15, way 0..4, is_variable 0..3 (times 0x100), half 0..1, resource 0..1, source 0..2 of "sources", its type 0..2, level of the spell 0..9.
// Then SpellResistance and SpellFocus of the caster, both 0..3 (1 for the school, 2 for the next one, 3 has ended) and -4..4, and ACVsCreatureType 0..1, race 0..3 and bonus 0..3.
// "number answer parameter1 used".
static void EffectSaves(VectorFile& file, const std::string& game)
{
	Map* map = ResistanceWorld(game);
	Actor* who = AddCreature(map, "protagon", Point(600, 900));
	Actor* caster = AddCreature(map, "protagon", Point(640, 900));
	Put(who, { { IE_EA, EA_PC } });
	Events();
	Section s(file, "effect saves in " + game);
	const bool third = game == "iwd2";
	// mage, fighter, cleric, thief, druid, fighter/druid
	const std::vector<int64_t> classes { 1, 2, 3, 4, 11, 16 };
	const char* const sources[] = { "", "wmagic1", "winnate" };
	const auto kitOf = [](int kit) { return kit == 0 ? 0 : kit == 1 ? KIT_BASECLASS : 1 << (kit + 4); };
	Inputs in { 7331 };
	for (int n = 0; n < 500; ++n) {
		for (auto& roll : (who->*Get(SavesOf())).savingThrow) roll = ieByte(in.pick(1, 20));
		who->SetInternalFlag(IF_USEDSAVE, BitOp::NAND);
		for (const int stat : { IE_SAVEVSSPELL, IE_SAVEVSBREATH, IE_SAVEVSDEATH, IE_SAVEVSWANDS, IE_SAVEVSPOLY }) Put(who, { { stat, third ? in.pick(-2, 12) : in.pick(0, 20) } });
		Put(who, { { IE_LUCK, in.pick(-2, 2) } });
		if (third) {
			in.pick(0, 5);
		} else {
			Put(who, { { IE_CLASS, PickOf(in, classes) } });
		}
		Put(who, { { IE_KIT, kitOf(in.pick(0, 9)) } });
		const int level = in.pick(0, 12);
		const int second = in.pick(0, 12);
		if (third) {
			Put(who, { { IE_LEVELMAGE, level }, { IE_LEVELDRUID, second } });
		} else {
			Put(who, { { IE_LEVEL, level }, { IE_LEVEL2, second } });
		}
		Put(who, { { IE_RACE, in.pick(1, 4) } });
		const int thief = in.pick(0, 3);
		const int monk = std::max(0, in.pick(0, 3) - 2);
		const bool evades = in.pick(0, 1);
		if (third) Put(who, { { IE_LEVELTHIEF, thief }, { IE_LEVELMONK, monk }, { IE_FEATS1, evades ? int64_t(1) << int(Feat::ImprovedEvasion) : 0 } });

		Effect fx;
		const int by = in.pick(0, 3);
		fx.CasterID = by == 0 ? who->GetGlobalID() : by == 1 ? 0 : caster->GetGlobalID();
		const ieDword casterClass = PickOf(in, classes);
		const int casterKit = in.pick(0, 9);
		const int casterLevel = in.pick(0, 3);
		if (!third) Put(caster, { { IE_CLASS, casterClass }, { IE_LEVEL, casterLevel }, { IE_LEVEL2, casterLevel } });
		Put(caster, { { IE_KIT, kitOf(casterKit) } });
		if (third) Put(caster, { { IE_LEVELMAGE, casterLevel } });

		fx.Opcode = OpcodeNumber(in.pick(0, 2) ? "Damage" : "StrengthModifier");
		fx.TimingMode = FX_DURATION_INSTANT_PERMANENT;
		fx.ProbabilityRangeMax = 100;
		fx.Resistance = FX_NO_RESIST_CAN_DISPEL;
		fx.PrimaryType = in.pick(0, 9);
		const int saves = in.pick(0, 2);
		const int kinds = in.pick(0, 31);
		fx.SavingThrowType = saves == 0 ? 1 << (kinds % 5) : saves == 1 ? kinds : 0;
		if (in.pick(0, 7) == 0) fx.SavingThrowType |= 0x460;
		fx.SavingThrowBonus = in.pick(-6, 6);
		fx.Parameter1 = in.pick(0, 31);
		const int damage = in.pick(0, 15);
		fx.Parameter2 = (damage << 16) | in.pick(0, 4);
		fx.IsVariable = in.pick(0, 3) << 8;
		fx.IsSaveForHalfDamage = in.pick(0, 1);
		if (in.pick(0, 1)) fx.Resource = ResRef("SPWI101");
		fx.SourceRef = ResRef(sources[in.pick(0, 2)]);
		fx.SourceType = in.pick(0, 2);
		fx.SpellLevel = in.pick(0, 9);

		for (Actor* one : { who, caster }) {
			one->fxqueue = EffectQueue();
			one->fxqueue.SetOwner(one);
			const int kind = in.pick(0, 3);
			const int bonus = in.pick(-4, 4);
			if (kind) AddNamed(one, one == who ? "SpellResistance" : "SpellFocus", bonus, fx.PrimaryType + (kind == 2), 0, kind == 3);
		}
		const bool isAgainst = in.pick(0, 1);
		const int race = in.pick(0, 3);
		const int bonus = in.pick(0, 3);
		if (isAgainst) AddNamed(who, "ACVsCreatureType", race, 4, bonus, false);

		const std::string answer = Resistance(caster, who, fx);
		s.Line("{} {} {} {}{}", n, answer, int32_t(fx.Parameter1), int((who->GetInternalFlag() & IF_USEDSAVE) != 0), Events());
	}
}

// Rows behind those of the table, for relations that it does not have: STATE_ID of the target against the given value, by each relation 0..13 (12 and 13 do not exist).
static constexpr int MORE_ROWS = 14;

// Inputs 7341, 60 times: for the stats of "values" one of them, then five abilities 1..25, hit points 1..20, subrace 0..2, spell states 0..1 each of "states", levels of a thief 5..9 and of a monk
// 0..1, rolls 1..20 and saving throws 0..20 five times, size of the circle 1..5. The owner 0..3 (0 is nobody, 1 the target, 2 a door), its allegiance and alignment as above. Three others: whether each is summoned, whether it is
// dead, both 0..1. Time 0..215999, kind of the area 0..127, chapter 0..5, value 0..1 (1 is 0..8, 0 is one of "given"). "number" and a digit for each row, with "x" for the evasion of IWD2 (D1014), events.
static void EffectTargets(VectorFile& file, const std::string& game)
{
	Map* map = ResistanceWorld(game);
	Actor* who = AddCreature(map, "protagon", Point(600, 900));
	Actor* other = AddCreature(map, "protagon", Point(640, 900));
	std::vector<Actor*> crowd;
	for (int i = 0; i < 3; ++i) crowd.push_back(AddCreature(map, "protagon", Point(700 + 40 * i, 900)));
	Events();
	gamedata->GetSpellProt(0);
	auto& rows = (*gamedata).*Get(SpellRows());
	const size_t evasion = std::find_if(rows.begin(), rows.end(), [](const IWDIDSEntry& row) { return row.stat == STI_EVASION; }) - rows.begin();
	for (int i = 0; i < MORE_ROWS; ++i) {
		IWDIDSEntry row;
		row.stat = IE_STATE_ID;
		row.value = 0xffffffff;
		row.relation = DiffMode(i);
		rows.push_back(row);
	}
	Section s(file, "effect targets in " + game, Section::ALL);
	const std::vector<int64_t> sides { EA_PC, 5, EA_GOODCUTOFF, 31, EA_NEUTRAL, 199, EA_EVILCUTOFF, EA_ENEMY };
	const std::vector<int64_t> alignments { 0, 0x11, 0x12, 0x13, 0x21, 0x22, 0x23, 0x31, 0x32, 0x33 };
	const std::vector<std::pair<int, std::vector<int64_t>>> values {
		{ IE_EA, sides },
		{ IE_GENERAL, { 1, 2, 3, 4 } },
		{ IE_RACE, { 1, 2, 3, 4, 101, 150, 152, 156, 159, 160, 161, 164, 166, 179, 184, 190, 215 } },
		{ IE_CLASS, { 2, 4, 4, 5, 6, 7, 9, 15 } },
		{ IE_SPECIFIC, { 0, 1, 150 } },
		{ IE_SEX, { 1, 2, 6 } },
		{ IE_ALIGNMENT, alignments },
		{ IE_STATE_ID, { 0, 4, 5, 16, 0x1000, 0x40000, 0x400000, 0x441014 } },
		{ IE_EXTSTATE_ID, { 0, 0x20000 } },
		{ IE_ANIMATION_ID, { 0x6100, 0xf40b, 0xf41b, 0xe238, 0xe298, 0xe252 } },
		{ IE_RESISTFIRE, { 0, 99, 100, 127 } },
		{ IE_RESISTCOLD, { 0, 99, 100, 127 } },
		{ IE_RESISTACID, { 0, 99, 100, 127 } },
		{ IE_RESISTELECTRICITY, { 0, 99, 100, 127 } },
		{ IE_RESISTPOISON, { 0, 99, 100, 127 } },
		{ IE_MAGICDAMAGERESISTANCE, { 0, 99, 100, 127 } },
		{ IE_KIT, { 0, 2, 0x4000, 7 } },
	};
	Inputs in { 7341 };
	for (int n = 0; n < 60; ++n) {
		for (const auto& stat : values) Put(who, { { stat.first, PickOf(in, stat.second) } });
		for (const int stat : { IE_STR, IE_DEX, IE_CON, IE_INT, IE_WIS, IE_CHR }) Put(who, { { stat, in.pick(1, 25) } });
		Put(who, { { IE_HITPOINTS, in.pick(1, 20) }, { IE_SUBRACE, in.pick(0, 2) } });
		auto& states = who->*Get(SpellStatesOf());
		std::fill(states.begin(), states.end(), 0);
		for (const int state : { 1, 5, 38, 46, 47, 101, 102, 116 }) {
			if (in.pick(0, 1)) who->SetSpellState(state);
		}
		const int thief = in.pick(5, 9);
		const int monk = in.pick(0, 1);
		if (game == "iwd2") {
			Put(who, { { IE_LEVELTHIEF, thief }, { IE_LEVELMONK, monk } });
		} else {
			Put(who, { { IE_LEVEL, thief }, { IE_LEVEL2, thief } });
		}
		for (auto& roll : (who->*Get(SavesOf())).savingThrow) roll = ieByte(in.pick(1, 20));
		for (const int stat : { IE_SAVEVSSPELL, IE_SAVEVSBREATH, IE_SAVEVSDEATH, IE_SAVEVSWANDS, IE_SAVEVSPOLY }) Put(who, { { stat, in.pick(0, 20) } });
		const_cast<AvatarStruct&>(CharAnimations::GetAvatarStruct(who->GetAnims()->*Get(AvatarRow()))).CircleSize = in.pick(1, 5);
		const int owned = in.pick(0, 3);
		const Scriptable* owner = owned == 0 ? nullptr : owned == 1 ? static_cast<Scriptable*>(who) : owned == 2 ? static_cast<Scriptable*>(map->TMap->GetDoor(size_t(0))) : other;
		Put(other, { { IE_EA, PickOf(in, sides) } });
		Put(other, { { IE_ALIGNMENT, PickOf(in, alignments) } });
		for (Actor* one : crowd) {
			Put(one, { { IE_SEX, in.pick(0, 1) ? SEX_SUMMON : 1 } });
			one->SetInternalFlag(IF_REALLYDIED, in.pick(0, 1) ? BitOp::OR : BitOp::NAND);
		}
		core->GetGame()->GameTime = in.pick(0, 215999);
		map->AreaType = MapEnv(in.pick(0, 127));
		core->GetGame()->locals[ieVariable("CHAPTER")] = in.pick(0, 5);
		const bool isSmall = in.pick(0, 1);
		const int small = in.pick(0, 8);
		const ieDword given = PickOf(in, { 16, 38, 46, 101, 116, 150, 255, 0x1000, 0x40000, 0x20001 });
		Effect fx;
		std::string text;
		for (size_t row = 0; row < rows.size(); ++row) {
			if ((row == evasion && game == "iwd2") || (rows[row].stat == STI_MORAL_ALIGNMENT && !Scriptable::As<const Actor>(owner))) {
				text += 'x';
				continue;
			}
			text += EffectQueue::CheckIWDTargeting(owner, who, isSmall ? small : given, ieDword(row), &fx) ? '1' : '0';
		}
		s.Line("{} {}{}", n, text, Events());
	}
}

// ---- the queue (T735 to T738) ----

// The opcodes of these sections, with the same numbers in BG2 and PST: FatigueModifier, Protection:Creature, which only stays in the list, and one without a name.
static constexpr ieDword FATIGUE = 93;
static constexpr ieDword MARK = 100;
static constexpr ieDword NAMELESS = 400;

// EffectWorld with invented texts for the first two, 14001 and 14002.
static Map* QueueWorld(const std::string& game, const Files& files = {})
{
	Map* map = EffectWorld(game, 1, files);
	auto& opcodes = Globals::Get().Opcodes;
	if (stricmp(opcodes[FATIGUE].Name, "FatigueModifier") != 0 || stricmp(opcodes[MARK].Name, "Protection:Creature") != 0 || opcodes[NAMELESS]) Fail(__LINE__);
	opcodes[MARK].Strref = ieStrRef(14001);
	opcodes[FATIGUE].Strref = ieStrRef(14002);
	// it has none, and the log of a resisted effect ends the program without one (D1148)
	opcodes[NAMELESS].Name = "nameless";
	appliesLists = true;
	return map;
}

static const char* ResultName(int result)
{
	switch (result) {
		case FX_ABORT: return "aborted";
		case FX_APPLIED: return "applied";
		case FX_PERMANENT: return "permanent";
		case FX_NOT_APPLIED: return "not applied";
		default: return "inserted";
	}
}

// opcode(parameters), timing, duration + second delay, first application, kind of target, place, source, caster, level
static std::string QueuedEffect(const Effect& fx)
{
	return fmt::format("{}({},{})t{}d{}+{}f{}k{}@{}s{}c{}l{}", fx.Opcode, int32_t(fx.Parameter1), int32_t(fx.Parameter2), fx.TimingMode, fx.Duration, fx.SecondaryDelay, fx.FirstApply, fx.Target,
			   Str(fx.Pos), Str(fx.Source), IdOrNumber(fx.CasterID), fx.CasterLevel);
}

static std::string QueuedEffects(const EffectQueue& queue)
{
	std::string text;
	auto iter = queue.GetFirstEffect();
	while (const Effect* fx = queue.GetNextEffect(iter)) text += (text.empty() ? "" : " ") + QueuedEffect(*fx);
	return text.empty() ? "-" : text;
}

static std::string FatigueOf(const Actor* who)
{
	return fmt::format("{}/{}", int32_t(who->BaseStats[IE_FATIGUE]), int32_t(who->Modified[IE_FATIGUE]));
}

static void Emptied(Actor* who)
{
	who->fxqueue = EffectQueue();
	who->fxqueue.SetOwner(who);
}

// Inputs 7351, 800 times: opcode 0..5 (0 and 1 MARK, 5 NAMELESS, else FATIGUE), timing 0..13 (12 is 0x1000, 13 is 0x1003), whether it is the first time 0..3 (0 is not), kind of duration 0..4
// (0, 1, small, near, 100000) with the small one 2..90 and the near one -2..2, second delay 0..3, simplified 0..1, is_variable 0..3 (0 has it) and 1..40, hostile 0..3 (0 is), target 0..7 (0 is nobody),
// owner 0..5 (0 a door, 1 nobody, 2 the target, else the other), chance 0..9 (0 fails, 1 is the strength of the owner, 60), random value 0..99, with resistances 0..3 (0 without), first_apply before
// 0..1, parameter 1 -3..5, a rare kind of change 0..3 (0 has it), 0..2 and 3..11, fatigue 0..9, allegiance of both 0..1 (1 is an enemy). "number result effect fatigue attacker triggers", events.
static void EffectTiming(VectorFile& file, const std::string& game)
{
	Map* map = QueueWorld(game);
	Actor* who = AddCreature(map, "protagon", Point(600, 900));
	Actor* other = AddCreature(map, "protagon", Point(640, 900));
	Put(who, { { IE_STR, 60 } });
	Put(other, { { IE_STR, 60 } });
	Events();
	Section s(file, "effect timing in " + game);
	Inputs in { 7351 };
	for (int n = 0; n < 800; ++n) {
		Effect fx;
		const int opcode = in.pick(0, 5);
		fx.Opcode = opcode < 2 ? MARK : opcode == 5 ? NAMELESS : FATIGUE;
		const int timing = in.pick(0, 13);
		fx.TimingMode = timing < 12 ? timing : timing == 12 ? FX_DURATION_ABSOLUTE : FX_DURATION_ABSOLUTE + 3;
		const bool isFirst = in.pick(0, 3);
		const int kind = in.pick(0, 4);
		const int small = in.pick(2, 90);
		const int near = in.pick(-2, 2);
		fx.Duration = kind < 2 ? kind : kind == 2 ? small : kind == 3 ? EFFECT_TIME + near : 100000;
		fx.SecondaryDelay = in.pick(0, 3);
		if (in.pick(0, 1)) fx.SourceFlags |= SF_SIMPLIFIED_DURATION;
		const bool isVariable = in.pick(0, 3) == 0;
		const int variable = in.pick(1, 40);
		fx.IsVariable = isVariable ? variable : 0;
		if (in.pick(0, 3) == 0) fx.SourceFlags |= SF_HOSTILE;
		Actor* target = in.pick(0, 7) ? who : nullptr;
		const int owned = in.pick(0, 5);
		Scriptable* owner = owned == 0 ? static_cast<Scriptable*>(map->TMap->GetDoor(size_t(0))) : owned == 1 ? nullptr : owned == 2 ? who : other;
		const int chance = in.pick(0, 9);
		fx.ProbabilityRangeMin = chance == 1 ? 100 : 0;
		fx.ProbabilityRangeMax = chance == 1 ? IE_STR : 100;
		fx.RandomValue = in.pick(0, 99);
		if (chance == 0) fx.RandomValue = 200;
		const bool canResist = in.pick(0, 3);
		fx.FirstApply = in.pick(0, 1);
		fx.Parameter1 = in.pick(-3, 5);
		const bool isRare = in.pick(0, 3) == 0;
		const int change = in.pick(0, 2);
		const int rare = in.pick(3, 11);
		fx.Parameter2 = isRare ? rare : change;
		// (-1, -1) is no place, which the queue fills
		fx.Pos = n % 2 ? Point(-1, -1) : Point(1, 2);
		Put(who, { { IE_FATIGUE, in.pick(0, 9) } });
		Put(who, { { IE_EA, in.pick(0, 1) ? EA_ENEMY : EA_PC } });
		Put(other, { { IE_EA, in.pick(0, 1) ? EA_ENEMY : EA_PC } });
		(who->*Get(TriggersOf())).clear();
		who->objects.LastAttacker = 0;
		EffectQueue queue;
		queue.SetOwner(owner);
		const int result = queue.ApplyEffect(target, &fx, isFirst, canResist);
		s.Line("{} {} {} {} {} {}{}", n, ResultName(result), QueuedEffect(fx), FatigueOf(who), IdOrNumber(who->objects.LastAttacker), Triggers(who), Events());
	}
}

// Inputs 7361, 150 times: up to 8 effects 1..8, each with opcode, timing and parameters as above but without rare changes, duration -20..100 from now, second delay 0..3, first_apply 0..1 and the parameter 3
// that is its number. Fatigue 0..9. Then 6 refreshes "number refresh time list fatigue", events, before each the time goes on by 0..40, and "number clean list".
static void EffectsOverTime(VectorFile& file, const std::string& game)
{
	Actor* who = AddCreature(QueueWorld(game), "protagon", Point(600, 900));
	Events();
	Section s(file, "effects over time in " + game);
	Inputs in { 7361 };
	for (int n = 0; n < 150; ++n) {
		core->GetGame()->GameTime = EFFECT_TIME;
		Emptied(who);
		const int count = in.pick(1, 8);
		for (int i = 0; i < count; ++i) {
			auto fx = std::make_unique<Effect>();
			const int opcode = in.pick(0, 5);
			fx->Opcode = opcode < 2 ? MARK : opcode == 5 ? NAMELESS : FATIGUE;
			const int timing = in.pick(0, 13);
			fx->TimingMode = timing < 12 ? timing : timing == 12 ? FX_DURATION_ABSOLUTE : FX_DURATION_ABSOLUTE + 3;
			fx->Duration = EFFECT_TIME + in.pick(-20, 100);
			fx->SecondaryDelay = in.pick(0, 3);
			fx->FirstApply = in.pick(0, 1);
			fx->Parameter1 = in.pick(-3, 5);
			fx->Parameter2 = in.pick(0, 2);
			fx->Pos = Point(i, 0);
			who->fxqueue.AddEffect(std::move(fx));
		}
		Put(who, { { IE_FATIGUE, in.pick(0, 9) } });
		for (int refresh = 0; refresh < 6; ++refresh) {
			core->GetGame()->GameTime += in.pick(0, 40);
			who->RefreshEffects();
			s.Line("{} {} {} {} {}{}", n, refresh, core->GetGame()->GameTime, QueuedEffects(who->fxqueue), FatigueOf(who), Events());
		}
		who->fxqueue.Cleanup();
		s.Line("{} clean {}", n, QueuedEffects(who->fxqueue));
	}
}

// Two members of the party, two others and a familiar, mages of the levels 5 to 9, with the magic resistances 0, 50, 0, 100 and 50.
static std::vector<Actor*> QueuePeople(Map* map)
{
	std::vector<Actor*> people;
	const int resistances[] = { 0, 50, 0, 100, 50 };
	for (int i = 0; i < 5; ++i) {
		const Point place(600 + 40 * i, 900);
		Actor* who = i < 2 ? AddMember(map, place) : AddCreature(map, "protagon", place);
		Put(who, { { IE_CLASS, 1 }, { IE_LEVEL, 5 + i }, { IE_LEVEL2, 0 }, { IE_LEVEL3, 0 }, { IE_EA, i == 4 ? EA_FAMILIAR : EA_PC }, { IE_RESISTMAGIC, resistances[i] }, { IE_SAVEVSSPELL, 10 } });
		people.push_back(who);
	}
	Events();
	return people;
}

// "place:effects" of each that has some, then the fatigue of all. Both are gone after it.
static std::string QueuedOn(const std::vector<Actor*>& people)
{
	std::string text;
	for (size_t i = 0; i < people.size(); ++i) {
		if (people[i]->fxqueue.GetEffectsCount()) text += fmt::format("{}:{} ", i, QueuedEffects(people[i]->fxqueue));
	}
	for (Actor* who : people) {
		text += (who == people[0] ? "" : ",") + FatigueOf(who);
		Emptied(who);
		Put(who, { { IE_FATIGUE, 0 } });
	}
	return text;
}

// Inputs 7371, 600 times: IE_SPECIFIC 0..1 of each, kind of target 0..11, owner 0..6 (0 nobody, 1 to 4 the first, third, fourth and last of QueuePeople, 5 a door, 6 a container), target 0..4 (0 nobody, 1 to 4 the first
// four), opcode 0..4 (3 is FATIGUE, 4 NAMELESS, else MARK), timing 0..2 of 0, 1 and 4, duration 1..9, parameter 1 1..9, caster 0..2 (1 the fourth, 2 the second), level 0..1 (times 7), whether it can be resisted 0..1,
// random value 0..99, x of the source and of the place 1..99 (up to 50 there is none), x of the goal 1..999. "number result QueuedOn", events, or "number known" where C++ needs an owner (D1016).
static void TargetKinds(VectorFile& file)
{
	Map* map = QueueWorld("bg2");
	const auto people = QueuePeople(map);
	QueuedOn(people);
	Section s(file, "kinds of targets");
	Inputs in { 7371 };
	for (int n = 0; n < 600; ++n) {
		for (Actor* who : people) Put(who, { { IE_SPECIFIC, in.pick(0, 1) } });
		auto fx = std::make_unique<Effect>();
		const int kind = in.pick(0, 11);
		fx->Target = kind;
		const int owned = in.pick(0, 6);
		const std::vector<Scriptable*> owners { nullptr, people[0], people[2], people[3], people[4], map->TMap->GetDoor(size_t(0)), map->TMap->GetContainer(size_t(0)) };
		Scriptable* owner = owners[owned];
		if (owned && !owner) Fail(__LINE__);
		const int aimed = in.pick(0, 4);
		Actor* target = aimed ? people[aimed - 1] : nullptr;
		const int opcode = in.pick(0, 4);
		fx->Opcode = opcode == 3 ? FATIGUE : opcode == 4 ? NAMELESS : MARK;
		fx->TimingMode = std::vector<int> { FX_DURATION_INSTANT_LIMITED, FX_DURATION_INSTANT_PERMANENT, FX_DURATION_DELAY_PERMANENT }[in.pick(0, 2)];
		fx->Duration = in.pick(1, 9);
		fx->Parameter1 = in.pick(1, 9);
		const int caster = in.pick(0, 2);
		fx->CasterID = caster ? people[caster == 1 ? 3 : 1]->GetGlobalID() : 0;
		fx->CasterLevel = 7 * in.pick(0, 1);
		fx->Resistance = in.pick(0, 1) ? FX_CAN_RESIST_CAN_DISPEL : FX_NO_RESIST_CAN_DISPEL;
		fx->ProbabilityRangeMax = 100;
		fx->RandomValue = in.pick(0, 99);
		const int source = in.pick(1, 99);
		const int place = in.pick(1, 99);
		fx->Source = source > 50 ? Point(source, 3) : Point(-1, -1);
		fx->Pos = place > 50 ? Point(place, 4) : Point(-1, -1);
		const Point goal(in.pick(1, 999), 5);
		const bool isOther = kind == FX_TARGET_OTHER_SIDE && target && !target->InParty;
		if (!owner && (isOther || kind == FX_TARGET_ALL || kind == FX_TARGET_ALL_BUT_PARTY || kind == FX_TARGET_ALL_BUT_SELF || kind == FX_TARGET_ORIGINAL)) {
			s.Line("{} known", n);
			continue;
		}
		EffectQueue queue;
		queue.SetOwner(owner);
		const int result = queue.AddEffect(std::move(fx), owner, target, goal);
		s.Line("{} {} {}{}", n, ResultName(result), QueuedOn(people), Events());
	}
}

// Inputs 7381, seed 7381, 500 times: whether the saving throws of each are used 0..1, whether the third is immune to MARK 0..3 (0 is), up to 5 effects 0..5: opcode 0..7 (0 is NAMELESS, 1 and 2 FATIGUE, else MARK), kind of target
// 0..5 of "kinds", highest chance 30..100, whether it can be resisted 0..1, saving throw 0..2 (0 has one), timing 0..1, duration 1..9, parameter 1 1..9. Owner 0..3 (0 a door, 1 the third, else the first). The way 0..1:
// 0 is on one: target 0..4 (0 nobody, 1 to 4 the first four), x of the goal 1..999. 1 is all in range: x 500..900 and y 800..1000, table 0..11, value 0..2, range 0..30, except 0..5 (0 nobody).
// "number result or range draws number QueuedOn", events. The first rolls of all are 8.
static void EffectLists(VectorFile& file)
{
	Map* map = QueueWorld("bg2");
	const auto people = QueuePeople(map);
	for (Actor* who : people) {
		for (auto& roll : (who->*Get(SavesOf())).savingThrow) roll = 8;
	}
	QueuedOn(people);
	Section s(file, "lists of effects on a target");
	const ieDword kinds[] = { FX_TARGET_SELF, FX_TARGET_PRESET, FX_TARGET_PRESET, FX_TARGET_PARTY, FX_TARGET_ALL, FX_TARGET_ORIGINAL };
	Seed(7381);
	Inputs in { 7381 };
	for (int n = 0; n < 500; ++n) {
		for (Actor* who : people) who->SetInternalFlag(IF_USEDSAVE, in.pick(0, 1) ? BitOp::OR : BitOp::NAND);
		if (in.pick(0, 3) == 0) AddNamed(people[2], "Protection:Opcode", 0, MARK, 0, false);
		EffectQueue queue;
		const int count = in.pick(0, 5);
		for (int i = 0; i < count; ++i) {
			auto fx = std::make_unique<Effect>();
			const int opcode = in.pick(0, 7);
			fx->Opcode = opcode == 0 ? NAMELESS : opcode < 3 ? FATIGUE : MARK;
			fx->Target = kinds[in.pick(0, 5)];
			fx->ProbabilityRangeMax = in.pick(30, 100);
			fx->Resistance = in.pick(0, 1) ? FX_CAN_RESIST_CAN_DISPEL : FX_NO_RESIST_CAN_DISPEL;
			fx->SavingThrowType = in.pick(0, 2) == 0 ? 1 : 0;
			fx->TimingMode = in.pick(0, 1);
			fx->Duration = in.pick(1, 9);
			fx->Parameter1 = in.pick(1, 9);
			fx->Pos = fx->Source = Point(-1, -1);
			queue.AddEffect(std::move(fx));
		}
		const int owned = in.pick(0, 3);
		queue.SetOwner(owned == 0 ? static_cast<Scriptable*>(map->TMap->GetDoor(size_t(0))) : owned == 1 ? people[2] : people[0]);
		std::string result = "range";
		if (in.pick(0, 1) == 0) {
			const int aimed = in.pick(0, 4);
			const int x = in.pick(1, 999);
			result = ResultName(queue.AddAllEffects(aimed ? people[aimed - 1] : nullptr, Point(x, 5)));
		} else {
			const int x = in.pick(500, 900);
			const int y = in.pick(800, 1000);
			const int table = in.pick(0, 11);
			const int value = in.pick(0, 2);
			const int range = in.pick(0, 30);
			const int except = in.pick(0, 5);
			queue.AffectAllInRange(map, Point(x, y), table, value, range, except ? people[except - 1] : nullptr);
		}
		s.Line("{} {} draws {} {}{}", n, result, Draws(), QueuedOn(people), Events());
	}
}

// ---- what the world calls (T739 to T743) ----

// ApplyEffectItem in BG2
static constexpr ieDword CASTS_WITH_ITEM = 182;

// QueueWorld of BG2 with the files of gemrb/tests/resources/effects, where everything that applies or ends effects does its work.
static Map* ServiceWorld()
{
	Files files;
	for (const char* end : { ".spl", ".itm", ".eff" }) {
		for (const auto& path : FilesIn("gemrb/tests/resources/effects", end)) files[path.substr(path.rfind('/') + 1)] = ReadAll(RepoPath(path));
	}
	Map* map = QueueWorld("bg2", files);
	if (OpcodeNumber("ApplyEffectItem") != int(CASTS_WITH_ITEM)) Fail(__LINE__);
	appliesSpells = launchesAtPoint = endsEquipping = true;
	return map;
}

// AddNamed with a resource
static void AddProtection(Actor* who, const char* name, ieDword first, ieDword second, const char* resource)
{
	if (OpcodeNumber(name) < 0) Fail(__LINE__);
	AddNamed(who, name, first, second, 0, false);
	auto iter = who->fxqueue.GetFirstEffect();
	Effect* last = nullptr;
	while (Effect* fx = who->fxqueue.GetNextEffect(iter)) last = fx;
	last->Resource = ResRef(resource);
}

// The protections of EffectsOfSpells and SpellsOfNobody by their numbers.
static void Protect(Actor* who, int kind)
{
	Put(who, { { IE_BOUNCE, kind == 2 ? BNC_LEVEL : kind == 3 ? BNC_RESOURCE : 0 } });
	if (kind == 0) AddProtection(who, "Protection:Spell", 0, 0, "EMIX");
	if (kind == 1) AddProtection(who, "Protection:SpellLevel", 3, 0, "");
	if (kind == 2) AddProtection(who, "Bounce:SpellLevel", 0, 3, "");
	if (kind == 3) AddProtection(who, "Bounce:Spell", 0, 0, "EMIX");
	if (kind == 4) AddProtection(who, "Protection:SpellLevelDec", 1, 3, "");
}

// Inputs 7391, seed 7391, 600 times: way 0..9 (0 and 1 at a place, 2 one effect, 3 a cast, else ApplySpell), spell 0..7 (0 ENONE without a file, 1 and 2 EOWN, 3 and 4 ESIMPLE, else EMIX), level 0..12, caster 0..6 (0 a door, 1 a container,
// else one of QueuePeople), target 0..4, protection of the target 0..7 and of the first person 0..7 (0 from the spell EMIX, 1 from level 3, 2 and 3 throw back by level and by the name EMIX, 4 once from level 3, else none),
// whether the saving throws of the target are used 0..1, x 500..900 and y 800..1000 of the place, and for the one effect: kind of target 1..2, whether it can be resisted 0..1, the source EMIX or none 0..1, nobody as caster 0..3 (0 is).
// "number way result draws number", the projectiles, QueuedOn, events. A cast is always one of EMIX or ESIMPLE by the first person if the caster is no person, and its events are left out. EOWN at a place is "known", as C++ ends (D951).
static void EffectsOfSpells(VectorFile& file)
{
	Map* map = ServiceWorld();
	const auto people = QueuePeople(map);
	for (Actor* who : people) {
		for (auto& roll : (who->*Get(SavesOf())).savingThrow) roll = 8;
	}
	QueuedOn(people);
	Section s(file, "effects of spells");
	Seed(7391);
	Inputs in { 7391 };
	for (int n = 0; n < 600; ++n) {
		const int way = in.pick(0, 9);
		const int spell = in.pick(0, 7);
		const int level = in.pick(0, 12);
		const int by = in.pick(0, 6);
		Scriptable* caster = by == 0 ? static_cast<Scriptable*>(map->TMap->GetDoor(size_t(0))) : by == 1 ? static_cast<Scriptable*>(map->TMap->GetContainer(size_t(0))) : people[by - 2];
		Actor* target = people[in.pick(0, 4)];
		const int protection = in.pick(0, 7);
		const int own = in.pick(0, 7);
		const bool isUsed = in.pick(0, 1);
		const int x = in.pick(500, 900);
		const int y = in.pick(800, 1000);
		const int kind = in.pick(1, 2);
		const bool canResist = in.pick(0, 1);
		const bool hasSource = in.pick(0, 1);
		const bool isNobody = in.pick(0, 3) == 0;
		Protect(target, protection);
		if (target != people[0]) Protect(people[0], own);
		target->SetInternalFlag(IF_USEDSAVE, isUsed ? BitOp::OR : BitOp::NAND);
		const ResRef name(spell == 0 ? "ENONE" : spell < 3 ? "EOWN" : spell < 5 ? "ESIMPLE" : "EMIX");
		std::string result = "spell";
		if (way < 2) {
			result = "place";
			if (name == "EOWN") {
				QueuedOn(people);
				s.Line("{} known", n);
				continue;
			}
			core->ApplySpellPoint(name, map, Point(x, y), caster, level);
		} else if (way == 2) {
			auto fx = std::make_unique<Effect>();
			fx->Opcode = FATIGUE;
			fx->Target = kind;
			fx->Power = 3;
			fx->Parameter1 = 5;
			fx->Duration = 7;
			fx->ProbabilityRangeMax = 100;
			fx->Resistance = canResist ? FX_CAN_RESIST_CAN_DISPEL : FX_NO_RESIST_CAN_DISPEL;
			fx->SourceRef = ResRef(hasSource ? "EMIX" : "");
			fx->Pos = fx->Source = Point(-1, -1);
			fx->CasterID = isNobody ? 0 : caster->GetGlobalID();
			result = fmt::format("{}", core->ApplyEffect(std::move(fx), target, isNobody ? nullptr : caster));
		} else if (way == 3) {
			Scriptable* who = by < 2 ? people[0] : caster;
			who->SetSpellResRef(ResRef(spell < 5 ? "ESIMPLE" : "EMIX"));
			result = fmt::format("cast {}", who->CastSpell(target, false, true, true, level));
			Events();
		} else {
			core->ApplySpell(name, target, caster, level);
		}
		const int draws = Draws();
		std::string flying;
		auto& projectiles = map->*Get(ProjectilesOf());
		for (const auto& pro : projectiles) {
			flying += fmt::format(" pro {} from {} to {} speed {} level {} by {} {}", pro->GetType(), Str(pro->GetPos()), Str(pro->GetDestination()), pro->Speed, (*pro).*Get(FlightLevel()), IdOrNumber(pro->GetCaster()), QueuedEffects(pro->GetEffects()));
		}
		projectiles.clear();
		s.Line("{} {} draws {}{} {}{}", n, result, draws, flying, QueuedOn(people), Events());
	}
}

// QueuedEffects, each with the slot
static std::string WornEffects(const EffectQueue& queue)
{
	std::string text;
	auto iter = queue.GetFirstEffect();
	while (const Effect* fx = queue.GetNextEffect(iter)) text += fmt::format("{}{}i{}", text.empty() ? "" : " ", QueuedEffect(*fx), fx->InventorySlot);
	return text.empty() ? "-" : text;
}

// Inputs 7411, seed 7411, 300 times: protection 0..5 (0 from the spell ERING, 1 from EHELM, 2 from the projectile 0, else none), magic resistance 0..1 (times 60), fatigue 0..9, which come first 0..1 (1 the helmet), whether the second is worn 0..3 (0 is not),
// whether the first is taken off 0..1, how 0..1 (0 it leaves the inventory, 1 only its effects end). Before each step the time goes on by 0..30. After it he is refreshed once more, as C++ counts new effects twice until then (D1149).
// "number step answer list fatigue draws number", events: "on" for each thing, "off", "all" (-1 stands for all slots), "clean".
static void EffectsOfThings(VectorFile& file)
{
	Actor* who = AddCreature(ServiceWorld(), "protagon", Point(600, 900));
	Events();
	Section s(file, "effects of things");
	Seed(7411);
	Inputs in { 7411 };
	for (int n = 0; n < 300; ++n) {
		core->GetGame()->GameTime = EFFECT_TIME;
		Emptied(who);
		Wear(who, "r:ering h:ehelm");
		const int protection = in.pick(0, 5);
		if (protection < 2) AddProtection(who, "Protection:Spell", 0, 0, protection == 0 ? "ERING" : "EHELM");
		if (protection == 2) AddProtection(who, "Protection:Projectile", 0, 0, "");
		const int resistance = 60 * in.pick(0, 1);
		Put(who, { { IE_RESISTMAGIC, resistance }, { IE_FATIGUE, in.pick(0, 9) } });
		const bool isHelmetFirst = in.pick(0, 1);
		const bool hasSecond = in.pick(0, 3);
		const bool isTakenOff = in.pick(0, 1);
		const bool stays = in.pick(0, 1);
		who->RefreshEffects();
		Events();
		Draws();
		const auto step = [&](const char* name, const std::function<bool()>& run) {
			core->GetGame()->GameTime += in.pick(0, 30);
			const bool answer = run();
			who->RefreshEffects();
			s.Line("{} {} {} {} {} draws {}{}", n, name, int(answer), WornEffects(who->fxqueue), FatigueOf(who), Draws(), Events());
		};
		const int first = SlotOf(isHelmetFirst ? "h" : "r");
		const int second = SlotOf(isHelmetFirst ? "r" : "h");
		step("on", [&] { return who->inventory.EquipItem(first); });
		if (hasSecond) step("on", [&] { return who->inventory.EquipItem(second); });
		if (isTakenOff) {
			step("off", [&] {
				if (stays) return who->fxqueue.RemoveEquippingEffects(first);
				CREItem* item = who->inventory.RemoveItem(first);
				delete item;
				return item != nullptr;
			});
		}
		step("all", [&] { return who->fxqueue.RemoveEquippingEffects(0xffffffff); });
		step("clean", [&] {
			who->fxqueue.Cleanup();
			return true;
		});
	}
}

// First "file level = WholeEffect" of EPLAIN, EFULL and ENONE (no such file) at the levels -1, 0 and 5 for the place 5,6. Then the inputs 7421, seed 7421, 300 times: the file 0..1, new kind of target 0..3 (0 as in the file, else 1 or 2), timing 0..2 of 0, 1 and
// 0x1000 (its duration is 1100, else 4), opcode 0..5 (0 a name that no game has, 1 and 2 Protection:Creature, else FatigueModifier), two parameters 1..9 and 0..1, protection of the target 0..7 (0 from the source of the effect, 1 from its level, 2 from the opcode, 3 throws
// back its level, else none), owner 0..3 (0 a door, 1 the target, else the other). The target resists all magic and never saves, and his level fits neither file. "number draws number", QueuedOn, events.
static void EffectsFromFiles(VectorFile& file)
{
	Map* map = ServiceWorld();
	Actor* who = AddCreature(map, "protagon", Point(600, 900));
	Actor* other = AddCreature(map, "protagon", Point(640, 900));
	Events();
	Section s(file, "effects from files");
	for (const char* name : { "EPLAIN", "EFULL", "ENONE" }) {
		for (const int level : { -1, 0, 5 }) s.Line("{} {} = {}", name, level, WholeEffect(core->GetEffect(ResRef(name), level, Point(5, 6)).get()));
	}
	const std::vector<Actor*> people { who, other };
	QueuedOn(people);
	Seed(7421);
	Inputs in { 7421 };
	for (int n = 0; n < 300; ++n) {
		auto fx = core->GetEffect(ResRef(in.pick(0, 1) ? "EFULL" : "EPLAIN"), -1, Point(5, 6));
		if (!fx) Fail(__LINE__);
		const int kind = in.pick(0, 3);
		if (kind) fx->Target = kind == 1 ? FX_TARGET_SELF : FX_TARGET_PRESET;
		const int timing = in.pick(0, 2);
		fx->TimingMode = timing == 2 ? FX_DURATION_ABSOLUTE : timing;
		fx->Duration = timing == 2 ? EFFECT_TIME + 100 : 4;
		const int opcode = in.pick(0, 5);
		EffectRef ref { opcode == 0 ? "NoSuchOpcode" : opcode < 3 ? "Protection:Creature" : "FatigueModifier", -1 };
		const ieDword first = in.pick(1, 9);
		const ieDword second = in.pick(0, 1);
		const int protection = in.pick(0, 7);
		const int owned = in.pick(0, 3);
		Put(who, { { IE_LEVEL, 12 }, { IE_LEVEL2, 0 }, { IE_LEVEL3, 0 }, { IE_CLASSLEVELSUM, 12 }, { IE_RESISTMAGIC, 100 }, { IE_SAVEVSSPELL, 20 }, { IE_BOUNCE, protection == 3 ? BNC_LEVEL : 0 } });
		for (auto& roll : (who->*Get(SavesOf())).savingThrow) roll = 1;
		who->SetInternalFlag(IF_USEDSAVE, BitOp::NAND);
		if (protection == 0) {
			AddProtection(who, "Protection:Spell", 0, 0, "SPWI101");
		} else if (protection == 1) {
			AddProtection(who, "Protection:SpellLevel", fx->Power, 0, "");
		} else if (protection == 2) {
			AddProtection(who, "Protection:Opcode", 0, opcode < 3 ? MARK : FATIGUE, "");
		} else if (protection == 3) {
			AddProtection(who, "Bounce:SpellLevel", 0, fx->Power, "");
		}
		Scriptable* owner = owned == 0 ? static_cast<Scriptable*>(map->TMap->GetDoor(size_t(0))) : owned == 1 ? who : other;
		fx->CasterID = owner->GetGlobalID();
		who->ApplyEffectCopy(fx.get(), ref, owner, first, second);
		s.Line("{} draws {} {}{}", n, Draws(), QueuedOn(people), Events());
	}
}

// Inputs 7431, seed 7431, 200 times: 3 effects, each 0..4 (0 MARK, 1 to 3 FATIGUE with the parameter 1, 3 or 9 by its place, 4 CASTS_WITH_ITEM), but the one at the place 0..2 always casts. Each has a timing 0..2 of 9, 2 and 0x1000 and the source 0..1 (1 is SPWI102,
// else SPWI101). One that casts has the spell 0..4 (0 is EMIX, 1 ENONE without a file, else ECAST), the level 0..9 and the thing RUBY. He gets it before the refresh 0..4 (4 is never). What comes with ECAST 0..3: 1 and 3 end all effects of SPWI102, 2 and 3 put two effects
// FATIGUE with the parameter 20 in front of the list. The numbers show in the fatigue how often each one has worked: the 27 of ECAST counts twice in the refresh that casts, when it joins and when the loop reaches it. Two in front, as with one a loop that goes on by
// its place would only meet the effect that has cast. Then 4 refreshes, the time goes on by 0..20 before each: "number refresh list fatigue draws number", events.
static void EffectsThatCast(VectorFile& file)
{
	Actor* who = AddCreature(ServiceWorld(), "protagon", Point(600, 900));
	Put(who, { { IE_SAVEVSSPELL, 10 } });
	for (auto& roll : (who->*Get(SavesOf())).savingThrow) roll = 8;
	Events();
	Section s(file, "effects that cast", 40);
	Seed(7431);
	Inputs in { 7431 };
	for (int n = 0; n < 200; ++n) {
		core->GetGame()->GameTime = EFFECT_TIME;
		Emptied(who);
		Wear(who, "-");
		Put(who, { { IE_FATIGUE, 0 } });
		const int place = in.pick(0, 2);
		for (int i = 0; i < 3; ++i) {
			auto fx = std::make_unique<Effect>();
			const int kind = in.pick(0, 4);
			const int timing = in.pick(0, 2);
			fx->Opcode = i == place || kind == 4 ? CASTS_WITH_ITEM : kind ? FATIGUE : MARK;
			fx->Target = FX_TARGET_PRESET;
			fx->TimingMode = timing == 0 ? FX_DURATION_INSTANT_PERMANENT_AFTER_BONUSES : timing == 1 ? FX_DURATION_INSTANT_WHILE_EQUIPPED : FX_DURATION_ABSOLUTE;
			fx->Duration = 100000;
			fx->SourceRef = ResRef(in.pick(0, 1) ? "SPWI102" : "SPWI101");
			const int spell = in.pick(0, 4);
			const int level = in.pick(0, 9);
			fx->Parameter1 = fx->Opcode == CASTS_WITH_ITEM ? level : i == 0 ? 1 : i == 1 ? 3 : 9;
			if (fx->Opcode == CASTS_WITH_ITEM) {
				fx->Resource = ResRef("RUBY");
				fx->Resource2 = ResRef(spell == 0 ? "EMIX" : spell == 1 ? "ENONE" : "ECAST");
			}
			fx->Pos = Point(i, 0);
			who->fxqueue.AddEffect(std::move(fx));
		}
		const int given = in.pick(0, 4);
		const int more = in.pick(0, 3);
		appliedSpell = [&](const ResRef& spell, Actor* target, Actor*) {
			if (spell != "ECAST") return;
			// any timing from 15 on stands for all
			if (more & 1) target->fxqueue.RemoveAllEffects(ResRef("SPWI102"), 15);
			for (int i = 0; i < 2 && more & 2; ++i) {
				auto fx = std::make_unique<Effect>();
				fx->Opcode = FATIGUE;
				fx->Target = FX_TARGET_PRESET;
				fx->TimingMode = FX_DURATION_INSTANT_PERMANENT_AFTER_BONUSES;
				fx->Parameter1 = 20;
				target->fxqueue.AddEffect(std::move(fx), true);
			}
		};
		for (int refresh = 0; refresh < 4; ++refresh) {
			if (refresh == given) who->inventory.SetSlotItem(ItemOf("RUBY"), SlotOf("b0"));
			core->GetGame()->GameTime += in.pick(0, 20);
			who->RefreshEffects();
			s.Line("{} {} {} {} draws {}{}", n, refresh, QueuedEffects(who->fxqueue), FatigueOf(who), Draws(), Events());
		}
		appliedSpell = nullptr;
	}
}

// Inputs 7392, seed 7392, 300 times: way 0..1 (0 ApplySpell, 1 ApplyEffectItem on somebody who has RUBY), spell 0..3 (EOWN, ESIMPLE, EMIX, ECAST), level -3..12, caster 0..3 (0 and 1 nobody, 2 a door, 3 the first of QueuePeople),
// target 0..4, its protection 0..7 as in EffectsOfSpells. "number draws number QueuedOn", events. The first rolls of all are 8.
static void SpellsOfNobody(VectorFile& file)
{
	Map* map = ServiceWorld();
	const auto people = QueuePeople(map);
	for (Actor* who : people) {
		for (auto& roll : (who->*Get(SavesOf())).savingThrow) roll = 8;
		who->inventory.SetSlotItem(ItemOf("RUBY"), SlotOf("b0"));
	}
	QueuedOn(people);
	Section s(file, "spells without a caster or a level");
	Seed(7392);
	Inputs in { 7392 };
	for (int n = 0; n < 300; ++n) {
		const int way = in.pick(0, 1);
		const ResRef name(std::vector<const char*> { "EOWN", "ESIMPLE", "EMIX", "ECAST" }[in.pick(0, 3)]);
		const int level = in.pick(-3, 12);
		const int by = in.pick(0, 3);
		Scriptable* caster = by < 2 ? nullptr : by == 2 ? static_cast<Scriptable*>(map->TMap->GetDoor(size_t(0))) : people[0];
		Actor* target = people[in.pick(0, 4)];
		Protect(target, in.pick(0, 7));
		if (way == 0) {
			core->ApplySpell(name, target, caster, level);
		} else {
			auto fx = std::make_unique<Effect>();
			fx->Opcode = CASTS_WITH_ITEM;
			fx->Target = FX_TARGET_PRESET;
			fx->Parameter1 = level;
			fx->Resource = ResRef("RUBY");
			fx->Resource2 = name;
			fx->Duration = 7;
			fx->ProbabilityRangeMax = 100;
			fx->Resistance = FX_NO_RESIST_CAN_DISPEL;
			fx->Pos = fx->Source = Point(-1, -1);
			core->ApplyEffect(std::move(fx), target, caster);
		}
		const int draws = Draws();
		s.Line("{} draws {} {}{}", n, draws, QueuedOn(people), Events());
	}
}

// In WorldVectorsOpcodes.h
static void OpcodeVectors(VectorFile& file);
static void KnownOpcodes(VectorFile& file);

static void EffectVectors(VectorFile& file)
{
	for (const char* game : { "bg1", "bg2", "bg2ee", "bgee", "how", "iwd", "iwd2", "pst" }) {
		Guarded(file, fmt::format("effect names in {}", game), [&] { OpcodeNames(file, game); });
	}
	Guarded(file, "effect counts", [&] { EffectCounts(file); });
	Guarded(file, "effect levels", [&] { EffectLevels(file); });
	for (const char* game : { "bg2", "pst" }) Guarded(file, fmt::format("effect copies in {}", game), [&] { EffectCopies(file, game); });
	Guarded(file, "lists of texts", [&] { TextLists(file); });
	using Resisting = void (*)(VectorFile&, const std::string&);
	const std::vector<std::tuple<const char*, std::vector<const char*>, Resisting>> resisting {
		{ "chances and dice", { "bg2", "iwd2", "pst" }, EffectChances },
		{ "resistance", { "bg2", "iwd2", "pst" }, EffectResistance },
		{ "saves", { "bg2", "how", "iwd2", "pst" }, EffectSaves },
		{ "targets", { "bg2", "iwd", "iwd2" }, EffectTargets },
	};
	for (const auto& one : resisting) {
		for (const char* game : std::get<1>(one)) Guarded(file, fmt::format("effect {} in {}", std::get<0>(one), game), [&] { std::get<2>(one)(file, game); });
	}
	for (const char* game : { "bg2", "pst" }) {
		Guarded(file, fmt::format("effect timing in {}", game), [&] { EffectTiming(file, game); });
		Guarded(file, fmt::format("effects over time in {}", game), [&] { EffectsOverTime(file, game); });
	}
	Guarded(file, "effect kinds of targets", [&] { TargetKinds(file); });
	Guarded(file, "effect lists on a target", [&] { EffectLists(file); });
	Guarded(file, "effect services: spells", [&] { EffectsOfSpells(file); });
	Guarded(file, "effect services: things", [&] { EffectsOfThings(file); });
	Guarded(file, "effect services: files", [&] { EffectsFromFiles(file); });
	Guarded(file, "effect services: casts", [&] { EffectsThatCast(file); });
	Guarded(file, "effect services: nobody", [&] { SpellsOfNobody(file); });
	OpcodeVectors(file);
}

// ---- T625 ----

static void KnownEffects(VectorFile& file)
{
	// seed 7282, 400 times "roll = answer" for a dispel of level 10 and an effect of level 10
	const std::string dispel = "a dispel at the same level (D1013)";
	Guarded(file, "effect " + dispel, [&] {
		EffectWorld("bg2", 1);
		Section s(file, dispel, Section::ALL);
		Seed(7282);
		for (int n = 0; n < 400; ++n) {
			const auto before = RNG::getInstance().engine;
			const int roll = core->Roll(1, 100, 0);
			RNG::getInstance().engine = before;
			s.Line("{} = {}", roll, int(EffectQueue::RollDispelChance(10, 10)));
		}
	});
	// Four effects, two of SPWI101, one of SPWI102 and one of SPWI103, all with the school 1 and the secondary type 2. RemoveLevelEffects four times for only the first spell, by
	// school (2) and then by secondary type (4): "flag number timings", events.
	const std::string twice = "the first spell twice (D1012)";
	Guarded(file, "effect " + twice, [&] {
		Actor* who = AddCreature(EffectWorld("bg2", 1), "protagon", Point(600, 900));
		core->GetDictionary().Set("EnableRollFeedback", 1);
		Events();
		Section s(file, twice, Section::ALL);
		for (const ieDword flag : { RL_MATCHSCHOOL, RL_MATCHSECTYPE }) {
			EffectQueue queue;
			for (const char* source : { "SPWI101", "SPWI101", "SPWI102", "SPWI103" }) {
				auto fx = std::make_unique<Effect>();
				fx->Opcode = 1;
				fx->TimingMode = FX_DURATION_INSTANT_PERMANENT;
				fx->SourceRef = ResRef(source);
				fx->PrimaryType = 1;
				fx->SecondaryType = 2;
				queue.AddEffect(std::move(fx));
			}
			for (int n = 0; n < 4; ++n) {
				queue.RemoveLevelEffects(9, flag | RL_REMOVEFIRST, flag == RL_MATCHSCHOOL ? 1 : 2, who);
				s.Line("{} {} {}{}", flag, n, TimingsOf(queue), Events());
			}
		}
	});
	// The effect that ends a summoned creature, made while its own effect has "ticks" left and applied at once: "timing flags ticks = duration in the effect, ticks until it comes".
	// An effect with a delay has the timing 0 when it works, others 4096.
	for (const char* game : { "bg2", "pst" }) {
		const std::string summoned = fmt::format("summoned creatures that vanish in {}", game == std::string("pst") ? "PST (D1010, D1011)" : "BG2 (D1010)");
		Guarded(file, "effect " + summoned, [&] {
			Actor* who = AddCreature(EffectWorld(game, 1), "protagon", Point(600, 900));
			Section s(file, summoned, Section::ALL);
			for (const int timing : { 0, FX_DURATION_ABSOLUTE }) {
				for (const ieDword flags : { 0, SF_SIMPLIFIED_DURATION }) {
					for (const ieDword ticks : { 15, 150, 1500 }) {
						Effect fx;
						fx.Opcode = 67;
						fx.TimingMode = ieWord(timing);
						fx.Duration = EFFECT_TIME + ticks;
						fx.SourceFlags = flags;
						fx.ProbabilityRangeMax = 100;
						auto end = EffectQueue::CreateUnsummonEffect(&fx);
						if (!end) Fail(__LINE__);
						const ieDword duration = end->Duration;
						who->fxqueue = EffectQueue();
						who->fxqueue.SetOwner(who);
						who->fxqueue.AddEffect(std::move(end), who, who, who->Pos);
						const Effect* waiting = EffectAt(who->fxqueue, 0);
						s.Line("{} {} {} = {} {}", timing, flags, ticks, duration, waiting ? fmt::format("{}", waiting->Duration - EFFECT_TIME) : "-");
					}
				}
			}
		});
	}
	// Lists of weights, in the order of the file with the texts 1, 2, 3 ..., each with the seed 7302: 60 texts, or "end" where C++ reads behind the list.
	const std::string weights = "weights of texts (D1015)";
	Guarded(file, "effect " + weights, [&] {
		const std::vector<std::vector<int>> lists { { 1, 3 }, { 5, 1, 1 }, { 2, 0, 1 }, { 0, 4 }, { 1, 1, 1 } };
		std::map<std::string, std::string> files;
		for (size_t i = 0; i < lists.size(); ++i) {
			std::vector<std::pair<int, int>> texts;
			for (const int weight : lists[i]) texts.emplace_back(int(texts.size()) + 1, weight);
			files[fmt::format("list{}.src", i)] = TextFile(texts);
		}
		StartEngine("pst", files);
		StartWorld(1);
		Section s(file, weights, Section::ALL);
		for (size_t i = 0; i < lists.size(); ++i) {
			const SrcVector list { ResRef(fmt::format("list{}", i)) };
			Seed(7302);
			std::string line;
			for (int n = 0; n < 60; ++n) {
				try {
					line += fmt::format(" {}", ieDword(list.RandomRef()));
				} catch (const std::out_of_range&) {
					line += " end";
				}
			}
			s.Line("{} ={}", i, line);
		}
	});
	// Damage and StrengthModifier with a negative first parameter, and a saving throw that works (roll 20 of 10) or does not (roll 1): "game case amount = answer amount"
	const std::string loss = "half of a loss (D1005)";
	Guarded(file, "effect " + loss, [&] {
		Section s(file, loss, Section::ALL);
		struct Case {
			const char* game;
			const char* title;
			const char* opcode;
			int roll;
			int half;
			int flags;
			bool evades;
		};
		const std::vector<Case> cases {
			{ "bg2", "half", "StrengthModifier", 20, 1, 0, false }, { "bg2", "saved", "Damage", 20, 0, DamageFlags::SaveForHalf, false }, { "bg2", "failed", "Damage", 1, 0, DamageFlags::FailForHalf, false },
			{ "iwd2", "evaded", "StrengthModifier", 1, 1, 0, true }
		};
		for (const auto& one : cases) {
			InChild([&] {
				Actor* who = AddCreature(ResistanceWorld(one.game), "protagon", Point(600, 900));
				Put(who, { { IE_SAVEVSSPELL, one.game == std::string("iwd2") ? 0 : 10 } });
				for (auto& roll : (who->*Get(SavesOf())).savingThrow) roll = ieByte(one.roll);
				if (one.evades) Put(who, { { IE_FEATS1, int64_t(1) << int(Feat::ImprovedEvasion) } });
				for (const int amount : { -10, -5, -1, 0, 7 }) {
					Effect fx;
					fx.Opcode = OpcodeNumber(one.opcode);
					fx.TimingMode = FX_DURATION_INSTANT_PERMANENT;
					fx.ProbabilityRangeMax = 100;
					fx.SavingThrowType = 1;
					fx.Parameter1 = amount;
					fx.IsSaveForHalfDamage = one.half;
					fx.IsVariable = one.flags;
					const std::string answer = Resistance(nullptr, who, fx);
					s.Line("{} {} {} = {} {}", one.game, one.title, amount, answer, int32_t(fx.Parameter1));
				}
			});
		}
	});
	// IWD2, all rolls 10 and the effect without a level, so 10 is needed: "levels as thief and monk, bonuses for will and reflexes = answer"
	const std::string evasion = "evasion against reflex (D1014)";
	Guarded(file, "effect " + evasion, [&] {
		Actor* who = AddCreature(ResistanceWorld("iwd2"), "protagon", Point(600, 900));
		Put(who, { { IE_EA, EA_PC } });
		for (auto& roll : (who->*Get(SavesOf())).savingThrow) roll = 10;
		Events();
		gamedata->GetSpellProt(0);
		const auto& rows = (*gamedata).*Get(SpellRows());
		const ieDword row = std::find_if(rows.begin(), rows.end(), [](const IWDIDSEntry& one) { return one.stat == STI_EVASION; }) - rows.begin();
		Section s(file, evasion, Section::ALL);
		for (const auto& levels : std::vector<std::pair<int, int>> { { 1, 0 }, { 2, 0 }, { 0, 1 }, { 0, 0 } }) {
			for (const int will : { -5, 5 }) {
				for (const int reflexes : { -5, 5 }) {
					Put(who, { { IE_LEVELTHIEF, levels.first }, { IE_LEVELMONK, levels.second }, { IE_SAVEWILL, will }, { IE_SAVEREFLEX, reflexes } });
					Effect fx;
					s.Line("{} {} {} {} = {}", levels.first, levels.second, will, reflexes, int(EffectQueue::CheckIWDTargeting(nullptr, who, 0, row, &fx)));
				}
			}
		}
	});
	// BG2, without an owner, who counts as neutral: "alignment = same, not the same"
	const std::string moral = "alignment without an owner (D1019)";
	Guarded(file, "effect " + moral, [&] {
		Actor* who = AddCreature(ResistanceWorld("bg2"), "protagon", Point(600, 900));
		gamedata->GetSpellProt(0);
		const auto& rows = (*gamedata).*Get(SpellRows());
		const ieDword row = std::find_if(rows.begin(), rows.end(), [](const IWDIDSEntry& one) { return one.stat == STI_MORAL_ALIGNMENT; }) - rows.begin();
		Section s(file, moral, Section::ALL);
		for (const int alignment : { 0, 0x11, 0x12, 0x13, 0x21, 0x22, 0x23, 0x31, 0x32, 0x33 }) {
			Put(who, { { IE_ALIGNMENT, alignment } });
			Effect fx;
			const int same = EffectQueue::CheckIWDTargeting(nullptr, who, 0, row, &fx);
			s.Line("{} = {}{}", alignment, same, int(EffectQueue::CheckIWDTargeting(nullptr, who, 0, row + 1, &fx)));
		}
	});
	// BG2, both opcodes with their texts, all effects with SF_LIMIT_EFFECT_STACKING unless a letter is small, and a fatigue of 1. The letters A and B are two sources. A list of effects for good on an actor, and
	// for "+" one more A that is applied now. The first effect of the case "ends" ends at 1010. "case refresh = fatigue first_apply of each", events, at 1000, 1005, 1010 and 1015.
	const std::string stacked = "effects that do not stack (D1006, D1007)";
	Guarded(file, "effect " + stacked, [&] {
		Actor* who = AddCreature(QueueWorld("bg2"), "protagon", Point(600, 900));
		Events();
		Section s(file, stacked, Section::ALL);
		for (const std::string letters : { "A", "AA", "AAA", "AB", "aA", "Aa", "A+", "AB+", "ends AA" }) {
			Emptied(who);
			core->GetGame()->GameTime = EFFECT_TIME;
			Put(who, { { IE_FATIGUE, 0 } });
			const bool ends = letters.rfind("ends", 0) == 0;
			for (const char letter : ends ? letters.substr(5) : letters) {
				auto fx = std::make_unique<Effect>();
				fx->Opcode = FATIGUE;
				fx->Target = FX_TARGET_PRESET;
				fx->TimingMode = FX_DURATION_ABSOLUTE;
				fx->Duration = ends && !who->fxqueue.GetEffectsCount() ? 1010 : 100000;
				fx->Parameter1 = 1;
				fx->FirstApply = 1;
				fx->ProbabilityRangeMax = 100;
				fx->SourceRef = ResRef(letter == 'B' ? "SPWI102" : "SPWI101");
				fx->SavingThrowType = letter == 'a' ? 0 : SF_LIMIT_EFFECT_STACKING;
				if (letter == '+') {
					who->fxqueue.AddEffect(std::move(fx), who, who, who->Pos);
				} else {
					who->fxqueue.AddEffect(std::move(fx));
				}
			}
			for (int refresh = 0; refresh < 4; ++refresh) {
				core->GetGame()->GameTime = EFFECT_TIME + 5 * refresh;
				who->RefreshEffects();
				std::string first;
				auto iter = who->fxqueue.GetFirstEffect();
				while (const Effect* fx = who->fxqueue.GetNextEffect(iter)) first += fmt::format("{}", fx->FirstApply);
				s.Line("{} {} = {} {}{}", letters, refresh, who->Modified[IE_FATIGUE], first, Events());
			}
		}
	});
	// BG2: MARK with a text and a first parameter on an actor who has Protection:String with a first parameter: "text parameter protection = events"
	const std::string hidden = "a protection from a text (D1008)";
	Guarded(file, "effect " + hidden, [&] {
		Actor* who = AddCreature(QueueWorld("bg2"), "protagon", Point(600, 900));
		Events();
		Section s(file, hidden, Section::ALL);
		for (const ieDword text : { 14001, 0 }) {
			for (const ieDword parameter : { 0, 5, 14001 }) {
				for (const ieDword protection : { 0, 5, 14001 }) {
					Globals::Get().Opcodes[MARK].Strref = ieStrRef(text);
					Emptied(who);
					AddNamed(who, "Protection:String", protection, 0, 0, false);
					Effect fx;
					fx.Opcode = MARK;
					fx.TimingMode = FX_DURATION_INSTANT_PERMANENT;
					fx.ProbabilityRangeMax = 100;
					fx.Parameter1 = parameter;
					who->fxqueue.ApplyEffect(who, &fx, 1);
					s.Line("{} {} {} ={}", text, parameter, protection, Events());
				}
			}
		}
	});
	// BG2: FATIGUE with EFFECT_REINIT_ON_LOAD, no text and the parameter 2, in the list of an actor with a magic resistance of 100. "case time = timing duration first_apply place fatigue"
	const std::string again = "effects that start again (D1009)";
	Guarded(file, "effect " + again, [&] {
		Actor* who = AddCreature(QueueWorld("bg2"), "protagon", Point(600, 900));
		Put(who, { { IE_RESISTMAGIC, 100 }, { IE_FATIGUE, 0 } });
		Events();
		Section s(file, again, Section::ALL);
		auto& opcode = Globals::Get().Opcodes[FATIGUE];
		opcode.Flags |= EFFECT_REINIT_ON_LOAD;
		opcode.Strref = ieStrRef::INVALID;
		struct Case {
			const char* title;
			int timing;
			ieDword duration;
			ieDword second;
			ieDword resistance;
		};
		for (const auto& one : std::vector<Case> { { "goes on", FX_DURATION_ABSOLUTE, 1030, 0, 0 }, { "resisted", FX_DURATION_ABSOLUTE, 1030, 0, FX_CAN_RESIST_CAN_DISPEL }, { "started", FX_DURATION_INSTANT_LIMITED, 1030, 0, 0 }, { "waits", FX_DURATION_DELAY_UNSAVED, 1015, 0, 0 }, { "waits and ends", FX_DURATION_DELAY_LIMITED, 1015, 1, 0 } }) {
			Emptied(who);
			auto fx = std::make_unique<Effect>();
			fx->Opcode = FATIGUE;
			fx->TimingMode = one.timing;
			fx->Duration = one.duration;
			fx->SecondaryDelay = one.second;
			fx->Resistance = one.resistance;
			fx->ProbabilityRangeMax = 100;
			fx->Parameter1 = 2;
			fx->Pos = Point(5, 6);
			who->fxqueue.AddEffect(std::move(fx));
			for (const int time : { 1000, 1015, 1029, 1030, 1031 }) {
				core->GetGame()->GameTime = time;
				who->RefreshEffects();
				const Effect* now = EffectAt(who->fxqueue, 0);
				s.Line("{} {} = {} {} {} {} {}", one.title, time, now->TimingMode, now->Duration, now->FirstApply, Str(now->Pos), who->Modified[IE_FATIGUE]);
			}
		}
	});
	// MARK with a timing for the first time, and "after" for a delay that is over with this second delay: "game timing duration = timing duration"
	const std::string lengths = "very long effects (D1017)";
	Guarded(file, "effect " + lengths, [&] {
		Section s(file, lengths, Section::ALL);
		for (const std::string game : { "bg2", "pst" }) {
			InChild([&] {
				Actor* who = AddCreature(QueueWorld(game), "protagon", Point(600, 900));
				for (const int timing : { FX_DURATION_INSTANT_LIMITED, FX_DURATION_DELAY_PERMANENT, FX_DURATION_INSTANT_LIMITED_TICKS, -1 }) {
					for (const ieDword duration : { ieDword(7), 286331086u, 286331087u, 0x20000000u, 0x80000000u, 4294966295u, 4294966296u, 0xffffffffu }) {
						Effect fx;
						fx.Opcode = MARK;
						fx.TimingMode = timing < 0 ? FX_DURATION_DELAY_LIMITED : timing;
						fx.Duration = timing < 0 ? EFFECT_TIME : duration;
						fx.SecondaryDelay = timing < 0 ? duration : 0;
						fx.ProbabilityRangeMax = 100;
						who->fxqueue.ApplyEffect(who, &fx, timing >= 0);
						s.Line("{} {} {} = {} {}", game, timing < 0 ? "after" : fmt::format("{}", timing), duration, fx.TimingMode, fx.Duration);
					}
				}
			});
		}
	});
	// All rolls are 1, so each saving throw fails, and the amount is 10: "game case kinds of saving throws = answer amount". 0x460 has no kind.
	const std::string unasked = "half without a saving throw (D1145)";
	Guarded(file, "effect " + unasked, [&] {
		Section s(file, unasked, Section::ALL);
		struct Case {
			const char* game;
			const char* title;
			const char* opcode;
			int half;
			int flags;
		};
		for (const auto& one : std::vector<Case> { { "bg2", "damage", "Damage", 0, DamageFlags::FailForHalf }, { "iwd2", "evasion", "StrengthModifier", 1, 0 }, { "iwd2", "both", "Damage", 1, DamageFlags::FailForHalf } }) {
			InChild([&] {
				Actor* who = AddCreature(ResistanceWorld(one.game), "protagon", Point(600, 900));
				for (auto& roll : (who->*Get(SavesOf())).savingThrow) roll = 1;
				if (one.game == std::string("iwd2")) {
					Put(who, { { IE_FEATS1, int64_t(1) << int(Feat::ImprovedEvasion) }, { IE_SAVEVSSPELL, 0 } });
				} else {
					Put(who, { { IE_SAVEVSSPELL, 10 } });
				}
				for (const int kinds : { 0, 0x460, 1, 0x461 }) {
					Effect fx;
					fx.Opcode = OpcodeNumber(one.opcode);
					fx.TimingMode = FX_DURATION_INSTANT_PERMANENT;
					fx.ProbabilityRangeMax = 100;
					fx.SavingThrowType = kinds;
					fx.Parameter1 = 10;
					fx.IsSaveForHalfDamage = one.half;
					fx.IsVariable = one.flags;
					const std::string answer = Resistance(nullptr, who, fx);
					s.Line("{} {} {} = {} {}", one.game, one.title, kinds, answer, int32_t(fx.Parameter1));
				}
			});
		}
	});
	// Effects with the school 1, for each a letter: A and B are sources, "-" is none. RemoveLevelEffects for only the first spell (8), also by school (10), and for all (2): "letters flags = timings", events.
	const std::string sourceless = "the first spell without a source (D1146)";
	Guarded(file, "effect " + sourceless, [&] {
		Actor* who = AddCreature(EffectWorld("bg2", 1), "protagon", Point(600, 900));
		core->GetDictionary().Set("EnableRollFeedback", 1);
		Events();
		Section s(file, sourceless, Section::ALL);
		for (const std::string letters : { "-A", "--", "-AAB", "--AB", "A-A", "AB-" }) {
			for (const ieDword flags : { RL_REMOVEFIRST, RL_REMOVEFIRST | RL_MATCHSCHOOL, RL_MATCHSCHOOL }) {
				EffectQueue queue;
				for (const char letter : letters) {
					auto fx = std::make_unique<Effect>();
					fx->Opcode = 1;
					fx->TimingMode = FX_DURATION_INSTANT_PERMANENT;
					fx->SourceRef = ResRef(letter == 'A' ? "SPWI101" : letter == 'B' ? "SPWI102" : "");
					fx->PrimaryType = 1;
					queue.AddEffect(std::move(fx));
				}
				queue.RemoveLevelEffects(9, flags, 1, who);
				s.Line("{} {} = {}{}", letters, flags, TimingsOf(queue), Events());
			}
		}
	});
	// BG2, the random value 50: "opcode magic resistance = answer", draws, events
	const std::string sequencer = "a sequencer that is resisted (D1147)";
	Guarded(file, "effect " + sequencer, [&] {
		Actor* who = AddCreature(ResistanceWorld("bg2"), "protagon", Point(600, 900));
		Events();
		Section s(file, sequencer, Section::ALL);
		Seed(7321);
		for (const char* name : { "Sequencer:Activate", "StrengthModifier" }) {
			for (const int resistance : { 0, 50, 51, 100 }) {
				Put(who, { { IE_RESISTMAGIC, resistance } });
				Effect fx;
				fx.Opcode = OpcodeNumber(name);
				fx.TimingMode = FX_DURATION_INSTANT_PERMANENT;
				fx.ProbabilityRangeMax = 100;
				fx.Resistance = FX_CAN_RESIST_CAN_DISPEL;
				fx.RandomValue = 50;
				const std::string answer = Resistance(nullptr, who, fx);
				s.Line("{} {} = {} draws {}{}", name, resistance, answer, Draws(), Events());
			}
		}
	});
	// EUNDO0 to EUNDO5 on an actor with a fatigue of 10: permanent changes that add (0 to 2) or set (3 to 5) 0, 3 and -3, and one with a duration that adds 20. "number step = list fatigue", events, after ApplySpell, RemoveAllEffects and a refresh with the clean up
	const std::string permanent = "permanent changes that end (D1004)";
	Guarded(file, "effect " + permanent, [&] {
		Actor* who = AddCreature(ServiceWorld(), "protagon", Point(600, 900));
		Events();
		Section s(file, permanent, Section::ALL);
		Seed(7401);
		for (int i = 0; i < 6; ++i) {
			const ResRef spell(fmt::format("EUNDO{}", i));
			Emptied(who);
			Put(who, { { IE_FATIGUE, 10 } });
			const auto line = [&](const char* step) { s.Line("{} {} = {} {} draws {}{}", i, step, QueuedEffects(who->fxqueue), FatigueOf(who), Draws(), Events()); };
			core->ApplySpell(spell, who, who, 1);
			line("applied");
			who->fxqueue.RemoveAllEffects(spell);
			line("undone");
			who->RefreshEffects();
			who->fxqueue.Cleanup();
			line("refreshed");
		}
	});
	// ERING and EHELM on an actor without fatigue: "thing = fatigue when it is put on, and after the next refresh"
	const std::string counted = "a thing that is put on counts twice (D1149)";
	Guarded(file, "effect " + counted, [&] {
		Actor* who = AddCreature(ServiceWorld(), "protagon", Point(600, 900));
		Section s(file, counted, Section::ALL);
		Seed(7411);
		for (const char* place : { "r", "h" }) {
			Emptied(who);
			Wear(who, "r:ering h:ehelm");
			Put(who, { { IE_FATIGUE, 0 } });
			who->inventory.EquipItem(SlotOf(place));
			const std::string first = FatigueOf(who);
			who->RefreshEffects();
			s.Line("{} = {} {}", place, first, FatigueOf(who));
		}
	});
	KnownOpcodes(file);
}

#endif
