// SPDX-FileCopyrightText: 2026 Contributors to the GemRB project <https://gemrb.org>
//
// SPDX-License-Identifier: GPL-2.0-or-later

// The vectors of WS-09 (scenario T427), a part of Vectors.cpp.
// The inputs must stay in step with the tests in blood/host.

#ifndef HOST_VECTORS_H
#define HOST_VECTORS_H

#include "Bitmap.h"
#include "FogRenderer.h"
#include "KeyMap.h"
#include "Light.h"
#include "Sprite2D.h"

#include "Video/Video.h"

#include <bitset>
#include <climits>

// EventMgr once more, with a clock and a window that the vectors set
struct FakeWindow {
	bool text = false;
	std::string calls;
	void CaptureMouse(bool on) { calls += on ? " capture" : " release"; }
	bool InTextInput() const { return text; }
	void StopTextInput()
	{
		text = false;
		calls += " stop";
	}
};
static tick_t hostClock = 0;
static FakeWindow fakeWindow;

#pragma push_macro("GEMRB_TRACE")
#undef GEMRB_TRACE
#undef EVENTMGR_H
#define GetMilliseconds() hostClock
#define VideoDriver       (&fakeWindow)
namespace TestEvents {
namespace GemRB {
using namespace ::GemRB;
}
	// the vectors reset the state of the buttons
	#define private public
	#include "GUI/EventMgr.cpp"
	#undef private
}
#undef VideoDriver
#undef GetMilliseconds
#pragma pop_macro("GEMRB_TRACE")

// FogRenderer once more, on a driver that writes down what it draws
struct FakeCanvas {
	std::vector<std::string> shapes;
	bool CanDrawRawGeometry() const { return true; }
	void BlitGameSprite(const Holder<Sprite2D>&, const Point&, BlitFlags) {}
	void BlitSprite(const Holder<Sprite2D>&, const Point&, const Region*, BlitFlags) {}
	void DrawRect(const Region& r, const Color& c, bool, BlitFlags flags = BlitFlags::NONE)
	{
		shapes.push_back(fmt::format("rect {},{},{},{} {} {:x}", r.x, r.y, r.w, r.h, c.a, uint32_t(flags)));
	}
	void DrawRawGeometry(const std::vector<float>& at, const std::vector<Color>& colors, BlitFlags)
	{
		std::string text = "fan";
		for (size_t i = 0; i < colors.size(); ++i) text += fmt::format(" {},{},{}", at[2 * i], at[2 * i + 1], colors[i].a);
		shapes.push_back(text);
	}
};
static FakeCanvas fakeCanvas;

#undef FOG_RENDERER_H
#define VideoDriver (&fakeCanvas)
#define FogRenderer TestFogRenderer
#define FogMapData  TestFogMapData
#define FogPoint    TestFogPoint
#include "FogRenderer.cpp"
#undef FogPoint
#undef FogMapData
#undef FogRenderer
#undef VideoDriver

// the SDL2 driver once more, which writes down its events
struct FakeManager {
	std::string seen;
	explicit operator bool() const { return true; }
	bool operator!() const { return false; }
	FakeManager* operator->() { return this; }
	void DispatchEvent(Event&& e);
};
static FakeManager fakeManager;

#undef GEMRB_PLUGIN
#undef PLUGIN_DRIVER
#undef END_PLUGIN
#undef PLUGINDEF_H
#define PLUGINDEF_H
#define GEMRB_PLUGIN(id, desc)
#define PLUGIN_DRIVER(cls, name)
#define END_PLUGIN()
// its X11 headers define names like None, and no window is opened here
#include <SDL.h>
#define SDL_syswm_h_
struct SDL_SysWMinfo {
	int subsystem;
};
static constexpr int SDL_SYSWM_KMSDRM = 1;
static bool SDL_GetWindowWMInfo(SDL_Window*, SDL_SysWMinfo*) { return false; }
#define EvntManager       fakeManager
#define GetMilliseconds() hostClock
#define private           public
#include "../../gemrb/plugins/SDLVideo/SDLVideo.h"
#include "../../gemrb/plugins/SDLVideo/SDL20Video.h"
#undef private
#include "../../gemrb/plugins/SDLVideo/DPadSoftKeyboard.cpp"
#include "../../gemrb/plugins/SDLVideo/GamepadControl.cpp"
#include "../../gemrb/plugins/SDLVideo/SDLSurfaceSprite2D.cpp"
#include "../../gemrb/plugins/SDLVideo/SDLVideo.cpp"
#include "../../gemrb/plugins/SDLVideo/SDL20Video.cpp"
#undef GetMilliseconds
#undef EvntManager
#undef END_PLUGIN
#undef PLUGIN_DRIVER
#undef GEMRB_PLUGIN

struct TestDriver : SDL20VideoDriver {
	TestDriver() { screenSize = Size(640, 480); }
	using SDL20VideoDriver::ProcessEvent;
	using SDLVideoDriver::gamepadControl;
};

namespace TE = TestEvents::GemRB;

template<typename EVENT>
static std::string EventLine(const EVENT& e)
{
	std::string text = fmt::format("{} {}", int(e.type), e.mod);
	const auto mask = EVENT::EventMaskFromType(e.type);
	if (mask & EVENT::AllMouseMask) {
		text += fmt::format(" {},{} {},{} {} {} {}", e.mouse.x, e.mouse.y, e.mouse.deltaX, e.mouse.deltaY, e.mouse.buttonStates, e.mouse.button, e.mouse.repeats);
	} else if (mask & EVENT::AllKeyMask) {
		text += fmt::format(" {} {} {}", e.keyboard.keycode, e.keyboard.character, e.keyboard.repeats);
	} else if (mask & EVENT::AllTouchMask) {
		text += fmt::format(" {},{} {},{} {} {}", e.touch.x, e.touch.y, e.touch.deltaX, e.touch.deltaY, e.touch.numFingers, e.touch.repeats);
	} else if (mask & (EVENT::ControllerButtonUpMask | EVENT::ControllerButtonDownMask)) {
		text += fmt::format(" {} {}", e.controller.button, e.controller.repeats);
	} else if (e.type == EVENT::TextInput) {
		text += " '" + MBStringFromString(e.text.text) + "'";
	}
	return text;
}

void FakeManager::DispatchEvent(Event&& e)
{
	seen += " " + EventLine(e);
}

static void HostEvents(VectorFile& file)
{
	Section s(file, "events");
	Inputs in { 901 };
	std::string seen;
	TE::EventMgr manager;
	const auto monitor = TE::EventMgr::RegisterEventMonitor([&](const TE::Event& e) {
		seen += " " + EventLine(e);
		return true;
	});
	hostClock = 10000;
	Point at(100, 100);
	for (int i = 0; i < 2000; ++i) {
		static const int steps[] = { 0, 30, 249, 250, 251, 400 };
		hostClock += steps[in.pick(0, 5)];
		at += in.point(4);
		if (in.pick(0, 9) == 0) at = Point { in.pick(0, 639), in.pick(0, 479) };
		if (in.pick(0, 9) == 0) fakeWindow.text = true;
		if (in.pick(0, 19) == 0) TE::EventMgr::TouchInputEnabled = !TE::EventMgr::TouchInputEnabled;
		const int mod = in.pick(0, 7);
		const bool down = in.pick(0, 1);
		const int button = 1 << in.pick(0, 2);
		const int key = in.pick(0, 1) ? in.pick('a', 'c') : in.pick(0x81, 0x91);
		TE::Event e;
		switch (in.pick(0, 7)) {
			case 0: e = TE::EventMgr::CreateMouseMotionEvent(at, mod); break;
			case 1:
			case 2: e = TE::EventMgr::CreateMouseBtnEvent(at, button, down, mod); break;
			case 3: e = TE::EventMgr::CreateMouseWheelEvent(in.point(3), mod); break;
			case 4: e = TE::EventMgr::CreateKeyEvent(key, down, mod); break;
			case 5:
				{
					TE::TouchEvent::Finger fingers[FINGER_MAX] = {};
					const int count = in.pick(1, 3);
					for (int f = 0; f < count; ++f) {
						fingers[f].id = f + 1;
						fingers[f].x = at.x + f * 10;
						fingers[f].y = at.y - f * 7;
						fingers[f].deltaX = in.pick(-5, 5);
						fingers[f].deltaY = in.pick(-5, 5);
					}
					e = TE::EventMgr::CreateTouchEvent(fingers, count, down);
					if (in.pick(0, 1)) e = TE::EventMgr::CreateTouchGesture(e.touch, 0, 0);
					break;
				}
			case 6: e = TE::EventMgr::CreateTextEvent(down ? "ab" : ""); break;
			// Y has a bit of its own in C++ too, see D130
			default: e = TE::EventMgr::CreateControllerButtonEvent(TE::CONTROLLER_BUTTON_Y, down); break;
		}
		seen.clear();
		fakeWindow.calls.clear();
		manager.DispatchEvent(std::move(e));
		const Point mouse = TE::EventMgr::MousePos();
		s.Line("{} |{} |{} | {},{} {} {} {}", i, seen, fakeWindow.calls, mouse.x, mouse.y, int(TE::EventMgr::MouseDown()),
		       int(TE::EventMgr::ModState(1)), int(TE::EventMgr::NumFingersDown()));
	}
	TE::EventMgr::UnRegisterEventMonitor(monitor);
	TE::EventMgr::TouchInputEnabled = false;
	fakeWindow.text = false;
}

static void HostInput(VectorFile& file)
{
	core->config.GamepadSupport = true;
	// never deleted, because that would close the video system
	TestDriver& driver = *new TestDriver;
	const auto send = [&](Section& s, const std::string& name, const SDL_Event& event) {
		fakeManager.seen.clear();
		driver.ProcessEvent(event);
		s.Line("{} |{}", name, fakeManager.seen);
	};
	SDL_StopTextInput();
	SDL_SetClipboardText("");
	{
		Section s(file, "input", Section::ALL);
		std::vector<int> keys;
		for (int key = 0; key < 128; ++key) keys.push_back(key);
		// all keys without a character, from Caps Lock to the right GUI key
		for (int code = SDL_SCANCODE_CAPSLOCK; code <= SDL_SCANCODE_RGUI; ++code) keys.push_back(code | SDLK_SCANCODE_MASK);
		for (const int mod : { int(KMOD_NONE), int(KMOD_NUM), int(KMOD_LSHIFT) | int(KMOD_RALT), int(KMOD_RCTRL) }) {
			for (const bool text : { false, true }) {
				if (text) SDL_StartTextInput();
				else SDL_StopTextInput();
				SDL_SetModState(SDL_Keymod(mod));
				for (const int key : keys) {
					for (const uint32_t type : { SDL_KEYDOWN, SDL_KEYUP }) {
						SDL_Event e {};
						e.type = type;
						e.key.keysym.sym = key;
						const bool digit = mod == KMOD_NUM && type == SDL_KEYDOWN && key >= SDLK_KP_1 && key <= SDLK_KP_9;
						// Blood keeps them apart from the characters, see D135
						if ((key & SDLK_SCANCODE_MASK) && !digit && TranslateKeycode(key) == key) continue;
						send(s, fmt::format("key {} {} {} {}", key, mod, int(text), int(type == SDL_KEYDOWN)), e);
					}
				}
			}
		}
		SDL_StopTextInput();
		SDL_SetModState(KMOD_NONE);
		for (int button = 1; button <= 5; ++button) {
			for (const uint32_t type : { SDL_MOUSEBUTTONDOWN, SDL_MOUSEBUTTONUP }) {
				for (const uint32_t which : { uint32_t(0), SDL_TOUCH_MOUSEID }) {
					SDL_Event e {};
					e.type = type;
					e.button.which = which;
					e.button.button = button;
					e.button.x = 12;
					e.button.y = 34;
					send(s, fmt::format("button {} {} {}", button, int(type == SDL_MOUSEBUTTONDOWN), int(which != 0)), e);
				}
			}
		}
		s.Line("scroll speed {}", core->GetMouseScrollSpeed());
		for (const int mod : { int(KMOD_NONE), int(KMOD_LSHIFT) }) {
			SDL_SetModState(SDL_Keymod(mod));
			// from the third one on, the wheel counts pixels
			for (const Point& p : { Point(0, 1), Point(1, -1), Point(3, 0), Point(-1, 1) }) {
				SDL_Event e {};
				e.type = SDL_MOUSEWHEEL;
				e.wheel.x = p.x;
				e.wheel.y = p.y;
				send(s, fmt::format("wheel {} {}", Str(p), mod), e);
			}
		}
		SDL_SetModState(KMOD_NONE);
		for (const uint32_t type : { SDL_FINGERDOWN, SDL_FINGERUP }) {
			SDL_Event e {};
			e.type = type;
			e.tfinger.fingerId = 7;
			e.tfinger.x = 0.25F;
			e.tfinger.y = 0.5F;
			e.tfinger.dx = 0.125F;
			e.tfinger.dy = -0.25F;
			send(s, fmt::format("finger {}", int(type == SDL_FINGERDOWN)), e);
		}
		for (int button = 0; button < 15; ++button) {
			for (const uint32_t type : { SDL_CONTROLLERBUTTONDOWN, SDL_CONTROLLERBUTTONUP }) {
				SDL_Event e {};
				e.type = type;
				e.cbutton.button = button;
				send(s, fmt::format("controller {} {}", button, int(type == SDL_CONTROLLERBUTTONDOWN)), e);
			}
		}
	}
	{
		Section s(file, "soft keyboard");
		driver.StartTextInput();
		Inputs in { 906 };
		for (int i = 0; i < 500; ++i) {
			// from the left shoulder to the right button of the DPad
			SDL_Event e {};
			e.type = SDL_CONTROLLERBUTTONDOWN;
			e.cbutton.button = in.pick(SDL_CONTROLLER_BUTTON_LEFTSHOULDER, SDL_CONTROLLER_BUTTON_DPAD_RIGHT);
			send(s, fmt::format("{} {}", i, e.cbutton.button), e);
		}
		driver.StopTextInput();
	}
	Section s(file, "sticks");
	Inputs in { 907 };
	hostClock = 0;
	for (int i = 0; i < 1000; ++i) {
		if (i % 50 == 0) {
			const int speed = in.pick(1, 20);
			const int accel = in.pick(80, 120);
			const int left = in.pick(0, 10000);
			driver.gamepadControl.ConfigurePointer(speed, accel, left, in.pick(0, 10000));
			// a held stick can turn around with a new dead zone, see D138
			for (int axis = 0; axis < 4; ++axis) driver.gamepadControl.HandleAxisEvent(axis, 0);
		}
		if (in.pick(0, 1)) {
			const int axis = in.pick(0, 3);
			driver.gamepadControl.HandleAxisEvent(axis, in.pick(0, 3) ? in.pick(-32767, 32767) : 0);
		}
		hostClock += in.pick(0, 100);
		// a stick at rest has no event in Blood, see D132
		const bool rests = !driver.gamepadControl.xAxisLValue && !driver.gamepadControl.yAxisLValue;
		fakeManager.seen.clear();
		driver.ProcessAxisMotion();
		std::string seen = fakeManager.seen;
		if (rests) seen.erase(0, EventLine(EventMgr::CreateMouseMotionEvent(Point(driver.gamepadControl.xAxisFloatPos, driver.gamepadControl.yAxisFloatPos))).size() + 1);
		s.Line("{} |{}", i, seen);
	}
}

static void HostFog(VectorFile& file)
{
	Section s(file, "fog");
	Inputs in { 908 };
	TestFogRenderer renderer;
	for (int i = 0; i < 60; ++i) {
		const int large = in.pick(0, 1);
		// braces, because the order of arguments in parentheses is not fixed
		const Size cells { in.pick(3, 14), in.pick(3, 12) };
		const Size map { (cells.w - large) * 32 - in.pick(0, 31), (cells.h - large) * 32 - in.pick(0, 31) };
		const Point at = in.point(150);
		const Region vp(at, Size { in.pick(1, 400), in.pick(1, 300) });
		Bitmap explored(cells);
		Bitmap visible(cells);
		const int unexplored = in.pick(1, 6);
		for (int c = 0; c < cells.w * cells.h; ++c) {
			explored[c] = in.pick(0, unexplored) != 0;
			visible[c] = in.pick(0, 2) != 0;
		}
		fakeCanvas.shapes.clear();
		renderer.DrawFog(TestFogMapData(i % 10 == 8 ? nullptr : &explored, i % 10 == 9 ? nullptr : &visible, vp, map, cells, large));
		s.Line("fog {} {}", i, fakeCanvas.shapes.size());
		for (const std::string& shape : fakeCanvas.shapes) s.Line("{}", shape);
	}
}

static void HostKeys(VectorFile& file, const std::string& title, const std::string& dir)
{
	Section s(file, title, Section::ALL);
	core->config.GamePath = RepoPath(dir);
	KeyMap map;
	s.Line("loaded {}", int(map.InitializeKeyMap("keymap.ini", "keymap")));
	const auto line = [&](const std::string& name) {
		const KeyMap::Function* f = map.LookupFunction(name);
		if (f) s.Line("{} = {} {} {} {}", name, f->moduleName, f->function, f->group, f->key);
	};
	for (char c = 32; c < 127; ++c) line(std::string(1, c));
	for (const char* name : { "return_to_game", "map", "inventory", "journal", "options", "character_record", "unmappable_1", "turn_undead", "cast_spell",
				  "nothing_in_the_table", "use_item", "battle_song", "quick" }) line(name);
}

static void Pixels(Section& s, const std::string& name, const VideoBufferPtr& buffer, const Size& size)
{
	const Holder<Sprite2D> shot = VideoDriver->GetScreenshot(Region(Point(), size), buffer);
	for (int y = 0; y < size.h; ++y) {
		std::string row;
		for (int x = 0; x < size.w; ++x) {
			const Color c = shot->GetPixel(Point(x, y));
			row += fmt::format("{:02x}{:02x}{:02x}", c.r, c.g, c.b);
		}
		s.Line("{} {}", name, row);
	}
}

static Holder<Sprite2D> HostSprite(Inputs in, bool indexed, const Region& frame)
{
	const int count = frame.w * frame.h;
	if (indexed) {
		Palette::Colors colors;
		for (Color& c : colors) {
			c.r = in.pick(0, 255);
			c.g = in.pick(0, 255);
			c.b = in.pick(0, 255);
			c.a = 255;
		}
		uint8_t* px = static_cast<uint8_t*>(malloc(count));
		for (int i = 0; i < count; ++i) px[i] = in.pick(0, 3) ? in.pick(1, 255) : 0;
		return VideoDriver->CreateSprite(frame, px, PixelFormat::Paletted8Bit(MakeHolder<Palette>(colors.begin(), colors.end()), true, 0));
	}
	uint32_t* px = static_cast<uint32_t*>(malloc(count * 4));
	for (int i = 0; i < count; ++i) {
		const int r = in.pick(0, 255);
		const int g = in.pick(0, 255);
		const int b = in.pick(0, 255);
		static const int alphas[] = { 0, 1, 128, 254, 255 };
		px[i] = uint32_t(alphas[in.pick(0, 4)]) << 24 | r << 16 | g << 8 | b;
	}
	return VideoDriver->CreateSprite(frame, px, PixelFormat::ARGB32Bit());
}

// an opaque surface of random rectangles, one per pixel
static VideoBufferPtr HostBackground(const Size& size)
{
	const VideoBufferPtr buffer = VideoDriver->CreateBuffer(Region(Point(), size), Video::BufferFormat::DISPLAY_ALPHA);
	VideoDriver->PushDrawingBuffer(buffer);
	VideoDriver->SetScreenClip(nullptr);
	Inputs in { 902 };
	for (int y = 0; y < size.h; ++y) {
		for (int x = 0; x < size.w; ++x) {
			const int r = in.pick(0, 255);
			const int g = in.pick(0, 255);
			VideoDriver->DrawRect(Region(x, y, 1, 1), Color(r, g, in.pick(0, 255), 255), true);
		}
	}
	return buffer;
}

static void OpenDisplay()
{
	// the engine opens none as a library
	if (VideoDriver->CreateDisplay(Size(640, 480), 32, false, "vectors", false) != GEM_OK) exit(1);
}

static void HostBlits(VectorFile& file)
{
	OpenDisplay();
	Section s(file, "blits", Section::ALL);
	const Size size(8, 8);
	const Color tint(200, 100, 50, 90);
	using BF = BlitFlags;
	const std::vector<BlitFlags> flags {
		BF::NONE, BF::BLENDED, BF::HALFTRANS, BF::ADD, BF::MOD, BF::MUL, BF::COLOR_MOD, BF::ALPHA_MOD | BF::BLENDED,
		BF::COLOR_MOD | BF::BLENDED, BF::COLOR_MOD | BF::ALPHA_MOD | BF::BLENDED, BF::HALFTRANS | BF::BLENDED,
		BF::GREY | BF::BLENDED, BF::SEPIA | BF::BLENDED, BF::GREY | BF::COLOR_MOD | BF::BLENDED, BF::SEPIA | BF::HALFTRANS | BF::BLENDED
	};
	for (const bool indexed : { true, false }) {
		const Holder<Sprite2D> sprite = HostSprite(Inputs { 903 }, indexed, Region(0, 0, size.w, size.h));
		for (const BlitFlags f : flags) {
			// grey and sepia only exist in the shaders for these sprites
			if (!indexed && (f & (BF::GREY | BF::SEPIA))) continue;
			const VideoBufferPtr buffer = HostBackground(size);
			VideoDriver->BlitGameSprite(sprite, Point(), f, tint);
			Pixels(s, fmt::format("{} {:x}", indexed ? "indexed" : "rgba", uint32_t(f)), buffer, size);
		}
	}
	Section clips(file, "clipping", Section::ALL);
	const Holder<Sprite2D> sprite = HostSprite(Inputs { 904 }, true, Region(2, 1, 5, 4));
	for (const BlitFlags mirror : { BF::NONE, BF::MIRRORX, BF::MIRRORY, BF::MIRRORX | BF::MIRRORY }) {
		for (const Point& p : { Point(3, 3), Point(0, 0), Point(8, 7), Point(-1, 4), Point(4, 9), Point(-9, 3) }) {
			const VideoBufferPtr buffer = HostBackground(size);
			const Region clip(1, 2, 6, 5);
			VideoDriver->SetScreenClip(&clip);
			sprite->renderFlags = p.x == 3 ? BF::MIRRORX : BF::NONE;
			VideoDriver->BlitGameSprite(sprite, p, mirror | BF::BLENDED, tint);
			VideoDriver->SetScreenClip(nullptr);
			Pixels(clips, fmt::format("{:x} {}", uint32_t(mirror), Str(p)), buffer, size);
		}
	}
}

static void HostShapes(VectorFile& file)
{
	OpenDisplay();
	Section s(file, "shapes", Section::ALL);
	const Size size(24, 20);
	const Region clip(2, 1, 20, 17);
	const Color color(220, 40, 90, 150);
	const auto draw = [&](const std::string& name, const std::function<void(BlitFlags)>& fn) {
		for (const BlitFlags f : { BlitFlags::NONE, BlitFlags::BLENDED, BlitFlags::HALFTRANS | BlitFlags::BLENDED, BlitFlags::MOD }) {
			const VideoBufferPtr buffer = HostBackground(size);
			VideoDriver->SetScreenClip(&clip);
			fn(f);
			VideoDriver->SetScreenClip(nullptr);
			Pixels(s, fmt::format("{} {:x}", name, uint32_t(f)), buffer, size);
		}
	};
	draw("filled", [&](BlitFlags f) { VideoDriver->DrawRect(Region(-3, 4, 12, 30), color, true, f); });
	draw("rect", [&](BlitFlags f) { VideoDriver->DrawRect(Region(4, 3, 12, 30), color, false, f); });
	draw("point", [&](BlitFlags f) { VideoDriver->DrawPoint(BasePoint(5, 6), color, f); });
	for (const Point& to : { Point(20, 10), Point(15, 18), Point(5, 19), Point(0, 12), Point(1, 8), Point(4, 0), Point(14, 1), Point(30, 5), Point(10, 10) }) {
		draw(fmt::format("line {}", Str(to)), [&](BlitFlags f) { VideoDriver->DrawLine(BasePoint(10, 9), to, color, f); });
	}
	const Gem_Polygon polygon({ Point(3, 2), Point(20, 6), Point(12, 9), Point(17, 18), Point(5, 14) });
	draw("polygon", [&](BlitFlags f) { VideoDriver->DrawPolygon(&polygon, Point(3, 2), color, false, f); });
	draw("filled polygon", [&](BlitFlags f) { VideoDriver->DrawPolygon(&polygon, Point(3, 2), color, true, f); });
	draw("circle", [&](BlitFlags f) { VideoDriver->DrawCircle(Point(11, 9), 7, color, f); });
	draw("ellipse", [&](BlitFlags f) { VideoDriver->DrawEllipse(Region(1, 3, 20, 11), color, f); });

	Section t(file, "triangles", Section::ALL);
	const Size cell(32, 32);
	for (int i = 0; i < 4; ++i) {
		const VideoBufferPtr buffer = HostBackground(cell);
		// the driver draws triangles on the target of the last call
		VideoDriver->DrawPoint(BasePoint(0, 0), ColorBlack);
		Inputs in { uint64_t(910 + i) };
		std::vector<float> at;
		std::vector<Color> colors;
		const Point corners[] = { Point(0, 0), Point(32, 0), Point(32, 32), Point(0, 32) };
		int alphas[5];
		for (int& a : alphas) a = in.pick(0, 2) * 127;
		for (int side = 0; side < 4; ++side) {
			const int next = (side + 1) % 4;
			for (const Point& p : { Point(16, 16), corners[side], corners[next] }) {
				at.push_back(p.x);
				at.push_back(p.y);
			}
			for (const int a : { alphas[4], alphas[side], alphas[next] }) colors.emplace_back(0, 0, 0, a);
		}
		VideoDriver->DrawRawGeometry(at, colors, BlitFlags::BLENDED);
		Pixels(t, fmt::format("{}", i), buffer, cell);
	}
}

static void HostEffects(VectorFile& file)
{
	Section lights(file, "lights", Section::ALL);
	// equal sides are different in Blood, see D139
	for (const Size& size : { Size(7, 5), Size(64, 48), Size(48, 64), Size(500, 400) }) {
		for (const int intensity : { 0, 128, 255 }) {
			const Holder<Sprite2D> light = CreateLight(size, intensity);
			uint64_t hash = FNV_START;
			for (int y = 0; y < size.h; ++y) {
				for (int x = 0; x < size.w; ++x) hash = Fnv(hash, fmt::format("{:08x}", light->GetPixel(Point(x, y)).Packed()));
			}
			lights.Line("{}x{} {} {},{} {:016x}", size.w, size.h, intensity, light->Frame.x, light->Frame.y, hash);
		}
	}
	Section small(file, "scaling down", Section::ALL);
	for (const bool indexed : { true, false }) {
		const Holder<Sprite2D> sprite = HostSprite(Inputs { 905 }, indexed, Region(7, -4, 13, 11));
		for (const int ratio : { 1, 2, 3, 5 }) {
			const Holder<Sprite2D> scaled = VideoDriver->SpriteScaleDown(sprite, ratio);
			std::string row;
			for (int y = 0; y < scaled->Frame.h; ++y) {
				for (int x = 0; x < scaled->Frame.w; ++x) row += fmt::format("{:08x}", scaled->GetPixel(Point(x, y)).Packed());
			}
			small.Line("{} {} {} {}", int(indexed), ratio, Str(scaled->Frame), row);
		}
	}
}

static void KnownHost()
{
	VectorFile file("known_differences_host.txt");
	{
		Section s(file, "D130 controller buttons", Section::ALL);
		TE::EventMgr manager;
		// left over from the random events
		TE::EventMgr::controllerButtonStates = 0;
		for (const auto button : { TE::CONTROLLER_BUTTON_A, TE::CONTROLLER_BUTTON_X, TE::CONTROLLER_BUTTON_Y }) {
			manager.DispatchEvent(TE::EventMgr::CreateControllerButtonEvent(button, true));
			s.Line("{} held {} {} {}", int(button), int(TE::EventMgr::ControllerButtonState(TE::CONTROLLER_BUTTON_A)),
			       int(TE::EventMgr::ControllerButtonState(TE::CONTROLLER_BUTTON_B)), int(TE::EventMgr::ControllerButtonState(TE::CONTROLLER_BUTTON_X)));
			manager.DispatchEvent(TE::EventMgr::CreateControllerButtonEvent(button, false));
		}
	}
	{
		Section s(file, "D131 repeats", Section::ALL);
		TE::EventMgr manager;
		int repeats = 0;
		const auto monitor = TE::EventMgr::RegisterEventMonitor([&](const TE::Event& e) {
			repeats = e.keyboard.repeats;
			return true;
		});
		for (int i = 1; i <= 257; ++i) {
			hostClock += 30;
			manager.DispatchEvent(TE::EventMgr::CreateKeyEvent('z', true));
			if (i >= 255) s.Line("{} {}", i, repeats);
		}
		TE::EventMgr::UnRegisterEventMonitor(monitor);
	}
	InChild([&] {
		Section s(file, "D135 keys without a character", Section::ALL);
		TestDriver& driver = *new TestDriver;
		SDL_StopTextInput();
		SDL_SetModState(KMOD_NONE);
		for (const int key : { SDLK_CAPSLOCK, SDLK_KP_0 }) {
			SDL_Event e {};
			e.type = SDL_KEYDOWN;
			e.key.keysym.sym = key;
			fakeManager.seen.clear();
			driver.ProcessEvent(e);
			s.Line("{}{}", SDL_GetKeyName(key), fakeManager.seen);
		}
	});
	InChild([&] {
		Section s(file, "D132 stick at rest", Section::ALL);
		TestDriver& driver = *new TestDriver;
		driver.gamepadControl.SetGamepadPosition(50, 60);
		for (int i = 0; i < 2; ++i) {
			fakeManager.seen.clear();
			driver.ProcessAxisMotion();
			s.Line("{} events", fakeManager.seen.empty() ? 0 : 1);
		}
	});
	InChild([&] {
		Section s(file, "D138 dead zone above a held stick", Section::ALL);
		TestDriver& driver = *new TestDriver;
		driver.gamepadControl.SetGamepadPosition(320, 240);
		driver.gamepadControl.lastAxisMovementTime = hostClock;
		for (const int zone : { 2000, 5000 }) {
			driver.gamepadControl.ConfigurePointer(10, 100, zone, zone);
			// the stick is held to the right since the first round
			if (zone == 2000) driver.gamepadControl.HandleAxisEvent(SDL_CONTROLLER_AXIS_LEFTX, 4000);
			hostClock += 100;
			fakeManager.seen.clear();
			driver.ProcessAxisMotion();
			s.Line("{}{}", zone, fakeManager.seen);
		}
	});
	{
		// as in CreateLight, whose pixels would be written there
		Section s(file, "D133 smallest light", Section::ALL);
		int farthest = 0;
		for (const auto& p : PlotEllipse(Region(0, 0, 1, 1))) farthest = std::max(farthest, p.x);
		s.Line("{}", farthest);
	}
	{
		Section s(file, "D134 large lights", Section::ALL);
		const Holder<Sprite2D> light = CreateLight(Size(1200, 900), 255);
		std::string row;
		for (int x = 600; x < 1200; x += 50) row += fmt::format(" {}", light->GetPixel(Point(x, 450)).a);
		s.Line("{}", row);
	}
	{
		Section s(file, "D139 lights with equal sides", Section::ALL);
		for (const int side : { 12, 200 }) {
			const Holder<Sprite2D> light = CreateLight(Size(side, side), 255);
			std::string row;
			std::string column;
			for (int i = 0; i < side; i += side / 10) {
				row += fmt::format(" {}", light->GetPixel(Point(i, side / 2)).a);
				column += fmt::format(" {}", light->GetPixel(Point(side / 2, i)).a);
			}
			s.Line("{} |{} |{}", side, row, column);
		}
	}
}

static void HostVectors()
{
	VectorFile file("host.txt");
	HostEvents(file);
	InChild([&] { HostKeys(file, "keys of the demo", "demo"); });
	InChild([&] { HostKeys(file, "keys of the fixture", "gemrb/tests/resources/host"); });
	InChild([&] { HostInput(file); });
	InChild([&] { HostFog(file); });
	InChild([&] { HostBlits(file); });
	InChild([&] { HostShapes(file); });
	InChild([&] { HostEffects(file); });
	KnownHost();
}

#endif
