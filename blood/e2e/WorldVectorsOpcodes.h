// SPDX-FileCopyrightText: 2026 Contributors to the GemRB project <https://gemrb.org>
//
// SPDX-License-Identifier: GPL-2.0-or-later

// The vectors for the handlers of the opcodes up to 0x70 (T748 to T774). WorldVectors.h includes this file behind WorldVectorsEffects.h.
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

// OpcodeWorld where the opcodes that these handlers only add or take away do nothing themselves and stay in the list: their handlers belong to later slices and stages. With files that the repository does not have for the games, as
// C++ ends without them: the actions of a panic (tests/resources/state/orders), and for BG2 EE the numbers of the classes (tests/resources/effects/ee).
static OpcodePeople StateWorld(const std::string& game)
{
	Files files;
	const std::string folder = game == "bg2ee" ? "gemrb/tests/resources/effects/ee" : "gemrb/tests/resources/state/orders";
	for (const char* end : { ".ids", ".2da" }) {
		for (const auto& path : FilesIn(folder, end)) files[path.substr(path.rfind('/') + 1)] = ReadAll(RepoPath(path));
	}
	const OpcodePeople people = OpcodeWorld(game, files);
	std::vector<const char*> names { "Icon:Display", "AnimationStateChange", "State:HoldNoIcon" };
	names.insert(names.end(), eyeOpcodes.begin(), eyeOpcodes.end());
	for (const char* name : names) {
		const int number = OpcodeNumber(name);
		if (number < 0) continue;
		auto& opcode = Globals::Get().Opcodes[number];
		opcode = EffectDesc(opcode.Name, StaysInList, opcode.Flags, opcode.opcode);
	}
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
	for (const auto& one : changing) {
		for (const char* game : std::get<1>(one)) Guarded(file, fmt::format("opcodes: {} in {}", std::get<0>(one), game), [&] { std::get<2>(one)(file, game); });
	}
	Guarded(file, "opcodes: petrified in iwd2", [&] { Petrified(file); });
}

// ---- T625 ----

static std::string StatOf(const Actor* who, int stat)
{
	return fmt::format("{}/{}", int32_t(who->BaseStats[stat]), int32_t(who->Modified[stat]));
}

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
	for (const char* game : { "bg2", "bg2ee" }) {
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
}

#endif
