// See avpx_rain_roofrule.h: AvPx's rule for where rain falls in a ticked module, the same as its 3dc/avp/avpx_rain_roofs.cpp AvPxRoofs_Make, line for line. Written
// 2026-11-29 by Melanikus (Drake) for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".

#include "avpx_rain_roofrule.h"

#include <math.h>

#include "alien_ways_map.h"

namespace host
{
	namespace
	{
		// Whether (x, z) lies inside the polygon's corners seen from above (the crossing count: either winding, 3 to 8 corners)
		bool RainRuleInsideFromAbove(AlienWaysPolygon const &p, double x, double z)
		{
			bool inside = false;

			for (int i = 0, j = p.corners - 1; i < p.corners; j = i++)
			{
				double const zi = p.z[i], zj = p.z[j], xi = p.x[i], xj = p.x[j];

				if ((zi > z) != (zj > z) && x < (xj - xi) * (z - zi) / (zj - zi) + xi)
				{
					inside = !inside;
				}
			}

			return inside;
		}

		// The polygon's height (y) straight above or below (x, z), on the plane of its first three corners that make one; false when none do, or the plane stands
		// on its edge seen from above
		bool RainRuleHeightAt(AlienWaysPolygon const &p, double x, double z, double *y)
		{
			double const ax = p.x[0], ay = p.y[0], az = p.z[0];

			for (int k = 2; k < p.corners; k++)
			{
				double const ux = p.x[1] - ax, uy = p.y[1] - ay, uz = p.z[1] - az;
				double const vx = p.x[k] - ax, vy = p.y[k] - ay, vz = p.z[k] - az;
				double const nx = uy * vz - uz * vy, ny = uz * vx - ux * vz, nz = ux * vy - uy * vx;
				double const length = sqrt(nx * nx + ny * ny + nz * nz);

				if (length > 0.0 && fabs(ny) > 1e-3 * length)
				{
					*y = ay - (nx * (x - ax) + nz * (z - az)) / ny;
					return true;
				}
			}

			return false;
		}
	}

	void RainRoofs_Make(std::vector<AlienWaysPolygon> const &polygons, int32_t const box[6], int32_t cell, RainRoofMap *out)
	{
		*out = RainRoofMap();

		// HOSTILE NUMBERS (Tao 3): every place of the box within AvPx's own bound, as its readers hold one
		for (int k = 0; k < 6; k++)
		{
			if (box[k] < -kRainRoofFarthest || box[k] > kRainRoofFarthest)
			{
				return;   // no map: past the world AvPx reads
			}
		}

		long long const width = (long long)box[3] - box[0], height = (long long)box[4] - box[1], depth = (long long)box[5] - box[2];

		if (width <= 0 || height <= 0 || depth <= 0 || cell <= 0)
		{
			return;
		}

		// cells growing, each twice as wide, until the module's fit: at most 2^25 across (the bound above), so the side stays far inside an int
		long long side = cell;
		long long cellsX = (width + side - 1) / side, cellsZ = (depth + side - 1) / side;

		while (cellsX * cellsZ > kRainRoofMostCells)
		{
			side *= 2;
			cellsX = (width + side - 1) / side;
			cellsZ = (depth + side - 1) / side;
		}

		cell = (int32_t)side;
		out->cell = cell;
		out->cellsX = (int32_t)cellsX;
		out->cellsZ = (int32_t)cellsZ;
		out->stop.assign((size_t)(cellsX * cellsZ), box[4]);
		std::vector<signed char> facing((size_t)(cellsX * cellsZ), 0);   // the first polygon met: +1 up, -1 down, 0 none

		for (AlienWaysPolygon const &p : polygons)
		{
			// HOSTILE NUMBERS (Tao 3): only the corners its record holds; a polygon of fewer than 3 or more than 8 is passed over, nothing past them read
			if (p.corners < 3 || p.corners > kAlienWaysMostCorners)
			{
				continue;
			}

			AlienWaysKind const kind = AlienWays_KindOf(p.up);
			bool const up = kind == kAlienWaysFloor, down = kind == kAlienWaysCeiling;

			if (!up && !down)
			{
				continue;   // a wall stops no falling drop
			}

			int32_t least[3] = { p.x[0], p.y[0], p.z[0] }, most[3] = { p.x[0], p.y[0], p.z[0] };

			for (int c = 1; c < p.corners; c++)
			{
				int32_t const at[3] = { p.x[c], p.y[c], p.z[c] };

				for (int k = 0; k < 3; k++)
				{
					least[k] = at[k] < least[k] ? at[k] : least[k];
					most[k] = at[k] > most[k] ? at[k] : most[k];
				}
			}

			if (most[0] < box[0] || least[0] > box[3] || most[2] < box[2] || least[2] > box[5] || most[1] < box[1] || least[1] > box[4])
			{
				continue;
			}

			long long i0 = ((long long)least[0] - box[0]) / cell, i1 = ((long long)most[0] - box[0]) / cell;
			long long j0 = ((long long)least[2] - box[2]) / cell, j1 = ((long long)most[2] - box[2]) / cell;

			i0 = i0 < 0 ? 0 : i0;
			j0 = j0 < 0 ? 0 : j0;
			i1 = i1 >= cellsX ? cellsX - 1 : i1;
			j1 = j1 >= cellsZ ? cellsZ - 1 : j1;

			for (long long j = j0; j <= j1; j++)
			{
				for (long long i = i0; i <= i1; i++)
				{
					double const x = (double)box[0] + ((double)i + 0.5) * cell, z = (double)box[2] + ((double)j + 0.5) * cell;
					double y = 0.0;

					if (!RainRuleInsideFromAbove(p, x, z) || !RainRuleHeightAt(p, x, z, &y))
					{
						continue;
					}

					size_t const k = (size_t)(j * cellsX + i);

					if (y < (double)box[1] - 2.0 || y > (double)out->stop[k])
					{
						continue;
					}

					// held inside the box, from its top to its bottom, so the cast can't overflow
					int32_t const at = (int32_t)(y < (double)box[1] ? (double)box[1] : y);

					// A SLAB'S TWO FACES: at a height met already, only a face up takes a face down's place (a drop from above lands on the top), so the
					// list's order never decides
					if (at > out->stop[k] || (at == out->stop[k] && !(up && facing[k] < 0)))
					{
						continue;
					}

					out->stop[k] = at;
					facing[k] = up ? 1 : -1;
				}
			}
		}

		out->open.assign(out->stop.size(), false);

		for (size_t k = 0; k < out->stop.size(); k++)
		{
			out->open[k] = facing[k] >= 0 && (long long)out->stop[k] - box[1] >= kRainRoofLeastFall;
		}
	}
}
