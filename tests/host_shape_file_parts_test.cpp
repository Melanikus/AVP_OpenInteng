// The test for openinteng/modes/shape-mode/shape_file_parts.h (one shape as a shape file, for the placement picker's tiles: the level's own shapes and, AvP #430, the
// Predator pick-ups). Written 2026-12-09 for the AvP port.
//   (1) THE ASSEMBLY: the file's bytes from given parts, compared with the same file built here by hand in the layout the picker's LevelShapeAsFile wrote
//       before it was shared: the shape's chunks in their order, a missing one left out, an empty one kept as a bare heading; BMPNAMES and RIFFNAME in a
//       REBENVDT that is written even when empty
//   (2) A REBSHAPE CHUNK INTO ITS PARTS, then the file: each chunk's bytes as the shape held them; the outside file's picture list and name taken from its
//       SHPEXTFL; the other chunks (SHPCENTR, SHPEXTFN, BMNAMEXT) left behind; and the file drawn by the picker's own reader (shape_thumb.h ShapeThumb_Read)
//   (3) THE FIRST OF EACH NAME is taken, as the chunk library's lookup_single_child takes it
//   (4) HOSTILE CHUNKS, each refused in words with the parts untouched: no bytes, cut inside the heading, another name, a size word past the bytes or short
//       of them or below a heading, a child shorter than a heading, a child past the shape, a tail too short to be a chunk, an SHPEXTFL whose children
//       don't walk
//   (5) HIS OWN FILES, when the game's model folder is given (its .runargs: {MODELS}, so it runs here, not in CI): the pistol and the speargun cut from
//       hnpcpredator.rif (pred_models.h, unpacked by the level open's reader) made into files and drawn by ShapeThumb_Read, every textured polygon finding
//       its picture; Disk.RIF unpacked and drawn as it is. The time each step took is printed (not checked): what the picker's opening would spend.
// RED FIRST: on a stand-in that makes nothing, (1) to (3) and (5)'s weapon rows fail; (4) passes on it by its nature (a refusal), and fails on a walk
// that takes every size as given (by mutation); (5)'s Disk.RIF rows never use what is tested here (they show its unpacked bytes draw as they are).
// Each check prints "ok" or "FAILED"; the last line says "<n> checks, <m> failed", and the test gives back 1 when any failed.

#include "shape_file_parts.h"

#include "level_file.h"
#include "pred_models.h"
#include "shape_import.h"   // shape_chunks: MakeChunk, AddInt, PadToFour
#include "shape_thumb.h"
#include "uv_model.h"       // model::EngineTypeIsTextured

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <algorithm>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

#include <windows.h>

using namespace host::shape_chunks;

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

static void AddFloat(Bytes *b, float f)
{
	int32_t i;
	memcpy(&i, &f, sizeof(i));
	AddInt(b, i);
}

static void AddText(Bytes *b, std::string const &text)
{
	b->insert(b->end(), text.begin(), text.end());
	b->push_back(0);
	PadToFour(b);
}

static Bytes Joined(std::vector<Bytes> const &chunks)
{
	Bytes all;

	for (Bytes const &c : chunks)
	{
		all.insert(all.end(), c.begin(), c.end());
	}

	return all;
}

static Bytes Payload(Bytes const &chunk)
{
	return Bytes(chunk.begin() + (std::ptrdiff_t)kHeadingBytes, chunk.end());
}

// ---- A small shape the picker's reader draws: a square of side 2000 at y = 0 (points 0 to 3) and a point over it (4); a textured quad (engine type 5,
// picture index 3, UV list 0) and a plain triangle (type 0); a picture list of one entry, index 3, "Pikup.rim", and the outside file's name "Pulrak"
static Bytes Header(int32_t points)
{
	Bytes head;

	AddInt(&head, 0x1000);         // its flags: an outside shape, as a level's copy has them
	head.insert(head.end(), 16, 0);
	AddInt(&head, 41);             // its number
	AddInt(&head, points);
	AddInt(&head, 2);
	AddFloat(&head, 1500.0f);

	for (int32_t v : { 1000, -1000, 0, -1000, 1000, -1000 })
	{
		AddInt(&head, v);
	}

	AddInt(&head, 0);
	AddInt(&head, 0);
	return head;
}

static Bytes Points(int count)
{
	int32_t const xyz[5][3] = { { -1000, 0, -1000 }, { 1000, 0, -1000 }, { 1000, 0, 1000 }, { -1000, 0, 1000 }, { 0, -1000, 0 } };
	Bytes points;

	for (int i = 0; i < count; i++)
	{
		for (int k = 0; k < 3; k++)
		{
			AddInt(&points, xyz[i % 5][k]);
		}
	}

	return points;
}

// Unit normals straight up (-y: the world's y is down), as floats: a drawing refuses a normal that isn't a number
static Bytes Normals(int count)
{
	Bytes normals;

	for (int i = 0; i < count; i++)
	{
		AddFloat(&normals, 0.0f);
		AddFloat(&normals, -1.0f);
		AddFloat(&normals, 0.0f);
	}

	return normals;
}

static Bytes Polygons()
{
	Bytes polygons;

	for (int32_t v : { 5, 0, 0, 3, 0, 1, 2, 3, -1 })   // the quad: type, normal, flags, colour = picture 3 | list 0 << 16, corners 0 1 2 3
	{
		AddInt(&polygons, v);
	}

	for (int32_t v : { 0, 0, 0, 0, 0, 1, 4, -1, -1 })   // the triangle: corners 0 1 4
	{
		AddInt(&polygons, v);
	}

	return polygons;
}

static Bytes Uvs()
{
	Bytes uv;

	AddInt(&uv, 1);
	AddInt(&uv, 4);

	for (float t : { 0.0f, 0.0f, 32.0f, 0.0f, 32.0f, 64.0f, 0.0f, 64.0f })
	{
		AddFloat(&uv, t);
	}

	return uv;
}

static Bytes PictureList(char const *name)
{
	Bytes names;

	AddInt(&names, 1);   // one entry: its flags, its own index, three words, its name
	AddInt(&names, 0);
	AddInt(&names, 3);
	AddInt(&names, 0);
	AddInt(&names, 0);
	AddInt(&names, 0);
	AddText(&names, name);
	return names;
}

static Bytes Text(char const *text)
{
	Bytes b;
	AddText(&b, text);
	return b;
}

// The REBSHAPE chunk as a level holds an outside shape: its own chunks (SHPCENTR among them, which a drawing doesn't read), then SHPEXTFL with the
// outside file's data (SHPEXTFN, BMPLSTST, BMNAMEXT, RIFFNAME)
static Bytes ShapeChunk()
{
	Bytes centre;

	for (int32_t v : { 0, -500, 0, 1500 })
	{
		AddInt(&centre, v);
	}

	Bytes fileData;

	AddInt(&fileData, 0);   // SHPEXTFN: a rescale (a double), a version, the file's name
	AddInt(&fileData, 0x3ff00000);
	AddInt(&fileData, 1);
	AddText(&fileData, "pulrak.rif");

	Bytes const outside = MakeChunk("SHPEXTFL", Joined({ MakeChunk("SHPEXTFN", fileData), MakeChunk("BMPLSTST", PictureList("Pikup.rim")),
		MakeChunk("BMNAMEXT", Text("x")), MakeChunk("RIFFNAME", Text("Pulrak")) }));

	return MakeChunk("REBSHAPE", Joined({ MakeChunk("SHPHEAD1", Header(5)), MakeChunk("SHPRAWVT", Points(5)), MakeChunk("SHPCENTR", centre),
		MakeChunk("SHPVNORM", Normals(5)), MakeChunk("SHPPOLYS", Polygons()), MakeChunk("SHPPNORM", Normals(2)), MakeChunk("SHPUVCRD", Uvs()), outside }));
}

static bool SameParts(host::ShapeFileParts const &a, host::ShapeFileParts const &b)
{
	for (int k = 0; k < host::kShapeFileShapeChunks; k++)
	{
		if (a.shape[k].present != b.shape[k].present || a.shape[k].payload != b.shape[k].payload)
		{
			return false;
		}
	}

	return a.pictures.present == b.pictures.present && a.pictures.payload == b.pictures.payload && a.fileName.present == b.fileName.present &&
		a.fileName.payload == b.fileName.payload;
}

static double MsSince(LARGE_INTEGER start)
{
	LARGE_INTEGER now, frequency;

	QueryPerformanceCounter(&now);
	QueryPerformanceFrequency(&frequency);
	return (double)(now.QuadPart - start.QuadPart) * 1000.0 / (double)frequency.QuadPart;
}

static LARGE_INTEGER Now()
{
	LARGE_INTEGER now;
	QueryPerformanceCounter(&now);
	return now;
}

static Bytes ReadWhole(std::string const &path)
{
	std::ifstream in(path, std::ios::binary);
	return Bytes((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
}

static std::string BaseName(std::string const &path)
{
	size_t const slash = path.find_last_of("\\/");
	return slash == std::string::npos ? path : path.substr(slash + 1);
}

// Every textured polygon of a drawn model has its picture, every picture a path (none refused), each path one of the names given; *shaded: how many
// polygons are drawn shaded (not textured)
static bool PicturesFound(host::ShapeThumbModel const &m, std::vector<std::string> const &names, size_t *shaded, std::string *paths)
{
	*shaded = 0;
	paths->clear();

	for (host::ShapeThumbPicture const &p : m.pictures)
	{
		*paths += (paths->empty() ? "" : ", ") + p.path;

		bool named = false;

		for (std::string const &n : names)
		{
			named = named || _stricmp(p.path.c_str(), n.c_str()) == 0;
		}

		if (!p.refused.empty() || !named)
		{
			return false;
		}
	}

	for (host::ShapeThumbPolygon const &p : m.polygons)
	{
		if (!model::EngineTypeIsTextured(p.engineType))
		{
			(*shaded)++;
		}
		else if (p.picture < 0)
		{
			return false;
		}
	}

	return !m.pictures.empty();
}

int main(int argc, char **argv)
{
	printf("host_shape_file_parts_test: one shape as a shape file\n");

	// ---- (1) THE ASSEMBLY
	{
		host::ShapeFileParts parts;
		Bytes const head = Header(5), points = Points(5), polygons = Polygons(), uv = Uvs(), pictures = PictureList("Pikup.rim"), name = Text("Pulrak");

		parts.shape[0] = { true, head };
		parts.shape[1] = { true, points };
		parts.shape[2] = { true, polygons };
		parts.shape[3] = { false, Bytes() };   // no SHPPNORM: left out
		parts.shape[4] = { true, Bytes() };    // an empty SHPVNORM: a bare heading
		parts.shape[5] = { true, uv };
		parts.pictures = { true, pictures };
		parts.fileName = { true, name };

		Bytes const byHand = MakeChunk("REBINFF2", Joined({ MakeChunk("REBSHAPE", Joined({ MakeChunk("SHPHEAD1", head), MakeChunk("SHPRAWVT", points),
			MakeChunk("SHPPOLYS", polygons), MakeChunk("SHPVNORM", Bytes()), MakeChunk("SHPUVCRD", uv) })), MakeChunk("REBENVDT",
			Joined({ MakeChunk("BMPNAMES", pictures), MakeChunk("RIFFNAME", name) })) }));
		Bytes file;

		bool const made = host::ShapeFile_FromParts(parts, &file);   // (before the words, which name its size)

		Check(made && file == byHand, "the file from its parts is LevelShapeAsFile's layout byte for byte (" + std::to_string(file.size()) + " of " +
			std::to_string(byHand.size()) + " bytes)");

		host::ShapeFileParts bare = parts;

		bare.pictures = host::ShapeFilePart();
		bare.fileName = host::ShapeFilePart();
		file.clear();

		Bytes const noOutside = MakeChunk("REBINFF2", Joined({ MakeChunk("REBSHAPE", Joined({ MakeChunk("SHPHEAD1", head), MakeChunk("SHPRAWVT", points),
			MakeChunk("SHPPOLYS", polygons), MakeChunk("SHPVNORM", Bytes()), MakeChunk("SHPUVCRD", uv) })), MakeChunk("REBENVDT", Bytes()) }));

		Check(host::ShapeFile_FromParts(bare, &file) && file == noOutside, "no picture list and no name: the REBENVDT is still written, empty");

		file.clear();
		bool const empty = host::ShapeFile_FromParts(host::ShapeFileParts(), &file);   // (before the words, which name its size)

		Check(empty && file.size() == 36,
			"no part at all: REBINFF2 { REBSHAPE, REBENVDT }, 36 bytes of headings (" + std::to_string(file.size()) + ")");
	}

	// ---- (2) A REBSHAPE CHUNK INTO ITS PARTS, THEN THE FILE, DRAWN
	{
		Bytes const chunk = ShapeChunk();
		host::ShapeFileParts parts;
		std::string why;
		bool const read = host::ShapeFile_PartsOfShapeChunk(chunk, &parts, &why);

		Check(read && why.empty(), "a level's outside shape walked into its parts (" + why + ")");
		Check(parts.shape[0].present && parts.shape[0].payload == Header(5) && parts.shape[1].present && parts.shape[1].payload == Points(5) &&
			parts.shape[2].present && parts.shape[2].payload == Polygons() && parts.shape[3].present && parts.shape[3].payload == Normals(2) &&
			parts.shape[4].present && parts.shape[4].payload == Normals(5) && parts.shape[5].present && parts.shape[5].payload == Uvs(),
			"SHPHEAD1, SHPRAWVT, SHPPOLYS, SHPPNORM, SHPVNORM and SHPUVCRD: each one's bytes as the shape held them");
		Check(parts.pictures.present && parts.pictures.payload == PictureList("Pikup.rim") && parts.fileName.present && parts.fileName.payload == Text("Pulrak"),
			"its SHPEXTFL's BMPLSTST and RIFFNAME taken as the picture list and the file's name");

		Bytes file;

		Check(host::ShapeFile_FromParts(parts, &file), "made into a file");

		bool const noCentre = std::search(file.begin(), file.end(), std::begin("SHPCENTR"), std::end("SHPCENTR") - 1) == file.end();
		bool const noExtFile = std::search(file.begin(), file.end(), std::begin("SHPEXTFL"), std::end("SHPEXTFL") - 1) == file.end() &&
			std::search(file.begin(), file.end(), std::begin("BMNAMEXT"), std::end("BMNAMEXT") - 1) == file.end();

		Check(!file.empty() && noCentre && noExtFile, "SHPCENTR, SHPEXTFL, SHPEXTFN and BMNAMEXT left behind (a drawing reads none of them)");

		host::ShapeThumbModel m;
		std::string thumbWhy;
		bool const drawn = host::ShapeThumb_Read(file, &m, &thumbWhy);

		Check(drawn && m.parts == 1 && m.points.size() == 15 && m.polygons.size() == 2, "drawn by the picker's reader: 1 part, 5 points, 2 polygons (" + thumbWhy +
			")");
		Check(drawn && m.polygons.size() == 2 && m.polygons[0].picture == 0 && m.pictures.size() == 1 && m.pictures[0].path == "Pulrak/Pikup.rim",
			"its quad finds its picture by the list's index, path \"" + (m.pictures.empty() ? std::string() : m.pictures[0].path) + "\"");
	}

	// ---- (3) THE FIRST OF EACH NAME
	{
		Bytes const outside = MakeChunk("SHPEXTFL", Joined({ MakeChunk("BMPLSTST", PictureList("First.rim")), MakeChunk("BMPLSTST", PictureList("Second.rim")),
			MakeChunk("RIFFNAME", Text("One")), MakeChunk("RIFFNAME", Text("Two")) }));
		Bytes const chunk = MakeChunk("REBSHAPE", Joined({ MakeChunk("SHPRAWVT", Points(5)), MakeChunk("SHPHEAD1", Header(5)), MakeChunk("SHPRAWVT", Points(3)),
			outside }));
		host::ShapeFileParts parts;
		std::string why;

		Check(host::ShapeFile_PartsOfShapeChunk(chunk, &parts, &why) && parts.shape[1].payload == Points(5) && parts.pictures.payload == PictureList("First.rim") &&
			parts.fileName.payload == Text("One") && !parts.shape[2].present, "two of a name: the first taken (points, picture list, name); none of a name: absent");
	}

	// ---- (4) HOSTILE CHUNKS
	{
		struct Hostile
		{
			char const *what;
			Bytes bytes;
		};

		Bytes const good = ShapeChunk();
		std::vector<Hostile> rows;

		rows.push_back({ "no bytes", Bytes() });
		rows.push_back({ "cut inside the heading (11 bytes)", Bytes(good.begin(), good.begin() + 11) });

		Bytes renamed = good;
		memcpy(renamed.data(), "REBSHAPF", 8);
		rows.push_back({ "another name (REBSHAPF)", renamed });

		Bytes past = good;
		PutIntAt(&past, 8, (int32_t)good.size() + 13);
		rows.push_back({ "a size word 13 past the bytes", past });

		Bytes tail = good;
		tail.insert(tail.end(), 12, 0);
		rows.push_back({ "12 bytes after the chunk its size word says", tail });

		Bytes negative = good;
		PutIntAt(&negative, 8, -16);
		rows.push_back({ "a size word below zero", negative });

		Bytes belowHeading = good;
		PutIntAt(&belowHeading, 8, 8);
		rows.push_back({ "a size word below a heading (8)", belowHeading });

		Bytes shortChild = good;
		PutIntAt(&shortChild, kHeadingBytes + 8, 8);   // the first child (SHPHEAD1) says it is 8 bytes: shorter than its own heading
		rows.push_back({ "a child shorter than a heading", shortChild });

		Bytes childPast = good;
		PutIntAt(&childPast, kHeadingBytes + 8, (int32_t)good.size());   // the first child says it runs to the shape's end and past it
		rows.push_back({ "a child past the shape", childPast });

		Bytes shortTail = Payload(good);
		shortTail.insert(shortTail.end(), 5, 0);
		rows.push_back({ "a 5-byte tail after the last child", MakeChunk("REBSHAPE", shortTail) });

		Bytes outsideBroken = MakeChunk("REBSHAPE", Joined({ MakeChunk("SHPHEAD1", Header(5)),
			MakeChunk("SHPEXTFL", Joined({ MakeChunk("BMPLSTST", PictureList("Pikup.rim")), MakeChunk("RIFFNAME", Text("Pulrak")) })) }));
		size_t const extfl = kHeadingBytes + MakeChunk("SHPHEAD1", Header(5)).size();   // where SHPEXTFL starts

		PutIntAt(&outsideBroken, extfl + kHeadingBytes + 8, 4000);   // its BMPLSTST says it runs far past the SHPEXTFL
		rows.push_back({ "an SHPEXTFL whose child runs past it", outsideBroken });

		Bytes outsideShort = MakeChunk("REBSHAPE", Joined({ MakeChunk("SHPHEAD1", Header(5)),
			MakeChunk("SHPEXTFL", Joined({ MakeChunk("BMPLSTST", PictureList("Pikup.rim")), MakeChunk("RIFFNAME", Text("Pulrak")) })) }));

		PutIntAt(&outsideShort, extfl + kHeadingBytes + 8, 4);   // its BMPLSTST says it is 4 bytes
		rows.push_back({ "an SHPEXTFL whose child is shorter than a heading", outsideShort });

		for (Hostile const &row : rows)
		{
			host::ShapeFileParts parts;
			parts.shape[0] = { true, Bytes({ 'k', 'e', 'p', 't' }) };   // what was there before: must stay
			host::ShapeFileParts const before = parts;
			std::string why;
			bool const taken = host::ShapeFile_PartsOfShapeChunk(row.bytes, &parts, &why);

			Check(!taken && !why.empty() && SameParts(parts, before), std::string(row.what) + ": refused (" + why + "), the parts untouched");
		}
	}

	// ---- (5) HIS OWN FILES
	for (int a = 1; a < argc; a++)
	{
		std::string const path = argv[a];
		std::string const base = BaseName(path);

		if (_stricmp(base.c_str(), "hnpcpredator.rif") == 0)
		{
			LARGE_INTEGER t = Now();
			Bytes const packed = ReadWhole(path);
			double const readMs = MsSince(t);
			Bytes unpacked;

			t = Now();
			Check(LevelFile_Unpack(packed, 16u << 20, &unpacked) == LevelUnpackResult::Done, "his hnpcpredator.rif unpacked by LevelFile_Unpack (16 MiB at most)");
			printf("    hnpcpredator.rif: %zu bytes read in %.2f ms, %zu unpacked in %.2f ms\n", packed.size(), readMs, unpacked.size(), MsSince(t));

			struct Weapon
			{
				host::PredWeapon weapon;
				char const *name;
				size_t points, polygons;   // as the cut gives them (host_pred_models_test, his file)
			};

			for (Weapon const &w : { Weapon{ host::PredWeapon::Pistol, "pistol", 65, 77 }, Weapon{ host::PredWeapon::Speargun, "speargun", 82, 65 } })
			{
				Bytes shape, file;
				std::string why, thumbWhy, paths;
				host::ShapeFileParts parts;
				host::ShapeThumbModel m;
				size_t shaded = 0;

				t = Now();
				bool const cut = host::PredModel_Shape(unpacked, "hnpcpredator.rif", w.weapon, 1.0, 0, &shape, &why);
				double const cutMs = MsSince(t);

				t = Now();
				bool const made = cut && host::ShapeFile_PartsOfShapeChunk(shape, &parts, &why) && host::ShapeFile_FromParts(parts, &file);
				bool const drawn = made && host::ShapeThumb_Read(file, &m, &thumbWhy);
				double const drawMs = MsSince(t);

				Check(drawn && m.parts == 1 && m.points.size() == 3 * w.points && m.polygons.size() == w.polygons, std::string("the ") + w.name +
					" cut, made a file and drawn by the picker's reader: " + std::to_string(m.points.size() / 3) + " points, " + std::to_string(m.polygons.size()) +
					" polygons (" + why + thumbWhy + ")");
				bool const found = drawn && PicturesFound(m, { "NPCs\\Predator\\Wrists.RIM", "NPCs\\Predator\\Mask.RIM" }, &shaded, &paths);   // (before its words are made)

				Check(found, std::string("its pictures: ") + paths + "; every textured polygon finds its picture, " + std::to_string(shaded) + " shaded");
				printf("    %s: cut in %.2f ms, made a file and read for drawing in %.2f ms (%zu bytes)\n", w.name, cutMs, drawMs, file.size());
			}
		}
		else if (_stricmp(base.c_str(), "Disk.RIF") == 0)
		{
			LARGE_INTEGER t = Now();
			Bytes const packed = ReadWhole(path);
			Bytes unpacked;
			bool const done = LevelFile_Unpack(packed, 16u << 20, &unpacked) == LevelUnpackResult::Done;
			host::ShapeThumbModel m;
			std::string why, paths;
			size_t shaded = 0;
			bool const drawn = done && host::ShapeThumb_Read(unpacked, &m, &why);
			double const ms = MsSince(t);

			Check(drawn && m.parts == 1 && m.points.size() == 3 * 73, "his Disk.RIF unpacked and drawn as it is by the picker's reader: " +
				std::to_string(m.parts) + " part, " + std::to_string(m.points.size() / 3) + " points, " + std::to_string(m.polygons.size()) + " polygons (" + why + ")");
			bool const found = drawn && PicturesFound(m, { "NPCs\\Predator\\Wrists.RIM" }, &shaded, &paths);   // (before its words are made)

			Check(found, "its pictures: " + paths + "; every textured polygon finds its picture, " + std::to_string(shaded) + " shaded");
			printf("    Disk.RIF: %zu bytes, unpacked to %zu and read for drawing in %.2f ms\n", packed.size(), unpacked.size(), ms);
		}
	}

	printf("%d checks, %d failed\n", checks, checksFailed);
	return checksFailed == 0 ? 0 : 1;
}
