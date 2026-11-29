// See water_surface_gizmo.h. Written 2026-11-29 by Melanikus (Dietrich) for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".

#include "water_surface_gizmo.h"

#include <math.h>
#include <string.h>

namespace host
{
	namespace
	{
		bool Real(double v)
		{
			uint64_t bits;

			memcpy(&bits, &v, sizeof(bits));
			return (bits & 0x7ff0000000000000ull) != 0x7ff0000000000000ull;
		}

		int64_t Held(int64_t v)
		{
			return v < -(int64_t)kWaterMostPlace ? -(int64_t)kWaterMostPlace : (v > (int64_t)kWaterMostPlace ? (int64_t)kWaterMostPlace : v);
		}

		// v to the nearest whole step (halves away from 0), as 64 bits
		int64_t Snapped(int64_t v, int64_t step)
		{
			int64_t const half = step / 2;

			return v >= 0 ? (v + half) / step * step : -((-v + half) / step * step);
		}

		// a world point pulled toward the eye to kGizmoNear ahead, along its own line of sight (Gizmo_Lines' pull)
		void Pulled(PickCamera const &camera, double const point[3], double ahead, int32_t out[3])
		{
			double const pull = kGizmoNear / ahead;

			for (int i = 0; i < 3; i++)
			{
				double const eye = (double)camera.place[i];

				out[i] = (int32_t)floor(eye + (point[i] - eye) * pull + 0.5);
			}
		}

		bool Projected(PickCamera const &camera, double const point[3], double *x, double *y, double *ahead)
		{
			int32_t world[3];

			for (int i = 0; i < 3; i++)
			{
				if (!Real(point[i]) || !(point[i] > -(double)kPickMostPlace && point[i] < (double)kPickMostPlace))
				{
					return false;
				}

				world[i] = (int32_t)floor(point[i] + 0.5);
			}

			return PickRay_Project(camera, world, x, y, ahead) && *ahead > 1.0;
		}

		// The world's millimetres one pixel is at that distance ahead, or 0 when the camera can't say
		double PixelAt(PickCamera const &camera, double ahead)
		{
			if (!PickRay_ScaleUsable(camera.xScale) || camera.viewWidth <= 0)
			{
				return 0.0;
			}

			return ahead / ((double)camera.xScale * (double)camera.viewWidth / 2.0);
		}

		// A marker square to the line of sight, `pixels` across at its own distance: a diamond (its corners up, down and to the sides) or, square, turned an eighth
		// of a turn; pulled toward the camera when pull, else drawn where it is
		void Marker(PickCamera const &camera, double const point[3], double pixels, bool square, uint32_t colour, bool pull, std::vector<TrackLine> *lines)
		{
			double px = 0.0, py = 0.0, ahead = 0.0;

			if (!Projected(camera, point, &px, &py, &ahead))
			{
				return;
			}

			double const eye[3] = { (double)camera.place[0], (double)camera.place[1], (double)camera.place[2] };
			double sight[3] = { point[0] - eye[0], point[1] - eye[1], point[2] - eye[2] };
			double const length = sqrt(sight[0] * sight[0] + sight[1] * sight[1] + sight[2] * sight[2]);
			double const pixel = PixelAt(camera, ahead);

			if (!(length > 1e-6) || !(pixel > 0.0))
			{
				return;
			}

			for (int i = 0; i < 3; i++)
			{
				sight[i] /= length;
			}

			double const helper[3] = { fabs(sight[0]) < 0.9 ? 1.0 : 0.0, fabs(sight[0]) < 0.9 ? 0.0 : 1.0, 0.0 };
			double u[3] = { sight[1] * helper[2] - sight[2] * helper[1], sight[2] * helper[0] - sight[0] * helper[2], sight[0] * helper[1] - sight[1] * helper[0] };
			double const lu = sqrt(u[0] * u[0] + u[1] * u[1] + u[2] * u[2]);

			if (!(lu > 1e-9))
			{
				return;
			}

			for (int i = 0; i < 3; i++)
			{
				u[i] /= lu;
			}

			double const v[3] = { sight[1] * u[2] - sight[2] * u[1], sight[2] * u[0] - sight[0] * u[2], sight[0] * u[1] - sight[1] * u[0] };
			double const size = pixels * pixel;
			double corner[4][3];

			for (int i = 0; i < 3; i++)
			{
				if (square)
				{
					double const k = 0.70710678118654752;   // the square's corners on the diagonals, as far out as the diamond's

					corner[0][i] = point[i] + (u[i] + v[i]) * size * k;
					corner[1][i] = point[i] + (v[i] - u[i]) * size * k;
					corner[2][i] = point[i] - (u[i] + v[i]) * size * k;
					corner[3][i] = point[i] + (u[i] - v[i]) * size * k;
				}
				else
				{
					corner[0][i] = point[i] + u[i] * size;
					corner[1][i] = point[i] + v[i] * size;
					corner[2][i] = point[i] - u[i] * size;
					corner[3][i] = point[i] - v[i] * size;
				}
			}

			for (int c = 0; c < 4; c++)
			{
				TrackLine line;

				if (pull)
				{
					Pulled(camera, corner[c], ahead, line.from);
					Pulled(camera, corner[(c + 1) % 4], ahead, line.to);
				}
				else
				{
					for (int i = 0; i < 3; i++)
					{
						line.from[i] = (int32_t)floor(corner[c][i] + 0.5);
						line.to[i] = (int32_t)floor(corner[(c + 1) % 4][i] + 0.5);
					}
				}

				line.colour = colour;
				lines->push_back(line);
			}
		}

		// The surface's four numbers of x and z and its height, in the world
		void World(WaterSurface const &s, double scale, double *x0, double *x1, double *z0, double *z1, double *y)
		{
			*x0 = (double)s.xMin * scale;
			*x1 = (double)s.xMax * scale;
			*z0 = (double)s.zMin * scale;
			*z1 = (double)s.zMax * scale;
			*y = (double)s.y * scale;
		}

		// One side moved to `to` (the file's units), held as WaterSurface_EdgeMoved says
		void PutEdge(WaterSurface *s, int edge, int64_t to)
		{
			int64_t const smallest = kWaterSmallestSide;

			switch (edge)
			{
				case 0: s->xMin = (int32_t)Held(to > (int64_t)s->xMax - smallest ? (int64_t)s->xMax - smallest : to); break;
				case 1: s->xMax = (int32_t)Held(to < (int64_t)s->xMin + smallest ? (int64_t)s->xMin + smallest : to); break;
				case 2: s->zMin = (int32_t)Held(to > (int64_t)s->zMax - smallest ? (int64_t)s->zMax - smallest : to); break;
				case 3: s->zMax = (int32_t)Held(to < (int64_t)s->zMin + smallest ? (int64_t)s->zMin + smallest : to); break;
				default: break;
			}
		}

		int32_t EdgeValue(WaterSurface const &s, int edge)
		{
			int32_t const values[4] = { s.xMin, s.xMax, s.zMin, s.zMax };

			return edge >= 0 && edge < 4 ? values[edge] : 0;
		}
	}

	char const *WaterGizmo_HandleName(WaterHandle handle)
	{
		switch (handle)
		{
			case WaterHandle::MoveX: return "move x";
			case WaterHandle::MoveY: return "move y";
			case WaterHandle::MoveZ: return "move z";
			case WaterHandle::Ball: return "centre ball";
			case WaterHandle::MinX: return "min x";
			case WaterHandle::MaxX: return "max x";
			case WaterHandle::MinZ: return "min z";
			case WaterHandle::MaxZ: return "max z";
			case WaterHandle::CornerLowXLowZ: return "corner lowx-lowz";
			case WaterHandle::CornerHighXLowZ: return "corner highx-lowz";
			case WaterHandle::CornerLowXHighZ: return "corner lowx-highz";
			case WaterHandle::CornerHighXHighZ: return "corner highx-highz";
			default: return "none";
		}
	}

	int WaterGizmo_EdgeOf(WaterHandle handle)
	{
		int const h = (int)handle;

		return h >= (int)WaterHandle::MinX && h <= (int)WaterHandle::MaxZ ? h - (int)WaterHandle::MinX : -1;
	}

	int WaterGizmo_CornerOf(WaterHandle handle)
	{
		int const h = (int)handle;

		return h >= (int)WaterHandle::CornerLowXLowZ && h <= (int)WaterHandle::CornerHighXHighZ ? h - (int)WaterHandle::CornerLowXLowZ : -1;
	}

	int WaterGizmo_ArrowAxis(WaterHandle handle)
	{
		switch (handle)
		{
			case WaterHandle::MoveX: return 0;
			case WaterHandle::MoveY: return 1;
			case WaterHandle::MoveZ: return 2;
			default: return -1;
		}
	}

	void WaterGizmo_Middle(WaterSurface const &surface, double scale, double out[3])
	{
		double x0, x1, z0, z1, y;

		World(surface, scale, &x0, &x1, &z0, &z1, &y);
		out[0] = (x0 + x1) / 2.0;
		out[1] = y;
		out[2] = (z0 + z1) / 2.0;
	}

	void WaterGizmo_EdgePoint(WaterSurface const &surface, double scale, int edge, double out[3])
	{
		double x0, x1, z0, z1, y;

		WaterGizmo_Middle(surface, scale, out);
		World(surface, scale, &x0, &x1, &z0, &z1, &y);

		switch (edge)
		{
			case 0: out[0] = x0; break;
			case 1: out[0] = x1; break;
			case 2: out[2] = z0; break;
			case 3: out[2] = z1; break;
			default: break;
		}
	}

	void WaterGizmo_CornerPoint(WaterSurface const &surface, double scale, int corner, double out[3])
	{
		double x0, x1, z0, z1, y;

		World(surface, scale, &x0, &x1, &z0, &z1, &y);
		out[0] = (corner & 1) ? x1 : x0;
		out[1] = y;
		out[2] = (corner & 2) ? z1 : z0;
	}

	WaterHandle WaterGizmo_Hit(PickCamera const &camera, GizmoFrame const &frame, WaterSurface const &surface, double scale, double x, double y)
	{
		// the nearest corner within its pixels, then the nearest edge within its own; on a tie the one met first keeps it
		WaterHandle best = WaterHandle::None;
		double bestPixels = kWaterCornerPixels + 1e-9;

		for (int corner = 0; corner < 4; corner++)
		{
			double point[3], px = 0.0, py = 0.0, ahead = 0.0;

			WaterGizmo_CornerPoint(surface, scale, corner, point);

			if (Projected(camera, point, &px, &py, &ahead))
			{
				double const pixels = sqrt((px - x) * (px - x) + (py - y) * (py - y));

				if (pixels < bestPixels)
				{
					bestPixels = pixels;
					best = (WaterHandle)((int)WaterHandle::CornerLowXLowZ + corner);
				}
			}
		}

		if (best != WaterHandle::None)
		{
			return best;
		}

		bestPixels = kWaterEdgePixels + 1e-9;

		for (int edge = 0; edge < 4; edge++)
		{
			double point[3], px = 0.0, py = 0.0, ahead = 0.0;

			WaterGizmo_EdgePoint(surface, scale, edge, point);

			if (Projected(camera, point, &px, &py, &ahead))
			{
				double const pixels = sqrt((px - x) * (px - x) + (py - y) * (py - y));

				if (pixels < bestPixels)
				{
					bestPixels = pixels;
					best = (WaterHandle)((int)WaterHandle::MinX + edge);
				}
			}
		}

		if (best != WaterHandle::None)
		{
			return best;
		}

		switch (Gizmo_Hit(camera, frame, false, x, y))
		{
			case GizmoHandle::Centre: return WaterHandle::Ball;
			case GizmoHandle::MoveX: return WaterHandle::MoveX;
			case GizmoHandle::MoveY: return WaterHandle::MoveY;
			case GizmoHandle::MoveZ: return WaterHandle::MoveZ;
			default: return WaterHandle::None;
		}
	}

	void WaterGizmo_Lines(PickCamera const &camera, GizmoFrame const &frame, WaterSurface const &surface, double scale, WaterHandle hot, std::vector<TrackLine> *lines)
	{
		GizmoHandle const gizmoHot = hot == WaterHandle::Ball ? GizmoHandle::Centre : hot == WaterHandle::MoveX ? GizmoHandle::MoveX :
			hot == WaterHandle::MoveY ? GizmoHandle::MoveY : hot == WaterHandle::MoveZ ? GizmoHandle::MoveZ : GizmoHandle::None;

		Gizmo_Lines(camera, frame, false, gizmoHot, lines);

		if (lines->empty())
		{
			return;   // no frame to draw at
		}

		for (int edge = 0; edge < 4; edge++)
		{
			double point[3];

			WaterGizmo_EdgePoint(surface, scale, edge, point);
			Marker(camera, point, kWaterEdgePixels, false, hot == (WaterHandle)((int)WaterHandle::MinX + edge) ? kGizmoColourHot : (edge < 2 ? kGizmoColourX : kGizmoColourZ),
				true, lines);
		}

		for (int corner = 0; corner < 4; corner++)
		{
			double point[3];

			WaterGizmo_CornerPoint(surface, scale, corner, point);
			Marker(camera, point, kWaterCornerPixels, true, hot == (WaterHandle)((int)WaterHandle::CornerLowXLowZ + corner) ? kGizmoColourHot : kWaterColourCorner,
				true, lines);
		}
	}

	void WaterGizmo_Outline(PickCamera const &camera, WaterSurface const &surface, double scale, uint32_t colour, std::vector<TrackLine> *lines)
	{
		double corners[4][3];

		for (int c = 0; c < 4; c++)
		{
			WaterGizmo_CornerPoint(surface, scale, c, corners[c]);
		}

		int const round[4] = { 0, 1, 3, 2 };   // the corners in order round the rectangle

		for (int k = 0; k < 4; k++)
		{
			double const *const a = corners[round[k]];
			double const *const b = corners[round[(k + 1) % 4]];
			TrackLine line;

			for (int i = 0; i < 3; i++)
			{
				line.from[i] = (int32_t)floor(a[i] + 0.5);
				line.to[i] = (int32_t)floor(b[i] + 0.5);
			}

			line.colour = colour;
			lines->push_back(line);
		}

		// the cross at its middle: a diamond where it is, as deep as the surface (so a wall in front hides it, as it hides the sides)
		double middle[3];

		WaterGizmo_Middle(surface, scale, middle);
		Marker(camera, middle, kWaterPickPixels / 2.0, false, colour, false, lines);
	}

	bool WaterGizmo_MiddlePixel(PickCamera const &camera, WaterSurface const &surface, double scale, double *x, double *y)
	{
		double middle[3], ahead = 0.0;

		WaterGizmo_Middle(surface, scale, middle);
		return Projected(camera, middle, x, y, &ahead);
	}

	bool WaterGizmo_OnPlane(PickCamera const &camera, double planeY, int32_t x, int32_t y, double out[3])
	{
		PickRay ray;

		if (!Real(planeY) || PickRay_FromClick(camera, x, y, &ray) != PickRayMade::Made)
		{
			return false;
		}

		double const dy = (double)ray.direction[1] / 65536.0;

		// a line nearly flat to the plane meets it far off, or nowhere: no drag (about 0.6 degrees)
		if (fabs(dy) < 0.01)
		{
			return false;
		}

		double const t = (planeY - (double)ray.from[1]) / dy;

		if (!(t > 0.0))
		{
			return false;   // behind the camera
		}

		for (int i = 0; i < 3; i++)
		{
			out[i] = (double)ray.from[i] + (double)ray.direction[i] / 65536.0 * t;

			if (!Real(out[i]) || fabs(out[i]) > (double)kWaterMostPlace * 1024.0)
			{
				return false;
			}
		}

		out[1] = planeY;
		return true;
	}

	bool WaterSurface_Moved(WaterSurface const &start, int axis, int32_t by, bool snap, WaterSurface *out)
	{
		if (!WaterSurface_Usable(start) || axis < 0 || axis > 2)
		{
			return false;
		}

		int64_t step = snap ? Snapped(by, kWaterSnap) : by;
		WaterSurface made = start;

		if (axis == 1)
		{
			made.y = (int32_t)Held((int64_t)start.y + step);
		}
		else
		{
			int32_t &low = axis == 0 ? made.xMin : made.zMin;
			int32_t &high = axis == 0 ? made.xMax : made.zMax;
			int64_t const lowWas = low, highWas = high;

			// held so neither side passes the bound: the step itself is cut, so the surface keeps its size
			if (lowWas + step < -(int64_t)kWaterMostPlace)
			{
				step = -(int64_t)kWaterMostPlace - lowWas;
			}

			if (highWas + step > (int64_t)kWaterMostPlace)
			{
				step = (int64_t)kWaterMostPlace - highWas;
			}

			low = (int32_t)(lowWas + step);
			high = (int32_t)(highWas + step);
		}

		if (!WaterSurface_Usable(made))
		{
			return false;
		}

		*out = made;
		return true;
	}

	bool WaterSurface_EdgeMoved(WaterSurface const &start, int edge, int32_t by, bool snap, WaterSurface *out)
	{
		if (!WaterSurface_Usable(start) || edge < 0 || edge > 3)
		{
			return false;
		}

		int64_t to = (int64_t)EdgeValue(start, edge) + by;

		if (snap)
		{
			to = Snapped(to, kWaterSnap);
		}

		WaterSurface made = start;

		PutEdge(&made, edge, to);

		if (!WaterSurface_Usable(made))
		{
			return false;
		}

		*out = made;
		return true;
	}

	bool WaterSurface_CornerMoved(WaterSurface const &start, int corner, int32_t byX, int32_t byZ, bool snap, WaterSurface *out)
	{
		if (corner < 0 || corner > 3)
		{
			return false;
		}

		WaterSurface first;

		if (!WaterSurface_EdgeMoved(start, (corner & 1) ? 1 : 0, byX, snap, &first))
		{
			return false;
		}

		return WaterSurface_EdgeMoved(first, (corner & 2) ? 3 : 2, byZ, snap, out);
	}

	int32_t WaterGizmo_FileStep(double worldMm, double scale)
	{
		if (!Real(worldMm) || !Real(scale) || !(scale > 0.0))
		{
			return 0;
		}

		double const file = floor(worldMm / scale + 0.5);

		return file > (double)kWaterMostPlace ? kWaterMostPlace : (file < -(double)kWaterMostPlace ? -kWaterMostPlace : (int32_t)file);
	}
}
