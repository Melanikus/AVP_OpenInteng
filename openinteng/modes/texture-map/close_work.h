// close_work.h: what Texture Map holds of the level when the window is closed on it. Written 2026-12-28 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt,
// "AVP_OpenInteng's own code". Pure: no editor state; tests/host_texture_close_work_test.cpp runs it.
//
// Leaving Texture Map by its own Exit does two pieces of work before it asks to save: the selected polygons are brought onto their picture, and (on its Yes) the polygons marked to
// be taken out are taken out. The editor's close used to skip both, so a close that said Yes saved the level without them. The close's row for this screen (TheLevelHolders) holds
// when either piece has work, and these are its words in the question.
#pragma once

#include <string>

namespace host
{
	// The words for the close's question: "" when neither piece has work. wrapMoves: at least one selected polygon would be moved by the wrap; flagged: at least one polygon is marked to be
	// taken out. The wrap is named first, as the leave does it first
	std::string TextureMap_CloseWords(bool wrapMoves, bool flagged);
}
