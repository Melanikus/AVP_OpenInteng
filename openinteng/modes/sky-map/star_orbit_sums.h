// star_orbit_sums.h: THE SUMS OF SKY MAP'S ORBIT VIEW (star_proof_view.cpp draws what they give): which of the level's AVPXSYST records is the
// system, the clock that F8 moves on, the scales, and every line and solid of the drawing, in the level's whole numbers. Nothing here touches the
// editor, the level or the screen, so every sum can be tested on its own (tests/host_star_orbit_test.cpp). Written 2026-12-08 for AVP_OpenInteng.
// AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// THE RECORD IS HOSTILE (it comes in the level file). It is read by the game's own reader, avpx's avpx/game/weather-water/star_system.h at the editor's pin, which
// checks every number in it and leaves the whole record out at the first rule it breaks; the sums below are only ever given a system it read. On top
// of that, every number that leaves here for the screen is held inside the world's whole numbers, so no sum can overflow into the drawing.

#pragma once

#include <stdint.h>

#include <vector>

#include "avpx_data.h"
#include "star_system.h"
#include "track_view.h"

namespace host
{
	double const kStarOrbitFit = 30000.0;           // the farthest a body gets from the middle, in the world's millimetres
	int32_t const kStarOrbitMostWorld = 2000000000;  // every place drawn is held to this far from the world's middle, each way
	int32_t const kStarOrbitMostHalf = 100000000;    // and every solid's half-width to this: a place and a half-width added stay inside 32 bits

	// THE RECORD, taken as the game takes it (avpx projload.cpp TakeSystem): the first AVPXSYST record StarSystem::Read reads; one it refuses is left
	// out, and the next one is tried. *has: the level has an AVPXSYST record at all. Gives back the taken record's reading, or, when none reads, the
	// first one's (its words say why); *system holds the taken system, or is all zeros. taken (when given): the taken record's place in records, or
	// records.size() when none reads; the one Sky Map's home is written into (star_home.h), so the record changed is the one the game takes
	StarSystem::Reading StarOrbit_TakeRecord(std::vector<AvpxRecord> const &records, StarSystem::System *system, bool *has, size_t *taken = nullptr);

	// THE CLOCK after `eighths` presses of F8, in the game's clock steps (hundredths of a system hour times the pace, StarSystem::ClockAt): the
	// system's start, and an eighth of its first body's turn (whole hundredths) for each press. It is held under 2^53, the most a double holds as
	// a whole number, which every sum the game makes on the clock needs (star_system.h: a turn's whole must fit a double exactly), so a held-down F8
	// can never take a sum past 64 bits, nor the places off what the game would draw
	int64_t StarOrbit_Clock(StarSystem::System const &system, int64_t eighths);

	// Whether one more F8 still moves the clock (false: it is held under 2^53, or the first body doesn't go round)
	bool StarOrbit_ClockMoves(StarSystem::System const &system, int64_t eighths);

	// The true scale, world millimetres for a kilometre: the farthest any orbit takes a body from the middle (its parent's farthest, plus its own
	// orbit's farthest point) drawn at kStarOrbitFit. A body's width never moves it; a system with no orbit (a star alone at the middle) is fitted
	// by its widest body's half-width instead. 0 for a system with nothing in it
	double StarOrbit_TrueScale(StarSystem::System const &system);

	// A place in the system's frame (x and y on its flat, z up from it), in millimetres, into the level's (x right, y down, z ahead), held to
	// kStarOrbitMostWorld each way: a place farther out is brought in along its own way from the middle (so it is still seen the way it is, only
	// nearer; changed 2026-12-14, it was held on each axis on its own, which turned it); a number that isn't one (NaN) is 0
	void StarOrbit_ToWorld(StarSystem::Way mm, int32_t out[3]);

	// A solid's triangle, in the level's whole numbers
	struct StarOrbitTriangle
	{
		int32_t a[3];
		int32_t b[3];
		int32_t c[3];
		uint32_t colour;   // ARGB
	};

	// How the view is drawn: at the true scale (the only one since 2026-12-14: the squeezed view is gone), and where the eye is (to keep a far
	// body big enough to see)
	struct StarOrbitLook
	{
		double trueScale = 0.0;   // world millimetres for a kilometre: StarOrbit_TrueScale's, or the orbit camera's (star_proof_view.h)
		// THE MIDDLE OF THE DRAWING (added 2026-12-14 for Sky Map's orbit camera): the place in the system (kilometres, its frame) drawn at the
		// world's middle. 0 is the system's own middle; the camera puts the body it goes round there, so a moon far out is drawn near the
		// world's middle, where the numbers are small enough to show it at its true size
		StarSystem::Way middleKm = { 0.0, 0.0, 0.0 };
		bool eyeKnown = false;
		int32_t eye[3] = { 0, 0, 0 };
		// THE SCALES HELD (added 2026-12-12 for Sky Map's handles, star_proof_view.h): while a handle is dragged, every orbit keeps the scale it had
		// when the button went down (StarOrbit_Scales then), so the orbit being dragged doesn't grow or shrink under the pointer as the scale is
		// worked out again from the farthest body. nullptr: each frame works them out. kMostBodies numbers when given
		double const *heldScales = nullptr;
	};

	// Each body's millimetres for a kilometre of its own orbit, as the view draws it now (the true scale; the held ones when the look
	// holds them), into mmPerKm[0 .. kMostBodies - 1]; 0 past the system's count
	void StarOrbit_Scales(StarSystem::System const &system, StarOrbitLook const &look, double mmPerKm[StarSystem::kMostBodies]);

	// WHERE A BODY'S ORBIT IS DRAWN at this clock (added 2026-12-12 for Sky Map's handles): its parent's drawn place (millimetres, in the system's
	// frame; the middle when it goes round the middle) and its orbit's scale, so its orbit's point at E is from + OnOrbit(orbit, E) x mmPerKm, as
	// StarOrbit_Draw draws it. false for no such body, one left out, or one with no orbit (it stands still on its parent)
	bool StarOrbit_DrawnOrbit(StarSystem::System const &system, int64_t clock, StarOrbitLook const &look, int body, StarSystem::Way *from, double *mmPerKm);

	// A way in the system's frame into the level's (x right, y down, z ahead), as StarOrbit_ToWorld turns a place, left as it is (no holding: for
	// sums, never for the drawing). The way back: StarOrbit_FromWorldWay
	void StarOrbit_WorldWay(StarSystem::Way way, double out[3]);
	StarSystem::Way StarOrbit_FromWorldWay(double const way[3]);

	// Where a body was drawn (added 2026-12-08: Sky Map's click on a planet, star_proof_view.h): its number in the system, its
	// solid's middle in the level's whole numbers, and the solid's half-width as drawn
	struct StarOrbitMark
	{
		int body;
		int32_t at[3];
		int32_t half;
		// where its orbit's two grey marks were drawn, the closest point's and the farthest's (added 2026-12-14: their labels, Pe and Ap); apses
		// false for a body with no orbit
		bool apses = false;
		int32_t periapsis[3] = {};
		int32_t apoapsis[3] = {};
	};

	// EVERYTHING DRAWN at the clock (star_proof_view.cpp says what each line is): each body's orbit, its node line and the tick up at its rising
	// node, crosses at its closest and farthest points, and each body as a small solid of eight triangles. The lines and triangles are added to
	// the two lists; marks (when given): where each body's solid was drawn, in the order drawn
	void StarOrbit_Draw(StarSystem::System const &system, int64_t clock, StarOrbitLook const &look, std::vector<TrackLine> *lines,
	                    std::vector<StarOrbitTriangle> *triangles, std::vector<StarOrbitMark> *marks = nullptr);

	// A LINE KEPT IN FRONT OF THE FAR PLANE (added 2026-12-14, a proof; the bug that day: "Zooming in is cutting the orbits"). The camera draws
	// nothing farther ahead than its far plane (the game's zFar, 1000 metres: avpx avpx/renderer/shared/d3d_render.cpp), and close to a planet its orbit runs on
	// for millions of metres, so the camera cut it short. Each end farther ahead of the eye than `most` millimetres is brought nearer along the
	// eye's own line to it, to `most` ahead: a point moved along its own line from the eye is drawn on the same pixel, and a straight line between
	// two such points on the same pixels, so the picture is the same, only now whole. An end behind the eye (less than `nearest` ahead) would
	// turn that rule inside out, so the line is first cut where it is `nearest` ahead, as the camera itself cuts it; a line wholly behind is
	// left out. `eye` is where the eye is and `ahead` the way it looks (1 long), both in the level's millimetres. False: leave the line out
	bool StarOrbit_InFrontOfTheEye(TrackLine *line, double const eye[3], double const ahead[3], double most, double nearest);
}
