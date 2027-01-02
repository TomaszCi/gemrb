// SPDX-FileCopyrightText: 2026 Contributors to the GemRB project <https://gemrb.org>
//
// SPDX-License-Identifier: GPL-2.0-or-later

// The vectors of gemrb.world, written to world.txt, world_ticks.txt and known_differences_world.txt.
//
// What all sections share:
// - Each runs in a process of its own. "Inputs n" is the generator that makes the input, "seed n" the one of the engine.
//   Every input is drawn in the order in which the comment of the section names it, with pick(low,high).
// - Objects are written as #n: their global id minus 10000, or minus the largest multiple of 16 before the first object of
//   the section. So the first object is #1, and n modulo 16 decides the ticks at which it runs scripts, as in a new world.
//   "game" and "map" stand for the game and the area, "-" for nobody.
// - "draws" is the number of raw 64-bit numbers that the engine took from its generator since the last one written.
// - The clock stands still, except where a section says that it advances. It begins at 3600000 ms.
// - Strings of the engine are "$n" for the string reference n, and "$H<n>" for the entry n of HCStrings.
// - After " | " are the events, in the order of the calls and separated by "; ":
//     say <color> <text>          a line for the message window, as rrggbbaa and text
//     markup <text>               the same, with the markup that DisplayMessage made
//     sound <name> <channel volume> [at x,y,z] [loop]    speech <name>    default <index>
//     song <type> <restart> <hard>    movie <name>    gui <module>.<function>(<parameters>)
//     flags <hex>                 the EF_* bits that were set

#ifndef WORLD_VECTORS_H
#define WORLD_VECTORS_H

#include "ActorMgr.h"
#include "Animation.h"
#include "AreaAnimation.h"
#include "Audio/AudioBackend.h"
#include "Calendar.h"
#include "CharAnimations.h"
#include "EffectQueue.h"
#include "FogRenderer.h"
#include "GUI/GameControl.h"
#include "GameScript/GameScript.h"
#include "GlobalTimer.h"
#include "Particles.h"
#include "PathFinderScheduler.h"
#include "ProjectileServer.h"
#include "ScriptEngine.h"
#include "ScriptedAnimation.h"
#include "VEFObject.h"
#include "damages.h"
#include "ie_feats.h"

#include "../../gemrb/tests/core/TestGameMap.h"
// Its tables are static, so the functions of this copy take the place of those in the library.
#include "../../gemrb/core/Scriptable/Actor.cpp"

#include <ctime>
#include <dlfcn.h>
#include <malloc.h>
#include <fcntl.h>
#include <csetjmp>
#include <set>
#include <sys/syscall.h>

// Private members: OPEN(name, member, type of the pointer), then object.*Get(name()).
template<typename TAG, typename TAG::type MEMBER>
struct Opened {
	friend typename TAG::type Get(TAG) { return MEMBER; }
};
#define OPEN(NAME, MEMBER, ...) \
	struct NAME { \
		using type = __VA_ARGS__; \
		friend type Get(NAME); \
	}; \
	template struct Opened<NAME, MEMBER>

// What Actor.cpp needs and the library does not export, as it is there.
OPEN(LengthOf, &PlaybackHandle::length, time_t PlaybackHandle::*);

namespace GemRB {

time_t PlaybackHandle::GetLengthMs() const
{
	return this->*Get(LengthOf());
}

bool InDebugMode(DebugMode) noexcept
{
	return false;
}

void ItemExtHeader::CopyITMExtHeader(const ITMExtHeader& src)
{
	AttackType = src.AttackType;
	UseIcon = src.UseIcon;
	Tooltip = src.Tooltip;
	Target = src.Target;
	TargetNumber = src.TargetNumber;
	Range = src.Range;
	Charges = src.Charges;
	ChargeDepletion = src.ChargeDepletion;
	ProjectileAnimation = src.ProjectileAnimation;
}

}

OPEN(GuiScript, &Interface::guiscript, PluginHolder<ScriptEngine> Interface::*);
OPEN(WorldMapOf, &Interface::worldmap, std::unique_ptr<WorldMapArray> Interface::*);
OPEN(ScriptsRun, &Interface::update_scripts, bool Interface::*);
OPEN(EventFlags, &Interface::EventFlag, int Interface::*);

// ---- the clock: 0 is the real one ----

static int64_t worldClock = 0;
static constexpr int FRAME_MS = 33;
static const pthread_t mainThread = pthread_self();

// Takes the place of the one of libc for the engine too, as steady_clock asks for it by name. The other threads keep the real one: with a clock that stands still, that of the ambient sounds would never sleep, and nearly always hold its lock.
extern "C" __attribute__((visibility("default"), used)) int clock_gettime(clockid_t id, struct timespec* time) noexcept
{
	if (!worldClock || !pthread_equal(pthread_self(), mainThread)) return int(syscall(SYS_clock_gettime, id, time));
	time->tv_sec = worldClock / 1000;
	time->tv_nsec = worldClock % 1000 * 1000000;
	return 0;
}

// A name, "-" if it is empty. A byte that is not a letter, digit or sign is \\ and two hexadecimal digits.
template<size_t LEN, int (*CMP)(const char*, const char*, size_t)>
static std::string Text(const FixedSizeString<LEN, CMP>& name)
{
	std::string text;
	for (const char* c = name.c_str(); *c; ++c) text += *c > 32 && *c < 127 ? std::string(1, *c) : fmt::format("\\{:02x}", uint8_t(*c));
	return text.empty() ? "-" : text;
}

// A text for people, with control characters as \\ and two hexadecimal digits.
static std::string Shown(const String& wide)
{
	std::string text;
	for (const char c : Utf8(wide)) text += uint8_t(c) >= 32 ? std::string(1, c) : fmt::format("\\{:02x}", uint8_t(c));
	return text;
}

static ScriptID idBase = 0;

static std::string Id(ScriptID id)
{
	if (!id) return "-";
	return fmt::format("#{}", int64_t(id) - int64_t(idBase));
}

// A number that may be the id of an object.
static std::string IdOrNumber(int64_t value)
{
	return value > idBase && value < int64_t(idBase) + 100000 ? Id(ScriptID(value)) : fmt::format("{}", value);
}

// ---- the events: functions of the engine that are called by name can be replaced by the program ----

static bool recording = false;
static std::vector<std::string> seenEvents;

template<typename... ARGS>
static void Seen(const char* format, ARGS&&... args)
{
	seenEvents.push_back(fmt::format(format, std::forward<ARGS>(args)...));
}

// The function of the engine that this program hides.
template<typename FN>
static FN Original(const char* name)
{
	void* function = dlsym(RTLD_NEXT, name);
	if (!function) Fail(__LINE__);
	return reinterpret_cast<FN>(function);
}

static std::string SoundLine(const char* kind, const std::string& name, const AudioPlaybackConfig& config)
{
	std::string line = fmt::format("{} {} {}", kind, name.empty() ? "-" : name, config.channelVolume);
	if (config.spatial) line += fmt::format(" at {},{},{}", config.position.x, config.position.y, config.position.z);
	return line + (config.loop ? " loop" : "");
}

// The last sound, for what SoundLine does not show.
static AudioPlaybackConfig lastSound;

namespace GemRB {

void DisplayMessage::DisplayMarkupString(String text) const
{
	if (recording) return Seen("markup {}", Utf8(text));
	Original<void (*)(const DisplayMessage*, String)>("_ZNK5GemRB14DisplayMessage19DisplayMarkupStringENSt7__cxx1112basic_stringIDsSt11char_traitsIDsESaIDsEEE")(this, std::move(text));
}

void DisplayMessage::DisplayString(String text, const Color& color, Scriptable* target) const
{
	if (recording) return Seen("say {:08x} {}", color.Packed(), Utf8(text));
	Original<void (*)(const DisplayMessage*, String, const Color&, Scriptable*)>("_ZNK5GemRB14DisplayMessage13DisplayStringENSt7__cxx1112basic_stringIDsSt11char_traitsIDsESaIDsEEERKNS_5ColorEPNS_10ScriptableE")(this, std::move(text), color, target);
}

Holder<PlaybackHandle> AudioPlayback::Play(StringView resource, const AudioPlaybackConfig& config)
{
	if (!recording) return Original<Holder<PlaybackHandle> (*)(AudioPlayback*, StringView, const AudioPlaybackConfig&)>("_ZN5GemRB13AudioPlayback4PlayENS_13StringViewImpIKcEERKNS_19AudioPlaybackConfigE")(this, resource, config);
	lastSound = config;
	if (!resource.empty()) seenEvents.push_back(SoundLine("sound", std::string(resource.c_str(), resource.length()), config));
	return {};
}

Holder<PlaybackHandle> AudioPlayback::PlayDefaultSound(size_t index, const AudioPlaybackConfig& config)
{
	if (!recording) return Original<Holder<PlaybackHandle> (*)(AudioPlayback*, size_t, const AudioPlaybackConfig&)>("_ZN5GemRB13AudioPlayback16PlayDefaultSoundEmRKNS_19AudioPlaybackConfigE")(this, index, config);
	seenEvents.push_back(SoundLine("default", fmt::format("{}", index), config));
	return {};
}

time_t AudioPlayback::PlaySpeech(StringView resource, const AudioPlaybackConfig& config, bool interrupt)
{
	if (!recording) return Original<time_t (*)(AudioPlayback*, StringView, const AudioPlaybackConfig&, bool)>("_ZN5GemRB13AudioPlayback10PlaySpeechENS_13StringViewImpIKcEERKNS_19AudioPlaybackConfigEb")(this, resource, config, interrupt);
	seenEvents.push_back(SoundLine("speech", std::string(resource.c_str(), resource.length()), config) + (interrupt ? " interrupt" : ""));
	return 0;
}

int Interface::PlayMovie(const ResRef& movie)
{
	if (!recording) return Original<int (*)(Interface*, const ResRef&)>("_ZN5GemRB9Interface9PlayMovieERKNS_15FixedSizeStringILm8EXadL_Z11strncasecmpEEEE")(this, movie);
	if (!IsStar(movie)) Seen("movie {}", movie);
	return 0;
}

// It draws a window, of which there is none.
void Interface::LoadProgress(int percent)
{
	if (!recording) Original<void (*)(Interface*, int)>("_ZN5GemRB9Interface12LoadProgressEi")(this, percent);
}

void Map::PlayAreaSong(AreaSong type, bool restart, bool hard) const
{
	if (!recording) return Original<void (*)(const Map*, AreaSong, bool, bool)>("_ZNK5GemRB3Map12PlayAreaSongENS_8AreaSongEbb")(this, type, restart, hard);
	Seen("song {} {} {}", int(type), int(restart), int(hard));
}

static void SetInventorySlotOfEngine(int slot)
{
	Original<void (*)(int)>("_ZN5GemRB9Inventory16SetInventorySlotEi")(slot);
}

// The engine keeps the first slot of the backpack that a process sets, and this process starts the demo before the game of a section.
// So the slots of the demo wait here until StartWorld needs them, and StartEngine drops them.
static bool slotsWait = false;
static std::vector<int> waitingSlots;

void Inventory::SetInventorySlot(int slot)
{
	if (slotsWait) return waitingSlots.push_back(slot);
	SetInventorySlotOfEngine(slot);
}

}

// error() of the engine ends the program. While this is set, it comes back here instead.
static jmp_buf* afterError = nullptr;

[[noreturn]] __attribute__((visibility("default"), used)) void ExitOfProgram(int status) __asm__("exit");
void ExitOfProgram(int status)
{
	if (afterError) longjmp(*afterError, 1);
	Original<void (*)(int)>("exit")(status);
	abort();
}

namespace GemRB {

// Nobody reads the log of a section, and writing it took half of the time.
void LogMsg(Logger::LogMessage&& msg)
{
	if (!recording) Original<void (*)(Logger::LogMessage&&)>("_ZN5GemRB6LogMsgEONS_6Logger10LogMessageE")(std::move(msg));
}

}

// ---- effects: they are listed as events and not applied, as opcodes come with WS-12 ----

// opcode(parameters), timing, duration, resource, source, slot, dice
static std::string EffectText(const Effect* fx)
{
	if (!fx) return "none";
	return fmt::format("{}({},{})t{}d{}r{}s{}i{}x{}d{}", fx->Opcode, int32_t(fx->Parameter1), int32_t(fx->Parameter2),
			   fx->TimingMode, fx->Duration, Text(fx->Resource), Text(fx->SourceRef), fx->InventorySlot, fx->DiceThrown, fx->DiceSides);
}

static std::string EffectsLine(const EffectQueue& queue)
{
	std::string text;
	auto iter = queue.GetFirstEffect();
	while (const Effect* fx = queue.GetNextEffect(iter)) text += (text.empty() ? "" : " ") + EffectText(fx);
	return text.empty() ? "-" : text;
}

static std::string ObjectId(const Scriptable* object)
{
	return object ? object->Type == ST_AREA ? "map" : IdOrNumber(object->GetGlobalID()) : "-";
}

struct WaitingDamage {
	Actor* target;
	int amount;
	int type;
};
// What effects 12 with a first parameter would do, for the sections that do it later.
static std::vector<WaitingDamage> waitingDamage;
// Gets the effects that are applied, for the sections that show more of them than the events do.
static std::function<void(const Actor*, const EffectQueue&)> appliedEffects;
// The same for the spells
static std::function<void(const ResRef&, Actor*, Actor*)> appliedSpell;
// RemoveEquippingEffects does its work, although the recording is on
static bool endsEquipping = false;
// AddAllEffects does the same
static bool appliesLists = false;
// ApplyEffect and ApplySpell do the same. Behind a spell comes appliedSpell, if there is one.
static bool appliesSpells = false;

namespace GemRB {

int EffectQueue::AddAllEffects(Actor* target, const Point& dest)
{
	if (!recording || appliesLists) return Original<int (*)(EffectQueue*, Actor*, const Point&)>("_ZN5GemRB11EffectQueue13AddAllEffectsEPNS_5ActorERKNS_5PointE")(this, target, dest);
	if (GetEffectsCount()) Seen("effects on {} {}", ObjectId(target), EffectsLine(*this));
	if (appliedEffects) appliedEffects(target, *this);
	auto iter = GetFirstEffect();
	while (const Effect* fx = GetNextEffect(iter)) {
		if (target && fx->Opcode == 12 && fx->Parameter1) waitingDamage.push_back({ target, int(fx->Parameter1), int(fx->Parameter2 >> 16) });
	}
	return FX_NOT_APPLIED;
}

bool EffectQueue::RemoveEquippingEffects(size_t slot)
{
	if (!recording || endsEquipping) return Original<bool (*)(EffectQueue*, size_t)>("_ZN5GemRB11EffectQueue22RemoveEquippingEffectsEm")(this, slot);
	Seen("effects off slot {}", slot);
	return false;
}

int Interface::ApplyEffect(std::unique_ptr<Effect> fx, Actor* target, Scriptable* caster) const
{
	if (!recording || appliesSpells) return Original<int (*)(const Interface*, std::unique_ptr<Effect>, Actor*, Scriptable*)>("_ZNK5GemRB9Interface11ApplyEffectESt10unique_ptrINS_6EffectESt14default_deleteIS2_EEPNS_5ActorEPNS_10ScriptableE")(this, std::move(fx), target, caster);
	Seen("effect on {} by {} {}", ObjectId(target), ObjectId(caster), EffectText(fx.get()));
	return FX_NOT_APPLIED;
}

void Interface::ApplySpell(const ResRef& spell, Actor* target, Scriptable* caster, int level) const
{
	if (!recording || appliesSpells) {
		Original<void (*)(const Interface*, const ResRef&, Actor*, Scriptable*, int)>("_ZNK5GemRB9Interface10ApplySpellERKNS_15FixedSizeStringILm8EXadL_Z11strncasecmpEEEEPNS_5ActorEPNS_10ScriptableEi")(this, spell, target, caster, level);
		if (!recording) return;
	} else {
		Seen("spell {} on {} by {} level {}", Text(spell), ObjectId(target), ObjectId(caster), level);
	}
	if (appliedSpell) appliedSpell(spell, target, Scriptable::As<Actor>(caster));
}

// ApplySpellPoint does its work, although the recording is on
static bool launchesAtPoint = false;

void Interface::ApplySpellPoint(const ResRef& spell, Map* area, const Point& pos, Scriptable* caster, int level) const
{
	if (!recording || launchesAtPoint) return Original<void (*)(const Interface*, const ResRef&, Map*, const Point&, Scriptable*, int)>("_ZNK5GemRB9Interface15ApplySpellPointERKNS_15FixedSizeStringILm8EXadL_Z11strncasecmpEEEEPNS_3MapERKNS_5PointEPNS_10ScriptableEi")(this, spell, area, pos, caster, level);
	Seen("spell {} at {} by {} level {}", Text(spell), ::Str(pos), ObjectId(caster), level);
}

}

// The GUI scripts, which are not there when the engine is a library.
struct WorldGui : ScriptEngine {
	bool answer = false;

	bool Init() override { return true; }
	bool LoadScript(const std::string&) override { return true; }
	bool ExecString(const std::string&, bool) override { return true; }
	Parameter RunFunction(const char* module, const char* function, const FunctionParameters& params, bool) override
	{
		std::string text;
		for (const auto& param : params) {
			if (!text.empty()) text += ",";
			if (param.Type() == typeid(const unsigned long)) {
				text += IdOrNumber(param.Value<unsigned long>());
			} else if (param.Type() == typeid(const long)) {
				text += IdOrNumber(param.Value<long>());
			} else {
				text += "?";
			}
		}
		Seen("gui {}.{}({})", module, function, text);
		return Parameter(answer);
	}
};
static std::shared_ptr<WorldGui> worldGui;

struct WorldStrings : StringMgr {
	void OpenAux() override {}
	void CloseAux() override {}
	bool Open(DataStream* stream) override
	{
		delete stream;
		return true;
	}
	String GetString(ieStrRef strref, STRING_FLAGS) override
	{
		const ieDword ref = ieDword(strref);
		if (strref == ieStrRef::INVALID) return u"";
		return Wide(ref >= 1000000 && ref < 1001000 ? fmt::format("$H{}", ref - 1000000) : fmt::format("${}", ref));
	}
	StringBlock GetStringBlock(ieStrRef strref, STRING_FLAGS flags) override { return StringBlock(GetString(strref, flags), ResRef()); }
	ieStrRef UpdateString(ieStrRef strref, const String&) override { return strref; }
	bool HasAltTLK() const override { return false; }
	ieStrRef GetNextStrRef() const override { return ieStrRef(2000000); }
};

// The events since the last call, after " | ". Equal ones that follow each other are one with " *<number>".
static std::string Events()
{
	std::string text;
	int& flags = core->*Get(EventFlags());
	if (flags) Seen("flags {:x}", flags);
	flags = 0;
	for (size_t i = 0, next = 0; i < seenEvents.size(); i = next) {
		for (next = i + 1; next < seenEvents.size() && seenEvents[next] == seenEvents[i];) ++next;
		std::string event = seenEvents[i];
		std::replace(event.begin(), event.end(), '\n', '/');
		text += (text.empty() ? " | " : "; ") + event;
		if (next - i > 1) text += fmt::format(" *{}", next - i);
	}
	seenEvents.clear();
	return text;
}

// ---- random numbers ----

static std::mt19937_64 countedFrom;

static void Seed(uint64_t seed)
{
	RNG::getInstance().engine.seed(seed);
	countedFrom = RNG::getInstance().engine;
}

static int Draws()
{
	int count = 0;
	while (countedFrom != RNG::getInstance().engine) {
		countedFrom();
		if (++count > 1000000) Fail(__LINE__);
	}
	return count;
}

// ---- objects ----

static std::string Id(const Scriptable* object)
{
	if (!object) return "-";
	if (object->Type == ST_GLOBAL) return "game";
	if (object->Type == ST_AREA) return "map";
	return Id(object->GetGlobalID());
}

template<typename T>
static std::string Ids(const std::vector<T*>& objects)
{
	std::string text;
	for (const auto& object : objects) text += (text.empty() ? "" : ",") + Id(object);
	return text.empty() ? "-" : text;
}

template<typename T>
static uint64_t HashOf(const T& values)
{
	uint64_t hash = FNV_START;
	for (const auto& value : values) hash = Fnv(hash, Number(uint32_t(value)));
	return hash;
}

// Numbers and hashes of them are of the little-endian 32-bit values.
static std::string Stats(const Actor* who)
{
	return fmt::format("{:016x} {:016x}", HashOf(who->BaseStats), HashOf(who->Modified));
}

// What differs between two sets of stats, "stat:value".
static std::string Changed(const Actor::stats_t& before, const Actor::stats_t& after)
{
	std::string text;
	for (size_t i = 0; i < before.size(); ++i) {
		if (before[i] != after[i]) text += fmt::format("{}{}:{}", text.empty() ? "" : ",", i, int32_t(after[i]));
	}
	return text.empty() ? "=" : text;
}

static std::string QueueOf(const Scriptable* object)
{
	std::string text;
	const auto current = object->GetCurrentAction();
	if (current) text = fmt::format("[{}]", current->actionID);
	for (const auto& action : object->GetActionQueue()) text += fmt::format("{}{}", text.empty() ? "" : ",", action->actionID);
	return text.empty() ? "-" : text;
}

OPEN(TriggersOf, &Scriptable::triggers, std::list<TriggerEntry> Scriptable::*);
OPEN(TimersOf, &Scriptable::scriptTimers, std::map<ieDword, ieDword> Scriptable::*);

// Triggers that name an object have its id in the first number.
static std::string Triggers(const Scriptable* object)
{
	std::string text;
	for (const auto& trigger : object->*Get(TriggersOf())) {
		text += fmt::format("{}{:x}({},{})", text.empty() ? "" : ",", trigger.triggerID, IdOrNumber(trigger.param1), trigger.param2);
	}
	return text.empty() ? "-" : text;
}

// Variables in the order of their names.
static std::string Variables(const ieVarsMap& vars)
{
	std::map<std::string, ieDword> sorted;
	for (const auto& var : vars) sorted[var.first.c_str()] = var.second;
	std::string text;
	for (const auto& var : sorted) text += fmt::format("{}{}={}", text.empty() ? "" : ",", var.first, var.second);
	return text.empty() ? "-" : text;
}

static std::string ItemLine(const CREItem* item)
{
	if (!item) return "-";
	return fmt::format("{}*{}/{}/{}:{:x}:{}:{}:{}", Text(item->ItemResRef), item->Usages[0], item->Usages[1], item->Usages[2],
			   item->Flags, item->Expired, item->Weight, item->MaxStackAmount);
}

static std::string InventoryLine(const Inventory& inventory)
{
	std::string text = fmt::format("equipped {}/{} weight {}", inventory.GetEquipped(), inventory.GetEquippedHeader(), inventory.GetWeight());
	for (int i = 0; i < inventory.GetSlotCount(); ++i) {
		const CREItem* item = inventory.GetSlotItem(i);
		if (item) text += fmt::format(" {}={}", i, ItemLine(item));
	}
	return text;
}


static std::string PathLine(const Path& path)
{
	std::string text;
	for (const auto& node : path.nodes) text += fmt::format("{}{},{}:{}{}", text.empty() ? "" : " ", node.point.x, node.point.y, int(node.orient), node.waypoint ? "w" : "");
	return text.empty() ? "-" : text;
}

// id, place, orientation, stance, state of movement
static std::string Where(const Actor* who)
{
	return fmt::format("{} {} {} {} {}", Id(who), Str(who->Pos), int(who->GetOrientation()), who->GetStance(), int(who->GetMovementState()));
}

OPEN(FadeStep, &GlobalTimer::DoFadeStep, void (GlobalTimer::*)(ieDword));

// ---- the world of a section ----

// The next object of the engine is #1.
static void FirstId()
{
	do {
		const Container next;
		idBase = next.GetGlobalID();
	} while (idBase % 16);
}

static void DropScripts(Scriptable* object)
{
	for (auto& script : object->Scripts) script = nullptr;
}

// Neither scripts nor effects, as WS-12 and WS-13 bring them.
static void Isolate(Map* map)
{
	DropScripts(map);
	for (const auto& door : map->TMap->GetDoors()) DropScripts(door.get());
	for (const auto& container : map->TMap->GetContainers()) DropScripts(container.get());
	for (const auto& region : map->TMap->GetInfoPoints()) DropScripts(region.get());
	for (Actor* who : map->GetAllActors()) {
		DropScripts(who);
		who->fxqueue = EffectQueue();
		who->fxqueue.SetOwner(who);
	}
}

// Turns the recording and the clock on. The game and the world map are those of the demo, without its area.
static Game* StartWorld(uint64_t seed)
{
	recording = true;
	worldClock = 3600000;
	slotsWait = false;
	for (const int slot : waitingSlots) SetInventorySlotOfEngine(slot);
	waitingSlots.clear();
	core->config.UseAsLibrary = false;
	// as the main loop does while the game is not paused, or animations stand still
	core->*Get(ScriptsRun()) = true;
	worldGui = std::make_shared<WorldGui>();
	core->*Get(GuiScript()) = worldGui;
	core->strings = std::make_shared<WorldStrings>();
	for (const HCStrings i : EnumIterator<HCStrings>()) DisplayMessage::SRefs.table[i] = ieStrRef(1000000 + int(i));
	TestGameLoop::Maps().clear();
	// Where a name has several pictures, C++ takes the plugin that its folder lists first. Here it is always BMP, MOS, PNG.
	auto& pictureTypes = const_cast<std::vector<ResourceDesc>&>(PluginMgr::Get()->GetResourceDesc(&ImageMgr::ID));
	std::sort(pictureTypes.begin(), pictureTypes.end(), [](const ResourceDesc& a, const ResourceDesc& b) { return std::string(a.GetExt()) < std::string(b.GetExt()); });
	Seed(seed);
	FirstId();
	LoadGame(ReadAll(RepoPath("demo/override/gem-demo.gam")));
	if (!gamedata->AddSource(pictures, "pictures", PLUGIN_RESOURCE_DIRECTORY)) Fail(__LINE__);
	const auto importer = MakePluginHolder<WorldMapMgr>(IE_WMP_CLASS_ID);
	if (!importer->Open(OpenRepoFile("demo/override/worldmap.wmp"), nullptr)) Fail(__LINE__);
	core->*Get(WorldMapOf()) = importer->GetWorldMapArray();
	// all messages
	core->GetDictionary().Set("Effect Text Level", FT_ANY);
	UpdateActorConfig();
	Events();
	return core->GetGame();
}

static Map* DemoArea(const char* name = "ar0100", bool isolate = true)
{
	Map* map = core->GetGame()->GetMap(ResRef(name), true);
	if (!map) Fail(__LINE__);
	if (isolate) Isolate(map);
	Events();
	return map;
}

OPEN(SlotsOf, &Inventory::Slots, std::vector<CREItem*> Inventory::*);

// The creatures of the demo have too few slots for IWD2 and PST. In their place comes formats/chr/<game>.chr without its items and effects, and with these stats
// of the one of the demo, class 5 with level 1 for IWD2, all others 0. Its settings of feats are Expertise 2, Power Attack 3, all others 0.
static Actor* CreatureOf(const std::string& game, const char* name)
{
	Actor* who = LoadActor(ReadAll(RepoPath(formats + "chr/" + game + ".chr")));
	const Actor* stats = gamedata->GetCreature(ResRef(name));
	who->fxqueue = EffectQueue();
	who->fxqueue.SetOwner(who);
	for (auto& slot : who->inventory.*Get(SlotsOf())) slot = nullptr;
	who->SetScriptName(ieVariable(name));
	// the fixture has random numbers there, with which every attack of IWD2 misses
	for (int i = 0; i < 8; ++i) who->PCStats->ExtraSettings[ModalFeat(i)] = i == int(ModalFeat::EXPERTISE) ? 2 : i == int(ModalFeat::POWERATTACK) ? 3 : 0;
	who->BaseStats.fill(0);
	for (int stat : { IE_HITPOINTS, IE_MAXHITPOINTS, IE_STR, IE_DEX, IE_CON, IE_INT, IE_WIS, IE_CHR, IE_MOVEMENTRATE, IE_MORALE, IE_MORALEBREAK, IE_EA, IE_SEX, IE_RACE, IE_TOHIT, IE_ARMORCLASS, IE_NUMBEROFATTACKS, IE_XP, IE_CLASS, IE_LEVEL }) {
		who->BaseStats[stat] = stats->BaseStats[stat];
	}
	if (game == "iwd2") {
		who->BaseStats[IE_CLASS] = 5;
		who->BaseStats[IE_LEVELFIGHTER] = 1;
		who->BaseStats[IE_CLASSLEVELSUM] = 1;
	}
	who->AC.ResetAll();
	who->AC.SetNatural(who->BaseStats[IE_ARMORCLASS]);
	who->ToHit.ResetAll();
	who->ToHit.SetBase(who->BaseStats[IE_TOHIT]);
	who->SetBase(IE_ANIMATION_ID, stats->BaseStats[IE_ANIMATION_ID]);
	who->Modified = who->BaseStats;
	return who;
}

// A creature in an area. "protagon" and "rabbit" are those of the demo.
static Actor* AddCreature(Map* map, const char* name, const Point& pos)
{
	const std::string& game = core->config.GameType;
	Actor* who = game == "iwd2" || game == "pst" ? CreatureOf(game, name) : gamedata->GetCreature(ResRef(name));
	if (!who) Fail(__LINE__);
	DropScripts(who);
	map->AddActor(who, true);
	who->SetPosition(pos, false);
	who->RefreshEffects();
	return who;
}

// only.py asks for single sections by a part of their name
static bool WorldRuns(const std::string& name)
{
	const char* only = getenv("WORLD_SECTIONS");
	return !only || name.find(only) != std::string::npos;
}

static std::string worldDir;

// The sections run at the same time, each in a process of its own that writes a file of its own. Joined puts them into the vectors in the order of the calls.
struct WorldRun {
	std::string name;
	std::string path;
	pid_t child;
	bool running;
};
static std::vector<WorldRun> worldRuns;
static int worldNumber = 0;
// with the other part of the program, which runs beside them, six engines
static constexpr size_t WORLDS_AT_ONCE = 5;

static void WaitForWorld()
{
	int status = 0;
	const pid_t child = waitpid(-1, &status, 0);
	for (auto& run : worldRuns) {
		if (!run.running || (run.child != child && child != -1)) continue;
		run.running = false;
		if (child == -1 || status != 0) {
			fprintf(stderr, "world: %s failed: %d\n", run.name.c_str(), status);
			failed = true;
		}
	}
}

static size_t WorldsRunning()
{
	return std::count_if(worldRuns.begin(), worldRuns.end(), [](const WorldRun& run) { return run.running; });
}

static void Joined(VectorFile& file)
{
	while (WorldsRunning()) WaitForWorld();
	for (const auto& run : worldRuns) {
		const std::string text = ReadAll(run.path);
		fwrite(text.data(), 1, text.size(), file.f);
	}
	worldRuns.clear();
}

template<typename FN>
static void World(VectorFile& file, const std::string& name, FN fn)
{
	if (!WorldRuns(name)) return;
	while (WorldsRunning() >= WORLDS_AT_ONCE) WaitForWorld();
	const std::string dir = fmt::format("{}/run{}", worldDir, ++worldNumber);
	if (!MakeDirectories(dir + "/cache")) Fail(__LINE__);
	const std::string path = dir + "/vectors.txt";
	fflush(nullptr);
	const pid_t child = fork();
	if (child == 0) {
		const int out = open(path.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0666);
		if (out < 0 || dup2(out, fileno(file.f)) < 0) _Exit(1);
		worldRuns.clear();
		core->config.CachePath = dir + "/cache";
		// a section that hangs fails (signal 14) instead of stopping all others
		alarm(100);
		// without this most of the time goes into giving memory back and asking for it again
		mallopt(M_TRIM_THRESHOLD, 512 << 20);
		mallopt(M_MMAP_THRESHOLD, 32 << 20);
		fn();
		fflush(nullptr);
		_Exit(0);
	}
	worldRuns.push_back({ name, path, child, true });
	if (child < 0) Fail(__LINE__);
}

// ---- the games ----

static std::vector<std::string> WorldFiles(const std::string& dir)
{
	std::vector<std::string> files;
	for (const char* end : { ".2da", ".ids", ".ini", ".cre", ".chr", ".itm", ".spl", ".pro", ".sto", ".are", ".wed", ".tis", ".mos", ".bam", ".bmp", ".png", ".wmp", ".gam", ".dlg", ".chu", "pvrz" }) {
		const auto more = FilesIn(dir, end);
		files.insert(files.end(), more.begin(), more.end());
	}
	return files;
}

// An engine with the rules of a game. Its files are the first of a name in this order: override/<game>, override/shared,
// unhardcoded/<game>, unhardcoded/shared (all in gemrb), gemrb/tests/resources/world, formats/tables of the tests for iwd2 only,
// the files of formats/{cre,chr,itm,spl,pro,sto} of the tests, demo/override. The two areas of the demo have no actors
// there, as creatures differ between the games. The palettes are pal16.png and palette.png of the demo. The files of the games themselves are not in the
// repository, so gemrb/tests/resources/world has invented tables in their place. The files given here, name to contents, come before all others.
static void StartEngine(const std::string& game, const std::map<std::string, std::string>& files = {})
{
	// Its destructor would wait for the thread of the ambient sounds, which a forked process does not have.
	LiveGameTest::Engine().release();
	Spellbook::ReleaseMemory();
	InfoPoint::Reset();
	slotsWait = false;
	waitingSlots.clear();
	// pst has no slot for the head and would keep that of the demo
	Inventory::SetHeadSlot(-1);
	if (Inventory::GetInventorySlot() != -1) Fail(__LINE__);
	const std::string dir = fmt::format("{}/{}{}", worldDir, game, getpid());
	if (!MakeDirectories(dir + "/override") || !MakeDirectories(dir + "/cache") || !MakeDirectories(dir + "/save")) Fail(__LINE__);
	std::set<std::string> known;
	const auto lower = [](std::string text) {
		for (char& c : text) c = char(::tolower(int(c)));
		return text;
	};
	for (const std::string& part : std::vector<std::string> { "gemrb/override/" + game, "gemrb/override/shared", "gemrb/unhardcoded/" + game, "gemrb/unhardcoded/shared" }) {
		if (!DirExists(RepoPath(part))) continue;
		for (const auto& name : WorldFiles(part)) known.insert(lower(name.substr(name.rfind('/') + 1)));
	}
	std::vector<std::string> parts = { "gemrb/tests/resources/world" };
	for (const char* part : { "cre", "chr", "itm", "spl", "pro", "sto" }) parts.push_back(formats + part);
	if (game == "iwd2") parts.insert(parts.begin() + 1, formats + "tables");
	parts.emplace_back("demo/override");
	for (const char* area : { "ar0100.are", "ar0110.are" }) {
		WriteAll(dir + "/override/" + area, Patched(ReadAll(RepoPath(std::string("demo/override/") + area)), 0x58, 0, 2));
		known.insert(area);
	}
	for (const auto& part : parts) {
		for (const auto& path : WorldFiles(part)) {
			const std::string name = lower(path.substr(path.rfind('/') + 1));
			if (known.insert(name).second && symlink(RepoPath(path).c_str(), (dir + "/override/" + name).c_str()) != 0) Fail(__LINE__);
		}
	}
	for (const char* name : { "chitin.key", "dialog.tlk" }) {
		if (symlink(RepoPath(std::string("demo/") + name).c_str(), (dir + "/" + name).c_str()) != 0) Fail(__LINE__);
	}
	if (symlink(RepoPath("gemrb/tests/resources/world/autonote.ini").c_str(), (dir + "/autonote.ini").c_str()) != 0) Fail(__LINE__);
	const std::map<std::string, std::string> palettes = { { "mpalette", "pal16" }, { "mpal256", "palette" }, { "pal32", "palette" } };
	if (symlink(RepoPath("demo/override/carot.bam").c_str(), (dir + "/override/flag1.bam").c_str()) != 0) Fail(__LINE__);
	for (const auto& palette : palettes) {
		if (symlink(RepoPath("demo/override/" + palette.second + ".png").c_str(), (dir + "/override/" + palette.first + ".png").c_str()) != 0) Fail(__LINE__);
	}
	const char* argv[] = { "tester", "-c", "../../tester.cfg" };
	auto config = LoadFromArgs(3, const_cast<char**>(argv));
	config.GameType = game;
	config.GamePath = dir;
	config.CachePath = dir + "/cache";
	config.SavePath = dir + "/save";
	if (!files.empty()) {
		if (!MakeDirectories(dir + "/files")) Fail(__LINE__);
		for (const auto& entry : files) WriteAll(dir + "/files/" + entry.first, entry.second);
		config.ModPath.push_back(dir + "/files");
	}
	LiveGameTest::Engine() = std::make_unique<Interface>(std::move(config));
	// The table of the animations is loaded once per process, so it is still that of the demo. This is its constructor, on the same place.
	const auto load = reinterpret_cast<void (*)(void*)>(dlsym(RTLD_DEFAULT, "_ZN5GemRB14CharAnimations17AvatarTableLoaderC1Ev"));
	void* avatars = dlsym(RTLD_DEFAULT, "_ZZN5GemRB14CharAnimations17AvatarTableLoader3GetEvE6loader");
	if (!load || !avatars) Fail(__LINE__);
	load(avatars);
	LoadGame(ReadAll(RepoPath("demo/override/gem-demo.gam")));
	core->StartGameControl();
	core->SetPause(PauseState::Off, PF_QUIET | PF_FORCED);
	PathFinderScheduler::Stop();
	PathFinderScheduler::Start(0, "immediate");
}

// The area ar0100 of the demo in the engine of a game, "demo" or one of StartEngine, isolated and all explored.
static Map* GameWorld(const std::string& game, uint64_t seed, const std::map<std::string, std::string>& files = {})
{
	if (game != "demo") StartEngine(game, files);
	StartWorld(seed);
	Map* map = DemoArea();
	map->FillExplored(true);
	map->VisibleBitmap.fill(0xff);
	return map;
}

// The next protagon for the party, at a place.
static Actor* AddMember(Map* map, const Point& pos)
{
	Actor* who = AddCreature(map, "protagon", pos);
	core->GetGame()->JoinParty(who, JP_JOIN);
	return who;
}

static std::shared_ptr<Gem_Polygon> Box(int x, int y, int w, int h)
{
	return std::make_shared<Gem_Polygon>(std::vector<Point> { Point(x, y), Point(x + w, y), Point(x + w, y + h), Point(x, y + h) });
}

// ---- lists of effects and rules (T565, T566) ----

static const char* const effectNames[] = { "", "SPWI101", "SPWI102" };

// A list draws: length 0..8, then for each effect opcode 1..3, power 0..3, parameter 1 -2..3, parameters 2, 3 and 4 0..2,
// timing 0..13 (13 is 0x1000), resistance 0..3, resource 0..2, source 0..2 (both of effectNames), projectile 0..2, slot -1..2.
static EffectQueue RandomEffects(Inputs& in)
{
	EffectQueue queue;
	for (int count = in.pick(0, 8); count > 0; --count) {
		auto fx = std::make_unique<Effect>();
		fx->Opcode = in.pick(1, 3);
		fx->Power = in.pick(0, 3);
		fx->Parameter1 = in.pick(-2, 3);
		fx->Parameter2 = in.pick(0, 2);
		fx->Parameter3 = in.pick(0, 2);
		fx->Parameter4 = in.pick(0, 2);
		const int timing = in.pick(0, 13);
		fx->TimingMode = timing == 13 ? FX_DURATION_ABSOLUTE : timing;
		fx->Resistance = in.pick(0, 3);
		fx->Resource = ResRef(effectNames[in.pick(0, 2)]);
		fx->SourceRef = ResRef(effectNames[in.pick(0, 2)]);
		fx->Projectile = in.pick(0, 2);
		fx->InventorySlot = in.pick(-1, 2);
		queue.AddEffect(std::move(fx));
	}
	return queue;
}

static int PlaceOf(const EffectQueue& queue, const Effect* wanted)
{
	int place = 0;
	auto iter = queue.GetFirstEffect();
	while (const Effect* fx = queue.GetNextEffect(iter)) {
		if (fx == wanted) return place;
		++place;
	}
	return -1;
}

OPEN(ImmuneToWeapon, &EffectQueue::WeaponImmunity, bool (EffectQueue::*)(ieDword, int, ieDword) const);

// Inputs 565, 2000 times: a list, opcode 1..3, parameter 1 -2..3, parameter 2 0..2, name 0..2, power 0..3, enchantment 0..3, kind of
// weapon 0..3. The line: number; places (-1 is none) by opcode, with parameter 2, with both parameters, with the resource, with
// this power or a higher one, by source, by opcode and source; sum for parameter 2; largest positive and negative parameter 1;
// remaining and total reduction (-1 0 without one); immunity to the weapon; whether an effect can be dispelled.
static void EffectQuestions(VectorFile& file)
{
	Section s(file, "effect questions");
	Inputs in { 565 };
	for (int n = 0; n < 2000; ++n) {
		const EffectQueue queue = RandomEffects(in);
		EffectRef ref { "", in.pick(1, 3) };
		const ieDword first = in.pick(-2, 3);
		const ieDword second = in.pick(0, 2);
		const ResRef name(effectNames[in.pick(0, 2)]);
		const ieDword power = in.pick(0, 3);
		const int enchantment = in.pick(0, 3);
		const ieDword kind = in.pick(0, 3);
		const auto place = [&](const Effect* fx) { return PlaceOf(queue, fx); };
		int total = 0;
		const int remaining = queue.SumDamageReduction(ref, enchantment, total);
		s.Line("{} {} {} {} {} {} {} {} {} {} {} {} {} {} {}", n, place(queue.HasEffect(ref)), place(queue.HasEffectWithParam(ref, second)),
		       place(queue.HasEffectWithParamPair(ref, first, second)), place(queue.HasEffectWithResource(ref, name)), place(queue.HasEffectWithPower(ref, power)),
		       place(queue.HasSource(name)), place(queue.HasEffectWithSource(ref, name)), queue.BonusForParam2(ref, second), queue.MaxParam1(ref, true),
		       queue.MaxParam1(ref, false), remaining, total, int((queue.*Get(ImmuneToWeapon()))(ref.opcode, enchantment, kind)), int(queue.HasAnyDispellableEffect()));
	}
}

// Inputs 5650, 500 times: a list, opcode, parameter 1, parameter 2 and name as above, slot -1..2, projectile 0..2, timing 0..15,
// amount 0..3. 11 lines, each for a fresh copy of the list: number, change, answer ("-" without one), and
// timing:parameter 1:parameter 3 of each effect. The changes: remove by opcode, resource, parameter 1, parameter 2, source, source
// with timing, slot, every slot, projectile; lower parameter 1, lower parameter 3.
static void EffectChanges(VectorFile& file)
{
	Section s(file, "effect changes");
	Inputs in { 5650 };
	for (int n = 0; n < 500; ++n) {
		const EffectQueue queue = RandomEffects(in);
		EffectRef ref { "", in.pick(1, 3) };
		const ieDword first = in.pick(-2, 3);
		const ieDword second = in.pick(0, 2);
		const ResRef name(effectNames[in.pick(0, 2)]);
		const int slot = in.pick(-1, 2);
		const ieDword projectile = in.pick(0, 2);
		const ieByte timing = in.pick(0, 15);
		const ieDword amount = in.pick(0, 3);
		for (int change = 0; change < 11; ++change) {
			EffectQueue copy = queue;
			int answer = -1;
			switch (change) {
				case 0: copy.RemoveAllEffects(ref); break;
				case 1: copy.RemoveAllEffectsWithResource(ref, name); break;
				case 2: copy.RemoveAllEffectsWithParam1(ref, first); break;
				case 3: copy.RemoveAllEffectsWithParam(ref, second); break;
				case 4: copy.RemoveAllEffects(name); break;
				case 5: copy.RemoveAllEffects(name, timing); break;
				case 6: answer = copy.RemoveEquippingEffects(slot); break;
				case 7: answer = copy.RemoveEquippingEffects(0xffffffff); break;
				case 8: copy.RemoveAllEffectsWithProjectile(projectile); break;
				case 9: answer = copy.DecreaseParam1OfEffect(ref, amount); break;
				default: answer = copy.DecreaseParam3OfEffect(ref, amount, second); break;
			}
			std::string text = answer < 0 ? "-" : fmt::format("{}", answer);
			const EffectQueue& rest = copy;
			auto iter = rest.GetFirstEffect();
			while (const Effect* fx = rest.GetNextEffect(iter)) text += fmt::format(" {}:{}:{}", fx->TimingMode, fx->Parameter1, fx->Parameter3);
			s.Line("{} {} {}", n, change, text);
		}
	}
}

OPEN(SlotTypesOf, &Interface::slotTypes, std::vector<SlotType> Interface::*);
OPEN(LoadIni, &Interface::LoadGemRBINI, void (Interface::*)());
OPEN(LoadTimes, &Interface::ReadGameTimeTable, bool (Interface::*)());
OPEN(ItemData, &Interface::itemtypedata, std::vector<std::vector<int>> Interface::*);

// Without inputs, with the folders of UseGame. A part whose tables C++ does not find has no section, as the engine stops there: that
// are all but the times for iwdee and pstee.
// xpcap.2da and the tables for attacks of IWD2 are not in the repository, nor are clastext.2da, kitlist.2da and itemtype.2da for some
// games. InitActorTables and InitItemTypes do not run without them, so they are added behind the folders with a heading and no rows.
// Nothing of them is printed.
// features: number, 0 or 1. time: seconds of a round and a turn, size of a round, rounds in a turn, size of a round of attacks,
//   seconds and size of an hour and a day, reset and default of a fade, start.
// slots: row, slot, kind, id, tooltip, effects, flags, picture. classes, for each row of clskills.2da: name, abilities, offset for
//   the undead, type of book, ability for casting, type of spells, penalty without proficiency.
// class masks: number of ISCLASS, mask of the classes. kits, in the order of the rows: class, row, id, abilities, name.
// races, in the order of the rows: id, favored class, name. skills: the rows of skillsta.2da, stats and abilities as numbers.
static void GameRules(VectorFile& file, const std::string& game)
{
	UseGame(game);
	const std::string empty = worldDir + "/empty_" + game;
	if (!MakeDirectories(empty)) Fail(__LINE__);
	for (const char* table : { "xpcap", "clastext", "kitlist", "itemtype", "baatfgt", "baatmag", "baatmku", "baatnfg" }) {
		WriteAll(empty + "/" + table + ".2da", "2DA V1.0\n0\n VALUE\n");
	}
	if (!gamedata->AddSource(empty, "empty tables", PLUGIN_RESOURCE_CACHEDDIRECTORY)) Fail(__LINE__);
	const auto has = [](const char* table) { return gamedata->Exists(ResRef(table), IE_2DA_CLASS_ID, true); };

	if (gamedata->Exists("gemrb", IE_INI_CLASS_ID, true)) {
		(core->*Get(LoadIni()))();
		Section s(file, game + " features");
		for (const GFFlags flag : EnumIterator<GFFlags>()) s.Line("{} {}", int(flag), int(core->HasFeature(flag)));
	}
	if ((core->*Get(LoadTimes()))()) {
		Section s(file, game + " time");
		const auto& t = core->Time;
		s.Line("{} {} {} {} {} {} {} {} {} {} {} {}", t.round_sec, t.turn_sec, t.round_size, t.rounds_per_turn, t.attack_round_size, t.hour_sec, t.hour_size,
		       t.day_sec, t.day_size, t.fade_reset, t.fade_default, t.startingTime);
	}
	if (has("slottype")) {
		auto& slots = core->*Get(SlotTypesOf());
		slots.clear();
		(core->*Get(ItemData())).clear();
		(core->*ItemTypes())();
		Section s(file, game + " slots");
		for (size_t i = 0; i < slots.size(); ++i) {
			const auto& slot = slots[i];
			s.Line("{} {} {} {} {} {} {} {}", i, slot.slot, slot.slotType, slot.slotID, slot.slotTip, slot.slotEffects, slot.slotFlags, Name(slot.slotResRef));
		}
	}
	if (!has("clskills")) return;
	for (auto& level : levelStats) level.clear();
	raceID2Name.clear();
	favoredMap.clear();
	skillstats.clear();
	InitActorTables();
	{
		Section s(file, game + " classes");
		for (int i = 0; i < classcount; ++i) {
			const auto& cls = class2kits[i];
			s.Line("{} {} {} {} {} {} {}", cls.className, Name(cls.clab), turnLevelOffset[i], bookTypes[i], castingStat[i], iwd2SPLTypes[i], noProfPenalty[i]);
		}
	}
	{
		Section s(file, game + " class masks");
		for (int i = 0; i < ISCLASSES; ++i) s.Line("{} {}", i, uint32_t(isclass[i]));
	}
	std::map<ieDword, std::string> kits;
	for (const auto& cls : class2kits) {
		for (size_t i = 0; i < cls.second.ids.size(); ++i) {
			kits[cls.second.indices[i]] = fmt::format("{} {} {} {} {}", cls.first, cls.second.indices[i], cls.second.ids[i], Name(cls.second.clabs[i]), cls.second.kitNames[i]);
		}
	}
	if (!kits.empty()) {
		Section s(file, game + " kits");
		for (const auto& kit : kits) s.Line("{}", kit.second);
	}
	if (!raceID2Name.empty()) {
		Section s(file, game + " races");
		const AutoTable rows = gamedata->LoadTable("racetext");
		for (TableMgr::index_t i = 0; i < rows->GetRowCount(); ++i) {
			for (const auto& race : raceID2Name) {
				if (race.second == rows->GetRowName(i)) s.Line("{} {} {}", int(race.first), favoredMap[race.first], race.second);
			}
		}
	}
	if (!skillstats.empty()) {
		Section s(file, game + " skills");
		for (const auto& skill : skillstats) {
			std::string text;
			for (int value : skill.second) text += fmt::format("{}{}", text.empty() ? "" : " ", value);
			s.Line("{}", text);
		}
	}
}

// ---- paths (T572) ----

// The questions of a map: paths, places, lines. Draws, for a map of the size w,h in tiles, places as pick(0,16w-1), pick(0,12h-1):
//   3 paths: from, to, size 1..8, minimum distance 0..5 times 20, flags 0..7
//   2 free tiles: tile pick(-1,w+1), pick(-1,h+1), radius 0..2 for both axes, size -1..8 (0 becomes -1)
//   1 free place in a direction: place, orientation 0..15, radius 1..4, distance 0..200
//   3 lines between two places: from, to, size 0..8
//   2 flights: from, threat, length 1..200, speed 0..20, size 1..8
//   1 walk at random: from, size 1..8, radius 1..10, speed 0..20
//   2 straight lines: from, to, speed 1..20, orientation 0..15, flags 0..2
//   1 end of a line: from, steps 0..200, orientation 0..15
// The lines, each with the number of the map first:
//   path <nodes as x,y:orientation, "w" for a waypoint>; tile <x,y>; directed <x,y>
//   line <sight 0|1> <walkable> <walkable with actors as walls> <flags seen> <flags until a wall> <flags around the start>
//   flight <0|1> <place>; walk <0|1> <place>:<orientation>; straight <number of nodes> <hash of the text of the nodes>
//   end <place>:<orientation>; draws <n>
static void PathQuestions(Section& s, Inputs& in, int number, const TileProps& props, const TraversabilityCache::Data_t& actors)
{
	const Size size = props.GetSize();
	const auto place = [&] {
		const int x = in.pick(0, size.w * 16 - 1);
		const int y = in.pick(0, size.h * 12 - 1);
		return Point(x, y);
	};
	for (int i = 0; i < 3; ++i) {
		const Point from = place();
		const Point to = place();
		ActorPathContext context;
		context.circleSize = in.pick(1, 8);
		const int distance = in.pick(0, 5) * 20;
		const int flags = in.pick(0, 7);
		s.Line("{} path {}", number, PathLine(PathFinder::FindPath(actors, props, from, to, context, distance, flags)));
	}
	for (int i = 0; i < 2; ++i) {
		const int x = in.pick(-1, size.w + 1);
		const int y = in.pick(-1, size.h + 1);
		const int radius = in.pick(0, 2);
		const int circle = in.pick(-1, 8);
		SearchmapPoint tile(x, y);
		PathFinder::AdjustPosition(props, tile, Size(radius, radius), circle ? circle : -1);
		s.Line("{} tile {},{}", number, tile.x, tile.y);
	}
	{
		Point goal = place();
		const int direction = in.pick(0, 15);
		const int radius = in.pick(1, 4);
		const int distance = in.pick(0, 200);
		PathFinder::AdjustPositionDirected(props, goal, orient_t(direction), radius, distance);
		s.Line("{} directed {}", number, Str(goal));
	}
	for (int i = 0; i < 3; ++i) {
		const Point from = place();
		const Point to = place();
		const int circle = in.pick(0, 8);
		s.Line("{} line {} {} {} {} {} {}", number, int(PathFinder::IsVisibleLOS(props, from, to)), int(PathFinder::IsWalkableTo(props, from, to, false, circle)),
		       int(PathFinder::IsWalkableTo(props, from, to, true, circle)), int(PathFinder::GetBlockedInLine(props, from, to, false, circle)),
		       int(PathFinder::GetBlockedInLine(props, from, to, true, circle)), int(PathFinder::GetBlockedInRadiusTile(props, SearchmapPoint(from), circle)));
	}
	for (int i = 0; i < 2; ++i) {
		const Point from = place();
		const Point threat = place();
		const int length = in.pick(1, 200);
		const int speed = in.pick(0, 20);
		const int circle = in.pick(1, 8);
		Point end;
		const bool found = PathFinder::CalculateRunAwayPoint(props, from, threat, length, speed, circle, end);
		s.Line("{} flight {} {}", number, int(found), Str(end));
	}
	{
		const Point from = place();
		const int circle = in.pick(1, 8);
		const int radius = in.pick(1, 10);
		const int speed = in.pick(0, 20);
		PathNode end;
		end.orient = S;
		const bool found = PathFinder::CalculateRandomWalkPoint(props, from, circle, radius, speed, end);
		s.Line("{} walk {} {}:{}", number, int(found), Str(end.point), int(end.orient));
	}
	for (int i = 0; i < 2; ++i) {
		const Point from = place();
		const Point to = place();
		const int speed = in.pick(1, 20);
		const int direction = in.pick(0, 15);
		const int flags = in.pick(0, 2);
		const Path path = PathFinder::CalculateLinePath(props, from, to, speed, orient_t(direction), flags);
		s.Line("{} straight {} {:016x}", number, path.Size(), Fnv(FNV_START, PathLine(path)));
	}
	const Point from = place();
	const int steps = in.pick(0, 200);
	const int direction = in.pick(0, 15);
	const PathNode end = PathFinder::CalculateLineEnd(props, from, steps, orient_t(direction));
	s.Line("{} end {}:{}", number, Str(end.point), int(end.orient));
	s.Line("{} draws {}", number, Draws());
}

// Inputs 572, seed 572. 400 maps: width 2..10 times 4, height 8..40, whether actors can be pushed 0..1, density 0..3, then for each
// tile, row by row, pick(0,99), pick(0,199), pick(0,599) or pick(0,1999) by the density: from 100 or below 74 floor, 86 wall, 89 blocked without hiding, 92 door, 94 opaque door, 96 travel, 98 a PC, else an NPC, both of
// the size pick(1,8). A drawn actor is in the search map and in the numbers of actors for each tile.
static void RandomMaps(VectorFile& file)
{
	Section s(file, "paths on random maps", 60);
	Inputs in { 572 };
	Seed(572);
	for (int n = 0; n < 400; ++n) {
		const int width = in.pick(2, 10) * 4;
		const int height = in.pick(8, 40);
		const bool bumpable = in.pick(0, 1);
		const int last = std::array<int, 4> { 99, 199, 599, 1999 }[in.pick(0, 3)];
		std::vector<std::string> rows(height, std::string(width, '.'));
		for (auto& row : rows) {
			for (char& tile : row) {
				const int kind = in.pick(0, last);
				tile = kind < 74 || kind > 99 ? '.' : kind < 86 ? '#' : kind < 89 ? 'X' : kind < 92 ? 'D' : kind < 94 ? 'O' : kind < 96 ? 'T' : char((kind < 98 ? '0' : 'a' - 1) + in.pick(1, 8));
			}
		}
		const test::TestSearchMap map(rows);
		const test::TestTraversability actors(map, bumpable);
		PathQuestions(s, in, n, map.Props(), actors.Data());
	}
}

// Inputs and seed 5720 for ar0100, 5721 for ar0110: 100 rounds of the same questions. The actors of the area stand where it puts them.
static void AreaPaths(VectorFile& file, const char* area, int seed)
{
	StartWorld(1);
	Map* map = DemoArea(area);
	Section s(file, fmt::format("paths in {}", area), 60);
	Inputs in { uint64_t(seed) };
	Seed(seed);
	map->UpdateTraversabilityCache();
	auto actors = map->GetTraversabilityCacheData();
	// It stays empty without actors, and the engine then never asks.
	const Size size = map->tileProps.GetSize();
	if (actors.empty()) actors.resize(size.w * size.h + 1);
	for (int n = 0; n < 100; ++n) PathQuestions(s, in, n, map->tileProps, actors);
}

// ---- areas (T576 to T581) ----

OPEN(WallsOf, &Map::wallGroups, std::vector<WallPolygonGroup> Map::*);
OPEN(AnimationsOf, &Map::animations, std::list<AreaAnimation> Map::*);
OPEN(ProjectilesOf, &Map::projectiles, std::list<std::unique_ptr<Projectile>> Map::*);
OPEN(TrackingOf, &Map::tracking, TrackingData Map::*);
OPEN(SparksOf, &Map::particles, std::list<Particles*> Map::*);
OPEN(NextAnimation, &Map::GetNextAreaAnimation, AreaAnimation* (Map::*)(aniIterator&, ieDword) const);
OPEN(MakeQueues, &Map::GenerateQueues, void (Map::*)());
OPEN(SortTheQueues, &Map::SortQueues, void (Map::*)());
OPEN(WallsAt, &Map::WallsIntersectingRegion, WallPolygonSet (Map::*)(Region, bool, const Point*) const);

// Scripts of an object: the names of all slots, "-" for none.
static std::string ScriptsOf(const Scriptable* object)
{
	std::string text;
	for (const auto& script : object->Scripts) text += (text.empty() ? "" : ",") + (script ? Text(script->GetName()) : std::string("-"));
	return text;
}

static std::string PointsOf(const std::vector<Point>& points)
{
	std::string text;
	for (const Point& p : points) text += (text.empty() ? "" : " ") + Str(p);
	return text.empty() ? "-" : text;
}

static std::string TilesOf(const std::vector<SearchmapPoint>& points)
{
	std::string text;
	for (const auto& p : points) text += fmt::format("{}{},{}", text.empty() ? "" : " ", p.x, p.y);
	return text.empty() ? "-" : text;
}

static std::string OutlineOf(const std::shared_ptr<Gem_Polygon>& outline)
{
	return outline ? fmt::format("[{}] {}", Str(outline->BBox), PointsOf(outline->vertices)) : "-";
}

static std::string TrapOf(const Highlightable& o)
{
	return fmt::format("trap {} {} {} {} at {} key {} cursor {}", o.Trapped, o.TrapDetected, o.TrapDetectionDiff, o.TrapRemovalDiff, Str(o.TrapLaunch), Text(o.KeyResRef), o.Cursor);
}

static uint64_t PropertyHash(const Map* map, TileProps::Property property)
{
	uint64_t hash = FNV_START;
	const Size size = map->tileProps.GetSize();
	for (int y = 0; y < size.h; ++y) {
		std::string row;
		for (int x = 0; x < size.w; ++x) row += char(map->tileProps.QueryTileProp(SearchmapPoint(x, y), property));
		hash = Fnv(hash, row);
	}
	return hash;
}

static uint64_t BitsHash(const Bitmap& bits)
{
	return Fnv(FNV_START, std::string(bits.begin(), bits.end()));
}

// Everything of an area that is loaded, one line for each object in the order of the area:
//   area: size, tiles of the search map, flags, type, weather (rain, snow, fog, lightning), master area, day, dreams, difficulty, WED
//   hashes: search map, material, height, light, explored, visible (rows of bytes, one for each tile)
//   songs; rest: strings, creatures, number, difficulty, duration, distances, maximum, enabled, chances; tracking; reverb: disabled, hash of the
//   26 floats and the last number of MapReverbProperties
//   actor, door, container, region, entrance, spawn, ambient, note, animation, wall (of each group once, in the order of the groups)
static void AreaLines(Section& s, Map* map)
{
	const Size size = map->GetSize();
	const Size tiles = map->tileProps.GetSize();
	s.Line("area {},{} {},{} flags {:x} type {:x} weather {} {} {} {} master {} day {} dreams {} {} difficulty {} {} wed {} scripts {}", size.w, size.h, tiles.w, tiles.h,
	       map->AreaFlags, uint32_t(map->AreaType), map->Rain, map->Snow, map->Fog, map->Lightning, int(map->MasterArea), int(map->DayNight), Text(map->Dream[0]),
	       Text(map->Dream[1]), map->AreaDifficulty, map->origAreaDiff, Text(map->WEDResRef), ScriptsOf(map));
	s.Line("hashes {:016x} {:016x} {:016x} {:016x} {:016x} {:016x}", PropertyHash(map, TileProps::Property::SEARCH_MAP), PropertyHash(map, TileProps::Property::MATERIAL),
	       PropertyHash(map, TileProps::Property::ELEVATION), PropertyHash(map, TileProps::Property::LIGHTING), BitsHash(map->ExploredBitmap), BitsHash(map->VisibleBitmap));
	std::string songs = "songs";
	for (ieDword song : map->SongList) songs += fmt::format(" {}", int32_t(song));
	s.Line("{}", songs);
	const auto& rest = map->RestHeader;
	std::string strings;
	for (int i = 0; i < MAX_RESCOUNT; ++i) strings += fmt::format(" {}:{}", int32_t(rest.Strref[i]), Text(rest.CreResRef[i]));
	s.Line("rest{} {} {} {} {} {} {} {} {} {}", strings, rest.CreatureNum, rest.Difficulty, rest.Duration, rest.RandomWalkDistance, rest.FollowDistance, rest.Maximum,
	       rest.Enabled, rest.DayChance, rest.NightChance);
	const auto& track = map->*Get(TrackingOf());
	s.Line("tracking {} {} {} {}", Text(track.areaName), int32_t(track.text), int(track.enabled), track.difficulty);
	const auto& reverb = map->GetReverbProperties();
	s.Line("reverb {} {:016x}", int(reverb.reverbDisabled), Fnv(FNV_START, std::string(reinterpret_cast<const char*>(&reverb.reverbData), sizeof(reverb.reverbData))));
	for (const Actor* who : map->GetAllActors()) {
		s.Line("actor {} {} home {} {} appearance {:x} party {} flags {:x} stats {} hp {} scripts {}", Text(who->GetScriptName()), Where(who), Str(who->HomeLocation), who->maxWalkDistance,
		       who->appearance, who->InParty, who->GetInternalFlag(), Stats(who), int32_t(who->BaseStats[IE_HITPOINTS]), ScriptsOf(who));
	}
	for (const auto& door : map->TMap->GetDoors()) {
		s.Line("door {} {} id {} flags {:x} open {} box {} {} at {} {} {} tiles {} index {} sounds {} {} {} {} lock {} secret {} strings {} {} hp {} ac {} link {} dialog {} {} scripts {}",
		       Id(door.get()), Text(door->GetScriptName()), Text(door->ID), door->Flags, int(door->IsOpen()), Str(door->OpenBBox), Str(door->ClosedBBox), Str(door->Pos),
		       Str(door->toOpen[0]), Str(door->toOpen[1]), door->tiles.size(), door->tiles.empty() ? "-" : fmt::format("{}", door->closedIndex), Text(door->OpenSound), Text(door->CloseSound), Text(door->LockSound), Text(door->UnLockSound),
		       door->LockDifficulty, door->DiscoveryDiff, int32_t(door->LockedStrRef), int32_t(door->NameStrRef), door->hp, door->ac, Text(door->LinkedInfo), Text(door->GetDialog()), TrapOf(*door), ScriptsOf(door.get()));
		s.Line("door open {} blocks {}", OutlineOf(door->OpenTriggerArea()), TilesOf(door->open_ib));
		s.Line("door closed {} blocks {}", OutlineOf(door->ClosedTriggerArea()), TilesOf(door->closed_ib));
	}
	for (const auto& box : map->TMap->GetContainers()) {
		s.Line("container {} {} type {} flags {:x} at {} {} lock {} string {} {} outline {} {} scripts {}", Id(box.get()), Text(box->GetScriptName()), box->containerType, box->Flags, Str(box->Pos),
		       Str(box->toOpen), box->LockDifficulty, int32_t(box->OpenFail), TrapOf(*box), OutlineOf(box->outline), InventoryLine(box->inventory), ScriptsOf(box.get()));
	}
	for (const auto& ip : map->TMap->GetInfoPoints()) {
		s.Line("region {} {} type {} flags {:x} at {} use {} talk {} to {} {} string {} dialog {} wav {} {} text {} outline {} scripts {}", Id(ip.get()), Text(ip->GetScriptName()), int(ip->Type), ip->Flags,
		       Str(ip->Pos), Str(ip->UsePoint), Str(ip->TalkPos), Text(ip->Destination), Text(ip->EntranceName), int32_t(ip->StrRef), Text(ip->GetDialog()), Text(ip->EnterWav), TrapOf(*ip),
		       Shown(ip->overHead.GetText()), OutlineOf(ip->outline), ScriptsOf(ip.get()));
	}
	for (int i = 0; i < map->GetEntranceCount(); ++i) {
		const Entrance* e = map->GetEntrance(i);
		s.Line("entrance {} {} {}", Text(e->Name), Str(e->Pos), e->Face);
	}
	for (unsigned int i = 0; i < map->GetSpawnCount(); ++i) {
		const Spawn* p = map->GetSpawn(i);
		std::string names;
		for (const auto& name : p->Creatures) names += " " + Text(name);
		s.Line("spawn {} {}{} {} {} {} {} {} {} {} {} {:x} {} {} {}", Text(p->Name), Str(p->Pos), names, p->Difficulty, p->Frequency, p->Method, p->sduration, p->rwdist, p->owdist, p->Maximum,
		       p->Enabled, p->appearance, p->DayChance, p->NightChance, p->NextSpawn);
	}
	for (const Ambient* a : map->GetAmbients()) {
		std::string names;
		for (const auto& name : a->sounds) names += " " + Text(name);
		s.Line("ambient {} {}{} {} {} {} {} {} {} {:x} {:x}", Text(a->name), Str(a->origin), names, a->radius, a->gain, a->gainVariance, a->interval, a->intervalVariance, a->pitchVariance, a->appearance, a->flags);
	}
	for (unsigned int i = 0; i < map->GetMapNoteCount(); ++i) {
		const MapNote& note = map->GetMapNote(i);
		s.Line("note {} {} {} {} {}", Str(note.Pos), note.color, int32_t(note.strref), int(note.readonly), Shown(note.text));
	}
	for (auto iter = map->GetFirstAnimation(); const AreaAnimation* a = map->GetNextAnimation(iter);) {
		s.Line("animation {} {} {} {} cycle {} frame {} appearance {:x} flags {:x} {:x} height {} {} transparency {} start {} {} {} palette {} parts {} frames {}", Text(a->Name), Str(a->Pos), Text(a->BAM),
		       Str(a->DrawingRegion()), a->sequence, a->frame, a->appearance, uint32_t(a->flags), uint32_t(a->originalFlags), a->height, a->GetHeight(), a->transparency, a->startFrameRange,
		       a->skipcycle, a->startchance, Text(a->PaletteRef), a->animation.size(), a->animation.empty() ? 0 : a->animation[0].GetFrameCount());
	}
	std::set<const WallPolygon*> seen;
	int group = 0;
	for (const auto& walls : map->*Get(WallsOf())) {
		for (const auto& wall : walls) {
			if (!seen.insert(wall.get()).second) continue;
			s.Line("wall {} flags {:x} base {} {} [{}] {}", group, wall->wallFlag, Str(wall->base0), Str(wall->base1), Str(wall->BBox), PointsOf(wall->vertices));
		}
		++group;
	}
}

// Without inputs, seed 576. The game time is 12 or 0 hours, then the engine loads the area as the player enters it. Scripts and effects are
// not removed here, but have not run.
static void LoadedArea(VectorFile& file, const char* area, bool day)
{
	Game* game = StartWorld(576);
	game->GameTime = day ? core->Time.hour_size * 12 : 0;
	Seed(576);
	Map* map = DemoArea(area, false);
	Section s(file, fmt::format("area {} {}", area, day ? "day" : "night"), 120);
	AreaLines(s, map);
	s.Line("draws {}", Draws());
}

// Without inputs, seed 577: gemrb/tests/resources/formats/are/<file>.are, loaded by the importer by day with the engine of a game
// (StartEngine). IWD2 and PST use the demo with their features (PlayAs) and gemrb/tests/resources/world behind it, as the engine needs more of their
// files to load these creatures. The name of the area is AR0100, which has lines in tracking.2da and autonote.ini of that folder.
static void FixtureArea(VectorFile& file, const std::string& name, const std::string& game)
{
	if (game == "iwd2" || game == "pst") {
		StartWorld(577);
		PlayAs(game);
		const std::string more = RepoPath("gemrb/tests/resources/world");
		core->config.GamePath = more;
		if (!gamedata->AddSource(more, "invented tables", PLUGIN_RESOURCE_CACHEDDIRECTORY)) Fail(__LINE__);
	} else {
		StartEngine(game);
		StartWorld(577);
	}
	const std::string bytes = WithoutTiles(ReadAll(RepoPath(formats + "are/" + name + ".are")));
	Seed(577);
	FirstId();
	const auto importer = GetImporter<MapMgr>(IE_ARE_CLASS_ID, Memory(bytes).release());
	Map* map = importer ? importer->GetMap("AR0100", true) : nullptr;
	if (!map) Fail(__LINE__);
	Section s(file, fmt::format("area file {} in {}", name, game), 60);
	AreaLines(s, map);
	s.Line("draws {}", Draws());
}

// The answer of the importer for ar0100 of the demo with its WED, one that is missing, and formats/wed/walls.wed without a search map.
static void BrokenAreas(VectorFile& file)
{
	StartWorld(577);
	const std::string bytes = ReadAll(RepoPath("demo/override/ar0100.are"));
	Section s(file, "areas that do not load", Section::ALL);
	for (const char* wed : { "ar0100", "missing", "walls" }) {
		std::string name = wed;
		name.resize(8, 0);
		const auto importer = GetImporter<MapMgr>(IE_ARE_CLASS_ID, Memory(std::string(bytes).replace(8, 8, name)).release());
		s.Line("{} {}", wed, importer && importer->GetMap("AR0100", true) ? "loaded" : "nothing");
	}
}

// Inputs and seed 578, in ar0100 with nothing explored. 60 steps, each pick(0,3):
//   0 explore from a tile: tile, range 0..40, sight 0..1; 1 the same as an explored tile only
//   2 a protagon at a place, visual range 0..30, state 0..2 (none, blind, sleeping), IE_EXPLORE pick(0,1), then the fog of all
//   3 open or close door pick(0, doors - 1) without a sound, then the fog of all
// The line: step, kind, answer, hashes of the explored and the visible tiles, ids of the actors at visible places, events.
static void Exploring(VectorFile& file)
{
	StartWorld(1);
	Map* map = DemoArea();
	map->FillExplored(false);
	map->VisibleBitmap.fill(0);
	const Size size = map->tileProps.GetSize();
	Section s(file, "exploring", 60);
	Inputs in { 578 };
	Seed(578);
	for (int n = 0; n < 60; ++n) {
		const int kind = in.pick(0, 3);
		bool answer = false;
		if (kind < 2) {
			const int x = in.pick(0, size.w - 1);
			const int y = in.pick(0, size.h - 1);
			const int range = in.pick(0, 40);
			const int sight = in.pick(0, 1);
			answer = kind ? map->ExploreTile(FogPoint(SearchmapPoint(x, y)), sight) : map->ExploreMapChunk(SearchmapPoint(x, y), range, sight, false);
		} else if (kind == 2) {
			const int x = in.pick(0, size.w * 16 - 1);
			const int y = in.pick(0, size.h * 12 - 1);
			Actor* who = AddCreature(map, "protagon", Point(x, y));
			who->Modified[IE_VISUALRANGE] = in.pick(0, 30);
			who->Modified[IE_STATE_ID] = std::array<int, 3> { 0, STATE_BLIND, STATE_SLEEP }[in.pick(0, 2)];
			who->Modified[IE_EXPLORE] = in.pick(0, 1);
			map->UpdateFog();
		} else {
			const auto& door = map->TMap->GetDoors()[in.pick(0, int(map->TMap->GetDoorCount()) - 1)];
			door->SetDoorOpen(!door->IsOpen(), 0, 0, false);
			map->UpdateFog();
		}
		std::vector<const Actor*> visible;
		for (const Actor* who : map->GetAllActors()) {
			if (map->IsVisible(who->Pos)) visible.push_back(who);
		}
		s.Line("{} {} {} {:016x} {:016x} {}{}", n, kind, int(answer), BitsHash(map->ExploredBitmap), BitsHash(map->VisibleBitmap), Ids(visible), Events());
	}
}

// The actors that the lookups find: 24 of them, drawn as place in the area (pick(0,width-1), pick(0,height-1), but pick(0,2) = 0 puts it at the
// place of the one before), name pick(0,3) of "A" to "D", creature pick(0,1) protagon or rabbit, allegiance pick(0,3) of 2, 30, 128, 255,
// state pick(0,5) of 0, 0, invisible, dead, sleeping, sanctuary (IE_SANCTUARY 1), in the party pick(0,3) = 0, schedule pick(0,2) of all, none, all.
static void Crowd(Inputs& in, Map* map, int count)
{
	const Size size = map->GetSize();
	Point last(300, 300);
	for (int i = 0; i < count; ++i) {
		const int x = in.pick(0, size.w - 1);
		const int y = in.pick(0, size.h - 1);
		if (in.pick(0, 2)) last = Point(x, y);
		const char name[] = { char('A' + in.pick(0, 3)), 0 };
		Actor* who = AddCreature(map, in.pick(0, 1) ? "rabbit" : "protagon", last);
		who->SetScriptName(ieVariable(name));
		who->SetBase(IE_EA, std::array<int, 4> { EA_PC, EA_CHARMED, EA_NEUTRAL, EA_ENEMY }[in.pick(0, 3)]);
		const int state = in.pick(0, 5);
		who->Modified[IE_EA] = who->BaseStats[IE_EA];
		who->Modified[IE_STATE_ID] = who->BaseStats[IE_STATE_ID] = std::array<int, 6> { 0, 0, int(STATE_INVISIBLE), int(STATE_DEAD), int(STATE_SLEEP), 0 }[state];
		who->Modified[IE_SANCTUARY] = state == 5;
		who->InParty = in.pick(0, 3) ? 0 : 1;
		who->appearance = in.pick(0, 2) == 1 ? 0 : 0xffffffff;
	}
}

// Inputs and seed 579 for ar0100, 5790 for ar0110: a crowd of 24 (drawn after the seed). 30 tiles around the tile 50,40 are explored without
// regard to walls, and of these 15 around 40,45 are visible. Then 300 rounds. A round draws place pick(-20,width+20), pick(-20,height+20)
// (in every second of three rounds the place of actor pick(0, actors - 1) instead, moved by pick(-20,20) twice, and in every third one that of thing
// pick(0, things - 1), counting doors, containers and regions, moved in the same way), flags pick(0,0x3ffff) & pick(0,0x3ffff) & ~GA_NO_LOS & ~15 plus
// kind pick(0,6) of 0, 1, 2, 3, 4, 5, 15, asking actor pick(0, actors - 1), radius pick(0,60), sizes pick(0,600) twice, name pick(0,3).
// The lines, with the number of the round:
//   actors: by place, in a radius, all in a radius with and without the asking actor and with sight, in a rectangle, by name and flags
//   things: object at the place, all in twice the radius, door, container, region (all, detected), by the same place as target, pile
//   place: edge, cursor, search map, height, light, light level, sound of the ground for the row SOUND, explored, visible, behind a wall, note
static void Lookups(VectorFile& file, const char* area, int seed)
{
	StartWorld(1);
	Map* map = DemoArea(area);
	Inputs in { uint64_t(seed) };
	Seed(seed);
	Crowd(in, map, 24);
	Draws();
	const Size size = map->GetSize();
	const auto& all = map->GetAllActors();
	std::vector<const Scriptable*> things;
	for (const auto& door : map->TMap->GetDoors()) things.push_back(door.get());
	for (const auto& box : map->TMap->GetContainers()) things.push_back(box.get());
	for (const auto& ip : map->TMap->GetInfoPoints()) things.push_back(ip.get());
	map->AddMapNote(Point(size.w / 2, size.h / 2), 3, ieStrRef(77));
	map->FillExplored(false);
	map->VisibleBitmap.fill(0);
	map->ExploreMapChunk(SearchmapPoint(50, 40), 30, 0, false);
	map->VisibleBitmap.fill(0);
	map->ExploreMapChunk(SearchmapPoint(40, 45), 15, 0, false);
	Section s(file, fmt::format("lookups in {}", area), 90);
	for (int n = 0; n < 300; ++n) {
		const int x = in.pick(-20, size.w + 20);
		const int y = in.pick(-20, size.h + 20);
		Point p(x, y);
		if (n % 3) {
			p = n % 3 == 1 ? all[in.pick(0, int(all.size()) - 1)]->Pos : things[in.pick(0, int(things.size()) - 1)]->Pos;
			p.x += in.pick(-20, 20);
			p.y += in.pick(-20, 20);
		}
		int flags = in.pick(0, 0x3ffff);
		flags &= in.pick(0, 0x3ffff) & ~(GA_NO_LOS | 15);
		flags |= std::array<int, 7> { GA_DEFAULT, GA_TALK, GA_ATTACK, GA_SPELL, GA_DEFEND, GA_PICK, GA_ACTION }[in.pick(0, 6)];
		const Actor* asking = all[in.pick(0, int(all.size()) - 1)];
		const int radius = in.pick(0, 60);
		const int w = in.pick(0, 600);
		const int h = in.pick(0, 600);
		const char name[] = { char('A' + in.pick(0, 3)), 0 };
		s.Line("{} actors {} {} {} {} {} {} {}", n, Id(map->GetActor(p, flags, asking)), Id(map->GetActorInRadius(p, flags, radius, asking)), Ids(map->GetAllActorsInRadius(p, flags, radius)),
		       Ids(map->GetAllActorsInRadius(p, flags, radius, asking)), Ids(map->GetAllActorsInRadius(p, flags | GA_NO_LOS, radius, asking)),
		       Ids(map->GetActorsInRect(Region(p, Size(w, h)), flags)), Id(map->GetActor(ieVariable(name), flags)));
		const TileMap* tiles = map->TMap;
		s.Line("{} things {} {} {} {} {} {} {} {}", n, Id(map->GetScriptable(p, flags, asking)), Ids(map->GetScriptablesInRect(p, radius * 2)), Id(tiles->GetDoor(p)), Id(tiles->GetContainer(p)),
		       Id(tiles->GetInfoPoint(p, false)), Id(tiles->GetInfoPoint(p, true)), Id(tiles->GetDoorByPosition(p)), Id(tiles->GetContainerByPosition(p)));
		const MapNote* note = map->MapNoteAtPoint(p, radius);
		s.Line("{} place {} {} {} {} {:08x} {} {} {} {} {} {}", n, int(map->WhichEdge(p)), map->GetCursor(p), int(map->GetBlocked(p)), map->GetHeight(p), map->GetLighting(p).Packed(), map->GetLightLevel(p),
		       Text(map->ResolveTerrainSound(ResRef("SOUND"), p)), int(map->IsExplored(p)), int(map->IsVisible(p)), int(map->BehindWall(p, Region(p.x - 10, p.y - 40, 20, 50))), note ? Str(note->Pos) : "-");
	}
	s.Line("draws {}", Draws());
	for (const char* name : { "A", "B", "C", "D", "none" }) {
		s.Line("name {} {} {}", name, Id(map->GetActorByScriptName(ieVariable(name))), Id(map->TMap->GetDoor(ieVariable(name))));
	}
	s.Line("resource {} {} {}", Id(map->GetActorByResource(ResRef("rabbit"))), Id(map->GetActorByResource(ResRef("protagon"))), Id(map->GetActorByResource(ResRef("none"))));
	for (const Actor* who : all) {
		if (!who->GetDialog().IsEmpty()) s.Line("dialog {} {}", who->GetDialog(), Id(map->GetScriptableByDialog(who->GetDialog())));
	}
	s.Line("counts {} {} enemies near {} seen {}", map->GetActorCount(true), map->GetActorCount(false), int(map->AnyEnemyNearPoint(Point(300, 300))), int(map->AnyPCSeesEnemy()));
	for (int id = -2; id < 60; ++id) {
		const ieDword global = ieDword(int64_t(idBase) + id);
		s.Line("id {} {} {} {} {}", id, Id(map->GetScriptableByGlobalID(global)), Id(map->GetActorByGlobalID(global)), Id(map->GetDoorByGlobalID(global)), Id(map->GetContainerByGlobalID(global)));
	}
}

// Inputs and seed 580. 60 animations with the BAM rabbG11, drawn as: place pick(0,900) twice, flags pick(0,0x1fff) without the bit of a palette, cycle
// pick(0,3), first frame pick(0,50), chance to start pick(0,2) of 0, 50, 100, height pick(-50,100), first frames pick(0,4), cycles to skip pick(0,2),
// schedule of 32 bits from pick(0,0xffff) twice, low half first. The game time starts at 0, and 48 steps add half an hour each and 330 ms to the clock.
// First a line for each animation, then for each step and shown animation: step, number, frame of each part, height, region.
static void AnimationsOverADay(VectorFile& file)
{
	Game* game = StartWorld(1);
	Map* map = DemoArea();
	auto& list = map->*Get(AnimationsOf());
	list.clear();
	map->FillExplored(true);
	map->VisibleBitmap.fill(0xff);
	Section s(file, "animations over a day", 80);
	Inputs in { 580 };
	Seed(580);
	for (int n = 0; n < 60; ++n) {
		AreaAnimation a;
		a.Name = ieVariable(fmt::format("{}", n));
		a.BAM = ResRef("rabbG11");
		a.Pos.x = in.pick(0, 900);
		a.Pos.y = in.pick(0, 900);
		a.flags = AreaAnimation::Flags(in.pick(0, 0x1fff)) & ~AreaAnimation::Flags::Palette;
		a.originalFlags = a.flags;
		a.sequence = in.pick(0, 3);
		a.frame = in.pick(0, 50);
		a.startchance = in.pick(0, 2) * 50;
		a.height = in.pick(-50, 100);
		a.startFrameRange = in.pick(0, 4);
		a.skipcycle = in.pick(0, 2);
		const uint32_t low = in.pick(0, 0xffff);
		const uint32_t high = in.pick(0, 0xffff);
		a.appearance = low | high << 16;
		map->AddAnimation(a);
	}
	for (auto iter = map->GetFirstAnimation(); const AreaAnimation* a = map->GetNextAnimation(iter);) {
		s.Line("animation {} {} {:x} {} parts {} frame {}", a->Name, Str(a->Pos), uint32_t(a->flags), a->GetHeight(), a->animation.size(), a->animation.empty() ? -1 : a->animation[0].GetCurrentFrameIndex());
	}
	s.Line("draws {}", Draws());
	for (int step = 0; step < 48; ++step) {
		auto iter = map->GetFirstAnimation();
		const AreaAnimation* master = nullptr;
		while (AreaAnimation* a = (map->*Get(NextAnimation()))(iter, game->GameTime)) {
			a->Update(master);
			if (!master && bool(a->flags & AreaAnimation::Flags::Sync)) master = a;
			std::string frames;
			for (const auto& part : a->animation) frames += fmt::format("{}{}", frames.empty() ? "" : ",", part.GetCurrentFrameIndex());
			s.Line("{} {} {} {} {}", step, a->Name, frames.empty() ? "-" : frames, a->GetHeight(), Str(a->DrawingRegion()));
		}
		game->GameTime += core->Time.hour_size / 2;
		worldClock += 330;
	}
	s.Line("draws {}", Draws());
}

// The order of Map::DrawMap, taken from the calls that it makes for each object. Nothing is drawn.
static std::vector<std::string>* drawn = nullptr;
static Map* drawnMap = nullptr;

static std::string WallNumbers(const Region& box, const Point& place)
{
	const auto walls = (drawnMap->*Get(WallsAt()))(box, false, &place);
	std::string text;
	for (const auto* side : { &walls.first, &walls.second }) {
		text += side == &walls.first ? " behind" : " before";
		if (side->empty()) text += " -";
		for (const auto& wall : *side) text += fmt::format(" {}", Str(wall->BBox.origin));
	}
	return text;
}

// While it is set, the parts of an actor go there and nothing is drawn.
static std::vector<std::string>* partsDrawn = nullptr;
// The same for points, lines and circles.
static std::vector<std::string>* sparksDrawn = nullptr;
// "file:number" of the pictures that AddPictures made
static std::map<const Sprite2D*, std::string> spriteNames;
// For WorldVectorsProjectiles.h: the parts of projectiles and animations go to `drawn` too, those of sparks to `sparksDrawn`, and every picture has a name.
static bool showsPictures = false;

static void DrawInto(std::vector<std::string>* place, const std::function<void()>& draw)
{
	partsDrawn = place;
	draw();
	partsDrawn = nullptr;
}

namespace GemRB {

BlitFlags Map::SetDrawingStencilForScriptable(const Scriptable* object, const Region&)
{
	drawn->push_back(fmt::format("{} {}{}", object->Type == ST_ACTOR ? "actor" : "pile", Id(object), WallNumbers(object->DrawingRegion(), object->Pos)));
	return BlitFlags::NONE;
}

BlitFlags Map::SetDrawingStencilForAreaAnimation(const AreaAnimation* a, const Region&)
{
	drawn->push_back(fmt::format("animation {}{}", Text(a->Name), WallNumbers(a->DrawingRegion(), Point(a->Pos.x, a->Pos.y + a->height))));
	return BlitFlags::NONE;
}

BlitFlags Map::SetDrawingStencilForScriptedAnimation(const ScriptedAnimation* a, const Region&, int)
{
	if (!a) {
		// C++ ends here, see D967
		drawn->push_back("scripted compound");
		return BlitFlags::NONE;
	}
	drawn->push_back(fmt::format("scripted {}{}", ::Str(a->Pos), WallNumbers(a->DrawingRegion(), Point(a->Pos.x + a->XOffset, a->Pos.y - a->ZOffset + a->YOffset))));
	return BlitFlags::NONE;
}

BlitFlags Map::SetDrawingStencilForProjectile(const Projectile* p, const Region&)
{
	drawn->push_back(fmt::format("projectile {}", ::Str(p->GetPos())));
	return BlitFlags::NONE;
}

void Map::RedrawScreenStencil(const Region&, const WallPolygonGroup&) {}
void Map::DrawHighlightables(const Region&) const {}
void Map::DrawOverheadText() const {}
void Game::DrawWeather(const Region&, bool) {}
void FogRenderer::DrawFog(const FogMapData&) {}
void TileMap::DrawOverlays(const Region&, bool, BlitFlags) {}
void GameControl::DrawTargetReticles() const {}
void AreaAnimation::Draw(const Region&, Color, BlitFlags) const {}
void Container::Draw(bool, const Region&, Color, BlitFlags) const {}
void Projectile::Draw(const Region& view, BlitFlags flags)
{
	if (showsPictures) DrawInto(drawn, [&] { Original<void (*)(Projectile*, const Region&, BlitFlags)>("_ZN5GemRB10Projectile4DrawERKNS_6RegionENS_9BlitFlagsE")(this, view, flags); });
}
void VEFObject::Draw(const Region& view, const Color& tint, int height, BlitFlags flags) const
{
	const auto draw = [&] { Original<void (*)(const VEFObject*, const Region&, const Color&, int, BlitFlags)>("_ZNK5GemRB9VEFObject4DrawERKNS_6RegionERKNS_5ColorEiNS_9BlitFlagsE")(this, view, tint, height, flags); };
	// one inside of another one is there already
	if (showsPictures && partsDrawn) {
		draw();
	} else if (showsPictures) {
		DrawInto(drawn, draw);
	}
}
void Particles::Draw(Point p)
{
	drawn->push_back(fmt::format("spark {}", GetHeight()));
	if (showsPictures) DrawInto(sparksDrawn, [&] { Original<void (*)(Particles*, Point)>("_ZN5GemRB9Particles4DrawENS_5PointE")(this, p); });
}

}

// Inputs and seed 581. 40 worlds, each a new ar0100 without its actors and animations, all visible: 8 heights pick(100,900), then 10 actors (rabbits or protagon
// pick(0,1), dead pick(0,4) = 0), 5 piles, 6 animations (flags pick(0,2) of 1, 1 | 256, 1 | 64, height pick(-5,5)), 4 projectiles without a file and 4 sparks (Sparkle of 1000 with the color 1
// and the kind pick(1,3)). Each has x pick(0,900) and one of the 8 heights plus pick(-1,1). The view is the whole area. The lines: world, then what is drawn, in this order, with
// the origins of the walls in front of the object ("behind") and behind it ("before").
static void DrawOrder(VectorFile& file)
{
	StartWorld(1);
	Manager();
	Map* map = DemoArea();
	drawnMap = map;
	map->FillExplored(true);
	map->VisibleBitmap.fill(0xff);
	Section s(file, "order of drawing", 100);
	Inputs in { 581 };
	Seed(581);
	FogRenderer fog(false);
	for (int n = 0; n < 40; ++n) {
		while (!map->GetAllActors().empty()) map->RemoveActor(map->GetAllActors().back());
		(map->*Get(AnimationsOf())).clear();
		(map->*Get(ProjectilesOf())).clear();
		(map->*Get(SparksOf())).clear();
		while (map->TMap->GetContainerCount()) {
			auto& boxes = const_cast<std::vector<Holder<Container>>&>(map->TMap->GetContainers());
			boxes.pop_back();
		}
		std::array<int, 8> heights;
		for (int& height : heights) height = in.pick(100, 900);
		const auto place = [&] {
			const int x = in.pick(0, 900);
			const int height = heights[in.pick(0, 7)];
			return Point(x, height + in.pick(-1, 1));
		};
		for (int i = 0; i < 10; ++i) {
			const Point p = place();
			Actor* who = AddCreature(map, in.pick(0, 1) ? "protagon" : "rabbit", p);
			if (!in.pick(0, 4)) {
				who->Modified[IE_STATE_ID] = who->BaseStats[IE_STATE_ID] = STATE_DEAD;
				who->SetInternalFlag(IF_REALLYDIED, BitOp::OR);
			}
		}
		for (int i = 0; i < 5; ++i) map->GetPile(place());
		for (int i = 0; i < 6; ++i) {
			AreaAnimation a;
			a.Name = ieVariable(fmt::format("{}", i));
			a.BAM = ResRef("carot");
			a.Pos = place();
			a.flags = AreaAnimation::Flags(std::array<int, 3> { 1, 257, 65 }[in.pick(0, 2)]);
			a.height = in.pick(-5, 5);
			a.appearance = 0xffffffff;
			map->AddAnimation(a);
		}
		for (int i = 0; i < 4; ++i) {
			const Point p = place();
			map->AddProjectile(core->GetProjectileServer()->CreateDefaultProjectile(0), p, p);
		}
		for (int i = 0; i < 4; ++i) {
			const Point p = place();
			map->Sparkle(1000, 1, in.pick(1, 3), p);
		}
		(map->*Get(MakeQueues()))();
		(map->*Get(SortTheQueues()))();
		std::vector<std::string> calls;
		drawn = &calls;
		map->DrawMap(Region(Point(), map->GetSize()), fog, 0);
		for (const auto& call : calls) s.Line("{} {}", n, call);
		s.Line("{} draws {}", n, Draws());
	}
}

// ---- queues, ticks, triggers (T582 to T584) ----

OPEN(WaitOf, &Scriptable::WaitCounter, tick_t Scriptable::*);

static Holder<Action> MakeOrder(int id, int number, const Point& place, bool override)
{
	Holder<Action> action = Action::MakeAction();
	action->actionID = id;
	action->int0Parameter = number;
	action->pointParameter = place;
	if (override) action->flags |= ACF_OVERRIDE;
	return action;
}

// Inputs and seed 582, a protagon at 600,900 and the container of ar0100 of the demo. 400 steps, each: object pick(0,3) (0 is the container), kind pick(0,9), then
//   0..3 an action behind the others, 4 in front: action pick(0,3) of 63 Wait, 83 SmallWait, 23 MoveToPoint, 63, number pick(0,3), place 600 + pick(-60,60),
//        900 + pick(-60,60), override pick(0,1)
//   5 ClearActions with flags pick(0,4), 6 Stop with them, 7 the running action can or cannot be interrupted, 8 IF_NOINT on or off,
//   9 a fade to a color for pick(1,10) ticks starts
// then pick(1,4) ticks: the game time and the time of the engine go on by one, ProcessActions for both objects, a step of the actor.
// The line for each step: step, object, kind, then for each object: queue (running action in brackets), state, ticks, wait, interruptible, internal flags,
// place, and the draws, events.
static void ActionQueues(VectorFile& file)
{
	Map* map = GameWorld("demo", 1);
	Game* game = core->GetGame();
	Actor* who = AddCreature(map, "protagon", Point(600, 900));
	Container* box = map->TMap->GetContainer(0);
	Section s(file, "queues of actions", 60);
	Inputs in { 582 };
	Seed(582);
	Events();
	for (int n = 0; n < 400; ++n) {
		const int which = in.pick(0, 3);
		Scriptable* object = which ? static_cast<Scriptable*>(who) : box;
		const int kind = in.pick(0, 9);
		if (kind < 5) {
			const int id = std::array<int, 4> { 63, 83, 23, 63 }[in.pick(0, 3)];
			const int number = in.pick(0, 3);
			const int x = in.pick(-60, 60);
			const int y = in.pick(-60, 60);
			const bool override = in.pick(0, 1);
			// A container cannot walk, and C++ stops there.
			const auto action = MakeOrder(which || id != 23 ? id : 63, number, Point(600 + x, 900 + y), override);
			if (kind == 4) {
				object->AddActionInFront(action);
			} else {
				object->AddAction(action);
			}
		} else if (kind == 5) {
			object->ClearActions(in.pick(0, 4));
		} else if (kind == 6) {
			object->Stop(in.pick(0, 4));
		} else if (kind == 7) {
			object->CurrentActionInterruptible = !object->CurrentActionInterruptible;
		} else if (kind == 8) {
			object->SetInternalFlag(IF_NOINT, BitOp::XOR);
		} else {
			core->timer.SetFadeToColor(in.pick(1, 10));
		}
		for (int ticks = in.pick(1, 4); ticks > 0; --ticks) {
			++game->GameTime;
			++game->Ticks;
			who->ProcessActions();
			box->ProcessActions();
			map->DoStepForActor(who, game->Ticks);
			(core->timer.*Get(FadeStep()))(1);
		}
		std::string text;
		for (const Scriptable* o : { static_cast<const Scriptable*>(who), static_cast<const Scriptable*>(box) }) {
			text += fmt::format(" {} {} {} {} {} {:x} {}", QueueOf(o), o->CurrentActionState, o->CurrentActionTicks, o->*Get(WaitOf()), int(o->CurrentActionInterruptible), o->GetInternalFlag(), Str(o->Pos));
		}
		s.Line("{} {} {}{} draws {}{}", n, Id(object), kind, text, Draws(), Events());
	}
}

// Without inputs, seed 583, once with the features of the demo and once with START_ACTIVE. 14 objects without scripts: the area, a door, a container, a region, and actors that
// are common, common with another id, an enemy, neutral in view, neutral out of view, neutral out of view with MC_IGNORE_INHIBIT_AI, charmed, dead (IF_REALLYDIED and
// IF_JUSTDIED), with a running action 63, forced (IF_FORCEUPDATE at tick 20). The view at 0,0 is printed first. Each of 64 ticks updates all of them, and gives the common actor a trigger at tick 30.
// A line for each object whose counters changed: tick, id, ticks, script ticks, idle ticks, countdown of the triggers, number of triggers, flags; then the draws of the tick.
static void ScriptTicks(VectorFile& file, bool startActive)
{
	Toggle(GFFlags::START_ACTIVE, startActive);
	Map* map = GameWorld("demo", 1);
	core->GetGameControl()->MoveViewportTo(Point(), false);
	std::vector<Actor*> actors;
	for (int i = 0; i < 10; ++i) {
		Actor* who = AddCreature(map, "protagon", Point(i == 4 || i == 5 ? 1300 : 200 + 30 * i, i == 4 || i == 5 ? 900 : 300));
		who->SetBase(IE_EA, i == 2 ? EA_ENEMY : i >= 3 && i <= 5 ? EA_NEUTRAL : EA_PC);
		who->Modified[IE_EA] = who->BaseStats[IE_EA];
		actors.push_back(who);
	}
	actors[5]->Modified[IE_MC_FLAGS] = actors[5]->BaseStats[IE_MC_FLAGS] = MC_IGNORE_INHIBIT_AI;
	actors[6]->Modified[IE_STATE_ID] = STATE_CHARMED;
	actors[7]->SetInternalFlag(IF_REALLYDIED | IF_JUSTDIED, BitOp::OR);
	Section s(file, fmt::format("ticks of scripts{}", startActive ? " with START_ACTIVE" : ""), 100);
	const Region view = core->GetGameControl()->Viewport();
	s.Line("view {}", Str(view));
	std::vector<Scriptable*> objects = { map, map->TMap->GetDoor(size_t(0)), map->TMap->GetContainer(size_t(0)), map->TMap->GetInfoPoint(size_t(0)) };
	for (Actor* who : actors) objects.push_back(who);
	for (Scriptable* o : objects) {
		s.Line("object {} type {} flags {:x} ticks {} triggers {}", Id(o), int(o->Type), o->GetInternalFlag(), o->Ticks, Triggers(o));
	}
	Seed(583);
	Events();
	for (int tick = 0; tick < 64; ++tick) {
		if (tick == 20) actors[9]->SetInternalFlag(IF_FORCEUPDATE, BitOp::OR);
		if (tick == 30) actors[0]->AddTrigger(TriggerEntry(0x2f, actors[1]->GetGlobalID(), 3));
		if (tick % 5 == 0) actors[8]->AddAction(MakeOrder(63, 1, Point(), false));
		for (Scriptable* o : objects) {
			const auto before = std::make_tuple(o->ScriptTicks, o->IdleTicks, o->TriggerCountdown);
			o->Update();
			if (before != std::make_tuple(o->ScriptTicks, o->IdleTicks, o->TriggerCountdown)) {
				s.Line("{} {} {} {} {} {} {} {:x}", tick, Id(o), o->Ticks, o->ScriptTicks, o->IdleTicks, o->TriggerCountdown, (o->*Get(TriggersOf())).size(), o->GetInternalFlag());
			}
		}
		++core->GetGame()->GameTime;
		s.Line("{} draws {}{}", tick, Draws(), Events());
	}
}

// Inputs 584. An actor at 600,900 with another one near and one far, and the area ar0100. 400 steps: kind pick(0,7), then
//   0, 1 a trigger: id pick(1,12), number pick(0,3) (3 is the id of the near actor), second number pick(0,2), flags pick(0,3)
//   2 clear the triggers, 3 send trigger 0x2f with the id of the actor to all, 4 start timer pick(0,3) for pick(0,5) seconds, 5, 6 the game time goes on by pick(0,40), 7 the internal
//   flags pick(0,0xffff) with the operation pick(0,4)
// The line: step, kind, triggers of the actor, how many the others and the area have, timers as id:end, then answers for id pick(1,12), number pick(0,3), flags pick(0,3) and timer pick(0,3):
// match by id, by id and number, number of the first one without the flags, timer active, timer expired; last trigger; flags.
static void TriggersAndTimers(VectorFile& file)
{
	Map* map = GameWorld("demo", 584);
	Actor* who = AddCreature(map, "protagon", Point(600, 900));
	Actor* near = AddCreature(map, "rabbit", Point(620, 910));
	Actor* far = AddCreature(map, "rabbit", Point(1500, 100));
	Section s(file, "triggers and timers", 60);
	Inputs in { 584 };
	Events();
	for (int n = 0; n < 400; ++n) {
		const int kind = in.pick(0, 7);
		if (kind < 2) {
			TriggerEntry entry(in.pick(1, 12));
			const int number = in.pick(0, 3);
			entry.param1 = number == 3 ? near->GetGlobalID() : number;
			entry.param2 = in.pick(0, 2);
			entry.flags = in.pick(0, 3);
			who->AddTrigger(entry);
		} else if (kind == 2) {
			who->ClearTriggers();
		} else if (kind == 3) {
			who->SendTriggerToAll(TriggerEntry(0x2f, who->GetGlobalID()));
		} else if (kind == 4) {
			const int id = in.pick(0, 3);
			who->StartTimer(id, in.pick(0, 5));
		} else if (kind < 7) {
			core->GetGame()->GameTime += in.pick(0, 40);
		} else {
			const int flags = in.pick(0, 0xffff);
			who->SetInternalFlag(flags, BitOp(in.pick(0, 4)));
		}
		std::string timers;
		for (const auto& timer : who->*Get(TimersOf())) timers += fmt::format("{}{}:{}", timers.empty() ? "" : ",", timer.first, timer.second);
		const int id = in.pick(1, 12);
		const int number = in.pick(0, 3);
		const int flags = in.pick(0, 3);
		const int timer = in.pick(0, 3);
		const TriggerEntry* match = who->GetMatchingTrigger(id, flags);
		const bool active = who->TimerActive(timer);
		s.Line("{} {} {} {} {} {} {} | {} {} {} {} {} {} {:x}", n, kind, Triggers(who), (near->*Get(TriggersOf())).size(), (far->*Get(TriggersOf())).size(), (map->*Get(TriggersOf())).size(),
		       timers.empty() ? "-" : timers, int(who->MatchTrigger(id)), int(who->MatchTrigger(id, number)), match ? IdOrNumber(match->param1) : "-", int(active), int(who->TimerExpired(timer)),
		       Id(who->objects.LastTrigger), who->GetInternalFlag());
	}
}

// ---- doors, containers, regions, texts (T587 to T589) ----

// What the tries with doors and containers need of an actor. The skills are drawn as pick(0,3) times 50 for locks and traps, the strength as pick(3,25).
static void SetSkills(Inputs& in, Actor* who)
{
	const int locks = in.pick(0, 3) * 50;
	const int traps = in.pick(0, 3) * 50;
	const int strength = in.pick(3, 25);
	const std::array<std::pair<int, int>, 4> stats { { { IE_LOCKPICKING, locks }, { IE_TRAPS, traps }, { IE_STR, strength }, { IE_LEVELTHIEF, 5 } } };
	for (const auto& stat : stats) who->BaseStats[stat.first] = who->Modified[stat.first] = stat.second;
}

// Traps, keys and locks: trapped pick(0,1), detected pick(0,1), difficulties pick(0,100) to find and to remove, key pick(0,1) RUBY, script pick(0,3) not 0 the
// script of the area, which does not run.
static void SetTrap(Inputs& in, Highlightable* object)
{
	object->Trapped = in.pick(0, 1);
	object->TrapDetected = in.pick(0, 1);
	object->TrapDetectionDiff = in.pick(0, 100);
	object->TrapRemovalDiff = in.pick(0, 100);
	object->KeyResRef = in.pick(0, 1) ? ResRef("RUBY") : ResRef();
	object->SetScript(in.pick(0, 3) ? ResRef("AR0100") : ResRef(), 0);
}

static std::string CursorsOf(const Highlightable* object)
{
	std::string text;
	for (int mode = 0; mode < 6; ++mode) {
		const TargetMode target = TargetMode(mode);
		int cursor = 0;
		if (const Door* door = dynamic_cast<const Door*>(object)) cursor = door->GetCursor(target, 7);
		if (const Container* box = dynamic_cast<const Container*>(object)) cursor = box->GetCursor(target, 7);
		if (const InfoPoint* ip = dynamic_cast<const InfoPoint*>(object)) cursor = ip->GetCursor(target);
		text += fmt::format("{}{}", mode ? "," : "", cursor);
	}
	return text;
}

// Inputs and seed 587 for the demo, 5870 for bg2, 5871 for pst, 5872 for iwd2. ar0100 of the demo in the engine of the game, where 4 doors are added at 400 + 200 * i, 900: without tiles, the open
// outline a box of 60 x 20, the closed one 20 x 60, the blocked tiles those that begin in the outline, both places to open 30 to the left and right of it. Drawn for each: flags pick(0,0x3fff), state of the lock pick(0,3) of 0, 40, 80, 100, secret
// pick(0,60), then the trap. A party of two protagons and one rabbit who is not in it, with skills, and a ruby for the second. Then 400 steps:
// door pick(0,3), actor pick(0,2), kind pick(0,11), then
//   0 to 2 open or close: open pick(0,1), sound pick(0,1), trigger pick(0,1); 3 lock or unlock: pick(0,1), sound pick(0,1); 4 pick the lock; 5 bash it; 6 unlock it; 7 detect the secret with skill pick(0,60);
//   8 detect the trap with pick(0,256); 9 disarm it; 10 the actor goes to a place on the door, moved by pick(-40,40) twice; 11 other skills, trap and lock again pick(0,1)
// The line: step, door, actor, kind, answer, flags, open, trap, place, box, hash of the search map, places of the actors, cursors for each mode of targets, visible, triggers (which are cleared), draws, events.
static void Doors(VectorFile& file, const std::string& game, int seed)
{
	Map* map = GameWorld(game, 1);
	Inputs in { uint64_t(seed) };
	std::vector<Door*> doors;
	for (int i = 0; i < 4; ++i) {
		const int x = 400 + 200 * i;
		const auto open = Box(x, 900, 60, 20);
		const auto closed = Box(x, 900, 20, 60);
		const int flags = in.pick(0, 0x3fff);
		const auto door = map->TMap->AddDoor(ResRef(fmt::format("DOOR{}", i)), ieVariable(fmt::format("door{}", i)), flags, 0, {}, DoorTrigger(open, {}, closed, {}));
		door->SetMap(map);
		for (int y = 900; y < 960; y += 12) {
			if (y < 920) {
				for (int tile = x; tile < x + 60; tile += 16) door->open_ib.emplace_back(Point(tile, y));
			}
			for (int tile = x; tile < x + 20; tile += 16) door->closed_ib.emplace_back(Point(tile, y));
		}
		door->toOpen[0] = Point(x - 30, 910);
		door->toOpen[1] = Point(x + 90, 910);
		door->LockDifficulty = std::array<int, 4> { 0, 40, 80, 100 }[in.pick(0, 3)];
		door->DiscoveryDiff = in.pick(0, 60);
		door->OpenSound = ResRef("OPEN");
		door->CloseSound = ResRef("CLOSE");
		door->LockSound = ResRef("LOCK");
		door->UnLockSound = ResRef("UNLOCK");
		door->Ticks = 1;
		SetTrap(in, door.get());
		door->UpdateDoor();
		doors.push_back(door.get());
	}
	std::vector<Actor*> actors = { AddMember(map, Point(450, 1000)), AddMember(map, Point(500, 1000)), AddCreature(map, "rabbit", Point(550, 1000)) };
	for (Actor* who : actors) SetSkills(in, who);
	auto* key = new CREItem();
	key->ItemResRef = ResRef("RUBY");
	core->ResolveRandomItem(key);
	actors[1]->inventory.AddItem(key);
	Section s(file, "doors in " + game, 60);
	Seed(seed);
	Events();
	for (int n = 0; n < 400; ++n) {
		Door* door = doors[in.pick(0, 3)];
		Actor* who = actors[in.pick(0, 2)];
		const int kind = in.pick(0, 11);
		int answer = 0;
		if (kind < 3) {
			const int open = in.pick(0, 1);
			const int sound = in.pick(0, 1);
			door->SetDoorOpen(open, sound, who->GetGlobalID(), in.pick(0, 1));
		} else if (kind == 3) {
			const int lock = in.pick(0, 1);
			door->SetDoorLocked(lock, in.pick(0, 1));
		} else if (kind == 4) {
			door->TryPickLock(who);
		} else if (kind == 5) {
			door->TryBashLock(who);
		} else if (kind == 6) {
			answer = door->TryUnlock(who);
		} else if (kind == 7) {
			door->TryDetectSecret(in.pick(0, 60), who->GetGlobalID());
		} else if (kind == 8) {
			door->DetectTrap(in.pick(0, 256), who->GetGlobalID());
		} else if (kind == 9) {
			door->TryDisarm(who);
		} else if (kind == 10) {
			const int x = in.pick(-40, 40);
			const int y = in.pick(-40, 40);
			who->SetPosition(Point(door->Pos.x + x, door->Pos.y + y), false);
		} else {
			SetSkills(in, who);
			SetTrap(in, door);
			if (in.pick(0, 1)) door->Flags ^= DOOR_LOCKED;
		}
		std::string places;
		for (const Actor* actor : actors) places += fmt::format("{}{}", places.empty() ? "" : ";", Str(actor->Pos));
		s.Line("{} {} {} {} {} {:x} {} {},{} {} [{}] {:016x} {} {} {} {} draws {}{}", n, Id(door), Id(who), kind, answer, door->Flags, door->IsOpen(), door->Trapped, door->TrapDetected, Str(door->Pos),
		       Str(door->outline->BBox), PropertyHash(map, TileProps::Property::SEARCH_MAP), places, CursorsOf(door), int(door->Visible()), Triggers(door), Draws(), Events());
		door->ClearTriggers();
	}
}

// Inputs and seed 588 for the demo, 5880 for bg2, 5881 for pst, 5882 for iwd2, actors and skills as for the doors. The container of ar0100 and a chest (type 2) at 600,900 with a lock pick(0,3) of 0, 40, 80, 100 and a trap,
// and piles where items fall. 300 steps: kind pick(0,9), actor pick(0,2), then
//   0 to 2 an item pick(0,2) of RUBY, FIST, RUBY with pick(1,3) charges falls at 600 + pick(0,40), 940 + pick(0,40); 3 one goes into the chest; 4, 5 container pick(0, containers - 1) loses item pick(0, items - 1), all or one of it pick(0,1);
//   6 pick the lock of the chest, 7 bash it, 8 its trap: detect with pick(0,256), then disarm; 9 what is empty goes, and with pick(0,3) = 0 all piles move to 700,1000
// The line: step, kind, answer, chest: flags, trap, cursors, triggers (cleared); then each pile as id, place, number of pictures on the ground, items; draws, events.
static void Chests(VectorFile& file, const std::string& game, int seed)
{
	Map* map = GameWorld(game, 1);
	Inputs in { uint64_t(seed) };
	Container* chest = map->AddContainer("chest", 2, Box(580, 880, 40, 40));
	chest->SetPos(Point(600, 900));
	chest->LockDifficulty = std::array<int, 4> { 0, 40, 80, 100 }[in.pick(0, 3)];
	chest->Flags = CONT_LOCKED;
	SetTrap(in, chest);
	std::vector<Actor*> actors = { AddMember(map, Point(450, 1000)), AddMember(map, Point(500, 1000)), AddCreature(map, "rabbit", Point(550, 1000)) };
	for (Actor* who : actors) SetSkills(in, who);
	const auto item = [&] {
		auto* made = new CREItem();
		made->ItemResRef = ResRef(in.pick(0, 2) == 1 ? "FIST" : "RUBY");
		made->Usages[0] = in.pick(1, 3);
		core->ResolveRandomItem(made);
		return made;
	};
	Section s(file, "containers in " + game, 60);
	Seed(seed);
	Events();
	for (int n = 0; n < 300; ++n) {
		const int kind = in.pick(0, 9);
		Actor* who = actors[in.pick(0, 2)];
		std::string answer = "-";
		if (kind < 3) {
			CREItem* made = item();
			const int x = in.pick(0, 40);
			const int y = in.pick(0, 40);
			map->AddItemToLocation(Point(600 + x, 940 + y), made);
		} else if (kind == 3) {
			answer = fmt::format("{}", chest->AddItem(item()));
		} else if (kind < 6) {
			Container* box = map->TMap->GetContainer(size_t(in.pick(0, int(map->TMap->GetContainerCount()) - 1)));
			if (box->inventory.GetSlotCount()) {
				const int slot = in.pick(0, box->inventory.GetSlotCount() - 1);
				CREItem* taken = box->RemoveItem(slot, in.pick(0, 1));
				answer = ItemLine(taken);
				delete taken;
			}
		} else if (kind == 6) {
			chest->TryPickLock(who);
		} else if (kind == 7) {
			chest->TryBashLock(who);
		} else if (kind == 8) {
			chest->DetectTrap(in.pick(0, 256), who->GetGlobalID());
			chest->TryDisarm(who);
			chest->Flags |= CONT_LOCKED;
			SetTrap(in, chest);
		} else {
			if (!in.pick(0, 3)) map->MoveVisibleGroundPiles(Point(700, 1000));
			answer = fmt::format("{}", map->ConsolidateContainers());
		}
		std::string piles;
		for (const auto& box : map->TMap->GetContainers()) {
			const auto icons = std::count_if(box->groundicons.begin(), box->groundicons.end(), [](const Holder<Sprite2D>& icon) { return bool(icon); });
			piles += fmt::format("; {} {} {}", Id(box.get()), Str(box->Pos), icons);
			for (int i = 0; i < box->inventory.GetSlotCount(); ++i) piles += " " + ItemLine(box->inventory.GetSlotItem(i));
		}
		s.Line("{} {} {} {} {:x} {},{} {} {}{} draws {}{}", n, kind, Id(who), answer, chest->Flags, chest->Trapped, chest->TrapDetected, CursorsOf(chest), Triggers(chest), piles, Draws(), Events());
		chest->ClearTriggers();
	}
}

// Inputs and seed 5883 for the demo, 5884 for bg2, 5885 for pst, 5886 for iwd2. 6 regions without scripts of their own, types pick(0,2) (trap, info, travel), boxes of 60 x 60 at 400 + 80 * i, 900, flags pick(0,0x3fff), place to use and
// to talk 100 below the middle, and a trap. The actors are those of the doors. 400 steps: region pick(0,5), actor pick(0,2), kind pick(0,7), then
//   0 to 4 the actor goes to the middle of the region (kind 4: to the place to use), moved by pick(-40,40) twice, and enters; 5 detect with pick(0,256); 6 disarm; 7 flags pick(0,0x3fff), trap, selected pick(0,1)
// The line: step, region, type, actor, kind, answer, flags, trap, what CheckTravel says, cursors, flag of the actor in a trap, last marked, triggers (cleared), draws, events.
static void Traps(VectorFile& file, const std::string& game, int seed)
{
	Map* map = GameWorld(game, 1);
	InfoPoint::Reset();
	Inputs in { uint64_t(seed) };
	std::vector<InfoPoint*> regions;
	for (int i = 0; i < 6; ++i) {
		const auto ip = map->TMap->AddInfoPoint(ieVariable(fmt::format("region{}", i)), in.pick(0, 2), Box(400 + 80 * i, 900, 60, 60));
		ip->SetMap(map);
		ip->SetPos(Point(430 + 80 * i, 930));
		ip->UsePoint = ip->TalkPos = ip->TrapLaunch = Point(430 + 80 * i, 1030);
		ip->Flags = in.pick(0, 0x3fff);
		SetTrap(in, ip.get());
		regions.push_back(ip.get());
	}
	std::vector<Actor*> actors = { AddMember(map, Point(450, 1000)), AddMember(map, Point(500, 1000)), AddCreature(map, "rabbit", Point(550, 1000)) };
	for (Actor* who : actors) SetSkills(in, who);
	Section s(file, "regions in " + game, 60);
	Seed(seed);
	Events();
	for (int n = 0; n < 400; ++n) {
		InfoPoint* ip = regions[in.pick(0, 5)];
		Actor* who = actors[in.pick(0, 2)];
		const int kind = in.pick(0, 7);
		int answer = 0;
		if (kind < 5) {
			Point to = kind == 4 ? ip->UsePoint : ip->Pos;
			to.x += in.pick(-40, 40);
			to.y += in.pick(-40, 40);
			who->SetPosition(to, false);
			who->SetInTrap(0);
			answer = ip->Entered(who);
		} else if (kind == 5) {
			ip->DetectTrap(in.pick(0, 256), who->GetGlobalID());
		} else if (kind == 6) {
			ip->TryDisarm(who);
		} else {
			ip->Flags = in.pick(0, 0x3fff);
			SetTrap(in, ip);
			who->Selected = in.pick(0, 1);
		}
		s.Line("{} {} {} {} {} {} {:x} {},{} {} {} {:x} {} {} draws {}{}", n, Id(ip), int(ip->Type), Id(who), kind, answer, ip->Flags, ip->Trapped, ip->TrapDetected, ip->CheckTravel(who), CursorsOf(ip),
		       who->GetInternalFlag() & IF_INTRAP, Id(who->objects.LastMarked), Triggers(ip), Draws(), Events());
		ip->ClearTriggers();
	}
}

OPEN(MessagesOf, &OverHeadText::messages, std::vector<OverHeadMsg> OverHeadText::*);

static bool printing = false;

namespace GemRB {

size_t Font::Print(const Region& box, const String& text, ieByte alignment, const PrintColors& colors, Point* point) const
{
	if (!printing) return Original<size_t (*)(const Font*, const Region&, const String&, ieByte, const PrintColors&, Point*)>("_ZNK5GemRB4Font5PrintERKNS_6RegionERKNSt7__cxx1112basic_stringIDsSt11char_traitsIDsESaIDsEEEhRKNS0_11PrintColorsEPNS_5PointE")(this, box, text, alignment, colors, point);
	Seen("print [{}] {:08x} {:02x} {}", ::Str(box), colors.fg.Packed(), alignment, Utf8(text));
	return 0;
}

}

// Inputs 589, with the features of the demo, with ONSCREEN_TEXT, and with it and RULES_3ED. The owner pick(0,2) is an actor at 600,900, the door of ar0100 or the area. 300 steps: kind pick(0,5), then
//   0, 1 set the text "text <step>", with pick(0,1) a second line, show pick(0,3) not 0, append pick(0,1), color pick(0,1) black or 10,20,30; 2 set no text; 3 show or hide the first text pick(0,1);
//   4 fix the first text at pick(0,900), pick(0,900); 5 nothing
// then the game time goes on by pick(0,40) ticks and the text of the owner is drawn. The line: step, owner, kind, shown, height, each text as start:place:scroll:color:text, events ("print": box, color, alignment and text for the font).
static void HeadTexts(VectorFile& file, const std::string& name, const std::vector<GFFlags>& flags)
{
	Map* map = GameWorld("demo", 1);
	Manager();
	for (GFFlags flag : flags) Toggle(flag, true);
	Actor* who = AddCreature(map, "protagon", Point(600, 900));
	const std::array<Scriptable*, 3> owners { { who, map->TMap->GetDoor(size_t(0)), map } };
	Section s(file, "texts over heads" + name, 60);
	Inputs in { 589 };
	Events();
	printing = true;
	for (int n = 0; n < 300; ++n) {
		Scriptable* owner = owners[in.pick(0, 2)];
		OverHeadText& head = owner->overHead;
		const int kind = in.pick(0, 5);
		if (kind < 2) {
			const std::string text = fmt::format("text {}{}", n, in.pick(0, 1) ? "\nmore" : "");
			const bool show = in.pick(0, 3);
			const bool append = in.pick(0, 1);
			head.SetText(Wide(text), show, append, in.pick(0, 1) ? Color(10, 20, 30, 255) : ColorBlack);
		} else if (kind == 2) {
			head.SetText(u"");
		} else if (kind == 3) {
			head.Display(in.pick(0, 1));
		} else if (kind == 4) {
			const int x = in.pick(0, 900);
			head.FixPos(Point(x, in.pick(0, 900)));
		}
		core->GetGame()->GameTime += in.pick(0, 40);
		head.Draw();
		std::string texts;
		for (const auto& message : head.*Get(MessagesOf())) {
			std::string text = Utf8(message.text);
			std::replace(text.begin(), text.end(), '\n', '/');
			texts += fmt::format(" {}:{}:{}:{:08x}:{}", message.timeStartDisplaying, Str(message.pos), Str(message.scrollOffset), message.color.Packed(), text);
		}
		s.Line("{} {} {} {} {}{}{}", n, Id(owner), kind, int(head.IsDisplaying()), head.GetHeightOffset(), texts, Events());
	}
	printing = false;
}

// ---- party, rest, weather (T591, T593) ----

static std::string PartyLine(const Game* game)
{
	std::string text;
	for (int i = 0; i < game->GetPartySize(false); ++i) {
		const Actor* who = game->GetPC(i, false);
		text += fmt::format("{}{}={}@{}:{}", text.empty() ? "" : ",", Id(who), int(who->InParty), Text(who->AreaName), Str(who->Pos));
	}
	text += " npcs ";
	for (int i = 0; i < game->GetNPCCount(); ++i) text += fmt::format("{}{}@{}", i ? "," : "", Id(game->GetNPC(i)), Text(game->GetNPC(i)->AreaName));
	return text;
}

// Inputs and seed 591, the area ar0100 of the demo without its scripts, and 8 protagons at 400 + 40 * i, 1000. 400 steps: kind pick(0,9), actor pick(0,7), then
//   0, 1 join with flags pick(0,15), 2 leave, if two are in the party, 3 the party ids pick(1,8) and pick(1,8) are swapped, 4, 5 select or deselect pick(0,1) with flags pick(0,3), 6 everyone is selected or not pick(0,1),
//   7 the party goes to ar0110 or ar0100 pick(0,1), place 500 + pick(0,200), 500 + pick(0,200), orientation pick(-1,15), 8 the size of the party becomes pick(1,8), 9 the one for the windows is party id pick(0,8)
// The line: step, kind, actor, answer, overflow, party as id=party id@area:place, npcs as id@area, selected, the one for the windows, number of areas, stats IE_EXPLORE and IE_EA of the actor, triggers of the game (cleared), draws, events.
static void Party(VectorFile& file)
{
	Map* map = GameWorld("demo", 1);
	Game* game = core->GetGame();
	DemoArea("ar0110");
	DemoArea();
	std::vector<Actor*> actors;
	for (int i = 0; i < 8; ++i) actors.push_back(AddCreature(map, "protagon", Point(400 + 40 * i, 1000)));
	game->ClearTriggers();
	Section s(file, "party", 60);
	Inputs in { 591 };
	Seed(591);
	Events();
	for (int n = 0; n < 400; ++n) {
		const int kind = in.pick(0, 9);
		Actor* who = actors[in.pick(0, 7)];
		int answer = 0;
		if (kind < 2) {
			answer = game->JoinParty(who, in.pick(0, 15));
		} else if (kind == 2) {
			// C++ reads the first member of an empty party
			if (game->GetPartySize(false) > 1) answer = game->LeaveParty(who);
		} else if (kind == 3) {
			const int first = in.pick(1, 8);
			const int second = in.pick(1, 8);
			// C++ looks for party id 1 without a check
			if (game->FindPC(1)) game->SwapPCs(first, second);
		} else if (kind < 6) {
			const bool select = in.pick(0, 1);
			answer = game->SelectActor(who, select, in.pick(0, 3));
		} else if (kind == 6) {
			answer = game->SelectActor(nullptr, in.pick(0, 1), SELECT_NORMAL);
		} else if (kind == 7) {
			const char* area = in.pick(0, 1) ? "ar0100" : "ar0110";
			const int x = in.pick(0, 200);
			const int y = in.pick(0, 200);
			game->MovePCs(ResRef(area), Point(500 + x, 500 + y), in.pick(-1, 15));
		} else if (kind == 8) {
			game->SetPartySize(in.pick(1, 8));
		} else {
			answer = game->SelectPCSingle(in.pick(0, 8));
		}
		s.Line("{} {} {} {} {} {} selected {} single {} areas {} stats {},{} {} draws {}{}", n, kind, Id(who), answer, int(game->PartyOverflow()), PartyLine(game), Ids(game->selected), game->GetSelectedPCSingle(), game->GetLoadedMapCount(),
		       int(who->GetBase(IE_EXPLORE)), int(who->GetBase(IE_EA)), Triggers(game), Draws(), Events());
		game->ClearTriggers();
	}
}

// Inputs and seed 593 for the demo, 5930 for bg1, 5931 for bg2, 5932 for how, 5933 for pst, in ar0100. A party of three protagons at 400 + 40 * i, 1000 with a constitution of 18 + i, and an enemy rabbit at 1500,100. 300 steps:
// kind pick(0,11), then
//   0 the time goes on by pick(0,20000) ticks, tiring pick(0,1); 1 by 300 * pick(0,24); 2, 3, 4 rest with checks pick(0,31), dream pick(-1,8), hit points pick(0,10); 5 what forbids a rest: checks pick(0,31)
//   6 wounds: member pick(0,2) has pick(1,8) hit points, fatigue pick(0,10), intoxication pick(0,100); 7 the enemy goes to 1500,100 or 500,1000 pick(0,1)
//   8 member pick(0,2) stops time or nobody does (3): pick(0,3); 9 weather pick(0,0x3f), only if there is none pick(0,1); 10 the combat counter becomes pick(0,3) * 50;
//   11 flags of the area pick(0,3) of 0, 1, 2, 3, type of the area pick(0,0xff), interrupts pick(0,1) with chance pick(0,100) by day and pick(0,100) by night of a RABBIT, at most pick(1,3), difficulty pick(0,2), and everyone healed of the state
// The line: step, kind, answer, time, day, weather, phase of the weather, combat counter, who stops time and for whom it stands still (members, enemy), each member as hit points/fatigue/intoxication/last rest/last check, number of actors in the area, triggers of members, draws, events.
static void Days(VectorFile& file, const std::string& as, int seed)
{
	Map* map = GameWorld(as, 1);
	Game* game = core->GetGame();
	std::vector<Actor*> party;
	for (int i = 0; i < 3; ++i) {
		party.push_back(AddMember(map, Point(400 + 40 * i, 1000)));
		party[i]->SetBase(IE_CON, 18 + i);
		party[i]->SetBase(IE_MAXHITPOINTS, 10);
	}
	Actor* enemy = AddCreature(map, "rabbit", Point(1500, 100));
	enemy->SetBase(IE_EA, EA_ENEMY);
	Section s(file, "days in " + as, 60);
	Inputs in { uint64_t(seed) };
	Seed(seed);
	Events();
	for (int n = 0; n < 300; ++n) {
		const int kind = in.pick(0, 11);
		int answer = 0;
		if (kind == 0) {
			const int ticks = in.pick(0, 20000);
			game->AdvanceTime(ticks, in.pick(0, 1));
		} else if (kind == 1) {
			game->AdvanceTime(300 * in.pick(0, 24));
		} else if (kind < 5) {
			const auto checks = RestChecks(in.pick(0, 31));
			const int dream = in.pick(-1, 8);
			answer = game->RestParty(checks, dream, in.pick(0, 10));
		} else if (kind == 5) {
			ieStrRef error = ieStrRef::INVALID;
			answer = game->CanPartyRest(RestChecks(in.pick(0, 31)), &error);
			if (!answer) Seen("refused {}", int(error));
		} else if (kind == 6) {
			Actor* who = party[in.pick(0, 2)];
			who->SetBase(IE_HITPOINTS, in.pick(1, 8));
			who->SetBase(IE_FATIGUE, in.pick(0, 10));
			who->SetBase(IE_INTOXICATION, in.pick(0, 100));
		} else if (kind == 7) {
			enemy->SetPosition(in.pick(0, 1) ? Point(500, 1000) : Point(1500, 100), false);
		} else if (kind == 8) {
			const int who = in.pick(0, 3);
			game->TimeStop(who < 3 ? party[who] : nullptr, game->GameTime + 100);
		} else if (kind == 9) {
			const int weather = in.pick(0, 0x3f);
			game->StartRainOrSnow(in.pick(0, 1), weather);
		} else if (kind == 10) {
			game->CombatCounter = in.pick(0, 3) * 50;
		} else {
			map->AreaFlags = in.pick(0, 3);
			map->AreaType = MapEnv(in.pick(0, 0xff));
			map->RestHeader.Enabled = in.pick(0, 1);
			map->RestHeader.CreatureNum = 1;
			map->RestHeader.CreResRef[0] = ResRef("RABBIT");
			map->RestHeader.DayChance = in.pick(0, 100);
			map->RestHeader.NightChance = in.pick(0, 100);
			map->RestHeader.Maximum = in.pick(1, 3);
			map->RestHeader.Difficulty = in.pick(0, 2);
		}
		std::string members;
		for (const Actor* who : party) {
			members += fmt::format(" {}/{}/{}/{}/{}", int(who->GetBase(IE_HITPOINTS)), int(who->GetBase(IE_FATIGUE)), int(who->GetBase(IE_INTOXICATION)), who->Timers.lastRested, who->Timers.lastFatigueCheck);
		}
		std::string triggers;
		for (Actor* who : party) {
			triggers += " " + Triggers(who);
			who->ClearTriggers();
		}
		s.Line("{} {} {} time {} {} weather {} {} combat {} stop {} {}{}{}{}{} actors {}{} draws {}{}", n, kind, answer, game->GameTime.load(), int(game->IsDay()), game->WeatherBits, game->weather->GetPhase(), game->CombatCounter, Id(game->GetTimestopOwner()),
		       int(game->TimeStoppedFor(party[0])), int(game->TimeStoppedFor(party[1])), int(game->TimeStoppedFor(party[2])), int(game->TimeStoppedFor(enemy)), members, map->GetAllActors().size(), triggers, Draws(), Events());
	}
}

// Without inputs: ticks of the counters of the game. The game of the demo with one member. An attack is reported at tick 5 (CombatCounter becomes 150, as after an attack), 200 ticks. A line for each change of
// "combat", with the tick and the events; then the ends of fades: for each length from 0 to 14 ticks, the tick at which a fade to a color and one from a color ends.
static void Counters(VectorFile& file)
{
	Map* map = GameWorld("demo", 1);
	Game* game = core->GetGame();
	AddMember(map, Point(600, 900));
	Section s(file, "counters of the game", Section::ALL);
	Events();
	for (int tick = 0; tick < 200; ++tick) {
		if (tick == 5) game->CombatCounter = 150;
		const bool combat = game->AnyPCInCombat();
		game->UpdateScripts();
		const std::string events = Events();
		if (combat != game->AnyPCInCombat() || !events.empty()) s.Line("tick {} combat {}{}", tick, game->CombatCounter, events);
	}
	for (int length = 0; length <= 14; ++length) {
		for (const bool to : { true, false }) {
			GlobalTimer timer;
			if (to) {
				timer.SetFadeToColor(length);
			} else {
				timer.SetFadeFromColor(length);
			}
			int tick = 0;
			while (timer.IsFading() && tick < 100) {
				(timer.*Get(FadeStep()))(1);
				++tick;
			}
			s.Line("fade {} of {} ends after {}", to ? "to" : "from", length, tick);
		}
	}
}

// ---- calendar (T594) ----

// The days 0 to twice the days of a year (at least 40) with the table months.2da of tests/resources/world, with the tables of the calendars of the games (365 days, months of one day among them) written here
// as lengths, and with a table without rows. The line: day, day of the calendar, tokens DAY, MONTH and MONTHNAME ("-" is cleared before each and not set again).
static void Calendars(VectorFile& file)
{
	StartEngine("bg2");
	StartWorld(1);
	const std::string dir = core->config.GamePath + "/months";
	if (!MakeDirectories(dir)) Fail(__LINE__);
	const std::vector<std::pair<std::string, std::string>> tables = {
		{ "of the tests", ReadAll(RepoPath("gemrb/tests/resources/world/months.2da")) },
		{ "of 365 days", "30 1 30 30 30 30 30 1 30 30 1 30 30 30 1 31" },
		{ "that begins with a day", "1 1 2 1" },
		{ "that is empty", "" }
	};
	for (const auto& table : tables) {
		std::string text = table.second;
		if (text.compare(0, 3, "2DA") != 0) {
			std::istringstream lengths(text);
			text = "2DA V1.0\n0\n DAYS NAME\n";
			int row = 0;
			for (std::string days; lengths >> days; ++row) text += fmt::format("M{} {} {}\n", row, days, 700 + row);
		}
		WriteAll(dir + "/months.2da", text);
		// GameData caches months by name even when its source changes.
		auto source = std::make_unique<GameData>();
		gamedata.swap(source);
		if (!gamedata->AddSource(dir, "months", PLUGIN_RESOURCE_DIRECTORY)) Fail(__LINE__);
		const Calendar calendar;
		gamedata.swap(source);
		Section s(file, "calendar " + table.first, 40);
		for (int day = 0; day < 800; ++day) {
			auto& tokens = core->GetTokenDictionary();
			for (const char* token : { "DAY", "MONTH", "MONTHNAME" }) tokens[ieVariable(token)] = u"-";
			calendar.GetMonthName(day);
			s.Line("{} {} {} {} {}", day, calendar.GetCalendarDay(day), Utf8(tokens[ieVariable("DAY")]), Utf8(tokens[ieVariable("MONTH")]), Utf8(tokens[ieVariable("MONTHNAME")]));
		}
	}
}

// ---- journal, reputation, gold, experience (T595) ----

// Inputs and seed 595 for the demo, 5950 for bg1, 5951 for bg2, 5952 for iwd, 5953 for pst, 5954 for iwd2. A party of three protagons, of whom the third is dead (STATE_DEAD). 300 steps: the time goes on by pick(0,1000), kind pick(0,8), then
//   0 to 2 an entry: text 100 + pick(0,9), section pick(0,4), group pick(0,3); 3 the text 100 + pick(0,9) is deleted, 4 the group pick(1,3), 5 the chapter goes on, 6 reputation pick(0,250) with minimum pick(0,2) * 10,
//   7 gold pick(-500,500), 8 experience pick(-100,3000), or 1 + pick(0,24) if the flags pick(0,7) have SX_CR
// The line: step, kind, answer, entries as text/section/group/chapter/time, reputation, gold, chapter, experience and reputation of each member, draws, events.
static void Journals(VectorFile& file, const std::string& as, int seed)
{
	Map* map = GameWorld(as, 1);
	Game* game = core->GetGame();
	std::vector<Actor*> party;
	for (int i = 0; i < 3; ++i) party.push_back(AddMember(map, Point(400 + 40 * i, 1000)));
	party[2]->SetBase(IE_STATE_ID, STATE_DEAD);
	party[2]->Modified[IE_STATE_ID] = STATE_DEAD;
	Section s(file, "journal in " + as, 60);
	Inputs in { uint64_t(seed) };
	Seed(seed);
	Events();
	for (int n = 0; n < 300; ++n) {
		game->GameTime += in.pick(0, 1000);
		const int kind = in.pick(0, 8);
		int answer = 0;
		if (kind < 3) {
			const int text = in.pick(0, 9);
			const auto section = JournalSection(in.pick(0, 4));
			answer = game->AddJournalEntry(ieStrRef(100 + text), section, in.pick(0, 3));
		} else if (kind == 3) {
			game->DeleteJournalEntry(ieStrRef(100 + in.pick(0, 9)));
		} else if (kind == 4) {
			game->DeleteJournalGroup(in.pick(1, 3));
		} else if (kind == 5) {
			game->IncrementChapter();
		} else if (kind == 6) {
			const int reputation = in.pick(0, 250);
			game->SetReputation(reputation, in.pick(0, 2) * 10);
		} else if (kind == 7) {
			game->AddGold(in.pick(-500, 500));
		} else {
			const int flags = in.pick(0, 7);
			game->ShareXP(flags & SX_CR ? 1 + in.pick(0, 24) : in.pick(-100, 3000), flags);
		}
		std::string entries;
		for (unsigned int i = 0; i < game->GetJournalCount(); ++i) {
			const GAMJournalEntry* entry = game->GetJournalEntry(i);
			entries += fmt::format("{}{}/{}/{}/{}/{}", i ? "," : "", int(entry->Text), entry->Section, entry->Group, entry->Chapter, entry->GameTime);
		}
		std::string members;
		for (const Actor* who : party) members += fmt::format(" {}/{}", int(who->GetBase(IE_XP)), int(who->GetBase(IE_REPUTATION)));
		s.Line("{} {} {} {} reputation {} gold {} chapter {}{} draws {}{}", n, kind, answer, entries.empty() ? "-" : entries, game->Reputation, game->PartyGold, game->GetGlobal("CHAPTER", 0), members, Draws(), Events());
	}
}

// ---- world map (T596) ----

OPEN(FromOf, &WorldMap::GotHereFrom, std::vector<int> WorldMap::*);

OPEN(OwnerOf, &WorldMap::WhoseLinkAmI, size_t (WorldMap::*)(int) const);

// GetEncounterLink walks back from link to link and never ends, if the first area with a link is not the one it was taken from.
static bool EndlessWay(const WorldMap& map, size_t area)
{
	const auto& from = map.*Get(FromOf());
	for (int steps = 0; from[area] != -1; ++steps) {
		if (steps > map.GetEntryCount()) return true;
		area = (map.*Get(OwnerOf()))(from[area]);
	}
	return false;
}

static std::string EntryName(int index)
{
	return fmt::format("A{}", index);
}

// All questions to a world map: for each area (the first 12) in each direction the distances, the links by which each area is reached and the status of all areas, then from there to pick(0, areas - 1) the encounter link: draws of
// Inputs for the target. Distances and links that are not there are -1. A way that C++ never ends is "endless" (D833). An unknown area gives the answer -1.
static void WorldMapLines(Section& s, WorldMap& map, Inputs& in)
{
	const int count = map.GetEntryCount();
	s.Line("areas {} links {}", count, map.GetLinkCount());
	const auto status = [&] {
		std::string text;
		for (int i = 0; i < count; ++i) text += fmt::format("{}{:x}", i ? "," : "", map.GetEntry(i)->GetAreaStatus());
		return text;
	};
	for (int from = 0; from < std::min(count, 12); ++from) {
		for (const int direction : { 0xff, 0, 1, 2, 3 }) {
			const ResRef name = map.GetEntry(from)->AreaName;
			const int answer = map.CalculateDistances(name, WMPDirection(direction));
			std::string distances;
			if (direction != 0xff) {
				for (int to = 0; to < count; ++to) distances += fmt::format("{}{}:{}", to ? "," : "", map.GetDistance(map.GetEntry(to)->AreaName), (map.*Get(FromOf()))[to]);
			}
			s.Line("from {} {} answer {} {} status {}", Text(name), direction, answer, distances.empty() ? "-" : distances, status());
			if (direction == 0xff) continue;
			const int to = in.pick(0, count - 1);
			if (EndlessWay(map, to)) {
				s.Line("to {} endless", to);
				continue;
			}
			bool encounter = false;
			const WMPAreaLink* link = map.GetEncounterLink(map.GetEntry(to)->AreaName, encounter);
			const WMPAreaLink* direct = map.GetLink(name, map.GetEntry(to)->AreaName);
			int first = -1;
			int found = -1;
			for (int i = 0; i < map.GetLinkCount(); ++i) {
				if (link == map.GetLink(i)) found = i;
				if (direct == map.GetLink(i)) first = i;
			}
			s.Line("to {} link {} direct {} encounter {} draws {}", to, found, first, int(encounter), Draws());
			if (encounter && in.pick(0, 1) && link) {
				map.SetEncounterArea(ResRef("ENCOUNT"), link);
				const WMPAreaEntry* entry = map.GetEntry(map.GetEntryCount() - 1);
				s.Line("encounter area {} {} areas {} links {}", Text(entry->AreaName), Str(entry->pos), map.GetEntryCount(), map.GetLinkCount());
				map.ClearEncounterArea();
				s.Line("cleared areas {} links {}", map.GetEntryCount(), map.GetLinkCount());
			}
		}
	}
	s.Line("unknown answer {} distance {}", map.CalculateDistances(ResRef("NOWHERE"), WMPDirection::NORTH), map.GetDistance(ResRef("NOWHERE")));
	size_t index = 0;
	for (const char* name : { "NOWHERE", "ar0100", "A3" }) {
		const bool there = map.GetArea(ResRef(name), index);
		const WMPAreaEntry* near = map.FindNearestEntry(ResRef(name));
		s.Line("area {} {} nearest {}", name, there ? int(index) : -1, near ? Text(near->AreaName) : "-");
	}
	for (int bits = 0; bits < 16; ++bits) {
		const ResRef name = map.GetEntry(bits % count)->AreaName;
		map.SetAreaStatus(name, bits, BitOp(bits % 5));
	}
	s.Line("changed {}", status());
}

// The three files two.wmp, worldmap.wmp of the demo and the one of the saved game of BG1, Inputs and seed 596.
static void WorldMapFiles(VectorFile& file)
{
	StartWorld(596);
	const std::vector<std::pair<std::string, std::string>> files = { { "two.wmp", formats + "wmp/two.wmp" }, { "demo", "demo/override/worldmap.wmp" }, { "saved game of bg1", bg1Save + "worldmap.wmp" } };
	for (const auto& one : files) {
		Section s(file, "world map " + one.first, 60);
		Inputs in { 596 };
		Seed(596);
		const auto importer = MakePluginHolder<WorldMapMgr>(IE_WMP_CLASS_ID);
		if (!importer->Open(OpenRepoFile(one.second), nullptr)) Fail(__LINE__);
		const auto maps = importer->GetWorldMapArray();
		for (size_t i = 0; i < maps->GetMapCount(); ++i) WorldMapLines(s, *maps->GetWorldMap(i), in);
	}
}

// Inputs and seed 5960, 40 maps. Areas pick(2,14) named A0, A1, ..., each with status pick(0,15) | (pick(0,3) not 0 is 5), then place pick(0,900), pick(0,900), then for each of the four directions pick(0,2) links, each
// with target pick(0, areas - 1), distance pick(0,20), directions pick(0,15), chance pick(0,3) * 40. Then the questions as for the files.
static void RandomWorldMaps(VectorFile& file)
{
	StartWorld(1);
	Section s(file, "world maps", 100);
	Inputs in { 5960 };
	Seed(5960);
	for (int n = 0; n < 40; ++n) {
		WorldMap map;
		const int areas = in.pick(2, 14);
		for (int i = 0; i < areas; ++i) {
			WMPAreaEntry entry;
			int status = in.pick(0, 15);
			if (in.pick(0, 3)) status |= 5;
			entry.SetAreaStatus(status, BitOp::SET);
			entry.AreaName = entry.AreaResRef = ResRef(EntryName(i));
			entry.pos.x = in.pick(0, 900);
			entry.pos.y = in.pick(0, 900);
			for (WMPDirection direction : EnumIterator<WMPDirection>()) {
				entry.AreaLinksIndex[direction] = map.GetLinkCount();
				entry.AreaLinksCount[direction] = in.pick(0, 2);
				for (ieDword k = 0; k < entry.AreaLinksCount[direction]; ++k) {
					WMPAreaLink link {};
					link.AreaIndex = in.pick(0, areas - 1);
					link.DistanceScale = in.pick(0, 20);
					link.DirectionFlags = in.pick(0, 15);
					link.EncounterChance = in.pick(0, 3) * 40;
					map.AddAreaLink(std::move(link));
				}
			}
			map.AddAreaEntry(std::move(entry));
		}
		s.Line("map {}", n);
		WorldMapLines(s, map, in);
	}
}

// ---- spawns (T597) ----

OPEN(LookAfterSpawns, &Map::UpdateSpawns, void (Map::*)() const);

// Inputs and seed 597, ar0100 of the demo and one member of the party. 300 cases: the spawn point is at 300 + pick(0,1000), 300 + pick(0,700), has creatures pick(1,3), each pick(0,3) of RABBIT, PROTAGON, RIDDLER, NOBODY (no file), difficulty pick(0,4), frequency pick(0,3), method pick(0,7), maximum pick(0,5),
// enabled pick(0,3) not 0, schedule pick(0,2) of all hours, no hour, the hours 6 to 17, chances pick(0,100) by day and pick(0,100) by night, walk distance pick(0,200). Time pick(0,7200 * 15), levels of the member pick(1,20) (IE_LEVEL). It is triggered, then the time
// goes on by pick(0,4000), the area looks after its spawns and it is triggered again. The line: case, number that came the first and the second time, then the point: enabled, method, next time; the new actors as name@place/home/walk distance; draws, events. They are removed after each case.
static void SpawnPointsOfAreas(VectorFile& file)
{
	Map* map = GameWorld("demo", 1);
	Game* game = core->GetGame();
	Actor* member = AddMember(map, Point(600, 900));
	map->VisibleBitmap.fill(0);
	Section s(file, "spawn points", 60);
	Inputs in { 597 };
	Seed(597);
	Events();
	for (int n = 0; n < 300; ++n) {
		const int x = in.pick(0, 1000);
		const int y = in.pick(0, 700);
		std::vector<ResRef> creatures(in.pick(1, 3));
		for (ResRef& name : creatures) name = ResRef(std::array<const char*, 4> { "RABBIT", "PROTAGON", "RIDDLER", "NOBODY" }[in.pick(0, 3)]);
		Spawn* spawn = map->AddSpawn(ieVariable(fmt::format("spawn{}", n)), Point(300 + x, 300 + y), std::move(creatures));
		spawn->Difficulty = in.pick(0, 4);
		spawn->Frequency = in.pick(0, 3);
		spawn->Method = in.pick(0, 7);
		spawn->Maximum = in.pick(0, 5);
		spawn->Enabled = in.pick(0, 3) != 0;
		spawn->appearance = std::array<ieDword, 3> { 0xffffff, 0, 0x03ffc0 }[in.pick(0, 2)];
		spawn->DayChance = in.pick(0, 100);
		spawn->NightChance = in.pick(0, 100);
		spawn->rwdist = in.pick(0, 200);
		game->GameTime = in.pick(0, 7200 * 15);
		member->BaseStats[IE_LEVEL] = member->Modified[IE_LEVEL] = in.pick(1, 20);
		const size_t before = map->GetAllActors().size();
		map->TriggerSpawn(spawn);
		const size_t first = map->GetAllActors().size();
		game->GameTime += in.pick(0, 4000);
		(map->*Get(LookAfterSpawns()))();
		map->TriggerSpawn(spawn);
		const auto actors = map->GetAllActors();
		std::string text;
		for (size_t i = before; i < actors.size(); ++i) {
			text += fmt::format(" {}@{}/{}/{}", Text(actors[i]->GetScriptName()), Str(actors[i]->Pos), Str(actors[i]->HomeLocation), actors[i]->maxWalkDistance);
		}
		s.Line("{} {} {} point {} {} {}{} draws {}{}", n, first - before, actors.size() - first, spawn->Enabled, spawn->Method, spawn->NextSpawn, text, Draws(), Events());
		for (size_t i = before; i < actors.size(); ++i) {
			actors[i]->DestroySelf();
			map->RemoveActor(actors[i]);
		}
		// it must not change the answer of UpdateSpawns for the next ones
		spawn->Method = 0;
	}
}

// Inputs and seed 5970. Groups of table spawngrp.2da of the tests in the engine of bg2 and how: the members are of level pick(1,20), RDWOLF, RDMIX, RABBIT or NOBODY pick(0,3) spawns at 600,600 with the walk distance pick(0,50), and
// difficulty pick(0,20) and count pick(0,3) before it, or without them pick(0,1). The line: case, name, last new one or "-", difficulty and count after it, places of the new ones, draws.
static void SpawnGroups(VectorFile& file, const std::string& as)
{
	Map* map = GameWorld(as, 1);
	Actor* member = AddMember(map, Point(600, 900));
	Section s(file, "groups of creatures in " + as, 60);
	Inputs in { 5970 };
	Seed(5970);
	for (int n = 0; n < 200; ++n) {
		member->BaseStats[IE_LEVEL] = member->Modified[IE_LEVEL] = in.pick(1, 20);
		const char* name = std::array<const char*, 4> { "RDWOLF", "RDMIX", "RABBIT", "NOBODY" }[in.pick(0, 3)];
		const int distance = in.pick(0, 50);
		int difficulty = in.pick(0, 20);
		unsigned int count = in.pick(0, 3);
		const bool limits = in.pick(0, 1);
		const size_t before = map->GetAllActors().size();
		const ScriptID last = map->SpawnCreature(Point(600, 600), ResRef(name), Size(), distance, limits ? &difficulty : nullptr, limits ? &count : nullptr);
		const auto actors = map->GetAllActors();
		std::string text;
		for (size_t i = before; i < actors.size(); ++i) text += fmt::format(" {}@{}", Text(actors[i]->GetScriptName()), Str(actors[i]->Pos));
		s.Line("{} {} {} {} {}{} draws {}", n, name, last ? "spawned" : "-", difficulty, count, text, Draws());
		Events();
		for (size_t i = before; i < actors.size(); ++i) map->RemoveActor(actors[i]);
	}
}

static const char* const spawnFile = R"([nameless]
destare=AR0110
point=[500.600]
partyarea=AR0110
partypoint=[520.620]
state=36
[namelessvar]
Died=1
[locals]
Visited=7
[spawn_main]
enter=in
exit=out
events=often,seldom
[in]
critters=first,second,third
[out]
critters=left
[often]
interval=10
critters=guard,crowd
[seldom]
interval=300
critters=night
[first]
cre_file=rabbit
spec_qty=1
create_qty=1
spawn_point=[400.900:3]
ignore_can_see=1
ai_ea=255
script_name=One
death_scriptname=1
[second]
cre_file=rabbit,protagon
spec=[0.0.0.0.0.0.0.0.0]
spec_qty=5
create_qty=3
point_select=r
spawn_point=[500.900:1],[600.900:5],[700.900:9]
ignore_can_see=1
save_selected_point=LOCALS::Place
save_selected_facing=GLOBAL::Facing
good_mod=1
law_mod=-1
[third]
cre_file=rabbit
spec_var=GLOBAL::Third
spec_var_value=1
spec_var_operation=greater_or_equal_to
spec_var_inc=2
spec_qty=9
create_qty=1
spawn_point=[800.900:0]
ignore_can_see=1
[left]
cre_file=rabbit
spec_qty=99
create_qty=2
spawn_point=[300.300:0]
ignore_can_see=1
[guard]
cre_file=nobody,rabbit
spec_qty=30
create_qty=1
point_select=s
spawn_point=[400.800:2],[450.800:4],[500.800:6]
point_select_var=GLOBAL::Next
ignore_can_see=1
area_diff_1=1
[crowd]
cre_file=rabbit
spec_qty=12
create_qty=2
point_select=e
spawn_point=[400.700:2],[1500.100:4]
ignore_can_see=0
script_name=Crowd
[night]
cre_file=riddler
time_of_day=111111000000000000001111
spec_qty=3
create_qty=1
spawn_point=[700.700:2]
ignore_can_see=1
)";

// Inputs and seed 5971 in the engine of the demo, as its creatures have too few slots for the one of pst. The file of spawns is printed first, "ini " before each line. ar0100 with one member, variable Third is 1. The area enters its spawns, then 60 times: time goes on by pick(0,50) * 10, difficulty of the area
// pick(0,2) of 1, 2, 4, all visible or not pick(0,1), and the spawns are checked; then the exit, and the member dies and comes back.
// The line: step, new actors as id name@place:orientation/IE_EA/flags/counters, changed variables of the game and the area, draws, events.
static void SpawnFiles(VectorFile& file)
{
	StartWorld(1);
	Game* game = core->GetGame();
	SetVariable(game, "Third", 1, "GLOBAL");
	Map* map = DemoArea();
	Actor* member = AddMember(map, Point(600, 1000));
	const std::string dir = worldDir + "/spawns";
	if (!MakeDirectories(dir)) Fail(__LINE__);
	WriteAll(dir + "/ar0100.ini", spawnFile);
	if (!gamedata->AddSource(dir, "spawns", PLUGIN_RESOURCE_DIRECTORY)) Fail(__LINE__);
	Section s(file, "spawns of a file", 200);
	std::istringstream lines(spawnFile);
	for (std::string line; std::getline(lines, line);) s.Line("ini {}", line);
	Inputs in { 5971 };
	Seed(5971);
	Events();
	delete map->INISpawn;
	size_t before = map->GetAllActors().size();
	const auto step = [&](const std::string& name) {
		const auto actors = map->GetAllActors();
		std::string text;
		for (size_t i = before; i < actors.size(); ++i) {
			const Actor* who = actors[i];
			text += fmt::format(" {} {}@{}:{}/{}/{:x}/{}", Id(who), Text(who->GetScriptName()), Str(who->Pos), int(who->GetOrientation()), int(who->GetBase(IE_EA)), who->AppearanceFlags, Dots(who->DeathCounters));
		}
		before = actors.size();
		s.Line("{}{} game {} area {} draws {}{}", name, text, Variables(game->locals), Variables(map->locals), Draws(), Events());
	};
	map->INISpawn = new IniSpawn(map, ResRef("ar0100"));
	step("enter");
	for (int n = 0; n < 60; ++n) {
		game->GameTime += in.pick(0, 50) * 10;
		map->AreaDifficulty = 1 << in.pick(0, 2);
		map->VisibleBitmap.fill(in.pick(0, 1) ? 0xff : 0);
		map->INISpawn->CheckSpawn();
		step(fmt::format("{}", n));
	}
	map->INISpawn->ExitSpawn();
	step("exit");
	map->INISpawn->RespawnNameless();
	step(fmt::format("back {} {} {}/{}", Text(member->AreaName), Str(member->Pos), int(member->GetBase(IE_HITPOINTS)), member->GetStance()));
}

// ---- creatures and stats (T598, T599) ----

// Stats that are not 0, "stat:value".
static std::string StatList(const Actor::stats_t& stats)
{
	return Changed(Actor::stats_t(), stats);
}

// The files of formats/cre and formats/chr of the tests in the engine of their games, and those of the demo in the one of the demo, made into actors by the importer.
// Lines: base stats that are not 0 as they are after the importer (InitStatsOnLoad is in it); names, scripts, portraits, dialog; items; spells as type/level: known names; memorized spells/slots;
// size of the circle, speed; modified stats that differ from the base stats after RefreshEffects with an empty list of effects; effects of the file and what was listed.
static void CreatureLines(Section& s, const std::string& name, Actor* who)
{
	DropScripts(who);
	s.Line("{} base {}", name, StatList(who->BaseStats));
	std::string scripts;
	for (int i = 0; i < 8; ++i) scripts += fmt::format("{}{}", i ? "," : "", Text(who->GetScript(i)));
	s.Line("{} names {}/{}/{}/{}/{} scripts {} portraits {} {} dialog {} counters {} level {} size {} speed {}", name, int(who->ShortStrRef), int(who->LongStrRef), Shown(who->GetShortName()), Shown(who->GetLongName()), Text(who->GetScriptName()), scripts,
	       Text(who->SmallPortrait), Text(who->LargePortrait), Text(who->GetDialog(GD_NORMAL)), Dots(who->DeathCounters), who->GetXPLevel(false), who->circleSize, who->GetSpeed());
	s.Line("{} items {}", name, InventoryLine(who->inventory));
	std::string spells;
	for (int type = 0; type < who->spellbook.GetTypes(); ++type) {
		for (unsigned int level = 0; level < who->spellbook.GetSpellLevelCount(type); ++level) {
			const unsigned int known = who->spellbook.GetKnownSpellsCount(type, level);
			const unsigned int memorized = who->spellbook.GetMemorizedSpellsCount(type, level, false);
			const int slots = who->spellbook.GetMemorizableSpellsCount(type, level, false);
			if (!known && !memorized && !slots) continue;
			spells += fmt::format(" {}/{}:{}/{}/{}", type, level, known, memorized, slots);
			for (unsigned int i = 0; i < known; ++i) spells += "," + Text(who->spellbook.GetKnownSpell(type, level, i)->SpellResRef);
		}
	}
	s.Line("{} spells{}", name, spells.empty() ? " -" : spells);
	s.Line("{} effects {}", name, EffectsLine(who->fxqueue));
	who->fxqueue = EffectQueue();
	who->fxqueue.SetOwner(who);
	who->RefreshEffects();
	s.Line("{} modified {} hit points {}{}", name, Changed(who->BaseStats, who->Modified), int(who->BaseStats[IE_HITPOINTS]), Events());
}

static void CreatureFiles(VectorFile& file, const std::string& game)
{
	Map* map = GameWorld(game, 598);
	Section s(file, "creatures of " + game, Section::ALL);
	if (game == "demo") {
		for (const char* name : { "protagon", "rabbit", "riddler" }) {
			Actor* who = gamedata->GetCreature(ResRef(name));
			map->AddActor(who, true);
			CreatureLines(s, name, who);
		}
		return;
	}
	for (const char* kind : { "cre", "chr" }) {
		Actor* who = LoadActor(ReadAll(RepoPath(formats + kind + "/" + game + "." + kind)));
		CreatureLines(s, kind, who);
	}
}

// Without inputs, seed 599. In the engine of a game with a new protagon at 600,900 for each stat and way: 0 SetBase, 1 SetBaseNoPCF, 2 SetStat with a reaction, 3 SetStat without, 4 to 6 NewBase and 7 to 9 NewStat with the
// ways to add, to set and percent. Stat 0 to 255, without IE_ANIMATION_ID for pst, where C++ stops at an animation that is not in the table. The values 0, 1, -1, 3, 25, 26, 101, 200, 256, 70000 follow each other for the same actor, and every actor starts with the game time 1000.
// The line: stat, way, then for each value answer/base/modified, then all other stats that differ from the start in the end: base and modified; internal flags, stance, speed, triggers, draws, events.
static void StatChanges(VectorFile& file, const std::string& game)
{
	Map* map = GameWorld(game, 1);
	Section s(file, "changes of stats in " + game, 60);
	Seed(599);
	for (int stat = 0; stat < 256; ++stat) {
		if (game == "pst" && stat == IE_ANIMATION_ID) continue;
		for (int way = 0; way < 10; ++way) {
			Actor* who = AddCreature(map, "protagon", Point(600, 900));
			const auto base = who->BaseStats;
			const auto modified = who->Modified;
			Events();
			std::string text;
			for (const int value : { 0, 1, -1, 3, 25, 26, 101, 200, 256, 70000 }) {
				int answer = 0;
				if (way == 0) answer = who->SetBase(stat, value);
				if (way == 1) answer = who->SetBaseNoPCF(stat, value);
				if (way == 2 || way == 3) answer = who->SetStat(stat, value, way == 2);
				if (way >= 4 && way < 7) answer = who->NewBase(stat, value, way - 4);
				if (way >= 7) answer = who->NewStat(stat, value, way - 7);
				text += fmt::format(" {}/{}/{}", answer, int32_t(who->BaseStats[stat]), int32_t(who->Modified[stat]));
			}
			auto others = who->BaseStats;
			auto otherModified = who->Modified;
			others[stat] = base[stat];
			otherModified[stat] = modified[stat];
			s.Line("{} {}{} others {} {} flags {:x} stance {} speed {} {} draws {}{}", stat, way, text, Changed(base, others), Changed(modified, otherModified), who->GetInternalFlag(), who->GetStance(), who->GetSpeed(), Triggers(who), Draws(), Events());
			map->RemoveActor(who);
			TestGameLoop::Maps().clear();
		}
	}
}

// ---- people (T600 to T606) ----

static bool ThirdEdition()
{
	return core->HasFeature(GFFlags::RULES_3ED);
}

struct Person {
	int classId;
	int kit;
	int flags;
	std::array<int, 3> levels;
};

// A person of the demo becomes: class, one after another by the number of the case, of those from 1 to 21 (third edition 11) that have levels in the tables of the game, or 1; race pick(1,7), sex pick(1,2), alignment (pick(1,3) << 4) + pick(1,3); the abilities (IE_STR, IE_DEX, IE_CON, IE_INT, IE_WIS, IE_CHR) pick(1,25) each and IE_STREXTRA pick(0,100);
// kit: pick(0,1) with one, pick(0, kits of the class - 1) in the order of the table of kits; second edition: three levels, each pick(0,3) of 1, 9, 20, 40 (third edition 30), and the flag of a former class pick(0,3) = 0 with bit pick(4,9) of IE_MC_FLAGS, if the game has that class;
// third edition: the level of the own class, and pick(0,1) of a second one pick(0,10), and IE_CLASSLEVELSUM; hit points pick(1,200) of as many as at most; IE_XP pick(0,3000000).
static Person MakePerson(Inputs& in, Actor* who, int number)
{
	Person person {};
	auto& stats = who->BaseStats;
	const bool third = ThirdEdition();
	std::vector<int> classes;
	for (int i = 1; i <= (third ? 11 : 21); ++i) {
		if (third || (i <= int(levelStats.size()) && !levelStats[i - 1].empty())) classes.push_back(i);
	}
	person.classId = classes.empty() ? 1 : classes[number % classes.size()];
	stats[IE_CLASS] = person.classId;
	stats[IE_RACE] = in.pick(1, 7);
	stats[IE_SEX] = in.pick(1, 2);
	const int order = in.pick(1, 3);
	stats[IE_ALIGNMENT] = (order << 4) + in.pick(1, 3);
	for (const int ability : { IE_STR, IE_DEX, IE_CON, IE_INT, IE_WIS, IE_CHR }) stats[ability] = in.pick(1, 25);
	stats[IE_STREXTRA] = in.pick(0, 100);
	const auto kits = class2kits.find(person.classId);
	if (in.pick(0, 1) && kits != class2kits.end() && !kits->second.ids.empty()) person.kit = kits->second.ids[in.pick(0, int(kits->second.ids.size()) - 1)];
	stats[IE_KIT] = person.kit;
	// C++ reads behind the end of the tables of the third edition, which have 30 levels
	const std::array<int, 4> steps { 1, 9, 20, third ? 30 : 40 };
	for (int& level : person.levels) level = steps[in.pick(0, 3)];
	const bool former = !in.pick(0, 3);
	const int bit = in.pick(4, 9);
	const int second = in.pick(0, 10);
	if (third) {
		person.levels[2] = 0;
		for (const int level : levelslotsiwd2) stats[level] = 0;
		int own = -1;
		for (int i = 0; i < ISCLASSES; ++i) {
			if (int(classesiwd2[i]) == person.classId) own = i;
		}
		if (own < 0) Fail(__LINE__);
		if (former) stats[levelslotsiwd2[second]] = person.levels[1];
		stats[levelslotsiwd2[own]] = person.levels[0];
		int sum = 0;
		for (int i = 0; i < 11; ++i) sum += stats[levelslotsiwd2[i]];
		stats[IE_CLASSLEVELSUM] = sum;
	} else {
		stats[IE_LEVEL] = person.levels[0];
		stats[IE_LEVEL2] = person.levels[1];
		stats[IE_LEVEL3] = person.levels[2];
		for (int i = 0; i < ISCLASSES; ++i) {
			// C++ stops at the flag of a class that the game does not have
			if (former && mcwasflags[i] == 1 << bit && classesiwd2[i]) person.flags = 1 << bit;
		}
	}
	stats[IE_MC_FLAGS] = person.flags;
	stats[IE_MAXHITPOINTS] = in.pick(1, 200);
	stats[IE_HITPOINTS] = stats[IE_MAXHITPOINTS];
	stats[IE_XP] = in.pick(0, 3000000);
	return person;
}

static std::string PersonLine(const Actor* who)
{
	const auto& s = who->BaseStats;
	return fmt::format("class {} kit {:x} mc {:x} race {} align {:x} levels {}/{}/{} abilities {}/{},{},{},{},{},{}", s[IE_CLASS], s[IE_KIT], s[IE_MC_FLAGS], s[IE_RACE], s[IE_ALIGNMENT], s[IE_LEVEL], s[IE_LEVEL2], s[IE_LEVEL3], s[IE_STR], s[IE_STREXTRA], s[IE_DEX], s[IE_CON], s[IE_INT],
			   s[IE_WIS], s[IE_CHR]);
}

// Inputs and seed 600 + number of the game (demo is 0, bg1 1, bg2 2, how 3, iwd 4, iwd2 5, pst 6), 440 people, MakePerson with the number of the case, then fatigue pick(0,20), intoxication pick(0,100), luck pick(-5,5). The derived stats are made and the actor is refreshed. Lines: case, person;
// changes of base stats by the derived stats; modified stats that differ from the base ones; active class, dual, inactive, class mask, levels of all classes; total and parts of the armor class (natural, deflection, armor, shield, dexterity, wisdom, generic);
// base and total of the attack; number of attacks; speed; spells to memorize with bonus as type/level:number for those above 0; draws, events.
static void Refreshing(VectorFile& file, const std::string& game, int seed)
{
	Map* map = GameWorld(game, 1);
	Section s(file, "refreshing in " + game, 100);
	Inputs in { uint64_t(seed) };
	Seed(seed);
	for (int n = 0; n < 440; ++n) {
		Actor* who = AddCreature(map, "protagon", Point(600, 900));
		Events();
		Draws();
		MakePerson(in, who, n);
		who->BaseStats[IE_FATIGUE] = in.pick(0, 20);
		who->BaseStats[IE_INTOXICATION] = in.pick(0, 100);
		who->BaseStats[IE_LUCK] = in.pick(-5, 5);
		const auto start = who->BaseStats;
		s.Line("{} {}", n, PersonLine(who));
		who->CreateDerivedStats();
		who->RefreshEffects();
		s.Line("{} base {} modified {}", n, Changed(start, who->BaseStats), Changed(who->BaseStats, who->Modified));
		std::string levels;
		for (int i = 0; i < ISCLASSES; ++i) levels += fmt::format("{}{}", i ? "," : "", who->GetClassLevel(i));
		std::string slots;
		for (int type = 0; type < who->spellbook.GetTypes(); ++type) {
			for (unsigned int level = 0; level < who->spellbook.GetSpellLevelCount(type); ++level) {
				const int count = who->spellbook.GetMemorizableSpellsCount(type, level, true);
				if (count) slots += fmt::format(" {}/{}:{}", type, level, count);
			}
		}
		s.Line("{} active {} dual {} inactive {} mask {:x} levels {} armor {} {},{},{},{},{},{},{} attack {}/{} number {} speed {} slots{} draws {}{}", n, who->GetActiveClass(), int(who->IsDualClassed()), int(who->IsDualInactive()), who->GetClassMask(), levels, who->AC.GetTotal(), who->AC.GetNatural(),
		       who->AC.GetDeflectionBonus(), who->AC.GetArmorBonus(), who->AC.GetShieldBonus(), who->AC.GetDexterityBonus(), who->AC.GetWisdomBonus(), who->AC.GetGenericBonus(), who->ToHit.GetBase(), who->ToHit.GetTotal(), who->GetNumberOfAttacks(), who->CalculateSpeed(false), slots.empty() ? " -" : slots,
		       Draws(), Events());
		map->RemoveActor(who);
	}
}

// The first slot for ammunition.
static int QuiverSlot()
{
	for (int slot = 0; slot < int(core->GetInventorySize()); ++slot) {
		if (core->QuerySlotType(slot) & SLOT_QUIVER) return slot;
	}
	Fail(__LINE__);
	return 0;
}

static const std::array<const char*, 8> weaponNames { "", "wsword", "wdagger", "wtwohan", "wbow", "wdart", "wcursed", "wbroken" };

// Items of tests/resources/world for a person: weapon pick(0,7) of none, WSWORD, WDAGGER, WTWOHAN, WBOW with WARROW, WDART, WCURSED, WBROKEN; in the other hand pick(0,2) nothing, WSHIELD, WDAGGER if the weapon needs one hand and is not thrown; pick(0,1) WARMOR. All others go.
static std::string Arm(Inputs& in, Actor* who)
{
	Inventory& inventory = who->inventory;
	for (auto& slot : inventory.*Get(SlotsOf())) slot = nullptr;
	who->SetupFist();
	const int weapon = in.pick(0, 7);
	const int other = in.pick(0, 2);
	const bool armor = in.pick(0, 1);
	const int hand = Inventory::GetWeaponSlot();
	std::string text = weapon ? weaponNames[weapon] : "-";
	if (weapon) inventory.SetSlotItemRes(ResRef(weaponNames[weapon]), hand, 1);
	if (weapon == 4) inventory.SetSlotItemRes(ResRef("warrow"), QuiverSlot(), 20);
	const int shield = inventory.GetShieldSlot();
	if (other && weapon != 3 && weapon != 4 && weapon != 5 && shield > 0) {
		const char* name = other == 1 ? "wshield" : "wdagger";
		inventory.SetSlotItemRes(ResRef(name), shield, 1);
		text += fmt::format("+{}", name);
	}
	if (armor) {
		inventory.SetSlotItemRes(ResRef("warmor"), Inventory::GetArmorSlot(), 1);
		text += "+warmor";
	}
	if (weapon == 4) {
		inventory.SetEquippedSlot(QuiverSlot() - hand, 0);
	} else {
		inventory.SetEquippedSlot(weapon ? 0 : IW_NO_EQUIPPED, 0);
	}
	return text;
}

// The stats that change a fight: each is drawn with pick(0,3) = 0, otherwise it is 0. IE_STATE_ID pick(0,3) = 0 is one of STATE_SLEEP, STATE_INVISIBLE, STATE_BLIND, STATE_HELPLESS pick(0,3).
static const std::vector<std::array<int, 3>> fightStats {
	{ IE_ACCRUSHINGMOD, -5, 5 }, { IE_ACMISSILEMOD, -5, 5 }, { IE_ACPIERCINGMOD, -5, 5 }, { IE_ACSLASHINGMOD, -5, 5 }, { IE_HITBONUS, -5, 5 }, { IE_HITBONUSLEFT, -5, 5 }, { IE_HITBONUSRIGHT, -5, 5 }, { IE_DAMAGEBONUS, -5, 10 }, { IE_DAMAGEBONUSLEFT, -5, 5 },
	{ IE_DAMAGEBONUSRIGHT, -5, 5 }, { IE_MELEETOHIT, -5, 5 }, { IE_MISSILEHITBONUS, -5, 5 }, { IE_FISTHIT, -5, 5 }, { IE_CRITICALHITBONUS, 0, 6 }, { IE_LUCK, -5, 5 }, { IE_PHYSICALSPEED, -5, 5 }, { IE_ALWAYSBACKSTAB, 0, 7 }, { IE_DISABLEBACKSTAB, 0, 1 },
	{ IE_BACKSTABDAMAGEMULTIPLIER, 0, 8 }, { IE_UNCANNY_DODGE, 0, 0x3ff }, { IE_HATEDRACE, 1, 7 }, { IE_PROFICIENCYLONGSWORD, 0, 5 }, { IE_PROFICIENCYDAGGER, 0, 5 }, { IE_PROFICIENCYTWOHANDEDSWORD, 0, 5 }, { IE_PROFICIENCYSHORTBOW, 0, 5 }, { IE_PROFICIENCYSINGLEWEAPON, 0, 3 },
	{ IE_PROFICIENCY2WEAPON, 0, 3 }, { IE_PROFICIENCYSWORDANDSHIELD, 0, 3 }, { IE_PROFICIENCY2HANDED, 0, 3 }, { IE_ETHEREALNESS, 0, 0x64 }, { IE_SPECFLAGS, 0, 7 }
};

static std::string FightStats(Inputs& in, Actor* who)
{
	std::string text;
	for (const auto& stat : fightStats) {
		who->BaseStats[stat[0]] = 0;
		if (in.pick(0, 3)) continue;
		who->BaseStats[stat[0]] = in.pick(stat[1], stat[2]);
		text += fmt::format("{}{}:{}", text.empty() ? "" : ",", stat[0], int32_t(who->BaseStats[stat[0]]));
	}
	static const std::array<int, 4> states { STATE_SLEEP, STATE_INVISIBLE, STATE_BLIND, STATE_HELPLESS };
	who->BaseStats[IE_STATE_ID] = in.pick(0, 3) ? 0 : states[in.pick(0, 3)];
	return fmt::format("{} state {:x}", text.empty() ? "-" : text, who->BaseStats[IE_STATE_ID]);
}

OPEN(SneakDamage, &Actor::GetSneakAttackDamage, int (Actor::*)(Actor*, const WeaponInfo&, int&, bool));
OPEN(BackstabDamage, &Actor::GetBackstabDamage, int (Actor::*)(const Actor*, const WeaponInfo&, int, int) const);
OPEN(SavesOf, &Actor::lastSave, SaveInfo Actor::*);

struct Pair {
	Actor* attacker;
	Actor* target;
};

// Two people, MakePerson with the numbers 2 * case and 2 * case + 1, then for each what it wears and the stats of the fight, places 600,900 and 600 + pick(-40,40), 900 + pick(-40,40), and orientations pick(0,15) each. The first is an EA_PC, the second an EA_ENEMY.
static Pair MakePair(Section& s, Inputs& in, Map* map, int n)
{
	std::array<Actor*, 2> two;
	for (int i = 0; i < 2; ++i) {
		Actor* who = two[i] = AddCreature(map, "protagon", Point(600, 900));
		MakePerson(in, who, 2 * n + i);
		who->BaseStats[IE_EA] = i ? EA_ENEMY : EA_PC;
		who->CreateDerivedStats();
		const std::string arms = Arm(in, who);
		const std::string fight = FightStats(in, who);
		s.Line("{} {} {} wears {} stats {}", n, i ? "target" : "attacker", PersonLine(who), arms, fight);
	}
	const int x = in.pick(-40, 40);
	const int y = in.pick(-40, 40);
	two[1]->SetPosition(Point(600 + x, 900 + y), false);
	for (Actor* who : two) who->SetOrientation(ClampToOrientation(in.pick(0, 15)), false);
	for (Actor* who : two) who->RefreshEffects();
	Events();
	Draws();
	return { two[0], two[1] };
}

// Inputs and seed 6010 for bg2, 6011 for how, 6012 for iwd2, 6013 for pst, 6014 for bg1. 200 pairs. Then the armor class of the target for damage type pick(0,9) and flags pick(0,1) of WEAPON_BYPASS, for the attacker and for nobody; the combat details for
// each hand: possible, attack, damage, speed, critical, style; parts of the attack (weapon, armor, shield, ability, proficiency, generic, fx) and the first three attacks;
// weapons in both hands: slot, enchantment, range, type, flags, proficiency, backstab, weapon flags, critical range and factor; backstab of 10 with factor pick(2,8) or sneak attack with factor pick(2,8) (third edition); strength in damage; penalty of the armor; stars;
// the 5 saving throws with rolls (kept as they are drawn) against a modifier pick(-5,5); luck of the roll of 3 dice with 6 sides + 2; behind; draws and events.
static void AttackValues(VectorFile& file, const std::string& game, int seed)
{
	Map* map = GameWorld(game, 1);
	Section s(file, "attacks and saving throws in " + game, 60);
	Inputs in { uint64_t(seed) };
	Seed(seed);
	for (int n = 0; n < 200; ++n) {
		const Pair pair = MakePair(s, in, map, n);
		Actor* who = pair.attacker;
		Actor* target = pair.target;
		const int type = in.pick(0, 9);
		const int flags = in.pick(0, 1) ? WEAPON_BYPASS : 0;
		std::string text = fmt::format("defense {} {}", target->GetDefense(type, flags | WEAPON_MELEE, who), target->GetDefense(type, flags, nullptr));
		for (const bool left : { false, true }) {
			int tohit = 0;
			int damage = 0;
			int speed = 0;
			int critical = 0;
			int style = 0;
			const bool possible = who->GetCombatDetails(tohit, left, damage, speed, critical, style, target);
			text += fmt::format(" hand {},{},{},{},{},{}", int(possible), tohit, damage, speed, critical, style);
			const ToHitStats& hit = who->ToHit;
			text += fmt::format(" parts {},{},{},{},{},{},{} turns {},{},{}", hit.GetWeaponBonus(), hit.GetArmorBonus(), hit.GetShieldBonus(), hit.GetAbilityBonus(), hit.GetProficiencyBonus(), hit.GetGenericBonus(), hit.GetFxBonus(), hit.GetTotalForAttackNum(1),
					    hit.GetTotalForAttackNum(2), hit.GetTotalForAttackNum(3));
		}
		s.Line("{} {}{}", n, text, Events());
		text.clear();
		for (const WeaponInfo& wi : who->weaponInfo) {
			text += fmt::format(" weapon {},{},{},{},{:x},{},{},{:x},{},{}", wi.slot, wi.enchantment, wi.range, wi.itemtype, wi.itemflags, wi.prof, int(wi.backstabbing), wi.wflags, wi.critrange, wi.critmulti);
		}
		int factor = in.pick(2, 8);
		const WeaponInfo& wi = who->weaponInfo[0];
		const int damage = ThirdEdition() ? (who->*Get(SneakDamage()))(target, wi, factor, false) : (who->*Get(BackstabDamage()))(target, wi, factor, 10);
		text += fmt::format(" backstab {} {} strength {} penalty {} stars {},{}", damage, factor, wi.extHeader ? who->WeaponDamageBonus(wi) : 0, who->GetArmorSkillPenalty(1), who->GetStars(IE_PROFICIENCYLONGSWORD), who->GetStars(IE_PROFICIENCYSINGLEWEAPON));
		target->RollSaves();
		const int modifier = in.pick(-5, 5);
		Effect fx;
		text += " saves";
		for (int save = 0; save < (ThirdEdition() ? 3 : 5); ++save) {
			const int roll = (target->*Get(SavesOf())).savingThrow[save];
			text += fmt::format(" {}:{}", roll, int(target->GetSavingThrow(save, modifier, &fx)));
		}
		s.Line("{}{} luck {} behind {} dual {} attacks {} draws {}{}", n, text, who->LuckyRoll(3, 6, 2, LR_DAMAGELUCK, target), int(who->IsBehind(target)), who->IsDualWielding(), who->GetNumberOfAttacks(), Draws(), Events());
		map->RemoveActor(who);
		map->RemoveActor(target);
	}
}

OPEN(AttackProjectile, &Actor::attackProjectile, std::unique_ptr<Projectile> Actor::*);
OPEN(ProjectileTarget, &Projectile::Target, ieDword Projectile::*);

// Inputs and seed 6020 for bg2, 6021 for how, 6022 for iwd2, 6023 for pst, 6024 for bg1. 60 pairs, each fights for 10 rounds: every tick the game time goes on by one, the attacker, whose target is the other, attacks. A line for each tick with an event, a draw or a
// new projectile: case, tick, attacks that are left, next attack, stances of both, hit points of the target, triggers of the target (cleared), new projectiles as "name type target effects" (they are removed, so nothing hits), draws, events.
static void Rounds(VectorFile& file, const std::string& game, int seed)
{
	Map* map = GameWorld(game, 1);
	core->GetDictionary().Set("Attack", 1);
	Section s(file, "rounds in " + game, 100);
	Inputs in { uint64_t(seed) };
	Seed(seed);
	Game* world = core->GetGame();
	for (int n = 0; n < 60; ++n) {
		const Pair pair = MakePair(s, in, map, n);
		Actor* who = pair.attacker;
		Actor* target = pair.target;
		// C++ stops when it attacks somebody it cannot see, as the actions find that out before
		target->BaseStats[IE_STATE_ID] = target->Modified[IE_STATE_ID] = 0;
		target->BaseStats[IE_ETHEREALNESS] = target->Modified[IE_ETHEREALNESS] = 0;
		who->BaseStats[IE_STATE_ID] &= STATE_INVISIBLE;
		who->Modified[IE_STATE_ID] &= STATE_INVISIBLE;
		who->objects.LastTarget = target->GetGlobalID();
		for (int tick = 0; tick < 10 * int(core->Time.attack_round_size); ++tick) {
			++world->GameTime;
			who->PerformAttack(world->GameTime);
			std::string text;
			auto& projectiles = map->*Get(ProjectilesOf());
			// a hit waits in the attacker for the end of the animation, a miss of a ranged weapon is in the area
			auto& waiting = who->*Get(AttackProjectile());
			if (waiting) projectiles.push_back(std::move(waiting));
			for (const auto& pro : projectiles) {
				const EffectQueue& effects = pro->GetEffects();
				text += fmt::format(" pro {} to {} shake {} {}", Text(pro->GetName()), Id(ScriptID(pro.get()->*Get(ProjectileTarget()))), pro->Shake, EffectsLine(effects));
			}
			projectiles.clear();
			const int draws = Draws();
			const std::string events = Events();
			const std::string triggers = Triggers(target);
			target->ClearTriggers();
			if (!draws && events.empty() && text.empty()) continue;
			s.Line("{} {} left {} next {} {} {} {} {}{} draws {}{}", n, tick, who->attackcount, who->Timers.nextAttack, who->GetStance(), target->GetStance(), int(target->BaseStats[IE_HITPOINTS]), triggers, text, draws, events);
		}
		map->RemoveActor(who);
		map->RemoveActor(target);
	}
}

// Inputs and seed 6030 for bg2, 6031 for how, 6032 for iwd2, 6033 for pst. 150 pairs, where the target is an EA_ENEMY or, pick(0,2) = 0, a member of the party; resistances (the 11 of fire, cold, electricity, acid, magic, magic fire, magic cold, slashing, crushing, piercing, missile) pick(-50,150) with pick(0,2) = 0, stone skins pick(0,3), IE_MINHITPOINTS 0 or pick(0,5) = 0 1,
// difficulty pick(0,4) (the setting "Difficulty Level"), gore pick(0,1), IE_XPVALUE pick(0,5000), IE_SEX and IE_CLASS as they are. Then up to 12 hits: damage pick(0,60), type pick(0,13) as a bit or 0, way pick(0,5) of 0 0 0 0 1 2 (added, set, percent), critical pick(0,1), by the attacker or nobody pick(0,3); after it the death is checked as in a tick (hit points 0:
// Die, then CheckOnDeath). In the end a dead target gets the state of the dead (its own line), and the target is brought back to 700,900. The line for each hit: case, hit, answer, hit points, morale, stance, state, flags, animations on it, triggers of both (cleared), number of items on it and in piles, experience of the attacker, variables of the game, draws, events.
static void DamageAndDeath(VectorFile& file, const std::string& game, int seed)
{
	Map* map = GameWorld(game, 1);
	Section s(file, "damage in " + game, 60);
	Inputs in { uint64_t(seed) };
	Seed(seed);
	Game* world = core->GetGame();
	AddMember(map, Point(700, 1000));
	static const std::array<int, 11> resistances { IE_RESISTFIRE, IE_RESISTCOLD, IE_RESISTELECTRICITY, IE_RESISTACID, IE_RESISTMAGIC, IE_RESISTMAGICFIRE, IE_RESISTMAGICCOLD, IE_RESISTSLASHING, IE_RESISTCRUSHING, IE_RESISTPIERCING, IE_RESISTMISSILE };
	for (int n = 0; n < 150; ++n) {
		const Pair pair = MakePair(s, in, map, n);
		Actor* who = pair.attacker;
		Actor* target = pair.target;
		const bool member = !in.pick(0, 2);
		if (member) {
			world->JoinParty(target, JP_JOIN);
			target->SetBase(IE_EA, EA_PC);
		}
		target->BaseStats[IE_STATE_ID] = 0;
		std::string text;
		for (const int stat : resistances) {
			target->BaseStats[stat] = in.pick(0, 2) ? 0 : in.pick(-50, 150);
			text += fmt::format("{},", int32_t(target->BaseStats[stat]));
		}
		target->BaseStats[IE_STONESKINS] = in.pick(0, 3);
		target->BaseStats[IE_MINHITPOINTS] = !in.pick(0, 5);
		const int difficulty = in.pick(0, 4);
		core->GetDictionary().Set("Difficulty Level", difficulty);
		UpdateActorConfig();
		const int gore = in.pick(0, 1);
		core->GetDictionary().Set("Gore", gore);
		target->BaseStats[IE_XPVALUE] = in.pick(0, 5000);
		target->RefreshEffects();
		world->GameTime += 10;
		s.Line("{} member {} resistances {} skins {} least {} difficulty {} gore {} worth {}{}", n, int(member), text, target->BaseStats[IE_STONESKINS], target->BaseStats[IE_MINHITPOINTS], difficulty, gore, target->BaseStats[IE_XPVALUE], Events());
		Draws();
		static const std::array<int, 6> ways { MOD_ADDITIVE, MOD_ADDITIVE, MOD_ADDITIVE, MOD_ADDITIVE, MOD_ABSOLUTE, MOD_PERCENT };
		for (int hit = 0; hit < 12; ++hit) {
			const int damage = in.pick(0, 60);
			const int type = in.pick(0, 13);
			const int way = ways[in.pick(0, 5)];
			const int critical = in.pick(0, 1);
			Actor* hitter = in.pick(0, 3) ? who : nullptr;
			const int answer = target->Damage(damage, type ? 1 << (type - 1) : 0, hitter, way, critical);
			const bool dead = target->BaseStats[IE_HITPOINTS] == 0 || target->GetInternalFlag() & IF_REALLYDIED;
			if (dead) {
				target->Die(hitter);
				target->CheckOnDeath();
			}
			int carried = 0;
			for (int i = 0; i < target->inventory.GetSlotCount(); ++i) carried += target->inventory.GetSlotItem(i) != nullptr;
			int fallen = 0;
			for (const auto& pile : map->TMap->GetContainers()) fallen += pile->inventory.GetSlotCount();
			s.Line("{} {} {} {} morale {} stance {} state {:x} flags {:x} cells {} {} {} items {} {} xp {} {} draws {}{}", n, hit, answer, int32_t(target->BaseStats[IE_HITPOINTS]), int(target->BaseStats[IE_MORALE]), target->GetStance(), target->BaseStats[IE_STATE_ID], target->GetInternalFlag(),
			       target->vfxQueue.size(), Triggers(target), Triggers(who), carried, fallen, int(who->BaseStats[IE_XP]), Variables(world->locals), Draws(), Events());
			target->ClearTriggers();
			who->ClearTriggers();
			target->RefreshEffects();
			if (dead) break;
		}
		if (target->GetInternalFlag() & IF_REALLYDIED) {
			// what the next ticks do: the script ran once and the animation of the death ended
			target->SetInternalFlag(IF_JUSTDIED, BitOp::NAND);
			target->SetStance(IE_ANI_TWITCH);
			const bool gone = target->CheckOnDeath();
			target->RefreshEffects();
			s.Line("{} dead {} state {:x} flags {:x} {}{}", n, int(gone), target->BaseStats[IE_STATE_ID], target->GetInternalFlag(), Variables(world->locals), Events());
		}
		target->Resurrect(Point(700, 900));
		s.Line("{} back {} {} {:x} {:x} {}{}", n, int(target->BaseStats[IE_HITPOINTS]), Str(target->Pos), target->BaseStats[IE_STATE_ID], target->GetInternalFlag(), Draws(), Events());
		if (member) world->LeaveParty(target);
		Events();
		map->RemoveActor(who);
		map->RemoveActor(target);
	}
}

OPEN(ModalOf, &Actor::Modal, ModalState Actor::*);
OPEN(ModalStep, &Actor::UpdateModalState, void (Actor::*)(ieDword));

// Inputs and seed 6040 for bg2, 6041 for how, 6042 for iwd2, 6043 for pst. 60 cases of a pair at a distance as before, the first is a member of the party, the second pick(0,1) a GEN_UNDEAD of level pick(1,20). The skills (IE_PICKPOCKET, IE_LOCKPICKING, IE_STEALTH, IE_HIDEINSHADOWS, IE_TRAPS, IE_MAGICDEVICE, IE_SEARCH, IE_DETECTILLUSIONS, IE_SETTRAPS, IE_TURNUNDEADLEVEL) are
// pick(0,150) each, the first is selected pick(0,1), day or night pick(0,1). Then 8 times: modal state pick(0,5), forced pick(0,1), with its own spell; 3 rounds of ticks; and at the end of each: hides, turns the second with its level, uses the magic device WWAND with header pick(0,1), all skills. The line: case, time, state, spell,
// lingering, then hidden, state of the second, magic device, the skills 0 to 15 as the rules see them, draws, events.
static void ModalAndSkills(VectorFile& file, const std::string& game, int seed)
{
	Map* map = GameWorld(game, 1);
	Section s(file, "modal states in " + game, 60);
	Inputs in { uint64_t(seed) };
	Seed(seed);
	Game* world = core->GetGame();
	static const std::array<int, 10> skills { IE_PICKPOCKET, IE_LOCKPICKING, IE_STEALTH, IE_HIDEINSHADOWS, IE_TRAPS, IE_MAGICDEVICE, IE_SEARCH, IE_DETECTILLUSIONS, IE_SETTRAPS, IE_TURNUNDEADLEVEL };
	const Item* wand = gamedata->GetItem(ResRef("wwand"));
	// the last member must not leave: C++ gives the items to the first of the others without looking
	AddMember(map, Point(1500, 1000));
	for (int n = 0; n < 60; ++n) {
		const Pair pair = MakePair(s, in, map, n);
		Actor* who = pair.attacker;
		Actor* other = pair.target;
		world->JoinParty(who, JP_JOIN);
		if (in.pick(0, 1)) {
			other->BaseStats[IE_GENERAL] = GEN_UNDEAD;
			other->BaseStats[IE_LEVEL] = in.pick(1, 20);
		}
		std::string text;
		for (const int skill : skills) {
			who->BaseStats[skill] = in.pick(0, 150);
			text += fmt::format("{},", who->BaseStats[skill]);
		}
		world->SelectActor(who, in.pick(0, 1), SELECT_QUIET);
		world->GameTime = (in.pick(0, 1) ? 12 : 1) * core->Time.hour_size;
		who->RefreshEffects();
		other->RefreshEffects();
		s.Line("{} skills {} general {} level {} selected {} time {}{}", n, text, other->BaseStats[IE_GENERAL], other->BaseStats[IE_LEVEL], int(who->IsSelected()), world->GameTime.load(), Events());
		Draws();
		for (int step = 0; step < 8; ++step) {
			const auto state = Modal(in.pick(0, 5));
			who->SetModal(state, in.pick(0, 1));
			who->SetModalSpell(state, ResRef());
			for (int tick = 0; tick < 3 * int(core->Time.attack_round_size); ++tick) {
				++world->GameTime;
				(who->*Get(ModalStep()))(world->GameTime);
			}
			const ModalState& modal = who->*Get(ModalOf());
			const bool hidden = who->TryToHide();
			other->Turn(who, who->Modified[IE_TURNUNDEADLEVEL]);
			const bool device = who->TryUsingMagicDevice(wand, in.pick(0, 1));
			std::string all;
			for (int skill = 0; skill < 16; ++skill) all += fmt::format("{}{}", skill ? "," : "", who->GetSkill(skill, true));
			s.Line("{} {} state {} {} lingers {} {} hidden {} other {:x} {} device {} skills {} draws {}{}", n, world->GameTime.load(), int(modal.State), Text(modal.Spell), int(modal.LingeringCount), Text(modal.LingeringSpell), int(hidden), other->BaseStats[IE_STATE_ID],
			       QueueOf(other), int(device), all, Draws(), Events());
			other->ClearTriggers();
			other->Stop();
		}
		world->LeaveParty(who);
		Events();
		map->RemoveActor(who);
		map->RemoveActor(other);
	}
}

// Inputs and seed 6050 for bg2, 6051 for how, 6052 for iwd2, 6053 for pst. 150 people (MakePerson), members of the party. 10 steps each: kind pick(0,7), then
//   0 experience pick(0,200000) in combat pick(0,1); 1 the level IE_LEVEL (of class pick(0,10) in the third edition) becomes pick(1,20); 2 the kit of the class goes or comes pick(0,1); 3 feat pick(0,30) is set to pick(0,5); 4 abilities of CLABFI01 for level pick(1,20), remove pick(0,1), from level 0;
//   5 to 7 learn spell pick(0,8) of WMAGIC1, WMAGIC2, WMAGIC3, WPRAY1, WPRAY2, WINNATE, WSONG, WPOINT, NOSPELL with flags pick(0,15) and difficulty pick(0,4)
// The line: case, step, kind, answer, changed base stats, spells known and memorized as type:known/memorized, draws, events.
static void Learning(VectorFile& file, const std::string& game, int seed)
{
	Map* map = GameWorld(game, 1);
	Section s(file, "learning in " + game, 60);
	Inputs in { uint64_t(seed) };
	Seed(seed);
	Game* world = core->GetGame();
	AddMember(map, Point(700, 1000));
	static const std::array<const char*, 9> spells { "WMAGIC1", "WMAGIC2", "WMAGIC3", "WPRAY1", "WPRAY2", "WINNATE", "WSONG", "WPOINT", "NOSPELL" };
	for (int n = 0; n < 150; ++n) {
		Actor* who = AddCreature(map, "protagon", Point(600, 900));
		MakePerson(in, who, n);
		who->CreateDerivedStats();
		who->RefreshEffects();
		world->JoinParty(who, JP_JOIN);
		s.Line("{} {}{}", n, PersonLine(who), Events());
		Draws();
		for (int step = 0; step < 10; ++step) {
			const auto before = who->BaseStats;
			const int kind = in.pick(0, 7);
			int answer = 0;
			if (kind == 0) {
				const int xp = in.pick(0, 200000);
				who->AddExperience(xp, in.pick(0, 1));
			} else if (kind == 1) {
				const int stat = levelslotsiwd2[in.pick(0, 10)];
				who->SetBase(ThirdEdition() ? stat : IE_LEVEL, in.pick(1, 20));
			} else if (kind == 2) {
				answer = who->ApplyKit(in.pick(0, 1), who->BaseStats[IE_CLASS]);
			} else if (kind == 3) {
				const int feat = in.pick(0, 30);
				who->SetFeatValue(Feat(feat), in.pick(0, 5));
				answer = who->GetFeat(Feat(feat));
			} else if (kind == 4) {
				const int level = in.pick(1, 20);
				who->ApplyClab(ResRef("CLABFI01"), level, in.pick(0, 1), 0);
			} else {
				const char* spell = spells[in.pick(0, 8)];
				const int flags = in.pick(0, 15);
				core->GetDictionary().Set("Difficulty Level", in.pick(0, 4));
				UpdateActorConfig();
				answer = who->LearnSpell(ResRef(spell), flags);
			}
			std::string known;
			for (int type = 0; type < who->spellbook.GetTypes(); ++type) {
				int count = 0;
				for (unsigned int level = 0; level < who->spellbook.GetSpellLevelCount(type); ++level) count += who->spellbook.GetKnownSpellsCount(type, level);
				known += fmt::format("{}{}:{}/{}", type ? "," : "", type, count, who->spellbook.GetMemorizedSpellsCount(type, false));
			}
			s.Line("{} {} {} {} {} {} draws {}{}", n, step, kind, answer, Changed(before, who->BaseStats), known, Draws(), Events());
		}
		world->LeaveParty(who);
		Events();
		map->RemoveActor(who);
	}
}

OPEN(StepAnimations, &Actor::AdvanceAnimations, bool (Actor::*)());

// Inputs and seed 6060 for the demo, 6061 for bg2, 6062 for how, 6063 for iwd2, 6064 for pst. A protagon at 600,900, first alone, then a member of the party. 400 steps: kind pick(0,8), then
//   0, 1 stance pick(0,18), 2 the orientation pick(0,15), 3 hit with damage pick(0,30), killed pick(0,3) = 0, 4 is selected, forced pick(0,1), 5 says pick(0,50), with pick(1,3) that can be chosen, 6 the sound of a step, 7 the sound of its armor, 8 of a hit: type 1 << pick(0,12), armor IE_ARMOR_TYPE pick(0,4)
// then the clock goes on by pick(0,40) * 33 ms, and the actor updates its state for pick(1,5) ticks. The line: step, kind, stance, orientation, region for drawing, time of the next sound of a step, "head turn" and others by the stance; draws, events.
static void Stances(VectorFile& file, const std::string& game, int seed)
{
	Map* map = GameWorld(game, 1);
	Actor* who = AddCreature(map, "protagon", Point(600, 900));
	Section s(file, "stances and sounds in " + game, 60);
	Inputs in { uint64_t(seed) };
	Seed(seed);
	Events();
	for (int n = 0; n < 400; ++n) {
		if (n == 200) core->GetGame()->JoinParty(who, JP_JOIN);
		const int kind = in.pick(0, 8);
		if (kind < 2) {
			who->SetStance(in.pick(0, 18));
		} else if (kind == 2) {
			who->SetOrientation(ClampToOrientation(in.pick(0, 15)), false);
		} else if (kind == 3) {
			const int damage = in.pick(0, 30);
			who->GetHit(damage, !in.pick(0, 3));
		} else if (kind == 4) {
			who->PlaySelectionSound(in.pick(0, 1));
		} else if (kind == 5) {
			const int line = in.pick(0, 50);
			who->VerbalConstant(Verbal(line), in.pick(1, 3));
		} else if (kind == 6) {
			who->PlayWalkSound();
		} else if (kind == 7) {
			who->PlayArmorSound();
		} else {
			const int type = 1 << in.pick(0, 12);
			who->Modified[IE_ARMOR_TYPE] = in.pick(0, 4);
			who->PlayHitSound(nullptr, type, false);
		}
		worldClock += in.pick(0, 40) * FRAME_MS;
		for (int ticks = in.pick(1, 5); ticks > 0; --ticks) {
			++core->GetGame()->GameTime;
			who->UpdateActorState();
			(who->*Get(StepAnimations()))();
		}
		s.Line("{} {} {} {} {} next {} draws {}{}", n, kind, who->GetStance(), int(who->GetOrientation()), Str(who->DrawingRegion()), who->Timers.nextWalkSound, Draws(), Events());
	}
}

// ---- inventory, items and stores (T607 to T609) ----

// The items of gemrb/tests/resources/world. A number of an item below is a place in this list.
static const std::vector<const char*> worldItems = { "WSWORD", "WDAGGER", "WTWOHAN", "WBOW", "WARROW", "WDART", "WCURSED", "WBROKEN", "WARMOR", "WSHIELD",
						     "WHELM", "WRING", "WBOOTS", "WPOTION", "WWAND", "WBAG", "WSCROLL", "WQUEST" };

OPEN(UsabilityOf, &Actor::CheckUsability, HCStrings (Actor::*)(const Item*) const);
OPEN(ExclusionsOf, &Inventory::ItemExcl, ieDword Inventory::*);

// Draws an item: number 0 to 17, count or first charge -1 to 6 (-1 is "as in the file"), the other two charges 0 to 3, expiry 0 to 9 (days if below 3, else none),
// identified 0 to 1.
static CREItem* DrawItem(Inputs& in)
{
	const char* name = worldItems[in.pick(0, int(worldItems.size()) - 1)];
	const int count = in.pick(-1, 6);
	const int second = in.pick(0, 3);
	const int third = in.pick(0, 3);
	const int days = in.pick(0, 9);
	const bool identified = in.pick(0, 1);
	auto item = new CREItem();
	if (!CreateItemCore(item, ResRef(name), count, second, third, days < 3 ? days : 0)) Fail(__LINE__);
	if (identified) item->Flags |= IE_INV_ITEM_IDENTIFIED;
	return item;
}

// CountItems with stacks, or "zero" if a stack is empty, where C++ stops.
static std::string Counted(const Inventory& inventory, const ResRef& name)
{
	for (int i = 0; i < inventory.GetSlotCount(); ++i) {
		const CREItem* item = inventory.GetSlotItem(i);
		if (item && item->Flags & IE_INV_ITEM_STACKED && !item->Usages[0]) return "zero";
	}
	return fmt::format("{}", inventory.CountItems(name, true));
}

// Items and spells of gemrb/tests/resources/formats have opcodes above 511, for which C++ reads behind its table.
template<typename LIST>
static bool Known(const LIST& effects)
{
	for (const auto& fx : effects) {
		if (fx->Opcode >= 512) return false;
	}
	return true;
}

static bool Known(const std::vector<Effect>& effects)
{
	return std::all_of(effects.begin(), effects.end(), [](const Effect& fx) { return fx.Opcode < 512; });
}

// The pile at a place, which is taken away.
static std::string Pile(Map* map, const Point& pos)
{
	Container* pile = map->GetPile(pos);
	std::string text;
	while (pile->inventory.GetSlotCount()) {
		CREItem* item = pile->inventory.RemoveItem(0u);
		text += (text.empty() ? "" : ",") + ItemLine(item);
		delete item;
	}
	return text.empty() ? "-" : text;
}

// Inputs 607 for bg1, 6071 for bg2, 6072 for how, 6073 for iwd, 6074 for iwd2, 6075 for pst. One party member at 600,900 of ar0100 whose six abilities are 18, class 1
// (5 for IWD2), without items. 2000 steps. Each draws the step 0 to 15, a slot (0 to the last), a second slot, a number 0 to 40 and a flag 0 to 1, then what the step needs:
//   0 to 4 add      an item as in DrawItem, and the way 0 to 3: 0 to an equipped slot (-1), 1 to the backpack (-3), else to the slot. Not into a slot for other types ("type")
//   5 move          "number" pieces of the slot (0 is all) to the second slot, if the type fits, or else to the backpack, or else into the pile
//   6 equip         the slot      7 unequip   the slot, with flag as "remove curse"      8 best   weapon, with the flags number % 4 + 4 * flag
//   9 break         the slot, only if there is an item      10 drop   the slot, with the flags 0 or (flag) IE_INV_ITEM_CRITICAL
//   11 charge       all items for number hours, then 11 deplete with flag if number is below 10
//   12 flags        of the slot, sets (flag) or clears bit "number" % 25          13 destroy   the item "number" % 18, flag pieces (0 is all)
//   14 expire       if number is below 5, all delays become times at hour 0, then those until hour "number" * 2 end      15 count and find the item "number" % 18, steal
// "number step slot second number flag = answer inventory; hands slot:slot, exclusions, blocked, WhyCantEquip of the first slot for shields (one hand, flag as ranged)
// and of the slot (both by flag), the pile, draws, events".
static void InventorySteps(VectorFile& file, const std::string& game, uint64_t seed)
{
	Map* map = GameWorld(game, seed);
	const Point place(600, 900);
	Actor* who = AddMember(map, place);
	for (const int ability : { IE_STR, IE_DEX, IE_CON, IE_INT, IE_WIS, IE_CHR }) who->BaseStats[ability] = 18;
	who->BaseStats[IE_GOLD] = 0;
	who->Modified = who->BaseStats;
	Inventory& inventory = who->inventory;
	for (auto& slot : inventory.*Get(SlotsOf())) slot = nullptr;
	inventory.*Get(ExclusionsOf()) = 0;
	inventory.SetEquipped(IW_NO_EQUIPPED, 0);
	inventory.CacheAllWeaponInfo();
	Pile(map, place);
	Events();
	Inputs in { seed };
	Section s(file, "inventory in " + game);
	const int last = inventory.GetSlotCount() - 1;
	int shield = 0;
	while (!(core->QuerySlotType(shield) & SLOT_SHIELD)) ++shield;
	const auto fits = [](const CREItem* item, int slot) {
		const Item* itm = gamedata->GetItem(item->ItemResRef, true);
		return core->CheckItemType(itm, core->QuerySlotType(slot)) != 0;
	};
	// the only holder of the item afterwards is the pile, if it does not fit
	const auto keep = [&](CREItem* item, int slot) {
		int answer = fits(item, slot) ? inventory.AddSlotItem(item, slot) : -1;
		if (answer == ASI_SUCCESS) return fmt::format("{}", answer);
		answer = inventory.AddSlotItem(item, SLOT_ONLYINVENTORY);
		if (answer != ASI_SUCCESS) map->AddItemToLocation(place, item);
		return fmt::format("other {}", answer);
	};
	for (int n = 0; n < 2000; ++n) {
		const int step = in.pick(0, 15);
		const int slot = in.pick(0, last);
		const int second = in.pick(0, last);
		const int number = in.pick(0, 40);
		const bool flag = in.pick(0, 1);
		const CREItem* there = inventory.GetSlotItem(slot);
		const bool magic = slot == Inventory::GetMagicSlot() || slot == Inventory::GetFistSlot();
		std::string answer = "-";
		if (step < 5) {
			CREItem* item = DrawItem(in);
			const int way = in.pick(0, 3);
			answer = ItemLine(item) + " ";
			int result = -1;
			if (way < 2) {
				result = inventory.AddSlotItem(item, way ? SLOT_ONLYINVENTORY : SLOT_AUTOEQUIP);
			} else if (!magic && fits(item, slot)) {
				result = inventory.AddSlotItem(item, slot);
			}
			answer += result < 0 ? "type" : fmt::format("way {} {}", way, result);
			// a part that did not find room
			if (result == ASI_PARTIAL) answer += " rest " + ItemLine(item);
			if (result != ASI_SUCCESS) delete item;
		} else if (step == 5 && there && !magic && second != Inventory::GetMagicSlot() && second != Inventory::GetFistSlot()) {
			answer = keep(inventory.RemoveItem(slot, number), second);
		} else if (step == 6 && there) {
			answer = fmt::format("{}", int(inventory.EquipItem(slot)));
		} else if (step == 7 && there) {
			answer = fmt::format("{}", int(inventory.UnEquipItem(slot, flag)));
		} else if (step == 8) {
			answer = fmt::format("{}", int(inventory.EquipBestWeapon(number % 4 + 4 * flag)));
		} else if (step == 9 && there) {
			inventory.BreakItemSlot(slot);
		} else if (step == 10) {
			answer = fmt::format("{}", int(inventory.DropItemAtLocation(slot, flag ? int(IE_INV_ITEM_CRITICAL) : 0, map, place)));
		} else if (step == 11) {
			inventory.ChargeAllItems(number);
			if (number < 10) answer = fmt::format("{}", inventory.DepleteItem(flag));
		} else if (step == 12 && there) {
			answer = fmt::format("{}", int(inventory.ChangeItemFlag(slot, 1u << number % 25, flag ? BitOp::OR : BitOp::NAND)));
		} else if (step == 13) {
			answer = fmt::format("{}", inventory.DestroyItem(ResRef(worldItems[number % 18]), 0, flag ? 1 : ~0u));
		} else if (step == 14 && number < 5) {
			inventory.ResolveItemExpiry(0);
			inventory.CheckExpiry(number * 2);
		} else if (step == 15) {
			const ResRef name(worldItems[number % 18]);
			answer = fmt::format("{} {} {} {} {} steal {}", flag ? Counted(inventory, name) : fmt::format("{}", inventory.CountItems(name, false)), int(inventory.HasItem(name, 0)), inventory.FindItem(name, 0),
					     inventory.FindRangedWeapon(), inventory.FindTypedRangedWeapon(1), inventory.FindStealableItem());
		}
		int right = -1;
		int left = -1;
		inventory.GetUsedWeapon(false, right);
		inventory.GetUsedWeapon(true, left);
		s.Line("{} {} {} {} {} {} = {} {}; hands {}:{} {} {} {} {} pile {} draws {}{}", n, step, slot, second, number, int(flag), answer, InventoryLine(inventory), right, left,
		       inventory.*Get(ExclusionsOf()), int(inventory.IsSlotBlocked(slot)), int(inventory.WhyCantEquip(shield, 0, flag)), int(inventory.WhyCantEquip(slot, flag)),
		       Pile(map, place), Draws(), Events());
	}
}

// The items of gemrb/tests/resources/world, "V1" (from gemrb/tests/resources/formats/itm, "IWD2" and "PST" in those games), FIST and RUBY of the demo, and copies
// of WSWORD with the names ZZ05WE, ZZ30WE, ZZJ9WE and ZZH5WE, which get effects against races or alignments. Inputs 608 for bg1, 6081 for bg2, 6082 for how, 6083 for iwd,
// 6084 for iwd2, 6085 for pst.
//   "name item": tooltips, exclusion, proficiency, numbers of the melee and the ranged header, those of two equipment headers, damage of both ways, distance
//   "name equip": the effects of wearing it, then its glow (PST), which are added by member #1 at 600,900 from slot 3
//   "name h charges" for each header -2 to the last: three charges, each drawn 0 to 3, then UseCharge without and with use, and the charges after it
//   "name h pro" the projectile to 700,900: name, range, form, effects, and the damage in tooltips
//     Effects with an opcode above 511 are left out, all of a header or of the wearing if one is.
//   "name use c": for class c (1 to 21, 11 for IWD2), if the game has it: how many of the cases can use it, and the hash of the answers as 32-bit numbers 1 or 0,
//     for each kit (none, then those of the class), race 1 to 7 and alignment 1 to 3 times 1 to 3, with level 1 and all abilities 18
//   "name person" 20 times: a person as MakePerson draws them, the answer (-1 is usable), proficiency and stars of the item, draws
static void ItemAnswers(VectorFile& file, const std::string& game, uint64_t seed)
{
	Map* map = GameWorld(game, seed);
	Actor* who = AddMember(map, Point(600, 900));
	const Actor::stats_t clean = who->BaseStats;
	Events();
	Inputs in { seed };
	Section s(file, "items in " + game);
	std::vector<std::string> names(worldItems.begin(), worldItems.end());
	for (const char* name : { "FIST", "RUBY", "ZZ05WE", "ZZ30WE", "ZZJ9WE", "ZZH5WE" }) names.emplace_back(name);
	names.emplace_back(game == "iwd2" ? "IWD2" : game == "pst" ? "PST" : "V1");
	const bool third = game == "iwd2";
	for (size_t number = 0; number < names.size(); ++number) {
		const std::string& name = names[number];
		const Item* itm = gamedata->GetItem(ResRef(name), true);
		if (!itm) Fail(__LINE__);
		const int count = int(itm->GetExtHeaderCount());
		std::string tips;
		for (const auto& header : itm->extHeaders) tips += fmt::format("{}{}", tips.empty() ? "" : ",", int32_t(header.Tooltip));
		const ITMExtHeader* header = nullptr;
		const int melee = itm->GetDamagePotential(false, header);
		const int ranged = itm->GetDamagePotential(true, header);
		s.Line("{} item tips {} exclusion {} proficiency {} headers {} {} {} {} {} damage {} {} distance {}", name, tips.empty() ? "-" : tips, itm->ItemExcl, itm->WeaProf, count,
		       itm->GetWeaponHeaderNumber(false), itm->GetWeaponHeaderNumber(true), itm->GetEquipmentHeaderNumber(0), itm->GetEquipmentHeaderNumber(1), melee, ranged,
		       count ? itm->GetCastingDistance(0) : 0);
		EffectQueue worn;
		if (Known(itm->equipping_features)) worn = itm->GetEffectBlock(who, who->Pos, -1, 3, 0);
		s.Line("{} equip {} glow {}{}", name, EffectsLine(worn), game == "pst" ? EffectText(itm->BuildGlowEffect(itm->WieldColor % 32).get()) : "-", Events());
		for (int h = -2; h < count; ++h) {
			if (!itm->GetExtHeader(h)) continue;
			std::array<ieWord, CHARGE_COUNTERS> charges {};
			for (auto& charge : charges) charge = ieWord(in.pick(0, 3));
			const std::string before = fmt::format("{}/{}/{}", charges[0], charges[1], charges[2]);
			const int peek = itm->UseCharge(charges, h, false);
			const int use = itm->UseCharge(charges, h, true);
			s.Line("{} {} charges {} {} {} {}/{}/{}", name, h, before, peek, use, charges[0], charges[1], charges[2]);
			// without effects if one is unknown
			const auto pro = itm->GetProjectile(who, h, Point(700, 900), 3, !Known(itm->GetExtHeader(h)->features));
			std::string hits;
			for (const auto& hit : itm->GetDamageOpcodesDetails(itm->GetExtHeader(h))) {
				hits += fmt::format(" {}:{}d{}+{}:{}", Utf8(hit.TypeName), hit.DiceThrown, hit.DiceSides, hit.DiceBonus, hit.Chance);
			}
			s.Line("{} {} pro {} range {} form {} {} tooltip{} draws {}{}", name, h, Text(pro->GetName()), pro->Range, pro->form, EffectsLine(pro->GetEffects()), hits.empty() ? " -" : hits, Draws(), Events());
		}
		for (int c = 1; c <= (third ? 11 : 21); ++c) {
			if (!third && (c > int(levelStats.size()) || levelStats[c - 1].empty())) continue;
			std::vector<int> kits = { 0 };
			const auto more = class2kits.find(c);
			if (more != class2kits.end()) kits.insert(kits.end(), more->second.ids.begin(), more->second.ids.end());
			who->BaseStats = clean;
			for (const int ability : { IE_STR, IE_DEX, IE_CON, IE_INT, IE_WIS, IE_CHR }) who->BaseStats[ability] = 18;
			who->BaseStats[IE_MC_FLAGS] = 0;
			who->BaseStats[IE_CLASS] = c;
			who->BaseStats[IE_LEVEL] = 1;
			if (third) {
				for (int i = 0; i < ISCLASSES; ++i) who->BaseStats[levelslotsiwd2[i]] = int(classesiwd2[i]) == c;
			}
			std::vector<int> answers;
			for (const int kit : kits) {
				for (int race = 1; race <= 7; ++race) {
					for (int align = 0; align < 9; ++align) {
						who->BaseStats[IE_KIT] = kit;
						who->BaseStats[IE_RACE] = race;
						who->BaseStats[IE_ALIGNMENT] = ((align / 3 + 1) << 4) + align % 3 + 1;
						who->Modified = who->BaseStats;
						answers.push_back((who->*Get(UsabilityOf()))(itm) == HCStrings::count);
					}
				}
			}
			s.Line("{} use {} {}/{} {:016x}", name, c, std::count(answers.begin(), answers.end(), 1), answers.size(), HashOf(answers));
		}
		for (int n = 0; n < 20; ++n) {
			who->BaseStats = clean;
			const Person person = MakePerson(in, who, n + int(number));
			who->BaseStats[IE_PROFICIENCYBASTARDSWORD + n] = n % 5;
			who->Modified = who->BaseStats;
			const HCStrings answer = who->Unusable(itm);
			s.Line("{} person {} class {} kit {:x} mc {:x} answer {} proficiency {} stars {} draws {}", name, n, person.classId, person.kit, person.flags,
			       answer == HCStrings::count ? -1 : int(answer), who->GetProficiency(itm->WeaProf), who->GetStars(itm->WeaProf), Draws());
		}
	}
}

static std::string StockLine(const Store& store)
{
	std::string text;
	for (const STOItem* item : store.items) {
		text += fmt::format(" {}*{}/{}/{}:{:x}:{}:{}:{}{}", Text(item->ItemResRef), item->Usages[0], item->Usages[1], item->Usages[2], item->Flags, item->AmountInStock,
				    item->InfiniteSupply, item->PurchasedAmount, item->triggers ? ":t" : "");
	}
	return fmt::format("{}/{} real {}", store.items.size(), store.Capacity, store.GetRealStockSize()) + text;
}

// Stores of gemrb/tests/resources/formats/sto: v0 with the rules of bg1 (Inputs 609), v1 with bg2 (6091), v9 with how (6092) and with iwd2 (6093), v11 with pst (6094).
// Their items are not in the repository, so the names of the first two are first replaced by WNONAME (a copy of WRING without an identified name, which a store leaves out)
// and WWAND. Line "loaded" is the stock after it.
// Then six rounds. Each draws: type 0 to 5, flags 0 to 0x1fff, capacity 0 to 6, lore 0 to 60, categories, 0 to 5 of them, each the type of the item 0 to 17. Line "round".
// Each has 60 steps with one party member at 600,900, who begins the round without items. A step draws the way 0 to 7 and a number 0 to 40:
//   0 to 2 give     the member an item as in DrawItem for the backpack
//   3 sell          from the slot of the backpack "number" % 16: not if the store is full, else it is removed, and added to the store if it can be sold again
//   4 buy, 5 steal  the item "number" % size of the stock, with 1 + "number" / 14 pieces (1 when stealing). It goes when none is left
//   6 identify, recharge   the item in the slot, "number" % 16 of the backpack
//   7 condition     the item "number" % size gets a trigger, !True() if "number" is odd, else True(). Before v9 (how, iwd2) it stays, as only PST and GemRB have it
// "number way n = answer; what the store accepts of the item of slot "number" % 16 and of its own item, as hexadecimal flags; stock; count of the item 14 (WWAND) in the store;
//  weight and size of the inventory; draws".
static void StoreSteps(VectorFile& file, const std::string& game, const std::string& name, uint64_t seed)
{
	Map* map = GameWorld(game, seed);
	Actor* who = AddMember(map, Point(600, 900));
	core->GetGame()->SelectActor(who, true, SELECT_QUIET);
	Events();
	Inputs in { seed };
	Section s(file, "store " + name + " in " + game);
	std::string bytes = ReadAll(RepoPath(formats + "sto/" + name + ".sto"));
	uint32_t offset = 0;
	uint32_t count = 0;
	memcpy(&offset, bytes.data() + 0x34, 4);
	memcpy(&count, bytes.data() + 0x38, 4);
	if (count < 2) Fail(__LINE__);
	const size_t size = name == "v11" ? 88 : 28;
	bytes.replace(offset, 8, std::string("WNONAME\0", 8));
	bytes.replace(offset + size, 8, std::string("WWAND\0\0\0", 8));
	const auto store = LoadStore(bytes);
	s.Line("loaded {}", StockLine(*store));
	Inventory& inventory = who->inventory;
	const int first = Inventory::GetInventorySlot();
	for (int round = 0; round < 6; ++round) {
		store->Type = StoreType(in.pick(0, 5));
		store->Flags = StoreActionFlags(in.pick(0, 0x1fff));
		store->Capacity = ieWord(in.pick(0, 6));
		store->Lore = in.pick(0, 60);
		const int categories = in.pick(0, 5);
		store->purchased_categories.clear();
		std::string text;
		for (int i = 0; i < categories; ++i) {
			store->purchased_categories.push_back(gamedata->GetItem(ResRef(worldItems[in.pick(0, 17)]), true)->ItemType);
			text += fmt::format(" {}", store->purchased_categories.back());
		}
		for (int i = first; i < inventory.GetSlotCount() && inventory.InBackpack(i); ++i) delete inventory.RemoveItem(i);
		s.Line("round {} type {} flags {:x} capacity {} lore {} categories{}", round, int(store->Type), uint32_t(store->Flags), store->Capacity, store->Lore, text);
		for (int n = 0; n < 60; ++n) {
			const int way = in.pick(0, 7);
			const int number = in.pick(0, 40);
			std::string answer = "-";
			const int slot = first + number % 16;
			const bool inside = slot < inventory.GetSlotCount() && inventory.InBackpack(slot);
			CREItem* own = inside ? inventory.GetSlotItem(slot) : nullptr;
			STOItem* item = store->GetRealStockSize() > 0 ? store->GetItem(number % store->GetRealStockSize(), true) : nullptr;
			if (way < 3) {
				CREItem* given = DrawItem(in);
				const int result = inventory.AddSlotItem(given, SLOT_ONLYINVENTORY);
				answer = fmt::format("{}", result);
				if (result != ASI_SUCCESS) delete given;
			} else if (way == 3 && own) {
				if (store->Capacity && store->Capacity <= store->GetRealStockSize()) {
					answer = "full";
				} else {
					own = inventory.RemoveItem(slot);
					answer = "gone";
					if (!own->Expired && own->Flags & IE_INV_ITEM_RESELLABLE) {
						own->Flags &= ~IE_INV_ITEM_SELECTED;
						store->AddItem(own);
						answer = "sold";
					}
					delete own;
					own = nullptr;
				}
			} else if ((way == 4 || way == 5) && item) {
				item->PurchasedAmount = way == 5 ? 1 : ieWord(1 + number / 14);
				answer = fmt::format("{}", inventory.AddStoreItem(item, way == 5 ? StoreActionType::Steal : StoreActionType::BuySell));
				answer += fmt::format(" left {}", item->PurchasedAmount);
				if (!item->PurchasedAmount && !item->AmountInStock) {
					store->RemoveItem(item);
					delete item;
					item = nullptr;
				} else {
					item->PurchasedAmount = 0;
				}
			} else if (way == 6 && own) {
				store->IdentifyItem(own);
				store->RechargeItem(own);
				answer = ItemLine(own);
			} else if (way == 7 && item) {
				auto condition = MakeHolder<Condition>();
				condition->triggers.push_back(GenerateTrigger(number % 2 ? "!True()" : "True()"));
				if (!condition->triggers[0]) Fail(__LINE__);
				item->triggers = std::move(condition);
				store->HasTriggers = true;
			}
			const auto accepts = [&](const ResRef& ref, ieDword flags, bool pc) {
				const Item* itm = gamedata->GetItem(ref, true);
				return itm ? fmt::format("{:x}", uint32_t(store->AcceptableItemType(itm->ItemType, flags, pc))) : std::string("-");
			};
			const CREItem* now = inside ? inventory.GetSlotItem(slot) : nullptr;
			s.Line("{} {} {} = {}; {} {} {}; {} count {} weight {} {} draws {}{}", n, way, number, answer, ItemLine(now), now ? accepts(now->ItemResRef, now->Flags, true) : "-",
			       item ? accepts(item->ItemResRef, item->Flags, false) : "-", StockLine(*store), store->CountItems(ResRef("WWAND")), inventory.GetWeight(),
			       Counted(inventory, ResRef()), Draws(), Events());
		}
	}
}

// ---- spells (T610, T611) ----

static const std::vector<const char*> worldSpells = { "WMAGIC1", "WMAGIC2", "WMAGIC3", "WPRAY1", "WPRAY2", "WINNATE", "WSONG", "WPOINT", "SPWI101", "SPWI102", "SPPR101", "SPIN101" };

static std::string BookLine(const Spellbook& book, const std::vector<std::vector<Holder<CRESpellMemorization>>>& pages)
{
	std::string text;
	for (size_t type = 0; type < pages.size(); ++type) {
		for (const auto& page : pages[type]) {
			if (!page || (page->knownSpells.empty() && page->memorizedSpells.empty() && !page->SlotCount && !page->SlotCountWithBonus)) continue;
			text += fmt::format("{}{}.{}:{}/{}:", text.empty() ? "" : " ", type, page->Level, page->SlotCount, page->SlotCountWithBonus);
			for (const auto& spell : page->knownSpells) text += fmt::format("{},", spell->SpellResRef);
			text += "+";
			for (const auto& spell : page->memorizedSpells) text += fmt::format("{}{},", spell->SpellResRef, spell->Flags ? "" : "-");
		}
	}
	return fmt::format("{} pages {} known {} memorized {}", text.empty() ? "-" : text, book.GetTotalPageCount(), book.GetTotalKnownSpellsCount(), book.GetTotalMemorizedSpellsCount());
}

OPEN(PagesOf, &Spellbook::spells, std::vector<std::vector<Holder<CRESpellMemorization>>> Spellbook::*);

// Books that begin with three levels of two slots for every type of page. Inputs 610 for bg1, 6101 for bg2, 6102 for how, 6103 for iwd2, 6104 for pst. Spells are numbers of WMAGIC1 to 3, WPRAY1 and 2, WINNATE, WSONG, WPOINT and
// SPWI101, SPWI102, SPPR101, SPIN101, which are copies of WMAGIC1, WMAGIC2, WPRAY1 and WINNATE. The first line has the number of types and what GetSpellLevelCount says of each.
// 2000 steps, each draws the step 0 to 15, a spell 0 to 11, a type (0 to the last), a level 0 to 3, a number 0 to 5 and a flag 0 to 1:
//   0 to 2 learn    the spell with the memo flag "number" % 4, the class mask 1 << type for IWD2 (else 0), kit 0, level -1 (or with flag "level" % 3 for IWD2)
//   3 slots         sets the number of slots of the page to "number", with flag also those with bonus          4 bonus  of the ability 12 + 2 * "number" for the type
//   5 and 6 memorize the known spell "number" of the page, with flag as usable          7 cast   the spell: HaveSpell, which uses it up with flag
//   8 unmemorize    the spell "number" of the page       9 unmemorize  by name, only used up with flag       10 remove  all of the name, with flag only the known ones
//   11 charge       the first uncharged spell of the type, or with flag all          12 deplete  the highest spell of the type
//   13 bonus        is cleared (if "number" is 0, with flag the memory of a sorcerer is made for the type instead)
//   14 remove       the known spell "number" of the page         15 cast  the spell with the number 1101, 2101, 3101, 2102, 1101 or 4101
// "number step spell type level number flag = answer book", numbers for the type and level: known, memorized (all and real), slots; and for the spell: known, the first uncharged one.
// Then "| list" with the entries of the action bar for all types: name:level:type:count:slot:header:target:range:projectile:time.
static void SpellSteps(VectorFile& file, const std::string& game, uint64_t seed)
{
	GameWorld(game, seed);
	Inputs in { seed };
	Section s(file, "spell books in " + game);
	Spellbook book;
	const auto& pages = book.*Get(PagesOf());
	const int types = int(pages.size());
	const bool third = book.IsIWDSpellBook();
	for (int i = 0; i < types; ++i) {
		for (int level = 0; level < 3; ++level) {
			book.SetMemorizableSpellsCount(2, i, level, false);
			book.SetMemorizableSpellsCount(2, i, level, true);
		}
	}
	std::string levels;
	for (int i = 0; i < types; ++i) levels += fmt::format(" {}", book.GetSpellLevelCount(i));
	s.Line("types {}{}", types, levels);
	for (int n = 0; n < 2000; ++n) {
		const int step = in.pick(0, 15);
		const ResRef name(worldSpells[in.pick(0, int(worldSpells.size()) - 1)]);
		const int type = in.pick(0, types - 1);
		const int level = in.pick(0, 3);
		const int number = in.pick(0, 5);
		const bool flag = in.pick(0, 1);
		const bool page = level < int(book.GetSpellLevelCount(type));
		std::string answer = "-";
		if (step < 3) {
			const Spell* spell = gamedata->GetSpell(name, true);
			if (!spell) Fail(__LINE__);
			answer = fmt::format("{}", book.LearnSpell(spell, number % 4, third ? 1 << type : 0, 0, third && flag ? level % 3 : -1));
		} else if (step == 3 && page) {
			book.SetMemorizableSpellsCount(number, type, level, false);
			if (flag) book.SetMemorizableSpellsCount(number, type, level, true);
		} else if (step == 4) {
			book.BonusSpells(type, 12 + 2 * number);
		} else if ((step == 5 || step == 6) && page) {
			const auto known = book.GetKnownSpell(type, level, number);
			if (known) answer = fmt::format("{}", int(book.MemorizeSpell(known, flag)));
		} else if (step == 7) {
			answer = fmt::format("{}", int(book.HaveSpell(name, flag ? HS_DEPLETE : 0)));
		} else if (step == 8 && page) {
			const auto spell = book.GetMemorizedSpell(type, level, number);
			if (spell) answer = fmt::format("{}", int(book.UnmemorizeSpell(spell)));
		} else if (step == 9) {
			answer = fmt::format("{}", int(book.UnmemorizeSpell(name, flag)));
		} else if (step == 10) {
			book.RemoveSpell(name, flag);
		} else if (step == 11) {
			const auto spell = book.FindUnchargedSpell(type);
			if (flag) {
				book.ChargeAllSpells();
			} else if (spell) {
				answer = fmt::format("{}", int(book.ChargeSpell(spell)));
			}
		} else if (step == 12) {
			answer = fmt::format("{}", int(book.DepleteSpell(type)));
		} else if (step == 13) {
			if (!number && flag) {
				book.CreateSorcererMemory(type);
			} else if (!number) {
				book.ClearBonus();
			}
		} else if (step == 14 && page) {
			const auto known = book.GetKnownSpell(type, level, number);
			if (known) answer = fmt::format("{}", int(book.RemoveSpell(known.get())));
		} else if (step == 15) {
			static const std::array<int, 6> ids { 1101, 2101, 3101, 2102, 1101, 4101 };
			answer = fmt::format("{} {}", int(book.KnowSpell(ids[number])), int(book.HaveSpell(ids[number], flag ? HS_DEPLETE : 0)));
		}
		std::string list;
		SpellExtHeader entry;
		for (int i = 0; book.GetSpellInfo(entry, (1 << types) - 1, i); ++i) {
			list += fmt::format(" {}:{}:{}:{}:{}:{}:{}:{}:{}:{}", entry.spellName, entry.level, entry.type, entry.count, entry.slot, entry.headerindex, entry.Target, entry.Range, entry.Projectile, entry.CastingTime);
		}
		const auto uncharged = book.FindUnchargedSpell(type);
		s.Line("{} {} {} {} {} {} {} = {} {}; {} {} {} {} {}; {} {} {} | list{}", n, step, name, type, level, number, int(flag), answer, BookLine(book, pages),
		       page ? book.GetKnownSpellsCount(type, level) : 0, page ? book.GetMemorizedSpellsCount(type, level, false) : 0, page ? book.GetMemorizedSpellsCount(type, level, true) : 0,
		       page ? book.GetMemorizableSpellsCount(type, level, false) : 0, page ? book.GetMemorizableSpellsCount(type, level, true) : 0,
		       int(book.KnowSpell(name)), book.CountSpells(name, type, 0), uncharged ? Text(uncharged->SpellResRef) : "-", list.empty() ? " -" : list);
	}
}

// The spells above, and those of gemrb/tests/resources/formats/spl: V1 and SIMPLE, for iwd2 IWD2. Inputs 611 for bg1, 6111 for bg2, 6112 for how, 6113 for iwd2, 6114 for pst.
//   "name level": for each caster level 0 to 20: header (-1 is none), and if there is one: range of the header, projectile to 700,900 with range, form and effects, draws, events
//     Only "opcode" follows, and there is no line "time", if an opcode is above 511.
//   "name distance": for the member at 600,900, with class 1 to 11 one after another and level 9 (GetCastingDistance), and if it has damage or taming opcodes (-1 with an opcode above 511)
//   "name glow": the sound and the effect for the lengths 1, 3, 4 and 60 ticks with each sex 1 to 4, in a book with the direction of the member
//   "name time": the length of a cast by the member for IE_MENTALSPEED -3 to 12, with all events of the first
//   "special": number of the row, name, flags of splspec.2da, then what CheckSpecialSpell says to a member who is silenced and to one who is not
//   for iwd2 "book": a row of listspll, listinnt, listdomn, listsong or listshap: the type of page and level that FindSpellType gives for each class mask 1 << 0 to 1 << 6
static void SpellAnswers(VectorFile& file, const std::string& game, uint64_t seed)
{
	Map* map = GameWorld(game, seed);
	Actor* who = AddMember(map, Point(600, 900));
	const Actor::stats_t clean = who->BaseStats;
	Events();
	Section s(file, "spells in " + game);
	const bool third = game == "iwd2";
	std::vector<std::string> names(worldSpells.begin(), worldSpells.end());
	if (third) {
		names.emplace_back("IWD2");
	} else {
		names.emplace_back("V1");
		names.emplace_back("SIMPLE");
	}
	for (const auto& name : names) {
		// a copy, as GetEffectBlock changes it
		const Spell* original = gamedata->GetSpell(ResRef(name), true);
		if (!original) Fail(__LINE__);
		Spell copy(*original);
		Spell* spell = &copy;
		for (int level = 0; level <= 20; ++level) {
			const int index = spell->GetHeaderIndexFromLevel(level);
			const SPLExtHeader* header = index < 0 ? nullptr : spell->GetExtHeader(index);
			if (!header) {
				s.Line("{} {} -1", name, level);
				continue;
			}
			if (!Known(header->features)) {
				s.Line("{} {} {} range {} opcode", name, level, index, header->Range);
				continue;
			}
			const auto pro = spell->GetProjectile(who, index, level, Point(700, 900));
			s.Line("{} {} {} range {} pro {} {} {} {} draws {}{}", name, level, index, header->Range, Text(pro->GetName()), pro->Range, pro->form, EffectsLine(pro->GetEffects()), Draws(), Events());
		}
		const bool known = std::all_of(spell->ext_headers.begin(), spell->ext_headers.end(), [](const SPLExtHeader& header) { return Known(header.features); });
		std::string distances;
		for (int c = 1; c <= 11; ++c) {
			if (!third && (c > int(levelStats.size()) || levelStats[c - 1].empty())) continue;
			who->BaseStats = clean;
			who->BaseStats[IE_MC_FLAGS] = 0;
			who->BaseStats[IE_CLASS] = c;
			for (const int stat : { IE_LEVEL, IE_LEVEL2, IE_LEVEL3 }) who->BaseStats[stat] = 9;
			if (third) {
				for (int i = 0; i < ISCLASSES; ++i) who->BaseStats[levelslotsiwd2[i]] = int(classesiwd2[i]) == c ? 9 : 0;
			}
			who->Modified = who->BaseStats;
			distances += fmt::format(" {}:{}:{}", c, who->GetCasterLevel(spell->SpellType), spell->GetCastingDistance(who));
		}
		s.Line("{} distance{} damage {} taming {}", name, distances, int(spell->ContainsDamageOpcode()), known ? int(spell->ContainsTamingOpcode()) : -1);
		for (const int length : { 1, 3, 4, 60 }) {
			for (int sex = 1; sex <= 4; ++sex) {
				EffectQueue queue;
				queue.SetOwner(who);
				spell->AddCastingGlow(&queue, length, sex);
				s.Line("{} glow {} {} {}{}", name, length, sex, EffectsLine(queue), Events());
			}
		}
		if (!known || !Known(spell->casting_features)) continue;
		std::string times;
		std::string events;
		for (int speed = -3; speed <= 12; ++speed) {
			who->Modified = who->BaseStats;
			who->Modified[IE_MENTALSPEED] = speed;
			who->SetSpellResRef(ResRef(name));
			times += fmt::format(" {}", who->CastSpell(who, false, false, true, 5));
			if (speed == -3) events = Events();
			Events();
		}
		s.Line("{} time{} draws {}{}", name, times, Draws(), events);
	}
	who->BaseStats = clean;
	who->Modified = clean;
	gamedata->GetSpecialSpell(ResRef("X"));
	const auto& special = gamedata->GetSpecialSpells();
	for (size_t i = 0; i < special.size(); ++i) {
		who->Modified[IE_STATE_ID] = STATE_SILENCED;
		const int silenced = gamedata->CheckSpecialSpell(special[i].resref, who);
		who->Modified[IE_STATE_ID] = 0;
		s.Line("special {} {} {} {} {} {} {}", i, special[i].resref, gamedata->GetSpecialSpell(special[i].resref), special[i].amount, special[i].bonus_limit, silenced, gamedata->CheckSpecialSpell(special[i].resref, who));
	}
	if (!third) return;
	const auto importer = GetImporter<ActorMgr>(IE_CRE_CLASS_ID);
	for (const char* table : { "listspll", "listinnt", "listdomn", "listsong", "listshap" }) {
		const AutoTable rows = gamedata->LoadTable(ResRef(table), true);
		if (!rows) continue;
		for (TableMgr::index_t row = 0; row < rows->GetRowCount(); ++row) {
			const ResRef name(rows->QueryField(row, rows->GetColumnCount(row) - 1));
			std::string text;
			for (int i = 0; i < 7; ++i) {
				ieWord level = 0;
				const int type = importer->FindSpellType(name, level, 1 << i, 0x8000);
				text += fmt::format(" {}:{}", type, level);
			}
			s.Line("book {} {}{}", table, name, text);
		}
	}
}


// ---- animations (T613 to T615) ----

static std::string Lower(std::string text);

// The files of the animations are not in the repository. While this is on, every name that is not empty has 256 cycles of three frames, and a cycle knows where it comes from.
static bool everyAnimation = false;
static std::map<const Animation*, std::pair<ResRef, int>> animationNames;
static std::vector<Holder<Animation>> madeAnimations;

namespace GemRB {

Factory::object_t GameData::GetFactoryResource(const ResRef& name, SClass_ID type, bool silent)
{
	if (!everyAnimation || type != IE_BAM_CLASS_ID || name.IsEmpty()) {
		const auto object = Original<Factory::object_t (*)(GameData*, const ResRef&, SClass_ID, bool)>("_ZN5GemRB8GameData18GetFactoryResourceERKNS_15FixedSizeStringILm8EXadL_Z11strncasecmpEEEEmb")(this, name, type, silent);
		if (showsPictures && object && type == IE_BAM_CLASS_ID) {
			const auto bam = std::static_pointer_cast<AnimationFactory>(object);
			for (AnimationFactory::index_t i = 0; i < bam->GetFrameCount(); ++i) spriteNames[bam->GetFrameWithoutCycle(i).get()] = fmt::format("{}:{}", Lower(Text(name)), i);
		}
		return object;
	}
	static ResRefMap<Factory::object_t> known;
	auto& found = known[name];
	if (!found) {
		static const auto carot = std::static_pointer_cast<AnimationFactory>(Original<Factory::object_t (*)(GameData*, const ResRef&, SClass_ID, bool)>("_ZN5GemRB8GameData18GetFactoryResourceERKNS_15FixedSizeStringILm8EXadL_Z11strncasecmpEEEEmb")(this, ResRef("carot"), type, silent));
		const auto frame = carot->GetFrameWithoutCycle(0);
		found = std::make_shared<AnimationFactory>(name, std::vector<Holder<Sprite2D>> { frame }, std::vector<AnimationFactory::CycleEntry>(256, { 3, 0 }), std::vector<Animation::index_t> { 0, 0, 0 });
	}
	return found;
}

// It puts copies in place of the pictures, which get their names. They stay, so that no other one has the same address later.
void Animation::MirrorAnimation(BlitFlags flags)
{
	std::vector<std::string> names;
	if (showsPictures) {
		for (index_t i = 0; i < GetFrameCount(); ++i) names.push_back(spriteNames[GetFrame(i).get()]);
	}
	Original<void (*)(Animation*, BlitFlags)>("_ZN5GemRB9Animation15MirrorAnimationENS_9BlitFlagsE")(this, flags);
	static std::vector<Holder<Sprite2D>> copies;
	for (size_t i = 0; i < names.size(); ++i) {
		copies.push_back(GetFrame(index_t(i)));
		spriteNames[copies.back().get()] = names[i];
	}
}

Holder<Animation> AnimationFactory::GetCycle(index_t cycle) const noexcept
{
	static const auto original = Original<Holder<Animation> (*)(const AnimationFactory*, index_t)>("_ZNK5GemRB16AnimationFactory8GetCycleEt");
	auto animation = original(this, cycle);
	if (everyAnimation && animation) {
		animationNames[animation.get()] = { resRef, cycle };
		madeAnimations.push_back(animation);
	}
	return animation;
}

}

// name:cycle with "m" for mirrored, "r" for played backwards, "o" for once and the frame if it is not 0; "-" for a part without a file
static std::string PartsLine(const CharAnimations::PartAnim* parts)
{
	if (!parts) return "none";
	std::string text;
	for (const auto& part : *parts) {
		if (!text.empty()) text += "+";
		if (!part) {
			text += "-";
			continue;
		}
		const auto& name = animationNames.at(part.get());
		text += name.first.c_str();
		text += ":" + std::to_string(name.second);
		if (part->GetFrame(0)->renderFlags & BlitFlags::MIRRORX) text += "m";
		if (part->playReversed) text += "r";
		if (bool(part->flags & Animation::Flags::Once)) text += "o";
		if (part->GetCurrentFrameIndex()) text += std::to_string(part->GetCurrentFrameIndex());
	}
	return text.empty() ? "empty" : text;
}

// The parts of a stance, "stop" where C++ ends the program, as this type of animation does not have the stance.
static std::string StanceLine(CharAnimations& avatar, uint8_t stance, orient_t orient, bool shadow)
{
	static jmp_buf place;
	if (setjmp(place)) {
		afterError = nullptr;
		return "stop";
	}
	afterError = &place;
	const auto* parts = shadow ? avatar.GetShadowAnimation(stance, orient) : avatar.GetAnimation(stance, orient);
	afterError = nullptr;
	return PartsLine(parts);
}

// For each row of avatars.2da in the order of the ids. An id below the first one is not asked for, as C++ reads in front of its table then.
// "id prefixes type circle size blood flags walk run bestiary palette sound*count parts z-order = files; hash; draws", as fragments take a random cycle.
// "z-order" is the hash of the numbers of all 16 orientations, 0 if there is none. "files" are those of the stances 0 to 18 for the orientation 3, armor 0, a weapon of one hand.
// "hash" is over the texts of all combinations, in this order: armor 0 to 3, weapon type 0 to 2 (one hand, two hands, two weapons), stance 0 to 18, orientation 0 to 15.
// Each text is the parts as in StanceLine and PartsLine, then "/<next stance>/<switches at the end>/<shadow>;". The missile type is the weapon type, the weapon is "S1", the shield or second weapon "D1",
// the helmet "H1". One object is used for all stances and orientations of a weapon type, so pairs of orientations share what was asked first.
static void Avatars(VectorFile& file, const std::string& game)
{
	alarm(200);
	GameWorld(game, 613);
	Section s(file, "avatars of " + game);
	everyAnimation = true;
	const size_t count = CharAnimations::GetAvatarsCount();
	for (size_t row = 0; row < count; ++row) {
		const AvatarStruct& avatar = CharAnimations::GetAvatarStruct(row);
		const unsigned int id = avatar.AnimID;
		std::string files;
		uint64_t hash = FNV_START;
		CharAnimations shown(id, 0);
		uint64_t order = 0;
		for (uint8_t orient = 0; orient < MAX_ORIENT; ++orient) {
			const int* numbers = shown.GetZOrder(orient);
			if (!numbers) continue;
			if (!order) order = FNV_START;
			for (int i = 0; i < std::min(shown.GetTotalPartCount(), 4); ++i) order = Fnv(order, Number(uint32_t(numbers[i])));
		}
		// armors with the same prefix have the same texts
		std::map<ResRef, std::string> known;
		for (int armor = 0; armor < 4; ++armor) {
			std::string& texts = known[avatar.Prefixes[armor]];
			const bool again = !texts.empty();
			for (int weapon = 0; weapon < 3 && !again; ++weapon) {
				CharAnimations person(id, armor);
				person.SetRangedType(weapon);
				person.SetWeaponType(uint8_t(weapon));
				person.SetWeaponRef(AnimRef("S1"));
				person.SetOffhandRef(AnimRef("D1"));
				person.SetHelmetRef(AnimRef("H1"));
				for (uint8_t stance = 0; stance < MAX_ANIMS; ++stance) {
					for (uint8_t orient = 0; orient < MAX_ORIENT; ++orient) {
						const std::string text = StanceLine(person, stance, orient_t(orient), false);
						const std::string shadow = StanceLine(person, stance, orient_t(orient), true);
						if (!armor && !weapon && orient == 3) files += " " + text;
						texts += text + "/" + std::to_string(person.nextStanceID) + "/" + (person.autoSwitchOnEnd ? "1" : "0") + "/" + shadow + ";";
					}
				}
				animationNames.clear();
				madeAnimations.clear();
			}
			hash = Fnv(hash, texts);
		}
		s.Line("{:x} {},{},{},{} {} {} {} {} {:x} {} {} {} {} {}*{} {} {:016x} ={}; {:016x} draws {}", id, Text(avatar.Prefixes[0]), Text(avatar.Prefixes[1]), Text(avatar.Prefixes[2]), Text(avatar.Prefixes[3]),
		       avatar.AnimationType, avatar.CircleSize, avatar.Size ? std::string(1, avatar.Size) : "-", int(avatar.BloodColor), avatar.Flags, avatar.WalkScale, avatar.RunScale, avatar.Bestiary,
		       Text(avatar.PaletteType), Text(avatar.WalkSound), avatar.WalkSoundCount, shown.GetTotalPartCount(), order, files, hash, Draws());
	}
}

static uint64_t PaletteHash(const Holder<Palette>& palette)
{
	uint64_t hash = FNV_START;
	if (!palette) return 0;
	for (int i = 0; i < 256; ++i) hash = Fnv(hash, Number(palette->GetColorAt(uint8_t(i)).Packed()));
	return hash;
}

static RGBModifier DrawModifier(Inputs& in)
{
	RGBModifier mod;
	mod.type = RGBModifier::Type(in.pick(0, 3));
	mod.speed = in.pick(0, 12);
	mod.phase = in.pick(0, 20);
	mod.locked = in.pick(0, 1);
	const int r = in.pick(0, 255);
	const int g = in.pick(0, 255);
	const int b = in.pick(0, 255);
	mod.rgb = Color(uint8_t(r), uint8_t(g), uint8_t(b), 0);
	return mod;
}

// Inputs 614 for bg2, 6141 for pst. The palettes of the parts are at first that of the frame of carot.bam, as every file has only this frame.
// 60 times: the row of avatars.2da is drawn from all, the seven colors 0 to 255 (for pst the seventh, which is their number, 0 to 7). Weapon S1, shield D1, helmet H1, one hand.
// Then the change of all colors as DrawModifier says (type 0 to 3, speed 0 to 12, phase 0 to 20, locked 0 to 1, r, g and b 0 to 255), used only if a next pick(0,3) is 0,
// and 0 to 4 changes of a place: number 0 to 63, then the change. The stance awake (1) with orientation 0 is asked for, and the colors are set.
// Then 25 steps, in which the clock advances by 33 ms and PulseRGBModifiers is called. In step 12 CheckColorMod is called first.
// "case step": for each of the eight places whose palette is there "place:hash" and "/hash" of the changed one, over the 256 colors as rgba; then type:phase of the change of all.
static void PaletteSteps(VectorFile& file, const std::string& game, uint64_t seed)
{
	GameWorld(game, seed);
	Inputs in { seed };
	Section s(file, "palettes of " + game);
	everyAnimation = true;
	for (int n = 0; n < 60; ++n) {
		const int row = in.pick(0, int(CharAnimations::GetAvatarsCount()) - 1);
		CharAnimations avatar(CharAnimations::GetAvatarStruct(row).AnimID, 0);
		std::array<ieDword, 7> colors {};
		for (size_t i = 0; i < colors.size(); ++i) colors[i] = in.pick(0, i == 6 && game == "pst" ? 7 : 255);
		avatar.SetWeaponRef(AnimRef("S1"));
		avatar.SetOffhandRef(AnimRef("D1"));
		avatar.SetHelmetRef(AnimRef("H1"));
		const RGBModifier all = DrawModifier(in);
		if (!in.pick(0, 3)) avatar.GlobalColorMod = all;
		const int places = in.pick(0, 4);
		for (int i = 0; i < places; ++i) {
			const int place = in.pick(0, 63);
			avatar.ColorMods[place] = DrawModifier(in);
		}
		avatar.lastModUpdate = GetMilliseconds();
		avatar.GetAnimation(IE_ANI_AWAKE, S);
		avatar.SetColors(colors.data());
		for (int step = 0; step < 25; ++step) {
			worldClock += FRAME_MS;
			if (step == 12) avatar.CheckColorMod();
			avatar.PulseRGBModifiers();
			std::string text;
			for (const PaletteType i : EnumIterator<PaletteType>()) {
				if (avatar.PartPalettes[i]) text += fmt::format(" {}:{:016x}", int(i), PaletteHash(avatar.PartPalettes[i]));
				if (avatar.ModPartPalettes[i]) text += fmt::format("/{:016x}", PaletteHash(avatar.ModPartPalettes[i]));
			}
			s.Line("{} {} row {} type {}{} all {}:{}", n, step, row, avatar.GetAnimType(), text, int(avatar.GlobalColorMod.type), avatar.GlobalColorMod.phase);
		}
	}
}

// phase, phase of the sound, orientation, delay, frame of the hold phase and of the current one, alpha, flags of the sequence, hash of the palette
static std::string CellLine(const ScriptedAnimation& cell)
{
	const auto now = cell.Phase < P_ONSET || cell.Phase > P_RELEASE ? nullptr : cell.anims[cell.Phase * MAX_ORIENT + cell.Orientation];
	return fmt::format("{} {} {} {} {} {}{} {} {:x} {:x} {:016x}", cell.Phase, cell.SoundPhase, int(cell.Orientation), cell.Delay, cell.GetCurrentFrame(),
			   now ? int(now->GetCurrentFrameIndex()) : -1, now && now->GetFrame(0) && now->GetFrame(0)->renderFlags & BlitFlags::MIRRORX ? "m" : "", int(cell.Tint.a),
			   cell.SequenceFlags, cell.Transparency, PaletteHash(cell.palette));
}

// Inputs 615. 240 times one animation, in turn from a BAM and from a VVC. The BAM files are made: CYCLES01 to CYCLES16 have 1 to 16 cycles, cycle i with i % 4 + 2 frames,
// all with the frame of carot.bam, and CYCLES17 has 4 cycles of which the third is empty.
// Draws: the file 1 to 17. For a VVC then: the flags of drawing 0x10 (mirrored), 0x20 and 8 each if pick(0,3) is 0; the sequence flags 8 | loop (0 to 1) | freeze
// (0x80000000, if pick(0,7) is 0) | light spot (2, if pick(0,7) is 0); x and y offset -20 to 20, frame rate 0 to 40, number of orientations of 0, 1, 5, 9 and 16, orientation 0 to 15,
// the flag for a fixed face (8, if pick(0,3) is 0), z offset -5 to 30, light 10 to 30 (both sizes) and 0 to 255, duration -1 to 40, the first, hold and release sequence 0 to 4 each,
// and with pick(0,1) each the sounds ONSET, HOLD and RELEASE. For a BAM: "gettwin" 0 to 2 (0 if the file is above 6), and the same three sounds, set with SetSound.
// Then for both: delay 0 to 6 (SetDelay), default duration 0 to 30 (SetDefaultDuration with the time of the game), once 0 to 1 (PlayOnce), gradient 0 to 9 (SetPalette if below 3),
// fade -1 to 60 (SetFade(200, fade) if above 0), owned 0 to 1, a change of the palette as DrawModifier (AlterPalette) if pick(0,3) is 0.
// Line "n made": orientations, flags for the orientation, duration, offsets, GetSequenceDuration(15), if it has a twin.
// Then steps until it ends, at most 60: the clock advances 33 ms, the game one tick; in step 20 an owned one becomes inactive. "n step ended cell", " twin " and the one of the twin, events.
static void Cells(VectorFile& file)
{
	StartWorld(615);
	DemoArea();
	Inputs in { 615 };
	Section s(file, "scripted animations");
	const auto carot = gamedata->GetFactoryResourceAs<AnimationFactory>(ResRef("carot"), IE_BAM_CLASS_ID);
	for (int i = 1; i <= 17; ++i) {
		std::vector<AnimationFactory::CycleEntry> cycles;
		for (int c = 0; c < (i == 17 ? 4 : i); ++c) cycles.push_back({ Animation::index_t(i == 17 && c == 2 ? 0 : c % 4 + 2), 0 });
		gamedata->AddFactoryResource<AnimationFactory>(ResRef(fmt::format("CYCLES{:02}", i)), std::vector<Holder<Sprite2D>> { carot->GetFrameWithoutCycle(0) }, std::move(cycles), std::vector<Animation::index_t>(5, 0));
	}
	Game* game = core->GetGame();
	for (int n = 0; n < 240; ++n) {
		const int number = in.pick(1, 17);
		const ResRef name(fmt::format("CYCLES{:02}", number));
		std::unique_ptr<ScriptedAnimation> cell;
		static const std::array<const char*, 3> soundNames { "ONSET", "HOLD", "RELEASE" };
		if (n % 2) {
			std::string bytes = "VVC V1.0" + std::string(0x1ec, '\0');
			const auto put = [&bytes](size_t at, uint32_t value) { bytes = Patched(bytes, at, value); };
			bytes.replace(8, 8, std::string(name.c_str(), 8));
			uint32_t drawing = 0;
			for (const int flag : { 0x10, 0x20, 8 }) {
				if (!in.pick(0, 3)) drawing |= flag;
			}
			put(0x18, drawing);
			uint32_t sequence = 8 | in.pick(0, 1);
			if (!in.pick(0, 7)) sequence |= 0x80000000;
			if (!in.pick(0, 7)) sequence |= 2;
			put(0x20, sequence);
			put(0x28, in.pick(-20, 20));
			put(0x2c, in.pick(-20, 20));
			put(0x34, in.pick(0, 40));
			static const std::array<int, 5> orientations { 0, 1, 5, 9, 16 };
			put(0x38, orientations[in.pick(0, 4)]);
			put(0x3c, in.pick(0, 15));
			put(0x40, in.pick(0, 3) ? 0 : 8);
			put(0x4c, in.pick(-5, 30));
			const int size = in.pick(10, 30);
			put(0x50, size);
			put(0x54, size);
			put(0x58, in.pick(0, 255));
			put(0x5c, in.pick(-1, 40));
			for (const size_t at : { 0x68, 0x6c, 0x90 }) put(at, in.pick(0, 4));
			const std::array<size_t, 3> places { 0x78, 0x80, 0x94 };
			for (int i = 0; i < 3; ++i) {
				if (in.pick(0, 1)) bytes.replace(places[i], strlen(soundNames[i]), soundNames[i]);
			}
			cell = std::make_unique<ScriptedAnimation>(Memory(bytes).release());
		} else {
			const int twin = in.pick(0, 2);
			cell = std::make_unique<ScriptedAnimation>();
			cell->LoadAnimationFactory(*gamedata->GetFactoryResourceAs<AnimationFactory>(name, IE_BAM_CLASS_ID), number > 6 ? 0 : twin);
			for (int i = 0; i < 3; ++i) {
				if (in.pick(0, 1)) cell->SetSound(i, ResRef(soundNames[i]));
			}
		}
		cell->SetPos(Point(600, 900));
		cell->SetDelay(in.pick(0, 6));
		cell->SetDefaultDuration(game->GameTime + in.pick(0, 30));
		if (in.pick(0, 1)) cell->PlayOnce();
		const int gradient = in.pick(0, 9);
		if (gradient < 3) cell->SetPalette(gradient);
		const int fade = in.pick(-1, 60);
		if (fade > 0) cell->SetFade(200, fade);
		cell->SetEffectOwned(in.pick(0, 1));
		if (!in.pick(0, 3)) cell->AlterPalette(DrawModifier(in));
		s.Line("{} made {} {} {} {},{},{} {} {}", n, cell->NumOrientations, cell->OrientationFlags, int32_t(cell->Duration), cell->XOffset, cell->YOffset, cell->ZOffset, cell->GetSequenceDuration(15), int(bool(cell->twin)));
		const orient_t orient = orient_t(n % MAX_ORIENT);
		bool ended = false;
		for (int step = 0; step < 60 && !ended; ++step) {
			worldClock += FRAME_MS;
			game->GameTime++;
			if (step == 20) cell->active = false;
			ended = cell->UpdateDrawingState(orient);
			s.Line("{} {} {} {}{}{}", n, step, int(ended), CellLine(*cell), cell->twin ? " twin " + CellLine(*cell->twin) : "", Events());
		}
	}
}


// ---- projectiles, casting and particles (T616 to T620) ----

OPEN(FlightState, &Projectile::state, ProjectileState Projectile::*);
OPEN(FlightPath, &Projectile::path, Path Projectile::*);
OPEN(FlightCounter, &Projectile::pathcounter, int Projectile::*);
OPEN(FlightDelay, &Projectile::extensionDelay, int Projectile::*);
OPEN(FlightExplosions, &Projectile::extensionExplosionCount, int Projectile::*);
OPEN(FlightTargets, &Projectile::extensionTargetCount, int Projectile::*);
OPEN(FlightChildren, &Projectile::children, std::list<Projectile> Projectile::*);
OPEN(FlightTint, &Projectile::tint, Color Projectile::*);
OPEN(FlightBend, &Projectile::bend, int Projectile::*);
OPEN(CellsOf, &Map::vvcCells, std::list<std::unique_ptr<VEFObject>> Map::*);

// Number, name, speed, flags and flags of the extension, both travel flags; then for one with an area: its flags, both radii, delay, number of explosions, both projectiles, cone,
// flags of areapro.2da and the names from there: spread, center, second one, first and later sound.
static std::string ProjectileKind(const Projectile& pro)
{
	std::string text = fmt::format("{} {} speed {} {:x} {:x} {:x} bam {}", pro.GetType(), Text(pro.GetName()), pro.Speed, pro.SFlags, pro.ExtFlags, pro.travelData.flags, Text(pro.BAMRes1));
	if (const auto& area = pro.Extension) {
		text += fmt::format(" area {:x} {}/{} delay {} count {} pro {}/{} cone {} {:x} {} {} {} {} {}", area->AFlags, area->TriggerRadius, area->ExplosionRadius, area->Delay, area->ExplosionCount,
				    area->ExplProjIdx, area->FragProjIdx, area->ConeWidth, area->APFlags, Text(area->Spread), Text(area->VVCRes), Text(area->Secondary), Text(area->SoundRes), Text(area->AreaSound));
	}
	return text;
}

// No draws. The first line has the number of projectiles. Then each number up to three above it and 65535: the projectile that comes back, and "by name" the number that its name gives.
// The projectiles of formats/pro have the numbers 1 AREA, 2 CONE, 3 NONE, 5 SINGLE of projectl.ids, unless gemprjtl.ids of the game names another; 9 MISSING has no file.
static void ProjectileNumbers(VectorFile& file, const std::string& game)
{
	GameWorld(game, 616);
	Section s(file, "projectile numbers of " + game, 100);
	const auto& server = core->GetProjectileServer();
	const size_t count = server->GetHighestProjectileNumber();
	s.Line("count {}", count);
	for (size_t i = 0; i <= count + 3; ++i) {
		const size_t number = i == count + 3 ? 65535 : i;
		const auto pro = server->GetProjectileByIndex(number);
		const auto named = server->GetProjectileByName(pro->GetName());
		s.Line("{} is {} by name {}", number, ProjectileKind(*pro), named ? int(named->GetType()) : -1);
	}
	s.Line("draws {}{}", Draws(), Events());
}

// "type name" then s state (the number of ProjectileState), place and height, o orientation, path step/length, c counter, d delay, e explosions, a targets that are left, t alpha of the tint, b bend, k shake, "to" target
static std::string FlightLine(const Projectile& pro)
{
	const Path& path = pro.*Get(FlightPath());
	return fmt::format("{} {} s{} {},{} o{} p{}/{} c{} d{} e{} a{} t{} b{} k{} to {}", pro.GetType(), Text(pro.GetName()), int(pro.*Get(FlightState())), Str(pro.GetPos()), pro.GetZPos(), int(pro.GetOrientation()),
			   path.nodes.empty() ? 0 : path.currentStep, path.nodes.size(), pro.*Get(FlightCounter()), pro.*Get(FlightDelay()), pro.*Get(FlightExplosions()), pro.*Get(FlightTargets()),
			   (pro.*Get(FlightTint())).a, pro.*Get(FlightBend()), pro.Shake, Id(ScriptID(pro.*Get(ProjectileTarget()))));
}

// Every projectile of the area after "; ", with "+" the number of its children, the hash of their lines (each with "\n") and the line of the first one. Then "cells" with the name and place of each new
// animation, which is taken away.
static std::string FlightsOf(Map* map)
{
	std::string text;
	for (const auto& pro : map->*Get(ProjectilesOf())) {
		text += "; " + FlightLine(*pro);
		const auto& children = (*pro).*Get(FlightChildren());
		if (children.empty()) continue;
		std::string lines;
		for (const auto& child : children) lines += FlightLine(child) + "\n";
		text += fmt::format(" +{} {:016x} {}", children.size(), Fnv(FNV_START, lines), FlightLine(children.front()));
	}
	auto& cells = map->*Get(CellsOf());
	if (!cells.empty()) text += "; cells";
	for (const auto& cell : cells) {
		const auto* single = cell->GetSingleObject();
		text += fmt::format(" {}@{}", Text(cell->ResName), single ? Str(single->Pos) : Str(cell->Pos));
	}
	cells.clear();
	return text;
}

// Two effects: opcode 12 (5,2) for the target, opcode 17 (3,1) for the caster, both with timing 1
static EffectQueue TwoEffects()
{
	EffectQueue queue;
	for (const auto& one : std::vector<std::array<int, 4>> { { 12, 5, 2, FX_TARGET_PRESET }, { 17, 3, 1, FX_TARGET_SELF } }) {
		auto fx = std::make_unique<Effect>();
		fx->Opcode = one[0];
		fx->Parameter1 = one[1];
		fx->Parameter2 = one[2];
		fx->Target = one[3];
		fx->TimingMode = FX_DURATION_INSTANT_PERMANENT;
		queue.AddEffect(std::move(fx));
	}
	return queue;
}

// One tick: the clock goes on by 66 ms, the time of the game by one.
static void FlightTick(Map* map)
{
	worldClock += 66;
	++core->GetGame()->GameTime;
	map->UpdateProjectiles();
}

static void RemoveAll(Map* map, const std::vector<Actor*>& people)
{
	(map->*Get(ProjectilesOf())).clear();
	for (Actor* who : people) {
		if (who) map->RemoveActor(who);
	}
}

// Inputs and seed 617, the rules of bg2, every animation is there (see everyAnimation). 270 cases of one projectile that is made by hand: the case % 27 chooses the flags of the extension from this list.
// Draws: caster at pick(100,1100),pick(100,900), its orientation pick(0,15), target (a rabbit) from there by pick(-400,400) twice, but at least 0,0; target kind pick(0,4): the point, the actor, the actor that moves by pick(-9,9) twice in each tick, the actor
// that is gone after pick(1,15) ticks, the actor as one that is not followed; speed pick(3,45), 0 if pick(0,11) is 0; SFlags PSF_FLYING if pick(0,1), 4 (loop) if pick(0,3) is 0, PSF_BACKGROUND if pick(0,7) is 0; travel flags pick(0,1023) & pick(0,1023) without 64 (light);
// Aim of 1, 5, 9, 16 by pick(0,3); range pick(5,60) feet; the trails TRAILA, TRAILB, TRAILC each if pick(0,2) is 0, with speed pick(0,6) drawn for each; smoke speed pick(0,5); type of IDS targeting pick(2,8), 0 if pick(0,3) is not 0, and its value pick(0,3);
// spell on failure WPRAY1 if pick(0,2) is 0, on success WPRAY2 if pick(0,2) is 0; it has the TwoEffects if pick(0,4) is not 0; shake pick(0,9); gradient pick(0,60) for all; its number is 5, or 70 for flag 1024.
// Line "n made": flags, place of the caster, of the target, kind, projectile. Then one line for each tick, at most 300, until no projectile is left: "n tick", FlightsOf, draws, events.
static void Flights(VectorFile& file)
{
	Map* map = GameWorld("bg2", 617);
	everyAnimation = true;
	Section s(file, "travel of projectiles", 150);
	Inputs in { 617 };
	Seed(617);
	static const std::vector<int> flags { 0, PEF_BOUNCE, PEF_CONTINUE, PEF_FREEZE, PEF_NO_TRAVEL, PEF_TRAIL, PEF_CURVE, PEF_RANDOM, PEF_PILLAR, PEF_HALFTRANS, PEF_TINT, PEF_ITERATION | PEF_CURVE, PEF_DEFSPELL, PEF_FALLING, PEF_INCOMING, PEF_LINE,
					      PEF_BACKGROUND, PEF_NO_TRAVEL | PEF_POP, PEF_FADE, PEF_TEXT, PEF_WANDERING, PEF_CYCLE, PEF_RGB, PEF_TOUCH, PEF_DELAY, PEF_FALLING | PEF_INCOMING, PEF_BOUNCE | PEF_CONTINUE };
	for (int n = 0; n < 270; ++n) {
		const int flag = flags[n % flags.size()];
		const int x = in.pick(100, 1100);
		const int y = in.pick(100, 900);
		const int face = in.pick(0, 15);
		const int dx = in.pick(-400, 400);
		const int dy = in.pick(-400, 400);
		const Point goal(std::max(0, x + dx), std::max(0, y + dy));
		const int kind = in.pick(0, 4);
		const int stepX = kind == 2 ? in.pick(-9, 9) : 0;
		const int stepY = kind == 2 ? in.pick(-9, 9) : 0;
		const int last = kind == 3 ? in.pick(1, 15) : 0;
		Actor* caster = AddCreature(map, "protagon", Point(x, y));
		Actor* target = AddCreature(map, "rabbit", goal);
		caster->SetOrientation(ClampToOrientation(face), false);
		target->SetBase(IE_EA, EA_ENEMY);
		auto pro = core->GetProjectileServer()->CreateDefaultProjectile(~0U);
		pro->SetIdentifiers(ResRef(flag & PEF_ITERATION ? "SPMAGMIS" : "TESTER"), flag & PEF_ITERATION ? 70 : 5);
		pro->ExtFlags = flag;
		pro->Speed = in.pick(3, 45);
		if (!in.pick(0, 11)) pro->Speed = 0;
		pro->SFlags = in.pick(0, 1) ? PSF_FLYING : 0;
		if (!in.pick(0, 3)) pro->SFlags |= PSF_LOOPING;
		if (!in.pick(0, 7)) pro->SFlags |= PSF_BACKGROUND;
		const int some = in.pick(0, 1023);
		pro->travelData.flags = some & in.pick(0, 1023) & ~TravelData::PTF_LIGHT;
		pro->Aim = std::array<int, 4> { 1, 5, 9, 16 }[in.pick(0, 3)];
		pro->Range = in.pick(5, 60);
		for (int i = 0; i < 3; ++i) {
			if (!in.pick(0, 2)) pro->travelData.trailBAM[i] = ResRef(fmt::format("TRAIL{}", char('A' + i)));
			pro->travelData.trailSpeed[i] = in.pick(0, 6);
		}
		pro->SmokeSpeed = in.pick(0, 5);
		pro->SmokeAnimID = 0x6000;
		pro->IDSType = in.pick(2, 8);
		if (in.pick(0, 3)) pro->IDSType = 0;
		pro->IDSValue = in.pick(0, 3);
		if (!in.pick(0, 2)) pro->failureSpell = "WPRAY1";
		if (!in.pick(0, 2)) pro->successSpell = "WPRAY2";
		if (in.pick(0, 4)) pro->SetEffects(TwoEffects());
		pro->Shake = in.pick(0, 9);
		const int gradient = in.pick(0, 60);
		std::fill(std::begin(pro->Gradients), std::end(pro->Gradients), gradient);
		std::fill(std::begin(pro->SmokeGrad), std::end(pro->SmokeGrad), gradient);
		pro->BAMRes1 = "TRAVEL";
		pro->BAMRes2 = "SHADOW";
		pro->FiringSound = "FIRE";
		pro->ArrivalSound = "ARRIVE";
		pro->StrRef = ieStrRef(77);
		pro->SetCaster(caster->GetGlobalID(), 7);
		s.Line("{} made {} caster {} {} target {} {} kind {} {}", n, ProjectileKind(*pro), Id(caster), Str(caster->Pos), Id(target), Str(target->Pos), kind, pro->IDSType);
		if (kind) {
			map->AddProjectile(std::move(pro), caster->Pos, target->GetGlobalID(), kind == 4);
			// C++ knows no goal for one that is not followed until the target is set as a point, too
			if (kind == 4) (map->*Get(ProjectilesOf())).front()->SetTarget(goal);
		} else {
			map->AddProjectile(std::move(pro), caster->Pos, goal);
		}
		for (int tick = 0; tick < 300 && !(map->*Get(ProjectilesOf())).empty(); ++tick) {
			if (target && kind == 2) target->SetPosition(Point(std::max(0, target->Pos.x + stepX), std::max(0, target->Pos.y + stepY)), false);
			if (target && kind == 3 && tick == last) {
				map->RemoveActor(target);
				target = nullptr;
			}
			FlightTick(map);
			const std::string flights = FlightsOf(map);
			const int draws = Draws();
			s.Line("{} {}{} draws {}{}", n, tick, flights, draws, Events());
		}
		RemoveAll(map, { caster, target });
	}
}

// Inputs and seed 618 for bg2, 6181 for iwd2. 120 cases of one projectile with an area; every animation is there. The shape is case % 10: circle, cone, line (PEF_LINE), wall (PEF_WALL), trap (PAF_TRIGGER), trap that takes its explosion back (and PAF_DELAYED),
// trap that waits for its animation (and PAF_TRIGGER_D), one more projectile in the center (PAF_SECONDARY), many of them (and APF_TILED), fragments with a center (PAF_FRAGMENT | PAF_VVC).
// Draws: goal pick(300,900),pick(300,700); caster kind pick(0,4): member of no party with EA_PC, EA_ENEMY, EA_NEUTRAL, the first door of the area, nobody; it stands at the goal moved by pick(-200,200) twice, with orientation pick(0,15);
// 8 people: rabbit or protagon pick(0,1), at the goal moved by pick(-200,200) twice, EA by pick(0,3) of EA_PC, EA_CHARMED, EA_NEUTRAL, EA_ENEMY, dead if pick(0,7) is 0; for a trap they stand 2000 further right and come back at tick pick(5,40), drawn for all shapes;
// flags pick(0,0xffff) & pick(0,0xffff) of VISIBLE, INANIMATE, ENEMY, PARTY, LEV_MAGE, LEV_CLERIC, NO_WALL, DELAY, AFFECT_ONE; flags of areapro.2da pick(0,0x3fff) & pick(0,0x3fff) without APF_TILED; radius of the trigger and of the explosion pick(16,250) each; delay pick(0,12);
// number of explosions pick(0,5); cone pick(0,359); dice pick(0,2) d pick(1,6); tile pick(24,64) twice; color pick(0,60); the projectile for each target pick(0,3) of SPSMPUFF, INVTRAV, REDHOLY, SPBOOM1, and for the center the same with another pick; spread of none, SPFLAMES,
// SPCCOLDL by pick(0,2), where the last one is SPFLAMES if APF_FILL is set, as C++ then reads behind its list; speed pick(5,40); PSF_IGNORE_CENTER if pick(0,1); PEF_TRAIL if pick(0,3) is 0; WPRAY2 on success if pick(0,2) is 0.
// Line "n made", then the people, then one line for each tick, at most 200, as for the travel.
static void Explosions(VectorFile& file, const std::string& game, int seed)
{
	alarm(200);
	Map* map = GameWorld(game, seed);
	everyAnimation = true;
	Section s(file, "explosions in " + game, 150);
	Inputs in { uint64_t(seed) };
	Seed(seed);
	const auto& server = core->GetProjectileServer();
	static const std::array<const char*, 4> others { "SPSMPUFF", "INVTRAV", "REDHOLY", "SPBOOM1" };
	const auto numberOf = [&server](const char* name) {
		const auto pro = server->GetProjectileByName(ResRef(name));
		return pro ? pro->GetType() : 0;
	};
	Door* door = map->TMap->GetDoor(0);
	for (int n = 0; n < 120; ++n) {
		const int shape = n % 10;
		const bool trap = shape >= 4 && shape <= 6;
		const int x = in.pick(300, 900);
		const int y = in.pick(300, 700);
		const Point goal(x, y);
		const int kind = in.pick(0, 4);
		const int dx = in.pick(-200, 200);
		const int dy = in.pick(-200, 200);
		const Point from(x + dx, y + dy);
		const int face = in.pick(0, 15);
		std::vector<Actor*> people;
		std::vector<Point> places;
		Scriptable* caster = kind == 3 ? door : nullptr;
		if (kind < 3) {
			Actor* who = AddCreature(map, "protagon", from);
			who->SetBase(IE_EA, std::array<int, 3> { EA_PC, EA_ENEMY, EA_NEUTRAL }[kind]);
			who->SetOrientation(ClampToOrientation(face), false);
			people.push_back(who);
			places.push_back(from);
			caster = who;
		}
		for (int i = 0; i < 8; ++i) {
			const bool rabbit = in.pick(0, 1);
			const int px = in.pick(-200, 200);
			const int py = in.pick(-200, 200);
			places.emplace_back(x + px, y + py);
			Actor* who = AddCreature(map, rabbit ? "rabbit" : "protagon", places.back());
			who->SetBase(IE_EA, std::array<int, 4> { EA_PC, EA_CHARMED, EA_NEUTRAL, EA_ENEMY }[in.pick(0, 3)]);
			if (!in.pick(0, 7)) who->Modified[IE_STATE_ID] = who->BaseStats[IE_STATE_ID] = STATE_DEAD;
			if (trap) who->SetPosition(places.back() + Point(2000, 0), false);
			people.push_back(who);
		}
		const int back = in.pick(5, 40);
		auto pro = server->CreateDefaultProjectile(~0U);
		pro->SetIdentifiers(ResRef("TESTER"), 5);
		auto area = MakeHolder<ProjectileExtension>();
		static const int extra = PAF_VISIBLE | PAF_INANIMATE | PAF_ENEMY | PAF_PARTY | PAF_LEV_MAGE | PAF_LEV_CLERIC | PAF_NO_WALL | PAF_DELAY | PAF_AFFECT_ONE;
		static const std::array<int, 10> shapes { 0, PAF_CONE, 0, 0, PAF_TRIGGER, PAF_TRIGGER | PAF_DELAYED, PAF_TRIGGER | PAF_TRIGGER_D, PAF_SECONDARY, PAF_SECONDARY, PAF_FRAGMENT | PAF_VVC };
		const int some = in.pick(0, 0xffff);
		area->AFlags = shapes[shape] | (some & in.pick(0, 0xffff) & extra);
		const int more = in.pick(0, 0x3fff);
		area->APFlags = more & in.pick(0, 0x3fff) & ~APF_TILED;
		if (shape == 8) area->APFlags |= APF_TILED;
		area->TriggerRadius = in.pick(16, 250);
		area->ExplosionRadius = in.pick(16, 250);
		area->Delay = in.pick(0, 12);
		area->ExplosionCount = in.pick(0, 5);
		area->ConeWidth = in.pick(0, 359);
		area->DiceCount = in.pick(0, 2);
		area->DiceSize = in.pick(1, 6);
		area->tileCoord.x = in.pick(24, 64);
		area->tileCoord.y = in.pick(24, 64);
		area->ExplColor = in.pick(0, 60);
		area->ExplProjIdx = numberOf(others[in.pick(0, 3)]);
		area->FragProjIdx = numberOf(others[in.pick(0, 3)]);
		area->FragAnimID = 0x6000;
		area->ExplType = 0xff;
		const int spread = in.pick(0, 2);
		if (spread) area->Spread = spread == 2 && !(area->APFlags & APF_FILL) ? "SPCCOLDL" : "SPFLAMES";
		area->Secondary = "SPSECOND";
		area->VVCRes = "SPCENTER";
		area->SoundRes = "BANG";
		area->AreaSound = "AGAIN";
		pro->Speed = in.pick(5, 40);
		pro->SFlags = in.pick(0, 1) ? PSF_FLYING | PSF_IGNORE_CENTER : PSF_FLYING;
		if (!in.pick(0, 3)) pro->ExtFlags |= PEF_TRAIL;
		if (!in.pick(0, 2)) pro->successSpell = "WPRAY2";
		if (shape == 2) pro->ExtFlags |= PEF_LINE;
		if (shape == 3) pro->ExtFlags |= PEF_WALL;
		pro->Extension = area;
		pro->Aim = 9;
		pro->BAMRes1 = "TRAVEL";
		pro->ArrivalSound = "ARRIVE";
		pro->SetEffects(TwoEffects());
		if (caster) pro->SetCaster(caster->GetGlobalID(), 7);
		s.Line("{} made {} caster {} {} goal {} dice {}d{} tile {}", n, ProjectileKind(*pro), Id(caster), Str(from), Str(goal), area->DiceCount, area->DiceSize, Str(area->tileCoord));
		std::string text;
		for (const Actor* who : people) text += fmt::format(" {}:{}:{}:{}", Id(who), Str(who->Pos), who->BaseStats[IE_EA], who->BaseStats[IE_STATE_ID]);
		s.Line("{} people back {}{}", n, back, text);
		map->AddProjectile(std::move(pro), from, goal);
		for (int tick = 0; tick < 200 && !(map->*Get(ProjectilesOf())).empty(); ++tick) {
			if (trap && tick == back) {
				for (size_t i = 0; i < people.size(); ++i) people[i]->SetPosition(places[i], false);
			}
			FlightTick(map);
			const std::string flights = FlightsOf(map);
			const int draws = Draws();
			s.Line("{} {}{} draws {}{}", n, tick, flights, draws, Events());
		}
		RemoveAll(map, people);
	}
}

OPEN(AddKnown, &Spellbook::AddKnownSpell, bool (Spellbook::*)(Holder<CREKnownSpell>, int));
OPEN(SurgeOf, &Actor::wildSurgeMods, WildSurgeSpellMods Actor::*);

// Inputs and seed 619 for bg2, 6190 for how, 6191 for iwd2, 6192 for pst. 300 cases. The caster is MakePerson with the number of the case, at 600,900 (every eleventh case the first door, every eleventh plus one the first region of the area); another is at 600 + pick(-300,300),900 + pick(-300,300), EA_ENEMY.
// Draws: the spell pick(0,6) of WMAGIC1, WMAGIC2, WMAGIC3, WPRAY1, WPRAY2, WINNATE, WPOINT; if it is in the book pick(0,3) != 0; the state of the caster pick(0,11):
//   1 STATE_SILENCED, 2 failure of spells of all kinds pick(0,100), 3 AF_DEADMAGIC in the area, 4 IE_DEADMAGIC, 5 IE_SURGEMOD pick(-20,60) and IE_FORCESURGE pick(0,1) (bg2 only, as the others have no table), 6 IE_MENTALSPEED pick(-5,12), 7 IE_AURACLEANSING, 8 the other one stands at 610,900,
//   9 IE_FORCESURGE and IE_CHAOSSHIELD 1 (bg2 only), 10 EA_ENEMY near a member of the party with IE_SPELLCRAFT 30, 0 and 11 nothing;
// target pick(0,3): a point (Str(other) moved by 30,20), the other, itself, the other as one that dies before the end; at once pick(0,2) = 0; from the book pick(0,1); without a check pick(0,4) = 0; level pick(0,24), 0 if above 20; aura pick(0,3) = 0 is still 50 ticks.
// Line "n cast": person, spell, case, all the choices, then: aura polluted, result, casting time, spell and header, targets, stance, aura, changes of a wild surge, draws, events.
// Then "n end": the time passes, CastSpellEnd or CastSpellPointEnd (the level as before), spell, header, stance, spells of the book that are left, triggers of both, the projectiles (removed) as ProjectileKind with "to" and effects, draws, events.
static void Casting(VectorFile& file, const std::string& game, int seed)
{
	Map* map = GameWorld(game, seed);
	Section s(file, "casting in " + game, 120);
	Inputs in { uint64_t(seed) };
	Seed(seed);
	static const std::array<const char*, 7> names { "WMAGIC1", "WMAGIC2", "WMAGIC3", "WPRAY1", "WPRAY2", "WINNATE", "WPOINT" };
	Game* world = core->GetGame();
	const auto surge = [](Actor* who) {
		if (!who) return std::string("-");
		const auto& mods = who->*Get(SurgeOf());
		return fmt::format("{}/{}/{}/{}/{}/{}", mods.num_castings, mods.projectile_id, mods.projectile_speed_mod, mods.saving_throw_mod, mods.target_change_type, mods.target_type);
	};
	for (int n = 0; n < 300; ++n) {
		Actor* who = AddCreature(map, "protagon", Point(600, 900));
		MakePerson(in, who, n);
		who->BaseStats[IE_EA] = EA_PC;
		const int x = in.pick(-300, 300);
		const int y = in.pick(-300, 300);
		Actor* other = AddCreature(map, "rabbit", Point(600 + x, 900 + y));
		other->BaseStats[IE_EA] = EA_ENEMY;
		const ResRef name(names[in.pick(0, 6)]);
		const bool known = in.pick(0, 3);
		int state = in.pick(0, 11);
		const int failure = state == 2 ? in.pick(0, 100) : 0;
		const int surgeMod = state == 5 ? in.pick(-20, 60) : 0;
		const int force = state == 5 ? in.pick(0, 1) : 0;
		const int speed = state == 6 ? in.pick(-5, 12) : 0;
		if (game != "bg2" && (state == 5 || state == 9)) state = 0;
		const int target = in.pick(0, 3);
		const bool instant = !in.pick(0, 2);
		const bool deplete = in.pick(0, 1);
		const bool unchecked = !in.pick(0, 4);
		int level = in.pick(0, 24);
		if (level > 20) level = 0;
		const bool aura = !in.pick(0, 3);
		if (known) {
			const Spell* spell = gamedata->GetSpell(name);
			auto page = MakeHolder<CREKnownSpell>();
			page->SpellResRef = name;
			page->Level = spell->SpellLevel - 1;
			page->Type = spell->SpellType == IE_SPL_PRIEST ? IE_SPELL_TYPE_PRIEST : spell->SpellType == IE_SPL_INNATE ? IE_SPELL_TYPE_INNATE : IE_SPELL_TYPE_WIZARD;
			(who->spellbook.*Get(AddKnown()))(page, 0);
			who->spellbook.MemorizeSpell(page, true);
			gamedata->FreeSpell(spell, name, false);
		}
		who->CreateDerivedStats();
		who->RefreshEffects();
		other->RefreshEffects();
		auto& stats = who->Modified;
		if (state == 1) stats[IE_STATE_ID] |= STATE_SILENCED;
		if (state == 2) stats[IE_SPELLFAILUREMAGE] = stats[IE_SPELLFAILUREPRIEST] = stats[IE_SPELLFAILUREINNATE] = failure;
		const ieDword before = map->GetInternalFlag();
		if (state == 3) map->SetInternalFlag(AF_DEADMAGIC, BitOp::OR);
		if (state == 4) stats[IE_DEADMAGIC] = 1;
		if (state == 5) stats[IE_SURGEMOD] = surgeMod;
		if (state == 5) stats[IE_FORCESURGE] = force;
		if (state == 6) stats[IE_MENTALSPEED] = speed;
		if (state == 7) stats[IE_AURACLEANSING] = 1;
		if (state == 8) other->SetPosition(Point(610, 900), false);
		if (state == 9) stats[IE_FORCESURGE] = stats[IE_CHAOSSHIELD] = 1;
		Actor* wizard = nullptr;
		if (state == 10) {
			stats[IE_EA] = who->BaseStats[IE_EA] = EA_ENEMY;
			wizard = AddCreature(map, "protagon", Point(640, 900));
			wizard->BaseStats[IE_EA] = wizard->Modified[IE_EA] = EA_PC;
			wizard->Modified[IE_SPELLCRAFT] = 30;
		}
		Scriptable* caster = who;
		if (n % 11 == 9) caster = map->TMap->GetDoor(0);
		if (n % 11 == 10) caster = map->TMap->GetInfoPoint(size_t(0));
		Actor* actor = Scriptable::As<Actor>(caster);
		if (aura) caster->AuraCooldown = 50;
		Draws();
		Events();
		const bool polluted = caster->AuraPolluted();
		caster->SetSpellResRef(name);
		Scriptable* aim = target == 2 ? caster : other;
		const Point spot = other->Pos + Point(30, 20);
		const int time = target ? caster->CastSpell(aim, deplete, instant, unchecked, level) : caster->CastSpellPoint(spot, deplete, instant, unchecked, level);
		const auto& objects = caster->objects;
		const std::string line = fmt::format("{} cast {} {} by {} {} state {}/{}/{}/{}/{} known {} target {} {} once {} deplete {} unchecked {} level {} aura {} polluted {} time {} is {}/{} to {} at {} stance {} aura {} surge {}", n, PersonLine(who), name, Id(caster), n % 11, state,
						     failure, surgeMod, force, speed, int(known), target, Str(other->Pos), int(instant), int(deplete), int(unchecked), level, int(aura), int(polluted), time, Text(caster->SpellResRef), caster->SpellHeader,
						     Id(ScriptID(objects.LastSpellTarget)), Str(objects.LastTargetPos), actor ? int(actor->GetStance()) : -1, caster->AuraCooldown, surge(actor));
		const int draws = Draws();
		s.Line("{} draws {}{}", line, draws, Events());
		if (time >= 0) {
			world->GameTime += time;
			if (target == 3) other->Modified[IE_STATE_ID] = other->BaseStats[IE_STATE_ID] = STATE_DEAD;
			if (target) {
				caster->CastSpellEnd(level, false);
			} else {
				caster->CastSpellPointEnd(level, false);
			}
		}
		std::string flights;
		for (const auto& pro : map->*Get(ProjectilesOf())) {
			flights += fmt::format(" pro {} at {} goal {} to {} {}", ProjectileKind(*pro), Str(pro->GetPos()), Str(pro->GetDestination()), Id(ScriptID((*pro).*Get(ProjectileTarget()))), EffectsLine(pro->GetEffects()));
		}
		const std::string end = fmt::format("{} end {}/{} stance {} left {} triggers {} and {} surge {}{}", n, Text(caster->SpellResRef), caster->SpellHeader, actor ? int(actor->GetStance()) : -1,
						    int(who->spellbook.HaveSpell(name, 0)), Triggers(caster), Triggers(other), surge(actor), flights);
		const int later = Draws();
		s.Line("{} draws {}{}", end, later, Events());
		caster->ClearTriggers();
		caster->AuraCooldown = 0;
		map->SetInternalFlag(before, BitOp::SET);
		RemoveAll(map, { who, other, wizard });
	}
}

OPEN(PointsOfSparks, &Particles::points, std::vector<Element> Particles::*);
OPEN(LastSpark, &Particles::last_insert, ieWord Particles::*);

namespace GemRB {

// They only note what is drawn while sparksDrawn is set, as the vectors of the host draw with them.
void Video::DrawPoint(const BasePoint& p, const Color& color, BlitFlags flags)
{
	if (sparksDrawn) return sparksDrawn->push_back(fmt::format("{},{}:{:08x}", p.x, p.y, color.Packed()));
	Original<void (*)(Video*, const BasePoint&, const Color&, BlitFlags)>("_ZN5GemRB5Video9DrawPointERKNS_9BasePointERKNS_5ColorENS_9BlitFlagsE")(this, p, color, flags);
}

void Video::DrawLine(const BasePoint& p, const BasePoint& q, const Color& color, BlitFlags flags)
{
	if (sparksDrawn) return sparksDrawn->push_back(fmt::format("{},{}-{},{}:{:08x}", p.x, p.y, q.x, q.y, color.Packed()));
	Original<void (*)(Video*, const BasePoint&, const BasePoint&, const Color&, BlitFlags)>("_ZN5GemRB5Video8DrawLineERKNS_9BasePointES3_RKNS_5ColorENS_9BlitFlagsE")(this, p, q, color, flags);
}

void Video::DrawCircle(const Point& p, uint16_t r, const Color& color, BlitFlags flags)
{
	if (sparksDrawn) return sparksDrawn->push_back(fmt::format("{},{}/{}:{:08x}", p.x, p.y, r, color.Packed()));
	Original<void (*)(Video*, const Point&, uint16_t, const Color&, BlitFlags)>("_ZN5GemRB5Video10DrawCircleERKNS_5PointEtRKNS_5ColorENS_9BlitFlagsE")(this, p, r, color, flags);
}

}

// Inputs and seed 620. 120 cases: type case % 4 (point, line, circle, bitmap, which draws nothing without its animation), path case % 5 (fall, fountain, flit, rain, explosion), way to spawn case % 3 (none, full, some).
// Draws: number of sparks pick(1,60), region pick(0,500),pick(0,500) of size pick(4,120) x pick(4,24), color pick(0,12), own color 0x11223344 (as Packed) if pick(0,4) is 0, time to live pick(5,60) ticks of the game, 0 if pick(0,3) is 0 and the way is not "some"; phase P_GROW,
// but P_FADE if the way is "none", which first gets AddParticles(pick(1,60)). Its owner is the area.
// Then steps of 34 ms, one tick of the game for every second step, until it ends, at most 700. Line: "n step", result, phase, last place used, number of sparks alive, hash of all states ("state:x,y" and a space for each), number and hash of what Draw(0,0) draws (each text and a space), first of the states alive, first drawn; draws.
static void Sparks(VectorFile& file)
{
	StartWorld(620);
	Map* map = DemoArea();
	Section s(file, "particles", 150);
	Inputs in { 620 };
	Seed(620);
	const auto draw = Original<void (*)(Particles*, Point)>("_ZN5GemRB9Particles4DrawENS_5PointE");
	Game* game = core->GetGame();
	for (int n = 0; n < 120; ++n) {
		const int size = in.pick(1, 60);
		const int x = in.pick(0, 500);
		const int y = in.pick(0, 500);
		const int w = in.pick(4, 120);
		const int h = in.pick(4, 24);
		const int index = in.pick(0, 12);
		const bool own = !in.pick(0, 4);
		int live = in.pick(5, 60);
		if (!in.pick(0, 3) && n % 3 != SP_SPAWN_SOME) live = 0;
		Particles sparks(size);
		sparks.SetType(n % 4, n % 5, n % 3);
		sparks.SetRegion(x, y, w, h);
		sparks.SetColorIndex(index);
		if (own) sparks.SetColor(Color(0x11, 0x22, 0x33, 0x44));
		sparks.SetOwner(map);
		if (live) sparks.SetTimeToLive(game->GameTime + live);
		sparks.SetPhase(n % 3 == SP_SPAWN_NONE ? P_FADE : P_GROW);
		const int first = n % 3 == SP_SPAWN_NONE ? in.pick(1, 60) : 0;
		if (first) sparks.AddParticles(first);
		s.Line("{} made type {} path {} spawn {} size {} at {},{} {}x{} color {} own {} live {} first {} height {}", n, n % 4, n % 5, n % 3, size, x, y, w, h, index, int(own), live, first, sparks.GetHeight());
		for (int step = 0; step < 700 && sparks.GetPhase() != P_EMPTY; ++step) {
			worldClock += 34;
			game->GameTime += step % 2;
			const int result = sparks.Update();
			std::string states;
			std::string shown;
			std::string alive;
			int count = 0;
			for (const auto& point : sparks.*Get(PointsOfSparks())) {
				const std::string one = fmt::format("{}:{}", point.state, Str(point.pos));
				states += one + " ";
				if (point.state == -1) continue;
				if (!count++) alive = one;
			}
			std::vector<std::string> pixels;
			sparksDrawn = &pixels;
			draw(&sparks, Point(0, 0));
			sparksDrawn = nullptr;
			for (const auto& one : pixels) shown += one + " ";
			s.Line("{} {} {} phase {} last {} alive {} {:016x} drawn {} {:016x} {} {} draws {}", n, step, result, sparks.GetPhase(), sparks.*Get(LastSpark()), count, Fnv(FNV_START, states), pixels.size(), Fnv(FNV_START, shown),
			       alive.empty() ? "-" : alive, pixels.empty() ? "-" : pixels[0], Draws());
		}
	}
}

// ---- ticks (T586, T627, T628), written to world_ticks.txt ----

OPEN(SearchPaths, &PathFinderScheduler::PathfinderThreadUpdate, void (*)(size_t));
OPEN(RunningAction, &Scriptable::CurrentAction, Holder<Action> Scriptable::*);

// Inputs 586 for both modes, seed 586 + the number of the map. The mode is that of the path finder in the main thread, "immediate" or "queued".
// "queued" stands for the default of the engine, where threads search between the ticks: the frame of tick T hands a request over (Sync), and DrainCompletedPathsEarly gives the path to the actor at the head of the frame T + 1, so it walks in T + 1.
// Here the path finder has no threads, so that each run is the same, and PathfinderThreadUpdate(0) is called after each frame in their place. Without that call Sync itself would search one tick later. The call that Sync makes finds nothing left, as the request is marked as taken.
// 8 maps: width pick(5,10) * 4, height pick(16,40), then for each tile, row by row, pick(0,199): below 10 wall, 14 blocked without hiding, 17 door, 19 travel,
// else floor. pick(3,12) actors, each: tile pick(0,width-1),pick(0,height-1), size pick(1,8) (size 3 and more: of 1 and 2 if pick(0,1)), PC pick(0,1), IE_MOVEMENTRATE pick(3,12), IE_DONOTJUMP pick(0,7) = 0 is 2 (nobody can push it).
// The maps are those of gemrb/tests/core/TestGameMap.h: a tile is 16x12 and an actor stands in the middle of its tile.
// 600 ticks, each a TestGameLoop::RunFrame. Before it, if pick(0,11) is 0, an order: actor pick(0,actors-1), kind pick(0,7), place pick(0,width*16-1),pick(0,height*12-1), number pick(0,40), and
//   0 to 2 WalkTo the place with the distance number if kind is 2, 3 AddWayPoint, 4 RunAwayFrom the place, length number * 3, stepping back allowed if number is even, 5 RandomWalk that cannot stop, runs if number is odd (with an action RandomWalk() without numbers as the running one, which is taken away again),
//   6 MoveLine of number steps to orientation number % 16, 7 Stop.
// Lines: "map n" and its size, its rows, "actor #id size pc speed do not jump place", then for each tick "map tick order ..." if there is one, "map tick" and for each actor one line Where, "map tick draws".
static void Walks(VectorFile& file, const std::string& mode)
{
	alarm(200);
	StartWorld(1);
	PathFinderScheduler::Stop();
	PathFinderScheduler::Start(0, mode);
	Section s(file, "walks " + mode, 200);
	Inputs in { 586 };
	for (int n = 0; n < 8; ++n) {
		Seed(586 + n);
		const int width = in.pick(5, 10) * 4;
		const int height = in.pick(16, 40);
		std::vector<std::string> rows(height, std::string(width, '.'));
		for (auto& row : rows) {
			for (char& tile : row) {
				const int kind = in.pick(0, 199);
				tile = kind < 10 ? '#' : kind < 14 ? 'X' : kind < 17 ? 'D' : kind < 19 ? 'T' : '.';
			}
		}
		TestGameMap map(rows);
		s.Line("map {} {}x{}", n, width, height);
		for (const auto& row : rows) s.Line("{}", row);
		DropScripts(map.GetMap());
		std::vector<Actor*> actors(in.pick(3, 12));
		for (Actor*& who : actors) {
			const int x = in.pick(0, width - 1);
			const int y = in.pick(0, height - 1);
			int size = in.pick(1, 8);
			if (size > 2 && in.pick(0, 1)) size = size % 2 + 1;
			const bool pc = in.pick(0, 1);
			who = map.SpawnActor(size, pc ? PathMapFlags::PC : PathMapFlags::NPC, Point(x * 16 + 8, y * 12 + 6));
			who->SetBase(IE_MOVEMENTRATE, in.pick(3, 12));
			if (!in.pick(0, 7)) who->SetBase(IE_DONOTJUMP, 2);
			s.Line("actor {} size {} pc {} speed {} jump {} {}", Id(who), who->circleSize, int(pc), int(who->GetBase(IE_MOVEMENTRATE)), int(who->GetBase(IE_DONOTJUMP)), Str(who->Pos));
		}
		Draws();
		Events();
		for (int tick = 0; tick < 600; ++tick) {
			if (!in.pick(0, 11)) {
				Actor* who = actors[in.pick(0, int(actors.size()) - 1)];
				const int kind = in.pick(0, 7);
				const int x = in.pick(0, width * 16 - 1);
				const int y = in.pick(0, height * 12 - 1);
				const Point place(x, y);
				const int number = in.pick(0, 40);
				s.Line("{} {} order {} {} {} {}", n, tick, Id(who), kind, Str(place), number);
				if (kind < 3) {
					who->WalkTo(place, 0, kind == 2 ? number : 0);
				} else if (kind == 3) {
					who->AddWayPoint(place);
				} else if (kind == 4) {
					who->RunAwayFrom(place, number * 3, number % 2);
				} else if (kind == 5) {
					who->*Get(RunningAction()) = MakeOrder(85, 0, Point(), false);
					who->RandomWalk(false, number % 2);
					who->*Get(RunningAction()) = nullptr;
				} else if (kind == 6) {
					who->MoveLine(number, ClampToOrientation(number % 16));
				} else {
					who->Stop();
				}
			}
			worldClock += FRAME_MS;
			TestGameLoop::RunFrame();
			if (mode == "queued") Get(SearchPaths())(0);
			for (const Actor* who : actors) s.Line("{} {} {}", n, tick, Where(who));
			s.Line("{} {} draws {}{}", n, tick, Draws(), Events());
		}
	}
}

// One pass of Interface::GameLoop: the clock goes on by 33 ms, the timers, then the scripts of the game. Then the damage of the effects of this tick is done (Actor::Damage without a hitter), as opcodes come with WS-12: each effect 12 with a first parameter that was applied to an actor,
// type parameter 2 >> 16, in the order of the events. Then the hit of each actor that waits for the picture of its attack is launched (Map::AddProjectile from its place to LastTargetPersistent), as nothing is drawn. Line "tick time draws events", then for every actor of every loaded area
// "tick" Where, hash of BaseStats and of Modified, hit points and the queue.
static void GameTick(Section& s, int tick)
{
	Game* game = core->GetGame();
	worldClock += FRAME_MS;
	if (core->timer.Update()) game->UpdateScripts();
	for (const auto& one : waitingDamage) one.target->Damage(one.amount, one.type, nullptr);
	waitingDamage.clear();
	for (size_t i = 0; i < game->GetLoadedMapCount(); ++i) {
		Map* map = game->GetMap(i);
		for (Actor* who : map->GetAllActors()) {
			auto& hit = who->*Get(AttackProjectile());
			if (hit) map->AddProjectile(std::move(hit), who->Pos, who->objects.LastTargetPersistent, false);
			hit = nullptr;
		}
	}
	const int draws = Draws();
	s.Line("{} time {} draws {}{}", tick, game->GameTime.load(), draws, Events());
	for (size_t i = 0; i < game->GetLoadedMapCount(); ++i) {
		const Map* map = game->GetMap(i);
		for (const Actor* who : map->GetAllActors()) s.Line("{} {} {} {} {}", tick, map->GetScriptRef(), Where(who), Stats(who), QueueOf(who));
	}
}

// Seed 627 for ar0100, 6270 for ar0110. The area of the demo without scripts and effects, with one member of the party (protagon) at 600,900 in ar0100 and 400,400 in ar0110, 600 ticks without orders.
static void QuietTicks(VectorFile& file, const char* area, int seed, const Point& place)
{
	StartWorld(seed);
	Map* map = DemoArea(area);
	map->FillExplored(true);
	AddMember(map, place);
	Section s(file, fmt::format("ticks in {}", area), 100);
	Seed(seed);
	Events();
	for (int tick = 0; tick < 600; ++tick) GameTick(s, tick);
}

// Seed 628, ar0100 and ar0110 without scripts and effects. Members of the party A, B, C (protagon) at 560,900, 600,900 and 640,900 with 60 hit points, strength 18, IE_NUMBEROFATTACKS 4, IE_TOHIT 2 and no items (the demo lets nobody carry any weight, so C cannot walk anymore once it has the RUBY), a rabbit (EA_ENEMY, 6 hit points) at 900,1000, 8 more rabbits (EA_NEUTRAL) in two rows of four at 700 + 40 * i, 880 + 40 * j, and a pile at
// 640,760 with a RUBY. The orders are direct calls, not actions (those come with WS-13), in the order of this list before the tick:
//   0 A, B, C walk to 900,900, 900,940, 900,980 (through the crowd), 150 C walks to 640,760, 300 it takes the RUBY out of the pile if it is there (Container::RemoveItem, then AddSlotItem into the backpack),
//   310 B walks to 533,360, the place to use the door, 640 it opens the first door of the area (TryUnlock, SetDoorOpen(true, true, its id)),
//   100 A walks to the rabbit with the distance 20, 199 it gets WSWORD of tests/resources/world into the first weapon slot (SetSlotItem, EquipItem), as the FIST of the demo cannot fight, from 200 on until the rabbit is dead A attacks it in every tick (LastTarget and LastTargetPersistent, PerformAttack), 1100 the party goes to ar0110 (Game::MovePCs to 400,400), 1150 it rests (RestParty(NoCheck, 0, 0)), 1250 the end.
static void OrderedTicks(VectorFile& file)
{
	StartWorld(628);
	DemoArea("ar0110");
	Map* map = DemoArea();
	map->FillExplored(true);
	Game* game = core->GetGame();
	std::vector<Actor*> party;
	for (int i = 0; i < 3; ++i) {
		party.push_back(AddMember(map, Point(560 + 40 * i, 900)));
		// protagon carries a RUBY, and the demo lets nobody carry anything, so it could not walk
		for (int slot = 0; slot < int(party[i]->inventory.GetSlotCount()); ++slot) delete party[i]->inventory.RemoveItem(slot);
		party[i]->SetBase(IE_MAXHITPOINTS, 60);
		party[i]->SetBase(IE_HITPOINTS, 60);
		party[i]->SetBase(IE_STR, 18);
		party[i]->SetBase(IE_NUMBEROFATTACKS, 4);
		party[i]->SetBase(IE_TOHIT, 2);
	}
	Actor* prey = AddCreature(map, "rabbit", Point(900, 1000));
	prey->SetBase(IE_EA, EA_ENEMY);
	prey->SetBase(IE_MAXHITPOINTS, 6);
	prey->SetBase(IE_HITPOINTS, 6);
	const ScriptID preyId = prey->GetGlobalID();
	for (int i = 0; i < 8; ++i) AddCreature(map, "rabbit", Point(700 + 40 * (i % 4), 880 + 40 * (i / 4)))->SetBase(IE_EA, EA_NEUTRAL);
	auto* ruby = new CREItem();
	ruby->ItemResRef = "RUBY";
	map->AddItemToLocation(Point(640, 760), ruby);
	Section s(file, "ticks with orders", 200);
	Seed(628);
	Events();
	waitingDamage.clear();
	for (int tick = 0; tick < 1250; ++tick) {
		if (tick == 0) {
			for (int i = 0; i < 3; ++i) party[i]->WalkTo(Point(900, 900 + 40 * i), 0);
		} else if (tick == 100) {
			party[0]->WalkTo(prey->Pos, 0, 20);
		} else if (tick == 150) {
			party[2]->WalkTo(Point(640, 760), 0);
		} else if (tick == 199) {
			auto* sword = new CREItem();
			sword->ItemResRef = "WSWORD";
			const int slot = Inventory::GetWeaponSlot();
			party[0]->inventory.SetSlotItem(sword, slot);
			const bool worn = party[0]->inventory.EquipItem(slot);
			s.Line("{} arms {} {}", tick, int(worn), InventoryLine(party[0]->inventory));
		} else if (tick == 300) {
			Container* pile = map->GetPile(Point(640, 760));
			CREItem* item = pile && pile->inventory.GetSlotCount() ? pile->RemoveItem(0, 0) : nullptr;
			const int answer = item ? party[2]->inventory.AddSlotItem(item, SLOT_ONLYINVENTORY) : -1;
			s.Line("{} takes {} {}", tick, answer, InventoryLine(party[2]->inventory));
		} else if (tick == 310) {
			party[1]->WalkTo(Point(533, 360), 0);
		} else if (tick == 640) {
			Door* door = map->TMap->GetDoor(0);
			const bool free = door->TryUnlock(party[1]);
			if (free) door->SetDoorOpen(true, true, party[1]->GetGlobalID());
			s.Line("{} door {} open {}", tick, int(free), int(door->IsOpen()));
		} else if (tick == 1100) {
			game->MovePCs(ResRef("ar0110"), Point(400, 400), -1);
		} else if (tick == 1150) {
			s.Line("{} rests {}", tick, int(game->RestParty(RestChecks::NoCheck, 0, 0)));
		}
		if (tick >= 200 && tick < 1100) {
			const Actor* target = map->GetActorByGlobalID(preyId);
			if (target && target->ValidTarget(GA_NO_DEAD)) {
				party[0]->objects.LastTarget = party[0]->objects.LastTargetPersistent = preyId;
				party[0]->PerformAttack(game->GameTime);
			}
		}
		GameTick(s, tick);
	}
}

// ---- what Blood does in another way, written to known_differences_world.txt (T625) ----

OPEN(AvatarRow, &CharAnimations::AvatarsRowNum, size_t CharAnimations::*);
OPEN(FindSmoke, &Projectile::GetSmokeAnim, void (Projectile::*)());
OPEN(FixedSurge, &Scriptable::HandleHardcodedSurge, bool (Scriptable::*)(const ResRef&, const Spell*, Actor*));
OPEN(RequestOf, &Movable::pathRequestId, FindPathRequestId Movable::*);

// "crash" also for something that does not end within 5 seconds
static const char* CrashOrEndless(const std::function<void()>& run)
{
	return CrashOrNot(run, true);
}

// The search map of 40x40 free tiles with an actor in tile 20,20 and one neighbour, both NPCs of size 7. The actor is taken off twice: with the list of actors, as immediate searches do it, and with the snapshot, as queued ones do. Then tiles 8 to 32 of the rows 4 to 32: left after the first, right after the second.
// The neighbour is 120 pixels above, 120 pixels to the right, or there but outside of its schedule.
static void KnownSearchMap(VectorFile& file)
{
	StartWorld(830);
	Section s(file, "an actor is taken off the search map (D830)", Section::ALL);
	for (int n = 0; n < 3; ++n) {
		TestGameMap map(std::vector<std::string>(40, std::string(40, '.')));
		Actor* who = map.SpawnActor(7, PathMapFlags::NPC, Point(328, 246));
		Actor* other = map.SpawnActor(7, PathMapFlags::NPC, n ? Point(448, 246) : Point(328, 126));
		if (n == 2) other->appearance = 0;
		TileProps& props = map.GetMap()->tileProps;
		const auto rows = [&props] {
			std::vector<std::string> text;
			for (int y = 4; y <= 32; ++y) {
				text.emplace_back();
				for (int x = 8; x <= 32; ++x) text.back() += bool(props.QuerySearchMap(SearchmapPoint(x, y)) & PathMapFlags::ACTOR) ? 'a' : '.';
			}
			return text;
		};
		std::array<std::vector<std::string>, 2> after;
		for (int i = 0; i < 2; ++i) {
			for (const Actor* one : { who, other }) PathFinder::BlockSearchMapFor(one, props);
			if (i) {
				std::vector<ActorSearchMapData> snapshot;
				for (const Actor* one : { who, other }) snapshot.push_back({ one, one->Pos, one->SMPos, one->circleSize, one->IsPC(), one->BlocksSearchMap() });
				PathFinder::ClearSearchMapFor(snapshot, who, who->Pos, who->SMPos, who->circleSize, props);
			} else {
				PathFinder::ClearSearchMapFor(map.GetMap()->GetAllActors(), who, props);
			}
			after[i] = rows();
		}
		s.Line("{} {}", std::array<const char*, 3> { "above", "beside", "beside, not scheduled" }[n], after[0] == after[1] ? "equal" : "different");
		for (size_t y = 0; y < after[0].size(); ++y) s.Line("{} {}", after[0][y], after[1][y]);
	}
}

// The map, the actor and the neighbour of "beside" above, both neutral. The actor walks to 88,66 and gets the waypoint 296,246, with the seed 570. Then its path in both modes of requests.
// The neighbour is within the circle around the actor, but not in the one around 88,66.
static void KnownWaypoint(VectorFile& file)
{
	StartWorld(830);
	Section s(file, "a waypoint and a neighbour of the actor (D830)", Section::ALL);
	for (const char* mode : { "immediate", "queued" }) {
		PathFinderScheduler::Stop();
		PathFinderScheduler::Start(0, mode);
		TestGameMap map(std::vector<std::string>(40, std::string(40, '.')));
		Actor* who = map.SpawnActor(7, PathMapFlags::NPC, Point(328, 246));
		Actor* other = map.SpawnActor(7, PathMapFlags::NPC, Point(448, 246));
		for (Actor* one : { who, other }) one->SetBase(IE_EA, EA_NEUTRAL);
		Path walk;
		walk.nodes.push_back({ Point(88, 66), E });
		FindPathRequest order;
		order.requestType = FindPathRequestType::WalkTo;
		who->OnPathCalculated(std::move(walk), order);
		Seed(570);
		who->AddWayPoint(Point(296, 246));
		if (who->GetMovementState() == MovementState::FindPathScheduled) {
			// hands the request over, searches, and takes the answer as Movable::DoStep does, but without a step
			PathFinderScheduler::Sync(TestGameLoop::Maps());
			Get(SearchPaths())(0);
			PathFinderScheduler::DrainCompletedPathsEarly();
			const FindPathRequestId id = who->*Get(RequestOf());
			if (!PathFinderScheduler::IsPathCalculated(id)) Fail(__LINE__);
			Path found = PathFinderScheduler::TakeCalculatedPath(id);
			who->OnPathCalculated(std::move(found), PathFinderScheduler::TakeCompletedRequest(id));
		}
		s.Line("{} {}", mode, PathLine(who->GetPath()));
	}
}

static void KnownWorld(VectorFile& file)
{
	World(file, "known search map", [&] { KnownSearchMap(file); });
	World(file, "known waypoint", [&] { KnownWaypoint(file); });

	World(file, "known actions", [&] {
		Map* map = GameWorld("demo", 831);
		Section s(file, "clearing actions but not those of others (D831)", Section::ALL);
		Actor* who = AddCreature(map, "protagon", Point(600, 900));
		for (int own = 0; own < 3; ++own) {
			for (int i = 0; i < 3; ++i) who->AddAction(MakeOrder(63 + i, 1, Point(), i == own));
			s.Line("before {}", QueueOf(who));
			who->ClearActions(1);
			s.Line("after {}", QueueOf(who));
			who->ClearActions(0);
		}
	});

	World(file, "known mirror", [&] {
		StartWorld(832);
		Section s(file, "a mirrored animation in true color (D832)", Section::ALL);
		for (const char* name : { "carot", "swirl" }) {
			const auto animation = gamedata->GetFactoryResourceAs<AnimationFactory>(ResRef(name), IE_BAM_CLASS_ID)->GetCycle(0);
			s.Line("{} {}", name, CrashOrNot([&] { animation->MirrorAnimation(BlitFlags::MIRRORX); }));
		}
	});

	World(file, "known world map", [&] {
		StartWorld(833);
		Section s(file, "the way back to an encounter (D833)", Section::ALL);
		const auto importer = MakePluginHolder<WorldMapMgr>(IE_WMP_CLASS_ID);
		if (!importer->Open(OpenRepoFile(formats + "wmp/two.wmp"), nullptr)) Fail(__LINE__);
		const auto maps = importer->GetWorldMapArray();
		for (size_t i = 0; i < maps->GetMapCount(); ++i) {
			WorldMap& map = *maps->GetWorldMap(i);
			// one way of each map, as each takes two seconds
			bool shown = false;
			for (int from = 0; from < map.GetEntryCount(); ++from) {
				for (int direction = 0; direction < 4; ++direction) {
					map.CalculateDistances(map.GetEntry(from)->AreaName, WMPDirection(direction));
					for (int to = 0; to < map.GetEntryCount(); ++to) {
						if (shown || !EndlessWay(map, to)) continue;
						shown = true;
						const ResRef name = map.GetEntry(to)->AreaName;
						s.Line("map {} from {} {} to {} {}", i, from, direction, to, std::string(CrashOrEndless([&] {
							bool encounter = false;
							map.GetEncounterLink(name, encounter);
						})) == "crash" ? "endless" : "ends");
					}
				}
			}
		}
	});

	World(file, "known sneak attack", [&] {
		Map* map = GameWorld("iwd2", 834);
		Section s(file, "damage of a sneak attack (D834)", Section::ALL);
		Actor* who = AddCreature(map, "protagon", Point(600, 900));
		Actor* target = AddCreature(map, "rabbit", Point(620, 900));
		who->Modified[IE_ALWAYSBACKSTAB] = 1;
		Events();
		WeaponInfo weapon;
		weapon.backstabbing = true;
		for (int immune = 0; immune < 2; ++immune) {
			target->Modified[IE_DISABLEBACKSTAB] = immune;
			Seed(834);
			int dice = 3;
			const int damage = (who->*Get(SneakDamage()))(target, weapon, dice, false);
			s.Line("immune {} damage {}{}", immune, damage, Events());
		}
	});

	World(file, "known avatar", [&] {
		StartWorld(835);
		Section s(file, "an animation in front of the first one (D835)", Section::ALL);
		for (const int id : { 0x10, 0x300 }) {
			const CharAnimations shown(id, 0);
			const size_t row = shown.*Get(AvatarRow());
			s.Line("{:x} row {} is taken for a row {}", id, int64_t(row), int(row != ~0U));
		}
	});

	World(file, "known full backpack", [&] {
		Map* map = GameWorld("bg2", 836);
		Section s(file, "an unusable item and a full backpack (D836)", Section::ALL);
		for (const bool full : { false, true }) {
			Actor* who = AddCreature(map, "protagon", Point(full ? 700 : 600, 900));
			who->BaseStats[IE_CLASS] = who->Modified[IE_CLASS] = 1;
			const Item* armor = gamedata->GetItem(ResRef("WARMOR"), true);
			auto* item = new CREItem();
			item->ItemResRef = "WARMOR";
			item->Usages[0] = 1;
			const int slot = who->inventory.GetArmorSlot();
			who->inventory.SetSlotItem(item, slot);
			for (int i = 0; full && i < 60; ++i) {
				auto* sword = new CREItem();
				sword->ItemResRef = "WSWORD";
				if (who->inventory.AddSlotItem(sword, SLOT_ONLYINVENTORY) != ASI_SUCCESS) break;
			}
			const bool usable = who->Unusable(armor) == HCStrings::count;
			who->inventory.EnforceUsability();
			int left = 0;
			for (int i = 0; i < who->inventory.GetSlotCount(); ++i) left += who->inventory.GetSlotItem(i) && who->inventory.GetSlotItem(i)->ItemResRef == "WARMOR";
			s.Line("full {} usable {} worn {} in the inventory {} on the ground {}", int(full), int(usable), int(who->inventory.GetSlotItem(slot) != nullptr), left, Pile(map, who->Pos));
		}
	});

	World(file, "known opcode", [&] {
		StartWorld(837);
		Section s(file, "an opcode that is not in the table (D837)", Section::ALL);
		for (const ieDword opcode : { 12U, 40000000U }) {
			Effect fx;
			fx.Opcode = opcode;
			s.Line("{} {}", opcode, CrashOrNot([&] { EffectQueue::OverrideTarget(&fx); }));
		}
	});

	World(file, "known cone of cold", [&] {
		Map* map = GameWorld("bg2", 838);
		Section s(file, "the followers of a cone of cold that fills its area (D838)", Section::ALL);
		for (const char* spread : { "SPFLAMES", "SPCCOLDL" }) {
			s.Line("{} {}", spread, CrashOrNot([&] {
				auto pro = core->GetProjectileServer()->CreateDefaultProjectile(~0U);
				auto area = MakeHolder<ProjectileExtension>();
				area->ExplosionRadius = 100;
				area->APFlags = APF_FILL;
				area->Spread = ResRef(spread);
				pro->Extension = area;
				map->AddProjectile(std::move(pro), Point(600, 900), Point(600, 900));
				for (int i = 0; i < 5; ++i) FlightTick(map);
			}));
		}
	});

	World(file, "known smoke", [&] {
		StartWorld(839);
		Section s(file, "a smoke without an animation (D839)", Section::ALL);
		for (const int smoke : { 0x300, 0x7770 }) {
			Projectile pro;
			pro.travelData.flags = TravelData::PTF_SMOKE | TravelData::PTF_TINT | TravelData::PTF_TRANS;
			pro.SmokeAnimID = smoke;
			(pro.*Get(FindSmoke()))();
			s.Line("{:x} flags {:x}", smoke, pro.travelData.flags);
		}
	});

	World(file, "known surge", [&] {
		Map* map = GameWorld("bg2", 840);
		// The files of the surges are not in the repository. Without them C++ casts a spell without a name.
		const std::string bytes = ReadAll(RepoPath("gemrb/tests/resources/world/wmagic1.spl"));
		for (unsigned int row = 0; row < 99; ++row) {
			const ResRef name = gamedata->GetSurgeSpell(row).spell;
			if (name.BeginsWith("SPWM")) WriteAll(pictures + "/" + name.c_str() + ".spl", bytes);
		}
		if (!gamedata->AddSource(pictures, "surges", PLUGIN_RESOURCE_DIRECTORY)) Fail(__LINE__);
		Section s(file, "a wild surge that rolls again, for a place (D840)", Section::ALL);
		const Spell* spell = gamedata->GetSpell(ResRef("WMAGIC1"));
		for (const bool place : { false, true }) {
			std::string text;
			for (int seed = 1; seed <= 12; ++seed) {
				Actor* who = AddCreature(map, "protagon", Point(600, 900));
				Actor* other = AddCreature(map, "rabbit", Point(700, 900));
				Seed(seed);
				who->SetSpellResRef(ResRef("WMAGIC1"));
				who->objects.LastTargetPos = other->Pos;
				who->objects.LastSpellTarget = place ? 0 : other->GetGlobalID();
				(who->*Get(FixedSurge()))(ResRef("3.1"), spell, who);
				text += fmt::format(" {}", (map->*Get(ProjectilesOf())).size());
				RemoveAll(map, { who, other });
			}
			s.Line("at {}, projectiles{}", place ? "a place" : "an actor", text);
		}
	});

	World(file, "known door flags", [&] {
		StartWorld(841);
		PlayAs("iwd2");
		Section s(file, "doors of an area of IWD2 without SaveAsOriginal (D841)", Section::ALL);
		const std::string bytes = WithoutTiles(ReadAll(RepoPath(formats + "are/iwd2.are")));
		for (const int original : { 1, 0 }) {
			core->config.SaveAsOriginal = original;
			const Map* map = LoadArea(bytes);
			std::string text;
			for (const auto& door : map->TMap->GetDoors()) text += fmt::format(" {:x}", door->Flags);
			s.Line("{} flags{}", original, text);
		}
	});

	// A door as in Doors opens on a rabbit at 440,918. The mark of a protagon at 440,930 lies on the same tile, so it has to go to another one. Then the protagon goes to 600,900, which paints the marks of its neighbours again.
	World(file, "known pushed actor", [&] {
		Map* map = GameWorld("demo", 842);
		Section s(file, "an actor that a door pushes away (D842)", Section::ALL);
		const auto door = map->TMap->AddDoor(ResRef("DOOR"), ieVariable("door"), 0, 0, {}, DoorTrigger(Box(400, 900, 60, 20), {}, Box(400, 900, 20, 60), {}));
		door->SetMap(map);
		for (int y = 900; y < 960; y += 12) {
			if (y < 920) {
				for (int x = 400; x < 460; x += 16) door->open_ib.emplace_back(Point(x, y));
			}
			for (int x = 400; x < 420; x += 16) door->closed_ib.emplace_back(Point(x, y));
		}
		door->toOpen[0] = Point(370, 910);
		door->toOpen[1] = Point(490, 910);
		door->UpdateDoor();
		const Point old(440, 918);
		Actor* who = AddCreature(map, "rabbit", old);
		Actor* other = AddCreature(map, "protagon", Point(440, 930));
		Seed(842);
		door->SetDoorOpen(true, true, 0);
		s.Line("pushed from {} to {}, the other one is at {}", Str(old), Str(who->Pos), Str(other->Pos));
		other->MoveTo(Point(600, 900));
		for (const Point& place : { old, Point(who->Pos) }) {
			s.Line("{} marked {} found {}", Str(place), int(bool(map->tileProps.QuerySearchMap(SearchmapPoint(place)) & PathMapFlags::ACTOR)), int(map->GetActor(place, 0) == who));
		}
	});

	World(file, "known pile", [&] {
		Map* map = GameWorld("bg2", 843);
		Section s(file, "an item without a file on a pile (D843)", Section::ALL);
		const Point place(605, 945);
		for (const char* name : { "RUBY", "RUBY", "NOSUCH" }) {
			auto* item = new CREItem();
			item->ItemResRef = ResRef(name);
			map->AddItemToLocation(place, item);
		}
		Container* pile = map->GetPile(place);
		for (int taken = 0; taken < 2; ++taken) {
			if (taken) delete pile->RemoveItem(0, 0);
			std::string items;
			for (int i = 0; i < pile->inventory.GetSlotCount(); ++i) items += " " + Text(pile->inventory.GetSlotItem(i)->ItemResRef);
			std::string icons;
			for (const auto& icon : pile->groundicons) icons += icon ? " 1" : " 0";
			s.Line("items{} pictures{}", items, icons);
		}
	});

	// A text over a protagon at 600,900 begins at the tick 4294960 and lasts for 90 ticks. The line: tick, shown, start of the text, events.
	World(file, "known long game", [&] {
		Map* map = GameWorld("demo", 844);
		Manager();
		Section s(file, "a text over a head after 4294967 ticks (D844)", Section::ALL);
		Actor* who = AddCreature(map, "protagon", Point(600, 900));
		OverHeadText& head = who->overHead;
		Events();
		printing = true;
		core->GetGame()->GameTime = 4294960;
		head.SetText(u"Hello", true, true, Color(10, 20, 30, 255));
		for (const ieDword tick : { 4294960U, 4294967U, 4294968U, 4295049U, 4295050U }) {
			core->GetGame()->GameTime = tick;
			head.Draw();
			s.Line("{} {} {}{}", tick, int(head.IsDisplaying()), (head.*Get(MessagesOf()))[0].timeStartDisplaying, Events());
		}
		printing = false;
	});
}

// ---- stage 11: drawn actors, paper dolls, boxes and sounds of animations (T614, T615, T650 to T652, D860 to D874) ----

OPEN(TalkTarget, &DialogHandler::targetID, ScriptID DialogHandler::*);
OPEN(InfraOf, &Game::hasInfra, bool Game::*);
OPEN(CircleShown, &Actor::ShouldDrawCircle, bool (Actor::*)() const);
OPEN(HeatShown, &Actor::HasBodyHeat, bool (Actor::*)() const);
OPEN(AnimsOf, &Actor::anims, std::unique_ptr<CharAnimations> Actor::*);
OPEN(TablesOf, &GameData::tables, ResRefMap<AutoTable> GameData::*);
OPEN(SourceOf, &PlaybackHandle::source, Holder<SoundSourceHandle> PlaybackHandle::*);

// With "x" and "y" for a mirrored one. One without a name is a round light: its size and the alpha in its middle.
static std::string PictureName(const Sprite2D* picture)
{
	if (!picture) return "none";
	const auto name = spriteNames.find(picture);
	if (name == spriteNames.end()) return fmt::format("light{}x{}*{}", picture->Frame.w, picture->Frame.h, picture->GetPixel(Point(picture->Frame.w / 2, picture->Frame.h / 2)).a);
	return fmt::format("{}{}{}", name->second, picture->renderFlags & BlitFlags::MIRRORX ? "x" : "", picture->renderFlags & BlitFlags::MIRRORY ? "y" : "");
}

namespace GemRB {

void Video::BlitGameSpriteWithPalette(const Holder<Sprite2D>& spr, const Holder<Palette>& pal, const Point& p, BlitFlags flags, Color tint)
{
	if (partsDrawn && showsPictures) return partsDrawn->push_back(fmt::format("{}@{}/{:x}/{:08x}/{}", PictureName(spr.get()), ::Str(p), uint32_t(flags), tint.Packed(), pal ? fmt::format("{:016x}", PaletteHash(pal)) : "own"));
	if (partsDrawn) return partsDrawn->push_back(fmt::format("{}@{}/{:x}/{:08x}/{}", spriteNames.at(spr.get()), ::Str(p), uint32_t(flags), tint.Packed(), pal ? std::to_string(pal->GetColorAt(1).a) : "own"));
	Original<void (*)(Video*, const Holder<Sprite2D>&, const Holder<Palette>&, const Point&, BlitFlags, Color)>("_ZN5GemRB5Video25BlitGameSpriteWithPaletteERKSt10shared_ptrINS_8Sprite2DEERKS1_INS_7PaletteEERKNS_5PointENS_9BlitFlagsENS_5ColorE")(this, spr, pal, p, flags, tint);
}

void Selectable::DrawCircle(const Point& p) const
{
	if (!partsDrawn) return Original<void (*)(const Selectable*, const Point&)>("_ZNK5GemRB10Selectable10DrawCircleERKNS_5PointE")(this, p);
	if (circleSize > 0) partsDrawn->push_back("circle@" + ::Str(Pos - p));
}

void GameControl::DrawTargetReticle(const Movable* target, const Point& p, int offset) const
{
	if (partsDrawn) return partsDrawn->push_back("reticle@" + ::Str(p));
	Original<void (*)(const GameControl*, const Movable*, const Point&, int)>("_ZNK5GemRB11GameControl17DrawTargetReticleEPKNS_7MovableERKNS_5PointEi")(this, target, p, offset);
}

}

using Cycles = std::vector<std::vector<int>>;

// A BAM file. Each cycle lists its pictures. The names are in lower case.
static void AddPictures(const std::string& name, const std::vector<Holder<Sprite2D>>& pictures, const Cycles& cycles)
{
	std::vector<AnimationFactory::CycleEntry> entries;
	std::vector<Animation::index_t> table;
	for (const auto& cycle : cycles) {
		entries.push_back({ Animation::index_t(cycle.size()), Animation::index_t(table.size()) });
		table.insert(table.end(), cycle.begin(), cycle.end());
	}
	for (size_t i = 0; i < pictures.size(); ++i) {
		if (pictures[i]) spriteNames[pictures[i].get()] = fmt::format("{}:{}", name, i);
	}
	gamedata->AddFactoryResource<AnimationFactory>(ResRef(name), pictures, std::move(entries), std::move(table));
}

// A BAM file with the palette of carot.bam and four pictures. The boxes, with the origin inside of the picture as x,y: 3,9 10x12; -2,4 6x5; 1,1 2x2; the last one is missing.
static void AddBoxes(const std::string& name, const Cycles& cycles)
{
	const auto carot = gamedata->GetFactoryResourceAs<AnimationFactory>(ResRef("carot"), IE_BAM_CLASS_ID);
	std::vector<Holder<Sprite2D>> pictures;
	for (const Region& box : { Region(3, 9, 10, 12), Region(-2, 4, 6, 5), Region(1, 1, 2, 2) }) {
		pictures.push_back(carot->GetFrameWithoutCycle(0)->copy());
		pictures.back()->Frame = box;
	}
	pictures.push_back(nullptr);
	AddPictures(name, pictures, cycles);
}

// Two pictures in true color, 4x4 each
static void AddTrueColor(const std::string& name, const Cycles& cycles)
{
	AddPictures(name, { HostSprite(Inputs { 1 }, false, Region(0, 0, 4, 4)), HostSprite(Inputs { 2 }, false, Region(0, 0, 4, 4)) }, cycles);
}

static void AddCellFiles()
{
	AddBoxes("one", { { 0, 1, 2 } });
	AddBoxes("two", { { 0, 1 }, { 1, 2, 0 } });
	AddBoxes("three", { { 0, 1 }, { 1, 2, 0 }, { 2, 1 } });
	AddBoxes("pair", { { 0, 0, 0 }, { 1 }, std::vector<int>(10, 0), { 2, 1 } });
	AddBoxes("long", { std::vector<int>(10, 0) });
}

enum StageAvatar { PLAIN = 1,
		   ANKHEG,
		   DRESSED,
		   COLD };

// The first four rows of the avatars are replaced, with these files (100 equal cycles each) in all armors, no palette type and no changed stances:
//   1 plain: body (pictures 0,1,2), type 1, circle 2    2 ankheg: ankh, type 17, circle 3, with g1 and g2 (0,1,2), dg1 and dg2 (1,2)
//   3 dressed: old, type 6, circle 2, size L, shadow shad, with oldg1 (0,1,2), wpls1g1 (1,2), wplh1g1 (2), shadg1 (1,0)
//   4 cold: as 1 with the flag 1
// For the east the files of 2 and 3 are there again with an "e" at the end and the same pictures.
static void AddAvatars()
{
	struct Row {
		const char* prefix;
		int type;
		int circle;
		char size;
		int flags;
		const char* shadow;
	};
	const std::vector<Row> rows { { "BODY", IE_ANI_ONE_FILE, 2, 0, 0, "" }, { "ANKH", IE_ANI_TWO_PIECE, 3, 0, 0, "" }, { "OLD", IE_ANI_TWENTYTWO, 2, 'L', 0, "SHAD" },
				      { "BODY", IE_ANI_ONE_FILE, 2, 0, AV_NO_BODY_HEAT, "" } };
	for (size_t i = 0; i < rows.size(); ++i) {
		AvatarStruct row;
		row.AnimID = i + 1;
		for (ResRef& prefix : row.Prefixes) prefix = ResRef(rows[i].prefix);
		row.AnimationType = rows[i].type;
		row.CircleSize = rows[i].circle;
		row.Size = rows[i].size;
		row.Flags = rows[i].flags;
		row.ShadowAnimation = ResRef(rows[i].shadow);
		for (int j = 0; j < MAX_ANIMS; ++j) row.StanceOverride[j] = j;
		const_cast<AvatarStruct&>(CharAnimations::GetAvatarStruct(i)) = row;
	}
	const auto add = [](const std::string& name, const std::vector<int>& cycle) { AddBoxes(name, Cycles(100, cycle)); };
	add("body", { 0, 1, 2 });
	for (const char* east : { "", "e" }) {
		for (const char* name : { "ankhg1", "ankhg2", "oldg1" }) add(std::string(name) + east, { 0, 1, 2 });
		for (const char* name : { "ankhdg1", "ankhdg2", "wpls1g1" }) add(std::string(name) + east, { 1, 2 });
		add(std::string("wplh1g1") + east, { 2 });
		add(std::string("shadg1") + east, { 1, 0 });
	}
}

// A protagon at 600,500 with one of the avatars, the stance awake and orientation 0. The dressed one has the weapon S1 and the helmet H1.
static Actor* AddShown(Map* map, StageAvatar avatar)
{
	Actor* who = AddCreature(map, "protagon", Point(600, 500));
	who->WeaponRef = AnimRef(avatar == DRESSED ? "S1" : "");
	who->HelmetRef = AnimRef(avatar == DRESSED ? "H1" : "");
	who->ShieldRef = AnimRef("");
	who->SetAnimationID(avatar);
	who->SetStanceDirect(IE_ANI_AWAKE);
	who->SetOrientation(S, false);
	who->SetInternalFlag(IF_VISIBLE, BitOp::OR);
	return who;
}

static std::unique_ptr<ScriptedAnimation> CellOf(const char* name)
{
	auto cell = std::make_unique<ScriptedAnimation>();
	cell->LoadAnimationFactory(*gamedata->GetFactoryResourceAs<AnimationFactory>(ResRef(name), IE_BAM_CLASS_ID));
	return cell;
}

// The tiles 20 to 55 of the rows 25 to 60 are free and level.
static void LevelGround(Map* map)
{
	for (int y = 25; y <= 60; ++y) {
		for (int x = 20; x <= 55; ++x) {
			const SearchmapPoint tile(Point(x * 16, y * 12));
			map->tileProps.SetTileProp(tile, TileProps::Property::SEARCH_MAP, uint8_t(PathMapFlags::PASSABLE));
			map->tileProps.SetTileProp(tile, TileProps::Property::ELEVATION, 128);
		}
	}
}

// Inputs 650. ar0100, a member of the party at 1000,900. 150 cases, each with a new actor of AddShown and new ground of LevelGround. "a of b" is pick(0,b-1) < a. Draws:
// avatar from plain, ankheg, dressed and cold; stance from 1,4,5,6,7,9,10,14; orientation 0 to 15; mirror images 0 to 8; rate of movement 0 to 20; state: blurred if 1 of 3, invisible if 1 of 4,
// frozen (0x40) if 1 of 8, dead (0x800) if 1 of 10; translucent if 1 of 4, then 0 to 300; allegiance from 2,30,31,128,255; no circle if 1 of 2; held if 1 of 10; targeted by the member (LastTarget) if 1 of 4;
// half transparent (appearance 2) if 1 of 4; locked palette if 1 of 8; translucent shadows if 1 of 2; height of the ground below the actor if 1 of 4, then 0 to 255;
// 0 to 6 other tiles, each x 34 to 40, y 38 to 44 and flags from 0,1,2,4,8,33,64,129; kind of the area 0 to 1 (outdoor), dream (8) if 1 of 4; hour 0 to 23; infravision of the party if 3 of 4; RULES_3ED if 1 of 2;
// flags of drawing from 8, 0x11000008, 0x800000, 0x2080008, 2.
// Then 0 to 3 scripted animations: file from one, two, three, pair and long (as CellOf), offsets x -9 to 9, y -6 to 6, z 0 to 9, higher by the actor (4) if 1 of 4, never covered (0x40) if 1 of 4,
// each of the drawing flags 2, 8, 0x800, 0x1000, 0x80000, 0x2000000 and 0x30000 if 1 of 5, and the color as r, g, b, a 0 to 255. The other part of a pair keeps its values.
// The level of feedback is 6, nothing is frozen. 5 steps of 67 ms, the first one too: "n step shown, box of the body, box of all", then what is drawn, in order, in the view 100,50 640x480 with the light 128,64,255,77 and the tint 10,20,30,255.
// A picture is file:number@x,y/flags/tint/alpha of the color 1 of its palette, "own" without a palette. A circle and a reticle have only their place.
static void DrawnActors(VectorFile& file)
{
	Map* map = GameWorld("demo", 650);
	AddAvatars();
	AddCellFiles();
	Inputs in { 650 };
	Section s(file, "drawn actors");
	Game* game = core->GetGame();
	GameControl* gc = core->GetGameControl();
	gc->SetDialogueFlags(0, BitOp::SET);
	core->GetDictionary().Set("GUI Feedback Level", 6);
	Actor* member = AddMember(map, Point(1000, 900));
	const auto chance = [&in](int a, int b) { return in.pick(0, b - 1) < a; };
	for (int n = 0; n < 150; ++n) {
		static const std::array<StageAvatar, 4> avatars { PLAIN, ANKHEG, DRESSED, COLD };
		Actor* who = AddShown(map, avatars[in.pick(0, 3)]);
		// AddActor marks the tiles below the actor
		LevelGround(map);
		static const std::array<int, 8> stances { 1, 4, 5, 6, 7, 9, 10, 14 };
		who->SetStanceDirect(stances[in.pick(0, 7)]);
		who->SetOrientation(orient_t(in.pick(0, 15)), false);
		who->Modified[IE_MIRRORIMAGES] = in.pick(0, 8);
		who->Modified[IE_MOVEMENTRATE] = in.pick(0, 20);
		ieDword state = chance(1, 3) ? STATE_BLUR : 0;
		if (chance(1, 4)) state |= STATE_INVISIBLE;
		if (chance(1, 8)) state |= STATE_FROZEN;
		if (chance(1, 10)) state |= STATE_DEAD;
		who->Modified[IE_STATE_ID] = state;
		who->Modified[IE_TRANSLUCENT] = chance(1, 4) ? in.pick(0, 300) : 0;
		static const std::array<int, 5> allegiances { 2, 30, 31, 128, 255 };
		who->Modified[IE_EA] = allegiances[in.pick(0, 4)];
		who->Modified[IE_NOCIRCLE] = chance(1, 2);
		who->Modified[IE_HELD] = chance(1, 10);
		member->objects.LastTarget = chance(1, 4) ? who->GetGlobalID() : 0;
		who->AppearanceFlags = chance(1, 4) ? APP_HALFTRANS : 0;
		who->GetAnims()->lockPalette = chance(1, 8);
		CFGCache.translucentShadows = chance(1, 2);
		if (chance(1, 4)) map->tileProps.SetTileProp(SearchmapPoint(who->Pos), TileProps::Property::ELEVATION, uint8_t(in.pick(0, 255)));
		const int tiles = in.pick(0, 6);
		for (int i = 0; i < tiles; ++i) {
			const int x = in.pick(34, 40);
			const int y = in.pick(38, 44);
			static const std::array<int, 8> kinds { 0, 1, 2, 4, 8, 33, 64, 129 };
			map->tileProps.SetTileProp(SearchmapPoint(Point(x * 16, y * 12)), TileProps::Property::SEARCH_MAP, uint8_t(kinds[in.pick(0, 7)]));
		}
		map->AreaType = MapEnv(in.pick(0, 1));
		map->AreaFlags = chance(1, 4) ? AF_DREAM : 0;
		game->GameTime = in.pick(0, 23) * 4500;
		game->*Get(InfraOf()) = chance(3, 4);
		Toggle(GFFlags::RULES_3ED, chance(1, 2));
		static const std::array<uint32_t, 5> drawing { 8, 0x11000008, 0x800000, 0x2080008, 2 };
		const BlitFlags flags = BlitFlags(drawing[in.pick(0, 4)]);
		const int cells = in.pick(0, 3);
		for (int i = 0; i < cells; ++i) {
			static const std::array<const char*, 5> names { "ONE", "TWO", "THREE", "PAIR", "LONG" };
			auto cell = CellOf(names[in.pick(0, 4)]);
			cell->XOffset = in.pick(-9, 9);
			cell->YOffset = in.pick(-6, 6);
			cell->ZOffset = in.pick(0, 9);
			if (chance(1, 4)) cell->SequenceFlags |= IE_VVC_HEIGHT;
			if (chance(1, 4)) cell->SequenceFlags |= IE_VVC_NOCOVER;
			for (const uint32_t flag : { 2, 8, 0x800, 0x1000, 0x80000, 0x2000000, 0x30000 }) {
				if (chance(1, 5)) cell->Transparency |= flag;
			}
			const int r = in.pick(0, 255);
			const int g = in.pick(0, 255);
			const int b = in.pick(0, 255);
			cell->Tint = Color(uint8_t(r), uint8_t(g), uint8_t(b), uint8_t(in.pick(0, 255)));
			who->AddVVCell(std::move(cell));
		}
		for (int step = 0; step < 5; ++step) {
			worldClock += 67;
			const bool shown = who->UpdateDrawingState();
			std::vector<std::string> parts;
			partsDrawn = &parts;
			who->Draw(Region(100, 50, 640, 480), Color(128, 64, 255, 77), Color(10, 20, 30, 255), flags);
			partsDrawn = nullptr;
			std::string text;
			for (const auto& part : parts) text += " " + part;
			s.Line("{} {} {} {} {}{}", n, step, int(shown), Str(who->BBox), Str(who->drawingRegion), text);
		}
		Toggle(GFFlags::RULES_3ED, false);
		map->RemoveActor(who);
	}
}

// Inputs 6500. A member of the party at 1000,900 and one plain, one ankheg and one cold actor of AddShown. 400 cases. "a of b" is pick(0,b-1) < a. Draws: which of the three; stance walk (10) if 1 of 2, or awake;
// no circle if 1 of 10; state from 0, 0x10 (invisible), 0x40, 0x80, 0x800 and 0x20000000; really died if 1 of 10; allegiance from 2,4,6,7,30,31,128,199,200,255; cutscene if 1 of 4; the target of the talk if 1 of 3; talking if 1 of 3;
// frozen scripts if 1 of 5; hovered if 1 of 4; selected if 1 of 4; targeted by the member with LastTarget if 1 of 4; level of feedback 0 to 7; JOURNAL_HAS_SECTIONS if 1 of 2; no reticle (16) if 1 of 4; goal at 700,500 if 1 of 2, or its own place.
// "n ShouldDrawCircle ShouldDrawReticle HasBodyHeat"
static void CirclesOfActors(VectorFile& file)
{
	Map* map = GameWorld("demo", 6500);
	AddAvatars();
	Inputs in { 6500 };
	Section s(file, "circles of actors");
	GameControl* gc = core->GetGameControl();
	Actor* member = AddMember(map, Point(1000, 900));
	const std::array<Actor*, 3> actors { AddShown(map, PLAIN), AddShown(map, ANKHEG), AddShown(map, COLD) };
	const auto chance = [&in](int a, int b) { return in.pick(0, b - 1) < a; };
	const auto change = [&chance](int a, int b) { return chance(a, b) ? BitOp::OR : BitOp::NAND; };
	for (int n = 0; n < 400; ++n) {
		Actor* who = actors[in.pick(0, 2)];
		who->SetStanceDirect(chance(1, 2) ? IE_ANI_WALK : IE_ANI_AWAKE);
		who->Modified[IE_NOCIRCLE] = chance(1, 10);
		static const std::array<ieDword, 6> states { 0, 0x10, 0x40, 0x80, 0x800, 0x20000000 };
		who->Modified[IE_STATE_ID] = states[in.pick(0, 5)];
		who->SetInternalFlag(IF_REALLYDIED, change(1, 10));
		static const std::array<int, 10> allegiances { 2, 4, 6, 7, 30, 31, 128, 199, 200, 255 };
		who->Modified[IE_EA] = allegiances[in.pick(0, 9)];
		gc->SetScreenFlags(ScreenFlags::Cutscene, change(1, 4));
		(*gc->dialoghandler).*Get(TalkTarget()) = chance(1, 3) ? who->GetGlobalID() : 0;
		gc->SetDialogueFlags(DF_IN_DIALOG, change(1, 3));
		gc->SetDialogueFlags(DF_FREEZE_SCRIPTS, change(1, 5));
		who->SetOver(chance(1, 4));
		who->Selected = chance(1, 4);
		member->objects.LastTarget = chance(1, 4) ? who->GetGlobalID() : 0;
		core->GetDictionary().Set("GUI Feedback Level", in.pick(0, 7));
		Toggle(GFFlags::JOURNAL_HAS_SECTIONS, chance(1, 2));
		who->SetInternalFlag(IF_NORETICLE, change(1, 4));
		who->Destination = chance(1, 2) ? Point(700, 500) : who->Pos;
		s.Line("{} {} {} {}", n, int((who->*Get(CircleShown()))()), int(who->ShouldDrawReticle()), int((who->*Get(HeatShown()))()));
	}
}

// The answer of a search: a path of one step, or none
static void AnswerPath(Actor* who, FindPathRequestType type, bool found, const Point& goal)
{
	Path walk;
	if (found) walk.nodes.push_back({ goal, E });
	FindPathRequest order;
	order.requestType = type;
	order.source = who->Pos;
	order.destination = goal;
	who->OnPathCalculated(std::move(walk), order);
}

// No inputs, seed 651. Avatar plain and ankheg, type of the request 0 to 3, stance from 1,5,7,9,10,14,15, an old path 0 to 1 (the answer of a WalkTo to 800,500), a new one 0 to 1 (to 700,500), ClearPath with 0 to 1.
// The stance is set after the old path, with a wait of 0. "avatar type stance old new: stance wait movement" after OnPathCalculated, then ", " and the same after ClearPath.
// Then IsInvisibleTo another protagon, for avatar, stance 1 and 10, state 0, 0x10 and STATE_INVIS2, IWD2 0 to 1, seen by the party (MC_SEENPARTY) 0 to 1, talking 0 to 1, a checker who sees the invisible 0 to 1:
// "avatar stance state in hexadecimal iwd2", then for the other three in this order a number with the answer for the flags 0 to 3 (the first flag is the lowest bit).
static void Ankhegs(VectorFile& file)
{
	Map* map = GameWorld("demo", 651);
	AddAvatars();
	Section s(file, "ankhegs");
	core->GetGameControl()->SetDialogueFlags(0, BitOp::SET);
	Actor* checker = AddCreature(map, "protagon", Point(1000, 900));
	const std::array<Actor*, 2> actors { AddShown(map, PLAIN), AddShown(map, ANKHEG) };
	const auto now = [](const Actor* who) { return fmt::format("{} {} {}", who->GetStance(), who->GetWait(), int(who->GetMovementState())); };
	for (int avatar = 0; avatar < 2; ++avatar) {
		Actor* who = actors[avatar];
		for (int type = 0; type < 4; ++type) {
			for (const int stance : { 1, 5, 7, 9, 10, 14, 15 }) {
				for (int n = 0; n < 8; ++n) {
					who->ClearPath(false);
					if (n & 4) AnswerPath(who, FindPathRequestType::WalkTo, true, Point(800, 500));
					who->SetStanceDirect(stance);
					who->SetWait(0);
					AnswerPath(who, FindPathRequestType(type), n & 2, Point(700, 500));
					const std::string after = now(who);
					who->ClearPath(n & 1);
					s.Line("{} {} {} {} {} {}: {}, {}", avatar, type, stance, n >> 2, n >> 1 & 1, n & 1, after, now(who));
				}
			}
		}
	}
	for (int avatar = 0; avatar < 2; ++avatar) {
		Actor* who = actors[avatar];
		for (const int stance : { 1, 10 }) {
			who->SetStanceDirect(stance);
			for (const ieDword state : { ieDword(0), ieDword(STATE_INVISIBLE), ieDword(STATE_INVIS2) }) {
				who->Modified[IE_STATE_ID] = state;
				for (int iwd2 = 0; iwd2 < 2; ++iwd2) {
					third = iwd2;
					std::string text;
					for (int n = 0; n < 8; ++n) {
						who->Modified[IE_MC_FLAGS] = n & 4 ? MC_SEENPARTY : 0;
						core->GetGameControl()->SetDialogueFlags(n & 2 ? DF_IN_DIALOG : 0, BitOp::SET);
						checker->Modified[IE_SEEINVISIBLE] = n & 1;
						int answers = 0;
						for (int flags = 0; flags < 4; ++flags) answers |= int(who->IsInvisibleTo(checker, flags)) << flags;
						text += fmt::format(" {}", answers);
					}
					s.Line("{} {} {:x} {}{}", avatar, stance, state, iwd2, text);
				}
			}
		}
	}
}

// Inputs 652. 60 files DOLL00 to DOLL59 as AddBoxes makes them, with the cycle 0 of 2 to 6 pictures 0 to 2 and the cycle 1 of the pictures 0 and 1.
// Draws: the number of pictures of the cycle 0 and each of them; seven colors of four bytes 0 to 255 each, the lowest first; no colors if pick(0,3) is 0; the part 0 to 4; translucent shadows 0 to 1.
// "n same" if the cycle 0 has no two different pictures (D865), else "n part shadows", box and hash of the palette of the first and of the second picture. The hash is that of the section "palettes of bg2".
static void PaperDolls(VectorFile& file)
{
	StartWorld(652);
	Inputs in { 652 };
	Section s(file, "paper dolls");
	for (int n = 0; n < 60; ++n) {
		const std::string name = fmt::format("doll{:02}", n);
		std::vector<int> cycle(in.pick(2, 6));
		for (int& picture : cycle) picture = in.pick(0, 2);
		AddBoxes(name, { cycle, { 0, 1 } });
		std::array<ieDword, 7> colors {};
		for (ieDword& color : colors) {
			for (int i = 0; i < 4; ++i) color |= ieDword(in.pick(0, 255)) << (8 * i);
		}
		const bool plain = !in.pick(0, 3);
		const int part = in.pick(0, 4);
		const int shadows = in.pick(0, 1);
		if (std::set<int>(cycle.begin(), cycle.end()).size() == 1) {
			s.Line("{} same", n);
			continue;
		}
		core->GetDictionary().Set("Translucent Shadows", shadows);
		Holder<Sprite2D> second;
		const auto first = GetPaperdollImage(ResRef(name), plain ? nullptr : colors.data(), second, part);
		s.Line("{} {} {} {} {:016x} {} {:016x}", n, plain ? "-" : std::to_string(part), shadows, Str(first->Frame), PaletteHash(first->GetPalette()), Str(second->Frame), PaletteHash(second->GetPalette()));
	}
}

// Inputs 6142. 100 times: a palette of 256 colors, each r, g, b and a 0 to 255, then r, g and b 0 to 255 of the change. Its type is n % 4, its speed -1.
// "n type hash" of SetupGlobalRGBModification. The hash is that of the section "palettes of bg2".
static void StaticChanges(VectorFile& file)
{
	StartWorld(6142);
	Inputs in { 6142 };
	Section s(file, "changes of all colors that stand still");
	for (int n = 0; n < 100; ++n) {
		Palette::Colors colors;
		for (Color& c : colors) {
			for (uint8_t* part : { &c.r, &c.g, &c.b, &c.a }) *part = uint8_t(in.pick(0, 255));
		}
		RGBModifier mod;
		mod.type = RGBModifier::Type(n % 4);
		mod.speed = -1;
		for (uint8_t* part : { &mod.rgb.r, &mod.rgb.g, &mod.rgb.b }) *part = uint8_t(in.pick(0, 255));
		const auto changed = MakeHolder<Palette>(SetupGlobalRGBModification(MakeHolder<Palette>(colors.begin(), colors.end()), mod));
		s.Line("{} {} {:016x}", n, n % 4, PaletteHash(changed));
	}
}

// A sound that is played for a number of steps, or until it no longer loops
struct PlayingSound : SoundSourceHandle {
	int number;
	int left;
	bool loop;
	AudioPoint place;

	PlayingSound(int number, int left, bool loop)
		: number(number), left(left), loop(loop) {}
	bool operator==(const SoundSourceHandle& other) override { return this == &other; }
	bool Enqueue(Holder<SoundBufferHandle>) override { return true; }
	const AudioPoint& GetPosition() const override { return place; }
	bool HasFinishedPlaying() const override { return left <= 0; }
	bool IsSpatial() const override { return true; }
	void Reconfigure(const AudioPlaybackConfig&) override {}
	void Stop() override { Seen("stop {}", number); }
	void StopLooping() override
	{
		loop = false;
		Seen("end loop {}", number);
	}
	void SetOccluded(bool) override {}
	void SetPitch(int) override {}
	void SetPosition(const AudioPoint& p) override { Seen("move {} {},{},{}", number, p.x, p.y, p.z); }
	void SetVolume(int) override {}
};

// Without a table for the phase the box is undefined (D871).
static std::string CellBox(const ScriptedAnimation& cell)
{
	const auto known = [](const ScriptedAnimation& one) { return one.Phase >= P_ONSET && one.Phase <= P_RELEASE; };
	return known(cell) && (!cell.twin || known(*cell.twin)) ? Str(cell.DrawingRegion()) : "-";
}

// Inputs and seed 6150. Files BOXES01 to BOXES17 as AddBoxes makes them: 1 to 16 cycles, cycle c has c % 4 + 2 pictures, the picture f is (c + f) % 3; the last file has 4 cycles, of which the third is empty.
// 80 animations, in turn from a BAM and from a VVC, as in the section "scripted animations". Draws: the file 1 to 17. For a VVC then: each of the drawing flags 0x10, 0x20, 0x10000 and 0x20000 if pick(0,3) is 0; loop 0 to 1 (with 8);
// light spot (2) if pick(0,3) is 0; x and y offset -20 to 20; frame rate 0 to 40; number of orientations from 0, 1, 5, 9, 16; orientation 0 to 15; a fixed face (8) if pick(0,3) is 0; z offset -5 to 30;
// light 10 to 30 (both sizes) and 0 to 255; duration -1 to 40; the first, hold and release sequence 0 to 4. For a BAM: "gettwin" 0 to 2 (0 if the file is above 6), offsets x and y -20 to 20, z -5 to 30.
// Then for both: the sounds ONSET, HOLD and RELEASE with SetSound if pick(0,1) each; delay 0 to 3; default duration 0 to 30 after the time of the game; once 0 to 1. It is at 600,900.
// "n made draws <number>": those since the last line, all from the files. Then steps until it ends, at most 40: the clock advances 33 ms, the game one tick; a new place, x and y 500 to 700, if pick(0,3) is 0; the orientation is n % 16.
// "n step ended box, events". A sound that starts is the next one of the section, from 1, and plays for pick(1,12) steps. It counts them down before each step, but not while it loops.
// "move <sound> x,y,z", "end loop <sound>" and "stop <sound>" are the orders that it gets. At last the animation is deleted: "n gone, events".
static void BoxesAndSounds(VectorFile& file)
{
	StartWorld(6150);
	DemoArea();
	Inputs in { 6150 };
	Section s(file, "boxes and sounds of scripted animations");
	for (int i = 1; i <= 17; ++i) {
		Cycles cycles(i == 17 ? 4 : i);
		for (size_t c = 0; c < cycles.size(); ++c) {
			if (i == 17 && c == 2) continue;
			for (size_t f = 0; f < c % 4 + 2; ++f) cycles[c].push_back(int(c + f) % 3);
		}
		AddBoxes(fmt::format("boxes{:02}", i), cycles);
	}
	Game* game = core->GetGame();
	int sounds = 0;
	Draws();
	for (int n = 0; n < 80; ++n) {
		const int number = in.pick(1, 17);
		const ResRef name(fmt::format("BOXES{:02}", number));
		std::unique_ptr<ScriptedAnimation> cell;
		if (n % 2) {
			std::string bytes = "VVC V1.0" + std::string(name.c_str(), 8) + std::string(0x1e4, '\0');
			const auto put = [&bytes](size_t at, uint32_t value) { bytes = Patched(bytes, at, value); };
			uint32_t drawing = 0;
			for (const int flag : { 0x10, 0x20, 0x10000, 0x20000 }) {
				if (!in.pick(0, 3)) drawing |= flag;
			}
			put(0x18, drawing);
			const uint32_t loop = in.pick(0, 1);
			put(0x20, 8 | loop | (in.pick(0, 3) ? 0 : 2));
			put(0x28, in.pick(-20, 20));
			put(0x2c, in.pick(-20, 20));
			put(0x34, in.pick(0, 40));
			static const std::array<int, 5> orientations { 0, 1, 5, 9, 16 };
			put(0x38, orientations[in.pick(0, 4)]);
			put(0x3c, in.pick(0, 15));
			put(0x40, in.pick(0, 3) ? 0 : 8);
			put(0x4c, in.pick(-5, 30));
			const int size = in.pick(10, 30);
			put(0x50, size);
			put(0x54, size);
			put(0x58, in.pick(0, 255));
			put(0x5c, in.pick(-1, 40));
			for (const size_t at : { 0x68, 0x6c, 0x90 }) put(at, in.pick(0, 4));
			cell = std::make_unique<ScriptedAnimation>(Memory(bytes).release());
		} else {
			const int twin = in.pick(0, 2);
			cell = std::make_unique<ScriptedAnimation>();
			cell->LoadAnimationFactory(*gamedata->GetFactoryResourceAs<AnimationFactory>(name, IE_BAM_CLASS_ID), number > 6 ? 0 : twin);
			cell->XOffset = in.pick(-20, 20);
			cell->YOffset = in.pick(-20, 20);
			cell->ZOffset = in.pick(-5, 30);
		}
		static const std::array<const char*, 3> soundNames { "ONSET", "HOLD", "RELEASE" };
		for (int i = 0; i < 3; ++i) {
			if (in.pick(0, 1)) cell->SetSound(i, ResRef(soundNames[i]));
		}
		cell->SetPos(Point(600, 900));
		cell->SetDelay(in.pick(0, 3));
		cell->SetDefaultDuration(game->GameTime + in.pick(0, 30));
		if (in.pick(0, 1)) cell->PlayOnce();
		s.Line("{} made draws {}", n, Draws());
		std::shared_ptr<PlayingSound> playing;
		bool ended = false;
		for (int step = 0; step < 40 && !ended; ++step) {
			worldClock += FRAME_MS;
			game->GameTime++;
			if (playing && !playing->loop) --playing->left;
			if (!in.pick(0, 3)) {
				const int x = in.pick(500, 700);
				cell->SetPos(Point(x, in.pick(500, 700)));
			}
			ended = cell->UpdateDrawingState(orient_t(n % MAX_ORIENT));
			// Play gives no handle while it is recorded, so the animation gets this one
			if (!seenEvents.empty() && seenEvents.back().compare(0, 6, "sound ") == 0) {
				const std::string& event = seenEvents.back();
				const bool loop = event.size() > 5 && event.compare(event.size() - 5, 5, " loop") == 0;
				playing = std::make_shared<PlayingSound>(++sounds, in.pick(1, 12), loop);
				cell->soundHandle = MakeHolder<PlaybackHandle>();
				(*cell->soundHandle).*Get(SourceOf()) = playing;
			}
			s.Line("{} {} {} {}{}", n, step, int(ended), CellBox(*cell), Events());
		}
		cell.reset();
		s.Line("{} gone{}", n, Events());
	}
}

// A World whose failure is a line "FAILED" in the vectors and on stderr, as a section that ends the program with an error would lose the vectors of all others.
template<typename FN>
static void Guarded(VectorFile& file, const std::string& name, FN fn)
{
	World(file, name, [&] {
		fflush(nullptr);
		const pid_t child = fork();
		if (child == 0) {
			// sooner than the one of World
			alarm(90);
			fn();
			fflush(nullptr);
			_Exit(0);
		}
		int status = 0;
		if (child < 0 || waitpid(child, &status, 0) != child) Fail(__LINE__);
		if (!status) return;
		fprintf(stderr, "world: %s FAILED: %d\n", name.c_str(), status);
		fprintf(file.f, "\n[%s]\nFAILED %d\n", name.c_str(), status);
	});
}

static void StageElevenVectors(VectorFile& file)
{
	Guarded(file, "drawing actors", [&] { DrawnActors(file); });
	Guarded(file, "drawing circles", [&] { CirclesOfActors(file); });
	Guarded(file, "drawing ankhegs", [&] { Ankhegs(file); });
	Guarded(file, "drawing paper dolls", [&] { PaperDolls(file); });
	Guarded(file, "animations static changes", [&] { StaticChanges(file); });
	Guarded(file, "animations boxes and sounds", [&] { BoxesAndSounds(file); });
}

// "stop" where error() ends the program
static const char* StopOrNot(const std::function<void()>& run)
{
	static jmp_buf place;
	if (setjmp(place)) {
		afterError = nullptr;
		return "stop";
	}
	afterError = &place;
	run();
	afterError = nullptr;
	return "goes on";
}

// Each uses the avatars and files of the sections above.
static void KnownStageEleven(VectorFile& file)
{
	// The ankheg, the plain avatar, and the plain one with the type 200, which does not exist
	Guarded(file, "known stances", [&] {
		StartWorld(860);
		AddAvatars();
		Section s(file, "a stance or a kind of animation that is not there (D860)", Section::ALL);
		for (const int stance : { 1, 18, 19, 255 }) {
			CharAnimations ankheg(ANKHEG, 0);
			s.Line("ankheg {} {}", stance, StopOrNot([&] { ankheg.GetAnimation(uint8_t(stance), S); }));
		}
		for (const int type : { IE_ANI_ONE_FILE, 200 }) {
			const_cast<AvatarStruct&>(CharAnimations::GetAvatarStruct(0)).AnimationType = type;
			CharAnimations plain(PLAIN, 0);
			s.Line("kind {} {}", type, StopOrNot([&] { plain.GetAnimation(IE_ANI_AWAKE, S); }));
		}
	});

	// The dressed one with a weapon S1, which has a palette, and TC, which has none
	Guarded(file, "known equipment", [&] {
		StartWorld(861);
		AddAvatars();
		AddTrueColor("wpltcg1", Cycles(100, { 0, 1 }));
		Section s(file, "equipment in true color (D861)", Section::ALL);
		for (const char* weapon : { "S1", "TC" }) {
			CharAnimations dressed(DRESSED, 0);
			dressed.SetWeaponRef(AnimRef(weapon));
			s.Line("{} {}", weapon, CrashOrNot([&] { dressed.GetAnimation(IE_ANI_AWAKE, S); }));
		}
	});

	Guarded(file, "known avatars", [&] {
		StartWorld(862);
		Section s(file, "no avatars.2da (D862)", Section::ALL);
		const auto load = reinterpret_cast<void (*)(void*)>(dlsym(RTLD_DEFAULT, "_ZN5GemRB14CharAnimations17AvatarTableLoaderC1Ev"));
		void* avatars = dlsym(RTLD_DEFAULT, "_ZZN5GemRB14CharAnimations17AvatarTableLoader3GetEvE6loader");
		if (!load || !avatars) Fail(__LINE__);
		s.Line("with the table {}", StopOrNot([&] { load(avatars); }));
		// a table that was looked for and not found
		((*gamedata).*Get(TablesOf()))[ResRef("avatars")] = nullptr;
		s.Line("without it {}", StopOrNot([&] { load(avatars); }));
	});

	// Plain avatars with the pictures none,0 and 0,none; ankhegs whose first or second part begins with a missing picture; the dressed one with a weapon S2 that does
	Guarded(file, "known first picture", [&] {
		StartWorld(863);
		AddAvatars();
		const auto add = [](const std::string& name, const std::vector<int>& cycle) { AddBoxes(name, Cycles(100, cycle)); };
		add("first", { 3, 0 });
		add("later", { 0, 3 });
		add("ankfg1", { 3, 0 });
		add("ankfdg1", { 1, 2 });
		add("anklg1", { 0, 1 });
		add("ankldg1", { 3, 0 });
		add("wpls2g1", { 3, 0 });
		Section s(file, "an avatar whose first picture is missing (D863)", Section::ALL);
		const auto line = [&](StageAvatar avatar, const char* prefix, const char* weapon) {
			const_cast<AvatarStruct&>(CharAnimations::GetAvatarStruct(avatar - 1)).Prefixes[0] = ResRef(prefix);
			CharAnimations shown(avatar, 0);
			shown.SetWeaponRef(AnimRef(weapon));
			s.Line("{} {} {}", prefix, *weapon ? weapon : "-", CrashOrNot([&] { shown.GetAnimation(IE_ANI_AWAKE, S); }));
		};
		line(PLAIN, "FIRST", "");
		line(PLAIN, "LATER", "");
		line(ANKHEG, "ANKF", "");
		line(ANKHEG, "ANKL", "");
		line(DRESSED, "OLD", "S1");
		line(DRESSED, "OLD", "S2");
	});

	// A plain actor with this number of images. The number is so large that the place after the table is not in the memory of the program.
	Guarded(file, "known images", [&] {
		Map* map = GameWorld("demo", 864);
		AddAvatars();
		Section s(file, "more than 8 mirror images (D864)", Section::ALL);
		Actor* who = AddShown(map, PLAIN);
		LevelGround(map);
		for (const int count : { 0, 8, 100000000 }) {
			who->Modified[IE_MIRRORIMAGES] = count;
			s.Line("{} {}", count, CrashOrEndless([&] { who->UpdateDrawingState(); }));
		}
	});

	Guarded(file, "known dolls", [&] {
		StartWorld(865);
		AddBoxes("doll", { { 1, 1, 0, 2 }, { 0, 1 } });
		AddBoxes("same", { { 1, 1 }, { 0, 1 } });
		AddBoxes("gap", { { 3, 1, 3, 0 }, { 0, 1 } });
		AddBoxes("nothing", { {}, { 0, 1 } });
		AddTrueColor("real", { { 0, 1 } });
		Section s(file, "paper dolls without two pictures or in true color (D865)", Section::ALL);
		const std::array<ieDword, 7> colors {};
		for (const char* name : { "doll", "same", "gap", "nothing", "real" }) {
			for (int colored = 0; colored < 2; ++colored) {
				s.Line("{} colors {} {}", name, colored, CrashOrNot([&] {
					       Holder<Sprite2D> second;
					       GetPaperdollImage(ResRef(name), colored ? colors.data() : nullptr, second, 0);
				       }));
			}
		}
	});

	// A plain actor who walks, before and after he loses his animation. HandleAnkhegStance runs in the answer of a search.
	Guarded(file, "known actor without animation", [&] {
		Map* map = GameWorld("demo", 866);
		AddAvatars();
		Section s(file, "an actor without an animation (D866)", Section::ALL);
		core->GetGameControl()->SetDialogueFlags(0, BitOp::SET);
		Actor* who = AddShown(map, PLAIN);
		who->SetStanceDirect(IE_ANI_WALK);
		for (int gone = 0; gone < 2; ++gone) {
			if (gone) (who->*Get(AnimsOf())).reset();
			const char* has = gone ? "without" : "with";
			s.Line("{} HandleAnkhegStance {}", has, CrashOrNot([&] { AnswerPath(who, FindPathRequestType::WalkTo, true, Point(700, 500)); }));
			s.Line("{} ShouldDrawCircle {}", has, CrashOrNot([&] {
				       // the answer is used, or the call could be left out
				       if ((who->*Get(CircleShown()))()) _exit(0);
			       }));
			s.Line("{} HasBodyHeat {}", has, CrashOrNot([&] {
				       // the answer is used, or the call could be left out
				       if ((who->*Get(HeatShown()))()) _exit(0);
			       }));
			s.Line("{} IsInvisibleTo {}", has, CrashOrNot([&] {
				       // the answer is used, or the call could be left out
				       if (who->IsInvisibleTo(nullptr, 0)) _exit(0);
			       }));
		}
	});

	// The plain avatar with the type 56 and no files, who turns the head (6): first with "ready" (7) as it is, then with "ready" changed to 6
	Guarded(file, "known stance changes", [&] {
		StartWorld(867);
		AddAvatars();
		Section s(file, "ready is changed to turning the head, without files (D867)", Section::ALL);
		AvatarStruct& row = const_cast<AvatarStruct&>(CharAnimations::GetAvatarStruct(PLAIN - 1));
		row.AnimationType = IE_ANI_PST_ANIMATION_1;
		for (const int ready : { IE_ANI_READY, IE_ANI_HEAD_TURN }) {
			row.StanceOverride[IE_ANI_READY] = ready;
			CharAnimations plain(PLAIN, 0);
			s.Line("{} {}", ready, CrashOrEndless([&] { plain.GetAnimation(IE_ANI_HEAD_TURN, S); }));
		}
	});

	// The name of the files of the dressed one. Behind the four names of its row stand the bytes for type 6, circle 2 and size L, which are the name for the armor 4.
	// A weapon type above 2 is not here: what stands behind its table depends on the linker.
	Guarded(file, "known armor", [&] {
		StartWorld(868);
		AddAvatars();
		Section s(file, "an armor above 3 (D868)", Section::ALL);
		for (const int armor : { 0, 3, 4 }) {
			const CharAnimations dressed(DRESSED, armor);
			s.Line("{} {}", armor, Text(dressed.ResRefBase));
		}
	});

	// The plain avatar with the type 11, awake, and names of 4, 5 and 6 letters. The names of the files of its four parts, of which more than 8 letters overwrite the end. Every file is there.
	Guarded(file, "known long names", [&] {
		StartWorld(869);
		AddAvatars();
		everyAnimation = true;
		Section s(file, "four parts with a name of 8 letters (D869)", Section::ALL);
		for (const char* prefix : { "FOUR", "FIVES", "SIXSIX" }) {
			const_cast<AvatarStruct&>(CharAnimations::GetAvatarStruct(PLAIN - 1)).AnimationType = IE_ANI_FOUR_FRAMES;
			const_cast<AvatarStruct&>(CharAnimations::GetAvatarStruct(PLAIN - 1)).Prefixes[0] = ResRef(prefix);
			CharAnimations plain(PLAIN, 0);
			std::string text;
			// not c_str(), as the end may be missing
			for (const auto& part : *plain.GetAnimation(IE_ANI_AWAKE, S)) text += " " + std::string(animationNames.at(part.get()).first);
			s.Line("{}{}", prefix, text);
		}
	});

	// SHADES.bmp is sample_8bit.bmp of the tests, with zeros behind it so that it has all 256 colors: C++ keeps what the memory held for those that the file ends before (D958). The change is a static tint of 100,150,200. Lines: the hashes of the palettes of two animations and of both parts of a pair.
	Guarded(file, "known shared palette", [&] {
		StartWorld(870);
		const std::string dir = core->config.CachePath + "/shades";
		if (!MakeDirectories(dir)) Fail(__LINE__);
		std::string shades = ReadAll(RepoPath("gemrb/tests/resources/BMPImporter/sample_8bit.bmp"));
		shades.resize(54 + 256 * 4, '\0');
		WriteAll(dir + "/shades.bmp", shades);
		if (!gamedata->AddSource(dir, "shades", PLUGIN_RESOURCE_DIRECTORY)) Fail(__LINE__);
		AddCellFiles();
		Section s(file, "a palette from a file is shared (D870)", Section::ALL);
		const auto one = CellOf("ONE");
		const auto other = CellOf("LONG");
		const auto pair = CellOf("PAIR");
		for (const auto& cell : { one.get(), other.get(), pair.get() }) cell->SetFullPalette(ResRef("SHADES"));
		RGBModifier mod;
		mod.type = RGBModifier::TINT;
		mod.speed = -1;
		mod.rgb = Color(100, 150, 200, 0);
		const auto show = [&](const char* when) {
			s.Line("{} {:016x} {:016x} {:016x} {:016x}", when, PaletteHash(one->palette), PaletteHash(other->palette), PaletteHash(pair->palette), PaletteHash(pair->twin->palette));
		};
		show("loaded");
		one->AlterPalette(mod);
		show("the first is altered");
		pair->AlterPalette(mod);
		show("the pair is altered");
	});

	// sample_8bit.bmp has 334 bytes, which end after 70 of its 256 colors, 40 of them declared. C++ takes the file and has 256 opaque colors. Red, green and blue from 70 on are
	// not defined, so they are not here. "index:color" for defined ones, "index:alpha" for the others.
	Guarded(file, "known short palette", [&] {
		Section s(file, "a palette whose file ends before all colors (D958)", Section::ALL);
		Palette palette;
		Import<ImageMgr>("gemrb/tests/resources/BMPImporter/sample_8bit.bmp", "bmp")->GetPalette(256, palette);
		std::string text;
		for (const size_t i : { 39, 40, 69 }) text += fmt::format(" {}:{:08x}", i, palette.GetColorAt(i).Packed());
		for (const size_t i : { 70, 255 }) text += fmt::format(" {}:{:02x}", i, palette.GetColorAt(i).a);
		s.Line("colors{}", text);
	});

	// A pair that plays once, with the gradient 1, for 12 steps of 67 ms: the phases of both and the box. In the phase 3 C++ takes the palette for a picture.
	// Then a single animation in the phases -1 and 3 with the orientation 1. What stands in front of it is filled with 0x11, and behind the table comes the name of its sound.
	Guarded(file, "known phases", [&] {
		StartWorld(871);
		AddCellFiles();
		Section s(file, "a box in a phase that is not there (D871)", Section::ALL);
		const auto pair = CellOf("PAIR");
		pair->PlayOnce();
		pair->SetPalette(1);
		pair->SetPos(Point(600, 500));
		for (int step = 0; step < 12; ++step) {
			worldClock += 67;
			if (pair->UpdateDrawingState(S)) break;
			s.Line("{} phases {} {} box {}", step, pair->Phase, pair->twin->Phase, Str(pair->DrawingRegion()));
		}
		alignas(16) static unsigned char space[1024 + sizeof(ScriptedAnimation)];
		memset(space, 0x11, sizeof(space));
		auto* cell = new (space + 1024) ScriptedAnimation();
		cell->LoadAnimationFactory(*gamedata->GetFactoryResourceAs<AnimationFactory>(ResRef("ONE"), IE_BAM_CLASS_ID));
		cell->SetSound(P_ONSET, ResRef("LONGNAME"));
		cell->Orientation = SSW;
		for (const int phase : { 0, 3, -1 }) {
			cell->Phase = phase;
			s.Line("phase {} {}", phase, CrashOrNot([&] { cell->DrawingRegion(); }));
		}
	});

	Guarded(file, "known cell in true color", [&] {
		StartWorld(872);
		AddCellFiles();
		AddTrueColor("real", { { 0, 1 } });
		Section s(file, "a new palette for a picture in true color (D872)", Section::ALL);
		RGBModifier mod;
		mod.type = RGBModifier::TINT;
		mod.speed = -1;
		for (const char* name : { "ONE", "REAL" }) {
			const auto cell = CellOf(name);
			s.Line("{} SetPalette {}", name, CrashOrNot([&] { cell->SetPalette(1); }));
			s.Line("{} AlterPalette {}", name, CrashOrNot([&] { cell->AlterPalette(mod); }));
		}
	});

	// The cycle has the pictures 0, none and 1. Steps of 67 ms.
	Guarded(file, "known missing picture", [&] {
		StartWorld(873);
		Manager();
		AddBoxes("holes", { { 0, 3, 1 } });
		Section s(file, "drawing a picture that is missing (D873)", Section::ALL);
		const VideoBufferPtr buffer = HostBackground(Size(16, 16));
		const auto cell = CellOf("HOLES");
		for (int step = 0; step < 4; ++step) {
			worldClock += 67;
			cell->UpdateDrawingState(S);
			// the box of the others is not the size of their pixels, so only the missing one goes to the driver
			const bool missing = !cell->anims[MAX_ORIENT]->CurrentFrame();
			s.Line("{} missing {} {}", step, int(missing), CrashOrNot([&] {
				       std::vector<std::string> parts;
				       if (!missing) partsDrawn = &parts;
				       cell->Draw(Region(), ColorWhite, 0, BlitFlags::NONE);
			       }));
		}
	});

	// A VVC of 492 bytes with the animation ONE, a loop, the x offset 1 and nothing else, then its first 0x2c and 0x30 bytes. After the end C++ goes on with the last number that it read.
	// It is cut only behind the x offset, as the numbers are not defined before. "bytes phase offsets number of pictures"; the last line is a wrong signature.
	Guarded(file, "known short file", [&] {
		StartWorld(874);
		AddCellFiles();
		Section s(file, "a VVC file that is cut off (D874)", Section::ALL);
		const std::string whole = Patched(Patched("VVC V1.0ONE" + std::string(481, '\0'), 0x20, 9), 0x28, 1);
		for (const std::string& bytes : { whole, whole.substr(0, 0x30), whole.substr(0, 0x2c), "X" + whole.substr(1) }) {
			const ScriptedAnimation cell(Memory(bytes).release());
			s.Line("{} {} {},{},{} {}", bytes.size(), cell.Phase, cell.XOffset, cell.YOffset, cell.ZOffset, std::count_if(cell.anims.begin(), cell.anims.end(), [](const Holder<Animation>& one) { return bool(one); }));
		}
	});
}

#include "WorldVectors6.h"
#include "WorldVectors5.h"
#include "WorldVectors9.h"
#include "WorldVectorsSpells.h"
#include "WorldVectorsBooks.h"
#include "WorldVectorsCombat.h"
#include "WorldVectorsState.h"
#include "WorldVectorsProjectiles.h"
#include "WorldVectorsTick.h"
#include "WorldVectorsEffects.h"
#include "WorldVectorsOpcodes.h"
#include "WorldVectorsSaves.h"

static void WorldVectors()
{
	if (pthread_atfork(nullptr, nullptr, FreeSounds) != 0) Fail(__LINE__);
	TempGame game;
	pictures = game.Dir("pictures");
	WriteAll(pictures + "/worldmap.mos", ReadAll(RepoPath("demo/override/ar0110.mos")));
	WriteAll(pictures + "/flag1.bam", ReadAll(RepoPath("demo/override/carot.bam")));
	// copies of the fixtures with names that have a meaning of their own
	const std::string things = "gemrb/tests/resources/world/";
	for (const char* name : { "zz05we", "zz30we", "zzj9we", "zzh5we" }) WriteAll(pictures + "/" + name + ".itm", ReadAll(RepoPath(things + "wsword.itm")));
	WriteAll(pictures + "/wsword.itm", ReadAll(RepoPath(things + "wsword.itm")));
	WriteAll(pictures + "/wnoname.itm", Patched(ReadAll(RepoPath(things + "wring.itm")), 0x0c, 0xffffffff, 4));
	for (const auto& copy : std::map<std::string, std::string> { { "spwi101", "wmagic1" }, { "spwi102", "wmagic2" }, { "sppr101", "wpray1" }, { "spin101", "winnate" } }) {
		WriteAll(pictures + "/" + copy.first + ".spl", ReadAll(RepoPath(things + copy.second + ".spl")));
	}
	worldDir = game.Dir("world");
	{
		VectorFile file("world.txt");
		World(file, "effect questions", [&] { EffectQuestions(file); });
		World(file, "effect changes", [&] { EffectChanges(file); });
		for (const auto& name : gameNames) {
	if (name != "shared") World(file, "rules " + name, [&] { GameRules(file, name); });
		}
		World(file, "paths on random maps", [&] { RandomMaps(file); });
		World(file, "paths in ar0100", [&] { AreaPaths(file, "ar0100", 5720); });
		World(file, "paths in ar0110", [&] { AreaPaths(file, "ar0110", 5721); });
		for (const char* area : { "ar0100", "ar0110" }) {
	for (const bool day : { true, false }) World(file, fmt::format("area {} {}", area, int(day)), [&] { LoadedArea(file, area, day); });
		}
		for (const auto& as : std::vector<std::pair<const char*, const char*>> { { "bg", "bg1" }, { "bg", "bg2" }, { "bg", "how" }, { "iwd", "iwd" }, { "iwd2", "iwd2" }, { "pst", "pst" } }) {
	World(file, fmt::format("area file {} in {}", as.first, as.second), [&] { FixtureArea(file, as.first, as.second); });
		}
		World(file, "areas that do not load", [&] { BrokenAreas(file); });
		World(file, "area exploring", [&] { Exploring(file); });
		World(file, "area lookups", [&] { Lookups(file, "ar0100", 579); });
		World(file, "area lookups 2", [&] { Lookups(file, "ar0110", 5790); });
		World(file, "area animations", [&] { AnimationsOverADay(file); });
		World(file, "area drawing", [&] { DrawOrder(file); });
		World(file, "scriptable queues", [&] { ActionQueues(file); });
		World(file, "scriptable ticks", [&] { ScriptTicks(file, false); });
		World(file, "scriptable ticks 2", [&] { ScriptTicks(file, true); });
		World(file, "scriptable triggers", [&] { TriggersAndTimers(file); });
		const std::vector<std::pair<std::string, int>> variants = { { "demo", 0 }, { "bg2", 1 }, { "pst", 2 }, { "iwd2", 3 } };
		for (const auto& as : variants) {
	const int n = as.second;
	World(file, "scriptable doors " + as.first, [&] { Doors(file, as.first, n ? 5869 + n : 587); });
	World(file, "scriptable containers " + as.first, [&] { Chests(file, as.first, n ? 5879 + n : 588); });
	World(file, "scriptable regions " + as.first, [&] { Traps(file, as.first, 5883 + n); });
		}
		World(file, "scriptable texts", [&] { HeadTexts(file, "", {}); });
		World(file, "scriptable texts 2", [&] { HeadTexts(file, " with ONSCREEN_TEXT", { GFFlags::ONSCREEN_TEXT }); });
		World(file, "scriptable texts 3", [&] { HeadTexts(file, " with ONSCREEN_TEXT and RULES_3ED", { GFFlags::ONSCREEN_TEXT, GFFlags::RULES_3ED }); });
		World(file, "game party", [&] { Party(file); });
		World(file, "game days demo", [&] { Days(file, "demo", 593); });
		World(file, "game days bg1", [&] { Days(file, "bg1", 5930); });
		World(file, "game days bg2", [&] { Days(file, "bg2", 5931); });
		World(file, "game days how", [&] { Days(file, "how", 5932); });
		World(file, "game days pst", [&] { Days(file, "pst", 5933); });
		World(file, "game counters", [&] { Counters(file); });
		World(file, "game calendar", [&] { Calendars(file); });
		World(file, "game journal demo", [&] { Journals(file, "demo", 595); });
		World(file, "game journal bg1", [&] { Journals(file, "bg1", 5950); });
		World(file, "game journal bg2", [&] { Journals(file, "bg2", 5951); });
		World(file, "game journal iwd", [&] { Journals(file, "iwd", 5952); });
		World(file, "game journal pst", [&] { Journals(file, "pst", 5953); });
		World(file, "game journal iwd2", [&] { Journals(file, "iwd2", 5954); });
		World(file, "game world map files", [&] { WorldMapFiles(file); });
		World(file, "game world maps", [&] { RandomWorldMaps(file); });
		World(file, "game spawn points", [&] { SpawnPointsOfAreas(file); });
		World(file, "game spawn groups bg2", [&] { SpawnGroups(file, "bg2"); });
		World(file, "game spawn groups how", [&] { SpawnGroups(file, "how"); });
		World(file, "game spawn file", [&] { SpawnFiles(file); });
		for (const char* game : { "demo", "bg1", "bg2", "iwd", "iwd2", "pst" }) World(file, fmt::format("combat creatures {}", game), [&] { CreatureFiles(file, game); });
		for (const char* game : { "bg2", "iwd2", "pst" }) World(file, fmt::format("combat changes {}", game), [&] { StatChanges(file, game); });
		const std::vector<std::string> all = { "demo", "bg1", "bg2", "how", "iwd", "iwd2", "pst" };
		for (size_t i = 0; i < all.size(); ++i) World(file, "combat refreshing " + all[i], [&] { Refreshing(file, all[i], 600 + int(i)); });
		const std::vector<std::string> fights = { "bg2", "how", "iwd2", "pst", "bg1" };
		for (size_t i = 0; i < fights.size(); ++i) {
	World(file, "combat values " + fights[i], [&] { AttackValues(file, fights[i], 6010 + int(i)); });
	World(file, "combat rounds " + fights[i], [&] { Rounds(file, fights[i], 6020 + int(i)); });
	if (i == 4) break;
	World(file, "combat damage " + fights[i], [&] { DamageAndDeath(file, fights[i], 6030 + int(i)); });
	World(file, "combat modal " + fights[i], [&] { ModalAndSkills(file, fights[i], 6040 + int(i)); });
	World(file, "combat learning " + fights[i], [&] { Learning(file, fights[i], 6050 + int(i)); });
		}
		const std::vector<std::string> stances = { "demo", "bg2", "how", "iwd2", "pst" };
		for (size_t i = 0; i < stances.size(); ++i) World(file, "combat stances " + stances[i], [&] { Stances(file, stances[i], 6060 + int(i)); });
		const std::vector<std::string> bags = { "bg1", "bg2", "how", "iwd", "iwd2", "pst" };
		for (size_t i = 0; i < bags.size(); ++i) {
	World(file, "things inventory " + bags[i], [&] { InventorySteps(file, bags[i], i ? 6070 + i : 607); });
	World(file, "things items " + bags[i], [&] { ItemAnswers(file, bags[i], i ? 6080 + i : 608); });
		}
		const std::vector<std::pair<std::string, std::string>> shops = { { "bg1", "v0" }, { "bg2", "v1" }, { "how", "v9" }, { "iwd2", "v9" }, { "pst", "v11" } };
		for (size_t i = 0; i < shops.size(); ++i) World(file, "things store " + shops[i].first, [&] { StoreSteps(file, shops[i].first, shops[i].second, i ? 6090 + i : 609); });
		const std::vector<std::string> books = { "bg1", "bg2", "how", "iwd2", "pst" };
		for (size_t i = 0; i < books.size(); ++i) {
	World(file, "things books " + books[i], [&] { SpellSteps(file, books[i], i ? 6100 + i : 610); });
	World(file, "things spells " + books[i], [&] { SpellAnswers(file, books[i], i ? 6110 + i : 611); });
		}
		for (const char* game : { "bg1", "bg2", "bg2ee", "bgee", "how", "iwd", "iwd2", "pst" }) World(file, fmt::format("animations avatars {}", game), [&] { Avatars(file, game); });
		World(file, "animations palettes bg2", [&] { PaletteSteps(file, "bg2", 614); });
		World(file, "animations palettes pst", [&] { PaletteSteps(file, "pst", 6141); });
		World(file, "animations cells", [&] { Cells(file); });
		for (const char* game : { "demo", "bg1", "bg2", "bg2ee", "bgee", "how", "iwd", "iwd2", "pst" }) World(file, fmt::format("projectile numbers {}", game), [&] { ProjectileNumbers(file, game); });
		World(file, "projectile travel", [&] { Flights(file); });
		World(file, "projectile explosions bg2", [&] { Explosions(file, "bg2", 618); });
		World(file, "projectile explosions iwd2", [&] { Explosions(file, "iwd2", 6181); });
		World(file, "projectile casting bg2", [&] { Casting(file, "bg2", 619); });
		World(file, "projectile casting how", [&] { Casting(file, "how", 6190); });
		World(file, "projectile casting iwd2", [&] { Casting(file, "iwd2", 6191); });
		World(file, "projectile casting pst", [&] { Casting(file, "pst", 6192); });
		World(file, "projectile particles", [&] { Sparks(file); });
		StageElevenVectors(file);
		StageSixVectors(file);
		StageNineVectors(file);
		SpellVectors(file);
		BookVectors(file);
		CombatVectors(file);
		StateVectors(file);
		ProjectileVectors(file);
		TickVectors(file);
		EffectVectors(file);
		SavedVectors(file);
		Joined(file);
	}
	{
		VectorFile file("world_ticks.txt");
		World(file, "tick walks immediate", [&] { Walks(file, "immediate"); });
		World(file, "tick walks queued", [&] { Walks(file, "queued"); });
		World(file, "tick quiet ar0100", [&] { QuietTicks(file, "ar0100", 627, Point(600, 900)); });
		World(file, "tick quiet ar0110", [&] { QuietTicks(file, "ar0110", 6270, Point(400, 400)); });
		World(file, "tick orders", [&] { OrderedTicks(file); });
		Joined(file);
	}
	{
		VectorFile file("known_differences_world.txt");
		KnownWorld(file);
		KnownStageEleven(file);
		KnownStageSix(file);
		KnownStageNine(file);
		KnownSpells(file);
		KnownBooks(file);
		KnownCombat(file);
		KnownState(file);
		KnownProjectiles(file);
		KnownTicks(file);
		KnownEffects(file);
		KnownSaves(file);
		Joined(file);
	}
	StageFiveVectors();
	if (failed) _Exit(1);
}

#endif
