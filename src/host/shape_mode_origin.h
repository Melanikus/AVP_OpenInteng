// shape_mode_origin.h: WHICH SCREEN SHAPE MODE WAS ENTERED FROM, in a file of its own. Written 2026-12-18 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// Shape Mode is entered from Object Placement's pop-up (its Exit goes back there) or from the hub's menu (its Exit goes to the hub). The bar (editor_bar.cpp) says which at the menu, and the editor's Exit
// reads it (editor_main.cpp). The flag lives here, not in shape_mode.cpp, so the tests that build the bar (editor_bar_test and the others) need not build the whole Shape Mode screen with it.
#pragma once

namespace host
{
	void ShapeMode_SetFromPlacement(bool fromPlacement);
	bool ShapeMode_CameFromPlacement();
}
