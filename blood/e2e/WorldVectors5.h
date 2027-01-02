// SPDX-FileCopyrightText: 2026 Contributors to the GemRB project <https://gemrb.org>
//
// SPDX-License-Identifier: GPL-2.0-or-later

// More vectors for the party, rests, spawns and journeys (stage 5 of WS-11), written to the ends of world.txt and known_differences_world.txt.
// The rules of WorldVectors.h hold here too. Actors are named by their place in the list that the section makes, from 0, so that no global id is in the lines.

#ifndef WORLD_VECTORS_5_H
#define WORLD_VECTORS_5_H

#include "MusicMgr.h"
#include "SaveGameIterator.h"

// ---- orders to travel are listed and not carried out, as actions come with WS-13 ----

// While this is set, orders and automatic saves are events, with the actors of this list.
static const std::vector<Actor*>* travellers = nullptr;
static std::string orderText;

static std::string PlaceIn(const std::vector<Actor*>& actors, const Scriptable* who)
{
	const auto found = std::find(actors.begin(), actors.end(), who);
	return found == actors.end() ? "other" : fmt::format("{}", found - actors.begin());
}

namespace GemRB {

Holder<Action> GenerateAction(std::string text)
{
	if (!travellers) {
		static const auto original = Original<Holder<Action> (*)(std::string)>("_ZN5GemRB14GenerateActionENSt7__cxx1112basic_stringIcSt11char_traitsIcESaIcEEE");
		return original(std::move(text));
	}
	orderText = std::move(text);
	return Action::MakeAction();
}

void GameScript::ExecuteAction(Scriptable* who, Holder<Action> order)
{
	if (!travellers) {
		static const auto original = Original<void (*)(Scriptable*, Holder<Action>)>("_ZN5GemRB10GameScript13ExecuteActionEPNS_10ScriptableESt10shared_ptrINS_6ActionEE");
		return original(who, std::move(order));
	}
	Seen("{} {}", PlaceIn(*travellers, who), orderText);
	who->ReleaseCurrentAction();
}

int SaveGameIterator::CreateSaveGame(int index, bool mqs, Holder<Sprite2D> preview) const
{
	if (!travellers) {
		static const auto original = Original<int (*)(const SaveGameIterator*, int, bool, Holder<Sprite2D>)>("_ZNK5GemRB16SaveGameIterator14CreateSaveGameEibSt10shared_ptrINS_8Sprite2DEE");
		return original(this, index, mqs, std::move(preview));
	}
	Seen("autosave");
	return GEM_OK;
}

}

static void SetBoth(Actor* who, int stat, ieDword value)
{
	who->BaseStats[stat] = who->Modified[stat] = value;
}

OPEN(AmbientLock, &AmbientMgr::mutex, std::recursive_mutex AmbientMgr::*);
OPEN(AmbientListLock, &AmbientMgr::ambientsMutex, std::mutex AmbientMgr::*);
OPEN(AmbientCall, &AmbientMgr::cond, std::condition_variable_any AmbientMgr::*);

OPEN(MusicLock, &MusicLoop::mutex, std::recursive_mutex MusicLoop::*);

// Runs in each process that fork makes. The threads of the sounds are not there, but the locks that one of them held are, and loading a game or changing an area would wait for them for ever.
static void FreeSounds()
{
	if (!worldClock) return;
	auto& ambients = core->GetAmbientManager();
	new (&(ambients.*Get(AmbientLock()))) std::recursive_mutex;
	new (&(ambients.*Get(AmbientListLock()))) std::mutex;
	// it has a lock of its own
	new (&(ambients.*Get(AmbientCall()))) std::condition_variable_any;
	new (&(core->GetMusicLoop().*Get(MusicLock()))) std::recursive_mutex;
}

// Runs in a process of its own that writes its lines itself, for what C++ keeps in static variables or cannot take back. A line "FAILED" stands for a crash.
static void Apart(Section& s, const std::function<void()>& run)
{
	fflush(nullptr);
	const pid_t child = fork();
	if (child == 0) {
		alarm(60);
		run();
		fflush(nullptr);
		_Exit(0);
	}
	int status = 0;
	if (child < 0 || waitpid(child, &status, 0) != child) Fail(__LINE__);
	if (status) s.Line("FAILED {}", status);
}

// ---- journeys (T591) ----

OPEN(ExitOf, &Map::UseExit, void (Map::*)(Actor*, InfoPoint*));

// Inputs and seed 5910 for the demo, 5911 for bg2, 5912 for pst, 5913 for iwd2. ar0100 with the exit 570,870 60x60 and ar0110 with the entrances Gate 600,500 and Side 800,700. Actors, all at 560 + 40 * i, 900: 0 to 2 the party, 3 and 4 rabbits
// that AddNPC takes, 5 a rabbit. 400 steps: kind pick(0,9), actor pick(0,5), then
//   0 to 3 the actor uses the exit; 4, 5 MoveToNewArea: area pick(0,3) of AR0110, AR0110, AR0100, NOWHERE, entrance pick(0,3) of none, Gate, Side, Nowhere, direction pick(0,63), way pick(0,5) (the CT_* numbers);
//   6 the actor goes to 600 + pick(-600,600), 900, is selected or not pick(0,1), allegiance pick(0,3) of 2, 3, 29, 255, state pick(0,5) of dead, stunned, or none for the rest, and has used the exit pick(0,1);
//   7 the exit: flags pick(0,0x7ff), area as above or none pick(0,4), entrance pick(0,3); 8 ar0110: flags pick(0,3), faces of the entrances pick(0,15) twice, and pick(0,100) ticks go by;
//   9 the actor goes to 600,900 of ar0110 or ar0100 pick(0,1), whose events are not listed, with the seed <step>
// The line: step, kind, actor, flags of the exit, when the next message is due, area for the world map, last area of the actor and exit that it used, events: the message, "autosave", and "<actor> <order>".
static void Journeys(VectorFile& file, const std::string& as, int seed)
{
	Map* map = GameWorld(as, 1);
	Map* other = DemoArea("ar0110");
	DemoArea();
	Game* game = core->GetGame();
	std::vector<Actor*> actors;
	for (int i = 0; i < 3; ++i) actors.push_back(AddMember(map, Point(560 + 40 * i, 900)));
	for (int i = 3; i < 6; ++i) actors.push_back(AddCreature(map, "rabbit", Point(560 + 40 * i, 900)));
	for (int i = 3; i < 5; ++i) game->AddNPC(actors[i]);
	const auto wayOut = map->TMap->AddInfoPoint(ieVariable("Exit"), 2, Box(570, 870, 60, 60));
	wayOut->SetMap(map);
	wayOut->SetPos(Point(600, 900));
	other->AddEntrance(ieVariable("Gate"), Point(600, 500), 0);
	other->AddEntrance(ieVariable("Side"), Point(800, 700), 0);
	const std::array<const char*, 5> areas { { "AR0110", "AR0110", "AR0100", "NOWHERE", "" } };
	const std::array<const char*, 4> entrances { { "", "Gate", "Side", "Nowhere" } };
	Section s(file, "journeys in " + as, 60);
	Inputs in { uint64_t(seed) };
	Seed(seed);
	Events();
	game->WorldMapArea = ResRef();
	travellers = &actors;
	for (int n = 0; n < 400; ++n) {
		const int kind = in.pick(0, 9);
		const int place = in.pick(0, 5);
		Actor* who = actors[place];
		if (kind < 4) {
			(map->*Get(ExitOf()))(who, wayOut.get());
		} else if (kind < 6) {
			const ResRef area(areas[in.pick(0, 3)]);
			const ieVariable entrance(entrances[in.pick(0, 3)]);
			const int direction = in.pick(0, 63);
			map->MoveToNewArea(area, entrance, direction, in.pick(0, 5), who);
		} else if (kind == 6) {
			who->SetPosition(Point(600 + in.pick(-600, 600), 900), false);
			who->Selected = in.pick(0, 1);
			SetBoth(who, IE_EA, std::array<ieDword, 4> { { EA_PC, EA_FAMILIAR, EA_GOODBUTBLUE, EA_ENEMY } }[in.pick(0, 3)]);
			const int state = in.pick(0, 5);
			SetBoth(who, IE_STATE_ID, state == 0 ? STATE_DEAD : state == 1 ? STATE_STUNNED :
											 0);
			if (in.pick(0, 1)) who->UseExit(wayOut->GetGlobalID());
		} else if (kind == 7) {
			wayOut->Flags = in.pick(0, 0x7ff);
			wayOut->Destination = ResRef(areas[in.pick(0, 4)]);
			wayOut->EntranceName = ieVariable(entrances[in.pick(0, 3)]);
		} else if (kind == 8) {
			other->AreaFlags = in.pick(0, 3);
			other->GetEntrance(ieVariable("Gate"))->Face = in.pick(0, 15);
			other->GetEntrance(ieVariable("Side"))->Face = in.pick(0, 15);
			game->Ticks += in.pick(0, 100);
		} else {
			Seed(n);
			MoveBetweenAreasCore(who, ResRef(in.pick(0, 1) ? "AR0110" : "AR0100"), Point(600, 900), -1, true);
			Events();
		}
		s.Line("{} {} {} flags {:x} due {} map {} left {}/{}{}", n, kind, place, wayOut->Flags, map->LastGoCloser, Text(game->WorldMapArea), Text(who->LastArea), Text(who->UsedExit), Events());
	}
	travellers = nullptr;
}

// Inputs and seed 5840 for bg1, 5841 for bg2, 5842 for pst. In ar0100 two members and 8 rabbits, all at 900,600. 200 steps: actor pick(0,9) goes to 100 + pick(0,1500), 100 + pick(0,1000), member pick(0,1) with the sight pick(5,30)
// shouts the number pick(-1,2), in the whole area if pick(0,4) is 0.
// The line: step, member, place, sight, number, whole area, then those who have heard it, as actor:trigger/number, with "+" if they remember the one who shouted. Triggers and memories are cleared after each step.
static void Shouts(VectorFile& file, const std::string& as, int seed)
{
	Map* map = GameWorld(as, 1);
	std::vector<Actor*> actors;
	for (int i = 0; i < 10; ++i) actors.push_back(i < 2 ? AddMember(map, Point(900, 600)) : AddCreature(map, "rabbit", Point(900, 600)));
	const auto clear = [&] {
		for (Actor* who : actors) {
			who->ClearTriggers();
			who->objects.LastHeard = who->objects.LastHelp = 0;
		}
	};
	clear();
	Section s(file, "shouts in " + as, 60);
	Inputs in { uint64_t(seed) };
	for (int n = 0; n < 200; ++n) {
		Actor* moved = actors[in.pick(0, 9)];
		const int x = in.pick(0, 1500);
		moved->SetPosition(Point(100 + x, 100 + in.pick(0, 1000)), false);
		const int member = in.pick(0, 1);
		Actor* who = actors[member];
		const int sight = in.pick(5, 30);
		SetBoth(who, IE_VISUALRANGE, sight);
		const int number = in.pick(-1, 2);
		const bool everywhere = in.pick(0, 4) == 0;
		map->Shout(who, number, everywhere);
		std::string heard;
		for (const Actor* one : actors) {
			for (const auto& trigger : one->*Get(TriggersOf())) {
				const ScriptID last = number ? one->objects.LastHeard : one->objects.LastHelp;
				const bool right = trigger.param1 == who->GetGlobalID() && last == who->GetGlobalID();
				heard += fmt::format(" {}:{:x}/{}{}", PlaceIn(actors, one), trigger.triggerID, trigger.param2, right ? "+" : "");
			}
		}
		s.Line("{} {} {} {} {} {}{}", n, member, Str(who->Pos), sight, number, int(everywhere), heard.empty() ? " -" : heard);
		clear();
	}
}

// ---- songs of an area (T593) ----

OPEN(MusicOf, &Interface::music, PluginHolder<MusicMgr> Interface::*);

static std::vector<std::string> startedLists;

struct NotedMusic : MusicMgr {
	void End() override { startedLists.emplace_back("end"); }
	void HardEnd() override { startedLists.emplace_back("hard end"); }
	void Start() override {}
	bool Init() override { return true; }
	bool OpenPlaylist(const ieVariable&) override { return true; }
	int SwitchPlayList(const ieVariable& name, bool) override
	{
		startedLists.push_back(Text(name));
		return 0;
	}
	void PlayNext() override {}
	bool IsPlaying() override { return false; }
	bool IsCurrentPlayList(const ieVariable&) override { return false; }
};

// Without inputs. ar0110 has the song 1 for everything, but another one for the wanted type (for that of the hour the day). ar0100 is the last master area, loaded with the song 2 for everything or not loaded, or the last master area
// does not exist. For all of these, the area itself a master or not, the hours 8 and 22, the types day, night, battle and that of the hour (0xffff), and the songs -1, -2, 0, 2 and 9, the song is asked for twice, as C++ remembers the
// areas without one. The line: last master area, loaded, itself a master, hour, type, song, then the lists that it starts, or "end".
static void AreaSongs(VectorFile& file, const std::string& as)
{
	StartEngine(as);
	StartWorld(1);
	Map* map = DemoArea("ar0110");
	Game* game = core->GetGame();
	core->*Get(MusicOf()) = std::make_shared<NotedMusic>();
	const auto play = Original<void (*)(const Map*, AreaSong, bool, bool)>("_ZNK5GemRB3Map12PlayAreaSongENS_8AreaSongEbb");
	Section s(file, "songs of an area in " + as, Section::ALL);
	for (int last = 0; last < 3; ++last) {
		for (int state = 0; state < 4; ++state) {
			Apart(s, [&] {
				game->LastMasterArea = ResRef(last == 2 ? "NOWHERE" : "AR0100");
				if (last == 0) game->GetMap(ResRef("AR0100"), false)->SongList.fill(2);
				map->MasterArea = state & 1;
				const int hour = state & 2 ? 22 : 8;
				game->GameTime = hour * core->Time.hour_size;
				for (const int type : { 0, 1, 3, 0xffff }) {
					for (const int song : { -1, -2, 0, 2, 9 }) {
						Apart(s, [&] {
							map->SongList.fill(1);
							map->SongList[type == 0xffff ? 0 : type] = ieDword(song);
							startedLists.clear();
							for (int i = 0; i < 2; ++i) play(map, AreaSong(type), false, false);
							std::string text;
							for (const auto& name : startedLists) text += " " + name;
							s.Line("{} {} {} {} {} {}{}", Text(game->LastMasterArea), int(last == 0), state & 1, hour, type, song, text);
						});
					}
				}
			});
		}
	}
}

// ---- spawn files (T597) ----

static std::string spawnDir;

static void SpawnFolder()
{
	spawnDir = fmt::format("{}/cases{}", worldDir, getpid());
	if (!MakeDirectories(spawnDir)) Fail(__LINE__);
	if (!gamedata->AddSource(spawnDir, "cases", PLUGIN_RESOURCE_DIRECTORY, RM_USE_EMPTY_SOURCE)) Fail(__LINE__);
}

// The area is entered by a file with one critter, which has these keys. The actors who came.
static std::vector<Actor*> Critters(Map* map, const std::string& name, const std::string& keys)
{
	WriteAll(spawnDir + "/" + name + ".ini", "[spawn_main]\nenter=in\n[in]\ncritters=first\n[first]\n" + keys);
	const size_t before = map->GetAllActors().size();
	const IniSpawn spawns(map, ResRef(name));
	const auto actors = map->GetAllActors();
	return std::vector<Actor*>(actors.begin() + before, actors.end());
}

// Inputs and seed 5972 for pst, 5973 for iwd2. ar0100 with 6 rabbits. 150 cases: each has EA pick(0,7) of 2, 30, 31, 126, 128, 199, 200, 255, then FACTION, TEAM, GENERAL, RACE, CLASS, SPECIFIC, SEX and SUBRACE pick(1,2),
// alignment pick(1,2) + 16 * pick(1,2), and is dead if pick(0,4) is 0. spec: the first field one of the same 8 if pick(0,1) is 0, else 0, then 8 fields that are pick(1,2) if pick(0,4) is 0, else 0, the alignment (the last one, in iwd2 the
// 7th) with 16 * pick(0,2) more. spec_qty is pick(1,5), and 4 creatures of the file of the game (<game>.cre) are wanted at 400,700.
// The line: case, spec, spec_qty, how many came. They are removed after it.
static void KindsOfCritters(VectorFile& file, const std::string& as, int seed)
{
	Map* map = GameWorld(as, 1);
	SpawnFolder();
	std::vector<Actor*> actors;
	for (int i = 0; i < 6; ++i) actors.push_back(AddCreature(map, "rabbit", Point(400 + 60 * i, 900)));
	const std::array<ieDword, 8> allegiances { { EA_PC, EA_GOODCUTOFF, EA_NOTGOOD, EA_ANYTHING, EA_NEUTRAL, EA_NOTEVIL, EA_EVILCUTOFF, EA_ENEMY } };
	const int alignment = as == "iwd2" ? 6 : 8;
	Section s(file, "critters by their kind in " + as, 60);
	Inputs in { uint64_t(seed) };
	Seed(seed);
	for (int n = 0; n < 150; ++n) {
		for (Actor* who : actors) {
			SetBoth(who, IE_EA, allegiances[in.pick(0, 7)]);
			for (const int stat : { IE_FACTION, IE_TEAM, IE_GENERAL, IE_RACE, IE_CLASS, IE_SPECIFIC, IE_SEX, IE_SUBRACE }) SetBoth(who, stat, in.pick(1, 2));
			const int law = in.pick(1, 2);
			SetBoth(who, IE_ALIGNMENT, law + 16 * in.pick(1, 2));
			SetBoth(who, IE_STATE_ID, in.pick(0, 4) ? 0 : STATE_DEAD);
		}
		std::string spec = fmt::format("[{}", in.pick(0, 1) ? 0 : allegiances[in.pick(0, 7)]);
		for (int i = 1; i < 9; ++i) {
			int value = in.pick(0, 4) ? 0 : in.pick(1, 2);
			if (i == alignment) value += 16 * in.pick(0, 2);
			spec += fmt::format(".{}", value);
		}
		spec += "]";
		const int wanted = in.pick(1, 5);
		const auto came = Critters(map, fmt::format("k{}", n), fmt::format("cre_file={}\nspec={}\nspec_qty={}\ncreate_qty=4\nspawn_point=[400.700:3]\nignore_can_see=1\n", as, spec, wanted));
		s.Line("{} {} {} {}", n, spec, wanted, came.size());
		for (Actor* who : came) map->RemoveActor(who);
	}
	Events();
}

static std::string PlacesOf(const std::vector<Actor*>& actors)
{
	std::string text;
	for (const Actor* who : actors) text += fmt::format(" {}:{}", Str(who->Pos), int(who->GetOrientation()));
	return text.empty() ? " -" : text;
}

// C++ takes 8 characters for the scope, so "GLOBAL::x" is never found (D39). With two zero bytes in the place of "::" the scope is GLOBAL, which shows what the rules would do.
static const std::string withoutColons("GLOBAL\0\0", 8);

// Inputs and seed 5974, ar0100 of the demo without actors that see. 200 cases, the critter is a rabbit: points pick(1,4), each kind pick(0,7) of [0.0:<face>], [x.y], a word that is no point, or [x.y:<face>] for the rest, x is 100 * pick(1,12), y is 100 * pick(5,9) and the
// face pick(0,15) (all drawn for each), and seen or not pick(0,1). Mode pick(0,4) of none, s, r, i, e, then find_safest_point, ignore_can_see, hold_selected_point_key and inc_spawn_point_index pick(0,1) each, facing pick(-1,15), create_qty pick(1,3), the
// variable Next pick(0,9), P 100 * pick(1,12) + 65536 * 100 * pick(5,9), F pick(0,15). All three variables have zero bytes in the place of "::".
// The line: case, mode, the four keys, facing, points, with "+" for a seen one, then the places and faces of those who came, Next, draws.
static void PlacesOfCritters(VectorFile& file)
{
	Map* map = GameWorld("demo", 1);
	Game* game = core->GetGame();
	SpawnFolder();
	Section s(file, "places of critters", 100);
	Inputs in { 5974 };
	Seed(5974);
	for (int n = 0; n < 200; ++n) {
		map->VisibleBitmap.fill(0);
		std::string points;
		std::string shown;
		for (int i = 0, count = in.pick(1, 4); i < count; ++i) {
			const int kind = in.pick(0, 7);
			Point p;
			p.x = 100 * in.pick(1, 12);
			p.y = 100 * in.pick(5, 9);
			const int face = in.pick(0, 15);
			const bool seen = in.pick(0, 1);
			if (kind == 0) p = Point();
			const std::string point = kind == 1 ? fmt::format("[{}.{}]", p.x, p.y) : kind == 2 ? "oops" :
													     fmt::format("[{}.{}:{}]", p.x, p.y, face);
			if (seen) map->VisibleBitmap[FogPoint(p)] = true;
			points += (i ? "," : "") + point;
			shown += (i ? "," : "") + point + (seen ? "+" : "");
		}
		const std::string mode = std::array<const char*, 5> { { "", "s", "r", "i", "e" } }[in.pick(0, 4)];
		std::array<int, 4> flags;
		for (int& flag : flags) flag = in.pick(0, 1);
		const int facing = in.pick(-1, 15);
		const int count = in.pick(1, 3);
		game->locals = ieVarsMap();
		SetVariable(game, "Next", in.pick(0, 9), "GLOBAL");
		const int x = 100 * in.pick(1, 12);
		SetVariable(game, "P", x + 65536 * 100 * in.pick(5, 9), "GLOBAL");
		SetVariable(game, "F", in.pick(0, 15), "GLOBAL");
		std::string keys = fmt::format("cre_file=rabbit\nspec_qty=99\ncreate_qty={}\nspawn_point={}\nfind_safest_point={}\nignore_can_see={}\nhold_selected_point_key={}\ninc_spawn_point_index={}\nfacing={}\n", count, points, flags[0], flags[1], flags[2], flags[3], facing);
		if (!mode.empty()) keys += "point_select=" + mode + "\n";
		keys += "point_select_var=" + withoutColons + "Next\nspawn_point_global=" + withoutColons + "P\nspawn_facing_global=" + withoutColons + "F\n";
		const auto came = Critters(map, fmt::format("p{}", n), keys);
		s.Line("{} {} {}{}{}{} {} {}{} next {} draws {}", n, mode.empty() ? "-" : mode, flags[0], flags[1], flags[2], flags[3], facing, shown, PlacesOf(came), CheckVariable(game, "Next", "GLOBAL"), Draws());
		for (Actor* who : came) map->RemoveActor(who);
	}
	Events();
}

static const char* const groupsWithGaps = R"(2DA V1.0
*
     RDLEVEL RDHOLE   RDFREE RDEND    RDTWICE RDTWICE  RDGONE
0    2       3        *      4        1       2        1
1    *       RABBIT   RABBIT PROTAGON RABBIT  PROTAGON NOBODY
2    *       *        *      *        *       PROTAGON RABBIT
3    *       PROTAGON RABBIT *        *       *        NOBODY
)";

// Inputs and seed 5975, in the engine of bg2 with the table groupsWithGaps in the place of spawngrp.2da: a group with a level only, one with a hole, one without a level, one with a single creature, two of the same name, and one with creatures that do not exist.
// 120 cases: the only member has the level pick(1,6), group pick(0,5), and difficulty pick(0,6) and count pick(0,1), or without them pick(0,1). The line as for the groups of creatures in WorldVectors.h.
static void GroupsWithGaps(VectorFile& file)
{
	StartEngine("bg2", { { "spawngrp.2da", groupsWithGaps } });
	StartWorld(1);
	Map* map = DemoArea();
	Actor* member = AddMember(map, Point(600, 900));
	const std::array<const char*, 6> names { { "RDLEVEL", "RDHOLE", "RDFREE", "RDEND", "RDTWICE", "RDGONE" } };
	Section s(file, "groups of creatures with gaps", 60);
	Inputs in { 5975 };
	Seed(5975);
	for (int n = 0; n < 120; ++n) {
		SetBoth(member, IE_LEVEL, in.pick(1, 6));
		const char* name = names[in.pick(0, 5)];
		int difficulty = in.pick(0, 6);
		unsigned int count = in.pick(0, 1);
		const bool limits = in.pick(0, 1);
		const size_t before = map->GetAllActors().size();
		const ScriptID last = map->SpawnCreature(Point(600, 600), ResRef(name), Size(), 0, limits ? &difficulty : nullptr, limits ? &count : nullptr);
		const auto actors = map->GetAllActors();
		std::string text;
		for (size_t i = before; i < actors.size(); ++i) text += fmt::format(" {}@{}", Text(actors[i]->GetScriptName()), Str(actors[i]->Pos));
		s.Line("{} {} {} {} {}{} draws {}", n, name, last ? "spawned" : "-", difficulty, count, text, Draws());
		for (size_t i = before; i < actors.size(); ++i) map->RemoveActor(actors[i]);
	}
	Events();
}

// Without inputs, in pst and bg2: the variable Known is 1 in the game, 2 in the area and 3 in KAPUTZ. A line for each scope with its value as an area reads it. Then for each scope Known becomes 7 and New 8, with the variables after it as scope, game, area, kaputz.
static void ScopesOfAreas(VectorFile& file, const std::string& as)
{
	Map* map = GameWorld(as, 1);
	Game* game = core->GetGame();
	const auto start = [&] {
		int value = 0;
		for (ieVarsMap* vars : { &game->locals, &map->locals, &game->kaputz }) {
			*vars = ieVarsMap();
			vars->UpdateOrCreate(ieVariable("Known"), ++value, false);
		}
	};
	Section s(file, "variables as areas see them in " + as, Section::ALL);
	for (const char* scope : { "GLOBAL", "LOCALS", "MYAREA", "AR0100", "KAPUTZ", "AR9999" }) {
		start();
		const ieDword value = CheckVariable(map, "Known", ResRef(scope));
		SetVariable(map, "Known", 7, ResRef(scope));
		SetVariable(map, "New", 8, ResRef(scope));
		s.Line("{} {} game {} area {} kaputz {}", scope, value, Variables(game->locals), Variables(map->locals), Variables(game->kaputz));
	}
}

// ---- rests (T593) ----

// CastOnRest finds that nobody needs healing until the list of special spells is loaded, which this does as in GUIScript.cpp.
static void LoadSpecialSpells()
{
	gamedata->GetSpecialSpell(ResRef("noop"));
}

// Inputs and seed 5934 in the engine of bg2, in ar0100, a dungeon where nothing forbids a rest. Three members with a constitution of 19, 10 and 25, and a familiar (rabbit), all with 20 hit points at most. 150 rests: each of the four has pick(1,20) hit points
// with a bonus of pick(0,8), and pick(0,bonus) of it for the maximum too, or a penalty of pick(0,3) instead of both if pick(0,2) is 0, then fatigue pick(0,10) and intoxication pick(0,100). The area interrupts always or never pick(0,1), each hour with one of three
// creatures without a file and a RABBIT, at most pick(1,2) of them, difficulty pick(0,2). The rest: with interruptions if pick(0,3) is not 0, hit points pick(0,10), until all are healed pick(0,1), but never so if somebody has a penalty, as C++ could rest for ever (D846).
// The line: case, answer, ticks that passed, then for each of the four hit points/with bonus/fatigue/intoxication, how many creatures came, triggers of the four, draws, events. Those who came are removed.
static void InterruptedRests(VectorFile& file)
{
	Map* map = GameWorld("bg2", 1);
	Game* game = core->GetGame();
	std::vector<Actor*> actors;
	for (int i = 0; i < 3; ++i) actors.push_back(AddMember(map, Point(400 + 40 * i, 1000)));
	actors.push_back(AddCreature(map, "rabbit", Point(520, 1000)));
	SetBoth(actors[3], IE_EA, EA_FAMILIAR);
	game->AddNPC(actors[3]);
	for (int i = 0; i < 4; ++i) {
		SetBoth(actors[i], IE_CON, std::array<ieDword, 4> { { 19, 10, 25, 10 } }[i]);
		actors[i]->ClearTriggers();
	}
	map->AreaFlags = 0;
	map->AreaType = MapEnv(0x20);
	map->RestHeader.CreatureNum = 4;
	for (int i = 0; i < 4; ++i) {
		map->RestHeader.CreResRef[i] = ResRef(i < 3 ? "NOBODY" : "RABBIT");
		map->RestHeader.Strref[i] = ieStrRef(100 + i);
	}
	map->RestHeader.Enabled = 1;
	LoadSpecialSpells();
	Section s(file, "interrupted rests", 60);
	Inputs in { 5934 };
	Seed(5934);
	Events();
	for (int n = 0; n < 150; ++n) {
		bool penalty = false;
		for (Actor* who : actors) {
			const int points = in.pick(1, 20);
			int bonus = in.pick(0, 8);
			int most = in.pick(0, bonus);
			const int less = in.pick(0, 3);
			if (!in.pick(0, 2)) {
				bonus = -std::min(less, points - 1);
				most = 0;
			}
			penalty = penalty || bonus < 0;
			who->BaseStats[IE_MAXHITPOINTS] = 20;
			who->Modified[IE_MAXHITPOINTS] = 20 + most;
			who->BaseStats[IE_HITPOINTS] = points;
			who->Modified[IE_HITPOINTS] = points + bonus;
			SetBoth(who, IE_FATIGUE, in.pick(0, 10));
			SetBoth(who, IE_INTOXICATION, in.pick(0, 100));
		}
		map->RestHeader.DayChance = map->RestHeader.NightChance = 100 * in.pick(0, 1);
		map->RestHeader.Maximum = in.pick(1, 2);
		map->RestHeader.Difficulty = in.pick(0, 2);
		const RestChecks checks = in.pick(0, 3) ? RestChecks::Area : RestChecks::NoCheck;
		const int hp = in.pick(0, 10);
		const bool healed = in.pick(0, 1);
		core->GetDictionary().Set("Heal Party on Rest", healed && !penalty);
		const ieDword time = game->GameTime;
		const size_t before = map->GetAllActors().size();
		const bool answer = game->RestParty(checks, -1, hp);
		std::string members;
		std::string triggers;
		for (Actor* who : actors) {
			members += fmt::format(" {}/{}/{}/{}", int32_t(who->BaseStats[IE_HITPOINTS]), int32_t(who->Modified[IE_HITPOINTS]), int(who->BaseStats[IE_FATIGUE]), int(who->BaseStats[IE_INTOXICATION]));
			triggers += " " + Triggers(who);
			who->ClearTriggers();
		}
		const auto all = map->GetAllActors();
		s.Line("{} {} {}{} came {}{} draws {}{}", n, int(answer), game->GameTime - time, members, all.size() - before, triggers, Draws(), Events());
		for (size_t i = before; i < all.size(); ++i) map->RemoveActor(all[i]);
	}
}

// ---- questions about the party (T590, T591) ----

// In the engine of bg2 with three members, the third in ar0110.
// Without inputs: the end of the game for each mode of the protagonist (0 nobody, 1 the first one, 2 all), the first member alive, dead, petrified or just dead, the others alive or dead.
// Inputs 5914, 200 cases: infravision with the option pick(0,1), each member of race pick(1,7), with STATE_INFRA if pick(0,3) is 0, dead if pick(0,5) is 0, selected pick(0,1). The line: case, option, for each race, state and selection, then the answer.
// Inputs 5915, 60 cases: three different slots of pick(1,9), drawn again if the slot is taken, and the slots without gaps.
static void PartyQuestions(VectorFile& file)
{
	Map* map = GameWorld("bg2", 1);
	Map* other = DemoArea("ar0110");
	DemoArea();
	Game* game = core->GetGame();
	std::vector<Actor*> party;
	for (int i = 0; i < 3; ++i) party.push_back(AddMember(i < 2 ? map : other, Point(400 + 40 * i, 1000)));
	{
		Section s(file, "the end of the game", Section::ALL);
		for (int mode = 0; mode < 3; ++mode) {
			for (int first = 0; first < 4; ++first) {
				for (int rest = 0; rest < 4; ++rest) {
					game->SetProtagonistMode(ProtagonistMode(mode));
					SetBoth(party[0], IE_STATE_ID, first == 1 ? STATE_DEAD : first == 2 ? STATE_PETRIFIED :
													      0);
					party[0]->SetInternalFlag(IF_JUSTDIED, first == 3 ? BitOp::OR : BitOp::NAND);
					for (int i = 1; i < 3; ++i) SetBoth(party[i], IE_STATE_ID, rest & i ? STATE_DEAD : 0);
					s.Line("{} {} {} {}", mode, first, rest, int(game->EveryoneDead()));
				}
			}
		}
		party[0]->SetInternalFlag(IF_JUSTDIED, BitOp::NAND);
	}
	{
		Section s(file, "infravision", 100);
		Inputs in { 5914 };
		for (int n = 0; n < 200; ++n) {
			const int option = in.pick(0, 1);
			core->GetDictionary().Set("infravision", option);
			std::string members;
			for (Actor* who : party) {
				SetBoth(who, IE_RACE, in.pick(1, 7));
				ieDword state = in.pick(0, 3) ? 0 : STATE_INFRA;
				if (!in.pick(0, 5)) state |= STATE_DEAD;
				SetBoth(who, IE_STATE_ID, state);
				who->Selected = in.pick(0, 1);
				members += fmt::format(" {}/{:x}/{}", int(who->BaseStats[IE_RACE]), state, int(who->Selected));
			}
			game->Infravision();
			s.Line("{} {}{} {}", n, option, members, int(game->PartyHasInfravision()));
		}
		for (Actor* who : party) SetBoth(who, IE_STATE_ID, 0);
	}
	{
		Section s(file, "slots of the party", Section::ALL);
		Inputs in { 5915 };
		for (int n = 0; n < 60; ++n) {
			std::vector<int> slots;
			while (slots.size() < party.size()) {
				const int slot = in.pick(1, 9);
				if (std::find(slots.begin(), slots.end(), slot) == slots.end()) slots.push_back(slot);
			}
			for (size_t i = 0; i < party.size(); ++i) party[i]->InParty = slots[i];
			game->ConsolidateParty();
			s.Line("{} {} {} {} to {} {} {}", n, slots[0], slots[1], slots[2], int(party[0]->InParty), int(party[1]->InParty), int(party[2]->InParty));
		}
	}
}

// Without inputs: a member and three rabbits, of whom the second and the third are selected and the third has slot 9. SaveAsOriginal is 1 and then 0. AddNPC for the member, each rabbit and the first one again.
// The line: SaveAsOriginal, actor, answer, the NPCs, those who are selected, flag IF_FROMGAME and slot of the actor, events.
static void KeptCharacters(VectorFile& file, const std::string& as)
{
	GameWorld(as, 1);
	Section s(file, "characters that the game keeps in " + as, Section::ALL);
	for (const int original : { 1, 0 }) {
		Apart(s, [&] {
			Game* game = core->GetGame();
			Map* map = game->GetCurrentArea();
			std::vector<Actor*> actors { AddMember(map, Point(600, 900)) };
			for (int i = 0; i < 3; ++i) actors.push_back(AddCreature(map, "rabbit", Point(640 + 40 * i, 900)));
			game->SelectActor(nullptr, false, SELECT_QUIET);
			actors[2]->Selected = actors[3]->Selected = 1;
			actors[3]->InParty = 9;
			// not before, as loading an actor of iwd2 crashes with 0 (ResetMC)
			core->config.SaveAsOriginal = original;
			Events();
			const auto places = [&](const std::vector<Actor*>& list) {
				std::string text;
				for (const Actor* who : list) text += (text.empty() ? "" : ",") + PlaceIn(actors, who);
				return text.empty() ? "-" : text;
			};
			for (const int place : { 0, 1, 2, 3, 1 }) {
				const int answer = game->AddNPC(actors[place]);
				std::vector<Actor*> npcs;
				for (int i = 0; i < game->GetNPCCount(); ++i) npcs.push_back(game->GetNPC(i));
				s.Line("{} {} {} npcs {} selected {} kept {} slot {}{}", original, place, answer, places(npcs), places(game->selected), int(bool(actors[place]->GetInternalFlag() & IF_FROMGAME)), int(actors[place]->InParty), Events());
			}
		});
	}
}

// Inputs and seed 5916, the demo with only ar0100 loaded. 40 cases, each from this state: 6 protagons, each pick(0,4): 0 a member and 1 an NPC whose area is ar0110, as they are after their area was removed; 2 a member and 3 an NPC in ar0100; 4 an NPC whose
// area is AR0120. Then pick(0,1): the area ar0110 is loaded, or the party goes there. The line: case, kinds, way, the actors of ar0110 and those of ar0100 in their order, without the ones of the files.
static void ComingBack(VectorFile& file)
{
	Map* map = GameWorld("demo", 1);
	Game* game = core->GetGame();
	Section s(file, "characters that come back to an area", Section::ALL);
	Inputs in { 5916 };
	for (int n = 0; n < 40; ++n) {
		std::array<int, 6> kinds;
		std::string shown;
		for (int& kind : kinds) shown += fmt::format("{}", kind = in.pick(0, 4));
		const int way = in.pick(0, 1);
		Apart(s, [&] {
			std::vector<Actor*> actors;
			for (int i = 0; i < 6; ++i) {
				Actor* who = gamedata->GetCreature(ResRef("protagon"));
				DropScripts(who);
				const bool here = kinds[i] == 2 || kinds[i] == 3;
				if (here) map->AddActor(who, true);
				if (kinds[i] == 0 || kinds[i] == 2) {
					game->JoinParty(who, JP_JOIN);
				} else {
					game->AddNPC(who);
				}
				who->SetPos(Point(400 + 40 * i, 600));
				if (!here) who->AreaName = ResRef(kinds[i] == 4 ? "AR0120" : "AR0110");
				actors.push_back(who);
			}
			if (way) {
				game->MovePCs(ResRef("AR0110"), Point(600, 600), -1);
			} else {
				game->GetMap(ResRef("AR0110"), false);
			}
			const auto places = [&](Map* area) {
				std::string text;
				if (area) {
					for (const Actor* who : area->GetAllActors()) {
						if (std::find(actors.begin(), actors.end(), who) != actors.end()) text += (text.empty() ? "" : ",") + PlaceIn(actors, who);
					}
				}
				return text.empty() ? "-" : text;
			};
			const int index = game->FindMap(ResRef("AR0110"));
			s.Line("{} {} {} new {} old {}", n, shown, way, places(index < 0 ? nullptr : game->GetMap(index)), places(map));
		});
	}
}

// ---- what Blood does in another way (T625) ----

// "ends", "crash", or "endless" for something that does not end within 5 seconds
static const char* HowItEnds(const std::function<void()>& run)
{
	fflush(nullptr);
	const pid_t child = fork();
	if (child == 0) {
		prctl(PR_SET_DUMPABLE, 0);
		alarm(5);
		run();
		_exit(0);
	}
	int status = 0;
	if (child < 0 || waitpid(child, &status, 0) != child) Fail(__LINE__);
	if (!WIFSIGNALED(status)) return "ends";
	return WTERMSIG(status) == SIGALRM ? "endless" : "crash";
}

// The tables send the party of an expansion to ar0110. Two members, SetExpansion(0), then ar0110 is loaded. The places of the members in the lists of both areas.
static void KnownStartArea(VectorFile& file)
{
	const std::string head = "2DA V1.0\n";
	StartEngine("bg2", {
				   { "start.2da", head + "NONE\n XPOS YPOS AREA ROT\nNORMAL NX NY NA NR\nTUTORIAL NX NY NA NR\nEXPANSION EX EY EA ER\n" },
				   { "startpos.2da", head + "0\n 1 2\nNX 1 1\nNY 1 1\nNR 1 1\nEX 500 540\nEY 600 600\nER 4 8\n" },
				   { "startare.2da", head + "NONE\n VALUE\nNA AR0100\nEA AR0110\n" },
			   });
	StartWorld(1);
	Map* map = DemoArea();
	Game* game = core->GetGame();
	const std::vector<Actor*> party { AddMember(map, Point(600, 900)), AddMember(map, Point(640, 900)) };
	Section s(file, "members whose area changes while it is loaded (D845)", Section::ALL);
	const auto lists = [&](const char* when) {
		std::string text;
		for (const char* name : { "AR0100", "AR0110" }) {
			const int index = game->FindMap(ResRef(name));
			text += std::string(" ") + name;
			if (index < 0) continue;
			for (const Actor* who : game->GetMap(index)->GetAllActors()) {
				if (std::find(party.begin(), party.end(), who) != party.end()) text += " " + PlaceIn(party, who);
			}
		}
		s.Line("{}{}", when, text);
	};
	lists("before");
	game->SetExpansion(0);
	lists("expansion");
	game->GetMap(ResRef("AR0110"), false);
	lists("loaded");
}

// Two members of bg2 with 20 hit points at most, of whom the first has 17. The ticks of a rest until all are healed, before the list of special spells is loaded and after it.
// Then how rests end if the first one has a bonus or penalty, and closing the gaps between the slots of both.
static void KnownEndless(VectorFile& file)
{
	Map* map = GameWorld("bg2", 1);
	Game* game = core->GetGame();
	const std::vector<Actor*> party { AddMember(map, Point(600, 900)), AddMember(map, Point(640, 900)) };
	for (Actor* who : party) {
		SetBoth(who, IE_MAXHITPOINTS, 20);
		SetBoth(who, IE_HITPOINTS, 20);
	}
	core->GetDictionary().Set("Heal Party on Rest", 1);
	{
		Section s(file, "rests before the special spells are loaded", Section::ALL);
		for (const char* when : { "before", "after" }) {
			Apart(s, [&] {
				if (std::string(when) == "after") LoadSpecialSpells();
				SetBoth(party[0], IE_HITPOINTS, 17);
				const ieDword time = game->GameTime;
				game->RestParty(RestChecks::NoCheck, -1, 1);
				s.Line("{} {}", when, game->GameTime - time);
			});
		}
	}
	LoadSpecialSpells();
	Section s(file, "rests and slots without an end (D846)", Section::ALL);
	for (const int bonus : { 2, 0, -5 }) {
		party[0]->BaseStats[IE_HITPOINTS] = 17;
		party[0]->Modified[IE_HITPOINTS] = 17 + bonus;
		s.Line("rest with {} {}", bonus, HowItEnds([&] { game->RestParty(RestChecks::NoCheck, -1, 1); }));
	}
	for (const auto& slots : std::vector<std::pair<int, int>> { { 2, 5 }, { 1, 1 }, { 3, 3 } }) {
		party[0]->InParty = slots.first;
		party[1]->InParty = slots.second;
		s.Line("slots {} {} {}", slots.first, slots.second, HowItEnds([&] { game->ConsolidateParty(); }));
	}
}

// intoxcon.2da of bg2 with the rate 10 for a constitution of 18 and 0 for 19. A member rests for 4 hours.
static void KnownRecovery(VectorFile& file)
{
	StartEngine("bg2", { { "intoxcon.2da", "2DA V1.0\n0\n RECOVERY_RATE INTOXICATION_CAP INTOXICATION_RATE\n18 10 100 10\n19 0 100 10\n" } });
	StartWorld(1);
	Actor* who = AddMember(DemoArea(), Point(600, 900));
	Section s(file, "a recovery rate of 0 (D847)", Section::ALL);
	for (const int con : { 18, 19 }) {
		SetBoth(who, IE_CON, con);
		SetBoth(who, IE_INTOXICATION, 90);
		s.Line("constitution {} {}", con, HowItEnds([&] { who->Rest(4); }));
	}
}

// spawngrp.2da of bg2 with a group that has a level only, or nothing at all. In the second case the constructor of Spawns counts below 0.
static void KnownEmptyGroup(VectorFile& file)
{
	Section s(file, "a group of creatures without anything", Section::ALL);
	for (const std::string level : { "3", "*" }) {
		Apart(s, [&] {
			StartEngine("bg2", { { "spawngrp.2da", "2DA V1.0\n*\n RDEMPTY RDWOLF\n0 " + level + " 2\n1 * RABBIT\n" } });
			StartWorld(1);
			Map* map = DemoArea();
			s.Line("level {} {}", level, HowItEnds([&] { map->SpawnCreature(Point(600, 600), ResRef("RDWOLF"), Size(), 0); }));
		});
	}
}

// ar0100 of the demo, the variables Next=1, P=700,900 and F=9, and a critter with the points 400,900:3 and 600,900:5. What becomes of the keys that name GLOBAL::<variable>: places and faces of those who came and the variables of the game.
static void KnownScopes(VectorFile& file)
{
	Map* map = GameWorld("demo", 1);
	Game* game = core->GetGame();
	SpawnFolder();
	const std::string points = "cre_file=rabbit\nspec_qty=99\ncreate_qty=1\nignore_can_see=1\nspawn_point=[400.900:3],[600.900:5]\n";
	const std::vector<std::pair<std::string, std::string>> cases = {
		{ "point_select_var", "point_select=i\ninc_spawn_point_index=1\npoint_select_var=GLOBAL::Next\n" },
		{ "spawn_point_global", "point_select=e\nspawn_point_global=GLOBAL::P\nspawn_facing_global=GLOBAL::F\n" },
		{ "save_selected_point", "save_selected_point=GLOBAL::Place\n" },
		{ "save_selected_facing", "save_selected_facing=GLOBAL::Facing\n" },
		{ "spec_var", "spec_var=GLOBAL::Next\nspec_var_inc=2\n" },
	};
	Section s(file, "scopes in a file of spawns (D39)", Section::ALL);
	for (size_t i = 0; i < cases.size(); ++i) {
		game->locals = ieVarsMap();
		SetVariable(game, "Next", 1, "GLOBAL");
		SetVariable(game, "P", 900 * 65536 + 700, "GLOBAL");
		SetVariable(game, "F", 9, "GLOBAL");
		const auto came = Critters(map, fmt::format("d{}", i), points + cases[i].second);
		s.Line("{}{} game {}", cases[i].first, PlacesOf(came), Variables(game->locals));
		for (Actor* who : came) map->RemoveActor(who);
	}
	Events();
}

// ---- all of them ----

// Adds to a file that is already written.
static void Appended(const char* name, const std::function<void(VectorFile&)>& write)
{
	const std::string before = ReadAll(outDir + "/" + name);
	VectorFile file(name);
	fwrite(before.data(), 1, before.size(), file.f);
	write(file);
	Joined(file);
}

static void StageFiveVectors()
{
	Appended("world.txt", [](VectorFile& file) {
		const std::vector<std::string> games = { "demo", "bg2", "pst", "iwd2" };
		for (size_t i = 0; i < games.size(); ++i) Guarded(file, "game journeys " + games[i], [&] { Journeys(file, games[i], 5910 + int(i)); });
		const std::vector<std::string> loud = { "bg1", "bg2", "pst" };
		for (size_t i = 0; i < loud.size(); ++i) Guarded(file, "game shouts " + loud[i], [&] { Shouts(file, loud[i], 5840 + int(i)); });
		for (const char* as : { "bg1", "bg2" }) Guarded(file, fmt::format("game songs {}", as), [&] { AreaSongs(file, as); });
		Guarded(file, "game critters pst", [&] { KindsOfCritters(file, "pst", 5972); });
		Guarded(file, "game critters iwd2", [&] { KindsOfCritters(file, "iwd2", 5973); });
		Guarded(file, "game critter places", [&] { PlacesOfCritters(file); });
		Guarded(file, "game groups with gaps", [&] { GroupsWithGaps(file); });
		for (const char* as : { "pst", "bg2" }) Guarded(file, fmt::format("game scopes {}", as), [&] { ScopesOfAreas(file, as); });
		Guarded(file, "game rests", [&] { InterruptedRests(file); });
		Guarded(file, "game party questions", [&] { PartyQuestions(file); });
		for (const char* as : { "bg2", "iwd2" }) Guarded(file, fmt::format("game kept characters {}", as), [&] { KeptCharacters(file, as); });
		Guarded(file, "game coming back", [&] { ComingBack(file); });
	});
	Appended("known_differences_world.txt", [](VectorFile& file) {
		Guarded(file, "known start area", [&] { KnownStartArea(file); });
		Guarded(file, "known endless", [&] { KnownEndless(file); });
		Guarded(file, "known recovery", [&] { KnownRecovery(file); });
		Guarded(file, "known empty group", [&] { KnownEmptyGroup(file); });
		Guarded(file, "known scopes", [&] { KnownScopes(file); });
	});
}

#endif
