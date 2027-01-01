// SPDX-FileCopyrightText: 2026 Contributors to the GemRB project <https://gemrb.org>
//
// SPDX-License-Identifier: GPL-2.0-or-later

// The vectors for projectiles from files (T710), what they hit (T711), stopped time and the start of the projectile of an attack (T712), explosions (T713), traps of areas (T714), casts (T715 and T716), items that are used (T717), sparks, animations made of others and portals (T718), overlays and drawn projectiles (T719), and T625 for D960, D961, D963 to D967 and D969 to D973. WorldVectors.h includes this file behind WorldVectorsState.h.
//
// The sections have the groups, cases, words and steps of WorldVectorsCombat.h, with the files of tests/resources/projectiles. make.py there explains them. More words:
//   a%persistent=b         LastTargetPersistent, for which the projectile of an attack starts
//   a%waits=n[,changes]    the projectile n waits for the picture of his attack
//   :TimeStop=n            the time is stopped for n ticks
//   a%book=SPELL/n,SPELL2/n   he knows these spells and has memorized each n times
//   a%has=place,ITEM,charges,charges of the second ability   an item in the inventory, with the places of WorldVectors9.h
//   a%aura=n  a%spell=SPELL   the ticks until his next cast, the spell that he casts
//   :AreaType=n  :AreaFlags=n   the fields of the area
//   :Launch=1              the traps of the first door and of the first region launch at 610,870 and 650,930
// Changes of a projectile have "," between them:
//   speed=n  form=n  delay=n  shake=n  level=n    ext=n  travel=n  flags=n   these bits are added
//   ids=type/value/type2/value2   fail=SPELL  well=SPELL
//   fx=power/primary/secondary/source/resource/resistance/flags   TwoEffects with these fields in both, and the caster as their own
//   goal=x.y               SetTarget with this place after the start
//   image=NAME             the picture of the flight
//   area=flags/trigger/radius/delay/count/cone/more   the area, with "more" for the flags of areapro.2da. The next ones need an area
//   bend=n  aim=n  spark=color  pulse=color/speed   sequence=n, that of the picture  shadow=NAME/sequence   palette=NAME  colors=n/n/n/n/n/n/n   light=strength/width/height
//   figure=n               the animation of the fragments. It needs an area
//   dice=n/size  tile=x/y  parts=target/fragment  color=n   spread=NAME/SECOND/CENTER, "-" for none
// More steps. Each goes on with the projectiles that fly, and nothing takes them away:
//   launch:a:n:where[:changes]   AddProjectile from the place of a, who is the caster, or "door" the first door, or "-" nobody, from 600,900. "where" is an actor, "~" and an actor who is not followed, or x.y
//   fly[:ms]               one FlightTick with this time, 66 without it. There is no line if nothing flies any more, or if a projectile begins to explode or waits for somebody
//   skip:n                 n of these, in one line
//   hit:a:n:b[:changes]    launch, and then up to 40 ticks. The answer is the number of ticks
//   rolls:a:n:b:times[:changes]   hit so many times: "h" for each time that the spell WPRAY2 comes, or else "m"
//   starts:a:n             for each direction of a: the place and the height of the projectile n that he launches at 100,100. They are taken away
//   goes:a                 a goes out of the area
//   shake:n                SetScreenShake, and the timer begins now
//   timer:ms               GlobalTimer::Update: its answer
//   attacks:a:n            n ticks of 33 ms with UpdateActorState and UpdateDrawingState: "tick:looks", see LooksOf, for each that changes something, "+" the random numbers, and the projectiles in the tick that launches one. The "draws" of the line do not count these
//   burn:n                 up to n ticks, until nothing flies any more: their number, a hash of the lines of the ticks where nobody is hit and nothing is drawn, and the other lines. A line is "<tick><projectiles> draws <n><events>"
//   puts:a:x.y             a stands there now
//   seed:n                 Seed
//   enters:trapped[:abc]   the fight goes on in this area, with nobody but these. The seed is 1 then. The answer has the numbers of the projectiles in the list that wait for somebody, and of the others with an area,
//                          then for each its place in the list, caster, level and effects
//   traps                  only the numbers of enters
//   with:word              a word, for somebody who comes later
// Steps for pictures, each with a line "<step> = <answer> draws <n><events>". They need showsPictures. Nothing is taken away except by "draws":
//   sparkle:ticks:color:kind:x.y[:figure[:height]]   Sparkle: the answer is SparksText
//   fade:x.y:forced        FadeSparkle: the same
//   cell:NAME:x.y[:pair]   GetVEFObject, at this place, and AddVVCell: the answer is CellsText
//   gate:trapped           the first region is a portal with these bits
//   halts:n                the time is stopped for n ticks
//   view[:ticks[:ms[:x.y]]]   the clock and the time go on, 1 and 66 without them. DrawPortal for each open portal, and DrawMap from this corner of the area: ViewText
//   draws:n[:x.y]          n times a FlightTick, and Draw for each projectile: DrawsText. The sparks of the area are taken away then
//   given:a:n              from now on his effects set these bits of IE_SANCTUARY
//   wears:a:stat=n[+stat=n]:ticks   these are his base stats, RefreshEffects, and then as "cells"
//   overlay:a:n            SetOverlay, and then the same
//   cells:a:ticks          UpdateDrawingState in each tick: the scripted animations of a, as CellText
// The steps for casts and items are like those of WorldVectorsCombat.h: their projectiles are taken away, and so are those of a "launch" before them. An object is an actor, "door" or "region", the first ones, or x.y.
//   casts:a:SPELL:object[:how[:level]]   CastSpell or CastSpellPoint, with "d" to take it from the book, "i" at once, "u" without a check. First the duration, then see CastText
//   ends:a[:level[:how]]   CastSpellEnd for a target and CastSpellPointEnd for a place, "k" keeps the stance, "o" and "p" are for the one with an object or a place, whatever the target is
//   direct:a:SPELL:object:level[:how]   DirectlyCastSpell or DirectlyCastSpellPoint with "d" and "k"
//   uses:a:place:ability:object[:flags]   UseItem or UseItemPoint: its answer
//   applies:SPELL:a:x.y:level   ApplySpellPoint
//   aura:a  fails:a        AuraPolluted; GetSpellFailure for wizards and for others
//   rests:n                CastOnRest, at once with 1: its answer and what the books of the members have left
// A line is "<step> = <answer><projectiles> |<what changed> draws <n><events>", with the projectiles as in FlightsOf, and what changed as in WorldVectorsCombat.h but without the game.

#ifndef WORLD_VECTORS_PROJECTILES_H
#define WORLD_VECTORS_PROJECTILES_H

OPEN(FlightLevel, &Projectile::Level, int Projectile::*);
OPEN(TimerStart, &GlobalTimer::startTime, tick_t GlobalTimer::*);
OPEN(EntriesOf, &VEFObject::entries, std::vector<ScheduleEntry> VEFObject::*);
OPEN(ShowPortal, &Map::DrawPortal, void (Map::*)(const InfoPoint*, int));
OPEN(DrawSpark, &Projectile::drawSpark, int Projectile::*);
OPEN(LifeOfSparks, &Particles::timetolive, ieDword Particles::*);
OPEN(BoxOfSparks, &Particles::pos, Region Particles::*);
OPEN(TypeOfSparks, &Particles::type, ieByte Particles::*);
OPEN(PathOfSparks, &Particles::path, ieByte Particles::*);
OPEN(SpawnOfSparks, &Particles::spawn_type, ieByte Particles::*);
OPEN(ColorOfSparks, &Particles::colorIdx, ieByte Particles::*);
OPEN(RestSpellsOf, &Game::CastOnRest, bool (Game::*)(bool) const);

static void ChangeProjectile(Projectile& pro, const std::vector<std::string>& changes, size_t first)
{
	for (size_t i = first; i < changes.size(); ++i) {
		const size_t equals = changes[i].find('=');
		const std::string name = changes[i].substr(0, equals);
		const std::string value = changes[i].substr(equals + 1);
		const auto parts = SplitBy(value, '/');
		const auto number = [&](size_t n) { return ieDword(FieldNumber(parts, n)); };
		const auto text = [&](size_t n) { return ResRef(n < parts.size() ? WithoutDash(parts[n]) : ""); };
		if (name == "area") {
			// one of its own, as those of a kind share theirs
			auto area = pro.Extension ? MakeHolder<ProjectileExtension>(*pro.Extension) : MakeHolder<ProjectileExtension>();
			area->AFlags = number(0);
			area->TriggerRadius = ieWord(number(1));
			area->ExplosionRadius = ieWord(number(2));
			area->Delay = ieWord(number(3));
			area->ExplosionCount = ieByte(number(4));
			area->ConeWidth = ieWord(number(5));
			area->APFlags = number(6);
			pro.Extension = area;
		} else if (name == "dice") {
			pro.Extension->DiceCount = ieWord(number(0));
			pro.Extension->DiceSize = ieWord(number(1));
		} else if (name == "tile") {
			pro.Extension->tileCoord = Point(int(number(0)), int(number(1)));
		} else if (name == "parts") {
			pro.Extension->ExplProjIdx = ieWord(number(0));
			pro.Extension->FragProjIdx = ieWord(number(1));
		} else if (name == "color") {
			pro.Extension->ExplColor = ieWord(number(0));
		} else if (name == "spread") {
			pro.Extension->Spread = text(0);
			pro.Extension->Secondary = text(1);
			pro.Extension->VVCRes = text(2);
		} else if (name == "figure") {
			pro.Extension->FragAnimID = ieWord(number(0));
		} else if (name == "bend") {
			pro.*Get(FlightBend()) = int(number(0));
		} else if (name == "aim") {
			pro.Aim = ieByte(number(0));
		} else if (name == "spark") {
			pro.SparkColor = number(0);
		} else if (name == "pulse") {
			// the bytes of the file
			pro.RGB = Color::FromABGR(number(0));
			pro.ColorSpeed = ieWord(number(1));
		} else if (name == "sequence") {
			pro.Seq1 = ieByte(number(0));
		} else if (name == "shadow") {
			pro.BAMRes2 = text(0);
			pro.Seq2 = ieByte(number(1));
		} else if (name == "palette") {
			pro.PaletteRes = text(0);
		} else if (name == "colors") {
			for (int n = 0; n < 7; ++n) pro.Gradients[n] = ieByte(number(n));
		} else if (name == "light") {
			pro.LightZ = ieWord(number(0));
			pro.LightX = ieWord(number(1));
			pro.LightY = ieWord(number(2));
		} else if (name == "image") {
			pro.BAMRes1 = text(0);
		} else if (name == "speed") {
			pro.Speed = ieWord(number(0));
		} else if (name == "form") {
			pro.form = int(number(0));
		} else if (name == "delay") {
			// without the flag that SetDelay sets
			pro.*Get(FlightDelay()) = int(number(0));
		} else if (name == "shake") {
			pro.Shake = ieWord(number(0));
		} else if (name == "level") {
			pro.SetCaster(pro.GetCaster(), int(number(0)));
		} else if (name == "ext") {
			pro.ExtFlags |= number(0);
		} else if (name == "travel") {
			pro.travelData.flags |= number(0);
		} else if (name == "flags") {
			pro.SFlags |= number(0);
		} else if (name == "ids") {
			pro.IDSType = ieWord(number(0));
			pro.IDSValue = ieWord(number(1));
			pro.IDSType2 = ieWord(number(2));
			pro.IDSValue2 = ieWord(number(3));
		} else if (name == "fail") {
			pro.failureSpell = ResRef(value);
		} else if (name == "well") {
			pro.successSpell = ResRef(value);
		} else if (name == "fx") {
			EffectQueue queue;
			const EffectQueue two = TwoEffects();
			auto iter = two.GetFirstEffect();
			while (const Effect* one = two.GetNextEffect(iter)) {
				auto fx = std::make_unique<Effect>(*one);
				fx->Power = number(0);
				fx->PrimaryType = number(1);
				fx->SecondaryType = number(2);
				fx->SourceRef = ResRef(parts.size() > 3 ? WithoutDash(parts[3]) : "");
				fx->Resource = ResRef(parts.size() > 4 ? WithoutDash(parts[4]) : "");
				fx->Resistance = number(5);
				fx->SourceFlags = number(6);
				fx->Projectile = pro.GetType();
				fx->CasterID = pro.GetCaster();
				queue.AddEffect(std::move(fx));
			}
			pro.SetEffects(std::move(queue));
		} else if (name != "goal") {
			fprintf(stderr, "no change: %s\n", name.c_str());
			Fail(__LINE__);
		}
	}
}

static Point DottedPoint(const std::string& text)
{
	const auto parts = SplitBy(text, '.');
	return Point(std::stoi(parts.at(0)), std::stoi(parts.at(1)));
}

static std::unique_ptr<Projectile> ProjectileFor(const Scriptable* caster, int number)
{
	auto pro = core->GetProjectileServer()->GetProjectileByIndex(number);
	pro->SetCaster(caster ? caster->GetGlobalID() : 0, 7);
	return pro;
}

static Scriptable* CasterOf(const Fight& fight, const std::string& letter)
{
	if (letter == "door") return fight.map->TMap->GetDoor(size_t(0));
	return PersonOf(fight, letter);
}

static void Launch(const Fight& fight, const std::vector<std::string>& parts)
{
	const Scriptable* caster = CasterOf(fight, parts.at(1));
	auto pro = ProjectileFor(caster, int(FieldNumber(parts, 2)));
	const auto changes = parts.size() > 4 ? SplitBy(parts[4], ',') : std::vector<std::string>();
	ChangeProjectile(*pro, changes, 0);
	const Point from = caster ? caster->Pos : Point(600, 900);
	const std::string& where = parts.at(3);
	Projectile* flying = nullptr;
	if (where[0] == '~') {
		flying = fight.map->AddProjectile(std::move(pro), from, PersonOf(fight, where.substr(1))->GetGlobalID(), true);
	} else if (where.find('.') != std::string::npos) {
		flying = fight.map->AddProjectile(std::move(pro), from, DottedPoint(where));
	} else {
		flying = fight.map->AddProjectile(std::move(pro), from, PersonOf(fight, where)->GetGlobalID(), false);
	}
	for (const auto& change : changes) {
		if (change.compare(0, 5, "goal=") == 0) flying->SetTarget(DottedPoint(change.substr(5)));
	}
}

// Whether something flies and nothing is at the point where the next slice begins
static bool StillFlies(Map* map)
{
	const auto& flying = map->*Get(ProjectilesOf());
	return !flying.empty() && std::none_of(flying.begin(), flying.end(), [](const auto& pro) {
		const auto state = (*pro).*Get(FlightState());
		return state == ProjectileState::AWAITING_TRIGGER || state == ProjectileState::EXPLODING || state == ProjectileState::EXPLODING_AGAIN;
	});
}

static void FlightTickOf(Map* map, int ms)
{
	worldClock += ms - 66;
	FlightTick(map);
}

static std::string StartsOf(const Fight& fight, Actor* who, int number)
{
	std::string text;
	auto& flying = fight.map->*Get(ProjectilesOf());
	for (int face = 0; face < MAX_ORIENT; ++face) {
		who->SetOrientation(ClampToOrientation(face), false);
		const Projectile* pro = fight.map->AddProjectile(ProjectileFor(who, number), who->Pos, Point(100, 100));
		text += fmt::format("{}{},{}", text.empty() ? "" : " ", Str(pro->GetPos()), pro->GetZPos());
		flying.clear();
	}
	return text;
}

static std::string AttacksOf(const Fight& fight, Actor* who, int ticks)
{
	std::string text;
	std::string before;
	const auto& flying = fight.map->*Get(ProjectilesOf());
	for (int tick = 1; tick <= ticks; ++tick) {
		worldClock += FRAME_MS;
		++core->GetGame()->GameTime;
		const size_t known = flying.size();
		who->UpdateActorState();
		const std::string launched = flying.size() == known ? "" : FlightsOf(fight.map);
		who->UpdateDrawingState();
		const int draws = Draws();
		const std::string looks = LooksOf(who);
		if (looks != before || draws || !launched.empty()) text += fmt::format("{}{}:{}{}{}", text.empty() ? "" : " ", tick, looks, draws ? fmt::format("+{}", draws) : "", launched);
		before = looks;
	}
	return text;
}

static std::string BurnsOf(Map* map, int ticks)
{
	std::string text;
	uint64_t hash = FNV_START;
	int tick = 0;
	while (tick < ticks && !(map->*Get(ProjectilesOf())).empty()) {
		++tick;
		FlightTick(map);
		const std::string flights = FlightsOf(map);
		const int draws = Draws();
		const std::string events = Events();
		const std::string line = fmt::format("{}{} draws {}{}", tick, flights, draws, events);
		if (draws || events.find("effects on") != std::string::npos || events.find("spell ") != std::string::npos) {
			text += " " + line;
		} else {
			hash = Fnv(hash, line + "\n");
		}
	}
	return fmt::format("{} {:016x}{}", tick, hash, text);
}

static std::string TrapsOf(const Map* map)
{
	std::string text;
	const auto& flying = map->*Get(ProjectilesOf());
	for (const int flags : { 0, 1 }) {
		text += flags ? " others" : "waiting";
		proIterator iter = flying.begin();
		while (const Projectile* pro = map->GetNextTrap(iter, flags)) {
			text += fmt::format(" {}", std::distance(flying.begin(), std::find_if(flying.begin(), flying.end(), [&](const auto& one) { return one.get() == pro; })));
		}
	}
	return text;
}

// Loads the area and moves these people there
static std::string EntersOf(Fight& fight, const std::string& name, const std::string& letters)
{
	Map* map = core->GetGame()->GetMap(ResRef(name), true);
	if (!map) Fail(__LINE__);
	Isolate(map);
	map->FillExplored(true);
	map->VisibleBitmap.fill(0xff);
	for (const auto& one : fight.people) {
		if (letters.find(one.first) == std::string::npos) continue;
		const Point place = one.second->Pos;
		fight.map->RemoveActor(one.second);
		map->AddActor(one.second, true);
		one.second->SetPosition(place, false);
	}
	fight.map = map;
	Events();
	Seed(1);
	Draws();
	std::string text = TrapsOf(map);
	int n = 0;
	for (const auto& pro : map->*Get(ProjectilesOf())) text += fmt::format("; {} by {} level {} {}", n++, Id(ScriptID(pro->GetCaster())), (*pro).*Get(FlightLevel()), FullEffects(pro->GetEffects()));
	return text;
}

static bool FlightField(const Fight& fight, Actor* who, const std::string& name, const std::vector<std::string>& parts)
{
	if (name == "persistent") {
		who->objects.LastTargetPersistent = PersonOf(fight, parts[0])->GetGlobalID();
	} else if (name == "waits") {
		auto pro = ProjectileFor(who, int(FieldNumber(parts, 0)));
		ChangeProjectile(*pro, parts, 1);
		who->*Get(AttackProjectile()) = std::move(pro);
	} else if (name == "book") {
		for (const auto& one : parts) {
			const auto times = SplitBy(one, '/');
			const Spell* spell = gamedata->GetSpell(ResRef(times[0]));
			auto page = MakeHolder<CREKnownSpell>();
			page->SpellResRef = ResRef(times[0]);
			page->Level = spell->SpellLevel - 1;
			page->Type = spell->SpellType == IE_SPL_PRIEST ? IE_SPELL_TYPE_PRIEST : spell->SpellType == IE_SPL_INNATE ? IE_SPELL_TYPE_INNATE : IE_SPELL_TYPE_WIZARD;
			(who->spellbook.*Get(AddKnown()))(page, 0);
			who->spellbook.SetMemorizableSpellsCount(9, page->Type, page->Level, false);
			for (int i = 0; i < std::stoi(times.at(1)); ++i) who->spellbook.MemorizeSpell(page, true);
		}
	} else if (name == "has") {
		who->inventory.SetSlotItemRes(ResRef(parts.at(1)), SlotOf(parts[0]), int(FieldNumber(parts, 2)), int(FieldNumber(parts, 3)), 0);
	} else if (name == "aura") {
		who->AuraCooldown = int(FieldNumber(parts, 0));
	} else if (name == "spell") {
		who->SetSpellResRef(ResRef(parts[0]));
	} else {
		return false;
	}
	return true;
}

static bool FlightGame(const std::string& name, int number)
{
	Map* map = core->GetGame()->GetCurrentArea();
	if (name == "TimeStop") {
		core->GetGame()->TimeStop(nullptr, core->GetGame()->GameTime + number);
	} else if (name == "AreaType") {
		map->AreaType = MapEnv(number);
	} else if (name == "AreaFlags") {
		map->AreaFlags = number;
	} else if (name == "Launch") {
		map->TMap->GetDoor(size_t(0))->TrapLaunch = Point(610, 870);
		map->TMap->GetInfoPoint(size_t(0))->TrapLaunch = Point(650, 930);
	} else {
		return false;
	}
	return true;
}

// ---- casts and items ----

static Scriptable* ObjectNamed(const Fight& fight, const std::string& name)
{
	if (name == "region") return fight.map->TMap->GetInfoPoint(size_t(0));
	return CasterOf(fight, name);
}

// What the projectiles of an area have besides the line of a fight, see CastText
static std::string FlyingText(Map* map)
{
	std::string text;
	for (const auto& pro : map->*Get(ProjectilesOf())) {
		text += fmt::format("; {} from {} to {} speed {} level {}", pro->GetType(), Str(pro->GetPos()), Str(pro->GetDestination()), pro->Speed, (*pro).*Get(FlightLevel()));
		const EffectQueue& queue = pro->GetEffects();
		auto iter = queue.GetFirstEffect();
		while (const Effect* fx = queue.GetNextEffect(iter)) {
			text += fmt::format(" {}:{}d{} save {:x}+{}{} target {} slot {}", fx->Opcode, fx->DiceThrown, fx->DiceSides, fx->SavingThrowType, int32_t(fx->SavingThrowBonus), fx->IsSaveForHalfDamage ? " half" : "", int(fx->Target), int32_t(fx->InventorySlot));
		}
	}
	return text;
}

// The spell and its ability, the target and the place, the ticks of the aura and the changes of a wild surge. Then who has a last trigger or was the target of a spell, and what he says above his head, the favourite spell, and what the projectiles have besides the line:
// number, place, goal, speed, level, and for each effect its opcode, dice, saving throw with its bonus, "half" if it halves, target and slot
static std::string CastText(const Fight& fight, const Scriptable* caster)
{
	const auto& last = caster->objects;
	std::string text = fmt::format("is {}/{} to {} at {} aura {}", Text(caster->SpellResRef), caster->SpellHeader, Id(ScriptID(last.LastSpellTarget)), Str(last.LastTargetPos), caster->AuraCooldown);
	const Actor* who = Scriptable::As<Actor>(caster);
	if (who) {
		const auto& mods = who->wildSurgeMods;
		text += fmt::format(" surge {}/{}/{}/{}/{}/{}", mods.num_castings, mods.projectile_id, mods.projectile_speed_mod, mods.saving_throw_mod, mods.target_change_type, mods.target_type);
	}
	for (const auto& one : fight.people) {
		const Scriptable* other = one.second;
		if (other->objects.LastTrigger) text += fmt::format(" {} saw {}", one.first, Id(ScriptID(other->objects.LastTrigger)));
		if (other->objects.LastSpellOnMe != 0xffffffff) text += fmt::format(" on {} {}", one.first, other->objects.LastSpellOnMe);
		if (!other->overHead.GetText().empty()) text += fmt::format(" {} says {}", one.first, Shown(other->overHead.GetText()));
	}
	if (who && who->PCStats) text += fmt::format(" favourite {}*{}", Text(who->PCStats->FavouriteSpells[0].first), who->PCStats->FavouriteSpells[0].second);
	return text + FlyingText(fight.map);
}

// False if this is none of these steps
static bool CastStep(const Fight& fight, const std::vector<std::string>& parts, std::string& answer)
{
	const std::string& name = parts[0];
	const auto text = [&](size_t i) { return i < parts.size() ? parts[i] : ""; };
	const auto has = [&](size_t i, char letter) { return text(i).find(letter) != std::string::npos; };
	const auto isPlace = [&](size_t i) { return parts.at(i).find('.') != std::string::npos; };
	const auto number = [&](size_t i) { return int(FieldNumber(parts, i)); };
	if (name == "rests") {
		const Game* game = core->GetGame();
		answer = fmt::format("{}", int((game->*Get(RestSpellsOf()))(number(1) != 0)));
		for (const auto& one : fight.people) {
			if (!one.second->InParty) continue;
			answer += fmt::format(" {}", one.first);
			for (const char* spell : { "HLIGHT", "HGREAT", "HALL", "HREST", "HSELF" }) answer += fmt::format(" {}", one.second->spellbook.CountSpells(ResRef(spell), 0xffffffff, 0));
		}
		return true;
	}
	if (name == "applies") {
		Scriptable* caster = ObjectNamed(fight, parts.at(2));
		launchesAtPoint = true;
		core->ApplySpellPoint(ResRef(parts[1]), fight.map, DottedPoint(parts.at(3)), caster, number(4));
		launchesAtPoint = false;
		answer = CastText(fight, caster);
		return true;
	}
	static const std::set<std::string> steps { "casts", "ends", "direct", "uses", "aura", "fails" };
	if (!steps.count(name)) return false;
	Scriptable* caster = ObjectNamed(fight, parts.at(1));
	Actor* who = Scriptable::As<Actor>(caster);
	std::string result = "-";
	if (name == "casts") {
		const bool deplete = has(4, 'd');
		const bool instant = has(4, 'i');
		const bool unchecked = has(4, 'u');
		caster->SetSpellResRef(ResRef(parts.at(2)));
		result = fmt::format("{}", isPlace(3) ? caster->CastSpellPoint(DottedPoint(parts[3]), deplete, instant, unchecked, number(5)) : caster->CastSpell(ObjectNamed(fight, parts[3]), deplete, instant, unchecked, number(5)));
	} else if (name == "ends") {
		if (has(3, 'o') || (caster->objects.LastSpellTarget && !has(3, 'p'))) {
			caster->CastSpellEnd(number(2), has(3, 'k'));
		} else {
			caster->CastSpellPointEnd(number(2), has(3, 'k'));
		}
	} else if (name == "direct") {
		if (isPlace(3)) {
			caster->DirectlyCastSpellPoint(DottedPoint(parts[3]), ResRef(parts[2]), number(4), has(5, 'k'), has(5, 'd'));
		} else {
			caster->DirectlyCastSpell(ObjectNamed(fight, parts[3]), ResRef(parts[2]), number(4), has(5, 'k'), has(5, 'd'));
		}
	} else if (name == "uses") {
		const ieDword slot = SlotOf(parts.at(2));
		result = fmt::format("{}", int(isPlace(4) ? who->UseItemPoint(slot, number(3), DottedPoint(parts[4]), number(5)) : who->UseItem(slot, number(3), ObjectNamed(fight, parts[4]), number(5))));
	} else if (name == "aura") {
		result = fmt::format("{}", int(caster->AuraPolluted()));
	} else {
		result = fmt::format("{} {}", int32_t(who->GetSpellFailure(true)), int32_t(who->GetSpellFailure(false)));
	}
	answer = result + " " + CastText(fight, caster);
	return true;
}

// ---- pictures ----

static std::string Listed(const std::vector<std::string>& parts, const char* between)
{
	std::string text;
	for (const auto& one : parts) text += (text.empty() ? "" : between) + one;
	return text.empty() ? "-" : text;
}

// For each: its box, type, path, way to spawn, color, phase, end of its time, number of sparks alive and the hash of all states, as in Sparks
static std::string SparksText(Map* map)
{
	std::vector<std::string> parts;
	for (const Particles* sparks : map->*Get(SparksOf())) {
		const Region& box = sparks->*Get(BoxOfSparks());
		std::string states;
		int alive = 0;
		for (const auto& point : sparks->*Get(PointsOfSparks())) {
			states += fmt::format("{}:{} ", point.state, Str(point.pos));
			alive += point.state != -1;
		}
		parts.push_back(fmt::format("sparks {} {}x{} type {} path {} spawn {} color {} phase {} until {} alive {}/{} {:016x}", Str(box.origin), box.w, box.h, sparks->*Get(TypeOfSparks()), sparks->*Get(PathOfSparks()), sparks->*Get(SpawnOfSparks()),
					    sparks->*Get(ColorOfSparks()), sparks->GetPhase(), sparks->*Get(LifeOfSparks()), alive, (sparks->*Get(PointsOfSparks())).size(), Fnv(FNV_START, states)));
	}
	return Listed(parts, "; ");
}

// CellLine with the name, the height and the duration
static std::string CellText(const ScriptedAnimation& cell)
{
	return fmt::format("{} {} z{} lasts {}{}", Lower(Text(cell.ResName)), CellLine(cell), cell.ZOffset, cell.Duration, cell.twin ? " twin " + CellLine(*cell.twin) : "");
}

// The entries of one: name, kind, begin and end from now on, and what is loaded
static std::string CompoundText(const VEFObject& cell)
{
	const ieDword now = core->GetGame()->GameTime;
	std::vector<std::string> parts;
	for (const auto& entry : cell.*Get(EntriesOf())) {
		std::string loaded;
		if (entry.sptr) loaded = ": " + CellText(*entry.sptr);
		if (entry.vptr) loaded = ": " + CompoundText(*entry.vptr);
		parts.push_back(fmt::format("{} {} {}..{}{}", Lower(Text(entry.resourceName)), int(entry.type), int32_t(entry.start - now), entry.length == 0xffffffff ? "-" : std::to_string(int32_t(entry.length - now)), loaded));
	}
	return fmt::format("{}[{}]", Lower(Text(cell.ResName)), Listed(parts, ", "));
}

static std::string CellsText(Map* map)
{
	std::vector<std::string> parts;
	for (const auto& cell : map->*Get(CellsOf())) parts.push_back(fmt::format("cell {} {}", Str(cell->Pos), CompoundText(*cell)));
	return Listed(parts, "; ");
}

// What DrawMap draws, in this order: each object, as in DrawOrder, and behind it its parts "name:frame@place/flags/tint/hash of the palette". Then number, hash and first one of what the sparks draw, and the sparks and animations
static std::string ViewText(Map* map, const Point& corner)
{
	for (const auto& region : map->TMap->GetInfoPoints()) {
		if (region->IsPortal()) (map->*Get(ShowPortal()))(region.get(), region->Trapped & PORTAL_TRAVEL);
	}
	static FogRenderer fog(false);
	(map->*Get(MakeQueues()))();
	(map->*Get(SortTheQueues()))();
	std::vector<std::string> calls;
	std::vector<std::string> dots;
	drawn = &calls;
	sparksDrawn = &dots;
	drawnMap = map;
	map->DrawMap(Region(corner, map->GetSize()), fog, 0);
	sparksDrawn = nullptr;
	std::string shown;
	for (const auto& one : dots) shown += one + " ";
	return fmt::format("{} | drawn {} {:016x} {} | {} | {}", Listed(calls, "; "), dots.size(), Fnv(FNV_START, shown), dots.empty() ? "-" : dots[0], SparksText(map), CellsText(map));
}

// For each tick, with " / " between them, and each projectile: its state, "u" while a popping one shows the second picture, the saved tint and the parts. Then the sparks of the area, and the change of colors of each actor who has one: kind, speed, phase and color.
static std::string DrawsText(const Fight& fight, int ticks, const Point& corner)
{
	std::vector<std::string> shown;
	const auto& flying = fight.map->*Get(ProjectilesOf());
	for (int tick = 0; tick < ticks && !flying.empty(); ++tick) {
		FlightTick(fight.map);
		std::vector<std::string> parts;
		for (const auto& pro : flying) {
			std::vector<std::string> calls;
			drawn = &calls;
			pro->Draw(Region(corner, Size(640, 480)), BlitFlags::NONE);
			parts.push_back(fmt::format("s{}{} {:08x} {}", int((*pro).*Get(FlightState())), pro->ExtFlags & PEF_UNPOP ? "u" : "", ((*pro).*Get(FlightTint())).Packed(), Listed(calls, " ")));
		}
		auto& sparks = fight.map->*Get(SparksOf());
		if (!sparks.empty()) parts.push_back(SparksText(fight.map));
		sparks.clear();
		for (const auto& one : fight.people) {
			const CharAnimations* avatar = (one.second->*Get(AnimsOf())).get();
			if (!avatar || avatar->GlobalColorMod.type == RGBModifier::NONE) continue;
			const auto& change = avatar->GlobalColorMod;
			parts.push_back(fmt::format("{} flashes {} {} {} {:08x}", one.first, int(change.type), change.speed, change.phase, change.rgb.Packed()));
		}
		shown.push_back(Listed(parts, "; "));
	}
	return Listed(shown, " / ");
}

static std::string OverlaysText(Actor* who, int ticks)
{
	for (int i = 0; i < ticks; ++i) {
		worldClock += FRAME_MS;
		++core->GetGame()->GameTime;
		who->UpdateDrawingState();
	}
	std::vector<std::string> parts;
	for (const auto& cell : who->vfxQueue) parts.push_back(CellText(*cell));
	return Listed(parts, "; ");
}

// False if this is no step for pictures
static bool PictureStep(Section& s, Fight& fight, const std::string& step)
{
	static const std::set<std::string> steps { "sparkle", "fade", "cell", "gate", "halts", "view", "draws", "given", "wears", "overlay", "cells" };
	const auto parts = SplitBy(step, ':');
	const std::string& name = parts[0];
	if (!steps.count(name)) return false;
	// with an item instead of stats it is the step of WorldVectorsState.h
	if (name == "wears" && step.find('=') == std::string::npos) return false;
	const auto number = [&](size_t i, int otherwise = 0) { return int(FieldNumber(parts, i, otherwise)); };
	const auto place = [&](size_t i) { return i < parts.size() ? DottedPoint(parts[i]) : Point(); };
	Map* map = fight.map;
	Game* game = core->GetGame();
	std::string answer = "-";
	if (name == "sparkle") {
		map->Sparkle(ieDword(number(1)), ieDword(number(2)), ieDword(number(3)), place(4), number(5), number(6));
		answer = SparksText(map);
	} else if (name == "fade") {
		map->FadeSparkle(place(1), number(2) != 0);
		answer = SparksText(map);
	} else if (name == "cell") {
		auto cell = gamedata->GetVEFObject(ResRef(parts.at(1)), number(3) != 0);
		if (cell) {
			cell->Pos = place(2);
			if (cell->GetSingleObject()) cell->GetSingleObject()->SetPos(place(2));
			map->AddVVCell(std::move(cell));
		}
		answer = CellsText(map);
	} else if (name == "gate") {
		InfoPoint* region = map->TMap->GetInfoPoint(size_t(0));
		region->Type = ST_TRAVEL;
		region->Cursor = IE_CURSOR_PORTAL;
		region->Trapped = ieWord(number(1));
	} else if (name == "halts") {
		game->TimeStop(nullptr, game->GameTime + number(1));
	} else if (name == "view") {
		game->GameTime += number(1, 1);
		worldClock += number(2, 66);
		answer = ViewText(map, place(3));
	} else if (name == "draws") {
		answer = DrawsText(fight, number(1), place(2));
	} else {
		Actor* who = PersonOf(fight, parts.at(1));
		int ticks = number(2);
		if (name == "given") {
			const ieDword bits = ieDword(number(2));
			ticks = 0;
			// no other effect does anything
			instead = [who, bits](Actor* actor) {
				if (actor == who) actor->Modified[IE_SANCTUARY] |= bits;
			};
		} else if (name == "wears") {
			ticks = number(3);
			if (!instead) instead = [](Actor*) {};
			for (const auto& one : SplitBy(parts.at(2), '+')) {
				const auto stat = SplitBy(one, '=');
				who->BaseStats[std::stoi(stat[0])] = ieDword(std::stoll(stat.at(1), nullptr, 0));
			}
			who->RefreshEffects();
		} else if (name == "overlay") {
			ticks = 0;
			who->SetOverlay(number(2));
		}
		answer = OverlaysText(who, ticks);
	}
	s.Line("{} = {} draws {}{}", step, answer, Draws(), Events());
	fflush(s.file.f);
	return true;
}

// False if this is no step of this file
static bool FlightStep(Section& s, Fight& fight, const std::string& step)
{
	static const std::set<std::string> steps { "launch", "fly", "skip", "hit", "rolls", "starts", "goes", "shake", "timer", "attacks", "burn", "puts", "seed", "enters", "traps", "with" };
	const auto parts = SplitBy(step, ':');
	const std::string& name = parts[0];
	if (!steps.count(name)) return PictureStep(s, fight, step);
	const auto number = [&](size_t i, int otherwise = 0) { return int(FieldNumber(parts, i, otherwise)); };
	if ((name == "fly" || name == "skip") && !StillFlies(fight.map)) return true;
	std::map<char, Snapshot> before;
	for (const auto& one : fight.people) before.emplace(one.first, SnapshotOf(one.second));

	std::string answer = "-";
	if (name == "launch") {
		Launch(fight, parts);
	} else if (name == "burn") {
		answer = BurnsOf(fight.map, number(1));
	} else if (name == "puts") {
		PersonOf(fight, parts.at(1))->SetPosition(DottedPoint(parts.at(2)), false);
	} else if (name == "seed") {
		Seed(number(1));
	} else if (name == "enters") {
		answer = EntersOf(fight, parts.at(1), parts.size() > 2 ? parts[2] : "");
	} else if (name == "traps") {
		answer = TrapsOf(fight.map);
	} else if (name == "with") {
		FightWord(fight, InNumbers(parts.at(1)));
	} else if (name == "fly") {
		FlightTickOf(fight.map, number(1, 66));
	} else if (name == "skip") {
		for (int i = 0; i < number(1) && StillFlies(fight.map); ++i) FlightTickOf(fight.map, 66);
	} else if (name == "hit") {
		Launch(fight, parts);
		int ticks = 0;
		for (; ticks < 40 && StillFlies(fight.map); ++ticks) FlightTickOf(fight.map, 66);
		answer = fmt::format("{}", ticks);
	} else if (name == "rolls") {
		answer.clear();
		const std::vector<std::string> launch { "launch", parts.at(1), parts.at(2), parts.at(3), parts.at(5) };
		for (int i = 0; i < number(4); ++i) {
			Launch(fight, launch);
			for (int ticks = 0; ticks < 40 && StillFlies(fight.map); ++ticks) FlightTickOf(fight.map, 66);
			answer += Events().find("WPRAY2") == std::string::npos ? "m" : "h";
		}
	} else if (name == "starts") {
		answer = StartsOf(fight, PersonOf(fight, parts[1]), number(2));
	} else if (name == "goes") {
		fight.map->RemoveActor(PersonOf(fight, parts[1]));
		fight.people.erase(parts[1][0]);
	} else if (name == "shake") {
		core->timer.*Get(TimerStart()) = worldClock;
		core->timer.SetScreenShake(Point(number(1), number(1)), number(1));
	} else if (name == "timer") {
		worldClock += number(1);
		answer = fmt::format("{}", int(core->timer.Update()));
	} else {
		answer = AttacksOf(fight, PersonOf(fight, parts[1]), number(2));
	}
	const int draws = Draws();
	std::string changes;
	for (const auto& one : fight.people) {
		// somebody new
		if (!before.count(one.first)) continue;
		const Snapshot& old = before.at(one.first);
		const Snapshot now = SnapshotOf(one.second);
		std::string own;
		if (old.modified != now.modified) own += "now " + Changed(old.modified, now.modified);
		const std::string facts = ChangedFacts(old.facts, now.facts);
		if (!facts.empty()) own += (own.empty() ? "" : "; ") + facts;
		if (!own.empty()) changes += fmt::format(" {}[{}]", one.first, own);
	}
	s.Line("{} = {}{} |{} draws {}{}", step, answer, FlightsOf(fight.map), changes, draws, Events());
	fflush(s.file.f);
	return true;
}

// ---- T710 ----

static void FlightsOfFiles(Section& s, const std::string& game)
{
	std::vector<int> numbers;
	if (game == "bg2") {
		// arrow, magic missiles, lightning with and without rebounds, scorcher, dimension door, comet, flame strike, and the two pictures and random cycles of the own ones
		numbers = { 12, 67, 70, 39, 206, 108, 109, 265, 66, 230, 232 };
	} else if (game == "iwd2") {
		numbers = { 1, 67, 70, 326, 39, 206, 108, 345, 109, 66 };
	} else {
		numbers = { 1, 67, 70, 207, 39, 108, 109, 66 };
	}
	const std::string start = "a+600,900,p b+760,840 b.EA=255";
	std::vector<std::string> cases;
	for (const int number : numbers) {
		// a line that ends stays for 100 ticks
		for (const char* where : { "760.840", "b", "~b" }) cases.push_back(fmt::format("a>3 | launch:a:{}:{}:fx=1 fly*14 skip:200", number, where));
	}
	const int arrow = game == "bg2" ? 12 : 1;
	// from others than an actor, at the own place, at one that goes away, and a goal for one that is not followed
	cases.push_back(fmt::format("| launch:door:{}:b:fx=1 fly*2 skip:200", arrow));
	cases.push_back(fmt::format("| launch:-:{}:b:fx=1 fly*2 skip:200", arrow));
	cases.push_back(fmt::format("| launch:a:{}:a:fx=1 fly*4", arrow));
	cases.push_back(fmt::format("| launch:a:{}:b:fx=1,speed=10 fly*3 goes:b fly*3", arrow));
	cases.push_back(fmt::format("| launch:a:{}:~b:fx=1,goal=700.900 fly*20", arrow));
	cases.push_back(fmt::format("| goes:b launch:a:{}:700.900:fx=1 fly*20", arrow));
	// a member who is not followed and leaves the area
	cases.push_back(fmt::format("c+620,900,p | launch:a:{}:~c:fx=1 goes:c fly*3", arrow));
	// two flags together
	cases.push_back(fmt::format("| launch:a:{}:640.900:ext=0x80004,delay=5,fx=1 fly*20", arrow));
	cases.push_back(fmt::format("| launch:a:{}:640.900:ext=0x80000,fx=1 fly*4 skip:300", arrow));
	cases.push_back(fmt::format("b=640,900 | launch:a:{}:b:shake=4,fx=1 fly*10", arrow));
	Fights(s, { { game, "-", start, cases } }, false, "projectiles");
}

static void StartsOfProjectiles(Section& s, const std::string& game)
{
	const int arrow = game == "bg2" ? 12 : 1;
	std::vector<std::string> cases;
	for (const int looks : { 1, 2, 3, 4, 5, 6, 7, 0x1200, 0x3456 }) cases.push_back(fmt::format("a%looks=0x{:x} | starts:a:{}", looks, arrow));
	// magic missiles that make others have no offset, and one that does not fly, or without a file
	cases.push_back("a%looks=3 | starts:a:70");
	cases.push_back("a%looks=3 | starts:a:109");
	cases.push_back("a%looks=0x1200 | starts:a:109");
	// the same height goes before the others, with one on the ground and one behind its target
	cases.push_back(fmt::format("a>4 | launch:a:{0}:300.300 launch:a:109:310.300 launch:a:{0}:320.300 launch:a:{0}:300.310:flags=32 launch:a:{0}:300.320:ext=0x10000 fly*2", arrow));
	Fights(s, { { game, "-", "a+600,900,p", cases } }, false, "projectiles");
}

// ---- T711 ----

struct Shield {
	const char* name;
	// the parameters of the effect for a spell of the level 3, the school 5, the usage 7 and the file SOURCE
	const char* values;
	// the bit of IE_BOUNCE that a bounce needs
	int bounce;
	bool counts;
};

static std::vector<std::string> ShieldCases(const std::vector<Shield>& shields, int arrow)
{
	std::vector<std::string> cases;
	const auto hit = [&](const char* fx, const char* caster = "a") { return fmt::format("hit:{}:{}:b:fx={}", caster, arrow, fx); };
	const std::string usual = hit("3/5/7/SOURCE/SOURCE/0/0x400");
	for (const auto& shield : shields) {
		const std::string effect = fmt::format("b!{},{}", shield.name, shield.values);
		// one that counts has enough for all of them
		const std::string many = shield.counts ? fmt::format("b!{},90{}", shield.name, shield.values + 1) : effect;
		std::string steps = usual;
		// MagicAttack, without a level, past a bounce, and another level, school, usage and file. Then the own spell, also one that is not hostile.
		for (const char* fx : { "3/5/4/SOURCE/SOURCE/0/0x400", "0/5/7/SOURCE/SOURCE/0/0x400", "3/5/7/SOURCE/SOURCE/4/0x400", "2/6/8/OTHER/OTHER/0/0x400" }) steps += " " + hit(fx);
		steps += " " + hit("3/5/7/SOURCE/SOURCE/0/0x400", "b") + " " + hit("3/5/7/SOURCE/SOURCE", "b");
		if (!shield.bounce) {
			cases.push_back(many + " | " + steps);
			if (shield.counts) cases.push_back(fmt::format("{} | {}*3", effect, usual));
			continue;
		}
		cases.push_back(fmt::format("b.BOUNCE={} b.SANCTUARY=0x1000000 {} | {}", shield.bounce, many, steps));
		if (shield.counts) cases.push_back(fmt::format("b.BOUNCE={} {} | {}*3", shield.bounce, effect, usual));
		// without its bit in the stat it does nothing
		cases.push_back(fmt::format("b.BOUNCE={} {} | {}", 0x3f3f & ~shield.bounce, effect, usual));
	}
	return cases;
}

static void HitsOfProjectiles(Section& s, const std::string& game)
{
	const bool isBg2 = game == "bg2";
	const int arrow = isBg2 ? 12 : 1;
	const std::string number = fmt::format("0,{}", arrow);
	const std::vector<Shield> all {
		{ "Protection:SpellLevel", "3,0", 0, false }, { isBg2 ? "Protection:Spell" : "Protection:Spell2", "0,0,0,0,0,0,SOURCE", 0, false }, { "Protection:Projectile", number.c_str(), 0, false },
		{ "Protection:School", "0,5", 0, false }, { "Protection:SecondaryType", "0,7", 0, false }, { "Protection:SpellLevelDec", "5,3", 0, true }, { "Protection:SchoolDec", "2,5", 0, true },
		{ "Protection:SecondaryTypeDec", "2,7", 0, true }, { "Bounce:SpellLevel", "0,3", 4, false }, { "Bounce:Projectile", number.c_str(), 1, false }, { "Bounce:Spell", "0,0,0,0,0,0,SOURCE", 0x20, false },
		{ "Bounce:School", "0,5", 8, false }, { "Bounce:SecondaryType", "0,7", 0x10, false }, { "Bounce:SpellLevelDec", "5,3", 0x400, true }, { "Bounce:SchoolDec", "2,5", 0x800, true },
		{ "Bounce:SecondaryTypeDec", "2,7", 0x1000, true }
	};
	std::vector<Shield> shields = all;
	if (isBg2) {
		shields.push_back({ "SpellTrap", "5,3", 0, true });
	} else {
		shields.push_back({ "Protection:Spell", "0,0,0,0,0,0,SOURCE", 0, false });
	}
	std::vector<std::string> cases = ShieldCases(shields, arrow);
	const std::string usual = fmt::format("hit:a:{}:b:fx=3/5/7/SOURCE/SOURCE/0/0x400", arrow);
	// the order of the questions decides which counter goes down
	cases.push_back(fmt::format("b.BOUNCE=0x1c00 b!Protection:SpellLevelDec,1,3 b!Protection:SchoolDec,1,5 b!Protection:SecondaryTypeDec,1,7 b!Bounce:SpellLevelDec,1,3 b!Bounce:SchoolDec,1,5 b!Bounce:SecondaryTypeDec,1,7 | {}*8", usual));
	// the first counters are used up, and there is a second effect of the same kind
	cases.push_back(fmt::format("b!Protection:SchoolDec,0,5 b!Protection:SchoolDec,1,5 b!Protection:SpellLevelDec,0,3 b!Protection:SpellLevelDec,2,3 | {}*4", usual));
	// a bounce to a caster who is no actor, or who is gone
	const std::string bounces = "b.BOUNCE=8 b!Bounce:School,0,5 | ";
	for (const char* caster : { "door", "-" }) cases.push_back(fmt::format("{}hit:{}:{}:b:fx=3/5/7/SOURCE/SOURCE/0/0x400", bounces, caster, arrow));
	cases.push_back(fmt::format("{}launch:a:{}:b:fx=3/5/7/SOURCE/SOURCE/0/0x400 goes:a fly*4", bounces, arrow));
	// the picture of the bounce only shows if there is one
	cases.push_back(fmt::format("b.SANCTUARY=1 {}{}", bounces, usual));

	// kinds of creatures: each table with the right and a wrong value, and with none
	std::vector<std::string> kinds;
	const std::string creature = "b.EA=255 b.GENERAL=2 b.RACE=3 b.CLASS=4 b.SPECIFIC=5 b.SEX=2 b.ALIGNMENT=0x12 b.FACTION=8 b.TEAM=9 ";
	const auto aims = [&](const std::string& ids, unsigned int ext) { return fmt::format(" hit:a:{}:b:ids={},ext=0x{:x},fail=WPRAY1,well=WPRAY2", arrow, ids, ext); };
	const std::vector<std::pair<int, std::vector<int>>> tables { { 0, { 8, 1 } }, { 1, { 9, 1 } }, { 2, { 255, 2, 200 } }, { 3, { 2, 1 } }, { 4, { 3, 1 } }, { 5, { 4, 1 } }, { 6, { 5, 1 } }, { 7, { 2, 1 } }, { 8, { 0x12, 0x10, 2, 0x11, 0x22, 0x21 } }, { 9, { 8, 1, 0xffff } }, { 10, { 1 } } };
	for (const auto& table : tables) {
		std::string steps;
		for (const int value : table.second) steps += aims(fmt::format("{}/{}", table.first, value), 0);
		kinds.push_back(creature + "|" + steps + aims(fmt::format("{}/0", table.first), 0));
	}
	// somebody who is dead counts as such in GENERAL
	kinds.push_back(creature + "b.STATE_ID=0x800 |" + aims("3/255", 0) + aims("3/4", 0));
	for (const unsigned int ext : { 0u, 0x2000000u, 0x4000000u, 0x6000000u, 0x8000000u, 0xa000000u, 0xc000000u, 0xe000000u }) {
		std::string steps;
		for (const char* ids : { "4/3/7/2", "4/3/7/1", "4/1/7/2", "4/1/7/1", "4/3", "4/1" }) steps += aims(ids, ext);
		kinds.push_back(creature + "|" + steps);
	}

	// Only a target of the wrong kind needs the touch, and never one of the right kind
	std::vector<std::string> touches;
	for (const char* words : { "", "a.CRITICALHITBONUS=3 ", "b.STATE_ID=0x8000000 a.CRITICALHITBONUS=3 ", "a.LUCK=5 " }) {
		for (int form = 1; form <= 4; ++form) touches.push_back(fmt::format("{}| rolls:a:{}:b:60:ids=4/77,ext=0x1000000,form={},fail=WPRAY1,well=WPRAY2", words, arrow, form));
	}
	touches.push_back(fmt::format("| hit:a:{}:b:ids=4/0,ext=0x1000000,fail=WPRAY1,well=WPRAY2", arrow));
	touches.push_back(fmt::format("| hit:door:{0}:b:ids=4/77,ext=0x1000000,fail=WPRAY1 hit:-:{0}:b:ids=4/77,ext=0x1000000,fail=WPRAY1 hit:-:{0}:b:well=WPRAY2,fx=1", arrow));
	// without a target only a spell for the failure counts, and it goes to the place
	touches.push_back(fmt::format("| hit:a:{0}:640.900:fail=WPRAY1 hit:a:{0}:640.900:fail=WPRAY1,ids=4/77 hit:a:{0}:~b:fail=WPRAY1,ids=4/77,goal=640.900 hit:a:{0}:~b:well=WPRAY2,goal=640.900 hit:a:{0}:640.900", arrow));

	// both at one place, so the way is over at once
	const std::string start = "a+600,900,p b+600,900 a.EA=2";
	std::vector<FightGroup> groups { { game, "-", start, cases }, { game, "-", start, kinds }, { game, "-", start + (isBg2 ? " a.STR=18 a.DEX=18 b.DEX=16" : " a.STR=3 a.DEX=3 b.DEX=30 b*"), touches } };
	if (isBg2) {
		const std::vector<Shield> counted { { "Protection:SpellDec", "2,0,0,0,0,0,SOURCE", 0, true }, { "Bounce:SpellDec", "2,0,0,0,0,0,SOURCE", 0x2000, true } };
		groups.push_back({ game, "counted", start, ShieldCases(counted, arrow) });
	}
	Fights(s, groups, false, "projectiles");
}

// ---- T712 ----

static void StoppedTime(Section& s, const std::string& game)
{
	std::vector<std::string> cases;
	for (const char* words : { "", ":Frozen=1 ", ":TimeStop=4 " }) {
		for (const char* number : { "12", "231", "230" }) cases.push_back(fmt::format("{}| launch:a:{}:900.900:fx=1 fly*{}", words, number, *words == ':' && words[1] == 'F' ? 3 : 8));
		// a melee weapon is not held
		cases.push_back(fmt::format("{}| launch:a:12:900.900:travel=0x4000,fx=1 fly*8", words));
	}
	for (const char* number : { "12", "230" }) {
		for (const char* speed : { "", ":speed=5" }) {
			cases.push_back(fmt::format("| launch:a:{}:b{} fly:20*15 skip:200", number, speed));
			cases.push_back(fmt::format("| launch:a:{}:b{} fly:200*8 skip:200", number, speed));
		}
	}
	// the projectiles go on while the screen shakes, once in each tick of the timer
	cases.push_back("| launch:a:12:900.900:speed=5,fx=1 shake:4 timer:33*12");
	cases.push_back("| launch:a:12:900.900:speed=5,fx=1 shake:4 timer:20*8 timer:100*2");
	cases.push_back("| launch:a:12:900.900:speed=5,fx=1 shake:0 timer:33*4");
	cases.push_back(":Dialog=1 | launch:a:12:900.900:speed=5,fx=1 shake:0 timer:33*4");
	cases.push_back(":Dialog=1 :Frozen=1 | launch:a:12:900.900:speed=5,fx=1 shake:0 timer:33*4");
	Fights(s, { { game, "-", "a+600,900,p b+700,900 a%comment=100000", cases } }, false, "projectiles");
}

static void LaunchedAttacks(Section& s, const std::string& game)
{
	const int arrow = game == "bg2" ? 12 : 1;
	const std::string start = "a+600,900,p b+700,900 c+600,900 a%comment=100000 a%persistent=b c%persistent=b ";
	std::vector<std::string> cases;
	for (const int looks : { 0x11, 0x12, 0x13, 0x14, 0x15 }) {
		for (const int stance : { 0, 1, 13 }) cases.push_back(fmt::format("a%looks=0x{:x} a%drawn=1 a%waits={},fx=1 a%stance={} | attacks:a:30 fly*3", looks, arrow, stance));
	}
	const std::string shown = "a%looks=0x13 a%drawn=1 ";
	const std::string waits = fmt::format("a%waits={},fx=1 ", arrow);
	// nobody waits, the target is gone, another one is the last target, the target goes on the way
	cases.push_back(shown + "| attacks:a:30");
	cases.push_back(shown + waits + "a%stance=0 | goes:b attacks:a:30 fly*2");
	cases.push_back(shown + waits + "a%stance=0 a%target=c | attacks:a:30 fly*2");
	cases.push_back(shown + waits + "a%stance=0 | attacks:a:20 goes:b fly*3");
	// two of the same height: the later one flies first
	cases.push_back(fmt::format("a%looks=0x15 c%looks=0x15 a%waits={},fx=1/0/0/FROMA c%waits={},fx=1/0/0/FROMC | attacks:a:1 attacks:c:1 fly*3", arrow, arrow));
	Fights(s, { { game, "-", start, cases } }, false, "projectiles");
}

// ---- T713 ----

// The caster, and at the goal 700,900: two enemies, a friend and a neutral one, and an enemy who is just outside
static const std::string crowd = "a+600,900,p b+700,900 c+740,930 d+660,880 n+700,860 f+700,1100 d.EA=2 n.EA=128";

static void ExplosionsOfFiles(Section& s, const std::string& game)
{
	std::vector<int> numbers;
	for (int kind = 0; kind < 19; ++kind) numbers.push_back(600 + kind);
	// Those that GemRB brings. Cone of cold, color spray and scorcher for both. For the wall of fire of bg2 see D975
	for (const int number : { 24, 96, 108 }) numbers.push_back(number);
	if (game == "iwd2") {
		// fireball, web, clouds, glyph, ice storm, grease, entangle, one without anybody to hit, cones, walls, smite
		for (const int number : { 37, 63, 94, 186, 99, 97, 100, 234, 261, 302, 367, 378, 303, 369, 336 }) numbers.push_back(number);
	}
	std::vector<std::string> cases;
	for (const int number : numbers) cases.push_back(fmt::format("| launch:a:{}:700.900:fx=1 burn:{}", number, number >= 600 ? 90 : 400));
	// with a target that goes on, and where nobody is
	for (const int number : { 600, 601, 605, 611 }) {
		cases.push_back(fmt::format("| launch:a:{}:b:fx=1 burn:12 puts:b:760.900 burn:80", number));
		cases.push_back(fmt::format("| launch:a:{}:1000.700:fx=1 burn:90", number));
	}
	if (game == "iwd2") {
		cases.push_back("| launch:a:261:1000.700:fx=1 burn:60");
		// the wall of fire is moved, and only the name of the projectile tells it
		for (const int face : { 0, 3, 4, 6, 9, 12 }) {
			for (const int number : { 303, 369 }) cases.push_back(fmt::format("a>{} | launch:a:{}:700.900:fx=1 burn:40", face, number));
		}
	}
	Fights(s, { { game, "-", crowd, cases } }, false, "projectiles");
}

static void CountedTargets(Section& s, const std::string& game)
{
	std::vector<std::string> cases;
	const auto at = [&](const std::string& words, const std::string& changes, int ticks = 40, const char* where = "700.900") {
		cases.push_back(fmt::format("{} | launch:a:620:{}:fx=1,{} burn:{}", words, where, changes, ticks));
	};
	// ---- the number of explosions by the level: mage, cleric, both, neither, a count of 0
	for (const char* words : { "a.CLASS=1 a.LEVEL=3", "a.CLASS=3 a.LEVEL=4", "a.CLASS=14 a.LEVEL=2 a.LEVEL2=5", "a.CLASS=2 a.LEVEL=6", "a.CLASS=1 a.LEVEL=0" }) {
		for (const char* flags : { "0x100", "0x200", "0x300", "0" }) at(words, fmt::format("area={}/80/80/3/2", flags));
	}
	at("", "area=0x100/80/80/3/0");
	cases.push_back("| launch:door:620:700.900:area=0x100/80/80/3/2,fx=1 burn:60 launch:-:620:700.900:area=0x300/80/80/3/2,fx=1 burn:60");
	// the first explosion comes at once or after the delay
	at("", "area=0x4000/80/80/7/2");

	// ---- targets by dice and by level
	const std::string levels = "b.LEVEL=3 c.LEVEL=2 d.LEVEL=1 n.LEVEL=5";
	for (const char* flags : { "0", "0x8000" }) {
		for (const char* more : { "0", "0x400" }) {
			for (const char* dice : { "0/6", "1/1", "1/2", "2/1", "1/4", "3/6" }) at(levels, fmt::format("area={}/80/80/3/2/0/{},dice={}", flags, more, dice));
		}
	}

	// ---- who is hit: the allegiance of the caster, with each kind of target, also turned around
	for (const char* words : { "", "a.EA=30", "a.EA=31", "a.EA=128", "a.EA=199", "a.EA=200", "a.EA=255" }) {
		for (const char* flags : { "0", "0x40", "0x80", "0xc0" }) {
			for (const char* more : { "0", "0x800" }) at(words, fmt::format("area={}/80/80/3/1/0/{}", flags, more), 12);
		}
	}
	for (const char* caster : { "door", "-" }) {
		for (const char* flags : { "0", "0x40", "0x80", "0xc0" }) cases.push_back(fmt::format("| launch:{}:620:700.900:area={}/80/80/3/1,fx=1 burn:60", caster, flags));
	}
	// the caster in his own area, with PSF_IGNORE_CENTER and PAF_INANIMATE, and somebody dead
	for (const char* flags : { "0", "2" }) {
		for (const char* center : { "", ",flags=16" }) at("a=690,900 b.STATE_ID=0x800", fmt::format("area={}/80/80/3/1{}", flags, center), 20);
	}
	// only a kind of creature
	for (const char* ext : { "0", "0x2000000" }) at("b.RACE=3 d.RACE=3", fmt::format("area=0/80/80/3/1,ids=4/3,ext={},fail=WPRAY1", ext), 20);
	// a spell for each target, and one with the name of the projectile if nobody is hit
	at("", "area=0/80/80/3/2,well=WPRAY2", 20);
	for (const char* where : { "700.900", "1000.700" }) {
		for (const char* ext : { "0", "0x800" }) at("", fmt::format("area=0/80/80/3/2/0/0x100,ext={}", ext), 60, where);
	}
	cases.push_back("| launch:door:620:1000.700:area=0/80/80/3/1/0/0x100,fx=1 burn:60");
	// the screen shakes once, and slow ones make slow ones
	at("", "area=0/80/80/3/2,shake=6");
	at("", "area=0/80/80/3/1,speed=5", 200);
	// the edge of the radius, which counts in steps of 16
	for (const int radius : { 0, 15, 16, 47, 48, 63, 64 }) at("", fmt::format("area=0/80/{}/3/1,spread=SPFLAMES", radius), 30);

	// ---- cones: 16 people around the caster, each width and direction
	const std::string ring = "a=700,900 b=760,900 c=755,923 d=742,942 n=723,955 f=700,960 g+677,955 h+658,942 i+645,923 j+640,900 k+645,877 l+658,858 m+677,845 r+700,840 o+723,845 p+742,858 q+755,877";
	const std::vector<const char*> goals { "700.1000", "662.992", "629.971", "608.938", "600.900", "608.862", "629.829", "662.808", "700.800", "738.808", "771.829", "792.862", "800.900", "792.938", "771.971", "738.992" };
	for (const char* goal : goals) at(ring, "area=0x800/0/130/3/1/60", 12, goal);
	for (const char* goal : { "700.1000", "608.862", "792.862", "800.900", "792.938" }) {
		for (const int width : { 0, 1, 45, 180, 359 }) at(ring, fmt::format("area=0x800/0/130/3/1/{}", width), 12, goal);
	}
	// the flames of a cone
	for (const char* spread : { "SPFLAMES", "SPCCOLDL" }) {
		for (const char* goal : { "600.900", "771.829", "700.1000" }) at("", fmt::format("area=0x800/0/100/5/2/60,spread={}", spread), 40, goal);
		at("", fmt::format("area=0x800/0/100/5/2/0,spread={}", spread), 40, "771.829");
		at("", fmt::format("area=0/0/100/5/2/0,spread={}", spread), 40, "771.829");
	}

	// ---- the flames: each flag of areapro.2da alone and some together
	for (const char* more : { "1", "2", "4", "8", "0x10", "0x20", "0x40", "0x80", "0x42", "0x46", "0x52", "0xd2", "0x2002", "0x2022", "0x23" }) {
		at("", fmt::format("area=0/80/90/4/3/0/{},spread=SPFLAMES/WEBENTH", more), 50);
	}
	// without a delay there is no draw for it, and a slow one that fills the area can be very fast
	at("", "area=0/80/90/0/3/0/0x42,spread=SPFLAMES/WEBENTH", 50);
	at("", "area=0/80/90/4/3/0/2,spread=SPFLAMES,speed=3", 200);
	// what the flames have from the projectile: PEF_TRAIL, PEF_RANDOM, PEF_HALFTRANS, PEF_CYCLE, PEF_RGB
	for (const char* ext : { "0x10", "0x40", "0x100", "0x400000", "0x400040", "0x800000" }) at("", fmt::format("area=0/80/90/4/2,spread=SPFLAMES,ext={},image=FCYCLE", ext), 40);
	// without a picture
	at("", "area=0/80/90/4/2/0/2,spread=NOTHING", 40);

	// ---- the center: one, two of them, one that is a table or missing, with a tint
	for (const char* center : { "SPFIREPI", "SPCOMEX1", "AREAPRO", "NOTHING" }) at("", fmt::format("area=0x400/80/80/4/2,spread=-/-/{}", center), 20);
	at("", "area=0x400/80/80/4/2/0/9,spread=-/-/SPFIREPI,ext=0x10", 20);

	// ---- fragments: one, many, and one with a random place, which moves the projectile
	for (const char* parts : { "78/43", "78/232", "78/67" }) {
		for (const char* more : { "0", "0x1000" }) at("", fmt::format("area=0x10/80/80/4/3/0/{},parts={},tile=50/40", more, parts), 40);
	}
	at("", "area=0/80/80/4/2,parts=78/43", 20);
	at("", "area=0x10/80/80/4/2,parts=78/0", 20);

	// ---- traps. Somebody comes, and goes before it explodes.
	const auto trap = [&](const std::string& words, const std::string& changes) {
		cases.push_back(fmt::format("f=1500,900 {} | launch:a:620:1000.900:fx=1,{} burn:30 puts:f:1090.900 burn:3 puts:f:1050.900 burn:3 puts:f:1500.900 burn:12 puts:f:1000.900 burn:60", words, changes));
	};
	for (const char* flags : { "4", "0xc", "0x4004", "0x400c", "0x44", "0xc4" }) trap("", fmt::format("area={}/80/60/6/2", flags));
	// it waits for its picture, which only a drawing moves
	trap("", "area=0x2004/80/60/6/2");
	trap("", "area=0x2004/80/60/6/2,image=FCYCLE");
	trap("", "area=4/80/60/0/3,spread=SPFLAMES,dice=1/4");

	// ---- walls, in each direction, with people on both sides of the edges
	const std::string wall = "b=700,900 c=740,900 d=700,930 n=670,880 f=780,900";
	for (int face = 0; face < 16; ++face) at(fmt::format("a>{} {}", face, wall), "area=1/160/40/10/3,ext=0x8000", 9);
	cases.push_back(fmt::format("{} | launch:-:620:700.900:area=1/160/40/10/3,ext=0x8000,fx=1 burn:9", wall));
	// the victims go away and come back
	const std::string back = "launch:a:620:700.900:fx=1,area=0/160/60/20/4,ext=0x8000{} burn:12 puts:b:900.900 burn:6 puts:b:700.900 burn:12 puts:c:700.900 burn:14 puts:b:900.900 burn:70";
	for (const char* changes : { "", ",spread=SPFLAMES", ",spread=-/-/WOFIREX,well=WPRAY2" }) cases.push_back("a>4 c=900,900 | " + fmt::format(back, changes));
	at("a>4", "area=0x400/160/60/20/2,ext=0x8000,spread=-/-/WOFIREX", 70);
	at("a>4", "area=0/160/60/0/4,ext=0x8000", 30);

	// ---- lines with an area: they hit at each explosion, and on the way each fifth tick
	for (const char* time : { ":Time=1000", ":Time=1002" }) {
		cases.push_back(fmt::format("{} f=690,900 | launch:a:620:800.900:fx=1,area=0/0/0/20/2,ext=0x4000,speed=25 burn:8 puts:n:750.900 burn:8 puts:b:900.900 burn:12 puts:b:700.900 burn:40", time));
	}
	// it goes with its target and its caster
	cases.push_back("| launch:a:620:b:fx=1,area=0/0/0/20/2,ext=0x4000,speed=25 burn:8 puts:b:700.1000 burn:12 puts:a:640.960 burn:40");
	cases.push_back("| launch:a:620:b:fx=1,area=0x4/80/80/20/2,ext=0x4000,speed=25 burn:50");
	// walls that wait for somebody, and one that is taken back
	for (const char* flags : { "4", "0xc" }) trap("a>4", fmt::format("area={}/160/60/6/4,ext=0x8000", flags));
	Fights(s, { { game, "-", crowd, cases } }, false, "projectiles");
}

// ---- T714 ----

static void TrapsOfAreas(Section& s, const std::string& game)
{
	// a thief and a fighter
	const std::string levels = game == "bg2" ? "a.CLASS=4 a.LEVEL=5 b.CLASS=2 b.LEVEL=3" : "a.LEVELTHIEF=5 a.CLASSLEVELSUM=7 b.CLASSLEVELSUM=3";
	const std::string start = "a+1500,1000,p b+1500,1050,p " + levels;
	std::vector<std::string> cases;
	// for each trap somebody who walks in. The owners are there, or only one of them, or nobody.
	for (const char* here : { ":ab", ":a", "" }) {
		cases.push_back(fmt::format("| enters:trapped{} burn:10 traps with:c+600,940 burn:20 with:d+800,900 d.EA=2 burn:20 with:f+1000,900 burn:40", here));
	}
	cases.push_back("| enters:trapped:ab burn:5 puts:a:600.900 burn:20 puts:a:800.900 burn:20");
	bool first = true;
	int number = 0;
	const std::string words = InNumbers(start);
	for (const std::string& one : cases) {
		++number;
		// not in a child of a child, as an area is loaded
		InGame(game, CombatFiles("-", "projectiles"), [&](Map* map) {
			if (first) s.Line("== {} - | {}", game, words);
			s.Line("> ");
			Fight fight;
			fight.map = map;
			for (const auto& word : SplitBy(words, ' ')) FightWord(fight, word);
			Events();
			for (const auto& who : fight.people) who.second->ClearTriggers();
			Seed(number);
			for (const auto& step : SplitBy(one.substr(2), ' ')) FlightStep(s, fight, step);
		});
		first = false;
	}
}

// ---- T715 ----

// The first seed after which a roll of 1d100 gives this
static int SeedFor(int roll)
{
	for (int seed = 1;; ++seed) {
		RNG::getInstance().engine.seed(uint64_t(seed));
		if (RAND(1, 100) == roll) return seed;
	}
}

// The rows of tests/resources/projectiles/casting/wildmag.2da. FORCESURGE 7 counts no level, so the row is the roll and SURGEMOD.
static void WildSurges(Section& s, const std::string& game)
{
	std::map<int, int> seeds;
	for (const int roll : { 5, 6, 10, 37, 50, 61, 94, 95, 100 }) seeds[roll] = SeedFor(roll);
	const std::string start = "a+600,900,p b+700,900 c+600,1000 d+700,1000 a.CLASS=1 a.LEVEL=5 a.CLASSLEVELSUM=5 b.CLASS=1 b.LEVEL=5 b.CLASSLEVELSUM=5 :Feedback=0xffff";
	std::vector<std::string> cases;
	const auto surge = [&](const std::string& words, int row, const char* cast, int roll = 50, const char* who = "a") {
		cases.push_back(fmt::format("{0}.FORCESURGE=7 {0}.SURGEMOD={1} {2} | seed:{3} {4} ends:{0}", who, row - roll, words, seeds[roll], cast));
	};
	const char* const atActor = "casts:a:SPWI301:b:u";
	const char* const atPlace = "casts:a:SPWI301:700.950:u";
	const char* const atSelf = "casts:a:SPPR301:a:u";
	for (int row = 1; row <= 20; ++row) {
		const bool again = row == 15 || row == 16 || row == 20;
		if (row == 11) continue;
		for (const int roll : { 50, 37, 61 }) {
			// only surges that draw need more than one seed
			if (roll != 50 && !again && row != 8) continue;
			surge("", row, atActor, roll);
			// D840
			if (!again) surge("", row, atPlace, roll);
			surge("", row, atSelf, roll);
		}
	}
	// a caster that counts among the targets by chance
	for (const int roll : { 50, 37, 61, 6 }) surge("", 8, "casts:b:SPWI301:c:u", roll, "b");
	// a random spell of the same level: the first kind of book that has one
	for (const char* words : { "", "a%book=SPWI301/1,SPWI302/1", "a%book=SPPR301/1", "a%book=SPPR301/1,SPWI302/1", "a%book=HLIGHT/1" }) {
		for (const int roll : { 50, 37 }) surge(words, 11, atActor, roll);
	}
	// from the book, and with a time
	surge("a%book=SPWI301/2", 1, "casts:a:SPWI301:b:ud");
	surge("a%book=SPWI301/2", 99, "casts:a:SPWI301:b:ud");
	surge("", 99, atPlace);
	surge("", 4, "casts:a:SPWI301:b:ui");
	surge("", 4, "casts:a:SPWI301:b:u:12");
	// the edges of the table
	for (const int row : { 0, 100, -20 }) surge("", row, atActor);
	// spells and places without surges
	for (const char* cast : { "casts:a:CHLA:b:u", "casts:a:CTRIGGER:b:u", "casts:a:CTAME:b:u" }) surge("", 4, cast);
	surge(":Cutscene=1", 4, atActor);
	cases.push_back("| casts:door:SPWI301:b:u ends:door");
	// without FORCESURGE: up to a roll of 5, and the level counts
	const auto wild = [&](const std::string& words, int roll) { cases.push_back(fmt::format("{} | seed:{} {} ends:a", words, seeds[roll], atActor)); };
	for (const int roll : { 5, 6 }) wild("a.SURGEMOD=3", roll);
	wild("", 5);
	// a forced one, which counts the level and ends with the cast
	const std::string forced = "a.FORCESURGE=1 a!ForceSurgeModifier,0,1 a!ForceSurgeModifier,0,2";
	for (const int roll : { 5, 6, 94, 95, 100 }) wild(forced, roll);
	wild(forced + " a.SURGEMOD=-20", 10);
	// a shield
	for (const char* shield : { "a.CHAOSSHIELD=1 a!ChaosShieldModifier,1", "a.CHAOSSHIELD=2 a!ChaosShieldModifier,2" }) {
		cases.push_back(fmt::format("{} {} | seed:{} {} ends:a", forced, shield, seeds[10], atActor));
	}
	Fights(s, { { game, "casting", start, cases } }, false, "projectiles");
}

// ---- T716 ----

static void SpecialCasts(Section& s, const std::string& game)
{
	const bool isIwd2 = game == "iwd2";
	const bool isPst = game == "pst";
	const int half = SeedFor(50);
	const std::string levels = isIwd2 ? "a.LEVELMAGE=5 a.LEVELCLERIC=5 a.CLASSLEVELSUM=10" : "a.CLASS=1 a.LEVEL=5 a.CLASSLEVELSUM=5";
	const std::string start = "a+600,900,p b+700,900 :Feedback=0xffff :AreaType=1 :Launch=1 " + levels;
	std::vector<std::string> cases;
	const auto cast = [&](const std::string& words, const std::string& name, const std::string& where = "b", const std::string& how = "") {
		cases.push_back(fmt::format("{} | casts:a:{}:{}:{} ends:a", words, name, where, how));
	};
	// the kinds of spells and of targets
	for (const char* name : { "SPWI301", "SPPR301", "SPIN301", "SPCL301" }) cast("", name);
	cast("", "SPCL301", "b", "u");
	for (const char* where : { "a", "700.950", "door", "region" }) cast("", "SPWI301", where);
	cast("", "SPPR301", "a");
	cast("", "CDEAD");
	cast("", "NOFILE");
	// levels, and an end that is for something else
	const std::string begun = "| casts:a:SPWI301:b:u";
	cases.push_back(begun + ":12 ends:a:12");
	cases.push_back(begun + ":12 ends:a:3:k");
	cases.push_back(begun + " ends:a:0:p");
	cases.push_back("| casts:a:SPWI301:700.950:u ends:a:0:o");
	cases.push_back("a%spell=SPWI301 | ends:a ends:a:0:o");
	// where it may not be cast
	for (const char* name : { "COUTDOOR", "SPWI301" }) cast(":AreaType=0", name);
	for (const char* name : { "SPWI301", "CSILENT", "CQUIET" }) cast("a.STATE_ID=0x1000", name);
	for (const char* name : { "SPWI301", "CHLA" }) cast("a.DEADMAGIC=1", name);
	cast("", "COUTDOOR");
	// a chance is reached by a roll that is as high. The spell state 38 is deaf, 72 dominated.
	struct Failure {
		const char* words;
		const char* spell;
	};
	for (const auto& failure : std::vector<Failure> { { "a.SPELLFAILUREMAGE=50", "SPWI301" }, { "a.SPELLFAILUREMAGE=49", "SPWI301" }, { "a.SPELLFAILUREPRIEST=50", "SPPR301" }, { "a.SPELLFAILUREPRIEST=49", "SPPR301" }, { "a.SPELLFAILUREINNATE=50", "SPIN301" }, { "a.SPELLFAILUREINNATE=49", "SPIN301" }, { "a.SPELLFAILUREMAGE=90", "SPPR301" } }) {
		cases.push_back(fmt::format("{} | seed:{} casts:a:{}:b fails:a", failure.words, half, failure.spell));
	}
	for (const char* words : { "", "a#38", "a#72", "a#38 a#72 a.SPELLFAILUREMAGE=3 a.SPELLFAILUREPRIEST=4" }) cases.push_back(std::string(words) + " | fails:a");
	// who is hidden
	const std::string unseen = isPst ? "a.STATE_ID=0x2000000" : "a.STATE_ID=16";
	cast(unseen, "SPWI302");
	cast(unseen, "SPWI302", "a");
	cast(unseen, "SPWI302", "600.900");
	cast(unseen, "SPWI302", "b", "i");
	for (const char* name : { "SPWI301", "SPWI302", "CBREAK" }) cast("a.SANCTUARY=1", name);
	// doors and regions as casters, whose level is 1
	for (const char* who : { "door", "region" }) {
		for (const char* where : { "b", "700.950" }) cases.push_back(fmt::format("| casts:{0}:SPWI301:{1} ends:{0}", who, where));
	}
	cases.push_back("| casts:door:SPWI301:b:i:12 ends:door:12 direct:door:SPWI301:b:12");
	// at once, also while something else is cast
	for (const char* where : { "b", "700.950" }) {
		for (const char* how : { "", "k" }) cases.push_back(fmt::format("| direct:a:SPWI301:{}:9:{}", where, how));
		cases.push_back(fmt::format("| direct:a:SPPR301:{}:0", where));
		cases.push_back(fmt::format("| casts:a:SPWI301:b:u direct:a:SPPR301:{}:5 ends:a", where));
		cases.push_back(fmt::format("| direct:a:NOFILE:{}:5", where));
	}
	cases.push_back("a%book=SPWI301/1 | direct:a:SPWI301:b:5:d direct:a:SPWI301:b:5:d");
	// the second wall of a kind is lost, and the other one is not
	cases.push_back("| launch:a:622:700.900 direct:a:CWALL:b:5");
	cases.push_back("| launch:a:620:700.900 direct:a:CWALL:b:5");
	// the number of the scorcher
	for (const char* name : { "CSCORCH", "CSCORCH2", "CSCORCH0" }) cases.push_back(fmt::format("| direct:a:{}:b:5", name));
	// in PST each projectile comes twice, but not a wall
	for (const char* name : { "SPWI301", "CWALL" }) cases.push_back(fmt::format("a.STATE_ID=0x400000 | direct:a:{}:b:5", name));
	// messages and pauses
	cast(":Feedback=0", "SPWI301");
	cast("a.EA=255", "SPWI301");
	for (const char* words : { "", ":Fight=1", ":Fight=1 a.EA=255" }) {
		cases.push_back(fmt::format(":Auto_Pause_State=512 {} c+800,900,p | direct:a:SPWI301:b:5", words));
	}
	cases.push_back(":Auto_Pause_State=512 :Fight=1 c+800,900,p | direct:b:SPWI301:a:5 direct:door:SPWI301:a:5");
	// the aura
	for (const char* words : { "", "a%aura=50", "a%aura=50 a.AURACLEANSING=1", "a%aura=50 a.AURACLEANSING=1 :Feedback=0" }) cases.push_back(std::string(words) + " | aura:a");
	cases.push_back("| casts:a:SPWI301:b casts:a:SPWI301:b:i aura:a aura:door");
	// without an area only the check would crash
	cases.push_back("a%area=1 | casts:a:SPWI301:b:u ends:a");
	// ApplySpellPoint
	for (const int level : { 1, 9 }) cases.push_back(fmt::format("| applies:SPWI301:a:700.950:{0} applies:SPWI301:door:700.950:{0}", level));
	cases.push_back("| applies:NOFILE:a:700.950:5");
	if (isIwd2) {
		// armor and what helps against it
		for (const char* armor : { "", "a@a:carmor/-", "a@a:carmor,s0:cshield/-", "a@s0:cshield/-" }) {
			for (const int feat : { 0, 1, 7, 9 }) cases.push_back(fmt::format("{} a^4 a.FEAT_ARMORED_ARCANA={} | fails:a", armor, feat));
		}
		// an enemy at hand asks for concentration, which 4 more points of a feat help
		for (const char* words : { "a.CONCENTRATION=0", "a.CONCENTRATION=9", "a.CONCENTRATION=9 a^9", "a.CONCENTRATION=40", "a.CONCENTRATION=0 a.SPECFLAGS=1", "a.CONCENTRATION=0 :EnableRollFeedback=0" }) {
			cases.push_back(fmt::format(":EnableRollFeedback=1 {} c+610,900 | casts:a:SPWI301:b*3 casts:c:SPWI301:a*3", words));
		}
	}
	if (game == "bg2") {
		// the level of a wild mage is asked again for the end, unless it is given
		const std::string mage = fmt::format("a.KIT={} ", WILD_MAGE);
		cases.push_back(mage + "| casts:a:SPWI301:b:u ends:a");
		cases.push_back(mage + "| casts:a:SPWI301:b:u:5 ends:a:5");
		cases.push_back(mage + "| direct:a:SPWI301:b:0");
		cases.push_back(mage + "a%spell=SPWI301 | ends:a ends:a:0:o");
	}
	Fights(s, { { game, "casting", start, cases } }, false, "projectiles");
}

// What the spells of splspec.2da would do. IMMUNITY keeps it away.
static void Heal(const ResRef& spell, Actor* target, Actor* caster)
{
	static const std::map<ResRef, int> points { { ResRef("HLIGHT"), 5 }, { ResRef("HGREAT"), 12 }, { ResRef("HALL"), 4 }, { ResRef("HSELF"), 6 } };
	const auto healing = points.find(spell);
	Actor* who = spell == "HSELF" ? caster : target;
	if (healing == points.end() || who->Modified[IE_IMMUNITY]) return;
	who->BaseStats[IE_HITPOINTS] = who->Modified[IE_HITPOINTS] = std::min(who->Modified[IE_MAXHITPOINTS], who->Modified[IE_HITPOINTS] + healing->second);
}

static void HealingRests(Section& s, const std::string& game)
{
	appliedSpell = Heal;
	const std::string start = game == "iwd2" ? "a+600,900,p b+640,900,p c+680,900,p a.LEVELCLERIC=2 a.CLASSLEVELSUM=2 b.LEVELCLERIC=7 b.CLASSLEVELSUM=7 c.LEVELCLERIC=14 c.CLASSLEVELSUM=14" :
						  "a+600,900,p b+640,900,p c+680,900,p a.CLASS=3 a.LEVEL=2 a.CLASSLEVELSUM=2 b.CLASS=3 b.LEVEL=7 b.CLASSLEVELSUM=7 c.CLASS=3 c.LEVEL=14 c.CLASSLEVELSUM=14";
	// nobody misses as many points as another one, as std::sort leaves their order open
	const std::string hurt = "a.HITPOINTS=10 a.MAXHITPOINTS=40 b.HITPOINTS=20 b.MAXHITPOINTS=33 c.HITPOINTS=30 c.MAXHITPOINTS=34 ";
	const std::string well = "a.HITPOINTS=41 a.MAXHITPOINTS=40 b.HITPOINTS=35 b.MAXHITPOINTS=33 c.HITPOINTS=37 c.MAXHITPOINTS=34 ";
	std::vector<std::string> cases;
	for (const std::string& words : std::vector<std::string> {
		     hurt,
		     hurt + "a%book=HLIGHT/2",
		     hurt + "a%book=HLIGHT/2 b%book=HGREAT/1",
		     hurt + "a%book=HLIGHT/3 b%book=HGREAT/3,HLIGHT/1 c%book=HLIGHT/2",
		     hurt + "c%book=HALL/1",
		     hurt + "a%book=HALL/2,HLIGHT/1 c%book=HALL/1",
		     hurt + "a%book=HALL/3 b%book=HALL/3 c%book=HALL/3",
		     // it heals only its caster
		     hurt + "b%book=HSELF/2",
		     hurt + "b%book=HSELF/2,HLIGHT/2",
		     // for everybody in turn
		     hurt + "b%book=HREST/2",
		     hurt + "b%book=HREST/2 c%book=HREST/2",
		     well + "a%book=HLIGHT/2,HALL/1 b%book=HREST/1 c%book=HREST/3",
		     // the dead neither cast nor count
		     hurt + "b.STATE_ID=0x800 b%book=HGREAT/2,HALL/1 a%book=HLIGHT/1",
		     hurt + "a.STATE_ID=0x800 b%book=HLIGHT/1",
		     // a spell that does not help
		     hurt + "a.IMMUNITY=1 b%book=HGREAT/1,HLIGHT/2",
		     hurt + "a.IMMUNITY=1 b.IMMUNITY=1 c.IMMUNITY=1 c%book=HALL/2",
	     }) {
		for (const char* way : { "0", "1" }) cases.push_back(fmt::format("{} | rests:{}", words, way));
	}
	// the second one is gone
	for (const char* way : { "0", "1" }) cases.push_back(fmt::format("{}a%book=HLIGHT/2 | direct:a:HLIGHT:b:1:d rests:{}", hurt, way));
	Fights(s, { { game, "casting", start, cases } }, false, "projectiles");
	appliedSpell = nullptr;
}

// ---- T717 ----

static void UsedThings(Section& s, const std::string& game)
{
	const std::string start = "a+600,900,p b+700,950 :Feedback=0xffff a.HITPOINTS=1000 a.MAXHITPOINTS=1000 a.CLASSLEVELSUM=5 a.LEVEL=5 a%has=b0,UWAND,5,1 a%has=b1,UPOTION,1 a%has=b2,USCROLL,1 a%has=b3,UFOREVER,0 a%has=b4,UDAY,1 a%has=b5,UNOTHING,0 a%has=b6,NOFILE,1 a%has=b7,UPOTION,3 a%has=b8,USTRANGE,3";
	std::vector<std::string> cases;
	for (const char* where : { "b", "a", "700.950", "door" }) {
		for (const char* thing : { "b0", "b1", "b2", "b3", "b4", "b5", "b6", "b7", "b9" }) cases.push_back(fmt::format("| uses:a:{}:0:{}", thing, where));
	}
	for (const char* where : { "b", "700.950" }) {
		// the aura, until it is used up, and the other ability, which waits for the next day
		cases.push_back(fmt::format("| uses:a:b0:0:{}*2", where));
		cases.push_back(fmt::format("| uses:a:b0:0:{}:16*6", where));
		cases.push_back(fmt::format("| uses:a:b0:1:{0}:16*2 uses:a:b0:0:{0}:16", where));
		cases.push_back(fmt::format("| uses:a:b4:0:{}:16*2", where));
		cases.push_back(fmt::format("| uses:a:b0:5:{}", where));
		for (const int flag : { 1, 2, 4, 8, 16, 32 }) cases.push_back(fmt::format("| uses:a:b1:0:{}:{}", where, flag));
		for (const char* words : { "a%aura=10", "a%aura=10 a.AURACLEANSING=1", "a.HELD=1", "a.STATE_ID=8", "a%selected=1" }) {
			cases.push_back(fmt::format("{} | uses:a:b0:0:{}", words, where));
		}
		// an empty place or a missing file keep the aura
		cases.push_back(fmt::format("a%aura=10 a.AURACLEANSING=1 | uses:a:b9:0:{0} uses:a:b6:0:{0}", where));
		if (game != "iwd2") continue;
		// The skill and a roll against the level of the thing. A thief needs it for wands and scrolls.
		const std::string thief = "a.LEVELTHIEF=5 a.MAGICDEVICE=8 a.INT=10 a.CHR=10";
		for (const char* thing : { "b0", "b2", "b1", "b8" }) {
			for (int seed = 1; seed <= 4; ++seed) cases.push_back(fmt::format("{} | seed:{} uses:a:{}:0:{}", thief, seed, thing, where));
		}
		for (const char* flags : { "1", "16", "32" }) cases.push_back(fmt::format("{} | uses:a:b8:0:{}:{}", thief, where, flags));
		cases.push_back(fmt::format("{} :Feedback=0 | uses:a:b8:0:{}", thief, where));
	}
	Fights(s, { { game, "casting", start, cases } }, false, "projectiles");
}

// ---- T718 ----

static void SparksInAreas(Section& s, const std::string& game)
{
	std::vector<std::string> cases;
	// the high word counts for nothing, and the time is that of the game except for two kinds
	for (const char* kind : { "0", "1", "2", "3", "7", "0x10001" }) {
		cases.push_back(fmt::format(":Time=20 | sparkle:60:5:{}:600.900 view*8", kind));
		cases.push_back(fmt::format(":Time=20 | sparkle:0:12:{}:600.900:0:10 view*8 fade:580.890:0 view*3", kind));
		cases.push_back(fmt::format(":Time=20 | sparkle:60:3:{}:600.900:0x11 view*4", kind));
	}
	// until all have ended
	cases.push_back("| sparkle:0:1:2:600.900:0:8 view*40");
	cases.push_back(":Time=20 | sparkle:24:1:0:600.900 view:1:200*70");
	// the colors, which fade
	for (const int color : { 0, 7, 8, 9, 10, 11, 12 }) cases.push_back(fmt::format("| sparkle:0:{}:2:600.900:0:4 view*13", color));
	// the color is one byte
	cases.push_back("| sparkle:0:0x103:3:600.900 view*3");
	// the order in the list, and who fades: the first one whose box begins there
	cases.push_back("| sparkle:0:1:1:600.900 sparkle:0:2:1:300.500 sparkle:0:3:1:620.900 sparkle:0:4:3:600.900 sparkle:0:5:2:600.890:0:20 sparkle:0:6:2:600.1000 view fade:580.870:0 view fade:580.870:1 view fade:580.870:1 view fade:600.900:1 fade:280.470:1 view*2");
	// they move only if the time of the game went on, and one that does not move, as the last time is too near, is gone
	cases.push_back("| sparkle:0:1:3:600.900 view view:0 view:0:200 view:1:40 view:1:33 view:1:32");
	cases.push_back("| sparkle:0:1:3:600.900 view:1:66:300.500 view:1:66:900.900");
	cases.push_back("| sparkle:0:1:3:600.900 halts:9 view*3");
	// a dream
	cases.push_back(":AreaFlags=8 | sparkle:0:1:2:600.900:0x11 view*3");
	Fights(s, { { game, "-", "", cases } }, false, "projectiles");
}

static void CompoundAnimations(Section& s, const std::string& game)
{
	std::vector<std::string> cases;
	// the length wraps around, so it matters what time it is
	for (const char* time : { "20", "100000" }) {
		for (const char* name : { "BOTH", "INNER", "ROWS", "NAMED" }) cases.push_back(fmt::format(":Time={} | cell:{}:600.900 view*60", time, name));
		for (const char* name : { "ODD", "LOST", "EMPTY", "ONCE", "AGAIN", "PHASES", "LOOP" }) cases.push_back(fmt::format(":Time={} | cell:{}:600.900 view*12", time, name));
	}
	cases.push_back("| cell:NOFILE:600.900 cell:LONG:600.900:1 view cell:PHASES:500.800:1 view*3");
	// jumps past the end of an entry, and before its begin
	cases.push_back("| cell:BOTH:600.900 view:12 view:0 view:1000");
	// the order among each other and with others of the same height, and one in another part of the view. A launch takes the animations away, so it comes first
	cases.push_back("| launch:-:5:600.900:speed=0 cell:LOOP:600.900 cell:AGAIN:620.900 cell:ONCE:300.500 cell:ROWS:640.900 cell:LOOP:600.1000 sparkle:0:1:3:660.900 sparkle:0:1:3:660.901 view view:1:66:290.480");
	// stopped time, and a dream
	cases.push_back("| cell:BOTH:600.900 view*3 halts:4 view*6");
	cases.push_back(":AreaFlags=8 | cell:BOTH:600.900 view*3");
	Fights(s, { { game, "pictures", "", cases } }, false, "projectiles");
}

static void Portals(Section& s, const std::string& game)
{
	std::vector<std::string> cases;
	cases.push_back("| view gate:2 view*60 gate:1 view*25 gate:3 view*4");
	// a frame for each picture, and slower than that
	cases.push_back("| gate:2 view:1:33*40");
	Fights(s, { { game, "pictures", "", cases } }, false, "projectiles");
}

// ---- T719 ----

static void OverlaysOf(Section& s, const std::string& game)
{
	const auto sanctuary = [](uint32_t bits, int ticks) { return fmt::format("wears:a:{}=0x{:x}:{}", IE_SANCTUARY, bits, ticks); };
	const bool isFirst = game == "bg2";
	std::vector<std::string> cases;
	for (int bit = 0; bit < 32; ++bit) {
		const uint32_t bits = uint32_t(1) << bit;
		std::string one = fmt::format("| {} {}", sanctuary(bits, 1), sanctuary(0, 0));
		// it does not come back while it goes away
		if (isFirst && bit < 4) one += fmt::format(" cells:a:1 {} cells:a:8 {} {}", sanctuary(bits, 0), sanctuary(0, 0), sanctuary(bits, 1));
		cases.push_back(one);
	}
	// all at once, and one for another
	cases.push_back(fmt::format("| {} {} {}", sanctuary(0xffffffff, 1), sanctuary(0x0f0f0f0f, 1), sanctuary(0xf0f0f0f0, 1)));
	for (const int stat : { IE_ENTANGLE, IE_MINORGLOBE, IE_SHIELDGLOBE, IE_GREASE, IE_WEB, IE_BOUNCE }) {
		std::string one = "|";
		for (const auto& step : std::vector<std::pair<int, int>> { { 1, 1 }, { 3, 0 }, { 2, 0 }, { 2, 8 }, { 1, 0 }, { 0, 0 } }) one += fmt::format(" wears:a:{}={}:{}", stat, step.first, step.second);
		cases.push_back(one);
	}
	// both ways to have the same one
	cases.push_back(fmt::format("| wears:a:{0}=1+{1}=0x40:1 wears:a:{0}=1+{1}=0:0", IE_MINORGLOBE, IE_SANCTUARY));
	const std::string some = sanctuary(0x01010031, 0);
	// invisible in both ways, and that only counts for others than members
	for (const char* words : { "a.STATE_ID=0x10", "a.STATE_ID=0x400000", "a.STATE_ID=0x400010" }) {
		cases.push_back(fmt::format("{} | {}", words, some));
		cases.push_back(fmt::format("{} | {}", words, "wears" + some.substr(5, 1) + "c" + some.substr(7)));
	}
	// Otiluke's sphere, whose size depends on the actor
	for (const int looks : { 0x11, 0x12, 0x13, 0x14, 0x1200 }) cases.push_back(fmt::format("a%looks=0x{:x} | {}", looks, sanctuary(0x400, 1)));
	// each eye turns them once
	std::string eyes = "| " + sanctuary(0xc00000, 0);
	for (const int bits : { 0x10, 0x30, 0x70, 0xf0, 0x1f0, 0x3f0, 0x7f0, 0x450, 0x451, 0 }) eyes += fmt::format(" wears:a:{}=0x{:x}:0", IE_EXTSTATE_ID, bits);
	cases.push_back(eyes + " cells:a:1");
	cases.push_back(fmt::format("| wears:a:{}=0xc00000+{}=0x150:0 cells:a:2", IE_SANCTUARY, IE_EXTSTATE_ID));
	// what effects add comes last
	cases.push_back(fmt::format("| given:a:0x11 {0} {0} given:a:1 {0} given:a:0 {0}", sanctuary(2, 0)));
	cases.push_back(fmt::format("| given:a:2 {} {} given:a:0 {}", sanctuary(2, 0), sanctuary(0, 0), sanctuary(0, 0)));
	// it only sets the stat
	cases.push_back(fmt::format("| overlay:a:4 {} overlay:a:32 overlay:a:0 reset:a cells:a:0", sanctuary(0, 0)));
	// the picture of the sanctuary goes away at once
	cases.push_back(fmt::format("| {} reset:a cells:a:0 cells:a:1 {}", sanctuary(3, 1), sanctuary(2, 0)));
	cases.push_back(fmt::format("| {} reset:a cells:a:0", sanctuary(2, 1)));
	if (game == "bg2ee") {
		// the Enhanced Editions have effects with another picture: only with the parameter 1 and a name
		for (const auto& one : std::vector<std::pair<const char*, int>> { { "Sanctuary", 1 }, { "Entangle", 2 }, { "MinorGlobe", 0x40 }, { "ShieldGlobe", 8 }, { "Web", 0x20 }, { "Grease", 0x10 } }) {
			for (const char* values : { "0,1,0,0,0,0,OWNEE", "0,2,0,0,0,0,OWNEE", "0,1" }) cases.push_back(fmt::format("a!Overlay:{},{} | {} {}", one.first, values, sanctuary(one.second, 1), sanctuary(0, 0)));
		}
		cases.push_back(fmt::format("a!Overlay:Sanctuary,0,1,0,0,0,0,OWNEE | {} {}", sanctuary(0xfe, 1), sanctuary(0xff, 1)));
	}
	Fights(s, { { game, "overlays", "a+600,900 c+700,900,p", cases } }, false, "projectiles");
}

static void DrawnProjectiles(Section& s, const std::string& game)
{
	std::vector<std::string> cases;
	const auto draw = [&](const std::string& changes, const std::string& steps = "draws:4", const char* where = "760.840", const std::string& words = "") {
		cases.push_back(fmt::format("{} | launch:a:5:{}:image=MOVES,shadow=SHADE/1,colors=30/35/40/45/50/55/60{} {}", words, where, changes.empty() ? "" : "," + changes, steps));
	};
	// each direction of each number of them
	const std::vector<const char*> goals { "600.1100", "550.1100", "450.1050", "400.980", "400.900", "400.820", "450.750", "550.700", "600.700", "650.700", "750.750", "800.820", "800.900", "800.980", "750.1050", "650.1100" };
	for (const int aim : { 0, 1, 5, 9, 16 }) {
		std::string all = "|";
		for (const char* goal : goals) {
			if (aim < 2 && goal != goals[0] && goal != goals[3]) continue;
			all += fmt::format(" launch:a:5:{}:image=MOVES,aim={},sequence=2", goal, aim);
		}
		cases.push_back(all + " draws:3");
	}
	draw("");
	draw("image=NOFILE");
	draw("shadow=NOFILE/0,travel=32");
	// each flag of travel, and those that go together
	for (const int flag : std::vector<int> { TravelData::PTF_COLOUR, TravelData::PTF_TINT, TravelData::PTF_SHADOW, TravelData::PTF_LIGHT, TravelData::PTF_TRANS, TravelData::PTF_BRIGHTEN, TravelData::PTF_BLEND, TravelData::PTF_TRANS_BLEND, 0x3e9 }) {
		draw(fmt::format("travel={},light=200/30/20", flag));
	}
	draw("palette=MPALETTE");
	draw("palette=NOFILE");
	for (const int flag : { PEF_HALFTRANS, PEF_TINT, PEF_HALFTRANS | PEF_TINT, PEF_RANDOM, PEF_CYCLE, PEF_CYCLE | PEF_RANDOM }) draw(fmt::format("ext=0x{:x},travel=8", flag));
	draw(fmt::format("ext=0x{:x},colors=200", PEF_TINT));
	// all cycles on top of each other
	for (const char* image : { "PILLAR", "MOVES", "LONG" }) draw(fmt::format("ext=0x{:x},image={},travel=0xa0", PEF_PILLAR, image));
	for (int bend = 0; bend < 5; ++bend) draw(fmt::format("bend={}", bend), "draws:9");
	draw("bend=1", "draws:3", "600.900");
	draw("bend=2,travel=0x60,light=100/10/10", "draws:9", "300.1000");
	// a line stays at its end for some time
	draw(fmt::format("ext=0x{:x},travel=8", PEF_LINE), "draws:3");
	draw(fmt::format("ext=0x{:x},travel=0x81,aim=9", PEF_LINE), "draws:3");
	// one that pops in and out: the first picture, the second one, and the first one backwards
	draw(fmt::format("ext=0x{:x},travel=0x28", PEF_POP | PEF_NO_TRAVEL), "draws:40");
	draw(fmt::format("ext=0x{:x},travel=0x28", PEF_POP), "draws:12");
	draw(fmt::format("ext=0x{:x},travel=0x28,image=LONG", PEF_POP | PEF_NO_TRAVEL), "draws:14");
	// the time stands still
	for (const int flags : { 0, int(PEF_LINE), int(PEF_PILLAR), int(PEF_POP) }) {
		for (const int travel : { 0x28, 0x4028 }) draw(fmt::format("ext=0x{:x},travel=0x{:x}", flags, travel), "draws:3 halts:3 draws:5");
	}
	// a dream, and the night
	for (const char* words : { ":AreaFlags=8", ":AreaType=3 :Time=3", ":AreaType=3 :Time=13500", ":AreaType=3 :Time=60000" }) {
		for (const int travel : { 0x40, 0x48 }) draw(fmt::format("travel=0x{:x},light=100/10/10", travel), "draws:2", "760.840", words);
	}
	// without its smoke it loses all other flags, and so has no light
	draw("travel=0x4a,light=100/10/10", "draws:2");
	// sparks, from their flag and their color, at a height and on the ground
	for (const char* changes : { "flags=1,spark=5", "flags=1,spark=5,bend=1", "flags=1", "spark=5", "flags=1,spark=5,travel=32" }) draw(changes, "draws:4");
	cases.push_back("| launch:-:109:760.840:flags=1,spark=5 draws:4");
	// the colors of the target
	cases.push_back(fmt::format("| launch:a:5:b:ext=0x{:x},pulse=0x44332211/30,fx=1 draws:12", PEF_RGB));
	// traps that wait: with the picture only if it is to be seen, and until its frame 30
	for (const char* area : { "area=4/96/96/3/2", "area=5/96/96/3/2" }) draw(area, "draws:12", "760.840", "b=760,850");
	draw("area=0x2005/96/96/3/2,image=LONG", "draws:45", "700.900", "b=700,910");
	draw("area=0x2004/96/96/3/2,image=LONG", "draws:45", "700.900", "b=700,910");
	// explosions with children, and those with figures
	for (const int kind : { 600, 601, 605, 611 }) cases.push_back(fmt::format("| launch:a:{}:650.900:fx=1 burn:7 draws:2", kind));
	for (const char* figure : { "0", "0x11" }) cases.push_back(fmt::format("| launch:a:620:650.900:area=0x20/96/96/2/3,color=4,figure={} draws:7", figure));
	cases.push_back("| launch:a:620:650.900:area=0x21/96/96/2/3,color=4,image=MOVES draws:7");
	Fights(s, { { game, "pictures", "a+600,900,p b+760,840", cases } }, false, "projectiles");
}

static void ProjectileVectors(VectorFile& file)
{
	struct Kind {
		const char* title;
		std::vector<const char*> games;
		std::function<void(Section&, const std::string&)> run;
	};
	const std::vector<Kind> kinds {
		{ "flights of files", { "bg2", "iwd2", "pst" }, FlightsOfFiles },
		{ "starts of projectiles", { "bg2", "iwd2", "pst" }, StartsOfProjectiles },
		{ "hits of projectiles", { "bg2", "iwd2" }, HitsOfProjectiles },
		{ "projectiles in stopped time", { "bg2" }, StoppedTime },
		{ "launched attacks", { "bg2", "iwd2" }, LaunchedAttacks },
		{ "explosions of files", { "bg2", "iwd2" }, ExplosionsOfFiles },
		{ "counted targets", { "bg2" }, CountedTargets },
		{ "traps of areas", { "bg2", "iwd2" }, TrapsOfAreas },
		{ "wild surges", { "bg2" }, WildSurges },
		{ "casts in special places", { "bg2", "how", "iwd2", "pst" }, SpecialCasts },
		{ "healing on a rest", { "bg2", "iwd2" }, HealingRests },
		{ "things that are used", { "bg2", "iwd2", "pst" }, UsedThings },
		{ "sparks in an area", { "bg2" }, SparksInAreas },
		{ "compound animations", { "bg2" }, CompoundAnimations },
		{ "portals", { "pst" }, Portals },
		{ "overlays", { "bg2", "bg2ee", "how", "iwd2" }, OverlaysOf },
		{ "drawn projectiles", { "bg2" }, DrawnProjectiles },
	};
	for (const auto& kind : kinds) {
		for (const char* game : kind.games) {
			const std::string title = fmt::format("{} in {}", kind.title, game);
			Guarded(file, title, [&] {
				// before the first file is loaded, and nothing else asks for it
				showsPictures = std::string(kind.title) == "sparks in an area" || std::string(kind.title) == "compound animations" || std::string(kind.title) == "portals" || std::string(kind.title) == "overlays" || std::string(kind.title) == "drawn projectiles";
				Section s(file, title, Section::ALL);
				kind.run(s, game);
			});
		}
	}
}

// ---- T625 ----

static void KnownProjectiles(VectorFile& file)
{
	// Bit 2 of the flags of the area
	const std::string dead = "a cast in an area without magic (D964)";
	Guarded(file, dead, [&] {
		Section s(file, dead, Section::ALL);
		std::vector<std::string> cases;
		for (const char* caster : { "a", "door" }) {
			for (const char* spell : { "SPWI301", "CHLA" }) cases.push_back(fmt::format("| casts:{0}:{1}:b ends:{0}", caster, spell));
		}
		Fights(s, { { "bg2", "casting", "a+600,900,p b+700,900 :AreaType=1 :AreaFlags=4", cases } }, false, "projectiles");
	});
	// The rows of tests/resources/projectiles/broken/wildmag.2da: "3.1" with a cast that fails, and "5" with nobody but the party. The codes without a number read behind the end of their parts, so they get no run.
	const std::string broken = "wild surges that end the program (D965)";
	Guarded(file, broken, [&] {
		Section s(file, broken, Section::ALL);
		std::vector<std::string> cases;
		for (const int row : { 8, 9 }) {
			for (const char* where : { "c", "700.900" }) {
				// the seed is the number of the case
				RNG::getInstance().engine.seed(uint64_t(cases.size() + 1));
				cases.push_back(fmt::format("a.SURGEMOD={}{} | direct:a:SPWI301:{}:5", row - RAND(1, 100), row == 8 ? " a.SPELLFAILUREMAGE=1000" : "", where));
			}
		}
		Fights(s, { { "bg2", "broken", "a+600,900,p c+640,900,p a.FORCESURGE=7", cases } }, true, "projectiles");
	});
	const std::string lost = "casts and items without an area (D966)";
	Guarded(file, lost, [&] {
		Section s(file, lost, Section::ALL);
		Fights(s, { { "bg2", "casting", "a+600,900,p b+700,900 a%has=b0,UWAND,5,1 a%area=1", { "| casts:a:SPWI301:b", "| casts:a:SPWI301:700.900", "| uses:a:b0:0:b", "| uses:a:b0:0:700.900" } } }, true, "projectiles");
	});
	// The number 0 has PEF_ITERATION in this folder, and 1 below it is a number that is too high. A place as target ends the second one before it starts.
	const std::string itself = "a projectile with the number 0 that makes another one (D961)";
	Guarded(file, itself, [&] {
		Section s(file, itself, Section::ALL);
		InGame("bg2", CombatFiles("itself", "projectiles"), [&](Map* map) {
			const Actor* target = AddCreature(map, "protagon", Point(700, 900));
			for (const int number : { 12, 0 }) {
				for (const bool place : { true, false }) {
					s.Line("{} {} {}", number, place ? "place" : "actor", CrashOrEndless([&] {
						       auto pro = core->GetProjectileServer()->GetProjectileByIndex(number);
						       if (place) {
							       map->AddProjectile(std::move(pro), Point(600, 900), Point(700, 900));
						       } else {
							       map->AddProjectile(std::move(pro), Point(600, 900), target->GetGlobalID(), false);
						       }
						       FlightTick(map);
					       }));
				}
			}
		});
	});
	const std::string counted = "a spell that is thrown back by name a number of times (D971)";
	Guarded(file, counted, [&] {
		Section s(file, counted, Section::ALL);
		std::vector<std::string> cases;
		for (const char* names : { "SOURCE/SOURCE", "SOURCE/-", "SOURCE/OTHER", "OTHER/SOURCE" }) {
			cases.push_back(fmt::format("b.BOUNCE=0x2000 b!Bounce:SpellDec,2,0,0,0,0,0,SOURCE | hit:a:12:b:fx=3/5/7/{}/0/0x400*3", names));
		}
		Fights(s, { { "bg2", "counted", "a+600,900,p b+600,900 a.EA=2", cases } }, false, "projectiles");
	});
	// Three projectiles with a trail, the last one in the middle. Each trail as "name place, place that decides the order".
	const std::string trails = "the order of the trails of projectiles (D973)";
	Guarded(file, trails, [&] {
		Section s(file, trails, Section::ALL);
		InGame("bg2", CombatFiles("-", "projectiles"), [&](Map* map) {
			for (const int y : { 300, 500, 400 }) map->AddProjectile(core->GetProjectileServer()->GetProjectileByIndex(233), Point(300, y), Point(600, y));
			for (int tick = 0; tick < 6; ++tick) {
				FlightTick(map);
				std::string text;
				for (const auto& cell : map->*Get(CellsOf())) text += fmt::format(" {}@{},{}", Text(cell->ResName), Str(cell->GetSingleObject()->Pos), Str(cell->Pos));
				s.Line("{}{}", tick, text);
			}
		});
	});
	// The same twice, with the same seed: a web, a cloud and a cone that fill their area, and a fireball. Then two walls at once with somebody in each, and each of them alone.
	const std::string shared = "the second one of a kind shares its area (D960)";
	Guarded(file, shared, [&] {
		Section s(file, shared, Section::ALL);
		std::vector<std::string> cases;
		for (const int number : { 605, 601, 611, 600 }) cases.push_back(fmt::format("| seed:1 launch:a:{0}:700.900:fx=1 burn:90 seed:1 launch:a:{0}:700.900:fx=1 burn:90", number));
		const std::string walls = "a>4 b+900,900 c+900,600 | ";
		cases.push_back(walls + "launch:a:622:900.900:fx=1 launch:a:622:900.600:fx=1 burn:12");
		cases.push_back(walls + "launch:a:622:900.900:fx=1 burn:12");
		cases.push_back(walls + "launch:a:622:900.600:fx=1 burn:12");
		Fights(s, { { "bg2", "-", "a+600,900,p", cases } }, false, "projectiles");
	});
	const std::string walls = "walls without an area or a size (D963, D975)";
	Guarded(file, walls, [&] {
		Section s(file, walls, Section::ALL);
		InGame("bg2", CombatFiles("-", "projectiles"), [&](Map* map) {
			// the last one is the wall of fire of bg2
			for (const auto& wall : std::vector<std::pair<int, int>> { { 12, 0 }, { 12, PEF_WALL }, { 98, 0 } }) {
				s.Line("{} {:x} {}", wall.first, wall.second, CrashOrNot([&] {
					       auto pro = core->GetProjectileServer()->GetProjectileByIndex(wall.first);
					       pro->ExtFlags |= wall.second;
					       map->AddProjectile(std::move(pro), Point(600, 900), Point(700, 900));
					       for (int i = 0; i < 20; ++i) FlightTick(map);
				       }));
			}
		});
	});
	// A center with a tint and a direction. Each animation of the area as "name place", then after its first update "place tint direction", and those of what the explosion made before that.
	const std::string center = "the center of an explosion (D972)";
	Guarded(file, center, [&] {
		Section s(file, center, Section::ALL);
		InGame("bg2", CombatFiles("-", "projectiles"), [&](Map* map) {
			for (const char* name : { "SPFIREPI", "SPCOMEX1" }) {
				auto pro = ProjectileFor(nullptr, 620);
				ChangeProjectile(*pro, { "area=0x400/80/80/4/1/0/9", "color=3", std::string("spread=-/-/") + name, "ext=0x10" }, 0);
				map->AddProjectile(std::move(pro), Point(600, 900), Point(700, 900));
				for (int i = 0; i < 20; ++i) FlightTick(map);
				auto& cells = map->*Get(CellsOf());
				for (const auto& cell : cells) {
					s.Line("{} {}", Text(cell->ResName), Str(cell->Pos));
					cell->UpdateDrawingState(-1);
					const auto* shown = cell->GetSingleObject();
					s.Line("shown {} {:x} {}", Str(shown->Pos), shown->Tint.Packed(), int(shown->Orientation));
				}
				cells.clear();
			}
		});
	});
	// Each animation is loaded, added and moved for three ticks: its entries, whether it ended in the last one, or that this ends the program. The last word is how DrawMap ends that asks for the walls around it.
	const std::string mixed = "animations that are made of the wrong files (D967)";
	Guarded(file, mixed, [&] {
		Section s(file, mixed, Section::ALL);
		InGame("bg2", CombatFiles("pictures", "projectiles"), [&](Map* map) {
			const auto stencil = Original<BlitFlags (*)(Map*, const ScriptedAnimation*, const Region&, int)>("_ZN5GemRB3Map37SetDrawingStencilForScriptedAnimationEPKNS_17ScriptedAnimationERKNS_6RegionEi");
			for (const char* name : { "LOOP", "BOTH", "WRONG", "SAYSVEF", "SAYSTAB", "ITSELF" }) {
				const auto run = [&](std::string& answer) {
					auto cell = gamedata->GetVEFObject(ResRef(name), false);
					bool ended = false;
					for (int tick = 0; tick < 3; ++tick) {
						++core->GetGame()->GameTime;
						worldClock += 66;
						ended = cell->UpdateDrawingState(-1);
					}
					answer = fmt::format("entries {} ended {}", ((*cell).*Get(EntriesOf())).size(), int(ended));
					return cell;
				};
				std::string answer;
				const std::string end = CrashOrEndless([&] { run(answer); });
				if (end != "crash") {
					auto cell = run(answer);
					answer += fmt::format(" walls {}", CrashOrNot([&] { stencil(map, cell->GetSingleObject(), Region(0, 0, 640, 480), 0); }));
				}
				s.Line("{} {} {}", name, end, answer);
			}
		});
	});
	const std::string away = "sparks of a projectile in another part of the area (D969)";
	Guarded(file, away, [&] {
		showsPictures = true;
		Section s(file, away, Section::ALL);
		std::vector<std::string> cases;
		for (const char* corner : { "0.0", "500.700" }) {
			cases.push_back(fmt::format("| launch:a:5:760.840:flags=1,spark=5 draws:4:{}", corner));
			cases.push_back(fmt::format("| launch:a:620:650.900:area=0x20/96/96/2/3,color=4 draws:7:{}", corner));
		}
		Fights(s, { { "bg2", "pictures", "a+600,900,p", cases } }, false, "projectiles");
	});
	const std::string missing = "drawn projectiles without their picture (D970)";
	Guarded(file, missing, [&] {
		Section s(file, missing, Section::ALL);
		InGame("bg2", CombatFiles("pictures", "projectiles"), [&](Map* map) {
			for (const ieDword flags : { ieDword(0), ieDword(PEF_POP), ieDword(PEF_LINE), ieDword(PEF_PILLAR) }) {
				for (const char* image : { "MOVES", "NOFILE" }) {
					for (const char* shadow : { "SHADE", "NOFILE" }) {
						s.Line("{:x} {} {} {}", flags, image, shadow, CrashOrNot([&] {
							       showsPictures = true;
							       std::vector<std::string> calls;
							       drawn = &calls;
							       auto pro = ProjectileFor(nullptr, 5);
							       ChangeProjectile(*pro, { fmt::format("ext=0x{:x}", flags), "travel=32", std::string("image=") + image, std::string("shadow=") + shadow + "/0" }, 0);
							       Projectile* flying = map->AddProjectile(std::move(pro), Point(600, 900), Point(760, 840));
							       for (int i = 0; i < 6; ++i) {
								       FlightTick(map);
								       flying->Draw(Region(0, 0, 640, 480), BlitFlags::NONE);
							       }
						       }));
					}
				}
			}
		});
	});
	// The rows of tests/resources/projectiles/focus/wildmag.2da: three projectiles, and the effects of the caster also for the target. The bonus for the save is 2, and durations have 150 percent.
	const std::string focus = "a focus that counts again in one cast (D982)";
	Guarded(file, focus, [&] {
		Section s(file, focus, Section::ALL);
		const int seed = SeedFor(50);
		std::vector<std::string> cases;
		for (const int row : { 1, 2 }) cases.push_back(fmt::format("a.SURGEMOD={} | seed:{} direct:a:SPWI301:b:5", row - 50, seed));
		Fights(s, { { "bg2", "focus", "a+600,900,p b+700,900 a.FEAT_ARMORED_ARCANA=1 a.SPELLDURATIONMODMAGE=150 a.FORCESURGE=7", cases } }, false, "projectiles");
	});
	// A line and a lightning hit on their way: an enemy, an ally and a neutral. Their caster is there, goes away, or never was.
	const std::string gone = "a line without an area whose caster is gone (D985)";
	Guarded(file, gone, [&] {
		Section s(file, gone, Section::ALL);
		std::vector<std::string> cases;
		for (const char* ext : { "0x4000", "0x2" }) {
			cases.push_back(fmt::format("| launch:e:12:900.900:fx=1,ext={} burn:60", ext));
			cases.push_back(fmt::format("| launch:e:12:900.900:fx=1,ext={} goes:e burn:60", ext));
			cases.push_back(fmt::format("| launch:-:12:900.900:fx=1,ext={} burn:60", ext));
		}
		Fights(s, { { "bg2", "-", "e+600,900 b+700,900 c+750,900 n+800,900 e.EA=255 b.EA=255 c.EA=2 n.EA=128", cases } }, false, "projectiles");
	});
	// Each color of a smoke with the first place in the palette that has it
	const std::string smoke = "the colors of a smoke (D987)";
	Guarded(file, smoke, [&] {
		Section s(file, smoke, Section::ALL);
		InGame("bg2", CombatFiles("-", "projectiles"), [&](Map* map) {
			auto pro = ProjectileFor(nullptr, 12);
			pro->travelData.flags |= TravelData::PTF_SMOKE;
			pro->SmokeAnimID = 0x1200;
			pro->SmokeSpeed = 1;
			for (int i = 0; i < 7; ++i) pro->SmokeGrad[i] = ieByte(i + 1);
			map->AddProjectile(std::move(pro), Point(600, 900), Point(700, 900));
			for (int i = 0; i < 3; ++i) FlightTick(map);
			const auto& cells = map->*Get(CellsOf());
			const auto* shown = cells.front()->GetSingleObject();
			for (int i = 0; i < 7; ++i) {
				const auto& colors = core->GetPalette16(i + 1);
				int place = 0;
				while (place < 244 && !std::equal(&colors[0], &colors[12], shown->palette->cbegin() + place)) ++place;
				s.Line("{} at {}", i + 1, place);
			}
		});
	});
	// Targets around the height of a cone, which starts 31 below its caster: a narrow one to the east-south-east and a wide one to the north-east
	const std::string level = "targets at the height of a cone (D992)";
	Guarded(file, level, [&] {
		Section s(file, level, Section::ALL);
		std::vector<std::string> cases;
		for (const char* cone : { "792.969:fx=1,area=0x800/0/130/3/1/60", "771.829:fx=1,area=0x800/0/130/3/1/180" }) cases.push_back(fmt::format("| launch:a:620:{} burn:12", cone));
		Fights(s, { { "bg2", "-", "a+700,900,p b+760,930 c+761,931 d+762,932 f+640,930 g+639,931 h+638,932", cases } }, false, "projectiles");
	});
}

#endif
