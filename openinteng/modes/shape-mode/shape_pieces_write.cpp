// shape_pieces_write.cpp: the pieces put into the open level (shape_pieces_write.h says what and why). Written 2026-12-18 for AVP_OpenInteng.
// AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".

#include "shape_pieces_write.h"

#include "level_file.h"            // OpenLevelFile: BuildLevel, ReplaceLevel, PutBackLevel
#include "level_image.h"           // the walk of a level's bytes, every size checked
#include "avpx_pieces_mark.h"       // the mark that an outside shape's pieces were set in Shape Mode
#include "shape_update.h"          // ShapeUpdate_PiecesKey: the outside shape's own identity
#include "shape_import.h"          // shape_chunks::ReadBitmaps: a picture list, read with the outside-shape update's own checks
#include "shape_pieces_chunks.h"   // the pieces' bytes
#include "shape_model.h"           // ReadShapeModel: the shape's numbers, checked
#include "shape_slicer.h"          // PieceMeshFromShape
#include "uv_model.h"              // ReadUvLists: its texture lists, checked

#include <map>
#include <set>
#include <string>
#include <tuple>
#include <utility>

namespace host
{
	namespace
	{
		using namespace image;

		size_t const kPiecesShapeNumberAt = 20;   // in SHPHEAD1's payload: flags (4), the user who locked it (16), then the number (shape_model.h)

		bool PiecesSay(std::string *words, std::string const &what)
		{
			if (words)
			{
				*words = what;
			}

			return false;
		}

		// Where the shape of that number is: its place among the top chunks, its children, and its SHPFRAGS among them (inside.size() for none)
		struct PiecesShapeFound
		{
			size_t topAt = 0;
			std::vector<Span> inside;
			size_t fragsAt = 0;
			std::vector<Span> fragsInside;
		};

		int32_t const kPiecesPictureNotForPc = 0x800;   // avpx bitmap_names.hpp ChunkBMPFlag_NotInPC: the game's loop sets no picture for such an entry

		// The picture numbers a piece of this shape may use, as the game's loader finds them (avpx chunk_load.cpp): a piece's polygon looks its
		// picture number up in its PARENT's table, which is the shape's own list when it is an outside shape whose SHPEXTFL holds a BMPLSTST
		// (setup_tex_conv_array), else the level's list, the first BMPNAMES of the first REBENVDT (load_rif_bitmaps). A number is usable when an
		// entry of the list has that index and isn't marked not for the PC; any other is not refused by the loader: the polygon is silently
		// drawn as a line (copy_to_mainshpl). *which says which list. False, with *why, when the list is there but can't be read.
		bool PiecesPicturesUsable(Bytes const &imageBytes, std::vector<Span> const &top, PiecesShapeFound const &found, std::set<int32_t> *usable,
			std::string *which, std::string *why)
		{
			usable->clear();
			Span list = { 0, 0 };
			bool listThere = false;
			size_t const outside = FirstNamed(imageBytes, found.inside, "SHPEXTFL");
			std::vector<Span> outsideInside;

			if (outside < found.inside.size() &&
				Children(imageBytes, found.inside[outside].at + kHeadingBytes, found.inside[outside].at + found.inside[outside].size, &outsideInside))
			{
				size_t const own = FirstNamed(imageBytes, outsideInside, "BMPLSTST");

				if (own < outsideInside.size())
				{
					list = outsideInside[own];
					listThere = true;
					*which = "the shape's own list of pictures";
				}
			}

			if (!listThere)
			{
				*which = "the level's list of pictures";
				size_t const environment = FirstNamed(imageBytes, top, "REBENVDT");
				std::vector<Span> environmentInside;

				if (environment < top.size() &&
					Children(imageBytes, top[environment].at + kHeadingBytes, top[environment].at + top[environment].size, &environmentInside))
				{
					size_t const names = FirstNamed(imageBytes, environmentInside, "BMPNAMES");

					if (names < environmentInside.size())
					{
						list = environmentInside[names];
						listThere = true;
					}
				}
			}

			if (!listThere)
			{
				return true;   // no list: no number is usable
			}

			int32_t head = 0;
			std::vector<shape_chunks::BitmapEntry> entries;

			if (!shape_chunks::ReadBitmaps(imageBytes, shape_chunks::Span{ list.at, list.size }, &head, &entries))
			{
				*why = *which + " can't be read";
				return false;
			}

			for (shape_chunks::BitmapEntry const &entry : entries)
			{
				if (!(entry.flags & kPiecesPictureNotForPc))
				{
					usable->insert(entry.index);
				}
			}

			return true;
		}

		// THE MARK (avpx_pieces_mark.h). For an outside shape, the image about to be written also holds the record that says its pieces were set here. True when none is needed (not an outside shape) or it is made;
		// false, with *why, when it can't be (nothing is written then).
		bool MarkOutsidePieces(Bytes const &imageBytes, std::vector<Span> const &top, PiecesShapeFound const &found, ShapePiecesNow const &now, Bytes *out, std::string *why)
		{
			if (!now.outsideShape)
			{
				return true;
			}

			std::vector<char> const chunk(imageBytes.begin() + (std::ptrdiff_t)top[found.topAt].at, imageBytes.begin() + (std::ptrdiff_t)(top[found.topAt].at + top[found.topAt].size));
			std::string key;

			if (!ShapeUpdate_PiecesKey(chunk, &key))
			{
				return true;   // no file name the update could take the shape from (none, too long, a control letter): nothing ever refreshes it, so nothing is marked
			}

			std::vector<char> marked;
			std::string markWhy;

			if (PiecesMark_Add(*out, key, &marked, &markWhy) != AvpxDataResult::Done)
			{
				*why = "the level can't be made to remember that this shape's pieces were set here (" + markWhy + "): nothing was changed";
				return false;
			}

			*out = marked;
			return true;
		}

		// The level again: every top chunk as it was but the shape, and in the shape every child as it was but its SHPFRAGS, made again from fragsChunk in
		// its place (or added at the end), or left out when haveFrags is false. False, with *why, when the shape or the level would be too big for one chunk
		// or one file.
		bool LevelWithFrags(Bytes const &imageBytes, std::vector<Span> const &top, PiecesShapeFound const &found, bool haveFrags, Bytes const &fragsChunk, Bytes *outBytes,
			std::string *why)
		{
			Bytes &out = *outBytes;

			out.clear();
			AddCopy(&out, imageBytes, Span{ 0, kHeadingBytes });

			for (size_t i = 0; i < top.size(); i++)
			{
				if (i != found.topAt)
				{
					AddCopy(&out, imageBytes, top[i]);
					continue;
				}

				size_t const start = out.size();

				AddCopy(&out, imageBytes, Span{ top[i].at, kHeadingBytes });

				for (size_t c = 0; c < found.inside.size(); c++)
				{
					if (c == found.fragsAt)
					{
						if (haveFrags)
						{
							out.insert(out.end(), fragsChunk.begin(), fragsChunk.end());
						}
					}
					else
					{
						AddCopy(&out, imageBytes, found.inside[c]);
					}
				}

				if (found.fragsAt == found.inside.size() && haveFrags)
				{
					out.insert(out.end(), fragsChunk.begin(), fragsChunk.end());
				}

				if (out.size() - start > kLargest)
				{
					*why = "the shape with these pieces is too big for one chunk";
					return false;
				}

				PutIntAt(&out, start + 8, (int32_t)(out.size() - start));
			}

			if (out.size() > kLargest)
			{
				*why = "the level with these pieces is too big for one file";
				return false;
			}

			PutIntAt(&out, 8, (int32_t)out.size());
			return true;
		}

		// The shape of that number in the walked bytes. False, with *why, for none, two, or a shape with two SHPFRAGS, or a SHPFRAGS that doesn't walk.
		bool PiecesFindShape(Bytes const &imageBytes, std::vector<Span> const &top, int32_t shapeNumber, PiecesShapeFound *found, std::string *why)
		{
			int holders = 0;

			for (size_t i = 0; i < top.size(); i++)
			{
				std::vector<Span> inside;

				if (!NameIs(imageBytes, top[i].at, "REBSHAPE") || !Children(imageBytes, top[i].at + kHeadingBytes, top[i].at + top[i].size, &inside))
				{
					continue;
				}

				size_t const head = FirstNamed(imageBytes, inside, "SHPHEAD1");

				if (head == inside.size() || inside[head].size < kHeadingBytes + kPiecesShapeNumberAt + 4 ||
					IntAt(imageBytes, inside[head].at + kHeadingBytes + kPiecesShapeNumberAt) != shapeNumber)
				{
					continue;
				}

				holders++;
				found->topAt = i;
				found->inside.swap(inside);
			}

			if (holders != 1)
			{
				return PiecesSay(why, holders == 0 ? "the level has no shape of number " + std::to_string(shapeNumber) :
					"two shapes of the level hold number " + std::to_string(shapeNumber));
			}

			int frags = 0;

			found->fragsAt = found->inside.size();

			for (size_t i = 0; i < found->inside.size(); i++)
			{
				if (NameIs(imageBytes, found->inside[i].at, "SHPFRAGS"))
				{
					frags++;
					found->fragsAt = i;
				}
			}

			if (frags > 1)
			{
				return PiecesSay(why, "the shape holds two lists of pieces (SHPFRAGS)");
			}

			found->fragsInside.clear();

			if (frags == 1)
			{
				Span const &list = found->inside[found->fragsAt];

				if (!Children(imageBytes, list.at + kHeadingBytes, list.at + list.size, &found->fragsInside))
				{
					return PiecesSay(why, "the shape's list of pieces (SHPFRAGS) can't be walked");
				}
			}

			return true;
		}

		void PiecesNowOf(Bytes const &imageBytes, PiecesShapeFound const &found, ShapePiecesNow *now)
		{
			*now = ShapePiecesNow();
			now->outsideShape = FirstNamed(imageBytes, found.inside, "SHPEXTFL") != found.inside.size();

			// each piece as a number: the same number for pieces that are the same, byte for byte (the level's bytes are copied once at most)
			std::map<std::string, int> numberOf;
			std::vector<int> pieceNumbers;
			std::set<std::tuple<int32_t, int32_t, int32_t>> places;
			bool someHaveNoPlace = false;

			for (Span const &child : found.fragsInside)
			{
				if (NameIs(imageBytes, child.at, "SUBSHAPE"))
				{
					now->ownPieces++;

					std::string const whole(imageBytes.data() + child.at, child.size);
					auto const known = numberOf.insert(std::make_pair(whole, (int)numberOf.size())).first;

					pieceNumbers.push_back(known->second);

					// its FRAGLOCN's place and its FRAGDATA's count, as the loader takes them (the first of each name); the loader has held each to its size
					std::vector<Span> pieceInside;
					size_t place = 0, count = 0;

					if (Children(imageBytes, child.at + kHeadingBytes, child.at + child.size, &pieceInside))
					{
						place = FirstNamed(imageBytes, pieceInside, "FRAGLOCN");
						count = FirstNamed(imageBytes, pieceInside, "FRAGDATA");
					}

					if (place < pieceInside.size() && pieceInside[place].size >= kHeadingBytes + 12)
					{
						size_t const at = pieceInside[place].at + kHeadingBytes;
						places.insert(std::make_tuple(IntAt(imageBytes, at), IntAt(imageBytes, at + 4), IntAt(imageBytes, at + 8)));
					}
					else
					{
						someHaveNoPlace = true;
					}

					now->thrownPerBreak += count < pieceInside.size() && pieceInside[count].size >= kHeadingBytes + 4 ?
						(long long)IntAt(imageBytes, pieceInside[count].at + kHeadingBytes) : 1;
				}
				else if (NameIs(imageBytes, child.at, "SHPFRGTP"))
				{
					now->fragmentType = true;
				}
				else if (NameIs(imageBytes, child.at, "FRGSOUND"))
				{
					now->breakSound = true;
				}
			}

			now->differentPieces = (int)numberOf.size();
			now->differentPlaces = (int)places.size() + (someHaveNoPlace ? 1 : 0);

			// the smallest set the list repeats in order, byte for byte: its size divides the count, and every piece after it is the one a set before
			size_t const count = pieceNumbers.size();

			for (size_t setSize = 1; setSize < count; setSize++)
			{
				if (count % setSize != 0)
				{
					continue;
				}

				bool repeats = true;

				for (size_t i = setSize; repeats && i < count; i++)
				{
					repeats = pieceNumbers[i] == pieceNumbers[i - setSize];
				}

				if (repeats)
				{
					now->setRepeats = (int)(count / setSize);
					break;
				}
			}
		}

		char const *PiecesLoaderWords(LevelOpenResult result)
		{
			switch (result)
			{
			case LevelOpenResult::LoaderRefused: return "the game's own loader refused the level with these pieces";
			case LevelOpenResult::NothingOpen: return "no level is open";
			case LevelOpenResult::CantRead: return "the level with these pieces couldn't be read";
			default: return "the level with these pieces couldn't be paired with its bytes";
			}
		}
	}

	bool ShapePieces_Now(OpenLevelFile *file, int32_t shapeNumber, ShapePiecesNow *now, std::string *why)
	{
		if (!file || !file->Level() || !now)
		{
			return PiecesSay(why, "no level is open");
		}

		Bytes imageBytes;
		std::vector<Span> top;
		PiecesShapeFound found;

		if (!Walk(file, &imageBytes, &top))
		{
			return PiecesSay(why, "the level couldn't be put together to be read");
		}

		if (!PiecesFindShape(imageBytes, top, shapeNumber, &found, why))
		{
			return false;
		}

		PiecesNowOf(imageBytes, found, now);
		return true;
	}

	bool ShapePieces_ShapeChunk(OpenLevelFile *file, int32_t shapeNumber, std::vector<char> *chunk, std::string *why)
	{
		if (!file || !file->Level() || !chunk)
		{
			return PiecesSay(why, "no level is open");
		}

		Bytes imageBytes;
		std::vector<Span> top;
		PiecesShapeFound found;

		if (!Walk(file, &imageBytes, &top))
		{
			return PiecesSay(why, "the level couldn't be put together to be read");
		}

		if (!PiecesFindShape(imageBytes, top, shapeNumber, &found, why))
		{
			return false;
		}

		chunk->assign(imageBytes.begin() + (std::ptrdiff_t)top[found.topAt].at, imageBytes.begin() + (std::ptrdiff_t)(top[found.topAt].at + top[found.topAt].size));
		return true;
	}

	bool ShapePieces_MeshOf(OpenLevelFile *file, int32_t shapeNumber, model::PieceMesh *mesh, std::string *why)
	{
		if (!file || !file->Level() || !mesh)
		{
			return PiecesSay(why, "no level is open");
		}

		Bytes imageBytes;
		std::vector<Span> top;
		PiecesShapeFound found;

		if (!Walk(file, &imageBytes, &top))
		{
			return PiecesSay(why, "the level couldn't be put together to be read");
		}

		if (!PiecesFindShape(imageBytes, top, shapeNumber, &found, why))
		{
			return false;
		}

		// each chunk's payload, the first of its name; an absent normals or texture chunk is empty
		char const *const names[6] = { "SHPHEAD1", "SHPRAWVT", "SHPPOLYS", "SHPPNORM", "SHPVNORM", "SHPUVCRD" };
		std::vector<uint8_t> payloads[6];

		for (int i = 0; i < 6; i++)
		{
			size_t const at = FirstNamed(imageBytes, found.inside, names[i]);

			if (at < found.inside.size())
			{
				Span const &chunk = found.inside[at];

				payloads[i].assign(imageBytes.begin() + (std::ptrdiff_t)(chunk.at + kHeadingBytes), imageBytes.begin() + (std::ptrdiff_t)(chunk.at + chunk.size));
			}
			else if (i < 3)
			{
				return PiecesSay(why, std::string("the shape has no ") + names[i]);
			}
		}

		model::ShapeBytes bytes = {};

		bytes.header = payloads[0].data();      bytes.headerSize = payloads[0].size();
		bytes.points = payloads[1].data();      bytes.pointsSize = payloads[1].size();
		bytes.polygons = payloads[2].data();    bytes.polygonsSize = payloads[2].size();
		bytes.polyNormals = payloads[3].empty() ? nullptr : payloads[3].data();   bytes.polyNormalsSize = payloads[3].size();
		bytes.ptNormals = payloads[4].empty() ? nullptr : payloads[4].data();     bytes.ptNormalsSize = payloads[4].size();

		model::ShapeModel shape;
		model::ShapeModelResult const read = model::ReadShapeModel(bytes, &shape);

		if (read != model::ShapeModelResult::Ok)
		{
			return PiecesSay(why, std::string("the shape's numbers: ") + model::ShapeModelWords(read));
		}

		std::vector<model::UvList> lists;

		if (!payloads[5].empty())
		{
			model::UvModelResult const listsRead = model::ReadUvLists(payloads[5].data(), payloads[5].size(), &lists);

			if (listsRead != model::UvModelResult::Ok)
			{
				return PiecesSay(why, std::string("the shape's texture lists: ") + model::UvModelWords(listsRead));
			}
		}

		model::PieceMesh made;

		if (!model::PieceMeshFromShape(shape, lists, &made, why))
		{
			return false;
		}

		mesh->points.swap(made.points);
		mesh->polygons.swap(made.polygons);
		return true;
	}

	bool ShapePieces_Apply(OpenLevelFile *file, int32_t shapeNumber, model::SliceResult const &result, bool replaceExisting, ShapePiecesWayBack *wayBack,
		std::string *words, bool markPieces)
	{
		if (!file || !file->Level())
		{
			return PiecesSay(words, "no level is open");
		}

		// the pieces' bytes first: a piece past the game's limits is refused before the level is touched
		std::vector<char> pieces;
		std::string why;

		if (!model::PiecesAsChunks(result, &pieces, &why))
		{
			return PiecesSay(words, why);
		}

		Bytes imageBytes;
		std::vector<Span> top;
		PiecesShapeFound found;

		if (!Walk(file, &imageBytes, &top))
		{
			return PiecesSay(words, "the level couldn't be put together to be read");
		}

		if (!PiecesFindShape(imageBytes, top, shapeNumber, &found, &why))
		{
			return PiecesSay(words, why);
		}

		// every picture a piece uses must be one its parent's table holds: the loader would draw any other as a line, and say nothing
		std::set<int32_t> usable;
		std::string whichList;

		if (!PiecesPicturesUsable(imageBytes, top, found, &usable, &whichList, &why))
		{
			return PiecesSay(words, why);
		}

		for (size_t i = 0; i < result.pieces.size(); i++)
		{
			for (model::PiecePolygon const &polygon : result.pieces[i].mesh.polygons)
			{
				if (polygon.picture >= 0 && usable.find(polygon.picture) == usable.end())
				{
					return PiecesSay(words, "piece " + std::to_string(i + 1) + " uses picture " + std::to_string(polygon.picture) + ", which " + whichList +
						" doesn't hold: the game would draw that polygon as a line");
				}
			}
		}

		ShapePiecesNow now;

		PiecesNowOf(imageBytes, found, &now);

		if ((now.ownPieces > 0 || now.fragmentType) && !replaceExisting)
		{
			return PiecesSay(words, now.fragmentType ? "the shape breaks into a fragment type's pieces now; they are replaced only on the mapper's yes" :
				"the shape has " + std::to_string(now.ownPieces) + " pieces of its own now; they are replaced only on the mapper's yes");
		}

		// The new SHPFRAGS: the new pieces, then everything the old one held but its pieces and its type (its break sound, kept)
		Bytes frags(pieces.begin(), pieces.end());

		for (Span const &child : found.fragsInside)
		{
			if (!NameIs(imageBytes, child.at, "SUBSHAPE") && !NameIs(imageBytes, child.at, "SHPFRGTP"))
			{
				AddCopy(&frags, imageBytes, child);
			}
		}

		if (frags.size() > kLargest - kHeadingBytes)
		{
			return PiecesSay(words, "the pieces are too big for one chunk");
		}

		Bytes const fragsChunk = MakeChunk("SHPFRAGS", frags);

		Bytes out;

		if (!LevelWithFrags(imageBytes, top, found, true, fragsChunk, &out, &why) || (markPieces && !MarkOutsidePieces(imageBytes, top, found, now, &out, &why)))
		{
			return PiecesSay(words, why);
		}

		LevelOpenResult const loaded = file->ReplaceLevel(out);

		if (loaded != LevelOpenResult::Opened)
		{
			return PiecesSay(words, std::string(PiecesLoaderWords(loaded)) + "; nothing has changed");
		}

		if (wayBack)
		{
			wayBack->before.swap(imageBytes);
			wayBack->level = file;
			wayBack->generation = file->Generation();
			wayBack->changes = file->Changes();
		}

		if (words)
		{
			size_t const count = result.pieces.size();

			*words = "Shape " + std::to_string(shapeNumber) + ": " + std::to_string(count) + (count == 1 ? " piece" : " pieces") + " written" +
				(now.ownPieces > 0 ? " in place of its " + std::to_string(now.ownPieces) + (now.setRepeats > 1 ? " (one set of " + std::to_string(now.ownPieces / now.setRepeats) + ", " + std::to_string(now.setRepeats) + " times over)" : "") : now.fragmentType ? " in place of its fragment type" : "") +
				(now.breakSound ? "; its break sound kept" : "") +
				(now.outsideShape ? (markPieces ? "; an outside shape: the level remembers these pieces, so the next open keeps them" : "; an outside shape: the editor's next open copies its shape file's pieces over these when it finds that file") : "");
		}

		return true;
	}

	bool ShapePieces_Try(OpenLevelFile *file, int32_t shapeNumber, model::SliceResult const &result, ShapePiecesWayBack *wayBack, std::string *words)
	{
		if (!wayBack)
		{
			return PiecesSay(words, "a trial needs its way back: nothing was written");
		}

		ShapePiecesWayBack made;

		if (!ShapePieces_Apply(file, shapeNumber, result, true, &made, words))
		{
			return false;
		}

		made.trial = true;
		*wayBack = std::move(made);

		if (words)
		{
			*words = "Trial: " + *words + " (for a look; taken out again before anything else)";
		}

		return true;
	}

	bool ShapePieces_Remove(OpenLevelFile *file, int32_t shapeNumber, ShapePiecesWayBack *wayBack, std::string *words, bool markPieces)
	{
		if (!file || !file->Level())
		{
			return PiecesSay(words, "no level is open");
		}

		Bytes imageBytes;
		std::vector<Span> top;
		PiecesShapeFound found;
		std::string why;

		if (!Walk(file, &imageBytes, &top))
		{
			return PiecesSay(words, "the level couldn't be put together to be read");
		}

		if (!PiecesFindShape(imageBytes, top, shapeNumber, &found, &why))
		{
			return PiecesSay(words, why);
		}

		ShapePiecesNow now;

		PiecesNowOf(imageBytes, found, &now);

		if (now.ownPieces == 0 && !now.fragmentType)
		{
			return PiecesSay(words, "the shape holds no pieces of its own and no fragment type: nothing to remove");
		}

		// The new SHPFRAGS: everything the old one held but its pieces and its type (the break sound stays, as Apply keeps it: the game reads it only when the
		// shape has pieces of its own, so it does nothing now, and a later Apply finds it). With nothing left the chunk is left out: the game takes a shape
		// with a SHPFRAGS that holds no piece and no type for one with no SHPFRAGS (chunk_load.cpp)
		Bytes frags;

		for (Span const &child : found.fragsInside)
		{
			if (!NameIs(imageBytes, child.at, "SUBSHAPE") && !NameIs(imageBytes, child.at, "SHPFRGTP"))
			{
				AddCopy(&frags, imageBytes, child);
			}
		}

		bool const haveFrags = !frags.empty();
		Bytes const fragsChunk = haveFrags ? MakeChunk("SHPFRAGS", frags) : Bytes();
		Bytes out;

		if (!LevelWithFrags(imageBytes, top, found, haveFrags, fragsChunk, &out, &why) || (markPieces && !MarkOutsidePieces(imageBytes, top, found, now, &out, &why)))
		{
			return PiecesSay(words, why);
		}

		LevelOpenResult const loaded = file->ReplaceLevel(out);

		if (loaded != LevelOpenResult::Opened)
		{
			return PiecesSay(words, std::string(PiecesLoaderWords(loaded)) + "; nothing has changed");
		}

		if (wayBack)
		{
			wayBack->before.swap(imageBytes);
			wayBack->level = file;
			wayBack->generation = file->Generation();
			wayBack->changes = file->Changes();
			wayBack->trial = false;
		}

		if (words)
		{
			*words = "Shape " + std::to_string(shapeNumber) + ": " + (now.fragmentType ? std::string("its link to a fragment type taken out (the type stays in the level for the other shapes that use it)") :
				std::to_string(now.ownPieces) + (now.ownPieces == 1 ? " piece" : " pieces") + " taken out") +
				(now.breakSound ? "; its break sound kept" : "") +
				(now.outsideShape ? (markPieces ? "; an outside shape: the level remembers the removal, so the next open keeps it" : "; an outside shape: the editor's next open copies its shape file's pieces back when it finds that file") : "");
		}

		return true;
	}

	bool ShapePieces_PutBack(OpenLevelFile *file, ShapePiecesWayBack const &wayBack, std::string *words)
	{
		if (!file || !file->Level() || wayBack.before.empty())
		{
			return PiecesSay(words, "there is nothing to put back");
		}

		if (wayBack.level != file || file->Generation() != wayBack.generation || file->Changes() != wayBack.changes)
		{
			return PiecesSay(words, "the level has been edited since the pieces were written, so it is left as it is (nothing put back)");
		}

		LevelOpenResult const back = file->PutBackLevel(wayBack.before);

		if (back != LevelOpenResult::Opened)
		{
			return PiecesSay(words, std::string("the level couldn't be put back: ") + PiecesLoaderWords(back));
		}

		if (words)
		{
			*words = "The shape's pieces are as they were before";
		}

		return true;
	}
}
