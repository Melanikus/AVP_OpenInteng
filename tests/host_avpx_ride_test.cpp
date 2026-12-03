// host_avpx_ride_test.cpp: A TRACK OBJECT THAT CARRIES ITS RIDERS (avpx_riders.h), as BYTES, with no level open and no window: levels made here, byte by byte.
// The owner's goal (2026-12-02, through Bishop): a dropship or APC arriving with AvPx players aboard, carried by a track object a mapper flags in Open Inteng.
// It holds:
//   THE RECORD: Frost's AVPXRIDE version 1 written exactly as his golden writer (ghost-append.js "ride") writes it, read back, and written back with no byte
//   changed; a level with none reads none.
//   KEPT AS THEY ARE: every AVPXRIDE record the editor can't read (another version, the wrong size, no NUL in the name's field, a letter after the NUL, a
//   letter that can't be printed, an empty name, a number below 0 or past 65535) is kept byte for byte, in its place, with words, as a record of another kind is.
//   THE REFUSALS: a name or number no record can hold, a damaged block, two AVPXDATA; and a stale record before the live one for a number written back as
//   they were (the game takes the live one).
//   THE OBJECTS' OWN EDITS: a tick and an untick touch only their own number's records, a 33rd tick refused (32 accepted); a rename rewrites its own record's name in its place (and drops it when the
//   new name can't be held); a delete takes its own record out and touches no other, AN OBJECT DELETED BEFORE A FLAGGED ONE INCLUDED (Bishop's ask: the game's
//   library never renumbers objects, so the flag stays on the right one); a copy carries too (a tick on it), replacing a stale record of its number, but not past 32.
// Written 2026-12-02 by Melanikus (Vasquez), with host_avpx_data_test.cpp as its pattern, for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt,
// "AVP_OpenInteng's own code".
#include <stdio.h>
#include <string.h>

#include <string>
#include <vector>

#include "avpx_data.h"
#include "avpx_riders.h"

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
	Bytes p(16, 'o');

	return Chunk("RBOBJECT", p);
}

// An AVPXRIDE record as Frost's golden writer makes it (ghost-append.js ride): version, the object's number, its name in 64 zeroed bytes. The name's field is
// taken whole from `field` when it is given (a field that isn't a name, for the records the editor keeps as they are)
static Bytes Ride(int32_t index, char const *name, int32_t version = 1, Bytes const *field = nullptr, size_t extra = 0)
{
	Bytes b;

	AddInt(&b, version);
	AddInt(&b, index);

	Bytes f(64, 0);

	if (field)
	{
		f = *field;
	}
	else
	{
		memcpy(f.data(), name, strlen(name));
	}

	b.insert(b.end(), f.begin(), f.end());
	b.insert(b.end(), extra, 0);
	return Chunk("AVPXRIDE", b);
}

static Bytes Rain(int32_t index, char const *name)
{
	Bytes b;

	AddInt(&b, 1);
	AddInt(&b, index);

	Bytes field(64, 0);

	memcpy(field.data(), name, strlen(name));
	b.insert(b.end(), field.begin(), field.end());
	return Chunk("AVPXRAIN", b);
}

static host::RideObject Obj(int32_t index, std::string const &name)
{
	host::RideObject o;

	o.index = index;
	o.name = name;
	return o;
}

static std::string Words(std::vector<host::RideObject> const &objects)
{
	std::string w;

	for (host::RideObject const &o : objects)
	{
		w += (w.empty() ? "" : ", ") + std::to_string(o.index) + " " + o.name;
	}

	return "[" + w + "]";
}

static bool Same(std::vector<host::RideObject> const &a, std::vector<host::RideObject> const &b)
{
	if (a.size() != b.size())
	{
		return false;
	}

	for (size_t i = 0; i < a.size(); i++)
	{
		if (a[i].index != b[i].index || a[i].name != b[i].name)
		{
			return false;
		}
	}

	return true;
}

static void TheRecord()
{
	printf("THE RECORD\n");

	Bytes const plain = Level({ Header(), Object() });
	host::RideRead read;
	Bytes out;
	std::string why;

	Check(host::RideObjects_FromImage(plain, &read) && read.objects.empty() && read.kept.empty(), "a level with no AvPx data reads no riders");

	// written: byte for byte the golden writer's record, in an AVPXDATA at the end
	Check(host::RideObjects_ToImage(plain, { Obj(638, "VIDEO obs01") }, &out, &why) == host::RideResult::Done, "VIDEO obs01 #638 written: " + why);
	Check(out == Level({ Header(), Object(), Chunk("AVPXDATA", Ride(638, "VIDEO obs01")) }), "byte for byte the golden writer's AVPXRIDE (84 bytes), in AVPXDATA, last");
	Check(Ride(638, "VIDEO obs01").size() == host::kRideRecordBytes, "the record is 84 bytes, its heading included");

	// read back, written back: no byte changes
	Check(host::RideObjects_FromImage(out, &read) && read.objects.size() == 1 && read.objects[0].index == 638 && read.objects[0].name == "VIDEO obs01",
		"read back: #638 \"VIDEO obs01\"");
	Bytes again;
	Check(host::RideObjects_ToImage(out, read.objects, &again, &why) == host::RideResult::Done && again == out, "written back as read: no byte changed");

	// none: the block goes when it would hold nothing
	Check(host::RideObjects_ToImage(out, {}, &again, &why) == host::RideResult::Done && again == plain, "no riders: no AVPXDATA, the level as it was");

	// beside the rain: the rain's record kept, in its place
	Bytes const withRain = Level({ Header(), Object(), Chunk("AVPXDATA", Rain(3, "room")) });
	Check(host::RideObjects_ToImage(withRain, { Obj(5, "bag") }, &out, &why) == host::RideResult::Done &&
		out == Level({ Header(), Object(), Chunk("AVPXDATA", Join({ Rain(3, "room"), Ride(5, "bag") })) }), "beside the rain: AVPXRAIN kept first, AVPXRIDE after it");
}

static void KeptAsTheyAre()
{
	printf("KEPT AS THEY ARE\n");

	Bytes noNul(64, 'a');
	Bytes afterNul(64, 0);
	Bytes unprintable(64, 0);

	memcpy(afterNul.data(), "bag", 3);
	afterNul[10] = 'x';
	unprintable[0] = 'b';
	unprintable[1] = 7;

	struct Bad { Bytes record; char const *what; };
	std::vector<Bad> const bad =
	{
		{ Ride(5, "bag", 2), "version 2 (a version this editor doesn't read)" },
		{ Ride(5, "bag", 0), "version 0" },
		{ Ride(5, "bag", 1, nullptr, 4), "88 bytes for version 1" },
		{ Ride(5, "", 1, &noNul), "a name's field with no NUL" },
		{ Ride(5, "", 1, &afterNul), "a letter after the NUL" },
		{ Ride(5, "", 1, &unprintable), "a letter that can't be printed" },
		{ Ride(5, ""), "an empty name" },
		{ Ride(-1, "bag"), "number -1" },
		{ Ride(65536, "bag"), "number 65536" },
	};

	for (Bad const &b : bad)
	{
		Bytes const level = Level({ Header(), Object(), Chunk("AVPXDATA", Join({ Ride(1, "first"), b.record, Ride(2, "last") })) });
		host::RideRead read;
		Bytes out;
		std::string why;

		bool const readOk = host::RideObjects_FromImage(level, &read);

		Check(readOk && read.objects.size() == 2 && read.kept.size() == 1, std::string(b.what) + ": not read, kept with words (" + (read.kept.empty() ? "" : read.kept[0]) + ")");

		// written with the first one gone: the kept record stays, in its place, byte for byte
		Check(host::RideObjects_ToImage(level, { Obj(2, "last") }, &out, &why) == host::RideResult::Done &&
			out == Level({ Header(), Object(), Chunk("AVPXDATA", Join({ Ride(2, "last"), b.record })) }) ,
			std::string(b.what) + ": a write keeps it byte for byte (the places that read filled in order)");
	}
}

static void TheRefusals()
{
	printf("THE REFUSALS, AND WHAT IS WRITTEN AS IT WAS\n");

	Bytes const plain = Level({ Header(), Object() });
	Bytes out = plain;
	std::string why;

	Check(host::RideObjects_ToImage(plain, { Obj(5, std::string(64, 'n')) }, &out, &why) == host::RideResult::NotUsable && out == plain,
		"a 64-letter name (63 at most): refused, nothing written");
	Check(host::RideObjects_ToImage(plain, { Obj(5, "") }, &out, &why) == host::RideResult::NotUsable, "an empty name: refused");
	Check(host::RideObjects_ToImage(plain, { Obj(70000, "far") }, &out, &why) == host::RideResult::NotUsable, "number 70000: refused");
	Check(host::RideObjects_ToImage(plain, { Obj(-1, "below") }, &out, &why) == host::RideResult::NotUsable, "number -1: refused");

	Bytes const damaged = Level({ Header(), Object(), Chunk("AVPXDATA", Chunk("AVPXRIDE", Bytes(72, 0), 4000)) });
	Check(host::RideObjects_ToImage(damaged, { Obj(5, "bag") }, &out, &why) == host::RideResult::CantRead, "a block whose record's size lies: the editor won't change it");

	Bytes const two = Level({ Header(), Chunk("AVPXDATA", Ride(1, "a")), Object(), Chunk("AVPXDATA", Ride(2, "b")) });
	Check(host::RideObjects_ToImage(two, { Obj(5, "bag") }, &out, &why) == host::RideResult::TwoContainers, "two AVPXDATA: the editor won't change it");

	// a stale record and then the live one for one number (the game leaves the first out by its name and takes the second): read, and written back as they were
	Bytes const staleThenLive = Level({ Header(), Object(), Chunk("AVPXDATA", Join({ Ride(7, "old"), Ride(7, "bag") })) });
	host::RideRead read;

	Check(host::RideObjects_FromImage(staleThenLive, &read) && read.objects.size() == 2, "a stale record and the live one for 7: both read");
	Check(host::RideObjects_ToImage(staleThenLive, read.objects, &out, &why) == host::RideResult::Done && out == staleThenLive,
		"written back as read: both kept, byte for byte (the editor never drops the one the game takes)");
}

static void TheEdits()
{
	printf("THE OBJECTS' OWN EDITS\n");

	bool flag = true;
	std::vector<host::RideObject> after;

	// A TICK, AN UNTICK: its number's records only
	std::vector<host::RideObject> const two = { Obj(5, "a"), Obj(7, "b") };
	after = host::RideObjects_Set(two, Obj(9, "c"), true, 2, &flag);
	Check(Same(after, { Obj(5, "a"), Obj(7, "b"), Obj(9, "c") }) && !flag, "tick 9 c: its record, last: " + Words(after));
	after = host::RideObjects_Set(two, Obj(5, "a"), true, 1, &flag);
	Check(Same(after, two) && !flag, "tick 5 a again: nothing changes, in its place");
	after = host::RideObjects_Set({ Obj(5, "old"), Obj(7, "b"), Obj(5, "a") }, Obj(5, "a"), true, 1, &flag);
	Check(Same(after, { Obj(5, "a"), Obj(7, "b") }), "tick 5 a over a stale 5 old: one record, in its number's first place: " + Words(after));
	after = host::RideObjects_Set(two, Obj(5, "a"), false, 1, &flag);
	Check(Same(after, { Obj(7, "b") }) && !flag, "untick 5 a: its record goes, 7 b stays: " + Words(after));
	after = host::RideObjects_Set({ Obj(5, "old"), Obj(7, "b"), Obj(5, "a") }, Obj(5, "a"), false, 1, &flag);
	Check(Same(after, { Obj(7, "b") }), "untick 5 a: its stale 5 old goes too: " + Words(after));
	after = host::RideObjects_Set({ Obj(7, "old"), Obj(7, "b") }, Obj(5, "a"), true, 1, &flag);
	Check(Same(after, { Obj(7, "old"), Obj(7, "b"), Obj(5, "a") }), "tick 5 a: another number's stale and live records both stay (the game takes 7 b)");

	std::vector<host::RideObject> full;

	for (int32_t i = 0; i < 32; i++)
	{
		full.push_back(Obj(i, "car" + std::to_string(i)));
	}

	after = host::RideObjects_Set(full, Obj(100, "car100"), true, 32, &flag);
	Check(Same(after, full) && flag, "a 33rd tick (32 accepted already): nothing changes, *full said");
	after = host::RideObjects_Set(full, Obj(3, "car3"), true, 31, &flag);
	Check(Same(after, full) && !flag, "a re-tick of one of the 32 (31 others): it stays, in its place");
	after = host::RideObjects_Set(full, Obj(3, "car3"), false, 31, &flag);
	Check(after.size() == 31 && !flag, "an untick with 32: always allowed");

	// RENAME: its own record, in its place
	after = host::RideObjects_Renamed(two, 7, "b", "bb", &flag);
	Check(Same(after, { Obj(5, "a"), Obj(7, "bb") }) && !flag, "rename 7 b -> bb: " + Words(after));
	after = host::RideObjects_Renamed(two, 5, "a", "aa", &flag);
	Check(Same(after, { Obj(5, "aa"), Obj(7, "b") }) && !flag, "rename 5 a -> aa, in its place: " + Words(after));
	after = host::RideObjects_Renamed(two, 7, "x", "bb", &flag);
	Check(Same(after, two) && !flag, "a rename of 7 named x: not 7 b's record, nothing changes: " + Words(after));
	after = host::RideObjects_Renamed(two, 9, "c", "cc", &flag);
	Check(Same(after, two) && !flag, "a rename of an object with no record: nothing changes");
	after = host::RideObjects_Renamed(two, 7, "b", std::string(64, 'n'), &flag);
	Check(Same(after, { Obj(5, "a") }) && flag, "renamed to 64 letters (no record holds it): its record dropped, said: " + Words(after));
	after = host::RideObjects_Renamed({ Obj(7, "old"), Obj(7, "b") }, 7, "b", "bb", &flag);
	Check(Same(after, { Obj(7, "old"), Obj(7, "bb") }), "a rename of 7 b behind a stale 7 old: only its own record follows: " + Words(after));

	// DELETE: its own record; AN OBJECT DELETED BEFORE A FLAGGED ONE changes no other record (objects aren't renumbered)
	std::vector<host::RideObject> const three = { Obj(5, "a"), Obj(7, "b"), Obj(9, "c") };
	after = host::RideObjects_Deleted(three, 3, "earlier");
	Check(Same(after, three), "an object deleted BEFORE the flagged ones (#3, no record): every record as it was: " + Words(after));
	after = host::RideObjects_Deleted(three, 7, "b");
	Check(Same(after, { Obj(5, "a"), Obj(9, "c") }), "7 b deleted: its record goes, 5 and 9 stay as they were: " + Words(after));
	after = host::RideObjects_Deleted(three, 7, "x");
	Check(Same(after, three), "a delete of 7 named x: not 7 b's record, nothing changes");

	// COPY: a tick on the copy (whether the original carries is the game's to say, in the level layer)
	after = host::RideObjects_Copied(two, Obj(12, "a_2"), 2, &flag);
	Check(Same(after, { Obj(5, "a"), Obj(7, "b"), Obj(12, "a_2") }) && !flag, "a copy 12 a_2: carries too, last: " + Words(after));
	after = host::RideObjects_Copied({ Obj(5, "a"), Obj(12, "gone") }, Obj(12, "a_2"), 1, &flag);
	Check(Same(after, { Obj(5, "a"), Obj(12, "a_2") }), "a copy given a deleted object's number 12: its stale record replaced: " + Words(after));
	after = host::RideObjects_Copied(two, Obj(12, std::string(64, 'n')), 2, &flag);
	Check(Same(after, two), "a copy whose name no record holds: nothing added");
	after = host::RideObjects_Copied(full, Obj(100, "car3_2"), 32, &flag);
	Check(Same(after, full) && flag, "a copy past 32: no record, *full said");

	// the whole level: a delete in the middle leaves the others in their places, byte for byte; a rename keeps its place
	Bytes const level = Level({ Header(), Object(), Chunk("AVPXDATA", Join({ Ride(5, "a"), Rain(3, "room"), Ride(7, "b"), Ride(9, "c") })) });
	host::RideRead read;
	Bytes out;
	std::string why;

	Check(host::RideObjects_FromImage(level, &read), "a level with three riders and a rain record: read");
	Check(host::RideObjects_ToImage(level, host::RideObjects_Deleted(read.objects, 7, "b"), &out, &why) == host::RideResult::Done &&
		out == Level({ Header(), Object(), Chunk("AVPXDATA", Join({ Ride(5, "a"), Rain(3, "room"), Ride(9, "c") })) }),
		"7 b deleted from the level: 5 a, the rain and 9 c byte for byte as they were, in their order");
	Check(host::RideObjects_ToImage(level, host::RideObjects_Renamed(read.objects, 7, "b", "bb", &flag), &out, &why) == host::RideResult::Done &&
		out == Level({ Header(), Object(), Chunk("AVPXDATA", Join({ Ride(5, "a"), Rain(3, "room"), Ride(7, "bb"), Ride(9, "c") })) }),
		"7 b renamed bb in the level: its record in its own place");
}

int main()
{
	TheRecord();
	KeptAsTheyAre();
	TheRefusals();
	TheEdits();

	printf("%d checks, %d failed: %s\n", checks, checksFailed, checksFailed == 0 ? "passed" : "FAILED");
	return checksFailed == 0 ? 0 : 1;
}
