// bitmap_edit.cpp: see bitmap_edit.h. Written 2026-11-27 by Melanikus (Vasquez) for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt,
// "AVP_OpenInteng's own code".
#include "bitmap_edit.h"

#include <windows.h>
#include <string.h>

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

		std::wstring Wide(std::string const &narrow)
		{
			int const letters = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, narrow.c_str(), (int)narrow.size(), nullptr, 0);
			std::wstring wide(letters > 0 ? (size_t)letters : 0, L'\0');

			if (letters > 0)
			{
				MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, narrow.c_str(), (int)narrow.size(), &wide[0], letters);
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

		// The new file saved (or found there with these very bytes), then the entry renamed in the level's bytes and the level swapped in through the game's loader.
		// A file this call made is deleted again if the level's change is refused; one that was already there is never touched
		BitmapEditResult SaveAndPoint(OpenLevelFile *file, std::string const &data, std::string const &entry, std::vector<uint8_t> const &bytes,
			std::string const &newEntry, std::string *why)
		{
			std::string saved;
			RimSaveResult const result = RimSave_New(data, newEntry, bytes, &saved, why);

			if (result != RimSaveResult::Saved && result != RimSaveResult::AlreadyThere)
			{
				return BitmapEditResult::CantSave;
			}

			auto undo = [&]()
			{
				if (result == RimSaveResult::Saved && !saved.empty())
				{
					DeleteFileW(Wide(saved).c_str());
				}
			};

			std::vector<char> image, renamed;
			std::string renameWhy;

			if (!file->BuildLevel(image))
			{
				undo();
				*why = "the level's bytes couldn't be built";
				return BitmapEditResult::CantBuild;
			}

			model::BitmapRenameResult const rename = model::BitmapRename_InImage(image, entry, newEntry, &renamed, &renameWhy);

			if (rename != model::BitmapRenameResult::Renamed)
			{
				undo();
				*why = renameWhy;
				return rename == model::BitmapRenameResult::NameInList ? BitmapEditResult::BadName : BitmapEditResult::CantBuild;
			}

			LevelOpenResult const opened = file->ReplaceLevel(renamed);

			if (opened != LevelOpenResult::Opened)
			{
				undo();
				*why = "the game's loader wouldn't take the level with the new name, so nothing was changed";
				return opened == LevelOpenResult::CantRead ? BitmapEditResult::CantBuild : BitmapEditResult::LoaderRefused;
			}

			*why = result == RimSaveResult::AlreadyThere ? "its file was there already, with these very bytes" : "saved as graphics\\" + newEntry;
			return BitmapEditResult::Done;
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

	BitmapEditResult BitmapEdit_Rename(OpenLevelFile *file, std::string const &dataFolder, std::string const &levelFile, std::string const &entry,
		std::string const &newTexture, std::string *newEntry, std::string *why)
	{
		std::string scratch, scratchEntry;
		std::string &said = why ? *why : scratch;
		std::string &made = newEntry ? *newEntry : scratchEntry;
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

		return SaveAndPoint(file, data, entry, bytes, made, &said);
	}

	BitmapEditResult BitmapEdit_Replace(OpenLevelFile *file, std::string const &dataFolder, std::string const &levelFile, std::string const &entry,
		std::vector<uint8_t> const &rim, std::string const &newTexture, std::string *newEntry, std::string *why)
	{
		std::string scratch, scratchEntry;
		std::string &said = why ? *why : scratch;
		std::string &made = newEntry ? *newEntry : scratchEntry;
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

		return SaveAndPoint(file, data, entry, rim, made, &said);
	}
}
