// host_avpx_sun_test.cpp: THE LEVEL'S OWN SUN (avpx_sun.h) as BYTES and as the Environment Settings window's sun tabs, with no level open and no
// window: levels made here, byte by byte, and the window's parts made as the window makes them. It holds:
//   THE BYTES: a level with no AvPx data reads NO SUN and NO SUN written to it changes no byte; a sun written is one AVPXSUNS record, the game's own
//   writer's bytes, and reads back the same; written again it changes no byte, and NO SUN takes it away; the records of other kinds stay, byte for
//   byte, in their places; of two sun records the first is taken and a write leaves one; a record the game's reader leaves out whole (too short,
//   layout 0, a newer breaking number), alone or after one that reads, makes the editor refuse to change the sun; a bad choice in a record is read
//   as its default and counted; a damaged block and two AVPXDATA are refused, with nothing written.
//   THE TABS: the parts hold every choice and give the same choices back; a row is shown on its own page only, and only when it applies to the
//   picks (the hole's own rows for a black hole, the pulsar's for a pulsar, the hour for a day that runs); a box typed wrong in a row the picks
//   use is refused, its tab named, and one in a row they don't use keeps its value; a pick the game doesn't draw yet (the TILTED orbit) is put
//   back; a preset picked sets every control from the game's own preset, and the window reads back exactly that; the hours read and written.
// Written 2026-12-06 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
#include <stdio.h>
#include <string.h>

#include <string>
#include <vector>

#include "avpx_data.h"
#include "avpx_sun.h"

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

// A record of a kind the sun doesn't know, standing in for the water's and the rain's
static Bytes Duck(char fill)
{
	return Chunk("AVPXDUCK", Bytes(8, fill));
}

// The body the game's own writer makes for these choices, and the record holding it
static Bytes SunBody(SunSettings::Settings const &settings)
{
	Bytes body((size_t)SunSettings::kBodyBytes, 0);

	SunSettings::Write(settings, reinterpret_cast<unsigned char *>(body.data()));
	return body;
}

static Bytes SunRecord(SunSettings::Settings const &settings)
{
	return Chunk("AVPXSUNS", SunBody(settings));
}

// A row's number in the table, by its key (-1 for none: every check that uses it then fails)
static int RowNumber(char const *key)
{
	for (int which = 0; which < SunSettings::kRows; which++)
	{
		if (strcmp(SunSettings::RowOf(which).key, key) == 0)
		{
			return which;
		}
	}

	return -1;
}

// The parts of one row, as avpx_sun.h lays them out from `first`
static size_t Part(size_t first, int row, size_t which)
{
	return first + host::kSunPresetParts + host::kSunPartsARow * (size_t)row + which;
}

static SunSettings::Settings BlackHole()
{
	SunSettings::Settings settings = SunSettings::Defaults();

	settings.star = SunSettings::kBlackHole;
	settings.path = SunSettings::kDayRuns;
	settings.daySeconds = 120;
	settings.startMinutes = 5 * 60 + 30;
	settings.latitude = -20;
	return settings;
}

static SunSettings::Settings Pulsar()
{
	SunSettings::Settings settings = SunSettings::Defaults();

	settings.star = SunSettings::kPulsar;
	settings.pulsarTurns = 30;
	settings.path = SunSettings::kStandsWherePut;
	settings.direction = 90;
	settings.height = 40;
	return settings;
}

static void TheBytes()
{
	Bytes const plain = Level({ Header(), Object() });
	SunSettings::Settings const hole = BlackHole();
	SunSettings::Settings const pulsar = Pulsar();
	host::SunRead read;
	Bytes made, again;
	std::string why;

	Check(host::Sun_FromImage(plain, &read) && !read.has && read.records == 0 && read.containers == 0 && read.settings.star == SunSettings::kNoSun &&
	          host::Sun_Same(read.settings, host::Sun_NoneOfItsOwn()),
	      "a level with no AvPx data has no sun of its own: NO SUN, every other choice its default");
	Check(host::Sun_ToImage(plain, host::Sun_NoneOfItsOwn(), &made, &why) == host::SunResult::Done && made == plain, "NO SUN written to it changes no byte");

	// a black hole: one record, the game's writer's bytes, in AVPXDATA at the level's end
	Bytes const withHole = Level({ Header(), Object(), Chunk("AVPXDATA", SunRecord(hole)) });

	Check(host::Sun_ToImage(plain, hole, &made, &why) == host::SunResult::Done && made == withHole,
	      "a black hole written to it: AVPXDATA made at the end, holding one AVPXSUNS of the game's own writer's bytes");
	Check(host::Sun_FromImage(made, &read) && read.has && read.records == 1 && read.fellBack == 0 && read.leftOut.empty() && host::Sun_Same(read.settings, hole),
	      "read back: the same choices, none fallen back");
	Check(host::Sun_ToImage(made, hole, &again, &why) == host::SunResult::Done && again == made, "the same choices written again change no byte");
	Check(host::Sun_ToImage(made, host::Sun_NoneOfItsOwn(), &again, &why) == host::SunResult::Done && again == plain,
	      "NO SUN takes the record away, and the AVPXDATA left empty with it: the level is the one it was, byte for byte");

	// the records of other kinds stay, byte for byte, in their places
	Bytes const among = Level({ Header(), Object(), Chunk("AVPXDATA", Join({ Duck('a'), SunRecord(hole), Duck('b') })) });

	Check(host::Sun_ToImage(among, pulsar, &made, &why) == host::SunResult::Done &&
	          made == Level({ Header(), Object(), Chunk("AVPXDATA", Join({ Duck('a'), SunRecord(pulsar), Duck('b') })) }),
	      "a new sun takes the old one's place; the records of other kinds stay as they were, in their places");
	Check(host::Sun_ToImage(among, host::Sun_NoneOfItsOwn(), &made, &why) == host::SunResult::Done &&
	          made == Level({ Header(), Object(), Chunk("AVPXDATA", Join({ Duck('a'), Duck('b') })) }),
	      "NO SUN takes only the sun's record away");

	// two that read: the game takes the first; a write leaves one, in the first's place
	Bytes const two = Level({ Header(), Object(), Chunk("AVPXDATA", Join({ SunRecord(hole), Duck('a'), SunRecord(pulsar) })) });

	Check(host::Sun_FromImage(two, &read) && read.has && read.records == 2 && read.leftOut.size() == 1 && host::Sun_Same(read.settings, hole),
	      "two sun records: the first is the one the game takes; the second is left out, in words (\"" + (read.leftOut.empty() ? std::string() : read.leftOut[0]) +
	          "\")");
	Check(host::Sun_ToImage(two, pulsar, &made, &why) == host::SunResult::Done &&
	          made == Level({ Header(), Object(), Chunk("AVPXDATA", Join({ SunRecord(pulsar), Duck('a') })) }),
	      "a write leaves one: the new one in the first's place, the second dropped (a game would take it if the first went)");

	// a record the game's reader leaves out whole: the editor can't tell what it held, so it refuses to change the sun
	Bytes zeroLayout = SunBody(hole);
	Bytes newerBreaking = SunBody(hole);

	PutInt(&zeroLayout, 0, 0);
	PutInt(&newerBreaking, 0, (int32_t)((uint32_t)(SunSettings::kNewestBreaking + 1) << 16 | (uint32_t)SunSettings::kLayout));

	struct Whole
	{
		char const *what;
		Bytes record;
	} const wholes[] = { { "a sun record too short to hold its version", Chunk("AVPXSUNS", Bytes()) },
		                 { "a sun record of layout 0", Chunk("AVPXSUNS", zeroLayout) },
		                 { "a sun record with a breaking number newer than this game's", Chunk("AVPXSUNS", newerBreaking) } };

	for (Whole const &whole : wholes)
	{
		Bytes const alone = Level({ Header(), Object(), Chunk("AVPXDATA", Join({ whole.record, Duck('a') })) });
		Bytes const after = Level({ Header(), Object(), Chunk("AVPXDATA", Join({ SunRecord(hole), whole.record })) });
		Bytes untouched(3, 'u');

		Check(host::Sun_FromImage(alone, &read) && !read.has && read.refusedWhole && read.records == 1 && read.settings.star == SunSettings::kNoSun,
		      std::string(whole.what) + ": left out whole, so the level has no sun of its own (\"" + (read.leftOut.empty() ? std::string() : read.leftOut[0]) + "\")");
		Check(host::Sun_ToImage(alone, pulsar, &untouched, &why) == host::SunResult::RefusedWhole && untouched == Bytes(3, 'u'),
		      std::string(whole.what) + ": the editor refuses to change the sun, and writes nothing (\"" + why + "\")");
		Check(host::Sun_FromImage(after, &read) && read.has && read.refusedWhole && host::Sun_Same(read.settings, hole) &&
		          host::Sun_ToImage(after, pulsar, &untouched, &why) == host::SunResult::RefusedWhole && untouched == Bytes(3, 'u'),
		      std::string(whole.what) + ", after one that reads: the first is shown, and the editor still refuses");
	}

	// a bad choice: read as its default, and counted
	int const strength = RowNumber("strength");
	Bytes bad = SunBody(hole);

	PutInt(&bad, (size_t)SunSettings::RowOf(strength < 0 ? 0 : strength).at, 999999);

	Check(strength >= 0 && host::Sun_FromImage(Level({ Header(), Chunk("AVPXDATA", Chunk("AVPXSUNS", bad)) }), &read) && read.has && read.fellBack == 1 &&
	          read.firstBad == "strength" && read.settings.strength == SunSettings::RowOf(strength).byDefault && read.settings.star == SunSettings::kBlackHole,
	      "a strength of 999999: read as its default and counted; the rest read");

	// a damaged block, and two AVPXDATA: refused, nothing written
	Bytes const damaged = Level({ Header(), Chunk("AVPXDATA", Join({ SunRecord(hole), Chunk("AVPXSUNS", Bytes(8, 0), 999) })) });
	Bytes const twoBlocks = Level({ Header(), Chunk("AVPXDATA", SunRecord(hole)), Object(), Chunk("AVPXDATA", Duck('a')) });
	Bytes untouched(3, 'u');

	Check(host::Sun_ToImage(damaged, pulsar, &untouched, &why) == host::SunResult::CantRead && untouched == Bytes(3, 'u'),
	      "a block whose record runs past its end: refused, nothing written (\"" + why + "\")");
	Check(host::Sun_ToImage(twoBlocks, pulsar, &untouched, &why) == host::SunResult::TwoContainers && untouched == Bytes(3, 'u'),
	      "two AVPXDATA: refused, nothing written");
	Check(host::Sun_ToImage(Bytes(40, 'x'), pulsar, &untouched, &why) == host::SunResult::CantRead && untouched == Bytes(3, 'u'),
	      "bytes that are no level: refused, nothing written");
}

// Every letter 7 pixels wide, as near the window's small font as a test needs
static int32_t Width(std::string const &words)
{
	return (int32_t)(7 * words.size());
}

// Which page shows a row now: the page whose Show leaves its control visible, or -1 for none; and how many pages show it
static int ShownOn(std::vector<host::DialogWidget> &parts, size_t first, int row, int *pages)
{
	int on = -1;

	*pages = 0;

	for (int page = 0; page < host::kSunPages; page++)
	{
		host::SunForm_Show(parts, first, page, 40);

		if (parts[Part(first, row, 1)].visible)
		{
			on = page;
			(*pages)++;
		}
	}

	return on;
}

static void TheTabs()
{
	std::vector<host::DialogWidget> parts(5);   // the window's own parts before the sun's
	SunSettings::Settings const hole = BlackHole();
	int32_t right = 0;
	size_t const first = host::SunForm_Add(&parts, hole, 12, Width, &right);
	bool allHidden = true;

	for (size_t at = first; at < parts.size(); at++)
	{
		allHidden = allHidden && !parts[at].visible;
	}

	Check(first == 5 && parts.size() == 5 + host::kSunParts && allHidden && right > 12, "the sun's parts follow the window's own, all of them hidden until a tab shows them");
	Check(host::Sun_Same(host::SunForm_Picked(parts, first, SunSettings::Defaults()), hole), "the parts hold every choice they were made with");

	SunSettings::Settings read;
	std::string wrong;

	Check(host::SunForm_Read(parts, first, SunSettings::Defaults(), &read, &wrong) && host::Sun_Same(read, hole), "and read back the same choices");

	// every row: on its own page only (the table's), and only when it applies to the picks
	bool ownPage = true, onlyWhenApplies = true;
	std::string firstWrong;

	for (int which = 0; which < SunSettings::kRows; which++)
	{
		int pages = 0;
		int const on = ShownOn(parts, first, which, &pages);
		bool const applies = SunSettings::Applies(SunSettings::RowOf(which), hole);

		ownPage = ownPage && pages <= 1 && (on < 0 || on == SunSettings::RowOf(which).page);

		if ((on >= 0) != applies)
		{
			onlyWhenApplies = false;
			firstWrong = firstWrong.empty() ? SunSettings::RowOf(which).key : firstWrong;
		}
	}

	Check(ownPage, "a black hole: every row shown is on its own page, the table's, and on no other");
	Check(onlyWhenApplies, "a black hole: a row is shown when it applies to it, and hidden when not" + (firstWrong.empty() ? std::string() : " (first wrong: " + firstWrong + ")"));

	int pages = 0;

	Check(ShownOn(parts, first, RowNumber("hole_tilt"), &pages) == host::kSunStarPage, "a black hole: its tilt is on the STAR page");
	Check(ShownOn(parts, first, RowNumber("red"), &pages) == -1, "a black hole: the star's own colour is hidden (a hole is drawn in the human sun's colour)");
	Check(ShownOn(parts, first, RowNumber("pulsar_turns"), &pages) == -1, "a black hole: the pulsar's turns are hidden");
	Check(ShownOn(parts, first, RowNumber("start"), &pages) == host::kSunDayPage, "a day that runs: its starting hour is on the DAY page");
	Check(ShownOn(parts, first, RowNumber("direction"), &pages) == -1, "a day that runs: where the sun stands is hidden");
	Check(ShownOn(parts, first, RowNumber("air"), &pages) == host::kSunAirPage, "the air is on the AIR page");

	// a pick changed: the rows follow it (the window's onChange shows the page again)
	std::vector<host::DialogWidget> pulsarParts;
	size_t const p = host::SunForm_Add(&pulsarParts, Pulsar(), 12, Width, &right);

	Check(ShownOn(pulsarParts, p, RowNumber("pulsar_turns"), &pages) == host::kSunStarPage && ShownOn(pulsarParts, p, RowNumber("hole_tilt"), &pages) == -1,
	      "a pulsar: its turns are shown, the hole's tilt hidden");
	Check(ShownOn(pulsarParts, p, RowNumber("direction"), &pages) == host::kSunDayPage && ShownOn(pulsarParts, p, RowNumber("start"), &pages) == -1,
	      "a sun that stands where put: where it stands is shown, the starting hour hidden");

	// the rows shown on a page are one under another, from its top
	host::SunForm_Show(parts, first, host::kSunStarPage, 40);

	bool const presetTop = parts[first].visible && parts[first].box.y == 40 && parts[first + 1].visible && parts[first + 1].box.y == 40;
	bool const starNext = parts[Part(first, RowNumber("star"), 1)].visible && parts[Part(first, RowNumber("star"), 1)].box.y == 40 + host::kSunRowPitch;

	Check(presetTop && starNext, "the STAR page: the preset at its top, the star under it");

	host::SunForm_Show(parts, first, -1, 40);

	bool noneShown = true;

	for (size_t at = first; at < parts.size(); at++)
	{
		noneShown = noneShown && !parts[at].visible;
	}

	Check(noneShown, "the window's own tab: every sun part hidden");

	// a box typed wrong: in a row the picks use, refused with its tab named; in one they don't, its value kept
	std::vector<host::DialogWidget> typed = parts;

	typed[Part(first, RowNumber("start"), 1)].text = "25:00";
	Check(!host::SunForm_Read(typed, first, hole, &read, &wrong) && wrong.find("DAY: ") == 0, "an hour of 25:00 for a day that runs: refused (\"" + wrong + "\")");

	typed = parts;
	typed[Part(first, RowNumber("strength"), 1)].text = "0";
	Check(!host::SunForm_Read(typed, first, hole, &read, &wrong) && wrong.find("STAR: ") == 0, "a strength of 0, below its range: refused (\"" + wrong + "\")");

	typed = parts;
	typed[Part(first, RowNumber("latitude"), 1)].text = "1e3";
	Check(!host::SunForm_Read(typed, first, hole, &read, &wrong), "a latitude of 1e3: refused (\"" + wrong + "\")");

	typed = parts;
	typed[Part(first, RowNumber("pulsar_turns"), 1)].text = "lots";
	read = SunSettings::Defaults();
	Check(host::SunForm_Read(typed, first, hole, &read, &wrong) && read.pulsarTurns == hole.pulsarTurns,
	      "the pulsar's turns typed wrong for a black hole: hidden, so not the user's to put right; its value kept");

	typed = parts;
	typed[Part(first, RowNumber("latitude"), 1)].text = " -45 ";
	Check(host::SunForm_Read(typed, first, hole, &read, &wrong) && read.latitude == -45, "a latitude of -45 with spaces round it: read");

	// a pick the game doesn't draw yet: put back to its default, and said
	int const orbit = RowNumber("orbit");

	typed = parts;
	typed[Part(first, orbit, 1)].selected = SunSettings::kTilted;
	Check(!host::SunForm_Read(typed, first, hole, &read, &wrong), "the TILTED orbit left picked: refused (\"" + wrong + "\")");
	Check(host::SunForm_HoldToDrawn(typed, first, &wrong) && typed[Part(first, orbit, 1)].selected == SunSettings::kUpright - SunSettings::RowOf(orbit).lowest,
	      "the TILTED orbit picked: put back to UPRIGHT (\"" + wrong + "\")");

	// the presets: the list is the game's, after "(PICK ONE)"; none picked changes nothing; each picked sets every control from the game's own preset
	host::DialogWidget const &list = parts[first + 1];
	bool listed = list.items.size() == (size_t)SunSettings::kPresets + 1 && list.selected == 0;

	for (int which = 0; listed && which < SunSettings::kPresets; which++)
	{
		listed = list.items[(size_t)which + 1] == SunSettings::PresetWords(which);
	}

	Check(listed, "the preset list: (PICK ONE), then the game's " + std::to_string(SunSettings::kPresets) + " presets by their names, in its order");

	typed = parts;
	Check(!host::SunForm_UsePreset(typed, first) && host::Sun_Same(host::SunForm_Picked(typed, first, SunSettings::Defaults()), hole),
	      "no preset picked: every choice stays");

	bool everyPreset = true;
	std::string firstPresetWrong;

	for (int which = 0; which < SunSettings::kPresets; which++)
	{
		SunSettings::Settings preset;

		typed = parts;
		typed[first + 1].selected = which + 1;

		bool const made = SunSettings::PresetSettings(which, &preset) == 0;
		bool const used = host::SunForm_UsePreset(typed, first);
		bool const same = host::SunForm_Read(typed, first, hole, &read, &wrong) && host::Sun_Same(read, preset);

		if (!made || !used || !same)
		{
			everyPreset = false;
			firstPresetWrong = firstPresetWrong.empty() ? SunSettings::PresetWords(which) : firstPresetWrong;
		}
	}

	Check(everyPreset, "each of the " + std::to_string(SunSettings::kPresets) + " presets picked: the window reads back exactly the game's preset" +
	                       (firstPresetWrong.empty() ? std::string() : " (first wrong: " + firstPresetWrong + ")"));

	// the hours
	int minutes = -1;

	Check(host::SunForm_Hour(0) == "00:00" && host::SunForm_Hour(330) == "05:30" && host::SunForm_Hour(1439) == "23:59", "hours written: 00:00, 05:30, 23:59");
	Check(host::SunForm_ReadHour("5:30", &minutes) && minutes == 330 && host::SunForm_ReadHour(" 23:59 ", &minutes) && minutes == 1439,
	      "hours read: 5:30, 23:59 with spaces round it");

	char const *const notHours[] = { "", "24:00", "12:60", "1230", "12:3", "-1:00", "1:2:3", "aa:bb", "123:00" };
	bool noneRead = true;

	for (char const *words : notHours)
	{
		noneRead = noneRead && !host::SunForm_ReadHour(words, &minutes);
	}

	Check(noneRead, "no hour read from \"\", 24:00, 12:60, 1230, 12:3, -1:00, 1:2:3, aa:bb, 123:00");
	Check(std::string(host::SunForm_PageWords(host::kSunStarPage)) == "STAR" && std::string(host::SunForm_PageWords(host::kSunAirPage)) == "AIR" &&
	          std::string(host::SunForm_PageWords(host::kSunDayPage)) == "DAY",
	      "the tabs' words: STAR, AIR, DAY");
}

int main()
{
	TheBytes();
	TheTabs();

	printf("%d checks, %d failed: %s\n", checks, checksFailed, checksFailed == 0 ? "passed" : "FAILED");
	return checksFailed == 0 ? 0 : 1;
}
