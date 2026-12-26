// SPDX-FileCopyrightText: 2020 Contributors to the GemRB project <https://gemrb.org>
//
// SPDX-License-Identifier: GPL-2.0-or-later

#ifndef RNG_H
#define RNG_H

#include "exports.h"

#include "Region.h"
#include "Trace.h"

#include <cassert>
#include <cstdint>
#include <limits>
#ifndef USE_BLOOD
	#include <random>
#endif
#include <type_traits>

namespace GemRB {

// silence bogus warning
#ifdef _MSC_VER
	#pragma warning(disable : 4146)
#endif

class GEM_EXPORT RNG {
private:
	RNG();

#ifdef USE_BLOOD
	// the state of gemrb.rng
	uint64_t state[313];

	// a number from 0 to span
	uint64_t DrawUpTo(uint64_t span) noexcept;
	bool DrawChance(float_t pct) noexcept;
#else
	std::mt19937_64 engine;
#endif

public:
	static RNG& getInstance();

	/**
	 * It is possible to generate random numbers from [-min, +/-max].
	 * It is only necessary that the upper bound is larger or equal to the lower bound - with the exception
	 * that someone wants something like rand() % -foo.
	 */
	template<typename NUM_T = int32_t>
	NUM_T rand(NUM_T min = 0, NUM_T max = std::numeric_limits<NUM_T>::max() - 1) noexcept
	{
		NUM_T signum = 1;
		if (min == max) {
			// For complete fairness and equal timing, this should be a roll, but let's skip it anyway
			return max;
		} else if (std::is_signed<NUM_T>::value && min == 0 && max < 0) {
			// Someone wants rand() % -foo, so we compute -rand(0, +foo)
			// This is the only time where min > max is (sort of) legal.
			// Not handling this will cause the application to crash.
			signum = -1;
			max = -max;
		} else if (min > max) {
			// makes no sense, but also gives unexpected results
			assert(false);
		}

#ifdef USE_BLOOD
		const uint64_t start = static_cast<uint64_t>(min);
		NUM_T randomNum = static_cast<NUM_T>(start + DrawUpTo(static_cast<uint64_t>(max) - start));
#else
		std::uniform_int_distribution<NUM_T> distribution(min, max);
		NUM_T randomNum = distribution(engine);
#endif
#ifdef GEMRB_TRACE
		Trace::RandomDraw(static_cast<uint64_t>(randomNum));
#endif
		return signum * randomNum;
	}

	bool randPct(float_t pct) noexcept
	{
#ifdef USE_BLOOD
		const bool result = DrawChance(pct);
#else
		std::bernoulli_distribution distribution(pct);
		const bool result = distribution(engine);
#endif
#ifdef GEMRB_TRACE
		Trace::RandomDraw(result);
#endif
		return result;
	}
};

template<typename NUM_T = int32_t>
std::enable_if_t<sizeof(NUM_T) >= sizeof(short), NUM_T>
	RAND(NUM_T min = 0, NUM_T max = std::numeric_limits<NUM_T>::max() - 1) noexcept
{
	return RNG::getInstance().rand(min, max);
}

template<typename NUM_T>
std::enable_if_t<sizeof(NUM_T) < sizeof(short), NUM_T>
	RAND(NUM_T min = 0, NUM_T max = std::numeric_limits<NUM_T>::max() - 1) noexcept
{
	return NUM_T(RNG::getInstance().rand<short>(min, max));
}

inline Point RandomPoint(int xmin = 0, int xmax = std::numeric_limits<int>::max() - 1,
			 int ymin = 0, int ymax = std::numeric_limits<int>::max() - 1)
{
	auto x = RAND(xmin, xmax);
	auto y = RAND(ymin, ymax);
	return Point(x, y);
}

inline bool RandomFlip() noexcept
{
	return RNG::getInstance().rand(0, 1);
}

}

#ifdef _MSC_VER
	#pragma warning(default : 4146)
#endif

#endif
