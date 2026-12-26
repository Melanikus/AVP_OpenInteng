// picture_zero.cpp: see picture_zero.h. Written 2026-12-26 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt,
// "AVP_OpenInteng's own code".
//
// HOW IT IS BUILT: two passes. The first only READS: it walks the list, every polygon chunk and every animation, checks each size before it reads
// through it, and notes WHERE each number that has to change lies. Only when every part has been walked whole does the second pass write. So a
// refusal anywhere leaves every byte as it was.

#include "picture_zero.h"

#include <string.h>

#include <algorithm>

#include "shape_import.h"   // shape_chunks: the one checked walker of a chunk's children
#include "../model/textured_types.h"   // model::TexturedType: the game's eight textured types, kept in one place

namespace host
{
	namespace
	{
		// A polygon of SHPPOLYS (avpx chunk_shape.cpp): 36 bytes, the type first, the colour word at +12
		size_t const kPolygonBytes = 36;
		size_t const kPolygonColourAt = 12;
		int32_t const kNotAPicture = 0x8000;      // a textured polygon with this bit holds no picture number (the game's own test)
		int32_t const kPictureBits = 0x7fff;      // the game reads the number from these
		int32_t const kTwelveBits = 0xfff;        // the original editor reads it from these

		// An entry of a picture list (avpx bitmap_names.cpp, Chunk_With_BMPs): five numbers, the second its index, then its name
		size_t const kEntryNumbersBytes = 20;
		size_t const kEntryIndexAt = 4;
		size_t const kSmallestEntryBytes = 24;    // the five numbers and a name of nothing but its end and its padding
		int32_t const kMostIndex = 32767;         // the game refuses an index outside 0 to this

		// A texture animation (avpx animation_chunk.cpp, animation_fits_chunk): six numbers a polygon, five a sequence, seven a frame (its
		// picture number, then the u and v of three corners; the picture numbers of a sequence come first, all together)
		size_t const kAnimPolygonBytes = 24;
		size_t const kAnimSequenceBytes = 20;
		size_t const kAnimFrameBytes = 28;
		int32_t const kAnimCorners = 3;
		int32_t const kMostAnimFrames = 32767;
		int32_t const kAnimNoWayBack = (int32_t)0x80000000u;   // a sequence with this flag and one frame is refused by the game

		int32_t IntAt(std::vector<char> const &bytes, size_t at)
		{
			int32_t value;

			memcpy(&value, bytes.data() + at, sizeof(value));
			return value;
		}

		void PutIntAt(std::vector<char> *bytes, size_t at, int32_t value)
		{
			memcpy(bytes->data() + at, &value, sizeof(value));
		}

		bool Refuse(std::string *why, char const *words)
		{
			if (why)
			{
				*why = words;
			}

			return false;
		}

		// Whether the span lies inside the bytes. Written so that a huge place or size cannot wrap round
		bool Inside(std::vector<char> const &bytes, PictureZeroSpan const &span)
		{
			return span.at <= bytes.size() && span.size <= bytes.size() - span.at;
		}

		// THE LIST: where each entry's index lies, and what it holds. False, with words, when the bytes do not hold what they say
		bool WalkList(std::vector<char> const &bytes, PictureZeroSpan const &list, std::vector<size_t> *indexAt, std::vector<int32_t> *indexes, std::string *why)
		{
			if (list.size < sizeof(int32_t))
			{
				return Refuse(why, "the picture list is too short to hold its count");
			}

			int32_t const count = IntAt(bytes, list.at) & 0xffff;   // the count is the low 16 bits (the high ones are an old version number)
			size_t at = sizeof(int32_t);                            // from the list's start

			for (int32_t i = 0; i < count; i++)
			{
				if (list.size - at < kSmallestEntryBytes)
				{
					return Refuse(why, "the picture list says it holds more pictures than its bytes can");
				}

				int32_t const index = IntAt(bytes, list.at + at + kEntryIndexAt);

				if (index < 0 || index > kMostIndex)
				{
					return Refuse(why, "a picture of the list has a number outside 0 to 32767");
				}

				indexAt->push_back(list.at + at + kEntryIndexAt);
				indexes->push_back(index);
				at += kEntryNumbersBytes;

				// the name: its end has to be inside the list
				size_t length = 0;

				while (at + length < list.size && bytes[list.at + at + length] != 0)
				{
					length++;
				}

				if (at + length >= list.size)
				{
					return Refuse(why, "a picture's name in the list has no end");
				}

				// past the name, its end and the padding to a whole 4 (the last name's padding may be cut off by the list's end)
				at = std::min(at + length + (4 - length % 4), list.size);
			}

			return true;
		}

		// A number a polygon or a frame names is marked as named, when it is one the free number could be (kPictureZeroFirstFree to kPictureZeroLastFree)
		void MarkNamed(std::vector<bool> *named, int32_t number)
		{
			if (number >= kPictureZeroFirstFree && number <= kPictureZeroLastFree && (size_t)number < named->size())
			{
				(*named)[(size_t)number] = true;
			}
		}

		// ONE SHPPOLYS: where the colour of each counted polygon that names 0 lies; the polygons counted for a number past 4095; every number a counted polygon names
		bool WalkPolygons(std::vector<char> const &bytes, PictureZeroSpan const &polygons, std::vector<size_t> *colourAt, size_t *pastTwelveBits, std::vector<bool> *named, std::string *why)
		{
			if (polygons.size % kPolygonBytes != 0)
			{
				return Refuse(why, "a shape's polygons (SHPPOLYS) are not whole 36-byte records");
			}

			for (size_t at = 0; at < polygons.size; at += kPolygonBytes)
			{
				int32_t const type = IntAt(bytes, polygons.at + at);
				int32_t const colour = IntAt(bytes, polygons.at + at + kPolygonColourAt);

				if (!model::TexturedType(type) || (colour & kNotAPicture))
				{
					continue;
				}

				MarkNamed(named, colour & kPictureBits);

				if ((colour & kPictureBits) == 0)
				{
					colourAt->push_back(polygons.at + at + kPolygonColourAt);
				}
				else if ((colour & kTwelveBits) == 0)
				{
					(*pastTwelveBits)++;
				}
			}

			return true;
		}

		// ONE TEXTANIM, walked as the game's own reader walks it: where each frame's picture number that is 0 lies. The chunk must end exactly
		// where the walk ends
		bool WalkAnim(std::vector<char> const &bytes, PictureZeroSpan const &anim, std::vector<size_t> *pictureAt, std::vector<bool> *named, std::string *why)
		{
			char const *const cut = "a texture animation (TEXTANIM) does not fit its bytes";
			size_t left = anim.size;
			size_t at = anim.at;

			if (left < sizeof(int32_t))
			{
				return Refuse(why, cut);
			}

			int32_t const polygons = IntAt(bytes, at);

			at += sizeof(int32_t);
			left -= sizeof(int32_t);

			if (polygons < 0)
			{
				return Refuse(why, cut);
			}

			for (int32_t i = 0; i < polygons; i++)
			{
				if (left < kAnimPolygonBytes)
				{
					return Refuse(why, cut);
				}

				int32_t const sequences = IntAt(bytes, at + 8);
				int32_t const corners = IntAt(bytes, at + 12);

				at += kAnimPolygonBytes;
				left -= kAnimPolygonBytes;

				if (corners != kAnimCorners || sequences < 1)
				{
					return Refuse(why, "a texture animation's polygon has other than three corners, or no sequence");
				}

				for (int32_t j = 0; j < sequences; j++)
				{
					if (left < kAnimSequenceBytes)
					{
						return Refuse(why, cut);
					}

					int32_t const flags = IntAt(bytes, at + 4);
					int32_t const frames = IntAt(bytes, at + 8);

					at += kAnimSequenceBytes;
					left -= kAnimSequenceBytes;

					if (frames < 1 || frames > kMostAnimFrames || (size_t)frames > left / kAnimFrameBytes)
					{
						return Refuse(why, "a texture animation's sequence has no frame, too many, or more than its bytes hold");
					}

					if (frames == 1 && (flags & kAnimNoWayBack))
					{
						return Refuse(why, "a texture animation's sequence has one frame and no way back to it");
					}

					// the sequence's picture numbers come first, one a frame
					for (int32_t k = 0; k < frames; k++)
					{
						int32_t const picture = IntAt(bytes, at + (size_t)k * sizeof(int32_t));

						MarkNamed(named, picture);

						if (picture == 0)
						{
							pictureAt->push_back(at + (size_t)k * sizeof(int32_t));
						}
					}

					at += (size_t)frames * kAnimFrameBytes;
					left -= (size_t)frames * kAnimFrameBytes;
				}
			}

			if (left != 0)
			{
				return Refuse(why, "a texture animation (TEXTANIM) has bytes left over");
			}

			return true;
		}

		// Whether no two of the spans share a byte. Sorted by their places, each has to end where the next begins, or before
		bool Apart(PictureZeroSpace const &space)
		{
			std::vector<PictureZeroSpan> all;

			all.push_back(space.list);
			all.insert(all.end(), space.polygons.begin(), space.polygons.end());
			all.insert(all.end(), space.anims.begin(), space.anims.end());
			std::sort(all.begin(), all.end(), [](PictureZeroSpan const &a, PictureZeroSpan const &b) { return a.at < b.at || (a.at == b.at && a.size < b.size); });

			for (size_t i = 1; i < all.size(); i++)
			{
				// (each span was found inside the bytes first, so at + size cannot wrap)
				if (all[i - 1].at + all[i - 1].size > all[i].at)
				{
					return false;
				}
			}

			return true;
		}

		// The lowest number from kPictureZeroFirstFree to kPictureZeroLastFree that no entry has AND that no polygon or frame names; 0 when every one is taken. (A number
		// something names with no entry for it shows no picture today: were picture 0 moved onto it, that polygon would show picture 0's picture, unasked.)
		int32_t FreeNumber(std::vector<int32_t> const &indexes, std::vector<bool> const &named)
		{
			std::vector<bool> taken = named;

			taken.resize((size_t)kPictureZeroLastFree + 1, false);

			for (int32_t const index : indexes)
			{
				if (index >= kPictureZeroFirstFree && index <= kPictureZeroLastFree)
				{
					taken[(size_t)index] = true;
				}
			}

			for (int32_t number = kPictureZeroFirstFree; number <= kPictureZeroLastFree; number++)
			{
				if (!taken[(size_t)number])
				{
					return number;
				}
			}

			return 0;
		}
	}

	namespace
	{
		// The parts of a shape, or of one of its pieces, that name pictures: its polygons, its animations, and whether it keeps picture names of its own
		void TakeTheUsers(std::vector<char> const &bytes, std::vector<shape_chunks::Span> const &parts, PictureZeroSpace *space)
		{
			for (shape_chunks::Span const &part : parts)
			{
				PictureZeroSpan const payload = { part.at + shape_chunks::kHeadingBytes, part.size - shape_chunks::kHeadingBytes };

				if (shape_chunks::NameIs(bytes, part.at, "SHPPOLYS"))
				{
					space->polygons.push_back(payload);
				}
				else if (shape_chunks::NameIs(bytes, part.at, "TEXTANIM"))
				{
					space->anims.push_back(payload);
				}
				else if (shape_chunks::NameIs(bytes, part.at, "SHPTEXFN"))
				{
					space->ownNames = true;
				}
			}
		}
	}

	bool PictureZero_SpaceOfShape(std::vector<char> const &bytes, size_t shapeAt, size_t shapeSize, PictureZeroSpace *space, bool *ownList, std::string *why)
	{
		using namespace shape_chunks;

		if (!space || !ownList)
		{
			return Refuse(why, "there is nowhere to put the picture space");
		}

		*space = PictureZeroSpace();
		*ownList = false;

		std::vector<Span> parts;
		size_t size = 0;

		// (the first two tests keep shapeAt + shapeSize from wrapping round)
		if (shapeAt > bytes.size() || shapeSize > bytes.size() - shapeAt || !ChunkSizeAt(bytes, shapeAt, shapeAt + shapeSize, &size) || size != shapeSize || !NameIs(bytes, shapeAt, "REBSHAPE") ||
			!Children(bytes, shapeAt + kHeadingBytes, shapeAt + size, &parts))
		{
			return Refuse(why, "the shape's chunks can't be walked");
		}

		TakeTheUsers(bytes, parts, space);

		bool outside = false;

		for (Span const &part : parts)
		{
			if (NameIs(bytes, part.at, "SHPFRAGS") || NameIs(bytes, part.at, "ASALTTEX") || NameIs(bytes, part.at, "SHPMORPH"))
			{
				// its sub-shapes: the pieces it breaks into (SHPFRAGS), its other skins (ASALTTEX) and its morph frames (SHPMORPH). The game gives each SUBSHAPE of the three
				// the shape's own picture table, so each one's polygons and animations use the shape's list
				std::vector<Span> pieces;

				if (!Children(bytes, part.at + kHeadingBytes, part.at + part.size, &pieces))
				{
					return Refuse(why, "the shape's sub-shapes (its pieces, skins or morph frames) can't be walked");
				}

				for (Span const &piece : pieces)
				{
					if (!NameIs(bytes, piece.at, "SUBSHAPE"))
					{
						continue;
					}

					std::vector<Span> inside;

					if (!Children(bytes, piece.at + kHeadingBytes, piece.at + piece.size, &inside))
					{
						return Refuse(why, "one of the shape's sub-shapes (SUBSHAPE) can't be walked");
					}

					TakeTheUsers(bytes, inside, space);
				}
			}
			else if (NameIs(bytes, part.at, "SHPEXTFL"))
			{
				if (outside)
				{
					return Refuse(why, "the shape holds two SHPEXTFL: which picture list it uses is not sure");
				}

				outside = true;

				std::vector<Span> inside;

				if (!Children(bytes, part.at + kHeadingBytes, part.at + part.size, &inside))
				{
					return Refuse(why, "the shape's outside file data (SHPEXTFL) can't be walked");
				}

				for (Span const &one : inside)
				{
					if (!NameIs(bytes, one.at, "BMPLSTST"))
					{
						continue;
					}

					if (*ownList)
					{
						return Refuse(why, "the shape holds two picture lists (BMPLSTST): which one it uses is not sure");
					}

					*ownList = true;
					space->list.at = one.at + kHeadingBytes;
					space->list.size = one.size - kHeadingBytes;
				}
			}
		}

		return true;
	}

	bool PictureZero_SpaceOfFile(std::vector<char> const &bytes, PictureZeroSpace *space, bool *hasList, std::string *why)
	{
		using namespace shape_chunks;

		if (!space || !hasList)
		{
			return Refuse(why, "there is nowhere to put the picture space");
		}

		*space = PictureZeroSpace();
		*hasList = false;

		std::vector<Span> top;
		size_t total = 0;

		if (bytes.size() < kHeadingBytes || !NameIs(bytes, 0, "REBINFF2") || !ChunkSizeAt(bytes, 0, bytes.size(), &total) || !Children(bytes, kHeadingBytes, total, &top))
		{
			return Refuse(why, "the file is not a rif file whose chunks can be walked");
		}

		bool environment = false;

		for (Span const &part : top)
		{
			if (NameIs(bytes, part.at, "REBSHAPE"))
			{
				// a shape with a list of its own names its pictures by that list, not by the file's: it is no user of this space
				PictureZeroSpace one;
				bool own = false;

				if (!PictureZero_SpaceOfShape(bytes, part.at, part.size, &one, &own, why))
				{
					return false;
				}

				if (!own)
				{
					space->polygons.insert(space->polygons.end(), one.polygons.begin(), one.polygons.end());
					space->anims.insert(space->anims.end(), one.anims.begin(), one.anims.end());
					space->ownNames = space->ownNames || one.ownNames;
				}
			}
			else if (NameIs(bytes, part.at, "REBENVDT"))
			{
				if (environment)
				{
					return Refuse(why, "the file holds two environments (REBENVDT): which picture list it uses is not sure");
				}

				environment = true;

				std::vector<Span> inside;

				if (!Children(bytes, part.at + kHeadingBytes, part.at + part.size, &inside))
				{
					return Refuse(why, "the file's environment data (REBENVDT) can't be walked");
				}

				for (Span const &one : inside)
				{
					if (!NameIs(bytes, one.at, "BMPNAMES"))
					{
						continue;
					}

					if (*hasList)
					{
						return Refuse(why, "the file holds two picture lists (BMPNAMES): which one it uses is not sure");
					}

					*hasList = true;
					space->list.at = one.at + kHeadingBytes;
					space->list.size = one.size - kHeadingBytes;
				}
			}
		}

		return true;
	}

	namespace
	{
		// One space of the repair: mended in the copy, its line and its counts taken. False, with words that name the space, when it is refused
		bool RepairOne(std::vector<char> *copy, PictureZeroSpace const &space, std::string const &which, PictureZeroRepair *repair, std::string *why)
		{
			PictureZeroDone done;
			std::string oneWhy;
			PictureZeroResult const result = PictureZero_Renumber(copy, space, &done, &oneWhy);

			if (result == PictureZeroResult::Refused)
			{
				if (why)
				{
					*why = which + ": " + oneWhy;
				}

				return false;
			}

			repair->pastTwelveBits += done.pastTwelveBits;

			if (result == PictureZeroResult::Done)
			{
				repair->spaces++;
				repair->entries += done.entries;
				repair->polygons += done.polygons;
				repair->frames += done.frames;
				repair->lines.push_back(which + ": picture 0 is numbered " + std::to_string(done.movedTo) + " (" + std::to_string((unsigned long long)done.entries) + " of the list, " +
					std::to_string((unsigned long long)done.polygons) + " polygons, " + std::to_string((unsigned long long)done.frames) + " animation frames)");
			}

			return true;
		}
	}

	bool PictureZero_RepairBytes(std::vector<char> *bytes, PictureZeroRepair *repair, std::string *why)
	{
		using namespace shape_chunks;

		PictureZeroRepair none;
		PictureZeroRepair &out = repair ? *repair : none;

		out = PictureZeroRepair();

		if (!bytes)
		{
			return Refuse(why, "there are no bytes to work on");
		}

		// every space is mended in a COPY, so a refusal half way leaves the bytes as they were
		std::vector<char> copy = *bytes;
		PictureZeroSpace own;
		bool hasList = false;

		if (!PictureZero_SpaceOfFile(copy, &own, &hasList, why))
		{
			return false;
		}

		if (hasList && !RepairOne(&copy, own, "the file's own list", &out, why))
		{
			return false;
		}

		// (the file was walked by PictureZero_SpaceOfFile just now, so these two walks hold)
		std::vector<Span> top;
		size_t total = 0;

		if (!ChunkSizeAt(copy, 0, copy.size(), &total) || !Children(copy, kHeadingBytes, total, &top))
		{
			return Refuse(why, "the file is not a rif file whose chunks can be walked");
		}

		size_t shapeNumber = 0;

		for (Span const &part : top)
		{
			if (NameIs(copy, part.at, "REBENVDT"))
			{
				// THE PICTURE LISTS THE GAME MODES KEEP FOR OUTSIDE SHAPES (SHBMPNAM, in a GAMEMODE) are counted and left as they are. They have a list's layout, index
				// numbers included, but they are no copies of the shapes' own lists: the game never reads them, and in the game's own levels not one of them holds
				// its shape's names under its shape's numbers (714 counted, 2026-12-26). So no number of theirs has to move with a shape's. A game mode whose chunks
				// can't be walked is passed over: nothing of it is read or changed
				std::vector<Span> inside;

				if (Children(copy, part.at + kHeadingBytes, part.at + part.size, &inside))
				{
					for (Span const &one : inside)
					{
						std::vector<Span> ofTheMode;

						if (NameIs(copy, one.at, "GAMEMODE") && Children(copy, one.at + kHeadingBytes, one.at + one.size, &ofTheMode))
						{
							for (Span const &each : ofTheMode)
							{
								out.modeLists += NameIs(copy, each.at, "SHBMPNAM") ? 1 : 0;
							}
						}
					}
				}

				continue;
			}

			if (!NameIs(copy, part.at, "REBSHAPE"))
			{
				continue;
			}

			shapeNumber++;

			PictureZeroSpace space;
			bool ownList = false;

			if (!PictureZero_SpaceOfShape(copy, part.at, part.size, &space, &ownList, why))
			{
				return false;
			}

			if (ownList && !RepairOne(&copy, space, "shape " + std::to_string((unsigned long long)shapeNumber) + " of the file, with its own list", &out, why))
			{
				return false;
			}
		}

		if (out.spaces != 0)
		{
			bytes->swap(copy);
		}

		return true;
	}

	std::string PictureZero_Words(PictureZeroDone const &done, std::string const &of)
	{
		std::string words;

		if (done.movedTo != 0)
		{
			words = "picture 0 of " + of + " is numbered " + std::to_string(done.movedTo) + " here";
		}

		if (done.pastTwelveBits != 0)
		{
			words += (words.empty() ? "" : "; ") + std::to_string((unsigned long long)done.pastTwelveBits) + (done.pastTwelveBits == 1 ? " polygon of " : " polygons of ") + of +
				(done.pastTwelveBits == 1 ? " names" : " name") + " a picture numbered past 4095, which the original editor reads as picture 0: not changed";
		}

		return words;
	}

	PictureZeroResult PictureZero_Renumber(std::vector<char> *bytes, PictureZeroSpace const &space, PictureZeroDone *done, std::string *why)
	{
		PictureZeroDone counted;

		if (done)
		{
			*done = counted;
		}

		if (why)
		{
			why->clear();
		}

		if (!bytes)
		{
			Refuse(why, "there are no bytes to work on");
			return PictureZeroResult::Refused;
		}

		// every span inside the bytes, and no two sharing a byte, before anything is read through one
		bool inside = Inside(*bytes, space.list);

		for (PictureZeroSpan const &one : space.polygons)
		{
			inside = inside && Inside(*bytes, one);
		}

		for (PictureZeroSpan const &one : space.anims)
		{
			inside = inside && Inside(*bytes, one);
		}

		if (!inside)
		{
			Refuse(why, "a part of the picture space does not lie inside the bytes");
			return PictureZeroResult::Refused;
		}

		if (!Apart(space))
		{
			Refuse(why, "two parts of the picture space share bytes");
			return PictureZeroResult::Refused;
		}

		// THE FIRST PASS: read only
		std::vector<size_t> indexAt, colourAt, pictureAt;
		std::vector<int32_t> indexes;
		std::vector<bool> named((size_t)kPictureZeroLastFree + 1, false);   // the numbers some polygon or frame names

		if (!WalkList(*bytes, space.list, &indexAt, &indexes, why))
		{
			return PictureZeroResult::Refused;
		}

		for (PictureZeroSpan const &one : space.polygons)
		{
			if (!WalkPolygons(*bytes, one, &colourAt, &counted.pastTwelveBits, &named, why))
			{
				return PictureZeroResult::Refused;
			}
		}

		for (PictureZeroSpan const &one : space.anims)
		{
			if (!WalkAnim(*bytes, one, &pictureAt, &named, why))
			{
				return PictureZeroResult::Refused;
			}
		}

		for (int32_t const index : indexes)
		{
			counted.entries += index == 0 ? 1 : 0;
		}

		counted.polygons = colourAt.size();
		counted.frames = pictureAt.size();

		if (counted.entries == 0 && counted.polygons == 0 && counted.frames == 0)
		{
			if (done)
			{
				*done = counted;   // (a number past 4095 is still said)
			}

			return PictureZeroResult::NothingToDo;
		}

		// something has to move: now the two refusals that only matter then
		if (space.ownNames)
		{
			Refuse(why, "this shape keeps its own list of picture names: not renumbered");
			return PictureZeroResult::Refused;
		}

		int32_t const moveTo = FreeNumber(indexes, named);

		if (moveTo == 0)
		{
			Refuse(why, "no number from 1 to 4095 is free: each is a picture of the list, or named by a polygon or an animation frame");
			return PictureZeroResult::Refused;
		}

		// THE SECOND PASS: write. Every place was found inside its own checked part
		for (size_t i = 0; i < indexAt.size(); i++)
		{
			if (indexes[i] == 0)
			{
				PutIntAt(bytes, indexAt[i], moveTo);
			}
		}

		for (size_t const at : colourAt)
		{
			PutIntAt(bytes, at, (IntAt(*bytes, at) & ~kPictureBits) | moveTo);
		}

		for (size_t const at : pictureAt)
		{
			PutIntAt(bytes, at, moveTo);
		}

		counted.movedTo = moveTo;

		if (done)
		{
			*done = counted;
		}

		return PictureZeroResult::Done;
	}
}
