// SPDX-FileCopyrightText: 2026 Contributors to the GemRB project <https://gemrb.org>
//
// SPDX-License-Identifier: GPL-2.0-or-later

// The vectors of WS-06 (scenarios T203 and T204), a part of Vectors.cpp.
// The names of the fields are those of gemrb/tests/resources/formats/make.py.

#ifndef FORMAT_VECTORS_H
#define FORMAT_VECTORS_H

#include "ActorMgr.h"
#include "DialogMgr.h"
#include "EffectMgr.h"
#include "Item.h"
#include "ItemMgr.h"
#include "MapMgr.h"
#include "Projectile.h"
#include "ProjectileMgr.h"
#include "Spell.h"
#include "SpellMgr.h"
#include "Store.h"
#include "StoreMgr.h"
#include "TileMap.h"
#include "WorldMap.h"
#include "WorldMapMgr.h"

#include "GUI/Control.h"
#include "GUI/GUIFactory.h"
#include "GUI/GUIScriptInterface.h"
#include "GUI/Window.h"
#include "GUI/WindowManager.h"
#include "Plugins/TileMapMgr.h"
#include "Scriptable/Container.h"
#include "Scriptable/Door.h"
#include "Scriptable/InfoPoint.h"

// the overlays and polygons are only visible to the importer
#define private public
#include "../../gemrb/plugins/WEDImporter/WEDImporter.h"
#undef private

// GetStrings and FixIWD2DoorFlags are static, so the importers are compiled here once more, but not as plugins.
// They are hidden, or the plugins would use their classes.
#pragma GCC visibility push(hidden)
#define PLUGINDEF_H
#define GEMRB_PLUGIN(id, name)
#define PLUGIN_CLASS(id, name)
#define END_PLUGIN()
#include "../../gemrb/plugins/AREImporter/AREImporter.cpp"
#include "../../gemrb/plugins/DLGImporter/DLGImporter.cpp"
#pragma GCC visibility pop

// Private members, see GradientsAccess.
template<typename T, T MEMBER>
struct BeastsAccess {
	friend T Beasts() { return MEMBER; }
};
PluginHolder<DataFileMgr> Interface::* Beasts();
template struct BeastsAccess<PluginHolder<DataFileMgr> Interface::*, &Interface::INIbeasts>;

template<typename T, T MEMBER>
struct OverlaysAccess {
	friend T Overlays() { return MEMBER; }
};
using TileOverlays = std::vector<std::shared_ptr<TileOverlay>>;
TileOverlays TileMap::* Overlays();
template struct OverlaysAccess<TileOverlays TileMap::*, &TileMap::overlays>;

template<typename T, T MEMBER>
struct ItemTypesAccess {
	friend T ItemTypes() { return MEMBER; }
};
void (Interface::* ItemTypes())();
template struct ItemTypesAccess<void (Interface::*)(), &Interface::InitItemTypes>;

template<typename T, T MEMBER>
struct FontsAccess {
	friend T Fonts() { return MEMBER; }
};
void (Interface::* Fonts())();
template struct FontsAccess<void (Interface::*)(), &Interface::LoadFonts>;

struct SubViews : View {
	// The controls in the order of the file. A window has them in a view of its own.
	static std::vector<const Control*> Of(const Window& window)
	{
		std::vector<const Control*> controls;
		for (const View* content : window.*(&SubViews::subViews)) {
			for (const View* view : content->*(&SubViews::subViews)) {
				if (const auto control = dynamic_cast<const Control*>(view)) controls.insert(controls.begin(), control);
			}
		}
		return controls;
	}
};

[[noreturn]] static void Fail(int line)
{
	fprintf(stderr, "FormatVectors.h:%d failed\n", line);
	fflush(nullptr);
	_Exit(1);
}

static bool failed = false;

// Like InChild, but the others still run after a failure.
template<typename FN>
static void Child(const std::string& name, FN fn)
{
	fflush(nullptr);
	const pid_t child = fork();
	if (child == 0) {
		fn();
		fflush(nullptr);
		_Exit(0);
	}
	int status = 0;
	if (child < 0 || waitpid(child, &status, 0) != child || status != 0) {
		fprintf(stderr, "%s failed: %d\n", name.c_str(), status);
		failed = true;
	}
}

static const std::string formats = "gemrb/tests/resources/formats/";
static const std::string bg1Save = "gemrb/tests/resources/saves/0 - bg1/";

// The engine has none when it runs as a library.
static WindowManager& Manager()
{
	static const int display = VideoDriver->CreateDisplay(Size(800, 600), 32, false, "vectors", false);
	if (display != GEM_OK) Fail(__LINE__);
	static const bool fonts = ((core->*Fonts())(), true);
	(void) fonts;
	static WindowManager manager(VideoDriver, GetImporter<GUIFactory>(IE_CHU_CLASS_ID));
	return manager;
}

static std::string V(const Point& p)
{
	return Str(p);
}
static std::string V(ieStrRef ref)
{
	return fmt::format("{}", ieDword(ref));
}
template<size_t LEN, int (*CMP)(const char*, const char*, size_t)>
static std::string V(const FixedSizeString<LEN, CMP>& text)
{
	return text.c_str();
}
template<typename T>
static typename std::enable_if<std::is_integral<T>::value, std::string>::type V(T value)
{
	return fmt::format("{}", int64_t(value));
}
template<typename T>
static typename std::enable_if<std::is_enum<T>::value && !std::is_same<T, ieStrRef>::value, std::string>::type V(T value)
{
	return fmt::format("{}", int64_t(value));
}
static std::string Bytes(const void* data, size_t size)
{
	return Hex(std::string(static_cast<const char*>(data), size));
}

// Lines "field value" that begin with the place of the record.
struct Fields {
	Section& s;
	std::string at;

	template<typename T>
	const Fields& operator()(const std::string& name, const T& value) const
	{
		return Raw(name, V(value));
	}
	const Fields& Raw(const std::string& name, const std::string& value) const
	{
		s.Line("{}{}{}{}", at, name, value.empty() ? "" : " ", value);
		return *this;
	}
	template<typename T>
	const Fields& List(const std::string& name, const T& values) const
	{
		size_t i = 0;
		for (const auto& value : values) (*this)(fmt::format("{}.{}", name, i++), value);
		return *this;
	}
	Fields In(const std::string& name, size_t i) const { return { s, fmt::format("{}{}.{}.", at, name, i) }; }
};

static void DumpEffect(const Fields& f, const Effect& fx, bool v1)
{
	f("opcode", fx.Opcode)("target", fx.Target)("power", fx.Power)("parameter1", fx.Parameter1)("parameter2", fx.Parameter2)("timing", fx.TimingMode);
	if (v1) {
		f("resistance", fx.Resistance);
	} else {
		f("timing_high", fx.unknown2);
	}
	f("duration", fx.Duration)("probability_max", fx.ProbabilityRangeMax)("probability_min", fx.ProbabilityRangeMin);
	// the name of the variable is in the same place
	const bool variable = !v1 && (fx.IsVariable || fx.Opcode == 187);
	if (!variable) f("resource", fx.Resource);
	f("dice_thrown", fx.DiceThrown)("dice_sides", fx.DiceSides)("save_type", fx.SavingThrowType)("save_bonus", fx.SavingThrowBonus);
	f("is_variable", fx.IsVariable)("save_for_half", fx.IsSaveForHalfDamage);
	if (!v1) f("primary_type", fx.PrimaryType)("unknown", fx.JeremyIsAnIdiot);
	f("min_level", fx.MinAffectedLevel)("max_level", fx.MaxAffectedLevel);
	if (v1) return;
	f("resistance", fx.Resistance)("parameter3", fx.Parameter3)("parameter4", fx.Parameter4)("parameter5", fx.Parameter5)("parameter6", fx.Parameter6);
	if (!variable) f("resource2", fx.Resource2)("resource3", fx.Resource3);
	f("source", fx.Source)("position", fx.Pos)("source_type", fx.SourceType)("source_name", fx.SourceRef)("source_flags", fx.SourceFlags);
	f("projectile", fx.Projectile)("slot", fx.InventorySlot);
	if (variable) f("variable", fx.VariableName);
	f("caster_level", fx.CasterLevel)("secondary_type", fx.SecondaryType);
}

// Like Parse, for the importers that take a plain pointer.
template<typename T>
static PluginHolder<T> ParseRaw(SClass_ID type, const std::string& bytes)
{
	auto importer = MakePluginHolder<T>(type);
	if (!importer || !importer->Open(Memory(bytes).release())) Fail(__LINE__);
	return importer;
}

static std::string Patched(std::string bytes, size_t at, uint32_t value, int size = 4)
{
	return bytes.replace(at, size, Number(value, size));
}

static void Toggle(GFFlags flag, bool on)
{
	if (on) {
		core->SetFeature(flag);
	} else {
		core->ClearFeature(flag);
	}
}

static void Effects(VectorFile& file, bool ee)
{
	Toggle(GFFlags::HAS_EE_EFFECTS, ee);
	Section s(file, fmt::format("effects ee={}", int(ee)), Section::ALL);
	const auto dump = [&s](const std::string& title, const std::string& bytes, bool v1) {
		DumpEffect({ s, title + " " }, *ParseRaw<EffectMgr>(IE_EFF_CLASS_ID, bytes)->GetEffect(), v1);
	};
	for (const std::string& path : ImageFilesIn({ "gemrb/unhardcoded/iwd2", "gemrb/unhardcoded/pst", formats + "eff" }, ".eff")) {
		const std::string bytes = ReadAll(RepoPath(path));
		dump(path.substr(path.rfind('/') + 1), bytes, bytes.compare(0, 3, "EFF") != 0);
	}
	const std::string v1 = ReadAll(RepoPath(formats + "eff/v1.eff"));
	const std::string v2 = ReadAll(RepoPath(formats + "eff/v2.eff"));
	for (uint32_t type : { 0, 1, 0x800000, 0x2000000, 0x2800000, 0x2000011 }) {
		dump(fmt::format("v1 save {}", type), Patched(v1, 36, type), true);
		dump(fmt::format("v2 save {}", type), Patched(v2, 64, type), false);
	}
	for (int thrown : { 0, 5 }) {
		for (int sides : { 0, 6 }) dump(fmt::format("v1 dice {} {}", thrown, sides), Patched(Patched(v1, 28, thrown), 32, sides), true);
	}
	for (int opcode : { 187, 395, 396, 397, 398, 458, 459, 511 }) dump(fmt::format("v2 opcode {}", opcode), Patched(v2, 16, opcode), false);
}

static std::vector<std::string> GameDirs()
{
	std::vector<std::string> dirs = { "demo/override", "gemrb/override/bg2", "gemrb/override/bg2ee", "gemrb/override/pst" };
	for (const char* game : { "bg1", "bg2", "bg2ee", "bgee", "how", "iwd", "iwd2", "pst", "shared" }) dirs.push_back(std::string("gemrb/unhardcoded/") + game);
	return dirs;
}

static std::vector<std::string> FormatFiles(const std::string& extension)
{
	auto dirs = GameDirs();
	dirs.push_back(formats + extension);
	return ImageFilesIn(dirs, "." + extension);
}

// Without the fields that come from tables: proficiency, dialog, tooltip and exclusion.
static void Items(VectorFile& file, bool melee)
{
	Toggle(GFFlags::MELEEHEADER_USESPROJECTILE, melee);
	Section s(file, fmt::format("items melee={}", int(melee)), Section::ALL);
	for (const std::string& path : FormatFiles("itm")) {
		const auto importer = GetImporter<ItemMgr>(IE_ITM_CLASS_ID, OpenRepoFile(path));
		Item item;
		importer->GetItem(&item);
		const Fields f { s, path.substr(path.rfind('/') + 1) + " " };
		f("name", item.ItemName)("identified_name", item.ItemNameIdentified)("replacement", item.ReplacementItem)("flags", item.Flags)("kind", item.ItemType);
		f("usability", item.UsabilityBitmask).Raw("animation", std::string(item.AnimationType.begin(), strnlen(item.AnimationType.begin(), 2)));
		f("min_level", item.MinLevel)("unknown1", item.unknown1)("min_strength", item.MinStrength)("unknown2", item.unknown2);
		f("min_strength_bonus", item.MinStrengthBonus)("min_intelligence", item.MinIntelligence)("min_dexterity", item.MinDexterity)("min_wisdom", item.MinWisdom);
		for (int i = 0; i < 4; ++i) f(fmt::format("kits.{}", i), item.KitUsability >> (24 - 8 * i) & 0xff);
		f("min_constitution", item.MinConstitution)("min_charisma", item.MinCharisma)("unknown3", item.unknown3)("price", item.Price)("max_stack", item.MaxStackAmount);
		f("icon", item.ItemIcon)("lore", item.LoreToID)("ground_icon", item.GroundIcon)("weight", item.Weight)("description", item.ItemDesc);
		f("identified_description", item.ItemDescIdentified)("description_icon", item.DescriptionIcon)("enchantment", item.Enchantment)("wield_color", item.WieldColor);
		for (size_t i = 0; i < item.extHeaders.size(); ++i) {
			const ITMExtHeader& eh = item.extHeaders[i];
			const Fields a = f.In("abilities", i);
			a("kind", eh.AttackType)("id_required", eh.IDReq)("location", eh.Location)("alt_dice_sides", eh.AltDiceSides)("icon", eh.UseIcon)("target", eh.Target);
			a("target_count", eh.TargetNumber)("range", eh.Range)("alt_dice_thrown", eh.AltDiceThrown)("speed", eh.Speed)("alt_damage_bonus", eh.AltDamageBonus);
			a("thac0_bonus", eh.THAC0Bonus)("dice_sides", eh.DiceSides)("dice_thrown", eh.DiceThrown)("damage_bonus", eh.DamageBonus)("damage_type", eh.DamageType);
			a("charges", eh.Charges)("charge_depletion", eh.ChargeDepletion)("recharge_flags", eh.RechargeFlags)("projectile", eh.ProjectileAnimation);
			a.List("melee_animation", eh.MeleeAnimation)("ammunition", eh.ProjectileQualifier);
			for (size_t j = 0; j < eh.features.size(); ++j) DumpEffect(a.In("effects", j), *eh.features[j], true);
		}
		for (size_t j = 0; j < item.equipping_features.size(); ++j) DumpEffect(f.In("effects", j), *item.equipping_features[j], true);
	}
}

// Without the casting sound and the special spells, which come from tables.
static void Spells(VectorFile& file, bool iconHack)
{
	// With no splspec table, GetSpecialSpell returns -1 after the first lookup
	// and the importer treats every subsequent actor target as a dead target.
	UseGame("bg2");
	if (gamedata->GetSpecialSpell(ResRef()) != 0 || gamedata->GetSpecialSpells().empty()) Fail(__LINE__);
	Toggle(GFFlags::SPELLBOOKICONHACK, iconHack);
	Section s(file, fmt::format("spells icons={}", int(iconHack)));
	for (const std::string& path : FormatFiles("spl")) {
		const auto importer = MakePluginHolder<SpellMgr>(IE_SPL_CLASS_ID);
		if (!importer->Open(OpenRepoFile(path))) Fail(__LINE__);
		Spell spell;
		importer->GetSpell(&spell);
		const Fields f { s, path.substr(path.find('/') + 1) + " " };
		f("name", spell.SpellName)("identified_name", spell.SpellNameIdentified)("completion_sound", spell.CompletionSound)("flags", spell.Flags);
		f("kind", spell.SpellType)("exclusion_school", spell.ExclusionSchool)("priest_type", spell.PriestType)("casting_graphics", spell.CastingGraphics);
		f("unknown1", spell.unknown1)("primary_type", spell.PrimaryType)("secondary_type", spell.SecondaryType)("unknown2", spell.unknown2);
		f("unknown3", spell.unknown3)("unknown4", spell.unknown4)("level", spell.SpellLevel)("unknown5", spell.unknown5)("icon", spell.SpellbookIcon);
		f("unknown6", spell.unknown6)("unknown7", spell.unknown7)("unknown8", spell.unknown8)("unknown9", spell.unknown9)("description", spell.SpellDesc);
		f("identified_description", spell.SpellDescIdentified)("unknown10", spell.unknown10)("unknown11", spell.unknown11)("unknown12", spell.unknown12);
		f("time_per_level", spell.TimePerLevel)("time_constant", spell.TimeConstant).Raw("unknown13", Bytes(spell.unknown13, 14));
		for (size_t i = 0; i < spell.ext_headers.size(); ++i) {
			const SPLExtHeader& eh = spell.ext_headers[i];
			const Fields a = f.In("abilities", i);
			a("form", eh.SpellForm)("hostile", eh.Hostile)("location", eh.Location)("unknown", eh.unknown2)("icon", eh.memorisedIcon)("target", eh.Target);
			a("target_count", eh.TargetNumber)("range", eh.Range)("level", eh.RequiredLevel)("casting_time", eh.CastingTime)("dice_sides", eh.DiceSides);
			a("dice_thrown", eh.DiceThrown)("damage_bonus", eh.DamageBonus)("damage_type", eh.DamageType)("charges", eh.Charges);
			a("charge_depletion", eh.ChargeDepletion)("projectile", eh.ProjectileAnimation);
			for (size_t j = 0; j < eh.features.size(); ++j) DumpEffect(a.In("effects", j), eh.features[j], true);
		}
		for (size_t j = 0; j < spell.casting_features.size(); ++j) DumpEffect(f.In("effects", j), spell.casting_features[j], true);
	}
}

static void Projectiles(VectorFile& file)
{
	Section s(file, "projectiles");
	for (const std::string& path : FormatFiles("pro")) {
		const auto importer = MakePluginHolder<ProjectileMgr>(IE_PRO_CLASS_ID);
		if (!importer->Open(OpenRepoFile(path))) Fail(__LINE__);
		auto pro = std::make_unique<Projectile>();
		importer->GetProjectile(pro);
		const Fields f { s, path.substr(path.find('/') + 1) + " " };
		f("speed", pro->Speed)("flags", pro->SFlags)("firing_sound", pro->FiringSound)("arrival_sound", pro->ArrivalSound)("travel_vvc", pro->travelData.VVC);
		f("spark_color", pro->SparkColor)("ext_flags", pro->ExtFlags)("text", pro->StrRef);
		f("pulse", ieDword(pro->RGB.a) << 24 | pro->RGB.b << 16 | pro->RGB.g << 8 | pro->RGB.r)("color_speed", pro->ColorSpeed)("shake", pro->Shake);
		f("ids_value", pro->IDSValue)("ids_type", pro->IDSType)("ids_value2", pro->IDSValue2)("ids_type2", pro->IDSType2)("failure_spell", pro->failureSpell);
		f("success_spell", pro->successSpell)("travel_flags", pro->travelData.flags)("image", pro->BAMRes1)("shadow", pro->BAMRes2)("sequence", pro->Seq1);
		f("shadow_sequence", pro->Seq2)("light_z", pro->LightZ)("light_x", pro->LightX)("light_y", pro->LightY)("palette", pro->PaletteRes);
		f.Raw("gradients", Bytes(pro->Gradients, 7))("smoke_speed", pro->SmokeSpeed).Raw("smoke_gradients", Bytes(pro->SmokeGrad, 7))("aim", pro->Aim);
		f("smoke_animation", pro->SmokeAnimID).List("trail_images", pro->travelData.trailBAM).List("trail_speeds", pro->travelData.trailSpeed);
		if (!pro->Extension) continue;
		const ProjectileExtension& e = *pro->Extension;
		const Fields a { s, f.at + "area." };
		a("flags", e.AFlags)("trigger_radius", e.TriggerRadius)("explosion_radius", e.ExplosionRadius)("sound", e.SoundRes)("delay", e.Delay);
		a("fragment_animation", e.FragAnimID)("fragment_projectile", e.FragProjIdx)("explosion_count", e.ExplosionCount)("explosion_kind", e.ExplType);
		a("explosion_color", e.ExplColor)("explosion_projectile", e.ExplProjIdx)("vvc", e.VVCRes)("cone_width", e.ConeWidth)("spread", e.Spread);
		a("secondary", e.Secondary)("area_sound", e.AreaSound)("area_flags", e.APFlags)("dice_count", e.DiceCount)("dice_size", e.DiceSize)("tile", e.tileCoord);
	}
}

static void Walls(VectorFile& file, bool pst)
{
	Toggle(GFFlags::PST_STATE_FLAGS, pst);
	for (const std::string& path : { std::string("demo/override/ar0110.wed"), std::string("demo/override/AR0100.WED"), formats + "wed/walls.wed" }) {
		const std::string name = path.substr(path.rfind('/') + 1);
		Section s(file, fmt::format("walls pst={} {}", int(pst), name), name == "walls.wed" ? Section::ALL : 20);
		const auto importer = MakePluginHolder<TileMapMgr>(IE_WED_CLASS_ID);
		if (!importer->Open(OpenRepoFile(path))) Fail(__LINE__);
		auto wed = static_cast<WEDImporter*>(importer.get());
		const Fields f { s, "" };
		const TileMap* map = importer->GetTileMap(nullptr);
		if (!map) Fail(__LINE__);
		for (size_t i = 0; i < wed->overlays.size(); ++i) {
			const auto& overlay = wed->overlays[i];
			const Fields o = f.In("overlays", i);
			o("width", overlay.size.w)("height", overlay.size.h)("tileset", overlay.TilesetResRef)("unique_tiles", overlay.UniqueTileCount)("movement", overlay.MovementType);
			// overlays that no tile uses are not loaded
			if (!(map->*Overlays())[i]) continue;
			const auto& tiles = (map->*Overlays())[i]->tiles;
			for (size_t n = 0; n < tiles.size(); ++n) {
				const Animation* first = tiles[n].GetAnimation(0);
				o.Raw(fmt::format("tiles.{}", n), fmt::format("overlays {} speed {} frames {} secondary {}", tiles[n].om, first->fps, first->GetFrameCount(), int(bool(tiles[n].GetAnimation(1)))));
			}
		}
		const auto indexes = [&](const WallPolygonGroup& group) {
			std::string text;
			for (const auto& polygon : group) {
				text += fmt::format(" {}", std::find(wed->polygonTable.begin(), wed->polygonTable.end(), polygon) - wed->polygonTable.begin());
			}
			return text;
		};
		const std::string bytes = ReadAll(RepoPath(path));
		for (ieDword i = 0; i < wed->DoorsCount; ++i) {
			bool closed = false;
			const auto tiles = importer->GetDoorIndices(ResRef(bytes.substr(wed->DoorsOffset + 0x1A * i, 8).c_str()), closed);
			std::string text = fmt::format("closed {} tiles", int(closed));
			for (ieWord tile : tiles) text += fmt::format(" {}", tile);
			f.Raw(fmt::format("doors.{}", i), fmt::format("{} open{} shut{}", text, indexes(importer->OpenDoorPolygons()), indexes(importer->ClosedDoorPolygons())));
		}
		for (size_t i = 0; i < wed->polygonTable.size(); ++i) {
			const auto& polygon = wed->polygonTable[i];
			if (!polygon) {
				f.Raw(fmt::format("wall_polygons.{}", i), "none");
				continue;
			}
			std::string text = fmt::format("flags {} bounds {}", polygon->wallFlag, Str(polygon->BBox));
			if (polygon->wallFlag & WF_BASELINE) text += fmt::format(" base {} {}", Str(polygon->base0), Str(polygon->base1));
			for (const Point& p : polygon->vertices) text += " " + Str(p);
			f.Raw(fmt::format("wall_polygons.{}", i), text);
		}
		const auto groups = importer->GetWallGroups();
		for (size_t i = 0; i < groups.size(); ++i) f.Raw(fmt::format("wall_groups.{}", i), indexes(groups[i]));
	}
}

static void Dialogs(VectorFile& file, bool pause)
{
	Toggle(GFFlags::FORCE_DIALOGPAUSE, pause);
	Section s(file, fmt::format("dialogs pause={}", int(pause)), Section::ALL);
	for (const std::string& path : { std::string("demo/override/riddler.dlg"), formats + "dlg/bg2.dlg", formats + "dlg/plain.dlg" }) {
		const auto dialog = GetImporter<DialogMgr>(IE_DLG_CLASS_ID, OpenRepoFile(path))->GetDialog();
		if (!dialog) Fail(__LINE__);
		const Fields f { s, path.substr(path.rfind('/') + 1) + " " };
		f("flags", dialog->Flags).List("order", dialog->Order);
		for (size_t i = 0; i < dialog->initialStates.size(); ++i) {
			const auto& state = *dialog->initialStates[i];
			const Fields a = f.In("states", i);
			// a condition without triggers comes from a text that does not compile
			a("text", state.StrRef)("triggers", state.condition ? int(state.condition->triggers.size()) : -1);
			for (size_t n = 0; n < state.transitions.size(); ++n) {
				const Fields t = a.In("transitions", n);
				const auto& next = state.transitions[n];
				t("flags", next->Flags)("text", next->textStrRef)("journal", next->journalStrRef)("triggers", next->condition ? int(next->condition->triggers.size()) : -1);
				t("actions", next->actions.size())("dialog", next->Dialog)("state", next->stateIndex);
			}
		}
	}
}

static void Commands(VectorFile& file)
{
	Section s(file, "commands");
	const auto split = [&s](const std::string& text) {
		unsigned int count;
		std::string line;
		for (const std::string& command : GetStrings(text.c_str(), count)) line += " " + Hex(command.c_str());
		s.Line("{} ={}", Hex(text), line);
	};
	for (const char* text : {
		     "",
		     " ",
		     "True()",
		     "True()False()",
		     "True()\r\nFalse()\r\n",
		     "  True ( )\n\nFalse()",
		     "Global(\"a b\",\"GLOBAL\",1)",
		     "Global(\"a\r\n,\"GLOBAL\",1)\r\nTrue()",
		     "Global(\"a\",\r\n\"GLOBAL\",1)\r\nTrue()",
		     "SetGlobal(\"a\",\"GLOBAL\",1\r\nTrue()",
		     "True(",
		     "True",
		     "()",
		     "// Global(\"a\",\"GLOBAL\",1)\r\nTrue()",
		     "True()\r\n// False()\r\nFalse()",
		     "CheckStatGT(Protagonist,13.,INT)",
		     "A(\"Tankard\", \"TankardF\",1,0,0);\r\nSetGlobal(\"M\",\"GLOBAL\",10)",
		     "A();B()",
		     "Say(\"(\")Say(\")\")",
		     "Or(2) A(B(C)) !D()",
	     }) {
		split(text);
	}
	const std::vector<std::string> parts = { "True()", "!Global(\"a\",\"GLOBAL\",1)", " ", "\r\n", "\n", ";", "13.,", "\"", "(", ")", ",", "x", "Dead(\"b c\")" };
	Inputs in { 200 };
	for (int i = 0; i < 1000; ++i) split(Pick(in, parts, 0, 9));
}

static void Windows(VectorFile& file)
{
	Section s(file, "windows", Section::ALL);
	for (const std::string& path : FormatFiles("chu")) {
		const std::string bytes = ReadAll(RepoPath(path));
		const auto number = [&bytes](size_t at) { return ieDword(uint8_t(bytes[at]) | uint8_t(bytes[at + 1]) << 8 | uint8_t(bytes[at + 2]) << 16 | uint32_t(uint8_t(bytes[at + 3])) << 24); };
		for (ieDword i = 0; i < number(8); ++i) {
			const ieWord id = ieWord(number(number(16) + 0x1c * i));
			const std::string title = fmt::format("{} {}", path.substr(path.find('/') + 1), i);
			// C++ stops at a picture or font that the demo game does not have, so each window has its own process
			const auto print = [&] {
				const auto importer = GetImporter<GUIFactory>(IE_CHU_CLASS_ID, OpenRepoFile(path));
				importer->SetWindowManager(Manager());
				const Window* window = importer->GetWindow(id);
				if (!window) _exit(1);
				s.Line("{} id {} frame {}", title, id, Str(window->Frame()));
				for (const Control* control : SubViews::Of(*window)) {
					s.Line("{} control {} kind {} frame {}", title, control->ControlID, int(control->ControlType), Str(control->Frame()));
				}
				fflush(nullptr);
			};
			fflush(nullptr);
			if (std::string(CrashOrNot(print)) == "crash") s.Line("{} id {} crash", title, id);
			fflush(nullptr);
		}
	}
}

static void DoorFlags(VectorFile& file)
{
	Section s(file, "door flags of IWD2");
	const auto both = [&s](ieDword flags) { s.Line("{} {} {}", flags, FixIWD2DoorFlags(flags, false), FixIWD2DoorFlags(flags, true)); };
	both(0);
	for (int i = 0; i < 32; ++i) both(1U << i);
	Inputs in { 191 };
	for (int i = 0; i < 1000; ++i) both(ieDword(in.pick(0, 0xffff)) << 16 | ieDword(in.pick(0, 0xffff)));
}

// Pictures of other games that the demo game does not have.
static path_t pictures;

// The features and tables that change the files of saved games. The party keeps its creature of the demo game.
static void PlayAs(const std::string& game)
{
	const bool pst = game == "pst";
	const bool iwd2 = game == "iwd2";
	const bool iwd = game == "iwd" || iwd2;
	for (GFFlags flag : { GFFlags::AUTOMAP_INI, GFFlags::HAS_KAPUTZ, GFFlags::PST_STATE_FLAGS, GFFlags::NO_NEW_VARIABLES, GFFlags::REVERSE_DOOR }) Toggle(flag, pst);
	for (GFFlags flag : { GFFlags::SOUNDFOLDERS, GFFlags::IWD2_SCRIPTNAME, GFFlags::MAGICBIT, GFFlags::IMPLICIT_AREAANIM_BACKGROUND }) Toggle(flag, iwd);
	Toggle(GFFlags::HAS_SPELLLIST, iwd2);
	if (core->GetGame() && !core->GetGame()->GetPartySize(false)) core->GetGame()->JoinParty(actor, 0);
	UseGame(game == "bg" || game == "tob" ? "bg2" : game == "ee" ? "bg2ee" :
								       game);
	Toggle(GFFlags::RULES_3ED, iwd2);
	Toggle(GFFlags::HAS_EE_EFFECTS, game == "ee");
	Toggle(GFFlags::INFOPOINT_DIALOGS, game != "bg1");
	Toggle(GFFlags::IWD_MAP_DIMENSIONS, iwd);
	if (pst) core->*Beasts() = MakePluginHolder<DataFileMgr>(IE_INI_CLASS_ID);
	if (!gamedata->AddSource(pictures, "pictures", PLUGIN_RESOURCE_DIRECTORY)) Fail(__LINE__);
	// the characters and actors whose creature is not in the file
	if (!gamedata->AddSource(RepoPath(formats + "cre"), "creatures", PLUGIN_RESOURCE_DIRECTORY)) Fail(__LINE__);
	// the names of the spells of IWD2
	if (iwd2 && !gamedata->AddSource(RepoPath(formats + "tables"), "spell lists", PLUGIN_RESOURCE_DIRECTORY)) Fail(__LINE__);
	if (!gamedata->AddSource(RepoPath("demo/override"), "demo", PLUGIN_RESOURCE_CACHEDDIRECTORY)) Fail(__LINE__);
	if (!gamedata->ReadResRefTable(ResRef("defsound"), gamedata->defaultSounds)) Fail(__LINE__);
	// the slots of the inventory, and the kinds of spells
	(core->*ItemTypes())();
	Spellbook::ReleaseMemory();
	Spellbook::InitializeSpellbook();
}

static path_t Expected(const std::string& name)
{
	const path_t dir = outDir + "/../formats/expected";
	if (!MakeDirectories(dir)) Fail(__LINE__);
	return dir + "/" + name;
}

template<typename FN>
static void Save(const path_t& path, FN write)
{
	FileStream stream;
	if (!stream.Create(path)) Fail(__LINE__);
	write(&stream);
}

static Actor* LoadActor(const std::string& bytes)
{
	const auto importer = GetImporter<ActorMgr>(IE_CRE_CLASS_ID, Memory(bytes).release());
	Actor* loaded = importer ? importer->GetActor(0) : nullptr;
	if (!loaded) Fail(__LINE__);
	return loaded;
}

static void SaveActor(const path_t& path, const Actor* saved, bool chr)
{
	Save(path, [&](DataStream* stream) {
		const auto importer = GetImporter<ActorMgr>(IE_CRE_CLASS_ID);
		importer->GetStoredFileSize(saved);
		if (importer->PutActor(stream, saved, chr)) Fail(__LINE__);
	});
}

static Map* LoadArea(const std::string& bytes)
{
	const auto importer = GetImporter<MapMgr>(IE_ARE_CLASS_ID, Memory(bytes).release());
	Map* map = importer ? importer->GetMap("AR0100", true) : nullptr;
	if (!map) Fail(__LINE__);
	return map;
}

static void SaveArea(const path_t& path, Map* map)
{
	Save(path, [&](DataStream* stream) {
		const auto importer = GetImporter<MapMgr>(IE_ARE_CLASS_ID);
		importer->GetStoredFileSize(map);
		if (importer->PutArea(stream, map)) Fail(__LINE__);
	});
}

static void LoadGame(const std::string& bytes)
{
	const auto importer = GetImporter<SaveGameMgr>(IE_GAM_CLASS_ID, Memory(bytes).release());
	if (!importer) Fail(__LINE__);
	core->SetGame(importer->LoadGame(std::make_unique<Game>(), GAMVersion::GemRB));
}

static void SaveGameFile(const path_t& path)
{
	Save(path, [&](DataStream* stream) {
		const auto importer = GetImporter<SaveGameMgr>(IE_GAM_CLASS_ID);
		importer->GetStoredFileSize(core->GetGame());
		if (importer->PutGame(stream, core->GetGame())) Fail(__LINE__);
	});
}

// C++ reads tiles with 104 bytes, but writes 108. They are left out of the saved areas.
static std::string WithoutTiles(const std::string& bytes)
{
	return Patched(bytes, bytes.compare(4, 4, "V9.1") == 0 ? 0xc4 : 0xb4, 0);
}

static std::unique_ptr<Store> LoadStore(const std::string& bytes)
{
	auto store = std::make_unique<Store>();
	ParseRaw<StoreMgr>(IE_STO_CLASS_ID, bytes)->GetStore(store.get());
	return store;
}

static void SaveStore(const path_t& path, Store* store)
{
	Save(path, [&](DataStream* stream) {
		if (!MakePluginHolder<StoreMgr>(IE_STO_CLASS_ID)->PutStore(stream, store)) Fail(__LINE__);
	});
}

// The values of attacks() and kit().
static void Creatures(VectorFile& file)
{
	// where the version has its attacks and its kit
	const struct {
		std::string game;
		size_t attacks;
		size_t kit;
	} versions[] = { { "bg1", 0x53, 0x244 }, { "bg2", 0x53, 0x244 }, { "pst", 0x53, 0x244 }, { "iwd", 0x53, 0x244 }, { "iwd2", 0x51, 0x270 } };
	for (const auto& version : versions) {
		Child(fmt::format("creatures of {}", version.game), [&] {
			PlayAs(version.game);
			Section s(file, "attacks and kits of " + version.game, Section::ALL);
			const std::string bytes = ReadAll(RepoPath(formats + "cre/" + version.game + ".cre"));
			for (int attacks : { 0, 1, 2, 5, 6, 7, 8, 9, 10, 11, 12 }) {
				s.Line("attacks {} {}", attacks, LoadActor(Patched(bytes, version.attacks, attacks, 1))->BaseStats[IE_NUMBEROFATTACKS]);
			}
			for (uint32_t kit : { 0U, 1U, 0x4000U, 0x40010000U, 0x12345678U }) {
				s.Line("kit {} {}", kit, LoadActor(Patched(bytes, version.kit, kit))->BaseStats[IE_KIT]);
			}
		});
	}
}

static void SavedFiles()
{
	for (const std::string game : { "bg1", "bg2", "pst", "iwd", "iwd2" }) {
		Child(fmt::format("child {}", __LINE__), [&] {
			PlayAs(game);
			SaveActor(Expected(game + ".cre"), LoadActor(ReadAll(RepoPath(formats + "cre/" + game + ".cre"))), false);
		});
		Child(fmt::format("child {}", __LINE__), [&] {
			PlayAs(game);
			SaveActor(Expected(game + ".chr"), LoadActor(ReadAll(RepoPath(formats + "chr/" + game + ".chr"))), true);
		});
	}
	for (const std::string name : { "rabbit", "riddler", "protagon" }) {
		Child(fmt::format("child {}", __LINE__), [&] { SaveActor(Expected(name + ".cre"), LoadActor(ReadAll(RepoPath("demo/override/" + name + ".cre"))), false); });
	}
	for (const std::string game : { "bg", "pst", "iwd", "iwd2" }) {
		Child(fmt::format("child {}", __LINE__), [&] {
			PlayAs(game);
			SaveArea(Expected(game + ".are"), LoadArea(WithoutTiles(ReadAll(RepoPath(formats + "are/" + game + ".are")))));
		});
	}
	for (const std::string name : { "ar0100", "ar0110" }) {
		Child(fmt::format("child {}", __LINE__), [&] { SaveArea(Expected(name + ".are"), LoadArea(WithoutTiles(ReadAll(RepoPath("demo/override/" + name + ".are"))))); });
	}
	for (const std::string game : { "bg1", "bg2", "tob", "iwd", "ee", "iwd2", "pst" }) {
		Child(fmt::format("child {}", __LINE__), [&] {
			PlayAs(game);
			LoadGame(ReadAll(RepoPath(formats + "gam/" + game + ".gam")));
			// C++ counts the other characters of IWD2, but does not write them
			while (game == "iwd2" && core->GetGame()->GetNPCCount()) core->GetGame()->DelNPC(0);
			SaveGameFile(Expected(game + ".gam"));
		});
	}
	Child(fmt::format("child {}", __LINE__), [] {
		PlayAs("bg1");
		LoadGame(ReadAll(RepoPath(bg1Save + "baldur.gam")));
		SaveGameFile(Expected("baldur.gam"));
	});
	Child(fmt::format("child {}", __LINE__), [] {
		LoadGame(ReadAll(RepoPath("demo/override/gem-demo.gam")));
		SaveGameFile(Expected("gem-demo.gam"));
	});
	const std::string maps[][2] = { { "two", formats + "wmp/two.wmp" }, { "demo", "demo/override/worldmap.wmp" }, { "baldur", bg1Save + "worldmap.wmp" } };
	for (const auto& map : maps) {
		Child(fmt::format("child {}", __LINE__), [&] {
			if (!gamedata->AddSource(pictures, "pictures", PLUGIN_RESOURCE_DIRECTORY)) Fail(__LINE__);
			const auto importer = MakePluginHolder<WorldMapMgr>(IE_WMP_CLASS_ID);
			if (!importer->Open(OpenRepoFile(map[1]), nullptr)) Fail(__LINE__);
			const auto world = importer->GetWorldMapArray();
			Save(Expected(map[0] + ".wmp"), [&](DataStream* stream) {
				importer->GetStoredFileSize(world.get(), 0);
				if (importer->PutWorldMap(stream, nullptr, world.get())) Fail(__LINE__);
			});
		});
	}
}

static void Stores(VectorFile& file)
{
	Section s(file, "stores", Section::ALL);
	const auto save = [&s](const std::string& name, const std::string& bytes) {
		const auto store = LoadStore(bytes);
		for (size_t i = 0; i < store->items.size(); ++i) {
			const STOItem& item = *store->items[i];
			s.Line("{} {} {} {}", name, i, item.AmountInStock, item.InfiniteSupply);
		}
		SaveStore(Expected(name), store.get());
	};
	for (const std::string name : { "v0.sto", "v1.sto", "v11.sto", "v9.sto" }) save(name, ReadAll(RepoPath(formats + "sto/" + name)));
	TempGame game;
	SaveGameAREExtractor extractor;
	std::unique_ptr<FileStream> stream(FileStream::OpenFile(RepoPath(bg1Save + "baldur.sav")));
	MakePluginHolder<ArchiveImporter>(IE_SAV_CLASS_ID)->DecompressSaveGame(stream.get(), extractor);
	std::map<std::string, std::string> stores;
	DirectoryIterator dir(core->config.CachePath);
	do {
		std::string name = dir.GetName();
		StringToLower(name);
		if (name.size() > 4 && name.substr(name.size() - 4) == ".sto") stores[name] = ReadAll(dir.GetFullPath());
	} while (++dir);
	for (const auto& store : stores) save(store.first, store.second);
}

// What is left of the bytes of a file after C++ has loaded and saved it.
template<typename FN>
static std::string Again(FN save)
{
	TempGame game;
	save(game.dir + "/saved");
	return ReadAll(game.dir + "/saved");
}

static uint32_t At(const std::string& bytes, size_t at)
{
	uint32_t value;
	memcpy(&value, bytes.data() + at, 4);
	return value;
}

static void KnownFormats()
{
	VectorFile file("known_differences_formats.txt");
	const auto fixture = [](const std::string& name) { return ReadAll(RepoPath(formats + name)); };
	const auto items = [](const Actor* a) {
		int count = 0;
		for (int i = 0; i < a->inventory.GetSlotCount(); ++i) count += a->inventory.GetSlotItem(i) != nullptr;
		return count;
	};
	Child(fmt::format("child {}", __LINE__), [&] {
		Section s(file, "an item index outside of the table (D60)", Section::ALL);
		const std::string bytes = fixture("cre/bg2.cre");
		s.Line("items {}", items(LoadActor(bytes)));
		// the first of the three slots with an item
		s.Line("items {}", items(LoadActor(Patched(bytes, At(bytes, 0x2b8) + 12, 99, 2))));
	});
	Child(fmt::format("child {}", __LINE__), [&] {
		Section s(file, "a creature of version V0.0 (D61)", Section::ALL);
		Actor* before = LoadActor(fixture("cre/bg2.cre"));
		s.Line("strength {} class {} items {}", before->BaseStats[IE_STR], before->BaseStats[IE_CLASS], items(before));
		before->creVersion = CREVersion::GemRB;
		const std::string bytes = Again([&](const path_t& path) { SaveActor(path, before, false); });
		s.Line("{}", bytes.substr(0, 8));
		s.Line("read again: {}", CrashOrNot([&] { LoadActor(bytes); }));
	});
	Child(fmt::format("child {}", __LINE__), [&] {
		PlayAs("iwd2");
		Section s(file, "a door of IWD2 that is saved (D62)", Section::ALL);
		const auto door = [&s](const Map* map) {
			const Door* d = map->TMap->GetDoor(0);
			s.Line("{} {} {}", V(d->LinkedInfo), V(d->NameStrRef), V(d->GetDialog()));
		};
		Map* map = LoadArea(WithoutTiles(fixture("are/iwd2.are")));
		door(map);
		door(LoadArea(Again([&](const path_t& path) { SaveArea(path, map); })));
	});
	Child(fmt::format("child {}", __LINE__), [&] {
		Section s(file, "unknown bytes of a store (D63)", Section::ALL);
		const std::string bytes = fixture("sto/v9.sto");
		const auto store = LoadStore(bytes);
		s.Line("{}", Hex(bytes.substr(0x78, 36)));
		s.Line("{}", Hex(Again([&](const path_t& path) { SaveStore(path, store.get()); }).substr(0x78, 36)));
	});
	Child(fmt::format("child {}", __LINE__), [&] {
		Section s(file, "an effect that is saved (D64)", Section::ALL);
		const std::string bytes = fixture("eff/v2.eff");
		const auto fx = ParseRaw<EffectMgr>(IE_EFF_CLASS_ID, bytes)->GetEffect();
		const std::string saved = Again([&](const path_t& path) {
			Save(path, [&](DataStream* stream) { MakePluginHolder<EffectMgr>(IE_EFF_CLASS_ID)->PutEffectV2(stream, fx.get()); });
		});
		for (const std::string& effect : { bytes.substr(8), saved }) {
			s.Line("save for half {} levels {} {}", At(effect, 0x40) >> 16, At(effect, 0x4c), At(effect, 0x50));
		}
		const std::string creature = Patched(fixture("cre/bg1.cre"), At(fixture("cre/bg1.cre"), 0x2c4) + 44, 1, 2);
		const std::string again = Again([&](const path_t& path) { SaveActor(path, LoadActor(creature), false); });
		for (const std::string& cre : { creature, again }) {
			const uint32_t flags = At(cre, At(cre, 0x2c4) + 44);
			s.Line("version 1: is variable {} save for half {}", flags & 0xffff, flags >> 16);
		}
	});
	for (const std::string game : { "bg", "iwd" }) {
		Child(fmt::format("child {}", __LINE__), [&] {
			PlayAs(game);
			const std::string bytes = WithoutTiles(fixture("are/" + game + ".are"));
			const std::string saved = Again([&](const path_t& path) { SaveArea(path, LoadArea(bytes)); });
			if (game == "bg") {
				Section s(file, "trigger value of a region (D65)", Section::ALL);
				for (const std::string& area : { bytes, saved }) s.Line("{}", At(area, At(area, 0x5c) + 0x30));
			} else {
				Section s(file, "the last fields of a region of IWD", Section::ALL);
				for (const std::string& area : { bytes, saved }) s.Line("{}", Hex(area.substr(At(area, 0x5c) + 0xac, 24)));
			}
			if (game == "iwd") return;
			Section s(file, "start frames of an animation (D68)", Section::ALL);
			for (const std::string& area : { bytes, saved }) s.Line("{}", At(area, At(area, 0xb0) + 0x3c) & 0xffff);
		});
	}
	Child(fmt::format("child {}", __LINE__), [&] {
		PlayAs("iwd2");
		Section s(file, "unknown spells of IWD2 (D66)", Section::ALL);
		const std::string bytes = fixture("cre/iwd2.cre");
		const auto spells = [&s](const std::string& cre) {
			const Actor* a = LoadActor(cre);
			s.Line("innate {} song {}", a->spellbook.GetKnownSpellsCount(IE_IWD2_SPELL_INNATE, 0), a->spellbook.GetKnownSpellsCount(IE_IWD2_SPELL_SONG, 0));
		};
		spells(bytes);
		spells(Patched(bytes, At(bytes, 0x5fa), 999));
	});
	{
		Section s(file, "a command after a comment without brackets (D67)", Section::ALL);
		for (const char* text : { "// note\nTrue()", "True()\n// note\nFalse()\nTrue()" }) {
			unsigned int count;
			std::string line;
			for (const std::string& command : GetStrings(text, count)) line += fmt::format(" '{}'", command.c_str());
			s.Line("{}{}", count, line);
		}
	}
	Child(fmt::format("child {}", __LINE__), [&] {
		Section s(file, "an unknown kind of control (D69)", Section::ALL);
		const std::string bytes = fixture("chu/all.chu");
		const auto importer = GetImporter<GUIFactory>(IE_CHU_CLASS_ID, Memory(bytes).release());
		importer->SetWindowManager(Manager());
		const Window* window = importer->GetWindow(ieWord(At(bytes, 20 + 28)));
		s.Line("4 controls in the file, {} in the window", SubViews::Of(*window).size());
	});
	Child(fmt::format("child {}", __LINE__), [&] {
		PlayAs("bg");
		Section s(file, "two tiles of an area", Section::ALL);
		Map* map = LoadArea(fixture("are/bg.are"));
		const std::string saved = Again([&](const path_t& path) { SaveArea(path, map); });
		Map* again = LoadArea(saved);
		for (const Map* area : { map, again }) {
			for (int i = 0; i < 2; ++i) s.Line("{}", V(area->TMap->GetTile(i)->name));
		}
		s.Line("second tile offset {}", saved.find(V(map->TMap->GetTile(1)->name)) - At(saved, 0xb8));
	});
	for (const std::string game : { "pst", "iwd2" }) {
		Child(fmt::format("child {}", __LINE__), [&] {
			PlayAs(game);
			Section s(file, "the creature in a saved character of " + game, Section::ALL);
			const std::string saved = Again([&](const path_t& path) { SaveActor(path, LoadActor(fixture("chr/" + game + ".chr")), true); });
			s.Line("offset {} place {}", At(saved, 40), saved.find("CRE V"));
		});
	}
	Child(fmt::format("child {}", __LINE__), [&] {
		Section s(file, "capacity of a store of PST", Section::ALL);
		const std::string bytes = fixture("sto/v11.sto");
		const auto store = LoadStore(bytes);
		for (const std::string& sto : { bytes, Again([&](const path_t& path) { SaveStore(path, store.get()); }) }) s.Line("{}", At(sto, 0x20) >> 16);
	});
}

static void FormatVectors()
{
	TempGame game;
	pictures = game.Dir("pictures");
	WriteAll(pictures + "/worldmap.mos", ReadAll(RepoPath("demo/override/ar0110.mos")));
	WriteAll(pictures + "/flag1.bam", ReadAll(RepoPath("demo/override/carot.bam")));
	{
		VectorFile file("formats.txt");
		// the importers keep features in static variables, and saved games need values that nothing has changed
		for (const bool on : { false, true }) {
			Child(fmt::format("child {}", __LINE__), [&] {
				core->config.UseAsLibrary = false;
				Effects(file, on);
			});
			Child(fmt::format("child {}", __LINE__), [&] { Items(file, on); });
			Child(fmt::format("child {}", __LINE__), [&] { Spells(file, on); });
			Child(fmt::format("child {}", __LINE__), [&] { Walls(file, on); });
			Child(fmt::format("child {}", __LINE__), [&] { Dialogs(file, on); });
		}
		Child(fmt::format("child {}", __LINE__), [&] { Projectiles(file); });
		Commands(file);
		DoorFlags(file);
		Child(fmt::format("child {}", __LINE__), [&] { Windows(file); });
		Child(fmt::format("child {}", __LINE__), [&] { Stores(file); });
		Creatures(file);
	}
	KnownFormats();
	SavedFiles();
	if (failed) _Exit(1);
}

#endif
