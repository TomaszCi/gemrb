// SPDX-FileCopyrightText: 2026 Contributors to the GemRB project <https://gemrb.org>
//
// SPDX-License-Identifier: GPL-2.0-or-later

// The vectors for one tick of an area: its queues (T720), who runs (T721), its regions (T722), and T625 for D1000. WorldVectors.h includes this file behind WorldVectorsProjectiles.h.
//
// The sections have the groups, cases and words of WorldVectorsCombat.h, with the files of tests/resources/projectiles. Its folder "ticks" has the action 351 PauseGame, and the numbers of the creatures that the player has seen. More words:
//   :Seen=n                each byte of the bitmap of what the party sees is n, so the bits are columns of 32 pixels
//   :Nobody=1              nobody is in the area, for the words behind it
//   :Elsewhere=1           ar0110 is loaded, and nobody saves the game there. It counts only at the start of a group
//   :Master=0 or 1  :Enemies=1   whether it is a master area, which ar0100 is; an enemy was in view before
//   a%hours=n              the hours of his schedule, as bits
//   a%check=n              lastScriptCheck
//   a%stops=n              he stops the time for n ticks
//   a%immune=1             no stop of the time counts for him
//   a%backoff=n            the ticks until he looks for a new path
//   a%exit=NAME            he is on the way to this region
//   a%acts=id/n/x.y        he gets this action. "/n" and "/x.y" may be missing
//   /NAME=kind,x,y,w,h,flags,trapped[,AREA,Entrance[,SOUND[,cursor]]]   a region behind the others: 0 trap, 1 info, 2 travel. "_" in the entrance is a space, and "-" is nothing. It launches at 10,10 below its corner
//   /NAME~id/n             the region gets this action. "area", "door" and "chest" are the area and the first ones there
// Steps:
//   queues                 GenerateQueues and SortQueues
//   tick                   33 ms and one tick of the game later: UpdateScripts of ar0100
//   seen:n                 as above
//   resume                 the scripts are not frozen any more
//   dialog:0 or 1          a dialog ends or begins
//   puts:a:x.y             a stands there now
// A line is "<step> = run <queue> display <queue> hostile <0 or 1> frozen <0 or 1> stopper <who>[ ran <ticks of the area, doors, containers and regions>] | <what changed> draws <n><events>". The queues are in the order in which the actors run.
// The steps behind "tick" have a line with nothing but the step.
// What changed is "name[fact value; ...]" for each actor, for the area, "d<n>" the doors, "c<n>" the containers and each region, and "game[...]". One who is in no list any more is "name[gone]".

#ifndef WORLD_VECTORS_TICK_H
#define WORLD_VECTORS_TICK_H

OPEN(BackoffOf, &Movable::randomBackoff, int Movable::*);
OPEN(RegionOf, &Actor::InTrap, ieDword Actor::*);
OPEN(QueuesOf, &Map::queue, std::vector<Actor*> (Map::*)[int(Priority::Ignore)]);
OPEN(EnemiesSeen, &Map::hostilesVisible, bool Map::*);

struct TickScene {
	Fight fight;
	// the actors of the fight, who may be deleted
	std::map<char, ScriptID> ids;
	std::map<std::string, Facts> before;
};

static Holder<Action> OrderIn(const std::string& text)
{
	const auto parts = SplitBy(text, '/');
	return MakeOrder(std::stoi(parts[0]), int(FieldNumber(parts, 1)), parts.size() > 2 ? DottedPoint(parts[2]) : Point(), false);
}

static InfoPoint* RegionNamed(const Map* map, const std::string& name)
{
	for (const auto& region : map->TMap->GetInfoPoints()) {
		if (region->GetScriptName() == ieVariable(name)) return region.get();
	}
	fprintf(stderr, "no region: %s\n", name.c_str());
	Fail(__LINE__);
	return nullptr;
}

static void RegionWord(Map* map, const std::string& word)
{
	const size_t orders = word.find('~');
	if (orders != std::string::npos) {
		const std::string name = word.substr(1, orders - 1);
		Scriptable* who = map;
		if (name == "door") {
			who = map->TMap->GetDoor(size_t(0));
		} else if (name == "chest") {
			who = map->TMap->GetContainer(size_t(0));
		} else if (name != "area") {
			who = RegionNamed(map, name);
		}
		return who->AddAction(OrderIn(word.substr(orders + 1)));
	}
	const size_t equals = word.find('=');
	const auto parts = SplitBy(word.substr(equals + 1), ',');
	const auto number = [&](size_t i) { return int(FieldNumber(parts, i)); };
	const auto text = [&](size_t i) { return i < parts.size() ? WithoutDash(parts[i]) : std::string(); };
	const Point corner(number(1), number(2));
	const auto ip = map->TMap->AddInfoPoint(ieVariable(word.substr(1, equals - 1)), number(0), Box(corner.x, corner.y, number(3), number(4)));
	ip->SetMap(map);
	ip->SetPos(corner + Point(number(3) / 2, number(4) / 2));
	ip->UsePoint = ip->TalkPos = ip->TrapLaunch = Point(corner.x + 10, corner.y + 10);
	ip->Flags = ieDword(number(5));
	ip->Trapped = ieWord(number(6));
	ip->Destination = ResRef(text(7));
	std::string entrance = text(8);
	std::replace(entrance.begin(), entrance.end(), '_', ' ');
	ip->EntranceName = ieVariable(entrance);
	ip->EnterWav = ResRef(text(9));
	if (parts.size() > 10) ip->Cursor = ieDword(number(10));
}

static void TickWord(Fight& fight, const std::string& word)
{
	Map* map = fight.map;
	if (word[0] == '/') return RegionWord(map, word);
	const size_t equals = word.find('=');
	const std::string name = word.substr(0, equals);
	const std::string value = equals == std::string::npos ? "" : word.substr(equals + 1);
	if (name == ":Seen") {
		map->VisibleBitmap.fill(uint8_t(std::stoi(value)));
		return;
	}
	if (name == ":Nobody") {
		const auto there = map->GetAllActors();
		for (Actor* who : there) map->RemoveActor(who);
		return;
	}
	if (name == ":Elsewhere") return;
	if (name == ":Master") {
		map->MasterArea = value == "1";
		return;
	}
	if (name == ":Enemies") {
		map->*Get(EnemiesSeen()) = true;
		return;
	}
	if (word[1] != '%') return FightWord(fight, word);
	Actor* who = PersonOf(fight, word.substr(0, 1));
	const std::string field = name.substr(2);
	if (field == "hours") {
		who->appearance = ieDword(std::stoul(value));
	} else if (field == "check") {
		who->Timers.lastScriptCheck = ieDword(std::stoul(value));
	} else if (field == "stops") {
		core->GetGame()->TimeStop(who, core->GetGame()->GameTime + std::stoi(value));
	} else if (field == "immune") {
		Put(who, { { IE_DISABLETIMESTOP, 1 } });
	} else if (field == "backoff") {
		who->*Get(BackoffOf()) = std::stoi(value);
	} else if (field == "exit") {
		who->UseExit(RegionNamed(map, value)->GetGlobalID());
	} else if (field == "acts") {
		who->AddAction(OrderIn(value));
	} else {
		FightWord(fight, word);
	}
}

static Actor* Living(ScriptID id)
{
	const Game* game = core->GetGame();
	for (size_t i = 0; i < game->GetLoadedMapCount(); ++i) {
		Actor* who = game->GetMap(i)->GetActorByGlobalID(id);
		if (who) return who;
	}
	return game->GetActorByGlobalID(id);
}

static std::string LetterOf(const TickScene& scene, const Scriptable* who)
{
	if (!who) return "-";
	for (const auto& one : scene.ids) {
		if (one.second == who->GetGlobalID()) return std::string(1, one.first);
	}
	return Id(who);
}

static std::string QueueText(const TickScene& scene, size_t kind)
{
	const auto& queue = (scene.fight.map->*Get(QueuesOf()))[kind];
	std::string text;
	for (auto who = queue.rbegin(); who != queue.rend(); ++who) text += (text.empty() ? "" : ",") + LetterOf(scene, *who);
	return text.empty() ? "-" : text;
}

static Facts ThingFacts(const Scriptable* thing)
{
	return { { "queue", QueueOf(thing) }, { "wait", fmt::format("{}", thing->*Get(WaitOf())) }, { "triggers", Triggers(thing) } };
}

static Facts TickFacts(const Actor* who)
{
	const Map* area = who->GetCurrentArea();
	Facts facts = ThingFacts(who);
	facts.insert(facts.end(), {
					  { "ticks", fmt::format("{}", who->Ticks) },
					  { "flags", fmt::format("{:x}", who->GetInternalFlag()) },
					  { "stance", fmt::format("{}", int(who->GetStance())) },
					  { "check", fmt::format("{}", who->Timers.lastScriptCheck) },
					  { "at", Str(who->Pos) },
					  { "area", area ? Text(area->GetScriptRef()) : "-" },
					  { "face", fmt::format("{}", int(who->GetOrientation())) },
					  { "speed", fmt::format("{}", who->GetSpeed()) },
					  { "backoff", fmt::format("{}", who->GetRandomBackoff()) },
					  { "region", fmt::format("{}", who->*Get(RegionOf())) },
					  { "exit", Id(ScriptID(who->lastExit)) },
					  { "used", Text(who->UsedExit) },
					  { "slot", fmt::format("{}", int(who->InParty)) },
					  { "selected", fmt::format("{}", int(who->IsSelected())) },
				  });
	return facts;
}

// The ticks of all of them, "n*times" for equal ones side by side
template<typename LIST>
static std::string TicksOf(const LIST& things)
{
	std::string text;
	for (size_t i = 0, next = 0; i < things.size(); i = next) {
		for (next = i + 1; next < things.size() && things[next]->Ticks == things[i]->Ticks;) ++next;
		text += fmt::format("{}{}*{}", text.empty() ? "" : ",", things[i]->Ticks, next - i);
	}
	return text.empty() ? "-" : text;
}

static Facts PartyFacts(const TickScene& scene)
{
	const Game* game = core->GetGame();
	std::string party;
	std::string npcs;
	std::string beasts;
	for (int i = 0; i < game->GetPartySize(false); ++i) party += (i ? "," : "") + LetterOf(scene, game->GetPC(i, false));
	for (int i = 0; i < game->GetNPCCount(); ++i) npcs += (i ? "," : "") + LetterOf(scene, game->GetNPC(i));
	for (size_t i = 0; i < game->beasts.size(); ++i) {
		if (game->beasts[i]) beasts += fmt::format("{}{}", beasts.empty() ? "" : ",", i);
	}
	const auto listed = [](const std::string& text) { return text.empty() ? std::string("-") : text; };
	return { { "party", listed(party) }, { "npcs", listed(npcs) }, { "beasts", listed(beasts) }, { "cells", CellsText(scene.fight.map) }, { "centers", fmt::format("{}", int(bool(core->GetGameControl()->GetScreenFlags().Test(ScreenFlags::CenterOnActor)))) } };
}

static std::vector<std::pair<std::string, Facts>> AllFacts(const TickScene& scene)
{
	const Map* map = scene.fight.map;
	std::vector<std::pair<std::string, Facts>> all;
	for (const auto& one : scene.ids) {
		const Actor* who = Living(one.second);
		all.emplace_back(std::string(1, one.first), who ? TickFacts(who) : Facts());
	}
	all.emplace_back("area", ThingFacts(map));
	size_t number = 0;
	for (const auto& door : map->TMap->GetDoors()) all.emplace_back(fmt::format("d{}", number++), ThingFacts(door.get()));
	number = 0;
	for (const auto& container : map->TMap->GetContainers()) all.emplace_back(fmt::format("c{}", number++), ThingFacts(container.get()));
	for (const auto& region : map->TMap->GetInfoPoints()) {
		Facts facts = ThingFacts(region.get());
		facts.emplace_back("flags", fmt::format("{:x}", region->Flags));
		facts.emplace_back("trapped", fmt::format("{}", region->Trapped));
		all.emplace_back(Text(region->GetScriptName()), facts);
	}
	all.emplace_back("game", PartyFacts(scene));
	return all;
}

static std::string TickChanges(TickScene& scene)
{
	std::string text;
	for (const auto& one : AllFacts(scene)) {
		Facts& old = scene.before[one.first];
		std::string changed = ChangedFacts(old, one.second);
		if (one.second.empty() && !old.empty()) changed = "gone";
		if (!changed.empty()) text += fmt::format(" {}[{}]", one.first, changed);
		old = one.second;
	}
	return text;
}

static void TickStep(Section& s, TickScene& scene, const std::string& step)
{
	Map* map = scene.fight.map;
	Game* game = core->GetGame();
	GameControl* gc = core->GetGameControl();
	const auto parts = SplitBy(step, ':');
	std::string ran;
	if (parts[0] == "queues") {
		(map->*Get(MakeQueues()))();
		(map->*Get(SortTheQueues()))();
	} else if (parts[0] == "tick") {
		worldClock += FRAME_MS;
		++game->GameTime;
		++game->Ticks;
		map->UpdateScripts();
		ran = fmt::format(" ran {} {} {} {}", map->Ticks, TicksOf(map->TMap->GetDoors()), TicksOf(map->TMap->GetContainers()), TicksOf(map->TMap->GetInfoPoints()));
	} else if (parts[0] == "seen") {
		map->VisibleBitmap.fill(uint8_t(std::stoi(parts[1])));
		return s.Line("{}", step);
	} else if (parts[0] == "resume") {
		gc->*Get(DialogBits()) &= ~DF_FREEZE_SCRIPTS;
		return s.Line("{}", step);
	} else if (parts[0] == "dialog") {
		gc->*Get(DialogBits()) &= ~DF_IN_DIALOG;
		if (parts[1] == "1") gc->*Get(DialogBits()) |= DF_IN_DIALOG;
		return s.Line("{}", step);
	} else if (parts[0] == "puts") {
		Living(scene.ids.at(parts[1][0]))->SetPosition(DottedPoint(parts[2]), false);
		return s.Line("{}", step);
	} else {
		fprintf(stderr, "no step: %s\n", step.c_str());
		Fail(__LINE__);
	}
	const int draws = Draws();
	const std::string changes = TickChanges(scene);
	s.Line("{} = run {} display {} hostile {} frozen {} stopper {}{} |{} draws {}{}", step, QueueText(scene, 0), QueueText(scene, 1), int(map->*Get(EnemiesSeen())), int(bool(gc->GetDialogueFlags() & DF_FREEZE_SCRIPTS)),
	       LetterOf(scene, game->GetTimestopOwner()), ran, changes, draws, Events());
	// what was written before a crash
	fflush(s.file.f);
}

static void Ticks(Section& s, const std::vector<FightGroup>& groups)
{
	for (const FightGroup& group : groups) {
		InGame(group.game, CombatFiles(group.folder, "projectiles"), [&](Map* map) {
			const std::string start = InNumbers(group.start);
			if (start.find(":Elsewhere") != std::string::npos) {
				Map* other = core->GetGame()->GetMap(ResRef("ar0110"), false);
				Isolate(other);
				// or a journey of the party would save the game
				other->AreaFlags |= AF_NOSAVE;
			}
			s.Line("== {} {} | {}", group.game, group.folder, start);
			int number = 0;
			for (const std::string& one : group.cases) {
				++number;
				const size_t bar = one.find('|');
				const std::string words = InNumbers(one.substr(0, bar));
				s.Line("> {}", words);
				InChild([&] {
					TickScene scene;
					scene.fight.map = map;
					for (const auto& word : SplitBy(start + " " + words, ' ')) {
						if (!word.empty()) TickWord(scene.fight, word);
					}
					Events();
					for (const auto& who : scene.fight.people) {
						who.second->ClearTriggers();
						scene.ids[who.first] = who.second->GetGlobalID();
					}
					// C++ gives them no value before a saved game is read
					core->GetGame()->beasts.fill(0);
					for (const auto& facts : AllFacts(scene)) scene.before[facts.first] = facts.second;
					Seed(number);
					for (const auto& step : SplitBy(one.substr(bar + 1), ' ')) {
						if (step.empty()) continue;
						const size_t star = step.find('*');
						const int times = star == std::string::npos ? 1 : std::stoi(step.substr(star + 1));
						for (int i = 0; i < times; ++i) TickStep(s, scene, step.substr(0, star));
					}
				});
			}
		});
	}
}

// ---- T720 ----

static void AreaQueues(Section& s, const std::string& game)
{
	Inputs in { 720 };
	const auto one = [&](std::initializer_list<int> numbers) { return numbers.begin()[in.pick(0, int(numbers.size()) - 1)]; };
	std::vector<std::string> cases;
	for (int n = 0; n < 200; ++n) {
		std::string words;
		int y = 0;
		bool stays = false;
		// "g", "k" and "l" are the letters of variables
		for (const char who : std::string("abcdmnop")) {
			const auto add = [&](const std::string& word) { words += fmt::format("{}{}{}", words.empty() ? "" : " ", who, word); };
			// b stands as low as a, and often p as low as o
			if (who != 'b' && !(who == 'p' && in.pick(0, 1))) y = in.pick(800, 1000);
			const bool joins = who < 'd' && in.pick(0, 2) == 0;
			const int x = in.pick(400, 1000);
			add(fmt::format("+{},{}{}", x, y, joins ? ",p" : ""));
			if (!joins) add(fmt::format(".EA={}", one({ 2, 30, 128, 200, 201, 255 })));
			if (in.pick(0, 3) != 0) add("%noflags=65536");
			int flags = one({ 0, 0, 0, 0x100000, 0x100000, 2, 8, 0x100008, 64, 0x800000 });
			// one member has to stay, as LeaveParty selects PCs[0] of an empty party
			if (joins && flags == 64 && !stays) flags = 0;
			stays = stays || (joins && flags != 64);
			if (flags) add(fmt::format("%flags={}", flags));
			const int stance = one({ 7, 7, 7, 5, 9, 9 });
			if (stance != 7) add(fmt::format("%stance={}", stance));
			if (in.pick(0, 4) == 0) add("%hours=0");
			if (in.pick(0, 1)) {
				const int ticks = in.pick(0, 6);
				const int check = in.pick(0, 9);
				add(fmt::format("%ticks={}", ticks));
				add(fmt::format("%check={}", check));
			}
			if (in.pick(0, 5) == 0) add(".AVATARREMOVAL=1");
			if (in.pick(0, 5) == 0) add(".MC_FLAGS=32768");
			if (game == "pst") add(fmt::format(".ANIMATION_ID={}", in.pick(0, 15) + 256 * in.pick(0, 1)));
		}
		if (in.pick(0, 3)) words += " :Auto_Pause_State=128";
		if (in.pick(0, 1)) words += " :Auto_Pause_Center=1";
		if (in.pick(0, 2) == 0) words += " :Enemies=1";
		static const std::array<const char*, 4> steps { "queues*3", "queues resume queues*2", "queues resume seen:0 queues resume seen:255 queues", "queues*2 resume seen:204 queues" };
		cases.push_back(fmt::format("{} | {}", words, steps[in.pick(0, 3)]));
	}
	Ticks(s, { { game, "ticks", ":Nobody=1 :Seen=51", cases } });
}

// ---- T721 ----

static void WhoRuns(Section& s, const std::string& game)
{
	const std::string all = " | tick*6";
	const std::string waits = "/area~83/3 /door~83/3 /chest~83/3 /inside~83/3 /beside~83/3 a%acts=83/3 ";
	std::vector<std::string> cases;
	for (const char* words : {
		     "",
		     "a%acts=83/2 a%acts=23/0/700.900 b%acts=63/1 c%acts=83/4",
		     "a%goes=700,900 b%goes=600,960 c%goes=640,800",
		     // asleep, out of his schedule, dead, or out of view, which is asked every few ticks
		     "a%noflags=65536 b%noflags=65536 c%noflags=65536",
		     "a%hours=0 b%hours=0 b%noflags=65536",
		     "b%stance=9 c%stance=9 c%flags=0x100000 c%goes=700,900",
		     "b%noflags=65536 b%stance=5 c%noflags=65536 c%stance=9",
		     ":Seen=0 b%noflags=65536 c%noflags=65536 c%ticks=5 c%check=7",
		     // no scripts, or none from the middle of a tick on
		     ":Frozen=1",
		     "/area~351",
		     "/area~83/2 /area~351",
		     "/door~83/1 /door~351",
		     "a%acts=351",
		     "b%acts=83/2 b%acts=351 c%goes=640,800",
		     // the time stands still
		     ":TimeStop=3 c%goes=640,800",
		     "b%stops=3 c%goes=640,800",
		     "b%stops=3 c%immune=1 a%acts=83/2 c%acts=83/2",
		     "b%stops=0",
		     // helpless
		     "c.STATE_ID=32 c%flags=0x1000002 c%goes=640,800",
		     "b.STATE_ID=32 b%flags=0x1000002 b%acts=83/2 :OverrideFlag=1",
		     "b.STATE_ID=32 b%flags=0x1000002 b%acts=83/2 :OverrideTime=100000",
		     "b.STATE_ID=32 b.RACE=190 b%flags=0x1000002 b%acts=83/2",
		     "b.STATE_ID=1 b%acts=83/2 c.STATE_ID=8 c%goes=640,800",
		     // on the way, but the path was blocked
		     "a%goes=700,900 a%backoff=1 c%goes=640,800 c%backoff=2",
		     "a%backoff=1 b%backoff=2",
		     "c%goes=640,800 c%backoff=2 c.STATE_ID=8",
		     // the queues find an enemy, so the scripts are frozen before anybody runs
		     ":Auto_Pause_State=128 b.EA=255 b%noflags=65536 /area~83/3",
	     }) cases.push_back(words + all);
	cases.push_back(waits + all);
	cases.push_back(waits + ":Dialog=1" + all);
	const std::string regions = ":Nobody=1 /inside=1,590,890,20,20,0,0 /beside=1,800,890,20,20,256,0 ";
	std::vector<std::string> others;
	for (const char* master : { ":Master=1 ", ":Master=0 " }) {
		others.push_back(master + waits.substr(0, waits.find("a%")) + "b%acts=83/3 c%goes=700,900" + all);
		others.push_back(fmt::format("{}/area~351{}", master, all));
		others.push_back(fmt::format("{}b%area=1 c%area=1 /area~83/3 | tick*3", master));
	}
	Ticks(s, { { game, "ticks", regions + "a+600,900,p b+640,960 c+700,860 b.EA=128 c.EA=128", cases }, { game, "ticks", regions + "b+640,960 c+700,860 b.EA=128 c.EA=128", others } });
}

// ---- T722 ----

static void RegionTicks(Section& s, const std::string& game)
{
	const std::string all = " | tick*4";
	const std::string around = "590,890,20,20";
	std::vector<std::string> cases;
	// 2 starts again, 64 is for others too, 256 is off
	for (const int flags : { 0, 2, 64, 66, 256 }) {
		for (const int trapped : { 1, 0 }) cases.push_back(fmt::format("/trap=0,{},{},{},-,-,HITS{}", around, flags, trapped, all));
	}
	for (const char* words : {
		     // no sound and no script
		     "/trap=0,590,890,20,20,0,1",
		     // two of them in it, and one after the other
		     "b=604,904 /trap=0,590,890,20,20,2,1,-,-,HITS",
		     "b=604,904 /trap=0,590,890,20,20,0,1,-,-,HITS",
		     // two traps, and somebody else in one
		     "/first=0,590,890,20,20,0,1,-,-,HITS /second=0,580,880,40,40,2,1,-,-,DONE",
		     "/first=0,690,890,20,20,0,1,-,-,HITS /second=0,630,950,20,20,66,1,-,-,DONE",
		     "/off=0,590,890,20,20,256,1,-,-,HITS /on=0,590,890,20,20,0,1,-,-,DONE",
		     "a%noflags=65536 :Seen=0 /trap=0,590,890,20,20,0,1,-,-,HITS",
		     // texts
		     "/text=1,590,890,20,20,0,0 /off=1,590,890,20,20,256,0 /text~83/2 /off~83/2",
	     }) cases.push_back(words + all);
	cases.push_back("/trap=0,590,890,20,20,2,1,-,-,HITS | tick puts:a:500.900 tick*2 puts:a:600.900 tick*2");
	cases.push_back("/trap=0,590,890,20,20,0,1,-,-,HITS | tick puts:a:500.900 tick*2 puts:a:600.900 tick*2");
	const std::string out = "AR0110,Entrance_1";
	for (const int flags : { 0, 4, 256 }) cases.push_back(fmt::format("/out=2,{},{},0,{} a%exit=out{}", around, flags, out, all));
	for (const char* words : {
		     // not on the way to this one
		     "/out=2,590,890,20,20,0,0,AR0110,Entrance_1",
		     "/out=2,590,890,20,20,0,0,AR0110,Entrance_1 /other=2,900,890,20,20,0,0,AR0110,Entrance_1 a%exit=other",
		     "/out=2,590,890,20,20,0,0,AR0110,Entrance_1 a%exit=out a%noflags=0x1000",
		     "/out=2,590,890,20,20,0,0,AR0110,Entrance_1 a%exit=out a%flags=0x8000",
		     // not there yet
		     "/out=2,900,890,20,20,0,0,AR0110,Entrance_1 a%exit=out",
		     // somebody else, or two of them
		     "/out=2,630,950,20,20,0,0,AR0110,Entrance_1 n%exit=out",
		     "/out=2,590,890,120,20,0,0,AR0110,Entrance_1 a%exit=out b%exit=out a%selected=0 b%selected=0",
		     "/out=2,590,890,20,20,0,0,AR0110,Entrance_1 a%exit=out a%acts=83/3",
		     // without an area behind it
		     "/out=2,590,890,20,20,0,0 a%exit=out",
		     // a trap and an exit at the same place
		     "/trap=0,590,890,20,20,0,1,-,-,HITS /out=2,590,890,20,20,0,0,AR0110,Entrance_1 a%exit=out",
	     }) cases.push_back(words + all);
	// nobody leaves during a dialog, wherever the exit is
	for (const char* place : { "590", "900" }) cases.push_back(fmt::format("/out=2,{},890,20,20,0,0,{} a%exit=out b%exit=out | dialog:1 tick*2 dialog:0 tick*2", place, out));
	const std::string start = ":Elsewhere=1 :Nobody=1 a+600,900,p b+700,900,p n+640,960 n.EA=128";
	// 48 is the cursor of a portal. 1 shows it and 2 opens it. Its animation is in the folder "pictures"
	std::vector<std::string> portals;
	for (const int trapped : { 0, 1, 2, 3 }) portals.push_back(fmt::format("/gate=2,900,890,20,20,0,{},{},-,48{}", trapped, out, all));
	portals.push_back(fmt::format("/gate=2,900,890,20,20,256,2,{},-,48 /trap=0,{},0,2,-,-,HITS,48{}", out, around, all));
	Ticks(s, { { game, "ticks", start, cases }, { game, "pictures", start, portals } });
}

static void TickVectors(VectorFile& file)
{
	struct Kind {
		const char* title;
		std::vector<const char*> games;
		std::function<void(Section&, const std::string&)> run;
	};
	const std::vector<Kind> kinds {
		{ "queues of an area", { "bg2", "iwd2", "pst" }, AreaQueues },
		{ "who runs in an area", { "bg2", "iwd2" }, WhoRuns },
		{ "regions in a tick", { "bg2", "iwd2", "pst" }, RegionTicks },
	};
	for (const auto& kind : kinds) {
		for (const char* game : kind.games) {
			const std::string title = fmt::format("{} in {}", kind.title, game);
			Guarded(file, title, [&] {
				// the animation of a portal, and before the first file is loaded
				showsPictures = std::string(kind.title) == "regions in a tick" && std::string(game) == "pst";
				Section s(file, title, Section::ALL);
				kind.run(s, game);
			});
		}
	}
}

// ---- T625 ----

static void KnownTicks(VectorFile& file)
{
	// The way out leads to 1745,1777 of ar0110. The trap is at that place, but of ar0100. In the second case nobody leaves, and in the third one the trap is before the exit.
	const std::string left = "a trap in the area that somebody has left (D1000)";
	Guarded(file, left, [&] {
		Section s(file, left, Section::ALL);
		const std::string out = "/out=2,590,890,20,20,0,0,AR0110,Entrance_1";
		const std::string trap = "/trap=0,1645,1677,200,200,2,1,-,-,HITS";
		Ticks(s, { { "bg2", "ticks", ":Elsewhere=1 :Nobody=1 a+600,900,p b+700,900,p", { out + " " + trap + " a%exit=out | tick", out + " " + trap + " | tick", trap + " " + out + " a%exit=out | tick" } } });
	});
}

#endif
