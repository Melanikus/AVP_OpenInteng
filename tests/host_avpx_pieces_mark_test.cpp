// The test of THE MARK THAT A SHAPE'S PIECES WERE SET IN SHAPE MODE (avpx_pieces_mark.h) and of what the outside-shape update does with it (shape_update.h: keepLevelPieces, ShapeUpdate_PiecesKey).
// Written 2026-12-18 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// WHY: the mapper chose that the LEVEL's pieces win once they are changed in Shape Mode, so the level remembers it in its AVPXDATA block (AVPXPCES) and the update at every open leaves that shape's
// pieces alone. Each rule is tried on bytes this test makes itself (its builders are the outside-shape update test's, copied), and every refusal of hostile bytes:
//  1. THE KEY is the shape's own identity (the outside file's name without .rif and the EXTOBJNM object's name, in lower case), never its number: the same in any capitals; none for a shape that is not
//     an outside one; none for a name with a control byte, a '|', no end, or longer than 255; two shapes of one level that name the same file and object have ONE key (a level can hold two: both
//     are then marked together, and both keep their own pieces).
//  2. THE UPDATE with keepLevelPieces: the level shape's SHPFRAGS is kept byte for byte and the file's is not copied in; the rest of the shape is the update's as ever; a scale that would change is
//     PiecesKept and nothing changes; without the flag the update is inteng's (the file's pieces replace the level's).
//  3. THE RECORD: the body made and read back; Add makes the block and the record when a level has none, keeps every other top chunk and every other record, adds a key once, in order; a block
//     that can't be walked, two blocks, or a record that can't be read are refused and nothing is written over them; a body that lies (version, count, lengths, padding, a duplicate key, a control
//     byte, bytes left over) is ignored: no mark is honoured and the words say why.
#include "avpx_pieces_mark.h"
#include "avpx_data.h"
#include "shape_update.h"
#include "picture_zero.h"   // the rows on a picture numbered 0 read the shape that comes out with it

#include <math.h>
#include <stdio.h>
#include <string.h>

#include <functional>
#include <limits>
#include <set>
#include <chrono>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

using namespace host;

typedef std::vector<char> Bytes;

static int checksRun = 0, checksFailed = 0;

static void Check(bool good, std::string const &what)
{
	checksRun++;

	if (!good)
	{
		checksFailed++;
		printf("  FAILED  %s\n", what.c_str());
	}
}

static void AddInt(Bytes *b, int32_t v) { b->insert(b->end(), (char const *)&v, (char const *)&v + 4); }
static void AddFloat(Bytes *b, float v) { b->insert(b->end(), (char const *)&v, (char const *)&v + 4); }
static void AddDouble(Bytes *b, double v) { b->insert(b->end(), (char const *)&v, (char const *)&v + 8); }
static void AddText(Bytes *b, std::string const &t) { b->insert(b->end(), t.begin(), t.end()); b->push_back(0); while (b->size() % 4) b->push_back(0); }
static int32_t IntAt(Bytes const &b, size_t at) { int32_t v; memcpy(&v, b.data() + at, 4); return v; }
static float FloatAt(Bytes const &b, size_t at) { float v; memcpy(&v, b.data() + at, 4); return v; }
static double DoubleAt(Bytes const &b, size_t at) { double v; memcpy(&v, b.data() + at, 8); return v; }

static Bytes Chunk(char const *name, Bytes const &payload)
{
	Bytes c(name, name + 8);

	AddInt(&c, (int32_t)(payload.size() + 12));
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

// A SHPHEAD1 as the game's chunk library writes it (Shape_Header_Chunk::fill_data_block, chunk_shape.cpp:1663): flags, 16 letters of lock user, number, points, polygons, radius, the box
// (max/min x, y, z), version, the object count (+64) and the names. FIXED 11-18 (CI on PR #80): a stray word sat between the version and the count, so the count was read as 0 and the
// update took the file's ENVSDSCL where objects use the shape (TestKeptScale's eight failures)
static Bytes Header(int32_t points, int32_t polygons, float radius, int32_t const box[6], int32_t version, std::vector<std::string> const &objects, int32_t countGiven = -1)
{
	Bytes p;

	AddInt(&p, 0x1000);
	p.insert(p.end(), 16, 0);
	AddInt(&p, 7);
	AddInt(&p, points);
	AddInt(&p, polygons);
	AddFloat(&p, radius);

	for (int k = 0; k < 6; k++)
	{
		AddInt(&p, box[k]);
	}

	AddInt(&p, version);
	AddInt(&p, countGiven >= 0 ? countGiven : (int32_t)objects.size());

	for (std::string const &one : objects)
	{
		p.insert(p.end(), one.begin(), one.end());
		p.push_back(0);
	}

	while (p.size() % 4)
	{
		p.push_back(0);
	}

	return Chunk("SHPHEAD1", p);
}

static Bytes Points(std::vector<int32_t> const &xyz)
{
	Bytes p;

	for (int32_t v : xyz)
	{
		AddInt(&p, v);
	}

	return Chunk("SHPRAWVT", p);
}

static Bytes Blob(char const *name, int marker)
{
	Bytes p;

	AddInt(&p, marker);
	return Chunk(name, p);
}

// One whole SHPPOLYS record (36 bytes, the game's loader reads SHPPOLYS / 36) starting with a marker
static Bytes Polygons(int marker)
{
	Bytes p(36, 0);

	memcpy(p.data(), &marker, 4);
	return Chunk("SHPPOLYS", p);
}

// An object of a shape file: RBOBJECT { OBJHEAD1 } with the shape number at +56 and its name at +60 (how the update finds the shape an EXTOBJNM names, FUN_004bf1d0)
static Bytes Object(std::string const &name, int32_t shapeNumber)
{
	Bytes p(56, 0);

	AddInt(&p, shapeNumber);
	AddText(&p, name);

	while (p.size() % 4)
	{
		p.push_back(0);
	}

	return Chunk("RBOBJECT", Chunk("OBJHEAD1", p));
}

// For the rows on a picture numbered 0: the level shape is made with this list, and with these pieces, in place of its usual ones
static Bytes const *levelListForTest = nullptr;
static Bytes const *levelPiecesForTest = nullptr;

// The level shape's own picture list: one picture, "old.bmp", with the index 1 (five numbers, then the name ended by a 0 and padded to a whole 4)
static Bytes OldPictureList()
{
	Bytes p;

	AddInt(&p, 1);
	AddInt(&p, 0x2);
	AddInt(&p, 1);
	AddInt(&p, 0);
	AddInt(&p, 0);
	AddInt(&p, 0);
	p.insert(p.end(), { 'o', 'l', 'd', '.', 'b', 'm', 'p', 0 });
	return Chunk("BMPLSTST", p);
}

// The level's shape: header (objectCount objects), SHPEXTFL { SHPEXTFN (rescale, version 3, fileName), [EXTOBJNM], BMPLSTST, RIFFNAME }, old data, an old SHPPRPRO, a chunk of its own
static Bytes LevelShape(double rescale, std::vector<std::string> const &objects, std::string const &fileName = "C:\\shapes\\Pulse.RIF", std::string const &objectName = "", bool terminated = true)
{
	int32_t const box[6] = { 10, -10, 10, -10, 10, -10 };
	Bytes fn;

	AddDouble(&fn, rescale);
	AddInt(&fn, 3);

	if (terminated)
	{
		AddText(&fn, fileName);
	}
	else
	{
		fn.insert(fn.end(), fileName.begin(), fileName.end());
	}

	std::vector<Bytes> ext = { Chunk("SHPEXTFN", fn) };

	if (!objectName.empty())
	{
		Bytes on;

		AddInt(&on, 0);
		AddText(&on, objectName);
		ext.push_back(Chunk("EXTOBJNM", on));
	}

	ext.push_back(levelListForTest ? *levelListForTest : OldPictureList());
	ext.push_back(Blob("RIFFNAME", 12));

	Bytes const body = Join({ Header(1, 1, 17.0f, box, 5, objects), Chunk("SHPEXTFL", Join(ext)), Points({ 1, 1, 1 }), Blob("SHPCENTR", 0), Blob("SHPPRPRO", 13), Chunk("SHPMORPH", Blob("FRMMORPH", 14)), Blob("MYCHUNK1", 15) });

	return Chunk("REBSHAPE", body);
}

// A shape file: REBINFF2 { REBENVDT { [ENVSDSCL], RIFFNAME }, REBSHAPE x shapes }; each shape two points (100, -50, 7) and (-3, 3, 1001), a polygon chunk, a morph, a SHPPRPRO
static Bytes ShapeFile(int shapes, bool withScale, double scale, std::vector<std::string> const &objects = {}, int32_t pointsInHeader = 2, int32_t bigPoint = 100, bool fragments = false)
{
	std::vector<Bytes> env;

	if (withScale)
	{
		Bytes s;

		AddDouble(&s, scale);
		env.push_back(Chunk("ENVSDSCL", s));
	}

	env.push_back(Blob("RIFFNAME", 99));

	std::vector<Bytes> top = { Chunk("REBENVDT", Join(env)) };
	int32_t const box[6] = { bigPoint, -3, 3, -50, 1001, 1 };

	for (int i = 0; i < shapes; i++)
	{
		std::vector<Bytes> parts = { Header(pointsInHeader, 1, 1004.5f, box, 42, objects), Points({ bigPoint, -50, 7, -3, 3, 1001 }), Polygons(21), Chunk("SHPMORPH", Blob("FRMMORPH", 22)), Blob("SHPPRPRO", 23) };

		if (fragments)
		{
			Bytes sub;

			AddInt(&sub, 0);
			AddInt(&sub, 1);
			AddInt(&sub, 1);
			AddInt(&sub, 0);
			AddFloat(&sub, 8.0f);

			for (int32_t v : { 4, -4, 4, -4, 4, -4 })
			{
				AddInt(&sub, v);
			}

			Bytes loc;

			AddInt(&loc, 10);
			AddInt(&loc, -20);
			AddInt(&loc, 30);
			AddInt(&loc, 0);
			AddInt(&loc, 0);
			AddInt(&loc, 0);

			Bytes const subshape = Chunk("SUBSHAPE", Join({ Chunk("SUBSHPHD", sub), Points({ 2, -3, 5 }), Chunk("FRAGLOCN", loc) }));

			parts.push_back(Chunk("SHPFRAGS", subshape));
		}

		top.push_back(Chunk("REBSHAPE", Join(parts)));
	}

	for (std::string const &one : objects)
	{
		top.push_back(Object(one, 7));   // every shape here is number 7: an object is tied to the FIRST of them
	}

	return Chunk("REBINFF2", Join(top));
}

// The children of a whole chunk (name, start of payload, size)
struct Part
{
	std::string name;
	size_t at;
	size_t size;
};

static std::vector<Part> PartsOf(Bytes const &chunk, size_t from, size_t to)
{
	std::vector<Part> out;

	for (size_t at = from; at + 12 <= to; )
	{
		int32_t const size = IntAt(chunk, at + 8);

		if (size < 12 || at + (size_t)size > to)
		{
			out.push_back({ "BROKEN", at, 0 });
			break;
		}

		out.push_back({ std::string(chunk.data() + at, 8), at, (size_t)size });
		at += (size_t)size;
	}

	return out;
}

static Part Find(std::vector<Part> const &parts, char const *name)
{
	for (Part const &p : parts)
	{
		if (p.name == name)
		{
			return p;
		}
	}

	return { "", 0, 0 };
}

static int Count(std::vector<Part> const &parts, char const *name)
{
	int n = 0;

	for (Part const &p : parts)
	{
		n += p.name == name ? 1 : 0;
	}

	return n;
}

// A level shape that also holds pieces of its own (a SHPFRAGS with two SUBSHAPEs whose one chunk is marked 77 and 78), after its SHPMORPH: the update keeps or drops them, never reads them
static Bytes LevelShapeWithPieces(double rescale, std::vector<std::string> const &objects, std::string const &fileName = "C:\\shapes\\Pulse.RIF", std::string const &objectName = "")
{
	Bytes const plain = LevelShape(rescale, objects, fileName, objectName);
	std::vector<Part> const parts = PartsOf(plain, 12, plain.size());
	std::vector<Bytes> kids;

	for (Part const &part : parts)
	{
		kids.push_back(Bytes(plain.begin() + (std::ptrdiff_t)part.at, plain.begin() + (std::ptrdiff_t)(part.at + part.size)));
	}

	kids.push_back(levelPiecesForTest ? *levelPiecesForTest : Chunk("SHPFRAGS", Join({ Chunk("SUBSHAPE", Blob("SUBSHPHD", 77)), Chunk("SUBSHAPE", Blob("SUBSHPHD", 78)) })));   // each piece holds one chunk, so its chunks can be walked
	return Chunk("REBSHAPE", Join(kids));
}

static Bytes BytesOf(Bytes const &chunk, Part const &part)
{
	return Bytes(chunk.begin() + (std::ptrdiff_t)part.at, chunk.begin() + (std::ptrdiff_t)(part.at + part.size));
}

static std::string KeyOf(Bytes const &shape)
{
	std::string key;

	return ShapeUpdate_PiecesKey(shape, &key) ? key : std::string("<none>");
}

static void TestKey()
{
	Check(KeyOf(LevelShape(1.0, { "a" }, "C:\\shapes\\Pulse.RIF", "Obj")) == "pulse|obj", "the key is the file's name without .rif, a bar, the object's name, in lower case: " + KeyOf(LevelShape(1.0, { "a" }, "C:\\shapes\\Pulse.RIF", "Obj")));
	Check(KeyOf(LevelShape(1.0, { "a" }, "D:/other/PULSE.rif", "OBJ")) == "pulse|obj", "the same in any capitals and from any folder");
	Check(KeyOf(LevelShape(1.0, { "a" }, "Pulse.rif")) == "pulse|", "with no EXTOBJNM the key ends at the bar");
	Check(KeyOf(LevelShape(1.0, { "a" }, "Pulse.rif", "Obj")) != KeyOf(LevelShape(1.0, { "a" }, "Pulse.rif", "Other")), "another object of the same file is another key");

	// two shapes of one level that name the same file and object: ONE key (a level can hold two, as after a merge of levels): both are marked together
	Check(KeyOf(LevelShape(1.0, { "first" }, "Pulse.rif", "Obj")) == KeyOf(LevelShape(2.0, { "second", "third" }, "PULSE.RIF", "Obj")), "two shapes naming the same file and object have one key: a mark covers both, and each keeps its own pieces");

	// a shape that is not an outside one has none
	double const dummy = 0;
	int32_t const box[6] = { 10, -10, 10, -10, 10, -10 };
	Bytes const plain = Chunk("REBSHAPE", Join({ Header(1, 1, 17.0f, box, 5, { "a" }), Points({ 1, 1, 1 }) }));

	(void)dummy;
	Check(KeyOf(plain) == "<none>", "a shape with no SHPEXTFL has no key: nothing refreshes it, so nothing is marked");

	// names are hostile input: a control byte, the key's own bar, a name with no end, one past 255 letters
	Check(KeyOf(LevelShape(1.0, { "a" }, std::string("Pu\x01lse.rif"))) == "<none>", "a control byte in the file's name: no key");
	Check(KeyOf(LevelShape(1.0, { "a" }, "Pu|lse.rif")) == "<none>", "the bar in a name: no key (it is the key's own separator)");
	Check(KeyOf(LevelShape(1.0, { "a" }, "Pulse.rif", std::string("O\x1f") + "bj")) == "<none>", "a control byte in the object's name: no key");
	Check(KeyOf(LevelShape(1.0, { "a" }, "Pulse.rif", "Obj", false)) == "<none>", "a name with no end inside its chunk: no key (no byte is trusted to end a string)");
	Check(KeyOf(LevelShape(1.0, { "a" }, std::string(255, 'A') + ".rif")) == std::string(255, 'a') + "|", "a file name of 255 letters is the longest taken");
	Check(KeyOf(LevelShape(1.0, { "a" }, std::string(256, 'A') + ".rif")) == "<none>", "one letter more: no key");
}

static void TestKeep()
{
	Bytes const level = LevelShapeWithPieces(1.5, { "pulse01" });
	std::vector<Part> const levelParts = PartsOf(level, 12, level.size());
	Bytes const levelFrags = BytesOf(level, Find(levelParts, "SHPFRAGS"));
	Bytes const file = ShapeFile(1, true, 0.75, {}, 2, 100, true);   // the file's shape has pieces of its own too
	Bytes plainOut, keptOut;
	std::string why;

	// the update as it always was: the file's pieces replace the level's
	ShapeUpdateResult const plain = ShapeUpdate_Build(level, file, false, &plainOut, &why);
	ShapeUpdateResult const kept = ShapeUpdate_Build(level, file, false, 1, &keptOut, &why, nullptr, nullptr, true);

	Check(plain == ShapeUpdateResult::Done && kept == ShapeUpdateResult::Done, std::string("both updates are done: ") + ShapeUpdateWords(plain) + " / " + ShapeUpdateWords(kept));

	std::vector<Part> const plainParts = PartsOf(plainOut, 12, plainOut.size());
	std::vector<Part> const keptParts = PartsOf(keptOut, 12, keptOut.size());

	Check(Count(plainParts, "SHPFRAGS") == 1 && BytesOf(plainOut, Find(plainParts, "SHPFRAGS")) != levelFrags, "without the flag the file's pieces replace the level's");
	Check(Count(keptParts, "SHPFRAGS") == 1 && BytesOf(keptOut, Find(keptParts, "SHPFRAGS")) == levelFrags, "with the flag the level's SHPFRAGS is kept byte for byte, and the file's is not copied in");
	Check(BytesOf(keptOut, Find(keptParts, "SHPRAWVT")) == BytesOf(plainOut, Find(plainParts, "SHPRAWVT")) && BytesOf(keptOut, Find(keptParts, "SHPPOLYS")) == BytesOf(plainOut, Find(plainParts, "SHPPOLYS")) &&
		BytesOf(keptOut, Find(keptParts, "SHPHEAD1")) == BytesOf(plainOut, Find(plainParts, "SHPHEAD1")), "the rest of the shape is the update's as ever: points, polygons and header are the same as without the flag");

	std::multiset<std::string> plainNames, keptNames;

	for (Part const &part : plainParts) { plainNames.insert(part.name); }
	for (Part const &part : keptParts) { keptNames.insert(part.name); }

	Check(plainNames == keptNames && Count(keptParts, "BROKEN") == 0 && IntAt(keptOut, 8) == (int32_t)keptOut.size(), "the same chunks are there, with sizes that fit");

	// a file with no pieces: the level's are dropped as inteng does, and kept with the flag
	Bytes const bare = ShapeFile(1, true, 0.75, {}, 2, 100, false);
	Bytes bareOut, bareKept;

	Check(ShapeUpdate_Build(level, bare, false, 1, &bareOut, &why) == ShapeUpdateResult::Done && Count(PartsOf(bareOut, 12, bareOut.size()), "SHPFRAGS") == 0, "a file shape with no pieces wipes the level's without the flag");
	Check(ShapeUpdate_Build(level, bare, false, 1, &bareKept, &why, nullptr, nullptr, true) == ShapeUpdateResult::Done && BytesOf(bareKept, Find(PartsOf(bareKept, 12, bareKept.size()), "SHPFRAGS")) == levelFrags,
		"and keeps them with it");

	// a scale that would change: the shape is left as it is, said
	Bytes none;
	double before = 0, after = 0;
	ShapeUpdateResult const forced = ShapeUpdate_Build(level, ShapeFile(1, false, 0), true, 1, &none, &why, &before, &after, true);

	Check(forced == ShapeUpdateResult::PiecesKept && none.empty() && !why.empty(), "Take scale (forced: 1.0) on a shape of rescale 1.5 with its pieces kept: PiecesKept, nothing made, and it says why: " + why);
	Check(ShapeUpdate_Build(level, ShapeFile(1, false, 0), true, 1, &none, &why) == ShapeUpdateResult::Done, "the same without the flag is the update as ever");
	Check(ShapeUpdate_Build(LevelShapeWithPieces(1.5, {}), ShapeFile(1, true, 2.0), false, 0, &none, &why, nullptr, nullptr, true) == ShapeUpdateResult::PiecesKept, "a shape no object uses takes the file's scale: that changes it, so PiecesKept");
	Check(ShapeUpdate_Build(LevelShapeWithPieces(1.5, {}), ShapeFile(1, true, 1.5), false, 0, &none, &why, nullptr, nullptr, true) == ShapeUpdateResult::Done, "and the same scale changes nothing: done, pieces kept");
}

static std::set<std::string> Keys(Bytes const &image, std::string *said = nullptr)
{
	std::set<std::string> keys;
	std::string words;

	PiecesMark_Keys(image, &keys, &words);

	if (said)
	{
		*said = words;
	}

	return keys;
}

static void TestBody()
{
	std::set<std::string> const keys = { "a|b", "pulse|obj", "zz|yy" };
	Bytes body;
	std::set<std::string> back;
	std::string why;

	Check(PiecesMark_MakeBody(keys, &body) && body.size() % 4 == 0 && PiecesMark_ReadBody(body, &back, &why) && back == keys, "a body holding three keys reads back as they were, in whole numbers of 4 bytes");
	Check(IntAt(body, 0) == 1 && IntAt(body, 4) == 3, "its version is 1 and its count 3");

	struct Case
	{
		char const *name;
		Bytes body;
	};

	auto const mutated = [&](std::function<void(Bytes *)> const &change)
	{
		Bytes copy = body;

		change(&copy);
		return copy;
	};

	std::vector<Case> const hostile =
	{
		{ "version 2", mutated([](Bytes *b) { int32_t v = 2; memcpy(b->data(), &v, 4); }) },
		{ "count -1", mutated([](Bytes *b) { int32_t v = -1; memcpy(b->data() + 4, &v, 4); }) },
		{ "count 4097", mutated([](Bytes *b) { int32_t v = 4097; memcpy(b->data() + 4, &v, 4); }) },
		{ "count 4 over three keys", mutated([](Bytes *b) { int32_t v = 4; memcpy(b->data() + 4, &v, 4); }) },
		{ "count 2 over three keys (bytes left over)", mutated([](Bytes *b) { int32_t v = 2; memcpy(b->data() + 4, &v, 4); }) },
		{ "first key's length 2", mutated([](Bytes *b) { int32_t v = 2; memcpy(b->data() + 8, &v, 4); }) },
		{ "first key's length 512", mutated([](Bytes *b) { int32_t v = 512; memcpy(b->data() + 8, &v, 4); }) },
		{ "first key's length past the body", mutated([](Bytes *b) { int32_t v = 4000; memcpy(b->data() + 8, &v, 4); }) },
		{ "padding not zeros", mutated([](Bytes *b) { (*b)[8 + 4 + 3] = 'x'; }) },
		{ "a control byte in a key", mutated([](Bytes *b) { (*b)[8 + 4] = '\x01'; }) },
		{ "four bytes left over", mutated([](Bytes *b) { b->insert(b->end(), 4, '\0'); }) },
		{ "a size that is not whole numbers of 4", mutated([](Bytes *b) { b->pop_back(); }) },
		{ "empty", Bytes() },
		{ "only a version", mutated([](Bytes *b) { b->resize(4); }) },
	};

	for (Case const &one : hostile)
	{
		std::set<std::string> got = { "left over" };
		std::string reason;

		Check(!PiecesMark_ReadBody(one.body, &got, &reason) && got.empty() && !reason.empty(), std::string("a body that lies is refused with its reason, no key taken: ") + one.name + " (" + reason + ")");
	}

	// the same key twice
	{
		Bytes twice;
		auto put = [&](int32_t v) { twice.insert(twice.end(), (char const *)&v, (char const *)&v + 4); };

		put(1);
		put(2);
		put(3);
		twice.insert(twice.end(), { 'a', '|', 'b', 0 });
		put(3);
		twice.insert(twice.end(), { 'a', '|', 'b', 0 });

		std::set<std::string> got;
		std::string reason;

		Check(!PiecesMark_ReadBody(twice, &got, &reason) && got.empty(), "a key there twice is refused: " + reason);
	}

	Check(!PiecesMark_MakeBody({ "ab" }, &body) && !PiecesMark_MakeBody({ std::string("a\x01" "b") }, &body), "a key under 3 letters or with a control byte is not made");
}

// THE PARSER ON EVERY CUT AND EVERY CHANGED BYTE OF A GOOD BODY (run under the address sanitizer, tools/po/run-units-asan.sh, a read past the body is a report): the body cut at every length, and each of its
// bytes set in turn to 0, 1, 3, 0x20, 0x7f, 0x80 and 0xff. Whatever the answer, it never reads past the bytes it is given; when it says yes, every key it gives is a good one (3 to 511 bytes, no control byte).
static void TestEveryCut()
{
	std::set<std::string> const keys = { "a|b", "pulse|obj", "zz|yy" };
	Bytes body;

	PiecesMark_MakeBody(keys, &body);

	size_t tried = 0, said = 0, goodKeys = 0;

	for (size_t length = 0; length <= body.size(); length++)
	{
		// each body is a copy of its own size, so a read past its end is a read past a heap block
		Bytes cut(body.begin(), body.begin() + (std::ptrdiff_t)length);
		std::set<std::string> got;
		std::string why;
		bool const yes = PiecesMark_ReadBody(cut, &got, &why);

		tried++;
		said += yes ? 0 : (why.empty() ? 0 : 1);
		goodKeys += (yes && got == keys) ? 1 : 0;

		if (yes)
		{
			for (std::string const &key : got)
			{
				Check(key.size() >= 3 && key.size() <= kPiecesMarkKeyMost, "a key it gives is 3 to 511 bytes");
			}
		}
	}

	for (size_t at = 0; at < body.size(); at++)
	{
		for (unsigned char const value : { 0, 1, 3, 0x20, 0x7f, 0x80, 0xff })
		{
			Bytes changed = body;

			changed.shrink_to_fit();
			changed[at] = (char)value;

			std::set<std::string> got;
			std::string why;
			bool const yes = PiecesMark_ReadBody(changed, &got, &why);

			tried++;
			said += yes ? 0 : (why.empty() ? 0 : 1);

			if (yes)
			{
				for (std::string const &key : got)
				{
					bool plain = key.size() >= 3 && key.size() <= kPiecesMarkKeyMost;

					for (char const letter : key)
					{
						plain = plain && (unsigned char)letter >= 0x20;
					}

					Check(plain, "a key it gives is plain");
				}
			}
		}
	}

	Check(goodKeys == 1, "only the whole body gives its three keys, no cut of it does");
	Check(said > 0 && said + 1 <= tried, "every body it refuses says why (" + std::to_string((unsigned long long)said) + " of " + std::to_string((unsigned long long)tried) + " were refused)");
}

static Bytes Level(std::vector<Bytes> const &extraTop = {})
{
	std::vector<Bytes> top = { Chunk("REBENVDT", Blob("RIFFNAME", 1)), LevelShapeWithPieces(1.0, { "o" }, "Pulse.rif", "Obj") };

	top.insert(top.end(), extraTop.begin(), extraTop.end());
	return Chunk("REBINFF2", Join(top));
}

static void TestRecord()
{
	Bytes const level = Level();
	Bytes one, two, again, three;
	std::string why;

	Check(PiecesMark_Add(level, "pulse|obj", &one, &why) == AvpxDataResult::Done, "a level with no block: Add makes the block and the record: " + why);

	{
		std::vector<Part> const before = PartsOf(level, 12, level.size());
		std::vector<Part> const after = PartsOf(one, 12, one.size());
		bool same = after.size() == before.size() + 1 && after.back().name == "AVPXDATA" && IntAt(one, 8) == (int32_t)one.size() && Count(after, "BROKEN") == 0;

		for (size_t i = 0; same && i < before.size(); i++)
		{
			same = BytesOf(level, before[i]) == BytesOf(one, after[i]);
		}

		Check(same, "every other top chunk is as it was, byte for byte, and AVPXDATA is last, with the file's own size right");
	}

	Check(Keys(one) == std::set<std::string>({ "pulse|obj" }), "the key is read back");
	Check(PiecesMark_Add(one, "pulse|obj", &again, &why) == AvpxDataResult::Done && again == one, "the same key again changes nothing, byte for byte");
	Check(PiecesMark_Add(one, "a|b", &two, &why) == AvpxDataResult::Done && Keys(two) == std::set<std::string>({ "a|b", "pulse|obj" }), "another key is added, the two kept in order");
	Check(Keys(Level()) == std::set<std::string>(), "a level with no block has no keys, and says nothing is wrong");

	// the block's other records stay
	{
		Bytes water;

		AddInt(&water, 5);
		AddInt(&water, 6);

		Bytes const withWater = Level({ Chunk("AVPXDATA", Chunk("AVPXWATR", water)) });
		Bytes made;

		Check(PiecesMark_Add(withWater, "pulse|obj", &made, &why) == AvpxDataResult::Done, "a block that holds another kind of record: " + why);

		AvpxBlock block;

		Check(AvpxData_FromImage(made, &block) && block.records.size() == 2 && block.records[0].kind == "AVPXWATR" && block.records[1].kind == "AVPXPCES" && block.records[0].bytes == Chunk("AVPXWATR", water),
			"the other record is kept as it was, first, and the mark's after it");
	}

	// a block that can't be walked, two blocks, a record that can't be read: refused, nothing written over them
	{
		Bytes junk;

		AddInt(&junk, 1);

		Bytes const damaged = Level({ Chunk("AVPXDATA", junk) });
		Bytes out = { 'u', 'n', 't', 'o', 'u', 'c', 'h', 'e', 'd' };
		std::string said;

		Check(PiecesMark_Add(damaged, "pulse|obj", &out, &why) != AvpxDataResult::Done && out.size() == 9 && !why.empty(), "an AVPXDATA whose insides can't be walked: Add is refused and writes nothing: " + why);
		Keys(damaged, &said);
		Check(Keys(damaged, &said).empty() && !said.empty(), "and reading it honours no mark and says why: " + said);

		Bytes const twice = Level({ Chunk("AVPXDATA", Chunk("AVPXWATR", Bytes(8, 0))), Chunk("AVPXDATA", Chunk("AVPXWATR", Bytes(8, 0))) });

		Check(PiecesMark_Add(twice, "pulse|obj", &out, &why) != AvpxDataResult::Done && out.size() == 9, "two AVPXDATA: refused: " + why);

		Bytes bad;

		AddInt(&bad, 2);   // a version this does not know
		AddInt(&bad, 0);

		Bytes const odd = Level({ Chunk("AVPXDATA", Chunk("AVPXPCES", bad)) });

		Check(PiecesMark_Add(odd, "pulse|obj", &out, &why) == AvpxDataResult::BadRecord && out.size() == 9 && why.find("left as it is") != std::string::npos, "an AVPXPCES record this can't read is never written over: " + why);
		Check(Keys(odd, &said).empty() && said.find("version") != std::string::npos, "and it is read as no mark, saying its version is the reason: " + said);
	}

	Check(PiecesMark_Add(level, "ab", &three, &why) == AvpxDataResult::BadRecord && PiecesMark_Add(level, std::string(600, 'x'), &three, &why) == AvpxDataResult::BadRecord, "a key too short or too long is refused");
}

// ---- NO PICTURE NUMBERED 0 in the update (picture_zero.h): what comes out of ShapeUpdate_Build numbers no picture 0, in what came from the file and in what the level kept

// A picture list (BMPNAMES or BMPLSTST): each picture's index and name
static Bytes PictureList(char const *chunkName, std::vector<std::pair<int32_t, std::string> > const &pictures)
{
	Bytes p;

	AddInt(&p, (int32_t)pictures.size());

	for (std::pair<int32_t, std::string> const &one : pictures)
	{
		AddInt(&p, 0x2);
		AddInt(&p, one.first);
		AddInt(&p, 0);
		AddInt(&p, 0);
		AddInt(&p, 0);
		AddText(&p, one.second);
	}

	return Chunk(chunkName, p);
}

// A shape file whose list numbers from 0: "zero.bmp" is 0, "one.bmp" is 1. Its one polygon is a textured one (type 21) and names picture 0
static Bytes FileNumberingFromZero()
{
	int32_t const box[6] = { 100, -3, 3, -50, 1001, 1 };
	Bytes const env = Chunk("REBENVDT", Join({ Blob("RIFFNAME", 99), PictureList("BMPNAMES", { { 0, "zero.bmp" }, { 1, "one.bmp" } }) }));
	Bytes const shape = Chunk("REBSHAPE", Join({ Header(2, 1, 1004.5f, box, 42, {}), Points({ 100, -50, 7, -3, 3, 1001 }), Polygons(21), Chunk("SHPMORPH", Blob("FRMMORPH", 22)), Blob("SHPPRPRO", 23) }));

	return Chunk("REBINFF2", Join({ env, shape }));
}

// The name the picture `number` has in the shape's own list, "" when no entry has it; and the picture number its first polygon names (-1: none found)
static std::string PictureNameIn(Bytes const &shape, host::PictureZeroSpace const &space, int32_t number)
{
	int32_t const count = IntAt(shape, space.list.at) & 0xffff;
	size_t at = space.list.at + 4;

	for (int32_t i = 0; i < count && at + 24 <= space.list.at + space.list.size; i++)
	{
		std::string const name(shape.data() + at + 20);

		if (IntAt(shape, at + 4) == number)
		{
			return name;
		}

		at += 20 + name.size() + (4 - name.size() % 4);
	}

	return std::string();
}

static void CheckNoPictureZero(Bytes const &made, size_t polygonChunks, char const *what)
{
	host::PictureZeroSpace space;
	bool ownList = false;
	std::string why;
	bool const walked = host::PictureZero_SpaceOfShape(made, 0, made.size(), &space, &ownList, &why) && ownList && space.polygons.size() == polygonChunks;

	Check(walked, std::string(what) + ": the shape that comes out has its own list and its polygons");

	if (!walked)
	{
		return;
	}

	bool everyOne = true;

	for (host::PictureZeroSpan const &polygons : space.polygons)
	{
		int32_t const number = IntAt(made, polygons.at + 12) & 0x7fff;

		everyOne = everyOne && number != 0 && PictureNameIn(made, space, number) == "zero.bmp";
	}

	Check(everyOne, std::string(what) + ": every polygon that named picture 0 names another number, and that number is still \"zero.bmp\"");
	Check(PictureNameIn(made, space, 0).empty(), std::string(what) + ": no entry of its list has the number 0");
}

static void TestNoPictureZero()
{
	printf("the update and a picture numbered 0\n");

	Bytes const file = FileNumberingFromZero();
	std::string why;

	{
		// the level's list holds other names ("old.bmp"): the update takes the file's list
		Bytes out;

		Check(ShapeUpdate_Build(LevelShape(1.0, { "obj" }), file, false, 1, &out, &why) == ShapeUpdateResult::Done, "a level shape with another list is brought up to date from the file");
		CheckNoPictureZero(out, 1, "the file's list taken");
	}

	{
		// the level's list holds the same names, with "zero.bmp" still numbered 0 (a level made before this rule): the made shape's list is the file's, with the flags of the level's entries of the same names
		Bytes const same = PictureList("BMPLSTST", { { 0, "zero.bmp" }, { 1, "one.bmp" } });
		Bytes out;

		levelListForTest = &same;
		Check(ShapeUpdate_Build(LevelShape(1.0, { "obj" }), file, false, 1, &out, &why) == ShapeUpdateResult::Done, "a level shape whose own list numbers the same picture 0 is brought up to date");
		levelListForTest = nullptr;
		CheckNoPictureZero(out, 1, "the level's list of the same names");
	}

	{
		// the same level shape with a piece of its own whose polygon names 0, and its pieces kept
		Bytes const same = PictureList("BMPLSTST", { { 0, "zero.bmp" }, { 1, "one.bmp" } });
		Bytes const pieces = Chunk("SHPFRAGS", Chunk("SUBSHAPE", Join({ Blob("SUBSHPHD", 77), Polygons(21) })));
		Bytes out;

		levelListForTest = &same;
		levelPiecesForTest = &pieces;
		Check(ShapeUpdate_Build(LevelShapeWithPieces(1.0, { "obj" }), file, false, 1, &out, &why, nullptr, nullptr, true) == ShapeUpdateResult::Done, "the same with the level's own pieces kept");
		levelListForTest = nullptr;
		levelPiecesForTest = nullptr;
		CheckNoPictureZero(out, 2, "the level's pieces kept");
	}
}

// One whole SHPPOLYS record of a textured polygon (type 21) that names the picture `picture`
static Bytes PolygonNaming(int32_t picture)
{
	Bytes p(36, 0);
	int32_t const type = 21;

	memcpy(p.data(), &type, 4);
	memcpy(p.data() + 12, &picture, 4);
	return Chunk("SHPPOLYS", p);
}

// The picture NAMES the polygons of the shape's kept pieces name, one a piece, by the shape's own list ("" for a number the list does not hold)
static std::vector<std::string> NamesOfThePieces(Bytes const &made)
{
	std::vector<std::string> names;
	host::PictureZeroSpace space;
	bool ownList = false;

	if (!host::PictureZero_SpaceOfShape(made, 0, made.size(), &space, &ownList, nullptr) || !ownList)
	{
		return names;
	}

	Part const frags = Find(PartsOf(made, 12, made.size()), "SHPFRAGS");

	if (frags.size == 0)
	{
		return names;
	}

	for (Part const &piece : PartsOf(made, frags.at + 12, frags.at + frags.size))
	{
		Part const polygons = Find(PartsOf(made, piece.at + 12, piece.at + piece.size), "SHPPOLYS");

		names.push_back(polygons.size >= 12 + 36 ? PictureNameIn(made, space, IntAt(made, polygons.at + 12 + 12) & 0x7fff) : std::string("(no polygons)"));
	}

	return names;
}

// THE PIECES THE LEVEL KEEPS NAME PICTURES BY THE LEVEL'S COPY OF THE LIST; the made shape holds the FILE's list. A kept piece must go on naming the same PICTURE (by its name)
// when the file numbers that picture otherwise; a kept piece whose picture the file's list does not hold has no number to take: the update of that shape is refused, in words
static void TestKeptPiecesAndTheList()
{
	printf("the update, the level's kept pieces and a file that numbers its pictures otherwise\n");

	Bytes const levelList = PictureList("BMPLSTST", { { 1, "a.bmp" }, { 2, "b.bmp" } });
	Bytes const pieces = Chunk("SHPFRAGS", Join({ Chunk("SUBSHAPE", Join({ Blob("SUBSHPHD", 77), PolygonNaming(1) })), Chunk("SUBSHAPE", Join({ Blob("SUBSHPHD", 78), PolygonNaming(2) })) }));
	int32_t const box[6] = { 100, -3, 3, -50, 1001, 1 };
	Bytes const shape = Chunk("REBSHAPE", Join({ Header(2, 1, 1004.5f, box, 42, {}), Points({ 100, -50, 7, -3, 3, 1001 }), PolygonNaming(2), Chunk("SHPMORPH", Blob("FRMMORPH", 22)), Blob("SHPPRPRO", 23) }));
	std::string why;

	{
		// the file holds both pictures under other numbers: b.bmp is 1, a.bmp is 2
		Bytes const file = Chunk("REBINFF2", Join({ Chunk("REBENVDT", Join({ Blob("RIFFNAME", 99), PictureList("BMPNAMES", { { 1, "b.bmp" }, { 2, "a.bmp" } }) })), shape }));
		Bytes out;

		levelListForTest = &levelList;
		levelPiecesForTest = &pieces;

		ShapeUpdateResult const result = ShapeUpdate_Build(LevelShapeWithPieces(1.0, { "obj" }), file, false, 1, &out, &why, nullptr, nullptr, true);

		levelListForTest = nullptr;
		levelPiecesForTest = nullptr;

		std::vector<std::string> const names = NamesOfThePieces(out);

		Check(result == ShapeUpdateResult::Done && names.size() == 2, "a level shape with two kept pieces is brought up to date from a file that numbers the same two pictures the other way round");
		Check(names.size() == 2 && names[0] == "a.bmp", "the piece that named a.bmp still names a.bmp (it is \"" + (names.empty() ? std::string() : names[0]) + "\")");
		Check(names.size() == 2 && names[1] == "b.bmp", "the piece that named b.bmp still names b.bmp (it is \"" + (names.size() < 2 ? std::string() : names[1]) + "\")");
	}

	{
		// the file's list does not hold b.bmp at all: the piece that names it has no number to take
		Bytes const file = Chunk("REBINFF2", Join({ Chunk("REBENVDT", Join({ Blob("RIFFNAME", 99), PictureList("BMPNAMES", { { 1, "c.bmp" }, { 2, "a.bmp" } }) })), shape }));
		Bytes out;

		levelListForTest = &levelList;
		levelPiecesForTest = &pieces;
		why.clear();

		ShapeUpdateResult const result = ShapeUpdate_Build(LevelShapeWithPieces(1.0, { "obj" }), file, false, 1, &out, &why, nullptr, nullptr, true);

		levelListForTest = nullptr;
		levelPiecesForTest = nullptr;

		Check(result != ShapeUpdateResult::Done && out.empty() && why.find("b.bmp") != std::string::npos && why.find("Remove the pieces") != std::string::npos,
			"a kept piece names a picture the file's list does not hold: the update of the shape is refused, and the words name the picture and the step that lets it be brought up to date (" + why + ")");
	}

	{
		// the control: the file holds the level's very list: the pieces name what they named, and nothing is refused
		Bytes const file = Chunk("REBINFF2", Join({ Chunk("REBENVDT", Join({ Blob("RIFFNAME", 99), PictureList("BMPNAMES", { { 1, "a.bmp" }, { 2, "b.bmp" } }) })), shape }));
		Bytes out;

		levelListForTest = &levelList;
		levelPiecesForTest = &pieces;

		ShapeUpdateResult const result = ShapeUpdate_Build(LevelShapeWithPieces(1.0, { "obj" }), file, false, 1, &out, &why, nullptr, nullptr, true);

		levelListForTest = nullptr;
		levelPiecesForTest = nullptr;

		std::vector<std::string> const names = NamesOfThePieces(out);

		Check(result == ShapeUpdateResult::Done && names.size() == 2 && names[0] == "a.bmp" && names[1] == "b.bmp", "the control: a file with the level's very list leaves the pieces naming what they named");
	}
}

// One whole SHPPOLYS record of a polygon of this type with this colour word
static Bytes PolygonOf(int32_t type, int32_t colour)
{
	Bytes p(36, 0);

	memcpy(p.data(), &type, 4);
	memcpy(p.data() + 12, &colour, 4);
	return Chunk("SHPPOLYS", p);
}

// A picture list whose entries are given with their flags (0x800: "not on this machine", which the game passes over)
static Bytes PictureListWithFlags(char const *chunkName, std::vector<std::tuple<int32_t, int32_t, std::string> > const &pictures)
{
	Bytes p;

	AddInt(&p, (int32_t)pictures.size());

	for (std::tuple<int32_t, int32_t, std::string> const &one : pictures)
	{
		AddInt(&p, std::get<0>(one));
		AddInt(&p, std::get<1>(one));
		AddInt(&p, 0);
		AddInt(&p, 0);
		AddInt(&p, 0);
		AddText(&p, std::get<2>(one));
	}

	return Chunk(chunkName, p);
}

// The colour word of the first polygon of each kept piece of the made shape, in their order (-1 for a piece with no polygons)
static std::vector<int32_t> ColoursOfThePieces(Bytes const &made)
{
	std::vector<int32_t> colours;
	Part const frags = Find(PartsOf(made, 12, made.size()), "SHPFRAGS");

	if (frags.size == 0)
	{
		return colours;
	}

	for (Part const &piece : PartsOf(made, frags.at + 12, frags.at + frags.size))
	{
		Part const polygons = Find(PartsOf(made, piece.at + 12, piece.at + piece.size), "SHPPOLYS");

		colours.push_back(polygons.size >= 12 + 36 ? IntAt(made, polygons.at + 12 + 12) : -1);
	}

	return colours;
}

// The update of a level shape whose list and kept pieces are these, from this file, with the pieces kept
static ShapeUpdateResult UpdateKeeping(Bytes const &levelList, Bytes const &pieces, Bytes const &file, Bytes *out, std::string *why)
{
	levelListForTest = &levelList;
	levelPiecesForTest = &pieces;
	why->clear();

	ShapeUpdateResult const result = ShapeUpdate_Build(LevelShapeWithPieces(1.0, { "obj" }), file, false, 1, out, why, nullptr, nullptr, true);

	levelListForTest = nullptr;
	levelPiecesForTest = nullptr;
	return result;
}

// What the rows above leave of the kept pieces: only the picture's own bits move; what names no picture is left; the shape's own polygons are the file's; what can't be
// kept on its picture refuses the shape; and the picture a number shows is the game's (the last entry of that number that is not passed over)
static void TestKeptPiecesEdges()
{
	printf("the update and the level's kept pieces: what moves, what is left, what is refused\n");

	int32_t const box[6] = { 100, -3, 3, -50, 1001, 1 };
	Bytes const shape = Chunk("REBSHAPE", Join({ Header(2, 1, 1004.5f, box, 42, {}), Points({ 100, -50, 7, -3, 3, 1001 }), PolygonNaming(2), Chunk("SHPMORPH", Blob("FRMMORPH", 22)), Blob("SHPPRPRO", 23) }));
	Bytes const levelList = PictureList("BMPLSTST", { { 1, "a.bmp" }, { 2, "b.bmp" } });
	Bytes const otherWayRound = Chunk("REBINFF2", Join({ Chunk("REBENVDT", Join({ Blob("RIFFNAME", 99), PictureList("BMPNAMES", { { 1, "b.bmp" }, { 2, "a.bmp" } }) })), shape }));
	Bytes const sameList = Chunk("REBINFF2", Join({ Chunk("REBENVDT", Join({ Blob("RIFFNAME", 99), PictureList("BMPNAMES", { { 1, "a.bmp" }, { 2, "b.bmp" } }) })), shape }));
	std::string why;

	{
		// four pieces: one names a.bmp with the number 5 in the bits above the picture's; one says it names none (0x8000); one is not textured; one names a number the list lacks
		Bytes const pieces = Chunk("SHPFRAGS", Join({ Chunk("SUBSHAPE", Join({ Blob("SUBSHPHD", 77), PolygonOf(21, 0x00050001) })), Chunk("SUBSHAPE", Join({ Blob("SUBSHPHD", 78), PolygonOf(21, 0x8001) })),
			Chunk("SUBSHAPE", Join({ Blob("SUBSHPHD", 79), PolygonOf(1, 1) })), Chunk("SUBSHAPE", Join({ Blob("SUBSHPHD", 80), PolygonOf(21, 7) })) }));
		Bytes out;
		ShapeUpdateResult const result = UpdateKeeping(levelList, pieces, otherWayRound, &out, &why);
		std::vector<int32_t> const colours = ColoursOfThePieces(out);
		Part const own = Find(PartsOf(out, 12, out.size()), "SHPPOLYS");

		Check(result == ShapeUpdateResult::Done && colours.size() == 4, "four kept pieces, a file that numbers the two pictures the other way round: brought up to date (" + why + ")");
		Check(colours.size() == 4 && colours[0] == 0x00050002, "the piece that named a.bmp names its new number, 2, and keeps the bits above the picture's");
		Check(colours.size() == 4 && colours[1] == 0x8001, "a polygon that says it names no picture is left");
		Check(colours.size() == 4 && colours[2] == 1, "a polygon of a type that is not textured is left");
		Check(colours.size() == 4 && colours[3] == 7, "a polygon that names a number the level's list did not hold is left");
		Check(own.size >= 12 + 36 && IntAt(out, own.at + 12 + 12) == 2, "the shape's own polygon is the file's, as the file has it");
	}

	{
		Bytes const lacksB = Chunk("REBINFF2", Join({ Chunk("REBENVDT", Join({ Blob("RIFFNAME", 99), PictureList("BMPNAMES", { { 1, "c.bmp" }, { 2, "a.bmp" } }) })), shape }));
		Bytes const pieces = Chunk("SHPFRAGS", Chunk("SUBSHAPE", Join({ Blob("SUBSHPHD", 77), PolygonNaming(2) })));
		Bytes out;

		Check(UpdateKeeping(levelList, pieces, lacksB, &out, &why) == ShapeUpdateResult::BadFile && out.empty(), "a kept piece's picture the file's list lacks: the result is that the file is refused, and no shape comes out");
	}

	{
		// a kept piece with a texture animation
		Bytes const pieces = Chunk("SHPFRAGS", Chunk("SUBSHAPE", Join({ Blob("SUBSHPHD", 77), PolygonNaming(1), Blob("TEXTANIM", 0) })));
		Bytes out;

		ShapeUpdateResult const refused = UpdateKeeping(levelList, pieces, otherWayRound, &out, &why);

		Check(refused == ShapeUpdateResult::BadFile && out.empty() && why.find("TEXTANIM") != std::string::npos,
			"a kept piece with a texture animation, and a file that numbers a picture otherwise: refused, the words say why (" + why + ")");
		Check(UpdateKeeping(levelList, pieces, sameList, &out, &why) == ShapeUpdateResult::Done, "the same piece, and a file with the level's very list: brought up to date");
	}

	{
		// a kept piece that keeps its own picture names
		Bytes const pieces = Chunk("SHPFRAGS", Chunk("SUBSHAPE", Join({ Blob("SUBSHPHD", 77), PolygonNaming(1), Blob("SHPTEXFN", 0) })));
		Bytes out;

		ShapeUpdateResult const refused = UpdateKeeping(levelList, pieces, otherWayRound, &out, &why);

		Check(refused == ShapeUpdateResult::BadFile && out.empty() && why.find("SHPTEXFN") != std::string::npos,
			"a kept piece with its own picture names that would have to be renumbered: refused, the words say why (" + why + ")");
		Check(UpdateKeeping(levelList, pieces, sameList, &out, &why) == ShapeUpdateResult::Done, "the same piece, and a file with the level's very list: brought up to date");
	}

	{
		// only one of the two shapes has a list of its own
		Bytes const pieces = Chunk("SHPFRAGS", Chunk("SUBSHAPE", Join({ Blob("SUBSHPHD", 77), PolygonNaming(1) })));
		Bytes const noNames = Chunk("REBINFF2", Join({ Chunk("REBENVDT", Blob("RIFFNAME", 99)), shape }));
		Bytes const notAList = Blob("BMNAMVER", 1);
		Bytes out;

		ShapeUpdateResult const noList = UpdateKeeping(levelList, pieces, noNames, &out, &why);

		Check(noList == ShapeUpdateResult::BadFile && out.empty() && !why.empty(),
			"the level's shape has a list, the file gives none, and a kept piece names a picture: refused (" + why + ")");
		ShapeUpdateResult const newList = UpdateKeeping(notAList, pieces, otherWayRound, &out, &why);

		Check(newList == ShapeUpdateResult::BadFile && out.empty() && !why.empty(),
			"the level's shape has no list of its own, the file gives one, and a kept piece names a picture: refused (" + why + ")");
	}

	{
		// two entries of one number: the game shows the LAST one it does not pass over
		Bytes const twice = PictureListWithFlags("BMPLSTST", { std::make_tuple(2, 1, std::string("x.bmp")), std::make_tuple(2, 1, std::string("a.bmp")), std::make_tuple(0x802, 1, std::string("n.bmp")),
			std::make_tuple(2, 2, std::string("b.bmp")) });
		Bytes const file = Chunk("REBINFF2", Join({ Chunk("REBENVDT", Join({ Blob("RIFFNAME", 99), PictureList("BMPNAMES", { { 5, "a.bmp" }, { 6, "x.bmp" }, { 7, "b.bmp" }, { 8, "n.bmp" } }) })), shape }));
		Bytes const pieces = Chunk("SHPFRAGS", Join({ Chunk("SUBSHAPE", Join({ Blob("SUBSHPHD", 77), PolygonNaming(1) })), Chunk("SUBSHAPE", Join({ Blob("SUBSHPHD", 78), PolygonNaming(2) })) }));
		Bytes out;
		ShapeUpdateResult const result = UpdateKeeping(twice, pieces, file, &out, &why);
		std::vector<int32_t> const colours = ColoursOfThePieces(out);

		Check(result == ShapeUpdateResult::Done && colours.size() == 2 && colours[0] == 5 && colours[1] == 7,
			"a level list with three entries numbered 1 (x.bmp, a.bmp, and one the game passes over): the piece that named 1 names a.bmp's number in the file, 5 (" + why + ")");
	}

	// A KEPT POLYGON THAT SHOWED NO PICTURE (its number is one the level's list shows nothing for: the game draws it as a line) goes on showing none. Where the made
	// list shows a picture under its number, it gets the lowest number from 1 that no entry of the made list holds.
	{
		Bytes const pieces = Chunk("SHPFRAGS", Chunk("SUBSHAPE", Join({ Blob("SUBSHPHD", 77), PolygonOf(21, 0x00050007) })));
		Bytes const fileWithSeven = Chunk("REBINFF2", Join({ Chunk("REBENVDT", Join({ Blob("RIFFNAME", 99), PictureList("BMPNAMES", { { 1, "a.bmp" }, { 2, "b.bmp" }, { 7, "c.bmp" } }) })), shape }));
		Bytes out;
		ShapeUpdateResult const result = UpdateKeeping(levelList, pieces, fileWithSeven, &out, &why);
		std::vector<int32_t> const colours = ColoursOfThePieces(out);
		int32_t const got = colours.size() == 1 ? colours[0] : -1;

		Check(result == ShapeUpdateResult::Done && got == 0x00050003, "a kept polygon naming 7, which the level's list showed nothing for, and a file whose list shows c.bmp under 7: "
			"it names 3, the lowest number the made list holds no entry for, its other bits kept (colour " + std::to_string(got) + "; " + why + ")");
	}

	{
		// the file's list holds n.bmp under 3 as an entry the game passes over (0x800; that bit of the made list's entry is the file's): the number it holds is not free
		Bytes const pieces = Chunk("SHPFRAGS", Join({ Chunk("SUBSHAPE", Join({ Blob("SUBSHPHD", 77), PolygonNaming(7) })), Chunk("SUBSHAPE", Join({ Blob("SUBSHPHD", 78), PolygonNaming(3) })) }));
		Bytes const file = Chunk("REBINFF2", Join({ Chunk("REBENVDT", Join({ Blob("RIFFNAME", 99), PictureListWithFlags("BMPNAMES", { std::make_tuple(2, 1, std::string("a.bmp")),
			std::make_tuple(2, 2, std::string("b.bmp")), std::make_tuple(0x802, 3, std::string("n.bmp")), std::make_tuple(2, 7, std::string("c.bmp")) }) })), shape }));
		Bytes out;
		ShapeUpdateResult const result = UpdateKeeping(levelList, pieces, file, &out, &why);
		std::vector<int32_t> const colours = ColoursOfThePieces(out);
		int32_t const first = colours.size() == 2 ? colours[0] : -1, second = colours.size() == 2 ? colours[1] : -1;

		Check(result == ShapeUpdateResult::Done && first == 4, "the made list holds 3 as an entry the game passes over: the polygon that named 7 gets 4, not 3 (colour " + std::to_string(first) + "; " + why + ")");
		Check(result == ShapeUpdateResult::Done && second == 3, "and a polygon naming 3, which neither list shows a picture for, is left (colour " + std::to_string(second) + ")");
	}

	{
		// such a polygon in a piece that keeps its own picture names: it would have to be renumbered, so the shape is refused
		Bytes const pieces = Chunk("SHPFRAGS", Chunk("SUBSHAPE", Join({ Blob("SUBSHPHD", 77), PolygonNaming(7), Blob("SHPTEXFN", 0) })));
		Bytes const fileWithSeven = Chunk("REBINFF2", Join({ Chunk("REBENVDT", Join({ Blob("RIFFNAME", 99), PictureList("BMPNAMES", { { 1, "a.bmp" }, { 2, "b.bmp" }, { 7, "c.bmp" } }) })), shape }));
		Bytes out;
		ShapeUpdateResult const refused = UpdateKeeping(levelList, pieces, fileWithSeven, &out, &why);

		Check(refused == ShapeUpdateResult::BadFile && out.empty() && why.find("SHPTEXFN") != std::string::npos,
			"a kept polygon that showed no picture, in a piece with its own picture names, and a file that shows a picture under its number: refused, the words say why (" + why + ")");
	}

	{
		// no number left: the made list holds an entry under every number from 1 to 4095
		std::vector<std::pair<int32_t, std::string> > every;

		for (int32_t n = 1; n <= 4095; n++)
		{
			every.push_back(std::make_pair(n, "p" + std::to_string(n) + ".bmp"));
		}

		Bytes const oneList = PictureList("BMPLSTST", { { 1, "p1.bmp" } });
		Bytes const pieces = Chunk("SHPFRAGS", Chunk("SUBSHAPE", Join({ Blob("SUBSHPHD", 77), PolygonNaming(7) })));
		Bytes const full = Chunk("REBINFF2", Join({ Chunk("REBENVDT", Join({ Blob("RIFFNAME", 99), PictureList("BMPNAMES", every) })), shape }));
		Bytes out;
		ShapeUpdateResult const refused = UpdateKeeping(oneList, pieces, full, &out, &why);

		Check(refused == ShapeUpdateResult::BadFile && out.empty() && why.find("no number") != std::string::npos,
			"a kept polygon that showed no picture, and a file whose list holds every number from 1 to 4095: refused, the words say why (" + why + ")");
	}
}

// The kept pieces on LONG lists: a list is a stranger's and may hold tens of thousands of entries, and a piece thousands of polygons. The work must not grow with the
// list's length squared: a level made so must not make its open stand still
static void TestKeptPiecesOnLongLists()
{
	printf("the update and the level's kept pieces: long lists are done in a short time\n");

	int32_t const many = 30000, polygonCount = 2000;
	std::vector<std::pair<int32_t, std::string> > levelPictures, filePictures;

	for (int32_t i = 0; i < many; i++)
	{
		// the level numbers its pictures from 1, the file the same pictures from 2: every number moves by one
		levelPictures.push_back(std::make_pair(i + 1, "p" + std::to_string(i) + ".bmp"));
		filePictures.push_back(std::make_pair(i + 2, "p" + std::to_string(i) + ".bmp"));
	}

	Bytes polygons((size_t)polygonCount * 36, 0);

	for (int32_t i = 0; i < polygonCount; i++)
	{
		int32_t const type = 21, colour = (i * 13) % many + 1;

		memcpy(polygons.data() + (size_t)i * 36, &type, 4);
		memcpy(polygons.data() + (size_t)i * 36 + 12, &colour, 4);
	}

	int32_t const box[6] = { 100, -3, 3, -50, 1001, 1 };
	Bytes const shape = Chunk("REBSHAPE", Join({ Header(2, 1, 1004.5f, box, 42, {}), Points({ 100, -50, 7, -3, 3, 1001 }), PolygonNaming(2), Chunk("SHPMORPH", Blob("FRMMORPH", 22)), Blob("SHPPRPRO", 23) }));
	Bytes const levelList = PictureList("BMPLSTST", levelPictures);
	Bytes const file = Chunk("REBINFF2", Join({ Chunk("REBENVDT", Join({ Blob("RIFFNAME", 99), PictureList("BMPNAMES", filePictures) })), shape }));
	Bytes const pieces = Chunk("SHPFRAGS", Chunk("SUBSHAPE", Join({ Blob("SUBSHPHD", 77), Chunk("SHPPOLYS", polygons) })));
	Bytes out;
	std::string why;
	std::chrono::steady_clock::time_point const began = std::chrono::steady_clock::now();
	ShapeUpdateResult const result = UpdateKeeping(levelList, pieces, file, &out, &why);
	long long const took = (long long)std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - began).count();
	Part const frags = Find(PartsOf(out, 12, out.size()), "SHPFRAGS");
	bool moved = result == ShapeUpdateResult::Done && frags.size != 0;

	if (moved)
	{
		std::vector<Part> const inPiece = PartsOf(out, frags.at + 12, frags.at + frags.size);
		Part const made = inPiece.empty() ? Part() : Find(PartsOf(out, inPiece[0].at + 12, inPiece[0].at + inPiece[0].size), "SHPPOLYS");

		moved = made.size == 12 + (size_t)polygonCount * 36;

		for (int32_t i = 0; moved && i < polygonCount; i++)
		{
			moved = IntAt(out, made.at + 12 + (size_t)i * 36 + 12) == (i * 13) % many + 2;
		}
	}

	Check(moved, "two lists of 30,000 pictures that number each one otherwise, and a kept piece of 2,000 polygons: every polygon names its picture's new number (" + why + ")");
	Check(took < 3000, "and it takes a short time: under 3 seconds (" + std::to_string(took) + " ms)");

	{
		// the case that cost the most when a list was walked at every look: the file holds the level's very list (so every entry is looked up, none ends the search early),
		// and the kept piece holds an animation (so the two lists are compared entry by entry)
		Bytes const sameFile = Chunk("REBINFF2", Join({ Chunk("REBENVDT", Join({ Blob("RIFFNAME", 99), PictureList("BMPNAMES", levelPictures) })), shape }));
		Bytes const animated = Chunk("SHPFRAGS", Chunk("SUBSHAPE", Join({ Blob("SUBSHPHD", 77), Chunk("SHPPOLYS", polygons), Blob("TEXTANIM", 0) })));
		Bytes same;
		std::chrono::steady_clock::time_point const sameBegan = std::chrono::steady_clock::now();
		ShapeUpdateResult const sameResult = UpdateKeeping(levelList, animated, sameFile, &same, &why);
		long long const sameTook = (long long)std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - sameBegan).count();

		Check(sameResult == ShapeUpdateResult::Done, "the same lists in the level and the file, and a kept piece with an animation: brought up to date (" + why + ")");
		Check(sameTook < 3000, "and it takes a short time: under 3 seconds (" + std::to_string(sameTook) + " ms; walking the list at every look took its length squared)");
	}

	{
		// an empty list of its own in the level, and names in the file: no polygon showed a picture. One whose number the file's list shows nothing for is left; one whose number
		// the file's list shows a picture under goes on showing none, under a number no entry holds
		Bytes const empty = PictureList("BMPLSTST", {});
		Bytes const fewNames = Chunk("REBINFF2", Join({ Chunk("REBENVDT", Join({ Blob("RIFFNAME", 99), PictureList("BMPNAMES", { { 1, "a.bmp" } }) })), shape }));
		Bytes const twoPieces = Chunk("SHPFRAGS", Join({ Chunk("SUBSHAPE", Join({ Blob("SUBSHPHD", 77), PolygonNaming(5) })), Chunk("SUBSHAPE", Join({ Blob("SUBSHPHD", 78), PolygonNaming(1) })) }));
		Bytes kept;
		ShapeUpdateResult const left = UpdateKeeping(empty, twoPieces, fewNames, &kept, &why);
		std::vector<int32_t> const colours = ColoursOfThePieces(kept);
		int32_t const first = colours.size() == 2 ? colours[0] : -1, second = colours.size() == 2 ? colours[1] : -1;

		Check(left == ShapeUpdateResult::Done && first == 5, "a level shape whose own list is empty: a kept polygon naming 5, which the file's list shows nothing for, is left (colour " + std::to_string(first) + "; " + why + ")");
		Check(left == ShapeUpdateResult::Done && second == 2, "and one naming 1, which the file's list shows a.bmp under, names 2, a number no entry holds (colour " + std::to_string(second) + ")");
	}
}

int main(int argc, char **argv)
{
	setvbuf(stdout, NULL, _IONBF, 0);

	if (argc >= 2 && strcmp(argv[1], "asan-control") == 0)
	{
		// ONE byte past a buffer, on purpose: the address sanitizer build must stop here and say so (the control that shows it is looking); run by hand, never in the list
		std::vector<unsigned char> sixteen(16, 1);
		volatile unsigned char const *const bad = sixteen.data();

		printf("  the control reads one byte past a 16-byte buffer\n");
		printf("  %d\n", (int)bad[16]);
		return 0;
	}
	TestKey();
	TestKeep();
	TestBody();
	TestEveryCut();
	TestRecord();
	TestNoPictureZero();
	TestKeptPiecesAndTheList();
	TestKeptPiecesEdges();
	TestKeptPiecesOnLongLists();
	printf("%d checks, %d failed\n", checksRun, checksFailed);
	printf("%s\n", checksFailed == 0 ? "All checks passed" : "SOME CHECKS FAILED");
	return checksFailed == 0 ? 0 : 1;
}
