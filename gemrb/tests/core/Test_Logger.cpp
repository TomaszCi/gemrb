// SPDX-FileCopyrightText: 2026 Contributors to the GemRB project <https://gemrb.org>
//
// SPDX-License-Identifier: GPL-2.0-or-later

#include "Logging/Logger.h"

#include <atomic>
#include <chrono>
#include <future>
#include <gtest/gtest.h>
#include <memory>
#include <thread>

namespace GemRB {

struct FlagWriter : Logger::LogWriter {
	std::atomic_bool flushed { false };

	FlagWriter()
		: LogWriter(DEBUG) {}
	void WriteLogMessage(const Logger::LogMessage&) override {}
	void Flush() override { flushed = true; }
};

// Scenario T67 of openspec/specs/engine-trace: destroying a logger never misses its thread.
TEST(LoggerTest, T67_StopsEveryTime)
{
	std::promise<void> finished;
	auto done = finished.get_future();
	// In a thread of its own, because a logger that hangs can only be left behind.
	std::thread([](std::promise<void> promise) {
		for (int i = 0; i < 50000; ++i) {
			const auto writer = std::make_shared<FlagWriter>();
			Logger logger({});
			logger.AddLogWriter(writer);
			logger.LogMsg(MESSAGE, "Test", "message", Logger::MSG_STYLE);
			// The race is between the end of the logger and its thread going back to sleep,
			// so wait for the message and then for a varying moment.
			while (!writer->flushed) std::this_thread::yield();
			for (std::atomic_int spin { i % 200 }; spin > 0; --spin) {}
		}
		promise.set_value();
	},
		    std::move(finished))
		.detach();
	EXPECT_EQ(done.wait_for(std::chrono::seconds(60)), std::future_status::ready) << "a logger hangs in its destructor";
}

}
