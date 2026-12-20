// The test for openinteng/modes/shape-mode/shape_mode_read.cpp: what Shape Mode reads from a level for one placed object, with the level's own fields SPOILED in the ways a hostile or damaged
// level file could hold them. Written 2026-12-18 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// WHY (Tao 3, input is hostile): Shape Mode reads a shape's own pieces (REBSHAPE > SHPFRAGS > SUBSHAPE, each with SUBSHPHD, SHPRAWVT, SHPPOLYS, SHPPNORM, SHPVNORM, SHPUVCRD,
// FRAGDATA, FRAGLOCN) and the names of its pictures from files other people made. Every case below is a field of THE GAME'S OWN FORMAT that a made-up or damaged file can
// hold, taken from a real level and changed; the case says which field it is and why a file could hold it. Nothing here is a made-up what-if: a field the format has, with a
// value the format does not forbid in its bytes.
//
// USE: host_shape_mode_read_test.exe <a level with a shape that has pieces of its own (Sulaco_a: its missile)> [<another level (Genshd1)>]. With no arguments it says so and
// passes. Run it under the address sanitizer with AvP-docs/tools/po/run-units-asan.sh (the editor itself has no sanitizer build; only the unit tests do).
// With the environment variable SHAPE_MODE_READ_ASAN_CONTROL=1 it reads one byte past a buffer on purpose, to show that the sanitizer build sees it (run by hand, not in the list).
//
// TWO DOORS, said for every case:
//   "the game's loader" : the level is made as the file (the bytes changed), and OpenLevelFile::ReplaceLevel (the game's own loader) is asked to take it. Some of these it refuses at
//                         open ("loader refused": the editor never has the level, so Shape Mode never reads it).
//   "Shape Mode's reader": the bytes of the sub-shape are handed straight to ShapeMode_PieceFromBytes / ShapeMode_PiecesFromBytes, so ITS bounds are tried whether or not the
//                         loader would have stopped the file. Each must give "left out" or a piece that is safe to draw (every corner is a point, the place is within 2^24, ...).
// And the whole read, ShapeMode_ReadShape, on every level the loader takes, must give words (never a crash) or a read that is safe.
//
// POSITIVE CONTROLS: the level unspoiled reads with the pieces the test counted in the file's own bytes (so a read that gives nothing is seen); the safe-piece check refuses a piece
// made to be unsafe (so a check that passes everything is seen).

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <functional>
#include <string>
#include <vector>

#include <windows.h>

#include "chunk.hpp"
#include "chunk_object.hpp"
#include "chunk_shape.hpp"
#include "mishchnk.hpp"
#include "level_file.h"
#include "shape_mode_read.h"
#include "shape_model.h"
#include "uv_model.h"

static int checksFailed = 0;
static int checksRun = 0;

static void Check(bool good, std::string const &what)
{
	printf("  %s  %s\n", good ? "ok" : "FAILED", what.c_str());
	checksRun++;

	if (!good)
	{
		checksFailed++;
	}
}

// ---- Stand-ins for the parts of the game the chunk code calls: files are read by Windows' own

HANDLE avp_CreateFile(const char *name, DWORD access, DWORD share, LPSECURITY_ATTRIBUTES security, DWORD creation, DWORD flags, HANDLE model)
{
	return CreateFileA(name, access, share, security, creation, flags, model);
}

DWORD avp_GetFileAttributes(const char *name)
{
	return GetFileAttributesA(name);
}

void avp_MessageBox(const char *message, int)
{
	printf("      (the game's loader says: %s)\n", message ? message : "");
}

void avp_exit(int code)
{
	printf("  FAILED  the game's code stopped the program (code %d)\n", code);
	exit(code ? code : 1);
}

void LogErrorStringC(const char *message)
{
	printf("      (the game's loader logs: %s)\n", message ? message : "");
}

void Sound_ForgetAddressesInside(const void *, size_t)
{
}

typedef std::vector<unsigned char> Bytes;

static bool ReadWholeFile(std::string const &path, std::vector<char> *out)
{
	HANDLE const file = CreateFileA(path.c_str(), GENERIC_READ, FILE_SHARE_READ, 0, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, 0);

	if (file == INVALID_HANDLE_VALUE)
	{
		return false;
	}

	LARGE_INTEGER size;
	bool good = GetFileSizeEx(file, &size) && size.QuadPart > 0 && size.QuadPart < (1LL << 31);

	if (good)
	{
		out->assign((size_t)size.QuadPart, 0);
		DWORD got = 0;
		good = ReadFile(file, out->data(), (DWORD)out->size(), &got, 0) && got == out->size();
	}

	CloseHandle(file);
	return good;
}

// ---- the test's own walk of a level's bytes

struct WalkedChunk
{
	std::string name;
	size_t at;     // where its heading starts
	size_t size;   // its whole size, the heading too
};

static bool WalkedChildren(std::vector<char> const &bytes, size_t from, size_t to, std::vector<WalkedChunk> *out)
{
	out->clear();

	for (size_t at = from; at < to; )
	{
		if (to - at < 12)
		{
			return false;
		}

		int32_t size;
		memcpy(&size, bytes.data() + at + 8, 4);

		if (size < 12 || (size_t)size > to - at)
		{
			return false;
		}

		WalkedChunk const chunk = { std::string(bytes.data() + at, 8), at, (size_t)size };
		out->push_back(chunk);
		at += (size_t)size;
	}

	return true;
}

static WalkedChunk const *Named(std::vector<WalkedChunk> const &chunks, char const *name)
{
	for (WalkedChunk const &chunk : chunks)
	{
		if (chunk.name == name)
		{
			return &chunk;
		}
	}

	return nullptr;
}

static Bytes PayloadOf(std::vector<char> const &image, WalkedChunk const &chunk)
{
	return Bytes(image.begin() + (std::ptrdiff_t)(chunk.at + 12), image.begin() + (std::ptrdiff_t)(chunk.at + chunk.size));
}

// Where a chunk's payload number lies in the image (the chunk's heading is 12 bytes), or "nowhere" when the level has no such chunk
static size_t const kNowhere = (size_t)-1;

static size_t Pos(WalkedChunk const *chunk, size_t offset)
{
	return (chunk && chunk->size >= 12 + offset + 4) ? chunk->at + 12 + offset : kNowhere;
}

static void PutInt(std::vector<char> *image, size_t at, int32_t value)
{
	if (at != kNowhere && at <= image->size() && image->size() - at >= 4)
	{
		memcpy(image->data() + at, &value, 4);
	}
}

static void PutInt(Bytes *bytes, size_t at, int32_t value)
{
	if (at + 4 <= bytes->size())
	{
		memcpy(bytes->data() + at, &value, 4);
	}
}

static void Rename(std::vector<char> *image, WalkedChunk const *chunk, char first)
{
	if (chunk && chunk->at < image->size())
	{
		(*image)[chunk->at] = first;   // the chunk's name is 8 letters: its first letter changed makes it a chunk the game does not know
	}
}

// The shape of the level that has the most pieces of its own (3 or more SUBSHAPEs in its SHPFRAGS), not an outside shape
struct PieceShape
{
	size_t ordinal = 0;                      // its place among the level's REBSHAPE chunks (the loader keeps the file's order)
	WalkedChunk shape = { "", 0, 0 };
	WalkedChunk frags = { "", 0, 0 };
	std::vector<WalkedChunk> inside;         // the shape's children
	std::vector<WalkedChunk> subs;           // its SUBSHAPEs
	std::vector<std::vector<WalkedChunk>> subInside;   // the children of each SUBSHAPE
	bool found = false;
};

static PieceShape FindPieceShape(std::vector<char> const &image)
{
	PieceShape out;
	std::vector<WalkedChunk> top;

	if (image.size() < 12 || memcmp(image.data(), "REBINFF2", 8) != 0 || !WalkedChildren(image, 12, image.size(), &top))
	{
		return out;
	}

	size_t ordinal = 0;

	for (WalkedChunk const &chunk : top)
	{
		if (chunk.name != "REBSHAPE")
		{
			continue;
		}

		size_t const mine = ordinal++;
		std::vector<WalkedChunk> inside;

		if (!WalkedChildren(image, chunk.at + 12, chunk.at + chunk.size, &inside) || Named(inside, "SHPEXTFL") || !Named(inside, "SHPFRAGS"))
		{
			continue;
		}

		WalkedChunk const frags = *Named(inside, "SHPFRAGS");
		std::vector<WalkedChunk> kids, subs;

		if (!WalkedChildren(image, frags.at + 12, frags.at + frags.size, &kids))
		{
			continue;
		}

		for (WalkedChunk const &kid : kids)
		{
			if (kid.name == "SUBSHAPE")
			{
				subs.push_back(kid);
			}
		}

		if (subs.size() < 3)
		{
			continue;
		}

		if (out.found && out.subs.size() >= subs.size())
		{
			continue;   // the shape with the most pieces of its own is the one spoiled (Sulaco_a's missile3 holds 95)
		}

		out.ordinal = mine;
		out.shape = chunk;
		out.frags = frags;
		out.inside = inside;
		out.subs = subs;
		out.subInside.clear();

		for (WalkedChunk const &sub : subs)
		{
			std::vector<WalkedChunk> inner;

			if (!WalkedChildren(image, sub.at + 12, sub.at + sub.size, &inner))
			{
				inner.clear();
			}

			out.subInside.push_back(inner);
		}

		out.found = true;
	}

	return out;
}

// One of the level's placed objects that uses the ordinal-th REBSHAPE: its ID, to give to the reader
static bool ObjectOfShape(File_Chunk *level, size_t ordinal, uint8_t *id)
{
	List<Chunk *> shapes;

	level->lookup_child("REBSHAPE", shapes);

	Shape_Chunk *target = nullptr;
	size_t at = 0;

	for (LIF<Chunk *> each(&shapes); !each.done(); each.next(), at++)
	{
		if (at == ordinal)
		{
			target = dynamic_cast<Shape_Chunk *>(each());
			break;
		}
	}

	if (!target)
	{
		return false;
	}

	List<Object_Chunk *> all;

	level->list_objects(&all);

	for (LIF<Object_Chunk *> each(&all); !each.done(); each.next())
	{
		if (each() && each()->get_assoc_shape() == target)
		{
			memcpy(id, &each()->object_data.ID, 8);
			return true;
		}
	}

	return false;
}

// The bytes of one SUBSHAPE as the reader is handed them (the test's own walk, not the reader's)
static host::ShapeModePieceBytes BytesOfSub(std::vector<char> const &image, PieceShape const &shape, size_t k)
{
	host::ShapeModePieceBytes out;
	std::vector<WalkedChunk> const &inner = shape.subInside[k];

	auto const take = [&](char const *name, bool *has, Bytes *bytes)
	{
		WalkedChunk const *const chunk = Named(inner, name);

		*has = chunk != nullptr;

		if (chunk)
		{
			*bytes = PayloadOf(image, *chunk);
		}
	};

	take("SUBSHPHD", &out.hasHeader, &out.header);
	take("SHPRAWVT", &out.hasPoints, &out.points);
	take("SHPPOLYS", &out.hasPolygons, &out.polygons);
	take("SHPPNORM", &out.hasPolyNormals, &out.polyNormals);
	take("SHPVNORM", &out.hasPointNormals, &out.pointNormals);
	take("SHPUVCRD", &out.hasUv, &out.uv);
	take("FRAGDATA", &out.hasData, &out.data);
	take("FRAGLOCN", &out.hasPlace, &out.place);
	return out;
}

// ---- what "safe" means for what the reader gives

// A piece the screen can draw without reading past anything: its polygons have 3 to 5 corners, each a point of it; its normals are as many as its polygons or points (or none);
// its place is within the game's 2^24; no more polygons than the screen shows
static bool PieceIsSafe(host::ShapeModePiece const &piece, std::string *why)
{
	model::ShapeModel const &shape = piece.shape;

	if (shape.polygons.size() > host::kShapeModeMostPolygons)
	{
		*why = "more polygons than the screen shows";
		return false;
	}

	for (model::ShapePolygon const &polygon : shape.polygons)
	{
		if (polygon.cornerCount < 3 || polygon.cornerCount > 5)
		{
			*why = "a polygon with " + std::to_string((long long)polygon.cornerCount) + " corners";
			return false;
		}

		for (int c = 0; c < polygon.cornerCount; c++)
		{
			if (polygon.corners[c] < 0 || (size_t)polygon.corners[c] >= shape.points.size())
			{
				*why = "a corner that is not a point of the piece";
				return false;
			}
		}
	}

	if ((!shape.polygonNormals.empty() && shape.polygonNormals.size() != shape.polygons.size()) || (!shape.pointNormals.empty() && shape.pointNormals.size() != shape.points.size()))
	{
		*why = "normals that are not as many as the polygons or the points";
		return false;
	}

	for (int axis = 0; axis < 3; axis++)
	{
		if (piece.place[axis] < -(1 << 24) || piece.place[axis] > (1 << 24))
		{
			*why = "a place past the game's 2^24";
			return false;
		}
	}

	return true;
}

// What the reader gave for a whole object: its pieces safe; the stack view's numbers say what they mean
static bool ReadIsSafe(host::ShapeModeRead const &read, std::string *why)
{
	if (read.pieces.size() > host::kShapeModeReadMostPieces)
	{
		*why = "more pieces than the screen reads";
		return false;
	}

	for (size_t k = 0; k < read.pieces.size(); k++)
	{
		if (!PieceIsSafe(read.pieces[k], why))
		{
			*why = "piece " + std::to_string((unsigned long long)k) + ": " + *why;
			return false;
		}
	}

	if (read.places > read.pieces.size() || read.mostAtPlace > read.pieces.size() || read.different > read.pieces.size() || read.setRepeats < 1 || read.setSize > read.pieces.size())
	{
		*why = "the stack view's numbers are past the number of pieces";
		return false;
	}

	for (size_t k = 0; k < read.pieces.size(); k++)
	{
		host::ShapeModePiece const &piece = read.pieces[k];

		if (piece.atPlace < 1 || (size_t)piece.atPlace > read.pieces.size() || piece.sameAs >= (int)k)
		{
			*why = "a piece's place in the stack view is past the pieces";
			return false;
		}

		// Display overlapping shapes: drawn beside the others, on numbers that stay in the drawing's range
		for (int axis = 0; axis < 3; axis++)
		{
			if (piece.spread[axis] < -(1 << 30) || piece.spread[axis] > (1 << 30))
			{
				*why = "a piece's spread past 2^30";
				return false;
			}
		}
	}

	for (model::ShapePolygon const &polygon : read.shape.polygons)
	{
		for (int c = 0; c < polygon.cornerCount && c < 5; c++)
		{
			if (polygon.corners[c] < 0 || (size_t)polygon.corners[c] >= read.shape.points.size())
			{
				*why = "a corner of the shape that is not one of its points";
				return false;
			}
		}
	}

	if (!(read.radius >= 1.0))
	{
		*why = "a radius under 1";
		return false;
	}

	return true;
}

// ---- the hostile cases

struct SpoiledBytes
{
	char const *name;
	char const *field;    // the chunk and the field in the game's format
	char const *reason;   // why a level could hold it
	std::function<void(host::ShapeModePieceBytes *)> spoil;
};

static void BytesCases(std::vector<char> const &image, PieceShape const &shape)
{
	host::ShapeModePieceBytes const good = BytesOfSub(image, shape, 0);
	host::ShapeModePiece goodPiece;

	Check(host::ShapeMode_PieceFromBytes(good, &goodPiece), "the first sub-shape, unspoiled, is read (positive control)");
	Check(!goodPiece.shape.points.empty() && !goodPiece.shape.polygons.empty(), "and it has points and polygons: " + std::to_string((unsigned long long)goodPiece.shape.points.size()) + " and " + std::to_string((unsigned long long)goodPiece.shape.polygons.size()));

	// The safe-piece check can refuse (a negative control for the check itself)
	{
		host::ShapeModePiece broken = goodPiece;
		std::string why;

		broken.shape.polygons[0].corners[0] = (int32_t)broken.shape.points.size() + 5;
		Check(!PieceIsSafe(broken, &why), "a piece with a corner past its points is NOT safe (the check can refuse): " + why);
		broken = goodPiece;
		broken.place[1] = (1 << 24) + 1;
		Check(!PieceIsSafe(broken, &why), "a piece placed at 2^24+1 is NOT safe: " + why);
	}

	std::vector<SpoiledBytes> const cases = {
		{ "header 0 bytes", "SUBSHPHD: its size", "a SUBSHAPE whose header chunk is empty (a cut-short file)", [](host::ShapeModePieceBytes *b) { b->header.clear(); } },
		{ "header 43 bytes", "SUBSHPHD: its size (44 bytes: flags, number, points, polygons, radius, six extents)", "one byte short of the header the game reads (Shape_Sub_Shape_Header_Chunk)", [](host::ShapeModePieceBytes *b) { b->header.resize(43); } },
		{ "header 44 bytes of 0xff", "SUBSHPHD: every number -1", "a header of all ones", [](host::ShapeModePieceBytes *b) { b->header.assign(44, 0xff); } },
		{ "header says 2^31-1 points", "SUBSHPHD: the number of points", "a count made up to size a buffer", [](host::ShapeModePieceBytes *b) { PutInt(&b->header, 8, 0x7fffffff); } },
		{ "header says 2^31-1 polygons", "SUBSHPHD: the number of polygons", "a count made up to size a buffer", [](host::ShapeModePieceBytes *b) { PutInt(&b->header, 12, 0x7fffffff); } },
		{ "header says -1 polygons", "SUBSHPHD: the number of polygons", "a count below 0", [](host::ShapeModePieceBytes *b) { PutInt(&b->header, 12, -1); } },
		{ "header says 0 points, 0 polygons", "SUBSHPHD: the two counts", "a piece with no points: the counts say none, the chunks still hold their points", [](host::ShapeModePieceBytes *b) { PutInt(&b->header, 8, 0); PutInt(&b->header, 12, 0); } },
		{ "points chunk empty", "SHPRAWVT: its size", "a sub-shape whose points were cut away", [](host::ShapeModePieceBytes *b) { b->points.clear(); } },
		{ "points chunk cut in half", "SHPRAWVT: its size (12 bytes a point)", "fewer points than the header counts", [](host::ShapeModePieceBytes *b) { b->points.resize(b->points.size() / 2); } },
		{ "points chunk 1 byte over", "SHPRAWVT: its size", "a size that is not a whole number of points", [](host::ShapeModePieceBytes *b) { b->points.push_back(0); } },
		{ "first point at 2^31-1, -2^31", "SHPRAWVT: a point's x and y", "points as far out as 32 bits go", [](host::ShapeModePieceBytes *b) { PutInt(&b->points, 0, 0x7fffffff); PutInt(&b->points, 4, (int32_t)0x80000000); } },
		{ "polygons chunk empty", "SHPPOLYS: its size", "a sub-shape whose polygons were cut away", [](host::ShapeModePieceBytes *b) { b->polygons.clear(); } },
		{ "polygons chunk cut in half", "SHPPOLYS: its size (36 bytes a polygon)", "fewer polygons than the header counts", [](host::ShapeModePieceBytes *b) { b->polygons.resize(b->polygons.size() / 2); } },
		{ "first corner past the points", "SHPPOLYS: a polygon's first corner number", "a corner that is not a point", [](host::ShapeModePieceBytes *b) { PutInt(&b->polygons, 16, 0x7fffffff); } },
		{ "first corner -5", "SHPPOLYS: a polygon's first corner number", "a negative point number (only -1 means 'no corner')", [](host::ShapeModePieceBytes *b) { PutInt(&b->polygons, 16, -5); } },
		{ "first polygon's normal number 2^31-1", "SHPPOLYS: a polygon's normal number", "a normal that does not exist", [](host::ShapeModePieceBytes *b) { PutInt(&b->polygons, 4, 0x7fffffff); } },
		{ "first polygon's colour all ones", "SHPPOLYS: a polygon's colour word (picture number and texture-list number)", "a picture number and a list number as large as they go", [](host::ShapeModePieceBytes *b) { PutInt(&b->polygons, 12, -1); } },
		{ "polygon normals 1 byte", "SHPPNORM: its size", "normals cut short", [](host::ShapeModePieceBytes *b) { b->polyNormals.assign(1, 0); b->hasPolyNormals = true; } },
		{ "polygon normals NaN", "SHPPNORM: a normal's x", "a float that is not a number", [](host::ShapeModePieceBytes *b) { if (b->polyNormals.size() >= 4) { PutInt(&b->polyNormals, 0, 0x7fc00000); } } },
		{ "point normals 5 bytes", "SHPVNORM: its size", "normals cut short", [](host::ShapeModePieceBytes *b) { b->pointNormals.assign(5, 0); b->hasPointNormals = true; } },
		{ "texture lists 3 bytes", "SHPUVCRD: its size", "a texture-place chunk cut inside its first number", [](host::ShapeModePieceBytes *b) { b->uv.assign(3, 0); b->hasUv = true; } },
		{ "texture lists say 2^31-1 lists", "SHPUVCRD: the number of lists", "a count made up to size a buffer", [](host::ShapeModePieceBytes *b) { if (b->uv.size() >= 4) { PutInt(&b->uv, 0, 0x7fffffff); } else { b->uv.assign(8, 0); PutInt(&b->uv, 0, 0x7fffffff); b->hasUv = true; } } },
		{ "texture lists say -1 lists", "SHPUVCRD: the number of lists", "a count below 0", [](host::ShapeModePieceBytes *b) { if (b->uv.size() >= 4) { PutInt(&b->uv, 0, -1); } else { b->uv.assign(8, 0); PutInt(&b->uv, 0, -1); b->hasUv = true; } } },
		{ "texture lists cut in half", "SHPUVCRD: its size", "texture places cut short", [](host::ShapeModePieceBytes *b) { b->uv.resize(b->uv.size() / 2); } },
		{ "no FRAGDATA", "FRAGDATA: the chunk is not there", "the game takes 1 piece for each when the chunk is missing", [](host::ShapeModePieceBytes *b) { b->hasData = false; b->data.clear(); } },
		{ "FRAGDATA 0 bytes", "FRAGDATA: its size", "a count chunk with no number in it", [](host::ShapeModePieceBytes *b) { b->data.clear(); } },
		{ "FRAGDATA 3 bytes", "FRAGDATA: its size", "a count chunk cut inside its number", [](host::ShapeModePieceBytes *b) { b->data.assign(3, 0); } },
		{ "FRAGDATA -1", "FRAGDATA: how many one break throws", "a count below 0", [](host::ShapeModePieceBytes *b) { b->data.assign(4, 0); PutInt(&b->data, 0, -1); b->hasData = true; } },
		{ "FRAGDATA 2^31-1", "FRAGDATA: how many one break throws", "a count made up to be large", [](host::ShapeModePieceBytes *b) { b->data.assign(4, 0); PutInt(&b->data, 0, 0x7fffffff); b->hasData = true; } },
		{ "no FRAGLOCN", "FRAGLOCN: the chunk is not there", "the game starts such a piece at a random spot in the shape's box", [](host::ShapeModePieceBytes *b) { b->hasPlace = false; b->place.clear(); } },
		{ "FRAGLOCN 0 bytes", "FRAGLOCN: its size", "a place chunk with no numbers", [](host::ShapeModePieceBytes *b) { b->place.clear(); } },
		{ "FRAGLOCN 11 bytes", "FRAGLOCN: its size (three whole numbers)", "a place chunk cut inside its last number", [](host::ShapeModePieceBytes *b) { b->place.assign(11, 0x7f); } },
		{ "FRAGLOCN x = 2^24+1", "FRAGLOCN: the place's x", "the first place the game's loader refuses (chunk.hpp CheckPlace: farther than 2^24); the reader takes it as no place", [](host::ShapeModePieceBytes *b) { b->place.assign(12, 0); PutInt(&b->place, 0, (1 << 24) + 1); b->hasPlace = true; } },
		{ "FRAGLOCN x = 2^24", "FRAGLOCN: the place's x", "the farthest place the game's loader takes (2^24 itself)", [](host::ShapeModePieceBytes *b) { b->place.assign(12, 0); PutInt(&b->place, 0, 1 << 24); b->hasPlace = true; } },
		{ "FRAGLOCN y = 2^24-1", "FRAGLOCN: the place's y", "a place just inside the farthest", [](host::ShapeModePieceBytes *b) { b->place.assign(12, 0); PutInt(&b->place, 4, (1 << 24) - 1); b->hasPlace = true; } },
		{ "FRAGLOCN z = -2^24-1", "FRAGLOCN: the place's z", "the first negative place the game's loader refuses", [](host::ShapeModePieceBytes *b) { b->place.assign(12, 0); PutInt(&b->place, 8, -(1 << 24) - 1); b->hasPlace = true; } },
		{ "FRAGLOCN 2^31-1, -2^31, 2^31-1", "FRAGLOCN: the three numbers", "places as far out as 32 bits go", [](host::ShapeModePieceBytes *b) { b->place.assign(12, 0); PutInt(&b->place, 0, 0x7fffffff); PutInt(&b->place, 4, (int32_t)0x80000000); PutInt(&b->place, 8, 0x7fffffff); b->hasPlace = true; } },
		{ "FRAGLOCN 4096 bytes", "FRAGLOCN: its size", "a place chunk far longer than three numbers", [](host::ShapeModePieceBytes *b) { b->place.assign(4096, 0x41); b->hasPlace = true; } },
		{ "header chunk missing", "SUBSHAPE: no SUBSHPHD", "a sub-shape with no header", [](host::ShapeModePieceBytes *b) { b->hasHeader = false; b->header.clear(); } },
		{ "points chunk missing", "SUBSHAPE: no SHPRAWVT", "a sub-shape with no points", [](host::ShapeModePieceBytes *b) { b->hasPoints = false; b->points.clear(); } },
		{ "polygons chunk missing", "SUBSHAPE: no SHPPOLYS", "a sub-shape with no polygons", [](host::ShapeModePieceBytes *b) { b->hasPolygons = false; b->polygons.clear(); } },
		{ "a chunk of it could not be taken from the file", "OpenLevelFile::PayloadOf refused a chunk", "a chunk the editor's store cannot give", [](host::ShapeModePieceBytes *b) { b->unreadable = true; } },
	};

	for (SpoiledBytes const &one : cases)
	{
		host::ShapeModePieceBytes spoiled = good;
		host::ShapeModePiece piece;
		std::string why;

		one.spoil(&spoiled);
		printf("  case (Shape Mode's reader, bytes handed straight): %s\n      field: %s\n      reason: %s\n", one.name, one.field, one.reason);

		bool const read = host::ShapeMode_PieceFromBytes(spoiled, &piece);

		if (read)
		{
			Check(PieceIsSafe(piece, &why), std::string(one.name) + ": read, and safe to draw (" + std::to_string((unsigned long long)piece.shape.points.size()) + " points, " + std::to_string((unsigned long long)piece.shape.polygons.size()) + " polygons, count " + std::to_string((long long)piece.count) + ", place " + std::to_string((long long)piece.place[0]) + " " + std::to_string((long long)piece.place[1]) + " " + std::to_string((long long)piece.place[2]) + ") " + why);
		}
		else
		{
			Check(true, std::string(one.name) + ": left out (said in the piece note as 'could not be read')");
		}

		// among others of its kind, through the loop and the stack view: the whole result is safe, the note is said
		std::vector<host::ShapeModePieceBytes> subs = { good, spoiled, spoiled, good };
		host::ShapeModeRead whole;

		whole.shape = goodPiece.shape;
		host::ShapeMode_PiecesFromBytes(subs, 0, 0, &whole);
		host::ShapeMode_AnalysePieces(&whole);
		Check(ReadIsSafe(whole, &why), std::string(one.name) + ": with others in the loop and the stack view, " + std::to_string((unsigned long long)whole.pieces.size()) + " pieces, safe " + why);
		Check(read ? whole.pieceNote.empty() : (!whole.pieceNote.empty() && whole.pieces.size() == 2), std::string(one.name) + ": the note says what was left out: '" + whole.pieceNote + "'");
	}
}

// Pieces at one place whose points are as far apart as 32 bits go: the stack view's side-by-side numbers
static void SpreadCase(std::vector<char> const &image, PieceShape const &shape)
{
	printf("  case (Shape Mode's reader, bytes handed straight): two pieces at one place, one with its points at -2^31 and 2^31-1\n      field: SHPRAWVT: a point's x, with FRAGLOCN the same on both\n      reason: points as far out as 32 bits go: the width of the piece is 2^32-1, wider than a whole number of 32 bits holds\n");

	host::ShapeModePieceBytes good = BytesOfSub(image, shape, 0);

	good.place.assign(12, 0);
	good.hasPlace = true;

	host::ShapeModePieceBytes wide = good;

	PutInt(&wide.points, 0, (int32_t)0x80000000);
	PutInt(&wide.points, 12, 0x7fffffff);

	// the header's extents and the number of points stay as they were: the points are in the same count

	std::vector<host::ShapeModePieceBytes> subs = { wide, wide };
	host::ShapeModeRead whole;
	std::string why;

	host::ShapeMode_PiecesFromBytes(subs, 0, 0, &whole);
	Check(whole.pieces.size() == 2, "both wide pieces are read: " + std::to_string((unsigned long long)whole.pieces.size()));
	host::ShapeMode_AnalysePieces(&whole);

	if (whole.pieces.size() == 2)
	{
		Check(ReadIsSafe(whole, &why), "the stack view of two very wide pieces at one place is safe " + why);
		Check((long long)whole.pieces[1].spread[0] - (long long)whole.pieces[0].spread[0] >= (1 << 20), "side by side means apart: the two pieces' spreads differ by " + std::to_string((long long)whole.pieces[1].spread[0] - (long long)whole.pieces[0].spread[0]));
	}
}

// 1200 pieces handed straight, and the counts the walker could not copy
static void ManyCase(std::vector<char> const &image, PieceShape const &shape)
{
	printf("  case (Shape Mode's reader, bytes handed straight): 1200 pieces, then 1000 exactly, then 999 and 5000 more past the cap\n      field: SHPFRAGS: the number of SUBSHAPEs\n      reason: the game's loader allows about 100 pieces in one break, but a file with more is a file the game refuses; the screen must hold its own cap whatever the loader does\n");

	host::ShapeModePieceBytes const good = BytesOfSub(image, shape, 0);
	host::ShapeModeRead whole;
	std::string why;

	std::vector<host::ShapeModePieceBytes> many(1200, good);

	host::ShapeMode_PiecesFromBytes(many, 0, 0, &whole);
	host::ShapeMode_AnalysePieces(&whole);
	Check(whole.pieces.size() == host::kShapeModeReadMostPieces, "1200 pieces give the first 1000: " + std::to_string((unsigned long long)whole.pieces.size()));
	Check(whole.pieceNote.find("200 more are left out") != std::string::npos, "and say so: '" + whole.pieceNote + "'");
	Check(ReadIsSafe(whole, &why), "and what was read is safe " + why);

	many.resize(host::kShapeModeReadMostPieces);
	host::ShapeMode_PiecesFromBytes(many, 0, 0, &whole);
	Check(whole.pieces.size() == 1000 && whole.pieceNote.empty(), "exactly 1000 pieces are all read, with nothing said: '" + whole.pieceNote + "'");

	many.resize(host::kShapeModeReadMostPieces - 1);
	host::ShapeMode_PiecesFromBytes(many, 5000, 0, &whole);
	Check(whole.pieces.size() == 999 && whole.pieceNote.find("5000 more are left out") != std::string::npos, "999 read and 5000 more the walker did not copy are counted: '" + whole.pieceNote + "'");

	// no sub-shapes at all, and ones that are not chunks
	host::ShapeMode_PiecesFromBytes(std::vector<host::ShapeModePieceBytes>(), 0, 3, &whole);
	Check(whole.pieces.empty() && whole.pieceNote.find("3 of its pieces could not be read") != std::string::npos, "3 SUBSHAPEs that are not chunks with children are counted, none read: '" + whole.pieceNote + "'");
	host::ShapeMode_AnalysePieces(&whole);
	Check(ReadIsSafe(whole, &why), "the stack view of no pieces is safe " + why);
}

// ---- the level as the loader takes it, with a field spoiled in its bytes

struct SpoiledLevel
{
	char const *name;
	char const *field;
	char const *reason;
	std::function<void(std::vector<char> *, PieceShape const &)> spoil;
};

static std::string FirstWords(std::string const &words)
{
	return words.size() > 160 ? words.substr(0, 160) + "..." : words;
}

static void LevelCases(std::vector<char> const &original, PieceShape const &shape, OpenLevelFile *open, uint8_t const *id)
{
	auto const sub = [](PieceShape const &s, char const *name, size_t k = 0) -> const WalkedChunk *
	{
		return k < s.subInside.size() ? Named(s.subInside[k], name) : nullptr;
	};

	std::vector<SpoiledLevel> const cases = {
		{ "FRAGLOCN x = 2^24+1", "FRAGLOCN: the place's x (first sub-shape)", "the first place the game's loader refuses (CheckPlace: farther than 2^24)", [&](std::vector<char> *im, PieceShape const &s) { PutInt(im, Pos(sub(s, "FRAGLOCN"), 0), (1 << 24) + 1); } },
		{ "FRAGLOCN x = 2^24", "FRAGLOCN: the place's x (first sub-shape)", "the farthest place the game's loader takes", [&](std::vector<char> *im, PieceShape const &s) { PutInt(im, Pos(sub(s, "FRAGLOCN"), 0), 1 << 24); } },
		{ "FRAGLOCN y = 2^31-1", "FRAGLOCN: the place's y", "a place as far out as 32 bits go", [&](std::vector<char> *im, PieceShape const &s) { PutInt(im, Pos(sub(s, "FRAGLOCN"), 4), 0x7fffffff); } },
		{ "FRAGLOCN z = -2^31", "FRAGLOCN: the place's z", "a place as far out as 32 bits go", [&](std::vector<char> *im, PieceShape const &s) { PutInt(im, Pos(sub(s, "FRAGLOCN"), 8), (int32_t)0x80000000); } },
		{ "FRAGDATA -1", "FRAGDATA: how many one break throws", "a count below 0", [&](std::vector<char> *im, PieceShape const &s) { PutInt(im, Pos(sub(s, "FRAGDATA"), 0), -1); } },
		{ "FRAGDATA 2^31-1", "FRAGDATA: how many one break throws", "a count made up to be large", [&](std::vector<char> *im, PieceShape const &s) { PutInt(im, Pos(sub(s, "FRAGDATA"), 0), 0x7fffffff); } },
		{ "FRAGDATA 0", "FRAGDATA: how many one break throws", "a count of 0: the piece is never thrown", [&](std::vector<char> *im, PieceShape const &s) { PutInt(im, Pos(sub(s, "FRAGDATA"), 0), 0); } },
		{ "SUBSHPHD points = 2^31-1", "SUBSHPHD: the number of points", "a count that disagrees with the points chunk", [&](std::vector<char> *im, PieceShape const &s) { PutInt(im, Pos(sub(s, "SUBSHPHD"), 8), 0x7fffffff); } },
		{ "SUBSHPHD polygons = -1", "SUBSHPHD: the number of polygons", "a count below 0", [&](std::vector<char> *im, PieceShape const &s) { PutInt(im, Pos(sub(s, "SUBSHPHD"), 12), -1); } },
		{ "SUBSHPHD radius = NaN", "SUBSHPHD: the radius (a float)", "a float that is not a number", [&](std::vector<char> *im, PieceShape const &s) { PutInt(im, Pos(sub(s, "SUBSHPHD"), 16), 0x7fc00000); } },
		{ "SUBSHPHD radius = infinity", "SUBSHPHD: the radius (a float)", "a float that is not finite", [&](std::vector<char> *im, PieceShape const &s) { PutInt(im, Pos(sub(s, "SUBSHPHD"), 16), 0x7f800000); } },
		{ "SUBSHPHD box turned over", "SUBSHPHD: the six extents (max x set to -2^31, min x to 2^31-1)", "a box whose largest is below its smallest", [&](std::vector<char> *im, PieceShape const &s) { PutInt(im, Pos(sub(s, "SUBSHPHD"), 20), (int32_t)0x80000000); PutInt(im, Pos(sub(s, "SUBSHPHD"), 24), 0x7fffffff); } },
		{ "SHPRAWVT renamed", "SUBSHAPE: its points chunk is a chunk the game does not know", "a sub-shape with no points", [&](std::vector<char> *im, PieceShape const &s) { Rename(im, sub(s, "SHPRAWVT"), 'X'); } },
		{ "SHPPOLYS renamed", "SUBSHAPE: its polygons chunk is a chunk the game does not know", "a sub-shape with no polygons", [&](std::vector<char> *im, PieceShape const &s) { Rename(im, sub(s, "SHPPOLYS"), 'X'); } },
		{ "SUBSHPHD renamed", "SUBSHAPE: its header chunk is a chunk the game does not know", "a sub-shape with no header", [&](std::vector<char> *im, PieceShape const &s) { Rename(im, sub(s, "SUBSHPHD"), 'X'); } },
		{ "FRAGLOCN renamed", "SUBSHAPE: its place chunk is a chunk the game does not know", "a piece with no place", [&](std::vector<char> *im, PieceShape const &s) { Rename(im, sub(s, "FRAGLOCN"), 'X'); } },
		{ "FRAGDATA renamed", "SUBSHAPE: its count chunk is a chunk the game does not know", "a piece with no count", [&](std::vector<char> *im, PieceShape const &s) { Rename(im, sub(s, "FRAGDATA"), 'X'); } },
		{ "first corner past the points", "SHPPOLYS: a polygon's first corner number (first sub-shape)", "a corner that is not a point", [&](std::vector<char> *im, PieceShape const &s) { PutInt(im, Pos(sub(s, "SHPPOLYS"), 16), 0x7fffffff); } },
		{ "first corner -5", "SHPPOLYS: a polygon's first corner number", "a negative point number", [&](std::vector<char> *im, PieceShape const &s) { PutInt(im, Pos(sub(s, "SHPPOLYS"), 16), -5); } },
		{ "first polygon colour all ones", "SHPPOLYS: a polygon's colour word", "the largest picture number and list number", [&](std::vector<char> *im, PieceShape const &s) { PutInt(im, Pos(sub(s, "SHPPOLYS"), 12), -1); } },
		{ "first point at 2^31-1, -2^31", "SHPRAWVT: a point's x and y (first sub-shape)", "points as far out as 32 bits go", [&](std::vector<char> *im, PieceShape const &s) { PutInt(im, Pos(sub(s, "SHPRAWVT"), 0), 0x7fffffff); PutInt(im, Pos(sub(s, "SHPRAWVT"), 4), (int32_t)0x80000000); } },
		{ "the shape's own first point at 2^31-1", "SHPRAWVT of the shape itself: a point's x", "a point as far out as 32 bits go", [&](std::vector<char> *im, PieceShape const &s) { PutInt(im, Pos(Named(s.inside, "SHPRAWVT"), 0), 0x7fffffff); } },
		{ "the shape's own first corner past its points", "SHPPOLYS of the shape itself: a polygon's first corner", "a corner that is not a point", [&](std::vector<char> *im, PieceShape const &s) { PutInt(im, Pos(Named(s.inside, "SHPPOLYS"), 16), 0x7fffffff); } },
		{ "the shape's own first polygon colour all ones", "SHPPOLYS of the shape itself: a polygon's colour word", "the largest picture number and list number: a picture the level does not have", [&](std::vector<char> *im, PieceShape const &s) { PutInt(im, Pos(Named(s.inside, "SHPPOLYS"), 12), -1); } },
		{ "SHPFRAGS renamed", "REBSHAPE: its pieces chunk is a chunk the game does not know", "a shape with no pieces of its own", [&](std::vector<char> *im, PieceShape const &s) { Rename(im, &s.frags, 'X'); } },
		{ "first SUBSHAPE called SHPFRGTP", "SHPFRAGS: a child named as a level-wide fragment type", "the pieces chunk of another kind where a sub-shape is", [&](std::vector<char> *im, PieceShape const &s) { memcpy(im->data() + s.subs[0].at, "SHPFRGTP", 8); } },
	};

	for (SpoiledLevel const &one : cases)
	{
		std::vector<char> image = original;

		printf("  case (the level, the game's loader first): %s\n      field: %s\n      reason: %s\n", one.name, one.field, one.reason);

		// a field the first sub-shape does not have (no FRAGDATA, say) leaves the level as the original, which is said
		one.spoil(&image, shape);

		if (image == original)
		{
			Check(true, std::string(one.name) + ": this level does not have the field (nothing to spoil)");
			continue;
		}

		LevelOpenResult const opened = open->ReplaceLevel(image);

		if (opened != LevelOpenResult::Opened)
		{
			Check(true, std::string(one.name) + ": DOOR = the game's loader, which refused the level at open (result " + std::to_string((int)opened) + "), so Shape Mode never gets it");
			// the level the editor holds is the one before: still the original
			continue;
		}

		host::ShapeModeRead read;
		std::string words, why;
		bool const took = host::ShapeMode_ReadShape(open->Level(), open, id, &read, &words);

		if (took)
		{
			Check(ReadIsSafe(read, &why), std::string(one.name) + ": the loader took it; DOOR = Shape Mode's reader: read, " + std::to_string((unsigned long long)read.pieces.size()) + " pieces, safe " + why + "; pieces said: '" + read.pieceNote + "'");
		}
		else
		{
			Check(words.rfind("Shape Mode: ", 0) == 0 && words.size() > 12, std::string(one.name) + ": the loader took it; DOOR = Shape Mode's reader: refused in words: '" + FirstWords(words) + "'");
		}

		// the original again for the next case
		Check(open->ReplaceLevel(original) == LevelOpenResult::Opened, std::string(one.name) + ": the unspoiled level is put back");
	}
}

static void OneLevel(std::string const &path)
{
	printf("LEVEL %s\n", path.c_str());

	std::vector<char> original;

	Check(ReadWholeFile(path, &original), "the level is read (it is only read, never written)");

	if (original.empty())
	{
		return;
	}

	if (original.size() >= 8 && memcmp(original.data(), "REBCRIF1", 8) == 0)
	{
		std::vector<char> unpacked;

		Check(LevelFile_Unpack(original, (size_t)1 << 29, &unpacked) == LevelUnpackResult::Done, "the packed level is unpacked by the game's own checked decoder");
		original.swap(unpacked);
	}

	PieceShape const shape = FindPieceShape(original);

	if (!shape.found)
	{
		printf("  this level has no shape of its own with 3 or more pieces: nothing to spoil here\n");
		return;
	}

	printf("  the shape is REBSHAPE number %llu in file order, with %llu SUBSHAPEs\n", (unsigned long long)shape.ordinal, (unsigned long long)shape.subs.size());

	OpenLevelFile open;
	Check(open.Open(path.c_str()) == LevelOpenResult::Opened || open.ReplaceLevel(original) == LevelOpenResult::Opened, "the game's loader takes the level, and the editor pairs it");

	if (!open.Level())
	{
		return;
	}

	uint8_t id[8] = { 0 };

	Check(ObjectOfShape(open.Level(), shape.ordinal, id), "an object that uses the shape is found");

	// the unspoiled level: positive control
	{
		host::ShapeModeRead read;
		std::string words, why;

		Check(host::ShapeMode_ReadShape(open.Level(), &open, id, &read, &words), "the unspoiled level is read by Shape Mode's reader: " + words);
		Check(read.pieces.size() == shape.subs.size() && read.pieceNote.empty(), "with the pieces the test counted in the file's own bytes: " + std::to_string((unsigned long long)read.pieces.size()) + " of " + std::to_string((unsigned long long)shape.subs.size()) + " '" + read.pieceNote + "'");
		Check(ReadIsSafe(read, &why), "and they are safe " + why);
	}

	// ids that name no object, and no id at all
	{
		host::ShapeModeRead read;
		std::string words;
		uint8_t const nobody[8] = { 0xab, 0xab, 0xab, 0xab, 0xab, 0xab, 0xab, 0x01 };

		printf("  case (the reader): an object that is not in the level\n      field: the 8-byte object key the screen is given\n      reason: a key kept from before an object was taken out\n");
		Check(!host::ShapeMode_ReadShape(open.Level(), &open, nobody, &read, &words) && words.rfind("Shape Mode: ", 0) == 0, "refused in words: '" + FirstWords(words) + "'");
		printf("  case (the reader): no key, no level, no store\n      field: the pointers the screen passes\n      reason: a call made when nothing is open\n");
		Check(!host::ShapeMode_ReadShape(open.Level(), &open, nullptr, &read, &words) && words.rfind("Shape Mode: ", 0) == 0, "no key: refused in words: '" + words + "'");
		Check(!host::ShapeMode_ReadShape(nullptr, &open, id, &read, &words) && words.rfind("Shape Mode: ", 0) == 0, "no level: refused in words: '" + words + "'");
		Check(!host::ShapeMode_ReadShape(open.Level(), nullptr, id, &read, &words) && words.rfind("Shape Mode: ", 0) == 0, "no store: refused in words: '" + words + "'");
		Check(!host::ShapeMode_ReadShape(open.Level(), &open, id, nullptr, &words) && words.rfind("Shape Mode: ", 0) == 0, "no place for the answer: refused in words: '" + words + "'");
		Check(host::ShapeMode_ReadShape(open.Level(), &open, id, &read, nullptr), "no place for the words: still read");
	}

	BytesCases(original, shape);
	SpreadCase(original, shape);
	ManyCase(original, shape);
	LevelCases(original, shape, &open, id);
}

int main(int argc, char **argv)
{
	setvbuf(stdout, NULL, _IONBF, 0);

	if (argc < 2)
	{
		printf("  host_shape_mode_read_test <a level that has a shape with pieces of its own> [<another>]: no level was named, so nothing was tested here\n");
		printf("All checks passed\n");
		return 0;
	}

	if (getenv("SHAPE_MODE_READ_ASAN_CONTROL"))
	{
		// ONE byte past a buffer, on purpose: the address sanitizer build must stop here and say so (the control that shows it is looking)
		std::vector<unsigned char> sixteen(16, 1);
		volatile unsigned char const *const bad = sixteen.data();

		printf("  the control reads one byte past a 16-byte buffer\n");
		printf("  %d\n", (int)bad[16]);
		return 0;
	}

	for (int k = 1; k < argc; k++)
	{
		OneLevel(argv[k]);
	}

	printf("%d checks run, %d failed\n", checksRun, checksFailed);

	if (checksFailed == 0)
	{
		printf("All checks passed\n");
	}

	return checksFailed == 0 ? 0 : 1;
}
