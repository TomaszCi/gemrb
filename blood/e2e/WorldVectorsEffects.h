// SPDX-FileCopyrightText: 2026 Contributors to the GemRB project <https://gemrb.org>
//
// SPDX-License-Identifier: GPL-2.0-or-later

// The vectors for the names of the opcodes (T726), lists of effects (T727 to T729) and lists of texts (T730), and T625 for D1010 to D1013 and D1015. WorldVectors.h includes this file behind WorldVectorsTick.h.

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
static Map* EffectWorld(const std::string& game, uint64_t seed)
{
	Map* map = GameWorld(game, seed);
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

static void EffectVectors(VectorFile& file)
{
	for (const char* game : { "bg1", "bg2", "bg2ee", "bgee", "how", "iwd", "iwd2", "pst" }) {
		Guarded(file, fmt::format("effect names in {}", game), [&] { OpcodeNames(file, game); });
	}
	Guarded(file, "effect counts", [&] { EffectCounts(file); });
	Guarded(file, "effect levels", [&] { EffectLevels(file); });
	for (const char* game : { "bg2", "pst" }) Guarded(file, fmt::format("effect copies in {}", game), [&] { EffectCopies(file, game); });
	Guarded(file, "lists of texts", [&] { TextLists(file); });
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
}

#endif
