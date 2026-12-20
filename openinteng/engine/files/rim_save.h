// rim_save.h: an imported texture saved as a new RIM file of the mapper's own, beside the game (the RIM import's step 6: AvP-docs director/plan-rim-import.md).
// Written 2026-11-23 by Melanikus (Vasquez) for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// WHERE IT GOES. The game opens a level's picture as "graphics/" + the name its BMPNAMES list holds (avpx/avpx/game/levels/projload.cpp, load_rif_bitmap): a loose
// file first, then its fastfiles. So an imported texture is saved as <data folder>\graphics\Custom\<level>\<texture>.RIM, and the list names it
// Custom\<level>\<texture>.RIM: a folder of the mapper's own, apart from the game's Envrnmts, one folder for each level.
// THE NAME passes the game's own rule for a name from a level (LevelFileName_WhyRefused, avpx/avpx/engine/files/level_file_name.h: only its letters, at most 200 bytes, no
// part that goes up a folder, ends in a dot or a space, or is a device's name). The level's part and the texture's part are one part each (no slash in either).
// The whole path, the data folder in front, fits what Windows opens (259 letters).
// NEVER OVER ANOTHER FILE: the file is made with CREATE_NEW, so a file there already (a stock one, an earlier import, a link) is never written over or through;
// the name is refused, naming the file. (The game keeps each picture by its name for as long as it runs, so a new picture under an old name wouldn't show anyway.)
// PLAIN FOLDERS ONLY: graphics, graphics\Custom and the level's folder are made when they're missing, one at a time, and each is held to
// GameFolder_WhyNotPlainBelow before anything is made in it: every folder from the data folder down is a plain folder, so a link among them can't send the file
// (or a folder) somewhere else.
// READ BACK: the bytes are flushed to the disk and the file closed, then read again by its name through the editor's one reader for a file someone could have
// touched (VideoImport_ReadPlainFile: no link, plain folders) and compared byte for byte; the save counts only when the file the game will open holds exactly
// what was written. A file this call made and couldn't finish writing is deleted through the very handle that made it (so nothing else can be deleted in its
// place). One that reads back as something else is left where it is and named: once closed it may no longer be this call's to delete. One that can't be
// read back at all (no memory, another program holding it, a disk error) is also left by a caller that didn't ask what was made; a caller that did
// (RimSaveMade, below) takes it back. The game's own loader reads the new file in step 8, when Texture Map shows it.
// Modified 2026-12-14 for the AvP port: a caller can be told what a call made on the disk (RimSaveMade), to take it back when its change is refused.
#pragma once

#include <stdint.h>

#include <string>
#include <vector>

namespace host
{
	enum class RimSaveResult
	{
		Saved,
		BadCall,      // no bytes, too many, an entry RimSave_EntryName wouldn't give, or no data folder
		BadName,      // the whole path is longer than Windows opens
		NotPlain,     // a folder on the way is a link, a file, or can't be made
		AlreadyThere, // a file of that name is there already holding these very bytes (read back as a plain file): taken as it is, nothing written
		NameTaken,    // a file of that name is there already, OTHER bytes (or not readable as a plain file): never written over
		CantWrite,    // the disk refused the bytes (the half-written file is deleted)
		NotReadBack,  // the disk doesn't hold exactly what was written
	};

	// The most bytes a texture file may have: a 512 x 512 one of rim_write.h is 263,048, so this leaves room and refuses a mistake
	uint64_t const kRimSaveMostBytes = 1024 * 1024;

	// The name the level's BMPNAMES list will hold, "Custom\<level>\<texture>.RIM". levelFile: the level's file name or its whole path (its last part, without a
	// ".rif" ending in any capitals, is the level's folder: "Genshd1.RIF" is "Genshd1"). texture: the mapper's name for it, with or without ".rim" in any capitals.
	// False, *entry empty and *why saying why, when either part is empty or holds a slash, or the whole fails the game's rule
	bool RimSave_EntryName(std::string const &levelFile, std::string const &texture, std::string *entry, std::string *why);

	// A texture name made from a picture's file name, for the form to offer first: its last part without its ending, each letter the game's rule refuses made "_",
	// the second dot of two together made "_", at most 32 bytes, dots and spaces at its end dropped, "tex_" in front of a device's name; "texture" when nothing is
	// left. It always passes RimSave_EntryName with a plain level name
	std::string RimSave_SuggestedName(std::string const &pictureFile);

	// WHAT ONE CALL OF RimSave_New PUT ON THE DISK. Each thing is noted the moment it is made, so that a caller whose change is then refused (running out
	// of memory included) can take back exactly that and nothing that was there before. The buffers are its own, so noting them asks for no memory; 260
	// letters is Windows' MAX_PATH, and a longer path is refused before anything is made.
	struct RimSaveMade
	{
		wchar_t file[260] = {};     // the new file, only one this call made (empty: none, or one that may no longer be this call's to delete)
		char folders[3][260] = {};  // graphics, graphics\Custom and the level's folder, the outer one first, only those this call made
		int folderCount = 0;
		bool leftBehind = false;    // something the call made is still there (left on purpose, or a removal failed). Never set back
	};

	// Takes back what a call made: the file first, then the folders, the inner one first, each only when it is empty (Windows removes no folder that holds
	// anything). Only what the call made itself is noted, so nothing that was there before is named. It asks for no memory. False when something the
	// call made is still there, and it stays false however often it is asked
	bool RimSave_TakeBack(RimSaveMade *made);

	// bytes (a RIM: rim_write.h's) saved as dataFolder\graphics\<entry>, entry as RimSave_EntryName gives it (held to the same shape again here; the ending's
	// capitals aside). Saved, with the whole path in *savedPath; else why not in *why (for the status line) and *savedPath empty, nothing written over, and no
	// half-written file left behind (NotReadBack's file names itself in *why: see READ BACK). A file already there that holds exactly these bytes is AlreadyThere,
	// with its path in *savedPath (the owner's bug on alpha.6, 2026-11-23: an import made, the mode left unsaved, the same picture dropped again: the level's
	// list had lost the entry, but the file was still there and every new import of it was refused); one with other bytes is still NameTaken. The caller may
	// delete only a file that is Saved, never one AlreadyThere (it isn't this call's)
	// made, when given, is filled with what this call made as it goes. A file that couldn't be read back at all stays in made->file for the caller to take
	// back (its words then don't say it is left there); one that reads back as something else is left, and taken out of made->file.
	RimSaveResult RimSave_New(std::string const &dataFolder, std::string const &entry, std::vector<uint8_t> const &bytes, std::string *savedPath, std::string *why,
		RimSaveMade *made = nullptr);

	char const *RimSaveResultWords(RimSaveResult result);
}
