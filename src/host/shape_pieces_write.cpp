// shape_pieces_write.cpp: the pieces put into the open level (shape_pieces_write.h says what and why). Written 2026-12-18 for AVP_OpenInteng.
// AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".

#include "shape_pieces_write.h"

#include "level_file.h"            // OpenLevelFile: BuildLevel, ReplaceLevel, PutBackLevel
#include "level_image.h"           // the walk of a level's bytes, every size checked
#include "shape_pieces_chunks.h"   // the pieces' bytes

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

			for (Span const &child : found.fragsInside)
			{
				if (NameIs(imageBytes, child.at, "SUBSHAPE"))
				{
					now->ownPieces++;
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

	bool ShapePieces_Apply(OpenLevelFile *file, int32_t shapeNumber, model::SliceResult const &result, bool replaceExisting, ShapePiecesWayBack *wayBack,
		std::string *words)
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

		// The level again: every top chunk as it was but the shape, and in the shape every child as it was but its SHPFRAGS, made again in its
		// place (or added at the end)
		Bytes out;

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
					out.insert(out.end(), fragsChunk.begin(), fragsChunk.end());
				}
				else
				{
					AddCopy(&out, imageBytes, found.inside[c]);
				}
			}

			if (found.fragsAt == found.inside.size())
			{
				out.insert(out.end(), fragsChunk.begin(), fragsChunk.end());
			}

			if (out.size() - start > kLargest)
			{
				return PiecesSay(words, "the shape with these pieces is too big for one chunk");
			}

			PutIntAt(&out, start + 8, (int32_t)(out.size() - start));
		}

		if (out.size() > kLargest)
		{
			return PiecesSay(words, "the level with these pieces is too big for one file");
		}

		PutIntAt(&out, 8, (int32_t)out.size());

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
				(now.ownPieces > 0 ? " in place of its " + std::to_string(now.ownPieces) : now.fragmentType ? " in place of its fragment type" : "") +
				(now.breakSound ? "; its break sound kept" : "") +
				(now.outsideShape ? "; an outside shape: the editor's next open copies its shape file's pieces over these when it finds that file" : "");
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
