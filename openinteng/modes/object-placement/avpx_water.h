// avpx_water.h: THE WATER SURFACES (AvPx) as a level holds them, the owner's addition (2026-11-29, through Bishop: "In open inteng I want to be able to place
// water in Object Placement mode (Create) add 'Water Surface (AvPx)'"; "as big as I want"). The names and their meaning are Melanikus (Dietrich)'s
// water_surface.h of the same day, which his Create, drawing and handles call; the record is Frost's AVPXWATR version 1. Written 2026-11-29 by Melanikus
// (Drake), from Melanikus (Dietrich)'s water_surface.cpp, for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// WHERE THEY LIVE: one AVPXWATR record for each surface, in AvPx's own block, AVPXDATA (avpx_data.h). Only AvPx reads it; Steam's AvP never looks inside.
//   AVPXWATR version 1 (Frost, AvP-docs director/design-frost-ghost-chunk.md; written byte for byte as AvP-docs tools/frost/ghost/ghost-append.js writes it):
//   172 bytes, its 12-byte heading included; eight whole numbers (32 bits, little-endian), then the texture's name:
//     version (1), x min, z min, x max, z max, y (the surface's height), texture repeat, stock water, then 128 bytes: the texture's name, a NUL, and zeros
//   The numbers are the file's own units on the game's own axes (y is down), exactly as given: no scale. The surface is flat and turned with the world, never
//   on its own (the owner: "world-aligned only"). A texture repeat of 0 stretches the texture once over the whole surface, as the game's own water does; any
//   other repeat is the length, in the same units, after which the texture starts again.
//   THE PICTURE (the owner, 11-29: "Level's own + stock water"): stock water 0 is the texture named in the last 128 bytes, a name from the level's own list;
//   stock water 1 to 5 is one of AvPx's built-in stock water pictures, by number (1 fall's stream, 2 Invasion's pool, 3 Invasion's shaft, 4 Derelict's, 5
//   Colony's; the paths are AvPx's own, never in the file), and then the 128 bytes are all zeros.
//   AVPXWATR VERSION 2 (added 2026-12-04 for the AvP port; the game's avpx/avpx/game/levels/avpx_data_rules.h, kWaterBodyBytesV2): 188 bytes, version 1's
//   and then four more whole numbers: the quad size (how far apart the water's corners are on the card, in the file's units), the ripple spread and the
//   ripple fade (how fast its rings spread and fade), and the swell speed (how fast its two waves run), the last three in percent of stock water's own.
//   0 is stock water's own for each (500 units, 100 percent). AvPx holds any other number within its bounds (quad size 100 to 1000, the percents 25 to
//   400) and says so in its log; it never leaves a surface out for them.
//   WHICH VERSION IS WRITTEN: version 1 when the four are 0 (a surface nobody set them for), so an AvPx from before version 2 still draws it; such an
//   AvPx leaves a version 2 surface out whole ("version 2 is newer than this AvPx reads (1)"). A surface read from a version 2 record is written back
//   as version 2, its four as the record held them, so writing back what was read changes no byte.
//   AVPXWATR VERSION 3 (added 2026-12-04 for the AvP port; the game's kWaterBodyBytesV3): 224 bytes, version 2's, then one more whole number, the
//   height: how high its two waves and its rings stand, in percent of stock water's own (0 is stock's 100; AvPx holds any other from 25 to 400), then
//   kWaterReservedInts whole numbers RESERVED (2026-12-05): no AvPx reads them yet, and its next settings go there without a new size. A new surface
//   writes them as 0; one read from a record keeps them as read. Written when the height isn't 0, or the surface was read from a version 3 record; an
//   AvPx from before version 3 leaves such a surface out whole ("version 3 is newer than this AvPx reads (2)"), so a surface at stock's height is still
//   written as version 2 or 1, as above: the OLDEST version that holds what the level uses.
//   AVPXWATR LAYOUT 4 (added 2026-12-05 for the AvP port; the game's kWaterFloorAt): version 3's 224 bytes, with the first reserved number now the FLOOR
//   DEPTH: how far below the surface a trough may go, in the file's units (0 is AvPx's 800; AvPx holds any other from 1 to 2^24). The other 7 stay reserved.
//   Written when the floor isn't 0, or the surface was read from a layout 4 record; else as version 3, 2 or 1, as above. An AvPx that reads newer layouts
//   for the fields it knows (THE RECORDS' FUTURE, below) draws a layout 4 surface with no floor; one from before that leaves it out whole.
//   AVPXWATR LAYOUT 5 (added 2026-12-05 for the AvP port; the game's kWaterSharpnessAt, kWaterRingEdgeAt): layout 4's 224 bytes, with the second and third
//   reserved numbers now the SHAPE: sharpness, the waves' and rings' sine to this power in percent (0 is 100, the sine itself; AvPx holds any other from 25
//   to 400), and ring_edge, how much each ring eases to nothing at its rim in percent (0 is none; AvPx holds any other from 1 to 100). The other 5 stay
//   reserved. Written when either isn't 0, or the surface was read from a layout 5 record; else as layout 4, version 3, 2 or 1, as above. An AvPx from
//   before layout 5 that reads newer layouts draws it with today's shape.
//   AVPXWATR LAYOUT 6 (added 2026-12-05 for the AvP port; the game's kWaterWindDirectionAt to kWaterViewDistanceAt, avpx_data_rules.h): 232 bytes, layout 5's
//   224 with its last five reserved numbers now the WIND and the COLOUR, then 8 more bytes. In the body's order: wind_direction (the way it blows toward,
//   0 to 359 degrees from +z toward +x), wind_strength (0 is no wind of its own: the game's; else 1 to 100), wind_size (its sea's size, 0 to 1000; 0 the sea
//   as it was), colour_flags (what its colour is made of: 1 its picture, 2 what is behind it, 4 a tint, and 8 SET, always written with the other three; 0 is
//   all three), tint_colour (0x00RRGGBB), then the 8 more: tint_amount (0 to 100 percent) and view_distance (how far one sees under it, in mm; 0 is
//   6000; AvPx holds any other from 500 to 100,000). AvPx reads the tint and its amount only with SET, and holds every number within its bounds. Written
//   when any of them isn't 0, or the surface was read from a layout 6 record; else as layout 5 or older, as above. An AvPx from before layout 6 that reads
//   newer layouts draws it with the game's wind and today's colour.
//   THE RECORDS' FUTURE (2026-12-05; the game's avpx_data_rules.h says it whole): an AvPx from then on reads a newer layout for the fields it knows, and
//   refuses only a breaking number (the version's high 16 bits) it doesn't know. This editor writes only the versions above, so it keeps any other (a
//   newer layout, any breaking number) as it is: nothing it can't write is lost.
//
// WHAT THE EDITOR KEEPS: every record it can't read is kept byte for byte, in its place, and never written again in its own way: another kind (the rain, a
// duck), a newer version, a record of the wrong size, numbers that are no surface, a 65th surface. Each is named in WaterRead::kept. The surfaces it reads are
// written back in their places (avpx_data.h, AvpxData_Swap), so writing back what was read changes no byte.
//
// HOSTILE BYTES (Tao 3): what WaterSurface_Usable holds is AvPx's own rule for a record, and nothing else, so the editor writes no surface AvPx would leave
// out for its bytes, and shows every surface whose bytes AvPx takes, with two exceptions where the editor and AvPx part (Frost's review, 11-29):
//   - a DAMAGED block (a record's size can't be real): AvPx still draws the records before the damage; the editor reads none, and won't change the block;
//   - past 64 surfaces: the editor reads the first 64 that its rule takes; AvPx counts only the ones it draws, so one it leaves out when the level loads (its
//     texture not in the level's list, its box outside the level, no module under it) lets a later, 65th surface in.
// The texture's name is printable letters only (it is shown, never made into a path, here); whether it is one of the level's own textures is the level's to
// say (the form picks from its list, and AvPx checks it again when the level is loaded).
#pragma once

#include <stddef.h>
#include <stdint.h>

#include <string>
#include <vector>

#include "avpx_data_rules.h"   // the game's own colour defaults and bounds (AvPxRules::kWaterTintRed and the rest), one place for both programs (added 2026-12-05)

class OpenLevelFile;   // openinteng/engine/files/level_file.h

namespace host
{
	int32_t const kWaterVersion = 6;   // the newest AVPXWATR this editor reads and writes (versions 1 to 5 too: WHICH VERSION IS WRITTEN, above; 6 since 2026-12-05)
	size_t const kWaterTextureBytes = 128;                        // the texture's field: its name (at most 127 letters), a NUL, then zeros
	size_t const kWaterRecordBytes = 12 + 8 * 4 + kWaterTextureBytes;   // AVPXWATR version 1, its heading included: 172
	int32_t const kWaterStockPictures = 5;                        // AvPx's built-in stock water pictures, 1 to 5 (0: the level's own texture)
	size_t const kWaterMostSurfaces = 64;                         // a level's water surfaces, as AvPx reads them: the 65th is kept, not read
	int32_t const kWaterMostPlace = 1 << 24;                      // the farthest a number may be from the world's middle, as AvPx holds it (movable.h's kMovableMostPlace)
	int32_t const kWaterShortestRepeat = 64;                      // a texture repeat other than 0 is from this to kWaterMostPlace
	size_t const kWaterRecordBytesV2 = kWaterRecordBytes + 4 * 4;  // AVPXWATR version 2, its heading included: 188 (version 1's, then the four below)
	size_t const kWaterReservedInts = 8;                          // AVPXWATR version 3's reserved numbers, after the height (the game's kWaterReservedInts)
	size_t const kWaterRecordBytesV3 = kWaterRecordBytesV2 + 4 + 4 * kWaterReservedInts;   // AVPXWATR version 3, its heading included: 224 (version 2's,
	                                                                                        // then the height, then the reserved numbers)
	size_t const kWaterRecordBytesV3Early = kWaterRecordBytesV2 + 4;   // 192: version 3 as the test editor of 2026-12-04 wrote it (the height, no reserved
	                                                                    // numbers). Read the same, its reserved numbers 0, and written as 224
	size_t const kWaterRecordBytesL6 = kWaterRecordBytesV3 + 8;   // AVPXWATR layout 6, its heading included: 232 (layout 5's, then the tint's amount and the
	                                                              // view distance; added 2026-12-05 for the AvP port)
	int32_t const kWaterStockQuad = 500;                          // quad size 0: stock water's own 500 units
	int32_t const kWaterLeastQuad = 100;                          // any other quad size AvPx holds from this to kWaterMostQuad
	int32_t const kWaterMostQuad = 1000;
	int32_t const kWaterLeastPercent = 25;                        // ripple spread, ripple fade, swell speed: 0 is stock's 100 percent, and AvPx holds
	int32_t const kWaterMostPercent = 400;                        // any other from 25 to 400

	struct WaterSurface
	{
		int32_t xMin = 0, zMin = 0, xMax = 0, zMax = 0;
		int32_t y = 0;               // its height (the game's y, down)
		int32_t textureRepeat = 0;   // 0: the texture stretched once over the surface; else kWaterShortestRepeat to kWaterMostPlace
		int32_t stockWater = 0;      // 0: `texture` names the level's own texture; 1 to kWaterStockPictures: AvPx's stock water picture, and `texture` is empty
		std::string texture;         // with stockWater 0: 1 to 127 printable letters (32 to 126); otherwise empty
		// Version 2's four, as the record holds them (0: stock water's own). Any number is kept as it is; the window takes 0 or one within AvPx's bounds
		int32_t quadSize = 0;        // 0, or kWaterLeastQuad to kWaterMostQuad units
		int32_t rippleSpread = 0;    // 0, or kWaterLeastPercent to kWaterMostPercent percent
		int32_t rippleFade = 0;      // the same
		int32_t swellSpeed = 0;      // the same
		bool version2 = false;       // written as version 2 even with the four at 0 (it was read from a version 2 record); any of the four not 0 is too
		// Version 3's height, as the record holds it (0: stock's 100 percent; else kWaterLeastPercent to kWaterMostPercent). Added 2026-12-04 for the AvP port
		int32_t height = 0;
		bool version3 = false;       // written as version 3 even with the height at 0 (it was read from a version 3 record); a height not 0 is too
		int32_t reserved[kWaterReservedInts] = {};   // version 3's reserved numbers: 0 for a new surface, as read for one read (added 2026-12-05). In a
		                                             // layout 4 record the first is the floor below, so reserved[0] is then 0 and never written
		// Layout 4's floor depth, as the record holds it (0: AvPx's 800 units; else 1 to 2^24). Added 2026-12-05 for the AvP port
		int32_t floorDepth = 0;
		bool version4 = false;       // written as layout 4 even with the floor at 0 (it was read from a layout 4 record); a floor not 0 is too
		// Layout 5's shape, as the record holds it (in reserved[1] and reserved[2]'s places, which are then 0 and never written): sharpness (0: 100 percent,
		// the sine itself; else 25 to 400) and the rings' eased edge (0: none; else 1 to 100). Added 2026-12-05 for the AvP port
		int32_t sharpness = 0;
		int32_t ringEdge = 0;
		bool version5 = false;       // written as layout 5 even with both at 0 (it was read from a layout 5 record); either not 0 is too
		// Layout 6's wind, colour and view, as the record holds them (in reserved[3] to reserved[7]'s places, which are then 0 and never written, and the 8
		// bytes after them): 0 for each is the game's own (no wind of its own, the default colour, a 6000 mm view). Added 2026-12-05 for the AvP port
		int32_t windDirection = 0;   // 0 to 359 degrees, read by AvPx only while the strength isn't 0
		int32_t windStrength = 0;    // 0: the game's wind; else 1 to 100
		int32_t windSize = 0;        // its sea's size, 0 to 1000
		int32_t colourFlags = 0;     // 0: the default colour; else AvPxRules::kWaterColourSet with its boxes (WaterColour_InUse says what AvPx makes of it)
		int32_t tintColour = 0;      // 0x00RRGGBB, read by AvPx only with SET
		int32_t tintAmount = 0;      // 0 to 100 percent, read by AvPx only with SET
		int32_t viewDistance = 0;    // 0: 6000 mm; else 500 to 100,000 mm
		bool version6 = false;       // written as layout 6 even with all of them at 0 (it was read from a layout 6 record); any not 0 is too
	};

	// THE WATER'S COLOUR IN USE (layout 6; added 2026-12-05 for the AvP port): what AvPx makes of a record's colour_flags, tint_colour and tint_amount, by the
	// game's own rule (avpx_data_rules.cpp WaterRecordWhy): 0 is the defaults, all three boxes and the tint 120 170 255 at 15%; boxes without SET can't be
	// real, so the defaults too; a box past SET is left out; the tint and its amount are read only with SET; a tint whose top byte isn't 0 is the default
	// tint; an amount past 0 to 100 is held at the bound
	struct WaterColour
	{
		bool picture = true, behind = true, tint = true;   // its own picture, what is behind it as lit, and a tint over it (the light always counts)
		int32_t red = AvPxRules::kWaterTintRed, green = AvPxRules::kWaterTintGreen, blue = AvPxRules::kWaterTintBlue;   // 0 to 255 each
		int32_t amount = AvPxRules::kWaterTintAmount;      // 0 to 100 percent
	};

	WaterColour WaterColour_InUse(int32_t flags, int32_t tint, int32_t amount);

	// The record's three numbers for a colour in use, the way the editor writes them: all three 0 for the defaults (so a surface at them is written as the
	// oldest layout that holds the rest), else SET with its boxes, its tint as 0x00RRGGBB and its amount. Each number is held to its bounds first (Tao 3)
	void WaterColour_Kept(WaterColour const &colour, int32_t *flags, int32_t *tint, int32_t *amount);

	bool WaterColour_Same(WaterColour const &a, WaterColour const &b);

	enum class WaterResult
	{
		Done,
		NothingOpen,      // no level is open
		CantRead,         // the level's bytes can't be walked, or its AvPx data can't (WaterRead::damage says where)
		TwoContainers,    // the level holds more than one AVPXDATA: nothing is changed
		NotUsable,        // a surface the write was given is no surface (WaterSurface_Usable): nothing is changed
		TooMany,          // more than kWaterMostSurfaces
		NotFound,         // no surface has that number
		LoaderRefused,    // the game's own loader wouldn't take the changed level: nothing is changed
	};

	char const *WaterWords(WaterResult result);

	// What the level holds: its surfaces in the file's order, and the words for every AvPx record the editor keeps without reading it as a surface
	struct WaterRead
	{
		std::vector<WaterSurface> surfaces;
		std::vector<std::string> kept;      // e.g. "AVPXWATR record 3: version 3 is newer than this editor reads (2); kept as it is"
		size_t containers = 0;              // AVPXDATA chunks at the top of the level
		bool damaged = false;               // AVPXDATA's insides can't be walked
		std::string damage;                 // where, when damaged
	};

	// AvPx's rule for a surface: x min below x max and z min below z max, every number within kWaterMostPlace, a texture repeat of 0 or from
	// kWaterShortestRepeat to kWaterMostPlace, and either stock water 0 with a texture name of 1 to 127 printable letters, or stock water 1 to
	// kWaterStockPictures with no name. (The shortest side the mouse leaves is the handles' own rule.)
	bool WaterSurface_Usable(WaterSurface const &surface);

	// The AVPXWATR version a surface is written as (added 2026-12-04 for the AvP port): 6 when it was read from one (version6) or any of its wind, colour and
	// view numbers isn't 0 (added 2026-12-05); else 5 when it was read from one (version5) or its sharpness or ring
	// edge isn't 0 (added 2026-12-05); else 4 when it was read from one (version4) or its floor isn't 0 (added 2026-12-05); else 3 when it was read from one
	// (version3) or its height isn't 0; else
	// 2 when it was read from one (version2) or any of its four isn't 0; else 1, the record an AvPx from before version 2 still draws
	int32_t WaterSurface_WrittenVersion(WaterSurface const &surface);

	// One four-byte number of a record at byte at, as the file holds it, or 0 where the record has no four bytes there (added 2026-12-06 for the AvP port, Tao
	// 3): every read of a record is held inside the record by itself, so a size check gone wrong above it can't make it read past the record's end. The reader
	// reads every number with it; the unit tests read it on its own
	int32_t WaterIntAt(std::vector<char> const &bytes, size_t at);

	// THE BYTES, on their own (the unit tests use these): a whole unpacked level (REBINFF2 and its chunks, as OpenLevelFile::BuildLevel gives it)
	// Reads its AvPx water; false only when the level itself can't be walked (then *out holds nothing)
	bool WaterSurfaces_FromImage(std::vector<char> const &image, WaterRead *out);

	// The level with its water replaced by these surfaces, in their places (avpx_data.h): every top chunk but AVPXDATA as it was, then AVPXDATA, last, holding
	// every record it kept, as it was and in its place, and the surfaces; no AVPXDATA when it would hold nothing. The file's size is put right. Refused (and
	// *out untouched) as WaterResult says.
	WaterResult WaterSurfaces_ToImage(std::vector<char> const &image, std::vector<WaterSurface> const &surfaces, std::vector<char> *out, std::string *why);

	// THE OPEN LEVEL (avpx_water_level.cpp): read, and written through the game's own loader (OpenLevelFile::ReplaceLevel), as the special objects' edits are
	WaterResult WaterSurfaces_Read(OpenLevelFile *file, WaterRead *out);
	WaterResult WaterSurfaces_Write(OpenLevelFile *file, std::vector<WaterSurface> const &surfaces, std::string *why);
}
