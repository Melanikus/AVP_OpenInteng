// fast_files_ui.h: the hub's FAST FILES menu: the two items and the windows between them (fast_files.h says what is done and why). Written 2026-12-18 for AVP_OpenInteng.
// AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// THE STEPS: the game's fast file packs are read (the pack folder is <game>\fastfile); the plan is made and a window SAYS EXACTLY WHAT WILL BE DONE, with a check box for the
// PNG beside each RIM and Ok / Cancel; on Ok the run goes item by item and stops at each conflict to ask (Use left, Use right, Rename, Overwrite; Escape cancels the rest);
// at the end the report says what was written, skipped and refused, with why, on the status line, in a window and in the log.
#pragma once

namespace host
{
	// all: true for "Unpack Textures (All maps)", false for "Unpack Textures (this level)" (the open level's pictures only)
	void FastFiles_Start(bool all);

	// The editor closes a level or ends (editor_main.cpp CloseTheLevel): a session with a window still up is let go of, its pictures' textures given back, while the renderer is still there
	void FastFiles_Close();
}
