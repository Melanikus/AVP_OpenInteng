// host_avpx_water_taps_test.cpp: the water sources and drains (avpx_water_taps.h) as BYTES, with no level open and no window: levels made here, byte by byte, each
// tap item made by the game's own writer (water_tap_record.h). Written 2026-12-27 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt,
// "AVP_OpenInteng's own code".
//
// WHAT IT TESTS:
// - a level with no AvPx data reads no tap, and a list of none written to it changes no byte;
// - two taps read in the file's order beside another kind's record, and written back unchanged change no byte; AVPXTAPS is born packed, so every level here
//   holds it packed by the game's own PackKind, and one written as a record a tap reads the same and is written back packed;
// - an edit changes only that tap; a delete takes one away and leaves the other kinds in their places; an added tap goes after;
// - EVERY ITEM THE GAME LEAVES OUT IS KEPT, byte for byte, in its place, with words: a bad number, a body too short (every size the reader names), a second id;
//   and an item of a newer layout the game still reads is kept unchanged and not editable, while its id and kind still count (the next id, a tap of its id refused);
// - a write is refused, with the record's own words and nothing made, for a tap that breaks the record's rules, a second id, a 65th source, and two AVPXDATA;
// - the next id: 1 in a level with none, the highest plus one (a kept item's id too), 0 past the largest; WhyNotNew and WhyNotEdit in the record's words;
// - AS THE GAME WILL READ IT: a list that would let a kept second id be taken before the list's own is refused; the same taps in the file's order are written;
// - an empty tap record and one past 65,535 bytes (which the game's packer can't take) are kept in their places while the taps are written packed.
// HOW: the levels are REBINFF2 chunks holding a stand-in header and an AVPXDATA block; every tap's bytes come from WaterTapRecord::Write, so this file holds no
// layout of its own.

#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include <string>
#include <vector>

#include "avpx_data.h"
#include "avpx_data_rules.h"   // the game's own PackKind: AVPXTAPS is born packed, so the levels here hold it as the game writes it
#include "avpx_water_taps.h"

typedef std::vector<char> Bytes;
typedef WaterTapRecord::Tap Tap;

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

// A chunk of that name holding payload, its size right
static Bytes Chunk(char const *name, Bytes const &payload)
{
	Bytes c(name, name + 8);

	AddInt(&c, (int32_t)(12 + payload.size()));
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

// A level: REBINFF2 holding a stand-in header, then these top chunks
static Bytes Level(std::vector<Bytes> const &top)
{
	Bytes header;

	AddInt(&header, 7);
	AddInt(&header, 0);

	std::vector<Bytes> all = { Chunk("REBENVDT", header) };

	all.insert(all.end(), top.begin(), top.end());
	return Chunk("REBINFF2", Join(all));
}

static Tap ASource(int32_t id)
{
	Tap t;

	t.id = id;
	t.kind = WaterTapRecord::kSource;
	t.shape = WaterTapRecord::kCircle;
	t.place[0] = 1000;
	t.place[1] = -2000;
	t.place[2] = 3000;
	t.across = 500;
	t.along = 0;
	t.flow = 100000;
	t.name = "pipe";
	return t;
}

static Tap ADrain(int32_t id)
{
	Tap t = ASource(id);

	t.kind = WaterTapRecord::kDrain;
	t.across = 1000;
	t.name = "";
	return t;
}

// The tap's item body, by the game's own writer
static Bytes Body(Tap const &tap)
{
	Bytes body((size_t)WaterTapRecord::kBodyBytes, 0);
	std::string why;

	WaterTapRecord::Write(tap, (unsigned char *)body.data(), &why);
	return body;
}

static Bytes Item(Bytes const &body)
{
	return Chunk(WaterTapRecord::kRecordName, body);
}

static Bytes Block(std::vector<Bytes> const &records)
{
	return Chunk("AVPXDATA", Join(records));
}

// THE TAPS AS THE GAME WRITES THEM: one packed AVPXTAPS record of these items, by the game's own PackKind, its body padded with zeros to whole 4-byte words
// (AVPXTAPS is born packed: avpx_data_rules.h, and the editor's avpx_data.cpp IsBornPacked)
static Bytes Taps(std::vector<Bytes> const &items)
{
	std::vector<std::vector<char> > bodies;

	for (Bytes const &item : items)
	{
		bodies.push_back(Bytes(item.begin() + 12, item.end()));
	}

	std::vector<char> body;
	std::string why;

	if (!AvPxRules::PackKind(bodies, &body, &why))
	{
		return Bytes();
	}

	body.resize((body.size() + 3) / 4 * 4, 0);
	return Chunk(WaterTapRecord::kRecordName, body);
}

static bool Same(Tap const &a, Tap const &b)
{
	return a.id == b.id && a.kind == b.kind && a.shape == b.shape && a.place[0] == b.place[0] && a.place[1] == b.place[1] && a.place[2] == b.place[2] &&
		a.across == b.across && a.along == b.along && memcmp(a.turn, b.turn, sizeof(a.turn)) == 0 && a.flow == b.flow && a.onAtStart == b.onAtStart && a.name == b.name;
}

static bool Says(std::vector<std::string> const &all, char const *part)
{
	for (std::string const &one : all)
	{
		if (one.find(part) != std::string::npos)
		{
			return true;
		}
	}

	return false;
}

static void TheEmptyLevel()
{
	Bytes const plain = Level({});
	host::WaterTapsRead read;
	Bytes made;
	std::string why;

	Check(host::WaterTaps_FromImage(plain, &read) && read.taps.empty() && read.kept.empty() && read.level.taps.empty(), "a level with no AvPx data reads no tap");
	Check(host::WaterTaps_ToImage(plain, {}, &made, &why) == host::WaterTapsResult::Done && made == plain, "and a list of none written to it changes no byte");
	Check(host::WaterTaps_NextId(read) == 1, "the first id is 1");
}

static void TheTwoTaps()
{
	Bytes const duck = Chunk("AVPXDUCK", Bytes(20, 'd'));
	Bytes const level = Level({ Block({ Taps({ Item(Body(ASource(1))), Item(Body(ADrain(2))) }), duck }) });
	host::WaterTapsRead read;
	Bytes made;
	std::string why;

	Check(host::WaterTaps_FromImage(level, &read) && read.taps.size() == 2 && read.kept.empty() && read.level.taps.size() == 2,
		"two taps read beside another kind's record, none kept");
	Check(read.taps.size() == 2 && Same(read.taps[0], ASource(1)) && Same(read.taps[1], ADrain(2)), "in the file's order, each as the game's writer wrote it");
	Check(host::WaterTaps_ToImage(level, read.taps, &made, &why) == host::WaterTapsResult::Done && made == level, "written back unchanged: no byte changes");
	Check(host::WaterTaps_NextId(read) == 3, "the next id is the highest plus one");

	// one record an item, as a writer that does not pack makes it: read the same, and written back packed, as the game writes it
	Bytes const unpacked = Level({ Block({ Item(Body(ASource(1))), duck, Item(Body(ADrain(2))) }) });
	host::WaterTapsRead fromUnpacked;

	Check(host::WaterTaps_FromImage(unpacked, &fromUnpacked) && fromUnpacked.taps.size() == 2 && Same(fromUnpacked.taps[0], ASource(1)) && Same(fromUnpacked.taps[1], ADrain(2)),
		"a level holding one record a tap reads the same two taps");
	Check(host::WaterTaps_ToImage(unpacked, fromUnpacked.taps, &made, &why) == host::WaterTapsResult::Done && made == level,
		"and is written back packed, at the place of the first, as the game writes it");

	// an edit: the source's flow and place
	std::vector<Tap> edited = read.taps;

	edited[0].flow = 2500;
	edited[0].place[1] = -2500;

	Bytes const wantEdited = Level({ Block({ Taps({ Item(Body(edited[0])), Item(Body(ADrain(2))) }), duck }) });

	Check(host::WaterTaps_ToImage(level, edited, &made, &why) == host::WaterTapsResult::Done && made == wantEdited,
		"an edit changes that tap alone, in its place; the other kind and the drain stay as they were");

	// a delete: the source taken away
	Bytes const wantDeleted = Level({ Block({ Taps({ Item(Body(ADrain(2))) }), duck }) });

	Check(host::WaterTaps_ToImage(level, { read.taps[1] }, &made, &why) == host::WaterTapsResult::Done && made == wantDeleted,
		"a delete takes one away: the drain alone in the packed record, the other kind stays");

	// an add: a third tap after the others
	std::vector<Tap> added = read.taps;

	added.push_back(ASource(host::WaterTaps_NextId(read)));

	Bytes const wantAdded = Level({ Block({ Taps({ Item(Body(ASource(1))), Item(Body(ADrain(2))), Item(Body(ASource(3))) }), duck }) });

	Check(host::WaterTaps_ToImage(level, added, &made, &why) == host::WaterTapsResult::Done && made == wantAdded, "an added tap goes after the others, in the packed record");

	// the level's own rules for an edit and an add
	Tap again = ASource(2);

	Check(host::WaterTaps_WhyNotNew(read, again).find("id 2") != std::string::npos, "a new tap with a taken id is refused in the record's words");

	Tap moved = read.taps[0];

	moved.place[0] = 9000;
	Check(host::WaterTaps_WhyNotEdit(read, moved).empty(), "an edit keeps its own id");

	Tap tooSmall = read.taps[0];

	tooSmall.across = 20;
	Check(host::WaterTaps_WhyNotEdit(read, tooSmall).find("radius") != std::string::npos, "an edit to a radius of 20 is refused in the record's words");

	Bytes untouched(3, 'u');

	made = untouched;
	Check(host::WaterTaps_ToImage(level, { tooSmall, read.taps[1] }, &made, &why) == host::WaterTapsResult::Refused && made == untouched &&
		why.find("radius") != std::string::npos, "and written, it is refused with those words; nothing is made");

	made = untouched;
	Check(host::WaterTaps_ToImage(level, { read.taps[0], ADrain(1) }, &made, &why) == host::WaterTapsResult::Refused && made == untouched &&
		why.find("id 1") != std::string::npos, "a list with two taps of one id is refused; nothing is made");
}

static void TheItemsKept()
{
	Tap bad = ASource(5);
	Bytes badBody = Body(bad);

	WaterTapRecord::PutNumber((unsigned char *)badBody.data(), WaterTapRecord::kFlowAt, -5);

	Bytes const shortBody(badBody.begin(), badBody.begin() + 40);
	Bytes const second = Body(ADrain(1));   // a second id 1
	Bytes const level = Level({ Block({ Taps({ Item(Body(ASource(1))), Item(badBody), Item(shortBody), Item(second), Item(Body(ADrain(2))) }) }) });
	host::WaterTapsRead read;
	Bytes made;
	std::string why;

	Check(host::WaterTaps_FromImage(level, &read) && read.taps.size() == 2 && read.kept.size() == 3, "five items: two taps read, three kept");
	Check(Says(read.kept, "item 2: its flow -5") && Says(read.kept, "item 3: it is 40 bytes, shorter than layout 1's 92") && Says(read.kept, "item 4: its id 1 is another tap's"),
		"each kept one named with the game's own words");
	Check(read.taps.size() == 2 && read.taps[0].id == 1 && read.taps[1].id == 2, "the taps read are the first and the last");
	Check(host::WaterTaps_ToImage(level, read.taps, &made, &why) == host::WaterTapsResult::Done && made == level,
		"written back unchanged, the kept items stay byte for byte, in their places");

	std::vector<Tap> edited = read.taps;

	edited[1].flow = 7;

	Bytes const want = Level({ Block({ Taps({ Item(Body(ASource(1))), Item(badBody), Item(shortBody), Item(second), Item(Body(edited[1])) }) }) });

	Check(host::WaterTaps_ToImage(level, edited, &made, &why) == host::WaterTapsResult::Done && made == want, "an edit leaves every kept item where it was");

	// every size from 4 to 91 bytes: kept, with the reader's words
	bool allKept = true;

	for (size_t bytes = 4; bytes < (size_t)WaterTapRecord::kBodyBytes; bytes += 4)
	{
		Bytes const cut(badBody.begin(), badBody.begin() + bytes);
		host::WaterTapsRead one;

		allKept = allKept && host::WaterTaps_FromImage(Level({ Block({ Taps({ Item(cut) }) }) }), &one) && one.taps.empty() && one.kept.size() == 1 &&
			Says(one.kept, "shorter than layout 1's 92");
	}

	Check(allKept, "an item of every size from 4 to 88 bytes (a record is whole words) is kept, as shorter than layout 1's 92");
}

static void TheNewerLayout()
{
	// layout 2: the same fields and four bytes more at the end, which this game reads and ignores
	Bytes newer = Body(ADrain(9));

	WaterTapRecord::PutNumber((unsigned char *)newer.data(), 0, 2);
	newer.resize(newer.size() + 4, 0);

	Bytes const level = Level({ Block({ Taps({ Item(Body(ASource(1))), Item(newer) }) }) });
	host::WaterTapsRead read;
	Bytes made;
	std::string why;

	Check(host::WaterTaps_FromImage(level, &read) && read.taps.size() == 1 && read.level.taps.size() == 2 && Says(read.kept, "item 2: layout 2 is newer"),
		"an item of layout 2 the game reads is kept, not editable, but is a tap of the level");
	Check(host::WaterTaps_NextId(read) == 10, "its id counts for the next id");
	Check(host::WaterTaps_WhyNotNew(read, ASource(9)).find("id 9") != std::string::npos, "a new tap with its id is refused");
	Check(host::WaterTaps_ToImage(level, read.taps, &made, &why) == host::WaterTapsResult::Done && made == level, "written back unchanged: byte for byte, layout 2 kept");

	Bytes untouched(3, 'u');

	made = untouched;
	Check(host::WaterTaps_ToImage(level, { read.taps[0], ADrain(9) }, &made, &why) == host::WaterTapsResult::Refused && made == untouched,
		"a list that would give a tap its id is refused, nothing made");
}

static void TheCaps()
{
	std::vector<Bytes> items;

	for (int32_t i = 1; i <= WaterTapRecord::kMostSources; i++)
	{
		items.push_back(Item(Body(ASource(i))));
	}

	Bytes const level = Level({ Block({ Taps(items) }) });
	host::WaterTapsRead read;
	Bytes made, untouched(3, 'u');
	std::string why;

	Check(host::WaterTaps_FromImage(level, &read) && read.taps.size() == (size_t)WaterTapRecord::kMostSources, "64 sources read");
	Check(host::WaterTaps_WhyNotNew(read, ASource(host::WaterTaps_NextId(read))).find("64 water sources") != std::string::npos,
		"a 65th source is refused in the record's words");
	Check(host::WaterTaps_WhyNotNew(read, ADrain(host::WaterTaps_NextId(read))).empty(), "a drain may still join");

	std::vector<Tap> more = read.taps;

	more.push_back(ASource(host::WaterTaps_NextId(read)));
	made = untouched;
	Check(host::WaterTaps_ToImage(level, more, &made, &why) == host::WaterTapsResult::Refused && made == untouched, "and a list of 65 sources is refused, nothing made");
}

// AS THE GAME WILL READ IT (the review of 2026-12-27): a kept item the game refused (here a second id 2) can be taken once the list around it changes. Given
// a list that would put it before the list's own tap of that id, the write is refused: the game would take the kept one and leave the list's out
static void TheKeptComeBack()
{
	Bytes const level = Level({ Block({ Taps({ Item(Body(ASource(2))), Item(Body(ADrain(2))) }) }) });
	host::WaterTapsRead read;
	Bytes made, untouched(3, 'u');
	std::string why;

	Check(host::WaterTaps_FromImage(level, &read) && read.taps.size() == 1 && read.kept.size() == 1 && Says(read.kept, "its id 2 is another tap's"),
		"a second id 2 is kept, the first read");

	made = untouched;
	Check(host::WaterTaps_ToImage(level, { ADrain(9), read.taps[0] }, &made, &why) == host::WaterTapsResult::Refused && made == untouched &&
		why.find("would leave out water tap 2") != std::string::npos, "a list that would put the kept second id 2 first is refused: the game would leave out the list's tap 2");
	Check(host::WaterTaps_ToImage(level, { read.taps[0], ADrain(9) }, &made, &why) == host::WaterTapsResult::Done, "the same taps in the file's order are written");

	// a new tap never takes a kept item's id: 64 sources, then a 65th kept at the cap with id 70
	std::vector<Bytes> items;

	for (int32_t i = 1; i <= WaterTapRecord::kMostSources; i++)
	{
		items.push_back(Item(Body(ASource(i))));
	}

	items.push_back(Item(Body(ASource(70))));

	host::WaterTapsRead full;

	Check(host::WaterTaps_FromImage(Level({ Block({ Taps(items) }) }), &full) && full.kept.size() == 1 && host::WaterTaps_NextId(full) == 71,
		"a 65th source kept at the cap with id 70: the next id is 71, not 65");
}

// A RECORD THE GAME'S PACKER CAN'T TAKE (the review of 2026-12-27): an empty AVPXTAPS record and one past 65,535 bytes are kept as records of their own, in
// their places, and the taps are written packed around them: one such record never stops a write of the level's AvPx data
static void TheUnpackableKept()
{
	Bytes const empty = Item(Bytes());
	Bytes const huge = Item(Bytes((size_t)65540, 0));
	Bytes const duck = Chunk("AVPXDUCK", Bytes(20, 'd'));
	Bytes const level = Level({ Block({ empty, Taps({ Item(Body(ASource(1))) }), duck, huge }) });
	host::WaterTapsRead read;
	Bytes made;
	std::string why;

	Check(host::WaterTaps_FromImage(level, &read) && read.taps.size() == 1 && read.kept.size() == 2, "an empty tap record and one of 65,540 bytes are kept, the tap read");

	Bytes const want = Level({ Block({ empty, Taps({ Item(Body(ASource(1))), Item(Body(ADrain(2))) }), duck, huge }) });

	Check(host::WaterTaps_ToImage(level, { read.taps[0], ADrain(2) }, &made, &why) == host::WaterTapsResult::Done && made == want,
		"a drain added: written, the taps packed at the first one's place, both kept records in theirs");
}

static void TheBlockRefused()
{
	Bytes const two = Level({ Block({ Taps({ Item(Body(ASource(1))) }) }), Block({ Taps({ Item(Body(ADrain(2))) }) }) });
	host::WaterTapsRead read;
	Bytes made, untouched(3, 'u');
	std::string why;

	made = untouched;
	Check(host::WaterTaps_FromImage(two, &read) && read.containers == 2 &&
		host::WaterTaps_ToImage(two, read.taps, &made, &why) == host::WaterTapsResult::TwoContainers && made == untouched, "two AVPXDATA: the write is refused");

	Bytes high;

	high.push_back(0);
	made = untouched;
	Check(!host::WaterTaps_FromImage(high, &read) && host::WaterTaps_ToImage(high, {}, &made, &why) == host::WaterTapsResult::CantRead && made == untouched,
		"bytes that are no level: nothing read, the write refused");

	host::WaterTapsRead top;

	top.level.taps.push_back(ASource(INT32_MAX));
	Check(host::WaterTaps_NextId(top) == 0, "past the largest id there is no next one: 0");
}

int main()
{
	TheEmptyLevel();
	TheTwoTaps();
	TheItemsKept();
	TheNewerLayout();
	TheCaps();
	TheKeptComeBack();
	TheUnpackableKept();
	TheBlockRefused();

	printf("%d checks, %d failed: %s\n", checks, checksFailed, checksFailed == 0 ? "passed" : "FAILED");
	return checksFailed == 0 ? 0 : 1;
}
