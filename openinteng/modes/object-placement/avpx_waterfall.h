// avpx_waterfall.h: THE WATERFALLS (AvPx) as a level holds them, the owner's addition (2026-11-29, through Bishop, after the waterfall study
// AvP-docs/review/waterfalls-dietrich.md: "a curtain with spray at the foot", "world-aligned: the lip along x or z, pouring to one side", "ripples where it lands on
// water", "its own sound", "nothing to play"). Written 2026-11-29 by Melanikus (Dietrich) for AVP_OpenInteng, after Drake's avpx_water.h of the same day.
// AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// WHERE THEY LIVE: one AVPXFALL record for each waterfall, in AvPx's own block, AVPXDATA (avpx_data.h), beside the water (AVPXWATR) and the rain. Only AvPx reads it;
// Steam's AvP never looks inside.
//   AVPXFALL version 1 (agreed with Frost, who writes AvPx's reader, 2026-11-29): 192 bytes, its 12-byte heading included; thirteen whole numbers (32 bits,
//   little-endian), then the texture's name:
//     version (1), along, lip from, lip to, lip at, top y, bottom y, pours, scroll, alpha, spray, texture repeat, stock water, then 128 bytes: the texture's name,
//     a NUL, and zeros
//   THE SHEET: the LIP is a straight line at the height top y, world-aligned (the owner): with along 0 it runs along x, from lip from to lip to, at z = lip at; with
//   along 1 it runs along z, from lip from to lip to, at x = lip at. The sheet hangs straight down from the lip to bottom y (y is down, so the bottom is the bigger
//   number). pours (+1 or -1) is the side it pours to, along the OTHER axis: the side the sheet faces and the way its spray is thrown at the foot. No throw: the
//   sheet is flat (Frost, 11-29).
//   THE LOOK: scroll is how fast the picture runs down, in the file's units a second (0: still); alpha how solid it is (0 to 255, 255 solid); spray 0 or 1, the
//   spray at its foot. The picture and its repeat are AVPXWATR's (avpx_water.h): stock water 1 to 5 one of AvPx's built-in pictures by number (the 128 bytes then
//   all zeros), or stock water 0 and a texture of the level's own named in the 128 bytes; a repeat of 0 stretches the picture once over the sheet, any other is the
//   length after which it starts again.
//   The sound (stock's waterfl1.wav) and the ripples where the foot meets AvPx water are always on: no field (Frost, 11-29).
//   The numbers are the world's millimetres, on the game's own axes, as the water's are.
//
// WHAT THE EDITOR KEEPS: every record it can't read is kept byte for byte, in its place, and never written again in its own way (another kind, a newer version, a
// record of the wrong size, numbers that are no waterfall, a 17th). Each is named in WaterfallRead::kept. The waterfalls it reads are written back in their places
// (AvpxData_Swap), so writing back what was read changes no byte.
//
// HOSTILE BYTES (Tao 3): Waterfall_Usable is AvPx's own rule for a record it reads, and nothing else, so the editor shows every waterfall AvPx reads and writes none it
// would refuse. Where AvPx then puts it in the level (its trim to the level's box, and the module it must touch) is the level's to say: waterfall_gizmo.cpp holds
// that too. The texture's name is printable letters only, shown and never made into a path here.
#pragma once

#include <stddef.h>
#include <stdint.h>

#include <string>
#include <vector>

class OpenLevelFile;   // openinteng/engine/files/level_file.h

namespace host
{
	int32_t const kWaterfallVersion = 1;
	size_t const kWaterfallTextureBytes = 128;                          // the texture's field, as AVPXWATR's: its name (at most 127 letters), a NUL, then zeros
	size_t const kWaterfallRecordBytes = 12 + 13 * 4 + kWaterfallTextureBytes;   // AVPXFALL version 1, its heading included: 192
	size_t const kWaterfallMost = 16;                                   // a level's waterfalls, as AvPx reads them: the 17th is kept, not read
	int32_t const kWaterfallMostPlace = 1 << 24;                        // the farthest a place may be from the world's middle (AVPXWATR's kWaterMostPlace)
	int32_t const kWaterfallMostScroll = 100000;                        // the fastest the picture runs down, in units a second
	int32_t const kWaterfallStockPictures = 5;                          // AvPx's stock pictures, AVPXWATR's five (0: the level's own texture)
	int32_t const kWaterfallShortestRepeat = 64;                        // a texture repeat other than 0 is from this to kWaterfallMostPlace (AVPXWATR's)

	struct Waterfall
	{
		int32_t along = 0;           // 0: the lip runs along x (at z = lipAt); 1: along z (at x = lipAt)
		int32_t lipFrom = 0, lipTo = 0;   // the lip's two ends on its own axis, lipFrom below lipTo
		int32_t lipAt = 0;           // the lip's place on the other axis
		int32_t topY = 0;            // the lip's height (the game's y, down)
		int32_t bottomY = 0;         // the foot's, below it: a bigger number
		int32_t pours = 1;           // +1 or -1: the side it pours to, along the other axis
		int32_t scroll = 0;          // 0 to kWaterfallMostScroll: how fast its picture runs down, in units a second
		int32_t alpha = 255;         // 0 to 255: how solid it is (255 solid)
		int32_t spray = 1;           // 0 or 1: the spray at its foot
		int32_t textureRepeat = 0;   // 0: stretched once over the sheet; else kWaterfallShortestRepeat to kWaterfallMostPlace
		int32_t stockWater = 1;      // 0: `texture` names the level's own texture; 1 to kWaterfallStockPictures: AvPx's stock picture, and `texture` is empty
		std::string texture;         // with stockWater 0: 1 to 127 printable letters (32 to 126); otherwise empty
	};

	enum class WaterfallResult
	{
		Done,
		NothingOpen,      // no level is open
		CantRead,         // the level's bytes can't be walked, or its AvPx data can't (WaterfallRead::damage says where)
		TwoContainers,    // the level holds more than one AVPXDATA: nothing is changed
		NotUsable,        // a waterfall the write was given is no waterfall (Waterfall_Usable): nothing is changed
		TooMany,          // more than kWaterfallMost
		LoaderRefused,    // the game's own loader wouldn't take the changed level: nothing is changed
	};

	char const *WaterfallWords(WaterfallResult result);

	// What the level holds: its waterfalls in the file's order, and the words for every AvPx record kept without being read as a waterfall
	struct WaterfallRead
	{
		std::vector<Waterfall> falls;
		std::vector<std::string> kept;      // e.g. "AVPXFALL record 3: version 2 is newer than this editor reads (1); kept as it is"
		size_t containers = 0;              // AVPXDATA chunks at the top of the level
		bool damaged = false;               // AVPXDATA's insides can't be walked
		std::string damage;                 // where, when damaged
	};

	// AvPx's rule for a waterfall record (Frost's reader holds the same): along 0 or 1, lip from below lip to, top above bottom (a smaller y), pours +1 or -1, every
	// place within kWaterfallMostPlace, scroll 0 to kWaterfallMostScroll, alpha 0 to 255, spray 0 or 1, and AVPXWATR's repeat and picture rules
	bool Waterfall_Usable(Waterfall const &fall);

	// THE BYTES, on their own: a whole unpacked level (REBINFF2 and its chunks, as OpenLevelFile::BuildLevel gives it). Reads its waterfalls; false only when the
	// level itself can't be walked (then *out holds nothing)
	bool Waterfalls_FromImage(std::vector<char> const &image, WaterfallRead *out);

	// The level with its waterfalls replaced by these, in their places (avpx_data.h): every other record (the water, the rain, any it couldn't read) as it was and in
	// its place. Refused (and *out untouched) as WaterfallResult says.
	WaterfallResult Waterfalls_ToImage(std::vector<char> const &image, std::vector<Waterfall> const &falls, std::vector<char> *out, std::string *why);

	// THE OPEN LEVEL (avpx_waterfall_level.cpp): read, and written through the game's own loader (OpenLevelFile::ReplaceLevel)
	WaterfallResult Waterfalls_Read(OpenLevelFile *file, WaterfallRead *out);
	WaterfallResult Waterfalls_Write(OpenLevelFile *file, std::vector<Waterfall> const &falls, std::string *why);
}
