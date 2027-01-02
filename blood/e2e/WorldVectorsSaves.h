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

// ---- games and their maps (T848, T851) ----

// The place of a field in the header of a GAM file that is not one of PST
static constexpr size_t gamOthersAt = 0x30;
static constexpr size_t gamLocationsAt = 0x6c;

// The members of iwd2.gam come without the flags of an old class, which no creature of IWD2 has: C++ looks for that class in a list that is empty in IWD2 and ends (Actor.cpp:1978, 10843).
static std::string GameFile(const std::string& name)
{
	if (name == "demo") return ReadAll(RepoPath("demo/override/gem-demo.gam"));
	if (name == "0 - bg1") return ReadAll(RepoPath(bg1Save + "baldur.gam"));
	std::string bytes = ReadAll(RepoPath(formats + "gam/" + name + ".gam"));
	for (uint32_t i = 0; name == "iwd2" && i < At(bytes, 0x24); ++i) {
		const size_t flags = At(bytes, At(bytes, 0x20) + i * 0x340 + 4) + 0x10;
		bytes = Patched(bytes, flags, At(bytes, flags) & ~uint32_t(MC_WAS_ANY));
	}
	return bytes;
}

static const char* LoadsOrNot(const std::string& bytes)
{
	return CrashOrNot([&bytes] { LoadGame(bytes); });
}

static std::string SavedGame()
{
	const path_t path = core->config.CachePath + "/saved.gam";
	SaveGameFile(path);
	return ReadAll(path);
}

// The engine for a saved game, with the demo game in it
static void GameEngine(const std::string& name, uint64_t seed)
{
	if (name != "demo") StartEngine(name == "tob" ? "bg2" : name == "0 - bg1" ? "bg1" : name);
	StartWorld(seed);
}

// A long text is its size and hash.
static std::string Short(const std::string& text)
{
	return text.size() > 1500 ? SizeAndHash(text) : text.empty() ? "-" : text;
}

template<typename T>
static std::string Numbers(const T& values)
{
	std::string text;
	for (const auto& value : values) text += fmt::format("{}{}", text.empty() ? "" : ",", uint32_t(value));
	return text;
}

// The variables in the order in which they are written
static std::string InOrder(const ieVarsMap& vars)
{
	std::string text;
	for (const auto& key : vars.keys()) text += fmt::format("{}{}={}", text.empty() ? "" : ",", Text(key), vars.find(key)->second);
	return fmt::format("{} {}", vars.size(), Short(text));
}

// The values of a game and of everybody in it. PST has one formation, and the unused bytes behind it are not shown. Lines of one member: who he is, with the next comment and the saving throws that were drawn for him; his statistics; his buttons; his things.
static void GameLines(Section& s)
{
	Game* game = core->GetGame();
	s.Line("version {} time {} formation {} {} gold {} viewed {} weather {} reputation {} control {} expansion {} hard {} real {}", int(game->version), game->GameTime.load(), game->WhichFormation, game->version == GAMVersion::PST ? fmt::format("{}", game->Formations[0]) : Numbers(game->Formations),
	       game->PartyGold, game->NPCAreaViewed, game->WeatherBits, game->Reputation, game->ControlStatus, game->Expansion, int(game->HOFMode), game->RealTime);
	s.Line("area {} other {} master {} on the map {} link {}", Text(game->CurrentArea), Text(game->AnotherArea), Text(game->LastMasterArea), Text(game->WorldMapArea), game->CurrentLink);
	s.Line("variables {}", InOrder(game->locals));
	s.Line("killed {}", InOrder(game->kaputz));
	std::string text;
	for (unsigned int i = 0; i < game->GetJournalCount(); ++i) {
		const GAMJournalEntry* entry = game->GetJournalEntry(i);
		text += fmt::format("{}{}/{}/{}/{}/{}/{}", i ? "," : "", uint32_t(entry->Text), entry->GameTime, entry->Chapter, entry->unknown09, entry->Section, entry->Group);
	}
	s.Line("journal {} {}", game->GetJournalCount(), Short(text));
	text.clear();
	for (size_t i = 0; i < 9; ++i) text += fmt::format("{}{}", i ? "," : "", Text(game->GetFamiliar(i)));
	s.Line("familiars {}", text);
	text.clear();
	for (unsigned int i = 0; i < game->GetSavedLocationCount(); ++i) text += fmt::format(" {}@{}", Text(game->GetSavedLocationEntry(i)->AreaResRef), Str(game->GetSavedLocationEntry(i)->Pos));
	text += " |";
	for (unsigned int i = 0; i < game->GetPlaneLocationCount(); ++i) text += fmt::format(" {}@{}", Text(game->GetPlaneLocationEntry(i)->AreaResRef), Str(game->GetPlaneLocationEntry(i)->Pos));
	s.Line("places{}", text);
	s.Line("beasts {} maze {}", core->GetBeastsINI() ? fmt::format("{:016x}", HashOf(game->beasts)) : "-", game->mazedata ? 1 : 0);
	s.Line("selected {}", Ids(game->selected));
	const int party = game->GetPartySize(false);
	for (int i = 0; i < party + game->GetNPCCount(); ++i) {
		const Actor* who = i < party ? game->GetPC(i, false) : game->GetNPC(i - party);
		const PCStatsStruct& stats = *who->PCStats;
		s.Line("{} {} slot {} selected {} file {} name {} at {} {} facing {} view {} modal {} {} talks {} persistent {} comment {} saves {}", i < party ? "member" : "other", Id(who), int(who->InParty), int(who->Selected),
		       Text(who->ignoredFields.CREResRef), Shown(who->GetShortName()), Text(who->AreaName), Str(who->Pos), int(who->GetOrientation()), Str(who->ignoredFields.viewPos), int(who->Modal.State), Text(who->Modal.Spell),
		       who->TalkCount, who->GetInternalFlag() & IF_FROMGAME ? 1 : 0, who->Timers.nextComment, Numbers((who->*Get(SavesOf())).savingThrow));
		s.Line("happiness {} met {} killed {} {} away {} joined {} {} chapter {} {} all {} {} spells {}/{},{}/{},{}/{},{}/{} weapons {}/{},{}/{},{}/{},{}/{} sound {} {} settings {}", stats.Happiness, Numbers(stats.Interact),
		       uint32_t(stats.BestKilledName), stats.BestKilledXP, stats.AwayTime, stats.JoinDate, stats.unknown10, stats.KillsChapterXP, stats.KillsChapterCount, stats.KillsTotalXP, stats.KillsTotalCount,
		       Text(stats.FavouriteSpells[0].first), stats.FavouriteSpells[0].second, Text(stats.FavouriteSpells[1].first), stats.FavouriteSpells[1].second, Text(stats.FavouriteSpells[2].first), stats.FavouriteSpells[2].second,
		       Text(stats.FavouriteSpells[3].first), stats.FavouriteSpells[3].second, Text(stats.FavouriteWeapons[0].first), stats.FavouriteWeapons[0].second, Text(stats.FavouriteWeapons[1].first), stats.FavouriteWeapons[1].second,
		       Text(stats.FavouriteWeapons[2].first), stats.FavouriteWeapons[2].second, Text(stats.FavouriteWeapons[3].first), stats.FavouriteWeapons[3].second, Text(stats.SoundSet), stats.SoundFolder.empty() ? "-" : Shown(stats.SoundFolder),
		       Numbers(stats.ExtraSettings));
		text.clear();
		for (const auto& spell : stats.QuickSpells) text += fmt::format("{}{}", text.empty() ? "" : ",", Text(spell));
		s.Line("quick {} {} spells {} {} things {} {} buttons {}", Numbers(stats.QuickWeaponSlots), Numbers(stats.QuickWeaponHeaders), text, Numbers(stats.QuickSpellBookType), Numbers(stats.QuickItemSlots),
		       Numbers(stats.QuickItemHeaders), Numbers(stats.QSlots));
		s.Line("things {}", InventoryLine(who->inventory));
	}
}

// Without inputs, seed 8716. formats/gam/<game>.gam, gem-demo.gam, or baldur.gam of "0 - bg1" ("tob" has the engine of bg2, "0 - bg1" that of bg1). "draws": how many random numbers the loading took. Then what the game has (GameLines).
// The second section has the game saved at once, games/<game>.gam. That of "0 - bg1" is no file, but has a line for every 4096 bytes: number and hash.
static void LoadedGames(VectorFile& file, const std::string& name)
{
	GameEngine(name, 8716);
	const std::string bytes = GameFile(name);
	{
		Section s(file, "loaded games of " + name, Section::ALL);
		Seed(8716);
		FirstId();
		LoadGame(bytes);
		s.Line("draws {}", Draws());
		GameLines(s);
	}
	Section s(file, "saved games of " + name, Section::ALL);
	const std::string saved = SavedGame();
	s.Line("screen {} {}", core->config.Width, core->config.Height);
	if (name != "0 - bg1") return Committed(s, "games", name + ".gam", saved);
	s.Line("{} {}", name, SizeAndHash(saved));
	for (size_t at = 0; at < saved.size(); at += 4096) s.Line("{} {:016x}", at / 4096, Fnv(FNV_START, saved.substr(at, 4096)));
}

// Inputs and seed 8718. formats/gam/<game>.gam, loaded and then changed. "number" is any number, "word" pick(0,0xffff), and a name the letters and pick(0,999). In this order:
// the game: time number; formation pick(0,4) and the five formations words, but for PST only the first one of the five; gold number, viewed word, weather word, reputation, control, expansion, link, real time numbers;
//   on the map "Wm", area "Cur", master area "Mas"; the variable Another = 77; entry of the journal 4, 5, 6, 7, 8, 9 as its text, time and four bytes; the familiar 3 "Fam"
// IWD2 has no hard mode (D1208). PST: the variable Killed = 3 of those who were killed; the beasts pick(0,1) each; the maze is made, and each word of it is its place * 3 + 1
// two places for the way back in BG2, "Old" at 7,8 and "New" at 9,10, and one on the other plane in all games, "Pla" at 11,12
// each member, then each other one: selected pick(0,1), pick(0,15) is where he looks, his place pick(0,3000), pick(0,3000), area "Are", song pick(0,1), talks number, happiness pick(-500,500), met 24 numbers;
//   8 quick weapons and 8 abilities, words; 9 quick spells "Spwi" with their kinds as in exported characters; 5 quick things and 5 abilities, words; 9 buttons pick(0,255);
//   killed, away, joined and the others: 9 numbers; four favourite spells "Fas" and words, four weapons "Faw" and words; sound "Snd" in the folder Female_Fighter; 16 settings numbers
//   The first member has the name "Zoë with ..." and no number of it, the second one the number 42, the third one the name Other and the number 43.
// It is games/changed_<game>.gam.
static void ChangedGames(VectorFile& file, const std::string& name)
{
	GameEngine(name, 8718);
	Section s(file, "saved games that changed in " + name, Section::ALL);
	LoadGame(GameFile(name));
	Game* game = core->GetGame();
	Inputs in { 8718 };
	const auto word = [&in] { return ieWord(in.pick(0, 0xffff)); };
	const auto res = [&in](const char* start) { return ResRef(fmt::format("{}{}", start, in.pick(0, 999))); };
	game->GameTime = AnyNumber(in);
	game->WhichFormation = name == "pst" ? 0 : ieWord(in.pick(0, 4));
	for (ieWord& formation : game->Formations) {
		if (name != "pst" || &formation == game->Formations) formation = word();
	}
	game->PartyGold = AnyNumber(in);
	game->NPCAreaViewed = word();
	game->WeatherBits = word();
	for (ieDword* field : { &game->Reputation, &game->ControlStatus, &game->Expansion, &game->CurrentLink, &game->RealTime }) *field = AnyNumber(in);
	game->WorldMapArea = res("Wm");
	game->CurrentArea = res("Cur");
	game->LastMasterArea = res("Mas");
	game->locals["Another"] = 77;
	auto entry = std::make_unique<GAMJournalEntry>();
	entry->Text = ieStrRef(4);
	entry->GameTime = 5;
	entry->Chapter = 6;
	entry->unknown09 = 7;
	entry->Section = 8;
	entry->Group = 9;
	game->AddJournalEntry(std::move(entry));
	game->SetFamiliar(res("Fam"), 3);
	game->HOFMode = false;
	if (name == "pst") {
		game->kaputz["Killed"] = 3;
		for (auto& beast : game->beasts) beast = ieByte(in.pick(0, 1));
		game->AllocateMazeData();
		auto* rooms = reinterpret_cast<maze_entry*>(game->mazedata);
		ieDword next = 1;
		for (int i = 0; i < MAZE_ENTRY_COUNT; ++i) {
			for (ieDword* field : { &rooms[i].me_override, &rooms[i].valid, &rooms[i].accessible, &rooms[i].trapped, &rooms[i].traptype }) *field = (next += 3);
			rooms[i].walls = ieWord(next += 3);
			rooms[i].visited = (next += 3);
		}
		auto* header = reinterpret_cast<maze_header*>(game->mazedata + MAZE_ENTRY_COUNT * MAZE_ENTRY_SIZE);
		for (ieDword* field : { &header->maze_sizex, &header->maze_sizey, &header->pos1x, &header->pos1y, &header->pos2x, &header->pos2y, &header->pos3x, &header->pos3y, &header->pos4x, &header->pos4y, &header->trapcount,
					&header->initialized, &header->unknown2c, &header->unknown30 }) *field = (next += 3);
	}
	game->ClearSavedLocations();
	game->ClearPlaneLocations();
	const auto place = [](GAMLocationEntry* where, const char* area, int x, int y) {
		where->AreaResRef = ResRef(area);
		where->Pos = Point(x, y);
	};
	if (name == "bg2") {
		place(game->GetSavedLocationEntry(0), "Old", 7, 8);
		place(game->GetSavedLocationEntry(1), "New", 9, 10);
	}
	place(game->GetPlaneLocationEntry(0), "Pla", 11, 12);
	const int party = game->GetPartySize(false);
	for (int i = 0; i < party + game->GetNPCCount(); ++i) {
		Actor* who = i < party ? game->GetPC(i, false) : game->GetNPC(i - party);
		PCStatsStruct& stats = *who->PCStats;
		who->Selected = in.pick(0, 1);
		who->SetOrientation(orient_t(in.pick(0, 15)), false);
		const int x = in.pick(0, 3000);
		who->SetPos(Point(x, in.pick(0, 3000)));
		who->AreaName = res("Are");
		who->Modal.State = in.pick(0, 1) ? Modal::BattleSong : Modal::None;
		who->TalkCount = AnyNumber(in);
		stats.Happiness = ieWordSigned(in.pick(-500, 500));
		for (auto& met : stats.Interact) met = AnyNumber(in);
		for (auto& slot : stats.QuickWeaponSlots) slot = word();
		for (auto& header : stats.QuickWeaponHeaders) header = word();
		for (size_t n = 0; n < stats.QuickSpells.size(); ++n) {
			stats.QuickSpells[n] = res("Spwi");
			const int kind = in.pick(0, 2);
			stats.QuickSpellBookType[n] = ieByte(kind == 0 ? in.pick(0, 10) : kind == 1 ? 0xff : 0xfe);
		}
		for (auto& slot : stats.QuickItemSlots) slot = word();
		for (auto& header : stats.QuickItemHeaders) header = word();
		for (int n = 3; n < GUIBT_COUNT; ++n) stats.QSlots[n] = ieByte(in.pick(0, 255));
		stats.BestKilledName = ieStrRef(AnyNumber(in));
		for (ieDword* field : { &stats.BestKilledXP, &stats.AwayTime, &stats.JoinDate, &stats.unknown10, &stats.KillsChapterXP, &stats.KillsChapterCount, &stats.KillsTotalXP, &stats.KillsTotalCount }) *field = AnyNumber(in);
		for (auto& favourite : stats.FavouriteSpells) {
			favourite.first = res("Fas");
			favourite.second = word();
		}
		for (auto& favourite : stats.FavouriteWeapons) {
			favourite.first = res("Faw");
			favourite.second = word();
		}
		stats.SoundSet = res("Snd");
		stats.SoundFolder = u"Female_Fighter";
		for (auto& setting : stats.ExtraSettings) setting = AnyNumber(in);
		if (i == 0) who->SetName(u"Zo\u00eb with a name that is too long for the file", 0);
		if (i == 2) who->SetName(u"Other", 0);
		who->LongStrRef = i == 0 ? ieStrRef::INVALID : ieStrRef(41 + i);
	}
	Committed(s, "games", "changed_" + name + ".gam", SavedGame());
}

static std::string SavedMaps(bool single)
{
	const path_t path = core->config.CachePath + "/saved.wmp";
	const path_t other = core->config.CachePath + "/saved2.wmp";
	WorldMapArray* maps = (core->*Get(WorldMapOf())).get();
	maps->SetSingle(single);
	const auto importer = MakePluginHolder<WorldMapMgr>(IE_WMP_CLASS_ID);
	Save(other, [&](DataStream* second) {
		Save(path, [&](DataStream* first) {
			importer->GetStoredFileSize(maps, 0);
			if (!single) importer->GetStoredFileSize(maps, 1);
			if (importer->PutWorldMap(first, second, maps)) Fail(__LINE__);
		});
	});
	return ReadAll(path) + ReadAll(other);
}

// Seed 8719, ar0100 of the demo with three members at 400, 440 and 480,1000, who join at the time 1500. At 30000 the party gets 250 gold, the reputation becomes 120, the entries 101, 102 and 103 come into the journal (main, group 1; solved, group 0; main, group 0) and 102 goes again,
// the chapter goes on twice, the formation 2 is taken, and the global variable Opened is 3. The second member leaves, the third one is selected, and the first one sings. At 45000 it is saved: games/party.gam.
// Then the map of the demo: every area gets the bits 1 << (its place % 5), the encounter area ENCOUNT is added on the first link, and it is measured from the first area to the north. maps/demo.wmp.
// Last formats/wmp/two.wmp with the bits 8 more for each area of both maps: maps/two.wmp, and a line for it as the two files that C++ makes of it if the game has two (size and hash of both behind each other).
static void ChangedDemoGame(VectorFile& file)
{
	Map* map = GameWorld("demo", 8719);
	Game* game = core->GetGame();
	Section s(file, "a saved game of the demo that changed", Section::ALL);
	game->GameTime = 1500;
	std::vector<Actor*> party;
	for (int i = 0; i < 3; ++i) party.push_back(AddMember(map, Point(400 + 40 * i, 1000)));
	game->GameTime = 30000;
	game->AddGold(250);
	game->SetReputation(120, 0);
	game->AddJournalEntry(ieStrRef(101), JournalSection::Main, 1);
	game->AddJournalEntry(ieStrRef(102), JournalSection::Solved, 0);
	game->AddJournalEntry(ieStrRef(103), JournalSection::Main, 0);
	game->DeleteJournalEntry(ieStrRef(102));
	game->IncrementChapter();
	game->IncrementChapter();
	game->WhichFormation = 2;
	game->locals["Opened"] = 3;
	game->LeaveParty(party[1]);
	game->SelectActor(party[2], true, SELECT_REPLACE);
	party[0]->SetModal(Modal::BattleSong);
	game->GameTime = 45000;
	Committed(s, "games", "party.gam", SavedGame());

	const auto change = [](WorldMap* one, bool all) {
		for (int i = 0; i < one->GetEntryCount(); ++i) one->SetAreaStatus(one->GetEntry(i)->AreaName, all ? 8 : 1 << (i % 5), BitOp::OR);
	};
	WorldMap* world = core->GetWorldMap();
	change(world, false);
	world->SetEncounterArea(ResRef("ENCOUNT"), world->GetLink(0));
	world->CalculateDistances(world->GetEntry(0)->AreaName, WMPDirection::NORTH);
	Committed(s, "maps", "demo.wmp", SavedMaps(true));

	const auto importer = MakePluginHolder<WorldMapMgr>(IE_WMP_CLASS_ID);
	if (!importer->Open(OpenRepoFile(formats + "wmp/two.wmp"), nullptr)) Fail(__LINE__);
	core->*Get(WorldMapOf()) = importer->GetWorldMapArray();
	for (size_t i = 0; i < 2; ++i) change((core->*Get(WorldMapOf()))->GetWorldMap(i), true);
	Committed(s, "maps", "two.wmp", SavedMaps(true));
	s.Line("in two files {}", SizeAndHash(SavedMaps(false)));
}

// ---- stores (T852) ----

// formats/sto/<name>.sto with WNONAME and WWAND as in StoreSteps, whose first entry is left out, in the engine of a game, loaded and saved at once: stores/<name>.sto. Then it is used by one member, Inputs and seed 8719, and saved again: stores/used_<name>.sto.
// 60 steps, each draws a way pick(0,5) and a number pick(0,40): 0 and 1 give him an item (DrawItem), 2 and 3 sell the one of his place "number" % 16, 4 buys the entry "number" % size, 1 + "number" / 14 pieces, and 5 steals one piece of it.
// What he wanted to buy and did not get stays noted at the entry. The line: how many entries the store has, and the sum of those pieces.
static void SavedStores(VectorFile& file, const std::string& name, const std::string& game)
{
	Map* map = GameWorld(game, 8719);
	Actor* who = AddMember(map, Point(600, 900));
	core->GetGame()->SelectActor(who, true, SELECT_QUIET);
	Section s(file, "saved stores " + name + " in " + game, Section::ALL);
	std::string bytes = ReadAll(RepoPath(formats + "sto/" + name + ".sto"));
	const size_t items = At(bytes, 0x34);
	bytes.replace(items, 8, std::string("WNONAME\0", 8));
	bytes.replace(items + (name == "v11" ? 88 : 28), 8, std::string("WWAND\0\0\0", 8));
	Seed(8719);
	const auto store = LoadStore(bytes);
	const auto saved = [&] {
		const path_t path = core->config.CachePath + "/saved.sto";
		SaveStore(path, store.get());
		return ReadAll(path);
	};
	Committed(s, "stores", name + ".sto", saved());
	Inputs in { 8719 };
	Inventory& inventory = who->inventory;
	const int first = Inventory::GetInventorySlot();
	for (int i = first; i < inventory.GetSlotCount() && inventory.InBackpack(i); ++i) delete inventory.RemoveItem(i);
	for (int n = 0; n < 60; ++n) {
		const int way = in.pick(0, 5);
		const int number = in.pick(0, 40);
		const int slot = first + number % 16;
		if (way < 2) {
			CREItem* given = DrawItem(in);
			if (inventory.AddSlotItem(given, SLOT_ONLYINVENTORY) != ASI_SUCCESS) delete given;
		} else if (way < 4) {
			if (slot >= inventory.GetSlotCount() || !inventory.InBackpack(slot) || !inventory.GetSlotItem(slot)) continue;
			CREItem* own = inventory.RemoveItem(slot);
			own->Flags &= ~IE_INV_ITEM_SELECTED;
			const size_t before = store->items.size();
			store->AddItem(own);
			// PST writes these bytes, which C++ never sets (D1211)
			if (store->items.size() > before) memset(store->items.back()->unknown2, 0, sizeof(store->items.back()->unknown2));
			delete own;
		} else if (!store->items.empty()) {
			STOItem* item = store->items[number % store->items.size()];
			item->PurchasedAmount = way == 5 ? 1 : ieWord(1 + number / 14);
			inventory.AddStoreItem(item, way == 5 ? StoreActionType::Steal : StoreActionType::BuySell);
			if (item->PurchasedAmount || item->AmountInStock) continue;
			store->RemoveItem(item);
			delete item;
		}
	}
	int wanted = 0;
	for (const STOItem* item : store->items) wanted += item->PurchasedAmount;
	Committed(s, "stores", "used_" + name + ".sto", saved());
	s.Line("{} wanted {}", store->items.size(), wanted);
}

// The bag WBAG of BagWith (WSWORD, WRING) in bg2, into which two more things go: 12 arrows, then WRING with all flags. WSWORD is taken out. stores/bag.sto
static void SavedBag(VectorFile& file)
{
	GameWorld("bg2", 8719, { { "wbag.sto", BagWith({ "WSWORD", "WRING" }) } });
	Section s(file, "a saved bag", Section::ALL);
	Store* bag = gamedata->GetStore(ResRef("WBAG"));
	const auto arrows = Piece("WARROW", { 12, 0, 0 }, 20);
	bag->AddItem(arrows.get());
	const auto ring = Piece("WRING", { 1, 2, 3 }, 0, 0xffffffff);
	bag->AddItem(ring.get());
	STOItem* sword = bag->items[0];
	bag->RemoveItem(sword);
	delete sword;
	const path_t path = core->config.CachePath + "/saved.sto";
	SaveStore(path, bag);
	Committed(s, "stores", "bag.sto", ReadAll(path));
}

// Open point 7. formats/gam/<game>.gam, whose second member leaves. The line: how many others the game has before and after, then those of the saved file, its size and hash, and how C++ ends when it loads that file.
static void WhoLeft(VectorFile& file, const std::string& name)
{
	GameEngine(name, 8717);
	Section s(file, "a saved game that somebody left in " + name, Section::ALL);
	LoadGame(GameFile(name));
	Game* game = core->GetGame();
	const int before = game->GetNPCCount();
	game->LeaveParty(game->GetPC(1, false), false);
	const std::string saved = SavedGame();
	s.Line("others {} {} in the file {} {}", before, game->GetNPCCount(), At(saved, gamOthersAt + 4), SizeAndHash(saved));
	s.Line("loaded again {}", LoadsOrNot(saved));
}

// D1213. ar0100 in the world of iwd2 with members at 600,900 and 400,400, of whom the second leaves: how many actors the area has, and how many its saved file, with size and hash.
static void WhoLeftTheArea(VectorFile& file)
{
	Map* map = GameWorld("iwd2", 8717);
	Section s(file, "the saved area of somebody who left in iwd2", Section::ALL);
	AddMember(map, Point(600, 900));
	core->GetGame()->LeaveParty(AddMember(map, Point(400, 400)));
	const std::string bytes = SavedArea(map);
	s.Line("actors {} in the file {} {}", map->GetActorCount(true), WordAt(bytes, 0x58), SizeAndHash(bytes));
}

// formats/gam/iwd.gam, whose second member gets names with a letter that the encoding does not have, in turn: none, the own name, the folder of his sounds. The name and the folder in the saved game, and the header of the exported character.
static void UnknownLetters(VectorFile& file)
{
	GameEngine("iwd", 8717);
	Section s(file, "names with a letter that is not in the encoding", Section::ALL);
	LoadGame(GameFile("iwd"));
	Actor* who = core->GetGame()->GetPC(1, false);
	who->LongStrRef = ieStrRef::INVALID;
	const auto hex = [](const std::string& bytes) {
		std::string text;
		for (const char byte : bytes) text += fmt::format("{:02x}", uint8_t(byte));
		return text;
	};
	for (const int wrong : { 0, 1, 2 }) {
		who->SetName(wrong == 1 ? u"Zo\u00eb \u0141uk" : u"Zo\u00eb Luk", 0);
		who->PCStats->SoundFolder = wrong == 2 ? u"\u0141ady" : u"Lady";
		const std::string saved = SavedGame();
		const size_t second = At(saved, 0x20) + 0x180;
		s.Line("{} name {} folder {}", wrong, hex(saved.substr(second + 0xc0, 32)), hex(saved.substr(second + 0x160, 32)));
		const std::string character = SavedActor(who, true);
		s.Line("{} character {}", wrong, hex(character.substr(0, character.find("CRE V"))));
	}
}

// D1194. formats/gam/bg2.gam whose second member has no creature inside and a name without a file ("missing"), or a creature with another signature ("damaged"), and the same for the other one, whose file is missing.
static void KnownMissingMember(VectorFile& file)
{
	GameEngine("bg2", 8717);
	Section s(file, "a saved game with a member without a creature (D1194)", Section::ALL);
	const std::string bytes = GameFile("bg2");
	const size_t second = At(bytes, 0x20) + 0x160;
	const auto run = [&](const char* title, const std::string& changed) { s.Line("{} {}", title, LoadsOrNot(changed)); };
	run("as it is", bytes);
	std::string missing = Patched(bytes, second + 4, 0);
	run("missing", missing.replace(second + 12, 8, std::string("NOFILE\0\0", 8)));
	std::string damaged = bytes;
	run("damaged", damaged.replace(At(bytes, second + 4), 4, "XXXX"));
	std::string other = bytes;
	run("other", other.replace(At(bytes, gamOthersAt) + 12, 8, std::string("NOFILE\0\0", 8)));
}

// D1208. formats/gam/iwd2.gam with 0 and 1 for the mode Heart of Fury: the mode after loading, and the number in the saved file.
static void KnownHardMode(VectorFile& file)
{
	GameEngine("iwd2", 8717);
	Section s(file, "the mode Heart of Fury in a saved game (D1208)", Section::ALL);
	for (const int mode : { 0, 1 }) {
		LoadGame(Patched(GameFile("iwd2"), gamLocationsAt, mode));
		s.Line("{} loaded {} saved {}", mode, int(core->GetGame()->HOFMode), At(SavedGame(), gamLocationsAt));
	}
}

// D1209. formats/gam/bg2.gam, which has two members, with 1 to 6 places for the way back ("back") or on the other plane ("plane"), which stand behind the rest: how C++ ends when it loads the file.
static void KnownPlaces(VectorFile& file)
{
	GameEngine("bg2", 8717);
	Section s(file, "more saved places than members (D1209)", Section::ALL);
	for (const std::string kind : { "back", "plane" }) {
		for (uint32_t count = 1; count <= 6; ++count) {
			const std::string bytes = GameFile("bg2");
			const size_t at = kind == "back" ? gamLocationsAt : 0x78;
			std::string changed = Patched(Patched(bytes, at, uint32_t(bytes.size())), at + 4, count);
			for (uint32_t i = 0; i < count; ++i) changed += std::string("AR0100\0\0", 8) + Number(100 * (i + 1));
			s.Line("{} {} {}", kind, count, LoadsOrNot(changed));
		}
	}
}

// D1210. The variable whose name PST writes with a space is 3. The lines: what a script reads before it is saved and after it was loaded, and all variables of that game with this beginning, before and after a script sets it to 4.
static void KnownSpace(VectorFile& file)
{
	GameEngine("pst", 8717);
	Section s(file, "the variable of PST with a space in its name (D1210)", Section::ALL);
	const char* const name = "DICTIONARY_GITHZERAI_HJACKNIR";
	const auto reads = [&] { return CheckVariable(core->GetGame(), StringParam(name), "GLOBAL"); };
	const auto all = [&] {
		std::string text;
		for (const auto& key : core->GetGame()->locals.keys()) {
			if (std::string(key.c_str()).size() > 20 && StringView(key.c_str(), 11) == StringView("DICTIONARY_")) text += fmt::format(" {}={}", Text(key), core->GetGame()->locals.find(key)->second);
		}
		return text;
	};
	// scripts of PST cannot make a new variable
	core->GetGame()->locals[ieVariable(name)] = 3;
	s.Line("before {}{}", reads(), all());
	LoadGame(SavedGame());
	s.Line("loaded {}{}", reads(), all());
	SetVariable(core->GetGame(), StringParam(name), 4, "GLOBAL");
	s.Line("set again {}{}", reads(), all());
	LoadGame(SavedGame());
	s.Line("loaded again {}{}", reads(), all());
}

// ---- areas that go (T853 to T856) ----

OPEN(WalksOf, &Movable::randomWalkCounter, int Movable::*);

// The demo game at the time 30000 with the area `current`, one member at 600,900 in it, and the area `other`, none of them with scripts or as it was saved before. `master`: the other one is a master area, as ar0100 always is, and these come first.
static Map* TwoAreas(const char* current, const char* other, uint64_t seed, bool master = false)
{
	for (const char* name : { current, other }) UnlinkFile(PathJoinExt(core->config.CachePath, ResRef(name), "are"));
	Game* game = StartWorld(seed);
	game->GameTime = 30000;
	if (master) game->SetMasterArea(ResRef(other));
	AddMember(DemoArea(current), Point(600, 900));
	Map* second = game->GetMap(ResRef(other), false);
	if (!second) Fail(__LINE__);
	Isolate(second);
	Events();
	return second;
}

static std::string AreasNow()
{
	const Game* game = core->GetGame();
	std::string text;
	for (size_t i = 0; i < game->GetLoadedMapCount(); ++i) text += fmt::format("{}{}", i ? "," : "", Text(game->GetMap(i)->GetScriptRef()));
	return fmt::format("{} other {}", text, Text(game->AnotherArea));
}

static std::string AreasAfterTick()
{
	worldClock += FRAME_MS;
	core->GetGame()->UpdateScripts();
	return AreasNow();
}

static int DropArea(const char* name)
{
	Game* game = core->GetGame();
	return game->DelMap(game->FindMap(ResRef(name)), false);
}

static bool InCache(const char* name)
{
	return FileExists(PathJoinExt(core->config.CachePath, ResRef(name), "are"));
}

// Seed 8720, with the engine of bg2. TwoAreas with ar0100 and ar0110, in which one protagon without scripts stands at 400,400, neutral (128) but for what the title says. The line: the loaded areas and AnotherArea after each of two ticks,
// and if ar0110 is still there, after one more tick in which its reason is over.
// "looks like a pc" has only the modified IE_EA 2, and "was a familiar" only the base 3. "chaser" runs MoveToPoint (23), which is in an invented chase.ids, at the member of ar0100 (open point 16). The member goes back to ar0100.
// Then the area alone without AnotherArea; and ar0110 as a second master area, without AnotherArea and with it, three ticks.
static void AreasThatGo(VectorFile& file)
{
	StartEngine("bg2", { { "chase.ids", "23 MoveToPoint(P:Point*)\n" } });
	Section s(file, "areas that go", Section::ALL);
	struct Reason {
		const char* title;
		std::function<void(Actor*)> begins;
		std::function<void(Actor*)> ends;
	};
	const auto allegiance = [](int ea) { return [ea](Actor* who) { Put(who, { { IE_EA, ea } }); }; };
	const auto nothing = [](Actor*) {};
	const std::vector<Reason> reasons {
		{ "neutral", nothing, nothing },
		{ "enemy", allegiance(EA_ENEMY), nothing },
		{ "pc", allegiance(EA_PC), allegiance(EA_NEUTRAL) },
		{ "familiar", allegiance(EA_FAMILIAR), allegiance(EA_NEUTRAL) },
		{ "ally", allegiance(EA_ALLY), nothing },
		{ "looks like a pc", [](Actor* who) { who->Modified[IE_EA] = EA_PC; }, allegiance(EA_NEUTRAL) },
		{ "was a familiar", [](Actor* who) { who->BaseStats[IE_EA] = EA_FAMILIAR; }, nothing },
		{ "member", [](Actor* who) { core->GetGame()->JoinParty(who, JP_JOIN); }, [](Actor* who) { MoveBetweenAreasCore(who, ResRef("ar0100"), Point(700, 900), -1, true); } },
		{ "kept", [](Actor* who) { core->GetGame()->AddNPC(who); }, nothing },
		{ "exit", [](Actor* who) { who->SetInternalFlag(IF_USEEXIT, BitOp::OR); }, [](Actor* who) { who->SetInternalFlag(IF_USEEXIT, BitOp::NAND); } },
		{ "chaser", [](Actor* who) {
			 who->*Get(RunningAction()) = MakeOrder(23, 0, Point(), false);
			 who->CurrentActionTarget = core->GetGame()->GetPC(0, false)->GetGlobalID();
		 },
		  nothing },
		{ "cutscene", [](Actor* who) { core->SetCutSceneRunner(who); }, [](Actor*) { core->SetCutSceneRunner(nullptr); } },
		{ "limbo", [](Actor* who) { Put(who, { { IE_MC_FLAGS, MC_LIMBO_CREATURE } }); }, [](Actor* who) { Put(who, { { IE_MC_FLAGS, 0 } }); } },
	};
	for (const Reason& reason : reasons) {
		Actor* who = AddCreature(TwoAreas("ar0100", "ar0110", 8720), "protagon", Point(400, 400));
		Put(who, { { IE_EA, EA_NEUTRAL }, { IE_MC_FLAGS, 0 } });
		reason.begins(who);
		std::string text = AreasAfterTick();
		text += " | " + AreasAfterTick();
		if (core->GetGame()->FindMap(ResRef("ar0110")) >= 0) {
			reason.ends(who);
			text += " | over " + AreasAfterTick();
		}
		s.Line("{}: {}", reason.title, text);
	}
	{
		Game* game = StartWorld(8720);
		AddMember(DemoArea("ar0110"), Point(400, 400));
		game->AnotherArea = ResRef();
		s.Line("alone: {}", AreasAfterTick());
	}
	for (const char* before : { "", "AR0500" }) {
		TwoAreas("ar0100", "ar0110", 8720, true);
		core->GetGame()->AnotherArea = ResRef(before);
		std::string text = AreasNow();
		for (int i = 0; i < 3; ++i) text += " | " + AreasAfterTick();
		s.Line("master: {}", text);
	}
}

// Inputs and seed 8721, with the engine of bg2: TwoAreas with ar0110 and ar0100, which goes. The first door is opened, and two things of AnyItem lie at 500,500. Rabbits Who0 to Who14 in ar0100 at 200 + 40 * (n % 8), 700 + 40 * (n / 8), all with the home 1000,800 and alive and neutral if nothing else is said:
// 0 to 3 are dead, and their time is one tick from now, now, now with MC_KEEP_CORPSE, and now for one of AddNPC. 4 to 13 walk at random (the counter is 2): 4 as he is, 5 with MC_IGNORE_RETURN, 6 an enemy, 7 with EA_GOODCUTOFF, 8 without a home, 9 with the home -1,-1, 10 does not walk, 11 out of his schedule,
// 12 dead for one tick more, 13 one of AddNPC. 14 is summoned (EA_CONTROLLED) and selected.
// In ar0110: Near, a familiar of AddNPC at 700,600; Leaves, the same at 800,600 with the action EscapeArea (108); Nowhere, the same at 900,600 but in no area; Here, summoned and selected at 300,600.
// Lines: who is selected before; the answer of DelMap, how many numbers it drew, and the areas; areas/left.are; where those are who are still there, with the area by name, whether they are in one, and whether they know that they are selected; who is selected, and the others;
// then ar0100 again: how many actors are in it, whether its door is open, and the line of the area saved again.
static void WhatAreasLeave(VectorFile& file)
{
	StartEngine("bg2");
	Map* other = TwoAreas("ar0110", "ar0100", 8721);
	Game* game = core->GetGame();
	Map* current = game->GetMap(ResRef("ar0110"), false);
	Section s(file, "what an area leaves behind", Section::ALL);
	Inputs in { 8721 };
	const ieDword now = game->GameTime;
	other->TMap->GetDoor(size_t(0))->SetDoorOpen(true, 0, 0, false);
	for (int i = 0; i < 2; ++i) other->AddItemToLocation(Point(500, 500), AnyItem(in));
	std::vector<Actor*> kept;
	for (int n = 0; n < 15; ++n) {
		Actor* who = AddCreature(other, "rabbit", Point(200 + 40 * (n % 8), 700 + 40 * (n / 8)));
		who->SetScriptName(ieVariable(fmt::format("Who{}", n)));
		who->HomeLocation = n == 8 ? Point() : n == 9 ? Point(-1, -1) : Point(1000, 800);
		Put(who, { { IE_EA, n == 6 ? EA_ENEMY : n == 7 ? EA_GOODCUTOFF : n == 14 ? EA_CONTROLLED : EA_NEUTRAL }, { IE_MC_FLAGS, n == 2 ? MC_KEEP_CORPSE : n == 5 ? MC_IGNORE_RETURN : 0 } });
		if (n < 4 || n == 12) {
			Put(who, { { IE_STATE_ID, STATE_DEAD } });
			who->Timers.removalTime = n == 0 || n == 12 ? now + 1 : now;
		}
		if (n >= 4 && n < 14 && n != 10) who->*Get(WalksOf()) = 2;
		if (n == 11) who->appearance = 0;
		if (n == 3 || n == 13) {
			game->AddNPC(who);
			kept.push_back(who);
		}
		if (n == 14) {
			Put(who, { { IE_SEX, SEX_SUMMON } });
			game->SelectActor(who, true, SELECT_QUIET);
		}
	}
	int x = 700;
	for (const char* name : { "Near", "Leaves", "Nowhere", "Here" }) {
		Actor* who = AddCreature(current, "rabbit", Point(name == std::string("Here") ? 300 : x, 600));
		x += 100;
		who->SetScriptName(ieVariable(name));
		kept.push_back(who);
		if (name == std::string("Here")) {
			Put(who, { { IE_SEX, SEX_SUMMON }, { IE_EA, EA_CONTROLLED } });
			game->SelectActor(who, true, SELECT_QUIET);
			continue;
		}
		Put(who, { { IE_EA, EA_FAMILIAR } });
		game->AddNPC(who);
		if (name == std::string("Leaves")) who->*Get(RunningAction()) = MakeOrder(108, 0, Point(), false);
		if (name == std::string("Nowhere")) {
			current->RemoveActor(who);
			who->SetMap(nullptr);
		}
	}
	const auto names = [](const auto& actors) {
		std::string text;
		for (const Actor* who : actors) text += fmt::format(" {}", Text(who->GetScriptName()));
		return text;
	};
	s.Line("selected{}", names(game->selected));
	Seed(8721);
	const int answer = DropArea("ar0100");
	const int draws = Draws();
	s.Line("answer {} draws {} {}", answer, draws, AreasNow());
	Committed(s, "areas", "left.are", ReadAll(PathJoinExt(core->config.CachePath, ResRef("ar0100"), "are")));
	for (const Actor* who : kept) s.Line("{} {} area {} {} selected {}", Text(who->GetScriptName()), Str(who->Pos), Text(who->AreaName), who->GetCurrentArea() ? "inside" : "outside", int(who->Selected));
	s.Line("selected{}", names(game->selected));
	std::vector<Actor*> others;
	for (int i = 0; i < game->GetNPCCount(); ++i) others.push_back(game->GetNPC(i));
	s.Line("others{}", names(others));
	Map* again = game->GetMap(ResRef("ar0100"), false);
	s.Line("again {} door {} {}", again->GetActorCount(true), int(again->TMap->GetDoor(size_t(0))->IsOpen()), SizeAndHash(SavedArea(again)));
}

// Seed 8722, with the engine of bg2: TwoAreas with ar0110 and ar0100, whose first door is opened before the area goes. It comes back, gets the flag AF_NOSAVE, and goes again. Then it comes back once more.
// The lines: whether the door is open, then the answer of DelMap and whether the cache has a file of the area.
static void AreasNotSaved(VectorFile& file)
{
	StartEngine("bg2");
	Map* area = TwoAreas("ar0110", "ar0100", 8722);
	Section s(file, "areas that are not saved", Section::ALL);
	const auto door = [&] { return int(area->TMap->GetDoor(size_t(0))->IsOpen()); };
	s.Line("first door {}", door());
	area->TMap->GetDoor(size_t(0))->SetDoorOpen(true, 0, 0, false);
	for (const char* title : { "second", "third" }) {
		const int answer = DropArea("ar0100");
		s.Line("goes {} file {}", answer, int(InCache("ar0100")));
		area = core->GetGame()->GetMap(ResRef("ar0100"), false);
		s.Line("{} door {} flags {}", title, door(), int(area->AreaFlags));
		area->AreaFlags |= AF_NOSAVE;
	}
}

// D1190. Seed 8723: TwoAreas of bg2 with ar0100 and ar0110, and ar0120, a copy of ar0110. Nobody is in the last two: the areas after each of three ticks.
static void KnownThreeAreas(VectorFile& file)
{
	StartEngine("bg2", { { "ar0120.are", Patched(ReadAll(RepoPath("demo/override/ar0110.are")), 0x58, 0, 2) } });
	TwoAreas("ar0100", "ar0110", 8723);
	Section s(file, "three areas of which two can go (D1190)", Section::ALL);
	if (!core->GetGame()->GetMap(ResRef("ar0120"), false)) Fail(__LINE__);
	for (int i = 0; i < 3; ++i) s.Line("{}", AreasAfterTick());
}

// The file of spawns of ar0110 in D1191, with %d for IE_EA
static const char* const leavingFile = R"([spawn_main]
exit=out
[out]
critters=left
[left]
cre_file=rabbit
spec_qty=99
create_qty=1
spawn_point=[300.300:0]
ignore_can_see=1
ai_ea=%d
)";

// D1191. Seed 8723: TwoAreas of bg2 with ar0100 and ar0110, whose file of spawns brings a rabbit when the party leaves. First a neutral one, while a creature in limbo keeps the area for three ticks. Then one of the party (EA_PC), who keeps the area himself.
// The time goes on by 16 before each tick, as spawns can come again after 15 (IniSpawn.cpp:538).
// The lines: the file, and after each tick whether ar0110 is loaded, and how many rabbits it or its saved file has.
static void KnownLeavingSpawns(VectorFile& file)
{
	StartEngine("bg2");
	Section s(file, "spawns for leaving in an area that stays (D1191)", Section::ALL);
	std::istringstream lines(leavingFile);
	for (std::string line; std::getline(lines, line);) s.Line("ini {}", line);
	const std::string dir = worldDir + "/leaving";
	if (!MakeDirectories(dir)) Fail(__LINE__);
	if (!gamedata->AddSource(dir, "leaving", PLUGIN_RESOURCE_DIRECTORY, RM_USE_EMPTY_SOURCE)) Fail(__LINE__);
	for (const int ea : { EA_NEUTRAL, EA_PC }) {
		std::string text = leavingFile;
		WriteAll(dir + "/ar0110.ini", text.replace(text.find("%d"), 2, fmt::format("{}", ea)));
		Map* other = TwoAreas("ar0100", "ar0110", 8723);
		delete other->INISpawn;
		other->INISpawn = new IniSpawn(other, ResRef("ar0110"));
		Actor* limbo = ea == EA_NEUTRAL ? AddCreature(other, "protagon", Point(400, 400)) : nullptr;
		if (limbo) Put(limbo, { { IE_EA, EA_NEUTRAL }, { IE_MC_FLAGS, MC_LIMBO_CREATURE } });
		for (int i = 0; i < 4; ++i) {
			if (limbo && i == 3) Put(limbo, { { IE_MC_FLAGS, 0 } });
			core->GetGame()->GameTime += 16;
			AreasAfterTick();
			const bool there = core->GetGame()->FindMap(ResRef("ar0110")) >= 0;
			// the header of an area of BG2 has the number of actors at 0x58
			const int actors = there ? other->GetActorCount(true) : WordAt(ReadAll(PathJoinExt(core->config.CachePath, ResRef("ar0110"), "are")), 0x58);
			s.Line("{} there {} rabbits {}", ea, int(there), actors - (limbo ? 1 : 0));
		}
	}
}

// D1192. Seed 8723: the demo with ar0100 and ar0110, which goes, and a familiar of AddNPC in ar0100, with a member and without one.
static void KnownFamiliar(VectorFile& file)
{
	StartEngine("bg2");
	Section s(file, "a familiar without a party when an area goes (D1192)", Section::ALL);
	for (const bool member : { true, false }) {
		Game* game = StartWorld(8723);
		Map* map = DemoArea();
		if (member) AddMember(map, Point(600, 900));
		Actor* familiar = AddCreature(map, "rabbit", Point(700, 600));
		Put(familiar, { { IE_EA, EA_FAMILIAR } });
		game->AddNPC(familiar);
		Isolate(game->GetMap(ResRef("ar0110"), false));
		s.Line("{} member {}", int(member), CrashOrNot([&] { DropArea("ar0110"); }));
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
	World(file, "saved known member", [&] { KnownMissingMember(file); });
	World(file, "saved known mode", [&] { KnownHardMode(file); });
	World(file, "saved known places", [&] { KnownPlaces(file); });
	World(file, "saved known space", [&] { KnownSpace(file); });
	World(file, "saved known three areas", [&] { KnownThreeAreas(file); });
	World(file, "saved known leaving spawns", [&] { KnownLeavingSpawns(file); });
	World(file, "saved known familiar", [&] { KnownFamiliar(file); });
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
	for (const std::string game : { "demo", "bg1", "bg2", "tob", "iwd", "iwd2", "pst", "0 - bg1" }) World(file, "saved loaded games " + game, [&] { LoadedGames(file, game); });
	for (const auto& game : games) World(file, "saved changed games " + game, [&] { ChangedGames(file, game); });
	World(file, "saved changed demo", [&] { ChangedDemoGame(file); });
	for (const std::string game : { "bg2", "iwd2", "pst" }) World(file, "saved leaving " + game, [&] { WhoLeft(file, game); });
	const std::vector<std::pair<std::string, std::string>> stores { { "v0", "bg1" }, { "v1", "bg2" }, { "v9", "iwd2" }, { "v11", "pst" } };
	for (const auto& store : stores) World(file, "saved stores " + store.first, [&] { SavedStores(file, store.first, store.second); });
	World(file, "saved bag", [&] { SavedBag(file); });
	World(file, "saved areas that go", [&] { AreasThatGo(file); });
	World(file, "saved areas left", [&] { WhatAreasLeave(file); });
	World(file, "saved areas not saved", [&] { AreasNotSaved(file); });
	World(file, "saved area left", [&] { WhoLeftTheArea(file); });
	World(file, "saved unknown letters", [&] { UnknownLetters(file); });
}

#endif
