// See waterfall_sheet_gizmo.h. Written 2026-11-29 by Melanikus (Dietrich) for AVP_OpenInteng, after his own water_surface_gizmo.cpp of the same day (its marker, pull
// and outline sums). AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".

#include "waterfall_sheet_gizmo.h"

#include <math.h>
#include <string.h>

#include "water_surface_gizmo.h"   // WaterGizmo_OnPlane: the mouse's line on a flat plane (the same sum)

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
			return v < -(int64_t)kWaterfallMostPlace ? -(int64_t)kWaterfallMostPlace : (v > (int64_t)kWaterfallMostPlace ? (int64_t)kWaterfallMostPlace : v);
		}

		// v to the nearest whole step (halves away from 0)
		int64_t Snapped(int64_t v, int64_t step)
		{
			int64_t const half = step / 2;

			return v >= 0 ? (v + half) / step * step : -((-v + half) / step * step);
		}

		// a world point pulled toward the eye to kGizmoNear ahead, along its own line of sight (Gizmo_Lines' pull)
		bool Pulled(PickCamera const &camera, double const point[3], double ahead, int32_t out[3])
		{
			double const eye[3] = { (double)camera.place[0], (double)camera.place[1], (double)camera.place[2] };

			return Gizmo_Pull(eye, point, ahead, out);   // the one rule (Tao 1): false when it can't be pulled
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

				if (!PickRay_Whole(point[i] + 0.5, &world[i]))
				{
					return false;
				}
			}

			return PickRay_Project(camera, world, x, y, ahead) && *ahead > 1.0;
		}

		bool OnView(PickCamera const &camera, double x, double y)
		{
			return x >= 0.0 && y >= 0.0 && x < (double)camera.viewWidth && y < (double)camera.viewHeight;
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

		// A marker square to the line of sight, `pixels` across at its own distance: a diamond or, square, turned an eighth of a turn; pulled toward the camera when
		// pull, else drawn where it is (water_surface_gizmo.cpp's Marker)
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
					double const k = 0.70710678118654752;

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

				// an end that can't be made (not in front of the view, or not a number: the one rule) leaves the line out
				bool made = true;

				if (pull)
				{
					made = Pulled(camera, corner[c], ahead, line.from) && Pulled(camera, corner[(c + 1) % 4], ahead, line.to);
				}
				else
				{
					for (int i = 0; i < 3 && made; i++)
					{
						made = PickRay_Whole(corner[c][i] + 0.5, &line.from[i]) && PickRay_Whole(corner[(c + 1) % 4][i] + 0.5, &line.to[i]);
					}
				}

				if (!made)
				{
					continue;
				}

				line.colour = colour;
				lines->push_back(line);
			}
		}

		// A place on the sheet from its own numbers: `lip` on the lip's axis, `y`, `at` on the other
		void Place(Waterfall const &f, double lip, double y, double at, double out[3])
		{
			out[0] = f.along == 0 ? lip : at;
			out[1] = y;
			out[2] = f.along == 0 ? at : lip;
		}

		double LipMiddle(Waterfall const &f)
		{
			return ((double)f.lipFrom + (double)f.lipTo) / 2.0;
		}

		void Line(double const a[3], double const b[3], uint32_t colour, std::vector<TrackLine> *lines)
		{
			TrackLine line;

			bool made = true;

			for (int i = 0; i < 3 && made; i++)
			{
				made = PickRay_Whole(a[i] + 0.5, &line.from[i]) && PickRay_Whole(b[i] + 0.5, &line.to[i]);
			}

			if (!made)
			{
				return;   // an end that isn't a number: the one rule (PickRay_Whole)
			}

			line.colour = colour;
			lines->push_back(line);
		}

		// The outline's points in the world, side by side round the sheet (lip, its far end down, the foot back, the near end up): kFallOutlineSteps + 1 a side
		void OutlineWorld(Waterfall const &fall, int side, int step, double out[3])
		{
			int const round[5] = { 0, 1, 3, 2, 0 };
			double a[3], b[3];
			double const t = (double)step / (double)kFallOutlineSteps;

			Fall_Corner(fall, round[side], a);
			Fall_Corner(fall, round[side + 1], b);

			for (int i = 0; i < 3; i++)
			{
				out[i] = a[i] + (b[i] - a[i]) * t;
			}
		}

		// The pixels from (x, y) to the piece of the screen from a to b
		double ToPiece(double x, double y, double ax, double ay, double bx, double by)
		{
			double const dx = bx - ax, dy = by - ay, length2 = dx * dx + dy * dy;
			double t = length2 > 1e-12 ? ((x - ax) * dx + (y - ay) * dy) / length2 : 0.0;

			t = t < 0.0 ? 0.0 : (t > 1.0 ? 1.0 : t);

			double const px = ax + dx * t - x, py = ay + dy * t - y;

			return sqrt(px * px + py * py);
		}

		// A step that moves both of two numbers, cut so neither passes the bound (the size kept)
		int64_t BothHeld(int64_t low, int64_t high, int64_t step)
		{
			if (low + step < -(int64_t)kWaterfallMostPlace)
			{
				step = -(int64_t)kWaterfallMostPlace - low;
			}

			if (high + step > (int64_t)kWaterfallMostPlace)
			{
				step = (int64_t)kWaterfallMostPlace - high;
			}

			return step;
		}
	}

	char const *Fall_HandleName(FallHandle handle)
	{
		switch (handle)
		{
			case FallHandle::MoveX: return "move x";
			case FallHandle::MoveY: return "move y";
			case FallHandle::MoveZ: return "move z";
			case FallHandle::Ball: return "centre ball";
			case FallHandle::LipFrom: return "lip from";
			case FallHandle::LipTo: return "lip to";
			case FallHandle::Top: return "lip height";
			case FallHandle::Bottom: return "foot height";
			case FallHandle::Pours: return "pours side";
			default: return "none";
		}
	}

	int Fall_ArrowAxis(FallHandle handle)
	{
		switch (handle)
		{
			case FallHandle::MoveX: return 0;
			case FallHandle::MoveY: return 1;
			case FallHandle::MoveZ: return 2;
			default: return -1;
		}
	}

	int Fall_LipAxis(Waterfall const &fall)
	{
		return fall.along == 0 ? 0 : 2;
	}

	int Fall_AtAxis(Waterfall const &fall)
	{
		return fall.along == 0 ? 2 : 0;
	}

	void Fall_Corner(Waterfall const &fall, int corner, double out[3])
	{
		Place(fall, (corner & 1) ? (double)fall.lipTo : (double)fall.lipFrom, (corner & 2) ? (double)fall.bottomY : (double)fall.topY, (double)fall.lipAt, out);
	}

	void Fall_Middle(Waterfall const &fall, double out[3])
	{
		Place(fall, LipMiddle(fall), ((double)fall.topY + (double)fall.bottomY) / 2.0, (double)fall.lipAt, out);
	}

	void Fall_TopPoint(Waterfall const &fall, double out[3])
	{
		Place(fall, LipMiddle(fall), (double)fall.topY, (double)fall.lipAt, out);
	}

	void Fall_BottomPoint(Waterfall const &fall, double out[3])
	{
		Place(fall, LipMiddle(fall), (double)fall.bottomY, (double)fall.lipAt, out);
	}

	void Fall_PoursTip(Waterfall const &fall, double out[3])
	{
		Place(fall, LipMiddle(fall), (double)fall.topY, (double)fall.lipAt + (double)fall.pours * (double)kFallPoursArrow, out);
	}

	void Fall_EndPoint(Waterfall const &fall, int end, double out[3])
	{
		Place(fall, end == 1 ? (double)fall.lipTo : (double)fall.lipFrom, (double)fall.topY, (double)fall.lipAt, out);
	}

	FallHandle Fall_Hit(PickCamera const &camera, GizmoFrame const &frame, Waterfall const &fall, double x, double y)
	{
		double point[3], px = 0.0, py = 0.0, ahead = 0.0;

		// the nearest of the lip ends, the top and the bottom within their pixels first (a sheet seen face-on from far off has its pours square over its lip's
		// height: the drag wins, and Object > Edit turns it); on a tie the one met first keeps it
		FallHandle best = FallHandle::None;
		double bestPixels = kFallEndPixels + 1e-9;

		for (int k = 0; k < 4; k++)
		{
			FallHandle const which[4] = { FallHandle::LipFrom, FallHandle::LipTo, FallHandle::Top, FallHandle::Bottom };

			if (k < 2)
			{
				Fall_EndPoint(fall, k, point);
			}
			else if (k == 2)
			{
				Fall_TopPoint(fall, point);
			}
			else
			{
				Fall_BottomPoint(fall, point);
			}

			if (Projected(camera, point, &px, &py, &ahead))
			{
				double const pixels = sqrt((px - x) * (px - x) + (py - y) * (py - y));

				if (pixels < bestPixels)
				{
					bestPixels = pixels;
					best = which[k];
				}
			}
		}

		if (best != FallHandle::None)
		{
			return best;
		}

		Fall_PoursTip(fall, point);

		if (Projected(camera, point, &px, &py, &ahead) && sqrt((px - x) * (px - x) + (py - y) * (py - y)) < kFallPoursPixels + 1e-9)
		{
			return FallHandle::Pours;
		}

		switch (Gizmo_Hit(camera, frame, false, x, y))
		{
			case GizmoHandle::Centre: return FallHandle::Ball;
			case GizmoHandle::MoveX: return FallHandle::MoveX;
			case GizmoHandle::MoveY: return FallHandle::MoveY;
			case GizmoHandle::MoveZ: return FallHandle::MoveZ;
			default: return FallHandle::None;
		}
	}

	void Fall_Lines(PickCamera const &camera, GizmoFrame const &frame, Waterfall const &fall, FallHandle hot, std::vector<TrackLine> *lines)
	{
		GizmoHandle const gizmoHot = hot == FallHandle::Ball ? GizmoHandle::Centre : hot == FallHandle::MoveX ? GizmoHandle::MoveX :
			hot == FallHandle::MoveY ? GizmoHandle::MoveY : hot == FallHandle::MoveZ ? GizmoHandle::MoveZ : GizmoHandle::None;

		Gizmo_Lines(camera, frame, false, gizmoHot, lines);

		if (lines->empty())
		{
			return;   // no frame to draw at
		}

		uint32_t const lipColour = fall.along == 0 ? kGizmoColourX : kGizmoColourZ;
		double point[3];

		for (int end = 0; end < 2; end++)
		{
			Fall_EndPoint(fall, end, point);
			Marker(camera, point, kFallEndPixels, false, hot == (end == 0 ? FallHandle::LipFrom : FallHandle::LipTo) ? kGizmoColourHot : lipColour, true, lines);
		}

		Fall_TopPoint(fall, point);
		Marker(camera, point, kFallEndPixels, false, hot == FallHandle::Top ? kGizmoColourHot : kGizmoColourY, true, lines);
		Fall_BottomPoint(fall, point);
		Marker(camera, point, kFallEndPixels, false, hot == FallHandle::Bottom ? kGizmoColourHot : kGizmoColourY, true, lines);
		Fall_PoursTip(fall, point);
		Marker(camera, point, kFallPoursPixels, true, hot == FallHandle::Pours ? kGizmoColourHot : kFallColourPours, true, lines);
	}

	void Fall_Outline(PickCamera const &camera, Waterfall const &fall, uint32_t colour, std::vector<TrackLine> *lines)
	{
		double corners[4][3];

		for (int c = 0; c < 4; c++)
		{
			Fall_Corner(fall, c, corners[c]);
		}

		int const round[4] = { 0, 1, 3, 2 };

		for (int k = 0; k < 4; k++)
		{
			Line(corners[round[k]], corners[round[(k + 1) % 4]], colour, lines);
		}

		// the pours arrow, from the lip's middle out to the side it pours over, with its head
		double lip[3], tip[3], left[3], right[3];
		double const head = (double)kFallPoursArrow / 4.0;

		Fall_TopPoint(fall, lip);
		Fall_PoursTip(fall, tip);
		Place(fall, LipMiddle(fall) - head, (double)fall.topY, (double)fall.lipAt + (double)fall.pours * ((double)kFallPoursArrow - head), left);
		Place(fall, LipMiddle(fall) + head, (double)fall.topY, (double)fall.lipAt + (double)fall.pours * ((double)kFallPoursArrow - head), right);
		Line(lip, tip, colour, lines);
		Line(tip, left, colour, lines);
		Line(tip, right, colour, lines);

		// the cross at its middle: a diamond where it is, as deep as the sheet (a wall in front hides it, as it hides the sides)
		double middle[3];

		Fall_Middle(fall, middle);
		Marker(camera, middle, kFallPickPixels / 2.0, false, colour, false, lines);
	}

	bool Fall_MiddlePixel(PickCamera const &camera, Waterfall const &fall, double *x, double *y)
	{
		double middle[3], ahead = 0.0;

		Fall_Middle(fall, middle);
		return Projected(camera, middle, x, y, &ahead);
	}

	double Fall_OutlineDistance(PickCamera const &camera, Waterfall const &fall, double x, double y)
	{
		double best = 1e30;

		for (int side = 0; side < 4; side++)
		{
			bool havePrevious = false;
			double previousX = 0.0, previousY = 0.0;

			for (int step = 0; step <= kFallOutlineSteps; step++)
			{
				double point[3], px = 0.0, py = 0.0, ahead = 0.0;

				OutlineWorld(fall, side, step, point);

				if (!Projected(camera, point, &px, &py, &ahead))
				{
					havePrevious = false;   // behind the camera: the pieces either side of it are not drawn as one
					continue;
				}

				double const here = havePrevious ? ToPiece(x, y, previousX, previousY, px, py) : sqrt((px - x) * (px - x) + (py - y) * (py - y));

				best = here < best ? here : best;
				havePrevious = true;
				previousX = px;
				previousY = py;
			}
		}

		return best;
	}

	bool Fall_OutlinePixel(PickCamera const &camera, Waterfall const &fall, double *x, double *y, double *dx, double *dy)
	{
		int bestRun = 0;

		for (int side = 0; side < 4; side++)
		{
			int runStart = -1;

			for (int step = 0; step <= kFallOutlineSteps + 1; step++)
			{
				double point[3], px = 0.0, py = 0.0, ahead = 0.0;
				bool seen = false;

				if (step <= kFallOutlineSteps)
				{
					OutlineWorld(fall, side, step, point);
					seen = Projected(camera, point, &px, &py, &ahead) && px >= 1.0 && py >= 1.0 && px < (double)camera.viewWidth - 1.0 && py < (double)camera.viewHeight - 1.0;
				}

				if (seen && runStart < 0)
				{
					runStart = step;
				}
				else if (!seen && runStart >= 0)
				{
					int const run = step - runStart;

					if (run > bestRun)
					{
						int const at = runStart + (run - 1) / 2;
						int const next = at + 1 <= kFallOutlineSteps ? at + 1 : at - 1;
						double middle[3], near[3], mx = 0.0, my = 0.0, nx = 0.0, ny = 0.0, ahead2 = 0.0, ahead3 = 0.0;

						OutlineWorld(fall, side, at, middle);
						OutlineWorld(fall, side, next, near);

						if (Projected(camera, middle, &mx, &my, &ahead2) && Projected(camera, near, &nx, &ny, &ahead3))
						{
							double const sx = (nx - mx) * (next > at ? 1.0 : -1.0), sy = (ny - my) * (next > at ? 1.0 : -1.0);
							double const length = sqrt(sx * sx + sy * sy);

							if (length > 1e-6)
							{
								bestRun = run;
								*x = mx;
								*y = my;
								*dx = sx / length;
								*dy = sy / length;
							}
						}
					}

					runStart = -1;
				}
			}
		}

		return bestRun > 0;
	}

	bool Fall_Anchor(PickCamera const &camera, Waterfall const &fall, double out[3])
	{
		double middle[3], px = 0.0, py = 0.0, ahead = 0.0;

		Fall_Middle(fall, middle);

		if (Projected(camera, middle, &px, &py, &ahead) && OnView(camera, px, py))
		{
			memcpy(out, middle, sizeof(middle));
			return true;
		}

		// a sheet too big to see whole: the point of a 9 by 9 grid over it nearest the view's middle, among those on the view
		double const cx = (double)camera.viewWidth / 2.0, cy = (double)camera.viewHeight / 2.0;
		double best = 1e30;

		for (int u = 0; u <= 8; u++)
		{
			for (int v = 0; v <= 8; v++)
			{
				double point[3];
				double const lip = (double)fall.lipFrom + ((double)fall.lipTo - (double)fall.lipFrom) * (double)u / 8.0;
				double const y = (double)fall.topY + ((double)fall.bottomY - (double)fall.topY) * (double)v / 8.0;

				Place(fall, lip, y, (double)fall.lipAt, point);

				if (Projected(camera, point, &px, &py, &ahead) && OnView(camera, px, py))
				{
					double const d = (px - cx) * (px - cx) + (py - cy) * (py - cy);

					if (d < best)
					{
						best = d;
						memcpy(out, point, sizeof(point));
					}
				}
			}
		}

		return best < 1e29;
	}

	bool Fall_OnPlane(PickCamera const &camera, double planeY, int32_t x, int32_t y, double out[3])
	{
		return WaterGizmo_OnPlane(camera, planeY, x, y, out);
	}

	bool Fall_Moved(Waterfall const &start, int axis, int32_t by, bool snap, Waterfall *out)
	{
		if (!Waterfall_Usable(start) || axis < 0 || axis > 2)
		{
			return false;
		}

		int64_t step = snap ? Snapped(by, kFallSnap) : by;
		Waterfall made = start;

		if (axis == 1)
		{
			step = BothHeld(start.topY, start.bottomY, step);
			made.topY = (int32_t)(start.topY + step);
			made.bottomY = (int32_t)(start.bottomY + step);
		}
		else if (axis == Fall_LipAxis(start))
		{
			step = BothHeld(start.lipFrom, start.lipTo, step);
			made.lipFrom = (int32_t)(start.lipFrom + step);
			made.lipTo = (int32_t)(start.lipTo + step);
		}
		else
		{
			made.lipAt = (int32_t)Held((int64_t)start.lipAt + step);
		}

		if (!Waterfall_Usable(made))
		{
			return false;
		}

		*out = made;
		return true;
	}

	bool Fall_EndMoved(Waterfall const &start, int end, int32_t by, bool snap, Waterfall *out)
	{
		if (!Waterfall_Usable(start) || end < 0 || end > 1)
		{
			return false;
		}

		int64_t to = (int64_t)(end == 0 ? start.lipFrom : start.lipTo) + by;

		to = snap ? Snapped(to, kFallSnap) : to;

		Waterfall made = start;

		if (end == 0)
		{
			made.lipFrom = (int32_t)Held(to > (int64_t)start.lipTo - kFallSmallest ? (int64_t)start.lipTo - kFallSmallest : to);
		}
		else
		{
			made.lipTo = (int32_t)Held(to < (int64_t)start.lipFrom + kFallSmallest ? (int64_t)start.lipFrom + kFallSmallest : to);
		}

		if (!Waterfall_Usable(made))
		{
			return false;
		}

		*out = made;
		return true;
	}

	bool Fall_HeightMoved(Waterfall const &start, bool top, int32_t by, bool snap, Waterfall *out)
	{
		if (!Waterfall_Usable(start))
		{
			return false;
		}

		int64_t to = (int64_t)(top ? start.topY : start.bottomY) + by;

		to = snap ? Snapped(to, kFallSnap) : to;

		Waterfall made = start;

		// y is down: the lip stays at least kFallSmallest above the foot (a smaller number)
		if (top)
		{
			made.topY = (int32_t)Held(to > (int64_t)start.bottomY - kFallSmallest ? (int64_t)start.bottomY - kFallSmallest : to);
		}
		else
		{
			made.bottomY = (int32_t)Held(to < (int64_t)start.topY + kFallSmallest ? (int64_t)start.topY + kFallSmallest : to);
		}

		if (!Waterfall_Usable(made))
		{
			return false;
		}

		*out = made;
		return true;
	}

	bool Fall_Turned(Waterfall const &start, Waterfall *out)
	{
		Waterfall made = start;

		made.pours = start.pours == 1 ? -1 : 1;

		if (!Waterfall_Usable(made))
		{
			return false;
		}

		*out = made;
		return true;
	}

	bool Fall_AlongSwapped(Waterfall const &start, Waterfall *out)
	{
		if (!Waterfall_Usable(start))
		{
			return false;
		}

		// about the sheet's middle: the lip's middle becomes its place on the other axis, and its old place the middle of the new lip, its length kept
		int64_t const length = (int64_t)start.lipTo - start.lipFrom;
		int64_t const middle = ((int64_t)start.lipFrom + start.lipTo) / 2;
		int64_t from = (int64_t)start.lipAt - length / 2;

		from = from < -(int64_t)kWaterfallMostPlace ? -(int64_t)kWaterfallMostPlace : from;
		from = from + length > (int64_t)kWaterfallMostPlace ? (int64_t)kWaterfallMostPlace - length : from;

		Waterfall made = start;

		made.along = start.along == 0 ? 1 : 0;
		made.lipFrom = (int32_t)from;
		made.lipTo = (int32_t)(from + length);
		made.lipAt = (int32_t)Held(middle);

		if (!Waterfall_Usable(made))
		{
			return false;
		}

		*out = made;
		return true;
	}

	int32_t Fall_Step(double worldMm)
	{
		if (!Real(worldMm))
		{
			return 0;
		}

		double const mm = floor(worldMm + 0.5);

		return mm > (double)kWaterfallMostPlace ? kWaterfallMostPlace : (mm < -(double)kWaterfallMostPlace ? -kWaterfallMostPlace : (int32_t)mm);
	}

	bool Fall_SnapToFloor(bool moduleHit, int32_t const hitPoint[3], int32_t const hitNormal[3], double const cameraPlace[3], bool haveBox, int32_t levelTop,
		int32_t levelBottom, int32_t topY, int32_t bottomY, int32_t *newTop, int32_t *newBottom, bool *held)
	{
		if (held)
		{
			*held = false;
		}

		if (!newTop || !newBottom || !WaterGizmo_IsFloor(moduleHit, hitPoint, hitNormal, cameraPlace))
		{
			return false;
		}

		if (haveBox && levelTop >= levelBottom)
		{
			return false;   // a level's box with no height, or upside down, holds no fall: it keeps its heights (Dietrich's NIT 1 on b958176a: it made one 0 high)
		}

		// the foot on the floor's point, the lip the fall's own height above it (y is down: the lip is the smaller number). Every sum in 64 bits
		long long const length = (long long)bottomY - (long long)topY;
		long long bottom = hitPoint[1], top = bottom - length;

		if (haveBox)
		{
			long long b = bottom, t = top;

			if (b > levelBottom)   // the foot under the level: up to its bottom, the length kept
			{
				b = levelBottom;
				t = b - length;
			}

			if (t < levelTop)   // the lip over the level: down to its top, the length kept
			{
				t = levelTop;
				b = t + length;
			}

			if (b > levelBottom)   // a fall longer than the level is high: as much of it as the box holds, from its top
			{
				b = levelBottom;
			}

			if (held)
			{
				*held = b != bottom || t != top;
			}

			bottom = b;
			top = t;
		}

		long long const most = kWaterfallMostPlace;

		*newTop = (int32_t)(top > most ? most : (top < -most ? -most : top));
		*newBottom = (int32_t)(bottom > most ? most : (bottom < -most ? -most : bottom));
		return true;
	}
}
