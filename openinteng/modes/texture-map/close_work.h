// close_work.h: what Texture Map holds of the level when the window is closed on it. Written 2026-12-28 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt,
// "AVP_OpenInteng's own code". Pure: no editor state; tests/host_texture_close_work_test.cpp runs it.
//
// Leaving Texture Map by its own Exit does three pieces of work before it asks to save: the selected polygons are brought onto their picture, the polygons marked to be taken out
// are taken out, and the polygons marked by Split Object become a new object. The editor's close used to skip them, so a close that said Yes saved the level without them. The
// close's row for this screen (TheLevelHolders) holds when any piece has work, and these are its words in the question.
#pragma once

#include <string>

namespace host
{
	// The words for the close's question: "" when no piece has work. wrapMoves: at least one selected polygon would be moved by the wrap; removed: at least one polygon is marked to be taken
	// out; splitModule / splitPlaced: at least one polygon is marked by Split Object As Module / As Placed Obj. A split is never called a removal: the question says which it is. The
	// pieces are named in the order the leave does them: the wrap, the removals, the splits
	std::string TextureMap_CloseWords(bool wrapMoves, bool removed, bool splitModule, bool splitPlaced);
}
