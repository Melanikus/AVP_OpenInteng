// star_edit.cpp: see star_edit.h. Written 2026-12-08 for the AvP port. AVP_OpenInteng's own code: see License.txt,
// "AVP_OpenInteng's own code".

#include "star_edit.h"

#include <algorithm>   // std::find: a picture listed once in the Picture drop-down
#include <math.h>
#include <stdint.h>
#include <string.h>

#include <functional>
#include <memory>      // std::shared_ptr: a planet's ring in hand, shared by its two forms
#include <string>
#include <vector>

#include "avpx_data.h"
#include "dialogs.h"
#include "level_file.h"
#include "level_objects.h"     // LevelObjects_OpenForEdit
#include "level_view.h"        // FlyCamera, FlyCamera_Hold
#include "star_air.h"          // StarAir_Choices, StarAir_Set: a planet's or a moon's air, the settings form's air section
#include "star_draft.h"        // StarDraft: the draft, and which level it is for
#include "sky_ring.h"          // SkyRing::kMaterials: which rows of the rings' list are the game's own
#include "star_orbit_sums.h"   // StarOrbit_TakeRecord: the record the game takes
#include "star_home.h"         // StarHome_Get: where the map stands, to aim the ground view again after a take-back moves it
#include "star_ring.h"         // StarRing_...: a planet's ring, the settings form's ring section and its own form
#include "ground_proof_view.h" // GroundInset_AimAgain
#include "star_home.h"         // StarHome_ReadDegrees, StarHome_DegreesWords: degrees typed and said as the home's are
#include "star_proof_view.h"   // the draft drawn, and the selection in it
#include "sun_light.h"         // the game's sky: its sun (SunLight_IsOn, SunLight_Set, SunLight_KeepSky), the system put on, and its one clock


namespace
{
	// THE NUMBERS A NEW BODY GETS (star_edit.h), each said: real, or picked
	// A new system's pace: real time, one system hour a real hour (star_system.h kMostPace), so Sky Map, the other modes and the game all run
	// the system at 1 second a second (asked for 2026-12-14: "when I go to light placement and in game the system is not running 1 sec per
	// sec, it's much faster"; it was a real minute an hour, 60 times as fast). Sky Map's P plays it faster when asked
	int const kNewPace = StarSystem::kMostPace;
	// The star a new one is: "G, OUR SUN" (StarKindNumber's row 4)
	int const kOurSunRow = 4;
	// Our sun's and the Earth's mass times the constant of gravity (m^3/s^2: the IAU's and the IERS's nominal numbers), for Kepler's law. Real
	double const kSunGM = 1.32712440018e20;
	double const kEarthGM = 3.986004418e14;
	double const kEarthWidthKm = 12742.0;
	// The Earth's distance from the sun, km (the IAU's astronomical unit). Real
	double const kAuKm = 149597870.7;
	// Our Moon's distance from the Earth, km. Real
	double const kMoonKm = 384400.0;
	// Each new planet 1.6 times farther out than the farthest before it (and each new moon of a planet). Picked, near the spacing of our own planets
	double const kNextOrbit = 1.6;
	// Sky Map's start view: this many times the orbit a new planet would take, from the middle (the ask, 2026-12-14: 1.3)
	double const kStartPastNewOrbit = 1.3;
	// How far out a new orbit is at least, in its parent's and its own half-widths added: 3. Picked, well clear of the reader's own rule (just clear)
	double const kClearWidths = 3.0;
	// A BINARY: its two stars kBinaryWidths times their half-widths added apart (picked: well apart, as most close pairs are), never nearer than
	// kBinaryLeast times; and a planet round them at least kAroundBinary times that distance out (real: Holman and Wiegert, 1999, give about 2.3 times
	// for a pair on circles; 3 keeps a margin)
	double const kBinaryWidths = 10.0;
	double const kBinaryLeast = 5.0;
	double const kAroundBinary = 3.0;
	// A PLANET PUSHED OUT OF A STAR'S WAY (added 2026-12-14, a proof; his words that day: "Give a warning message "This star would be larger than the
	// orbits of the planets, expand their orbits to match?" [Yes/Cancel] we don't want to deal with planets inside stars"): his question, word for word;
	// and how far past what it must clear a pushed planet's closest point goes: a tenth (OUR margin, picked 2026-12-14 for the proof, so a pushed orbit
	// isn't drawn grazing the star; his to change)
	char const kPushQuestion[] = "This star would be larger than the orbits of the planets, expand their orbits to match?";
	double const kPushedRoom = 1.1;
	// A NEW BINARY'S LEAN (added 2026-12-14, asked for: a second star added puts the pair on orbits 45 degrees out of the planets' flat): the two
	// stars' inclination when the second one is added, in hundredths of a degree. Only the add sets it; a pair's orbit typed or dragged keeps its own
	int32_t const kNewBinaryTilt = 4500;

	// A PLANET'S AND A MOON'S LOOKS (Edit's types): width in km, colour, day in hundredths of an hour (planets only; a moon's day is its turn, as our
	// Moon's), axis tilt in hundredths of a degree. Each modelled on the body named: real widths, days and tilts; the colours picked to read on Sky Map.
	// A picture (the record's picture name) comes with the planets' pictures (slice 4); a look keeps the one the body has. Its density, in grams a cubic
	// centimetre, the body named's real one: the record holds no mass, so a planet's is its width's volume at its look's density (PlanetGM, below)
	struct Look
	{
		char const *name;
		int widthKm;
		int red, green, blue;
		int day;
		int axisTilt;
		double density;
		// ITS PICTURES (added 2026-12-14): the name of the picture it wears, or of its several ("ice-volcanic" names ice-volcanic-1 to -4), each a
		// file graphics/AvPx/planets/<name>.dds in the game's folder and the record's picture name (star_system.h PictureNameIsGood). A NEW KIND IS ONE ROW
		// HERE AND ITS PICTURE FILES. A look of several gives each body one of them by its number (StarEdit_PictureOf), so two moons of one look differ
		char const *picture;
		int pictures;   // 1: the picture named; more: that many, -1 up
	};

	Look const kPlanetLooks[] =
	{
		{ "ROCKY, AS THE EARTH",          12742, 70, 110, 190, 2393, 2344, 5.51, "p1", 1 },
		{ "DESERT, AS MARS",              6779, 200, 110, 70, 2462, 2519, 3.93, "p2", 1 },
		{ "ICE, AS A FROZEN EARTH",       12742, 215, 228, 240, 2393, 2344, 5.51, "p3", 1 },
		{ "GAS GIANT, AS JUPITER",        139820, 210, 170, 130, 993, 313, 1.33, "p4", 1 },
		{ "ICE GIANT, AS NEPTUNE",        49244, 90, 130, 230, 1611, 2832, 1.64, "p5", 1 },
		// THE FOUR KINDS OF 2026-12-14 (the ask that day: "4 types and texture pickers for those"), in both lists, planet and moon (our choice: the
		// asks name worlds, and nothing stops a small iron planet). Their widths, colours, days, tilts and densities are ours, picked 2026-12-14 to
		// read apart from the others: each colour its pictures' own, and no colour the same as another look's in its list (a look is known by it)
		{ "ICE VOLCANIC",                 9000, 190, 215, 235, 1800, 1200, 2.40, "ice-volcanic", 4 },
		{ "METHANE OCEANS",               10500, 200, 150, 90, 3000, 2000, 2.00, "methane-oceans", 4 },
		{ "IRON MOON",                    7000, 120, 110, 105, 2000, 500, 7.80, "iron-moon", 4 },
		{ "STREAKED ICE",                 8000, 225, 200, 175, 2600, 300, 2.60, "streaked-ice", 4 },
		// THE FOUR KINDS OF THE SECOND ROUND, 2026-12-14 (the ask that day: "The rest of textures not deleted and it's planet types are in"), in
		// both lists as the first four; names and numbers ours, picked that day. SALT FLATS has three pictures. EYEBALL WORLD's pictures are
		// turned so the middle of the charred half is the picture's middle column (longitude 0), the side to face what it goes round; its day is
		// not 0 (the game's reader refuses a home that doesn't spin), so keeping one face to it is the geosynchronous flag's
		{ "SULPHUR CLOUDS, AS VENUS",     12104, 230, 200, 120, 583200, 17740, 5.24, "sulphur-venus", 4 },
		{ "EYEBALL WORLD",                11000, 160, 120, 100, 2400, 0, 5.00, "eyeball-world", 4 },
		{ "CARBON TAR",                   8500, 60, 50, 45, 2200, 900, 3.00, "carbon-tar", 4 },
		{ "SALT FLATS",                   6000, 235, 230, 220, 2800, 1500, 3.50, "salt-flats", 3 },
	};
	Look const kMoonLooks[] =
	{
		{ "ROCKY GREY, AS OUR MOON",      3474, 170, 170, 170, 0, 0, 3.34, "m1", 1 },
		{ "ICE, AS EUROPA",               3122, 220, 210, 190, 0, 0, 3.01, "m2", 1 },
		{ "VOLCANIC, AS IO",              3643, 230, 210, 100, 0, 0, 3.53, "m3", 1 },
		{ "BIG AND ICY, AS GANYMEDE",     5268, 150, 140, 130, 0, 0, 1.94, "m4", 1 },
		// the four kinds of 2026-12-14 as moons (ours, as above): moon-sized, modelled on Enceladus, Titan and Europa where one is like them
		{ "ICE VOLCANIC",                 504, 190, 215, 235, 0, 0, 1.61, "ice-volcanic", 4 },
		{ "METHANE OCEANS",               5150, 200, 150, 90, 0, 0, 1.88, "methane-oceans", 4 },
		{ "IRON MOON",                    1500, 120, 110, 105, 0, 0, 7.00, "iron-moon", 4 },
		{ "STREAKED ICE",                 3122, 225, 200, 175, 0, 0, 3.01, "streaked-ice", 4 },
		// the second round's four as moons (ours, as above)
		{ "SULPHUR CLOUDS, AS VENUS",     2500, 230, 200, 120, 0, 0, 3.00, "sulphur-venus", 4 },
		{ "EYEBALL WORLD",                4000, 160, 120, 100, 0, 0, 3.30, "eyeball-world", 4 },
		{ "CARBON TAR",                   2000, 60, 50, 45, 0, 0, 2.00, "carbon-tar", 4 },
		{ "SALT FLATS",                   1800, 235, 230, 220, 0, 0, 2.50, "salt-flats", 3 },
	};
	int const kPlanetLookCount = (int)(sizeof(kPlanetLooks) / sizeof(kPlanetLooks[0]));
	int const kMoonLookCount = (int)(sizeof(kMoonLooks) / sizeof(kMoonLooks[0]));

	double const kEarthDensity = 5.51;   // grams a cubic centimetre

	// A PLANET'S DENSITY: its look's, known by the look's colour (whatever width it has been given; a planet painted by hand in a look's very colour
	// is taken for that look), else by its width, as real worlds go: from
	// 100,000 km a gas giant's (Jupiter's 1.33), from 30,000 km an ice giant's (Neptune's 1.64), else a rocky world's (the Earth's). Worlds more than
	// about twice the Earth's width are mostly gas or ice
	double DensityOf(StarSystem::Body const &planet)
	{
		for (int i = 0; i < kPlanetLookCount; i++)
		{
			if (planet.red == kPlanetLooks[i].red && planet.green == kPlanetLooks[i].green && planet.blue == kPlanetLooks[i].blue)
			{
				return kPlanetLooks[i].density;
			}
		}

		return planet.sizeKm >= 100000 ? 1.33 : (planet.sizeKm >= 30000 ? 1.64 : kEarthDensity);
	}

	// A planet's mass times the constant of gravity (m^3/s^2): its width's volume at its density, from the Earth's
	double PlanetGM(StarSystem::Body const &planet)
	{
		double const ratio = (double)planet.sizeKm / kEarthWidthKm;

		return kEarthGM * ratio * ratio * ratio * DensityOf(planet) / kEarthDensity;
	}

	size_t const kRecordHeading = 12;   // every record starts with its name and length; the body after it is the reader's

	// THE DRAFT (star_edit.h, A STAR ALONE IS A DRAFT): held for the level it was made on (star_draft.h has the rule), let go when the system is written
	host::StarDraft theDraft;
	StarSystem::System draftLetGo = {};   // a draft let go because its level had gone, until the editor has said so (StarEdit_DraftLetGo)
	bool draftLetGoWaits = false;

	// The draft for the level open now. A draft made on another level is let go by this (star_draft.h): the star view is told, and it is kept to be said
	StarSystem::System const *DraftNow(OpenLevelFile const *open)
	{
		StarSystem::System const *const held = theDraft.For(open);
		StarSystem::System gone = {};

		if (theDraft.TakeLetGo(&gone))
		{
			draftLetGo = gone;
			draftLetGoWaits = true;
			host::StarProof_DraftChanged();
		}

		return held;
	}

	// Words for the status line: a double quote in them would end the harness's quoted status field, so each is said as a single one (the game's own
	// reasons quote names, and a body's name is the record's, hostile). As star_home.cpp's
	std::string StatusSafe(std::string words)
	{
		for (char &c : words)
		{
			c = (c == '"') ? '\'' : c;
		}

		return words;
	}

	std::string NameOf(StarSystem::System const &system, int body)
	{
		if (body < 0 || body >= system.count || body >= StarSystem::kMostBodies)
		{
			return "body " + std::to_string((long long)body);
		}

		char const *const name = system.bodies[body].name;

		return StatusSafe(std::string(name, strnlen(name, sizeof(system.bodies[body].name))));
	}

	void PutName(char *field, std::string const &name)
	{
		memset(field, 0, StarSystem::kNameBytes);
		memcpy(field, name.data(), name.size() < (size_t)StarSystem::kNameBytes - 1 ? name.size() : (size_t)StarSystem::kNameBytes - 1);
	}

	bool NameUsed(StarSystem::System const &system, std::string const &name)
	{
		for (int i = 0; i < system.count && i < StarSystem::kMostBodies; i++)
		{
			if (std::string(system.bodies[i].name, strnlen(system.bodies[i].name, sizeof(system.bodies[i].name))) == name)
			{
				return true;
			}
		}

		return false;
	}

	// A new body's name: STAR 1, PLANET 2, MOON 3 (its number from 1), the next number free, so no two bodies share a name (the game's
	// pulsar stand-in, named by its launch words, takes a body by its name)
	std::string NewName(StarSystem::System const &system, char const *what, int from)
	{
		for (int n = from; n < from + 1000; n++)
		{
			std::string const name = std::string(what) + " " + std::to_string((long long)n);

			if (!NameUsed(system, name))
			{
				return name;
			}
		}

		return std::string(what);
	}

	// A STAR KIND (layout 3): a star, a black hole (the sun only) or a pulsar. Every rule here that counts the system's stars counts all three: one
	// middle, a binary at most, a planet goes round them, the last of them is never taken out while planets remain
	bool IsStarKind(int kind)
	{
		return kind == StarSystem::kStar || kind == StarSystem::kBlackHole || kind == StarSystem::kPulsar;
	}

	bool IsStar(StarSystem::System const &system, int body)
	{
		return body >= 0 && body < system.count && IsStarKind(system.bodies[body].kind);
	}

	std::vector<int> StarsOf(StarSystem::System const &system)
	{
		std::vector<int> stars;

		for (int i = 0; i < system.count && i < StarSystem::kMostBodies; i++)
		{
			if (IsStarKind(system.bodies[i].kind))
			{
				stars.push_back(i);
			}
		}

		return stars;
	}

	// A star's mass, in our sun's: its kind's when it is one of the kinds (its heat and width the kind's own, as the editor makes it), else our sun's
	double MassSunsOf(StarSystem::Body const &star)
	{
		for (int row = 0; row < StarSystem::kStarKinds; row++)
		{
			StarSystem::StarKind const &kind = StarSystem::StarKindNumber(row);

			if (star.heat == kind.heat && star.sizeKm == StarSystem::WidthKmOf(kind))
			{
				return kind.massSuns;
			}
		}

		return 1.0;
	}

	double StarsMassSuns(StarSystem::System const &system)
	{
		double mass = 0.0;

		for (int star : StarsOf(system))
		{
			mass += MassSunsOf(system.bodies[star]);
		}

		return mass > 0.0 ? mass : 1.0;
	}

	// KEPLER'S LAW: one turn round a mass (times the constant of gravity, m^3/s^2) at this mean distance (km), in hundredths of an hour; 0 when it would
	// be under one hundredth or past the record's most (then the caller refuses it)
	int TurnHundredths(double meanKm, double gm)
	{
		double const metres = meanKm * 1000.0;
		double const seconds = 2.0 * StarSystem::kPi * sqrt(metres * metres * metres / gm);
		double const hundredths = seconds / 36.0 + 0.5;

		return (hundredths >= 1.0 && hundredths <= (double)StarSystem::kMostHundredths) ? (int)hundredths : 0;
	}

	// A distance in km into the record's thousands of km, rounded, at least 1
	int Thousands(double km)
	{
		double const thousands = km / 1000.0 + 0.5;

		return thousands < 1.0 ? 1 : (thousands > (double)StarSystem::kMostRadius ? StarSystem::kMostRadius : (int)thousands);
	}

	// Where a new body starts on its orbit: each a little over a third of a turn on from the one before (by its number), so new bodies don't line up
	int StartAngleFor(int body)
	{
		return (body * 13700) % 36000;
	}

	// A BINARY'S TWO STARS PLACED (star_edit.h): apart by `apartKm`, each on its circle round the middle as far out as the other's share of their two
	// masses, half a turn apart, both on the one turn Kepler's law gives for the two masses. False, with *why, when a planet round the middle would be
	// nearer than kAroundBinary times that distance, or the turn can't be held
	bool PlaceBinary(StarSystem::System *system, int a, int b, double apartKm, std::string *why)
	{
		StarSystem::Body &one = system->bodies[a];
		StarSystem::Body &two = system->bodies[b];
		double const massA = MassSunsOf(one), massB = MassSunsOf(two);
		double const leastKm = kBinaryLeast * ((double)one.sizeKm + (double)two.sizeKm) / 2.0;

		if (apartKm < leastKm)
		{
			*why = "the two stars would be too near each other (they must be at least " + std::to_string((long long)Thousands(leastKm)) +
				" thousand km apart)";
			return false;
		}

		for (int i = 0; i < system->count; i++)
		{
			StarSystem::Body const &body = system->bodies[i];

			if (!IsStarKind(body.kind) && body.parent < 0 && (double)body.closest * 1000.0 < kAroundBinary * apartKm)
			{
				*why = NameOf(*system, i) + " is too near the pair: a planet round a binary must come no nearer than " +
					std::to_string((long long)Thousands(kAroundBinary * apartKm)) + " thousand km (Edit it farther out, or remove it, first)";
				return false;
			}
		}

		int const turn = TurnHundredths(apartKm, (massA + massB) * kSunGM);

		if (turn == 0)
		{
			*why = "the pair's turn round each other would be past 20 million hours";
			return false;
		}

		one.closest = one.farthest = Thousands(apartKm * massB / (massA + massB));
		two.closest = two.farthest = Thousands(apartKm * massA / (massA + massB));
		one.parent = two.parent = -1;
		one.turn = two.turn = one.realTurn = two.realTurn = turn;
		one.startAngle = 0;
		two.startAngle = 18000;
		one.closestAngle = two.closestAngle = 0;
		one.tilt = two.tilt = one.node = two.node = 0;
		return true;
	}

	// The pair's distance apart now (km): the sum of their two circles' radii
	double BinaryApartKm(StarSystem::System const &system, int a, int b)
	{
		return ((double)system.bodies[a].closest + (double)system.bodies[b].closest) * 1000.0;
	}

	// A body's own numbers made as the record holds them for a new body, the rest 0 (no picture)
	// A new planet's or moon's magnetic field, once its own numbers are set: as a body starts with one (StarSystem::FieldWhenNotSaid); and its
	// cloud strength, as a body starts with one (StarSystem::CloudsWhenNotSaid: as the clouds were before it)
	void StartField(StarSystem::Body *body)
	{
		bool const on = StarSystem::FieldWhenNotSaid(body->kind, body->day, body->airKind);

		body->field = on ? 1 : 0;
		body->fieldStrength = on ? StarSystem::kEarthField : 0;
		body->cloudStrength = StarSystem::CloudsWhenNotSaid(body->kind);
	}

	StarSystem::Body NewBody(int kind, std::string const &name, int parent)
	{
		StarSystem::Body body = {};

		body.kind = kind;
		PutName(body.name, name);
		body.parent = parent;
		body.used = true;
		return body;
	}

	void TakeStarKind(StarSystem::Body *star, int row)
	{
		StarSystem::StarKind const &kind = StarSystem::StarKindNumber(row);

		star->sizeKm = StarSystem::WidthKmOf(kind);
		star->heat = kind.heat;
		star->red = kind.red;
		star->green = kind.green;
		star->blue = kind.blue;
	}

	// A planet's or a moon's turn round its parent by Kepler's law, at the mean of its closest and farthest points; false when it can't be held
	bool TurnByKepler(StarSystem::System const &system, StarSystem::Body *body)
	{
		double const meanKm = ((double)body->closest + (double)body->farthest) * 500.0;
		double gm = StarsMassSuns(system) * kSunGM;

		if (body->parent >= 0 && IsStarKind(system.bodies[body->parent].kind))
		{
			gm = MassSunsOf(system.bodies[body->parent]) * kSunGM;   // round one star (a record made elsewhere may have it): that star's mass
		}
		else if (body->parent >= 0)
		{
			gm = PlanetGM(system.bodies[body->parent]);   // the planet's mass from its width, at its kind's density (the record holds no mass)
		}

		int const turn = TurnHundredths(meanKm, gm);

		if (turn == 0)
		{
			return false;
		}

		body->turn = body->realTurn = turn;

		if (body->kind == StarSystem::kMoon)
		{
			body->day = turn;   // a moon turns once a turn, as our Moon does (one face always to its planet)
		}

		return true;
	}

	// A BODY'S TURN AFTER ITS ORBIT, OR ITS PLANET, CHANGES. Kepler's law scales the turn the record already has by `factor`: (new mean distance / old)
	// to the power 1.5 round the same mass, or (old width / new) to the power 1.5 for a moon round a planet made wider at the same density. So the mass
	// the map's own turn implies is kept: the record holds no mass, and this editor's guess (TurnByKepler: a planet at the Earth's density) can be far
	// off; a gas giant's is about a quarter of it, and the binary map's giant came out 4.17 times Jupiter's, which made its moon, moved out, go round
	// faster. The real turn scales the same way, so a map maker's speed-up is kept (held to the record's 1 to kMostSpeedUp times). A moon that kept one
	// face to its planet still does. A body with no turn yet (a new one, or one standing still), or no factor, gets Kepler's law from the editor's own
	// guess. False when the turn can't be held (past 20 million hours), the body left as it was
	bool RetimeBody(StarSystem::System const &system, StarSystem::Body *body, double factor)
	{
		if (body->turn <= 0 || !(factor > 0.0))
		{
			return TurnByKepler(system, body);
		}

		double const real = (double)(body->realTurn > 0 ? body->realTurn : body->turn) * factor;   // a real turn not said (layout 1): its turn is taken as real
		double const shown = (double)body->turn * factor;

		if (!(real < (double)StarSystem::kMostHundredths))
		{
			return false;
		}

		int64_t realNow = (int64_t)(real + 0.5), shownNow = (int64_t)(shown + 0.5);

		realNow = realNow < 1 ? 1 : realNow;
		shownNow = shownNow < 1 ? 1 : shownNow;
		shownNow = (shownNow * StarSystem::kMostSpeedUp < realNow) ? (realNow + StarSystem::kMostSpeedUp - 1) / StarSystem::kMostSpeedUp : shownNow;   // at most 100 times faster
		shownNow = (shownNow > realNow) ? realNow : shownNow;   // never slowed

		if (body->kind == StarSystem::kMoon && body->day == body->turn)
		{
			body->day = (int)shownNow;   // one face to its planet, kept
		}

		body->turn = (int)shownNow;
		body->realTurn = (int)realNow;
		return true;
	}

	// A PLANET'S MASS CHANGED (its width, or its kind's density with its look): the moons going round it have their turns scaled by Kepler's law,
	// (mass before / mass now) to the power 0.5 (RetimeBody: the mass the map's own turns imply changes by that ratio, no more)
	void RetimeItsMoons(StarSystem::System *system, int planet, StarSystem::Body const &before)
	{
		double const gmBefore = PlanetGM(before), gmNow = PlanetGM(system->bodies[planet]);

		if (system->bodies[planet].kind != StarSystem::kPlanet || !(gmBefore > 0.0) || !(gmNow > 0.0) || gmBefore == gmNow)
		{
			return;
		}

		for (int i = 0; i < system->count && i < StarSystem::kMostBodies; i++)
		{
			if (system->bodies[i].kind == StarSystem::kMoon && system->bodies[i].parent == planet)
			{
				RetimeBody(*system, &system->bodies[i], sqrt(gmBefore / gmNow));
			}
		}
	}

	// A STAR'S MASS CHANGED (its kind or its width, as the game's table of kinds gives a mass): the planets going round it, or round the middle it is
	// part of, have their turns scaled the same way, (mass before / mass now) to the power 0.5. A binary's own pair is kept as it is (its maker's), and
	// moons go round their planets, whose mass this doesn't change. A star of no kind in the table (a pulsar, a black hole, or one set by hand) counts
	// as one sun here, as in TurnByKepler, so only a change into or out of a kind in the table re-times what goes round it
	void RetimeRoundTheStar(StarSystem::System const &before, StarSystem::System *system, int star)
	{
		double const starBefore = MassSunsOf(before.bodies[star]), starNow = MassSunsOf(system->bodies[star]);
		double const allBefore = StarsMassSuns(before), allNow = StarsMassSuns(*system);

		for (int i = 0; i < system->count && i < StarSystem::kMostBodies; i++)
		{
			StarSystem::Body &one = system->bodies[i];

			if (one.kind != StarSystem::kPlanet || (one.parent != star && one.parent >= 0))
			{
				continue;
			}

			double const massBefore = (one.parent == star) ? starBefore : allBefore;
			double const massNow = (one.parent == star) ? starNow : allNow;

			if (massBefore > 0.0 && massNow > 0.0 && massBefore != massNow)
			{
				RetimeBody(*system, &one, sqrt(massBefore / massNow));
			}
		}
	}

	// PLANETS PUSHED OUT OF A STAR'S WAY (kPushQuestion): every planet going round the middle whose closest point is no farther out than it must clear,
	// the star's and its own half-widths added (starWidthKm, a star standing at the middle) or leastKm (round a binary pair), gets a bigger orbit of the
	// same shape: its closest and farthest points made farther by the same share, its closest point kPushedRoom past what it must clear; its tilt, node
	// and angles kept, and its moons go round it as before. Its turn by Kepler's law for the bigger orbit (RetimeBody). *words: each one pushed, from
	// and to. False, with *why and the system part done, when an orbit would be past the record's farthest (kMostRadius) or its turn can't be held
	bool PushPlanetsOut(StarSystem::System *system, double starWidthKm, double leastKm, std::string *words, std::string *why)
	{
		for (int i = 0; i < system->count && i < StarSystem::kMostBodies; i++)
		{
			StarSystem::Body &planet = system->bodies[i];
			double const halves = (starWidthKm + (double)planet.sizeKm) / 2.0;
			double const clearKm = (halves > leastKm) ? halves : leastKm;

			if (IsStarKind(planet.kind) || planet.parent >= 0 || planet.closest <= 0 || (double)planet.closest * 1000.0 > clearKm)
			{
				continue;   // a star, a moon (it goes with its planet), one standing still, or one clear already
			}

			int const closestNow = Thousands(clearKm * kPushedRoom);
			double const share = (double)closestNow / (double)planet.closest;
			double const farthestNow = (double)planet.farthest * share + 0.5;

			if (!(farthestNow < (double)StarSystem::kMostRadius))
			{
				*why = NameOf(*system, i) + "'s orbit can't be pushed out that far (the record holds " + std::to_string((long long)StarSystem::kMostRadius) +
					" thousand km at most)";
				return false;
			}

			int const closestWas = planet.closest;
			double const meanWas = (double)planet.closest + (double)planet.farthest;

			planet.closest = closestNow;
			planet.farthest = ((int)farthestNow > closestNow) ? (int)farthestNow : closestNow;

			if (!RetimeBody(*system, &planet, pow(((double)planet.closest + (double)planet.farthest) / meanWas, 1.5)))
			{
				*why = NameOf(*system, i) + "'s turn round the star would be past 20 million hours, pushed out that far";
				return false;
			}

			*words += (words->empty() ? "planets pushed out (closest, thousand km): " : ", ") + NameOf(*system, i) + " " +
				std::to_string((long long)closestWas) + " to " + std::to_string((long long)closestNow);
		}

		return true;
	}

	// The same record, byte for byte, as the game's own writer would write each
	bool SameRecord(StarSystem::System const &a, StarSystem::System const &b)
	{
		if (a.count < 1 || a.count != b.count || a.count > StarSystem::kMostBodies)
		{
			return false;
		}

		int const bytes = StarSystem::BytesFor(a);

		if (StarSystem::BytesFor(b) != bytes)
		{
			return false;   // one holds a ring and the other none
		}

		std::vector<unsigned char> first((size_t)bytes), second((size_t)bytes);

		return StarSystem::Write(a, first.data(), bytes) == bytes && StarSystem::Write(b, second.data(), bytes) == bytes && first == second;
	}

	// THE SYSTEM AS IT IS: the level's (the first record the game takes), else the draft held for this level, else none (count 0)
	StarSystem::System Current(bool *inLevel)
	{
		OpenLevelFile *const open = LevelObjects_OpenForEdit();
		StarSystem::System system = {};
		host::AvpxBlock block;
		bool has = false;

		*inLevel = false;

		if (open && host::AvpxData_Read(open, &block) == host::AvpxDataResult::Done && !block.damaged)
		{
			StarSystem::Reading const reading = host::StarOrbit_TakeRecord(block.records, &system, &has);

			if (has && reading.read)
			{
				*inLevel = true;
				return system;
			}
		}

		if (StarSystem::System const *const held = DraftNow(open))
		{
			return *held;
		}

		return StarSystem::System{};
	}

	int SelectedBody()
	{
		return host::StarProof_Selected();
	}

	void SetDraft(StarSystem::System const *system)
	{
		if (system)
		{
			theDraft.Set(*system, LevelObjects_OpenForEdit());
		}
		else
		{
			theDraft.Clear();
		}

		host::StarProof_DraftChanged();
	}

	// THE WRITE (star_edit.h, WRITING): the system's bytes made, read again by the game's own reader as the gate, put in place of the record the game
	// takes (or added), the level swapped in whole, and the game's sky given it at the same moment of its clock. False with *why when refused
	bool WriteToLevel(StarSystem::System const &system, std::string *why)
	{
		OpenLevelFile *const open = LevelObjects_OpenForEdit();
		host::AvpxBlock block;

		if (!open || host::AvpxData_Read(open, &block) != host::AvpxDataResult::Done || block.damaged)
		{
			*why = "the level's AvPx data can't be read";
			return false;
		}

		std::vector<char> body((size_t)StarSystem::BytesFor(system), 0);

		// a tidally locked body's day kept its turn (an orbit's change re-times its turn): what an AvPx reading layout 3 alone spins it by
		if (system.count < 1 || StarSystem::Write(host::StarEdit_LockedDays(system), reinterpret_cast<unsigned char *>(body.data()), (int)body.size()) != (int)body.size())
		{
			*why = "the system's record couldn't be made";
			return false;
		}

		// THE GAME'S CHECK: these very bytes, read by the game's own reader
		StarSystem::System after = {};
		StarSystem::Reading const reading = StarSystem::Read(body.data(), (int)body.size(), &after);

		if (!reading.read)
		{
			*why = std::string("the game would refuse it: ") + (reading.why ? reading.why : "");
			return false;
		}

		StarSystem::System taken = {};
		bool has = false;
		size_t at = block.records.size();
		StarSystem::Reading const takenReading = host::StarOrbit_TakeRecord(block.records, &taken, &has, &at);
		std::vector<host::AvpxRecord> records = block.records;
		host::AvpxRecord const record = host::AvpxData_Record(StarSystem::kRecordName, body);

		if (has && takenReading.read && at < records.size())
		{
			records[at] = record;   // in the taken record's own place
		}
		else
		{
			records.push_back(record);   // a level with no system the game takes: a new one, which it then takes (the ones before it it refuses)
		}

		// the game's clock as it is now, read BEFORE the write: the level swapped in may put its system on again, which starts the clock again
		int64_t const clock = SunLight_SystemClockNow();
		bool const held = SunLight_SystemClockHeld();

		if (host::AvpxData_Write(open, records, why) != host::AvpxDataResult::Done)
		{
			*why = "the level wasn't changed: " + *why;
			return false;
		}

		// THE SYSTEM ON THE GAME'S SKY, as a level's own system is put on as it opens (projload.cpp, PutOnTheLevelsSystem): the sky as it is kept
		// first, then a sun put up if none is on (the human sun's strength: the system says where its star stands and what colour it is, not how
		// strong its light is), then the system. A level with no sun of its own (a fresh Colony) had none on, and the system's star stood on a
		// night sky at noon. Then the clock as it was read before the write
		SunLight_KeepSky();

		if (!SunLight_IsOn())
		{
			SunLight_Set(SunSums::HumanSun());
		}

		SunLight_SetSystem(&after);
		SunLight_SystemClockSet(clock);
		SunLight_SystemClockHold(held);
		return true;
	}

	// ONE STEP OF UNDO (added 2026-12-12: the team's Sky Map bug 2 of that day, "Ctrl+Z after a kept body drag changes nothing", while Ctrl+Z after
	// a gizmo's move on the other screens takes the move back, gizmo_screen.cpp). Every Sky Map change is kept by Keep, below, so the last one is
	// remembered there: the system before it and after it, whether the one before was in the level, the body selected before it, and the level it
	// was made on (which open, and which swap of it: its LevelIdentity, level_file.h). StarEdit_TakeBack keeps the system before it again. One step, as
	// the gizmos' Ctrl+Z (our choice, 2026-12-12): once taken back it's gone, and the change before it isn't taken back
	struct LastChange
	{
		bool ready = false;
		LevelIdentity madeOn;
		StarSystem::System before = {};
		bool beforeInLevel = false;
		int beforeSelected = -1;
		StarSystem::System after = {};
		host::StarAirWinds windsBefore;     // the winds before it (star_air.h): Ctrl+Z gives a removed body its wind back
		std::vector<int> renumbered;        // a removal's new numbers (StarEditDone::renumbered); empty: none
	};

	LastChange lastChange;

	// the last change of the level's records (StarEdit_RecordsChanged); of it and lastChange only the newer is ready
	struct LastRecords
	{
		bool ready = false;
		LevelIdentity madeOn;
		std::vector<host::AvpxRecord> before;
		std::vector<host::AvpxRecord> after;
	};

	LastRecords lastRecords;

	// A change was made on the level at hand: the same open and the same swap of it; or on no level, with none at hand now (as before, by the file's address and generation)
	bool OnTheLevelOf(LevelIdentity const &madeOn, OpenLevelFile const *open)
	{
		LevelIdentity const now = open ? open->Identity() : LevelIdentity();

		return SameLevel(madeOn, now) || (madeOn.open == 0 && now.open == 0);
	}

	bool SameRecords(std::vector<host::AvpxRecord> const &a, std::vector<host::AvpxRecord> const &b)
	{
		bool same = a.size() == b.size();

		for (size_t i = 0; same && i < a.size(); i++)
		{
			same = a[i].kind == b[i].kind && a[i].bytes == b[i].bytes;
		}

		return same;
	}

	// Ctrl+Z after a change of the records: written back as they were, and the system in them put on the game's sky, its clock kept
	void TakeBackTheRecords(host::StarEditHost const &editor)
	{
		OpenLevelFile *const open = LevelObjects_OpenForEdit();
		LastRecords const last = lastRecords;

		lastRecords.ready = false;   // one step, taken back or not

		if (!open || !SameLevel(open->Identity(), last.madeOn) || !SameRecords(host::StarEdit_Records(), last.after))
		{
			editor.say("Sky Map: the last change isn't taken back: the level was changed since, or another one opened");
			return;
		}

		int64_t const clock = SunLight_SystemClockNow();
		bool const held = SunLight_SystemClockHeld();
		host::StarHome const home = host::StarHome_Get(open);
		std::string why;

		if (host::AvpxData_Write(open, last.before, &why) != host::AvpxDataResult::Done)
		{
			editor.say("Sky Map: the last change isn't taken back: " + why);
			return;
		}

		if (editor.levelSwapped)
		{
			editor.levelSwapped();
		}

		StarSystem::System system = {};
		bool has = false;
		size_t at = 0;

		if (host::StarOrbit_TakeRecord(last.before, &system, &has, &at).read && SunLight_SkyBodiesUp())
		{
			SunLight_SetSystem(&system);
			SunLight_SystemClockSet(clock);
			SunLight_SystemClockHold(held);
		}

		host::StarHome const back = host::StarHome_Get(LevelObjects_OpenForEdit());

		if (back.standsOn != home.standsOn || back.homeShip != home.homeShip)
		{
			host::GroundInset_AimAgain();   // the ground view looks again from the home taken back, as after Set home
		}

		editor.say("Sky Map: the last change taken back");
	}
	bool takingBack = false;   // StarEdit_TakeBack's own keep is not a change to take back again (TakingBack holds it)

	// takingBack held true for as long as one of these lives, and false again however its keep ends: a keep that throws (bad_alloc on low memory,
	// which the editor catches and goes on from) left it true before, and every later change was then remembered as nothing to take back
	// (added 2026-12-12, from a team review of the first Ctrl+Z)
	struct TakingBack
	{
		TakingBack() { takingBack = true; }
		~TakingBack() { takingBack = false; }
		TakingBack(TakingBack const &) = delete;
		TakingBack &operator=(TakingBack const &) = delete;
	};

	// The same system: both none, or the same record byte for byte (SameRecord counts two systems with no bodies as not the same)
	bool SameSystem(StarSystem::System const &a, StarSystem::System const &b)
	{
		return (a.count == 0 && b.count == 0) || SameRecord(a, b);
	}

	// THE START SUN: the one plain star a level with no system opens Sky Map on, as StarEdit_Add makes it (the start view, added 2026-12-14). It is in
	// memory only until the first change, so the game's sky doesn't have it
	bool IsTheStartSun(StarSystem::System const &system)
	{
		host::StarEditDone const sun = host::StarEdit_Add(StarSystem::System{}, -1, host::StarEditAdd::Star);

		return sun.done && SameRecord(system, sun.system);
	}

	// A DRAFT ON THE GAME'S SKY (added 2026-12-14, from a system made from scratch: "changing to pulsar didn't show pulsar rays until I added planet"):
	// a draft is held here and never written into the level, so only a write put a system on the sky, and the sky stayed as the level's own (none)
	// while the draft changed. A draft the user changed goes on the sky as a written system does (WriteToLevel: the sky as it is kept first, a sun put
	// up if none is on, then the system, the clock as it was), and one given up (its last star taken out) comes off. Null takes it off
	void DraftOnTheSky(StarSystem::System const *draft)
	{
		if (!draft)
		{
			SunLight_SetSystem(nullptr);
			return;
		}

		int64_t const clock = SunLight_SystemClockNow();
		bool const held = SunLight_SystemClockHeld();

		SunLight_KeepSky();

		if (!SunLight_IsOn())
		{
			SunLight_Set(SunSums::HumanSun());
		}

		SunLight_SetSystem(draft);
		SunLight_SystemClockSet(clock);
		SunLight_SystemClockHold(held);
	}

	// A change kept (Keep, below): remembered for Ctrl+Z, with the system as it is now, after it. StarEdit_TakeBack's own keep leaves nothing
	void RememberTheChange(StarSystem::System const &before, bool beforeInLevel, int beforeSelected, host::StarAirWinds const &windsBefore,
		std::vector<int> const &renumbered)
	{
		lastRecords.ready = false;
		OpenLevelFile *const open = LevelObjects_OpenForEdit();
		bool afterInLevel = false;

		lastChange.ready = !takingBack;
		lastChange.madeOn = open ? open->Identity() : LevelIdentity();
		lastChange.before = before;
		lastChange.beforeInLevel = beforeInLevel;
		lastChange.beforeSelected = beforeSelected;
		lastChange.after = Current(&afterInLevel);
		lastChange.windsBefore = windsBefore;
		lastChange.renumbered = renumbered;
	}

	// The system's record taken out of the level (Ctrl+Z after the first planet wrote a draft into it): the record the game takes, out of its place,
	// every other record as it is, the level swapped in whole (AvpxData_Write), and the system taken off the game's sky. OUR LIMIT (2026-12-12): a
	// sun that write put up, for a level with none of its own (WriteToLevel), stays up until the level is opened again: nothing here takes one down
	bool TakeOutOfLevel(std::string *why)
	{
		OpenLevelFile *const open = LevelObjects_OpenForEdit();
		host::AvpxBlock block;

		if (!open || host::AvpxData_Read(open, &block) != host::AvpxDataResult::Done || block.damaged)
		{
			*why = "the level's AvPx data can't be read";
			return false;
		}

		StarSystem::System taken = {};
		bool has = false;
		size_t at = block.records.size();
		StarSystem::Reading const reading = host::StarOrbit_TakeRecord(block.records, &taken, &has, &at);

		if (!has || !reading.read || at >= block.records.size())
		{
			*why = "the level holds no system the game takes";
			return false;
		}

		std::vector<host::AvpxRecord> records = block.records;

		records.erase(records.begin() + (std::ptrdiff_t)at);

		if (host::AvpxData_Write(open, records, why) != host::AvpxDataResult::Done)
		{
			*why = "the level wasn't changed: " + *why;
			return false;
		}

		SunLight_SetSystem(nullptr);
		return true;
	}

	// SKY MAP'S OWN WORDS after a change kept (Keep): in the level, how to save it (the save Sky Map has: its bar has no File menu); as a draft,
	// what it waits for and how (shorter since 2026-12-12: the 79 letters it had left a star's two longest type names no room on the status line)
	char const kSaveWords[] = "; save with Mode > Exit, Yes";
	char const kDraftWords[] = "; a draft: right-click, Add a planet";

	// THE STATUS LINE'S ROOM, in letters: its 1,000 pixels (a window 1,008 pixels wide, less its margins) at 6.6 to 7.5 pixels a letter, as Sky
	// Map's words measured on 2026-12-12 (the harness's statuswidth), with a few to spare
	size_t const kStatusLetters = 125;

	// The letters a change's own words have (ChangeWords), between "Sky Map: " and Sky Map's words after them, in the level or as a draft
	size_t ChangeRoom(bool inLevel)
	{
		return kStatusLetters - strlen("Sky Map: ") - strlen(inLevel ? kSaveWords : kDraftWords);
	}

	// THE WINDS FOLLOW THEIR BODIES (added 2026-12-14): a removal kept numbers the bodies after it again, so their winds, held by number (star_air.h),
	// are moved with them. Before, the next body took the removed one's wind, and its own went to the body after it
	void MoveTheWinds(host::StarEditDone const &done)
	{
		if (!done.renumbered.empty())
		{
			host::StarAir_RenumberWinds(done.renumbered);
		}
	}

	// A CHANGE KEPT where it belongs (star_edit.h): a system the game would read goes into the level; a level with no system keeps a lone star (or a pair)
	// as the draft; anything else is refused in the game's words. Then the selection, and the status line. True when it was kept (written or held)
	bool Keep(host::StarEditDone const &done, bool inLevel, host::StarEditHost const &editor)
	{
		if (!done.done)
		{
			editor.say("Sky Map: " + StatusSafe(done.words));

			if (done.inABox)
			{
				host::Dialogs_Message("Sky Map: " + StatusSafe(done.words));
			}

			return false;
		}

		// NOTHING CHANGED (an Ok with every field as it was): nothing is written, the record's version isn't raised, and the level isn't marked
		// changed, so "Save changes?" has nothing to ask about
		{
			bool inLevelNow = false;

			if (SameRecord(Current(&inLevelNow), done.system))
			{
				editor.say("Sky Map: " + NameOf(done.system, done.selected) + " not changed: nothing was changed");
				return false;
			}
		}

		std::string why;
		bool beforeInLevel = false;
		StarSystem::System const before = Current(&beforeInLevel);   // for Ctrl+Z (LastChange, above)
		int const beforeSelected = SelectedBody();
		host::StarAirWinds const windsBefore = host::StarAir_Winds();   // for Ctrl+Z, as the system before

		// none left: a draft's last star taken out
		if (done.system.count == 0)
		{
			SetDraft(nullptr);
			DraftOnTheSky(nullptr);
			MoveTheWinds(done);
			RememberTheChange(before, beforeInLevel, beforeSelected, windsBefore, done.renumbered);
			editor.say("Sky Map: " + StatusSafe(done.words) + "; the level has no star system");
			return true;
		}

		StarSystem::System kept = done.system;

		kept.systemVersion = (kept.systemVersion < StarSystem::kMostHundredths) ? kept.systemVersion + 1 : kept.systemVersion;   // the record's own: the editor raises it at every change

		if (!inLevel && host::StarEdit_DraftIsGood(kept, &why))
		{
			SetDraft(&kept);
			DraftOnTheSky(&kept);
			host::StarProof_SelectInDraft(done.selected);
			MoveTheWinds(done);
			RememberTheChange(before, beforeInLevel, beforeSelected, windsBefore, done.renumbered);
			editor.say("Sky Map: " + StatusSafe(done.words) + kDraftWords);
			return true;
		}

		if (!WriteToLevel(kept, &why))
		{
			editor.say("Sky Map: " + StatusSafe(done.words) + ": not done: " + StatusSafe(why));

			if (done.inABox)
			{
				host::Dialogs_Message("Sky Map: " + StatusSafe(done.words) + ": not done: " + StatusSafe(why));
			}

			return false;
		}

		SetDraft(nullptr);

		if (editor.levelSwapped)
		{
			editor.levelSwapped();
		}

		MoveTheWinds(done);
		RememberTheChange(before, beforeInLevel, beforeSelected, windsBefore, done.renumbered);

		if (done.selected >= 0)
		{
			host::StarProof_Select(done.selected);   // the body the change made or moved, selected (the ground view stays as it was)
		}

		// the save Sky Map has, after the change's own words, which come first (changed 2026-12-12)
		editor.say("Sky Map: " + StatusSafe(done.words) + kSaveWords);
		return true;
	}

	// Reads a whole number typed in a field: digits only, at most 10, inside 0 to most
	bool ReadWhole(std::string const &text, int most, int *value)
	{
		if (text.empty() || text.size() > 10)
		{
			return false;
		}

		long long number = 0;

		for (char c : text)
		{
			if (c < '0' || c > '9')
			{
				return false;
			}

			number = number * 10 + (c - '0');
		}

		if (number > most)
		{
			return false;
		}

		*value = (int)number;
		return true;
	}
}

host::StarEditDone host::StarEdit_Add(StarSystem::System const &system, int selected, StarEditAdd what, bool pushPlanets)
{
	StarEditDone done;
	std::vector<int> const stars = StarsOf(system);

	if (system.count >= StarSystem::kMostBodies)
	{
		done.words = "the system holds 16 bodies at most: remove one first";
		return done;
	}

	StarSystem::System made = system;
	int const at = system.count;

	if (what == StarEditAdd::Star)
	{
		if (stars.size() >= 2)
		{
			done.words = "a system holds one star or a binary pair, no more";
			return done;
		}

		// A STAR, A PULSAR OR A BLACK HOLE, ALONE OR ONE OF A PAIR, IN ANY MIX (asked 2026-12-14: "Pulsar, blackholes, stars are all the same right,
		// just different shaders, there should be no rule preventing any of them single or in pairs"): a second star goes beside a black hole as
		// beside a star; its type is then picked in its form (a pulsar round the hole). The game's own limits stay, said where they bite (the
		// type's change); any number of pulsars and of black holes since 2026-12-14
		StarSystem::Body star = NewBody(StarSystem::kStar, NewName(system, "STAR", at + 1), -1);

		TakeStarKind(&star, kOurSunRow);
		made.bodies[at] = star;
		made.count = at + 1;

		if (stars.empty())
		{
			// THE FIRST STAR, standing still at the middle; a new system's header with it
			if (system.count == 0)
			{
				PutName(made.name, "NEW SYSTEM");
				made.systemVersion = 0;
				made.standsOn = 0;   // a draft's: the first planet becomes the home
				made.latitude = made.longitude = 0;
				made.start = 0;
				made.pace = kNewPace;
			}

			done.words = NameOf(made, at) + " added, standing at the system's middle (" + StarSystem::StarKindNumber(kOurSunRow).name + ")";
		}
		else
		{
			// A BINARY: both stars on circles round the middle (PlaceBinary)
			StarSystem::Body const &first = made.bodies[stars[0]];
			double const apartKm = kBinaryWidths * ((double)first.sizeKm + (double)star.sizeKm) / 2.0;
			std::string why;

			// A PLANET TOO NEAR THE PAIR: his question first (kPushQuestion), as for a star grown past its planets; asking it here too is OUR choice
			// (2026-12-14, one behaviour everywhere; his to overrule). Yes: the planets pushed out past kAroundBinary times the stars' distance apart
			for (int i = 0; i < made.count && !pushPlanets; i++)
			{
				StarSystem::Body const &body = made.bodies[i];

				if (!IsStarKind(body.kind) && body.parent < 0 && body.closest > 0 && (double)body.closest * 1000.0 < kAroundBinary * apartKm)
				{
					done.words = "no second star: " + NameOf(made, i) + " is too near the pair (" + kPushQuestion + ")";
					done.askToPush = true;
					return done;
				}
			}

			if (pushPlanets && !PushPlanetsOut(&made, 0.0, kAroundBinary * apartKm, &done.pushedWords, &why))
			{
				done.words = "no second star: " + why;
				return done;
			}

			if (!PlaceBinary(&made, stars[0], at, apartKm, &why))
			{
				done.words = "no second star: " + why;
				return done;
			}

			// both on the one leaned orbit plane: the same node and inclination keep them half a turn apart on it (PlaceBinary set node 0)
			made.bodies[stars[0]].tilt = made.bodies[at].tilt = kNewBinaryTilt;
			done.words = NameOf(made, at) + " added: " + NameOf(made, stars[0]) + " and " + NameOf(made, at) + " are a binary, " +
				std::to_string((long long)Thousands(apartKm)) + " thousand km apart, round the middle, their orbits leaned " +
				StarHome_DegreesWords(kNewBinaryTilt) + " degrees" + (done.pushedWords.empty() ? std::string() : "; " + done.pushedWords);
		}

		done.done = true;
		done.system = made;
		done.selected = at;
		return done;
	}

	if (what == StarEditAdd::Planet)
	{
		if (stars.empty())
		{
			done.words = "a planet needs a star: create the star first (right-click, Add a star)";
			return done;
		}

		// whatever is selected: a planet only ever goes round the star (or the binary), so a planet or a moon selected changes nothing (a fix of
		// 2026-12-12: it was refused, "select the star first", for a click that could only ever mean this)
		Look const &look = kPlanetLooks[0];
		StarSystem::Body planet = NewBody(StarSystem::kPlanet, NewName(system, "PLANET", at + 1), -1);
		double starsHalfKm = 0.0;

		for (int star : stars)
		{
			starsHalfKm = (double)system.bodies[star].sizeKm / 2.0 > starsHalfKm ? (double)system.bodies[star].sizeKm / 2.0 : starsHalfKm;
		}

		// the next orbit out: 1 AU, clear of the stars, clear of a binary, and past every planet's
		double outKm = kAuKm;

		outKm = (stars.size() == 2 && kAroundBinary * BinaryApartKm(system, stars[0], stars[1]) > outKm) ? kAroundBinary * BinaryApartKm(system, stars[0], stars[1]) : outKm;
		outKm = (kClearWidths * (starsHalfKm + look.widthKm / 2.0) > outKm) ? kClearWidths * (starsHalfKm + look.widthKm / 2.0) : outKm;

		for (int i = 0; i < system.count; i++)
		{
			StarSystem::Body const &other = system.bodies[i];

			if (!IsStarKind(other.kind) && other.parent < 0 && kNextOrbit * (double)other.farthest * 1000.0 > outKm)
			{
				outKm = kNextOrbit * (double)other.farthest * 1000.0;
			}
		}

		planet.sizeKm = look.widthKm;
		planet.red = look.red;
		planet.green = look.green;
		planet.blue = look.blue;
		planet.day = look.day;
		planet.axisTilt = look.axisTilt;
		planet.closest = planet.farthest = Thousands(outKm);
		planet.startAngle = StartAngleFor(at);

		if (!TurnByKepler(system, &planet))
		{
			done.words = "no planet: its turn would be past 20 million hours (the system is too big for one more)";
			return done;
		}

		StartField(&planet);
		made.bodies[at] = planet;
		made.count = at + 1;

		// the first planet or moon is the home (a draft's standsOn is a star until now)
		bool const first = made.standsOn < 0 || made.standsOn >= system.count || IsStarKind(system.bodies[made.standsOn].kind);

		if (first)
		{
			made.standsOn = at;
			made.latitude = made.longitude = 0;
		}

		done.done = true;
		done.system = made;
		done.selected = at;
		done.words = NameOf(made, at) + " added round " + (stars.size() == 2 ? std::string("the binary") : NameOf(system, stars[0])) + ", " +
			std::to_string((long long)planet.closest) + " thousand km out" + (first ? "; the map stands on it (home)" : "");
		return done;
	}

	// A MOON: round the selected planet, or round the planet the selected moon goes round (a fix of 2026-12-12: a moon selected was refused,
	// "select a planet first", so a second moon needed a click on the planet first)
	if (selected >= 0 && selected < system.count && system.bodies[selected].kind == StarSystem::kMoon && system.bodies[selected].parent >= 0 &&
		system.bodies[selected].parent < system.count)
	{
		selected = system.bodies[selected].parent;
	}

	if (selected < 0 || selected >= system.count || system.bodies[selected].kind != StarSystem::kPlanet)
	{
		done.words = "a moon goes round a planet: select a planet first (click it)";
		return done;
	}

	Look const &look = kMoonLooks[0];
	StarSystem::Body moon = NewBody(StarSystem::kMoon, NewName(system, "MOON", at + 1), selected);
	StarSystem::Body const &planet = system.bodies[selected];
	double outKm = kMoonKm;

	outKm = (kClearWidths * ((double)planet.sizeKm + look.widthKm) / 2.0 > outKm) ? kClearWidths * ((double)planet.sizeKm + look.widthKm) / 2.0 : outKm;

	for (int i = 0; i < system.count; i++)
	{
		if (system.bodies[i].parent == selected && kNextOrbit * (double)system.bodies[i].farthest * 1000.0 > outKm)
		{
			outKm = kNextOrbit * (double)system.bodies[i].farthest * 1000.0;
		}
	}

	moon.sizeKm = look.widthKm;
	moon.red = look.red;
	moon.green = look.green;
	moon.blue = look.blue;
	moon.closest = moon.farthest = Thousands(outKm);
	moon.startAngle = StartAngleFor(at);

	if (!TurnByKepler(system, &moon))
	{
		done.words = "no moon: its turn would be past 20 million hours";
		return done;
	}

	StartField(&moon);
	made.bodies[at] = moon;
	made.count = at + 1;
	done.done = true;
	done.system = made;
	done.selected = at;
	done.words = NameOf(made, at) + " added round " + NameOf(system, selected) + ", " + std::to_string((long long)moon.closest) + " thousand km out";
	return done;
}

std::vector<int> host::StarEdit_MoonsOf(StarSystem::System const &system, int body)
{
	std::vector<int> moons;

	for (int i = 0; i < system.count && i < StarSystem::kMostBodies; i++)
	{
		if (system.bodies[i].parent == body && body >= 0)
		{
			moons.push_back(i);
		}
	}

	return moons;
}

host::StarEditDone host::StarEdit_Remove(StarSystem::System const &system, int selected)
{
	StarEditDone done;

	if (selected < 0 || selected >= system.count)
	{
		done.words = "select a body first (click it), then right-click, Remove";
		return done;
	}

	std::vector<int> const stars = StarsOf(system);
	bool const written = system.standsOn >= 0 && system.standsOn < system.count && !IsStarKind(system.bodies[system.standsOn].kind);

	if (written && selected == system.standsOn)
	{
		done.words = "the map stands on " + NameOf(system, selected) + ": set home on another planet or moon first (Sky > Set home here)";
		return done;
	}

	if (IsStar(system, selected) && stars.size() == 1 && system.count > 1)
	{
		done.words = "a system needs its star: remove the planets first";
		return done;
	}

	// the body and every moon round it go; every other body is numbered again, in its order
	std::vector<bool> goes((size_t)system.count, false);

	goes[(size_t)selected] = true;

	for (int moon : StarEdit_MoonsOf(system, selected))
	{
		goes[(size_t)moon] = true;
	}

	if (written && goes[(size_t)system.standsOn])
	{
		done.words = "the map stands on a moon of " + NameOf(system, selected) + ": set home on another planet or moon first (Sky > Set home here)";
		return done;
	}

	int newNumber[StarSystem::kMostBodies];
	StarSystem::System made = system;
	int kept = 0;

	for (int i = 0; i < system.count; i++)
	{
		newNumber[i] = goes[(size_t)i] ? -1 : kept++;
	}

	made.count = 0;

	for (int i = 0; i < system.count; i++)
	{
		if (goes[(size_t)i])
		{
			continue;
		}

		StarSystem::Body body = system.bodies[i];

		body.parent = body.parent >= 0 ? newNumber[body.parent] : -1;
		made.bodies[made.count++] = body;
	}

	for (int i = made.count; i < StarSystem::kMostBodies; i++)
	{
		made.bodies[i] = StarSystem::Body{};
	}

	made.standsOn = (system.standsOn >= 0 && system.standsOn < system.count && newNumber[system.standsOn] >= 0) ? newNumber[system.standsOn] : 0;

	// one star of a binary gone: the other goes back to the middle, standing still
	if (IsStar(system, selected) && stars.size() == 2)
	{
		int const other = newNumber[stars[0] == selected ? stars[1] : stars[0]];
		StarSystem::Body &star = made.bodies[other];

		star.closest = star.farthest = 0;
		star.turn = star.realTurn = 0;
		star.startAngle = star.closestAngle = 0;
	}

	std::vector<int> const moons = StarEdit_MoonsOf(system, selected);

	// WHAT IS SELECTED AFTER IT (a fix of 2026-12-12): the body it went round (a moon's planet), as numbered now; else the home. Before, nothing new
	// was selected, so the selection kept the removed body's number: the ground view looked at a body that was gone ("body 5: the map stands on
	// it"), or at whichever body was numbered into its place
	int const parent = system.bodies[selected].parent;
	int const after = (parent >= 0 && parent < system.count && newNumber[parent] >= 0) ? newNumber[parent] : made.standsOn;

	done.done = true;
	done.system = made;
	done.renumbered.assign(newNumber, newNumber + system.count);   // the winds go with their bodies (Keep, MoveTheWinds)
	done.selected = (after >= 0 && after < made.count) ? after : -1;
	done.words = NameOf(system, selected) + (moons.empty() ? std::string() : " and its " + std::to_string((long long)moons.size()) + (moons.size() == 1 ? " moon" : " moons")) +
		" removed" + (done.selected >= 0 ? ", " + NameOf(made, done.selected) + " selected" : std::string());
	return done;
}

std::vector<std::string> host::StarEdit_Types(StarSystem::System const &system, int body)
{
	std::vector<std::string> rows;

	if (body < 0 || body >= system.count)
	{
		return rows;
	}

	int const kind = system.bodies[body].kind;

	if (IsStarKind(kind))
	{
		for (int row = 0; row < StarSystem::kStarKinds; row++)
		{
			rows.push_back(StarSystem::StarKindNumber(row).name);
		}
	}
	else if (kind == StarSystem::kPlanet)
	{
		for (int i = 0; i < kPlanetLookCount; i++)
		{
			rows.push_back(kPlanetLooks[i].name);
		}
	}
	else if (kind == StarSystem::kMoon)
	{
		for (int i = 0; i < kMoonLookCount; i++)
		{
			rows.push_back(kMoonLooks[i].name);
		}
	}

	return rows;
}

std::vector<std::string> host::StarEdit_NumberLabels(StarSystem::System const &system, int body)
{
	if (body < 0 || body >= system.count)
	{
		return std::vector<std::string>();
	}

	if (IsStarKind(system.bodies[body].kind))
	{
		return { "Width, km" };
	}

	// the orbit's own words (asked for 2026-12-08: "periapis, apoapisis, orbit inclination"), each the record's own field (star_system.h kClosestAt, kFarthestAt,
	// kTiltAt, kNodeAt, kClosestAngleAt); then the body's own axis tilt (added 2026-12-14: the axis grip leaned it and the form had no field to
	// show it in, so a dragged axis read as "still showed zero"), -180 to 180 as the grip sets it, the record's kAxisTiltAt
	return { "Width, km", "Periapsis (closest), thousand km", "Apoapsis (farthest), thousand km", "Inclination, degrees", "Node, degrees",
		"Periapsis angle, degrees", "Axis tilt, degrees" };
}

std::vector<std::string> host::StarEdit_NumbersNow(StarSystem::System const &system, int body)
{
	if (body < 0 || body >= system.count)
	{
		return std::vector<std::string>();
	}

	StarSystem::Body const &one = system.bodies[body];

	if (IsStarKind(one.kind))
	{
		return { std::to_string((long long)one.sizeKm) };
	}

	return { std::to_string((long long)one.sizeKm), std::to_string((long long)one.closest), std::to_string((long long)one.farthest),
		StarHome_DegreesWords(one.tilt), StarHome_DegreesWords(one.node), StarHome_DegreesWords(one.closestAngle), StarHome_DegreesWords(one.axisTilt) };
}

namespace
{
	std::string ChangeWords(StarSystem::System const &before, StarSystem::System const &after, int body, size_t most);   // what an Ok changed (below)
}

host::StarEditDone host::StarEdit_SetNumbers(StarSystem::System const &system, int body, std::vector<std::string> const &typed)
{
	StarEditDone done;
	std::vector<std::string> const labels = StarEdit_NumberLabels(system, body);

	if (labels.empty() || typed.size() != labels.size())
	{
		done.words = "select a body first (click it), then right-click, Edit";
		return done;
	}

	StarSystem::System made = system;
	StarSystem::Body &one = made.bodies[body];
	int width = 0, closest = 0, farthest = 0;
	int32_t tilt = 0, node = 0, closestAngle = 0, axisTilt = 0;

	// THE FORMS of what was typed are checked here (whole numbers, degrees with at most two decimals); THE RANGES are the game's reader's, on the
	// system's bytes as it will read them (Keep): an apoapsis under the periapsis, or an inclination or an axis tilt past 180, is refused in its words
	if (!ReadWhole(typed[0], StarSystem::kMostSizeKm, &width))
	{
		// the most written as digits only, as Sky Map writes every number (changed 2026-12-12: a comma between thousands reads as the decimal sign
		// on a machine that writes one, and these fields refuse it)
		done.words = "the width is a whole number of km (digits only, at most 2000000000)";
		return done;
	}

	one.sizeKm = width;

	if (IsStarKind(one.kind))
	{
		std::vector<int> const stars = StarsOf(made);

		// A BINARY'S ORBITS ARE KEPT AS THEY ARE: the record's own (a map's pair may be set by hand, its orbits, tilt and turn its maker's). Only refused
		// when the new widths would have the two stars touch: their middles no farther apart than their half-widths added (a black hole's width is its
		// glowing disc's, which a pulsar may sweep close to: only touching is refused)
		if (stars.size() == 2)
		{
			double const leastKm = ((double)made.bodies[stars[0]].sizeKm + (double)made.bodies[stars[1]].sizeKm) / 2.0;
			double const nowKm = BinaryApartKm(system, stars[0], stars[1]);

			if (nowKm <= leastKm)
			{
				done.words = NameOf(system, body) + " not changed: the pair's two stars would touch (" + std::to_string((long long)Thousands(nowKm)) + " thousand km apart; these widths need " +
					std::to_string((long long)Thousands(leastKm)) + ")";
				return done;
			}
		}
	}
	else
	{
		if (!ReadWhole(typed[1], StarSystem::kMostRadius, &closest) || !ReadWhole(typed[2], StarSystem::kMostRadius, &farthest))
		{
			done.words = "the periapsis and apoapsis are whole numbers of thousands of km (digits only, at most 2000000000)";
			return done;
		}

		if (!StarHome_ReadDegrees(typed[3], &tilt) || !StarHome_ReadDegrees(typed[4], &node) || !StarHome_ReadDegrees(typed[5], &closestAngle) ||
		    !StarHome_ReadDegrees(typed[6], &axisTilt))
		{
			done.words = "the inclination, node, periapsis angle and axis tilt are degrees: a number with at most 2 decimals (12.5, -23.44, 359.99)";
			return done;
		}

		StarSystem::Body const &was = system.bodies[body];

		one.closest = closest;
		one.farthest = farthest;
		one.tilt = tilt;
		one.node = node;
		one.closestAngle = closestAngle;
		one.axisTilt = axisTilt;

		// ITS TURN IS THE RECORD'S OWN, kept as it is (a map's may be set by hand, or sped up), unless the orbit's size changed: then Kepler's law
		// scales it (RetimeBody), and one that can't be held is left 0, which the game's reader refuses in its words. Its moons' turns likewise only
		// when its width, and so its mass, changed. So an Ok that changes nothing else (only its air, say) moves nothing
		if (one.closest != was.closest || one.farthest != was.farthest)
		{
			double const wasMean = (double)was.closest + (double)was.farthest;
			double const factor = (wasMean > 0.0) ? pow(((double)one.closest + (double)one.farthest) / wasMean, 1.5) : 0.0;

			if (!RetimeBody(made, &one, factor))
			{
				one.turn = one.realTurn = 0;
			}
		}

		// its moons are left to the caller (StarEdit_SetSettings), which re-times them once for the whole change of its mass, its look's density and
		// its width together: one scaling, one rounding
	}

	done.done = true;
	done.system = made;
	done.selected = body;
	done.words = ChangeWords(system, made, body, ChangeRoom(true));
	return done;
}

host::StarEditDone host::StarEdit_SetOrbit(StarSystem::System const &system, int body, int closest, int farthest, int node, int tilt)
{
	StarEditDone done;

	if (body < 0 || body >= system.count)
	{
		done.words = "select a body first (click it)";
		return done;
	}

	if (closest < 1 || closest > StarSystem::kMostRadius || farthest < closest || farthest > StarSystem::kMostRadius || node < 0 || node > StarSystem::kMostAngle ||
		tilt < StarSystem::kLeastTilt || tilt > StarSystem::kMostTilt)
	{
		done.words = "an orbit's points are 1 to 2000000000 thousand km, the farthest no nearer than the closest; its node 0 to 359.99 degrees and its tilt -180 to 180";
		return done;
	}

	StarSystem::System made = system;
	StarSystem::Body &one = made.bodies[body];

	if (IsStarKind(one.kind))
	{
		std::vector<int> const stars = StarsOf(made);

		if (stars.size() != 2)
		{
			done.words = NameOf(system, body) + " stands at the system's middle: a single star has no orbit (add a second star for a binary)";
			return done;
		}

		// its own circle's radius is the other's share of the distance apart: the distance apart from it, both stars placed again
		int const other = (stars[0] == body) ? stars[1] : stars[0];
		double const massThis = MassSunsOf(one), massOther = MassSunsOf(made.bodies[other]);
		double const apartKm = (double)closest * 1000.0 * (massThis + massOther) / massOther;
		std::string why;

		if (!PlaceBinary(&made, stars[0], stars[1], apartKm, &why))
		{
			done.words = NameOf(system, body) + "'s orbit not changed: " + why;
			return done;
		}

		made.bodies[stars[0]].node = made.bodies[stars[1]].node = node;
		made.bodies[stars[0]].tilt = made.bodies[stars[1]].tilt = tilt;
	}
	else
	{
		bool const sizeChanged = closest != one.closest || farthest != one.farthest;
		double const wasMean = (double)one.closest + (double)one.farthest;
		double const factor = (wasMean > 0.0) ? pow(((double)closest + (double)farthest) / wasMean, 1.5) : 0.0;

		one.closest = closest;
		one.farthest = farthest;
		one.node = node;
		one.tilt = tilt;

		// its turn is the record's own, kept, unless the orbit's size changed: then Kepler's law scales it (RetimeBody). Its moons go round it, not
		// round its parent, and its width (its mass) isn't changed here, so their turns are kept as they are
		if (sizeChanged && !RetimeBody(made, &one, factor))
		{
			done.words = NameOf(system, body) + "'s orbit not changed: its turn would be past 20 million hours";
			return done;
		}
	}

	done.done = true;
	done.system = made;
	done.selected = body;
	done.words = NameOf(system, body) + "'s orbit: " + std::to_string((long long)made.bodies[body].closest) + " to " +
		std::to_string((long long)made.bodies[body].farthest) + " thousand km, node " + std::to_string((long long)(node / 100)) + ", tilt " +
		std::to_string((long long)(tilt / 100)) + " degrees";
	return done;
}

host::StarEditDone host::StarEdit_SetPlace(StarSystem::System const &system, int body, int64_t clock, double pastClosest)
{
	StarEditDone done;

	if (body < 0 || body >= system.count || body >= StarSystem::kMostBodies)
	{
		done.words = "select a body first (click it)";
		return done;
	}

	StarSystem::Body const &was = system.bodies[body];

	if (IsStarKind(was.kind) || !was.used || was.closest <= 0 || was.turn <= 0 || system.pace <= 0 || !(pastClosest == pastClosest))
	{
		done.words = NameOf(system, body) + " isn't moved: only a planet or a moon is dragged along its orbit";
		return done;
	}

	// THE SUMS, the game's own (star_system.h), worked backwards. Where it is to be now: E for that point (AroundPast), and from E the part of its turn
	// gone by, M = E - e sin E (Kepler's equation). The clock has gone through (clock mod its turn) of its turn since its start, so at clock 0 the
	// part gone by was M less that; from that M, its E then (AroundFor, the game's own halving), and from that E the angle past its closest point
	// (the tangent of half the angle is the root of the farthest over the closest times the tangent of half E: AroundPast turned round). Its start
	// angle is that angle past its rising node, so its closest point's angle is added, in hundredths of a degree, 0 to 359.99
	StarSystem::Orbit const orbit = StarSystem::OrbitOf(was);
	double const twoPi = 2.0 * StarSystem::kPi;
	double const aroundNow = StarSystem::AroundPast(orbit, pastClosest);
	int64_t const whole = (int64_t)was.turn * (int64_t)system.pace;
	double const gone = (double)((clock > 0 ? clock : 0) % whole) / (double)whole;
	double startMean = fmod(aroundNow - orbit.e * sin(aroundNow) - twoPi * gone, twoPi);

	startMean = startMean < 0.0 ? startMean + twoPi : startMean;

	double const aroundThen = StarSystem::AroundFor(startMean, orbit.e);
	double const pastThen = 2.0 * atan2(sqrt(orbit.farthestKm) * sin(aroundThen / 2.0), sqrt(orbit.closestKm) * cos(aroundThen / 2.0));
	long long hundredths = llround(pastThen / StarSystem::kDegree * 100.0 + (double)was.closestAngle) % 36000;

	hundredths = hundredths < 0 ? hundredths + 36000 : hundredths;

	StarSystem::System made = system;

	made.bodies[body].startAngle = (int)hundredths;
	done.done = true;
	done.system = made;
	done.selected = body;
	done.words = NameOf(system, body) + " moved along its orbit: it starts " + StarHome_DegreesWords((int32_t)hundredths) + " past its rising node";
	return done;
}

host::StarEditDone host::StarEdit_SetAxisTilt(StarSystem::System const &system, int body, int axisTilt)
{
	StarEditDone done;

	if (body < 0 || body >= system.count || body >= StarSystem::kMostBodies)
	{
		done.words = "select a body first (click it)";
		return done;
	}

	StarSystem::Body const &was = system.bodies[body];

	// a pulsar's too (added 2026-12-14): the line its beams spin about, its beam axis tilt, from the ball's grip (sky_map_handles.cpp BeamGrip)
	bool const pulsar = was.used && was.kind == StarSystem::kPulsar;

	if (!pulsar && (!was.used || (was.kind != StarSystem::kPlanet && was.kind != StarSystem::kMoon)))
	{
		done.words = NameOf(system, body) + "'s axis isn't changed: only a planet's or a moon's spin axis leans, or a pulsar's beams";
		return done;
	}

	if (axisTilt < StarSystem::kLeastTilt || axisTilt > StarSystem::kMostTilt)
	{
		done.words = "an axis tilt is -180 to 180 degrees";
		return done;
	}

	StarSystem::System made = system;

	made.bodies[body].axisTilt = axisTilt;
	done.done = true;
	done.system = made;
	done.selected = body;
	done.words = NameOf(system, body) + (pulsar ? "'s beam axis tilt: " : "'s axis tilt: ") + StarHome_DegreesWords(axisTilt) + " degrees";
	return done;
}

std::string host::StarEdit_FacesWords(StarSystem::System const &system, int body)
{
	if (body < 0 || body >= system.count || body >= StarSystem::kMostBodies)
	{
		return "nothing";
	}

	int const parent = system.bodies[body].parent;

	if (parent >= 0)
	{
		return NameOf(system, parent);
	}

	std::vector<int> const stars = StarsOf(system);

	for (int star : stars)
	{
		if (system.bodies[star].closest == 0)
		{
			return NameOf(system, star);   // the star standing at the middle
		}
	}

	return (stars.size() == 2) ? "the middle of " + NameOf(system, stars[0]) + " and " + NameOf(system, stars[1]) : std::string("the system's middle");
}

host::StarEditDone host::StarEdit_SetTidalLock(StarSystem::System const &system, int body, bool locked)
{
	StarEditDone done;

	if (body < 0 || body >= system.count || body >= StarSystem::kMostBodies)
	{
		done.words = "select a body first (click it)";
		return done;
	}

	StarSystem::Body const &was = system.bodies[body];

	if (!was.used || (was.kind != StarSystem::kPlanet && was.kind != StarSystem::kMoon))
	{
		done.words = NameOf(system, body) + " isn't tidally locked: only a planet or a moon can be";
		return done;
	}

	if (locked && (was.closest <= 0 || was.turn <= 0))
	{
		done.words = NameOf(system, body) + " isn't tidally locked: it stands still, going round nothing it could face";
		return done;
	}

	StarSystem::System made = system;

	made.bodies[body].tidalLock = locked ? 1 : 0;
	made.bodies[body].day = locked ? was.turn : was.day;
	done.done = true;
	done.system = made;
	done.selected = body;
	done.words = locked ? NameOf(system, body) + ": tidally locked, always facing " + StarEdit_FacesWords(system, body)
	                    : NameOf(system, body) + ": no longer tidally locked; it turns by its own day";
	return done;
}

host::StarEditDone host::StarEdit_SetField(StarSystem::System const &system, int body, bool on, std::string const &strengthText)
{
	StarEditDone done;

	if (body < 0 || body >= system.count || body >= StarSystem::kMostBodies)
	{
		done.words = "select a body first (click it)";
		return done;
	}

	StarSystem::Body const &was = system.bodies[body];

	if (!was.used || (was.kind != StarSystem::kPlanet && was.kind != StarSystem::kMoon))
	{
		done.words = NameOf(system, body) + " has no magnetic field: only a planet or a moon can have one";
		return done;
	}

	// the strength as typed: digits only, at most 5 of them (so no sum can overflow), 1 to the most
	int strength = 0;
	bool typedWell = !strengthText.empty() && strengthText.size() <= 5;

	for (char const c : strengthText)
	{
		typedWell = typedWell && c >= '0' && c <= '9';
	}

	if (typedWell)
	{
		strength = std::stoi(strengthText);
		typedWell = strength >= 1 && strength <= StarSystem::kMostFieldStrength;
	}

	if (!typedWell && on)
	{
		done.words = NameOf(system, body) + "'s magnetic field strength must be a whole number, 1 to " + std::to_string(StarSystem::kMostFieldStrength) +
			" hundredths of Earth's (Earth: 100)";
		return done;
	}

	StarSystem::System made = system;

	made.bodies[body].field = on ? 1 : 0;
	// THE STRENGTH ONLY WITH THE FIELD ON (a fix of 2026-12-14): the form shows a body with no field Earth's 100 in the strength box, and an Ok with the
	// box off wrote that 100 over the record's own (0 in a record made before the field was), so an Ok that changed nothing else, a wind's, wrote the level
	// and Exit asked "Save changes?". The box off: the strength is the record's, whatever the box says
	made.bodies[body].fieldStrength = (on && typedWell) ? strength : was.fieldStrength;
	done.done = true;
	done.system = made;
	done.selected = body;
	done.words = on ? NameOf(system, body) + ": magnetic field on, " + std::to_string(made.bodies[body].fieldStrength) + " hundredths of Earth's"
	                : NameOf(system, body) + ": no magnetic field";
	return done;
}

host::StarEditDone host::StarEdit_SetClouds(StarSystem::System const &system, int body, std::string const &strengthText)
{
	host::StarEditDone done;

	done.done = false;
	done.selected = body;

	if (body < 0 || body >= system.count || body >= StarSystem::kMostBodies)
	{
		done.words = "select a body first (click it)";
		return done;
	}

	StarSystem::Body const &was = system.bodies[body];

	if (!was.used || (was.kind != StarSystem::kPlanet && was.kind != StarSystem::kMoon))
	{
		done.words = NameOf(system, body) + " has no clouds of its own: only a planet or a moon can";
		return done;
	}

	// the strength as typed (hostile, as all typing): digits only, at most 4 of them (so no sum can overflow), 0 to the most
	bool typedWell = !strengthText.empty() && strengthText.size() <= 4;

	for (char const c : strengthText)
	{
		typedWell = typedWell && c >= '0' && c <= '9';
	}

	int const strength = typedWell ? std::stoi(strengthText) : -1;

	if (!typedWell || strength > StarSystem::kMostCloudStrength)
	{
		done.words = NameOf(system, body) + "'s cloud strength must be a whole number, 0 to " + std::to_string(StarSystem::kMostCloudStrength) +
			" (100: as now)";
		return done;
	}

	StarSystem::System made = system;

	made.bodies[body].cloudStrength = strength;
	done.done = true;
	done.system = made;
	done.words = NameOf(system, body) + ": cloud strength " + std::to_string(strength);
	return done;
}

StarSystem::System host::StarEdit_LockedDays(StarSystem::System system)
{
	for (int which = 0; which < system.count && which < StarSystem::kMostBodies; which++)
	{
		StarSystem::Body &one = system.bodies[which];

		one.day = (one.tidalLock != 0 && one.turn > 0) ? one.turn : one.day;
	}

	return system;
}

host::StarEditDone host::StarEdit_SetPairTilt(StarSystem::System const &system, int body, int tilt)
{
	StarEditDone done;
	std::vector<int> const stars = StarsOf(system);

	if (!IsStar(system, body) || stars.size() != 2)
	{
		done.words = "only a binary's star leans the pair's orbits";
		return done;
	}

	StarSystem::Body const &one = system.bodies[stars[0]];
	StarSystem::Body const &two = system.bodies[stars[1]];

	if (!one.used || !two.used || one.closest <= 0 || two.closest <= 0)
	{
		done.words = "the pair's orbits aren't changed: a star of the two has no orbit";
		return done;
	}

	if (tilt < StarSystem::kLeastTilt || tilt > StarSystem::kMostTilt)
	{
		done.words = "an inclination is -180 to 180 degrees";
		return done;
	}

	StarSystem::System made = system;

	made.bodies[stars[0]].tilt = made.bodies[stars[1]].tilt = tilt;
	done.done = true;
	done.system = made;
	done.selected = body;
	done.words = NameOf(system, stars[0]) + " and " + NameOf(system, stars[1]) + ": their orbits leaned " + StarHome_DegreesWords(tilt) + " degrees";
	return done;
}

host::StarEditDone host::StarEdit_SetHomePlace(StarSystem::System const &system, int latitude, int longitude)
{
	StarEditDone done;

	if (system.standsOn < 0 || system.standsOn >= system.count || system.standsOn >= StarSystem::kMostBodies)
	{
		done.words = "the map stands on no body yet: add a planet first";
		return done;
	}

	if (latitude < -StarSystem::kMostLatitude || latitude > StarSystem::kMostLatitude)
	{
		done.words = "a latitude is -90 to 90 degrees";
		return done;
	}

	if (longitude < 0 || longitude > StarSystem::kMostAngle)
	{
		done.words = "a longitude is 0 to 359.99 degrees";
		return done;
	}

	StarSystem::System made = system;

	made.latitude = latitude;
	made.longitude = longitude;
	done.done = true;
	done.system = made;
	done.selected = system.standsOn;
	done.words = "the map's place on " + NameOf(system, system.standsOn) + ": latitude " + StarHome_DegreesWords(latitude) + ", longitude " +
	             StarHome_DegreesWords(longitude);
	return done;
}

StarSystem::System host::StarEdit_Current(bool *inLevel)
{
	bool level = false;
	StarSystem::System const system = Current(&level);

	if (inLevel)
	{
		*inLevel = level;
	}

	return system;
}

void host::StarEdit_Keep(StarEditDone const &done, StarEditHost const &editor)
{
	bool inLevel = false;

	Current(&inLevel);
	Keep(done, inLevel, editor);
}

namespace
{
	// THE WINDS TAKEN BACK WITH A CHANGE (added 2026-12-14): a removal's bodies get their old numbers, so their winds go back with them, and the
	// removed body gets its own back (star_air.h StarAir_UnnumberWinds). Any other change keeps the numbers of the bodies it had before; one it added
	// (an Add taken back) is gone, and so is its wind, so a body added later never takes it
	void WindsTakenBack(LastChange const &last)
	{
		std::vector<int> numbers = last.renumbered;

		if (numbers.empty())
		{
			for (int body = 0; body < last.before.count && body < StarSystem::kMostBodies; body++)
			{
				numbers.push_back(body);
			}
		}

		host::StarAir_UnnumberWinds(numbers, last.windsBefore);
	}
}

// CTRL+Z (star_edit.h): the last change kept, taken back once, by keeping the system before it again (LastChange, above)
void host::StarEdit_TakeBack(StarEditHost const &editor)
{
	if (lastRecords.ready)
	{
		TakeBackTheRecords(editor);
		return;
	}

	if (!lastChange.ready)
	{
		editor.say("Sky Map: nothing to take back: Ctrl+Z takes back the last Sky Map change, once");
		return;
	}

	OpenLevelFile *const open = LevelObjects_OpenForEdit();
	bool inLevelNow = false;
	StarSystem::System const now = Current(&inLevelNow);
	LastChange const last = lastChange;

	lastChange.ready = false;   // one step, taken back or not

	// Only the very change that was made: the same level, not swapped since by anything else, and its system as that change left it
	if (!OnTheLevelOf(last.madeOn, open) || !SameSystem(now, last.after))
	{
		editor.say("Sky Map: the last change isn't taken back: the level was changed since, or another one opened");
		return;
	}

	TakingBack const holding;   // false again however this ends

	if (inLevelNow && !last.beforeInLevel)
	{
		// the first planet wrote a draft into the level: out of the level again, and the draft held as it was before it
		std::string why;

		if (TakeOutOfLevel(&why))
		{
			SetDraft(last.before.count > 0 ? &last.before : nullptr);

			// the write's system is off the sky already (TakeOutOfLevel); a draft the user had changed before it goes back on, the start sun doesn't
			if (last.before.count > 0 && !IsTheStartSun(last.before))
			{
				DraftOnTheSky(&last.before);
			}

			host::StarProof_SelectInDraft(last.beforeSelected);
			WindsTakenBack(last);

			if (editor.levelSwapped)
			{
				editor.levelSwapped();
			}

			editor.say("Sky Map: the last change taken back: the system is out of the level again, a draft (right-click, Add a planet to write it)");
		}
		else
		{
			editor.say("Sky Map: the last change isn't taken back: " + StatusSafe(why));
		}
	}
	else
	{
		// kept as every change is (the game's reader first), the selection as it was before it; a system's version only goes up, so the one taken
		// back starts from the change's, and Keep raises it once more
		StarEditDone done;

		done.done = true;
		done.words = "the last change taken back";
		done.system = last.before;
		done.system.systemVersion = last.after.systemVersion;
		done.selected = last.beforeSelected;

		if (Keep(done, inLevelNow, editor))
		{
			WindsTakenBack(last);
		}
	}
}

// THE SKY MENU'S CHANGES (star_edit.h): the system before one, and the change remembered once it is made (RememberTheChange, as Keep does)
std::vector<host::AvpxRecord> host::StarEdit_Records()
{
	AvpxBlock block;
	OpenLevelFile *const open = LevelObjects_OpenForEdit();

	return (open && AvpxData_Read(open, &block) == AvpxDataResult::Done && !block.damaged) ? block.records : std::vector<AvpxRecord>();
}

void host::StarEdit_RecordsChanged(std::vector<AvpxRecord> const &before)
{
	OpenLevelFile *const open = LevelObjects_OpenForEdit();

	lastChange.ready = false;
	lastRecords.ready = open != nullptr && !before.empty();
	lastRecords.madeOn = open ? open->Identity() : LevelIdentity();
	lastRecords.before = before;
	lastRecords.after = StarEdit_Records();
}

host::StarEditBefore host::StarEdit_Before()
{
	StarEditBefore before;

	before.system = Current(&before.inLevel);
	before.selected = SelectedBody();
	before.winds = StarAir_Winds();
	return before;
}

void host::StarEdit_Changed(StarEditBefore const &before)
{
	RememberTheChange(before.system, before.inLevel, before.selected, before.winds, std::vector<int>());
}

namespace
{
	// THE STAR TYPES (the settings form's drop-down): the 14 kinds, then a pulsar and a black hole. A PULSAR: 20 km across (real), the record's most
	// heat (100,000 K: a young one's face is hotter), the game's pulsar colour (sun_light.h SunSums::kPulsarRed, Green, Blue), turning 60 times a minute
	// (the stand-in's, PulsarStandIn::kDefaultTurns), its beams on. A BLACK HOLE: its glowing disc's width, as the proof maps have it (8,351,000 km: about
	// 16 of our suns), heat 0 (it lights nothing), the gold standard's gas colour (255 237 222)
	int const kPulsarType = StarSystem::kStarKinds;
	size_t const kBeamRow = 7;   // a star's settings form: its beam axis tilt's number, the 8th (StarEdit_SettingsLabels)
	int const kBlackHoleType = StarSystem::kStarKinds + 1;

	// WHICH OF A STAR'S NUMBERS ITS FORM SHOWS for the type picked (StarEdit_SettingsLabels' order: width, heat, red, green, blue, the pulsar's turns,
	// beams and beam axis tilt): the pulsar's three only on a pulsar (asked 2026-12-14, of a black hole's form, that it "has pulsar
	// options"), and the heat not on a black hole (always 0: it lights nothing). A row hidden keeps its number and is read as before
	bool StarRowShown(int type, size_t row)
	{
		return (row >= 5) ? type == kPulsarType : (row == 1) ? type != kBlackHoleType : true;
	}
	int const kStarTypes = StarSystem::kStarKinds + 2;
	int const kPulsarWidthKm = 20;
	int const kPulsarHeat = 100000;
	int const kPulsarTurns = 60;
	int const kHoleWidthKm = 8351000;
	int const kHoleRed = 255, kHoleGreen = 237, kHoleBlue = 222;

	std::string StarTypeName(int type)
	{
		return (type == kPulsarType) ? "PULSAR" : (type == kBlackHoleType) ? "BLACK HOLE" : StarSystem::StarKindNumber(type).name;
	}

	// A planet's or a moon's look that it is now, -1 for none: it has everything that look sets (StarEdit_SetSettings), a moon its colour, a planet
	// its colour, day and tilt. Its width is never part of it: a type changes only the look, and the body keeps its own width (2026-12-12), so a
	// moon made ICE, AS EUROPA at its old width is still that look when its form opens again. A planet with a look's colour but a day or tilt of
	// its own (made by another tool) is none, so an Ok in its form never puts the look's day and tilt over its own
	int LookOf(StarSystem::Body const &body)
	{
		Look const *const looks = (body.kind == StarSystem::kPlanet) ? kPlanetLooks : kMoonLooks;
		int const count = (body.kind == StarSystem::kPlanet) ? kPlanetLookCount : kMoonLookCount;

		for (int i = 0; i < count; i++)
		{
			if (body.red == looks[i].red && body.green == looks[i].green && body.blue == looks[i].blue &&
			    (body.kind != StarSystem::kPlanet || (body.day == looks[i].day && body.axisTilt == looks[i].axisTilt)))
			{
				return i;
			}
		}

		return -1;
	}

	// WHAT AN OK IN A SETTINGS FORM CHANGED, for the status line (2026-12-12: the Ok's words listed every number of the form, changed or not, about
	// 200 letters, and the status line cut off the rest). The body's name, then each of its settings that changed, in the form's order, its old
	// value "to" its new one: its type, its numbers, and a planet's or a moon's air. A star's type picked fills in that type's numbers
	// (StarEdit_TypeNumbers): they are said by the type's name, and only a number typed over them after; numbers typed with no type named ("its
	// own numbers") say that themselves. At most `most` letters (ChangeRoom), so the line fits with Sky Map's own words before and after: the
	// first change always, then those that fit, then how many more ("and 2 more"); the form shows them all when it opens again. Nothing changed:
	// "nothing changed" (Keep says so first, and writes nothing)
	std::string ChangeWords(StarSystem::System const &before, StarSystem::System const &after, int body, size_t most)
	{
		if (body < 0 || body >= before.count || body >= after.count || body >= StarSystem::kMostBodies)
		{
			return NameOf(after, body) + ": changed";
		}

		StarSystem::Body const &was = before.bodies[body];
		StarSystem::Body const &now = after.bodies[body];
		std::vector<std::string> parts;

		// one setting, said only when it changed
		auto const said = [&parts](std::string const &what, std::string const &old, std::string const &made, std::string const &unit)
		{
			if (old != made)
			{
				parts.push_back(what + old + " to " + made + unit);
			}
		};
		auto const number = [](int value) { return std::to_string((long long)value); };
		int const typeWas = host::StarEdit_TypeOf(before, body);
		int const typeNow = host::StarEdit_TypeOf(after, body);

		if (IsStarKind(now.kind))
		{
			auto const typeName = [](int type) { return type >= 0 ? StarTypeName(type) : std::string("its own numbers"); };
			auto const colour = [&number](StarSystem::Body const &one) { return number(one.red) + " " + number(one.green) + " " + number(one.blue); };

			// the numbers a new type filled in, in the form's order (width, heat, red, green, blue, turns a minute, beams, beam axis tilt: never filled);
			// none when the type is the same
			std::vector<std::string> const fill = (typeNow >= 0 && typeNow != typeWas) ? host::StarEdit_TypeNumbers(before, body, typeNow) : std::vector<std::string>();
			auto const filled = [&fill](size_t at, int value) { return fill.size() == 8 && fill[at] == std::to_string((long long)value); };

			// its type, when one is named now, or when its kind changed (a pulsar's numbers typed over as a star's)
			if (typeNow >= 0 || now.kind != was.kind)
			{
				said("", typeName(typeWas), typeName(typeNow), "");
			}

			if (!filled(0, now.sizeKm))
			{
				said("width ", number(was.sizeKm), number(now.sizeKm), " km");
			}

			if (!filled(1, now.heat))
			{
				said("heat ", number(was.heat), number(now.heat), " K");
			}

			if (!(filled(2, now.red) && filled(3, now.green) && filled(4, now.blue)))
			{
				said("colour ", colour(was), colour(now), "");
			}

			if (!filled(5, now.pulseTurns))
			{
				said("turning ", number(was.pulseTurns), number(now.pulseTurns), " a minute");
			}

			if (!filled(6, now.beams))
			{
				said("beams ", was.beams ? "on" : "off", now.beams ? "on" : "off", "");
			}

			said("beam axis tilt ", host::StarHome_DegreesWords(was.axisTilt), host::StarHome_DegreesWords(now.axisTilt), "");
		}
		else
		{
			Look const *const looks = (now.kind == StarSystem::kPlanet) ? kPlanetLooks : kMoonLooks;
			int const count = (now.kind == StarSystem::kPlanet) ? kPlanetLookCount : kMoonLookCount;
			auto const lookName = [looks, count](int type) { return (type >= 0 && type < count) ? std::string(looks[type].name) : std::string("its own look"); };
			std::vector<std::string> const airs = host::StarAir_Choices();
			auto const airName = [&airs, &number](int air) { return (air >= 0 && (size_t)air < airs.size()) ? airs[(size_t)air] : number(air); };
			auto const tintName = [](int tint)
			{
				std::string const words = host::StarAir_TintWords(tint);
				return words.empty() ? std::string("the air's own") : words;
			};

			said("", lookName(typeWas), lookName(typeNow), "");
			said("width ", number(was.sizeKm), number(now.sizeKm), " km");
			said("periapsis ", number(was.closest), number(now.closest), " thousand km");
			said("apoapsis ", number(was.farthest), number(now.farthest), " thousand km");
			said("inclination ", host::StarHome_DegreesWords(was.tilt), host::StarHome_DegreesWords(now.tilt), "");
			said("node ", host::StarHome_DegreesWords(was.node), host::StarHome_DegreesWords(now.node), "");
			said("periapsis angle ", host::StarHome_DegreesWords(was.closestAngle), host::StarHome_DegreesWords(now.closestAngle), "");
			// a planet's axis tilt, unless a new look filled it in: then the look's name says it, as a star's type says the numbers it filled in
			// (a planet is that look only with the look's very tilt, LookOf)
			if (now.kind != StarSystem::kPlanet || typeNow < 0 || typeNow == typeWas)
			{
				said("axis tilt ", host::StarHome_DegreesWords(was.axisTilt), host::StarHome_DegreesWords(now.axisTilt), "");
			}
			said("air ", airName(was.airKind), airName(now.airKind), "");
			said("tint ", tintName(was.airTint), tintName(now.airTint), "");

			if (was.tidalLock != now.tidalLock)
			{
				parts.push_back(now.tidalLock ? "tidally locked, always facing " + host::StarEdit_FacesWords(after, body) : "no longer tidally locked");
			}

			if (was.field != now.field || (now.field && was.fieldStrength != now.fieldStrength))
			{
				parts.push_back(now.field ? "magnetic field on, " + std::to_string(now.fieldStrength) + " hundredths of Earth's" : "no magnetic field");
			}

			if (was.cloudStrength != now.cloudStrength)
			{
				parts.push_back("cloud strength " + std::to_string(was.cloudStrength) + " to " + std::to_string(now.cloudStrength));
			}

			std::string const ring = host::StarRing_ChangeWords(was.ring, now.ring);

			if (!ring.empty())
			{
				parts.push_back(ring);
			}
		}

		// the first always, then each that fits, with room kept for "; and N more" while more are to come
		std::string words = NameOf(after, body) + ":";
		size_t const moreLetters = strlen("; and 99 more");
		size_t shown = 0;

		while (shown < parts.size())
		{
			size_t const room = (shown + 1 < parts.size()) ? (most > moreLetters ? most - moreLetters : 0) : most;

			if (shown > 0 && words.size() + 2 + parts[shown].size() > room)
			{
				break;
			}

			words += (shown == 0 ? " " : "; ") + parts[shown];
			shown++;
		}

		if (parts.empty())
		{
			words += " nothing changed";
		}
		else if (shown < parts.size())
		{
			words += "; and " + number((int)(parts.size() - shown)) + " more";
		}

		return words;
	}
}

std::vector<std::string> host::StarEdit_SettingsLabels(StarSystem::System const &system, int body)
{
	if (body < 0 || body >= system.count)
	{
		return std::vector<std::string>();
	}

	if (IsStar(system, body))
	{
		return { "Width, km", "Heat, kelvin (a black hole: 0)", "Red, 0 to 255", "Green, 0 to 255", "Blue, 0 to 255", "Pulsar: turns a minute, 1 to 120",
			"Pulsar: beams, 1 on, 0 off", "Pulsar: beam axis tilt, degrees" };
	}

	return StarEdit_NumberLabels(system, body);
}

int host::StarEdit_TypeOf(StarSystem::System const &system, int body)
{
	if (body < 0 || body >= system.count)
	{
		return -1;
	}

	StarSystem::Body const &one = system.bodies[body];

	if (one.kind == StarSystem::kPulsar)
	{
		return kPulsarType;
	}

	if (one.kind == StarSystem::kBlackHole)
	{
		return kBlackHoleType;
	}

	if (one.kind == StarSystem::kStar)
	{
		for (int row = 0; row < StarSystem::kStarKinds; row++)
		{
			StarSystem::StarKind const &kind = StarSystem::StarKindNumber(row);

			if (one.heat == kind.heat && one.sizeKm == StarSystem::WidthKmOf(kind) && one.red == kind.red && one.green == kind.green && one.blue == kind.blue)
			{
				return row;
			}
		}

		return -1;
	}

	return LookOf(one);
}

int host::StarEdit_TypeShown(StarSystem::System const &system, int body)
{
	int const type = StarEdit_TypeOf(system, body);

	if (type >= 0 || body < 0 || body >= system.count)
	{
		return type;
	}

	// a planet with a look's colour and a day or tilt of its own (LookOf says none): the look it is painted as. Its numbers are its own still
	StarSystem::Body const &one = system.bodies[body];

	if (one.kind != StarSystem::kPlanet && one.kind != StarSystem::kMoon)
	{
		return type;
	}

	Look const *const looks = (one.kind == StarSystem::kPlanet) ? kPlanetLooks : kMoonLooks;
	int const count = (one.kind == StarSystem::kPlanet) ? kPlanetLookCount : kMoonLookCount;

	for (int i = 0; i < count; i++)
	{
		if (one.red == looks[i].red && one.green == looks[i].green && one.blue == looks[i].blue)
		{
			return i;
		}
	}

	return -1;
}

namespace
{
	// A look's picture for a body: its one picture, or of its several the one the body's number gives (1 + number % how many)
	std::string LookPicture(Look const &look, int body)
	{
		if (!look.picture)
		{
			return std::string();
		}

		return look.pictures > 1 ? std::string(look.picture) + "-" + std::to_string((long long)(1 + (body < 0 ? 0 : body) % look.pictures)) : std::string(look.picture);
	}

	// Every picture of a look, in order
	void AddLookPictures(Look const &look, std::vector<std::string> *rows)
	{
		for (int i = 1; look.picture && i <= look.pictures; i++)
		{
			std::string const name = look.pictures > 1 ? std::string(look.picture) + "-" + std::to_string((long long)i) : std::string(look.picture);

			if (std::find(rows->begin(), rows->end(), name) == rows->end())
			{
				rows->push_back(name);
			}
		}
	}

	char const kByItsType[] = "BY ITS TYPE";

	// BY ITS TYPE kept in the record: the look's picture by name, the body's one of several or the look's only one (so the game draws the same picture,
	// and a saved level says itself what each body wears; ours, settled 2026-12-14: a look of one kept none before); no look keeps none
	std::string TypePicture(StarSystem::System const &system, int body)
	{
		StarSystem::Body const &one = system.bodies[body];
		int const look = LookOf(one);
		Look const *const looks = (one.kind == StarSystem::kPlanet) ? kPlanetLooks : kMoonLooks;

		return (look >= 0) ? LookPicture(looks[look], body) : std::string();
	}
}

std::string host::StarEdit_PictureOf(StarSystem::System const &system, int body)
{
	if (body < 0 || body >= system.count || system.count > StarSystem::kMostBodies)
	{
		return std::string();
	}

	StarSystem::Body const &one = system.bodies[body];

	if (one.kind != StarSystem::kPlanet && one.kind != StarSystem::kMoon)
	{
		return std::string();
	}

	// the record's own name: from the level, so hostile. Taken only when it passes the game's own check, which keeps every byte to a-z, 0-9 and -
	// (never a path) and leaves out Windows' device names; then it is made a string of exactly its letters
	if (!StarSystem::NoPicture(one.picture) && StarSystem::PictureNameIsGood(one.picture))
	{
		return std::string((char const *)one.picture, strnlen((char const *)one.picture, StarSystem::kPictureNameBytes));
	}

	int const look = LookOf(one);
	Look const *const looks = (one.kind == StarSystem::kPlanet) ? kPlanetLooks : kMoonLooks;

	return look >= 0 ? LookPicture(looks[look], body) : std::string();
}

std::vector<std::string> host::StarEdit_PictureRows(StarSystem::System const &system, int body, int type)
{
	std::vector<std::string> rows;

	if (body < 0 || body >= system.count || (system.bodies[body].kind != StarSystem::kPlanet && system.bodies[body].kind != StarSystem::kMoon))
	{
		return rows;
	}

	bool const planet = system.bodies[body].kind == StarSystem::kPlanet;
	Look const *const looks = planet ? kPlanetLooks : kMoonLooks;
	int const count = planet ? kPlanetLookCount : kMoonLookCount;

	rows.push_back(kByItsType);

	if (type >= 0 && type < count)
	{
		AddLookPictures(looks[type], &rows);
	}

	for (int i = 0; i < count; i++)
	{
		AddLookPictures(looks[i], &rows);
	}

	Look const *const others = planet ? kMoonLooks : kPlanetLooks;
	int const otherCount = planet ? kMoonLookCount : kPlanetLookCount;

	for (int i = 0; i < otherCount; i++)
	{
		AddLookPictures(others[i], &rows);
	}

	return rows;
}

bool host::StarEdit_SetPicture(StarSystem::System *system, int body, std::string const &name)
{
	if (!system || body < 0 || body >= system->count || system->count > StarSystem::kMostBodies || name.size() >= (size_t)StarSystem::kPictureNameBytes)
	{
		return false;
	}

	unsigned char field[StarSystem::kPictureNameBytes] = {};

	memcpy(field, name.data(), name.size());

	if (!name.empty() && !StarSystem::PictureNameIsGood(field))
	{
		return false;
	}

	memcpy(system->bodies[body].picture, field, sizeof(field));
	return true;
}

std::vector<std::string> host::StarEdit_SettingsNow(StarSystem::System const &system, int body)
{
	if (body < 0 || body >= system.count)
	{
		return std::vector<std::string>();
	}

	StarSystem::Body const &one = system.bodies[body];

	if (IsStar(system, body))
	{
		return { std::to_string((long long)one.sizeKm), std::to_string((long long)one.heat), std::to_string((long long)one.red),
			std::to_string((long long)one.green), std::to_string((long long)one.blue), std::to_string((long long)one.pulseTurns),
			std::to_string((long long)one.beams), StarHome_DegreesWords(one.axisTilt) };
	}

	return StarEdit_NumbersNow(system, body);
}

std::vector<std::string> host::StarEdit_TypeNumbers(StarSystem::System const &system, int body, int type)
{
	std::vector<std::string> numbers = StarEdit_SettingsNow(system, body);

	if (numbers.empty() || type < 0)
	{
		return numbers;
	}

	if (IsStar(system, body))
	{
		if (type == kPulsarType)
		{
			return { std::to_string((long long)kPulsarWidthKm), std::to_string((long long)kPulsarHeat), std::to_string((long long)SunSums::kPulsarRed),
				std::to_string((long long)SunSums::kPulsarGreen), std::to_string((long long)SunSums::kPulsarBlue), std::to_string((long long)kPulsarTurns), "1", "" };
		}

		if (type == kBlackHoleType)
		{
			return { std::to_string((long long)kHoleWidthKm), "0", std::to_string((long long)kHoleRed), std::to_string((long long)kHoleGreen),
				std::to_string((long long)kHoleBlue), "0", "0", "" };
		}

		if (type < StarSystem::kStarKinds)
		{
			StarSystem::StarKind const &kind = StarSystem::StarKindNumber(type);

			return { std::to_string((long long)StarSystem::WidthKmOf(kind)), std::to_string((long long)kind.heat), std::to_string((long long)kind.red),
				std::to_string((long long)kind.green), std::to_string((long long)kind.blue), "0", "0", "" };
		}

		return numbers;
	}

	// A PLANET'S OR A MOON'S TYPE FILLS IN NO WIDTH OR ORBIT (the bug, 2026-12-12: "changing a moon type changes the size"; filling nothing in is our
	// fix): those stay as they are in the form, the body's own or what the mapper typed there. A PLANET'S fills its axis tilt alone (since
	// 2026-12-14, when the form got that field): the look sets it, so the field shows the look's until the mapper types over it, and what the field
	// says when Ok is pressed is what is kept. An empty number leaves its field as it is (the form's onChange). A moon's look sets no tilt: nothing
	Look const *const looks = (system.bodies[body].kind == StarSystem::kPlanet) ? kPlanetLooks : nullptr;

	if (!looks || type >= kPlanetLookCount || numbers.size() != 7)
	{
		return std::vector<std::string>();
	}

	std::vector<std::string> fill(numbers.size());

	fill[6] = StarHome_DegreesWords(looks[type].axisTilt);
	return fill;
}

host::StarEditDone host::StarEdit_SetSettings(StarSystem::System const &system, int body, int type, std::vector<std::string> const &typed, bool pushPlanets)
{
	StarEditDone done;
	std::vector<std::string> const labels = StarEdit_SettingsLabels(system, body);

	if (labels.empty() || typed.size() != labels.size())
	{
		done.words = "select a body first (click it), then right-click, Edit";
		return done;
	}

	if (!IsStar(system, body))
	{
		// A PLANET OR A MOON: its look (its colour, day and tilt; never its width, which is the form's), then its width, orbit and axis tilt as typed
		// (the axis field shows the look's tilt once a planet's type is picked, so an Ok with it untouched keeps the look's)
		StarSystem::System made = system;
		StarSystem::Body &one = made.bodies[body];
		Look const *const looks = (one.kind == StarSystem::kPlanet) ? kPlanetLooks : kMoonLooks;
		int const count = (one.kind == StarSystem::kPlanet) ? kPlanetLookCount : kMoonLookCount;

		if (type >= 0 && type < count)
		{
			one.red = looks[type].red;
			one.green = looks[type].green;
			one.blue = looks[type].blue;

			// ITS PICTURE (2026-12-14): the look's picture kept by name in the record, the body's one of several or the look's only one, so the game
			// draws the same picture and a saved level says itself what each body wears (a look of one kept none until later that day; ours)
			host::StarEdit_SetPicture(&made, body, LookPicture(looks[type], body));

			if (one.kind == StarSystem::kPlanet)
			{
				one.day = looks[type].day;
				one.axisTilt = looks[type].axisTilt;
			}
		}

		StarEditDone numbers = StarEdit_SetNumbers(made, body, typed);

		// ITS MOONS, once for the whole change of its mass (its new look's density and its width as typed, together), from the body as it was: one
		// scaling and one rounding, so a map edited many times doesn't gather a rounding at every step
		if (numbers.done)
		{
			RetimeItsMoons(&numbers.system, body, system.bodies[body]);
		}

		// what changed, from the body as it was: its type too (its look was put on before its numbers)
		if (numbers.done)
		{
			numbers.words = ChangeWords(system, numbers.system, body, ChangeRoom(true));
		}

		return numbers;
	}

	// A STAR: its type, then its numbers. The forms are checked here (whole numbers); the ranges are the game's reader's
	int numbers[7] = {};
	int const most[7] = { StarSystem::kMostSizeKm, StarSystem::kMostHeat, 255, 255, 255, StarSystem::kMostPulseTurns, 1 };

	for (int i = 0; i < 7; i++)
	{
		if (!ReadWhole(typed[(size_t)i], most[i], &numbers[i]))
		{
			done.words = labels[(size_t)i] + ": a whole number, digits only, at most " + std::to_string((long long)most[i]);
			return done;
		}
	}

	int32_t beamLean = 0;

	if (!StarHome_ReadDegrees(typed[7], &beamLean) || beamLean < StarSystem::kLeastTilt || beamLean > StarSystem::kMostTilt)
	{
		done.words = labels[7] + ": -180 to 180, a number with at most 2 decimals (12.5, -23.44)";
		return done;
	}

	StarSystem::System made = system;
	StarSystem::Body &one = made.bodies[body];
	int const kind = (type < 0) ? one.kind : (type == kPulsarType) ? StarSystem::kPulsar : (type == kBlackHoleType) ? StarSystem::kBlackHole : StarSystem::kStar;
	std::vector<int> const stars = StarsOf(system);

	// ANY MIX OF A PAIR, two black holes included (changed 2026-12-14; the game's reader had one at most): asked that day, "Pulsar, blackholes,
	// stars are all the same right, just different shaders, there should be no rule preventing any of them single or in pairs"

	// A PULSAR AS THE SYSTEM'S ONLY STAR (2026-12-14) is taken: the game reads a lone pulsar as the sun (avpx star_system.h SunOf), which gives
	// the map no daylight, its beams flashing the air as they sweep the home (asked that day: "You pick the initial sun and pick pulsar,
	// blackhole, red giant, etc"). Until then it was refused here in a message box

	// A STAR AT THE MIDDLE GROWN PAST A PLANET'S ORBIT (2026-12-14): the game's reader refuses a body going round the middle that comes inside a body
	// standing still there ("from middle to middle, farther than their two half-widths": avpx star_system.h), and only said so in its own words. Said
	// here first, with the numbers and what to do: a red giant is 84 of our sun's widths, its face 58 million km out; his level's home is closer
	if (system.bodies[body].parent < 0 && system.bodies[body].closest == 0)
	{
		std::string inside;
		long long reachKm = 0;

		for (int i = 0; i < system.count; i++)
		{
			StarSystem::Body const &round = system.bodies[i];
			long long const clearKm = ((long long)numbers[0] + (long long)round.sizeKm) / 2;   // their two half-widths

			if (i != body && round.parent < 0 && round.closest > 0 && 1000LL * (long long)round.closest <= clearKm)
			{
				inside += (inside.empty() ? "" : ", ") + NameOf(system, i) + " (closest " + std::to_string((long long)round.closest) + ")";
				reachKm = (clearKm > reachKm) ? clearKm : reachKm;
			}
		}

		// his question first (kPushQuestion, 2026-12-14): Yes does it again with pushPlanets, and the planets are pushed out below
		if (!inside.empty() && !pushPlanets)
		{
			done.askToPush = true;
			done.words = NameOf(system, body) + " is not made " + (type >= 0 ? StarTypeName(type) : std::string("that wide")) + ": its face would reach " +
				std::to_string(reachKm / 1000) + " thousand km from the middle, past " + inside + ", in thousands of km: move them out past that first " +
				"(drag their orbits), or pick a smaller star";
			done.inABox = true;
			return done;
		}
	}

	one.kind = kind;
	one.sizeKm = numbers[0];
	one.heat = numbers[1];
	one.red = numbers[2];
	one.green = numbers[3];
	one.blue = numbers[4];
	one.pulseTurns = (kind == StarSystem::kPulsar) ? numbers[5] : 0;   // only a pulsar's: the reader refuses them on any other kind
	one.beams = (kind == StarSystem::kPulsar) ? numbers[6] : 0;
	one.axisTilt = (kind == StarSystem::kPulsar) ? beamLean : one.axisTilt;   // a pulsar's beam axis tilt (added 2026-12-14); any other star's kept

	// A BINARY'S ORBITS ARE KEPT AS THEY ARE: the record's own (a map's pair may be set by hand, its orbits, tilt and turn its maker's). Only refused
	// when the new widths would have the two stars touch: their middles no farther apart than their half-widths added (a black hole's width is its
	// glowing disc's, which a pulsar may sweep close to: only touching is refused)
	if (stars.size() == 2)
	{
		double const leastKm = ((double)made.bodies[stars[0]].sizeKm + (double)made.bodies[stars[1]].sizeKm) / 2.0;
		double const nowKm = BinaryApartKm(system, stars[0], stars[1]);

		if (nowKm <= leastKm)
		{
			done.words = NameOf(system, body) + " not changed: the pair's two stars would touch (" + std::to_string((long long)Thousands(nowKm)) + " thousand km apart; these widths need " +
				std::to_string((long long)Thousands(leastKm)) + ")";
			return done;
		}
	}

	RetimeRoundTheStar(system, &made, body);   // its mass may have changed with its kind or width: the planets round it

	// HIS YES (kPushQuestion): the planets in the star's way pushed out past its new face, after their turns were made for its new mass
	if (pushPlanets && system.bodies[body].parent < 0 && system.bodies[body].closest == 0)
	{
		std::string why;

		if (!PushPlanetsOut(&made, (double)one.sizeKm, 0.0, &done.pushedWords, &why))
		{
			done.words = NameOf(system, body) + " not changed: " + why;
			done.inABox = true;
			return done;
		}
	}

	done.done = true;
	done.system = made;
	done.selected = body;
	done.words = ChangeWords(system, made, body, ChangeRoom(true));
	return done;
}

namespace
{
	// A PLANET'S RING WHILE ITS FORMS ARE OPEN (added 2026-12-30): the ring as it is picked and tuned, not in the level until the settings form's Ok, which
	// keeps it with everything else in one change (so Ctrl+Z takes it back in one step). It is on the game's sky as it changes; leaving the forms puts the
	// level's own system back on first (PutTheSkyBack), and an Ok then keeps the new one
	struct RingInHand
	{
		StarSystem::Ring ring = {};
		bool onTheSky = false;   // the sky shows this ring, not the kept system
	};

	void ShowTheRing(std::shared_ptr<RingInHand> const &hand, int body, StarSystem::Ring const &ring)
	{
		bool inLevel = false;
		StarSystem::System system = Current(&inLevel);
		std::string words;

		if (!host::StarRing_Set(&system, body, ring, &words))
		{
			return;   // gone from the level, or refused: the sky keeps what it shows
		}

		hand->ring = ring;
		hand->onTheSky = true;
		host::StarProof_ShowOnTheSky(system);
	}

	void PutTheSkyBack(std::shared_ptr<RingInHand> const &hand)
	{
		if (hand->onTheSky)
		{
			bool inLevel = false;

			host::StarProof_ShowOnTheSky(Current(&inLevel));
			hand->onTheSky = false;
		}
	}

	// THE RING'S OWN FORM (added 2026-12-30), opened by the settings form's "Tune the ring": the material's drop-down, then each number in an edit, its words to
	// its right (star_ring.h). Picking a material fills them with its own; a whole number typed is on the sky at once. "The material's own numbers"
	// puts them back; Ok keeps the ring in hand and Cancel gives back the one the form opened with; both go back to the settings form (then)
	int32_t const kMaterialsOwnAnswer = 12;

	void TuneTheRing(int body, std::shared_ptr<RingInHand> const &hand, StarSystem::Ring const &opened, std::function<void()> const &then)
	{
		bool inLevel = false;
		std::vector<std::string> const labels = host::StarRing_Labels();
		std::vector<std::string> const numbers = host::StarRing_Numbers(hand->ring);
		host::DialogFormSpec spec;
		int32_t y = 0x12;

		spec.title = "Sky Map: " + NameOf(Current(&inLevel), body) + "'s ring";
		spec.width = 520;

		host::DialogWidget material, materialLabel;

		material.type = host::DialogWidgetType::Combo;
		material.box = { 0x1e, y, 0x118, 0x12 };
		material.items = host::StarRing_Choices(hand->ring);
		material.items.erase(material.items.begin());   // no "None" here: there is a ring to tune
		material.selected = host::StarRing_ChoiceOf(hand->ring) - 1;
		material.text = host::StarRing_Words(hand->ring);
		material.listRows = 10;
		materialLabel.type = host::DialogWidgetType::Label;
		materialLabel.box = { 0x13e, y, 0xb4, 0x12 };
		materialLabel.text = "Material";
		spec.widgets.push_back(material);
		spec.widgets.push_back(materialLabel);
		y += 0x1e;

		for (size_t i = 0; i < labels.size() && i < numbers.size(); i++)
		{
			host::DialogWidget edit, label;

			edit.type = host::DialogWidgetType::Edit;
			edit.box = { 0x1e, y, 0x96, 0x12 };
			edit.text = numbers[i];
			edit.most = 10;
			edit.takeWhole = true;
			label.type = host::DialogWidgetType::Label;
			label.box = { 0xbe, y, 0x140, 0x12 };
			label.text = labels[i];
			spec.widgets.push_back(edit);
			spec.widgets.push_back(label);
			y += 0x18;
		}

		host::DialogWidget own, ok, cancel;

		own.type = ok.type = cancel.type = host::DialogWidgetType::Button;
		own.box = { 0x1e, y + 6, 0xd2, 0x10 };
		own.text = "The material's own numbers";
		own.answer = kMaterialsOwnAnswer;
		own.enabled = host::StarRing_ChoiceOf(hand->ring) <= SkyRing::kMaterials;   // a material this editor doesn't know has none here
		ok.box = { spec.width * 5 / 8, y + 6, 0x32, 0x10 };
		ok.text = "Ok";
		ok.answer = host::kDialogOk;
		cancel.box = { spec.width * 13 / 16, y + 6, 0x32, 0x10 };
		cancel.text = "Cancel";
		cancel.answer = host::kDialogEscape;
		spec.widgets.push_back(own);
		spec.widgets.push_back(ok);
		spec.widgets.push_back(cancel);
		spec.height = y + 6 + 0x3c;

		auto const typedIn = [](std::vector<host::DialogWidget> const &widgets)
		{
			std::vector<std::string> typed;

			for (host::DialogWidget const &widget : widgets)
			{
				if (widget.type == host::DialogWidgetType::Edit)
				{
					typed.push_back(widget.text);
				}
			}

			return typed;
		};

		// a material picked: its own numbers in the boxes, and its ring on the sky
		spec.onChange = [body, hand](std::vector<host::DialogWidget> &widgets, size_t changed)
		{
			if (changed != 0 || widgets.empty())
			{
				return;
			}

			ShowTheRing(hand, body, host::StarRing_Picked(hand->ring, widgets[0].selected + 1));

			std::vector<std::string> const now = host::StarRing_Numbers(hand->ring);
			size_t at = 0;

			for (host::DialogWidget &widget : widgets)
			{
				if (widget.type == host::DialogWidgetType::Edit && at < now.size())
				{
					widget.text = now[at++];
				}
				else if (widget.type == host::DialogWidgetType::Button && widget.answer == kMaterialsOwnAnswer)
				{
					widget.enabled = host::StarRing_ChoiceOf(hand->ring) <= SkyRing::kMaterials;
				}
			}
		};

		// a number typed: on the sky once every box holds a good one (half a number changes nothing yet)
		spec.onEdit = [body, hand, typedIn](std::vector<host::DialogWidget> &widgets, size_t)
		{
			StarSystem::Ring ring = hand->ring;
			std::string why;

			if (host::StarRing_FromTyped(typedIn(widgets), &ring, &why))
			{
				ShowTheRing(hand, body, ring);
				widgets[0].text = host::StarRing_Words(hand->ring);
			}
		};

		host::Dialogs_Form(spec, [body, hand, opened, then, typedIn](int32_t answer, std::vector<host::DialogWidget> const &widgets)
		{
			if (answer == kMaterialsOwnAnswer)
			{
				ShowTheRing(hand, body, host::StarRing_Picked(hand->ring, host::StarRing_ChoiceOf(hand->ring)));
				TuneTheRing(body, hand, opened, then);
				return;
			}

			if (answer != host::kDialogOk)
			{
				ShowTheRing(hand, body, opened);
				then();
				return;
			}

			StarSystem::Ring ring = hand->ring;
			std::string why;

			if (!host::StarRing_FromTyped(typedIn(widgets), &ring, &why))
			{
				// said in a box, then the form again with the last good numbers
				host::Dialogs_Message("Sky Map: the ring not changed: " + why, [body, hand, opened, then]() { TuneTheRing(body, hand, opened, then); });
				return;
			}

			ShowTheRing(hand, body, ring);
			then();
		});
	}

	// The ring's row in the settings form as the ring in hand has it: the drop-down's rows, and the button off while there is no ring to tune
	int32_t const kTuneAnswer = 13;

	void PutTheRingsRow(std::vector<host::DialogWidget> *widgets, size_t ringCombo, StarSystem::Ring const &ring)
	{
		if (ringCombo + 1 < widgets->size())
		{
			host::DialogWidget &combo = (*widgets)[ringCombo];

			combo.items = host::StarRing_Choices(ring);
			combo.selected = host::StarRing_ChoiceOf(ring);
			combo.text = host::StarRing_Words(ring);
			(*widgets)[ringCombo + 1].enabled = !StarSystem::NoRing(ring);
		}
	}

	void OpenSettings(host::StarEditHost const &editor, int body, host::DialogFormSpec const &spec, size_t ringCombo, std::shared_ptr<RingInHand> const &hand);

	// THE SETTINGS FORM (star_edit.h): the type's drop-down first, then each number in an edit, its words to its right; Ok and Cancel under them. A pick
	// in the drop-down fills a star's type's numbers in the edits below (each still editable); a planet's its axis tilt alone; a moon's none
	// (StarEdit_TypeNumbers)
	void EditSettings(host::StarEditHost const &editor, int body)
	{
		bool inLevel = false;
		StarSystem::System const system = Current(&inLevel);
		std::vector<std::string> const labels = host::StarEdit_SettingsLabels(system, body);
		std::vector<std::string> const now = host::StarEdit_SettingsNow(system, body);
		bool const star = IsStar(system, body);

		if (labels.empty() || now.size() != labels.size())
		{
			return;
		}

		host::DialogFormSpec spec;
		int32_t y = 0x12;
		std::vector<std::string> types;

		if (star)
		{
			for (int type = 0; type < kStarTypes; type++)
			{
				types.push_back(StarTypeName(type));
			}
		}
		else
		{
			types = host::StarEdit_Types(system, body);
		}

		spec.title = "Sky Map: " + NameOf(system, body) + "'s settings";
		spec.width = 520;

		host::DialogWidget combo, comboLabel;

		combo.type = host::DialogWidgetType::Combo;
		combo.box = { 0x1e, y, 0x118, 0x12 };
		combo.items = types;
		combo.selected = host::StarEdit_TypeShown(system, body);
		combo.text = (combo.selected >= 0 && (size_t)combo.selected < types.size()) ? types[(size_t)combo.selected] : std::string();   // the box shows what it is now
		combo.listRows = 10;
		comboLabel.type = host::DialogWidgetType::Label;
		comboLabel.box = { 0x13e, y, 0xb4, 0x12 };
		comboLabel.text = star ? "Star type" : (system.bodies[body].kind == StarSystem::kPlanet ? "Planet type" : "Moon type");
		spec.widgets.push_back(combo);
		spec.widgets.push_back(comboLabel);
		y += 0x1e;

		for (size_t i = 0; i < labels.size(); i++)
		{
			host::DialogWidget edit, label;

			edit.type = host::DialogWidgetType::Edit;
			edit.box = { 0x1e, y, 0x96, 0x12 };
			edit.text = now[i];
			edit.most = 10;
			label.type = host::DialogWidgetType::Label;
			label.box = { 0xbe, y, 0x140, 0x12 };
			label.text = labels[i];
			// A STAR'S ROWS BY ITS TYPE (StarRowShown): shown while the type picked takes them (the type's pick shows or hides them, onChange below)
			edit.visible = label.visible = !star || StarRowShown(host::StarEdit_TypeOf(system, body), i);
			spec.widgets.push_back(edit);
			spec.widgets.push_back(label);
			y += 0x18;
		}

		// THE AIR SECTION, a planet's or a moon's (star_air.h): its air drop-down (VACUUM, then the game's airs by name, in the record's numbering)
		// and its tint. After the numbers, so the type's drop-down stays the form's first and the numbers its first edits
		if (!star)
		{
			StarSystem::Body const &one = system.bodies[body];
			std::vector<std::string> const airs = host::StarAir_Choices();
			host::DialogWidget air, airLabel, tint, tintLabel;

			air.type = host::DialogWidgetType::Combo;
			air.box = { 0x1e, y, 0x118, 0x12 };
			air.items = airs;
			air.selected = (one.airKind >= 0 && (size_t)one.airKind < airs.size()) ? one.airKind : 0;
			air.text = airs.empty() ? std::string() : airs[(size_t)air.selected];   // the box shows what it is now
			air.listRows = 12;
			airLabel.type = host::DialogWidgetType::Label;
			airLabel.box = { 0x13e, y, 0xb4, 0x12 };
			airLabel.text = "Air";
			spec.widgets.push_back(air);
			spec.widgets.push_back(airLabel);
			y += 0x1e;

			tint.type = host::DialogWidgetType::Edit;
			tint.box = { 0x1e, y, 0x96, 0x12 };
			tint.text = host::StarAir_TintWords(one.airTint);
			tint.most = 7;
			tintLabel.type = host::DialogWidgetType::Label;
			tintLabel.box = { 0xbe, y, 0x140, 0x12 };
			tintLabel.text = "Air's tint, RRGGBB (empty: the air's own)";
			spec.widgets.push_back(tint);
			spec.widgets.push_back(tintLabel);
			y += 0x18;

			// ITS WIND (star_air.h, a proof since 2026-12-14): the clouds' speed round it, held while the editor runs, not in the level
			host::DialogWidget wind, windLabel;

			wind.type = host::DialogWidgetType::Edit;
			wind.box = { 0x1e, y, 0x96, 0x12 };
			wind.text = std::to_string(host::StarAir_WindOf(body));
			wind.most = 4;
			windLabel.type = host::DialogWidgetType::Label;
			windLabel.box = { 0xbe, y, 0x140, 0x12 };
			windLabel.text = "Wind, km/h: its clouds go round (not saved)";
			spec.widgets.push_back(wind);
			spec.widgets.push_back(windLabel);
			y += 0x18;

			// THE PICTURE (added 2026-12-14): the form's third drop-down. BY ITS TYPE, then the type's own pictures, then every other; it shows the
			// name the record keeps (BY ITS TYPE when none)
			std::vector<std::string> const pictures = host::StarEdit_PictureRows(system, body, host::StarEdit_TypeOf(system, body));
			host::DialogWidget picture, pictureLabel;
			std::string const kept = StarSystem::NoPicture(one.picture) ? std::string() : host::StarEdit_PictureOf(system, body);
			auto const at = std::find(pictures.begin(), pictures.end(), kept);

			picture.type = host::DialogWidgetType::Combo;
			picture.box = { 0x1e, y, 0x118, 0x12 };
			picture.items = pictures;
			picture.selected = (kept.empty() || at == pictures.end()) ? 0 : (int)(at - pictures.begin());
			picture.text = pictures.empty() ? std::string() : pictures[(size_t)picture.selected];
			picture.listRows = 12;
			pictureLabel.type = host::DialogWidgetType::Label;
			pictureLabel.box = { 0x13e, y, 0xb4, 0x12 };
			pictureLabel.text = "Picture";
			spec.widgets.push_back(picture);
			spec.widgets.push_back(pictureLabel);
			y += 0x1e;

			// TIDALLY LOCKED (added 2026-12-14, the record's layout 4): always shows its parent the same face (StarEdit_SetTidalLock)
			host::DialogWidget lock, lockLabel;

			lock.type = host::DialogWidgetType::Check;
			lock.box = { 0x1e, y, 12, 12 };
			lock.checked = one.tidalLock != 0;
			lockLabel.type = host::DialogWidgetType::Label;
			lockLabel.box = { 0x1e + 0x10, y, 0x1b0, 0x12 };
			lockLabel.text = "Tidally locked: always faces " + host::StarEdit_FacesWords(system, body);
			spec.widgets.push_back(lock);
			spec.widgets.push_back(lockLabel);
			y += 0x18;

			// A MAGNETIC FIELD (added 2026-12-14, the record's layout 5): on or off, and how strong (StarEdit_SetField); by night, with an air, its aurora
			host::DialogWidget field, fieldLabel, strength, strengthLabel;

			field.type = host::DialogWidgetType::Check;
			field.box = { 0x1e, y, 12, 12 };
			field.checked = one.field != 0;
			fieldLabel.type = host::DialogWidgetType::Label;
			fieldLabel.box = { 0x1e + 0x10, y, 0x1b0, 0x12 };
			fieldLabel.text = "Magnetic field (by night, with an air: its aurora)";
			spec.widgets.push_back(field);
			spec.widgets.push_back(fieldLabel);
			y += 0x18;

			strength.type = host::DialogWidgetType::Edit;
			strength.box = { 0x1e, y, 0x96, 0x12 };
			strength.text = std::to_string(one.fieldStrength > 0 ? one.fieldStrength : StarSystem::kEarthField);
			strength.most = 5;
			strengthLabel.type = host::DialogWidgetType::Label;
			strengthLabel.box = { 0xbe, y, 0x140, 0x12 };
			strengthLabel.text = "Magnetic field strength, Earth = 100";
			spec.widgets.push_back(strength);
			spec.widgets.push_back(strengthLabel);
			y += 0x18;

			// ITS CLOUDS' STRENGTH (added 2026-12-14, the record's layout 6; asked, relayed: "let's have a editable cloud strenght too if people want
			// to make it stronger even at night"): how bright the sky's clouds are seen from it, 100 as before (StarEdit_SetClouds). The last row,
			// so every row before it keeps its place
			host::DialogWidget clouds, cloudsLabel;

			clouds.type = host::DialogWidgetType::Edit;
			clouds.box = { 0x1e, y, 0x96, 0x12 };
			clouds.text = std::to_string(one.cloudStrength);
			clouds.most = 4;
			cloudsLabel.type = host::DialogWidgetType::Label;
			cloudsLabel.box = { 0xbe, y, 0x140, 0x12 };
			cloudsLabel.text = "Cloud strength, 100 = as now (0 to 1000)";
			spec.widgets.push_back(clouds);
			spec.widgets.push_back(cloudsLabel);
			y += 0x18;
		}

		// ITS RING (added 2026-12-30, the record's layout 7): a planet's fourth drop-down, None or a material, and the button to its own form. The ring is read from the one in hand, not from the
		// row, so the row is found by its place (ringCombo) and no other row moves
		std::shared_ptr<RingInHand> const hand = std::make_shared<RingInHand>();
		size_t ringCombo = SIZE_MAX;

		if (host::StarRing_CanWear(system, body))
		{
			host::DialogWidget ring, tune, ringLabel;

			hand->ring = system.bodies[body].ring;
			ring.type = host::DialogWidgetType::Combo;
			ring.box = { 0x1e, y, 0x118, 0x12 };
			ring.listRows = 10;
			tune.type = host::DialogWidgetType::Button;
			tune.box = { 0x18a, y, 0x6e, 0x10 };
			tune.text = "Tune the ring";
			tune.answer = kTuneAnswer;
			ringLabel.type = host::DialogWidgetType::Label;
			ringLabel.box = { 0x13e, y, 0x46, 0x12 };
			ringLabel.text = "Rings";
			ringCombo = spec.widgets.size();
			spec.widgets.push_back(ring);
			spec.widgets.push_back(tune);
			spec.widgets.push_back(ringLabel);
			PutTheRingsRow(&spec.widgets, ringCombo, hand->ring);
			y += 0x1e;

			// the planet the map stands on is never on its own sky, so neither is its ring: said here, or a ring picked and not seen looks like a fault
			if (body == system.standsOn)
			{
				host::DialogWidget unseen;

				unseen.type = host::DialogWidgetType::Label;
				unseen.box = { 0x1e, y, 0x1da, 0x12 };
				unseen.text = "The map stands on this planet: its ring isn't on its sky";
				spec.widgets.push_back(unseen);
				y += 0x18;
			}
		}

		host::DialogWidget ok, cancel;

		ok.type = cancel.type = host::DialogWidgetType::Button;
		ok.box = { spec.width / 4, y + 6, 0x32, 0x10 };
		ok.text = "Ok";
		ok.answer = host::kDialogOk;
		cancel.box = { spec.width / 2, y + 6, 0x32, 0x10 };
		cancel.text = "Cancel";
		cancel.answer = host::kDialogEscape;
		spec.widgets.push_back(ok);
		spec.widgets.push_back(cancel);
		spec.height = y + 6 + 0x3c;

		// a type picked: its numbers in the edits below (the system as it is now, so a planet keeps its orbit)
		spec.onChange = [body, ringCombo, hand](std::vector<host::DialogWidget> &widgets, size_t changed)
		{
			// the ring's drop-down: its ring in hand, and on the sky
			if (changed == ringCombo)
			{
				ShowTheRing(hand, body, host::StarRing_Picked(hand->ring, widgets[ringCombo].selected));
				PutTheRingsRow(&widgets, ringCombo, hand->ring);
				return;
			}

			// only the type's drop-down (the form's first part, its first combo) fills the numbers; another section's drop-down (a planet's air) doesn't
			if (changed != 0)
			{
				return;
			}

			bool inLevelNow = false;
			StarSystem::System const nowSystem = Current(&inLevelNow);
			int type = -1;

			for (host::DialogWidget const &widget : widgets)
			{
				if (widget.type == host::DialogWidgetType::Combo)
				{
					type = widget.selected;   // the first drop-down: the type
					break;
				}
			}

			std::vector<std::string> const numbers = host::StarEdit_TypeNumbers(nowSystem, body, type);

			// a star's rows shown as the type picked takes them (StarRowShown): each number's edit and the label after it
			if (IsStar(nowSystem, body))
			{
				size_t edits = 0;

				for (size_t k = 0; k + 1 < widgets.size(); k++)
				{
					if (widgets[k].type == host::DialogWidgetType::Edit && edits <= kBeamRow)
					{
						widgets[k].visible = widgets[k + 1].visible = StarRowShown(type, edits++);
					}
				}
			}
			size_t at = 0;
			int combos = 0;

			// an empty number leaves its edit as it is (a planet's type fills its axis tilt alone)
			for (host::DialogWidget &widget : widgets)
			{
				if (widget.type == host::DialogWidgetType::Edit && at < numbers.size())
				{
					if (!numbers[at].empty())
					{
						widget.text = numbers[at];
					}

					at++;
				}

				// the Picture drop-down (the third): the new type's own pictures listed first, BY ITS TYPE picked
				if (widget.type == host::DialogWidgetType::Combo && ++combos == 3)
				{
					widget.items = host::StarEdit_PictureRows(nowSystem, body, type);
					widget.selected = 0;
					widget.text = widget.items.empty() ? std::string() : widget.items[0];
				}
			}
		};

		OpenSettings(editor, body, spec, ringCombo, hand);
	}

	// The settings form put up, and what its answer does. Apart from EditSettings because the ring's own form comes back to it, every box as it was left
	void OpenSettings(host::StarEditHost const &editor, int body, host::DialogFormSpec const &spec, size_t ringCombo, std::shared_ptr<RingInHand> const &hand)
	{
		host::Dialogs_Form(spec, [editor, body, spec, ringCombo, hand](int32_t answer, std::vector<host::DialogWidget> const &widgets)
		{
			if (answer == kTuneAnswer)
			{
				// the boxes' words, picks and ticks as they are now, in the places the form gave its parts (the open form's are the screen's)
				host::DialogFormSpec again = spec;

				for (size_t i = 0; i < again.widgets.size() && i < widgets.size(); i++)
				{
					host::DialogRect const place = again.widgets[i].box;

					again.widgets[i] = widgets[i];
					again.widgets[i].box = place;
				}

				TuneTheRing(body, hand, hand->ring, [editor, body, again, ringCombo, hand]()
				{
					host::DialogFormSpec back = again;

					PutTheRingsRow(&back.widgets, ringCombo, hand->ring);
					OpenSettings(editor, body, back, ringCombo, hand);
				});
				return;
			}

			PutTheSkyBack(hand);   // the kept system on the sky again, whatever the answer: an Ok that is refused leaves it there

			bool inLevelNow = false;
			StarSystem::System const nowSystem = Current(&inLevelNow);

			if (answer != host::kDialogOk)
			{
				editor.say("Sky Map: " + NameOf(nowSystem, body) + ": its settings as they were");
				return;
			}

			// the type is the FIRST drop-down, and these numbers the first edits, as many as the labels: a section added after them (a planet's air)
			// reads its own widgets after these
			int type = -1;
			bool typeSeen = false;
			size_t const count = host::StarEdit_SettingsLabels(nowSystem, body).size();
			std::vector<std::string> typed;
			int airChoice = 0;     // the air section's, a planet's or a moon's: the form's second drop-down and the edit after the numbers
			bool airSeen = false, tintSeen = false, windSeen = false, pictureSeen = false;
			bool lockSeen = false, lockChecked = false;   // the Tidally locked box, a planet's or a moon's
			bool fieldSeen = false, fieldChecked = false, strengthSeen = false;   // the Magnetic field box (the second box) and its strength (the edit after the wind)
			std::string strengthText;
			bool cloudsSeen = false;   // the Cloud strength, a planet's or a moon's: the edit after the field's strength
			std::string cloudsText;
			std::string tintText, windText;
			std::string pictureText;   // the Picture drop-down's row, a planet's or a moon's (the third)

			for (host::DialogWidget const &widget : widgets)
			{
				if (widget.type == host::DialogWidgetType::Combo && !typeSeen)
				{
					type = widget.selected;
					typeSeen = true;
				}
				else if (widget.type == host::DialogWidgetType::Combo && !airSeen)
				{
					airChoice = widget.selected;
					airSeen = true;
				}
				else if (widget.type == host::DialogWidgetType::Combo && !pictureSeen)
				{
					pictureText = (widget.selected > 0 && (size_t)widget.selected < widget.items.size()) ? widget.items[(size_t)widget.selected] : std::string();
					pictureSeen = true;
				}
				else if (widget.type == host::DialogWidgetType::Edit && typed.size() < count)
				{
					typed.push_back(widget.text);
				}
				else if (widget.type == host::DialogWidgetType::Edit && !tintSeen)
				{
					tintText = widget.text;
					tintSeen = true;
				}
				else if (widget.type == host::DialogWidgetType::Edit && !windSeen)
				{
					windText = widget.text;
					windSeen = true;
				}
				else if (widget.type == host::DialogWidgetType::Edit && !strengthSeen)
				{
					strengthText = widget.text;
					strengthSeen = true;
				}
				else if (widget.type == host::DialogWidgetType::Edit && !cloudsSeen)
				{
					cloudsText = widget.text;
					cloudsSeen = true;
				}
				else if (widget.type == host::DialogWidgetType::Check && !lockSeen)
				{
					lockChecked = widget.checked;
					lockSeen = true;
				}
				else if (widget.type == host::DialogWidgetType::Check && !fieldSeen)
				{
					fieldChecked = widget.checked;
					fieldSeen = true;
				}
			}

			// the type as it was (none picked, or the same) keeps the kind: only the numbers change
			int const typeAsked = (type == host::StarEdit_TypeShown(nowSystem, body)) ? -1 : type;

			// THE REST OF THE OK, with the planets pushed out of a grown star's way (his Yes) or not
			auto const finish = [editor, body, typeAsked, typed, airSeen, airChoice, tintText, pictureSeen, pictureText, lockSeen, lockChecked, fieldSeen, fieldChecked, strengthSeen, strengthText, cloudsSeen, cloudsText, windSeen, windText, ringCombo, hand](bool pushPlanets)
			{
				bool inLevelNow = false;
				StarSystem::System const nowSystem = Current(&inLevelNow);
				host::StarEditDone done = host::StarEdit_SetSettings(nowSystem, body, typeAsked, typed, pushPlanets);

				// THE AIR SECTION, a planet's or a moon's: its own sum (star_air.h) on the system the settings made. Refused in its words, and then nothing
				// is written at all; else it is part of what changed (said below). Either way one Read (the gate) and one write, in Keep
				if (done.done && airSeen)
				{
					StarSystem::System withAir = done.system;
					std::string airWords;

					if (host::StarAir_Set(&withAir, body, airChoice, tintText, &airWords))
					{
						done.system = withAir;
					}
					else
					{
						done.done = false;
						done.words = NameOf(nowSystem, body) + " not changed: " + airWords;
					}
				}

				// THE PICTURE: the one picked kept by name in the body's record (BY ITS TYPE: its type's, TypePicture). Only a name of the drop-down's
				// own rows (never typed), checked again by StarEdit_SetPicture and then by the game's reader, as every change.
				// BY ITS TYPE on a record that keeps no picture yet waits until the rest of the form is done (below): it is the same picture to the game,
				// so it is written only with some other change, and an Ok that changed nothing else writes nothing
				bool const typePictureWaits = pictureSeen && pictureText.empty() && nowSystem.bodies[body].picture[0] == 0;
				std::string const typePicture = typePictureWaits ? TypePicture(done.system, body) : std::string();   // its name taken here, as before

				if (done.done && pictureSeen && !typePictureWaits &&
					!host::StarEdit_SetPicture(&done.system, body, pictureText.empty() ? TypePicture(done.system, body) : pictureText))
				{
					done.done = false;
					done.words = NameOf(nowSystem, body) + " not changed: that picture's name isn't one the game reads";
				}

				// TIDALLY LOCKED: the box, on the system the settings made (locked, its day is its turn). Refused in its words, and nothing written
				if (done.done && lockSeen && (done.system.bodies[body].tidalLock != 0) != lockChecked)
				{
					host::StarEditDone const locking = host::StarEdit_SetTidalLock(done.system, body, lockChecked);

					done.done = locking.done;
					done.system = locking.done ? locking.system : done.system;
					done.words = locking.done ? done.words : NameOf(nowSystem, body) + " not changed: " + locking.words;
				}

				// THE MAGNETIC FIELD: the box and its strength, on the system the rest made. Refused in its words, and nothing written
				if (done.done && fieldSeen)
				{
					host::StarEditDone const fielding = host::StarEdit_SetField(done.system, body, fieldChecked,
						strengthSeen ? strengthText : std::to_string(done.system.bodies[body].fieldStrength));

					done.done = fielding.done;
					done.system = fielding.done ? fielding.system : done.system;
					done.words = fielding.done ? done.words : NameOf(nowSystem, body) + " not changed: " + fielding.words;
				}

				// ITS CLOUDS' STRENGTH: on the system the rest made. Refused in its words, and nothing written
				if (done.done && cloudsSeen)
				{
					host::StarEditDone const clouding = host::StarEdit_SetClouds(done.system, body, cloudsText);

					done.done = clouding.done;
					done.system = clouding.done ? clouding.system : done.system;
					done.words = clouding.done ? done.words : NameOf(nowSystem, body) + " not changed: " + clouding.words;
				}

				// ITS RING, a planet's: the one in hand, on the system the rest made. Refused in its words, and nothing written
				std::string ringWords;

				if (done.done && ringCombo != SIZE_MAX && !host::StarRing_Set(&done.system, body, hand->ring, &ringWords))
				{
					done.done = false;
					done.words = NameOf(nowSystem, body) + " not changed: " + ringWords;
				}

				// BY ITS TYPE'S NAME, waiting (above), written now when anything else of the record changed (a fix of 2026-12-14: an Ok that changed only
				// the wind wrote the type's picture name into a record with none, so the level was changed and Exit asked "Save changes?")
				if (done.done && typePictureWaits && !SameRecord(nowSystem, done.system) &&
					!host::StarEdit_SetPicture(&done.system, body, typePicture))
				{
					done.done = false;
					done.words = NameOf(nowSystem, body) + " not changed: that picture's name isn't one the game reads";
				}

				// ITS WIND (a proof, star_air.h): not in the level, so it is set here whatever else the form did; one typed wrong is said and kept as it was
				std::string windWords;

				if (windSeen)
				{
					int const was = host::StarAir_WindOf(body);
					int kmh = was;

					if (!host::StarAir_WindFrom(windText, &kmh))
					{
						windWords = "wind not changed: a whole number of km/h, 0 to " + std::to_string(host::kMostWind);
					}
					else if (kmh != was)
					{
						host::StarAir_SetWind(body, kmh);
						windWords = "wind " + std::to_string(was) + " to " + std::to_string(kmh) + " km/h (not saved)";
					}
				}

				// what changed, in the room Sky Map's own words leave it on the status line: in the level, or as a draft
				if (done.done)
				{
					done.words = ChangeWords(nowSystem, done.system, body, ChangeRoom(inLevelNow)) + (done.pushedWords.empty() ? std::string() : "; " + done.pushedWords);
				}

				if (!windWords.empty() && done.done && SameRecord(nowSystem, done.system))
				{
					editor.say("Sky Map: " + NameOf(nowSystem, body) + ": " + windWords);
					return;
				}

				if (!windWords.empty())
				{
					done.words += "; " + windWords;
				}

				// EVERY REFUSAL OF THE FORM'S OK IN A MESSAGE BOX (2026-12-14): the status line alone was missed twice the same day ("selecting star
				// type to pulsar doesn't do anything", "I tried red giant and then red super giant and it didn't switch to supergiant", his words)
				done.inABox = true;
				Keep(done, inLevelNow, editor);
			};

			// A STAR GROWN PAST ITS PLANETS: his question first (kPushQuestion), Yes or Cancel. Cancel changes nothing, the wind too
			if (host::StarEdit_SetSettings(nowSystem, body, typeAsked, typed).askToPush)
			{
				host::Dialogs_Confirm(kPushQuestion, [editor, body, finish](bool yes)
				{
					if (yes)
					{
						finish(true);
						return;
					}

					bool inLevel = false;

					editor.say("Sky Map: " + NameOf(Current(&inLevel), body) + " not changed: its planets' orbits kept as they were");
				}, "Cancel");
				return;
			}

			finish(false);
		});
	}
}

bool host::StarEdit_DraftIsGood(StarSystem::System const &system, std::string *why)
{
	if (system.count < 1 || system.count > StarSystem::kMostBodies)
	{
		*why = "the system's record couldn't be made";
		return false;
	}

	std::vector<char> body((size_t)StarSystem::BytesFor(system), 0);

	if (StarSystem::Write(system, reinterpret_cast<unsigned char *>(body.data()), (int)body.size()) != (int)body.size())
	{
		*why = "the system's record couldn't be made";
		return false;
	}

	StarSystem::System read = {};
	StarSystem::Reading const reading = StarSystem::Read(body.data(), (int)body.size(), &read);

	// held only when every rule but the last two passed: the map stands on a star (no planet yet). The reader checks that after every body's rules
	if (!reading.read && reading.why && strcmp(reading.why, "the map stands on a star") == 0)
	{
		return true;
	}

	*why = reading.read ? "it is a whole system, not a draft" : std::string("the game would refuse it: ") + (reading.why ? reading.why : "");
	return false;
}

std::vector<host::StarEditRow> host::StarEdit_PopupRows()
{
	bool inLevel = false;
	StarSystem::System const system = Current(&inLevel);
	int const selected = SelectedBody();
	bool const picked = selected >= 0 && selected < system.count;
	std::string const name = picked ? NameOf(system, selected) : std::string("(select a body first)");
	std::vector<StarEditRow> rows(kStarEditRows);

	// the three adds: each one tried on the system as it is now (the sums change nothing), so a row is off exactly when its pick would be refused
	StarEditAdd const adds[3] = { StarEditAdd::Star, StarEditAdd::Planet, StarEditAdd::Moon };
	char const *const addWords[3] = { "Add a star", "Add a planet", "Add a moon" };

	for (int i = 0; i < 3; i++)
	{
		StarEditDone const tried = StarEdit_Add(system, selected, adds[i]);

		rows[i].words = addWords[i];
		rows[i].on = tried.done || tried.askToPush;   // one that would ask his question (kPushQuestion) is on
		rows[i].whyOff = tried.done ? std::string() : "Sky Map: " + StatusSafe(tried.words);
	}

	rows[3].words = "Edit " + name;
	rows[3].on = !StarEdit_Types(system, selected).empty();
	rows[3].whyOff = rows[3].on ? std::string() : "Sky Map: select a body first (click it), then right-click, Edit";

	StarEditDone const removed = StarEdit_Remove(system, selected);

	rows[4].words = "Remove " + name;
	rows[4].on = removed.done;
	rows[4].whyOff = removed.done ? std::string() : "Sky Map: " + StatusSafe(removed.words);
	return rows;
}

void host::StarEdit_PopupPick(StarEditHost const &editor, int place)
{
	bool inLevelNow = false;
	StarSystem::System const now = Current(&inLevelNow);
	int const chosen = SelectedBody();

	if (place == 0 || place == 1 || place == 2)
	{
		StarEditAdd const what = (place == 0) ? StarEditAdd::Star : ((place == 1) ? StarEditAdd::Planet : StarEditAdd::Moon);
		StarEditDone const tried = StarEdit_Add(now, chosen, what);

		// a planet too near the new pair: his question first (kPushQuestion), Yes or Cancel
		if (tried.askToPush)
		{
			Dialogs_Confirm(kPushQuestion, [editor, chosen, what](bool yes)
			{
				bool inLevel = false;
				StarSystem::System const nowToo = Current(&inLevel);

				if (!yes)
				{
					editor.say("Sky Map: no second star: the planets' orbits kept as they were");
					return;
				}

				Keep(StarEdit_Add(nowToo, chosen, what, true), inLevel, editor);
			}, "Cancel");
			return;
		}

		Keep(tried, inLevelNow, editor);
	}
	else if (place == 3)
	{
		if (StarEdit_Types(now, chosen).empty())
		{
			editor.say("Sky Map: select a body first (click it), then right-click, Edit");
			return;
		}

		EditSettings(editor, chosen);   // THE SETTINGS FORM (star_edit.h): its type a drop-down first, then its numbers
	}
	else if (place == 4)
	{
		std::vector<int> const moons = StarEdit_MoonsOf(now, chosen);
		StarEditDone const removed = StarEdit_Remove(now, chosen);

		// ASKED ONLY WHEN IT CAN BE DONE (a fix of 2026-12-12): a removal the rules refuse (the map stands on the planet, or on one of its
		// moons) is refused at once, in the same words. Before, the question was asked first, and its Yes was then refused
		if (chosen < 0 || chosen >= now.count || moons.empty() || !removed.done)
		{
			Keep(removed, inLevelNow, editor);
			return;
		}

		std::string names;

		for (int moon : moons)
		{
			names += (names.empty() ? "" : ", ") + NameOf(now, moon);
		}

		Dialogs_Confirm("Remove " + NameOf(now, chosen) + "? Its moons go with it: " + names + ".", [editor, chosen](bool yes)
		{
			if (!yes)
			{
				editor.say("Sky Map: nothing removed");
				return;
			}

			bool inLevelThen = false;
			StarSystem::System const then = Current(&inLevelThen);

			Keep(StarEdit_Remove(then, chosen), inLevelThen, editor);
		});
	}
}

namespace
{
	// THE LEVEL'S CAMERA WHILE SKY MAP IS UP (added 2026-12-12, ours): the editor has one camera, and Sky Map's opening view moves it far above the
	// system's middle, looking down. The camera as it was is kept here as Sky Map is entered and given back as it is left, so the next mode starts where the
	// last one left off, and the mode's Exit saves that place in the camera's slot, never Sky Map's view
	FlyCamera levelCamera = {};
	bool levelCameraKept = false;
}

StarSystem::System const *host::StarEdit_Draft()
{
	return DraftNow(LevelObjects_OpenForEdit());
}

bool host::StarEdit_ChangedDraftHeld()
{
	StarSystem::System const *const held = DraftNow(LevelObjects_OpenForEdit());

	return held && !IsTheStartSun(*held);
}

bool host::StarEdit_DraftLetGo(std::string *words)
{
	DraftNow(LevelObjects_OpenForEdit());   // (so a level opened under any screen is noticed here, not only when Sky Map next asks for the system)

	if (!draftLetGoWaits)
	{
		return false;
	}

	StarSystem::System const gone = draftLetGo;

	draftLetGo = StarSystem::System{};
	draftLetGoWaits = false;

	// the start's lone sun is the editor's own, made again for every level with no system: nothing of the user's went with it
	if (IsTheStartSun(gone))
	{
		return false;
	}

	if (words)
	{
		*words = "Sky Map: the stars made on the level that was open before are let go: they were never written into a level";
	}

	return true;
}

void host::StarEdit_EnteredSkyMap(FlyCamera *camera)
{
	if (!camera)
	{
		return;
	}

	levelCamera = *camera;
	levelCameraKept = true;

	// THE OPENING VIEW, with a system or without one: from above the system's middle, looking straight down at it (as Sky Map's scenes look at
	// a system). Before 2026-12-12 a system kept the camera where the level view left it, and a level opened with its system saved showed it
	// from the level's start, looking level: the orbits a line across the view, the star and the home off its edges, nothing to click. Every
	// entry from another screen opens here (our choice, 2026-12-12); inside Sky Map only the user moves it, and W shows the level from it, as before
	camera->x = 0;
	camera->y = -80000;
	camera->z = 0;
	camera->turn = 0;
	camera->look = 1024;
	camera->roll = 0;
	FlyCamera_Hold(camera);

	// A LEVEL WITH NO SYSTEM OPENS ON A SUN (added 2026-12-14, the lead's proposal for the start view: "the sun is in memory only until the first
	// change"): a level with no AVPXSYST record at all, and no draft held for it, gets one plain star as its draft. A draft is never written into
	// the level and this one is no change kept (no Ctrl+Z for it, the level not marked changed), so the level is untouched until a planet is
	// added. A level whose record the game refuses gets none: its record stays as it is, and Sky Map says why it is refused, as before
	OpenLevelFile *const open = LevelObjects_OpenForEdit();
	host::AvpxBlock block;

	StarSystem::System const *const heldDraft = DraftNow(open);   // the draft held for this level, if any

	if (open && !heldDraft && host::AvpxData_Read(open, &block) == host::AvpxDataResult::Done && !block.damaged)
	{
		StarSystem::System taken = {};
		bool has = false;

		host::StarOrbit_TakeRecord(block.records, &taken, &has);

		if (!has)
		{
			host::StarEditDone const sun = host::StarEdit_Add(StarSystem::System{}, -1, host::StarEditAdd::Star);
			std::string why;

			if (sun.done && host::StarEdit_DraftIsGood(sun.system, &why))
			{
				SetDraft(&sun.system);
			}
		}
	}
	else if (open && heldDraft && !SunLight_SkyBodiesUp() && !IsTheStartSun(*heldDraft))
	{
		// a draft the user changed, held while the level was loaded again (a mode change reads the level and takes the sky's system off): put back on
		DraftOnTheSky(heldDraft);
	}

	// THE START VIEW'S DISTANCE (the ask: 1.3 times the orbit Add a planet gives): the orbit a planet added now would take, read from the add
	// itself (so it follows the add's own rule), times kStartPastNewOrbit; the camera goes farther when the whole system needs it
	bool inLevel = false;
	host::StarEditDone const planet = host::StarEdit_Add(Current(&inLevel), -1, host::StarEditAdd::Planet);
	double const newOrbitKm = (planet.done && planet.selected >= 0 && planet.selected < planet.system.count) ?
		(double)planet.system.bodies[planet.selected].farthest * 1000.0 : 0.0;

	host::StarProof_CameraStart(kStartPastNewOrbit * newOrbitKm);
}

void host::StarEdit_LeftSkyMap(FlyCamera *camera)
{
	if (!camera || !levelCameraKept)
	{
		return;   // given back already (the mode's Exit gives it back first, the screen change after it finds nothing kept)
	}

	*camera = levelCamera;
	FlyCamera_Hold(camera);
	levelCameraKept = false;
}
