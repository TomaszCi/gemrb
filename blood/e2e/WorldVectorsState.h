// SPDX-FileCopyrightText: 2026 Contributors to the GemRB project <https://gemrb.org>
//
// SPDX-License-Identifier: GPL-2.0-or-later

// The vectors for what actors say and how they are heard (T606 and T690 to T692), and for modal states, panic, forced and idle actions (T693 to T695), what they learn, their quick slots, buttons, feats and happiness (T696 to T698), the ticks of an actor (T699), and T625 for D930, D933 and D935. WorldVectors.h includes this file behind WorldVectorsCombat.h.
//
// The sections have the groups, cases, words and steps of that file, with the files of tests/resources/state in place of those of combat. A folder "voices" there, or in the folder of the group, has the
// files of voices, which are empty. The channels of sndchann.2da there have different volumes, so the lines show the channel of a sound. More words:
//   a%voice=SET[,FOLDER]   the sound set
//   a%mute=1               without the texts of the file, which only some games have
//   a%lines=first,count    the texts of the verbal constants from the first one on: 8000 and the number
//   a%looks=animation  a%ticks=n  a%wears=ITEM   ITEM is put on as armor, "-" takes it off
//   a%state=kind,spell,lingering spell,its rounds,first,last   the modal state: the tick of the last round
//   a%bard=SPELL  a%quick=SPELL   the own song, the first quick spell
//   a%selected=0 or 1  a%attacker=b  a%does=action,override   the action that runs
//   a%attacked=n  a%comment=n  a%checked=n   the ticks of the last attack, of the next comment, which is random in the beginning, and of the last forced action
//   a%goes=x,y             he is on his way
//   a%elsewhere=1          he is in ar0110, and the area on the screen stays ar0100
//   a%listener=x,y         where the listener is, whoever a is
//   a%quickweapon=n,slot,ability  a%quickitem=n,slot,ability  a%button=n,action   the quick slots, whatever is in the inventory, and one of the 12 buttons
//   a%happy=n              the happiness of before
//   a%drawn=1              his pictures are advanced once, so that the first one begins now
//   a%trap=n               he is in the region n, from 1
//   a%talk=left,ago        the ms of his talk that are left, and how long ago they were counted
//   :Fight=1  :Cutscene=1  :Frozen=1  :Time=n  :Bored=n  :OverrideFlag=n  :OverrideTime=n
// More steps:
//   sound:a:n              the sound of the creature for the verbal constant n: whether there is one, and its name
//   says:a:first:count  choose:a:force  cries:a:count  interacts:a:kind
//   meets:a:b              what a says to b: the kind, and "a>b" if a is to talk with b
//   banter:a               CheckPartyBanter: whether somebody spoke
//   stands:a:stance  turns:a:x:y  wears:a:ITEM
//   expands:a              SetExpansion(0): all members go to the start of the expansion, whoever a is
//   walks:a:x:y:n          n steps of the walk to this place
//   modal:a:kind:force  song:a:kind:SPELL  consolidates:a   SetModal, SetModalSpell, ConsolidateParty: the modal state, see ModalLine
//   rounds:a:n             n ticks of the modal state: each tick that changes it, and the time of the next comment
//   hide:a                 whether he hides, and the light there
//   turned:a:b:level       b turns a, "door" is the first door
//   device:a:ITEM:header   whether the magic device works
//   panics:a:b:mode:tells  b is the attacker, "-" is none and "door" the first door: whether a is selected, and his actions, see Orders
//   morale:a:n             the base of the morale: his actions
//   forced:a  scripts:a    OverrideActions, ExecuteScript: his actions and the ticks of the last forced one, and for the scripts what the counter of boredom is
//   idles:a:busy           IdleActions: the time of the next comment
//   learns:a:SPELL:flags[:books[:level]]   LearnSpell: its answer and the book
//   clab:a:TABLE:level:remove   ApplyClab: the book
//   picks:a:object:difficulty  bashes:a:object:difficulty  disarms:a:object:difficulty   a lock or a trap of "door" or "chest", the first ones: whether it is locked and trapped then, and its triggers
//   dreams:a               TextDream: the name of the text and the book
//   shows:a  slots:a       the quick slots and buttons as they are, and after ReinitQuickSlots, see QuickText
//   buttons:a:class:forced   InitButtons: the buttons
//   sets:a:stat:value  reputes:a:value   SetBase, and SetReputation of the game: the place in the party, the happiness and the buttons
//   feat:a:n:value:applies  featbit:a:n:on   SetFeatValue, SetFeat: GetFeat
//   updates:a:n:drawn      n ticks of 33 ms, each with UpdateActorState, and then UpdateDrawingState if they are drawn: each tick that changes something, see LooksOf, and "+" the random numbers of this tick
//   moves:a:n              n ticks of 33 ms with UpdateActorState, SetSpeed and a step, as in Map::UpdateScripts: the speed, the place and the stance after each

#ifndef WORLD_VECTORS_STATE_H
#define WORLD_VECTORS_STATE_H

#include <regex>

static void WearArmor(Actor* who, const std::string& item)
{
	const int slot = Inventory::GetArmorSlot();
	who->inventory.SetSlotItemRes(ResRef(WithoutDash(item)), slot, 0, 0, 0);
	// false if the kind of armor is the one of before
	if (item != "-") who->inventory.EquipItem(slot);
}

// The table of letters is never cleared, so games without one would keep that of the demo. Each section has a process of its own.
static void ForgetLetters()
{
	for (const auto verbal : EnumIterator<Verbal>()) csound[verbal] = 0;
}

OPEN(TextDreamOf, &Game::TextDream, void (Game::*)());

static std::string ButtonsText(const Actor* who)
{
	std::string text;
	for (const int button : who->PCStats->QSlots) text += fmt::format("{}{}", text.empty() ? "" : ",", button);
	return text;
}

// Slot/ability of the quick weapons and of the quick items, and the buttons
static std::string QuickText(const Actor* who)
{
	std::string text = QuickLine(who) + " items";
	for (int i = 0; i < MAX_QUICKITEMSLOT; ++i) text += fmt::format(" {}/{}", who->PCStats->QuickItemSlots[i], who->PCStats->QuickItemHeaders[i]);
	return text + " buttons " + ButtonsText(who);
}

// The type of what an actor shows has no name, so OPEN cannot be used
using Pictures = std::vector<std::pair<Holder<Animation>, Holder<Palette>>>;
struct PicturesOf {
	friend std::pair<const Pictures*, const Pictures*> Get(PicturesOf, const Actor*);
};
template<typename STANCE, STANCE Actor::*MEMBER>
struct OpenedPictures {
	friend std::pair<const Pictures*, const Pictures*> Get(PicturesOf, const Actor* who) { return { &(who->*MEMBER).anim, &(who->*MEMBER).shadow }; }
};
template struct OpenedPictures<decltype(Actor::currentStance), &Actor::currentStance>;

// The stance, the frame of the first part, or "-" without parts, with an "e" at its end, and "s" with the frame of the first shadow. Then "*" if he is selected, and "t" with the ms of his talk and "x" with the hundredths of the circle.
static std::string LooksOf(Actor* who)
{
	const auto pictures = Get(PicturesOf(), who);
	const auto frame = [](const Pictures& parts) { return fmt::format("{}{}", parts[0].first->GetCurrentFrameIndex(), parts[0].first->endReached ? "e" : ""); };
	std::string text = fmt::format("{}.{}", int(who->GetStance()), pictures.first->empty() ? "-" : frame(*pictures.first));
	if (!pictures.second->empty()) text += "s" + frame(*pictures.second);
	if (who->IsSelected()) text += "*";
	if (who->Timers.remainingTalkSoundTime || who->sizeFactor != 1.0f) text += fmt::format("t{}x{}", who->Timers.remainingTalkSoundTime, std::lround(who->sizeFactor * 100));
	return text;
}

static bool StateField(Actor* who, const std::string& name, const std::vector<std::string>& parts)
{
	const int number = name == "voice" || name == "wears" || name == "bard" || name == "quick" ? 0 : std::stoi(parts[0], nullptr, 0);
	if (name == "voice") {
		if (!who->PCStats) who->CreateStats();
		who->PCStats->SoundSet = ResRef(parts[0]);
		if (parts.size() > 1) who->PCStats->SoundFolder = Wide(parts[1]);
	} else if (name == "mute") {
		who->StrRefs.fill(ieStrRef::INVALID);
	} else if (name == "lines") {
		for (int i = number; i < number + std::stoi(parts[1]); ++i) who->StrRefs[Verbal(i)] = ieStrRef(8000 + i);
	} else if (name == "looks") {
		who->SetAnimationID(number);
		Put(who, { { IE_ANIMATION_ID, number } });
	} else if (name == "ticks") {
		who->Ticks = number;
	} else if (name == "wears") {
		WearArmor(who, parts[0]);
	} else if (name == "state") {
		const auto part = [&](size_t i) { return i < parts.size() ? parts[i] : "-"; };
		ModalState& modal = who->*Get(ModalOf());
		modal.State = Modal(number);
		modal.Spell = ResRef(WithoutDash(part(1)));
		modal.LingeringSpell = ResRef(WithoutDash(part(2)));
		modal.LingeringCount = FieldNumber(parts, 3);
		modal.FirstApply = FieldNumber(parts, 4, 1) != 0;
		modal.LastApplyTime = FieldNumber(parts, 5);
	} else if (name == "bard") {
		who->BardSong = ResRef(parts[0]);
	} else if (name == "quick") {
		if (!who->PCStats) who->CreateStats();
		who->PCStats->QuickSpells[0] = ResRef(parts[0]);
	} else if (name == "selected") {
		core->GetGame()->SelectActor(who, number != 0, SELECT_QUIET);
	} else if (name == "does") {
		who->*Get(RunningAction()) = MakeOrder(number, 0, Point(), FieldNumber(parts, 1) != 0);
	} else if (name == "attacked") {
		who->Timers.lastAttack = number;
	} else if (name == "comment") {
		who->Timers.nextComment = number;
	} else if (name == "checked") {
		who->Timers.lastOverrideCheck = number;
	} else if (name == "goes") {
		who->SetSpeed(false);
		who->WalkTo(Point(number, std::stoi(parts[1])), 0);
	} else if (name == "elsewhere") {
		Map* other = core->GetGame()->GetMap(ResRef("ar0110"), false);
		who->GetCurrentArea()->RemoveActor(who);
		other->AddActor(who, true);
		who->SetPosition(who->Pos, false);
	} else if (name == "listener") {
		core->GetAudioDrv()->SetListenerPosition(Point(number, std::stoi(parts[1])));
	} else if (name == "quickweapon" || name == "quickitem") {
		who->CreateStats();
		PCStatsStruct& stats = *who->PCStats;
		(name == "quickitem" ? stats.QuickItemSlots.at(number) : stats.QuickWeaponSlots.at(number)) = ieWord(std::stoi(parts[1]));
		(name == "quickitem" ? stats.QuickItemHeaders.at(number) : stats.QuickWeaponHeaders.at(number)) = ieWord(std::stoi(parts[2]));
	} else if (name == "button") {
		who->CreateStats();
		who->PCStats->QSlots.at(number) = ieByte(std::stoi(parts[1]));
	} else if (name == "happy") {
		who->PCStats->Happiness = ieWordSigned(number);
	} else if (name == "drawn") {
		who->UpdateDrawingState();
	} else if (name == "trap") {
		who->SetInTrap(number);
	} else if (name == "talk") {
		who->Timers.remainingTalkSoundTime = number;
		who->Timers.lastTalkTimeCheckAt = worldClock - FieldNumber(parts, 1);
	} else {
		return false;
	}
	return true;
}

static bool StateGame(const std::string& name, int number)
{
	Game* game = core->GetGame();
	if (name == "Fight") {
		game->CombatCounter = number;
	} else if (name == "Cutscene") {
		core->GetGameControl()->SetScreenFlags(ScreenFlags::Cutscene, BitOp::OR);
	} else if (name == "Frozen") {
		core->GetGameControl()->*Get(DialogBits()) |= DF_FREEZE_SCRIPTS;
		core->*Get(ScriptsRun()) = false;
	} else if (name == "Time") {
		game->GameTime = number;
	} else if (name == "Bored") {
		game->nextBored = number;
	} else if (name == "OverrideFlag") {
		game->StateOverrideFlag = number;
	} else if (name == "OverrideTime") {
		game->StateOverrideTime = number;
	} else {
		return false;
	}
	return true;
}

// Who is to talk with whom after "run". The actions that this gives are taken away, as the port has no dialogs yet.
static std::string NewTalkers(const Fight& fight, const std::function<void()>& run)
{
	std::map<Actor*, std::pair<ieDword, size_t>> before;
	for (const auto& one : fight.people) {
		before[one.second] = { one.second->GetInternalFlag(), one.second->GetActionQueue().size() };
		one.second->objects.LastTalker = 0;
	}
	run();
	std::string text;
	for (const auto& one : fight.people) {
		Actor* who = one.second;
		while (who->GetActionQueue().size() > before[who].second) who->PopNextAction();
		who->SetInternalFlag(before[who].first, BitOp::SET);
		for (const auto& other : fight.people) {
			if (other.second->GetGlobalID() == who->objects.LastTalker) text += fmt::format(" {}>{}", one.first, other.first);
		}
	}
	return text;
}

// The kind, the spell, the lingering one and its rounds, whether the next round is the first, and the tick of the last one
static std::string ModalLine(Actor* who)
{
	const ModalState& modal = who->*Get(ModalOf());
	return fmt::format("{} {} lingers {}*{} first {} last {}", int(modal.State), Text(modal.Spell), Text(modal.LingeringSpell), int(modal.LingeringCount), int(modal.FirstApply), modal.LastApplyTime);
}

// The running action in brackets and those that wait: number(three numbers;place;objects)flags. An object has its fields up to the last one that is not 0, and its filters behind a "/".
static std::string Orders(const Scriptable* who)
{
	const auto numbers = [](const int* values, int count) {
		while (count && !values[count - 1]) --count;
		std::string text;
		for (int i = 0; i < count; ++i) text += fmt::format("{}{}", i ? "." : "", IdOrNumber(values[i]));
		return text;
	};
	const auto order = [&](const Holder<Action>& action) {
		std::string objects;
		for (const auto& object : action->objects) {
			objects += objects.empty() ? "" : ",";
			objects += object ? fmt::format("[{}/{}]", numbers(object->objectFields, MAX_OBJECT_FIELDS), numbers(object->objectFilters, MAX_NESTING)) : "-";
		}
		return fmt::format("{}({},{},{};{};{}){}", action->actionID, action->int0Parameter, action->int1Parameter, action->int2Parameter, Str(action->pointParameter), objects, action->flags);
	};
	std::string text;
	if (who->GetCurrentAction()) text = "[" + order(who->GetCurrentAction()) + "]";
	for (const auto& action : who->GetActionQueue()) text += (text.empty() ? "" : " ") + order(action);
	return text.empty() ? "-" : text;
}

static Scriptable* ObjectOf(const Fight& fight, const std::string& letter)
{
	if (letter == "door") return fight.map->TMap->GetDoor(size_t(0));
	return PersonOf(fight, letter);
}

// The book. In IWD2 the file of the actor has a number of slots in each page, so the pages without a spell are left out there.
static std::string BookOfActor(const Actor* who)
{
	const std::string text = PagesText(who->spellbook);
	return core->HasFeature(GFFlags::RULES_3ED) ? std::regex_replace(text, std::regex("[0-9.]+:[0-9/]+:\\+ "), "") : text;
}

// Somebody tries a lock or a trap that he knows.
static std::string OpenedText(const Fight& fight, Actor* who, const std::string& way, bool isDoor, int difficulty)
{
	Door* door = fight.map->TMap->GetDoor(size_t(0));
	Container* chest = fight.map->TMap->GetContainer(size_t(0));
	Highlightable* object = isDoor ? static_cast<Highlightable*>(door) : chest;
	const bool trap = way == "disarms";
	object->Trapped = object->TrapDetected = trap ? 1 : 0;
	object->TrapRemovalDiff = ieWord(difficulty);
	door->LockDifficulty = difficulty;
	chest->LockDifficulty = ieWord(difficulty);
	door->SetDoorLocked(!trap, false);
	chest->SetContainerLocked(!trap);
	Events();
	object->ClearTriggers();
	if (way == "picks") {
		object->TryPickLock(who);
	} else if (way == "bashes") {
		object->TryBashLock(who);
	} else {
		object->TryDisarm(who);
	}
	const bool locked = isDoor ? (door->Flags & DOOR_LOCKED) != 0 : (chest->Flags & CONT_LOCKED) != 0;
	return fmt::format("locked {} trapped {} {}", int(locked), object->Trapped, Triggers(object));
}

// False if this is no step of this file
static bool StateStep(const Fight& fight, Actor* who, const std::vector<std::string>& parts, std::string& answer)
{
	const std::string& name = parts[0];
	const auto number = [&](size_t i) { return int(FieldNumber(parts, i)); };
	Game* game = core->GetGame();
	answer = "-";
	if (name == "sound") {
		ResRef sound;
		const bool found = who->GetSoundFromFile(sound, Verbal(number(2)));
		answer = found ? "1 " + Text(sound) : "0";
	} else if (name == "says") {
		answer = fmt::format("{}", int(who->VerbalConstant(Verbal(number(2)), number(3))));
	} else if (name == "choose") {
		who->PlaySelectionSound(number(2) != 0);
	} else if (name == "cries") {
		who->PlayWarCry(number(2));
	} else if (name == "interacts") {
		who->Interact(number(2));
	} else if (name == "meets") {
		const Actor* other = PersonOf(fight, parts[2]);
		const auto before = RNG::getInstance().engine;
		const int kind = core->HasFeature(GFFlags::RANDOM_BANTER_DIALOGS) ? I_DIALOG : CheckInteract(who->GetScriptName(), other->GetScriptName()) & 0xff;
		RNG::getInstance().engine = before;
		bool answered = false;
		const std::string talkers = NewTalkers(fight, [&] { answered = who->GetPartyComment(other); });
		if (answered != (kind != I_NONE)) Fail(__LINE__);
		answer = fmt::format("{}{}", kind, talkers);
	} else if (name == "banter") {
		bool answered = false;
		const std::string talkers = NewTalkers(fight, [&] { answered = game->CheckPartyBanter(); });
		answer = fmt::format("{}{}", int(answered), talkers);
	} else if (name == "stands") {
		who->SetStance(number(2));
	} else if (name == "turns") {
		who->SetOrientation(who->Pos, Point(number(2), number(3)), false);
	} else if (name == "wears") {
		WearArmor(who, parts[2]);
	} else if (name == "expands") {
		game->SetExpansion(0);
	} else if (name == "walks") {
		who->SetSpeed(false);
		who->WalkTo(Point(number(2), number(3)), 0);
		for (int i = 0; i < number(4); ++i) fight.map->DoStepForActor(who, ++game->GameTime);
	} else if (name == "modal") {
		who->SetModal(Modal(number(2)), number(3) != 0);
		answer = ModalLine(who);
	} else if (name == "song") {
		who->SetModalSpell(Modal(number(2)), ResRef(WithoutDash(parts[3])));
		answer = ModalLine(who);
	} else if (name == "consolidates") {
		game->ConsolidateParty();
		answer = ModalLine(who);
	} else if (name == "rounds") {
		answer.clear();
		std::string before = ModalLine(who);
		for (int i = 0; i < number(2); ++i) {
			++game->GameTime;
			(who->*Get(ModalStep()))(game->GameTime);
			const std::string now = ModalLine(who);
			if (now != before) answer += fmt::format("{}: {}, ", game->GameTime.load(), now);
			before = now;
		}
		answer += fmt::format("comment {}", who->Timers.nextComment);
	} else if (name == "hide") {
		const unsigned int light = who->GetCurrentArea()->GetLightLevel(who->Pos);
		answer = fmt::format("{} light {}", int(who->TryToHide()), int(light));
	} else if (name == "turned") {
		who->Turn(ObjectOf(fight, parts[2]), ieDword(number(3)));
		answer = Orders(who);
	} else if (name == "device") {
		answer = fmt::format("{}", int(who->TryUsingMagicDevice(gamedata->GetItem(ResRef(parts[2])), number(3))));
	} else if (name == "panics") {
		who->Panic(ObjectOf(fight, parts[2]), PanicMode(number(3)), number(4) != 0);
		answer = fmt::format("selected {} {}", int(who->IsSelected()), Orders(who));
	} else if (name == "morale") {
		who->SetBase(IE_MORALE, ieDword(number(2)));
		answer = Orders(who);
	} else if (name == "forced") {
		const bool forced = who->OverrideActions();
		answer = fmt::format("{} {} checked {}", int(forced), Orders(who), who->Timers.lastOverrideCheck);
	} else if (name == "scripts") {
		who->ExecuteScript(MAX_SCRIPTS);
		answer = fmt::format("{} checked {} bored {} comment {}", Orders(who), who->Timers.lastOverrideCheck, game->nextBored, who->Timers.nextComment);
	} else if (name == "idles") {
		who->IdleActions(number(2) != 0);
		answer = fmt::format("comment {}", who->Timers.nextComment);
	} else if (name == "learns") {
		const int learned = who->LearnSpell(ResRef(parts[2]), ieDword(number(3)), int(FieldNumber(parts, 4, -1)), int(FieldNumber(parts, 5, -1)));
		answer = fmt::format("{} {}", learned, BookOfActor(who));
	} else if (name == "clab") {
		who->ApplyClab(ResRef(parts[2]), ieDword(number(3)), number(4), 0);
		answer = BookOfActor(who);
	} else if (name == "picks" || name == "bashes" || name == "disarms") {
		answer = OpenedText(fight, who, name, parts[2] == "door", number(3));
	} else if (name == "dreams") {
		(game->*Get(TextDreamOf()))();
		answer = fmt::format("{} {}", Text(game->TextScreen), BookOfActor(who));
	} else if (name == "shows") {
		answer = QuickText(who);
	} else if (name == "slots") {
		who->ReinitQuickSlots();
		answer = QuickText(who);
	} else if (name == "buttons") {
		who->InitButtons(ieDword(number(2)), number(3) != 0);
		answer = ButtonsText(who);
	} else if (name == "sets" || name == "reputes") {
		if (name == "sets") {
			who->SetBase(number(2), ieDword(number(3)));
		} else {
			game->SetReputation(ieDword(number(2)));
		}
		answer = fmt::format("place {} happy {} buttons {}", int(who->InParty), who->PCStats->Happiness, ButtonsText(who));
	} else if (name == "feat") {
		who->SetFeatValue(Feat(number(2)), number(3), number(4) != 0);
		answer = fmt::format("{}", who->GetFeat(Feat(number(2))));
	} else if (name == "featbit") {
		who->SetFeat(Feat(number(2)), number(3) ? BitOp::OR : BitOp::NAND);
		answer = fmt::format("{}", who->GetFeat(Feat(number(2))));
	} else if (name == "updates") {
		answer.clear();
		std::string before;
		for (int i = 1; i <= number(2); ++i) {
			worldClock += FRAME_MS;
			++game->GameTime;
			auto engine = RNG::getInstance().engine;
			who->UpdateActorState();
			if (number(3)) who->UpdateDrawingState();
			int draws = 0;
			for (; engine != RNG::getInstance().engine; ++draws) engine();
			const std::string now = LooksOf(who);
			if (now != before || draws) answer += fmt::format("{}{}:{}", answer.empty() ? "" : " ", i, now) + (draws ? fmt::format("+{}", draws) : "");
			before = now;
		}
	} else if (name == "moves") {
		answer.clear();
		for (int i = 0; i < number(2); ++i) {
			worldClock += FRAME_MS;
			++game->GameTime;
			who->UpdateActorState();
			who->SetSpeed(false);
			fight.map->DoStepForActor(who, game->GameTime);
			answer += fmt::format("{}{} at {} {}", i ? "; " : "", who->GetSpeed(), Str(who->Pos), int(who->GetStance()));
		}
	} else {
		return false;
	}
	return true;
}

// ---- T606, T690 ----

static std::string EachSound(const std::vector<int>& numbers)
{
	std::string steps;
	for (const int number : numbers) steps += fmt::format(" sound:a:{}", number);
	return steps;
}

static void CreatureSounds(Section& s, const std::string& game)
{
	const std::string all = "|" + EachSound({ 99, 18, 19, 9, 62, 26, 27, 28, 29, 30, 31, 98, 17, 14, 15, 16, 69, 0, 20 });
	const std::string start = "a+600,900 a%mute=1";
	// the lines of the dead, of those who sleep and of the silenced
	std::vector<std::string> cases = Both(Times(6, all), { "a.STATE_ID=1 " + all, "a.STATE_ID=0x1000 " + all, "a.STATE_ID=0x800 " + all });
	if (game == "pst") {
		cases = Both(cases, { ":Fight=1 " + all, ":Fight=1 " + all, "a%looks=0x7004 " + all, "a%looks=0x7005 " + all });
	} else {
		// a name in anisndex.2da, a table with 9 rows, none
		cases = Both(cases, { "a%looks=0x7101 " + all, "a%looks=0x7101 " + all, "a%looks=0x7F00 " + all, "a%looks=0x7F01 " + all, "a.ANIMATION_ID~0x7101 " + all });
	}
	std::vector<std::string> chosen;
	for (const char* words : { "", "a%lines=26,3", "a%lines=16,3", "a%lines=30,3" }) {
		for (const char* frequency : { "0", "1", "2", "3", "4", "5" }) chosen.push_back(fmt::format("{} :Selection_Sounds_Frequency={} | choose:a:0*8", words, frequency));
		chosen.push_back(fmt::format("{} :Selection_Sounds_Frequency=1 | choose:a:1*3", words));
	}
	chosen = Both(chosen, Each({ "a.STATE_ID=1", "a.STATE_ID=1 :Selection_Sounds_Frequency=5", "a.STATE_ID=0x1000", "a.STATE_ID=0x1000 :Selection_Sounds_Frequency=5" }, "choose:a:0*8 choose:a:1"));
	const std::vector<std::string> cries {
		"| cries:a:5*3",
		"a.EA=255 | cries:a:5*3",
		"a%lines=9,5 | cries:a:5*3",
		"a%lines=3,5 | cries:a:5*3",
		"a.STATE_ID=1 | cries:a:5",
		"a.STATE_ID=0x1000 | cries:a:5",
		":Attack_Sounds=0 | cries:a:5",
	};
	const std::string hurt = "a+600,900 t+620,900 a%mute=1 t%mute=1 t.CLASS=2 t.HITPOINTS=100 t.MAXHITPOINTS=100";
	std::vector<std::string> swings = Times(4, "| attack:a:t*3");
	// item type 62 has no row in some games, so that the last sound is not one of a weapon
	swings = Both(swings, Times(4, "a@w0:sclaws/w0 | attack:a:t*3"));
	swings = Both(swings, { "a@w0:wbow,q0:warrow*20/q0 | attack:a:t*2", "a.STATE_ID=0x1000 | attack:a:t*2", "a@-/- | attack:a:t*2" });
	Fights(s, {
			  { game, "-", start, cases },
			  { game, "-", "a+600,900 a%mute=1 :Subtitles=1", chosen },
			  { game, "-", "a+600,900,p b+700,900,p a%mute=1 b%mute=1 :Subtitles=1 :Selection_Sounds_Frequency=5", { "| choose:a:0*12 choose:b:0*4", "a%lines=63,2 b%lines=26,2 | choose:a:0*12 choose:b:0*4", "a%lines=30,2 b%slot=6 | choose:a:0*12 choose:b:0*4" } },
			  { game, "-", "a+600,900 a%mute=1 :Subtitles=1", cries },
			  { game, "-", "a+600,900,p a%mute=1 :Subtitles=1", cries },
			  { game, "-", hurt, Times(4, "| damage:t:7:16:a*3") },
			  { game, "-", twoPeople + " a%mute=1 t%mute=1 a.HITBONUS=50 t.HITPOINTS=100 t.MAXHITPOINTS=100 t.CLASS=2", swings },
		  },
	       false, "state");
}

// ---- T691 ----

static std::vector<std::string> VoiceCases(const std::string& game)
{
	const std::string many = "| says:a:9:5*3 says:a:26:7*4 says:a:26:3*2 says:a:32:3 says:a:14:1 says:a:18:1 says:a:19:1 says:a:20:1 says:a:63:4*2 says:a:53:2 says:a:0:1 says:a:74:1";
	std::vector<std::string> sets;
	if (game == "how" || game == "iwd2") {
		sets = { "HAFT_,HAFT", "SOME_,SOME", "NONE_,NONE" };
	} else {
		sets = { "MAIN", "NUM", "NONE" };
	}
	std::vector<std::string> cases;
	for (const auto& set : sets) cases.push_back(fmt::format("a%voice={} {}", set, many));
	const std::string voice = "a%voice=" + sets[game == "bg1" || game == "bg2" || game == "pst" ? 1 : 0];
	const std::string some = "| says:a:9:5 says:a:26:7 says:a:19:1 says:a:18:1";
	for (const char* words : { "a.STATE_ID=1", "a.STATE_ID=0x1000", "a.EA=255", "a.EA=199", "a.EA=200", "a%slot=2", "a%slot=2 a.EA=255", "a%slot=7", ":Dialog=1", ":Cutscene=1", "a%area=1", ":Subtitles=0" }) {
		cases.push_back(fmt::format("{} {} {}", voice, words, some));
	}
	// the text is taken if there is one and he is not made by the player
	for (const char* lines : { "a%lines=9,30", "a%lines=0,99", "a%lines=10,1 a%lines=19,1" }) {
		cases.push_back(fmt::format("{} {} {}", voice, lines, some));
		cases.push_back(fmt::format("{} {} a.MC_FLAGS=0x800 {}", voice, lines, some));
	}
	return cases;
}

static void Voices(Section& s, const std::string& game)
{
	const std::string start = "a+600,900 a%mute=1 :Subtitles=1";
	const std::string plain = "| says:a:9:5*4 says:a:26:7*4 says:a:19:1 says:a:18:1 says:a:63:4 says:a:62:1 says:a:59:1";
	std::vector<FightGroup> groups {
		{ game, "-", start, VoiceCases(game) },
		{ game, "-", start, {
					    plain,
					    "a%lines=0,99 " + plain,
					    "a%lines=9,2 a%lines=12,2 a%lines=27,2 a%lines=17,4 " + plain,
					    "a%lines=3,2 a%lines=6,1 a%lines=26,1 a%lines=16,3 a%lines=34,4 " + plain,
					    "a%lines=0,99 a.STATE_ID=1 " + plain,
					    "a%lines=0,99 a.STATE_ID=0x1000 " + plain,
					    "a%lines=0,99 a%slot=1 " + plain,
					    "a%lines=0,99 a%area=1 " + plain,
				    } },
	};
	if (game == "bg1" || game == "bg2" || game == "pst") {
		const std::string letters = "| says:a:9:1 says:a:10:1 says:a:9:5*3 says:a:12:1 says:a:26:3*2 says:a:14:1 says:a:18:1 says:a:19:1 says:a:35:1 says:a:53:1 says:a:54:1";
		// the letter does not fit behind a name with 8 characters
		groups.push_back({ game, "letters", start, { "a%voice=LTR " + letters, "a%voice=LONGNAME " + letters, "a%voice=MAIN " + letters } });
		// a number that MAIN does not have is looked for by the name of the set
		groups.push_back({ game, "odd", start, { "a%voice=MAIN | says:a:12:1 says:a:9:1 says:a:44:3*3" } });
	}
	Fights(s, groups, false, "state");
}

// ---- T692 ----

static void WordsBetweenMembers(Section& s, const std::string& game)
{
	const std::string start = "a+600,900,p b+700,900,p a$SPEAKER :Subtitles=1 a%mute=1 b%mute=1 a%lines=44,17 b%lines=44,17";
	std::vector<std::string> cases;
	for (const char* name : { "SPEC", "COMP", "INSU", "STAR", "RINS", "RCOM", "ODD", "SPEC1", "COMP2", "INSU3", "SPEC4", "NOBODY" }) cases = Both(cases, Times(2, fmt::format("b${} | meets:a:b", name)));
	// LAST and BLANKS have letters without a number behind them, which gives a verbal constant that does not exist
	for (const char* name : { "MANY", "FIXED", "ANSW", "LAST", "BLANKS" }) cases = Both(cases, Times(3, fmt::format("b${} | meets:a:b*4", name)));
	const std::vector<std::string> others {
		"a$NOBODY b$SPEC | meets:a:b",
		"b$COMP a.STATE_ID=1 | meets:a:b",
		"b$INSU b.STATE_ID=0x1000 | meets:a:b",
	};
	std::string kinds = "|";
	for (int kind = 0; kind <= 7; ++kind) kinds += fmt::format(" interacts:a:{0}*2 interacts:a:{1} interacts:a:{2} interacts:a:{3}", kind, kind + 0x100, kind + 0x200, kind + 0x300);
	// b answers with TALKER, c with SPEAKER, d to nobody
	const std::string four = "a+600,900,p b+700,900,p c+800,900,p d+900,900,p :Subtitles=1 :Time=600 a%mute=1 b%mute=1 c%mute=1 d%mute=1 a%lines=44,17 b%lines=44,17 c%lines=44,17 d%lines=44,17 a$SPEC1 b$TALKER c$COMP d$SPEAKER";
	const std::string often = "| banter:a*16 tick:1 banter:a tick:9 banter:a*4";
	Fights(s, {
			  { game, "-", start, Both(cases, others) },
			  { game, "-", "a+600,900,p a%mute=1 :Subtitles=1", { kinds, "a%lines=44,17 " + kinds, "a%lines=45,1 a%lines=47,2 a%lines=52,1 a%lines=55,1 a%lines=60,1 " + kinds } },
			  { game, "-", four, Both(Times(3, often), {
									   "b.MC_FLAGS=0x800 d.MC_FLAGS=0x800 " + often,
									   "a.STATE_ID=1 c.STATE_ID=0x800 " + often,
									   "b%area=1 " + often,
									   ":Fight=5 " + often,
									   ":Cutscene=1 " + often,
								   }) },
			  { game, "-", "a+600,900,p a$SPEAKER :Time=600", { "| banter:a*4" } },
		  },
	       false, "state");
}

static void ArmorSounds(Section& s, const std::string& game)
{
	const std::string turns = "| turns:a:700:900 turns:a:700:900 turns:a:500:900 turns:a:600:1000 turns:a:600:800 stands:a:7 stands:a:7 stands:a:0 stands:a:0 stands:a:99 stands:a:1";
	std::vector<std::string> cases;
	for (const char* item : { "sleath", "schain", "splate", "splain", "srobe", "snone", "-" }) cases.push_back(fmt::format("a%wears={} {}", item, turns));
	const std::string plate = "a%wears=splate ";
	const std::vector<std::string> conditions {
		"a%ticks=0 ",
		":Footsteps=0 ",
		":Footsteps=0 a%slot=1 ",
		"a.STATE_ID=0x1000 ",
		"a.STATE_ID=1 ",
		":Fight=1 ",
	};
	for (const auto& one : conditions) cases.push_back(plate + one + turns);
	cases.push_back("| turns:a:700:900 wears:a:schain turns:a:500:900 wears:a:srobe turns:a:700:900 wears:a:splate turns:a:500:900 wears:a:- turns:a:700:900 wears:a:sleath turns:a:500:900");
	// he turns while he walks
	cases.push_back(plate + "| walks:a:700:1000:30 walks:a:600:850:30");
	// mages
	const char* looks = game == "pst" ? "0x7201" : "0x6200";
	for (const char* item : { "splate", "srobe", "sleath", "-" }) cases.push_back(fmt::format("a%looks={} a%wears={} {}", looks, item, turns));
	Fights(s, { { game, "-", "a+600,900 a%ticks=1", cases } }, false, "state");
}

// startpos.2da has the directions 4, 8 and 12
static void StartOfExpansion(Section& s, const std::string& game)
{
	const std::string start = "a+600,900,p b+700,900,p c+800,900,p a%ticks=1 b%ticks=1 c%ticks=1 a%wears=sleath b%wears=schain c%wears=splate";
	const std::string expands = "| expands:a";
	std::vector<std::string> cases { expands + "*2" };
	// one or all look there already, a slot that is not the place in the list, and what makes the armor silent
	for (const char* words : { "a>4 ", "b>8 ", "c>12 ", "a>4 b>8 c>12 ", "a%slot=3 c%slot=1 ", "a%wears=splate c%wears=sleath ", "b%ticks=0 ", "b.STATE_ID=0x1000 ", ":Fight=1 ", ":Footsteps=0 " }) cases.push_back(words + expands);
	Fights(s, { { game, "expansion", start, cases } }, false, "state");
}

// ---- T693 ----

static void ModalRounds(Section& s, const std::string& game)
{
	const std::string bard = game == "iwd2" ? "a.LEVELBARD=5 a.CLASSLEVELSUM=6 " : "a.CLASS=5 a.LEVEL=5 ";
	const std::string able = bard + "a.TRAPS=50 a.TURNUNDEADLEVEL=5 a.STEALTH=90 a.HIDEINSHADOWS=90 ";
	const std::string feat = fmt::format("a^{} ", int(Feat::LingeringSong));
	std::vector<std::string> cases;
	for (int kind = 1; kind <= 5; ++kind) {
		const std::string starts = fmt::format("| modal:a:{0}:1 song:a:{0}:- rounds:a:330", kind);
		// he can, he can and is selected, he cannot
		for (const auto& one : { able, able + "a%selected=1 ", std::string("a.TRAPS=0 a.TURNUNDEADLEVEL=0 a.STEALTH=0 a.HIDEINSHADOWS=0 ") }) cases.push_back(one + starts);
	}
	const auto add = [&](const std::string& words, const std::string& steps) { cases.push_back(able + words + " | " + steps); };
	const std::string songs = "modal:a:1:1 song:a:1:- rounds:a:110";
	add("a.STATE_ID=0x1000", songs);
	add(fmt::format("a.STATE_ID=0x1000 a^{}", int(Feat::SubvocalCasting)), songs);
	add("a.STATE_ID=0x1000 a#157", songs);
	// what is below 0 counts as a large number
	add("a.TRAPS=-5", "modal:a:2:1 song:a:2:- rounds:a:110");
	add("a.TURNUNDEADLEVEL=-5", "modal:a:4:1 song:a:4:- rounds:a:110");
	// who can do nothing. The round of before goes on when he can again
	for (const char* words : { "a.HELD=1", "a.CASTERHOLD=1", "a.STATE_ID=1", "a.STATE_ID=2", "a.STATE_ID=4", "a.STATE_ID=0x20", "a.STATE_ID=0x80", "a.STATE_ID=0x800", "a.STATE_ID=0x80000000", "a.STATE_ID=0x40000" }) add(std::string(words) + " a%state=4,TURN", "rounds:a:210");
	// songs that linger
	add(feat + "a%selected=1", songs + " modal:a:0:1 rounds:a:330");
	add(feat, songs + " modal:a:4:1 song:a:4:- rounds:a:330");
	add(feat, songs + " modal:a:2:1 song:a:2:- rounds:a:330");
	add(feat, songs + " modal:a:1:1 rounds:a:110 modal:a:4:0 modal:a:0:0 rounds:a:110");
	add("", songs + " modal:a:0:1 rounds:a:110");
	add("a.HELD=1 a%state=4,TURN,SPWI101,2", "rounds:a:330");
	add("a%state=0,-,-,2", "rounds:a:210");
	// the same state again, and one that there is not
	const std::string again = "modal:a:2:1 modal:a:2:0 modal:a:2:0 modal:a:2:1 modal:a:4:0 modal:a:0:0 modal:a:0:1 modal:a:7:1";
	add("", again);
	add("a%selected=1", again);
	add("a%selected=1 :Feedback=0", again + " modal:a:2:1 song:a:2:- rounds:a:110");
	for (const char* effects : { "a!State:Hasted,0,0", "a!State:Hasted,0,1", "a!State:Hasted,0,2", "a!State:Slowed,0,0", "a!State:Slowed,0,0 a!State:Hasted,0,1", "a!State:Slowed,0,0 a!State:Hasted,0,2" }) add(std::string(effects) + " a%state=4,TURN", "rounds:a:410");
	add("a%state=2,FINDTRAP,-,0,1,36050", "rounds:a:210");
	add("a%state=2,FINDTRAP,-,0,1,36001", "rounds:a:210");
	add("a%state=2,FINDTRAP,-,0,0,0", "rounds:a:210");
	// others tell it only if they belong to the party
	for (const char* words : { "t.EA=255", "t.EA=4", "t.EA=3", "t.EA=5" }) add(std::string(words) + " t.TRAPS=50 t%state=2,FINDTRAP", "rounds:t:110");
	add("t.EA=3 t%state=2,FINDTRAP", "rounds:t:110");
	add("a%state=2,-", "rounds:a:210");
	add("a%state=4,*", "rounds:a:210");
	add("", "song:a:1:- song:a:1:SPWI101 song:a:2:- song:a:7:- song:a:3:-");
	add("a%bard=wsong", "song:a:1:- song:a:2:- song:a:1:SPWI101");
	// what the first quick spell of the party does
	for (const char* words : { "", "a%quick=wsong", "a%quick=spwi101", "a%quick=wsong a%bard=spwi102", "a%bard=spwi102" }) add(std::string(words) + " a%state=1,-", "consolidates:a");
	add("a%quick=wsong a%state=4,-", "consolidates:a");
	// all who are near, but not the dead and those who are far
	add("t.STATE_ID=0x800 a%state=1,SONG", "rounds:a:110");
	add("t=1500,1000 a%state=1,SONG", "rounds:a:110");
	add("a.STATE_ID=0x40000 a.VISUALRANGE=2 a%state=1,SONG", "rounds:a:110");
	// the end of an attack
	for (const char* words : { "", "t.STATE_ID=0x800", "t%area=1", "t%stance=10", "t%looks=0x3000", "t%looks=0x3000 t%stance=10" }) add(std::string("a%target=t a%attacked=35990 ") + words, "rounds:a:1");
	add("a%target=t a%attacked=36000 t.STATE_ID=0x800", "rounds:a:1 rounds:a:1");
	add("a%target=t a%attacked=0 t.STATE_ID=0x800", "rounds:a:2");
	add("a%attacked=35990", "rounds:a:2");
	std::vector<FightGroup> groups { { game, "-", "a+600,900,p m+700,1000,p t+620,900 a.VISUALRANGE=28 a%selected=0 a%comment=100", cases } };
	if (game == "bg2") {
		// only the enhanced editions have the effect
		const std::string both = "a!ModalStateCheck,0,0,0,0,0,0,-,spwi101 a!State:Slowed,0,0,0,0,0,0,-,spwi101 a!State:Hasted,0,0,0,0,0,0,-,spwi102 ";
		groups.push_back({ "bg2ee", "-", "a+600,900,p a%comment=100", {
										      "a%state=3,SNEAK " + both + "| modal:a:3:1 modal:a:4:1 modal:a:0:1",
										      "a%state=0,- " + both + "| modal:a:0:1",
										      "a%state=3,SNEAK " + both + "| walks:a:700:1000:20",
										      "a%state=3,SNEAK | walks:a:700:1000:20",
									      } });
	}
	Fights(s, groups, false, "state");
}

// ---- T694 ----

static void Hiding(Section& s, const std::string& game)
{
	const std::string skills = "a.STEALTH=60 a.HIDEINSHADOWS=60 ";
	const std::string low = "a.STEALTH=9 a.HIDEINSHADOWS=9 ";
	const std::string six = "| hide:a*6";
	std::vector<std::string> alone;
	for (const char* words : { "", ":Time=54000 ", "a=300,300 ", "a=300,300 :Time=54000 ", "a=1500,1000 ", "a=1500,1000 :Time=54000 ", "a=1000,300 :Time=54000 " }) {
		alone.push_back(skills + words + six);
		alone.push_back(low + words + six);
	}
	for (const char* words : { "a.STEALTH=0 a.HIDEINSHADOWS=0 ", "a.STEALTH=90 a.HIDEINSHADOWS=20 ", "a.STEALTH=20 a.HIDEINSHADOWS=90 ", "a.STEALTH=250 a.HIDEINSHADOWS=250 " }) alone.push_back(words + six);
	for (const char* words : { "a.DISABLEDBUTTON=1 ", "a.DISABLEDBUTTON=2 ", "a.LUCK=-30 ", "a.LUCK=30 ", "a@w0:wsword,a:warmor/w0 ", "a@w0:wsword,a:cchain/w0 ", "a=100,300 ", "a=200,1100 ", "a=900,600 ", "a=1200,1200 ", "a=1800,500 ", "a=400,1500 ", "a%lines=70,1 ", "a%lines=70,1 a.STATE_ID=0x10 ", "a.STATE_ID=0x1000 a%lines=70,1 " }) alone.push_back(skills + words + six);
	if (game == "iwd2") {
		for (int race = 1; race <= 9; ++race) alone.push_back(fmt::format("{}:Time=54000 a.RACE={} {}", low, race, six));
	}
	std::vector<std::string> watched;
	for (const char* words : {
		     "",
		     "t.EA=128 ",
		     "t.EA=2 ",
		     "a.EA=255 t.EA=2 ",
		     "a.EA=255 ",
		     "a.EA=128 ",
		     "a.EA=128 a.STATE_ID=0x10 ",
		     "t=1500,1000 ",
		     "t.STATE_ID=0x40000 ",
		     "t.STATE_ID=0x800 ",
		     "t.STATE_ID=0x10 ",
		     "t.VISUALRANGE=1 ",
		     "a.CLASS=4 a.LEVEL=9 a.LEVELTHIEF=9 a.KIT=0x21 ",
		     "a.CLASS=4 a.LEVEL=9 a.LEVELTHIEF=9 a.KIT=0x4021 ",
		     "a.CLASS=2 a.KIT=0x4021 ",
		     "a.DISABLEDBUTTON=1 ",
	     }) watched.push_back(skills + words + six);
	// he is hidden already: who sees him, who hears him
	const std::string hidden = "a.STATE_ID=0x10 ";
	for (const char* words : {
		     "",
		     "t.CLASSLEVELSUM=20 ",
		     "t.CLASSLEVELSUM=20 t.WIS=25 ",
		     "t.CLASSLEVELSUM=20 t.SEARCH=30 ",
		     "t.SEARCH=70 ",
		     "t.SEARCH=70 t.STATE_ID=0x800 ",
		     "t.SEARCH=70 t.STATE_ID=0x80 ",
		     "t.SEARCH=70 t=1500,1000 ",
		     "t.SEARCH=70 t.EA=128 ",
		     "a.EA=128 t.SEARCH=70 ",
		     "a.EA=255 t.SEARCH=70 ",
		     "a.EA=255 t.EA=2 t.SEARCH=70 ",
		     "t.SEARCH=30 b+560,900 b.VISUALRANGE=28 b.EA=255 b.SEARCH=45 ",
		     "t.SEARCH=45 b+560,900 b.VISUALRANGE=28 b.EA=255 b.SEARCH=30 ",
		     "a%goes=700,1000 t.SEARCH=20 ",
		     "a%goes=700,1000 a.STEALTH=20 t.SEARCH=20 ",
		     "a%goes=700,1000 a.STEALTH=20 t.SEARCH=20 t#38 ",
		     "a%goes=700,1000 a.STEALTH=20 a.HIDEINSHADOWS=20 t.SEARCH=20 t.STATE_ID=0x40000 t.VISUALRANGE=1 ",
		     "a%goes=700,1000 a.STEALTH=20 t.SEARCH=20 t.STATE_ID=0x20 ",
		     "a@w0:wsword,a:warmor/w0 t.SEARCH=50 ",
		     "a.LUCK=-30 t.SEARCH=50 ",
	     }) watched.push_back(skills + hidden + words + six);
	Fights(s, {
			  { game, "-", "a+600,900,p :EnableRollFeedback=1 :Subtitles=1 a%mute=1", alone },
			  { game, "-", "a+600,900,p t+640,900 a.VISUALRANGE=28 t.VISUALRANGE=28 t.EA=255 :EnableRollFeedback=1 :Subtitles=1 a%mute=1", watched },
		  },
	       false, "state");
}

static void MagicDevices(Section& s, const std::string& game)
{
	const std::string start = "a+600,900,p t+620,900 :EnableRollFeedback=1 a.HITPOINTS=90 a.MAXHITPOINTS=90 a.CHR=14 a.LEVELFIGHTER=0 a.CLASSLEVELSUM=5";
	const std::string thief = "a.CLASS=9 a.LEVELTHIEF=5 ";
	const std::string singer = "a.CLASS=2 a.LEVELBARD=5 ";
	std::vector<std::string> cases;
	for (const char* item : { "dwand", "dscroll", "dbard", "dwizard", "dother", "wwand" }) {
		const std::string steps = fmt::format("| device:a:{0}:0*3 device:a:{0}:1*3", item);
		cases.push_back(thief + "a.MAGICDEVICE=5 " + steps);
		cases.push_back(singer + "a.MAGICDEVICE=5 " + steps);
		cases.push_back(fmt::format("a.CLASS=5 a.LEVELFIGHTER=5 a.MAGICDEVICE=5 {}", steps));
	}
	for (const char* words : {
		     // a second class that is useless, and one that is not
		     "a.CLASS=9 a.LEVELTHIEF=3 a.LEVELFIGHTER=2 a.MAGICDEVICE=5 ",
		     "a.CLASS=9 a.LEVELTHIEF=3 a.LEVELMAGE=2 a.MAGICDEVICE=5 ",
		     "a.CLASS=2 a.LEVELBARD=3 a.LEVELMAGE=2 a.MAGICDEVICE=5 ",
		     // skills and what changes them
		     "a.CLASS=9 a.LEVELTHIEF=5 a.MAGICDEVICE=1 ",
		     "a.CLASS=9 a.LEVELTHIEF=5 a.MAGICDEVICE=30 ",
		     "a.CLASS=9 a.LEVELTHIEF=5 a.MAGICDEVICE=5 a.CHR=20 ",
		     "a.CLASS=9 a.LEVELTHIEF=5 a.MAGICDEVICE=9 a.CHR=4 ",
		     "a.CLASS=9 a.LEVELTHIEF=5 a.MAGICDEVICE=5 a.LUCK=3 ",
		     "a.CLASS=9 a.LEVELTHIEF=5 a.MAGICDEVICE=5 a.LUCK=-3 ",
		     "a.CLASS=9 a.LEVELTHIEF=5 a.MAGICDEVICE=5 a.RESISTMAGIC=50 ",
		     "a.CLASS=9 a.LEVELTHIEF=5 a.MAGICDEVICE=5 a.HITPOINTS=2 ",
		     "a.CLASS=9 a.LEVELTHIEF=5 a.MAGICDEVICE=5 :Feedback=0 ",
		     "a.CLASS=9 a.LEVELTHIEF=5 a.MAGICDEVICE=5 :EnableRollFeedback=0 ",
	     }) {
		cases.push_back(std::string(words) + "| device:a:dwand:0*3");
		cases.push_back(std::string(words) + "| device:a:dwizard:0*3");
	}
	// the weapon in his hand is a magic device
	for (int i = 0; i < 4; ++i) cases.push_back(thief + "a.MAGICDEVICE=5 a@w0:dclub/w0 a.HITBONUS=50 t.HITPOINTS=100 t.MAXHITPOINTS=100 | attack:a:t*3");
	Fights(s, { { game, "-", start, cases } }, false, "state");
}

static void TurningUndead(Section& s, const std::string& game)
{
	const bool levels = game == "iwd2";
	const auto level = [&](const char* stat, int number) { return levels ? fmt::format("t.LEVELFIGHTER=0 t.{}={} t.CLASSLEVELSUM={} ", stat, number, number) : fmt::format("t.LEVEL={} ", number); };
	const std::string undead = "t.GENERAL=4 t.CLASS=2 ";
	const std::string evil = "a.ALIGNMENT=0x13 ";
	const std::string good = "a.ALIGNMENT=0x11 ";
	const std::string steps = "| turned:t:a:10";
	std::vector<std::string> cases;
	for (const int number : { 1, 3, 4, 6, 7, 8, 10, 11 }) {
		for (const auto& side : { good, evil }) cases = Both(cases, Times(2, undead + side + level("LEVELFIGHTER", number) + steps));
	}
	const std::string easy = undead + level("LEVELFIGHTER", 1);
	for (const char* words : { "a.ALIGNMENT=0x13 t=1500,1000 ", "a.STATE_ID=0x10 ", "a.STATE_ID=0x800 ", "t.STATE_ID=0x40000 ", "a.ALIGNMENT=0x23 ", "a.ALIGNMENT=0x12 " }) cases.push_back(easy + words + steps);
	cases.push_back(easy + "| turned:t:a:0 turned:t:a:1 turned:t:door:10");
	cases.push_back(easy + "t.STATE_ID=4 t%does=85 | turned:t:a:5*2");
	// the living, and paladins
	const std::string paladin = std::string("t.GENERAL=1 t.CLASS=") + (levels ? "7 " : "6 ");
	std::vector<std::string> living { "t.GENERAL=1 t.CLASS=2 " + evil + level("LEVELFIGHTER", 1) + steps };
	for (const int number : { 1, 4, 6 }) {
		for (const auto& side : { good, evil }) living = Both(living, Times(2, paladin + side + level("LEVELPALADIN", number) + steps));
	}
	living.push_back(paladin + evil + level("LEVELPALADIN", 1) + "| turned:t:door:10 turned:t:a:7");
	const std::string start = "a+600,900,p t+640,900 a.VISUALRANGE=28 t.VISUALRANGE=28 a.CLASS=3 a.LEVEL=9 t.HITPOINTS=30 t.MAXHITPOINTS=30";
	Fights(s, {
			  { game, "orders", start, Both(cases, living) },
			  // the spell is there, but the actions are those of the demo
			  { game, "panic", start, Both(living, { undead + good + level("LEVELFIGHTER", 5) + steps }) },
		  },
	       false, "state");
}

// ---- T695 ----

static void Panics(Section& s, const std::string& game)
{
	std::vector<std::string> cases;
	for (const char* words : { "", "t%lines=1,5 a%lines=1,5 a%selected=1 :Subtitles=1 " }) {
		for (int mode = 0; mode <= 3; ++mode) {
			for (const char* other : { "a", "-", "door" }) cases.push_back(fmt::format("{}| panics:t:{}:{}:0 panics:t:{}:{}:1", words, other, mode, other, mode));
			cases.push_back(fmt::format("{}| panics:a:t:{}:1", words, mode));
		}
	}
	for (const char* words : { "t.STATE_ID=0x800", "t%flags=8", "t.STATE_ID=4", "t.STATE_ID=4 t%action=1", "t.STATE_ID=4 t%does=63", "t.STATE_ID=4 t%does=184", "t.STATE_ID=4 t%does=85", "t.STATE_ID=4 t%does=124", "t.STATE_ID=4 t%does=29", "t.STATE_ID~4", "t%does=63,1 t%action=1", "t%does=85", "t.STATE_ID=0x1000 t%lines=1,5 :Subtitles=1" }) {
		cases.push_back(std::string(words) + " | panics:t:a:2:1");
		cases.push_back(std::string(words) + " | panics:t:a:1:1");
	}
	for (const char* words : { "a.STATE_ID=4", "a.STATE_ID=0x800", "a.EA=255" }) cases.push_back(fmt::format("a%selected=1 {} | panics:a:t:2:1", words));
	// the reaction to the morale, with somebody who attacked, and without
	const std::string breaks = "t.MORALE=10 t.MORALEBREAK=5 ";
	std::vector<std::string> morale = Times(6, breaks + "t%attacker=a | morale:t:3 morale:t:9");
	morale = Both(morale, Times(3, breaks + "| morale:t:3"));
	morale.push_back(breaks + "t%attacker=a a%area=1 | morale:t:3");
	morale = Both(morale, Times(3, "a.MORALE=10 a.MORALEBREAK=5 a%attacker=t a%selected=1 | morale:a:3"));
	Fights(s, {
			  { game, "orders", "a+600,900,p t+640,900 a%selected=0 a%mute=1 t%mute=1", Both(cases, morale) },
			  // without a number for some of the actions
			  { game, "-", "a+600,900,p t+640,900 a%mute=1 t%mute=1", { "| panics:t:a:1:0", "| panics:t:a:2:0", "| panics:t:a:3:0", "t%does=63 | panics:t:a:1:0", "t%does=63 | panics:t:a:3:0" } },
		  },
	       false, "state");
}

static void ForcedActions(Section& s, const std::string& game)
{
	const std::string three = "| forced:a*3 tick:101 forced:a";
	std::vector<std::string> cases;
	const std::string charmed = "a.STATE_ID=0x2000 ";
	for (const int kind : { 0, 1, 2, 3, 4, 5, 1000, 1001, 1002, 1003, 1004, 1005 }) cases.push_back(fmt::format("{}a!State:Charmed,0,{} a.EA~254 {}", charmed, kind, three));
	const std::string dire = "a!State:Charmed,0,3 ";
	for (const char* words : { "a.STATE_ID=0x2000 a.EA~254 a%does=134 ", "a.STATE_ID=0x2000 a.EA~254 a%does=63 a%action=1 a%goes=700,1000 ", "a.STATE_ID=0x2000 a.EA=255 a.EA~254 ", "a.STATE_ID=0x2000 a.EA=30 a.EA~254 ", "a.STATE_ID=0x2000 a.EA=31 a.EA~254 ", "a.STATE_ID=0x2000 ", "a.EA~254 " }) cases.push_back(dire + words + three);
	cases.push_back(charmed + "a.EA~254 " + three);
	const std::string berserk = "a.STATE_ID=2 ";
	for (const char* words : { "", "a.CHECKFORBERSERK=2 ", "a.CHECKFORBERSERK~1 ", "a.CHECKFORBERSERK=2 a%target=t ", "a.CHECKFORBERSERK=2 a%does=63 " }) cases.push_back(berserk + words + three);
	const std::string confused = "a.STATE_ID=0x80000000 ";
	cases = Both(cases, Times(10, confused + "| forced:a tick:50 forced:a tick:50 forced:a tick:1 forced:a tick:100 forced:a tick:1 forced:a"));
	for (const char* words : { "a%checked=35990 ", "a!State:Hasted,0,0 ", "a!State:Slowed,0,0 ", "a%does=63 a%action=1 a%target=t " }) cases.push_back(confused + words + "| forced:a tick:51 forced:a tick:50 forced:a tick:100 forced:a");
	const std::string feeble = "a.STATE_ID=0x100000 ";
	cases = Both(cases, { feeble + three, feeble + "a%does=63 a%action=1 " + three, "a.STATE_ID=0x80100000 " + three, "a.STATE_ID=0x80000002 a.CHECKFORBERSERK=1 " + three, dire + "a.STATE_ID=0x80002002 a.CHECKFORBERSERK=1 a.EA~254 " + three, three });
	for (const char* words : { ":OverrideFlag=1 ", ":OverrideTime=1 ", ":OverrideFlag=1 :OverrideTime=1 " }) cases.push_back(feeble + words + three);
	// what the scripts do with it
	const std::string scripts = "| scripts:a*3";
	for (const char* words : { "", "a.STATE_ID=0x100000 ", "a.STATE_ID=0x80000000 ", "a%does=63 ", "a%state=1 ", "a%state=5 ", "a%state=4 ", "a%state=1 a.STATE_ID=0x800 ", "a%state=1 a.CASTERHOLD=1 ", "a%state=1 a.AVATARREMOVAL=1 ", ":Fight=1 ", "a%state=1 :Cutscene=1 " }) {
		cases.push_back(std::string(words) + ":Bored=101 " + scripts);
	}
	cases.push_back("a%state=1 :Bored=100 " + scripts);
	Fights(s, {
			  { game, "orders", "a+600,900,p t+620,900 a%comment=100", cases },
			  { game, "orders", "m+700,1000,p a+600,900 t+620,900 a%comment=100", { charmed + dire + "a.EA=255 a.EA~254 " + three, confused + three, "a%state=1 :Bored=101 " + scripts, "a%does=63 :Bored=101 " + scripts } },
		  },
	       false, "state");
}

static void IdleActors(Section& s, const std::string& game)
{
	std::vector<std::string> members = Times(3, "a%stance=1 | idles:a:0*40");
	for (const char* words : { "a%stance=1 a%goes=700,1000", "a%stance=1 a.HELD=1", "a%stance=1 a.CASTERHOLD=1", "a%stance=7", "a%stance=1 a%area=1", "a%stance=1 a%elsewhere=1", ":Fight=1", ":Cutscene=1", ":Cutscene=1 a%elsewhere=1", ":Fight=1 a%elsewhere=1" }) members.push_back(std::string(words) + " | idles:a:0*3");
	members.push_back("a%stance=1 | idles:a:1*3");
	// the figure of the others has sounds in sounds.ini, and this one in resdata.ini
	const std::string looks = game == "pst" ? "t%looks=0x7F00 " : "";
	const std::string near = "t%listener=620,900 t%lines=69,5 " + looks;
	const std::string often = "| idles:t:0*2 tick:3000 idles:t:0*2 tick:5000 idles:t:0*2";
	std::vector<std::string> others;
	for (const char* delay : { "-1", "0", "4", "400" }) {
		for (const char* comment : { "1", "17999", "18001", "35999", "36001", "50000" }) others.push_back(fmt::format("{}t.EXISTANCEDELAY={} t%comment={} {}", near, delay, comment, often));
	}
	const std::string due = "t.EXISTANCEDELAY=400 t%comment=35999 ";
	for (const char* words : { ":Unseen=1 ", ":Unseen=1 t%mute=1 ", "t.VISUALRANGE=10 :Unseen=1 t%listener=780,900 ", ":Unseen=1 t.HELD=1 ", ":Unseen=1 t.STATE_ID=0x1000 ", ":Unseen=1 t.STATE_ID=0x800 ", ":Unseen=1 t%flags=4 ", ":Unseen=1 t%listener=1500,1000 ", ":Unseen=1 t%listener=1000,900 ", ":Unseen=1 t%listener=1100,900 ", ":Unseen=1 t%looks=0x7004 ", ":Fight=1 ", ":Cutscene=1 ", "t%area=1 ", "t%elsewhere=1 " }) others = Both(others, Times(2, near + due + words + often));
	Fights(s, {
			  { game, "-", "a+600,900,p a%comment=100", members },
			  { game, "-", "a+600,900,p t+620,900 t.VISUALRANGE=28", others },
		  },
	       false, "state");
}

// ---- T696 ----

static void LearnedSpells(Section& s, const std::string& game)
{
	const bool iwd2 = game == "iwd2";
	const std::string start = std::string("a+600,900,p b+700,900,p a.INT=10 ") + (iwd2 ? "a.CLASS=11 a.LEVELMAGE=5 a.CLASSLEVELSUM=5 b.CLASS=5 b.LEVELFIGHTER=5 b.CLASSLEVELSUM=5" : "a.CLASS=1 a.LEVEL=5 b.CLASS=2 b.LEVEL=5");
	std::vector<std::string> cases;
	// each kind of spell, again when it is known, and one without a file
	for (const char* spell : { "LABJURE", "LPLAIN", "LCONJURE", "LHIGH", "LPRAY", "LPSI", "LINNATE", "LSONG", "NOFILE" }) {
		for (const int flags : { 0, 2, 3, 8, 11 }) cases.push_back(fmt::format("| learns:a:{0}:{1}*2 learns:a:{0}:2", spell, flags));
	}
	// the actor of IWD2 has others from his file, and learns a spell only once for each of his books
	const std::string spell = iwd2 ? "LABJURE" : "LCONJURE";
	const std::string second = iwd2 ? "LPSI" : "LINNATE";
	const auto often = [&](int flags, int count) {
		if (!iwd2) return fmt::format("| learns:a:{}:{}*{}", spell, flags, count);
		std::string steps = "|";
		for (const int book : { 1, 2, 4, 16, 32, 64 }) steps += fmt::format(" learns:a:{}:{}:{}", spell, flags, book);
		return steps;
	};
	for (int flags = 0; flags < 32; ++flags) cases.push_back(fmt::format("| learns:a:{0}:{2} learns:a:{1}:{2}", spell, second, flags));
	// the roll, with 8 so that the spell can be learned again
	for (const char* difficulty : { "0", "1", "2", "3", "4", "5" }) cases.push_back(fmt::format(":Difficulty_Level={} {}", difficulty, often(12, 8)));
	const std::string rolls = ":Difficulty_Level=4 ";
	for (const char* words : { "a.INT=1 ", "a.INT=15 ", "a.INT=20 ", "a.INT=25 ", "a.LUCK=20 ", "a.LUCK=-20 ", ":HOF=1 " }) cases.push_back(rolls + words + often(12, 8));
	// who is no member learns, and all members get the experience
	cases.push_back(fmt::format("c+800,900 c.CLASS=1 c.LEVEL=5 | learns:c:{}:3 learns:c:{}:2", spell, second));
	cases.push_back(fmt::format("b.STATE_ID=0x800 | learns:a:{}:3", spell));
	cases.push_back(rolls + often(7, 6));
	if (iwd2) {
		// the books and the level of his own choice, and more than one class
		for (const char* choice : { "1:3", "2:-1", "64:-1", "33:-1", "256:-1", "512:-1", "0:-1" }) cases.push_back(fmt::format("| learns:a:LABJURE:3:{0} learns:a:LPRAY:3:{0}", choice));
		cases.push_back("a.LEVELBARD=2 a.LEVELCLERIC=3 | learns:a:LABJURE:3 learns:a:LPLAIN:2 learns:a:LPRAY:2 learns:a:LCONJURE:3");
		cases.push_back("a.LEVELMAGE=0 | learns:a:LABJURE:3 learns:a:LPRAY:2");
	} else {
		// KIT_TWO is the specialist for the school 1, the others are none
		for (const char* kit : { "0x40", "0x80", "1", "0x4000" }) cases.push_back(fmt::format("{}a.KIT={} | learns:a:LABJURE:12*8 learns:a:LCONJURE:12*8 learns:a:LPLAIN:12*8", rolls, kit));
		cases.push_back(rolls + "a.KIT=0x40 a.CLASS=2 | learns:a:LABJURE:12*8 learns:a:LCONJURE:12*8");
	}
	Fights(s, { { game, "learning", start, cases } }, false, "state");
}

static void ToldAbilities(Section& s, const std::string& game)
{
	std::vector<std::string> cases;
	for (int level = 0; level <= 6; ++level) cases.push_back(fmt::format("| clab:a:LTOLD:{0}:2 clab:a:LTOLD:{0}:2 clab:a:LTOLD:{0}:1", level));
	cases.push_back("| clab:a:LTOLD:3:0*2");
	cases.push_back("| learns:a:LSONG:0 learns:a:LINNATE:0 clab:a:LTOLD:5:2");
	cases.push_back("| clab:a:NOFILE:3:0 clab:a:LTOLD:1:0");
	Fights(s, { { game, "learning", "a+600,900,p", cases }, { game, "learning", "a+600,900", { "| clab:a:LTOLD:2:0" } } }, false, "state");
}

static void LocksAndTraps(Section& s, const std::string& game)
{
	const bool iwd2 = game == "iwd2";
	const auto level = [&](char who, int number) { return fmt::format("{}.CLASS={} {}.LEVEL={} {}", who, iwd2 ? 9 : 4, who, number, iwd2 ? fmt::format("{}.LEVELTHIEF={} {}.CLASSLEVELSUM={} ", who, number, who, number) : ""); };
	const std::string start = "a+600,900,p b+700,900,p a.STR=18 a.DEX=10 a.INT=10 " + level('b', 3) + (iwd2 ? "a.LOCKPICKING=10 a.TRAPS=12" : "a.LOCKPICKING=60 a.TRAPS=60");
	std::vector<std::string> cases;
	for (const char* object : { "door", "chest" }) {
		for (const int number : { 1, 2, 3, 4, 5, 6, 30 }) cases.push_back(fmt::format("{}| picks:a:{}:40 disarms:a:{}:30", level('a', number), object, object));
		for (const int difficulty : { 0, 60, 61, 70, 71, 99, 100, 101 }) cases.push_back(fmt::format("{}| picks:a:{}:{} disarms:a:{}:{}*3 bashes:a:{}:{}*3", level('a', 2), object, difficulty, object, difficulty, object, difficulty));
	}
	const std::string both = "| picks:a:door:20 disarms:a:door:20";
	cases.push_back(level('a', 2) + "a.LOCKPICKING=0 a.TRAPS=0 " + both);
	cases.push_back(level('a', 2) + "b.STATE_ID=0x800 " + both);
	cases.push_back(level('c', 5).insert(0, "c+800,900 ") + (iwd2 ? "c.LOCKPICKING=20 c.TRAPS=20 " : "c.LOCKPICKING=90 c.TRAPS=90 ") + "| picks:c:door:20 disarms:c:door:20 picks:c:chest:20");
	Fights(s, { { game, "learning", start, cases }, { game, "learning", "a+600,900 " + level('a', 2) + (iwd2 ? "a.LOCKPICKING=20 a.TRAPS=20" : "a.LOCKPICKING=90 a.TRAPS=90"), { both } } }, false, "state");
}

static void PowersOfDreams(Section& s, const std::string& game)
{
	const std::string dreams = "| dreams:a*12";
	std::vector<std::string> cases;
	for (const char* reputation : { "10", "99", "100", "200" }) cases = Both(cases, { fmt::format(":Reputation={} {}", reputation, dreams), fmt::format(":Reputation={} g.CHAPTER=9 {}", reputation, dreams) });
	cases.push_back(":Reputation=100 a.STATE_ID=0x800 " + dreams);
	cases.push_back(":Reputation=99 g.CHAPTER=1 " + dreams);
	// he knows both already
	cases.push_back(":Reputation=99 | learns:a:LCONJURE:0 learns:a:LINNATE:0 dreams:a*8");
	cases.push_back(":Reputation=100 | learns:a:LCONJURE:0 learns:a:LINNATE:0 dreams:a*8");
	Fights(s, { { game, "learning", "a+600,900,p b+700,900,p a.CLASS=1 a.LEVEL=5 g.CHAPTER=2 g.DREAM=1", cases } }, false, "state");
}

// ---- T697 ----

static void QuickSlots(Section& s, const std::string& game)
{
	if (game == "iwd2") Actor::SetDefaultActions(1, ACT_DEFEND, ACT_WEAPON1, ACT_OFFHAND);
	const std::string things = "a@w0:wsword,w1:wdagger,w2:wdart*5,i0:wpotion,i2:wscroll/w0 ";
	const std::string twice = "| shows:a slots:a*2";
	std::vector<std::string> cases { twice, things + twice, "a@i0:wpotion,i1:wpotion,i2:wpotion/- " + twice };
	// each of the items, changed and not, with an ability that is none and with another place
	for (int i = 0; i < MAX_QUICKITEMSLOT; ++i) {
		for (const char* now : { "65535,65535", "65535,0", "0,0", "0,65535", "3,1" }) cases.push_back(fmt::format("{}a%quickitem={},{} {}", things, i, now, twice));
	}
	// the places of the first two weapons in the inventory
	const std::string first = game == "iwd2" || game == "pst" ? "43" : "35";
	const std::string second = game == "iwd2" ? "45" : (game == "pst" ? "44" : "36");
	std::vector<std::string> weapons;
	for (int i = 0; i < MAX_QUICKWEAPONSLOT; ++i) {
		for (const std::string& now : { std::string("65535,65535"), std::string("0,0"), first + ",0", first + ",65535", second + ",1" }) weapons.push_back(fmt::format("{}a%quickweapon={},{} {}", things, i, now, twice));
	}
	cases = Both(cases, weapons);
	// the number of weapons is that of the class, which the derived stats look up
	std::vector<std::string> classes;
	for (const int kind : { 1, 2, 4, 6, 12, 20 }) {
		const std::string is = fmt::format("a.CLASS={} a* {}", kind, things);
		classes = Both(classes, { is + twice, is + "a%button=3,18 a%button=4,19 " + twice, is + "a%button=3,19 a%button=4,18 " + twice, is + "a%button=3,100 a%button=4,19 a%quickweapon=2,65535,65535 a%quickweapon=3,65535,65535 " + twice });
	}
	cases = Both(cases, classes);
	// the actions of the buttons, those of IWD2 have other numbers
	for (const int action : { 8, 9, 10, 11, 12, 16, 17, 31, 60, 61, 62, 63, 64, 80, 81, 82, 83, 84, 89, 100 }) {
		std::string all = things;
		for (int i = 0; i < 12; ++i) all += fmt::format("a%button={},100 ", i);
		cases.push_back(fmt::format("{}a%button=2,{} {}", all, action, twice));
		cases.push_back(fmt::format("{}a%button=5,{} {}", all, action, twice));
	}
	// arrows with a bow and without, and more after a death
	cases = Both(cases, { "a@w0:wbow,q0:warrow*20/q0 " + twice, "a@q0:warrow*20/- a%quickweapon=0,11,0 " + twice, things + "| shows:a die:a:- check:a slots:a*2" });
	Fights(s, { { game, "-", "a+600,900,p a%selected=0", cases } }, false, "state");
}

static void ButtonsOfClasses(Section& s, const std::string& game)
{
	if (game == "iwd2") Actor::SetDefaultActions(1, ACT_DEFEND, ACT_WEAPON1, ACT_OFFHAND);
	std::vector<std::string> cases;
	std::vector<int> classes;
	for (int i = 0; i <= 24; ++i) classes.push_back(i);
	classes.insert(classes.end(), { 155, 0xd2, 255 });
	for (const int kind : classes) {
		cases.push_back(fmt::format("| buttons:a:{0}:0 buttons:a:{0}:1", kind));
		cases.push_back(fmt::format("a%button=0,255 | buttons:a:{0}:0*2", kind));
	}
	// the reaction to the class, of somebody who has a tick and one who has none
	for (const char* words : { "a%ticks=0 ", "a%ticks=1 " }) {
		for (const int kind : { 1, 2, 5, 6, 11, 12, 20 }) {
			cases.push_back(fmt::format("{}| sets:a:{}:{}", words, IE_CLASS, kind));
			cases.push_back(fmt::format("{}a%button=0,33 a%button=1,34 a%button=2,35 a%button=5,36 | sets:a:{}:{}", words, IE_CLASS, kind));
			cases.push_back(fmt::format("{}a%button=0,255 | sets:a:{}:{}", words, IE_CLASS, kind));
		}
	}
	Fights(s, { { game, "-", "a+600,900,p", cases } }, false, "state");
}

static void LevelsOfFeats(Section& s, const std::string& game)
{
	std::vector<std::string> cases;
	// featreq.2da has 75 rows, no feat has a larger number
	for (int feat = 0; feat < 75; ++feat) cases.push_back(fmt::format("| feat:a:{0}:-1:0 feat:a:{0}:1:0 feat:a:{0}:2:0 feat:a:{0}:9:0 feat:a:{0}:0:0", feat));
	cases.push_back(fmt::format("| feat:a:{0}:2:0 feat:a:{0}:2:1", int(Feat::count)));
	for (const int feat : { int(Feat::Cleave), int(Feat::Dodge), 40, 70 }) {
		cases.push_back(fmt::format("| feat:a:{0}:2:1 feat:a:{0}:0:1", feat));
		cases.push_back(fmt::format("| featbit:a:{0}:1*2 featbit:a:{0}:0*2", feat));
	}
	cases.push_back(fmt::format("| featbit:a:{0}:1", int(Feat::count)));
	Fights(s, { { game, "-", "a+600,900,p", cases }, { game, "-", "a+600,900", { "| feat:a:3:2:1" } } }, false, "state");
}

// ---- T698 ----

static void HappinessOfMembers(Section& s, const std::string& game)
{
	const std::string start = "a+600,900,p b+700,900,p b.CLASS=2 b.LEVEL=5 a%mute=1 b%mute=1 a%ticks=1 b%ticks=1 b%lines=1,9 a%lines=1,9 :Subtitles=1 a%happy=0 b%happy=0";
	std::vector<std::string> cases;
	// PST has no happiness
	for (int reputation = 0; reputation <= 210; reputation += game == "pst" ? 100 : 10) {
		for (const char* alignment : { "0", "0x11", "0x22", "0x33" }) cases.push_back(fmt::format(":Reputation={} | sets:b:{}:{}*2", reputation, IE_ALIGNMENT, std::stoi(alignment, nullptr, 0)));
	}
	const std::string leaves = fmt::format("sets:b:{}:{}", IE_ALIGNMENT, 0x11);
	for (const char* words : { "b%ticks=0 ", "b%happy=-300 ", "b.STATE_ID=1 ", "b.STATE_ID=0x800 ", ":Protagonist=0 ", "b%slot=0 ", ":Subtitles=0 " }) cases.push_back(fmt::format("{}:Reputation=10 | {}", words, leaves));
	// the first one never leaves
	cases.push_back(fmt::format(":Reputation=10 | sets:a:{}:{}", IE_ALIGNMENT, 0x11));
	cases.push_back(fmt::format(":Reputation=10 a%ticks=0 | sets:a:{}:{}", IE_ALIGNMENT, 0x11));
	// everybody, above the limit where C++ leaves out most of them (D935)
	for (const auto& alignments : { std::pair<int, int> { 0x11, 0x33 }, { 0x33, 0x11 }, { 0x22, 0x22 } }) {
		cases.push_back(fmt::format(":Reputation=100 a.REPUTATION=100 b.REPUTATION=100 a.ALIGNMENT={} b.ALIGNMENT={} | reputes:b:100 reputes:b:120 reputes:b:130 reputes:b:170 reputes:b:70 reputes:b:61 reputes:b:180 reputes:b:300", alignments.first, alignments.second));
	}
	// who goes is no member any more
	cases.push_back(fmt::format(":Reputation=10 | {0} sets:b:{1}:{2} sets:b:{1}:{3}", leaves, IE_ALIGNMENT, 0x33, 0x11));
	std::vector<FightGroup> groups { { game, "happy", start, cases } };
	// only the Enhanced Editions have the effect
	if (game == "bg2") groups.push_back({ "bg2ee", "happy", start, { ":Reputation=10 | " + leaves, "b!IgnoreReputationBreakingPoint,0,0 :Reputation=10 | " + leaves } });
	Fights(s, groups, false, "state");
}

static void TheFallen(Section& s, const std::string& game)
{
	const std::string start = "a+600,900,p b+700,900,p a%mute=1 b%mute=1 a%ticks=1 b%ticks=1 :Reputation=100 a.REPUTATION=100 b.REPUTATION=100 a.CLASS=2 a.LEVEL=5";
	std::vector<std::string> cases;
	const std::string has = " | learns:b:WINNATE:8 learns:b:WMAGIC1:8:256 learns:b:WMAGIC2:8:256 learns:b:WSONG:0 ";
	const auto falls = [&](const std::string& words, const std::string& steps) { cases.push_back("b.LEVEL=5 " + words + has + steps); };
	// paladins and rangers without a kit and with one, those of fallen.2da and one that it does not have
	for (const char* words : { "b.CLASS=6", "b.CLASS=6 b.KIT=1", "b.CLASS=6 b.KIT=2", "b.CLASS=12", "b.CLASS=12 b.KIT=4", "b.CLASS=12 b.KIT=8", "b.CLASS=12 b.KIT=0x4000", "b.CLASS=2", "b.CLASS=18 b.LEVEL2=5" }) {
		falls(words, "reputes:b:61 reputes:b:60 reputes:b:60 reputes:b:59 reputes:b:200 reputes:b:10");
		falls(words, "reputes:b:20");
	}
	for (const char* words : { "b.MC_FLAGS=0x200 b.CLASS=6", "b.MC_FLAGS=0x400 b.CLASS=12", ":Feedback=0 b.CLASS=6", ":Feedback=0 b.CLASS=12", "b%slot=0 b.CLASS=6", "b.LEVEL=0 b.CLASS=6", "b.LEVEL=0 b.CLASS=12", "b!State:Hasted,0,0,0,0,0,0,-,WPOINT b.CLASS=6" }) falls(words, "reputes:b:60 refresh:b");
	// only the one whose reputation it is
	falls("b.CLASS=6", fmt::format("sets:b:{0}:100 sets:b:{0}:60 sets:b:{0}:60", IE_REPUTATION));
	falls("a.CLASS=6 b.CLASS=12", "reputes:a:60");
	Fights(s, { { game, "fallen", start, cases } }, false, "state");
}

// The first refresh after a resurrection runs all reactions to the stats, also those without a change.
static void TheFallenWhoAreRaised(Section& s, const std::string& game)
{
	const std::string start = "a+600,900,p b+700,900,p a%mute=1 b%mute=1 a%ticks=1 b%ticks=1 :Reputation=60 a.REPUTATION=60 b.REPUTATION=60 a.CLASS=2 a.LEVEL=5 b.LEVEL=5 b.MAXHITPOINTS=30 b.HITPOINTS=30";
	const std::string raised = "die:b:a check:b lies:b check:b raise:b:0:0 refresh:b refresh:b";
	std::vector<std::string> cases;
	for (const char* words : { "b.CLASS=6 ", "b.CLASS=6 b.MC_FLAGS=0x200 ", "b.CLASS=12 ", "b.CLASS=12 b.MC_FLAGS=0x400 " }) cases.push_back(fmt::format("{}| {} reputes:b:59", words, raised));
	// they fall before they die
	for (const char* words : { "b.CLASS=6 ", "b.CLASS=12 " }) cases.push_back(fmt::format("{}:Reputation=100 a.REPUTATION=100 b.REPUTATION=100 | reputes:b:60 {}", words, raised));
	Fights(s, { { game, "fallen", start, cases } }, false, "state");
}

// ---- T699 ----

static void UpdatesOfActors(Section& s, const std::string& game)
{
	const bool isDemo = game == "demo";
	const std::string member = "a+600,900,p a%comment=100 ";
	const std::string stranger = "a+600,900 a%comment=100 ";
	const auto looks = [](int id) { return fmt::format("a%looks={} a%drawn=1 ", id); };
	const auto stands = [](int stance, int ticks = 60) { return fmt::format("| stands:a:{} updates:a:{}:1", stance, ticks); };
	const std::string plain = isDemo ? "a%drawn=1 " : looks(1);
	std::vector<std::string> cases;
	for (int stance = 0; stance < 19; ++stance) cases.push_back(plain + stands(stance));
	if (isDemo) {
		// the rabbit, and somebody without a file
		for (const int stance : { 1, 5, 6, 7, 10 }) cases.push_back(looks(0xd000) + stands(stance));
		for (const int stance : { 1, 4, 10 }) cases.push_back(looks(0x400) + stands(stance, 10));
	} else {
		// with a shadow
		for (const int stance : { 1, 4, 5, 6, 7, 9, 10, 16, 2 }) cases.push_back(looks(2) + stands(stance));
		// without files
		for (const int stance : { 0, 1, 4, 5, 7, 8, 10, 16, 17 }) cases.push_back(looks(3) + stands(stance, 10));
		// one picture for all stances, which plays once
		for (const int stance : { 0, 1, 4, 7, 8, 10, 11, 12, 13 }) cases.push_back(looks(4) + stands(stance));
		// awake and ready look like the turn of the head
		for (int i = 0; i < 4; ++i) cases.push_back(looks(5) + stands(1));
		for (const char* words : { "", "a%action=1 ", "a%does=63 ", "a%does=63 a%action=1 " }) cases.push_back(looks(5) + words + stands(7));
	}
	// no such animation
	for (const int stance : { 1, 5, 10 }) cases.push_back(looks(0x1234) + stands(stance, 5));
	// more ticks than pictures
	for (const int stance : { 4, 5, 1, 10 }) cases.push_back(plain + fmt::format("| stands:a:{} updates:a:9:1 updates:a:9:0 updates:a:30:1", stance));
	for (const char* words : { ":Footsteps=0 ", ":Dialog=1 ", ":Frozen=1 ", "a.HELD=1 ", "a.STATE_ID=0x40 " }) {
		cases.push_back(plain + words + stands(10, 20));
		cases.push_back(plain + words + stands(4, 20));
	}
	// each way through the update ends with the modal state
	const std::string traps = "a.TRAPS=50 a%state=2,WINNATE,-,0,1,0 ";
	for (const auto& one : { plain, looks(isDemo ? 0x400 : 3), looks(0x1234) }) cases.push_back(one + traps + stands(1, 110));
	std::vector<std::string> strangers;
	for (const int stance : { 1, 5, 10 }) strangers.push_back(plain + stands(stance));

	const std::string shortly = "| updates:a:3:1";
	std::vector<std::string> chosen;
	for (const char* words : { "", "a.STATE_ID=0x800", "a.STATE_ID=0x20", "a.STATE_ID=0x40", "a.STATE_ID=0x80", "a.STATE_ID=1", "a.STATE_ID=8", "a.HELD=1", "a.CASTERHOLD=1", "a.CASTERHOLD=1 a.STATE_ID=0x800", "a.EA=255", "a%selected=0 a.STATE_ID=0x800" }) {
		chosen.push_back(fmt::format("{}a%selected=1 {} {}", plain, words, shortly));
	}
	std::vector<std::string> sides;
	for (const int side : { 2, 30, 31, 128, 199, 200, 255 }) sides.push_back(fmt::format("{}a.EA=2 a%selected=1 a.EA={} {}", plain, side, shortly));

	// the first region is around 1125,830, and there are 7
	std::vector<std::string> caught { "a%trap=1", "a%trap=2", "a%trap=8", "a=1125,830 a%trap=1", "a=1125,830 a%trap=2" };
	for (auto& one : caught) one = fmt::format("{}{} {}", plain, one, shortly);

	std::vector<std::string> talking;
	for (const char* words : { "a%talk=300", "a%talk=300,200", "a%talk=300,267", "a%talk=33", "a%talk=34", "a%talk=66", "a%talk=300 a.STATE_ID=4", "a%talk=300 :Dialog=1" }) talking.push_back(fmt::format("{}{} | updates:a:12:1", plain, words));

	const char* folder = isDemo ? "-" : "looks";
	Fights(s, { { game, folder, member, cases }, { game, folder, stranger, strangers }, { game, folder, member, chosen }, { game, folder, stranger, sides }, { game, folder, member, caught }, { game, folder, member, talking } }, false, "state");
}

static void SpeedsOfActors(Section& s, const std::string& game)
{
	// as Start.py does, for the buttons in the lines
	if (game == "iwd2") Actor::SetDefaultActions(1, ACT_DEFEND, ACT_WEAPON1, ACT_OFFHAND);
	// 15 pounds, half of which a strength of 1 carries, and none a strength of 0
	const std::string start = " a%comment=100 a%looks=1 a%drawn=1 a@w0:wtwohan/w0 a.STR=10 a.STREXTRA=0 a.MOVEMENTRATE=9 a%goes=900,900 ";
	const std::string runs = " a%flags=0x80";
	const std::string moves = " | moves:a:5";
	std::vector<std::string> cases;
	for (const char* words : { "", "a.MOVEMENTRATE=18", "a.MOVEMENTRATE=5", "a.MOVEMENTRATE=1", "a.MOVEMENTRATE=0", "a.STR=1", "a.STR=1 a.MOVEMENTRATE=18", "a.STR=1 a.MOVEMENTRATE=1", "a.STR=0", "a.HELD=1" }) {
		cases.push_back(words + moves);
		cases.push_back(words + runs + moves);
	}
	// somebody who cannot run
	cases.push_back("a%looks=2 a%drawn=1" + moves);
	cases.push_back("a%looks=2 a%drawn=1" + runs + moves);
	// the haste comes and goes on the way
	cases.push_back(fmt::format("| moves:a:5 sets:a:{0}:18 moves:a:5 sets:a:{0}:9 moves:a:5", IE_MOVEMENTRATE));
	Fights(s, { { game, "looks", "a+600,900,p" + start, cases }, { game, "looks", "a+600,900" + start + "a.EA=255", { "a.STR=1" + moves, "a.STR=0" + moves } } }, false, "state");
}

static void StateVectors(VectorFile& file)
{
	using Run = std::function<void(Section&, const std::string&)>;
	struct Kind {
		const char* title;
		std::vector<const char*> games;
		Run run;
	};
	const std::vector<Kind> kinds {
		{ "sounds of creatures", { "bg1", "bg2", "how", "iwd2", "pst" }, CreatureSounds },
		{ "voices", { "bg1", "bg2", "how", "iwd2", "pst" }, Voices },
		{ "words between members", { "bg1", "bg2", "how", "pst" }, WordsBetweenMembers },
		{ "sounds of armor", { "bg2", "how", "iwd2", "pst" }, ArmorSounds },
		{ "the start of the expansion", { "bg2", "iwd2" }, StartOfExpansion },
		{ "rounds of modal states", { "bg2", "how", "iwd2", "pst" }, ModalRounds },
		{ "hiding", { "bg2", "how", "iwd2" }, Hiding },
		{ "magic devices", { "iwd2" }, MagicDevices },
		{ "turning undead", { "bg1", "bg2", "iwd2" }, TurningUndead },
		{ "panics", { "bg2", "how", "iwd2" }, Panics },
		{ "forced actions", { "bg2", "bg2ee" }, ForcedActions },
		{ "idle actors", { "bg2", "how", "iwd2", "pst" }, IdleActors },
		{ "learned spells", { "bg2", "how", "iwd2" }, LearnedSpells },
		{ "class abilities that are told", { "bg2", "iwd2" }, ToldAbilities },
		{ "experience for locks and traps", { "bg2", "how", "iwd2" }, LocksAndTraps },
		{ "dreams that teach", { "bg2" }, PowersOfDreams },
		{ "quick slots", { "bg2", "how", "iwd2", "pst" }, QuickSlots },
		{ "buttons of classes", { "bg2", "how", "iwd2", "pst" }, ButtonsOfClasses },
		{ "levels of feats", { "iwd2" }, LevelsOfFeats },
		{ "happiness", { "bg2", "pst" }, HappinessOfMembers },
		{ "the fallen", { "bg2" }, TheFallen },
		{ "the fallen who are raised", { "bg2" }, TheFallenWhoAreRaised },
		{ "updates of an actor", { "demo", "bg2", "iwd2" }, UpdatesOfActors },
		{ "speeds", { "bg2", "iwd2", "pst" }, SpeedsOfActors },
	};
	for (const auto& kind : kinds) {
		for (const char* game : kind.games) {
			const std::string title = fmt::format("{} in {}", kind.title, game);
			Guarded(file, title, [&] {
				Section s(file, title, Section::ALL);
				kind.run(s, game);
			});
		}
	}
}

// ---- T625 ----

static void KnownState(VectorFile& file)
{
	const std::string title = "hiding in another area than the one on the screen (D933)";
	Guarded(file, title, [&] {
		Section s(file, title, Section::ALL);
		std::vector<std::string> cases;
		for (const char* place : { "", "a%elsewhere=1 " }) {
			for (const char* time : { "", ":Time=54000 " }) cases.push_back(fmt::format("{}{}| hide:a*12", place, time));
		}
		Fights(s, { { "bg2", "-", "a+600,900,p :EnableRollFeedback=1 a.STEALTH=60 a.HIDEINSHADOWS=60", cases }, { "iwd2", "-", "a+600,900,p :EnableRollFeedback=1 a.STEALTH=9 a.HIDEINSHADOWS=9", cases } }, false, "state");
	});

	const std::string buttons = "buttons of a class without a row of its own (D930)";
	Guarded(file, buttons, [&] {
		Section s(file, buttons, Section::ALL);
		// the class 210 has a row in qslot2.2da, and 150 has none
		Fights(s, { { "bg2", "-", "a+600,900,p", { "| buttons:a:1:1 buttons:a:150:1", "| buttons:a:2:1 buttons:a:1:1 buttons:a:150:1", "| buttons:a:210:1 buttons:a:150:1", "| buttons:a:6:1 buttons:a:150:0 buttons:a:150:1" } } }, false, "state");
	});
	const std::string sad = "happiness at the lowest steps of the reputation (D935)";
	Guarded(file, sad, [&] {
		Section s(file, sad, Section::ALL);
		std::vector<std::string> cases;
		for (const char* words : { "b.CLASS=2 b.ALIGNMENT=0x11", "b.CLASS=2 b.ALIGNMENT=0x33", "b.CLASS=6 b.KIT=2 b.ALIGNMENT=0x11", "b.CLASS=6 b.ALIGNMENT=0x11", "b.CLASS=2 b.ALIGNMENT=0x11 b%ticks=0" }) cases.push_back(fmt::format("{} | reputes:b:61 reputes:b:60 reputes:b:30 reputes:b:70", words));
		Fights(s, { { "bg2", "happy", "a+600,900,p b+700,900,p a.CLASS=2 b.LEVEL=5 a%mute=1 b%mute=1 b%lines=1,9 :Subtitles=1 a%ticks=1 b%ticks=1 :Reputation=100 a.REPUTATION=100 b.REPUTATION=100 a.ALIGNMENT=0x22 a%happy=0 b%happy=0", cases } }, false, "state");
	});
}

#endif
