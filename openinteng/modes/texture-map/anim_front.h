// anim_front.h: WHICH ANIM ROWS BRING THE SELECTED POLYGONS ONTO THEIR PICTURE FIRST (Texture Map's Anim menu).
// Written 2026-12-28 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code". Pure: no game header.
//
// WHAT inteng DOES (FUN_0054d260, its command switch, dump-full-4:7441-7511): before eight rows of the Anim menu it calls FUN_005702e0, which brings every SELECTED polygon of
// every shape back by whole pictures onto its picture, with its merged partner (FUN_00566b90, the step TextureWrapPolygon is in ours); only then the row runs, and what the
// polygons show is taken into the frame. The eight: Play (0xa2), Sequence Next (0xa6), Previous (0xa7), Add (0xa8), Copy (0xaa), Frame Next (0xad), Previous (0xae) and Add (0xaf).
// No other row does: not Play All (0xa3), Select (0x9d), Create (0x9e), Destroy (0x9f), Set Anim Number (0xa4), Sequence Remove (0xa9), Number (0xab), Properties and the rest.
#pragma once

#include <stddef.h>
#include <stdint.h>

namespace host
{
	// Whether the Anim menu row with this command number brings the selected polygons onto their picture before it runs
	bool AnimRowWrapsFirst(int32_t command);

	// THE NINETEEN ROWS THAT WAIT FOR A PICTURE (TM-10). inteng's command switch runs each of them only when the texture screen has a picture: the count of the level's textures, the 16-bit number at +6
	// of the screen's state (set at 0x555d99-0x555da4 to the largest texture number less the smallest, plus one, and 0 when the level has none), is not 0 (CMP word ptr [state + 6], 0 then JZ, at 0x54e353
	// for Select, 0x54e371 for Create and one each for the others, dump-full-4:7421-7537). The nineteen: Select 0x9d, Create 0x9e, Destroy 0x9f, Play 0xa2, Play All 0xa3, Set Anim Number 0xa4, Sequence Next 0xa6,
	// Previous 0xa7, Add 0xa8, Remove 0xa9, Copy 0xaa, Properties 0xab, Frame Next 0xad, Previous 0xae, Add 0xaf, Remove 0xb0, Add Polys 0xb1, Remove Polys 0xb2 and Get Anim 0xb3.
	// NOT READ: whether a texture whose picture file is missing counts in inteng's +6 (it counts the entries of DAT_008f5860 that are not -1, 0x555d99-0x555da4; what puts an entry there when its file is missing is unread).
	// Ours decides from the level's own picture list and the sizes it knows, so for a level whose pictures are all missing files the two may differ
	bool AnimRowNeedsAPicture(int32_t command);

	// A picture of the level's, as the Anim gate sees it: its texture number, and its width and height in texels
	struct AnimPicture
	{
		int32_t texture;
		int32_t width;
		int32_t height;
	};

	// Whether the level has a picture an Anim row could use: one with a texture number (0 or more) and a width and a height above 0. None at all, or only entries that are not a picture, is none
	bool AnimLevelHasAPicture(AnimPicture const *pictures, size_t count);
}
