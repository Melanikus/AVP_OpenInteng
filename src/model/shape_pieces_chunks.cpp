// shape_pieces_chunks.cpp: the pieces as a level's chunks (shape_pieces_chunks.h says what and why). Written 2026-12-18 for AVP_OpenInteng.
// AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".

#include "shape_pieces_chunks.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include <algorithm>
#include <cmath>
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

		// THE MERGE DATA (SHPMRGDT): A RULE OF OURS (2026-12-18), not the game's, made to be read by the game's loader.
		// The loader puts each pair it's given together as one four-cornered polygon before the game sees the piece (merge_polygons_in_chunkshape,
		// chunk_load.cpp), and only when: both are triangles that share two corners (the loader's own check refuses the level otherwise,
		// merge_data_is_valid, chunk_shape.cpp); they're of the same kind, flags and look (the same picture and the same texture place at the two
		// shared corners, or the same colour: tex_merge_polys, merge_polys); and the other triangle's own corner lies within 1 mm of the first's
		// plane. Every stock piece has merge data, and its 44,169 pairs all share an edge and look alike, but 3,088 aren't that flat (the loader
		// leaves them as two triangles) and 48 would make a polygon that isn't convex, which the loader doesn't check (measured 2026-12-18).
		// So here a pair is made only where the loader will put it together, and where the polygon made is convex:
		// - the two triangles share an edge, the second running along it the other way (the way a closed shell's do), so the loader's polygon is the
		//   first triangle with the second's own corner set between the shared two, turning the same way;
		// - that corner lies within half a millimetre of the first triangle's plane, measured along the axis the plane faces most (never farther
		//   from the plane than that), half the loader's 1 mm so its own fractions can't tip it;
		// - the polygon made is convex, every corner turning the same way as the first triangle, none straight;
		// - all of it in whole numbers (64 bits), so every build pairs the same triangles: the two triangles' corners lie within kMostPairSpan of the
		//   first one's first corner along every axis, else they're not paired (the widest stock piece is 3,903 mm along an axis);
		// - never a piece's only two polygons: a piece the loader leaves with one polygon is thrown as glass (no collisions, bh_debris.cpp), so the
		//   game's glass is the slicer's own one-polygon pieces and nothing else. Stock pairs 35 of its 40 two-triangle pieces, which the game then
		//   throws as glass; a slicer piece of two triangles stays two polygons.
		// Each triangle in the piece's order is paired with the first triangle after it that passes (by the shared edge, first from its first corner),
		// so the same piece always gets the same pairs.
		int64_t const kMostPairSpan = (int64_t)1 << 19;   // 524 m: keeps the products below within 64 bits (2^60 at most)

		bool PairSpanFits(ShapePoint const &from, ShapePoint const &to)
		{
			return llabs((int64_t)to.x - from.x) < kMostPairSpan && llabs((int64_t)to.y - from.y) < kMostPairSpan && llabs((int64_t)to.z - from.z) < kMostPairSpan;
		}

		int64_t PairAxis(ShapePoint const &point, int axis)
		{
			return axis == 0 ? point.x : axis == 1 ? point.y : point.z;
		}

		// The loader's polygon of triangle (a, b, c) and the other's own corner `extra`, set after corner `edge` of the triangle (the shared edge runs
		// from it to the next): flat to within half a millimetre and convex, turning the way the triangle turns. Whole numbers only.
		bool MergedPolygonIsFlatAndConvex(ShapePoint const triangle[3], int edge, ShapePoint const &extra)
		{
			ShapePoint const &a = triangle[0];

			if (!PairSpanFits(a, triangle[1]) || !PairSpanFits(a, triangle[2]) || !PairSpanFits(a, extra))
			{
				return false;
			}

			// the triangle's normal, not made one long: each part below 2^39
			int64_t const e1[3] = { (int64_t)triangle[1].x - a.x, (int64_t)triangle[1].y - a.y, (int64_t)triangle[1].z - a.z };
			int64_t const e2[3] = { (int64_t)triangle[2].x - a.x, (int64_t)triangle[2].y - a.y, (int64_t)triangle[2].z - a.z };
			int64_t const normal[3] = { e1[1] * e2[2] - e1[2] * e2[1], e1[2] * e2[0] - e1[0] * e2[2], e1[0] * e2[1] - e1[1] * e2[0] };
			int facing = 0;

			for (int axis = 1; axis < 3; axis++)
			{
				if (llabs(normal[axis]) > llabs(normal[facing]))
				{
					facing = axis;
				}
			}

			if (normal[facing] == 0)
			{
				return false;   // a triangle with no area faces nowhere
			}

			// how far the extra corner stands off the plane, times the normal's part along the axis it faces most: below 2^60. Half a millimetre
			// along that axis is at most half a millimetre from the plane.
			int64_t const off = normal[0] * ((int64_t)extra.x - a.x) + normal[1] * ((int64_t)extra.y - a.y) + normal[2] * ((int64_t)extra.z - a.z);

			if (2 * llabs(off) >= llabs(normal[facing]))
			{
				return false;
			}

			// convex: seen along that axis, every corner turns the way the triangle does (its turn there is the normal's part along it)
			ShapePoint const polygon[4] = { triangle[0], edge == 0 ? extra : triangle[1], edge == 0 ? triangle[1] : edge == 1 ? extra : triangle[2],
				edge == 2 ? extra : triangle[2] };
			int const across = (facing + 1) % 3;
			int const up = (facing + 2) % 3;

			for (int k = 0; k < 4; k++)
			{
				ShapePoint const &p0 = polygon[k];
				ShapePoint const &p1 = polygon[(k + 1) % 4];
				ShapePoint const &p2 = polygon[(k + 2) % 4];
				int64_t const turn = (PairAxis(p1, across) - PairAxis(p0, across)) * (PairAxis(p2, up) - PairAxis(p1, up)) -
					(PairAxis(p1, up) - PairAxis(p0, up)) * (PairAxis(p2, across) - PairAxis(p1, across));

				if (turn == 0 || (turn > 0) != (normal[facing] > 0))
				{
					return false;
				}
			}

			return true;
		}

		bool TriangleCornersDiffer(ShapePolygon const &polygon)
		{
			return polygon.corners[0] != polygon.corners[1] && polygon.corners[1] != polygon.corners[2] && polygon.corners[0] != polygon.corners[2];
		}

		// Triangle `first` and triangle `second`, which runs along `first`'s edge from corner `edge` the other way: whether the loader puts them
		// together (above) and the polygon made is flat and convex
		bool TrianglesPair(ShapeModel const &shape, PieceMesh const &mesh, size_t first, size_t second, int edge)
		{
			ShapePolygon const &one = shape.polygons[first];
			ShapePolygon const &other = shape.polygons[second];

			if (!TriangleCornersDiffer(one) || !TriangleCornersDiffer(other) || one.engineType != other.engineType || one.flags != other.flags)
			{
				return false;
			}

			int32_t const from = one.corners[edge];
			int32_t const to = one.corners[(edge + 1) % 3];
			int32_t extra = -1;

			for (int c = 0; c < 3; c++)
			{
				if (other.corners[c] != from && other.corners[c] != to)
				{
					extra = other.corners[c];
				}
			}

			// the other's own corner is none of the first's: else they'd share three corners, and the loader's check refuses the level
			if (extra < 0 || extra == one.corners[0] || extra == one.corners[1] || extra == one.corners[2])
			{
				return false;
			}

			if (EngineTypeIsTextured(one.engineType))
			{
				PiecePolygon const &oneLook = mesh.polygons[first];
				PiecePolygon const &otherLook = mesh.polygons[second];

				if (oneLook.picture != otherLook.picture)
				{
					return false;
				}

				for (int c = 0; c < 3; c++)
				{
					for (int o = 0; o < 3; o++)
					{
						if (oneLook.corners[c].point == otherLook.corners[o].point &&
							(oneLook.corners[c].u != otherLook.corners[o].u || oneLook.corners[c].v != otherLook.corners[o].v))
						{
							return false;
						}
					}
				}
			}
			else if (one.colour != other.colour)
			{
				return false;
			}

			ShapePoint const triangle[3] = { shape.points[one.corners[0]], shape.points[one.corners[1]], shape.points[one.corners[2]] };

			return MergedPolygonIsFlatAndConvex(triangle, edge, shape.points[extra]);
		}

		// Each polygon's partner, or -1, by the rule above
		std::vector<int32_t> PiecePartners(ShapeModel const &shape, PieceMesh const &mesh)
		{
			size_t const count = shape.polygons.size();
			std::vector<int32_t> partner(count, -1);

			if (count <= 2)
			{
				return partner;   // a piece's only two polygons are never paired (above)
			}

			// every triangle's edges, each running from one corner to the next, sorted so the one running the other way is found
			struct Edge
			{
				int32_t from, to;
				size_t polygon;
				bool operator<(Edge const &other) const
				{
					return from != other.from ? from < other.from : to != other.to ? to < other.to : polygon < other.polygon;
				}
			};

			std::vector<Edge> edges;

			for (size_t i = 0; i < count; i++)
			{
				if (shape.polygons[i].cornerCount == 3)
				{
					for (int c = 0; c < 3; c++)
					{
						edges.push_back({ shape.polygons[i].corners[c], shape.polygons[i].corners[(c + 1) % 3], i });
					}
				}
			}

			std::sort(edges.begin(), edges.end());

			for (size_t i = 0; i < count; i++)
			{
				if (shape.polygons[i].cornerCount != 3 || partner[i] != -1)
				{
					continue;
				}

				for (int c = 0; c < 3 && partner[i] == -1; c++)
				{
					Edge const back = { shape.polygons[i].corners[(c + 1) % 3], shape.polygons[i].corners[c], 0 };

					for (auto at = std::lower_bound(edges.begin(), edges.end(), back); at != edges.end() && at->from == back.from && at->to == back.to; ++at)
					{
						if (at->polygon > i && partner[at->polygon] == -1 && TrianglesPair(shape, mesh, i, at->polygon, c))
						{
							partner[i] = (int32_t)at->polygon;
							partner[at->polygon] = (int32_t)i;
							break;
						}
					}
				}
			}

			return partner;
		}

		// THE NAME (SHPFNAME), OURS (2026-12-18): the stock pieces' names are "<piece><number>@<the file they came from>" ("Object01@hangargrllfrg",
		// "frag-13@PBstfrag"); these are "piece<number>@autofrag", numbered from 01 in the order written, the end the auto-frag spec's name for
		// what made them. The game keeps no piece's name (only a skin's is looked up, chunk_load.cpp), so it's for the people who open the level.
		// The name, then a zero, then zeros to a whole number of 4 bytes, as the stock names are.
		std::vector<char> PieceName(size_t which)
		{
			std::string const number = std::to_string(which);
			std::string const name = "piece" + std::string(number.size() < 2 ? 2 - number.size() : 0, '0') + number + "@autofrag";
			std::vector<char> bytes(name.begin(), name.end());

			do
			{
				bytes.push_back(0);
			} while (bytes.size() % 4 != 0);

			return bytes;
		}

		// a whole number halved, rounded down (toward minus): -3 gives -2
		int64_t HalfDown(int64_t value)
		{
			return (value - (((value % 2) + 2) % 2)) / 2;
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

			// SHPCENTR, as 7,409 of the 8,691 stock pieces that have one: the middle of the box (each half rounded down), then the distance from it to
			// the farthest point (7,967 of them). The game reads it and never uses it (chunk_shape.cpp). In whole numbers up to the last step: the
			// float is the smallest one whose square is at least the farthest point's squared distance, so every build writes the same bytes.
			int64_t const middle[3] = { HalfDown((int64_t)shape.extents.maxX + shape.extents.minX), HalfDown((int64_t)shape.extents.maxY + shape.extents.minY),
				HalfDown((int64_t)shape.extents.maxZ + shape.extents.minZ) };
			int64_t farthest = 0;

			for (ShapePoint const &point : shape.points)
			{
				int64_t const dx = point.x - middle[0];
				int64_t const dy = point.y - middle[1];
				int64_t const dz = point.z - middle[2];

				farthest = std::max(farthest, dx * dx + dy * dy + dz * dz);   // each below 2^50: exact, and so is the double it becomes
			}

			float reach = (float)std::sqrt((double)farthest);

			while ((double)reach * (double)reach < (double)farthest)
			{
				reach = std::nextafter(reach, 3.0e38f);
			}

			while (reach > 0.0f && (double)std::nextafter(reach, 0.0f) * (double)std::nextafter(reach, 0.0f) >= (double)farthest)
			{
				reach = std::nextafter(reach, 0.0f);
			}

			if (!IsRealNumber(reach) || reach > (float)kFarthestPiecePlace)
			{
				return PieceFail(why, named + " is bigger than the game takes (its reach from the middle of its box is past 2^24 mm)");
			}

			std::vector<char> centre;

			PieceAddInt(&centre, (int32_t)middle[0]);
			PieceAddInt(&centre, (int32_t)middle[1]);
			PieceAddInt(&centre, (int32_t)middle[2]);
			PieceAddFloat(&centre, reach);

			// SHPMRGDT: each polygon's partner, or -1 (PiecePartners, above)
			std::vector<char> merging;

			for (int32_t partner : PiecePartners(shape, mesh))
			{
				PieceAddInt(&merging, partner);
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

			// in the stock pieces' most common order (6,966 of 11,163)
			if (!PieceAddChunk(&inside, "SUBSHPHD", header) || !PieceAddChunk(&inside, "SHPMRGDT", merging) || !PieceAddChunk(&inside, "SHPFNAME", PieceName(which)) ||
				!PieceAddChunk(&inside, "FRAGDATA", count) || !PieceAddChunk(&inside, "FRAGLOCN", place) || !PieceAddChunk(&inside, "SHPRAWVT", pointBytes) ||
				!PieceAddChunk(&inside, "SHPVNORM", pointNormalBytes) || !PieceAddChunk(&inside, "SHPPNORM", polygonNormalBytes) ||
				!PieceAddChunk(&inside, "SHPPOLYS", polygonBytes) || !PieceAddChunk(&inside, "SHPUVCRD", listsChunk) || !PieceAddChunk(&inside, "SHPCENTR", centre) ||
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
