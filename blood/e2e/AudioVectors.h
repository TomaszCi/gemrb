// SPDX-FileCopyrightText: 2026 Contributors to the GemRB project <https://gemrb.org>
//
// SPDX-License-Identifier: GPL-2.0-or-later

// The vectors of WS-07 (scenario T331), a part of Vectors.cpp.
// The inputs must stay in step with the tests in blood/audio.

#ifndef AUDIO_VECTORS_H
#define AUDIO_VECTORS_H

#include "Audio/Ambient.h"
#include "Audio/AudioSettings.h"
#include "Audio/MusicLoop.h"
#include "MapReverb.h"
#include "MusicMgr.h"
#include "SoundMgr.h"

namespace GemRB {

static std::string Str(const AudioPlaybackConfig& c)
{
	return fmt::format("{} {} {} {} {} {},{},{} {} {} {}", int(c.loop), int(c.efx), c.masterVolume, c.channelVolume, int(c.spatial),
			   c.position.x, c.position.y, c.position.z, c.muteDistance, int(c.directional), c.cone);
}

// MapReverb is private in Map
struct TestMap {
	struct MapReverb {
		using id_t = ieDword;
		using profile_t = uint8_t;
		MapReverb(MapEnv env, id_t reverbID);
		MapReverb(MapEnv env, const ResRef& mapref);
		MapReverbProperties properties;
		profile_t loadProperties(const AutoTable& reverbs, id_t reverbIdx);
		static id_t obtainProfile(const ResRef& mapref);
	};
};

// a sound of silence with 1000 samples per second
struct FakeSound : SoundMgr {
	explicit FakeSound(size_t length)
	{
		samples = length;
		channels = 1;
		sampleRate = 1000;
	}
	bool Import(DataStream*) override { return true; }
	size_t read_samples(short*, size_t) override { return 0; }
	size_t ReadSamplesIntoChannels(char*, char*, size_t) override { return 0; }
};

struct FakeBuffer : SoundBufferHandle {
	std::string name;
	size_t length;

	FakeBuffer(std::string name, size_t length)
		: name(std::move(name)), length(length) {}
	bool Disposable() override { return true; }
};

static tick_t audioClock = 0;
static std::string audioCalls;

// finishes after the length of its sound, unless it loops
struct FakeSource : SoundSourceHandle {
	AudioPoint position;
	bool loop;
	bool played = false;
	bool playing = false;
	tick_t end = 0;

	explicit FakeSource(const AudioPlaybackConfig& config)
		: loop(config.loop) {}
	bool operator==(const SoundSourceHandle& other) override { return this == &other; }
	bool Enqueue(Holder<SoundBufferHandle> buffer) override
	{
		const auto& sound = static_cast<const FakeBuffer&>(*buffer);
		audioCalls += " play " + sound.name;
		played = playing = true;
		end = audioClock + sound.length;
		return true;
	}
	const AudioPoint& GetPosition() const override { return position; }
	// as in OpenAL, a source that never played has not finished
	bool HasFinishedPlaying() const override { return played && (!playing || (!loop && audioClock >= end)); }
	bool IsSpatial() const override { return false; }
	void Reconfigure(const AudioPlaybackConfig&) override {}
	void Stop() override
	{
		audioCalls += " stop";
		playing = false;
	}
	void StopLooping() override {}
	void SetOccluded(bool) override {}
	void SetPitch(int pitch) override { audioCalls += fmt::format(" pitch {}", pitch); }
	void SetPosition(const AudioPoint&) override {}
	void SetVolume(int volume) override { lastVolume = volume; }
	int lastVolume = -1;
};

struct FakeDriver {
	AudioPoint listener;
	std::string loading;
	Holder<FakeSource> lastSource;

	const AudioPoint& GetListenerPosition() const { return listener; }
	Holder<SoundSourceHandle> CreatePlaybackSource(const AudioPlaybackConfig& config)
	{
		audioCalls += fmt::format(" new {}", Str(config));
		lastSource = std::make_shared<FakeSource>(config);
		return lastSource;
	}
	Holder<SoundBufferHandle> LoadSound(ResourceHolder<SoundMgr> sound, const AudioPlaybackConfig&)
	{
		return std::make_shared<FakeBuffer>(loading, sound->GetNumSamples());
	}
};

struct FakeMonitor {
	void AddHandleToMonitor(const Holder<SoundSourceHandle>&, const ResRef&) {}
};

struct FakeMusicLoop {
	void Load(const ResourceHolder<SoundMgr>&) {}
	void Stop() { audioCalls += " stop"; }
};

struct AudioCore {
	struct {
		path_t GamePath;
		std::string AudioDriverName;
	} config;
	FakeDriver driver;
	FakeMonitor monitor;
	FakeMusicLoop loop;
	decltype(Interface::Time)& Time = GemRB::core->Time;
	// only its address is used
	std::aligned_storage_t<sizeof(Game), alignof(Game)> game;

	FakeDriver* GetAudioDrv() { return &driver; }
	FakeMonitor& GetAudioSpatialMonitor() { return monitor; }
	FakeMusicLoop& GetMusicLoop() { return loop; }
	const AudioSettings& GetAudioSettings() const { return GemRB::core->GetAudioSettings(); }
	Game* GetGame() { return reinterpret_cast<Game*>(&game); }
};
static AudioCore* audioCore = nullptr;

// The sound s250 lasts 250 ms, others do not exist.
struct AudioData {
	template<typename T>
	ResourceHolder<T> GetResourceHolder(const ResRef& name)
	{
		if (!name.BeginsWith("s")) return nullptr;
		audioCore->driver.loading = std::string(name.c_str());
		return std::make_shared<FakeSound>(atoi(name.c_str() + 1));
	}
};
static AudioData audioData;

// writes down which file is asked for, and has all of them but NOFILE
struct MusicFiles {
	bool AddSource(const path_t&, const std::string&, PluginID) { return true; }
	template<typename T>
	ResourceHolder<T> GetResourceHolder(const path_t& name, bool)
	{
		audioCalls += " load " + name;
		return std::make_shared<FakeSound>(1);
	}
};

}

#define Map TestMap
#include "MapReverb.cpp"
#undef Map

#undef AMBIENTMGR_H
#define AmbientMgr TestAmbientMgr
#define core       audioCore
#define gamedata   (&audioData)
#define private    public
#include "Audio/AmbientMgr.cpp"
#undef gamedata
#undef AmbientMgr

// the class without its registration as a plugin
#define PLUGINDEF_H
#define GEMRB_PLUGIN(id, desc)
#define PLUGIN_CLASS(id, cls)
#define END_PLUGIN()
#define ResourceManager MusicFiles
#include "../../gemrb/plugins/MUSImporter/MUSImporter.cpp"
#undef ResourceManager
#undef END_PLUGIN
#undef PLUGIN_CLASS
#undef GEMRB_PLUGIN
#undef PLUGINDEF_H
#undef private
#undef core

static const std::string sounds = "gemrb/tests/resources/audio/";

static std::string HashSamples(const void* samples, size_t count)
{
	return fmt::format("{:016x}", Fnv(FNV_START, std::string(static_cast<const char*>(samples), count * 2)));
}

// Channels, rate, length and number of samples, and the number and hash of the samples that are read.
static void SoundLine(Section& s, const std::string& path, const std::string& extension)
{
	auto sound = Import<SoundMgr>(path, extension);
	std::vector<short> samples(sound->GetNumSamples());
	const size_t count = sound->read_samples(samples.data(), samples.size());
	s.Line("{} {} {} {} {} {} {}", path, sound->GetChannels(), sound->GetSampleRate(), sound->GetLengthMs(), sound->GetNumSamples(), count, HashSamples(samples.data(), count));
}

// The number of samples of each channel, and their hashes.
static void SplitLine(Section& s, const std::string& path, const std::string& extension)
{
	auto sound = Import<SoundMgr>(path, extension);
	const size_t size = sound->GetNumSamples() * 2 + 8192;
	std::vector<char> left(size);
	std::vector<char> right(size);
	const size_t count = sound->ReadSamplesIntoChannels(left.data(), right.data(), sound->GetNumSamples());
	s.Line("{} {} {} {}", path, count, HashSamples(left.data(), count), HashSamples(right.data(), count));
}

static void SoundVectors(VectorFile& file)
{
	{
		Section s(file, "acm", Section::ALL);
		for (const std::string& path : ImageFilesIn({ sounds + "acm" }, ".acm")) SoundLine(s, path, "acm");
		for (const std::string& path : ImageFilesIn({ sounds + "acm" }, ".wavc")) SoundLine(s, path, "wav");
	}
	{
		Section s(file, "split acm", Section::ALL);
		for (const char* name : { "levels4.acm", "levels9.acm", "rows6.acm" }) SplitLine(s, sounds + "acm/" + name, "acm");
	}
	{
		Section s(file, "wav", Section::ALL);
		for (const std::string& path : ImageFilesIn({ sounds + "wav" }, ".wav")) SoundLine(s, path, "wav");
	}
	Section s(file, "ogg", Section::ALL);
	for (const std::string& path : ImageFilesIn({ "demo/override", "demo/sounds" }, ".ogg")) SoundLine(s, path, "ogg");
}

static const std::string channelNames[] = {
	"NARRATIO", "AREA_AMB", "ACTIONS", "SWINGS", "CASTING", "GUI", "DIALOG", "CHARACT0", "CHARACT1", "CHARACT2", "CHARACT3", "CHARACT4", "CHARACT5",
	"CHARACT6", "CHARACT7", "CHARACT8", "CHARACT9", "MONSTER", "HITS", "MISSILE", "AMBIENTL", "AMBIENTN", "WALKINGC", "WALKINGM", "ARMOR"
};

static void SetVolumes(int music, int movie, int voices, int ambients, int sfx, int environmental)
{
	auto& settings = core->GetDictionary();
	settings.Set("Volume Music", music);
	settings.Set("Volume Movie", movie);
	settings.Set("Volume Voices", voices);
	settings.Set("Volume Ambients", ambients);
	settings.Set("Volume SFX", sfx);
	settings.Set("Environmental Audio", environmental);
}

static void PresetVectors(VectorFile& file)
{
	{
		Section s(file, "presets");
		Inputs in { 700 };
		for (int round = 0; round < 3; ++round) {
			AudioSettings settings;
			settings.SetScreenSize(round == 1 ? Size(1920, 1080) : Size(640, 480));
			const int music = in.pick(0, 100);
			const int movie = in.pick(0, 100);
			const int voices = in.pick(0, 100);
			const int ambients = in.pick(0, 100);
			const int sfx = in.pick(0, 100);
			SetVolumes(music, movie, voices, ambients, sfx, round % 2);
			for (const std::string& name : channelNames) settings.UpdateChannel(name, in.pick(-10, 120));
			s.Line("music {}", Str(settings.ConfigPresetMusic()));
			s.Line("movie {}", Str(settings.ConfigPresetMovie()));
			for (const std::string& name : channelNames) {
				const SFXChannel channel = AudioSettings::GetChannelByName(name);
				const Point p = in.point(3000);
				s.Line("{} {}", name, Str(settings.ConfigPresetByChannel(channel, p)));
				s.Line("{}", Str(settings.ConfigPresetDialog(channel)));
				s.Line("{}", Str(settings.ConfigPresetScreenAction(channel)));
				s.Line("{}", Str(settings.ConfigPresetEnvVoice(channel)));
				s.Line("{}", Str(settings.ConfigPresetSpatialVoice(channel, p)));
				s.Line("{}", Str(settings.ConfigPresetDirectional(channel, p, orient_t(in.pick(0, 15)))));
			}
			for (int i = 0; i < 20; ++i) {
				const int gain = in.pick(0, 100);
				const Point p = in.point(3000);
				const int range = in.pick(0, 2000);
				s.Line("{}", Str(settings.ConfigPresetPointAmbient(gain, p, uint16_t(range), i % 2)));
				s.Line("{}", Str(settings.ConfigPresetMainAmbient(gain, i % 2)));
			}
		}
	}
	// compared with a tolerance, so there is no hash
	Section directions(file, "directions", Section::ALL);
	for (int i = 0; i < 16; ++i) {
		const auto config = AudioSettings().ConfigPresetDirectional(SFXChannel::Casting, Point(), orient_t(i));
		directions.Line("{:.6f} {:.6f} {:.6f}", config.direction[0], config.direction[1], config.direction[2]);
	}
}

static std::string Str(const MapReverbProperties& p)
{
	const auto& d = p.reverbData;
	std::string text = fmt::format("{}", int(p.reverbDisabled));
	// those that the driver uses
	for (float value : { d.flDensity, d.flDiffusion, d.flGain, d.flGainHF, d.flDecayTime, d.flDecayHFRatio, d.flReflectionsGain, d.flReflectionsDelay,
			     d.flLateReverbGain, d.flLateReverbDelay, d.flAirAbsorptionGainHF, d.flRoomRolloffFactor }) {
		text += fmt::format(" {:.3f}", value);
	}
	return text + fmt::format(" {}", d.iDecayHFLimit);
}

static void ReverbVectors(VectorFile& file)
{
	Section s(file, "reverb", Section::ALL);
	for (int env : { 0, 1, 8, 16, 32, 33 }) {
		for (int id = 0; id <= 21; ++id) s.Line("{} {} {}", env, id, Str(TestMap::MapReverb(MapEnv(env), ieDword(id)).properties));
		s.Line("{} 255 {}", env, Str(TestMap::MapReverb(MapEnv(env), 255U).properties));
	}
	for (const char* area : { "AR0011", "ar0012", "AR0015", "AR9999", "" }) s.Line("{} {}", area, Str(TestMap::MapReverb(MapEnv(1), ResRef(area)).properties));
}

static const char* const playlists[] = { "ending", "loop", "missing", "mx0000", "mx9000", "one", "spaces", "tags" };

static void MusicVectors(VectorFile& file)
{
	audioCore->config.GamePath = RepoPath("gemrb/tests/resources/audio");
	audioCore->config.AudioDriverName = "openal";
	{
		Section s(file, "playlists", Section::ALL);
		auto list = [&s](const std::string& name) {
			MUSImporter mus;
			s.Line("{} {}", name, int(mus.OpenPlaylist(ieVariable(name + ".mus"))));
			s.Line("'{}'", mus.PLName);
			for (const PLString& entry : mus.playlist) s.Line("'{}' '{}' '{}' '{}'", entry.PLFile, entry.PLLoop, entry.PLTag, entry.PLEnd);
		};
		for (const char* name : playlists) list(name);
		audioCore->config.GamePath = RepoPath("demo");
		list("mx0100");
		list("theme");
		audioCore->config.GamePath = RepoPath("gemrb/tests/resources/audio");
	}
	Section s(file, "music", 60);
	for (const char* name : playlists) {
		for (int action = 0; action < 4; ++action) {
			for (int at : { 0, 1, 5 }) {
				s.Line("{} {} {}", name, action, at);
				MUSImporter mus;
				auto line = [&] {
					s.Line("{}{}", int(mus.IsPlaying()), audioCalls);
					audioCalls.clear();
				};
				mus.SwitchPlayList(ieVariable(std::string(name) + ".mus"), true);
				line();
				for (int step = 0; step < 20; ++step) {
					if (step == at) {
						if (action == 0) mus.End();
						if (action == 1) mus.HardEnd();
						if (action >= 2) mus.SwitchPlayList("tags.mus", action == 3);
						line();
					}
					mus.PlayNext();
					line();
				}
			}
		}
	}
}

struct TestSource {
	Ambient ambient;
	AudioBufferCache cache { 60 };
	TestAmbientMgr::AmbientSource source { &ambient, cache };

	tick_t Tick(ieDword hours = 1) { return source.Tick(audioClock, Point(audioCore->driver.listener.x, audioCore->driver.listener.y), hours); }
};

static void AmbientVectors(VectorFile& file)
{
	SetVolumes(100, 100, 100, 70, 100, 1);
	// the settings of the core have no volumes yet
	auto& settings = const_cast<AudioSettings&>(core->GetAudioSettings());
	settings.UpdateChannel("AREA_AMB", 90);
	settings.UpdateChannel("AMBIENTN", 80);
	Inputs in { 701 };
	RNG::getInstance().engine.seed(77);
	Section s(file, "ambients", 60);
	for (int round = 0; round < 60; ++round) {
		TestSource test;
		Ambient& a = test.ambient;
		for (int i = in.pick(0, 4); i > 0; --i) a.sounds.emplace_back(fmt::format("s{}", in.pick(1, 3000)));
		a.origin = in.point(500);
		a.radius = ieWord(in.pick(0, 900));
		a.gain = ieWord(in.pick(0, 100));
		a.gainVariance = ieWord(in.pick(0, 1) * in.pick(0, 60));
		a.interval = tick_t(in.pick(0, 2) * in.pick(1, 2000));
		a.intervalVariance = tick_t(in.pick(0, 1) * in.pick(0, 1500));
		a.pitchVariance = ieDword(in.pick(0, 1) * in.pick(0, 90));
		a.appearance = in.pick(0, 1) ? 0xffffff : 0xff00ff;
		a.flags = ieDword(in.pick(0, 15) | (in.pick(0, 3) ? IE_AMBI_ENABLED : 0));
		audioClock = 1000;
		audioCore->driver.listener = AudioPoint(in.point(500));
		s.Line("ambient {}", round);
		for (int step = 0; step < 200; ++step) {
			const int hour = in.pick(0, 9) ? 2 : 10;
			const tick_t delay = std::min<tick_t>(60000, test.Tick(1u << hour));
			// the volume of the channel, when a sound starts
			if (audioCalls.find("play") != std::string::npos) audioCalls += fmt::format(" gain {}", test.source.gain);
			s.Line("{} {}{}", audioClock, delay, audioCalls);
			audioCalls.clear();
			audioClock += in.pick(0, 3) ? delay : tick_t(in.pick(1, int(delay)));
			if (in.pick(0, 9) == 0) audioCore->driver.listener = AudioPoint(in.point(500));
		}
	}
}

// Plays a sound of 136 ms twice on the same source, and gives the time that the second one took.
static int SecondSoundMs()
{
	setenv("ALSOFT_DRIVERS", "null", 1);
	auto driver = std::static_pointer_cast<AudioBackend>(PluginMgr::Get()->GetDriver(&AudioBackend::ID, "openal"));
	if (!driver || !driver->Init()) {
		fprintf(stderr, "OpenAL does not start\n");
		exit(1);
	}
	const AudioPlaybackConfig config;
	auto source = driver->CreatePlaybackSource(config);
	auto play = [&](const char* path) {
		source->Enqueue(driver->LoadSound(Import<SoundMgr>(path, "wav"), config));
		const auto start = std::chrono::steady_clock::now();
		while (!source->HasFinishedPlaying()) std::this_thread::sleep_for(std::chrono::milliseconds(5));
		return int(std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - start).count());
	};
	play("gemrb/tests/resources/audio/wav/mono16.wav");
	return play("gemrb/tests/resources/audio/wav/mono16.wav");
}

static void KnownAudio()
{
	VectorFile file("known_differences_audio.txt");
	{
		Section s(file, "a stereo ogg (D100)", Section::ALL);
		SoundLine(s, sounds + "ogg/stereo.ogg", "ogg");
	}
	{
		Section s(file, "split wav (D101, D102, D103)", Section::ALL);
		for (const char* name : { "frames1.wav", "frames1023.wav", "frames1024.wav", "frames1025.wav", "frames5000.wav" }) SplitLine(s, sounds + "wav/" + name, "wav");
		// RawPCMReader uses offset + 2 even for 8-bit channels. Do not execute the undefined read.
		s.Line("{} D102 undefined (right channel reads past the 4096-byte buffer)", sounds + "wav/stereo8.wav");
		SplitLine(s, sounds + "wav/tail.wav", "wav");
	}
	{
		Section s(file, "missing and empty sounds of an ambient (D110)", Section::ALL);
		for (const char* name : { "none", "s0" }) {
			TestSource test;
			test.ambient.sounds = { ResRef("s500"), ResRef(name) };
			test.ambient.flags = IE_AMBI_ENABLED | IE_AMBI_MAIN;
			test.ambient.appearance = 1;
			audioClock = 1000;
			for (int i = 0; i < 4; ++i) {
				const tick_t delay = std::min<tick_t>(60000, test.Tick());
				s.Line("{} {}{}", audioClock, delay, audioCalls);
				audioCalls.clear();
				audioClock += delay;
			}
		}
	}
	{
		Section s(file, "the second sound of a source (D111)", Section::ALL);
		s.Line("{}", SecondSoundMs() > 200 ? "both sounds" : "one sound");
	}
	{
		Section s(file, "a new volume (D112)", Section::ALL);
		TestSource test;
		test.ambient.sounds = { ResRef("s500") };
		test.ambient.flags = IE_AMBI_ENABLED | IE_AMBI_MAIN;
		test.ambient.appearance = 1;
		test.ambient.gain = 50;
		audioClock = 1000;
		const_cast<AudioSettings&>(core->GetAudioSettings()).UpdateChannel("AMBIENTN", 100);
		test.Tick();
		audioCalls.clear();
		test.source.SetVolume(80);
		s.Line("volume 80, channel {}: {}", test.source.gain, audioCore->driver.lastSource->lastVolume);
	}
	{
		Section s(file, "intervals (D113) and pitches (D114)", Section::ALL);
		RNG::getInstance().engine.seed(78);
		Ambient ambient;
		ambient.interval = 400000;
		ambient.intervalVariance = 100000;
		ambient.pitchVariance = 300;
		tick_t longest = 0;
		int lowest = 100;
		for (int i = 0; i < 1000; ++i) {
			longest = std::max(longest, ambient.GetTotalInterval());
			lowest = std::min(lowest, int(ambient.GetTotalPitch()));
		}
		s.Line("{} {}", longest > 440000 ? "complete" : "cut", lowest < 0 ? "negative" : "positive");
	}
}

static void AudioVectors()
{
	audioCore = new AudioCore();
	UseGame("bg2");
	VectorFile file("audio.txt");
	SoundVectors(file);
	PresetVectors(file);
	ReverbVectors(file);
	MusicVectors(file);
	AmbientVectors(file);
	KnownAudio();
}

#endif
