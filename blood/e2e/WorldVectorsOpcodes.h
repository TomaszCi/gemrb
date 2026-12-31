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
static OpcodePeople OpcodeWorld(const std::string& game)
{
	Map* map = EffectWorld(game, 1);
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
static std::string AddedBy(Actor* owner, Actor* who, std::unique_ptr<Effect> fx)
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

// "number added results OpcodeFacts", then "number ticks OpcodeFacts" for refreshes 0, 7, 60 and 61 ticks later
static void OpcodeSteps(Section& s, int n, const std::string& results, const SavedPerson& before)
{
	s.Line("{} added {} {}", n, results, OpcodeFacts(before));
	for (const int ticks : { 0, 7, 60, 61 }) {
		core->GetGame()->GameTime = EFFECT_TIME + ticks;
		before.who->RefreshEffects();
		s.Line("{} {} {}", n, ticks, OpcodeFacts(before));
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
	};
	for (const auto& one : changing) {
		for (const char* game : std::get<1>(one)) Guarded(file, fmt::format("opcodes: {} in {}", std::get<0>(one), game), [&] { std::get<2>(one)(file, game); });
	}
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
}

#endif
