// anim_front.h: WHICH ANIM ROWS BRING THE SELECTED POLYGONS ONTO THEIR PICTURE FIRST (Texture Map's Anim menu).
// Written 2026-12-28 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code". Pure: no game header.
//
// WHAT inteng DOES (FUN_0054d260, its command switch, dump-full-4:7441-7511): before eight rows of the Anim menu it calls FUN_005702e0, which brings every SELECTED polygon of
// every shape back by whole pictures onto its picture, with its merged partner (FUN_00566b90, the step TextureWrapPolygon is in ours); only then the row runs, and what the
// polygons show is taken into the frame. The eight: Play (0xa2), Sequence Next (0xa6), Previous (0xa7), Add (0xa8), Copy (0xaa), Frame Next (0xad), Previous (0xae) and Add (0xaf).
// No other row does: not Play All (0xa3), Select (0x9d), Create (0x9e), Destroy (0x9f), Set Anim Number (0xa4), Sequence Remove (0xa9), Number (0xab), Properties and the rest.
#pragma once

#include <stdint.h>

namespace host
{
	// Whether the Anim menu row with this command number brings the selected polygons onto their picture before it runs
	bool AnimRowWrapsFirst(int32_t command);
}
