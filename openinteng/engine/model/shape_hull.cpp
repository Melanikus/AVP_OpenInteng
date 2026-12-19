// shape_hull.cpp: the convex hull of a shape's points (shape_hull.h says what it is for). Written 2026-12-18 for AVP_OpenInteng.
// AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".

#include "shape_hull.h"

#include <math.h>

#include <algorithm>
#include <array>
#include <map>
#include <set>
#include <tuple>
#include <utility>

namespace model
{
	namespace
	{
		// A big whole number is carried as high * 2^26 + low, as a sum on paper is carried in columns
		int64_t const kShapeHullColumn = (int64_t)1 << 26;

		// value / 2^26, rounded down (toward minus infinity, so the part left over is never negative)
		int64_t ShapeHullColumnsOf(int64_t value)
		{
			return value >= 0 ? value / kShapeHullColumn : -((-value + kShapeHullColumn - 1) / kShapeHullColumn);
		}

		bool ShapeHullPlaceIsInRange(PiecePoint const &point)
		{
			return point.x >= -kFarthestPiecePlace && point.x <= kFarthestPiecePlace && point.y >= -kFarthestPiecePlace && point.y <= kFarthestPiecePlace &&
				point.z >= -kFarthestPiecePlace && point.z <= kFarthestPiecePlace;
		}
	}

	int ShapeHullSideOf(PiecePoint const &a, PiecePoint const &b, PiecePoint const &c, PiecePoint const &p)
	{
		// Each difference is at most 2^25 (two points within 2^24 of the middle), so each number of the face's normal, a difference of two
		// products of differences, is at most 2^51: whole in 64 bits.
		int64_t const u[3] = { (int64_t)b.x - a.x, (int64_t)b.y - a.y, (int64_t)b.z - a.z };
		int64_t const v[3] = { (int64_t)c.x - a.x, (int64_t)c.y - a.y, (int64_t)c.z - a.z };
		int64_t const w[3] = { (int64_t)p.x - a.x, (int64_t)p.y - a.y, (int64_t)p.z - a.z };
		int64_t const n[3] = { u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0] };

		// w . n could reach 2^78, past 64 bits. So each number of n is split in two columns, n = high * 2^26 + low with low from 0 to 2^26 - 1:
		// each product is then at most 2^51, and three of them added at most 2^53.
		int64_t high = 0, low = 0;

		for (int k = 0; k < 3; k++)
		{
			int64_t const nHigh = ShapeHullColumnsOf(n[k]);
			int64_t const nLow = n[k] - nHigh * kShapeHullColumn;
			high += w[k] * nHigh;
			low += w[k] * nLow;
		}

		// the low column's own carry moves into the high one, so low is from 0 to 2^26 - 1 and the sign is high's, or low's when high is 0
		int64_t const carry = ShapeHullColumnsOf(low);
		high += carry;
		low -= carry * kShapeHullColumn;
		return high > 0 ? 1 : (high < 0 ? -1 : (low > 0 ? 1 : 0));
	}

	bool ShapeHullOf(std::vector<PiecePoint> const &points, PieceMesh *hull, std::string *why)
	{
		*hull = PieceMesh();
		std::vector<PiecePoint> places;   // each different place once, in the order first met
		std::set<std::tuple<int32_t, int32_t, int32_t>> seen;

		for (PiecePoint const &point : points)
		{
			if (!ShapeHullPlaceIsInRange(point))
			{
				*why = "a point is past the game's farthest place (" + std::to_string(kFarthestPiecePlace) + " mm from the middle)";
				return false;
			}

			if (seen.insert(std::make_tuple(point.x, point.y, point.z)).second)
			{
				places.push_back(point);

				if (places.size() > (size_t)kMostHullPoints)
				{
					*why = "the shape has more than " + std::to_string(kMostHullPoints) + " different points, the most a hull is made of here";
					return false;
				}
			}
		}

		std::string const flat = "the shape is flat (all its points lie in one plane): it has no solid inside it to break";

		if (places.size() < 4)
		{
			*why = places.empty() ? std::string("the shape has no points") : flat;
			return false;
		}

		// Four points not in one plane to start from: the first, the second, the first not on the line through those two, and the first not in
		// the plane through those three
		size_t third = 0, fourth = 0;

		for (size_t k = 2; k < places.size() && third == 0; k++)
		{
			int64_t const u[3] = { (int64_t)places[1].x - places[0].x, (int64_t)places[1].y - places[0].y, (int64_t)places[1].z - places[0].z };
			int64_t const v[3] = { (int64_t)places[k].x - places[0].x, (int64_t)places[k].y - places[0].y, (int64_t)places[k].z - places[0].z };

			if (u[1] * v[2] - u[2] * v[1] != 0 || u[2] * v[0] - u[0] * v[2] != 0 || u[0] * v[1] - u[1] * v[0] != 0)
			{
				third = k;
			}
		}

		for (size_t k = third + 1; third != 0 && k < places.size() && fourth == 0; k++)
		{
			if (ShapeHullSideOf(places[0], places[1], places[third], places[k]) != 0)
			{
				fourth = k;
			}
		}

		if (fourth == 0)
		{
			*why = flat;
			return false;
		}

		// The faces so far, and which face holds each edge going round it (an edge a -> b of one face is b -> a of the face beside it)
		std::vector<std::array<int32_t, 3>> faces;
		std::vector<bool> alive;
		std::map<std::pair<int32_t, int32_t>, size_t> holder;

		auto const add = [&](int32_t a, int32_t b, int32_t c) {
			faces.push_back({ { a, b, c } });
			alive.push_back(true);
			holder[std::make_pair(a, b)] = faces.size() - 1;
			holder[std::make_pair(b, c)] = faces.size() - 1;
			holder[std::make_pair(c, a)] = faces.size() - 1;
		};

		// the first four: each face turned so the fourth point is behind it
		int32_t const start[4] = { 0, 1, (int32_t)third, (int32_t)fourth };
		int const sets[4][4] = { { 0, 1, 2, 3 }, { 0, 1, 3, 2 }, { 0, 2, 3, 1 }, { 1, 2, 3, 0 } };

		for (int f = 0; f < 4; f++)
		{
			int32_t const a = start[sets[f][0]], b = start[sets[f][1]], c = start[sets[f][2]], other = start[sets[f][3]];

			if (ShapeHullSideOf(places[a], places[b], places[c], places[other]) > 0)
			{
				add(a, c, b);
			}
			else
			{
				add(a, b, c);
			}
		}

		// Each other point in turn: the faces it is in front of are the ones it sees; they go, and the edge round them (where a face it sees
		// meets one it doesn't) is joined to the point by new faces. A point that sees no face is inside, or on the surface, and changes nothing.
		std::vector<char> sees;

		for (size_t k = 2; k < places.size(); k++)
		{
			if (k == third || k == fourth)
			{
				continue;
			}

			PiecePoint const &p = places[k];
			sees.assign(faces.size(), 0);
			bool any = false;

			for (size_t f = 0; f < faces.size(); f++)
			{
				if (alive[f] && ShapeHullSideOf(places[faces[f][0]], places[faces[f][1]], places[faces[f][2]], p) > 0)
				{
					sees[f] = 1;
					any = true;
				}
			}

			if (!any)
			{
				continue;
			}

			std::vector<std::pair<int32_t, int32_t>> rim;

			for (size_t f = 0; f < faces.size(); f++)
			{
				for (int e = 0; sees[f] && e < 3; e++)
				{
					int32_t const a = faces[f][e], b = faces[f][(e + 1) % 3];
					auto const beside = holder.find(std::make_pair(b, a));

					if (beside != holder.end() && !sees[beside->second])
					{
						rim.push_back(std::make_pair(a, b));
					}
				}
			}

			for (size_t f = 0; f < faces.size(); f++)
			{
				for (int e = 0; sees[f] && e < 3; e++)
				{
					auto const edge = holder.find(std::make_pair(faces[f][e], faces[f][(e + 1) % 3]));

					if (edge != holder.end() && edge->second == f)
					{
						holder.erase(edge);
					}
				}

				alive[f] = alive[f] && !sees[f];
			}

			for (std::pair<int32_t, int32_t> const &edge : rim)
			{
				add(edge.first, edge.second, (int32_t)k);
			}
		}

		// The hull as a mesh over only its own corners, numbered in the order the faces first use them
		std::map<int32_t, int32_t> number;

		for (size_t f = 0; f < faces.size(); f++)
		{
			if (!alive[f])
			{
				continue;
			}

			PiecePolygon triangle;
			triangle.cornerCount = 3;

			for (int k = 0; k < 3; k++)
			{
				auto const known = number.emplace(faces[f][k], (int32_t)hull->points.size());

				if (known.second)
				{
					hull->points.push_back(places[(size_t)faces[f][k]]);
				}

				triangle.corners[k].point = known.first->second;
			}

			hull->polygons.push_back(triangle);
		}

		return true;
	}

	double ShapeHullGap(PieceMesh const &hull, PieceMesh const &shape)
	{
		// each corner's way out: the ways out of the polygons it is a corner of, added up (each as long as twice its polygon's area)
		std::vector<std::array<double, 3>> out(shape.points.size(), std::array<double, 3>{ { 0, 0, 0 } });

		for (PiecePolygon const &polygon : shape.polygons)
		{
			double n[3] = { 0, 0, 0 };

			for (int k = 0; k < polygon.cornerCount; k++)
			{
				PiecePoint const &p = shape.points[polygon.corners[k].point];
				PiecePoint const &q = shape.points[polygon.corners[(k + 1) % polygon.cornerCount].point];
				n[0] += ((double)p.y - q.y) * ((double)p.z + q.z);
				n[1] += ((double)p.z - q.z) * ((double)p.x + q.x);
				n[2] += ((double)p.x - q.x) * ((double)p.y + q.y);
			}

			for (int k = 0; k < polygon.cornerCount; k++)
			{
				for (int axis = 0; axis < 3; axis++)
				{
					out[(size_t)polygon.corners[k].point][(size_t)axis] += n[axis];
				}
			}
		}

		// each face of the hull as a plane: its way out, and how far along that way its points are
		std::vector<std::array<double, 4>> planes;

		for (PiecePolygon const &face : hull.polygons)
		{
			PiecePoint const &a = hull.points[face.corners[0].point];
			PiecePoint const &b = hull.points[face.corners[1].point];
			PiecePoint const &c = hull.points[face.corners[2].point];
			double const u[3] = { (double)b.x - a.x, (double)b.y - a.y, (double)b.z - a.z };
			double const v[3] = { (double)c.x - a.x, (double)c.y - a.y, (double)c.z - a.z };
			double const n[3] = { u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0] };
			planes.push_back(std::array<double, 4>{ { n[0], n[1], n[2], n[0] * a.x + n[1] * a.y + n[2] * a.z } });
		}

		// From a corner inside the hull, going out, the hull's surface is met at the nearest of the faces it goes toward
		double most = 0;

		for (size_t i = 0; i < shape.points.size(); i++)
		{
			double const length = sqrt(out[i][0] * out[i][0] + out[i][1] * out[i][1] + out[i][2] * out[i][2]);

			if (length == 0)
			{
				continue;   // a point no polygon uses, or one whose polygons face every way at once
			}

			double const way[3] = { out[i][0] / length, out[i][1] / length, out[i][2] / length };
			PiecePoint const &p = shape.points[i];
			double nearest = -1;

			for (std::array<double, 4> const &plane : planes)
			{
				double const toward = plane[0] * way[0] + plane[1] * way[1] + plane[2] * way[2];

				if (toward > 0)
				{
					double const t = (plane[3] - (plane[0] * p.x + plane[1] * p.y + plane[2] * p.z)) / toward;
					nearest = nearest < 0 ? t : std::min(nearest, t);
				}
			}

			most = std::max(most, nearest);
		}

		return most;
	}
}
