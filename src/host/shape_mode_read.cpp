// See shape_mode_read.h. Written 2026-12-18 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
// The reading half of shape_mode.cpp, moved here unchanged (the same lines) so a unit test can run it under the address sanitizer.

#include "shape_mode_read.h"

#include <math.h>
#include <string.h>

#include <algorithm>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "bitmap_names.hpp"     // Chunk_With_BMPs: BMPNAMES, the level's pictures by number
#include "level_chunks.h"       // FindEnvironmentChildren
#include "chunk.hpp"
#include "chunk_object.hpp"   // Object_Chunk
#include "chunk_shape.hpp"    // Shape_Chunk and its children
#include "mishchnk.hpp"       // File_Chunk
#include "level_file.h"       // OpenLevelFile::PayloadOf
#include "object_key.h"       // ObjectKey_FindOrFirst
#include "shape_edit.h"       // ShapeEdit_Read
#include "shape_mode.h"       // kShapeModeMostPolygons
#include "strategy_lookup.h"  // FindObjectStrategy
#include "uv_edit.h"          // UvEdit_ReadAllPolygons

namespace host
{
	namespace
	{
		typedef std::vector<unsigned char> Bytes;

		// FNV-1a over the numbers
		void Mix(uint64_t *hash, int64_t value)
		{
			for (int b = 0; b < 8; b++)
			{
				*hash ^= (uint64_t)((value >> (b * 8)) & 0xff);
				*hash *= 1099511628211ull;
			}
		}

		bool Int32At(Bytes const &bytes, size_t at, int32_t *out)
		{
			if (at + 4 > bytes.size())
			{
				return false;
			}

			memcpy(out, bytes.data() + at, 4);
			return true;
		}

		// The bytes of one chunk of a sub-shape, if it has the chunk: false when the chunk is not there or its bytes could not be taken from the file
		bool TakeChunk(Chunk_With_Children *sub, char const *name, OpenLevelFile const *store, Bytes *bytes, bool *has, bool *unreadable)
		{
			Chunk *const chunk = sub->lookup_single_child(name);

			*has = chunk != nullptr;

			if (chunk && !store->PayloadOf(chunk, bytes))
			{
				bytes->clear();
				*unreadable = true;
				return false;
			}

			return chunk != nullptr;
		}

		// The shape's own pieces: REBSHAPE > SHPFRAGS > SUBSHAPE, each with its points and polygons, its FRAGDATA (how many) and its FRAGLOCN (where). A SHPFRGTP (a level-wide
		// fragment type) in place of sub-shapes is said and shows none. The bytes of each sub-shape are taken from the file and read by ShapeMode_PiecesFromBytes.
		void ReadPieces(File_Chunk *level, OpenLevelFile const *store, uint8_t const *id, ShapeModeRead *into)
		{
			into->pieces.clear();
			into->pieceNote.clear();

			Object_Chunk *const object = ObjectKey_FindOrFirst(level, id);
			Shape_Chunk *const owned = object ? object->get_assoc_shape() : nullptr;
			Chunk *const fragments = owned ? owned->lookup_single_child("SHPFRAGS") : nullptr;
			Chunk_With_Children *const holder = (fragments && !fragments->r_u_miscellaneous()) ? dynamic_cast<Chunk_With_Children *>(fragments) : nullptr;

			if (!holder)
			{
				return;
			}

			if (holder->lookup_single_child("SHPFRGTP"))
			{
				into->pieceNote = "its pieces are a level-wide fragment type (SHPFRGTP), not its own";
				return;
			}

			List<Chunk *> subs;

			holder->lookup_child("SUBSHAPE", subs);

			std::vector<ShapeModePieceBytes> taken;
			size_t notChunks = 0, beyond = 0;

			for (LIF<Chunk *> each(&subs); !each.done(); each.next())
			{
				Chunk_With_Children *const sub = dynamic_cast<Chunk_With_Children *>(each());

				if (!sub)
				{
					notChunks++;
					continue;
				}

				// the bytes of the pieces past the most are not even copied: they are counted and said
				if (taken.size() >= kShapeModeReadMostPieces)
				{
					beyond++;
					continue;
				}

				ShapeModePieceBytes one;
				bool unreadable = false;

				TakeChunk(sub, "SUBSHPHD", store, &one.header, &one.hasHeader, &unreadable);   // a sub-shape's own header (44 bytes), not the shape's SHPHEAD1
				TakeChunk(sub, "SHPRAWVT", store, &one.points, &one.hasPoints, &unreadable);
				TakeChunk(sub, "SHPPOLYS", store, &one.polygons, &one.hasPolygons, &unreadable);
				TakeChunk(sub, "SHPPNORM", store, &one.polyNormals, &one.hasPolyNormals, &unreadable);
				TakeChunk(sub, "SHPVNORM", store, &one.pointNormals, &one.hasPointNormals, &unreadable);
				TakeChunk(sub, "SHPUVCRD", store, &one.uv, &one.hasUv, &unreadable);
				TakeChunk(sub, "FRAGDATA", store, &one.data, &one.hasData, &unreadable);
				TakeChunk(sub, "FRAGLOCN", store, &one.place, &one.hasPlace, &unreadable);
				one.unreadable = unreadable;
				taken.push_back(std::move(one));
			}

			ShapeMode_PiecesFromBytes(taken, beyond, notChunks, into);
		}

		// Whether the game would break this object, from its strategy (pvisible.cpp: a placed object of integrity 20 or less breaks, 0 at the first hit, above 20 never)
		std::string BreaksWords(File_Chunk *level, uint8_t const *id)
		{
			ObjectStrategy strategy;
			StrategyFound const found = FindObjectStrategy(level, id, &strategy);

			if (found == StrategyFound::NoStrategy)
			{
				return "it has no strategy (scenery): the game never breaks it";
			}

			if (found != StrategyFound::Found)
			{
				return std::string("its strategy could not be read: ") + StrategyFoundWords(found);
			}

			int32_t kind = 0;

			if (!Int32At(strategy.payload, 8, &kind))
			{
				return "its strategy is too short to say";
			}

			if (kind != 62)
			{
				return "its strategy is kind " + std::to_string((long long)kind) + ", not a placed object's (62): another rule decides if it breaks";
			}

			int32_t word = 0, type = 0;

			if (!Int32At(strategy.payload, 32, &word) || !Int32At(strategy.payload, 20, &type))
			{
				return "its strategy is too short to say";
			}

			int const integrity = (int)((uint32_t)word & 0xffu);

			// the types the integrity decides for (pvisible.cpp, add_newsimpleobject: IOT_Static 0, IOT_Furniture 1, IOT_SpecialPickupObject 13, IOT_HitMeAndIllDestroyBase 14): 20 or less breaks, above 20 never
			if (type == 0 || type == 1 || type == 13 || type == 14)
			{
				if (integrity <= 20)
				{
					return "the game breaks it (integrity " + std::to_string((long long)integrity) + ")";
				}

				return "the game never breaks it (integrity " + std::to_string((long long)integrity) + " is over 20)";
			}

			// the other pick-ups (weapons, ammunition, health, armour, ...) have the game's own strength, whatever the integrity says; a video screen (type 9) and the rest follow other rules
			if (type >= 2 && type <= 12 && type != 9)
			{
				return "it is a pick-up: the game gives it its own strength (the integrity is not used)";
			}

			return "its type is " + std::to_string((long long)type) + ": another rule decides if it breaks";
	}
	}

	bool ShapeMode_PieceFromBytes(ShapeModePieceBytes const &in, ShapeModePiece *out)
	{
		if (!out || in.unreadable || !in.hasHeader || !in.hasPoints || !in.hasPolygons || in.header.size() < 44)
		{
			return false;
		}

		// the model reads a shape's header (SHPHEAD1: flags, 16 for the user, number, points, polygons, radius, extents, and so on, 68 bytes at least); a sub-shape's is the same numbers
		// in a shorter order (flags, number, points, polygons, radius, extents: chunk_shape.cpp Shape_Sub_Shape_Header_Chunk), so they are put into a header of the longer kind
		Bytes headerBytes(68, 0);

		memcpy(&headerBytes[0], &in.header[0], 4);        // flags
		memcpy(&headerBytes[20], &in.header[4], 4);       // the number
		memcpy(&headerBytes[24], &in.header[8], 8);       // the counts of points and polygons
		memcpy(&headerBytes[32], &in.header[16], 28);     // the radius and the six extents

		model::ShapeBytes bytes = {};

		bytes.header = headerBytes.data();
		bytes.headerSize = headerBytes.size();
		bytes.points = in.points.data();
		bytes.pointsSize = in.points.size();
		bytes.polygons = in.polygons.data();
		bytes.polygonsSize = in.polygons.size();
		bytes.polyNormals = (in.hasPolyNormals && !in.polyNormals.empty()) ? in.polyNormals.data() : nullptr;
		bytes.polyNormalsSize = in.hasPolyNormals ? in.polyNormals.size() : 0;
		bytes.ptNormals = (in.hasPointNormals && !in.pointNormals.empty()) ? in.pointNormals.data() : nullptr;
		bytes.ptNormalsSize = in.hasPointNormals ? in.pointNormals.size() : 0;

		ShapeModePiece piece;

		if (model::ReadShapeModel(bytes, &piece.shape) != model::ShapeModelResult::Ok || piece.shape.polygons.size() > kShapeModeMostPolygons)
		{
			return false;
		}

		// its texture places, if it has them: the game gives a sub-shape the parent's picture names, so only the places are its own
		if (in.hasUv && !in.uv.empty())
		{
			model::ReadUvLists(in.uv.data(), in.uv.size(), &piece.lists);
		}

		int32_t count = 1;

		if (in.hasData && Int32At(in.data, 0, &count))
		{
			piece.count = count;
		}

		if (in.hasPlace)
		{
			// a place farther out than the game's farthest (2^24, either way, along any axis) is as no place (the game's own loader refuses such a file: chunk.hpp CheckPlace)
			int32_t place[3] = { 0, 0, 0 };

			if (Int32At(in.place, 0, &place[0]) && Int32At(in.place, 4, &place[1]) && Int32At(in.place, 8, &place[2]))
			{
				for (int axis = 0; axis < 3; axis++)
				{
					piece.place[axis] = (place[axis] >= -(1 << 24) && place[axis] <= (1 << 24)) ? place[axis] : 0;
				}
			}
		}

		*out = std::move(piece);
		return true;
	}

	void ShapeMode_PiecesFromBytes(std::vector<ShapeModePieceBytes> const &subs, size_t beyond, size_t notChunks, ShapeModeRead *into)
	{
		into->pieces.clear();
		into->pieceNote.clear();

		size_t refused = notChunks, tooMany = beyond;

		for (ShapeModePieceBytes const &sub : subs)
		{
			if (into->pieces.size() >= kShapeModeReadMostPieces)
			{
				tooMany++;
				continue;
			}

			ShapeModePiece piece;

			if (!ShapeMode_PieceFromBytes(sub, &piece))
			{
				refused++;
				continue;
			}

			into->pieces.push_back(std::move(piece));
		}

		if (tooMany > 0)
		{
			into->pieceNote = "the screen reads the first " + std::to_string((unsigned long long)kShapeModeReadMostPieces) + " of its pieces; " + std::to_string((unsigned long long)tooMany) + " more are left out";
		}
		else if (refused > 0)
		{
			into->pieceNote = std::to_string((unsigned long long)refused) + " of its pieces could not be read and are left out";
		}
	}

	// THE STACK VIEW's numbers (step A): how many pieces, at how many places, how many together at one place, how many different, whether the file holds one set of them over again in order
	// (one set of 19 five times over: Sulaco's missile3), which are the same as an earlier one (same points, faces and place), and where each goes when the pieces that share a place are
	// drawn side by side. A piece at place 0, 0, 0 is not "at the origin" in the game: it starts at a random spot in the shape's box (said in the words)
	void ShapeMode_AnalysePieces(ShapeModeRead *what)
	{
		what->places = what->mostAtPlace = what->different = what->setSize = what->atOrigin = 0;
		what->setRepeats = 1;
		what->piecesMissTheShape = false;

		std::map<std::vector<int32_t>, std::vector<size_t> > byPlace;
		std::set<uint64_t> meshes;

		for (size_t k = 0; k < what->pieces.size(); k++)
		{
			ShapeModePiece &piece = what->pieces[k];
			uint64_t hash = 1469598103934665603ull;

			Mix(&hash, (int64_t)piece.shape.points.size());

			for (model::ShapePoint const &point : piece.shape.points)
			{
				Mix(&hash, point.x);
				Mix(&hash, point.y);
				Mix(&hash, point.z);
			}

			for (model::ShapePolygon const &polygon : piece.shape.polygons)
			{
				Mix(&hash, polygon.cornerCount);
				Mix(&hash, polygon.engineType);
				Mix(&hash, polygon.flags);
				Mix(&hash, polygon.colour);

				for (int c = 0; c < polygon.cornerCount && c < 5; c++)
				{
					Mix(&hash, polygon.corners[c]);
				}
			}

			piece.meshHash = hash;
			meshes.insert(hash);
			piece.sameAs = -1;

			for (size_t j = 0; j < k && piece.sameAs < 0; j++)
			{
				ShapeModePiece const &other = what->pieces[j];

				if (other.meshHash == hash && other.place[0] == piece.place[0] && other.place[1] == piece.place[1] && other.place[2] == piece.place[2])
				{
					piece.sameAs = (int)j;
				}
			}

			byPlace[std::vector<int32_t>(piece.place, piece.place + 3)].push_back(k);
			what->atOrigin += (piece.place[0] == 0 && piece.place[1] == 0 && piece.place[2] == 0) ? 1 : 0;
		}

		what->places = byPlace.size();
		what->different = meshes.size();

		for (auto &group : byPlace)
		{
			if (group.second.size() > what->mostAtPlace) { what->mostAtPlace = group.second.size(); }

			// side by side along x, centred on their place, a little more than the widest of them apart. A piece's width is worked in 64 bits (points as far out as 32 bits go are 2^32 wide),
			// and where it is put is kept within 2^30 either way: the numbers are for drawing only, and the file does not get to choose a size the drawing cannot take
			int64_t widest = 1;

			for (size_t index : group.second)
			{
				ShapeModePiece const &piece = what->pieces[index];
				int32_t low = INT32_MAX, high = INT32_MIN;

				for (model::ShapePoint const &point : piece.shape.points)
				{
					low = point.x < low ? point.x : low;
					high = point.x > high ? point.x : high;
				}

				widest = (high > low && (int64_t)high - (int64_t)low > widest) ? (int64_t)high - (int64_t)low : widest;
			}

			for (size_t i = 0; i < group.second.size(); i++)
			{
				ShapeModePiece &piece = what->pieces[group.second[i]];

				piece.atPlace = (int)group.second.size();
				double const side = group.second.size() > 1 ? ((double)i - ((double)group.second.size() - 1.0) / 2.0) * (double)widest * 1.25 : 0.0;

				piece.spread[0] = (int32_t)(side < -1073741824.0 ? -1073741824.0 : (side > 1073741824.0 ? 1073741824.0 : side));
				piece.spread[1] = piece.spread[2] = 0;
			}
		}

		// one set of k pieces over again in order: piece i is piece i mod k, with its place
		size_t const n = what->pieces.size();

		for (size_t k = 1; k < n; k++)
		{
			if (n % k != 0)
			{
				continue;
			}

			bool again = true;

			for (size_t i = k; again && i < n; i++)
			{
				ShapeModePiece const &a = what->pieces[i], &b = what->pieces[i % k];

				again = a.meshHash == b.meshHash && a.place[0] == b.place[0] && a.place[1] == b.place[1] && a.place[2] == b.place[2];
			}

			if (again)
			{
				what->setSize = k;
				what->setRepeats = n / k;
				break;
			}
		}

		// the pieces and the shape in the file: their boxes overlap, or the file puts the pieces somewhere else (said, so it is not taken for a bug)
		if (n > 0 && !what->shape.points.empty())
		{
			double pieceLow[3] = { 1e300, 1e300, 1e300 }, pieceHigh[3] = { -1e300, -1e300, -1e300 }, shapeLow[3] = { 1e300, 1e300, 1e300 }, shapeHigh[3] = { -1e300, -1e300, -1e300 };

			for (ShapeModePiece const &piece : what->pieces)
			{
				for (model::ShapePoint const &point : piece.shape.points)
				{
					double const at[3] = { (double)point.x + piece.place[0], (double)point.y + piece.place[1], (double)point.z + piece.place[2] };

					for (int axis = 0; axis < 3; axis++)
					{
						pieceLow[axis] = at[axis] < pieceLow[axis] ? at[axis] : pieceLow[axis];
						pieceHigh[axis] = at[axis] > pieceHigh[axis] ? at[axis] : pieceHigh[axis];
					}
				}
			}

			for (model::ShapePoint const &point : what->shape.points)
			{
				double const at[3] = { (double)point.x, (double)point.y, (double)point.z };

				for (int axis = 0; axis < 3; axis++)
				{
					shapeLow[axis] = at[axis] < shapeLow[axis] ? at[axis] : shapeLow[axis];
					shapeHigh[axis] = at[axis] > shapeHigh[axis] ? at[axis] : shapeHigh[axis];
				}
			}

			for (int axis = 0; axis < 3; axis++)
			{
				what->piecesMissTheShape = what->piecesMissTheShape || pieceHigh[axis] < shapeLow[axis] || pieceLow[axis] > shapeHigh[axis];
			}
		}
	}

	bool ShapeMode_ReadShape(File_Chunk *level, OpenLevelFile const *store, uint8_t const *id, ShapeModeRead *out, std::string *words)
	{
		std::string never;

		if (!words)
		{
			words = &never;
		}

		if (!level || !store || !id || !out)
		{
			*words = "Shape Mode: no level is open";
			return false;
		}

		ShapeModeRead next;
		std::string why;
		ShapeEditResult const read = ShapeEdit_Read(level, store, id, &next.shape, &next.users, &why);

		if (read != ShapeEditResult::Done)
		{
			*words = "Shape Mode: " + (why.empty() ? std::string(ShapeEditWords(read)) : why);
			return false;
		}

		if (next.shape.polygons.size() > kShapeModeMostPolygons)
		{
			*words = "Shape Mode: the shape has " + std::to_string((unsigned long long)next.shape.polygons.size()) + " polygons, more than the " + std::to_string((unsigned long long)kShapeModeMostPolygons) + " it shows";
			return false;
		}

		if (next.shape.points.empty())
		{
			*words = "Shape Mode: the shape has no points";
			return false;
		}

		// the names of the first objects that use the shape, for the questions that say which objects a change reaches
		{
			Object_Chunk *const object = ObjectKey_FindOrFirst(level, id);
			Shape_Chunk *const owned = object ? object->get_assoc_shape() : nullptr;

			if (owned)
			{
				List<Object_Chunk *> users = owned->list_assoc_objs();

				for (LIF<Object_Chunk *> each(&users); !each.done() && next.userNames.size() < 8; each.next())
				{
					if (each() && each()->object_data.o_name)
					{
						next.userNames.push_back(std::string(each()->object_data.o_name, strnlen(each()->object_data.o_name, sizeof(each()->object_data.o_name))));
					}
				}
			}
		}

		// the middle and the size from the points themselves (the header's extents and radius are the file's word, not trusted)
		double low[3] = { 1e300, 1e300, 1e300 }, high[3] = { -1e300, -1e300, -1e300 };

		for (model::ShapePoint const &point : next.shape.points)
		{
			double const at[3] = { (double)point.x, (double)point.y, (double)point.z };

			for (int axis = 0; axis < 3; axis++)
			{
				if (at[axis] < low[axis]) { low[axis] = at[axis]; }
				if (at[axis] > high[axis]) { high[axis] = at[axis]; }
			}
		}

		double radius = 0.0;

		for (int axis = 0; axis < 3; axis++)
		{
			next.centre[axis] = (low[axis] + high[axis]) / 2.0;
		}

		for (model::ShapePoint const &point : next.shape.points)
		{
			double const dx = (double)point.x - next.centre[0], dy = (double)point.y - next.centre[1], dz = (double)point.z - next.centre[2];

			double const away = sqrt(dx * dx + dy * dy + dz * dz);

			if (away > radius) { radius = away; }
		}

		if (!(radius >= 1.0))
		{
			*words = "Shape Mode: the shape is a single point";
			return false;
		}

		next.radius = radius;

		std::string uvWhy;

		if (UvEdit_ReadAllPolygons(store, level, id, &next.uvs, &uvWhy) != UvEditResult::Done)
		{
			next.uvs.clear();   // drawn by the polygons' own kind alone
		}

		// the picture names by number: the shape's SHPTEXFN
		{
			Object_Chunk *const object = ObjectKey_FindOrFirst(level, id);
			Shape_Chunk *const owned = object ? object->get_assoc_shape() : nullptr;
			Chunk *const namesChunk = owned ? owned->lookup_single_child("SHPTEXFN") : nullptr;

			next.outsideShape = owned && owned->lookup_single_child("SHPEXTFL") != nullptr;

			// AN OUTSIDE SHAPE'S PICTURES (chunk_load.cpp setup_tex_conv_array): the shape that came from its own file holds that file's picture list (BMPLSTST) and its name (RIFFNAME) in its
			// SHPEXTFL; a polygon's picture number is an entry of THAT list, and the picture is "<file name>/<picture>" (or the picture alone when the entry is flagged IFF). The pieces take the
			// parent's numbers, so this list serves them too
			if (next.outsideShape)
			{
				Chunk_With_Children *const outside = dynamic_cast<Chunk_With_Children *>(owned->lookup_single_child("SHPEXTFL"));
				Chunk_With_BMPs *const list = outside ? dynamic_cast<Chunk_With_BMPs *>(outside->lookup_single_child("BMPLSTST")) : nullptr;
				RIF_Name_Chunk *const riffName = outside ? dynamic_cast<RIF_Name_Chunk *>(outside->lookup_single_child("RIFFNAME")) : nullptr;
				std::string const folder = riffName && riffName->rif_name ? riffName->rif_name : "";

				if (list)
				{
					for (LIF<BMP_Name> each(&list->bmps); !each.done(); each.next())
					{
						int const index = each().index;

						if (index < 0 || index >= 32768 || !each().filename || !*each().filename || (each().flags & ChunkBMPFlag_NotInPC))
						{
							continue;
						}

						if ((size_t)index >= next.names.size())
						{
							next.names.resize((size_t)index + 1);
						}

						next.names[(size_t)index] = ((each().flags & ChunkBMPFlag_IFF) || folder.empty()) ? std::string(each().filename) : folder + "/" + each().filename;
						next.outsideList = true;
					}
				}
			}
			Bytes namesBytes;

			// the shape's own list of picture names (SHPTEXFN) fills the numbers the outside list did not name
			std::vector<std::string> texfn;

			if (namesChunk && store->PayloadOf(namesChunk, &namesBytes) && !namesBytes.empty() && model::ReadTextureNames(namesBytes.data(), namesBytes.size(), &texfn) == model::UvModelResult::Ok)
			{
				if (texfn.size() > next.names.size())
				{
					next.names.resize(texfn.size());
				}

				for (size_t number = 0; number < texfn.size(); number++)
				{
					if (next.names[number].empty())
					{
						next.names[number] = texfn[number];
					}
				}
			}

			// a shape with no names of its own (or a number past them) is drawn by the level's list of pictures, BMPNAMES, by the number each picture was given there: the game takes a polygon's
			// picture number by that list too (chunk_load.cpp load_rif_bitmaps: tex_index_nos[bns().index])
			std::vector<Chunk *> lists;

			FindEnvironmentChildren(level, "BMPNAMES", &lists);

			for (Chunk *list : lists)
			{
				Chunk_With_BMPs *const bmps = dynamic_cast<Chunk_With_BMPs *>(list);

				if (!bmps)
				{
					continue;
				}

				for (LIF<BMP_Name> each(&bmps->bmps); !each.done(); each.next())
				{
					int const index = each().index;

					if (index >= 0 && index < 32768 && each().filename && *each().filename && !(each().flags & ChunkBMPFlag_NotInPC))
					{
						if ((size_t)index >= next.names.size())
						{
							next.names.resize((size_t)index + 1);
						}

						if (next.names[(size_t)index].empty() && !next.outsideList)
						{
							next.names[(size_t)index] = each().filename;
						}
					}
				}
			}
		}

		ReadPieces(level, store, id, &next);
		next.breaks = BreaksWords(level, id);
		ShapeMode_AnalysePieces(&next);

		// the shape as the slicer takes it: its texture lists put in the order their numbers give them (each from a polygon that uses it)
		{
			std::vector<model::UvList> lists;

			for (model::PolygonUv const &polygon : next.uvs)
			{
				if (polygon.textured && polygon.uvListNumber >= 0 && polygon.uvListNumber < 65536)
				{
					if ((size_t)polygon.uvListNumber >= lists.size())
					{
						model::UvList empty = {};

						lists.resize((size_t)polygon.uvListNumber + 1, empty);
					}

					lists[(size_t)polygon.uvListNumber] = polygon.uv;
				}
			}

			next.meshOk = model::PieceMeshFromShape(next.shape, lists, &next.mesh, &next.meshWhy);
		}

		*out = std::move(next);
		return true;
	}
}
