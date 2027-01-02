// SPDX-FileCopyrightText: 2026 Contributors to the GemRB project <https://gemrb.org>
//
// SPDX-License-Identifier: GPL-2.0-or-later

// The vectors of saved games (WS-14). WorldVectors.h includes this file.
//
// The files that C++ saves go unpacked to gemrb/tests/resources/world/saved/<folder>, and the section has a line "name size hash" for each. What only has a line is no file.
// The functions of the engine write them, in the order of DoSaveGame: GetStoredFileSize first, as it sets the places.
// As in all sections, UseAsLibrary is off, the clock stands still, and there are no random colors (see check_random_colors in the tests).

#ifndef WORLD_VECTORS_SAVES_H
#define WORLD_VECTORS_SAVES_H

OPEN(DialogOf, &Scriptable::Dialog, ResRef Scriptable::*);

static void Committed(Section& s, const std::string& folder, const std::string& name, const std::string& bytes)
{
	const path_t dir = outDir + "/../world/saved/" + folder;
	if (!MakeDirectories(dir)) Fail(__LINE__);
	WriteAll(dir + "/" + name, bytes);
	s.Line("{} {}", name, SizeAndHash(bytes));
}

static std::string SavedActor(const Actor* who, bool chr = false)
{
	const path_t path = core->config.CachePath + "/saved";
	SaveActor(path, who, chr);
	return ReadAll(path);
}

static std::string CreatureFile(const std::string& game, const std::string& kind)
{
	return ReadAll(RepoPath(formats + kind + "/" + game + "." + kind));
}

// ---- creatures (T840 to T842) ----

// formats/cre/<game>.cre and the creature of formats/chr/<game>.chr, loaded and saved at once.
static void SavedCreatures(VectorFile& file, const std::string& game, uint64_t seed)
{
	GameWorld(game, seed);
	Section s(file, "saved creatures of " + game, Section::ALL);
	for (const std::string kind : { "cre", "chr" }) Committed(s, "creatures_" + game, kind + ".cre", SavedActor(LoadActor(CreatureFile(game, kind))));
}

static ieDword AnyNumber(Inputs& in)
{
	const ieDword high = in.pick(0, 0xffff);
	return high << 16 | ieDword(in.pick(0, 0xffff));
}

// The creature of a file without scripts, dialog, things, spells and effects
static Actor* Bare(const std::string& bytes)
{
	Actor* who = LoadActor(bytes);
	DropScripts(who);
	who->*Get(DialogOf()) = ResRef();
	for (auto& slot : who->inventory.*Get(SlotsOf())) slot = nullptr;
	Forget(who);
	who->fxqueue = EffectQueue();
	who->fxqueue.SetOwner(who);
	return who;
}

// The name is W and pick(0,999), then the hours and the three charges are pick(0,0xffff), and the flags a number.
static CREItem* AnyItem(Inputs& in)
{
	auto item = new CREItem;
	item->ItemResRef = ResRef(fmt::format("W{}", in.pick(0, 999)));
	item->Expired = ieWord(in.pick(0, 0xffff));
	for (auto& usage : item->Usages) usage = ieWord(in.pick(0, 0xffff));
	item->Flags = AnyNumber(in);
	return item;
}

// For each book: the levels pick(0,3), in IWD2 pick(7,9) and 1 for those without levels. For each level: slots pick(0,4), slots with bonus pick(0,4), known spells pick(0,3), memorized ones pick(0,3).
// A known spell is pick(0,6) of a name for its book, and 5 and 6 are in no list of IWD2. A memorized one is a pick(0,6) too, and usable by pick(0,1).
static void FillBooks(Inputs& in, Actor* who, bool iwd2)
{
	Forget(who);
	for (int type = 0; type < who->spellbook.GetTypes(); ++type) {
		const bool hasLevels = !iwd2 || type < IE_IWD2_SPELL_INNATE;
		const int levels = !hasLevels ? 1 : iwd2 ? in.pick(7, 9) : in.pick(0, 3);
		const std::string letters = !iwd2 ? "SPEL" : type == IE_IWD2_SPELL_INNATE ? "INNA" : type == IE_IWD2_SPELL_SONG ? "SONG" : type == IE_IWD2_SPELL_SHAPE ? "SHAP" : "SPLL";
		const auto name = [&] { return ResRef(fmt::format("{}0{}", letters, in.pick(0, 6))); };
		for (int level = 0; level < levels; ++level) {
			CRESpellMemorization* page = who->spellbook.GetSpellMemorization(type, level);
			page->SlotCount = ieWord(in.pick(0, 4));
			page->SlotCountWithBonus = ieWord(in.pick(0, 4));
			for (int count = in.pick(0, 3); count > 0; --count) {
				auto spell = MakeHolder<CREKnownSpell>();
				spell->SpellResRef = name();
				spell->Level = ieWord(level);
				spell->Type = ieWord(type);
				page->knownSpells.push_back(spell);
			}
			for (int count = in.pick(0, 3); count > 0; --count) {
				auto spell = MakeHolder<CREMemorizedSpell>();
				spell->SpellResRef = name();
				spell->Flags = ieDword(in.pick(0, 1));
				page->memorizedSpells.push_back(spell);
			}
		}
	}
}

// A bare one with the class 3 on level 5, IE_LEVELCLERIC 5 in IWD2, all other levels 0, and the wisdom 10, modified 18, with books
static Actor* Priest(Inputs& in, const std::string& bytes, bool iwd2)
{
	Actor* who = Bare(bytes);
	NoLevels(who);
	Put(who, { { IE_CLASS, 3 }, { IE_LEVEL, 5 }, { IE_LEVELCLERIC, iwd2 ? 5 : 0 }, { IE_WIS, 18 } });
	who->BaseStats[IE_WIS] = 10;
	FillBooks(in, who, iwd2);
	return who;
}

// Every field is drawn, in the order of this function.
static std::unique_ptr<Effect> AnyEffect(Inputs& in, ieWord timing)
{
	auto fx = std::make_unique<Effect>();
	fx->TimingMode = timing;
	fx->Opcode = in.pick(1, 180);
	for (ieDword* field : { &fx->Target, &fx->Power, &fx->Parameter1, &fx->Parameter2, &fx->Resistance, &fx->Duration, &fx->DiceThrown, &fx->DiceSides, &fx->SavingThrowBonus, &fx->PrimaryType, &fx->JeremyIsAnIdiot,
				&fx->MinAffectedLevel, &fx->MaxAffectedLevel, &fx->Parameter3, &fx->Parameter4, &fx->Parameter5, &fx->Parameter6, &fx->SourceType, &fx->SourceFlags, &fx->Projectile, &fx->CasterLevel, &fx->FirstApply, &fx->SecondaryType }) {
		*field = AnyNumber(in);
	}
	for (ieWord* field : { &fx->unknown2, &fx->ProbabilityRangeMax, &fx->ProbabilityRangeMin, &fx->IsSaveForHalfDamage }) *field = ieWord(in.pick(0, 0xffff));
	// none of the two bits that the importer changes, each of them, or both
	const int bits = in.pick(0, 3);
	fx->SavingThrowType = (AnyNumber(in) & ~(SF_IGNORE_DIFFICULTY | SF_LIMIT_EFFECT_STACKING)) | (bits & 1 ? SF_IGNORE_DIFFICULTY : 0) | (bits & 2 ? SF_LIMIT_EFFECT_STACKING : 0);
	fx->InventorySlot = in.pick(-1, 50);
	for (int* field : { &fx->Source.x, &fx->Source.y, &fx->Pos.x, &fx->Pos.y }) *field = in.pick(-1, 5000);
	fx->SourceRef = ResRef(fmt::format("From{}", in.pick(0, 999)));
	fx->IsVariable = ieWord(in.pick(0, 1));
	fx->Resource = ResRef(fmt::format("Res{}", in.pick(0, 999)));
	// with the mark for a variable, the names of an effect are one text
	if (fx->IsVariable) return fx;
	fx->Resource2 = ResRef(fmt::format("Two{}", in.pick(0, 999)));
	fx->Resource3 = ResRef(fmt::format("Three{}", in.pick(0, 999)));
	return fx;
}

// An effect that waits to store a local variable
static std::unique_ptr<Effect> Waiting(const char* name, ieDword value, ieWord timing)
{
	auto fx = std::make_unique<Effect>();
	fx->Opcode = 187;
	fx->TimingMode = timing;
	fx->Parameter1 = value;
	fx->VariableName = ieVariable(name);
	return fx;
}

static int WordAt(const std::string& bytes, size_t at)
{
	return uint8_t(bytes[at]) | uint8_t(bytes[at + 1]) << 8;
}

// What the file says about its effects: their version and number
static std::string EffectsCounted(const Actor* who, const std::string& bytes)
{
	size_t header = 0x2d4;
	if (who->creVersion == CREVersion::V1_2) header = 0x378;
	if (who->creVersion == CREVersion::V2_2) header = 0x62e;
	if (who->creVersion == CREVersion::V9_0) header = 0x33c;
	return fmt::format("version {} count {}", int(bytes[0x33]), At(bytes, header - 12));
}

// A bare creature with or without the local variable Mine = 5, and this effect. The line has the version of the effects and their number in the header, the size by GetStoredFileSize that an area or a game gives to the creature, and the size and hash.
static std::string WaitingLine(Section& s, const std::string& source, const char* title, bool has, std::unique_ptr<Effect> fx)
{
	Actor* who = Bare(source);
	if (has) who->locals["Mine"] = 5;
	who->fxqueue.AddEffect(std::move(fx));
	const std::string bytes = SavedActor(who);
	s.Line("{} {} stored {} {}", title, EffectsCounted(who, bytes), GetImporter<ActorMgr>(IE_CRE_CLASS_ID)->GetStoredFileSize(who), SizeAndHash(bytes));
	return bytes;
}

// Three more slots for the first levels with the wisdom 18
static const char* const priestTable = "0\n 1 2 3 4 5 6 7 8 9\n18 3 2 1 0 0 0 0 0 0\n";

// Inputs and seed 8706 to 8710. Each actor is formats/cre/<game>.cre, and "bare" is without its scripts, dialog, things, spells and effects. In this order:
// changed.cre: natural armor class pick(-0x8000,0x7fff), THAC0 pick(-128,127), then for each stat its base value, any number, and its modified one, pick(0,1). The low byte of IE_CLASS is 200 and its high bit 0, which is no class of players.
//   Then for each slot but that of the fist pick(0,3), where 0 is none, and its item. The flags of the first item are all bits. The weapon 2 is equipped with its ability 1.
// cespenar.cre: a bare one with the name Cespenar and an item with all flags in the last slot. The quiver -21 is equipped.
// bare.cre
// books.cre: a priest. Then lines for the same one with the classes 2 and 11.
// effects.cre: a bare one with an effect for each timing 0 to 11, 0x1000 and 10 once more. The first one with 10 ends with the next tick, and so is not saved.
// variable.cre: a bare one with an effect of the timing 1 and the local variable Mine = 5.
// Lines of WaitingLine for an effect with the opcode 187 and the timing 2 that stores mine = 5, for one that stores OTHER without the variable, and for the opcode 187 with the timing 1 and the resource PICT.
// "attacks n byte": IE_NUMBEROFATTACKS and what is in the file.
// "malus": a bare one of class 1 and level 5 with the constitution 3 and 0 hit points: those in the file, those of the actor made from it, and both once more.
// "dead": the hit points in the file of a bare one of class 2, level 7 and constitution 18 with 40 hit points, alive and dead.
// member.cre: a member with WSWORD and WDAGGER in both hands, class 2, level 7, constitution 18, two stars for both, and 40 of 60 hit points, after a refresh. "base hit points and attacks". Then the member that is made of this file, after the same.
static void ChangedCreatures(VectorFile& file, const std::string& game, uint64_t seed)
{
	Map* map = GameWorld(game, seed, { { "wspatck.2da", Table(starsTable) }, { "mxsplwis.2da", Table(priestTable) } });
	Section s(file, "saved creatures that changed in " + game, Section::ALL);
	const std::string folder = "changed_" + game;
	const std::string source = CreatureFile(game, "cre");
	const bool iwd2 = game == "iwd2";
	Inputs in { seed };
	{
		Actor* who = LoadActor(source);
		who->AC.SetNatural(in.pick(-0x8000, 0x7fff));
		who->ToHit.SetBase(in.pick(-128, 127));
		for (size_t i = 0; i < who->BaseStats.size(); ++i) {
			who->BaseStats[i] = AnyNumber(in);
			who->Modified[i] = in.pick(0, 1);
		}
		who->BaseStats[IE_CLASS] = (who->BaseStats[IE_CLASS] & 0x7fffff00) | 200;
		auto& slots = who->inventory.*Get(SlotsOf());
		bool first = true;
		for (size_t i = 0; i < slots.size(); ++i) {
			if (int(i) == Inventory::GetFistSlot()) continue;
			slots[i] = in.pick(0, 3) ? AnyItem(in) : nullptr;
			if (!slots[i] || !first) continue;
			slots[i]->Flags = 0xffffffff;
			first = false;
		}
		who->inventory.SetEquipped(2, 1);
		Committed(s, folder, "changed.cre", SavedActor(who));
	}
	{
		Actor* who = Bare(source);
		who->SetName(u"Cespenar", 0);
		CREItem* item = AnyItem(in);
		item->Flags = 0xffffffff;
		(who->inventory.*Get(SlotsOf())).back() = item;
		who->inventory.SetEquipped(-21, 0);
		Committed(s, folder, "cespenar.cre", SavedActor(who));
	}
	Committed(s, folder, "bare.cre", SavedActor(Bare(source)));
	{
		Actor* who = Priest(in, source, iwd2);
		Committed(s, folder, "books.cre", SavedActor(who));
		for (const int type : { 2, 11 }) {
			Put(who, { { IE_CLASS, type } });
			s.Line("books class {} {}", type, SizeAndHash(SavedActor(who)));
		}
	}
	{
		Actor* who = Bare(source);
		const ieDword now = core->GetGame()->GameTime;
		bool first = true;
		for (const int timing : { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 0x1000, 10 }) {
			auto fx = AnyEffect(in, ieWord(timing));
			if (timing == 10) fx->Duration = now + (first ? 1 : 2);
			if (timing == 10) first = false;
			who->fxqueue.AddEffect(std::move(fx));
		}
		Committed(s, folder, "effects.cre", SavedActor(who));
	}
	{
		Actor* who = Bare(source);
		who->fxqueue.AddEffect(AnyEffect(in, 1));
		who->locals["Mine"] = 5;
		Committed(s, folder, "variable.cre", SavedActor(who));
	}
	{
		WaitingLine(s, source, "the same variable", true, Waiting("mine", 5, 2));
		WaitingLine(s, source, "no variable", false, Waiting("OTHER", 7, 2));
		auto picture = Waiting("", 0, 1);
		picture->Resource = ResRef("PICT");
		WaitingLine(s, source, "a resource", false, std::move(picture));
	}
	{
		Actor* who = Bare(source);
		for (const int attacks : { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 255 }) {
			who->BaseStats[IE_NUMBEROFATTACKS] = attacks;
			s.Line("attacks {} {}", attacks, int(uint8_t(SavedActor(who)[iwd2 ? 0x51 : 0x53])));
		}
	}
	const auto person = [&](Actor* who, int type, int level, int constitution, int points) {
		NoLevels(who);
		Put(who, { { IE_CLASS, type }, { IE_KIT, iwd2 ? 0 : 0x4000 }, { IE_LEVEL, level }, { IE_CON, constitution }, { IE_HITPOINTS, points }, { IE_MAXHITPOINTS, 60 }, { IE_SPECIFIC, 0 }, { IE_STATE_ID, 0 } });
		if (iwd2) Put(who, { { IE_CLASSLEVELSUM, level } });
	};
	{
		Actor* who = Bare(source);
		person(who, 1, 5, 3, 0);
		std::string text;
		for (int i = 0; i < 3; ++i) {
			const std::string bytes = SavedActor(who);
			who = LoadActor(bytes);
			text += fmt::format(" {} {}", WordAt(bytes, 0x24), int(who->BaseStats[IE_HITPOINTS]));
		}
		s.Line("malus{}", text);
	}
	{
		Actor* who = Bare(source);
		person(who, 2, 7, 18, 40);
		const int alive = WordAt(SavedActor(who), 0x24);
		who->BaseStats[IE_STATE_ID] = STATE_DEAD;
		s.Line("dead {} {}", alive, WordAt(SavedActor(who), 0x24));
	}
	{
		const auto ready = [&](Actor* who) {
			person(who, 2, 7, 18, 40);
			Put(who, { { 90, 2 }, { 96, 2 } });
			WearAndHold(who, "w0:wsword s0:wdagger", "w0");
			who->RefreshEffects();
		};
		Actor* who = AddMember(map, Point(600, 900));
		ready(who);
		const std::string bytes = SavedActor(who);
		s.Line("member {} {}", int(who->BaseStats[IE_HITPOINTS]), int(who->BaseStats[IE_NUMBEROFATTACKS]));
		Committed(s, folder, "member.cre", bytes);
		Actor* again = LoadActor(bytes);
		DropScripts(again);
		s.Line("loaded {} {}", int(again->BaseStats[IE_HITPOINTS]), int(again->BaseStats[IE_NUMBEROFATTACKS]));
		map->AddActor(again, true);
		again->SetPosition(Point(640, 900), false);
		core->GetGame()->JoinParty(again, JP_JOIN);
		again->RefreshEffects();
		s.Line("member again {} {} {}", int(again->BaseStats[IE_HITPOINTS]), int(again->BaseStats[IE_NUMBEROFATTACKS]), SizeAndHash(SavedActor(again)));
	}
}

// Inputs 8708: the priest of formats/cre/iwd.cre in the game how, whose files do not have the slots for the wisdom.
static void BooksOfHow(VectorFile& file)
{
	GameWorld("how", 8708, { { "mxsplwis.2da", Table(priestTable) } });
	Section s(file, "books of a saved creature in how", Section::ALL);
	Inputs in { 8708 };
	s.Line("books {}", SizeAndHash(SavedActor(Priest(in, CreatureFile("iwd", "cre"), false))));
}

// ---- characters (T843) ----

// Inputs 8711. formats/chr/<game>.chr with other buttons: for each quick weapon its slot and ability, pick(0,0xffff); for each quick spell the name "Spwi" and pick(0,999), and its kind pick(0,2): a book pick(0,10), 0xff or 0xfe; slots and abilities of the
// quick items; the nine buttons pick(0,255). The sounds are in the folder Female_Fighter with the set FIGHTER, and the settings are pick(0,5). The name is longer than the field and has a letter outside of ASCII.
// The first line is the encoding of the game. Then the character, and a line for the same one with the local variable Mine = 5: the version of the effects and their number, and the place and size that the header gives to the creature.
static void ExportedCharacters(VectorFile& file, const std::string& game)
{
	GameWorld(game, 8711);
	Section s(file, "exported characters of " + game, Section::ALL);
	s.Line("encoding {}", core->TLKEncoding.encoding);
	Inputs in { 8711 };
	Actor* who = LoadActor(CreatureFile(game, "chr"));
	PCStatsStruct& stats = *who->PCStats;
	const auto word = [&in] { return ieWord(in.pick(0, 0xffff)); };
	for (auto& slot : stats.QuickWeaponSlots) slot = word();
	for (auto& header : stats.QuickWeaponHeaders) header = word();
	for (size_t i = 0; i < stats.QuickSpells.size(); ++i) {
		stats.QuickSpells[i] = ResRef(fmt::format("Spwi{}", in.pick(0, 999)));
		const int kind = in.pick(0, 2);
		stats.QuickSpellBookType[i] = ieByte(kind == 0 ? in.pick(0, 10) : kind == 1 ? 0xff : 0xfe);
	}
	for (auto& slot : stats.QuickItemSlots) slot = word();
	for (auto& header : stats.QuickItemHeaders) header = word();
	for (int i = 3; i < GUIBT_COUNT; ++i) stats.QSlots[i] = ieByte(in.pick(0, 255));
	stats.SoundFolder = u"Female_Fighter";
	stats.SoundSet = ResRef("FIGHTER");
	for (auto& setting : stats.ExtraSettings) setting = in.pick(0, 5);
	who->SetName(u"Zo\u00eb with a name that is too long for the file", 0);
	Committed(s, "characters_" + game, "exported.chr", SavedActor(who, true));
	who->locals["Mine"] = 5;
	const std::string bytes = SavedActor(who, true);
	// the place in the header is wrong in PST and IWD2
	s.Line("with a variable {} header {} {} size {}", EffectsCounted(who, bytes.substr(bytes.find("CRE V"))), At(bytes, 0x28), At(bytes, 0x2c), SizeAndHash(bytes));
}

// D1203. The effect stores OTHER = 7 (waiting.cre) or MINE = 6, and the variable Mine = 5 is there. The header has one effect less than the file.
static void KnownWaiting(VectorFile& file, const std::string& game)
{
	GameWorld(game, 8706);
	Section s(file, fmt::format("a variable beside an effect that stores another one in {} (D1203)", game), Section::ALL);
	const std::string source = CreatureFile(game, "cre");
	Committed(s, "changed_" + game, "waiting.cre", WaitingLine(s, source, "another variable", true, Waiting("OTHER", 7, 2)));
	WaitingLine(s, source, "another value", true, Waiting("MINE", 6, 2));
}

// ---- areas (T844 to T847) ----

static std::string SavedArea(Map* map)
{
	const path_t path = core->config.CachePath + "/saved.are";
	SaveArea(path, map);
	return ReadAll(path);
}

// formats/are has one file for BG1 and BG2
static std::string AreaFile(const std::string& game)
{
	return ReadAll(RepoPath(formats + "are/" + (game == "bg1" || game == "bg2" ? "bg" : game) + ".are"));
}

// The engine of the game for an area of formats/are. IWD2 has the one of the demo with its features, as in FixtureArea: with its own files C++ divides by 0 while it loads the creature.
static void AreaWorld(const std::string& game, uint64_t seed)
{
	if (game != "iwd2") StartEngine(game);
	StartWorld(seed);
	if (game != "iwd2") return;
	PlayAs(game);
	const std::string more = RepoPath("gemrb/tests/resources/world");
	core->config.GamePath = more;
	if (!gamedata->AddSource(more, "invented tables", PLUGIN_RESOURCE_CACHEDDIRECTORY)) Fail(__LINE__);
}

// Without inputs, seed 8712. formats/are/<game>.are without its tiles, with the engine of the game, loaded and saved at once.
static void SavedAreas(VectorFile& file, const std::string& game)
{
	AreaWorld(game, 8712);
	Section s(file, "saved areas of " + game, Section::ALL);
	Seed(8712);
	FirstId();
	Committed(s, "areas", game + ".are", SavedArea(LoadArea(WithoutTiles(AreaFile(game)))));
}

// Without inputs, seed 8712. ar0100 and ar0110 of the demo as the game loads them, with their actors and scripts.
static void SavedDemoAreas(VectorFile& file)
{
	StartWorld(8712);
	Section s(file, "saved areas of demo", Section::ALL);
	for (const std::string name : { "ar0100", "ar0110" }) Committed(s, "areas", name + ".are", SavedArea(DemoArea(name.c_str(), false)));
}

// Inputs 8713. formats/are/<game>.are without its tiles and actors, with the engine of the game at the game time 123456. "number" is any number, and "word" pick(0,0xffff). In this order:
// the area: flags number; kind, rain, snow, fog, lightning each a word; the first movie Dream; the songs numbers; the rest enabled, its maximum and chance by day, each a word
// each door: flags, difficulty to find, to unlock, text if locked, name, cursor each a number; hit points, armor class, detection, removal, trapped, detected each a word; key "Key" and pick(0,999); then it opens or closes pick(0,1).
//   The first one has no sound to open and the one of secret doors to close, the second one Creak and Bang.
// each container: flags number, text number; difficulty, detection, removal, trapped, detected each a word; key. The first one is a chest (kind 2) and loses its things, the second one is a pile and keeps them.
//   Then two things of AnyItem on the ground at 500,500, one at 700,500, and one at 900,500 that is taken away again.
// each region: flags, text, name for the dialog, cursor each a number; detection, removal, trapped, detected each a word; destination "ar" and pick(0,999), entrance "In" and pick(0,999), key, sound "Snd" and pick(0,999), dialog "Dlg" and pick(0,999), places to use and to talk pick(0,2000) four times
// each spawn: duration and schedule numbers; difficulty, frequency, method, the two distances, maximum, enabled, chances by day and night each a word; the next one comes in an hour
// each animation: flags number, schedule number; sequence, frame, transparency each a word; height pick(-500,500)
// each ambient: flags number without the bit that it is not saved
// notes: BG has one of the number 300 at 300,300 with the color 5, and PST has "Café" at 300,300 and a text of 600 letters at 400,300, both with the unknown numbers 1 to 5
// the variable Opened = 3, and no other. Nothing is explored but 10 tiles around the tile 40,60.
static void ChangedAreas(VectorFile& file, const std::string& game)
{
	AreaWorld(game, 8713);
	core->GetGame()->GameTime = 123456;
	Seed(8713);
	Map* map = LoadArea(WithoutTiles(AreaFile(game)));
	Section s(file, "saved areas that changed in " + game, Section::ALL);
	Inputs in { 8713 };
	const auto word = [&in] { return ieWord(in.pick(0, 0xffff)); };
	const auto name = [&in](const char* start) { return fmt::format("{}{}", start, in.pick(0, 999)); };
	while (map->GetActorCount(true)) map->RemoveActor(map->GetActor(0, true));

	map->AreaFlags = AnyNumber(in);
	map->AreaType = MapEnv(word());
	for (ieWord* field : { &map->Rain, &map->Snow, &map->Fog, &map->Lightning }) *field = word();
	map->Dream[0] = ResRef("Dream");
	for (auto& song : map->SongList) song = AnyNumber(in);
	for (ieWord* field : { &map->RestHeader.Enabled, &map->RestHeader.Maximum, &map->RestHeader.DayChance }) *field = word();

	for (size_t i = 0; i < map->TMap->GetDoorCount(); ++i) {
		Door* door = map->TMap->GetDoor(i);
		for (ieDword* field : { &door->Flags, &door->DiscoveryDiff, &door->LockDifficulty }) *field = AnyNumber(in);
		for (ieStrRef* field : { &door->LockedStrRef, &door->NameStrRef }) *field = ieStrRef(AnyNumber(in));
		door->Cursor = AnyNumber(in);
		for (ieWord* field : { &door->hp, &door->ac, &door->TrapDetectionDiff, &door->TrapRemovalDiff, &door->Trapped, &door->TrapDetected }) *field = word();
		door->KeyResRef = ResRef(name("Key"));
		door->OpenSound = i ? ResRef("Creak") : ResRef();
		door->CloseSound = i ? ResRef("Bang") : gamedata->defaultSounds[DEF_HCLOSE];
		door->SetDoorOpen(in.pick(0, 1), 0, 0, false);
	}

	for (size_t i = 0; i < 2; ++i) {
		Container* box = map->TMap->GetContainer(i);
		box->Flags = AnyNumber(in);
		box->OpenFail = ieStrRef(AnyNumber(in));
		for (ieWord* field : { &box->LockDifficulty, &box->TrapDetectionDiff, &box->TrapRemovalDiff, &box->Trapped, &box->TrapDetected }) *field = word();
		box->KeyResRef = ResRef(name("Key"));
		box->containerType = i ? IE_CONTAINER_PILE : 2;
		while (!i && box->inventory.GetSlotCount()) delete box->RemoveItem(0, 0);
	}
	for (const int x : { 500, 500, 700, 900 }) map->AddItemToLocation(Point(x, 500), AnyItem(in));
	delete map->GetPile(Point(900, 500))->RemoveItem(0, 0);

	for (const auto& region : map->TMap->GetInfoPoints()) {
		region->Flags = AnyNumber(in);
		for (ieStrRef* field : { &region->StrRef, &region->DialogName }) *field = ieStrRef(AnyNumber(in));
		region->Cursor = AnyNumber(in);
		for (ieWord* field : { &region->TrapDetectionDiff, &region->TrapRemovalDiff, &region->Trapped, &region->TrapDetected }) *field = word();
		region->Destination = ResRef(name("ar"));
		region->EntranceName = ieVariable(name("In"));
		region->KeyResRef = ResRef(name("Key"));
		region->EnterWav = ResRef(name("Snd"));
		region->SetDialog(ResRef(name("Dlg")));
		for (int* field : { &region->UsePoint.x, &region->UsePoint.y, &region->TalkPos.x, &region->TalkPos.y }) *field = in.pick(0, 2000);
	}

	for (unsigned int i = 0; i < map->GetSpawnCount(); ++i) {
		Spawn* spawn = map->GetSpawn(int(i));
		for (ieDword* field : { &spawn->sduration, &spawn->appearance }) *field = AnyNumber(in);
		for (ieWord* field : { &spawn->Difficulty, &spawn->Frequency, &spawn->Method, &spawn->rwdist, &spawn->owdist, &spawn->Maximum, &spawn->Enabled, &spawn->DayChance, &spawn->NightChance }) *field = word();
		spawn->NextSpawn = core->GetGame()->GameTime + core->Time.hour_size;
	}

	for (auto iter = map->GetFirstAnimation(); AreaAnimation* one = map->GetNextAnimation(iter);) {
		one->flags = AreaAnimation::Flags(AnyNumber(in));
		one->appearance = AnyNumber(in);
		one->sequence = word();
		one->frame = word();
		one->transparency = word();
		one->height = ieWordSigned(in.pick(-500, 500));
	}
	for (Ambient* one : map->GetAmbients()) one->flags = AnyNumber(in) & ~ieDword(IE_AMBI_NOSAVE);

	if (game == "pst") {
		map->AddMapNote(Point(300, 300), 1, String(u"Caf\u00e9"), false, { 1, 2, 3, 4, 5 });
		map->AddMapNote(Point(400, 300), 1, String(600, u'x'), false, { 1, 2, 3, 4, 5 });
	} else {
		map->AddMapNote(Point(300, 300), 5, ieStrRef(300));
	}
	map->locals = ieVarsMap();
	map->locals["Opened"] = 3;
	map->FillExplored(false);
	map->ExploreMapChunk(SearchmapPoint(40, 60), 10, 0, false);
	Committed(s, "areas", "changed_" + game + ".are", SavedArea(map));
}

// Inputs 8714, in ar0100 with the files of gemrb/tests/resources/projectiles, two members at 300,200 and 400,200, and a rabbit at 500,200. TRAPBOOM, number 623, is a copy of SNARE.
// 7 traps: the owner is the first member, the second one, the rabbit, nobody, the number 77777 that nobody has, then again the second and the first member. The number is 621, but 623 for the second and the last. The place is pick(500,900), pick(700,1000).
// Each has (its place in the list) % 4 effects of AnyEffect with the timings 1, 9, 0 and 10, whose duration ends with this tick for the last one. Behind the third comes another one that flies and is not saved.
// traps_<game>.are. Then this file is loaded and updated 3 times: each trap as name, number, place, slot of its owner, level and opcodes; and the line of the area saved again.
static void AreaTraps(VectorFile& file, const std::string& game)
{
	Files files = SpellFiles({ "gemrb/tests/resources/projectiles" });
	files["trapboom.pro"] = files.at("snare.pro");
	files["projectl.ids"] += "623 TRAPBOOM\n";
	Map* map = GameWorld(game, 8714, files);
	const Game* play = core->GetGame();
	Actor* first = AddMember(map, Point(300, 200));
	Actor* second = AddMember(map, Point(400, 200));
	const Actor* rabbit = AddCreature(map, "rabbit", Point(500, 200));
	const std::vector<ieDword> owners { first->GetGlobalID(), second->GetGlobalID(), rabbit->GetGlobalID(), 0, 77777, second->GetGlobalID(), first->GetGlobalID() };
	Section s(file, "traps in saved areas of " + game, Section::ALL);
	Inputs in { 8714 };
	for (size_t i = 0; i < owners.size(); ++i) {
		const int x = in.pick(500, 900);
		const Point place(x, in.pick(700, 1000));
		Projectile* pro = map->AddProjectile(core->GetProjectileServer()->GetProjectileByIndex(i == 1 || i == 6 ? 623 : 621), place, place);
		pro->SetCaster(owners[i], 9);
		for (size_t n = 0; n < i % 4; ++n) {
			auto fx = AnyEffect(in, ieWord(std::vector<int> { 1, 9, 0 }[n]));
			pro->GetEffects().AddEffect(std::move(fx));
		}
		if (i == 2) {
			auto fx = AnyEffect(in, 10);
			fx->Duration = play->GameTime;
			pro->GetEffects().AddEffect(std::move(fx));
			PutInAir(map, 621, Point(600, 600), ProjectileState::TRAVELLING);
		}
		pro->SetState(ProjectileState::AWAITING_TRIGGER);
	}
	const std::string bytes = SavedArea(map);
	Committed(s, "areas", "traps_" + game + ".are", bytes);
	Map* again = LoadArea(bytes);
	for (int i = 0; i < 3; ++i) again->UpdateProjectiles();
	for (const auto& pro : again->*Get(ProjectilesOf())) {
		const Actor* owner = play->GetActorByGlobalID(pro->GetCaster());
		std::string opcodes;
		auto iter = pro->GetEffects().GetFirstEffect();
		while (const Effect* fx = pro->GetEffects().GetNextEffect(iter)) opcodes += fmt::format(" {}", fx->Opcode);
		s.Line("trap {} {} {} {} {}{}", Text(pro->GetName()), pro->GetType(), Str(pro->GetDestination()), owner ? int(owner->InParty) : -1, (*pro).*Get(FlightLevel()), opcodes);
	}
	s.Line("again {}", SizeAndHash(SavedArea(again)));
}

// Seed 8715, in ar0100. Each person is a rabbit at 300 + 40 * kind, 900 with the script name Who<kind>. Kinds: 0 somebody neutral, 1 a member, 2 one of AddNPC, 3 a familiar of AddNPC, 4 somebody who was summoned (SEX_SUMMON and EA_CONTROLLED), 5 somebody dead, 6 somebody dead with MC_KEEP_CORPSE,
// 7 one of DestroySelf, 8 somebody dead with MC_REMOVE_CORPSE. The dead ones are there until two hours from now.
// For each alone in the area: how many actors the file has, size and hash, and how many there are when it is loaded. Then people_<game>.are with all of them, where the first one has his home at 200,250, walks 77 far, comes from a spawn, has talked 3 times, is there by day (0x3ffc0), looks to the west, and has the letter Q, the margin 3,
// the alternate name "Other name" and the scripts Scr0 to Scr7.
static void PeopleInAreas(VectorFile& file, const std::string& game)
{
	Map* map = GameWorld(game, 8715);
	Game* play = core->GetGame();
	Section s(file, "who is in a saved area of " + game, Section::ALL);
	const auto person = [&](int kind) {
		const Point place(300 + 40 * kind, 900);
		Actor* who = kind == 1 ? AddMember(map, place) : AddCreature(map, "rabbit", place);
		who->SetScriptName(ieVariable(fmt::format("Who{}", kind)));
		if (kind == 2) play->AddNPC(who);
		if (kind == 3) {
			Put(who, { { IE_EA, EA_FAMILIAR } });
			play->AddNPC(who);
		}
		if (kind == 4) Put(who, { { IE_SEX, SEX_SUMMON }, { IE_EA, EA_CONTROLLED } });
		if (kind == 7) who->DestroySelf();
		if (kind == 5 || kind == 6 || kind == 8) {
			Put(who, { { IE_STATE_ID, STATE_DEAD }, { IE_MC_FLAGS, kind == 6 ? MC_KEEP_CORPSE : kind == 8 ? MC_REMOVE_CORPSE : 0 } });
			who->Timers.removalTime = play->GameTime + 2 * core->Time.hour_size;
		}
		return who;
	};
	// ar0100 is an area of BG2 in each world
	const size_t countAt = 0x58;
	for (int kind = 0; kind < 9; ++kind) {
		Actor* who = person(kind);
		const std::string bytes = SavedArea(map);
		s.Line("{} actors {} {} loaded {}", kind, WordAt(bytes, countAt), SizeAndHash(bytes), LoadArea(bytes)->GetActorCount(true));
		if (who->InParty) play->LeaveParty(who);
		const int place = play->InStore(who);
		if (place >= 0) play->DelNPC(place);
		map->RemoveActor(who);
	}
	for (int kind = 0; kind < 9; ++kind) {
		Actor* who = person(kind);
		if (kind) continue;
		who->HomeLocation = Point(200, 250);
		who->maxWalkDistance = 77;
		who->Spawned = true;
		who->TalkCount = 3;
		who->appearance = 0x3ffc0;
		who->SetOrientation(W, false);
		who->ignoredFields.origScriptName = ieVariable("Who zero");
		who->ignoredFields.maybeStar = 'Q';
		who->ignoredFields.difficultyMargin = 3;
		who->ignoredFields.altName = ieVariable("Other name");
		for (int i = 0; i < 8; ++i) who->SetScript(ResRef(fmt::format("Scr{}", i)), i);
	}
	const std::string bytes = SavedArea(map);
	s.Line("all actors {}", WordAt(bytes, countAt));
	Committed(s, "areas", "people_" + game + ".are", bytes);
}

// formats/are/bg.are with its tiles, loaded and saved: each tile of the file, 104 bytes, and of the saved one, 108 bytes (D71).
static void SavedTiles(VectorFile& file)
{
	AreaWorld("bg2", 8712);
	Section s(file, "the tiles of a saved area", Section::ALL);
	const std::string source = AreaFile("bg2");
	const std::string saved = SavedArea(LoadArea(source));
	for (size_t i = 0; i < At(saved, 0xb4); ++i) {
		const auto hex = [&](const std::string& bytes, size_t size) {
			std::string text;
			for (const char byte : bytes.substr(At(bytes, 0xb8) + i * size, size)) text += fmt::format("{:02x}", uint8_t(byte));
			return text;
		};
		s.Line("file {}", hex(source, 104));
		s.Line("saved {}", hex(saved, 108));
	}
}

// D1203 in an area: the creature of KnownWaiting, and how C++ ends when it saves the area. The writer compares the place of the next part with the one that it has counted (AREImporter.cpp:2211).
static void KnownWaitingArea(VectorFile& file)
{
	Map* map = GameWorld("bg2", 8715);
	Section s(file, "an actor with a variable beside an effect that stores another one in a saved area (D1203)", Section::ALL);
	Actor* who = Bare(CreatureFile("bg2", "cre"));
	who->locals["Mine"] = 5;
	who->fxqueue.AddEffect(Waiting("OTHER", 7, 2));
	map->AddActor(who, true);
	who->SetPosition(Point(600, 900), false);
	s.Line("{}", CrashOrNot([&] { SavedArea(map); }));
}

// D1204. formats/chr/<game>.chr with the local variable Mine = 5 ("variable"), and with an effect of the opcode 187 that stores OTHER = 7 and no variable ("effect"). For each
// the header that is in front of the creature, the version and number of its effects and its real size, then <case>.cre, which is the same one as SavedActor writes him for a saved game,
// and for BG1 the opcode and variable of each effect that C++ finds when it reads the character again.
static void KnownCharacters(VectorFile& file, const std::string& game)
{
	GameWorld(game, 8711);
	Section s(file, fmt::format("an exported character with a local variable in {} (D1204)", game), Section::ALL);
	for (const std::string kind : { "variable", "effect" }) {
		Actor* who = LoadActor(CreatureFile(game, "chr"));
		if (kind == "variable") who->locals["Mine"] = 5;
		else
			who->fxqueue.AddEffect(Waiting("OTHER", 7, 1));
		const std::string bytes = SavedActor(who, true);
		const size_t start = bytes.find("CRE V");
		std::string header;
		for (const char byte : bytes.substr(0, start)) header += fmt::format("{:02x}", uint8_t(byte));
		s.Line("{} header {}", kind, header);
		s.Line("{} {} real size {}", kind, EffectsCounted(who, bytes.substr(start)), bytes.size() - start);
		Committed(s, "characters_" + game, kind + ".cre", SavedActor(who));
		// C++ cannot read its characters of PST at all (D70)
		if (game == "pst") continue;
		const Actor* again = LoadActor(bytes);
		std::string effects;
		auto iter = again->fxqueue.GetFirstEffect();
		while (const Effect* fx = again->fxqueue.GetNextEffect(iter)) effects += fmt::format(" {} {}", fx->Opcode, Text(fx->VariableName));
		s.Line("{} read again:{}", kind, effects);
	}
}

// D1205. "minutes saved": a bare creature of IWD2 whose recovery of morale is this number * 60, and the number that it has when it was saved and loaded.
static void KnownMorale(VectorFile& file)
{
	GameWorld("iwd2", 8704);
	Section s(file, "the recovery of morale in IWD2 (D1205)", Section::ALL);
	for (const ieDword number : { 0, 1, 4, 5, 7, 60, 255 }) {
		Actor* who = Bare(CreatureFile("iwd2", "cre"));
		who->BaseStats[IE_MORALERECOVERYTIME] = number * 60;
		s.Line("{} {}", number, LoadActor(SavedActor(who))->BaseStats[IE_MORALERECOVERYTIME] / 60);
	}
}

// D1206. Two SNARE wait at 600,900 and 700,900 of ar0100, without effects and owner. "saved": the traps in the file. It is loaded, and after 0 to 3 updates saved again: the updates, and the traps in that file. Only the current area is updated.
static void KnownLoadedTraps(VectorFile& file)
{
	Map* map = GameWorld("bg2", 8714, SpellFiles({ "gemrb/tests/resources/projectiles" }));
	Section s(file, "traps of an area that has just been loaded (D1206)", Section::ALL);
	for (const int x : { 600, 700 }) map->AddProjectile(core->GetProjectileServer()->GetProjectileByIndex(621), Point(x, 900), Point(x, 900))->SetState(ProjectileState::AWAITING_TRIGGER);
	const std::string bytes = SavedArea(map);
	// behind the script: cells seen, doors, animations, tiles, songs, rest and notes
	const size_t countAt = 0xd0;
	s.Line("saved {}", At(bytes, countAt));
	Map* again = LoadArea(bytes);
	for (int i = 0; i < 4; ++i) {
		s.Line("updates {} saved {}", i, At(SavedArea(again), countAt));
		again->UpdateProjectiles();
	}
}

// D1207. The first actor of formats/are/iwd2.are with the margin 4, which no area has, and the flags 0 and 8 (AF_ENABLED): the flags, and whether he goes away after loading that area, and after loading the saved one.
static void KnownEnabled(VectorFile& file)
{
	AreaWorld("iwd2", 8715);
	Section s(file, "somebody whom an area of IWD2 has enabled (D1207)", Section::ALL);
	const std::string source = WithoutTiles(AreaFile("iwd2"));
	const size_t actor = At(source, 0x64);
	const auto goes = [](const Map* area) { return area->GetActor(0, true)->GetInternalFlag() & IF_CLEANUP ? 1 : 0; };
	for (const int flags : { 0, 8 }) {
		Map* before = LoadArea(Patched(Patched(source, actor + 0x28, flags), actor + 0x2f, 4, 1));
		const std::string saved = SavedArea(before);
		const size_t entry = At(saved, 0x64);
		s.Line("flags {} goes {} saved with flags {} margin {} goes {}", flags, goes(before), At(saved, entry + 0x28), int(uint8_t(saved[entry + 0x2f])), goes(LoadArea(saved)));
	}
}

static void KnownSaves(VectorFile& file)
{
	for (const std::string game : { "bg1", "bg2", "iwd", "iwd2", "pst" }) World(file, "saved known creatures " + game, [&] { KnownWaiting(file, game); });
	World(file, "saved known area", [&] { KnownWaitingArea(file); });
	for (const std::string game : { "bg1", "pst" }) World(file, "saved known characters " + game, [&] { KnownCharacters(file, game); });
	World(file, "saved known morale", [&] { KnownMorale(file); });
	World(file, "saved known traps", [&] { KnownLoadedTraps(file); });
	World(file, "saved known enabled", [&] { KnownEnabled(file); });
}

static void SavedVectors(VectorFile& file)
{
	const std::vector<std::string> games { "bg1", "bg2", "iwd", "iwd2", "pst" };
	for (size_t i = 0; i < games.size(); ++i) World(file, "saved creatures " + games[i], [&] { SavedCreatures(file, games[i], 8701 + i); });
	for (size_t i = 0; i < games.size(); ++i) World(file, "saved changed creatures " + games[i], [&] { ChangedCreatures(file, games[i], 8706 + i); });
	World(file, "saved changed creatures how", [&] { BooksOfHow(file); });
	for (const auto& game : games) World(file, "saved characters " + game, [&] { ExportedCharacters(file, game); });
	for (const auto& game : games) World(file, "saved areas " + game, [&] { SavedAreas(file, game); });
	World(file, "saved areas demo", [&] { SavedDemoAreas(file); });
	for (const std::string game : { "bg2", "iwd", "iwd2", "pst" }) World(file, "saved changed areas " + game, [&] { ChangedAreas(file, game); });
	for (const std::string game : { "bg2", "iwd2" }) World(file, "saved traps " + game, [&] { AreaTraps(file, game); });
	for (const std::string game : { "bg2", "iwd2", "pst" }) World(file, "saved people " + game, [&] { PeopleInAreas(file, game); });
	World(file, "saved tiles", [&] { SavedTiles(file); });
}

#endif
