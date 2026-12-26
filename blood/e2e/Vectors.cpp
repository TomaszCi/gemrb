// SPDX-FileCopyrightText: 2026 Contributors to the GemRB project <https://gemrb.org>
//
// SPDX-License-Identifier: GPL-2.0-or-later

// Prints the test vectors of WS-01 and WS-02 from the C++ code. blood/e2e/vectors_e2e.py runs it (scenarios T59, T93).
// Usage, from a directory in which ../../tester.cfg exists: blood_vectors <output directory>
// The format and the inputs must stay in step with Vectors and Inputs in blood/testkit/testkit.blood.

#ifdef USE_BLOOD
	#error "the vectors must come from the C++ code, build without USE_BLOOD"
#endif

#include "Cache.h"
#include "LRUCache.h"
#include "Polygon.h"
#include "Region.h"
#include "Trace.h"

#include <random>
// the engine seeds its generator from the clock, the vectors need a fixed seed
#define private public
#include "RNG.h"
#undef private

#include "BucketPriorityQueue.h"
#include "Geometry.h"
#include "Orientation.h"

#include "../../gemrb/tests/core/LiveGameFixture.h"
#include "Logging/Loggers/Stdio.h"
#include "Streams/FileStream.h"
#include "Streams/MemoryStream.h"
#include "Strings/StringConversion.h"
#include "Strings/UTF8Comparison.h"
#include "System/FileFilters.h"

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <string>
#include <thread>
#include <vector>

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

int main(int argc, char** argv)
{
	if (argc != 2) {
		fprintf(stderr, "usage: %s <output directory>\n", argv[0]);
		return 1;
	}
	outDir = argv[1];
	setlocale(LC_ALL, "C.utf8");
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
	KnownWideText();
	Streams();
	KnownStreams();
	fflush(nullptr);
	// the engine has no window to shut down in order
	_Exit(0);
}
