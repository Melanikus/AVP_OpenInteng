// See star_orbit_sums.h. Written 2026-12-08 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".

#include "star_orbit_sums.h"

#include <limits.h>
#include <math.h>
#include <stdint.h>
#include <string.h>

namespace
{
	int const kRingSegments = 160;
	uint32_t const kNodeColour = 0xFF808080u;
	double const kPi = 3.14159265358979323846;

	// one number of a place, held to kStarOrbitMostWorld each way (cut toward 0 inside it, as a plain cast would); a NaN is 0
	int32_t Held(double v)
	{
		if (!(v == v))
		{
			return 0;
		}

		double const most = (double)host::kStarOrbitMostWorld;

		return v >= most ? host::kStarOrbitMostWorld : (v <= -most ? -host::kStarOrbitMostWorld : (int32_t)v);
	}

	uint32_t ColourOf(StarSystem::Body const &body, double light)
	{
		int const r = (int)(body.red * light), g = (int)(body.green * light), b = (int)(body.blue * light);

		return 0xFF000000u | ((uint32_t)(r & 255) << 16) | ((uint32_t)(g & 255) << 8) | (uint32_t)(b & 255);
	}

	void AddLine(std::vector<host::TrackLine> *lines, StarSystem::Way a, StarSystem::Way b, uint32_t colour)
	{
		host::TrackLine line;

		host::StarOrbit_ToWorld(a, line.from);
		host::StarOrbit_ToWorld(b, line.to);
		line.colour = colour;
		lines->push_back(line);
	}

	// a small cross of three lines, `half` millimetres each way
	void AddCross(std::vector<host::TrackLine> *lines, StarSystem::Way at, double half)
	{
		AddLine(lines, StarSystem::Plus(at, { -half, 0.0, 0.0 }), StarSystem::Plus(at, { half, 0.0, 0.0 }), kNodeColour);
		AddLine(lines, StarSystem::Plus(at, { 0.0, -half, 0.0 }), StarSystem::Plus(at, { 0.0, half, 0.0 }), kNodeColour);
		AddLine(lines, StarSystem::Plus(at, { 0.0, 0.0, -half }), StarSystem::Plus(at, { 0.0, 0.0, half }), kNodeColour);
	}

	// eight triangles round the place, `half` millimetres to each corner (at most kStarOrbitMostHalf, and the place at most kStarOrbitMostWorld from
	// the middle, so each corner's sum stays inside 32 bits), each face its own shade so it reads as a solid
	void AddSolid(std::vector<host::StarOrbitTriangle> *triangles, int32_t const at[3], int32_t half, StarSystem::Body const &body)
	{
		int32_t const corner[6][3] = {
			{ at[0] + half, at[1], at[2] }, { at[0] - half, at[1], at[2] }, { at[0], at[1] + half, at[2] },
			{ at[0], at[1] - half, at[2] }, { at[0], at[1], at[2] + half }, { at[0], at[1], at[2] - half } };
		int const faces[8][3] = { { 0, 3, 4 }, { 3, 1, 4 }, { 1, 2, 4 }, { 2, 0, 4 }, { 3, 0, 5 }, { 1, 3, 5 }, { 2, 1, 5 }, { 0, 2, 5 } };
		double const light[8] = { 1.0, 0.85, 0.6, 0.75, 0.9, 0.7, 0.5, 0.65 };

		for (int f = 0; f < 8; f++)
		{
			host::StarOrbitTriangle t;

			for (int i = 0; i < 3; i++)
			{
				t.a[i] = corner[faces[f][0]][i];
				t.b[i] = corner[faces[f][1]][i];
				t.c[i] = corner[faces[f][2]][i];
			}

			t.colour = ColourOf(body, light[f]);
			triangles->push_back(t);
		}
	}
}

StarSystem::Reading host::StarOrbit_TakeRecord(std::vector<AvpxRecord> const &records, StarSystem::System *system, bool *has, size_t *taken)
{
	StarSystem::Reading first = { false, "", 0 };

	*system = {};
	*has = false;

	if (taken)
	{
		*taken = records.size();
	}

	for (size_t at = 0; at < records.size(); at++)
	{
		AvpxRecord const &record = records[at];

		// every record starts with its 12-byte heading (its name and length); the body after it is the reader's
		if (record.kind != StarSystem::kRecordName || record.bytes.size() < 12 || record.bytes.size() - 12 > (size_t)INT_MAX)
		{
			continue;
		}

		StarSystem::System read = {};
		StarSystem::Reading const reading = StarSystem::Read(record.bytes.data() + 12, (int)(record.bytes.size() - 12), &read);

		if (reading.read)
		{
			*system = read;
			*has = true;

			if (taken)
			{
				*taken = at;
			}

			return reading;
		}

		// left out, as the game leaves it: the first one's words are kept for when none reads
		if (!*has)
		{
			first = reading;
		}

		*has = true;
	}

	return first;
}

int64_t host::StarOrbit_Clock(StarSystem::System const &system, int64_t eighths)
{
	int64_t const step = (int64_t)(system.bodies[0].turn / 8) * (int64_t)system.pace;   // an eighth of the first body's turn, in clock steps
	int64_t const start = (int64_t)system.start * (int64_t)system.pace;                // under 2^53 by the reader's limits (star_system.h)
	int64_t const room = ((int64_t)1 << 53) - 1 - start;                               // what the eighths may add, and the clock stay exact
	int64_t const steps = (eighths <= 0 || step <= 0 || room <= 0) ? 0 : (eighths > room / step ? room / step : eighths);

	return start + steps * step;
}

bool host::StarOrbit_ClockMoves(StarSystem::System const &system, int64_t eighths)
{
	return eighths >= 0 && eighths < INT64_MAX && StarOrbit_Clock(system, eighths + 1) != StarOrbit_Clock(system, eighths);
}

double host::StarOrbit_TrueScale(StarSystem::System const &system)
{
	// THE ORBITS' REACH, NEVER A BODY'S WIDTH (changed 2026-12-12 by Melanikus): the farthest any orbit takes a body from the middle (its parent's
	// farthest, plus its own orbit's farthest point) is drawn at kStarOrbitFit. Before, half of each body's width was added too, so a moon or a
	// planet made wider (a new look, a width typed) moved the whole system's scale, and every orbit on the screen with it. A width now moves only
	// that body's own solid. A system with no orbit at all (a star alone at the middle) has nothing else to fit: its widest body is fitted, so it shows
	double farthest[StarSystem::kMostBodies] = {};
	double most = 0.0, widestHalf = 0.0;

	for (int k = 0; k < system.count && k < StarSystem::kMostBodies; k++)
	{
		StarSystem::Body const &body = system.bodies[k];
		double const from = (body.parent >= 0 && body.parent < k) ? farthest[body.parent] : 0.0;

		farthest[k] = from + (double)body.farthest * 1000.0;
		most = farthest[k] > most ? farthest[k] : most;
		widestHalf = (double)body.sizeKm / 2.0 > widestHalf ? (double)body.sizeKm / 2.0 : widestHalf;
	}

	most = most > 0.0 ? most : widestHalf;
	return most > 0.0 ? kStarOrbitFit / most : 0.0;
}

void host::StarOrbit_ToWorld(StarSystem::Way mm, int32_t out[3])
{
	double const most = (double)host::kStarOrbitMostWorld;
	double const widest = fmax(fabs(mm.x), fmax(fabs(mm.y), fabs(mm.z)));

	// past the edge on any axis: the whole place brought in, its way kept (a NaN fails both tests and Held makes it 0)
	if (widest > most && isfinite(widest))
	{
		mm = StarSystem::Times(mm, most / widest);
	}

	out[0] = Held(mm.x);
	out[1] = Held(-mm.z);
	out[2] = Held(mm.y);
}

void host::StarOrbit_WorldWay(StarSystem::Way way, double out[3])
{
	out[0] = way.x;
	out[1] = -way.z;
	out[2] = way.y;
}

StarSystem::Way host::StarOrbit_FromWorldWay(double const way[3])
{
	return { way[0], way[2], -way[1] };
}

void host::StarOrbit_Scales(StarSystem::System const &system, StarOrbitLook const &look, double mmPerKm[StarSystem::kMostBodies])
{
	int const count = system.count < StarSystem::kMostBodies ? (system.count > 0 ? system.count : 0) : StarSystem::kMostBodies;

	for (int k = 0; k < StarSystem::kMostBodies; k++)
	{
		mmPerKm[k] = (look.heldScales && k < count) ? look.heldScales[k] : 0.0;
	}

	if (look.heldScales || count <= 0)
	{
		return;
	}

	for (int k = 0; k < count; k++)
	{
		mmPerKm[k] = look.trueScale;
	}
}

namespace
{
	// Each body's place as drawn at this clock (millimetres, in the system's frame) and its orbit's scale: StarOrbit_Draw's and StarOrbit_DrawnOrbit's
	// one sum. A body is its parent's drawn place plus its true way from its parent at its own scale (a parent is listed first: Read's rule)
	void DrawnPlaces(StarSystem::System const &system, int64_t clock, host::StarOrbitLook const &look, int count, StarSystem::Way *drawnAt, double *mmPerKm)
	{
		StarSystem::Way places[StarSystem::kMostBodies];

		StarSystem::PlacesAt(system, clock, places);
		host::StarOrbit_Scales(system, look, mmPerKm);

		for (int k = 0; k < count; k++)
		{
			StarSystem::Body const &body = system.bodies[k];
			bool const hasParent = body.parent >= 0 && body.parent < k;
			StarSystem::Way const trueFrom = hasParent ? places[body.parent] : StarSystem::Way { 0.0, 0.0, 0.0 };
			// a body round the middle: from the middle as drawn, which is the look's middleKm away from the world's middle (0 for the system's own)
			StarSystem::Way const drawnFrom = hasParent ? drawnAt[body.parent] : StarSystem::Times(look.middleKm, -mmPerKm[k]);

			drawnAt[k] = StarSystem::Plus(drawnFrom, StarSystem::Times(StarSystem::Minus(places[k], trueFrom), mmPerKm[k]));
		}
	}
}

bool host::StarOrbit_DrawnOrbit(StarSystem::System const &system, int64_t clock, StarOrbitLook const &look, int body, StarSystem::Way *from, double *mmPerKm)
{
	int const count = system.count < StarSystem::kMostBodies ? system.count : StarSystem::kMostBodies;

	if (body < 0 || body >= count || !system.bodies[body].used || system.bodies[body].closest <= 0 || (!look.heldScales && !(look.trueScale > 0.0)))
	{
		return false;
	}

	StarSystem::Way drawnAt[StarSystem::kMostBodies];
	double scales[StarSystem::kMostBodies];

	DrawnPlaces(system, clock, look, count, drawnAt, scales);

	int const parent = system.bodies[body].parent;

	*from = (parent >= 0 && parent < body) ? drawnAt[parent] : StarSystem::Times(look.middleKm, -scales[body]);
	*mmPerKm = scales[body];
	return scales[body] > 0.0;
}

void host::StarOrbit_Draw(StarSystem::System const &system, int64_t clock, StarOrbitLook const &look, std::vector<TrackLine> *lines,
                          std::vector<StarOrbitTriangle> *triangles, std::vector<StarOrbitMark> *marks)
{
	int const count = system.count < StarSystem::kMostBodies ? system.count : StarSystem::kMostBodies;

	if (count <= 0 || (!look.heldScales && !(look.trueScale > 0.0)))
	{
		return;
	}

	StarSystem::Way drawnAt[StarSystem::kMostBodies];   // each body's place as drawn, in millimetres in the system's frame
	double mmPerKm[StarSystem::kMostBodies];            // each body's own orbit's scale

	DrawnPlaces(system, clock, look, count, drawnAt, mmPerKm);

	for (int k = 0; k < count; k++)
	{
		StarSystem::Body const &body = system.bodies[k];
		bool const hasParent = body.parent >= 0 && body.parent < k;   // Read's rule: a parent is listed first
		// the same rule as DrawnPlaces: a body round the middle is drawn from the middle as drawn, not from the world's middle,
		// or its orbit line would sit round whatever the camera is looking at while its ball and grips sit round the sun
		StarSystem::Way const drawnFrom = hasParent ? drawnAt[body.parent] : StarSystem::Times(look.middleKm, -mmPerKm[k]);

		if (!body.used)
		{
			continue;
		}

		StarSystem::Way closestAt = { 0.0, 0.0, 0.0 }, farthestAt = { 0.0, 0.0, 0.0 };   // the grey marks' places, for their labels

		if (body.closest > 0)
		{
			StarSystem::Orbit const orbit = StarSystem::OrbitOf(body);
			double const s = mmPerKm[k];

			for (int i = 0; i < kRingSegments; i++)
			{
				StarSystem::Way const p0 = StarSystem::OnOrbit(orbit, 2.0 * kPi * i / kRingSegments);
				StarSystem::Way const p1 = StarSystem::OnOrbit(orbit, 2.0 * kPi * (i + 1) / kRingSegments);

				AddLine(lines, StarSystem::Plus(drawnFrom, StarSystem::Times(p0, s)), StarSystem::Plus(drawnFrom, StarSystem::Times(p1, s)), ColourOf(body, 1.0));
			}

			// the node line between the two points where the orbit crosses the flat, and a short tick up at the rising one
			StarSystem::Way along, quarter, square;

			StarSystem::CircleWays(body, &along, &quarter, &square);

			StarSystem::Way const rising = StarSystem::Plus(drawnFrom, StarSystem::Times(StarSystem::FromNode(body, 0.0), s));
			StarSystem::Way const falling = StarSystem::Plus(drawnFrom, StarSystem::Times(StarSystem::FromNode(body, 180.0), s));

			AddLine(lines, falling, rising, kNodeColour);
			AddLine(lines, rising, StarSystem::Plus(rising, StarSystem::Times(square, orbit.a * s * 0.08)), kNodeColour);

			// the closest and the farthest points
			closestAt = StarSystem::Plus(drawnFrom, StarSystem::Times(StarSystem::OnOrbit(orbit, 0.0), s));
			farthestAt = StarSystem::Plus(drawnFrom, StarSystem::Times(StarSystem::OnOrbit(orbit, kPi), s));
			AddCross(lines, closestAt, orbit.a * s * 0.03);
			AddCross(lines, farthestAt, orbit.a * s * 0.03);
		}

		int32_t at[3];

		StarOrbit_ToWorld(drawnAt[k], at);

		// its half-width: its true width at the true scale, but never under a hundredth of its distance from the eye,
		// so a far one still shows; then held to 1 .. kStarOrbitMostHalf
		double const dx = (double)at[0] - (double)look.eye[0], dy = (double)at[1] - (double)look.eye[1], dz = (double)at[2] - (double)look.eye[2];
		double const seenHalf = look.eyeKnown ? sqrt(dx * dx + dy * dy + dz * dz) / 100.0 : 300.0;
		double const ownHalf = (double)body.sizeKm / 2.0 * look.trueScale;
		double const half = ownHalf > seenHalf ? ownHalf : seenHalf;
		double const most = (double)kStarOrbitMostHalf;

		int32_t const drawnHalf = (int32_t)(!(half >= 1.0) ? 1.0 : (half > most ? most : half));

		AddSolid(triangles, at, drawnHalf, body);

		if (marks)
		{
			StarOrbitMark mark;

			mark.body = k;
			memcpy(mark.at, at, sizeof(mark.at));
			mark.half = drawnHalf;
			mark.apses = body.closest > 0;

			if (mark.apses)
			{
				StarOrbit_ToWorld(closestAt, mark.periapsis);
				StarOrbit_ToWorld(farthestAt, mark.apoapsis);
			}

			marks->push_back(mark);
		}
	}
}

bool host::StarOrbit_InFrontOfTheEye(TrackLine *line, double const eye[3], double const ahead[3], double most, double nearest)
{
	if (!line || !(nearest > 0.0) || !(most > nearest))
	{
		return false;
	}

	// each end as a way from the eye, and how far ahead of it each is
	double a[3], b[3];

	for (int i = 0; i < 3; i++)
	{
		a[i] = (double)line->from[i] - eye[i];
		b[i] = (double)line->to[i] - eye[i];
	}

	double aAhead = a[0] * ahead[0] + a[1] * ahead[1] + a[2] * ahead[2];
	double bAhead = b[0] * ahead[0] + b[1] * ahead[1] + b[2] * ahead[2];

	// a number that isn't one (NaN, from an eye or way that isn't), or a line wholly behind the eye: left out
	if (!isfinite(aAhead) || !isfinite(bAhead) || (aAhead < nearest && bAhead < nearest))
	{
		return false;
	}

	// one end behind: the line cut where it is `nearest` ahead (the other end is at least that far ahead, so the two aheads differ)
	if (aAhead < nearest)
	{
		double const t = (nearest - aAhead) / (bAhead - aAhead);

		for (int i = 0; i < 3; i++)
		{
			a[i] += (b[i] - a[i]) * t;
		}

		aAhead = nearest;
	}
	else if (bAhead < nearest)
	{
		double const t = (nearest - bAhead) / (aAhead - bAhead);

		for (int i = 0; i < 3; i++)
		{
			b[i] += (a[i] - b[i]) * t;
		}

		bAhead = nearest;
	}

	// an end past `most`: brought in along its own way from the eye (the same pixel), to `most` ahead
	double const aShrink = aAhead > most ? most / aAhead : 1.0;
	double const bShrink = bAhead > most ? most / bAhead : 1.0;

	for (int i = 0; i < 3; i++)
	{
		line->from[i] = Held(floor(eye[i] + a[i] * aShrink + 0.5));
		line->to[i] = Held(floor(eye[i] + b[i] * bShrink + 0.5));
	}

	return true;
}
