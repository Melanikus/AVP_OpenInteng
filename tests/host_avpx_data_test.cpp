// host_avpx_data_test.cpp: AvPx's own block (avpx_data.h) and its water surfaces (avpx_water.h) as BYTES, with no level open and no window: levels made here, byte
// by byte. The owner, 11-29, through Bishop: "code only and necessary unit tests so we can validate" and, for this block, "the reader on bad bytes". It holds:
//   THE BLOCK: a level with no AvPx data reads none and is written back byte for byte; a block is read record by record and written back byte for byte; it moves
//   to the end of the level and the file's size is put right; an empty one goes away; every size that can't be real (0, 11, not a multiple of 4, past AVPXDATA's
//   end) and two AVPXDATA make the editor refuse to change it; a record to be written that isn't whole is refused; a swap fills the places in order.
//   THE WATER: Frost's AVPXWATR version 1 read and written exactly as his ghost-append.js writes it; every record that is no surface (version 0, a newer one, the
//   wrong size, min not below max, a number past 2^24, a texture repeat of 1 or 63 or past 2^24, a texture field with no name, no NUL, letters after the NUL or
//   a letter that can't be printed, a stock water past 5 or below 0 or with a name too, a 65th surface, another kind) is kept as it is, in its place, with
//   words; the stock pictures 1 to 5 read with no name; writing back what was read changes no byte; the writes refuse what AvPx would leave out.
// Written 2026-11-29 by Melanikus (Drake), with Melanikus (Dietrich)'s host_water_surface_test.cpp of the same day as its pattern, for AVP_OpenInteng.
// AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
// Modified 2026-12-01 by Melanikus (Vasquez) for AVP_OpenInteng: THE WIND, AVPXRAIN version 3 (TheWind): read at its edges, a wind AvPx rains straight down kept
// unread and its module left as it is, written as version 3 only for a room given a wind (a room with none as version 2, byte for byte), the pick asked a
// wind, the wind as typed; TheRainsWind's record the editor doesn't read is a version 4 now (Frost's ask). TheRecordTheGameTakes: the record the game takes for
// each room, and Wind on every rain room... given only to it (Frost's NIT 1 on acce9e99, Bishop's order 12-01).
// Modified 2026-12-04 for the AvP port: AVPXWATR VERSION 2 (TheWaterVersion2): its four numbers read and written back as the record holds them, any number
// kept (AvPx holds them, never leaving the surface out); a surface whose four are 0 written as version 1, as before, and one read as version 2 written back
// as version 2; the wrong size for each version and a version 3 kept as they are, in words; the window's own edits (the four set, then all put back to 0).
// Modified 2026-12-12 for the AvP port: THE VIEW'S KEY (TheViewKey, avpx_data.h AvpxData_ViewKey): the same key when only the sky's records (AVPXSUNS,
// AVPXSYST) differ, are added or are the whole block; another key for a change of the water, the rain or a chunk outside the block; the same packed or
// per item; no key for a level that can't be walked, a damaged block or two AVPXDATA; the key is the SHA-256 of the level without its sky, packed.
#include <stdio.h>
#include <string.h>

#include <algorithm>
#include <map>
#include <string>
#include <vector>

#include "avpx_data.h"
#include "avpx_data_rules.h"   // the game's own walk and PackKind (ONE RECORD PER KIND, below)
#include "avpx_rain.h"
#include "sha256_stream.h"    // avpx/avpx: the loader's own SHA-256 (TheViewKey's control)
#include "avpx_water.h"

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

static int32_t IntAt(Bytes const &b, size_t at)
{
	int32_t v;

	memcpy(&v, b.data() + at, 4);
	return v;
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

// An AVPXWATR version 1 body exactly as ghost-append.js writes it: version, x min, z min, x max, z max, y, texture repeat, stock water, then the name in 128
// zeroed bytes (the texture field starts at byte 44 of the whole record)
static Bytes WaterBody(int32_t version, int32_t xMin, int32_t zMin, int32_t xMax, int32_t zMax, int32_t y, int32_t repeat, char const *texture, int32_t stock = 0)
{
	Bytes b;
	int32_t const numbers[8] = { version, xMin, zMin, xMax, zMax, y, repeat, stock };

	for (int32_t const n : numbers)
	{
		AddInt(&b, n);
	}

	Bytes field(128, 0);

	memcpy(field.data(), texture, strlen(texture));
	b.insert(b.end(), field.begin(), field.end());
	return b;
}

// An AVPXWATR version 2 body as the game reads it (added 2026-12-04 for the AvP port; the game's avpx/avpx/game/levels/avpx_data_rules.h, kWaterBodyBytesV2):
// version 1's numbers and name with the version 2, then the quad size, ripple spread, ripple fade and swell speed (the four start at byte 172 of the record)
static Bytes WaterBodyV2(int32_t xMin, int32_t zMin, int32_t xMax, int32_t zMax, int32_t y, int32_t repeat, char const *texture, int32_t stock, int32_t quad,
	int32_t spread, int32_t fade, int32_t swell)
{
	Bytes b = WaterBody(2, xMin, zMin, xMax, zMax, y, repeat, texture, stock);
	int32_t const four[4] = { quad, spread, fade, swell };

	for (int32_t const n : four)
	{
		AddInt(&b, n);
	}

	return b;
}

static Bytes GoodWater()
{
	return Chunk("AVPXWATR", WaterBody(1, -1000, 2000, 3000, 6000, 1500, 0, "Envrnmts\\Testbase\\water.RIM"));
}

// An AVPXRAIN version 1 as ghost-append.js writes it: version, the module's index, its name in 64 zeroed bytes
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

static host::WaterSurface Surface(int32_t xMin, int32_t zMin, int32_t xMax, int32_t zMax, int32_t y, int32_t repeat, char const *texture, int32_t stock = 0)
{
	host::WaterSurface s;

	s.xMin = xMin;
	s.zMin = zMin;
	s.xMax = xMax;
	s.zMax = zMax;
	s.y = y;
	s.textureRepeat = repeat;
	s.stockWater = stock;
	s.texture = texture;
	return s;
}

static bool Has(std::vector<std::string> const &lines, char const *words)
{
	for (std::string const &line : lines)
	{
		if (line.find(words) != std::string::npos)
		{
			return true;
		}
	}

	return false;
}

static void TheBlock()
{
	printf("THE BLOCK\n");

	// no AvPx data: none read, written back byte for byte, and an empty write leaves it as it was
	Bytes const plain = Level({ Header(), Object() });
	host::AvpxBlock block;
	Bytes made;
	std::string why;

	Check(host::AvpxData_FromImage(plain, &block) && block.containers == 0 && block.records.empty() && !block.damaged, "a level with no AvPx data reads none");
	Check(host::AvpxData_ToImage(plain, {}, &made, &why) == host::AvpxDataResult::Done && made == plain, "and with no records is written back byte for byte");

	// a block of three kinds, last: read record by record, as the file holds them, and written back byte for byte
	Bytes const rainA = Rain(2, "c_room"), rainB = Rain(4, "e_room"), duck = Chunk("AVPXDUCK", Bytes(20, 'd'));
	Bytes const withBlock = Level({ Header(), Object(), Chunk("AVPXDATA", Join({ GoodWater(), rainA, duck, rainB })) });

	Check(host::AvpxData_FromImage(withBlock, &block) && block.containers == 1 && block.records.size() == 4, "a block of four records reads four");
	Check(block.records.size() == 4 && block.records[0].kind == "AVPXWATR" && block.records[1].kind == "AVPXRAIN" && block.records[2].kind == "AVPXDUCK" &&
		block.records[3].kind == "AVPXRAIN", "each with its kind, in the file's order");
	Check(block.records.size() == 4 && block.records[0].bytes == GoodWater() && block.records[2].bytes == duck && block.records[3].bytes == rainB,
		"each as the very bytes the file holds");
	Check(host::AvpxData_ToImage(withBlock, block.records, &made, &why) == host::AvpxDataResult::Done && made == withBlock,
		"the same records write the level back byte for byte");

	// a block that isn't last moves to the end; the other chunks keep their order; the file's size is put right
	Bytes const blockFirst = Level({ Chunk("AVPXDATA", rainA), Header(), Object() });
	Bytes const blockLast = Level({ Header(), Object(), Chunk("AVPXDATA", rainA) });

	Check(host::AvpxData_FromImage(blockFirst, &block) && host::AvpxData_ToImage(blockFirst, block.records, &made, &why) == host::AvpxDataResult::Done &&
		made == blockLast, "a block that isn't the last chunk is written last, the other chunks as they were");

	// no records left: AVPXDATA goes, and the level is the one without it, byte for byte
	Check(host::AvpxData_ToImage(withBlock, {}, &made, &why) == host::AvpxDataResult::Done && made == plain, "with no records left, AVPXDATA goes");
	Check(IntAt(made, 8) == (int32_t)made.size(), "and the file's own size is its bytes'");

	// added records: AVPXDATA is made, last, with an honest size
	host::AvpxRecord const added = host::AvpxData_Record("AVPXRAIN", Bytes(rainA.begin() + 12, rainA.end()));

	Check(added.bytes == rainA, "AvpxData_Record makes the very bytes ghost-append.js makes");
	Check(host::AvpxData_ToImage(plain, { added }, &made, &why) == host::AvpxDataResult::Done && made == blockLast, "a record added to a level with none makes AVPXDATA, last");

	// sizes that can't be real: the block is damaged, says where, and a write is refused with the level untouched
	struct Lie
	{
		char const *what;
		Bytes inside;
	};

	Lie const lies[] =
	{
		{ "a record whose size is 0", Join({ rainA, Chunk("AVPXRAIN", Bytes(72, 0), 0) }) },
		{ "a record whose size is 11", Join({ rainA, Chunk("AVPXRAIN", Bytes(72, 0), 11) }) },
		{ "a record whose size isn't a multiple of 4", Join({ Chunk("AVPXDUCK", Bytes(5, 'd')), rainA }) },
		{ "a record whose size runs past AVPXDATA's end", Join({ rainA, Chunk("AVPXRAIN", Bytes(72, 0), 84 + 4) }) },
		{ "a record's heading cut short", Join({ rainA, Bytes(8, 'x') }) },
	};

	for (Lie const &lie : lies)
	{
		Bytes const level = Level({ Header(), Chunk("AVPXDATA", lie.inside) });
		Bytes untouched(3, 'u');

		bool const read = host::AvpxData_FromImage(level, &block);

		Check(read && block.damaged && block.records.empty() && block.damage.find("can't be real") != std::string::npos,
			std::string(lie.what) + ": the block is damaged, in words (\"" + block.damage + "\")");
		Check(host::AvpxData_ToImage(level, { added }, &untouched, &why) == host::AvpxDataResult::Damaged && untouched == Bytes(3, 'u'),
			std::string(lie.what) + ": a write is refused and nothing is made");
	}

	// two AVPXDATA: the first one's records read (as AvPx reads them), a write is refused
	Bytes const two = Level({ Chunk("AVPXDATA", rainA), Header(), Chunk("AVPXDATA", rainB) });

	Check(host::AvpxData_FromImage(two, &block) && block.containers == 2 && block.records.size() == 1 && block.records[0].bytes == rainA,
		"two AVPXDATA: the first one's records read");
	Check(host::AvpxData_ToImage(two, block.records, &made, &why) == host::AvpxDataResult::TwoContainers, "two AVPXDATA: a write is refused (\"" + why + "\")");

	// a level that can't be walked: not REBINFF2, its own size not its bytes', a top chunk past the end
	Bytes wrongSize = plain;

	wrongSize[8]++;

	Bytes notALevel = plain;

	memcpy(notALevel.data(), "REBINFF3", 8);

	Bytes const pastEnd = Level({ Header(), Chunk("RBOBJECT", Bytes(4, 'o'), 400) });

	Check(!host::AvpxData_FromImage(wrongSize, &block) && host::AvpxData_ToImage(wrongSize, {}, &made, &why) == host::AvpxDataResult::CantRead,
		"a level whose own size isn't its bytes' can't be read or written");
	Check(!host::AvpxData_FromImage(notALevel, &block), "a file that isn't REBINFF2 can't be read");
	Check(!host::AvpxData_FromImage(pastEnd, &block), "a top chunk whose size runs past the file can't be read");

	// a record handed in to be written that isn't whole: refused
	host::AvpxRecord lying = added;

	lying.bytes[8] = 99;   // its size field says 99 for 84 bytes

	host::AvpxRecord misnamed = added;

	misnamed.kind = "AVPXWATR";   // its bytes say AVPXRAIN

	host::AvpxRecord odd = host::AvpxData_Record("AVPXDUCK", Bytes(4, 'd'));

	odd.bytes.push_back('x');
	odd.bytes[8] = 17;

	Check(host::AvpxData_ToImage(plain, { lying }, &made, &why) == host::AvpxDataResult::BadRecord, "a record whose size field lies is refused (\"" + why + "\")");
	Check(host::AvpxData_ToImage(plain, { misnamed }, &made, &why) == host::AvpxDataResult::BadRecord, "a record whose kind isn't its bytes' name is refused");
	Check(host::AvpxData_ToImage(plain, { odd }, &made, &why) == host::AvpxDataResult::BadRecord, "a record whose size isn't a multiple of 4 is refused");

	// the swap: the places filled in order, left-over places dropped, left-over records at the end, the others kept where they are
	host::AvpxRecord const w1 = host::AvpxData_Record("AVPXWATR", Bytes(4, '1')), w2 = host::AvpxData_Record("AVPXWATR", Bytes(4, '2'));
	host::AvpxRecord const w3 = host::AvpxData_Record("AVPXWATR", Bytes(4, '3')), r = host::AvpxData_Record("AVPXRAIN", Bytes(4, 'r'));
	std::vector<host::AvpxRecord> const before = { w1, r, w2 };
	std::vector<bool> const places = { true, false, true };

	auto same = [](std::vector<host::AvpxRecord> const &a, std::vector<host::AvpxRecord> const &b)
	{
		if (a.size() != b.size())
		{
			return false;
		}

		for (size_t i = 0; i < a.size(); i++)
		{
			if (a[i].bytes != b[i].bytes)
			{
				return false;
			}
		}

		return true;
	};

	Check(same(host::AvpxData_Swap(before, places, { w1, w2 }), before), "a swap with the same records changes nothing");
	Check(same(host::AvpxData_Swap(before, places, { w3 }), { w3, r }), "a swap with fewer drops the places left over");
	Check(same(host::AvpxData_Swap(before, places, { w2, w3, w1 }), { w2, r, w3, w1 }), "a swap with more puts the ones left over at the end");
}

static void TheWater()
{
	printf("THE WATER\n");

	Bytes const rainA = Rain(2, "c_room"), rainB = Rain(4, "e_room");
	Bytes const level = Level({ Header(), Object(), Chunk("AVPXDATA", Join({ GoodWater(), rainA, rainB })) });
	host::WaterRead read;
	Bytes made;
	std::string why;

	// Frost's layout: 172 bytes, read as he writes them
	Check(GoodWater().size() == host::kWaterRecordBytes && host::kWaterRecordBytes == 172, "AVPXWATR version 1 is 172 bytes, as ghost-append.js writes it");
	Check(host::WaterSurfaces_FromImage(level, &read) && read.surfaces.size() == 1 && read.kept.size() == 2, "a level of one surface and two rain records reads one");

	if (read.surfaces.size() == 1)
	{
		host::WaterSurface const &s = read.surfaces[0];

		Check(s.xMin == -1000 && s.zMin == 2000 && s.xMax == 3000 && s.zMax == 6000 && s.y == 1500 && s.textureRepeat == 0 &&
			s.texture == "Envrnmts\\Testbase\\water.RIM", "its numbers and texture, exactly as written (no scale)");
	}

	Check(Has(read.kept, "a record named AVPXRAIN that this editor doesn't read; kept as it is"), "the rain is kept, in words");
	Check(host::WaterSurfaces_ToImage(level, read.surfaces, &made, &why) == host::WaterResult::Done && made == level,
		"writing back what was read changes no byte");

	// a changed surface is written in its place: the rain records stay where they were
	host::WaterSurface moved = Surface(-1000, 2000, 3500, 6000, 1400, 2048, "Envrnmts\\Testbase\\water.RIM");
	Bytes const expected = Level({ Header(), Object(), Chunk("AVPXDATA", Join({ Chunk("AVPXWATR", WaterBody(1, -1000, 2000, 3500, 6000, 1400, 2048,
		"Envrnmts\\Testbase\\water.RIM")), rainA, rainB })) });

	Check(host::WaterSurfaces_ToImage(level, { moved }, &made, &why) == host::WaterResult::Done && made == expected,
		"a changed surface is written in its place, the rain as it was");

	// a second surface goes after the rest; taking every surface away keeps the rain
	host::WaterSurface const second = Surface(10, 20, 30, 40, 50, 64, "b");
	Bytes const withSecond = Level({ Header(), Object(), Chunk("AVPXDATA", Join({ GoodWater(), rainA, rainB, Chunk("AVPXWATR", WaterBody(1, 10, 20, 30, 40, 50,
		64, "b")) })) });
	Bytes const noWater = Level({ Header(), Object(), Chunk("AVPXDATA", Join({ rainA, rainB })) });

	Check(host::WaterSurfaces_ToImage(level, { read.surfaces[0], second }, &made, &why) == host::WaterResult::Done && made == withSecond,
		"an added surface goes after the records there were");
	Check(host::WaterSurfaces_ToImage(level, {}, &made, &why) == host::WaterResult::Done && made == noWater, "taking the surfaces away keeps the rain");

	// a level with nothing at all: the first surface makes AVPXDATA; none leaves it with none
	Bytes const plain = Level({ Header(), Object() });
	Bytes const firstWater = Level({ Header(), Object(), Chunk("AVPXDATA", GoodWater()) });

	Check(host::WaterSurfaces_ToImage(plain, { read.surfaces[0] }, &made, &why) == host::WaterResult::Done && made == firstWater,
		"the first surface of a level makes AVPXDATA, last");
	Check(host::WaterSurfaces_ToImage(plain, {}, &made, &why) == host::WaterResult::Done && made == plain, "no surfaces leave a level with none as it was");

	// records that are no surface: kept as they are, in their places, with words; written back as they were
	Bytes const good = GoodWater();   // one copy, so the placeholder below is cut from one vector
	Bytes newer = GoodWater();

	newer[12] = 7;   // version 2 is read since 2026-12-04 (TheWaterVersion2), version 3 since later that day (TheWaterVersion3), layouts 4 and 5 since 2026-12-05,
	                 // layout 6 since later that day (TheWaterLayout6)

	Bytes long172 = Chunk("AVPXWATR", Join({ WaterBody(1, 0, 0, 10, 10, 0, 0, "t"), Bytes(4, 0) }));
	Bytes noName = Chunk("AVPXWATR", WaterBody(1, 0, 0, 10, 10, 0, 0, ""));
	Bytes noNul = Chunk("AVPXWATR", WaterBody(1, 0, 0, 10, 10, 0, 0, ""));

	memset(noNul.data() + 44, 'a', 128);

	Bytes afterNul = Chunk("AVPXWATR", WaterBody(1, 0, 0, 10, 10, 0, 0, "t"));

	afterNul[44 + 100] = 'z';

	Bytes stockAndName = Chunk("AVPXWATR", WaterBody(1, 0, 0, 10, 10, 0, 0, "t", 1));
	Bytes stockAfterZero = Chunk("AVPXWATR", WaterBody(1, 0, 0, 10, 10, 0, 0, "", 2));

	stockAfterZero[44 + 5] = 'z';   // a stock picture's field must be all zeros

	Bytes unprintable = Chunk("AVPXWATR", WaterBody(1, 0, 0, 10, 10, 0, 0, "t\x01"));

	struct Bad
	{
		char const *what;
		Bytes record;
		char const *words;
	};

	Bad const bad[] =
	{
		{ "version 0", Chunk("AVPXWATR", WaterBody(0, 0, 0, 10, 10, 0, 0, "t")), "version 0 is no version" },
		{ "a newer version", newer, "version 7 is newer than this editor reads (6)" },
		{ "the old 40-byte placeholder", Chunk("AVPXWATR", Bytes(good.begin() + 12, good.begin() + 40)), "40 bytes, where version 1 is 172" },
		{ "176 bytes", long172, "176 bytes, where version 1 is 172" },
		{ "the 168-byte layout before stock water", Chunk("AVPXWATR", Bytes(good.begin() + 12, good.begin() + 168)), "168 bytes, where version 1 is 172" },
		{ "stock water 6", Chunk("AVPXWATR", WaterBody(1, 0, 0, 10, 10, 0, 0, "", 6)), "stock water 6 is no stock picture this editor knows" },
		{ "stock water -1", Chunk("AVPXWATR", WaterBody(1, 0, 0, 10, 10, 0, 0, "", -1)), "stock water -1 is no stock picture this editor knows" },
		{ "a stock picture that also names a texture", stockAndName, "it picks stock water 1 and also names a texture" },
		{ "a stock picture's field with a letter in it", stockAfterZero, "its texture's field isn't" },
		{ "too short to hold a version", Chunk("AVPXWATR", Bytes()), "too short to hold its version" },
		{ "x min not below x max", Chunk("AVPXWATR", WaterBody(1, 10, 0, 10, 10, 0, 0, "t")), "is no surface AvPx draws" },
		{ "z min above z max", Chunk("AVPXWATR", WaterBody(1, 0, 11, 10, 10, 0, 0, "t")), "is no surface AvPx draws" },
		{ "a number past 2^24", Chunk("AVPXWATR", WaterBody(1, 0, 0, (1 << 24) + 1, 10, 0, 0, "t")), "is no surface AvPx draws" },
		{ "a height past -2^24", Chunk("AVPXWATR", WaterBody(1, 0, 0, 10, 10, -(1 << 24) - 1, 0, "t")), "is no surface AvPx draws" },
		{ "a texture repeat of 1", Chunk("AVPXWATR", WaterBody(1, 0, 0, 10, 10, 0, 1, "t")), "texture repeat 1 is no surface" },
		{ "a texture repeat of 63", Chunk("AVPXWATR", WaterBody(1, 0, 0, 10, 10, 0, 63, "t")), "texture repeat 63 is no surface" },
		{ "a texture repeat past 2^24", Chunk("AVPXWATR", WaterBody(1, 0, 0, 10, 10, 0, (1 << 24) + 1, "t")), "is no surface AvPx draws" },
		{ "a negative texture repeat", Chunk("AVPXWATR", WaterBody(1, 0, 0, 10, 10, 0, -64, "t")), "is no surface AvPx draws" },
		{ "a texture field with no name and no stock picture", noName, "its texture name is empty" },
		{ "a texture field with no NUL", noNul, "its texture's field isn't" },
		{ "a letter after the texture's NUL", afterNul, "its texture's field isn't" },
		{ "a texture name with a letter that can't be printed", unprintable, "its texture's field isn't" },
	};

	for (Bad const &b : bad)
	{
		Bytes const withBad = Level({ Header(), Chunk("AVPXDATA", Join({ rainA, b.record, GoodWater() })) });

		bool const ok = host::WaterSurfaces_FromImage(withBad, &read) && read.surfaces.size() == 1 && Has(read.kept, b.words) && Has(read.kept, "kept as it is");

		Check(ok, std::string(b.what) + ": kept as it is, in words (\"" + (read.kept.size() > 1 ? read.kept[1] : std::string()) + "\")");
		Check(host::WaterSurfaces_ToImage(withBad, read.surfaces, &made, &why) == host::WaterResult::Done && made == withBad,
			std::string(b.what) + ": written back as it was, in its place");
	}

	// the edge values AvPx takes are read: a side of 1, 2^24 exactly, a repeat of 64 and of 2^24, a 127-letter name
	std::string const longest(127, 'n');
	Bytes const edges = Level({ Header(), Chunk("AVPXDATA", Join({ Chunk("AVPXWATR", WaterBody(1, -(1 << 24), 0, (1 << 24), 1, (1 << 24), 64, "t")),
		Chunk("AVPXWATR", WaterBody(1, 0, 0, 1, 1, 0, 1 << 24, longest.c_str())) })) });

	Check(host::WaterSurfaces_FromImage(edges, &read) && read.surfaces.size() == 2 && read.kept.empty() && read.surfaces.size() == 2 &&
		read.surfaces[1].texture == longest, "the edges AvPx takes are read (a side of 1, 2^24 exactly, repeats of 64 and 2^24, a 127-letter name)");

	// the stock pictures: 1 to 5, the field all zeros, read with no name and written back byte for byte; a surface made with one is the bytes ghost-append writes
	std::vector<Bytes> stocks;

	for (int32_t n = 1; n <= 5; n++)
	{
		stocks.push_back(Chunk("AVPXWATR", WaterBody(1, 0, 0, 10, 10, 0, 0, "", n)));
	}

	Bytes const stockLevel = Level({ Header(), Chunk("AVPXDATA", Join(stocks)) });

	Check(host::WaterSurfaces_FromImage(stockLevel, &read) && read.surfaces.size() == 5 && read.kept.empty() && read.surfaces[4].stockWater == 5 &&
		read.surfaces[4].texture.empty(), "stock water 1 to 5 read, each with no texture name");
	Check(host::WaterSurfaces_ToImage(stockLevel, read.surfaces, &made, &why) == host::WaterResult::Done && made == stockLevel,
		"and written back byte for byte");
	Check(host::WaterSurfaces_ToImage(plain, { Surface(0, 0, 10, 10, 0, 0, "", 3) }, &made, &why) == host::WaterResult::Done &&
		made == Level({ Header(), Object(), Chunk("AVPXDATA", stocks[2]) }), "a surface of stock water 3 is written as ghost-append.js writes it");

	// 65 surfaces: the 65th is kept; a write of 65 is refused
	std::vector<Bytes> many;

	for (int i = 0; i < 65; i++)
	{
		many.push_back(Chunk("AVPXWATR", WaterBody(1, i, 0, i + 1, 1, 0, 0, "t")));
	}

	Bytes const manyLevel = Level({ Header(), Chunk("AVPXDATA", Join(many)) });

	Check(host::WaterSurfaces_FromImage(manyLevel, &read) && read.surfaces.size() == 64 && Has(read.kept, "AVPXWATR record 65: past the 64 surfaces"),
		"65 surfaces: 64 read, the 65th kept, in words");
	Check(host::WaterSurfaces_ToImage(manyLevel, read.surfaces, &made, &why) == host::WaterResult::Done && made == manyLevel,
		"and written back as they were");

	std::vector<host::WaterSurface> sixtyFive(65, Surface(0, 0, 1, 1, 0, 0, "t"));

	Check(host::WaterSurfaces_ToImage(plain, sixtyFive, &made, &why) == host::WaterResult::TooMany, "a write of 65 surfaces is refused");

	// a write of a surface AvPx wouldn't draw is refused, and nothing is made
	host::WaterSurface const unusable[] =
	{
		Surface(10, 0, 10, 10, 0, 0, "t"), Surface(0, 0, 10, 10, 0, 32, "t"), Surface(0, 0, 10, 10, (1 << 24) + 1, 0, "t"),
		Surface(0, 0, 10, 10, 0, 0, ""), Surface(0, 0, 10, 10, 0, 0, "t\x7f"), Surface(0, 0, 10, 10, 0, 0, std::string(128, 'n').c_str()),
		Surface(0, 0, 10, 10, 0, 0, "t", 2), Surface(0, 0, 10, 10, 0, 0, "", 6), Surface(0, 0, 10, 10, 0, 0, "", -1),
	};
	char const *const unusableWhat[] =
	{
		"min not below max", "a repeat of 32", "a height past 2^24", "no texture name", "a texture name with DEL", "a 128-letter texture name",
		"a stock picture with a texture name", "stock water 6", "stock water -1",
	};

	for (size_t i = 0; i < sizeof(unusable) / sizeof(unusable[0]); i++)
	{
		Bytes untouched(2, 'u');

		Check(!host::WaterSurface_Usable(unusable[i]) && host::WaterSurfaces_ToImage(plain, { unusable[i] }, &untouched, &why) == host::WaterResult::NotUsable &&
			untouched == Bytes(2, 'u'), std::string("a write of ") + unusableWhat[i] + " is refused");
	}

	// the block's refusals reach the water: damaged and two AVPXDATA
	Bytes const damaged = Level({ Header(), Chunk("AVPXDATA", Join({ GoodWater(), Bytes(8, 'x') })) });
	Bytes const two = Level({ Chunk("AVPXDATA", GoodWater()), Chunk("AVPXDATA", rainA) });

	Check(host::WaterSurfaces_FromImage(damaged, &read) && read.damaged && read.surfaces.empty() &&
		host::WaterSurfaces_ToImage(damaged, {}, &made, &why) == host::WaterResult::CantRead, "damaged AvPx data: no surfaces, and a write is refused");
	Check(host::WaterSurfaces_FromImage(two, &read) && read.containers == 2 && read.surfaces.size() == 1 && Has(read.kept, "2 AVPXDATA chunks") &&
		host::WaterSurfaces_ToImage(two, read.surfaces, &made, &why) == host::WaterResult::TwoContainers, "two AVPXDATA: the first's surface shown, a write refused");
}

// An AVPXRAIN version 2 (the owner's rain intensity, 11-30; agreed with Frost and Dietrich): version 1's fields at their places, then the intensity in hundredths
// of a drop per 100 square metres. size: the body's own, or another to make a record of the wrong size
static Bytes RainV2(int32_t index, char const *name, int32_t intensity, int32_t version = 2)
{
	Bytes b;

	AddInt(&b, version);
	AddInt(&b, index);

	Bytes field(64, 0);

	memcpy(field.data(), name, strlen(name));
	b.insert(b.end(), field.begin(), field.end());
	AddInt(&b, intensity);
	return Chunk("AVPXRAIN", b);
}

// RAIN, AS BYTES (avpx_rain.h): versions 1 and 2, the intensity's hold, what the editor keeps, and what it writes, byte for byte. Added 2026-11-30 by Melanikus
// (Drake): the owner's "Rain intensity ... default to the light rain it is now"
static void TheRain()
{
	printf("THE RAIN: AVPXRAIN versions 1 and 2, as bytes\n");

	host::RainRead read;
	Bytes const water = GoodWater();

	Check(host::RainModules_FromImage(Level({ Header(), Chunk("AVPXDATA", Join({ water, Rain(2, "c_room"), RainV2(4, "e_room", 500) })) }), &read) &&
		read.modules.size() == 2 && read.kept.empty(), "a level with water, a version 1 rain and a version 2 rain: both rains read, nothing kept");
	Check(read.modules.size() == 2 && read.modules[0].index == 2 && read.modules[0].name == "c_room" && read.modules[0].intensity == host::kRainDefaultIntensity,
		"version 1 reads at today's light rain, 2.44 (244)");
	Check(read.modules.size() == 2 && read.modules[1].index == 4 && read.modules[1].name == "e_room" && read.modules[1].intensity == 500, "version 2 reads its own intensity, 5.00 (500)");

	Check(host::RainModules_FromImage(Level({ Chunk("AVPXDATA", Join({ RainV2(4, "e_room", 0) })) }), &read) && read.modules.empty() && read.kept.size() == 1 &&
		Has(read.kept, "is no rain; kept as it is"), "version 2 at 0: no rain AvPx makes, kept as it is");
	Check(host::RainModules_FromImage(Level({ Chunk("AVPXDATA", Join({ RainV2(4, "e_room", -5) })) }), &read) && read.modules.empty() && read.kept.size() == 1,
		"version 2 below 0: kept as it is");
	Check(host::RainModules_FromImage(Level({ Chunk("AVPXDATA", Join({ RainV2(4, "e_room", 200000) })) }), &read) && read.modules.size() == 1 &&
		read.modules[0].intensity == host::kRainMostIntensity, "version 2 at 2000 per 100 square metres: held at 1000 (100000), as AvPx holds it");
	Check(host::RainModules_FromImage(Level({ Chunk("AVPXDATA", Join({ RainV2(4, "e_room", 500, 4) })) }), &read) && read.modules.empty() &&
		Has(read.kept, "is newer than this editor reads (3)"), "version 4: newer than this editor reads (3), kept");
	Check(host::RainModules_FromImage(Level({ Chunk("AVPXDATA", Join({ Rain(4, "e_room") })) }), &read) && read.modules.size() == 1, "a version 1 of 84 bytes reads");

	Bytes v2Short = RainV2(4, "e_room", 500);

	v2Short.resize(84);
	memcpy(v2Short.data() + 8, "\x54\x00\x00\x00", 4);   // its size: 84, a version 2 with no room for the intensity
	Check(host::RainModules_FromImage(Level({ Chunk("AVPXDATA", Join({ v2Short })) }), &read) && read.modules.empty() && Has(read.kept, "where version 2 is 88"),
		"a version 2 of version 1's 84 bytes: the wrong size, kept");

	// WHAT IS WRITTEN: version 2, byte for byte, beside the water, which stays as it was
	Bytes const level = Level({ Header(), Object(), Chunk("AVPXDATA", Join({ water, Rain(2, "c_room") })) });
	host::RainModule m;
	Bytes out;
	std::string why;

	m.index = 2;
	m.name = "c_room";
	m.intensity = 730;
	Check(host::RainModules_ToImage(level, { m }, &out, &why) == host::RainResult::Done, "the version 1 rain written again at 7.30");

	host::AvpxBlock block;

	Check(host::AvpxData_FromImage(out, &block) && block.records.size() == 2 && block.records[0].bytes == water, "the water is kept byte for byte, in its place");

	Bytes const &r = block.records.size() == 2 ? block.records[1].bytes : Bytes();
	Bytes field(64, 0);

	memcpy(field.data(), "c_room", 6);
	Check(r.size() == host::kRainRecordBytes && host::kRainRecordBytes == 88 && memcmp(r.data(), "AVPXRAIN", 8) == 0 && IntAt(r, 8) == 88 && IntAt(r, 12) == 2 &&
		IntAt(r, 16) == 2 && memcmp(r.data() + 20, field.data(), 64) == 0 && IntAt(r, 84) == 730,
		"the rain is version 2, 88 bytes: AVPXRAIN, 88, 2, its number, its name in 64 zeroed bytes, then 730");

	host::RainModule none = m, past = m;

	none.intensity = 0;
	past.intensity = host::kRainMostIntensity + 1;
	Check(host::RainModules_ToImage(level, { none }, &out, &why) == host::RainResult::NotUsable && host::RainModules_ToImage(level, { past }, &out, &why) ==
		host::RainResult::NotUsable, "an intensity of 0, or past 1000, is never written");

	// THE INTENSITY AS TYPED (the window): digits only, a point or a comma, at most 2 decimals, 0.01 to 1000 (the owner, 2026-11-30, tropical rain: "I meant 1000")
	int32_t h = 0;
	struct Typed
	{
		char const *text;
		int32_t hundredths;   // -1: refused
	};
	Typed const typed[] = { { "2.44", 244 }, { "2,44", 244 }, { "2.4", 240 }, { "100", 10000 }, { "0.01", 1 }, { ".5", 50 }, { "007", 700 }, { "0", -1 },
		{ "0.00", -1 }, { "100.01", 10001 }, { "1000", 100000 }, { "1000,00", 100000 }, { "999.99", 99999 }, { "1000.01", -1 }, { "1000,01", -1 },
		{ "1001", -1 }, { "9999", -1 }, { "10000", -1 }, { "2.444", -1 }, { "2.", -1 }, { "", -1 }, { "-1", -1 }, { "2 4", -1 }, { "abc", -1 }, { "1e2", -1 } };

	for (Typed const &t : typed)
	{
		bool const took = host::RainIntensity_Read(t.text, &h);

		Check(t.hundredths < 0 ? !took : (took && h == t.hundredths), std::string("\"") + t.text + "\" " + (t.hundredths < 0 ? "is refused" : "reads as " + std::to_string(t.hundredths)));
	}

	Check(host::RainIntensity_Words(244) == "2.44" && host::RainIntensity_Words(5) == "0.05" && host::RainIntensity_Words(10000) == "100.00" &&
		host::RainIntensity_Words(100000) == "1000.00", "its words: 2.44, 0.05, 100.00, 1000.00");
}

// AvPx's AVPXRAIN version 3 (AvP #329, the owner's wind per room; avpx_data_rules.h kRainBodyBytesV3): version 2's 88 bytes, then the wind's direction (the compass
// way it blows toward, 0 to 359) and its lean (0 to 30 degrees from straight down): 96
static Bytes RainV3(int32_t index, char const *name, int32_t intensity, int32_t direction, int32_t lean)
{
	Bytes b;

	AddInt(&b, 3);
	AddInt(&b, index);

	Bytes field(64, 0);

	memcpy(field.data(), name, strlen(name));
	b.insert(b.end(), field.begin(), field.end());
	AddInt(&b, intensity);
	AddInt(&b, direction);
	AddInt(&b, lean);
	return Chunk("AVPXRAIN", b);
}

// A RECORD THE EDITOR DOESN'T READ (Frost's TheRainsWind of 12-01, written when version 3 was such a record; Vasquez, 12-01: version 3 is read now, so a
// version 4, newer than this editor reads, stands for it, as Frost asked): the editor never writes a second record for its module, nor drops or changes it
// without a word. The reader notes the module such a record names (RainRead::newer); the pick (Every room..., Add Flag, Remove Flag) leaves that module as it is
static Bytes RainV4(int32_t index, char const *name)
{
	// version 3's fields at their places, then 4 bytes this editor doesn't know: 100
	Bytes b = RainV3(index, name, 100000, 135, 30);

	AddInt(&b, 7);
	memcpy(b.data() + 8, "\x64\x00\x00\x00", 4);    // its size: 100
	memcpy(b.data() + 12, "\x04\x00\x00\x00", 4);   // its version: 4
	return b;
}

static void TheRainsWind()
{
	printf("A RECORD THE EDITOR DOESN'T READ: AVPXRAIN version 4, left as it is\n");

	host::RainRead read;
	Bytes const v4 = RainV4(74, "base1b");

	Check(v4.size() == 100, "a version 4 record of 100 bytes, its heading included");
	Check(host::RainModules_FromImage(Level({ Header(), Chunk("AVPXDATA", Join({ v4, Rain(2, "c_room") })) }), &read) && read.modules.size() == 1 &&
		read.modules[0].index == 2 && read.kept.size() == 1 && Has(read.kept, "is newer than this editor reads (3)"), "version 4 is kept unread, the version 1 beside it read");
	Check(read.newer.size() == 1 && read.newer[0].index == 74 && read.newer[0].name == "base1b", "the module the version 4 record names is noted: 74, base1b");

	// the pick, with the level's objects named as the records name them
	std::map<int32_t, std::string> const live = { { 2, "c_room" }, { 74, "base1b" }, { 9, "d_room" } };
	host::RainModule newer, plain, fresh;
	host::RainAsk light, five;

	newer.index = 74;
	newer.name = "base1b";
	plain.index = 2;
	plain.name = "c_room";
	fresh.index = 9;
	fresh.name = "d_room";
	five.intensity = 500;

	size_t changed = 99, left = 99;
	std::vector<host::RainModule> after = host::RainModules_Pick(read, live, { newer }, true, light, &changed, &left);

	Check(changed == 0 && left == 1 && after.size() == 1 && after[0].index == 2, "Add Flag on its module: no second record for it, left as it is (1), the rest as it was");
	after = host::RainModules_Pick(read, live, { newer }, false, light, &changed, &left);
	Check(changed == 0 && left == 1 && after.size() == 1, "Remove Flag on it: its rain isn't taken away without a word: left as it is (1)");
	after = host::RainModules_Pick(read, live, { plain, newer, fresh }, true, five, &changed, &left);
	Check(changed == 2 && left == 1 && after.size() == 2 && after[0].index == 2 && after[0].intensity == 500 && after[1].index == 9,
	      "Every room... (three picked): the two the editor reads ticked at 5.00, the version 4's module left as it is, no number twice");

	// SAVED WITHOUT TOUCHING ITS RAIN: what the editor writes keeps the version 4 record byte for byte, in its place
	Bytes const level = Level({ Header(), Object(), Chunk("AVPXDATA", Join({ v4, Rain(2, "c_room") })) });
	Bytes out;
	std::string why;

	Check(host::RainModules_ToImage(level, after, &out, &why) == host::RainResult::Done && std::search(out.begin(), out.end(), v4.begin(), v4.end()) != out.end(),
	      "the rain written again: the version 4 record is still there, byte for byte");
}

// THE WIND, AS BYTES (avpx_rain.h): AVPXRAIN version 3 read as AvPx reads it, a room with no wind of its own kept as version 2 byte for byte (AvPx gives it its own
// old drift, which version 3 can't say), a room given a wind written as version 3, the pick asked a wind, and the wind as typed in the window. Added 2026-12-01 by
// Melanikus (Vasquez)
static void TheWind()
{
	printf("THE WIND: AVPXRAIN version 3, as bytes\n");

	host::RainRead read;
	Bytes const water = GoodWater();

	// READ: version 3 at its own wind; versions 1 and 2 have none of their own
	Check(host::RainModules_FromImage(Level({ Header(), Chunk("AVPXDATA", Join({ water, Rain(2, "c_room"), RainV2(4, "e_room", 500), RainV3(6, "g_room", 730, 90,
		15) })) }), &read) && read.modules.size() == 3 && read.kept.empty() && read.newer.empty(), "versions 1, 2 and 3 side by side: all three read, nothing kept");
	Check(read.modules.size() == 3 && read.modules[2].index == 6 && read.modules[2].name == "g_room" && read.modules[2].intensity == 730 &&
		read.modules[2].windDirection == 90 && read.modules[2].windLean == 15, "version 3 reads its intensity and its wind: 7.30, toward 90 degrees, leaning 15");
	Check(read.modules.size() == 3 && read.modules[0].windLean == host::kRainNoWind && read.modules[0].windDirection == 0 &&
		read.modules[1].windLean == host::kRainNoWind && read.modules[1].windDirection == 0, "versions 1 and 2 read with no wind of their own (AvPx's own drift)");

	// its edges read as they are; past them AvPx rains it straight down, so the editor keeps the record unread and leaves its module as it is, in words
	struct Wind
	{
		int32_t direction, lean;
		bool real;   // false: kept unread, its module in newer
	};
	Wind const winds[] = { { 0, 0, true }, { 359, 30, true }, { 0, 30, true }, { 359, 0, true }, { 180, 1, true }, { 360, 10, false }, { -1, 10, false },
		{ 90, 31, false }, { 90, -1, false }, { 2147483647, 5, false }, { 90, -2147483647 - 1, false } };

	for (Wind const &w : winds)
	{
		bool const took = host::RainModules_FromImage(Level({ Chunk("AVPXDATA", RainV3(4, "e_room", 500, w.direction, w.lean)) }), &read);
		std::string const what = "version 3 toward " + std::to_string(w.direction) + ", leaning " + std::to_string(w.lean);

		if (w.real)
		{
			Check(took && read.modules.size() == 1 && read.kept.empty() && read.newer.empty() && read.modules[0].intensity == 500 &&
				read.modules[0].windDirection == w.direction && read.modules[0].windLean == w.lean, what + ": read as it is");
		}
		else
		{
			Check(took && read.modules.empty() && read.kept.size() == 1 && Has(read.kept, "rains it straight down") && read.newer.size() == 1 &&
				read.newer[0].index == 4 && read.newer[0].name == "e_room", what + ": AvPx rains it straight down: kept unread, its module left as it is, in words");
		}
	}

	// the wrong size for version 3, and version 3 cut to version 2's size
	Bytes v3Long = RainV3(4, "e_room", 500, 90, 15);

	AddInt(&v3Long, 0);
	memcpy(v3Long.data() + 8, "\x64\x00\x00\x00", 4);   // its size: 100
	Bytes v3Short = RainV3(4, "e_room", 500, 90, 15);

	v3Short.resize(88);
	memcpy(v3Short.data() + 8, "\x58\x00\x00\x00", 4);   // its size: 88, a version 3 with no room for its wind
	Check(host::RainModules_FromImage(Level({ Chunk("AVPXDATA", Join({ v3Long })) }), &read) && read.modules.empty() && Has(read.kept, "where version 3 is 96"),
		"a version 3 of 100 bytes: the wrong size, kept");
	Check(host::RainModules_FromImage(Level({ Chunk("AVPXDATA", Join({ v3Short })) }), &read) && read.modules.empty() && Has(read.kept, "where version 3 is 96"),
		"a version 3 of version 2's 88 bytes: the wrong size, kept");

	// WRITTEN BACK AS READ, NO BYTE CHANGED: a version 2 rain (no wind of its own), a version 3 rain, and a version 3 whose wind AvPx rains straight down
	Bytes const both = Level({ Header(), Object(), Chunk("AVPXDATA", Join({ water, RainV2(4, "e_room", 500), RainV3(6, "g_room", 730, 270, 30),
		RainV3(8, "h_room", 244, 400, 10) })) });
	Bytes out;
	std::string why;

	Check(host::RainModules_FromImage(both, &read) && read.modules.size() == 2 && read.newer.size() == 1 && host::RainModules_ToImage(both, read.modules, &out, &why) ==
		host::RainResult::Done && out == both, "version 2, version 3 and a held-back version 3 written back as read: not a byte changed (version 2 stays version 2)");

	// WHAT IS WRITTEN: a room given a wind is version 3, 96 bytes; the same room with none is version 2, 88, as it always was
	Bytes const level = Level({ Header(), Object(), Chunk("AVPXDATA", Join({ water, Rain(2, "c_room") })) });
	host::RainModule m;

	m.index = 2;
	m.name = "c_room";
	m.intensity = 730;
	m.windDirection = 270;
	m.windLean = 30;

	host::AvpxBlock block;
	Bytes field(64, 0);

	memcpy(field.data(), "c_room", 6);
	Check(host::RainModules_ToImage(level, { m }, &out, &why) == host::RainResult::Done && host::AvpxData_FromImage(out, &block) && block.records.size() == 2 &&
		block.records[0].bytes == water, "the rain given a wind is written, the water kept byte for byte in its place");

	Bytes const r3 = block.records.size() == 2 ? block.records[1].bytes : Bytes();

	Check(r3.size() == host::kRainV3RecordBytes && host::kRainV3RecordBytes == 96 && memcmp(r3.data(), "AVPXRAIN", 8) == 0 && IntAt(r3, 8) == 96 &&
		IntAt(r3, 12) == 3 && IntAt(r3, 16) == 2 && memcmp(r3.data() + 20, field.data(), 64) == 0 && IntAt(r3, 84) == 730 && IntAt(r3, 88) == 270 &&
		IntAt(r3, 92) == 30, "a room given a wind is version 3, 96 bytes: AVPXRAIN, 96, 3, its number, its name, 730, then 270 and 30");

	host::RainModule still = m;

	still.windLean = 0;
	still.windDirection = 45;

	Check(host::RainModules_ToImage(level, { still }, &out, &why) == host::RainResult::Done && host::AvpxData_FromImage(out, &block) &&
		block.records.size() == 2 && block.records[1].bytes.size() == 96 && IntAt(block.records[1].bytes, 12) == 3 && IntAt(block.records[1].bytes, 88) == 45 &&
		IntAt(block.records[1].bytes, 92) == 0, "a lean of 0 is a wind too (straight down): version 3, toward 45, leaning 0");

	host::RainModule none = m;

	none.windDirection = 0;
	none.windLean = host::kRainNoWind;
	Check(host::RainModules_ToImage(level, { none }, &out, &why) == host::RainResult::Done && host::AvpxData_FromImage(out, &block) &&
		block.records.size() == 2 && block.records[1].bytes == RainV2(2, "c_room", 730), "the room with no wind of its own is version 2, 88 bytes, as it always was");

	// NEVER WRITTEN: a wind AvPx would rain straight down, and "no wind" said two ways
	Wind const refused[] = { { 360, 10, false }, { -1, 10, false }, { 90, 31, false }, { 90, -2, false }, { 90, host::kRainNoWind, false } };

	for (Wind const &w : refused)
	{
		host::RainModule bad = m;

		bad.windDirection = w.direction;
		bad.windLean = w.lean;
		Check(!host::RainModule_Usable(bad) && host::RainModules_ToImage(level, { bad }, &out, &why) == host::RainResult::NotUsable,
			"a wind toward " + std::to_string(w.direction) + ", leaning " + std::to_string(w.lean) + " is never written");
	}

	// THE PICK ASKED A WIND (RainModules_Pick on RainAsk, Frost's ask of 12-01): a room read from version 3 ticked again as it is changes nothing; the same
	// intensity with another wind is a change; no wind asked takes its wind away (version 2 again); Remove Flag takes the room's rain, its wind with it
	host::RainRead windRead;
	std::map<int32_t, std::string> const live = { { 74, "base1b" } };
	host::RainModule base;
	host::RainAsk same;

	base.index = 74;
	base.name = "base1b";
	same.intensity = 100000;
	same.windDirection = 135;
	same.windLean = 30;
	Check(host::RainModules_FromImage(Level({ Header(), Chunk("AVPXDATA", RainV3(74, "base1b", 100000, 135, 30)) }), &windRead) && windRead.modules.size() == 1,
		"his StrandedWeather's base1b, version 3 at 1000 toward 135 leaning 30, is read");

	size_t changed = 99, left = 99;
	std::vector<host::RainModule> after = host::RainModules_Pick(windRead, live, { base }, true, same, &changed, &left);

	Check(changed == 0 && left == 0 && after.size() == 1 && after[0].windDirection == 135 && after[0].windLean == 30, "ticked again as it is: nothing changes");

	host::RainAsk turned = same;

	turned.windDirection = 90;
	after = host::RainModules_Pick(windRead, live, { base }, true, turned, &changed, &left);
	Check(changed == 1 && after.size() == 1 && after[0].intensity == 100000 && after[0].windDirection == 90 && after[0].windLean == 30,
		"the same intensity with another wind: a change, the wind as asked");

	host::RainAsk calm = same;

	calm.windDirection = 0;
	calm.windLean = host::kRainNoWind;
	after = host::RainModules_Pick(windRead, live, { base }, true, calm, &changed, &left);
	Check(changed == 1 && after.size() == 1 && after[0].windLean == host::kRainNoWind && after[0].windDirection == 0, "no wind asked: its wind taken away, AvPx's own drift");
	after = host::RainModules_Pick(windRead, live, { base }, false, same, &changed, &left);
	Check(changed == 1 && after.empty(), "Remove Flag: its rain goes, its wind with it");

	// THE WIND AS TYPED (the window): both empty is no wind of its own; else whole degrees, digits only, 0 to 359 and 0 to 30
	struct Typed
	{
		char const *direction, *lean;
		int32_t readDirection, readLean;   // readLean -2: refused
	};
	Typed const typed[] = { { "", "", 0, host::kRainNoWind }, { "90", "15", 90, 15 }, { "0", "0", 0, 0 }, { "359", "30", 359, 30 }, { "007", "05", 7, 5 },
		{ "360", "10", 0, -2 }, { "90", "31", 0, -2 }, { "90", "", 0, -2 }, { "", "15", 0, -2 }, { "-1", "5", 0, -2 }, { "90", "-5", 0, -2 }, { "9 0", "5", 0, -2 },
		{ "90.5", "5", 0, -2 }, { "90", "1,5", 0, -2 }, { "0090", "5", 0, -2 }, { "abc", "1", 0, -2 }, { " 90", "5", 0, -2 }, { "90", "5 ", 0, -2 } };

	for (Typed const &t : typed)
	{
		int32_t direction = 123, lean = 123;
		bool const took = host::RainWind_Read(t.direction, t.lean, &direction, &lean);
		std::string const what = std::string("\"") + t.direction + "\", \"" + t.lean + "\" ";

		Check(t.readLean == -2 ? !took : (took && direction == t.readDirection && lean == t.readLean),
			what + (t.readLean == -2 ? "is refused" : "reads as " + std::to_string(t.readDirection) + ", " + std::to_string(t.readLean)));
	}

	Check(host::RainWind_Words(0, host::kRainNoWind) == "AvPx's own drift" && host::RainWind_Words(45, 0) == "straight down" &&
		host::RainWind_Words(90, 15) == "toward 90 degrees, leaning 15", "its words: AvPx's own drift, straight down, toward 90 degrees, leaning 15");
}

// THE RECORD THE GAME TAKES, AND THE WIND GIVEN ONLY TO IT (Frost's NIT 1 on acce9e99, Bishop's order 12-01: "make it change the record the game reads (the
// first), and leave the other as it is, with words"). AvPx takes, for each number, the first record in file order that passes every check, its name its
// module's included (Frost, from the pin 0a1d3b49: projload.cpp TakeRain keeps a number in earlier only once its record passed them all); a version 3 whose
// wind AvPx rains straight down is such a record (held back by the editor), a version 4 isn't. Two records for one module are hand-made or hostile (Tao 3).
// Added 2026-12-01 by Melanikus (Vasquez)
static void TheRecordTheGameTakes()
{
	printf("THE RECORD THE GAME TAKES, and Wind on every rain room... given only to it\n");

	std::map<int32_t, std::string> const live = { { 2, "c_room" }, { 8, "h_room" }, { 9, "i_room" } };
	Bytes const held = RainV3(8, "h_room", 244, 400, 10), second = RainV2(8, "h_room", 500), other = RainV2(2, "c_room", 244);
	host::RainRead read;
	size_t changed = 99, rooms = 99, left = 99;

	// A. HELD-BACK FIRST: the game takes the held-back version 3 (straight down); the version 2 after it is one it never reads
	Bytes const heldFirst = Level({ Header(), Object(), Chunk("AVPXDATA", Join({ held, second, other })) });

	Check(host::RainModules_FromImage(heldFirst, &read) && read.modules.size() == 2 && read.newer.size() == 1 && read.asAvPx.size() == 3,
		"a held-back version 3 for h_room, then a version 2 for it, then c_room's: two read, one held back, three AvPx keeps");

	std::vector<host::RainAsAvPx> taken = host::RainModules_Taken(read, live);

	Check(taken.size() == 2 && taken[0].module.index == 8 && taken[0].heldBack && taken[0].module.windDirection == 0 && taken[0].module.windLean == 0 &&
		taken[0].module.intensity == 244 && taken[1].module.index == 2 && !taken[1].heldBack,
		"the game takes h_room's held-back record (as it rains it: straight down, 2.44) and c_room's; h_room's version 2 is never read");

	std::vector<host::RainModule> after = host::RainModules_Wind(read, live, 90, 15, &changed, &rooms, &left);
	bool hKept = false, cWindy = false;

	for (host::RainModule const &m : after)
	{
		hKept = hKept || (m.index == 8 && m.windLean == host::kRainNoWind && m.intensity == 500);
		cWindy = cWindy || (m.index == 2 && m.windDirection == 90 && m.windLean == 15);
	}

	Check(changed == 1 && rooms == 1 && left == 1 && hKept && cWindy, "the wind to every rain room: c_room's changed (1 of 1), h_room left as it is (1), its "
		"version 2 not changed, as the game never reads it (" + std::to_string(changed) + " of " + std::to_string(rooms) + ", " + std::to_string(left) + " left)");

	Bytes out;
	std::string why;

	Check(host::RainModules_ToImage(heldFirst, after, &out, &why) == host::RainResult::Done && std::search(out.begin(), out.end(), held.begin(), held.end()) != out.end() &&
		std::search(out.begin(), out.end(), second.begin(), second.end()) != out.end(), "written: h_room's held-back record and its version 2, both byte for byte as they were");

	// B. VERSION 2 FIRST: the game takes it; the held-back record after it is the one it never reads, and stays as it is
	Bytes const readFirst = Level({ Header(), Object(), Chunk("AVPXDATA", Join({ second, held, other })) });

	Check(host::RainModules_FromImage(readFirst, &read), "a version 2 for h_room, then a held-back version 3 for it, then c_room's: read");
	taken = host::RainModules_Taken(read, live);
	Check(taken.size() == 2 && taken[0].module.index == 8 && !taken[0].heldBack && taken[0].module.intensity == 500, "the game takes h_room's version 2, the first");
	after = host::RainModules_Wind(read, live, 90, 15, &changed, &rooms, &left);
	Check(changed == 2 && rooms == 2 && left == 0, "the wind to every rain room: both rooms changed (2 of 2), none left (" + std::to_string(changed) + " of " +
		std::to_string(rooms) + ", " + std::to_string(left) + " left)");

	// C. A NAME THAT ISN'T ITS MODULE'S FIRST: the game leaves that record out and takes the next of its number (Frost: only a record that passed every
	// check counts as its number's)
	Bytes const staleHeld = Level({ Header(), Object(), Chunk("AVPXDATA", Join({ RainV3(8, "old_room", 244, 400, 10), second })) });

	Check(host::RainModules_FromImage(staleHeld, &read), "a held-back version 3 naming old_room for number 8, then h_room's version 2: read");
	taken = host::RainModules_Taken(read, live);
	Check(taken.size() == 1 && !taken[0].heldBack && taken[0].module.name == "h_room", "the game takes h_room's version 2: the stale name is left out");
	after = host::RainModules_Wind(read, live, 90, 15, &changed, &rooms, &left);
	Check(changed == 1 && rooms == 1 && left == 0, "the wind: h_room changed, none left");

	Bytes const staleRead = Level({ Header(), Object(), Chunk("AVPXDATA", Join({ RainV2(8, "old_room", 500), held })) });

	Check(host::RainModules_FromImage(staleRead, &read), "a version 2 naming old_room for number 8, then h_room's held-back version 3: read");
	taken = host::RainModules_Taken(read, live);
	Check(taken.size() == 1 && taken[0].heldBack && taken[0].module.name == "h_room", "the game takes h_room's held-back record: the stale version 2 is left out");
	after = host::RainModules_Wind(read, live, 90, 15, &changed, &rooms, &left);
	Check(changed == 0 && rooms == 0 && left == 1, "the wind: nothing changed, h_room left as it is (1)");

	// D. TWO RECORDS THE EDITOR DOESN'T READ FOR ONE ROOM: one room left as it is, not two
	Check(host::RainModules_FromImage(Level({ Header(), Object(), Chunk("AVPXDATA", Join({ RainV4(9, "i_room"), RainV3(9, "i_room", 244, 400, 10) })) }), &read) &&
		read.newer.size() == 2, "a version 4 and a held-back version 3, both for i_room: two the editor doesn't read");
	after = host::RainModules_Wind(read, live, 90, 15, &changed, &rooms, &left);
	Check(changed == 0 && rooms == 0 && left == 1, "the wind: nothing changed, one room left as it is, counted once (" + std::to_string(left) + ")");
	taken = host::RainModules_Taken(read, live);
	Check(taken.size() == 1 && taken[0].heldBack, "the game takes the held-back version 3, not the version 4 before it (AvPx refuses that: newer than it reads)");

	// E. A VERSION 4 ALONE: AvPx refuses it, so that room rains nothing in the game; the editor leaves it as it is, counted
	Check(host::RainModules_FromImage(Level({ Header(), Object(), Chunk("AVPXDATA", RainV4(9, "i_room")) }), &read) && read.asAvPx.empty(),
		"a version 4 alone: no record AvPx keeps");
	Check(host::RainModules_Taken(read, live).empty(), "so the game takes none");
	after = host::RainModules_Wind(read, live, 90, 15, &changed, &rooms, &left);
	Check(changed == 0 && rooms == 0 && left == 1, "the wind: nothing changed, i_room left as it is (1)");
}

// AVPXWATR VERSION 2 (added 2026-12-04 for the AvP port): see the heading
static void TheWaterVersion2()
{
	printf("AVPXWATR VERSION 2\n");

	Bytes const rainA = Rain(2, "c_room");
	char const *const name = "Envrnmts\\Testbase\\water.RIM";
	Bytes const v1 = Chunk("AVPXWATR", WaterBody(1, -1000, 2000, 3000, 6000, 1500, 0, name));
	Bytes const v2 = Chunk("AVPXWATR", WaterBodyV2(10, 20, 30, 40, 50, 64, "", 2, 250, 150, 50, 200));
	Bytes const level = Level({ Header(), Object(), Chunk("AVPXDATA", Join({ v1, rainA, v2 })) });
	host::WaterRead read;
	Bytes made;
	std::string why;

	Check(v2.size() == host::kWaterRecordBytesV2 && host::kWaterRecordBytesV2 == 188, "AVPXWATR version 2 is 188 bytes: version 1's 172, then four numbers");

	// A: a version 1 and a version 2 in one level: both read, each with its own four; written back byte for byte, each in its own version
	Check(host::WaterSurfaces_FromImage(level, &read) && read.surfaces.size() == 2 && read.kept.size() == 1, "a version 1 and a version 2 surface: both read");

	if (read.surfaces.size() == 2)
	{
		host::WaterSurface const &a = read.surfaces[0], &b = read.surfaces[1];

		Check(a.quadSize == 0 && a.rippleSpread == 0 && a.rippleFade == 0 && a.swellSpeed == 0 && !a.version2, "the version 1 surface: its four are 0, version 1");
		Check(b.xMin == 10 && b.zMax == 40 && b.y == 50 && b.textureRepeat == 64 && b.stockWater == 2 && b.texture.empty() && b.quadSize == 250 &&
			b.rippleSpread == 150 && b.rippleFade == 50 && b.swellSpeed == 200 && b.version2, "the version 2 surface: version 1's numbers, then its four, as written");
	}

	Check(host::WaterSurfaces_ToImage(level, read.surfaces, &made, &why) == host::WaterResult::Done && made == level,
		"writing back what was read changes no byte (version 1 stays version 1, version 2 stays version 2)");

	// B: a version 2 whose four are 0 is written back as version 2 (no byte changes), and one put back to version 1 by the window is version 1 again
	Bytes const v2zero = Chunk("AVPXWATR", WaterBodyV2(10, 20, 30, 40, 50, 64, "", 2, 0, 0, 0, 0));
	Bytes const zeroLevel = Level({ Header(), Chunk("AVPXDATA", v2zero) });

	Check(host::WaterSurfaces_FromImage(zeroLevel, &read) && read.surfaces.size() == 1 && read.surfaces[0].version2 && read.surfaces[0].quadSize == 0,
		"a version 2 with its four at 0 is read, as version 2");
	Check(host::WaterSurfaces_ToImage(zeroLevel, read.surfaces, &made, &why) == host::WaterResult::Done && made == zeroLevel,
		"and written back as version 2, byte for byte");

	if (read.surfaces.size() == 1)
	{
		host::WaterSurface stock = read.surfaces[0];

		stock.version2 = false;
		Check(host::WaterSurfaces_ToImage(zeroLevel, { stock }, &made, &why) == host::WaterResult::Done &&
			made == Level({ Header(), Chunk("AVPXDATA", Chunk("AVPXWATR", WaterBody(1, 10, 20, 30, 40, 50, 64, "", 2))) }),
			"its four at 0 and no longer version 2: written as version 1, the bytes an AvPx from before version 2 draws");
	}

	// C: the window's edit: a version 1 surface given four numbers is written as version 2; a surface with its four at 0 is version 1, as before
	host::WaterSurface set = Surface(10, 20, 30, 40, 50, 64, "t");
	Bytes const plain = Level({ Header(), Object() });

	Check(host::WaterSurfaces_ToImage(plain, { set }, &made, &why) == host::WaterResult::Done &&
		made == Level({ Header(), Object(), Chunk("AVPXDATA", Chunk("AVPXWATR", WaterBody(1, 10, 20, 30, 40, 50, 64, "t"))) }),
		"a surface whose four are 0 is written as version 1");
	set.quadSize = 1000;
	Check(host::WaterSurfaces_ToImage(plain, { set }, &made, &why) == host::WaterResult::Done &&
		made == Level({ Header(), Object(), Chunk("AVPXDATA", Chunk("AVPXWATR", WaterBodyV2(10, 20, 30, 40, 50, 64, "t", 0, 1000, 0, 0, 0))) }),
		"one of the four set (a quad size of 1000): written as version 2, the rest 0");
	set.quadSize = 0;
	set.swellSpeed = 25;
	Check(host::WaterSurfaces_ToImage(plain, { set }, &made, &why) == host::WaterResult::Done &&
		made == Level({ Header(), Object(), Chunk("AVPXDATA", Chunk("AVPXWATR", WaterBodyV2(10, 20, 30, 40, 50, 64, "t", 0, 0, 0, 0, 25))) }),
		"the last of the four set alone (a swell speed of 25): version 2");

	// D: numbers past AvPx's bounds: AvPx holds them and draws the surface, so the editor reads it too, keeps each number as it is and writes it back so
	Bytes const wild = Chunk("AVPXWATR", WaterBodyV2(0, 0, 10, 10, 0, 0, "t", 0, 50, 1000, -5, 2147483647));
	Bytes const wildLevel = Level({ Header(), Chunk("AVPXDATA", Join({ rainA, wild })) });

	Check(host::WaterSurfaces_FromImage(wildLevel, &read) && read.surfaces.size() == 1 && read.surfaces[0].quadSize == 50 &&
		read.surfaces[0].rippleSpread == 1000 && read.surfaces[0].rippleFade == -5 && read.surfaces[0].swellSpeed == 2147483647,
		"numbers past AvPx's bounds (50, 1000, -5, 2^31 - 1): read as a surface, each as the record holds it");
	Check(host::WaterSurfaces_ToImage(wildLevel, read.surfaces, &made, &why) == host::WaterResult::Done && made == wildLevel, "and written back byte for byte");

	host::WaterSurface held = Surface(0, 0, 10, 10, 0, 0, "t");

	held.quadSize = 50;
	held.swellSpeed = -1;
	Check(host::WaterSurface_Usable(held), "such numbers never make a surface one AvPx leaves out");

	// E: version 2 records that are no surface: kept as they are, in their places, with words; written back as they were
	Bytes const short2 = Chunk("AVPXWATR", WaterBody(2, 0, 0, 10, 10, 0, 0, "t"));
	Bytes const long2 = Chunk("AVPXWATR", Join({ WaterBodyV2(0, 0, 10, 10, 0, 0, "t", 0, 0, 0, 0, 0), Bytes(4, 0) }));
	Bytes const nameless2 = Chunk("AVPXWATR", WaterBodyV2(0, 0, 10, 10, 0, 0, "", 0, 250, 0, 0, 0));
	Bytes const flat2 = Chunk("AVPXWATR", WaterBodyV2(10, 0, 10, 10, 0, 0, "t", 0, 250, 0, 0, 0));
	Bytes three = v2, breaking = v2;

	three[12] = 3;
	breaking[14] = 1;   // the version's high 16 bits, its breaking number (THE RECORDS' FUTURE, 2026-12-05): 1, so the version reads 65538

	struct Bad
	{
		char const *what;
		Bytes record;
		char const *words;
	};

	Bad const bad[] =
	{
		{ "a version 2 of version 1's size", short2, "172 bytes, where version 2 is 188" },
		{ "a version 2 four bytes too long", long2, "192 bytes, where version 2 is 188" },
		{ "a version 3 of version 2's size", three, "188 bytes, where version 3 is 224" },
		{ "a version 2 with breaking number 1", breaking, "version 65538 is newer than this editor reads (6)" },
		{ "a version 2 with no name and no stock picture", nameless2, "its texture name is empty" },
		{ "a version 2 whose x min is not below its x max", flat2, "is no surface AvPx draws" },
	};

	for (Bad const &b : bad)
	{
		Bytes const withBad = Level({ Header(), Chunk("AVPXDATA", Join({ rainA, b.record, v1 })) });
		bool const ok = host::WaterSurfaces_FromImage(withBad, &read) && read.surfaces.size() == 1 && Has(read.kept, b.words) && Has(read.kept, "kept as it is");

		Check(ok, std::string(b.what) + ": kept as it is, in words (\"" + (read.kept.size() > 1 ? read.kept[1] : std::string()) + "\")");
		Check(host::WaterSurfaces_ToImage(withBad, read.surfaces, &made, &why) == host::WaterResult::Done && made == withBad,
			std::string(b.what) + ": written back as it was, in its place");
	}
}

// AVPXWATR VERSION 3 (added 2026-12-04 for the AvP port): version 2's 188 bytes, then the height, then 8 reserved numbers (2026-12-05). Read with them,
// written back byte for byte; a surface given a height is written as version 3, its reserved numbers 0, and one at stock's height (0) as version 2 or 1:
// the oldest version that holds what it uses
static void TheWaterVersion3()
{
	printf("AVPXWATR VERSION 3: THE HEIGHT, THE RESERVED NUMBERS\n");

	Bytes v3body = WaterBodyV2(10, 20, 30, 40, 50, 64, "", 2, 250, 150, 50, 200);

	v3body[0] = 3;   // its version, the body's first number
	AddInt(&v3body, 300);

	Bytes oddBody = v3body;   // the same, its reserved numbers 1 to 8 (no editor writes them: one from a newer one, read and kept as it is)

	for (int32_t i = 0; i < 8; i++)
	{
		AddInt(&v3body, 0);
		AddInt(&oddBody, i + 1);
	}

	Bytes const v3 = Chunk("AVPXWATR", v3body);
	Bytes const level = Level({ Header(), Chunk("AVPXDATA", v3) });
	host::WaterRead read;
	Bytes made;
	std::string why;

	Check(v3.size() == host::kWaterRecordBytesV3 && host::kWaterRecordBytesV3 == 224,
		"AVPXWATR version 3 is 224 bytes: version 2's 188, then the height, then 8 reserved numbers");

	Bytes const odd = Level({ Header(), Chunk("AVPXDATA", Chunk("AVPXWATR", oddBody)) });

	Check(host::WaterSurfaces_FromImage(odd, &read) && read.surfaces.size() == 1 && read.surfaces[0].height == 300 && read.kept.empty(),
		"a version 3 whose reserved numbers aren't 0: read as a surface, its height 300");
	Check(host::WaterSurfaces_ToImage(odd, read.surfaces, &made, &why) == host::WaterResult::Done && made == odd,
		"and written back byte for byte: its reserved numbers kept as read");
	Check(host::WaterSurfaces_FromImage(level, &read) && read.surfaces.size() == 1 && read.surfaces[0].height == 300 && read.surfaces[0].version3 &&
		read.surfaces[0].quadSize == 250 && read.surfaces[0].swellSpeed == 200, "a version 3 surface: version 2's four, then its height 300, as written");
	Check(host::WaterSurfaces_ToImage(level, read.surfaces, &made, &why) == host::WaterResult::Done && made == level, "written back byte for byte, as version 3");

	host::WaterSurface set = Surface(10, 20, 30, 40, 50, 64, "t");
	Bytes const plain = Level({ Header(), Object() });
	Bytes setBody = WaterBodyV2(10, 20, 30, 40, 50, 64, "t", 0, 0, 0, 0, 0);

	setBody[0] = 3;
	AddInt(&setBody, 25);
	setBody.insert(setBody.end(), 32, 0);   // its 8 reserved numbers, 0
	set.height = 25;
	Check(host::WaterSurfaces_ToImage(plain, { set }, &made, &why) == host::WaterResult::Done &&
		made == Level({ Header(), Object(), Chunk("AVPXDATA", Chunk("AVPXWATR", setBody)) }), "a version 1 surface given a height of 25: written as version 3, its reserved numbers 0");
	set.height = 0;
	Check(host::WaterSurfaces_ToImage(plain, { set }, &made, &why) == host::WaterResult::Done &&
		made == Level({ Header(), Object(), Chunk("AVPXDATA", Chunk("AVPXWATR", WaterBody(1, 10, 20, 30, 40, 50, 64, "t"))) }),
		"its height back at 0 (stock's): version 1 again, the bytes an AvPx from before version 2 draws");
	set.rippleSpread = 150;
	Check(host::WaterSurfaces_ToImage(plain, { set }, &made, &why) == host::WaterResult::Done &&
		made == Level({ Header(), Object(), Chunk("AVPXDATA", Chunk("AVPXWATR", WaterBodyV2(10, 20, 30, 40, 50, 64, "t", 0, 0, 150, 0, 0))) }),
		"THE OLDEST VERSION (2026-12-05): its spread at 150% and its height stock's: version 2, 188 bytes, the version an AvPx from before version 3 draws");

	// THE TEST EDITOR'S VERSION 3 (2026-12-04): 192 bytes, its height and no reserved numbers. A level saved with it keeps its water: read with its height,
	// and written as today's 224 bytes, its reserved numbers 0
	Bytes earlyBody = WaterBodyV2(10, 20, 30, 40, 50, 64, "", 2, 250, 150, 50, 200);

	earlyBody[0] = 3;
	AddInt(&earlyBody, 300);

	Bytes const early = Level({ Header(), Chunk("AVPXDATA", Chunk("AVPXWATR", earlyBody)) });

	Check(host::WaterSurfaces_FromImage(early, &read) && read.surfaces.size() == 1 && read.kept.empty() && read.surfaces[0].height == 300 &&
		read.surfaces[0].quadSize == 250 && read.surfaces[0].rippleSpread == 150 && read.surfaces[0].swellSpeed == 200,
		"the 2026-12-04 test editor's version 3 (192 bytes): read, its four and its height 300 as it saved them");
	Check(host::WaterSurfaces_ToImage(early, read.surfaces, &made, &why) == host::WaterResult::Done && made == level,
		"and written as today's version 3, 224 bytes, its reserved numbers 0: the same water");

	Bytes const long3 = Chunk("AVPXWATR", Join({ v3body, Bytes(4, 0) }));

	Check(host::WaterSurfaces_FromImage(Level({ Header(), Chunk("AVPXDATA", long3) }), &read) && read.surfaces.empty() &&
		Has(read.kept, "228 bytes, where version 3 is 224"), "a version 3 four bytes too long: kept as it is, in words");
}

// AVPXWATR LAYOUT 6 (added 2026-12-05 for the AvP port): the wind, the colour and the view distance, read and written at the game's own places (avpx_data_rules.h,
// kWaterWindDirectionAt to kWaterViewDistanceAt), the record 232 bytes; the colour in use by the game's own rule (WaterColour_InUse) and kept the way the editor
// writes it (WaterColour_Kept); a surface at the defaults still written as the oldest layout that holds the rest
static void TheWaterLayout6()
{
	printf("AVPXWATR LAYOUT 6: THE WIND, THE COLOUR, THE VIEW\n");

	// layout 6 as AvPx reads it: version 2's 188 bytes and its four, then the height 300, the floor 900, the sharpness 200 and the ring edge 40, then the
	// wind toward 135 at strength 45 with its sea's size 500, the colour (SET, its picture and the tint), the tint 0x00102030, its amount 60 and the view 9000.
	// Each of those numbers is one of its own, so two numbers in each other's place can't pass
	Bytes body = WaterBodyV2(10, 20, 30, 40, 50, 64, "", 2, 250, 150, 50, 200);

	body[0] = 6;   // its version, the body's first number

	for (int32_t const v : { 300, 900, 200, 40, 135, 45, 500, 8 | 1 | 4, 0x00102030, 60, 9000 })
	{
		AddInt(&body, v);
	}

	Bytes const l6 = Chunk("AVPXWATR", body);
	Bytes const level = Level({ Header(), Chunk("AVPXDATA", l6) });
	host::WaterRead read;
	Bytes made;
	std::string why;

	Check(l6.size() == host::kWaterRecordBytesL6 && host::kWaterRecordBytesL6 == 232 && (size_t)AvPxRules::kWaterBodyBytesL6 + 12 == host::kWaterRecordBytesL6,
		"AVPXWATR layout 6 is 232 bytes: layout 5's 224, then the tint's amount and the view distance; the game's 220-byte body and its 12-byte heading");

	// Each number where the game reads it (avpx_data_rules.h, kWaterFloorAt to kWaterViewDistanceAt: places in the body, after the record's 12-byte
	// heading). The bytes above are laid out by hand, in the order this editor reads and writes them; this ties that order to the game's own, so
	// two fields swapped in the editor and in this test alike can't pass (added 2026-12-06 for the AvP port, from a review)
	struct GamePlace
	{
		int at;
		int32_t value;
		char const *name;
	};

	GamePlace const places[] = { { AvPxRules::kWaterFloorAt, 900, "floor_depth" }, { AvPxRules::kWaterSharpnessAt, 200, "sharpness" },
		{ AvPxRules::kWaterRingEdgeAt, 40, "ring_edge" }, { AvPxRules::kWaterWindDirectionAt, 135, "wind_direction" },
		{ AvPxRules::kWaterWindStrengthAt, 45, "wind_strength" }, { AvPxRules::kWaterWindSizeAt, 500, "wind_size" },
		{ AvPxRules::kWaterColourFlagsAt, 8 | 1 | 4, "colour_flags" }, { AvPxRules::kWaterTintColourAt, 0x00102030, "tint_colour" },
		{ AvPxRules::kWaterTintAmountAt, 60, "tint_amount" }, { AvPxRules::kWaterViewDistanceAt, 9000, "view_distance" } };
	size_t const heading = host::kWaterRecordBytesL6 - (size_t)AvPxRules::kWaterBodyBytesL6;

	Check(heading == 12, "the record's heading is 12 bytes, its name and its size, before the body the game's places count in");

	for (GamePlace const &place : places)
	{
		Check(host::WaterIntAt(l6, heading + (size_t)place.at) == place.value, std::string(place.name) + " where the game reads it, byte " +
			std::to_string(heading + (size_t)place.at) + " of the record");
	}

	Check((size_t)AvPxRules::kWaterViewDistanceAt + 4 == (size_t)AvPxRules::kWaterBodyBytesL6, "and the view distance is the body's last number");
	Check(host::kWaterVersion == 6, "the newest this editor reads and writes is layout 6");
	Check(host::WaterSurfaces_FromImage(level, &read) && read.surfaces.size() == 1 && read.kept.empty(), "a layout 6 surface: read");

	host::WaterSurface const s = read.surfaces.empty() ? host::WaterSurface() : read.surfaces[0];

	Check(s.quadSize == 250 && s.height == 300 && s.floorDepth == 900 && s.sharpness == 200 && s.ringEdge == 40, "the fields before it as written");
	Check(s.windDirection == 135 && s.windStrength == 45 && s.windSize == 500 && s.colourFlags == (8 | 1 | 4) && s.tintColour == 0x00102030 && s.tintAmount == 60 &&
		s.viewDistance == 9000 && s.version6, "its wind toward 135 at 45, sea size 500; its colour 13, tint 0x00102030 at 60; its view 9000");

	bool reservedZero = true;

	for (size_t i = 0; i < host::kWaterReservedInts; i++)
	{
		reservedZero = reservedZero && s.reserved[i] == 0;
	}

	Check(reservedZero, "every reserved number taken by a field: none left reserved");
	Check(host::WaterSurfaces_ToImage(level, read.surfaces, &made, &why) == host::WaterResult::Done && made == level, "written back byte for byte, as layout 6");

	host::WaterColour const inUse = host::WaterColour_InUse(s.colourFlags, s.tintColour, s.tintAmount);

	Check(inUse.picture && !inUse.behind && inUse.tint && inUse.red == 0x10 && inUse.green == 0x20 && inUse.blue == 0x30 && inUse.amount == 60,
		"its colour in use: its picture and the tint, not what is behind it; the tint 16 32 48 at 60%");

	// A SURFACE GIVEN ONLY A WIND: layout 6, every other number 0; back at 0, version 1 again
	host::WaterSurface set = Surface(10, 20, 30, 40, 50, 64, "t");
	Bytes const plain = Level({ Header(), Object() });
	Bytes setBody = WaterBodyV2(10, 20, 30, 40, 50, 64, "t", 0, 0, 0, 0, 0);

	setBody[0] = 6;

	for (int32_t const v : { 0, 0, 0, 0, 90, 50, 0, 0, 0, 0, 0 })
	{
		AddInt(&setBody, v);
	}

	set.windDirection = 90;
	set.windStrength = 50;
	Check(host::WaterSurface_WrittenVersion(set) == 6 && host::WaterSurfaces_ToImage(plain, { set }, &made, &why) == host::WaterResult::Done &&
		made == Level({ Header(), Object(), Chunk("AVPXDATA", Chunk("AVPXWATR", setBody)) }), "a version 1 surface given a wind toward 90 at 50: layout 6, 232 bytes, the rest 0");
	set.windDirection = 0;
	set.windStrength = 0;
	set.viewDistance = 9000;
	Check(host::WaterSurface_WrittenVersion(set) == 6, "a view distance alone: layout 6");
	set.viewDistance = 0;
	set.tintAmount = 1;
	Check(host::WaterSurface_WrittenVersion(set) == 6, "a tint amount alone (the 8 bytes layout 6 adds): layout 6");
	set.tintAmount = 0;
	Check(host::WaterSurface_WrittenVersion(set) == 1 && host::WaterSurfaces_ToImage(plain, { set }, &made, &why) == host::WaterResult::Done &&
		made == Level({ Header(), Object(), Chunk("AVPXDATA", Chunk("AVPXWATR", WaterBody(1, 10, 20, 30, 40, 50, 64, "t"))) }),
		"all of them back at 0: version 1 again, the bytes an AvPx from before version 2 draws");
	set.sharpness = 200;
	Check(host::WaterSurface_WrittenVersion(set) == 5, "THE OLDEST LAYOUT: a sharpness and no layout 6 number: still layout 5");

	// THE COLOUR IN USE, by the game's rule (its unit test's cases: avpx_data_rules_test.cpp, AVPXWATR LAYOUT 6)
	host::WaterColour const stock;
	auto const same = [](host::WaterColour const &c, bool picture, bool behind, bool tint, int32_t red, int32_t green, int32_t blue, int32_t amount)
	{
		return c.picture == picture && c.behind == behind && c.tint == tint && c.red == red && c.green == green && c.blue == blue && c.amount == amount;
	};

	Check(same(stock, true, true, true, 120, 170, 255, 15), "the defaults: all three, the tint 120 170 255 at 15%");
	Check(host::WaterColour_Same(host::WaterColour_InUse(0, 0x7F000000, 999), stock), "0: the defaults, its tint and amount not read");
	Check(host::WaterColour_Same(host::WaterColour_InUse(7, 0x00102030, 40), stock), "the three without SET: can't be real, the defaults");
	Check(host::WaterColour_Same(host::WaterColour_InUse(INT32_MIN, 0, 0), stock), "INT_MIN, no SET: the defaults");
	Check(same(host::WaterColour_InUse(8, 0, 0), false, false, false, 0, 0, 0, 0), "SET alone: the light alone, the tint black at 0% as written");
	Check(same(host::WaterColour_InUse(8 | 16 | 1, 0x00102030, 40), true, false, false, 16, 32, 48, 40), "a box past SET: left out");
	Check(same(host::WaterColour_InUse(-1, 0x00102030, 40), true, true, true, 16, 32, 48, 40), "every bit: SET and all three, the rest left out");
	Check(same(host::WaterColour_InUse(15, 0x01102030, 40), true, true, true, 120, 170, 255, 40), "a tint with a top byte: the default tint, its amount read");
	Check(host::WaterColour_InUse(15, 0, 101).amount == 100 && host::WaterColour_InUse(15, 0, -1).amount == 0 && host::WaterColour_InUse(15, 0, INT32_MAX).amount == 100,
		"an amount past 0 to 100: held at the bound");

	// THE COLOUR KEPT, the way the editor writes it: SET always with its boxes, or three 0s for the defaults
	int32_t flags = -1, tint = -1, amount = -1;
	host::WaterColour lightAlone;

	lightAlone.picture = lightAlone.behind = lightAlone.tint = false;
	host::WaterColour_Kept(stock, &flags, &tint, &amount);
	Check(flags == 0 && tint == 0 && amount == 0, "the defaults kept as three 0s, so the oldest layout that holds the rest is written");
	host::WaterColour_Kept(lightAlone, &flags, &tint, &amount);
	Check(flags == 8 && tint == (120 << 16 | 170 << 8 | 255) && amount == 15, "all three unticked: SET alone (never 0, which would read as the defaults)");
	Check(host::WaterColour_Same(host::WaterColour_InUse(flags, tint, amount), lightAlone), "and read back as the light alone");

	host::WaterColour wild;

	wild.red = 300;
	wild.green = -5;
	wild.blue = 7;
	wild.amount = 101;
	host::WaterColour_Kept(wild, &flags, &tint, &amount);
	Check(flags == 15 && tint == (255 << 16 | 0 << 8 | 7) && amount == 100, "a colour past its bounds (Tao 3): each number held, red 255, green 0, the amount 100%");

	// THE WRONG SIZE: kept as it is, in words
	Bytes const long6 = Chunk("AVPXWATR", Join({ body, Bytes(4, 0) }));
	Bytes short6body = body;

	short6body.resize(body.size() - 8);   // layout 5's size, its last 8 bytes missing

	Check(host::WaterSurfaces_FromImage(Level({ Header(), Chunk("AVPXDATA", long6) }), &read) && read.surfaces.empty() &&
		Has(read.kept, "236 bytes, where version 6 is 232"), "a layout 6 four bytes too long: kept as it is, in words");
	Check(host::WaterSurfaces_FromImage(Level({ Header(), Chunk("AVPXDATA", Chunk("AVPXWATR", short6body)) }), &read) && read.surfaces.empty() &&
		Has(read.kept, "224 bytes, where version 6 is 232"), "a layout 6 at layout 5's 224 bytes: kept as it is, in words");
}

// EVERY NUMBER IS READ INSIDE ITS RECORD (added 2026-12-06 for the AvP port, Tao 3): host::WaterIntAt gives 0 where the record has no four bytes. The record
// here is cut from 16 bytes to 6, and a cut keeps the cut bytes (0x7F each) in the record's memory past its end, so a read that went past the end would find
// them there and not 0. The empty record is last: read past its end, there is no memory at all
static void TheBoundedRead()
{
	printf("EVERY NUMBER IS READ INSIDE ITS RECORD\n");

	std::vector<char> record(16, (char)0x7F);

	record[0] = 1;
	record[1] = 0;
	record[2] = 0;
	record[3] = 0;
	record[4] = 2;
	record[5] = 0;
	record.resize(6);

	Check(host::WaterIntAt(record, 0) == 1, "the first four bytes: read");
	Check(host::WaterIntAt(record, 2) == 0x20000, "the last four bytes, to the record's end: read");
	Check(host::WaterIntAt(record, 3) == 0, "four bytes from one before the end, one of them past it: 0");
	Check(host::WaterIntAt(record, 6) == 0, "four bytes from the end: 0");

	// the two reads below go to no memory at all if the bound is ever lost: what is said so far is put out first, so a crash there doesn't lose it
	fflush(stdout);
	Check(host::WaterIntAt(record, (size_t)-1) == 0, "from the largest place a size holds, where adding 4 would wrap round: 0");

	std::vector<char> const empty;

	Check(host::WaterIntAt(empty, 0) == 0, "an empty record: 0");
}

// ONE RECORD PER KIND (AvP #401, AVP_OpenInteng #150; added 2026-12-08). A level holds one record of each kind that has items (AVPXWATR, AVPXRAIN,
// AVPXFALL, AVPXRIDE), each item today's record's body as it is (the game's avpx_data_rules.h, ONE RECORD PER KIND). The editor reads both forms: a
// packed record opens as its items, each the very record it was, in its place; its save writes each kind packed, at the place of its first item
// (AvpxData_ToImagePacked), and every other write keeps each kind's form (AvpxData_ToImage), so a block written back unchanged is byte for byte. A record of another kind (AVPXSUNS, AVPXSYST) is never packed; a packed record it can't read
// whole is kept as it is; a kind with no items has no record; and a level past the 32 MB the game's loader takes is refused, in words
static Bytes BodyOf(Bytes const &record)
{
	return Bytes(record.begin() + 12, record.end());
}

// The packed record of these whole records, by the game's own PackKind, its body padded with zeros to a whole number of 4-byte words
static Bytes Packed(char const *kind, std::vector<Bytes> const &records)
{
	std::vector<std::vector<char> > bodies;

	for (Bytes const &record : records)
	{
		bodies.push_back(BodyOf(record));
	}

	std::vector<char> body;
	std::string why;

	if (!AvPxRules::PackKind(bodies, &body, &why))
	{
		return Bytes();
	}

	body.resize((body.size() + 3) / 4 * 4, 0);
	return Chunk(kind, body);
}

static bool Holds(host::AvpxBlock const &block, std::vector<Bytes> const &records)
{
	if (block.records.size() != records.size())
	{
		return false;
	}

	for (size_t i = 0; i < records.size(); i++)
	{
		if (block.records[i].bytes != records[i])
		{
			return false;
		}
	}

	return true;
}

static void TheOneRecordPerKind()
{
	Bytes const rainA = Rain(3, "ROOM A");
	Bytes const rainB = Rain(9, "ROOM B");
	Bytes const water = GoodWater();
	Bytes const sun = Chunk("AVPXSUNS", Bytes(16, 1));
	Bytes const system = Chunk("AVPXSYST", Bytes(24, 2));

	// opened: a packed record's items, each the record it was, in its place
	Bytes const packedLevel = Level({ Header(), Object(), Chunk("AVPXDATA", Join({ Packed("AVPXRAIN", { rainA, rainB }), sun })) });
	host::AvpxBlock opened;

	Check(host::AvpxData_FromImage(packedLevel, &opened) && Holds(opened, { rainA, rainB, sun }),
		"a packed AVPXRAIN opens as its two rooms, each the very record it was, before the record after it");

	// written: each kind packed at its first item's place; AVPXSUNS and AVPXSYST as they were
	Bytes const perItem = Level({ Header(), Object(), Chunk("AVPXDATA", Join({ rainA, water, sun, rainB, system })) });
	host::AvpxBlock items;
	Bytes made;
	std::string why;

	host::AvpxData_FromImage(perItem, &items);
	Bytes kept;

	Check(host::AvpxData_ToImage(perItem, items.records, &kept, &why) == host::AvpxDataResult::Done && kept == perItem,
		"an ordinary write keeps a per-item level per-item: written back unchanged, byte for byte");

	Check(host::AvpxData_ToImagePacked(perItem, items.records, &made, &why) == host::AvpxDataResult::Done &&
		made == Level({ Header(), Object(), Chunk("AVPXDATA", Join({ Packed("AVPXRAIN", { rainA, rainB }), Packed("AVPXWATR", { water }), sun, system })) }),
		"the save's write: one AVPXRAIN with both rooms at the first room's place, one AVPXWATR, the AVPXSUNS and AVPXSYST as they were");

	host::AvpxBlock again;

	Check(host::AvpxData_FromImage(made, &again) && Holds(again, { rainA, rainB, water, sun, system }),
		"opened again: the same rooms, water, sun and system, each byte for byte");

	Bytes twice;

	Check(host::AvpxData_ToImage(made, again.records, &twice, &why) == host::AvpxDataResult::Done && twice == made,
		"a packed level written back by an ordinary write from what it opened as: the same level, byte for byte (its form kept)");

	// a kind with no items has no record
	std::vector<host::AvpxRecord> noRain;

	for (host::AvpxRecord const &record : items.records)
	{
		if (record.kind != "AVPXRAIN")
		{
			noRain.push_back(record);
		}
	}

	Bytes dry;

	Check(host::AvpxData_ToImagePacked(perItem, noRain, &dry, &why) == host::AvpxDataResult::Done &&
		dry == Level({ Header(), Object(), Chunk("AVPXDATA", Join({ Packed("AVPXWATR", { water }), sun, system })) }),
		"a kind with no items left has no record at all");

	// a packed record the editor can't read whole (an item of a form it doesn't know) is kept as it is, and not opened
	Bytes oddBody;
	Bytes const item = BodyOf(rainA);

	AddInt(&oddBody, AvPxRules::kPackedVersion);
	AddInt(&oddBody, 1);
	oddBody.push_back((char)(item.size() & 0xff));
	oddBody.push_back((char)((item.size() >> 8) & 0xff));
	oddBody.push_back((char)9);
	oddBody.insert(oddBody.end(), item.begin(), item.end());
	oddBody.resize((oddBody.size() + 3) / 4 * 4, 0);

	Bytes const odd = Chunk("AVPXRAIN", oddBody);
	Bytes const oddLevel = Level({ Header(), Chunk("AVPXDATA", Join({ odd, rainB })) });
	host::AvpxBlock oddOpened;
	Bytes oddMade;

	Check(host::AvpxData_FromImage(oddLevel, &oddOpened) && Holds(oddOpened, { odd, rainB }),
		"a packed record with an item of a form the editor doesn't know opens whole, as it is, not as its items");
	Check(host::AvpxData_ToImagePacked(oddLevel, oddOpened.records, &oddMade, &why) == host::AvpxDataResult::Done &&
		oddMade == Level({ Header(), Chunk("AVPXDATA", Join({ odd, Packed("AVPXRAIN", { rainB }) })) }),
		"written: that record kept byte for byte in its place, the rooms the editor reads packed beside it");

	// past the 32 MB the game's loader takes (OpenLevelFile's MostUnpackedBytes): refused, in words, nothing made
	Bytes const big = Chunk("RBOBJECT", Bytes((size_t)(32u << 20), 0));
	Bytes const bigLevel = Level({ Header(), big });
	Bytes bigMade;

	Check(host::AvpxData_ToImage(bigLevel, { host::AvpxData_Record("AVPXRAIN", BodyOf(rainA)) }, &bigMade, &why) == host::AvpxDataResult::TooBig &&
		bigMade.empty() && why.find("32 MB") != std::string::npos, "a level past the loader's 32 MB is refused, in words naming it, and nothing made");
}

// THE VIEW'S KEY (avpx_data.h AvpxData_ViewKey; editor_screen_keys.cpp ShowTheWorkingBytes keeps the view's level when only its sky changed)
static bool SameKey(Bytes const &one, Bytes const &other)
{
	unsigned char a[32], b[32];

	return host::AvpxData_ViewKey(one, a) && host::AvpxData_ViewKey(other, b) && memcmp(a, b, sizeof(a)) == 0;
}

static bool OtherKey(Bytes const &one, Bytes const &other)
{
	unsigned char a[32], b[32];

	return host::AvpxData_ViewKey(one, a) && host::AvpxData_ViewKey(other, b) && memcmp(a, b, sizeof(a)) != 0;
}

static void TheViewKey()
{
	Bytes const rainA = Rain(3, "ROOM A");
	Bytes const rainB = Rain(9, "ROOM B");
	Bytes const water = GoodWater();
	Bytes const otherWater = Chunk("AVPXWATR", WaterBody(1, -1000, 2000, 3000, 6000, 1400, 0, "Envrnmts\\Testbase\\water.RIM"));
	Bytes const sun = Chunk("AVPXSUNS", Bytes(16, 1));
	Bytes const otherSun = Chunk("AVPXSUNS", Bytes(16, 5));
	Bytes const system = Chunk("AVPXSYST", Bytes(24, 2));
	Bytes const otherSystem = Chunk("AVPXSYST", Bytes(32, 7));
	Bytes const level = Level({ Header(), Object(), Chunk("AVPXDATA", Join({ rainA, water, sun, system })) });

	// the sky alone changed: the same key
	Check(SameKey(level, Level({ Header(), Object(), Chunk("AVPXDATA", Join({ rainA, water, otherSun, otherSystem })) })),
		"the sun and the star system changed, nothing else: the same key");
	Check(SameKey(Level({ Header(), Object(), Chunk("AVPXDATA", Join({ rainA, water })) }), level),
		"a sun and a star system added where there were none: the same key");
	Check(SameKey(Level({ Header(), Object() }), Level({ Header(), Object(), Chunk("AVPXDATA", system) })),
		"a level with no AvPx block, and the same level with only a star system: the same key");
	Check(SameKey(level, Level({ Header(), Object(), Chunk("AVPXDATA", Join({ sun, rainA, system, water })) })),
		"the sky's records in other places of the block: the same key");

	// anything else changed: another key
	Check(OtherKey(level, Level({ Header(), Object(), Chunk("AVPXDATA", Join({ rainA, otherWater, sun, system })) })),
		"the water 100 lower: another key (the view loads the level whole: the game makes the water's edges only as it loads)");
	Check(OtherKey(level, Level({ Header(), Object(), Chunk("AVPXDATA", Join({ rainB, water, sun, system })) })), "the rain in another room: another key");
	Check(SameKey(level, Level({ Header(), Object(), Chunk("AVPXDATA", Join({ rainA, water, sun })) })), "the star system taken out: the same key");
	Check(OtherKey(level, Level({ Header(), Chunk("RBOBJECT", Bytes(16, 'p')), Chunk("AVPXDATA", Join({ rainA, water, sun, system })) })),
		"an object outside the block changed: another key");
	Check(OtherKey(level, Level({ Header(), Object(), Object(), Chunk("AVPXDATA", Join({ rainA, water, sun, system })) })), "an object added: another key");

	// packed as a save writes it, or per item: the same key
	Check(SameKey(Level({ Header(), Object(), Chunk("AVPXDATA", Join({ rainA, rainB, water, system })) }),
		Level({ Header(), Object(), Chunk("AVPXDATA", Join({ Packed("AVPXRAIN", { rainA, rainB }), Packed("AVPXWATR", { water }), otherSystem })) })),
		"per item, and packed by a save with another star system: the same key");

	// THE CONTROL: the key is the loader's SHA-256 of the level without its sky, as the save writes it
	Bytes const withoutSky = Level({ Header(), Object(), Chunk("AVPXDATA", Join({ Packed("AVPXRAIN", { rainA }), Packed("AVPXWATR", { water }) })) });
	unsigned char key[32], sum[32];
	Sha256Stream stream;

	Sha256_Start(&stream);
	Sha256_Add(&stream, withoutSky.data(), withoutSky.size());
	Sha256_Finish(&stream, sum);
	Check(host::AvpxData_ViewKey(level, key) && memcmp(key, sum, sizeof(key)) == 0,
		"the key is the SHA-256 of the level without its sun and star system, each other kind packed");

	// no key: the view is loaded whole
	Check(!host::AvpxData_ViewKey(Level({ Header(), Chunk("AVPXDATA", rainA), Chunk("AVPXDATA", system) }), key), "two AVPXDATA: no key");
	Check(!host::AvpxData_ViewKey(Level({ Header(), Chunk("AVPXDATA", Join({ water, Bytes(8, 'x') })) }), key), "a damaged block: no key");
	Check(!host::AvpxData_ViewKey(Bytes(40, 'x'), key), "bytes that are no level: no key");
	Check(!host::AvpxData_ViewKey(Bytes(), key), "no bytes at all: no key");
}

int main()
{
	TheBlock();
	TheBoundedRead();
	TheWater();
	TheWaterVersion2();
	TheWaterVersion3();
	TheWaterLayout6();
	TheRain();
	TheRainsWind();
	TheWind();
	TheRecordTheGameTakes();
	TheOneRecordPerKind();
	TheViewKey();

	printf("%d checks, %d failed: %s\n", checks, checksFailed, checksFailed == 0 ? "passed" : "FAILED");
	return checksFailed == 0 ? 0 : 1;
}
