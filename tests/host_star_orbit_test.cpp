// Sky Map's orbit view, its sums (star_orbit_sums.h): which AVPXSYST record is the system (as the game takes it), the clock F8 moves on, the
// scales, and the lines and solids drawn, on a small system whose numbers can be worked out by hand and on the biggest system the game's reader
// lets through (Tao 3: the record comes in the level file, so its numbers are the file maker's).
// Written 2026-12-08 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".

#include <limits.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include <string>
#include <vector>

#include "star_orbit_sums.h"

static int checks = 0;
static int checksFailed = 0;

static void Check(bool good, std::string const &what)
{
	checks++;
	printf("  %s  %s\n", good ? "ok" : "FAILED", what.c_str());

	if (!good)
	{
		checksFailed++;
	}
}

static void Name(char *to, char const *name)
{
	memset(to, 0, StarSystem::kNameBytes);
	memcpy(to, name, strlen(name));
}

static StarSystem::Body MakeBody(int kind, char const *name, int parent, int sizeKm, int closest, int farthest, int turn)
{
	StarSystem::Body body;

	memset(&body, 0, sizeof(body));
	body.kind = kind;
	Name(body.name, name);
	body.parent = parent;
	body.sizeKm = sizeKm;
	body.red = 200;
	body.green = 100;
	body.blue = 50;
	body.closest = closest;
	body.farthest = farthest;
	body.turn = turn;
	body.heat = (kind == StarSystem::kStar) ? StarSystem::kOurSunHeat : 0;
	body.realTurn = (closest > 0) ? turn : 0;
	body.used = true;
	return body;
}

// A STAR AT THE MIDDLE AND ONE PLANET round it on a circle 1,000 thousand km out (a million km), turning in 8,000 hundredths: worked by hand below
static StarSystem::System SmallSystem()
{
	StarSystem::System system;

	memset(&system, 0, sizeof(system));
	Name(system.name, "SMALL");
	system.count = 2;
	system.standsOn = 1;
	system.start = 100;
	system.pace = 1000;
	system.bodies[0] = MakeBody(StarSystem::kStar, "STAR", -1, 1000000, 0, 0, 0);
	system.bodies[1] = MakeBody(StarSystem::kPlanet, "PLANET", 0, 10000, 1000, 1000, 8000);
	system.bodies[1].day = 2400;   // the map stands on it, so it spins
	return system;
}

// THE BIGGEST the reader lets through: the clock's start and pace at their most, and sixteen bodies, the star round the middle and each other one
// round the one before it, each on a long thin ellipse out to the farthest any orbit may reach, at the longest turn, every one as wide as a body may be
static StarSystem::System BiggestSystem()
{
	StarSystem::System system;

	memset(&system, 0, sizeof(system));
	Name(system.name, "BIGGEST");
	system.count = StarSystem::kMostBodies;
	system.standsOn = 1;
	system.start = StarSystem::kMostHundredths;
	system.pace = StarSystem::kMostPace;
	system.bodies[0] = MakeBody(StarSystem::kStar, "STAR", -1, StarSystem::kMostSizeKm, StarSystem::kMostRadius / 100, StarSystem::kMostRadius,
	                            StarSystem::kMostHundredths);

	for (int k = 1; k < StarSystem::kMostBodies; k++)
	{
		system.bodies[k] = MakeBody(k == 1 ? StarSystem::kPlanet : StarSystem::kMoon, "BODY", k - 1, StarSystem::kMostSizeKm, StarSystem::kMostRadius / 100,
		                            StarSystem::kMostRadius, StarSystem::kMostHundredths);
		system.bodies[k].closestAngle = (4500 * k) % 36000;
		system.bodies[k].tilt = 1000 * k;
		system.bodies[k].node = 2000 * k;
	}

	system.bodies[1].day = StarSystem::kMostHundredths;   // the map stands on it, so it spins

	return system;
}

// The record as a level holds it: its 12-byte heading (name and length), then the body Write makes
static host::AvpxRecord Record(char const *kind, std::vector<unsigned char> const &body)
{
	host::AvpxRecord record;
	uint32_t const length = (uint32_t)(body.size() + 12);

	record.kind = kind;
	record.bytes.assign(kind, kind + 8);

	for (int i = 0; i < 4; i++)
	{
		record.bytes.push_back((char)((length >> (8 * i)) & 0xFF));
	}

	record.bytes.insert(record.bytes.end(), body.begin(), body.end());
	return record;
}

static std::vector<unsigned char> Bytes(StarSystem::System const &system)
{
	std::vector<unsigned char> bytes((size_t)StarSystem::BytesFor(system.count));

	bytes.resize((size_t)StarSystem::Write(system, bytes.data(), (int)bytes.size()));
	return bytes;
}

static double Length(double x, double y, double z)
{
	return sqrt(x * x + y * y + z * z);
}

int main()
{
	StarSystem::System const small = SmallSystem();
	StarSystem::System const biggest = BiggestSystem();
	std::vector<unsigned char> const smallBytes = Bytes(small);
	std::vector<unsigned char> const biggestBytes = Bytes(biggest);
	StarSystem::System read = {};

	StarSystem::Reading const smallReading = StarSystem::Read(smallBytes.data(), (int)smallBytes.size(), &read);

	Check(smallReading.read, std::string("the small system is one the game's reader reads (") + smallReading.why + ")");

	StarSystem::Reading const biggestReading = StarSystem::Read(biggestBytes.data(), (int)biggestBytes.size(), &read);

	Check(biggestReading.read, std::string("the biggest system is one the game's reader reads (") + biggestReading.why + ")");

	StarSystem::System const biggestRead = read;

	// THE RECORD, AS THE GAME TAKES IT (projload.cpp TakeSystem): the first one that reads
	{
		std::vector<unsigned char> refusedBytes = smallBytes;

		refusedBytes[0] = 0;   // its layout 0: the reader leaves the whole record out ("its layout is 0")
		refusedBytes[1] = 0;

		host::AvpxRecord const refused = Record("AVPXSYST", refusedBytes);
		host::AvpxRecord const good = Record("AVPXSYST", smallBytes);
		host::AvpxRecord const big = Record("AVPXSYST", biggestBytes);
		host::AvpxRecord const sun = Record("AVPXSUNS", smallBytes);
		host::AvpxRecord shortOne;
		StarSystem::System system = {};
		bool has = false;

		shortOne.kind = "AVPXSYST";
		shortOne.bytes.assign(5, 'x');

		// RED ROW (2026-12-08): the view read only the first AVPXSYST record, so a level whose first one the game leaves out showed "not read"
		// where the game plays the second
		StarSystem::Reading reading = host::StarOrbit_TakeRecord({ refused, good }, &system, &has);

		Check(reading.read && has && system.count == 2 && strcmp(system.name, "SMALL") == 0,
		      "a refused AVPXSYST, then a good one: the good one is the system, as the game takes it");

		reading = host::StarOrbit_TakeRecord({ good, big }, &system, &has);
		Check(reading.read && has && system.count == 2, "two good ones: the first (the game leaves the second out)");

		reading = host::StarOrbit_TakeRecord({ refused }, &system, &has);
		Check(!reading.read && has && system.count == 0 && reading.why && strstr(reading.why, "layout") != 0,
		      std::string("only a refused one: not read, with the reader's words (\"") + (reading.why ? reading.why : "") + "\"), and no system");

		reading = host::StarOrbit_TakeRecord({ sun, shortOne }, &system, &has);
		Check(!reading.read && !has && system.count == 0, "a record of another kind is no system; one too short for its heading is passed over");

		reading = host::StarOrbit_TakeRecord({ sun }, &system, &has);
		Check(!reading.read && !has && system.count == 0, "no AVPXSYST at all: none");

		reading = host::StarOrbit_TakeRecord({}, &system, &has);
		Check(!reading.read && !has, "no records at all: none");
	}

	// THE CLOCK
	{
		int64_t const startSteps = (int64_t)100 * 1000;
		int64_t const eighth = (int64_t)(8000 / 8) * 1000;

		Check(host::StarOrbit_Clock(small, 0) == startSteps, "no F8: the system's start, in clock steps (100 hundredths times the pace, 1,000)");
		Check(host::StarOrbit_Clock(small, -5) == startSteps, "a count under 0 adds nothing");
		Check(!host::StarOrbit_ClockMoves(small, 0) && host::StarOrbit_Clock(small, 100) == startSteps,
		      "the first body here is the star standing at the middle (no turn): F8 doesn't move the clock");

		StarSystem::System turning = small;

		turning.bodies[0].turn = 8000;
		Check(host::StarOrbit_Clock(turning, 3) == startSteps + 3 * eighth && host::StarOrbit_ClockMoves(turning, 3),
		      "a first body that turns: each F8 adds an eighth of its turn (1,000 hundredths, 1,000,000 steps)");

		// RED ROW (2026-12-08): F8 counted every key repeat with no end, and the start, the eighths and the pace multiplied at their most overflow
		// 64 bits after about 10,000 of them (F8 held down for a few minutes); past 2^53 the game's sums lose their whole numbers before that
		int64_t const startMost = (int64_t)StarSystem::kMostHundredths * StarSystem::kMostPace;
		int64_t const room = ((int64_t)1 << 53) - 1 - startMost;
		int64_t const biggestStep = (int64_t)(StarSystem::kMostHundredths / 8) * StarSystem::kMostPace;
		int64_t const count = room / biggestStep;
		int64_t const held = startMost + count * biggestStep;

		Check(host::StarOrbit_Clock(biggestRead, count) == held && host::StarOrbit_Clock(biggestRead, count + 1) == held &&
		          host::StarOrbit_Clock(biggestRead, INT64_MAX / 2) == held && host::StarOrbit_Clock(biggestRead, INT64_MAX) == held,
		      "the biggest system: the clock is held under 2^53 (the whole numbers the game's sums keep exact), however many F8s");
		Check(host::StarOrbit_ClockMoves(biggestRead, count - 1) && !host::StarOrbit_ClockMoves(biggestRead, count) &&
		          !host::StarOrbit_ClockMoves(biggestRead, INT64_MAX),
		      "and F8 stops moving it there (" + std::to_string((long long)count) + " eighths)");
		Check(count == 2 && held > 0 && held < ((int64_t)1 << 53), "there, two eighths fit (its start and pace are at their most), and the clock is a whole number a double holds exactly");
	}

	// THE PLACES, INTO THE LEVEL'S WHOLE NUMBERS
	{
		int32_t out[3] = { 0, 0, 0 };

		host::StarOrbit_ToWorld({ 12.9, -7.9, 3.5 }, out);
		Check(out[0] == 12 && out[1] == -3 && out[2] == -7, "x stays x, z up becomes y down, y becomes z ahead, each cut toward 0");

		// RED ROW (2026-12-08): a plain cast of a number past 32 bits is undefined in C++ (Visual C++ gives -2,147,483,648 either way)
		// CHANGED 2026-12-14 (the orbit camera draws far bodies past the edge): a place past it is brought in along its own way, not held on each
		// axis, so it is still seen the way it is
		host::StarOrbit_ToWorld({ 1.0e12, -1.0e12, 1.0e300 }, out);
		Check(out[0] == 0 && out[1] == -host::kStarOrbitMostWorld && out[2] == 0,
		      "numbers past 32 bits are brought in to 2,000,000,000 along their way, never wrapped");
		host::StarOrbit_ToWorld({ 4.0e9, 0.0, 2.0e9 }, out);
		Check(out[0] == host::kStarOrbitMostWorld && out[1] == -host::kStarOrbitMostWorld / 2 && out[2] == 0,
		      "a place twice past the edge is brought in by half, its way kept (x 2,000,000,000, up 1,000,000,000)");

		double const notANumber = sqrt(-1.0);

		host::StarOrbit_ToWorld({ notANumber, 5.0, -notANumber }, out);
		Check(out[0] == 0 && out[1] == 0 && out[2] == 5, "a number that isn't one (NaN) is 0");
	}

	// THE TRUE SCALE
	{
		double const farthestKm = 1000.0 * 1000.0;   // the planet's orbit's farthest point; no body's width (changed 2026-12-12)

		Check(fabs(host::StarOrbit_TrueScale(small) - host::kStarOrbitFit / farthestKm) < 1e-12,
		      "the small system: the planet's farthest (1,000,000 km) is drawn at the view's 30,000 mm, no body's width added");

		// A BODY'S WIDTH NEVER MOVES THE SCALE (added 2026-12-12 by Melanikus): a moon given a new look (our Moon's 3,474 km to Ganymede's 5,268) and,
		// in another copy, the star and the planet made far wider: the same scale. Before, half of each width was added to the farthest, so a new
		// look moved every orbit on the screen
		StarSystem::System withMoon = small;

		withMoon.count = 3;
		withMoon.bodies[2] = MakeBody(StarSystem::kMoon, "MOON", 1, 3474, 100, 100, 2732);

		StarSystem::System widerMoon = withMoon;

		widerMoon.bodies[2].sizeKm = 5268;

		StarSystem::System widerBoth = small;

		widerBoth.bodies[0].sizeKm = 1900000;
		widerBoth.bodies[1].sizeKm = 140000;
		Check(host::StarOrbit_TrueScale(widerMoon) == host::StarOrbit_TrueScale(withMoon) && host::StarOrbit_TrueScale(widerBoth) == host::StarOrbit_TrueScale(small),
		      "a wider moon, and a wider star and planet: the same scale (" + std::to_string(host::StarOrbit_TrueScale(widerMoon)) + " and " +
		      std::to_string(host::StarOrbit_TrueScale(withMoon)) + " with the moon, " + std::to_string(host::StarOrbit_TrueScale(widerBoth)) + " and " +
		      std::to_string(host::StarOrbit_TrueScale(small)) + " without)");

		// a star alone at the middle has no orbit to fit: its own half-width is, so it still shows
		StarSystem::System alone = small;

		alone.count = 1;
		Check(fabs(host::StarOrbit_TrueScale(alone) - host::kStarOrbitFit / (1000000.0 / 2.0)) < 1e-12,
		      "a star alone at the middle: its half-width (500,000 km) is drawn at the view's 30,000 mm (" + std::to_string(host::StarOrbit_TrueScale(alone)) + ")");

		StarSystem::System empty = {};

		Check(host::StarOrbit_TrueScale(empty) == 0.0, "no bodies: no scale");
	}

	// THE DRAWING, THE SMALL SYSTEM AT THE TRUE SCALE: the planet's circle round the star, worked by hand
	{
		host::StarOrbitLook look;

		look.trueScale = host::StarOrbit_TrueScale(small);

		std::vector<host::TrackLine> lines;
		std::vector<host::StarOrbitTriangle> triangles;

		host::StarOrbit_Draw(small, host::StarOrbit_Clock(small, 0), look, &lines, &triangles);

		// 160 for its ring, 2 for its node line and tick, 6 for its two crosses; 8 triangles a body
		Check(lines.size() == 160 + 2 + 6 && triangles.size() == 16, "the planet's ring, node line, tick and two crosses (168 lines); two solids (16 triangles)");

		double const radius = 1000.0 * 1000.0 * look.trueScale;   // the circle's radius, in millimetres
		bool round = lines.size() >= 160;

		for (size_t i = 0; round && i < 160; i++)
		{
			double const r = Length(lines[i].from[0], lines[i].from[1], lines[i].from[2]);

			round = fabs(r - radius) <= 1.5 && lines[i].from[1] == 0 && lines[i].colour == 0xFFC86432u;
		}

		Check(round, "every point of its ring is its radius from the star (" + std::to_string((long long)radius) + " mm), on the flat (y 0), in its colour");

		// a circle on the flat: its node line runs through the star, from one side of the ring to the other
		bool const node = lines.size() > 160 && lines[160].colour == 0xFF808080u &&
		                  fabs(Length(lines[160].from[0], lines[160].from[1], lines[160].from[2]) - radius) <= 1.5 &&
		                  fabs(Length(lines[160].to[0], lines[160].to[1], lines[160].to[2]) - radius) <= 1.5 &&
		                  abs(lines[160].from[0] + lines[160].to[0]) <= 2 && abs(lines[160].from[2] + lines[160].to[2]) <= 2;

		Check(node, "its node line, grey, from one side of the ring to the other through the star");

		// the tick goes up from the rising node: up is -y in the level
		bool const tick = lines.size() > 161 && lines[161].from[0] == lines[160].to[0] && lines[161].to[1] < lines[161].from[1] - (int32_t)(radius * 0.07);

		Check(tick, "the tick at its rising node points up (-y), 8% of the radius long");

		// the star's solid at the middle; the planet's at its place on the ring
		// each solid's middle and half-width, from its corners: the most and the least of each number over its eight triangles
		auto solid = [&triangles](size_t first, double middle[3], double *half) {
			int32_t least[3] = { INT_MAX, INT_MAX, INT_MAX }, most[3] = { INT_MIN, INT_MIN, INT_MIN };

			for (size_t t = first; t < first + 8 && t < triangles.size(); t++)
			{
				for (int i = 0; i < 3; i++)
				{
					int32_t const values[3] = { triangles[t].a[i], triangles[t].b[i], triangles[t].c[i] };

					for (int32_t const v : values)
					{
						least[i] = v < least[i] ? v : least[i];
						most[i] = v > most[i] ? v : most[i];
					}
				}
			}

			for (int i = 0; i < 3; i++)
			{
				middle[i] = ((double)least[i] + (double)most[i]) / 2.0;
			}

			*half = ((double)most[0] - (double)least[0]) / 2.0;
		};
		double starMiddle[3], planetMiddle[3], starHalf = 0.0, planetHalf = 0.0;

		solid(0, starMiddle, &starHalf);
		solid(8, planetMiddle, &planetHalf);
		Check(starMiddle[0] == 0.0 && starMiddle[1] == 0.0 && starMiddle[2] == 0.0 && starHalf == (double)(int32_t)(1000000.0 / 2.0 * look.trueScale),
		      "the star's solid at the middle, at its true half-width (" + std::to_string((long long)starHalf) + " mm)");
		Check(fabs(Length(planetMiddle[0], planetMiddle[1], planetMiddle[2]) - radius) <= 1.5 && planetMiddle[1] == 0.0 && planetHalf == 300.0,
		      "the planet's solid on its ring, on the flat; too small to see at its true width, so 300 mm (the eye not known)");
	}

	// TAO 3: THE BIGGEST SYSTEM THE READER LETS THROUGH, the eye near and far: every number drawn inside the view's room, none wrapped or lost
	{
		{
			for (int far = 0; far < 2; far++)
			{
				host::StarOrbitLook look;

				look.trueScale = host::StarOrbit_TrueScale(biggestRead);
				look.eyeKnown = true;
				look.eye[0] = far ? host::kStarOrbitMostWorld : 0;
				look.eye[1] = far ? -host::kStarOrbitMostWorld : 0;
				look.eye[2] = far ? host::kStarOrbitMostWorld : 0;

				std::vector<host::TrackLine> lines;
				std::vector<host::StarOrbitTriangle> triangles;
				int64_t const clocks[] = { host::StarOrbit_Clock(biggestRead, 0), host::StarOrbit_Clock(biggestRead, INT64_MAX) };
				double mostLine = 0.0, mostCorner = 0.0;

				for (int64_t const clock : clocks)
				{
					host::StarOrbit_Draw(biggestRead, clock, look, &lines, &triangles);
				}

				for (host::TrackLine const &line : lines)
				{
					for (int i = 0; i < 3; i++)
					{
						mostLine = fabs((double)line.from[i]) > mostLine ? fabs((double)line.from[i]) : mostLine;
						mostLine = fabs((double)line.to[i]) > mostLine ? fabs((double)line.to[i]) : mostLine;
					}
				}

				for (host::StarOrbitTriangle const &t : triangles)
				{
					for (int i = 0; i < 3; i++)
					{
						mostCorner = fabs((double)t.a[i]) > mostCorner ? fabs((double)t.a[i]) : mostCorner;
						mostCorner = fabs((double)t.b[i]) > mostCorner ? fabs((double)t.b[i]) : mostCorner;
						mostCorner = fabs((double)t.c[i]) > mostCorner ? fabs((double)t.c[i]) : mostCorner;
					}
				}

				std::string const how = std::string("true scale") + (far ? ", the eye at the world's far corner" : ", the eye at the middle");

				Check(lines.size() == 2 * 16 * 168 && triangles.size() == 2 * 16 * 8, how + ": every body drawn, at both clocks");
				// the true scale draws the farthest any body gets at the room's edge (the ticks and crosses a little past it)
				double const room = 1.1 * host::kStarOrbitFit;

				Check(mostLine <= room,
				      how + ": every line inside the view's room, the ticks and crosses included (farthest " + std::to_string((long long)mostLine) + " mm)");
				Check(mostCorner < (double)host::kStarOrbitMostWorld && mostCorner <= room + (far ? 4.0e7 : room),
				      how + ": every solid's corner inside its room too (farthest " + std::to_string((long long)mostCorner) + " mm)");
			}
		}
	}

	printf("%d checks, %d failed\n", checks, checksFailed);
	return checksFailed == 0 ? 0 : 1;
}
