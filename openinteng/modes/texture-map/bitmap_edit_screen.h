// bitmap_edit_screen.h: TEXTURE MAP'S "RENAME TEXTURE..." AND "REPLACE TEXTURE..." (its Import menu, after Dietrich's "Import texture..."), the commands: what
// they ask and say. ccamain's Edit Bitmaps, the part the owner accepted on 2026-11-27 ("Accept her calls"; AvP-docs director/design-vasquez-bitmaps-rename-
// replace.md). Written 2026-11-29 by Melanikus (Vasquez) for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// Both act on Texture Map's CURRENT texture (the one Next / Prev Texture and the chooser pick), found in the level's list of pictures (REBENVDT > BMPNAMES) by
// the picture number the level's polygons give it, which is the entry's index (model/bitmap_add.h BitmapList_EntryAt). A texture only a model's own list numbers
// is not the level's, and is refused in words. What they change, and the one rule that keeps it safe (only the entry's NAME changes; a NEW file, never one over
// a file, never one deleted that the call didn't make), is bitmap_edit.h's.
//   RENAME TEXTURE...: for the level's own pictures (graphics\Custom\<level>\...). inteng's TEXT dialog asks the new name, starting with the old one's; the file is
//   copied to the new name and the entry pointed at it, the old file left. A stock picture keeps its name: refused, in words that point to Replace texture.
//   REPLACE TEXTURE...: for any entry, stock or the level's own. Windows' Open dialog for one picture (the import's own checks), then the import's form LOCKED to
//   the texture's own size (texture_import_screen.h TextureImportLock), so every polygon's mapping stays; Ok makes the RIM at that size (texture_import.h
//   TextureImport_MakeRim) and points the entry at it. A stock slot is modding, so it is said (Steam AvP shows the level's picture once the map is pasted),
//   never blocked (the owner's rule: warn, never block). The texture in view is the old one until the next mode change reads the map again (the owner's
//   "no map reload except at a mode change"), and the status line says so.
//   REPLACE'S PICTURE WITH NOBODY AT THE SCREEN (a hidden run, nobody_watching.h: no dialog may ever appear there): Replace doesn't open Windows' Open dialog,
//   it WAITS for a picture DROPPED on the window (the harness's drop-file, as a real drop), and that picture goes through the same checks and the same locked
//   form. Esc, or leaving the screen, gives the wait up. (At the screen the Open dialog is modal, so nothing can be dropped on the window while it is up.)
#pragma once

#include <stddef.h>

#include <string>
#include <vector>

namespace host
{
	void BitmapEditScreen_Rename();
	void BitmapEditScreen_Replace();

	// Whether Replace waits for a dropped picture (then a picture dropped off the Video screen goes to it, not to the import: video_mode_screen.cpp)
	bool BitmapEditScreen_Waiting();

	// The dropped files, for the waiting Replace: the import's checks, then the locked form; the wait ends either way
	void BitmapEditScreen_Dropped(std::vector<std::wstring> const &paths, size_t listed);

	// Esc: the wait given up; true when there was one (then the key does nothing else)
	bool BitmapEditScreen_CancelWait();

	// Any screen change gives the wait up
	void BitmapEditScreen_ScreenChanged(size_t was, size_t now);
}
