// avpx_rain.h: THE RAIN (AvPx) a level's modules hold, the owner's addition (2026-11-29, through Bishop: "So rain would be really a module flag, not a global
// flag like stars", "In the module's own properties", "Inside each ticked module", "Yes, a fifth module flag"). Strategy Data's Module flags page ticks it, as a
// fifth flag after Fogged: "Rain (AvPx)" in Add Flag and Remove Flag, and a row under "Flags for <name> :". Written 2026-11-29 by Melanikus (Drake) for
// AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
// Modified 2026-12-01 by Melanikus (Vasquez) for AVP_OpenInteng: AVPXRAIN version 3, each room's wind, read and written (Bishop's order, the owner's wind per room).
//
// WHERE IT LIVES: one AVPXRAIN record for each ticked module, in AvPx's own block, AVPXDATA (avpx_data.h), beside the water's records. Only AvPx reads it;
// Steam's AvP never looks inside, and the module's own flags (MODFLAGS) are never touched: that word has no bit free (AvPx refuses its low bits, and retail
// copies it into the module's flags as the level runs).
//   AVPXRAIN version 1 (agreed with Frost, 2026-11-29; AvP-docs review/rain-module-flag-drake.md section 3; AvP-docs tools/frost/ghost/ghost-append.js
//   "rain <index> <name>" writes it): 84 bytes, its 12-byte heading included:
//     version (1), the module's object number (its OBJHEAD1 index_num, 0 to 65535), then 64 bytes: the module's name (1 to 63 printable letters), a NUL, zeros
//   The number alone could point at another module once a module is deleted and its number used again, so AvPx takes a record only when the object with that
//   number is a module and its name is the record's, byte for byte; a renamed or deleted module's rain is left out, in words.
//   AVPXRAIN version 2 (the owner, 2026-11-30: "Rain intensity (how many drops per square meter, default to the light rain it is now)", "Per raining room";
//   agreed with Frost and Dietrich): 88 bytes, version 1's fields at their places, then the module's INTENSITY:
//     version (2), the object number, the 64-byte name, then intensity: drops per 100 square metres, in hundredths (a whole number, no float in the file),
//     from kRainLeastIntensity (0.01) to kRainMostIntensity (1000); kRainDefaultIntensity (2.44) is the light rain AvPx has always made, Colony's 1 drop per
//     41 square metres (2.439), to the nearest hundredth.
//   A version 1 record reads as kRainDefaultIntensity (AvPx gives it exactly the rain it always had) and is written back as version 2 the next time the
//   level's rain is written. AvPx leaves out a version 2 intensity below 1 and holds one above kRainMostIntensity to it; so the editor keeps the first as it is
//   (it is no rain AvPx makes), and shows the second held.
//   AVPXRAIN version 3 (the owner, 2026-11-30: "Wind is same as rain, apply to all option but have a module setup", "30 degrees max"; AvPx reads it from AvP #329,
//   426c092c, avpx_data_rules.cpp RainRecordWhy): 96 bytes, version 2's fields at their places, then the module's WIND:
//     version (3), the object number, the 64-byte name, the intensity, then the way the wind blows TOWARD, in whole degrees from 0 to 359 (0 is +z, 90 is
//     +x), then its lean, in whole degrees from straight down, from 0 to kRainMostLean (30). AvPx rains a direction or a lean past those straight down (the
//     record kept, a line in its log); the editor keeps such a record as it is, unread, and leaves its module's rain as it is (RainRead::newer).
//   NO WIND OF ITS OWN IS NOT STRAIGHT DOWN (Vasquez, 2026-12-01, from AvPx's Drift, avpx_rain_world.h): AvPx gives a version 1 or 2 room its own old drift,
//   toward +x at about 15 degrees (each drop's own slant, 0.2685 on the mean), and version 3 can't say that: its lean 0 is straight down. So a room with no
//   wind of its own (RainModule::windLean kRainNoWind) is written as version 2, its bytes as they always were, and only a room given a wind as version 3;
//   saving a level never changes the way its rain falls.
//
// WHAT THE EDITOR KEEPS: every AVPXRAIN record it can't read (a newer version, the wrong size, a number or a name AvPx would refuse, a version 3 wind AvPx rains
// straight down, past 1024) is kept byte for byte, in its place, as every record of another kind is (the water's, a duck's): the editor never writes it again in
// its own way. Every record that reads is
// in RainRead::modules, two for one number included: AvPx takes, for each number, the first whose name is its module's, and so does the editor when it writes
// (RainModules_SetPicked), dropping the others of that number. The modules it writes go back in their places (AvpxData_Swap).
#pragma once

#include <stddef.h>
#include <stdint.h>

#include <map>
#include <string>
#include <vector>

class OpenLevelFile;   // openinteng/engine/files/level_file.h

namespace host
{
	int32_t const kRainVersion = 3;                              // the newest version the editor reads, and writes for a room given a wind (no wind: 2)
	int32_t const kRainNoWindVersion = 2;                        // the version it writes for a room with no wind of its own
	size_t const kRainNameBytes = 64;                            // the name's field: the name (at most 63 letters), a NUL, then zeros
	size_t const kRainV1RecordBytes = 12 + 2 * 4 + kRainNameBytes;  // AVPXRAIN version 1, its heading included: 84
	size_t const kRainRecordBytes = kRainV1RecordBytes + 4;      // AVPXRAIN version 2, the intensity after the name: 88
	size_t const kRainV3RecordBytes = kRainRecordBytes + 2 * 4;  // AVPXRAIN version 3, the wind after the intensity (its direction, its lean): 96
	int32_t const kRainMostDirection = 359;                      // a wind's direction, whole degrees toward, 0 (+z) to 359 (90 is +x)
	int32_t const kRainMostLean = 30;                            // a wind's lean, whole degrees from straight down, at most (AvPx's kRainMostLean)
	int32_t const kRainNoWind = -1;                              // RainModule::windLean of a room with no wind of its own: AvPx's own drift, version 2
	int32_t const kRainLeastIntensity = 1;                       // 0.01 drops per 100 square metres: AvPx leaves out less
	int32_t const kRainMostIntensity = 100000;                   // 1000 drops per 100 square metres (the owner, 2026-11-30, tropical rain: "I meant 1000"): AvPx holds more to it
	int32_t const kRainDefaultIntensity = 244;                   // 2.44 per 100 square metres: today's light rain (1 drop per 41 m2), a version 1 record's
	size_t const kRainMostRecords = 1024;                        // AvPx reads no more (a stock level has at most 608 modules)
	int32_t const kRainMostIndex = 65535;                        // an object number's most (chunk_object.hpp Max_Index_Num)
	int32_t const kRainAddCommand = 0x7342;                      // Module flags' Add Flag, Rain (AvPx): ours (docs/inteng/menu-status.json "extras"), inteng has no such command
	int32_t const kRainRemoveCommand = 0x7343;                   // Remove Flag, Rain (AvPx)
	int32_t const kRainViewCommand = 0x7344;                     // View Flag, Rain (AvPx): the ticked modules drawn orange, F / Shift+F tick and untick
	int32_t const kRainEveryRoomCommand = 0x7345;                // Rain (AvPx) > Every room... on Module flags' bar, and Add Flag, Rain (AvPx), every room... (the
	                                                             // owner, 2026-11-30: "I want the auto rain to work on all modules!"; until then every Sky Visible room)
	int32_t const kRainWindEveryRoomCommand = 0x7346;            // Rain (AvPx) > Wind on every rain room... on Module flags' bar: the wind of every room that rains
	                                                             // set at once, each room keeping how hard it rains (the owner, 11-30: "apply to all option")
	// What the flag page's view (strategyViewBit) holds while View Flag > Rain (AvPx) is on. It is no flag: the rain is no bit of MODFLAGS. The value is
	// the word's lowest bit, which no flag page views and AvPx refuses in a module's flags, and it is only ever compared whole (the tints, the panel's
	// words), never tested as a bit of a module's word
	uint32_t const kRainViewBit = 0x1u;

	// A ticked module, as the record names it
	struct RainModule
	{
		int32_t index = 0;   // its object number (OBJHEAD1 index_num)
		std::string name;    // its object name, 1 to 63 printable letters (32 to 126)
		int32_t intensity = kRainDefaultIntensity;   // drops per 100 square metres, in hundredths: kRainLeastIntensity to kRainMostIntensity
		// its wind (version 3): the way it blows toward, 0 to kRainMostDirection, and its lean, 0 to kRainMostLean; or windLean kRainNoWind and windDirection 0:
		// no wind of its own, AvPx's own drift (one way only to say it, so two rooms the same are written the same)
		int32_t windDirection = 0;
		int32_t windLean = kRainNoWind;
	};

	// What a tick asks of a room (Add Flag's window, F, Every room...): how hard it rains and its wind (windLean kRainNoWind: none of its own)
	struct RainAsk
	{
		int32_t intensity = kRainDefaultIntensity;
		int32_t windDirection = 0;
		int32_t windLean = kRainNoWind;
	};

	// THE WIND AS TYPED, in the rain's window: two fields, the way it blows toward and its lean, whole degrees, digits only. Both empty: no wind of its own
	// (*direction 0, *lean kRainNoWind). True when both are empty, or the direction is 0 to 359 and the lean 0 to 30; one empty and not the other is refused.
	// Its words, for the window and the panel: "AvPx's own drift", "straight down", "toward 90 degrees, leaning 15"
	bool RainWind_Read(std::string const &typedDirection, std::string const &typedLean, int32_t *direction, int32_t *lean);
	std::string RainWind_Words(int32_t direction, int32_t lean);

	// The intensity as a person types it, in drops per 100 square metres: up to 4 whole digits and up to 2 decimals, a point or a comma between (his PC writes
	// 2,44), and nothing else; true and *hundredths when it is from 0.01 to 1000. Its words, for the window and the panel: "2.44"
	bool RainIntensity_Read(std::string const &typed, int32_t *hundredths);
	std::string RainIntensity_Words(int32_t hundredths);

	enum class RainResult
	{
		Done,
		NothingOpen,      // no level is open
		CantRead,         // the level's bytes can't be walked, or its AvPx data can't (RainRead::damage says where)
		TwoContainers,    // the level holds more than one AVPXDATA: nothing is changed
		NotUsable,        // a module the write was given is no module a record can name (RainModule_Usable), or two have one number: nothing is changed
		TooMany,          // more than kRainMostRecords
		LoaderRefused,    // the game's own loader wouldn't take the changed level: nothing is changed
	};

	char const *RainWords(RainResult result);

	// A RECORD AvPx KEEPS (Frost's reading of the pin, 0a1d3b49, 12-01: RainRecordWhy, then TakeRain's object and box checks, projload.cpp 3788-3885; a record
	// counts as its number's only once it passed them all, so a later record of that number can still be the one): every record the editor reads, as read,
	// and every version 3 it holds back, as AvPx rains it (straight down: windDirection 0, windLean 0). A version newer than AvPx reads is no such record
	struct RainAsAvPx
	{
		RainModule module;
		bool heldBack = false;   // a version 3 the editor keeps unread (its wind AvPx rains straight down): the editor never writes it again
	};

	// What the level holds: its rain modules in the file's order, and the words for every AVPXRAIN record the editor keeps without reading it
	struct RainRead
	{
		std::vector<RainModule> modules;
		std::vector<std::string> kept;      // e.g. "AVPXRAIN record 3: version 2 is newer than this editor reads (1); kept as it is"
		// THE MODULES A RECORD THE EDITOR DOESN'T READ NAMES (Frost, 12-01; was "windy", version 3's, before the editor read version 3): a newer version than
		// kRainVersion, or a version 3 whose wind AvPx rains straight down, kept byte for byte with the rest of kept; its number and name, at version 1's
		// places. The editor leaves their rain as it is (RainModules_Pick): a record of its own beside one it can't read would be a second record AvPx never
		// reads (it takes the first), so the editor would show one rain while the game makes another (Bishop's order, 2026-12-01)
		std::vector<RainModule> newer;
		// the records AvPx keeps, in file order (RainAsAvPx): what the game takes rain from, the room's first one whose name is its module's (RainModules_Taken)
		std::vector<RainAsAvPx> asAvPx;
		size_t containers = 0;              // AVPXDATA chunks at the top of the level
		bool damaged = false;               // AVPXDATA's insides can't be walked
		std::string damage;                 // where, when damaged
	};

	// A record's rule: a number from 0 to kRainMostIndex, a name of 1 to 63 printable letters, an intensity it can rain at, and a wind of 0 to 359 and 0 to
	// 30 or none of its own
	bool RainModule_Usable(RainModule const &module);

	// Whether the list holds a module with this number and this name (the rule AvPx keeps a record by)
	bool RainModules_Has(std::vector<RainModule> const &modules, RainModule const &module);

	// THE BYTES, on their own (the unit tests use these): a whole unpacked level (REBINFF2 and its chunks, as OpenLevelFile::BuildLevel gives it)
	// Reads its rain; false only when the level itself can't be walked (then *out holds nothing)
	bool RainModules_FromImage(std::vector<char> const &image, RainRead *out);

	// The level with its rain replaced by these modules, in their places (avpx_data.h): every top chunk but AVPXDATA as it was, then AVPXDATA, last, holding
	// every record it kept, as it was and in its place, the water's among them, and the rain; no AVPXDATA when it would hold nothing. Refused (and *out
	// untouched) as RainResult says.
	RainResult RainModules_ToImage(std::vector<char> const &image, std::vector<RainModule> const &modules, std::vector<char> *out, std::string *why);

	// THE OPEN LEVEL (avpx_rain_level.cpp): read, and written through the game's own loader (OpenLevelFile::ReplaceLevel), as the module flags' edits are
	RainResult RainModules_Read(OpenLevelFile *file, RainRead *out);
	RainResult RainModules_Write(OpenLevelFile *file, std::vector<RainModule> const &modules, std::string *why);

	// Module flags' Add Flag / Remove Flag, Rain (AvPx): the picked modules (their 8-byte object ids, as Selection holds them) ticked as asked (how hard it
	// rains and its wind), or not. *changed is how many of them changed (a module already as asked, its intensity and its wind too, is not counted). A picked
	// id that is no object of the level is passed over; an intensity or a wind a record can't hold (RainModule_Usable) is refused (NotUsable) and nothing changes
	RainResult RainModules_SetPicked(OpenLevelFile *file, uint8_t const *ids, size_t count, bool add, RainAsk const &asked, size_t *changed, std::string *why,
	                                 size_t *leftAsTheyAre = nullptr);

	// Rain (AvPx) > Wind on every rain room...: every room that rains given this wind (windLean kRainNoWind: none of its own), each keeping how hard it rains;
	// no room is ticked or unticked, and a room whose record the editor doesn't read is left as it is (*leftAsTheyAre). One record a number, as the pick
	// keeps them. *rooms is how many rain, *changed how many of them changed. A wind a record can't hold is refused (NotUsable) and nothing changes
	RainResult RainModules_SetWind(OpenLevelFile *file, int32_t windDirection, int32_t windLean, size_t *changed, size_t *rooms, size_t *leftAsTheyAre,
	                               std::string *why);

	// THE PICK on the records alone (RainModules_SetPicked's rule; the unit tests reach it): from what the level holds (read) and the names its objects have
	// now (liveNames: object number to name), the rain modules once the picked ones are ticked as asked (add: how hard it rains and its wind) or not. One record
	// a number, as AvPx takes them: of a number's records, the first whose name is its module's name now, else the first. *changed is how many of the picked
	// changed (the same intensity with another wind is a change); *leftAsTheyAre how many were left as they are: a module a record the editor doesn't read names
	// (RainRead::newer) is neither ticked nor unticked, its record kept as it was (Bishop's order, 2026-12-01: never a second record for one module, nor a
	// wind dropped or changed without a word)
	std::vector<RainModule> RainModules_Pick(RainRead const &read, std::map<int32_t, std::string> const &liveNames, std::vector<RainModule> const &picked, bool add,
	                                         RainAsk const &asked, size_t *changed, size_t *leftAsTheyAre);

	// THE RECORD THE GAME TAKES, for each room (Frost's rule from the pin, 12-01; Bishop: "the preview shows exactly what the game rains"): of the records AvPx
	// keeps (RainRead::asAvPx), in file order, the first of each number whose name is its module's now (liveNames: object number to name). A room with no such
	// record rains nothing. In the order the game takes them; a held-back one is as AvPx rains it, straight down
	std::vector<RainAsAvPx> RainModules_Taken(RainRead const &read, std::map<int32_t, std::string> const &liveNames);

	// Rain (AvPx) > Wind on every rain room... ON THE RECORDS ALONE (RainModules_SetWind's rule; the unit tests reach it; Frost's NIT 1 on acce9e99, Bishop's
	// order 12-01): the rooms that rain, one record a number as the pick keeps them, each given this wind but a room whose record the game takes
	// (RainModules_Taken) is one the editor holds back: that room is left as it is, its other records too. *changed counts the rooms changed, *rooms the rooms
	// the wind was given to, *leftAsTheyAre the rooms left as they are, each room once (a held-back record the game takes, or only records the editor doesn't read)
	std::vector<RainModule> RainModules_Wind(RainRead const &read, std::map<int32_t, std::string> const &liveNames, int32_t windDirection, int32_t windLean,
	                                         size_t *changed, size_t *rooms, size_t *leftAsTheyAre);

	// The module with this 8-byte object id as a record names it; false when the level has no such object, or its number or name can't be a record's, or
	// it is no room AvPx rains in: AvPx's TakeRain takes only a module with the module flag (added 2026-12-12 for the AvP port). The game makes a room of an
	// object with no module flag too, and one may share its number with a room that has the flag (the community's BreakoutB: outcar09 and tunneldu01, #5):
	// one record a number, so a tick of it would rename that room's record and a Remove would take its rain
	bool RainModule_OfObject(OpenLevelFile *file, uint8_t const *id, RainModule *out);

	// How many of the level's objects have the module flag and aren't placed, yet are no room AvPx rains in: on an imported shape (the game makes no
	// module of one), or with a name no record can hold. Every room leaves them as they are and says how many, so a mapper knows why (the community's
	// xColony_a: its two Pboost0, #294 and #295). Added 2026-12-14 for the AvP port
	size_t RainModules_FlaggedLeft(OpenLevelFile *file);

	// Whether the module with this object id is ticked: a record with its number and its name (the rule AvPx keeps a record by), and if record is given,
	// that record (the first such, as AvPx takes it: its intensity and its wind). For the flag page's "Flags for <name> :" rows, each frame: the level's rain is
	// read again only when the level changed (its loaded level or its Generation)
	bool RainModules_Ticked(OpenLevelFile *file, uint8_t const *id, RainModule *record = nullptr);
}
