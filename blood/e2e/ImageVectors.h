// SPDX-FileCopyrightText: 2026 Contributors to the GemRB project <https://gemrb.org>
//
// SPDX-License-Identifier: GPL-2.0-or-later

// The vectors of WS-05 (scenarios T175 and T176), a part of Vectors.cpp.
// The inputs must stay in step with the tests in blood/image.

#ifndef IMAGE_VECTORS_H
#define IMAGE_VECTORS_H

#include "AnimationMgr.h"
#include "ImageMgr.h"
#include "ImageWriter.h"
#include "PalettedImageMgr.h"

#include "Plugins/TileSetMgr.h"
#include "Video/Video.h"

#include <functional>
#include <set>
#include <sys/prctl.h>

// Animation.cpp once more as TestAnimation, with a clock and a pause that the vectors set
namespace GemRB {
static tick_t testClock = 0;
struct TestCore {
	bool frozen = false;
	bool IsFreezed() const { return frozen; }
};
static TestCore testCore;
}
#undef ANIMATION_H
#define Animation         TestAnimation
#define GetMilliseconds() testClock
#define core              (&testCore)
#include "Animation.cpp"
#undef core
#undef GetMilliseconds
#undef Animation

// The gradients are private in Interface. An explicit instantiation may name them.
template<typename T, T MEMBER>
struct GradientsAccess {
	friend T Gradients() { return MEMBER; }
};
std::vector<ColorPal<256>> Interface::*Gradients();
template struct GradientsAccess<std::vector<ColorPal<256>> Interface::*, &Interface::palettes256>;

static const std::string images = "gemrb/tests/resources/images/";

static DataStream* OpenRepoFile(const std::string& path)
{
	DataStream* stream = FileStream::OpenFile(RepoPath(path));
	if (!stream) {
		perror(path.c_str());
		exit(1);
	}
	return stream;
}

// The files with this extension in the directories, sorted by name.
static std::vector<std::string> ImageFilesIn(const std::vector<std::string>& dirs, const std::string& extension)
{
	std::vector<std::string> files;
	for (const std::string& dir : dirs) {
		std::set<std::string> names;
		DirectoryIterator it(RepoPath(dir));
		if (!it) exit(1);
		do {
			std::string name = it.GetName();
			std::string lower = name;
			StringToLower(lower);
			if (lower.size() > extension.size() && lower.substr(lower.size() - extension.size()) == extension) names.insert(name);
		} while (++it);
		for (const std::string& name : names) files.push_back(dir + "/" + name);
	}
	return files;
}

template<typename T>
static ResourceHolder<T> Import(const std::string& path, const std::string& extension)
{
	for (const ResourceDesc& desc : PluginMgr::Get()->GetResourceDesc(&T::ID)) {
		if (desc.GetExt() != extension) continue;
		auto res = std::static_pointer_cast<T>(desc.Create(OpenRepoFile(path)));
		if (res) return res;
	}
	fprintf(stderr, "%s cannot be read\n", path.c_str());
	exit(1);
}

static std::string HashPixels(const Sprite2D& sprite, const std::string& bytes)
{
	const std::string size = Number(sprite.Frame.w) + Number(sprite.Frame.h);
	return fmt::format("{:016x}", Fnv(Fnv(FNV_START, size), bytes));
}

static std::string Pixels(const Sprite2D& sprite, bool indexes)
{
	std::string bytes;
	auto it = sprite.GetIterator();
	for (int i = sprite.Frame.w * sprite.Frame.h; i > 0; --i, ++it) {
		if (indexes) {
			bytes += char(*it);
			continue;
		}
		const Color c = it.ReadRGBA();
		for (uint8_t channel : { c.r, c.g, c.b, c.a }) bytes += char(channel);
	}
	return bytes;
}

// Bounds, hash of the colors, transparency, and for indexed sprites the color key, the version of the palette and the hash of the indexes.
static std::string Str(const Holder<Sprite2D>& sprite)
{
	if (!sprite) return "-";
	std::string text = fmt::format("{} {} {}", Str(sprite->Frame), HashPixels(*sprite, Pixels(*sprite, false)), int(sprite->HasTransparency()));
	if (sprite->Format().Bpp != 1) return text;
	const std::string key = sprite->Format().HasColorKey ? fmt::format("{}", sprite->GetColorKey()) : "-";
	return text + fmt::format(" {} {:08x} {}", key, sprite->GetPalette()->GetVersion().value, HashPixels(*sprite, Pixels(*sprite, true)));
}

static Color RandomColor(Inputs& in)
{
	Color c;
	for (uint8_t* channel : { &c.r, &c.g, &c.b, &c.a }) *channel = uint8_t(in.pick(0, 255));
	return c;
}

static std::string Hex(const Color& c)
{
	return fmt::format("{:08x}", c.Packed());
}

static void Palettes(VectorFile& file)
{
	Section s(file, "palettes");
	auto line = [&s](const char* title, const Palette& palette) {
		std::string bytes;
		for (int i = 0; i < 256; ++i) bytes += Number(palette[i].Packed());
		s.Line("{} {:08x} {:016x}", title, palette.GetVersion().value, Fnv(FNV_START, bytes));
	};
	line("new", Palette());
	Inputs in { 200 };
	for (int i = 0; i < 100; ++i) {
		const Color color = RandomColor(in);
		const Color back = RandomColor(in);
		Palette palette(color, back);
		line("gradient", palette);
		const int at = in.pick(0, 255);
		std::vector<Color> colors(in.pick(0, 256 - at));
		for (Color& c : colors) c = RandomColor(in);
		palette.CopyColors(at, colors.begin(), colors.end());
		line("copy", palette);
		palette.TranslucentShadowColor(true);
		line("shadow", palette);
		palette.TranslucentShadowColor(false);
		line("no shadow", palette);
	}
}

static void Blending(VectorFile& file)
{
	auto line = [](Section& s, const Color& src, const Color& dst) {
		std::string text = Hex(src) + " " + Hex(dst) + " =";
		auto add = [&](auto shader) {
			Color c = dst;
			shader(c);
			text += " " + Hex(c);
		};
		add([&](Color& c) { ShaderTint(src, c); });
		add([&](Color& c) { ShaderGreyscale(c); });
		add([&](Color& c) { ShaderSepia(c); });
		add([&](Color& c) { ShaderBlend<false>(src, c); });
		add([&](Color& c) { ShaderBlend<true>(src, c); });
		add([&](Color& c) { ShaderAdditive(src, c); });
		add([&](Color& c) { ShaderSrc(src, c); });
		add([&](Color& c) { ShaderDst(src, c); });
		add([&](Color& c) { ShaderOneMinusDst(src, c); });
		s.Line("{}", text);
	};
	{
		Section s(file, "blending random colors");
		Inputs in { 201 };
		for (int i = 0; i < 1000; ++i) {
			const Color src = RandomColor(in);
			line(s, src, RandomColor(in));
		}
	}
	Section s(file, "blending pairs");
	const uint8_t values[] = { 0, 1, 127, 128, 254, 255 };
	for (uint8_t a : values) {
		for (uint8_t b : values) {
			for (uint8_t alphaA : values) {
				for (uint8_t alphaB : values) line(s, Color(a, a, a, alphaA), Color(b, b, b, alphaB));
			}
		}
	}
}

static void WrittenBmps(VectorFile& file)
{
	Section s(file, "written BMP files", Section::ALL);
	auto writer = MakePluginHolder<ImageWriter>(PLUGIN_IMAGE_WRITER_BMP);
	Inputs in { 202 };
	for (int w = 1; w <= 5; ++w) {
		for (int mirror = 0; mirror < 4; ++mirror) {
			for (bool indexed : { true, false }) {
				const int h = in.pick(1, 4);
				PixelFormat format(4, 0xff, 0xff00, 0xff0000, 0xff000000);
				if (indexed) {
					Palette::Colors colors;
					for (Color& c : colors) c = RandomColor(in);
					auto palette = MakeHolder<Palette>();
					palette->CopyColors(colors);
					format = PixelFormat::Paletted8Bit(palette, true, 3);
				}
				const int size = w * h * (indexed ? 1 : 4);
				uint8_t* pixels = static_cast<uint8_t*>(malloc(size));
				for (int i = 0; i < size; ++i) pixels[i] = uint8_t(in.pick(0, indexed ? 7 : 255));
				auto sprite = VideoDriver->CreateSprite(Region(3, 4, w, h), pixels, format);
				sprite->renderFlags = BlitFlags((mirror & 1) * BlitFlags::MIRRORX | (mirror >> 1) * BlitFlags::MIRRORY);
				const path_t path = core->config.CachePath + "/written.bmp";
				FileStream out;
				if (!out.Create(path)) exit(1);
				writer->PutImage(&out, sprite);
				out.Close();
				s.Line("{}x{} {} {} {}", w, h, mirror, int(indexed), SizeAndHash(ReadAll(path)));
			}
		}
	}
}

static void Textures(VectorFile& file)
{
	std::vector<std::string> files = ImageFilesIn({ "demo/override", images + "pvrz" }, ".pvrz");
	Inputs in { 214 };
	for (const std::string& path : files) {
		// D48
		if (path == images + "pvrz/narrow.pvrz") continue;
		Section s(file, "PVRZ " + path);
		auto texture = Import<ImageMgr>(path, "pvrz");
		const Size size = texture->GetSize();
		s.Line("{}x{} {}", size.w, size.h, Str(texture->GetSprite2D()));
		for (int i = 0; i < 50; ++i) {
			const int w = in.pick(0, std::min(size.w, 70));
			const int h = in.pick(0, std::min(size.h, 70));
			const int x = in.pick(-1, size.w - w + 1);
			const Region part(x, in.pick(-1, size.h - h + 1), w, h);
			s.Line("{} = {}", Str(part), Str(texture->GetSprite2D(Region(part))));
		}
	}
}

static void Images(VectorFile& file)
{
	{
		Section s(file, "BMP", Section::ALL);
		const std::set<std::string> known = { "bit4_odd", "bit4_short", "bit8_short", "bit32_plain" };
		for (const std::string& path : ImageFilesIn({ "demo/override", "demo/override/source", "artwork", "gemrb/unhardcoded/bg1", "gemrb/unhardcoded/bgee",
							 "gemrb/unhardcoded/iwd", "gemrb/unhardcoded/pst", "gemrb/tests/resources/saves/0 - bg1", images + "bmp" },
						       ".bmp")) {
			const std::string name = path.substr(path.rfind('/') + 1);
			if (known.count(name.substr(0, name.size() - 4))) continue;
			auto image = Import<ImageMgr>(path, "bmp");
			Palette palette;
			image->GetPalette(256, palette);
			const uint32_t version = palette.GetVersion().value;
			s.Line("{} {} {}", path, Str(image->GetSprite2D()), version ? fmt::format("{:08x}", version) : "-");
		}
	}
	{
		Section s(file, "PNG", Section::ALL);
		for (const std::string& path : ImageFilesIn({ "demo/override", "demo/override/source", "artwork", "platforms/vita/sce_sys",
							 "platforms/vita/sce_sys/livearea/contents", "gemrb/tests/minimal/data", images + "png" },
						       ".png")) {
			const std::string name = path.substr(path.rfind('/') + 1);
			// D46 and D47
			if (name.compare(0, 4, "gray") == 0 || name.compare(0, 11, "palette_bit") == 0) continue;
			s.Line("{} {}", path, Str(Import<ImageMgr>(path, "png")->GetSprite2D()));
		}
	}
	Textures(file);
	{
		Section s(file, "MOS", Section::ALL);
		for (const std::string& path : ImageFilesIn({ "demo/override", "gemrb/override/pst", "gemrb/unhardcoded/iwd2", "gemrb/unhardcoded/pst", images + "mos" }, ".mos")) {
			s.Line("{} {}", path, Str(Import<ImageMgr>(path, "mos")->GetSprite2D()));
		}
	}
}

// Files with one unusual field, which the importers ignore.
static void UnusualImages(VectorFile& file)
{
	for (const char* extension : { "bmp", "mos", "png", "pvrz" }) {
		Section s(file, fmt::format("unusual {}", extension), Section::ALL);
		for (const std::string& path : ImageFilesIn({ images + "unusual" }, fmt::format(".{}", extension))) {
			s.Line("{} {}", path, Str(Import<ImageMgr>(path, extension)->GetSprite2D()));
		}
	}
}

static void Tiles(VectorFile& file, const std::string& path, ieWord count)
{
	Section s(file, "TIS " + path, 10);
	auto tiles = MakePluginHolder<TileSetMgr>(IE_TIS_CLASS_ID);
	if (!tiles->Open(OpenRepoFile(path))) exit(1);
	for (ieWord i = 0; i < count; ++i) {
		const std::unique_ptr<Tile> tile(tiles->GetTile({ i }));
		s.Line("{} {}", i, Str(tile->GetAnimation()->GetFrame(0)));
	}
}

static void ColoredSprites(VectorFile& file)
{
	Section s(file, "PLT", Section::ALL);
	auto gradients = Import<ImageMgr>("gemrb/unhardcoded/bg1/mpal256.bmp", "bmp")->GetSprite2D();
	std::vector<ColorPal<256>> palettes(gradients->Frame.h);
	for (int y = 0; y < gradients->Frame.h; ++y) {
		for (int x = 0; x < 256; ++x) palettes[y][x] = gradients->GetPixel(Point(x, y));
	}
	std::swap(core->*Gradients(), palettes);
	auto plt = Import<PalettedImageMgr>(images + "plt/areas.plt", "plt");
	// the last one is above the number of gradients
	ieDword colors[8] = { 0x01020304, 0x11121314, 0x21222324, 0x31323334, 0x41424344, 0x51525354, 0x61626364, 0xf1f2f3f4 };
	for (unsigned int type = 0; type < 4; ++type) s.Line("{} {}", type, Str(plt->GetSprite2D(type, colors)));
	// green is transparent only with the intensity 255
	for (ColorPal<256>& gradient : core->*Gradients()) gradient[100] = gradient[255] = ColorGreen;
	s.Line("green {}", Str(plt->GetSprite2D(0, colors)));
	std::swap(core->*Gradients(), palettes);
}

static void Bams(VectorFile& file)
{
	for (const std::string& path : ImageFilesIn({ "demo/override", images + "bam", images + "unusual" }, ".bam")) {
		Section s(file, "BAM " + path, 10);
		auto bam = GetImporter<AnimationMgr>(IE_BAM_CLASS_ID, OpenRepoFile(path));
		if (!bam) exit(1);
		auto factory = bam->GetAnimationFactory("vectors");
		s.Line("{} {}", factory->GetFrameCount(), factory->GetCycleCount());
		std::map<const Sprite2D*, int> numbers;
		for (uint16_t i = 0; i < factory->GetFrameCount(); ++i) {
			const auto frame = factory->GetFrameWithoutCycle(i);
			numbers[frame.get()] = i;
			s.Line("{} {}", i, Str(frame));
		}
		for (uint16_t cycle = 0; cycle < factory->GetCycleCount(); ++cycle) {
			std::string text = fmt::format("cycle {}:", cycle);
			for (uint16_t i = 0; i < factory->GetCycleSize(cycle); ++i) {
				const auto frame = factory->GetFrame(i, cycle);
				text += frame ? fmt::format(" {}", numbers.at(frame.get())) : " -";
			}
			s.Line("{}", text);
		}
	}
}

static std::vector<Holder<Sprite2D>> SpritesOfSize(const std::vector<Region>& regions)
{
	std::vector<Holder<Sprite2D>> sprites;
	for (const Region& r : regions) {
		// with a palette, because copies of sprites without one crash
		sprites.push_back(r.w ? VideoDriver->CreateSprite(r, nullptr, PixelFormat::Paletted8Bit(MakeHolder<Palette>())) : nullptr);
	}
	return sprites;
}

static void Playback(VectorFile& file)
{
	Section s(file, "playback");
	Inputs in { 227 };
	const float rates[] = { 5, 15, 30 };
	for (int i = 0; i < 200; ++i) {
		const int count = in.pick(1, 12);
		const float fps = rates[in.pick(0, 2)];
		const auto sprites = SpritesOfSize(std::vector<Region>(count, Region(0, 0, 1, 1)));
		std::map<const Sprite2D*, int> numbers;
		for (int j = 0; j < count; ++j) numbers[sprites[j].get()] = j;
		RNG::getInstance().engine.seed(uint64_t(i));
		TestAnimation animation(sprites, fps);
		const bool once = in.pick(0, 1);
		if (once) animation.flags |= TestAnimation::Flags::Once;
		animation.playReversed = in.pick(0, 1);
		animation.gameAnimation = in.pick(0, 1);
		std::string text = fmt::format("{} {} {}{}{} {}:", count, fps, int(once), int(animation.playReversed), int(animation.gameAnimation), animation.frameIdx);
		// far enough from 0, so that LastFrame does not set a start in the future
		testClock = in.pick(50000, 60000);
		for (int step = 0; step < 100; ++step) {
			testClock += in.pick(0, 500);
			testCore.frozen = in.pick(0, 4) == 0 && step > 0;
			const int kind = step ? in.pick(0, 9) : 0;
			Holder<Sprite2D> frame;
			if (kind < 7) {
				frame = animation.NextFrame();
			} else if (kind < 9) {
				frame = animation.LastFrame();
			} else {
				animation.SetFrame(in.pick(0, 13));
				frame = animation.CurrentFrame();
			}
			text += fmt::format(" {}{}{}", numbers.at(frame.get()), animation.endReached ? "e" : "", animation.IsActive() ? "" : "p");
		}
		s.Line("{}", text);
	}
}

// An animation that plays on, because Once is switched off after the end.
static void SwitchedOff(VectorFile& file)
{
	Section s(file, "once switched off", Section::ALL);
	TestAnimation animation(SpritesOfSize(std::vector<Region>(4, Region(0, 0, 1, 1))), 5);
	animation.SetFrame(0);
	animation.flags |= TestAnimation::Flags::Once;
	testCore.frozen = false;
	testClock = 1000;
	std::string text;
	for (int step = 0; step < 12; ++step) {
		if (step == 6) animation.flags = TestAnimation::Flags::Active;
		animation.NextFrame();
		text += fmt::format("{}{} ", animation.frameIdx, animation.endReached ? "e" : "");
		testClock += 200;
	}
	s.Line("{}", text);
}

static void Areas(VectorFile& file)
{
	Section s(file, "areas");
	Inputs in { 228 };
	std::unique_ptr<Animation> last;
	for (int i = 0; i < 200; ++i) {
		std::vector<Region> regions(in.pick(1, 6));
		for (Region& r : regions) {
			r = in.region(50, 1, 60);
			if (in.pick(0, 4) == 0) r.w = 0;
		}
		auto animation = std::make_unique<Animation>(SpritesOfSize(regions), 15.0F);
		auto line = [&](const char* title) {
			std::string text = fmt::format("{} {}:", title, Str(animation->animArea));
			for (uint16_t j = 0; j < animation->GetFrameCount(); ++j) {
				const auto frame = animation->GetFrame(j);
				text += frame ? fmt::format(" {} {}{}", Str(frame->Frame), int(bool(frame->renderFlags & BlitFlags::MIRRORX)), int(bool(frame->renderFlags & BlitFlags::MIRRORY))) : " -";
			}
			s.Line("{}", text);
		};
		line("new");
		animation->MirrorAnimation(BlitFlags::MIRRORX);
		line("x");
		animation->MirrorAnimation(BlitFlags::MIRRORY);
		line("x and y");
		animation->MirrorAnimation(BlitFlags::MIRRORX);
		line("y");
		animation->MirrorAnimation(BlitFlags(BlitFlags::MIRRORX | BlitFlags::MIRRORY));
		line("x again");
		if (last) animation->AddAnimArea(last.get());
		line("joined");
		last = std::move(animation);
	}
}

// Runs in a process of its own. Something that does not end is a crash if `endless` is set, and else an error of the generator.
static const char* CrashOrNot(const std::function<void()>& run, bool endless = false)
{
	const pid_t child = fork();
	if (child == 0) {
		// the program that collects crashes takes long, and a limit of 0 does not stop it
		prctl(PR_SET_DUMPABLE, 0);
		// 60: sooner than the one of World
		alarm(endless ? 5 : 60);
		run();
		_exit(0);
	}
	int status = 0;
	if (child < 0 || waitpid(child, &status, 0) != child) exit(1);
	if (!endless && WIFSIGNALED(status) && WTERMSIG(status) == SIGALRM) {
		fprintf(stderr, "CrashOrNot: no end after 60 s\n");
		_Exit(1);
	}
	return WIFSIGNALED(status) ? "crash" : "no crash";
}

static void KnownImages()
{
	VectorFile file("known_differences_images.txt");
	auto hex = [](const std::string& bytes) {
		std::string text;
		for (unsigned char byte : bytes) text += fmt::format("{:02x}", byte);
		return text;
	};
	{
		Section s(file, "4 bits and an odd width (D43)", Section::ALL);
		auto sprite = Import<ImageMgr>(images + "bmp/bit4_odd.bmp", "bmp")->GetSprite2D();
		// the end of the top row is read from behind the data
		s.Line("{}", hex(Pixels(*sprite, true).substr(sprite->Frame.w)));
	}
	{
		Section s(file, "32 bits without masks (D44)", Section::ALL);
		s.Line("{}", hex(Pixels(*Import<ImageMgr>(images + "bmp/bit32_plain.bmp", "bmp")->GetSprite2D(), false)));
	}
	{
		Section s(file, "a texture with a width of 6 (D48)", Section::ALL);
		s.Line("{}", hex(Pixels(*Import<ImageMgr>(images + "pvrz/narrow.pvrz", "pvrz")->GetSprite2D(), false)));
	}
	{
		// the pages are not in the search path yet
		Section s(file, "missing pages (D49)", Section::ALL);
		s.Line("mos {}", CrashOrNot([] { Import<ImageMgr>(images + "mos/pages.mos", "mos")->GetSprite2D(); }));
		s.Line("bam {}", CrashOrNot([] { GetImporter<AnimationMgr>(IE_BAM_CLASS_ID, OpenRepoFile(images + "bam/v2.bam"))->GetAnimationFactory("vectors"); }));
	}
	{
		Section s(file, "a pause of 70000 frames (D54)", Section::ALL);
		TestAnimation animation(SpritesOfSize(std::vector<Region>(7, Region(0, 0, 1, 1))), 5);
		animation.SetFrame(3);
		testCore.frozen = false;
		testClock = 1000;
		animation.NextFrame();
		testClock += 70000 * 200;
		animation.NextFrame();
		s.Line("{}", animation.frameIdx);
	}
}

static void ImageVectors()
{
	TempGame game;
	KnownImages();
	if (!gamedata->AddSource(RepoPath(images + "pages"), "pages", PLUGIN_RESOURCE_DIRECTORY)) exit(1);
	{
		VectorFile file("images.txt");
		Palettes(file);
		Blending(file);
		WrittenBmps(file);
		Images(file);
		UnusualImages(file);
		Tiles(file, "demo/override/ar0100.tis", 450);
		Tiles(file, "demo/override/ar0110.tis", 1271);
		Tiles(file, images + "tis/tiles.tis", 5);
		Tiles(file, images + "tis/bare.tis", 2);
		Tiles(file, images + "tis/ar2600n.tis", 8);
		for (const std::string& path : ImageFilesIn({ images + "unusual" }, ".tis")) Tiles(file, path, 3);
		const bool pages = core->HasFeature(GFFlags::HAS_EE_EFFECTS);
		core->SetFeature(GFFlags::HAS_EE_EFFECTS);
		Tiles(file, images + "tis/ar0100.tis", 3);
		if (!pages) core->ClearFeature(GFFlags::HAS_EE_EFFECTS);
		ColoredSprites(file);
	}
	VectorFile file("animations.txt");
	Bams(file);
	Playback(file);
	SwitchedOff(file);
	Areas(file);
}

#endif
