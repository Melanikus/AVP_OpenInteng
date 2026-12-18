// shape_slicer.cpp: breaks a shape into pieces with straight cuts (shape_slicer.h says what and why). Written 2026-12-18 for AVP_OpenInteng.
// AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".

#include "shape_slicer.h"

#include <math.h>
#include <stdint.h>
#include <stdlib.h>

#include <algorithm>
#include <array>
#include <map>
#include <set>
#include <tuple>
#include <utility>

#include "real_numbers.h"   // IsRealNumber, by the bits: the editor is built with /fp:fast, which may take isfinite as always true
#include "shape_hull.h"

namespace model
{
	namespace
	{
		// The farthest a plane's d may be: a point within the farthest place, times plane numbers within kMostPlaneNumber, sums to at most this.
		// A plane past it misses every point, and keeping d within it keeps every sum below, and every product with a point's difference, in 64 bits.
		int64_t const kFarthestPlaneD = 3LL * kMostPlaneNumber * kFarthestPiecePlace;

		// How many planes are tried for one cut before the slicer gives up, and how many cuts it makes at most
		int const kPlanesTriedForOneCut = 64;

		// Above these the slicer warns (never refuses): the auto-frag spec's marks for one piece and for all of a break's pieces, set by the most
		// a stock piece has (60)
		int const kPiecePolygonsLikeStock = 60;
		int const kAllPiecePolygonsLikeStock = 1200;
		int const kMostCuts = 2 * kMostPieces;

		// The work one slice has left (shape_slicer.h, kMostSlicerWork): each loop that grows with the shape spends a step a turn, and gives up
		// once none are left. Once it has run out, every later spend fails too, so a caller only has to look at left once its step is done.
		struct Work
		{
			int64_t left;

			bool Spend(int64_t steps)
			{
				left -= steps;
				return left >= 0;
			}
		};

		std::string const kTooMuchWork = "it would take more work than one slice may do";

		std::string SlicerNumber(long long value)
		{
			return std::to_string(value);
		}

		bool SlicerPlaceIsInRange(PiecePoint const &point)
		{
			return point.x >= -kFarthestPiecePlace && point.x <= kFarthestPiecePlace && point.y >= -kFarthestPiecePlace && point.y <= kFarthestPiecePlace &&
				point.z >= -kFarthestPiecePlace && point.z <= kFarthestPiecePlace;
		}

		// Every number of the mesh checked before anything is worked out from it (Tao 3: a shape comes from a level file)
		// gameCounts: no more points and polygons than one piece of the game may have (a cell the slicer cuts may have more; its work is bounded)
		bool MeshIsGood(PieceMesh const &mesh, std::string *why, bool gameCounts = true)
		{
			if (mesh.points.empty() || mesh.polygons.empty())
			{
				*why = "the shape has no points or no polygons";
				return false;
			}

			if (gameCounts && (mesh.points.size() > (size_t)kMostPiecePoints || mesh.polygons.size() > (size_t)kMostPiecePolygons))
			{
				*why = "the shape has " + SlicerNumber((long long)mesh.points.size()) + " points and " + SlicerNumber((long long)mesh.polygons.size()) +
					" polygons; a shape may have at most " + SlicerNumber(kMostPiecePoints) + " and " + SlicerNumber(kMostPiecePolygons);
				return false;
			}

			for (size_t i = 0; i < mesh.points.size(); i++)
			{
				if (!SlicerPlaceIsInRange(mesh.points[i]))
				{
					*why = "point " + SlicerNumber((long long)i) + " is farther out than the game's farthest place";
					return false;
				}
			}

			for (size_t i = 0; i < mesh.polygons.size(); i++)
			{
				PiecePolygon const &polygon = mesh.polygons[i];

				if (polygon.cornerCount < 3 || polygon.cornerCount > 4)
				{
					*why = "polygon " + SlicerNumber((long long)i) + " has " + SlicerNumber(polygon.cornerCount) + " corners; the game's have 3 or 4";
					return false;
				}

				for (int c = 0; c < polygon.cornerCount; c++)
				{
					PieceCorner const &corner = polygon.corners[c];

					if (corner.point < 0 || corner.point >= (int32_t)mesh.points.size())
					{
						*why = "polygon " + SlicerNumber((long long)i) + " has a corner that isn't one of the shape's points";
						return false;
					}

					if (!IsRealNumber(corner.u) || !IsRealNumber(corner.v) || fabsf(corner.u) > kMostTexel || fabsf(corner.v) > kMostTexel)
					{
						*why = "polygon " + SlicerNumber((long long)i) + " has a texture place that isn't a number, or is beyond the game's furthest";
						return false;
					}
				}
			}

			return true;
		}

		int64_t SlicerSide(SlicePlane const &plane, PiecePoint const &point)
		{
			return (int64_t)plane.nx * point.x + (int64_t)plane.ny * point.y + (int64_t)plane.nz * point.z - plane.d;
		}

		int SignOf(int64_t value)
		{
			return value > 0 ? 1 : (value < 0 ? -1 : 0);
		}

		// num / den, rounded to the nearest whole number, a half away from 0. den is never 0 here.
		int64_t RoundedQuotient(int64_t num, int64_t den)
		{
			int64_t quotient = num / den;
			int64_t const remainder = num % den;
			int64_t const twice = remainder < 0 ? -2 * remainder : 2 * remainder;
			int64_t const whole = den < 0 ? -den : den;

			if (twice >= whole)
			{
				quotient += (SignOf(num) * SignOf(den));
			}

			return quotient;
		}

		bool SlicerSamePlace(PiecePoint const &a, PiecePoint const &b)
		{
			return a.x == b.x && a.y == b.y && a.z == b.z;
		}

		// Every edge is used once each way: closed, and every face wound alike
		bool ClosedAndWoundAlike(std::vector<PiecePolygon> const &polygons)
		{
			std::map<std::pair<int32_t, int32_t>, int> edges;

			for (PiecePolygon const &polygon : polygons)
			{
				for (int i = 0; i < polygon.cornerCount; i++)
				{
					edges[std::make_pair(polygon.corners[i].point, polygon.corners[(i + 1) % polygon.cornerCount].point)]++;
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

		// The points a cut works with: the mesh's own, then the ones it makes, each with its side of the plane (0 for one it makes: on the plane)
		struct CutPoints
		{
			std::vector<PiecePoint> points;
			std::vector<int64_t> sides;
			std::map<std::pair<int32_t, int32_t>, int32_t> made;   // an edge's two ends, lower first -> the point made on it
			std::map<std::tuple<int32_t, int32_t, int32_t>, int32_t> onPlaneAt;   // a place on the plane -> the first point there
			bool landedOnAnEnd = false;                            // a point made was rounded onto one of its edge's ends
		};

		// The point where the plane crosses the edge from a to b (one end in front, the other behind), made once for the edge whichever way it's
		// asked for: worked out from the lower-numbered end, so every polygon on the edge gets the same whole millimetres.
		int32_t PointOnEdge(CutPoints *cut, int32_t a, int32_t b)
		{
			int32_t const low = std::min(a, b);
			int32_t const high = std::max(a, b);
			auto const found = cut->made.find(std::make_pair(low, high));

			if (found != cut->made.end())
			{
				return found->second;
			}

			PiecePoint const from = cut->points[low];
			PiecePoint const to = cut->points[high];
			int64_t const sideFrom = cut->sides[low];
			int64_t const sideTo = cut->sides[high];
			int64_t const across = sideFrom - sideTo;   // never 0: the two ends are on opposite sides
			PiecePoint made;
			made.x = (int32_t)(from.x + RoundedQuotient((int64_t)(to.x - from.x) * sideFrom, across));
			made.y = (int32_t)(from.y + RoundedQuotient((int64_t)(to.y - from.y) * sideFrom, across));
			made.z = (int32_t)(from.z + RoundedQuotient((int64_t)(to.z - from.z) * sideFrom, across));

			if (SlicerSamePlace(made, from) || SlicerSamePlace(made, to))
			{
				cut->landedOnAnEnd = true;
			}

			// Two edges that cross the plane within a millimetre of each other (both leaving one corner just off the plane) give the same whole
			// millimetres: that place is one point, not two. Two points at one place would leave the sliver of face between them with no area,
			// so it is dropped, and the cut's loop would stop at one of them and go on from the other, never closed.
			std::tuple<int32_t, int32_t, int32_t> const place = std::make_tuple(made.x, made.y, made.z);
			auto const there = cut->onPlaneAt.find(place);

			if (there != cut->onPlaneAt.end())
			{
				cut->made[std::make_pair(low, high)] = there->second;
				return there->second;
			}

			int32_t const number = (int32_t)cut->points.size();
			cut->points.push_back(made);
			cut->sides.push_back(0);
			cut->made[std::make_pair(low, high)] = number;
			cut->onPlaneAt[place] = number;
			return number;
		}

		// A texture place along the edge from corner a to corner b of one polygon, at the same fraction the point was made at (from the lower end)
		void PlaceOnEdge(CutPoints const &cut, PieceCorner const &a, PieceCorner const &b, float *u, float *v)
		{
			PieceCorner const &from = a.point < b.point ? a : b;
			PieceCorner const &to = a.point < b.point ? b : a;
			double const sideFrom = (double)cut.sides[from.point];
			double const sideTo = (double)cut.sides[to.point];
			double const along = sideFrom / (sideFrom - sideTo);
			*u = (float)(from.u + (to.u - from.u) * along);
			*v = (float)(from.v + (to.v - from.v) * along);
		}

		// One corner of a side's list as it is made, and whether the polygon's edge just before it went through the other side (then that edge is the cut)
		struct ListCorner
		{
			PieceCorner corner;
			bool afterOtherSide;
		};

		int64_t Cross2(int64_t ax, int64_t ay, int64_t bx, int64_t by, int64_t cx, int64_t cy)
		{
			return (bx - ax) * (cy - by) - (by - ay) * (cx - bx);
		}

		// Twice a polygon's area along each axis is 0: its corners are all on one line, so it shows nothing
		bool HasNoArea(std::vector<PiecePoint> const &points, std::vector<ListCorner> const &list)
		{
			PiecePoint const &a = points[list[0].corner.point];

			for (size_t i = 1; i + 1 < list.size(); i++)
			{
				PiecePoint const &b = points[list[i].corner.point];
				PiecePoint const &c = points[list[i + 1].corner.point];
				int64_t const ux = b.x - a.x, uy = b.y - a.y, uz = b.z - a.z;
				int64_t const vx = c.x - a.x, vy = c.y - a.y, vz = c.z - a.z;

				if (uy * vz - uz * vy != 0 || uz * vx - ux * vz != 0 || ux * vy - uy * vx != 0)
				{
					return false;
				}
			}

			return true;
		}

		// A side's list of corners as the game's polygons of 3 and 4 corners, made from the polygon it came from: a list of 5 or more is cut from its
		// first corner, a 4 then 4s, the last a 3 when one is left over (a part of a flat face that has no dents is made whole by it)
		void AddPolygons(std::vector<PiecePoint> const &points, std::vector<ListCorner> const &given, PiecePolygon const &from, std::vector<PiecePolygon> *to)
		{
			// a corner that is the same point as the one before it (two crossings made one point, above) is one corner
			std::vector<ListCorner> list;

			for (ListCorner const &corner : given)
			{
				if (list.empty() || list.back().corner.point != corner.corner.point)
				{
					list.push_back(corner);
				}
			}

			while (list.size() > 1 && list.back().corner.point == list.front().corner.point)
			{
				list.pop_back();
			}

			if (list.size() < 3 || HasNoArea(points, list))
			{
				return;
			}

			size_t start = 1;

			while (start + 1 < list.size())
			{
				size_t const left = list.size() - start;   // corners after the first not yet used, the one shared with the last polygon among them
				size_t const take = left >= 3 ? 3 : 2;     // corners besides the first: a 4, or a 3 at the end
				PiecePolygon polygon = from;
				polygon.cornerCount = (int)(take + 1);
				polygon.corners[0] = list[0].corner;

				for (size_t k = 0; k < take; k++)
				{
					polygon.corners[k + 1] = list[start + k].corner;
				}

				for (int k = polygon.cornerCount; k < 4; k++)
				{
					polygon.corners[k] = PieceCorner();
				}

				to->push_back(polygon);
				start += take - 1;

				if (take == 2)
				{
					break;
				}
			}
		}

		// ----- closing a cut -----

		// Texels per millimetre on the polygon's picture, the mean over its edges: a cap's picture is laid at the same size as the face it was cut from
		double TexelsPerMillimetre(std::vector<PiecePoint> const &points, PiecePolygon const &polygon)
		{
			double sum = 0;
			int counted = 0;

			for (int i = 0; i < polygon.cornerCount; i++)
			{
				PieceCorner const &a = polygon.corners[i];
				PieceCorner const &b = polygon.corners[(i + 1) % polygon.cornerCount];
				double const dx = (double)points[b.point].x - points[a.point].x;
				double const dy = (double)points[b.point].y - points[a.point].y;
				double const dz = (double)points[b.point].z - points[a.point].z;
				double const length = sqrt(dx * dx + dy * dy + dz * dz);
				double const du = (double)b.u - a.u;
				double const dv = (double)b.v - a.v;

				if (length > 0)
				{
					sum += sqrt(du * du + dv * dv) / length;
					counted++;
				}
			}

			return counted > 0 && sum > 0 ? sum / counted : 1.0;
		}

		// One edge of a cut's outline in its plane: its two ends (the cut's points) and the face of the side it was cut from (-1 for a straight
		// join the slicer made to close an open shape's cut: it has no face)
		struct OutlineEdge
		{
			int32_t from, to;
			int32_t face;
		};

		// How one loop's cap is textured: the faces whose edges the loop closes are the faces the cut went through there. The cap takes the
		// picture that covers the most of the loop's length among them (the first picture number of equals), and its type and flags from the
		// face of that picture with the longest edge on the loop; its scale is the texels per millimetre of the faces with that picture,
		// weighted by their length on the loop. With no textured face on the loop, the cap takes the colour of the plain face with the most
		// length, and no picture.
		struct CapLook
		{
			PiecePolygon from;
			double texelsPerMillimetre = 0;
		};

		CapLook CapLookOfEdges(std::vector<PiecePoint> const &points, std::vector<PiecePolygon> const &side, std::vector<OutlineEdge> const &edges)
		{
			// each edge: its two ends, and the face whose edge it closes (every edge here has one)
			std::vector<double> lengths(edges.size());

			for (size_t i = 0; i < edges.size(); i++)
			{
				PiecePoint const &a = points[edges[i].from];
				PiecePoint const &b = points[edges[i].to];
				double const dx = (double)b.x - a.x, dy = (double)b.y - a.y, dz = (double)b.z - a.z;
				lengths[i] = sqrt(dx * dx + dy * dy + dz * dz);
			}

			bool const anyTextured = std::any_of(edges.begin(), edges.end(), [&](OutlineEdge const &edge) { return side[(size_t)edge.face].picture >= 0; });

			// the length of the loop each picture covers (or, with none textured, each plain colour)
			std::map<int32_t, double> covered;

			for (size_t i = 0; i < edges.size(); i++)
			{
				PiecePolygon const &face = side[(size_t)edges[i].face];

				if (anyTextured == (face.picture >= 0))
				{
					covered[anyTextured ? face.picture : face.colour] += lengths[i];
				}
			}

			int32_t chosen = covered.begin()->first;
			double most = covered.begin()->second;

			for (auto const &each : covered)
			{
				if (each.second > most)
				{
					chosen = each.first;
					most = each.second;
				}
			}

			CapLook look;
			double longest = -1, weighed = 0, length = 0;

			for (size_t i = 0; i < edges.size(); i++)
			{
				PiecePolygon const &face = side[(size_t)edges[i].face];

				if (anyTextured != (face.picture >= 0) || (anyTextured ? face.picture : face.colour) != chosen)
				{
					continue;
				}

				if (lengths[i] > longest)
				{
					longest = lengths[i];
					look.from = face;
				}

				if (anyTextured)
				{
					weighed += TexelsPerMillimetre(points, face) * lengths[i];
					length += lengths[i];
				}
			}

			look.texelsPerMillimetre = length > 0 ? weighed / length : 0;
			return look;
		}

		// The same for a closed loop: each edge its start point (the next edge's start is its end) and the face whose edge it closes
		CapLook CapLookOf(std::vector<PiecePoint> const &points, std::vector<PiecePolygon> const &side, std::vector<std::pair<int32_t, size_t>> const &edges)
		{
			std::vector<OutlineEdge> outline;

			for (size_t i = 0; i < edges.size(); i++)
			{
				outline.push_back(OutlineEdge{ edges[i].first, edges[(i + 1) % edges.size()].first, (int32_t)edges[i].second });
			}

			return CapLookOfEdges(points, side, outline);
		}

		// Two square axes of millimetres lying across a normal (a millimetre long), so in the plane it is the normal of: a picture laid along them
		// keeps its size at any slant of the cut. The first is the normal crossed with the world axis it is least along (the first of equals: x,
		// then y, then z); the second is the normal crossed with the first.
		void AxesAcross(double const n[3], double across[3], double down[3])
		{
			int least = 0;

			for (int k = 1; k < 3; k++)
			{
				if (fabs(n[k]) < fabs(n[least]))
				{
					least = k;
				}
			}

			double axis[3] = { 0, 0, 0 };
			axis[least] = 1;
			double first[3] = { n[1] * axis[2] - n[2] * axis[1], n[2] * axis[0] - n[0] * axis[2], n[0] * axis[1] - n[1] * axis[0] };
			double const firstLength = sqrt(first[0] * first[0] + first[1] * first[1] + first[2] * first[2]);

			for (int k = 0; k < 3; k++)
			{
				across[k] = first[k] / firstLength;
			}

			down[0] = n[1] * across[2] - n[2] * across[1];
			down[1] = n[2] * across[0] - n[0] * across[2];
			down[2] = n[0] * across[1] - n[1] * across[0];
		}

		// The same for a cut's plane (its normal made a millimetre long first)
		void AxesInThePlane(SlicePlane const &plane, double across[3], double down[3])
		{
			double const length = sqrt((double)plane.nx * plane.nx + (double)plane.ny * plane.ny + (double)plane.nz * plane.nz);
			double const n[3] = { plane.nx / length, plane.ny / length, plane.nz / length };
			AxesAcross(n, across, down);
		}

		// A point as two numbers on the plane: the axis along which the plane's normal is longest is left out
		void OnThePlane(SlicePlane const &plane, PiecePoint const &point, int64_t *a, int64_t *b)
		{
			int64_t const ax = plane.nx < 0 ? -(int64_t)plane.nx : plane.nx;
			int64_t const ay = plane.ny < 0 ? -(int64_t)plane.ny : plane.ny;
			int64_t const az = plane.nz < 0 ? -(int64_t)plane.nz : plane.nz;

			if (ax >= ay && ax >= az)
			{
				*a = point.y;
				*b = point.z;
			}
			else if (ay >= az)
			{
				*a = point.z;
				*b = point.x;
			}
			else
			{
				*a = point.x;
				*b = point.y;
			}
		}

		// Cuts a closed loop into triangles that keep its way round (ear by ear); false when it can't (the loop crosses itself)
		bool LoopAsTriangles(std::vector<int32_t> loop, std::vector<int64_t> const &a, std::vector<int64_t> const &b, std::vector<int32_t> *triangles,
			Work *work)
		{
			if (!work->Spend((int64_t)loop.size()))
			{
				return false;
			}

			// which way round the loop goes on the plane
			double area = 0;

			for (size_t i = 0; i < loop.size(); i++)
			{
				int32_t const p = loop[i];
				int32_t const q = loop[(i + 1) % loop.size()];
				area += (double)a[p] * (double)b[q] - (double)a[q] * (double)b[p];
			}

			if (area == 0)
			{
				return false;
			}

			int const way = area > 0 ? 1 : -1;
			size_t guard = loop.size() * loop.size() + 8;

			while (loop.size() > 3)
			{
				if (guard-- == 0)
				{
					return false;
				}

				bool clipped = false;

				for (size_t k = 0; k < loop.size() && !clipped; k++)
				{
					int32_t const p = loop[(k + loop.size() - 1) % loop.size()];
					int32_t const c = loop[k];
					int32_t const n = loop[(k + 1) % loop.size()];

					if (!work->Spend(1))
					{
						return false;
					}

					if (SignOf(Cross2(a[p], b[p], a[c], b[c], a[n], b[n])) != way)
					{
						continue;   // a corner turned the other way, or on a line: not an ear
					}

					if (!work->Spend((int64_t)loop.size()))
					{
						return false;
					}

					bool blocked = false;

					for (int32_t w : loop)
					{
						if (w == p || w == c || w == n)
						{
							continue;
						}

						bool const atACorner = (a[w] == a[p] && b[w] == b[p]) || (a[w] == a[c] && b[w] == b[c]) || (a[w] == a[n] && b[w] == b[n]);
						bool const inside = way * SignOf(Cross2(a[p], b[p], a[c], b[c], a[w], b[w])) >= 0 &&
							way * SignOf(Cross2(a[c], b[c], a[n], b[n], a[w], b[w])) >= 0 &&
							way * SignOf(Cross2(a[n], b[n], a[p], b[p], a[w], b[w])) >= 0;

						if (inside && !atACorner)
						{
							blocked = true;
							break;
						}
					}

					if (blocked)
					{
						continue;
					}

					triangles->push_back(p);
					triangles->push_back(c);
					triangles->push_back(n);
					loop.erase(loop.begin() + (long)k);
					clipped = true;
				}

				if (!clipped)
				{
					return false;
				}
			}

			if (SignOf(Cross2(a[loop[0]], b[loop[0]], a[loop[1]], b[loop[1]], a[loop[2]], b[loop[2]])) == way)
			{
				triangles->push_back(loop[0]);
				triangles->push_back(loop[1]);
				triangles->push_back(loop[2]);
			}

			return true;
		}

		// Whether (pa, pb) is inside the loop on the plane (crossings of a line to the right)
		bool InsideLoop(std::vector<int32_t> const &loop, std::vector<int64_t> const &a, std::vector<int64_t> const &b, int64_t pa, int64_t pb)
		{
			bool inside = false;

			for (size_t i = 0, j = loop.size() - 1; i < loop.size(); j = i++)
			{
				double const ai = (double)a[loop[i]], bi = (double)b[loop[i]];
				double const aj = (double)a[loop[j]], bj = (double)b[loop[j]];

				if ((bi > pb) != (bj > pb) && (double)pa < (aj - ai) * ((double)pb - bi) / (bj - bi) + ai)
				{
					inside = !inside;
				}
			}

			return inside;
		}

		// One loop's caps: its triangles (corners of the cut's points), each a polygon with the look's picture, type and flags, made a cap
		void LaidCaps(SlicePlane const &plane, std::vector<PiecePoint> const &points, CapLook const &look, std::vector<int32_t> const &loop,
			std::vector<int32_t> const &triangles, std::vector<PiecePolygon> *caps)
		{
			// The picture is laid flat in the cut's own plane, at the scale of the faces the cut went through, its texel 0 at the loop's
			// lowest corner along each axis. Past the picture's edge it repeats, as the game draws the world's polygons (TEXTURE_WRAP). A cap
			// wider than the farthest texel a corner may hold is laid smaller, to fit.
			double across[3], down[3];
			AxesInThePlane(plane, across, down);
			std::map<int32_t, std::pair<double, double>> laid;   // a loop point's millimetres along the two axes
			double lowAcross = 0, lowDown = 0, highAcross = 0, highDown = 0;

			for (int32_t p : loop)
			{
				PiecePoint const &point = points[p];
				double const along = point.x * across[0] + point.y * across[1] + point.z * across[2];
				double const alongDown = point.x * down[0] + point.y * down[1] + point.z * down[2];
				bool const first = laid.empty();
				laid[p] = std::make_pair(along, alongDown);
				lowAcross = first ? along : std::min(lowAcross, along);
				highAcross = first ? along : std::max(highAcross, along);
				lowDown = first ? alongDown : std::min(lowDown, alongDown);
				highDown = first ? alongDown : std::max(highDown, alongDown);
			}

			double const widest = std::max(highAcross - lowAcross, highDown - lowDown) * look.texelsPerMillimetre;
			double const scale = widest > kMostTexel ? look.texelsPerMillimetre * kMostTexel / widest : look.texelsPerMillimetre;

			for (size_t t = 0; t + 2 < triangles.size(); t += 3)
			{
				PiecePolygon cap = look.from;
				cap.cornerCount = 3;
				cap.fromCut = true;
				cap.capOfCut = -1;   // this cut's, numbered by the slicer (its look may come from an earlier cut's cap)

				for (int k = 0; k < 3; k++)
				{
					int32_t const p = triangles[t + (size_t)k];
					cap.corners[k].point = p;
					cap.corners[k].u = (float)((laid[p].first - lowAcross) * scale);
					cap.corners[k].v = (float)((laid[p].second - lowDown) * scale);
				}

				cap.corners[3] = PieceCorner();
				caps->push_back(cap);
			}
		}

		// The caps that close one side's cut: the side's edges on the plane that no polygon of the side meets the other way round are the hole; each
		// closed loop of them, the other way round, is cut into triangles. False (and no caps) when the edges don't make simple closed loops, or one
		// loop lies inside another (a cut with a hole is left open in this first version).
		bool CapsFor(SlicePlane const &plane, CutPoints const &cut, std::vector<bool> const &onPlane, std::vector<PiecePolygon> const &side,
			std::vector<PiecePolygon> *caps, Work *work)
		{
			if (!work->Spend(8 * (int64_t)side.size() + 2 * (int64_t)cut.points.size()))
			{
				return false;
			}

			std::map<std::pair<int32_t, int32_t>, size_t> edges;   // an edge of the side -> the polygon that has it

			for (size_t i = 0; i < side.size(); i++)
			{
				for (int k = 0; k < side[i].cornerCount; k++)
				{
					edges.emplace(std::make_pair(side[i].corners[k].point, side[i].corners[(k + 1) % side[i].cornerCount].point), i);
				}
			}

			std::map<int32_t, std::pair<int32_t, size_t>> next;   // a cap edge's start -> its end, and the polygon whose edge it closes

			for (auto const &edge : edges)
			{
				int32_t const from = edge.first.first;
				int32_t const to = edge.first.second;

				if (onPlane[from] && onPlane[to] && edges.find(std::make_pair(to, from)) == edges.end())
				{
					if (!next.emplace(to, std::make_pair(from, edge.second)).second)
					{
						return false;   // two cap edges leave one point: not a simple loop
					}
				}
			}

			if (next.empty())
			{
				return true;   // nothing to close
			}

			std::vector<std::vector<int32_t>> loops;
			std::vector<std::vector<std::pair<int32_t, size_t>>> loopEdges;   // each loop's edges: the start point and the face whose edge it closes
			std::map<int32_t, bool> used;

			for (auto const &start : next)
			{
				if (used[start.first])
				{
					continue;
				}

				std::vector<int32_t> loop;
				std::vector<std::pair<int32_t, size_t>> edgesOfLoop;
				int32_t at = start.first;

				while (!used[at])
				{
					used[at] = true;
					loop.push_back(at);
					auto const step = next.find(at);

					if (step == next.end())
					{
						return false;   // the edges stop: an open cut
					}

					edgesOfLoop.push_back(std::make_pair(at, step->second.second));
					at = step->second.first;
				}

				if (at != start.first || loop.size() < 3)
				{
					return false;
				}

				loops.push_back(loop);
				loopEdges.push_back(edgesOfLoop);
			}

			std::vector<int64_t> a(cut.points.size()), b(cut.points.size());

			for (size_t i = 0; i < cut.points.size(); i++)
			{
				OnThePlane(plane, cut.points[i], &a[i], &b[i]);
			}

			for (size_t i = 0; i < loops.size(); i++)
			{
				for (size_t j = 0; j < loops.size(); j++)
				{
					if (!work->Spend((int64_t)loops[j].size()))
					{
						return false;
					}

					if (i != j && InsideLoop(loops[j], a, b, a[loops[i][0]], b[loops[i][0]]))
					{
						return false;
					}
				}
			}

			for (size_t i = 0; i < loops.size(); i++)
			{
				std::vector<int32_t> triangles;

				if (!LoopAsTriangles(loops[i], a, b, &triangles, work))
				{
					return false;
				}

				LaidCaps(plane, cut.points, CapLookOf(cut.points, side, loopEdges[i]), loops[i], triangles, caps);
			}

			return true;
		}

		// ----- the caps of an open shape's cut (shape_slicer.h, CutMesh, says what they are) -----

		// A way (a difference of points, or a product of them) as the plane's two numbers see it: the same axis left out as OnThePlane leaves out
		void WayOnThePlane(SlicePlane const &plane, int64_t x, int64_t y, int64_t z, int64_t *a, int64_t *b)
		{
			int64_t const ax = plane.nx < 0 ? -(int64_t)plane.nx : plane.nx;
			int64_t const ay = plane.ny < 0 ? -(int64_t)plane.ny : plane.ny;
			int64_t const az = plane.nz < 0 ? -(int64_t)plane.nz : plane.nz;

			if (ax >= ay && ax >= az)
			{
				*a = y;
				*b = z;
			}
			else if (ay >= az)
			{
				*a = z;
				*b = x;
			}
			else
			{
				*a = x;
				*b = y;
			}
		}

		// Which way o -> p -> q turns on the plane: 1 to the left, -1 to the right, 0 on one line. Exact: the plane's numbers of a point within
		// the farthest place are under 2^25 apart, so each product is under 2^50.
		int TurnOnThePlane(std::vector<int64_t> const &a, std::vector<int64_t> const &b, int32_t o, int32_t p, int32_t q)
		{
			return SignOf((a[p] - a[o]) * (b[q] - b[o]) - (b[p] - b[o]) * (a[q] - a[o]));
		}

		// Whether the lines p1-p2 and q1-q2 on the plane meet anywhere but at an end they share: crossing, touching, or lying along each other
		bool SegmentsMeet(std::vector<int64_t> const &a, std::vector<int64_t> const &b, int32_t p1, int32_t p2, int32_t q1, int32_t q2)
		{
			// q, on the line through o and p, is between them (the ends too)
			auto const within = [&](int32_t o, int32_t p, int32_t q)
			{
				return std::min(a[o], a[p]) <= a[q] && a[q] <= std::max(a[o], a[p]) && std::min(b[o], b[p]) <= b[q] && b[q] <= std::max(b[o], b[p]);
			};
			bool const firstShared = p1 == q1 || p1 == q2;
			bool const secondShared = p2 == q1 || p2 == q2;

			if (firstShared && secondShared)
			{
				return true;   // the same line twice
			}

			if (firstShared || secondShared)
			{
				// they meet at the end they share; anywhere else only when they leave it along one line, the same way
				int32_t const at = firstShared ? p1 : p2;
				int32_t const p = at == p1 ? p2 : p1;
				int32_t const q = at == q1 ? q2 : q1;
				return TurnOnThePlane(a, b, at, p, q) == 0 && (a[p] - a[at]) * (a[q] - a[at]) + (b[p] - b[at]) * (b[q] - b[at]) > 0;
			}

			int const d1 = TurnOnThePlane(a, b, q1, q2, p1), d2 = TurnOnThePlane(a, b, q1, q2, p2);
			int const d3 = TurnOnThePlane(a, b, p1, p2, q1), d4 = TurnOnThePlane(a, b, p1, p2, q2);

			if (d1 * d2 < 0 && d3 * d4 < 0)
			{
				return true;
			}

			return (d1 == 0 && within(q1, q2, p1)) || (d2 == 0 && within(q1, q2, p2)) || (d3 == 0 && within(p1, p2, q1)) || (d4 == 0 && within(p1, p2, q2));
		}

		// Whether the place (pa, pb) is inside the loop of points on the plane (crossings of a line to the right; the place may be between whole numbers)
		bool InsideLoopAt(std::vector<int32_t> const &loop, std::vector<int64_t> const &a, std::vector<int64_t> const &b, double pa, double pb)
		{
			bool inside = false;

			for (size_t i = 0, j = loop.size() - 1; i < loop.size(); j = i++)
			{
				double const ai = (double)a[loop[i]], bi = (double)b[loop[i]];
				double const aj = (double)a[loop[j]], bj = (double)b[loop[j]];

				if ((bi > pb) != (bj > pb) && pa < (aj - ai) * (pb - bi) / (bj - bi) + ai)
				{
					inside = !inside;
				}
			}

			return inside;
		}

		// Where the outline's edges e and f cross, each passing through the other away from both their ends, as a new point of the cut (on the
		// plane, as the points the cut made on edges are); a and b get its place on the plane. -1, and nothing made, when they don't cross so.
		// It is put on e, at e's fraction to the crossing: worked out in whole numbers to 37 binary places (a long division), then e's run along
		// each axis times it, rounded. So it is the same whole millimetres on every computer, within 1/4096 mm along e of the true crossing
		// before the rounding. The products: the plane's numbers are under 2^25 apart, so the fraction's two parts are under 2^51; e's run
		// along an axis is under 2^25, times the fraction (under 2^37) is under 2^62.
		int32_t CrossingPoint(SlicePlane const &plane, CutPoints *cut, std::vector<int64_t> *a, std::vector<int64_t> *b, OutlineEdge const &e,
			OutlineEdge const &f)
		{
			std::vector<int64_t> &onA = *a, &onB = *b;

			if (TurnOnThePlane(onA, onB, f.from, f.to, e.from) * TurnOnThePlane(onA, onB, f.from, f.to, e.to) >= 0 ||
				TurnOnThePlane(onA, onB, e.from, e.to, f.from) * TurnOnThePlane(onA, onB, e.from, e.to, f.to) >= 0)
			{
				return -1;
			}

			int64_t const ea = onA[e.to] - onA[e.from], eb = onB[e.to] - onB[e.from], fa = onA[f.to] - onA[f.from], fb = onB[f.to] - onB[f.from];
			int64_t part = (onA[f.from] - onA[e.from]) * fb - (onB[f.from] - onB[e.from]) * fa;
			int64_t whole = ea * fb - eb * fa;

			if (whole < 0)
			{
				part = -part;
				whole = -whole;
			}

			if (part <= 0 || part >= whole)
			{
				return -1;   // not between e's ends (a crossing never is that; kept so the long division below always has its fraction under 1)
			}

			int const kPlaces = 37;
			int64_t fraction = 0;

			for (int k = 0; k < kPlaces; k++)
			{
				part *= 2;
				fraction *= 2;

				if (part >= whole)
				{
					part -= whole;
					fraction++;
				}
			}

			PiecePoint const from = cut->points[(size_t)e.from];
			PiecePoint const to = cut->points[(size_t)e.to];
			int64_t const one = (int64_t)1 << kPlaces;
			PiecePoint made;
			made.x = (int32_t)(from.x + RoundedQuotient((int64_t)(to.x - from.x) * fraction, one));
			made.y = (int32_t)(from.y + RoundedQuotient((int64_t)(to.y - from.y) * fraction, one));
			made.z = (int32_t)(from.z + RoundedQuotient((int64_t)(to.z - from.z) * fraction, one));
			int32_t const number = (int32_t)cut->points.size();
			cut->points.push_back(made);
			cut->sides.push_back(0);
			onA.push_back(0);
			onB.push_back(0);
			OnThePlane(plane, made, &onA.back(), &onB.back());
			return number;
		}

		// Whether two of the outline's points are at one place on the plane (they differ only across it)
		bool TwoAtOnePlace(std::vector<OutlineEdge> const &outline, std::vector<int64_t> const &a, std::vector<int64_t> const &b)
		{
			std::map<std::pair<int64_t, int64_t>, int32_t> pointAt;

			for (OutlineEdge const &edge : outline)
			{
				for (int32_t p : { edge.from, edge.to })
				{
					if (pointAt.emplace(std::make_pair(a[(size_t)p], b[(size_t)p]), p).first->second != p)
					{
						return true;
					}
				}
			}

			return false;
		}

		// The caps that close one cut of an open shape, made from the front part's side of the cut (side) and given to the back part turned the
		// other way, so both parts are closed alike; open says how much was closed. False only when the work ran out. Where the cut's outline
		// crosses itself, a point is added to the cut's points (cutPoints) at each crossing, for the caps to use.
		bool OpenCapsFor(SlicePlane const &plane, CutPoints *cutPoints, std::vector<bool> const &onPlane, std::vector<PiecePolygon> const &side,
			std::vector<PiecePolygon> *frontCaps, std::vector<PiecePolygon> *backCaps, OpenCut *open, Work *work)
		{
			CutPoints &cut = *cutPoints;
			*open = OpenCut();
			size_t const capsBefore = frontCaps->size();

			if (!work->Spend(8 * (int64_t)side.size() + 2 * (int64_t)cut.points.size()))
			{
				return false;
			}

			std::map<std::pair<int32_t, int32_t>, size_t> edges;   // an edge of the side -> the face that has it

			for (size_t i = 0; i < side.size(); i++)
			{
				for (int k = 0; k < side[i].cornerCount; k++)
				{
					edges.emplace(std::make_pair(side[i].corners[k].point, side[i].corners[(k + 1) % side[i].cornerCount].point), i);
				}
			}

			// THE OUTLINE: the side's edges in the plane that no face of the side meets the other way round (an edge two faces of the side share
			// is inside the part, not on its cut)
			std::vector<OutlineEdge> outline;

			for (auto const &edge : edges)
			{
				int32_t const from = edge.first.first;
				int32_t const to = edge.first.second;

				if (onPlane[from] && onPlane[to] && edges.find(std::make_pair(to, from)) == edges.end())
				{
					outline.push_back(OutlineEdge{ from, to, (int32_t)edge.second });
				}
			}

			open->edges = (int)outline.size();

			if (outline.empty())
			{
				return true;   // nothing to close
			}

			std::vector<int64_t> a(cut.points.size()), b(cut.points.size());

			for (size_t i = 0; i < cut.points.size(); i++)
			{
				OnThePlane(plane, cut.points[i], &a[i], &b[i]);
			}

			// THE MATERIAL'S SIDE of each outline edge. The shape's material is behind the face the edge was cut from. That face is in front of the
			// plane, and its outward way (the right hand's, as the game winds a face: shape_hull.h) leans across the edge into the plane, so the
			// material lies along (the plane's normal) x (the edge, from -> to) from it, whatever the face's slant. left[e] is 1 when that is the
			// left of from -> to as the plane's two numbers see it, -1 when it is the right, and 0 for an edge of a face lying in the plane itself
			// (that face closes the cut there already: its edges fill nothing, and are not counted).
			std::vector<int> left(outline.size(), 0);
			int counted = 0;

			for (size_t e = 0; e < outline.size(); e++)
			{
				PiecePolygon const &face = side[(size_t)outline[e].face];
				bool inThePlane = true;

				for (int k = 0; k < face.cornerCount; k++)
				{
					inThePlane = inThePlane && onPlane[face.corners[k].point];
				}

				if (inThePlane)
				{
					continue;
				}

				PiecePoint const &from = cut.points[outline[e].from];
				PiecePoint const &to = cut.points[outline[e].to];
				int64_t const tx = (int64_t)to.x - from.x, ty = (int64_t)to.y - from.y, tz = (int64_t)to.z - from.z;
				int64_t wa = 0, wb = 0;
				WayOnThePlane(plane, plane.ny * tz - plane.nz * ty, plane.nz * tx - plane.nx * tz, plane.nx * ty - plane.ny * tx, &wa, &wb);
				int64_t const ta = a[outline[e].to] - a[outline[e].from], tb = b[outline[e].to] - b[outline[e].from];
				left[e] = SignOf(ta * wb - tb * wa);   // under 2^25 times under 2^36: exact
				counted += left[e] != 0 ? 1 : 0;
			}

			open->edges = counted;

			// WHERE THE OUTLINE CROSSES ITSELF: two parts of the shape pass through each other (two walls whose faces run through each other, at a
			// slant). Two edges that cross, each passing through the other away from both their ends, are both split at a new point where they
			// cross (CrossingPoint), each half keeping its edge's material side and face, so the faces below are bounded there: where the two
			// parts overlap the face between the two edges has the material on its side all round, and where they part it has none. Two of the
			// outline's points at one place, two edges that meet in any other way (touching, or along one line), or any of that still so once
			// split (a crossing rounded onto another point), are polygons that pass through each other in a way this doesn't take: nothing is
			// capped, and it is said. The split edges are the edges below; parentOf says which edge as cut each one is part of.
			if (!work->Spend(2 * (int64_t)outline.size() * (int64_t)outline.size()))
			{
				return false;
			}

			auto const leftOpen = [&]()
			{
				open->crossed = true;
				open->edgesLeftOpen = open->edges;
				return true;
			};

			if (TwoAtOnePlace(outline, a, b))
			{
				return leftOpen();
			}

			std::vector<std::vector<int32_t>> crossingsOn(outline.size());   // each edge: the points made where another crosses it
			int crossingsMade = 0;
			std::set<int32_t> madeAtCrossings;

			for (size_t i = 0; i < outline.size(); i++)
			{
				for (size_t j = i + 1; j < outline.size(); j++)
				{
					if (!SegmentsMeet(a, b, outline[i].from, outline[i].to, outline[j].from, outline[j].to))
					{
						continue;
					}

					// a crossing's own work (its long division, its point, its halves), counted so the bound holds when every pair crosses
					if (!work->Spend(64))
					{
						return false;
					}

					int32_t const crossing = CrossingPoint(plane, &cut, &a, &b, outline[i], outline[j]);

					if (crossing < 0)
					{
						return leftOpen();
					}

					crossingsOn[i].push_back(crossing);
					crossingsOn[j].push_back(crossing);
					madeAtCrossings.insert(crossing);
					crossingsMade++;
				}
			}

			std::vector<size_t> parentOf(outline.size());
			std::vector<int> const leftAsCut = left;

			for (size_t e = 0; e < outline.size(); e++)
			{
				parentOf[e] = e;
			}

			if (crossingsMade > 0)
			{
				std::vector<OutlineEdge> split;
				std::vector<int> splitLeft;
				std::vector<size_t> splitParent;

				for (size_t e = 0; e < outline.size(); e++)
				{
					// the points along the edge, from its start (the distance along it, times its length: under 2^51)
					OutlineEdge const edge = outline[e];
					int64_t const ea = a[(size_t)edge.to] - a[(size_t)edge.from], eb = b[(size_t)edge.to] - b[(size_t)edge.from];
					std::vector<int32_t> along = crossingsOn[e];
					std::sort(along.begin(), along.end(), [&](int32_t p, int32_t q)
					{
						int64_t const atP = (a[(size_t)p] - a[(size_t)edge.from]) * ea + (b[(size_t)p] - b[(size_t)edge.from]) * eb;
						int64_t const atQ = (a[(size_t)q] - a[(size_t)edge.from]) * ea + (b[(size_t)q] - b[(size_t)edge.from]) * eb;
						return atP != atQ ? atP < atQ : p < q;
					});
					along.push_back(edge.to);
					int32_t at = edge.from;

					for (int32_t next : along)
					{
						split.push_back(OutlineEdge{ at, next, edge.face });
						splitLeft.push_back(left[e]);
						splitParent.push_back(e);
						at = next;
					}
				}

				outline = split;
				left = splitLeft;
				parentOf = splitParent;

				if (!work->Spend((int64_t)outline.size() * (int64_t)outline.size()))
				{
					return false;
				}

				if (TwoAtOnePlace(outline, a, b))
				{
					return leftOpen();
				}

				for (size_t i = 0; i < outline.size(); i++)
				{
					for (size_t j = i + 1; j < outline.size(); j++)
					{
						if (SegmentsMeet(a, b, outline[i].from, outline[i].to, outline[j].from, outline[j].to))
						{
							return leftOpen();
						}
					}
				}
			}

			// THE JOINS: a point where only one outline edge ends is where the shape has a hole. Each such end is joined straight to another, the
			// shortest joins first (the first points of equals), each crossing no outline edge and no join made before it. Two ends already
			// joined by an edge of their own are not joined again; an end with no other in reach stays as it is.
			std::map<int32_t, int> degree;
			std::set<std::pair<int32_t, int32_t>> joinedByAnEdge;

			for (OutlineEdge const &edge : outline)
			{
				degree[edge.from]++;
				degree[edge.to]++;
				joinedByAnEdge.insert(std::make_pair(std::min(edge.from, edge.to), std::max(edge.from, edge.to)));
			}

			std::vector<int32_t> ends;

			for (auto const &point : degree)
			{
				if (point.second == 1)
				{
					ends.push_back(point.first);
				}
			}

			if (!work->Spend((int64_t)ends.size() * (int64_t)ends.size() * (int64_t)(outline.size() + ends.size() + 1)))
			{
				return false;
			}

			std::vector<std::tuple<int64_t, int32_t, int32_t>> tries;   // a join's length squared, and its two ends (lower first)

			for (size_t i = 0; i < ends.size(); i++)
			{
				for (size_t j = i + 1; j < ends.size(); j++)
				{
					if (joinedByAnEdge.count(std::make_pair(ends[i], ends[j])) == 0)
					{
						int64_t const da = a[ends[j]] - a[ends[i]], db = b[ends[j]] - b[ends[i]];
						tries.push_back(std::make_tuple(da * da + db * db, ends[i], ends[j]));
					}
				}
			}

			std::sort(tries.begin(), tries.end());
			std::set<int32_t> stillFree(ends.begin(), ends.end());
			std::vector<OutlineEdge> graph = outline;   // the outline's edges, then the joins (face -1)

			for (auto const &join : tries)
			{
				int32_t const p = std::get<1>(join), q = std::get<2>(join);

				if (stillFree.count(p) == 0 || stillFree.count(q) == 0)
				{
					continue;
				}

				bool clear = true;

				for (size_t e = 0; e < graph.size() && clear; e++)
				{
					clear = !SegmentsMeet(a, b, p, q, graph[e].from, graph[e].to);
				}

				if (clear)
				{
					graph.push_back(OutlineEdge{ p, q, -1 });
					stillFree.erase(p);
					stillFree.erase(q);
				}
			}

			// THE FACES the outline and joins split the plane into. Each face is followed round with it on the left: at each point, the next edge
			// is the first one clockwise from the edge it came in by. Half-edge 2e runs from -> to along edge e, 2e + 1 back. A point with only one
			// edge left, and an edge with one face on both its sides, bound nothing: they are taken out, until none is left.
			std::vector<bool> alive(graph.size(), true);
			std::vector<int> faceOf(2 * graph.size(), -1);
			std::vector<std::vector<int>> faces;   // each face: its half-edges, in order round it
			auto const tail = [&](int h) { return (h % 2 == 0) ? graph[(size_t)h / 2].from : graph[(size_t)h / 2].to; };
			auto const head = [&](int h) { return (h % 2 == 0) ? graph[(size_t)h / 2].to : graph[(size_t)h / 2].from; };

			for (;;)
			{
				for (bool cutAway = true; cutAway;)
				{
					if (!work->Spend(2 * (int64_t)graph.size()))
					{
						return false;
					}

					cutAway = false;
					std::map<int32_t, int> live;

					for (size_t e = 0; e < graph.size(); e++)
					{
						if (alive[e])
						{
							live[graph[e].from]++;
							live[graph[e].to]++;
						}
					}

					for (size_t e = 0; e < graph.size(); e++)
					{
						if (alive[e] && (live[graph[e].from] < 2 || live[graph[e].to] < 2))
						{
							alive[e] = false;
							cutAway = true;
						}
					}
				}

				// round each point, the half-edges leaving it, anticlockwise from the way of the first number (no two leave it the same way: they
				// would meet, and were refused above)
				std::map<int32_t, std::vector<int>> leaving;

				for (size_t e = 0; e < graph.size(); e++)
				{
					if (alive[e])
					{
						leaving[graph[e].from].push_back((int)(2 * e));
						leaving[graph[e].to].push_back((int)(2 * e + 1));
					}
				}

				std::vector<size_t> placeRound(2 * graph.size(), 0);

				for (auto &point : leaving)
				{
					if (!work->Spend(4 * (int64_t)point.second.size()))
					{
						return false;
					}

					int32_t const o = point.first;
					std::sort(point.second.begin(), point.second.end(), [&](int h1, int h2)
					{
						int64_t const a1 = a[head(h1)] - a[o], b1 = b[head(h1)] - b[o], a2 = a[head(h2)] - a[o], b2 = b[head(h2)] - b[o];
						int const half1 = b1 < 0 || (b1 == 0 && a1 < 0) ? 1 : 0, half2 = b2 < 0 || (b2 == 0 && a2 < 0) ? 1 : 0;
						return half1 != half2 ? half1 < half2 : a1 * b2 - b1 * a2 > 0;
					});

					for (size_t k = 0; k < point.second.size(); k++)
					{
						placeRound[(size_t)point.second[k]] = k;
					}
				}

				std::fill(faceOf.begin(), faceOf.end(), -1);
				faces.clear();

				for (size_t start = 0; start < 2 * graph.size(); start++)
				{
					if (!alive[start / 2] || faceOf[start] >= 0)
					{
						continue;
					}

					std::vector<int> round;
					int h = (int)start;

					while (faceOf[(size_t)h] < 0)
					{
						if (!work->Spend(1))
						{
							return false;
						}

						faceOf[(size_t)h] = (int)faces.size();
						round.push_back(h);
						std::vector<int> const &there = leaving[head(h)];
						h = there[(placeRound[(size_t)(h ^ 1)] + there.size() - 1) % there.size()];
					}

					faces.push_back(round);
				}

				bool bridge = false;

				for (size_t e = 0; e < graph.size(); e++)
				{
					if (alive[e] && faceOf[2 * e] == faceOf[2 * e + 1])
					{
						alive[e] = false;
						bridge = true;
					}
				}

				if (!bridge)
				{
					break;
				}
			}

			// WHICH FACES ARE FILLED: a face going anticlockwise (one with an inside) whose every outline edge has the material on the face's side,
			// at least one of them. A face with a hole in it (another bit of the outline inside it), or one that touches itself at a point, is
			// left open in this version, and said; so is one whose edges face both ways round it (mixed).
			std::vector<bool> filled(faces.size(), false);
			std::vector<std::vector<int32_t>> loops(faces.size());

			// Each face's own counts first: its area (twice it, with the turn's sign, as the fill below counts it), how many of its outline edges
			// have the material on its side and how many on the other, and how long those are (each edge's run along the plane's two axes, added:
			// a whole number, the same on every computer). Where two walls meet inside each other, one wall's face runs on through the other's
			// material, so a wall's band has an edge facing away from it with material on both its sides. Such a face (mixed) is filled only when
			// it is plainly solid: the face across every edge facing away is solid all round (all its edges face in), and the edges facing in are
			// more than twice as long as those facing away. Ours, 2026-12-18, from bunky0's walls (78 mm thick, the face across a 78 x 78 mm block
			// where two walls overlap): a room's floor plan has its edges facing away all round, so it is never filled this way.
			struct FaceCount
			{
				double area = 0;
				int agree = 0, disagree = 0;
				int64_t agreeLength = 0, disagreeLength = 0;
			};

			if (!work->Spend(4 * (int64_t)graph.size()))
			{
				return false;
			}

			std::vector<FaceCount> count(faces.size());

			for (size_t f = 0; f < faces.size(); f++)
			{
				for (int h : faces[f])
				{
					int32_t const p = tail(h), q = head(h);
					size_t const e = (size_t)h / 2;
					count[f].area += (double)a[p] * (double)b[q] - (double)a[q] * (double)b[p];

					if (graph[e].face >= 0 && left[e] != 0)
					{
						int64_t const length = (a[q] > a[p] ? a[q] - a[p] : a[p] - a[q]) + (b[q] > b[p] ? b[q] - b[p] : b[p] - b[q]);
						bool const towards = (h % 2 == 0 ? left[e] : -left[e]) > 0;
						(towards ? count[f].agree : count[f].disagree)++;
						(towards ? count[f].agreeLength : count[f].disagreeLength) += length;
					}
				}
			}

			auto solidAllRound = [&](int g) { return g >= 0 && count[(size_t)g].area > 0 && count[(size_t)g].agree > 0 && count[(size_t)g].disagree == 0; };
			std::set<int32_t> livePoints;   // the points an edge still left bounds (a spur taken out may lie inside a filled face: its cap covers it)

			for (size_t e = 0; e < graph.size(); e++)
			{
				if (alive[e])
				{
					livePoints.insert(graph[e].from);
					livePoints.insert(graph[e].to);
				}
			}

			for (size_t f = 0; f < faces.size(); f++)
			{
				double area = 0;
				int agree = 0, disagree = 0;
				std::set<int32_t> seen;
				bool simple = true;

				for (int h : faces[f])
				{
					int32_t const p = tail(h), q = head(h);
					area += (double)a[p] * (double)b[q] - (double)a[q] * (double)b[p];
					loops[f].push_back(p);
					simple = simple && seen.insert(p).second;
					size_t const e = (size_t)h / 2;

					if (graph[e].face >= 0 && left[e] != 0)
					{
						((h % 2 == 0 ? left[e] : -left[e]) > 0 ? agree : disagree)++;
					}
				}

				bool plainlySolid = disagree > 0 && count[f].agreeLength > 2 * count[f].disagreeLength;

				for (int h : faces[f])
				{
					size_t const e = (size_t)h / 2;

					if (plainlySolid && graph[e].face >= 0 && left[e] != 0 && (h % 2 == 0 ? left[e] : -left[e]) < 0)
					{
						plainlySolid = solidAllRound(faceOf[(size_t)(h ^ 1)]);   // the face across this edge facing away
					}
				}

				if (area > 0 && agree > 0 && disagree > 0 && !plainlySolid)
				{
					open->mixed = true;   // edges facing both ways, and not plainly solid: which side is material is unclear, so it is left open
				}

				if (area <= 0 || agree == 0 || (disagree > 0 && !plainlySolid))
				{
					continue;
				}

				bool island = !simple;

				if (!work->Spend((int64_t)loops[f].size() * (int64_t)livePoints.size()))
				{
					return false;
				}

				for (int32_t p : livePoints)
				{
					if (!island && seen.count(p) == 0 && InsideLoopAt(loops[f], a, b, (double)a[p], (double)b[p]))
					{
						island = true;
					}
				}

				if (island)
				{
					open->hole = true;
					continue;
				}

				std::vector<int32_t> triangles;

				if (!LoopAsTriangles(loops[f], a, b, &triangles, work))
				{
					if (work->left < 0)
					{
						return false;
					}

					continue;
				}

				if (triangles.empty())
				{
					continue;
				}

				// The front part's cap faces back, out of it (against the plane's normal): the first triangle's own way says whether to turn them
				// all (one face's triangles all turn alike on the plane). Its products are under 2^51 times 2^10: exact.
				PiecePoint const &p0 = cut.points[triangles[0]], &p1 = cut.points[triangles[1]], &p2 = cut.points[triangles[2]];
				int64_t const ux = (int64_t)p1.x - p0.x, uy = (int64_t)p1.y - p0.y, uz = (int64_t)p1.z - p0.z;
				int64_t const vx = (int64_t)p2.x - p0.x, vy = (int64_t)p2.y - p0.y, vz = (int64_t)p2.z - p0.z;
				int64_t const along = (uy * vz - uz * vy) * plane.nx + (uz * vx - ux * vz) * plane.ny + (ux * vy - uy * vx) * plane.nz;

				if (along > 0)
				{
					for (size_t t = 0; t + 2 < triangles.size(); t += 3)
					{
						std::swap(triangles[t + 1], triangles[t + 2]);
					}
				}

				std::vector<OutlineEdge> faceEdges;

				for (int h : faces[f])
				{
					if (graph[(size_t)h / 2].face >= 0)
					{
						faceEdges.push_back(graph[(size_t)h / 2]);
					}
				}

				size_t const first = frontCaps->size();
				LaidCaps(plane, cut.points, CapLookOfEdges(cut.points, side, faceEdges), loops[f], triangles, frontCaps);

				for (size_t c = first; c < frontCaps->size(); c++)
				{
					PiecePolygon turned = (*frontCaps)[c];
					std::swap(turned.corners[1], turned.corners[2]);
					backCaps->push_back(turned);
				}

				filled[f] = true;
			}

			// WHAT WAS CLOSED: an outline edge is closed where the face on its material's side is filled; one taken out above (it bounded
			// nothing) is closed when its middle is inside a filled face. An edge split where another crossed it is closed when all its halves are.
			std::vector<bool> asCutOpen(leftAsCut.size(), false);

			for (size_t e = 0; e < outline.size(); e++)
			{
				if (left[e] == 0)
				{
					continue;
				}

				bool closed = false;

				if (alive[e])
				{
					int const f = faceOf[left[e] > 0 ? 2 * e : 2 * e + 1];
					closed = f >= 0 && filled[(size_t)f];
				}
				else
				{
					double const ma = 0.5 * ((double)a[outline[e].from] + (double)a[outline[e].to]);
					double const mb = 0.5 * ((double)b[outline[e].from] + (double)b[outline[e].to]);

					for (size_t f = 0; f < faces.size() && !closed; f++)
					{
						closed = filled[f] && InsideLoopAt(loops[f], a, b, ma, mb);
					}
				}

				asCutOpen[parentOf[e]] = asCutOpen[parentOf[e]] || !closed;
			}

			for (size_t e = 0; e < leftAsCut.size(); e++)
			{
				open->edgesLeftOpen += leftAsCut[e] != 0 && asCutOpen[e] ? 1 : 0;
			}

			// THE SEAMS: the points made where the outline crossed itself that a cap has as a corner (a crossing no cap reaches is no seam)
			std::set<int32_t> seams;

			for (size_t c = capsBefore; c < frontCaps->size(); c++)
			{
				for (int k = 0; k < (*frontCaps)[c].cornerCount; k++)
				{
					if (madeAtCrossings.count((*frontCaps)[c].corners[k].point) > 0)
					{
						seams.insert((*frontCaps)[c].corners[k].point);
					}
				}
			}

			open->crossings = (int)seams.size();
			return true;
		}

		// A side's polygons with only the points they use, numbered in the order they're first used
		PieceMesh Compacted(std::vector<PiecePoint> const &points, std::vector<PiecePolygon> const &polygons)
		{
			PieceMesh mesh;
			std::vector<int32_t> renumbered(points.size(), -1);

			for (PiecePolygon polygon : polygons)
			{
				for (int k = 0; k < polygon.cornerCount; k++)
				{
					int32_t &number = renumbered[polygon.corners[k].point];

					if (number < 0)
					{
						number = (int32_t)mesh.points.size();
						mesh.points.push_back(points[polygon.corners[k].point]);
					}

					polygon.corners[k].point = number;
				}

				mesh.polygons.push_back(polygon);
			}

			return mesh;
		}

		// ----- the whole slicer -----

		// The same numbers from the same seed on every computer: xorshift32, all in whole numbers
		struct Numbers
		{
			uint32_t state;

			explicit Numbers(uint32_t seed) : state(seed != 0 ? seed : 0x9e3779b9u)
			{
			}

			uint32_t Next()
			{
				state ^= state << 13;
				state ^= state >> 17;
				state ^= state << 5;
				return state;
			}

			// a whole number from low to high, both included
			int32_t Between(int32_t low, int32_t high)
			{
				return low + (int32_t)(Next() % (uint32_t)(high - low + 1));
			}
		};

		struct Box
		{
			int64_t low[3], high[3];
		};

		Box SlicerBoxOf(PieceMesh const &mesh)
		{
			Box box = { { mesh.points[0].x, mesh.points[0].y, mesh.points[0].z }, { mesh.points[0].x, mesh.points[0].y, mesh.points[0].z } };

			for (PiecePoint const &point : mesh.points)
			{
				int64_t const at[3] = { point.x, point.y, point.z };

				for (int axis = 0; axis < 3; axis++)
				{
					box.low[axis] = std::min(box.low[axis], at[axis]);
					box.high[axis] = std::max(box.high[axis], at[axis]);
				}
			}

			return box;
		}

		int64_t FloorHalf(int64_t value)
		{
			return value >= 0 ? value / 2 : -((-value + 1) / 2);
		}

		// A plane through near the middle of the box, at an angle from the seed: its normal's numbers are from -1000 to 1000, not all small, and it
		// passes through a point at most offCentre percent of the box's half-size from the middle along each axis
		SlicePlane ChoosePlane(Numbers *numbers, Box const &box, int offCentre)
		{
			SlicePlane plane = { 1, 0, 0, 0 };

			for (int tries = 0; tries < 32; tries++)
			{
				int32_t const nx = numbers->Between(-1000, 1000);
				int32_t const ny = numbers->Between(-1000, 1000);
				int32_t const nz = numbers->Between(-1000, 1000);

				if (abs(nx) + abs(ny) + abs(nz) >= 300)
				{
					plane.nx = nx;
					plane.ny = ny;
					plane.nz = nz;
					break;
				}
			}

			int64_t through[3];

			for (int axis = 0; axis < 3; axis++)
			{
				int64_t const middle = FloorHalf(box.low[axis] + box.high[axis]);
				int64_t const half = (box.high[axis] - box.low[axis]) / 2;
				through[axis] = middle + half * offCentre * numbers->Between(-1000, 1000) / 100000;
			}

			plane.d = (int64_t)plane.nx * through[0] + (int64_t)plane.ny * through[1] + (int64_t)plane.nz * through[2];
			return plane;
		}

		// The parts of a mesh that share no point, each as a mesh of its own, in the order of their first polygons
		std::vector<PieceMesh> SlicerApart(PieceMesh const &mesh)
		{
			std::vector<int32_t> root(mesh.points.size());

			for (size_t i = 0; i < root.size(); i++)
			{
				root[i] = (int32_t)i;
			}

			auto const find = [&root](int32_t at) {
				while (root[at] != at)
				{
					root[at] = root[root[at]];
					at = root[at];
				}

				return at;
			};

			for (PiecePolygon const &polygon : mesh.polygons)
			{
				for (int k = 1; k < polygon.cornerCount; k++)
				{
					int32_t const x = find(polygon.corners[0].point);
					int32_t const y = find(polygon.corners[k].point);

					if (x != y)
					{
						root[std::max(x, y)] = std::min(x, y);
					}
				}
			}

			std::map<int32_t, size_t> partOf;
			std::vector<std::vector<PiecePolygon>> parts;

			for (PiecePolygon const &polygon : mesh.polygons)
			{
				int32_t const group = find(polygon.corners[0].point);
				auto const found = partOf.find(group);

				if (found == partOf.end())
				{
					partOf[group] = parts.size();
					parts.push_back(std::vector<PiecePolygon>(1, polygon));
				}
				else
				{
					parts[found->second].push_back(polygon);
				}
			}

			std::vector<PieceMesh> meshes;

			for (std::vector<PiecePolygon> const &polygons : parts)
			{
				meshes.push_back(Compacted(mesh.points, polygons));
			}

			return meshes;
		}

		// How thick a part is across the plane, in millimetres
		double Thickness(SlicePlane const &plane, PieceMesh const &part)
		{
			int64_t low = SlicerSide(plane, part.points[0]);
			int64_t high = low;

			for (PiecePoint const &point : part.points)
			{
				int64_t const side = SlicerSide(plane, point);
				low = std::min(low, side);
				high = std::max(high, side);
			}

			double const length = sqrt((double)plane.nx * plane.nx + (double)plane.ny * plane.ny + (double)plane.nz * plane.nz);
			return (double)(high - low) / length;
		}

		// Whether a cut left a sliver: each separate bit of one side that the plane touched (a point within a millimetre of it) is measured
		// across the plane, and one thinner than the thinnest is a sliver. A separate bit the plane missed is not the cut's doing, so it is
		// never measured: a flat sticker that no cut touched doesn't stop every cut across it.
		bool LeftASliver(SlicePlane const &plane, PieceMesh const &side, int32_t thinnest)
		{
			double const length = sqrt((double)plane.nx * plane.nx + (double)plane.ny * plane.ny + (double)plane.nz * plane.nz);

			for (PieceMesh const &bit : SlicerApart(side))
			{
				bool touched = false;

				for (PiecePoint const &point : bit.points)
				{
					touched = touched || fabs((double)SlicerSide(plane, point)) / length <= 1.0;
				}

				if (touched && Thickness(plane, bit) < thinnest)
				{
					return true;
				}
			}

			return false;
		}

		// Whether a 4-cornered polygon is bent: its 4th corner more than a millimetre off the plane of its first three (three on a line: not bent)
		bool SlicerBentQuad(PiecePoint const &p0, PiecePoint const &p1, PiecePoint const &p2, PiecePoint const &p3)
		{
			double const a[3] = { (double)p1.x - p0.x, (double)p1.y - p0.y, (double)p1.z - p0.z };
			double const b[3] = { (double)p2.x - p0.x, (double)p2.y - p0.y, (double)p2.z - p0.z };
			double const c[3] = { (double)p3.x - p0.x, (double)p3.y - p0.y, (double)p3.z - p0.z };
			double const n[3] = { a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0] };
			double const normal = sqrt(n[0] * n[0] + n[1] * n[1] + n[2] * n[2]);
			return normal > 0 && fabs(n[0] * c[0] + n[1] * c[1] + n[2] * c[2]) / normal > 1.0;
		}

		// Whether point b is within a millimetre of the straight line from a to c, and between them (not past either end: not a spike that turns back)
		bool SlicerOnTheLineBetween(PiecePoint const &a, PiecePoint const &b, PiecePoint const &c)
		{
			double const u[3] = { (double)b.x - a.x, (double)b.y - a.y, (double)b.z - a.z };
			double const v[3] = { (double)c.x - a.x, (double)c.y - a.y, (double)c.z - a.z };
			double const across[3] = { u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0] };
			double const length = sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
			double const along = u[0] * v[0] + u[1] * v[1] + u[2] * v[2];
			return length > 0 && along > 0 && along < length * length && sqrt(across[0] * across[0] + across[1] * across[1] + across[2] * across[2]) / length <= 1.0;
		}

		// The mesh with every 4-cornered polygon that is bent or dented made two triangles, before any cut. A cut works a polygon as one flat,
		// convex face: a bent one (its 4th corner more than a millimetre off the plane of its first three) can be crossed on all four edges, and a
		// dented one (one corner turned inward) gives parts that overlap. Stock parents have 400 bent ones (in 148 shapes) and 16 dented (measured for the auto-frag spec's corrections). A dented
		// one is split from its inward corner, so both triangles lie inside it; a bent one from its first corner (corners 0 to 2). Each triangle keeps the polygon's picture, type, flags and its corners' texture places.
		PieceMesh FlatAndConvex(PieceMesh const &mesh)
		{
			PieceMesh out;
			out.points = mesh.points;

			for (PiecePolygon const &polygon : mesh.polygons)
			{
				if (polygon.cornerCount != 4)
				{
					out.polygons.push_back(polygon);
					continue;
				}

				double p[4][3];

				for (int k = 0; k < 4; k++)
				{
					PiecePoint const &point = mesh.points[polygon.corners[k].point];
					p[k][0] = point.x;
					p[k][1] = point.y;
					p[k][2] = point.z;
				}

				// the turn at each corner, crossed: all one way round for a convex polygon
				double turn[4][3];
				double sum[3] = { 0, 0, 0 };

				for (int k = 0; k < 4; k++)
				{
					double const *const before = p[(k + 3) % 4];
					double const *const here = p[k];
					double const *const after = p[(k + 1) % 4];
					double const u[3] = { here[0] - before[0], here[1] - before[1], here[2] - before[2] };
					double const v[3] = { after[0] - here[0], after[1] - here[1], after[2] - here[2] };
					turn[k][0] = u[1] * v[2] - u[2] * v[1];
					turn[k][1] = u[2] * v[0] - u[0] * v[2];
					turn[k][2] = u[0] * v[1] - u[1] * v[0];

					for (int a = 0; a < 3; a++)
					{
						sum[a] += turn[k][a];
					}
				}

				int inward = -1;

				for (int k = 0; k < 4; k++)
				{
					if (turn[k][0] * sum[0] + turn[k][1] * sum[1] + turn[k][2] * sum[2] < 0)
					{
						inward = k;
					}
				}

				bool const bent = SlicerBentQuad(mesh.points[polygon.corners[0].point], mesh.points[polygon.corners[1].point], mesh.points[polygon.corners[2].point],
					mesh.points[polygon.corners[3].point]);

				if (inward < 0 && !bent)
				{
					out.polygons.push_back(polygon);
					continue;
				}

				int const from = inward < 0 ? 0 : inward;

				for (int half = 0; half < 2; half++)
				{
					PiecePolygon triangle = polygon;
					triangle.cornerCount = 3;
					triangle.corners[0] = polygon.corners[from];
					triangle.corners[1] = polygon.corners[(from + 1 + half) % 4];
					triangle.corners[2] = polygon.corners[(from + 2 + half) % 4];
					triangle.corners[3] = PieceCorner();
					out.polygons.push_back(triangle);
				}
			}

			return out;
		}

		// One piece's caps of each cut made into as few polygons as their outline needs. The caps of one cut are the cut face as the ear-cutting
		// left it: a triangle for every corner of its outline, and the outline has a corner wherever a face of the shape met the cut, so a flat side
		// made of many polygons gives many corners in a straight run. So the outline is walked, a corner within a millimetre of the straight line
		// between its neighbours is dropped, the rest is cut into triangles again, and two triangles that make a convex 4-cornered polygon together,
		// flat to within a millimetre, are made one. A dropped corner stays a point of the side face it came from: the cap's edge runs past it, a
		// T-junction, on a face that is inside the shape and only seen once it has broken. A cut face whose caps don't make simple outlines (an
		// outline inside another, two meeting at a point, a corner with two places in the picture) is left as it was.
		void JoinCapsOfOneCut(PieceMesh *mesh, int32_t cut, Work *work)
		{
			if (!work->Spend((int64_t)mesh->polygons.size()))
			{
				return;
			}

			std::vector<size_t> group;

			for (size_t i = 0; i < mesh->polygons.size(); i++)
			{
				if (mesh->polygons[i].fromCut && mesh->polygons[i].capOfCut == cut)
				{
					group.push_back(i);
				}
			}

			if (group.size() < 2 || !work->Spend(8 * (int64_t)group.size() + 2 * (int64_t)mesh->points.size()))
			{
				return;
			}

			PiecePolygon const &look = mesh->polygons[group[0]];
			std::map<int32_t, std::pair<float, float>> placeOf;   // a corner's place in the picture
			std::map<std::pair<int32_t, int32_t>, int> edges;
			double normal[3] = { 0, 0, 0 };

			for (size_t i : group)
			{
				PiecePolygon const &polygon = mesh->polygons[i];

				if (polygon.picture != look.picture || polygon.engineType != look.engineType || polygon.flags != look.flags || polygon.colour != look.colour)
				{
					return;
				}

				for (int k = 0; k < polygon.cornerCount; k++)
				{
					PieceCorner const &corner = polygon.corners[k];
					auto const known = placeOf.emplace(corner.point, std::make_pair(corner.u, corner.v));

					if (!known.second && (known.first->second.first != corner.u || known.first->second.second != corner.v))
					{
						return;
					}

					PiecePoint const &p = mesh->points[corner.point];
					PiecePoint const &q = mesh->points[polygon.corners[(k + 1) % polygon.cornerCount].point];
					edges[std::make_pair(corner.point, polygon.corners[(k + 1) % polygon.cornerCount].point)]++;
					normal[0] += ((double)p.y - q.y) * ((double)p.z + q.z);
					normal[1] += ((double)p.z - q.z) * ((double)p.x + q.x);
					normal[2] += ((double)p.x - q.x) * ((double)p.y + q.y);
				}
			}

			// the outline: the edges no other cap of the cut meets the other way round, one leaving each corner
			std::map<int32_t, int32_t> next;

			for (auto const &edge : edges)
			{
				if (edge.second != 1)
				{
					return;
				}

				if (edges.find(std::make_pair(edge.first.second, edge.first.first)) == edges.end() && !next.emplace(edge.first.first, edge.first.second).second)
				{
					return;
				}
			}

			std::vector<std::vector<int32_t>> loops;
			std::set<int32_t> walked;

			for (auto const &start : next)
			{
				if (walked.count(start.first))
				{
					continue;
				}

				std::vector<int32_t> loop;
				int32_t at = start.first;

				while (!walked.count(at))
				{
					walked.insert(at);
					loop.push_back(at);
					auto const step = next.find(at);

					if (step == next.end())
					{
						return;
					}

					at = step->second;
				}

				if (at != start.first)
				{
					return;
				}

				// A corner within a millimetre of the straight line between its neighbours is dropped, again until none is. Every corner dropped
				// between two kept ones is measured against the line between those two, not only against its neighbours of the moment: so a run of
				// small turns (a curve) can't be dropped corner by corner until the cap strays more than a millimetre from the side faces.
				std::vector<size_t> kept;

				for (size_t k = 0; k < loop.size(); k++)
				{
					kept.push_back(k);
				}

				bool dropped = true;

				while (dropped && kept.size() > 3)
				{
					dropped = false;

					for (size_t k = 0; k < kept.size() && kept.size() > 3;)
					{
						size_t const from = kept[(k + kept.size() - 1) % kept.size()];
						size_t const to = kept[(k + 1) % kept.size()];
						bool onTheLine = work->Spend(1);

						for (size_t m = (from + 1) % loop.size(); m != to && onTheLine; m = (m + 1) % loop.size())
						{
							if (!work->Spend(1))
							{
								return;
							}

							onTheLine = SlicerOnTheLineBetween(mesh->points[loop[from]], mesh->points[loop[m]], mesh->points[loop[to]]);
						}

						if (onTheLine)
						{
							kept.erase(kept.begin() + (long)k);
							dropped = true;
						}
						else
						{
							k++;
						}
					}
				}

				std::vector<int32_t> outline;

				for (size_t k : kept)
				{
					outline.push_back(loop[k]);
				}

				loop = outline;
				loops.push_back(loop);
			}

			// two numbers on the cut face: the axis the face's normal is longest along left out
			std::vector<int64_t> a(mesh->points.size()), b(mesh->points.size());
			int const left = (fabs(normal[0]) >= fabs(normal[1]) && fabs(normal[0]) >= fabs(normal[2])) ? 0 : (fabs(normal[1]) >= fabs(normal[2]) ? 1 : 2);

			for (size_t i = 0; i < mesh->points.size(); i++)
			{
				int32_t const xyz[3] = { mesh->points[i].x, mesh->points[i].y, mesh->points[i].z };
				a[i] = xyz[(left + 1) % 3];
				b[i] = xyz[(left + 2) % 3];
			}

			for (size_t i = 0; i < loops.size(); i++)
			{
				for (size_t j = 0; j < loops.size(); j++)
				{
					if (!work->Spend((int64_t)loops[j].size()))
					{
						return;
					}

					if (i != j && InsideLoop(loops[j], a, b, a[loops[i][0]], b[loops[i][0]]))
					{
						return;
					}
				}
			}

			std::vector<PiecePolygon> made;

			for (std::vector<int32_t> const &loop : loops)
			{
				std::vector<int32_t> triangles;

				if (!LoopAsTriangles(loop, a, b, &triangles, work))
				{
					return;
				}

				size_t const count = triangles.size() / 3;
				std::vector<bool> used(count, false);
				int way = 0;   // the triangles' turn on the face, which a joined polygon's every corner must keep

				for (size_t t = 0; t < count && way == 0; t++)
				{
					int32_t const *const c = &triangles[t * 3];
					way = SignOf((a[c[1]] - a[c[0]]) * (b[c[2]] - b[c[0]]) - (b[c[1]] - b[c[0]]) * (a[c[2]] - a[c[0]]));
				}

				for (size_t t = 0; t < count; t++)
				{
					if (used[t])
					{
						continue;
					}

					used[t] = true;
					int32_t const *const c = &triangles[t * 3];
					std::vector<int32_t> corners(c, c + 3);

					// a triangle beside it, across one of its edges, that makes a convex 4-cornered polygon with it
					for (size_t s = t + 1; s < count && corners.size() == 3; s++)
					{
						if (!work->Spend(1))
						{
							return;
						}

						if (used[s])
						{
							continue;
						}

						int32_t const *const d = &triangles[s * 3];

						for (int e = 0; e < 3 && corners.size() == 3; e++)
						{
							int32_t const from = c[e], to = c[(e + 1) % 3], other = c[(e + 2) % 3];

							for (int f = 0; f < 3; f++)
							{
								if (d[f] == to && d[(f + 1) % 3] == from)
								{
									int32_t const beyond = d[(f + 2) % 3];
									int32_t const quad[4] = { from, beyond, to, other };
									bool convex = true;

									for (int k = 0; k < 4; k++)
									{
										int32_t const p = quad[k], q = quad[(k + 1) % 4], r = quad[(k + 2) % 4];
										convex = convex && SignOf((a[q] - a[p]) * (b[r] - b[q]) - (b[q] - b[p]) * (a[r] - a[q])) == way;
									}

									if (convex && !SlicerBentQuad(mesh->points[quad[0]], mesh->points[quad[1]], mesh->points[quad[2]], mesh->points[quad[3]]))
									{
										corners.assign(quad, quad + 4);
										used[s] = true;
									}

									break;
								}
							}
						}
					}

					PiecePolygon polygon = look;
					polygon.cornerCount = (int)corners.size();

					for (int k = 0; k < 4; k++)
					{
						polygon.corners[k] = PieceCorner();
					}

					for (int k = 0; k < polygon.cornerCount; k++)
					{
						polygon.corners[k].point = corners[(size_t)k];
						polygon.corners[k].u = placeOf[corners[(size_t)k]].first;
						polygon.corners[k].v = placeOf[corners[(size_t)k]].second;
					}

					made.push_back(polygon);
				}
			}

			std::vector<PiecePolygon> kept;

			for (size_t i = 0; i < mesh->polygons.size(); i++)
			{
				if (!(mesh->polygons[i].fromCut && mesh->polygons[i].capOfCut == cut))
				{
					kept.push_back(mesh->polygons[i]);
				}
			}

			kept.insert(kept.end(), made.begin(), made.end());
			*mesh = Compacted(mesh->points, kept);
		}

		// The mesh with every point that has the same place as an earlier one replaced by that one, a corner repeated next to itself taken out, and a
		// polygon left with fewer than 3 corners dropped: so two faces that meet at the same millimetres share their points
		PieceMesh Welded(PieceMesh const &mesh)
		{
			std::map<std::tuple<int32_t, int32_t, int32_t>, int32_t> first;
			std::vector<int32_t> same(mesh.points.size());

			for (size_t i = 0; i < mesh.points.size(); i++)
			{
				PiecePoint const &point = mesh.points[i];
				same[i] = first.emplace(std::make_tuple(point.x, point.y, point.z), (int32_t)i).first->second;
			}

			std::vector<PiecePolygon> polygons;

			for (PiecePolygon const &polygon : mesh.polygons)
			{
				PiecePolygon welded = polygon;
				welded.cornerCount = 0;

				for (int k = 0; k < polygon.cornerCount; k++)
				{
					PieceCorner corner = polygon.corners[k];
					corner.point = same[corner.point];

					if (welded.cornerCount == 0 || welded.corners[welded.cornerCount - 1].point != corner.point)
					{
						welded.corners[welded.cornerCount++] = corner;
					}
				}

				if (welded.cornerCount > 1 && welded.corners[0].point == welded.corners[welded.cornerCount - 1].point)
				{
					welded.cornerCount--;
				}

				if (welded.cornerCount >= 3)
				{
					polygons.push_back(welded);
				}
			}

			return Compacted(mesh.points, polygons);
		}

		// THE SOLID IS THE HULL (the auto-frag spec, 3.8: for a hollow or open shape, a rock and the like). The hull is what the cuts make cells
		// of, so every cut closes; the shape's own polygons, with the hull's faces over its holes (its skin), are cut by the same planes; each
		// piece is its cell's skin and its cell's caps.

		// Each face of the hull takes the look of the shape's polygon whose middle is nearest its own (its picture, type, flags and colour) and
		// that polygon's texels a millimetre, laid flat in the face's own plane with texel 0 at its lowest corner, as a cap is: so the cuts'
		// caps, which take their look from the faces they cross, show the shape's own pictures, and so do the faces drawn over its holes.
		void HullFacesLookLike(PieceMesh *hull, PieceMesh const &shape)
		{
			std::vector<std::array<double, 3>> middles;

			for (PiecePolygon const &polygon : shape.polygons)
			{
				std::array<double, 3> middle = { { 0, 0, 0 } };

				for (int k = 0; k < polygon.cornerCount; k++)
				{
					PiecePoint const &point = shape.points[polygon.corners[k].point];
					middle[0] += point.x / (double)polygon.cornerCount;
					middle[1] += point.y / (double)polygon.cornerCount;
					middle[2] += point.z / (double)polygon.cornerCount;
				}

				middles.push_back(middle);
			}

			for (PiecePolygon &face : hull->polygons)
			{
				PiecePoint const &a = hull->points[face.corners[0].point];
				PiecePoint const &b = hull->points[face.corners[1].point];
				PiecePoint const &c = hull->points[face.corners[2].point];
				double const middle[3] = { ((double)a.x + b.x + c.x) / 3, ((double)a.y + b.y + c.y) / 3, ((double)a.z + b.z + c.z) / 3 };
				size_t nearest = 0;
				double least = -1;

				for (size_t i = 0; i < middles.size(); i++)
				{
					double const d[3] = { middles[i][0] - middle[0], middles[i][1] - middle[1], middles[i][2] - middle[2] };
					double const away = d[0] * d[0] + d[1] * d[1] + d[2] * d[2];

					if (least < 0 || away < least)
					{
						least = away;
						nearest = i;
					}
				}

				PiecePolygon look = shape.polygons[nearest];
				look.cornerCount = 3;
				look.fromCut = false;
				look.capOfCut = -1;

				for (int k = 0; k < 4; k++)
				{
					look.corners[k] = PieceCorner();
				}

				for (int k = 0; k < 3; k++)
				{
					look.corners[k].point = face.corners[k].point;
				}

				double const u[3] = { (double)b.x - a.x, (double)b.y - a.y, (double)b.z - a.z };
				double const v[3] = { (double)c.x - a.x, (double)c.y - a.y, (double)c.z - a.z };
				double const n[3] = { u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0] };
				double const length = sqrt(n[0] * n[0] + n[1] * n[1] + n[2] * n[2]);

				if (look.picture >= 0 && length > 0)
				{
					double const unit[3] = { n[0] / length, n[1] / length, n[2] / length };
					double across[3], down[3];
					AxesAcross(unit, across, down);
					double const density = TexelsPerMillimetre(shape.points, shape.polygons[nearest]);
					double along[3], alongDown[3];

					for (int k = 0; k < 3; k++)
					{
						PiecePoint const &point = hull->points[face.corners[k].point];
						along[k] = point.x * across[0] + point.y * across[1] + point.z * across[2];
						alongDown[k] = point.x * down[0] + point.y * down[1] + point.z * down[2];
					}

					double const lowAcross = std::min(along[0], std::min(along[1], along[2]));
					double const highAcross = std::max(along[0], std::max(along[1], along[2]));
					double const lowDown = std::min(alongDown[0], std::min(alongDown[1], alongDown[2]));
					double const highDown = std::max(alongDown[0], std::max(alongDown[1], alongDown[2]));
					double const widest = std::max(highAcross - lowAcross, highDown - lowDown) * density;
					double const scale = widest > kMostTexel ? density * kMostTexel / widest : density;

					for (int k = 0; k < 3; k++)
					{
						look.corners[k].u = (float)((along[k] - lowAcross) * scale);
						look.corners[k].v = (float)((alongDown[k] - lowDown) * scale);
					}
				}

				face = look;
			}
		}

		// Whether the shape has a hole under a face of its hull: a line from just outside the face's middle, straight in, meets no polygon of the
		// shape, or meets one first from behind (the inside of its far wall: through an open bottom, or a bowl's mouth). Where it first meets
		// the shape's outside (the shape on the hull, or in a dent under it), the shape is there to be seen, and the face isn't drawn.
		bool HoleUnderHullFace(PieceMesh const &hull, PiecePolygon const &face, PieceMesh const &shape)
		{
			PiecePoint const &a = hull.points[face.corners[0].point];
			PiecePoint const &b = hull.points[face.corners[1].point];
			PiecePoint const &c = hull.points[face.corners[2].point];
			double const u[3] = { (double)b.x - a.x, (double)b.y - a.y, (double)b.z - a.z };
			double const v[3] = { (double)c.x - a.x, (double)c.y - a.y, (double)c.z - a.z };
			double const n[3] = { u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0] };
			double const length = sqrt(n[0] * n[0] + n[1] * n[1] + n[2] * n[2]);

			if (length == 0)
			{
				return false;
			}

			// from half a millimetre out, so a polygon of the shape lying on the face is met too
			double const out[3] = { n[0] / length, n[1] / length, n[2] / length };
			double const from[3] = { ((double)a.x + b.x + c.x) / 3 + out[0] * 0.5, ((double)a.y + b.y + c.y) / 3 + out[1] * 0.5,
				((double)a.z + b.z + c.z) / 3 + out[2] * 0.5 };
			double const way[3] = { -out[0], -out[1], -out[2] };
			double nearest = -1, facing = 0;

			for (PiecePolygon const &polygon : shape.polygons)
			{
				// the polygon's own outward way (the sum over its edges, so a 4-cornered one counts as a whole)
				double normal[3] = { 0, 0, 0 };

				for (int k = 0; k < polygon.cornerCount; k++)
				{
					PiecePoint const &p = shape.points[polygon.corners[k].point];
					PiecePoint const &q = shape.points[polygon.corners[(k + 1) % polygon.cornerCount].point];
					normal[0] += ((double)p.y - q.y) * ((double)p.z + q.z);
					normal[1] += ((double)p.z - q.z) * ((double)p.x + q.x);
					normal[2] += ((double)p.x - q.x) * ((double)p.y + q.y);
				}

				// where the line crosses each of its triangles (corner 0 with each next two), if it does
				for (int k = 1; k + 1 < polygon.cornerCount; k++)
				{
					PiecePoint const &p0 = shape.points[polygon.corners[0].point];
					PiecePoint const &p1 = shape.points[polygon.corners[k].point];
					PiecePoint const &p2 = shape.points[polygon.corners[k + 1].point];
					double const e1[3] = { (double)p1.x - p0.x, (double)p1.y - p0.y, (double)p1.z - p0.z };
					double const e2[3] = { (double)p2.x - p0.x, (double)p2.y - p0.y, (double)p2.z - p0.z };
					double const side[3] = { way[1] * e2[2] - way[2] * e2[1], way[2] * e2[0] - way[0] * e2[2], way[0] * e2[1] - way[1] * e2[0] };
					double const det = e1[0] * side[0] + e1[1] * side[1] + e1[2] * side[2];

					if (det == 0)
					{
						continue;   // the line runs along the triangle
					}

					double const t0[3] = { from[0] - p0.x, from[1] - p0.y, from[2] - p0.z };
					double const s = (t0[0] * side[0] + t0[1] * side[1] + t0[2] * side[2]) / det;
					double const q[3] = { t0[1] * e1[2] - t0[2] * e1[1], t0[2] * e1[0] - t0[0] * e1[2], t0[0] * e1[1] - t0[1] * e1[0] };
					double const r = (way[0] * q[0] + way[1] * q[1] + way[2] * q[2]) / det;
					double const t = (e2[0] * q[0] + e2[1] * q[1] + e2[2] * q[2]) / det;

					if (s >= 0 && r >= 0 && s + r <= 1 && t > 0 && (nearest < 0 || t < nearest))
					{
						nearest = t;
						facing = normal[0] * out[0] + normal[1] * out[1] + normal[2] * out[2];
					}
				}
			}

			return nearest < 0 || facing <= 0;
		}
	}

	bool PieceMeshFromShape(ShapeModel const &shape, std::vector<UvList> const &uvLists, PieceMesh *mesh, std::string *why)
	{
		*mesh = PieceMesh();
		why->clear();

		for (ShapePoint const &point : shape.points)
		{
			mesh->points.push_back(PiecePoint{ point.x, point.y, point.z });
		}

		for (size_t i = 0; i < shape.polygons.size(); i++)
		{
			ShapePolygon const &from = shape.polygons[i];

			if (from.cornerCount < 3 || from.cornerCount > 4)
			{
				*why = "polygon " + SlicerNumber((long long)i) + " has " + SlicerNumber(from.cornerCount) + " corners; a piece's polygons have 3 or 4 (the game's own)";
				*mesh = PieceMesh();
				return false;
			}

			PolygonUv uv;
			UvModelResult const read = ReadPolygonUv(shape, uvLists, (int32_t)i, &uv);

			if (read != UvModelResult::Ok)
			{
				*why = "polygon " + SlicerNumber((long long)i) + ": " + UvModelWords(read);
				*mesh = PieceMesh();
				return false;
			}

			PiecePolygon polygon;
			polygon.cornerCount = from.cornerCount;
			polygon.engineType = from.engineType;
			polygon.flags = from.flags;
			polygon.picture = uv.textured ? uv.pictureNumber : -1;
			polygon.colour = uv.textured ? 0 : from.colour;

			for (int k = 0; k < from.cornerCount; k++)
			{
				polygon.corners[k].point = from.corners[k];
				bool const placed = uv.textured && k < uv.uv.cornerCount;
				polygon.corners[k].u = placed ? uv.uv.corners[k].u : 0.0f;
				polygon.corners[k].v = placed ? uv.uv.corners[k].v : 0.0f;
			}

			mesh->polygons.push_back(polygon);
		}

		return true;
	}

	// CutMesh with the work it may still do (SliceShape's, or its own), and with gameCounts off, any number of points and polygons: a cell
	// SliceShape cuts may hold more than one piece may (the shape with its bent polygons split, or its hull); its work is bounded instead
	static bool CutMeshWorked(PieceMesh const &mesh, SlicePlane const &plane, bool closeCut, PieceMesh *front, PieceMesh *back,
		std::vector<CutLine> *lines, std::string *why, Work *work, bool gameCounts, bool capOpen, OpenCut *open)
	{
		*front = PieceMesh();
		*back = PieceMesh();
		lines->clear();
		why->clear();

		if (open != nullptr)
		{
			*open = OpenCut();
		}

		if (!work->Spend(8 * ((int64_t)mesh.points.size() + (int64_t)mesh.polygons.size())))
		{
			*why = kTooMuchWork;
			return false;
		}

		if (!MeshIsGood(mesh, why, gameCounts))
		{
			return false;
		}

		if (abs(plane.nx) > kMostPlaneNumber || abs(plane.ny) > kMostPlaneNumber || abs(plane.nz) > kMostPlaneNumber ||
			(plane.nx == 0 && plane.ny == 0 && plane.nz == 0) || plane.d > kFarthestPlaneD || plane.d < -kFarthestPlaneD)
		{
			*why = "the plane's numbers are outside what a cut takes";
			return false;
		}

		CutPoints cut;
		cut.points = mesh.points;

		for (PiecePoint const &point : mesh.points)
		{
			cut.sides.push_back(SlicerSide(plane, point));

			if (cut.sides.back() == 0)
			{
				cut.onPlaneAt.emplace(std::make_tuple(point.x, point.y, point.z), (int32_t)cut.sides.size() - 1);
			}
		}

		std::vector<PiecePolygon> frontPolygons, backPolygons;

		for (PiecePolygon const &polygon : mesh.polygons)
		{
			int above = 0, below = 0;

			for (int k = 0; k < polygon.cornerCount; k++)
			{
				int const sign = SignOf(cut.sides[polygon.corners[k].point]);
				above += sign > 0 ? 1 : 0;
				below += sign < 0 ? 1 : 0;
			}

			if (below == 0 && above == 0)
			{
				// a face lying in the plane goes to the side it doesn't face: its outside is toward the plane's front when the turn of its
				// corners agrees with the plane's normal, so the solid it closes is behind. Either way it is whole.
				PiecePoint const &a = mesh.points[polygon.corners[0].point];
				PiecePoint const &b = mesh.points[polygon.corners[1].point];
				PiecePoint const &c = mesh.points[polygon.corners[2].point];
				int64_t const ux = b.x - a.x, uy = b.y - a.y, uz = b.z - a.z;
				int64_t const vx = c.x - a.x, vy = c.y - a.y, vz = c.z - a.z;
				int64_t const facing = (uy * vz - uz * vy) * plane.nx + (uz * vx - ux * vz) * plane.ny + (ux * vy - uy * vx) * plane.nz;
				(facing > 0 ? backPolygons : frontPolygons).push_back(polygon);
				continue;
			}

			if (below == 0)
			{
				frontPolygons.push_back(polygon);
				continue;
			}

			if (above == 0)
			{
				backPolygons.push_back(polygon);
				continue;
			}

			// The plane crosses it: walk round its corners, each side keeping its own, and both the points made where an edge crosses
			std::vector<ListCorner> inFront, behind;
			bool frontSkipped = false, backSkipped = false;

			for (int k = 0; k < polygon.cornerCount; k++)
			{
				PieceCorner const &here = polygon.corners[k];
				PieceCorner const &there = polygon.corners[(k + 1) % polygon.cornerCount];
				int const sideHere = SignOf(cut.sides[here.point]);
				int const sideThere = SignOf(cut.sides[there.point]);

				if (sideHere >= 0)
				{
					inFront.push_back(ListCorner{ here, frontSkipped });
					frontSkipped = false;
				}
				else
				{
					frontSkipped = true;
				}

				if (sideHere <= 0)
				{
					behind.push_back(ListCorner{ here, backSkipped });
					backSkipped = false;
				}
				else
				{
					backSkipped = true;
				}

				if (sideHere * sideThere < 0)
				{
					PieceCorner made;
					made.point = PointOnEdge(&cut, here.point, there.point);
					PlaceOnEdge(cut, here, there, &made.u, &made.v);
					inFront.push_back(ListCorner{ made, frontSkipped });
					frontSkipped = false;
					behind.push_back(ListCorner{ made, backSkipped });
					backSkipped = false;
				}
			}

			if (frontSkipped && !inFront.empty())
			{
				inFront[0].afterOtherSide = true;
			}

			if (backSkipped && !behind.empty())
			{
				behind[0].afterOtherSide = true;
			}

			// The line the cut drew across this face: the front side's edge that went through the back
			for (size_t k = 0; k < inFront.size(); k++)
			{
				if (inFront[k].afterOtherSide)
				{
					ListCorner const &before = inFront[(k + inFront.size() - 1) % inFront.size()];
					lines->push_back(CutLine{ cut.points[before.corner.point], cut.points[inFront[k].corner.point] });
				}
			}

			AddPolygons(cut.points, inFront, polygon, &frontPolygons);
			AddPolygons(cut.points, behind, polygon, &backPolygons);
		}

		if (cut.landedOnAnEnd)
		{
			*why = "the plane passes within half a millimetre of a point, so a point it made would sit on another";
			lines->clear();
			return false;
		}

		if (closeCut && ClosedAndWoundAlike(mesh.polygons))
		{
			std::vector<bool> onPlane(cut.points.size());

			for (size_t i = 0; i < cut.points.size(); i++)
			{
				onPlane[i] = cut.sides[i] == 0;
			}

			std::vector<PiecePolygon> frontCaps, backCaps;

			// Both sides closed, or neither: a cut is never closed on one side only
			if (CapsFor(plane, cut, onPlane, frontPolygons, &frontCaps, work) && CapsFor(plane, cut, onPlane, backPolygons, &backCaps, work))
			{
				frontPolygons.insert(frontPolygons.end(), frontCaps.begin(), frontCaps.end());
				backPolygons.insert(backPolygons.end(), backCaps.begin(), backCaps.end());
			}
		}
		else if (closeCut && capOpen)
		{
			// an open shape's cut, closed where the shape has material (OpenCapsFor): the front's caps, and the same turned for the back
			std::vector<bool> onPlane(cut.points.size());

			for (size_t i = 0; i < cut.points.size(); i++)
			{
				onPlane[i] = cut.sides[i] == 0;
			}

			std::vector<PiecePolygon> frontCaps, backCaps;
			OpenCut made;

			if (OpenCapsFor(plane, &cut, onPlane, frontPolygons, &frontCaps, &backCaps, &made, work))
			{
				frontPolygons.insert(frontPolygons.end(), frontCaps.begin(), frontCaps.end());
				backPolygons.insert(backPolygons.end(), backCaps.begin(), backCaps.end());

				if (open != nullptr)
				{
					*open = made;
				}
			}
		}

		if (work->left < 0)
		{
			*why = kTooMuchWork;
			lines->clear();
			return false;
		}

		*front = Compacted(cut.points, frontPolygons);
		*back = Compacted(cut.points, backPolygons);
		return true;
	}

	bool CutMesh(PieceMesh const &mesh, SlicePlane const &plane, bool closeCut, PieceMesh *front, PieceMesh *back, std::vector<CutLine> *lines,
		std::string *why, bool capOpenShapes, OpenCut *open)
	{
		Work work{ kMostSlicerWork };
		return CutMeshWorked(mesh, plane, closeCut, front, back, lines, why, &work, true, capOpenShapes, open);
	}

	PieceMesh SlicerFlatAndConvex(PieceMesh const &mesh)
	{
		return FlatAndConvex(mesh);
	}

	PieceMesh SlicerJoinedCaps(PieceMesh const &mesh, int32_t cut)
	{
		PieceMesh joined = mesh;
		Work work{ kMostSlicerWork };
		JoinCapsOfOneCut(&joined, cut, &work);
		return work.left < 0 ? mesh : joined;
	}

	ShapePiece PieceAboutItsCentre(PieceMesh const &part)
	{
		ShapePiece piece;

		if (part.points.empty())
		{
			piece.place = PiecePoint{ 0, 0, 0 };
			return piece;
		}

		Box const box = SlicerBoxOf(part);
		piece.place.x = (int32_t)FloorHalf(box.low[0] + box.high[0]);
		piece.place.y = (int32_t)FloorHalf(box.low[1] + box.high[1]);
		piece.place.z = (int32_t)FloorHalf(box.low[2] + box.high[2]);
		piece.mesh = part;

		// A piece whose place comes out 0 0 0 at the level's scale is thrown from a random place in the parent's box, not from where it is
		// (kPlaceSafeAtEveryScale says how). So a piece whose middle is within 16 mm of the shape's origin along every axis is placed 16 mm from it
		// along y (lower, the game's y growing downward, or higher when its middle is above), and its points are moved the other way to match
		// (below): the same piece in the same place, with a place the game keeps at any scale.
		if (abs(piece.place.x) < kPlaceSafeAtEveryScale && abs(piece.place.y) < kPlaceSafeAtEveryScale && abs(piece.place.z) < kPlaceSafeAtEveryScale)
		{
			piece.place.y = piece.place.y < 0 ? -kPlaceSafeAtEveryScale : kPlaceSafeAtEveryScale;
		}

		for (PiecePoint &point : piece.mesh.points)
		{
			point.x -= piece.place.x;
			point.y -= piece.place.y;
			point.z -= piece.place.z;
		}

		return piece;
	}

	SliceResult SliceShape(PieceMesh const &shape, SliceSettings const &settings)
	{
		SliceResult result;
		Work work{ kMostSlicerWork };

		// A slice that runs out of work is refused, whatever it had made by then (nothing is half done)
		auto const tooMuchWork = [&]() {
			SliceResult refused;
			refused.refused = "the shape is too big to cut into " + SlicerNumber(settings.pieces) + " pieces while the editor waits (it would take more than the " +
				SlicerNumber(kMostSlicerWork) + " steps one slice may): fewer pieces, or a shape with fewer polygons";
			refused.openShell = result.openShell;
			refused.hullDip = result.hullDip;
			refused.work = kMostSlicerWork - work.left;
			return refused;
		};

		if (settings.pattern != SlicePattern::Planes)
		{
			result.refused = "that pattern isn't made yet";
			return result;
		}

		if (settings.pieces < 2 || settings.pieces > kMostPieces)
		{
			result.refused = "the number of pieces is " + SlicerNumber(settings.pieces) + "; it may be 2 to " + SlicerNumber(kMostPieces) + " (the most one break makes)";
			return result;
		}

		if (settings.offCentre < 0 || settings.offCentre > 90)
		{
			result.refused = "how far off the middle a cut may pass is " + SlicerNumber(settings.offCentre) + "%; it may be 0 to 90%";
			return result;
		}

		if (settings.thinnest < 0 || settings.thinnest > kFarthestPiecePlace)
		{
			result.refused = "the thinnest piece is " + SlicerNumber(settings.thinnest) + " mm; it may be 0 to " + SlicerNumber(kFarthestPiecePlace);
			return result;
		}

		std::string why;

		if (!MeshIsGood(shape, &why))
		{
			result.refused = why;
			return result;
		}

		if (!work.Spend(16 * ((int64_t)shape.points.size() + (int64_t)shape.polygons.size())))
		{
			return tooMuchWork();
		}

		PieceMesh const whole = FlatAndConvex(Welded(shape));

		if (whole.polygons.empty())
		{
			result.refused = "the shape has no polygon with an area";
			return result;
		}

		result.openShell = !ClosedAndWoundAlike(whole.polygons);

		// The solid is the hull (settings.solidIsTheHull): the cells are cut from the shape's convex hull, and the shape's skin (its own
		// polygons, and the hull's faces over its holes) is cut by the same planes, alongside; skins[i] is cell i's
		PieceMesh solid = whole;
		std::vector<PieceMesh> skins;

		if (settings.solidIsTheHull)
		{
			std::vector<PiecePoint> used;   // the points the shape's polygons use
			std::vector<bool> taken(whole.points.size(), false);

			for (PiecePolygon const &polygon : whole.polygons)
			{
				for (int k = 0; k < polygon.cornerCount; k++)
				{
					if (!taken[(size_t)polygon.corners[k].point])
					{
						taken[(size_t)polygon.corners[k].point] = true;
						used.push_back(whole.points[(size_t)polygon.corners[k].point]);
					}
				}
			}

			PieceMesh hull;

			// the hull's work: each point added looks at every face made so far
			if (!work.Spend((int64_t)used.size() * (int64_t)used.size()))
			{
				return tooMuchWork();
			}

			if (!ShapeHullOf(used, &hull, &why))
			{
				result.refused = why;
				result.work = kMostSlicerWork - work.left;
				return result;
			}

			// how far it dips (every point of the shape against every face of the hull), and the hull's looks and holes (every face against
			// every polygon of the shape, twice)
			if (!work.Spend(((int64_t)whole.points.size() + 2 * (int64_t)whole.polygons.size()) * (int64_t)hull.polygons.size()))
			{
				return tooMuchWork();
			}

			// How far the hull stands out past the shape where it dips in: its cut faces stand that far out past the surface there. More than
			// half the shape's smallest size is refused, more than 2 mm is said (below) (ours, 2026-12-18).
			result.hullDip = ShapeHullGap(hull, whole);
			Box const box = SlicerBoxOf(whole);
			int64_t const smallest = std::min(box.high[0] - box.low[0], std::min(box.high[1] - box.low[1], box.high[2] - box.low[2]));

			if (result.hullDip > 0.5 * (double)smallest)
			{
				result.refused = "the shape dips up to " + SlicerNumber((long long)ceil(result.hullDip)) + " mm under its hull, more than half its smallest size (" +
					SlicerNumber(smallest) + " mm): the hull's pieces would stand that far out past it. The solid-is-the-hull style is for rocks and "
					"shapes like them, not for deep hollows";
				result.work = kMostSlicerWork - work.left;
				return result;
			}

			HullFacesLookLike(&hull, whole);
			PieceMesh skin = whole;

			for (PiecePolygon const &face : hull.polygons)
			{
				if (HoleUnderHullFace(hull, face, whole))
				{
					PiecePolygon filler = face;

					for (int k = 0; k < 3; k++)
					{
						filler.corners[k].point = (int32_t)skin.points.size();
						skin.points.push_back(hull.points[(size_t)face.corners[k].point]);
					}

					skin.polygons.push_back(filler);
				}
			}

			if (!work.Spend(8 * ((int64_t)skin.points.size() + (int64_t)skin.polygons.size())))
			{
				return tooMuchWork();
			}

			solid = hull;
			skins.push_back(Welded(skin));
		}

		// The pieces are the cells the cuts make: the whole shape is the first one, and each cut splits the biggest cell in two. A cell may hold
		// several separate bits (a dome and the rim beside it, cut by the same planes): they fly as one piece, as the bits of one rock
		// would. So the shape always gives exactly the number asked for, and a shape made of many separate bits is still cut.
		std::vector<PieceMesh> parts(1, solid);
		std::vector<CutLine> cutLines;
		Numbers numbers(settings.seed);
		int cuts = 0;
		int openCutsCrossed = 0, openCutsWithAHole = 0, openCutsMixed = 0, openCutsOther = 0;   // an open shape's cuts left open (capOpenShapes), by why

		while ((int)parts.size() < settings.pieces)
		{
			if (++cuts > kMostCuts)
			{
				result.refused = "the shape couldn't be cut into " + SlicerNumber(settings.pieces) + " pieces";
				return result;
			}

			// the biggest part so far, by its box (the first of equals)
			size_t target = 0;
			double biggest = -1;

			for (size_t i = 0; i < parts.size(); i++)
			{
				if (!work.Spend((int64_t)parts[i].points.size()))
				{
					return tooMuchWork();
				}

				Box const box = SlicerBoxOf(parts[i]);
				double const size = (double)(box.high[0] - box.low[0] + 1) * (double)(box.high[1] - box.low[1] + 1) * (double)(box.high[2] - box.low[2] + 1);

				if (size > biggest)
				{
					biggest = size;
					target = i;
				}
			}

			bool done = false;

			// The cut taken: its two sides become two cells, and the caps it made are said to be its own, for joining them once the pieces
			// are cut
			auto const take = [&](PieceMesh front, PieceMesh back, std::vector<CutLine> const &lines, PieceMesh const &skinFront, PieceMesh const &skinBack) {
				for (PieceMesh *side : { &front, &back })
				{
					for (PiecePolygon &polygon : side->polygons)
					{
						polygon.capOfCut = polygon.fromCut && polygon.capOfCut < 0 ? cuts : polygon.capOfCut;
					}
				}

				parts[target] = front;
				parts.insert(parts.begin() + (long)target + 1, back);
				cutLines.insert(cutLines.end(), lines.begin(), lines.end());

				if (!skins.empty())
				{
					skins[target] = skinFront;
					skins.insert(skins.begin() + (long)target + 1, skinBack);
				}

				done = true;
			};

			// A closed cell stays closed: a cut whose caps don't close both its sides is taken only when none of the planes tried does. Points
			// are whole millimetres, so where a cut passes within a millimetre of an earlier cut's corner, its cut face can meet the earlier cap
			// through a sliver no cap covers (Area52's lockers, shape 637: three points a millimetre apart that the cut's two numbers see as one
			// line); every later cut of that cell would then be left open too.
			if (!work.Spend(8 * (int64_t)parts[target].polygons.size()))
			{
				return tooMuchWork();
			}

			bool const closedCell = settings.closeCuts && ClosedAndWoundAlike(parts[target].polygons);
			bool haveOpenCut = false;
			bool sawThin = false;    // a plane was passed over for leaving a part too thin
			std::string notCut;      // else why the last plane passed over was
			PieceMesh openFront, openBack, openSkinFront, openSkinBack;
			std::vector<CutLine> openLines;

			for (int attempt = 0; attempt < kPlanesTriedForOneCut && !done; attempt++)
			{
				if (!work.Spend((int64_t)parts[target].points.size()))
				{
					return tooMuchWork();
				}

				SlicePlane const plane = ChoosePlane(&numbers, SlicerBoxOf(parts[target]), settings.offCentre);
				PieceMesh front, back;
				std::vector<CutLine> lines;
				OpenCut openCut;
				bool const cut = CutMeshWorked(parts[target], plane, settings.closeCuts, &front, &back, &lines, &why, &work, false,
					settings.capOpenShapes && !settings.solidIsTheHull, &openCut);

				if (work.left < 0)
				{
					return tooMuchWork();
				}

				if (!cut || front.polygons.empty() || back.polygons.empty())
				{
					notCut = cut ? notCut : why;
					continue;
				}

				// a pane of one polygon stays glass: each of its parts is one polygon too
				if (parts[target].polygons.size() == 1 && (front.polygons.size() != 1 || back.polygons.size() != 1))
				{
					continue;
				}

				if (!work.Spend(16 * ((int64_t)front.points.size() + (int64_t)front.polygons.size() + (int64_t)back.points.size() + (int64_t)back.polygons.size())))
				{
					return tooMuchWork();
				}

				bool const thin = LeftASliver(plane, front, settings.thinnest) || LeftASliver(plane, back, settings.thinnest);
				bool tooBig = false;

				// each cell is a piece (but with the solid as the hull: its piece is its skin and caps, measured once they are made, below)
				for (PieceMesh const *part : { &front, &back })
				{
					tooBig = tooBig || (skins.empty() && (part->points.size() > (size_t)kMostPiecePoints || part->polygons.size() > (size_t)kMostPiecePolygons));
				}

				if (thin || tooBig)
				{
					sawThin = sawThin || thin;
					notCut = tooBig ? "a part would have more points or polygons than the game takes in one piece (" + SlicerNumber(kMostPiecePoints) + " and " +
						SlicerNumber(kMostPiecePolygons) + ")" : notCut;
					continue;
				}

				// with the solid as the hull, the cell's skin is cut by the same plane (an open cut: the cell's caps close it), and its cut is the
				// line drawn on the shape
				PieceMesh skinFront, skinBack;

				if (!skins.empty() && !skins[target].polygons.empty())
				{
					std::vector<CutLine> skinLines;
					std::string skinWhy;

					bool const skinCut = CutMeshWorked(skins[target], plane, false, &skinFront, &skinBack, &skinLines, &skinWhy, &work, false, false, nullptr);

					if (work.left < 0)
					{
						return tooMuchWork();
					}

					if (!skinCut)
					{
						notCut = skinWhy;
						continue;
					}

					lines = skinLines;
				}

				if (closedCell && !(ClosedAndWoundAlike(front.polygons) && ClosedAndWoundAlike(back.polygons)))
				{
					if (!haveOpenCut)
					{
						haveOpenCut = true;
						openFront = front;
						openBack = back;
						openLines = lines;
						openSkinFront = skinFront;
						openSkinBack = skinBack;
					}

					continue;
				}

				if (openCut.edges > 0)
				{
					result.openShapeCuts++;
					result.openShapeCutsWithASeam += openCut.crossings > 0 ? 1 : 0;

					if (openCut.edgesLeftOpen > 0)
					{
						result.openShapeCutsLeftOpen++;
						openCutsCrossed += openCut.crossed ? 1 : 0;
						openCutsWithAHole += openCut.hole ? 1 : 0;
						openCutsMixed += openCut.mixed ? 1 : 0;
						openCutsOther += openCut.crossed || openCut.hole || openCut.mixed ? 0 : 1;
					}
				}

				take(front, back, lines, skinFront, skinBack);
			}

			if (!done && haveOpenCut)
			{
				take(openFront, openBack, openLines, openSkinFront, openSkinBack);
			}

			// no plane cut it: said as why, when no plane was passed over for thinness
			if (!done)
			{
				result.refused = sawThin || notCut.empty() ? "no cut of the biggest piece left every part at least " + SlicerNumber(settings.thinnest) +
					" mm thick: try another seed, fewer pieces, or a smaller thinnest" : "no plane tried could cut the biggest piece (" + notCut +
					"): try another seed, or fewer pieces";
				result.work = kMostSlicerWork - work.left;
				return result;
			}
		}

		for (size_t i = 0; i < parts.size(); i++)
		{
			PieceMesh const &part = parts[i];
			PieceMesh joined = part;

			for (PiecePolygon const &polygon : part.polygons)
			{
				result.capPolygonsAsCut += polygon.fromCut ? 1 : 0;
			}

			for (int32_t cut = 1; settings.joinCaps && cut <= cuts; cut++)
			{
				JoinCapsOfOneCut(&joined, cut, &work);
			}

			if (work.left < 0)
			{
				return tooMuchWork();
			}

			for (PiecePolygon const &polygon : joined.polygons)
			{
				result.capPolygons += polygon.fromCut ? 1 : 0;
			}

			// with the solid as the hull, the piece is its cell's skin and its cell's caps (the hull's own faces were only the cell's walls)
			if (!skins.empty())
			{
				PieceMesh piece = skins[i];
				int32_t const first = (int32_t)piece.points.size();
				piece.points.insert(piece.points.end(), joined.points.begin(), joined.points.end());

				for (PiecePolygon polygon : joined.polygons)
				{
					if (polygon.fromCut)
					{
						for (int k = 0; k < polygon.cornerCount; k++)
						{
							polygon.corners[k].point += first;
						}

						piece.polygons.push_back(polygon);
					}
				}

				if (!work.Spend(8 * ((int64_t)piece.points.size() + (int64_t)piece.polygons.size())))
				{
					return tooMuchWork();
				}

				joined = Welded(piece);

				if (joined.points.size() > (size_t)kMostPiecePoints || joined.polygons.size() > (size_t)kMostPiecePolygons)
				{
					SliceResult refused;
					refused.refused = "a piece would have " + SlicerNumber((long long)joined.points.size()) + " points and " +
						SlicerNumber((long long)joined.polygons.size()) + " polygons; the game takes at most " + SlicerNumber(kMostPiecePoints) + " and " +
						SlicerNumber(kMostPiecePolygons) + ": fewer pieces, or a shape with fewer polygons";
					refused.openShell = result.openShell;
					refused.hullDip = result.hullDip;
					return refused;
				}
			}

			result.pieces.push_back(PieceAboutItsCentre(joined));

			// The game cuts every texture place to a whole number when it loads it (chunk_load.cpp, (int) of each u and v), and every stock
			// piece's are whole: the slicer gives whole ones itself, the nearest, so what the editor shows is what the game draws.
			for (PiecePolygon &polygon : result.pieces.back().mesh.polygons)
			{
				for (int k = 0; k < polygon.cornerCount; k++)
				{
					polygon.corners[k].u = (float)floor((double)polygon.corners[k].u + 0.5);
					polygon.corners[k].v = (float)floor((double)polygon.corners[k].v + 0.5);
				}
			}
		}

		// More polygons than stock's pieces have is said, never refused: only the game's own limits refuse (above). Stock's pieces: the middle
		// one 12 polygons, nine in ten 24 or fewer, the most 60; the auto-frag spec's own marks are 60 a piece and 1,200 in all.
		int most = 0, over = 0, all = 0;

		for (ShapePiece const &piece : result.pieces)
		{
			int const polygons = (int)piece.mesh.polygons.size();
			most = std::max(most, polygons);
			over += polygons > kPiecePolygonsLikeStock ? 1 : 0;
			all += polygons;
		}

		if (over > 0 || all > kAllPiecePolygonsLikeStock)
		{
			result.warning = SlicerNumber(over) + " of the " + SlicerNumber((long long)result.pieces.size()) + " pieces have more than " +
				SlicerNumber(kPiecePolygonsLikeStock) + " polygons (the most " + SlicerNumber(most) + "), " + SlicerNumber(all) + " in all" +
				(all > kAllPiecePolygonsLikeStock ? ", more than " + SlicerNumber(kAllPiecePolygonsLikeStock) : std::string()) +
				": stock's pieces have 12 in the middle, nine in ten 24 or fewer, 60 at the most. Fewer pieces, or a shape with fewer polygons, make fewer.";
		}

		// An open shape's cut left open is always said (capOpenShapes): how many, and where
		if (result.openShapeCutsLeftOpen > 0)
		{
			std::vector<std::string> where;

			if (openCutsCrossed > 0)
			{
				where.push_back(SlicerNumber(openCutsCrossed) + " where the shape's polygons pass through each other");
			}

			if (openCutsWithAHole > 0)
			{
				where.push_back(SlicerNumber(openCutsWithAHole) + " where the cut face would have a hole in it (a wall all round a room, cut level), not closed in this version");
			}

			if (openCutsMixed > 0)
			{
				where.push_back(SlicerNumber(openCutsMixed) + " where walls meet inside each other (three or more faces on one edge), so which side is solid is unclear");
			}

			if (openCutsOther > 0)
			{
				where.push_back(SlicerNumber(openCutsOther) + " where a wall has no thickness, or the cut has nothing behind it to fill");
			}

			std::string listed;

			for (size_t i = 0; i < where.size(); i++)
			{
				listed += (i == 0 ? "" : "; ") + where[i];
			}

			result.warning += std::string(result.warning.empty() ? "" : " ") + SlicerNumber(result.openShapeCutsLeftOpen) + " of the " +
				SlicerNumber(result.openShapeCuts) + " cuts through the open shape were left open, all or in part: " + listed + ".";
		}

		// A cut closed across a crossing is always said too: its caps have a point the shape's own faces don't (a seam)
		if (result.openShapeCutsWithASeam > 0)
		{
			result.warning += std::string(result.warning.empty() ? "" : " ") + SlicerNumber(result.openShapeCutsWithASeam) +
				(result.openShapeCutsWithASeam == 1 ? " cut" : " cuts") + " through the open shape crossed where two walls pass through each other, and " +
				(result.openShapeCutsWithASeam == 1 ? "was" : "were") + " closed with a point added there that the walls' own faces don't have: a seam " +
				"between the cap and those faces, within a millimetre.";
		}

		if (settings.solidIsTheHull && result.hullDip > 2.0)
		{
			result.warning += std::string(result.warning.empty() ? "" : " ") + "The shape dips up to " + SlicerNumber((long long)ceil(result.hullDip)) +
				" mm under its hull: the pieces' cut faces stand out past its surface by up to that much there.";
		}

		result.cutLines = cutLines;
		result.work = kMostSlicerWork - work.left;
		return result;
	}
}
