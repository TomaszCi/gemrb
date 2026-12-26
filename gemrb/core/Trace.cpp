// SPDX-FileCopyrightText: 2026 Contributors to the GemRB project <https://gemrb.org>
//
// SPDX-License-Identifier: GPL-2.0-or-later

#include "Trace.h"

#include "EffectQueue.h"
#include "Game.h"
#include "Interface.h"
#include "InterfaceConfig.h"
#include "Map.h"

#include "GUI/EventMgr.h"
#include "GameScript/GameScript.h"
#include "Logging/Logging.h"
#include "Scriptable/Actor.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

namespace GemRB {
namespace Trace {

	static constexpr unsigned long FRAME_MS = 33;

	// FNV-1a, 64 bit; the same as std.hash.fnv1a in Blood
	class Hash64 {
		uint64_t value = 0xcbf29ce484222325;

	public:
		void Byte(uint8_t byte)
		{
			value = (value ^ byte) * 0x100000001b3;
		}

		template<typename T>
		void Int(T number)
		{
			const auto bits = static_cast<uint64_t>(number);
			for (size_t i = 0; i < sizeof(T); ++i) {
				Byte(uint8_t(bits >> (8 * i)));
			}
		}

		template<typename... T>
		void Ints(T... numbers)
		{
			const int expand[] = { (Int(numbers), 0)... };
			(void) expand;
		}

		// reads up to the terminator, which is hashed too, to separate neighbouring strings
		void String(const char* str, size_t max)
		{
			const size_t length = strnlen(str, max);
			for (size_t i = 0; i < length; ++i) {
				Byte(uint8_t(str[i]));
			}
			Byte(0);
		}

		std::string Hex() const { return fmt::format("{:016x}", value); }
	};

	struct InputEvent {
		unsigned long frame = 0;
		bool quit = false;
		bool close = false;
		Event event {};
	};

	struct State {
		std::ofstream trace;
		std::ofstream record;
		std::vector<InputEvent> replay;
		size_t nextEvent = 0;
		bool replaying = false;
		bool dispatching = false;
		bool warnedUnrecorded = false;
		uint32_t seed = 0;
		unsigned long frame = 0;
		std::chrono::steady_clock::time_point frameEnd;
		std::thread::id mainThread;

		unsigned long tick = 0;
		size_t draws = 0;
		Hash64 drawsHash;
		std::map<std::string, ieDword> globals;
	};

	static State state;
	// separate from the state, because path finder threads read it
	static std::atomic<unsigned long> clockMs { 0 };

	static const std::pair<const char*, Event::EventType> eventNames[] = {
		{ "mousemove", Event::MouseMove },
		{ "mouseup", Event::MouseUp },
		{ "mousedown", Event::MouseDown },
		{ "mousescroll", Event::MouseScroll },
		{ "keyup", Event::KeyUp },
		{ "keydown", Event::KeyDown },
		{ "text", Event::TextInput }
	};

	static bool ParseEvent(std::istringstream& line, InputEvent& input)
	{
		std::string name;
		if (!(line >> input.frame >> name)) return false;
		if (name == "quit" || name == "close") {
			input.quit = name == "quit";
			input.close = !input.quit;
			return (line >> std::ws).eof();
		}

		const auto it = std::find_if(std::begin(eventNames), std::end(eventNames),
					     [&name](const auto& entry) { return name == entry.first; });
		if (it == std::end(eventNames)) return false;

		Event& e = input.event;
		e.type = it->second;
		const auto mask = Event::EventMaskFromType(e.type);
		if (mask & Event::AllMouseMask) {
			e.isScreen = true;
			unsigned int button = 0;
			line >> e.mouse.x >> e.mouse.y >> e.mouse.deltaX >> e.mouse.deltaY >> e.mouse.buttonStates >> button >> e.mod;
			e.mouse.button = EventButton(button);
		} else if (mask & Event::AllKeyMask) {
			line >> e.keyboard.keycode >> e.keyboard.character >> e.mod;
		} else {
			line >> e.mod;
			uint16_t unit;
			while (!line.eof() && line >> unit) {
				e.text.text.push_back(char16_t(unit));
			}
		}
		return !line.fail() && (line >> std::ws).eof();
	}

	static void LoadReplay(const char* path)
	{
		std::ifstream file(path);
		if (!file) {
			throw CIE(fmt::format("Cannot read GEMRB_REPLAY_FILE '{}'.", path));
		}

		bool seeded = false;
		std::string text;
		for (int number = 1; std::getline(file, text); ++number) {
			std::istringstream line(text);
			if ((line >> std::ws).eof() || line.peek() == '#') continue;

			bool valid;
			if (seeded) {
				InputEvent input;
				valid = ParseEvent(line, input);
				valid = valid && (state.replay.empty() || input.frame >= state.replay.back().frame);
				state.replay.push_back(std::move(input));
			} else {
				std::string keyword;
				valid = line >> keyword >> state.seed && keyword == "seed" && (line >> std::ws).eof();
				seeded = true;
			}
			if (!valid) {
				throw CIE(fmt::format("Invalid input in '{}', line {}: {}", path, number, text));
			}
		}
		if (!seeded) {
			throw CIE(fmt::format("No seed in GEMRB_REPLAY_FILE '{}'.", path));
		}
	}

	static void OpenOutput(std::ofstream& file, const char* variable)
	{
		const char* path = getenv(variable);
		if (!path) return;
		file.open(path, std::ios::trunc);
		if (!file) {
			throw CIE(fmt::format("Cannot write {} '{}'.", variable, path));
		}
	}

	void Init()
	{
		state = State();
		clockMs = 0;

		state.mainThread = std::this_thread::get_id();
		state.seed = uint32_t(time(nullptr));
		const char* replayPath = getenv("GEMRB_REPLAY_FILE");
		if (replayPath) {
			LoadReplay(replayPath);
			state.replaying = true;
		}
		OpenOutput(state.trace, "GEMRB_TRACE_FILE");
		OpenOutput(state.record, "GEMRB_RECORD_FILE");
		if (state.record.is_open()) {
			state.record << "seed " << state.seed << std::endl;
		}

		if (state.replaying || state.trace.is_open() || state.record.is_open()) {
			// not near 0, which the engine uses for "never"
			clockMs = 3600 * 1000;
			state.frameEnd = std::chrono::steady_clock::now();
		}
	}

	unsigned long Clock()
	{
		return clockMs;
	}

	uint32_t Seed(uint32_t fallback)
	{
		return Clock() ? state.seed : fallback;
	}

	bool NextFrame()
	{
		if (!Clock()) return true;

		if (state.replaying) {
			while (state.nextEvent < state.replay.size() && state.replay[state.nextEvent].frame <= state.frame) {
				InputEvent& input = state.replay[state.nextEvent++];
				if (input.quit) return false;
				if (input.close) {
					core->AskAndExit();
					continue;
				}
				state.dispatching = true;
				EventMgr().DispatchEvent(std::move(input.event));
				state.dispatching = false;
			}
			if (state.nextEvent == state.replay.size()) return false;
		} else {
			// someone is playing, so keep the fixed step close to real time
			const auto now = std::chrono::steady_clock::now();
			state.frameEnd = std::max(state.frameEnd + std::chrono::milliseconds(FRAME_MS), now);
			std::this_thread::sleep_until(state.frameEnd);
		}

		++state.frame;
		clockMs += FRAME_MS;
		return true;
	}

	bool AcceptEvent(const Event& e)
	{
		if (state.replaying && !state.dispatching) return false;
		if (!state.record.is_open()) return true;

		const auto it = std::find_if(std::begin(eventNames), std::end(eventNames),
					     [&e](const auto& entry) { return e.type == entry.second; });
		if (it == std::end(eventNames)) {
			// shortcut: touch and controller input is not recorded, add it when a test needs it
			if (e.type != Event::RedrawRequest && !state.warnedUnrecorded) {
				Log(WARNING, "Trace", "Touch and controller events are not recorded, the replay will differ.");
				state.warnedUnrecorded = true;
			}
			return true;
		}

		std::ofstream& out = state.record;
		out << state.frame << ' ' << it->first;
		const auto mask = Event::EventMaskFromType(e.type);
		if (mask & Event::AllMouseMask) {
			out << ' ' << e.mouse.x << ' ' << e.mouse.y << ' ' << e.mouse.deltaX << ' ' << e.mouse.deltaY
			    << ' ' << e.mouse.buttonStates << ' ' << unsigned(e.mouse.button) << ' ' << e.mod;
		} else if (mask & Event::AllKeyMask) {
			out << ' ' << e.keyboard.keycode << ' ' << e.keyboard.character << ' ' << e.mod;
		} else {
			out << ' ' << e.mod;
			for (const char16_t unit : e.text.text) {
				out << ' ' << uint16_t(unit);
			}
		}
		out << std::endl;
		return true;
	}

	void RecordClose()
	{
		if (state.record.is_open()) {
			state.record << state.frame << " close" << std::endl;
		}
	}

	void RandomDraw(uint64_t value)
	{
		// path finder workers have their own engines, and their draws have no fixed order
		if (!Clock() || std::this_thread::get_id() != state.mainThread) return;
		++state.draws;
		state.drawsHash.Int(value);
	}

	// a single word, so that the columns of a line stay fixed
	static std::string Word(StringView name)
	{
		std::string word = name.MakeString();
		std::replace_if(word.begin(), word.end(), [](unsigned char c) { return c <= ' '; }, '_');
		return word.empty() ? "-" : word;
	}

	static std::string DescribeAction(const Action& action)
	{
		Hash64 hash;
		hash.Ints(action.int0Parameter, action.int1Parameter, action.int2Parameter);
		hash.Ints(action.pointParameter.x, action.pointParameter.y);
		hash.String(action.string0Parameter.c_str(), sizeof(action.string0Parameter));
		hash.String(action.string1Parameter.c_str(), sizeof(action.string1Parameter));
		return fmt::format("{}:{}", action.actionID, hash.Hex());
	}

	static std::string DescribeActions(const Actor& actor)
	{
		std::string text;
		if (actor.GetCurrentAction()) {
			text = "*" + DescribeAction(*actor.GetCurrentAction());
		}
		for (const auto& action : actor.GetActionQueue()) {
			if (!text.empty()) text += ',';
			text += DescribeAction(*action);
		}
		return text.empty() ? "-" : text;
	}

	static std::string HashEffects(const EffectQueue& queue)
	{
		Hash64 hash;
		auto it = queue.GetFirstEffect();
		while (const Effect* fx = queue.GetNextEffect(it)) {
			hash.Ints(fx->Opcode, fx->Target, fx->Power, fx->TimingMode, fx->Resistance, fx->Duration);
			hash.Ints(fx->Parameter1, fx->Parameter2, fx->Parameter3, fx->Parameter4, fx->Parameter5, fx->Parameter6);
			hash.Ints(fx->ProbabilityRangeMax, fx->ProbabilityRangeMin, fx->DiceThrown, fx->DiceSides);
			hash.Ints(fx->SavingThrowType, fx->SavingThrowBonus, fx->IsVariable, fx->IsSaveForHalfDamage);
			hash.Ints(fx->PrimaryType, fx->SecondaryType, fx->MinAffectedLevel, fx->MaxAffectedLevel);
			hash.Ints(fx->Source.x, fx->Source.y, fx->Pos.x, fx->Pos.y);
			hash.Ints(fx->SourceType, fx->SourceFlags, fx->Projectile, fx->InventorySlot, fx->CasterLevel);
			hash.Ints(fx->FirstApply, fx->SecondaryDelay, fx->CasterID, fx->RandomValue, fx->SpellLevel);
			// the resources share their memory with VariableName, which can span all of them
			hash.String(fx->VariableName.c_str(), sizeof(fx->VariableName));
			const ResRef* const refs[] = { &fx->Resource2, &fx->Resource3, &fx->Resource4, &fx->SourceRef };
			for (const ResRef* ref : refs) {
				hash.String(ref->c_str(), sizeof(ResRef));
			}
		}
		return fmt::format("{}:{}", queue.GetEffectsCount(), hash.Hex());
	}

	static void WriteGlobals(const Game& game)
	{
		std::map<std::string, ieDword> globals;
		const auto collect = [&globals](const std::string& scope, const ieVarsMap& vars) {
			for (const auto& var : vars) {
				globals[scope + ' ' + Word(var.first)] = var.second;
			}
		};
		collect("GLOBAL", game.locals);
		collect("KAPUTZ", game.kaputz);
		for (unsigned int i = 0; const Map* map = game.GetMap(i); ++i) {
			collect(Word(map->GetScriptName()), map->locals);
		}

		for (const auto& global : globals) {
			const auto old = state.globals.find(global.first);
			if (old == state.globals.end() || old->second != global.second) {
				state.trace << state.tick << " G " << global.first << ' ' << global.second << '\n';
			}
		}
		for (const auto& old : state.globals) {
			if (!globals.count(old.first)) {
				state.trace << state.tick << " G " << old.first << " unset\n";
			}
		}
		state.globals = std::move(globals);
	}

	void Tick(const Game& game)
	{
		if (!state.trace.is_open()) return;

		++state.tick;
		state.trace << state.tick << " T time=" << game.GameTime
			    << " rng=" << state.draws << ':' << state.drawsHash.Hex() << '\n';
		state.draws = 0;
		state.drawsHash = Hash64();

		WriteGlobals(game);

		for (unsigned int i = 0; const Map* map = game.GetMap(i); ++i) {
			for (const Actor* actor : map->GetAllActors()) {
				Hash64 stats;
				for (const auto stat : actor->BaseStats) stats.Int(stat);
				for (const auto stat : actor->Modified) stats.Int(stat);
				state.trace << state.tick << " A " << Word(map->GetScriptName()) << ' ' << actor->GetGlobalID()
					    << ' ' << Word(actor->GetScriptName()) << ' ' << actor->Pos.x << ' ' << actor->Pos.y
					    << " stats=" << stats.Hex() << " fx=" << HashEffects(actor->fxqueue)
					    << " q=" << DescribeActions(*actor) << '\n';
			}
		}
		// keep the last tick readable if the engine crashes in the next one
		state.trace.flush();
		if (!state.trace) {
			Log(ERROR, "Trace", "Writing the trace failed at tick {}, it is incomplete.", state.tick);
			state.trace.close();
		}
	}

	void Finish()
	{
		if (state.record.is_open()) {
			state.record << state.frame << " quit" << std::endl;
		}
		state.record.close();
		state.trace.close();
	}

}
}
