// bitmap_edit.cpp: see bitmap_edit.h. Written 2026-11-27 by Melanikus (Vasquez) for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt,
// "AVP_OpenInteng's own code".
// Modified 2026-12-14 for the AvP port: a refused Rename or Replace takes back the folders and the file it made (rim_save.h's RimSave_TakeBack).
#include "bitmap_edit.h"

#include <windows.h>
#include <string.h>

#include <new>               // std::bad_alloc: a Rename or a Replace out of memory is refused in words (OutOfMemory)

#include "bitmap_add.h"      // BitmapRename_InImage, BitmapList_Entries: the list's rules
#include "level_file.h"      // OpenLevelFile: BuildLevel, ReplaceLevel
#include "level_file_name.h" // LevelFileName_WhyRefused: the game's own rule for a name from a level, held to before any path is made of a list's name
#include "rim_save.h"        // RimSave_EntryName, RimSave_New: the one way a texture file is saved
#include "video_import.h"    // VideoImport_ReadPlainFile: the one reader for a file someone could have touched

namespace host
{
	namespace
	{
		char const kWhat[] = "Texture Map";

		// A path the editor holds as text is in the ANSI code page (the program's folder from GetModuleFileNameA, DataFolder= from the ini, Documents from
		// SHGetFolderPathA), so it is read back in that one, as rim_save.cpp's Wide reads it. It was read as UTF-8, which gives no path at all for a folder
		// whose name has a letter outside ASCII, such as a c with a cedilla (tests/host_ansi_paths_test.cpp)
		std::wstring Wide(std::string const &narrow)
		{
			int const letters = MultiByteToWideChar(CP_ACP, MB_ERR_INVALID_CHARS, narrow.c_str(), (int)narrow.size(), nullptr, 0);
			std::wstring wide(letters > 0 ? (size_t)letters : 0, L'\0');

			if (letters > 0)
			{
				MultiByteToWideChar(CP_ACP, MB_ERR_INVALID_CHARS, narrow.c_str(), (int)narrow.size(), &wide[0], letters);
			}

			return wide;
		}

		std::string Folderless(std::string text)
		{
			while (!text.empty() && (text.back() == '\\' || text.back() == '/'))
			{
				text.pop_back();
			}

			return text;
		}

		// The level's folder part of its pictures' names, "Custom\<level>\", as RimSave_EntryName makes it (its own rule, through a name it always takes)
		std::string OwnPrefix(std::string const &levelFile)
		{
			std::string entry, why;

			if (!RimSave_EntryName(levelFile, "x", &entry, &why))
			{
				return std::string();
			}

			size_t const slash = entry.find_last_of('\\');

			return slash == std::string::npos ? std::string() : entry.substr(0, slash + 1);
		}

		bool InList(OpenLevelFile *file, std::string const &entry)
		{
			std::vector<char> image;
			std::vector<model::BitmapListEntry> entries;

			if (!file->BuildLevel(image) || !model::BitmapList_Entries(image, &entries))
			{
				return false;
			}

			for (model::BitmapListEntry const &e : entries)
			{
				if (_stricmp(e.name.c_str(), entry.c_str()) == 0)
				{
					return true;
				}
			}

			return false;
		}

		// HOW FAR A RENAME OR A REPLACE HAS GOT, for its guard (OutOfMemory, below) when memory runs out in the middle of it
		struct Progress
		{
			RimSaveMade made;           // what THIS call put on the disk and the level doesn't name yet: the new file and the folders made for it
			bool levelChanged = false;  // the level took the new name: from here on the new file is the level's, and is never deleted
		};

		// Said after a refusal's words when RimSave_TakeBack couldn't remove everything, so that they never pass for "nothing was changed"
		void SayWhatStayed(std::string *why)
		{
			*why += "; what this made on the disk couldn't all be removed";
		}

		// The new file saved (or found there with these very bytes), then the entry renamed in the level's bytes and the level swapped in through the game's loader.
		// A file this call made is deleted again if the level's change is refused; one that was already there is never touched
		BitmapEditResult SaveAndPoint(OpenLevelFile *file, std::string const &data, std::string const &entry, std::vector<uint8_t> const &bytes,
			std::string const &newEntry, std::string *why, Progress *progress)
		{
			// RimSave_New notes each folder and the file in progress->made as it makes them, so the guard knows them even when memory runs out inside it.
			// A file that was there already, holding these very bytes, is not noted: it is never deleted
			RimSaveResult const result = RimSave_New(data, newEntry, bytes, nullptr, why, &progress->made);

			if (result != RimSaveResult::Saved && result != RimSaveResult::AlreadyThere)
			{
				if (!RimSave_TakeBack(&progress->made))
				{
					SayWhatStayed(why);
				}

				return BitmapEditResult::CantSave;
			}

			std::vector<char> image, renamed;
			std::string renameWhy;

			if (!file->BuildLevel(image))
			{
				bool const gone = RimSave_TakeBack(&progress->made);
				*why = "the level's bytes couldn't be built";

				if (!gone)
				{
					SayWhatStayed(why);
				}

				return BitmapEditResult::CantBuild;
			}

			model::BitmapRenameResult const rename = model::BitmapRename_InImage(image, entry, newEntry, &renamed, &renameWhy);

			if (rename != model::BitmapRenameResult::Renamed)
			{
				bool const gone = RimSave_TakeBack(&progress->made);
				*why = renameWhy;

				if (!gone)
				{
					SayWhatStayed(why);
				}

				return rename == model::BitmapRenameResult::NameInList ? BitmapEditResult::BadName : BitmapEditResult::CantBuild;
			}

			LevelOpenResult const opened = file->ReplaceLevel(renamed);

			if (opened != LevelOpenResult::Opened)
			{
				bool const gone = RimSave_TakeBack(&progress->made);
				*why = gone ? "the game's loader wouldn't take the level with the new name, so nothing was changed"
					: "the game's loader wouldn't take the level with the new name";

				if (!gone)
				{
					SayWhatStayed(why);
				}

				return opened == LevelOpenResult::CantRead ? BitmapEditResult::CantBuild : BitmapEditResult::LoaderRefused;
			}

			// The level names the new file now: it and its folders stay, whatever happens to the words below
			progress->levelChanged = true;
			progress->made = RimSaveMade();

			*why = result == RimSaveResult::AlreadyThere ? "its file was there already, with these very bytes" : "saved as graphics\\" + newEntry;
			return BitmapEditResult::Done;
		}

		// OUT OF MEMORY anywhere in a Rename or a Replace (found 2026-12-12; Tao 1: a crash is a security bug). Nothing on the way out of Texture Map catches
		// a bad_alloc, so one let out of here closed the editor, and left the new picture's file on the disk (the refusals above delete it, a throw skipped
		// them). Now it is a refusal in words, as Import texture's is (texture_import.cpp, TextureImport_Make):
		// - before the level took the new name: what this call made on the disk is taken back, and the level is as it was (only ReplaceLevel changes it, and
		//   ReplaceLevel keeps the old level when it can't take the new one);
		// - after: the change stands (only its words couldn't be made), so the answer is Done.
		// RimSave_New notes its folders and its file as it makes them, so running out inside it, its read-back included, takes them back too. (Modified
		// 2026-12-14 for the AvP port: before, the file and any new folders stayed while the words said nothing was changed.) Import texture takes its
		// file's name only when RimSave_New returns, so this does not cover it.
		BitmapEditResult OutOfMemory(Progress *progress, std::string *said, std::string *made)
		{
			if (progress->levelChanged)
			{
				said->clear();
				return BitmapEditResult::Done;
			}

			bool const gone = RimSave_TakeBack(&progress->made);
			made->clear();   // no new name: nothing was renamed

			try
			{
				*said = gone ? "there is not the memory for it, so nothing was changed"
					: "there is not the memory for it: the level is as it was, but what this made on the disk couldn't all be removed";
			}
			catch (std::bad_alloc const &)
			{
				said->clear();   // (no memory even for the words: the result says it)
			}

			return BitmapEditResult::CantBuild;
		}
	}

	char const *BitmapEditWords(BitmapEditResult result)
	{
		switch (result)
		{
		case BitmapEditResult::Done:
			return "done";
		case BitmapEditResult::BadCall:
			return "no level, no data folder, or a picture the level's list doesn't name";
		case BitmapEditResult::NotOwn:
			return "Rebellion's pictures keep their names: Replace texture gives this level a picture of its own in their place";
		case BitmapEditResult::BadName:
			return "that name can't be used";
		case BitmapEditResult::CantRead:
			return "the picture's file can't be read as a plain file";
		case BitmapEditResult::CantSave:
			return "the new file can't be saved";
		case BitmapEditResult::CantBuild:
			return "the level's bytes couldn't be changed";
		case BitmapEditResult::LoaderRefused:
			return "the game's loader wouldn't take the changed level, so nothing was changed";
		case BitmapEditResult::UnsafeName:
			return "the level's list names this picture in a way the game won't open, so it isn't read: Replace texture gives it a picture of its own";
		}

		return "unknown";
	}

	bool BitmapEdit_IsOwn(std::string const &dataFolder, std::string const &levelFile, std::string const &entry)
	{
		std::string const prefix = OwnPrefix(levelFile);
		std::string const data = Folderless(dataFolder);

		if (prefix.empty() || data.empty() || entry.size() <= prefix.size() || _strnicmp(entry.c_str(), prefix.c_str(), prefix.size()) != 0)
		{
			return false;
		}

		// THE NAME IS THE LEVEL'S, so hostile (Tao 3; Drake's review of 2a77529c, MUST 1): held to the game's own rule for a name from a level BEFORE a path is made
		// of it. The prefix alone isn't enough: "Custom\<level>\..\..\..\x" starts with it and climbs out of graphics. The game never opens such a name
		// (projload.cpp holds every texture name to this rule), so it is never the level's own picture either
		if (LevelFileName_WhyRefused(entry.c_str()))
		{
			return false;
		}

		DWORD const attributes = GetFileAttributesW(Wide(data + "\\graphics\\" + entry).c_str());

		return attributes != INVALID_FILE_ATTRIBUTES && !(attributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT));
	}

	// Rename and Replace themselves; BitmapEdit_Rename and BitmapEdit_Replace (below) are their guards
	static BitmapEditResult RenameUnguarded(OpenLevelFile *file, std::string const &dataFolder, std::string const &levelFile, std::string const &entry,
		std::string const &newTexture, std::string &made, std::string &said, Progress *progress)
	{
		std::string const data = Folderless(dataFolder);

		said.clear();
		made.clear();

		if (!file || !file->Level() || data.empty() || !InList(file, entry))
		{
			said = BitmapEditWords(BitmapEditResult::BadCall);
			return BitmapEditResult::BadCall;
		}

		// A NAME THE GAME WON'T OPEN is refused before any path is made of it, so nothing is read through it (Tao 3; Drake's review of 2a77529c, MUST 1). The
		// name itself is left out of the words: it is the level's, and may hold anything the rule refuses
		if (char const *const refused = LevelFileName_WhyRefused(entry.c_str()))
		{
			said = std::string(BitmapEditWords(BitmapEditResult::UnsafeName)) + " (" + refused + ")";
			return BitmapEditResult::UnsafeName;
		}

		if (!BitmapEdit_IsOwn(data, levelFile, entry))
		{
			said = entry + ": " + BitmapEditWords(BitmapEditResult::NotOwn);
			return BitmapEditResult::NotOwn;
		}

		if (!RimSave_EntryName(levelFile, newTexture, &made, &said))
		{
			return BitmapEditResult::BadName;
		}

		if (_stricmp(made.c_str(), entry.c_str()) == 0)
		{
			said = entry + " has that name already";
			return BitmapEditResult::BadName;
		}

		// THE OLD FILE'S BYTES, read by the one reader for a file someone could have touched, within a texture file's most
		std::vector<uint8_t> bytes;
		std::string readWhy;

		if (VideoImport_ReadPlainFile(Wide(data + "\\graphics\\" + entry), &bytes, &readWhy, kRimSaveMostBytes, kWhat, "the picture") != VideoImportResult::Done)
		{
			said = "graphics\\" + entry + ": " + readWhy;
			return BitmapEditResult::CantRead;
		}

		return SaveAndPoint(file, data, entry, bytes, made, &said, progress);
	}

	static BitmapEditResult ReplaceUnguarded(OpenLevelFile *file, std::string const &dataFolder, std::string const &levelFile, std::string const &entry,
		std::vector<uint8_t> const &rim, std::string const &newTexture, std::string &made, std::string &said, Progress *progress)
	{
		std::string const data = Folderless(dataFolder);

		said.clear();
		made.clear();

		if (!file || !file->Level() || data.empty() || rim.empty() || !InList(file, entry))
		{
			said = BitmapEditWords(BitmapEditResult::BadCall);
			return BitmapEditResult::BadCall;
		}

		if (!RimSave_EntryName(levelFile, newTexture, &made, &said))
		{
			return BitmapEditResult::BadName;
		}

		if (_stricmp(made.c_str(), entry.c_str()) == 0)
		{
			said = entry + " is the picture being replaced: give the new one another name";
			return BitmapEditResult::BadName;
		}

		return SaveAndPoint(file, data, entry, rim, made, &said, progress);
	}

	BitmapEditResult BitmapEdit_Rename(OpenLevelFile *file, std::string const &dataFolder, std::string const &levelFile, std::string const &entry,
		std::string const &newTexture, std::string *newEntry, std::string *why)
	{
		std::string scratch, scratchEntry;
		std::string &said = why ? *why : scratch;
		std::string &made = newEntry ? *newEntry : scratchEntry;
		Progress progress;

		try
		{
			return RenameUnguarded(file, dataFolder, levelFile, entry, newTexture, made, said, &progress);
		}
		catch (std::bad_alloc const &)
		{
			return OutOfMemory(&progress, &said, &made);
		}
	}

	BitmapEditResult BitmapEdit_Replace(OpenLevelFile *file, std::string const &dataFolder, std::string const &levelFile, std::string const &entry,
		std::vector<uint8_t> const &rim, std::string const &newTexture, std::string *newEntry, std::string *why)
	{
		std::string scratch, scratchEntry;
		std::string &said = why ? *why : scratch;
		std::string &made = newEntry ? *newEntry : scratchEntry;
		Progress progress;

		try
		{
			return ReplaceUnguarded(file, dataFolder, levelFile, entry, rim, newTexture, made, said, &progress);
		}
		catch (std::bad_alloc const &)
		{
			return OutOfMemory(&progress, &said, &made);
		}
	}
}
