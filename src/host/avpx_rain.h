// avpx_rain.h: THE RAIN (AvPx) a level's modules hold, the owner's addition (2026-11-29, through Bishop: "So rain would be really a module flag, not a global
// flag like stars", "In the module's own properties", "Inside each ticked module", "Yes, a fifth module flag"). Strategy Data's Module flags page ticks it, as a
// fifth flag after Fogged: "Rain (AvPx)" in Add Flag and Remove Flag, and a row under "Flags for <name> :". Written 2026-11-29 by Melanikus (Drake) for
// AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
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
//   The editor writes version 2 only. A version 1 record reads as kRainDefaultIntensity (AvPx gives it exactly the rain it always had) and is written back as
//   version 2 the next time the level's rain is written. AvPx leaves out a version 2 intensity below 1 and holds one above kRainMostIntensity to it; so the
//   editor keeps the first as it is (it is no rain AvPx makes), and shows the second held.
//
// WHAT THE EDITOR KEEPS: every AVPXRAIN record it can't read (a newer version, the wrong size, a number or a name AvPx would refuse, past 1024) is kept byte for
// byte, in its place, as every record of another kind is (the water's, a duck's): the editor never writes it again in its own way. Every record that reads is
// in RainRead::modules, two for one number included: AvPx takes, for each number, the first whose name is its module's, and so does the editor when it writes
// (RainModules_SetPicked), dropping the others of that number. The modules it writes go back in their places (AvpxData_Swap).
#pragma once

#include <stddef.h>
#include <stdint.h>

#include <string>
#include <vector>

class OpenLevelFile;   // src/io/level_file.h

namespace host
{
	int32_t const kRainVersion = 2;                              // the version the editor writes (and the newest it reads)
	size_t const kRainNameBytes = 64;                            // the name's field: the name (at most 63 letters), a NUL, then zeros
	size_t const kRainV1RecordBytes = 12 + 2 * 4 + kRainNameBytes;  // AVPXRAIN version 1, its heading included: 84
	size_t const kRainRecordBytes = kRainV1RecordBytes + 4;      // AVPXRAIN version 2, the intensity after the name: 88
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
	};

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

	// What the level holds: its rain modules in the file's order, and the words for every AVPXRAIN record the editor keeps without reading it
	struct RainRead
	{
		std::vector<RainModule> modules;
		std::vector<std::string> kept;      // e.g. "AVPXRAIN record 3: version 2 is newer than this editor reads (1); kept as it is"
		size_t containers = 0;              // AVPXDATA chunks at the top of the level
		bool damaged = false;               // AVPXDATA's insides can't be walked
		std::string damage;                 // where, when damaged
	};

	// A record's rule: a number from 0 to kRainMostIndex and a name of 1 to 63 printable letters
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

	// Module flags' Add Flag / Remove Flag, Rain (AvPx): the picked modules (their 8-byte object ids, as Selection holds them) ticked, at this intensity, or
	// not. *changed is how many of them changed (a module already as asked, its intensity too, is not counted). A picked id that is no object of the level is
	// passed over; an intensity past kRainLeastIntensity..kRainMostIntensity is refused (NotUsable) and nothing changes
	RainResult RainModules_SetPicked(OpenLevelFile *file, uint8_t const *ids, size_t count, bool add, int32_t intensity, size_t *changed, std::string *why);

	// The module with this 8-byte object id as a record names it; false when the level has no such object, or its number or name can't be a record's
	bool RainModule_OfObject(OpenLevelFile *file, uint8_t const *id, RainModule *out);

	// Whether the module with this object id is ticked: a record with its number and its name (the rule AvPx keeps a record by), and if intensity is given,
	// that record's intensity (the first such record's, as AvPx takes it). For the flag page's "Flags for <name> :" rows, each frame: the level's rain is read
	// again only when the level changed (its loaded level or its Generation)
	bool RainModules_Ticked(OpenLevelFile *file, uint8_t const *id, int32_t *intensity = nullptr);
}
