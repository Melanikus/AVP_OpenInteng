// The test for openinteng/engine/files/picture_zero.h: a picture numbered 0 is given a free number of its own list, in place, with everything
// that named it. Written 2026-12-26 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// It reads no file: every list, polygon chunk and animation here is made by the test. Each check's words say what it proves. The program gives
// back a non-zero result if any check failed.

#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include <string>
#include <vector>

#include "picture_zero.h"
#include "shape_import.h"

using namespace host;

typedef std::vector<char> Bytes;

static int checksFailed = 0;

static void Check(bool good, std::string const &what)
{
	printf("  %s  %s\n", good ? "ok" : "FAILED", what.c_str());

	if (!good)
	{
		checksFailed++;
	}
}

static void Put(Bytes *bytes, int32_t value)
{
	char raw[sizeof(value)];

	memcpy(raw, &value, sizeof(value));
	bytes->insert(bytes->end(), raw, raw + sizeof(raw));
}

static int32_t At(Bytes const &bytes, size_t at)
{
	int32_t value;

	memcpy(&value, bytes.data() + at, sizeof(value));
	return value;
}

static void Set(Bytes *bytes, size_t at, int32_t value)
{
	memcpy(bytes->data() + at, &value, sizeof(value));
}

// One entry of a picture list: where its index lies is kept, so a check can name the very bytes
struct ListEntry
{
	int32_t index;
	char const *name;
};

// A picture list's payload as the game's reader takes it (avpx bitmap_names.cpp): the count, then for each picture five numbers (the second is its
// index) and its name, ended by a 0 and padded to a whole 4
static Bytes ListPayload(std::vector<ListEntry> const &entries, std::vector<size_t> *indexAt)
{
	Bytes out;

	Put(&out, (int32_t)entries.size());

	for (ListEntry const &entry : entries)
	{
		Put(&out, 0x100);          // flags

		if (indexAt)
		{
			indexAt->push_back(out.size());
		}

		Put(&out, entry.index);
		Put(&out, 1);              // a version word
		Put(&out, 5);              // a priority
		Put(&out, 0);              // a transparent colour

		size_t const length = strlen(entry.name);

		out.insert(out.end(), entry.name, entry.name + length);
		out.insert(out.end(), 4 - length % 4, 0);
	}

	return out;
}

struct Polygon
{
	int32_t type;
	int32_t colour;
};

// A SHPPOLYS payload: 36 bytes a polygon, the type at +0, the flags at +8, the colour at +12, five corner numbers
static Bytes PolygonsPayload(std::vector<Polygon> const &polygons)
{
	Bytes out;

	for (Polygon const &polygon : polygons)
	{
		Put(&out, polygon.type);
		Put(&out, 0x11111111);     // the normal's number: a byte pattern that must come back untouched
		Put(&out, 0x22222222);     // the flags
		Put(&out, polygon.colour);

		for (int corner = 0; corner < 5; corner++)
		{
			Put(&out, corner);
		}
	}

	return out;
}

// A TEXTANIM payload of one polygon with one sequence: the game's layout (avpx animation_chunk.cpp): the count; six numbers a polygon; five a
// sequence; then each frame's picture number, then six numbers a frame
static Bytes AnimPayload(std::vector<int32_t> const &pictures, std::vector<size_t> *pictureAt)
{
	Bytes out;

	Put(&out, 1);                   // one polygon
	Put(&out, 0);                   // its number in SHPPOLYS
	Put(&out, 7);                   // its group
	Put(&out, 1);                   // one sequence
	Put(&out, 3);                   // three corners
	Put(&out, 0);                   // flags
	Put(&out, 0);                   // its anim number
	Put(&out, 65536);               // the sequence's speed
	Put(&out, 0);                   // its flags
	Put(&out, (int32_t)pictures.size());
	Put(&out, 0);
	Put(&out, 0);

	for (int32_t const picture : pictures)
	{
		if (pictureAt)
		{
			pictureAt->push_back(out.size());
		}

		Put(&out, picture);
	}

	for (size_t i = 0; i < pictures.size() * 6; i++)
	{
		Put(&out, (int32_t)(i * 3));
	}

	return out;
}

// The parts put one after another, each behind 12 bytes that stand for a chunk's heading, with a span for each
struct Made
{
	Bytes bytes;
	PictureZeroSpace space;
	size_t listAt = 0;
	std::vector<size_t> polygonsAt, animsAt;
};

static size_t AddPart(Bytes *bytes, Bytes const &payload)
{
	bytes->insert(bytes->end(), 12, (char)0x5a);

	size_t const at = bytes->size();

	bytes->insert(bytes->end(), payload.begin(), payload.end());
	return at;
}

static Made Make(Bytes const &list, std::vector<Bytes> const &polygons, std::vector<Bytes> const &anims)
{
	Made made;

	made.listAt = AddPart(&made.bytes, list);
	made.space.list.at = made.listAt;
	made.space.list.size = list.size();

	for (Bytes const &one : polygons)
	{
		size_t const at = AddPart(&made.bytes, one);

		made.polygonsAt.push_back(at);
		made.space.polygons.push_back({ at, one.size() });
	}

	for (Bytes const &one : anims)
	{
		size_t const at = AddPart(&made.bytes, one);

		made.animsAt.push_back(at);
		made.space.anims.push_back({ at, one.size() });
	}

	made.bytes.insert(made.bytes.end(), 12, (char)0x5a);   // something after the last part, which must stay as it is too
	return made;
}

int32_t const kTextured = 7;     // I_3dTexturedPolygon, the type the stock files use most
int32_t const kPlain = 1;        // a type that is not textured

// U1: every kind of user at once, and nothing else changed
static void TestTheMove()
{
	puts("1. a list with picture 0: its entry, the polygons, a piece's polygon and an animation's frame all move; nothing else changes");

	std::vector<size_t> indexAt, frameAt;
	Bytes const list = ListPayload({ { 0, "zero.bmp" }, { 1, "one" }, { 2, "two.bm" } }, &indexAt);
	Bytes const shape = PolygonsPayload({ { kTextured, (3 << 16) | 0 }, { kTextured, 1 }, { kTextured, (5 << 16) | 2 }, { kPlain, 0x00ff0000 }, { kTextured, 0x8000 } });
	Bytes const piece = PolygonsPayload({ { kTextured, 2 }, { kTextured, 0 } });
	Bytes const anim = AnimPayload({ 0, 2 }, &frameAt);
	Made made = Make(list, { shape, piece }, { anim });
	Bytes const before = made.bytes;
	PictureZeroDone done;
	std::string why;
	PictureZeroResult const result = PictureZero_Renumber(&made.bytes, made.space, &done, &why);

	Check(result == PictureZeroResult::Done, "the answer is Done");
	Check(done.movedTo == 3, "the free number is 3: the lowest from 1 that no entry has");
	Check(done.entries == 1 && done.polygons == 2 && done.frames == 1 && done.pastTwelveBits == 0, "it counts one entry, two polygons and one frame");

	// what the bytes must be: the bytes as they were, with four numbers changed
	Bytes wanted = before;

	Set(&wanted, made.listAt + indexAt[0], 3);
	Set(&wanted, made.polygonsAt[0] + 0 * 36 + 12, (3 << 16) | 3);
	Set(&wanted, made.polygonsAt[1] + 1 * 36 + 12, 3);
	Set(&wanted, made.animsAt[0] + frameAt[0], 3);
	Check(made.bytes.size() == before.size(), "no byte is added or taken away");
	Check(made.bytes == wanted, "the bytes differ from before ONLY in the entry's index, the two polygons' colours and the one frame");
	Check(At(made.bytes, made.polygonsAt[0] + 3 * 36 + 12) == 0x00ff0000, "a polygon that is not textured keeps its colour, though its low bits are 0");
	Check(At(made.bytes, made.polygonsAt[0] + 4 * 36 + 12) == 0x8000, "a textured polygon with bit 0x8000 keeps its colour");
	Check(At(made.bytes, made.polygonsAt[0] + 0 * 36 + 12) >> 16 == 3, "the moved polygon keeps the number of its list of texture coordinates");

	Bytes const once = made.bytes;
	PictureZeroDone again;

	Check(PictureZero_Renumber(&made.bytes, made.space, &again, &why) == PictureZeroResult::NothingToDo && made.bytes == once, "the same call again has nothing to do and changes nothing");
	Check(again.movedTo == 0 && again.entries == 0 && again.polygons == 0 && again.frames == 0, "and counts nothing");
}

// U2: which number is free
static void TestTheFreeNumber()
{
	puts("2. the free number");

	{
		Made made = Make(ListPayload({ { 0, "a" }, { 1, "b" }, { 3, "c" } }, nullptr), { PolygonsPayload({ { kTextured, 0 } }) }, {});
		PictureZeroDone done;

		Check(PictureZero_Renumber(&made.bytes, made.space, &done, nullptr) == PictureZeroResult::Done && done.movedTo == 2, "indexes 0, 1, 3: the free number is 2, the gap");
	}

	{
		Made made = Make(ListPayload({ { 0, "a" }, { 0, "b" }, { 1, "c" } }, nullptr), { PolygonsPayload({ { kTextured, 0 } }) }, {});
		PictureZeroDone done;

		Check(PictureZero_Renumber(&made.bytes, made.space, &done, nullptr) == PictureZeroResult::Done && done.movedTo == 2 && done.entries == 2,
			"two entries with index 0 both take the free number");
	}

	{
		std::vector<ListEntry> every;

		for (int32_t index = 0; index <= kPictureZeroLastFree; index++)
		{
			every.push_back({ index, "p" });
		}

		Made made = Make(ListPayload(every, nullptr), { PolygonsPayload({ { kTextured, 0 } }) }, {});
		Bytes const before = made.bytes;
		std::string why;

		Check(PictureZero_Renumber(&made.bytes, made.space, nullptr, &why) == PictureZeroResult::Refused && made.bytes == before && !why.empty(),
			"a list that holds every number from 1 to 0xfff is refused, the bytes untouched, with words");
	}

	{
		Made made = Make(ListPayload({ { 1, "a" }, { 2, "b" } }, nullptr), { PolygonsPayload({ { kTextured, 1 }, { kTextured, 2 } }) }, { AnimPayload({ 1, 2 }, nullptr) });
		Bytes const before = made.bytes;

		Check(PictureZero_Renumber(&made.bytes, made.space, nullptr, nullptr) == PictureZeroResult::NothingToDo && made.bytes == before, "a space with no 0 anywhere: nothing to do, the bytes untouched");
	}
}

// U3: hostile bytes: each refused whole
static void Refused(Made made, char const *what)
{
	Bytes const before = made.bytes;
	std::string why;
	PictureZeroDone done;
	PictureZeroResult const result = PictureZero_Renumber(&made.bytes, made.space, &done, &why);

	Check(result == PictureZeroResult::Refused && made.bytes == before && !why.empty(), std::string(what) + ": refused, the bytes untouched, with words");
}

static void TestHostileBytes()
{
	puts("3. bytes that do not hold what they say: each refused whole");

	Bytes const list = ListPayload({ { 0, "zero.bmp" }, { 1, "one" } }, nullptr);
	Bytes const polygons = PolygonsPayload({ { kTextured, 0 }, { kTextured, 1 } });
	Bytes const anim = AnimPayload({ 0, 1 }, nullptr);

	{
		Bytes cut = list;

		cut.resize(cut.size() - 6);   // the last entry loses part of its five numbers' room
		Refused(Make(cut, { polygons }, { anim }), "a list whose last entry is cut short");
	}

	{
		Bytes cut = ListPayload({ { 0, "zero.bmp" }, { 1, "abcdefgh" } }, nullptr);

		cut.resize(cut.size() - 4);   // the last name keeps its eight letters and loses its end
		Refused(Make(cut, { polygons }, { anim }), "a list whose last name has no end");
	}

	{
		Bytes many = list;

		Set(&many, 0, 500);   // 500 pictures in bytes that hold two
		Refused(Make(many, { polygons }, { anim }), "a list whose count its bytes cannot hold");
	}

	Refused(Make(ListPayload({ { 0, "a" }, { -1, "b" } }, nullptr), { polygons }, {}), "an entry with a negative index");
	Refused(Make(ListPayload({ { 0, "a" }, { 32768, "b" } }, nullptr), { polygons }, {}), "an entry with an index past 32767");
	Refused(Make(Bytes(2, 0), { polygons }, {}), "a list too short for its count");

	{
		Bytes odd = polygons;

		odd.push_back(0);
		Refused(Make(list, { odd }, { anim }), "a SHPPOLYS that is not whole 36-byte records");
	}

	{
		Bytes cut = anim;

		cut.resize(cut.size() - 4);
		Refused(Make(list, { polygons }, { cut }), "a TEXTANIM cut inside a frame");
	}

	{
		Bytes more = anim;

		more.insert(more.end(), 4, 0);
		Refused(Make(list, { polygons }, { more }), "a TEXTANIM with bytes left over");
	}

	{
		Bytes corners = anim;

		Set(&corners, 4 + 12, 4);   // the polygon's count of corners
		Refused(Make(list, { polygons }, { corners }), "a TEXTANIM polygon with four corners");
	}

	{
		Bytes frames = anim;

		Set(&frames, 4 + 24 + 8, 0);   // the sequence's count of frames
		Refused(Make(list, { polygons }, { frames }), "a TEXTANIM sequence with no frame");
	}

	{
		Bytes frames = anim;

		Set(&frames, 4 + 24 + 8, 0x7fffffff);
		Refused(Make(list, { polygons }, { frames }), "a TEXTANIM sequence that says it has more frames than its bytes");
	}

	{
		Made made = Make(list, { polygons }, { anim });

		made.space.polygons[0].size += 36 * 1000;   // past the end of the bytes
		Refused(made, "a span that runs past the bytes");
	}

	{
		Made made = Make(list, { polygons }, { anim });

		made.space.anims[0].at = (size_t)-8;   // a place that wraps round
		Refused(made, "a span whose place and size wrap round");
	}

	{
		Made made = Make(list, { polygons }, { anim });

		made.space.polygons.push_back(made.space.polygons[0]);   // the same polygons twice
		Refused(made, "two spans that share bytes");
	}

	Check(PictureZero_Renumber(nullptr, PictureZeroSpace(), nullptr, nullptr) == PictureZeroResult::Refused, "no bytes at all: refused");
}

// U4: a use of 0 with no entry 0, and a number the original editor would read as 0
static void TestNoEntryAndPastTwelveBits()
{
	puts("4. a polygon naming 0 with no entry 0; a number past 4095 whose low twelve bits are 0");

	{
		Made made = Make(ListPayload({ { 1, "a" }, { 2, "b" } }, nullptr), { PolygonsPayload({ { kTextured, 0 }, { kTextured, 2 } }) }, {});
		PictureZeroDone done;

		Check(PictureZero_Renumber(&made.bytes, made.space, &done, nullptr) == PictureZeroResult::Done && done.movedTo == 3 && done.entries == 0 && done.polygons == 1,
			"it is moved to the free number though no entry had 0");
		Check(At(made.bytes, made.polygonsAt[0] + 12) == 3, "and names 3 now");
	}

	{
		Made made = Make(ListPayload({ { 1, "a" } }, nullptr), { PolygonsPayload({ { kTextured, 0x1000 }, { kTextured, 1 } }) }, {});
		Bytes const before = made.bytes;
		PictureZeroDone done;

		Check(PictureZero_Renumber(&made.bytes, made.space, &done, nullptr) == PictureZeroResult::NothingToDo && made.bytes == before && done.pastTwelveBits == 1,
			"a number 4096 is counted and not changed");
	}
}

// U5: each of the game's eight textured types counts; a type that is not textured does not
static void TestTheEightTypes()
{
	puts("5. the game's eight textured types");

	int32_t const types[8] = { 5, 6, 7, 21, 22, 23, 24, 25 };
	std::vector<Polygon> polygons;

	for (int32_t const type : types)
	{
		polygons.push_back({ type, 0 });
	}

	polygons.push_back({ 4, 0 });
	polygons.push_back({ 8, 0 });
	polygons.push_back({ 20, 0 });
	polygons.push_back({ 26, 0 });

	Made made = Make(ListPayload({ { 0, "a" } }, nullptr), { PolygonsPayload(polygons) }, {});
	PictureZeroDone done;

	Check(PictureZero_Renumber(&made.bytes, made.space, &done, nullptr) == PictureZeroResult::Done && done.polygons == 8, "eight polygons are moved, one of each textured type");

	bool othersKept = true;

	for (size_t i = 8; i < polygons.size(); i++)
	{
		othersKept = othersKept && At(made.bytes, made.polygonsAt[0] + i * 36 + 12) == 0;
	}

	Check(othersKept, "the polygons of types 4, 8, 20 and 26 keep their colour 0");
}

// U6: a shape with its own list of picture names
static void TestOwnNames()
{
	puts("6. a shape that keeps its own list of picture names");

	Made made = Make(ListPayload({ { 0, "a" } }, nullptr), { PolygonsPayload({ { kTextured, 0 } }) }, {});

	made.space.ownNames = true;
	Refused(made, "a space with a picture 0 whose shape holds its own picture names");

	Made clean = Make(ListPayload({ { 1, "a" } }, nullptr), { PolygonsPayload({ { kTextured, 1 } }) }, {});
	Bytes const before = clean.bytes;

	clean.space.ownNames = true;
	Check(PictureZero_Renumber(&clean.bytes, clean.space, nullptr, nullptr) == PictureZeroResult::NothingToDo && clean.bytes == before,
		"the same shape with no 0 anywhere is left alone: nothing to do, not a refusal");
}

// A chunk as a level holds it: its 8-letter name, its size (which counts these 12 bytes too), its payload
static Bytes Chunk(char const *name, Bytes const &payload)
{
	Bytes out(name, name + 8);

	Put(&out, (int32_t)(12 + payload.size()));
	out.insert(out.end(), payload.begin(), payload.end());
	return out;
}

static Bytes Joined(std::vector<Bytes> const &parts)
{
	Bytes out;

	for (Bytes const &part : parts)
	{
		out.insert(out.end(), part.begin(), part.end());
	}

	return out;
}

// 7: a shape's own picture space found by walking its chunks
static void TestTheSpaceOfAShape()
{
	puts("7. the picture space of one shape, found in its chunks");

	Bytes const list = ListPayload({ { 0, "zero.bmp" }, { 1, "one" } }, nullptr);
	Bytes const polygons = PolygonsPayload({ { kTextured, 0 }, { kTextured, 1 } });
	Bytes const piecePolygons = PolygonsPayload({ { kTextured, 0 } });
	Bytes const anim = AnimPayload({ 0, 1 }, nullptr);
	Bytes const outside = Chunk("SHPEXTFL", Joined({ Chunk("SHPEXTFN", Bytes(16, 0)), Chunk("BMPLSTST", list), Chunk("RIFFNAME", Bytes(8, 0)) }));
	Bytes const pieces = Chunk("SHPFRAGS", Joined({ Chunk("SUBSHAPE", Joined({ Chunk("SUBSHHED", Bytes(8, 0)), Chunk("SHPPOLYS", piecePolygons) })), Chunk("FRGSOUND", Bytes(8, 0)) }));
	Bytes const shape = Chunk("REBSHAPE", Joined({ Chunk("SHPHEAD1", Bytes(68, 0)), outside, Chunk("SHPPOLYS", polygons), Chunk("TEXTANIM", anim), pieces }));
	size_t const shapeAt = 20;
	Bytes bytes(shapeAt, (char)0x5a);

	bytes.insert(bytes.end(), shape.begin(), shape.end());
	bytes.insert(bytes.end(), 12, (char)0x5a);

	PictureZeroSpace space;
	bool ownList = false;
	std::string why;

	Check(PictureZero_SpaceOfShape(bytes, shapeAt, shape.size(), &space, &ownList, &why) && ownList, "the shape is walked, and it has a list of its own");
	Check(space.list.size == list.size() && space.polygons.size() == 2 && space.anims.size() == 1 && !space.ownNames,
		"the space holds the list, the shape's polygons, its piece's polygons and its animation");
	Check(space.list.size == list.size() && memcmp(bytes.data() + space.list.at, list.data(), list.size()) == 0, "the list's span is the BMPLSTST's payload");

	PictureZeroDone done;

	Check(PictureZero_Renumber(&bytes, space, &done, &why) == PictureZeroResult::Done && done.movedTo == 2 && done.entries == 1 && done.polygons == 2 && done.frames == 1,
		"mended through that space: one entry, the shape's polygon, the piece's polygon and one frame take number 2");

	{
		Bytes const plain = Chunk("REBSHAPE", Joined({ Chunk("SHPHEAD1", Bytes(68, 0)), Chunk("SHPPOLYS", polygons) }));
		PictureZeroSpace found;
		bool own = true;

		Check(PictureZero_SpaceOfShape(plain, 0, plain.size(), &found, &own, &why) && !own && found.polygons.size() == 1 && found.list.size == 0,
			"a shape with no SHPEXTFL is walked and has no list of its own");
	}

	{
		Bytes const named = Chunk("REBSHAPE", Joined({ outside, Chunk("SHPPOLYS", polygons),
			Chunk("SHPFRAGS", Chunk("SUBSHAPE", Joined({ Chunk("SHPPOLYS", piecePolygons), Chunk("SHPTEXFN", Bytes(8, 0)) }))) }));
		PictureZeroSpace found;
		bool own = false;

		Check(PictureZero_SpaceOfShape(named, 0, named.size(), &found, &own, &why) && own && found.ownNames, "a piece with its own picture names marks the space");
	}

	{
		PictureZeroSpace found;
		bool own = false;

		why.clear();
		Check(!PictureZero_SpaceOfShape(bytes, shapeAt, shape.size() - 1, &found, &own, &why) && !why.empty(), "a shape said to be one byte shorter than its chunk: refused, with words");
		why.clear();
		Check(!PictureZero_SpaceOfShape(bytes, bytes.size() + 5, 12, &found, &own, &why) && !why.empty(), "a shape said to begin past the bytes: refused");
		why.clear();
		Check(!PictureZero_SpaceOfShape(bytes, shapeAt, (size_t)-4, &found, &own, &why) && !why.empty(), "a size that wraps round: refused");
	}

	{
		Bytes broken = shape;

		Set(&broken, 12 + 8, 1000000);   // the first child says it is far bigger than its parent
		PictureZeroSpace found;
		bool own = false;

		why.clear();
		Check(!PictureZero_SpaceOfShape(broken, 0, broken.size(), &found, &own, &why) && !why.empty(), "a child chunk bigger than the shape: refused");
	}

	{
		Bytes const two = Chunk("REBSHAPE", Chunk("SHPEXTFL", Joined({ Chunk("BMPLSTST", list), Chunk("BMPLSTST", list) })));
		PictureZeroSpace found;
		bool own = false;

		why.clear();
		Check(!PictureZero_SpaceOfShape(two, 0, two.size(), &found, &own, &why) && !why.empty(), "a shape with two picture lists: refused");
	}

	{
		Bytes const other = Chunk("RBOBJECT", Bytes(8, 0));
		PictureZeroSpace found;
		bool own = false;

		why.clear();
		Check(!PictureZero_SpaceOfShape(other, 0, other.size(), &found, &own, &why) && !why.empty(), "a chunk that is not a shape: refused");
	}
}

// A shape file as the import takes one (shape_import.h): REBINFF2 holding the one shape and the environment data with the file's name and its picture
// list. The list numbers its pictures FROM 0, as an outside exporter's files do: "zero.bmp" is 0 and "one.bmp" is 1. The shape's first polygon names 0,
// its second 1, and its animation's two frames name 0 and 1
static Bytes FileNumberingFromZero()
{
	Bytes const list = ListPayload({ { 0, "zero.bmp" }, { 1, "one.bmp" } }, nullptr);
	Bytes const shape = Chunk("REBSHAPE", Joined({ Chunk("SHPHEAD1", Bytes(72, 0)), Chunk("SHPPOLYS", PolygonsPayload({ { kTextured, 0 }, { kTextured, 1 } })),
		Chunk("TEXTANIM", AnimPayload({ 0, 1 }, nullptr)) }));
	Bytes const env = Chunk("REBENVDT", Joined({ Chunk("RIFFNAME", Bytes(8, 'n')), Chunk("BMPNAMES", list) }));

	return Chunk("REBINFF2", Joined({ shape, env }));
}

// The name the picture number `number` has in a list payload, or "" when no entry has it
static std::string NameOfPicture(Bytes const &bytes, PictureZeroSpan const &list, int32_t number)
{
	int32_t const count = At(bytes, list.at) & 0xffff;
	size_t at = list.at + 4;

	for (int32_t i = 0; i < count && at + 24 <= list.at + list.size; i++)
	{
		int32_t const index = At(bytes, at + 4);
		std::string const name(bytes.data() + at + 20);

		if (index == number)
		{
			return name;
		}

		at += 20 + name.size() + (4 - name.size() % 4);
	}

	return std::string();
}

// 8: the import of a shape file that numbers a picture 0
static void TestTheImport()
{
	puts("8. the import of a shape file whose list numbers a picture 0");

	Bytes const file = FileNumberingFromZero();
	Bytes built;
	std::string why;

	Check(ShapeImport_Build(file, "made.rif", 12, &built, &why) == ShapeImportResult::Done, "the file is imported");

	PictureZeroSpace space;
	bool ownList = false;

	Check(PictureZero_SpaceOfShape(built, 0, built.size(), &space, &ownList, &why) && ownList && space.polygons.size() == 1 && space.anims.size() == 1,
		"the built shape has its own list, its polygons and its animation");

	if (!ownList || space.polygons.size() != 1 || space.anims.size() != 1)
	{
		return;
	}

	int32_t const first = At(built, space.polygons[0].at + 12) & 0x7fff, second = At(built, space.polygons[0].at + 36 + 12) & 0x7fff;

	Check(first != 0, "the polygon that named picture 0 in the file names another number in the level's shape");
	Check(NameOfPicture(built, space.list, first) == "zero.bmp", "and that number is still the picture \"zero.bmp\"");
	Check(second == 1 && NameOfPicture(built, space.list, second) == "one.bmp", "the polygon that named picture 1 is as it was");
	Check(NameOfPicture(built, space.list, 0).empty(), "no entry of the built shape's list has the number 0");

	Bytes again = built;
	PictureZeroDone done;

	Check(PictureZero_Renumber(&again, space, &done, &why) == PictureZeroResult::NothingToDo && again == built, "the built shape holds no picture 0 anywhere: mending it has nothing to do");

	// a file whose pictures cannot be walked is refused by the import itself, with words, and nothing comes out
	{
		Bytes const badList = Chunk("REBINFF2", Joined({ Chunk("REBSHAPE", Joined({ Chunk("SHPHEAD1", Bytes(72, 0)), Chunk("SHPPOLYS", PolygonsPayload({ { kTextured, 0 } })) })),
			Chunk("REBENVDT", Joined({ Chunk("RIFFNAME", Bytes(8, 'n')), Chunk("BMPNAMES", Bytes(4, 0x7f)) })) }));   // a list that says it holds 32,639 pictures in four bytes
		Bytes out;

		why.clear();
		Check(ShapeImport_Build(badList, "made.rif", 12, &out, &why) == ShapeImportResult::BadFile && out.empty() && !why.empty(), "a file whose picture list does not fit its bytes is refused, with words");
	}

	{
		Bytes polygons = PolygonsPayload({ { kTextured, 0 } });

		polygons.push_back(0);   // not whole 36-byte records

		Bytes const badPolygons = Chunk("REBINFF2", Joined({ Chunk("REBSHAPE", Joined({ Chunk("SHPHEAD1", Bytes(72, 0)), Chunk("SHPPOLYS", polygons) })),
			Chunk("REBENVDT", Joined({ Chunk("RIFFNAME", Bytes(8, 'n')), Chunk("BMPNAMES", ListPayload({ { 0, "zero.bmp" } }, nullptr)) })) }));
		Bytes out;

		why.clear();
		Check(ShapeImport_Build(badPolygons, "made.rif", 12, &out, &why) == ShapeImportResult::BadFile && out.empty() && !why.empty(), "a file whose polygons are not whole records is refused, with words");
	}
}

int main()
{
	TestTheMove();
	TestTheFreeNumber();
	TestHostileBytes();
	TestNoEntryAndPastTwelveBits();
	TestTheEightTypes();
	TestOwnNames();
	TestTheSpaceOfAShape();
	TestTheImport();

	if (checksFailed)
	{
		printf("FAILED host_picture_zero_test (%d checks failed)\n", checksFailed);
		return 1;
	}

	printf("passed host_picture_zero_test\n");
	return 0;
}
