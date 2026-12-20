// star_air.h (written 2026-12-08 for AVP_OpenInteng): A PLANET'S OR A MOON'S AIR, set in Sky Map's settings form for a
// body (the star editing's form, star_edit.cpp EditSettings: this file's section sits between its numbers and Ok). AVPXSYST layout 3 (avpx
// avpx/game/weather-water/star_system.h, Body::airKind and airTint) carries it; the game's sky takes the air of the body the map stands on (avpx sun_light.h,
// SunSums::AirOfTheHome), and Sky Map's ball draws its rim (avpx editorBall.psh, A RIM OF AIR). AVP_OpenInteng's own code: see License.txt.
//
// THE CHOICE: the air combo's item i is air kind i: 0 "VACUUM", no air (the body's ball wears none, avpx sun_light.h BodyWears). Named so
// 2026-12-14, his words: "plus we need vacuum right (first option/usual for moons and gas giants which just means "don't apply the atmosphere
// shader")"; it was "NOT SAID", and the record keeps 0 as it was. ONE LIMIT, the game's: on the body the map stands on, 0 still lets the
// level's own sun record's air decide the sky, as before (SunSums::AirOfTheHome). 1 to kMostAir are the game's airs by their names, in the
// record's own numbering (SunSums::AirOf(i - 1)). THE TINT: the Edit's text, hostile as everything typed is: empty for
// the air's own day sky, or six hexadecimal digits RRGGBB (a leading # taken); a tint with no air is refused, as the game's reader refuses it.
// Nothing here writes: StarAir_Set changes the system it is given, and the form's Ok hands that to the one write (star_edit.h StarEdit_Keep),
// whose gate is the game's own reader.

#pragma once

#include <string>
#include <vector>

#include "star_system.h"

namespace host
{
	// The combo's items: "VACUUM" (air kind 0), then every air's name, in the record's numbering
	std::vector<std::string> StarAir_Choices();

	// The tint as typed: true, with *tint 0 for an empty text (the air's own day sky), or six hexadecimal digits after an optional '#'; false for
	// anything else, and *tint is left as it was
	bool StarAir_TintFrom(std::string const &text, int *tint);

	// The tint as the Edit shows it: "" for 0, else six capital hexadecimal digits
	std::string StarAir_TintWords(int tint);

	// The air of body `body` set in *system: airChoice (the combo's item) and the tint's text. False, with *words saying why and *system left as
	// it was, for a body that isn't one of the system's, a star (any kind but a planet or a moon) given an air, a choice past the list, a tint
	// that isn't one, or a tint with no air. True, with *words saying what was set. The words don't start with the mode's name: the one who shows them
	// does (the settings form's line starts "Sky Map: "; before 2026-12-12 they said it again inside it)
	bool StarAir_Set(StarSystem::System *system, int body, int airChoice, std::string const &tintText, std::string *words);

	// THE WIND (added 2026-12-14; relayed that day: "Add "wind speed" so the texture rotates"): how fast a planet's or a moon's
	// clouds go round it, east, in km/h. NOT IN THE RECORD: held only while the editor runs, not saved in the level, by the body's number; it goes
	// when the level does (StarAir_ForgetWinds, below).
	// A body whose wind was never set has kWindByDefault, every air the same: ours, picked 2026-12-14, a strong jet stream on Earth.
	// kMostWind is ours too: about Neptune's fastest
	int const kWindByDefault = 150;
	int const kMostWind = 2000;

	// Body `body`'s wind, km/h
	int StarAir_WindOf(int body);

	// The wind as typed, hostile as everything typed is: true with *kmh for one to four digits and nothing else, 0 to kMostWind; false for
	// anything else, and *kmh is left as it was
	bool StarAir_WindFrom(std::string const &text, int *kmh);

	// Body `body`'s wind set, held to 0 to kMostWind; a body number that is not 0 to StarSystem::kMostBodies - 1 is ignored
	void StarAir_SetWind(int body, int kmh);

	// Every body's wind back to kWindByDefault. The winds belong to the level that is open, by its bodies' numbers, so they go when the level does
	// (editor_main.cpp: CloseTheLevel, and OpenTheLevel as a level comes in, which together are every way a level goes or comes in): a wind set on a body
	// of one level must never be the wind of the same number in the next level opened in the same run
	void StarAir_ForgetWinds();

	// THE WINDS FOLLOW THEIR BODIES (added 2026-12-14). Sky Map's Remove numbers the bodies after the one taken out again, and Ctrl+Z gives them their
	// old numbers back; the winds are held by number, so they are moved with them (star_edit.cpp: Keep and StarEdit_TakeBack). Every body's wind, and
	// whether it was set, as a whole:
	struct StarAirWinds
	{
		int kmh[StarSystem::kMostBodies] = {};
		bool set[StarSystem::kMostBodies] = {};
	};

	StarAirWinds StarAir_Winds();
	void StarAir_PutWinds(StarAirWinds const &winds);

	// A REMOVAL: newNumber[i] is body i's number after it, -1 for a body taken out. Each body kept takes its own wind to its new number; a number no
	// body has any more has no wind set. A number outside the table is ignored
	void StarAir_RenumberWinds(std::vector<int> const &newNumber);

	// A REMOVAL TAKEN BACK, with the same newNumber: each body kept takes back the wind it has now under its number after the removal (so one set
	// since is kept), and each body taken out gets back the wind it had before it (`before`). A body past newNumber's end has no wind set (so taking
	// back an Add, with newNumber 0 to the old count - 1, drops the new body's wind)
	void StarAir_UnnumberWinds(std::vector<int> const &newNumber, StarAirWinds const &before);
}
