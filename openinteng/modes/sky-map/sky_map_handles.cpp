// See sky_map_handles.h. Written 2026-12-12 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".

#include "sky_map_handles.h"

#include <math.h>
#include <stdint.h>
#include <stdio.h>

#include <functional>
#include <string>
#include <vector>

#include "gizmo.h"       // GizmoFrame, Gizmo_AlongAxis, Gizmo_OnRingPlane: where the pointer's line passes an axis, or meets a plane
#include "star_home.h"   // StarHome_DegreesWords
#include "sun_light.h"   // SunSums::JetWay: the way a pulsar's beams point, the game's own sum (a pulsar's beam grip, BeamSpinLine)

namespace
{
	uint32_t const kApsisColour = 0xFFFFB020u;   // periapsis and apoapsis: amber
	uint32_t const kNodeColour = 0xFF20E0FFu;    // the node and the tilt: cyan
	uint32_t const kDraggedColour = 0xFFFFFFFFu;
	double const kGripOfTheEye = 1.0 / 90.0;     // a grip's half-width: this much of its parent's distance from the eye (about 6 pixels on a view
	                                             // 1,000 pixels wide: 5.7 in a run of 2026-12-12), so it is as big on the screen however near the eye is
	double const kGripOfTheOrbit = 0.04;         // with no eye known: this much of the orbit's half-width
	double const kTiltArm = 0.35;                // the tilt's arm, out of the node's grip: this much of the orbit's half-width
	double const kNodeOut = 1.25;                // the node's grip: this many times as far from the parent as the orbit is at its rising node (our
	                                             // choice, 2026-12-12: off the periapsis's grip, which starts at the node)
	double const kFarOffTheView = 1000000.0;     // a grip projected farther off the view than this (pixels) is taken as not on it
	double const kGripsApart = 5.0;              // the node's grip at least this many grip half-widths past the orbit, and the tilt's arm long enough
	                                             // to show that many from straight above, so two grips are never within two presses' reach however
	                                             // small the orbit is drawn (our choice, 2026-12-12: a moon's orbit drawn 70 pixels across had its
	                                             // periapsis, node and tilt within 9 pixels, and a press reaches 12; five half-widths are about 28
	                                             // pixels on a view 1,000 pixels wide, three were 17)
	// NO TILT: what the tilt searches below give back when the grip isn't on the view. Not -1 (2026-12-14): a tilt may be under 0 now, and a
	// minus answer read as "not on the view" dropped every drag below 0
	int const kNoTilt = INT32_MIN;
	int const kTiltFirstStep = 50;               // the tilt drag's steps from the press: half a degree (hundredths), then every hundredth round it
	double const kLabelClear = 2.0;              // a label is kept this many pixels clear of a grip's drawn diamond (our choice, 2026-12-12)
	double const kFineAxisPixels = 200.0;        // an orbit whose long axis is drawn shorter than this (pixels) moves its periapsis or apoapsis
	                                             // at that share of the pointer's pace (our choice, 2026-12-12: a moon's orbit drawn 32 pixels
	                                             // long moved 24 thousand km a pixel, and a 20 pixel pull took its periapsis from 384 thousand km to
	                                             // the least the drag allows; at this one a pixel is a 200th of the long axis at most)
	double const kFineLeastShare = 0.1;          // but never slower than this share of the pointer's pace (our choice, 2026-12-12): an orbit
	                                             // squashed to a point is drawn about 0 pixels long, and its apoapsis, the grip that makes it
	                                             // bigger again, would hardly move
	// THE BALL'S OWN GRIPS (added 2026-12-14; the sizes our choice, that day)
	uint32_t const kAxisColour = 0xFFA0FF40u;    // the spin axis and its grip: lime
	uint32_t const kPlaceColour = 0xFFFF80D0u;   // the place's grip, the circle of the map's latitude and its meridian: pink
	double const kPlaceOut = 1.5;                // the place's grip and its two lines: this many of the ball's drawn half-widths from its middle
	double const kAxisOut = 2.2;                 // the axis's grip, at its north end: this many half-widths out
	double const kBallGripClear = 2.5;           // the axis's and the lean's grips this many grip half-widths off the body's middle on the screen,
	                                             // or they are not offered (about a press's reach, kSkyHandlePixels)
	double const kAxisSouth = 1.3;               // the axis line's other end, past the south pole: this many half-widths out
	int const kPlaceCircleSegments = 48;         // the latitude's circle and its meridian, each all the way round
	int const kCircleHitSegments = 96;           // a circle's line is pressed (and hovered) on this many straight pieces, finer than drawn so its
	                                             // nearest point is near the line as drawn (our choice, 2026-12-14)
	int const kAxisFirstStep = 50;               // the axis drag's steps from the press: half a degree (hundredths), then every hundredth round it

	double Dot(double const a[3], double const b[3])
	{
		return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
	}

	// a place of the world in doubles, held to the drawing's whole numbers (a number that isn't one is 0), as star_orbit_sums.cpp holds its own
	int32_t Held(double v)
	{
		if (!(v == v))
		{
			return 0;
		}

		double const most = (double)host::kStarOrbitMostWorld;

		return v >= most ? host::kStarOrbitMostWorld : (v <= -most ? -host::kStarOrbitMostWorld : (int32_t)v);
	}

	void Whole(double const at[3], int32_t out[3])
	{
		for (int i = 0; i < 3; i++)
		{
			out[i] = Held(at[i]);
		}
	}

	// a place in the system's frame (millimetres) into the level's, as doubles
	void ToWorld(StarSystem::Way place, double out[3])
	{
		host::StarOrbit_WorldWay(place, out);
	}

	// THE LEAN'S PLACE if the orbit leaned `tilt` (added 2026-12-14): the orbit leans about its node line through the parent as one piece, so the
	// body's way from its parent keeps its parts along the orbit's along way and its quarter way, and the grip stays square to the plane below it
	void LeanAt(StarSystem::Body one, int tilt, host::SkyHandles const &handles, double out[3])
	{
		StarSystem::Way along, quarter, square;

		one.tilt = tilt;
		StarSystem::CircleWays(one, &along, &quarter, &square);

		StarSystem::Way const off = StarSystem::Plus(StarSystem::Plus(StarSystem::Times(along, handles.leanAlong), StarSystem::Times(quarter, handles.leanQuarter)),
		                                             StarSystem::Times(square, -handles.leanOut));
		double way[3];

		host::StarOrbit_WorldWay(off, way);

		for (int i = 0; i < 3; i++)
		{
			out[i] = handles.parent[i] + way[i];
		}
	}

	// A grip: the twelve edges of the six points round it, `half` each way along the level's axes
	void AddDiamond(std::vector<host::TrackLine> *lines, double const at[3], double half, uint32_t colour)
	{
		double points[6][3];

		for (int p = 0; p < 6; p++)
		{
			for (int i = 0; i < 3; i++)
			{
				points[p][i] = at[i] + ((p / 2 == i) ? ((p & 1) ? half : -half) : 0.0);
			}
		}

		for (int a = 0; a < 6; a++)
		{
			for (int b = a + 1; b < 6; b++)
			{
				if (a / 2 == b / 2)
				{
					continue;   // opposite points: not an edge
				}

				host::TrackLine line;

				Whole(points[a], line.from);
				Whole(points[b], line.to);
				line.colour = colour;
				lines->push_back(line);
			}
		}
	}

	bool HasHandles(StarSystem::System const &system, int body)
	{
		if (body < 0 || body >= system.count || body >= StarSystem::kMostBodies)
		{
			return false;
		}

		StarSystem::Body const &one = system.bodies[body];

		return one.used && (one.kind == StarSystem::kPlanet || one.kind == StarSystem::kMoon) && one.closest > 0 && one.turn > 0;
	}

	// A STAR OF A BINARY (added 2026-12-14): one of exactly two stars (a black hole or a pulsar counts as one), on an orbit round the middle. It has
	// one grip, the pair's inclination (the tilt's), and its drag leans both stars' orbits alike (StarEdit_SetPairTilt); nothing else of the pair's
	bool IsPairStar(StarSystem::System const &system, int body)
	{
		if (body < 0 || body >= system.count || body >= StarSystem::kMostBodies)
		{
			return false;
		}

		int stars = 0;

		for (int i = 0; i < system.count && i < StarSystem::kMostBodies; i++)
		{
			int const kind = system.bodies[i].kind;

			stars += (kind == StarSystem::kStar || kind == StarSystem::kBlackHole || kind == StarSystem::kPulsar) ? 1 : 0;
		}

		StarSystem::Body const &one = system.bodies[body];
		bool const star = one.kind == StarSystem::kStar || one.kind == StarSystem::kBlackHole || one.kind == StarSystem::kPulsar;

		return stars == 2 && star && one.used && one.parent < 0 && one.closest > 0 && one.turn > 0;
	}

	// THE BALL AS DRAWN (added 2026-12-14): where StarOrbit_Draw puts the body's ball at this clock and look, and its drawn half-width, the same
	// numbers Sky Map's frame draws it with (its marks). False when it isn't drawn
	bool BallOf(StarSystem::System const &system, int64_t clock, host::StarOrbitLook const &look, int body, double at[3], double *half)
	{
		std::vector<host::TrackLine> lines;
		std::vector<host::StarOrbitTriangle> triangles;
		std::vector<host::StarOrbitMark> marks;

		host::StarOrbit_Draw(system, clock, look, &lines, &triangles, &marks);

		for (host::StarOrbitMark const &mark : marks)
		{
			if (mark.body == body)
			{
				for (int i = 0; i < 3; i++)
				{
					at[i] = (double)mark.at[i];
				}

				*half = (double)mark.half;
				return mark.half > 0;
			}
		}

		return false;
	}

	// A PULSAR (added 2026-12-14): a body of the record's pulsar kind, in the sky
	bool IsPulsar(StarSystem::System const &system, int body)
	{
		return body >= 0 && body < system.count && body < StarSystem::kMostBodies && system.bodies[body].used && system.bodies[body].kind == StarSystem::kPulsar;
	}

	// THE LINE A PULSAR'S BEAMS SPIN ABOUT, with this beam axis tilt (hundredths of a degree), in the level's world, 1 long, from the way to it from the
	// home (1 long). The game's own sum, not a copy: SunSums::JetWay gives one beam's way at a point of its turn, and the beams half a turn apart lie
	// either side of that line alike (the cone round it), so the two added point along it. False when there is no such line
	bool BeamSpinLine(double const beamFrom[3], int axisTilt, double out[3])
	{
		float const toStar[3] = { (float)beamFrom[0], (float)beamFrom[1], (float)beamFrom[2] };
		float first[3], second[3];

		SunSums::JetWay(toStar, 0.0f, first, (float)axisTilt / 100.0f);
		SunSums::JetWay(toStar, 0.5f, second, (float)axisTilt / 100.0f);

		double const sum[3] = { (double)first[0] + (double)second[0], (double)first[1] + (double)second[1], (double)first[2] + (double)second[2] };
		double const length = sqrt(sum[0] * sum[0] + sum[1] * sum[1] + sum[2] * sum[2]);

		if (!(length > 0.0001))
		{
			return false;
		}

		for (int i = 0; i < 3; i++)
		{
			out[i] = sum[i] / length;
		}

		return true;
	}

	// The spin axis of a planet or a moon with this axis tilt, in the system's frame, 1 long: its orbit's square, leaned toward its orbit's quarter
	// way (star_system.h GroundAt's and SkyFrom's own sum)
	StarSystem::Way SpinAxisOf(StarSystem::Body const &one, int axisTilt)
	{
		StarSystem::Way along, quarter, square;
		double const lean = (double)axisTilt / 100.0 * StarSystem::kDegree;

		StarSystem::CircleWays(one, &along, &quarter, &square);
		return StarSystem::Minus(StarSystem::Times(square, cos(lean)), StarSystem::Times(quarter, sin(lean)));
	}

	// The way up from the home's middle through the map's spot, in the system's frame, with the map at this longitude, at this clock (GroundAt's own
	// sum); false when the system has no home to stand on
	bool HomeUpAt(StarSystem::System system, int64_t clock, int longitude, StarSystem::Way *up)
	{
		if (system.standsOn < 0 || system.standsOn >= system.count || system.standsOn >= StarSystem::kMostBodies)
		{
			return false;
		}

		StarSystem::Way places[StarSystem::kMostBodies];

		system.longitude = longitude;
		StarSystem::PlacesAt(system, clock, places);
		*up = StarSystem::GroundAt(system, clock, places).up;
		return true;
	}

	// A GRIP THAT GOES ROUND A PATH, ONE NUMBER SAYING WHERE (added 2026-12-14, the axis's drag, as the orbit's tilt drag works):
	// placeOf gives the grip's place in the level for a number. How far from (x, y) the grip is drawn for a number, -1 when it isn't ahead of the
	// camera or lands far off the view
	typedef std::function<bool(int, double[3])> GripPlaceOf;

	double GripOffFor(host::PickCamera const &camera, GripPlaceOf const &placeOf, int value, double x, double y)
	{
		double at[3];
		int32_t whole[3];
		double px = 0.0, py = 0.0, ahead = 0.0;

		if (!placeOf(value, at))
		{
			return -1.0;
		}

		Whole(at, whole);

		if (!host::PickRay_Project(camera, whole, &px, &py, &ahead) || !(ahead > 0.0) || !(px > -kFarOffTheView && px < kFarOffTheView) ||
		    !(py > -kFarOffTheView && py < kFarOffTheView))
		{
			return -1.0;
		}

		return sqrt((px - x) * (px - x) + (py - y) * (py - y));
	}

	// A NUMBER'S RANGE ON A PATH: least to most, the path stopping at both ends
	struct PathRange
	{
		int least;
		int most;
	};

	// `value` moved by `by` on the path; false past either end
	bool Stepped(int value, int by, PathRange const &range, int *out)
	{
		long long const next = (long long)value + (long long)by;

		*out = (int)next;
		return next >= (long long)range.least && next <= (long long)range.most;
	}

	// From the press's number, steps of `step` up or down while each lands the grip nearer (x, y) than the one before (so a drag keeps to its own
	// side of a path seen edge-on), then every 1 within a step either side of where that stopped: *out the number drawn nearest. False when the
	// press's own grip isn't on the view
	bool FollowThePointer(host::PickCamera const &camera, GripPlaceOf const &placeOf, int pressed, int step, PathRange const &range, double x, double y,
	                      int *out)
	{
		double const there = GripOffFor(camera, placeOf, pressed, x, y);

		if (there < 0.0 || step <= 0)
		{
			return false;
		}

		int taken = pressed;
		double best = there;
		int const mostSteps = (range.most - range.least) / step + 1;   // from one end to the other at most

		for (int way = -1; way <= 1; way += 2)
		{
			int at = pressed;
			double off = there;

			for (int n = 0; n < mostSteps; n++)
			{
				int next = 0;

				if (!Stepped(at, way * step, range, &next))
				{
					break;
				}

				double const nextOff = GripOffFor(camera, placeOf, next, x, y);

				if (nextOff < 0.0 || !(nextOff < off))
				{
					break;
				}

				at = next;
				off = nextOff;
			}

			if (off < best)
			{
				taken = at;
				best = off;
			}
		}

		// every 1 within a step either side
		int fine = taken;

		for (int by = -step; by <= step; by++)
		{
			int value = 0;

			if (!Stepped(taken, by, range, &value))
			{
				continue;
			}

			double const off = GripOffFor(camera, placeOf, value, x, y);

			if (off >= 0.0 && off < best)
			{
				fine = value;
				best = off;
			}
		}

		*out = fine;
		return true;
	}

	// THE TILT'S ARM (changed 2026-12-12): the way it stands out of the node's grip, half way between the orbit's plane (the way a quarter turn
	// on from the node) and square to it, so it leans with the orbit about the node line. Square to the orbit alone, it pointed at an eye
	// straight above a flat orbit, and its grip sat on the node's (the camera a new system opens with looks straight down); in the plane
	// alone, a small lean would hardly move its grip seen from there. Half way, seen from straight above, its grip moves the more steadily
	// the more it leans, from 0 to 135 degrees
	StarSystem::Way TiltArmWay(StarSystem::Body const &one)
	{
		StarSystem::Way along, quarter, square;

		StarSystem::CircleWays(one, &along, &quarter, &square);
		return StarSystem::Times(StarSystem::Plus(quarter, square), 1.0 / sqrt(2.0));
	}
}

char const *host::SkyHandle_Name(SkyHandle handle)
{
	switch (handle)
	{
	case SkyHandle::Body: return "body";
	case SkyHandle::Closest: return "periapsis";
	case SkyHandle::Farthest: return "apoapsis";
	case SkyHandle::Node: return "node";
	case SkyHandle::Tilt: return "tilt";
	case SkyHandle::Axis: return "axis";
	case SkyHandle::Place: return "place";
	case SkyHandle::Parallel: return "parallel";
	case SkyHandle::Meridian: return "meridian";
	case SkyHandle::Lean: return "lean";
	case SkyHandle::Falling: return "descending";
	default: return "none";
	}
}

namespace
{
	// THE PLACE'S TWO CIRCLES (added 2026-12-14): the point of one at angle t (radians), from the handles. The latitude's circle (Parallel) goes
	// round the spin axis through the place's grip, t 0 at the grip; the meridian goes through both poles and the grip, at the grip's distance from
	// the ball's middle, t 0 where it crosses the equator and the grip's latitude at the grip. False when the grip isn't shown, or stands on a pole
	// (no circle round the axis there, and no one meridian)
	bool CirclePoint(host::SkyHandles const &handles, host::SkyHandle circle, double t, double p[3])
	{
		if (!handles.on[(int)host::SkyHandle::Place] || !(handles.placeOut > 0.0))
		{
			return false;
		}

		double const *const a = handles.axis;
		double const *const grip = handles.at[(int)host::SkyHandle::Place];
		double from[3], along[3], flat = 0.0;

		for (int i = 0; i < 3; i++)
		{
			from[i] = grip[i] - handles.ball[i];
		}

		double const up = Dot(from, a);

		for (int i = 0; i < 3; i++)
		{
			along[i] = from[i] - a[i] * up;   // the grip's way out from the axis
			flat += along[i] * along[i];
		}

		flat = sqrt(flat);

		if (!(flat > handles.placeOut * 1e-6))
		{
			return false;
		}

		if (circle == host::SkyHandle::Parallel)
		{
			double across[3];   // the axis crossed with along: a quarter turn round the axis from it, as long

			across[0] = a[1] * along[2] - a[2] * along[1];
			across[1] = a[2] * along[0] - a[0] * along[2];
			across[2] = a[0] * along[1] - a[1] * along[0];

			for (int i = 0; i < 3; i++)
			{
				p[i] = handles.ball[i] + a[i] * up + along[i] * cos(t) + across[i] * sin(t);
			}

			return true;
		}

		if (circle == host::SkyHandle::Meridian)
		{
			for (int i = 0; i < 3; i++)
			{
				p[i] = handles.ball[i] + along[i] / flat * handles.placeOut * cos(t) + a[i] * handles.placeOut * sin(t);
			}

			return true;
		}

		return false;
	}
}

namespace
{
	// A PULSAR'S BEAM GRIP (added 2026-12-14; the ask that day: its beam inclination picked in Sky Map, a grip, only on a pulsar): the ball's axis
	// grip, on the line its beams spin about (BeamSpinLine) as far out as a planet's axis grip, kAxisOut of its drawn half-width, or past
	// (kGripsApart grip half-widths, given) if that is farther. Its grip's size a share of its distance from the eye (or its drawn half-width when
	// the eye isn't known). False, and nothing set, when the pulsar or the home isn't drawn, or they are drawn on the one spot
	bool BeamGrip(StarSystem::System const &system, int64_t clock, host::StarOrbitLook const &look, int body, double past, host::SkyHandles *handles)
	{
		double ball[3], home[3], ballHalf = 0.0, homeHalf = 0.0;

		if (!IsPulsar(system, body) || system.standsOn == body || !BallOf(system, clock, look, body, ball, &ballHalf) ||
			!BallOf(system, clock, look, system.standsOn, home, &homeHalf))
		{
			return false;
		}

		double from[3] = { ball[0] - home[0], ball[1] - home[1], ball[2] - home[2] };
		double const length = sqrt(from[0] * from[0] + from[1] * from[1] + from[2] * from[2]);
		double axis[3];

		if (!(length >= 1.0))
		{
			return false;
		}

		for (int i = 0; i < 3; i++)
		{
			from[i] /= length;
		}

		if (!BeamSpinLine(from, system.bodies[body].axisTilt, axis))
		{
			return false;
		}

		double grip = ballHalf;

		if (look.eyeKnown)
		{
			double const dx = ball[0] - look.eye[0], dy = ball[1] - look.eye[1], dz = ball[2] - look.eye[2];
			double const seen = sqrt(dx * dx + dy * dy + dz * dz) * kGripOfTheEye;

			grip = (seen > 1.0 && seen < (double)host::kStarOrbitMostHalf) ? seen : grip;
		}

		double const apart = (past > 0.0) ? past : kGripsApart * grip;
		double const axisOut = (ballHalf * kAxisOut > ballHalf + apart) ? ballHalf * kAxisOut : ballHalf + apart;

		for (int i = 0; i < 3; i++)
		{
			handles->ball[i] = ball[i];
			handles->axis[i] = axis[i];
			handles->beamFrom[i] = from[i];
			handles->at[(int)host::SkyHandle::Axis][i] = ball[i] + axis[i] * axisOut;
		}

		handles->axisOut = axisOut;
		handles->pulsar = true;
		handles->shown = true;
		handles->grip = (handles->grip > 0.0) ? handles->grip : grip;
		handles->half[(int)host::SkyHandle::Axis] = grip;
		handles->on[(int)host::SkyHandle::Axis] = true;
		return true;
	}
}

host::SkyHandles host::SkyHandle_Of(StarSystem::System const &system, int64_t clock, StarOrbitLook const &look, int body)
{
	SkyHandles handles;
	StarSystem::Way from = { 0.0, 0.0, 0.0 };
	double s = 0.0;

	if ((!HasHandles(system, body) && !IsPairStar(system, body)) || !StarOrbit_DrawnOrbit(system, clock, look, body, &from, &s))
	{
		BeamGrip(system, clock, look, body, 0.0, &handles);   // a pulsar with no orbit (one standing at the middle): its beam grip alone
		return handles;
	}

	StarSystem::Body const &one = system.bodies[body];
	StarSystem::Orbit const orbit = StarSystem::OrbitOf(one);
	StarSystem::Way along, quarter, square;

	StarSystem::CircleWays(one, &along, &quarter, &square);

	// the body now: its true way from its parent, at its orbit's scale, from its parent's drawn place (as StarOrbit_Draw places it)
	StarSystem::Way places[StarSystem::kMostBodies];

	StarSystem::PlacesAt(system, clock, places);

	StarSystem::Way const fromParent = (one.parent >= 0 && one.parent < body) ? StarSystem::Minus(places[body], places[one.parent]) : places[body];

	ToWorld(from, handles.parent);

	// the grips' spacing unit: a share of the BODY's distance from the eye (changed 2026-12-14: of its parent's before, and close to the home its
	// parent is the star, so every grip there was as big as the star's distance made it); each grip's own size is worked at the end
	double grip = orbit.a * s * kGripOfTheOrbit;
	double bodyAt[3];

	ToWorld(StarSystem::Plus(from, StarSystem::Times(fromParent, s)), bodyAt);

	if (look.eyeKnown)
	{
		double const dx = bodyAt[0] - look.eye[0], dy = bodyAt[1] - look.eye[1], dz = bodyAt[2] - look.eye[2];
		double const seen = sqrt(dx * dx + dy * dy + dz * dz) * kGripOfTheEye;

		grip = (seen > 1.0 && seen < (double)kStarOrbitMostHalf) ? seen : grip;
	}

	// THE NODE'S GRIP AND THE TILT'S ARM, SPACED BY THE GRIPS (changed 2026-12-12): the node's grip a quarter farther out than the orbit is at
	// its rising node, or kGripsApart grip half-widths past it if that is farther; the arm a share of the orbit's half-width, or long enough to
	// show kGripsApart half-widths from straight above (half way out of the orbit's plane: TiltArmWay) if that is longer. A moon's orbit is
	// drawn small, and both were within a press's reach of the periapsis's grip
	StarSystem::Way const atNode = StarSystem::Times(StarSystem::FromNode(one, 0.0), s);   // the orbit where it rises, from its parent
	double const nodeOut = StarSystem::Length(atNode);
	double const past = kGripsApart * grip;
	double const out = (nodeOut > 0.0 && nodeOut * (kNodeOut - 1.0) < past) ? 1.0 + past / nodeOut : kNodeOut;
	StarSystem::Way const nodeGrip = StarSystem::Plus(from, StarSystem::Times(atNode, out));
	double const armOfTheOrbit = orbit.a * s * kTiltArm;
	double const arm = armOfTheOrbit > past * sqrt(2.0) ? armOfTheOrbit : past * sqrt(2.0);

	ToWorld(StarSystem::Plus(from, StarSystem::Times(fromParent, s)), handles.at[(int)SkyHandle::Body]);
	ToWorld(StarSystem::Plus(from, StarSystem::Times(StarSystem::OnOrbit(orbit, 0.0), s)), handles.at[(int)SkyHandle::Closest]);
	ToWorld(StarSystem::Plus(from, StarSystem::Times(StarSystem::OnOrbit(orbit, StarSystem::kPi), s)), handles.at[(int)SkyHandle::Farthest]);
	ToWorld(nodeGrip, handles.at[(int)SkyHandle::Node]);

	// THE DESCENDING NODE'S GRIP (added 2026-12-14): on the node line on the parent's other side, past where the orbit falls through the flat by the
	// same rule as the ascending one's (a quarter farther out, or kGripsApart grip half-widths past it if that is farther)
	StarSystem::Way const atFall = StarSystem::Times(StarSystem::FromNode(one, 180.0), s);   // the orbit where it falls, from its parent
	double const fallOut = StarSystem::Length(atFall);
	double const outFall = (fallOut > 0.0 && fallOut * (kNodeOut - 1.0) < past) ? 1.0 + past / fallOut : kNodeOut;

	ToWorld(StarSystem::Plus(from, StarSystem::Times(atFall, outFall)), handles.at[(int)SkyHandle::Falling]);
	ToWorld(StarSystem::Plus(nodeGrip, StarSystem::Times(TiltArmWay(one), arm)), handles.at[(int)SkyHandle::Tilt]);
	StarOrbit_WorldWay(orbit.closestWay, handles.closestWay);
	StarOrbit_WorldWay(square, handles.square);
	StarOrbit_WorldWay(StarSystem::Way { 0.0, 0.0, 1.0 }, handles.up);

	handles.grip = grip;
	handles.scale = s;
	handles.shown = grip > 0.0 && s > 0.0;

	for (int k = (int)SkyHandle::Body; k <= (int)SkyHandle::Tilt; k++)
	{
		handles.on[k] = handles.shown;
	}

	handles.on[(int)SkyHandle::Falling] = handles.shown;   // the descending node's (added 2026-12-14)

	// THE BALL'S OWN GRIPS (added 2026-12-14): the axis's at the north end of the spin axis, out of the ball as drawn; and on the home, the place's
	// over the map's own spot. The place's clear of the ball by kGripsApart grip half-widths at least, and the axis's that much past it, so
	// the two aren't within two presses' reach of each other however small the ball is drawn
	double ballHalf = 0.0;

	if (handles.shown && BallOf(system, clock, look, body, handles.ball, &ballHalf))
	{
		double const placeOut = (ballHalf * kPlaceOut > ballHalf + past) ? ballHalf * kPlaceOut : ballHalf + past;
		double const axisOut = (ballHalf * kAxisOut > placeOut + past) ? ballHalf * kAxisOut : placeOut + past;

		StarOrbit_WorldWay(SpinAxisOf(one, one.axisTilt), handles.axis);
		StarOrbit_WorldWay(quarter, handles.quarter);
		handles.axisOut = axisOut;
		handles.placeOut = placeOut;

		for (int i = 0; i < 3; i++)
		{
			handles.at[(int)SkyHandle::Axis][i] = handles.ball[i] + handles.axis[i] * axisOut;
		}

		handles.on[(int)SkyHandle::Axis] = true;

		StarSystem::Way up;

		if (body == system.standsOn && HomeUpAt(system, clock, system.longitude, &up))
		{
			double upWorld[3];

			StarOrbit_WorldWay(up, upWorld);

			for (int i = 0; i < 3; i++)
			{
				handles.at[(int)SkyHandle::Place][i] = handles.ball[i] + upWorld[i] * placeOut;
			}

			handles.on[(int)SkyHandle::Place] = true;

			// ITS TWO CIRCLES (added 2026-12-14), shown with it unless it stands on a pole. Each one's place here is a point of it a press can take
			// (the harness's skyhandles): the latitude's circle's a quarter turn round from the grip, the meridian's an eighth of a turn, each on
			// the side nearer the eye
			double const spotUp = Dot(upWorld, handles.axis);
			double const gripAngle = atan2(spotUp, sqrt(spotUp * spotUp < 1.0 ? 1.0 - spotUp * spotUp : 0.0));
			SkyHandle const circles[] = { SkyHandle::Parallel, SkyHandle::Meridian };

			for (SkyHandle const circle : circles)
			{
				double const middle = circle == SkyHandle::Parallel ? 0.0 : gripAngle;
				double const turn = circle == SkyHandle::Parallel ? StarSystem::kPi / 2.0 : StarSystem::kPi / 4.0;
				double onOne[3], onOther[3], toOne = 0.0, toOther = 0.0;

				if (!CirclePoint(handles, circle, middle + turn, onOne) || !CirclePoint(handles, circle, middle - turn, onOther))
				{
					continue;
				}

				for (int i = 0; i < 3; i++)
				{
					toOne += (onOne[i] - (double)look.eye[i]) * (onOne[i] - (double)look.eye[i]);
					toOther += (onOther[i] - (double)look.eye[i]) * (onOther[i] - (double)look.eye[i]);
				}

				bool const other = look.eyeKnown && toOther < toOne;

				for (int i = 0; i < 3; i++)
				{
					handles.at[(int)circle][i] = other ? onOther[i] : onOne[i];
				}

				handles.on[(int)circle] = true;
			}
		}
	}

	// THE LEAN (added 2026-12-14): below the ball, square to the orbit's plane on the side away from the axis's grip, as far out as the axis's grip
	// is (or kGripsApart grip half-widths when no ball is drawn); kept in the orbit's own frame, so the drag can lean it (LeanAt)
	if (handles.shown)
	{
		handles.leanAlong = StarSystem::DotOf(fromParent, along) * s;
		handles.leanQuarter = StarSystem::DotOf(fromParent, quarter) * s;
		handles.leanOut = handles.on[(int)SkyHandle::Axis] ? handles.axisOut : past;
		LeanAt(one, one.tilt, handles, handles.at[(int)SkyHandle::Lean]);
		handles.on[(int)SkyHandle::Lean] = true;
	}

	// A BINARY'S STAR (added 2026-12-14): the tilt's grip alone, the pair's inclination; its node line and arm still show where it leans about
	if (IsPairStar(system, body))
	{
		for (int k = 0; k < kSkyHandleKinds; k++)
		{
			handles.on[k] = handles.shown && k == (int)SkyHandle::Tilt;
		}

		// a pulsar of the pair: its beam grip too (BeamGrip), spaced as the ball's grips are
		if (handles.shown)
		{
			BeamGrip(system, clock, look, body, past, &handles);
		}
	}

	// EACH GRIP'S OWN SIZE (added 2026-12-14): a share of its own distance from the eye, so every grip is as big on the screen however near the eye
	// is to it; the spacing unit when the eye isn't known
	for (int k = (int)SkyHandle::Closest; k < kSkyHandleKinds; k++)
	{
		handles.half[k] = grip;

		if (look.eyeKnown && handles.on[k])
		{
			double const dx = handles.at[k][0] - look.eye[0], dy = handles.at[k][1] - look.eye[1], dz = handles.at[k][2] - look.eye[2];
			double const seen = sqrt(dx * dx + dy * dy + dz * dz) * kGripOfTheEye;

			handles.half[k] = (seen > 1.0 && seen < (double)kStarOrbitMostHalf) ? seen : grip;
		}
	}

	// A BALL GRIP LYING ON THE BODY IS NOT OFFERED (added 2026-12-14: seen from straight above, the axis's and the lean's grips lie on the planet
	// or moon, a press on it took one of them, and it couldn't be dragged along its orbit). Their drags move along the line of sight there, so
	// nothing is lost: tilt the view and they are back
	if (look.eyeKnown && handles.shown)
	{
		double const *const body = handles.at[(int)SkyHandle::Body];
		double sight[3], far2 = 0.0;

		for (int i = 0; i < 3; i++)
		{
			sight[i] = body[i] - (double)look.eye[i];
			far2 += sight[i] * sight[i];
		}

		for (SkyHandle const ball : { SkyHandle::Axis, SkyHandle::Lean })
		{
			double along = 0.0, out2 = 0.0;

			for (int i = 0; i < 3; i++)
			{
				double const out = handles.at[(int)ball][i] - body[i];
				along += far2 > 0.0 ? out * sight[i] / sqrt(far2) : 0.0;
				out2 += out * out;
			}

			double const clear = kBallGripClear * handles.grip;

			if (handles.on[(int)ball] && out2 - along * along < clear * clear)
			{
				handles.on[(int)ball] = false;
			}
		}
	}

	return handles;
}

void host::SkyHandle_Lines(SkyHandles const &handles, SkyHandle dragged, SkyHandle hovered, std::vector<TrackLine> *lines)
{
	if (!handles.shown)
	{
		return;
	}

	// THE PLACE'S GIZMO LIT (added 2026-12-14), as the move gizmo lights its handles: the one dragged, else the one under the pointer; its grip
	// moves both circles, so it lights both
	SkyHandle const hot = dragged != SkyHandle::None ? dragged : hovered;
	bool const parallelHot = hot == SkyHandle::Place || hot == SkyHandle::Parallel;
	bool const meridianHot = hot == SkyHandle::Place || hot == SkyHandle::Meridian;

	// the node line, from the parent out to the node's grip (past the orbit, where it rises through the flat); since 2026-12-14 on through the
	// parent to the descending node's grip too, where it is shown. Either node's grip turns the whole line, so the whole line is white while
	// either is dragged
	bool const nodeDragged = dragged == SkyHandle::Node || dragged == SkyHandle::Falling;
	TrackLine nodeLine;

	Whole(handles.parent, nodeLine.from);
	Whole(handles.at[(int)SkyHandle::Node], nodeLine.to);
	nodeLine.colour = nodeDragged ? kDraggedColour : kNodeColour;
	lines->push_back(nodeLine);

	if (handles.on[(int)SkyHandle::Falling])
	{
		TrackLine fallLine;

		Whole(handles.parent, fallLine.from);
		Whole(handles.at[(int)SkyHandle::Falling], fallLine.to);
		fallLine.colour = nodeLine.colour;
		lines->push_back(fallLine);
	}

	// the tilt's arm, from the node's grip out to its own
	TrackLine arm;

	Whole(handles.at[(int)SkyHandle::Node], arm.from);
	Whole(handles.at[(int)SkyHandle::Tilt], arm.to);
	arm.colour = dragged == SkyHandle::Tilt ? kDraggedColour : kNodeColour;
	lines->push_back(arm);

	// THE SPIN AXIS (added 2026-12-14): a line through the ball along its axis, from past its south pole to the axis's grip at its north end
	if (handles.on[(int)SkyHandle::Axis])
	{
		TrackLine axisLine;
		double south[3];

		for (int i = 0; i < 3; i++)
		{
			south[i] = handles.ball[i] - handles.axis[i] * (handles.axisOut / kAxisOut * kAxisSouth);
		}

		Whole(south, axisLine.from);
		Whole(handles.at[(int)SkyHandle::Axis], axisLine.to);
		axisLine.colour = dragged == SkyHandle::Axis ? kDraggedColour : kAxisColour;
		lines->push_back(axisLine);
	}

	// THE CIRCLE OF THE MAP'S LATITUDE and THE MERIDIAN (added 2026-12-14; the meridian all the way round since the two circles' gizmo, that day),
	// crossing at the place's grip (CirclePoint)
	SkyHandle const circles[] = { SkyHandle::Parallel, SkyHandle::Meridian };

	for (SkyHandle const circle : circles)
	{
		if (!handles.on[(int)circle])
		{
			continue;
		}

		bool const lit = circle == SkyHandle::Parallel ? parallelHot : meridianHot;

		for (int s = 0; s < kPlaceCircleSegments; s++)
		{
			double p0[3], p1[3];
			TrackLine part;

			if (!CirclePoint(handles, circle, 2.0 * StarSystem::kPi * s / kPlaceCircleSegments, p0) ||
				!CirclePoint(handles, circle, 2.0 * StarSystem::kPi * (s + 1) / kPlaceCircleSegments, p1))
			{
				break;
			}

			Whole(p0, part.from);
			Whole(p1, part.to);
			part.colour = lit ? kGizmoColourHot : kPlaceColour;
			lines->push_back(part);
		}
	}

	// THE LEAN'S ARM (added 2026-12-14): from the body down to its grip
	if (handles.on[(int)SkyHandle::Lean])
	{
		TrackLine leanArm;

		Whole(handles.at[(int)SkyHandle::Body], leanArm.from);
		Whole(handles.at[(int)SkyHandle::Lean], leanArm.to);
		leanArm.colour = dragged == SkyHandle::Lean ? kDraggedColour : kNodeColour;
		lines->push_back(leanArm);
	}

	SkyHandle const grips[] = { SkyHandle::Closest, SkyHandle::Farthest, SkyHandle::Node, SkyHandle::Falling, SkyHandle::Tilt, SkyHandle::Axis,
		                        SkyHandle::Place, SkyHandle::Lean };

	for (SkyHandle const grip : grips)
	{
		if (!handles.on[(int)grip])
		{
			continue;
		}

		uint32_t const colour = (grip == SkyHandle::Place && hot == SkyHandle::Place) ? kGizmoColourHot : (grip == dragged ? kDraggedColour :
			((grip == SkyHandle::Closest || grip == SkyHandle::Farthest) ? kApsisColour :
			(grip == SkyHandle::Axis ? kAxisColour : (grip == SkyHandle::Place ? kPlaceColour : kNodeColour))));

		AddDiamond(lines, handles.at[(int)grip], handles.half[(int)grip], colour);
	}
}

namespace
{
	// A grip's middle on the screen and its half-width there; false when it isn't ahead of the camera or lands far off the view
	bool OnTheScreen(host::PickCamera const &camera, host::SkyHandles const &handles, host::SkyHandle grip, double *x, double *y, double *half)
	{
		int32_t at[3];
		double ahead = 0.0;

		if ((int)grip <= (int)host::SkyHandle::None || (int)grip >= host::kSkyHandleKinds || !handles.on[(int)grip])
		{
			return false;   // not shown (added 2026-12-14: the ball's grips show only with their ball)
		}

		Whole(handles.at[(int)grip], at);

		if (!host::PickRay_Project(camera, at, x, y, &ahead) || !(ahead > 0.0))
		{
			return false;
		}

		// a number that isn't one fails both tests
		if (!(*x > -kFarOffTheView && *x < kFarOffTheView) || !(*y > -kFarOffTheView && *y < kFarOffTheView))
		{
			return false;
		}

		double const onScreen = handles.half[(int)grip] * (double)camera.xScale / ahead * 0.5 * (double)camera.viewWidth;

		*half = (onScreen >= 0.0) ? (onScreen < (double)camera.viewWidth ? onScreen : (double)camera.viewWidth) : 0.0;
		return true;
	}

	// HOW NEAR A CIRCLE'S DRAWN LINE (added 2026-12-14): the pixels from (x, y) to the nearest point of the place's circle on the screen, its
	// pieces ahead of the camera only; -1 when none of it is on the view. *at, if given: that point in the level, the piece's ends shared as on
	// the screen
	double CircleNear(host::PickCamera const &camera, host::SkyHandles const &handles, host::SkyHandle circle, double x, double y, double at[3])
	{
		if ((circle != host::SkyHandle::Parallel && circle != host::SkyHandle::Meridian) || !handles.shown || !handles.on[(int)circle])
		{
			return -1.0;
		}

		double best = -1.0, before[3] = {}, beforeX = 0.0, beforeY = 0.0;
		bool beforeShown = false;

		for (int s = 0; s <= kCircleHitSegments; s++)
		{
			double p[3], px = 0.0, py = 0.0, ahead = 0.0;
			int32_t whole[3];
			bool shown = CirclePoint(handles, circle, 2.0 * StarSystem::kPi * s / kCircleHitSegments, p);

			if (shown)
			{
				Whole(p, whole);
				// a number that isn't one fails the tests
				shown = host::PickRay_Project(camera, whole, &px, &py, &ahead) && ahead > 0.0 && px > -kFarOffTheView && px < kFarOffTheView &&
				        py > -kFarOffTheView && py < kFarOffTheView;
			}

			if (shown && beforeShown)
			{
				double const dx = px - beforeX, dy = py - beforeY, length = dx * dx + dy * dy;
				double share = length > 0.0 ? ((x - beforeX) * dx + (y - beforeY) * dy) / length : 0.0;

				share = share < 0.0 ? 0.0 : (share > 1.0 ? 1.0 : share);

				double const offX = beforeX + dx * share - x, offY = beforeY + dy * share - y;
				double const off = sqrt(offX * offX + offY * offY);

				if (best < 0.0 || off < best)
				{
					best = off;

					for (int i = 0; at && i < 3; i++)
					{
						at[i] = before[i] + (p[i] - before[i]) * share;
					}
				}
			}

			for (int i = 0; i < 3; i++)
			{
				before[i] = p[i];
			}

			beforeX = px;
			beforeY = py;
			beforeShown = shown;
		}

		return best;
	}

	// Whether a label with its top left at (x, y), width x height, covers a grip drawn at (gripX, gripY), half-width `half`, or kLabelClear round it
	bool LabelCovers(double x, double y, double width, double height, double gripX, double gripY, double half)
	{
		double const reach = half + kLabelClear;

		return gripX + reach > x && gripX - reach < x + width && gripY + reach > y && gripY - reach < y + height;
	}

	// The first of the orbit's grips a label at (x, y), width x height, covers: true, with that grip's middle across (*gripX) and half-width
	bool FirstCovered(host::PickCamera const &camera, host::SkyHandles const &handles, double x, double y, double width, double height, double *gripX,
	                  double *half)
	{
		host::SkyHandle const grips[] = { host::SkyHandle::Closest, host::SkyHandle::Farthest, host::SkyHandle::Node, host::SkyHandle::Falling,
		                                  host::SkyHandle::Tilt,    host::SkyHandle::Axis,     host::SkyHandle::Place, host::SkyHandle::Lean };

		for (host::SkyHandle const grip : grips)
		{
			double gripY = 0.0;

			if (OnTheScreen(camera, handles, grip, gripX, &gripY, half) && LabelCovers(x, y, width, height, *gripX, gripY, *half))
			{
				return true;
			}
		}

		return false;
	}

	// How much of the pointer's pace the periapsis or apoapsis drag takes: the orbit's long axis as drawn at the press (periapsis grip to
	// apoapsis grip, in pixels) over kFineAxisPixels, never under kFineLeastShare; all of it (1) when it is drawn that long or longer, or
	// either grip isn't on the view
	double FineShare(host::PickCamera const &camera, host::SkyHandles const &atPress)
	{
		double closestX = 0.0, closestY = 0.0, farthestX = 0.0, farthestY = 0.0, half = 0.0;

		if (!OnTheScreen(camera, atPress, host::SkyHandle::Closest, &closestX, &closestY, &half) ||
		    !OnTheScreen(camera, atPress, host::SkyHandle::Farthest, &farthestX, &farthestY, &half))
		{
			return 1.0;
		}

		double const drawn = sqrt((closestX - farthestX) * (closestX - farthestX) + (closestY - farthestY) * (closestY - farthestY));

		double const share = drawn < kFineAxisPixels ? drawn / kFineAxisPixels : 1.0;

		return share > kFineLeastShare ? share : kFineLeastShare;
	}

	// How far from (x, y) the tilt's grip would be drawn if the orbit leaned `tilt` (hundredths of a degree): out of the node's grip by the
	// arm's length, its way leaned with the circle (TiltArmWay, as SkyHandle_Of places it). -1 when it isn't ahead of the camera or
	// lands far off the view
	// WHICH TILT GRIP A SEARCH MOVES (added 2026-12-14): the one on its arm out of the node's grip, or the lean below the ball (handles: those of the press)
	struct TiltPath
	{
		bool lean = false;
		double const *node = nullptr;
		double arm = 0.0;
		host::SkyHandles const *handles = nullptr;
	};

	double TiltGripOff(host::PickCamera const &camera, StarSystem::Body one, TiltPath const &path, int tilt, double x, double y)
	{
		double way[3], at[3];
		int32_t whole[3];
		double px = 0.0, py = 0.0, ahead = 0.0;

		if (path.lean)
		{
			LeanAt(one, tilt, *path.handles, at);
		}
		else
		{
			one.tilt = tilt;
			host::StarOrbit_WorldWay(TiltArmWay(one), way);

			for (int i = 0; i < 3; i++)
			{
				at[i] = path.node[i] + way[i] * path.arm;
			}
		}

		Whole(at, whole);

		// a number that isn't one fails the tests of the place
		if (!host::PickRay_Project(camera, whole, &px, &py, &ahead) || !(ahead > 0.0) || !(px > -kFarOffTheView && px < kFarOffTheView) ||
		    !(py > -kFarOffTheView && py < kFarOffTheView))
		{
			return -1.0;
		}

		return sqrt((px - x) * (px - x) + (py - y) * (py - y));
	}

	// From `pressed`, the tilt reached by steps of `step`, up or down (kLeastTilt to kMostTilt), while each lands nearer (x, y) than the one before: the
	// grip goes round its arm from where the press took it and stops where it is drawn nearest the pointer, so a drag keeps to its own side.
	// Seen from straight down the grip's path is a narrow loop, a lean on one side and its mirror past 90 degrees a few pixels apart, and a
	// pointer inside the loop is nearer the far side as often as not: the nearest of all tilts took 130 degrees for a 40 pixel drag from 0
	// (2026-12-12). kNoTilt when the press's own grip isn't on the view
	int DownhillTilt(host::PickCamera const &camera, StarSystem::Body const &one, TiltPath const &path, int pressed, int step, double x, double y)
	{
		double const there = TiltGripOff(camera, one, path, pressed, x, y);

		if (there < 0.0)
		{
			return kNoTilt;
		}

		int taken = pressed;
		double best = there;

		for (int way = -1; way <= 1; way += 2)
		{
			int at = pressed;
			double off = there;

			for (;;)
			{
				int const next = at + way * step;
				double const nextOff = (next >= StarSystem::kLeastTilt && next <= StarSystem::kMostTilt) ? TiltGripOff(camera, one, path, next, x, y) : -1.0;

				if (nextOff < 0.0 || !(nextOff < off))
				{
					break;
				}

				at = next;
				off = nextOff;
			}

			if (off < best)
			{
				taken = at;
				best = off;
			}
		}

		return taken;
	}

	// Of the tilts from..to, each `step`, the one whose grip lands nearest (x, y), and how near (*off); kNoTilt when none is on the view
	int NearestTilt(host::PickCamera const &camera, StarSystem::Body const &one, TiltPath const &path, int from, int to, int step, double x, double y,
	                double *off)
	{
		int taken = kNoTilt;

		*off = 0.0;

		for (int tilt = from; tilt <= to; tilt += step)
		{
			double const now = TiltGripOff(camera, one, path, tilt, x, y);

			if (now >= 0.0 && (taken == kNoTilt || now < *off))
			{
				taken = tilt;
				*off = now;
			}
		}

		return taken;
	}
}

host::SkyHandle host::SkyHandle_Hit(PickCamera const &camera, SkyHandles const &handles, double x, double y)
{
	SkyHandle taken = SkyHandle::None;
	double best = 0.0;

	if (!handles.shown)
	{
		return taken;
	}

	// the apoapsis first: of grips as near the press, the first is taken, and an orbit drawn as small as a point has both its ends on one pixel;
	// only its apoapsis pulled out makes it bigger again (the periapsis stops at the apoapsis). Changed 2026-12-12: one drag left a moon's
	// orbit on one pixel, its periapsis taken first
	SkyHandle const grips[] = { SkyHandle::Farthest, SkyHandle::Closest, SkyHandle::Node, SkyHandle::Falling, SkyHandle::Tilt, SkyHandle::Axis,
		                        SkyHandle::Place, SkyHandle::Lean };

	for (SkyHandle const grip : grips)
	{
		double px = 0.0, py = 0.0, half = 0.0;

		if (!OnTheScreen(camera, handles, grip, &px, &py, &half))
		{
			continue;
		}

		double const off = sqrt((px - x) * (px - x) + (py - y) * (py - y));
		double const reach = half > (double)kSkyHandlePixels ? half : (double)kSkyHandlePixels;

		if (off <= reach && (taken == SkyHandle::None || off < best))
		{
			taken = grip;
			best = off;
		}
	}

	if (taken != SkyHandle::None)
	{
		return taken;
	}

	// THE PLACE'S TWO CIRCLES (added 2026-12-14): no grip within reach, a press within the move gizmo's reach of a circle's drawn line takes that
	// circle (kGizmoHitPixels, as gizmo.h takes its rings), the nearer of the two
	SkyHandle const circles[] = { SkyHandle::Parallel, SkyHandle::Meridian };

	for (SkyHandle const circle : circles)
	{
		double const off = CircleNear(camera, handles, circle, x, y, nullptr);

		if (off >= 0.0 && off <= kGizmoHitPixels && (taken == SkyHandle::None || off < best))
		{
			taken = circle;
			best = off;
		}
	}

	return taken;
}

void host::SkyHandle_PressedOn(PickCamera const &camera, SkyHandles *handles, SkyHandle circle, double x, double y)
{
	double at[3];

	if (handles && CircleNear(camera, *handles, circle, x, y, at) >= 0.0)
	{
		for (int i = 0; i < 3; i++)
		{
			handles->at[(int)circle][i] = at[i];
		}
	}
}

double host::SkyHandle_PixelsFrom(PickCamera const &camera, SkyHandles const &handles, SkyHandle handle, double x, double y)
{
	double px = 0.0, py = 0.0, half = 0.0;
	int const kind = (int)handle;

	if (handle == SkyHandle::Parallel || handle == SkyHandle::Meridian)
	{
		return CircleNear(camera, handles, handle, x, y, nullptr);   // a circle's line, not one point of it (added 2026-12-14)
	}

	if (!handles.shown || kind <= (int)SkyHandle::None || kind >= kSkyHandleKinds || !OnTheScreen(camera, handles, handle, &px, &py, &half))
	{
		return -1.0;
	}

	return sqrt((px - x) * (px - x) + (py - y) * (py - y));
}

std::string host::SkyHandle_Places(PickCamera const &camera, SkyHandles const &handles)
{
	std::string out;

	if (!handles.shown)
	{
		return out;
	}

	SkyHandle const grips[] = { SkyHandle::Body, SkyHandle::Closest, SkyHandle::Farthest, SkyHandle::Node, SkyHandle::Tilt, SkyHandle::Axis,
		                        SkyHandle::Place, SkyHandle::Parallel, SkyHandle::Meridian, SkyHandle::Lean, SkyHandle::Falling };

	for (SkyHandle const grip : grips)
	{
		double px = 0.0, py = 0.0, half = 0.0;

		if (OnTheScreen(camera, handles, grip, &px, &py, &half))
		{
			out += (out.empty() ? "" : "|") + std::string("orbit ") + SkyHandle_Name(grip) + " " + std::to_string((long long)floor(px)) + " " +
				std::to_string((long long)floor(py));
		}
	}

	return out;
}

std::string host::SkyHandle_LeastApart(PickCamera const &camera, SkyHandles const &handles)
{
	SkyHandle const grips[] = { SkyHandle::Closest, SkyHandle::Farthest, SkyHandle::Node, SkyHandle::Falling, SkyHandle::Tilt, SkyHandle::Axis,
		                        SkyHandle::Place, SkyHandle::Lean };
	int const count = (int)(sizeof(grips) / sizeof(grips[0]));
	double x[count] = {}, y[count] = {};
	bool on[count] = {};
	double least = -1.0;

	if (!handles.shown)
	{
		return std::string();
	}

	for (int i = 0; i < count; i++)
	{
		double half = 0.0;

		on[i] = OnTheScreen(camera, handles, grips[i], &x[i], &y[i], &half);
	}

	for (int i = 0; i < count; i++)
	{
		for (int j = i + 1; j < count; j++)
		{
			double const apart = sqrt((x[i] - x[j]) * (x[i] - x[j]) + (y[i] - y[j]) * (y[i] - y[j]));

			least = (on[i] && on[j] && (least < 0.0 || apart < least)) ? apart : least;
		}
	}

	return least < 0.0 ? std::string() : "least " + std::to_string((long long)floor(least));
}

int host::SkyHandle_UnderLabel(PickCamera const &camera, SkyHandles const &handles, double x, double y, double width, double height)
{
	SkyHandle const grips[] = { SkyHandle::Closest, SkyHandle::Farthest, SkyHandle::Node, SkyHandle::Falling, SkyHandle::Tilt, SkyHandle::Axis,
		                        SkyHandle::Place, SkyHandle::Lean };
	int under = 0;

	if (!handles.shown)
	{
		return 0;
	}

	for (SkyHandle const grip : grips)
	{
		double gripX = 0.0, gripY = 0.0, half = 0.0;

		under += (OnTheScreen(camera, handles, grip, &gripX, &gripY, &half) && LabelCovers(x, y, width, height, gripX, gripY, half)) ? 1 : 0;
	}

	return under;
}

void host::SkyHandle_LabelOffTheGrips(PickCamera const &camera, SkyHandles const &handles, double width, double height, double viewWidth, double leftEnd,
                                      double y, double *x)
{
	int const kGrips = 8;   // each pass moves the label past one grip, so eight passes move it past them all (the ball's two and the descending
	                        // node's since 2026-12-14)
	double gripX = 0.0, half = 0.0;

	if (!x)
	{
		return;
	}

	*x = floor(*x);   // whole pixels throughout: a label is drawn at a whole pixel, and each place is checked as drawn

	if (!handles.shown || !FirstCovered(camera, handles, *x, y, width, height, &gripX, &half))
	{
		return;
	}

	// 2. to the right, past each grip it covers
	double right = *x;

	for (int pass = 0; pass < kGrips && FirstCovered(camera, handles, right, y, width, height, &gripX, &half); pass++)
	{
		right = ceil(gripX + half + kLabelClear);   // a whole pixel, away from the grip: the label is drawn at a whole pixel
	}

	if (!FirstCovered(camera, handles, right, y, width, height, &gripX, &half) && right + width <= viewWidth)
	{
		*x = right;
		return;
	}

	// 3. on the left of what it labels, past each grip it covers
	double left = floor(leftEnd - width);

	for (int pass = 0; pass < kGrips && FirstCovered(camera, handles, left, y, width, height, &gripX, &half); pass++)
	{
		left = floor(gripX - half - kLabelClear - width);
	}

	if (!FirstCovered(camera, handles, left, y, width, height, &gripX, &half) && left >= 0.0)
	{
		*x = left;
	}
}

bool host::SkyHandle_NodeLabelAt(PickCamera const &camera, SkyHandles const &handles, SkyHandle node, double width, double height, double viewWidth,
                                 double *x, double *y)
{
	double px = 0.0, py = 0.0, half = 0.0;

	if (!x || !y || !handles.shown || (node != SkyHandle::Node && node != SkyHandle::Falling) || !OnTheScreen(camera, handles, node, &px, &py, &half))
	{
		return false;
	}

	// a label's gap from the diamond: kLabelClear and one pixel more, so the grip's own reach (LabelCovers) never takes it
	double const gap = half + kLabelClear + 1.0;

	*x = ceil(px + gap);
	*y = floor(py - height / 2.0);
	SkyHandle_LabelOffTheGrips(camera, handles, width, height, viewWidth, floor(px - gap), *y, x);
	return true;
}

namespace
{
	// THE PLANET STAYS PUT WHILE ITS NODE TURNS (added 2026-12-14; picked that day, "Planet stays put (Recommended)", to "should the planet stay where
	// it is while you turn the node?", whose answer read "The node turns and the planet keeps its place at the current clock; we adjust its start
	// angle to match"). A body's start angle and its closest point's angle are both counted from its rising node, so a node turned alone swings
	// the whole orbit round the system's axis, the body with it (a quarter turn of the node moved a planet a quarter of the way round). Here the
	// orbit turns and the body is then put, at this clock, on the point of the turned orbit nearest where it stood: its start angle is all that
	// changes (StarEdit_SetPlace, the game's own sums worked backwards). On a flat orbit that is the very place it stood. On a leaning one the
	// turned orbit may not pass through that place (it stood above or below the flat, and the orbit's lean turned with its node), so it goes to
	// the nearest point the orbit does pass through. `was`: the system before the drag; `turned`: it with the node turned (StarEdit_SetOrbit)
	host::StarEditDone PlanetStaysPut(StarSystem::System const &was, host::StarEditDone const &turned, int body, int64_t clock)
	{
		if (!turned.done || body < 0 || body >= was.count || body >= StarSystem::kMostBodies)
		{
			return turned;
		}

		StarSystem::Body const &before = was.bodies[body];

		if (!before.used || before.closest <= 0 || before.turn <= 0 || was.pace <= 0)
		{
			return turned;
		}

		// where it stands now, from its parent (its parent doesn't move: only this body's orbit changed)
		StarSystem::Way places[StarSystem::kMostBodies];

		StarSystem::PlacesAt(was, clock, places);

		StarSystem::Way const from = (before.parent >= 0) ? places[before.parent] : StarSystem::Way { 0.0, 0.0, 0.0 };
		StarSystem::Way const stood = StarSystem::Minus(places[body], from);
		StarSystem::Orbit const orbit = StarSystem::OrbitOf(turned.system.bodies[body]);
		auto const apart = [&orbit, &stood](double around) {
			StarSystem::Way const off = StarSystem::Minus(StarSystem::OnOrbit(orbit, around), stood);

			return StarSystem::DotOf(off, off);
		};

		// the nearest point of the turned orbit: every tenth of a degree round it (by E, OnOrbit's angle), then a hundred halvings of a third
		// each side of the nearest of those (so 2 x 10^-18 of a turn wide at the end, far under the record's hundredth of a degree)
		int const kSteps = 3600;
		double const step = 2.0 * StarSystem::kPi / (double)kSteps;
		double nearest = 0.0, least = apart(0.0);

		for (int k = 1; k < kSteps; k++)
		{
			double const d = apart(step * (double)k);

			if (d < least)
			{
				least = d;
				nearest = step * (double)k;
			}
		}

		double low = nearest - step, high = nearest + step;

		for (int k = 0; k < 100; k++)
		{
			double const one = low + (high - low) / 3.0, two = high - (high - low) / 3.0;

			if (apart(one) < apart(two))
			{
				high = two;
			}
			else
			{
				low = one;
			}
		}

		// E there as the angle past its closest point, seen from its parent (AroundPast turned round), and the start angle that puts it there now
		double const around = 0.5 * (low + high);
		double const past = 2.0 * atan2(sqrt(orbit.farthestKm) * sin(around / 2.0), sqrt(orbit.closestKm) * cos(around / 2.0));
		host::StarEditDone placed = host::StarEdit_SetPlace(turned.system, body, clock, past);

		if (!placed.done)
		{
			return turned;
		}

		placed.words = turned.words;
		return placed;
	}
}

host::StarEditDone host::SkyHandle_Drag(StarSystem::System const &system, int64_t clock, int body, SkyHandle handle, SkyHandles const &atPress,
                                         PickCamera const &camera, int32_t x, int32_t y, SkyHandle *holding)
{
	StarEditDone none;

	bool const pair = IsPairStar(system, body);

	if ((!HasHandles(system, body) && !pair && !atPress.pulsar) || !atPress.shown)
	{
		none.words = "Sky Map: only a planet or a moon on an orbit, a binary's star, or a pulsar has handles";
		return none;
	}

	if ((pair || atPress.pulsar) && handle != SkyHandle::Tilt && !(atPress.pulsar && handle == SkyHandle::Axis))
	{
		return none;   // a binary's star has the inclination's grip alone, and a pulsar its beam grip too
	}

	StarSystem::Body const &one = system.bodies[body];
	GizmoFrame frame;

	for (int i = 0; i < 3; i++)
	{
		frame.centre[i] = atPress.parent[i];
	}

	if (handle == SkyHandle::Body)
	{
		// where the pointer's line meets the orbit's plane, from its parent: that way, in the orbit's own two ways, is the angle past its closest point
		double hit[3];

		for (int i = 0; i < 3; i++)
		{
			frame.axis[2][i] = atPress.square[i];
		}

		if (!Gizmo_OnRingPlane(camera, frame, 2, x, y, hit))
		{
			return none;
		}

		StarSystem::Orbit const orbit = StarSystem::OrbitOf(one);
		StarSystem::Way const way = StarOrbit_FromWorldWay(hit);
		double const past = atan2(StarSystem::DotOf(way, orbit.aheadWay), StarSystem::DotOf(way, orbit.closestWay));

		return StarEdit_SetPlace(system, body, clock, past);
	}

	if (handle == SkyHandle::Axis || handle == SkyHandle::Place || handle == SkyHandle::Parallel || handle == SkyHandle::Meridian)
	{
		// THE BALL'S GRIPS (added 2026-12-14): each goes round its own path and stops where it is drawn nearest the pointer (FollowThePointer),
		// from the number at the press, with the camera and the ball of the press. The axis: its north end round the half plane square to the
		// orbit's along way, -180 to 180 degrees (the lean is kept as set, minus too: the choice made 2026-12-14, "I can do +/- 180 inclination").
		// The place: the map's spot anywhere on the ball (its own branch, below)
		if (!atPress.on[(int)handle])
		{
			return none;
		}

		double const atX = (double)x + 0.5, atY = (double)y + 0.5;   // the pixel's middle, as a press takes it
		int taken = 0;

		if (handle == SkyHandle::Axis)
		{
			GripPlaceOf const placeOf = [&](int value, double at[3]) -> bool
			{
				double way[3];

				if (atPress.pulsar)
				{
					if (!BeamSpinLine(atPress.beamFrom, value, way))
					{
						return false;   // its beams' line, from the way to it of the press
					}
				}
				else
				{
					StarOrbit_WorldWay(SpinAxisOf(one, value), way);
				}

				for (int i = 0; i < 3; i++)
				{
					at[i] = atPress.ball[i] + way[i] * atPress.axisOut;
				}

				return true;
			};
			PathRange const range = { StarSystem::kLeastTilt, StarSystem::kMostTilt };

			if (!FollowThePointer(camera, placeOf, one.axisTilt, kAxisFirstStep, range, atX, atY, &taken))
			{
				return none;
			}

			return StarEdit_SetAxisTilt(system, body, taken);
		}

		// THE PLACE (changed 2026-12-14 from the hour's grip, which went round the latitude's circle only): the pointer's line through the sphere
		// the grip goes round (the ball's middle at the press, the grip's distance): where it first meets it, or, past its edge, the sphere's point
		// nearest the line. That way out of the ball, in the home's own frame at this clock, is the map's new place: its latitude how far toward
		// the axis's north, its longitude how far round from the home's start way, less the day's turned part (star_system.h GroundAt's sums,
		// worked backwards). So a drag over the ball's face moves the spot under the pointer, north and south, east and west

		PickRay ray;

		if (system.standsOn != body || PickRay_FromClick(camera, x, y, &ray) != PickRayMade::Made)
		{
			return none;
		}

		double from[3], way[3], wayLength = 0.0, out[3];

		for (int i = 0; i < 3; i++)
		{
			from[i] = (double)ray.from[i] - atPress.ball[i];
			way[i] = (double)ray.direction[i];
			wayLength += way[i] * way[i];
		}

		wayLength = sqrt(wayLength);

		double const radius = atPress.placeOut;

		if (!(wayLength > 0.0) || !(radius > 0.0))
		{
			return none;
		}

		for (int i = 0; i < 3; i++)
		{
			way[i] /= wayLength;
		}

		// the line's nearest point to the middle: from + way * along; it meets the sphere where that is within the radius
		double const along = -Dot(from, way);
		double nearest[3], apart = 0.0;

		for (int i = 0; i < 3; i++)
		{
			nearest[i] = from[i] + way[i] * along;
			apart += nearest[i] * nearest[i];
		}

		// The grip at the press on the ball's far side (away from the eye): the drag keeps to that side, where the line leaves the sphere, so it
		// doesn't jump to the near side the line meets first. A circle's drag by the point of it pressed (since 2026-12-14, SkyHandle_PressedOn)
		double gripOut[3], facing = 0.0;

		for (int i = 0; i < 3; i++)
		{
			gripOut[i] = atPress.at[(int)handle][i] - atPress.ball[i];
			facing += gripOut[i] * from[i];
		}

		double const side = facing < 0.0 ? 1.0 : -1.0;   // +1: the far meeting point; -1: the near one

		if (apart < radius * radius)
		{
			double const in = sqrt(radius * radius - apart);   // from the nearest point to where the line meets the sphere, either way

			for (int i = 0; i < 3; i++)
			{
				out[i] = (nearest[i] + way[i] * in * side) / radius;
			}
		}
		else
		{
			double const length = sqrt(apart);

			if (!(length > 0.0))
			{
				return none;
			}

			for (int i = 0; i < 3; i++)
			{
				out[i] = nearest[i] / length;
			}
		}

		// the level's way to the system's frame: StarOrbit_WorldWay's (x, y, z) -> (x, -z, y), backwards
		StarSystem::Way const toSpot = { out[0], out[2], -out[1] };
		StarSystem::Body const &home = system.bodies[body];
		StarSystem::Way homeAlong, homeQuarter, homeSquare;

		StarSystem::CircleWays(home, &homeAlong, &homeQuarter, &homeSquare);

		double const lean = (double)home.axisTilt / 100.0 * StarSystem::kDegree;
		StarSystem::Way const second = StarSystem::Plus(StarSystem::Times(homeQuarter, cos(lean)), StarSystem::Times(homeSquare, sin(lean)));
		StarSystem::Way const axisWay = StarSystem::Minus(StarSystem::Times(homeSquare, cos(lean)), StarSystem::Times(homeQuarter, sin(lean)));
		double const up = StarSystem::DotOf(toSpot, axisWay);
		double const latitude = asin(up > 1.0 ? 1.0 : (up < -1.0 ? -1.0 : up)) / StarSystem::kDegree;
		double const round = atan2(StarSystem::DotOf(toSpot, second), StarSystem::DotOf(toSpot, homeAlong)) / StarSystem::kDegree;
		double longitude = fmod(round - StarSystem::TurnedDegrees(system, clock, body, nullptr), 360.0);

		longitude = longitude < 0.0 ? longitude + 360.0 : longitude;

		long long const latitudeWhole = llround(latitude * 100.0);
		long long const longitudeWhole = llround(longitude * 100.0) % 36000;

		if (!(latitude == latitude) || !(longitude == longitude))
		{
			return none;
		}

		if (handle == SkyHandle::Parallel || handle == SkyHandle::Meridian)
		{
			// ONE CIRCLE, ONE NUMBER, FROM WHERE IT WAS PRESSED (added 2026-12-14): the number at the press moves by as much as the pointer has
			// gone round that circle since the press, as the move gizmo's rings turn (gizmo.h), so a press anywhere on the line doesn't make the
			// spot jump to it. The latitude's circle moves the longitude alone, the meridian the latitude alone
			double pressed[3], pressedLength = 0.0;

			for (int i = 0; i < 3; i++)
			{
				pressed[i] = atPress.at[(int)handle][i] - atPress.ball[i];
				pressedLength += pressed[i] * pressed[i];
			}

			pressedLength = sqrt(pressedLength);

			if (!(pressedLength > 0.0))
			{
				return none;
			}

			// the pressed point's way out of the ball, in the system's frame (as toSpot)
			StarSystem::Way const fromPress = { pressed[0] / pressedLength, pressed[2] / pressedLength, -pressed[1] / pressedLength };
			// an angle in degrees brought to -180 to 180
			auto const halfRound = [](double degrees) { return degrees - 360.0 * floor((degrees + 180.0) / 360.0); };

			if (handle == SkyHandle::Parallel)
			{
				double const roundAtPress = atan2(StarSystem::DotOf(fromPress, second), StarSystem::DotOf(fromPress, homeAlong)) / StarSystem::kDegree;
				double const turned = halfRound(round - roundAtPress);
				double moved = fmod((double)system.longitude / 100.0 + turned, 360.0);

				moved = moved < 0.0 ? moved + 360.0 : moved;

				if (!(moved == moved))
				{
					return none;
				}

				return StarEdit_SetHomePlace(system, system.latitude, (int)(llround(moved * 100.0) % 36000));
			}

			// the meridian's own circle: the plane of the spin axis and the map's spot at the press (star_system.h GroundAt's "out" way there)
			double const spotRound = ((double)system.longitude / 100.0 + StarSystem::TurnedDegrees(system, clock, body, nullptr)) * StarSystem::kDegree;
			StarSystem::Way const outward = StarSystem::Plus(StarSystem::Times(homeAlong, cos(spotRound)), StarSystem::Times(second, sin(spotRound)));
			double const now = atan2(StarSystem::DotOf(toSpot, axisWay), StarSystem::DotOf(toSpot, outward)) / StarSystem::kDegree;
			double const atPressAngle = atan2(StarSystem::DotOf(fromPress, axisWay), StarSystem::DotOf(fromPress, outward)) / StarSystem::kDegree;
			double const movedLatitude = (double)system.latitude + halfRound(now - atPressAngle) * 100.0;

			if (!(movedLatitude == movedLatitude))
			{
				return none;
			}

			long long const latitudeMoved = llround(movedLatitude);

			return StarEdit_SetHomePlace(system, (int)(latitudeMoved > StarSystem::kMostLatitude ? StarSystem::kMostLatitude :
			                                           (latitudeMoved < -StarSystem::kMostLatitude ? -StarSystem::kMostLatitude : latitudeMoved)),
			                             system.longitude);
		}

		return StarEdit_SetHomePlace(system, (int)(latitudeWhole > StarSystem::kMostLatitude ? StarSystem::kMostLatitude :
		                                           (latitudeWhole < -StarSystem::kMostLatitude ? -StarSystem::kMostLatitude : latitudeWhole)),
		                             (int)longitudeWhole);
	}

	int closest = one.closest, farthest = one.farthest, node = one.node, tilt = one.tilt;
	// THE TRADE (2026-12-14): set when a periapsis or apoapsis grip went past the other end's distance; the closest point's angle is then turned half
	// a turn, so the new closest point lies on the side of the grip under the hand
	bool traded = false;

	if (holding)
	{
		*holding = handle;
	}

	if (handle == SkyHandle::Closest || handle == SkyHandle::Farthest)
	{
		// along the long axis, out from the parent: the closest point on the closest way, the farthest on the other side (its distance the minus of it).
		// A SMALL ORBIT DRAGS FINELY (changed 2026-12-12): the point goes from where it was at the press toward the pointer's place on the axis by
		// FineShare of the way, so on an orbit drawn short a pixel of pull is a small change, and the grip moves slower than the pointer. Drawn
		// long, the share is 1 and the point is at the pointer's place, as before. A moon's orbit drawn 32 pixels long had its periapsis go from
		// 384 thousand km to the least, 9, for a 20 pixel pull
		double along = 0.0;

		for (int i = 0; i < 3; i++)
		{
			frame.axis[0][i] = atPress.closestWay[i];
		}

		if (!Gizmo_AlongAxis(camera, frame, 0, x, y, &along) || !(atPress.scale > 0.0))
		{
			return none;
		}

		double const atPointer = (handle == SkyHandle::Closest ? along : -along) / atPress.scale / 1000.0;
		double const pressed = (double)(handle == SkyHandle::Closest ? one.closest : one.farthest);
		double const thousands = pressed + (atPointer - pressed) * FineShare(camera, atPress);
		// the closest point clears its parent (the reader's rule: 2,000 x the closest over both widths) and is never under 1; the farthest is never
		// past the record's most
		long long const parentWidths = (one.parent >= 0 && one.parent < body) ? (long long)system.bodies[one.parent].sizeKm + (long long)one.sizeKm : 0;
		long long const least = parentWidths / 2000 + 1;
		long long const wanted = (thousands > 0.0 && thousands < (double)StarSystem::kMostRadius) ? llround(thousands) : (thousands > 0.0 ? StarSystem::kMostRadius : 0);

		if (handle == SkyHandle::Closest && wanted > one.farthest)
		{
			// the near grip pulled out past the far end: it is the far end now, and the old far end, untouched, the near one
			closest = one.farthest;
			farthest = (int)(wanted > StarSystem::kMostRadius ? StarSystem::kMostRadius : wanted);
			traded = true;
		}
		else if (handle == SkyHandle::Farthest && wanted < one.closest)
		{
			// the far grip pulled in past the near end: it is the near end now, and the old near end, untouched, the far one
			closest = (int)(wanted < least ? least : wanted);
			farthest = one.closest;
			traded = true;
		}
		else if (handle == SkyHandle::Closest)
		{
			long long const held = wanted < least ? least : (wanted > farthest ? farthest : wanted);

			closest = (int)held;
		}
		else
		{
			long long const held = wanted < closest ? closest : (wanted > StarSystem::kMostRadius ? StarSystem::kMostRadius : wanted);

			farthest = (int)held;
		}

		if (traded && holding)
		{
			*holding = (handle == SkyHandle::Closest) ? SkyHandle::Farthest : SkyHandle::Closest;
		}
	}
	else if (handle == SkyHandle::Node || handle == SkyHandle::Falling)
	{
		// where the pointer's line meets the system's flat through the parent: its angle round the parent, from the flat's x, is the node's;
		// the descending node's grip (added 2026-12-14) is the node line's other end, so the node is half a turn on from its angle
		double hit[3];

		for (int i = 0; i < 3; i++)
		{
			frame.axis[2][i] = atPress.up[i];
		}

		if (!Gizmo_OnRingPlane(camera, frame, 2, x, y, hit))
		{
			return none;
		}

		StarSystem::Way const way = StarOrbit_FromWorldWay(hit);
		long long hundredths = (llround(atan2(way.y, way.x) / StarSystem::kDegree * 100.0) + (handle == SkyHandle::Falling ? 18000 : 0)) % 36000;

		node = (int)(hundredths < 0 ? hundredths + 36000 : hundredths);
	}
	else if (handle == SkyHandle::Tilt || handle == SkyHandle::Lean)
	{
		// THE TILT WHOSE GRIP IS DRAWN UNDER THE POINTER (changed 2026-12-12). The grip stands on its arm out of the node's grip (TiltArmWay) and
		// leans with the orbit about the node line, -180 to 180 degrees (through 0 since 2026-12-14: "The inclination is from 0 to 180, at 0 it only
		// turns counter clockwise so let's do it +/- 180 degrees", the user's ask as the team's order of that day quotes it), and it follows the
		// pointer as far as it can reach,
		// with the camera and the arm of the press. It was where the pointer's line met the plane square to the node line, and seen from
		// straight down that plane is edge-on: 40 pixels of drag made a lean of 69.5 degrees.
		// 1. from the press's tilt, half a degree at a time while the grip lands nearer the pointer (DownhillTilt: the drag keeps to its side)
		// 2. every hundredth of a degree, half a degree either side of where that stopped
		double const *const node = atPress.at[(int)SkyHandle::Node];
		double const *const grip = atPress.at[(int)SkyHandle::Tilt];
		double const arm = sqrt((grip[0] - node[0]) * (grip[0] - node[0]) + (grip[1] - node[1]) * (grip[1] - node[1]) +
		                        (grip[2] - node[2]) * (grip[2] - node[2]));
		double const atX = (double)x + 0.5, atY = (double)y + 0.5;   // the pixel's middle, as a press takes it
		double fineOff = 0.0;
		// THE LEAN (added 2026-12-14): the same two searches, its grip below the ball as LeanAt places it for each tilt
		TiltPath path;

		path.lean = handle == SkyHandle::Lean;
		path.node = node;
		path.arm = arm;
		path.handles = &atPress;

		if (path.lean && !atPress.on[(int)SkyHandle::Lean])
		{
			return none;
		}

		int const rough = (path.lean || arm > 0.0) ? DownhillTilt(camera, one, path, one.tilt, kTiltFirstStep, atX, atY) : kNoTilt;

		if (rough == kNoTilt)
		{
			return none;
		}

		int const from = rough - kTiltFirstStep < StarSystem::kLeastTilt ? StarSystem::kLeastTilt : rough - kTiltFirstStep;
		int const to = rough + kTiltFirstStep > StarSystem::kMostTilt ? StarSystem::kMostTilt : rough + kTiltFirstStep;
		int const fine = NearestTilt(camera, one, path, from, to, 1, atX, atY, &fineOff);

		tilt = (fine == kNoTilt) ? rough : fine;
	}
	else
	{
		return none;
	}

	if (traded)
	{
		// the closest point on the other side of the parent: its angle from the rising node turned 180 degrees (the record's 0 to 359.99)
		StarSystem::System turned = system;

		turned.bodies[body].closestAngle = (one.closestAngle + 18000) % 36000;
		return StarEdit_SetOrbit(turned, body, closest, farthest, node, tilt);
	}

	if (pair)
	{
		return StarEdit_SetPairTilt(system, body, tilt);   // the inclination alone: the pair's turn and places are kept
	}

	StarEditDone const made = StarEdit_SetOrbit(system, body, closest, farthest, node, tilt);

	// a node's grip, either one, turns the orbit and leaves the body where it stood (added 2026-12-14: PlanetStaysPut)
	return (handle == SkyHandle::Node || handle == SkyHandle::Falling) ? PlanetStaysPut(system, made, body, clock) : made;
}

int32_t host::SkyHandle_MeanAnomaly(StarSystem::System const &system, int64_t clock, int body)
{
	if (!HasHandles(system, body) || system.pace <= 0)
	{
		return -1;
	}

	// PlacesAt's own sums (star_system.h): the part of its turn gone by at clock 0 from its start angle, as a whole clock step, then the clock's part
	StarSystem::Body const &one = system.bodies[body];
	StarSystem::Orbit const orbit = StarSystem::OrbitOf(one);
	double const startAround = StarSystem::AroundPast(orbit, ((double)one.startAngle - (double)one.closestAngle) / 100.0 * StarSystem::kDegree);
	double startMean = fmod(startAround - orbit.e * sin(startAround), 2.0 * StarSystem::kPi);

	startMean = (startMean < 0.0) ? startMean + 2.0 * StarSystem::kPi : startMean;

	int64_t const whole = (int64_t)one.turn * (int64_t)system.pace;
	int64_t const startStep = (int64_t)llround(startMean / (2.0 * StarSystem::kPi) * (double)whole) % whole;
	double const turned = StarSystem::TurnedNearestAt(clock, startStep, whole);
	long long hundredths = llround(turned * 36000.0) % 36000;

	return (int32_t)(hundredths < 0 ? hundredths + 36000 : hundredths);
}

std::string host::SkyHandle_Words(StarSystem::System const &system, int64_t clock, int body, SkyHandle handle)
{
	if (IsPulsar(system, body) && handle == SkyHandle::Axis)
	{
		return "beam axis tilt " + StarHome_DegreesWords(system.bodies[body].axisTilt);   // a pulsar's beam grip (added 2026-12-14)
	}

	if (IsPairStar(system, body))
	{
		// a binary's star: its one grip, the pair's inclination (added 2026-12-14)
		return handle == SkyHandle::Tilt ? "the pair's inclination " + StarHome_DegreesWords(system.bodies[body].tilt) : "";
	}

	if (!HasHandles(system, body))
	{
		return "";
	}

	StarSystem::Body const &one = system.bodies[body];
	double const e = ((double)one.farthest - (double)one.closest) / ((double)one.farthest + (double)one.closest);
	char shape[48];

	_snprintf_s(shape, sizeof(shape), _TRUNCATE, " (eccentricity %.3f)", e);

	switch (handle)
	{
	case SkyHandle::Body:
	{
		int32_t const mean = SkyHandle_MeanAnomaly(system, clock, body);

		return mean < 0 ? "" : "mean anomaly " + StarHome_DegreesWords(mean);
	}
	// the numbers as the settings form takes them, digits only (changed 2026-12-12: "147,095" had a comma between the thousands, which a machine
	// whose decimal sign is the comma reads as 147.095, and the periapsis field refuses it typed back)
	case SkyHandle::Closest: return "periapsis " + std::to_string((long long)one.closest) + " thousand km" + shape;
	case SkyHandle::Farthest: return "apoapsis " + std::to_string((long long)one.farthest) + " thousand km" + shape;
	case SkyHandle::Node: return "node " + StarHome_DegreesWords(one.node);
	case SkyHandle::Falling: return "descending node " + StarHome_DegreesWords((one.node + 18000) % 36000) + ", node " + StarHome_DegreesWords(one.node);
	case SkyHandle::Tilt:
	case SkyHandle::Lean: return "inclination " + StarHome_DegreesWords(one.tilt);
	case SkyHandle::Axis: return "axis tilt " + StarHome_DegreesWords(one.axisTilt);
	case SkyHandle::Place:
	case SkyHandle::Parallel:
	case SkyHandle::Meridian:
	{
		int32_t const minutes = SkyHandle_LocalMinutes(system, clock);
		// which numbers the drag moves (added 2026-12-14, with the two circles)
		std::string const which = handle == SkyHandle::Parallel ? "longitude only: " :
		                          (handle == SkyHandle::Meridian ? "latitude only: " : "latitude and longitude: ");
		char time[16] = "none";

		if (minutes >= 0)
		{
			_snprintf_s(time, sizeof(time), _TRUNCATE, "%02d:%02d", (int)(minutes / 60), (int)(minutes % 60));
		}

		return which + "latitude " + StarHome_DegreesWords(system.latitude) + ", longitude " + StarHome_DegreesWords(system.longitude) +
		       ", local time " + std::string(time);
	}
	default: return "";
	}
}

int32_t host::SkyHandle_LocalMinutes(StarSystem::System const &system, int64_t clock)
{
	if (system.standsOn < 0 || system.standsOn >= system.count || system.standsOn >= StarSystem::kMostBodies)
	{
		return -1;
	}

	int const sun = StarSystem::SunOf(system);

	if (sun < 0 || sun >= system.count)
	{
		return -1;
	}

	// The sun's way from the map's spot, and the map's up, each less its part along the home's spin axis: the angle between the two, round the
	// axis, is how far the sun is past the map's meridian. West is the way the sky turns past noon (the ground turns east: GroundAt's east), so
	// past it westward is the afternoon
	StarSystem::Way places[StarSystem::kMostBodies];

	StarSystem::PlacesAt(system, clock, places);

	StarSystem::Ground const ground = StarSystem::GroundAt(system, clock, places);
	StarSystem::Way const axis = SpinAxisOf(system.bodies[system.standsOn], system.bodies[system.standsOn].axisTilt);
	StarSystem::Way const toSun = StarSystem::Minus(places[sun], ground.eye);
	StarSystem::Way const sunFlat = StarSystem::Minus(toSun, StarSystem::Times(axis, StarSystem::DotOf(toSun, axis)));
	StarSystem::Way const upFlat = StarSystem::Minus(ground.up, StarSystem::Times(axis, StarSystem::DotOf(ground.up, axis)));
	double const sunSize = StarSystem::Length(sunFlat), upSize = StarSystem::Length(upFlat);

	// the map at a pole has no meridian, and a sun straight along the axis no hour (a sum that isn't a number fails both)
	if (!(upSize > 1e-6) || !(sunSize > 1e-9 * StarSystem::Length(toSun)))
	{
		return -1;
	}

	double const west = -StarSystem::DotOf(sunFlat, ground.east) / sunSize;
	double const high = StarSystem::DotOf(sunFlat, upFlat) / (sunSize * upSize);
	double const past = atan2(west, high);   // radians past the meridian, westward: 0 at noon
	long long const minutes = llround(720.0 + past / (2.0 * StarSystem::kPi) * 1440.0) % 1440;

	return (int32_t)(minutes < 0 ? minutes + 1440 : minutes);
}
