// The test for openinteng/modes/shape-mode/shape_pieces_write.cpp: the slicer's pieces put into a REAL level (the first program argument) as one shape's own
// pieces, read by the game's own loader, saved as a COPY (never the opened file) and opened again. Written 2026-12-18 for AVP_OpenInteng.
// AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// USE: host_shape_pieces_write_test.exe <a level .rif> <a folder it may write its copies into (made if it isn't there)> [<a level with a repeated
// set of pieces> [Colony, genshd1.rif [Area52, area52.rif]]]. With no arguments it says so and passes.
//
// The level's bytes are walked by a walker of the test's own; the pieces' expected bytes are model::PiecesAsChunks' (tested alone in
// shape_pieces_chunks_test). Checked:
//  1. ShapePieces_Now on the first shape that is the level's own (no SHPEXTFL) and has its own pieces: their number, its break sound, not an outside shape;
// 1b. ShapePieces_MeshOf gives that shape as the mesh the test reads from its own chunks, and refuses a number no shape has;
//  2. the shape cut by the slicer (its own points, polygons and texture lists) and Apply WITHOUT the mapper's yes: refused, the level's bytes as they were;
//  3. Apply with it: the level is the game loader's (ReplaceLevel), its Generation one more; the shape's SHPFRAGS holds exactly the new pieces, byte
//     for byte, then its break sound (when it had one), and no type; every other top chunk, and every other child of the shape, is as it was;
//  4. the game's own chunk library holds them: one shape whose SHPFRAGS has a SUBSHAPE for each piece, with the piece's counts and its FRAGLOCN place;
//  5. the level saved as a copy and opened again by the game's loader holds the same pieces;
//  6. the way back: PutBack gives back the level byte for byte; a second PutBack is refused; a way back after another edit is refused, nothing changed;
//  7. a shape with no SHPFRAGS gets one at its end with no question asked;
//  8. refused, the level's bytes as they were: no such shape number, the slicer's own refusal;
//  9. an outside shape (SHPEXTFL), when the level has one: ShapePieces_Now says so, and Apply's words say what the editor's next open does;
// 10. pieces that repeat (the third argument, a level that has them: Sulaco_a's missile3 holds one set of 19 five times): for every shape of that
//     level with pieces of its own, ShapePieces_Now's counts (thrown, different pieces, different places, the set's repeats) are the test's own,
//     worked out here piece by piece; the most repeated is replaced, its words say so, and its list repeats no more.
// 11. a trial (ShapePieces_Try): refused with no way back; in, with no yes asked, the level marked changed; put back, the level byte for byte as
//     opened and not marked changed.
// 12. picture numbers, against the parent's table as the game's loader takes it (the test reads the lists itself): a piece using a number the
//     level's list doesn't hold is refused, the level as it was; an outside shape with its own list (SHPEXTFL > BMPLSTST) is held to THAT list:
//     a number only the level's list holds is refused for it, its own pieces are taken.
// 13. fewer cap polygons (the fourth argument, Colony): its medical box (shape 530, 136 polygons) cut into 8 pieces, its caps and polygons as
//     cut and joined, printed; fewer joined, from the same cuts; the joined pieces put in by Apply, and the game's loader takes them.
// 14. a closed shape gives closed pieces (the fifth argument, Area52): its lockers (shape 637, 4 boxes) cut into 8 pieces, all 8 closed edge for edge.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <map>
#include <set>
#include <string>
#include <tuple>
#include <vector>

#include <windows.h>

#include "chunk.hpp"
#include "chunk_object.hpp"
#include "chunk_shape.hpp"
#include "mishchnk.hpp"
#include "level_file.h"
#include "shape_model.h"
#include "shape_pieces_chunks.h"
#include "avpx_pieces_mark.h"
#include "shape_update.h"
#include "shape_pieces_write.h"
#include "shape_slicer.h"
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

static std::vector<char> BytesOf(std::vector<char> const &bytes, WalkedChunk const &chunk)
{
	return std::vector<char>(bytes.begin() + (std::ptrdiff_t)chunk.at, bytes.begin() + (std::ptrdiff_t)(chunk.at + chunk.size));
}

static std::vector<char> PayloadOf(std::vector<char> const &bytes, WalkedChunk const &chunk)
{
	return std::vector<char>(bytes.begin() + (std::ptrdiff_t)(chunk.at + 12), bytes.begin() + (std::ptrdiff_t)(chunk.at + chunk.size));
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

// A level shape: its place among the top chunks, its number, its children, and its SHPFRAGS' children
struct LevelShape
{
	size_t topAt = 0;
	int32_t number = 0;
	std::vector<WalkedChunk> inside;
	bool hasFrags = false;
	std::vector<WalkedChunk> fragsInside;
};

static bool ShapesOf(std::vector<char> const &image, std::vector<WalkedChunk> *top, std::vector<LevelShape> *shapes)
{
	shapes->clear();

	if (image.size() < 12 || memcmp(image.data(), "REBINFF2", 8) != 0 || !WalkedChildren(image, 12, image.size(), top))
	{
		return false;
	}

	for (size_t i = 0; i < top->size(); i++)
	{
		WalkedChunk const &chunk = (*top)[i];
		LevelShape shape;

		if (chunk.name != "REBSHAPE" || !WalkedChildren(image, chunk.at + 12, chunk.at + chunk.size, &shape.inside))
		{
			continue;
		}

		WalkedChunk const *const head = Named(shape.inside, "SHPHEAD1");

		if (!head || head->size < 12 + 24)
		{
			continue;
		}

		memcpy(&shape.number, image.data() + head->at + 12 + 20, 4);
		shape.topAt = i;

		WalkedChunk const *const frags = Named(shape.inside, "SHPFRAGS");

		if (frags)
		{
			shape.hasFrags = true;

			if (!WalkedChildren(image, frags->at + 12, frags->at + frags->size, &shape.fragsInside))
			{
				return false;
			}
		}

		shapes->push_back(shape);
	}

	return true;
}

// The picture numbers a list (BMPNAMES or BMPLSTST) makes usable, read by the test itself: a head word (the count in its low 16 bits), then
// for each entry flags, index, version, priority, transparency and a name ended by a 0 and padded to 4; an entry flagged not for the PC
// (0x800) sets no picture. False for a list that doesn't fit its chunk.
static bool UsablePictures(std::vector<char> const &bytes, WalkedChunk const &list, std::set<int32_t> *usable)
{
	usable->clear();
	size_t at = list.at + 12;
	size_t const end = list.at + list.size;
	int32_t head = 0;

	if (end - at < 4)
	{
		return false;
	}

	memcpy(&head, bytes.data() + at, 4);
	at += 4;

	for (int32_t i = 0; i < (head & 0xffff); i++)
	{
		int32_t flags = 0, index = 0;

		if (end - at < 24)
		{
			return false;
		}

		memcpy(&flags, bytes.data() + at, 4);
		memcpy(&index, bytes.data() + at + 4, 4);
		size_t length = 0;

		while (at + 20 + length < end && bytes[at + 20 + length] != 0)
		{
			length++;
		}

		if (at + 20 + length >= end)
		{
			return false;
		}

		if (!(flags & 0x800))
		{
			usable->insert(index);
		}

		at += 20 + length + (4 - length % 4);
	}

	return true;
}

// The first textured polygon of the result, or null
static model::PiecePolygon *FirstTextured(model::SliceResult *result)
{
	for (model::ShapePiece &piece : result->pieces)
	{
		for (model::PiecePolygon &polygon : piece.mesh.polygons)
		{
			if (polygon.picture >= 0)
			{
				return &polygon;
			}
		}
	}

	return nullptr;
}

static int CountNamed(std::vector<WalkedChunk> const &chunks, char const *name)
{
	int count = 0;

	for (WalkedChunk const &chunk : chunks)
	{
		count += chunk.name == name ? 1 : 0;
	}

	return count;
}

static LevelShape const *ShapeNumbered(std::vector<LevelShape> const &shapes, int32_t number)
{
	for (LevelShape const &shape : shapes)
	{
		if (shape.number == number)
		{
			return &shape;
		}
	}

	return nullptr;
}

// The shape's mesh for the slicer, from its own chunks' bytes, read by the editor's checked readers
static bool MeshOf(std::vector<char> const &image, LevelShape const &shape, model::PieceMesh *mesh, std::string *why)
{
	WalkedChunk const *const head = Named(shape.inside, "SHPHEAD1");
	WalkedChunk const *const points = Named(shape.inside, "SHPRAWVT");
	WalkedChunk const *const polygons = Named(shape.inside, "SHPPOLYS");
	WalkedChunk const *const polyNormals = Named(shape.inside, "SHPPNORM");
	WalkedChunk const *const pointNormals = Named(shape.inside, "SHPVNORM");
	WalkedChunk const *const lists = Named(shape.inside, "SHPUVCRD");

	if (!head || !points || !polygons)
	{
		*why = "no header, points or polygons";
		return false;
	}

	std::vector<char> const h = PayloadOf(image, *head), p = PayloadOf(image, *points), q = PayloadOf(image, *polygons);
	std::vector<char> const pn = polyNormals ? PayloadOf(image, *polyNormals) : std::vector<char>();
	std::vector<char> const vn = pointNormals ? PayloadOf(image, *pointNormals) : std::vector<char>();
	std::vector<char> const uv = lists ? PayloadOf(image, *lists) : std::vector<char>();
	model::ShapeBytes bytes = {};

	bytes.header = (uint8_t const *)h.data(); bytes.headerSize = h.size();
	bytes.points = (uint8_t const *)p.data(); bytes.pointsSize = p.size();
	bytes.polygons = (uint8_t const *)q.data(); bytes.polygonsSize = q.size();
	bytes.polyNormals = pn.empty() ? nullptr : (uint8_t const *)pn.data(); bytes.polyNormalsSize = pn.size();
	bytes.ptNormals = vn.empty() ? nullptr : (uint8_t const *)vn.data(); bytes.ptNormalsSize = vn.size();

	model::ShapeModel model;
	std::vector<model::UvList> uvLists;

	if (model::ReadShapeModel(bytes, &model) != model::ShapeModelResult::Ok)
	{
		*why = "the shape's numbers don't read";
		return false;
	}

	if (!uv.empty() && model::ReadUvLists((uint8_t const *)uv.data(), uv.size(), &uvLists) != model::UvModelResult::Ok)
	{
		*why = "the shape's texture lists don't read";
		return false;
	}

	return model::PieceMeshFromShape(model, uvLists, mesh, why);
}

// In the game's own chunk library: how many shapes have a SHPFRAGS whose SUBSHAPE pieces are exactly these, by their counts and FRAGLOCN places
static int LibraryShapesHolding(File_Chunk *level, model::SliceResult const &result)
{
	List<Shape_Chunk *> shapes;
	int holding = 0;

	level->list_shapes(&shapes);

	for (LIF<Shape_Chunk *> each(&shapes); !each.done(); each.next())
	{
		Chunk *const frags = each()->lookup_single_child("SHPFRAGS");
		Chunk_With_Children *const holder = frags && !frags->r_u_miscellaneous() ? dynamic_cast<Chunk_With_Children *>(frags) : nullptr;

		if (!holder)
		{
			continue;
		}

		List<Chunk *> pieces;
		holder->lookup_child("SUBSHAPE", pieces);

		if (pieces.size() != (int)result.pieces.size())
		{
			continue;
		}

		bool same = true;
		size_t i = 0;

		for (LIF<Chunk *> piece(&pieces); same && !piece.done(); piece.next(), i++)
		{
			Shape_Sub_Shape_Chunk *const sub = dynamic_cast<Shape_Sub_Shape_Chunk *>(piece());
			Shape_Fragment_Location_Chunk *const place = sub ? dynamic_cast<Shape_Fragment_Location_Chunk *>(sub->lookup_single_child("FRAGLOCN")) : nullptr;
			Shape_Fragments_Data_Chunk *const data = sub ? dynamic_cast<Shape_Fragments_Data_Chunk *>(sub->lookup_single_child("FRAGDATA")) : nullptr;
			model::ShapePiece const &want = result.pieces[i];

			same = sub && place && data && sub->shape_data.num_verts == (int)want.mesh.points.size() && sub->shape_data.num_polys == (int)want.mesh.polygons.size() &&
				place->frag_loc.x == want.place.x && place->frag_loc.y == want.place.y && place->frag_loc.z == want.place.z && data->num_fragments == want.count;
		}

		holding += same ? 1 : 0;
	}

	return holding;
}

static std::string CopyPathIn(std::string const &folder, char const *name)
{
	return folder + (folder.empty() || folder.back() == '\\' || folder.back() == '/' ? "" : "\\") + name;
}

// The slicer's pieces for a shape: the first seed of 1..8 that gives pieces
static model::SliceResult SlicedShape(std::vector<char> const &image, LevelShape const &shape, std::string *why)
{
	model::PieceMesh mesh;
	model::SliceResult result;

	if (!MeshOf(image, shape, &mesh, why))
	{
		result.refused = *why;
		return result;
	}

	for (uint32_t seed = 1; seed <= 8; seed++)
	{
		model::SliceSettings settings;
		settings.pieces = 6;
		settings.seed = seed;
		result = model::SliceShape(mesh, settings);

		if (result.refused.empty())
		{
			break;
		}
	}

	*why = result.refused;
	return result;
}

// The test's own count of a shape's pieces, piece by piece: what a break throws, how many differ byte for byte, how many places, and how many times
// over the list is its first set (1: it isn't a set repeated)
struct OwnCount
{
	long long thrown = 0;
	int different = 0;
	int places = 0;
	int repeats = 1;
};

static OwnCount CountedHere(std::vector<char> const &image, LevelShape const &shape)
{
	OwnCount counted;
	std::vector<std::vector<char>> pieces;
	std::vector<std::string> placeOf;

	for (WalkedChunk const &child : shape.fragsInside)
	{
		if (child.name != "SUBSHAPE")
		{
			continue;
		}

		pieces.push_back(BytesOf(image, child));

		std::vector<WalkedChunk> inside;
		WalkedChildren(image, child.at + 12, child.at + child.size, &inside);
		WalkedChunk const *const place = Named(inside, "FRAGLOCN");
		WalkedChunk const *const data = Named(inside, "FRAGDATA");
		int32_t xyz[3] = { 0, 0, 0 };
		int32_t thrown = 1;

		if (place)
		{
			memcpy(xyz, image.data() + place->at + 12, 12);
		}

		if (data)
		{
			memcpy(&thrown, image.data() + data->at + 12, 4);
		}

		placeOf.push_back(place ? std::to_string(xyz[0]) + "," + std::to_string(xyz[1]) + "," + std::to_string(xyz[2]) : "none");
		counted.thrown += thrown;
	}

	for (size_t i = 0; i < pieces.size(); i++)
	{
		bool firstOfItsBytes = true, firstOfItsPlace = true;

		for (size_t j = 0; j < i; j++)
		{
			firstOfItsBytes = firstOfItsBytes && pieces[j] != pieces[i];
			firstOfItsPlace = firstOfItsPlace && placeOf[j] != placeOf[i];
		}

		counted.different += firstOfItsBytes ? 1 : 0;
		counted.places += firstOfItsPlace ? 1 : 0;
	}

	for (size_t setSize = 1; setSize < pieces.size(); setSize++)
	{
		bool repeats = pieces.size() % setSize == 0;

		for (size_t i = setSize; repeats && i < pieces.size(); i++)
		{
			repeats = pieces[i] == pieces[i % setSize];
		}

		if (repeats)
		{
			counted.repeats = (int)(pieces.size() / setSize);
			break;
		}
	}

	return counted;
}

static void RepeatedSets(std::string const &levelPath)
{
	printf("10. pieces that repeat: %s\n", levelPath.c_str());

	OpenLevelFile level;
	std::vector<char> image;
	std::vector<WalkedChunk> top;
	std::vector<LevelShape> shapes;

	if (level.Open(levelPath.c_str()) != LevelOpenResult::Opened || !level.BuildLevel(image) || !ShapesOf(image, &top, &shapes))
	{
		Check(false, "the level opens and walks");
		return;
	}

	int agree = 0, disagree = 0;
	LevelShape const *mostRepeated = nullptr;
	int most = 1;

	for (LevelShape const &shape : shapes)
	{
		if (CountNamed(shape.fragsInside, "SUBSHAPE") == 0)
		{
			continue;
		}

		OwnCount const counted = CountedHere(image, shape);
		host::ShapePiecesNow now;
		std::string why;
		bool const read = host::ShapePieces_Now(&level, shape.number, &now, &why);

		if (read && now.thrownPerBreak == counted.thrown && now.differentPieces == counted.different && now.differentPlaces == counted.places &&
			now.setRepeats == counted.repeats)
		{
			agree++;
		}
		else
		{
			disagree++;
			printf("  shape %d: ShapePieces_Now %lld thrown, %d different, %d places, x%d; counted here %lld, %d, %d, x%d\n", (int)shape.number,
				now.thrownPerBreak, now.differentPieces, now.differentPlaces, now.setRepeats, counted.thrown, counted.different, counted.places, counted.repeats);
		}

		if (counted.repeats > most)
		{
			most = counted.repeats;
			mostRepeated = &shape;
		}
	}

	Check(agree > 0 && disagree == 0, "ShapePieces_Now's counts are the test's own for all " + std::to_string(agree) + " shapes with pieces of their own");

	if (!mostRepeated)
	{
		Check(false, "the level has a shape whose pieces are one set repeated");
		return;
	}

	host::ShapePiecesNow before;
	std::string why;
	bool const read = host::ShapePieces_Now(&level, mostRepeated->number, &before, &why);

	Check(read && before.setRepeats == most && before.ownPieces == before.differentPieces * most, "shape " + std::to_string(mostRepeated->number) + ": " +
		std::to_string(before.ownPieces) + " pieces, one set of " + std::to_string(before.differentPieces) + " " + std::to_string(before.setRepeats) +
		" times over, at " + std::to_string(before.differentPlaces) + " places, " + std::to_string(before.thrownPerBreak) + " thrown by one break");

	model::SliceResult const cut = SlicedShape(image, *mostRepeated, &why);

	if (!cut.refused.empty())
	{
		printf("  (the slicer doesn't cut it: %s)\n", cut.refused.c_str());
		return;
	}

	std::string words;
	bool const written = host::ShapePieces_Apply(&level, mostRepeated->number, cut, true, nullptr, &words);

	Check(written && words.find("times over") != std::string::npos, "replaced, and the words say what it was: " + words);

	host::ShapePiecesNow after;
	bool const readAfter = host::ShapePieces_Now(&level, mostRepeated->number, &after, &why);

	Check(readAfter && after.setRepeats == 1 && after.ownPieces == (int)cut.pieces.size() && after.differentPieces == after.ownPieces,
		"now " + std::to_string(after.ownPieces) + " pieces, each different, repeated no more");
}

// Every edge, by the places of its ends, met exactly once each way round: closed, every face wound alike
static bool ClosedByPlace(model::PieceMesh const &mesh)
{
	std::map<std::tuple<int32_t, int32_t, int32_t>, int32_t> first;
	std::vector<int32_t> same(mesh.points.size());

	for (size_t i = 0; i < mesh.points.size(); i++)
	{
		same[i] = first.emplace(std::make_tuple(mesh.points[i].x, mesh.points[i].y, mesh.points[i].z), (int32_t)i).first->second;
	}

	std::map<std::pair<int32_t, int32_t>, int> edges;

	for (model::PiecePolygon const &polygon : mesh.polygons)
	{
		for (int k = 0; k < polygon.cornerCount; k++)
		{
			edges[std::make_pair(same[polygon.corners[k].point], same[polygon.corners[(k + 1) % polygon.cornerCount].point])]++;
		}
	}

	for (auto const &edge : edges)
	{
		auto const back = edges.find(std::make_pair(edge.first.second, edge.first.first));

		if (edge.second != 1 || back == edges.end() || back->second != 1)
		{
			return false;
		}
	}

	return !edges.empty();
}

// 14. Area52's lockers (shape 637 of area52.rif: 4 closed boxes, 24 polygons): cut into 8 pieces with seed 1, caps as cut (joinCaps off), every
// piece closed edge for edge. One cut there met an earlier cut's cap through a sliver of whole-millimetre points no cap covered: the cell was
// left open, every later cut of it too, and 3 of the 8 pieces were open.
static void LockersStayClosed(std::string const &levelPath)
{
	printf("14. a closed shape gives closed pieces: Area52's lockers: %s\n", levelPath.c_str());
	OpenLevelFile open;

	if (open.Open(levelPath.c_str()) != LevelOpenResult::Opened || !open.Level())
	{
		Check(false, "Area52 opens: " + levelPath);
		return;
	}

	model::PieceMesh mesh;
	std::string why;
	bool const read = host::ShapePieces_MeshOf(&open, 637, &mesh, &why);
	Check(read && mesh.polygons.size() == 24 && ClosedByPlace(mesh), "shape 637 is read, closed: " + std::to_string(mesh.polygons.size()) +
		" polygons, 24 expected" + (read ? std::string() : ": " + why));

	model::SliceSettings settings;
	settings.pieces = 8;
	settings.seed = 1;
	settings.joinCaps = false;
	model::SliceResult const result = model::SliceShape(mesh, settings);
	int closed = 0;

	for (model::ShapePiece const &piece : result.pieces)
	{
		closed += ClosedByPlace(piece.mesh) ? 1 : 0;
	}

	Check(result.refused.empty() && result.pieces.size() == 8 && closed == 8, "8 pieces, " + std::to_string(closed) + " of them closed edge for edge" +
		(result.refused.empty() ? std::string() : ": " + result.refused));
}

// 13. Colony's medical box (shape 530 of genshd1.rif, 136 polygons, in 34 stock levels): cut into 8 pieces with seed 1, its caps as cut and
// joined, and the joined pieces put into the level by Apply (the game's loader takes them)
static void MedicalBoxCaps(std::string const &levelPath)
{
	printf("13. fewer cap polygons: Colony's medical box, as cut and joined: %s\n", levelPath.c_str());
	OpenLevelFile open;

	if (open.Open(levelPath.c_str()) != LevelOpenResult::Opened || !open.Level())
	{
		Check(false, "Colony opens: " + levelPath);
		return;
	}

	model::PieceMesh mesh;
	std::string why;
	bool const read = host::ShapePieces_MeshOf(&open, 530, &mesh, &why);
	Check(read && mesh.polygons.size() == 136, "shape 530 is read: " + std::to_string(mesh.polygons.size()) + " polygons, 136 expected" +
		(read ? std::string() : ": " + why));

	model::SliceSettings settings;
	settings.pieces = 8;
	settings.seed = 1;
	settings.joinCaps = false;
	model::SliceResult const asCut = model::SliceShape(mesh, settings);
	settings.joinCaps = true;
	model::SliceResult const joined = model::SliceShape(mesh, settings);
	size_t polygonsAsCut = 0, polygonsJoined = 0, mostAsCut = 0, mostJoined = 0;

	for (model::ShapePiece const &piece : asCut.pieces)
	{
		polygonsAsCut += piece.mesh.polygons.size();
		mostAsCut = piece.mesh.polygons.size() > mostAsCut ? piece.mesh.polygons.size() : mostAsCut;
	}

	for (model::ShapePiece const &piece : joined.pieces)
	{
		polygonsJoined += piece.mesh.polygons.size();
		mostJoined = piece.mesh.polygons.size() > mostJoined ? piece.mesh.polygons.size() : mostJoined;
	}

	printf("  as cut: %d caps, %zu polygons in all, %zu in the biggest piece; warning: %s\n", asCut.capPolygons, polygonsAsCut, mostAsCut,
		asCut.warning.empty() ? "none" : asCut.warning.c_str());
	printf("  joined: %d caps, %zu polygons in all, %zu in the biggest piece; warning: %s\n", joined.capPolygons, polygonsJoined, mostJoined,
		joined.warning.empty() ? "none" : joined.warning.c_str());
	Check(asCut.refused.empty() && joined.refused.empty() && asCut.pieces.size() == 8 && joined.pieces.size() == 8, "8 pieces both ways");
	Check(joined.capPolygonsAsCut == asCut.capPolygons, "the same cuts both ways: " + std::to_string(asCut.capPolygons) + " caps as cut");
	Check(joined.capPolygons < asCut.capPolygons && polygonsJoined < polygonsAsCut, "fewer caps joined: " + std::to_string(asCut.capPolygons) +
		" -> " + std::to_string(joined.capPolygons) + ", polygons " + std::to_string(polygonsAsCut) + " -> " + std::to_string(polygonsJoined));

	std::string words;
	bool const taken = host::ShapePieces_Apply(&open, 530, joined, true, nullptr, &words);
	Check(taken, "the joined pieces are put into the shape, the game's loader takes them: " + words);
}

// 15. REMOVE (ShapePieces_Remove, Shape > Remove the pieces...): the level's own shape with pieces of its own loses them, on a level of its own so nothing else of the test is touched. The game's
// reader gives a shape with a SHPFRAGS that holds no SUBSHAPE and no SHPFRGTP no fragment description (chunk_load.cpp), so what is left must be exactly that: no SUBSHAPE, no SHPFRGTP, the
// break sound as it was, and nothing else of the level different. Then: a second Remove is refused, the way back gives the level byte for byte, a shape with no SHPFRAGS is refused, and a shape
// that takes a fragment type (made here: the pieces replaced by a SHPFRGTP of the name "Rocks") loses only its link to the type.
static std::vector<char> WithFragmentType(std::vector<char> const &image, WalkedChunk const &shapeChunk, WalkedChunk const &frags, char const *name)
{
	size_t const nameBytes = (strlen(name) + 4) & ~(size_t)3;
	std::vector<char> typeChunk(12 + nameBytes + 8, 0);

	memcpy(typeChunk.data(), "SHPFRGTP", 8);
	memcpy(typeChunk.data() + 12, name, strlen(name));

	int32_t const typeSize = (int32_t)typeChunk.size();

	memcpy(typeChunk.data() + 8, &typeSize, 4);

	std::vector<WalkedChunk> kids;
	std::vector<char> body = typeChunk;

	if (!WalkedChildren(image, frags.at + 12, frags.at + frags.size, &kids))
	{
		return std::vector<char>();
	}

	for (WalkedChunk const &kid : kids)
	{
		if (kid.name != "SUBSHAPE" && kid.name != "SHPFRGTP")
		{
			std::vector<char> const bytes = BytesOf(image, kid);

			body.insert(body.end(), bytes.begin(), bytes.end());
		}
	}

	std::vector<char> newFrags(12, 0);

	memcpy(newFrags.data(), "SHPFRAGS", 8);
	newFrags.insert(newFrags.end(), body.begin(), body.end());

	int32_t const fragsSize = (int32_t)newFrags.size();

	memcpy(newFrags.data() + 8, &fragsSize, 4);

	std::vector<char> out(image.begin(), image.begin() + (std::ptrdiff_t)frags.at);

	out.insert(out.end(), newFrags.begin(), newFrags.end());
	out.insert(out.end(), image.begin() + (std::ptrdiff_t)(frags.at + frags.size), image.end());

	int32_t const delta = fragsSize - (int32_t)frags.size;
	int32_t shapeSize = 0, fileSize = 0;

	memcpy(&shapeSize, out.data() + shapeChunk.at + 8, 4);
	shapeSize += delta;
	memcpy(out.data() + shapeChunk.at + 8, &shapeSize, 4);
	memcpy(&fileSize, out.data() + 8, 4);
	fileSize += delta;
	memcpy(out.data() + 8, &fileSize, 4);
	return out;
}

static void RemovedPieces(std::string const &levelPath)
{
	printf("15. remove the pieces\n");

	OpenLevelFile open;

	if (open.Open(levelPath.c_str()) != LevelOpenResult::Opened)
	{
		Check(false, "the level opens: " + levelPath);
		return;
	}

	std::vector<char> before;
	std::vector<WalkedChunk> top;
	std::vector<LevelShape> shapes;

	Check(open.BuildLevel(before) && ShapesOf(before, &top, &shapes), "the level walks");

	LevelShape const *withPieces = nullptr, *withNone = nullptr;

	for (LevelShape const &shape : shapes)
	{
		if (!withPieces && shape.hasFrags && CountNamed(shape.fragsInside, "SUBSHAPE") > 0 && CountNamed(shape.fragsInside, "SHPFRGTP") == 0 && !Named(shape.inside, "SHPEXTFL"))
		{
			withPieces = &shape;
		}

		if (!withNone && !shape.hasFrags)
		{
			withNone = &shape;
		}
	}

	if (!withPieces)
	{
		Check(false, "the level has a shape of its own with pieces of its own");
		return;
	}

	int32_t const number = withPieces->number;
	int const had = CountNamed(withPieces->fragsInside, "SUBSHAPE");
	int const sounds = CountNamed(withPieces->fragsInside, "FRGSOUND");
	std::string words;
	host::ShapePiecesWayBack back;

	// a shape with no SHPFRAGS has nothing to remove, and the level is as it was
	if (withNone)
	{
		std::vector<char> now;

		{ bool const ok = !host::ShapePieces_Remove(&open, withNone->number, nullptr, &words) && words.find("nothing to remove") != std::string::npos && open.BuildLevel(now) && now == before; Check(ok, "a shape with no SHPFRAGS: refused, the level as it was: " + words); }
	}

	{
		std::vector<char> now;

		{ bool const ok = !host::ShapePieces_Remove(&open, 123456789, nullptr, &words) && open.BuildLevel(now) && now == before; Check(ok, "a shape number no shape has: refused, the level as it was: " + words); }
	}


	{ bool const removed = host::ShapePieces_Remove(&open, number, &back, &words); Check(removed, "Remove on shape " + std::to_string(number) + " (" + std::to_string(had) + " pieces): " + words); }
	Check(words.find(std::to_string(had) + " pieces taken out") != std::string::npos, "its words say how many were taken out");

	{
		std::vector<char> after;
		std::vector<WalkedChunk> topAfter;
		std::vector<LevelShape> shapesAfter;

		Check(open.BuildLevel(after) && ShapesOf(after, &topAfter, &shapesAfter) && topAfter.size() == top.size(), "the game's loader took it and the level walks, with as many top chunks");

		LevelShape const *const same = ShapeNumbered(shapesAfter, number);

		Check(same != nullptr && CountNamed(same->fragsInside, "SUBSHAPE") == 0 && CountNamed(same->fragsInside, "SHPFRGTP") == 0, "the shape holds no SUBSHAPE and no type now");
		Check(same != nullptr && CountNamed(same->fragsInside, "FRGSOUND") == sounds && (sounds > 0 ? same->hasFrags : !same->hasFrags),
			sounds > 0 ? "its break sound is kept inside its SHPFRAGS" : "with no sound left in it, its SHPFRAGS is left out");

		bool otherTopSame = true;

		for (size_t i = 0; i < top.size() && i < topAfter.size(); i++)
		{
			if (i != withPieces->topAt && BytesOf(before, top[i]) != BytesOf(after, topAfter[i]))
			{
				otherTopSame = false;
			}
		}

		Check(otherTopSame, "every other top chunk is as it was, byte for byte");

		bool otherKidsSame = same != nullptr && same->inside.size() >= withPieces->inside.size() - 1;

		for (size_t c = 0, d = 0; same && otherKidsSame && c < withPieces->inside.size(); c++)
		{
			if (withPieces->inside[c].name == "SHPFRAGS")
			{
				continue;
			}

			otherKidsSame = d < same->inside.size() && same->inside[d].name == withPieces->inside[c].name && BytesOf(before, withPieces->inside[c]) == BytesOf(after, same->inside[d]);
			d++;
		}

		Check(otherKidsSame || (same != nullptr && sounds > 0), "every other chunk of the shape is as it was, byte for byte (the SHPFRAGS aside)");

		host::ShapePiecesNow now;

		Check(host::ShapePieces_Now(&open, number, &now, &words) && now.ownPieces == 0 && !now.fragmentType && now.breakSound == (sounds > 0), "ShapePieces_Now: no pieces, no type, the sound as it was");

		std::vector<char> second;

		{ bool const ok = !host::ShapePieces_Remove(&open, number, nullptr, &words) && words.find("nothing to remove") != std::string::npos && open.BuildLevel(second) && second == after; Check(ok, "a second Remove: refused, nothing changed: " + words); }
	}

	{
		std::vector<char> now;

		Check(host::ShapePieces_PutBack(&open, back, &words) && open.BuildLevel(now) && now == before, "the way back: the level is byte for byte what it was before the Remove");
	}

	// a shape that takes a fragment type loses only its link to it
	{
		// the SHPFRAGS' own place in the walked bytes
		WalkedChunk const *const fragsHere = Named(withPieces->inside, "SHPFRAGS");

		Check(fragsHere != nullptr, "the shape's SHPFRAGS is found in the walk");

		if (fragsHere)
		{
			std::vector<char> const typed = WithFragmentType(before, top[withPieces->topAt], *fragsHere, "Rocks");

			Check(!typed.empty() && open.ReplaceLevel(typed) == LevelOpenResult::Opened, "the game's loader takes the shape with a fragment type 'Rocks' in place of its pieces");

			host::ShapePiecesNow now;

			Check(host::ShapePieces_Now(&open, number, &now, &words) && now.fragmentType && now.ownPieces == 0, "ShapePieces_Now: a fragment type, no own pieces");

			host::ShapePiecesWayBack backFromType;

			{ bool const ok = host::ShapePieces_Remove(&open, number, &backFromType, &words) && words.find("link to a fragment type") != std::string::npos && words.find("stays in the level") != std::string::npos; Check(ok, "Remove: " + words); }

			std::vector<char> after;
			std::vector<WalkedChunk> topAfter;
			std::vector<LevelShape> shapesAfter;

			Check(open.BuildLevel(after) && ShapesOf(after, &topAfter, &shapesAfter) && ShapeNumbered(shapesAfter, number) != nullptr && CountNamed(ShapeNumbered(shapesAfter, number)->fragsInside, "SHPFRGTP") == 0,
				"the shape has no type link now");

			std::vector<char> back2;

			Check(host::ShapePieces_PutBack(&open, backFromType, &words) && open.BuildLevel(back2) && back2 == typed, "the way back: the level with the type, byte for byte");
		}
	}
}

// 16. THE MARK (Apply and Remove with markPieces, avpx_pieces_mark.h): for an OUTSIDE shape, the same image that holds the pieces holds the record that says they were set here, keyed by the shape's own
// file and object names; the way back takes both away, byte for byte; a trial, an Apply without the flag and a shape that is not an outside one leave no mark. Returns whether the level had an
// outside shape it could cut.
static std::string MarkKeyOf(std::vector<char> const &image, LevelShape const &shape, std::vector<WalkedChunk> const &top)
{
	std::string key;

	if (!host::ShapeUpdate_PiecesKey(BytesOf(image, top[shape.topAt]), &key))
	{
		return "<none>";
	}

	return key;
}

static bool MarkedPieces(std::string const &levelPath)
{
	printf("16. the mark that the pieces were set in Shape Mode: %s\n", levelPath.c_str());

	OpenLevelFile open;

	if (open.Open(levelPath.c_str()) != LevelOpenResult::Opened)
	{
		Check(false, "the level opens: " + levelPath);
		return false;
	}

	std::vector<char> before;
	std::vector<WalkedChunk> top;
	std::vector<LevelShape> shapes;

	Check(open.BuildLevel(before) && ShapesOf(before, &top, &shapes), "the level walks");

	LevelShape const *outside = nullptr, *own = nullptr;
	model::SliceResult outsideCut, ownCut;
	std::string why;

	for (LevelShape const &shape : shapes)
	{
		bool const isOutside = Named(shape.inside, "SHPEXTFL") != nullptr;
		bool const pieces = shape.hasFrags && CountNamed(shape.fragsInside, "SUBSHAPE") > 0 && CountNamed(shape.fragsInside, "SHPFRGTP") == 0;

		if (!pieces || (isOutside && outside) || (!isOutside && own))
		{
			continue;
		}

		model::SliceResult const cut = SlicedShape(before, shape, &why);

		if (!cut.refused.empty() || MarkKeyOf(before, shape, top) == "<none>") { if (isOutside) { continue; } }

		if (!cut.refused.empty())
		{
			continue;
		}

		(isOutside ? outside : own) = &shape;
		(isOutside ? outsideCut : ownCut) = cut;
	}

	auto const marks = [](std::vector<char> const &image)
	{
		std::set<std::string> keys;
		std::string said;

		host::PiecesMark_Keys(image, &keys, &said);
		return keys;
	};

	if (!outside)
	{
		printf("  (the level has no outside shape with pieces of its own that the slicer cuts)\n");
		return false;
	}

	std::string const key = MarkKeyOf(before, *outside, top);
	host::ShapePiecesWayBack back;
	std::string words;

	Check(key != "<none>" && key.find('|') != std::string::npos, "the outside shape " + std::to_string(outside->number) + "'s own key is \"" + key + "\"");
	Check(marks(before).empty(), "the level has no mark before");

	// Apply without the flag, a trial: no mark
	{
		bool const applied = host::ShapePieces_Apply(&open, outside->number, outsideCut, true, &back, &words);
		std::vector<char> now;

		Check(applied && open.BuildLevel(now) && marks(now).empty(), "an Apply without markPieces leaves no mark");
		Check(host::ShapePieces_PutBack(&open, back, &words) && open.BuildLevel(now) && now == before, "put back, byte for byte");

		host::ShapePiecesWayBack trial;

		Check(host::ShapePieces_Try(&open, outside->number, outsideCut, &trial, &words) && open.BuildLevel(now) && marks(now).empty(), "a trial leaves no mark");
		Check(host::ShapePieces_PutBack(&open, trial, &words) && open.BuildLevel(now) && now == before, "the trial taken out, byte for byte");
	}

	// Apply with the flag: the pieces and the mark are one step; the way back takes both
	{
		std::vector<char> now;
		bool const applied = host::ShapePieces_Apply(&open, outside->number, outsideCut, true, &back, &words, true);

		Check(applied, "Apply with markPieces on the outside shape: " + words);
		Check(open.BuildLevel(now) && marks(now) == std::set<std::string>({ key }), "the level now holds the mark with the shape's key and no other");
		Check(words.find("remembers") != std::string::npos, "and its words say the level remembers the pieces: " + words);

		// the mark is in the level's block, after every other top chunk
		std::vector<WalkedChunk> topNow;
		std::vector<LevelShape> shapesNow;

		Check(ShapesOf(now, &topNow, &shapesNow) && !topNow.empty() && topNow.back().name == "AVPXDATA", "AVPXDATA is the last top chunk");
		Check(host::ShapePieces_PutBack(&open, back, &words) && open.BuildLevel(now) && now == before && marks(now).empty(), "the way back gives the level byte for byte, and the mark goes with the pieces");
	}

	// Remove with the flag, the same way
	{
		std::vector<char> now;
		host::ShapePiecesWayBack removeBack;
		bool const removed = host::ShapePieces_Remove(&open, outside->number, &removeBack, &words, true);

		Check(removed, "Remove with markPieces: " + words);
		Check(open.BuildLevel(now) && marks(now) == std::set<std::string>({ key }), "the removal is marked too");
		Check(host::ShapePieces_PutBack(&open, removeBack, &words) && open.BuildLevel(now) && now == before, "put back, byte for byte, the mark with it");
	}

	// a shape that is not an outside one gets no mark
	if (own)
	{
		std::vector<char> now;
		host::ShapePiecesWayBack ownBack;
		bool const applied = host::ShapePieces_Apply(&open, own->number, ownCut, true, &ownBack, &words, true);

		Check(applied && open.BuildLevel(now) && marks(now).empty(), "a shape that is not an outside one is applied with no mark: nothing refreshes it");
		Check(host::ShapePieces_PutBack(&open, ownBack, &words) && open.BuildLevel(now) && now == before, "put back, byte for byte");
	}
	else
	{
		printf("  (the level has no shape of its own with pieces that the slicer cuts)\n");
	}

	// a block that can't be changed: the whole Apply is refused and the level is as it was (an AVPXDATA with insides that can't be walked)
	{
		std::vector<char> damaged = before;
		std::vector<char> const junk = { 'A', 'V', 'P', 'X', 'D', 'A', 'T', 'A', 16, 0, 0, 0, 1, 0, 0, 0 };

		damaged.insert(damaged.end(), junk.begin(), junk.end());

		int32_t size = (int32_t)damaged.size();

		memcpy(damaged.data() + 8, &size, 4);

		if (open.ReplaceLevel(damaged) == LevelOpenResult::Opened)
		{
			std::vector<char> now, still;
			bool const applied = host::ShapePieces_Apply(&open, outside->number, outsideCut, true, &back, &words, true);

			Check(!applied && open.BuildLevel(still) && still == (open.BuildLevel(now), now) && words.find("remember") != std::string::npos, "an AVPXDATA that can't be walked: Apply is refused with the reason and nothing changes: " + words);
		}
		else
		{
			printf("  (the game's loader refuses a level with a damaged AVPXDATA: the case is the loader's)\n");
		}
	}

	return true;
}

int main(int argc, char **argv)
{
	if (argc < 3)
	{
		printf("usage: host_shape_pieces_write_test <a level .rif> <a folder for its copies>: no level was named\n");
		return 0;
	}

	std::string const levelPath = argv[1];
	std::string const folder = argv[2];
	CreateDirectoryA(folder.c_str(), nullptr);

	OpenLevelFile open;

	if (open.Open(levelPath.c_str()) != LevelOpenResult::Opened || !open.Level())
	{
		Check(false, "the level opens: " + levelPath);
		return 1;
	}

	std::vector<char> before;
	std::vector<WalkedChunk> top;
	std::vector<LevelShape> shapes;

	bool const walked = open.BuildLevel(before) && ShapesOf(before, &top, &shapes);
	Check(walked, "the level walks: " + std::to_string(shapes.size()) + " shapes");

	// the level's own shape with its own pieces that the slicer cuts, a shape with no SHPFRAGS, and an outside shape with own pieces
	LevelShape const *withPieces = nullptr;
	LevelShape const *withNone = nullptr;
	LevelShape const *outside = nullptr;
	model::SliceResult result, resultForNone;
	std::string why;

	for (LevelShape const &shape : shapes)
	{
		bool const isOutside = Named(shape.inside, "SHPEXTFL") != nullptr;
		bool const ownPieces = shape.hasFrags && CountNamed(shape.fragsInside, "SUBSHAPE") > 0 && CountNamed(shape.fragsInside, "SHPFRGTP") == 0;

		if (!withPieces && ownPieces && !isOutside)
		{
			model::SliceResult const cut = SlicedShape(before, shape, &why);

			if (cut.refused.empty())
			{
				withPieces = &shape;
				result = cut;
			}
		}

		if (!withNone && !shape.hasFrags)
		{
			model::SliceResult const cut = SlicedShape(before, shape, &why);

			if (cut.refused.empty())
			{
				withNone = &shape;
				resultForNone = cut;
			}
		}

		if (!outside && ownPieces && isOutside)
		{
			outside = &shape;
		}
	}

	if (!withPieces)
	{
		Check(false, "the level has a shape of its own, with pieces of its own, that the slicer cuts");
		return 1;
	}

	int32_t const number = withPieces->number;
	int const oldPieces = CountNamed(withPieces->fragsInside, "SUBSHAPE");
	bool const hadSound = CountNamed(withPieces->fragsInside, "FRGSOUND") > 0;
	std::vector<char> expectedPieces;

	bool const expectedMade = model::PiecesAsChunks(result, &expectedPieces, &why);
	Check(expectedMade, "shape " + std::to_string(number) + " cut into " + std::to_string(result.pieces.size()) +
		" pieces (it had " + std::to_string(oldPieces) + (hadSound ? ", and a break sound)" : ")"));

	printf("1. what the shape holds now\n");
	{
		host::ShapePiecesNow now;
		bool const read = host::ShapePieces_Now(&open, number, &now, &why);

		Check(read && now.ownPieces == oldPieces && now.breakSound == hadSound && !now.fragmentType && !now.outsideShape,
			"ShapePieces_Now: " + std::to_string(now.ownPieces) + " pieces, sound " + (now.breakSound ? "yes" : "no") + ", not an outside shape");
	}

	printf("1b. the shape for the slicer, from the level\n");
	{
		model::PieceMesh given, ownRead;
		std::string whyGiven, whyOwn;
		bool const gave = host::ShapePieces_MeshOf(&open, number, &given, &whyGiven);
		bool const readHere = MeshOf(before, *withPieces, &ownRead, &whyOwn);
		bool same = gave && readHere && given.points.size() == ownRead.points.size() && given.polygons.size() == ownRead.polygons.size();

		for (size_t i = 0; same && i < given.points.size(); i++)
		{
			same = given.points[i].x == ownRead.points[i].x && given.points[i].y == ownRead.points[i].y && given.points[i].z == ownRead.points[i].z;
		}

		for (size_t i = 0; same && i < given.polygons.size(); i++)
		{
			model::PiecePolygon const &a = given.polygons[i], &b = ownRead.polygons[i];
			same = a.cornerCount == b.cornerCount && a.engineType == b.engineType && a.flags == b.flags && a.picture == b.picture && a.colour == b.colour;

			for (int c = 0; same && c < a.cornerCount; c++)
			{
				same = a.corners[c].point == b.corners[c].point && a.corners[c].u == b.corners[c].u && a.corners[c].v == b.corners[c].v;
			}
		}

		WalkedChunk const *const rawPoints = Named(withPieces->inside, "SHPRAWVT");
		Check(same && rawPoints && given.points.size() == (rawPoints->size - 12) / 12, "ShapePieces_MeshOf gives the shape's " + std::to_string(given.points.size()) +
			" points and " + std::to_string(given.polygons.size()) + " polygons, as the test reads them from its own chunks (" + whyGiven + whyOwn + ")");

		model::PieceMesh none;
		bool const noShape = host::ShapePieces_MeshOf(&open, -12345, &none, &whyGiven);
		Check(!noShape && none.points.empty() && !whyGiven.empty(), "refused for no such shape: " + whyGiven);
	}

	printf("2. without the mapper's yes\n");
	{
		unsigned const generation = (unsigned)open.Identity().swap;
		std::string words;
		bool const applied = host::ShapePieces_Apply(&open, number, result, false, nullptr, &words);
		std::vector<char> now;

		Check(!applied && !words.empty(), "refused: " + words);
		Check(open.BuildLevel(now) && now == before && (unsigned)open.Identity().swap == generation, "the level's bytes are as they were");
	}

	printf("3. with it\n");
	host::ShapePiecesWayBack wayBack;
	std::vector<char> after;
	{
		unsigned const generation = (unsigned)open.Identity().swap;
		std::string words;
		bool const applied = host::ShapePieces_Apply(&open, number, result, true, &wayBack, &words);

		Check(applied, "written: " + words);
		Check((unsigned)open.Identity().swap == generation + 1 && wayBack.before == before && wayBack.asLeft.Still(&open), "the game's loader took the level; the way back holds the level before, and the level as the write left it");

		std::vector<WalkedChunk> topAfter;
		std::vector<LevelShape> shapesAfter;

		Check(open.BuildLevel(after) && ShapesOf(after, &topAfter, &shapesAfter) && topAfter.size() == top.size(), "the level walks, with as many top chunks");

		LevelShape const *const cut = ShapeNumbered(shapesAfter, number);
		bool othersSame = topAfter.size() == top.size();

		for (size_t i = 0; othersSame && i < top.size(); i++)
		{
			othersSame = i == withPieces->topAt || BytesOf(after, topAfter[i]) == BytesOf(before, top[i]);
		}

		Check(othersSame, "every other top chunk is as it was, byte for byte");

		if (cut)
		{
			bool childrenSame = cut->inside.size() == withPieces->inside.size();

			for (size_t i = 0; childrenSame && i < cut->inside.size(); i++)
			{
				childrenSame = cut->inside[i].name == "SHPFRAGS" ? withPieces->inside[i].name == "SHPFRAGS" : BytesOf(after, cut->inside[i]) == BytesOf(before, withPieces->inside[i]);
			}

			Check(childrenSame, "every other child of the shape is as it was, the SHPFRAGS in its place");

			// the new SHPFRAGS: the pieces' bytes, then what it held but pieces and type
			std::vector<char> want = expectedPieces;

			for (WalkedChunk const &child : withPieces->fragsInside)
			{
				if (child.name != "SUBSHAPE" && child.name != "SHPFRGTP")
				{
					std::vector<char> const kept = BytesOf(before, child);
					want.insert(want.end(), kept.begin(), kept.end());
				}
			}

			WalkedChunk const *const frags = Named(cut->inside, "SHPFRAGS");

			Check(frags && PayloadOf(after, *frags) == want && CountNamed(cut->fragsInside, "SUBSHAPE") == (int)result.pieces.size() &&
				CountNamed(cut->fragsInside, "SHPFRGTP") == 0 && (CountNamed(cut->fragsInside, "FRGSOUND") > 0) == hadSound,
				"the SHPFRAGS holds the " + std::to_string(result.pieces.size()) + " new pieces byte for byte" + (hadSound ? ", then the break sound" : ""));
		}
		else
		{
			Check(false, "the shape is still in the level");
		}
	}

	printf("4. the game's own chunk library holds them\n");
	Check(LibraryShapesHolding(open.Level(), result) == 1, "one shape in the library has these pieces, their counts and places");

	printf("5. saved as a copy and opened again\n");
	{
		std::string const copyPath = CopyPathIn(folder, "pieces-copy.rif");
		DeleteFileA(copyPath.c_str());
		Check(open.SaveAs(copyPath.c_str()) == LevelSaveResult::Saved, "the level is saved as a COPY: " + copyPath);

		OpenLevelFile again;
		std::vector<char> reopened;
		std::vector<WalkedChunk> topAgain;
		std::vector<LevelShape> shapesAgain;

		Check(again.Open(copyPath.c_str()) == LevelOpenResult::Opened && again.Level(), "the game's loader takes the copy");
		Check(again.Level() && LibraryShapesHolding(again.Level(), result) == 1, "the copy's shape has the pieces");
		Check(again.BuildLevel(reopened) && ShapesOf(reopened, &topAgain, &shapesAgain) && ShapeNumbered(shapesAgain, number) &&
			CountNamed(ShapeNumbered(shapesAgain, number)->fragsInside, "SUBSHAPE") == (int)result.pieces.size(), "the copy's bytes hold them");

		// the copy was saved from the open level, which now stands for the copy: the way back is asked of the open level as it is (no edit since)
	}

	printf("6. the way back\n");
	{
		std::string words;
		std::vector<char> now;

		bool const putBack = host::ShapePieces_PutBack(&open, wayBack, &words);
		Check(putBack, "put back: " + words);
		Check(open.BuildLevel(now) && now == before, "the level is byte for byte as it was before the pieces");
		bool const secondPutBack = host::ShapePieces_PutBack(&open, wayBack, &words);
		Check(!secondPutBack && !words.empty(), "a second put back is refused: " + words);

		// a way back after another edit is refused, and nothing changes
		host::ShapePiecesWayBack second;
		bool const again = host::ShapePieces_Apply(&open, number, result, true, &second, &words);
		std::vector<char> edited;

		Check(again, "written again: " + words);

		if (withNone)
		{
			std::string more;
			bool const other = host::ShapePieces_Apply(&open, withNone->number, resultForNone, false, nullptr, &more);
			Check(other, "another edit: " + more);
		}
		else
		{
			bool const other = host::ShapePieces_Apply(&open, number, result, true, nullptr, &words);
			Check(other, "another edit: " + words);
		}

		Check(open.BuildLevel(edited), "the level after the other edit");
		bool const refused = !host::ShapePieces_PutBack(&open, second, &words);
		std::vector<char> still;

		Check(refused && open.BuildLevel(still) && still == edited, "the way back after another edit is refused, nothing changed: " + words);
	}

	printf("7. a shape with no SHPFRAGS\n");
	if (withNone)
	{
		std::vector<char> image;
		std::vector<WalkedChunk> topNow;
		std::vector<LevelShape> shapesNow;
		host::ShapePiecesNow now;

		// section 6 gave it pieces already: the level is put back to the start first, through a fresh open
		OpenLevelFile fresh;
		std::string words;

		Check(fresh.Open(levelPath.c_str()) == LevelOpenResult::Opened, "the level opened again");
		bool const added = host::ShapePieces_Apply(&fresh, withNone->number, resultForNone, false, nullptr, &words);
		Check(added, "shape " + std::to_string(withNone->number) + " had no SHPFRAGS: written with no question: " + words);
		Check(fresh.BuildLevel(image) && ShapesOf(image, &topNow, &shapesNow) && ShapeNumbered(shapesNow, withNone->number) &&
			ShapeNumbered(shapesNow, withNone->number)->inside.back().name == "SHPFRAGS" &&
			ShapeNumbered(shapesNow, withNone->number)->inside.size() == withNone->inside.size() + 1, "its SHPFRAGS is added at its end");
		bool const counted = host::ShapePieces_Now(&fresh, withNone->number, &now, &words);
		Check(counted && now.ownPieces == (int)resultForNone.pieces.size(), "ShapePieces_Now counts them: " + std::to_string(now.ownPieces));
	}
	else
	{
		printf("  (the level has no shape without SHPFRAGS that the slicer cuts)\n");
	}

	printf("8. refused, the level as it was\n");
	{
		OpenLevelFile fresh;
		std::vector<char> start, now;
		std::string words;

		Check(fresh.Open(levelPath.c_str()) == LevelOpenResult::Opened && fresh.BuildLevel(start), "the level opened again");
		bool const noShape = host::ShapePieces_Apply(&fresh, -12345, result, true, nullptr, &words);
		Check(!noShape && !words.empty(), "no such shape: " + words);

		model::SliceResult refused = result;
		refused.refused = "the slicer's reason";
		bool const slicerSaidNo = host::ShapePieces_Apply(&fresh, number, refused, true, nullptr, &words);
		Check(!slicerSaidNo && !words.empty(), "the slicer's refusal: " + words);
		bool const noLevel = host::ShapePieces_Apply(nullptr, number, result, true, nullptr, &words);
		Check(!noLevel && !words.empty(), "no level: " + words);
		Check(fresh.BuildLevel(now) && now == start, "the level's bytes are as they were");

		printf("9. an outside shape\n");

		if (outside)
		{
			host::ShapePiecesNow now9;
			bool const read9 = host::ShapePieces_Now(&fresh, outside->number, &now9, &words);
			Check(read9 && now9.outsideShape && now9.ownPieces > 0, "ShapePieces_Now says shape " +
				std::to_string(outside->number) + " is an outside shape with " + std::to_string(now9.ownPieces) + " pieces");

			model::SliceResult outsideCut = SlicedShape(start, *outside, &why);

			if (outsideCut.refused.empty())
			{
				bool const written9 = host::ShapePieces_Apply(&fresh, outside->number, outsideCut, true, nullptr, &words);
				Check(written9 && words.find("outside shape") != std::string::npos,
					"written, and the words say what the next open does: " + words);
			}
			else
			{
				printf("  (the slicer doesn't cut the outside shape: %s)\n", outsideCut.refused.c_str());
			}
		}
		else
		{
			printf("  (the level has no outside shape with its own pieces)\n");
		}
	}

	printf("11. a trial: in for a look, out again exactly\n");
	{
		OpenLevelFile fresh;
		std::vector<char> start, during, after;
		std::string words;
		host::ShapePiecesWayBack none, trial;

		Check(fresh.Open(levelPath.c_str()) == LevelOpenResult::Opened && fresh.BuildLevel(start) && !fresh.HasChanges(), "the level opened again, unchanged");

		bool const withoutWayBack = host::ShapePieces_Try(&fresh, number, result, nullptr, &words);
		Check(!withoutWayBack && !words.empty(), "refused with no way back: " + words);

		bool const tried = host::ShapePieces_Try(&fresh, number, result, &trial, &words);
		host::ShapePiecesNow now;
		bool const read = host::ShapePieces_Now(&fresh, number, &now, &words);

		Check(tried && trial.trial && fresh.HasChanges() && read && now.ownPieces == (int)result.pieces.size() && fresh.BuildLevel(during) && during != start,
			"tried: the shape's " + std::to_string(oldPieces) + " pieces replaced by " + std::to_string(now.ownPieces) + " for a look, with no yes asked");

		bool const back = host::ShapePieces_PutBack(&fresh, trial, &words);
		Check(back && fresh.BuildLevel(after) && after == start && !fresh.HasChanges(), "put back: the level byte for byte as opened, and not marked changed: " + words);
	}

	printf("12. picture numbers, against the parent's table\n");
	{
		std::set<int32_t> levelPictures;
		WalkedChunk const *const environment = Named(top, "REBENVDT");
		std::vector<WalkedChunk> environmentInside;
		WalkedChunk const *names = nullptr;

		if (environment && WalkedChildren(before, environment->at + 12, environment->at + environment->size, &environmentInside))
		{
			names = Named(environmentInside, "BMPNAMES");
		}

		bool const levelRead = names && UsablePictures(before, *names, &levelPictures);
		Check(levelRead && !levelPictures.empty(), "the level's list of pictures read by the test: " +
			std::to_string(levelPictures.size()) + " usable numbers");

		int32_t missing = 0;

		while (levelPictures.count(missing))
		{
			missing++;
		}

		OpenLevelFile fresh;
		std::vector<char> start, after;
		std::string words;
		bool const reopened = fresh.Open(levelPath.c_str()) == LevelOpenResult::Opened && fresh.BuildLevel(start);
		Check(reopened, "the level opened again");

		model::SliceResult wrong = result;
		model::PiecePolygon *const textured = FirstTextured(&wrong);

		if (textured)
		{
			textured->picture = missing;
			bool const written = host::ShapePieces_Apply(&fresh, number, wrong, true, nullptr, &words);
			Check(!written && words.find("as a line") != std::string::npos && fresh.BuildLevel(after) && after == start,
				"picture " + std::to_string(missing) + ", which the level's list doesn't hold: refused, the level as it was: " + words);
		}
		else
		{
			Check(false, "the cut shape has a textured polygon to change");
		}

		// an outside shape with its own list
		LevelShape const *own = nullptr;
		std::set<int32_t> ownPictures;

		for (LevelShape const &shape : shapes)
		{
			WalkedChunk const *const external = Named(shape.inside, "SHPEXTFL");
			std::vector<WalkedChunk> externalInside;

			if (!own && external && WalkedChildren(before, external->at + 12, external->at + external->size, &externalInside))
			{
				WalkedChunk const *const list = Named(externalInside, "BMPLSTST");

				if (list && UsablePictures(before, *list, &ownPictures) && !ownPictures.empty())
				{
					std::string ignored;
					model::SliceResult const cut = SlicedShape(before, shape, &ignored);

					if (cut.refused.empty())
					{
						own = &shape;
					}
				}
			}
		}

		if (own)
		{
			model::SliceResult ownCut = SlicedShape(before, *own, &why);
			bool const taken = host::ShapePieces_Apply(&fresh, own->number, ownCut, true, nullptr, &words);
			Check(taken, "outside shape " + std::to_string(own->number) + " (its own list: " + std::to_string(ownPictures.size()) + " usable numbers): its own pieces are taken: " + words);

			int32_t onlyLevel = -1;

			for (int32_t picture : levelPictures)
			{
				if (!ownPictures.count(picture))
				{
					onlyLevel = picture;
					break;
				}
			}

			model::PiecePolygon *const ownTextured = FirstTextured(&ownCut);

			if (onlyLevel >= 0 && ownTextured)
			{
				ownTextured->picture = onlyLevel;
				std::vector<char> beforeWrong;
				fresh.BuildLevel(beforeWrong);
				bool const wrongTaken = host::ShapePieces_Apply(&fresh, own->number, ownCut, true, nullptr, &words);
				Check(!wrongTaken && words.find("the shape's own list") != std::string::npos && fresh.BuildLevel(after) && after == beforeWrong,
					"picture " + std::to_string(onlyLevel) + ", which only the LEVEL's list holds, is refused for it: " + words);
			}
			else
			{
				printf("  (no number the level's list holds and the shape's own doesn't, or no textured polygon)\n");
			}
		}
		else
		{
			printf("  (the level has no outside shape with its own list of pictures that the slicer cuts)\n");
		}
	}

	if (argc >= 4)
	{
		RepeatedSets(argv[3]);
	}
	else
	{
		printf("10. (no level with a repeated set was named)\n");
	}

	if (argc >= 5)
	{
		MedicalBoxCaps(argv[4]);
	}
	else
	{
		printf("13. (Colony, genshd1.rif, was not named)\n");
	}

	if (argc >= 6)
	{
		LockersStayClosed(argv[5]);
	}
	else
	{
		printf("14. (Area52, area52.rif, was not named)\n");
	}

	RemovedPieces(levelPath);

	{
		bool marked = MarkedPieces(levelPath);

		if (!marked && argc >= 4)
		{
			marked = MarkedPieces(argv[3]);
		}

		Check(marked, "at least one of the levels named has an outside shape with pieces of its own that the mark is tried on");
	}

	printf("%d checks, %d failed\n", checksRun, checksFailed);

	if (checksRun == 0)
	{
		printf("nothing was checked\n");
		return 1;
	}

	return checksFailed == 0 ? 0 : 1;
}
