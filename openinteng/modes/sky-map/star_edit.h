// star_edit.h (written 2026-12-08 for the AvP port): EDITING THE LEVEL'S STAR SYSTEM ON SKY MAP. Asked for on 2026-12-08: "place
// star, place planet, select types of planets and atmospheres, etc", and how: "Editor for sky map should start "empty" pointing to the middle of the system,
// you right click and there is Add/Remove/Edit only one "center of gravity" per system, multiple stars are binary systems only and to add planets/moons you
// have to select the star (or binary system) as one thing and adding planets just add them orbiting whatever you first created, trying to create planets
// with no star system gives a warning that you need to create the star, moons give warning you need to select a planet, etc". AVP_OpenInteng's own code:
// see License.txt, "AVP_OpenInteng's own code".
//
// THE SHAPE (each rule as the record and the game's reader, avpx star_system.h StarSystem::Read, allow it):
//   - ONE MIDDLE. A single star stands still at the system's middle (closest 0, round the middle). A second star makes a BINARY: both go round the middle
//     on circles, half a turn apart, each as far out as the other's share of their two masses. A third is refused.
//   - PLANETS go round the middle, never round one star of a binary (a planet round a binary goes round both). MOONS go round a planet, never round a moon.
//   - A STAR ALONE IS A DRAFT. The game's reader refuses a system with no planet or moon for the map to stand on, so the stars added to a level with no
//     system are held here, drawn on Sky Map, until the first planet: that planet is the home, and the whole system is then written.
//   - EVERY CHANGE is built whole, then read again by the game's own reader on its exact bytes: a system it would refuse is never written, and the status
//     line says why, in its words. A draft is held only when the reader's one refusal is that the map stands on a star (every other rule passed).
//   - WRITING is as Sky Map's home is written (star_home.h): the first record the game takes, replaced in place (a level with none gets a new AVPXSYST),
//     the level swapped in whole in memory (AvpxData_Write), the game's sky given the new system at the same moment of its clock. Disk only at a save (Sky Map's Mode > Exit asks).
//
// THE NUMBERS A NEW BODY GETS, picked, and real in kind (every one is said where it is made, star_edit.cpp): a star from the game's star kinds (star_system.h
// StarKindNumber, "G, OUR SUN" first); a planet Earth's size, day and tilt, on the next orbit out; a moon our Moon's size; each turn by Kepler's law for the
// masses it goes round (a star's mass from its kind; a planet's from its size at the Earth's density). The record holds no mass, so a star the editor
// didn't make is taken as one of our sun's.

#pragma once

#include <stdint.h>

#include <functional>
#include <string>
#include <vector>

#include "avpx_data.h"     // AvpxRecord: the level's records, for Ctrl+Z after a change of them
#include "star_air.h"      // StarAirWinds: the winds, held by body number, moved with the bodies a removal numbers again
#include "star_system.h"

struct FlyCamera;   // level_view.h

namespace host
{
	// THE SUMS, on their own (no level, no renderer): each takes the system as it is (count 0 for none) and Sky Map's selected body (-1 none), and gives
	// back the system after it, or a refusal that says what to do instead
	struct StarEditDone
	{
		bool done = false;               // false: refused, nothing changes (words say why, and what to do)
		std::string words;               // the status line's
		StarSystem::System system = {};  // the system after it, when done
		int selected = -1;               // the body to select after it (-1 none)
		bool inABox = false;             // a refusal he must not miss: said in a message box too, not only on the status line (every refusal of the
		                                 // settings form's Ok, its sums' and the game's reader's alike: StarEdit_Keep)
		bool askToPush = false;          // refused until nobody is at the machine asked (added 2026-12-14): a star's face would reach past planets' closest points. The settings form
		                                 // and Add a star ask his question, Yes or Cancel; Yes does the same again with pushPlanets, the planets pushed out
		std::string pushedWords;         // after a push: each planet pushed, from and to (its closest point, thousands of km), for the status line
		std::vector<int> renumbered;     // a removal (StarEdit_Remove): each body's number after it, -1 for one taken out; empty: no body is numbered again.
		                                 // The change's keep moves the winds with it (star_air.h StarAir_RenumberWinds) (added 2026-12-14)
	};

	enum class StarEditAdd
	{
		Star,
		Planet,
		Moon,
	};

	StarEditDone StarEdit_Add(StarSystem::System const &system, int selected, StarEditAdd what, bool pushPlanets = false);

	// The moons going round a body (their numbers), for the confirm before a planet goes with them
	std::vector<int> StarEdit_MoonsOf(StarSystem::System const &system, int body);

	// The selected body taken out, and with it every moon going round it; the bodies after it are numbered again (their parents and the home too).
	// Selected after it: the body it went round, else the home (as numbered now)
	StarEditDone StarEdit_Remove(StarSystem::System const &system, int selected);

	// The looks a planet or a moon can have (star_edit.cpp's presets), or a star's 14 kinds (StarKindNumber's rows): empty for no body
	std::vector<std::string> StarEdit_Types(StarSystem::System const &system, int body);

	// The selected body's numbers as typed (Edit's second step, one form): a star's width in km; a planet's or a moon's width in km, its periapsis and
	// apoapsis (closest and farthest points) in thousands of km, and its inclination, node and periapsis angle in degrees (its turn kept, unless its
	// orbit's size changed: then scaled by Kepler's law; its moons are left to StarEdit_SetSettings, which re-times them once for the whole change of
	// its mass). Here only their forms are checked (whole numbers; degrees with at most two decimals); their ranges are the game's reader's, as every change
	// is read before it is kept, so a refusal is in its words and nothing is written
	std::vector<std::string> StarEdit_NumberLabels(StarSystem::System const &system, int body);
	std::vector<std::string> StarEdit_NumbersNow(StarSystem::System const &system, int body);
	StarEditDone StarEdit_SetNumbers(StarSystem::System const &system, int body, std::vector<std::string> const &typed);

	// THE ORBIT, as the drag handles change it: a planet's or a moon's closest and farthest points (thousands of km), and the line its orbit leans about
	// (node) and how far it leans (tilt), both in hundredths of a degree; its turn then by Kepler's law, and its moons' too. A binary's star: its closest
	// point is its own circle's radius, so the pair's distance apart follows (both stars placed again, the node and tilt the pair's); a single star stands
	// at the middle and has no orbit. Each number inside the record's own limits
	StarEditDone StarEdit_SetOrbit(StarSystem::System const &system, int body, int closest, int farthest, int node, int tilt);

	// WHERE ON ITS ORBIT, as dragging the body along it sets it (added 2026-12-12 for Sky Map's handles): a planet or a moon put at the point
	// `pastClosest` radians past its closest point (seen from its parent: the "true anomaly") at this clock. Only its start angle changes (where it
	// is when the clock reads 0, star_system.h PlacesAt), worked back through Kepler's equation from the part of its turn the clock has gone through,
	// so the orbit's shape and its turn stay as they are. A star is refused (a single star stands at the middle; a binary's two move as one)
	StarEditDone StarEdit_SetPlace(StarSystem::System const &system, int body, int64_t clock, double pastClosest);

	// THE SPIN AXIS'S LEAN, as Sky Map's axis grip sets it (added 2026-12-14): a planet's or a moon's axis tilt, kLeastTilt to kMostTilt hundredths of
	// a degree from square to its own orbit, kept as set (minus too). Only that number changes (its look's type then reads as none of the presets,
	// whose tilts are fixed). A star is refused
	StarEditDone StarEdit_SetAxisTilt(StarSystem::System const &system, int body, int axisTilt);

	// TIDALLY LOCKED (added 2026-12-14, the record's layout 4): a planet or a moon that always shows its parent the same face (star_system.h
	// TurnedDegrees: its longitude 0 and its picture's middle on the way to its parent; one going round the middle faces the middle). Locked, its
	// day is set to its turn, so an AvPx that reads only layout 3 still turns it once a turn; unlocked, its day stays as it is. A star, a black
	// hole, a pulsar, or a body standing still (it goes round nothing) is refused
	StarEditDone StarEdit_SetTidalLock(StarSystem::System const &system, int body, bool locked);

	// A MAGNETIC FIELD (added 2026-12-14, the record's layout 5): a planet's or a moon's, on or off, and its strength in hundredths of Earth's
	// (Earth: 100), typed as a whole number, 1 to StarSystem::kMostFieldStrength. It leads the aurora (aurora_sums.h), which needs an air too.
	// Turned off, a strength typed wrong keeps the one it had. A star, a black hole or a pulsar is refused, and so is a strength typed wrong
	// while it is on
	StarEditDone StarEdit_SetField(StarSystem::System const &system, int body, bool on, std::string const &strengthText);

	// A planet's or a moon's cloud strength (star system layout 6, StarSystem::kCloudsAsNow): typed as a whole number, 0 to
	// StarSystem::kMostCloudStrength, digits only. Refused in words for any other body, or for anything else typed
	StarEditDone StarEdit_SetClouds(StarSystem::System const &system, int body, std::string const &strengthText);

	// The system as it is written into the level: each tidally locked body's day its turn again, after any change that re-timed its turn
	StarSystem::System StarEdit_LockedDays(StarSystem::System system);

	// What a body goes round, in words: its parent's name; for one going round the middle, the star standing there, or the two stars' middle
	std::string StarEdit_FacesWords(StarSystem::System const &system, int body);

	// A BINARY'S LEAN, as Sky Map's pair grip sets it (added 2026-12-14): both stars' orbit inclination, kLeastTilt to kMostTilt hundredths of a
	// degree out of the planets' flat, the two set alike so they stay on one plane. Nothing else of theirs changes: their distances, node, turn
	// and start angles are kept (a map's pair may be set by hand). Refused unless `body` is one of exactly two stars, both on an orbit
	StarEditDone StarEdit_SetPairTilt(StarSystem::System const &system, int body, int tilt);

	// WHERE THE MAP STANDS ON ITS HOME, as Sky Map's place grip sets it (added 2026-12-14): its latitude, -kMostLatitude to kMostLatitude, and
	// its longitude, 0 to kMostAngle, hundredths of a degree. That is the home's spin at clock 0 (star_system.h GroundAt), so it sets the hour the game starts at; the latitude and the home stay
	StarEditDone StarEdit_SetHomePlace(StarSystem::System const &system, int latitude, int longitude);

	// THE SETTINGS FORM (Edit; asked for 2026-12-08: its type a drop-down first, "above the defaults"). A STAR's types: the 14 kinds (StarKindNumber's
	// rows), then PULSAR and BLACK HOLE (layout 3's kinds: any number of pulsars, one the sun only with no star (changed 2026-12-14); a black hole the sun only, at most one, lighting
	// nothing). Its numbers: width (km), heat (kelvin), red, green, blue (0 to 255), and a pulsar's turns a minute, beams (0 off, 1 on) and beam axis tilt (its record's axis tilt, -180 to
	// 180 degrees: how far its beams' spin line leans off the way to the map's world, sun_light.h SunSums::JetWay; added 2026-12-14). A PLANET's or
	// a MOON's types: its looks; its numbers: width, the orbit and its axis tilt (StarEdit_NumberLabels). StarEdit_TypeOf: the type a body is now, -1
	// for none of them. StarEdit_TypeNumbers: what picking a type fills in, for that body: a star's type its numbers; a planet's its look's axis tilt
	// alone, the other numbers empty (an empty one leaves its field as it is: its width and orbit stay as the form has them); a moon's nothing (its
	// look is its colour alone). StarEdit_SetSettings: the type picked (-1 keeps it as it is)
	// and the numbers as typed; their forms checked here, their ranges by the game's reader, as every change
	std::vector<std::string> StarEdit_SettingsLabels(StarSystem::System const &system, int body);
	int StarEdit_TypeOf(StarSystem::System const &system, int body);

	// The type the form SHOWS in its box (added 2026-12-14): StarEdit_TypeOf, and for a planet or a moon that is none because its day or tilt is its own, the
	// look whose colour it has (its numbers stay as they are: a type is applied only when the pick differs from this); -1 when no look has its colour
	int StarEdit_TypeShown(StarSystem::System const &system, int body);
	std::vector<std::string> StarEdit_SettingsNow(StarSystem::System const &system, int body);
	std::vector<std::string> StarEdit_TypeNumbers(StarSystem::System const &system, int body, int type);
	StarEditDone StarEdit_SetSettings(StarSystem::System const &system, int body, int type, std::vector<std::string> const &typed, bool pushPlanets = false);

	// A PLANET'S OR A MOON'S PICTURE (added 2026-12-14, the ask that day: "a texture picker for the planets/moons"). The record keeps it as the
	// body's picture name (layout 2, star_system.h kPictureAt, checked by PictureNameIsGood), so a pick needs no new field.
	// StarEdit_PictureOf: the picture it wears: its record's name when it has a good one; else its look's (a look of several by its number, so two
	// moons of one look differ); "" for none (a star, or a body of no look). StarEdit_PictureRows: the settings form's Picture drop-down for a
	// body of that type (its look's row): "BY ITS TYPE" first (no name kept: its look's picture, as above), then its look's own pictures, then
	// every other look's, each once. StarEdit_SetPicture: the picture name put in the body's record field, "" for none; false for a name the
	// game's reader would refuse (nothing is changed then)
	std::string StarEdit_PictureOf(StarSystem::System const &system, int body);
	std::vector<std::string> StarEdit_PictureRows(StarSystem::System const &system, int body, int type);
	bool StarEdit_SetPicture(StarSystem::System *system, int body, std::string const &name);

	// Whether a system may be held as a draft: the game's reader, on its exact bytes, refuses it only because the map stands on a star (no planet yet)
	bool StarEdit_DraftIsGood(StarSystem::System const &system, std::string *why);

	// THE DRAFT FOR THE LEVEL OPEN NOW, or null: the one place that holds it (star_draft.h has the rule: a draft belongs to one open of a level). The star
	// view asks this each time it reads the level, and keeps no copy of its own
	StarSystem::System const *StarEdit_Draft();

	// A DRAFT THE USER CHANGED is held for the level open now: any draft but the one plain star a level with no system opens Sky Map on (that one is nobody's work). It
	// cannot be written (a system is written once it has a planet), so the window's close names it as work that is not kept (level_holders.h, a row that only tells)
	bool StarEdit_ChangedDraftHeld();

	// True, once, when a draft the user had changed was let go because another level was opened; *words is what to say on the status line
	bool StarEdit_DraftLetGo(std::string *words);

	// THE EDITOR (editor_main.cpp calls these)
	struct StarEditHost
	{
		std::function<void(std::string const &)> say;   // the status line
		std::function<void()> levelSwapped;              // after a write: the level was swapped in whole (the object list read again)
	};

	// THE SYSTEM AS IT IS (the level's, else the draft held for it, else count 0; *inLevel: the level's), and A CHANGE KEPT: written into the level when
	// the game would read it, held as the draft when only its home is missing, else refused in the game's words; the selection and the status line after
	StarSystem::System StarEdit_Current(bool *inLevel);
	void StarEdit_Keep(StarEditDone const &done, StarEditHost const &editor);

	// CTRL+Z ON SKY MAP (added 2026-12-12): the last change kept (a drag let go, a grip, an add, a removal, a type, a form's numbers) taken back,
	// once, by keeping the system before it again, as every change is kept; the status line says so, or why not (nothing to take back, or the
	// level was changed since). One step, as the gizmos' Ctrl+Z on the other screens: the change before it isn't taken back
	void StarEdit_TakeBack(StarEditHost const &editor);

	// A SKY MAP CHANGE MADE OUTSIDE StarEdit_Keep (added 2026-12-12): the Sky menu's Set home here, Where on home and Start the level's clock here
	// write the system's record themselves (star_home.h), and Ctrl+Z after one said there was nothing to take back. StarEdit_Before, read before
	// such a write, and StarEdit_Changed, once it is made, remember it as the last change, so Ctrl+Z takes it back as it takes back the others
	struct StarEditBefore
	{
		StarSystem::System system = {};
		bool inLevel = false;
		int selected = -1;
		StarAirWinds winds;   // for Ctrl+Z: the winds then (added 2026-12-14)
	};

	StarEditBefore StarEdit_Before();
	void StarEdit_Changed(StarEditBefore const &before);

	// A CHANGE OF THE LEVEL'S RECORDS (added 2026-12-14: a ship turned, moved, reshaped, set or removed, or made the home): StarEdit_Records,
	// read before such a write, and StarEdit_RecordsChanged, once it is made and the level swapped in, so Ctrl+Z writes the records back as they
	// were: one step, the newer of it and the system's
	std::vector<AvpxRecord> StarEdit_Records();
	void StarEdit_RecordsChanged(std::vector<AvpxRecord> const &before);

	// The editor's own host (editor_main.cpp): the status line, and the object list read again after a write. Every call that keeps a change uses it
	StarEditHost StarEditHostNow();

	// THE RIGHT-CLICK POP-UP ON SKY MAP'S ORBITS (asked for on 2026-12-14: "Right click should be a little pop up menu, not a modal box (to add planets,
	// moons, stars)"; until then a right click opened a list in a window of its own). Once the body under the click is selected, its rows here are, in
	// this order: Add a star, Add a planet, Add a moon, Edit <the body>, Remove <the body> (the editor adds Set home after them). A row the rules refuse
	// right now is off: the pop-up shows it grey, it can't be picked, and a press on it says whyOff, the words the pick itself would have said
	struct StarEditRow
	{
		std::string words;    // the row's words
		bool on = false;      // it can be picked now
		std::string whyOff;   // when off: the status line's words for a press on it
	};

	int const kStarEditRows = 5;
	std::vector<StarEditRow> StarEdit_PopupRows();

	// The row at place (0 to kStarEditRows - 1, in StarEdit_PopupRows' order) picked: done as the rules say now, a removal with moons asking first
	void StarEdit_PopupPick(StarEditHost const &editor, int place);

	// Sky Map entered (from another screen): the camera looks down on the system's middle, from above, with a system or without one (before
	// 2026-12-12, only without one: a level's own system was then seen from the level's camera, edge-on)
	// The camera as it was before is kept, and StarEdit_LeftSkyMap gives it back as Sky Map is left (added 2026-12-12): the next mode starts
	// where the last one left off, not above the system. Called by the mode's Exit before it saves the camera's slot, and by every screen change out of
	// Sky Map (only the first one gives it back)
	void StarEdit_EnteredSkyMap(FlyCamera *camera);
	void StarEdit_LeftSkyMap(FlyCamera *camera);
}
