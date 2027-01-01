// SPDX-FileCopyrightText: 2026 Contributors to the GemRB project <https://gemrb.org>
//
// SPDX-License-Identifier: GPL-2.0-or-later

// The vectors for the handlers of the opcodes (T748 to T798, T801, T802, T805 to T809, T811, T813 to T826). WorldVectors.h includes this file behind WorldVectorsEffects.h.
//
// The common form of a line is what OpcodeFacts writes: "draws number", the list of effects (OpcodeEffects), what is not as before the case (Changed), events.
// Changed on one person: "stat=base/modified" for each stat of which one of the two differs, then only if they differ
//   "armor" natural, deflection, armor, shield, dexterity, wisdom, generic
//   "hit" base, weapon, armor, shield, ability, proficiency, generic, effects
//   "icons" by number, with - for one that is off
//   "states" the numbers of the spell states
//   "actions" as in QueueOf
// and "=" if nothing differs.

#ifndef WORLD_VECTORS_OPCODES_H
#define WORLD_VECTORS_OPCODES_H

#include "opcode_params.h"

static std::vector<int> ArmorParts(const ArmorClass& armor)
{
	return { armor.GetNatural(), armor.GetDeflectionBonus(), armor.GetArmorBonus(), armor.GetShieldBonus(), armor.GetDexterityBonus(), armor.GetWisdomBonus(), armor.GetGenericBonus() };
}

static std::vector<int> HitParts(const ToHitStats& hit)
{
	return { hit.GetBase(), hit.GetWeaponBonus(), hit.GetArmorBonus(), hit.GetShieldBonus(), hit.GetAbilityBonus(), hit.GetProficiencyBonus(), hit.GetGenericBonus(), hit.GetFxBonus() };
}

static std::string Listed(const std::vector<int>& numbers)
{
	std::string text;
	for (const int number : numbers) text += fmt::format("{}{}", text.empty() ? "" : ",", number);
	return text.empty() ? "-" : text;
}

// Somebody at one moment, to compare him with later, and to give him all of it back for the next case.
struct SavedPerson {
	Actor* who;
	Actor::stats_t base;
	Actor::stats_t modified;
	ArmorClass armor;
	ToHitStats hit;
	PCStatsStruct::StateArray icons {};
	std::vector<ieDword> states;
	std::string actions;
	int constitutionBonus;

	explicit SavedPerson(Actor* who)
		: who(who), base(who->BaseStats), modified(who->Modified), armor(who->AC), hit(who->ToHit), states(who->*Get(SpellStatesOf())), actions(QueueOf(who)),
		  constitutionBonus(who->Timers.lastConBonus)
	{
		if (who->PCStats) icons = who->PCStats->States;
	}

	// Without effects, actions, triggers and a check of the hit points that waits, at the time EFFECT_TIME. In IWD2 that check would add the bonus of the constitution again.
	void Restore() const
	{
		core->GetGame()->GameTime = EFFECT_TIME;
		Emptied(who);
		who->ClearActions();
		(who->*Get(TriggersOf())).clear();
		who->BaseStats = base;
		who->Modified = modified;
		who->AC = armor;
		who->ToHit = hit;
		if (who->PCStats) who->PCStats->States = who->previousStates = icons;
		who->*Get(SpellStatesOf()) = states;
		who->Timers.lastConBonus = constitutionBonus;
		who->Timers.checkHP = 0;
		who->Timers.checkHPTime = EFFECT_TIME;
	}
};

static std::string IconsOf(const PCStatsStruct::StateArray& icons)
{
	std::string text;
	for (const auto& icon : icons) {
		if (icon.state != PCStatsStruct::InvalidState) text += fmt::format("{}{}{}", text.empty() ? "" : ",", icon.enabled ? "" : "-", int(icon.state));
	}
	return text.empty() ? "-" : text;
}

static std::string Changed(const SavedPerson& before)
{
	const SavedPerson now(before.who);
	std::string text;
	for (size_t i = 0; i < now.base.size(); ++i) {
		if (now.base[i] != before.base[i] || now.modified[i] != before.modified[i]) text += fmt::format(" {}={}/{}", i, int32_t(now.base[i]), int32_t(now.modified[i]));
	}
	if (ArmorParts(now.armor) != ArmorParts(before.armor)) text += " armor " + Listed(ArmorParts(now.armor));
	if (HitParts(now.hit) != HitParts(before.hit)) text += " hit " + Listed(HitParts(now.hit));
	if (IconsOf(now.icons) != IconsOf(before.icons)) text += " icons " + IconsOf(now.icons);
	if (now.states != before.states) {
		std::vector<int> set;
		for (int state = 0; state < int(now.states.size() * 32); ++state) {
			if (now.states[state / 32] & (1u << (state % 32))) set.push_back(state);
		}
		text += " states " + Listed(set);
	}
	if (now.actions != before.actions) text += " actions " + now.actions;
	return text.empty() ? " =" : text;
}

// QueuedEffects, and behind each effect what a handler can write and is not 0: "p" parameters 3 to 6, "v" is_variable, "x" dice and sides, "[resource,source]"
static std::string OpcodeEffects(const EffectQueue& queue)
{
	std::string text;
	auto iter = queue.GetFirstEffect();
	while (const Effect* fx = queue.GetNextEffect(iter)) {
		text += (text.empty() ? "" : " ") + QueuedEffect(*fx);
		if (fx->Parameter3 || fx->Parameter4 || fx->Parameter5 || fx->Parameter6) {
			text += fmt::format("p{},{},{},{}", int32_t(fx->Parameter3), int32_t(fx->Parameter4), int32_t(fx->Parameter5), int32_t(fx->Parameter6));
		}
		if (fx->IsVariable) text += fmt::format("v{}", fx->IsVariable);
		if (fx->DiceThrown || fx->DiceSides) text += fmt::format("x{}d{}", fx->DiceThrown, fx->DiceSides);
		if (!fx->Resource.IsEmpty() || !fx->SourceRef.IsEmpty()) text += fmt::format("[{},{}]", Text(fx->Resource), Text(fx->SourceRef));
	}
	return text.empty() ? "-" : text;
}

static std::string OpcodeFacts(const SavedPerson& before)
{
	const int draws = Draws();
	return fmt::format("draws {} {}{}{}", draws, OpcodeEffects(before.who->fxqueue), Changed(before), Events());
}

struct OpcodePeople {
	Actor* who;
	Actor* other;
	Actor* neutral;
};

// EffectWorld with a member of the party (human, fighter 7, hit points 40 of 60), an enemy (mage 10) at 40 pixels and somebody neutral. Handlers cast, copy and take things off for real.
static OpcodePeople OpcodeWorld(const std::string& game, const Files& files = {})
{
	Map* map = EffectWorld(game, 1, files);
	const OpcodePeople people { AddMember(map, Point(600, 900)), AddCreature(map, "protagon", Point(640, 900)), AddCreature(map, "protagon", Point(600, 940)) };
	const bool third = game == "iwd2";
	for (Actor* one : { people.who, people.other }) {
		const bool isMage = one == people.other;
		const int level = isMage ? 10 : 7;
		Put(one, { { IE_RACE, 1 }, { IE_CLASS, third ? (isMage ? 11 : 5) : (isMage ? 1 : 2) }, { IE_LEVEL, level }, { IE_LEVEL2, 0 }, { IE_LEVEL3, 0 }, { IE_CLASSLEVELSUM, level },
			   { IE_STR, 16 }, { IE_DEX, 15 }, { IE_CON, 14 }, { IE_INT, 12 }, { IE_WIS, 10 }, { IE_CHR, 13 } });
		if (third) Put(one, { { IE_LEVELFIGHTER, isMage ? 0 : level }, { IE_LEVELMAGE, isMage ? level : 0 } });
	}
	Put(people.other, { { IE_EA, EA_ENEMY } });
	Put(people.neutral, { { IE_EA, EA_NEUTRAL } });
	for (Actor* one : { people.who, people.other, people.neutral }) {
		one->RefreshEffects();
		Put(one, { { IE_HITPOINTS, 40 }, { IE_MAXHITPOINTS, 60 } });
		one->RefreshEffects();
	}
	Events();
	appliesLists = appliesSpells = endsEquipping = true;
	return people;
}

// For the target itself, always works, and has no place yet
static std::unique_ptr<Effect> OpcodeEffect(int opcode, ieDword first, ieDword second, int timing, ieDword duration)
{
	auto fx = std::make_unique<Effect>();
	fx->Opcode = opcode;
	fx->Target = FX_TARGET_PRESET;
	fx->Parameter1 = first;
	fx->Parameter2 = second;
	fx->TimingMode = timing;
	fx->Duration = duration;
	fx->ProbabilityRangeMax = 100;
	fx->Pos = fx->Source = Point(-1, -1);
	return fx;
}

// AddEffect by somebody
static std::string AddedBy(Scriptable* owner, Actor* who, std::unique_ptr<Effect> fx)
{
	EffectQueue queue;
	queue.SetOwner(owner);
	return ResultName(queue.AddEffect(std::move(fx), owner, who, who->Pos));
}

// ---- slice 1: stats (T748 to T754) ----

// Inputs 7441, seed 7441, 200 times: hit points 0..7 (0 to 3 are 40, 90, 140 and 160, else 0..200) of 200, timing 0..3 (0 and 1 are 7, 2 is 4, 3 is 0), length 2..20 (ticks for 7, seconds for 0, 4 always has a second), then another stun in the
// list 0..2 (0 has it) with the kind 0..2, its end after 5..400 ticks, first_apply 0..1 and its place 0..1 (0 is in front). The stun of the enemy has the kind 2 and the source SPWI101, the other one SPWI102.
// "number added result OpcodeFacts", then 8 refreshes "number time left number OpcodeFacts", each with a clean up behind it, after which so many effects are left: at 1000, one tick before the delay is over, when it is
// over (1001 without a delay), a tick later, then one before, at and one after the end that the stun has then, and 30 ticks later. If the stun is gone, the end is 10 ticks later.
static void DelayedStuns(VectorFile& file, const std::string& game)
{
	const OpcodePeople people = OpcodeWorld(game);
	Actor* who = people.who;
	Put(who, { { IE_MAXHITPOINTS, 200 } });
	who->RefreshEffects();
	Events();
	const SavedPerson start(who);
	const int stun = OpcodeNumber("State:Stun");
	if (stun < 0) Fail(__LINE__);
	Section s(file, "a stun that begins with a delay in " + game);
	Seed(7441);
	Inputs in { 7441 };
	for (int n = 0; n < 200; ++n) {
		start.Restore();
		const int points = in.pick(0, 7);
		const int drawn = in.pick(0, 200);
		Put(who, { { IE_HITPOINTS, points < 4 ? std::vector<int> { 40, 90, 140, 160 }[points] : drawn } });
		const int timing = std::vector<int> { FX_DURATION_AFTER_EXPIRES, FX_DURATION_AFTER_EXPIRES, FX_DURATION_DELAY_PERMANENT, FX_DURATION_INSTANT_LIMITED }[in.pick(0, 3)];
		const int length = in.pick(2, 20);
		const bool hasOther = in.pick(0, 2) == 0;
		const int kind = in.pick(0, 2);
		const int otherEnd = in.pick(5, 400);
		const int isFirst = in.pick(0, 1);
		const bool isInFront = in.pick(0, 1) == 0;
		const SavedPerson before(who);
		const auto addOther = [&] {
			auto fx = OpcodeEffect(stun, 0, kind, FX_DURATION_ABSOLUTE, EFFECT_TIME + otherEnd);
			fx->FirstApply = isFirst;
			fx->SourceRef = ResRef("SPWI102");
			who->fxqueue.AddEffect(std::move(fx));
		};
		if (hasOther && isInFront) addOther();
		const bool isPending = timing == FX_DURATION_AFTER_EXPIRES;
		auto fx = OpcodeEffect(stun, 0, 2, timing, isPending ? EFFECT_TIME + length : timing == FX_DURATION_DELAY_PERMANENT ? 1 : length);
		fx->SourceRef = ResRef("SPWI101");
		const std::string result = AddedBy(people.other, who, std::move(fx));
		if (hasOther && !isInFront) addOther();
		s.Line("{} added {} {}", n, result, OpcodeFacts(before));
		const ieDword due = EFFECT_TIME + (isPending ? length : timing == FX_DURATION_DELAY_PERMANENT ? int(core->Time.defaultTicksPerSec) : 1);
		std::vector<ieDword> times { EFFECT_TIME, due - 1, due, due + 1 };
		for (size_t step = 0; step < 8; ++step) {
			if (step == 4) {
				ieDword end = due + 11;
				const EffectQueue& queue = who->fxqueue;
				auto iter = queue.GetFirstEffect();
				while (const Effect* one = queue.GetNextEffect(iter)) {
					if (one->SourceRef == "SPWI101") end = one->Duration;
				}
				times.insert(times.end(), { end - 1, end, end + 1, end + 30 });
			}
			core->GetGame()->GameTime = times[step];
			who->RefreshEffects();
			const std::string facts = OpcodeFacts(before);
			who->fxqueue.Cleanup();
			s.Line("{} {} left {} {}", n, times[step], who->fxqueue.GetEffectsCount(), facts);
		}
	}
}

// When an effect works, for a case of the sections below: timing 0..5 of 0, 1, 2, 9, 4 (a delay) and 7 (a time), length 1..6 (seconds for 0 and 4, ticks from now for 7, else 0)
struct OpcodeTime {
	int timing;
	ieDword duration;

	explicit OpcodeTime(Inputs& in)
	{
		timing = std::vector<int> { FX_DURATION_INSTANT_LIMITED, FX_DURATION_INSTANT_PERMANENT, FX_DURATION_INSTANT_WHILE_EQUIPPED, FX_DURATION_INSTANT_PERMANENT_AFTER_BONUSES, FX_DURATION_DELAY_PERMANENT, FX_DURATION_AFTER_EXPIRES }[in.pick(0, 5)];
		const int length = in.pick(1, 6);
		duration = timing == FX_DURATION_AFTER_EXPIRES ? EFFECT_TIME + length : timing == FX_DURATION_INSTANT_LIMITED || timing == FX_DURATION_DELAY_PERMANENT ? length : 0;
	}
	// It changes the base when it works
	bool IsPermanent() const { return timing == FX_DURATION_INSTANT_PERMANENT || timing == FX_DURATION_DELAY_PERMANENT; }
};

// An effect that is in the list already and stays there
static void InList(Actor* who, int opcode, ieDword first, ieDword second, int isFirst = 0, int isVariable = 0)
{
	auto fx = OpcodeEffect(opcode, first, second, FX_DURATION_INSTANT_PERMANENT_AFTER_BONUSES, 0);
	fx->FirstApply = isFirst;
	fx->IsVariable = isVariable;
	who->fxqueue.AddEffect(std::move(fx));
}

// "number added results OpcodeFacts", then "number ticks OpcodeFacts" for refreshes 0, 7, 60 and 61 ticks later. "more" comes behind each, and with "cleans" there is a clean up behind each refresh.
static void OpcodeSteps(Section& s, int n, const std::string& results, const SavedPerson& before, std::string (*more)(const Actor*) = nullptr, bool cleans = false)
{
	const auto facts = [&] { return OpcodeFacts(before) + (more ? more(before.who) : ""); };
	s.Line("{} added {} {}", n, results, facts());
	for (const int ticks : { 0, 7, 60, 61 }) {
		core->GetGame()->GameTime = EFFECT_TIME + ticks;
		before.who->RefreshEffects();
		s.Line("{} {} {}", n, ticks, facts());
		if (cleans) before.who->fxqueue.Cleanup();
	}
}

// As OpcodeTime, for the sections of stage 3: timing 0..7 of 0, 1, 2, 9, 3, 4 (both with a delay), 7 (a time) and 10 (ticks), length 1..6 (seconds for 0, 3 and 4, ticks for 10 and from now for 7, else 0).
// With 3, 4 and 7 the handler works for the first time inside of a refresh.
struct WaitingTime {
	int timing;
	ieDword duration;

	explicit WaitingTime(Inputs& in)
	{
		timing = std::vector<int> { FX_DURATION_INSTANT_LIMITED, FX_DURATION_INSTANT_PERMANENT, FX_DURATION_INSTANT_WHILE_EQUIPPED, FX_DURATION_INSTANT_PERMANENT_AFTER_BONUSES, FX_DURATION_DELAY_LIMITED, FX_DURATION_DELAY_PERMANENT,
					    FX_DURATION_AFTER_EXPIRES, FX_DURATION_INSTANT_LIMITED_TICKS }[in.pick(0, 7)];
		const int length = in.pick(1, 6);
		const bool hasLength = timing == FX_DURATION_INSTANT_LIMITED || timing == FX_DURATION_DELAY_LIMITED || timing == FX_DURATION_DELAY_PERMANENT || timing == FX_DURATION_INSTANT_LIMITED_TICKS;
		duration = timing == FX_DURATION_AFTER_EXPIRES ? EFFECT_TIME + length : hasLength ? length : 0;
	}
	// For what has a defect when it lasts for good: 9 instead of 1, and 3 instead of 4
	void Ends()
	{
		if (timing == FX_DURATION_INSTANT_PERMANENT) timing = FX_DURATION_INSTANT_PERMANENT_AFTER_BONUSES;
		if (timing == FX_DURATION_DELAY_PERMANENT) timing = FX_DURATION_DELAY_LIMITED;
	}
};

static const std::vector<int> laterTicks { 0, 3, 7, 60, 61, 120 };

// The lines of OpcodeSteps for refreshes so many ticks later, each with "facts"
static void StepsAt(Section& s, int n, const std::string& results, Actor* who, const std::vector<int>& ticks, const std::function<std::string()>& facts)
{
	s.Line("{} added {} {}", n, results, facts());
	for (const int after : ticks) {
		core->GetGame()->GameTime = EFFECT_TIME + after;
		who->RefreshEffects();
		s.Line("{} {} {}", n, after, facts());
	}
}

// The highest kind, the amounts and the highest base stat, 0 for one that stays as it is
struct NumberOpcode {
	const char* name;
	int stat;
	int kinds;
	int least;
	int most;
	int base;
};

static const std::vector<NumberOpcode> numberOpcodes = {
	{ "AcidResistanceModifier", IE_RESISTACID, 11, -30, 130, 60 }, { "ColdResistanceModifier", IE_RESISTCOLD, 11, -30, 130, 60 },
	{ "FireResistanceModifier", IE_RESISTFIRE, 11, -30, 130, 60 }, { "ElectricityResistanceModifier", IE_RESISTELECTRICITY, 11, -30, 130, 60 },
	{ "MagicalFireResistanceModifier", IE_RESISTMAGICFIRE, 11, -30, 130, 60 }, { "MagicalColdResistanceModifier", IE_RESISTMAGICCOLD, 11, -30, 130, 60 },
	{ "SlashingResistanceModifier", IE_RESISTSLASHING, 11, -30, 130, 60 }, { "CrushingResistanceModifier", IE_RESISTCRUSHING, 11, -30, 130, 60 },
	{ "PiercingResistanceModifier", IE_RESISTPIERCING, 11, -30, 130, 60 }, { "MissilesResistanceModifier", IE_RESISTMISSILE, 11, -30, 130, 60 },
	{ "OpenLocksModifier", IE_LOCKPICKING, 11, -30, 130, 60 }, { "FindTrapsModifier", IE_TRAPS, 11, -30, 130, 60 }, { "PickPocketsModifier", IE_PICKPOCKET, 11, -30, 130, 60 },
	{ "FatigueModifier", IE_FATIGUE, 11, -30, 130, 60 }, { "IntoxicationModifier", IE_INTOXICATION, 11, -30, 130, 60 }, { "TrackingModifier", IE_TRACKING, 11, -30, 130, 60 },
	{ "StrengthBonusModifier", IE_STREXTRA, 11, -30, 130, 60 }, { "MoraleBreakModifier", IE_MORALEBREAK, 11, -30, 130, 60 },
	{ "MagicDamageResistanceModifier", IE_MAGICDAMAGERESISTANCE, 11, -30, 130, 60 }, { "StealthModifier", IE_STEALTH, 11, -30, 130, 60 }, { "LevelModifier", IE_LEVEL, 11, 1, 30, 0 },
	{ "SaveVsDeathModifier", IE_SAVEVSDEATH, 2, -10, 10, 20 }, { "SaveVsWandsModifier", IE_SAVEVSWANDS, 2, -10, 10, 20 }, { "SaveVsPolyModifier", IE_SAVEVSPOLY, 2, -10, 10, 20 },
	{ "SaveVsBreathModifier", IE_SAVEVSBREATH, 2, -10, 10, 20 }, { "SaveVsSpellsModifier", IE_SAVEVSSPELL, 2, -10, 10, 20 },
	{ "LoreModifier", IE_LORE, 11, -30, 130, 60 }, { "AlchemyModifier", IE_ALCHEMY, 3, -30, 130, 60 }, { "MiscastMagicModifier", IE_SPELLFAILUREMAGE, 9, -30, 130, 60 },
	{ "MiscastMagicModifier", IE_SPELLFAILUREPRIEST, 9, -30, 130, 60 }, { "SpellDurationModifier", IE_SPELLDURATIONMODMAGE, 3, -30, 130, 60 },
	{ "AttacksPerRoundModifier", IE_NUMBEROFATTACKS, 3, -12, 12, 10 }, { "AttacksPerRoundModifier", IE_NUMBEROFATTACKS, 1, -12, 12, 10 },
};

// Inputs 7451, seed 7451, 600 times: row of numberOpcodes, kind, amount and base stat within its limits, OpcodeTime, then 0..2 more effects of the opcode that are in the list already, both with an amount of
// -5..5 and the kind 0. A StrengthBonusModifier that would change the base has the timing 9 (D1029). The lines of OpcodeSteps.
static void NumberOpcodes(VectorFile& file, const std::string& game)
{
	const OpcodePeople people = OpcodeWorld(game);
	Actor* who = people.who;
	const SavedPerson start(who);
	Section s(file, "opcodes of numbers in " + game);
	Seed(7451);
	Inputs in { 7451 };
	for (int n = 0; n < 600; ++n) {
		start.Restore();
		const NumberOpcode& row = numberOpcodes[in.pick(0, int(numberOpcodes.size()) - 1)];
		const int kind = in.pick(0, row.kinds);
		const int amount = in.pick(row.least, row.most);
		const int base = in.pick(0, row.base);
		OpcodeTime time(in);
		const int others = in.pick(0, 2);
		const int amounts[] = { in.pick(-5, 5), in.pick(-5, 5) };
		const int opcode = OpcodeNumber(row.name);
		if (opcode < 0) continue;
		if (row.base) Put(who, { { row.stat, base } });
		if (row.stat == IE_STREXTRA && time.IsPermanent()) time.timing = FX_DURATION_INSTANT_PERMANENT_AFTER_BONUSES;
		const SavedPerson before(who);
		for (int i = 0; i < others; ++i) InList(who, opcode, amounts[i], 0);
		OpcodeSteps(s, n, AddedBy(people.other, who, OpcodeEffect(opcode, amount, kind, time.timing, time.duration)), before);
	}
}

static const std::vector<std::pair<const char*, int>> abilityOpcodes = {
	{ "StrengthModifier", IE_STR }, { "DexterityModifier", IE_DEX }, { "ConstitutionModifier", IE_CON }, { "IntelligenceModifier", IE_INT }, { "WisdomModifier", IE_WIS }, { "CharismaModifier", IE_CHR },
};

// Inputs 7461, seed 7461, 400 times: ability 0..5, kind 0..2, amounts -6..8, 1..25 and 30..150 for these kinds, all abilities 10..20, OpcodeTime, whether it has dice 0..2 (0 has them: the kind 3 for dexterity, and in PST
// 0..2 dice with 0..6 sides for a charisma of 0 with the kind 0), then 0..2 more effects in the list with amounts of -1..3. These have the same opcode, but in IWD2 those of the next two abilities (D1022). The kind 3 of the
// strength is not here (D1021), nor the charisma of a spell in PST (D1034). 100 hit points, so that nobody dies of a lower constitution. The lines of OpcodeSteps.
static void AbilityOpcodes(VectorFile& file, const std::string& game)
{
	const OpcodePeople people = OpcodeWorld(game);
	Actor* who = people.who;
	const SavedPerson start(who);
	Section s(file, "opcodes of abilities in " + game);
	Seed(7461);
	Inputs in { 7461 };
	for (int n = 0; n < 400; ++n) {
		start.Restore();
		const int which = in.pick(0, 5);
		int kind = in.pick(0, 2);
		const int amounts[] = { in.pick(-6, 8), in.pick(1, 25), in.pick(30, 150) };
		int amount = amounts[kind];
		for (const auto& ability : abilityOpcodes) Put(who, { { ability.second, in.pick(10, 20) } });
		Put(who, { { IE_HITPOINTS, 100 }, { IE_MAXHITPOINTS, 100 } });
		const OpcodeTime time(in);
		const bool isDiced = in.pick(0, 2) == 0;
		const int thrown = in.pick(0, 2);
		const int sides = in.pick(0, 6);
		const int others = in.pick(0, 2);
		const int more[] = { in.pick(-1, 3), in.pick(-1, 3) };
		const int stat = abilityOpcodes[which].second;
		const bool hasDice = isDiced && stat == IE_CHR && game == "pst";
		if (isDiced && stat == IE_DEX) kind = 3;
		if (hasDice) kind = amount = 0;
		const SavedPerson before(who);
		for (int i = 0; i < others; ++i) InList(who, OpcodeNumber(abilityOpcodes[game == "iwd2" ? (which + 1 + i) % 6 : which].first), more[i], 0);
		auto fx = OpcodeEffect(OpcodeNumber(abilityOpcodes[which].first), amount, kind, time.timing, time.duration);
		if (hasDice) {
			fx->DiceThrown = thrown;
			fx->DiceSides = sides;
		}
		OpcodeSteps(s, n, AddedBy(people.other, who, std::move(fx)), before);
	}
}

// Inputs 7471, seed 7471, 500 times: natural armor -5..15, base to hit 12..25, what he has 0..3 (nothing, a dagger in the other hand, a dagger, a weapon for two hands, all in use and without effects), then twice an effect: opcode 0..7 of "names", kind up to
// its highest one, amounts -6..6, 0..20 for the kind 16 and for a fixed chance to hit, and 0..150 for a percentage of it, OpcodeTime, is_variable 0..2 (1 for armor if 0). There is a mark in the list (Protection:Creature), so
// that the place shows. No base to hit below 0 and no percentage below 0 (D1031), and the weapon in use is that of the first slot (D1039). The lines of OpcodeSteps with two results, "-" for a name that the game does not have.
static void ArmorOpcodes(VectorFile& file, const std::string& game)
{
	const OpcodePeople people = OpcodeWorld(game);
	Actor* who = people.who;
	const SavedPerson start(who);
	const std::vector<std::pair<const char*, int>> names {
		{ "ACVsDamageTypeModifier", 16 }, { "ACVsDamageTypeModifier2", 16 }, { "ACVsDamageTypeModifier", 16 }, { "ACVsDamageTypeModifier2", 16 },
		{ "ToHitModifier", 4 }, { "ToHitModifier", 4 }, { "DamageBonusModifier", 14 }, { "DamageBonusModifier2", 14 },
	};
	const std::vector<std::pair<const char*, const char*>> gear { { "-", "-" }, { "s0:wdagger", "-" }, { "w0:wdagger", "w0" }, { "w0:wtwohan", "w0" } };
	Section s(file, "opcodes of armor and hitting in " + game);
	Seed(7471);
	Inputs in { 7471 };
	for (int n = 0; n < 500; ++n) {
		start.Restore();
		const int natural = in.pick(-5, 15);
		const int hit = in.pick(12, 25);
		const auto& worn = gear[in.pick(0, 3)];
		WearAndHold(who, worn.first, worn.second);
		who->AC.SetNatural(natural);
		who->ToHit.SetBase(hit);
		who->RefreshEffects();
		Events();
		const SavedPerson before(who);
		InList(who, MARK, 0, 0);
		std::string results;
		for (int i = 0; i < 2; ++i) {
			const int which = in.pick(0, 7);
			// half of the armor is natural or for all damage
			const int drawn = in.pick(0, names[which].second);
			const int plain = in.pick(0, 3);
			const int kind = which < 4 && plain < 2 ? 16 * plain : drawn;
			const int small = in.pick(-6, 6);
			const int fixed = in.pick(0, 20);
			const int percentage = in.pick(0, 150);
			const OpcodeTime time(in);
			const bool isVariable = in.pick(0, 2) == 0 && which < 4;
			const bool isHit = which == 4 || which == 5;
			const int opcode = OpcodeNumber(names[which].first);
			if (i) results += ",";
			if (opcode < 0) {
				results += "-";
				continue;
			}
			auto fx = OpcodeEffect(opcode, isHit && kind == MOD_PERCENT ? percentage : kind == 16 || (isHit && kind == MOD_ABSOLUTE) ? fixed : small, kind, time.timing, time.duration);
			fx->IsVariable = isVariable;
			results += AddedBy(people.other, who, std::move(fx));
		}
		OpcodeSteps(s, n, results, before);
	}
}

// Inputs 7481, seed 7481, 500 times: opcode 0..5 (0 to 2 the hit points, 3 luck, else morale), kind 0..6 for the hit points, else 0..2, amounts -8..20, 30..90 and 50..150 for the hit points (the kinds 0 and 3, 1 and 4, others),
// -10..10 for the rest, state 0..9 (dead, frozen, petrified, in flames, berserk, 5 has 0 hit points), 0..1 (1 is an enemy, whose morale counts in PST), morale 0..20, OpcodeTime, whether it has dice 0..2 (0 has them, not the
// morale: 0..2 dice with 0..6 sides, luck then has the kind and amount 0), then 0..2 more effects of the opcode in the list, both with the kind 0..1 (1 is 3), amount -5..10, first_apply 0..1 and is_variable 0..1.
// Nobody dies of it. The lines of OpcodeSteps.
static void PointOpcodes(VectorFile& file, const std::string& game)
{
	const OpcodePeople people = OpcodeWorld(game);
	Actor* who = people.who;
	const SavedPerson start(who);
	Section s(file, "opcodes of hit points, luck and morale in " + game);
	Seed(7481);
	Inputs in { 7481 };
	for (int n = 0; n < 500; ++n) {
		start.Restore();
		const int which = in.pick(0, 5);
		int kind = in.pick(0, which < 3 ? 6 : 2);
		const int added = in.pick(-8, 20);
		const int fixed = in.pick(30, 90);
		const int percentage = in.pick(50, 150);
		const int small = in.pick(-10, 10);
		const int state = in.pick(0, 9);
		const bool isEnemy = in.pick(0, 1);
		const int morale = in.pick(0, 20);
		const OpcodeTime time(in);
		const bool hasDice = in.pick(0, 2) == 0 && which < 4;
		const int thrown = in.pick(0, 2);
		const int sides = in.pick(0, 6);
		int amount = which > 2 ? small : kind % 3 == 0 ? added : kind % 3 == 1 ? fixed : percentage;
		if (hasDice && which == 3) kind = amount = 0;
		const int64_t states[] = { STATE_DEAD, STATE_FROZEN, STATE_PETRIFIED, STATE_FLAME, STATE_BERSERK };
		if (state < 5) Put(who, { { IE_STATE_ID, states[state] } });
		if (state == 5) Put(who, { { IE_HITPOINTS, 0 } });
		if (isEnemy) Put(who, { { IE_EA, EA_ENEMY } });
		Put(who, { { IE_MORALE, morale } });
		const SavedPerson before(who);
		const int opcode = OpcodeNumber(which < 3 ? "MaximumHPModifier" : which == 3 ? "LuckModifier" : "MoraleModifier");
		const int others = in.pick(0, 2);
		for (int i = 0; i < 2; ++i) {
			const int otherKind = 3 * in.pick(0, 1);
			const int otherAmount = in.pick(-5, 10);
			const int isFirst = in.pick(0, 1);
			const int isVariable = in.pick(0, 1);
			if (i < others) InList(who, opcode, otherAmount, otherKind, isFirst, isVariable);
		}
		auto fx = OpcodeEffect(opcode, amount, kind, time.timing, time.duration);
		if (hasDice) {
			fx->DiceThrown = thrown;
			fx->DiceSides = sides;
		}
		OpcodeSteps(s, n, AddedBy(people.other, who, std::move(fx)), before);
	}
}

// Inputs 7491, seed 7491, 400 times: twice a name of "names" (one that the game does not have is left out), parameter 1 0..11, parameter 2 0..3 and OpcodeTime. No level below 0 (D1042). The lines of OpcodeSteps with two results.
static void ListedOpcodes(VectorFile& file, const std::string& game)
{
	const OpcodePeople people = OpcodeWorld(game);
	Actor* who = people.who;
	const SavedPerson start(who);
	const std::vector<const char*> names {
		"ACVsCreatureType", "AnimationOverrideData", "CantUseItem", "CantUseItemType", "CastSpellOnCriticalHit", "CastSpellOnCriticalMiss", "ChangeCritical", "CriticalMissModifier", "DamageVsCreature", "DisableRest",
		"EnchantmentBonus", "EnchantmentVsCreatureType", "HLA", "IgnoreReputationBreakingPoint", "MinimumBaseStats", "Protection:Animation", "Protection:Creature", "SaveVsSchoolModifier", "SetMeleeEffect", "SetRangedEffect",
		"SpellFocus", "SpellResistance", "ToHitVsCreature", "Protection:Projectile", "Protection:Opcode", "Protection:Opcode2", "Protection:SpellLevel", "Protection:SpellLevel", "Protection:SpellLevel",
	};
	Section s(file, "opcodes that stay in the list in " + game);
	Seed(7491);
	Inputs in { 7491 };
	for (int n = 0; n < 400; ++n) {
		start.Restore();
		const SavedPerson before(who);
		std::string results;
		for (int i = 0; i < 2; ++i) {
			const int opcode = OpcodeNumber(names[in.pick(0, int(names.size()) - 1)]);
			const int first = in.pick(0, 11);
			const int second = in.pick(0, 3);
			const OpcodeTime time(in);
			if (i) results += ",";
			results += opcode < 0 ? "-" : AddedBy(people.other, who, OpcodeEffect(opcode, first, second, time.timing, time.duration));
		}
		OpcodeSteps(s, n, results, before);
	}
}

// ---- slice 2: states (T755 to T759) ----

static int StaysInList(Scriptable*, Actor*, Effect*) { return FX_APPLIED; }

static const std::vector<const char*> eyeOpcodes { "EyeOfTheMind", "EyeOfTheSword", "EyeOfTheMage", "EyeOfVenom", "EyeOfTheSpirit", "EyeOfFortitude", "EyeOfStone" };

static void StayInList(const std::vector<const char*>& names)
{
	for (const char* name : names) {
		const int number = OpcodeNumber(name);
		if (number < 0) continue;
		auto& opcode = Globals::Get().Opcodes[number];
		opcode = EffectDesc(opcode.Name, StaysInList, opcode.Flags, opcode.opcode);
	}
}

// What the repository does not have for the games, as C++ ends without them: the actions of a panic (tests/resources/state/orders), and for BG2 EE the numbers of the classes (tests/resources/effects/ee)
static Files StateFiles(const std::string& game)
{
	Files files;
	const std::string folder = game == "bg2ee" ? "gemrb/tests/resources/effects/ee" : "gemrb/tests/resources/state/orders";
	for (const char* end : { ".ids", ".2da" }) {
		for (const auto& path : FilesIn(folder, end)) files[path.substr(path.rfind('/') + 1)] = ReadAll(RepoPath(path));
	}
	return files;
}

// OpcodeWorld with the StateFiles, where the opcodes that these handlers only add or take away do nothing themselves and stay in the list: their handlers belong to later slices and stages
static OpcodePeople StateWorld(const std::string& game)
{
	const OpcodePeople people = OpcodeWorld(game, StateFiles(game));
	StayInList({ "Icon:Display", "AnimationStateChange", "State:HoldNoIcon" });
	StayInList(eyeOpcodes);
	return people;
}

// What Restore does not give back: awake, no change of the colors, no cast that is cut off, selected or not
static void Prepared(Actor* who, bool isSelected = false)
{
	who->SetStance(IE_ANI_AWAKE);
	who->InterruptCasting = false;
	core->GetGame()->SelectActor(who, isSelected, SELECT_QUIET);
	CharAnimations* avatar = (who->*Get(AnimsOf())).get();
	if (!avatar) Fail(__LINE__);
	avatar->GlobalColorMod = RGBModifier {};
}

static std::string StatOf(const Actor* who, int stat)
{
	return fmt::format("{}/{}", int32_t(who->BaseStats[stat]), int32_t(who->Modified[stat]));
}

// "; slot in use, stance", then only if so: "selected", "cut off", "flashes kind speed phase color"
static std::string StateMore(const Actor* who)
{
	std::string text = fmt::format("; slot {} stance {}", who->inventory.GetEquipped(), int(who->GetStance()));
	if (who->IsSelected()) text += " selected";
	if (who->InterruptCasting) text += " cut off";
	const auto& change = (who->*Get(AnimsOf()))->GlobalColorMod;
	if (change.type != RGBModifier::NONE) text += fmt::format(" flashes {} {} {} {:08x}", int(change.type), change.speed, change.phase, change.rgb.Packed());
	return text;
}

static std::string OrdersMore(const Actor* who) { return StateMore(who) + " orders " + Orders(who); }

// The highest kind and the bit of the state, 0 for one without
struct StateOpcode {
	const char* name;
	int kinds;
	int64_t bit;
};

static const std::vector<StateOpcode> stateOpcodes = {
	{ "State:Berserk", 3, STATE_BERSERK }, { "State:Berserk", 3, STATE_BERSERK }, { "State:Invisible", 3, STATE_INVISIBLE }, { "State:Invisible", 3, STATE_INVIS2 }, { "State:Silenced", 0, STATE_SILENCED },
	{ "State:Blind", 1, STATE_BLIND }, { "State:Blind", 1, STATE_BLIND }, { "State:Feeblemind", 0, STATE_FEEBLE }, { "State:Deafness", 0, 0 }, { "State:Blur", 0, STATE_BLUR },
	{ "State:Infravision", 0, STATE_INFRA }, { "State:Nondetection", 0, STATE_NONDET },
};

// Inputs 7501, seed 7501, 500 times: row of stateOpcodes, its kind, whether the target is the neutral one 0..3 (0 is), what it has 0..2 (nothing, a dagger in use, a bow in use and a dagger), state 0..5 (0 dead, 1 and 2 the state of the opcode),
// hit points 0..3 (20, 40, 80, 120 of 200), OpcodeTime, then 0..2 more effects of the opcode in the list, both with a kind. An invisibility or a blindness that would change the base has the timing 9 (D1029, D1037), no blindness in
// the enhanced editions has a die (D1024), and no blur in PST has a source (D1034). The lines of OpcodeSteps with StateMore.
static void StateOpcodes(VectorFile& file, const std::string& game)
{
	const OpcodePeople people = StateWorld(game);
	for (Actor* one : { people.who, people.neutral }) Put(one, { { IE_MAXHITPOINTS, 200 } });
	const SavedPerson member(people.who);
	const SavedPerson stranger(people.neutral);
	const std::vector<std::pair<const char*, const char*>> gear { { "-", "-" }, { "w0:wdagger", "w0" }, { "w0:wbow w1:wdagger q0:warrow", "w0" } };
	Section s(file, "opcodes of states in " + game);
	Seed(7501);
	Inputs in { 7501 };
	for (int n = 0; n < 500; ++n) {
		const StateOpcode& row = stateOpcodes[in.pick(0, int(stateOpcodes.size()) - 1)];
		const int kind = in.pick(0, row.kinds);
		const SavedPerson& start = in.pick(0, 3) ? member : stranger;
		Actor* who = start.who;
		const auto& worn = gear[in.pick(0, 2)];
		const int state = in.pick(0, 5);
		const int points = std::vector<int> { 20, 40, 80, 120 }[in.pick(0, 3)];
		OpcodeTime time(in);
		const int others = in.pick(0, 2);
		const int kinds[] = { in.pick(0, row.kinds), in.pick(0, row.kinds) };
		const int opcode = OpcodeNumber(row.name);
		if (opcode < 0) Fail(__LINE__);
		start.Restore();
		Prepared(who);
		WearAndHold(who, worn.first, worn.second);
		Put(who, { { IE_HITPOINTS, points }, { IE_STATE_ID, state == 0 ? STATE_DEAD : state < 3 ? row.bit : 0 } });
		const std::string name = row.name;
		if ((name == "State:Invisible" || name == "State:Blind") && time.IsPermanent()) time.timing = FX_DURATION_INSTANT_PERMANENT_AFTER_BONUSES;
		Events();
		const SavedPerson before(who);
		for (int i = 0; i < others; ++i) InList(who, opcode, 0, kinds[i]);
		OpcodeSteps(s, n, AddedBy(people.other, who, OpcodeEffect(opcode, 0, kind, time.timing, time.duration)), before, StateMore);
	}
}

// Each opcode of "names" that the game has, with each of what keeps somebody from a state: "opcode protection added result known OpcodeFacts StateMore". Seed 7502, timing 9 (a sleep: timing 0 and length 10, D1040), the kind 0, by the enemy. known: the spells of the eyes
// (spin126 to spin132, all known before) that are left.
// The protections: nothing, dead, a cutscene, the spell states 34, 1, 29 and 55 (blood rage, protection from evil, free action, aegis), then the seven eyes with their effect twice and their bit in the base.
static void Protections(VectorFile& file, const std::string& game)
{
	const OpcodePeople people = StateWorld(game);
	Actor* who = people.who;
	const SavedPerson start(who);
	Section s(file, "what keeps somebody from a state in " + game);
	Seed(7502);
	for (const char* name : { "State:Berserk", "State:Charmed", "ControlCreature", "State:Hasted", "State:Invisible", "State:Panic", "State:Silenced", "State:Helpless", "State:Slowed", "State:Stun", "State:Blur", "State:Blind",
							  "State:Feeblemind", "State:Deafness" }) {
		const int opcode = OpcodeNumber(name);
		if (opcode < 0) continue;
		for (int protection = 0; protection < 14; ++protection) {
			start.Restore();
			Prepared(who);
			CRESpellMemorization* page = who->spellbook.GetSpellMemorization(0, 0);
			page->knownSpells.clear();
			for (int eye = 0; eye < 7; ++eye) {
				auto known = MakeHolder<CREKnownSpell>();
				known->SpellResRef = ResRef(fmt::format("spin{}", 126 + eye));
				page->knownSpells.push_back(std::move(known));
			}
			if (protection == 1) Put(who, { { IE_STATE_ID, STATE_DEAD } });
			if (protection == 2) core->GetGameControl()->SetScreenFlags(ScreenFlags::Cutscene, BitOp::OR);
			if (protection > 2 && protection < 7) who->SetSpellState(std::vector<int> { SS_BLOODRAGE, SS_PROTFROMEVIL, SS_FREEACTION, SS_AEGIS }[protection - 3]);
			if (protection > 6) Put(who, { { IE_EXTSTATE_ID, EXTSTATE_EYE_MIND << (protection - 7) } });
			Events();
			const SavedPerson before(who);
			const int eyes = protection > 6 ? OpcodeNumber(eyeOpcodes[protection - 7]) : -1;
			for (int i = 0; i < 2 && eyes >= 0; ++i) InList(who, eyes, 0, 0);
			const bool isSleep = std::string(name) == "State:Helpless";
			const std::string result = AddedBy(people.other, who, OpcodeEffect(opcode, 0, 0, isSleep ? FX_DURATION_INSTANT_LIMITED : FX_DURATION_INSTANT_PERMANENT_AFTER_BONUSES, isSleep ? 10 : 0));
			core->GetGameControl()->SetScreenFlags(ScreenFlags::Cutscene, BitOp::NAND);
			std::string known;
			for (const auto& spell : page->knownSpells) known += spell->SpellResRef.c_str() + 6;
			s.Line("{} {} added {} {} {}{}", opcode, protection, result, known.empty() ? "-" : known, OpcodeFacts(before), StateMore(who));
		}
	}
}

// Inputs 7511, seed 7511, 500 times: ControlCreature (if the game has it) or State:Charmed 0..1, kind 0..13 (0 to 6, 1000 to 1006), a neutral target or a member 0..1, caster 0..3 (a member, an enemy, a door, nobody), general 0..3 (1 the
// one of the target, 2 another one, else any), an action that waits 0..2 (0 has one), OpcodeTime, then 0..2 older ones in the list, both with a kind and with the dice and sides (enemy, member) 0..1. The older ones stay if the new one has
// no end, else they end later than all newer ones, and never in the same refresh: when an older one ends first, D1036 is seen. For the same reason there are none next to one that has a delay. The lines of OpcodeSteps with clean ups.
static void CharmOpcodes(VectorFile& file, const std::string& game)
{
	const OpcodePeople people = StateWorld(game);
	for (Actor* one : { people.who, people.neutral }) Put(one, { { IE_GENERAL, 1 } });
	const SavedPerson member(people.who);
	const SavedPerson stranger(people.neutral);
	Actor* friendly = AddMember(people.who->GetCurrentArea(), Point(680, 900));
	Events();
	Scriptable* const casters[] = { friendly, people.other, people.who->GetCurrentArea()->TMap->GetDoor(size_t(0)), nullptr };
	const auto kindOf = [&](int number) { return number < 7 ? number : 993 + number; };
	Section s(file, "opcodes of charms in " + game);
	Seed(7511);
	Inputs in { 7511 };
	for (int n = 0; n < 500; ++n) {
		const int control = OpcodeNumber("ControlCreature");
		const int opcode = in.pick(0, 1) == 0 && control >= 0 ? control : OpcodeNumber("State:Charmed");
		const int kind = kindOf(in.pick(0, 13));
		const SavedPerson& start = in.pick(0, 1) ? member : stranger;
		Actor* who = start.who;
		Scriptable* caster = casters[in.pick(0, 3)];
		const int general = in.pick(0, 3);
		const bool waits = in.pick(0, 2) == 0;
		const OpcodeTime time(in);
		int others = in.pick(0, 2);
		start.Restore();
		Prepared(who);
		if (waits) who->AddActionInFront(MakeOrder(63, 0, Point(), false));
		const SavedPerson before(who);
		const bool hasEnd = time.timing == FX_DURATION_INSTANT_LIMITED;
		if (time.timing == FX_DURATION_DELAY_PERMANENT || time.timing == FX_DURATION_AFTER_EXPIRES) others = 0;
		const ieDword end = EFFECT_TIME + 15 * time.duration;
		const ieDword next = end <= EFFECT_TIME + 60 ? EFFECT_TIME + 61 : end + 1;
		for (int i = 0; i < 2; ++i) {
			const int otherKind = kindOf(in.pick(0, 13));
			const int isEnemy = in.pick(0, 1);
			const int isMember = in.pick(0, 1);
			if (i >= others) continue;
			auto fx = OpcodeEffect(opcode, 0, otherKind, hasEnd ? FX_DURATION_ABSOLUTE : FX_DURATION_INSTANT_PERMANENT_AFTER_BONUSES, hasEnd ? next + others - 1 - i : 0);
			fx->DiceThrown = isEnemy;
			fx->DiceSides = isMember;
			who->fxqueue.AddEffect(std::move(fx));
		}
		OpcodeSteps(s, n, AddedBy(caster, who, OpcodeEffect(opcode, general == 1 ? 1 : general == 2 ? 2 : 0, kind, time.timing, time.duration)), before, StateMore, true);
	}
}

// Inputs 7521, seed 7521, 400 times: haste or slowness 0..1, kind 0..3, OpcodeTime, 0..2 more effects in the list, both haste or slowness 0..1 with the kind 0..3, protection 0..7 (0 and 1 are the spell states of free action and aegis), base state
// 0..4 (0 hasted, 1 slowed), improved haste of the base -1..1, icons in the list 0..2 (hasted, slowed, none). Movement rate 9, 2 attacks, both speeds 3. A permanent one has the timing 9 (D1035, D1038). The lines of OpcodeSteps.
static void SpeedOpcodes(VectorFile& file, const std::string& game)
{
	const OpcodePeople people = StateWorld(game);
	Actor* who = people.who;
	Put(who, { { IE_MOVEMENTRATE, 9 }, { IE_NUMBEROFATTACKS, 2 }, { IE_PHYSICALSPEED, 3 }, { IE_MENTALSPEED, 3 } });
	const SavedPerson start(who);
	const int opcodes[] = { OpcodeNumber("State:Hasted"), OpcodeNumber("State:Slowed") };
	const int icon = OpcodeNumber("Icon:Display");
	Section s(file, "opcodes of haste and slowness in " + game);
	Seed(7521);
	Inputs in { 7521 };
	for (int n = 0; n < 400; ++n) {
		const int which = in.pick(0, 1);
		const int kind = in.pick(0, 3);
		OpcodeTime time(in);
		const int others = in.pick(0, 2);
		const int names[] = { in.pick(0, 1), in.pick(0, 1) };
		const int kinds[] = { in.pick(0, 3), in.pick(0, 3) };
		const int protection = in.pick(0, 7);
		const int state = in.pick(0, 4);
		const int improved = in.pick(-1, 1);
		const int shown = in.pick(0, 2);
		start.Restore();
		Prepared(who);
		if (state < 2) Put(who, { { IE_STATE_ID, state ? STATE_SLOWED : STATE_HASTED }, { IE_IMPROVEDHASTE, state ? 0 : improved } });
		if (protection < 2) who->SetSpellState(protection ? SS_AEGIS : SS_FREEACTION);
		if (time.IsPermanent()) time.timing = FX_DURATION_INSTANT_PERMANENT_AFTER_BONUSES;
		const SavedPerson before(who);
		for (int i = 0; i < others; ++i) InList(who, opcodes[names[i]], 0, kinds[i]);
		if (shown < 2) InList(who, icon, 0, ieDword(shown ? PI::SLOWED : PI::HASTED));
		OpcodeSteps(s, n, AddedBy(people.other, who, OpcodeEffect(opcodes[which], 0, kind, time.timing, time.duration)), before);
	}
}

// Inputs 7531, seed 7531, 500 times: opcode 0..3 (0 and 1 panic, State:Helpless, State:Sleep, which not all games have), race 1..4, kind 0..1, is_variable 0..1, a neutral target or a member 0..1, caster 0..2 (an enemy, a door, nobody),
// OpcodeTime, 0..1 more of the opcode in the list, its ticks 0..2 (0 begins a round, else 7 later), the running action 0..2 (none, one of a panic, another one), selected 0..1, state 0..4 (dead, silenced, else none). Every sleep
// has the timing 0, as the others have no end (D1040). The lines of OpcodeSteps with OrdersMore.
static void SleepOpcodes(VectorFile& file, const std::string& game)
{
	const OpcodePeople people = StateWorld(game);
	const SavedPerson member(people.who);
	const SavedPerson stranger(people.neutral);
	Scriptable* const casters[] = { people.other, people.who->GetCurrentArea()->TMap->GetDoor(size_t(0)), nullptr };
	Section s(file, "opcodes of sleep and panic in " + game);
	Seed(7531);
	Inputs in { 7531 };
	for (int n = 0; n < 500; ++n) {
		const int which = in.pick(0, 3);
		const int race = in.pick(1, 4);
		const int kind = in.pick(0, 1);
		const int isVariable = in.pick(0, 1);
		const SavedPerson& start = in.pick(0, 1) ? member : stranger;
		Actor* who = start.who;
		Scriptable* caster = casters[in.pick(0, 2)];
		const int timing = in.pick(0, 5);
		const int length = in.pick(1, 6);
		const bool hasOther = in.pick(0, 1);
		const int ticks = in.pick(0, 2);
		const int running = in.pick(0, 2);
		const bool isSelected = in.pick(0, 1);
		const int state = in.pick(0, 4);
		const int opcode = OpcodeNumber(which < 2 ? "State:Panic" : which == 2 ? "State:Helpless" : "State:Sleep");
		if (opcode < 0) continue;
		start.Restore();
		Prepared(who, isSelected && who == people.who);
		Put(who, { { IE_RACE, race } });
		if (state < 2) Put(who, { { IE_STATE_ID, state ? STATE_SILENCED : STATE_DEAD } });
		who->Ticks = 3 * core->Time.round_size + (ticks ? 7 : 0);
		if (running) {
			auto order = MakeOrder(63, 0, Point(), false);
			order->int2Parameter = running == 1;
			who->*Get(RunningAction()) = order;
		}
		Events();
		const SavedPerson before(who);
		if (hasOther) InList(who, opcode, 0, 0);
		const bool isDated = which > 1 || timing == 0 || timing == 4;
		const int timings[] = { FX_DURATION_INSTANT_LIMITED, FX_DURATION_INSTANT_PERMANENT, FX_DURATION_INSTANT_WHILE_EQUIPPED, FX_DURATION_INSTANT_PERMANENT_AFTER_BONUSES, FX_DURATION_DELAY_PERMANENT, FX_DURATION_AFTER_EXPIRES };
		auto fx = OpcodeEffect(opcode, 0, kind, which > 1 ? FX_DURATION_INSTANT_LIMITED : timings[timing], isDated ? length : timing == 5 ? EFFECT_TIME + length : 0);
		fx->IsVariable = isVariable;
		OpcodeSteps(s, n, AddedBy(caster, who, std::move(fx)), before, OrdersMore);
	}
}

// The opcode that sets the state ("" for one of a later slice), the bit in the base (0 for none) and the icon that the cure takes away (0 for none)
struct CureOpcode {
	const char* name;
	const char* state;
	int64_t bit;
	int icon;
};

static const std::vector<CureOpcode> cureOpcodes = {
	{ "Cure:Sleep", "State:Helpless", STATE_SLEEP | STATE_HELPLESS, int(PI::SLEEP) }, { "Cure:Berserk", "State:Berserk", STATE_BERSERK, 0 }, { "Cure:Defrost", "", STATE_FROZEN, 0 }, { "Cure:Defrost", "", STATE_FROZEN, 0 },
	{ "Cure:Stun", "State:Stun", STATE_STUNNED, int(PI::HELD) }, { "Cure:Invisible", "State:Invisible", STATE_INVISIBLE | STATE_INVIS2 | STATE_PST_INVIS, 0 },
	{ "Cure:Invisible", "State:Invisible", STATE_INVISIBLE | STATE_INVIS2 | STATE_PST_INVIS, 0 }, { "Cure:Silence", "State:Silenced", STATE_SILENCED, 0 }, { "Cure:Blind", "State:Blind", STATE_BLIND, 0 },
	{ "Cure:Feeblemind", "State:Feeblemind", STATE_FEEBLE, int(PI::FEEBLEMIND) }, { "Cure:Infravision", "State:Infravision", STATE_INFRA, 0 }, { "Cure:Nondetection", "State:Nondetection", STATE_NONDET, 0 },
	{ "Cure:Deafness", "State:Deafness", 0, 0 }, { "Cure:Petrification", "", STATE_PETRIFIED, 0 },
};

// Inputs 7541, seed 7541, 500 times: row of cureOpcodes, its state in the base 0..2 (0 without), OpcodeTime, 0..2 effects of its state, its icon 0..1, two rows whose states are in the list too, each 0..2 (0 without), nondetection in the base
// 0..3 (0 has it), a state override 0..5 (0 the flag, 1 the time), hit points 0..2 (0, 5, 40). The icon of haste is always in the list, and with a stun an effect of State:HoldNoIcon. The lines of OpcodeSteps with StateMore.
static void CureOpcodes(VectorFile& file, const std::string& game)
{
	const OpcodePeople people = StateWorld(game);
	Actor* who = people.who;
	const SavedPerson start(who);
	const int icon = OpcodeNumber("Icon:Display");
	Section s(file, "opcodes that cure states in " + game);
	Seed(7541);
	Inputs in { 7541 };
	for (int n = 0; n < 500; ++n) {
		const CureOpcode& row = cureOpcodes[in.pick(0, int(cureOpcodes.size()) - 1)];
		const bool hasBase = in.pick(0, 2);
		const OpcodeTime time(in);
		const int effects = in.pick(0, 2);
		const bool hasIcon = in.pick(0, 1);
		std::vector<const char*> others;
		for (int i = 0; i < 2; ++i) {
			const CureOpcode& other = cureOpcodes[in.pick(0, int(cureOpcodes.size()) - 1)];
			if (in.pick(0, 2)) others.push_back(other.state);
		}
		const bool isHidden = in.pick(0, 3) == 0;
		const int override = in.pick(0, 5);
		const int points = std::vector<int> { 0, 5, 40 }[in.pick(0, 2)];
		const int opcode = OpcodeNumber(row.name);
		if (opcode < 0) Fail(__LINE__);
		start.Restore();
		Prepared(who);
		Put(who, { { IE_STATE_ID, (hasBase ? row.bit : 0) | (isHidden ? STATE_NONDET : 0) }, { IE_HITPOINTS, points } });
		core->GetGame()->StateOverrideFlag = override == 0;
		core->GetGame()->StateOverrideTime = override == 1;
		Events();
		const SavedPerson before(who);
		for (int i = 0; i < effects; ++i) {
			if (*row.state) InList(who, OpcodeNumber(row.state), 0, 0);
		}
		if (std::string(row.name) == "Cure:Stun" && OpcodeNumber("State:HoldNoIcon") >= 0) InList(who, OpcodeNumber("State:HoldNoIcon"), 0, 0);
		if (hasIcon && row.icon) InList(who, icon, 0, row.icon);
		InList(who, icon, 0, int(PI::HASTED));
		for (const char* other : others) {
			if (*other) InList(who, OpcodeNumber(other), 0, 0);
		}
		OpcodeSteps(s, n, AddedBy(people.other, who, OpcodeEffect(opcode, 0, 0, time.timing, time.duration)), before, StateMore);
	}
}

// Somebody petrified with the icon 71 in his list: a member, a stranger who cannot join and one who can. "who result slot in the party, members, script of each slot OpcodeFacts"
static void Petrified(VectorFile& file)
{
	const OpcodePeople people = StateWorld("iwd2");
	Section s(file, "somebody petrified who can join in iwd2", Section::ALL);
	Seed(7542);
	for (int n = 0; n < 3; ++n) {
		Actor* who = n ? people.neutral : people.who;
		Put(who, { { IE_STATE_ID, STATE_PETRIFIED }, { IE_MC_FLAGS, n == 1 ? 0 : MC_EXPORTABLE } });
		for (int slot = 0; slot < MAX_SCRIPTS; ++slot) who->SetScript(ResRef("OLD"), slot, false);
		Events();
		const SavedPerson before(who);
		InList(who, OpcodeNumber("Icon:Display"), 0, int(PI::PETRIFIED));
		const std::string result = AddedBy(people.other, who, OpcodeEffect(OpcodeNumber("Cure:Petrification"), 0, 0, FX_DURATION_INSTANT_PERMANENT, 0));
		std::string scripts;
		for (const auto& script : who->Scripts) scripts += (scripts.empty() ? "" : ",") + (script ? Text(script->GetName()) : std::string("-"));
		s.Line("{} {} {} {} {} {}", n, result, int(who->InParty), core->GetGame()->GetPartySize(false), scripts, OpcodeFacts(before));
		Emptied(who);
	}
}

// ---- slice 3: harm (T760 to T765) ----

// StateWorld where also what a death adds by itself, and the death ward, only stay in the list. The end of the game is asked of the whole party.
static OpcodePeople HarmWorld(const std::string& game)
{
	const OpcodePeople people = StateWorld(game);
	StayInList({ "Cure:Hold", "Cure:CasterHold", "Icon:Remove", "DeathWard" });
	return people;
}

// Somebody new at 700,900 with the hit points 40 of 60, as a death leaves marks that Restore does not take away. The random numbers of the case begin behind him.
static Actor* NewTarget(Map* map, uint64_t seed, const StatValues& stats, bool joins = false)
{
	core->GetGame()->GameTime = EFFECT_TIME;
	Actor* who = joins ? AddMember(map, Point(700, 900)) : AddCreature(map, "protagon", Point(700, 900));
	who->CreateStats();
	// an innocent takes reputation, of which this game has none (D923)
	Put(who, { { IE_CLASS, 2 }, { IE_HITPOINTS, 40 }, { IE_MAXHITPOINTS, 60 } });
	Put(who, stats);
	who->Timers.checkHP = 0;
	who->Timers.checkHPTime = EFFECT_TIME;
	Events();
	Seed(seed);
	return who;
}

// "; stance, flags of the dead (2 and 8), who hit last, kinds of damage, triggers"
static std::string HarmMore(const Actor* who)
{
	return fmt::format("; stance {} flags {:x} hitter {} kinds {:x} triggers {}", int(who->GetStance()), who->GetInternalFlag() & (IF_JUSTDIED | IF_REALLYDIED), IdOrNumber(who->objects.LastHitter), who->LastDamageType, Triggers(who));
}

// Inputs 7551, 300 times, each with the seed 7551 + number: kind of change 0..3, amount -5..45 (also for the kind 3), 0..45 or 0..100 percent (none below 0, D926), kind of damage 0..5 (crushing, fire, cold, poison, magic, stunning; in PST piercing for
// stunning, D1040), dice 0..2 (0 has 1..3 with 1..6 sides), third parameter 0..1, is_variable 0..5 (0, 0, 4, 4, 1, 0x20; 4 only with fists), bits of the saving throw 0..3 (0, 0, no images, no difficulty), caster 0..4 (0 and 1 the member, an enemy,
// a door, nobody), whether he has a fist 0..1, images 0..3 (0 has 2), invulnerable 0..4 (0 is), an enemy as the target 0..1, OpcodeTime. The target is worth 100 points. The result is "result experience of the member, hit points of the member, of the
// enemy", then the lines of OpcodeSteps with HarmMore. Stunning never heals: amounts below 0 are 0, and 10 hit points and the dice are left at most, as it brings a sleep whose end wraps (D1017).
static void DamageOpcodes(VectorFile& file, const std::string& game)
{
	const OpcodePeople people = HarmWorld(game);
	Map* map = people.who->GetCurrentArea();
	Scriptable* const casters[] = { people.who, people.who, people.other, map->TMap->GetDoor(size_t(0)), nullptr };
	const int opcode = OpcodeNumber("Damage");
	if (opcode < 0) Fail(__LINE__);
	Section s(file, "opcodes of damage in " + game);
	Inputs in { 7551 };
	for (int n = 0; n < 300; ++n) {
		const int kind = in.pick(0, 3);
		int added = in.pick(-5, 45);
		int fixed = in.pick(0, 45);
		const int percentage = in.pick(0, 100);
		const int damage = std::vector<int> { DAMAGE_CRUSHING, DAMAGE_FIRE, DAMAGE_COLD, DAMAGE_POISON, DAMAGE_MAGIC, game == "pst" ? DAMAGE_PIERCING : DAMAGE_STUNNING }[in.pick(0, 5)];
		if (damage == DAMAGE_STUNNING) {
			added = std::max(added, 0);
			fixed = std::min(fixed, 10);
		}
		const bool hasDice = in.pick(0, 2) == 0;
		const int thrown = in.pick(1, 3);
		const int sides = in.pick(1, 6);
		const int isTold = in.pick(0, 1);
		const int bits = std::vector<int> { 0, 0, 4, 4, 1, 0x20 }[in.pick(0, 5)];
		const ieDword saves = std::vector<ieDword> { 0, 0, SF_BYPASS_MIRROR_IMAGE, SF_IGNORE_DIFFICULTY }[in.pick(0, 3)];
		Scriptable* caster = casters[in.pick(0, 4)];
		const bool hasFist = in.pick(0, 1);
		const int images = in.pick(0, 3) ? 0 : 2;
		const int invulnerable = in.pick(0, 4) ? 0 : MC_INVULNERABLE;
		const int allegiance = in.pick(0, 1) ? EA_ENEMY : EA_NEUTRAL;
		const OpcodeTime time(in);
		for (Actor* one : { people.who, people.other }) {
			Put(one, { { IE_HITPOINTS, 40 }, { IE_MAXHITPOINTS, 60 }, { IE_XP, 1000 } });
			Wear(one, "-");
			if (!hasFist) (one->inventory.*Get(SlotsOf()))[Inventory::GetFistSlot()] = nullptr;
		}
		Actor* who = NewTarget(map, 7551 + n, { { IE_EA, allegiance }, { IE_MIRRORIMAGES, images }, { IE_MC_FLAGS, invulnerable }, { IE_XPVALUE, 100 } });
		const SavedPerson before(who);
		auto fx = OpcodeEffect(opcode, kind == 1 ? fixed : kind == 2 ? percentage : added, ieDword(damage << 16 | kind), time.timing, time.duration);
		fx->DiceThrown = hasDice ? thrown : 0;
		fx->DiceSides = hasDice ? sides : 0;
		fx->Parameter3 = isTold;
		fx->IsVariable = bits;
		fx->SavingThrowType = saves;
		const std::string result = AddedBy(caster, who, std::move(fx));
		OpcodeSteps(s, n, fmt::format("{} {} {} {}", result, StatOf(people.who, IE_XP), StatOf(people.who, IE_HITPOINTS), StatOf(people.other, IE_HITPOINTS)), before, HarmMore);
		Gone(map, who);
	}
}

// Inputs 7561, 300 times, each with the seed 7561 + number: opcode 0..4 (Death, Death2, Death3, else KillCreatureType; Death for one that the game does not have), kind of death 0..11 (0, 1, 2, 4, 8, 16, 32, 64, 128, 256, 512, 1024), for
// KillCreatureType whether it fits 0..3 (0 does not), the table 0..1 (general, race) and the timing 0..2 (0 with 3 seconds, 1, 7 after 1 tick), no pieces 0..3 (0 has the stat), the eye of the spirit 0..5 (0 has it twice), death ward 0..1 (0 has it),
// a cutscene 0..3 (0 is), the target 0..3 (0 a member whose party is dead, 1 a member, else a stranger), caster 0..3 (the member, an enemy, a door, nobody), an enemy as the target 0..1. The stranger is worth 100 points.
// "number added result OpcodeFacts HarmMore; experience of the member, his triggers, those of the enemy", then "number ticks ..." for refreshes 0, 1, 2 and 3 ticks later, with a clean up behind each.
static void DeathOpcodes(VectorFile& file, const std::string& game)
{
	const OpcodePeople people = HarmWorld(game);
	Map* map = people.who->GetCurrentArea();
	core->GetGame()->SetProtagonistMode(ProtagonistMode::Team);
	Scriptable* const casters[] = { people.who, people.other, map->TMap->GetDoor(size_t(0)), nullptr };
	const std::vector<int> kinds { 0, 1, 2, 4, 8, 16, 32, 64, 128, 256, 512, 1024 };
	Section s(file, "opcodes of death in " + game);
	Inputs in { 7561 };
	for (int n = 0; n < 300; ++n) {
		const int which = in.pick(0, 4);
		const int kind = kinds[in.pick(0, 11)];
		const bool fits = in.pick(0, 3);
		const int table = in.pick(3, 4);
		const int timing = std::vector<int> { FX_DURATION_INSTANT_LIMITED, FX_DURATION_INSTANT_PERMANENT, FX_DURATION_AFTER_EXPIRES }[in.pick(0, 2)];
		const int noPieces = in.pick(0, 3) == 0;
		const bool hasEye = in.pick(0, 5) == 0;
		const bool hasWard = in.pick(0, 1) == 0;
		const bool isCutscene = in.pick(0, 3) == 0;
		const int role = in.pick(0, 3);
		Scriptable* caster = casters[in.pick(0, 3)];
		const int allegiance = in.pick(0, 1) ? EA_ENEMY : EA_NEUTRAL;
		int opcode = OpcodeNumber(which == 0 ? "Death" : which == 1 ? "Death2" : which == 2 ? "Death3" : "KillCreatureType");
		if (opcode < 0) opcode = OpcodeNumber("Death");
		Put(people.who, { { IE_XP, 1000 }, { IE_STATE_ID, role ? 0 : STATE_DEAD } });
		Actor* who = NewTarget(map, 7561 + n, { { IE_GENERAL, 1 }, { IE_RACE, 1 }, { IE_DISABLECHUNKING, noPieces }, { IE_XPVALUE, 100 }, { IE_EXTSTATE_ID, hasEye ? EXTSTATE_EYE_SPIRIT : 0 } }, role < 2);
		if (role > 1) Put(who, { { IE_EA, allegiance } });
		for (Actor* one : { people.who, people.other }) (one->*Get(TriggersOf())).clear();
		const SavedPerson before(who);
		for (int i = 0; i < 2 && hasEye && OpcodeNumber("EyeOfTheSpirit") >= 0; ++i) InList(who, OpcodeNumber("EyeOfTheSpirit"), 0, 0);
		if (hasWard && OpcodeNumber("DeathWard") >= 0) InList(who, OpcodeNumber("DeathWard"), 0, 0);
		if (isCutscene) core->GetGameControl()->SetScreenFlags(ScreenFlags::Cutscene, BitOp::OR);
		auto fx = which < 3 ? OpcodeEffect(opcode, 0, kind, FX_DURATION_INSTANT_PERMANENT, 0) :
				      OpcodeEffect(opcode, fits ? 1 : 2, table, timing, timing == FX_DURATION_INSTANT_LIMITED ? 3 : timing == FX_DURATION_AFTER_EXPIRES ? EFFECT_TIME + 1 : 0);
		const auto facts = [&] { return fmt::format("{}{}; {} {} {}", OpcodeFacts(before), HarmMore(who), StatOf(people.who, IE_XP), Triggers(people.who), Triggers(people.other)); };
		const std::string result = AddedBy(caster, who, std::move(fx));
		s.Line("{} added {} {}", n, result, facts());
		for (int ticks = 0; ticks < 4; ++ticks) {
			core->GetGame()->GameTime = EFFECT_TIME + ticks;
			who->RefreshEffects();
			s.Line("{} {} {}", n, ticks, facts());
			who->fxqueue.Cleanup();
		}
		core->GetGameControl()->SetScreenFlags(ScreenFlags::Cutscene, BitOp::NAND);
		Gone(map, who);
	}
}

// Inputs 7571, 300 times, each with the seed 7571 + number: Cure:Death 0..3 (0 is, else CurrentHPModifier), kind 0..5, the bit 0x10000 0..1, the bit 0x20000 0..3 (0 has it), amounts -20..50, 1..70 and 0..150 percent (none below 0), caster 0..4 (the
// member, an enemy, somebody in ar0110, a door, nobody; the enemy for nobody if it raises, D1153), a dead target 0..1, blood rage 0..4 (0 has it), hit points 1..60, OpcodeTime. The member has a lay on hands of 14, monk 8, cleric 6 levels. The
// target has marks with the timings 2, 9 and 0x1000 in the list. The lines of OpcodeSteps with HarmMore and "area place orientation".
static void HealingOpcodes(VectorFile& file, const std::string& game)
{
	const OpcodePeople people = HarmWorld(game);
	Map* map = people.who->GetCurrentArea();
	Map* other = core->GetGame()->GetMap(ResRef("ar0110"), false);
	if (!other) Fail(__LINE__);
	Isolate(other);
	Actor* away = AddCreature(other, "protagon", Point(400, 400));
	Put(people.who, { { IE_LAYONHANDSAMOUNT, 14 }, { IE_LEVELMONK, 8 }, { IE_LEVELCLERIC, 6 } });
	Events();
	Scriptable* const casters[] = { people.who, people.other, away, map->TMap->GetDoor(size_t(0)), nullptr };
	Section s(file, "opcodes of healing and raising in " + game);
	Inputs in { 7571 };
	for (int n = 0; n < 300; ++n) {
		const bool isCure = in.pick(0, 3) == 0;
		const int kind = in.pick(0, 5);
		const bool raises = in.pick(0, 1);
		const bool ends = in.pick(0, 3) == 0;
		const int added = in.pick(-20, 50);
		const int fixed = in.pick(1, 70);
		const int percentage = in.pick(0, 150);
		int which = in.pick(0, 4);
		if (which == 4 && (isCure || raises)) which = 1;
		const bool isDead = in.pick(0, 1);
		const bool isRaging = in.pick(0, 4) == 0;
		const int points = in.pick(1, 60);
		const OpcodeTime time(in);
		Actor* who = NewTarget(map, 7571 + n, { { IE_HITPOINTS, points } });
		if (isDead) {
			who->Die(nullptr);
			Put(who, { { IE_STATE_ID, STATE_DEAD }, { IE_HITPOINTS, 0 } });
			(who->*Get(TriggersOf())).clear();
			Events();
			Seed(7571 + n);
		}
		if (isRaging) who->SetSpellState(SS_BLOODRAGE);
		const SavedPerson before(who);
		InList(who, MARK, 1, 0);
		who->fxqueue.AddEffect(OpcodeEffect(MARK, 2, 0, FX_DURATION_INSTANT_WHILE_EQUIPPED, 0));
		who->fxqueue.AddEffect(OpcodeEffect(MARK, 3, 0, FX_DURATION_ABSOLUTE, EFFECT_TIME + 1000));
		const ieDword second = ieDword(kind) | (raises ? 0x10000 : 0) | (ends ? 0x20000 : 0);
		auto fx = OpcodeEffect(OpcodeNumber(isCure ? "Cure:Death" : "CurrentHPModifier"), kind == 1 ? fixed : kind == 2 ? percentage : added, second, time.timing, time.duration);
		OpcodeSteps(s, n, AddedBy(casters[which], who, std::move(fx)), before, [](const Actor* one) {
			return fmt::format("{} {} {} {}", HarmMore(one), Text(one->GetCurrentArea()->GetScriptRef()), Str(one->Pos), int(one->GetOrientation()));
		});
		Gone(who->GetCurrentArea(), who);
	}
}

// Inputs 7581, 120 times, each with the seed 7581 + number: 1..2 poisons, each with the kind 0..8 (the second one another kind, as two equal ones are D1026), amount 0..5, third parameter 0..3, frequency 0..3, timing 0..3 (0 and 1 are 0 with 2..60
// seconds, 9, 1; a percentage always ends, D1020, and the kind 8 has the timing 9 instead of 1, D1029) and icon 0..2 (0 has 20). Then 0..3 (0 haste, 1 slowness in the list), caster 0..2 (the member, an enemy, nobody), ticks of a step 0..5 (1, 7, 15, 90,
// 105, 180), the cure of poison 0..3 (0 has it). 500 hit points. "number added results OpcodeFacts HarmMore", then "number time ..." for 40 refreshes at multiples of the step, with a clean up behind each and without the triggers of the last one. The cure
// comes in front of the 20th.
static void PoisonOpcodes(VectorFile& file, const std::string& game)
{
	const OpcodePeople people = HarmWorld(game);
	Map* map = people.who->GetCurrentArea();
	Scriptable* const casters[] = { people.who, people.other, nullptr };
	const int opcode = OpcodeNumber("State:Poisoned");
	if (opcode < 0) Fail(__LINE__);
	Section s(file, "opcodes of poison in " + game);
	Inputs in { 7581 };
	for (int n = 0; n < 120; ++n) {
		const int count = in.pick(1, 2);
		const int firstKind = in.pick(0, 8);
		const int otherKind = (firstKind + in.pick(1, 8)) % 9;
		std::vector<std::unique_ptr<Effect>> poisons;
		for (const int kind : { firstKind, otherKind }) {
			const int amount = in.pick(0, 5);
			const int third = in.pick(0, 3);
			const int frequency = in.pick(0, 3);
			int timing = std::vector<int> { FX_DURATION_INSTANT_LIMITED, FX_DURATION_INSTANT_LIMITED, FX_DURATION_INSTANT_PERMANENT_AFTER_BONUSES, FX_DURATION_INSTANT_PERMANENT }[in.pick(0, 3)];
			const int seconds = in.pick(2, 60);
			const int icon = in.pick(0, 2) ? 0 : 20;
			if (kind == 1) timing = FX_DURATION_INSTANT_LIMITED;
			if (kind == 8 && timing == FX_DURATION_INSTANT_PERMANENT) timing = FX_DURATION_INSTANT_PERMANENT_AFTER_BONUSES;
			auto fx = OpcodeEffect(opcode, amount, kind, timing, timing == FX_DURATION_INSTANT_LIMITED ? seconds : 0);
			fx->Parameter3 = third;
			fx->Parameter4 = frequency;
			fx->IsVariable = icon;
			poisons.push_back(std::move(fx));
		}
		const int speed = in.pick(0, 3);
		Scriptable* caster = casters[in.pick(0, 2)];
		const int step = std::vector<int> { 1, 7, 15, 90, 105, 180 }[in.pick(0, 5)];
		const bool hasCure = in.pick(0, 3) == 0;
		Actor* who = NewTarget(map, 7581 + n, { { IE_HITPOINTS, 500 }, { IE_MAXHITPOINTS, 500 }, { IE_CON, 10 } });
		const SavedPerson before(who);
		if (speed < 2) InList(who, OpcodeNumber(speed ? "State:Slowed" : "State:Hasted"), 0, 0);
		std::string results;
		for (int i = 0; i < count; ++i) results += (i ? "," : "") + AddedBy(caster, who, std::move(poisons[i]));
		s.Line("{} added {} {}{}", n, results, OpcodeFacts(before), HarmMore(who));
		for (int k = 1; k < 41; ++k) {
			const int time = (EFFECT_TIME / step + k) * step;
			core->GetGame()->GameTime = time;
			(who->*Get(TriggersOf())).clear();
			if (hasCure && k == 20) AddedBy(people.other, who, OpcodeEffect(OpcodeNumber("Cure:Poison"), 0, 0, FX_DURATION_INSTANT_PERMANENT, 0));
			who->RefreshEffects();
			s.Line("{} {} {}{}", n, time, OpcodeFacts(before), HarmMore(who));
			who->fxqueue.Cleanup();
		}
		Gone(map, who);
	}
}

// Inputs 7591, 160 times, each with the seed 7591 + number: kind 0..15 (in IWD2 14 for 10 and 13, D1027), amount 0..5, frequency 0..3, timing 0..2 (0 and 1 are 0 with 2..60 seconds, else 9; a percentage always ends, D1020), icon 0..2 (0 has 20, but not for
// the kinds 10 and 13, whose icons then have another order, D1028), haste or slowness as for the poisons, caster 0..2 as there, state 0..9 (0 dead, 1 petrified, 2 frozen), the cure of diseases 0..3 (0 has it). 500 hit points. Only one disease at a time
// (D1025). The lines are those of the poisons, but all times are multiples of the time between two points of damage, also the one when it is added, as other times show D1028.
static void DiseaseOpcodes(VectorFile& file, const std::string& game)
{
	const OpcodePeople people = HarmWorld(game);
	Map* map = people.who->GetCurrentArea();
	Scriptable* const casters[] = { people.who, people.other, nullptr };
	const int opcode = OpcodeNumber("State:Diseased");
	if (opcode < 0) Fail(__LINE__);
	Section s(file, "opcodes of diseases in " + game);
	Inputs in { 7591 };
	for (int n = 0; n < 160; ++n) {
		int kind = in.pick(0, 15);
		const int amount = in.pick(0, 5);
		const int frequency = in.pick(0, 3);
		const bool isLimited = in.pick(0, 2) < 2 || kind == 1;
		const int seconds = in.pick(2, 60);
		const bool hasIcon = in.pick(0, 2) == 0 && kind != 10 && kind != 13;
		const int speed = in.pick(0, 3);
		Scriptable* caster = casters[in.pick(0, 2)];
		const int state = in.pick(0, 9);
		const bool hasCure = in.pick(0, 3) == 0;
		if (game == "iwd2" && (kind == 10 || kind == 13)) kind = 14;
		Actor* who = NewTarget(map, 7591 + n, { { IE_HITPOINTS, 500 }, { IE_MAXHITPOINTS, 500 }, { IE_STR, 14 }, { IE_DEX, 14 }, { IE_CON, 14 }, { IE_INT, 14 }, { IE_WIS, 14 }, { IE_CHR, 14 }, { IE_MOVEMENTRATE, 9 },
							{ IE_STATE_ID, state == 0 ? STATE_DEAD : state == 1 ? STATE_PETRIFIED : state == 2 ? STATE_FROZEN : 0 } });
		const SavedPerson before(who);
		if (speed < 2) InList(who, OpcodeNumber(speed ? "State:Slowed" : "State:Hasted"), 0, 0);
		const int step = int(who->GetAdjustedTime(15 * std::max(frequency, 1) * (kind == 3 ? std::max(amount, 1) : 1)));
		core->GetGame()->GameTime = 1000 * step;
		auto fx = OpcodeEffect(opcode, amount, kind, isLimited ? FX_DURATION_INSTANT_LIMITED : FX_DURATION_INSTANT_PERMANENT_AFTER_BONUSES, isLimited ? seconds : 0);
		fx->Parameter4 = frequency;
		fx->IsVariable = hasIcon ? 20 : 0;
		const std::string result = AddedBy(caster, who, std::move(fx));
		s.Line("{} added {} {}{}", n, result, OpcodeFacts(before), HarmMore(who));
		for (int k = 1; k < 41; ++k) {
			core->GetGame()->GameTime = (1000 + k) * step;
			(who->*Get(TriggersOf())).clear();
			if (hasCure && k == 20) AddedBy(people.other, who, OpcodeEffect(OpcodeNumber("Cure:Disease"), 0, 0, FX_DURATION_INSTANT_PERMANENT, 0));
			who->RefreshEffects();
			s.Line("{} {} {}{}", n, (1000 + k) * step, OpcodeFacts(before), HarmMore(who));
			who->fxqueue.Cleanup();
		}
		Gone(map, who);
	}
}

// Inputs 7601, 160 times: kind 0..5, amount 0..5, third parameter 0..3, frequency 0..3, timing 0..3 (0 and 1 are 0 with 2..60 seconds, 9, 1; a percentage always ends, D1020), haste or slowness as for the poisons, hit points 1..60, a check of them that
// waits 0..3 (0 has it), ticks of a step 0..5 (1, 7, 16, 91, 106, 901). No icon (D1028). "number added result OpcodeFacts", then "number time OpcodeFacts" for 40 refreshes, one per step, with a clean up behind each.
static void RegenerationOpcodes(VectorFile& file, const std::string& game)
{
	const OpcodePeople people = HarmWorld(game);
	Map* map = people.who->GetCurrentArea();
	const int opcode = OpcodeNumber("State:Regenerating");
	if (opcode < 0) Fail(__LINE__);
	Section s(file, "opcodes of regeneration in " + game);
	Inputs in { 7601 };
	for (int n = 0; n < 160; ++n) {
		const int kind = in.pick(0, 5);
		const int amount = in.pick(0, 5);
		const int third = in.pick(0, 3);
		const int frequency = in.pick(0, 3);
		int timing = std::vector<int> { FX_DURATION_INSTANT_LIMITED, FX_DURATION_INSTANT_LIMITED, FX_DURATION_INSTANT_PERMANENT_AFTER_BONUSES, FX_DURATION_INSTANT_PERMANENT }[in.pick(0, 3)];
		const int seconds = in.pick(2, 60);
		const int speed = in.pick(0, 3);
		const int points = in.pick(1, 60);
		const bool waits = in.pick(0, 3) == 0;
		const int step = std::vector<int> { 1, 7, 16, 91, 106, 901 }[in.pick(0, 5)];
		if (kind == 1) timing = FX_DURATION_INSTANT_LIMITED;
		Actor* who = NewTarget(map, 7601 + n, { { IE_HITPOINTS, points } });
		const SavedPerson before(who);
		if (speed < 2) InList(who, OpcodeNumber(speed ? "State:Slowed" : "State:Hasted"), 0, 0);
		if (waits) who->Timers.checkHP = 2;
		auto fx = OpcodeEffect(opcode, amount, kind, timing, timing == FX_DURATION_INSTANT_LIMITED ? seconds : 0);
		fx->Parameter3 = third;
		fx->Parameter4 = frequency;
		const std::string result = AddedBy(people.other, who, std::move(fx));
		s.Line("{} added {} {}", n, result, OpcodeFacts(before));
		for (int k = 1; k < 41; ++k) {
			core->GetGame()->GameTime = EFFECT_TIME + k * step;
			who->RefreshEffects();
			s.Line("{} {} {}", n, EFFECT_TIME + k * step, OpcodeFacts(before));
			who->fxqueue.Cleanup();
		}
		Gone(map, who);
	}
}

// "; item in the magic slot, slot in use"
static std::string MagicMore(const Actor* who)
{
	const CREItem* item = who->inventory.GetSlotItem(Inventory::GetMagicSlot());
	return fmt::format("; magic {} slot {}", item ? Text(item->ItemResRef) : "-", who->inventory.GetEquipped());
}

// Inputs 7611, seed 7611, 300 times: kind 0..3, high word 0..2 (0, 1, 3; 2 is D1023), a magic weapon in use 0..3 (0 has none, 1 one that nothing dispels), level of the caster and first parameter 1..20, OpcodeTime, then 0..6 marks in the list, each with a
// level 0..2 (5, 10, 15) and whether it can be dispelled 0..3 (0 cannot). The lines of OpcodeSteps with MagicMore.
static void DispelOpcodes(VectorFile& file, const std::string& game)
{
	const OpcodePeople people = HarmWorld(game);
	Actor* who = people.who;
	const SavedPerson start(who);
	Section s(file, "opcodes that dispel in " + game);
	Seed(7611);
	Inputs in { 7611 };
	for (int n = 0; n < 300; ++n) {
		const int kind = in.pick(0, 3);
		const int word = std::vector<int> { 0, 1, 3 }[in.pick(0, 2)];
		const int weapon = in.pick(0, 3);
		const int level = in.pick(1, 20);
		const int first = in.pick(1, 20);
		const OpcodeTime time(in);
		start.Restore();
		WearAndHold(who, weapon == 0 ? "-" : weapon == 1 ? "m0:wsword^1000000" : "m0:wsword", weapon ? "m0" : "-");
		Events();
		const SavedPerson before(who);
		for (int count = in.pick(0, 6), i = 0; i < count; ++i) {
			auto mark = OpcodeEffect(MARK, i, 0, FX_DURATION_INSTANT_PERMANENT_AFTER_BONUSES, 0);
			mark->CasterLevel = std::vector<int> { 5, 10, 15 }[in.pick(0, 2)];
			mark->Resistance = in.pick(0, 3) ? FX_CAN_DISPEL : 0;
			who->fxqueue.AddEffect(std::move(mark));
		}
		auto fx = OpcodeEffect(OpcodeNumber("DispelEffects"), first, ieDword(word << 16 | kind), time.timing, time.duration);
		fx->CasterLevel = level;
		OpcodeSteps(s, n, AddedBy(people.other, who, std::move(fx)), before, MagicMore);
	}
}

// Inputs 7621, 300 times, each with the seed 7621 + number: first parameter 0..1 (0 has 0, so the level of the owner counts, else 1..15), level of the owner 0..12, owner 0..4 (0 to 2 a cleric, the target, a door), his alignment 0..2 (lawful good, neutral
// and evil), somebody alive 0..3 (0 is), who cannot be turned 0..4 (0 is), level of the target 1..12, OpcodeTime. The opcode is TurnUndead, or RetreatFrom2 in BG2. The lines of OpcodeSteps with HarmMore and the orders of the target.
static void TurnOpcodes(VectorFile& file, const std::string& game)
{
	const OpcodePeople people = HarmWorld(game);
	Actor* cleric = people.who;
	Map* map = cleric->GetCurrentArea();
	const int opcode = OpcodeNumber(game == "bg2" ? "RetreatFrom2" : "TurnUndead");
	if (opcode < 0) Fail(__LINE__);
	Put(cleric, { { IE_CLASS, 3 }, { IE_VISUALRANGE, 28 } });
	Section s(file, "opcodes that turn undead in " + game);
	Inputs in { 7621 };
	for (int n = 0; n < 300; ++n) {
		const bool hasLevel = in.pick(0, 1);
		const int drawn = in.pick(1, 15);
		const int own = in.pick(0, 12);
		const int owner = in.pick(0, 4);
		const int alignment = 0x11 + in.pick(0, 2);
		const int general = in.pick(0, 3) ? GEN_UNDEAD : 1;
		const int isImmune = in.pick(0, 4) == 0;
		const int level = in.pick(1, 12);
		const OpcodeTime time(in);
		Put(cleric, { { IE_TURNUNDEADLEVEL, own }, { IE_ALIGNMENT, alignment }, { IE_XP, 1000 } });
		Actor* who = NewTarget(map, 7621 + n, { { IE_GENERAL, general }, { IE_NOTURNABLE, isImmune }, { IE_CLASS, 2 }, { IE_LEVEL, level }, { IE_EA, EA_ENEMY }, { IE_TURNUNDEADLEVEL, own }, { IE_VISUALRANGE, 28 } });
		const SavedPerson before(who);
		Scriptable* const owners[] = { cleric, cleric, cleric, who, map->TMap->GetDoor(size_t(0)) };
		const std::string result = AddedBy(owners[owner], who, OpcodeEffect(opcode, hasLevel ? drawn : 0, 0, time.timing, time.duration));
		OpcodeSteps(s, n, result, before, [](const Actor* one) { return HarmMore(one) + " orders " + Orders(one); });
		Gone(map, who);
	}
}

// ---- slice 4: things (T766 to T771) ----

// "; changes" of the colors of the figure that are not as at its begin: "all" or the place, then "kind,speed,phase,color" and "locked". "held" if the palette is locked
static std::string ColorMore(const Actor* who)
{
	const CharAnimations* figure = who->GetAnims();
	if (!figure) return "; no figure";
	std::string text;
	const auto add = [&](const std::string& place, const RGBModifier& change) {
		if (change.type == RGBModifier::NONE) return;
		text += fmt::format(" {}:{},{},{},{:08x}{}", place, int(change.type), change.speed, change.phase, change.rgb.Packed(), change.locked ? ",locked" : "");
	};
	add("all", figure->GlobalColorMod);
	int part = 0;
	for (const RGBModifier& change : figure->ColorMods) add(std::to_string(part++), change);
	return "; changes" + (text.empty() ? " -" : text) + (figure->lockPalette ? " held" : "");
}

// Inputs 7631, 300 times, each with the seed 7631 + number: state 0..7 (0 petrified, 1 frozen, which lock the palette), then twice an effect: opcode 0..5 of "names", color of the row 0..70 for the first one, else 0..0xffffff, place 0..9 (0 is 0xff, 1 is 0xf0,
// else the drawn one of 0..0x38), whether it has a speed 0..3 (0 has none) of 1..255, its thing 0..2 (none, in the first weapon slot, in the other hand), OpcodeTime. Refreshed once before the case. The lines of OpcodeSteps with two results and ColorMore.
static void ColorOpcodes(VectorFile& file, const std::string& game)
{
	const OpcodePeople people = HarmWorld(game);
	Map* map = people.who->GetCurrentArea();
	const std::vector<const char*> names { "Color:SetPalette", "Color:SetRGB", "Color:PulseRGB", "Color:BriefRGB", "Color:DarkenRGB", "Color:GlowRGB" };
	Section s(file, "opcodes of colors in " + game);
	Inputs in { 7631 };
	for (int n = 0; n < 300; ++n) {
		const int state = in.pick(0, 7);
		Actor* who = NewTarget(map, 7631 + n, { { IE_STATE_ID, state == 0 ? STATE_PETRIFIED : state == 1 ? STATE_FROZEN : 0 } });
		who->RefreshEffects();
		Events();
		Seed(7631 + n);
		const SavedPerson before(who);
		std::string results;
		for (int i = 0; i < 2; ++i) {
			const int which = in.pick(0, int(names.size()) - 1);
			const int row = in.pick(0, 70);
			const int color = in.pick(0, 0xffffff);
			const int kind = in.pick(0, 9);
			const int drawn = in.pick(0, 0x38);
			const bool hasSpeed = in.pick(0, 3);
			const int speed = in.pick(1, 255);
			const int thing = in.pick(0, 2);
			const OpcodeTime time(in);
			const int place = kind == 0 ? 0xff : kind == 1 ? 0xf0 : drawn;
			auto fx = OpcodeEffect(OpcodeNumber(names[which]), which ? color : row, ieDword((hasSpeed ? speed : 0) << 16 | place), time.timing, time.duration);
			fx->InventorySlot = thing == 0 ? 0 : thing == 1 ? Inventory::GetWeaponSlot() : who->inventory.GetShieldSlot();
			results += (i ? "," : "") + AddedBy(people.other, who, std::move(fx));
		}
		OpcodeSteps(s, n, results, before, ColorMore);
		Gone(map, who);
	}
}

// Inputs 7632, 60 times, each with the seed 7632 + number: Color:SetRGBGlobal or Color:PulseRGBGlobal 0..1, color 0..0xffffff, place 0..0x38, speed 0..255, a Color:BriefRGB before it 0..2 (0 has it) with the speed 0..255, OpcodeTime. Lines as for the colors.
static void GlobalColorOpcodes(VectorFile& file, const std::string& game)
{
	const OpcodePeople people = HarmWorld(game);
	Map* map = people.who->GetCurrentArea();
	Section s(file, "opcodes of colors for all in " + game);
	Inputs in { 7632 };
	for (int n = 0; n < 60; ++n) {
		const char* name = in.pick(0, 1) ? "Color:PulseRGBGlobal" : "Color:SetRGBGlobal";
		const int color = in.pick(0, 0xffffff);
		const int place = in.pick(0, 0x38);
		const int speed = in.pick(0, 255);
		const bool isBrief = in.pick(0, 2) == 0;
		const int flash = in.pick(0, 255);
		const OpcodeTime time(in);
		Actor* who = NewTarget(map, 7632 + n, {});
		const SavedPerson before(who);
		std::string results;
		if (isBrief) results = AddedBy(people.other, who, OpcodeEffect(OpcodeNumber("Color:BriefRGB"), 0x112233, flash << 16, FX_DURATION_INSTANT_PERMANENT, 0)) + ",";
		results += AddedBy(people.other, who, OpcodeEffect(OpcodeNumber(name), color, speed << 16 | place, time.timing, time.duration));
		OpcodeSteps(s, n, results, before, ColorMore);
		Gone(map, who);
	}
}

// "; names number text / number text portraits small large scripts figure files", then the sparks of the first area
static std::string LooksMore(const Actor* who)
{
	const CharAnimations* figure = who->GetAnims();
	return fmt::format("; names {} {} / {} {} portraits {} {} scripts {} figure {} {}", int32_t(who->LongStrRef), Shown(who->GetLongName()), int32_t(who->ShortStrRef), Shown(who->GetShortName()), Text(who->SmallPortrait),
			   Text(who->LargePortrait), ScriptsOf(who), figure ? Text(figure->ResRefBase) : "-", SparksText(core->GetGame()->GetCurrentArea()));
}

// Inputs 7641, 400 times, each with the seed 7641 + number: opcode 0..9 of "names", then what each needs: kinds 0..3, 0..2, 0..2, 0..7, 0..3, 0..1, 0..1, 0..3, 0..7 and 0..4, a small number 0..90, one of 1..6, an animation 0..3 of "figures" (the last one is 0),
// an alignment 0..12 (0 is none, else one with a part for law, as others show D1041), the own transparency 0..255 and alignment 0..12, a member 0..1, whether the sparkles have no area 0..3 (0 has none, and is no member), a name 0..2 of "resources" (the first one is empty),
// a source 0..2 (0 is SPIN101), OpcodeTime, and a second effect of the same kind 0..2 (0 has it). The alignment, portrait or script of the kinds comes in the parameter that the opcode reads. The lines of OpcodeSteps with LooksMore.
static void LookOpcodes(VectorFile& file, const std::string& game)
{
	const OpcodePeople people = HarmWorld(game);
	Map* map = people.who->GetCurrentArea();
	// happiness goes by it (D923)
	core->GetGame()->Reputation = 100;
	const std::vector<const char*> names { "TransparencyModifier", "AnimationIDModifier", "SexModifier", "AIIdentifierModifier", "Alignment:Invert", "Alignment:Change", "ChangeName", "PortraitChange", "SetAIScript", "Sparkle" };
	const std::array<int, 10> kinds { 3, 2, 2, 7, 3, 1, 1, 3, 7, 4 };
	const std::vector<int> figures = game == "pst" ? std::vector<int> { 0x6032, 0x6047, 0xe001, 0 } : std::vector<int> { 0x6100, 0x6110, 0x7f00, 0 };
	const std::array<int, 13> alignments { 0, 0x11, 0x12, 0x13, 0x21, 0x22, 0x23, 0x31, 0x32, 0x33, 0x11, 0x33, 0x22 };
	Section s(file, "opcodes of looks in " + game);
	Inputs in { 7641 };
	for (int n = 0; n < 400; ++n) {
		const int which = in.pick(0, int(names.size()) - 1);
		const int kind = in.pick(0, kinds[which]);
		const int small = in.pick(0, 90);
		const int identity = in.pick(1, 6);
		const int figure = figures[in.pick(0, 3)];
		const int alignment = alignments[in.pick(0, 12)];
		const int transparency = in.pick(0, 255);
		const int own = alignments[in.pick(0, 12)];
		const bool joins = in.pick(0, 1);
		const bool isAway = in.pick(0, 3) == 0 && which == 9;
		const char* resource = std::vector<const char*> { "", "ABCDEFGH", "SHORT" }[in.pick(0, 2)];
		const bool isLitany = in.pick(0, 2) == 0;
		const OpcodeTime time(in);
		const bool isTwice = in.pick(0, 2) == 0;
		Actor* who = NewTarget(map, 7641 + n, { { IE_TRANSLUCENT, transparency }, { IE_ALIGNMENT, own }, { IE_RACE, 1 }, { IE_SEX, 1 }, { IE_REPUTATION, 100 }, { IE_ANIMATION_ID, figures[0] } }, joins && !isAway);
		who->SetAnimationID(figures[0]);
		Events();
		Seed(7641 + n);
		if (isAway) map->RemoveActor(who);
		const SavedPerson before(who);
		std::string results;
		for (int i = 0; i < 1 + int(isTwice); ++i) {
			const int numbers[] = { small, figure, identity, which == 3 && kind == 6 ? alignment : identity, 0, 0, 1000 + small, 0, 0, small % 13 };
			auto fx = OpcodeEffect(OpcodeNumber(names[which]), numbers[which], which == 5 ? alignment : kind, time.timing, time.duration);
			fx->Resource = ResRef(resource);
			fx->SourceRef = ResRef(isLitany ? "SPIN101" : "SPWI101");
			results += (i ? "," : "") + AddedBy(people.other, who, std::move(fx));
		}
		OpcodeSteps(s, n, results, before, LooksMore);
		auto& sparks = map->*Get(SparksOf());
		for (Particles* one : sparks) delete one;
		sparks.clear();
		if (isAway) Events(); else Gone(map, who);
	}
}

// "; gold, reputation of the party and of its first member"
static std::string RichesMore(const Actor*)
{
	const Game* party = core->GetGame();
	return fmt::format("; gold {} reputation {} {}", party->PartyGold, party->Reputation, StatOf(party->GetPC(0, false), IE_REPUTATION));
}

// Inputs 7651, 400 times, each with the seed 7651 + number: opcode 0..2 of "names", kind 0..5, a member 0..1, experience 500..2000, gold of the party 0..1000, of the target 100..1000 and reputation 1..20 (times 10) of all, a change of -500..500 of the experience,
// -1500..1500 of the gold and -20..20 of the reputation, a new value 0..1500 (0..200 for the reputation, 0..25 with its kind 4), 0..200 percent, 1..5 for the kinds from 3 on that count with a stat, OpcodeTime. No number for a value or a percentage is below 0,
// and the kind 3 of the reputation takes no more than there is (D1043). The lines of OpcodeSteps with RichesMore.
static void RichesOpcodes(VectorFile& file, const std::string& game)
{
	const OpcodePeople people = HarmWorld(game);
	Map* map = people.who->GetCurrentArea();
	Game* party = core->GetGame();
	const std::vector<const char*> names { "ExperienceModifier", "GoldModifier", "ReputationModifier" };
	Section s(file, "opcodes of riches in " + game);
	Inputs in { 7651 };
	for (int n = 0; n < 400; ++n) {
		const int which = in.pick(0, 2);
		const int kind = in.pick(0, 5);
		const bool joins = in.pick(0, 1);
		const int experience = in.pick(500, 2000);
		const int gold = in.pick(0, 1000);
		const int own = in.pick(100, 1000);
		const int reputation = in.pick(1, 20);
		const int changes[] = { in.pick(-500, 500), in.pick(-1500, 1500), in.pick(-20, 20) };
		const int value = in.pick(0, 1500);
		const int percentage = in.pick(0, 200);
		const int factor = in.pick(1, 5);
		const OpcodeTime time(in);
		int amount = kind == 0 ? changes[which] : kind == 1 ? value : kind == 2 ? percentage : factor;
		if (which == 1 && joins && kind > 2) amount = changes[1];
		if (which == 2 && kind == 1) amount = value % 201;
		if (which == 2 && kind == 3) amount = std::max(changes[2], -reputation);
		if (which == 2 && kind == 4) amount = value % 26;
		if (which == 2 && kind == 5) amount = percentage;
		party->PartyGold = gold;
		party->Reputation = reputation * 10;
		Put(people.who, { { IE_REPUTATION, reputation * 10 } });
		Actor* who = NewTarget(map, 7651 + n, { { IE_XP, experience }, { IE_GOLD, own }, { IE_REPUTATION, reputation * 10 } }, joins);
		// joining gives his gold to the party
		party->PartyGold = gold;
		const SavedPerson before(who);
		OpcodeSteps(s, n, AddedBy(people.other, who, OpcodeEffect(OpcodeNumber(names[which]), amount, kind, time.timing, time.duration)), before, RichesMore);
		Gone(map, who);
	}
}

// The first nine levels of the books of priests and wizards: "slots/with the bonus:memorized spells"
static std::string SlotsMore(const Actor* who)
{
	const auto& books = who->spellbook.*Get(PagesOf());
	std::string text = ";";
	for (size_t kind = 0; kind < 2; ++kind) {
		if (kind) text += " |";
		for (size_t level = 0; level < 9; ++level) text += fmt::format(" {}/{}:{}", books[kind][level]->SlotCount, books[kind][level]->SlotCountWithBonus, books[kind][level]->memorizedSpells.size());
	}
	return text;
}

static const std::vector<const char*> slotOpcodes { "PriestSpellSlotsModifier", "WizardSpellSlotsModifier" };

// The first nine levels of both books with these slots and as many spells
static void GiveSlots(Actor* who, const std::array<int, 9>& slots)
{
	for (int kind = 0; kind < 2; ++kind) {
		for (int level = 0; level < 9; ++level) {
			CRESpellMemorization* page = who->spellbook.GetSpellMemorization(kind, level);
			page->knownSpells.clear();
			page->memorizedSpells.clear();
			page->SlotCount = page->SlotCountWithBonus = ieWord(slots[level]);
			for (int i = 0; i < slots[level]; ++i) {
				auto spell = MakeHolder<CREMemorizedSpell>();
				spell->SpellResRef = ResRef("SPWI101");
				spell->Flags = 1;
				page->memorizedSpells.push_back(std::move(spell));
			}
		}
	}
}

// Inputs 7661, 300 times, each with the seed 7661 + number: slots 0..3 for each of the nine levels, then 1..3 effects, each with opcode 0..1 of slotOpcodes, whether it doubles up to a level 0..3 (0 does: the level 0..9), amount -2..3, mask 1..0x1ff,
// OpcodeTime. A second parameter of 0x200 is not here (D1032, D1033). The lines of OpcodeSteps with SlotsMore.
static void SlotOpcodes(VectorFile& file, const std::string& game)
{
	const OpcodePeople people = HarmWorld(game);
	Map* map = people.who->GetCurrentArea();
	Section s(file, "opcodes of spell slots in " + game);
	Inputs in { 7661 };
	for (int n = 0; n < 300; ++n) {
		std::array<int, 9> slots {};
		for (int& one : slots) one = in.pick(0, 3);
		Actor* who = NewTarget(map, 7661 + n, {});
		GiveSlots(who, slots);
		const SavedPerson before(who);
		std::string results;
		for (int count = in.pick(1, 3), i = 0; i < count; ++i) {
			const int which = in.pick(0, 1);
			const bool isUpTo = in.pick(0, 3) == 0;
			const int level = in.pick(0, 9);
			const int amount = in.pick(-2, 3);
			const int mask = in.pick(1, 0x1ff);
			const OpcodeTime time(in);
			results += (i ? "," : "") + AddedBy(people.other, who, OpcodeEffect(OpcodeNumber(slotOpcodes[which]), isUpTo ? level : amount, isUpTo ? 0 : mask, time.timing, time.duration));
		}
		OpcodeSteps(s, n, results, before, SlotsMore);
		Gone(map, who);
	}
}

static std::string ThingsMore(const Actor* who) { return fmt::format("; {} {}", InventoryLine(who->inventory), QuickLine(who)); }

// Something in each slot that is still empty: of the backpack, or with an effect while something is in it
static void FillSlots(Actor* who, bool isBackpack)
{
	Inventory& inventory = who->inventory;
	for (int slot = 0; slot < inventory.GetSlotCount(); ++slot) {
		const int effect = core->QuerySlotEffects(slot);
		const bool isWeapon = effect == SLOT_EFFECT_MELEE || effect == SLOT_EFFECT_MAGIC;
		const bool isWanted = isBackpack ? slot >= Inventory::GetInventorySlot() && core->QuerySlotType(slot) & SLOT_INVENTORY : effect != SLOT_EFFECT_NONE;
		if (isWanted && inventory.IsSlotEmpty(slot)) inventory.SetSlotItemRes(ResRef(isWeapon ? "WDAGGER" : "WQUEST"), slot, 1);
	}
}

// Inputs 7671, 400 times, each with the seed 7671 + number: opcode 0..2 of "names", a member 0..1, things and what is in use 0..5 of the opcode ("made", "removed" and "cursed", where the flag 1000 is the curse and 8 keeps a thing in its slot), a name 0..5 for each of the
// first two (one without a file, which a member does not get, as it would end the program when he leaves the party, and none), charges 0..3, then 0..2 for each of the other two kinds, the bit that forces a weapon for two hands 0..1, the number of the sound 0..3 with the resource 0..1 (none or WSOUND), twice the same effect 0..2 (0 has it, but not a curse with a name, which also never waits),
// a full backpack 0..2 (0 is), the name of a cursed thing 0..3 of "WRING", "WSWORD", "WARMOR" and none, for which each slot with an effect has something, as C++ ends without it (D1030), the second parameter 1 of PST for a curse 0..4 (0 has it), OpcodeTime,
// which is one of 0 (1..4 seconds), 1 and 9 for a weapon that is made. Behind a curse the list has an ApplyEffectCurse, where the game has one. The lines of OpcodeSteps with ThingsMore, then with a full backpack "number pile" with what lies at his place.
static void ThingOpcodes(VectorFile& file, const std::string& game)
{
	const OpcodePeople people = HarmWorld(game);
	StayInList({ "ApplyEffectCurse" });
	Map* map = people.who->GetCurrentArea();
	using Gear = std::pair<const char*, const char*>;
	const std::vector<Gear> made { { "-", "-" }, { "s0:wshield", "-" }, { "w0:wdagger s0:wshield", "w0" }, { "w0:wdagger s0:wdagger", "w0" }, { "w0:wtwohan", "w0" }, { "m0:wdagger", "m0" } };
	const std::vector<Gear> removed { { "w0:wsword b0:wsword", "w0" }, { "m0:wsword", "m0" }, { "b0:warrow*5 b1:warrow*1", "-" }, { "i0:wpotion*2 b0:wdagger", "-" }, { "w0:wdagger w1:wsword", "w1" }, { "r0:wring s0:wshield", "-" } };
	const std::vector<Gear> cursed { { "w0:wsword^1000 s0:wshield^1000 b0:wdagger^1000", "w0" }, { "r0:wring^1000 h:whelm a:warmor^1000", "-" }, { "m0:wsword^1000", "m0" }, { "r0:wring^1008 a:warmor^1000", "-" }, { "w0:wdagger w1:wsword^1000", "w1" }, { "r0:wring", "-" } };
	const std::vector<const char*> names { "Item:CreateMagic", "Item:Remove", "RemoveCurse" };
	const std::vector<const char*> makes { "WSWORD", "WTWOHAN", "WTWOHAN", "WDAGGER", "NOFILE", "" };
	const std::vector<const char*> removes { "WSWORD", "WARROW", "WPOTION", "WRING", "NOFILE", "" };
	const std::vector<const char*> frees { "WRING", "WSWORD", "WARMOR", "" };
	Section s(file, "opcodes of things in " + game);
	Inputs in { 7671 };
	for (int n = 0; n < 400; ++n) {
		const int which = in.pick(0, 2);
		const bool joins = in.pick(0, 1);
		const int worn = in.pick(0, 5);
		int name = in.pick(0, 5);
		const int charges[] = { in.pick(0, 3), in.pick(0, 2), in.pick(0, 2) };
		const int isForced = in.pick(0, 1);
		const int sound = in.pick(0, 3);
		const bool hasSound = in.pick(0, 1);
		bool isTwice = in.pick(0, 2) == 0;
		const bool isFull = in.pick(0, 2) == 0 && which == 2;
		const int freed = in.pick(0, 3);
		const bool isJumble = in.pick(0, 4) == 0;
		if (which == 2 && *frees[freed]) isTwice = false;
		if (which == 0 && joins) name = std::min(name, 3);
		OpcodeTime time(in);
		const int seconds = in.pick(1, 4);
		if (which == 0) {
			time.timing = std::vector<int> { FX_DURATION_INSTANT_LIMITED, FX_DURATION_INSTANT_PERMANENT, FX_DURATION_INSTANT_PERMANENT_AFTER_BONUSES }[seconds % 3];
			time.duration = time.timing == FX_DURATION_INSTANT_LIMITED ? seconds : 0;
		}
		// From the list it would run again while it takes the thing off, and meet the empty slot (D1030)
		if (which == 2 && *frees[freed] && (time.timing == FX_DURATION_DELAY_PERMANENT || time.timing == FX_DURATION_AFTER_EXPIRES)) {
			time.timing = FX_DURATION_INSTANT_PERMANENT;
			time.duration = 0;
		}
		const Gear& gear = (which == 0 ? made : which == 1 ? removed : cursed)[worn];
		Actor* who = NewTarget(map, 7671 + n, {}, joins);
		WearAndHold(who, gear.first, gear.second);
		if (which == 2 && *frees[freed]) FillSlots(who, false);
		if (isFull) FillSlots(who, true);
		who->RefreshEffects();
		Events();
		Seed(7671 + n);
		const SavedPerson before(who);
		if (which == 2 && OpcodeNumber("ApplyEffectCurse") >= 0) InList(who, OpcodeNumber("ApplyEffectCurse"), 0, 0);
		std::string results;
		for (int i = 0; i < 1 + int(isTwice); ++i) {
			auto fx = OpcodeEffect(OpcodeNumber(names[which]), which == 0 ? charges[0] : which == 1 ? sound : 0, which == 0 ? isForced : which == 2 ? int(isJumble) : 0, time.timing, time.duration);
			fx->Resource = ResRef(which == 0 ? makes[name] : which == 1 ? removes[name] : frees[freed]);
			if (which == 0) {
				fx->Parameter3 = charges[1];
				fx->Parameter4 = charges[2];
			}
			if (hasSound) fx->Resource2 = ResRef("WSOUND");
			results += (i ? "," : "") + AddedBy(people.other, who, std::move(fx));
		}
		OpcodeSteps(s, n, results, before, ThingsMore);
		if (isFull) s.Line("{} pile {}", n, Pile(map, who->Pos));
		Gone(map, who);
	}
}

// Those behind the first "from" actors of the area: "id name place allegiance sex experience value of the kill, summoner list", and "leaves" for one that goes
static std::string NewcomersText(Map* map, size_t from)
{
	const auto actors = map->GetAllActors();
	std::string text;
	for (size_t i = from; i < actors.size(); ++i) {
		const Actor* one = actors[i];
		text += fmt::format("; {} {} {} allegiance {} sex {} worth {} summoner {} {}{}", Id(one), Text(one->GetScriptName()), Str(one->Pos), StatOf(one, IE_EA), StatOf(one, IE_SEX), StatOf(one, IE_XPVALUE), IdOrNumber(one->objects.LastSummoner),
				    OpcodeEffects(one->fxqueue), one->GetInternalFlag() & IF_CLEANUP ? " leaves" : "");
	}
	return text.empty() ? "; nobody" : text;
}

static std::string LeavingMore(const Actor* who)
{
	return fmt::format("; {}{}", CellsText(core->GetGame()->GetCurrentArea()), who->GetInternalFlag() & IF_CLEANUP ? " leaves" : "");
}

// Inputs 7681, 160 times, each with the seed 7681 + number: a vanishing 0..3 (0 is), kind 0..7, summoner 0..3 (a member, an enemy, a door, nobody), the target an enemy 0..1, a creature 0..5 (0 has no file, 1 and 2 PROTAGON, else RABBIT), summoned friends of the
// party who are there 0..2 (6, more than each limit, 4 or none), an animation 0..3 of "pictures" (none, two that are there, and one without a file), another one for the end 0..1, timing 0..2 (0 with 1..4 seconds, 1, 9), a member 0..1 and one without an area 0..2
// (0 is, and is no member) for the vanishing.
// Summoning: "number added result OpcodeFacts; triggers of the summoner", the newcomers and the animations of the area, then for 3 refreshes of the newcomers at once, one tick before the end and at the end "number ticks newcomers; animations", events.
// Vanishing: the lines of OpcodeSteps with the animations of the area, until he leaves.
// AvatarRemovalModifier, which hides a creature while its animation plays, stays in the list and does nothing, as these lines are from before its handler was ported and the tests keep the stand-in.
static void SummonOpcodes(VectorFile& file, const std::string& game)
{
	const OpcodePeople people = OpcodeWorld(game, CombatFiles("-", "projectiles"));
	StayInList({ "AvatarRemovalModifier" });
	Map* map = people.who->GetCurrentArea();
	Scriptable* const summoners[] = { people.who, people.other, map->TMap->GetDoor(size_t(0)), nullptr };
	const std::vector<const char*> pictures { "", "SPFIREPI", "SPCOMEX1", "NOFILE" };
	std::vector<Actor*> friends;
	for (int i = 0; i < 6; ++i) friends.push_back(AddCreature(map, "rabbit", Point(500, 800 + 20 * i)));
	Events();
	Section s(file, "opcodes of summons in " + game);
	Inputs in { 7681 };
	for (int n = 0; n < 160; ++n) {
		const bool isLeaving = in.pick(0, 3) == 0;
		const int kind = in.pick(0, 7);
		Scriptable* summoner = summoners[in.pick(0, 3)];
		const bool isEnemy = in.pick(0, 1);
		const int creature = in.pick(0, 5);
		const int others = std::vector<int> { 6, 4, 0 }[in.pick(0, 2)];
		const char* picture = pictures[in.pick(0, 3)];
		const bool hasEnd = in.pick(0, 1);
		const int timing = std::vector<int> { FX_DURATION_INSTANT_LIMITED, FX_DURATION_INSTANT_PERMANENT, FX_DURATION_INSTANT_PERMANENT_AFTER_BONUSES }[in.pick(0, 2)];
		const int seconds = in.pick(1, 4);
		const bool joins = in.pick(0, 1);
		const bool isAway = in.pick(0, 2) == 0;
		for (int i = 0; i < 6; ++i) Put(friends[i], { { IE_EA, EA_CONTROLLED }, { IE_SEX, i < others ? SEX_SUMMON : SEX_MALE } });
		Actor* who = NewTarget(map, 7681 + n, { { IE_EA, isEnemy ? EA_ENEMY : EA_PC } }, isLeaving && joins && !isAway);
		const SavedPerson before(who);
		auto fx = OpcodeEffect(OpcodeNumber(isLeaving ? "UnsummonCreature" : "SummonCreature"), 0, kind, timing, timing == FX_DURATION_INSTANT_LIMITED ? seconds : 0);
		if (isLeaving) {
			fx->Resource = ResRef(picture);
			if (isAway) map->RemoveActor(who);
			const std::string result = AddedBy(summoner, who, std::move(fx));
			s.Line("{} added {} {}{}", n, result, OpcodeFacts(before), LeavingMore(who));
			for (const int ticks : { 0, 7, 60, 61 }) {
				if (who->GetInternalFlag() & IF_CLEANUP) break;
				core->GetGame()->GameTime = EFFECT_TIME + ticks;
				who->RefreshEffects();
				s.Line("{} {} {}{}", n, ticks, OpcodeFacts(before), LeavingMore(who));
			}
			if (isAway) Events();
		} else {
			if (summoner) (summoner->*Get(TriggersOf())).clear();
			fx->Resource = ResRef(creature == 0 ? "NOFILE" : creature < 3 ? "PROTAGON" : "RABBIT");
			fx->Resource2 = ResRef(picture);
			if (hasEnd) fx->Resource3 = ResRef("SPBOOM");
			const size_t count = map->GetAllActors().size();
			const std::string result = AddedBy(summoner, who, std::move(fx));
			s.Line("{} added {} {}; triggers {}{}; {}", n, result, OpcodeFacts(before), summoner ? Triggers(summoner) : "-", NewcomersText(map, count), CellsText(map));
			for (const int ticks : { 0, 15 * seconds - 1, 15 * seconds }) {
				core->GetGame()->GameTime = EFFECT_TIME + ticks;
				const auto actors = map->GetAllActors();
				for (size_t i = count; i < actors.size(); ++i) actors[i]->RefreshEffects();
				const std::string events = Events();
				s.Line("{} {}{}; {}{}", n, ticks, NewcomersText(map, count), CellsText(map), events);
			}
			while (map->GetAllActors().size() > count) map->RemoveActor(map->GetAllActors().back());
		}
		(map->*Get(CellsOf())).clear();
		if (!isLeaving || !isAway) Gone(map, who);
	}
}

// Poison with the numbers 1, 127, 128, 200, 255 and 300 for an icon of its own, on the member: "number = icons" when it is added. A disease and a regeneration use the same function, but show it only when they do something (D1028)
static void OwnIcons(VectorFile& file, const std::string& game)
{
	const OpcodePeople people = HarmWorld(game);
	Actor* who = people.who;
	const SavedPerson start(who);
	Section s(file, "icons of a poison above 127 in " + game, Section::ALL);
	for (const int icon : { 1, 127, 128, 200, 255, 300 }) {
		start.Restore();
		auto fx = OpcodeEffect(OpcodeNumber("State:Poisoned"), 1, 2, FX_DURATION_INSTANT_PERMANENT_AFTER_BONUSES, 0);
		fx->IsVariable = ieWord(icon);
		AddedBy(people.other, who, std::move(fx));
		s.Line("{} = {}", icon, IconsOf(who->PCStats->States));
		Events();
	}
}

// SummonCreature itself, as spells and scripts call it: sides 0..5, summoner 0..2 (the member, the enemy, nobody), target 0..2 (somebody neutral, the enemy, nobody), levels 0, 25 and 1000 in turn, and in every other case the creatures do not count as summoned
// ones. They are rabbits with an experience of 10 that are worth 50. "side summoner target level marks; triggers of the summoner", the newcomers.
static void ManySummons(VectorFile& file, const std::string& game)
{
	std::string rabbit = ReadAll(RepoPath("demo/override/rabbit.cre"));
	rabbit[0x14] = 50;
	rabbit[0x18] = 10;
	const OpcodePeople people = OpcodeWorld(game, { { "zzmany.cre", rabbit } });
	Map* map = people.who->GetCurrentArea();
	Actor* const summoners[] = { people.who, people.other, nullptr };
	Actor* const targets[] = { people.neutral, people.other, nullptr };
	Section s(file, "several creatures from one summons in " + game);
	int n = 0;
	for (int side = 0; side < 6; ++side) {
		for (int by = 0; by < 3; ++by) {
			for (int at = 0; at < 3; ++at, ++n) {
				const int level = std::vector<int> { 0, 25, 1000 }[(side + by + at) % 3];
				const bool marks = n % 2 == 0;
				Actor* summoner = summoners[by];
				if (summoner) (summoner->*Get(TriggersOf())).clear();
				const size_t count = map->GetAllActors().size();
				core->SummonCreature(ResRef("ZZMANY"), ResRef(), summoner, targets[at], Point(700, 900), side, level, nullptr, marks);
				s.Line("{} {} {} {} {}; triggers {}{}", side, by, at, level, int(marks), summoner ? Triggers(summoner) : "-", NewcomersText(map, count));
				while (map->GetAllActors().size() > count) map->RemoveActor(map->GetAllActors().back());
				Events();
			}
		}
	}
}

// ---- stage 3, slice 1: numbers (T775 to T779) ----

// OpcodeWorld with the StateFiles, where only what belongs to stages 4 and 5 stays in the list and does nothing itself. With the pictures of the overlays if "hasPictures", and "more" files.
static OpcodePeople LaterWorld(const std::string& game, bool hasPictures = false, const Files& more = {})
{
	Files files = StateFiles(game);
	files.insert(more.begin(), more.end());
	if (hasPictures) {
		for (const auto& path : FilesIn("gemrb/tests/resources/projectiles/overlays", ".bam")) files[path.substr(path.rfind('/') + 1)] = ReadAll(RepoPath(path));
	}
	const OpcodePeople people = OpcodeWorld(game, files);
	StayInList(eyeOpcodes);
	StayInList({ "AvatarRemovalModifier", "Cure:CasterHold", "Icon:Remove", "DeathWard", "Bane" });
	return people;
}

// With laterTicks. An opcode of -1 is one that the game does not have.
static void LaterSteps(Section& s, int n, const std::string& results, const SavedPerson& before)
{
	StepsAt(s, n, results, before.who, laterTicks, [&] { return OpcodeFacts(before) + StateMore(before.who); });
}

static std::string AddedOrNone(Scriptable* owner, Actor* who, int opcode, ieDword first, ieDword second, const WaitingTime& time)
{
	return opcode < 0 ? "-" : AddedBy(owner, who, OpcodeEffect(opcode, first, second, time.timing, time.duration));
}

static const std::vector<std::pair<const char*, int>> moreNumberOpcodes = {
	{ "MissileHitModifier", IE_MISSILEHITBONUS }, { "CastingSpeedModifier", IE_MENTALSPEED }, { "AttackSpeedModifier", IE_PHYSICALSPEED }, { "MinimumHPModifier", IE_MINHITPOINTS }, { "DontJumpModifier", IE_DONOTJUMP },
	{ "AuraCleansingModifier", IE_AURACLEANSING }, { "InvisibleDetection", IE_SEEINVISIBLE }, { "IgnoreDialogPause", IE_IGNOREDIALOGPAUSE }, { "MagicResistanceModifier", IE_RESISTMAGIC },
	{ "PoisonResistanceModifier", IE_RESISTPOISON }, { "CastingLevelModifier", IE_CASTINGLEVELBONUSMAGE },
};

// Inputs 7701, seed 7701, 400 times: row of moreNumberOpcodes, kind 0..5 (0..2 for the casting level), amount -30..130, base stat 0..60 (the casting level has both), is_variable 0..2, whether he is a monk of the level 5 in
// IWD2 0..1, whether there is a resource 0..1, WaitingTime, then 0..2 more effects of the opcode in the list, both with an amount of -5..5 and the kind 0. A casting level is never multiplied with or from a number below 0.
// The lines of LaterSteps.
static void MoreNumberOpcodes(VectorFile& file, const std::string& game)
{
	const OpcodePeople people = LaterWorld(game);
	Actor* who = people.who;
	const SavedPerson start(who);
	Section s(file, "more opcodes of numbers in " + game);
	Seed(7701);
	Inputs in { 7701 };
	for (int n = 0; n < 400; ++n) {
		start.Restore();
		Prepared(who);
		const auto& row = moreNumberOpcodes[in.pick(0, int(moreNumberOpcodes.size()) - 1)];
		const bool isLevel = row.second == IE_CASTINGLEVELBONUSMAGE;
		const int kind = in.pick(0, isLevel ? 2 : 5);
		int amount = in.pick(-30, 130);
		const int base = in.pick(0, 60);
		const int variable = in.pick(0, 2);
		const bool isMonk = in.pick(0, 1) != 0;
		const bool hasResource = in.pick(0, 1) != 0;
		const WaitingTime time(in);
		const int others = in.pick(0, 2);
		const int amounts[] = { in.pick(-5, 5), in.pick(-5, 5) };
		const int opcode = OpcodeNumber(row.first);
		if (opcode < 0) continue;
		Put(who, { { row.second, base } });
		if (isLevel) Put(who, { { IE_CASTINGLEVELBONUSCLERIC, base } });
		if (isMonk && game == "iwd2") Put(who, { { IE_LEVELMONK, 5 } });
		if (isLevel && hasResource) amount = std::abs(amount);
		Events();
		const SavedPerson before(who);
		for (int i = 0; i < others; ++i) InList(who, opcode, isLevel ? std::abs(amounts[i]) : amounts[i], 0);
		auto fx = OpcodeEffect(opcode, amount, kind, time.timing, time.duration);
		fx->IsVariable = ieWord(variable);
		if (hasResource) fx->Resource = ResRef("SPWI101");
		LaterSteps(s, n, AddedBy(people.other, who, std::move(fx)), before);
	}
}

// Inputs 7702, seed 7702, 400 times: opcode 0..6 of "names" ("-" for one that the game does not have), whether there is a Bane in the list 0..3 (0 has it), then twice: whether it is there (the second one 0..1), amount 1..4, second parameter 0..3 (0 is 0, which
// rolls the hit points of the aid, else 1..8) and WaitingTime. An aid and a bless never last for good (D1055). The lines of LaterSteps with two results.
static void BlessingOpcodes(VectorFile& file, const std::string& game)
{
	const OpcodePeople people = LaterWorld(game);
	Actor* who = people.who;
	const SavedPerson start(who);
	const std::vector<const char*> names { "AidNonCumulative", "BlessNonCumulative", "ChantNonCumulative", "ChantBadNonCumulative", "HolyNonCumulative", "LuckNonCumulative", "LuckCumulative" };
	const int bane = OpcodeNumber("Bane");
	Section s(file, "opcodes of blessings in " + game);
	Seed(7702);
	Inputs in { 7702 };
	for (int n = 0; n < 400; ++n) {
		start.Restore();
		Prepared(who);
		const int which = in.pick(0, 6);
		const bool hasBane = in.pick(0, 3) == 0;
		const bool isTwice = in.pick(0, 1) != 0;
		const int opcode = OpcodeNumber(names[which]);
		Events();
		const SavedPerson before(who);
		if (hasBane && bane >= 0) InList(who, bane, 1, 0);
		std::string results;
		for (int i = 0; i < 2; ++i) {
			const int amount = in.pick(1, 4);
			const bool isRolled = in.pick(0, 3) == 0;
			const int points = in.pick(1, 8);
			WaitingTime time(in);
			if (which < 2) time.Ends();
			if (i && !isTwice) continue;
			results += (i ? "," : "") + AddedOrNone(people.other, who, opcode, amount, isRolled ? 0 : points, time);
		}
		LaterSteps(s, n, results, before);
	}
}

static const std::vector<int> drainedSkills { IE_STEALTH, IE_TRAPS, IE_PICKPOCKET, IE_HIDEINSHADOWS, IE_DETECTILLUSIONS, IE_SETTRAPS };

// Inputs 7703, seed 7703, 400 times: opcode 0..14 of "names" ("-" for one that the game does not have; from 10 on the cures), its first parameter 0..3 and its second one 0..9 (0..2 for the pause), what he is 0..9 (0 dead, 1 in a cutscene during all
// of it, 2 to 4 with the spell state 34, 29 or 55, which a refresh takes away), WaitingTime, 0..1 (1 panics in the base, for a cure), then three effects of "effects" 0..7 (only for a cure), all with the first parameter 1. He is also drunk then. All skills that a level drain takes from are 200 (D1066). A confusion never
// lasts for good (D1045). The lines of LaterSteps.
static void HoldOpcodes(VectorFile& file, const std::string& game)
{
	const OpcodePeople people = LaterWorld(game);
	Actor* who = people.who;
	Put(who, { { IE_GENERAL, 1 } });
	for (const int skill : drainedSkills) Put(who, { { skill, 200 } });
	const SavedPerson start(who);
	const std::vector<const char*> names {
		"State:Hold", "State:Hold", "State:Hold2", "State:Hold3", "State:HoldNoIcon", "State:HoldNoIcon", "State:HoldNoIcon2", "State:HoldNoIcon3", "State:Confused", "PauseTarget",
		"Cure:Hold", "Cure:Panic", "Cure:Intoxication", "FreeAction", "Cure:LevelDrain",
	};
	const std::vector<std::pair<const char*, int>> effects {
		{ "State:Hold", 4 }, { "State:Hold2", 4 }, { "State:HoldNoIcon", 4 }, { "State:Panic", 0 }, { "IntoxicationModifier", 0 }, { "MovementRateModifier2", 0 }, { "Icon:Display", int(PI::HELD) }, { "LevelDrainModifier", 0 },
	};
	Section s(file, "opcodes that hold in " + game);
	Seed(7703);
	Inputs in { 7703 };
	for (int n = 0; n < 400; ++n) {
		start.Restore();
		Prepared(who);
		const int which = in.pick(0, 14);
		const int first = in.pick(0, 3);
		const int table = in.pick(0, 9);
		const int modifier = in.pick(0, 2);
		const int state = in.pick(0, 9);
		WaitingTime time(in);
		const bool isAfraid = in.pick(0, 1) != 0;
		const int had[] = { in.pick(0, 7), in.pick(0, 7), in.pick(0, 7) };
		const bool isCure = which > 9;
		if (which == 8) time.Ends();
		if (state == 0) Put(who, { { IE_STATE_ID, STATE_DEAD } });
		if (state > 1 && state < 5) who->SetSpellState(std::vector<int> { SS_BLOODRAGE, SS_FREEACTION, SS_AEGIS }[state - 2]);
		if (isCure) Put(who, { { IE_INTOXICATION, 30 } });
		if (isCure && isAfraid && state) Put(who, { { IE_STATE_ID, STATE_PANIC } });
		Events();
		const SavedPerson before(who);
		for (const int one : had) {
			const int opcode = OpcodeNumber(effects[one].first);
			if (isCure && opcode >= 0) InList(who, opcode, 1, effects[one].second);
		}
		if (state == 1) core->GetGameControl()->SetScreenFlags(ScreenFlags::Cutscene, BitOp::OR);
		LaterSteps(s, n, AddedOrNone(people.other, who, OpcodeNumber(names[which]), first, which == 9 ? modifier : table, time), before);
		core->GetGameControl()->SetScreenFlags(ScreenFlags::Cutscene, BitOp::NAND);
	}
}

// Inputs 7704, seed 7704, 400 times: opcode 0..7 (0 and 1 DisableButton, 2 and 3 DisableCasting, 4 and 5 Icon:Display, 6 Icon:Disable, 7 AnimationStateChange), button 0..15, kind of the casting -1..6 (2 and 3 are 1 and 4 in IWD2, D1050), icon 0..4 of
// 3, 13, 17, 57 and 59, stance 0..20, whether the target is the neutral one 0..3 (0 is), whether he knows a spell of mages (in IWD2: is one of the level 3) 0..1, whether he is dead 0..3 (0 is), WaitingTime, another effect 0..4 (for an icon: 1 Icon:Disable with
// the same number in front, 2 the same behind, 3 with the next icon; for a button or the casting: 1 the same opcode with the button or the kind 1), the protection from the text 14782 in the list 0..2 (0 has it, not in IWD2). The lines of LaterSteps.
static void ButtonOpcodes(VectorFile& file, const std::string& game)
{
	const OpcodePeople people = LaterWorld(game);
	const SavedPerson member(people.who);
	const SavedPerson stranger(people.neutral);
	const std::vector<int> icons { 3, 13, 17, 57, 59 };
	const bool third = game == "iwd2";
	Section s(file, "opcodes of buttons and icons in " + game);
	Seed(7704);
	Inputs in { 7704 };
	for (int n = 0; n < 400; ++n) {
		const int which = in.pick(0, 7);
		const int button = in.pick(0, 15);
		int kind = in.pick(-1, 6);
		const int place = in.pick(0, 4);
		const int stance = in.pick(0, 20);
		const SavedPerson& start = in.pick(0, 3) ? member : stranger;
		Actor* who = start.who;
		const bool isMage = in.pick(0, 1) != 0;
		const bool isDead = in.pick(0, 3) == 0;
		const WaitingTime time(in);
		const int another = in.pick(0, 4);
		const bool isProtected = in.pick(0, 2) == 0;
		if (third && kind == 2) kind = 1;
		if (third && kind == 3) kind = 4;
		start.Restore();
		Prepared(who);
		if (third) {
			Put(who, { { IE_LEVELMAGE, isMage ? 3 : 0 } });
		} else {
			auto& spells = who->spellbook.GetSpellMemorization(IE_SPELL_TYPE_WIZARD, 0)->knownSpells;
			spells.clear();
			if (isMage) {
				auto known = MakeHolder<CREKnownSpell>();
				known->SpellResRef = ResRef("SPWI101");
				spells.push_back(std::move(known));
			}
		}
		if (isDead) Put(who, { { IE_STATE_ID, STATE_DEAD } });
		Events();
		const SavedPerson before(who);
		const int disable = OpcodeNumber("Icon:Disable");
		const int silence = OpcodeNumber("Protection:String");
		const bool isIcon = which == 4 || which == 5;
		const int opcode = OpcodeNumber(which < 2 ? "DisableButton" : which < 4 ? "DisableCasting" : isIcon ? "Icon:Display" : which == 6 ? "Icon:Disable" : "AnimationStateChange");
		if (isProtected && silence >= 0) InList(who, silence, 14782, 0);
		if (isIcon && another == 1) InList(who, disable, 0, icons[place]);
		if (isIcon && another == 3) InList(who, disable, 0, icons[(place + 1) % 5]);
		if (which == 6) InList(who, OpcodeNumber("Icon:Display"), 0, icons[(place + another) % 5]);
		if (which < 4 && another == 1) InList(who, opcode, 0, 1);
		const std::string result = AddedOrNone(people.other, who, opcode, 0, which < 2 ? button : which < 4 ? kind : which == 7 ? stance : icons[place], time);
		if (isIcon && another == 2) InList(who, disable, 0, icons[place]);
		LaterSteps(s, n, result, before);
	}
}

// Inputs 7705, seed 7705, 400 times: what he is 0..9 (0 and 1 with the spell state 29 or 55, which a refresh takes away, 2 in a cutscene during all of it), whether there is a second effect 0..1, then twice: opcode 0..3 (MovementRateModifier and those with 2
// to 4 behind the name, "-" for one that the game does not have), kind 0..5, amount 0..30 (ten times as much for the kinds 2 and 5, which are percentages, the second one only in BG2 EE) and WaitingTime. The movement is 9. The lines of LaterSteps with two results.
static void RateOpcodes(VectorFile& file, const std::string& game)
{
	const OpcodePeople people = LaterWorld(game);
	Actor* who = people.who;
	Put(who, { { IE_MOVEMENTRATE, 9 } });
	const SavedPerson start(who);
	const std::vector<const char*> names { "MovementRateModifier", "MovementRateModifier2", "MovementRateModifier3", "MovementRateModifier4" };
	Section s(file, "opcodes of speed in " + game);
	Seed(7705);
	Inputs in { 7705 };
	for (int n = 0; n < 400; ++n) {
		start.Restore();
		Prepared(who);
		const int state = in.pick(0, 9);
		const bool isTwice = in.pick(0, 1) != 0;
		if (state < 2) who->SetSpellState(state ? SS_AEGIS : SS_FREEACTION);
		if (state == 2) core->GetGameControl()->SetScreenFlags(ScreenFlags::Cutscene, BitOp::OR);
		Events();
		const SavedPerson before(who);
		std::string results;
		for (int i = 0; i < 2; ++i) {
			const int which = in.pick(0, 3);
			const int kind = in.pick(0, 5);
			const int amount = in.pick(0, 30);
			const WaitingTime time(in);
			if (i && !isTwice) continue;
			results += (i ? "," : "") + AddedOrNone(people.other, who, OpcodeNumber(names[which]), kind == 2 || kind == 5 ? 10 * amount : amount, kind, time);
		}
		LaterSteps(s, n, results, before);
		core->GetGameControl()->SetScreenFlags(ScreenFlags::Cutscene, BitOp::NAND);
	}
}

// Without "what" and the word that it begins
static std::string WithoutWord(std::string text, const std::string& what)
{
	const size_t at = text.find(what);
	if (at != std::string::npos) text.erase(at, text.find(' ', at + what.size()) - at);
	return text;
}

// Without the number to hit, which has a section of its own (D1056)
static std::string WithoutHit(const std::string& text) { return WithoutWord(WithoutWord(text, " 7="), " hit "); }

// Inputs 7706, seed 7706, 300 times: most hit points 1..60 (and as many hit points), six skills 120..200, dead 0..7 (0 is), whether there is a cure behind it 0..3 (0 is) and a second drain 0..1 (only from 30 hit points on, as he must not die of it), then twice levels -2..5 and WaitingTime, never for good (D1055).
// Both together are at most 5 levels. The lines of LaterSteps without the number to hit, and with three results.
static void DrainOpcodes(VectorFile& file, const std::string& game)
{
	const OpcodePeople people = LaterWorld(game);
	Actor* who = people.who;
	// a constitution without a bonus, so that the hit points that are there are always enough
	Put(who, { { IE_LORE, 20 }, { IE_CON, 11 } });
	who->RefreshEffects();
	const SavedPerson start(who);
	const int opcode = OpcodeNumber("LevelDrainModifier");
	if (opcode < 0) Fail(__LINE__);
	Section s(file, "level drain in " + game);
	Seed(7706);
	Inputs in { 7706 };
	for (int n = 0; n < 300; ++n) {
		start.Restore();
		Prepared(who);
		const int most = in.pick(1, 60);
		for (const int skill : drainedSkills) Put(who, { { skill, in.pick(120, 200) } });
		const bool isDead = in.pick(0, 7) == 0;
		const bool isCured = in.pick(0, 3) == 0;
		const bool isTwice = in.pick(0, 1) != 0 && most > 29;
		Put(who, { { IE_HITPOINTS, most }, { IE_MAXHITPOINTS, most } });
		if (isDead) Put(who, { { IE_STATE_ID, STATE_DEAD } });
		Events();
		const SavedPerson before(who);
		std::string results;
		int left = 5;
		for (int i = 0; i < 2; ++i) {
			const int levels = std::min(in.pick(-2, 5), left);
			WaitingTime time(in);
			time.Ends();
			if (i && !isTwice) continue;
			left -= std::max(levels, 0);
			results += (i ? "," : "") + AddedOrNone(people.other, who, opcode, levels, 0, time);
		}
		if (isCured) results += "," + AddedBy(people.other, who, OpcodeEffect(OpcodeNumber("Cure:LevelDrain"), 0, 0, FX_DURATION_DELAY_LIMITED, 1));
		StepsAt(s, n, results, who, laterTicks, [&] { return WithoutHit(OpcodeFacts(before)) + StateMore(who); });
	}
}

// ---- stage 3, slice 2: protections (T780 to T783) ----

// Ten bounces, and from 10 on eight protections
static const std::vector<const char*> guardOpcodes {
	"Bounce:Projectile", "Bounce:Opcode", "Bounce:SpellLevel", "Bounce:SpellLevelDec", "Bounce:School", "Bounce:SecondaryType", "Bounce:SchoolDec", "Bounce:SecondaryTypeDec", "Bounce:Spell", "Bounce:SpellDec",
	"Protection:SpellLevelDec", "Protection:School", "Protection:SecondaryType", "Protection:SchoolDec", "Protection:SecondaryTypeDec", "Protection:Spell", "Protection:Spell2", "Protection:SpellDec",
};

static bool CountsInStat(const std::string& name) { return name.compare(0, 11, "Protection:") == 0 && name.compare(name.size() - 3, 3, "Dec") == 0; }

// What becomes of a spell of "caster" with one effect. It is named like its first effect, or D971 is seen.
static std::string SpellAnswer(const Actor* caster, Actor* who, int projectile, int power, int school, int type, const std::string& source)
{
	auto fx = OpcodeEffect(MARK, 0, 0, FX_DURATION_INSTANT_PERMANENT_AFTER_BONUSES, 0);
	fx->CasterID = caster->GetGlobalID();
	fx->Projectile = projectile;
	fx->Power = power;
	fx->PrimaryType = school;
	fx->SecondaryType = type;
	fx->Resistance = FX_CAN_DISPEL;
	fx->SourceRef = fx->Resource = ResRef(source);
	EffectQueue queue;
	queue.AddEffect(std::move(fx));
	const int answer = queue.CheckImmunity(who);
	return answer == 0 ? "resisted" : answer == 1 ? "hit" : "bounced";
}

// Inputs 7711, seed 7711, 500 times: row of guardOpcodes ("-" for one that the game does not have), first parameter -1..3, second one 0..2, resource 0..2 (0 its source SPWI101, 1 SPWI102, 2 none), a bounce of projectiles in the base 0..3 (0 has it),
// WaitingTime, a second one in the list 0..3 (0 has it): its row 10..17 (two bounces are D1049) and its numbers as those of the first one. Each line has a spell of the enemy before the facts: projectile, level, school, type 0..2 and source 0..1 (SPWI101,
// SPWI102). "number added result answer OpcodeFacts", then "number ticks answer OpcodeFacts" with laterTicks. Without the stat 203 if one of them is a protection that counts (D1164).
static void GuardOpcodes(VectorFile& file, const std::string& game)
{
	const OpcodePeople people = LaterWorld(game);
	Actor* who = people.who;
	const SavedPerson start(who);
	const std::vector<const char*> names { "SPWI101", "SPWI102", "" };
	Section s(file, "opcodes that bounce and protect in " + game);
	Seed(7711);
	Inputs in { 7711 };
	for (int n = 0; n < 500; ++n) {
		start.Restore();
		Prepared(who);
		const int which = in.pick(0, 17);
		const int first = in.pick(-1, 3);
		const int second = in.pick(0, 2);
		const int resource = in.pick(0, 2);
		const bool hasBounce = in.pick(0, 3) == 0;
		const WaitingTime time(in);
		const bool hasOther = in.pick(0, 3) == 0;
		const int other = in.pick(10, 17);
		const int otherFirst = in.pick(-1, 3);
		const int otherSecond = in.pick(0, 2);
		const int otherResource = in.pick(0, 2);
		if (hasBounce) Put(who, { { IE_BOUNCE, BNC_PROJECTILE } });
		Events();
		const SavedPerson before(who);
		const auto made = [&](int row, int parameter1, int parameter2, int name, int timing, ieDword duration) {
			auto fx = OpcodeEffect(OpcodeNumber(guardOpcodes[row]), parameter1, parameter2, timing, duration);
			fx->SourceRef = ResRef("SPWI101");
			fx->Resource = ResRef(names[name]);
			return fx;
		};
		if (hasOther && OpcodeNumber(guardOpcodes[other]) >= 0) who->fxqueue.AddEffect(made(other, otherFirst, otherSecond, otherResource, FX_DURATION_INSTANT_PERMANENT_AFTER_BONUSES, 0));
		const std::string result = OpcodeNumber(guardOpcodes[which]) < 0 ? "-" : AddedBy(people.other, who, made(which, first, second, resource, time.timing, time.duration));
		const bool hides = CountsInStat(guardOpcodes[which]) || (hasOther && CountsInStat(guardOpcodes[other]));
		StepsAt(s, n, result, who, laterTicks, [&] {
			const int projectile = in.pick(0, 2);
			const int power = in.pick(0, 2);
			const int school = in.pick(0, 2);
			const int type = in.pick(0, 2);
			const int source = in.pick(0, 1);
			const std::string answer = SpellAnswer(people.other, who, projectile, power, school, type, names[source]);
			const std::string facts = OpcodeFacts(before);
			return answer + " " + (hides ? WithoutWord(facts, " 203=") : facts);
		});
	}
}

// Enchantment and flags
static const std::vector<std::pair<int, ieDword>> guardedWeapons {
	{ 0, 0 }, { 1, 0 }, { 1, IE_INV_ITEM_MAGICAL }, { 2, IE_INV_ITEM_MAGICAL }, { 3, IE_INV_ITEM_MAGICAL | IE_INV_ITEM_SILVER }, { 0, IE_INV_ITEM_SILVER }, { 0, IE_INV_ITEM_TWOHANDED }, { 4, IE_INV_ITEM_MAGICAL | IE_INV_ITEM_TWOHANDED },
	{ 0, IE_INV_ITEM_CURSED }, { 1, IE_INV_ITEM_MAGICAL | IE_INV_ITEM_CURSED }, { 0, IE_INV_ITEM_COLDIRON }, { 5, IE_INV_ITEM_MAGICAL | IE_INV_ITEM_SILVER | IE_INV_ITEM_TWOHANDED | IE_INV_ITEM_CURSED | IE_INV_ITEM_COLDIRON },
};

// A digit for each of guardedWeapons: 1 if he is protected from it
static std::string ProtectedFrom(const Actor* who)
{
	std::string text;
	const int opcode = OpcodeNumber("Protection:Weapons");
	for (const auto& weapon : guardedWeapons) text += (who->fxqueue.*Get(ImmuneToWeapon()))(opcode, weapon.first, weapon.second) ? '1' : '0';
	return text;
}

// Inputs 7712, seed 7712, 200 times: kind 0..12 (12 is 14, as 12 and 13 are D1047), level 0..4, WaitingTime with 0 and 1 instead of 3 and 4 (D1009). "number added result OpcodeFacts weapons", then "number ticks OpcodeFacts weapons" after 0, 3 and 61 ticks
static void WeaponOpcodes(VectorFile& file, const std::string& game)
{
	const OpcodePeople people = LaterWorld(game);
	Actor* who = people.who;
	const SavedPerson start(who);
	Section s(file, "protection from weapons in " + game);
	Seed(7712);
	Inputs in { 7712 };
	for (int n = 0; n < 200; ++n) {
		start.Restore();
		Prepared(who);
		const int kind = in.pick(0, 12);
		const int level = in.pick(0, 4);
		WaitingTime time(in);
		if (time.timing == FX_DURATION_DELAY_LIMITED) time.timing = FX_DURATION_INSTANT_LIMITED;
		if (time.timing == FX_DURATION_DELAY_PERMANENT) time.timing = FX_DURATION_INSTANT_PERMANENT;
		Events();
		const SavedPerson before(who);
		const std::string result = AddedOrNone(people.other, who, OpcodeNumber("Protection:Weapons"), level, kind == 12 ? 14 : kind, time);
		StepsAt(s, n, result, who, { 0, 3, 61 }, [&] { return OpcodeFacts(before) + " " + ProtectedFrom(who); });
	}
}

// The names of the pictures on somebody, sorted. One that plays its end does not count and goes, or D989 is seen.
static std::string PicturesMore(Actor* who)
{
	std::vector<std::string> names;
	for (auto iter = who->vfxQueue.begin(); iter != who->vfxQueue.end();) {
		if ((*iter)->Phase != P_RELEASE) {
			names.push_back(Lower(Text((*iter)->ResName)));
			++iter;
			continue;
		}
		for (auto entry = who->vfxDict.begin(); entry != who->vfxDict.end(); ++entry) {
			if (entry->second != iter->get()) continue;
			who->vfxDict.erase(entry);
			break;
		}
		iter = who->vfxQueue.erase(iter);
	}
	std::sort(names.begin(), names.end());
	return "; pictures " + (names.empty() ? "-" : Listed(names, ","));
}

// ColorMore, and the palette of the body if it is held
static std::string HeldMore(const Actor* who)
{
	const CharAnimations* figure = who->GetAnims();
	return ColorMore(who) + (figure && figure->lockPalette ? fmt::format(" {:016x}", PaletteHash(figure->PartPalettes[PaletteType::MAIN])) : "");
}

// Inputs 7713, 300 times, each with the seed 7713 + number: opcode 0..6 of "names" (6 the cure of the sanctuary), second parameter 0..3 (1 if there are a sanctuary and an entanglement, which can share a picture), dead 0..5 (0 is), what he is 0..9 (0 and 1
// with the spell state 29 or 55, which a refresh takes away), a member 0..1, WaitingTime, a second opcode 0..1 (1 has it) 0..6 with the same second parameter, WaitingTime. Nothing else has an overlay beside a sanctuary (D1064).
// The lines of StepsAt with laterTicks: OpcodeFacts, StateMore, HeldMore and PicturesMore.
static void OverlayOpcodes(VectorFile& file, const std::string& game)
{
	const OpcodePeople people = LaterWorld(game, true);
	Map* map = people.who->GetCurrentArea();
	const std::vector<const char*> names { "Overlay:Sanctuary", "Overlay:Entangle", "Overlay:MinorGlobe", "Overlay:ShieldGlobe", "Overlay:Web", "Overlay:Grease", "Cure:Sanctuary" };
	Section s(file, "opcodes of overlays in " + game);
	Inputs in { 7713 };
	for (int n = 0; n < 300; ++n) {
		const int which = in.pick(0, 6);
		int second = in.pick(0, 3);
		const bool isDead = in.pick(0, 5) == 0;
		const int state = in.pick(0, 9);
		const bool joins = in.pick(0, 1) != 0;
		const WaitingTime time(in);
		const bool isTwice = in.pick(0, 1) != 0;
		const int other = in.pick(0, 6);
		const WaitingTime otherTime(in);
		if (isTwice && which + other == 1) second = 1;
		Actor* who = NewTarget(map, 7713 + n, { { IE_STATE_ID, isDead ? STATE_DEAD : 0 } }, joins);
		who->RefreshEffects();
		if (state < 2) who->SetSpellState(state ? SS_AEGIS : SS_FREEACTION);
		Events();
		Seed(7713 + n);
		const SavedPerson before(who);
		std::string results = AddedOrNone(people.other, who, OpcodeNumber(names[which]), 0, second, time);
		if (isTwice) results += "," + AddedOrNone(people.other, who, OpcodeNumber(names[other]), 0, second, otherTime);
		StepsAt(s, n, results, who, laterTicks, [&] { return OpcodeFacts(before) + StateMore(who) + HeldMore(who) + PicturesMore(who); });
		Gone(map, who);
	}
}

// Inputs 7714, 400 times, each with the seed 7714 + number: a MirrorImage or a stone skin 0..1, a mage 0..1 of the level 0..30, second parameter 0..1, skins 0..5, dead 0..5 (0 is), a sound of its own 0..1 (1 is OWNSOUND), WaitingTime, another one 0..3
// (0 the same opcode, 1 eight or fewer images in the list for the first opcode), images 0..8, its second parameter 0..1, WaitingTime. Behind each line a hit 0..2 (0 is) takes 1..3 of all images or skins.
// The lines of StepsAt with laterTicks: OpcodeFacts, StateMore and HeldMore.
static void ImageOpcodes(VectorFile& file, const std::string& game)
{
	const OpcodePeople people = LaterWorld(game);
	Map* map = people.who->GetCurrentArea();
	const int modifier = OpcodeNumber("MirrorImageModifier");
	Section s(file, "opcodes of images and skins in " + game);
	Inputs in { 7714 };
	for (int n = 0; n < 400; ++n) {
		const bool isSkin = in.pick(0, 1) != 0;
		const bool isMage = in.pick(0, 1) != 0;
		const int level = in.pick(0, 30);
		const int kind = in.pick(0, 1);
		const int skins = in.pick(0, 5);
		const bool isDead = in.pick(0, 5) == 0;
		const bool hasSound = in.pick(0, 1) != 0;
		const WaitingTime time(in);
		const int another = in.pick(0, 3);
		const int images = in.pick(0, 8);
		const int otherKind = in.pick(0, 1);
		const WaitingTime otherTime(in);
		Actor* who = NewTarget(map, 7714 + n, { { IE_CLASS, isMage ? 1 : 2 }, { IE_LEVEL, level }, { IE_STATE_ID, isDead ? STATE_DEAD : 0 } }, true);
		who->RefreshEffects();
		Events();
		Seed(7714 + n);
		const SavedPerson before(who);
		const int opcode = OpcodeNumber(isSkin ? "StoneSkinModifier" : "MirrorImage");
		const int counter = isSkin ? opcode : modifier;
		const auto added = [&](int parameter2, const WaitingTime& when) -> std::string {
			if (opcode < 0) return "-";
			auto fx = OpcodeEffect(opcode, isSkin ? skins : 0, parameter2, when.timing, when.duration);
			if (hasSound) fx->Resource = ResRef("OWNSOUND");
			return AddedBy(people.other, who, std::move(fx));
		};
		if (another == 1 && !isSkin) InList(who, modifier, images, otherKind);
		std::string results = added(kind, time);
		if (another == 0) results += "," + added(otherKind, otherTime);
		StepsAt(s, n, results, who, laterTicks, [&] {
			const std::string facts = OpcodeFacts(before) + StateMore(who) + HeldMore(who);
			const bool isHit = in.pick(0, 2) == 0;
			const int taken = in.pick(1, 3);
			EffectRef ref { isSkin ? "StoneSkinModifier" : "MirrorImageModifier", -1 };
			if (isHit && counter >= 0) who->fxqueue.DecreaseParam1OfEffect(ref, taken);
			return facts;
		});
		Gone(map, who);
	}
}

// Inputs 7715, seed 7715, 300 times: opcode 0..3 of "names", level 0..9, school or type 0..2, WaitingTime, 0..8 marks, each with a source 0..2 (SPWI101 to SPWI103), school 0..2, type 0..2, level 0..9 and timing 0..2 (1, 2, 9). The dispelling one has the source
// SPWI110 and the school and type 9, as C++ also finds one that is over. The lines of StepsAt with laterTicks: OpcodeFacts.
static void SchoolOpcodes(VectorFile& file, const std::string& game)
{
	const OpcodePeople people = LaterWorld(game);
	core->GetDictionary().Set("EnableRollFeedback", 1);
	Actor* who = people.who;
	const SavedPerson start(who);
	const std::vector<const char*> names { "DispelSchool", "DispelSecondaryType", "DispelSchoolOne", "DispelSecondaryTypeOne" };
	const std::vector<const char*> sources { "SPWI101", "SPWI102", "SPWI103" };
	Section s(file, "opcodes that dispel a school in " + game);
	Seed(7715);
	Inputs in { 7715 };
	for (int n = 0; n < 300; ++n) {
		start.Restore();
		Prepared(who);
		const int which = in.pick(0, 3);
		const int level = in.pick(0, 9);
		const int kind = in.pick(0, 2);
		const WaitingTime time(in);
		const int marks = in.pick(0, 8);
		Events();
		const SavedPerson before(who);
		for (int i = 0; i < marks; ++i) {
			const int source = in.pick(0, 2);
			const int school = in.pick(0, 2);
			const int type = in.pick(0, 2);
			const int power = in.pick(0, 9);
			const int timing = in.pick(0, 2);
			auto mark = OpcodeEffect(MARK, i, 0, std::vector<int> { FX_DURATION_INSTANT_PERMANENT, FX_DURATION_INSTANT_WHILE_EQUIPPED, FX_DURATION_INSTANT_PERMANENT_AFTER_BONUSES }[timing], 0);
			mark->SourceRef = ResRef(sources[source]);
			mark->PrimaryType = school;
			mark->SecondaryType = type;
			mark->Power = power;
			who->fxqueue.AddEffect(std::move(mark));
		}
		std::string result = "-";
		if (OpcodeNumber(names[which]) >= 0) {
			auto fx = OpcodeEffect(OpcodeNumber(names[which]), level, kind, time.timing, time.duration);
			fx->SourceRef = ResRef("SPWI110");
			fx->PrimaryType = fx->SecondaryType = 9;
			result = AddedBy(people.other, who, std::move(fx));
		}
		StepsAt(s, n, result, who, laterTicks, [&] { return OpcodeFacts(before); });
	}
}

// Inputs 7716, seed 7716, 400 times: opcode 0..9 (0 to 3 DetectAlignment, 4 and 5 Reveal:Magic, 6 Reveal:Area, 7 Dither, 8 Reveal:Creatures, 9 VisualAnimationEffect, "-" for one that the game does not have), kind 0..5, alignment 0..9 of "alignments", first
// parameter 0..2 (0, 0x336699ff, 0xff; for the area 0..1), a mark 0..2 (0 none, 1 one that can be dispelled, 2 one that cannot), speed 0..1 (1 is 20), whether the map is known 0..1, whether there is a target 0..3 (only for the area, 0 is without),
// WaitingTime. The lines of StepsAt with laterTicks: OpcodeFacts, ColorMore and the hash of the known map.
static void RevealOpcodes(VectorFile& file, const std::string& game)
{
	const OpcodePeople people = LaterWorld(game);
	Actor* who = people.who;
	Map* map = who->GetCurrentArea();
	const SavedPerson start(who);
	const std::vector<const char*> names { "DetectAlignment", "DetectAlignment", "DetectAlignment", "DetectAlignment", "Reveal:Magic", "Reveal:Magic", "Reveal:Area", "Dither", "Reveal:Creatures", "VisualAnimationEffect" };
	const std::vector<int> alignments { 0, 0x11, 0x12, 0x13, 0x21, 0x22, 0x23, 0x31, 0x32, 0x33 };
	const std::vector<ieDword> colors { 0, 0x336699ff, 0xff };
	Section s(file, "opcodes that reveal in " + game);
	Seed(7716);
	Inputs in { 7716 };
	for (int n = 0; n < 400; ++n) {
		start.Restore();
		Prepared(who);
		const int which = in.pick(0, 9);
		const int kind = in.pick(0, 5);
		const int alignment = in.pick(0, 9);
		const int color = in.pick(0, 2);
		const int mark = in.pick(0, 2);
		const bool hasSpeed = in.pick(0, 1) != 0;
		const bool isKnown = in.pick(0, 1) != 0;
		const bool hasTarget = in.pick(0, 3) != 0 || which != 6;
		const WaitingTime time(in);
		const bool isMagic = which == 4 || which == 5;
		Put(who, { { IE_ALIGNMENT, alignments[alignment] } });
		map->FillExplored(isKnown);
		Events();
		const SavedPerson before(who);
		if (mark) {
			auto fx = OpcodeEffect(MARK, 0, 0, FX_DURATION_INSTANT_PERMANENT_AFTER_BONUSES, 0);
			fx->Resistance = mark == 1 ? FX_CAN_DISPEL : FX_NO_RESIST_NO_DISPEL;
			who->fxqueue.AddEffect(std::move(fx));
		}
		std::string result = "-";
		const int opcode = OpcodeNumber(names[which]);
		if (opcode >= 0) {
			auto fx = OpcodeEffect(opcode, which == 6 ? color % 2 : colors[color], isMagic ? (hasSpeed ? 20 << 16 : 0) : kind, time.timing, time.duration);
			EffectQueue queue;
			queue.SetOwner(people.other);
			result = ResultName(queue.AddEffect(std::move(fx), people.other, hasTarget ? who : nullptr, who->Pos));
		}
		StepsAt(s, n, result, who, laterTicks, [&] { return OpcodeFacts(before) + ColorMore(who) + fmt::format(" map {:016x}", BitsHash(map->ExploredBitmap)); });
	}
}

// ---- stage 3, slice 3: bodies (T784 to T788) ----

// The effects of gemrb/tests/resources/effects/bodies, and ECAST
static Files BodyFiles()
{
	Files files { { "ecast.spl", ReadAll(RepoPath("gemrb/tests/resources/effects/ecast.spl")) } };
	for (const auto& path : FilesIn("gemrb/tests/resources/effects/bodies", ".eff")) files[path.substr(path.rfind('/') + 1)] = ReadAll(RepoPath(path));
	return files;
}

// WearAndHold, where also what is no weapon has its effects
static void WearForReal(Actor* who, const std::string& things, const std::string& used)
{
	WearAndHold(who, things, used);
	for (int slot = 0; slot < who->inventory.GetSlotCount(); ++slot) {
		const int effect = core->QuerySlotEffects(slot);
		const bool isWorn = effect == SLOT_EFFECT_ITEM || effect == SLOT_EFFECT_HEAD || effect == SLOT_EFFECT_LEFT;
		if (isWorn && !who->inventory.IsSlotEmpty(slot)) who->inventory.EquipItem(slot);
	}
}

static std::string PartyText()
{
	const Game* game = core->GetGame();
	std::string text;
	for (int i = 0; i < game->GetPartySize(false); ++i) text += fmt::format("{}{}", i ? "," : "", Id(game->GetPC(i, false)));
	return text.empty() ? "-" : text;
}

// Inputs 7721, 400 times, each with the seed 7721 + number: opcode 0..3 (Item:Equip, CreateInventory, RemoveInventory, CreateInSlot), things and what is in use 0..8 of "gears" (only the first five for an effect that waits or has an end, as a second thing in use
// shows D1059 and D1161 there), armor and daggers instead of the things in IWD2 whose opcode of the armor class is of a later stage, a place 0..13 of "places" for Item:Equip, the last four as numbers, and its header 0..1, count of the names 1..3, the first one 0..4 of "names", the next ones behind it, charges 0..3, a row 0..the number of slots + 1 of
// slottype.2da for CreateInSlot (not the one of the fists), its name 0..3 (0 has none, 1 WQUEST, else WDART), what goes 0..8 (0 to 5 by name, 6 and 7 by the flags 1000, 8 everything), a member 0..1, a familiar 0..3 (0 is, if he is no member), a full
// backpack 0..3 (0 is), WaitingTime. Item:Equip works at once only, with one of the timings 0, 1 and 9 (D1058), and CreateInSlot without a name has no end, as Item:Remove would then take anything.
// The lines of StepsAt with laterTicks: OpcodeFacts, ThingsMore, and for a familiar those of the first member; then with a full backpack "number pile" with what lies at their places.
static void CarriedOpcodes(VectorFile& file, const std::string& game)
{
	const OpcodePeople people = LaterWorld(game);
	Map* map = people.who->GetCurrentArea();
	std::vector<std::pair<std::string, std::string>> gears {
		{ "-", "-" }, { "w0:wsword^1000", "w0" }, { "r0:wring b0:wring i0:wpotion*2", "-" }, { "a:warmor b0:warmor^1000 b1:wdagger^1000", "-" }, { "b0:wsword b1:warrow*5 b2:wpotion*3 i0:wpotion*2", "-" },
		{ "w0:wsword^1000 r0:wring^1000 h:whelm b0:wring", "w0" }, { "w0:wbow w1:wsword q0:warrow*5 b0:warrow*3", "w0" }, { "w0:wdagger w1:wsword b0:wsword s0:wshield", "w1" }, { "m0:wdagger w0:wsword a:warmor h:whelm^1000", "m0" },
	};
	if (game == "iwd2") {
		for (auto& gear : gears) {
			for (const auto& other : std::vector<std::pair<std::string, std::string>> { { "wsword", "wdagger" }, { "wring", "warmor" }, { "whelm", "warmor" }, { "s0:wshield", "b1:wdagger" } }) {
				for (size_t at; (at = gear.first.find(other.first)) != std::string::npos;) gear.first.replace(at, other.first.size(), other.second);
			}
		}
	}
	const std::vector<const char*> places { "w0", "w1", "s0", "q0", "h", "a", "r0", "i0", "b0", "m0" };
	const std::vector<ieDword> codes { 65536, 65537, 65535, 1000 };
	const std::vector<const char*> names { "wring", "wpotion", "wquest", "warrow", "wdagger", "wring", "wpotion" };
	const std::vector<const char*> taken { "wsword", "warrow", "wpotion", "wring", "wdagger", "warmor" };
	const char* const opcodes[] = { "Item:Equip", "Item:CreateInventory", "Item:RemoveInventory", "Item:CreateInSlot" };
	Section s(file, "opcodes of carried things in " + game);
	Inputs in { 7721 };
	for (int n = 0; n < 400; ++n) {
		const int which = in.pick(0, 3);
		size_t worn = in.pick(0, 8);
		const size_t place = in.pick(0, 13);
		const int header = in.pick(0, 1);
		const int count = in.pick(1, 3);
		const int first = in.pick(0, 4);
		const int charges[] = { in.pick(0, 3), in.pick(0, 3), in.pick(0, 3) };
		ieDword row = in.pick(0, core->GetInventorySize() + 1);
		const int made = in.pick(0, 3);
		const int gone = in.pick(0, 8);
		const bool joins = in.pick(0, 1) != 0;
		const bool isFamiliar = in.pick(0, 3) == 0 && !joins;
		const bool isFull = in.pick(0, 3) == 0;
		WaitingTime time(in);
		if (which == 0 && time.timing != FX_DURATION_INSTANT_PERMANENT && time.timing != FX_DURATION_INSTANT_PERMANENT_AFTER_BONUSES) time.timing = FX_DURATION_INSTANT_LIMITED;
		if (which == 3 && made == 0) {
			if (time.timing == FX_DURATION_INSTANT_LIMITED || time.timing == FX_DURATION_INSTANT_LIMITED_TICKS) time.timing = FX_DURATION_INSTANT_PERMANENT;
			if (time.timing == FX_DURATION_DELAY_LIMITED) time.timing = FX_DURATION_DELAY_PERMANENT;
		}
		const bool isAtOnce = time.timing == FX_DURATION_INSTANT_PERMANENT || time.timing == FX_DURATION_INSTANT_WHILE_EQUIPPED || time.timing == FX_DURATION_INSTANT_PERMANENT_AFTER_BONUSES;
		if (which && !isAtOnce) worn = std::min<size_t>(worn, 4);
		// An arrow in use must stay one
		if (which == 3 && worn == 6) worn = 0;
		if (core->QuerySlot(row) == ieDword(Inventory::GetFistSlot())) ++row;
		Actor* who = NewTarget(map, 7721 + n, { { IE_EA, isFamiliar ? EA_FAMILIAR : joins ? EA_PC : EA_NEUTRAL } }, joins);
		if (!joins) {
			// those of the creature in IWD2 come from its file
			who->PCStats->QuickWeaponSlots = { 0xffff };
			who->PCStats->QuickWeaponHeaders = { 0xffff };
		}
		Wear(people.who, "-");
		if (which) WearForReal(who, gears[worn].first, gears[worn].second); else WearAndHold(who, gears[worn].first, gears[worn].second);
		if (isFull) FillSlots(isFamiliar ? people.who : who, true);
		who->RefreshEffects();
		Events();
		Seed(7721 + n);
		const SavedPerson before(who);
		auto fx = OpcodeEffect(OpcodeNumber(opcodes[which]), 0, 0, time.timing, time.duration);
		if (which == 0) {
			fx->Parameter1 = header;
			fx->Parameter2 = place < places.size() ? ieDword(SlotOf(places[place])) : codes[place - places.size()];
		} else if (which == 2) {
			if (gone < 6) fx->Resource = ResRef(taken[gone]);
			if (gone == 6 || gone == 7) {
				fx->Parameter1 = IE_INV_ITEM_CURSED;
				fx->Parameter2 = 1;
			}
		} else {
			fx->Parameter1 = charges[0];
			fx->Parameter3 = charges[1];
			fx->Parameter4 = charges[2];
			if (which == 1) {
				fx->Resource = ResRef(names[first]);
				if (count > 1) fx->Resource2 = ResRef(names[first + 1]);
				if (count > 2) fx->Resource3 = ResRef(names[first + 2]);
			} else {
				fx->Parameter2 = row;
				if (made) fx->Resource = ResRef(made == 1 ? "wquest" : "wdart");
			}
		}
		const auto facts = [&] { return OpcodeFacts(before) + ThingsMore(who) + (isFamiliar ? ThingsMore(people.who) : ""); };
		StepsAt(s, n, AddedBy(people.other, who, std::move(fx)), who, laterTicks, facts);
		if (isFull) {
			const std::string pile = Pile(map, who->Pos);
			s.Line("{} pile {} {}", n, pile, Pile(map, people.who->Pos));
		}
		if (who->InParty) core->GetGame()->LeaveParty(who, false); // else the first member gets his fists in HOW
		Gone(map, who);
	}
}

// "; slot in use, stance", then "leaves" if so
static std::string BodyMore(const Actor* who)
{
	return fmt::format("; slot {} stance {}{}", who->inventory.GetEquipped(), int(who->GetStance()), who->GetInternalFlag() & IF_CLEANUP ? " leaves" : "");
}

// Inputs 7722, 300 times, each with the seed 7722 + number: a mage 0..1, a member 0..1, things and what is in use 0..2 of "gears" (the sword changes the armor class with an opcode of its own in IWD2, which is of a later stage), 1..3 polymorphs, each with a creature 0..2 (RABBIT, RIDDLER, one without a file), a kind 0..1 (always 0 in IWD2, D1054) and
// WaitingTime, which is 0 instead of 3 and 9 instead of 4 for a creature with a file (D1060). The lines of StepsAt with refreshes after 0, 7, 60 and 91 ticks: OpcodeFacts and BodyMore.
static void PolymorphOpcodes(VectorFile& file, const std::string& game)
{
	const OpcodePeople people = LaterWorld(game);
	Map* map = people.who->GetCurrentArea();
	const std::vector<std::pair<const char*, const char*>> gears { { "-", "-" }, { game == "iwd2" ? "w0:wdagger" : "w0:wsword", "w0" }, { game == "iwd2" ? "m0:wdagger w0:wdagger" : "m0:wdagger w0:wsword", "m0" } };
	const std::vector<const char*> creatures { "RABBIT", "RIDDLER", "NOFILE" };
	Section s(file, "polymorphs in " + game);
	Inputs in { 7722 };
	for (int n = 0; n < 300; ++n) {
		const bool isMage = in.pick(0, 1) != 0;
		const bool joins = in.pick(0, 1) != 0;
		const auto& gear = gears[in.pick(0, 2)];
		const int count = in.pick(1, 3);
		Actor* who = NewTarget(map, 7722 + n, { { IE_CLASS, isMage ? 1 : 2 } }, joins);
		WearAndHold(who, gear.first, gear.second);
		who->RefreshEffects();
		Events();
		Seed(7722 + n);
		const SavedPerson before(who);
		std::string results;
		for (int i = 0; i < count; ++i) {
			const int creature = in.pick(0, 2);
			const int kind = in.pick(0, 1);
			WaitingTime time(in);
			if (creature < 2 && time.timing == FX_DURATION_DELAY_LIMITED) time.timing = FX_DURATION_INSTANT_LIMITED;
			if (creature < 2 && time.timing == FX_DURATION_DELAY_PERMANENT) time.timing = FX_DURATION_INSTANT_PERMANENT_AFTER_BONUSES;
			auto fx = OpcodeEffect(OpcodeNumber("Polymorph"), 0, game == "iwd2" ? 0 : kind, time.timing, time.duration);
			fx->Resource = ResRef(creatures[creature]);
			results += (i ? "," : "") + AddedBy(people.other, who, std::move(fx));
		}
		StepsAt(s, n, results, who, { 0, 7, 60, 91 }, [&] { return OpcodeFacts(before) + BodyMore(who); });
		Gone(map, who);
	}
}

// Inputs 7723, 400 times, each with the seed 7723 + number: opcode 0..2 of "words", limit 0..3 (0 has none, else 1..100), hit points 1..120, 0..4 (0 is the limit itself), the stat 0..5 (0 strength, 1 constitution, 2 and 3 the
// highest hit points and the kind 2 of IE, but the constitution for the stun, D1162, else hit points), sides or rounds 0..6, one of the seven eyes 0..13 (from 7 on none), blood rage 0..5 (0 has it), a dead one 0..7 (0 is), a cutscene 0..7
// (0 is), a member 0..1, caster 0..3 (the member, an enemy, a door, nobody), WaitingTime. A stranger is an enemy that is worth 100 points. The second parameter of a State:Stun in the list is written as "-", as Blood clears it (D1162).
// The lines of StepsAt with refreshes after 0, 7, 61, 120, 600 and 1900 ticks: OpcodeFacts, HarmMore and the experience of the member.
static void WordOpcodes(VectorFile& file, const std::string& game)
{
	const OpcodePeople people = LaterWorld(game);
	Map* map = people.who->GetCurrentArea();
	Scriptable* const casters[] = { people.who, people.other, map->TMap->GetDoor(size_t(0)), nullptr };
	const char* const words[] = { "PowerWordKill", "PowerWordStun", "PowerWordSleep" };
	const int limits[] = { 60, 90, 20 };
	Section s(file, "power words in " + game);
	Inputs in { 7723 };
	for (int n = 0; n < 400; ++n) {
		const int which = in.pick(0, 2);
		const bool hasLimit = in.pick(0, 3) != 0;
		const int limit = in.pick(1, 100);
		const int points = in.pick(1, 120);
		const bool isLimit = in.pick(0, 4) == 0;
		const int kind = in.pick(0, 5);
		const int sides = in.pick(0, 6);
		const int eye = in.pick(0, 13);
		const bool isRaging = in.pick(0, 5) == 0;
		const bool isDead = in.pick(0, 7) == 0;
		const bool isCutscene = in.pick(0, 7) == 0;
		const bool joins = in.pick(0, 1) != 0;
		Scriptable* caster = casters[in.pick(0, 3)];
		const WaitingTime time(in);
		const int stat = kind == 0 ? IE_STR : kind == 1 || (kind < 4 && which == 1) ? IE_CON : kind < 4 ? kind - 1 : 0;
		const int used = hasLimit ? limit : limits[which];
		Put(people.who, { { IE_XP, 1000 } });
		Actor* who = NewTarget(map, 7723 + n, { { IE_MAXHITPOINTS, 120 }, { IE_HITPOINTS, isLimit ? used : points }, { IE_XPVALUE, 100 }, { IE_STATE_ID, isDead ? STATE_DEAD : 0 }, { IE_EXTSTATE_ID, eye < 7 ? EXTSTATE_EYE_MIND << eye : 0 } }, joins);
		if (!joins) Put(who, { { IE_EA, EA_ENEMY } });
		if (isRaging) who->SetSpellState(SS_BLOODRAGE);
		const SavedPerson before(who);
		if (eye < 7 && OpcodeNumber(eyeOpcodes[eye]) >= 0) InList(who, OpcodeNumber(eyeOpcodes[eye]), 0, 0);
		if (isCutscene) core->GetGameControl()->SetScreenFlags(ScreenFlags::Cutscene, BitOp::OR);
		const ieDword first = hasLimit ? limit : 0;
		const ieDword second = ieDword(sides << 16 | stat);
		const int opcode = OpcodeNumber(words[which]);
		const std::string result = opcode < 0 ? "-" : AddedBy(caster, who, OpcodeEffect(opcode, first, second, time.timing, time.duration));
		const std::string stun = fmt::format("{}({},", OpcodeNumber("State:Stun"), first);
		StepsAt(s, n, result, who, { 0, 7, 61, 120, 600, 1900 }, [&] {
			std::string text = OpcodeFacts(before) + HarmMore(who) + "; " + StatOf(people.who, IE_XP);
			const size_t at = text.find(stun);
			if (at != std::string::npos) text.replace(at + stun.size(), text.find(')', at) - at - stun.size(), "-");
			return text;
		});
		core->GetGameControl()->SetScreenFlags(ScreenFlags::Cutscene, BitOp::NAND);
		if (who->InParty) core->GetGame()->LeaveParty(who, false); // else the first member gets his fists in HOW
		Gone(map, who);
	}
}

// Inputs 7724, 400 times, each with the seed 7724 + number: opcode 0..4 (State:Petrification, State:Imprisonment twice, Maze, Cure:Imprisonment), who it is 0..4 (0 a member, 1 a member whose party is dead, 2 and 3 a familiar, else a stranger), is_variable 0..3,
// a fight 0..1, a cutscene 0..3 (0 is), the eye of stone 0..3 (0 has it), the allegiance of a stranger 0..1 (neutral, enemy), an action that waits 0..1, what the cure meets 0..3 (a prison and a maze in the list, by its bits), WaitingTime. The maze has the
// second parameter 1 (D1166). Before each case the block of familiars is set and the owner of the familiar is 3.
// "number added result OpcodeFacts BodyMore; party, block of familiars, owner, whether he is in the area and among those outside of the party", then the triggers and the morale of the member and the enemy, and the same in refreshes after laterTicks, until he is out of
// the area. Once a prison has worked, only its first line has the triggers and the morale, also his own (D1063).
static void PrisonOpcodes(VectorFile& file, const std::string& game)
{
	const OpcodePeople people = LaterWorld(game);
	Map* map = people.who->GetCurrentArea();
	Game* const play = core->GetGame();
	const char* const names[] = { "State:Petrification", "State:Imprisonment", "State:Imprisonment", "Maze", "Cure:Imprisonment" };
	Section s(file, "stone, prison and maze in " + game);
	Inputs in { 7724 };
	for (int n = 0; n < 400; ++n) {
		const int which = in.pick(0, 4);
		const int role = in.pick(0, 4);
		const int isVariable = in.pick(0, 3);
		const bool isFight = in.pick(0, 1) != 0;
		const bool isCutscene = in.pick(0, 3) == 0;
		const bool hasEye = in.pick(0, 3) == 0;
		const int allegiance = in.pick(0, 1) ? EA_ENEMY : EA_NEUTRAL;
		const bool isBusy = in.pick(0, 1) != 0;
		const int held = in.pick(0, 3);
		const WaitingTime time(in);
		const bool isFamiliar = role == 2 || role == 3;
		Put(people.who, { { IE_STATE_ID, role == 1 ? STATE_DEAD : 0 }, { IE_MORALE, 10 } });
		Put(people.other, { { IE_MORALE, 10 } });
		Actor* who = NewTarget(map, 7724 + n, { { IE_MORALE, 10 }, { IE_EXTSTATE_ID, hasEye ? EXTSTATE_EYE_STONE : 0 } }, role < 2);
		if (role > 1) Put(who, { { IE_EA, isFamiliar ? EA_FAMILIAR : allegiance } });
		if (isFamiliar) play->AddNPC(who);
		play->familiarBlock = true;
		play->FamiliarOwner = 3;
		play->CombatCounter = isFight ? 150 : 0;
		for (Actor* one : { people.who, people.other, who }) (one->*Get(TriggersOf())).clear();
		Events();
		const SavedPerson before(who);
		if (hasEye && OpcodeNumber("EyeOfStone") >= 0) InList(who, OpcodeNumber("EyeOfStone"), 0, 0);
		if (which == 4 && held & 1) InList(who, OpcodeNumber("State:Imprisonment"), 0, 0, 1);
		if (which == 4 && held & 2) InList(who, OpcodeNumber("Maze"), 0, 1);
		if (isBusy) who->AddActionInFront(MakeOrder(63, 0, Point(), false));
		if (isCutscene) core->GetGameControl()->SetScreenFlags(ScreenFlags::Cutscene, BitOp::OR);
		bool isTold = false;
		const auto facts = [&] {
			const auto prison = who->fxqueue.HasOpcode(OpcodeNumber("State:Imprisonment"));
			std::string text = OpcodeFacts(before) + BodyMore(who);
			if (isTold) text = WithoutWord(text, fmt::format(" {}=", int(IE_MORALE)));
			text += fmt::format("; party {} {} {} {} {}", PartyText(), int(play->familiarBlock), play->FamiliarOwner, int(who->GetCurrentArea() != nullptr), int(play->InStore(who) >= 0));
			if (!isTold) text += fmt::format("; {} {} {} {} {}", Triggers(who), Triggers(people.who), StatOf(people.who, IE_MORALE), Triggers(people.other), StatOf(people.other, IE_MORALE));
			if (prison && !prison->FirstApply) isTold = true;
			return text;
		};
		auto fx = OpcodeEffect(OpcodeNumber(names[which]), 0, which == 3 ? 1 : 0, time.timing, time.duration);
		fx->IsVariable = isVariable;
		const std::string result = AddedBy(people.other, who, std::move(fx));
		s.Line("{} added {} {}", n, result, facts());
		for (const int ticks : laterTicks) {
			if (!who->GetCurrentArea()) break;
			play->GameTime = EFFECT_TIME + ticks;
			who->RefreshEffects();
			s.Line("{} {} {}", n, ticks, facts());
		}
		core->GetGameControl()->SetScreenFlags(ScreenFlags::Cutscene, BitOp::NAND);
		if (isFamiliar && play->InStore(who) >= 0) play->DelNPC(play->InStore(who));
		if (who->GetCurrentArea()) Gone(map, who);
		Events();
	}
	play->CombatCounter = 0;
}

// Inputs 7725, 400 times, each with the seed 7725 + number: opcode 0..5 (0 ApplyEffectItemType with ECAST, else ApplyEffect), a file 0..5 of "effects" (the last one is missing), a table of IDS 0..2 (general, race, class), whether it fits 0..3 (0 does not, 1 fits, else
// any), the third to fifth parameter 0..1, is_variable 0..2 (only 1 is), a target 0..3 (0 has none; never for ApplyEffectItemType), a type of thing 0..3 (ring, sword, armor, wand), things 0..3 of "gears", caster 0..2 (the member, an enemy, nobody),
// WaitingTime. He has so many hit points that no damage reaches his morale (D910), and EBAID has 9 instead of 1 and 3 instead of 4 (D1055). "-" for an opcode that the game does not have. The lines of StepsAt with laterTicks: OpcodeFacts and, for what makes things, ThingsMore and the hash of the known map.
static void AppliedOpcodes(VectorFile& file, const std::string& game)
{
	const OpcodePeople people = LaterWorld(game, false, BodyFiles());
	Map* map = people.who->GetCurrentArea();
	Scriptable* const casters[] = { people.who, people.other, nullptr };
	const std::vector<const char*> effects { "EBSTR", "EBAID", "EBDAM", "EBITEM", "EBAREA", "NOFILE" };
	const std::vector<std::pair<const char*, const char*>> gears { { "-", "-" }, { "w0:wsword r0:wring", "w0" }, { "b0:wring b1:wsword b2:wwand", "-" }, { "a:warmor w0:wdagger w1:wsword", "w0" } };
	const int types[] = { 10, 20, 2, 35 };
	Section s(file, "effects that apply a file in " + game);
	Inputs in { 7725 };
	for (int n = 0; n < 400; ++n) {
		const bool isByThing = in.pick(0, 5) == 0;
		const int effect = in.pick(0, 5);
		const int table = in.pick(3, 5);
		const int fits = in.pick(0, 3);
		const int third = in.pick(0, 1);
		const int fourth = in.pick(0, 1);
		const int fifth = in.pick(0, 1);
		const bool isVariable = in.pick(0, 2) == 1;
		const bool hasTarget = in.pick(0, 3) != 0 || isByThing;
		const int type = types[in.pick(0, 3)];
		const auto& gear = gears[in.pick(0, 3)];
		Scriptable* caster = casters[in.pick(0, 2)];
		WaitingTime time(in);
		if (!isByThing && effect == 1) {
			if (time.timing == FX_DURATION_INSTANT_PERMANENT) time.timing = FX_DURATION_INSTANT_PERMANENT_AFTER_BONUSES;
			if (time.timing == FX_DURATION_DELAY_PERMANENT) time.timing = FX_DURATION_DELAY_LIMITED;
		}
		Actor* who = NewTarget(map, 7725 + n, { { IE_MAXHITPOINTS, 1000 }, { IE_HITPOINTS, 900 }, { IE_GENERAL, 1 }, { IE_RACE, 1 }, { IE_LEVEL, 2 }, { IE_EA, EA_ENEMY } });
		if (isByThing) WearForReal(who, gear.first, gear.second);
		who->RefreshEffects();
		map->FillExplored(false);
		Events();
		Seed(7725 + n);
		const SavedPerson before(who);
		const int opcode = OpcodeNumber(isByThing ? "ApplyEffectItemType" : "ApplyEffect");
		std::string result = "-";
		if (opcode >= 0) {
			auto fx = OpcodeEffect(opcode, isByThing ? 5 : fits == 0 ? 99 : fits == 1 ? (table == 5 ? 2 : 1) : 0, isByThing ? type : table, time.timing, time.duration);
			fx->Resource = ResRef(isByThing ? "ECAST" : effects[effect]);
			fx->Parameter3 = third;
			fx->Parameter4 = fourth;
			fx->Parameter5 = fifth;
			fx->IsVariable = isVariable;
			EffectQueue queue;
			queue.SetOwner(caster);
			result = ResultName(queue.AddEffect(std::move(fx), caster, hasTarget ? who : nullptr, who->Pos));
		}
		StepsAt(s, n, result, who, laterTicks, [&] {
			const std::string more = isByThing || effect < 3 ? "" : ThingsMore(who) + fmt::format(" map {:016x}", BitsHash(map->ExploredBitmap));
			return OpcodeFacts(before) + more;
		});
		Gone(map, who);
	}
}

// An ApplyEffectItemType with ECAST for the types of a dagger, a bow, an arrow and a ring, on somebody new each time, who has all but the ring: with the arrows or the dagger in use, and in IWD2 also with the dagger in use and new arrows put on, which does not change the weapon there.
// The bow is WBOWS, which takes arrows. "things type = result fatigue", which the spell changes
static void TypesInUse(VectorFile& file, const std::string& game)
{
	Files files = BodyFiles();
	files["wbows.itm"] = ReadAll(RepoPath("gemrb/tests/resources/effects/bodies/wbows.itm"));
	const OpcodePeople people = LaterWorld(game, false, files);
	Map* map = people.who->GetCurrentArea();
	Section s(file, "types of things in use in " + game, Section::ALL);
	for (const std::string used : { "q0", "w0", "w0 and q0" }) {
		const bool isBoth = used.size() > 2;
		if (isBoth && game != "iwd2") continue;
		for (const int type : { 16, 15, 5, 10 }) {
			Actor* who = NewTarget(map, 1, {});
			WearForReal(who, "w0:wdagger w1:wbows q0:warrow*5", used.substr(0, 2));
			if (isBoth) who->inventory.EquipItem(SlotOf("q0"));
			auto fx = OpcodeEffect(OpcodeNumber("ApplyEffectItemType"), 5, type, FX_DURATION_INSTANT_PERMANENT_AFTER_BONUSES, 0);
			fx->Resource = ResRef("ECAST");
			const std::string result = AddedBy(people.other, who, std::move(fx));
			s.Line("{} {} = {} {}", used, type, result, StatOf(who, IE_FATIGUE));
			Gone(map, who);
		}
	}
}

// Inputs 7726, 400 times, each with the seed 7726 + number: opcode 0..5 (0 to 2 ReplaceCreature, 3 RemoveCreature, else ForceVisible), kind of the replacement 0..3, its creature 0..3 (0 has no file, 1 PROTAGON, else RABBIT; no file in IWD2, as these files have fewer slots than it needs and C++ ends), one who has just died 0..3 (0 is), a name
// of a dead one that counts 0..1, a corpse that stays 0..1, a member 0..3 (0 is, and not just dead), caster 0..3 (the member, an enemy, a door, nobody), the allegiance 0..1 (enemy, neutral), a name to remove 0..3 (none twice, BODYGUAR, NOBODY), a target of
// the removal 0..1, kinds 0..2 of an invisibility in the list 0..3 (from 3 on none), the state in the base 0..1, a puppet 0..3 (0 has none, else IE_PUPPETTYPE 1 or 2), WaitingTime. The bodyguard, who is the puppet, is new in each case, has the
// marker in his list, is dead, so that the refresh does not ask for him (CheckPuppet), and nobody refreshes him. A stranger is worth 100 points.
// "number added result OpcodeFacts HarmMore BodyMore; bodyguard and his list; party, experience of the member", the variables of the game and the newcomers, and the same in refreshes after laterTicks, until he leaves.
static void ReplaceOpcodes(VectorFile& file, const std::string& game)
{
	const OpcodePeople people = LaterWorld(game);
	StayInList({ "PuppetMarker" });
	Map* map = people.who->GetCurrentArea();
	Game* const play = core->GetGame();
	const auto variables = play->locals;
	Scriptable* const casters[] = { people.who, people.other, map->TMap->GetDoor(size_t(0)), nullptr };
	const char* const names[] = { "ReplaceCreature", "ReplaceCreature", "ReplaceCreature", "RemoveCreature", "ForceVisible", "ForceVisible" };
	const int marker = OpcodeNumber("PuppetMarker");
	Section s(file, "opcodes that replace and remove in " + game);
	Inputs in { 7726 };
	for (int n = 0; n < 400; ++n) {
		const int which = in.pick(0, 5);
		const int kind = in.pick(0, 3);
		const int creature = in.pick(0, 3);
		const bool isNamed = in.pick(0, 1) != 0;
		const bool keepsCorpse = in.pick(0, 1) != 0;
		const bool hasDied = in.pick(0, 3) == 0;
		const bool joins = in.pick(0, 3) == 0 && !hasDied;
		Scriptable* caster = casters[in.pick(0, 3)];
		const int allegiance = in.pick(0, 1) ? EA_NEUTRAL : EA_ENEMY;
		const int name = in.pick(0, 3);
		const bool hasTarget = in.pick(0, 1) != 0 || which != 3;
		const int invisibility = in.pick(0, 3);
		const bool isInvisible = in.pick(0, 1) != 0;
		const int puppet = in.pick(0, 3);
		const WaitingTime time(in);
		play->locals = variables;
		Put(people.who, { { IE_XP, 1000 } });
		Actor* guard = AddCreature(map, "protagon", Point(500, 900));
		guard->SetScriptName(ieVariable("Bodyguard"));
		Put(guard, { { IE_STATE_ID, STATE_DEAD } });
		if (marker >= 0) InList(guard, marker, 0, 1);
		Actor* who = NewTarget(map, 7726 + n, { { IE_XPVALUE, 100 }, { IE_MC_FLAGS, keepsCorpse ? MC_KEEP_CORPSE : 0 }, { IE_STATE_ID, which > 3 && isInvisible ? STATE_INVISIBLE : 0 } }, joins);
		if (!joins) Put(who, { { IE_EA, allegiance } });
		who->SetScriptName(ieVariable(isNamed ? "Victim" : ""));
		who->KillVar = ieVariable("KILLED");
		if (hasDied) who->SetInternalFlag(IF_REALLYDIED, BitOp::OR);
		if (which > 3 && puppet) Put(who, { { IE_PUPPETTYPE, puppet > 1 ? 2 : 1 }, { IE_PUPPETID, guard->GetGlobalID() } });
		const SavedPerson before(who);
		if (which > 3 && invisibility < 3) InList(who, OpcodeNumber("State:Invisible"), 0, invisibility);
		const size_t count = map->GetAllActors().size();
		auto fx = OpcodeEffect(OpcodeNumber(names[which]), 0, which < 3 ? kind : 0, time.timing, time.duration);
		if (which < 3) fx->Resource = ResRef(creature == 0 || game == "iwd2" ? "NOFILE" : creature == 1 ? "PROTAGON" : "RABBIT");
		if (which == 3 && name > 1) fx->Resource = ResRef(name == 2 ? "BODYGUAR" : "NOBODY");
		const auto facts = [&] {
			return OpcodeFacts(before) + HarmMore(who) + BodyMore(who) + fmt::format("; guard{} {}; party {} {}; {}{}", guard->GetInternalFlag() & IF_CLEANUP ? " leaves" : "", OpcodeEffects(guard->fxqueue), PartyText(), StatOf(people.who, IE_XP), Variables(play->locals),
												   NewcomersText(map, count));
		};
		EffectQueue queue;
		queue.SetOwner(caster);
		const std::string result = ResultName(queue.AddEffect(std::move(fx), caster, hasTarget ? who : nullptr, who->Pos));
		s.Line("{} added {} {}", n, result, facts());
		for (const int ticks : laterTicks) {
			if (who->GetInternalFlag() & IF_CLEANUP) break;
			play->GameTime = EFFECT_TIME + ticks;
			who->RefreshEffects();
			s.Line("{} {} {}", n, ticks, facts());
		}
		while (map->GetAllActors().size() > count) map->RemoveActor(map->GetAllActors().back());
		Gone(map, who);
		Gone(map, guard);
	}
}

// ---- stage 3, slice 4: places (T789 to T793, T801) ----

// The files of gemrb/tests/resources/effects/places, and the pictures of its tables
static Files PlaceFiles()
{
	Files files;
	const std::string pictures = "gemrb/tests/resources/projectiles/pictures";
	const std::string places = "gemrb/tests/resources/effects/places";
	for (const auto& folder : { pictures, places }) {
		for (const char* end : { ".bam", ".vvc", ".bmp", ".2da", ".src", ".spl" }) {
			for (const auto& path : FilesIn(folder, end)) files[path.substr(path.rfind('/') + 1)] = ReadAll(RepoPath(path));
		}
	}
	return files;
}

// LaterWorld with the PlaceFiles. The engine reads the pictures of the glows with the first spell that it loads, and the demo may have filled them.
static OpcodePeople PlaceWorld(const std::string& game)
{
	const OpcodePeople people = LaterWorld(game, false, PlaceFiles());
	gamedata->castingGlows.clear();
	gamedata->castingHits.clear();
	gamedata->castingSounds.clear();
	gamedata->spellHits.clear();
	if (!gamedata->GetSpell(ResRef("EMOVE")) || gamedata->castingGlows.size() != 20) Fail(__LINE__);
	Events();
	return people;
}

static void SavePlace(Actor* who, const Point& place, int face)
{
	Put(who, { { IE_SAVEDXPOS, place.x }, { IE_SAVEDYPOS, place.y }, { IE_SAVEDFACE, face } });
}

// The effects of emove.spl (MARK 1 for the caster, a DimensionDoor to the saved place for the caster, MARK 2 for the caster, the same door for the target, MARK 3, a VisualSpellHit and MARK 4 for the caster), made by hand, and MARK 9 for the
// target with the place 650,950 of its own.
static EffectQueue MovingEffects(Scriptable* caster)
{
	EffectQueue queue;
	const auto add = [&](int opcode, ieDword first, ieDword second, int target) {
		auto fx = OpcodeEffect(opcode, first, second, FX_DURATION_INSTANT_PERMANENT, 0);
		fx->Target = target;
		if (first == 9) fx->Pos = Point(650, 950);
		queue.AddEffect(std::move(fx));
	};
	const int door = OpcodeNumber("DimensionDoor");
	add(MARK, 1, 0, FX_TARGET_SELF);
	add(door, 0, 2, FX_TARGET_SELF);
	add(MARK, 2, 0, FX_TARGET_SELF);
	add(door, 0, 2, FX_TARGET_PRESET);
	add(MARK, 3, 0, FX_TARGET_PRESET);
	add(OpcodeNumber("VisualSpellHit"), 0, 2, FX_TARGET_PRESET);
	add(MARK, 4, 0, FX_TARGET_SELF);
	add(MARK, 9, 0, FX_TARGET_PRESET);
	queue.SetOwner(caster);
	return queue;
}

// The MovingEffects, by each way that gives effects a place. The target is at 700,900 and has saved 760,1000, the caster is at 640,900 and has saved 520,820, or he is the target (1). The seed of each is 1. The ways:
//   cast: the effects of emoveown.spl itself, when it is cast; apply: ApplySpell with emove.spl; hits: a projectile of emove.spl, 60 ticks later; range: AffectAllInRange with one foot around the target; worn: AddEffects, on himself only;
//   list: ApplyEffectQueue without a place; place: the same with the place 500,800
// "way self = place and direction of the target, of the caster; list of the target; of the caster; cells of the area"
static void EffectsBehindMoves(VectorFile& file)
{
	const OpcodePeople people = PlaceWorld("bg2");
	Map* map = people.who->GetCurrentArea();
	Section s(file, "an effect behind one that moves its target", Section::ALL);
	for (const std::string way : { "cast", "apply", "hits", "range", "worn", "list", "place" }) {
		for (const bool isSelf : { false, true }) {
			if (way == "worn" && !isSelf) continue;
			Actor* who = NewTarget(map, 1, {});
			SavePlace(who, Point(760, 1000), 4);
			Emptied(people.other);
			people.other->SetPosition(Point(640, 900), false);
			people.other->SetOrientation(S, false);
			SavePlace(people.other, Point(520, 820), 9);
			Actor* caster = isSelf ? who : people.other;
			EffectQueue queue = MovingEffects(caster);
			if (way == "cast") {
				caster->SetSpellResRef(ResRef("EMOVEOWN"));
				caster->CastSpell(who, false, true, true, 5);
			} else if (way == "apply") {
				core->ApplySpell(ResRef("EMOVE"), who, caster, 5);
			} else if (way == "hits") {
				caster->DirectlyCastSpell(who, ResRef("EMOVE"), 5, true, false);
				for (int i = 0; i < 60; ++i) FlightTick(map);
				if (!(map->*Get(ProjectilesOf())).empty()) Fail(__LINE__);
			} else if (way == "range") {
				const Point place = who->Pos;
				queue.AffectAllInRange(map, place, 0, 0, 1, nullptr);
			} else if (way == "worn") {
				who->AddEffects(std::move(queue));
			} else if (way == "list") {
				core->ApplyEffectQueue(&queue, who, caster);
			} else {
				core->ApplyEffectQueue(&queue, who, caster, Point(500, 800));
			}
			s.Line("{} {} = {} {}, {} {}; {}; {}; {}", way, int(isSelf), Str(who->Pos), int(who->GetOrientation()), Str(caster->Pos), int(caster->GetOrientation()), OpcodeEffects(who->fxqueue),
			       isSelf ? "-" : OpcodeEffects(caster->fxqueue), CellsText(map));
			(map->*Get(CellsOf())).clear();
			Gone(map, who);
		}
	}
}

// The timings 3 and 4 as 0 and 1, for an opcode that starts again in each refresh (D1009). The timing 7 still waits.
static WaitingTime StartedOnce(WaitingTime time)
{
	if (time.timing == FX_DURATION_DELAY_LIMITED) time.timing = FX_DURATION_INSTANT_LIMITED;
	if (time.timing == FX_DURATION_DELAY_PERMANENT) time.timing = FX_DURATION_INSTANT_PERMANENT;
	return time;
}

// Inputs 7731, 300 times, each with the seed 7731 + number: a RandomTeleport 0..2 (0 is), else a DimensionDoor of the kind 0..3, owner 0..3 (0 and 1 an enemy, 2 a door of the area, 3 the target itself), distance 1..200, where to 0..3 (0 anywhere, 1 to where
// the enemy is, 2 the place of the target, which it gets by itself, 3 close to the enemy), x 20..1200 and y 20..900, saved place x 20..1200 and y 20..900 with the direction -1..20, what forbids jumping 0..3, both for the target and the enemy,
// WaitingTime. The lines of StepsAt with laterTicks: OpcodeFacts; place, direction, stance and movement of the target and the enemy; the hash of the search map.
static void MoveOpcodes(VectorFile& file, const std::string& game)
{
	const OpcodePeople people = LaterWorld(game);
	Map* map = people.who->GetCurrentArea();
	Section s(file, "opcodes that move in " + game);
	Inputs in { 7731 };
	for (int n = 0; n < 300; ++n) {
		const bool isRandom = in.pick(0, 2) == 0;
		const int kind = in.pick(0, 3);
		const int by = in.pick(0, 3);
		const int distance = in.pick(1, 200);
		const int where = in.pick(0, 3);
		const int x = in.pick(20, 1200);
		const int y = in.pick(20, 900);
		const int savedX = in.pick(20, 1200);
		const int savedY = in.pick(20, 900);
		const int face = in.pick(-1, 20);
		const int stays = in.pick(0, 3);
		const int otherStays = in.pick(0, 3);
		const WaitingTime time(in);
		Put(people.other, { { IE_DONOTJUMP, otherStays } });
		people.other->SetPosition(Point(640, 900), false);
		people.other->SetOrientation(S, false);
		Actor* who = NewTarget(map, 7731 + n, { { IE_DONOTJUMP, stays } });
		SavePlace(who, Point(savedX, savedY), face);
		const SavedPerson before(who);
		Scriptable* owner = by < 2 ? static_cast<Scriptable*>(people.other) : by == 2 ? static_cast<Scriptable*>(map->TMap->GetDoor(size_t(0))) : who;
		auto fx = OpcodeEffect(OpcodeNumber(isRandom ? "RandomTeleport" : "DimensionDoor"), isRandom ? distance : 0, isRandom ? 0 : kind, time.timing, time.duration);
		if (where != 2) fx->Pos = where == 0 ? Point(x, y) : where == 1 ? Point(640, 900) : Point(650, 905);
		StepsAt(s, n, AddedBy(owner, who, std::move(fx)), who, laterTicks, [&] { return fmt::format("{}; {}; {}; {:016x}", OpcodeFacts(before), Where(who), Where(people.other), PropertyHash(map, TileProps::Property::SEARCH_MAP)); });
		Gone(map, who);
	}
}

// Inputs 7732, 300 times, each with the seed 7732 + number: who it is 0..3 (0 a member, 1 somebody of the store of the game, else a stranger), selected 0..1, to ar0110 instead of ar0100 0..2 (0 is not), a place 0..3 (0 none, which is where he is, 1 0,0, else
// 560..760,860..960), the source of the effect 520,880 or that of the caster 0..1, direction -1..15, WaitingTime that is StartedOnce, before which of the refreshes the game goes to ar0110 0..6 (6 never) and before which one it comes back 0..6.
// The lines of StepsAt with laterTicks: OpcodeFacts and StateMore; the area where he is, the one that he belongs to, his place in the store and in the party, whether he stays with the game, whether the picture follows, where he is, and the hashes of both
// search maps.
static void AreaOpcodes(VectorFile& file, const std::string& game)
{
	const OpcodePeople people = LaterWorld(game);
	Map* map = people.who->GetCurrentArea();
	Map* other = DemoArea("ar0110");
	DemoArea();
	Game* const play = core->GetGame();
	const ResRef here = play->CurrentArea;
	Section s(file, "moves to another area in " + game);
	Inputs in { 7732 };
	for (int n = 0; n < 300; ++n) {
		const int role = in.pick(0, 3);
		const bool isSelected = in.pick(0, 1) != 0;
		const bool goes = in.pick(0, 2) != 0;
		const int where = in.pick(0, 3);
		const int x = in.pick(560, 760);
		const int y = in.pick(860, 960);
		const bool hasSource = in.pick(0, 1) != 0;
		const int face = in.pick(-1, 15);
		const WaitingTime time = StartedOnce(WaitingTime(in));
		const size_t leaves = in.pick(0, 6);
		const size_t returns = in.pick(0, 6);
		Actor* who = NewTarget(map, 7732 + n, {}, role == 0);
		if (role == 1) play->AddNPC(who);
		play->SelectActor(who, isSelected, SELECT_QUIET);
		core->GetGameControl()->SetScreenFlags(ScreenFlags::CenterOnActor, BitOp::NAND);
		Events();
		const SavedPerson before(who);
		const auto facts = [&] {
			const Map* area = who->GetCurrentArea();
			return fmt::format("{}{}; in {} of {} store {} party {} stays {} follows {} at {}; {:016x} {:016x}", OpcodeFacts(before), StateMore(who), area ? Text(area->GetScriptRef()) : "-", Text(who->AreaName), play->InStore(who), int(who->InParty),
					   int((who->GetInternalFlag() & IF_FROMGAME) != 0), int(core->GetGameControl()->GetScreenFlags().Test(ScreenFlags::CenterOnActor)), Where(who), PropertyHash(map, TileProps::Property::SEARCH_MAP),
					   PropertyHash(other, TileProps::Property::SEARCH_MAP));
		};
		auto fx = OpcodeEffect(OpcodeNumber("MoveToArea"), 0, face, time.timing, time.duration);
		fx->Resource = ResRef(goes ? "AR0110" : "AR0100");
		if (where) fx->Pos = where == 1 ? Point() : Point(x, y);
		if (hasSource) fx->Source = Point(520, 880);
		const std::string result = AddedBy(people.other, who, std::move(fx));
		s.Line("{} added {} {}", n, result, facts());
		for (size_t step = 0; step < laterTicks.size(); ++step) {
			if (step == leaves) play->CurrentArea = ResRef("AR0110");
			if (step == returns) play->CurrentArea = here;
			play->GameTime = EFFECT_TIME + laterTicks[step];
			who->RefreshEffects();
			s.Line("{} {} {}", n, laterTicks[step], facts());
		}
		play->CurrentArea = here;
		if (who->InParty) play->LeaveParty(who, false);
		if (play->InStore(who) >= 0) play->DelNPC(play->InStore(who));
		if (who->GetCurrentArea()) who->GetCurrentArea()->RemoveActor(who);
		Events();
	}
}

// A door as those of Doors, 60 pixels wide if it is open and 60 pixels high if it is closed
static Door* PlacedDoor(Map* map, const char* name, int x)
{
	const auto door = map->TMap->AddDoor(ResRef(name), ieVariable(name), 0, 0, {}, DoorTrigger(Box(x, 900, 60, 20), {}, Box(x, 900, 20, 60), {}));
	door->SetMap(map);
	door->toOpen[0] = Point(x - 30, 910);
	door->toOpen[1] = Point(x + 90, 910);
	door->OpenSound = ResRef("OPEN");
	door->CloseSound = ResRef("CLOSE");
	door->LockSound = ResRef("LOCK");
	door->UnLockSound = ResRef("UNLOCK");
	door->Ticks = 1;
	door->UpdateDoor();
	return door.get();
}

// A door at 760,900 and one at 400,900, a chest at 700,840 and one at 850,910, which is a place of the first door too, a trap at 630,930 and one at 400,600. All belong to the area.
// Inputs 7733, 300 times, each with the seed 7733 + number: an Unlock 0..2 (0 is), else a FindTraps of the kind 0..4, where the Unlock works 0..3 (before the first door, behind it, the first chest, nowhere), a target for it 0..3 (0 has none), skill to find traps
// 0..200 (Search 0..40 in IWD2) and illusions 0..200, sight 0..4 (2, 6, else 14 feet), intelligence 3..18, WaitingTime. Each door: flags 0..15 (1 locked, 2 secret, 4 found, 8 a trap that can be found), lock 0..2 (0, 99, 100), difficulty to find it
// 0..120, SetTrap. Each chest: locked 0..1, lock 0..2, SetTrap. Each trap: flags 0..3 (1 can be found, 2 off), SetTrap. Then two neighbours at 740,930 and 660,870 (not for an Unlock): allegiance 0..2 (ally, neutral,
// enemy), an illusion 0..4 (0 is), dead 0..5 (0 is), luck -3..3, and two effects each: none, a MARK or an invisibility 0..2, power 0..8, school 0..1 (1 is 5, that of illusions). No text of a roll is shown, so D1065 is not seen.
// The lines of StepsAt with laterTicks: OpcodeFacts; for each door flags, trap found and triggers, for each chest and trap the same; for each neighbour whether he leaves, his list, state and triggers. What has triggers loses them behind each line.
static void LockOpcodes(VectorFile& file, const std::string& game)
{
	const OpcodePeople people = LaterWorld(game);
	Map* map = people.who->GetCurrentArea();
	const std::vector<Door*> doors { PlacedDoor(map, "NEAR", 760), PlacedDoor(map, "FAR", 400) };
	std::vector<Container*> chests;
	for (const Point& place : { Point(700, 840), Point(850, 910) }) {
		chests.push_back(map->AddContainer("chest", 2, Box(place.x - 20, place.y - 20, 40, 40)));
		chests.back()->SetPos(place);
	}
	std::vector<InfoPoint*> traps;
	for (const Point& place : { Point(630, 930), Point(400, 600) }) {
		const auto trap = map->TMap->AddInfoPoint(ieVariable("trap"), ST_PROXIMITY, Box(place.x - 20, place.y - 20, 40, 40));
		trap->SetMap(map);
		trap->SetPos(place);
		traps.push_back(trap.get());
	}
	const int locks[] = { 0, 99, 100 };
	const int sides[] = { EA_CONTROLLED, EA_NEUTRAL, EA_ENEMY };
	const Point spots[] = { doors[0]->toOpen[0], doors[0]->toOpen[1], chests[0]->Pos, Point(900, 1000) };
	Events();
	Section s(file, "locks and traps by effects in " + game);
	Inputs in { 7733 };
	for (int n = 0; n < 300; ++n) {
		const bool isLock = in.pick(0, 2) == 0;
		const int kind = in.pick(0, 4);
		const int spot = in.pick(0, 3);
		const bool hasTarget = in.pick(0, 3) != 0 || !isLock;
		const int skill = in.pick(0, 200);
		const int illusions = in.pick(0, 200);
		const int sight = in.pick(0, 4);
		const int intelligence = in.pick(3, 18);
		const WaitingTime time(in);
		for (Door* door : doors) {
			const int flags = in.pick(0, 15);
			door->Flags = (flags & 1 ? DOOR_LOCKED : 0) | (flags & 2 ? DOOR_SECRET : 0) | (flags & 4 ? DOOR_FOUND : 0) | (flags & 8 ? DOOR_DETECTABLE : 0);
			door->LockDifficulty = locks[in.pick(0, 2)];
			door->DiscoveryDiff = in.pick(0, 120);
			SetTrap(in, door);
			door->ClearTriggers();
		}
		for (Container* chest : chests) {
			chest->Flags = in.pick(0, 1) ? CONT_LOCKED : 0;
			chest->LockDifficulty = locks[in.pick(0, 2)];
			SetTrap(in, chest);
			chest->ClearTriggers();
		}
		for (InfoPoint* trap : traps) {
			const int flags = in.pick(0, 3);
			trap->Flags = (flags & 1 ? TRAP_DETECTABLE : 0) | (flags & 2 ? TRAP_DEACTIVATED : 0);
			SetTrap(in, trap);
			trap->ClearTriggers();
		}
		std::vector<Actor*> neighbours;
		for (const Point& place : { Point(740, 930), Point(660, 870) }) {
			const int side = in.pick(0, 2);
			const bool isIllusion = in.pick(0, 4) == 0;
			const bool isDead = in.pick(0, 5) == 0;
			const int luck = in.pick(-3, 3);
			std::vector<std::array<int, 3>> effects;
			for (int i = 0; i < 2; ++i) {
				const int effect = in.pick(0, 2);
				const int power = in.pick(0, 8);
				effects.push_back({ effect, power, in.pick(0, 1) * 5 });
			}
			if (isLock) continue;
			Actor* one = AddCreature(map, "protagon", place);
			Put(one, { { IE_EA, sides[side] }, { IE_SEX, isIllusion ? SEX_ILLUSION : SEX_MALE }, { IE_STATE_ID, isDead ? STATE_DEAD : 0 }, { IE_LUCK, luck } });
			for (const auto& effect : effects) {
				if (!effect[0]) continue;
				auto fx = OpcodeEffect(effect[0] == 1 ? int(MARK) : OpcodeNumber("State:Invisible"), 0, 0, FX_DURATION_INSTANT_PERMANENT_AFTER_BONUSES, 0);
				fx->Power = effect[1];
				fx->PrimaryType = effect[2];
				one->fxqueue.AddEffect(std::move(fx));
			}
			one->RefreshEffects();
			(one->*Get(TriggersOf())).clear();
			neighbours.push_back(one);
		}
		Actor* who = NewTarget(map, 7733 + n, { { IE_TRAPS, skill }, { IE_DETECTILLUSIONS, illusions }, { IE_VISUALRANGE, sight == 0 ? 2 : sight == 1 ? 6 : 14 }, { IE_INT, intelligence } }, true);
		if (game == "iwd2") Put(who, { { IE_SEARCH, skill / 5 } });
		const SavedPerson before(who);
		auto fx = OpcodeEffect(OpcodeNumber(isLock ? "Unlock" : "FindTraps"), 0, isLock ? 0 : kind, time.timing, time.duration);
		if (isLock) fx->Pos = spots[spot];
		EffectQueue queue;
		queue.SetOwner(who);
		const std::string result = ResultName(queue.AddEffect(std::move(fx), who, hasTarget ? who : nullptr, who->Pos));
		StepsAt(s, n, result, who, laterTicks, [&] {
			std::string text = OpcodeFacts(before) + ";";
			for (Door* door : doors) {
				text += fmt::format(" {:x} {} {}", door->Flags, door->TrapDetected, Triggers(door));
				door->ClearTriggers();
			}
			for (Container* chest : chests) {
				text += fmt::format(" {:x} {} {}", chest->Flags, chest->TrapDetected, Triggers(chest));
				chest->ClearTriggers();
			}
			for (InfoPoint* trap : traps) {
				text += fmt::format(" {:x} {} {}", trap->Flags, trap->TrapDetected, Triggers(trap));
				trap->ClearTriggers();
			}
			for (Actor* one : neighbours) {
				text += fmt::format("; {} {} {} {}", int((one->GetInternalFlag() & IF_CLEANUP) != 0), OpcodeEffects(one->fxqueue), StatOf(one, IE_STATE_ID), Triggers(one));
				(one->*Get(TriggersOf())).clear();
			}
			return text;
		});
		if (who->InParty) core->GetGame()->LeaveParty(who, false); // else the first member gets his fists in HOW
		Gone(map, who);
		for (Actor* one : neighbours) Gone(map, one);
	}
}

// The pictures on somebody in their order, each with its place and offset, and whether its effect holds it
static std::string ShownOn(const Actor* who)
{
	std::vector<std::string> parts;
	for (const auto& cell : who->vfxQueue) parts.push_back(fmt::format("{} at {} {},{}{}", CellText(*cell), Str(cell->Pos), cell->XOffset, cell->YOffset, cell->effect_owned ? cell->active ? " held" : " left" : ""));
	return Listed(parts, ", ");
}

// Inputs 7734, 400 times, each with the seed 7734 + number: opcode 0..4 of "names", first parameter 0..1, second parameter 0..40 for a glow, 0..60 for a spell hit, 0..3 for a visual effect and 0..18 for a damage picture (from 19 on D1165), resource 0..7 of
// "pictures" (for a visual effect; for the others NOSOUND and the sound of the end of a glow 0..1), dead 0..5 (0 is), a member 0..1, direction 0..15, animation of a dragon 0..3 (0 has it), a place 0..1 (1 is 560,940), the source 0..2 (0 is 0,0, 1
// 520,880, else the caster), what protects him 0..5 (0 from this picture, 1 from the text 14782), WaitingTime, and a second effect with the same opcode and values 0..2 (0 is), its place 0..1, its first and second parameter, WaitingTime. Those of a visual effect are StartedOnce.
// A fourth parameter is not drawn (D1046). The lines of StepsAt with laterTicks: OpcodeFacts; ShownOn; the cells of the area; its sparks.
static void PictureOpcodes(VectorFile& file, const std::string& game)
{
	const OpcodePeople people = PlaceWorld(game);
	Map* map = people.who->GetCurrentArea();
	const std::vector<const char*> names { "CastingGlow", "CastingGlow2", "VisualSpellHit", "PlayVisualEffect", "DamageAnimation" };
	const std::vector<const char*> pictures { "LOOP", "ONCE", "AGAIN", "LONG", "PHASES", "EF03TPR3", "SPCONFUS", "NOFILE" };
	const int kinds[] = { 40, 40, 60, 3, 18 };
	Section s(file, "opcodes of pictures in " + game);
	Inputs in { 7734 };
	for (int n = 0; n < 400; ++n) {
		const int which = in.pick(0, 4);
		const int first = in.pick(0, 1);
		const int second = in.pick(0, kinds[which]);
		const char* picture = pictures[in.pick(0, 7)];
		const bool hasSound = in.pick(0, 1) != 0;
		const bool isDead = in.pick(0, 5) == 0;
		const bool joins = in.pick(0, 1) != 0;
		const int face = in.pick(0, 15);
		const bool isDragon = in.pick(0, 3) == 0;
		const int place = in.pick(0, 1);
		const int source = in.pick(0, 2);
		const int guard = in.pick(0, 5);
		const WaitingTime time(in);
		const bool isTwice = in.pick(0, 2) == 0;
		const int otherPlace = in.pick(0, 1);
		const int otherFirst = in.pick(0, 1);
		const int otherSecond = in.pick(0, kinds[which]);
		const WaitingTime otherTime(in);
		Actor* who = NewTarget(map, 7734 + n, { { IE_STATE_ID, isDead ? STATE_DEAD : 0 } }, joins);
		who->SetOrientation(ClampToOrientation(face), false);
		const auto protect = [&](const char* name, ieDword number, const char* resource) {
			if (OpcodeNumber(name) < 0) return;
			auto fx = OpcodeEffect(OpcodeNumber(name), number, 0, FX_DURATION_INSTANT_PERMANENT_AFTER_BONUSES, 0);
			fx->Resource = ResRef(resource);
			who->fxqueue.AddEffect(std::move(fx));
		};
		if (guard == 0) protect("Protection:Animation", 0, picture);
		if (guard == 1) protect("Protection:String", 14782, "");
		if (isDragon) who->Modified[IE_ANIMATION_ID] = 0x1201;
		const SavedPerson before(who);
		const auto added = [&](int parameter1, int parameter2, int at, const WaitingTime& drawn) -> std::string {
			const WaitingTime when = which == 3 ? StartedOnce(drawn) : drawn;
			if (OpcodeNumber(names[which]) < 0) return "-";
			auto fx = OpcodeEffect(OpcodeNumber(names[which]), parameter1, parameter2, when.timing, when.duration);
			if (which == 3) fx->Resource = ResRef(picture); else if (hasSound) fx->Resource = ResRef("ENDSOUND");
			if (at) fx->Pos = Point(560, 940);
			if (source < 2) fx->Source = source ? Point(520, 880) : Point();
			return AddedBy(people.other, who, std::move(fx));
		};
		std::string results = added(first, second, place, time);
		if (isTwice) results += "," + added(otherFirst, otherSecond, otherPlace, otherTime);
		StepsAt(s, n, results, who, laterTicks, [&] { return fmt::format("{}; {}; {}; {}", OpcodeFacts(before), ShownOn(who), CellsText(map), SparksText(map)); });
		(map->*Get(CellsOf())).clear();
		(map->*Get(SparksOf())).clear();
		Gone(map, who);
	}
}

// The text over the head, "-" without one
static std::string HeadText(const Actor* who)
{
	const auto& messages = who->overHead.*Get(MessagesOf());
	return messages.empty() || messages[0].text.empty() ? "-" : Utf8(messages[0].text);
}

// Inputs 7735, 400 times, each with the seed 7735 + number: opcode 0..4 (PlaySound, PlayMovie, else DisplayString), resource 0..5 of "names" (a list of each kind, an empty one, one that is missing, a star and none, which is MOVIE for a film), text 0..2 (14001, 14782, none),
// second parameter 0..2, is_variable 0..1, a target 0..3 (0 has none, not for a text), dead 0..5 (0 is), a member 0..1, a protection from a text 0..3 (0 from this text, 1 from it with the second parameter 1, 2 from the first one of the list ETABLE),
// WaitingTime. The lines of StepsAt with laterTicks: OpcodeFacts, the text over the head and the color of the circle under the mouse.
static void SoundOpcodes(VectorFile& file, const std::string& game)
{
	const OpcodePeople people = PlaceWorld(game);
	Map* map = people.who->GetCurrentArea();
	const std::vector<const char*> names { "ETABLE", "ESRC", "ENOTEXT", "NOFILE", "*", "" };
	StayInList({ "Protection:String" }); // its handler comes later
	const ieDword texts[] = { 14001, 14782, ieDword(ieStrRef::INVALID) };
	Section s(file, "opcodes of sounds and texts in " + game);
	Inputs in { 7735 };
	for (int n = 0; n < 400; ++n) {
		const int which = in.pick(0, 4);
		const char* name = names[in.pick(0, 5)];
		const ieDword text = texts[in.pick(0, 2)];
		const int second = in.pick(0, 2);
		const int isVariable = in.pick(0, 1);
		const bool hasTarget = in.pick(0, 3) != 0 || which > 1;
		const bool isDead = in.pick(0, 5) == 0;
		const bool joins = in.pick(0, 1) != 0;
		const int guard = in.pick(0, 3);
		const WaitingTime time(in);
		Actor* who = NewTarget(map, 7735 + n, { { IE_STATE_ID, isDead ? STATE_DEAD : 0 } }, joins);
		if (guard < 3 && OpcodeNumber("Protection:String") >= 0) InList(who, OpcodeNumber("Protection:String"), guard == 2 ? 14011 : text, guard == 1);
		const SavedPerson before(who);
		auto fx = OpcodeEffect(OpcodeNumber(which == 0 ? "PlaySound" : which == 1 ? "PlayMovie" : "DisplayString"), text, second, time.timing, time.duration);
		fx->Resource = ResRef(which == 1 && !*name ? "MOVIE" : name);
		fx->IsVariable = isVariable;
		EffectQueue queue;
		queue.SetOwner(people.other);
		const std::string result = ResultName(queue.AddEffect(std::move(fx), people.other, hasTarget ? who : nullptr, who->Pos));
		StepsAt(s, n, result, who, laterTicks, [&] { return fmt::format("{}; head {} {:x}", OpcodeFacts(before), HeadText(who), uint32_t(who->overColor.r) << 24 | who->overColor.g << 16 | who->overColor.b << 8 | who->overColor.a); });
		Gone(map, who);
	}
}

// ---- stage 3, slice 5: spells (T794 to T798, T802) ----

// The files of gemrb/tests/resources/effects/spells, and those of "folders"
static Files SpellFiles(const std::vector<std::string>& folders)
{
	Files files;
	std::vector<std::string> all { "gemrb/tests/resources/effects/spells" };
	all.insert(all.end(), folders.begin(), folders.end());
	for (const auto& folder : all) {
		for (const char* end : { ".2da", ".cre", ".spl", ".pro", ".bam", ".ids" }) {
			for (const auto& path : FilesIn(folder, end)) files.emplace(path.substr(path.rfind('/') + 1), ReadAll(RepoPath(path)));
		}
	}
	return files;
}

// "; is" spell and ability of the cast that runs, its target and place, whether he acts at once, his actions as in Orders with their names, his triggers, and the projectiles as in CastText with their targets
static std::string CasterMore(const Scriptable* owner)
{
	std::string names;
	for (const auto& action : owner->GetActionQueue()) names += " " + Text(action->string0Parameter);
	return fmt::format("; is {}/{} to {} at {} now {} orders {}{} triggers {}{}", Text(owner->SpellResRef), owner->SpellHeader, Id(ScriptID(owner->objects.LastSpellTarget)), Str(owner->objects.LastTargetPos), owner->GetInternalFlag() & IF_FORCEUPDATE ? 1 : 0,
			   Orders(owner), names, Triggers(owner), FlyingText(core->GetGame()->GetCurrentArea()));
}

// A door at 760,900, which opens from 770,905 and 850,910, a chest at 550,800 and a trap at 500,1000, all of the area, and somebody neutral.
// Inputs 7741, 400 times, each with the seed 7741 + number: a place as the goal 0..2 (0 is), kind 0..2, spell 0..3 (SPWI301, SPWI302, SPPR301, one without a file), first parameter 0..20, level of the caster 0..20, owner 0..4 (0 and 1 the enemy, a mage, 2 the
// member, 3 the enemy, who is dead, 4 a door), a target 0..2 (0 has none, if a place is no goal), where 0..5 (at the door, the chest, the trap, in front of the door, nowhere, where the target is), the neutral one stands there 0..3 (0 does), the trap is known 0..1, a spell of the owner
// runs 0..1 (SPWI302 at the neutral one, level 12), WaitingTime. Without a target and without an object at the place the kind is 0, as the others use a null pointer (D1068).
// The lines of StepsAt with laterTicks: OpcodeFacts of the target, or of the neutral one without it, and CasterMore. Then "number ends CasterMore" and events for the spell of the owner.
static void CastOpcodes(VectorFile& file, const std::string& game)
{
	const OpcodePeople people = LaterWorld(game, false, SpellFiles({ "gemrb/tests/resources/projectiles/casting", "gemrb/tests/resources/projectiles" }));
	Map* map = people.who->GetCurrentArea();
	Scriptable* const owners[] = { people.other, people.other, people.who, people.other, map->TMap->GetDoor(size_t(0)) };
	const std::vector<const char*> names { "SPWI301", "SPWI302", "SPPR301", "NOFILE" };
	PlacedDoor(map, "NEAR", 760)->toOpen[0] = Point(770, 905);
	map->AddContainer("chest", 2, Box(530, 780, 40, 40))->SetPos(Point(550, 800));
	const auto trap = map->TMap->AddInfoPoint(ieVariable("trap"), 0, Box(480, 980, 40, 40));
	trap->SetMap(map);
	trap->SetPos(Point(500, 1000));
	trap->Trapped = true;
	trap->Flags = TRAP_DETECTABLE;
	trap->SetScript(ResRef("AR0100"), 0);
	const Point spots[] = { Point(770, 905), Point(550, 800), Point(500, 1000), Point(850, 910), Point(900, 1000), Point(700, 900) };
	for (Actor* one : { people.who, people.other, people.neutral }) Emptied(one);
	Events();
	Section s(file, "opcodes that cast in " + game);
	Inputs in { 7741 };
	for (int n = 0; n < 400; ++n) {
		const bool isAtPlace = in.pick(0, 2) == 0;
		int kind = in.pick(0, 2);
		const char* name = names[in.pick(0, 3)];
		const int first = in.pick(0, 20);
		const int level = in.pick(0, 20);
		const int by = in.pick(0, 4);
		const bool hasTarget = in.pick(0, 2) != 0 || isAtPlace;
		const int where = in.pick(0, 5);
		const bool stands = in.pick(0, 3) == 0;
		const bool isKnown = in.pick(0, 1) != 0;
		const bool runs = in.pick(0, 1) != 0;
		const WaitingTime time(in);
		if (!hasTarget && (where > 3 || (where == 2 && !isKnown))) kind = 0;
		Scriptable* owner = owners[by];
		people.neutral->SetPosition(stands ? spots[where] : Point(600, 940), false);
		trap->TrapDetected = isKnown ? 1 : 0;
		for (Actor* one : { people.who, people.other }) Put(one, { { IE_HITPOINTS, 40 }, { IE_STATE_ID, by == 3 && one == people.other ? STATE_DEAD : 0 } });
		owner->SetSpellResRef(ResRef(runs ? "SPWI302" : ""));
		owner->SpellHeader = runs ? 0 : -1;
		owner->objects.LastSpellTarget = runs ? people.neutral->GetGlobalID() : 0;
		owner->objects.LastTargetPos = runs ? people.neutral->Pos : Point(-1, -1);
		owner->SetInternalFlag(IF_FORCEUPDATE, BitOp::NAND);
		Actor* who = NewTarget(map, 7741 + n, {});
		for (Scriptable* one : std::vector<Scriptable*> { people.who, people.other, people.neutral, owner }) (one->*Get(TriggersOf())).clear();
		const SavedPerson before(hasTarget ? who : people.neutral);
		auto fx = OpcodeEffect(OpcodeNumber(isAtPlace ? "Spell:CastPoint" : "Spell:Cast"), first, kind, time.timing, time.duration);
		fx->Resource = ResRef(name);
		fx->CasterLevel = level;
		fx->Pos = spots[where];
		EffectQueue queue;
		queue.SetOwner(owner);
		const std::string result = ResultName(queue.AddEffect(std::move(fx), owner, hasTarget ? who : nullptr, spots[where]));
		StepsAt(s, n, result, before.who, laterTicks, [&] { return OpcodeFacts(before) + CasterMore(owner); });
		if (runs) {
			(map->*Get(ProjectilesOf())).clear();
			owner->CastSpellEnd(12, false);
			const std::string more = CasterMore(owner);
			s.Line("{} ends{}{}", n, more, Events());
		}
		(map->*Get(ProjectilesOf())).clear();
		owner->ClearActions();
		for (Actor* one : { people.who, people.other, people.neutral }) Emptied(one);
		Gone(map, who);
	}
}

// Puts a spell into the book as it is in the file, with nine slots for its level, and memorizes it so many times
static void PutInBook(Actor* who, const char* name, int pieces, bool isOneUsed)
{
	const Spell* spell = gamedata->GetSpell(ResRef(name));
	const auto page = MakeHolder<CREKnownSpell>();
	page->SpellResRef = ResRef(name);
	page->Level = spell->SpellLevel - 1;
	page->Type = spell->SpellType == IE_SPL_PRIEST ? IE_SPELL_TYPE_PRIEST : spell->SpellType == IE_SPL_INNATE ? IE_SPELL_TYPE_INNATE : IE_SPELL_TYPE_WIZARD;
	(who->spellbook.*Get(AddKnown()))(page, 0);
	who->spellbook.SetMemorizableSpellsCount(9, page->Type, page->Level, false);
	for (int i = 0; i < pieces; ++i) who->spellbook.MemorizeSpell(page, true);
	if (isOneUsed) who->spellbook.HaveSpell(ResRef(name), HS_DEPLETE);
}

// Inputs 7742, 500 times, each with the seed 7742 + number: opcode 0..5 (0 to 2 Spell:Learn, 3 Spell:Add, else Spell:Remove), spell 0..7 of "names" (the last one has no file), known 0..2 (0 is not), 0..3 pieces of it, one of them is used 0..1, LPLAIN is known
// and memorized too, the flags 0..31 (the first parameter for Spell:Learn, the second one for Spell:Add), kind 0..3 and number 0..4 of what goes, difficulty 0..5, intelligence 3..25, the specialist for the school 1 0..3 (0 is, not in IWD2), a member 0..1,
// WaitingTime. The lines of StepsAt with laterTicks: OpcodeFacts, BookOfActor and the experience of the first member.
static void KnownSpellOpcodes(VectorFile& file, const std::string& game)
{
	const bool isIwd2 = game == "iwd2";
	const OpcodePeople people = LaterWorld(game, false, SpellFiles({ "gemrb/tests/resources/state/learning" }));
	Map* map = people.who->GetCurrentArea();
	const std::vector<const char*> names { "LABJURE", "LCONJURE", "LINNATE", "LPRAY", "LSONG", "LABJURE", "LHIGH", "NOFILE" };
	Section s(file, "opcodes of known spells in " + game);
	Inputs in { 7742 };
	for (int n = 0; n < 500; ++n) {
		const int which = in.pick(0, 5);
		const int spell = in.pick(0, 7);
		const bool isKnown = in.pick(0, 2) != 0;
		const int pieces = in.pick(0, 3);
		const bool isUsed = in.pick(0, 1) != 0;
		const int flags = in.pick(0, 31);
		const int kind = in.pick(0, 3);
		const int number = in.pick(0, 4);
		const int difficulty = in.pick(0, 5);
		const int intelligence = in.pick(3, 25);
		const bool isSpecialist = in.pick(0, 3) == 0;
		const bool joins = in.pick(0, 1) != 0;
		const WaitingTime time(in);
		Put(people.who, { { IE_XP, 1000 } });
		StatValues stats { { IE_CLASS, isIwd2 ? 11 : 1 }, { IE_LEVEL, 5 }, { IE_INT, intelligence }, { IE_LUCK, 0 }, { IE_KIT, isSpecialist && !isIwd2 ? 0x40 : 0 } };
		if (isIwd2) stats.insert(stats.end(), { { IE_LEVELMAGE, 5 }, { IE_LEVELCLERIC, 3 }, { IE_LEVELFIGHTER, 0 }, { IE_CLASSLEVELSUM, 8 } });
		Actor* who = NewTarget(map, 7742 + n, stats, joins);
		core->GetDictionary().Set("Difficulty Level", difficulty);
		PutInBook(who, "LPLAIN", 1, false);
		// the songs have no page of their own here
		// the class has LCONJURE and LHIGH in another level than their files, where IWD2 learns them again (D908)
		const bool isTwice = isIwd2 && which < 4 && (spell == 1 || spell == 6);
		if (isKnown && spell != 4 && spell != 7 && !isTwice) PutInBook(who, names[spell], pieces, isUsed);
		Events();
		Seed(7742 + n);
		const SavedPerson before(who);
		auto fx = OpcodeEffect(OpcodeNumber(which < 3 ? "Spell:Learn" : which == 3 ? "Spell:Add" : "Spell:Remove"), which < 3 ? flags : number, which < 3 ? 0 : which == 3 ? flags : kind, time.timing, time.duration);
		fx->Resource = ResRef(names[spell]);
		const std::string result = AddedBy(people.other, who, std::move(fx));
		StepsAt(s, n, result, who, laterTicks, [&] { return fmt::format("{}; book {} member {}", OpcodeFacts(before), BookOfActor(who), StatOf(people.who, IE_XP)); });
		Gone(map, who);
	}
}

// The creatures ETEACH and ETEACH2 with effects that teach LABJURE and LPLAIN and add LINNATE, a book of their own with LCONJURE and LHIGH, and a sword in the second slot for weapons. The first one has the slot -1 in use, so that its loading takes the sword and refreshes it, the second one the sword.
// In IWD2 ITEACH and ITEACH2, whose pages have LABJURE, LHIGH and LCONJURE, with a dagger in the second set of weapons, and ITEACH3, which has LINNATE and levels of a cleric too. Their effects teach LPRAY as well.
// "name loaded book; list", and the same after a refresh in the area
static void TaughtCreatures(VectorFile& file, const std::string& game)
{
	const OpcodePeople people = LaterWorld(game, false, SpellFiles({ "gemrb/tests/resources/state/learning" }));
	Map* map = people.who->GetCurrentArea();
	Section s(file, "creatures that their effects teach in " + game, Section::ALL);
	const std::vector<const char*> names = game == "iwd2" ? std::vector<const char*> { "ITEACH", "ITEACH2", "ITEACH3" } : std::vector<const char*> { "ETEACH", "ETEACH2" };
	for (const char* name : names) {
		Seed(1);
		Actor* who = gamedata->GetCreature(ResRef(name));
		if (!who) Fail(__LINE__);
		s.Line("{} loaded {}; {}", name, BookOfActor(who), OpcodeEffects(who->fxqueue));
		map->AddActor(who, true);
		who->SetPosition(Point(700, 900), false);
		who->RefreshEffects();
		s.Line("{} refreshed {}; {}", name, BookOfActor(who), OpcodeEffects(who->fxqueue));
		Gone(map, who);
	}
}

// Inputs 7743, 300 times, each with the seed 7743 + number: opcode 0..3 (0 and 1 CastFromList, 2 Identify, 3 Variable:StoreLocalVariable), list 0..4 of "lists" (a list with a star, a missing and a double one, one with one spell, an empty one, one without a file,
// none), second parameter 0..1, first parameter -5..5, name 0..2 of the variable (one with the length of two resources, one with the length of all three, one that is there already), a member 0..1, he knows LABJURE and LPLAIN 0..1, WaitingTime.
// The lines of StepsAt with laterTicks: OpcodeFacts, "list" as in ListText, the values for the action bar, the variables of the target
static void SpellListOpcodes(VectorFile& file, const std::string& game)
{
	const OpcodePeople people = LaterWorld(game, false, SpellFiles({ "gemrb/tests/resources/state/learning" }));
	Map* map = people.who->GetCurrentArea();
	const std::vector<const char*> lists { "ESPLLIST", "ESPLONE", "ESPLNONE", "NOFILE", "" };
	const std::vector<const char*> variables { "SPRITE_IS_DEADX", "AVARIABLENAMEOF24LETTERS", "OLD" };
	auto& vars = core->GetDictionary();
	Section s(file, "opcodes of spell lists in " + game);
	Inputs in { 7743 };
	for (int n = 0; n < 300; ++n) {
		const int which = in.pick(0, 3);
		const char* list = lists[in.pick(0, 4)];
		const int second = in.pick(0, 1);
		const int first = in.pick(-5, 5);
		const char* variable = variables[in.pick(0, 2)];
		const bool joins = in.pick(0, 1) != 0;
		const bool hasBook = in.pick(0, 1) != 0;
		const WaitingTime time(in);
		Actor* who = NewTarget(map, 7743 + n, { { IE_CLASS, 1 }, { IE_LEVEL, 5 } }, joins);
		if (hasBook) {
			PutInBook(who, "LABJURE", 2, false);
			PutInBook(who, "LPLAIN", 1, false);
		}
		who->locals["OLD"] = 7;
		vars.Set("ActionLevel", 0);
		vars.Set("Type", 0);
		Events();
		Seed(7743 + n);
		const SavedPerson before(who);
		auto fx = OpcodeEffect(OpcodeNumber(which < 2 ? "CastFromList" : which == 2 ? "Identify" : "Variable:StoreLocalVariable"), first, second, time.timing, time.duration);
		if (which == 3) fx->VariableName = ieVariable(variable); else fx->Resource = ResRef(list);
		const std::string result = AddedBy(people.other, who, std::move(fx));
		StepsAt(s, n, result, who, laterTicks, [&] { return fmt::format("{}; list{} action {} {}; {}", OpcodeFacts(before), ListText(who->spellbook), vars.Get("ActionLevel", 0), vars.Get("Type", 0), Variables(who->locals)); });
		Gone(map, who);
	}
}

// Inputs 7744, 300 times, each with the seed 7744 + number: kind 0..11, a table with a name 0..3 (from 1 on none, else 0..2 of "tables"), level 0..5 of "levels", an animation 0..1, one for the end 0..1, owner 0..3 (the member, the enemy, a door, nobody), a target
// 0..3 (0 has none), which is an enemy 0..1, the target without an area 0..5 (0 is), WaitingTime.
// "number added result OpcodeFacts; triggers of the owner", the newcomers and the animations of the area, and the same in refreshes of the target and the newcomers after laterTicks.
static void MonsterOpcodes(VectorFile& file, const std::string& game)
{
	Files files = SpellFiles({});
	const Files pictures = CombatFiles("-", "projectiles");
	files.insert(pictures.begin(), pictures.end());
	const OpcodePeople people = LaterWorld(game, false, files);
	Map* map = people.who->GetCurrentArea();
	Scriptable* const owners[] = { people.who, people.other, map->TMap->GetDoor(size_t(0)), nullptr };
	const std::vector<const char*> tables { "ESUMMON", "MONSUM02", "NOFILE" };
	const int levels[] = { 0, 9, 10, 500, 3000, 5000 };
	Section s(file, "summoned monsters in " + game);
	Inputs in { 7744 };
	for (int n = 0; n < 300; ++n) {
		const int kind = in.pick(0, 11);
		const bool hasTable = in.pick(0, 3) == 0;
		const char* table = tables[in.pick(0, 2)];
		const int level = levels[in.pick(0, 5)];
		const bool hasPicture = in.pick(0, 1) != 0;
		const bool hasEnd = in.pick(0, 1) != 0;
		Scriptable* owner = owners[in.pick(0, 3)];
		const bool hasTarget = in.pick(0, 3) != 0;
		const bool isEnemy = in.pick(0, 1) != 0;
		const bool isAway = in.pick(0, 5) == 0 && hasTarget;
		const WaitingTime time(in);
		Actor* who = NewTarget(map, 7744 + n, { { IE_EA, isEnemy ? EA_ENEMY : EA_PC } });
		if (owner) (owner->*Get(TriggersOf())).clear();
		const SavedPerson before(who);
		auto fx = OpcodeEffect(OpcodeNumber("MonsterSummoning"), level, kind, time.timing, time.duration);
		if (hasTable) fx->Resource = ResRef(table);
		if (hasPicture) fx->Resource2 = ResRef("SPFIREPI");
		if (hasEnd) fx->Resource3 = ResRef("SPBOOM");
		if (isAway) map->RemoveActor(who);
		const size_t count = map->GetAllActors().size();
		EffectQueue queue;
		queue.SetOwner(owner);
		const std::string result = ResultName(queue.AddEffect(std::move(fx), owner, hasTarget ? who : nullptr, Point(700, 900)));
		const auto facts = [&] { return fmt::format("{}; triggers {}{}; {}", OpcodeFacts(before), owner ? Triggers(owner) : "-", NewcomersText(map, count), CellsText(map)); };
		s.Line("{} added {} {}", n, result, facts());
		for (const int ticks : laterTicks) {
			core->GetGame()->GameTime = EFFECT_TIME + ticks;
			const auto actors = map->GetAllActors();
			who->RefreshEffects();
			for (size_t i = count; i < actors.size(); ++i) actors[i]->RefreshEffects();
			s.Line("{} {} {}", n, ticks, facts());
		}
		while (map->GetAllActors().size() > count) map->RemoveActor(map->GetAllActors().back());
		(map->*Get(CellsOf())).clear();
		if (!isAway) Gone(map, who);
		Events();
	}
}

// Those of the game besides the party leave it and the area
static void WithoutFamiliars(Map* map, size_t from)
{
	Game* game = core->GetGame();
	while (map->GetAllActors().size() > from) {
		Actor* one = map->GetAllActors().back();
		if (game->InStore(one) >= 0) game->DelNPC(game->InStore(one));
		map->RemoveActor(one);
	}
}

// Inputs 7745, 400 times, each with the seed 7745 + number: opcode 0..5 (0 to 2 FindFamiliar, 3 FamiliarBond, else FamiliarMarker), kind 0..2, alignment 0..9 of "alignments" (the last one is none; its number for the kind 1), creature 0..3 of "creatures" for the
// kind 2, Throne of Bhaal 0..1, familiars are blocked 0..3 (0), the target is the first member 0..2 (from 1 on, only for FindFamiliar), all are protagonists 0..3 (0), he has no area 0..5 (0, only a stranger) until 61 ticks later, owner 0..3 (the first member, the
// enemy, the target, nobody), an animation 0..2 of "pictures", first parameter 0..12 for the bond and 0..2 for the marker, the target is dead 0..1 for these two, and his name 0..3 of "creatures", what happens to what is new after 60 ticks 0..3 (0 it dies, 1 Throne
// of Bhaal begins), WaitingTime. The familiars of the game are "named".
// "number added result OpcodeFacts of the target; of the first member; whether familiars are blocked and how many are in the game", the newcomers and the animations of the area, and the same in refreshes of the target, the first member and the newcomers after
// laterTicks, until the target leaves. Whose familiar it is the line leaves out (D1067).
static void FamiliarOpcodes(VectorFile& file, const std::string& game)
{
	Files files = SpellFiles({});
	const Files more = CombatFiles("-", "projectiles");
	files.insert(more.begin(), more.end());
	const OpcodePeople people = LaterWorld(game, false, files);
	Actor* const member = people.who;
	Map* map = member->GetCurrentArea();
	Game* const play = core->GetGame();
	const int alignments[] = { 0x11, 0x12, 0x13, 0x21, 0x22, 0x23, 0x31, 0x32, 0x33, 0 };
	const std::vector<const char*> creatures { "EFAMA", "EFAMILAR", "NOFILE", "" };
	const std::vector<const char*> named { "EFAMA", "EFAMILAR", "NOFILE", "EFAMILAR", "EFAMA", "EFAMA", "EFAMILAR", "EFAMA", "EFAMILAR" };
	const std::vector<const char*> pictures { "", "SPFIREPI", "NOFILE" };
	for (size_t i = 0; i < named.size(); ++i) play->SetFamiliar(ResRef(named[i]), i);
	const SavedPerson start(member);
	Section s(file, "familiars in " + game);
	Inputs in { 7745 };
	for (int n = 0; n < 400; ++n) {
		const int which = in.pick(0, 5);
		const int kind = in.pick(0, 2);
		const int alignment = in.pick(0, 9);
		const char* creature = creatures[in.pick(0, 3)];
		const bool isLate = in.pick(0, 1) != 0;
		const bool isBlocked = in.pick(0, 3) == 0;
		const bool isFirst = in.pick(0, 2) != 0 && which < 3;
		const bool isTeam = in.pick(0, 3) == 0;
		const bool isAway = in.pick(0, 5) == 0 && !isFirst;
		const int by = in.pick(0, 3);
		const char* picture = pictures[in.pick(0, 2)];
		const int points = in.pick(0, 12);
		const int marker = in.pick(0, 2);
		const bool isDead = in.pick(0, 1) != 0 && which > 2;
		const int fate = in.pick(0, 3);
		const WaitingTime time(in);
		start.Restore();
		Prepared(member);
		Put(member, { { IE_ALIGNMENT, alignments[alignment] } });
		const size_t count = map->GetAllActors().size();
		Actor* who = isFirst ? member : NewTarget(map, 7745 + n, { { IE_ALIGNMENT, alignments[alignment] }, { IE_STATE_ID, isDead ? STATE_DEAD : 0 } });
		const size_t from = map->GetAllActors().size();
		if (!isFirst) who->SetScriptName(ieVariable(creature));
		play->Expansion = isLate ? GAME_TOB : 0;
		play->familiarBlock = isBlocked;
		play->SetProtagonistMode(isTeam ? ProtagonistMode::Team : ProtagonistMode::Yes);
		Events();
		Seed(7745 + n);
		const SavedPerson before(who);
		const SavedPerson beforeMember(member);
		if (isAway) map->RemoveActor(who);
		Scriptable* const owners[] = { member, people.other, who, nullptr };
		auto fx = OpcodeEffect(OpcodeNumber(which < 3 ? "FindFamiliar" : which == 3 ? "FamiliarBond" : "FamiliarMarker"), which < 3 ? alignment : which == 3 ? points : marker, which < 3 ? kind : 0, time.timing, time.duration);
		if (which < 3) fx->Resource = ResRef(creature);
		fx->Resource2 = ResRef(picture);
		const size_t first = from - (isAway ? 1 : 0);
		const auto facts = [&] {
			const std::string own = OpcodeFacts(before);
			return fmt::format("{}; member {}{}; blocked {} kept {}{}; {}", own, OpcodeEffects(member->fxqueue), Changed(beforeMember), int(play->familiarBlock), play->GetNPCCount(), NewcomersText(map, first), CellsText(map));
		};
		const std::string result = AddedBy(owners[by], who, std::move(fx));
		s.Line("{} added {} {}", n, result, facts());
		for (const int ticks : laterTicks) {
			if (who->GetInternalFlag() & IF_CLEANUP) break;
			play->GameTime = EFFECT_TIME + ticks;
			const auto actors = map->GetAllActors();
			if (ticks == 61 && isAway) map->AddActor(who, true);
			if (ticks == 60 && fate == 1) play->Expansion = GAME_TOB;
			who->RefreshEffects();
			if (who != member) member->RefreshEffects();
			for (size_t i = first; i < actors.size(); ++i) {
				if (ticks == 60 && fate == 0) actors[i]->BaseStats[IE_STATE_ID] |= STATE_DEAD;
				actors[i]->RefreshEffects();
			}
			s.Line("{} {} {}", n, ticks, facts());
		}
		(map->*Get(CellsOf())).clear();
		WithoutFamiliars(map, count);
		Events();
	}
}

// ---- stage 4, slice 1: numbers (T805 to T808) ----

// LaterWorld, where only what belongs to stage 5 stays in the list and does nothing itself
static OpcodePeople LastWorld(const std::string& game, const Files& more = {})
{
	Files files = StateFiles(game);
	files.insert(more.begin(), more.end());
	const OpcodePeople people = OpcodeWorld(game, files);
	StayInList(eyeOpcodes);
	StayInList({ "DeathWard", "Bane" });
	return people;
}

// WaitingTime, where half of the cases have a delay: 0..4 more behind it (0 is the timing 3), and its length 1..6
static WaitingTime LastTime(Inputs& in)
{
	WaitingTime time(in);
	const bool isLater = in.pick(0, 4) == 0;
	const int length = in.pick(1, 6);
	if (isLater) {
		time.timing = FX_DURATION_DELAY_LIMITED;
		time.duration = length;
	}
	return time;
}

static const std::vector<std::pair<const char*, int>> lastNumberOpcodes = {
	{ "DamageLuckModifier", IE_DAMAGELUCK }, { "VisualRangeModifier", IE_VISUALRANGE }, { "HideInShadowsModifier", IE_HIDEINSHADOWS }, { "DetectIllusionsModifier", IE_DETECTILLUSIONS }, { "SetTrapsModifier", IE_SETTRAPS },
	{ "WildSurgeModifier", IE_SURGEMOD }, { "MeleeHitModifier", IE_MELEETOHIT }, { "MeleeDamageModifier", IE_MELEEDAMAGE }, { "MissileDamageModifier", IE_MISSILEDAMAGE }, { "FistHitModifier", IE_FISTHIT }, { "FistDamageModifier", IE_FISTDAMAGE },
	{ "NPCBump", IE_NPCBUMP }, { "OffhandHitModifier", IE_HITBONUSLEFT }, { "RightHitModifier", IE_HITBONUSRIGHT }, { "Protection:Tracking", IE_NOTRACKING }, { "TurnLevelModifier", IE_TURNUNDEADLEVEL },
	{ "CheckForBerserkModifier", IE_CHECKFORBERSERK }, { "BerserkStage1Modifier", IE_BERSERKSTAGE1 }, { "DisableOverlay", IE_DISABLEOVERLAY }, { "ExistanceDelayModifier", IE_EXISTANCEDELAY }, { "DisableChunk", IE_DISABLECHUNKING },
	{ "Protection:Turn", IE_NOTURNABLE }, { "CanUseAnyItem", IE_CANUSEANYITEM }, { "AlwaysBackstab", IE_ALWAYSBACKSTAB }, { "TimelessState", IE_DISABLETIMESTOP }, { "AvatarRemovalModifier", IE_AVATARREMOVAL },
	{ "NoCircleState", IE_NOCIRCLE }, { "TitleModifier", IE_TITLE1 }, { "*Crash*", IE_TITLE2 }, { "DisplayEyesOverlay", IE_TITLE2 }, { "MakeUnselectable", IE_TITLE2 }, { "Spell:ApplySpellOnMove", IE_TITLE2 },
	{ "ChangeBackstab", IE_BACKSTABDAMAGEMULTIPLIER }, { "Protection:String", IE_TITLE2 }, { "BerserkStage2Modifier", IE_BERSERKSTAGE2 }, { "BackstabModifier", IE_BACKSTABDAMAGEMULTIPLIER }, { "ExploreModifier", IE_EXPLORE },
	{ "SummonDisable", IE_SUMMONDISABLE }, { "ChaosShieldModifier", IE_CHAOSSHIELD }, { "ForceSurgeModifier", IE_FORCESURGE }, { "SaveBonus", IE_SAVEVSDEATH }, { "Proficiency", IE_PROFICIENCYBASTARDSWORD },
	{ "ScriptingState", IE_SCRIPTINGSTATE1 }, { "ScriptingState", IE_SCRIPTINGSTATE1 },
};

// Inputs 7801, 800 times, each with the seed 7801 + number: row of lastNumberOpcodes, kind 0..5, amount -30..130, base stat 0..20, the scripting state 0..101 that is the second parameter of ScriptingState, 0..3 for Proficiency (0 to 2 are the first proficiencies, 3 is 256),
// a member 0..1, LastTime, then 0..2 more effects of the opcode in the list, both with an amount of -5..5 and the kind 0. The resource is SPWI101.
// "number name -" for an opcode that the game does not have, else the lines of StepsAt with laterTicks: OpcodeFacts, StateMore and the spell of a backstab.
static void LastNumberOpcodes(VectorFile& file, const std::string& game)
{
	const OpcodePeople people = LastWorld(game);
	Map* map = people.who->GetCurrentArea();
	Section s(file, "last opcodes of numbers in " + game);
	Inputs in { 7801 };
	for (int n = 0; n < 800; ++n) {
		const auto& row = lastNumberOpcodes[in.pick(0, int(lastNumberOpcodes.size()) - 1)];
		const std::string name = row.first;
		ieDword second = in.pick(0, 5);
		const int amount = in.pick(-30, 130);
		const int base = in.pick(0, 20);
		const int state = in.pick(0, 101);
		const int proficiency = in.pick(0, 3);
		const bool joins = in.pick(0, 1) != 0;
		const WaitingTime time = LastTime(in);
		const int others = in.pick(0, 2);
		const int first = in.pick(-5, 5);
		const int amounts[] = { first, in.pick(-5, 5) };
		const int opcode = OpcodeNumber(name);
		if (opcode < 0) {
			s.Line("{} {} -", n, name);
			continue;
		}
		if (name == "ScriptingState") second = state;
		if (name == "Proficiency") second = proficiency == 3 ? 256 : IE_PROFICIENCYBASTARDSWORD + proficiency;
		Actor* who = NewTarget(map, 7801 + n, { { row.second, base } }, joins);
		const SavedPerson before(who);
		for (int i = 0; i < others; ++i) InList(who, opcode, amounts[i], name == "Proficiency" || name == "ScriptingState" ? second : 0);
		auto fx = OpcodeEffect(opcode, amount, second, time.timing, time.duration);
		fx->Resource = ResRef("SPWI101");
		const std::string result = AddedBy(people.other, who, std::move(fx));
		StepsAt(s, n, result, who, laterTicks, [&] { return OpcodeFacts(before) + StateMore(who) + " stab " + Text(who->BackstabResRef); });
		Gone(map, who);
	}
}

// Inputs 7802, 400 times, each with the seed 7802 + number: opcode 0..5 (StoneSkin2Modifier, State:Set, ModalStateCheck, SevenEyes, OffscreenAIModifier, Protection:Backstab), skins 0..3, state 0..13 (13 is 64), is_variable 0..1 for State:Set and 0..5 as the modal state
// that is asked for, his modal state 0..5, eye 0..6 (the first parameter) and its bit 0..6, dead 0..3 (0 is), with LABJURE or without a spell 0..1, twice 0..1, a member 0..1, LastTime. He is a mage of the level 5 with LPLAIN in his book, and not active.
// "number -" for an opcode that the game does not have, else the lines of StepsAt with laterTicks: OpcodeFacts, StateMore, HeldMore, whether he is active, BookOfActor.
static void SkinOpcodes(VectorFile& file, const std::string& game)
{
	const OpcodePeople people = LastWorld(game, SpellFiles({ "gemrb/tests/resources/state/learning" }));
	Map* map = people.who->GetCurrentArea();
	const std::vector<const char*> names { "StoneSkin2Modifier", "State:Set", "ModalStateCheck", "SevenEyes", "OffscreenAIModifier", "Protection:Backstab" };
	Section s(file, "opcodes of skins, states and eyes in " + game);
	Inputs in { 7802 };
	for (int n = 0; n < 400; ++n) {
		const int which = in.pick(0, 5);
		const int skins = in.pick(0, 3);
		const int state = in.pick(0, 13);
		const int variable = in.pick(0, 1);
		const int asked = in.pick(0, 5);
		const int modal = in.pick(0, 5);
		const int eye = in.pick(0, 6);
		const int bit = in.pick(0, 6);
		const bool isDead = in.pick(0, 3) == 0;
		const bool hasSpell = in.pick(0, 1) != 0;
		const bool isTwice = in.pick(0, 1) != 0;
		const bool joins = in.pick(0, 1) != 0;
		const WaitingTime time = LastTime(in);
		const int opcode = OpcodeNumber(names[which]);
		if (opcode < 0) {
			s.Line("{} -", n);
			continue;
		}
		StatValues stats { { IE_CLASS, game == "iwd2" ? 11 : 1 }, { IE_LEVEL, 5 }, { IE_INT, 18 }, { IE_LUCK, 0 }, { IE_KIT, 0 } };
		if (game == "iwd2") {
			for (const auto& one : StatValues { { IE_LEVELMAGE, 5 }, { IE_LEVELCLERIC, 0 }, { IE_LEVELFIGHTER, 0 }, { IE_CLASSLEVELSUM, 5 } }) stats.push_back(one);
		}
		Actor* who = NewTarget(map, 7802 + n, stats, joins);
		PutInBook(who, "LPLAIN", 1, false);
		if (isDead) Put(who, { { IE_STATE_ID, STATE_DEAD } });
		(who->*Get(ModalOf())).State = Modal(modal);
		who->Deactivate();
		Events();
		Seed(7802 + n);
		const SavedPerson before(who);
		std::string results;
		for (int i = 0; i < (isTwice ? 2 : 1); ++i) {
			auto fx = OpcodeEffect(opcode, which == 0 ? skins : which == 3 ? eye : 0, which == 1 ? (state == 13 ? 64 : state) : ieDword(variable), time.timing, time.duration);
			fx->IsVariable = ieWord(which == 1 ? variable : which == 2 ? asked : which == 3 ? bit : 0);
			if (which == 3 && hasSpell) fx->Resource = ResRef("LABJURE");
			results += (i ? "," : "") + AddedBy(people.other, who, std::move(fx));
		}
		StepsAt(s, n, results, who, laterTicks, [&] { return fmt::format("{}{}{}; active {} book {}", OpcodeFacts(before), StateMore(who), HeldMore(who), int((who->GetInternalFlag() & IF_ACTIVE) != 0), BookOfActor(who)); });
		Gone(map, who);
	}
}

// Inputs 7803, twice for each number 0..401 in the low word of the second parameter, each with the seed 7803 + line: the kind 0..5 in the high word, amount -30..130, a member 0..1, LastTime. Without the two stats of a puppet, whose master the refresh looks for, and
// without the animation, as StateMore needs one that is there.
// The lines of StepsAt with laterTicks: OpcodeFacts, where the list shows the opcode that takes over, and StateMore.
static void NumberedStats(VectorFile& file, const std::string& game)
{
	const OpcodePeople people = LastWorld(game);
	Map* map = people.who->GetCurrentArea();
	Section s(file, "stats set by their number in " + game);
	Inputs in { 7803 };
	for (int n = 0; n < 804; ++n) {
		const int number = n / 2;
		const int kind = in.pick(0, 5);
		const int amount = in.pick(-30, 130);
		const bool joins = in.pick(0, 1) != 0;
		const WaitingTime time = LastTime(in);
		if (number == IE_PUPPETTYPE || number == IE_PUPPETID || number == IE_ANIMATION_ID) continue;
		Actor* who = NewTarget(map, 7803 + n, {}, joins);
		const SavedPerson before(who);
		const std::string result = AddedBy(people.other, who, OpcodeEffect(OpcodeNumber("Stat:SetStat"), amount, ieDword(kind << 16 | number), time.timing, time.duration));
		StepsAt(s, n, result, who, laterTicks, [&] { return OpcodeFacts(before) + StateMore(who); });
		Gone(map, who);
	}
}

// Inputs 7804, 300 times: 0..3 memorized songs (LSONG, LABJURE, LCONJURE) in the page of the songs of IWD2, in BG2 in that of a mage, the first one is used 0..3 (0 is), then three times whether there is a song 0..2 (0 is none), its number 0..3 and LastTime.
// The songs are BARDA to BARDC. "number step results = song; list" when they are added and in refreshes after laterTicks.
static void SongOpcodes(VectorFile& file, const std::string& game)
{
	const OpcodePeople people = LastWorld(game, SpellFiles({ "gemrb/tests/resources/state/learning" }));
	Map* map = people.who->GetCurrentArea();
	const int type = game == "iwd2" ? int(IE_IWD2_SPELL_SONG) : int(IE_SPELL_TYPE_WIZARD);
	Section s(file, "songs in " + game);
	Inputs in { 7804 };
	for (int n = 0; n < 300; ++n) {
		const int songs = in.pick(0, 3);
		const bool isUsed = in.pick(0, 3) == 0;
		Actor* who = NewTarget(map, 7804 + n, {});
		for (int i = 0; i < songs; ++i) {
			const auto page = MakeHolder<CREKnownSpell>();
			page->SpellResRef = ResRef(std::vector<const char*> { "LSONG", "LABJURE", "LCONJURE" }[i]);
			page->Level = 0;
			page->Type = ieWord(type);
			(who->spellbook.*Get(AddKnown()))(page, 0);
			who->spellbook.SetMemorizableSpellsCount(9, type, 0, false);
			who->spellbook.MemorizeSpell(page, true);
		}
		if (isUsed) who->spellbook.HaveSpell(ResRef("LSONG"), HS_DEPLETE);
		who->BardSong = ResRef();
		std::string results;
		for (int i = 0; i < 3; ++i) {
			const bool isThere = in.pick(0, 2) != 0;
			const int number = in.pick(0, 3);
			const WaitingTime time = LastTime(in);
			if (!isThere) continue;
			auto fx = OpcodeEffect(OpcodeNumber("ChangeBardSong"), 0, number, time.timing, time.duration);
			fx->Resource = ResRef(std::vector<const char*> { "BARDA", "BARDB", "BARDC" }[i]);
			results += (results.empty() ? "" : ",") + AddedBy(people.other, who, std::move(fx));
		}
		StepsAt(s, n, results.empty() ? "-" : results, who, laterTicks, [&] { return fmt::format("= {}; {}", Text(who->BardSong), OpcodeEffects(who->fxqueue)); });
		Gone(map, who);
	}
}

// Inputs 7805, 300 times: weapons 0..3 of "gears", the hand 0..1 that hit last (1 only with a weapon there), kind 0..1, amount 1..5, source 0..2 (none, WDAGGER, WSWORD), type of the thing 0..3 (0 is none, else 16, 20 and 15), is_variable 0..3, LastTime.
// "number added result = critical bonus; list" and the same in refreshes after laterTicks. Always with a weapon, as C++ ends without one (D1176).
static void CriticalOpcodes(VectorFile& file, const std::string& game)
{
	Files files = BodyFiles();
	files["wbows.itm"] = ReadAll(RepoPath("gemrb/tests/resources/effects/bodies/wbows.itm"));
	const OpcodePeople people = LastWorld(game, files);
	Map* map = people.who->GetCurrentArea();
	const std::vector<std::pair<const char*, const char*>> gears { { "w0:wdagger", "w0" }, { "w0:wsword s0:wdagger", "w0" }, { "w0:wdagger s0:wsword", "w0" }, { "w0:wbows q0:warrow*5", "q0" } };
	Section s(file, "critical hits by weapon in " + game);
	Inputs in { 7805 };
	for (int n = 0; n < 300; ++n) {
		const auto& gear = gears[in.pick(0, 3)];
		const bool isLeft = in.pick(0, 1) != 0;
		const int kind = in.pick(0, 1);
		const int amount = in.pick(1, 5);
		const int source = in.pick(0, 2);
		const int type = in.pick(0, 3);
		const int variable = in.pick(0, 3);
		const WaitingTime time = LastTime(in);
		Actor* who = NewTarget(map, 7805 + n, {});
		WearForReal(who, gear.first, gear.second);
		who->RefreshEffects();
		who->usedLeftHand = isLeft && who->weaponInfo[1].extHeader;
		if (!who->weaponInfo[who->usedLeftHand].item) Fail(__LINE__);
		Events();
		auto fx = OpcodeEffect(OpcodeNumber("CriticalHitModifier"), amount, kind, time.timing, time.duration);
		fx->SourceRef = ResRef(std::vector<const char*> { "", "WDAGGER", "WSWORD" }[source]);
		fx->Parameter3 = std::vector<ieDword> { 0, 16, 20, 15 }[type];
		fx->IsVariable = ieWord(variable);
		const std::string result = AddedBy(people.other, who, std::move(fx));
		StepsAt(s, n, result, who, laterTicks, [&] { return fmt::format("hand {} = {}; {}", int(who->usedLeftHand), StatOf(who, IE_CRITICALHITBONUS), OpcodeEffects(who->fxqueue)); });
		Gone(map, who);
	}
}

// Two digits: whether he may use WSWORD if nothing is against it, and if it is not for fighters
static std::string MayUse(const Actor* who)
{
	std::string text;
	for (const ieDword bits : { 0u, 0xffffffffu }) {
		Item item;
		item.Name = ResRef("WSWORD");
		item.UsabilityBitmask = bits;
		text += who->Unusable(&item) == HCStrings::count ? '1' : '0';
	}
	return text;
}

// Inputs 7806, 500 times: kind 2..11, power 0..2, value 0..4 of "values" for the kinds 2 to 9 (0 is everybody), name 0..3 of the kind 10 (-1, 5, 6, 7), name 0..4 of the kind 11 (none, ZOE, zoe, ZOEANDAL, JAN), a member who can be exported 0..1, his script name 0..1 (ZOE, ZOEANDALL),
// whether the effect is for WSWORD or WDAGGER 0..3 (0 is the dagger), LastTime. He has the name 5, class 2, race 1, sex 1, alignment 0x11 and is for the party. "number added result = MayUse; list" and the same in refreshes after laterTicks
static void UsabilityOpcodes(VectorFile& file, const std::string& game)
{
	const OpcodePeople people = LastWorld(game);
	Map* map = people.who->GetCurrentArea();
	const std::vector<std::vector<ieDword>> values { { 0, EA_PC, EA_GOODCUTOFF, EA_EVILCUTOFF, EA_ENEMY }, { 0, 1, 2, 4, 255 }, { 0, 1, 2, 3, 4 }, { 0, 2, 1, 3, 4 }, { 0, 1, 2, 3, 255 }, { 0, 1, 2, 3, 4 }, { 0, 0x11, 0x10, 0x01, 0x23 }, { 0, 1, 2, 0x4000, 0x80000000 } };
	const std::vector<const char*> names { "", "ZOE", "zoe", "ZOEANDAL", "JAN" };
	Section s(file, "things that may be used in " + game);
	Inputs in { 7806 };
	for (int n = 0; n < 500; ++n) {
		const int kind = in.pick(2, 11);
		const int power = in.pick(0, 2);
		const int value = in.pick(0, 4);
		const int text = in.pick(0, 3);
		const int name = in.pick(0, 4);
		const bool isExportable = in.pick(0, 1) != 0;
		const bool isLong = in.pick(0, 1) != 0;
		const bool isOther = in.pick(0, 3) == 0;
		const WaitingTime time = LastTime(in);
		Actor* who = NewTarget(map, 7806 + n, { { IE_EA, EA_PC }, { IE_GENERAL, 1 }, { IE_RACE, 1 }, { IE_SPECIFIC, 1 }, { IE_SEX, 1 }, { IE_ALIGNMENT, 0x11 }, { IE_KIT, 0 }, { IE_LEVEL, 5 }, { IE_CANUSEANYITEM, 0 }, { IE_MC_FLAGS, isExportable ? MC_EXPORTABLE : 0 } });
		who->SetName(ieStrRef(5), 0);
		who->SetScriptName(ieVariable(isLong ? "ZOEANDALL" : "ZOE"));
		const ieDword first = kind == 10 ? std::vector<ieDword> { 0xffffffff, 5, 6, 7 }[text] : kind == 11 ? 0 : values[kind - 2][value];
		auto fx = OpcodeEffect(OpcodeNumber("Usability:ItemUsability"), first, kind, time.timing, time.duration);
		fx->Power = power;
		fx->SourceRef = ResRef(isOther ? "WDAGGER" : "WSWORD");
		if (kind == 11) fx->Resource = ResRef(names[name]);
		const std::string result = AddedBy(people.other, who, std::move(fx));
		StepsAt(s, n, result, who, laterTicks, [&] { return fmt::format("= {}; {}", MayUse(who), OpcodeEffects(who->fxqueue)); });
		Gone(map, who);
	}
}

// 20 blows, each with the seed 7807 + number: a digit for each, 1 if it misses because of a concealment
static std::string ConcealedBlows(Actor* who, Actor* target)
{
	Game* const play = core->GetGame();
	std::string text;
	const std::string miss = fmt::format("$H{}", int(HCStrings::ConcealedMiss));
	for (int n = 0; n < 20; ++n) {
		const auto stats = target->BaseStats;
		const auto modified = target->Modified;
		Events();
		Seed(7807 + n);
		who->objects.LastTarget = target->GetGlobalID();
		who->attackcount = who->*Get(RoundAttacks()) = 4;
		who->Timers.roundStart = who->Timers.nextAttack = ++play->GameTime;
		who->Timers.lastAttack = 0;
		who->PerformAttack(play->GameTime);
		(who->*Get(AttackProjectile())).reset();
		text += Events().find(miss) != std::string::npos ? '1' : '0';
		target->BaseStats = stats;
		target->Modified = modified;
	}
	return text;
}

// ---- stage 4, slice 2: contingencies (T809 to T812) ----

// Spells, wishes and the table of the tables of monsters
static const std::string listFiles = "gemrb/tests/resources/effects/lists";

// The world of CastOpcodes, without its things, and with the files of "more"
static OpcodePeople ContingencyWorld(const std::string& game, const std::vector<std::string>& more = {})
{
	std::vector<std::string> folders { "gemrb/tests/resources/projectiles/casting", "gemrb/tests/resources/projectiles" };
	folders.insert(folders.end(), more.begin(), more.end());
	Files files = SpellFiles(folders);
	// a thing, whose name Protection:Spell3 tells
	if (!more.empty()) files.emplace("uwand.itm", ReadAll(RepoPath("gemrb/tests/resources/projectiles/casting/uwand.itm")));
	const OpcodePeople people = LastWorld(game, files);
	for (Actor* one : { people.who, people.other, people.neutral }) {
		Emptied(one);
		// the creature has none in IWD2
		Put(one, { { IE_VISUALRANGE, 30 } });
	}
	Events();
	return people;
}

// The marker of a cast is the number of an actor: "#n" in the place of the parameter 4
static std::string WithIds(std::string text, const std::vector<Actor*>& people)
{
	for (const Actor* one : people) {
		const std::string number = fmt::format(",{},", one->GetGlobalID());
		for (size_t at = text.find(number); at != std::string::npos; at = text.find(number)) text.replace(at, number.size(), fmt::format(",{},", Id(one)));
	}
	return text;
}

// Nobody has a spell, triggers or effects of the case before, and all have 40 hit points. With "runs" a cast of SPWI302 at the neutral one runs.
static void BeforeCast(const OpcodePeople& people, Scriptable* caster, bool runs)
{
	for (Actor* one : { people.who, people.other, people.neutral }) {
		Emptied(one);
		Put(one, { { IE_HITPOINTS, 40 }, { IE_STATE_ID, 0 } });
		(one->*Get(TriggersOf())).clear();
	}
	(caster->*Get(TriggersOf())).clear();
	caster->SetSpellResRef(ResRef(runs ? "SPWI302" : ""));
	caster->SpellHeader = runs ? 0 : -1;
	caster->objects.LastSpellTarget = runs ? people.neutral->GetGlobalID() : 0;
	caster->objects.LastTargetPos = runs ? people.neutral->Pos : Point(-1, -1);
	caster->SetInternalFlag(IF_FORCEUPDATE, BitOp::NAND);
}

static ResRef StoredSpell(int number) { return ResRef(std::vector<const char*> { "", "SPWI301", "CTOUCH", "NOFILE" }[number]); }

static const std::vector<unsigned short> awaitedTriggers { trigger_hitby, trigger_attackedby, trigger_tookdamage, trigger_killed };

// Inputs 7811, 900 times, each with the seed 7811 + number: condition 0..17 of "conditions" (without those of D1071 and D1072), aim 0..4, three spells 0..3 of StoredSpell, CTOUCH has the range 0, a contingency 0..1, power 0..12, hit points 0..9 of "points" of 60 (at least 1 for a condition that asks for them, and 5 for one that asks for somebody near),
// extra 0..5 of "extras", his state 0..3 (none, poisoned, stunned, both), with SS_SANCTUARY (Overlay:Sanctuary) 0..1, haste 0..4 (none, State:Hasted of the kinds 0 to 2, State:Slowed), his allegiance 0..2 (not for a member), the one who hit last 0..3 (nobody, the enemy, himself, the
// neutral one), the neutral one stands at 0..3 of "spots", as far away as the enemy at the third one, and is dead 0..3 (0 is), owner 0..3 (the enemy, himself, a door, the member), a spell of the owner and of the target runs 0..1, 0..2 pieces of SPWI301 in his book and 0..1 of CTOUCH,
// a member 0..1, LastTime, and before each step the ticks of the owner 0..5 of "ticks" and a new trigger 0..4 (0 and 1 that of the condition, 2 one of awaitedTriggers 0..3, else none).
// "number step" OpcodeFacts of the target, BookOfActor, CasterMore of him, and when the effect is added also of the owner. The projectiles go after each line.
static void ConditionOpcodes(VectorFile& file, const std::string& game)
{
	const OpcodePeople people = ContingencyWorld(game);
	Map* map = people.who->GetCurrentArea();
	const std::vector<int> conditions { COND_GOTHIT, COND_NEAR, COND_HP_HALF, COND_HP_QUART, COND_HP_LOW, COND_HELPLESS, COND_POISONED, COND_ATTACKED, COND_EVERYROUND, COND_TOOKDAMAGE, COND_KILLER, COND_TIMEOFDAY, COND_NEARX, COND_STATECHECK, COND_HP_LT, COND_HP_PERCENT_LT, COND_SPELLSTATE, 22 };
	const std::vector<int> points { 0, 1, 5, 6, 14, 15, 29, 30, 40, 60 };
	const ieDword round = core->Time.round_size;
	const std::vector<ieDword> ticks { 0, 0, round, round / 2, 2 * round, 7 };
	const Point spots[] = { Point(600, 940), Point(720, 900), Point(760, 900), Point(700, 960) };
	Scriptable* door = map->TMap->GetDoor(size_t(0));
	Section s(file, "casts on a condition in " + game);
	Inputs in { 7811 };
	for (int n = 0; n < 900; ++n) {
		const int condition = conditions[in.pick(0, 17)];
		const int aim = in.pick(0, 4);
		const int spells[] = { in.pick(0, 3), in.pick(0, 3), in.pick(0, 3) };
		const bool isOnce = in.pick(0, 1) != 0;
		const int power = in.pick(0, 12);
		const int drawnPoints = points[in.pick(0, 9)];
		const int row = in.pick(0, 5);
		const int state = in.pick(0, 3);
		const bool isSanctuary = in.pick(0, 1) != 0;
		const int haste = in.pick(0, 4);
		const int side = in.pick(0, 2);
		const int hitter = in.pick(0, 3);
		const int spot = in.pick(0, 3);
		const bool isDead = in.pick(0, 3) == 0;
		const int by = in.pick(0, 3);
		const bool runs = in.pick(0, 1) != 0;
		const int pieces = in.pick(0, 2);
		const int otherPieces = in.pick(0, 1);
		const bool joins = in.pick(0, 1) != 0;
		const WaitingTime time = LastTime(in);
		const std::vector<int> extras = condition == COND_TIMEOFDAY ? std::vector<int> { 0, 1, 2, 3, 4, 2 } :
			condition == COND_NEARX			    ? std::vector<int> { 0, 1, 2, 3, 5, 100 } :
			condition == COND_STATECHECK		    ? std::vector<int> { 0, STATE_POISONED, STATE_STUNNED, STATE_POISONED | STATE_STUNNED, 1, 0xffff } :
			condition == COND_HP_LT			    ? std::vector<int> { 0, 1, 6, 15, 30, 61 } :
			condition == COND_HP_PERCENT_LT		    ? std::vector<int> { 0, 2, 10, 25, 50, 101 } :
								      std::vector<int> { SS_SANCTUARY, SS_SANCTUARY, SS_SANCTUARY + 32, 0, 255, 300 };
		// the first refresh takes one of them, and below 0 they are never low (D1174). Nobody sees the dead, who should see the others here (D1091)
		const int hitPoints = condition == COND_NEAR || condition == COND_NEARX ? std::max(drawnPoints, 5) : condition == COND_HP_HALF || condition == COND_HP_QUART || condition == COND_HP_LOW || condition == COND_HP_LT || condition == COND_HP_PERCENT_LT ? std::max(drawnPoints, 1) : drawnPoints;
		people.neutral->SetPosition(spots[spot], false);
		Actor* who = NewTarget(map, 7811 + n, { { IE_HITPOINTS, hitPoints }, { IE_VISUALRANGE, 30 }, { IE_STATE_ID, (state & 1 ? STATE_POISONED : 0) | (state & 2 ? STATE_STUNNED : 0) } }, joins);
		if (!joins) Put(who, { { IE_EA, std::vector<int> { EA_PC, EA_ENEMY, EA_NEUTRAL }[side] } });
		Scriptable* owner = std::vector<Scriptable*> { people.other, who, door, people.who }[by];
		BeforeCast(people, owner, runs);
		BeforeCast(people, who, runs);
		if (isDead) Put(people.neutral, { { IE_STATE_ID, STATE_DEAD } });
		PutInBook(who, "SPWI301", pieces, false);
		PutInBook(who, "CTOUCH", otherPieces, false);
		who->objects.LastHitter = std::vector<ieDword> { 0, people.other->GetGlobalID(), who->GetGlobalID(), people.neutral->GetGlobalID() }[hitter];
		if (isSanctuary) InList(who, OpcodeNumber("Overlay:Sanctuary"), 0, 0);
		if (haste) InList(who, OpcodeNumber(haste == 4 ? "State:Slowed" : "State:Hasted"), 0, haste == 4 ? 0 : haste - 1);
		Events();
		Seed(7811 + n);
		const SavedPerson before(who);
		std::string result;
		for (size_t step = 0; step <= laterTicks.size(); ++step) {
			Scriptable* now = step ? who : owner;
			now->Ticks = now->AdjustedTicks = ticks[in.pick(0, 5)];
			const int kind = in.pick(0, 4);
			const int another = in.pick(0, 3);
			auto& triggers = who->*Get(TriggersOf());
			if (kind < 2 && condition == COND_GOTHIT) triggers.emplace_back(trigger_hitby);
			if (kind < 2 && condition == COND_ATTACKED) triggers.emplace_back(trigger_attackedby);
			if (kind < 2 && condition == COND_TOOKDAMAGE) triggers.emplace_back(trigger_tookdamage);
			if (kind < 2 && condition == COND_KILLER) triggers.emplace_back(trigger_killed);
			if (kind == 2) triggers.emplace_back(awaitedTriggers[another]);
			if (step) {
				core->GetGame()->GameTime = EFFECT_TIME + laterTicks[step - 1];
				who->RefreshEffects();
			} else {
				auto fx = OpcodeEffect(OpcodeNumber("CastSpellOnCondition"), aim, condition, time.timing, time.duration);
				fx->Parameter3 = isOnce;
				fx->Power = power;
				fx->IsVariable = ieWord(extras[row]);
				fx->Resource = StoredSpell(spells[0]);
				fx->Resource2 = StoredSpell(spells[1]);
				fx->Resource3 = StoredSpell(spells[2]);
				result = "added " + AddedBy(owner, who, std::move(fx));
			}
			const std::string facts = WithIds(OpcodeFacts(before), { who, people.who, people.other, people.neutral });
			s.Line("{} {} {}; book {}{}{}", n, step ? std::to_string(laterTicks[step - 1]) : result, facts, BookOfActor(who), CasterMore(who), step || owner == who ? "" : " by" + CasterMore(owner));
			(map->*Get(ProjectilesOf())).clear();
		}
		owner->ClearActions();
		owner->SetSpellResRef(ResRef());
		owner->SpellHeader = -1;
		for (Actor* one : { people.who, people.other, people.neutral }) Emptied(one);
		Gone(map, who);
	}
}

// A contingency of the condition 13 for each time of the day 0..4, added at the start of the hours 5, 6, 7, 20, 21 and 22 and one tick before: "hour minus extra aim = result", and the projectiles. Only on himself (aim 0) the hour counts.
static void ConditionHours(VectorFile& file)
{
	const OpcodePeople people = ContingencyWorld("bg2");
	Map* map = people.who->GetCurrentArea();
	Section s(file, "contingencies for a time of the day in bg2");
	for (const int hour : { 5, 6, 7, 20, 21, 22 }) {
		for (const int minus : { 0, 1 }) {
			for (int extra = 0; extra < 5; ++extra) {
				for (const int aim : { 0, 2 }) {
					Actor* who = NewTarget(map, 1, { { IE_EA, EA_PC } });
					BeforeCast(people, people.other, false);
					people.other->Ticks = 0;
					core->GetGame()->GameTime = hour * core->Time.hour_size - minus;
					auto fx = OpcodeEffect(OpcodeNumber("CastSpellOnCondition"), aim, COND_TIMEOFDAY, FX_DURATION_INSTANT_PERMANENT_AFTER_BONUSES, 0);
					fx->Parameter3 = 1;
					fx->IsVariable = ieWord(extra);
					fx->Resource = ResRef("CTOUCH");
					const std::string result = AddedBy(people.other, who, std::move(fx));
					s.Line("{} {} {} {} = {}{}", hour, minus, extra, aim, result, FlyingText(map));
					(map->*Get(ProjectilesOf())).clear();
					Gone(map, who);
				}
			}
		}
	}
}

// Inputs 7812, 600 times, each with the seed 7812 + number: opcode 0..3 (CreateContingency, Sequencer:Create, Sequencer:Store, Sequencer:Activate), the first parameter 0..9 and the second one 0..3, another effect in the list 0..3 (none, one of the opcode that the two first ones look for, the
// other one of the two, one of the opcode from another source), a cutscene 0..3 (0 is), the third parameter 0..1, three spells 0..3 of StoredSpell, 0..2 pieces of SPWI301 and 0..1 of CTOUCH in his book, stored sequencers of the target 0..2 and of the enemy 0..2 (for Sequencer:Activate, with SPWI302, CTOUCH
// and NOFILE, and with SPWI301 alone), level of the caster 0..12, owner 0..3 (the enemy, himself, a door, the member), a member 0..1, LastTime. The source is SPWI301.
// "number step" OpcodeFacts of the target, the window with P0, P1, the low and the high word of P2, the last spell on him, BookOfActor, CasterMore of him, then " by" CasterMore of the owner when it is added, and the list of the enemy. The projectiles go after each line.
static void SequencerOpcodes(VectorFile& file, const std::string& game)
{
	const OpcodePeople people = ContingencyWorld(game);
	Map* map = people.who->GetCurrentArea();
	Scriptable* door = map->TMap->GetDoor(size_t(0));
	const std::vector<const char*> names { "CreateContingency", "Sequencer:Create", "Sequencer:Store", "Sequencer:Activate" };
	const auto source = ResRef("SPWI301");
	Section s(file, "sequencers in " + game);
	Inputs in { 7812 };
	for (int n = 0; n < 600; ++n) {
		const int which = in.pick(0, 3);
		const int first = in.pick(0, 9);
		const int second = in.pick(0, 3);
		const int another = in.pick(0, 3);
		const bool isCutscene = in.pick(0, 3) == 0;
		const int third = in.pick(0, 1);
		const int spells[] = { in.pick(0, 3), in.pick(0, 3), in.pick(0, 3) };
		const int pieces = in.pick(0, 2);
		const int otherPieces = in.pick(0, 1);
		const int stored[] = { in.pick(0, 2), in.pick(0, 2) };
		const int level = in.pick(0, 12);
		const int by = in.pick(0, 3);
		const bool joins = in.pick(0, 1) != 0;
		const WaitingTime time = LastTime(in);
		Actor* who = NewTarget(map, 7812 + n, {}, joins);
		Scriptable* owner = std::vector<Scriptable*> { people.other, who, door, people.who }[by];
		BeforeCast(people, owner, false);
		BeforeCast(people, who, false);
		PutInBook(who, "SPWI301", pieces, false);
		PutInBook(who, "CTOUCH", otherPieces, false);
		if (which < 2 && another) {
			const bool isStore = (which == 1) != (another == 2);
			auto fx = OpcodeEffect(OpcodeNumber(isStore ? "Sequencer:Store" : "CastSpellOnCondition"), 0, 0, FX_DURATION_INSTANT_PERMANENT_AFTER_BONUSES, 0);
			fx->SourceRef = another == 3 ? ResRef("SPWI302") : source;
			who->fxqueue.AddEffect(std::move(fx));
		}
		if (which == 3) {
			for (const int one : { 0, 1 }) {
				for (int i = 0; i < stored[one]; ++i) {
					auto fx = OpcodeEffect(OpcodeNumber("Sequencer:Store"), 0, 0, FX_DURATION_INSTANT_PERMANENT_AFTER_BONUSES, 0);
					fx->Resource = ResRef(i ? "SPWI301" : "SPWI302");
					if (!i) {
						fx->Resource2 = ResRef("CTOUCH");
						fx->Resource3 = ResRef("NOFILE");
					}
					(one ? people.other : who)->fxqueue.AddEffect(std::move(fx));
				}
			}
		}
		if (isCutscene) core->GetGameControl()->SetScreenFlags(ScreenFlags::Cutscene, BitOp::OR);
		Events();
		Seed(7812 + n);
		const SavedPerson before(who);
		std::string result;
		for (size_t step = 0; step <= laterTicks.size(); ++step) {
			if (step) {
				core->GetGame()->GameTime = EFFECT_TIME + laterTicks[step - 1];
				who->RefreshEffects();
			} else {
				auto fx = OpcodeEffect(OpcodeNumber(names[which]), first, second, time.timing, time.duration);
				fx->Parameter3 = third;
				fx->CasterLevel = level;
				fx->SourceRef = source;
				if (which == 2) {
					fx->Resource = StoredSpell(spells[0]);
					fx->Resource2 = StoredSpell(spells[1]);
					fx->Resource3 = StoredSpell(spells[2]);
				}
				result = "added " + AddedBy(owner, who, std::move(fx));
			}
			std::string window = "-";
			int& flags = core->*Get(EventFlags());
			if (flags & EF_SEQUENCER) {
				flags &= ~EF_SEQUENCER;
				const auto& vars = core->GetDictionary();
				const ieDword last = vars.Get("P2", 0);
				window = fmt::format("{},{},{},{}", vars.Get("P0", 0), vars.Get("P1", 0), last & 0xffff, last >> 16);
			}
			s.Line("{} {} {}; window {} spell {} book {}{}{}; {}", n, step ? std::to_string(laterTicks[step - 1]) : result, OpcodeFacts(before), window, int32_t(who->objects.LastSpellOnMe), BookOfActor(who), CasterMore(who),
			       step || owner == who ? "" : " by" + CasterMore(owner), OpcodeEffects(people.other->fxqueue));
			(map->*Get(ProjectilesOf())).clear();
		}
		core->GetGameControl()->SetScreenFlags(ScreenFlags::Cutscene, BitOp::NAND);
		owner->ClearActions();
		for (Actor* one : { people.who, people.other, people.neutral }) Emptied(one);
		Gone(map, who);
	}
}

// A CastSpellOnCondition for good by an enemy, whose time is that of a round
static std::unique_ptr<Effect> OnCondition(int condition, int aim, const char* spell, int extra = 0)
{
	auto fx = OpcodeEffect(OpcodeNumber("CastSpellOnCondition"), aim, condition, FX_DURATION_INSTANT_PERMANENT_AFTER_BONUSES, 0);
	fx->IsVariable = ieWord(extra);
	fx->Resource = ResRef(spell);
	return fx;
}

// How many projectiles there are, which go
static size_t Flying(Map* map)
{
	auto& all = map->*Get(ProjectilesOf());
	const size_t count = all.size();
	all.clear();
	return count;
}

// ---- stage 4, slice 3: copies (T813 to T817) ----

// The numbers of these wherever they stand, in stats and parameters too, as in Id
static std::string ImageIds(std::string text, const std::vector<Actor*>& people)
{
	for (const Actor* one : people) {
		const std::string number = std::to_string(one->GetGlobalID());
		for (size_t at = text.find(number); at != std::string::npos; at = text.find(number)) text.replace(at, number.size(), Id(one));
	}
	return text;
}

// "id name place orientation stance", scripts, what differs from the master before the image (Changed), list, things, book, and " leaves" if it goes
static std::string CopyText(SavedPerson master, Actor* copy)
{
	master.who = copy;
	return fmt::format("{} {} {} {} {} scripts {}{}; {}; {} book {}{}", Id(copy), Text(copy->GetScriptName()), Str(copy->Pos), int(copy->GetOrientation()), int(copy->GetStance()), ScriptsOf(copy), Changed(master), OpcodeEffects(copy->fxqueue),
			   InventoryLine(copy->inventory), BookOfActor(copy), copy->GetInternalFlag() & IF_CLEANUP ? " leaves" : "");
}

// Inputs 7821, 300 times, each with the seed 7821 + number: kind 0..3, a member, an enemy or a neutral one 0..3 (0 and 1 are the member), things 0..3 of "gears" (none with effects, as those of worn things count twice in C++, D1094), 0..2 pieces of SPWI301 and of SPPR301, one is used 0..1, effects in the list 0..3 (the resistance to fire for good from 1 on, the one to magical fire
// until 30 ticks later from 2 on, one that has ended for 3), all with the kind 1, as C++ counts the others twice (D1094), the class script WARRIOR8 0..1, level 0..11, direction 0..15, a spell 0..2 of "spells" for the kind 0, timing 0..4 (0 with 1..4 seconds, 10 with 20..50 ticks, 1, 9, 0x1000 with 20..50 ticks;
// no delay, as such an image copies itself without end), caster 0..5 (0 to 3 himself, 4 the enemy, 5 a door), a picture 0..1, what happens 0..5 (0 and 1 nothing, 2 the image dies, 3 the master dies, 4 a cast of the master is cut off, 5 the image is gone).
// The master is the caster, or he himself for the door. The random numbers begin anew behind the image, as C++ has drawn some for the effects of the copy (D1094). LevelDrainModifier stays in the list and does nothing, as C++ would repeat it (D1055).
// "number step OpcodeFacts of the master; CopyText; animations": made, two refreshes of the master, one of the image, one of the master, what happens with a refresh of the master and one of the image, then the image one tick before the end and at it.
static void ProjectedImages(VectorFile& file, const std::string& game)
{
	const OpcodePeople people = ContingencyWorld(game);
	StayInList({ "LevelDrainModifier" });
	Map* map = people.who->GetCurrentArea();
	Scriptable* door = map->TMap->GetDoor(size_t(0));
	using Gear = std::pair<const char*, const char*>;
	const std::vector<Gear> gears { { "-", "-" }, { "w0:wdagger b0:wpotion*2", "w0" }, { "b0:warrow*5 b1:wsword^1000", "-" }, { "w0:wtwohan b3:wquest", "w0" } };
	const std::vector<const char*> spells { "", "SIMULACR", "NOFILE" };
	Section s(file, "projected images in " + game);
	Inputs in { 7821 };
	for (int n = 0; n < 300; ++n) {
		const int kind = in.pick(0, 3);
		const int role = in.pick(0, 3);
		const Gear& gear = gears[in.pick(0, 3)];
		const int pieces[] = { in.pick(0, 2), in.pick(0, 2) };
		const bool isOneUsed = in.pick(0, 1) != 0;
		const int listed = in.pick(0, 3);
		const bool hasScript = in.pick(0, 1) != 0;
		const int level = in.pick(0, 11);
		const int face = in.pick(0, 15);
		const char* spell = spells[in.pick(0, 2)];
		const int timing = std::vector<int> { FX_DURATION_INSTANT_LIMITED, FX_DURATION_INSTANT_LIMITED_TICKS, FX_DURATION_INSTANT_PERMANENT, FX_DURATION_INSTANT_PERMANENT_AFTER_BONUSES, FX_DURATION_ABSOLUTE }[in.pick(0, 4)];
		const int seconds = in.pick(1, 4);
		const int ticks = in.pick(20, 50);
		const int by = in.pick(0, 5);
		const bool hasPicture = in.pick(0, 1) != 0;
		const int happens = in.pick(0, 5);
		Actor* who = NewTarget(map, 7821 + n, { { IE_LEVEL, level } }, role < 2);
		if (role > 1) Put(who, { { IE_EA, role == 2 ? EA_ENEMY : EA_NEUTRAL } });
		Actor* master = by == 4 ? people.other : who;
		Scriptable* owner = by == 5 ? door : static_cast<Scriptable*>(master);
		WearAndHold(who, gear.first, gear.second);
		PutInBook(who, "SPWI301", pieces[0], isOneUsed);
		PutInBook(who, "SPPR301", pieces[1], isOneUsed);
		who->SetScript(ResRef(hasScript ? "WARRIOR8" : ""), SCR_CLASS, false);
		who->SetOrientation(ClampToOrientation(face), false);
		if (listed > 0) InList(who, OpcodeNumber("FireResistanceModifier"), 33, 1);
		if (listed > 1) who->fxqueue.AddEffect(OpcodeEffect(OpcodeNumber("MagicalFireResistanceModifier"), 22, 1, FX_DURATION_ABSOLUTE, EFFECT_TIME + 30));
		if (listed > 2) who->fxqueue.AddEffect(OpcodeEffect(OpcodeNumber("MagicalColdResistanceModifier"), 11, 1, FX_DURATION_JUST_EXPIRED, 0));
		who->RefreshEffects();
		Events();
		Seed(7821 + n);
		const SavedPerson source(who);
		const SavedPerson before(master);
		const size_t count = map->GetAllActors().size();
		auto fx = OpcodeEffect(OpcodeNumber("ProjectImage"), 0, kind, timing, timing == FX_DURATION_INSTANT_LIMITED ? seconds : timing == FX_DURATION_INSTANT_LIMITED_TICKS ? ticks : timing == FX_DURATION_ABSOLUTE ? EFFECT_TIME + ticks : 0);
		fx->Resource = ResRef(spell);
		fx->CasterLevel = 9;
		if (hasPicture) fx->Resource3 = ResRef("SPFIREPI");
		const std::string result = AddedBy(owner, who, std::move(fx));
		if (map->GetAllActors().size() != count + 1) Fail(__LINE__);
		Actor* copy = map->GetAllActors().back();
		Seed(7821 + n);
		const auto line = [&](const std::string& step) { s.Line("{}", ImageIds(fmt::format("{} {} {}; {}; {}", n, step, OpcodeFacts(before), CopyText(source, copy), CellsText(map)), { who, people.other, copy })); };
		line("made " + result);
		for (Actor* one : { master, master, copy, master }) {
			one->RefreshEffects();
			line(one == copy ? "image" : "master");
		}
		if (happens == 2) Put(copy, { { IE_STATE_ID, STATE_DEAD } });
		if (happens == 3) Put(master, { { IE_STATE_ID, STATE_DEAD } });
		if (happens == 4) master->InterruptCasting = true;
		if (happens == 5) map->RemoveActor(copy);
		master->RefreshEffects();
		line(fmt::format("happens {}", happens));
		master->InterruptCasting = false;
		if (happens != 5) {
			for (const int after : { 0, 15 * seconds - 1, 15 * seconds, 60 }) {
				core->GetGame()->GameTime = EFFECT_TIME + after;
				copy->RefreshEffects();
				line(std::to_string(after));
			}
			map->RemoveActor(copy);
		}
		(map->*Get(CellsOf())).clear();
		before.Restore();
		Gone(map, who);
	}
}

// The end of each thing that has one in the lists is 1, as its number is wrong in C++ (D1076)
static void EndsAtOne(Inventory& inventory)
{
	for (int slot = 0; slot < inventory.GetSlotCount(); ++slot) {
		CREItem* item = inventory.GetSlotItem(slot);
		if (item && item->Expired) item->Expired = 1;
	}
}

// Inputs 7822, 300 times, each with the seed 7822 + number: opcode 0..3 (0 and 1 DropWeapon, 2 Item:CreateDays, 3 DrainItems), a member 0..1, things 0..7 of "gears" ("drained" for DrainItems), a name 0..5 for what falls (none up to 2), kind 0..2, the number of a slot 0..5 (-1, the weapon, the one behind it, the armor, a
// high one, any) 0..40, a name 0..2 for what is made, charges 0..3 for each kind, a familiar 0..2 (0 is, if he is no member), a full backpack 0..2 (0 is), the third part of the games works like Throne of Bhaal 0..3 (0 does, where DrainItems does nothing), WaitingTime, which is one of 0, 1 and 9 for DropWeapon (D1175).
// The lines of StepsAt with laterTicks: OpcodeFacts, and ThingsMore of him and of the first member, to whom the things of a familiar go. Then "number piles" with what lies at both places. The end of what is made for days is 1, or none for an effect that stays for good from exactly this tick on (D1076).
static void LostThings(VectorFile& file, const std::string& game)
{
	const OpcodePeople people = LastWorld(game);
	Map* map = people.who->GetCurrentArea();
	using Gear = std::pair<const char*, const char*>;
	const std::vector<Gear> gears { { "w0:wsword b0:wsword", "w0" }, { "m0:wsword", "m0" }, { "w0:wdagger s0:wshield i0:wpotion*2", "w0" }, { "w0:wsword^1000 i0:wring", "w0" }, { "w0:wdagger^8 w1:wsword", "w1" }, { "-", "-" }, { "a:warmor r0:wring h:whelm", "-" }, { "b0:warrow*5 i0:wpotion*2", "-" } };
	const std::vector<Gear> drained { { "w0:wsword*3/2^4020 b0:wpotion*2^4020", "w0" }, { "b0:wring*1^4000 b1:wpotion*3^20 b2:wquest*2^4120 b3:wquest*2^4020", "-" }, { "b0:NOFILE*4^4020 b1:wpotion*3/2^4020", "-" }, { "q0:warrow*5^4020 s0:wshield*2^4020", "-" } };
	const std::vector<const char*> falls { "", "", "", "WSWORD", "WARROW", "NOFILE" };
	const std::vector<const char*> makes { "WPOTION", "WARROW", "WSWORD" };
	Section s(file, "lost and made things in " + game);
	Inputs in { 7822 };
	for (int n = 0; n < 300; ++n) {
		const int which = in.pick(0, 3);
		const bool joins = in.pick(0, 1) != 0;
		const int worn = in.pick(0, 7);
		const char* name = falls[in.pick(0, 5)];
		const int kind = in.pick(0, 2);
		const int where = in.pick(0, 5);
		const int any = in.pick(0, 40);
		const char* made = makes[in.pick(0, 2)];
		const int charges[] = { in.pick(0, 3), in.pick(0, 3), in.pick(0, 3) };
		const bool isFamiliar = in.pick(0, 2) == 0 && !joins;
		const bool isFull = in.pick(0, 2) == 0 && which == 2;
		const bool isLater = in.pick(0, 3) == 0;
		WaitingTime time(in);
		if (which < 2) {
			time.timing = std::vector<int> { FX_DURATION_INSTANT_LIMITED, FX_DURATION_INSTANT_PERMANENT, FX_DURATION_INSTANT_PERMANENT_AFTER_BONUSES }[any % 3];
			time.duration = time.timing == FX_DURATION_INSTANT_LIMITED ? 2 : 0;
		}
		Actor* who = NewTarget(map, 7822 + n, { { IE_EA, isFamiliar ? EA_FAMILIAR : EA_PC } }, joins);
		const Gear& gear = which == 3 ? drained[worn % 4] : gears[worn];
		WearAndHold(people.who, "-", "-");
		WearAndHold(who, gear.first, gear.second);
		if (isFull) FillSlots(isFamiliar ? people.who : who, true);
		who->RefreshEffects();
		people.who->RefreshEffects();
		Events();
		Seed(7822 + n);
		if (isLater) core->SetFeature(GFFlags::FIXED_MORALE_OPCODE);
		else
			core->ClearFeature(GFFlags::FIXED_MORALE_OPCODE);
		const SavedPerson before(who);
		const int slots[] = { -1, Inventory::GetWeaponSlot(), Inventory::GetWeaponSlot() + 1, Inventory::GetArmorSlot(), 1000, any };
		auto fx = OpcodeEffect(OpcodeNumber(which < 2 ? "DropWeapon" : which == 2 ? "Item:CreateDays" : "DrainItems"), which < 2 ? slots[where] : which == 2 ? charges[0] : kind, which < 2 ? kind : 0, time.timing, time.duration);
		if (which < 2) fx->Resource = ResRef(name);
		if (which == 2) {
			fx->Resource = ResRef(made);
			fx->Parameter3 = charges[1];
			fx->Parameter4 = charges[2];
		}
		const std::string result = AddedBy(people.other, who, std::move(fx));
		StepsAt(s, n, result, who, laterTicks, [&] {
			EndsAtOne(who->inventory);
			EndsAtOne(people.who->inventory);
			return OpcodeFacts(before) + ThingsMore(who) + ThingsMore(people.who);
		});
		for (const Actor* one : { who, people.who }) EndsAtOne(map->GetPile(one->Pos)->inventory);
		const std::string own = Pile(map, who->Pos);
		s.Line("{} piles {} and {}", n, own, Pile(map, people.who->Pos));
		Gone(map, who);
	}
}

// The members of the party: "id area place orientation stance", state and hit points, general kind
static std::string MembersText()
{
	const Game* game = core->GetGame();
	std::string text;
	for (int i = 0; i < game->GetPartySize(false); ++i) {
		const Actor* one = game->GetPC(i, false);
		text += fmt::format("; {} {} {} {} {} {} {} {}", Id(one), Text(one->GetCurrentArea()->GetScriptRef()), Str(one->Pos), int(one->GetOrientation()), int(one->GetStance()), StatOf(one, IE_STATE_ID), StatOf(one, IE_HITPOINTS), StatOf(one, IE_GENERAL));
	}
	return text;
}

static void Dies(Actor* who)
{
	who->Die(nullptr);
	Put(who, { { IE_STATE_ID, STATE_DEAD }, { IE_HITPOINTS, 0 } });
	(who->*Get(TriggersOf())).clear();
}

// Inputs 7823, 300 times, each with the seed 7823 + number: opcode 0..2 (MassRaiseDead, SwapHP, Disintegrate; MassRaiseDead for one that the game does not have), owner 0..3 (the enemy, himself, a door, the member), the member is dead 0..1, a second one 0..2 (0 is not there, 1 in the area, 2 in ar0110), who is dead 0..1,
// he himself is a member 0..1 and dead 0..1 (only for MassRaiseDead), a place 0..1, a direction 0..15, hit points 1..60 of him and of the owner, kind 0..1 for SwapHP, a table of IDS 0..1 (general, race), whether it fits 0..3 (0 does not), no pieces 0..3 (0 has the stat), WaitingTime. He is worth 100 points.
// The lines of StepsAt with laterTicks: OpcodeFacts, HarmMore, the experience of the member, the hit points of the enemy and MembersText.
static void RaisedAndSwapped(VectorFile& file, const std::string& game)
{
	const OpcodePeople people = LastWorld(game);
	Map* map = people.who->GetCurrentArea();
	Map* other = core->GetGame()->GetMap(ResRef("ar0110"), false);
	if (!other) Fail(__LINE__);
	Isolate(other);
	core->GetGame()->SetProtagonistMode(ProtagonistMode::Team);
	Scriptable* door = map->TMap->GetDoor(size_t(0));
	const std::vector<const char*> names { "MassRaiseDead", "SwapHP", "Disintegrate" };
	Section s(file, "raising, swapping and disintegrating in " + game);
	Inputs in { 7823 };
	for (int n = 0; n < 300; ++n) {
		int which = in.pick(0, 2);
		const int by = in.pick(0, 3);
		const bool isMemberDead = in.pick(0, 1) != 0;
		const int second = in.pick(0, 2);
		const bool isSecondDead = in.pick(0, 1) != 0;
		const bool joins = in.pick(0, 1) != 0;
		const bool isDead = in.pick(0, 1) != 0;
		const Point place = in.pick(0, 1) ? Point(650, 950) : Point(500, 800);
		const int face = in.pick(0, 15);
		const int points = in.pick(1, 60);
		const int hisPoints = in.pick(1, 60);
		const int kind = in.pick(0, 1);
		const int table = in.pick(3, 4);
		const bool fits = in.pick(0, 3) != 0;
		const int noPieces = in.pick(0, 3) == 0;
		const WaitingTime time(in);
		if (OpcodeNumber(names[which]) < 0) which = 0;
		for (Actor* one : { people.who, people.other }) Put(one, { { IE_XP, 1000 }, { IE_STATE_ID, 0 }, { IE_HITPOINTS, hisPoints }, { IE_MAXHITPOINTS, 60 } });
		people.who->SetPosition(Point(600, 900), false);
		Actor* who = NewTarget(map, 7823 + n, { { IE_GENERAL, 1 }, { IE_RACE, 1 }, { IE_DISABLECHUNKING, noPieces }, { IE_XPVALUE, 100 }, { IE_HITPOINTS, points } }, joins);
		if (!joins) Put(who, { { IE_EA, EA_ENEMY } });
		Actor* more = nullptr;
		if (second && which == 0) {
			more = AddMember(second == 1 ? map : other, second == 1 ? Point(800, 900) : Point(400, 400));
			Put(more, { { IE_HITPOINTS, 30 }, { IE_MAXHITPOINTS, 60 } });
			if (isSecondDead) Dies(more);
		}
		if (which == 0 && isMemberDead) Dies(people.who);
		if (which == 0 && isDead) Dies(who);
		for (Actor* one : { people.who, people.other, who }) (one->*Get(TriggersOf())).clear();
		Events();
		Seed(7823 + n);
		Scriptable* owner = std::vector<Scriptable*> { people.other, who, door, people.who }[by];
		const SavedPerson before(who);
		auto fx = OpcodeEffect(OpcodeNumber(names[which]), which == 2 ? (fits ? 1 : 2) : 0, which == 0 ? face : which == 1 ? kind : table, time.timing, time.duration);
		fx->Pos = place;
		const std::string result = AddedBy(owner, who, std::move(fx));
		StepsAt(s, n, result, who, laterTicks, [&] {
			return fmt::format("{}{}; {} {}{}", OpcodeFacts(before), HarmMore(who), StatOf(people.who, IE_XP), StatOf(people.other, IE_HITPOINTS), MembersText());
		});
		for (Actor* one : { people.who, people.other }) Emptied(one);
		if (more) Gone(more->GetCurrentArea(), more);
		Gone(who->GetCurrentArea(), who);
	}
}

// A spell without a file in the book, of this kind and level (from 1 on), so many times, of which the first ones are used
static void PutOnPage(Actor* who, int type, int level, const std::string& name, int pieces, int used)
{
	const auto page = MakeHolder<CREKnownSpell>();
	page->SpellResRef = ResRef(name);
	page->Level = level - 1;
	page->Type = type;
	who->spellbook.SetMemorizableSpellsCount(9, type, level - 1, false);
	for (int i = 0; i < pieces; ++i) who->spellbook.MemorizeSpell(page, i >= used);
}

// Inputs 7824, 300 times, each with the seed 7824 + number: opcode 0..3 (DrainSpells, RestoreSpells, SpellTrap, MagicalRest; MagicalRest for one that the game does not have), for the books of a priest and of a wizard and for the levels 1 to 4 each 0..2 pieces, of which 0..2 are used, 0..2 innate spells of which one is used, a number
// 0..5 (how many go, or the level), kind 0..1 (the book), what a spell trap still takes 0..3, dead 0..3 (0 is), fatigue 0..10 and intoxication 0..50, effects in the list 0..1 (a FatigueModifier, the icons of fatigue and of haste), things without charges 0..1, WaitingTime.
// Spells are given back from the highest level only, as C++ asks for no other one (D1089): if that level has no used spell, the lower ones have none too.
// The lines of StepsAt with laterTicks: OpcodeFacts, BookOfActor, ThingsMore and the time of the last rest.
static void SpellsGivenBack(VectorFile& file, const std::string& game)
{
	const OpcodePeople people = LastWorld(game);
	Map* map = people.who->GetCurrentArea();
	const std::vector<const char*> names { "DrainSpells", "RestoreSpells", "SpellTrap", "MagicalRest" };
	Section s(file, "spells used up and given back in " + game);
	Inputs in { 7824 };
	for (int n = 0; n < 300; ++n) {
		int which = in.pick(0, 3);
		int pieces[2][4];
		int used[2][4];
		for (int book = 0; book < 2; ++book) {
			for (int level = 0; level < 4; ++level) {
				pieces[book][level] = in.pick(0, 2);
				used[book][level] = std::min(pieces[book][level], in.pick(0, 2));
			}
		}
		const int innate = in.pick(0, 2);
		const int number = in.pick(0, 5);
		const int kind = in.pick(0, 1);
		const int left = in.pick(0, 3);
		const bool isDead = in.pick(0, 3) == 0;
		const int fatigue = in.pick(0, 10);
		const int intoxication = in.pick(0, 50);
		const bool isListed = in.pick(0, 1) != 0;
		const bool hasThings = in.pick(0, 1) != 0;
		const WaitingTime time(in);
		if (OpcodeNumber(names[which]) < 0) which = 3;
		const int asked = which == 2 ? IE_SPELL_TYPE_WIZARD : kind ? IE_SPELL_TYPE_PRIEST : IE_SPELL_TYPE_WIZARD;
		if ((which == 1 || which == 2) && number && (number > 4 || !used[asked][number - 1])) {
			for (int level = 0; level < std::min(number, 4); ++level) used[asked][level] = 0;
		}
		Actor* who = NewTarget(map, 7824 + n, { { IE_STATE_ID, isDead ? STATE_DEAD : 0 }, { IE_FATIGUE, fatigue }, { IE_INTOXICATION, intoxication } });
		WearAndHold(who, hasThings ? "w0:wsword*0 b0:wpotion*0" : "-", hasThings ? "w0" : "-");
		for (int book = 0; book < 2; ++book) {
			for (int level = 0; level < 4; ++level) PutOnPage(who, book, level + 1, fmt::format("{}{}01", book ? "SPWI" : "SPPR", level + 1), pieces[book][level], used[book][level]);
		}
		PutOnPage(who, IE_SPELL_TYPE_INNATE, 1, "SPIN101", innate, 1);
		who->Timers.lastRested = 0;
		Events();
		Seed(7824 + n);
		const SavedPerson before(who);
		if (isListed) {
			InList(who, OpcodeNumber("FatigueModifier"), 3, 0);
			InList(who, OpcodeNumber("Icon:Display"), 0, ieDword(PI::FATIGUE));
			InList(who, OpcodeNumber("Icon:Display"), 0, 38);
		}
		auto fx = OpcodeEffect(OpcodeNumber(names[which]), which == 2 ? left : number, which == 1 || which == 0 ? kind : 0, time.timing, time.duration);
		if (which == 2) fx->Parameter3 = number;
		const std::string result = AddedBy(people.other, who, std::move(fx));
		StepsAt(s, n, result, who, laterTicks, [&] { return fmt::format("{}; book {}{}; rested {}", OpcodeFacts(before), BookOfActor(who), ThingsMore(who), who->Timers.lastRested); });
		Gone(map, who);
	}
}

// ---- stage 4, slice 4: effects (T818 to T822) ----

// Inputs 7831, 400 times, each with the seed 7831 + number: opcode 0..6 of "names" (Cure:Confusion or RemoveEffectsByResource for one that the game does not have, by its evenness), six effects in the list, each with the kind 0..8 of "listed", the first parameter 0..1, the resource 0..2 and the source 0..2 of "files", and the
// timing 0..4 (0 and 1 are 9, 2 while worn, 3 an end after 50 ticks, 4 a delay of 3 seconds, whose cast has just come), then the first parameter of the opcode -1..1, its second one 0..5 (the icon or the button, for RemoveEffectsByResource the kind, for Cure:Confusion whether icons stay, for RemoveEffect the opcode of
// "listed" or its own), its resource 0..2, confused in the base 0..1, a wait 0..20, a member 0..1, WaitingTime. The source of the opcode is SPWI101, so the one that ends the effects of a source ends itself too.
// The lines of StepsAt with laterTicks: OpcodeFacts and the wait.
static void EndingOpcodes(VectorFile& file, const std::string& game)
{
	const OpcodePeople people = LastWorld(game);
	Map* map = people.who->GetCurrentArea();
	const std::vector<const char*> names { "Icon:Remove", "Cure:Confusion", "RemoveImmunity", "RenableButton", "RemoveEffectsByResource", "RemoveEffect", "Cure:CasterHold" };
	const std::vector<std::pair<const char*, int>> listed {
		{ "Icon:Display", int(PI::CONFUSED) }, { "Icon:Display", int(PI::RIGID) }, { "Icon:Display", 5 }, { "State:Confused", 0 }, { "PauseTarget", 0 }, { "DisableButton", 2 }, { "DisableButton", 5 }, { "Protection:Spell", 0 }, { "AcidResistanceModifier", 0 },
	};
	const std::vector<const char*> files { "", "SPWI101", "SPWI102" };
	const int numbers[] = { int(PI::CONFUSED), int(PI::RIGID), 5, 2, 0, 1 };
	Section s(file, "opcodes that end effects in " + game);
	Inputs in { 7831 };
	for (int n = 0; n < 400; ++n) {
		int which = in.pick(0, 6);
		struct Entry {
			int kind, first, resource, source, timing;
		};
		std::vector<Entry> entries;
		for (int i = 0; i < 6; ++i) {
			Entry one;
			one.kind = in.pick(0, 8);
			one.first = in.pick(0, 1);
			one.resource = in.pick(0, 2);
			one.source = in.pick(0, 2);
			one.timing = in.pick(0, 4);
			entries.push_back(one);
		}
		const int first = in.pick(-1, 1);
		const int second = in.pick(0, 5);
		const int resource = in.pick(0, 2);
		const bool isConfused = in.pick(0, 1) != 0;
		const int wait = in.pick(0, 20);
		const bool joins = in.pick(0, 1) != 0;
		const WaitingTime time(in);
		if (OpcodeNumber(names[which]) < 0) which = which % 2 ? 1 : 4;
		const int opcode = OpcodeNumber(names[which]);
		Actor* who = NewTarget(map, 7831 + n, { { IE_STATE_ID, isConfused ? STATE_CONFUSED : 0 } }, joins);
		const SavedPerson before(who);
		for (const Entry& one : entries) {
			const int timing = std::vector<int> { FX_DURATION_INSTANT_PERMANENT_AFTER_BONUSES, FX_DURATION_INSTANT_PERMANENT_AFTER_BONUSES, FX_DURATION_INSTANT_WHILE_EQUIPPED, FX_DURATION_ABSOLUTE, FX_DURATION_DELAY_LIMITED }[one.timing];
			auto fx = OpcodeEffect(OpcodeNumber(listed[one.kind].first), one.first, listed[one.kind].second, timing, one.timing == 3 ? EFFECT_TIME + 50 : one.timing == 4 ? 3 : 0);
			fx->Resource = ResRef(files[one.resource]);
			fx->SourceRef = ResRef(files[one.source]);
			if (one.timing == 4) AddedBy(people.other, who, std::move(fx));
			else
				who->fxqueue.AddEffect(std::move(fx));
		}
		who->SetWait(wait);
		Events();
		const int another = second < 5 ? OpcodeNumber(listed[second + 3].first) : opcode;
		auto fx = OpcodeEffect(opcode, first, which == 5 ? another : which == 4 ? second % 4 : which == 1 ? second % 2 : numbers[second], time.timing, time.duration);
		fx->Resource = ResRef(files[resource]);
		fx->SourceRef = ResRef("SPWI101");
		const std::string result = AddedBy(people.other, who, std::move(fx));
		StepsAt(s, n, result, who, laterTicks, [&] { return fmt::format("{}; wait {}", OpcodeFacts(before), who->GetWait()); });
		Gone(map, who);
	}
}

// Inputs 7832, 160 times, each with the seed 7832 + number: a curse 0..2 (0 is), file 0..3 of "effects" (the last one is missing), for a curse a table of IDS 0..2 (general, race, class), whether it fits 0..3 (0 does not, 1 fits, else any) and WaitingTime (for EBAID 9 instead of 1 and 3 instead of 4, D1055). For a repetition the kind 0..5,
// its first parameter 0..4, its third and fourth one 0..3, an icon 0..2 (0 has 20) and the timing 0..3 (0 and 1 are 0, 2 is 9, 3 a delay) with 1..60 seconds, 1..6 for a delay. Another repetition with EBDAM each second 0..3 (1 in front, 2 behind) for 1..60 seconds, 0..3 (0 haste, 1 slowness in the list), caster 0..2 (the member, an enemy, nobody),
// the ticks of a step 0..5 (1, 7, 15, 30, 45, 90). 900 of 1000 hit points.
// "number added results OpcodeFacts", then "number time ..." for 40 refreshes at multiples of the step, with a clean up behind each.
static void RepeatingOpcodes(VectorFile& file, const std::string& game)
{
	const OpcodePeople people = LastWorld(game, BodyFiles());
	Map* map = people.who->GetCurrentArea();
	Scriptable* const casters[] = { people.who, people.other, nullptr };
	const std::vector<const char*> effects { "EBSTR", "EBAID", "EBDAM", "NOFILE" };
	Section s(file, "effects that repeat and curse in " + game);
	Inputs in { 7832 };
	for (int n = 0; n < 160; ++n) {
		const bool isCurse = in.pick(0, 2) == 0;
		const int effect = in.pick(0, 3);
		const int table = in.pick(3, 5);
		const int fits = in.pick(0, 3);
		WaitingTime time(in);
		if (effect == 1) time.Ends();
		const int kind = in.pick(0, 5);
		const int first = in.pick(0, 4);
		const int third = in.pick(0, 3);
		const int frequency = in.pick(0, 3);
		const int icon = in.pick(0, 2) ? 0 : 20;
		const int lasting = in.pick(0, 3);
		const int seconds = in.pick(1, 60);
		const int another = in.pick(0, 3);
		const int otherSeconds = in.pick(1, 60);
		const int speed = in.pick(0, 3);
		Scriptable* caster = casters[in.pick(0, 2)];
		const int step = std::vector<int> { 1, 7, 15, 30, 45, 90 }[in.pick(0, 5)];
		if (!isCurse) {
			time.timing = lasting < 2 ? FX_DURATION_INSTANT_LIMITED : lasting == 2 ? FX_DURATION_INSTANT_PERMANENT_AFTER_BONUSES : FX_DURATION_DELAY_LIMITED;
			time.duration = lasting < 2 ? seconds : lasting == 2 ? 0 : 1 + seconds % 6;
		}
		Actor* who = NewTarget(map, 7832 + n, { { IE_MAXHITPOINTS, 1000 }, { IE_HITPOINTS, 900 }, { IE_GENERAL, 1 }, { IE_RACE, 1 }, { IE_LEVEL, 2 }, { IE_EA, EA_ENEMY } });
		const SavedPerson before(who);
		if (speed < 2) InList(who, OpcodeNumber(speed ? "State:Slowed" : "State:Hasted"), 0, 0);
		const auto addOther = [&] {
			auto other = OpcodeEffect(OpcodeNumber("ApplyEffectRepeat"), 0, 0, FX_DURATION_INSTANT_LIMITED, otherSeconds);
			other->Resource = ResRef("EBDAM");
			return AddedBy(caster, who, std::move(other));
		};
		auto fx = isCurse ? OpcodeEffect(OpcodeNumber("ApplyEffectCurse"), fits == 0 ? 99 : fits == 1 ? (table == 5 ? 2 : 1) : 0, table, time.timing, time.duration)
				  : OpcodeEffect(OpcodeNumber("ApplyEffectRepeat"), first, kind, time.timing, time.duration);
		fx->Resource = ResRef(effects[effect]);
		fx->Power = 2;
		if (!isCurse) {
			fx->Parameter3 = third;
			fx->Parameter4 = frequency;
			fx->IsVariable = icon;
		}
		std::string results;
		if (another == 1) results = addOther() + ",";
		results += AddedBy(caster, who, std::move(fx));
		if (another == 2) results += "," + addOther();
		s.Line("{} added {} {}", n, results, OpcodeFacts(before));
		for (int k = 1; k < 41; ++k) {
			const int now = (EFFECT_TIME / step + k) * step;
			core->GetGame()->GameTime = now;
			who->RefreshEffects();
			s.Line("{} {} {}", n, now, OpcodeFacts(before));
			who->fxqueue.Cleanup();
		}
		Gone(map, who);
	}
}

// Inputs 7833, 300 times, each with the seed 7833 + number: charges 0..3, level 0..10, delay 0..2 (0, 1 and 3 times 10 ticks, where 0 is the default one), spell 0..3 of "spells" (none, two that are there, one without a file), source 0..2 of "sources", power 0..12, 1..3 dice with 1..6 sides, the target is a friend, an enemy or neutral 0..2, its state
// 0..9 (0 dead, 1 petrified, 2 frozen), who is near 1..7 (a bit each for the member, the enemy and the neutral one, as C++ reads beside the list without anybody, D1084), the target without an area 0..9 (0 is), owner 0..3 (the enemy, himself, a door, the member), WaitingTime. All have 900 of 1000 hit points. The saving throw is 0 (D1092).
// The lines of StepsAt with "ticks": OpcodeFacts, and for the member, the enemy and the neutral one "; hit points, IE_EXTSTATE_ID, list". That bit goes after each line.
static void StaticCharges(VectorFile& file, const std::string& game)
{
	const OpcodePeople people = ContingencyWorld(game, { listFiles });
	Map* map = people.who->GetCurrentArea();
	Scriptable* door = map->TMap->GetDoor(size_t(0));
	const std::vector<int> ticks { 0, 7, 10, 20, 30, 60, 61, 90, 900, 901, 1800, 2700, 2701 };
	const std::vector<const char*> spells { "", "EMARK1", "SPWI301", "NOFILE" };
	const std::vector<const char*> sources { "ESTATIC", "ESTATICX", "SPWI302" };
	const std::vector<std::pair<Actor*, Point>> spots { { people.who, Point(600, 900) }, { people.other, Point(640, 900) }, { people.neutral, Point(600, 940) } };
	Section s(file, "static charges in " + game);
	Inputs in { 7833 };
	for (int n = 0; n < 300; ++n) {
		const int charges = in.pick(0, 3);
		const int level = in.pick(0, 10);
		const int delay = std::vector<int> { 0, 1, 3 }[in.pick(0, 2)];
		const char* spell = spells[in.pick(0, 3)];
		const char* source = sources[in.pick(0, 2)];
		const int power = in.pick(0, 12);
		const int thrown = in.pick(1, 3);
		const int sides = in.pick(1, 6);
		const int side = std::vector<int> { EA_PC, EA_ENEMY, EA_NEUTRAL }[in.pick(0, 2)];
		const int state = in.pick(0, 9);
		const int near = in.pick(1, 7);
		const bool isAway = in.pick(0, 9) == 0;
		const int by = in.pick(0, 3);
		const WaitingTime time(in);
		BeforeCast(people, people.other, false);
		for (size_t i = 0; i < spots.size(); ++i) {
			Actor* one = spots[i].first;
			one->SetPosition(near & (1 << i) ? spots[i].second : Point(100, 200), false);
			Put(one, { { IE_MAXHITPOINTS, 1000 }, { IE_HITPOINTS, 900 }, { IE_EXTSTATE_ID, 0 } });
		}
		Actor* who = NewTarget(map, 7833 + n, { { IE_MAXHITPOINTS, 1000 }, { IE_HITPOINTS, 900 }, { IE_VISUALRANGE, 30 }, { IE_EA, side }, { IE_STATE_ID, state == 0 ? STATE_DEAD : state == 1 ? STATE_PETRIFIED : state == 2 ? STATE_FROZEN : 0 } });
		if (isAway) map->RemoveActor(who);
		const SavedPerson before(who);
		auto fx = OpcodeEffect(OpcodeNumber("StaticCharge"), charges, level, time.timing, time.duration);
		fx->IsVariable = delay;
		fx->Resource = ResRef(spell);
		fx->SourceRef = ResRef(source);
		fx->Power = power;
		fx->DiceThrown = thrown;
		fx->DiceSides = sides;
		const std::string result = AddedBy(std::vector<Scriptable*> { people.other, who, door, people.who }[by], who, std::move(fx));
		StepsAt(s, n, result, who, ticks, [&] {
			std::string text = OpcodeFacts(before);
			for (const auto& spot : spots) {
				Actor* one = spot.first;
				text += fmt::format("; {} {} {}", StatOf(one, IE_HITPOINTS), StatOf(one, IE_EXTSTATE_ID), OpcodeEffects(one->fxqueue));
				Put(one, { { IE_EXTSTATE_ID, 0 } });
			}
			return text;
		});
		if (isAway) Events();
		else
			Gone(map, who);
	}
}

// Inputs 7834, 400 times, each with the seed 7834 + number: opcode 0..3 of "names" (the first one for one that the game does not have), owner 0..3 (the enemy, himself, a door, the member), IDS 0..6 of "kinds" with the value 0..4, the target is undead 0..1, a list or a protection names 0..4 of "spells" and comes from 0..4 of them, the list goes to the owner and so to a place
// 0..1 (not for a door), power 0..12, table of wishes 0..4 of "wishes" (the first one stands for WISHCODE, and of each table all rows fit, D1081), its stat 0..1 (wisdom, intelligence), for the monsters a table 0..2 of "tables" or none 0..1, its number 0..5, their level 0..3 of "levels", a target 0..3 (0 has none), nobody as the owner 0..3 (0 is),
// the place 0..1, WaitingTime.
// The lines of StepsAt with laterTicks: OpcodeFacts, "; hit points, list" of the enemy and of the member, the name in the token RESOURCE, the projectiles, which go after each line, the newcomers and the animations of the area. The owner of a list is refreshed too, and so are the newcomers.
static void LastLists(VectorFile& file, const std::string& game)
{
	const OpcodePeople people = ContingencyWorld(game, { listFiles });
	launchesAtPoint = true;
	Map* map = people.who->GetCurrentArea();
	Scriptable* door = map->TMap->GetDoor(size_t(0));
	const std::vector<const char*> names { "ApplyEffectsList", "Protection:Spell3", "GenerateWish", "IWDEEMonsterSummoning" };
	const int kinds[] = { 0, 1, 2, 5, 6, 43, 44 };
	const std::vector<const char*> spells { "SPWI301", "EMARK1", "UWAND", "SPWI301X", "NOFILE" };
	const std::vector<const char*> wishes { "", "EWISHALL", "EWISHALL", "EWISHANY", "NOFILE" };
	const std::vector<const char*> tables { "ESUMMON", "MONSUM03", "NOFILE" };
	const int levels[] = { 0, 10, 500, 3000 };
	Section s(file, "lists, wishes and summons of the last opcodes in " + game);
	Inputs in { 7834 };
	for (int n = 0; n < 400; ++n) {
		int which = in.pick(0, 3);
		const int by = in.pick(0, 3);
		const int kind = kinds[in.pick(0, 6)];
		const int value = in.pick(0, 4);
		const bool isUndead = in.pick(0, 1) != 0;
		const char* spell = spells[in.pick(0, 4)];
		const char* source = spells[in.pick(0, 4)];
		const bool isHome = in.pick(0, 1) != 0;
		const int power = in.pick(0, 12);
		const char* wish = wishes[in.pick(0, 4)];
		const int stat = in.pick(0, 1) ? IE_INT : 0;
		const char* table = tables[in.pick(0, 2)];
		const bool hasTable = in.pick(0, 1) != 0;
		const int number = in.pick(0, 5);
		const int level = levels[in.pick(0, 3)];
		const bool hasTarget = in.pick(0, 3) != 0;
		const bool hasOwner = in.pick(0, 3) != 0;
		const Point place = in.pick(0, 1) ? Point(650, 950) : Point(500, 800);
		const WaitingTime time(in);
		if (OpcodeNumber(names[which]) < 0) which = 0;
		BeforeCast(people, people.other, false);
		Actor* who = NewTarget(map, 7834 + n, { { IE_GENERAL, isUndead ? 4 : 1 }, { IE_WIS, 10 }, { IE_INT, 12 } });
		Scriptable* owner = which == 3 && !hasOwner ? nullptr : std::vector<Scriptable*> { people.other, who, door, people.who }[by];
		(door->*Get(TriggersOf())).clear();
		const SavedPerson before(who);
		auto fx = OpcodeEffect(OpcodeNumber(names[which]), which < 2 ? value : which == 3 ? level : 0, which < 2 ? kind : which == 2 ? stat : number, time.timing, time.duration);
		fx->Power = power;
		if (which < 2) fx->Resource = ResRef(spell);
		if (which == 1) fx->SourceRef = ResRef(source);
		if (which == 2) fx->Resource = ResRef(wish);
		if (which == 3 && hasTable) fx->Resource = ResRef(table);
		const bool isPlace = which == 0 && isHome && by != 2;
		if (isPlace) fx->Target = FX_TARGET_SELF;
		auto& tokens = core->GetTokenDictionary();
		tokens["RESOURCE"] = u"-";
		const size_t count = map->GetAllActors().size();
		EffectQueue queue;
		queue.SetOwner(owner);
		const std::string result = ResultName(queue.AddEffect(std::move(fx), owner, which == 3 && !hasTarget ? nullptr : who, place));
		const auto facts = [&] {
			const std::string text = fmt::format("{}; {} {}; {} {}; {}{}{}; {}", OpcodeFacts(before), StatOf(people.other, IE_HITPOINTS), OpcodeEffects(people.other->fxqueue), StatOf(people.who, IE_HITPOINTS), OpcodeEffects(people.who->fxqueue),
							     Utf8(tokens["RESOURCE"]), FlyingText(map), NewcomersText(map, count), CellsText(map));
			(map->*Get(ProjectilesOf())).clear();
			return text;
		};
		s.Line("{} added {} {}", n, result, facts());
		for (const int ticks : laterTicks) {
			core->GetGame()->GameTime = EFFECT_TIME + ticks;
			const auto actors = map->GetAllActors();
			who->RefreshEffects();
			if (isPlace && owner != who) static_cast<Actor*>(owner)->RefreshEffects();
			for (size_t i = count; i < actors.size(); ++i) actors[i]->RefreshEffects();
			s.Line("{} {} {}", n, ticks, facts());
		}
		while (map->GetAllActors().size() > count) map->RemoveActor(map->GetAllActors().back());
		(map->*Get(CellsOf())).clear();
		Gone(map, who);
	}
}

// ---- stage 4, slice 5: area (T823 to T826) ----

OPEN(NotesOf, &Map::mapnotes, std::vector<MapNote> Map::*);
OPEN(TrackerOf, &GameControl::trackerID, ieDword GameControl::*);
OPEN(TrackedRange, &GameControl::distance, ieDword GameControl::*);
OPEN(StopEnd, &Game::timestopEnd, ieDword Game::*);
OPEN(ShakeTicks, &GlobalTimer::shakeCounter, int GlobalTimer::*);
OPEN(ShakeOf, &GlobalTimer::shakeVec, Point GlobalTimer::*);
OPEN(WindowsOf, &Interface::winmgr, std::unique_ptr<WindowManager> Interface::*);

// Traps, lists of projectiles and of texts
static const std::string areaFiles = "gemrb/tests/resources/effects/area";

// For each projectile of the area FlightLine, its goal, level, caster and the opcodes with the first parameter of its effects. With "countsWaiting" those that wait for somebody are only counted.
static std::string AirText(Map* map, bool countsWaiting = false)
{
	std::string text;
	int waiting = 0;
	for (const auto& pro : map->*Get(ProjectilesOf())) {
		if (countsWaiting && pro->IsWaitingForTrigger()) {
			++waiting;
			continue;
		}
		text += fmt::format("; {} goal {} level {} by {}", FlightLine(*pro), Str(pro->GetDestination()), (*pro).*Get(FlightLevel()), Id(ScriptID(pro->GetCaster())));
		const EffectQueue& queue = pro->GetEffects();
		auto iter = queue.GetFirstEffect();
		while (const Effect* fx = queue.GetNextEffect(iter)) text += fmt::format(" {}:{}", fx->Opcode, int32_t(fx->Parameter1));
	}
	return countsWaiting ? fmt::format("; {} wait{}", waiting, text) : text;
}

// A projectile in the air of an area at this place
static void PutInAir(Map* map, int number, const Point& place, ProjectileState state)
{
	Projectile* pro = map->AddProjectile(core->GetProjectileServer()->GetProjectileByIndex(number), place, place);
	pro->GetEffects().AddEffect(OpcodeEffect(OpcodeNumber("Protection:Creature"), 5, 0, FX_DURATION_INSTANT_PERMANENT, 0));
	pro->SetState(state);
}

// Inputs 7841, 300 times, each with the seed 7841 + number: owner 0..3 (0 and 1 the target itself, the member, a door), class 0..1 (thief, fighter), kit 0..5 of "kits", level 1..14, skill 0..120, luck -2..2, the name of the spell 0..3 of "names", 0..7 traps of the area that wait for somebody, one more
// projectile that flies 0..1, the enemy 0..4 (0 is at 740,900, 1 is there and dead, 2 is neutral, else he is far away), what the target is 0..4 (1 has no area, 2 is silent, 3 is an enemy, 4 neutral), its text for a trap 0..1, the place x 500..900 and y 700..1000, power 0..12, the sight of the enemy 0..3 (2 for 0, else 30), WaitingTime.
// The lines of StepsAt with laterTicks: OpcodeFacts, AirText that counts who waits, the spell of the owner and the list of the member.
static void TrapOpcodes(VectorFile& file, const std::string& game)
{
	const OpcodePeople people = ContingencyWorld(game, { areaFiles });
	Map* map = people.who->GetCurrentArea();
	Scriptable* door = map->TMap->GetDoor(size_t(0));
	const int kits[] = { 0x4000, 0x4000, 0x4000, 1, 0x40, 4 };
	const std::vector<const char*> names { "ETRAP", "ETRAPLNG", "SPCL9TRP", "NOFILE" };
	Section s(file, "opcodes that set traps in " + game);
	Inputs in { 7841 };
	for (int n = 0; n < 300; ++n) {
		const int by = in.pick(0, 3);
		const bool isFighter = in.pick(0, 1) != 0;
		const int kit = kits[in.pick(0, 5)];
		const int level = in.pick(1, 14);
		const int skill = in.pick(0, 120);
		const int luck = in.pick(-2, 2);
		const char* name = names[in.pick(0, 3)];
		const int traps = in.pick(0, 7);
		const bool hasOther = in.pick(0, 1) != 0;
		const int enemy = in.pick(0, 4);
		const int what = in.pick(0, 4);
		const bool speaks = in.pick(0, 1) != 0;
		const int x = in.pick(500, 900);
		const int y = in.pick(700, 1000);
		const int power = in.pick(0, 12);
		const int his = in.pick(0, 3) ? 30 : 2;
		const WaitingTime time(in);
		BeforeCast(people, people.who, false);
		Put(people.other, { { IE_EA, enemy == 2 ? EA_NEUTRAL : EA_ENEMY }, { IE_STATE_ID, enemy == 1 ? STATE_DEAD : 0 }, { IE_VISUALRANGE, his } });
		people.other->SetPosition(enemy < 3 ? Point(740, 900) : Point(100, 200), false);
		people.who->SetPosition(Point(500, 200), false);
		const StatValues skills { { IE_CLASS, isFighter ? 2 : 4 }, { IE_KIT, kit }, { IE_LEVEL, level }, { IE_SETTRAPS, skill } };
		Put(people.who, skills);
		for (int i = 0; i < traps; ++i) PutInAir(map, 621, Point(300 + 20 * i, 300), ProjectileState::AWAITING_TRIGGER);
		if (hasOther) PutInAir(map, 621, Point(300, 320), ProjectileState::TRAVELLING);
		Actor* who = NewTarget(map, 7841 + n, skills);
		Put(who, { { IE_EA, what == 3 ? EA_ENEMY : what == 4 ? EA_NEUTRAL : EA_PC }, { IE_LUCK, luck }, { IE_VISUALRANGE, 30 }, { IE_STATE_ID, what == 2 ? STATE_SILENCED : 0 } });
		if (speaks) who->StrRefs[Verbal::TrapSet] = ieStrRef(7001);
		if (what == 1) map->RemoveActor(who);
		Scriptable* owner = std::vector<Scriptable*> { who, who, people.who, door }[by];
		owner->SetSpellResRef(ResRef("SPWI302"));
		Events();
		Seed(7841 + n);
		const SavedPerson before(who);
		auto fx = OpcodeEffect(OpcodeNumber("SetTrap"), 0, 0, time.timing, time.duration);
		fx->Resource = ResRef(name);
		fx->Pos = Point(x, y);
		fx->Power = power;
		const std::string result = AddedBy(owner, who, std::move(fx));
		StepsAt(s, n, result, who, laterTicks, [&] { return fmt::format("{}{}; is {}; {}", OpcodeFacts(before), AirText(map, true), Text(owner->SpellResRef), OpcodeEffects(people.who->fxqueue)); });
		(map->*Get(ProjectilesOf())).clear();
		if (what == 1) Events();
		else
			Gone(map, who);
	}
}

// Inputs 7842, 400 times, each with the seed 7842 + number: opcode 0..3 of "names" (in IWD2 always the last one), 0..3 notes that are there, each at the place 0..1 and read-only 0..1, the place 0..1 of the effect, its color 0..7, a target 0..3 (0 has none, only for a note), a target without an area 0..7 (0 is),
// bits of the far sight 0..15, its range 0..12 and the visual range 2..30, a member 0..1, the place x 40..1200 and y 40..900, explored 0..3 (0 nothing, 1 the place, else all), skill 0..40, wisdom 3..18, level 1..14, difficulty of the area 0..100, its text with the constant 0..1, whether the tracks are told 0..1 (not in BG2, D1085),
// the range of the tracks 0..200, WaitingTime.
// The lines of StepsAt with laterTicks: OpcodeFacts, the notes, the hash of what is explored, who tracks and how far, and the token CREATURE.
static void MapOpcodes(VectorFile& file, const std::string& game)
{
	const OpcodePeople people = LastWorld(game);
	Map* map = people.who->GetCurrentArea();
	GameControl* gc = core->GetGameControl();
	const std::vector<const char*> names { "SetMapNote", "RemoveMapNote", "Farsee", "Reveal:Tracks" };
	const Point places[] = { Point(600, 900), Point(700, 800) };
	auto& tokens = core->GetTokenDictionary();
	Section s(file, "opcodes of the map in " + game);
	Inputs in { 7842 };
	for (int n = 0; n < 400; ++n) {
		const int drawn = in.pick(0, 3);
		const int which = game == "iwd2" ? 3 : drawn;
		auto& notes = map->*Get(NotesOf());
		notes.clear();
		const int count = in.pick(0, 3);
		for (int i = 0; i < count; ++i) {
			const Point place = places[in.pick(0, 1)];
			const bool readonly = in.pick(0, 1) != 0;
			notes.emplace_back(ieStrRef(100 + i), ieWord(i), readonly);
			notes.back().Pos = place;
		}
		const Point noted = places[in.pick(0, 1)];
		const int color = in.pick(0, 7);
		const bool hasTarget = in.pick(0, 3) != 0 || which > 1;
		const bool isAway = in.pick(0, 7) == 0;
		const int bits = in.pick(0, 15);
		const int range = in.pick(0, 12);
		const int sight = in.pick(2, 30);
		const bool joins = in.pick(0, 1) != 0 && !isAway;
		const int x = in.pick(40, 1200);
		const int y = in.pick(40, 900);
		const int explored = in.pick(0, 3);
		const int skill = in.pick(0, 40);
		const int wisdom = in.pick(3, 18);
		const int level = in.pick(1, 14);
		const int difficulty = in.pick(0, 100);
		const bool isConstant = in.pick(0, 1) != 0;
		const bool isTold = in.pick(0, 1) != 0 || game != "iwd2";
		const int tracked = in.pick(0, 200);
		const WaitingTime time(in);
		map->FillExplored(explored > 1);
		if (explored == 1) map->ExploreTile(FogPoint(SearchmapPoint(Point(x, y))), true);
		gc->*Get(TrackerOf()) = gc->*Get(TrackedRange()) = 0;
		tokens["CREATURE"] = u"-";
		Actor* who = NewTarget(map, 7842 + n, { { IE_VISUALRANGE, sight }, { IE_TRACKING, skill }, { IE_WIS, wisdom }, { IE_LEVEL, level } }, joins);
		auto& tracking = map->*Get(TrackingOf());
		tracking.text = ieStrRef(812);
		tracking.enabled = isConstant;
		tracking.difficulty = difficulty;
		if (isAway) map->RemoveActor(who);
		const SavedPerson before(who);
		auto fx = OpcodeEffect(OpcodeNumber(names[which]), which == 0 ? 300 + n : which == 2 ? range : tracked, which == 0 ? color : which == 2 ? bits : isTold, time.timing, time.duration);
		fx->Pos = which < 2 ? noted : Point(x, y);
		EffectQueue queue;
		queue.SetOwner(people.other);
		const std::string result = ResultName(queue.AddEffect(std::move(fx), people.other, hasTarget ? who : nullptr, who->Pos));
		StepsAt(s, n, result, who, laterTicks, [&] {
			std::string text = OpcodeFacts(before) + "; notes";
			for (const auto& note : map->*Get(NotesOf())) text += fmt::format(" {}:{}:{}:{}", Str(note.Pos), ieDword(note.strref), note.color, int(note.readonly));
			return fmt::format("{}; map {:016x}; tracks {} {}; {}", text, BitsHash(map->ExploredBitmap), Id(ScriptID(gc->*Get(TrackerOf()))), gc->*Get(TrackedRange()), Utf8(tokens["CREATURE"]));
		});
		if (isAway) Events();
		else
			Gone(map, who);
	}
}

// Inputs 7843, 400 times, each with the seed 7843 + number: opcode 0..2 of "names" (the other one of HoW for the first, and only the first one in BG2), owner 0..2 (the enemy, the member, a door), a target 0..2 (0 has none), a target without an area 0..7 (0 is), its two effects from the projectiles 0..3 of "numbers",
// the projectile in the air 0..3 of them, its state 0..7, 0, 60 or 120 pixels away 0..2, the kind 0..3, a list 0..2 of "lists", the number 0..3 for the kind 2; for a hit its number 0..260, the fourth parameter 0..1 and the level of the caster 0..20; for the animations the name 0..4 of "animated", the way of the change 0..5 (5 is none), its bits 0..7,
// a number 0..5 of "shown", the range 0..3 of "ranges", and whether the picture has all cycles 0..1; WaitingTime.
// The lines of StepsAt with laterTicks: OpcodeFacts, AirText, and for each animation its cycle, its frame and the frame of each part.
static void PlaceOpcodes(VectorFile& file, const std::string& game)
{
	const OpcodePeople people = ContingencyWorld(game, { areaFiles });
	Map* map = people.who->GetCurrentArea();
	Scriptable* const owners[] = { people.other, people.who, map->TMap->GetDoor(size_t(0)) };
	const std::vector<const char*> names { "RemoveProjectile", "IWDVisualSpellHit", "AlterAnimation" };
	const int numbers[] = { 621, 602, 94, 186 };
	const std::vector<const char*> lists { "", "ECLEAR", "NOFILE" };
	const std::vector<const char*> animated { "BURNABL", "BURNABL1", "burnabl", "OTHER", "" };
	const int shown[] = { 0, 12, 94, 621, 0x1001, 0x1010 };
	const int ranges[] = { 0, 50, 150, 1000 };
	Section s(file, "opcodes of the area in " + game);
	Inputs in { 7843 };
	for (int n = 0; n < 400; ++n) {
		int which = in.pick(0, 2);
		Scriptable* owner = owners[in.pick(0, 2)];
		const bool hasTarget = in.pick(0, 2) != 0;
		const bool isAway = in.pick(0, 7) == 0;
		const int first = numbers[in.pick(0, 3)];
		const int second = numbers[in.pick(0, 3)];
		const int flying = numbers[in.pick(0, 3)];
		const int state = in.pick(0, 7);
		const int distance = 60 * in.pick(0, 2);
		const int kind = in.pick(0, 3);
		const char* list = lists[in.pick(0, 2)];
		const int number = numbers[in.pick(0, 3)];
		const int hit = in.pick(0, 260);
		const int fourth = in.pick(0, 1);
		const int level = in.pick(0, 20);
		const char* name = animated[in.pick(0, 4)];
		const int way = in.pick(0, 5);
		const int bits = in.pick(0, 7);
		const int picture = shown[in.pick(0, 5)];
		const int range = ranges[in.pick(0, 3)];
		const bool hasAll = in.pick(0, 1) != 0;
		const WaitingTime time(in);
		if (game == "bg2") which = 0;
		if (game == "how" && which == 0) which = 1;
		auto& animations = map->*Get(AnimationsOf());
		animations.clear();
		int height = 0;
		for (const char* one : { "BURNABL1", "BURNABL2", "BURNABLE", "OTHER" }) {
			AreaAnimation a;
			a.Name = ieVariable(one);
			a.BAM = ResRef("FCYCLE");
			a.Pos = Point(700 + 100 * height, 900);
			a.flags = AreaAnimation::Flags(hasAll ? 1 | 512 : 1);
			a.originalFlags = a.flags;
			a.sequence = height;
			a.frame = 2;
			a.height = ++height;
			a.appearance = 0xffffffff;
			map->AddAnimation(a);
		}
		Actor* who = NewTarget(map, 7843 + n, {});
		for (const int from : { first, second }) {
			auto one = OpcodeEffect(OpcodeNumber("Protection:Creature"), from, 0, FX_DURATION_INSTANT_PERMANENT_AFTER_BONUSES, 0);
			one->Projectile = from;
			who->fxqueue.AddEffect(std::move(one));
		}
		(map->*Get(ProjectilesOf())).clear();
		if (which == 0) PutInAir(map, flying, Point(700 + distance, 900), ProjectileState(state));
		if (isAway) map->RemoveActor(who);
		const SavedPerson before(who);
		auto fx = OpcodeEffect(OpcodeNumber(names[which]), which == 0 ? number : which == 2 ? bits << 16 | way : 0, which == 0 ? kind : which == 1 ? hit : picture, time.timing, time.duration);
		fx->Pos = Point(700, 900);
		fx->CasterLevel = level;
		if (which == 0) fx->Resource = ResRef(list);
		if (which == 1) fx->Parameter4 = fourth;
		if (which == 2) {
			fx->Resource = ResRef(name);
			fx->IsVariable = range;
		}
		EffectQueue queue;
		queue.SetOwner(owner);
		const std::string result = ResultName(queue.AddEffect(std::move(fx), owner, hasTarget ? who : nullptr, Point(700, 900)));
		StepsAt(s, n, result, who, laterTicks, [&] {
			std::string text = OpcodeFacts(before) + AirText(map) + ";";
			for (const auto& a : map->*Get(AnimationsOf())) {
				text += fmt::format(" {}/{}", a.sequence, a.frame);
				for (const auto& part : a.animation) text += fmt::format("/{}", part.GetCurrentFrameIndex());
			}
			return text;
		});
		(map->*Get(ProjectilesOf())).clear();
		if (isAway) Events();
		else
			Gone(map, who);
	}
}

// Three more at 700,900, whose allegiance and place change. Inputs 7844, 400 times, each with the seed 7844 + number: TeleportToTarget 0..2 (0 is), else WingBuffet of the kind 1..8, strength -10..30, direction 0..20 for the kind 5, its source x 600..800 and y 800..1000, an animation 0..5 of "figures", the direction of the target 0..15, no area 0..9
// (0 has none), dead 0..5 (0 is), then for each of the three whether it is an enemy 0..3 (0 is none, 1 a dead one) and where 0..3 of "spots"; the enemy of the world is always one. WaitingTime that is StartedOnce.
// The lines of StepsAt with laterTicks: OpcodeFacts, StateMore and Where.
static void PushOpcodes(VectorFile& file, const std::string& game)
{
	const OpcodePeople people = LastWorld(game);
	Map* map = people.who->GetCurrentArea();
	// circles of 2, 3, 5, 7, 3 and 4, the last two without a wind (wingbuff.2da)
	const int figures[] = { 0x6100, 0x7900, 0xe230, 0x1200, 0x1100, 0x1300 };
	const Point spots[] = { Point(705, 905), Point(740, 910), Point(900, 700), Point(300, 850) };
	std::vector<Actor*> others;
	for (int i = 0; i < 3; ++i) others.push_back(AddCreature(map, "protagon", spots[0]));
	Events();
	Section s(file, "opcodes that push and jump in " + game);
	Inputs in { 7844 };
	for (int n = 0; n < 400; ++n) {
		const bool jumps = in.pick(0, 2) == 0;
		const int kind = in.pick(1, 8);
		const int strength = in.pick(-10, 30);
		const int fixed = in.pick(0, 20);
		const int x = in.pick(600, 800);
		const int y = in.pick(800, 1000);
		const int figure = figures[in.pick(0, 5)];
		const int face = in.pick(0, 15);
		const bool isAway = in.pick(0, 9) == 0;
		const bool isDead = in.pick(0, 5) == 0;
		for (Actor* one : others) {
			const int side = in.pick(0, 3);
			Put(one, { { IE_EA, side ? EA_ENEMY : EA_EVILCUTOFF }, { IE_STATE_ID, side == 1 ? STATE_DEAD : 0 } });
			one->SetPosition(spots[in.pick(0, 3)], false);
		}
		const WaitingTime time = StartedOnce(WaitingTime(in));
		Actor* who = NewTarget(map, 7844 + n, { { IE_STATE_ID, isDead ? STATE_DEAD : 0 }, { IE_ANIMATION_ID, figure } });
		who->SetAnimationID(figure);
		who->SetOrientation(orient_t(face), false);
		if (isAway) map->RemoveActor(who);
		Events();
		Seed(7844 + n);
		const SavedPerson before(who);
		auto fx = OpcodeEffect(OpcodeNumber(jumps ? "TeleportToTarget" : "WingBuffet"), jumps ? 0 : strength, jumps ? 0 : kind, time.timing, time.duration);
		fx->Parameter3 = jumps ? 0 : fixed;
		fx->Source = Point(x, y);
		const std::string result = AddedBy(people.other, who, std::move(fx));
		StepsAt(s, n, result, who, laterTicks, [&] { return fmt::format("{}{}; {}", OpcodeFacts(before), StateMore(who), Where(who)); });
		if (isAway) Events();
		else
			Gone(map, who);
	}
}

// The value of a variable, "-" without one
static std::string ValueOf(const ieVarsMap& vars, const std::string& name)
{
	for (const auto& var : vars) {
		if (name == var.first.c_str()) return fmt::format("{}", var.second);
	}
	return "-";
}

static std::string ShakeText() { return fmt::format("shakes {} {}", Str(core->timer.*Get(ShakeOf())), core->timer.*Get(ShakeTicks())); }

// Inputs 7845, 400 times, each with the seed 7845 + number: opcode 0..6 of "names" (ModifyGlobalVariable for one that the game does not have), a target 0..3 (0 has none, only for 1 to 4), a member 0..1, the weather 0..7, the kind 0..3 of a shaking, its strength 0..3 of "strengths", the locations 0..3 of a cutscene, its script 0..1 (1 is ECUT), a cutscene that runs 0..3
// (0 does), a name of a variable with 8 letters or fewer 0..1, its value before 0..2 (none, 7, the highest), the amount 0..2 of "amounts", whether it is added 0..1, the kind 0..4 of a text, its list 0..2 of "lists", the amount 0..3 for the kinds 1 and 2, a text 0..2 of "texts", the number 0..3 of his own text for the kind 3, whether his texts
// run already 0..4 (0 does), WaitingTime, and for the first and the third opcode only the timings 0, 3 and 7 with 1..20 seconds.
// The lines of StepsAt with laterTicks: OpcodeFacts without the window that a cutscene closes and the flag EF_CONTROL, who stops the time and until when, bits, phase and kind of the weather, ShakeText, the cutscene mode, both lists of places, both variables and the text over the head.
static void GameOpcodes(VectorFile& file, const std::string& game)
{
	const OpcodePeople people = ContingencyWorld(game, { areaFiles });
	Map* map = people.who->GetCurrentArea();
	Game* const play = core->GetGame();
	// The vectors have no windows, and a cutscene only writes the feedback of the cursor there
	alignas(WindowManager) static unsigned char noWindows[sizeof(WindowManager)];
	auto& windows = core->*Get(WindowsOf());
	windows.reset(static_cast<WindowManager*>(static_cast<void*>(noWindows)));
	const std::vector<const char*> names { "Timestop", "ChangeWeather", "ScreenShake", "CutScene2", "ModifyGlobalVariable", "ModifyLocalVariable", "FloatText" };
	const int strengths[] = { 0, 5, -7, 0x30004 };
	const ieDword amounts[] = { 0, 3, ieDword(-2) };
	const std::vector<const char*> lists { "", "ETEXTS", "NOFILE" };
	const ieDword texts[] = { 14001, 14782, ieDword(ieStrRef::INVALID) };
	Section s(file, "opcodes of the game in " + game);
	Inputs in { 7845 };
	for (int n = 0; n < 400; ++n) {
		int which = in.pick(0, 6);
		const bool hasTarget = in.pick(0, 3) != 0;
		const bool joins = in.pick(0, 1) != 0;
		const int weather = in.pick(0, 7);
		const int kind = in.pick(0, 3);
		const int strength = strengths[in.pick(0, 3)];
		const int places = in.pick(0, 3);
		const int script = in.pick(0, 1);
		const bool runs = in.pick(0, 3) == 0;
		const std::string name = in.pick(0, 1) ? fmt::format("EVAR{:04}", n) : fmt::format("EV{}", n);
		const int old = in.pick(0, 2);
		const ieDword amount = amounts[in.pick(0, 2)];
		const int adds = in.pick(0, 1);
		const int shown = in.pick(0, 4);
		const char* list = lists[in.pick(0, 2)];
		const int left = in.pick(0, 3);
		const ieDword text = texts[in.pick(0, 2)];
		const int line = in.pick(0, 3);
		const bool speaks = in.pick(0, 4) == 0;
		WaitingTime time(in);
		const int timed = in.pick(0, 2);
		const int seconds = in.pick(1, 20);
		if (OpcodeNumber(names[which]) < 0) which = 4;
		if (which == 0 || which == 2) {
			time.timing = timed == 0 ? FX_DURATION_INSTANT_LIMITED : timed == 1 ? FX_DURATION_DELAY_LIMITED : FX_DURATION_AFTER_EXPIRES;
			time.duration = timed == 2 ? EFFECT_TIME + seconds : seconds;
		}
		Actor* who = NewTarget(map, 7845 + n, { { IE_EXTSTATE_ID, speaks ? EXTSTATE_FLOATTEXTS : 0 } }, joins);
		for (int i = 0; i < 3; ++i) who->StrRefs[Verbal(i)] = i == 2 ? ieStrRef::INVALID : ieStrRef(7001 + i);
		if (old) play->locals[ieVariable(name)] = who->locals[ieVariable(name)] = old == 1 ? 7 : 0xffffffff;
		play->TimeStop(nullptr, 0);
		play->ClearSavedLocations();
		play->ClearPlaneLocations();
		core->timer.*Get(ShakeTicks()) = 0;
		core->timer.*Get(ShakeOf()) = Point();
		core->SetCutSceneMode(runs);
		Events();
		Seed(7845 + n);
		const SavedPerson before(who);
		const ieDword firsts[] = { 0, ieDword(weather), ieDword(strength), ieDword(places), amount, amount, shown == 0 || shown == 4 ? text : shown == 3 ? ieDword(line) : ieDword(left) };
		const int seconds2[] = { 0, 0, kind, script, adds, adds, shown };
		auto fx = OpcodeEffect(OpcodeNumber(names[which]), firsts[which], seconds2[which], time.timing, time.duration);
		if (which > 2) fx->Resource = which == 3 ? ResRef("ECUT") : which == 6 ? ResRef(list) : ResRef(name);
		EffectQueue queue;
		queue.SetOwner(people.other);
		const bool isForNobody = !hasTarget && which > 0 && which < 5;
		const std::string result = ResultName(queue.AddEffect(std::move(fx), people.other, isForNobody ? nullptr : who, who->Pos));
		StepsAt(s, n, result, who, laterTicks, [&] {
			core->*Get(EventFlags()) &= ~EF_CONTROL;
			std::string facts = OpcodeFacts(before);
			const std::string closes = " | gui GUICommonWindows.CloseTopWindow()";
			const size_t at = facts.find(closes);
			if (at != std::string::npos) facts.replace(at, closes.size() + 1, facts.compare(at + closes.size(), 1, ";") ? "" : " |");
			facts += fmt::format("; stop {} {}; weather {:x} {} {}; {}; cutscene {}; places", Id(play->GetTimestopOwner()), play->*Get(StopEnd()), play->WeatherBits, play->weather->GetPhase(), (*play->weather).*Get(TypeOfSparks()), ShakeText(), int(core->InCutSceneMode()));
			for (unsigned int i = 0; i < play->GetSavedLocationCount(); ++i) facts += fmt::format(" {}:{}", Text(play->GetSavedLocationEntry(i)->AreaResRef), Str(play->GetSavedLocationEntry(i)->Pos));
			facts += " planes";
			for (unsigned int i = 0; i < play->GetPlaneLocationCount(); ++i) facts += fmt::format(" {}:{}", Text(play->GetPlaneLocationEntry(i)->AreaResRef), Str(play->GetPlaneLocationEntry(i)->Pos));
			return fmt::format("{}; variables {} {}; head {}", facts, ValueOf(play->locals, name), ValueOf(who->locals, name), HeadText(who));
		});
		core->SetCutSceneMode(false);
		// C++ would give away the fist too, and number the pile that it lies in
		if (joins) play->LeaveParty(who, false);
		Gone(map, who);
	}
	play->TimeStop(nullptr, 0);
	(void) windows.release();
}

static void OpcodeVectors(VectorFile& file)
{
	for (const char* game : { "bg2", "iwd2" }) Guarded(file, fmt::format("opcodes: delayed stuns in {}", game), [&] { DelayedStuns(file, game); });
	using Changing = void (*)(VectorFile&, const std::string&);
	const std::vector<std::tuple<const char*, std::vector<const char*>, Changing>> changing {
		{ "numbers", { "bg2", "how", "iwd2", "pst" }, NumberOpcodes },
		{ "abilities", { "bg2", "how", "iwd2", "pst" }, AbilityOpcodes },
		{ "armor", { "bg2", "how", "iwd2", "pst" }, ArmorOpcodes },
		{ "points", { "bg2", "how", "pst" }, PointOpcodes },
		{ "listed", { "bg2", "iwd2" }, ListedOpcodes },
		{ "states", { "bg2", "bg2ee", "how", "iwd2", "pst" }, StateOpcodes },
		{ "protections", { "bg2", "how", "iwd2" }, Protections },
		{ "charms", { "bg2", "iwd2" }, CharmOpcodes },
		{ "speed", { "bg2", "iwd2" }, SpeedOpcodes },
		{ "sleep", { "bg2", "how", "iwd2" }, SleepOpcodes },
		{ "cures", { "bg2", "iwd2", "pst" }, CureOpcodes },
	};
	const auto run = [&](const decltype(changing)& groups) {
		for (const auto& one : groups) {
			for (const char* game : std::get<1>(one)) Guarded(file, fmt::format("opcodes: {} in {}", std::get<0>(one), game), [&] { std::get<2>(one)(file, game); });
		}
	};
	run(changing);
	Guarded(file, "opcodes: petrified in iwd2", [&] { Petrified(file); });
	run({
		{ "damage", { "bg2", "bg2ee", "iwd2", "pst" }, DamageOpcodes },
		{ "death", { "bg2", "iwd2" }, DeathOpcodes },
		{ "healing", { "bg2", "iwd2" }, HealingOpcodes },
		{ "poison", { "bg2", "bg2ee", "iwd2" }, PoisonOpcodes },
		{ "diseases", { "bg2", "how", "iwd2" }, DiseaseOpcodes },
		{ "regeneration", { "bg2", "iwd2" }, RegenerationOpcodes },
		{ "dispel", { "bg2", "bg2ee" }, DispelOpcodes },
		{ "turning", { "bg2", "how" }, TurnOpcodes },
	});
	run({
		{ "colors", { "bg2" }, ColorOpcodes },
		{ "colors for all", { "pst" }, GlobalColorOpcodes },
		{ "looks", { "bg2", "pst" }, LookOpcodes },
		{ "riches", { "bg1", "bg2", "bg2ee" }, RichesOpcodes },
		{ "slots", { "bg2", "how", "iwd2" }, SlotOpcodes },
		{ "things", { "bg2", "how" }, ThingOpcodes },
		{ "summons", { "bg2", "how" }, SummonOpcodes },
		{ "own icons", { "bg2" }, OwnIcons },
		{ "many summons", { "bg2" }, ManySummons },
	});
	run({
		{ "more numbers", { "bg2", "bg2ee", "iwd2" }, MoreNumberOpcodes },
		{ "blessings", { "bg2", "how", "iwd2", "pst" }, BlessingOpcodes },
		{ "holds", { "bg2", "how", "iwd2" }, HoldOpcodes },
		{ "buttons", { "bg2", "iwd2" }, ButtonOpcodes },
		{ "rates", { "bg1", "bg2", "bg2ee", "iwd2" }, RateOpcodes },
		{ "level drain", { "bg2", "how", "iwd2" }, DrainOpcodes },
	});
	run({
		{ "guards", { "bg2", "iwd2" }, GuardOpcodes },
		{ "weapons", { "bg2" }, WeaponOpcodes },
		{ "overlays", { "bg2", "bg2ee", "how", "iwd2" }, OverlayOpcodes },
		{ "images", { "bg2", "how", "pst" }, ImageOpcodes },
		{ "schools", { "bg2", "iwd2" }, SchoolOpcodes },
		{ "reveals", { "bg2", "pst" }, RevealOpcodes },
	});
	run({
		{ "carried", { "bg2", "how", "iwd2" }, CarriedOpcodes },
		{ "polymorphs", { "bg2", "iwd2" }, PolymorphOpcodes },
		{ "words", { "bg2", "bg2ee", "how", "iwd2" }, WordOpcodes },
		{ "prisons", { "bg2", "iwd2" }, PrisonOpcodes },
		{ "applied", { "bg1", "bg2", "bg2ee" }, AppliedOpcodes },
		{ "types in use", { "bg2", "iwd2" }, TypesInUse },
		{ "replaced", { "bg2", "iwd2" }, ReplaceOpcodes },
	});
	Guarded(file, "opcodes: behind a move", [&] { EffectsBehindMoves(file); });
	run({
		{ "moves", { "bg2", "iwd2" }, MoveOpcodes },
		{ "areas", { "bg2" }, AreaOpcodes },
		{ "locks", { "bg2", "iwd2" }, LockOpcodes },
		{ "pictures", { "bg2", "how", "pst" }, PictureOpcodes },
		{ "sounds", { "bg2", "pst" }, SoundOpcodes },
	});
	run({
		{ "casts", { "bg2", "bg2ee", "iwd2" }, CastOpcodes },
		{ "known spells", { "bg2", "how", "iwd2" }, KnownSpellOpcodes },
		{ "taught creatures", { "bg2", "iwd2" }, TaughtCreatures },
		{ "spell lists", { "bg2" }, SpellListOpcodes },
		{ "monsters", { "bg2", "how" }, MonsterOpcodes },
		{ "familiars", { "bg2", "bg2ee" }, FamiliarOpcodes },
	});
	run({
		{ "last numbers", { "bg2", "bg2ee", "how", "iwd2" }, LastNumberOpcodes },
		{ "skins", { "bg2", "bg2ee", "how", "iwd2" }, SkinOpcodes },
		{ "numbered stats", { "bg2", "bg2ee" }, NumberedStats },
		{ "songs", { "bg2", "iwd2" }, SongOpcodes },
		{ "critical hits", { "bg2" }, CriticalOpcodes },
		{ "usability", { "bg2", "bg2ee" }, UsabilityOpcodes },
	});
	run({ { "conditions", { "bg2", "bg2ee", "iwd2" }, ConditionOpcodes } });
	Guarded(file, "opcodes: hours of a contingency", [&] { ConditionHours(file); });
	run({ { "sequencers", { "bg2", "bg2ee" }, SequencerOpcodes } });
	run({
		{ "projected images", { "bg2", "bg2ee" }, ProjectedImages },
		{ "lost things", { "bg2", "bg2ee" }, LostThings },
		{ "raised and swapped", { "bg2", "bg2ee" }, RaisedAndSwapped },
		{ "spells given back", { "bg2", "how" }, SpellsGivenBack },
	});
	run({
		{ "ending effects", { "bg2", "bg2ee", "how" }, EndingOpcodes },
		{ "repeats and curses", { "bg2", "bg2ee" }, RepeatingOpcodes },
		{ "static charges", { "how", "iwd2", "bg2ee" }, StaticCharges },
		{ "last lists", { "bg2", "bg2ee", "iwd2" }, LastLists },
	});
	run({
		{ "traps", { "bg2", "bg2ee" }, TrapOpcodes },
		{ "map", { "bg2", "iwd2" }, MapOpcodes },
		{ "places", { "bg2", "how", "bg2ee" }, PlaceOpcodes },
		{ "pushes", { "bg2", "bg2ee" }, PushOpcodes },
		{ "game", { "bg2", "how", "bg2ee" }, GameOpcodes },
	});
}

// ---- T625 ----

static void KnownOpcodes(VectorFile& file)
{
	// Seed 7462. Strength 10 to 19 of a warrior and of a mage, the effect with the kind 3 and the timings 9 and 1: "strength class timing step draws number = strength exceptional list" when it is added and in two refreshes
	const std::string strength = "the limit of the strength of a spell (D1021)";
	Guarded(file, "opcodes: " + strength, [&] {
		const OpcodePeople people = OpcodeWorld("how");
		Actor* who = people.who;
		const SavedPerson start(who);
		Section s(file, strength, Section::ALL);
		Seed(7462);
		for (int value = 10; value < 20; ++value) {
			for (const int cls : { 2, 1 }) {
				for (const int timing : { FX_DURATION_INSTANT_PERMANENT_AFTER_BONUSES, FX_DURATION_INSTANT_PERMANENT }) {
					start.Restore();
					Put(who, { { IE_STR, value }, { IE_STREXTRA, 0 }, { IE_CLASS, cls } });
					for (int step = 0; step < 3; ++step) {
						if (step) who->RefreshEffects(); else AddedBy(people.other, who, OpcodeEffect(OpcodeNumber("StrengthModifier"), 0, 3, timing, 0));
						const int draws = Draws();
						s.Line("{} {} {} {} draws {} = {} {} {}", value, cls, timing, step, draws, StatOf(who, IE_STR), StatOf(who, IE_STREXTRA), OpcodeEffects(who->fxqueue));
					}
					Events();
				}
			}
		}
	});
	// Inputs 7463, 60 times: ability 0..5 of abilityOpcodes, which is 10, 2..3 effects and three amounts of -3..5. The first one ends after 5 ticks. "number step amounts = ability list" after each effect that is added ("+") and
	// in refreshes after 0, 4, 5 and 6 ticks
	const std::string bonuses = "bonuses of different size in IWD2 (D1022)";
	Guarded(file, "opcodes: " + bonuses, [&] {
		const OpcodePeople people = OpcodeWorld("iwd2");
		Actor* who = people.who;
		const SavedPerson start(who);
		Section s(file, bonuses, Section::ALL);
		Inputs in { 7463 };
		for (int n = 0; n < 60; ++n) {
			start.Restore();
			const auto& ability = abilityOpcodes[in.pick(0, 5)];
			const int count = in.pick(2, 3);
			std::vector<int> amounts { in.pick(-3, 5), in.pick(-3, 5), in.pick(-3, 5) };
			amounts.resize(count);
			Put(who, { { ability.second, 10 } });
			who->RefreshEffects();
			const auto line = [&](const std::string& step) { s.Line("{} {} {} = {} {}", n, step, Listed(amounts), StatOf(who, ability.second), OpcodeEffects(who->fxqueue)); };
			for (int i = 0; i < count; ++i) {
				AddedBy(people.other, who, OpcodeEffect(OpcodeNumber(ability.first), amounts[i], 0, i ? FX_DURATION_INSTANT_PERMANENT_AFTER_BONUSES : FX_DURATION_ABSOLUTE, i ? 0 : EFFECT_TIME + 5));
				line("+");
			}
			for (const int ticks : { 0, 4, 5, 6 }) {
				core->GetGame()->GameTime = EFFECT_TIME + ticks;
				who->RefreshEffects();
				line(fmt::format("{}", ticks));
			}
			Events();
		}
	});
	// An exceptional strength of 10 with 5 more for good: "step = exceptional list" when it is added and in three refreshes
	const std::string repeated = "permanent changes that repeat (D1029)";
	Guarded(file, "opcodes: " + repeated, [&] {
		const OpcodePeople people = OpcodeWorld("bg2");
		Actor* who = people.who;
		Section s(file, repeated, Section::ALL);
		Put(who, { { IE_STREXTRA, 10 } });
		AddedBy(people.other, who, OpcodeEffect(OpcodeNumber("StrengthBonusModifier"), 5, 0, FX_DURATION_INSTANT_PERMANENT, 0));
		for (int step = 0; step < 4; ++step) {
			if (step) who->RefreshEffects();
			s.Line("{} = {} {}", step, StatOf(who, IE_STREXTRA), OpcodeEffects(who->fxqueue));
		}
	});
	// A percentage of a base to hit of -5 to 5 with the timings 9 and 1: "base percentage timing = base,effects" when it is added
	const std::string percentages = "a percentage of a number below 0 (D1031)";
	Guarded(file, "opcodes: " + percentages, [&] {
		const OpcodePeople people = OpcodeWorld("bg2");
		Actor* who = people.who;
		const SavedPerson start(who);
		Section s(file, percentages, Section::ALL);
		for (int base = -5; base <= 5; ++base) {
			for (const int percentage : { 50, 150 }) {
				for (const int timing : { FX_DURATION_INSTANT_PERMANENT_AFTER_BONUSES, FX_DURATION_INSTANT_PERMANENT }) {
					start.Restore();
					who->ToHit.ResetAll();
					who->ToHit.SetBase(base);
					AddedBy(people.other, who, OpcodeEffect(OpcodeNumber("ToHitModifier"), percentage, MOD_PERCENT, timing, 0));
					s.Line("{} {} {} = {},{}", base, percentage, timing, who->ToHit.GetBase(), who->ToHit.GetFxBonus());
				}
			}
		}
	});
	// The spell SPWI114 with a charisma of 3 more and a mark (Protection:Creature with the parameter 2), on somebody who has a mark (1) of the same spell: "step list" when both are added and in three refreshes
	const std::string charm = "a charm that ends its own spell (D1034)";
	Guarded(file, "opcodes: " + charm, [&] {
		const OpcodePeople people = OpcodeWorld("pst");
		Actor* who = people.who;
		Section s(file, charm, Section::ALL);
		const auto ofSpell = [](int opcode, ieDword first) {
			auto fx = OpcodeEffect(opcode, first, 0, FX_DURATION_INSTANT_PERMANENT_AFTER_BONUSES, 0);
			fx->SourceRef = ResRef("SPWI114");
			fx->SourceType = 2;
			return fx;
		};
		who->fxqueue.AddEffect(ofSpell(MARK, 1));
		AddedBy(people.other, who, ofSpell(OpcodeNumber("CharismaModifier"), 3));
		AddedBy(people.other, who, ofSpell(MARK, 2));
		for (int step = 0; step < 4; ++step) {
			if (step) who->RefreshEffects();
			s.Line("{} {} {}", step, StatOf(who, IE_CHR), OpcodeEffects(who->fxqueue));
		}
	});
	// A bonus of 4 against missiles that needs a free hand, with a sword and a weapon for two hands in the first two slots: "things weapon in use = result bonus"
	const std::string hands = "a weapon for two hands that is not in use (D1039)";
	Guarded(file, "opcodes: " + hands, [&] {
		const OpcodePeople people = OpcodeWorld("bg2");
		Actor* who = people.who;
		const SavedPerson start(who);
		Section s(file, hands, Section::ALL);
		for (const char* things : { "w0:wtwohan w1:wsword", "w0:wsword w1:wtwohan" }) {
			for (const char* used : { "w0", "w1" }) {
				start.Restore();
				WearAndHold(who, things, used);
				who->RefreshEffects();
				auto fx = OpcodeEffect(OpcodeNumber("ACVsDamageTypeModifier"), 4, 2, FX_DURATION_INSTANT_PERMANENT_AFTER_BONUSES, 0);
				fx->IsVariable = 1;
				const std::string result = AddedBy(people.other, who, std::move(fx));
				s.Line("{} {} = {} {}", things, used, result, StatOf(who, IE_ACMISSILEMOD));
				Events();
			}
		}
	});
	// Seed 7503. A blindness of 20 seconds whose second parameter is the dice 1..3 and in the high word the sides 2, 4 and 6: "dice sides step length draws number parameter2" when it is added and in three refreshes
	const std::string blindness = "the length of a blindness in BG2 EE (D1024)";
	Guarded(file, "opcodes: " + blindness, [&] {
		const OpcodePeople people = StateWorld("bg2ee");
		Actor* who = people.who;
		const SavedPerson start(who);
		Section s(file, blindness, Section::ALL);
		Seed(7503);
		for (int dice = 1; dice < 4; ++dice) {
			for (const int sides : { 2, 4, 6 }) {
				start.Restore();
				for (int step = 0; step < 4; ++step) {
					if (step) who->RefreshEffects(); else AddedBy(people.other, who, OpcodeEffect(OpcodeNumber("State:Blind"), 0, ieDword(sides << 16 | dice), FX_DURATION_INSTANT_LIMITED, 20));
					auto iter = who->fxqueue.GetFirstEffect();
					const Effect* fx = who->fxqueue.GetNextEffect(iter);
					if (!fx) Fail(__LINE__);
					const int draws = Draws();
					s.Line("{} {} {} {} draws {} {}", dice, sides, step, int32_t(fx->Duration - EFFECT_TIME), draws, fx->Parameter2);
				}
				Events();
			}
		}
	});
	// Blur and a mark (Protection:Creature) of SPWI216, a refresh, then blur and a mark of SPWI216 or SPWI998: "second spell step list" after each cast ("cast") and refresh
	const std::string blur = "a second blur in PST (D1034)";
	Guarded(file, "opcodes: " + blur, [&] {
		const OpcodePeople people = StateWorld("pst");
		Actor* who = people.who;
		const SavedPerson start(who);
		Section s(file, blur, Section::ALL);
		for (const char* second : { "SPWI216", "SPWI998" }) {
			start.Restore();
			for (const char* spell : { "SPWI216", second }) {
				for (const int opcode : { OpcodeNumber("State:Blur"), int(MARK) }) {
					auto fx = OpcodeEffect(opcode, 0, 0, FX_DURATION_INSTANT_PERMANENT_AFTER_BONUSES, 0);
					fx->SourceRef = ResRef(spell);
					fx->SourceType = 2;
					AddedBy(people.other, who, std::move(fx));
				}
				s.Line("{} cast {}", second, OpcodeEffects(who->fxqueue));
				for (int step = 0; step < 3; ++step) {
					who->RefreshEffects();
					s.Line("{} {} {}", second, step, OpcodeEffects(who->fxqueue));
				}
			}
			Events();
		}
	});
	// Two charms of a member, the older one by a friend. It ends after 7 ticks ("ends"), or the newer one has a delay until 20 ("waits"): "case ticks = allegiance state list", with a clean up behind each refresh
	const std::string charms = "a charm behind one that ends (D1036)";
	Guarded(file, "opcodes: " + charms, [&] {
		const OpcodePeople people = StateWorld("bg2");
		Actor* who = people.who;
		const SavedPerson start(who);
		const int opcode = OpcodeNumber("State:Charmed");
		Section s(file, charms, Section::ALL);
		for (const char* name : { "ends", "waits" }) {
			start.Restore();
			const bool waits = std::string(name) == "waits";
			auto older = OpcodeEffect(opcode, 0, 1000, waits ? FX_DURATION_INSTANT_PERMANENT_AFTER_BONUSES : FX_DURATION_ABSOLUTE, waits ? 0 : EFFECT_TIME + 7);
			older->DiceSides = 1;
			who->fxqueue.AddEffect(std::move(older));
			AddedBy(people.other, who, OpcodeEffect(opcode, 0, 1000, waits ? FX_DURATION_AFTER_EXPIRES : FX_DURATION_INSTANT_PERMANENT_AFTER_BONUSES, waits ? EFFECT_TIME + 20 : 0));
			for (const int ticks : { 0, 7, 8, 20, 21 }) {
				core->GetGame()->GameTime = EFFECT_TIME + ticks;
				who->RefreshEffects();
				s.Line("{} {} = {} {} {}", name, ticks, StatOf(who, IE_EA), StatOf(who, IE_STATE_ID), OpcodeEffects(who->fxqueue));
				who->fxqueue.Cleanup();
			}
			Events();
		}
	});
	// Seed 7522. Invisibility with the kinds 0 and 1, blindness, haste and slowness with the timings 9 and 1: "opcode kind timing step result OpcodeFacts" when it is added, in four refreshes, when its cure is added
	// (Cure:Invisible, Cure:Blind, slowness for haste and haste for slowness, these two with the timing 9), and in the refresh after it
	for (const char* game : { "bg2", "bg2ee", "iwd2", "pst" }) {
		const std::string lasting = fmt::format("states that last for good in {} (D1029, D1035, D1037, D1038)", game);
		Guarded(file, "opcodes: " + lasting, [&] {
			const OpcodePeople people = StateWorld(game);
			Actor* who = people.who;
			Put(who, { { IE_MOVEMENTRATE, 9 }, { IE_NUMBEROFATTACKS, 2 }, { IE_PHYSICALSPEED, 3 }, { IE_MENTALSPEED, 3 } });
			const SavedPerson start(who);
			Section s(file, lasting, Section::ALL);
			Seed(7522);
			const std::vector<std::tuple<const char*, int, const char*>> cases {
				{ "State:Invisible", 0, "Cure:Invisible" }, { "State:Invisible", 1, "Cure:Invisible" }, { "State:Blind", 0, "Cure:Blind" }, { "State:Hasted", 0, "State:Slowed" }, { "State:Slowed", 0, "State:Hasted" },
			};
			for (const auto& one : cases) {
				const int kind = std::get<1>(one);
				const int cure = OpcodeNumber(std::get<2>(one));
				for (const int timing : { FX_DURATION_INSTANT_PERMANENT_AFTER_BONUSES, FX_DURATION_INSTANT_PERMANENT }) {
					start.Restore();
					const int opcode = OpcodeNumber(std::get<0>(one));
					for (int step = 0; step < 7; ++step) {
						std::string result = "-";
						if (step == 0) result = AddedBy(people.other, who, OpcodeEffect(opcode, 0, kind, timing, 0));
						else if (step == 5) result = AddedBy(people.other, who, OpcodeEffect(cure, 0, 0, FX_DURATION_INSTANT_PERMANENT_AFTER_BONUSES, 0));
						else who->RefreshEffects();
						s.Line("{} {} {} {} {} {}", opcode, kind, timing, step, result, OpcodeFacts(start));
					}
				}
			}
		});
	}
	// A sleep of 1, 5 and 20 rounds, one for good and one for good after 2 seconds (or ticks in PST): "timing duration step: list" when it is added and 2 seconds later
	for (const char* game : { "bg2", "pst" }) {
		const std::string sleeps = fmt::format("standing up after a sleep in {} (D1040)", game);
		Guarded(file, "opcodes: " + sleeps, [&] {
			const OpcodePeople people = StateWorld(game);
			Actor* who = people.who;
			const SavedPerson start(who);
			Section s(file, sleeps, Section::ALL);
			const std::vector<std::pair<int, int>> cases {
				{ FX_DURATION_INSTANT_LIMITED, 6 }, { FX_DURATION_INSTANT_LIMITED, 30 }, { FX_DURATION_INSTANT_LIMITED, 120 }, { FX_DURATION_INSTANT_PERMANENT, 0 }, { FX_DURATION_DELAY_PERMANENT, 2 },
			};
			for (const auto& one : cases) {
				start.Restore();
				AddedBy(people.other, who, OpcodeEffect(OpcodeNumber("State:Helpless"), 0, 0, one.first, one.second));
				s.Line("{} {} added: {}", one.first, one.second, OpcodeEffects(who->fxqueue));
				core->GetGame()->GameTime = EFFECT_TIME + 30;
				who->RefreshEffects();
				s.Line("{} {} 30: {}", one.first, one.second, OpcodeEffects(who->fxqueue));
				Events();
			}
		});
	}
	// Hit points of -5, 0 and 5 of 60, 4 more, 70 or 150 percent with the timings 9 and 1: "hit points kind timing result = hit points, most" when it is added
	const std::string most = "the most hit points of somebody below 0 (D1155)";
	Guarded(file, "opcodes: " + most, [&] {
		Map* map = OpcodeWorld("bg2").who->GetCurrentArea();
		Section s(file, most, Section::ALL);
		for (const int points : { -5, 0, 5 }) {
			for (int kind = 0; kind < 6; ++kind) {
				for (const int timing : { FX_DURATION_INSTANT_PERMANENT_AFTER_BONUSES, FX_DURATION_INSTANT_PERMANENT }) {
					Actor* who = AddCreature(map, "protagon", Point(700, 900));
					Put(who, { { IE_HITPOINTS, points }, { IE_MAXHITPOINTS, 60 } });
					const std::string result = AddedBy(nullptr, who, OpcodeEffect(OpcodeNumber("MaximumHPModifier"), std::vector<int> { 4, 70, 150 }[kind % 3], kind, timing, 0));
					s.Line("{} {} {} {} = {} {}", points, kind, timing, result, StatOf(who, IE_HITPOINTS), StatOf(who, IE_MAXHITPOINTS));
					map->RemoveActor(who);
					Events();
				}
			}
		}
	});
	// Poison, disease and regeneration of 10 percent of 60 hit points with 15 to 60 ticks left when it is added at 1005 (a tick where both work), then without an end (0): "opcode left step = hit points list" when it is added and in 4 refreshes, each 15 ticks later
	const std::string last = "poison and disease in the last second (D1020)";
	Guarded(file, "opcodes: " + last, [&] {
		const OpcodePeople people = HarmWorld("bg2");
		Map* map = people.who->GetCurrentArea();
		Section s(file, last, Section::ALL);
		for (const char* name : { "State:Poisoned", "State:Diseased", "State:Regenerating" }) {
			for (const int left : { 15, 16, 29, 30, 44, 45, 59, 60, 0 }) {
				Actor* who = NewTarget(map, 7582, {});
				core->GetGame()->GameTime = EFFECT_TIME + 5;
				AddedBy(people.other, who, OpcodeEffect(OpcodeNumber(name), 10, 1, left ? FX_DURATION_ABSOLUTE : FX_DURATION_INSTANT_PERMANENT_AFTER_BONUSES, left ? EFFECT_TIME + 5 + left : 0));
				for (int step = 0; step < 5; ++step) {
					if (step) {
						core->GetGame()->GameTime = EFFECT_TIME + 5 + 15 * step;
						who->RefreshEffects();
					}
					s.Line("{} {} {} = {} {}", OpcodeNumber(name), left, step, StatOf(who, IE_HITPOINTS), OpcodeEffects(who->fxqueue));
					who->fxqueue.Cleanup();
				}
				Gone(map, who);
			}
		}
	});
	// Two diseases or poisons of 2 points per second, alone (0) or with a third one of 1 point in front (1): "opcode third step = hit points" when all are added at 1005 and in 20 refreshes, each 15 ticks later
	const std::string equal = "two equal diseases and poisons (D1025, D1026)";
	Guarded(file, "opcodes: " + equal, [&] {
		const OpcodePeople people = HarmWorld("bg2");
		Map* map = people.who->GetCurrentArea();
		Section s(file, equal, Section::ALL);
		for (const char* name : { "State:Diseased", "State:Poisoned" }) {
			for (int third = 0; third < 2; ++third) {
				Actor* who = NewTarget(map, 7592, { { IE_HITPOINTS, 200 }, { IE_MAXHITPOINTS, 200 } });
				core->GetGame()->GameTime = EFFECT_TIME + 5;
				for (int i = 1 - third; i < 3; ++i) AddedBy(people.other, who, OpcodeEffect(OpcodeNumber(name), i ? 2 : 1, 2, FX_DURATION_INSTANT_PERMANENT_AFTER_BONUSES, 0));
				for (int step = 0; step < 21; ++step) {
					if (step) {
						core->GetGame()->GameTime = EFFECT_TIME + 5 + 15 * step;
						who->RefreshEffects();
					}
					s.Line("{} {} {} = {}", OpcodeNumber(name), third, step, StatOf(who, IE_HITPOINTS));
				}
				Gone(map, who);
			}
		}
	});
	// A disease of the kinds 10 and 13 with the amounts 0 and 3 on the fighter: "kind amount step OpcodeFacts" when it is added and in two refreshes. Then all other kinds of a disease (0 to 15) and of a regeneration (0 to 5) with the icon 20 and the amount 2 at
	// 1000, 1001 and 1002, where nothing happens: "icon opcode kind step icons spell state of a disease"
	const std::string fighter = "what a disease takes from a fighter in IWD2 (D1027, D1028)";
	Guarded(file, "opcodes: " + fighter, [&] {
		const OpcodePeople people = HarmWorld("iwd2");
		Actor* who = people.who;
		Put(who, { { IE_MOVEMENTRATE, 9 } });
		const SavedPerson start(who);
		Section s(file, fighter, Section::ALL);
		Seed(7593);
		const int disease = OpcodeNumber("State:Diseased");
		for (const int kind : { 10, 13 }) {
			for (const int amount : { 0, 3 }) {
				start.Restore();
				for (int step = 0; step < 3; ++step) {
					if (step) who->RefreshEffects(); else AddedBy(people.other, who, OpcodeEffect(disease, amount, kind, FX_DURATION_INSTANT_PERMANENT_AFTER_BONUSES, 0));
					s.Line("{} {} {} {}", kind, amount, step, OpcodeFacts(start));
				}
			}
		}
		for (const int opcode : { disease, OpcodeNumber("State:Regenerating") }) {
			for (int kind = 0; kind < (opcode == disease ? 16 : 6); ++kind) {
				if (kind == 10 || kind == 13) continue;
				start.Restore();
				auto fx = OpcodeEffect(opcode, 2, kind, FX_DURATION_INSTANT_LIMITED, 30);
				fx->IsVariable = 20;
				AddedBy(people.other, who, std::move(fx));
				for (int step = 0; step < 3; ++step) {
					core->GetGame()->GameTime = EFFECT_TIME + step;
					if (step) who->RefreshEffects();
					s.Line("icon {} {} {} {} {}", opcode, kind, step, IconsOf(who->PCStats->States), int(who->HasSpellState(SS_DISEASED)));
				}
				Events();
			}
		}
	});
	// A poison of the kind 8 with the amount 2 and the timing 1 on the fighter, whose constitution is 14: "step = constitution list" when it is added and in three refreshes
	const std::string blade = "a blade with poison that lasts for good (D1029)";
	Guarded(file, "opcodes: " + blade, [&] {
		const OpcodePeople people = HarmWorld("iwd2");
		Actor* who = people.who;
		Section s(file, blade, Section::ALL);
		AddedBy(people.other, who, OpcodeEffect(OpcodeNumber("State:Poisoned"), 2, 8, FX_DURATION_INSTANT_PERMANENT, 0));
		for (int step = 0; step < 4; ++step) {
			if (step) who->RefreshEffects();
			s.Line("{} = {} {}", step, StatOf(who, IE_CON), OpcodeEffects(who->fxqueue));
		}
	});
	// Inputs 7612, seed 7612, 200 times: level of the caster 1..20 and of the mage with the magic weapon 1..20, the high word 2 and the kind 1: "number caster mage draws number = whether the weapon is gone"
	const std::string weapon = "the dispel of a magic weapon (D1023)";
	Guarded(file, "opcodes: " + weapon, [&] {
		const OpcodePeople people = HarmWorld("bg2");
		Actor* who = people.other;
		const SavedPerson start(who);
		Section s(file, weapon, Section::ALL);
		Seed(7612);
		Inputs in { 7612 };
		for (int n = 0; n < 200; ++n) {
			start.Restore();
			const int caster = in.pick(1, 20);
			const int level = in.pick(1, 20);
			Put(who, { { IE_LEVEL, level } });
			WearAndHold(who, "m0:wsword", "m0");
			auto fx = OpcodeEffect(OpcodeNumber("DispelEffects"), 0, 2 << 16 | 1, FX_DURATION_INSTANT_PERMANENT, 0);
			fx->CasterLevel = caster;
			Draws();
			AddedBy(people.who, who, std::move(fx));
			const int draws = Draws();
			s.Line("{} {} {} draws {} = {}", n, caster, level, draws, int(who->inventory.IsSlotEmpty(Inventory::GetMagicSlot())));
			Events();
		}
	});
	// Somebody frozen with the hit points -5, 0 and 5 thaws: "hit points result = hit points state" when the cure is added
	const std::string thaw = "the thaw of somebody with hit points below 0 (D1156)";
	Guarded(file, "opcodes: " + thaw, [&] {
		const OpcodePeople people = HarmWorld("bg2");
		Map* map = people.who->GetCurrentArea();
		Section s(file, thaw, Section::ALL);
		for (const int points : { -5, 0, 5 }) {
			Actor* who = NewTarget(map, 7543, { { IE_HITPOINTS, points }, { IE_STATE_ID, STATE_FROZEN } });
			const std::string result = AddedBy(people.other, who, OpcodeEffect(OpcodeNumber("Cure:Defrost"), 0, 0, FX_DURATION_INSTANT_PERMANENT, 0));
			s.Line("{} {} = {} {}", points, result, StatOf(who, IE_HITPOINTS), StatOf(who, IE_STATE_ID));
			Gone(map, who);
		}
	});
	// The kind 3 with -1 to -25 at a reputation of 10 to 200 of the party: "reputation amount = reputation" after it
	const std::string reputations = "more reputation lost than there is (D1043)";
	Guarded(file, "opcodes: " + reputations, [&] {
		const OpcodePeople people = HarmWorld("bg2ee");
		Section s(file, reputations, Section::ALL);
		for (int reputation = 10; reputation <= 200; reputation += 10) {
			for (int amount = -25; amount < 0; ++amount) {
				core->GetGame()->Reputation = reputation;
				Put(people.who, { { IE_REPUTATION, reputation } });
				AddedBy(people.other, people.who, OpcodeEffect(OpcodeNumber("ReputationModifier"), amount, 3, FX_DURATION_INSTANT_PERMANENT, 0));
				s.Line("{} {} = {}", reputation, amount, core->GetGame()->Reputation);
				Events();
			}
		}
	});
	// The second parameter 0x200 with the levels 0 to 10 (for priests from 1 on, as 0 asks for a level far outside of the book, which is not defined) and slots of 9 to 1 in the levels 1 to 9: "opcode level = SlotsMore, slots with the bonus in the tenth level", which has 2
	const std::string slots = "doubled slots of one level (D1032, D1033)";
	Guarded(file, "opcodes: " + slots, [&] {
		const OpcodePeople people = HarmWorld("how");
		Map* map = people.who->GetCurrentArea();
		Section s(file, slots, Section::ALL);
		for (int which = 0; which < 2; ++which) {
			for (int level = which ? 0 : 1; level <= 10; ++level) {
				Actor* who = NewTarget(map, 7662, {});
				GiveSlots(who, { 9, 8, 7, 6, 5, 4, 3, 2, 1 });
				for (int kind = 0; kind < 2; ++kind) who->spellbook.SetMemorizableSpellsCount(2, kind, 9, false);
				AddedBy(people.other, who, OpcodeEffect(OpcodeNumber(slotOpcodes[which]), level, 0x200, FX_DURATION_INSTANT_PERMANENT_AFTER_BONUSES, 0));
				s.Line("{} {} ={}, {} {}", which, level, SlotsMore(who), who->spellbook.GetMemorizableSpellsCount(0, 9, true), who->spellbook.GetMemorizableSpellsCount(1, 9, true));
				Gone(map, who);
			}
		}
	});
	// Seed 7613, 40 times: a dispelling of the level 10 that begins after a second, with a magic weapon in use and four marks of the same level: "number draws number = marks that are left" when the second is over
	const std::string twice = "a dispelling with a delay that takes a magic weapon (D1158)";
	Guarded(file, "opcodes: " + twice, [&] {
		const OpcodePeople people = HarmWorld("bg2");
		Actor* who = people.who;
		const SavedPerson start(who);
		Section s(file, twice, Section::ALL);
		Seed(7613);
		for (int n = 0; n < 40; ++n) {
			start.Restore();
			WearAndHold(who, "m0:wsword", "m0");
			for (int i = 0; i < 4; ++i) {
				auto mark = OpcodeEffect(MARK, i, 0, FX_DURATION_INSTANT_PERMANENT_AFTER_BONUSES, 0);
				mark->CasterLevel = 10;
				mark->Resistance = FX_CAN_DISPEL;
				who->fxqueue.AddEffect(std::move(mark));
			}
			auto fx = OpcodeEffect(OpcodeNumber("DispelEffects"), 0, 3 << 16 | 1, FX_DURATION_DELAY_PERMANENT, 1);
			fx->CasterLevel = 10;
			AddedBy(people.other, who, std::move(fx));
			Draws();
			core->GetGame()->GameTime = EFFECT_TIME + core->Time.defaultTicksPerSec;
			who->RefreshEffects();
			const int draws = Draws();
			std::vector<int> left;
			const EffectQueue& queue = who->fxqueue;
			auto iter = queue.GetFirstEffect();
			while (const Effect* one = queue.GetNextEffect(iter)) {
				if (one->Opcode == MARK && one->TimingMode != FX_DURATION_JUST_EXPIRED) left.push_back(int(one->Parameter1));
			}
			s.Line("{} draws {} = {}", n, draws, Listed(left));
			Events();
		}
	});
	// The glow of a weapon with the colors 0, 5, 31 and 78 of the palette of PST on somebody new: "color ColorMore" in a refresh. The palette has a name of its own, as StartEngine puts another one in the place of MPALETTE, which has only 12 colors in a row
	const std::string glows = "the glow of a weapon (D1159)";
	Guarded(file, "opcodes: " + glows, [&] {
		std::string settings = ReadAll(RepoPath("gemrb/unhardcoded/bg2/gemrb.ini"));
		const std::string line = "Palette32 = MPALETTE";
		const size_t place = settings.find(line);
		if (place == std::string::npos) Fail(__LINE__);
		settings.replace(place, line.size(), "Palette32 = GLOWPAL");
		Map* map = OpcodeWorld("bg2", { { "gemrb.ini", settings }, { "glowpal.bmp", ReadAll(RepoPath("gemrb/unhardcoded/pst/MPALETTE.bmp")) } }).who->GetCurrentArea();
		const Item* sword = gamedata->GetItem(ResRef("WSWORD"));
		if (!sword) Fail(__LINE__);
		Section s(file, glows, Section::ALL);
		for (const int color : { 0, 5, 31, 78 }) {
			Actor* who = NewTarget(map, 7691, {});
			who->fxqueue.AddEffect(sword->BuildGlowEffect(color));
			who->RefreshEffects();
			s.Line("{}{}", color, ColorMore(who));
			Gone(map, who);
		}
	});
	// Two swords of one name, one of them in the backpack. The other one is in use and removed after a second ("worn"), or it is a magic one for a second ("magic"): "case ticks = slots with a sword, slot in use" in refreshes after 0, 14, 15 and 16 ticks
	const std::string removal = "a removal that takes more than one thing (D1161)";
	Guarded(file, "opcodes: " + removal, [&] {
		const OpcodePeople people = HarmWorld("bg2");
		Map* map = people.who->GetCurrentArea();
		Section s(file, removal, Section::ALL);
		for (const bool isWorn : { true, false }) {
			Actor* who = NewTarget(map, 7692, {});
			WearAndHold(who, isWorn ? "w0:wsword b0:wsword" : "b0:wsword", isWorn ? "w0" : "-");
			auto fx = OpcodeEffect(OpcodeNumber(isWorn ? "Item:Remove" : "Item:CreateMagic"), 0, 0, isWorn ? FX_DURATION_DELAY_PERMANENT : FX_DURATION_INSTANT_LIMITED, 1);
			fx->Resource = ResRef("WSWORD");
			AddedBy(people.other, who, std::move(fx));
			for (const int ticks : { 0, 14, 15, 16 }) {
				core->GetGame()->GameTime = EFFECT_TIME + ticks;
				who->RefreshEffects();
				std::vector<int> swords;
				for (int i = 0; i < who->inventory.GetSlotCount(); ++i) {
					const CREItem* item = who->inventory.GetSlotItem(i);
					if (item && item->ItemResRef == "WSWORD") swords.push_back(i);
				}
				s.Line("{} {} = {} {}", isWorn ? "worn" : "magic", ticks, Listed(swords), who->inventory.GetEquipped());
			}
			Gone(map, who);
		}
	});
	// Somebody with the skills 200. A confusion, an aid of 2 with 5 hit points, a bless of 2 and a drain of 2 levels, with the timings 1 and 4 (after a second): "name timing step OpcodeFacts StateMore" when it is added, in refreshes after 0, 15, 16 and 30 ticks, and in
	// one behind the end of the effects with this opcode ("end")
	const std::string lasting = "a confusion, an aid, a bless and a level drain for good (D1045, D1055)";
	Guarded(file, "opcodes: " + lasting, [&] {
		const OpcodePeople people = LaterWorld("bg2");
		Actor* who = people.who;
		for (const int skill : drainedSkills) Put(who, { { skill, 200 } });
		const SavedPerson start(who);
		const std::vector<std::tuple<const char*, int, int>> cases { { "State:Confused", 0, 0 }, { "AidNonCumulative", 2, 5 }, { "BlessNonCumulative", 2, 0 }, { "LevelDrainModifier", 2, 0 } };
		Section s(file, lasting, Section::ALL);
		Seed(7707);
		for (const auto& one : cases) {
			for (const int timing : { FX_DURATION_INSTANT_PERMANENT, FX_DURATION_DELAY_PERMANENT }) {
				start.Restore();
				Prepared(who);
				Events();
				const int opcode = OpcodeNumber(std::get<0>(one));
				AddedBy(people.other, who, OpcodeEffect(opcode, std::get<1>(one), std::get<2>(one), timing, timing == FX_DURATION_DELAY_PERMANENT ? 1 : 0));
				const auto line = [&](const std::string& step) { s.Line("{} {} {} {}{}", opcode, timing, step, OpcodeFacts(start), StateMore(who)); };
				line("added");
				for (const int ticks : { 0, 15, 16, 30 }) {
					core->GetGame()->GameTime = EFFECT_TIME + ticks;
					who->RefreshEffects();
					line(fmt::format("{}", ticks));
				}
				EffectRef ref { std::get<0>(one), -1 };
				who->fxqueue.RemoveAllEffects(ref);
				who->RefreshEffects();
				line("end");
			}
		}
	});
	// The kinds 2 (mages) and 3 (clerics) on somebody with 3 levels of a mage, a cleric and a fighter: "kind level stat = value" and events
	const std::string casting = "disabled casting of mages and clerics in IWD2 (D1050)";
	Guarded(file, "opcodes: " + casting, [&] {
		const OpcodePeople people = LaterWorld("iwd2");
		Actor* who = people.who;
		const SavedPerson start(who);
		Section s(file, casting, Section::ALL);
		for (const int kind : { 2, 3 }) {
			for (const int level : { IE_LEVELMAGE, IE_LEVELCLERIC, IE_LEVELFIGHTER }) {
				start.Restore();
				Put(who, { { level, 3 } });
				Events();
				AddedBy(people.other, who, OpcodeEffect(OpcodeNumber("DisableCasting"), 0, kind, FX_DURATION_INSTANT_PERMANENT_AFTER_BONUSES, 0));
				s.Line("{} {} = {}{}", kind, level, StatOf(who, IE_CASTING), Events());
			}
		}
	});
	// 1 to 5 levels: "levels step = number to hit, its parts" when the drain is added and in a refresh
	for (const char* game : { "bg2", "iwd2" }) {
		const std::string hitting = fmt::format("hitting after a level drain in {} (D1056)", game);
		Guarded(file, "opcodes: " + hitting, [&] {
			const OpcodePeople people = LaterWorld(game);
			Actor* who = people.who;
			for (const int skill : drainedSkills) Put(who, { { skill, 200 } });
			const SavedPerson start(who);
			Section s(file, hitting, Section::ALL);
			for (int levels = 1; levels < 6; ++levels) {
				start.Restore();
				for (int step = 0; step < 2; ++step) {
					if (step) who->RefreshEffects(); else AddedBy(people.other, who, OpcodeEffect(OpcodeNumber("LevelDrainModifier"), levels, 0, FX_DURATION_INSTANT_PERMANENT_AFTER_BONUSES, 0));
					s.Line("{} {} = {} {}", levels, step, StatOf(who, IE_TOHIT), Listed(HitParts(who->ToHit)));
				}
				Events();
			}
		});
	}
	// 1 to 3 levels with all six skills at 0, 10 and 50: "levels skill step = the skills" when the drain is added and in a refresh. Then with the most hit points 0 and 1 and the hit points 1: "levels most step = most hit points, hit points"
	const std::string skills = "skills below 0 after a level drain (D1066)";
	Guarded(file, "opcodes: " + skills, [&] {
		const OpcodePeople people = LaterWorld("bg2");
		Actor* who = people.who;
		Put(who, { { IE_CON, 11 } });
		who->RefreshEffects();
		const SavedPerson start(who);
		Section s(file, skills, Section::ALL);
		const auto drain = [&](int levels) { AddedBy(people.other, who, OpcodeEffect(OpcodeNumber("LevelDrainModifier"), levels, 0, FX_DURATION_INSTANT_PERMANENT_AFTER_BONUSES, 0)); };
		for (int levels = 1; levels < 4; ++levels) {
			for (const int value : { 0, 10, 50 }) {
				start.Restore();
				for (const int skill : drainedSkills) Put(who, { { skill, value } });
				for (int step = 0; step < 2; ++step) {
					if (step) who->RefreshEffects(); else drain(levels);
					std::string text;
					for (const int skill : drainedSkills) text += " " + StatOf(who, skill);
					s.Line("{} {} {} ={}", levels, value, step, text);
				}
				Events();
			}
			for (const int most : { 0, 1 }) {
				start.Restore();
				for (const int skill : drainedSkills) Put(who, { { skill, 200 } });
				Put(who, { { IE_HITPOINTS, 1 }, { IE_MAXHITPOINTS, most } });
				for (int step = 0; step < 2; ++step) {
					if (step) who->RefreshEffects(); else drain(levels);
					s.Line("{} most {} {} = {} {}", levels, most, step, StatOf(who, IE_MAXHITPOINTS), StatOf(who, IE_HITPOINTS));
				}
				Events();
			}
		}
	});
	// "button = the stat" when it is added and in a refresh. From 32 on C++ shifts by more than the number has bits.
	const std::string buttons = "a button from 16 on (D1163)";
	Guarded(file, "opcodes: " + buttons, [&] {
		const OpcodePeople people = LaterWorld("bg2");
		Actor* who = people.who;
		const SavedPerson start(who);
		Section s(file, buttons, Section::ALL);
		for (int button = 16; button < 32; ++button) {
			start.Restore();
			AddedBy(people.other, who, OpcodeEffect(OpcodeNumber("DisableButton"), 0, button, FX_DURATION_INSTANT_PERMANENT_AFTER_BONUSES, 0));
			const std::string added = StatOf(who, IE_DISABLEDBUTTON);
			who->RefreshEffects();
			s.Line("{} = {} {}", button, added, StatOf(who, IE_DISABLEDBUTTON));
			Events();
		}
	});
	// Movement 9 with 5, 9, 10 and 20 less: "amount = the stat, icons" when it is added and in a refresh
	const std::string rates = "a movement below 0 (D1167)";
	Guarded(file, "opcodes: " + rates, [&] {
		const OpcodePeople people = LaterWorld("bg2");
		Actor* who = people.who;
		Put(who, { { IE_MOVEMENTRATE, 9 } });
		const SavedPerson start(who);
		Section s(file, rates, Section::ALL);
		for (const int amount : { -5, -9, -10, -20 }) {
			start.Restore();
			AddedBy(people.other, who, OpcodeEffect(OpcodeNumber("MovementRateModifier"), amount, 0, FX_DURATION_INSTANT_PERMANENT_AFTER_BONUSES, 0));
			for (int step = 0; step < 2; ++step) {
				if (step) who->RefreshEffects();
				s.Line("{} {} = {} {}", amount, step, StatOf(who, IE_MOVEMENTRATE), IconsOf(who->PCStats->States));
			}
			Events();
		}
	});
	// Effects with the parameters 3 and 1 and the resource SPWI101, one after the other: "case step = stat of the bounces, of the minor globe, answers" when they are added and in refreshes after 0 and 3 ticks. The answers (bounced, hit, resisted) are those to
	// five spells, each with only one of: the projectile 1, the school 1, the type 1, the name SPWI101 and the level 1. The level 1 is not the 3 of the protection.
	const std::string bounces = "bounces beside each other (D1049)";
	Guarded(file, "opcodes: " + bounces, [&] {
		const OpcodePeople people = LaterWorld("bg2");
		Actor* who = people.who;
		const SavedPerson start(who);
		const std::vector<std::vector<const char*>> cases {
			{ "Bounce:Projectile", "Bounce:School" }, { "Bounce:School", "Bounce:Projectile" }, { "Bounce:Spell", "Bounce:SecondaryType", "Bounce:SpellLevelDec" },
			{ "Protection:SpellLevel", "Overlay:MinorGlobe" }, { "Overlay:MinorGlobe", "Protection:SpellLevel" },
		};
		Section s(file, bounces, Section::ALL);
		for (size_t n = 0; n < cases.size(); ++n) {
			start.Restore();
			const auto line = [&](const std::string& step) {
				std::string answers;
				for (int i = 0; i < 5; ++i) answers += SpellAnswer(people.other, who, i == 0, i == 4, i == 1, i == 2, i == 3 ? "SPWI101" : "").substr(0, 1);
				s.Line("{} {} = {} {} {}", n, step, StatOf(who, IE_BOUNCE), StatOf(who, IE_MINORGLOBE), answers);
			};
			for (const char* name : cases[n]) {
				auto fx = OpcodeEffect(OpcodeNumber(name), 3, 1, FX_DURATION_INSTANT_PERMANENT_AFTER_BONUSES, 0);
				fx->Resource = ResRef("SPWI101");
				AddedBy(people.other, who, std::move(fx));
			}
			line("added");
			for (const int ticks : { 0, 3 }) {
				core->GetGame()->GameTime = EFFECT_TIME + ticks;
				who->RefreshEffects();
				line(std::to_string(ticks));
			}
			Events();
		}
	});
	// "kind flags step = ProtectedFrom" with four sets of flags, when it is added and in refreshes after 0, 3 and 7 ticks
	const std::string weapons = "protection from weapons with chosen flags (D1047, D1057)";
	Guarded(file, "opcodes: " + weapons, [&] {
		const OpcodePeople people = LaterWorld("bg2");
		Actor* who = people.who;
		const SavedPerson start(who);
		Section s(file, weapons, Section::ALL);
		for (const int kind : { 12, 13 }) {
			for (const ieDword flags : { IE_INV_ITEM_MAGICAL, IE_INV_ITEM_SILVER, IE_INV_ITEM_MAGICAL | IE_INV_ITEM_SILVER, IE_INV_ITEM_TWOHANDED }) {
				start.Restore();
				AddedBy(people.other, who, OpcodeEffect(OpcodeNumber("Protection:Weapons"), flags, kind, FX_DURATION_INSTANT_PERMANENT_AFTER_BONUSES, 0));
				s.Line("{} {} added = {}", kind, flags, ProtectedFrom(who));
				for (const int ticks : { 0, 3, 7 }) {
					core->GetGame()->GameTime = EFFECT_TIME + ticks;
					who->RefreshEffects();
					s.Line("{} {} {} = {}", kind, flags, ticks, ProtectedFrom(who));
				}
				Events();
			}
		}
	});
	// Each protection that counts, alone (0) and behind Protection:School (1): "name beside step = the stat" when it is added and in a refresh
	const std::string counting = "a counting protection in the stat (D1164)";
	Guarded(file, "opcodes: " + counting, [&] {
		const OpcodePeople people = LaterWorld("bg2");
		Actor* who = people.who;
		const SavedPerson start(who);
		Section s(file, counting, Section::ALL);
		for (const char* name : { "Protection:SpellLevelDec", "Protection:SchoolDec", "Protection:SecondaryTypeDec", "Protection:SpellDec" }) {
			if (OpcodeNumber(name) < 0) continue;
			for (int beside = 0; beside < 2; ++beside) {
				start.Restore();
				if (beside) AddedBy(people.other, who, OpcodeEffect(OpcodeNumber("Protection:School"), 0, 1, FX_DURATION_INSTANT_PERMANENT_AFTER_BONUSES, 0));
				auto fx = OpcodeEffect(OpcodeNumber(name), 3, 1, FX_DURATION_INSTANT_PERMANENT_AFTER_BONUSES, 0);
				fx->Resource = ResRef("SPWI101");
				AddedBy(people.other, who, std::move(fx));
				for (int step = 0; step < 2; ++step) {
					if (step) who->RefreshEffects();
					s.Line("{} {} {} = {}", name, beside, step, StatOf(who, IE_IMMUNITY));
				}
				Events();
			}
		}
	});
	// A sanctuary with the second parameter 1 to 3 behind (0) or before (1) a Protection:School, whose overlay is the spell trap, then the cure: "second order step = the stat PicturesMore" when they are added, in refreshes after 0 and 3 ticks, when it is cured and in
	// refreshes after 7 and 8 ticks
	const std::string beside = "a sanctuary beside other overlays (D1064, D1169)";
	Guarded(file, "opcodes: " + beside, [&] {
		const OpcodePeople people = LaterWorld("bg2", true);
		Map* map = people.who->GetCurrentArea();
		Section s(file, beside, Section::ALL);
		for (int second = 1; second < 4; ++second) {
			for (int order = 0; order < 2; ++order) {
				Actor* who = NewTarget(map, 7718, {});
				who->RefreshEffects();
				Events();
				const auto add = [&](const char* name) { AddedBy(people.other, who, OpcodeEffect(OpcodeNumber(name), 0, second, FX_DURATION_INSTANT_PERMANENT_AFTER_BONUSES, 0)); };
				const auto line = [&](const std::string& step) { s.Line("{} {} {} = {}{}", second, order, step, StatOf(who, IE_SANCTUARY), PicturesMore(who)); };
				const auto refresh = [&](int ticks) {
					core->GetGame()->GameTime = EFFECT_TIME + ticks;
					who->RefreshEffects();
					line(std::to_string(ticks));
				};
				add(order ? "Overlay:Sanctuary" : "Protection:School");
				add(order ? "Protection:School" : "Overlay:Sanctuary");
				line("added");
				refresh(0);
				refresh(3);
				add("Cure:Sanctuary");
				line("cured");
				refresh(7);
				refresh(8);
				Gone(map, who);
			}
		}
	});
	// Dice 1d4, 1d6, 2d4 and 3d6 with 0 to 3 more skins, each with the seed 7717 + number: "dice sides more step draws number = skins, sound" when it is added and in refreshes after 0, 3, 7 and 60 ticks
	const std::string skins = "the dice of a stone skin in BG2 EE (D1048)";
	Guarded(file, "opcodes: " + skins, [&] {
		const OpcodePeople people = LaterWorld("bg2ee");
		Actor* who = people.who;
		const SavedPerson start(who);
		Section s(file, skins, Section::ALL);
		int n = 0;
		for (const auto& dice : std::vector<std::pair<int, int>> { { 1, 4 }, { 1, 6 }, { 2, 4 }, { 3, 6 } }) {
			for (int more = 0; more < 4; ++more) {
				start.Restore();
				Events();
				Seed(7717 + n++);
				const auto line = [&](const std::string& step) {
					const int draws = Draws();
					s.Line("{} {} {} {} draws {} = {}{}", dice.first, dice.second, more, step, draws, StatOf(who, IE_STONESKINS), Events());
				};
				auto fx = OpcodeEffect(OpcodeNumber("StoneSkinModifier"), more, 1, FX_DURATION_INSTANT_PERMANENT_AFTER_BONUSES, 0);
				fx->DiceThrown = dice.first;
				fx->DiceSides = dice.second;
				AddedBy(people.other, who, std::move(fx));
				line("added");
				for (const int ticks : { 0, 3, 7, 60 }) {
					core->GetGame()->GameTime = EFFECT_TIME + ticks;
					who->RefreshEffects();
					line(std::to_string(ticks));
				}
			}
		}
	});
	// Each overlay with the second parameter 1 and the picture OWNEE, which begins after a second and lasts for one: "name step PicturesMore" in refreshes after 0, 15, 29, 30 and 45 ticks
	const std::string own = "the picture of an overlay in BG2 EE stays (D1168)";
	Guarded(file, "opcodes: " + own, [&] {
		const OpcodePeople people = LaterWorld("bg2ee", true);
		Map* map = people.who->GetCurrentArea();
		Section s(file, own, Section::ALL);
		for (const char* name : { "Overlay:Sanctuary", "Overlay:Entangle", "Overlay:MinorGlobe", "Overlay:ShieldGlobe", "Overlay:Web", "Overlay:Grease" }) {
			Actor* who = NewTarget(map, 7719, {});
			who->RefreshEffects();
			auto fx = OpcodeEffect(OpcodeNumber(name), 0, 1, FX_DURATION_DELAY_LIMITED, 1);
			fx->Resource = ResRef("OWNEE");
			AddedBy(people.other, who, std::move(fx));
			for (const int ticks : { 0, 15, 29, 30, 45 }) {
				core->GetGame()->GameTime = EFFECT_TIME + ticks;
				who->RefreshEffects();
				s.Line("{} {}{}", name, ticks, PicturesMore(who));
			}
			Gone(map, who);
		}
	});
	// An Item:CreateInventory with the names WQUEST, none and WDART for a second, 20 times with the seed 7727 + number: "number ticks draws number = things" when it is added and in refreshes after 14, 15 and 16 ticks
	const std::string names = "one of two names (D1052)";
	Guarded(file, "opcodes: " + names, [&] {
		const OpcodePeople people = LaterWorld("bg2");
		Map* map = people.who->GetCurrentArea();
		Section s(file, names, Section::ALL);
		for (int n = 0; n < 20; ++n) {
			Actor* who = NewTarget(map, 7727 + n, {});
			Wear(who, "b0:wring b1:wpotion*2");
			Seed(7727 + n);
			const auto line = [&](const std::string& step) {
				const int draws = Draws();
				s.Line("{} {} draws {} = {}", n, step, draws, InventoryLine(who->inventory));
			};
			auto fx = OpcodeEffect(OpcodeNumber("Item:CreateInventory"), 1, 0, FX_DURATION_INSTANT_LIMITED, 1);
			fx->Resource = ResRef("WQUEST");
			fx->Resource3 = ResRef("WDART");
			AddedBy(people.other, who, std::move(fx));
			line("added");
			for (const int ticks : { 14, 15, 16 }) {
				core->GetGame()->GameTime = EFFECT_TIME + ticks;
				who->RefreshEffects();
				line(std::to_string(ticks));
			}
			Gone(map, who);
		}
	});
	// Of a member, for good after a second: what is cursed (two worn things and one in the backpack), and a sword in use with another one in the backpack: "case ticks = things", events, when it is added and in refreshes after 14, 15 and 16 ticks
	const std::string losses = "a removal with a delay that takes two worn things (D1059)";
	Guarded(file, "opcodes: " + losses, [&] {
		const OpcodePeople people = LaterWorld("bg2");
		Map* map = people.who->GetCurrentArea();
		Section s(file, losses, Section::ALL);
		for (const bool isByName : { false, true }) {
			Actor* who = NewTarget(map, 1, {}, true);
			if (isByName) WearForReal(who, "w0:wsword b0:wsword b1:wquest", "w0"); else WearForReal(who, "r0:wring^1000 h:whelm^1000 b0:wdagger^1000 b1:wquest", "-");
			Events();
			const auto line = [&](const std::string& step) {
				std::string things;
				for (int slot = 0; slot < who->inventory.GetSlotCount(); ++slot) {
					const CREItem* item = who->inventory.GetSlotItem(slot);
					if (item && slot != Inventory::GetFistSlot()) things += fmt::format(" {}={}", slot, Text(item->ItemResRef));
				}
				s.Line("{} {} ={}{}", isByName ? "name" : "flags", step, things, Events());
			};
			auto fx = OpcodeEffect(OpcodeNumber("Item:RemoveInventory"), isByName ? 0u : ieDword(IE_INV_ITEM_CURSED), isByName ? 0 : 1, FX_DURATION_DELAY_PERMANENT, 1);
			if (isByName) fx->Resource = ResRef("WSWORD");
			AddedBy(people.other, who, std::move(fx));
			line("added");
			for (const int ticks : { 14, 15, 16 }) {
				core->GetGame()->GameTime = EFFECT_TIME + ticks;
				who->RefreshEffects();
				line(std::to_string(ticks));
			}
			Gone(map, who);
		}
	});
	// Into a RABBIT after a second, for a second (timing 3) or for good (4), alone (0) or with a RIDDLER for good (1): "timing older ticks = polymorphed, strength; polymorphs that are live" when it is added and in refreshes after 14, 15, 16 and 31 ticks
	const std::string polymorph = "a polymorph with a delay (D1060)";
	Guarded(file, "opcodes: " + polymorph, [&] {
		const OpcodePeople people = LaterWorld("bg2");
		Map* map = people.who->GetCurrentArea();
		Section s(file, polymorph, Section::ALL);
		for (const int timing : { FX_DURATION_DELAY_LIMITED, FX_DURATION_DELAY_PERMANENT }) {
			for (const bool hasOlder : { false, true }) {
				Actor* who = NewTarget(map, 1, { { IE_STR, 16 } });
				const auto add = [&](const char* name, int when, ieDword duration) {
					auto fx = OpcodeEffect(OpcodeNumber("Polymorph"), 0, 0, when, duration);
					fx->Resource = ResRef(name);
					AddedBy(people.other, who, std::move(fx));
				};
				const auto line = [&](const std::string& step) {
					std::string live;
					auto iter = who->fxqueue.GetFirstEffect();
					while (const Effect* fx = who->fxqueue.GetNextEffect(iter)) {
						if (fx->TimingMode != FX_DURATION_JUST_EXPIRED) live += " " + Text(fx->Resource);
					}
					s.Line("{} {} {} = {} {};{}", timing, int(hasOlder), step, StatOf(who, IE_POLYMORPHED), StatOf(who, IE_STR), live.empty() ? " -" : live);
				};
				if (hasOlder) add("RIDDLER", FX_DURATION_INSTANT_PERMANENT_AFTER_BONUSES, 0);
				add("RABBIT", timing, 1);
				line("added");
				for (const int ticks : { 14, 15, 16, 31 }) {
					core->GetGame()->GameTime = EFFECT_TIME + ticks;
					who->RefreshEffects();
					line(std::to_string(ticks));
				}
				Gone(map, who);
			}
		}
	});
	// A prison for good on somebody of the allegiance of the party, near a member (ally) and an enemy, whose morale is 10: "ticks = triggers and morale of the ally; of the enemy" when it is added and in refreshes after 0, 3, 7 and 60 ticks
	const std::string prison = "a prison tells of a death again and again (D1063)";
	Guarded(file, "opcodes: " + prison, [&] {
		const OpcodePeople people = LaterWorld("bg2");
		Map* map = people.who->GetCurrentArea();
		Section s(file, prison, Section::ALL);
		Actor* who = NewTarget(map, 1, { { IE_EA, EA_PC } });
		for (Actor* one : { people.who, people.other }) {
			Put(one, { { IE_MORALE, 10 } });
			(one->*Get(TriggersOf())).clear();
		}
		const auto line = [&](const std::string& step) { s.Line("{} = {} {}; {} {}", step, Triggers(people.who), StatOf(people.who, IE_MORALE), Triggers(people.other), StatOf(people.other, IE_MORALE)); };
		AddedBy(people.other, who, OpcodeEffect(OpcodeNumber("State:Imprisonment"), 0, 0, FX_DURATION_INSTANT_PERMANENT_AFTER_BONUSES, 0));
		line("added");
		for (const int ticks : { 0, 3, 7, 60 }) {
			core->GetGame()->GameTime = EFFECT_TIME + ticks;
			who->RefreshEffects();
			line(std::to_string(ticks));
		}
		Gone(map, who);
	});
	// A PowerWordStun of IWD2 without a limit, whose second parameter is the stat 1 or 2 and has 0 or 6 sides, each with the seed 7728 + number: "stat sides step draws number = stunned 0..1, awake 0..1; list" when it is added and in refreshes after 0 and 3 ticks
	const std::string stun = "a stun by another stat (D1162)";
	Guarded(file, "opcodes: " + stun, [&] {
		const OpcodePeople people = LaterWorld("iwd2");
		Map* map = people.who->GetCurrentArea();
		Section s(file, stun, Section::ALL);
		int n = 0;
		for (const int stat : { 1, 2 }) {
			for (const int sides : { 0, 6 }) {
				Actor* who = NewTarget(map, 7728 + n++, {});
				const auto line = [&](const std::string& step) {
					const int draws = Draws();
					s.Line("{} {} {} draws {} = {} {}; {}", stat, sides, step, draws, int((who->Modified[IE_STATE_ID] & STATE_STUNNED) != 0), int(who->HasSpellState(SS_AWAKE)), OpcodeEffects(who->fxqueue));
				};
				AddedBy(people.other, who, OpcodeEffect(OpcodeNumber("PowerWordStun"), 0, ieDword(sides << 16 | stat), FX_DURATION_INSTANT_PERMANENT, 0));
				line("added");
				for (const int ticks : { 0, 3 }) {
					core->GetGame()->GameTime = EFFECT_TIME + ticks;
					who->RefreshEffects();
					line(std::to_string(ticks));
				}
				Gone(map, who);
			}
		}
	});
	// A maze without the second parameter for an intelligence of 3 to 18, each with the seed 7729 + intelligence, with a table of 5d4 to 1d4 (gemrb/tests/resources/effects/maze): "intelligence draws number = ticks until the end"
	const std::string maze = "the dice of a maze (D1166)";
	Guarded(file, "opcodes: " + maze, [&] {
		const OpcodePeople people = LaterWorld("bg2", false, { { "intmod.2da", ReadAll(RepoPath("gemrb/tests/resources/effects/maze/intmod.2da")) } });
		Map* map = people.who->GetCurrentArea();
		Section s(file, maze, Section::ALL);
		for (int intelligence = 3; intelligence < 19; ++intelligence) {
			Actor* who = NewTarget(map, 7729 + intelligence, { { IE_INT, intelligence } });
			AddedBy(people.other, who, OpcodeEffect(OpcodeNumber("Maze"), 0, 0, FX_DURATION_INSTANT_LIMITED, 1));
			const int draws = Draws();
			s.Line("{} draws {} = {}", intelligence, draws, who->fxqueue.HasOpcode(OpcodeNumber("Maze"))->Duration - EFFECT_TIME);
			Gone(map, who);
		}
	});
	// An ApplyEffectItemType with ECAST for rings (type 10) on somebody who has worn one and has put it into the backpack: "result, effects of the spell that are there"
	const std::string type = "a type of thing that was worn once (D1170)";
	Guarded(file, "opcodes: " + type, [&] {
		const OpcodePeople people = LaterWorld("bg2", false, BodyFiles());
		Map* map = people.who->GetCurrentArea();
		Section s(file, type, Section::ALL);
		for (int step = 0; step < 3; ++step) {
			Actor* who = NewTarget(map, 1, {});
			if (step) WearForReal(who, "r0:wring", "-"); else WearForReal(who, "b0:wring", "-");
			if (step == 2) {
				CREItem* ring = who->inventory.RemoveItem(SlotOf("r0"));
				who->inventory.SetSlotItem(ring, SlotOf("b0"));
			}
			auto fx = OpcodeEffect(OpcodeNumber("ApplyEffectItemType"), 5, 10, FX_DURATION_INSTANT_PERMANENT_AFTER_BONUSES, 0);
			fx->Resource = ResRef("ECAST");
			const std::string result = AddedBy(people.other, who, std::move(fx));
			s.Line("{} = {} {}", step == 0 ? "never" : step == 1 ? "now" : "before", result, StatOf(who, IE_FATIGUE));
			Gone(map, who);
		}
	});
	// A CastingGlow with the number 0 for good, then two with the fourth parameter (SpellCastEffect, which asks for the picture of the hit), then the first again: "step = pictures on him"
	const std::string glow = "a glow with the picture of the hit (D1046)";
	Guarded(file, "opcodes: " + glow, [&] {
		const OpcodePeople people = PlaceWorld("bg2");
		Map* map = people.who->GetCurrentArea();
		Section s(file, glow, Section::ALL);
		for (const int hit : { 0, 1, 1, 0 }) {
			Actor* who = NewTarget(map, 1, {});
			auto fx = OpcodeEffect(OpcodeNumber("CastingGlow"), 0, 0, FX_DURATION_INSTANT_PERMANENT, 0);
			fx->Parameter4 = hit;
			AddedBy(people.other, who, std::move(fx));
			s.Line("{} = {}", hit ? "hit" : "glow", ShownOn(who));
			Gone(map, who);
		}
	});
	// An enemy at 740,930 with three MARKs of the school 5 and the powers 0, 5 and 9, which a FindTraps of the kind 1 and the skill 200 finds, with the texts of rolls, seed 7736: "draws number = list" and events
	const std::string found = "illusions that are found (D1065)";
	Guarded(file, "opcodes: " + found, [&] {
		const OpcodePeople people = LaterWorld("bg2");
		Map* map = people.who->GetCurrentArea();
		Section s(file, found, Section::ALL);
		Actor* one = AddCreature(map, "protagon", Point(740, 930));
		Put(one, { { IE_EA, EA_ENEMY } });
		for (const int power : { 0, 5, 9 }) {
			auto fx = OpcodeEffect(MARK, power, 0, FX_DURATION_INSTANT_PERMANENT_AFTER_BONUSES, 0);
			fx->Power = power;
			fx->PrimaryType = 5;
			one->fxqueue.AddEffect(std::move(fx));
		}
		Actor* who = NewTarget(map, 7736, { { IE_DETECTILLUSIONS, 200 }, { IE_VISUALRANGE, 14 } }, true);
		core->GetDictionary().Set("EnableRollFeedback", 1);
		AddedBy(people.other, who, OpcodeEffect(OpcodeNumber("FindTraps"), 0, 1, FX_DURATION_INSTANT_PERMANENT, 0));
		const int draws = Draws();
		s.Line("draws {} = {}{}", draws, OpcodeEffects(one->fxqueue), Events());
	});
	// A DimensionDoor of the kind 4 and 5 to 760,1000 on somebody at 700,900: "kind = place"
	const std::string kinds = "an unknown kind of a dimension door (D1069)";
	Guarded(file, "opcodes: " + kinds, [&] {
		const OpcodePeople people = LaterWorld("bg2");
		Map* map = people.who->GetCurrentArea();
		Section s(file, kinds, Section::ALL);
		for (const int kind : { 4, 5 }) {
			Actor* who = NewTarget(map, 1, {});
			auto fx = OpcodeEffect(OpcodeNumber("DimensionDoor"), 0, kind, FX_DURATION_INSTANT_PERMANENT, 0);
			fx->Pos = Point(760, 1000);
			AddedBy(people.other, who, std::move(fx));
			s.Line("{} = {}", kind, Str(who->Pos));
			Gone(map, who);
		}
	});
	// Three members where all are protagonists, and each one finds a familiar for himself: "member = its owner", blocked
	const std::string owners = "whose familiar it is (D1067)";
	Guarded(file, "opcodes: " + owners, [&] {
		const OpcodePeople people = LaterWorld("bg2", false, SpellFiles({}));
		Map* map = people.who->GetCurrentArea();
		Game* const play = core->GetGame();
		Section s(file, owners, Section::ALL);
		Actor* const members[] = { people.who, AddMember(map, Point(700, 900)), AddMember(map, Point(700, 1000)) };
		play->SetProtagonistMode(ProtagonistMode::Team);
		for (Actor* who : members) {
			play->familiarBlock = false;
			play->FamiliarOwner = 0;
			auto fx = OpcodeEffect(OpcodeNumber("FindFamiliar"), 0, 2, FX_DURATION_INSTANT_PERMANENT, 0);
			fx->Resource = ResRef("EFAMA");
			AddedBy(who, who, std::move(fx));
			s.Line("{} = {} blocked {}", int(who->InParty), play->FamiliarOwner, int(play->familiarBlock));
		}
	});
	// A SetConcealment of 0 to 100, one or two of them, on the target (kind 0) or on the attacker (1), for good: "amount kind count = stat misses; right" with ConcealedBlows, and behind it those of the right percentage as a malus that is put into the attacker, which C++ reads without a mask
	const std::string concealment = "concealment of 0 to 100 in percent (D1077)";
	Guarded(file, "opcodes: " + concealment, [&] {
		const OpcodePeople people = LastWorld("iwd2");
		Map* map = people.who->GetCurrentArea();
		Section s(file, concealment, Section::ALL);
		core->SetFeedbackLevel(0xffffffff);
		for (const int amount : { 0, 20, 36, 50, 100 }) {
			for (const int kind : { 0, 1 }) {
				for (const int count : { 1, 2 }) {
					Actor* who = NewTarget(map, 1, { { IE_ETHEREALNESS, 0 } });
					Actor* target = NewTarget(map, 1, { { IE_ETHEREALNESS, 0 } });
					WearForReal(who, "w0:wdagger", "w0");
					who->RefreshEffects();
					target->RefreshEffects();
					Actor* one = kind ? who : target;
					for (int i = 0; i < count; ++i) AddedBy(people.other, one, OpcodeEffect(OpcodeNumber("SetConcealment"), amount, kind, FX_DURATION_INSTANT_PERMANENT_AFTER_BONUSES, 0));
					one->RefreshEffects();
					const std::string stat = StatOf(one, IE_ETHEREALNESS);
					const std::string misses = ConcealedBlows(who, target);
					target->Modified[IE_ETHEREALNESS] = 0;
					who->Modified[IE_ETHEREALNESS] = ieDword(std::min(amount * count, 100) << 8);
					s.Line("{} {} {} = {} {}; {}", amount, kind, count, stat, misses, ConcealedBlows(who, target));
					Gone(map, target);
					Gone(map, who);
				}
			}
		}
	});
	// Somebody in IWD2 who is blind once or twice, with a SetConcealment of 20 or without one, which is for him (kind 0) or against him (1), for good: "count kind = stat, misses of his blows, misses of the blows against him; right", where the last ones are those of the right malus, put into him
	const std::string blinded = "the blind in IWD2 (D1177)";
	Guarded(file, "opcodes: " + blinded, [&] {
		const OpcodePeople people = LastWorld("iwd2");
		Map* map = people.who->GetCurrentArea();
		Section s(file, blinded, Section::ALL);
		core->SetFeedbackLevel(0xffffffff);
		for (const int count : { 1, 2 }) {
			for (const int kind : { -1, 0, 1 }) {
				Actor* who = NewTarget(map, 1, { { IE_ETHEREALNESS, 0 } });
				Actor* target = NewTarget(map, 1, { { IE_ETHEREALNESS, 0 } });
				for (Actor* one : { who, target }) {
					WearForReal(one, "w0:wdagger", "w0");
					one->RefreshEffects();
				}
				for (int i = 0; i < count; ++i) AddedBy(people.other, who, OpcodeEffect(OpcodeNumber("State:Blind"), 0, 0, FX_DURATION_INSTANT_PERMANENT_AFTER_BONUSES, 0));
				if (kind >= 0) AddedBy(people.other, who, OpcodeEffect(OpcodeNumber("SetConcealment"), 20, kind, FX_DURATION_INSTANT_PERMANENT_AFTER_BONUSES, 0));
				who->RefreshEffects();
				const std::string stat = StatOf(who, IE_ETHEREALNESS);
				const std::string misses = ConcealedBlows(who, target);
				const std::string missed = ConcealedBlows(target, who);
				who->Modified[IE_ETHEREALNESS] = ieDword(std::min(50 * count + (kind == 1 ? 20 : 0), 100) << 8);
				s.Line("{} {} = {} {} {}; {}", count, kind, stat, misses, missed, ConcealedBlows(who, target));
				Gone(map, target);
				Gone(map, who);
			}
		}
	});
	// A ToHitBonusModifier of 3 with the timings 0 (for 2 seconds), 1 and 9: "timing step = stat; list" when it is added and in refreshes after 0, 3, 7 and 60 ticks
	const std::string bonus = "a bonus to hit for good (D1078)";
	Guarded(file, "opcodes: " + bonus, [&] {
		const OpcodePeople people = LastWorld("bg2");
		Map* map = people.who->GetCurrentArea();
		Section s(file, bonus, Section::ALL);
		for (const int timing : { FX_DURATION_INSTANT_LIMITED, FX_DURATION_INSTANT_PERMANENT, FX_DURATION_INSTANT_PERMANENT_AFTER_BONUSES }) {
			Actor* who = NewTarget(map, 1, {});
			const auto line = [&](const std::string& step) { s.Line("{} {} = {}; {}", timing, step, StatOf(who, IE_HITBONUS), OpcodeEffects(who->fxqueue)); };
			AddedBy(people.other, who, OpcodeEffect(OpcodeNumber("ToHitBonusModifier"), 3, 0, timing, timing == FX_DURATION_INSTANT_LIMITED ? 2 : 0));
			line("added");
			for (const int ticks : { 0, 3, 7, 60 }) {
				core->GetGame()->GameTime = EFFECT_TIME + ticks;
				who->RefreshEffects();
				line(std::to_string(ticks));
			}
			Gone(map, who);
		}
	});
	// One or two UncannyDodge, of which the first one lasts for a second or for good: "first second timing step = stat; list" when they are added and in refreshes after 0, 3, 15 and 16 ticks
	const std::string dodge = "bits and end of an uncanny dodge (D1079, D1080)";
	Guarded(file, "opcodes: " + dodge, [&] {
		const OpcodePeople people = LastWorld("iwd2");
		Map* map = people.who->GetCurrentArea();
		Section s(file, dodge, Section::ALL);
		for (const auto& pair : std::vector<std::pair<int, int>> { { 0x100, 5 }, { 0x200, 0x100 }, { 0x200, -2 }, { 0x300, 0 }, { 5, 0 }, { 5, 7 }, { 5, 0x200 }, { 5, -2 } }) {
			for (const int timing : { FX_DURATION_INSTANT_LIMITED, FX_DURATION_INSTANT_PERMANENT_AFTER_BONUSES }) {
				Actor* who = NewTarget(map, 1, { { IE_UNCANNY_DODGE, 0 } });
				const auto line = [&](const std::string& step) { s.Line("{} {} {} {} = {}; {}", pair.first, pair.second, timing, step, StatOf(who, IE_UNCANNY_DODGE), OpcodeEffects(who->fxqueue)); };
				AddedBy(people.other, who, OpcodeEffect(OpcodeNumber("UncannyDodge"), pair.first, 0, timing, timing == FX_DURATION_INSTANT_LIMITED ? 1 : 0));
				// -2 is no second one
				if (pair.second != -2) AddedBy(people.other, who, OpcodeEffect(OpcodeNumber("UncannyDodge"), pair.second, 0, FX_DURATION_INSTANT_PERMANENT_AFTER_BONUSES, 0));
				line("added");
				for (const int ticks : { 0, 3, 15, 16 }) {
					core->GetGame()->GameTime = EFFECT_TIME + ticks;
					who->RefreshEffects();
					line(std::to_string(ticks));
				}
				Gone(map, who);
			}
		}
	});
	// An Usability:ItemUsability for WSWORD and the allegiance of the party, with the power 0 or 1, on somebody who is for the party, an enemy, and for the party again: "power step = MayUse; list"
	const std::string changing = "somebody who fits no longer may use a thing (D1082)";
	Guarded(file, "opcodes: " + changing, [&] {
		const OpcodePeople people = LastWorld("bg2");
		Map* map = people.who->GetCurrentArea();
		Section s(file, changing, Section::ALL);
		for (const int power : { 0, 1 }) {
			Actor* who = NewTarget(map, 1, { { IE_EA, EA_PC }, { IE_KIT, 0 }, { IE_LEVEL, 5 }, { IE_CANUSEANYITEM, 0 } });
			const auto line = [&](const std::string& step) { s.Line("{} {} = {}; {}", power, step, MayUse(who), OpcodeEffects(who->fxqueue)); };
			auto fx = OpcodeEffect(OpcodeNumber("Usability:ItemUsability"), EA_PC, 2, FX_DURATION_INSTANT_PERMANENT_AFTER_BONUSES, 0);
			fx->Power = power;
			fx->SourceRef = ResRef("WSWORD");
			AddedBy(people.other, who, std::move(fx));
			line("added");
			for (const auto& side : std::vector<std::pair<const char*, int>> { { "enemy", EA_ENEMY }, { "party", EA_PC }, { "enemy", EA_ENEMY } }) {
				who->BaseStats[IE_EA] = side.second;
				who->RefreshEffects();
				line(side.first);
			}
			Gone(map, who);
		}
	});
	// A contingency of the conditions 1, 8, 9 and 14 (4 feet) for somebody of the party with the aims 0 and 2, an enemy at 3, 6, 20 and 26 feet and a friend at 2 feet or not, where he and the enemy have the sight 30, he has 2, or the enemy has 2: "condition aim enemy friend sight enemy's = casts"
	const std::string nearby = "a contingency for the distance of an enemy (D1072, D1091)";
	Guarded(file, "opcodes: " + nearby, [&] {
		const OpcodePeople people = ContingencyWorld("bg2");
		Map* map = people.who->GetCurrentArea();
		Section s(file, nearby, Section::ALL);
		people.neutral->SetPosition(Point(600, 1000), false);
		for (const int condition : { COND_NEAR, COND_NEAR4, COND_NEAR10, COND_NEARX }) {
			for (const int aim : { 0, 2 }) {
				for (const int feet : { 3, 6, 20, 26 }) {
					for (const int friends : { 0, 1 }) {
						for (const auto& sights : std::vector<std::pair<int, int>> { { 30, 30 }, { 2, 30 }, { 30, 2 } }) {
							const int sight = sights.first;
							const int hisSight = sights.second;
							Actor* who = NewTarget(map, 1, { { IE_EA, EA_PC }, { IE_VISUALRANGE, sight } });
							BeforeCast(people, people.other, false);
							Put(people.other, { { IE_VISUALRANGE, hisSight } });
							Put(people.neutral, { { IE_STATE_ID, STATE_DEAD } });
							if (!friends) Put(people.who, { { IE_STATE_ID, STATE_DEAD } });
							// the circle of the one who is measured does not count
							people.other->SetPosition(Point(700 - 16 * feet, 900), false);
							people.who->SetPosition(Point(700, 900 + 26), false);
							people.other->Ticks = 0;
							AddedBy(people.other, who, OnCondition(condition, aim, "SPWI301", 4));
							s.Line("{} {} {} {} {} {} = {}", condition, aim, feet, friends, sight, hisSight, Flying(map));
							Gone(map, who);
						}
					}
				}
			}
		}
	});
	// CastSpellOnCondition with the conditions 16 to 18 on himself, without the trigger and with it: "condition has step = casts; parameters 4 and 5" when it is added, in two refreshes in the same tick, 6 and 7 ticks later, and 20 ticks later without a new trigger. All others have a new one.
	const std::string dying = "contingencies for a death and for a turning (D1071)";
	Guarded(file, "opcodes: " + dying, [&] {
		const OpcodePeople people = ContingencyWorld("bg2");
		Map* map = people.who->GetCurrentArea();
		Section s(file, dying, Section::ALL);
		for (const int condition : { COND_DIED_ME, COND_DIED_ANY, COND_TURNEDBY }) {
			for (const bool has : { false, true }) {
				Actor* who = NewTarget(map, 1, {});
				BeforeCast(people, people.other, false);
				BeforeCast(people, who, false);
				const auto line = [&](const std::string& step) {
					auto iter = who->fxqueue.GetFirstEffect();
					const Effect* fx = who->fxqueue.GetNextEffect(iter);
					s.Line("{} {} {} = {}; {} {}", condition, int(has), step, Flying(map), fx ? IdOrNumber(fx->Parameter4) : "-", fx ? std::to_string(fx->Parameter5) : "-");
				};
				const auto happens = [&] {
					if (has) (who->*Get(TriggersOf())).emplace_back(condition == COND_DIED_ME ? trigger_die : condition == COND_DIED_ANY ? trigger_died : trigger_turnedby, people.other->GetGlobalID());
				};
				happens();
				AddedBy(people.other, who, OnCondition(condition, 0, "SPWI301"));
				line("added");
				int step = 0;
				for (const int ticks : { 0, 0, 6, 7, 20 }) {
					core->GetGame()->GameTime = EFFECT_TIME + ticks;
					if (++step < 5) happens();
					who->RefreshEffects();
					line(std::to_string(ticks));
				}
				Gone(map, who);
			}
		}
	});
	// The conditions 2, 3, 4, 19 (3 hit points) and 20 (10 percent) with -5, 0 and 5 of 60 hit points: "condition points = casts"
	const std::string low = "a contingency below 0 hit points (D1174)";
	Guarded(file, "opcodes: " + low, [&] {
		const OpcodePeople people = ContingencyWorld("bg2");
		Map* map = people.who->GetCurrentArea();
		Section s(file, low, Section::ALL);
		for (const int condition : { COND_HP_HALF, COND_HP_QUART, COND_HP_LOW, COND_HP_LT, COND_HP_PERCENT_LT }) {
			for (const int points : { -5, 0, 5 }) {
				Actor* who = NewTarget(map, 1, { { IE_HITPOINTS, points } });
				BeforeCast(people, people.other, false);
				people.other->Ticks = 0;
				AddedBy(people.other, who, OnCondition(condition, 0, "SPWI301", condition == COND_HP_LT ? 3 : 10));
				s.Line("{} {} = {}", condition, points, Flying(map));
				Gone(map, who);
			}
		}
	});
	// CNEAR and SPWI302 with a range of 5 and 30 feet, for somebody with the sight 14 or 40, hit by somebody at 4, 10, 20 and 60 feet: "spell sight feet = casts", events
	const std::string range = "the range of an answer to a hit (D1173)";
	Guarded(file, "opcodes: " + range, [&] {
		const OpcodePeople people = ContingencyWorld("bg2");
		Map* map = people.who->GetCurrentArea();
		Section s(file, range, Section::ALL);
		for (const char* spell : { "CNEAR", "SPWI302" }) {
			for (const int sight : { 14, 40 }) {
				for (const int feet : { 4, 10, 20, 60 }) {
					Actor* who = NewTarget(map, 1, { { IE_VISUALRANGE, sight } });
					BeforeCast(people, people.other, false);
					BeforeCast(people, who, false);
					people.other->SetPosition(Point(700 + 16 * feet, 900), false);
					who->objects.LastHitter = people.other->GetGlobalID();
					(who->*Get(TriggersOf())).emplace_back(trigger_hitby);
					InList(who, OpcodeNumber("CastSpellOnCondition"), 1, COND_GOTHIT);
					auto iter = who->fxqueue.GetFirstEffect();
					who->fxqueue.GetNextEffect(iter)->Resource = ResRef(spell);
					Events();
					who->RefreshEffects();
					const size_t casts = Flying(map);
					s.Line("{} {} {} = {}{}", spell, sight, feet, casts, Events());
					Gone(map, who);
				}
			}
		}
	});
	// A WSWORD of Item:CreateDays from the hours 0, 100 and 5000 on for 1, 24 and 100 hours and for good: "start hours = end", then whether it is there after so many more hours
	const std::string days = "a thing that lasts for days (D1076)";
	Guarded(file, "opcodes: " + days, [&] {
		const OpcodePeople people = LastWorld("bg2");
		Map* map = people.who->GetCurrentArea();
		const ieDword hour = core->Time.hour_size;
		Section s(file, days, Section::ALL);
		for (const int start : { 0, 100, 5000 }) {
			for (const int hours : { 1, 24, 100, 0 }) {
				Actor* who = NewTarget(map, 1, {});
				WearAndHold(who, "-", "-");
				core->GetGame()->GameTime = start * hour;
				auto fx = OpcodeEffect(OpcodeNumber("Item:CreateDays"), 1, 0, hours ? FX_DURATION_INSTANT_LIMITED : FX_DURATION_INSTANT_PERMANENT, hours * core->Time.hour_sec);
				fx->Resource = ResRef("WSWORD");
				AddedBy(people.other, who, std::move(fx));
				const int slot = Inventory::GetInventorySlot();
				if (!who->inventory.GetSlotItem(slot)) Fail(__LINE__);
				std::string text;
				const int end = who->inventory.GetSlotItem(slot)->Expired;
				for (const int after : { 0, 1, 2, 23, 24, 25, 99, 100, 101, 2000 }) {
					who->inventory.CheckExpiry(start + after);
					text += fmt::format(" {}", int(who->inventory.GetSlotItem(slot) != nullptr));
				}
				s.Line("{} {} = {} there{}", start, hours, end, text);
				Gone(map, who);
			}
		}
	});
	// One used spell of each level 1 to 4 in the books of a priest and of a wizard and an innate one. RestoreSpells of the kinds 0 to 2 with the levels 1 to 5, and a rest of 1, 2 and 7 hours: "kind level = book", "rest hours = book"
	const std::string given = "spells given back below the level and of all books (D1088, D1089)";
	Guarded(file, "opcodes: " + given, [&] {
		const OpcodePeople people = LastWorld("bg2");
		Map* map = people.who->GetCurrentArea();
		Section s(file, given, Section::ALL);
		const auto reader = [&](int from) {
			Actor* who = NewTarget(map, 1, {});
			for (int book = 0; book < 2; ++book) {
				for (int level = from; level <= 4; ++level) PutOnPage(who, book, level, fmt::format("{}{}01", book ? "SPWI" : "SPPR", level), 1, 1);
			}
			PutOnPage(who, IE_SPELL_TYPE_INNATE, 1, "SPIN101", 1, 1);
			return who;
		};
		for (const int kind : { 0, 1, 2 }) {
			for (const int level : { 1, 2, 3, 4, 5 }) {
				Actor* who = reader(1);
				AddedBy(people.other, who, OpcodeEffect(OpcodeNumber("RestoreSpells"), level, kind, FX_DURATION_INSTANT_PERMANENT, 0));
				s.Line("{} {} = {}", kind, level, BookOfActor(who));
				Gone(map, who);
			}
		}
		for (const int from : { 1, 3 }) {
			for (const int hours : { 1, 2, 7 }) {
				Actor* who = reader(from);
				who->Rest(hours);
				s.Line("rest {} {} = {}", from, hours, BookOfActor(who));
				Gone(map, who);
			}
		}
	});
	// IWD2, which has no RestoreSpells: one used spell of the level 1 in each of the eleven books, and RestoreSpellLevel for the level 1 and the kinds 0 to 2 until it finds none: "kind = results; books that have their spell back"
	const std::string books = "books of wizards and priests in IWD2 (D1090)";
	Guarded(file, "opcodes: " + books, [&] {
		const OpcodePeople people = LastWorld("iwd2");
		Map* map = people.who->GetCurrentArea();
		Section s(file, books, Section::ALL);
		for (const int kind : { 0, 1, 2 }) {
			Actor* who = NewTarget(map, 1, {});
			// he has a book of his own, whose spells do not count here
			who->spellbook.ChargeAllSpells();
			for (int book = 0; book < NUM_IWD2_SPELLTYPES; ++book) PutOnPage(who, book, 1, fmt::format("SPBOOK{}", book), 1, 1);
			std::string results;
			for (int i = 0; i < 12; ++i) {
				const int result = who->RestoreSpellLevel(1, kind);
				results += fmt::format(" {}", result);
				if (!result) break;
			}
			std::string back;
			for (int book = 0; book < NUM_IWD2_SPELLTYPES; ++book) {
				if (who->spellbook.GetMemorizedSpell(book, 0, who->spellbook.GetMemorizedSpellsCount(book, 0, false) - 1)->Flags) back += fmt::format(" {}", book);
			}
			s.Line("{} ={}; back{}", kind, results, back);
			Gone(map, who);
		}
	});
	// An image of a member with a MaximumHPModifier of 10, an acid resistance with a delay of 10 seconds from the tick before on, and a cold resistance of 5 for the whole party, each added: "who step = hit points, most hit points, acid, cold; list" of him, the other member and the image, when it is made and in a refresh of all
	const std::string again = "the effects of an image (D1094)";
	Guarded(file, "opcodes: " + again, [&] {
		const OpcodePeople people = LastWorld("bg2");
		Map* map = people.who->GetCurrentArea();
		Section s(file, again, Section::ALL);
		Emptied(people.who);
		Actor* who = NewTarget(map, 1, {}, true);
		AddedBy(who, who, OpcodeEffect(OpcodeNumber("MaximumHPModifier"), 10, 0, FX_DURATION_INSTANT_PERMANENT_AFTER_BONUSES, 0));
		AddedBy(who, who, OpcodeEffect(OpcodeNumber("AcidResistanceModifier"), 7, 0, FX_DURATION_DELAY_LIMITED, 10));
		auto wide = OpcodeEffect(OpcodeNumber("ColdResistanceModifier"), 5, 0, FX_DURATION_INSTANT_PERMANENT_AFTER_BONUSES, 0);
		wide->Target = FX_TARGET_PARTY;
		AddedBy(who, who, std::move(wide));
		core->GetGame()->GameTime += 1;
		std::vector<Actor*> all { who, people.who };
		for (Actor* one : all) one->RefreshEffects();
		const auto lines = [&](const std::string& step) {
			for (const Actor* one : all) {
				s.Line("{} {} = {} {} {} {}; {}", one == who ? "master" : one == people.who ? "member" : "image", step, StatOf(one, IE_HITPOINTS), StatOf(one, IE_MAXHITPOINTS), StatOf(one, IE_RESISTACID), StatOf(one, IE_RESISTCOLD), ImageIds(OpcodeEffects(one->fxqueue), { who }));
			}
		};
		lines("before");
		AddedBy(who, who, OpcodeEffect(OpcodeNumber("ProjectImage"), 0, 0, FX_DURATION_INSTANT_PERMANENT, 0));
		all.push_back(map->GetAllActors().back());
		lines("made");
		for (Actor* one : all) one->RefreshEffects();
		lines("refreshed");
	});
	// A DropWeapon with the kinds 0 and 1 after a second, for somebody with three swords and a dagger: "kind step = how many lie there"
	const std::string falling = "a weapon that falls after a delay (D1175)";
	Guarded(file, "opcodes: " + falling, [&] {
		const OpcodePeople people = LastWorld("bg2");
		Map* map = people.who->GetCurrentArea();
		Section s(file, falling, Section::ALL);
		for (const int kind : { 0, 1 }) {
			Actor* who = NewTarget(map, 1, {});
			WearAndHold(who, "w0:wsword w1:wsword w2:wsword w3:wdagger", "w0");
			who->RefreshEffects();
			AddedBy(people.other, who, OpcodeEffect(OpcodeNumber("DropWeapon"), 0, kind, FX_DURATION_DELAY_PERMANENT, 1));
			for (const int ticks : { 0, 15, 16 }) {
				core->GetGame()->GameTime = EFFECT_TIME + ticks;
				who->RefreshEffects();
				s.Line("{} {} = {}", kind, ticks, map->GetPile(who->Pos)->inventory.GetSlotCount());
			}
			Pile(map, who->Pos);
			Gone(map, who);
		}
	});
	// SwapHP of the kind 0 with -5, 0 and 5 hit points of the caster and of the target: "caster target = both"
	const std::string swapped = "a swap of hit points below 0 (D1178)";
	Guarded(file, "opcodes: " + swapped, [&] {
		const OpcodePeople people = LastWorld("bg2ee");
		Map* map = people.who->GetCurrentArea();
		Section s(file, swapped, Section::ALL);
		for (const int his : { -5, 0, 5 }) {
			for (const int points : { -5, 0, 5 }) {
				Actor* who = NewTarget(map, 1, { { IE_HITPOINTS, points } });
				Put(people.other, { { IE_HITPOINTS, his } });
				AddedBy(people.other, who, OpcodeEffect(OpcodeNumber("SwapHP"), 0, 0, FX_DURATION_INSTANT_PERMANENT, 0));
				s.Line("{} {} = {} {}", his, points, StatOf(people.other, IE_HITPOINTS), StatOf(who, IE_HITPOINTS));
				Gone(map, who);
			}
		}
	});
	// A poison of each kind 1 to 5 with the amount 1, 2 and 5 and the frequency 0 and 2 for 120 seconds, slowed 0 to 2 times as soon as it is there. In BG2 EE the amount of the kind 4 is the third parameter, and the first one is 9 there. "kind amount frequency times = parameters 1 to 4, end; damage", which is that of 200 rounds in steps of a second,
	// where he gets his 500 hit points back after each step. In IWD2 a wound of the kinds 0 to 2 with the amounts 0, 1 and 5, whose handler does not run, so without the damage
	for (const std::string game : { "how", "bg2ee", "iwd2" }) {
		const std::string slowed = "slow poison in " + game + " (D1086)";
		Guarded(file, "opcodes: " + slowed, [&] {
			const OpcodePeople people = LastWorld(game);
			Map* map = people.who->GetCurrentArea();
			Section s(file, slowed, Section::ALL);
			const bool isWound = game == "iwd2";
			const int opcode = OpcodeNumber(isWound ? "BleedingWounds" : "State:Poisoned");
			const ieDword end = EFFECT_TIME + 120 * core->Time.defaultTicksPerSec;
			for (const int kind : isWound ? std::vector<int> { 0, 1, 2 } : std::vector<int> { RPD_PERCENT, RPD_POINTS, RPD_SECONDS, RPD_ROUNDS, RPD_TURNS }) {
				for (const int amount : isWound ? std::vector<int> { 0, 1, 5 } : std::vector<int> { 1, 2, 5 }) {
					for (const int frequency : isWound ? std::vector<int> { 0 } : std::vector<int> { 0, 2 }) {
						for (int times = 0; times < 3; ++times) {
							Actor* who = NewTarget(map, 1, { { IE_MAXHITPOINTS, 500 }, { IE_HITPOINTS, 500 } });
							const bool isThird = game == "bg2ee" && kind == RPD_ROUNDS;
							auto fx = OpcodeEffect(opcode, isThird ? 9 : amount, kind, FX_DURATION_ABSOLUTE, end);
							if (isThird) fx->Parameter3 = amount;
							fx->Parameter4 = frequency;
							if (isWound) who->fxqueue.AddEffect(std::move(fx));
							else
								AddedBy(people.who, who, std::move(fx));
							for (int i = 0; i < times; ++i) AddedBy(people.other, who, OpcodeEffect(OpcodeNumber("SlowPoison"), 0, isWound, FX_DURATION_INSTANT_PERMANENT, 0));
							auto iter = who->fxqueue.GetFirstEffect();
							const Effect* one = who->fxqueue.GetNextEffect(iter);
							const std::string entry = fmt::format("{} {} {} {} {}", one->Parameter1, one->Parameter2, one->Parameter3, one->Parameter4, one->Duration);
							int damage = 0;
							for (int k = 1; !isWound && k <= 1200; ++k) {
								core->GetGame()->GameTime = (EFFECT_TIME / 15 + k) * 15;
								who->RefreshEffects();
								who->fxqueue.Cleanup();
								damage += 500 - int(who->BaseStats[IE_HITPOINTS]);
								Put(who, { { IE_HITPOINTS, 500 } });
							}
							s.Line("{} {} {} {} = {}{}", kind, amount, frequency, times, entry, isWound ? "" : fmt::format("; {}", damage));
							Gone(map, who);
						}
					}
				}
			}
		});
	}
	// Tables of one and of three rows, and the wisdom 3 to 18, each with the seeds 7835 to 7838: "table wisdom seed = draws; list", which has the mark of the spell
	const std::string wishes = "the row of a wish (D1081)";
	Guarded(file, "opcodes: " + wishes, [&] {
		const OpcodePeople people = ContingencyWorld("bg2", { listFiles });
		Map* map = people.who->GetCurrentArea();
		Section s(file, wishes, Section::ALL);
		for (const char* table : { "EWISH1", "EWISH3" }) {
			for (int wisdom = 3; wisdom < 19; ++wisdom) {
				for (int seed = 7835; seed < 7839; ++seed) {
					Actor* who = NewTarget(map, seed, { { IE_WIS, wisdom } });
					auto fx = OpcodeEffect(OpcodeNumber("GenerateWish"), 0, 0, FX_DURATION_INSTANT_PERMANENT, 0);
					fx->Resource = ResRef(table);
					AddedBy(people.other, who, std::move(fx));
					const int draws = Draws();
					s.Line("{} {} {} = {}; {}", table, wisdom, seed, draws, OpcodeEffects(who->fxqueue));
					Gone(map, who);
				}
			}
		}
	});
	// A static charge of 2d6 with the saving throws 0, 1, 4 and the bits for no images and for no difficulty, in the list of a friend and of an enemy, whose only neighbour is his enemy with 900 hit points and 0 or 2 images, with the seeds 7836 to 7841: "bits side images seed = draws; hit points and images of the neighbour", events
	const std::string charged = "the saving throw of a static charge (D1092)";
	Guarded(file, "opcodes: " + charged, [&] {
		const OpcodePeople people = ContingencyWorld("how", { listFiles });
		Map* map = people.who->GetCurrentArea();
		people.neutral->SetPosition(Point(100, 200), false);
		Section s(file, charged, Section::ALL);
		for (const ieDword bits : { ieDword(0), ieDword(1), ieDword(4), ieDword(SF_BYPASS_MIRROR_IMAGE), ieDword(SF_IGNORE_DIFFICULTY) }) {
			for (const int side : { EA_PC, EA_ENEMY }) {
				Actor* victim = side == EA_PC ? people.other : people.who;
				people.who->SetPosition(side == EA_PC ? Point(100, 200) : Point(600, 900), false);
				people.other->SetPosition(side == EA_PC ? Point(640, 900) : Point(100, 200), false);
				for (const int images : { 0, 2 }) {
					for (int seed = 7836; seed < 7842; ++seed) {
						Actor* who = NewTarget(map, seed, { { IE_EA, side }, { IE_VISUALRANGE, 30 } });
						Put(victim, { { IE_MAXHITPOINTS, 1000 }, { IE_HITPOINTS, 900 }, { IE_MIRRORIMAGES, images } });
						auto fx = OpcodeEffect(OpcodeNumber("StaticCharge"), 2, 0, FX_DURATION_INSTANT_PERMANENT_AFTER_BONUSES, 0);
						fx->DiceThrown = 2;
						fx->DiceSides = 6;
						fx->SavingThrowType = bits;
						who->fxqueue.AddEffect(std::move(fx));
						who->RefreshEffects();
						const int draws = Draws();
						s.Line("{:x} {} {} {} = {}; {} {}{}", bits, side, images, seed, draws, StatOf(victim, IE_HITPOINTS), StatOf(victim, IE_MIRRORIMAGES), Events());
						Gone(map, who);
					}
				}
			}
		}
	});
	// The SNARE is removed at 700,900 from an area with the projectiles of each case, "number*state distance": "case = state of each one, from the first"
	const std::string inAir = "two projectiles in the air (D1070)";
	Guarded(file, "opcodes: " + inAir, [&] {
		const OpcodePeople people = ContingencyWorld("bg2", { areaFiles });
		Map* map = people.who->GetCurrentArea();
		Section s(file, inAir, Section::ALL);
		const auto burning = ProjectileState::EXPLODING;
		const std::vector<std::vector<std::pair<int, int>>> cases { { { 621, 0 } }, { { 621, 0 }, { 621, 0 } }, { { 602, 0 }, { 621, 0 } }, { { 621, 120 }, { 621, 60 } }, { { 602, 0 }, { 621, 0 }, { 621, 60 }, { 621, 120 } } };
		for (size_t i = 0; i < cases.size(); ++i) {
			auto& all = map->*Get(ProjectilesOf());
			all.clear();
			// AddProjectile puts each one before those of its height
			for (auto one = cases[i].rbegin(); one != cases[i].rend(); ++one) PutInAir(map, one->first, Point(700 + one->second, 900), burning);
			Actor* who = NewTarget(map, 7843, {});
			auto fx = OpcodeEffect(OpcodeNumber("RemoveProjectile"), 621, 2, FX_DURATION_INSTANT_PERMANENT, 0);
			fx->Pos = Point(700, 900);
			AddedBy(people.other, who, std::move(fx));
			std::string states;
			for (const auto& pro : all) states += fmt::format(" {}@{}*{}", pro->GetType(), pro->GetPos().x, int((*pro).*Get(FlightState())));
			s.Line("{} ={}{}", i, states, Events());
			Gone(map, who);
		}
	});
	// Names of 9, 16 and 24 letters for both opcodes, and none for the variable of the game, set to 5 and then 5 more: "opcode letters = the names and values that are there"
	const std::string longNames = "long names of variables (D1073, D1074)";
	Guarded(file, "opcodes: " + longNames, [&] {
		const OpcodePeople people = LastWorld("bg2");
		Map* map = people.who->GetCurrentArea();
		Section s(file, longNames, Section::ALL);
		const std::string letters = "ABCDEFGHIJKLMNOPQRSTUVWX";
		for (const bool isLocal : { false, true }) {
			for (const int length : { 0, 9, 16, 24 }) {
				if (isLocal && !length) continue;
				Actor* who = NewTarget(map, 7845, {});
				ieVarsMap& vars = isLocal ? who->locals : core->GetGame()->locals;
				vars = ieVarsMap();
				for (const int adds : { 0, 1 }) {
					auto fx = OpcodeEffect(OpcodeNumber(isLocal ? "ModifyLocalVariable" : "ModifyGlobalVariable"), 5, adds, FX_DURATION_INSTANT_PERMANENT, 0);
					const std::string name = letters.substr(0, length);
					fx->Resource = ResRef(name.substr(0, 8));
					if (length > 8) fx->Resource2 = ResRef(name.substr(8, 8));
					if (length > 16) fx->Resource3 = ResRef(name.substr(16, 8));
					AddedBy(people.other, who, std::move(fx));
				}
				s.Line("{} {} = {}{}", isLocal ? "local" : "global", length, Variables(vars), Events());
				Gone(map, who);
			}
		}
	});
	// The strength 5 with the timings 1, 2, 4 (after a second) and 9: "timing = ShakeText", and "later" the same after 16 ticks
	const std::string endless = "a shaking without an end (D1075)";
	Guarded(file, "opcodes: " + endless, [&] {
		const OpcodePeople people = LastWorld("bg2");
		Map* map = people.who->GetCurrentArea();
		Section s(file, endless, Section::ALL);
		for (const int timing : { FX_DURATION_INSTANT_PERMANENT, FX_DURATION_INSTANT_WHILE_EQUIPPED, FX_DURATION_DELAY_PERMANENT, FX_DURATION_INSTANT_PERMANENT_AFTER_BONUSES }) {
			core->timer.*Get(ShakeTicks()) = 0;
			core->timer.*Get(ShakeOf()) = Point();
			Actor* who = NewTarget(map, 7845, {});
			AddedBy(people.other, who, OpcodeEffect(OpcodeNumber("ScreenShake"), 5, 0, timing, timing == FX_DURATION_DELAY_PERMANENT ? 1 : 0));
			const std::string first = ShakeText();
			core->GetGame()->GameTime = EFFECT_TIME + 16;
			who->RefreshEffects();
			s.Line("{} = {} later {}", timing, first, ShakeText());
			Gone(map, who);
		}
	});
	// Inputs 7846, 200 times, each with the seed 7846 + number: skill 0..100, difficulty of the area 0..100, wisdom 3..18, level 1..14, its text with the constant 0..1. "number skill difficulty wisdom level = result draws who tracks and how far", events
	const std::string tracks = "tracks in the second edition (D1085)";
	Guarded(file, "opcodes: " + tracks, [&] {
		const OpcodePeople people = LastWorld("bg2");
		Map* map = people.who->GetCurrentArea();
		GameControl* gc = core->GetGameControl();
		Section s(file, tracks, Section::ALL);
		Inputs in { 7846 };
		for (int n = 0; n < 200; ++n) {
			const int skill = in.pick(0, 100);
			const int difficulty = in.pick(0, 100);
			const int wisdom = in.pick(3, 18);
			const int level = in.pick(1, 14);
			const bool isConstant = in.pick(0, 1) != 0;
			Actor* who = NewTarget(map, 7846 + n, { { IE_TRACKING, skill }, { IE_WIS, wisdom }, { IE_LEVEL, level } });
			auto& tracking = map->*Get(TrackingOf());
			tracking.text = ieStrRef(812);
			tracking.enabled = isConstant;
			tracking.difficulty = difficulty;
			gc->*Get(TrackerOf()) = gc->*Get(TrackedRange()) = 0;
			const std::string result = AddedBy(people.other, who, OpcodeEffect(OpcodeNumber("Reveal:Tracks"), 50, 0, FX_DURATION_INSTANT_LIMITED, 5));
			const int draws = Draws();
			s.Line("{} {} {} {} {} = {} {} {} {}{}", n, skill, difficulty, wisdom, level, result, draws, Id(ScriptID(gc->*Get(TrackerOf()))), gc->*Get(TrackedRange()), Events());
			Gone(map, who);
		}
	});
	// The sight of the target and of the enemy at 740,900, 30 or 2: "sights = projectiles", events
	const std::string watched = "a trap in front of an enemy (D1091)";
	Guarded(file, "opcodes: " + watched, [&] {
		const OpcodePeople people = ContingencyWorld("bg2", { areaFiles });
		Map* map = people.who->GetCurrentArea();
		people.other->SetPosition(Point(740, 900), false);
		people.who->SetPosition(Point(500, 200), false);
		Section s(file, watched, Section::ALL);
		for (const int own : { 30, 2 }) {
			for (const int his : { 30, 2 }) {
				Put(people.other, { { IE_VISUALRANGE, his } });
				Actor* who = NewTarget(map, 7841, { { IE_EA, EA_PC }, { IE_SETTRAPS, 200 }, { IE_KIT, 0x4000 }, { IE_VISUALRANGE, own } });
				auto fx = OpcodeEffect(OpcodeNumber("SetTrap"), 0, 0, FX_DURATION_INSTANT_PERMANENT, 0);
				fx->Resource = ResRef("ETRAP");
				AddedBy(who, who, std::move(fx));
				s.Line("{} {} ={}{}", own, his, AirText(map), Events());
				(map->*Get(ProjectilesOf())).clear();
				Gone(map, who);
			}
		}
	});
}

#endif
