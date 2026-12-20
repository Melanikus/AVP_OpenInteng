// ground_proof_view.cpp: see ground_proof_view.h. Written 2026-12-08 for the AvP port.
//
// THE SKY is the game's own: the level's sun pass (its sky colour, air and haze by the time of day, the sun's disc) and its star system's
// bodies (lightSkyBody), drawn by the game in the frame's last drawing, which is the inset's, lit per pixel. With the level hidden in the
// inset nothing covers them, so the inset draws no sky of its own; it only puts the ground and the horizon in front. The level's own 1999
// clouds (RenderSky) are not a module, so they stay, as a player on that map sees them.
//
// WHAT IS DRAWN, round the inset's own eye, in the level's own units (millimetres; x east, y DOWN, z north: the compass the game's sun
// gives a level, sun_light.h), through the editor's world triangles and lines of the inset alone (slot 1, drawn after the sun's pass, so
// they cover the sky as ground would):
// - THE GROUND: one flat square kGroundHalf each way from under the eye, kEyeHeight below it, one earth colour, unlit;
// - THE HORIZON: a ring at the eye's own height, kRing away all round, so it lies on the true horizon; a tick every 30 degrees standing
//   on it, and the four points' letters, N in red.
//
// AIMING (F6): the sky the sun's pass drew last (SunLight_SystemSkyNow: the same bodies, at the same clock), the next body above the
// horizon, followed every frame. The camera's axes (level_view.h, measured): turn 0 looks along +z (north) and 1024 along -x (west); a
// positive look looks down. So a bearing b (0 north, 90 east) is the turn -b in 4096ths of a turn, and a height h is the look -h, held to
// a quarter turn.

#include "star_system.h"

#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>   // abs
#include <string.h>

#include <string>
#include <utility>
#include <vector>

#include "level_view.h"
#include "pick_game.h"      // PickGame_Camera: the game's own down scale, which the inset's box keeps
#include "pick_ray.h"
#include "sky_map_screen.h"   // SkyMap_MainShowsOrbits: whether the main view under the inset is the level
#include "sky_ships_view.h"   // the level's ships, for the ground view aimed at one (SkyShips_Record)
#include "state_line.h"
#include "track_view.h"
#include "world_overlay.h"
#include "ground_proof_view.h"

// avpx's sun_light.cpp (declared in its sun_light.h, which needs Direct3D's headers first): the sky as last drawn, and a body's name
int SunLight_SystemSkyNow(StarSystem::InTheSky *out, int room, double *hours);
const char *SunLight_SystemBodyName(int body, int *length);
// and where a ship is on the sky now (added 2026-12-14)
bool SunLight_SkyShipNow(const ShipRecord::Ship &ship, double *bearing, double *height, double *distanceKm);
// and which body is the map's sun now (added 2026-12-14)
int SunLight_SystemSunBody();
// and the home ship the sky is drawn from (added 2026-12-14): its name, empty when the sky stands on a body
const char *SunLight_HomeShipName();

namespace
{
	int32_t const kEyeHeight = 1800;          // the eye over the ground: a person's, in millimetres
	int32_t const kGroundHalf = 2000000;      // the ground, 2 km each way from under the eye
	int32_t const kRing = 200000;             // the horizon ring, 200 m away
	int const kRingSegments = 360;            // one a degree
	uint32_t const kGroundColour = 0xFF544A3Fu;
	uint32_t const kRingColour = 0xFFD0D0D0u;
	uint32_t const kNorthColour = 0xFFFF3A30u;
	double const kPi = 3.14159265358979323846;

	struct SkyNow
	{
		StarSystem::InTheSky bodies[StarSystem::kMostBodies];
		int count;
		double hours;
	};

	void ReadTheSky(SkyNow *sky)
	{
		sky->hours = 0.0;
		sky->count = SunLight_SystemSkyNow(sky->bodies, StarSystem::kMostBodies, &sky->hours);
	}

	// A body's name, as the record holds it (hostile), for words on the screen and the status line: a double quote said as a single one, so it
	// can't end the harness's quoted status field
	std::string NameOf(int body)
	{
		int length = 0;
		char const *const name = SunLight_SystemBodyName(body, &length);
		std::string words = (length > 0) ? std::string(name, (size_t)length) : std::string("body ") + std::to_string((long long)body);

		for (char &c : words)
		{
			c = (c == '"') ? '\'' : c;
		}

		return words;
	}

	std::string Degrees(double value)
	{
		char words[32];

		snprintf(words, sizeof(words), "%.1f", (fabs(value) < 0.05) ? 0.0 : value);   // never "-0.0"
		return words;
	}

	// A bearing (0 north, 90 east) as the camera's turn, and a height above the horizon as its look (see the top of this file)
	int TurnFor(double bearing)
	{
		long long const turn = llround(-bearing * 4096.0 / 360.0);

		return (int)(((turn % 4096) + 4096) % 4096);
	}

	int LookFor(double height)
	{
		long long const look = llround(-height * 4096.0 / 360.0);

		return (int)(look > kFlyCameraMostLook ? kFlyCameraMostLook : (look < -kFlyCameraMostLook ? -kFlyCameraMostLook : look));
	}

	void AddLine(std::vector<host::TrackLine> *lines, double const a[3], double const b[3], uint32_t colour)
	{
		host::TrackLine line;

		for (int i = 0; i < 3; i++)
		{
			line.from[i] = (int32_t)llround(a[i]);
			line.to[i] = (int32_t)llround(b[i]);
		}

		line.colour = colour;
		lines->push_back(line);
	}

	// A letter standing on the ring, facing the eye: its strokes in a box 0 to 1 across (to the eye's right) and 0 to 1 up. Facing north
	// (+z), the eye's right is east (+x), as on a map: facing the way (wx, 0, wz), its right is (wz, 0, -wx)
	void AddLetter(std::vector<host::TrackLine> *lines, char letter, double const foot[3], double wx, double wz, double size, uint32_t colour)
	{
		static double const kN[][4] = { { 0, 0, 0, 1 }, { 0, 1, 1, 0 }, { 1, 0, 1, 1 } };
		static double const kE[][4] = { { 1, 0, 0, 0 }, { 0, 0, 0, 1 }, { 0, 1, 1, 1 }, { 0, 0.5, 0.7, 0.5 } };
		static double const kS[][4] = { { 1, 1, 0, 1 }, { 0, 1, 0, 0.5 }, { 0, 0.5, 1, 0.5 }, { 1, 0.5, 1, 0 }, { 1, 0, 0, 0 } };
		static double const kW[][4] = { { 0, 1, 0.25, 0 }, { 0.25, 0, 0.5, 0.6 }, { 0.5, 0.6, 0.75, 0 }, { 0.75, 0, 1, 1 } };
		double const (*strokes)[4] = kW;
		int count = 4;

		if (letter == 'N')
		{
			strokes = kN;
			count = 3;
		}
		else if (letter == 'E')
		{
			strokes = kE;
			count = 4;
		}
		else if (letter == 'S')
		{
			strokes = kS;
			count = 5;
		}
		double const width = size * 0.7;

		for (int s = 0; s < count; s++)
		{
			double a[3], b[3];

			for (int end = 0; end < 2; end++)
			{
				double const u = (strokes[s][end * 2] - 0.5) * width, v = strokes[s][end * 2 + 1] * size;
				double *const at = end ? b : a;

				at[0] = foot[0] + u * wz;
				at[1] = foot[1] - v;          // y is down: up is -y
				at[2] = foot[2] - u * wx;
			}

			AddLine(lines, a, b, colour);
		}
	}

	// THE GROUND AND THE HORIZON round an eye (the camera given): one flat square kGroundHalf each way from under it at the height groundAtY, two triangles each way
	// round so it shows whichever way the view culls them; and the ring at the eye's own height kRing away, a tick every 30 degrees and the four letters, N in red
	void GroundAndHorizon(FlyCamera const &camera, int32_t groundAtY, bool ground, std::vector<LevelViewTriangle> *triangles, std::vector<host::TrackLine> *lines)
	{
		double const eye[3] = { (double)camera.x, (double)camera.y, (double)camera.z };
		int32_t const x0 = camera.x - kGroundHalf, x1 = camera.x + kGroundHalf, z0 = camera.z - kGroundHalf, z1 = camera.z + kGroundHalf;
		int32_t const corners[4][3] = { { x0, groundAtY, z0 }, { x1, groundAtY, z0 }, { x1, groundAtY, z1 }, { x0, groundAtY, z1 } };
		int const faces[4][3] = { { 0, 1, 2 }, { 0, 2, 3 }, { 0, 2, 1 }, { 0, 3, 2 } };

		for (int f = 0; f < (ground ? 4 : 0); f++)   // no ground (a ship as the home): the ring and its letters only
		{
			LevelViewTriangle triangle;

			for (int i = 0; i < 3; i++)
			{
				triangle.a[i] = corners[faces[f][0]][i];
				triangle.b[i] = corners[faces[f][1]][i];
				triangle.c[i] = corners[faces[f][2]][i];
			}

			triangle.colour = kGroundColour;
			triangles->push_back(triangle);
		}

		for (int s = 0; s < kRingSegments; s++)
		{
			double const a0 = 2.0 * kPi * s / kRingSegments, a1 = 2.0 * kPi * (s + 1) / kRingSegments;
			double const p0[3] = { eye[0] + kRing * sin(a0), eye[1], eye[2] + kRing * cos(a0) };
			double const p1[3] = { eye[0] + kRing * sin(a1), eye[1], eye[2] + kRing * cos(a1) };

			AddLine(lines, p0, p1, kRingColour);
		}

		for (int bearing = 0; bearing < 360; bearing += 30)
		{
			double const a = bearing * kPi / 180.0, wx = sin(a), wz = cos(a);
			double const foot[3] = { eye[0] + kRing * wx, eye[1], eye[2] + kRing * wz };
			double const top[3] = { foot[0], foot[1] - kRing * ((bearing % 90 == 0) ? 0.025 : 0.012), foot[2] };

			AddLine(lines, foot, top, bearing == 0 ? kNorthColour : kRingColour);

			if (bearing % 90 == 0)
			{
				char const letter = "NESW"[bearing / 90];
				double const above[3] = { foot[0], foot[1] - kRing * 0.032, foot[2] };

				AddLetter(lines, letter, above, wx, wz, kRing * 0.05, letter == 'N' ? kNorthColour : kRingColour);
			}
		}
	}
}

// SKY MAP'S GROUND INSET (ground_proof_view.h). Added 2026-12-08.
namespace
{
	int const kInsetMargin = 12;            // pixels from the window's right and bottom edges
	double const kInsetWidthShare = 0.34;   // of the window's width, and three quarters of that high
	bool insetShown = true;                 // Shift+F6
	bool insetOnSkyMap = false;             // the last frame was on Sky Map
	unsigned insetAimsAsked = 0;            // GroundInset_AimsAsked: F6's and AimAt's, never the opening one
	int insetAimed = -1;                    // the body it looks at (its number in the system); -1 until there is one: it opens on the sun
	int homeLookWait = 0;                   // frames to go before the new home's look is said (GroundInset_AimAgain); 0 for none asked
	std::string homeLookWords;              // those words, made, until the editor takes them (GroundInset_TakeLookFromHomeWords)
	int insetAimedShip = -1;                // or the ship it looks at (its place among the level's ships), with insetAimed -1; -1 for none
	int insetBox[4] = { 0, 0, 0, 0 };       // x, y, width, height in window pixels
	FlyCamera insetCamera = { 0, -kEyeHeight, 0, 0, 0, 0 };   // its own eye, over its own ground at y 0

	// LOOKING FREE (ground_proof_view.h): aimed at nothing, looking along a bearing (0 north, 90 east) and a height (degrees above the horizon)
	bool insetGround = true;                // GroundInset_SetGround
	bool insetFree = false;
	bool insetFreeAtLastAim = false;        // whether it looked free before the last AimAt (a double click's first click, put back by AimBack)
	double freeBearing = 0.0;
	double freeHeight = 0.0;
	double const kMostFreeHeight = 89.0;    // straight up or down is held off by a degree: the camera's look has its own limit too (LookFor)
	int const kLookDragStart = 4;           // pixels the pointer goes from the press before a drag turns the view (a click stays a click)
	bool lookHeld = false;                  // a left press in the box, held
	bool lookTurning = false;               // and gone far enough to turn the view
	int lookPressX = 0, lookPressY = 0, lookLastX = 0, lookLastY = 0;

	// The camera's turn and look back as a bearing and a height (TurnFor and LookFor the other way round)
	double BearingOfTurn(int turn)
	{
		double const bearing = fmod(-(double)turn * 360.0 / 4096.0, 360.0);

		return (bearing < 0.0) ? bearing + 360.0 : bearing;
	}

	double HeightOfLook(int look)
	{
		return -(double)look * 360.0 / 4096.0;
	}

	// The compass point nearest a bearing, of eight: N, NE, E, SE, S, SW, W, NW
	char const *CompassPoint(double bearing)
	{
		static char const *const kPoints[8] = { "N", "NE", "E", "SE", "S", "SW", "W", "NW" };
		long long const at = llround(bearing / 45.0);

		return kPoints[((at % 8) + 8) % 8];
	}

	// From here it looks free, where the camera looks now: aimed at nothing
	void StartLookingFree()
	{
		if (!insetFree)
		{
			freeBearing = BearingOfTurn(insetCamera.turn);
			freeHeight = HeightOfLook(insetCamera.look);
		}

		insetFree = true;
		insetAimed = -1;
		insetAimedShip = -1;
	}

	std::string FreeWords()
	{
		char words[96];

		snprintf(words, sizeof(words), "bearing %.1f (%s), height %.1f", (fabs(freeBearing) < 0.05) ? 0.0 : freeBearing, CompassPoint(freeBearing),
			(fabs(freeHeight) < 0.05) ? 0.0 : freeHeight);
		return words;
	}

	// the body it opens on: the widest star above the horizon (the sun), else the first body above it, else none
	int OpeningBody(SkyNow const &sky)
	{
		int star = -1, any = -1;

		for (int i = 0; i < sky.count; i++)
		{
			StarSystem::InTheSky const &body = sky.bodies[i];

			if (insetGround && body.height <= 0.0)   // with no ground (a ship as the home) a body under the horizon is on the sky as any other
			{
				continue;
			}

			if (any < 0)
			{
				any = i;
			}

			// a star kind: a star, the black hole that is the sun, or the pulsar (layout 3, star_system.h)
			bool const starKind = body.kind == StarSystem::kStar || body.kind == StarSystem::kBlackHole || body.kind == StarSystem::kPulsar;

			if (starKind && (star < 0 || body.width > sky.bodies[star].width))
			{
				star = i;
			}
		}

		return (star >= 0) ? sky.bodies[star].body : (any >= 0) ? sky.bodies[any].body : -1;
	}

	// What the status line says of the ground view after a new home was set, true to the sky as it is drawn then (added 2026-12-20: it said "at its sun" while the sun
	// was under the horizon and the small screen read "aimed at nothing yet"): at its sun when a star is above the horizon, at the body it opens on when only a planet or moon
	// is, and plainly that the sun is under the horizon when nothing is
	std::string LookFromHomeWords(SkyNow const &sky)
	{
		int const body = OpeningBody(sky);

		if (body < 0)
		{
			return sky.count > 0 ? "the ground view looks from there; its sun is under the horizon"   // short: the status line is cut at the window's edge
			                     : "the ground view looks from there; no star system sky yet";
		}

		for (int i = 0; i < sky.count; i++)
		{
			if (sky.bodies[i].body == body)
			{
				bool const starKind = sky.bodies[i].kind == StarSystem::kStar || sky.bodies[i].kind == StarSystem::kBlackHole || sky.bodies[i].kind == StarSystem::kPulsar;

				return std::string("the ground view looks from there, at ") + (starKind ? "its sun" : NameOf(body));
			}
		}

		return "the ground view looks from there";
	}

	// THE BODY THE INSET'S EYE LOOKS AT (2026-12-14, his report: "Moving the map's orientation in the planet worked first time and then it stopped
	// updating", and "I have the planet "noon" aligned to sun at equator and it's not updating"): the aimed one while it is on the sky;
	// else the opening one, the sun. The home, the body the map stands on, is never on its own sky, so an aim at it (selecting it did that
	// then) left the eye where it last looked, and the sun moved out of the box as the place was dragged, though the sky followed every drag.
	// Now the eye follows the sun then, straight up at noon on the equator (our choice, until a click aims it elsewhere); the aim is kept
	int LookedAt(SkyNow const &sky)
	{
		for (int i = 0; i < sky.count; i++)
		{
			if (sky.bodies[i].body == insetAimed)
			{
				return insetAimed;
			}
		}

		return OpeningBody(sky);
	}

	// Where the aimed ship is on the game's sky now (SunLight_SkyShipNow), and its name: false with none aimed, or one the sky can't place
	bool AimedShipOnSky(double *bearing, double *height, std::string *name)
	{
		std::string said;
		ShipRecord::Ship const *const ship = (insetAimedShip >= 0) ? host::SkyShips_Record(insetAimedShip, &said) : nullptr;
		double distanceKm = 0.0;

		if (!ship || !SunLight_SkyShipNow(*ship, bearing, height, &distanceKm))
		{
			return false;
		}

		if (name)
		{
			*name = said;
		}

		return true;
	}

	void LetTheInsetGo()
	{
		LevelView_InsetHidesTheLevel(false);
		LevelView_InsetTriangles(nullptr, 0);
		host::WorldOverlay_InsetLines(nullptr, 0);
	}
}

void host::GroundInset_Frame(bool onSkyMap, int windowWidth, int windowHeight)
{
	StateLine_Add("homelookwait", std::to_string((long long)homeLookWait));   // frames to go before a new home's look is said; 0 when none is asked (a scenario checks a request does not outlive its screen)

	bool const wasOn = insetOnSkyMap && insetShown;

	insetOnSkyMap = onSkyMap;

	if (!onSkyMap || !insetShown)
	{
		// the plot's preview set its own inset (or none) this frame before this was called: nothing of this one's is left for it
		homeLookWait = 0;   // a request for the home's words can't outlive the screen or the inset (it counted down only while the inset was drawn)
		homeLookWords.clear();
		if (wasOn)
		{
			LetTheInsetGo();
		}

		return;
	}

	// the box: the bottom right corner of the window, a third of its width, three quarters of that high
	int const width = (int)(windowWidth * kInsetWidthShare), height = width * 3 / 4;

	insetBox[0] = windowWidth - width - kInsetMargin;
	insetBox[1] = windowHeight - height - kInsetMargin;
	insetBox[2] = width;
	insetBox[3] = height;

	// aimed: at the sun to begin with, then at the body asked for, kept on it as it moves (the game's own sky, as the sun's pass placed it last)
	SkyNow sky;

	ReadTheSky(&sky);

	if (homeLookWait > 0 && --homeLookWait == 0)
	{
		homeLookWords = LookFromHomeWords(sky);
	}

	if (insetAimed < 0 && insetAimedShip < 0 && !insetFree)
	{
		insetAimed = OpeningBody(sky);
	}

	double shipBearing = 0.0, shipHeight = 0.0;

	if (insetFree)
	{
		// looking free: where the drags turned it (ground_proof_view.h, LOOKING FREE)
		insetCamera.turn = TurnFor(freeBearing);
		insetCamera.look = LookFor(freeHeight);
	}
	else if (AimedShipOnSky(&shipBearing, &shipHeight, nullptr))
	{
		// a ship: where the game's sky draws it now (GroundInset_AimAtShip)
		insetCamera.turn = TurnFor(shipBearing);
		insetCamera.look = LookFor(shipHeight);
	}
	else
	{
		int const looked = LookedAt(sky);   // the sun while the home is selected (LookedAt)

		for (int i = 0; i < sky.count; i++)
		{
			if (sky.bodies[i].body == looked)
			{
				insetCamera.turn = TurnFor(sky.bodies[i].bearing);
				insetCamera.look = LookFor(sky.bodies[i].height);
				break;
			}
		}
	}

	FlyCamera_Hold(&insetCamera);

	std::vector<LevelViewTriangle> triangles;
	std::vector<TrackLine> lines;

	GroundAndHorizon(insetCamera, 0, insetGround, &triangles, &lines);
	LevelView_Inset(true, insetCamera, insetBox[0], insetBox[1], insetBox[2], insetBox[3]);
	LevelView_InsetHidesTheLevel(true);
	LevelView_InsetTriangles(triangles.data(), triangles.size());
	WorldOverlay_InsetLines(lines.data(), lines.size());
}

bool host::GroundInset_Shown()
{
	return insetOnSkyMap && insetShown;
}

char const *host::GroundInset_AimNext()
{
	SkyNow sky;

	ReadTheSky(&sky);

	// what F6 steps through (added 2026-12-14: the ships too): the bodies above the horizon in the sky's order, then the level's ships above
	// it (with no ground, a ship as the home, all of them: there is no horizon to hide one); each a ship or not, and its number. The next after the one aimed at, or the first
	std::vector<std::pair<bool, int> > above;
	int aimedAt = -1;

	for (int i = 0; i < sky.count; i++)
	{
		if (!insetGround || sky.bodies[i].height > 0.0)   // with no ground (a ship as the home) every body is in sight
		{
			aimedAt = (insetAimedShip < 0 && sky.bodies[i].body == insetAimed) ? (int)above.size() : aimedAt;
			above.push_back(std::make_pair(false, sky.bodies[i].body));
		}
	}

	int const ships = (sky.count > 0) ? SkyShips_Count() : 0;

	for (int ship = 0; ship < ships; ship++)
	{
		ShipRecord::Ship const *const record = SkyShips_Record(ship, nullptr);
		double bearing = 0.0, height = 0.0, distanceKm = 0.0;

		if (record && SunLight_SkyShipNow(*record, &bearing, &height, &distanceKm) && (!insetGround || height > 0.0))
		{
			aimedAt = (ship == insetAimedShip) ? (int)above.size() : aimedAt;
			above.push_back(std::make_pair(true, ship));
		}
	}

	if (above.empty())
	{
		return (sky.count > 0) ? (insetGround ? "The ground inset: no body is above the horizon now" : "The ground inset: no body in sight") : "The ground inset: no star system's sky yet";
	}

	std::pair<bool, int> const pick = above[(aimedAt >= 0) ? ((size_t)aimedAt + 1) % above.size() : 0];

	insetAimed = pick.first ? -1 : pick.second;
	insetAimedShip = pick.first ? pick.second : -1;
	insetFree = false;
	insetAimsAsked++;
	insetShown = true;
	if (!insetGround)
	{
		return pick.first ? "The ground inset: aimed at the next ship, and following it" : "The ground inset: aimed at the next body, and following it";
	}

	return pick.first ? "The ground inset: aimed at the next ship above the horizon, and following it"
	                  : "The ground inset: aimed at the next body above the horizon, and following it";
}

int host::GroundInset_Aimed()
{
	return insetAimed;
}

unsigned host::GroundInset_AimsAsked()
{
	return insetAimsAsked;
}

std::string host::GroundInset_AimAt(int body)
{
	if (body < 0 || body >= StarSystem::kMostBodies)
	{
		return "Sky Map: that isn't a body of this system";
	}

	insetAimed = body;
	insetAimedShip = -1;
	insetFreeAtLastAim = insetFree;
	insetFree = false;
	insetAimsAsked++;
	insetShown = true;

	SkyNow sky;

	ReadTheSky(&sky);

	for (int i = 0; i < sky.count; i++)
	{
		if (sky.bodies[i].body == body)
		{
			return NameOf(body) + (sky.bodies[i].height > 0.0 ? ": the ground view, from where the map stands, looks at it and follows it"
			                                                   : ": below the horizon now, so the ground view, from where the map stands, looks down toward it");
		}
	}

	int const sun = OpeningBody(sky);   // what the eye looks at instead (LookedAt)

	return NameOf(body) + ": the map stands on it, so the ground view looks at " + (sun >= 0 ? NameOf(sun) : std::string("nothing above the horizon"));
}

void host::GroundInset_AskLookFromHomeWords()
{
	homeLookWait = 3;   // frames: the sky read is the last draw's, so the words are made once the new home has been drawn
	homeLookWords.clear();
}

void host::GroundInset_AimAgain()
{
	insetAimed = -1;   // the next frame's opening body (OpeningBody), from the new home's sky
	insetAimedShip = -1;
	insetFree = false;
}

bool host::GroundInset_TakeLookFromHomeWords(std::string *words)
{
	if (homeLookWords.empty())
	{
		return false;
	}

	*words = homeLookWords;
	homeLookWords.clear();
	return true;
}

void host::GroundInset_AimBack(int body)
{
	insetAimed = (body >= 0 && body < StarSystem::kMostBodies) ? body : -1;
	insetAimedShip = -1;
	insetFree = insetAimed < 0 && insetFreeAtLastAim;   // it looked free before the click: it looks free again, where it looked
}

std::string host::GroundInset_AimAtShip(int ship)
{
	std::string name;

	if (!SkyShips_Record(ship, &name))
	{
		return "Sky Map: that isn't one of the level's ships";
	}

	insetAimed = -1;
	insetAimedShip = ship;
	insetFreeAtLastAim = insetFree;
	insetFree = false;
	insetAimsAsked++;
	insetShown = true;

	double bearing = 0.0, height = 0.0;

	if (!AimedShipOnSky(&bearing, &height, nullptr))
	{
		return name + ": the sky can't place it now, so the ground view looks at the sun";
	}

	return name + (height > 0.0 ? ": the ground view, from where the map stands, looks at it and follows it"
	                            : ": below the horizon now, so the ground view, from where the map stands, looks down toward it");
}

int host::GroundInset_AimedShip()
{
	return insetAimedShip;
}

char const *host::GroundInset_LookFree()
{
	if (!GroundInset_Shown())
	{
		return nullptr;
	}

	StartLookingFree();
	return "The ground inset: aimed at nothing; drag in it to look round (a click on a body, or F6, aims it again)";
}

bool host::GroundInset_LookingFree()
{
	return insetFree;
}

void host::GroundInset_SetGround(bool on)
{
	insetGround = on;
}

bool host::GroundInset_GroundOn()
{
	return insetGround;
}

bool host::GroundInset_LookPress(int x, int y)
{
	lookHeld = GroundInset_Holds(x, y);
	lookTurning = false;
	lookPressX = lookLastX = x;
	lookPressY = lookLastY = y;
	return lookHeld;
}

bool host::GroundInset_LookHeld()
{
	return lookHeld;
}

std::string host::GroundInset_LookPointer(int x, int y, int viewWidth, int viewHeight)
{
	PickCamera camera;

	if (!lookHeld || !GroundInset_Shown() || insetBox[3] <= 0 || !PickGame_Camera(viewWidth, viewHeight, &camera) || !(camera.yScale > 0.0f))
	{
		return std::string();
	}

	if (!lookTurning && abs(x - lookPressX) < kLookDragStart && abs(y - lookPressY) < kLookDragStart)
	{
		return std::string();
	}

	if (!lookTurning)
	{
		lookTurning = true;
		lookLastX = lookPressX;
		lookLastY = lookPressY;
		StartLookingFree();
	}

	// a pixel is as many degrees as the box shows from top to bottom over its height (its projection: the edge is where tan(angle) * yScale is 1), and
	// as many across (a degree is as wide as it is tall there)
	double const degreesAPixel = 2.0 * atan(1.0 / (double)camera.yScale) * 180.0 / kPi / (double)insetBox[3];

	freeBearing = fmod(freeBearing + (double)(x - lookLastX) * degreesAPixel, 360.0);
	freeBearing = (freeBearing < 0.0) ? freeBearing + 360.0 : freeBearing;
	freeHeight -= (double)(y - lookLastY) * degreesAPixel;   // the window's y goes down: a drag up looks higher
	freeHeight = (freeHeight > kMostFreeHeight) ? kMostFreeHeight : (freeHeight < -kMostFreeHeight) ? -kMostFreeHeight : freeHeight;
	lookLastX = x;
	lookLastY = y;
	return "The ground inset: looking " + FreeWords();
}

void host::GroundInset_LookRelease()
{
	lookHeld = false;
	lookTurning = false;
}

namespace
{
	int const kInsetClickSlack = 8;           // pixels round a body's disc that a click in the inset still takes it
	double const kInsetFarOff = 1000000.0;    // a body put farther than this off the inset (in pixels) is taken as not on it

	// Where a body of the sky is on the inset, in window pixels, and half its width there: false when it is under the horizon (the ground is in front
	// of it), behind the inset's camera, or far off it. yScale: the game's down scale (PickCamera yScale)
	bool OnTheInset(StarSystem::InTheSky const &body, double yScale, double *x, double *y, double *half)
	{
		if ((insetGround && !(body.height > 0.0)) || insetBox[2] <= 0 || insetBox[3] <= 0 || !(yScale > 0.0))
		{
			return false;
		}

		double const length = sqrt((double)body.way[0] * body.way[0] + (double)body.way[1] * body.way[1] + (double)body.way[2] * body.way[2]);

		if (!(length > 0.0))
		{
			return false;
		}

		double const d[3] = { body.way[0] / length, body.way[1] / length, body.way[2] / length };

		// the inset camera's axes (the top of this file): turn 0 looks along +z (north), 1024 along -x (west); a positive look looks down (+y)
		double const turn = (double)insetCamera.turn * 2.0 * kPi / 4096.0, look = (double)insetCamera.look * 2.0 * kPi / 4096.0;
		double const forward[3] = { -sin(turn) * cos(look), sin(look), cos(turn) * cos(look) };
		double const right[3] = { cos(turn), 0.0, sin(turn) };
		double const down[3] = { forward[1] * right[2] - forward[2] * right[1], forward[2] * right[0] - forward[0] * right[2], forward[0] * right[1] - forward[1] * right[0] };
		double const ahead = d[0] * forward[0] + d[1] * forward[1] + d[2] * forward[2];

		if (!(ahead > 0.001))
		{
			return false;
		}

		// the box's projection: across scaled by the down scale over the box's width to height (d3d_render.cpp's box), so a degree is as wide as it is tall
		double const xScale = yScale * (double)insetBox[3] / (double)insetBox[2];
		double const across = (d[0] * right[0] + d[1] * right[1] + d[2] * right[2]) / ahead * xScale;
		double const below = (d[0] * down[0] + d[1] * down[1] + d[2] * down[2]) / ahead * yScale;

		*x = (double)insetBox[0] + (across + 1.0) * 0.5 * (double)insetBox[2];
		*y = (double)insetBox[1] + (below + 1.0) * 0.5 * (double)insetBox[3];

		// a number that isn't one fails both tests
		if (!(*x > -kInsetFarOff && *x < kInsetFarOff) || !(*y > -kInsetFarOff && *y < kInsetFarOff))
		{
			return false;
		}

		double const halfAngle = (body.width > 0.0 && body.width < 180.0) ? body.width * 0.5 * kPi / 180.0 : 0.0;
		double const onScreen = tan(halfAngle) / ahead * yScale * 0.5 * (double)insetBox[3];

		*half = (onScreen >= 0.0) ? (onScreen < (double)insetBox[2] ? onScreen : (double)insetBox[2]) : 0.0;
		return true;
	}

	bool InTheBox(double x, double y)
	{
		return x >= (double)insetBox[0] && x < (double)(insetBox[0] + insetBox[2]) && y >= (double)insetBox[1] && y < (double)(insetBox[1] + insetBox[3]);
	}
}

std::string host::GroundInset_Click(int x, int y, int viewWidth, int viewHeight)
{
	PickCamera camera;
	SkyNow sky;

	if (!GroundInset_Holds(x, y) || !PickGame_Camera(viewWidth, viewHeight, &camera))
	{
		return "Sky Map: the ground view can't be clicked now; the selection stays";
	}

	ReadTheSky(&sky);

	double const clickX = (double)x + 0.5, clickY = (double)y + 0.5;
	int taken = -1;
	double best = 0.0;

	for (int i = 0; i < sky.count; i++)
	{
		double px = 0.0, py = 0.0, half = 0.0;

		if (!OnTheInset(sky.bodies[i], (double)camera.yScale, &px, &py, &half) || !InTheBox(px, py))
		{
			continue;
		}

		double const off = sqrt((px - clickX) * (px - clickX) + (py - clickY) * (py - clickY));

		if (off <= half + (double)kInsetClickSlack && (taken < 0 || off < best))
		{
			taken = sky.bodies[i].body;
			best = off;
		}
	}

	if (taken < 0)
	{
		return "Sky Map: no body there in the ground view; the selection stays";
	}

	return GroundInset_AimAt(taken);
}

void host::GroundInset_MarksStateLine(int viewWidth, int viewHeight)
{
	std::string marked;
	PickCamera camera;
	SkyNow sky;

	if (GroundInset_Shown() && PickGame_Camera(viewWidth, viewHeight, &camera))
	{
		ReadTheSky(&sky);

		for (int i = 0; i < sky.count; i++)
		{
			double px = 0.0, py = 0.0, half = 0.0;

			if (OnTheInset(sky.bodies[i], (double)camera.yScale, &px, &py, &half))
			{
				marked += (marked.empty() ? "" : "; ") + std::to_string((long long)sky.bodies[i].body) + " " + std::to_string((long long)floor(px)) + " " +
					std::to_string((long long)floor(py)) + " " + std::to_string((long long)floor(half));
			}
		}
	}

	StateLine_Add("insetmarks", marked);
}

bool host::GroundInset_Holds(int x, int y)
{
	return GroundInset_Shown() && insetBox[2] > 0 && x >= insetBox[0] && x < insetBox[0] + insetBox[2] && y >= insetBox[1] && y < insetBox[1] + insetBox[3];
}

char const *host::GroundInset_Toggle()
{
	insetShown = !insetShown;

	if (!insetShown)
	{
		LetTheInsetGo();
	}

	return insetShown ? "The ground inset: shown" : "The ground inset: hidden (Shift+F6 shows it again)";
}

std::vector<std::string> host::GroundInset_Lines(int *x, int *y)
{
	std::vector<std::string> said;

	if (!GroundInset_Shown())
	{
		return said;
	}

	SkyNow sky;

	ReadTheSky(&sky);

	// short lines: they stand over the box, which is a third of the window wide, and a longer one would run off the window's edge
	std::string aimed = (insetAimed < 0) ? "aimed at nothing yet" : NameOf(insetAimed) + ": the map stands on it", where;
	int const looked = insetFree ? -1 : LookedAt(sky);

	if (insetFree)
	{
		aimed = "aimed at nothing (Esc): drag to look round";
		where = FreeWords();
	}

	for (int i = 0; i < sky.count; i++)
	{
		if (sky.bodies[i].body == looked)
		{
			aimed = (looked == insetAimed) ? NameOf(insetAimed) : aimed;
			where = std::string(looked == insetAimed ? "" : NameOf(looked) + ": ") + "bearing " + Degrees(sky.bodies[i].bearing) + ", height " +
				Degrees(sky.bodies[i].height);
		}
	}

	double shipBearing = 0.0, shipHeight = 0.0;
	std::string shipName;

	if (!insetFree && AimedShipOnSky(&shipBearing, &shipHeight, &shipName))
	{
		aimed = "the ship " + shipName;
		where = "bearing " + Degrees(shipBearing) + ", height " + Degrees(shipHeight);
	}

	said.push_back("FROM THE GROUND, hour " + Degrees(sky.hours));
	said.push_back(aimed);

	if (!where.empty())
	{
		said.push_back(where);
	}

	said.push_back(insetFree ? "Click a body, or F6: aim.  Shift+F6: hide." : "Click a body, or F6: the next.  Esc, drag: look round.  Shift+F6: hide.");

	// over the level (W), the level is drawn before the inset, so the frame's one sun pass is the inset's: said, so the unlit level is no surprise
	if (!SkyMap_MainShowsOrbits())
	{
		said.push_back("The level is unlit while this is up.");
	}

	if (x)
	{
		*x = insetBox[0];
	}

	if (y)
	{
		*y = insetBox[1] - 0x10 * (int)said.size() - 4;
	}

	return said;
}

void host::GroundInset_StateLine()
{
	StateLine_Add("insetground", insetGround ? "on" : "off");
	StateLine_Add("gamesun", (SunLight_SystemSunBody() >= 0) ? NameOf(SunLight_SystemSunBody()) : std::string("none"));   // the body the game takes for the map's sun

	// THE HOME SHIP THE GAME'S SKY DRAWS FROM (added 2026-12-14, the from-scratch scene): a ship set as the home on Sky Map must reach the game's sky
	// at once, not at the next time the level is loaded; "none" while the sky stands on a body
	std::string const homeShip = SunLight_HomeShipName();

	StateLine_Add("gameshiphome", homeShip.empty() ? std::string("none") : homeShip);

	if (!insetOnSkyMap)
	{
		StateLine_Add("groundinset", "off");
		return;
	}

	if (!insetShown)
	{
		StateLine_Add("groundinset", "hidden");
		return;
	}

	SkyNow sky;

	ReadTheSky(&sky);

	std::string aimed = "nothing yet";

	if (insetFree)
	{
		char words[64];

		snprintf(words, sizeof(words), "%.1f %.1f %s", (fabs(freeBearing) < 0.05) ? 0.0 : freeBearing, (fabs(freeHeight) < 0.05) ? 0.0 : freeHeight,
			CompassPoint(freeBearing));
		StateLine_Add("groundinset", "on, box " + std::to_string((long long)insetBox[0]) + " " + std::to_string((long long)insetBox[1]) + " " +
			std::to_string((long long)insetBox[2]) + " " + std::to_string((long long)insetBox[3]) + ", free " + words + ", hour " + Degrees(sky.hours));
		return;
	}

	double shipBearing = 0.0, shipHeight = 0.0;
	std::string shipName;
	bool const onShip = AimedShipOnSky(&shipBearing, &shipHeight, &shipName);

	if (onShip)
	{
		aimed = "SHIP " + shipName + " " + Degrees(shipBearing) + " " + Degrees(shipHeight);
	}

	for (int i = 0; i < sky.count && !onShip; i++)
	{
		if (sky.bodies[i].body == LookedAt(sky))
		{
			aimed = NameOf(sky.bodies[i].body) + " " + Degrees(sky.bodies[i].bearing) + " " + Degrees(sky.bodies[i].height) +
				(sky.bodies[i].body == insetAimed || insetAimed < 0 ? std::string() : ", the map stands on " + NameOf(insetAimed));
		}
	}

	StateLine_Add("groundinset", "on, box " + std::to_string((long long)insetBox[0]) + " " + std::to_string((long long)insetBox[1]) + " " +
		std::to_string((long long)insetBox[2]) + " " + std::to_string((long long)insetBox[3]) + ", aimed " + aimed + ", hour " + Degrees(sky.hours));
}
