// host_avpx_flood_test.cpp: THE LEVEL'S LOOK AND PLAY (avpx_flood.h) as BYTES and as the Weather screen's form, with no level open and no window: levels made here,
// byte by byte, and the form's parts made as the window makes them. It holds:
//   THE BYTES: a level with no AvPx data reads no record, every field the game's own; a record written is one AVPXFLOD, the game's own writer's bytes, at the level's end,
//   and reads back the same; written again it changes no byte; the records of other kinds stay, byte for byte, in their places; of two records the first is taken and a
//   write leaves one; a record the game's reader leaves out whole (too short, layout 0, a newer breaking number, a material that is not snow or water), alone or after one
//   that reads, makes the editor refuse; a record of a NEWER LAYOUT reads, and the editor refuses to write over it; a field outside its values is read as the game's own
//   and counted; a damaged block and two AVPXDATA are refused, with nothing written.
//   THE FORM: one row for the material, then the game's table row for row (its keys in its order); the parts hold every choice and give the same choices back; a number's
//   box shows only with "this level's"; the game's own is shown with today's value, read from the game; a yes / no field's words are the game's own; a box typed outside
//   its field's values is refused, the row named; Flood_Same.
//   THE GAME'S OWN WHILE A LEVEL'S RECORD IS PUT ON: the game's loader, which the editor builds, puts the shown level's record on the game's switches (FloodApply::Apply);
//   "the game's own" still reads the switches as the game started them, and the switches come back at PutBack.
// Written 2026-12-28 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
#include <stdio.h>
#include <string.h>

#include <string>
#include <vector>

#include "avpx_data.h"
#include "avpx_flood.h"
#include "flood_apply.h"   // the game's own apply of a level's record, as its loader runs it

typedef std::vector<char> Bytes;

static int checks = 0, checksFailed = 0;

static void Check(bool ok, std::string const &what)
{
	checks++;

	if (!ok)
	{
		checksFailed++;
	}

	printf("  %s  %s\n", ok ? "ok" : "FAILED", what.c_str());
}

static void AddInt(Bytes *b, int32_t v)
{
	char raw[4];

	memcpy(raw, &v, 4);
	b->insert(b->end(), raw, raw + 4);
}

static void PutInt(Bytes *b, size_t at, int32_t v)
{
	memcpy(b->data() + at, &v, 4);
}

// A chunk of that name holding payload, its size right (or `size` when it is given: a size that lies)
static Bytes Chunk(char const *name, Bytes const &payload, int32_t size = -1)
{
	Bytes c(name, name + 8);

	AddInt(&c, size >= 0 ? size : (int32_t)(12 + payload.size()));
	c.insert(c.end(), payload.begin(), payload.end());
	return c;
}

static Bytes Join(std::vector<Bytes> const &parts)
{
	Bytes all;

	for (Bytes const &p : parts)
	{
		all.insert(all.end(), p.begin(), p.end());
	}

	return all;
}

// A level: REBINFF2 holding these top chunks, its own size right
static Bytes Level(std::vector<Bytes> const &top)
{
	return Chunk("REBINFF2", Join(top));
}

// Two plain chunks a level holds before AvPx's block, standing in for a real level's
static Bytes Header()
{
	Bytes p;

	AddInt(&p, 7);
	AddInt(&p, 0);
	return Chunk("REBENVDT", p);
}

static Bytes Object()
{
	return Chunk("RBOBJECT", Bytes(16, 'o'));
}

// A record of a kind the form doesn't know, standing in for the weather's and the water's
static Bytes Duck(char fill)
{
	return Chunk("AVPXDUCK", Bytes(8, fill));
}

// The body the game's own writer makes for these choices, and the record holding it
static Bytes FloodBody(FloodSettings::Settings const &settings)
{
	Bytes body((size_t)FloodSettings::kBodyBytes, 0);

	FloodSettings::Write(settings, reinterpret_cast<unsigned char *>(body.data()));
	return body;
}

static Bytes FloodRecord(FloodSettings::Settings const &settings)
{
	return Chunk("AVPXFLOD", FloodBody(settings));
}

// Water, its bump 30 mm, the height fog off, the rest the game's own (the spec's write scene)
static FloodSettings::Settings Water()
{
	FloodSettings::Settings settings;

	settings.material = kAvPxCardMaterialWater;
	settings.field[FloodSettings::kWave] = 30;
	settings.field[FloodSettings::kFog] = FloodSettings::kNo;
	return settings;
}

// Snow, its edge with no balls drawn, the snow ending at a wall's foot, the old wall pattern
static FloodSettings::Settings Snow()
{
	FloodSettings::Settings settings;

	settings.material = kAvPxCardMaterialSnow;
	settings.field[FloodSettings::kBalls] = 0;
	settings.field[FloodSettings::kWallFoot] = FloodSettings::kNo;
	settings.field[FloodSettings::kWallPattern] = FloodSettings::kNo;
	return settings;
}

static void TheBytes()
{
	Bytes const plain = Level({ Header(), Object() });
	FloodSettings::Settings const water = Water();
	FloodSettings::Settings const snow = Snow();
	host::FloodRead read;
	Bytes made, again;
	std::string why;

	Check(host::Flood_FromImage(plain, &read) && !read.has && read.records == 0 && read.containers == 0 && !read.newerLayout &&
	          host::Flood_Same(read.settings, FloodSettings::Settings()),
	      "a level with no AvPx data holds no look and play record: snow, every field the game's own");

	// water: one record, the game's writer's bytes, in AVPXDATA at the level's end
	Bytes const withWater = Level({ Header(), Object(), Chunk("AVPXDATA", FloodRecord(water)) });

	Check(host::Flood_ToImage(plain, water, &made, &why) == host::FloodResult::Done && made == withWater,
	      "water written to it: AVPXDATA made at the end, holding one AVPXFLOD of the game's own writer's bytes");
	Check(host::Flood_FromImage(made, &read) && read.has && read.records == 1 && read.fellBack == 0 && read.leftOut.empty() && host::Flood_Same(read.settings, water) &&
	          read.settings.field[FloodSettings::kWave] == 30 && read.settings.field[FloodSettings::kFog] == 0 && read.settings.field[FloodSettings::kMirror] == -1,
	      "read back: material 1, wave 30, fog 0 and -1 for the rest, none fallen back");
	Check(host::Flood_ToImage(made, water, &again, &why) == host::FloodResult::Done && again == made, "the same choices written again change no byte");

	// the records of other kinds stay, byte for byte, in their places
	Bytes const among = Level({ Header(), Object(), Chunk("AVPXDATA", Join({ Duck('a'), FloodRecord(water), Duck('b') })) });

	Check(host::Flood_ToImage(among, snow, &made, &why) == host::FloodResult::Done &&
	          made == Level({ Header(), Object(), Chunk("AVPXDATA", Join({ Duck('a'), FloodRecord(snow), Duck('b') })) }),
	      "a new record takes the old one's place; the records of other kinds stay as they were, in their places");

	// two that read: the game takes the first; a write leaves one, in the first's place
	Bytes const two = Level({ Header(), Object(), Chunk("AVPXDATA", Join({ FloodRecord(water), Duck('a'), FloodRecord(snow) })) });

	Check(host::Flood_FromImage(two, &read) && read.has && read.records == 2 && read.leftOut.size() == 1 && host::Flood_Same(read.settings, water),
	      "two records: the first is the one the game takes; the second is left out, in words (\"" + (read.leftOut.empty() ? std::string() : read.leftOut[0]) + "\")");
	Check(host::Flood_ToImage(two, snow, &made, &why) == host::FloodResult::Done &&
	          made == Level({ Header(), Object(), Chunk("AVPXDATA", Join({ FloodRecord(snow), Duck('a') })) }),
	      "a write leaves one: the new one in the first's place, the second dropped");

	// a record the game's reader leaves out whole: the editor can't tell what it held, so it refuses
	Bytes zeroLayout = FloodBody(water);
	Bytes newerBreaking = FloodBody(water);
	Bytes noMaterial = FloodBody(water);

	PutInt(&zeroLayout, 0, 0);
	PutInt(&newerBreaking, 0, (int32_t)((uint32_t)(FloodSettings::kNewestBreaking + 1) << 16 | (uint32_t)FloodSettings::kLayout));
	PutInt(&noMaterial, 4, 2);

	struct Whole
	{
		char const *what;
		Bytes record;
	} const wholes[] = { { "a record too short to hold its version and its material", Chunk("AVPXFLOD", Bytes(4, 0)) },
		                 { "a record of layout 0", Chunk("AVPXFLOD", zeroLayout) },
		                 { "a record with a breaking number newer than this game's", Chunk("AVPXFLOD", newerBreaking) },
		                 { "a record whose material is 2", Chunk("AVPXFLOD", noMaterial) } };

	for (Whole const &whole : wholes)
	{
		Bytes const alone = Level({ Header(), Object(), Chunk("AVPXDATA", Join({ whole.record, Duck('a') })) });
		Bytes const after = Level({ Header(), Object(), Chunk("AVPXDATA", Join({ FloodRecord(water), whole.record })) });
		Bytes untouched(3, 'u');

		Check(host::Flood_FromImage(alone, &read) && !read.has && read.refusedWhole && read.records == 1 && host::Flood_Same(read.settings, FloodSettings::Settings()),
		      std::string(whole.what) + ": left out whole, so the level plays as with none (\"" + (read.leftOut.empty() ? std::string() : read.leftOut[0]) + "\")");
		Check(host::Flood_ToImage(alone, snow, &untouched, &why) == host::FloodResult::RefusedWhole && untouched == Bytes(3, 'u'),
		      std::string(whole.what) + ": the editor refuses to change it, and writes nothing (\"" + why + "\")");
		Check(host::Flood_FromImage(after, &read) && read.has && read.refusedWhole && host::Flood_Same(read.settings, water) &&
		          host::Flood_ToImage(after, snow, &untouched, &why) == host::FloodResult::RefusedWhole && untouched == Bytes(3, 'u'),
		      std::string(whole.what) + ", after one that reads: the first is shown, and the editor still refuses");
	}

	// A NEWER LAYOUT: the game reads it (the fields it knows), so the level has it; the editor refuses to write layout 1 over it
	Bytes newer = FloodBody(water);

	PutInt(&newer, 0, FloodSettings::kLayout + 1);
	newer.resize(newer.size() + 8, 0);   // a later layout's two more numbers

	Bytes const newerLevel = Level({ Header(), Object(), Chunk("AVPXDATA", Join({ Duck('a'), Chunk("AVPXFLOD", newer) })) });
	Bytes untouched(3, 'u');

	Check(host::Flood_FromImage(newerLevel, &read) && read.has && read.newerLayout && !read.refusedWhole && host::Flood_Same(read.settings, water),
	      "a record of layout 2: the game reads the fields it knows, and the editor says it is newer");
	Check(host::Flood_ToImage(newerLevel, snow, &untouched, &why) == host::FloodResult::NewerLayout && untouched == Bytes(3, 'u') && why.find("layout 2") != std::string::npos,
	      "a record of layout 2: the editor refuses to write over it, and writes nothing (\"" + why + "\")");

	// a field outside its values: read as the game's own, and counted
	Bytes bad = FloodBody(water);

	PutInt(&bad, (size_t)FloodSettings::Fields()[FloodSettings::kMirror].at, 999);

	Check(host::Flood_FromImage(Level({ Header(), Chunk("AVPXDATA", Chunk("AVPXFLOD", bad)) }), &read) && read.has && read.fellBack == 1 && read.firstBad == "mirror" &&
	          read.settings.field[FloodSettings::kMirror] == FloodSettings::kGameOwn && read.settings.field[FloodSettings::kWave] == 30,
	      "a mirror of 999: read as the game's own and counted; the rest read");

	// a damaged block, and two AVPXDATA: refused, nothing written
	Bytes const damaged = Level({ Header(), Chunk("AVPXDATA", Join({ FloodRecord(water), Chunk("AVPXFLOD", Bytes(8, 0), 999) })) });
	Bytes const twoBlocks = Level({ Header(), Chunk("AVPXDATA", FloodRecord(water)), Object(), Chunk("AVPXDATA", Duck('a')) });

	Check(host::Flood_ToImage(damaged, snow, &untouched, &why) == host::FloodResult::CantRead && untouched == Bytes(3, 'u'),
	      "a block whose record runs past its end: refused, nothing written (\"" + why + "\")");
	Check(host::Flood_ToImage(twoBlocks, snow, &untouched, &why) == host::FloodResult::TwoContainers && untouched == Bytes(3, 'u'), "two AVPXDATA: refused, nothing written");
	Check(host::Flood_ToImage(Bytes(40, 'x'), snow, &untouched, &why) == host::FloodResult::CantRead && untouched == Bytes(3, 'u'), "bytes that are no level: refused, nothing written");

	// Flood_Same: every field and the material
	FloodSettings::Settings other = water;

	other.field[FloodSettings::kWallPattern] = FloodSettings::kYes;

	Check(host::Flood_Same(water, Water()) && !host::Flood_Same(water, other) && !host::Flood_Same(water, FloodSettings::Settings()),
	      "Flood_Same: the same choices are the same; one field or the material apart is not");
}

// Every letter 7 pixels wide, as near the window's small font as a test needs
static int32_t Width(std::string const &words)
{
	return (int32_t)(7 * words.size());
}

// The parts of one row, as avpx_flood.h lays them out from `first`: words, choice, box, help
static size_t Part(size_t first, size_t row, size_t which)
{
	return first + host::kFloodPartsARow * row + which;
}

static void TheForm()
{
	std::vector<host::DialogWidget> parts(3);   // the window's own parts before the form's
	FloodSettings::Settings const water = Water();
	FloodSettings::Settings read;
	int32_t right = 0;
	std::string wrong;
	size_t const first = host::FloodForm_Add(&parts, water, 12, Width, &right);
	bool allHidden = true;

	for (size_t i = first; i < parts.size(); i++)
	{
		allHidden = allHidden && !parts[i].visible;
	}

	Check(first == 3 && parts.size() == 3 + host::kFloodParts && allHidden && right > 12, "the form's parts follow the window's own, all of them hidden until shown");

	// the rows: the material, then the game's table, row for row, in its order
	bool tableOrder = parts[Part(first, 0, 0)].text == "BUILD-UP";

	for (int i = 0; i < FloodSettings::kFieldCount; i++)
	{
		std::string const words = parts[Part(first, (size_t)i + 1, 0)].text;
		std::string key = FloodSettings::Fields()[i].key;

		for (char &letter : key)
		{
			letter = (char)(letter >= 'a' && letter <= 'z' ? letter - 'a' + 'A' : letter);
		}

		tableOrder = tableOrder && words.find(key + " (") == 0 && parts[Part(first, (size_t)i + 1, 3)].text.find(FloodSettings::Fields()[i].sets) == 0;
	}

	Check(tableOrder, "one row for the material, then one for each field of the game's table, in its order: its key, and the game's words of what it sets");
	Check(host::Flood_Same(host::FloodForm_Picked(parts, first, FloodSettings::Settings()), water), "the parts hold every choice they were made with");
	Check(host::FloodForm_Read(parts, first, FloodSettings::Settings(), &read, &wrong) && host::Flood_Same(read, water), "and read back the same choices");

	// the shown rows: a number's box only with "this level's"
	host::FloodForm_Show(parts, first, true, 40);

	size_t const waveRow = (size_t)FloodSettings::kWave + 1, mirrorRow = (size_t)FloodSettings::kMirror + 1, fogRow = (size_t)FloodSettings::kFog + 1;

	Check(parts[Part(first, waveRow, 1)].visible && parts[Part(first, waveRow, 2)].visible && parts[Part(first, waveRow, 2)].text == "30",
	      "wave, this level's 30: its choice and its box shown, the box holding 30");
	Check(parts[Part(first, mirrorRow, 1)].visible && !parts[Part(first, mirrorRow, 2)].visible && parts[Part(first, mirrorRow, 1)].selected == host::kFloodGameOwnRow,
	      "mirror, the game's own: its choice shown, its box hidden");
	Check(parts[Part(first, fogRow, 1)].visible && !parts[Part(first, fogRow, 2)].visible && parts[Part(first, fogRow, 1)].text == "OFF",
	      "fog, OFF: a yes / no field has no box");
	Check(parts[Part(first, 0, 1)].box.y == 40 && parts[Part(first, 1, 1)].box.y == 40 + host::kFloodRowPitch && host::FloodForm_Foot(40) == 40 + host::kFloodRowPitch * (int32_t)host::kFloodRows,
	      "the rows one under the other, from the top given");

	// the game's own, with today's value read from the game, and the yes / no words the game's
	Check(host::Flood_GameOwnWords(FloodSettings::kWave) == "40" && host::Flood_GameOwnWords(FloodSettings::kClear) == "5" && host::Flood_GameOwnWords(FloodSettings::kShake) == "40" &&
	          host::Flood_GameOwnWords(FloodSettings::kMirror) == "100" && host::Flood_GameOwnWords(FloodSettings::kRoughness) == "25" &&
	          host::Flood_GameOwnWords(FloodSettings::kBalls) == "8",
	      "the game's own today, read from the game: wave 40, clear 5, shake 40, mirror 100, roughness 25, balls 8");
	Check(host::Flood_GameOwnWords(FloodSettings::kRainFeeds) == "YES" && host::Flood_GameOwnWords(FloodSettings::kFog) == "OFF" &&
	          host::Flood_GameOwnWords(FloodSettings::kWallFoot) == "KEEP" && host::Flood_GameOwnWords(FloodSettings::kWallPattern) == "WORLD" &&
	          host::Flood_GameOwnWords(FloodSettings::kRainLook) == "AS IT FALLS",
	      "and the switches: rain feeds YES, fog OFF, wall foot KEEP, wall pattern WORLD, the rain as it falls");
	Check(host::Flood_ValueWords(FloodSettings::kRainFeeds, FloodSettings::kNo) == "NO" && host::Flood_ValueWords(FloodSettings::kFog, FloodSettings::kYes) == "ON" &&
	          host::Flood_ValueWords(FloodSettings::kWallFoot, FloodSettings::kNo) == "END" && host::Flood_ValueWords(FloodSettings::kWallPattern, FloodSettings::kNo) == "OLD" &&
	          host::Flood_ValueWords(FloodSettings::kWave, FloodSettings::kYes) == "1",
	      "the yes / no words from the game's table: NO, ON, END, OLD; a field with none gives the number");
	Check(parts[Part(first, mirrorRow, 1)].items.size() == 2 && parts[Part(first, mirrorRow, 1)].items[0] == "THE GAME'S OWN (100)" &&
	          parts[Part(first, mirrorRow, 2)].text == "100",
	      "mirror's list: THE GAME'S OWN (100), THIS LEVEL'S; its box opens on today's 100");

	// "this level's" picked: the box shows; a number typed outside the field's values is refused, the row named
	std::vector<host::DialogWidget> typed = parts;

	typed[Part(first, mirrorRow, 1)].selected = host::kFloodThisLevelsRow;
	host::FloodForm_Show(typed, first, true, 40);
	Check(typed[Part(first, mirrorRow, 2)].visible, "mirror made this level's: its box shows");

	typed[Part(first, mirrorRow, 2)].text = "101";
	Check(!host::FloodForm_Read(typed, first, water, &read, &wrong) && wrong.find("MIRROR") != std::string::npos && wrong.find("0 TO 100") != std::string::npos,
	      "a mirror of 101: refused, the row and its range named (\"" + wrong + "\")");

	typed[Part(first, mirrorRow, 2)].text = "x";
	Check(!host::FloodForm_Read(typed, first, water, &read, &wrong), "a mirror of x: refused (\"" + wrong + "\")");

	typed[Part(first, mirrorRow, 2)].text = " 60 ";
	Check(host::FloodForm_Read(typed, first, water, &read, &wrong) && read.field[FloodSettings::kMirror] == 60 && read.field[FloodSettings::kWave] == 30,
	      "a mirror of 60, spaces round it: read, and the rest as before");

	// the balls take 0 (none drawn) as well as their range
	size_t const ballsRow = (size_t)FloodSettings::kBalls + 1;

	typed[Part(first, ballsRow, 1)].selected = host::kFloodThisLevelsRow;
	typed[Part(first, ballsRow, 2)].text = "0";
	Check(host::FloodForm_Read(typed, first, water, &read, &wrong) && read.field[FloodSettings::kBalls] == 0, "balls 0: read (none drawn)");
	typed[Part(first, ballsRow, 2)].text = "1";
	Check(!host::FloodForm_Read(typed, first, water, &read, &wrong) && wrong.find("0, OR 2 TO 16") != std::string::npos, "balls 1: refused (\"" + wrong + "\")");

	// a box typed wrong while "this level's" is picked keeps the pick when the form is shown again
	typed[Part(first, ballsRow, 2)].text = "x";
	Check(host::FloodForm_Picked(typed, first, water).field[FloodSettings::kBalls] == 8, "balls x, the level's own before none: shown again as this level's, on today's 8");

	// the material picked, and a yes / no field to its other value
	typed[Part(first, 0, 1)].selected = 0;
	typed[Part(first, fogRow, 1)].selected = 1;
	typed[Part(first, ballsRow, 1)].selected = host::kFloodGameOwnRow;
	Check(host::FloodForm_Read(typed, first, water, &read, &wrong) && read.material == kAvPxCardMaterialSnow && read.field[FloodSettings::kFog] == FloodSettings::kYes &&
	          read.field[FloodSettings::kBalls] == FloodSettings::kGameOwn,
	      "snow picked, fog ON, balls back to the game's own: read so");

	std::vector<host::DialogWidget> few(2);

	Check(!host::FloodForm_Read(few, 0, water, &read, &wrong), "parts missing: refused (\"" + wrong + "\")");
}

// A record put on the switches as the game's load of a level puts it (projload.cpp TakeFlood): "the game's own" is still the game's start, never the level's
static void TheGameStartUnderARecord()
{
	FloodSettings::Settings level;

	level.material = kAvPxCardMaterialWater;
	level.field[FloodSettings::kRainFeeds] = FloodSettings::kNo;
	level.field[FloodSettings::kFog] = FloodSettings::kYes;
	level.field[FloodSettings::kBalls] = 0;
	level.field[FloodSettings::kWallFoot] = FloodSettings::kNo;
	level.field[FloodSettings::kWallPattern] = FloodSettings::kNo;

	int const set = FloodApply::Apply(level);

	// the positive control: the switches did change
	Check(set == 6 && HeightFog_On() && AvPxWaterTaps::NoRain() && !AvPxSnowBallsDrawn() && !AvPxSnowWallFoot_Keep() && !AvPxSnowWallPattern_World(),
	      "a level's record put on: the game's switches hold the level's values (fog on, no rain feeding, no balls, the snow ending at a wall, the old pattern; " + std::to_string(set) + " set)");
	Check(host::Flood_GameOwnWords(FloodSettings::kRainFeeds) == "YES" && host::Flood_GameOwnWords(FloodSettings::kFog) == "OFF" && host::Flood_GameOwnWords(FloodSettings::kBalls) == "8" &&
	          host::Flood_GameOwnWords(FloodSettings::kWallFoot) == "KEEP" && host::Flood_GameOwnWords(FloodSettings::kWallPattern) == "WORLD",
	      "and the form's game's own still says the game's start: rain feeds YES, fog OFF, balls 8, wall foot KEEP, wall pattern WORLD");

	std::vector<host::DialogWidget> parts;
	int32_t right = 0;
	size_t const first = host::FloodForm_Add(&parts, level, 12, Width, &right);
	std::vector<std::string> const fog = parts[Part(first, (size_t)FloodSettings::kFog + 1, 1)].items;

	Check(fog.size() == 3 && fog[0] == "THE GAME'S OWN (OFF)" && fog[1] == "ON" && fog[2] == "OFF" && parts[Part(first, (size_t)FloodSettings::kFog + 1, 1)].text == "ON",
	      "the fog's list on that level: THE GAME'S OWN (OFF), ON, OFF, with ON picked (the level's)");

	FloodApply::PutBack();

	Check(!HeightFog_On() && !AvPxWaterTaps::NoRain() && AvPxSnowBallsDrawn() && AvPxSnowWallFoot_Keep() && AvPxSnowWallPattern_World() && host::Flood_GameOwnWords(FloodSettings::kFog) == "OFF",
	      "the level let go (PutBack): the switches are the game's again, and the words the same");
}

int main()
{
	TheBytes();
	TheForm();
	TheGameStartUnderARecord();

	printf("%d checks, %d failed: %s\n", checks, checksFailed, checksFailed == 0 ? "passed" : "FAILED");
	return checksFailed == 0 ? 0 : 1;
}
