// shape_pieces_chunks.cpp: the pieces as a level's chunks (shape_pieces_chunks.h says what and why). Written 2026-12-18 for AVP_OpenInteng.
// AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".

#include "shape_pieces_chunks.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include <string>

#include "real_numbers.h"   // IsRealNumber, by the bits: the editor is built with /fp:fast, which may take isfinite as always true
#include "shape_maths.h"    // RecalculateNormalsAndExtents, ShapeRadiusOf: inteng's own normals, box and radius
#include "shape_model.h"    // the writers of points, polygons and normals
#include "uv_model.h"       // EngineTypeIsTextured, kMostTexel, ReadUvLists (the lists made are read back by it)

namespace model
{
	namespace
	{
		size_t const kPieceHeadingBytes = 12;       // a chunk's heading: its 8-letter name, then its size, which counts the heading too
		size_t const kMostPieceChunkBytes = 0x7fffffff;
		int32_t const kMostPicture = 0x7fff;        // a textured polygon's colour word holds its picture in its low 15 bits
		int32_t const kMostListNumber = 0x7fff;     // ... and its list in its top 16, read as a signed number (chunk_shape.cpp most_list_number)

		bool PieceFail(std::string *why, std::string const &words)
		{
			if (why)
			{
				*why = words;
			}

			return false;
		}

		void PieceAddInt(std::vector<char> *bytes, int32_t value)
		{
			char raw[sizeof(value)];

			memcpy(raw, &value, sizeof(value));
			bytes->insert(bytes->end(), raw, raw + sizeof(raw));
		}

		void PieceAddFloat(std::vector<char> *bytes, float value)
		{
			char raw[sizeof(value)];

			memcpy(raw, &value, sizeof(value));
			bytes->insert(bytes->end(), raw, raw + sizeof(raw));
		}

		// A whole chunk of that name around `payload`, added to the end of `out`. False when it would be bigger than its size word can say.
		bool PieceAddChunk(std::vector<char> *out, char const *name, std::vector<char> const &payload)
		{
			if (payload.size() > kMostPieceChunkBytes - kPieceHeadingBytes)
			{
				return false;
			}

			out->insert(out->end(), name, name + 8);
			PieceAddInt(out, (int32_t)(payload.size() + kPieceHeadingBytes));
			out->insert(out->end(), payload.begin(), payload.end());
			return true;
		}

		bool PieceAddChunk(std::vector<char> *out, char const *name, std::vector<uint8_t> const &payload)
		{
			return PieceAddChunk(out, name, std::vector<char>(payload.begin(), payload.end()));
		}

		bool PiecePlaceFits(int32_t x, int32_t y, int32_t z)
		{
			return x >= -kFarthestPiecePlace && x <= kFarthestPiecePlace && y >= -kFarthestPiecePlace && y <= kFarthestPiecePlace && z >= -kFarthestPiecePlace &&
				z <= kFarthestPiecePlace;
		}

		bool PieceTexelFits(float value)
		{
			// a real number by its bits first: under /fp:fast a NaN may compare either way
			return IsRealNumber(value) && value >= -kMostTexel && value <= kMostTexel;
		}

		// One piece's SUBSHAPE, whole, added to `out`. `which` names the piece in the words (1 for the first).
		bool OnePieceChunk(ShapePiece const &piece, size_t which, std::vector<char> *out, std::string *why)
		{
			std::string const named = "piece " + std::to_string(which);
			PieceMesh const &mesh = piece.mesh;

			if (mesh.polygons.empty() || mesh.points.empty())
			{
				return PieceFail(why, named + " has no polygon");
			}

			if (mesh.points.size() > (size_t)kMostPiecePoints || mesh.polygons.size() > (size_t)kMostPiecePolygons)
			{
				return PieceFail(why, named + " has more points or polygons than the game takes for one shape (" + std::to_string(kMostPiecePoints) + ", " +
					std::to_string(kMostPiecePolygons) + ")");
			}

			if (!PiecePlaceFits(piece.place.x, piece.place.y, piece.place.z))
			{
				return PieceFail(why, named + " starts farther from the middle than the game takes (2^24 mm)");
			}

			if (abs(piece.place.x) < kPlaceSafeAtEveryScale && abs(piece.place.y) < kPlaceSafeAtEveryScale && abs(piece.place.z) < kPlaceSafeAtEveryScale)
			{
				return PieceFail(why, named + "'s place is within " + std::to_string(kPlaceSafeAtEveryScale) + " mm of the shape's middle along every axis: at a " +
					"level's smallest scale the game takes it as no place at all and throws the piece from a random place");
			}

			ShapeModel shape = {};
			std::vector<char> lists;
			int32_t listCount = 0;

			shape.points.reserve(mesh.points.size());

			for (PiecePoint const &point : mesh.points)
			{
				if (!PiecePlaceFits(point.x, point.y, point.z))
				{
					return PieceFail(why, named + " has a point farther from its middle than the game takes (2^24 mm)");
				}

				ShapePoint const made = { point.x, point.y, point.z };

				shape.points.push_back(made);
			}

			for (size_t i = 0; i < mesh.polygons.size(); i++)
			{
				PiecePolygon const &polygon = mesh.polygons[i];
				std::string const polygonNamed = named + "'s polygon " + std::to_string(i + 1);

				if (polygon.cornerCount < 3 || polygon.cornerCount > 4)
				{
					return PieceFail(why, polygonNamed + " doesn't have 3 or 4 corners");
				}

				ShapePolygon made = {};

				made.engineType = polygon.engineType;
				made.normalIndex = (int32_t)i;   // each polygon its own normal, as all of the game's own polygons (chunk_shape.cpp)
				made.flags = polygon.flags;
				made.cornerCount = polygon.cornerCount;

				for (int c = 0; c < 5; c++)
				{
					made.corners[c] = -1;
				}

				for (int c = 0; c < polygon.cornerCount; c++)
				{
					int32_t const point = polygon.corners[c].point;

					if (point < 0 || (size_t)point >= mesh.points.size())
					{
						return PieceFail(why, polygonNamed + " has a corner that isn't one of the piece's points");
					}

					made.corners[c] = point;
				}

				if (EngineTypeIsTextured(polygon.engineType))
				{
					if (polygon.picture < 0 || polygon.picture > kMostPicture)
					{
						return PieceFail(why, polygonNamed + " is of a textured kind but has no picture (or one past 32767)");
					}

					if (listCount > kMostListNumber)
					{
						return PieceFail(why, named + " has more textured polygons than a colour word can number (32768)");
					}

					PieceAddInt(&lists, polygon.cornerCount);

					for (int c = 0; c < polygon.cornerCount; c++)
					{
						if (!PieceTexelFits(polygon.corners[c].u) || !PieceTexelFits(polygon.corners[c].v))
						{
							return PieceFail(why, polygonNamed + " has a texture place that isn't a real number, or lies too far from its picture");
						}

						PieceAddFloat(&lists, polygon.corners[c].u);
						PieceAddFloat(&lists, polygon.corners[c].v);
					}

					// the list's number in the top 16 bits, the picture in the low 15; bit 15 stays clear (the game's loader refuses it, chunk_shape.cpp)
					made.colour = (int32_t)(((uint32_t)listCount << 16) | (uint32_t)polygon.picture);
					listCount++;
				}
				else
				{
					if (polygon.picture != -1)
					{
						return PieceFail(why, polygonNamed + " has a picture but is of a kind that isn't textured");
					}

					made.colour = polygon.colour;
				}

				shape.polygons.push_back(made);
			}

			// inteng's own normals and box (shape_maths.h); the radius is the farthest point from the piece's origin, which is its centre
			if (RecalculateNormalsAndExtents(&shape) != ShapeMathsResult::Ok)
			{
				return PieceFail(why, named + "'s normals couldn't be worked out from its points");
			}

			float const radius = ShapeRadiusOf(shape.points);

			if (!IsRealNumber(radius) || radius < 0.0f || radius > (float)kFarthestPiecePlace)
			{
				return PieceFail(why, named + " is bigger than the game takes (its radius is past 2^24 mm)");
			}

			std::vector<uint8_t> pointBytes(shape.points.size() * kShapePointBytes);
			std::vector<uint8_t> polygonBytes(shape.polygons.size() * kShapePolygonBytes);
			std::vector<uint8_t> pointNormalBytes(shape.pointNormals.size() * kShapeNormalBytes);
			std::vector<uint8_t> polygonNormalBytes(shape.polygonNormals.size() * kShapeNormalBytes);

			if (shape.pointNormals.size() != shape.points.size() || shape.polygonNormals.size() != shape.polygons.size() ||
				WriteShapePoints(shape, &pointBytes) != ShapeModelResult::Ok || WriteShapePolygons(shape, &polygonBytes) != ShapeModelResult::Ok ||
				WriteShapeNormals(shape.pointNormals, &pointNormalBytes) != ShapeModelResult::Ok ||
				WriteShapeNormals(shape.polygonNormals, &polygonNormalBytes) != ShapeModelResult::Ok)
			{
				return PieceFail(why, named + "'s points, polygons or normals couldn't be written");
			}

			// SHPUVCRD: the count, then the lists; read back by the editor's own checked reader, which holds them to the game's rules
			std::vector<char> listsChunk;

			PieceAddInt(&listsChunk, listCount);
			listsChunk.insert(listsChunk.end(), lists.begin(), lists.end());

			std::vector<UvList> readBack;

			if (ReadUvLists((uint8_t const *)listsChunk.data(), listsChunk.size(), &readBack) != UvModelResult::Ok || readBack.size() != (size_t)listCount)
			{
				return PieceFail(why, named + "'s texture lists don't read back as the game's");
			}

			// SUBSHPHD: flags 0 and number -1, as every stock piece; the counts; the radius; the box
			std::vector<char> header;

			PieceAddInt(&header, 0);
			PieceAddInt(&header, -1);
			PieceAddInt(&header, (int32_t)shape.points.size());
			PieceAddInt(&header, (int32_t)shape.polygons.size());
			PieceAddFloat(&header, radius);
			PieceAddInt(&header, shape.extents.maxX);
			PieceAddInt(&header, shape.extents.minX);
			PieceAddInt(&header, shape.extents.maxY);
			PieceAddInt(&header, shape.extents.minY);
			PieceAddInt(&header, shape.extents.maxZ);
			PieceAddInt(&header, shape.extents.minZ);

			// FRAGDATA: how many of it a break throws, then 3 zeros; FRAGLOCN: where it starts, then 4 zeros
			std::vector<char> count;

			PieceAddInt(&count, piece.count);
			PieceAddInt(&count, 0);
			PieceAddInt(&count, 0);
			PieceAddInt(&count, 0);

			std::vector<char> place;

			PieceAddInt(&place, piece.place.x);
			PieceAddInt(&place, piece.place.y);
			PieceAddInt(&place, piece.place.z);

			for (int pad = 0; pad < 4; pad++)
			{
				PieceAddInt(&place, 0);
			}

			std::vector<char> inside;

			if (!PieceAddChunk(&inside, "SUBSHPHD", header) || !PieceAddChunk(&inside, "SHPRAWVT", pointBytes) || !PieceAddChunk(&inside, "SHPVNORM", pointNormalBytes) ||
				!PieceAddChunk(&inside, "SHPPNORM", polygonNormalBytes) || !PieceAddChunk(&inside, "SHPPOLYS", polygonBytes) ||
				!PieceAddChunk(&inside, "SHPUVCRD", listsChunk) || !PieceAddChunk(&inside, "FRAGDATA", count) || !PieceAddChunk(&inside, "FRAGLOCN", place) ||
				!PieceAddChunk(out, "SUBSHAPE", inside))
			{
				return PieceFail(why, named + " is too big for a chunk");
			}

			return true;
		}
	}

	bool PiecesAsChunks(SliceResult const &result, std::vector<char> *chunks, std::string *why)
	{
		if (!chunks)
		{
			return PieceFail(why, "nothing to write the pieces into");
		}

		if (!result.refused.empty())
		{
			return PieceFail(why, "the slicer gave no pieces: " + result.refused);
		}

		if (result.pieces.empty())
		{
			return PieceFail(why, "there are no pieces");
		}

		// one break throws each piece as many times as its count: all of them together are held to the game's most (chunk_shape.cpp SHPFRAGS)
		long long thrown = 0;

		for (ShapePiece const &piece : result.pieces)
		{
			if (piece.count < 1 || piece.count > kMostPieces)
			{
				return PieceFail(why, "a piece is thrown " + std::to_string(piece.count) + " times; the game takes 1 to " + std::to_string(kMostPieces));
			}

			thrown += piece.count;
		}

		if (thrown > kMostPieces)
		{
			return PieceFail(why, "one break would throw " + std::to_string(thrown) + " pieces; the game takes at most " + std::to_string(kMostPieces));
		}

		std::vector<char> made;

		for (size_t i = 0; i < result.pieces.size(); i++)
		{
			if (!OnePieceChunk(result.pieces[i], i + 1, &made, why))
			{
				return false;
			}
		}

		chunks->swap(made);
		return true;
	}
}
