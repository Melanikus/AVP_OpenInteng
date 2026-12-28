// level_reopen.h: close the level the editor holds and open another, in the same sitting (All stock maps). Written 2026-11-22 by Melanikus
// (Dietrich) for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// The close is main()'s own leaving and the open is main()'s own open, in their order (editor_main.cpp CloseTheLevel and OpenTheLevel). Between
// the two it lets go of what nothing else resets from one level to the next (Vasquez's plan, AvP-docs director/plan-all-stock-maps.md, step 4):
// Module Linking's tree and picks (left over, every save's WriteTheLinks would write level A's links into level B), AutoLink's kept module, the
// Delete Links run, the selection, the level's source path, and the open dialogs. The camera file of the level before is written by the close,
// and the next level's is read by the open.
//
// ONLY WHEN NOTHING RUNS ON THE LEVEL: no plot, AutoLink, Delete Links or Video job (the caller checks, as AllStockMaps_Start does). It saves
// nothing: a level with changes is let go of as it is. All stock maps does that ON PURPOSE when a level's plot failed or the file changed on
// disk: that level is not saved. So never "fix" this by saving first. Waypoint mode is set as its screen is entered (lastOpen let go).
// The level is opened by its name from the editor's data folder (avp_rifs\<name>.rif), as main() opens one named with Level=.
#pragma once

#include <string>

// MAY THE LEVEL GO NOW? False, with *why, while a window WAITS its turn or a BOX is open (dialogs.h: a message, a question, a form): either was asked for on the level
// that is open, and its answer would come on the next one, still holding this one's numbers. The open LIST is not asked: the reopen lets it go itself, unanswered.
// False too while any screen HOLDS something tied to the open level (level_holders.h, the window's close's own table: a flight, Gravity, a track being edited, a changed list
// of adjacent modules, Sky Map's draft or a drag, Texture Map): *why is the first one's words.
// LevelReopen_Open asks this itself, first, so no caller can forget it; a caller asks it too when it has something better to do with a no than to fail (wait a frame,
// or say how to see the change later).
bool LevelReopen_MayGo(std::string *why);

// False with *why when the next level can't be opened. Two kinds:
//  - REFUSED, nothing let go: LevelReopen_MayGo said no. The level before is still held, as it was.
//  - the open failed: the editor then holds NO level, and the caller opens the one before again, or stops.
// A caller that must tell the two apart asks LevelReopen_MayGo before it calls.
bool LevelReopen_Open(char const *levelName, std::string *why);
