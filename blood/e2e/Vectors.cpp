// SPDX-FileCopyrightText: 2026 Contributors to the GemRB project <https://gemrb.org>
//
// SPDX-License-Identifier: GPL-2.0-or-later

// Prints the test vectors of WS-01 to WS-09 from the C++ code. blood/e2e/vectors_e2e.py runs it (scenarios T59, T93, T114, T123, T175, T203, T331, T427, T548).
// Usage, from a directory in which ../../tester.cfg exists: blood_vectors <output directory>
// The format and the inputs must stay in step with Vectors and Inputs in blood/testkit/testkit.blood.

#ifdef USE_BLOOD
	#error "the vectors must come from the C++ code, build without USE_BLOOD"
#endif

#include "ie_stats.h"

#include "Cache.h"
#include "Compressor.h"
#include "LRUCache.h"
#include "Polygon.h"
#include "Region.h"
#include "Trace.h"

#include <random>
// the engine seeds its generator from the clock, the vectors need a fixed seed
#define private public
#include "RNG.h"
#undef private

#include "Resource.h"
#include "SaveGame.h"
// the positions of the areas in a saved game are only visible to the game
#define private public
#include "SaveGameAREExtractor.h"
#undef private

#include <algorithm>
#include <array>
#include <atomic>
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>
// the caches of the tables, and what is read from strings.2da and the spawn files
#define private public
#include "DisplayMessage.h"
#include "GameData.h"
#include "IniSpawn.h"
#undef private

#include "ArchiveImporter.h"
#include "BucketPriorityQueue.h"
#include "DataFileMgr.h"
#include "Geometry.h"
#include "Map.h"
#include "Orientation.h"
#include "ResourceManager.h"
#include "ResourceSource.h"
#include "StringMgr.h"
#include "SymbolMgr.h"

#include "../../gemrb/tests/core/LiveGameFixture.h"
#include "Audio/Playback.h"
#include "GameScript/GSUtils.h"
#include "Logging/Loggers/Stdio.h"
#include "Scriptable/Actor.h"
#include "Streams/FileCache.h"
#include "Streams/FileStream.h"
#include "Streams/MemoryStream.h"
#include "Strings/StringConversion.h"
#include "Strings/UTF8Comparison.h"
#include "System/FileFilters.h"

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <dirent.h>
#include <sys/resource.h>
#include <sys/wait.h>
#include <thread>
#include <unistd.h>

using namespace GemRB;

static std::string outDir;

static uint64_t Fnv(uint64_t hash, const std::string& bytes)
{
	for (unsigned char c : bytes) {
		hash = (hash ^ c) * 0x100000001b3ULL;
	}
	return hash;
}
static constexpr uint64_t FNV_START = 0xcbf29ce484222325ULL;

// splitmix64, so that Blood tests can make the same inputs
struct Inputs {
	uint64_t state;

	int pick(int lo, int hi)
	{
		state += 0x9E3779B97F4A7C15ULL;
		uint64_t z = state;
		z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
		z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
		z ^= z >> 31;
		return lo + int(z % uint64_t(hi - lo + 1));
	}
	Point point(int range)
	{
		const int x = pick(-range, range);
		return Point(x, pick(-range, range));
	}
	Region region(int range, int minSize, int maxSize)
	{
		const Point p = point(range);
		const int w = pick(minSize, maxSize);
		return Region(p, Size(w, pick(minSize, maxSize)));
	}
};

struct VectorFile {
	FILE* f;
	explicit VectorFile(const char* name)
		: f(fopen((outDir + "/" + name).c_str(), "wb"))
	{
		if (!f) {
			perror(name);
			exit(1);
		}
	}
	~VectorFile() { fclose(f); }
};

// The first lines of a section are written out. All lines count for the hash, which is written every 100 lines.
struct Section {
	static constexpr size_t ALL = size_t(-1);
	VectorFile& file;
	size_t head;
	size_t count = 0;
	uint64_t hash = FNV_START;

	Section(VectorFile& file, const std::string& name, size_t head = 20)
		: file(file), head(head)
	{
		fprintf(file.f, "[%s]\n", name.c_str());
	}
	~Section()
	{
		if (head != ALL && count % 100) End();
	}
	void End()
	{
		fprintf(file.f, "#%zu %016llx\n", count, (unsigned long long) hash);
		hash = FNV_START;
	}
	template<typename... ARGS>
	void Line(const char* format, ARGS&&... args)
	{
		const std::string line = fmt::format(format, std::forward<ARGS>(args)...) + "\n";
		if (count < head) fputs(line.c_str(), file.f);
		hash = Fnv(hash, line);
		if (++count % 100 == 0 && head != ALL) End();
	}
};

static std::string Str(const BasePoint& p)
{
	return fmt::format("{},{}", p.x, p.y);
}
static std::string Str(const Region& r)
{
	return fmt::format("{},{} {}x{}", r.x, r.y, r.w, r.h);
}
static int Range(int i)
{
	return i % 2 ? 2000 : 20;
}

static void Random()
{
	VectorFile file("rng.txt");
	RNG& rng = RNG::getInstance();
	for (uint64_t seed : { 0, 42, 20260317 }) {
		rng.engine.seed(seed);
		auto draw = [&](const char* kind, auto fn) {
			Section s(file, fmt::format("{} {}", seed, kind), 8);
			for (int i = 0; i < 1000; ++i) s.Line("{}", fn());
		};
		draw("raw", [&] { return uint64_t(rng.engine()); });
		draw("1..6", [&] { return rng.rand<int32_t>(1, 6); });
		draw("-10..10", [&] { return rng.rand<int32_t>(-10, 10); });
		draw("i32", [&] { return rng.rand<int32_t>(std::numeric_limits<int32_t>::min(), std::numeric_limits<int32_t>::max()); });
		draw("0..2^40", [&] { return rng.rand<int64_t>(0, int64_t(1) << 40); });
		draw("u64", [&] { return rng.rand<uint64_t>(0, std::numeric_limits<uint64_t>::max()); });
		draw("chance 0.5", [&] { return int(rng.randPct(0.5F)); });
		draw("chance 0.05", [&] { return int(rng.randPct(0.05F)); });
		// libstdc++ rejects every fourth draw
		draw("0..3*2^62-1", [&] { return rng.rand<uint64_t>(0, (uint64_t(3) << 62) - 1); });
	}
}

static void GeometryVectors()
{
	VectorFile file("geometry.txt");
	constexpr int N = 1000;
	{
		Section s(file, "distance");
		Inputs in { 1 };
		for (int i = 0; i < N; ++i) {
			const Point p = in.point(Range(i));
			const Point q = in.point(Range(i));
			s.Line("{} {} = {} {}", Str(p), Str(q), Distance(p, q), SquaredDistance(p, q));
		}
	}
	{
		Section s(file, "area");
		Inputs in { 2 };
		for (int i = 0; i < N; ++i) {
			const Point a = in.point(Range(i));
			const Point b = in.point(Range(i));
			const Point c = in.point(Range(i));
			s.Line("{} {} {} = {} {} {}", Str(a), Str(b), Str(c), area2(a, b, c), int(left(a, b, c)), int(collinear(a, b, c)));
		}
	}
	{
		Section s(file, "segments");
		Inputs in { 3 };
		for (int i = 0; i < N; ++i) {
			const Point a = in.point(Range(i));
			const Point b = in.point(Range(i));
			const Point c = in.point(Range(i));
			const Point d = in.point(Range(i));
			Point hit;
			const bool met = intersectSegments(a, b, c, d, hit);
			s.Line("{} {} {} {} = {}", Str(a), Str(b), Str(c), Str(d), met ? Str(hit) : "none");
		}
	}
	{
		Section s(file, "scanline");
		Inputs in { 4 };
		for (int i = 0; i < N; ++i) {
			const Point a = in.point(Range(i));
			const Point b = in.point(Range(i));
			const int y = in.pick(-Range(i), Range(i));
			int x = 0;
			const bool met = intersectSegmentScanline(a, b, y, x);
			s.Line("{} {} {} = {}", Str(a), Str(b), y, met ? fmt::format("{}", x) : "none");
		}
	}
	{
		// compared with a tolerance, so there is no hash
		Section s(file, "angles", Section::ALL);
		Inputs in { 5 };
		for (int i = 0; i < N; ++i) {
			const Point p = in.point(Range(i));
			const Point q = in.point(Range(i));
			s.Line("{:.8f} {:.8f}", AngleFromPoints(p, q), AngleFromPoints(p, q, true));
		}
		const Point corners[] = { Point(0, 0), Point(1, 0), Point(-1, 0), Point(0, 1), Point(0, -1), Point(1, 1), Point(-1, -1) };
		for (const Point& p : corners) {
			s.Line("{:.8f} {:.8f}", AngleFromPoints(p, Point()), AngleFromPoints(p, Point(), true));
		}
	}
	{
		Section s(file, "rotate");
		Inputs in { 6 };
		for (int i = 0; i < N; ++i) {
			const Point p = in.point(Range(i));
			const int angle = in.pick(-202, 202);
			s.Line("{} {}/64 = {}", Str(p), angle, Str(RotatePoint(p, float(angle) / 64)));
		}
	}
	{
		Section s(file, "within");
		Inputs in { 7 };
		for (int i = 0; i < N; ++i) {
			const Point p = in.point(100);
			const Point q = in.point(100);
			const int r = in.pick(0, 150);
			const int r2 = in.pick(0, 15);
			s.Line("{} {} {} {} = {} {} {}", Str(p), Str(q), r, r2, int(p.IsWithinRadius(r, q)), int(p.IsWithinEllipse(r2, q)), int(p.IsWithinEllipse(r2, q, 10, 20)));
		}
	}
	{
		Section s(file, "regions");
		Inputs in { 8 };
		for (int i = 0; i < N; ++i) {
			const Region a = in.region(50, 0, 60);
			const Region b = in.region(50, 0, 60);
			const Point p = in.point(60);
			s.Line("{} {} {} = {} {} {} {} {} {} {}", Str(a), Str(b), Str(p), int(a.PointInside(p)), int(a.RectInside(b)), int(a.IntersectsRegion(b)),
			       Str(a.Intersect(b)), Str(a.Center()), Str(a.Maximum()), Str(Region::RegionEnclosingRegions(a, b)));
		}
	}
	{
		Section s(file, "resize");
		Inputs in { 9 };
		for (int i = 0; i < N; ++i) {
			const Region a = in.region(50, 0, 60);
			const Region b = in.region(50, 0, 60);
			const Point p = in.point(120);
			const int amount = in.pick(-10, 10);
			const int percent = in.pick(1, 300);
			Region point = a;
			point.ExpandToPoint(p);
			Region region = a;
			region.ExpandToRegion(b);
			Region sides = a;
			sides.ExpandAllSides(amount);
			Region scaled = a;
			scaled.Scale(percent);
			Region unscaled = a;
			unscaled.Unscale(percent);
			s.Line("{} {} {} {} {} = {} {} {} {} {} {}", Str(a), Str(b), Str(p), amount, percent, Str(point), Str(region), Str(sides), Str(scaled), Str(unscaled),
			       Str(Region::RegionFromPoints(b.origin, p)));
		}
	}
	{
		Section s(file, "intercept");
		Inputs in { 10 };
		for (int i = 0; i < N; ++i) {
			const Region a = in.region(50, 2, 60);
			const Point p = in.point(200);
			s.Line("{} {} = {}", Str(a), Str(p), Str(a.Intercept(p)));
		}
	}
	auto points = [](const std::vector<BasePoint>& list) {
		std::string text = fmt::format("{}:", list.size());
		for (const auto& p : list) text += " " + Str(p);
		return text;
	};
	{
		Section s(file, "circle", 5);
		Inputs in { 11 };
		for (int i = 0; i < N; ++i) {
			const Point p = in.point(100);
			const int r = in.pick(0, 40);
			const int octants = in.pick(0, 255);
			s.Line("{} {} {} = {} {}", Str(p), r, octants, points(PlotCircle(p, r)), points(PlotCircle(p, r, octants)));
		}
	}
	{
		Section s(file, "ellipse", 5);
		Inputs in { 12 };
		for (int i = 0; i < N; ++i) {
			Region a = in.region(50, 0, 30);
			// for 1 by 1 the radius -1 wraps to 65535
			if (a.w == 1 && a.h == 1) a.w = 2;
			s.Line("{} = {}", Str(a), points(PlotEllipse(a)));
		}
	}
	{
		Section s(file, "searchmap");
		Inputs in { 13 };
		for (int i = 0; i < N; ++i) {
			const Point p = in.point(2000);
			const SearchmapPoint tile(p);
			s.Line("{} = {} {} {}", Str(p), Str(tile), Str(tile.ToNavmapOrigin()), Str(tile.ToNavmapCenter()));
		}
	}
	{
		Section s(file, "facing");
		Inputs in { 14 };
		for (int i = 0; i < N; ++i) {
			const Point p = in.point(Range(i));
			const Point q = in.point(Range(i));
			s.Line("{} {} = {}", Str(p), Str(q), int(GetOrient(p, q)));
		}
	}
	{
		Section s(file, "orientations", Section::ALL);
		for (int i = 0; i < MAX_ORIENT; ++i) {
			const orient_t o = orient_t(i);
			std::string faces;
			for (int j = 0; j < MAX_ORIENT; ++j) faces += fmt::format(" {}", int(GetNextFace(o, orient_t(j))));
			// flipping S gives 16, which is no orientation
			s.Line("{} = {} {} {} {} {} {} {} {} {} {} {}{}", i, int(ReduceToHalf(o)), int(ReflectOrientation(o)), i ? fmt::format("{}", int(FlipOrientation(o))) : "-",
			       int(NextOrientation(o)), int(NextOrientation(o, 5)), int(PrevOrientation(o)), int(PrevOrientation(o, 5)), int(GetMathyOrientation(o)),
			       Str(OrientedOffset(o, 7)), int(SixteenToNine[i]), int(SixteenToFive[i]), faces);
		}
	}
}

static void Polygons(VectorFile& file, const std::string& prefix, uint64_t seed, bool bounded)
{
	std::vector<Gem_Polygon> polygons;
	{
		Section s(file, prefix + "contains");
		Inputs in { seed };
		for (int i = 0; i < 100; ++i) {
			std::vector<Point> corners(in.pick(3, 12));
			std::string text;
			for (Point& p : corners) {
				p.x = in.pick(0, 60);
				p.y = in.pick(0, 60);
				text += " " + Str(p);
			}
			if (bounded) {
				const Region bounds = in.region(30, 1, 90);
				polygons.emplace_back(std::move(corners), &bounds);
			} else {
				polygons.emplace_back(std::move(corners));
			}
			const Region& box = polygons.back().BBox;
			s.Line("polygon{} = {}", text, Str(box));
			for (int y = box.y - 1; y <= box.y + box.h + 1; ++y) {
				std::string row;
				for (int x = box.x - 1; x <= box.x + box.w + 1; ++x) row += polygons.back().PointIn(x, y) ? '1' : '0';
				s.Line("{}", row);
			}
		}
	}
	Section s(file, prefix + "intersects");
	Inputs in { seed + 1 };
	for (const Gem_Polygon& polygon : polygons) {
		for (int i = 0; i < 10; ++i) {
			const Region r = in.region(60, 0, 40);
			s.Line("{} = {}", Str(r), int(polygon.IntersectsRect(r)));
		}
	}
}

static void Queue()
{
	VectorFile file("queue.txt");
	static BucketPriorityQueue queue;
	queue.Reserve(4096);
	{
		Section s(file, "ties", Section::ALL);
		for (int i = 0; i < 10; ++i) queue.Push(SearchmapPoint(i, 0), i, 100);
		while (!queue.IsEmpty()) s.Line("{}", queue.Pop().x);
	}
	Section s(file, "mixed", 50);
	queue.Clear();
	Inputs in { 30 };
	for (int i = 0; i < 20000; ++i) {
		if (in.pick(0, 2)) {
			const int cell = in.pick(0, 4095);
			const int cost = in.pick(0, 1500);
			queue.Push(SearchmapPoint(cell, 0), cell, cost);
			s.Line("push {} {}", cell, cost);
		} else if (queue.IsEmpty()) {
			s.Line("empty");
		} else {
			s.Line("pop {}", queue.Pop().x);
		}
	}
}

static std::string Utf8(const String& text)
{
	std::string out;
	for (size_t i = 0; i < text.length(); ++i) {
		uint32_t c = text[i];
		if (c >= 0xD800 && c < 0xDC00) c = 0x10000 + ((c - 0xD800) << 10) + (text[++i] - 0xDC00);
		if (c < 0x80) {
			out += char(c);
		} else if (c < 0x800) {
			out += { char(0xC0 | c >> 6), char(0x80 | (c & 0x3F)) };
		} else if (c < 0x10000) {
			out += { char(0xE0 | c >> 12), char(0x80 | (c >> 6 & 0x3F)), char(0x80 | (c & 0x3F)) };
		} else {
			out += { char(0xF0 | c >> 18), char(0x80 | (c >> 12 & 0x3F)), char(0x80 | (c >> 6 & 0x3F)), char(0x80 | (c & 0x3F)) };
		}
	}
	return out;
}

static std::string Hex(const std::string& bytes)
{
	std::string out;
	for (unsigned char c : bytes) out += fmt::format("{:02x}", c);
	return out.empty() ? "-" : out;
}

static void Encodings()
{
	VectorFile file("encodings.txt");
	EncodingStruct encoding;
	auto decode = [&](const std::string& bytes) { return Utf8(StringFromEncodedView(StringView(bytes), encoding)); };
	for (const char* name : { "CP1250", "CP1251", "CP1252", "ISO-8859-1", "GBK", "BIG5", "SJIS", "EUCKR" }) {
		encoding.encoding = name;
		Section s(file, name, Section::ALL);
		for (int i = 0; i < 256; ++i) s.Line("{:02x} {}", i, Hex(decode(std::string(1, char(i)))));
	}
	for (const char* name : { "GBK", "BIG5", "SJIS", "EUCKR" }) {
		encoding.encoding = name;
		Section s(file, fmt::format("{} pairs", name), Section::ALL);
		for (int i = 0; i < 256; ++i) {
			uint64_t hash = FNV_START;
			int good = 0;
			for (int j = 0; j < 256; ++j) {
				const std::string text = decode({ char(i), char(j) });
				good += !text.empty();
				// FF ends each text, because it is never part of UTF-8
				hash = Fnv(hash, text + '\xff');
			}
			s.Line("{:02x} {} {:016x}", i, good, hash);
		}
	}
}

static void KnownComparison()
{
	VectorFile file("known_differences_comparison.txt");
	Section s(file, "UTF8_stricmp", Section::ALL);
	const char* pairs[][2] = { { "ä", "ö" }, { "ж", "ä" }, { "你", "好" }, { "ä", "Ä" }, { "é", "e" } };
	for (const auto& pair : pairs) s.Line("{} {} {}", pair[0], pair[1], int(UTF8_stricmp(pair[0], pair[1])));
}

struct CachedItem {
	void evictionNotice() const {}
};
struct Always {
	bool operator()(const CachedItem&) const { return true; }
};

static void KnownCache()
{
	VectorFile file("known_differences_lru.txt");
	Section s(file, "touch the only entry", Section::ALL);
	auto present = [&](size_t size, const char* added) {
		// never freed, because the list is corrupt after Touch
		auto& cache = *new LRUCache<CachedItem, Always>(size);
		cache.SetAt(StringView("a"));
		cache.Touch(StringView("a"));
		std::string keys = "a";
		keys += added;
		std::string found;
		for (const char* c = added; *c; ++c) cache.SetAt(StringView(std::string(1, *c)));
		for (char c : keys) {
			if (cache.Lookup(StringView(std::string(1, c)))) found += c;
		}
		s.Line("{} {}", size, found);
	};
	present(1, "bcd");
	present(2, "bc");

	// only b is left, although the cache has room for a (D8)
	Section existing(file, "set an existing key", Section::ALL);
	LRUCache<CachedItem, Always> cache(2);
	for (const char* key : { "a", "b", "b" }) cache.SetAt(StringView(key));
	existing.Line("{}{}", cache.Lookup(StringView("a")) ? "a" : "", cache.Lookup(StringView("b")) ? "b" : "");
}

static void LogAll(const char* name, LogLevel level)
{
	ToggleLogging(true);
	AddLogWriter(createStreamLogWriter(fopen((outDir + "/" + name).c_str(), "wb")));
	SetMainLogLevel(level);
	for (LogLevel l : { FATAL, ERROR, WARNING, MESSAGE, COMBAT, DEBUG }) Log(l, "Core", "hi {{}} 你");
	// messages are written by a thread, which drops the queue when logging ends
	std::this_thread::sleep_for(std::chrono::milliseconds(300));
	FlushLogs();
	ToggleLogging(false, true);
	SetMainLogLevel(FATAL);
}

// The ellipse of 1 by 1 is a circle with radius 65535, so only the number of its points is written.
static void KnownGeometry()
{
	VectorFile file("known_differences_geometry.txt");
	{
		Section s(file, "ellipse", Section::ALL);
		s.Line("7,9 1x1 = {}", PlotEllipse(Region(7, 9, 1, 1)).size());
		std::string points;
		for (const auto& p : PlotEllipse(Region(7, 9, 2, 2))) points += " " + Str(p);
		s.Line("7,9 2x2 ={}", points);
	}
	Section s(file, "flipped", Section::ALL);
	s.Line("{} = {}", int(S), int(FlipOrientation(S)));
}

static void KnownWideText()
{
	LiveGameTest::SetUpTestSuite();
	VectorFile file("known_differences_encodings.txt");
	Section s(file, "GBK wide", Section::ALL);
	core->TLKEncoding.encoding = "GBK";
	core->TLKEncoding.widechar = true;
	for (const char* bytes : { "\xC4\xE3", "\xC4\xE3\xBA\xC3\x61", "\x61\xC4\xE3\xBA\xC3" }) {
		s.Line("{} {}", Hex(bytes), Hex(Utf8(StringFromTLK(StringView(bytes)))));
	}

	Section last(file, "last character", Section::ALL);
	const char* texts[][2] = { { "CP1255", "\xE0" }, { "CP1258", "abca" } };
	for (const auto& text : texts) {
		EncodingStruct encoding;
		encoding.encoding = text[0];
		last.Line("{} {} {}", text[0], Hex(text[1]), Hex(Utf8(StringFromEncodedView(StringView(text[1]), encoding))));
	}
}

static std::unique_ptr<MemoryStream> Memory(const std::string& bytes)
{
	void* data = malloc(bytes.size() + 1);
	memcpy(data, bytes.data(), bytes.size());
	return std::make_unique<MemoryStream>("memory", data, bytes.size());
}

static std::string Pick(Inputs& in, const std::vector<std::string>& choices, int least, int most)
{
	std::string text;
	for (int left = in.pick(least, most); left > 0; --left) text += choices[in.pick(0, int(choices.size()) - 1)];
	return text;
}

// The inputs avoid the defects D9 to D16, which KnownStreams shows.
static void Streams()
{
	VectorFile file("streams.txt");
	{
		Section s(file, "lines");
		Inputs in { 40 };
		for (int i = 0; i < 1000; ++i) {
			std::string bytes = Pick(in, { "a", "b", "\xE4", " ", "\t", "\r", "\n", "\r\n", "cd", "efg" }, 1, 30);
			if (bytes.back() == '\r') bytes += "a";
			int limit = in.pick(0, 12);
			// a limit of 1 never reads anything
			if (limit == 1) limit = 0;
			auto stream = Memory(bytes);
			std::string out = fmt::format("{} {} =", Hex(bytes), limit);
			std::string line;
			while (stream->ReadLine(line, limit) != DataStream::Error) {
				out += fmt::format(" {}@{}", Hex(line), stream->GetPos());
			}
			s.Line("{}", out);
		}
	}
	{
		Section s(file, "decrypt");
		Inputs in { 41 };
		for (int i = 0; i < 300; ++i) {
			std::string bytes;
			for (int left = in.pick(1, 150); left > 0; --left) bytes += char(in.pick(0, 255));
			const int at = in.pick(0, int(bytes.size()) - 1);
			std::string out(in.pick(1, int(bytes.size()) - at), '\0');
			auto stream = Memory("\xFF\xFF" + bytes);
			stream->CheckEncrypted();
			stream->Seek(at, GEM_STREAM_START);
			stream->Read(&out[0], out.size());
			s.Line("{} {} = {}", Hex(bytes), at, Hex(out));
		}
	}
	{
		// none of the names exists, so FixPath finds nothing to correct
		Section s(file, "fix path");
		Inputs in { 42 };
		for (int i = 0; i < 300; ++i) {
			std::string path = Pick(in, { "/" }, 0, 3);
			for (int left = in.pick(0, 4); left > 0; --left) {
				const std::string separators = Pick(in, { "/" }, 1, 3);
				path += Pick(in, { "zz", "Q q", "x.Y", ":" }, 1, 2) + separators;
			}
			path += "end";
			std::string fixed = path;
			FixPath(fixed);
			s.Line("{} = {}", path, fixed);
		}
	}
	{
		Section s(file, "join");
		Inputs in { 43 };
		const std::vector<std::string> pieces { "/", "zz", "x.Y", ":" };
		for (int i = 0; i < 300; ++i) {
			const std::string a = Pick(in, pieces, 0, 3);
			const std::string b = Pick(in, pieces, 0, 3);
			const std::string c = Pick(in, pieces, 0, 3);
			const std::string joined = PathJoin<false>(a, b, c);
			s.Line("{}|{}|{} = {}|{}|{}", a, b, c, joined, PathJoinExt<false>(a, b, c), ExtractFileFromPath(joined));
		}
	}
	{
		Section s(file, "filters");
		Inputs in { 44 };
		const std::vector<std::string> letters { "a", "A", "0", "1", "." };
		for (int i = 0; i < 1000; ++i) {
			const std::string name = Pick(in, letters, 0, 6);
			const std::string extension = Pick(in, letters, 0, 2);
			const std::string suffix = Pick(in, letters, 0, 3);
			s.Line("{}|{}|{} = {} {}", name, extension, suffix, int(ExtFilter(extension)(name)), int(EndsWithFilter(suffix)(name)));
		}
	}
}

static void KnownStreams()
{
	VectorFile file("known_differences_streams.txt");
	{
		Section s(file, "FixPath", Section::ALL);
		for (path_t path : { "a//b/", "a//b//c/", "/" }) {
			const path_t before = path;
			s.Line("{} = {}", before, FixPath(path));
		}
	}
	{
		Section s(file, "ReadLine with CR as the last byte", Section::ALL);
		auto stream = Memory("ab\r");
		for (int i = 0; i < 3; ++i) {
			std::string line;
			const strret_t read = stream->ReadLine(line);
			s.Line("{} {}@{}", read, Hex(line), stream->GetPos());
		}
	}
	// bytes 0 to 63, encrypted
	const std::string path = __FILE__;
	const path_t encrypted = path.substr(0, path.rfind('/')) + "/../../gemrb/tests/resources/streams/file_encrypted.bin";
	{
		Section s(file, "Seek to 10 in an encrypted file", Section::ALL);
		FileStream stream;
		uint8_t byte = 0;
		if (!stream.Open(encrypted) || !stream.CheckEncrypted()) exit(1);
		stream.Seek(10, GEM_STREAM_START);
		stream.Read(&byte, 1);
		s.Line("{}", int(byte));
	}
	{
		Section s(file, "clone and second check of an encrypted file", Section::ALL);
		FileStream stream;
		uint8_t byte = 0;
		if (!stream.Open(encrypted) || !stream.CheckEncrypted()) exit(1);
		std::unique_ptr<DataStream> clone(stream.Clone());
		clone->Read(&byte, 1);
		s.Line("{} {}", int(byte), clone->Size());
		s.Line("{}", int(stream.CheckEncrypted()));
	}
	{
		Section s(file, "Seek to 9 in 6 bytes", Section::ALL);
		auto stream = Memory("abcdef");
		const strret_t result = stream->Seek(9, GEM_STREAM_START);
		s.Line("{} {} {}", result, stream->GetPos(), stream->Remains());
	}
}

static std::string RepoPath(const std::string& path)
{
	const std::string file = __FILE__;
	return file.substr(0, file.rfind('/')) + "/../../" + path;
}

static std::string ReadAll(const path_t& path)
{
	std::string bytes;
	FILE* f = fopen(path.c_str(), "rb");
	if (!f) return bytes;
	char buffer[4096];
	while (size_t count = fread(buffer, 1, sizeof(buffer), f)) bytes.append(buffer, count);
	fclose(f);
	return bytes;
}

static void WriteAll(const path_t& path, const std::string& bytes)
{
	FILE* f = fopen(path.c_str(), "wb");
	if (!f || fwrite(bytes.data(), 1, bytes.size(), f) != bytes.size() || fclose(f)) {
		perror(path.c_str());
		exit(1);
	}
}

static std::string Number(uint32_t value, int size = 4)
{
	std::string bytes;
	for (int i = 0; i < size; ++i) bytes += char(value >> (8 * i) & 0xff);
	return bytes;
}

static std::string SizeAndHash(const std::string& bytes)
{
	return fmt::format("{} {:016x}", bytes.size(), Fnv(FNV_START, bytes));
}

static std::string Content(DataStream& stream)
{
	std::string bytes(stream.Size(), '\0');
	stream.Seek(0, GEM_STREAM_START);
	if (!bytes.empty()) stream.Read(&bytes[0], bytes.size());
	return bytes;
}

// The file name, size and hash of a resource.
static std::string Load(const ResourceManager& manager, const std::string& name, SClass_ID type, bool withName = true)
{
	std::unique_ptr<DataStream> stream(manager.GetResourceStream(name, type, true));
	if (!stream) return "nothing";
	return (withName ? std::string(stream->filename.c_str()) + " " : "") + SizeAndHash(Content(*stream));
}

// Like Load, in a process of its own, because it can crash.
static std::string TryLoad(const ResourceManager& manager, const std::string& name, SClass_ID type)
{
	int ends[2];
	if (pipe(ends)) exit(1);
	const pid_t child = fork();
	if (child == 0) {
		const rlimit none {};
		setrlimit(RLIMIT_CORE, &none);
		const std::string text = Load(manager, name, type);
		_exit(write(ends[1], text.data(), text.size()) < 0);
	}
	close(ends[1]);
	char buffer[256];
	const ssize_t count = read(ends[0], buffer, sizeof(buffer));
	close(ends[0]);
	int status = 0;
	if (child < 0 || waitpid(child, &status, 0) != child || count < 0) exit(1);
	return WIFSIGNALED(status) ? "crash" : std::string(buffer, count);
}

// The engine, whose paths lead to a directory of our own.
struct TempGame {
	path_t dir;

	TempGame()
	{
		const char* base = getenv("TMPDIR");
		std::string name = std::string(base ? base : "/tmp") + "/gemrb_vectors_XXXXXX";
		if (!mkdtemp(&name[0])) {
			perror(name.c_str());
			exit(1);
		}
		dir = name;
		for (auto& paths : core->config.CD) paths.clear();
		core->config.GamePath = Dir("game");
		Dir("game/data");
		Cache("cache");
	}
	TempGame(const TempGame&) = delete;
	TempGame& operator=(const TempGame&) = delete;
	~TempGame()
	{
		if (system(("rm -rf '" + dir + "'").c_str())) perror(dir.c_str());
	}
	path_t Dir(const std::string& name) const
	{
		const path_t path = dir + "/" + name;
		if (!MakeDirectories(path)) exit(1);
		return path;
	}
	path_t Cache(const std::string& name) const
	{
		core->config.CachePath = Dir(name);
		return core->config.CachePath;
	}
};

static const std::string archives = "gemrb/tests/resources/archives/";

static std::string Zlib(const std::string& bytes)
{
	const path_t path = core->config.CachePath + "/zlib";
	FileStream out;
	if (!out.Create(path) || MakePluginHolder<Compressor>(PLUGIN_COMPRESSION_ZLIB)->Compress(&out, Memory(bytes).get()) != GEM_OK) exit(1);
	out.Close();
	const std::string packed = ReadAll(path);
	UnlinkFile(path);
	return packed;
}

static std::string Blocks(const std::string& bytes, size_t size)
{
	std::string out = "BIFCV1.0" + Number(bytes.size());
	for (size_t at = 0; at < bytes.size(); at += size) {
		const std::string block = bytes.substr(at, size);
		const std::string packed = Zlib(block);
		out += Number(block.size()) + Number(packed.size()) + packed;
	}
	return out;
}

static std::string Bytes(Inputs& in, int count)
{
	std::string bytes;
	for (; count > 0; --count) bytes += char(in.pick(0, 255));
	return bytes;
}

static std::string RandomBif(Inputs& in)
{
	const int files = in.pick(0, 5);
	const int tiles = in.pick(0, 3);
	uint32_t at = 20 + files * 16 + tiles * 20;
	std::string table = "BIFFV1  " + Number(files) + Number(tiles) + Number(20);
	std::string data;
	for (int i = 0; i < files; ++i) {
		const int index = in.pick(0, 7);
		const int high = in.pick(0, 3);
		const std::string bytes = Bytes(in, in.pick(0, 50));
		table += Number(high << 20 | index) + Number(at + data.size()) + Number(bytes.size()) + Number(0x3F4, 2) + Number(0, 2);
		data += bytes;
	}
	for (int i = 0; i < tiles; ++i) {
		const int index = in.pick(0, 3);
		const int count = in.pick(0, 3);
		const int size = in.pick(0, 20);
		const std::string bytes = Bytes(in, count * size);
		table += Number(index << 14) + Number(at + data.size()) + Number(count) + Number(size) + Number(0x3EB, 2) + Number(0, 2);
		data += bytes;
	}
	return table + data;
}

static void RandomGames(VectorFile& file)
{
	const std::vector<std::string> names = { "a", "B", "name", "LONGNAME", "longnamex" };
	const std::vector<SClass_ID> types = { IE_2DA_CLASS_ID, IE_TIS_CLASS_ID, IE_BMP_CLASS_ID, IE_BCS_CLASS_ID, 0x999 };
	Section s(file, "random");
	Inputs in { 60 };
	for (int round = 0; round < 100; ++round) {
		TempGame game;
		const int count = in.pick(1, 3);
		std::string table;
		std::string paths;
		for (int i = 0; i < count; ++i) {
			const int form = in.pick(0, 2);
			const std::string bif = RandomBif(in);
			const std::string path = fmt::format("{}/data/r{}.{}", core->config.GamePath, i, form == 1 ? "cbf" : "bif");
			const std::string name = fmt::format("data\\R{}.bif", i) + '\0';
			if (form == 0) {
				WriteAll(path, bif);
			} else if (form == 1) {
				const std::string packed = Zlib(bif);
				WriteAll(path, "BIF V1.0" + Number(name.size()) + name + Number(bif.size()) + Number(packed.size()) + packed);
			} else {
				WriteAll(path, Blocks(bif, 64));
			}
			table += Number(0) + Number(24 + count * 12 + paths.size()) + Number(name.size(), 2) + Number(1, 2);
			paths += name;
		}
		const int resources = in.pick(0, 12);
		std::string key = "KEY V1  " + Number(count) + Number(resources) + Number(24) + Number(24 + table.size() + paths.size());
		key += table + paths;
		for (int i = 0; i < resources; ++i) {
			std::string name = names[in.pick(0, 4)];
			name.resize(8);
			const SClass_ID type = types[in.pick(0, 4)];
			// one number more than there are archives
			const int archive = in.pick(0, count);
			const int index = in.pick(0, 7);
			key += name + Number(type, 2) + Number(archive << 20 | in.pick(0, 3) << 14 | index);
		}
		WriteAll(core->config.GamePath + "/chitin.key", key);

		const path_t override = game.Dir("override");
		std::string used;
		for (int left = in.pick(0, 3); left > 0; --left) {
			const int name = in.pick(0, 4);
			const int type = in.pick(0, 3);
			const std::string bytes = Bytes(in, in.pick(1, 20));
			const std::string id = fmt::format("{}{} ", name, type);
			if (used.find(id) != std::string::npos) continue;
			used += id;
			WriteAll(PathJoinExt<false>(override, names[name], TypeExt(types[type])), bytes);
		}
		const PluginID kind = in.pick(0, 1) ? PLUGIN_RESOURCE_CACHEDDIRECTORY : PLUGIN_RESOURCE_DIRECTORY;
		const bool keyFirst = in.pick(0, 1);
		ResourceManager manager;
		manager.AddSource("", "null", PLUGIN_RESOURCE_NULL);
		if (!keyFirst) manager.AddSource(override, "override", kind, RM_USE_EMPTY_SOURCE);
		if (!manager.AddSource(core->config.GamePath + "/chitin.key", "chitin.key", PLUGIN_RESOURCE_KEY)) exit(1);
		if (keyFirst) manager.AddSource(override, "override", kind, RM_USE_EMPTY_SOURCE);
		for (int i = 0; i < 20; ++i) {
			const std::string& name = names[in.pick(0, 4)];
			const SClass_ID type = types[in.pick(0, 4)];
			s.Line("{} {} {:x} {} {}", round, name, type, int(manager.Exists(name, type, true)), Load(manager, name, type, false));
		}
	}
}

// Unpacks a saved game: the areas with their positions, then the files in the cache.
static void Unpack(VectorFile& file, const char* title, const path_t& path)
{
	Section s(file, title, Section::ALL);
	std::unique_ptr<FileStream> stream(FileStream::OpenFile(path));
	if (!stream) {
		// blood.sav is written by the Blood code, which has to exist first
		s.Line("missing");
		fprintf(stderr, "%s is missing\n", path.c_str());
		return;
	}
	TempGame game;
	SaveGameAREExtractor extractor;
	s.Line("{}", MakePluginHolder<ArchiveImporter>(IE_SAV_CLASS_ID)->DecompressSaveGame(stream.get(), extractor));
	DirectoryIterator dir(core->config.CachePath);
	std::map<std::string, std::string> files;
	if (dir) {
		do {
			files[dir.GetName()] = SizeAndHash(ReadAll(dir.GetFullPath()));
		} while (++dir);
	}
	std::map<unsigned long, std::string> areas;
	for (const auto& area : extractor.areLocations) areas[area.second] = area.first.c_str();
	game.Cache("areas");
	for (const auto& area : areas) {
		ieDword size;
		ieDword packed;
		stream->Seek(area.first, GEM_STREAM_START);
		stream->ReadDword(size);
		stream->ReadDword(packed);
		std::unique_ptr<DataStream> content(CacheCompressedStream(stream.get(), area.second, packed, true));
		s.Line("{}@{} {}", area.second, area.first, SizeAndHash(Content(*content)));
	}
	for (const auto& entry : files) s.Line("{} {}", entry.first, entry.second);
}

// The inputs avoid the defects D18 to D24, which KnownResources shows.
static void Resources()
{
	VectorFile file("resources.txt");
	{
		Section s(file, "fixture game", Section::ALL);
		TempGame game;
		core->config.GamePath = RepoPath(archives);
		core->config.CD[0] = { RepoPath(archives + "cd1") };
		ResourceManager manager;
		if (!manager.AddSource(core->config.GamePath + "chitin.key", "chitin.key", PLUGIN_RESOURCE_KEY)) exit(1);
		for (const std::string name : { "plainA", "PlainT", "packeda", "packedt", "blocksa", "blockst", "losta", "nomember", "twice", "AI", "longname", "longnamex", "longnam" }) {
			for (SClass_ID type : { IE_2DA_CLASS_ID, IE_TIS_CLASS_ID, IE_BCS_CLASS_ID, IE_BMP_CLASS_ID }) {
				s.Line("{} {:x} {} {}", name, type, int(manager.Exists(name, type, true)), Load(manager, name, type));
			}
		}
		// C++ names it ai.bcs, see D20
		s.Line("AI bs {}", Load(manager, "AI", IE_BS_CLASS_ID, false));
		for (const char* name : { "packed.cbf", "blocks.bif" }) {
			s.Line("{} {}", name, SizeAndHash(ReadAll(core->config.CachePath + "/" + name)));
		}
	}
	{
		Section s(file, "demo", Section::ALL);
		TempGame game;
		ResourceManager key;
		ResourceManager directory;
		ResourceManager cached;
		if (!key.AddSource(RepoPath("demo/chitin.key"), "key", PLUGIN_RESOURCE_KEY)) exit(1);
		if (!directory.AddSource(RepoPath("demo/override"), "directory", PLUGIN_RESOURCE_DIRECTORY)) exit(1);
		if (!cached.AddSource(RepoPath("demo/override"), "cached", PLUGIN_RESOURCE_CACHEDDIRECTORY)) exit(1);
		const std::string bytes = ReadAll(RepoPath("demo/chitin.key"));
		for (size_t at = 24; at + 14 <= bytes.size(); at += 14) {
			std::string name = bytes.substr(at, 8).c_str();
			StringToLower(name);
			const SClass_ID type = uint8_t(bytes[at + 8]) | uint8_t(bytes[at + 9]) << 8;
			std::string line = fmt::format("{} {:x}", name, type);
			for (const ResourceManager* manager : { &key, &directory, &cached }) {
				line += fmt::format(" | {} {}", int(manager->Exists(name, type, true)), Load(*manager, name, type));
			}
			s.Line("{}", line);
		}
	}
	RandomGames(file);
	Unpack(file, "baldur.sav", RepoPath("gemrb/tests/resources/saves/0 - bg1/baldur.sav"));
	Unpack(file, "blood.sav", RepoPath(archives + "blood.sav"));
}

static void KnownResources()
{
	VectorFile file("known_differences_resources.txt");
	const path_t keyFile = RepoPath(archives + "chitin.key");
	{
		Section s(file, "damaged block (D18)", Section::ALL);
		TempGame game;
		// the first block ends behind the tiles
		std::string bytes = Blocks(ReadAll(RepoPath(archives + "data/plain.bif")), 206);
		bytes.back() ^= 1;
		WriteAll(core->config.GamePath + "/data/blocks.bif", bytes);
		ResourceManager manager;
		manager.AddSource(keyFile, "chitin.key", PLUGIN_RESOURCE_KEY);
		s.Line("{}", Load(manager, "blockst", IE_TIS_CLASS_ID));
		s.Line("cache {}", ReadAll(core->config.CachePath + "/blocks.bif").size());
		s.Line("{}", Load(manager, "blockst", IE_TIS_CLASS_ID));
	}
	{
		Section s(file, "replace a missing source (D19)", Section::ALL);
		TempGame game;
		const path_t dir = game.Dir("x");
		WriteAll(dir + "/a.2da", "a");
		ResourceManager manager;
		s.Line("{}", int(manager.AddSource(dir, "x", PLUGIN_RESOURCE_CACHEDDIRECTORY, RM_REPLACE_SAME_SOURCE)));
		s.Line("{}", int(manager.Exists("a", IE_2DA_CLASS_ID, true)));
	}
	{
		Section s(file, "a bs script in a KEY file (D20)", Section::ALL);
		TempGame game;
		core->config.GamePath = RepoPath(archives);
		ResourceManager manager;
		manager.AddSource(keyFile, "chitin.key", PLUGIN_RESOURCE_KEY);
		s.Line("{}", int(manager.Exists("ai", IE_BS_CLASS_ID, true)));
		s.Line("{}", Load(manager, "ai", IE_BS_CLASS_ID));
	}
	for (bool twice : { false, true }) {
		Section s(file, twice ? "merge twice (D23)" : "merge an empty directory (D22)", Section::ALL);
		TempGame game;
		core->config.GamePath = RepoPath(archives);
		ResourceManager manager;
		manager.AddSource(keyFile, "chitin.key", PLUGIN_RESOURCE_KEY);
		s.Line("{}", Load(manager, "plaina", IE_2DA_CLASS_ID));
		if (twice) {
			manager.AddPathToSource(RepoPath(archives + "lang"), "chitin.key");
			s.Line("{}", Load(manager, "plaina", IE_2DA_CLASS_ID));
			WriteAll(game.Dir("other") + "/Plain.bif", ReadAll(RepoPath(archives + "cd1/data/PLAIN.BIF")));
		}
		manager.AddPathToSource(game.Dir("other"), "chitin.key");
		s.Line("{}", TryLoad(manager, "plaina", IE_2DA_CLASS_ID));
	}
	{
		Section s(file, "a lua script in a directory (D24)", Section::ALL);
		TempGame game;
		const path_t dir = game.Dir("x");
		WriteAll(dir + "/a.lua", "with extension");
		WriteAll(dir + "/b", "without");
		ResourceManager manager;
		manager.AddSource(dir, "x", PLUGIN_RESOURCE_DIRECTORY);
		s.Line("{}", Load(manager, "a", IE_LUA_CLASS_ID));
		s.Line("{}", Load(manager, "b", IE_LUA_CLASS_ID));
	}
}

// Runs the function in a process of its own, because the rules keep static state and can crash.
template<typename FN>
static void InChild(FN fn)
{
	fflush(nullptr);
	const pid_t child = fork();
	if (child == 0) {
		fn();
		fflush(nullptr);
		_exit(0);
	}
	int status = 0;
	if (child < 0 || waitpid(child, &status, 0) != child || status != 0) {
		fprintf(stderr, "a child process failed: %d\n", status);
		_Exit(1);
	}
}

static const std::string gameNames[] = { "bg1", "bg2", "bg2ee", "bgee", "how", "iwd", "iwd2", "iwdee", "pst", "pstee", "shared" };

// The files with the extension below a directory, which is relative to the repository.
static std::vector<std::string> FilesIn(const std::string& dir, const std::string& extension)
{
	std::vector<std::string> files;
	DIR* d = opendir(RepoPath(dir).c_str());
	if (!d) exit(1);
	while (const dirent* entry = readdir(d)) {
		const std::string name = entry->d_name;
		if (name.size() < 4 || strcasecmp(name.c_str() + name.size() - 4, extension.c_str()) != 0) continue;
		files.push_back(dir + "/" + name);
	}
	closedir(d);
	std::sort(files.begin(), files.end());
	return files;
}

static std::vector<std::string> GameFiles(const std::string& extension)
{
	std::vector<std::string> files;
	for (const auto& game : gameNames) {
		for (const auto& file : FilesIn("gemrb/unhardcoded/" + game, extension)) files.push_back(file);
	}
	for (const char* dir : { "demo", "demo/override" }) {
		for (const auto& file : FilesIn(dir, extension)) files.push_back(file);
	}
	return files;
}

template<typename T>
static PluginHolder<T> Parse(SClass_ID type, const std::string& bytes)
{
	auto importer = MakePluginHolder<T>(type);
	if (!importer || !importer->Open(Memory(bytes))) exit(1);
	return importer;
}

// The size, the default and a hash of all names and fields.
static std::string Dump(const TableMgr& table)
{
	std::string all;
	for (TableMgr::index_t i = 0; i < table.GetColNamesCount(); ++i) all += table.GetColumnName(i) + "\n";
	for (TableMgr::index_t row = 0; row < table.GetRowCount(); ++row) {
		all += fmt::format("{} {}\n", table.GetRowName(row), table.GetColumnCount(row));
		for (TableMgr::index_t i = 0; i <= table.GetColumnCount(row); ++i) {
			all += fmt::format("{}|{}|{}\n", table.QueryField(row, i), table.QueryFieldSigned<int>(row, i), table.QueryFieldUnsigned<ieDword>(row, i));
		}
	}
	return fmt::format("{}x{} '{}' {}", table.GetRowCount(), table.GetColNamesCount(), table.QueryDefault(), SizeAndHash(all));
}

static std::string Dump(const SymbolMgr& symbols)
{
	std::string all;
	for (size_t i = 0; i < symbols.GetSize(); ++i) all += fmt::format("{} {}\n", symbols.GetValueIndex(i), symbols.GetStringIndex(i));
	return fmt::format("{} {} {}", symbols.GetSize(), symbols.GetHighestValue(), SizeAndHash(all));
}

static uint32_t Bits(float number)
{
	uint32_t bits;
	memcpy(&bits, &number, sizeof(bits));
	return bits;
}

static std::string Dump(const DataFileMgr& ini)
{
	std::string all;
	for (const auto& section : ini) {
		all += fmt::format("[{}] {}\n", section.GetName(), section.size());
		// the map of C++ has no order
		std::vector<std::string> lines;
		for (const auto& pair : section) {
			const StringView key = pair.first;
			lines.push_back(fmt::format("{}={}|{}|{:x}|{}\n", key, pair.second, section.GetAs<int>(key, 0), Bits(section.GetAs<float>(key, 0)), int(section.GetAs<bool>(key, false))));
		}
		std::sort(lines.begin(), lines.end());
		for (const auto& line : lines) all += line;
	}
	return fmt::format("{} {}", ini.GetTagsCount(), SizeAndHash(all));
}

static int Position(uint32_t index)
{
	return static_cast<int>(index);
}

static void RandomTables(VectorFile& file)
{
	{
		Section s(file, "random 2da");
		Inputs in { 125 };
		const std::vector<std::string> pieces = { "a", "B", "name", "\xC3\xA4", "12", "-3", "0x1F", "010", "*", " ", "  ", "\t", "\n", "\r\n", "\r", "#", "/", "\n#" };
		const std::string names[] = { "a", "b", "NAME", "\xC3\xA4", "12", "*", "" };
		for (int i = 0; i < 1000; ++i) {
			const int signature = in.pick(0, 3);
			std::string bytes = signature == 0 ? "" : (signature == 1 ? " 2DA V1.0" : "2DA V1.0");
			bytes += "\n" + Pick(in, { "a", "*", "-1", "0", " ", "b c" }, 0, 3);
			bytes += "\n " + Pick(in, { "a", "name", "B", " ", "  ", "\t" }, 0, 9);
			bytes += "\n" + Pick(in, pieces, 0, 60) + "\n";
			const auto table = Parse<TableMgr>(IE_2DA_CLASS_ID, bytes);
			std::string found;
			for (const auto& name : names) {
				const TableMgr::key_t key { name };
				found += fmt::format(" {},{},{}", Position(table->GetRowIndex(key)), Position(table->GetColumnIndex(key)), table->QueryField(key, TableMgr::key_t(names[0])));
				for (TableMgr::index_t column : { 0, 1 }) found += fmt::format(",{}", Position(table->FindTableValue(column, key, column)));
			}
			for (long number : { 12, -3, 31, 8, 0 }) found += fmt::format(" {}", Position(table->FindTableValue(0, number, 0)));
			s.Line("{}{}", Dump(*table), found);
		}
	}
	{
		Section s(file, "random ids");
		Inputs in { 126 };
		const std::vector<std::string> pieces = { "a", "B", "Ab c", "\xC3\x84", "1", "2", "-1", "0x10", "010", " ", " ", " ", "\t", "\n", "\n", "\r\n", "#", "I" };
		const std::string headers[] = { "IDS V1.0\n", "IDS\n", "12\n", "IDS V1.0 more\n", "\n", "" };
		for (int i = 0; i < 1000; ++i) {
			const std::string header = headers[in.pick(0, 5)];
			// the first 9 bytes are read on their own, which could cut a character
			const std::string bytes = header + "1 a      \n" + Pick(in, pieces, 0, 60) + "\n";
			const auto symbols = Parse<SymbolMgr>(IE_IDS_CLASS_ID, bytes);
			std::string found;
			for (const std::string name : { "a", "AB", "ab c", "\xC3\x84", "" }) {
				found += fmt::format(" {},{}", symbols->GetValue(StringView(name)), symbols->FindString(StringView(name)));
			}
			for (int number : { 1, 2, -1, 16, 8, 0 }) found += fmt::format(" {},{}", symbols->GetValue(number), symbols->FindValue(number));
			s.Line("{}{}", Dump(*symbols), found);
		}
	}
	{
		Section s(file, "random ini");
		Inputs in { 127 };
		const std::vector<std::string> pieces = { "[", "]", "[a]", "[B]\n", "=", "=", " = ", " ", "key", "Key", "\xC3\xA4", "1", "2.5", "-", "e", "true", "FALSE", "\n", "\n", "\t", ";", "\n;" };
		for (int i = 0; i < 1000; ++i) {
			const std::string bytes = "[a]\n" + Pick(in, pieces, 0, 60) + "\n";
			const auto ini = Parse<DataFileMgr>(IE_INI_CLASS_ID, bytes);
			std::string found;
			for (const StringView section : { StringView("A"), StringView("b"), StringView("none") }) {
				for (const StringView key : { StringView("KEY"), StringView(""), StringView("1") }) {
					found += fmt::format(" {},{},{:x},{}", ini->GetKeyAsString(section, key, StringView("no")), ini->GetKeyAsInt(section, key, 7),
							     Bits(ini->GetKeyAsFloat(section, key, 1.5F)), int(ini->GetKeyAsBool(section, key, true)));
				}
			}
			s.Line("{}{}", Dump(*ini), found);
		}
	}
	{
		Section s(file, "text behind an ids header", Section::ALL);
		for (const char* bytes : { "IDS V1.0 more text\n1 a\n", "IDS V1.0 5 five\n1 a\n", "IDS V1.0 \n1 a\n" }) {
			const auto symbols = Parse<SymbolMgr>(IE_IDS_CLASS_ID, bytes);
			s.Line("{} '{}'", Dump(*symbols), symbols->GetStringIndex(0));
		}
	}
	Section s(file, "numbers", Section::ALL);
	for (const char* text : { "0", "-0", "+5", "--5", "-", "+", "12abc", "abc", "0x", "0x1F", "0X1f", "-0x10", "0xg", "010", "-010", "08", "\v12", "\f-7",
				  "2147483647", "2147483648", "-2147483648", "-2147483649", "4294967295", "4294967296", "4294967297", "-1", "-5",
				  "-99999999999999999999", "9223372036854775807", "9223372036854775808", "-9223372036854775808", "-9223372036854775809",
				  "18446744073709551615", "18446744073709551616", "99999999999999999999", "0xffffffffffffffffffff", "0xFFFFFFFF", "0x80000000",
				  "1.5", ".5", "-.5", "5.", ".", "1e2", "1e", "1e+", "1E-3", "1e400", "-1e400", "1e-400", "3.4028236e38", "16777217", "0.1", "1,5", "\xC3\xA4"
																				    "1" }) {
		const auto table = Parse<TableMgr>(IE_2DA_CLASS_ID, fmt::format("2DA V1.0\n*\n X\nr {}\n", text));
		const auto ini = Parse<DataFileMgr>(IE_INI_CLASS_ID, fmt::format("[s]\nk={}\n", text));
		const bool hexadecimal = strpbrk(text, "xX") != nullptr;
		s.Line("{} {} {} {} {} {:x} {}", Hex(text), table->QueryFieldSigned<int>(0, 0), table->QueryFieldUnsigned<ieDword>(0, 0),
		       Position(table->FindTableValue(TableMgr::index_t(0), strtol(text, nullptr, 0), 0)), ini->GetKeyAsInt("s", "k", 7),
		       // see D36
		       hexadecimal ? 0 : Bits(ini->GetKeyAsFloat("s", "k", 7)), int(ini->GetKeyAsBool("s", "k", false)));
	}
}

struct TlkString {
	int kind;
	std::string sound;
	std::string text;
	// moves the position of the text away
	uint32_t shift = 0;
};

static std::string MakeTlk(const std::vector<TlkString>& strings, int language = 0)
{
	std::string table = "TLK V1  " + Number(language, 2) + Number(strings.size()) + Number(18 + strings.size() * 26);
	std::string texts;
	for (const auto& string : strings) {
		std::string sound = string.sound;
		sound.resize(8);
		table += Number(string.kind, 2) + sound + Number(0) + Number(0) + Number(texts.size() + string.shift) + Number(string.text.size());
		texts += string.text;
	}
	return table + texts;
}

static PluginHolder<StringMgr> OpenTlk(const std::string& bytes)
{
	auto tlk = MakePluginHolder<StringMgr>(IE_TLK_CLASS_ID);
	if (!tlk || !tlk->Open(Memory(bytes).release())) exit(1);
	return tlk;
}

static STRING_FLAGS Flags(std::initializer_list<STRING_FLAGS> flags)
{
	uint32_t all = 0;
	for (STRING_FLAGS flag : flags) all |= uint32_t(flag);
	return STRING_FLAGS(all);
}

// The text, the sound, and whether it is played.
static std::string TextLine(StringMgr& tlk, ieStrRef strref, STRING_FLAGS flags)
{
	const std::string text = Utf8(tlk.GetString(strref, flags));
	const std::string sound = tlk.GetStringBlock(strref, flags).Sound.c_str();
	core->strrefHandle = MakeHolder<PlaybackHandle>();
	tlk.GetString(strref, Flags({ flags, STRING_FLAGS::SOUND, STRING_FLAGS::SPEECH }));
	// it is reset when speech starts
	const bool plays = !core->strrefHandle;
	core->strrefHandle.reset();
	return fmt::format("{} {} {}", text.size() > 200 ? SizeAndHash(text) : Hex(text), sound.empty() ? "-" : sound, int(plays));
}

static std::string Letters(Inputs& in, int count)
{
	std::string text;
	for (int i = 0; i < count; ++i) text += char('a' + in.pick(0, 25));
	return text;
}

static String Wide(const std::string& ascii)
{
	return String(ascii.begin(), ascii.end());
}

static std::string AuxFile(const char* name)
{
	fflush(nullptr);
	return SizeAndHash(ReadAll(core->config.CachePath + "/" + name));
}

static void Texts(VectorFile& file)
{
	for (const char* path : { "demo/dialog.tlk", "gemrb/tests/minimal/dialog.tlk" }) {
		Section s(file, path, Section::ALL);
		const std::string bytes = ReadAll(RepoPath(path));
		const auto tlk = OpenTlk(bytes);
		const uint32_t count = uint8_t(bytes[10]) | uint8_t(bytes[11]) << 8;
		s.Line("{} {}", int(tlk->HasAltTLK()), count);
		for (uint32_t i = 0; i < count; ++i) s.Line("{} {}", i, TextLine(*tlk, ieStrRef(i), STRING_FLAGS::ALLOW_ZERO));
	}
	{
		Section s(file, "tags", Section::ALL);
		core->GetTokenDictionary()["FOO"] = u"bar";
		core->GetTokenDictionary()["ANGLE"] = u"<FOO>";
		core->GetTokenDictionary()["ABCDEFGHIJKLMNOPQRSTUVWXYZABCDEF"] = u"32";
		const std::vector<std::string> texts = {
			"plain", "<FOO>", "a<foo>b", "<F O O>", "<NONE>x", "<>x", "< >x", "<ANGLE>", "a>b", "<<FOO>>", "<FOO<FOO>",
			"<ABCDEFGHIJKLMNOPQRSTUVWXYZABCDEF>.", "<ABCDEFGHIJKLMNOPQRSTUVWXYZABCDEFG>.", "<ABCDEFGHIJKLMNOPQRSTUVWXYZABCDEFGHIJ>.",
			"<ABCDEFGHIJKLMNOP QRSTUVWXYZABCDEF>.",
			"[SOUND01]text", "a[b]c", "[]x", "a[b", "[", "a]b", "[<FOO>]x", "<FOO[>]x",
			"%d", "a %d%d b", "%s", "%", "100%", "%%d", "%<FOO>", "<%d>x", "<FOO>\xC3\xA4<FOO>\n", std::string("a\0b", 3), ""
		};
		std::vector<TlkString> strings;
		// the first two are not used, because 0 has no text and 1 decides about line feeds
		for (const char* unused : { "x", "x" }) strings.push_back({ 1, "", unused });
		for (const auto& text : texts) strings.push_back({ 1, "", text });
		const auto tlk = OpenTlk(MakeTlk(strings));
		for (size_t i = 0; i < texts.size(); ++i) {
			s.Line("{} {}", Hex(texts[i]), Hex(Utf8(tlk->GetString(ieStrRef(i + 2), STRING_FLAGS::RESOLVE_TAGS))));
		}
	}
	{
		Section s(file, "sounds without a text", Section::ALL);
		const auto tlk = OpenTlk(MakeTlk({ { 1, "", "zero" }, { 1, "", "one" }, { 2, "SND2", "x", 0x7F7F7F7F }, { 6, "SND6", "x", 0x7F7F7F7F }, { 2, "SND0", "" }, { 3, "SND1", "", 0x7F7F7F7F } }));
		for (uint32_t strref : { 2, 3, 4, 5 }) {
			for (STRING_FLAGS flags : { STRING_FLAGS::NONE, STRING_FLAGS::STRREFON }) s.Line("{} {}", strref, TextLine(*tlk, ieStrRef(strref), flags));
		}
	}
	{
		Section s(file, "a biography whose number the tlk file has", Section::ALL);
		TempGame game;
		std::vector<TlkString> strings(62017, { 1, "", "x" });
		strings.back() = { 3, "SND3", "tlk" };
		const auto tlk = OpenTlk(MakeTlk(strings));
		tlk->OpenAux();
		tlk->UpdateString(ieStrRef::BIO_START, u"bio");
		s.Line("{}", TextLine(*tlk, ieStrRef::BIO_START, STRING_FLAGS::NONE));
	}
	const char* samples[][2] = { { "UTF-8", "\xC3\xA4\xE4\xBD\xA0" }, { "CP1252", "\xE4\x80" }, { "GBK", "\xC4\xE3\xBA\xC3" }, { "SJIS", "\x93\xFA\x96\x7B" } };
	for (const auto& sample : samples) {
		core->TLKEncoding.encoding = sample[0];
		for (bool lineFeed : { false, true }) {
			Section s(file, fmt::format("text {}{}", sample[0], lineFeed ? " with line feeds" : ""), Section::ALL);
			TempGame game;
			const std::string end = lineFeed ? "\n" : "";
			std::vector<TlkString> strings = {
				{ 3, "ZERO", "zero" }, { 1, "", "one" }, { 5, "", "tag <FOO>" }, { 3, "Snd1", "with <FOO> sound" }, { 2, "SND2", "x" }, { 3, "SND3", "" }, { 3, "", "no name" }, { 0, "SND4", "y" }, { 1, "", sample[1] }, { 1, "", "\xFF\xFF" }, { 7, "LONGNAME", "%d<FOO>" }
			};
			for (auto& string : strings) {
				if (!string.text.empty()) string.text += end;
			}
			strings.push_back({ 1, "", "two\n\n" });
			const auto tlk = OpenTlk(MakeTlk(strings, 1));
			tlk->OpenAux();
			s.Line("{}", int(tlk->HasAltTLK()));
			s.Line("{}", ieDword(tlk->UpdateString(ieStrRef::BIO_START, u"bio <FOO>" + Wide(end))));
			s.Line("{}", ieDword(tlk->UpdateString(ieStrRef::INVALID, StringFromTLK(StringView(sample[1])))));
			std::vector<uint32_t> strrefs;
			for (size_t i = 0; i < strings.size(); ++i) strrefs.push_back(i);
			for (uint32_t strref : { 62016U, 62017U, 450000U, 450001U, 0xFFFFFFFFU }) strrefs.push_back(strref);
			const STRING_FLAGS options[] = {
				STRING_FLAGS::NONE, STRING_FLAGS::RESOLVE_TAGS, STRING_FLAGS::ALLOW_ZERO, STRING_FLAGS::STRREFON,
				Flags({ STRING_FLAGS::RESOLVE_TAGS, STRING_FLAGS::ALLOW_ZERO, STRING_FLAGS::STRREFON })
			};
			for (uint32_t strref : strrefs) {
				for (int i = 0; i < 5; ++i) s.Line("{} {} {}", strref, i, TextLine(*tlk, ieStrRef(strref), options[i]));
			}
		}
	}
}

// Strings only become shorter if that leaves nothing of the old one behind, see D29.
static void CustomStrings(VectorFile& file)
{
	Section s(file, "custom strings", Section::ALL);
	TempGame game;
	const auto tlk = OpenTlk(MakeTlk({ { 1, "", "zero" }, { 1, "", "one" } }));
	tlk->OpenAux();
	s.Line("{} | {}", AuxFile("default.toh"), AuxFile("default.tot"));
	Inputs in { 129 };
	std::vector<std::pair<uint32_t, int>> known;
	for (int i = 0; i < 150; ++i) {
		const int choice = in.pick(0, 9);
		uint32_t strref = 0;
		size_t at = known.size();
		if (choice < 2) {
			strref = 62016 + in.pick(0, 5);
			for (size_t j = 0; j < known.size(); ++j) {
				if (known[j].first == strref) at = j;
			}
		} else if (choice < 8 && !known.empty()) {
			at = in.pick(0, int(known.size()) - 1);
			strref = known[at].first;
		}
		const int old = at < known.size() ? known[at].second : 0;
		int size = old + in.pick(1, 900);
		if (old > 512 && in.pick(0, 1) == 1) size = 512 * in.pick(1, (old - 1) / 512);
		const std::string text = Letters(in, size);
		const uint32_t result = ieDword(tlk->UpdateString(ieStrRef(strref), Wide(text)));
		if (at < known.size()) {
			known[at].second = size;
		} else {
			known.emplace_back(result, size);
		}
		const std::string got = Utf8(tlk->GetString(ieStrRef(result)));
		s.Line("{} {} {} | {} | {}", result, size, size % 512 ? SizeAndHash(got) : "D30", AuxFile("default.toh"), AuxFile("default.tot"));
		if (i % 7 == 3) s.Line("next {}", ieDword(tlk->GetNextStrRef()));
		if (i % 10 == 9) tlk->OpenAux();
	}
	for (const auto& string : known) {
		if (string.second % 512) s.Line("{} {}", string.first, SizeAndHash(Utf8(tlk->GetString(ieStrRef(string.first)))));
	}
}

// Made with the tables of the demo.
static Actor* actor = nullptr;

// Leaves only the tables of a game, its shared ones, the names of the stats and the fixtures.
static void UseGame(const std::string& name)
{
	(void) gamedata.release();
	gamedata = std::make_unique<GameData>();
	if (name.empty()) return;
	const std::vector<std::string> dirs = { "gemrb/unhardcoded/" + name, "gemrb/unhardcoded/shared", "gemrb/override/shared", "gemrb/tests/resources/tables" };
	for (const auto& dir : dirs) {
		if (!gamedata->AddSource(RepoPath(dir), dir, PLUGIN_RESOURCE_CACHEDDIRECTORY)) exit(1);
	}
	core->ClearFeature(GFFlags::RULES_3ED);
	core->ClearFeature(GFFlags::HAS_EE_EFFECTS);
	if (name == "iwd2") core->SetFeature(GFFlags::RULES_3ED);
	if (name.substr(name.size() - 2) == "ee") core->SetFeature(GFFlags::HAS_EE_EFFECTS);
}

static Map* SpawnMap()
{
	return core->GetGame()->GetMap(ResRef("ar0100"), false);
}

static std::vector<std::string> RowNames(const char* table)
{
	std::vector<std::string> names;
	const AutoTable tab = gamedata->LoadTable(ResRef(table), true);
	for (TableMgr::index_t i = 0; tab && i < tab->GetRowCount(); ++i) names.push_back(tab->GetRowName(i));
	names.emplace_back("NONE");
	return names;
}

static std::string Name(const ResRef& name)
{
	return name.IsEmpty() ? "-" : name.c_str();
}

static void Rules(VectorFile& file, const std::string& game)
{
	std::unique_ptr<Section> section;
	std::string open;
	// one section for each rule
	auto rule = [&](const std::string& name) -> Section& {
		if (name != open) {
			section.reset();
			section = std::make_unique<Section>(file, game + " " + name, 8);
			open = name;
		}
		return *section;
	};
	TempGame temp;
	Map* map = SpawnMap();
	UseGame(game);
	GameData& data = *gamedata;
	const std::vector<std::string> races { "HUMAN", "elf", "HALFLING", "NONE" };

	data.ReadItemSounds();
	const int types = int(data.ItemSounds.size());
	for (int type = 0; type < types; ++type) rule("swings").Line("{} {}", type, data.GetSwingCount(type));
	for (int type = 0; type < types; ++type) {
		for (const char* animation : { "", "1A", "2A", "3A", "4A", "XX" }) {
			for (int column = 0; column < 10; ++column) {
				const int target = animation[0] && animation[1] == 'A' ? types - 4 + animation[0] - '1' : type;
				ResRef sound;
				// C++ would read outside of the table, see D34
				const bool outside = column >= int(data.ItemSounds[target].size());
				if (!outside) data.GetItemSound(sound, type, AnimRef(animation), column);
				rule("sound").Line("{} {} {} {}", type, animation, column, Name(sound));
			}
		}
	}
	for (int proficiency : { 0, 89, 90, 91, 100, 115 }) {
		for (const auto& race : races) rule("thac0").Line("{} {} {}", proficiency, race, data.GetRacialTHAC0Bonus(proficiency, race));
	}
	for (const auto& race : races) rule("infravision").Line("{} {}", race, int(data.HasInfravision(race)));
	const ieDword realClass = actor->Modified[IE_CLASS];
	for (int cls = 1; cls < 40; ++cls) {
		actor->Modified[IE_CLASS] = cls;
		for (int which = 0; which < 4; ++which) rule("die").Line("{} {} {}", actor->GetActiveClass(), which, data.GetSpellAbilityDie(actor, which));
	}
	actor->Modified[IE_CLASS] = realClass;
	for (int level : { 0, 1, 3, 4, 30 }) {
		for (int cls = 0; cls < 6; ++cls) rule("trap save").Line("{} {} {}", level, cls, data.GetTrapSaveBonus(level, cls));
	}
	// the demo has no classes, so the class gets the names in turn
	std::string& className = const_cast<std::string&>(actor->GetClassName(actor->GetActiveClass()));
	actor->SetBase(IE_KIT, 0x4000);
	for (const char* name : { "THIEF", "thief", "BLADE", "MONK", "FIGHTER", "" }) {
		className = name;
		rule("trap limit").Line("'{}' {}", name, data.GetTrapLimit(actor));
	}
	rule("trap limit").Line("no actor {}", data.GetTrapLimit(map));
	for (int sex = 0; sex < 12; ++sex) rule("summons").Line("{} {}", sex, data.GetSummoningLimit(sex));
	data.PreloadColors();
	for (const auto& name : RowNames("colors")) rule("color").Line("{} {:x}", name, data.GetColor(TableMgr::key_t(name)).Packed());
	rule("color").Line("white {:x}", data.GetColor("white").Packed());
	for (int row = 0; row < 6; ++row) {
		for (int column = 0; column < 10; ++column) rule("attacks").Line("{} {} {}", row, column, data.GetWeaponStyleAPRBonus(row, column));
	}
	for (int style = 0; style < 5; ++style) {
		for (int stars = 0; stars < 5; ++stars) {
			for (int bonus = 0; bonus < 8; ++bonus) rule("style").Line("{} {} {} {}", style, stars, bonus, data.GetWeaponStyleBonus(WS(style), stars, WSB(bonus)));
		}
	}
	for (int bonus = 0; bonus < 4; ++bonus) {
		for (int stars = 0; stars < 6; ++stars) rule("special").Line("{} {} {}", bonus, stars, data.GetWSpecialBonus(bonus, stars));
	}
	for (const char* table : { "splspec", "WILDMAG", "itemanim", "itemuse", "missing" }) {
		std::vector<ResRef> names;
		const bool found = data.ReadResRefTable(ResRef(table), names);
		std::string all;
		for (const auto& name : names) all += " " + Name(name);
		rule("resrefs").Line("{} {}{}", table, int(found), all);
	}
	data.GetSpellProt(0);
	for (const auto& entry : data.spellProt) rule("protection").Line("{} {} {}", entry.stat, entry.value, int(entry.relation));
	for (const auto& use : data.GetItemUse()) rule("use").Line("{} {} {} {} {}", Name(use.table), use.stat, use.mcol, use.vcol, use.which);
	for (const char* stat : { "KIT", "kit", "0x10", "12abc", "-1", "NOPE" }) rule("stat").Line("{} {}", stat, core->TranslateStat(stat));
	const auto reputation = core->GetGame()->Reputation;
	for (int value : { 0, 5, 10, 19, 20, 105, 200, 210, 300 }) {
		core->GetGame()->Reputation = value;
		for (int column = 0; column < 9; ++column) rule("reputation").Line("{} {} {}", value, column, data.GetReputationMod(column));
	}
	core->GetGame()->Reputation = reputation;
	for (const char* area : { "AR0101", "ar0109", "AR0202", "AR0300", "AR9999" }) rule("area").Line("{} {}", area, data.GetAreaAlias(ResRef(area)));
	for (const auto& name : RowNames("splspec")) rule("spell").Line("{} {}", name, data.GetSpecialSpell(name));
	for (const auto& spell : data.GetSpecialSpells()) rule("special spell").Line("{} {} {} {}", Name(spell.resref), spell.flags, spell.amount, spell.bonus_limit);
	for (size_t i = 0; i + 1 < RowNames("wildmag").size(); ++i) {
		const SurgeSpell& surge = data.GetSurgeSpell(i);
		rule("surge").Line("{} {} {}", i, Name(surge.spell), ieDword(surge.message));
	}
	for (const char* name : { "MONK", "monk", "FIGHTER", "" }) {
		className = name;
		for (int bonus = 0; bonus < 4; ++bonus) {
			for (int level : { 0, 1, 2, 3, 7, 21, 22, 23, 39, 40, 50 }) rule("monk").Line("'{}' {} {} {}", name, bonus, level, data.GetMonkBonus(bonus, level, actor));
		}
	}
	for (int ability = 0; ability <= core->GetMaximumAbility(); ++ability) {
		std::string all;
		for (int bonus : data.GetBonusSpells(ability)) all += fmt::format(" {}", bonus);
		rule("bonus spells").Line("{} of {}{}", ability, core->GetMaximumAbility(), all);
	}
	for (const char* item : { "SW1H01", "sw1h02", "BLUN01", "RING01", "NONE" }) rule("item animation").Line("{} {}", item, data.GetItemAnimation(ResRef(item)));
	for (const auto& name : RowNames("miscrule")) rule("misc").Line("{} {}", name, data.GetMiscRule(TableMgr::key_t(name)));
	for (const auto& name : RowNames("vcdetail")) rule("vb").Line("{} {}", name, data.GetVBData(TableMgr::key_t(name)));
	for (int mod = 0; mod < 5; ++mod) {
		for (int difficulty = 0; difficulty < 7; ++difficulty) rule("difficulty").Line("{} {} {}", mod, difficulty, data.GetDifficultyMod(mod, Difficulty(difficulty)));
	}
	for (int type = 0; type < 4; ++type) {
		for (int level : { 0, 1, 2, 5, 6, 40 }) rule("xp").Line("{} {} {}", type, level, data.GetXPBonus(type, level));
	}
}

// In an engine without a game: the creatures of the demo call GetFist, which then remembers that the demo has no table.
static void Fists(VectorFile& file)
{
	setlocale(LC_ALL, "C.utf8");
	const char* argv[] = { "tester", "-c", "../../tester.cfg" };
	const Interface engine(LoadFromArgs(3, const_cast<char**>(argv)));
	for (const auto& game : gameNames) {
		if (game == "shared") continue;
		InChild([&] {
			UseGame(game);
			Section s(file, game + " fist", 8);
			for (int cls = 1; cls < 22; ++cls) {
				for (int level : { 0, 1, 2, 3, 10, 11, 20, 30, 50 }) s.Line("{} {} {}", cls, level, Name(gamedata->GetFist(cls, level)));
			}
		});
	}
	fflush(nullptr);
	// the engine cannot shut down in order
	_exit(0);
}

// Twice, because C++ remembers that a table is missing.
static void NoRules(VectorFile& file)
{
	Section s(file, "rules without tables", Section::ALL);
	UseGame("");
	core->SetFeature(GFFlags::RULES_3ED);
	core->ClearFeature(GFFlags::HAS_EE_EFFECTS);
	GameData& data = *gamedata;
	for (int i = 0; i < 2; ++i) {
		ResRef sound;
		std::vector<ResRef> names;
		s.Line("sound {}", int(data.GetItemSound(sound, 0, AnimRef(), 0)));
		s.Line("thac0 {}", data.GetRacialTHAC0Bonus(89, "ELF"));
		s.Line("infravision {}", int(data.HasInfravision("ELF")));
		s.Line("die {}", data.GetSpellAbilityDie(actor, 0));
		s.Line("trap save {}", data.GetTrapSaveBonus(3, 1));
		s.Line("trap limit {}", data.GetTrapLimit(actor));
		s.Line("summons {}", data.GetSummoningLimit(SEX_SUMMON));
		s.Line("attacks {}", data.GetWeaponStyleAPRBonus(1, 1));
		s.Line("style {}", data.GetWeaponStyleBonus(WS::TwoHanded, 1, WSB::DamageRight));
		s.Line("special {}", data.GetWSpecialBonus(0, 1));
		s.Line("resrefs {}", int(data.ReadResRefTable("itemanim", names)));
		data.GetSpellProt(0);
		s.Line("protections {}", data.spellProt.size());
		s.Line("uses {}", data.GetItemUse().size());
		s.Line("reputation {}", data.GetReputationMod(1));
		s.Line("area {}", data.GetAreaAlias("AR0101"));
		s.Line("fist {}", Name(data.GetFist(20, 1)));
		s.Line("monk {}", data.GetMonkBonus(1, 1, actor));
		std::string all;
		for (int bonus : data.GetBonusSpells(18)) all += fmt::format(" {}", bonus);
		s.Line("bonus spells{}", all);
		s.Line("item animation {}", data.GetItemAnimation("SW1H01"));
		s.Line("difficulty {}", data.GetDifficultyMod(0, Difficulty(1)));
		s.Line("xp {}", data.GetXPBonus(0, 1));
	}
}

static void EngineMessages(VectorFile& file, const std::string& game, const std::string& table = "strings")
{
	Section s(file, "messages " + (table == "strings" ? game : table), 40);
	UseGame(game);
	if (!DisplayMessage::SRefs.LoadTable(table)) exit(1);
	for (int i = 0; i < int(HCStrings::count); ++i) {
		std::string all = fmt::format("{} {}", i, ieDword(DisplayMessage::GetStringReference(HCStrings(i))));
		for (int specific = 0; specific < 12; ++specific) {
			actor->SetBase(IE_SPECIFIC, specific);
			all += fmt::format(" {}", ieDword(DisplayMessage::GetStringReference(HCStrings(i), actor)));
		}
		s.Line("{}", all);
	}
}

static std::string SpawnVariable(const ResRef& context, const ieVariable& name)
{
	// C++ keeps up to 8 characters of the context, see D39
	return name.IsEmpty() ? "-" : fmt::format("{:.6}:{}", context, name);
}

template<typename T>
static std::string Dots(const T& numbers)
{
	std::string all;
	for (int number : numbers) all += fmt::format("{}.", number);
	return all;
}

// The points as SelectSpawnPoint chooses them, with -2 for no orientation.
static std::string SpawnPoints(const IniSpawn& spawn, const CritterEntry& critter)
{
	std::string all;
	const auto points = Explode<std::string, std::string>(critter.SpawnPointsDef);
	for (size_t i = 0; i < points.size(); ++i) {
		CritterEntry copy = critter;
		copy.SpawnMode = 'i';
		copy.Flags = 0;
		copy.Orientation2 = -2;
		copy.PointSelectVar = "IDX";
		copy.PointSelectContext = "GLOBAL";
		copy.SaveSelectedPoint = ieVariable();
		copy.SaveSelectedFacing = ieVariable();
		SetVariable(spawn.map, "IDX", i, "GLOBAL");
		spawn.SelectSpawnPoint(copy);
		all += fmt::format("{}:{};", Str(copy.SpawnPoint), copy.Orientation);
	}
	return all;
}

static void SpawnLines(Section& s, const IniSpawn& spawn, const char* title, const SpawnEntry& entry)
{
	s.Line("{} '{}' {} {}", title, entry.name, entry.interval, entry.critters.size());
	for (const auto& c : entry.critters) {
		std::string files;
		for (const auto& name : c.CreFile) files += Name(name) + ",";
		s.Line(" cre {} spec {} set {} name {} dialog {}", files, Dots(c.Spec), Dots(c.SetSpec), c.ScriptName.IsEmpty() ? "-" : c.ScriptName.c_str(), Name(c.Dialog));
		s.Line(" scripts {} {} {} {} {} {} {}", Name(c.OverrideScript), Name(c.ClassScript), Name(c.RaceScript), Name(c.GeneralScript), Name(c.DefaultScript),
		       Name(c.AreaScript), Name(c.SpecificScript));
		s.Line(" var {} {} {} {} qty {} {} time {} flags {} counters {}", SpawnVariable(c.SpecContext, c.SpecVar), int(c.SpecVarOperator), c.SpecVarValue, c.SpecVarInc,
		       c.TotalQuantity, c.SpawnCount, c.TimeOfDay, c.Flags, Dots(c.DeathCounters));
		s.Line(" mode {} facing {} index {} save {} {} points {}", int(c.SpawnMode), c.Orientation2,
		       SpawnVariable(c.PointSelectContext, c.PointSelectVar), SpawnVariable(c.SaveSelectedPointContext, c.SaveSelectedPoint),
		       SpawnVariable(c.SaveSelectedFacingContext, c.SaveSelectedFacing), SpawnPoints(spawn, c));
	}
}

static std::string Sorted(const std::vector<VariableSpec>& variables)
{
	std::vector<std::string> all;
	for (const auto& variable : variables) all.push_back(fmt::format(" {}={}", variable.Name, variable.Value));
	std::sort(all.begin(), all.end());
	std::string text;
	for (const auto& one : all) text += one;
	return text;
}

static void SpawnFileLines(Section& s, const std::string& area, int detail)
{
	core->GetDictionary().Set("Detail Level", detail);
	const IniSpawn spawn(SpawnMap(), area);
	s.Line("nameless {} {} {} party {} {}", spawn.NamelessSpawnArea, Str(spawn.NamelessSpawnPoint), spawn.NamelessState, Name(spawn.PartySpawnArea), Str(spawn.PartySpawnPoint));
	s.Line("vars{} locals{}", Sorted(spawn.NamelessVar), Sorted(spawn.Locals));
	SpawnLines(s, spawn, "enter", spawn.enterspawn);
	SpawnLines(s, spawn, "exit", spawn.exitspawn);
	for (const auto& event : spawn.eventspawns) SpawnLines(s, spawn, "event", event);
}

// A file with a random part of the keys in spawn_keys.txt. Each of its lines has a kind of section, a key and values.
static std::string RandomSpawnFile(Inputs& in, const std::vector<std::string>& keys)
{
	static const char* sections[][2] = {
		{ "nameless", "nameless" }, { "namelessvar", "namelessvar" }, { "locals", "locals" }, { "spawn_main", "spawn_main" }, { "entry", "e1" }, { "entry", "e2" }, { "entry", "e3" }, { "critter", "c1" }, { "critter", "c2" }, { "critter", "c3" }, { "critter", "c4" }
	};
	std::string text;
	for (const auto& section : sections) {
		if (in.pick(0, 9) == 0) continue;
		text += fmt::format("[{}]\n", section[1]);
		const std::string kind = std::string(section[0]) + " ";
		for (const auto& line : keys) {
			if (line.compare(0, kind.size(), kind) != 0) continue;
			if (in.pick(0, 2) == 0) continue;
			const size_t equals = line.find('=');
			std::vector<std::string> values(1);
			for (char c : line.substr(equals + 1)) {
				if (c == '|') {
					values.emplace_back();
				} else {
					values.back() += c;
				}
			}
			text += line.substr(kind.size(), equals + 1 - kind.size()) + values[in.pick(0, int(values.size()) - 1)] + "\n";
		}
	}
	return text;
}

static void PrepareSpawns(const path_t& dir)
{
	// nothing spawns, because the entries wait for their interval, and the party stays, because it has one member
	core->GetGame()->GameTime = 1;
	Map* map = SpawnMap();
	SetVariable(map, "P1", 20 << 16 | 10, "GLOBAL");
	SetVariable(map, "P2", 0xFFFF0001, "GLOBAL");
	SetVariable(map, "F1", 7, "GLOBAL");
	if (!gamedata->AddSource(dir, "spawns", PLUGIN_RESOURCE_DIRECTORY)) exit(1);
}

static void Spawns(VectorFile& file)
{
	// the area needs a cache
	TempGame game;
	PrepareSpawns(RepoPath("gemrb/tests/resources/tables"));
	for (int detail : { 0, 1, 2 }) {
		Section s(file, fmt::format("spawn.ini {}", detail), Section::ALL);
		SpawnFileLines(s, "spawn", detail);
	}
	{
		Section s(file, "no spawn file", Section::ALL);
		SpawnFileLines(s, "nospawn", 0);
	}
	std::vector<std::string> keys(1);
	for (char c : ReadAll(RepoPath("gemrb/tests/resources/tables/spawn_keys.txt"))) {
		if (c == '\n') {
			keys.emplace_back();
		} else {
			keys.back() += c;
		}
	}
	const path_t dir = game.Dir("spawns");
	WriteAll(dir + "/rspawn.ini", "");
	if (!gamedata->AddSource(dir, "random spawns", PLUGIN_RESOURCE_DIRECTORY)) exit(1);
	{
		Section s(file, "white space in names of variables", Section::ALL);
		WriteAll(dir + "/rspawn.ini", "[namelessvar]\nn\va\fm\te 1=1\n[locals]\na\vb=2\nc\fd=3\ne\tf=4\ng h=5\n");
		SpawnFileLines(s, "rspawn", 0);
	}
	Section s(file, "random spawns", 60);
	Inputs in { 142 };
	for (int i = 0; i < 300; ++i) {
		WriteAll(dir + "/rspawn.ini", RandomSpawnFile(in, keys));
		SpawnFileLines(s, "rspawn", in.pick(0, 2));
	}
}

static void Tables(VectorFile& file)
{
	// KnownWideText changed them
	core->TLKEncoding.widechar = false;
	core->TLKEncoding.encoding = "UTF-8";
	actor = gamedata->GetCreature(ResRef("protagon"));
	if (!actor) exit(1);
	{
		Section s(file, "2da files", Section::ALL);
		for (const auto& name : GameFiles(".2da")) s.Line("{} {}", name, Dump(*Parse<TableMgr>(IE_2DA_CLASS_ID, ReadAll(RepoPath(name)))));
	}
	{
		Section s(file, "ids files", Section::ALL);
		for (const auto& name : GameFiles(".ids")) s.Line("{} {}", name, Dump(*Parse<SymbolMgr>(IE_IDS_CLASS_ID, ReadAll(RepoPath(name)))));
	}
	{
		Section s(file, "ini files", Section::ALL);
		for (const auto& name : GameFiles(".ini")) s.Line("{} {}", name, Dump(*Parse<DataFileMgr>(IE_INI_CLASS_ID, ReadAll(RepoPath(name)))));
	}
	RandomTables(file);
	InChild([&] { Texts(file); });
	InChild([&] { CustomStrings(file); });
	for (const auto& game : gameNames) {
		if (game == "shared") continue;
		InChild([&] { Rules(file, game); });
		// the others have no strings.2da
		if (game != "iwdee" && game != "pstee") InChild([&] { EngineMessages(file, game); });
	}
	InChild([&] { EngineMessages(file, "pst", "flags"); });
	InChild([&] {
		Section s(file, "names with stars", Section::ALL);
		UseGame("pst");
		std::vector<ResRef> names;
		gamedata->ReadResRefTable("stars", names);
		for (const auto& name : names) s.Line("{}", Name(name));
	});
	InChild([&] { NoRules(file); });
	InChild([&] { Spawns(file); });
}

static void KnownTables()
{
	VectorFile file("known_differences_tables.txt");
	{
		Section s(file, "bytes that are not UTF-8 (D26)", Section::ALL);
		s.Line("{}", Hex(Parse<TableMgr>(IE_2DA_CLASS_ID, "2DA V1.0\n*\n X\nr \xE4\n")->QueryField(0, 0)));
	}
	{
		Section s(file, "tables that end early (D27)", Section::ALL);
		for (const char* bytes : { "2DA V1.0\n", "2DA V1.0\n-1\n", "2DA V1.0\n-1\n A B\n" }) {
			const auto table = Parse<TableMgr>(IE_2DA_CLASS_ID, bytes);
			s.Line("'{}' {} '{}'", table->QueryDefault(), table->GetColNamesCount(), table->GetColumnName(0));
		}
	}
	{
		Section s(file, "floats (D36)", Section::ALL);
		for (const char* text : { "inf", "-infinity", "0x10" }) {
			s.Line("{} {:x}", text, Bits(Parse<DataFileMgr>(IE_INI_CLASS_ID, fmt::format("[s]\nk={}\n", text))->GetKeyAsFloat("s", "k", 7)));
		}
		s.Line("nan {}", int((Bits(Parse<DataFileMgr>(IE_INI_CLASS_ID, "[s]\nk=nan\n")->GetKeyAsFloat("s", "k", 7)) & 0x7FFFFFFF) > 0x7F800000));
	}
	{
		Section s(file, "a string behind the last one (D28)", Section::ALL);
		// the text of the second string looks like an entry for its own first 5 bytes
		const std::string entry = Number(1, 2) + std::string(8, 'S') + Number(0) + Number(0) + Number(0) + Number(5);
		const auto tlk = OpenTlk(MakeTlk({ { 1, "", "" }, { 1, "", entry } }));
		s.Line("{}", Utf8(tlk->GetString(ieStrRef(2))).size());
	}
	{
		Section s(file, "a text that is not inside the file (D28)", Section::ALL);
		const auto tlk = OpenTlk(MakeTlk({ { 1, "", "zero" }, { 1, "", "one" }, { 3, "SND4", "x", 0x7F7F7F7F }, { 3, "SND3", "text", 1 } }));
		for (uint32_t strref : { 2, 3 }) s.Line("{}", TextLine(*tlk, ieStrRef(strref), STRING_FLAGS::NONE));
	}
	InChild([&] {
		TempGame game;
		const auto tlk = OpenTlk(MakeTlk({ { 1, "", "zero" }, { 1, "", "one" } }));
		tlk->OpenAux();
		const ieStrRef strref = tlk->UpdateString(ieStrRef::BIO_START, u"hello world");
		tlk->UpdateString(strref, u"bye");
		{
			Section s(file, "a shorter custom string (D29)", Section::ALL);
			s.Line("{}", Utf8(tlk->GetString(strref)));
		}
		{
			Section s(file, "a custom string of 512 bytes (D30)", Section::ALL);
			s.Line("{}", tlk->GetString(tlk->UpdateString(ieStrRef::INVALID, String(512, u'a'))).size());
		}
		Section s(file, "the block of a custom string (D32)", Section::ALL);
		s.Line("'{}'", Utf8(tlk->GetStringBlock(strref).text));
	});
	InChild([&] {
		Section s(file, "a custom string that the encoding does not have (D40)", Section::ALL);
		TempGame game;
		core->TLKEncoding.encoding = "CP1252";
		const auto tlk = OpenTlk(MakeTlk({ { 1, "", "zero" }, { 1, "", "one" } }));
		tlk->OpenAux();
		tlk->UpdateString(ieStrRef::BIO_START, u"old");
		for (ieStrRef strref : { ieStrRef::BIO_START, ieStrRef::INVALID }) {
			const ieStrRef updated = tlk->UpdateString(strref, u"new \u4F60");
			s.Line("{} '{}'", ieDword(updated), Utf8(tlk->GetString(updated)));
		}
	});
	InChild([&] {
		Section s(file, "a negative column of attacks (D37)", Section::ALL);
		UseGame("bg2");
		s.Line("{}", gamedata->GetWeaponStyleAPRBonus(2, -1));
	});
	InChild([&] {
		Section s(file, "an unknown item type (D34)", Section::ALL);
		UseGame("bg2");
		gamedata->ReadItemSounds();
		const size_t before = gamedata->ItemSounds.size();
		ResRef sound;
		const bool found = gamedata->GetItemSound(sound, 1000, AnimRef(), 0);
		s.Line("{} {}", int(found), gamedata->ItemSounds.size() - before);
	});
	InChild([&] {
		Section s(file, "special spells without a table (D35)", Section::ALL);
		UseGame("");
		for (int i = 0; i < 2; ++i) s.Line("{}", gamedata->GetSpecialSpell("SPWI110"));
	});
	InChild([&] {
		Section s(file, "a spawn point that is cut off (D38)", Section::ALL);
		TempGame game;
		PrepareSpawns(RepoPath("gemrb/tests/resources/tables"));
		const IniSpawn spawn(SpawnMap(), "nospawn");
		CritterEntry critter;
		critter.SpawnPointsDef = "[5";
		s.Line("{}", SpawnPoints(spawn, critter));
	});
	InChild([&] {
		Section s(file, "a spawn point in a variable (D39)", Section::ALL);
		TempGame game;
		PrepareSpawns(RepoPath("gemrb/tests/resources/tables"));
		s.Line("{} {}", Str(CheckPointVariable(SpawnMap(), "P1", "GLOBAL")), CheckVariable(SpawnMap(), "F1", "GLOBAL"));
		const IniSpawn spawn(SpawnMap(), "spawn");
		// the critters are read backwards
		const CritterEntry& preset = spawn.enterspawn.critters[1];
		s.Line("{} {} {}", char(preset.SpawnMode), Str(preset.SpawnPoint), preset.Orientation);
	});
}

#include "ImageVectors.h"
// needs ImageFilesIn and Import from it
#include "AudioVectors.h"

// uses the helpers of ImageVectors.h
#include "FormatVectors.h"
#include "HostVectors.h"
#include "MovieVectors.h"
#include "WorldVectors.h"

int main(int argc, char** argv)
{
	const std::string part = argc == 3 ? argv[2] : "";
	if (argc < 2 || argc > 3 || (argc == 3 && part != "world" && part != "others")) {
		fprintf(stderr, "usage: %s <output directory> [world|others]\n", argv[0]);
		return 1;
	}
	outDir = argv[1];
	// the windows of WS-06 need a display
	setenv("SDL_VIDEODRIVER", "dummy", 1);
	setenv("SDL_RENDER_DRIVER", "software", 1);
	setlocale(LC_ALL, "C.utf8");
	// before the others, as they leave an engine behind that has lost its files
	if (part != "others") {
		InChild([] {
			slotsWait = true;
			LiveGameTest::SetUpTestSuite();
			actor = gamedata->GetCreature(ResRef("protagon"));
			WorldVectors();
		});
	}
	if (part == "world") _Exit(0);
	Random();
	GeometryVectors();
	{
		VectorFile file("polygons.txt");
		Polygons(file, "", 20, false);
		// the area files give most polygons their bounds
		Polygons(file, "bounded ", 22, true);
	}
	Queue();
	Encodings();
	KnownComparison();
	KnownCache();
	KnownGeometry();
	LogAll("log.txt", FATAL);
	LogAll("known_differences_log.txt", ERROR);
	VectorFile tables("tables.txt");
	InChild([&] { Fists(tables); });
	KnownWideText();
	Streams();
	KnownStreams();
	Resources();
	KnownResources();
	Tables(tables);
	KnownTables();
	FormatVectors();
	ImageVectors();
	AudioVectors();
	HostVectors();
	MovieVectors();
	fflush(nullptr);
	// the engine has no window to shut down in order
	_Exit(0);
}
