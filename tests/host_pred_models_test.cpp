// The test for openinteng/engine/files/pred_models.h (AvP #430: the Predator's pistol and speargun cut from the Predator's own model as one shape each). Written
// 2026-12-09 for the AvP port.
//
// It makes small model files in memory (REBINFF2: a picture list and a name, one hierarchy whose sections name boxes, and the boxes' objects and
// shapes) and checks PredModel_Shape on them: the parts merged into one shape (points, polygons, extents), each later part's polygons keeping
// their picture and pointing at their own UV list, the picture list carried as an imported shape's, the level's scale, a turned root taken back
// to its own axes, and every refusal in words with nothing given. Then, when the game's model folder is given (its .runargs: {MODELS}, so it runs
// here, not in CI), the player's own hnpcpredator.rif unpacked by the level open path's own reader (LevelFile_Unpack) and cut as Create will cut
// it: the pistol from 5 parts (65 points before the merge), the speargun from 7 (82).
//
// Each check prints "ok" or "FAILED"; the last line says "<n> checks, <m> failed", and the test gives back 1 when any failed.

#include "pred_models.h"
#include "picture_zero.h"

#include "given_paths.h"
#include "level_file.h"
#include "shape_model.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <algorithm>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

#include <windows.h>

using Bytes = std::vector<char>;

static int checks = 0, checksFailed = 0;

// ---- Stand-ins for the parts of the game the level file code links to (as tests/level_file_test.cpp has them): this test only unpacks, so
// nothing may write, show a box, stop the program or play a sound
HANDLE avp_CreateFile(const char *name, DWORD access, DWORD share, LPSECURITY_ATTRIBUTES security, DWORD creation, DWORD flags, HANDLE model)
{
	if (access != GENERIC_READ || creation != OPEN_EXISTING)
	{
		printf("  FAILED  the game's code asked to write %s\n", name ? name : "");
		return INVALID_HANDLE_VALUE;
	}

	return CreateFileA(name, access, share, security, creation, flags, model);
}

DWORD avp_GetFileAttributes(const char *name)
{
	return GetFileAttributesA(name);
}

void avp_MessageBox(const char *message, int)
{
	printf("  the game's code says: %s\n", message ? message : "");
}

void avp_exit(int code)
{
	printf("  FAILED  the game's code stopped the program (code %d)\n", code);
	exit(code ? code : 1);
}

void LogErrorStringC(const char *)
{
}

void Sound_ForgetAddressesInside(const void *, size_t)
{
}

static void Check(bool good, std::string const &what)
{
	checks++;
	checksFailed += good ? 0 : 1;
	printf("  %s  %s\n", good ? "ok    " : "FAILED", what.c_str());
}

static void AddI32(Bytes *b, int32_t v) { char r[4]; memcpy(r, &v, 4); b->insert(b->end(), r, r + 4); }
static void AddF32(Bytes *b, float v) { char r[4]; memcpy(r, &v, 4); b->insert(b->end(), r, r + 4); }
static void Add(Bytes *b, Bytes const &more) { b->insert(b->end(), more.begin(), more.end()); }

static Bytes Chunk(char const *id, Bytes const &body)
{
	Bytes c(id, id + 8);

	AddI32(&c, (int32_t)(12 + body.size()));
	Add(&c, body);
	return c;
}

static Bytes Text(std::string const &s)
{
	Bytes b(s.begin(), s.end());

	b.push_back(0);

	while (b.size() % 4)
	{
		b.push_back(0);
	}

	return b;
}

// A box shape: half sizes hx, hy, hz about its own origin; 8 points, 6 four-cornered textured polygons (engine type 5), polygon k's colour its
// picture and UV list k; one UV list of 4 corners a polygon. headBytes: the SHPHEAD1 body's size (68, or less for a row that cuts it)
static Bytes Box(int32_t number, int32_t hx, int32_t hy, int32_t hz, int32_t picture, size_t headBytes = 68, bool outside = false, int32_t uvCountSaid = 6)
{
	int32_t const p[8][3] = { { -hx, -hy, -hz }, { hx, -hy, -hz }, { hx, hy, -hz }, { -hx, hy, -hz }, { -hx, -hy, hz }, { hx, -hy, hz }, { hx, hy, hz }, { -hx, hy, hz } };
	int32_t const faces[6][4] = { { 0, 1, 2, 3 }, { 4, 5, 6, 7 }, { 0, 1, 5, 4 }, { 2, 3, 7, 6 }, { 0, 3, 7, 4 }, { 1, 2, 6, 5 } };
	float const normals[6][3] = { { 0, 0, -1 }, { 0, 0, 1 }, { 0, -1, 0 }, { 0, 1, 0 }, { -1, 0, 0 }, { 1, 0, 0 } };
	Bytes head;

	AddI32(&head, 0);
	head.resize(head.size() + 16, 0);
	AddI32(&head, number);
	AddI32(&head, 8);
	AddI32(&head, 6);
	AddF32(&head, (float)sqrt((double)hx * hx + (double)hy * hy + (double)hz * hz));
	for (int32_t const e : { hx, -hx, hy, -hy, hz, -hz }) AddI32(&head, e);
	AddI32(&head, 7);
	AddI32(&head, 0);
	head.resize(headBytes);

	Bytes points, polygons, polyNormals, pointNormals, uv;

	for (auto const &q : p)
	{
		for (int a = 0; a < 3; a++) AddI32(&points, q[a]);

		double const len = sqrt((double)q[0] * q[0] + (double)q[1] * q[1] + (double)q[2] * q[2]);

		for (int a = 0; a < 3; a++) AddF32(&pointNormals, (float)(q[a] / len));
	}

	AddI32(&uv, uvCountSaid);

	for (int f = 0; f < 6; f++)
	{
		AddI32(&polygons, 5);
		AddI32(&polygons, f);
		AddI32(&polygons, 0);
		AddI32(&polygons, (f << 16) | picture);
		for (int c = 0; c < 4; c++) AddI32(&polygons, faces[f][c]);
		AddI32(&polygons, -1);
		for (int a = 0; a < 3; a++) AddF32(&polyNormals, normals[f][a]);
		AddI32(&uv, 4);
		uv.resize(uv.size() + 32, 0);
	}

	Bytes body = Chunk("SHPHEAD1", head);

	if (outside)
	{
		Add(&body, Chunk("SHPEXTFL", Chunk("SHPEXTFN", Bytes(12, 0))));
	}

	Add(&body, Chunk("SHPRAWVT", points));
	Add(&body, Chunk("SHPVNORM", pointNormals));
	Add(&body, Chunk("SHPPNORM", polyNormals));
	Add(&body, Chunk("SHPPOLYS", polygons));
	Add(&body, Chunk("SHPUVCRD", uv));
	return Chunk("REBSHAPE", body);
}

// A placed object's RBOBJECT: OBJHEAD1 with its place, turn (x y z w), index, shape number and name
static Bytes Object(std::string const &name, int32_t const place[3], float const turn[4], int32_t index, int32_t shape)
{
	Bytes h;

	AddI32(&h, 0x400);
	h.resize(h.size() + 16, 0);
	for (int a = 0; a < 3; a++) AddI32(&h, place[a]);
	for (int a = 0; a < 4; a++) AddF32(&h, turn[a]);
	AddI32(&h, index);
	AddI32(&h, 0);
	AddI32(&h, shape);
	Add(&h, Text(name));
	return Chunk("RBOBJECT", Chunk("OBJHEAD1", h));
}

// A hierarchy section: OBJHIERD (no extra numbers, then the section's name) and its children
static Bytes Section(std::string const &name, std::vector<Bytes> const &children)
{
	Bytes data;

	AddI32(&data, 0);
	Add(&data, Text(name));

	Bytes body = Chunk("OBJHIERD", data);

	for (Bytes const &c : children) Add(&body, c);

	return Chunk("OBJCHIER", body);
}

static Bytes Hierarchy(std::string const &name, Bytes const &rootSection)
{
	Bytes body = Chunk("OBHIERNM", Text(name));

	Add(&body, rootSection);
	return Chunk("OBJCHIER", body);
}

static Bytes Level(std::vector<Bytes> const &top)
{
	Bytes body;

	for (Bytes const &t : top) Add(&body, t);

	Bytes b = { 'R', 'E', 'B', 'I', 'N', 'F', 'F', '2' };

	AddI32(&b, (int32_t)(12 + body.size()));
	Add(&b, body);
	return b;
}

// The picture number the root box's polygons name, and the model file's list gives its first picture (1; 0 for the row of a file that numbers from 0)
static int32_t firstPicture = 1;

// The model file's picture list as the game's reader takes it: the count, then for each picture five numbers (the second is its index) and its name
static Bytes Environment()
{
	Bytes list;

	AddI32(&list, 2);

	for (int i = 0; i < 2; i++)
	{
		AddI32(&list, 0x100);
		AddI32(&list, i == 0 ? firstPicture : 2);
		AddI32(&list, 1);
		AddI32(&list, 5);
		AddI32(&list, 0);
		Add(&list, Text(i == 0 ? "NPCs\\Predator\\Wrists.RIM" : "NPCs\\Predator\\Pistol.RIM"));
	}

	Bytes env = Chunk("BMPNAMES", list);

	Add(&env, Chunk("RIFFNAME", Text("hnpcpredator")));
	return Chunk("REBENVDT", env);
}

// The cut shape, read: its chunks found and its numbers read by the model
struct Cut
{
	bool ok = false;
	model::ShapeModel model;
	Bytes extfl, head;
	int32_t uvCount = 0;
};

static Cut ReadCut(Bytes const &shape)
{
	Cut cut;
	size_t const end = shape.size();
	Bytes chunks[8];
	char const *const ids[8] = { "SHPHEAD1", "SHPRAWVT", "SHPPOLYS", "SHPPNORM", "SHPVNORM", "SHPEXTFL", "SHPUVCRD", "SHPCENTR" };

	if (end < 12 || memcmp(shape.data(), "REBSHAPE", 8) != 0)
	{
		return cut;
	}

	for (size_t at = 12; at + 12 <= end;)
	{
		uint32_t size;

		memcpy(&size, shape.data() + at + 8, 4);

		if (size < 12 || size > end - at)
		{
			return cut;
		}

		for (int i = 0; i < 8; i++)
		{
			if (memcmp(shape.data() + at, ids[i], 8) == 0)
			{
				chunks[i].assign(shape.begin() + (std::ptrdiff_t)at + 12, shape.begin() + (std::ptrdiff_t)(at + size));
			}
		}

		at += size;
	}

	auto u = [](Bytes const &b) { return reinterpret_cast<uint8_t const *>(b.data()); };
	model::ShapeBytes const bytes = { u(chunks[0]), chunks[0].size(), u(chunks[1]), chunks[1].size(), u(chunks[2]), chunks[2].size(),
		u(chunks[3]), chunks[3].size(), u(chunks[4]), chunks[4].size() };

	cut.ok = model::ReadShapeModel(bytes, &cut.model) == model::ShapeModelResult::Ok;
	cut.head = chunks[0];
	cut.extfl = chunks[5];

	if (chunks[6].size() >= 4)
	{
		memcpy(&cut.uvCount, chunks[6].data(), 4);
	}

	return cut;
}

static bool Holds(Bytes const &b, Bytes const &what)
{
	return !what.empty() && std::search(b.begin(), b.end(), what.begin(), what.end()) != b.end();
}

int main(int argc, char **argv)
{
	setvbuf(stdout, nullptr, _IONBF, 0);

	using host::PredWeapon;

	float const noTurn[4] = { 0, 0, 0, 1 };
	float const quarterY[4] = { 0.0f, 0.70710677f, 0.0f, 0.70710677f };   // 90 degrees about y
	std::string why;

	// the pistol's five parts as five boxes, each 60 long along x: the root 20 across at 1000 0 0, each other part 10 across and 100 further on
	auto pistolModel = [&](float const *turn, bool alongY, std::vector<Bytes> extraShapes, int32_t aHead, bool aOutside, int32_t aUvSaid, bool aUnderRoot,
	                       bool withA, char const *hierarchyName)
	{
		char const *const names[5] = { "pistol", "Pistol MECH", "Pistol C", "Pistol B", "Pistol A" };
		std::vector<Bytes> top = { Environment() };

		Bytes const a = Section("Pistol A", {});
		Bytes const root = Section("pistol", aUnderRoot ? std::vector<Bytes>{ Section("Pistol MECH", {}), Section("Pistol C", {}), Section("Pistol B", {}), a }
		                                                 : std::vector<Bytes>{ Section("Pistol MECH", {}), Section("Pistol C", {}), Section("Pistol B", {}) });
		Bytes const hand = Section("R hand palm", aUnderRoot ? std::vector<Bytes>{ root } : std::vector<Bytes>{ root, a });

		top.push_back(Hierarchy(hierarchyName, hand));

		for (int i = 0; i < 5; i++)
		{
			if (i == 4 && !withA)
			{
				continue;
			}

			int32_t const place[3] = { alongY ? 1000 : 1000 + 100 * i, alongY ? 100 * i : 0, 0 };

			top.push_back(Object(names[i], place, turn, 10 + i, 200 + i));
			top.push_back(i == 0 ? Box(200, 30, 10, 10, firstPicture) : i == 4 ? Box(204, 30, 5, 5, 2, (size_t)aHead, aOutside, aUvSaid) : Box(200 + i, 30, 5, 5, 2));
		}

		for (Bytes const &s : extraShapes) top.push_back(s);

		return Level(top);
	};

	// A MODEL FILE THAT NUMBERS ITS FIRST PICTURE 0 (picture_zero.h): the cut shape numbers none 0. The file's list is 0 and 2, the root box's polygons name 0: in the shape
	// that picture is 1 (the lowest free number of the list), the root's polygons name 1, and the others still name 2
	{
		Bytes shape;

		firstPicture = 0;

		bool const made = host::PredModel_Shape(pistolModel(noTurn, false, {}, 68, false, 6, true, true, "pred + pistol"), "hnpcpredator.rif", PredWeapon::Pistol, 1.0, 77, &shape, &why);

		firstPicture = 1;

		Cut const cut = ReadCut(shape);
		host::PictureZeroSpace space;
		bool ownList = false;
		Bytes again = shape;

		Check(made && cut.ok, "a model file whose list numbers its first picture 0: the pistol is made (" + why + ")");
		Check(cut.ok && cut.model.polygons.size() == 30 && (cut.model.polygons[0].colour & 0x7FFF) == 1 && (cut.model.polygons[6].colour & 0x7FFF) == 2,
			"the root's polygons, which named picture 0, name 1; the others still name 2");
		Check(made && host::PictureZero_SpaceOfShape(shape, 0, shape.size(), &space, &ownList, nullptr) && ownList &&
			host::PictureZero_Renumber(&again, space, nullptr, nullptr) == host::PictureZeroResult::NothingToDo && again == shape,
			"the shape's own list numbers no picture 0, and no polygon of it names one");
		// the number the root's polygons name is the entry that holds the picture's name (the list's entries: five numbers, the second the index, then the name)
		std::string nameOfOne;

		if (made && ownList)
		{
			int32_t const count = 0xffff & *(int32_t const *)(shape.data() + space.list.at);
			size_t at = space.list.at + 4;

			for (int32_t i = 0; i < count && at + 24 <= space.list.at + space.list.size; i++)
			{
				size_t length = 0;

				while (at + 20 + length < space.list.at + space.list.size && shape[at + 20 + length] != 0)
				{
					length++;
				}

				int32_t index;

				memcpy(&index, shape.data() + at + 4, 4);

				if (index == 1)
				{
					nameOfOne.assign(shape.data() + at + 20, length);
				}

				at += 20 + length + (4 - length % 4);
			}
		}

		Check(nameOfOne == "NPCs\\Predator\\Wrists.RIM", "the number 1 those polygons name is the entry of the picture's own name (" + nameOfOne + ")");
	}

	// 1. THE PISTOL, unturned: one shape of the five, re-centred on its middle
	{
		Bytes shape;

		Check(host::PredModel_Shape(pistolModel(noTurn, false, {}, 68, false, 6, true, true, "pred + pistol"), "hnpcpredator.rif", PredWeapon::Pistol, 1.0, 77, &shape, &why),
		      "the pistol from five parts: made (" + why + ")");

		Cut const cut = ReadCut(shape);

		Check(cut.ok && cut.model.points.size() == 40 && cut.model.polygons.size() == 30, "40 points and 30 polygons: the five boxes' (no corner shared), read back by the model");
		Check(cut.ok && cut.model.extents.maxX - cut.model.extents.minX == 460 && cut.model.extents.maxY - cut.model.extents.minY == 20 &&
		      cut.model.extents.maxZ - cut.model.extents.minZ == 20, "its extents: 460 along x (-30 to 430), 20 across");
		Check(cut.ok && cut.model.extents.maxX + cut.model.extents.minX >= -1 && cut.model.extents.maxX + cut.model.extents.minX <= 1, "re-centred on its middle");
		Check(cut.ok && (cut.model.polygons[6].colour & 0xFFFF) == 2 && (cut.model.polygons[6].colour >> 16) == 6 && (cut.model.polygons[0].colour & 0xFFFF) == 1,
		      "a later part's first polygon keeps its picture (2) and names its own UV list (6, after the root's 6)");
		Check(cut.uvCount == 30, "the UV lists of all five, 30");

		int32_t flags = 0, number = 0;

		if (cut.head.size() >= 24)
		{
			memcpy(&flags, cut.head.data(), 4);
			memcpy(&number, cut.head.data() + 20, 4);
		}

		Check(flags == 0x1000 && number == 77, "SHPHEAD1: the outside-shape flag and the number given");
		Check(Holds(cut.extfl, Text("NPCs\\Predator\\Wrists.RIM")) && Holds(cut.extfl, Bytes({ 'B', 'M', 'P', 'L', 'S', 'T', 'S', 'T' })) &&
		      Holds(cut.extfl, Text("hnpcpredator.rif")) && Holds(cut.extfl, Bytes({ 'R', 'I', 'F', 'F', 'N', 'A', 'M', 'E' })),
		      "SHPEXTFL: the file's picture list as BMPLSTST, the file's name, its RIFFNAME");
	}

	// 2. THE LEVEL'S SCALE: in a level of scale 0.8 the points are divided by it, so the weapon keeps its size in the game
	{
		Bytes shape;

		host::PredModel_Shape(pistolModel(noTurn, false, {}, 68, false, 6, true, true, "pred + pistol"), "hnpcpredator.rif", PredWeapon::Pistol, 0.8, 77, &shape, &why);

		Cut const cut = ReadCut(shape);
		int32_t const width = cut.model.extents.maxX - cut.model.extents.minX;

		Check(cut.ok && width >= 574 && width <= 576, "at scale 0.8: 460 / 0.8 = 575 along x (" + std::to_string(width) + ")");
	}

	// 3. A TURNED ROOT: every part turned 90 degrees about y, the parts along y (which that turn leaves where they are). Taken back to the root's
	// axes, each box is long along x again, as its shape holds it; left in the model's turn it would be long along z. Each turn cuts every
	// coordinate toward zero (inteng's sums, shape_maths.h RotateByTurn), so a side may come back up to 2 short
	{
		Bytes shape;

		Check(host::PredModel_Shape(pistolModel(quarterY, true, {}, 68, false, 6, true, true, "pred + pistol"), "hnpcpredator.rif", PredWeapon::Pistol, 1.0, 77, &shape, &why),
		      "the pistol, every part turned: made (" + why + ")");

		Cut const cut = ReadCut(shape);
		int32_t const x = cut.model.extents.maxX - cut.model.extents.minX, y = cut.model.extents.maxY - cut.model.extents.minY,
		              z = cut.model.extents.maxZ - cut.model.extents.minZ;

		Check(cut.ok && x >= 55 && x <= 61 && z >= 16 && z <= 22 && y >= 411 && y <= 417,
		      "back on the root's axes: 60 along x, 20 along z, 415 along y (" + std::to_string(x) + " " + std::to_string(y) + " " + std::to_string(z) + ")");
	}

	// 4. THE REFUSALS, each in words, nothing given
	{
		struct Row
		{
			char const *what;
			Bytes model;
			double scale;
		};

		Bytes notALevel = pistolModel(noTurn, false, {}, 68, false, 6, true, true, "pred + pistol");

		notALevel[3] = 'X';

		Row const rows[] =
		{
			{ "a level scale of 0.4", pistolModel(noTurn, false, {}, 68, false, 6, true, true, "pred + pistol"), 0.4 },
			{ "no hierarchy of that name", pistolModel(noTurn, false, {}, 68, false, 6, true, true, "pred + rifle"), 1.0 },
			{ "a part the hierarchy holds beside the root, not under it", pistolModel(noTurn, false, {}, 68, false, 6, false, true, "pred + pistol"), 1.0 },
			{ "a part with no object", pistolModel(noTurn, false, { Box(204, 30, 5, 5, 2) }, 68, false, 6, true, false, "pred + pistol"), 1.0 },
			{ "a part's SHPHEAD1 cut to 60 bytes", pistolModel(noTurn, false, {}, 60, false, 6, true, true, "pred + pistol"), 1.0 },
			{ "a part's shape that is itself an outside shape", pistolModel(noTurn, false, {}, 68, true, 6, true, true, "pred + pistol"), 1.0 },
			{ "a part's UV lists saying 99 where they hold 6", pistolModel(noTurn, false, {}, 68, false, 99, true, true, "pred + pistol"), 1.0 },
			{ "not an unpacked level", notALevel, 1.0 },
		};

		for (Row const &row : rows)
		{
			Bytes shape = { 'x' };
			bool const made = host::PredModel_Shape(row.model, "hnpcpredator.rif", PredWeapon::Pistol, row.scale, 77, &shape, &why);

			Check(!made && !why.empty() && shape.size() == 1, std::string(row.what) + ": refused in words, nothing given (" + why + ")");
		}
	}

	// 5. THE OWN FILE, when the game's model folder is given: unpacked by the level open path's reader, cut as Create cuts it
	for (int a = 1; a < argc; a++)
	{
		std::string const path = argv[a];
		size_t const slash = path.find_last_of("\\/");
		std::string const base = slash == std::string::npos ? path : path.substr(slash + 1);

		if (_stricmp(base.c_str(), "hnpcpredator.rif") != 0)
		{
			continue;
		}

		// the path made whole and checked by the tests' own GivenFile (given_paths.h): an existing plain file, not a folder or a link, no "..", ".rif"
		std::string wholePath, stem;

		if (!GivenFile(path.c_str(), ".rif", &wholePath, &stem))
		{
			Check(false, "his hnpcpredator.rif's path names an existing plain file (made whole, with no \"..\", not a link)");
			continue;
		}

		std::ifstream in(wholePath, std::ios::binary);
		Bytes const packed((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
		Bytes unpacked;

		Check(LevelFile_Unpack(packed, 16u << 20, &unpacked) == LevelUnpackResult::Done, "his hnpcpredator.rif unpacked by LevelFile_Unpack (16 MiB at most)");

		struct Weapon
		{
			PredWeapon weapon;
			char const *name;
			size_t partPoints;
			size_t parts;
		};

		for (Weapon const &w : { Weapon{ PredWeapon::Pistol, "pistol", 65, 5 }, Weapon{ PredWeapon::Speargun, "speargun", 82, 7 } })
		{
			Bytes shape;
			bool const made = host::PredModel_Shape(unpacked, "hnpcpredator.rif", w.weapon, 1.0, 500, &shape, &why);
			Cut const cut = ReadCut(shape);

			Check(made && cut.ok, std::string("the ") + w.name + " from his file: made and read back (" + why + ")");
			Check(cut.ok && cut.model.points.size() >= 8 && cut.model.points.size() <= w.partPoints,
			      std::string("its points: ") + std::to_string(cut.model.points.size()) + ", at most the parts' " + std::to_string(w.partPoints) + " (shared corners joined)");
			Check(host::PredModel_Parts(w.weapon).parts.size() == w.parts, std::string("its parts: ") + std::to_string(w.parts));
			printf("    %s: %zu points, %zu polygons, extents %d %d %d %d %d %d, %d UV lists\n", w.name, cut.model.points.size(), cut.model.polygons.size(),
			       cut.model.extents.maxX, cut.model.extents.minX, cut.model.extents.maxY, cut.model.extents.minY, cut.model.extents.maxZ,
			       cut.model.extents.minZ, cut.uvCount);
		}
	}

	printf("%d checks, %d failed\n", checks, checksFailed);
	return checksFailed == 0 ? 0 : 1;
}
