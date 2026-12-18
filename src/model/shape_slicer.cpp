// shape_slicer.cpp: breaks a shape into pieces with straight cuts (shape_slicer.h says what and why). Written 2026-12-18 for AVP_OpenInteng.
// AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".

#include "shape_slicer.h"

#include <math.h>
#include <stdint.h>
#include <stdlib.h>

#include <algorithm>
#include <map>
#include <tuple>
#include <utility>

#include "real_numbers.h"   // IsRealNumber, by the bits: the editor is built with /fp:fast, which may take isfinite as always true

namespace model
{
	namespace
	{
		// The farthest a plane's d may be: a point within the farthest place, times plane numbers within kMostPlaneNumber, sums to at most this.
		// A plane past it misses every point, and keeping d within it keeps every sum below, and every product with a point's difference, in 64 bits.
		int64_t const kFarthestPlaneD = 3LL * kMostPlaneNumber * kFarthestPiecePlace;

		// How many planes are tried for one cut before the slicer gives up, and how many cuts it makes at most
		int const kPlanesTriedForOneCut = 64;
		int const kMostCuts = 2 * kMostPieces;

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
		bool MeshIsGood(PieceMesh const &mesh, std::string *why)
		{
			if (mesh.points.empty() || mesh.polygons.empty())
			{
				*why = "the shape has no points or no polygons";
				return false;
			}

			if (mesh.points.size() > (size_t)kMostPiecePoints || mesh.polygons.size() > (size_t)kMostPiecePolygons)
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

			int32_t const number = (int32_t)cut->points.size();
			cut->points.push_back(made);
			cut->sides.push_back(0);
			cut->made[std::make_pair(low, high)] = number;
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
		void AddPolygons(std::vector<PiecePoint> const &points, std::vector<ListCorner> const &list, PiecePolygon const &from, std::vector<PiecePolygon> *to)
		{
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
		bool LoopAsTriangles(std::vector<int32_t> loop, std::vector<int64_t> const &a, std::vector<int64_t> const &b, std::vector<int32_t> *triangles)
		{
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

					if (SignOf(Cross2(a[p], b[p], a[c], b[c], a[n], b[n])) != way)
					{
						continue;   // a corner turned the other way, or on a line: not an ear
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

		// The caps that close one side's cut: the side's edges on the plane that no polygon of the side meets the other way round are the hole; each
		// closed loop of them, the other way round, is cut into triangles. False (and no caps) when the edges don't make simple closed loops, or one
		// loop lies inside another (a cut with a hole is left open in this first version).
		bool CapsFor(SlicePlane const &plane, CutPoints const &cut, std::vector<bool> const &onPlane, std::vector<PiecePolygon> const &side,
			std::vector<PiecePolygon> *caps)
		{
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
			std::vector<size_t> sources;
			std::map<int32_t, bool> used;

			for (auto const &start : next)
			{
				if (used[start.first])
				{
					continue;
				}

				std::vector<int32_t> loop;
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

					at = step->second.first;
				}

				if (at != start.first || loop.size() < 3)
				{
					return false;
				}

				loops.push_back(loop);
				sources.push_back(next.find(start.first)->second.second);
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
					if (i != j && InsideLoop(loops[j], a, b, a[loops[i][0]], b[loops[i][0]]))
					{
						return false;
					}
				}
			}

			for (size_t i = 0; i < loops.size(); i++)
			{
				std::vector<int32_t> triangles;

				if (!LoopAsTriangles(loops[i], a, b, &triangles))
				{
					return false;
				}

				PiecePolygon const &from = side[sources[i]];
				double const density = from.picture >= 0 ? TexelsPerMillimetre(cut.points, from) : 0;
				int64_t lowA = a[loops[i][0]], lowB = b[loops[i][0]], highA = lowA, highB = lowB;

				for (int32_t p : loops[i])
				{
					lowA = std::min(lowA, a[p]);
					lowB = std::min(lowB, b[p]);
					highA = std::max(highA, a[p]);
					highB = std::max(highB, b[p]);
				}

				double const widest = (double)std::max(highA - lowA, highB - lowB) * density;
				double const scale = widest > kMostTexel ? density * kMostTexel / widest : density;

				for (size_t t = 0; t + 2 < triangles.size(); t += 3)
				{
					PiecePolygon cap = from;
					cap.cornerCount = 3;
					cap.fromCut = true;

					for (int k = 0; k < 3; k++)
					{
						int32_t const p = triangles[t + (size_t)k];
						cap.corners[k].point = p;
						cap.corners[k].u = (float)((double)(a[p] - lowA) * scale);
						cap.corners[k].v = (float)((double)(b[p] - lowB) * scale);
					}

					cap.corners[3] = PieceCorner();
					caps->push_back(cap);
				}
			}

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

	bool CutMesh(PieceMesh const &mesh, SlicePlane const &plane, bool closeCut, PieceMesh *front, PieceMesh *back, std::vector<CutLine> *lines,
		std::string *why)
	{
		*front = PieceMesh();
		*back = PieceMesh();
		lines->clear();
		why->clear();

		if (!MeshIsGood(mesh, why))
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
			if (CapsFor(plane, cut, onPlane, frontPolygons, &frontCaps) && CapsFor(plane, cut, onPlane, backPolygons, &backCaps))
			{
				frontPolygons.insert(frontPolygons.end(), frontCaps.begin(), frontCaps.end());
				backPolygons.insert(backPolygons.end(), backCaps.begin(), backCaps.end());
			}
		}

		*front = Compacted(cut.points, frontPolygons);
		*back = Compacted(cut.points, backPolygons);
		return true;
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

		PieceMesh const whole = Welded(shape);

		if (whole.polygons.empty())
		{
			result.refused = "the shape has no polygon with an area";
			return result;
		}

		result.openShell = !ClosedAndWoundAlike(whole.polygons);

		std::vector<PieceMesh> parts = SlicerApart(whole);
		std::vector<CutLine> cutLines;
		Numbers numbers(settings.seed);
		int cuts = 0;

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
				Box const box = SlicerBoxOf(parts[i]);
				double const size = (double)(box.high[0] - box.low[0] + 1) * (double)(box.high[1] - box.low[1] + 1) * (double)(box.high[2] - box.low[2] + 1);

				if (size > biggest)
				{
					biggest = size;
					target = i;
				}
			}

			bool done = false;

			for (int attempt = 0; attempt < kPlanesTriedForOneCut && !done; attempt++)
			{
				SlicePlane const plane = ChoosePlane(&numbers, SlicerBoxOf(parts[target]), settings.offCentre);
				PieceMesh front, back;
				std::vector<CutLine> lines;

				if (!CutMesh(parts[target], plane, settings.closeCuts, &front, &back, &lines, &why) || front.polygons.empty() || back.polygons.empty())
				{
					continue;
				}

				// a pane of one polygon stays glass: each of its parts is one polygon too
				if (parts[target].polygons.size() == 1 && (front.polygons.size() != 1 || back.polygons.size() != 1))
				{
					continue;
				}

				std::vector<PieceMesh> made = SlicerApart(front);
				std::vector<PieceMesh> const madeBehind = SlicerApart(back);
				made.insert(made.end(), madeBehind.begin(), madeBehind.end());
				bool good = true;

				for (PieceMesh const &part : made)
				{
					good = good && Thickness(plane, part) >= settings.thinnest && part.points.size() <= (size_t)kMostPiecePoints &&
						part.polygons.size() <= (size_t)kMostPiecePolygons;
				}

				if (!good)
				{
					continue;
				}

				parts.erase(parts.begin() + (long)target);
				parts.insert(parts.begin() + (long)target, made.begin(), made.end());
				cutLines.insert(cutLines.end(), lines.begin(), lines.end());
				done = true;
			}

			if (!done)
			{
				result.refused = "no cut of the biggest piece left every part at least " + SlicerNumber(settings.thinnest) +
					" mm thick: try another seed, fewer pieces, or a smaller thinnest";
				return result;
			}
		}

		if ((int)parts.size() > kMostPieces)
		{
			result.refused = "the cuts made " + SlicerNumber((long long)parts.size()) + " pieces; one break makes at most " + SlicerNumber(kMostPieces);
			return result;
		}

		for (PieceMesh const &part : parts)
		{
			result.pieces.push_back(PieceAboutItsCentre(part));
		}

		result.cutLines = cutLines;
		return result;
	}
}
