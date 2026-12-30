// star_proof_view.cpp: see star_proof_view.h. Written 2026-12-08 for the AvP port.
//
// THE RECORD is the level's AVPXSYST, taken as the game takes it and read by the game's own hostile reader (star_orbit_sums.h StarOrbit_TakeRecord:
// avpx's avpx/game/weather-water/star_system.h at the editor's pin; layout 2: each orbit an ellipse with its parent at one focus, its closest and farthest distances, the
// angle of its closest point, its tilt and node).
//
// WHAT IS DRAWN (every sum is star_orbit_sums.h's, tested on its own in tests/host_star_orbit_test.cpp), in the system's own frame (x and y on its
// flat, z up from it) turned into the level's (x right, y down, z ahead), the body the orbit camera goes round at the world's 0, 0, 0 (the system's
// middle when none is selected; StarProof_CameraFrame):
// - each body's orbit: a closed line round its parent's drawn place (OrbitOf, OnOrbit swept round), in the body's colour;
// - its node line, grey, between the two points where its orbit crosses the system's flat (FromNode 0 and 180), with a short tick up at the
//   ascending one (where the body passes going up);
// - its closest and its farthest points, each a small cross in grey (on a circle they are simply opposite each other);
// - each body: a small solid (eight triangles) in its colour, at its place at the clock.
// THE TRUE SCALE ONLY (asked for on 2026-12-14: "let's remove the "compacted view" we only see the real scale"; until then F7 switched to a
// squeezed view, each orbit sized by its own size and the bodies at a set size by kind, and Sky Map opened in it): every distance at one scale,
// the farthest any body gets from the middle at the view's 30,000 mm; each body at its true width when that is big enough to see, else a
// hundredth of its distance from the eye, so a far one still shows.
// The clock is the system's start, plus what P played on or back (held under 2^53, StarOrbit_Clock). Sky Map's text says
// the clock and the keys.
// SKY MAP'S MAIN VIEW (2026-12-08, the one Sky Map: "Key to the level view"): the orbits by default; W, or the Sky menu, swaps them with the level
// (textured and lit), and back (no rain picking there since 2026-12-12: sky_map_screen.h). The Sky menu's
// "Show the level" is gone (the word of 2026-12-08: "We don't need show level if we have the little right window").
// SELECTING A BODY (star_proof_view.h StarProof_ClickBody): a click on the orbits takes the body drawn under it; the selected body is the one the ground
// inset looks at (ground_proof_view.h), boxed here in white lines a little wider than its solid.
// HOME (star_home.h; the ask of 2026-12-08: "where are... WE?"): the body the record says the map stands on, marked in green, a wider diamond round
// its solid, with a green tick out of it toward the side the map stands on at this moment (the game's own StarSystem::GroundAt: up from the ground,
// from the latitude, the longitude, the body's spin and the clock), and HOME written beside it on the screen (StarProof_HomeLabel).
// ONE CLOCK (the ask of 2026-12-08: "the view is animated why aren't the orbits?"): the bodies are drawn at the game's own running system clock, the
// one its sky (and so the ground inset) is drawn at (sun_light.h SunLight_SystemClockNow); P plays it forward, O backward, the other key
// stops it, Home puts it back at the start (StarProof_ClockPlay). A level whose system the game didn't put on keeps the record's start, played the same
// way. (Modified 2026-12-08 for the AvP port: F8 jumped the clock by an eighth of the first body's turn at each press, and P held it or let it run.)

#include "sky_ships_view.h"    // the ships on their orbits (SkyShips_Draw)
#include "star_orbit_sums.h"   // the view's sums, on the game's own reader (avpx avpx/game/weather-water/star_system.h at the pin), as the ground view reads it
#include "level_file.h"        // OpenLevelFile::Generation: the record read again after a write changed the level
#include "sun_light_quiet.h"   // SunLight_SystemQuiet for a drag's steps, and LogString (avpx's logString.h brings in windows.h: not here)

#include <chrono>     // a frame's real time, for the clock played
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include <string>
#include <vector>

#include "avpx_data.h"
#include "orbit_camera.h"         // Sky Map's camera round the selected body (StarProof_CameraFrame)
#include "view_toggles.h"        // ViewToggles_Now, ViewToggles_AvPxLit: whether the level view is lit
#include "ground_proof_view.h"   // the selected body is the ground inset's (GroundInset_Aimed, GroundInset_AimAt, GroundInset_Holds)
#include "level_objects.h"
#include "level_view.h"
#include "pick_game.h"   // the last frame's camera (PickGame_Camera), as every pick in the view uses
#include "panel_paint.h" // PanelPaint_SafeText: the letters a label is drawn with (a name's letters outside the space to the tilde as '?')
#include "panel_pass.h"  // PanelPass_MenuWidth, PanelPass_MenuFontHeight: a label's size as the panels draw it
#include "pick_ray.h"    // PickRay_Project: a place of the world onto the view
#include "sky_map_balls.h"   // the bodies as little balls and the stars round the system (SkyMapBalls_Frame, SkyMapBalls_Off)
#include "sky_map_handles.h" // the selected body's handles on its orbit: where they are, which a press takes, what a drag makes (added 2026-12-12)
#include "sky_map_screen.h"
#include "star_edit.h"       // StarEdit_Keep: a drag let go is kept as every Sky Map change is (the game's reader first)
#include "state_line.h"
#include "track_view.h"
#include "world_overlay.h"
#include "star_proof_view.h"

// avpx's sun_light.cpp (declared in its sun_light.h, which needs Direct3D's headers first): whether the game put the level's system on its sky, and
// that sky's one clock (a proof's calls, sun_light.h)
bool SunLight_SkyBodiesUp();
int64_t SunLight_SystemClockNow();
void SunLight_SystemClockSet(int64_t clock);
void HiddenModules_ShowAgain();   // strategy_data_screen.cpp (editor_shared.h): the modules Module Linking hid are handed to the view again
void SunLight_SystemClockHold(bool held);
bool SunLight_SystemClockHeld();
void SunLight_SetSystem(const StarSystem::System *system);

namespace
{
	// THE HANDLES (sky_map_handles.h; added 2026-12-12, the Sky Map redesign): the selected body's handles as this frame drew them, and a drag: which
	// handle, which body, the system as it was at the press and as the drag has made it so far (drawn in the record's place until the button is let
	// go, then kept once: StarEdit_Keep), the camera and the handles at the press, the scales held through it (star_orbit_sums.h heldScales), whether
	// the pointer has changed anything yet (a press and a release with no change is only the click that selected the body), and the words by the grip
	host::SkyHandles shownHandles;
	host::SkyHandle dragHandle = host::SkyHandle::None;
	// the grip under the hand: dragHandle, unless a periapsis or apoapsis was dragged past the other end and the two traded places (2026-12-14). The
	// drag is worked from the press with dragHandle; the grip is drawn white, labelled and named as dragHeld
	host::SkyHandle dragHeld = host::SkyHandle::None;
	host::SkyHandle hoverHandle = host::SkyHandle::None;   // added 2026-12-14: the handle under the pointer, no button held (StarProof_HandleHover)
	int dragBody = -1;
	StarSystem::System dragWas = {};
	StarSystem::System dragNow = {};
	bool dragChanged = false;
	host::PickCamera dragCamera = {};
	host::SkyHandles dragHandles;
	double dragScales[StarSystem::kMostBodies] = {};
	std::string dragWords;
	bool orbitsShown = true;              // Sky Map's main view: the orbits (W and the Sky menu swap it with the level)
	bool hidden = false;                  // the level hidden by this view
	LevelIdentity readOn;                 // which open, and which swap of it (level_file.h), the record was read from (a write swaps the level in again); none: no level, or read again
	bool readForNoLevel = false;           // it was read with no level open: not again until there is one, or a read is asked for
	uint32_t const kHomeColour = 0xFF30E060u;   // HOME: green, as nothing else on the orbits is
	double const kHomeWider = 2.2;              // the home diamond's half-width, over the solid's
	double const kHomeTick = 4.0;               // the tick's length, in the solid's half-widths
	bool hasRecord = false;
	StarSystem::Reading reading = { false, "", 0 };
	StarSystem::System sys = {};
	// THE ORBIT CAMERA (star_proof_view.h StarProof_CameraFrame): its state, in kilometres in the level's axes; whether the start view is put yet,
	// and how far out it is asked to be; the body it goes round (-1 the middle, -2 none yet); and while it drives the camera, the drawing's scale
	// (world millimetres for a kilometre) and middle (the place in the system, kilometres, drawn at the world's 0, 0, 0)
	host::OrbitCameraState orbit;
	bool orbitStarted = false;
	double orbitStartKm = 0.0;
	int orbitOn = -2;
	int shipGoneRound = -1;              // the ship the camera goes round (selected by a double click or the right button), -1 none
	int const kCentredOnShip = 100;      // orbitCentred's numbers for the ships, past the bodies'
	int orbitCentred = -1;   // the body the camera's centre is on (-1 the middle): a change glides
	bool orbitFollows = false;   // false: round the middle (the start view), until a body is selected
	unsigned orbitAsksAtStart = 0;   // the selections asked for when the start view was put (GroundInset_AimsAsked, plus draftAsks)
	unsigned draftAsks = 0;          // a draft's own selections asked for (a click on it, a change that selects a body in it)
	int skySelected = -1;            // the selected body of the level's system (StarProof_Select), apart from the ground view's aim since 2026-12-14
	unsigned selectAsks = 0;         // the level's selections asked for (StarProof_Select): the camera follows from the first one
	int aimBeforeClick = -1;         // the ground view's aim before the last single click turned it (a double click puts it back)
	int clickAimedAt = -1;           // the body the last single click turned the ground view to (-1: none since), for a double click on it

	// a single click: the ground view at home turned to the body, its aim before kept for a double click
	// a ship aimed at by a click, and what the ground view looked at before it (a body, or a ship)
	int clickAimedShip = -1;
	int shipBeforeClick = -1;

	std::string AimFromClick(int body)
	{
		aimBeforeClick = host::GroundInset_Aimed();
		shipBeforeClick = host::GroundInset_AimedShip();
		clickAimedAt = body;
		clickAimedShip = -1;
		return host::GroundInset_AimAt(body);
	}

	std::string AimShipFromClick(int ship)
	{
		aimBeforeClick = host::GroundInset_Aimed();
		shipBeforeClick = host::GroundInset_AimedShip();
		clickAimedShip = ship;
		clickAimedAt = -1;
		return host::GroundInset_AimAtShip(ship);
	}

	void PutTheAimBack()
	{
		if (shipBeforeClick >= 0)
		{
			host::GroundInset_AimAtShip(shipBeforeClick);
		}
		else
		{
			host::GroundInset_AimBack(aimBeforeClick);
		}
	}

	void AimBackForDoubleShip(int ship)
	{
		if (ship >= 0 && ship == clickAimedShip && host::GroundInset_AimedShip() == ship)
		{
			PutTheAimBack();
		}

		clickAimedShip = -1;
	}

	// a double click's second press: its first click's aim put back, so a double click leaves the ground view as it was
	void AimBackForDouble(int body)
	{
		if (body >= 0 && body == clickAimedAt && host::GroundInset_Aimed() == body)
		{
			PutTheAimBack();
		}

		clickAimedAt = -1;
	}
	bool orbitDrives = false;
	bool harnessHolds = false;   // a test scene put the camera itself (StarProof_HarnessCameraHold): the orbit camera stands aside until Sky Map is entered again
	double orbitScale = 0.0;
	StarSystem::Way orbitMiddleKm = { 0.0, 0.0, 0.0 };
	double orbitEye[3] = { 0.0, 0.0, 0.0 };   // where the orbit camera put the eye this frame, in the level's millimetres (it looks at the world's middle)
	// LINES KEPT IN FRONT OF THE FAR PLANE (added 2026-12-14, a proof; the bug that day: "Zooming in is cutting the orbits"): every line's end
	// farther ahead of the eye than this is brought in along the eye's line to it (StarOrbit_InFrontOfTheEye), half the camera's farthest
	// (the game's zFar, 1000 metres: avpx avpx/renderer/shared/d3d_render.cpp); one behind the eye is cut at a little past the camera's nearest (zNear, 64)
	double const kOrbitLinesMost = 500000.0;
	double const kOrbitLinesNearest = 100.0;
	double const kOrbitStartUp = 45.0 * 3.14159265358979323846 / 180.0;   // the start view: 45 degrees above the flat (the ask)
	double const kOrbitStartMargin = 1.1;           // the start view with planets: the farthest orbit's whole ball in view, and a tenth more (picked)
	double const kOrbitLensAtLeast = 1.4;           // the lens's scale when the last frame's isn't known (measured on Sky Map's view: about 1.3)
	double const kOrbitNearestRadii = 1.5;          // the nearest the eye gets: this many of the body's radii from its middle (outside it, by half its radius)
	double const kOrbitShipNearestRadii = 2.0;      // and from a ship's middle, this many of its radii: its hull then fills about half the view's height
	double const kOrbitFarthestSystems = 20.0;      // the farthest: this many times the farthest body's distance

	int64_t eighths = 0;                  // a whole number of eighths of the first body's turn, 0: the record's own start (StarOrbit_Clock)

	// THE CLOCK PLAYED (StarProof_ClockPlay): the speeds; which one; which way it plays (0 not played: its own pace, or stopped); the part of a clock
	// step a frame left (so no frame's fraction is lost); the real time it was last played on at; when it was started, and how far it has moved since,
	// in steps, for the log; what it has added, for a level whose system the game didn't put on its sky (there's no game clock to move then)
	// in system hours a real second: 1 second a second (the real pace), 1 minute a second, then 1 hour a second and on as before (his words
	// 2026-12-14: "1 sec is 1 sec, then 1 sec is 1 minute, then 1 sec is 1h and then move on")
	double const kClockHoursASecond[] = { 1.0 / 3600.0, 1.0 / 60.0, 1, 2, 3, 4, 5, 10, 100, 1000, 10000, 100000 };
	int const kClockSpeeds = (int)(sizeof(kClockHoursASecond) / sizeof(kClockHoursASecond[0]));
	int clockSpeed = 0;
	double clockOwnHoursASecond = 0.0;    // a speed typed in the other modes' window (StarProof_ClockPlayAt), in system hours a real second; 0: the table's (clockSpeed)
	int clockPlaying = 0;                 // 1 forward, -1 back, 0 not played
	double clockFraction = 0.0;
	uint64_t clockPlayedOnAt = 0;
	uint64_t clockPlayedFrom = 0;
	double clockMoved = 0.0;
	int64_t clockAdded = 0;
	char clockWords[160] = { 0 };
	bool clockNews = false;               // clockWords hold something the clock did by itself (StarProof_ClockNews)
	bool clockAtBeginning = false;        // played back to 0, and stopped there
	// THE OPEN THE CLOCK BELONGS TO: LevelObjects_Generation as the record was last read. It steps only when a level is given, opened again or
	// taken away, never at a write, so a record read again in the same open keeps the clock (ReadTheRecord)
	uint64_t clockForOpen = 0;

	// the real time now, in milliseconds, from a clock that only goes forward
	uint64_t NowMs()
	{
		return (uint64_t)std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
	}
	double scale = 0.0;                   // the true scale: world millimetres for a kilometre
	// THE LOOK every drawing and every press uses this frame: the scale and middle the orbit camera set, else the true scale round the system's middle
	host::StarOrbitLook BaseLook()
	{
		host::StarOrbitLook look;

		look.trueScale = orbitDrives ? orbitScale : scale;
		look.middleKm = orbitDrives ? orbitMiddleKm : StarSystem::Way { 0.0, 0.0, 0.0 };
		look.eyeKnown = LevelView_EyePlace(look.eye);
		return look;
	}
	std::vector<host::StarOrbitMark> marks;   // where each body was drawn in the last frame (empty off the orbits)
	int32_t const kStarProofClickSlack = 8;  // pixels round a body's drawn disc that a click still takes it
	uint32_t const kSelectedBoxColour = 0xFFFFFFFFu;
	// THE DRAFT (star_edit.h StarEdit_Draft: the editor holds it, for one open of a level, and is asked for it): whether this frame draws it, and its own
	// selected body
	bool drawingDraft = false;
	int draftPicked = -1;
	// THE SYSTEM'S MIDDLE, marked with a cross on the orbits (the empty view's too, so Sky Map opens pointing at it): magenta, as no orbit is drawn,
	// each arm kMiddleArm of the eye's distance from it (so it is as big on the screen however near the eye is), at least kMiddleLeast millimetres
	uint32_t const kMiddleColour = 0xFFFF40FFu;
	double const kMiddleArm = 0.02;
	double const kMiddleLeast = 200.0;
	double const kSelectedBoxWider = 1.6;    // the box's half-width, over the solid's

	// A body's middle on the view and its half-width there, with the frame's camera; false when it is not ahead of the camera, or lands farther than
	// kFarOffTheView pixels off the view (a body almost level with the eye projects to any size): what is given back can be made a whole number safely
	double const kFarOffTheView = 1000000.0;

	// (*aheadOut, when asked for: how far ahead of the eye its middle is, the level's millimetres)
	bool OnTheView(host::PickCamera const &camera, host::StarOrbitMark const &mark, double *x, double *y, double *half, double *aheadOut = nullptr)
	{
		double ahead = 0.0;

		if (!host::PickRay_Project(camera, mark.at, x, y, &ahead) || !(ahead > 0.0))
		{
			return false;
		}

		if (aheadOut)
		{
			*aheadOut = ahead;
		}

		// a number that isn't one fails both tests
		if (!(*x > -kFarOffTheView && *x < kFarOffTheView) || !(*y > -kFarOffTheView && *y < kFarOffTheView))
		{
			return false;
		}

		double const onScreen = (double)mark.half * (double)camera.xScale / ahead * 0.5 * (double)camera.viewWidth;

		// a body's disc is never taken as wider than the view (and a number that isn't one is none)
		*half = (onScreen >= 0.0) ? (onScreen < (double)camera.viewWidth ? onScreen : (double)camera.viewWidth) : 0.0;
		return true;
	}

	// A BODY AS SEEN AT A POINT of the view (for a click, a press, or HOME's words): its number, how far its middle is from the point and its drawn
	// disc's half-width (both in the view's pixels), and how far ahead of the eye its ball's face is at the point (the level's millimetres: nearer
	// than its middle by its whole radius at the disc's middle, by nothing at its rim or off it)
	struct SeenAt
	{
		int body;
		double off;
		double half;
		double face;
	};

	std::vector<SeenAt> SeenFrom(host::PickCamera const &camera, double x, double y)
	{
		std::vector<SeenAt> seen;

		for (host::StarOrbitMark const &mark : marks)
		{
			double px = 0.0, py = 0.0, half = 0.0, ahead = 0.0;

			if (!OnTheView(camera, mark, &px, &py, &half, &ahead))
			{
				continue;
			}

			double const off = sqrt((px - x) * (px - x) + (py - y) * (py - y));
			double const across = (half > 0.0 && off < half) ? off / half : 1.0;   // 0 at the disc's middle, 1 at its rim and off it

			seen.push_back({mark.body, off, half, ahead - (double)mark.half * sqrt(1.0 - across * across)});
		}

		return seen;
	}

	// The body drawn IN FRONT of this one at the point: of the balls whose disc holds the point, the one whose face is nearest the eye, if it is
	// nearer than this one's face; -1 when none covers it there
	int CoveringBody(std::vector<SeenAt> const &seen, SeenAt const &one)
	{
		int cover = -1;
		double coverFace = 0.0;

		for (SeenAt const &other : seen)
		{
			if (other.body != one.body && other.off <= other.half && other.face < one.face && (cover < 0 || other.face < coverFace))
			{
				cover = other.body;
				coverFace = other.face;
			}
		}

		return cover;
	}

	// THE SHIP A CLICK OR A PRESS AT (x, y) TAKES (sky_ships_view.h): one whose icon holds it, unless a body's ball is drawn in front of
	// it there; -1 for none
	int ShipDrawnAt(host::PickCamera const &camera, double x, double y)
	{
		double ahead = 0.0;
		int const ship = host::SkyShips_At(camera, x, y, &ahead);

		if (ship < 0)
		{
			return -1;
		}

		for (SeenAt const &one : SeenFrom(camera, x, y))
		{
			if (one.off <= one.half && one.face < ahead)
			{
				return -1;
			}
		}

		return ship;
	}

	// The body the camera goes round and the orbits' selection, whether or not a ship is selected over it (StarProof_Selected says none then)
	int BodySelected()
	{
		if (drawingDraft)
		{
			return draftPicked;
		}

		// a number the system read now doesn't have (a body taken out since) is none
		return (skySelected >= 0 && skySelected < sys.count && skySelected < StarSystem::kMostBodies && sys.bodies[skySelected].used) ? skySelected : -1;
	}

	// THE BODY A CLICK OR A PRESS AT (x, y) TAKES: the one whose middle is nearest the point, of those whose disc, or kStarProofClickSlack pixels
	// round it, holds it, leaving out any a nearer ball covers there. Modified 2026-12-12 for the AvP port: a click on a big planet's face took the
	// moon hidden behind it, its middle being nearer the click (on the day binary map, the home behind THE GIANT), though the planet is what is
	// drawn there. -1 for none
	int BodyDrawnAt(host::PickCamera const &camera, double x, double y)
	{
		std::vector<SeenAt> const seen = SeenFrom(camera, x, y);
		int taken = -1;
		double best = 0.0;

		for (SeenAt const &one : seen)
		{
			if (one.off <= one.half + (double)kStarProofClickSlack && (taken < 0 || one.off < best) && CoveringBody(seen, one) < 0)
			{
				taken = one.body;
				best = one.off;
			}
		}

		return taken;
	}

	// A label's size as the panels draw it (panel_pass.h): every letter's width in the font the text is drawn in, and the font's height (the
	// game's small font's line when inteng's isn't read). In the editor's own pixels, as the view's camera puts things on it. The letters are
	// the ones drawn: the words made safe first, as the panels make them (a body's name from the level can hold any byte)
	void LabelSize(std::string const &words, double *width, double *height)
	{
		int32_t const fontHeight = PanelPass_MenuFontHeight();
		double across = 0.0;

		for (unsigned char const letter : host::PanelPaint_SafeText(words))
		{
			across += (double)PanelPass_MenuWidth((int)letter);
		}

		*width = across;
		*height = (double)(fontHeight > 0 ? fontHeight : kPanelPassLineHeight);
	}

	// Whether two labels' boxes meet
	bool LabelsMeet(double x, double y, double width, double height, double otherX, double otherY, double otherWidth, double otherHeight)
	{
		return x < otherX + otherWidth && otherX < x + width && y < otherY + otherHeight && otherY < y + height;
	}

	// How many of the shown orbit's grips HOME's words and the drag's words cover, as the panels draw them: "under <count>" (the state line's
	// skylabelgrips, added 2026-12-12: HOME's words were drawn over a moon's grips)
	std::string GripsUnderLabels(host::PickCamera const &camera, int32_t viewWidth, int32_t viewHeight)
	{
		int under = 0, x = 0, y = 0;
		double width = 0.0, height = 0.0;
		std::string const home = host::StarProof_HomeLabel(viewWidth, viewHeight, &x, &y);

		if (!home.empty())
		{
			LabelSize(home, &width, &height);
			under += host::SkyHandle_UnderLabel(camera, shownHandles, (double)x, (double)y, width, height);
		}

		std::string const dragged = host::StarProof_HandleLabel(viewWidth, viewHeight, &x, &y);

		if (!dragged.empty())
		{
			LabelSize(dragged, &width, &height);
			under += host::SkyHandle_UnderLabel(camera, shownHandles, (double)x, (double)y, width, height);
		}

		// the nodes' AN and DN (added 2026-12-14)
		for (bool const descending : { false, true })
		{
			std::string const node = host::StarProof_NodeLabel(descending, viewWidth, viewHeight, &x, &y);

			if (!node.empty())
			{
				LabelSize(node, &width, &height);
				under += host::SkyHandle_UnderLabel(camera, shownHandles, (double)x, (double)y, width, height);
			}
		}

		// the grey marks' Pe and Ap (added 2026-12-14)
		for (host::StarApsisLabel const &apsis : host::StarProof_ApsisLabels(viewWidth, viewHeight))
		{
			LabelSize(apsis.words, &width, &height);
			under += host::SkyHandle_UnderLabel(camera, shownHandles, (double)apsis.x, (double)apsis.y, width, height);
		}

		return "under " + std::to_string((long long)under);
	}

	// The selected body's box: the twelve edges of a cube round its solid
	void AddSelectedBox(std::vector<host::TrackLine> *lines, host::StarOrbitMark const &mark)
	{
		double const h = (double)mark.half * kSelectedBoxWider;
		double const most = 2000000000.0;

		for (int edge = 0; edge < 12; edge++)
		{
			// edges 0-3 along x, 4-7 along y, 8-11 along z; the other two numbers are the edge's corner signs
			int const along = edge / 4, a = (edge & 1) ? 1 : -1, b = (edge & 2) ? 1 : -1;
			double from[3], to[3];

			for (int i = 0; i < 3; i++)
			{
				from[i] = (double)mark.at[i];
			}

			int const u = (along + 1) % 3, v = (along + 2) % 3;

			from[u] += a * h;
			from[v] += b * h;
			memcpy(to, from, sizeof(to));
			from[along] -= h;
			to[along] += h;

			host::TrackLine line;

			for (int i = 0; i < 3; i++)
			{
				line.from[i] = (int32_t)(from[i] > most ? most : (from[i] < -most ? -most : from[i]));
				line.to[i] = (int32_t)(to[i] > most ? most : (to[i] < -most ? -most : to[i]));
			}

			line.colour = kSelectedBoxColour;
			lines->push_back(line);
		}
	}

	int64_t ClockNow();   // the clock Sky Map shows (below, with the clock played): ReadTheRecord keeps it through a write

	void ReadTheRecord()
	{
		OpenLevelFile *const open = LevelObjects_OpenForEdit();

		LevelIdentity const levelNow = open ? open->Identity() : LevelIdentity();

		// (read once for each open and swap; with no level, once)
		if (SameLevel(readOn, levelNow) || (levelNow.open == 0 && readOn.open == 0 && readForNoLevel))
		{
			return;
		}

		// THE CLOCK KEPT THROUGH A WRITE (2026-12-12: "Everything moved" after a moon's type change). A change kept on Sky Map, its home set or an
		// undo swaps the level in again, and the record is read again here. In the same open of the level the clock goes on from where it stood
		// (read now, with the system as it was), and a clock playing plays on; the game's own clock is kept by the writer (star_edit.cpp
		// WriteToLevel). Another level, or this one opened again, starts at its system's start, as the game starts it when a level loads
		uint64_t const openNow = LevelObjects_Generation();
		bool const keepTheClock = openNow == clockForOpen && reading.read;
		int64_t const clockWas = keepTheClock ? ClockNow() : 0;
		int const playingWas = keepTheClock ? clockPlaying : 0;

		skySelected = (openNow == clockForOpen) ? skySelected : -1;   // another level, or this one opened again: nothing selected
		clockForOpen = openNow;
		readOn = levelNow;
		readForNoLevel = levelNow.open == 0;
		hasRecord = false;
		reading = { false, "", 0 };
		sys = {};
		scale = 0.0;
		eighths = 0;
		clockAdded = 0;
		clockPlaying = 0;
		drawingDraft = false;

		host::AvpxBlock block;

		if (!open || host::AvpxData_Read(open, &block) != host::AvpxDataResult::Done || block.damaged)
		{
			return;
		}

		reading = host::StarOrbit_TakeRecord(block.records, &sys, &hasRecord);

		// THE DRAFT, in the record's place while the level has no system the game takes (the record wins as soon as it has one)
		StarSystem::System const *const draft = host::StarEdit_Draft();   // the draft of the level open now, if any (the editor holds it, not this view)

		if (!reading.read && draft)
		{
			sys = *draft;
			reading = { true, "", 0 };
			drawingDraft = true;
		}

		scale = reading.read ? host::StarOrbit_TrueScale(sys) : 0.0;

		// the clock kept: all of it in clockAdded over the new record's own start (eighths 0), so ClockNow reads what it read before the write
		if (keepTheClock && reading.read)
		{
			clockAdded = clockWas - host::StarOrbit_Clock(sys, 0);
			clockPlaying = playingWas;
		}
	}

	// THE MIDDLE'S CROSS (above): three arms through the system's middle, along the level's three axes
	void AddMiddleCross(std::vector<host::TrackLine> *lines)
	{
		int32_t middle[3];
		int32_t eye[3] = { 0, 0, 0 };

		// the system's middle as drawn: its middleKm away from the world's (0 when the orbit camera isn't driving)
		host::StarOrbit_ToWorld(orbitDrives ? StarSystem::Times(orbitMiddleKm, -orbitScale) : StarSystem::Way{ 0.0, 0.0, 0.0 }, middle);

		double arm = kMiddleLeast;

		if (LevelView_EyePlace(eye))
		{
			double const dx = (double)eye[0] - (double)middle[0], dy = (double)eye[1] - (double)middle[1], dz = (double)eye[2] - (double)middle[2];
			double const far = sqrt(dx * dx + dy * dy + dz * dz) * kMiddleArm;

			arm = (far > arm && far < 100000000.0) ? far : arm;
		}

		for (int along = 0; along < 3; along++)
		{
			host::TrackLine line;

			for (int i = 0; i < 3; i++)
			{
				double const from = (double)middle[i] - (i == along ? arm : 0.0), to = (double)middle[i] + (i == along ? arm : 0.0);

				line.from[i] = (int32_t)(from < -2000000000.0 ? -2000000000.0 : (from > 2000000000.0 ? 2000000000.0 : from));
				line.to[i] = (int32_t)(to < -2000000000.0 ? -2000000000.0 : (to > 2000000000.0 ? 2000000000.0 : to));
			}

			line.colour = kMiddleColour;
			lines->push_back(line);
		}
	}

	// the clock, in hundredths of a system hour (the clock steps over the pace, which StarOrbit_Clock's steps are whole multiples of)
	// ONE CLOCK: the game's running system clock, while the game has the level's system on its sky; else the record's start and what P added
	int64_t ClockNow()
	{
		return SunLight_SkyBodiesUp() ? SunLight_SystemClockNow() : host::StarOrbit_Clock(sys, eighths) + clockAdded;
	}

	// THE CLOCK PLAYED: moved on (or back) by this frame's real time at kClockHoursASecond[clockSpeed]. One clock step is a hundredth of a system hour
	// times the pace (star_system.h ClockAt), so a system hour is 100 x pace steps. A frame longer than a fifth of a second (the editor stalled, or the
	// window was dragged) counts as a fifth, so the clock never leaps. The steps are a double (at most a fifth of a second at 100,000 hours a second at
	// the slowest pace, 7.2 x 10^15: under 2^53, so whole); the whole steps go on the clock and the rest waits for the next frame. GOING BACK (Tao 3):
	// the clock's numbers are signed, but the game holds its clock at 0 and over (sun_light.cpp SunLight_SystemClockSet) and its sums take a clock under
	// 0 as 0 (star_system.h TurnedAt), so played back it stops at 0, the very beginning, and says so. Before the record's own start is fine: the
	// bodies are simply earlier on their orbits. Going on, it stops under 2^53 as the game keeps it
	void PlayTheClock()
	{
		if (clockPlaying == 0 || !reading.read || sys.pace <= 0)
		{
			return;
		}

		uint64_t const now = NowMs();
		uint64_t const realMs = (now - clockPlayedOnAt > 200) ? 200 : now - clockPlayedOnAt;

		clockPlayedOnAt = now;

		double const hoursASecond = (clockOwnHoursASecond > 0.0) ? clockOwnHoursASecond : kClockHoursASecond[clockSpeed];
		double const steps = (double)realMs / 1000.0 * hoursASecond * 100.0 * (double)sys.pace + clockFraction;
		double const whole = floor(steps);
		double const most = 9007199254740991.0;   // 2^53 - 1

		clockFraction = steps - whole;

		double const at = SunLight_SkyBodiesUp() ? (double)SunLight_SystemClockNow() : (double)host::StarOrbit_Clock(sys, eighths) + (double)clockAdded;
		double to = at + (double)clockPlaying * whole;
		bool atTheBeginning = false;

		if (to <= 0.0)
		{
			to = 0.0;
			atTheBeginning = clockPlaying < 0;
		}

		to = (to > most / 2.0) ? most / 2.0 : to;   // half: with no system on the sky the record's own start is added to what was added (StarOrbit_Clock keeps it under 2^52)
		clockMoved += fabs(to - at);

		if (SunLight_SkyBodiesUp())
		{
			SunLight_SystemClockSet((int64_t)to);
		}
		else
		{
			clockAdded = (int64_t)to - host::StarOrbit_Clock(sys, eighths);
		}

		if (atTheBeginning)
		{
			clockPlaying = 0;
			clockAtBeginning = true;
			clockNews = true;
			_snprintf_s(clockWords, sizeof(clockWords), _TRUNCATE, "Sky Map: played back to the clock's very beginning, and stopped there (P plays it on)");
		}
	}

	int64_t Hundredths()
	{
		return reading.read && sys.pace > 0 ? ClockNow() / (int64_t)sys.pace : 0;
	}

	// HOME's diamond: the six points of an octahedron round its solid, joined by its twelve edges
	void AddHomeDiamond(std::vector<host::TrackLine> *lines, host::StarOrbitMark const &mark)
	{
		double const h = (double)mark.half * kHomeWider;
		double const most = 2000000000.0;
		double points[6][3];

		for (int p = 0; p < 6; p++)
		{
			for (int i = 0; i < 3; i++)
			{
				points[p][i] = (double)mark.at[i] + ((p / 2 == i) ? ((p & 1) ? h : -h) : 0.0);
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

				for (int i = 0; i < 3; i++)
				{
					line.from[i] = (int32_t)(points[a][i] > most ? most : (points[a][i] < -most ? -most : points[a][i]));
					line.to[i] = (int32_t)(points[b][i] > most ? most : (points[b][i] < -most ? -most : points[b][i]));
				}

				line.colour = kHomeColour;
				lines->push_back(line);
			}
		}
	}

	// HOME's tick: from its middle out along up from the map's ground at this clock (the game's own GroundAt), kHomeTick half-widths long
	void AddHomeTick(std::vector<host::TrackLine> *lines, host::StarOrbitMark const &mark, int64_t clock)
	{
		StarSystem::Way places[StarSystem::kMostBodies];

		StarSystem::PlacesAt(sys, clock, places);

		StarSystem::Ground const ground = StarSystem::GroundAt(sys, clock, places);
		double const length = (double)mark.half * kHomeTick;
		int32_t way[3];

		host::StarOrbit_ToWorld(StarSystem::Times(ground.up, length), way);   // the system's ways into the level's, as every place drawn

		host::TrackLine line;

		for (int i = 0; i < 3; i++)
		{
			double const end = (double)mark.at[i] + (double)way[i];

			line.from[i] = mark.at[i];
			line.to[i] = (int32_t)(end > 2000000000.0 ? 2000000000.0 : (end < -2000000000.0 ? -2000000000.0 : end));
		}

		line.colour = kHomeColour;
		lines->push_back(line);
	}

	void ShowTheLevel()
	{
		marks.clear();
		shownHandles = host::SkyHandles();
		dragHandle = host::SkyHandle::None;   // a drag the view went away under is given up, nothing kept

		if (hidden)
		{
			HiddenModules_ShowAgain();
			LevelView_HideObjects(nullptr, 0, false);
			host::WorldOverlay_Lines(nullptr, 0);
			LevelView_WorldTriangles(nullptr, 0);
			host::SkyMapBalls_Off();
			hidden = false;
		}
	}
}

// The clock's words: where it is (system hours, as the screen says it) and how fast it plays
static std::string HoursMoved()
{
	char words[48];

	_snprintf_s(words, sizeof(words), _TRUNCATE, "%.1f system hours", clockMoved / (100.0 * (double)(sys.pace > 0 ? sys.pace : 1)));
	return words;
}

char const *host::StarProof_ClockPlay(bool forward)
{
	if (!reading.read)
	{
		return "Sky Map: the level has no star system read, so there is no clock to play";
	}

	if (SunLight_SkyBodiesUp())
	{
		SunLight_SystemClockHold(true);   // the game's own pace stops; the editor moves the clock from here
	}

	clockPlaying = forward ? 1 : -1;
	clockSpeed = 0;                       // a clock started from stopped plays at 1 second a second
	clockOwnHoursASecond = 0.0;           // (not at a speed typed in the other modes' window)
	clockAtBeginning = false;
	clockPlayedOnAt = clockPlayedFrom = NowMs();
	clockFraction = 0.0;
	clockMoved = 0.0;
	_snprintf_s(clockWords, sizeof(clockWords), _TRUNCATE, forward ? "Sky Map: P: playing forward at %s (P again faster, O stops)" :
		"Sky Map: O: playing back at %s (O again faster, P stops)", StarProof_ClockSpeed().c_str());
	return clockWords;
}

char const *host::StarProof_ClockPress(bool forward)
{
	// P is forward, O is back. Already playing this way: one speed faster, the clock going on from where it is (each frame moves it by that
	// frame's time at the speed it has then, so the change is smooth). Playing the other way: it stops. Stopped: it plays this way at 1 second
	// a second
	if (reading.read && clockPlaying == (forward ? -1 : 1))
	{
		return StarProof_ClockStop();
	}

	if (!reading.read || clockPlaying != (forward ? 1 : -1))
	{
		return StarProof_ClockPlay(forward);
	}

	clockSpeed = (clockSpeed + 1 < kClockSpeeds) ? clockSpeed + 1 : clockSpeed;
	_snprintf_s(clockWords, sizeof(clockWords), _TRUNCATE, forward ? "Sky Map: P again: playing forward at %s%s (P again faster, O stops)" :
		"Sky Map: O again: playing back at %s%s (O again faster, P stops)", StarProof_ClockSpeed().c_str(),
		clockSpeed + 1 == kClockSpeeds ? ", the fastest" : "");
	return clockWords;
}

char const *host::StarProof_ClockStop()
{
	if (!reading.read)
	{
		return "Sky Map: the level has no star system read, so there is no clock to stop";
	}

	if (SunLight_SkyBodiesUp())
	{
		SunLight_SystemClockHold(true);
	}

	bool const was = clockPlaying != 0;

	clockPlaying = 0;
	_snprintf_s(clockWords, sizeof(clockWords), _TRUNCATE, was ? "Sky Map: stopped, after %s (P plays, O plays back)" : "Sky Map: stopped%s (P plays, O plays back)",
		was ? HoursMoved().c_str() : "");
	return clockWords;
}

char const *host::StarProof_ClockToEighths(int eighthsOn)
{
	if (!reading.read || eighthsOn < 0)
	{
		return "no star system read, or eighths under 0 or over 4096";
	}

	clockPlaying = 0;
	clockAtBeginning = false;   // a clock put somewhere is not one played back to 0 (the status line's words)

	if (SunLight_SkyBodiesUp())
	{
		SunLight_SystemClockSet(StarOrbit_Clock(sys, eighthsOn));
		SunLight_SystemClockHold(true);
	}
	else
	{
		eighths = eighthsOn;
		clockAdded = 0;
	}

	_snprintf_s(clockWords, sizeof(clockWords), _TRUNCATE, "the clock at the system's start and %d eighths of its first body's turn on, held", eighthsOn);
	return clockWords;
}

char const *host::StarProof_ClockToHundredths(int hundredthsOn)
{
	if (!reading.read || !SunLight_SkyBodiesUp() || hundredthsOn < -1000000 || hundredthsOn > 1000000)
	{
		return "no star system up, or hundredths past a million either way";
	}

	clockPlaying = 0;
	clockAtBeginning = false;   // a clock put somewhere is not one played back to 0 (the status line's words)

	// in clock steps (the record's pace a system hour): its start and the hundredths, never under 0, and under 2^53 by the reader's limits
	int64_t const clock = ((int64_t)sys.start + (int64_t)hundredthsOn) * (int64_t)sys.pace;

	SunLight_SystemClockSet(clock > 0 ? clock : 0);
	SunLight_SystemClockHold(true);
	_snprintf_s(clockWords, sizeof(clockWords), _TRUNCATE, "the clock at the system's start and %d hundredths of an hour on, held", hundredthsOn);
	return clockWords;
}

char const *host::StarProof_ClockNews()
{
	if (!clockNews)
	{
		return nullptr;
	}

	clockNews = false;
	return clockWords;
}

std::string host::StarProof_StopOffTheWindow()
{
	if (clockPlaying == 0)
	{
		return std::string();
	}

	clockPlaying = 0;
	return "Sky Map: the clock stopped as the window lost the keyboard, after " + HoursMoved();
}

std::string host::StarProof_ClockSpeed()
{
	double const exact = (clockOwnHoursASecond > 0.0) ? clockOwnHoursASecond : kClockHoursASecond[clockSpeed];
	int const hours = (int)exact;
	char words[64];

	// under an hour a second: in seconds or minutes; then in hours; and in days, or years, once it is a day a second or more
	if (exact < 1.0 / 60.0 - 1e-9)
	{
		_snprintf_s(words, sizeof(words), _TRUNCATE, "%.0f second%s a second%s", exact * 3600.0, exact * 3600.0 < 1.5 ? "" : "s", exact * 3600.0 < 1.5 ? " (real time)" : "");
	}
	else if (exact < 1.0 - 1e-9)
	{
		_snprintf_s(words, sizeof(words), _TRUNCATE, "%.0f minute%s a second", exact * 60.0, exact * 60.0 < 1.5 ? "" : "s");
	}
	else if (hours >= 24 * 365)
	{
		_snprintf_s(words, sizeof(words), _TRUNCATE, "%d hours a second (%.1f years)", hours, (double)hours / (24.0 * 365.0));
	}
	else if (hours >= 24)
	{
		_snprintf_s(words, sizeof(words), _TRUNCATE, "%d hours a second (%.1f days)", hours, (double)hours / 24.0);
	}
	else
	{
		_snprintf_s(words, sizeof(words), _TRUNCATE, "%d hour%s a second", hours, hours == 1 ? "" : "s");
	}

	return words;
}


char const *host::StarProof_ClockToStart()
{
	if (!reading.read || !SunLight_SkyBodiesUp())
	{
		return "Sky Map: the game has no star system on its sky here, so there is no clock to set";
	}

	SunLight_SystemClockSet(StarOrbit_Clock(sys, 0));   // the record's start, as the clock starts when the level opens
	SunLight_SystemClockHold(true);
	clockPlaying = 0;
	return "Sky Map: the clock is back at the system's start, held (P plays it)";
}

bool host::StarProof_ClockHundredths(int64_t *hundredths)
{
	ReadTheRecord();   // the level held now (a write since the last frame swapped it in)

	if (!reading.read || drawingDraft || sys.pace <= 0)
	{
		return false;
	}

	*hundredths = Hundredths();
	return true;
}

std::string host::StarProof_HomeLabel(int32_t viewWidth, int32_t viewHeight, int *x, int *y)
{
	PickCamera camera;

	if (!orbitsShown || !reading.read || drawingDraft || marks.empty() || !PickGame_Camera(viewWidth, viewHeight, &camera))   // a draft has no HOME yet
	{
		return std::string();
	}

	SkyShips_Focal((double)camera.xScale * 0.5 * (double)viewWidth);   // the ships' sizes are in pixels (sky_ships_view.h)

	// a ship as the home: HOME is written beside it, not beside a body
	if (SkyShips_HomeIsShip())
	{
		StarOrbitMark ship = {};
		std::string said;
		double px = 0.0, py = 0.0, half = 0.0;

		if (!SkyShips_HomeMark(&ship, &said) || !OnTheView(camera, ship, &px, &py, &half) || !(px >= 0.0 && px < (double)viewWidth && py >= 0.0 && py < (double)viewHeight))
		{
			return std::string();
		}

		std::string const words = "HOME: " + said;
		double width = 0.0, height = 0.0;
		double labelX = px + half * kHomeWider + 6.0;

		LabelSize(words, &width, &height);
		SkyHandle_LabelOffTheGrips(camera, shownHandles, width, height, (double)viewWidth, px - half * kHomeWider - 6.0, (double)(int)(py - 8.0), &labelX);
		*x = (int)labelX;
		*y = (int)(py - 8.0);
		return words;
	}

	for (StarOrbitMark const &mark : marks)
	{
		double px = 0.0, py = 0.0, half = 0.0;

		if (mark.body == sys.standsOn && OnTheView(camera, mark, &px, &py, &half) && px >= 0.0 && px < (double)viewWidth && py >= 0.0 && py < (double)viewHeight)
		{
			char const *const name = sys.bodies[sys.standsOn].name;
			std::string words = "HOME: " + std::string(name, strnlen(name, sizeof(sys.bodies[sys.standsOn].name)));

			// hidden behind a nearer ball, its words land on that ball's face: they say so, or they read as that ball's (2026-12-12: "HOME: THE
			// MOON" written on THE GIANT, the moon behind it)
			std::vector<SeenAt> const seen = SeenFrom(camera, px, py);

			for (SeenAt const &one : seen)
			{
				int const cover = (one.body == sys.standsOn) ? CoveringBody(seen, one) : -1;

				if (cover >= 0 && cover < sys.count)
				{
					words += ", behind " + std::string(sys.bodies[cover].name, strnlen(sys.bodies[cover].name, sizeof(sys.bodies[cover].name)));
				}
			}

			// right of the home's diamond, or moved off the shown orbit's grips (changed 2026-12-12: beside a planet its words were drawn over
			// its moon's grips; SkyHandle_LabelOffTheGrips: right past them, else left of the diamond)
			double width = 0.0, height = 0.0;
			double labelX = px + half * kHomeWider + 6.0;

			LabelSize(words, &width, &height);
			SkyHandle_LabelOffTheGrips(camera, shownHandles, width, height, (double)viewWidth, px - half * kHomeWider - 6.0, (double)(int)(py - 8.0), &labelX);
			*x = (int)labelX;
			*y = (int)(py - 8.0);
			return words;
		}
	}

	return std::string();
}

void host::StarProof_ShowOrbits(bool orbits)
{
	orbitsShown = orbits;

	if (!orbits)
	{
		ShowTheLevel();
	}
}

bool host::StarProof_OrbitsShown()
{
	return orbitsShown;
}

bool host::SkyMap_MainShowsOrbits()
{
	return orbitsShown;
}

std::vector<std::string> host::StarProof_Lines()
{
	std::vector<std::string> said;

	if (!orbitsShown)
	{
		// lit as the game lights it only under an AvPx look with the ground view hidden: while that is up the frame's one sun pass is its own, and the
		// level is drawn unlit (view_toggles_game.cpp, ground_proof_view.cpp)
		bool const lit = host::ViewToggles_AvPxLit(ViewToggles_Now(), true) && !host::GroundInset_Shown();

		said.push_back(lit ? "THE LEVEL, as the game lights it.  W: back to the orbits." : "THE LEVEL, unlit.  W: back to the orbits.");
		return said;
	}

	if (SkyShips_LiningUp())
	{
		said.push_back("LINING UP THE ROOMS with the home ship: its hull, see-through, and the level's rooms in green.");
		said.push_back("A nearer, Z farther, a drag with the right button turns the view.  Right-click: turn the rooms a quarter turn about the ship's up, right or nose, size the ship to them, or centre them in it.");
		said.push_back("Ctrl+Z: the last turn taken back.  Esc: done (the turns are in the level; its next save keeps them).");
		return said;
	}

	if (drawingDraft)
	{
		said.push_back("A DRAFT, NOT IN THE LEVEL YET: the game reads a system only with a planet for the map to stand on.");
		said.push_back("Right-click on the orbits: Add a planet (it goes round the star, or the binary, and is the home), Add a star, Edit, Remove.");
	}
	else if (!hasRecord)
	{
		said.push_back("STAR SYSTEM: this level has no star system (no AVPXSYST record). Right-click on the orbits: Add a star.");
	}
	else if (!reading.read)
	{
		said.push_back(std::string("STAR SYSTEM: the level's star system isn't read: ") + (reading.why ? reading.why : ""));
	}
	else
	{
		char clock[64];

		_snprintf_s(clock, sizeof(clock), _TRUNCATE, "%.2f", (double)Hundredths() / 100.0);
		std::string const state = (clockPlaying > 0) ? "playing forward at " + StarProof_ClockSpeed() : (clockPlaying < 0) ? "playing back at " + StarProof_ClockSpeed() :
			(SunLight_SkyBodiesUp() && !SunLight_SystemClockHeld()) ? "at its own pace" : clockAtBeginning ? "stopped at its very beginning" : "stopped";

		said.push_back(std::string("System hour ") + clock + ", " + state + ".  P: play, again: faster.  O: back, again: faster.  The other key stops.  Home: the start (" +
			StarProof_ClockSpeed() + ").");
		said.push_back("Click a body: the ground view looks at it.  Double-click: select it.  Sky > Set home here, Sky > Where on home...");
		said.push_back("Drag a planet or a moon along its orbit.  Its grips: periapsis and apoapsis (amber), the nodes AN and DN and the tilt (cyan).  Esc gives a drag up.");
	}

	said.push_back("W: the level.");
	return said;
}

void host::StarProof_CameraStart(double startKm)
{
	orbitStarted = false;
	orbitStartKm = startKm;
	orbitOn = -2;
	harnessHolds = false;
}

void host::StarProof_HarnessCameraHold()
{
	harnessHolds = true;
	orbitDrives = false;
}

double host::StarProof_HarnessCameraDistance(double km)
{
	if (!orbitDrives || !orbitStarted || !(km > 0.0))
	{
		return 0.0;
	}

	orbit.distance = km < orbit.nearest ? orbit.nearest : (km > orbit.farthest ? orbit.farthest : km);
	return orbit.distance;
}

namespace
{
	// LINING UP THE ROOMS (sky_ships_view.h SkyShips_LiningUp): the camera goes round the rooms in the hull's own space, in millimetres, from a
	// hundredth of the hull's radius to a few hulls away; the view of the orbits from before is given back when it ends
	double const kLineUpNearest = 0.01;      // of the hull's radius
	double const kLineUpNearestLeast = 500.0;   // millimetres
	double const kLineUpFarthest = 8.0;      // hulls' radii
	double const kLineUpStart = 1.6;         // the start view: this many of its reaches (SkyShips_LineUpMiddle) from the rooms' middle
	bool lineUpCamera = false;               // the camera is the mode's now
	double lineUpReach = 0.0;                // the reach the camera's distance was last set for (the ship sized: the camera keeps its share of it)
	host::OrbitCameraState orbitBeforeLineUp;
	double lineUpMiddle[3] = { 0.0, 0.0, 0.0 };   // the mode's space at the world's middle this frame

	// The fly camera from the orbit camera: the eye kStarProofEyeWorld from the world's middle, the way the orbit camera's is from its centre.
	// *centreNow: the orbit camera's centre now
	void CameraFromOrbit(FlyCamera *camera, double centreNow[3])
	{
		double eye[3];
		int turn = 0;
		int look = 0;

		OrbitCamera_Seen(orbit, centreNow, eye, &turn, &look);
		orbitScale = host::kStarProofEyeWorld / orbit.distance;
		orbitDrives = true;

		camera->x = (int)floor((eye[0] - centreNow[0]) * orbitScale + 0.5);
		camera->y = (int)floor((eye[1] - centreNow[1]) * orbitScale + 0.5);
		camera->z = (int)floor((eye[2] - centreNow[2]) * orbitScale + 0.5);
		camera->turn = turn;
		camera->look = look;
		camera->roll = 0;
		FlyCamera_Hold(camera);
		orbitEye[0] = (double)camera->x;
		orbitEye[1] = (double)camera->y;
		orbitEye[2] = (double)camera->z;
	}

	// The mode's camera frame: true when lining up (the camera is the mode's), else false, the orbits' camera given back if the mode just ended
	bool LineUpCameraFrame(FlyCamera *camera, int zoom, double seconds, int turn4096, int look4096)
	{
		double middle[3], radius = 0.0;

		if (!host::SkyShips_LineUpMiddle(middle, &radius))
		{
			if (lineUpCamera)
			{
				orbit = orbitBeforeLineUp;
				lineUpCamera = false;
			}

			return false;
		}

		if (!lineUpCamera)
		{
			orbitBeforeLineUp = orbit;
			orbit = host::OrbitCameraState();
			orbit.up = kOrbitStartUp;
			orbit.distance = kLineUpStart * radius;
			lineUpCamera = true;
			lineUpReach = radius;
		}

		// THE SHIP SIZED (or the rooms' reach changed): the camera steps back or in with it, so the hull keeps its size on the screen, and never
		// nearer than the start view (sized twice the rooms' length, the camera was left inside the hull)
		if (lineUpReach > 0.0 && radius > 0.0 && radius != lineUpReach)
		{
			double const scaled = orbit.distance * radius / lineUpReach;

			orbit.distance = scaled > kLineUpStart * radius ? scaled : kLineUpStart * radius;
			lineUpReach = radius;
		}

		orbit.nearest = (kLineUpNearest * radius > kLineUpNearestLeast ? kLineUpNearest * radius : kLineUpNearestLeast);
		orbit.farthest = kLineUpFarthest * radius;
		OrbitCamera_Aim(&orbit, middle, false);
		OrbitCamera_Step(&orbit, zoom, seconds, turn4096, look4096);
		CameraFromOrbit(camera, lineUpMiddle);
		return true;
	}
}

bool host::StarProof_CameraFrame(FlyCamera *camera, int zoom, double seconds, int turn4096, int look4096)
{
	ReadTheRecord();

	if (camera && LineUpCameraFrame(camera, zoom, seconds, turn4096, look4096))
	{
		return true;
	}

	int const count = sys.count < StarSystem::kMostBodies ? (sys.count > 0 ? sys.count : 0) : StarSystem::kMostBodies;

	// no system to go round, or a test scene holding the camera: the fly camera moves as before, and the drawing is the true scale's
	if (!camera || !reading.read || count <= 0 || harnessHolds)
	{
		orbitDrives = false;
		return false;
	}

	StarSystem::Way places[StarSystem::kMostBodies];

	StarSystem::PlacesAt(sys, ClockNow(), places);

	// the body gone round: the selected one, else the middle. The start view is round the middle (the ask: the sun in the middle) whichever body
	// was selected when Sky Map opened; selecting another one starts the camera following
	int const selected = BodySelected();
	int const picked = (selected >= 0 && selected < count && sys.bodies[selected].used) ? selected : -1;
	// a selected ship the camera goes round in the body's place, where it is drawn (sky_ships_view.h)
	StarSystem::Way shipPlace = { 0.0, 0.0, 0.0 };
	int const round = (shipGoneRound >= 0 && SkyShips_Selected() == shipGoneRound && SkyShips_FollowPlace(shipGoneRound, &shipPlace)) ? shipGoneRound : -1;

	unsigned const asks = selectAsks + draftAsks;

	orbitFollows = orbitFollows || (orbitStarted && asks != orbitAsksAtStart);

	int const on = orbitFollows ? picked : -1;

	// THE LIMITS: the nearest outside the body (for the middle: outside every star round it, a pair's too), the farthest a few systems out
	double nearest = 0.0;

	for (int k = 0; k < count; k++)
	{
		StarSystem::Body const &body = sys.bodies[k];
		double const half = (double)body.sizeKm / 2.0;

		if (on >= 0 ? k == on : (body.used && body.parent < 0 && body.kind != StarSystem::kPlanet))
		{
			double const out = on >= 0 ? half : sqrt(places[k].x * places[k].x + places[k].y * places[k].y + places[k].z * places[k].z) + half;

			nearest = out > nearest ? out : nearest;
		}
	}

	double const trueScale = StarOrbit_TrueScale(sys);
	double const systemKm = trueScale > 0.0 ? kStarOrbitFit / trueScale : 1.0;

	orbit.nearest = kOrbitNearestRadii * (nearest > 0.0 ? nearest : 1.0);

	// round a selected ship the eye may come as near as the hull's size lets it be seen whole (the limits above are the body's or the middle's: a
	// ship a few hundred metres long was held tens of millions of kilometres away, and could not be seen as more than its icon)
	if (round >= 0 && SkyShips_RadiusKm(round) > 0.0)
	{
		orbit.nearest = kOrbitShipNearestRadii * SkyShips_RadiusKm(round);
	}
	orbit.farthest = kOrbitFarthestSystems * (systemKm > orbitStartKm ? systemKm : orbitStartKm);   // a lone sun's own width is no system: the start view's distance counts too
	orbit.farthest = orbit.farthest > orbit.nearest * 2.0 ? orbit.farthest : orbit.nearest * 2.0;

	double centre[3];

	StarOrbit_WorldWay(round >= 0 ? shipPlace : (on >= 0 ? places[on] : StarSystem::Way { 0.0, 0.0, 0.0 }), centre);

	// THE START VIEW: round the body selected (the middle when none), 45 degrees above, as far as asked or as the whole system needs
	if (!orbitStarted)
	{
		double const nearestNow = orbit.nearest, farthestNow = orbit.farthest;

		orbit = OrbitCameraState();
		orbit.nearest = nearestNow;
		orbit.farthest = farthestNow;
		orbit.up = kOrbitStartUp;
		// THE START DISTANCE (asked 2026-12-14: "the spherical camera defaulting at 45º up far enough to make the furthest planet visible when I open
		// the editor"). A system with a planet: far enough that a ball round the middle holding every orbit fits the view's narrower way, whatever
		// the angle, and a margin more: the lens shows tan = 1 / scale each way of the middle, so a ball of radius R fits from R x sqrt(1 + scale^2).
		// A sun alone (or a pair): the distance asked for (1.3 times the orbit a new planet would take), or the ball's when that is farther
		host::PickCamera lens;
		double const lensScale = (PickGame_Camera(1, 1, &lens) && lens.xScale > 0.1f && lens.xScale < 100.0f && lens.yScale > 0.1f && lens.yScale < 100.0f) ?
			(double)(lens.xScale > lens.yScale ? lens.xScale : lens.yScale) : kOrbitLensAtLeast;
		double const wholeKm = kOrbitStartMargin * systemKm * sqrt(1.0 + lensScale * lensScale);
		bool planets = false;

		for (int k = 0; k < count; k++)
		{
			planets = planets || (sys.bodies[k].used && sys.bodies[k].kind == StarSystem::kPlanet);
		}

		orbit.distance = (!planets && orbitStartKm > wholeKm) ? orbitStartKm : wholeKm;
		orbitStarted = true;
		orbitOn = picked;
		orbitFollows = false;
		orbitAsksAtStart = asks;
		OrbitCamera_Aim(&orbit, centre, false);
	}

	// a grip dragged: the camera stands still (the drag's sums hold the camera of its press); else it follows the body, gliding to a new one
	if (dragHandle == SkyHandle::None)
	{
		int const centred = round >= 0 ? kCentredOnShip + round : on;

		OrbitCamera_Aim(&orbit, centre, centred != orbitCentred);
		orbitCentred = centred;
		orbitOn = picked;
		OrbitCamera_Step(&orbit, zoom, seconds, turn4096, look4096);
	}

	double centreNow[3];

	CameraFromOrbit(camera, centreNow);
	orbitMiddleKm = StarOrbit_FromWorldWay(centreNow);
	return true;
}

bool host::StarProof_ClockKnown()
{
	return reading.read;
}

bool host::StarProof_ClockPlaying()
{
	return clockPlaying != 0;
}

double host::StarProof_ClockSecondsASecond()
{
	return ((clockOwnHoursASecond > 0.0) ? clockOwnHoursASecond : kClockHoursASecond[clockSpeed]) * 3600.0;
}

char const *host::StarProof_ClockPlayAt(double secondsASecond)
{
	// the fastest speed the keys have, 100,000 hours a second, and the slowest, the real pace: a number that is none (not a number, under 1, over that) is refused
	double const most = kClockHoursASecond[kClockSpeeds - 1] * 3600.0;

	if (!(secondsASecond >= 1.0 && secondsASecond <= most))
	{
		_snprintf_s(clockWords, sizeof(clockWords), _TRUNCATE, "AvPx Sky Map: the speed is a number of sim seconds a real second, from 1 (the real pace) to %.0f: nothing changed", most);
		return clockWords;
	}

	char const *const words = StarProof_ClockPlay(true);

	if (!reading.read)
	{
		return words;
	}

	clockOwnHoursASecond = secondsASecond / 3600.0;
	_snprintf_s(clockWords, sizeof(clockWords), _TRUNCATE, "AvPx Sky Map: playing forward at %s (Stop holds it)", StarProof_ClockSpeed().c_str());
	return clockWords;
}

void host::StarProof_Frame(bool onSkyMap)
{
	if (!orbitsShown || !onSkyMap)
	{
		orbitDrives = false;   // the level: drawn round its own middle, with the fly camera
		SkyShips_LineUpEnd(nullptr);   // lining up the rooms ends with Sky Map
		ShowTheLevel();
		ReadTheRecord();   // THE SIM OUTSIDE THE ORBIT VIEW (star_proof_view.h): on every other screen, and on Sky Map's level view, a clock played goes on
		PlayTheClock();
		return;
	}

	ReadTheRecord();
	PlayTheClock();
	LevelView_HideModules(nullptr, 0, true);
	LevelView_HideObjects(nullptr, 0, true);
	hidden = true;

	std::vector<TrackLine> lines;
	std::vector<StarOrbitTriangle> solids;
	std::vector<LevelViewTriangle> triangles;

	marks.clear();
	shownHandles = SkyHandles();
	SkyMapBalls_Off();   // none unless a system is read and drawn below (a level with none shows none)

	// LINING UP THE ROOMS: the home ship's hull and the level's rooms alone (sky_ships_view.h), round the stars
	bool const liningUp = orbitDrives && lineUpCamera && SkyShips_LiningUp();

	if (liningUp)
	{
		SkyMapBalls_EmptySpace();
		SkyShips_LineUpDraw(lineUpMiddle, orbitScale, &lines, &triangles);
	}
	else if (reading.read)
	{
		StarOrbitLook look = BaseLook();
		int64_t const clock = ClockNow();
		// A HANDLE DRAGGED: the system as the drag has made it, at the scales held since the press; else the record's (or the draft)
		bool const dragging = dragHandle != SkyHandle::None;
		StarSystem::System const &drawn = dragging ? dragNow : sys;

		look.heldScales = dragging ? dragScales : nullptr;
		StarOrbit_Draw(drawn, clock, look, &lines, &solids, &marks);

		// the selected body's handles on its orbit (a planet's or a moon's), the dragged one white
		shownHandles = SkyHandle_Of(drawn, clock, look, dragging ? dragBody : StarProof_Selected());
		SkyHandle_Lines(shownHandles, dragHeld, hoverHandle, &lines);

		// the selected body (the one the ground inset looks at, or the draft's own), boxed; HOME, the body the map stands on, in green, with its tick (a
		// draft has none yet)
		for (StarOrbitMark const &mark : marks)
		{
			if (mark.body == StarProof_Selected())
			{
				AddSelectedBox(&lines, mark);
			}

			if (!drawingDraft && mark.body == sys.standsOn && !SkyShips_HomeIsShip())
			{
				AddHomeDiamond(&lines, mark);
				AddHomeTick(&lines, mark, clock);
			}
		}

		// the bodies as little balls with their own look, and the stars round the system (sky_map_balls.h); the plain solids only when the
		// card can't draw the balls
		bool const balls = SkyMapBalls_Frame(drawn, clock, marks);

		SkyShips_Draw(drawn, clock, look, marks, &lines, &triangles);   // the level's ships, on their orbits

		// a ship as the home: the home's diamond round it
		StarOrbitMark homeShip = {};
		std::string homeSaid;

		if (SkyShips_HomeMark(&homeShip, &homeSaid))
		{
			AddHomeDiamond(&lines, homeShip);
		}

		StarOrbitMark shipMark;

		if (SkyShips_SelectedMark(&shipMark))
		{
			AddSelectedBox(&lines, shipMark);
		}

		if (!balls)
		{
			for (StarOrbitTriangle const &solid : solids)
			{
				LevelViewTriangle t;

				memcpy(t.a, solid.a, sizeof(t.a));
				memcpy(t.b, solid.b, sizeof(t.b));
				memcpy(t.c, solid.c, sizeof(t.c));
				t.colour = solid.colour;
				triangles.push_back(t);
			}
		}
	}
	else
	{
		SkyMapBalls_EmptySpace();   // no system yet: the stars and clouds round its middle all the same, never the sky's colour (sky_map_balls.h)
	}

	if (!liningUp)
	{
		AddMiddleCross(&lines);   // the system's middle, on the empty view too
	}

	// the orbit camera's view: each line kept in front of the far plane (above), the eye looking at the world's middle
	double const eyeAway = sqrt(orbitEye[0] * orbitEye[0] + orbitEye[1] * orbitEye[1] + orbitEye[2] * orbitEye[2]);

	if (orbitDrives && eyeAway > 1.0)
	{
		double const ahead[3] = { -orbitEye[0] / eyeAway, -orbitEye[1] / eyeAway, -orbitEye[2] / eyeAway };
		size_t kept = 0;

		for (size_t i = 0; i < lines.size(); i++)
		{
			TrackLine line = lines[i];

			if (StarOrbit_InFrontOfTheEye(&line, orbitEye, ahead, kOrbitLinesMost, kOrbitLinesNearest))
			{
				lines[kept++] = line;
			}
		}

		lines.resize(kept);
	}

	WorldOverlay_Lines(lines.data(), lines.size());
	LevelView_WorldTriangles(triangles.data(), triangles.size());
}

bool host::StarProof_ClickBody(int32_t x, int32_t y, int32_t viewWidth, int32_t viewHeight, bool select, std::string *words)
{
	if (!orbitsShown || !words)
	{
		return false;
	}

	if (SkyShips_LiningUp())
	{
		*words = "Sky Map: lining up the rooms: right-click to turn them a quarter turn; Esc ends";
		return true;
	}

	PickCamera camera;

	if (marks.empty() || !PickGame_Camera(viewWidth, viewHeight, &camera))
	{
		*words = "Sky Map: no body drawn to click; the selection stays";
		return true;
	}

	SkyShips_ShowRings(false);   // a click puts the rings away (a press on a ring is the drag's, not a click)

	// a ship's icon first, as a body (added 2026-12-14): a single click turns the ground view to it, a double click (or the right button's)
	// selects it and the camera goes round it
	int const ship = ShipDrawnAt(camera, (double)x + 0.5, (double)y + 0.5);

	if (ship >= 0)
	{
		if (!select)
		{
			*words = AimShipFromClick(ship);
			return true;
		}

		AimBackForDoubleShip(ship);
		SkyShips_Select(ship);
		shipGoneRound = ship;
		selectAsks++;
		std::string name;
		SkyShips_Record(ship, &name);
		*words = "Sky Map: " + name + " selected: the camera goes round it (a single click turns the ground view to a body)";
		return true;
	}

	// the click's pixel is measured at its middle, as the pick's line is made (pick_ray.h)
	int const taken = BodyDrawnAt(camera, (double)x + 0.5, (double)y + 0.5);

	if (taken < 0)
	{
		*words = "Sky Map: no body there; the selection stays";
		return true;
	}

	// a draft's body: the game's sky has no system yet, so the inset isn't aimed; the draft keeps its own selection
	if (drawingDraft)
	{
		draftPicked = taken;
		draftAsks++;
		*words = "Sky Map: " + std::string(sys.bodies[taken].name, strnlen(sys.bodies[taken].name, sizeof(sys.bodies[taken].name))) +
			" selected (a draft: on the game's sky once a planet is added)";

		for (char &c : *words)
		{
			c = (c == '"') ? '\'' : c;   // a name's double quote would end the harness's quoted status field
		}

		return true;
	}

	// a double click (or the right button's): selected, the ground view kept as it was; a single click: the ground view, at home, turns to it
	if (select)
	{
		AimBackForDouble(taken);
		StarProof_Select(taken);
		*words = "Sky Map: " + std::string(sys.bodies[taken].name, strnlen(sys.bodies[taken].name, sizeof(sys.bodies[taken].name))) +
			" selected: the camera goes round it (a single click turns the ground view to a body)";

		for (char &c : *words)
		{
			c = (c == '"') ? '\'' : c;   // a name's double quote would end the harness's quoted status field
		}

		return true;
	}

	*words = AimFromClick(taken);
	return true;
}

namespace
{
	// The look the frame draws with now (StarProof_Frame's), for a press: the scale, and where the eye is
	host::StarOrbitLook LookNow()
	{
		return BaseLook();
	}

	// The planet or moon whose drawn disc holds (x, y), as a click takes it (StarProof_ClickBody's rule, BodyDrawnAt); -1 for none, or for a star
	int OrbitingBodyAt(host::PickCamera const &camera, double x, double y)
	{
		int const taken = BodyDrawnAt(camera, x, y);
		bool const orbits = taken >= 0 && taken < sys.count && (sys.bodies[taken].kind == StarSystem::kPlanet || sys.bodies[taken].kind == StarSystem::kMoon) &&
			sys.bodies[taken].closest > 0;

		return orbits ? taken : -1;
	}

	// THE GAME'S SKY FOLLOWS A GRIP (added 2026-12-14 for the ball's grips: the place's and the axis's drags move the home's own sky, and the
	// ground inset is that sky, so it follows the drag, not only its release; every grip's since, StarProof_HandlePointer): the system as the drag has made it, put on the game's sky with its clock kept as
	// it was, as star_edit.cpp's Keep puts a kept system on. Given up (Esc), the system before the drag goes back on; let go, the one kept does
	// (the drag's if the reader took it, the one before if it refused it). Put on quietly: a drag does this at every step, and the game's lines
	// for it were a good part of a long session's log; the drag's end writes one line of its own
	bool skyFollowed = false;

	void SkyFollows(StarSystem::System const &system)
	{
		if (!SunLight_SkyBodiesUp())
		{
			return;
		}

		int64_t const clock = SunLight_SystemClockNow();
		bool const held = SunLight_SystemClockHeld();

		{
			SunLight_SystemQuiet const quiet;   // until the block ends, however it ends

			SunLight_SetSystem(&system);
			SunLight_SystemClockSet(clock);
			SunLight_SystemClockHold(held);
		}
		skyFollowed = true;
	}

	void StartTheDrag(host::SkyHandle handle, int body, host::PickCamera const &camera)
	{
		skyFollowed = false;
		host::StarOrbitLook look = LookNow();
		int64_t const clock = ClockNow();

		host::StarOrbit_Scales(sys, look, dragScales);
		look.heldScales = dragScales;
		dragHandle = handle;
		dragHeld = handle;
		hoverHandle = host::SkyHandle::None;
		dragBody = body;
		dragWas = sys;
		dragNow = sys;
		dragChanged = false;
		dragCamera = camera;
		dragHandles = host::SkyHandle_Of(sys, clock, look, body);
		dragWords = host::SkyHandle_Words(sys, clock, body, handle);
	}
}

void host::StarProof_ShowOnTheSky(StarSystem::System const &system)
{
	SkyFollows(system);
}

bool host::StarProof_HandlePress(int32_t x, int32_t y, int32_t viewWidth, int32_t viewHeight, bool twice, std::string *words)
{
	PickCamera camera;

	if (!orbitsShown || !reading.read || dragHandle != SkyHandle::None || !words || !PickGame_Camera(viewWidth, viewHeight, &camera))
	{
		return false;
	}

	double const atX = (double)x + 0.5, atY = (double)y + 0.5;   // the pixel's middle, as a click's

	// a ring of the selected ship (no body is selected then, so no grips are drawn)
	if (SkyShips_RingPress(camera, x, y, words))
	{
		return true;
	}

	SkyHandle grip = SkyHandle_Hit(camera, shownHandles, atX, atY);
	int const selected = StarProof_Selected();

	// THE SELECTED BODY ITSELF, PRESSED CLEARLY NEARER ITS MIDDLE THAN THE GRIP'S (changed 2026-12-12): the body, not the grip. A moon added
	// beside its periapsis's grip (11 pixels apart; a press takes a grip within kSkyHandlePixels, 12) was pressed on its middle, and its periapsis
	// was dragged in its place. Nearer by half a press's reach at least (our choice): a body drawn on its grip (an orbit drawn as small as a
	// point) still gives the grip, so its apoapsis can be pulled out again (SkyHandle_Hit)
	// (not for the place's circles, added 2026-12-14: a press on a circle's drawn line takes it, as the move gizmo's rings take theirs)
	if (grip != SkyHandle::None && grip != SkyHandle::Parallel && grip != SkyHandle::Meridian && selected >= 0 &&
		OrbitingBodyAt(camera, atX, atY) == selected)
	{
		double const toBody = SkyHandle_PixelsFrom(camera, shownHandles, SkyHandle::Body, atX, atY);
		double const toGrip = SkyHandle_PixelsFrom(camera, shownHandles, grip, atX, atY);

		grip = (toBody >= 0.0 && toGrip >= 0.0 && toBody + (double)kSkyHandlePixels / 2.0 <= toGrip) ? SkyHandle::None : grip;
	}

	// a grip of the selected body's orbit first, then a planet or a moon itself (selected as a click selects it, and dragged along its orbit)
	if (grip != SkyHandle::None && selected >= 0)
	{
		StartTheDrag(grip, selected, camera);
		SkyHandle_PressedOn(camera, &dragHandles, grip, atX, atY);   // a circle's drag keeps to the side it was pressed on (sky_map_handles.h)
		*words = "Sky Map: dragging the " + std::string(SkyHandle_Name(grip)) + ": " + dragWords + " (Esc gives it up)";
		return true;
	}

	// a ship's icon over a body is the ship's. The selected one is pressed to drag it along its orbit, as a selected body is (a single
	// press turns the ground view to it too); any other's click goes on
	int const shipHit = ShipDrawnAt(camera, atX, atY);

	if (shipHit >= 0)
	{
		if (shipHit != SkyShips_Selected())
		{
			return false;
		}

		if (!twice)
		{
			*words = AimShipFromClick(shipHit);
		}
		else
		{
			AimBackForDoubleShip(shipHit);
			words->clear();
		}

		return SkyShips_BodyPress(camera, x, y, words);
	}

	int const body = OrbitingBodyAt(camera, atX, atY);

	// a star, nothing, or a planet or a moon that isn't the selected one: the click goes on (StarProof_ClickBody: a single click aims the ground view,
	// a double click selects). Only the selected body itself is pressed to drag it along its orbit; a single press on it turns the ground view to it
	// too, as a click on any body does (a double click's second press doesn't: the first one did)
	if (body < 0 || body != selected)
	{
		return false;
	}

	if (!twice && !drawingDraft)
	{
		*words = AimFromClick(body);
	}
	else if (twice)
	{
		AimBackForDouble(body);
	}

	StartTheDrag(SkyHandle::Body, body, camera);
	return true;
}

bool host::StarProof_HandlePointer(int32_t x, int32_t y, std::string *words)
{
	if (SkyShips_Dragging())
	{
		return SkyShips_Drag(x, y, words);
	}

	if (dragHandle == SkyHandle::None)
	{
		return false;
	}

	SkyHandle holding = dragHandle;
	StarEditDone const made = SkyHandle_Drag(dragWas, ClockNow(), dragBody, dragHandle, dragHandles, dragCamera, x, y, &holding);

	if (made.done)
	{
		dragNow = made.system;
		dragChanged = true;
		dragHeld = holding;
		dragWords = SkyHandle_Words(dragNow, ClockNow(), dragBody, dragHeld);

		// EVERY GRIP'S DRAG MOVES THE SKY AS IT GOES (2026-12-14, his words: "Also I want real time updates as I move the gizmos, any gizmo"):
		// the orbit's grips and the body along its orbit too, not only the ball's
		SkyFollows(dragNow);
	}
	else if (!made.words.empty())
	{
		dragWords = made.words;
	}

	// the status line follows the drag, as the label beside the grip does (it kept the number at the press before: the proof's first run, 2026-12-12)
	if (words)
	{
		*words = "Sky Map: dragging the " + std::string(SkyHandle_Name(dragHeld)) + ": " + dragWords + " (Esc gives it up)";
	}

	return true;
}

void host::StarProof_HandleHover(int32_t x, int32_t y, int32_t viewWidth, int32_t viewHeight)
{
	PickCamera camera;

	hoverHandle = SkyHandle::None;

	if (!orbitsShown || !reading.read || dragHandle != SkyHandle::None || x < 0 || y < 0 || !PickGame_Camera(viewWidth, viewHeight, &camera))
	{
		return;
	}

	hoverHandle = SkyHandle_Hit(camera, shownHandles, (double)x + 0.5, (double)y + 0.5);   // as a press there would take it
}

bool host::StarProof_HandleDragging()
{
	return dragHandle != SkyHandle::None || SkyShips_Dragging();
}

bool host::StarProof_HandleRelease(std::string *words)
{
	if (SkyShips_Dragging())
	{
		return SkyShips_Release(StarEditHostNow(), words);
	}

	if (dragHandle == SkyHandle::None)
	{
		return false;
	}

	SkyHandle const handle = dragHeld;

	dragHandle = SkyHandle::None;

	if (!dragChanged)
	{
		return true;   // only the click that selected it: nothing changed, nothing written
	}

	// KEPT ONCE, as every Sky Map change is (star_edit.h StarEdit_Keep): read again by the game's own reader on its exact bytes, then written into the
	// level (or held as the draft), and the status line says what happened
	StarEditDone done;

	done.done = true;
	done.system = dragNow;
	done.selected = dragBody;
	done.words = "Sky Map: " + std::string(SkyHandle_Name(handle)) + " dragged: " + dragWords;
	StarEdit_Keep(done, StarEditHostNow());
	LogString("sky map: a drag ended: " + done.words);

	if (skyFollowed)
	{
		bool inLevel = false;

		SkyFollows(StarEdit_Current(&inLevel));
		skyFollowed = false;
	}

	if (words)
	{
		*words = done.words;
	}

	return true;
}

bool host::StarProof_HandleEscape(std::string *words)
{
	if (SkyShips_Dragging())
	{
		return SkyShips_Escape(words);
	}

	if (SkyShips_LiningUp())
	{
		SkyShips_LineUpEnd(words);
		return true;
	}

	if (dragHandle == SkyHandle::None && SkyShips_RingsShown())
	{
		SkyShips_ShowRings(false);

		if (words)
		{
			*words = "Sky Map: the rings put away";
		}

		return true;
	}

	if (dragHandle == SkyHandle::None)
	{
		return false;
	}

	dragHandle = SkyHandle::None;

	if (skyFollowed)
	{
		SkyFollows(dragWas);
		skyFollowed = false;
		LogString("sky map: a drag given up: the sky is as it was before it");
	}

	if (words)
	{
		*words = "Sky Map: the drag given up; the orbit is as it was";
	}

	return true;
}

std::string host::StarProof_HandleLabel(int32_t viewWidth, int32_t viewHeight, int *x, int *y)
{
	PickCamera camera;

	if (dragHandle == SkyHandle::None || !x || !y || !PickGame_Camera(viewWidth, viewHeight, &camera))
	{
		return "";
	}

	// beside the dragged grip where this frame drew it (shownHandles: the drag's own body), a little right of it and above
	int32_t at[3];
	double px = 0.0, py = 0.0, ahead = 0.0;

	for (int i = 0; i < 3; i++)
	{
		// a circle's drag is labelled beside the place's grip, the spot it moves (added 2026-12-14)
		bool const circle = dragHandle == SkyHandle::Parallel || dragHandle == SkyHandle::Meridian;
		double const v = shownHandles.at[(int)(circle ? SkyHandle::Place : dragHeld)][i];

		at[i] = (int32_t)(v > 2000000000.0 ? 2000000000.0 : (v < -2000000000.0 ? -2000000000.0 : (v == v ? v : 0.0)));
	}

	if (!shownHandles.shown || !PickRay_Project(camera, at, &px, &py, &ahead) || !(ahead > 0.0) || !(px > -kFarOffTheView && px < kFarOffTheView) ||
		!(py > -kFarOffTheView && py < kFarOffTheView))
	{
		return "";
	}

	// a little right of the grip and above, or moved off the orbit's other grips (changed 2026-12-12; SkyHandle_LabelOffTheGrips: right past
	// them, else as far left of the grip)
	double width = 0.0, height = 0.0;
	double labelX = floor(px) + 16.0;

	LabelSize(dragWords, &width, &height);
	SkyHandle_LabelOffTheGrips(camera, shownHandles, width, height, (double)viewWidth, floor(px) - 16.0, floor(py) - 20.0, &labelX);
	*x = (int)floor(labelX);
	*y = (int)floor(py) - 20;
	return dragWords;
}

// THE GREY MARKS' LABELS (star_proof_view.h; added 2026-12-14). "Pe" beside each orbit's closest-point mark, "Ap" beside its farthest, placed
// as AN and DN are: just right of the mark, moved off the selected orbit's grips (the closest and farthest grips stand on these marks). OUR
// CHOICES: none for an orbit whose two marks are under kApsisLabelLeast pixels apart (moons' orbits seen from far are a dot), and none where it
// would lie on HOME's words, AN, DN or a label already placed; the selected body's orbit is taken first
std::vector<host::StarApsisLabel> host::StarProof_ApsisLabels(int32_t viewWidth, int32_t viewHeight)
{
	double const kApsisLabelLeast = 48.0, kBesideTheMark = 7.0;
	std::vector<StarApsisLabel> said;
	PickCamera camera;

	if (!orbitsShown || !reading.read || marks.empty() || !PickGame_Camera(viewWidth, viewHeight, &camera))
	{
		return said;
	}

	struct Box
	{
		double x, y, width, height;
	};
	std::vector<Box> taken;

	// the words already on the view: HOME's and the nodes'
	{
		int x = 0, y = 0;
		double width = 0.0, height = 0.0;
		std::string const others[3] = { StarProof_HomeLabel(viewWidth, viewHeight, &x, &y), std::string(), std::string() };

		if (!others[0].empty())
		{
			LabelSize(others[0], &width, &height);
			taken.push_back({ (double)x, (double)y, width, height });
		}

		for (bool const descending : { false, true })
		{
			std::string const node = StarProof_NodeLabel(descending, viewWidth, viewHeight, &x, &y);

			if (!node.empty())
			{
				LabelSize(node, &width, &height);
				taken.push_back({ (double)x, (double)y, width, height });
			}
		}
	}

	std::vector<StarOrbitMark const *> order;
	int const selected = StarProof_Selected();

	for (StarOrbitMark const &mark : marks)
	{
		order.insert(mark.body == selected ? order.begin() : order.end(), &mark);
	}

	for (StarOrbitMark const *mark : order)
	{
		double px = 0.0, py = 0.0, pAhead = 0.0, ax = 0.0, ay = 0.0, aAhead = 0.0;

		if (!mark->apses || !PickRay_Project(camera, mark->periapsis, &px, &py, &pAhead) || !PickRay_Project(camera, mark->apoapsis, &ax, &ay, &aAhead) ||
			!(pAhead > 0.0) || !(aAhead > 0.0) || !(hypot(ax - px, ay - py) >= kApsisLabelLeast))
		{
			continue;
		}

		for (bool const farthest : { false, true })
		{
			std::string const words = farthest ? "Ap" : "Pe";
			double const markX = farthest ? ax : px, markY = farthest ? ay : py;
			double width = 0.0, height = 0.0;

			if (!(markX >= 0.0 && markX < (double)viewWidth && markY >= 0.0 && markY < (double)viewHeight))
			{
				continue;
			}

			LabelSize(words, &width, &height);

			double x = ceil(markX + kBesideTheMark);
			double const y = floor(markY - height / 2.0);

			if (shownHandles.shown)
			{
				SkyHandle_LabelOffTheGrips(camera, shownHandles, width, height, (double)viewWidth, floor(markX - kBesideTheMark), y, &x);
			}

			bool met = !(x >= 0.0) || !(y >= 0.0) || x + width > (double)viewWidth || y + height > (double)viewHeight;

			for (size_t i = 0; i < taken.size() && !met; i++)
			{
				met = LabelsMeet(x, y, width, height, taken[i].x, taken[i].y, taken[i].width, taken[i].height);
			}

			if (met)
			{
				continue;
			}

			taken.push_back({ x, y, width, height });
			said.push_back({ mark->body, words, (int)x, (int)y });
		}
	}

	return said;
}

std::string host::StarProof_NodeLabel(bool descending, int32_t viewWidth, int32_t viewHeight, int *x, int *y)
{
	PickCamera camera;
	SkyHandle const node = descending ? SkyHandle::Falling : SkyHandle::Node;
	std::string const words = descending ? "DN" : "AN";
	double width = 0.0, height = 0.0, labelX = 0.0, labelY = 0.0;

	if (!x || !y || !orbitsShown || !reading.read || !shownHandles.shown || (dragHandle != SkyHandle::None && dragHeld == node) ||
		!PickGame_Camera(viewWidth, viewHeight, &camera))
	{
		return "";
	}

	LabelSize(words, &width, &height);

	if (!SkyHandle_NodeLabelAt(camera, shownHandles, node, width, height, (double)viewWidth, &labelX, &labelY) || !(labelX >= 0.0) ||
		!(labelY >= 0.0) || labelX + width > (double)viewWidth || labelY + height > (double)viewHeight)
	{
		return "";   // off the view, or only partly on it
	}

	*x = (int)labelX;
	*y = (int)labelY;
	return words;
}

void host::StarProof_DraftChanged()
{
	draftPicked = -1;
	readOn = LevelIdentity();   // read again at the next frame: the draft, or the record, in its place
	readForNoLevel = false;
}

int host::StarProof_Selected()
{
	// while a ship is selected, no body is (sky_ships_view.h)
	return SkyShips_Selected() >= 0 ? -1 : BodySelected();
}

void host::StarProof_Select(int body)
{
	// the draft's own while one is drawn, and the level's too: a change that ends the draft (its first planet) is drawn from the level's record
	// from the next frame, and the body it made stays selected there
	if (drawingDraft)
	{
		StarProof_SelectInDraft(body);
	}

	skySelected = (body >= 0 && body < StarSystem::kMostBodies) ? body : -1;
	selectAsks++;
	SkyShips_Select(-1);
	shipGoneRound = -1;
}

void host::StarProof_SelectInDraft(int body)
{
	draftPicked = body;
	draftAsks++;
}

void host::StarProof_StateLine(int32_t viewWidth, int32_t viewHeight)
{
	{
		std::string marked;
		PickCamera camera;

		if (orbitsShown && !marks.empty() && PickGame_Camera(viewWidth, viewHeight, &camera))
		{
			for (StarOrbitMark const &mark : marks)
			{
				double px = 0.0, py = 0.0, half = 0.0;

				if (OnTheView(camera, mark, &px, &py, &half))
				{
					marked += (marked.empty() ? "" : "; ") + std::to_string((long long)mark.body) + " " + std::to_string((long long)floor(px)) + " " +
						std::to_string((long long)floor(py)) + " " + std::to_string((long long)floor(half));
				}
			}
		}

		StateLine_Add("starmarks", marked);

		// THE HANDLES (sky_map_handles.h): skyhandles, each grip of the selected body's orbit where this frame drew it ("orbit <name> <x> <y>|...", the
		// view's pixels: the harness's drag-gizmo finds a grip by it); skygrips, how near the nearest two are drawn ("least <pixels>"); skylabelgrips,
		// how many HOME's words, the drag's and the nodes' AN and DN cover ("under <count>"); skydrag, the drag now ("none", or "<handle>: <its number>")
		// only while Sky Map's orbits are what is drawn (hidden): on another screen the ships' last places are still held, but nothing of them is shown
		bool const cameraKnown = hidden && orbitsShown && PickGame_Camera(viewWidth, viewHeight, &camera);

		StateLine_Add("skyhandles", cameraKnown ? SkyHandle_Places(camera, shownHandles) : std::string());
		StateLine_Add("skygrips", cameraKnown ? SkyHandle_LeastApart(camera, shownHandles) : std::string());
		StateLine_Add("skylabelgrips", cameraKnown ? GripsUnderLabels(camera, viewWidth, viewHeight) : std::string());

		// skyapsides: the grey marks' labels as drawn, "<body> <Pe or Ap> <x> <y>" each, the view's pixels (added 2026-12-14)
		{
			std::string apsides;

			for (StarApsisLabel const &apsis : cameraKnown ? StarProof_ApsisLabels(viewWidth, viewHeight) : std::vector<StarApsisLabel>())
			{
				apsides += (apsides.empty() ? "" : "; ") + std::to_string((long long)apsis.body) + " " + apsis.words + " " + std::to_string((long long)apsis.x) +
					" " + std::to_string((long long)apsis.y);
			}

			StateLine_Add("skyapsides", apsides);
		}
		StateLine_Add("skydrag", dragHandle == SkyHandle::None ? std::string("none") : std::string(SkyHandle_Name(dragHeld)) + ": " + dragWords);
		StateLine_Add("skyhover", SkyHandle_Name(hoverHandle));   // added 2026-12-14: the handle under the pointer, "none" for none
		SkyShips_StateLine(cameraKnown ? &camera : nullptr);
	}

	// starselected: the selected body's number (the ground inset's aim, or the draft's own pick), -1 for none
	StateLine_Add("starselected", std::to_string((long long)StarProof_Selected()));

	// skyorbit: the orbit camera ("on <body, -1 the middle> distance <km> up <degrees> around <degrees> nearest <km> farthest <km>"), "off" when
	// the fly camera moves Sky Map's
	{
		char said[200];

		// whole kilometres, and metres' worth of decimals under a thousand (a ship's hull is seen from a few hundred metres)
		char distance[40], nearest[40];

		snprintf(distance, sizeof(distance), orbit.distance < 1000.0 ? "%.3f" : "%.0f", orbit.distance);
		snprintf(nearest, sizeof(nearest), orbit.nearest < 1000.0 ? "%.3f" : "%.0f", orbit.nearest);
		snprintf(said, sizeof(said), "on %d distance %s up %.1f around %.1f nearest %s farthest %.0f", orbitFollows ? orbitOn : -1, distance, orbit.up * 180.0 / 3.14159265358979323846,
		         orbit.around * 180.0 / 3.14159265358979323846, nearest, orbit.farthest);
		StateLine_Add("skyorbit", orbitDrives ? std::string(said) : std::string("off"));
	}

	// skybody: the selected body's orbit as the record holds it now, and its place at the clock ("<n> start <s> mean <m> periapsis <c> apoapsis <f> node
	// <n> tilt <t> axis <a>": angles in hundredths of a degree, distances in thousands of km; the axis tilt added 2026-12-14); "none" for no planet or
	// moon on an orbit
	{
		int const body = StarProof_Selected();
		int32_t const mean = (reading.read && body >= 0 && body < sys.count) ? SkyHandle_MeanAnomaly(sys, ClockNow(), body) : -1;

		if (mean < 0)
		{
			StateLine_Add("skybody", "none");
		}
		else
		{
			StarSystem::Body const &one = sys.bodies[body];

			StateLine_Add("skybody", std::to_string((long long)body) + " start " + std::to_string((long long)one.startAngle) + " mean " + std::to_string((long long)mean) +
				" periapsis " + std::to_string((long long)one.closest) + " apoapsis " + std::to_string((long long)one.farthest) + " node " +
				std::to_string((long long)one.node) + " tilt " + std::to_string((long long)one.tilt) + " axis " + std::to_string((long long)one.axisTilt));
		}
	}

	// skyhome (added 2026-12-14, the hour grip's): where the map stands and its local time ("<body> latitude <l> longitude <g> time <HH:MM>", angles in
	// hundredths of a degree, "time none" when it has no hour: sky_map_handles.h SkyHandle_LocalMinutes); "none" before a system is read or with no home
	if (!reading.read || sys.standsOn < 0 || sys.standsOn >= sys.count)
	{
		StateLine_Add("skyhome", "none");
	}
	else
	{
		int32_t const minutes = SkyHandle_LocalMinutes(sys, ClockNow());
		char time[16] = "none";

		if (minutes >= 0)
		{
			_snprintf_s(time, sizeof(time), _TRUNCATE, "%02d:%02d", (int)(minutes / 60), (int)(minutes % 60));
		}

		StateLine_Add("skyhome", std::to_string((long long)sys.standsOn) + " latitude " + std::to_string((long long)sys.latitude) + " longitude " +
			std::to_string((long long)sys.longitude) + " time " + time);
	}

	if (!orbitsShown)
	{
		StateLine_Add("starproof", "level");
		return;
	}

	if (drawingDraft)
	{
		StateLine_Add("starproof", "draft: " + std::string(sys.name, strnlen(sys.name, sizeof(sys.name))) + ": " + std::to_string((long long)sys.count) + " bodies");
		return;
	}

	if (!hasRecord)
	{
		StateLine_Add("starproof", "none");
		return;
	}

	if (!reading.read)
	{
		StateLine_Add("starproof", std::string("not read: ") + (reading.why ? reading.why : ""));
		return;
	}

	StateLine_Add("starproof", std::string(sys.name, strnlen(sys.name, sizeof(sys.name))) + ": " + std::to_string((long long)sys.count) + " bodies, clock " +
		std::to_string((long long)Hundredths()) + ", home " + std::to_string((long long)sys.standsOn) +
		(SunLight_SystemClockHeld() ? ", held" : ""));
}
