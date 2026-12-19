// bitmap_edit.h: TEXTURE MAP'S RENAME TEXTURE... AND REPLACE TEXTURE..., the files and the level's bytes (ccamain's Edit Bitmaps, the part the owner accepted on
// 2026-11-27: "Accept her calls"; AvP-docs director/design-vasquez-bitmaps-rename-replace.md). Written 2026-11-27 by Melanikus (Vasquez) for AVP_OpenInteng.
// AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// THE ONE RULE: both change only an entry's NAME in the level's BMPNAMES (model/bitmap_add.h BitmapRename_InImage). Its index, flags, version, priority and size
// are kept, and a polygon picks its picture by the index, so no polygon, mapping or other chunk changes.
// NEVER OVER A FILE, NEVER A FILE DELETED THAT ISN'T THIS CALL'S: the picture the entry is pointed at is a NEW file, graphics\Custom\<level>\<name>.RIM in the data
// folder, saved by rim_save.h's RimSave_New (CREATE_NEW, plain folders, read back; a file there holding the very same bytes is taken as it is). The old file stays:
// another level, or a saved copy, may name it; Export map takes only the files a level names now. If the level's change is then refused, the new file is
// deleted only when this call made it (RimSave_New's Saved), never one that was AlreadyThere.
// OUT OF MEMORY on the way is a refusal too, never a throw: CantBuild, "there is not the memory for it", the level as it was and the new file deleted as above.
// Once the level has taken the new name the change stands, and the answer is Done.
// THE LEVEL'S CHANGE goes through the game's own loader: the image as the next save writes it (BuildLevel), the entry renamed, OpenLevelFile::ReplaceLevel. If
// the loader won't take it, nothing changes.
//   RENAME is for the level's own pictures only: an entry that names Custom\<level>\..., whose file is a plain file in the data folder's graphics. A stock
//   picture (in the game's packs) keeps its name (NotOwn): Replace gives the level a picture of its own in its place.
//   REPLACE is for any entry, stock or the level's own: a stock slot then shows the level's picture (modding: the caller warns, never blocks). The new picture
//   comes as a RIM made by the import's engine at the entry's OWN size (the caller's form locks it), so every polygon's mapping stays.
#pragma once

#include <stdint.h>

#include <string>
#include <vector>

class OpenLevelFile;   // openinteng/engine/files/level_file.h

namespace host
{
	enum class BitmapEditResult
	{
		Done,
		BadCall,        // no level, no data folder, or an entry the list doesn't name
		NotOwn,         // Rename on a picture that isn't the level's own loose file
		BadName,        // the new name: RimSave_EntryName's rules refuse it, or the list names it already
		CantRead,       // the old picture can't be read as a plain file (Rename)
		CantSave,       // the new file can't be saved (RimSave_New's words)
		CantBuild,      // the level's bytes couldn't be built or changed
		LoaderRefused,  // the game's loader wouldn't take the changed level: nothing changed, and a file this call made is deleted
		UnsafeName,     // Rename on an entry whose NAME the game's rule for a name from a level refuses (level_file_name.h: "..", a drive, a stream...): never read
	};

	char const *BitmapEditWords(BitmapEditResult result);

	// Whether an entry is the level's own picture: it names Custom\<level>\... (the level's folder from levelFile, any capitals) and that file is there in
	// dataFolder\graphics as a plain file
	bool BitmapEdit_IsOwn(std::string const &dataFolder, std::string const &levelFile, std::string const &entry);

	// RENAME: the level's own picture `entry` copied, byte for byte, to Custom\<level>\<newTexture>.RIM, and the entry pointed at it. *newEntry: the name the list
	// holds now; *why: what happened, in words for the status line
	BitmapEditResult BitmapEdit_Rename(OpenLevelFile *file, std::string const &dataFolder, std::string const &levelFile, std::string const &entry,
		std::string const &newTexture, std::string *newEntry, std::string *why);

	// REPLACE: `rim` (a RIM made at the entry's own size) saved as Custom\<level>\<newTexture>.RIM, and the entry pointed at it
	BitmapEditResult BitmapEdit_Replace(OpenLevelFile *file, std::string const &dataFolder, std::string const &levelFile, std::string const &entry,
		std::vector<uint8_t> const &rim, std::string const &newTexture, std::string *newEntry, std::string *why);
}
