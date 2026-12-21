// The test for openinteng/engine/level/avpx_cage.h (Set Parent's storage cube, the editor's half). Written 2026-12-08 for AVP_OpenInteng.
//
// It makes small levels in memory (REBINFF2: a scale, a module, a track object, a child, a placed sound, a generator, AVPXDATA with a packed AVPXPRNT, as
// the game's own walk reads them) and checks Cage_Put and Cage_Take on them: no link changes nothing; a link makes one cage, its module linking to nothing,
// its box clear of the level and within +-1,000,000 game units, the child in it, nothing else changed; a second Put changes nothing (a caged file saved
// untouched is the same bytes); Take puts the child back where the game puts it; Put after Take gives the caged bytes again; the refusals a-d in words;
// a hostile caged file (two cages, a cage that links, a cage past the limit) never trusted. The parent's pose at its track's start comes from a stand-in
// here (the editor passes the game's own track code). Added 2026-12-11: a level whose largest object or shape number leaves none for the cage is refused,
// and a name the refusal says is said with its printable letters only.

#include <math.h>
#include <stdio.h>
#include <string.h>

#include <string>
#include <vector>

#include "avpx_cage.h"
#include "chunk_shape.hpp"     // Shape_Header_Chunk::Max_File_Id_Num: the highest shape number the game's loader takes

static int checks = 0;
static int checksFailed = 0;

static void Check(bool good, std::string const &what)
{
	checks++;
	checksFailed += good ? 0 : 1;
	printf("  %s  %s\n", good ? "ok" : "FAILED", what.c_str());
}

// The same, with the words the call gave, read only once every argument is worked out (C++ leaves their order open, so words joined into what could
// be the call before's)
static void Check(bool good, std::string const &what, std::string const *words)
{
	Check(good, what + ": " + *words);
}

static void AddU32(std::vector<char> *b, uint32_t v) { b->insert(b->end(), reinterpret_cast<char *>(&v), reinterpret_cast<char *>(&v) + 4); }
static void AddI32(std::vector<char> *b, int32_t v) { AddU32(b, (uint32_t)v); }
static void AddF32(std::vector<char> *b, float v) { uint32_t u; memcpy(&u, &v, 4); AddU32(b, u); }

static std::vector<char> Chunk(char const *id, std::vector<char> const &body)
{
	std::vector<char> c(id, id + 8);

	AddU32(&c, (uint32_t)(12 + body.size()));
	c.insert(c.end(), body.begin(), body.end());
	return c;
}

static std::vector<char> Join(std::vector<std::vector<char> > const &parts)
{
	std::vector<char> all;

	for (std::vector<char> const &p : parts)
	{
		all.insert(all.end(), p.begin(), p.end());
	}

	return all;
}

static std::vector<char> Name(std::string const &name, size_t width)
{
	std::vector<char> n(name.begin(), name.end());

	n.resize(width, 0);
	return n;
}

// OBJHEAD1: flags, 16 bytes of lock user, place, quaternion, index, version, shape id, the name (NUL, then padded to 4)
static std::vector<char> Head(uint32_t flags, int32_t const at[3], float const quat[4], int32_t index, int32_t shape, std::string const &name)
{
	std::vector<char> b;

	AddU32(&b, flags);
	b.resize(b.size() + 16, 0);

	for (int i = 0; i < 3; i++) AddI32(&b, at[i]);
	for (int i = 0; i < 4; i++) AddF32(&b, quat[i]);

	AddI32(&b, index);
	AddI32(&b, 0);
	AddI32(&b, shape);
	b.insert(b.end(), name.begin(), name.end());
	b.push_back(0);

	while (b.size() % 4) b.push_back(0);

	return Chunk("OBJHEAD1", b);
}

// a shape: SHPHEAD1 with its file id at +20 and its extents at +36 (max x, min x, max y, min y, max z, min z), 80 bytes
static std::vector<char> Shape(int32_t id, int32_t half)
{
	std::vector<char> h(80, 0);
	int32_t const ext[6] = { half, -half, half, -half, half, -half };

	memcpy(h.data() + 20, &id, 4);
	memcpy(h.data() + 36, ext, sizeof(ext));
	return Chunk("REBSHAPE", Chunk("SHPHEAD1", h));
}

// the same shape with its SHPHEAD1 cut to `bytes` (a crafted level's; the game's own are 68 or more: version at +60, count of users at +64)
static std::vector<char> ShortShape(int32_t id, int32_t half, size_t bytes)
{
	std::vector<char> h(bytes, 0);
	int32_t const ext[6] = { half, -half, half, -half, half, -half };

	memcpy(h.data() + 20, &id, 4);
	memcpy(h.data() + 36, ext, sizeof(ext));
	return Chunk("REBSHAPE", Chunk("SHPHEAD1", h));
}

static float const kNoTurn[4] = { 0.0f, 0.0f, 0.0f, 1.0f };

static std::vector<char> Module(std::string const &name, int32_t index, int32_t shape, int32_t const at[3], bool links)
{
	std::vector<char> data = links ? Join({ Chunk("ADJMDLEP", std::vector<char>(8, 0)), Chunk("VMDARRAY", std::vector<char>(8, 0)), Chunk("MODACOUS", std::vector<char>(4, 0)) })
	                               : Chunk("MODACOUS", std::vector<char>(4, 0));

	return Chunk("RBOBJECT", Join({ Chunk("MODULEDT", data), Head(0x200, at, kNoTurn, index, shape, name) }));
}

static std::vector<char> Placed(std::string const &name, int32_t index, int32_t const at[3], float const quat[4], bool track)
{
	std::vector<char> parts = Head(0x400, at, quat, index, 0, name);

	if (track)
	{
		parts = Join({ parts, Chunk("OBJTRAK2", std::vector<char>(8, 0)) });
	}

	return Chunk("RBOBJECT", parts);
}

// one AVPXPRNT item, version 1, 168 bytes
static std::vector<char> LinkBody(int32_t child, std::string const &childName, int32_t parent, std::string const &parentName, int32_t const place[3])
{
	std::vector<char> b;

	AddI32(&b, 1);
	AddI32(&b, child);
	std::vector<char> n = Name(childName, 64);
	b.insert(b.end(), n.begin(), n.end());
	AddI32(&b, parent);
	n = Name(parentName, 64);
	b.insert(b.end(), n.begin(), n.end());
	for (int i = 0; i < 3; i++) AddI32(&b, place[i]);
	for (int i = 0; i < 4; i++) AddF32(&b, kNoTurn[i]);

	return b;
}

static std::vector<char> Packed(std::vector<std::vector<char> > const &items)
{
	std::vector<char> b;

	AddI32(&b, (1 << 16) | 1);
	AddI32(&b, (int32_t)items.size());

	for (std::vector<char> const &item : items)
	{
		b.push_back((char)(item.size() & 255));
		b.push_back((char)(item.size() >> 8));
		b.push_back(1);
		b.insert(b.end(), item.begin(), item.end());
	}

	while (b.size() % 4) b.push_back(0);

	return Chunk("AVPXPRNT", b);
}

static std::vector<char> Sound(std::string const &name, int32_t const at[3], uint32_t outer)
{
	std::vector<char> b;

	for (int i = 0; i < 3; i++) AddI32(&b, at[i]);
	AddU32(&b, outer / 2);
	AddU32(&b, outer);
	b.resize(40, 0);
	b.insert(b.end(), name.begin(), name.end());
	b.push_back(0);
	b.push_back(0);

	while (b.size() % 4) b.push_back(0);

	return Chunk("SOUNDOB2", b);
}

static std::vector<char> Level(std::vector<std::vector<char> > const &top)
{
	std::vector<char> body = Join(top);
	std::string const heading = "REBINFF2";
	std::vector<char> b(heading.begin(), heading.end());

	AddU32(&b, (uint32_t)(12 + body.size()));
	b.insert(b.end(), body.begin(), body.end());
	return b;
}

static std::vector<char> Environment(double scale, std::vector<std::vector<char> > const &special)
{
	std::vector<char> s(8);

	memcpy(s.data(), &scale, 8);
	return Chunk("REBENVDT", Join({ Chunk("ENVSDSCL", s), Chunk("SPECLOBJ", Join(special)) }));
}

// A place in an image, by object name (OBJHEAD1 +20) or sound name (SOUNDOB2 +0), and how many modules have a name
static size_t Count(std::vector<char> const &b, std::string const &text)
{
	size_t n = 0;

	for (size_t at = 0; at + text.size() <= b.size(); at++)
	{
		n += memcmp(b.data() + at, text.data(), text.size()) == 0 ? 1 : 0;
	}

	return n;
}

// How many chunks named id hold `name`, NUL-ended, at `offset` of their body: an OBJHEAD1's name (+60), a SHPHEAD1's first user (+68)
static int Named(std::vector<char> const &b, char const *id, size_t offset, std::string const &name)
{
	int n = 0;

	for (size_t i = 0; i + 12 + offset + name.size() + 1 <= b.size(); i++)
	{
		n += (memcmp(b.data() + i, id, 8) == 0 && memcmp(b.data() + i + 12 + offset, name.c_str(), name.size() + 1) == 0) ? 1 : 0;
	}

	return n;
}

// The 4-byte number at `from`, lowest byte first as a level file holds it, read a byte at a time (added 2026-12-12 for the AvP port: three numbers
// copied into an array at once, then printed, read to Snyk Code as text that might have no end)
static int32_t CageTestInt32At(std::vector<char> const &b, size_t from)
{
	return (int32_t)((uint32_t)(unsigned char)b[from] | ((uint32_t)(unsigned char)b[from + 1] << 8) | ((uint32_t)(unsigned char)b[from + 2] << 16) |
		((uint32_t)(unsigned char)b[from + 3] << 24));
}

static bool PlaceOf(std::vector<char> const &b, std::string const &name, bool sound, int32_t at[3])
{
	for (size_t i = 0; i + 8 <= b.size(); i++)
	{
		if (!sound && memcmp(b.data() + i, "OBJHEAD1", 8) == 0 && i + 12 + 60 + name.size() < b.size() &&
			memcmp(b.data() + i + 12 + 60, name.c_str(), name.size() + 1) == 0)
		{
			for (int k = 0; k < 3; k++)
			{
				at[k] = CageTestInt32At(b, i + 12 + 20 + 4 * k);
			}

			return true;
		}

		if (sound && memcmp(b.data() + i, "SOUNDOB2", 8) == 0 && i + 12 + 40 + name.size() < b.size() &&
			memcmp(b.data() + i + 12 + 40, name.c_str(), name.size() + 1) == 0)
		{
			for (int k = 0; k < 3; k++)
			{
				at[k] = CageTestInt32At(b, i + 12 + 4 * k);
			}

			return true;
		}
	}

	return false;
}

// A link's stored place and turn, read from the image's AVPXPRNT record (its packed items walked: [length u16][form u8][body]), by the child's name
static bool StoredOf(std::vector<char> const &b, std::string const &child, int32_t place[3], float turn[4])
{
	for (size_t i = 0; i + 20 <= b.size(); i++)
	{
		if (memcmp(b.data() + i, "AVPXPRNT", 8) != 0)
		{
			continue;
		}

		uint32_t size = 0;
		int32_t count = 0;

		memcpy(&size, b.data() + i + 8, 4);
		memcpy(&count, b.data() + i + 16, 4);

		size_t at = i + 20;

		for (int32_t k = 0; k < count && at + 3 <= i + size && i + size <= b.size(); k++)
		{
			size_t const length = (unsigned char)b[at] | ((size_t)(unsigned char)b[at + 1] << 8);
			size_t const body = at + 3;

			if (body + length > i + size || length < 168)
			{
				return false;
			}

			if (memcmp(b.data() + body + 8, child.c_str(), child.size() + 1) == 0)
			{
				memcpy(place, b.data() + body + 140, 12);
				memcpy(turn, b.data() + body + 152, 16);
				return true;
			}

			at = body + length;
		}
	}

	return false;
}

// The parent's pose at its track's start, a stand-in for the game's track code: the parent's file place given here, and a turn of none or of 90 degrees
// about y (the game's 16.16 matrix)
static int32_t gPosePlace[3] = { 0, 0, 0 };
static bool gPoseTurned = false;

static bool Pose(uint8_t const *, size_t, int32_t place[3], int32_t matrix[9])
{
	int32_t const none[9] = { 65536, 0, 0, 0, 65536, 0, 0, 0, 65536 };
	int32_t const yaw[9] = { 0, 0, -65536, 0, 65536, 0, 65536, 0, 0 };

	memcpy(place, gPosePlace, 12);
	memcpy(matrix, gPoseTurned ? yaw : none, 36);
	return true;
}

int main()
{
	setvbuf(stdout, nullptr, _IONBF, 0);   // every line out at once, so a crash still shows how far it got

	using host::CageResult;

	int32_t const roomAt[3] = { 0, 0, 0 };
	int32_t const trolleyAt[3] = { 1000, 0, 2000 };
	int32_t const screenAt[3] = { 1000, -1500, 3000 };
	int32_t const offset[3] = { 0, -1500, 1000 };   // the screen's place from the trolley
	int32_t const soundAt[3] = { 500, 0, 500 };
	int32_t const soundOffset[3] = { -500, 0, -1500 };

	auto make = [&](std::vector<std::vector<char> > const &extraTop, std::vector<std::vector<char> > const &links, uint32_t soundRange,
	                std::vector<std::vector<char> > const &extraSpecial)
	{
		std::vector<std::vector<char> > special = { Sound("hum", soundAt, soundRange) };

		special.insert(special.end(), extraSpecial.begin(), extraSpecial.end());

		std::vector<std::vector<char> > top = { Environment(0.8, special), Shape(5, 20000), Module("ROOM", 1, 5, roomAt, true),
		                                         Placed("TROLLEY", 2, trolleyAt, kNoTurn, true), Placed("SCREEN", 3, screenAt, kNoTurn, false) };

		top.insert(top.end(), extraTop.begin(), extraTop.end());

		if (!links.empty())
		{
			top.push_back(Chunk("AVPXDATA", Packed(links)));
		}

		return Level(top);
	};

	std::vector<char> const screenLink = LinkBody(3, "SCREEN", 2, "TROLLEY", offset);
	std::vector<char> const soundLink = LinkBody(-1, "hum", 2, "TROLLEY", soundOffset);

	// 1. NO LINK: nothing changes, both ways
	{
		std::vector<char> const plain = make({}, {}, 1000, {});
		std::vector<char> out = { 'x' };
		std::string why;

		Check(host::Cage_Put(plain, &out, &why) == CageResult::Unchanged && out.size() == 1, "a level with no link: Put changes nothing and copies nothing");
		Check(host::Cage_Take(plain, Pose, &out, &why) == CageResult::Unchanged && out.size() == 1, "and Take changes nothing");
	}

	// 1b. THE ONE RULE FOR EVERY LIST, COUNT AND PICK (Cage_IsName): exactly the cube's name, as an object's fixed array holds it
	{
		char const exact[16] = { 'A', 'V', 'P', 'X', 'C', 'A', 'G', 'E' };   // a 0 ends it, the rest of the array is 0
		char const noEnd[8] = { 'A', 'V', 'P', 'X', 'C', 'A', 'G', 'E' };    // the name fills the array: the array's end ends it
		char const longer[16] = { 'A', 'V', 'P', 'X', 'C', 'A', 'G', 'E', '2' };
		char const shorter[16] = { 'A', 'V', 'P', 'X', 'C', 'A', 'G' };
		char const lower[16] = { 'a', 'v', 'p', 'x', 'c', 'a', 'g', 'e' };

		Check(host::Cage_IsName(exact, sizeof(exact)), "AVPXCAGE is the storage cube");
		Check(host::Cage_IsName(noEnd, sizeof(noEnd)), "...also when the name fills its array (no 0 to read past)");
		Check(!host::Cage_IsName(longer, sizeof(longer)) && !host::Cage_IsName(shorter, sizeof(shorter)) && !host::Cage_IsName(lower, sizeof(lower)), "a longer, a shorter and a lower-case name are a room's names");
		Check(!host::Cage_IsName(nullptr, 16) && !host::Cage_IsName(exact, 0) && !host::Cage_IsName(exact, 7), "no name, no room to read, or an array cut short: not the cube");
	}

	// 2. A LINK: one cage, linking to nothing, its box clear of the level and within the limit, the child in it, its turn kept
	std::vector<char> const linked = make({}, { screenLink, soundLink }, 1000, {});
	std::vector<char> caged;
	std::string why;

	Check(host::Cage_Put(linked, &caged, &why) == CageResult::Changed && why.empty(), "a level with links: Put cages it", &why);
	Check(Named(caged, "OBJHEAD1", 60, "AVPXCAGE") == 1, "one AVPXCAGE module is added");
	Check(Named(caged, "SHPHEAD1", 68, "AVPXCAGE") == 1, "its shape lists the cage as the one object that uses it, as the editor's own save would");
	Check(Count(caged, "ADJMDLEP") == 1 && Count(caged, "VMDARRAY") == 1, "its MODULEDT holds no ADJMDLEP and no VMDARRAY (only the level's own module has them)");

	uint32_t fileSize = 0;

	if (caged.size() >= 12)
	{
		memcpy(&fileSize, caged.data() + 8, 4);
	}

	Check(fileSize == caged.size(), "the file's own size is its length");

	int32_t cageAt[3] = {}, screenNow[3] = {}, soundNow[3] = {};

	PlaceOf(caged, "AVPXCAGE", false, cageAt);
	PlaceOf(caged, "SCREEN", false, screenNow);
	PlaceOf(caged, "hum", true, soundNow);

	bool inBox = true, soundIn = true, within = true;

	for (int i = 0; i < 3; i++)
	{
		inBox = inBox && screenNow[i] >= cageAt[i] - 20000 && screenNow[i] <= cageAt[i] + 20000;
		soundIn = soundIn && soundNow[i] >= cageAt[i] - 20000 && soundNow[i] <= cageAt[i] + 20000;
		within = within && fabs((cageAt[i] + 20000) * 0.8) < 1000000.0 && fabs((cageAt[i] - 20000) * 0.8) < 1000000.0;
	}

	Check(inBox && soundIn, "the screen and the placed sound are inside the cage's box");
	Check(within, "the cage's box is within 1,000,000 game units on every axis");
	Check(cageAt[1] - 20000 >= 20000 + (int32_t)(100000 / 0.8), "the cage is 100 m (game units) clear of the level's box, below it (+y first)");

	// 3. A SECOND PUT changes nothing: a caged file saved untouched is the same bytes
	{
		std::vector<char> again;

		Check(host::Cage_Put(caged, &again, &why) == CageResult::Unchanged, "Put on a caged level changes nothing", &why);
	}

	// 4. TAKE puts the child where the game puts it, and PUT after TAKE gives the caged bytes again
	{
		gPosePlace[0] = trolleyAt[0]; gPosePlace[1] = trolleyAt[1]; gPosePlace[2] = trolleyAt[2];
		gPoseTurned = false;

		std::vector<char> taken, recaged;
		int32_t back[3] = {}, soundBack[3] = {};

		Check(host::Cage_Take(caged, Pose, &taken, &why) == CageResult::Changed, "Take on the caged level changes it");
		PlaceOf(taken, "SCREEN", false, back);
		PlaceOf(taken, "hum", true, soundBack);
		Check(back[0] == screenAt[0] && back[1] == screenAt[1] && back[2] == screenAt[2], "the screen is back at the trolley's start plus its offset, exactly");
		Check(soundBack[0] == soundAt[0] && soundBack[1] == soundAt[1] && soundBack[2] == soundAt[2], "and the placed sound too");
		Check(host::Cage_Put(taken, &recaged, &why) == CageResult::Changed && recaged == caged, "Put after Take gives the caged bytes again, byte for byte");
	}

	// 5. A TURNED PARENT: the stored place turned by its pose's turn
	{
		gPoseTurned = true;

		std::vector<char> taken;
		int32_t back[3] = {};

		host::Cage_Take(caged, Pose, &taken, &why);
		PlaceOf(taken, "SCREEN", false, back);
		// the game's RotateVector with a turn of 90 degrees about y: (x, y, z) to (z, y, -x)
		Check(back[0] == trolleyAt[0] + offset[2] && back[1] == trolleyAt[1] + offset[1] && back[2] == trolleyAt[2] - offset[0],
		      "under a turned parent the screen comes back at the stored place turned by the parent's turn (" + std::to_string(back[0]) + " " + std::to_string(back[1]) + " " +
		      std::to_string(back[2]) + ")");
		gPoseTurned = false;
	}

	// 6. THE REFUSALS, each in words, nothing given
	{
		std::vector<char> out = { 'x' };

		// a. a level too wide for a cage: its module reaches past the limit on every side
		std::vector<char> const wide = Level({ Environment(0.8, {}), Shape(5, 1200000), Module("ROOM", 1, 5, roomAt, true), Placed("TROLLEY", 2, trolleyAt, kNoTurn, true),
		                                       Placed("SCREEN", 3, screenAt, kNoTurn, false), Chunk("AVPXDATA", Packed({ screenLink })) });

		Check(host::Cage_Put(wide, &out, &why) == CageResult::Refused && why.find("reaches too far") != std::string::npos && out.size() == 1, "a. too wide", &why);

		// b. something that follows nothing inside the cage
		// (the cage is made where the first Put made it, the same every time, so an object placed there is inside it)
		Check(host::Cage_Put(make({ Placed("STRAY", 9, cageAt, kNoTurn, false) }, { screenLink, soundLink }, 1000, {}), &out, &why) == CageResult::Refused &&
		      why.find("follows nothing") != std::string::npos, "b. an object that follows nothing inside the cage's box", &why);

		// b. a generator inside it
		std::vector<char> gen;

		for (int i = 0; i < 3; i++) AddI32(&gen, cageAt[i]);
		gen.resize(28, 0);
		Check(host::Cage_Put(make({}, { screenLink, soundLink }, 1000, { Chunk("AVPGENER", gen) }), &out, &why) == CageResult::Refused &&
		      why.find("generator") != std::string::npos, "b. a generator inside the cage's box", &why);

		// c. a caged sound whose range reaches the level
		Check(host::Cage_Put(make({}, { screenLink, soundLink }, 400000000u, {}), &out, &why) == CageResult::Refused && why.find("would be heard") != std::string::npos,
		      "c. a sound heard from the cage", &why);
	}

	// 7. A HOSTILE CAGED FILE (Tao 3), never trusted
	{
		std::vector<char> out = { 'x' };
		int32_t const farPlace[3] = { 0, 1300000, 0 };   // not `far`, a macro of the game headers this test reads (chunk_shape.hpp)

		std::vector<char> const two = make({ Shape(6, 1000), Module("AVPXCAGE", 7, 6, cageAt, false), Module("AVPXCAGE", 8, 6, cageAt, false) }, { screenLink }, 1000, {});
		Check(host::Cage_Put(two, &out, &why) == CageResult::Refused && why.find("two AVPXCAGE") != std::string::npos, "two AVPXCAGE modules, Put", &why);
		Check(host::Cage_Take(two, Pose, &out, &why) == CageResult::Refused && out.size() == 1, "and Take leaves the file as it is", &why);

		std::vector<char> const linking = make({ Shape(6, 1000), Module("AVPXCAGE", 7, 6, cageAt, true) }, { screenLink }, 1000, {});
		Check(host::Cage_Put(linking, &out, &why) == CageResult::Refused && why.find("links to other modules") != std::string::npos, "an AVPXCAGE that links", &why);
		Check(host::Cage_Take(linking, Pose, &out, &why) == CageResult::Refused && out.size() == 1, "and Take trusts nothing in it");

		std::vector<char> const tooFar = make({ Shape(6, 1000), Module("AVPXCAGE", 7, 6, farPlace, false) }, { screenLink }, 1000, {});
		Check(host::Cage_Put(tooFar, &out, &why) == CageResult::Refused && why.find("past 1,000,000") != std::string::npos, "an AVPXCAGE past the limit", &why);

		// a link whose child is outside the cage in a caged file: Take leaves it where it is
		std::vector<char> outside = caged;
		std::vector<char> taken;
		int32_t back[3] = {};

		for (size_t i = 0; i + 8 <= outside.size(); i++)
		{
			if (i + 12 + 60 + 7 <= outside.size() && memcmp(outside.data() + i, "OBJHEAD1", 8) == 0 && memcmp(outside.data() + i + 12 + 60, "SCREEN", 7) == 0)
			{
				memcpy(outside.data() + i + 12 + 20, screenAt, 12);
			}
		}

		gPoseTurned = false;
		host::Cage_Take(outside, Pose, &taken, &why);
		PlaceOf(taken.empty() ? outside : taken, "SCREEN", false, back);
		Check(back[0] == screenAt[0] && back[1] == screenAt[1] && back[2] == screenAt[2], "a linked child outside the cage stays where the file has it");
	}

	// 8. THE MODULE THE CAGE IS COPIED FROM (added 2026-12-09, the review's MUST: a crafted level's short heading was copied past its end). Each part the
	// cage copies must be whole: one OBJHEAD1, one MODULEDT that reads, a shape with one SHPHEAD1 of 68 bytes or more. A module that isn't is never
	// copied: another one is, or the save is refused in words with nothing written.
	{
		std::vector<char> out = { 'x' };
		int32_t const otherAt[3] = { 60000, 0, 0 };
		std::vector<char> const env = Environment(0.8, { Sound("hum", soundAt, 1000) });
		std::vector<char> const trolley = Placed("TROLLEY", 2, trolleyAt, kNoTurn, true);
		std::vector<char> const screen = Placed("SCREEN", 3, screenAt, kNoTurn, false);
		std::vector<char> const links = Chunk("AVPXDATA", Packed({ screenLink }));

		// a 60-byte SHPHEAD1, the file's last bytes: a copy of 64 would read past the end of the level in memory
		std::vector<char> const atEnd = Level({ env, Module("ROOM", 1, 5, roomAt, true), trolley, screen, links, ShortShape(5, 20000, 60) });
		Check(host::Cage_Put(atEnd, &out, &why) == CageResult::Refused && why.find("storage cube") != std::string::npos && out.size() == 1,
		      "the only module's shape heading is 60 bytes, the file's end: refused in words, nothing given", &why);

		// 63 and 64 bytes, inside the file: short of the count of users at +64
		for (size_t bytes : { (size_t)63, (size_t)64 })
		{
			out = { 'x' };
			std::vector<char> const shortHead = Level({ env, ShortShape(5, 20000, bytes), Module("ROOM", 1, 5, roomAt, true), trolley, screen, links });
			Check(host::Cage_Put(shortHead, &out, &why) == CageResult::Refused && out.size() == 1,
			      "the only module's shape heading is " + std::to_string(bytes) + " bytes: refused, nothing given", &why);
		}

		// a module with a second OBJHEAD1, cut to 20 bytes
		std::vector<char> twoHeads = Module("ROOM", 1, 5, roomAt, true);
		std::vector<char> const shortObjectHead = Chunk("OBJHEAD1", std::vector<char>(20, 0));

		twoHeads.insert(twoHeads.end(), shortObjectHead.begin(), shortObjectHead.end());
		uint32_t const twoSize = (uint32_t)twoHeads.size();

		memcpy(twoHeads.data() + 8, &twoSize, 4);
		out = { 'x' };
		Check(host::Cage_Put(Level({ env, Shape(5, 20000), twoHeads, trolley, screen, links }), &out, &why) == CageResult::Refused && out.size() == 1,
		      "the only module has a second OBJHEAD1, cut short: refused, nothing given", &why);

		// a module whose MODULEDT doesn't read (a chunk in it gives a size past its end)
		std::vector<char> badData = Chunk("ADJMDLEP", std::vector<char>(8, 0));
		uint32_t const tooBig = 4000;

		memcpy(badData.data() + 8, &tooBig, 4);
		out = { 'x' };
		std::vector<char> const unread = Chunk("RBOBJECT", Join({ Chunk("MODULEDT", badData), Head(0x200, roomAt, kNoTurn, 1, 5, "ROOM") }));
		Check(host::Cage_Put(Level({ env, Shape(5, 20000), unread, trolley, screen, links }), &out, &why) == CageResult::Refused && out.size() == 1,
		      "the only module's MODULEDT doesn't read: refused, nothing given", &why);

		// a short one first, a whole one after it: the cage is copied from the whole one (its shape's half size, 3000, is the cage's)
		out.clear();
		std::vector<char> const second = Level({ env, ShortShape(5, 20000, 60), Module("ROOM", 1, 5, roomAt, true), Shape(6, 3000),
		                                        Module("HALL", 4, 6, otherAt, true), trolley, screen, links });
		bool copiedWhole = false;
		CageResult const secondResult = host::Cage_Put(second, &out, &why);

		for (size_t i = 0; i + 12 + 72 <= out.size() && !copiedWhole; i++)
		{
			int32_t maxX = 0;

			if (memcmp(out.data() + i, "SHPHEAD1", 8) == 0 && memcmp(out.data() + i + 12 + 68, "AVPXCAGE", 9) == 0)
			{
				memcpy(&maxX, out.data() + i + 12 + 36, 4);
				copiedWhole = maxX == 3000;
			}
		}

		Check(secondResult == CageResult::Changed && copiedWhole, "a short module first, a whole one after it: the cage is copied from the whole one", &why);
	}

	// 9. A LINK WITH NO PARENT (added 2026-12-09, AvP #430): a pick-up only AvPx shows. Put parks it in the cage like any linked child, and first
	// writes its own place and turn into its link (the game puts it there once); Take puts it back at that place, with no pose; a none child in the
	// cage is linked, so never a stray; a turn the game's rule wouldn't take refuses the save in words
	{
		int32_t const discAt[3] = { 3000, 0, 3000 };
		int32_t const noPlace[3] = { 0, 0, 0 };
		float const turned[4] = { 0.0f, 0.70710677f, 0.0f, 0.70710677f };   // 90 degrees about y
		std::vector<char> const noneLink = LinkBody(6, "WPDISC1", -1, "", noPlace);
		std::vector<char> const noneLevel = make({ Placed("WPDISC1", 6, discAt, turned, false) }, { noneLink }, 1000, {});
		std::vector<char> parked, taken, again, moved;
		int32_t stored[3] = {}, at[3] = {};
		float storedTurn[4] = {};

		Check(host::Cage_Put(noneLevel, &parked, &why) == CageResult::Changed, "a link with no parent: Put cages it", &why);
		Check(StoredOf(parked, "WPDISC1", stored, storedTurn) && stored[0] == 3000 && stored[1] == 0 && stored[2] == 3000,
		      "its link now stores its own place, 3000 0 3000");
		Check(storedTurn[0] == turned[0] && storedTurn[1] == turned[1] && storedTurn[2] == turned[2] && storedTurn[3] == turned[3],
		      "and its own turn, as its OBJHEAD1 holds it");
		Check(PlaceOf(parked, "WPDISC1", false, at) && !(at[0] == 3000 && at[2] == 3000), "and the pick-up itself is parked away from it, in the cage");
		Check(host::Cage_Put(parked, &again, &why) == CageResult::Unchanged, "Put again changes nothing: in the cage it is linked, never a stray", &why);

		Check(host::Cage_Take(parked, Pose, &taken, &why) == CageResult::Changed && PlaceOf(taken, "WPDISC1", false, at) && at[0] == 3000 && at[1] == 0 &&
		      at[2] == 3000, "Take puts it back at its stored place, exactly, with no pose", &why);
		again.clear();
		Check(host::Cage_Put(taken, &again, &why) == CageResult::Changed && again == parked, "Put after Take gives the parked bytes again, byte for byte", &why);

		// moved in the editor: the next Put stores where it is now
		moved = taken;

		for (size_t i = 0; i + 12 + 60 + 8 <= moved.size(); i++)
		{
			if (memcmp(moved.data() + i, "OBJHEAD1", 8) == 0 && memcmp(moved.data() + i + 12 + 60, "WPDISC1", 8) == 0)
			{
				int32_t const there = 4500;

				memcpy(moved.data() + i + 12 + 20, &there, 4);
			}
		}

		again.clear();
		Check(host::Cage_Put(moved, &again, &why) == CageResult::Changed && StoredOf(again, "WPDISC1", stored, storedTurn) && stored[0] == 4500,
		      "moved in the editor to x 4500: the next save stores 4500", &why);

		// a turn the game's rule refuses (its squares add to 0.25): the save is refused in words, nothing given
		float const notATurn[4] = { 0.0f, 0.0f, 0.0f, 0.5f };
		std::vector<char> out = { 'x' };

		Check(host::Cage_Put(make({ Placed("WPDISC1", 6, discAt, notATurn, false) }, { noneLink }, 1000, {}), &out, &why) == CageResult::Refused &&
		      why.find("WPDISC1") != std::string::npos && out.size() == 1, "a pick-up with no parent whose turn isn't a turn: refused in words", &why);
	}

	// 10. THE NUMBERS A NEW CAGE TAKES (added 2026-12-11, the review's MUST): its object number is the level's largest + 1, and its shape's number the
	// level's largest shape number + 1, both read from the file as it is. A file can hold the largest number a 32-bit number holds, 2,147,483,647, and
	// one more than that doesn't exist: the save is refused in words, nothing given, never a cage numbered past it
	{
		int32_t const asideAt[3] = { 2000, 0, 2000 };
		std::vector<char> out = { 'x' };

		Check(host::Cage_Put(make({ Placed("ASIDE", INT32_MAX, asideAt, kNoTurn, false) }, { screenLink, soundLink }, 1000, {}), &out, &why) ==
		      CageResult::Refused && why.find("object number") != std::string::npos && out.size() == 1,
		      "an object numbered 2,147,483,647: no object number left for the cage, refused in words, nothing given", &why);

		out = { 'x' };
		Check(host::Cage_Put(make({ Shape(INT32_MAX, 100) }, { screenLink, soundLink }, 1000, {}), &out, &why) == CageResult::Refused &&
		      why.find("shape number") != std::string::npos && out.size() == 1,
		      "a shape numbered 2,147,483,647: no shape number left for the cage, refused in words, nothing given", &why);

		// the edge: 65,534 leaves the game's largest, 65,535, for the cage
		std::vector<char> edge;

		Check(host::Cage_Put(make({ Placed("ASIDE", 65534, asideAt, kNoTurn, false) }, { screenLink, soundLink }, 1000, {}), &edge, &why) ==
		      CageResult::Changed, "an object numbered 65,534: the cage is made", &why);

		int32_t cageIndex = -1;

		for (size_t i = 0; i + 12 + 60 + 9 <= edge.size(); i++)
		{
			if (memcmp(edge.data() + i, "OBJHEAD1", 8) == 0 && memcmp(edge.data() + i + 12 + 60, "AVPXCAGE", 9) == 0)
			{
				memcpy(&cageIndex, edge.data() + i + 12 + 48, 4);
			}
		}

		Check(cageIndex == 65535, "and numbered 65,535, the game's largest (it is " + std::to_string(cageIndex) + ")");

		// and the other side of it: 65,535 itself leaves nothing (the cage would be 65,536, past the game's largest)
		out = { 'x' };
		Check(host::Cage_Put(make({ Placed("ASIDE", 65535, asideAt, kNoTurn, false) }, { screenLink, soundLink }, 1000, {}), &out, &why) ==
		      CageResult::Refused && why.find("object number") != std::string::npos && out.size() == 1,
		      "an object numbered 65,535: no object number left for the cage, refused in words, nothing given", &why);

		// THE SHAPE NUMBER'S EDGE (added 2026-12-11, the release review's NOTE): the game's loader takes shape numbers up to Max_File_Id_Num only
		// (chunk_shape.hpp) and refuses the whole level past it. Every save reads the caged level back through that loader, so a cage shape one
		// past it had each save of the level refused, with no word on why. One below the largest leaves the largest for the cage's shape; the
		// largest itself leaves nothing. (Changed 2026-12-12 for R-RIF-2: the largest is 2^30 - 1, ours, where it was 65,535, written here.)
		int const mostShape = Shape_Header_Chunk::Max_File_Id_Num;
		std::vector<char> shapeEdge;

		Check(host::Cage_Put(make({ Shape(mostShape - 1, 100) }, { screenLink, soundLink }, 1000, {}), &shapeEdge, &why) == CageResult::Changed,
		      "a shape numbered one below the game's largest: the cage is made", &why);

		int32_t cageShape = -1;

		for (size_t i = 0; i + 12 + 68 + 9 <= shapeEdge.size(); i++)
		{
			if (memcmp(shapeEdge.data() + i, "SHPHEAD1", 8) == 0 && memcmp(shapeEdge.data() + i + 12 + 68, "AVPXCAGE", 9) == 0)
			{
				memcpy(&cageShape, shapeEdge.data() + i + 12 + 20, 4);
			}
		}

		Check(cageShape == mostShape, "and its shape numbered the game's largest, " + std::to_string(mostShape) + " (it is " + std::to_string(cageShape) + ")");

		out = { 'x' };
		Check(host::Cage_Put(make({ Shape(mostShape, 100) }, { screenLink, soundLink }, 1000, {}), &out, &why) == CageResult::Refused &&
		      why.find("shape number") != std::string::npos && out.size() == 1,
		      "a shape numbered the game's largest: no shape number left for the cage, refused in words, nothing given", &why);
	}

	// 11. A NAME THE REFUSAL SAYS (added 2026-12-11, the review's SHOULD): the words go to the status line and the log, so a name from the file is said
	// with its printable letters only, never a line break of its own
	{
		std::vector<char> out = { 'x' };

		Check(host::Cage_Put(make({ Placed("ST\nRAY\r", 9, cageAt, kNoTurn, false) }, { screenLink, soundLink }, 1000, {}), &out, &why) ==
		      CageResult::Refused && why.find("ST?RAY?") != std::string::npos && why.find_first_of("\r\n") == std::string::npos && out.size() == 1,
		      "an object named with a line break inside the cage: refused, its name said as \"ST?RAY?\"", &why);

		// a name as long as its chunk: its first 64 letters said, then "..."
		out = { 'x' };
		Check(host::Cage_Put(make({ Placed(std::string(100, 'A'), 9, cageAt, kNoTurn, false) }, { screenLink, soundLink }, 1000, {}), &out, &why) ==
		      CageResult::Refused && why.find("'" + std::string(64, 'A') + "...'") != std::string::npos && why.find(std::string(65, 'A')) == std::string::npos &&
		      out.size() == 1, "an object named with 100 letters inside the cage: refused, its first 64 letters said, then \"...\"", &why);

		// a caged placed sound heard from the cage: its name said too. (A sound's name can't be crafted past the link's own rule, which holds the
		// name it is found by to 1 to 63 plain letters, so this row pins only that it is said)
		out = { 'x' };
		Check(host::Cage_Put(make({}, { screenLink, soundLink }, 400000000u, {}), &out, &why) == CageResult::Refused &&
		      why.find("the placed sound 'hum'") != std::string::npos && out.size() == 1, "a caged sound heard in the level: refused, its name said", &why);
	}

	printf("%d checks, %d failed\n", checks, checksFailed);
	return checksFailed == 0 ? 0 : 1;
}
