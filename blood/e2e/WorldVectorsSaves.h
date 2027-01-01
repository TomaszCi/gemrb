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

static void KnownSaves(VectorFile& file)
{
	for (const std::string game : { "bg1", "bg2", "iwd", "iwd2", "pst" }) World(file, "saved known creatures " + game, [&] { KnownWaiting(file, game); });
}

static void SavedVectors(VectorFile& file)
{
	const std::vector<std::string> games { "bg1", "bg2", "iwd", "iwd2", "pst" };
	for (size_t i = 0; i < games.size(); ++i) World(file, "saved creatures " + games[i], [&] { SavedCreatures(file, games[i], 8701 + i); });
	for (size_t i = 0; i < games.size(); ++i) World(file, "saved changed creatures " + games[i], [&] { ChangedCreatures(file, games[i], 8706 + i); });
	World(file, "saved changed creatures how", [&] { BooksOfHow(file); });
	for (const auto& game : games) World(file, "saved characters " + game, [&] { ExportedCharacters(file, game); });
}

#endif
