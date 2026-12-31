// SPDX-FileCopyrightText: 2026 Contributors to the GemRB project <https://gemrb.org>
//
// SPDX-License-Identifier: GPL-2.0-or-later

// The vectors for one tick of an area: its queues (T720), who runs (T721), its regions (T722), for the frames of the game (T723), actors that rest (T724) and the weather (T725), and T625 for D999 and D1000. WorldVectors.h includes this file behind WorldVectorsProjectiles.h.
//
// The sections have the groups, cases and words of WorldVectorsCombat.h, with the files of tests/resources/projectiles. Its folder "ticks" has the action 351 PauseGame, and the numbers of the creatures that the player has seen. More words:
//   :Seen=n                each byte of the bitmap of what the party sees is n, so the bits are columns of 32 pixels
//   :Nobody=1              nobody is in the area, for the words behind it
//   :Elsewhere=1           ar0110 is loaded, and nobody saves the game there. It counts only at the start of a group
//   :Masters=1             ar0110 is a master area too, so it comes before ar0100 when it is loaded. It counts only at the start of a group
//   :Spawn=x,y             a spawn point that waits, and whose time is over
//   :Master=0 or 1  :Enemies=1  whether it is a master area, which ar0100 is; an enemy was in view before
//   a%hours=n              the hours of his schedule, as bits
//   a%check=n              lastScriptCheck
//   a%stops=n              he stops the time for n ticks
//   a%immune=1             no stop of the time counts for him
//   a%backoff=n            the ticks until he looks for a new path
//   a%exit=NAME            he is on the way to this region
//   :View=x,y,w,h          the part of the area that is in the window
//   :Centers=0 or 1        whether the view goes to the next one who is asked for, 1 without it
//   :Size=n                the most members of the party
//   :Queued=1              paths are searched behind each frame, as the threads of the engine do, and not inside of the request
//   :Chances=rain,snow,lightning   of the area, in percent  :Bits=n   the bits of the weather
//   a%aims=x,y             he casts at this place
//   a%waits=n              his wait
//   a%attacks=b            he attacks b in each tick, and has no blow left in this round
//   a%acts=id/n/x.y        he gets this action. "/n" and "/x.y" may be missing
//   a%leaves=AREA/x.y      he gets the action LeaveArea
//   a%familiar=1           he is a familiar of the party
//   /NAME=kind,x,y,w,h,flags,trapped[,AREA,Entrance[,SOUND[,cursor]]]   a region behind the others: 0 trap, 1 info, 2 travel. "_" in the entrance is a space, and "-" is nothing. It launches at 10,10 below its corner
//   /NAME~id/n             the region gets this action. "area", "door" and "chest" are the area and the first ones there
// Steps:
//   queues                 GenerateQueues and SortQueues
//   tick                   33 ms and one tick of the game later: UpdateScripts of ar0100
//   spawns                 the method and the next time of each spawn point of ar0100, of which the bit 4 is for one that waits
//   seen:n                 as above
//   resume                the scripts are not frozen any more
//   dialog:0 or 1          a dialog ends or begins
//   puts:a:x.y             a stands there now
//   freeze                 the scripts are frozen, the other way round is "resume"
//   chances:rain:snow:lightning   as above
//   black:n  clear:n       a fade to or from black for n ticks begins
//   shake:x.y:n            the screen shakes for n ticks
//   moves:x.y:speed        the view begins to go there
//   frame:ms               the clock goes on, and Interface::GameLoop. For its line see FrameText
//   rests:a                HibernateIfAble: its answer
//   picture:ms[:n]         n pictures, the clock goes on before each: DrawWeather of the view. For its line see WeatherText
//   time:n                 AdvanceTime
//   storm:n                StartRainOrSnow with these bits, whatever falls already
// A line is "<step> = run <queue> display <queue> hostile <0 or 1> frozen <0 or 1> stopper <who>[ ran <ticks of the area, doors, containers and regions>] | <what changed> draws <n><events>". The queues are in the order in which the actors run.
// The steps from "seen" to "moves" have a line with nothing but the step.
// What changed is "name[fact value; ...]" for each actor, for the area, "d<n>" the doors, "c<n>" the containers and each region, and "game[...]". One who is in no list any more is "name[gone]".

#ifndef WORLD_VECTORS_TICK_H
#define WORLD_VECTORS_TICK_H

OPEN(BackoffOf, &Movable::randomBackoff, int Movable::*);
OPEN(RegionOf, &Actor::InTrap, ieDword Actor::*);
OPEN(QueuesOf, &Map::queue, std::vector<Actor*> (Map::*)[int(Priority::Ignore)]);
OPEN(EnemiesSeen, &Map::hostilesVisible, bool Map::*);
OPEN(GameFrame, &Interface::GameLoop, void (Interface::*)());
OPEN(ViewOf, &GameControl::viewport, Region GameControl::*);
OPEN(RestOf, &Actor::HibernateIfAble, bool (Actor::*)());
OPEN(ColorOfDrops, &Particles::color, Color Particles::*);

struct TickScene {
	Fight fight;
	// the actors of the fight, who may be deleted
	std::map<char, ScriptID> ids;
	std::map<std::string, Facts> before;
	bool queued = false;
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

static void SetChances(Map* map, int rain, int snow, int lightning)
{
	map->Rain = ieWord(rain);
	map->Snow = ieWord(snow);
	map->Lightning = ieWord(lightning);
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
	if (name == ":Elsewhere" || name == ":Masters") return;
	if (name == ":Master") {
		map->MasterArea = value == "1";
		return;
	}
	if (name == ":Enemies") {
		map->*Get(EnemiesSeen()) = true;
		return;
	}
	const auto parts = SplitBy(value, ',');
	const auto number = [&](size_t i) { return int(FieldNumber(parts, i)); };
	if (name == ":Spawn") {
		map->AddSpawn(ieVariable("spawn"), Point(number(0), number(1)), {})->Method = SPF_NOSPAWN | SPF_WAIT;
		return;
	}
	Game* game = core->GetGame();
	if (name == ":View") {
		core->GetGameControl()->*Get(ViewOf()) = Region(number(0), number(1), number(2), number(3));
		// the port has no size for the weather before the first picture
		game->weather->SetRegion(0, 0, 0, 0);
		return;
	}
	if (name == ":Centers") {
		core->GetGameControl()->SetScreenFlags(ScreenFlags::CenterOnActor, number(0) ? BitOp::OR : BitOp::NAND);
		return;
	}
	if (name == ":Size") {
		game->partysize = number(0);
		return;
	}
	if (name == ":Queued") {
		PathFinderScheduler::Stop();
		PathFinderScheduler::Start(0, "queued");
		return;
	}
	if (name == ":Chances") return SetChances(map, number(0), number(1), number(2));
	if (name == ":Bits") {
		game->WeatherBits = ieWord(number(0));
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
	} else if (field == "aims") {
		who->objects.LastTargetPos = Point(number(0), number(1));
	} else if (field == "waits") {
		who->*Get(WaitOf()) = tick_t(number(0));
	} else if (field == "attacks") {
		const Actor* other = PersonOf(fight, value);
		// the same target as before, so there is no message and no war cry
		who->objects.LastTarget = who->objects.LastTargetPersistent = other->GetGlobalID();
		who->Timers.roundStart = game->GameTime;
		who->attackcount = 0;
		who->*Get(RoundAttacks()) = 1;
		who->AddAction(GenerateActionDirect("NIDSpecial3()", other));
	} else if (field == "acts") {
		who->AddAction(OrderIn(value));
	} else if (field == "leaves") {
		const auto way = SplitBy(value, '/');
		const auto action = MakeOrder(91, -1, DottedPoint(way[1]), false);
		action->resref0Parameter = ResRef(way[0]);
		who->AddAction(action);
	} else if (field == "familiar") {
		Put(who, { { IE_EA, EA_FAMILIAR } });
		game->AddNPC(who);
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

static std::string TickChanges(TickScene& scene, bool onlyPeople = false)
{
	std::string text;
	for (const auto& one : AllFacts(scene)) {
		// the letters of the actors
		if (onlyPeople && one.first.size() != 1) continue;
		Facts& old = scene.before[one.first];
		std::string changed = ChangedFacts(old, one.second);
		if (one.second.empty() && !old.empty()) changed = "gone";
		if (!changed.empty()) text += fmt::format(" {}[{}]", one.first, changed);
		old = one.second;
	}
	return text;
}

// The time of the game, the real time, the ticks of the game and of each area in their order, the current area and the last master area, the view, whether it goes to the next one who is asked for, whether it moves and whether the screen fades, the ticks until the fight is over
static std::string FrameText()
{
	const Game* game = core->GetGame();
	const GameControl* gc = core->GetGameControl();
	const Region view = gc->Viewport();
	std::string areas;
	for (size_t i = 0; i < game->GetLoadedMapCount(); ++i) areas += fmt::format("{}{}*{}", i ? "," : "", Text(game->GetMap(i)->GetScriptRef()), game->GetMap(i)->Ticks);
	return fmt::format("time {} real {} ticks {} areas {} in {} master {} view {},{} {}x{} centers {} moves {} fades {} fight {}", game->GameTime.load(), game->RealTime, game->Ticks, areas, Text(game->CurrentArea), Text(game->LastMasterArea), view.x, view.y, view.w, view.h,
			   int(bool(gc->GetScreenFlags().Test(ScreenFlags::CenterOnActor))), int(core->timer.ViewportIsMoving()), int(core->timer.IsFading()), game->CombatCounter);
}

// The bits, then phase, type, path, spawn, color of the table, color and box of what falls, how many points of all do, and the hash of all states and places
static std::string WeatherText()
{
	const Game* game = core->GetGame();
	const Particles& falls = *game->weather;
	const Region& box = falls.*Get(BoxOfSparks());
	std::string states;
	int alive = 0;
	for (const auto& point : falls.*Get(PointsOfSparks())) {
		states += fmt::format("{}:{} ", point.state, Str(point.pos));
		alive += point.state != -1;
	}
	return fmt::format("bits {:x} phase {} type {} path {} spawn {} color {} {:08x} box {},{} {}x{} alive {}/{} {:016x}", game->WeatherBits, falls.GetPhase(), falls.*Get(TypeOfSparks()), falls.*Get(PathOfSparks()), falls.*Get(SpawnOfSparks()), falls.*Get(ColorOfSparks()),
			   (falls.*Get(ColorOfDrops())).Packed(), box.x, box.y, box.w, box.h, alive, (falls.*Get(PointsOfSparks())).size(), Fnv(FNV_START, states));
}

// False if this is no step of the game, but one of an area
static bool GameStep(Section& s, TickScene& scene, const std::string& step)
{
	const auto parts = SplitBy(step, ':');
	const std::string& name = parts[0];
	const auto number = [&](size_t i, int otherwise = 0) { return int(FieldNumber(parts, i, otherwise)); };
	Game* game = core->GetGame();
	GameControl* gc = core->GetGameControl();
	std::string answer;
	bool onlyStep = false;
	if (name == "freeze") {
		gc->*Get(DialogBits()) |= DF_FREEZE_SCRIPTS;
		onlyStep = true;
	} else if (name == "chances") {
		SetChances(scene.fight.map, number(1), number(2), number(3));
		onlyStep = true;
	} else if (name == "black") {
		core->timer.SetFadeToColor(number(1));
		onlyStep = true;
	} else if (name == "clear") {
		core->timer.SetFadeFromColor(number(1));
		onlyStep = true;
	} else if (name == "shake") {
		core->timer.SetScreenShake(DottedPoint(parts[1]), number(2));
		onlyStep = true;
	} else if (name == "moves") {
		core->timer.SetMoveViewPort(DottedPoint(parts[1]), number(2), false);
		onlyStep = true;
	} else if (name == "frame") {
		worldClock += number(1);
		(core->*Get(GameFrame()))();
		// in place of the threads
		if (scene.queued) Get(SearchPaths())(0);
		answer = FrameText() + " |" + TickChanges(scene, true);
	} else if (name == "rests") {
		const int rests = (PersonOf(scene.fight, parts[1])->*Get(RestOf()))();
		answer = fmt::format("{} |{}", rests, TickChanges(scene, true));
	} else if (name == "picture") {
		std::vector<std::string> calls;
		drawn = &calls;
		for (int i = 0; i < number(2, 1); ++i) {
			worldClock += number(1);
			// this program hides it
			Original<void (*)(Game*, const Region&, bool)>("_ZN5GemRB4Game11DrawWeatherERKNS_6RegionEb")(game, gc->Viewport(), !(gc->GetDialogueFlags() & DF_FREEZE_SCRIPTS));
		}
		drawn = nullptr;
		answer = WeatherText();
	} else if (name == "time") {
		game->AdvanceTime(number(1));
		answer = WeatherText();
	} else if (name == "storm") {
		game->StartRainOrSnow(false, ieWord(number(1)));
		answer = WeatherText();
	} else {
		return false;
	}
	if (onlyStep) {
		Events();
		s.Line("{}", step);
	} else {
		const int draws = Draws();
		s.Line("{} = {} draws {}{}", step, answer, draws, Events());
	}
	fflush(s.file.f);
	return true;
}

static void TickStep(Section& s, TickScene& scene, const std::string& step)
{
	if (GameStep(s, scene, step)) return;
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
	} else if (parts[0] == "spawns") {
		std::string all;
		for (unsigned int i = 0; i < map->GetSpawnCount(); ++i) all += fmt::format(" {}@{}", map->GetSpawn(i)->Method, map->GetSpawn(i)->NextSpawn);
		return s.Line("{} ={}", step, all);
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
			if (start.find(":Masters") != std::string::npos) core->GetGame()->SetMasterArea(ResRef("ar0110"));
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
					FreeAmbients();
					TickScene scene;
					scene.fight.map = map;
					scene.queued = words.find(":Queued") != std::string::npos;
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
	// a spawn point that waits: out of sight, in sight, and too near to the party
	const std::string point = " | spawns tick spawns";
	for (const char* words : { ":Seen=0 :Spawn=1550,100", ":Spawn=1550,100", ":Seen=0 :Spawn=700,900" }) cases.push_back(words + point);
	const std::string regions = ":Nobody=1 /inside=1,590,890,20,20,0,0 /beside=1,800,890,20,20,256,0 ";
	std::vector<std::string> others;
	for (const char* master : { ":Master=1 ", ":Master=0 " }) {
		others.push_back(master + waits.substr(0, waits.find("a%")) + "b%acts=83/3 c%goes=700,900" + all);
		others.push_back(fmt::format("{}/area~351{}", master, all));
		others.push_back(fmt::format("{}b%area=1 c%area=1 /area~83/3 | tick*3", master));
	}
	for (const char* master : { ":Master=1 ", ":Master=0 " }) others.push_back(master + std::string(":Seen=0 :Spawn=1550,100") + point);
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

// ---- T723 ----

static void Frames(Section& s, const std::string& game)
{
	const std::string some = " | frame:10 frame:66*3 frame:33*4 frame:500 frame:10 frame:66";
	const std::string start = ":Nobody=1 :View=100,200,640,480 a+600,900,p b+640,960,p n+900,700 n.EA=128";
	// who joins the party is not selected yet
	const std::string selected = " a%selected=1 b%selected=1";
	std::vector<std::string> cases;
	for (const char* words : {
		     "",
		     ":Centers=0",
		     ":Cutscene=1",
		     ":Dialog=1",
		     ":Frozen=1",
		     ":Dialog=1 :Frozen=1",
		     ":TimeStop=3",
		     // the time in which others cannot do or say anything
		     ":OverrideTime=2",
		     // who is selected: the lowest slot counts, not the first one of the list
		     "a%slot=2 b%slot=1",
		     "a%selected=0",
		     "a%selected=0 b%selected=0",
		     "a%selected=0 b%selected=0 n%selected=1",
		     // more members than the party may have, also while nobody asks for it
		     ":Size=1",
		     ":Size=2",
		     ":Size=1 :Dialog=1",
		     // a new hour, without a new part of the day
		     ":Time=40497",
		     // at the edges of the area
		     "a=20,20",
		     "a=1580,1130",
	     }) cases.push_back(words + some);
	// the time and the fight go on after a pause
	cases.push_back(" | frame:66*2 freeze frame:66 frame:10 frame:500 resume frame:66*2");
	cases.push_back("a%selected=0 | frame:66 freeze frame:66 resume frame:66");
	// what the timer does instead of a tick
	cases.push_back(" | frame:66 black:3 frame:66*2 frame:10 frame:66*2 clear:3 frame:66*5");
	cases.push_back(" | frame:66 black:8 frame:200 freeze frame:200 frame:66 resume frame:66*4");
	cases.push_back(" | frame:66 clear:4 frame:500 frame:66*2");
	cases.push_back(" | frame:66 shake:10.6:4 frame:66*3 frame:33*2 frame:66*3");
	cases.push_back(" | frame:66 shake:10.6:4 frame:66 freeze frame:66*2 resume frame:66*3");
	cases.push_back(":Centers=0 | frame:66 moves:500.400:20 frame:66*4 frame:500 frame:66*20");
	cases.push_back(":Centers=0 | frame:66 moves:500.400:20 frame:66 freeze frame:66*3 resume frame:66*2");
	// before the first frame the timer has no time to compare with
	cases.push_back(":Frozen=1 | black:3 frame:66 resume frame:66*3");
	// the path comes in the tick after the request
	cases.push_back(":Queued=1 a%acts=23/0/700.1000 b=500,900 | frame:66*8");
	cases.push_back(":Queued=1 b%acts=23/0/560.980 | frame:66*8");
	cases.push_back("b%acts=23/0/560.980 | frame:66*5");
	// the script of somebody freezes the game in the middle of a tick
	cases.push_back("b%acts=351 | frame:66*3");
	// a fight
	const std::string blows = "a@w0:wsword/w0 n=620,900 a%attacks=n";
	cases.push_back(blows + " | frame:66*3 freeze frame:66*2 resume frame:66*2");
	cases.push_back(blows + " :Dialog=1 | frame:66*3");
	cases.push_back(":Fight=3 | frame:66*5");
	cases.push_back(":Fight=3 :Frozen=1 | frame:66*3 resume frame:66*4");
	if (game == "bg2") {
		for (const char* words : { ":Protagonist=1 a.STATE_ID=2048 a%selected=0", ":Protagonist=1 b.STATE_ID=2048 b%selected=0", ":Protagonist=2 a.STATE_ID=2048 b.STATE_ID=2048 a%selected=0 b%selected=0" }) cases.push_back(words + std::string(" | frame:66*3"));
	}
	// b is in ar0110, and a member stays in each area, or C++ drops it (WS-14)
	std::vector<std::string> others;
	for (const char* words : {
		     "",
		     "a%selected=0",
		     "a%selected=0 :Cutscene=1",
		     "a%selected=0 :Dialog=1",
		     "a%selected=0 :Frozen=1",
		     "a%selected=0 :Centers=0",
		     "a%selected=0 b%selected=0",
		     "a%selected=0 b%selected=0 a%slot=2 b%slot=1 n%selected=1",
		     "a%slot=2 b%slot=1",
		     "a%selected=0 b%acts=23/0/560.980 a%acts=83/3",
	     }) others.push_back(words + some);
	others.push_back("a%selected=0 :Frozen=1 | frame:66*2 resume frame:66*2");
	others.push_back("a%selected=0 | black:3 frame:66*6");
	// the view stays where it is
	for (const char* words : { "a%selected=0 :Cutscene=1 :Centers=0", "a%selected=0 :Dialog=1 :Centers=0" }) others.push_back(words + some);
	Ticks(s, { { game, "ticks", start + selected, cases }, { game, "ticks", ":Elsewhere=1 " + start + " b%elsewhere=1" + selected, others } });
}

// Members of the party in ar0100. One stays there, or C++ drops the area.
static const std::string membersAtHome = ":Nobody=1 :View=100,200,640,480 a+600,900,p b+640,960,p n+900,700 n.EA=128 a%selected=1 b%selected=1";

// Areas that come in the middle of a tick, and an actor whom another one takes along before his turn (T723)
static void AreaChanges(Section& s, const std::string& game)
{
	// all who are selected go together
	const std::string out = "/out=2,590,890,20,20,0,0,AR0110,Entrance_1 a%exit=out b%selected=0";
	const std::vector<std::string> loads { out + " | frame:66*4", out + " b%acts=23/0/560.980 | frame:66*4" };
	// n is a familiar and goes with the first member. His turn comes after that of a, and in the second case before it
	const std::vector<std::string> taken { "n%familiar=1 n=660,980 a%leaves=ar0110/400.400 | frame:66*3", "n%familiar=1 a%leaves=ar0110/400.400 | frame:66*3" };
	Ticks(s, { { game, "ticks", membersAtHome, loads },
		   { game, "ticks", ":Masters=1 " + membersAtHome, loads },
		   { game, "ticks", ":Elsewhere=1 " + membersAtHome, taken },
		   { game, "ticks", ":Masters=1 :Elsewhere=1 " + membersAtHome, taken } });
}

// Who leaves in his own turn and wants to walk on in the new area, which comes behind ar0100 and then before it (T723)
static void Leavers(Section& s, const std::string& game)
{
	const std::vector<std::string> cases {
		"a%leaves=ar0110/400.400 a%acts=23/0/500.400 | frame:66*4",
		"a%leaves=ar0110/400.400 a%acts=23/0/400.500 | frame:66*4",
		// only the wait for a new path goes on in ar0100
		"a%backoff=3 a%leaves=ar0110/400.400 a%acts=23/0/500.400 | frame:66*6",
		"a%leaves=ar0110/400.400 | frame:66*3",
	};
	Ticks(s, { { game, "ticks", ":Elsewhere=1 " + membersAtHome, cases }, { game, "ticks", ":Masters=1 :Elsewhere=1 " + membersAtHome, cases } });
}

// ---- T724 ----

static void WhoRests(Section& s, const std::string& game)
{
	std::vector<std::string> cases;
	for (const char* words : {
		     "",
		     "a%flags=0x100000",
		     "a%noflags=0x10000",
		     "a.ENABLEOFFSCREENAI=1",
		     "a%target=b",
		     "a%aims=700,900",
		     "a%aims=0,0",
		     "a%cast=b,SPWI101",
		     "a%flags=2",
		     "a%flags=8",
		     "a%does=63",
		     "a%acts=63/1",
		     "a.MC_FLAGS=0x200000",
		     "a=640,960 a%goes=560,980",
		     ":Queued=1 a=640,960 a%goes=560,980",
		     "a%waits=1",
		     "a.EA=255",
		     "a.STATE_ID=2048 a%stance=9 a%flags=8",
	     }) cases.push_back(words + std::string(" | rests:a"));
	Ticks(s, { { game, "ticks", ":Nobody=1 a+600,900 b+700,900", cases } });
}

// ---- T725 ----

static void Weathers(Section& s, const std::string& game)
{
	const std::string some = " | picture:33*3 picture:100*2";
	const std::vector<int> chances { 0, 1, 50, 99, 100 };
	std::vector<std::string> cases;
	for (const int rain : chances) {
		for (const int other : chances) {
			cases.push_back(fmt::format(":Chances={},{},{}{}", rain, 100 - rain, other, some));
			cases.push_back(fmt::format(":Chances={},{},{}{}", other, rain, 50, some));
		}
	}
	const std::string wet = ":Chances=100,0,0";
	const std::string white = ":Chances=0,100,0";
	// indoors, outdoors without weather, weather indoors, and both with other bits
	for (const int type : { 0, 1, 4, 13 }) cases.push_back(fmt::format("{} :AreaType={}{}", wet, type, some));
	for (const char* words : { " :Weather=0", " :Weather=1", " :Frozen=1", " :Bits=0x200", " :Bits=0x201", " :Bits=0x302" }) cases.push_back(wet + words + some);
	// the colors of the rain
	for (const int hour : { 0, 5, 6, 7, 20, 21, 22 }) cases.push_back(fmt::format("{} :Time={}{}", wet, hour * 4500 + 100, " | picture:33*2"));
	// a pause while it falls
	for (const auto& kind : { wet, white }) cases.push_back(kind + " | picture:33*3 freeze picture:33*2 resume picture:33*2");
	// it falls for a long time, and then ends with the answer of a new hour
	for (const auto& kind : { wet, white }) cases.push_back(kind + " | picture:33:100 picture:33:300 chances:0:0:0 time:4500 picture:33*2 picture:33:100 picture:33:350 picture:33*2");
	// a new hour in which it begins
	cases.push_back(":Chances=0,0,0 | picture:33*2 chances:100:0:100 time:4500 picture:33*3");
	cases.push_back(":Chances=0,0,0 | picture:33*2 chances:0:100:0 time:4500 picture:33*3");
	// what scripts begin. The storm grows until the first picture
	for (const char* bits : { "0x1", "0x2", "0x41", "0x141", "0x142", "0x140", "0x0" }) cases.push_back(fmt::format(":Bits=0x200 | storm:{} picture:33*3", bits));
	cases.push_back(":Bits=0x200 :Time=36001 | storm:0x141 picture:33 storm:0x2 picture:33*2 storm:0x0 picture:33*2");
	// chances that equal the roll, and then one less. The seed is the number of the case, and the first picture rolls before it draws anything else
	const auto rolls = [&]() {
		Seed(cases.size() + 1);
		const int first = RAND(1, 100);
		return std::make_pair(first, RAND(1, 100));
	};
	for (const int less : { 0, 1 }) {
		cases.push_back(fmt::format(":Chances={},0,0 | picture:33*2", rolls().first - less));
		cases.push_back(fmt::format(":Chances=100,0,{} | picture:33*2", rolls().second - less));
		cases.push_back(fmt::format(":Chances=0,{},0 | picture:33*2", rolls().second - less));
	}
	Ticks(s, { { game, "ticks", ":Nobody=1 :View=100,200,640,480 :AreaType=5 :Bits=0", cases } });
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
		{ "frames of the game", { "bg2", "pst" }, Frames },
		{ "areas that change in a tick", { "bg2" }, AreaChanges },
		{ "who leaves in his own turn", { "bg2" }, Leavers },
		{ "actors that rest", { "bg2", "iwd2" }, WhoRests },
		{ "weather", { "bg2" }, Weathers },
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
	// C++ rolls for each picture after the new hour, until the answer is no rain
	const std::string hour = "rain and a new hour (D999)";
	Guarded(file, hour, [&] {
		Section s(file, hour, Section::ALL);
		Ticks(s, { { "bg2", "ticks", ":Nobody=1 :View=100,200,640,480 :AreaType=5 :Bits=0 :Chances=90,0,0", { " | picture:33*3 time:4500 picture:33*60" } } });
	});
}

#endif
