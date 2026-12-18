// The test for src/host/shape_pieces_write.cpp: the slicer's pieces put into a REAL level (the first program argument) as one shape's own
// pieces, read by the game's own loader, saved as a COPY (never the opened file) and opened again. Written 2026-12-18 for AVP_OpenInteng.
// AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// USE: host_shape_pieces_write_test.exe <a level .rif> <a folder it may write its copies into (made if it isn't there)>. With no arguments it says
// so and passes.
//
// The level's bytes are walked by a walker of the test's own; the pieces' expected bytes are model::PiecesAsChunks' (tested alone in
// shape_pieces_chunks_test). Checked:
//  1. ShapePieces_Now on the first shape that is the level's own (no SHPEXTFL) and has its own pieces: their number, its break sound, not an outside shape;
//  2. the shape cut by the slicer (its own points, polygons and texture lists) and Apply WITHOUT the mapper's yes: refused, the level's bytes as they were;
//  3. Apply with it: the level is the game loader's (ReplaceLevel), its Generation one more; the shape's SHPFRAGS holds exactly the new pieces, byte
//     for byte, then its break sound (when it had one), and no type; every other top chunk, and every other child of the shape, is as it was;
//  4. the game's own chunk library holds them: one shape whose SHPFRAGS has a SUBSHAPE for each piece, with the piece's counts and its FRAGLOCN place;
//  5. the level saved as a copy and opened again by the game's loader holds the same pieces;
//  6. the way back: PutBack gives back the level byte for byte; a second PutBack is refused; a way back after another edit is refused, nothing changed;
//  7. a shape with no SHPFRAGS gets one at its end with no question asked;
//  8. refused, the level's bytes as they were: no such shape number, the slicer's own refusal;
//  9. an outside shape (SHPEXTFL), when the level has one: ShapePieces_Now says so, and Apply's words say what the editor's next open does.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <string>
#include <vector>

#include <windows.h>

#include "chunk.hpp"
#include "chunk_object.hpp"
#include "chunk_shape.hpp"
#include "mishchnk.hpp"
#include "level_file.h"
#include "shape_model.h"
#include "shape_pieces_chunks.h"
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

	printf("2. without the mapper's yes\n");
	{
		unsigned const generation = open.Generation();
		std::string words;
		bool const applied = host::ShapePieces_Apply(&open, number, result, false, nullptr, &words);
		std::vector<char> now;

		Check(!applied && !words.empty(), "refused: " + words);
		Check(open.BuildLevel(now) && now == before && open.Generation() == generation, "the level's bytes are as they were");
	}

	printf("3. with it\n");
	host::ShapePiecesWayBack wayBack;
	std::vector<char> after;
	{
		unsigned const generation = open.Generation();
		std::string words;
		bool const applied = host::ShapePieces_Apply(&open, number, result, true, &wayBack, &words);

		Check(applied, "written: " + words);
		Check(open.Generation() == generation + 1 && wayBack.before == before && wayBack.level == &open, "the game's loader took the level; the way back holds the level before");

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

	printf("%d checks, %d failed\n", checksRun, checksFailed);

	if (checksRun == 0)
	{
		printf("nothing was checked\n");
		return 1;
	}

	return checksFailed == 0 ? 0 : 1;
}
