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

static void OpcodeVectors(VectorFile& file)
{
	for (const char* game : { "bg2", "iwd2" }) Guarded(file, fmt::format("opcodes: delayed stuns in {}", game), [&] { DelayedStuns(file, game); });
}

// ---- T625 ----

static void KnownOpcodes(VectorFile&)
{
}

#endif
