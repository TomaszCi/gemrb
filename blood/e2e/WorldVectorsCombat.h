// SPDX-FileCopyrightText: 2026 Contributors to the GemRB project <https://gemrb.org>
//
// SPDX-License-Identifier: GPL-2.0-or-later

// The vectors for the rules of a fight that the random pairs do not reach (T680 to T689 and T625 for D910 to D926). WorldVectors.h includes this file.
//
// A section has groups. A group is a line "== <game> <folder> | <words>": the game, a folder in tests/resources/combat whose files come before those of combat itself ("-" for none), and the words
// that all of its cases begin with. A case is a line "> <words>", in a world of its own, and then a line for each step: "<step> = <answer> | <what changed>". The seed is the number of the case in
// its group, from 1, and it is set after the words.
//
// Words: a letter is an actor. Stats have numbers in the lines, and all values are decimal.
//   a+x,y[,p]        a new protagon, with p a member of the party. Without p he is an EA_PC if he is "a", all others are an EA_ENEMY
//   a.stat=value     the base and the modified stat; a.stat~value only the modified one
//   a!Name,p1,p2,p3,p4,is_variable,power,resource,source,timing   an effect, not applied. "-" is no name, and what is missing is 0. Without a timing it is permanent
//   a#n              the spell state n
//   a^n              the feat n
//   a&n=value        the setting n of modal feats
//   a@things/weapon[/ability]   what he wears, as in WorldVectors9.h with "," between the things
//   a>n  a=x,y  a$name  a*      orientation, place, script name; derived stats are made and the actor is refreshed
//   a?n              all rolls of saving throws are n
//   a%what=value     one of ActorField
//   :Name=value      an option, with "_" for a space, or one of GameField
//   g.name=value  l.name=value  k.name=value   variables of the game, of the area, kaputz
//   e=opcode,school,source,level,bonus,resistance,caster   the effect of the saving throws
// Steps have ":" between their parts, see StepOf. "*n" at the end repeats a step. What changed: for each actor "a[key value; ...]", whose triggers are taken away. "pictures" are only the new ones, by name, then "game[...]", new actors, projectiles (which are taken away), draws, events.

#ifndef WORLD_VECTORS_COMBAT_H
#define WORLD_VECTORS_COMBAT_H

OPEN(SecondRound, &Actor::secondround, bool Actor::*);
OPEN(RoundAttacks, &Actor::attacksperround, int Actor::*);
OPEN(DeadAreaOf, &Actor::deadArea, ResRef Actor::*);
OPEN(SpeakerOf, &DialogHandler::speakerID, ScriptID DialogHandler::*);
OPEN(DialogBits, &GameControl::DialogueFlags, unsigned int GameControl::*);

struct Fight {
	Map* map = nullptr;
	std::map<char, Actor*> people;
	std::unique_ptr<Effect> effect;
};

// The words and steps of WorldVectorsState.h, which that file explains. False if the name is none of them.
static bool StateField(Actor* who, const std::string& name, const std::vector<std::string>& parts);
static void ForgetLetters();
static bool StateGame(const std::string& name, int number);
static bool StateStep(const Fight& fight, Actor* who, const std::vector<std::string>& parts, std::string& answer);
// The same for WorldVectorsProjectiles.h
static bool FlightField(const Fight& fight, Actor* who, const std::string& name, const std::vector<std::string>& parts);
static bool FlightGame(const std::string& name, int number);
static bool FlightStep(Section& s, Fight& fight, const std::string& step);
static bool CastStep(const Fight& fight, const std::vector<std::string>& parts, std::string& answer);

#define FIGHT_STAT(NAME) \
	{ \
#NAME, IE_##NAME \
	}

static const std::map<std::string, int> fightNames {
	FIGHT_STAT(HITPOINTS), FIGHT_STAT(MAXHITPOINTS), FIGHT_STAT(EA), FIGHT_STAT(GENERAL), FIGHT_STAT(RACE), FIGHT_STAT(CLASS), FIGHT_STAT(SPECIFIC), FIGHT_STAT(SEX), FIGHT_STAT(ALIGNMENT), FIGHT_STAT(FACTION), FIGHT_STAT(TEAM),
	FIGHT_STAT(LEVEL), FIGHT_STAT(LEVEL2), FIGHT_STAT(LEVEL3), FIGHT_STAT(CLASSLEVELSUM), FIGHT_STAT(LEVELFIGHTER), FIGHT_STAT(LEVELMONK), FIGHT_STAT(LEVELRANGER), FIGHT_STAT(LEVELTHIEF), FIGHT_STAT(LEVELPALADIN), FIGHT_STAT(LEVELCLERIC), FIGHT_STAT(LEVELMAGE),
	FIGHT_STAT(STR), FIGHT_STAT(DEX), FIGHT_STAT(CON), FIGHT_STAT(INT), FIGHT_STAT(WIS), FIGHT_STAT(CHR), FIGHT_STAT(LUCK), FIGHT_STAT(DAMAGELUCK), FIGHT_STAT(HITBONUS), FIGHT_STAT(HITBONUSLEFT), FIGHT_STAT(HITBONUSRIGHT), FIGHT_STAT(DAMAGEBONUS), FIGHT_STAT(DAMAGEBONUSLEFT),
	FIGHT_STAT(DAMAGEBONUSRIGHT), FIGHT_STAT(CRITICALHITBONUS), FIGHT_STAT(BACKSTABDAMAGEMULTIPLIER), FIGHT_STAT(ALWAYSBACKSTAB), FIGHT_STAT(DISABLEBACKSTAB), FIGHT_STAT(UNCANNY_DODGE), FIGHT_STAT(HATEDRACE), FIGHT_STAT(HATEDRACE2), FIGHT_STAT(PROFICIENCYLONGSWORD),
	FIGHT_STAT(PROFICIENCYDAGGER), FIGHT_STAT(PROFICIENCYSHORTBOW), FIGHT_STAT(PROFICIENCY2WEAPON), FIGHT_STAT(PROFICIENCY2HANDED), FIGHT_STAT(PROFICIENCYSINGLEWEAPON), FIGHT_STAT(PROFICIENCYSWORDANDSHIELD), FIGHT_STAT(PROFICIENCYTWOHANDEDSWORD), FIGHT_STAT(ETHEREALNESS), FIGHT_STAT(SPECFLAGS), FIGHT_STAT(STATE_ID),
	FIGHT_STAT(EXTSTATE_ID), FIGHT_STAT(MC_FLAGS), FIGHT_STAT(AVATARREMOVAL), FIGHT_STAT(DONOTJUMP), FIGHT_STAT(HELD), FIGHT_STAT(CASTERHOLD), FIGHT_STAT(SEEINVISIBLE), FIGHT_STAT(MIRRORIMAGES), FIGHT_STAT(STONESKINS), FIGHT_STAT(STONESKINSGOLEM), FIGHT_STAT(IMMUNITY),
	FIGHT_STAT(RESISTFIRE), FIGHT_STAT(RESISTCOLD), FIGHT_STAT(RESISTACID), FIGHT_STAT(RESISTMAGIC), FIGHT_STAT(RESISTSLASHING), FIGHT_STAT(RESISTCRUSHING), FIGHT_STAT(RESISTPIERCING), FIGHT_STAT(RESISTMISSILE), FIGHT_STAT(MINHITPOINTS), FIGHT_STAT(DISABLECHUNKING),
	FIGHT_STAT(XPVALUE), FIGHT_STAT(XP), FIGHT_STAT(KIT), FIGHT_STAT(SUBRACE), FIGHT_STAT(ANIMALS), FIGHT_STAT(CONCENTRATION), FIGHT_STAT(FEAT_CLEAVE), FIGHT_STAT(SAVEVSDEATH), FIGHT_STAT(SAVEVSWANDS), FIGHT_STAT(SAVEVSPOLY), FIGHT_STAT(SAVEVSBREATH), FIGHT_STAT(SAVEVSSPELL),
	FIGHT_STAT(MORALE), FIGHT_STAT(MORALEBREAK), FIGHT_STAT(GOLD), FIGHT_STAT(ARMOR_TYPE), FIGHT_STAT(NUMBEROFATTACKS), FIGHT_STAT(REPUTATION), FIGHT_STAT(ACPIERCINGMOD), FIGHT_STAT(ACSLASHINGMOD),
	FIGHT_STAT(ANIMATION_ID), FIGHT_STAT(STEALTH), FIGHT_STAT(HIDEINSHADOWS), FIGHT_STAT(TRAPS), FIGHT_STAT(SEARCH), FIGHT_STAT(TURNUNDEADLEVEL), FIGHT_STAT(MAGICDEVICE), FIGHT_STAT(LEVELBARD), FIGHT_STAT(DISABLEDBUTTON), FIGHT_STAT(VISUALRANGE), FIGHT_STAT(EXISTANCEDELAY),
	FIGHT_STAT(CHECKFORBERSERK), FIGHT_STAT(LOCKPICKING), FIGHT_STAT(MOVEMENTRATE), FIGHT_STAT(STREXTRA),
	FIGHT_STAT(BOUNCE), FIGHT_STAT(SANCTUARY), FIGHT_STAT(SURGEMOD), FIGHT_STAT(FORCESURGE), FIGHT_STAT(CHAOSSHIELD), FIGHT_STAT(DEADMAGIC), FIGHT_STAT(SPELLFAILUREMAGE), FIGHT_STAT(SPELLFAILUREPRIEST), FIGHT_STAT(SPELLFAILUREINNATE),
	FIGHT_STAT(AURACLEANSING), FIGHT_STAT(FEAT_ARMORED_ARCANA), FIGHT_STAT(SPELLDURATIONMODMAGE), FIGHT_STAT(ENABLEOFFSCREENAI)
};

// The names of stats and hexadecimal values become numbers.
static std::string InNumbers(const std::string& words)
{
	std::string text;
	for (const auto& word : SplitBy(words, ' ')) {
		if (word.empty()) continue;
		std::string out = word;
		const size_t end = word.find_first_of("=~");
		if (word.size() > 3 && word[1] == '.' && end != std::string::npos && word[0] != 'g' && word[0] != 'l' && word[0] != 'k') {
			const auto name = fightNames.find(word.substr(2, end - 2));
			if (name == fightNames.end()) {
				fprintf(stderr, "no stat: %s\n", word.c_str());
				Fail(__LINE__);
			}
			out = fmt::format("{}.{}{}{}", word[0], name->second, word[end], std::stoll(word.substr(end + 1), nullptr, 0));
		}
		text += (text.empty() ? "" : " ") + out;
	}
	return text;
}

static std::string WithoutDash(const std::string& text)
{
	return text == "-" ? "" : text;
}

static int64_t FieldNumber(const std::vector<std::string>& fields, size_t i, int64_t otherwise = 0)
{
	return i < fields.size() && !fields[i].empty() ? std::stoll(fields[i], nullptr, 0) : otherwise;
}

static Actor* PersonOf(const Fight& fight, const std::string& letter)
{
	if (letter == "-") return nullptr;
	const auto who = fight.people.find(letter.at(0));
	if (who == fight.people.end()) Fail(__LINE__);
	return who->second;
}

static void ActorField(const Fight& fight, Actor* who, const std::string& name, const std::string& value)
{
	const auto parts = SplitBy(value, ',');
	const auto id = [&](const std::string& letter) {
		const Actor* other = PersonOf(fight, letter);
		return other ? other->GetGlobalID() : 0;
	};
	if (name == "target") {
		who->objects.LastTarget = id(value);
	} else if (name == "hitter") {
		who->objects.LastHitter = id(value);
	} else if (name == "attacker") {
		who->objects.LastAttacker = id(value);
	} else if (name == "cast") {
		// he casts this spell at somebody
		who->objects.LastSpellTarget = id(parts[0]);
		who->SpellResRef = ResRef(parts[1]);
	} else if (name == "turn") {
		// the attacks that are left and those of the round
		who->attackcount = std::stoi(parts[0]);
		who->*Get(RoundAttacks()) = std::stoi(parts[1]);
	} else if (name == "killvar") {
		who->KillVar = ieVariable(value);
	} else if (name == "incvar") {
		who->IncKillVar = ieVariable(value);
	} else if (name == "setvar") {
		who->SetDeathVar = ieByte(std::stoi(value));
	} else if (name == "count") {
		who->IncKillCount = ieByte(std::stoi(value));
	} else if (name == "appear") {
		who->AppearanceFlags = ieDword(std::stoul(value, nullptr, 0));
	} else if (name == "counters") {
		for (size_t i = 0; i < 4; ++i) who->DeathCounters[i] = ieByteSigned(std::stoi(parts[i]));
	} else if (name == "says") {
		// the first verbal constant and how many of them, 7001 and up
		for (int i = 0; i < std::stoi(parts[1]); ++i) who->StrRefs[Verbal(std::stoi(parts[0]) + i)] = ieStrRef(7001 + i);
	} else if (name == "backstab") {
		who->BackstabResRef = ResRef(value);
	} else if (name == "damaged") {
		who->LastDamageType = std::stoi(value, nullptr, 0);
	} else if (name == "flags") {
		who->SetInternalFlag(ieDword(std::stoul(value, nullptr, 0)), BitOp::OR);
	} else if (name == "noflags") {
		who->SetInternalFlag(ieDword(std::stoul(value, nullptr, 0)), BitOp::NAND);
	} else if (name == "talks") {
		auto& handler = core->GetGameControl()->dialoghandler;
		(*handler).*Get(SpeakerOf()) = who->GetGlobalID();
	} else if (name == "action") {
		who->AddAction("Wait(5)");
	} else if (name == "stance") {
		who->SetStance(std::stoi(value));
	} else if (name == "slot") {
		who->InParty = ieByte(std::stoi(value));
	} else if (name == "area") {
		fight.map->RemoveActor(who);
	} else if (name == "modal") {
		(who->*Get(ModalOf())).State = Modal(std::stoi(value));
	} else if (!FlightField(fight, who, name, parts) && !StateField(who, name, parts)) {
		fprintf(stderr, "no field: %s\n", name.c_str());
		Fail(__LINE__);
	}
}

static void GameField(const std::string& name, const std::string& value)
{
	Game* game = core->GetGame();
	const int number = std::stoi(value, nullptr, 0);
	if (name == "Reputation") {
		game->Reputation = number;
	} else if (name == "HOF") {
		game->HOFMode = number;
		UpdateActorConfig();
	} else if (name == "Protagonist") {
		game->protagonist = ProtagonistMode(number);
	} else if (name == "Dialog") {
		core->GetGameControl()->*Get(DialogBits()) |= DF_IN_DIALOG;
	} else if (name == "Unseen") {
		game->GetCurrentArea()->VisibleBitmap.fill(0);
	} else if (name == "Feedback") {
		core->SetFeedbackLevel(number);
	} else if (!StateGame(name, number) && !FlightGame(name, number)) {
		std::string option = name;
		std::replace(option.begin(), option.end(), '_', ' ');
		core->GetDictionary().Set(option, number);
		UpdateActorConfig();
	}
}

static void FightWord(Fight& fight, const std::string& word)
{
	const size_t equals = word.find('=');
	const std::string value = equals == std::string::npos ? "" : word.substr(equals + 1);
	if (word[0] == ':') return GameField(word.substr(1, equals - 1), value);
	if (word[0] == 'e' && word[1] == '=') {
		const auto parts = SplitBy(value, ',');
		fight.effect = std::make_unique<Effect>();
		Effect& fx = *fight.effect;
		fx.Opcode = ieDword(FieldNumber(parts, 0));
		fx.PrimaryType = ieDword(FieldNumber(parts, 1));
		fx.SourceRef = ResRef(parts.size() > 2 ? WithoutDash(parts[2]) : "");
		fx.SpellLevel = ieDword(FieldNumber(parts, 3));
		fx.SavingThrowBonus = ieDword(FieldNumber(parts, 4));
		fx.Resistance = ieDword(FieldNumber(parts, 5));
		if (parts.size() > 6) {
			if (parts[6] == "door") {
				fx.CasterID = fight.map->TMap->GetDoor(size_t(0))->GetGlobalID();
			} else if (parts[6] != "-") {
				fx.CasterID = PersonOf(fight, parts[6])->GetGlobalID();
			}
		}
		return;
	}
	if (word[1] == '.' && (word[0] == 'g' || word[0] == 'l' || word[0] == 'k')) {
		Game* game = core->GetGame();
		auto& variables = word[0] == 'g' ? game->locals : word[0] == 'l' ? fight.map->locals : game->kaputz;
		variables[ieVariable(word.substr(2, equals - 2))] = ieDword(std::stoul(value));
		return;
	}
	const std::string rest = word.substr(2);
	if (word[1] == '+') {
		const auto parts = SplitBy(rest, ',');
		const Point pos(std::stoi(parts[0]), std::stoi(parts[1]));
		Actor* who = parts.size() > 2 ? AddMember(fight.map, pos) : AddCreature(fight.map, "protagon", pos);
		if (parts.size() < 3) Put(who, { { IE_EA, word[0] == 'a' ? EA_PC : EA_ENEMY } });
		fight.people[word[0]] = who;
		return;
	}
	Actor* who = PersonOf(fight, word.substr(0, 1));
	switch (word[1]) {
		case '.': {
			const size_t end = word.find_first_of("=~");
			const int stat = std::stoi(word.substr(2));
			const ieDword number = ieDword(std::stoll(word.substr(end + 1)));
			if (word[end] == '=') who->BaseStats[stat] = number;
			who->Modified[stat] = number;
			break;
		}
		case '!': {
			const auto parts = SplitBy(rest, ',');
			EffectRef ref { parts[0].c_str(), -1 };
			auto fx = EffectQueue::CreateEffect(ref, ieDword(FieldNumber(parts, 1)), ieDword(FieldNumber(parts, 2)), ieWord(FieldNumber(parts, 9, FX_DURATION_INSTANT_PERMANENT)));
			if (!fx) {
				fprintf(stderr, "no effect: %s\n", word.c_str());
				Fail(__LINE__);
			}
			fx->Parameter3 = ieDword(FieldNumber(parts, 3));
			fx->Parameter4 = ieDword(FieldNumber(parts, 4));
			fx->IsVariable = ieWord(FieldNumber(parts, 5));
			fx->Power = ieDword(FieldNumber(parts, 6));
			if (parts.size() > 7) fx->Resource = ResRef(WithoutDash(parts[7]));
			if (parts.size() > 8) fx->SourceRef = ResRef(WithoutDash(parts[8]));
			who->fxqueue.AddEffect(std::move(fx));
			break;
		}
		case '#':
			who->SetSpellState(ieDword(std::stoul(rest)));
			break;
		case '^': {
			const int feat = std::stoi(rest);
			const int stat = IE_FEATS1 + (feat >> 5);
			who->BaseStats[stat] |= 1u << (feat & 31);
			who->Modified[stat] |= 1u << (feat & 31);
			break;
		}
		case '&':
			if (!who->PCStats) who->CreateStats();
			who->PCStats->ExtraSettings[ModalFeat(std::stoi(rest))] = ieDword(std::stoul(value));
			break;
		case '@': {
			const auto parts = SplitBy(rest, '/');
			std::string things = parts[0];
			std::replace(things.begin(), things.end(), ',', ' ');
			WearAndHold(who, things, parts[1], int(FieldNumber(parts, 2)));
			break;
		}
		case '>':
			who->SetOrientation(ClampToOrientation(std::stoi(rest)), false);
			break;
		case '=': {
			const auto parts = SplitBy(rest, ',');
			who->SetPosition(Point(std::stoi(parts[0]), std::stoi(parts[1])), false);
			break;
		}
		case '$':
			who->SetScriptName(ieVariable(rest));
			break;
		case '*':
			who->CreateDerivedStats();
			who->RefreshEffects();
			break;
		case '?':
			(who->*Get(SavesOf())).savingThrow[0] = ieByte(std::stoi(rest));
			for (auto& roll : (who->*Get(SavesOf())).savingThrow) roll = ieByte(std::stoi(rest));
			who->SetInternalFlag(IF_USEDSAVE, BitOp::NAND);
			break;
		case '%':
			ActorField(fight, who, word.substr(2, equals - 2), value);
			break;
		default:
			fprintf(stderr, "no word: %s\n", word.c_str());
			Fail(__LINE__);
	}
}

using Facts = std::vector<std::pair<std::string, std::string>>;

struct Snapshot {
	Actor::stats_t base;
	Actor::stats_t modified;
	Facts facts;
	std::multiset<std::string> pictures;
};

// Opcode, the four parameters, is_variable, power, timing, duration, resource, source, caster and target
static std::string FullEffects(const EffectQueue& queue)
{
	std::string text;
	auto iter = queue.GetFirstEffect();
	while (const Effect* fx = queue.GetNextEffect(iter)) {
		text += fmt::format("{}{}({},{},{},{})v{}p{}t{}d{}r{}s{}c{}", text.empty() ? "" : " ", fx->Opcode, int32_t(fx->Parameter1), int32_t(fx->Parameter2), int32_t(fx->Parameter3), int32_t(fx->Parameter4), int(fx->IsVariable), fx->Power, fx->TimingMode, fx->Duration, Text(fx->Resource),
				    Text(fx->SourceRef), Id(ScriptID(fx->CasterID)));
	}
	return text.empty() ? "-" : text;
}

static Snapshot SnapshotOf(Actor* who)
{
	Snapshot now { who->BaseStats, who->Modified, {}, {} };
	const auto add = [&](const char* key, const std::string& value) { now.facts.emplace_back(key, value); };
	add("effects", FullEffects(who->fxqueue));
	add("flags", fmt::format("{:x}", who->GetInternalFlag()));
	add("stance", fmt::format("{}", int(who->GetStance())));
	add("looks", fmt::format("{}", int(who->GetOrientation())));
	add("at", Str(who->Pos));
	add("area", who->GetCurrentArea() ? "yes" : "no");
	add("dead in", Text(who->*Get(DeadAreaOf())));
	const auto& last = who->objects;
	add("attacker", Id(ScriptID(last.LastAttacker)));
	add("hitter", Id(ScriptID(last.LastHitter)));
	add("killed", Id(ScriptID(last.LastKilled)));
	add("target", Id(ScriptID(last.LastTarget)));
	add("damage", fmt::format("{} {:x}", who->LastDamage, who->LastDamageType));
	add("disrupted", fmt::format("{}", int(who->InterruptCasting)));
	add("attacks", fmt::format("{}/{} {}", who->attackcount, who->*Get(RoundAttacks()), int(who->*Get(SecondRound()))));
	add("left", fmt::format("{}", int(who->usedLeftHand)));
	add("times", fmt::format("{} {} {}", who->Timers.roundStart, who->Timers.nextAttack, who->Timers.lastAttack));
	add("removal", fmt::format("{}", who->Timers.removalTime));
	add("things", InventoryLine(who->inventory));
	add("modal", fmt::format("{}", int((who->*Get(ModalOf())).State)));
	add("backstab", Text(who->BackstabResRef));
	add("queue", QueueOf(who));
	add("wait", fmt::format("{}", who->GetWait()));
	for (const auto& cell : who->vfxQueue) now.pictures.insert(Lower(Text(cell->ResName)));
	if (who->PCStats) {
		const auto& stats = *who->PCStats;
		add("kills", fmt::format("{} {} {} {}", int32_t(stats.BestKilledName), stats.BestKilledXP, stats.KillsTotalXP, stats.KillsTotalCount));
		add("weapons", fmt::format("{}*{}", Text(stats.FavouriteWeapons[0].first), stats.FavouriteWeapons[0].second));
	}
	return now;
}

static Facts GameFacts(const Fight& fight)
{
	const Game* game = core->GetGame();
	Facts facts;
	facts.emplace_back("variables", Variables(game->locals));
	facts.emplace_back("kaputz", Variables(game->kaputz));
	facts.emplace_back("area", Variables(fight.map->locals));
	facts.emplace_back("reputation", fmt::format("{}", int32_t(game->Reputation)));
	facts.emplace_back("fights", fmt::format("{}", int(game->PartyAttack)));
	int fallen = 0;
	for (const auto& pile : fight.map->TMap->GetContainers()) fallen += pile->inventory.GetSlotCount();
	facts.emplace_back("ground", fmt::format("{}", fallen));
	facts.emplace_back("paused", fmt::format("{}", int((core->GetGameControl()->*Get(DialogBits()) & DF_FREEZE_SCRIPTS) != 0)));
	return facts;
}

static std::string ChangedFacts(const Facts& before, const Facts& after)
{
	std::string text;
	for (const auto& fact : after) {
		const auto old = std::find_if(before.begin(), before.end(), [&](const auto& one) { return one.first == fact.first; });
		if (old == before.end() || old->second != fact.second) text += fmt::format("{}{} {}", text.empty() ? "" : "; ", fact.first, fact.second);
	}
	return text;
}

// The damage, to hit and armor class for the step "values"
static std::string ValuesOf(Actor* who, Actor* target, int type, ieDword flags)
{
	std::string text = fmt::format("defense {}", target->GetDefense(type, flags, who));
	for (const bool left : { false, true }) {
		int tohit = 0;
		int damage = 0;
		int speed = 0;
		int critical = 0;
		int style = 0;
		const bool possible = who->GetCombatDetails(tohit, left, damage, speed, critical, style, target);
		const ToHitStats& hit = who->ToHit;
		text += fmt::format(" hand {},{},{},{},{},{} parts {},{},{},{},{},{} profs {}", int(possible), tohit, damage, speed, critical, style, hit.GetWeaponBonus(), hit.GetArmorBonus(), hit.GetShieldBonus(), hit.GetAbilityBonus(), hit.GetProficiencyBonus(), hit.GetGenericBonus(),
				    who->weaponInfo[left && who->IsDualWielding()].profdmgbon);
	}
	int armor = 0;
	int shield = 0;
	who->GetArmorSkillPenalty(1, armor, shield);
	return fmt::format("{} strength {} penalty {},{} race {} behind {} near {} unseen {}", text, who->WeaponDamageBonus(who->weaponInfo[0]), armor, shield, who->GetRacialEnemyBonus(target), int(who->IsBehind(target)), int(WithinPersonalRange(target, who, 2)), int(target->IsInvisibleTo(who, 7)));
}

static std::string StepResult(Fight& fight, const std::string& step)
{
	const auto parts = SplitBy(step, ':');
	const std::string& name = parts[0];
	const auto number = [&](size_t i) { return FieldNumber(parts, i); };
	Game* game = core->GetGame();
	if (name == "tick") {
		game->GameTime += ieDword(number(1));
		return "-";
	}
	std::string answer;
	if (CastStep(fight, parts, answer)) return answer;
	Actor* who = PersonOf(fight, parts.at(1));
	const auto other = [&](size_t i) { return i < parts.size() ? PersonOf(fight, parts[i]) : nullptr; };
	if (name == "values") return ValuesOf(who, other(2), int(number(3)), ieDword(number(4)));
	if (name == "attack" || name == "left") {
		// the first of the round or the one of the other hand, without waiting
		const bool left = name == "left";
		who->objects.LastTarget = other(2)->GetGlobalID();
		who->attackcount = left ? (third ? 1 : 3) : 4;
		who->*Get(RoundAttacks()) = 4;
		who->Timers.roundStart = who->Timers.nextAttack = ++game->GameTime;
		who->Timers.lastAttack = 0;
		who->PerformAttack(game->GameTime);
		return "-";
	}
	if (name == "perform") {
		who->PerformAttack(++game->GameTime);
		return "-";
	}
	if (name == "hits") {
		// damage, critical, the hand
		int damage = int(number(3));
		bool critical = number(4) != 0;
		who->usedLeftHand = number(5) != 0;
		who->ModifyWeaponDamage(who->weaponInfo[who->usedLeftHand], other(2), damage, critical);
		return fmt::format("{} {}", damage, int(critical));
	}
	if (name == "save") return fmt::format("{}", int(who->GetSavingThrow(ieDword(number(2)), int(number(3)), fight.effect.get())));
	if (name == "damage") {
		// amount, type, hitter, way, critical, flags of the save, special flags
		return fmt::format("{}", who->Damage(int(number(2)), int(number(3)), other(4), int(number(5)), int(number(6)), int(number(7)), int(number(8))));
	}
	if (name == "die") {
		who->Die(other(2), number(3) == 0);
		return "-";
	}
	if (name == "check") return fmt::format("{}", int(who->CheckOnDeath()));
	if (name == "lies") {
		// what the next ticks do: the script ran once and the animation of the death ended
		who->SetInternalFlag(IF_JUSTDIED, BitOp::NAND);
		who->SetStance(IE_ANI_TWITCH);
		return "-";
	}
	if (name == "refresh") {
		who->RefreshEffects();
		return "-";
	}
	if (name == "raise") {
		who->Resurrect(Point(int(number(2)), int(number(3))));
		return "-";
	}
	if (name == "destroy") {
		who->DestroySelf();
		return "-";
	}
	if (name == "reset") {
		who->ResetState();
		return "-";
	}
	if (name == "stop") {
		who->StopAttack();
		return "-";
	}
	if (StateStep(fight, who, parts, answer)) return answer;
	fprintf(stderr, "no step: %s\n", step.c_str());
	Fail(__LINE__);
	return "";
}

// "ends" is for steps that end the program: then the answer is how it ends (EndOf), and nothing else is done
static void FightStep(Section& s, Fight& fight, const std::string& step, bool ends)
{
	if (ends) return s.Line("{} = {}", step, EndOf([&] { StepResult(fight, step); }));
	if (FlightStep(s, fight, step)) return;
	std::map<char, Snapshot> before;
	for (const auto& one : fight.people) before.emplace(one.first, SnapshotOf(one.second));
	const Facts game = GameFacts(fight);
	const auto there = fight.map->GetAllActors();
	std::string text = StepResult(fight, step);
	const int draws = Draws();
	std::string changes;
	for (const auto& one : fight.people) {
		const Snapshot& old = before.at(one.first);
		const Snapshot now = SnapshotOf(one.second);
		std::string own;
		if (old.base != now.base) own += "base " + Changed(old.base, now.base);
		if (old.modified != now.modified) own += (own.empty() ? "" : "; ") + ("now " + Changed(old.modified, now.modified));
		const std::string facts = ChangedFacts(old.facts, now.facts);
		if (!facts.empty()) own += (own.empty() ? "" : "; ") + facts;
		std::string pictures;
		for (auto name = now.pictures.begin(); name != now.pictures.end(); name = now.pictures.upper_bound(*name)) {
			for (size_t i = old.pictures.count(*name); i < now.pictures.count(*name); ++i) pictures += " " + *name;
		}
		if (!pictures.empty()) own += (own.empty() ? "" : "; ") + ("pictures" + pictures);
		const std::string triggers = Triggers(one.second);
		if (triggers != "-") own += (own.empty() ? "" : "; ") + ("triggers " + triggers);
		one.second->ClearTriggers();
		if (!own.empty()) changes += fmt::format(" {}[{}]", one.first, own);
	}
	const std::string facts = ChangedFacts(game, GameFacts(fight));
	if (!facts.empty()) changes += fmt::format(" game[{}]", facts);
	for (const Actor* who : fight.map->GetAllActors()) {
		if (std::find(there.begin(), there.end(), who) != there.end()) continue;
		changes += fmt::format(" new[{} {} at {} stance {} flags {:x} looks like {:x} gold {} hit points {} effects {}]", Id(who), Text(who->GetScriptName()), Str(who->Pos), int(who->GetStance()), who->GetInternalFlag(), who->BaseStats[IE_ANIMATION_ID], who->BaseStats[IE_GOLD],
				       int32_t(who->BaseStats[IE_HITPOINTS]), FullEffects(who->fxqueue));
	}
	const auto shown = [&](const Projectile& pro, const char* where) {
		changes += fmt::format(" {}[{} {} to {} by {} shake {} timeless {} effects {}]", where, Text(pro.GetName()), pro.GetType(), Id(ScriptID(pro.*Get(ProjectileTarget()))), Id(ScriptID(pro.GetCaster())), pro.Shake, int(bool(pro.travelData.flags & TravelData::PTF_TIMELESS)), FullEffects(pro.GetEffects()));
	};
	for (const auto& one : fight.people) {
		auto& waiting = one.second->*Get(AttackProjectile());
		if (waiting) shown(*waiting, "waits");
		waiting.reset();
	}
	auto& flying = fight.map->*Get(ProjectilesOf());
	for (const auto& pro : flying) shown(*pro, "flies");
	flying.clear();
	s.Line("{} = {} |{} draws {}{}", step, text, changes, draws, Events());
	// what was written before a crash
	fflush(s.file.f);
}

struct FightGroup {
	std::string game;
	std::string folder;
	std::string start;
	// "words | steps"
	std::vector<std::string> cases;
};

// "base": the folder of the group is in tests/resources/<base>
static std::vector<std::string> FightFolders(const std::string& base, const std::string& folder)
{
	std::vector<std::string> parts { "gemrb/tests/resources/" + base };
	if (folder != "-") parts.push_back(parts[0] + "/" + folder);
	return parts;
}

static Files CombatFiles(const std::string& folder, const std::string& base = "combat")
{
	Files files;
	for (const auto& part : FightFolders(base, folder)) {
		for (const char* end : { ".2da", ".ids", ".itm", ".spl", ".eff", ".ini", ".bam", ".pro", ".are", ".vef", ".vvc" }) {
			for (const auto& path : FilesIn(part, end)) files[path.substr(path.rfind('/') + 1)] = ReadAll(RepoPath(path));
		}
	}
	return files;
}

// Whether a line is asked for by the number of another one in the game (vcremap.2da), which the port has from stage 8 on. WorldVectorsState.h has cases for it.
static bool IsRenumbered(const std::string& game, const std::string& words)
{
	const size_t says = words.find("%says=");
	if (says == std::string::npos) return false;
	return game == "how" || game == "iwd2" || (game != "bg2" && words[says + 6] == '6');
}

static void Fights(Section& s, const std::vector<FightGroup>& groups, bool ends = false, const std::string& base = "combat")
{
	for (const FightGroup& group : groups) {
		if (base == "state") ForgetLetters();
		InGame(group.game, CombatFiles(group.folder, base), [&](Map* map) {
			for (const auto& part : FightFolders(base, group.folder)) {
				if (DirExists(RepoPath(part + "/voices"))) gamedata->AddSource(RepoPath(part + "/voices"), "Voices", PLUGIN_RESOURCE_DIRECTORY);
			}
			// here, because loading it in a child sometimes never ended
			if (std::any_of(group.cases.begin(), group.cases.end(), [](const std::string& one) { return one.find("%elsewhere") != std::string::npos; })) Isolate(core->GetGame()->GetMap(ResRef("ar0110"), false));
			const std::string start = InNumbers(group.start);
			s.Line("== {} {} | {}", group.game, group.folder, start);
			int number = 0;
			for (const std::string& one : group.cases) {
				if (base == "combat" && IsRenumbered(group.game, one)) continue;
				++number;
				const size_t bar = one.find('|');
				const std::string words = InNumbers(one.substr(0, bar));
				s.Line("> {}", words);
				InChild([&] {
					Fight fight;
					fight.map = map;
					for (const auto& word : SplitBy(start + " " + words, ' ')) {
						if (!word.empty()) FightWord(fight, word);
					}
					Events();
					for (const auto& who : fight.people) who.second->ClearTriggers();
					Seed(number);
					for (const auto& step : SplitBy(one.substr(bar + 1), ' ')) {
						if (step.empty()) continue;
						const size_t star = step.find('*');
						const int times = star == std::string::npos ? 1 : std::stoi(step.substr(star + 1));
						for (int i = 0; i < times; ++i) FightStep(s, fight, step.substr(0, star), ends);
					}
				});
			}
		});
	}
}

static std::vector<std::string> Both(std::vector<std::string> first, const std::vector<std::string>& second)
{
	first.insert(first.end(), second.begin(), second.end());
	return first;
}

// The same steps after each of the words
static std::vector<std::string> Each(const std::vector<std::string>& words, const std::string& steps)
{
	std::vector<std::string> cases;
	for (const auto& one : words) cases.push_back(one + " | " + steps);
	return cases;
}

static const std::string twoPeople = "a+600,900 t+620,900 a>12 t>4 a@w0:wsword/w0 t@w0:wdagger/w0";

// ---- T680 ----

// "values": attacker, target, damage type of the header, flags. "hits": attacker, target, damage, critical, hand
static void AttackBonuses(Section& s, const std::string& game)
{
	const std::string steps = "values:a:t:3:1 hits:a:t:10:0:0 hits:a:t:10:1:0";
	const std::vector<std::string> all = Each({
							  "",
							  "t.RACE=3 a!ToHitVsCreature,3,4,5",
							  "t.RACE=2 a!ToHitVsCreature,3,4,5",
							  "a!ToHitVsCreature,0,4,3",
							  "t.RACE=3 a!ToHitVsCreature,3,4",
							  "t.EA=255 a!ToHitVsCreature,255,2,4",
							  "t.GENERAL=4 a!ToHitVsCreature,4,3,4",
							  "t.SPECIFIC=7 a!ToHitVsCreature,7,6,4",
							  "t.SEX=2 a!ToHitVsCreature,2,7,-3",
							  "t.ALIGNMENT=0x33 a!ToHitVsCreature,51,8,4",
							  "t.ALIGNMENT=0x33 a!ToHitVsCreature,3,8,4",
							  "t.FACTION=9 a!ToHitVsCreature,9,0,1 t.TEAM=8 a!ToHitVsCreature,8,1,2",
							  "t.CLASS=2 a!ToHitVsCreature,2,5,4",
							  "a!ToHitVsCreature,5,10,4",
							  "t.RACE=3 a!ToHitVsCreature,3,4,5 a!ToHitVsCreature,0,0,2 a!ToHitVsCreature,2,4,7",
							  "t.RACE=3 a!ToHitVsCreature,3,4,5,0,0,0,-,-,12",
							  "a.LUCK=3 a.DAMAGEBONUS=-4 a.HITBONUS=2",
							  "a@-/- t@-/-",
							  "t@-/-",
							  "a@-/-",
							  "t@w0:wdart/w0",
							  "a@w0:wdart/w0 t@w0:wdart/w0",
							  "a@w0:wdagger/w0 a.STR=10 a.DEX=20",
							  "a@w0:wdagger/w0 a^71 a.STR=10 a.DEX=20",
							  "a@w0:wdagger/w0 a^71 a.STR=22 a.DEX=10",
							  "a@w0:cstiff/w0 a^71 a.STR=10 a.DEX=20",
							  "a@w0:wsword/w0 a^71 a.STR=10 a.DEX=20",
							  "t@w0:wdagger,a:warmor/w0 t*",
							  "a@w0:wsword,s0:wdagger/w0 a.HITBONUSLEFT=1 a.HITBONUSRIGHT=2 a.DAMAGEBONUSLEFT=3 a.DAMAGEBONUSRIGHT=4 a%turn=3,4",
							  "a@w0:wtwohan/w0 a.STR=18",
							  "t!Protection:Weapons,1,0",
							  "t!Protection:Weapons,0,0",
						  },
						  steps);
	// a bonus of the armor class makes the target harder to hit; IWD2 has it the wrong way (D916)
	const std::vector<std::string> armor = Each({
							    "a.RACE=3 t!ACVsCreatureType,3,4,5",
							    "a.RACE=2 t!ACVsCreatureType,3,4,5",
							    "a.RACE=3 t!ACVsCreatureType,3,4 a.HITBONUS=3",
						    },
						    steps);
	const std::vector<std::string> older = Each({
							    "a.CLASS=12 a.LEVEL=9 a.HATEDRACE=5 t.RACE=5",
							    "a.CLASS=12 a.LEVEL=9 a.HATEDRACE=5 t.RACE=4",
							    "a.CLASS=2 a.HATEDRACE=5 t.RACE=5",
							    "a.PROFICIENCYLONGSWORD=1",
							    "a.PROFICIENCYLONGSWORD=2",
							    "a.PROFICIENCYLONGSWORD=5",
							    "a@m:wsword/m",
							    "a@w0:wsword,s0:wdagger/w0 a.PROFICIENCY2WEAPON=2",
							    "a@w0:wsword/w0 a.PROFICIENCYSINGLEWEAPON=2 t.PROFICIENCYSINGLEWEAPON=2",
							    "a@w0:wtwohan/w0 a.PROFICIENCY2HANDED=2",
							    "a@w0:wsword,s0:wshield/w0 a.PROFICIENCYSWORDANDSHIELD=2",
							    "t.DEX=18 t* a.STATE_ID=16 a.BACKSTABDAMAGEMULTIPLIER=3",
							    "t.DEX=18 t* a.STATE_ID=16 a.BACKSTABDAMAGEMULTIPLIER=1",
							    "t.DEX=18 t* a.STATE_ID=16 a.BACKSTABDAMAGEMULTIPLIER=3 t.SEEINVISIBLE=1",
						    },
						    steps);
	std::vector<FightGroup> groups;
	if (game == "bg2") {
		groups.push_back({ "bg2", "-", twoPeople, Both(Both(all, armor), older) });
		// the enhanced edition has effects for the enchantment
		groups.push_back({ "bg2ee", "ee", "a+600,900 t+620,900 a>12 t>4 a@w0:wsword,s0:wdagger/w0 t@w0:wdagger/w0 t!Protection:Weapons,2,0", Each({
															    "",
															    "t.RACE=3 a!EnchantmentVsCreatureType,3,4,3,0,4",
															    "t.RACE=2 a!EnchantmentVsCreatureType,3,4,3,0,4",
															    "t.RACE=3 a!EnchantmentVsCreatureType,3,4,3,20,4",
															    "t.RACE=3 a!EnchantmentVsCreatureType,3,4,3,5,4",
															    "t.RACE=3 a!EnchantmentVsCreatureType,3,4,0,0,4,0,-,wsword",
															    "t.RACE=3 a!EnchantmentVsCreatureType,3,4,0,0,4,0,-,wdagger",
															    "t.RACE=3 a!EnchantmentVsCreatureType,3,4,1,0,4",
															    "t.RACE=3 a!EnchantmentVsCreatureType,3,4,2,0,4",
															    "t.ALIGNMENT=0x33 a!EnchantmentVsCreatureType,3,8,3,0,4",
															    "t.EA=255 a!EnchantmentVsCreatureType,255,2,3,0,4",
															    "t.CLASS=2 a!EnchantmentVsCreatureType,2,5,3,0,4",
															    "t.GENERAL=1 t.STATE_ID=2048 a!EnchantmentVsCreatureType,3,3,3,0,4",
															    "a!EnchantmentBonus,3,0,0,0,3",
															    "a!EnchantmentBonus,2,1,0,0,3",
															    "a!EnchantmentBonus,2,2,0,0,3",
															    "a!EnchantmentBonus,2,3,0,0,3",
															    "a!EnchantmentBonus,2,4,0,0,3",
															    "a!EnchantmentBonus,2,5,0,0,3",
															    "a!EnchantmentBonus,2,6,0,0,3",
															    "a!EnchantmentBonus,2,7,0,0,3",
															    "a!EnchantmentBonus,2,8,0,0,3",
															    "a!EnchantmentBonus,2,9,0,0,3",
															    "a!EnchantmentBonus,2,10,0,0,3",
															    "a!EnchantmentBonus,2,11,0,0,3",
															    "a!EnchantmentBonus,2,12,0,0,3",
															    "a!EnchantmentBonus,3,0,0,20,3",
															    "a!EnchantmentBonus,3,0,0,16,3",
															    "a!EnchantmentBonus,3,0,0,0,1",
															    "a!EnchantmentBonus,3,0,0,0,2",
															    "a!EnchantmentBonus,3,0,0,0,0,0,-,wsword",
														    },
														    "hits:a:t:10:0:0 hits:a:t:10:0:1") });
		groups.push_back({ "bg2ee", "ee", twoPeople, Each({
									"t!Protection:Weapons,2,0 a@w0:csilver/w0",
									"t!Protection:Weapons,2,0 a@w0:wtwohan/w0 a!EnchantmentBonus,3,6,0,0,3",
									"t!Protection:Weapons,2,0 a@w0:wtwohan/w0 a!EnchantmentBonus,3,8,0,0,3",
									"t!Protection:Weapons,2,0 a@w0:wcursed/w0 a!EnchantmentBonus,3,8,0,0,3",
									"t!Protection:Weapons,2,0 a@w0:wcursed/w0 a!EnchantmentBonus,3,9,0,0,3",
									"t!Protection:Weapons,4,0 a@w0:csilver/w0 a!EnchantmentBonus,2,3,0,0,3",
									"t!Protection:Weapons,4,0 a@w0:csilver/w0 a!EnchantmentBonus,2,4,0,0,3",
									"t!Protection:Weapons,4,0 a@w0:csilver/w0 a!EnchantmentBonus,2,1,0,0,3",
								},
								"hits:a:t:10:0:0") });
	} else if (game == "how") {
		groups.push_back({ "how", "-", twoPeople, Both(Both(all, armor), older) });
	} else if (game == "pst") {
		groups.push_back({ "pst", "-", twoPeople, Both(all, Each({
									      "a.STATE_ID=65536",
									      "a.GENERAL=4",
									      "a.GENERAL=4 g.Dead_Truce=1",
									      "a.GENERAL=1 g.Dead_Truce=1",
									      "a.RACE=53",
									      "a.RACE=53 m+700,1000,p m@b0:NTOKEN/-",
									      "a.RACE=55 m+700,1000,p m@b0:NTOKEN/-",
									      "a.RACE=56 m+700,1000,p m@b0:NTOKEN/-",
									      "a.RACE=52 m+700,1000,p m@b0:NTOKEN/-",
								      },
								      steps)) });
	} else {
		// all stars are there, as the armor of the stage before; the feats of the numbers: 1 ambidexterity, 47 precise shot, 69 two weapons, 71 finesse
		groups.push_back({ "iwd2", "-", twoPeople, Both(all, Each({
									       "a.LEVELRANGER=6 a.HATEDRACE=5 t.RACE=5",
									       "a.LEVELRANGER=11 a.HATEDRACE=1 a.HATEDRACE2=5 t.RACE=5",
									       "a.LEVELRANGER=11 a.HATEDRACE=1 a.HATEDRACE2=6 t.RACE=5",
									       "a.HATEDRACE=5 t.RACE=5",
									       "a#90",
									       "a@w0:wsword,s0:wdagger/w0 a^1",
									       "a@w0:wsword,s0:wdagger/w0 a^70",
									       "a@w0:wsword,s0:wdagger/w0 a^1 a^70",
									       "a@w0:wsword,s0:cstiff/w0 a^1 a^70",
									       "a@w0:wsword,s0:wdagger/w0 a.LEVELRANGER=3",
									       "a@w0:wsword,s0:wdagger,a:warmor/w0 a.LEVELRANGER=3",
									       "a&3=5",
									       "a&4=5",
									       "a&3=5 a&4=4 a@-/-",
									       "a@w0:wbow,q0:warrow*20/q0",
									       "a@w0:wbow,q0:warrow*20/q0 a^48",
									       "a@w0:wbow,q0:warrow*20/q0 t=700,900",
									       "a@w0:wbow,q0:warrow*20/q0 a^48 t=700,900",
									       "a@w0:wbow,q0:warrow*20/q0 a#88 a%turn=4,4",
									       "a@w0:wbow,q0:warrow*20/q0 a#88 a%turn=3,4",
									       "a@w0:wbow,q0:warrow*20/q0 a#88 a%turn=2,4",
									       "a@w0:wbow,q0:warrow*20/q0 a#88 a%turn=1,2",
									       "a@w0:wbow,q0:warrow*20/q0 a%turn=3,4",
									       "a#88 a%turn=3,4",
									       "t.DEX=18 t* a.STATE_ID=16",
									       "t.DEX=18 t* a.STATE_ID=16 t.UNCANNY_DODGE=256",
									       "t.DEX=18 t* a.STATE_ID=16 a.MC_FLAGS=0x8000",
									       "t.STATE_ID=16",
									       "t.STATE_ID=0x400000",
									       "t#20",
								       },
								       steps)) });
	}
	Fights(s, groups);
}

// ---- T681 ----

static const std::string hits = " a.HITBONUS=50 ";
static const std::string misses = " a.HITBONUS=-50 ";
static const std::string criticals = " a.HITBONUS=50 a.CRITICALHITBONUS=30 ";
static const std::string fumbles = " a.LUCK=-30 ";

static void SpecialAttacks(Section& s, const std::string& game)
{
	std::vector<std::string> all {
		hits + "a.AVATARREMOVAL=1 | attack:a:t",
		hits + "a.STATE_ID=2 | attack:a:t left:a:t",
		hits + "a.STATE_ID=16 | attack:a:t",
		hits + "a.STATE_ID=8 | attack:a:t",
		hits + "t.ETHEREALNESS=36 | attack:a:t*4",
		hits + "a.ETHEREALNESS=0x3200 | attack:a:t*4",
		hits + "a.ETHEREALNESS=0x3200 a^6 | attack:a:t*6",
		misses + "| attack:a:t*2",
		misses + "t.STATE_ID=8 | attack:a:t",
		misses + "t.STATE_ID=1 | attack:a:t",
		misses + "t.HELD=1 | attack:a:t",
		misses + "t.CASTERHOLD=1 | attack:a:t",
		hits + "a@w0:wtwohan/w0 | attack:a:t",
		hits + "a@w0:wtwohan/w0 t.MC_FLAGS=0x2000 | attack:a:t*2",
		hits + "t.MC_FLAGS=0x20000 | attack:a:t",
		criticals + "| attack:a:t*2",
		criticals + "a@w0:wcursed/w0 | attack:a:t",
		criticals + "a^14 a.BACKSTABDAMAGEMULTIPLIER=1 | attack:a:t",
		criticals + "a.SPECFLAGS=2 | attack:a:t",
		criticals + "t.STATE_ID=0x8000 | attack:a:t",
		criticals + "a%says=65,3 :Subtitles=1 | attack:a:t",
		criticals + ":Dialog=1 | attack:a:t",
		criticals + ":Feedback=0 | attack:a:t",
		fumbles + "| attack:a:t*3",
		fumbles + "a%says=66,1 :Subtitles=1 | attack:a:t*2",
		fumbles + ":Dialog=1 | attack:a:t",
		hits + "a@w0:wbow,q0:warrow*20/q0 | attack:a:t*2",
		misses + "a@w0:wbow,q0:warrow*20/q0 | attack:a:t*2",
		fumbles + "a@w0:wbow,q0:warrow*20/q0 | attack:a:t*2",
		criticals + "a@w0:wdart*2/w0 | attack:a:t*3",
		hits + "a@w0:wsword,s0:wdagger/w0 | attack:a:t left:a:t",
		hits + "t=1100,900 | attack:a:t",
		hits + "a%flags=0x100000 | attack:a:t",
		hits + "a%target=t a%turn=0,0 | perform:a*8",
		hits + "a%target=- a%turn=2,2 | perform:a",
		hits + "t!Protection:Weapons,3,0 | attack:a:t",
		"a%target=t a%turn=2,2 | stop:a reset:a",
		"a.STATE_ID=16 a#20 | reset:a",
	};
	// members: a pause for each reason, the shaking, the favourite weapon
	std::vector<std::string> party {
		hits + "| attack:a:t*2",
		hits + "a@w0:wsword,s0:wdagger/w0 | attack:a:t left:a:t",
		criticals + "| attack:a:t",
		criticals + ":Critical_Hit_Screen_Shake=0 | attack:a:t",
		hits + "a.EA=6 | attack:a:t",
		hits + "t!Protection:Weapons,3,0 :Auto_Pause_State=1 | attack:a:t",
		hits + "t!Protection:Weapons,3,0 a.EA=2 a.STATE_ID=0x20 | attack:a:t",
		hits + ":Auto_Pause_State=64 | perform:a",
		hits + ":Auto_Pause_State=32 | stop:a",
		hits + "a%says=14,1 a%says=15,1 a%says=16,1 :Subtitles=1 a.STATE_ID=0x1000 | attack:a:t",
	};
	const std::string partyStart = "a+600,900,p t+620,900 a>12 t>4 a@w0:wsword/w0 t@w0:wdagger/w0";
	// the victims are members
	const std::vector<std::string> victims {
		hits + "| attack:a:t",
		criticals + "| attack:a:t",
		hits + ":Auto_Pause_State=2 | attack:a:t",
		hits + ":Auto_Pause_State=2 :Auto_Pause_Center=1 | attack:a:t",
		hits + "a.EA=2 t.EA=2 | attack:a:t",
	};
	const std::string victimStart = "a+600,900 t+620,900,p a.EA=255 a>12 t>4 a@w0:wsword/w0 t@w0:wdagger/w0";
	if (game == "how" || game == "iwd2") {
		all = Both(all, {
					  hits + "t.EXTSTATE_ID=32 t!EyeOfTheSword | attack:a:t*2",
					  criticals + "t.EXTSTATE_ID=32 t!EyeOfTheSword | attack:a:t",
					  fumbles + "t.EXTSTATE_ID=32 t!EyeOfTheSword | attack:a:t",
				  });
	}
	if (game != "pst") all.push_back(criticals + "t@w0:wdagger,h:chelmet/w0 | attack:a:t");
	if (game == "iwd2") {
		all.push_back(hits + "a#91 a!SmiteEvil,1 | attack:a:t");
		all.push_back(hits + "a!SmiteEvil,1 | attack:a:t");
	}
	if (game == "pst") all.push_back(criticals + "a.SPECIFIC=4 | attack:a:t");
	if (game == "bg1" || game == "bg2") {
		all = Both(all, {
					  hits + "a!PuppetMarker,0,1 a.STATE_ID=16 | attack:a:t",
					  hits + "a!PuppetMarker,0,2 | attack:a:t",
					  hits + "a!PuppetMarker,0,3 | attack:a:t",
					  hits + "a!SetMeleeEffect,0,0,0,0,0,3,cmelee | attack:a:t*2",
					  hits + "a!SetMeleeEffect,0,0,0,0,0,0,cmelee | attack:a:t*2",
					  hits + "a!SetMeleeEffect,0,0,0,0,0,3,nofile | attack:a:t*2",
					  hits + "a!SetMeleeEffect,0,4,0,0,0,3,cmelee | attack:a:t*2",
					  hits + "a!SetRangedEffect,0,0,0,0,0,3,cmelee | attack:a:t*2",
					  hits + "a!SetRangedEffect,0,0,0,0,0,3,cmelee a!SetMeleeEffect,0,0,0,0,0,2,cmelee a@w0:wbow,q0:warrow*20/q0 | attack:a:t*2",
				  });
	}
	if (game == "bg2") {
		// monks, that BG1 does not have
		all.push_back(hits + "a!SetMeleeEffect,0,4,0,0,0,3,cmelee a@-/- a.CLASS=20 a.LEVEL=5 | attack:a:t*2");
		all.push_back(hits + "a!SetMeleeEffect,0,0,0,0,0,3,cmelee a@-/- a.CLASS=20 a.LEVEL=5 | attack:a:t*2");
	}
	if (game == "bg1") {
		// one of ten breaks, but only for members
		all.push_back(fumbles + "a@w0:cbreak,w1:wdagger/w0 | attack:a:t*12");
		party.push_back(fumbles + "a@w0:cbreak,w1:wdagger/w0 | attack:a:t*25");
		party.push_back(fumbles + "| attack:a:t*12");
	}
	std::vector<FightGroup> groups { { game, "-", twoPeople, all }, { game, "-", partyStart, party }, { game, "-", victimStart, victims } };
	if (game == "bg2") {
		const std::string onHit = criticals + "a!CastSpellOnCriticalHit,0,";
		const std::string onMiss = " a!CriticalMissModifier,30 a!CastSpellOnCriticalMiss,0,";
		const std::string spell = ",0,spwi101,";
		std::vector<std::string> ee;
		for (const std::string& start : { onHit, onMiss }) {
			for (const char* one : { "0,0,0,0", "1,0,0,0", "0,20,0,0", "0,16,0,0", "0,0,0,1", "0,0,0,2", "0,0,0,3" }) ee.push_back(start + one + spell + "wdagger | attack:a:t");
			ee.push_back(start + "1,0,0,0" + spell + "wsword | attack:a:t");
			for (const char* kind : { "1", "2" }) ee.push_back(start + "0,0,0," + kind + spell + "- a@w0:wbow,q0:warrow*20/q0 | attack:a:t");
		}
		ee = Both(ee, {
					" a!CriticalMissModifier,5 | attack:a:t*8",
					" a!CriticalMissModifier,30,1,0,0,0,0,-,wdagger | attack:a:t*2",
				});
		groups.push_back({ "bg2ee", "ee", twoPeople, ee });
	}
	Fights(s, groups);
}

// ---- T682 ----

static void SneakAttacks(Section& s, const std::string& game)
{
	const std::string steps = "hits:a:t:10:0:0 hits:a:t:10:1:0";
	const std::string three = " a.BACKSTABDAMAGEMULTIPLIER=3 ";
	const std::string start = "a+600,900 t+620,900 a@w0:wdagger/w0 t@w0:wdagger/w0 t>12 ";
	std::vector<std::string> plain {
		"",
		three,
		three + "a.ALWAYSBACKSTAB=1",
		three + "a.ALWAYSBACKSTAB=2",
		three + "a.ALWAYSBACKSTAB=4",
		three + "a.ALWAYSBACKSTAB=6",
		three + "a.ALWAYSBACKSTAB=1 t>4",
		three + "a.ALWAYSBACKSTAB=1 t.DISABLEBACKSTAB=1",
		three + "a.ALWAYSBACKSTAB=1 t.DISABLEBACKSTAB=1 :Feedback=0",
		three + "a.ALWAYSBACKSTAB=1 a@w0:cclumsy/w0",
		three + "a.ALWAYSBACKSTAB=1 a@w0:wsword/w0",
		three + "a.ALWAYSBACKSTAB=1 :Feedback=0",
		three + "a.ALWAYSBACKSTAB=1 a.STR=20",
		three + "a.ALWAYSBACKSTAB=1 t!Protection:Weapons,0,0",
		three + "a.ALWAYSBACKSTAB=1 a%backstab=spwi101 a.CLASS=4 a.LEVEL=9 a.XP=100000",
		"a.BACKSTABDAMAGEMULTIPLIER=1 a.ALWAYSBACKSTAB=1",
		"a.BACKSTABDAMAGEMULTIPLIER=2 a.ALWAYSBACKSTAB=1",
		"a.BACKSTABDAMAGEMULTIPLIER=6 a.ALWAYSBACKSTAB=1",
		"a.BACKSTABDAMAGEMULTIPLIER=7 a.ALWAYSBACKSTAB=1",
		"a.BACKSTABDAMAGEMULTIPLIER=9 a.ALWAYSBACKSTAB=1",
		"a.BACKSTABDAMAGEMULTIPLIER=10 a.ALWAYSBACKSTAB=1",
	};
	const std::string option = " :3E_Thief_Sneak_Attack=1 a%backstab=spwi101 " + three;
	// with the option C++ asks for a spell "*" if there is no other (D919)
	const std::vector<std::string> prefers {
		option + "a.CLASS=4 a.LEVEL=1",
		option + "a.CLASS=4 a.LEVEL=9",
		option + "a.CLASS=4 a.LEVEL=20 t.LUCK=1",
		option + "a.CLASS=4 a.LEVEL=9 a.LUCK=2",
		option + "a.CLASS=2 a.LEVEL=9",
		option + "a.CLASS=4 a.LEVEL=9 a.BACKSTABDAMAGEMULTIPLIER=1",
	};
	std::vector<FightGroup> groups;
	if (game == "iwd2") {
		const std::string sneaky = " a.BACKSTABDAMAGEMULTIPLIER=5 ";
		// feat 11 is the crippling strike
		groups.push_back({ "iwd2", "-", start + "t.DISABLEBACKSTAB=1", Each({
											       "",
											       sneaky + "t>12",
											       sneaky + "t>10",
											       sneaky + "t>14",
											       sneaky + "t>9",
											       sneaky + "t>15",
											       sneaky + "t>4",
											       sneaky + "t>4 a.STATE_ID=16",
											       sneaky + "t>4 a.ALWAYSBACKSTAB=1",
											       sneaky + "t>4 t.STATE_ID=8",
											       sneaky + "t>4 t.HELD=1",
											       sneaky + "t.LUCK=1 a.LUCK=2",
											       sneaky + "a@w0:cclumsy/w0",
											       sneaky + "a@w0:cclumsy/w0 :Feedback=0",
											       sneaky + ":Feedback=0",
											       sneaky + "a#87",
											       sneaky + "a#86",
											       sneaky + "a%backstab=spwi101",
											       sneaky + "a%backstab=spwi101 a^11",
											       sneaky + "a^11",
										       },
										       "hits:a:t:10:0:0 hits:a:t:10:1:0") });
		// these work once in C++ (D920)
		groups.push_back({ "iwd2", "-", start + "t.DISABLEBACKSTAB=1", Each({
											       sneaky + "a%backstab=spwi101 a#87",
											       sneaky + "a%backstab=spwi101 a#86",
											       sneaky + "a%backstab=spwi101 a#86 a#87",
											       sneaky + "a%backstab=spwi101 a#86 a^11",
											       sneaky + "a%backstab=spwi101 a#86 :EnableRollFeedback=1",
											       sneaky + "a%backstab=spwi101 a#87 :EnableRollFeedback=1",
											       " a.BACKSTABDAMAGEMULTIPLIER=2 a%backstab=spwi101 a#87",
										       },
										       "hits:a:t:10:0:0") });
	} else {
		if (game == "bg2") {
			plain = Both(plain, {
						      three + "a.STATE_ID=16",
						      three + "a.STATE_ID=16 t>10",
						      three + "a.STATE_ID=16 t>14",
						      three + "a.STATE_ID=16 t>9",
						      three + "a.STATE_ID=16 t>15",
						      three + "a.STATE_ID=16 t>4",
						      three + "a.STATE_ID=16 t>4 a.ALWAYSBACKSTAB=4",
						      three + "a.ALWAYSBACKSTAB=2 t>4",
						      three + "a.STATE_ID=16 t.STATE_ID=8 t>4",
					      });
		}
		if (game == "bg2ee" || game == "bg2") groups.push_back({ game, game == "bg2ee" ? "ee" : "-", start, Each(prefers, steps) });
		if (game == "how") groups.push_back({ "how", "plain", start, Each(prefers, steps) });
		groups.push_back({ game, "-", start, Each(plain, steps) });
	}
	Fights(s, groups);
}

// ---- T683 ----

static void SavingThrowBonuses(Section& s, const std::string& game)
{
	std::vector<std::string> cases;
	const std::string limits = " t.SAVEVSDEATH=11 t.SAVEVSWANDS=12 t.SAVEVSPOLY=13 t.SAVEVSBREATH=14 t.SAVEVSSPELL=15 t?12 ";
	if (game != "iwd2") {
		cases = {
			"| save:t:0:0 save:t:1:0 save:t:2:0 save:t:3:0 save:t:4:0",
			"| save:t:0:3 save:t:0:3 save:t:0:4 save:t:0:3 save:t:3:3",
			"| save:t:0:2 save:t:0:3",
			"t.LUCK=5 | save:t:0:0 save:t:1:-3",
			"t.STATE_ID=2048 | save:t:2:0 save:t:2:0",
			":Feedback=0 | save:t:2:0",
			"e=1,3,spwi101 | save:t:2:0 save:t:0:0",
		};
		if (game == "pst") {
			// litany of curses
			cases = Both(cases, {
						      "g.Morte_Taunt=2 e=1,3,spin101 | save:t:2:0 save:t:3:0",
						      "g.Morte_Taunt=1 e=1,3,spin101 | save:t:2:0 save:t:3:0",
						      "g.Morte_Taunt=2 e=45,3,spin101 | save:t:2:0",
						      "g.Morte_Taunt=2 e=1,3,spin102 | save:t:2:0",
						      "g.Morte_Taunt=2 | save:t:2:0",
						      "e=1,3,spin101 | save:t:2:0",
					      });
		}
		std::vector<FightGroup> groups { { game, "-", "t+620,900" + limits, cases } };
		if (game == "bg2") {
			groups.push_back({ "bg2ee", "ee", "t+620,900" + limits, Each({
											   "t!SaveVsSchoolModifier,2,0,0,0,3 e=1,3",
											   "t!SaveVsSchoolModifier,-2,0,0,0,3 e=1,3",
											   "t!SaveVsSchoolModifier,2,0,0,0,3 e=1,4",
											   "t!SaveVsSchoolModifier,2,0,0,0,3",
											   "t!SaveVsSchoolModifier,20,1,0,0,3 e=1,3",
											   "t!SaveVsSchoolModifier,2,1,0,0,3 e=1,3",
											   "t!SaveVsSchoolModifier,150,2,0,0,3 e=1,3",
											   "t!SaveVsSchoolModifier,50,2,0,0,3 e=1,3 t.LUCK=1",
											   "t!SaveVsSchoolModifier,3,3,0,0,3 e=1,3",
											   "t!SaveVsSchoolModifier,2,0,0,0,3 t!SaveVsSchoolModifier,9,0,0,0,3 e=1,3",
											   "t!SaveVsSchoolModifier,2,0,0,0,4 t!SaveVsSchoolModifier,9,0,0,0,3 e=1,3",
										   },
										   "save:t:0:0 save:t:2:0") });
		}
		return Fights(s, groups);
	}
	// 2 fortitude, 3 reflex, 4 will; the roll 9 needs 2 more for the DC 12 of level 2
	const std::string three = "save:t:2:0 save:t:3:0 save:t:4:0 save:t:2:1 save:t:3:1 save:t:4:1";
	const std::string start = "t+620,900 t.EA=2 t?9 t.SAVEVSDEATH=1 t.SAVEVSWANDS=1 t.SAVEVSPOLY=1 t.RACE=1 :EnableRollFeedback=1 ";
	cases = Each({
			     "e=1,1,-,2",
			     "e=1,1,-,2,-2",
			     "e=1,1,-,2 t.STATE_ID=2048",
			     "e=1,1,-,2 t.LUCK=5",
			     "e=1,1,-,2 :EnableRollFeedback=0",
			     // poison
			     "e=25,1,-,2,0,2",
			     "e=25,1,-,3,0,2 t.RACE=4",
			     "e=25,1,-,3,0,2 t^59",
			     "e=25,1,-,5,0,2 t^50",
			     "e=25,1,-,9,0,2 t^50 t^59 t.RACE=4",
			     "e=1,1,-,3,0,2 t^50 t^59",
			     // panic, halflings and drow
			     "e=24,1,-,3 t.RACE=5",
			     "e=1,1,-,3 t.RACE=5",
			     "e=24,1,-,3 t.RACE=4 e=24,1,-,3,0,2",
			     "e=1,1,-,3 t.RACE=2 t.SUBRACE=1",
			     "e=1,1,-,3 t.RACE=2 t.SUBRACE=2",
			     // schools and races
			     "e=1,4,-,3 t.RACE=2",
			     "e=1,4,-,3 t.RACE=3",
			     "e=1,5,-,3 t.RACE=3",
			     "e=1,5,-,3 t.RACE=6",
			     "e=1,1,-,3,0,1 t.RACE=4",
			     "e=1,1,-,3,0,2 t.RACE=4",
			     "e=1,1,-,3,0,0 t.RACE=4",
			     // clear mind and specialists
			     "e=1,4,-,3 t.LEVELMONK=3",
			     "e=1,4,-,3 t.LEVELMONK=2",
			     "e=1,3,-,3 t.LEVELMONK=5",
			     "e=1,3,-,3 t.LEVELMAGE=1 t.KIT=256",
			     "e=1,3,-,3 t.LEVELMAGE=1 t.KIT=128",
			     "e=1,3,-,3 t.KIT=256",
			     // traps
			     "e=1,1,-,4,0,0,door",
			     "e=1,1,-,4,0,0,door t.LEVELTHIEF=9",
			     "e=1,1,-,4,0,0,door t.LEVELTHIEF=9 t.LEVELMONK=12",
			     "a+640,900 e=1,1,-,4,0,0,a t.LEVELTHIEF=9",
			     // difficulty
			     "e=1,1,-,0 t.EA=255 :Difficulty_Level=0",
			     "e=1,1,-,0 t.EA=255 :Difficulty_Level=1",
			     "e=1,1,-,0 t.EA=255 :Difficulty_Level=2",
			     "e=1,1,-,0 :Difficulty_Level=0",
			     // paladins nearby
			     "m+640,900,p m.LEVELPALADIN=2 e=1,1,-,4",
			     "m+640,900,p m.LEVELPALADIN=1 e=1,1,-,4",
			     "m+640,900,p m.LEVELPALADIN=2 e=1,1,spwi420,4",
			     "m+640,900,p m.LEVELPALADIN=2 m.STATE_ID=0x1000 e=1,1,-,4",
			     "m+640,900,p m.LEVELPALADIN=2 m.STATE_ID=0x1000 m^68 e=1,1,-,4",
			     "m+640,900,p m.LEVELPALADIN=2 m.STATE_ID=0x1000 m#157 e=1,1,-,4",
			     "m+640,900,p m.LEVELPALADIN=2 m.STATE_ID=0x800 e=1,1,-,4",
			     "m+640,900,p m.LEVELPALADIN=2 t.EA=30 e=1,1,-,4",
			     "m+640,900,p m.LEVELPALADIN=2 t.EA=29 e=1,1,-,4",
			     "m+1500,900,p m.LEVELPALADIN=2 e=1,1,-,4",
			     "m+640,900 m.LEVELPALADIN=2 e=1,1,-,4",
			     "t.LEVELPALADIN=5 e=1,1,-,4",
			     // taming
			     "e=5,1,-,4",
			     "a+640,900 a.ANIMALS=4 e=5,1,-,4,0,0,a",
			     "a+640,900 a.ANIMALS=9 e=5,1,-,4,0,0,a",
			     "a+640,900 a.ANIMALS=9 e=5,1,spin108,0,0,0,a",
		     },
		     three);
	Fights(s, { { "iwd2", "-", start, cases } });
}

// ---- T684 ----

static void Protections(Section& s, const std::string& game)
{
	const std::string kinds = "damage:t:7:0:a damage:t:7:1:a damage:t:7:2:a damage:t:7:4:a damage:t:7:8:a damage:t:7:16:a damage:t:7:32:a damage:t:7:64:a damage:t:7:128:a damage:t:7:256:a damage:t:7:512:a damage:t:7:1024:a damage:t:7:2048:a damage:t:7:16384:a damage:t:7:65536:a";
	std::vector<std::string> cases {
		"| " + kinds,
		"a.EA=2 t.MIRRORIMAGES=2 t!MirrorImageModifier,2 | damage:t:5:16:a*6",
		"t.MIRRORIMAGES=8 t!MirrorImageModifier,8 | damage:t:5:16:a:0:0:0x1000000 damage:t:5:32:a:0:0:0x1000000*2 damage:t:0:16:a",
		"t.STONESKINS=1 | " + kinds,
		"t.STONESKINS=3 | damage:t:5:0:-",
		"t.STONESKINSGOLEM=2 | damage:t:5:16:a*3",
		"t.STONESKINSGOLEM=2 | damage:t:5:1:a",
		"t.STONESKINS=1 t.STONESKINSGOLEM=1 | damage:t:5:16:a*3",
		"t.AVATARREMOVAL=1 | damage:t:5:16:a",
		"t.DONOTJUMP=3 | damage:t:5:16:a",
		"t.DONOTJUMP=1 | damage:t:5:16:a",
		"t%flags=8 | damage:t:5:16:a",
		"t.RESISTFIRE=50 t.RESISTSLASHING=100 t.RESISTPIERCING=-50 | damage:t:8:8:a damage:t:8:256:a damage:t:8:16:a",
		"t.RESISTFIRE=125 | damage:t:8:8:a damage:t:8:8:-",
		"t.RESISTFIRE=200 | damage:t:8:8:a",
		"m+700,1000,p t.RESISTFIRE=100 | damage:t:8:8:m",
		"m+700,1000,p t.RESISTFIRE=100 :Auto_Pause_State=1 | damage:t:8:8:m",
		"m+700,1000,p t.RESISTFIRE=100 :Feedback=0 | damage:t:8:8:m",
		"t.RACE=3 a!DamageVsCreature,3,4,5 | damage:t:8:16:a damage:t:0:16:a damage:t:8:16:- damage:t:8:16:a:1 damage:t:8:16:a:2",
		"t.RACE=3 a!DamageVsCreature,3,4 a!DamageVsCreature,0,4,-4 | damage:t:8:16:a",
		"| damage:t:8:16:a:3 damage:t:8:3:a damage:t:8:0x100000:a",
	};
	std::vector<FightGroup> groups;
	const std::string start = "a+600,900 t+620,900 a@w0:wsword/w0 t.HITPOINTS=100 t.MAXHITPOINTS=100 t.CLASS=2";
	if (game == "bg2") {
		cases = Both(cases, {
					      "t.STONESKINS=2 t!StoneskinModifier,2 | damage:t:5:16:a*3",
					      "t.STONESKINSGOLEM=2 t!StoneSkin2Modifier,2 | damage:t:5:16:a*3",
					      "a.EA=255 :Difficulty_Level=0 | damage:t:9:16:a damage:t:9:16:a:0:0:0x2000000",
					      "a.EA=255 :Difficulty_Level=1 | damage:t:9:16:a",
					      "a.EA=255 :Difficulty_Level=2 | damage:t:9:16:a",
					      "a.EA=255 :Difficulty_Level=3 | damage:t:9:16:a",
					      "a.EA=255 :Difficulty_Level=4 | damage:t:9:16:a",
					      "a.EA=255 :Difficulty_Level=4 :Suppress_Extra_Difficulty_Damage=1 | damage:t:9:16:a",
					      "a.EA=255 :Difficulty_Level=0 :Suppress_Extra_Difficulty_Damage=1 | damage:t:9:16:a",
					      "a.EA=30 :Difficulty_Level=4 | damage:t:9:16:a",
				      });
	} else if (game == "pst") {
		cases = Both(cases, {
					      "t.STONESKINS=9 t!Overlay,0,0,12 | damage:t:5:16:a*4",
					      "t.STONESKINS=9 t!Overlay,0,1,12 | damage:t:5:16:a*2",
					      // only somebody who does not save cannot hurt
					      "t.IMMUNITY=0x80000000 a.SAVEVSSPELL=15 a?10 | damage:t:5:16:a damage:t:5:8:a damage:t:5:16:-",
					      "t.IMMUNITY=0x80000000 a.SAVEVSSPELL=5 a?10 | damage:t:5:16:a",
					      "t.IMMUNITY=1 a.SAVEVSSPELL=15 a?10 | damage:t:5:16:a",
				      });
	} else {
		const std::string reductions = "damage:t:12:0:a damage:t:12:16:a damage:t:12:128:a damage:t:12:256:a damage:t:12:512:a damage:t:12:1024:a damage:t:12:16:- damage:t:12:1:a";
		cases = Both(cases, {
					      "t.EXTSTATE_ID=64 t!EyeOfTheMage | damage:t:5:16:a damage:t:5:1:a damage:t:5:1:a",
					      "t.EXTSTATE_ID=64 t!EyeOfTheMage | damage:t:5:8:-",
					      "t#58 t!TortoiseShell,12 | damage:t:5:16:a*2 damage:t:5:16:- damage:t:5:16:a",
					      "t#58 t!TortoiseShell,3 | damage:t:5:8:- damage:t:0:8:-",
					      "t!DamageReduction,5,0 | " + reductions,
					      "t!DamageReduction,5,1 | " + reductions,
					      "t!DamageReduction,5,2 | " + reductions,
					      "t!DamageReduction,5,2 t!DamageReduction,3,1 t.RESISTSLASHING=2 | " + reductions,
					      "t!DamageReduction,20,2 | " + reductions,
					      "t!DamageReduction,5,1 t.RESISTSLASHING=2 a@w0:csilver/w0 | " + reductions,
					      "t!MissileDamageReduction,5,3 t.RESISTPIERCING=1 t.RESISTCRUSHING=2 t.RESISTMISSILE=3 | " + reductions,
					      "t.RESISTPIERCING=1 t.RESISTCRUSHING=2 t.RESISTMISSILE=3 t.RESISTSLASHING=4 | " + reductions,
					      "t#18 t!IronSkins,0,0,25 | damage:t:12:16:a*3",
					      "t#18 t!IronSkins,0,0,25 | damage:t:7:16:a damage:t:12:8:a damage:t:12:512:a",
					      "t#18 t!IronSkins,0,0,25 a@w0:csilver/w0 | damage:t:12:16:a",
					      "t#18 | damage:t:12:16:a",
					      // the bonus against a kind that is never reduced
					      "a!DamageBonusModifier2,50,1 | damage:t:12:8:a",
					      "a!DamageBonusModifier2,50,1 t.RESISTFIRE=3 | damage:t:12:8:a damage:t:12:1:a",
				      });
	}
	groups.push_back({ game, "-", start, cases });
	Fights(s, groups);
}

// ---- T685 ----

static void DamageResults(Section& s, const std::string& game)
{
	const std::string start = "a+600,900 t+620,900 t.CLASS=2 a@w0:wsword/w0 t.HITPOINTS=60 t.MAXHITPOINTS=60 a.HITPOINTS=20 a.MAXHITPOINTS=40";
	std::vector<std::string> cases;
	// the pictures and sounds of each kind and strength
	for (const int kind : { 0, 1, 2, 4, 8, 16, 32, 64, 128, 256, 512, 1024, 2048, 4096, 65536 }) cases.push_back(fmt::format("t.HITPOINTS=500 t.MAXHITPOINTS=500 | damage:t:5:{}:a damage:t:15:{}:a damage:t:25:{}:a", kind, kind, kind));
	for (const int armor : { 0, 1, 2, 3 }) cases.push_back(fmt::format("t.ARMOR_TYPE={} | damage:t:5:16:a damage:t:5:2048:a", armor));
	cases = Both(cases, {
				      // fists
				      "t.HITPOINTS=10 | damage:t:9:2048:a",
				      "t.HITPOINTS=10 | damage:t:10:2048:a",
				      "t.HITPOINTS=10 | damage:t:14:2048:a damage:t:5:2048:a",
				      "t.HITPOINTS=10 t!State:Helpless,0,0 | damage:t:14:2048:a",
				      "t.HITPOINTS=10 t!State:Helpless,1,0 | damage:t:14:2048:a",
				      "t.HITPOINTS=10 t.MINHITPOINTS=1 | damage:t:14:2048:a",
				      "t.HITPOINTS=10 t.MINHITPOINTS=3 | damage:t:14:16:a",
				      // sleepers
				      "t.STATE_ID=1 | damage:t:5:16:a",
				      "t.STATE_ID=1 t.EXTSTATE_ID=0x8000000 | damage:t:5:16:a",
				      "t.STATE_ID=1 t.EXTSTATE_ID=0x80000000 | damage:t:5:16:a",
				      "t.STATE_ID=1 t#36 | damage:t:5:16:a",
				      "t#37 t!State:Stun,0,1 t!State:Stun,0,0 | damage:t:5:16:a",
				      "t!State:Stun,0,1 | damage:t:5:16:a",
				      "t.STATE_ID=8 | damage:t:5:16:a",
				      "t%says=18,3 :Subtitles=1 | damage:t:5:16:a",
				      "t%says=18,1 t.STATE_ID=0x1000 :Subtitles=1 | damage:t:5:16:a",
				      // spells
				      "t%cast=a,spwi101 | damage:t:1:16:a*4",
				      "t%cast=a,spwi101 | damage:t:9:16:a*4",
				      "t%cast=a,spwi101 | damage:t:25:16:a",
				      "t%cast=a,nofile | damage:t:9:16:a",
				      "t%hitter=a | damage:t:5:16:-",
				      "| damage:t:5:16:a damage:t:5:16:-",
				      ":Dialog=1 | damage:t:5:16:a",
				      ":Feedback=0 | damage:t:5:16:a",
				      "| damage:t:-5:16:a damage:t:0:16:a damage:t:30:16:a:1 damage:t:50:16:a:2",
			      });
	std::vector<FightGroup> groups { { game, "-", start, cases } };
	const std::string party = "a+600,900,p t+620,900,p t.CLASS=2 t.HITPOINTS=60 t.MAXHITPOINTS=60 a@w0:wsword/w0";
	groups.push_back({ game, "-", party, {
						     "| damage:t:5:16:a",
						     ":Auto_Pause_State=4 | damage:t:5:16:a",
						     ":Auto_Pause_State=8 | damage:t:5:16:a damage:t:50:16:a damage:t:1:16:a",
						     ":Auto_Pause_State=12 t.HITPOINTS=5 | damage:t:1:16:a",
						     "t.HITPOINTS=5 | damage:t:0:16:a",
					     } });
	// innocents, which nobody is in the other groups, as each blow takes reputation: CLASS_INNOCENT is 155. The reputation is high enough for what the table takes
	const std::vector<std::string> innocents {
		"t.CLASS=155 :Reputation=150 a.EA=2 | damage:t:5:16:a damage:t:5:16:-",
		"t.CLASS=155 :Reputation=150 a.EA=16 | damage:t:5:16:a",
		"t.CLASS=155 :Reputation=150 a.EA=15 | damage:t:0:16:a",
		"t.CLASS=156 :Reputation=150 a.EA=2 | damage:t:5:16:a",
	};
	groups.push_back({ game, "-", start, innocents });
	if (game == "bg2ee") {
		std::vector<std::string> special;
		for (const char* flags : { "1", "2", "8", "16", "32", "64", "128", "65", "129", "66", "130", "1024", "1026" }) {
			special.push_back(fmt::format("| damage:t:15:16:a:0:0:0:{} damage:t:25:16:a:0:0:0:{}", flags, flags));
		}
		special = Both(special, {
						  "t.MINHITPOINTS=50 | damage:t:15:16:a:0:0:0:128",
						  "t.MINHITPOINTS=50 | damage:t:15:16:a:0:0:0:66",
						  "t.MINHITPOINTS=50 | damage:t:15:16:a:0:0:0:129",
						  "t.STATE_ID=1 | damage:t:15:16:a:0:0:0:1024",
						  "| damage:t:15:16:-:0:0:0:1",
					  });
		groups.push_back({ game, "-", start, special });
		for (const char* mode : { "mode0", "mode2", "mode3", "mode4", "mode9", "plain" }) {
			groups.push_back({ game, mode, start, {
								      "t%cast=a,spwi101 t.CON=10 | damage:t:1:16:a*4",
								      "t%cast=a,spwi101 t.CON=25 | damage:t:9:16:a*4",
							      } });
		}
	}
	if (game == "iwd2") {
		groups.push_back({ game, "-", start, {
							     "t%cast=a,spwi101 t.CONCENTRATION=9 | damage:t:9:16:a*4",
							     "t%cast=a,spwi101 t.CONCENTRATION=9 t^9 | damage:t:9:16:a*4",
							     "t%cast=a,spwi101 t.CONCENTRATION=9 t.SPECFLAGS=1 | damage:t:9:16:a*4",
							     "t%cast=a,spwi101 t.CONCENTRATION=9 t.CLASS=11 t.LEVELMAGE=5 :EnableRollFeedback=1 | damage:t:9:16:a*2",
							     "t.HITPOINTS=5 a^8 a.FEAT_CLEAVE=1 a%turn=2,3 | damage:t:9:16:a",
							     "t.HITPOINTS=5 a^8 a.FEAT_CLEAVE=1 a!Cleave,2 | damage:t:9:16:a",
							     "t.HITPOINTS=5 a^8 a.FEAT_CLEAVE=2 a!Cleave,2 | damage:t:9:16:a",
							     "t.HITPOINTS=5 | damage:t:9:16:a",
							     "t.HITPOINTS=5 a^8 a.FEAT_CLEAVE=1 | damage:t:5:16:a",
							     "t.HITPOINTS=5 a^8 a.FEAT_CLEAVE=1 t.MINHITPOINTS=1 | damage:t:9:16:a",
						     } });
	}
	Fights(s, groups);
}

// ---- T686 ----

static void Killers(Section& s, const std::string& game)
{
	// "m" is the party of the killers that are no members
	const std::string start = "m+700,1000,p a+600,900 t+620,900 t.XPVALUE=1000 t.GENERAL=1 t.RACE=1 t.ALIGNMENT=0x22 t.CLASS=2 :Reputation=150";
	std::vector<std::string> cases = Each({
						      "",
						      "a.SEX=6 a.EA=5",
						      "a.SEX=6 a.EA=255",
						      "a.SEX=1 a.EA=5",
						      "a.EA=3",
						      "a.EA=3 t.ALIGNMENT=0x23",
						      "a.EA=3 t.ALIGNMENT=0x13 t.CLASS=155",
						      "a.EA=3 t.CLASS=155",
						      "a.EA=3 t.CLASS=156",
						      "a.EA=5 a.SEX=6 t.ALIGNMENT=0x33",
						      "a.EA=3 t.XPVALUE=0",
						      "a.STATE_ID=0x800",
						      "a.STATE_ID=0x80",
						      "a.STATE_ID=0x40",
						      "t%hitter=m",
					      },
					      "die:t:a die:t:a");
	cases = Both(cases, {
				      "| die:t:-",
				      "t%hitter=m | die:t:-",
				      "t%hitter=m t.CLASS=155 | die:t:-",
				      "| die:t:m",
				      "t%says=19,1 :Subtitles=1 | die:t:m",
				      "t.STATE_ID=0x1000 | die:t:m",
				      "| die:t:m:1",
				      "t.CLASS=155 | die:t:m",
				      "t.CLASS=156 | die:t:m",
				      "t.CLASS=155 :Dialog=1 | die:t:m",
				      "t.CLASS=155 :Reputation=100 | die:t:m",
				      "m.EA=6 t.CLASS=155 | die:t:m",
				      "m.EA=16 t.CLASS=155 | die:t:m",
				      "t.STATE_ID=0x40 | die:t:m",
				      "t%stance=5 | die:t:m",
				      "t%action=1 | die:t:m",
				      "| die:m:t",
				      "| die:m:m",
				      "n+720,1000,p | die:n:m",
				      "n+720,1000,p :Auto_Pause_State=16 | die:n:t",
				      "t.SEX=8 l.EXTRACOUNT=2 | die:t:-",
				      "t.SEX=8 l.EXTRACOUNT=0 | die:t:-",
				      "t.SEX=8 | die:t:-",
				      "t.SEX=10 l.EXTRACOUNT=5 l.EXTRACOUNT2=3 | die:t:-",
				      "t.SEX=18 l.EXTRACOUNT10=3 | die:t:-",
				      "t.SEX=9 l.EXTRACOUNT=3 | die:t:-",
				      "t.MC_FLAGS=0x2000 | die:t:-",
			      });
	if (game == "iwd2") {
		cases = Both(cases, {
					      "t.RACE=190 | die:t:m",
					      "t.RACE=0 t.GENERAL=0 | die:t:m",
					      "t.RACE=0 t.GENERAL=1 | die:t:m",
					      "t.XPVALUE=5 | die:t:m",
					      "t.XPVALUE=5 n+720,1000,p | die:t:m",
				      });
	}
	Fights(s, { { game, "-", start, cases } });
}

static void PiecesOfBodies(Section& s)
{
	const std::string start = "m+700,1000,p a+600,900 t+620,900 t.HITPOINTS=20 t.MAXHITPOINTS=20 t.XPVALUE=100 t.GOLD=50 t@w0:wdagger/w0 m.CLASS=2 t.CLASS=2 :Gore=1";
	const std::string end = " check:t lies:t check:t refresh:t tick:40 check:t tick:60 check:t";
	std::vector<std::string> cases;
	for (const char* words : { "", "t.STATE_ID=0x40", "t.STATE_ID=0x80", "t.STATE_ID=0x80 :Gore=0", "t.STATE_ID=0x80 t.DISABLECHUNKING=1", "t.STATE_ID=0x80 t.MINHITPOINTS=1" }) cases.push_back(std::string(words) + " | damage:t:5:0:a damage:t:18:0:a die:t:a" + end);
	// below what the kind allows: 8 for blows, 5 for fire, never for poison
	for (const char* step : { "28:0", "29:0", "25:8", "26:8", "90:32", "90:64", "28:16", "29:16", "90:128", "90:0x8000", "90:2048" }) cases.push_back(fmt::format("| damage:t:{}:a die:t:a", step));
	cases = Both(cases, {
				      "t.EA=2 | damage:t:39:0:a die:t:a",
				      "t.EA=2 | damage:t:40:0:a die:t:a",
				      "| damage:m:300:0:a die:m:a",
				      "m.HITPOINTS=20 :Difficulty_Level=1 | damage:m:300:0:a die:m:a",
				      "m.HITPOINTS=20 :Difficulty_Level=2 | damage:m:300:0:a die:m:a",
				      "t%damaged=0x8000 | die:t:m",
				      "t%damaged=0x8000 :Gore=0 | die:t:m",
			      });
	// the levels by class are still empty after a second start of the engine, so nobody of bg2ee has a class of a player
	Fights(s, { { "bg2", "-", start, cases }, { "bg2ee", "-", start, { "m.CLASS=160 t.CLASS=160 t.MC_FLAGS=2 | damage:t:90:0:a die:t:a", "m.CLASS=160 t.CLASS=160 t.MC_FLAGS=0x200 | damage:t:90:0:a die:t:a" } } });
}

// ---- T687 ----

static void DeathReactions(Section& s, const std::string& game)
{
	// the lines 53 and 54 are for a dead companion and for this one
	const std::string says = game == "how" ? " " : " a%says=53,2 b%says=53,2 c%says=53,2 d%says=53,2 :Subtitles=1 ";
	const std::string party = "a+600,900,p b+620,900,p c+640,900,p d+660,900,p f+680,900,p h+700,900,p a$LIVEA b$LIVEB c$LIVEC d$LIVED f$DEADA h$DEADB";
	std::vector<std::string> members = {
		"| die:f:-",
		"| die:h:-",
		says + "| die:f:-",
		says + "| die:h:-",
		says + "h$DEADC | die:h:-",
		says + "h$NOBODY | die:h:-",
		says + "f.STATE_ID=0x800 a.STATE_ID=0x800 | die:h:-",
		says + "a.MC_FLAGS=0x800 b.MC_FLAGS=0x800 | die:h:-",
		says + "a.MC_FLAGS=0x800 b.MC_FLAGS=0x800 c.MC_FLAGS=0x800 d.MC_FLAGS=0x800 h.MC_FLAGS=0x800 | die:f:-",
		says + "a%area=1 | die:f:-",
		says + "b$LIVEC c$LIVEC d$LIVEC a$LIVEC | die:f:-",
		says + "b$LIVEB c$LIVEB d$LIVEB a$LIVEB | die:f:-",
		"| die:a:-",
	};
	// friends, enemies and the same kind near and far away; the morale
	const std::string nearby = "a+600,900,p t+620,900 b+640,900 c+660,900 d+1400,900 ";
	std::vector<std::string> others {
		"| die:t:-",
		"| die:a:-",
		"b.RACE=2 | die:t:-",
		"b.GENERAL=7 | die:t:-",
		"b.SPECIFIC=7 | die:t:-",
		"b.CLASS=7 | die:t:-",
		"b.TEAM=7 | die:t:-",
		"b.FACTION=7 | die:t:-",
		"b.SEX=7 | die:t:-",
		"b.ALIGNMENT=0x31 | die:t:-",
		"b.SUBRACE=1 | die:t:-",
		"b.EA=128 c.EA=2 | die:t:-",
		"t.EA=128 | die:t:-",
		"t.EA=30 b.EA=60 c.EA=61 | die:t:-",
		"b.STATE_ID=0x800 | die:t:-",
		"a.SPECFLAGS=1 b.SPECFLAGS=1 | die:t:-",
		":HOF=1 a.SPECFLAGS=1 | die:t:-",
		":HOF=1 | die:t:-",
		"t%area=1 t%hitter=- t.CLASS=2 | die:t:a",
	};
	std::vector<FightGroup> groups { { game, "-", party, members }, { game, "-", nearby, others } };
	if (game == "how") groups.push_back({ game, "plain", party, { says + "| die:f:-" } });
	Fights(s, groups);
}

// ---- T688 ----

static void TheDead(Section& s, const std::string& game)
{
	const std::string end = "check:t die:t:a check:t check:t lies:t check:t check:t tick:200 check:t";
	const std::string start = "m+700,1000,p a+600,900 t+620,900 t.CLASS=2 t$VICTIM t@w0:wsword,a:warmor,b0:wring,b1:wquest/w0";
	std::vector<std::string> words {
		"",
		"t%damaged=0x10000",
		"t%damaged=0x10000 :Difficulty_Level=3",
		"t%damaged=0x10000 :Difficulty_Level=4",
		"t%damaged=0x8000",
		"t%damaged=0x8000 t.MC_FLAGS=4",
		"t.MC_FLAGS=2",
		"t.MC_FLAGS=4",
		"t.MC_FLAGS=6",
		"t%talks=1 :Dialog=1",
		"t%action=1",
		"t%flags=0x40",
		"t%killvar=KILLED",
		"t%killvar=KILLED g.KILLED=5",
		"t%incvar=MORE g.MORE=5",
		"t%incvar=MORE",
		"t%setvar=1",
		"t%setvar=1 t$ABCDEFGHIJKLMNOPQRSTUVWXYZ012345",
		"t$ABCDEFGHIJKLMNOPQRSTUVWXYZ012345",
		"t%count=1",
		"t%count=1 t.RACE=250",
		"t%count=1 t%setvar=1 t%incvar=MORE t%killvar=KILLED g.SPRITE_IS_DEADVICTIM=3",
		"t%appear=0x3c00 t%counters=1,-2,3,4",
		"t%appear=0x400 t%counters=1,-2,3,4 g.GOOD=5",
		"t%appear=0x2000 t%counters=1,2,3,4 g.MURDER=5",
		":Protagonist=0",
		":Protagonist=2",
		":Protagonist=0 t$PROTAGON",
	};
	if (game == "pst") {
		words = Both(words, {
					      "t%appear=16",
					      "t%appear=16 k.VICTIM_DEAD=2",
					      "t%appear=32 t%killvar=KILLED",
					      "t%appear=96 t%killvar=KILLED",
					      "t%appear=0x80 t.FACTION=1",
					      "t%appear=0x100 t.TEAM=1",
					      "t%appear=0x1f0 t%killvar=KILLED t.FACTION=1 t.TEAM=2",
					      "t%appear=0x3dff t%killvar=KILLED t%counters=1,2,3,4",
				      });
	}
	std::vector<std::string> cases = Each(words, end);
	cases.push_back("| die:m:a check:m lies:m check:m check:m");
	cases.push_back("m%damaged=0x10000 | die:m:a check:m lies:m check:m check:m");
	cases.push_back("| destroy:t check:t");
	cases.push_back("| die:t:a check:t destroy:t check:t");
	cases.push_back("| damage:t:500:16:a die:t:- check:t lies:t check:t");
	Fights(s, { { game, "-", start, cases } });
}

// ---- T689 ----

static void Resurrections(Section& s, const std::string& game)
{
	const std::string dies = "die:t:a check:t lies:t check:t refresh:t ";
	const std::string start = "m+700,1000,p a+600,900 t+620,900 t$VICTIM t.MAXHITPOINTS=30 t.GENERAL=4";
	std::vector<std::string> cases {
		"| raise:t:0:0 raise:t:640:940",
		"| " + dies + "raise:t:0:0 refresh:t",
		"| " + dies + "raise:t:640:940 refresh:t raise:t:660:940",
		"| " + dies + "raise:t:600:900",
		"| " + dies + "raise:t:0:940",
		"| die:t:a raise:t:640:940",
		"g.SPRITE_IS_DEADVICTIM=4 | " + dies + "raise:t:0:0",
		"t%setvar=1 | " + dies + "raise:t:0:0",
		"t.EA=2 | " + dies + "raise:t:0:0",
		"t$ABCDEFGHIJKLMNOPQRSTUVWXYZ012345 | " + dies + "raise:t:0:0",
		"t%action=1 t.STATE_ID=0x4000 | " + dies + "raise:t:0:0",
		":HOF=1 | " + dies + "raise:t:0:0",
		"| die:m:a check:m lies:m check:m refresh:m raise:m:640:940",
		"t.AVATARREMOVAL=1 | " + dies + "raise:t:0:0",
	};
	if (game == "pst") {
		cases = Both(cases, {
					      "t%appear=16 | " + dies + "raise:t:0:0",
					      "t%appear=16 k.VICTIM_DEAD=4 | " + dies + "raise:t:0:0",
					      "t%appear=16 t.STATE_ID=2048 | raise:t:0:0",
					      "t%appear=16 t.STATE_ID=2048 k.VICTIM_DEAD=0 | raise:t:0:0",
				      });
	}
	Fights(s, { { game, "-", start, cases } });
}

// ---- what the sections above miss, found by wrong versions of the port ----

static std::vector<std::string> Times(int count, const std::string& one)
{
	return std::vector<std::string>(count, one);
}

static void MoreAttackBonuses(Section& s, const std::string& game)
{
	if (game == "bg2ee") {
		// the bonus for weapons up to an enchantment, here of just this one
		return Fights(s, { { game, "ee", twoPeople + " t!Protection:Weapons,1,0", Each({ "", "a!EnchantmentBonus,1,0,0,0,3", "a!EnchantmentBonus,2,0,0,0,3" }, "hits:a:t:10:0:0") } });
	}
	std::vector<std::string> cases = Each({
						      "a@w0:wsword,a:cchain/w0",
						      "a@w0:wsword,s0:cshield/w0",
						      "a@w0:wsword,s0:cshield/w0 a^52",
						      "a@w0:wsword,a:cchain,s0:cshield/w0",
						      "a@w0:wsword,s0:wdagger,a:cchain/w0 a.LEVELRANGER=3",
					      },
					      "values:a:t:3:1");
	// the kinds of an ability with two kinds, by what the target resists
	const std::string kinds = "values:a:t:6:1 values:a:t:7:1 values:a:t:8:1";
	for (const char* resisted : { "t.RESISTCRUSHING=5", "t.RESISTPIERCING=5", "t.RESISTSLASHING=5" }) cases.push_back(fmt::format("t.ACPIERCINGMOD=3 t.ACSLASHINGMOD=-4 {} | {}", resisted, kinds));
	Fights(s, { { game, "-", twoPeople, cases } });
}

static void MoreAttacks(Section& s, const std::string& game)
{
	std::vector<std::string> cases {
		hits + "a.DAMAGELUCK=5 | attack:a:t*3",
		"a%target=t | perform:a stop:a",
		"a.NUMBEROFATTACKS=3 a%target=t | perform:a tick:200 perform:a",
		"a.NUMBEROFATTACKS=0 a%target=t | perform:a",
		"a!State:Invisible,0,1 a.STATE_ID=0x400000 | reset:a",
		"a%modal=3 | reset:a",
		hits + "a@w0:cday*1/w0 | attack:a:t*3",
	};
	std::vector<FightGroup> groups { { game, "-", twoPeople, cases } };
	if (game == "bg1") groups.push_back({ game, "-", "a+600,900,p t+620,900 a>12 t>4 a@w0:cbreak,w1:wdagger/w0" + fumbles, Times(8, "| attack:a:t*8") });
	Fights(s, groups);
}

// luck changes neither the lowest nor the highest number of the dice, and nothing gets beyond the last but one
static void LuckInFights(Section& s, const std::string& game)
{
	Fights(s, {
			  { game, "-", twoPeople, Each({ "a.LUCK=100 a.ETHEREALNESS=0x6400", "a.LUCK=100 a.ETHEREALNESS=0x6400 a^6" }, "attack:a:t*3") },
			  { game, "-", "a+600,900 t+620,900 a@w0:wsword/w0 t.HITPOINTS=100 t.MAXHITPOINTS=100 t.CLASS=2",
			    Both(Times(6, "t.LUCK=2 t.MIRRORIMAGES=3 t!MirrorImageModifier,3 | damage:t:5:16:a*3"), Times(4, "t.LUCK=19 t.CON=10 t%cast=a,spwi101 | damage:t:2:16:a*20")) },
		  });
}

static void MoreDamage(Section& s, const std::string& game)
{
	std::vector<std::string> cases {
		"m+700,1000,p | damage:t:5:16:a damage:t:5:16:m",
		"t.HITPOINTS=10 t.HITPOINTS~8 | damage:t:14:2048:a",
		"t%cast=-,spwi101 | damage:t:5:16:a",
	};
	if (game == "iwd2") {
		cases = Both(cases, {
					      "t!TortoiseShell,12 | damage:t:5:16:a",
					      "t#18 t!IronSkins,0,0,25 a@w0:cplus5/w0 | damage:t:12:16:a",
					      "t.EXTSTATE_ID=64 t.EXTSTATE_ID~72 t!EyeOfTheMage | damage:t:5:1:a",
				      });
	}
	Fights(s, { { game, "-", "a+600,900 t+620,900 a@w0:wsword/w0 t.HITPOINTS=100 t.MAXHITPOINTS=100 t.CLASS=2", cases } });
}

static void MoreDeaths(Section& s, const std::string& game)
{
	const std::string start = "m+700,1000,p a+600,900 t+620,900 t.XPVALUE=1000 t.GENERAL=1 t.RACE=1 t.ALIGNMENT=0x22 t.CLASS=2 t@w0:wsword,a:warmor,b0:wring,b1:wquest/w0 :Reputation=150";
	Fights(s, { { game, "-", start, {
						"m.EA=15 t.CLASS=155 | die:t:m",
						"t%hitter=a a%area=1 | die:t:-",
						"t%says=19,1 t.STATE_ID=0x1000 :Subtitles=1 | die:t:m",
						"t%damaged=0x10000 :Difficulty_Level=2 | die:t:a check:t",
						"t%damaged=0x8000 :Gore=1 :Unseen=1 | die:t:m",
						"t%flags=4 | die:t:a check:t lies:t check:t refresh:t raise:t:0:0",
					} } });
}

// a dialog that could not begin keeps its speaker
static void DeadSpeakers(Section& s, const std::string& game)
{
	Fights(s, { { game, "-", "m+700,1000,p a+600,900 t+620,900", { "| die:t:a check:t lies:t check:t", "t%talks=1 | die:t:a check:t lies:t check:t" } } });
}

static void CombatVectors(VectorFile& file)
{
	using Run = std::function<void(Section&, const std::string&)>;
	struct Kind {
		const char* title;
		std::vector<const char*> games;
		Run run;
	};
	const std::vector<Kind> kinds {
		{ "attack bonuses", { "bg2", "how", "iwd2", "pst" }, AttackBonuses },
		{ "special attacks", { "bg1", "bg2", "how", "iwd2", "pst" }, SpecialAttacks },
		{ "sneak attacks", { "bg1", "bg2", "how", "iwd2", "bg2ee" }, SneakAttacks },
		{ "saving throws with bonuses", { "bg2", "iwd2", "pst" }, SavingThrowBonuses },
		{ "protections from damage", { "bg2", "iwd2", "pst" }, Protections },
		{ "what damage does", { "bg1", "bg2", "bg2ee", "iwd2", "pst" }, DamageResults },
		{ "killers", { "bg2", "iwd2", "pst" }, Killers },
		{ "reactions to a death", { "bg2", "how", "pst" }, DeathReactions },
		{ "the dead", { "bg2", "iwd2", "pst" }, TheDead },
		{ "resurrections", { "bg2", "pst" }, Resurrections },
	};
	const std::vector<Kind> more {
		{ "more attack bonuses", { "bg2ee", "iwd2" }, MoreAttackBonuses },
		{ "more special attacks", { "bg1", "bg2", "iwd2" }, MoreAttacks },
		{ "more damage", { "bg2", "bg2ee", "iwd2" }, MoreDamage },
		{ "more deaths", { "bg2" }, MoreDeaths },
		{ "luck in fights", { "bg2", "bg2ee", "iwd2" }, LuckInFights },
		{ "speakers that die", { "bg2" }, DeadSpeakers },
	};
	const auto runAll = [&](const Kind& kind) {
		for (const char* game : kind.games) {
			const std::string title = fmt::format("{} in {}", kind.title, game);
			Guarded(file, title, [&] {
				Section s(file, title, Section::ALL);
				kind.run(s, game);
			});
		}
	};
	for (const auto& kind : kinds) runAll(kind);
	Guarded(file, "pieces of a body in bg2", [&] {
		Section s(file, "pieces of a body in bg2", Section::ALL);
		PiecesOfBodies(s);
	});
	for (const auto& kind : more) runAll(kind);
}

// ---- T625 ----

static void KnownCombat(VectorFile& file)
{
	const auto known = [&](const std::string& title, const std::vector<FightGroup>& groups, bool ends = false) {
		Guarded(file, title, [&] {
			Section s(file, title, Section::ALL);
			Fights(s, groups, ends);
		});
	};
	const std::string values = " | values:a:t:3:1";
	const std::string sneaky = "a+600,900 t+620,900 a@w0:wdagger/w0 t@w0:wdagger/w0 t>12 a.BACKSTABDAMAGEMULTIPLIER=5 a.CLASSLEVELSUM=9 t.CLASSLEVELSUM=9";
	known("the target of a sneak attack that is immune, dodges or none of both (D834)", { { "iwd2", "-", sneaky, Each({
																	   "",
																	   "t.DISABLEBACKSTAB=1",
																	   "t!Protection:Weapons,0,0",
																	   "t.UNCANNY_DODGE=512",
																	   "t.UNCANNY_DODGE=512 t.CLASSLEVELSUM=5",
																	   "t.UNCANNY_DODGE=512 t.CLASSLEVELSUM=6",
																	   "t.DISABLEBACKSTAB=1 t.UNCANNY_DODGE=512",
																   },
																   "hits:a:t:10:0:0") } });
	const std::string hurt = "a+600,900 t+620,900 t.CLASS=2 t.HITPOINTS=60 t.MAXHITPOINTS=60 t.MORALE=10 a.HITPOINTS=30";
	known("damage never lowers the morale (D910)", { { "bg2", "-", hurt, {
										    "| damage:t:25:16:a damage:t:10:16:a damage:t:12:16:a",
										    "| damage:t:50:16:a",
										    "| damage:t:29:16:a damage:t:18:16:a",
										    "t.HITPOINTS=28 | damage:t:15:16:a",
										    "t.HITPOINTS=30 | damage:t:16:16:a",
									    } },
							{ "pst", "-", hurt, { "t.EA=2 | damage:t:50:16:a", "| damage:t:50:16:a" } } });
	known("damage to somebody without hit points (D911)", { { "bg2", "-", "a+600,900 t+620,900 t.HITPOINTS=5", { "t.MAXHITPOINTS=0 | damage:t:3:16:a", "t.MAXHITPOINTS=1 | damage:t:3:16:a", "t.MAXHITPOINTS=0 | damage:t:0:16:a" } } }, true);
	known("a tortoise shell that breaks exactly (D912)", { { "iwd2", "-", "a+600,900 t+620,900 t.HITPOINTS=60 t#58 t!TortoiseShell,12", { "| damage:t:12:16:a", "| damage:t:13:16:a", "| damage:t:11:16:a damage:t:1:16:-" } } });
	known("the armor spell ends with the first blow (D913)", { { "pst", "-", "a+600,900 t+620,900 t.CLASS=2 t.HITPOINTS=60 t.RESISTSLASHING=50",
								      { "t!ACVsDamageTypeModifier,4,0,20,0,0,0,-,spwi102 | damage:t:10:256:a", "t!ACVsDamageTypeModifier,4,0,20,0,0,0,-,spwi102 t!ACVsDamageTypeModifier,4,0,20,0,0,0,-,spwi102 | damage:t:30:256:a" } } });
	known("a bonus against a kind of damage that can be reduced (D914)", { { "iwd2", "-", "a+600,900 t+620,900 t.HITPOINTS=60", { "a!DamageBonusModifier2,50,7 | damage:t:10:256:a", "a!DamageBonusModifier2,50,7 t.RESISTSLASHING=2 | damage:t:10:256:a", "a!DamageBonusModifier2,50,1 | damage:t:10:8:a" } } });
	known("a target that cannot be seen is easier to hit (D915)", { { "bg2", "-", twoPeople, Each({ "", "t.STATE_ID=16", "t.STATE_ID=0x400000", "t.STATE_ID=16 a.SEEINVISIBLE=1" }, "values:a:t:3:1") } });
	known("a bonus of the armor class against a kind of creature (D916)", { { "iwd2", "-", twoPeople, { "a.RACE=3 t!ACVsCreatureType,3,4,5" + values, "a.RACE=2 t!ACVsCreatureType,3,4,5" + values } } });
	known("the damage of the left hand (D917)", { { "bg2", "left", "a+600,900 t+620,900 a@w0:wsword,s0:wdagger/w0", { "a.PROFICIENCY2WEAPON=2" + values, "a.PROFICIENCY2WEAPON=0" + values } } });
	std::vector<FightGroup> places;
	for (const char* game : { "bg1", "how", "pst" }) {
		const std::string unseen = std::string(game) == "pst" ? "a.STATE_ID=0x2000000 " : "a.STATE_ID=16 ";
		places.push_back({ game, "-", "a+600,900 t+620,900 a@w0:wdagger/w0 a.BACKSTABDAMAGEMULTIPLIER=3 " + unseen, Each({ "t>12", "t>4", "t>4 a.ALWAYSBACKSTAB=4" }, "hits:a:t:10:0:0") });
	}
	known("a backstab without ProperBackstab (D918)", places);
	known("the option for sneak attacks without a spell (D919)", { { "bg2", "-", "a+600,900 t+620,900 a@w0:wdagger/w0 a.BACKSTABDAMAGEMULTIPLIER=3 a.CLASS=4 a.LEVEL=9", Each({ ":3E_Thief_Sneak_Attack=1", ":3E_Thief_Sneak_Attack=1 a.LEVEL=4", "" }, "hits:a:t:10:0:0") } });
	known("hamstring and arterial strike a second time (D920)", { { "iwd2", "-", sneaky + " t.DISABLEBACKSTAB=1", Each({ "a%backstab=spwi101 a#87", "a%backstab=spwi101 a#86", "a%backstab=spwi101" }, "hits:a:t:10:0:0*3") } });
	// the attack sounds of the tables
	known("the sound of a death (D921)", { { "bg2", "sounds", "a+600,900 t+620,900 :Subtitles=1", { "| die:t:a", "t%says=19,1 | die:t:a" } } });
	known("an attack with a line and a sound (D922)", { { "bg2", "sounds", twoPeople + " :Subtitles=1 a.HITBONUS=50", { "| attack:a:t", "a%says=14,4 | attack:a:t" } } });
	known("a loss of more reputation than there is (D923)", { { "bg2", "-", "m+700,1000,p t+620,900 t.CLASS=155 t.HITPOINTS=60 t.MAXHITPOINTS=60", { ":Reputation=10 | die:t:m", ":Reputation=60 | die:t:m", ":Reputation=100 | die:t:m", ":Reputation=10 | damage:t:5:16:m" } } });
	known("a cleric of Bane (D924)", { { "iwd2", "-", "t+620,900 a+640,900 a.LEVELCLERIC=5 t.EA=2 t?9 t.RACE=1 e=1,1,-,2,0,0,a t.SAVEVSPOLY=3 :EnableRollFeedback=1", Each({ "", "t.KIT=0x200000", "a.KIT=0x200000" }, "save:t:4:0") } });
	known("attacks and deaths that end the program (D925)", { { "bg2", "-", twoPeople, { "| attack:a:t", "t.STATE_ID=0x800 | attack:a:t", "t.STATE_ID=16 | attack:a:t", "t.STATE_ID=16 a.SEEINVISIBLE=1 | attack:a:t", "t%hitter=a t%area=1 | die:t:-", "t%hitter=a t%area=1 | die:t:a", "| die:t:-" } } }, true);
	known("the state of a shell without its effect (D925)", { { "iwd2", "-", twoPeople, { "t#58 | damage:t:5:16:a", "t#58 t!TortoiseShell,9 | damage:t:5:16:a" } } }, true);
	known("the death of a stranger without a party (D925)", { { "bg2", "-", "t+620,900 t@w0:wdagger/w0", { ":Protagonist=0 t%flags=2 | check:t", ":Protagonist=1 t%flags=2 | check:t" } } }, true);
	const std::string sixty = "a+600,900 t+620,900 t.CLASS=2 t.HITPOINTS=30 t.MAXHITPOINTS=60";
	known("a percentage below 0 (D926)", { { "bg2", "-", sixty, { "| damage:t:-6:16:a", "| damage:t:-10:16:a:2" } }, { "bg2ee", "ee", "t+620,900 t.SAVEVSDEATH=11 t?12 e=1,3", { "| save:t:0:-60", "t!SaveVsSchoolModifier,50,2,0,0,3 | save:t:0:-60" } } });
	// the spell is there and gives 20 points
	known("healing under the armor spell (D913)", { { "pst", "-", sixty, { "| damage:t:-5:16:a damage:t:40:16:a:1", "t!ACVsDamageTypeModifier,4,0,20,0,0,0,-,spwi102 | damage:t:-5:16:a", "t!ACVsDamageTypeModifier,4,0,20,0,0,0,-,spwi102 | damage:t:40:16:a:1", "t!ACVsDamageTypeModifier,4,0,20,0,0,0,-,spwi102 | damage:t:20:16:a" } } });
}

#endif
