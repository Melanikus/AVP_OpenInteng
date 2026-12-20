// sky_map_balls.cpp: see sky_map_balls.h. Written 2026-12-08 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt,
// "AVP_OpenInteng's own code".

#include "sky_map_balls.h"

#include <math.h>
#include <stdio.h>
#include <string.h>
#include <windows.h>

#include <string>
#include <vector>

#include "editor_shared.h"   // theGameFolder: the game's folder, where its planet pictures are
#include "planet_picture_file.h"   // the game's own planet picture file: where it is, its checks (PlanetPicture_CheckSize, PlanetPicture_Check)
#include "planet_picture.h"   // THE SECOND FOLDER's words, kAvPxPicturesEditorsOwn: a picture read from the editor's own copy
#include "renderer.h"   // R_SetEditorBalls, R_SetEditorStarGlobe, R_EditorSkyMapDrawable (avpx avpx/renderer/shared/editor_sky_map.h)
#include "state_line.h"
#include "star_air.h"    // StarAir_WindOf: a planet's or a moon's wind, which turns its clouds (held only while the editor runs, not saved in the level; 2026-12-14)
#include "star_edit.h"   // StarEdit_PictureOf: the picture a planet or a moon wears (its record's name, else its type's)
#include "star_picture_nearest.h"   // a planet's or a moon's picture when it has none: its nearest type's, as the game's sky picks it
#include "sun_light.h"  // SunLight_PulsarTurnedOf and SunSums::JetWay: each pulsar the sky draws, and the way its beams point; SunLight_IsHole,
                        // SunLight_Now and the black hole's numbers (SunSums::HoleTurnedAt, kHoleTilt, kHoleNightBrighter)

namespace
{
	// SKY MAP'S PICTURES (added 2026-12-12 for AVP_OpenInteng, a proof): a planet or a moon of one of Edit's
	// types wears that type's picture, wrapped round its ball (avpx editorBall.psh, A PICTURE WRAPPED ROUND IT), turning with its spin; one
	// of no type (its numbers typed) keeps its colour. The pictures are THE GAME'S OWN FILES (since 2026-12-14; before, the editor's own
	// folder planet-wraps): graphics/AvPx/planets/<name>.dds in the game's folder, read with the game's own checks (planet_picture_file.h),
	// so the editor and the game wear one set of pictures. These first, read at once (picture numbers: the planets' 0 to 4, the moons' 5 to
	// 8, the clouds after them); any other by name when first worn (WrapNumberOf): a look's, or a body's record picture name only once the
	// game's own PictureNameIsGood has passed it (1 to 31 of a-z, 0-9 and -, so never a path of its own)
	char const *const kPlanetWraps[] = { "p1", "p2", "p3", "p4", "p5" };
	char const *const kMoonWraps[] = { "m1", "m2", "m3", "m4" };
	// ITS CLOUDS (added 2026-12-14, a proof; avpx skyBodyLook.fxh, THE AIR SEEN FROM SPACE): a planet or a moon with an air wears clouds from a
	// picture laid out as its own (how cloudy each place is, in its red; DXT5 keeps the red), in the same folder, after the planets' and moons'
	// pictures. OURS
	// (2026-12-14): one picture for every air, until he says otherwise; the one is c1 (overcast), his pick that day. c4 (wispy) is read too,
	// for the look to be tried. Picture numbers 9 and 10
	char const *const kCloudWraps[] = { "c1", "c4" };
	int const kCloudWrapCount = (int)(sizeof(kCloudWraps) / sizeof(kCloudWraps[0]));
	int const kCloudWrapWorn = 0;   // c1 (chosen 2026-12-14, relayed that day: "I liked c1-overcast-thick.png")
	int const kPlanetWrapCount = (int)(sizeof(kPlanetWraps) / sizeof(kPlanetWraps[0]));
	int const kMoonWrapCount = (int)(sizeof(kMoonWraps) / sizeof(kMoonWraps[0]));

	bool wrapsTried = false;   // read once, the first time Sky Map draws its balls
	std::wstring wrapsFolder;  // the game's folder, where its planet pictures are (ReadTheWraps; "" when it isn't known)
	std::wstring wrapsOwnFolder;   // the editor's own program's folder, with its closing \ (ReadTheWraps; "" when Windows can't give it)
	std::string wrapsSaid;     // the state line's skywraps: each picture read, or left out and why

	// ONE PICTURE FILE, CHECKED BEFORE IT IS USED (Tao 3: a file in a folder anyone can write is hostile), with the game's own checks
	// (planet_picture_file.h), as the game reads it (planet_picture.cpp): its size before a byte of it is read (2,796,368 bytes at most), then
	// the whole file: "DDS ", its heading, DXT5, a power of 2 from 4 to 2048 across and twice as wide as high, every smaller copy, and exactly
	// as long as its heading says. One that fails is left out; the words say why, the game's own. WHICH FILE is the game's own sum too
	// (PlanetPicture_FileName): only a picture the game ships (star_picture_nearest.h kShippedNames), its path made from the game's own copy
	// of the name, never from these bytes. WHICH FOLDER is the game's rule (avpx planet_picture.h, THE SECOND FOLDER): the game's folder's copy
	// when it's there, else the editor's own, in graphics\AvPx beside the program (the editor's zip carries one), said after its size
	std::string ReadOneWrap(std::wstring const &gameFolder, char const *name, int number)
	{
		std::string const said = std::string(name);
		size_t const nameLength = strlen(name);
		unsigned char field[StarSystem::kPictureNameBytes] = {};   // the name as a record holds it: its letters, then 0s
		std::string below;

		if (nameLength == 0 || nameLength >= sizeof(field))
		{
			return said + " left out: not one of the pictures the game ships";
		}

		memcpy(field, name, nameLength);

		if (!PlanetPicture_FileName(field, &below))
		{
			return said + " left out: not one of the pictures the game ships";
		}

		std::wstring belowWide;

		for (char const one : below)
		{
			belowWide += (one == '/') ? L'\\' : (wchar_t)(unsigned char)one;
		}

		std::wstring file = gameFolder + belowWide;
		bool editorsOwn = false;

		if (GetFileAttributesW(file.c_str()) == INVALID_FILE_ATTRIBUTES && !wrapsOwnFolder.empty())
		{
			std::wstring const own = wrapsOwnFolder + belowWide;

			if (GetFileAttributesW(own.c_str()) != INVALID_FILE_ATTRIBUTES)
			{
				file = own;
				editorsOwn = true;
			}
		}

		FILE *in = nullptr;

		if (_wfopen_s(&in, file.c_str(), L"rb") != 0 || !in)
		{
			return said + " left out: no file";
		}

		long long size = -1;

		if (_fseeki64(in, 0, SEEK_END) == 0)
		{
			size = _ftelli64(in);
		}

		char const *why = (size < 0 || _fseeki64(in, 0, SEEK_SET) != 0) ? "its size couldn't be read" : PlanetPicture_CheckSize((uint64_t)size);
		std::vector<uint8_t> bytes;
		uint32_t width = 0, height = 0;

		if (!why)
		{
			bytes.resize((size_t)size);

			if (size > 0 && fread(bytes.data(), 1, bytes.size(), in) != bytes.size())
			{
				why = "couldn't be read whole";
			}
			else
			{
				why = PlanetPicture_Check(bytes.data(), (uint64_t)bytes.size(), &width, &height);
			}
		}

		fclose(in);

		if (why)
		{
			return said + " left out: " + why;
		}

		if (!R_SetEditorBallWrap(number, bytes.data(), bytes.size()))
		{
			return said + " left out: the renderer refused it";
		}

		return said + " " + std::to_string((unsigned long)width) + "x" + std::to_string((unsigned long)height) + (editorsOwn ? kAvPxPicturesEditorsOwn : "");
	}

	// Every picture, once: the game's planet pictures, graphics/AvPx/planets in the game's folder (theGameFolder: the ini's DataFolder, or the
	// folder above the editor's own when it sits in the game's Tools folder), else the editor's own copy beside it (ReadOneWrap)
	void ReadTheWraps()
	{
		if (wrapsTried)
		{
			return;
		}

		wrapsTried = true;

		// the editor's own folder, for its copy of the pictures (THE SECOND FOLDER): as Windows gives the program's own path, never a setting
		{
			wchar_t own[MAX_PATH] = L"";
			DWORD const ownLength = GetModuleFileNameW(NULL, own, MAX_PATH);
			wchar_t *const lastSlash = (ownLength > 0 && ownLength < MAX_PATH) ? wcsrchr(own, L'\\') : nullptr;

			if (lastSlash)
			{
				lastSlash[1] = L'\0';
				wrapsOwnFolder = own;
			}
		}

		size_t const length = strnlen(theGameFolder, sizeof(theGameFolder));

		if (length == 0 || length >= sizeof(theGameFolder))
		{
			wrapsSaid = "none: the game's folder isn't known";
			return;
		}

		// the game's folder is ANSI text (as every path the editor opens from it), kept here with a \ at its end for ReadOneWrap
		std::wstring folder;
		int const wide = MultiByteToWideChar(CP_ACP, MB_ERR_INVALID_CHARS, theGameFolder, (int)length, nullptr, 0);

		if (wide <= 0)
		{
			wrapsSaid = "none: the game's folder isn't known";
			return;
		}

		folder.resize((size_t)wide);
		MultiByteToWideChar(CP_ACP, MB_ERR_INVALID_CHARS, theGameFolder, (int)length, &folder[0], wide);

		folder += (folder.back() == L'\\' || folder.back() == L'/') ? L"" : L"\\";
		wrapsFolder = folder;

		for (int i = 0; i < kPlanetWrapCount + kMoonWrapCount + kCloudWrapCount; i++)
		{
			char const *const name = i < kPlanetWrapCount ? kPlanetWraps[i] : (i < kPlanetWrapCount + kMoonWrapCount ?
				kMoonWraps[i - kPlanetWrapCount] : kCloudWraps[i - kPlanetWrapCount - kMoonWrapCount]);

			wrapsSaid += (i ? "; " : "") + ReadOneWrap(folder, name, i);
		}
	}

	// PICTURES BY NAME, EACH READ WHEN A BALL FIRST WEARS IT (added 2026-12-14: the four kinds' pictures, and any picture a body's record names).
	// The fixed ones above keep their numbers (the clouds after the planets' and moons', as the balls' cloud number needs); every other name takes
	// the next number after them, up to the renderer's kEditorBallWrapsMost, and is read from the game's planet pictures then, once, with
	// ReadOneWrap's checks. One that can't be read (no file, a file that fails a check, no number left) is said once on skywraps and its balls keep
	// their colour; it is never tried again while the editor runs. So only the pictures worn are held, 174,928 bytes each at 512x256
	struct NamedWrap
	{
		std::string name;
		int number;   // -1: left out
	};

	std::vector<NamedWrap> namedWraps;
	int namedWrapsRead = 0;

	int WrapNumberOf(std::string const &name)
	{
		for (int i = 0; i < kPlanetWrapCount + kMoonWrapCount + kCloudWrapCount; i++)
		{
			char const *const fixed = i < kPlanetWrapCount ? kPlanetWraps[i] : (i < kPlanetWrapCount + kMoonWrapCount ?
				kMoonWraps[i - kPlanetWrapCount] : kCloudWraps[i - kPlanetWrapCount - kMoonWrapCount]);

			if (name == fixed)
			{
				return i;
			}
		}

		for (NamedWrap const &one : namedWraps)
		{
			if (one.name == name)
			{
				return one.number;
			}
		}

		int const number = kPlanetWrapCount + kMoonWrapCount + kCloudWrapCount + namedWrapsRead;
		std::string said;

		if (wrapsFolder.empty())
		{
			said = name + " left out: the game's folder isn't known";
		}
		else if (number >= kEditorBallWrapsMost)
		{
			said = name + " left out: no picture number left (" + std::to_string((long long)kEditorBallWrapsMost) + " in all)";
		}
		else
		{
			said = ReadOneWrap(wrapsFolder, name.c_str(), number);
		}

		bool const read = said.find(" left out") == std::string::npos;

		namedWrapsRead += read ? 1 : 0;
		namedWraps.push_back({ name, read ? number : -1 });
		wrapsSaid += (wrapsSaid.empty() ? "" : "; ") + said;
		return read ? number : -1;
	}

	// The picture a planet or a moon wears (star_edit.h StarEdit_PictureOf: its record's name, else its look's), -1 for none (a star of any kind,
	// a body of no look, or a picture that couldn't be read)
	int WrapOf(StarSystem::System const &system, int body)
	{
		if (body < 0 || body >= system.count)
		{
			return -1;
		}

		int const kind = system.bodies[body].kind;

		if (kind != StarSystem::kPlanet && kind != StarSystem::kMoon)
		{
			return -1;
		}

		std::string const name = host::StarEdit_PictureOf(system, body);
		int const worn = name.empty() ? -1 : WrapNumberOf(name);

		if (worn >= 0)
		{
			return worn;
		}

		// NONE NAMED, OR ONE THAT COULDN'T BE READ (merged 2026-12-14: "Pick a picture by itself", relayed): the picture of the type nearest it
		// by size and colour, as the game's sky picks it (avpx star_picture_nearest.h), picked each time it is drawn, never written to its record
		unsigned char nearest[StarSystem::kPictureNameBytes];

		StarPictureNearest::PictureOf(system.bodies[body], nearest);

		char const *const shipped = StarPictureNearest::ShippedName(nearest);

		return shipped ? WrapNumberOf(shipped) : -1;
	}

	// WHERE ITS PICTURE'S MIDDLE COLUMN FACES NOW, and a quarter turn east of that: two ways square to its axis, turned round the axis by how
	// far through its day the clock is (StarSystem::TurnedAt; a body whose day is 0, as a moon's look is, turns once each time round its
	// orbit, so it keeps one face to what it goes round). false for no axis
	void WayToWorld(StarSystem::Way way, float out[3]);   // below

	// (since 2026-12-14 the game's own sum, StarSystem::WrapWaysOf, so the ground view's sky turns a picture as this view does: the axis back
	// into the system's frame, WayToWorld's turn undone, and the two ways out again)
	bool WrapWays(StarSystem::System const &system, int64_t clock, int body, float const axis[3], float middle[3], float east[3])
	{
		StarSystem::Way const spin = { (double)axis[0], (double)axis[2], -(double)axis[1] };
		StarSystem::Way m, e;

		if (!StarSystem::WrapWaysOf(system, clock, body, spin, &m, &e))
		{
			return false;
		}

		WayToWorld(m, middle);
		WayToWorld(e, east);
		return true;
	}

	// A GAS GIANT HAS BANDS: a planet wider than 50,000 km (the game's own line, sun_light.cpp DrawTheSystemsBodies)
	int const kGiantKm = 50000;

	// its dark side keeps a fiftieth of the light, from the other stars and the sky (the game's own, the same place)
	float const kDarkSide = 0.02f;
	float const kLineSoft = 0.30f;    // the day line's softness, and how much dimmer the rim is: the ball shader's (skyBodyLook.fxh)
	float const kRimDimmer = 0.35f;

	// A PLANET'S OR A MOON'S AIR ON ITS BALL: its numbers are the game's own sum since 2026-12-14 (sun_light.h SunSums::AirLookOf, with its
	// picked kCloudTinted and kHaloBright). Its halo's colour, brightness and reach too, from that evening (SunSums::HaloLookOf: the air's own
	// fog scaled down to its ball, a hair-line for a thin air and a broad glow for a thick one)

	// THE PULSAR'S BEAMS ON ITS BALL (avpx editorPulsarBall.psh, ITS BEAMS ARE TO THE BALL'S SIZE): their size in the ball's radii, so they
	// are kJetLength (pulsarLook.fxh, 0.6) times kPulsarBeams long, 12 radii, and as thin in proportion as the sky's. Picked for the look, so
	// they are seen beside the ball at any distance (on the sky they are far longer beside its oversized ball). Its drawing reaches
	// kPulsarReach radii, four times their length, where they have faded to under a thirtieth
	float const kPulsarBeams = 20.0f;
	float const kPulsarReach = 48.0f;

	// THE BLACK HOLE'S BALL (avpx editorHoleBall.psh): its dark shadow is kHoleShadowShare of the ball's radius, so its gas, out to 5.6
	// shadow radii, reaches 2.8 of the ball's; its drawing reaches kHoleReach shadow radii, past where its glow has faded (the shader's
	// kGlowEnd, 7.5). Picked for the look, so the hole takes about the room a star's glow does
	float const kHoleShadowShare = 0.5f;
	float const kHoleReach = 8.0f;

	// How far a black hole's gas has turned at this clock, 0 to under 1, as the sky's turns it (SunSums::HoleTurnedAt, 8 turns a minute of
	// real time): the clock is the start's hundredths times the pace plus the real milliseconds gone times 100 (star_system.h ClockAt), so
	// the real milliseconds are read back from it, and a held clock holds the gas where it is. A clock moved back before the start turns
	// it back the same way
	float HoleTurnedAtClock(StarSystem::System const &system, int64_t clock)
	{
		int64_t const oneTurn = 60000 / SunSums::kHoleTurnsAMinute;
		int64_t const realMs = (clock - (int64_t)system.start * (int64_t)system.pace) / 100;
		int64_t const into = ((realMs % oneTurn) + oneTurn) % oneTurn;

		return SunSums::HoleTurnedAt((unsigned long long)into);
	}

	// A way of the system's frame (x and y on its flat, z up from it) in the level's (x right, y down, z ahead), as star_orbit_sums.cpp
	// StarOrbit_ToWorld turns a place
	void WayToWorld(StarSystem::Way way, float out[3])
	{
		out[0] = (float)way.x;
		out[1] = (float)-way.z;
		out[2] = (float)way.y;
	}

	uint8_t Channel(int value)
	{
		return (uint8_t)(value < 0 ? 0 : (value > 255 ? 255 : value));
	}
}

int host::SkyMapBalls_Lamp(StarSystem::System const &system, StarSystem::Way const places[], StarSystem::Way at)
{
	int const count = system.count < StarSystem::kMostBodies ? system.count : StarSystem::kMostBodies;
	int lamp = -1;
	double most = 0.0;

	for (int other = 0; other < count; other++)
	{
		StarSystem::Body const &lit = system.bodies[other];

		if (!lit.used || (lit.kind != StarSystem::kStar && lit.kind != StarSystem::kPulsar))
		{
			continue;
		}

		double const apart = StarSystem::Length(StarSystem::Minus(places[other], at));
		double const light = StarSystem::LightOf(lit, apart);

		if (light > most)
		{
			most = light;
			lamp = other;
		}
	}

	return lamp;
}

float host::SkyMapBalls_Light(float facing, float toEye)
{
	float const along = (facing + 0.5f * kLineSoft) / (1.5f * kLineSoft);   // the shader's smoothstep(-0.5 line, line)
	float const step = along < 0.0f ? 0.0f : along > 1.0f ? 1.0f : along;
	float const lit = kDarkSide + (1.0f - kDarkSide) * step * step * (3.0f - 2.0f * step);
	float const facingEye = toEye < 0.0f ? 0.0f : toEye > 1.0f ? 1.0f : toEye;

	return lit * (1.0f - kRimDimmer + kRimDimmer * facingEye);
}

std::vector<host::SkyMapBall> host::SkyMapBalls_Make(StarSystem::System const &system, int64_t clock, std::vector<StarOrbitMark> const &marks,
	std::vector<float> const &turnedOf, bool sunIsAHole, uint32_t holeColour, int holeStrength)
{
	std::vector<SkyMapBall> made;
	int const count = system.count < StarSystem::kMostBodies ? (system.count > 0 ? system.count : 0) : StarSystem::kMostBodies;

	if (count == 0)
	{
		return made;
	}

	// the true places at the clock, for which star lights each body most (star_system.h SkyFrom's rule)
	StarSystem::Way places[StarSystem::kMostBodies];

	StarSystem::PlacesAt(system, clock, places);

	// the star the game makes the black hole: the map's sun (-1: none, or the level's sun is no hole)
	int const hole = sunIsAHole ? StarSystem::SunOf(system) : -1;

	// where each body was drawn (-1: not drawn), for the way to its star as drawn
	int drawnAs[StarSystem::kMostBodies];

	for (int i = 0; i < StarSystem::kMostBodies; i++)
	{
		drawnAs[i] = -1;
	}

	for (size_t i = 0; i < marks.size(); i++)
	{
		if (marks[i].body >= 0 && marks[i].body < count)
		{
			drawnAs[marks[i].body] = (int)i;
		}
	}

	for (StarOrbitMark const &mark : marks)
	{
		if (mark.body < 0 || mark.body >= count || !system.bodies[mark.body].used)
		{
			continue;
		}

		StarSystem::Body const &body = system.bodies[mark.body];
		// a star of any of the record's star kinds (layout 3: a black hole and a pulsar are stars' kinds too, star_system.h kBlackHole, kPulsar)
		bool const star = body.kind == StarSystem::kStar || body.kind == StarSystem::kBlackHole || body.kind == StarSystem::kPulsar;
		SkyMapBall ball;

		ball.body = mark.body;
		memcpy(ball.at, mark.at, sizeof(ball.at));
		ball.radius = mark.half > 1 ? mark.half : 1;
		ball.look = star ? kEditorBallStar : (body.sizeKm > kGiantKm ? kEditorBallGiant : kEditorBallPlanet);
		ball.darkSide = kDarkSide;
		ball.toLamp[0] = ball.toLamp[1] = ball.toLamp[2] = 0.0f;
		ball.reach = 0.0f;
		ball.beams = 0.0f;
		ball.extra[0] = ball.extra[1] = ball.extra[2] = ball.extra[3] = 0.0f;
		ball.airLoss[0] = ball.airLoss[1] = ball.airLoss[2] = ball.airLoss[3] = 0.0f;
		ball.cloudColour[0] = ball.cloudColour[1] = ball.cloudColour[2] = 0.0f;
		ball.cloudTurn = 0.0f;
		ball.haze = 0.0f;
		ball.haloLook[0] = ball.haloLook[1] = ball.haloLook[2] = ball.haloLook[3] = 0.0f;

		// the star that gives it the most light, on the true places (SkyFrom's rule); none for a star. A star or a pulsar can light it, a black hole
		// never ("blackholes light up nothing", as SkyFrom: star_system.h)
		int const lamp = star ? -1 : SkyMapBalls_Lamp(system, places, places[mark.body]);

		// its colour: a star's own; any other body's times the colour of the star that lights it (the sky's own)
		int red = body.red, green = body.green, blue = body.blue;

		if (lamp >= 0)
		{
			StarSystem::Body const &lit = system.bodies[lamp];

			red = red * Channel(lit.red) / 255;
			green = green * Channel(lit.green) / 255;
			blue = blue * Channel(lit.blue) / 255;

			// the way to it, between the two as drawn (sky_map_balls.h)
			if (drawnAs[lamp] >= 0)
			{
				int32_t const *to = marks[(size_t)drawnAs[lamp]].at;

				for (int i = 0; i < 3; i++)
				{
					ball.toLamp[i] = (float)((double)to[i] - (double)mark.at[i]);
				}
			}
		}

		ball.colour = 0xFF000000u | ((uint32_t)Channel(red) << 16) | ((uint32_t)Channel(green) << 8) | (uint32_t)Channel(blue);

		// its spin axis: its orbit's square, leaned by its axis tilt toward its orbit's quarter way (SkyFrom's own sum), in the level's world
		StarSystem::Way along, quarter, square;

		StarSystem::CircleWays(body, &along, &quarter, &square);

		double const lean = (double)body.axisTilt / 100.0 * StarSystem::kDegree;

		WayToWorld(StarSystem::Minus(StarSystem::Times(square, cos(lean)), StarSystem::Times(quarter, sin(lean))), ball.axis);

		// ITS AIR (sky_map_balls.h): a planet's or a moon's air over its face, its clear sky in its tint, or its air's own day sky when the
		// tint is 0. StarSystem::Read held
		// airKind to 0 or 1 to SunSums::kAirs, the tint's top byte to 0, and both to 0 for any star, so they are trusted here
		if (!star && body.airKind >= 1 && body.airKind <= SunSums::kAirs)
		{
			// the game's own sum (SunSums::AirLookOf, since 2026-12-14: the sky's pass uses the same): its clear sky, what one thickness takes and
			// its haze lets through, its clouds' colour and its halo; and its WIND (star_air.h) turning its clouds, so P shows them move
			float cloudLook[4];

			SunSums::AirLookOf(body.airKind, body.airTint, ball.extra, ball.airLoss, cloudLook, &ball.haze);
			memcpy(ball.cloudColour, cloudLook, sizeof(ball.cloudColour));
			SunSums::HaloLookOf(body.airKind, body.airTint, ball.haloLook, &ball.haze);
			ball.reach = (ball.haze > 0.0f) ? ball.haloLook[3] : ball.reach;
			ball.cloudTurn = SunSums::CloudTurnOf((double)host::StarAir_WindOf(mark.body), StarSystem::HoursAt(system, clock), (double)body.sizeKm);
		}

		// THE PULSAR (sky_map_balls.h): a star, its own kind of ball. Its axis is the way one of its beams points: the game's own sum (SunSums::
		// JetWay) on the way to it from home, between the two balls as drawn. With home not drawn, or on the same spot, or a turn that is not 0
		// to 1, it has no beams
		// (layout 3: a body of the record's kind kPulsar is one too; its beams turn only when the game's sky says how far through its turn it is)
		// (any number of pulsars, each turning at its own rate: changed 2026-12-14 from one, asked that day, 07:02, process-log.md line 5391:
		// "Pulsar, blackholes, stars are all the same right, just different shaders, there should be no rule preventing any of them single or in pairs...")
		float const turned = (mark.body >= 0 && (size_t)mark.body < turnedOf.size()) ? turnedOf[(size_t)mark.body] : -1.0f;

		if (star && (turned >= 0.0f || body.kind == StarSystem::kPulsar))
		{
			int const home = system.standsOn;
			double toPulsar[3] = { 0.0, 0.0, 0.0 };
			double length = 0.0;

			if (home >= 0 && home < count && home != mark.body && drawnAs[home] >= 0)
			{
				int32_t const *from = marks[(size_t)drawnAs[home]].at;

				for (int i = 0; i < 3; i++)
				{
					toPulsar[i] = (double)mark.at[i] - (double)from[i];
				}

				length = sqrt(toPulsar[0] * toPulsar[0] + toPulsar[1] * toPulsar[1] + toPulsar[2] * toPulsar[2]);
			}

			ball.look = kEditorBallPulsar;
			ball.axis[0] = ball.axis[1] = ball.axis[2] = 0.0f;

			if (length >= 1.0 && turned >= 0.0f && turned < 1.0f)
			{
				float const toStar[3] = { (float)(toPulsar[0] / length), (float)(toPulsar[1] / length), (float)(toPulsar[2] / length) };

				SunSums::JetWay(toStar, turned, ball.axis, (float)body.axisTilt / 100.0f);   // leaned by its own axis tilt, as the game's sky leans it
				ball.reach = kPulsarReach;
				ball.beams = kPulsarBeams;
			}
		}

		// THE BLACK HOLE (sky_map_balls.h): the map's sun, its own kind of ball (after the pulsar's, so a star named both is a hole, as the
		// game makes a star one or the other), in the level's sun's colour, its four numbers as the sky's at night (sun_light.cpp, THE
		// BLACK HOLE'S LINE): its gas's turn, its tilt, how many times its colour the disc is drawn (less 1), and its shadow's share of
		// the ball. HOW BRIGHT: the sky draws the disc in the star's colour times its strength as drawn (sun_light.cpp, star = colour x
		// strength / 100; a level's sun record gives strength x share / 100, level_sky.h), and at night one plus kHoleNightBrighter times
		// that. The ball's colour is the sun's own, so both go into the one number here; with no air in space between it and the eye.
		// The gold standard's sun record is strength 90 at share 10: 9 drawn, a dark orange disc (white only at full strength)
		// MEASURED AGAINST THE GOLD STANDARD (2026-12-08, its film's frames at 5, 10, 20 and 30 s, a box of 6 by 2 shadow radii round the
		// disc): red 200 or more and the mean red are inside the gold's, and the mean green and blue once the clouds behind the ball are taken
		// out (the gold's sky behind is black). The share of near-white pixels is 1.2 to 1.8 percent after the same mp4 encoding, against the
		// gold's 0 to 0.9 (1.3 on its still): the gold is seen through Earth's air, which takes more blue than red (0.27 against 0.08 for each
		// thickness of air more), and the ball is in space with none. The level's own air is not used here: it goes with the hole's height on
		// home's sky, so the orbit view would go dark below home's horizon
		// (layout 3: the record's own kind kBlackHole, the system's sun, folded in from the level's sun record where it was one: star_system.h FoldTheHole)
		if (star && (mark.body == hole || body.kind == StarSystem::kBlackHole))
		{
			ball.look = kEditorBallHole;
			ball.colour = 0xFF000000u | (holeColour & 0x00FFFFFFu);
			ball.reach = kHoleShadowShare * kHoleReach;
			ball.extra[0] = HoleTurnedAtClock(system, clock);
			ball.extra[1] = SunSums::kHoleTilt;
			ball.extra[2] = (float)(holeStrength < 0 ? 0 : (holeStrength > SunSums::kMostStrength ? SunSums::kMostStrength : holeStrength)) / 100.0f *
				(1.0f + SunSums::kHoleNightBrighter) - 1.0f;
			ball.extra[3] = kHoleShadowShare;
		}

		made.push_back(ball);
	}

	return made;
}

uint32_t host::SkyMapBalls_Seed(StarSystem::System const &system)
{
	return StarSystem::GlobeSeedOf(system);   // the game's own sum since 2026-12-14, so its sky round a ship draws the same globe
}

bool host::SkyMapBalls_Frame(StarSystem::System const &system, int64_t clock, std::vector<StarOrbitMark> const &marks)
{
	if (!R_EditorSkyMapDrawable())
	{
		SkyMapBalls_Off();
		return false;
	}

	// each pulsar the game's sky draws (a body of the pulsar kind, or the one the stand-in names: Sky Map's pick, or the game's launch words),
	// and its own turn this moment (-1 for a body the sky draws as no pulsar);
	// whether the level's sun is a black hole, and its colour, as the game put the level's own sun on
	std::vector<float> turnedOf((size_t)(system.count > 0 ? system.count : 0), -1.0f);

	for (size_t body = 0; body < turnedOf.size(); body++)
	{
		float turned = 0.0f;

		turnedOf[body] = SunLight_PulsarTurnedOf((int)body, &turned) ? turned : -1.0f;
	}

	SunSums::Sun const sun = SunLight_Now();
	uint32_t const sunColour = ((uint32_t)Channel(sun.red) << 16) | ((uint32_t)Channel(sun.green) << 8) | (uint32_t)Channel(sun.blue);
	std::vector<SkyMapBall> const made = SkyMapBalls_Make(system, clock, marks, turnedOf, SunLight_IsHole(), sunColour, sun.strength);
	std::vector<EditorBall> balls;

	ReadTheWraps();

	for (SkyMapBall const &one : made)
	{
		EditorBall ball;

		ball.x = one.at[0];
		ball.y = one.at[1];
		ball.z = one.at[2];
		ball.radius = one.radius;
		ball.look = one.look;
		ball.colour = one.colour;
		memcpy(ball.toLamp, one.toLamp, sizeof(ball.toLamp));
		ball.darkSide = one.darkSide;
		memcpy(ball.axis, one.axis, sizeof(ball.axis));
		ball.reach = one.reach;
		memcpy(ball.extra, one.extra, sizeof(ball.extra));
		memcpy(ball.airLoss, one.airLoss, sizeof(ball.airLoss));
		memcpy(ball.cloudColour, one.cloudColour, sizeof(ball.cloudColour));
		ball.cloudTurn = one.cloudTurn;
		ball.haze = one.haze;
		memcpy(ball.haloLook, one.haloLook, sizeof(ball.haloLook));
		ball.body = one.body;   // the sky's pass asks for its pictures by it (renderer.h R_EditorSkyBodyWears)
		// its clouds (ITS CLOUDS, above): a planet or a moon with an air
		ball.cloud = (one.look == kEditorBallPlanet || one.look == kEditorBallGiant) && one.extra[3] > 0.5f ?
			kPlanetWrapCount + kMoonWrapCount + kCloudWrapWorn : -1;

		if (one.look == kEditorBallPulsar)
		{
			ball.extra[0] = one.beams;
		}

		// its picture (SKY MAP'S PICTURES, above): a planet or a moon only, and only with an axis to turn it round
		if ((one.look == kEditorBallPlanet || one.look == kEditorBallGiant) && WrapWays(system, clock, one.body, one.axis, ball.wrapMiddle, ball.wrapEast))
		{
			ball.wrap = WrapOf(system, one.body);
		}

		balls.push_back(ball);
	}

	R_SetEditorBalls(balls.empty() ? nullptr : balls.data(), (int)balls.size());
	R_SetEditorStarGlobe(true, SkyMapBalls_Seed(system));

	// the harness's field skyballs: the globe's seed, then each ball as "<body> <look> <x> <y> <z> <radius>" in the level's world, joined by
	// "; " (the marks' order, a mark of no body of the system left out), so a scene can aim its camera at one
	std::string said = "seed " + std::to_string((unsigned long long)SkyMapBalls_Seed(system));

	for (size_t i = 0; i < made.size(); i++)
	{
		said += "; " + std::to_string((long long)made[i].body) + " " + std::to_string((long long)made[i].look) + " " + std::to_string((long long)made[i].at[0]) +
			" " + std::to_string((long long)made[i].at[1]) + " " + std::to_string((long long)made[i].at[2]) + " " + std::to_string((long long)made[i].radius);
	}

	StateLine_Add("skyballs", said);
	StateLine_Add("skywraps", wrapsSaid);
	return true;
}

void host::SkyMapBalls_EmptySpace()
{
	StarSystem::System const none = {};

	R_SetEditorBalls(nullptr, 0);
	R_SetEditorStarGlobe(true, SkyMapBalls_Seed(none));
}

void host::SkyMapBalls_Off()
{
	R_SetEditorBalls(nullptr, 0);
	R_SetEditorStarGlobe(false, 0);
}
