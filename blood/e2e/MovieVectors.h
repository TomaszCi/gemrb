// SPDX-FileCopyrightText: 2026 Contributors to the GemRB project <https://gemrb.org>
//
// SPDX-License-Identifier: GPL-2.0-or-later

// T548. Only the safe clips explicitly listed below go through the plugins.
#pragma once

#include "MoviePlayer.h"
#include <cstdarg>
#include <thread>

struct MovieFeed : SoundStreamSourceHandle {
	std::vector<std::string> packets;
	std::string rawSilence;
	bool Feed(const AudioBufferFormat& f, const char* data, size_t size) override
	{
		std::string pcm;
		if (f.bits == 8 && packets.size() == 1) {
			for (size_t i = 0; i < size; ++i) rawSilence += fmt::format(" {}", int(uint8_t(data[i])));
			packets.emplace_back("silence");
			return true;
		}
		for (size_t i = 0; i < size; i += f.bits / 8) {
			if (f.bits == 8) pcm += Number((int(uint8_t(data[i])) - 128) * 256, 2);
			else pcm.append(data + i, 2);
		}
		auto line = fmt::format("{} {} {} {:016x}", f.sampleRate, int(f.channels), pcm.size() / 2, Fnv(FNV_START, pcm));
		for (size_t i = 0; i < pcm.size(); i += 2) {
			line += fmt::format(" {}", int16_t(uint8_t(pcm[i]) | (uint8_t(pcm[i + 1]) << 8)));
		}
		packets.push_back(line);
		return true;
	}
	bool HasProcessed() override { return true; }
	void Pause() override {}
	void Resume() override {}
	void Stop() override {}
	void SetVolume(int) override {}
};

static struct MovieCore {
	Holder<MovieFeed> feed;
	MovieCore* GetAudioDrv() { return this; }
	MovieCore& GetAudioSettings() { return *this; }
	int ConfigPresetMovie() { return 0; }
	Holder<MovieFeed> CreateStreamable(int, size_t = 0) { return feed = std::make_shared<MovieFeed>(); }
} movieCore;

struct MovieBuffer : VideoBuffer {
	using VideoBuffer::VideoBuffer;
	bool rgb = false;
	std::vector<std::string> pictures;
	void Clear(const Region&) override {}
	bool RenderOnDisplay(void*) const override { return true; }
	void CopyPixels(const Region& r, const void* data, const int* pitch, ...) override
	{
		va_list args;
		va_start(args, pitch);
		auto pixels = static_cast<const uint8_t*>(data);
		std::string line;
		if (pitch) {
			for (int plane = 0; plane < 3; ++plane) {
				if (plane) {
					pixels = va_arg(args, uint8_t*);
					pitch = va_arg(args, int*);
				}
				uint64_t hash = FNV_START;
				for (int y = 0; y < (r.h >> (plane != 0)); ++y) {
					hash = Fnv(hash, std::string(reinterpret_cast<const char*>(pixels + y * *pitch), r.w >> (plane != 0)));
				}
				line += fmt::format(" {:016x}", hash);
			}
		} else {
			const auto pal = va_arg(args, Palette*);
			std::string native, colors;
			for (int i = 0; i < r.w * r.h; ++i) {
				if (rgb) {
					native += Number(static_cast<const uint16_t*>(data)[i], 2);
				} else {
					native += char(pixels[i]);
					const auto& c = (*pal)[pixels[i]];
					colors += char(c.r);
					colors += char(c.g);
					colors += char(c.b);
				}
			}
			line = fmt::format(" {:016x}", Fnv(FNV_START, native));
			if (!rgb) line += fmt::format(" {:016x}", Fnv(FNV_START, colors));
		}
		va_end(args);
		pictures.push_back(line);
	}
};

#define private public
#include "../../gemrb/plugins/MVEPlayer/MVEPlayer.h"
#include "../../gemrb/plugins/BIKPlayer/BIKPlayer.h"
#undef private
#include "../../gemrb/plugins/MVEPlayer/mveaudiodec.cpp"
#include "../../gemrb/plugins/MVEPlayer/mvevideodec8.cpp"
#undef CHECK_STREAM
#include "../../gemrb/plugins/MVEPlayer/mvevideodec16.cpp"
#include "../../gemrb/plugins/BIKPlayer/mem.cpp"
#include "../../gemrb/plugins/BIKPlayer/rational.cpp"
#include "../../gemrb/plugins/BIKPlayer/fft.cpp"
#include "../../gemrb/plugins/BIKPlayer/rdft.cpp"
#include "../../gemrb/plugins/BIKPlayer/dct.cpp"

#undef PLUGIN_RESOURCE
#undef PLUGIN_IE_RESOURCE
#define GEMRB_PLUGIN(id, desc)
#define PLUGIN_RESOURCE(cls, ext)
#define PLUGIN_IE_RESOURCE(cls, ext, id)
#define END_PLUGIN()
#define core (&movieCore)
// Leave Bink's lastTime at zero. Record the MVE lookahead at the first wait.
static int feedsAtWait;
static void MovieWait(std::chrono::microseconds)
{
	if (feedsAtWait < 0) feedsAtWait = int(movieCore.feed->packets.size());
}
#define timer_start() ((void) 0)
#define get_current_time() microseconds(0)
#define sleep_for(us) yield(), MovieWait(us)
#include "../../gemrb/plugins/MVEPlayer/MVEPlayer.cpp"
#undef sleep_for
#undef get_current_time
#include "../../gemrb/plugins/BIKPlayer/BIKPlayer.cpp"
#undef timer_start
#undef core
#undef END_PLUGIN
#undef PLUGIN_IE_RESOURCE
#undef PLUGIN_RESOURCE
#undef GEMRB_PLUGIN

static std::string MoviePeriod(const BIKPlayer& p)
{
	return fmt::format("{} {}", p.v_timebase.num, p.v_timebase.den);
}

static std::string MoviePeriod(const MVEPlayer& p)
{
	return fmt::format("{} 1000000", p.duration.count());
}

template<class Plugin>
struct MovieProbe : Plugin {
	void Run(VectorFile& file, const std::string& name, bool skip = false)
	{
		feedsAtWait = -1;
		if (!this->Open(FileStream::OpenFile(RepoPath("gemrb/tests/resources/movies/" + name + ".mve")))) exit(1);
		MovieBuffer buffer(Region(Point(), this->Dimensions()));
		buffer.rgb = this->movieFormat == Video::BufferFormat::RGB555;
		if (skip) this->video_frameskip = 1;
		auto& packets = movieCore.feed->packets;
		for (int i = 0; i < 5; ++i) {
			if (this->DecodeFrame(buffer) != (i < 4)) exit(1);
			// a picture without sound
			if (i < 4 && packets.size() <= size_t(i)) packets.emplace_back("none");
		}
		if (skip) {
			fprintf(file.f, "[D817]\nBink skipped %zu copies %zu feeds %zu\n", size_t(this->video_skippedframes), buffer.pictures.size(), packets.size());
			return;
		}
		Section section(file, name, Section::ALL);
		section.Line("{} {} {}", buffer.Size().w, buffer.Size().h, MoviePeriod(*this));
		if (buffer.pictures.size() < 4 || packets.size() != 4) exit(1);
		for (int i = 0; i < 4; ++i) section.Line("{}{} | {}", i + 1, buffer.pictures[i], packets[i]);
		if (name == "bars") section.Line("D814 unsigned silence{}", movieCore.feed->rawSilence);
		if (buffer.pictures.size() == 5) section.Line("D816{}", buffer.pictures.back());
		if (feedsAtWait > 0) section.Line("D817 feeds before first wait {}", feedsAtWait);
	}
};

static void MovieVectors()
{
	VectorFile file("movies.txt");
	for (auto name : { "dct", "rdft", "luma", "blocks", "blocks2", "count", "spare" }) MovieProbe<BIKPlayer>().Run(file, name);
	for (auto name : { "index", "rgb", "bars", "green", "delta1", "delta2", "wrap8", "wrap16", "solo" }) MovieProbe<MVEPlayer>().Run(file, name);
	MovieProbe<BIKPlayer>().Run(file, "dct", true);
}
