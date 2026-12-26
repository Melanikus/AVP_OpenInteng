// The test for openinteng/engine/files/picture_zero.h: a picture numbered 0 is given a free number of its own list, in place, with everything
// that named it. Written 2026-12-26 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// It reads no file: every list, polygon chunk and animation here is made by the test. Each check's words say what it proves. The program gives
// back a non-zero result if any check failed.

#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include <algorithm>
#include <string>
#include <vector>

#include "picture_zero.h"
#include "picture_zero_fixtures.h"
#include "shape_import.h"

using namespace host;

static int checksFailed = 0;

static void Check(bool good, std::string const &what)
{
	printf("  %s  %s\n", good ? "ok" : "FAILED", what.c_str());

	if (!good)
	{
		checksFailed++;
	}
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

// A TEXTANIM payload of several polygons, each with several sequences, each a row of picture numbers (the game's layout, as AnimPayload's: the count; six numbers a
// polygon; five a sequence; then one picture number a frame and six more numbers a frame). zeroAt: where each frame's number that is 0 lies
static Bytes AnimPayloadMany(std::vector<std::vector<std::vector<int32_t> > > const &polygons, std::vector<size_t> *zeroAt)
{
	Bytes out;

	Put(&out, (int32_t)polygons.size());

	for (size_t p = 0; p < polygons.size(); p++)
	{
		Put(&out, (int32_t)p);                       // its number in SHPPOLYS
		Put(&out, 7);                                // its group
		Put(&out, (int32_t)polygons[p].size());      // its sequences
		Put(&out, 3);                                // three corners
		Put(&out, 0);
		Put(&out, 0);

		for (std::vector<int32_t> const &pictures : polygons[p])
		{
			Put(&out, 65536);
			Put(&out, 0);
			Put(&out, (int32_t)pictures.size());
			Put(&out, 0);
			Put(&out, 0);

			for (int32_t const picture : pictures)
			{
				if (picture == 0 && zeroAt)
				{
					zeroAt->push_back(out.size());
				}

				Put(&out, picture);
			}

			for (size_t i = 0; i < pictures.size() * 6; i++)
			{
				Put(&out, (int32_t)(i * 5));
			}
		}
	}

	return out;
}

// 3b: the edges the rows above leave: a count one over, spans that share only a part, the last free number, the highest index, an animation of several polygons and sequences,
// and the shapes and files that hold two of a thing of which the game takes the first
static void TestTheEdges()
{
	puts("3b. the edges: one over, the last number, the second sequence, two of a kind");

	Bytes const polygons = PolygonsPayload({ { kTextured, 0 }, { kTextured, 1 } });
	std::string why;

	{
		Bytes oneOver = ListPayload({ { 0, "zero.bmp" }, { 1, "one" } }, nullptr);

		Set(&oneOver, 0, 3);   // three pictures in bytes that hold two
		Refused(Make(oneOver, { polygons }, {}), "a list whose count is one more than it holds");
	}

	{
		Made made = Make(ListPayload({ { 0, "zero.bmp" } }, nullptr), { polygons }, {});

		made.space.polygons.push_back({ made.polygonsAt[0] + 36, 36 });   // the second polygon again: the two spans share half of the first
		Refused(made, "two spans that share only a part");
	}

	{
		std::vector<ListEntry> every;

		every.push_back({ 0, "zero.bmp" });

		for (int32_t i = 1; i <= 4094; i++)
		{
			every.push_back({ i, "a" });
		}

		Made made = Make(ListPayload(every, nullptr), { polygons }, {});
		PictureZeroDone done;
		PictureZeroResult const result = PictureZero_Renumber(&made.bytes, made.space, &done, &why);

		Check(result == PictureZeroResult::Done && done.movedTo == 4095, "every number from 1 to 4094 taken: picture 0 is numbered 4095, the last one (" + std::to_string(done.movedTo) + ")");
	}

	{
		Made made = Make(ListPayload({ { 0, "zero.bmp" }, { 32767, "last.bmp" } }, nullptr), { polygons }, {});
		PictureZeroDone done;
		PictureZeroResult const result = PictureZero_Renumber(&made.bytes, made.space, &done, &why);

		Check(result == PictureZeroResult::Done && done.movedTo == 2,
			"a list that holds the highest index the game takes, 32767, is walked and mended (picture 0 is numbered 2: the second polygon names 1)");
	}

	{
		// two polygons: the first has two sequences (1 2 | 2 0), the second one (0 3): a 0 in a second sequence and in a second polygon
		std::vector<size_t> zeroAt;
		Bytes const anim = AnimPayloadMany({ { { 1, 2 }, { 2, 0 } }, { { 0, 3 } } }, &zeroAt);
		Made made = Make(ListPayload({ { 0, "zero.bmp" }, { 1, "one" }, { 2, "two" }, { 3, "three" } }, nullptr), {}, { anim });
		Bytes expected = made.bytes;
		PictureZeroDone done;
		PictureZeroResult const result = PictureZero_Renumber(&made.bytes, made.space, &done, &why);

		for (size_t const at : zeroAt)
		{
			Set(&expected, made.animsAt[0] + at, 4);
		}

		Set(&expected, made.listAt + 4 + 4, 4);   // the first entry's index

		Check(zeroAt.size() == 2 && result == PictureZeroResult::Done && done.movedTo == 4 && done.frames == 2,
			"an animation of two polygons, one with two sequences: the two frames naming 0 (one in a second sequence, one in a second polygon) are counted (" + why + ")");
		Check(made.bytes == expected, "and the bytes differ from before only in those two frames and the list's entry");
	}

	{
		Bytes const list = ListPayload({ { 0, "zero.bmp" } }, nullptr);
		Bytes const twoOutside = Chunk("REBSHAPE", Joined({ Chunk("SHPHEAD1", Bytes(68, 0)), Chunk("SHPEXTFL", Chunk("BMPLSTST", list)), Chunk("SHPEXTFL", Chunk("SHPEXTFN", Bytes(16, 0))),
			Chunk("SHPPOLYS", polygons) }));
		PictureZeroSpace space;
		bool own = false;

		Check(!PictureZero_SpaceOfShape(twoOutside, 0, twoOutside.size(), &space, &own, &why) && !why.empty(), "a shape with two SHPEXTFL: refused (" + why + ")");

		Bytes const shape = Chunk("REBSHAPE", Joined({ Chunk("SHPHEAD1", Bytes(68, 0)), Chunk("SHPPOLYS", polygons) }));
		Bytes const twoEnvironments = Chunk("REBINFF2", Joined({ shape, Chunk("REBENVDT", Chunk("BMPNAMES", list)), Chunk("REBENVDT", Chunk("RIFFNAME", Bytes(8, 'n'))) }));
		Bytes const twoLists = Chunk("REBINFF2", Joined({ shape, Chunk("REBENVDT", Joined({ Chunk("BMPNAMES", list), Chunk("BMPNAMES", list) })) }));
		bool hasList = false;

		Check(!PictureZero_SpaceOfFile(twoEnvironments, &space, &hasList, &why) && !why.empty(), "a file with two environments: refused (" + why + ")");
		Check(!PictureZero_SpaceOfFile(twoLists, &space, &hasList, &why) && !why.empty(), "a file whose environment holds two picture lists: refused (" + why + ")");
	}
}

// U5: each of the game's eight textured types counts; a type that is not textured does not
static void TestTheEightTypes()
{
	puts("5. the game's eight textured types");

	int32_t const types[8] = { 5, 6, 7, 21, 22, 23, 24, 25 };
	std::vector<MadePolygon> polygons;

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

// The picture number the first polygon of the first SUBSHAPE inside the shape's chunk `holder` names (-1: no such polygon)
static int32_t SubShapePicture(Bytes const &shape, char const *holder)
{
	using namespace shape_chunks;

	std::vector<Span> parts, subs, inside;

	if (!Children(shape, kHeadingBytes, shape.size(), &parts))
	{
		return -1;
	}

	for (Span const &part : parts)
	{
		if (NameIs(shape, part.at, holder) && Children(shape, part.at + kHeadingBytes, part.at + part.size, &subs))
		{
			for (Span const &sub : subs)
			{
				if (NameIs(shape, sub.at, "SUBSHAPE") && Children(shape, sub.at + kHeadingBytes, sub.at + sub.size, &inside))
				{
					for (Span const &one : inside)
					{
						if (NameIs(shape, one.at, "SHPPOLYS") && one.size >= kHeadingBytes + 36)
						{
							return At(shape, one.at + kHeadingBytes + 12) & 0x7fff;
						}
					}
				}
			}
		}
	}

	return -1;
}

// 2b: the free number is one that nothing names either. A polygon that names a number the list does not hold shows no picture; were picture 0 moved onto that number, the
// polygon would show picture 0's picture, unasked
static void TestTheFreeNumberNothingNames()
{
	puts("2b. the free number is one no polygon and no frame names");

	std::vector<size_t> indexAt, pictureAt;
	Made made = Make(ListPayload({ { 0, "zero.bmp" }, { 1, "one.bmp" } }, &indexAt), { PolygonsPayload({ { kTextured, 0 }, { kTextured, 2 } }) }, { AnimPayload({ 3, 1 }, &pictureAt) });
	PictureZeroDone done;
	std::string why;

	PictureZeroResult const result = PictureZero_Renumber(&made.bytes, made.space, &done, &why);

	Check(result == PictureZeroResult::Done && done.movedTo == 4,
		"the list holds 0 and 1, a polygon names 2 and a frame names 3 (neither is a picture of the list): picture 0 is numbered 4 (it is " + std::to_string(done.movedTo) + ")");
	Check((At(made.bytes, made.space.polygons[0].at + 36 + 12) & 0x7fff) == 2 && At(made.bytes, made.space.anims[0].at + pictureAt[0]) == 3,
		"the polygon that named 2 and the frame that named 3 are as they were: they name no picture, as before");
}

// 2c: the words for what a renumber did, the same wherever they are shown
static void TestTheWords()
{
	puts("2c. the words for what a renumber did");

	PictureZeroDone nothing, moved, past, both;

	moved.movedTo = 3;
	past.pastTwelveBits = 1;
	both.movedTo = 7;
	both.pastTwelveBits = 2;

	Check(PictureZero_Words(nothing, "a.rif").empty(), "nothing moved and nothing counted: no words");
	Check(PictureZero_Words(moved, "a.rif") == "picture 0 of a.rif is numbered 3 here", "a picture moved: " + PictureZero_Words(moved, "a.rif"));
	Check(PictureZero_Words(past, "a.rif") == "1 polygon of a.rif names a picture numbered past 4095, which the original editor reads as picture 0: not changed",
		"a polygon naming a number past 4095: " + PictureZero_Words(past, "a.rif"));
	Check(PictureZero_Words(both, "a.rif") == "picture 0 of a.rif is numbered 7 here; 2 polygons of a.rif name a picture numbered past 4095, which the original editor reads as picture 0: not changed",
		"both, in one line");

	// and the count itself: a textured polygon naming 4096 is counted, and left as it is
	Made made = Make(ListPayload({ { 1, "one.bmp" }, { 4096, "far.bmp" } }, nullptr), { PolygonsPayload({ { kTextured, 4096 }, { kTextured, 1 } }) }, {});
	Bytes const before = made.bytes;
	PictureZeroDone done;
	PictureZeroResult const result = PictureZero_Renumber(&made.bytes, made.space, &done, nullptr);

	Check(result == PictureZeroResult::NothingToDo && done.pastTwelveBits == 1 && made.bytes == before, "a polygon naming picture 4096 is counted (1) and nothing is changed");
}

// 8b: a shape's other skins (ASALTTEX) and its morph frames (SHPMORPH) are sub-shapes that use the shape's list, as its pieces do: the game hands each of them the shape's
// own picture table. A polygon of one that names picture 0 moves with the entry
static void TestSkinsAndMorphFrames()
{
	puts("8b. a shape's skins and morph frames name pictures by the shape's list");

	Bytes const list = ListPayload({ { 0, "zero.bmp" }, { 1, "one.bmp" } }, nullptr);
	Bytes const skins = Chunk("ASALTTEX", Chunk("SUBSHAPE", Joined({ Chunk("SUBSHPHD", Bytes(44, 0)), Chunk("SHPPOLYS", PolygonsPayload({ { kTextured, 0 } })) })));
	Bytes const morph = Chunk("SHPMORPH", Joined({ Chunk("SUBSHAPE", Joined({ Chunk("SUBSHPHD", Bytes(44, 0)), Chunk("SHPPOLYS", PolygonsPayload({ { kTextured, 0 } })) })),
		Chunk("FRMMORPH", Bytes(8, 0)) }));
	std::string why;

	{
		Bytes shape = Chunk("REBSHAPE", Joined({ Chunk("SHPHEAD1", Bytes(68, 0)), Chunk("SHPEXTFL", Chunk("BMPLSTST", list)), Chunk("SHPPOLYS", PolygonsPayload({ { kTextured, 1 } })),
			Chunk("ANIMSEQU", Bytes(8, 0)), skins, morph }));
		PictureZeroSpace space;
		bool ownList = false;
		PictureZeroDone done;

		Check(PictureZero_SpaceOfShape(shape, 0, shape.size(), &space, &ownList, &why) && ownList && space.polygons.size() == 3,
			"the shape's space holds its own polygons, its skin's and its morph frame's");
		Check(PictureZero_Renumber(&shape, space, &done, &why) == PictureZeroResult::Done && done.movedTo == 2 && done.entries == 1 && done.polygons == 2,
			"mended: the entry, the skin's polygon and the morph frame's polygon take number 2");
		Check(SubShapePicture(shape, "ASALTTEX") == 2 && SubShapePicture(shape, "SHPMORPH") == 2 && NameOfPicture(shape, space.list, 2) == "zero.bmp",
			"the skin's polygon and the morph frame's polygon name the number that is \"zero.bmp\" now");
	}

	{
		// through the import, which copies a file's skins and morph frames as they are
		Bytes const fileShape = Chunk("REBSHAPE", Joined({ Chunk("SHPHEAD1", Bytes(72, 0)), Chunk("SHPPOLYS", PolygonsPayload({ { kTextured, 1 } })), Chunk("ANIMSEQU", Bytes(8, 0)), skins, morph }));
		Bytes const file = Chunk("REBINFF2", Joined({ fileShape, Chunk("REBENVDT", Joined({ Chunk("RIFFNAME", Bytes(8, 'n')), Chunk("BMPNAMES", list) })) }));
		Bytes built;
		PictureZeroSpace space;
		bool ownList = false;

		Check(ShapeImport_Build(file, "made.rif", 12, &built, &why) == ShapeImportResult::Done && PictureZero_SpaceOfShape(built, 0, built.size(), &space, &ownList, &why) && ownList,
			"a file whose shape has a skin and a morph frame naming picture 0 is imported");

		int32_t const skin = SubShapePicture(built, "ASALTTEX"), frame = SubShapePicture(built, "SHPMORPH");

		Check(skin > 0 && NameOfPicture(built, space.list, skin) == "zero.bmp", "the skin's polygon names the number \"zero.bmp\" has in the level's shape (" + std::to_string(skin) + ")");
		Check(frame > 0 && NameOfPicture(built, space.list, frame) == "zero.bmp", "the morph frame's polygon too (" + std::to_string(frame) + ")");
	}

	{
		// a skin that keeps its own list of picture names: the shape is not renumbered
		Bytes const namedSkin = Chunk("ASALTTEX", Chunk("SUBSHAPE", Joined({ Chunk("SUBSHPHD", Bytes(44, 0)), Chunk("SHPPOLYS", PolygonsPayload({ { kTextured, 0 } })), Chunk("SHPTEXFN", Bytes(8, 0)) })));
		Bytes shape = Chunk("REBSHAPE", Joined({ Chunk("SHPHEAD1", Bytes(68, 0)), Chunk("SHPEXTFL", Chunk("BMPLSTST", list)), Chunk("SHPPOLYS", PolygonsPayload({ { kTextured, 1 } })), namedSkin }));
		Bytes const before = shape;
		PictureZeroSpace space;
		bool ownList = false;

		Check(PictureZero_SpaceOfShape(shape, 0, shape.size(), &space, &ownList, &why) && space.ownNames, "a skin with its own list of picture names is seen");
		Check(PictureZero_Renumber(&shape, space, nullptr, &why) == PictureZeroResult::Refused && shape == before, "and the shape is refused, its bytes untouched");
	}
}

// 9: the repair of a whole file: the file's own list and a shape with a list of its own, both in one file; all or nothing
static void TestTheRepair()
{
	puts("9. the repair of a whole file");

	Bytes const ownList = ListPayload({ { 0, "zero.bmp" }, { 1, "one.bmp" } }, nullptr);
	Bytes const outsideList = ListPayload({ { 0, "tree.bmp" } }, nullptr);
	Bytes const plainShape = Chunk("REBSHAPE", Joined({ Chunk("SHPHEAD1", Bytes(72, 0)), Chunk("SHPPOLYS", PolygonsPayload({ { kTextured, 0 }, { kTextured, 1 } })),
		Chunk("TEXTANIM", AnimPayload({ 0, 1 }, nullptr)) }));
	Bytes const outsideShape = Chunk("REBSHAPE", Joined({ Chunk("SHPHEAD1", Bytes(72, 0)), Chunk("SHPEXTFL", Joined({ Chunk("SHPEXTFN", Bytes(16, 0)), Chunk("BMPLSTST", outsideList) })),
		Chunk("SHPPOLYS", PolygonsPayload({ { kTextured, 0 } })), Chunk("SHPFRAGS", Chunk("SUBSHAPE", Chunk("SHPPOLYS", PolygonsPayload({ { kTextured, 0 } })))) }));
	Bytes const env = Chunk("REBENVDT", Joined({ Chunk("RIFFNAME", Bytes(8, 'n')), Chunk("BMPNAMES", ownList) }));
	Bytes const file = Chunk("REBINFF2", Joined({ plainShape, outsideShape, Chunk("RBOBJECT", Bytes(8, 0)), env }));

	{
		Bytes mended = file;
		PictureZeroRepair repair;
		std::string why;

		Check(PictureZero_RepairBytes(&mended, &repair, &why), "a file with a picture 0 in its own list and in a shape's own list is repaired");
		Check(repair.spaces == 2 && repair.entries == 2 && repair.polygons == 3 && repair.frames == 1 && repair.lines.size() == 2,
			"two spaces mended: two list entries, three polygons (one of them a piece's) and one animation frame");
		Check(mended.size() == file.size() && mended != file, "no byte is added or taken away, and the bytes changed");

		size_t differing = 0;

		for (size_t i = 0; i < file.size() && i < mended.size(); i++)
		{
			differing += file[i] != mended[i] ? 1 : 0;
		}

		Check(differing == 6, "exactly six bytes differ: the low byte of each of the six numbers that were 0");

		Bytes again = mended;
		PictureZeroRepair second;

		Check(PictureZero_RepairBytes(&again, &second, &why) && again == mended && second.spaces == 0 && second.lines.empty(), "repaired again: nothing to do, nothing changed");
	}

	{
		// the second space cannot be mended (its shape keeps its own picture names): nothing of the file changes, though the first space could be
		Bytes const namedShape = Chunk("REBSHAPE", Joined({ Chunk("SHPHEAD1", Bytes(72, 0)), Chunk("SHPEXTFL", Chunk("BMPLSTST", outsideList)),
			Chunk("SHPPOLYS", PolygonsPayload({ { kTextured, 0 } })), Chunk("SHPTEXFN", Bytes(8, 0)) }));
		Bytes half = Chunk("REBINFF2", Joined({ plainShape, namedShape, env }));
		Bytes const before = half;
		PictureZeroRepair repair;
		std::string why;

		Check(!PictureZero_RepairBytes(&half, &repair, &why) && half == before && !why.empty(), "a file with one space that cannot be mended: refused whole, the bytes untouched, the words name the space");
	}

	{
		Bytes clean = Chunk("REBINFF2", Joined({ Chunk("REBSHAPE", Joined({ Chunk("SHPHEAD1", Bytes(72, 0)), Chunk("SHPPOLYS", PolygonsPayload({ { kTextured, 1 } })) })),
			Chunk("REBENVDT", Chunk("BMPNAMES", ListPayload({ { 1, "one.bmp" } }, nullptr))) }));
		Bytes const before = clean;
		PictureZeroRepair repair;

		Check(PictureZero_RepairBytes(&clean, &repair, nullptr) && clean == before && repair.spaces == 0, "a file with no picture 0: true, nothing changed");
	}

	{
		// a game mode keeps a picture list of its own for an outside shape: it is counted and left as it is, and the shape's own list is renumbered all the same
		Bytes const modes = Chunk("REBENVDT", Joined({ Chunk("BMPNAMES", ownList), Chunk("GAMEMODE", Joined({ Chunk("GMODHEAD", Bytes(20, 0)), Chunk("SHBMPNAM", Bytes(16, 0)) })) }));
		Bytes withShapeList = Chunk("REBINFF2", Joined({ plainShape, outsideShape, modes }));
		Bytes const before = withShapeList;
		PictureZeroRepair repair;
		std::string why;

		Check(PictureZero_RepairBytes(&withShapeList, &repair, &why) && withShapeList != before && repair.spaces == 2 && repair.modeLists == 1,
			"a file whose game mode keeps a picture list, with a shape list to renumber: repaired, both lists, and the game mode's list counted");
		Check(withShapeList.size() == before.size() && std::equal(withShapeList.end() - 28, withShapeList.end(), before.end() - 28),
			"and the game mode's list (the file's last 28 bytes: the chunk and its 16 bytes) is byte for byte as it was");
	}

	{
		Bytes notAFile(40, (char)0x5a);
		Bytes const before = notAFile;
		std::string why;

		Check(!PictureZero_RepairBytes(&notAFile, nullptr, &why) && notAFile == before && !why.empty(), "bytes that are no rif file: refused, untouched");
	}
}

int main()
{
	TestTheMove();
	TestTheFreeNumber();
	TestTheFreeNumberNothingNames();
	TestTheWords();
	TestHostileBytes();
	TestTheEdges();
	TestNoEntryAndPastTwelveBits();
	TestTheEightTypes();
	TestOwnNames();
	TestTheSpaceOfAShape();
	TestTheImport();
	TestSkinsAndMorphFrames();
	TestTheRepair();

	if (checksFailed)
	{
		printf("FAILED host_picture_zero_test (%d checks failed)\n", checksFailed);
		return 1;
	}

	printf("passed host_picture_zero_test\n");
	return 0;
}
