// platform_floor.h: HIERARCHY'S PLATFORM FLOOR, the textured case (issue #205; 2026-12-21). Written for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// WHAT INTENG DOES (read in its listing): at Hierarchy's start (FUN_0048d230, 0x4887e0) it makes the floor, one polygon of four
// corners 100,000 of its units either side across x and 1,000,000 along z at y 0 (2 m by 20 m of the world's), and asks the 3dc library for the picture "Platform.rim" (the bare name, opened as
// given, so from the folder inteng was started in, normally Tools). Found: the polygon is textured, its corners' (u, v) in texels (0, 0), (127, 0), (127, 1280), (0, 1280): across the picture's 128
// columns once, along the floor ten times when the picture is 128 high. Not found: a flat WHITE polygon (what the editor has drawn until now). While Platform > Toggle on/off has the platform on
// (FUN_0048d5c0, each frame) the floor is shown and an offset is moved on by the frame's time times the speed Platform > Set speed gave (mm a second), kept inside -1999 .. 1999 by a signed remainder (IDIV, 0x48d607: the sign stays; mm: one picture of 128 texels
// is 2000 mm of floor); every corner's v is the offset times -128 / 2000 texels, rounded toward 0 (a whole texel), the far two corners 1280 more. So the picture runs along the floor at the platform's speed,
// as under a walking model. WHICH WAY (read in the listing, FUN_0048d5c0 0x48d5ff-0x48d64d, and the corner order): the near corners (-x +z, +x +z) take v, the far ones (+x -z, -x -z) v + 1280. A POSITIVE speed makes
// the offset grow, so every v falls, and a picture point stays at the same v further toward -z: the picture runs toward -z, behind a model that faces +z (the game's forward), as the floor under a walker does. A NEGATIVE speed
// (the sequence's number is a signed 32-bit one from the file, and nothing there stops it) is the same sum with the other sign: the offset falls, and may be negative, and the picture runs the other way (toward +z).
// Ours does the same: a negative speed runs backward, it is not taken as 0.
//
// WHAT THIS FILE IS: the pure parts (the offset and the corners' places on the picture) and the file read. The editor looks for Platform.rim BESIDE ITS OWN PROGRAM (the Tools folder: where inteng was
// started from), and reads it with the game's own RIM reader (avpx RimLoader: every count and size in the file checked, a refusal in words, never a crash), then holds it to a side of 1 to 512 (the
// sides a RIM has; rim_write.h). A damaged or too large picture is refused in words and the floor stays white; a missing one is no refusal, the white floor is what inteng shows then, and the editor's status line and log say so (once) when the platform is put on, so the white is no mystery.
#pragma once

#include <stdint.h>

#include <string>
#include <vector>

namespace host
{
	int32_t const kPlatformFloorCycleMm = 2000;       // the offset's turn: one picture (128 texels) of floor
	int32_t const kPlatformFloorCycleTexels = 128;    // the texels one turn moves the picture
	int32_t const kPlatformFloorAcrossTexels = 127;   // the corners' u: 0 to 0x7f
	int32_t const kPlatformFloorAlongTexels = 1280;   // the far corners' v: 0x500 more than the near ones
	int32_t const kPlatformFloorMostSide = 512;       // the picture's sides held to this (a RIM's own most; rim_write.h)
	int64_t const kPlatformFloorMostFrameMs = 250;    // a frame counts for at most this much of the platform's travel (a stall of the machine is not a jump of the floor)

	struct PlatformFloorPicture
	{
		std::vector<uint32_t> argb;   // opaque pixels, row by row, the top row first (a see-through colour is shown as its colour)
		int32_t width = 0;
		int32_t height = 0;
	};

	enum class PlatformFloorFile
	{
		NoFile,    // there is no Platform.rim there: the white floor, which is what inteng shows with none
		Loaded,    // *picture holds it
		Refused,   // it is there and was not used: *why says why, in words that never hold a path
	};

	// Reads "Platform.rim" in `folder` (ending in a separator). *why is empty unless refused.
	PlatformFloorFile PlatformFloor_Load(std::string const &folder, PlatformFloorPicture *picture, std::string *why);

	// The offset (mm, -1999 to 1999) after a frame of elapsedMs at speedMmPerSecond (the platform's speed, which may be negative: the picture then runs backward): (offset + speed x time) with the remainder of 2000
	// that keeps the sign, as inteng's. The frame's time is held to 0 .. kPlatformFloorMostFrameMs, and the sums are 64 bits, so no number given can wrap.
	int32_t PlatformFloor_Advance(int32_t offsetMm, int32_t speedMmPerSecond, int64_t elapsedMs);

	// Where the four corners of the floor lie on the picture, 0 to 1 over its width and height (the picture repeated past its edges), in inteng's corner order (-x +z, +x +z, +x -z, -x -z):
	// inteng's texels (0, 0) (127, 0) (127, 1280) (0, 1280), every v moved by the offset times -128 / 2000 (a whole number of texels, rounded toward 0). false when the picture has no size
	bool PlatformFloor_Corners(int32_t offsetMm, int32_t pictureWidth, int32_t pictureHeight, float u[4], float v[4]);

	// true when `words` are news for the log: not empty and not the words last logged (kept in *lastLogged). Empty words clear it, so a refusal that comes back after a good or missing file is logged again.
	// A held key, or a button pressed ten times, so writes one line for the same file, not one each time.
	// THE WORDS HOLD NO FILE IDENTITY: the same words are the same problem, so a DIFFERENT damaged file refused with the same words is not logged again until something else (a good file, no file)
	// has come between. That is meant: the log says what is wrong, once; the screen and the status line say it at every toggle.
	bool PlatformFloor_IsNewWords(std::string *lastLogged, std::string const &words);

	// the words the state line says of the floor: none/white/picture and the offset
	std::string PlatformFloor_Words(bool shown, bool pictureUsed, int32_t pictureWidth, int32_t pictureHeight, int32_t offsetMm, std::string const &refusal);
}
