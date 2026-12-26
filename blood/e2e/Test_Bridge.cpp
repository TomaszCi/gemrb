// SPDX-FileCopyrightText: 2026 Contributors to the GemRB project <https://gemrb.org>
//
// SPDX-License-Identifier: GPL-2.0-or-later

// Scenarios T3, T55 to T57, T66, T68, T69, T92 and T94 of openspec/specs/blood-c-bridge.
// Links only gemrb_core, so the symbols come from there.

#include "gemrb_blood.h"

#include <algorithm>
#include <cerrno>
#include <chrono>
#include <cstdlib>
#include <cstring>
#include <gtest/gtest.h>
#include <mutex>
#include <random>
#include <string>
#include <thread>
#include <vector>

// the engine seeds its generator from the clock, the test needs a fixed seed
#define private public
#include "RNG.h"
#undef private

#include "../../gemrb/tests/core/LiveGameFixture.h"
#include "Streams/FileStream.h"
#include "Strings/StringConversion.h"
#include "System/VFS.h"

using namespace GemRB;

TEST(BloodBridgeTest, T3_CallsExportedBloodFunction)
{
	EXPECT_EQ(gemrb_blood_abi_version(), 1U);
	EXPECT_EQ(blood_last_trap_code(), 0);
}

static int64_t Decode(const std::string& encoding, const std::string& bytes, std::vector<uint16_t>& units)
{
	auto data = [](const std::string& s) { return reinterpret_cast<const uint8_t*>(s.data()); };
	const int64_t result = gemrb_blood_decode(data(encoding), encoding.size(), data(bytes), bytes.size(), units.data(), units.size());
	EXPECT_EQ(blood_last_trap_code(), 0);
	return result;
}

TEST(BloodBridgeTest, T55_ConvertsText)
{
	std::vector<uint16_t> units(8);
	EXPECT_EQ(Decode("GBK", "\xC4\xE3\x61", units), 2);
	EXPECT_EQ(units[0], 0x4F60);
	EXPECT_EQ(units[1], 0x0061);
	EXPECT_EQ(Decode("GBK", "\xC4", units), -2);
	EXPECT_EQ(Decode("NOPE", "a", units), -1);
	EXPECT_EQ(Decode("GBK", "", units), 0);

	std::vector<uint16_t> one(1);
	EXPECT_EQ(Decode("GBK", "\xC4\xE3\x61", one), -3);
}

TEST(BloodBridgeTest, T66_RandomNumbersEqualLibstdcxx)
{
	RNG& rng = RNG::getInstance();
	gemrb_blood_rng_seed(rng.state, 313, 42);
	std::mt19937_64 engine(42);
	const int64_t far = int64_t(1) << 40;
	std::uniform_int_distribution<int> die(1, 6);
	std::uniform_int_distribution<int64_t> wide(-far, far);
	std::bernoulli_distribution half(0.5F);
	std::bernoulli_distribution rare(0.05F);
	for (int i = 0; i < 1000; ++i) {
		SCOPED_TRACE(i);
		ASSERT_EQ(rng.rand<int>(1, 6), die(engine));
		ASSERT_EQ(rng.rand<int64_t>(-far, far), wide(engine));
		ASSERT_EQ(rng.randPct(0.5F), half(engine));
		ASSERT_EQ(rng.randPct(0.05F), rare(engine));
	}
}

static int64_t FixPathInBlood(const std::string& path, size_t space, std::string& out)
{
	std::vector<uint8_t> buffer(space);
	const int64_t length = gemrb_blood_fix_path(reinterpret_cast<const uint8_t*>(path.data()), path.size(), buffer.data(), buffer.size());
	EXPECT_EQ(blood_last_trap_code(), 0);
	out.assign(buffer.begin(), buffer.begin() + std::max<int64_t>(length, 0));
	return length;
}

TEST(BloodBridgeTest, T92_DecryptsAndCleansPaths)
{
	FileStream file;
	ASSERT_TRUE(file.Open("tests/resources/streams/file_encrypted.bin"));
	std::vector<uint8_t> bytes(file.Size());
	ASSERT_EQ(file.Read(bytes.data(), bytes.size()), 66);
	bytes.erase(bytes.begin(), bytes.begin() + 2);
	std::vector<uint8_t> part(bytes.begin() + 10, bytes.begin() + 20);

	gemrb_blood_stream_decrypt(bytes.data(), bytes.size(), 0);
	EXPECT_EQ(blood_last_trap_code(), 0);
	for (int i = 0; i < 64; ++i) EXPECT_EQ(bytes[i], i);
	gemrb_blood_stream_decrypt(part.data(), part.size(), 10);
	EXPECT_EQ(blood_last_trap_code(), 0);
	for (int i = 0; i < 10; ++i) EXPECT_EQ(part[i], i + 10);

	std::string fixed;
	EXPECT_EQ(FixPathInBlood("a//b/", 5, fixed), 3);
	EXPECT_EQ(fixed, "a/b");
	EXPECT_EQ(FixPathInBlood("a//b/", 1, fixed), -3);

	const std::string path = "a/\xE4";
	std::vector<uint8_t> out(16);
	EXPECT_EQ(gemrb_blood_resolve_case(reinterpret_cast<const uint8_t*>(path.data()), path.size(), out.data(), out.size()), -2);
	EXPECT_EQ(blood_last_trap_code(), 0);
}

TEST(BloodBridgeTest, T94_PathFunctionsUseBlood)
{
	char pattern[] = "/tmp/gemrb_bridge_XXXXXX";
	ASSERT_NE(mkdtemp(pattern), nullptr);
	const path_t root = pattern;
	const path_t dir = root + "/Dir";
	const std::vector<path_t> names { "/\u00D6.txt", "/\u1E9E.txt", "/n\xE4.txt" };
	ASSERT_TRUE(MakeDirectory(dir));
	for (const path_t& name : names) {
		FileStream file;
		ASSERT_TRUE(file.Create(dir + name));
	}

	auto fix = [](path_t path) { return FixPath(path); };
	auto resolve = [](path_t path) { return ResolveCase(path); };
	EXPECT_EQ(fix(root + "/a//b//c/"), root + "/a/b/c");
	EXPECT_EQ(resolve(root + "/dir/\u00F6.TXT"), dir + "/\u00D6.txt");
	// D1: C++ takes this for the file above
	EXPECT_EQ(resolve(root + "/dir/\u00E4.txt"), dir + "/\u00E4.txt");
	EXPECT_EQ(resolve(root + "/dir/\u00DF.txt"), dir + "/\u1E9E.txt");
	EXPECT_EQ(resolve(dir + "/n\xE4.txt"), dir + "/n\xE4.txt");
	EXPECT_EQ(fix(dir + "//n\xE4.txt"), dir + "/n\xE4.txt");
	// KEYImporter passes the names of BIF files with their zero byte
	path_t terminated = root + "/dir/\u00F6.TXT";
	terminated.push_back('\0');
	terminated = resolve(terminated);
	EXPECT_STREQ(terminated.c_str(), (dir + "/\u00D6.txt").c_str());
	EXPECT_TRUE(FileExists(terminated));

	for (const path_t& name : names) EXPECT_TRUE(UnlinkFile(dir + name));
	EXPECT_TRUE(RemoveDirectory(dir));
	EXPECT_TRUE(RemoveDirectory(root));
}

struct Recorder : Logger::LogWriter {
	std::mutex lock;
	std::vector<Logger::LogMessage> messages;

	Recorder()
		: LogWriter(DEBUG) {}
	void WriteLogMessage(const Logger::LogMessage& msg) override
	{
		std::lock_guard<std::mutex> guard(lock);
		if (msg.owner == "String") messages.push_back(msg);
	}
	std::vector<Logger::LogMessage> Take()
	{
		// the messages are written by a thread
		for (int i = 0; i < 100; ++i) {
			std::this_thread::sleep_for(std::chrono::milliseconds(10));
			std::lock_guard<std::mutex> guard(lock);
			if (!messages.empty()) break;
		}
		std::this_thread::sleep_for(std::chrono::milliseconds(20));
		std::lock_guard<std::mutex> guard(lock);
		return std::move(messages);
	}
};

class BloodTextTest : public LiveGameTest {};

TEST_F(BloodTextTest, T56_WideTextIsComplete)
{
	const EncodingStruct saved = core->TLKEncoding;
	core->TLKEncoding.encoding = "GBK";
	core->TLKEncoding.widechar = true;
	EXPECT_EQ(StringFromTLK(StringView("\xC4\xE3")), u"\u4F60");
	EXPECT_EQ(StringFromTLK(StringView("\xC4\xE3\xBA\xC3\x61")), u"\u4F60\u597D\u0061");
	EXPECT_EQ(StringFromTLK(StringView("\x61\xC4\xE3\xBA\xC3")), u"\u0061\u4F60\u597D");
	core->TLKEncoding = saved;
}

TEST_F(BloodTextTest, T57_ConversionErrorsStayEmptyStrings)
{
	auto recorder = std::make_shared<Recorder>();
	AddLogWriter(recorder);

	auto expectError = [&](const std::string& encoding, const char* kind) {
		SCOPED_TRACE(encoding);
		const auto messages = recorder->Take();
		ASSERT_EQ(messages.size(), size_t(1));
		EXPECT_EQ(messages[0].level, ERROR);
		EXPECT_NE(messages[0].message.find(encoding), std::string::npos) << messages[0].message;
		EXPECT_NE(messages[0].message.find(kind), std::string::npos) << messages[0].message;
		// Only the C++ branch reports errno, so its text means that the engine did not call Blood.
		for (int code : { EINVAL, EILSEQ, E2BIG }) {
			EXPECT_EQ(messages[0].message.find(strerror(code)), std::string::npos) << messages[0].message;
		}
	};
	EncodingStruct encoding;
	encoding.encoding = "GBK";
	EXPECT_TRUE(StringFromEncodedView(StringView("\xC4"), encoding).empty());
	expectError("GBK", "malformed");
	encoding.encoding = "NOPE";
	EXPECT_TRUE(StringFromEncodedView(StringView("a"), encoding).empty());
	expectError("NOPE", "unknown");
	EXPECT_TRUE(RecodedStringFromWideStringBytes(u"a", 2, "NOPE").empty());
	expectError("NOPE", "unknown");
	EXPECT_TRUE(RecodedStringFromWideStringBytes(u"\u0436", 2, "ISO-8859-1").empty());
	expectError("ISO-8859-1", "malformed");
	const char16_t surrogate = 0xD800;
	EXPECT_TRUE(RecodedStringFromWideStringBytes(&surrogate, 2, "UTF-8").empty());
	expectError("UTF-8", "malformed");
}

TEST_F(BloodTextTest, T68_ClosingSequenceFits)
{
	auto recorder = std::make_shared<Recorder>();
	AddLogWriter(recorder);
	EXPECT_EQ(RecodedStringFromWideStringBytes(u"\u3042\u3042", 4, "ISO-2022-JP"), "\x1B$B$\"$\"\x1B(B");
	// here only the closing sequence does not fit the first buffer
	EXPECT_EQ(RecodedStringFromWideStringBytes(u"A\u3042", 4, "ISO-2022-JP"), "A\x1B$B$\"\x1B(B");
	EXPECT_TRUE(recorder->Take().empty());
}

TEST_F(BloodTextTest, T69_DecodedTextMayBeLonger)
{
	auto recorder = std::make_shared<Recorder>();
	AddLogWriter(recorder);
	EncodingStruct encoding;
	encoding.encoding = "TSCII";
	EXPECT_EQ(StringFromEncodedView(StringView("\x82"), encoding), u"\u0BB8\u0BCD\u0BB0\u0BC0");
	EXPECT_TRUE(recorder->Take().empty());
}
