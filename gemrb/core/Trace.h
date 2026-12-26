// SPDX-FileCopyrightText: 2026 Contributors to the GemRB project <https://gemrb.org>
//
// SPDX-License-Identifier: GPL-2.0-or-later

/**
 * @file Trace.h
 * Trace writer, input recorder and input replayer for differential tests against another engine.
 * Compiled only with the CMake option GEMRB_TRACE, controlled by environment variables:
 *   GEMRB_TRACE_FILE   write the game state of each AI tick to this file
 *   GEMRB_RECORD_FILE  write the seed and all input events to this file
 *   GEMRB_REPLAY_FILE  take the seed and all input events from this file and ignore live input
 * The formats are described in blood/AGENTS.md.
 */

#ifndef TRACE_H
#define TRACE_H

#ifdef GEMRB_TRACE

	#include "exports.h"

	#include <cstdint>

namespace GemRB {

class Game;
struct Event;

namespace Trace {

	/** Reads the environment. Throws CoreInitializationException if a file is unusable. */
	void Init();
	/** Called at the end of each main loop frame. Returns false when the replay is over. */
	bool NextFrame();
	/** Writes the state after an AI tick. */
	void Tick(const Game& game);
	void Finish();

	/** Records the event. Returns false if it must be dropped, as live input is during a replay. */
	bool AcceptEvent(const Event& e);
	/** Records that the window was closed. */
	void RecordClose();

	uint32_t Seed(uint32_t fallback);
	GEM_EXPORT void RandomDraw(uint64_t value);

	/** Milliseconds of the fixed-step clock, or 0 when no trace, recording or replay is active. */
	GEM_EXPORT unsigned long Clock();

}
}

#endif

#endif
