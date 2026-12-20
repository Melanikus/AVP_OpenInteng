// level_save.cpp: Save over the opened file with a backup (level_save.h says the rule and the order). Written 2026-11-16 by Melanikus (Dietrich) for AVP_OpenInteng.
// AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
#include "level_save.h"

#include <ctype.h>
#include <string.h>

#include <new>
#include <string>
#include <vector>

#include <windows.h>

#include "chunk_object.hpp"   // Object_Chunk, Object_Header_Chunk and the header's flag bits (OBJECT_FLAG_*)
#include "level_file.h"
#include "mishchnk.hpp"       // File_Chunk::list_objects
#include "put_in_place.h"     // PutInPlace_Replace: Windows' ReplaceFileA, or a test's replace step; PutInPlace_UnderWay: a close waits for it

namespace host
{
	namespace
	{
		bool (*refuseWhile)() = nullptr;   // LevelSave_RefuseWhile's: whether the editor is closing on purpose

		// a close under way: the save is refused before anything is read or written (no memory asked for: the words are LevelSaveOverWords')
		bool RefusedForAClose(std::string *why)
		{
			if (!refuseWhile || !refuseWhile())
			{
				return false;
			}

			if (why)
			{
				why->clear();
			}

			return true;
		}

		bool EndsWithRif(std::string const &path)
		{
			return path.size() > 4 && _stricmp(path.c_str() + path.size() - 4, ".rif") == 0;
		}

		// A path with a ".." part (between two slashes, or at the end) goes up a folder. A save is written where its path says, and a ".." can only have come from a command line, a key script or a file:
		// the editor's own paths come from the level it opened, and a path typed in a Save window is cleaned of ".." by the picker. A part that only begins with two dots ("..x") is a name.
		bool HasGoesUpPart(std::string const &path)
		{
			for (size_t start = 0; start <= path.size();)
			{
				size_t end = path.find_first_of("\\/", start);

				if (end == std::string::npos)
				{
					end = path.size();
				}

				if (end - start == 2 && path[start] == '.' && path[start + 1] == '.')
				{
					return true;
				}

				start = end + 1;
			}

			return false;
		}

		std::string Reason(char const *what, std::string const &path)
		{
			DWORD const code = GetLastError();

			return std::string(what) + ": " + path + (code ? " (Windows error " + std::to_string((unsigned long)code) + ")" : std::string());
		}

		// THE SAVE'S OWN LEFTOVERS, taken away at the start of the next save (a program that ended while it saved can leave them), and only these:
		//   - "<level>.bak.saving.holding" and "<level>.bak.saving.holding.<number>": the copy of the level a replace makes while it keeps the old level (ReplaceFileA). They are the replace's own names, a copy of
		//     a level that was there, never the only one; only a plain file or a link is taken away (a link only as a name), never a folder;
		//   - "<level>.bak.saving" when it is byte for byte the level that is there now (a copy of what is already there): it only stands in the way of this save's own backup. One that differs is NEVER
		//     touched: it can be the only older copy of the level, and the save then says so and writes nothing.
		// The level itself was judged just before (MayWriteOver): asItWas is its bytes. A leftover that can't be read as a plain file with one name, or can't be taken away, is left, and no word is said of it.
		// (Added 2026-12-20: tests/linux/level_save_linux_test.cpp.)
		void RemoveOwnLeftovers(OpenLevelFile *open, std::string const &target, std::vector<char> const &asItWas)
		{
			std::string const aside = target + ".bak.saving";
			std::string const holdingName = aside + ".holding";

			auto const takeAway = [](std::string const &path)
			{
				DWORD const attributes = GetFileAttributesA(path.c_str());

				if (attributes != INVALID_FILE_ATTRIBUTES && (attributes & FILE_ATTRIBUTE_DIRECTORY) == 0)
				{
					DeleteFileA(path.c_str());
				}
			};

			takeAway(holdingName);

			// the numbered ones: "<level>.bak.saving.holding." and digits only (at most ten)
			size_t const slash = holdingName.find_last_of("\\/");
			std::string const folder = slash == std::string::npos ? std::string(".") : holdingName.substr(0, slash);
			std::string const prefix = (slash == std::string::npos ? holdingName : holdingName.substr(slash + 1)) + ".";
			WIN32_FIND_DATAA found;
			HANDLE const search = FindFirstFileA((folder + "/" + prefix + "*").c_str(), &found);

			if (search != INVALID_HANDLE_VALUE)
			{
				std::vector<std::string> names;

				do
				{
					std::string const name = found.cFileName;
					std::string const digits = name.size() > prefix.size() ? name.substr(prefix.size()) : std::string();

					if (name.compare(0, prefix.size(), prefix) == 0 && !digits.empty() && digits.size() <= 10 && digits.find_first_not_of("0123456789") == std::string::npos)
					{
						names.push_back(folder + "/" + name);
					}
				} while (FindNextFileA(search, &found));

				FindClose(search);

				for (std::string const &path : names)
				{
					takeAway(path);
				}
			}

			if (PutInPlace_IsThere(aside))
			{
				std::vector<char> bytes;

				if (open->MayWriteOver(aside.c_str(), false, &bytes) == LevelSaveResult::Saved && !bytes.empty() && bytes == asItWas)
				{
					DeleteFileA(aside.c_str());
				}
			}
		}

		// The target is one the editor writes over: a .rif with room for ".saving" and ".bak" in its path, not a folder, not read-only. *exists: a file is there now.
		LevelSaveOver TargetIsUsable(OpenLevelFile *open, std::string const &target, bool *exists, std::string *why)
		{
			if (!open || !open->Level() || target.empty() || !EndsWithRif(target))
			{
				*why = "no level, or the file to save over is not a .rif: " + target;
				return LevelSaveOver::BadTarget;
			}

			// room for ".saving" and ".bak.saving" after the path, all within MAX_PATH (260): a path of 244 letters or more is refused, and the words say so (they said "not a .rif" for it until 2026-12-20)
			if (target.size() + 16 >= MAX_PATH)
			{
				*why = "the path to save to is too long (at most " + std::to_string(MAX_PATH - 17) + " letters, to leave room for the editor's .saving and .bak files beside it): " + target;
				return LevelSaveOver::BadTarget;
			}

			if (HasGoesUpPart(target))
			{
				*why = "the path to save to has a \"..\" part (it goes up a folder), which is never written to: " + target;
				return LevelSaveOver::BadTarget;
			}

			DWORD const attributes = GetFileAttributesA(target.c_str());

			*exists = attributes != INVALID_FILE_ATTRIBUTES;

			if (*exists && (attributes & FILE_ATTRIBUTE_DIRECTORY))
			{
				*why = "the level's path is a folder: " + target;
				return LevelSaveOver::BadTarget;
			}

			if (*exists && (attributes & FILE_ATTRIBUTE_READONLY))
			{
				*why = "the file is read-only: " + target;
				return LevelSaveOver::ReadOnly;
			}

			return LevelSaveOver::Saved;
		}

		// Bytes written to a file that must not be there yet (CREATE_NEW: a file or a link of that name is never written through), flushed to the disk
		bool WriteNewFile(std::string const &path, std::vector<char> const &bytes)
		{
			HANDLE const file = CreateFileA(path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);

			if (file == INVALID_HANDLE_VALUE)
			{
				return false;
			}

			bool good = true;
			size_t done = 0;

			while (good && done < bytes.size())
			{
				DWORD const want = (DWORD)(bytes.size() - done < (1u << 24) ? bytes.size() - done : (1u << 24));
				DWORD wrote = 0;

				good = WriteFile(file, bytes.data() + done, want, &wrote, nullptr) && wrote == want;
				done += wrote;
			}

			good = FlushFileBuffers(file) && good;
			good = CloseHandle(file) && good;
			return good;
		}

		// The file to save over, checked as SaveAs checks the file it replaces (level_save.h, F-a): Saved, with *asItIs its bytes (none when nothing is there), or the refusal and why.
		// againstOpened: when it is the file the level stands for, it must be as it was then (a save's; the view copy's file is the editor's own, written over at every screen change).
		LevelSaveOver MayWriteOver(OpenLevelFile *open, std::string const &target, bool againstOpened, std::vector<char> *asItIs, std::string *why)
		{
			switch (open->MayWriteOver(target.c_str(), againstOpened, asItIs))
			{
			case LevelSaveResult::Saved:
				return LevelSaveOver::Saved;

			case LevelSaveResult::ChangedOnDisk:
				*why = "the level file was changed on disk by another program since it was opened or last saved, so it is not written over (it is as that program left it): " + target;
				return LevelSaveOver::ChangedOnDisk;

			case LevelSaveResult::NoPath:
				*why = "the file to save over can't be made a whole path, or names a device or a file's stream: " + target;
				return LevelSaveOver::BadTarget;

			default:
				*why = "the file to save over is not a plain file on a disk with one name only (a link, another reparse point, a device, or one of a hard link's names), so it is never "
				       "written over: " + target;
				return LevelSaveOver::NotAPlainFile;
			}
		}

		// A SAVE'S STEPS, as the out-of-memory refusal needs them (2026-12-12, Tao 1)
		struct SaveSteps
		{
			char temporary[MAX_PATH] = "";   // the save's own ".saving" while it is the save's to delete: a fixed copy, so deleting it asks for no memory
			bool kept = false;               // a replace failed: from then on the ".saving" may hold the only copy of the level, and is never deleted
			bool inPlace = false;            // the target was replaced: the save is made
		};

		void NoteTemporary(SaveSteps *steps, std::string const &temporary)
		{
			if (temporary.size() < sizeof(steps->temporary))   // TargetIsUsable leaves room: the target is under MAX_PATH - 16
			{
				memcpy(steps->temporary, temporary.c_str(), temporary.size() + 1);
			}
		}

		bool IsThere(std::string const &path)
		{
			return PutInPlace_IsThere(path);
		}

		// A REPLACE THAT FAILED (a review's finding, 2026-12-12: data loss, in every published version until then). ReplaceFile can
		// fail AFTER it has moved the file that was there out of the way: ERROR_UNABLE_TO_MOVE_REPLACEMENT (1176) with no backup name can leave it
		// gone, and ERROR_UNABLE_TO_MOVE_REPLACEMENT_2 (1177) under the backup's name. Then the temporary file holds the only copy of the level on the
		// disk, and the save used to delete it (and, at a sitting's first save, the backup too) without asking which error it was. Now the disk is
		// LOOKED AT first, whatever the error said:
		//   - the target is there and holds exactly the bytes checked before (asItWas): nothing of the level moved, so the temporary file is only
		//     the save's own copy and goes, as before, and the target is as it was;
		//   - the target is gone and the temporary file is there: the move is finished, and the save is made (the file that was there, moved
		//     aside, becomes the .bak as at any first save);
		//   - anything else, or that move failing too: NOTHING is deleted, and every file there is named in the words, so the mapper can keep it
		//     (ReplaceLeftFiles: the target may not be as it was).
		// movedAside: the name the first save of a sitting gave the replace for the file that was there (null for a later save). Everything is passed by
		// reference: nothing may ask for memory before steps->kept is set, or an out-of-memory refusal could still delete the ".saving"
		LevelSaveOver AfterAFailedReplace(std::string const &target, std::string const &temporary, std::string *movedAside, std::string &backup,
		                                  std::vector<char> const &asItWas, std::string *backupPath, std::string *why, SaveSteps *steps)
		{
			DWORD const error = GetLastError();

			steps->kept = true;   // first of all: from here the ".saving" may be the only copy, so an out-of-memory refusal deletes nothing
			steps->temporary[0] = 0;

			bool const targetThere = IsThere(target);
			bool const temporaryThere = IsThere(temporary);
			bool const asideThere = movedAside && IsThere(*movedAside);
			std::string const code = " (Windows error " + std::to_string((unsigned long)error) + ")";

			if (targetThere && LevelFile_StillThese(target.c_str(), asItWas))
			{
				if (temporaryThere)
				{
					DeleteFileA(temporary.c_str());
				}

				*why = "the level file could not be replaced (it is as it was)" + code + ": " + target +
				       (asideThere ? "; a file the replace left beside it is kept: " + *movedAside : std::string());
				return LevelSaveOver::ReplaceFailed;
			}

			if (!targetThere && temporaryThere && MoveFileExA(temporary.c_str(), target.c_str(), MOVEFILE_WRITE_THROUGH))
			{
				steps->inPlace = true;   // the save is made: nothing below asks for memory

				// the file that was there, moved aside by the replace, becomes the .bak; if that rename fails it stays whole under its own name, and that name is given
				if (asideThere)
				{
					bool const renamed = MoveFileExA(movedAside->c_str(), backup.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != FALSE;

					if (backupPath)
					{
						backupPath->swap(renamed ? backup : *movedAside);   // swapped, not copied: no memory is asked for
					}
				}

				why->clear();
				return LevelSaveOver::Saved;
			}

			std::string where;

			where += targetThere ? " the level file is there, but not as it was: " + target + ";" : " the level file is not there: " + target + ";";
			where += temporaryThere ? " this save is in " + temporary + ";" : std::string();
			where += asideThere ? " the level as it was before this save is in " + *movedAside + ";" : std::string();
			*why = "NOTHING was deleted" + code + ":" + where + " keep the one you want as " + target;
			return LevelSaveOver::ReplaceLeftFiles;
		}

		// Steps 2 and 3 of a write over the target (level_save.h): the temporary file read back through the game's own loader, a last look at the target (still exactly asItWas, the
		// bytes MayWriteOver read), then the temporary file put in place. On a failure before the replace the temporary file is removed and the target is as it was; a failed
		// replace is AfterAFailedReplace's. steps->inPlace is set the moment the target is replaced: from then on the save is made, and nothing here asks for memory
		LevelSaveOver PutInPlace(std::string const &target, std::string const &temporary, bool exists, bool keepTheOneBefore, std::vector<char> const &asItWas, std::string *backupPath,
		                         std::string *why, SaveSteps *steps)
		{
			std::string backup = target + ".bak";
			std::string movedAside = backup + ".saving";

			// 2. read back through the game's own loader
			{
				OpenLevelFile check;

				if (check.Open(temporary.c_str()) != LevelOpenResult::Opened || !check.Level())
				{
					*why = "the level written did not load back through the game's loader: " + temporary;
					DeleteFileA(temporary.c_str());
					return LevelSaveOver::ReadBackFailed;
				}
			}

			// the last look: the file that was there is still exactly the one checked before the level was written, a plain file with one name (F-a). What can still happen after this
			// is another program swapping the file in the instant before the replace below; ReplaceFileA works by name, so that instant can't be closed here, and a program that can
			// write in the level's folder could change the level itself anyway
			if (exists && !LevelFile_StillThese(target.c_str(), asItWas))
			{
				*why = "the level file changed on disk, or stopped being a plain file with one name, while the save was being made, so it is not written over (it is as it is now): " + target;
				DeleteFileA(temporary.c_str());
				return LevelSaveOver::ChangedOnDisk;
			}

			// 3. into place. A later save replaces the file, any .bak left alone. The sitting's first save keeps the file that was there: the replace
			// moves it to "<file>.bak.saving" in the same step, and only once the level is in place does it become the .bak, an older .bak replaced
			// then. An older .bak is never deleted before that: it may be the only older copy (until 2026-12-12 it was deleted on a guess, "in the
			// way", and the replace tried again). A ".bak.saving" already there is a file an earlier failed save left and named: never written over
			if (exists)
			{
				if (keepTheOneBefore && IsThere(movedAside))
				{
					*why = "a file an earlier save left is in the way, so nothing is written over (the level file is as it was; keep or move that file first): " + movedAside;
					DeleteFileA(temporary.c_str());
					return LevelSaveOver::ReplaceFailed;
				}

				// the replace under way, to the end of what finishes it (a failed one's look at the disk, the rename to .bak): a close on another thread waits
				// for it (put_in_place.h), and a close that came first refuses it here, the level file as it was
				PutInPlace_UnderWay const underWay(target.c_str(), temporary.c_str(), keepTheOneBefore ? movedAside.c_str() : nullptr);

				if (RefusedForAClose(why))
				{
					DeleteFileA(temporary.c_str());
					return LevelSaveOver::Closing;
				}

				if (!PutInPlace_Replace(target.c_str(), temporary.c_str(), keepTheOneBefore ? movedAside.c_str() : nullptr))
				{
					return AfterAFailedReplace(target, temporary, keepTheOneBefore ? &movedAside : nullptr, backup, asItWas, backupPath, why, steps);
				}

				steps->inPlace = true;   // the save is made: nothing below asks for memory

				// the file that was there becomes the .bak; if that rename fails it stays whole as "<file>.bak.saving", the save is still made, and that name is given
				if (keepTheOneBefore)
				{
					bool const renamed = MoveFileExA(movedAside.c_str(), backup.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != FALSE;

					if (backupPath)
					{
						backupPath->swap(renamed ? backup : movedAside);   // swapped, not copied: no memory is asked for
					}
				}
			}
			else if (!MoveFileExA(temporary.c_str(), target.c_str(), MOVEFILE_WRITE_THROUGH))
			{
				*why = Reason("the level file could not be made", target);
				DeleteFileA(temporary.c_str());
				return LevelSaveOver::ReplaceFailed;
			}
			else
			{
				steps->inPlace = true;

				// the sitting's first save with the level file gone and the level as it was kept by an earlier failed save under "<file>.bak.saving" (a first save's
				// ReplaceLeftFiles names it): the words name it, as the save that made it would have
				if (keepTheOneBefore && backupPath && IsThere(movedAside))
				{
					backupPath->swap(movedAside);   // swapped, not copied: no memory is asked for
				}
			}

			why->clear();
			return LevelSaveOver::Saved;
		}
	}

	namespace
	{
		// OUT OF MEMORY IN A SAVE (2026-12-12, Tao 1). The steps a save can run out in before the target is
		// replaced: the target read whole (MayWriteOver), the words of a refusal, the last look (LevelFile_StillThese), the view copy's bytes. SaveAs and the read-back
		// refuse on their own (level_file.cpp). A refusal beats a close: the target is as it was, so the save says no in words and the editor goes on. Nothing after
		// the target is replaced asks for memory (PutInPlace swaps its .bak name in, the level's new file was made ready before: ReadyToStandFor); if one ever did,
		// the bad_alloc goes on up, as a save that was made must never be called refused.
		// After a failed replace (steps.kept) the files are left as they are and the answer is ReplaceLeftFiles: the target may not be as it was
		LevelSaveOver RefusedForMemory(SaveSteps const &steps, std::string *backupPath, std::string *why)
		{
			if (steps.temporary[0])
			{
				DeleteFileA(steps.temporary);
			}

			if (backupPath)
			{
				backupPath->clear();
			}

			// the words, when there is the memory for them (LevelSaveOverWords says the rest)
			try
			{
				*why = steps.kept ? "there wasn't the memory to look at the disk after the replace failed, so nothing was deleted: the level file, and any \".saving\" or "
				                    "\".bak.saving\" file beside it, are as the failed replace left them" :
				                    "nothing was written over, and the save's own temporary file was deleted";
			}
			catch (std::bad_alloc const &)
			{
				why->clear();
			}

			return steps.kept ? LevelSaveOver::ReplaceLeftFiles : LevelSaveOver::OutOfMemory;
		}
	}

	char const *LevelSaveOverWords(LevelSaveOver result)
	{
		switch (result)
		{
		case LevelSaveOver::Saved: return "saved";
		case LevelSaveOver::BadTarget: return "there is no level file to save over";
		case LevelSaveOver::ReadOnly: return "the level file is read-only";
		case LevelSaveOver::WriteFailed: return "the level could not be written";
		case LevelSaveOver::ReadBackFailed: return "the level written did not load back";
		case LevelSaveOver::ReplaceFailed: return "the level file could not be replaced";
		case LevelSaveOver::NotAPlainFile: return "the level file is not a plain file with one name (a link, or a hard link's name)";
		case LevelSaveOver::ChangedOnDisk: return "the level file was changed on disk by another program";
		case LevelSaveOver::OutOfMemory: return "there wasn't the memory for it";
		case LevelSaveOver::ReplaceLeftFiles: return "the level file could not be replaced, and nothing was deleted";
		case LevelSaveOver::Closing: return "the editor is closing on purpose, and nothing is saved on the way out";
		}

		return "not saved";
	}

	static LevelSaveOver SaveOver(OpenLevelFile *open, char const *targetPath, bool keepTheOneBefore, std::string *backupPath, std::string *why, SaveSteps *steps);

	void LevelSave_RefuseWhile(bool (*closing)())
	{
		refuseWhile = closing;
	}

	LevelSaveOver LevelSave_Over(OpenLevelFile *open, char const *targetPath, bool keepTheOneBefore, std::string *backupPath, std::string *why)
	{
		if (RefusedForAClose(why))
		{
			if (backupPath)
			{
				backupPath->clear();
			}

			return LevelSaveOver::Closing;
		}

		std::string ignored;
		SaveSteps steps;

		why = why ? why : &ignored;

		try
		{
			return SaveOver(open, targetPath, keepTheOneBefore, backupPath, why, &steps);
		}
		catch (std::bad_alloc const &)
		{
			if (steps.inPlace)
			{
				throw;   // the save was made: never called refused (the editor's catch closes it on purpose)
			}

			return RefusedForMemory(steps, backupPath, why);
		}
	}

	static LevelSaveOver SaveOver(OpenLevelFile *open, char const *targetPath, bool keepTheOneBefore, std::string *backupPath, std::string *why, SaveSteps *steps)
	{
		if (backupPath)
		{
			backupPath->clear();
		}

		std::string const target = targetPath ? targetPath : "";
		bool exists = false;
		LevelSaveOver const usable = TargetIsUsable(open, target, &exists, why);

		if (usable != LevelSaveOver::Saved)
		{
			return usable;
		}

		// 0. the file to save over itself, as SaveAs would check the file it replaces (level_save.h, F-a)
		std::vector<char> asItWas;
		LevelSaveOver const mayWrite = MayWriteOver(open, target, true, &asItWas, why);

		if (mayWrite != LevelSaveOver::Saved)
		{
			return mayWrite;
		}

		if (exists)
		{
			RemoveOwnLeftovers(open, target, asItWas);
		}

		// 1. the temporary file, in the target's own folder (so the last step is a rename on one disk). A "<file>.saving" already there is an earlier save's, and can be
		// the only copy of an edit: a refusal that left files (ReplaceLeftFiles) names it for the mapper to keep. It is deleted only when the level file is there AND as this
		// editor last left it (the level stands for it, so step 0 found it byte for byte as it was opened or last saved). Otherwise nothing is written, and the words name it
		std::string const temporary = target + ".saving";

		if (IsThere(temporary) && !(exists && open->StandsFor(target.c_str())))
		{
			*why = "a file an earlier save left is in the way, and it may be the only copy of an edit, so nothing is written (the level file is as it is; keep that file under "
			       "another name, or delete it, first): " + temporary;
			return LevelSaveOver::ReplaceFailed;
		}

		// the file the level will stand for once the save is made, made ready now: nothing may ask for memory after the target is replaced (level_file.h). False (the
		// path can't be made whole) leaves the level standing for no file after the save, as before
		open->ReadyToStandFor(target.c_str());

		DeleteFileA(temporary.c_str());
		NoteTemporary(steps, temporary);

		// the Windows error said with the refusal is the save's own: the delete above leaves "file not found" (2) when there was no ".saving", and a refusal that sets
		// none (the level not held paired, the loader refusing the image) would carry it (Frost 11-17)
		SetLastError(0);

		LevelSaveResult const written = open->SaveAs(temporary.c_str());

		if (written != LevelSaveResult::Saved)
		{
			*why = written == LevelSaveResult::FileTransformRefused ? "not saved: " + open->FileTransformWords() :   // the storage cube (avpx_cage.h)
			       Reason(written == LevelSaveResult::NothingOpen ? "the level could not be written (the level held is not paired with its bytes)" :
			              written == LevelSaveResult::GameWouldRefuse ? "the level could not be written (the game's loader refused it)" :
			              "the level could not be written", temporary);
			DeleteFileA(temporary.c_str());
			return LevelSaveOver::WriteFailed;
		}

		LevelSaveOver const placed = PutInPlace(target, temporary, exists, keepTheOneBefore, asItWas, backupPath, why, steps);

		// from now on the level stands for the file saved over, not for the temporary name SaveAs was given (level_file.h, NowStandsForTheReady)
		if (placed == LevelSaveOver::Saved)
		{
			open->NowStandsForTheReady();
		}

		return placed;
	}

	uint32_t LevelSave_ViewFlags(uint32_t flags)
	{
		uint32_t const notAtADifficulty = OBJECT_FLAG_NOTDIFFICULTY1 | OBJECT_FLAG_NOTDIFFICULTY2 | OBJECT_FLAG_NOTDIFFICULTY3;
		uint32_t const inEveryGame = OBJECT_FLAG_PCLOAD | OBJECT_FLAG_AVPGAMEMODEMARINE | OBJECT_FLAG_AVPGAMEMODEALIEN | OBJECT_FLAG_AVPGAMEMODEPREDATOR;

		return (flags & ~notAtADifficulty) | inEveryGame;
	}

	namespace
	{
		size_t const kChunkHeadBytes = 12;   // a chunk starts with its 8 letters and then its whole size, these 12 bytes included, as 4 bytes (low byte first)

		uint32_t WordAt(std::vector<char> const &bytes, size_t at)
		{
			return (uint32_t)(uint8_t)bytes[at] | ((uint32_t)(uint8_t)bytes[at + 1] << 8) | ((uint32_t)(uint8_t)bytes[at + 2] << 16) | ((uint32_t)(uint8_t)bytes[at + 3] << 24);
		}

		void PutWordAt(std::vector<char> &bytes, size_t at, uint32_t word)
		{
			for (int part = 0; part < 4; part++)
			{
				bytes[at + part] = (char)(uint8_t)(word >> (8 * part));
			}
		}

		// The chunk at `at`, inside a parent that ends at `end`: its whole size, or 0 when it can't be one (fewer than 12 bytes left, or a size smaller than its own head or
		// reaching past the parent's end)
		size_t ChunkSizeAt(std::vector<char> const &bytes, size_t at, size_t end)
		{
			if (at > end || end - at < kChunkHeadBytes)
			{
				return 0;
			}

			size_t const size = WordAt(bytes, at + 8);

			return size < kChunkHeadBytes || size > end - at ? 0 : size;
		}
	}

	size_t LevelSave_EveryPlacedObjectIn(std::vector<char> &bytes)
	{
		if (bytes.size() < kChunkHeadBytes || memcmp(bytes.data(), "REBINFF2", 8) != 0)
		{
			return 0;
		}

		size_t const end = ChunkSizeAt(bytes, 0, bytes.size());

		if (end == 0)
		{
			return 0;
		}

		// 1. the walk, writing nothing: where each top-level object's header flags are (the game reads an object's first OBJHEAD1, Object_Chunk::get_header)
		std::vector<size_t> flagsAt;

		for (size_t at = kChunkHeadBytes; at < end;)
		{
			size_t const size = ChunkSizeAt(bytes, at, end);

			if (size == 0)
			{
				return 0;   // the level ends inside a chunk: left as it was
			}

			if (memcmp(&bytes[at], "RBOBJECT", 8) == 0)
			{
				for (size_t inner = at + kChunkHeadBytes; inner < at + size;)
				{
					size_t const innerSize = ChunkSizeAt(bytes, inner, at + size);

					if (innerSize == 0)
					{
						return 0;
					}

					if (memcmp(&bytes[inner], "OBJHEAD1", 8) == 0)
					{
						if (innerSize >= kChunkHeadBytes + 4)
						{
							flagsAt.push_back(inner + kChunkHeadBytes);
						}

						break;
					}

					inner += innerSize;
				}
			}

			at += size;
		}

		// 2. the flags of each PLACED object made the view's (LevelSave_ViewFlags); nothing else is written
		size_t changed = 0;

		for (size_t const where : flagsAt)
		{
			uint32_t const flags = WordAt(bytes, where);
			uint32_t const shown = LevelSave_ViewFlags(flags);

			if ((flags & OBJECT_FLAG_PLACED_OBJECT) && shown != flags)
			{
				PutWordAt(bytes, where, shown);
				changed++;
			}
		}

		return changed;
	}

	bool LevelSave_ViewNeedsItsOwnCopy(OpenLevelFile *open)
	{
		File_Chunk *const level = open ? open->Level() : nullptr;

		if (!level)
		{
			return false;
		}

		List<Object_Chunk *> objects;

		level->list_objects(&objects);

		for (LIF<Object_Chunk *> each(&objects); !each.done(); each.next())
		{
			Object_Header_Chunk *const header = each() ? each()->get_header() : nullptr;
			uint32_t const flags = header ? (uint32_t)header->flags : 0;

			if ((flags & OBJECT_FLAG_PLACED_OBJECT) && LevelSave_ViewFlags(flags) != flags)
			{
				return true;
			}
		}

		return false;
	}

	void LevelSave_ViewsPlacedObjects(OpenLevelFile *open, std::vector<ViewPlacedObject> *out)
	{
		File_Chunk *const level = open ? open->Level() : nullptr;

		if (!out)
		{
			return;
		}

		out->clear();

		if (!level)
		{
			return;
		}

		List<Object_Chunk *> objects;

		level->list_objects(&objects);

		for (LIF<Object_Chunk *> each(&objects); !each.done(); each.next())
		{
			Object_Chunk *const object = each();
			Object_Header_Chunk *const header = object ? object->get_header() : nullptr;

			if (!header || !((uint32_t)header->flags & OBJECT_FLAG_PLACED_OBJECT))
			{
				continue;
			}

			ViewPlacedObject one;
			size_t length = 0;

			static_assert(sizeof(one.id) == sizeof(object->object_data.ID), "an object's ID is 8 bytes");
			memcpy(one.id, &object->object_data.ID, sizeof(one.id));

			// the name up to its first zero, never past its array (the loader's CopyObjectName always ends it with one)
			while (length < sizeof(object->object_data.o_name) && object->object_data.o_name[length])
			{
				length++;
			}

			one.name.assign(object->object_data.o_name, length);
			one.place[0] = object->object_data.location.x;
			one.place[1] = object->object_data.location.y;
			one.place[2] = object->object_data.location.z;
			out->push_back(one);
		}
	}

	namespace
	{
		// LevelSave_ViewCopy's and LevelSave_ViewEveryObjectCopy's write: the working bytes built (with every placed object in every game when everyObject, *changed saying how
		// many objects' flags that changed), then the temporary file, read-back and put in place, with no .bak
		LevelSaveOver WriteTheViewsBytesUnguarded(OpenLevelFile *open, char const *targetPath, bool everyObject, size_t *changed, std::string *why, SaveSteps *steps);

		// Running out of memory before the copy's file is replaced refuses it, its own ".saving" deleted (SaveSteps, above): the view shows what it showed before
		LevelSaveOver WriteTheViewsBytes(OpenLevelFile *open, char const *targetPath, bool everyObject, size_t *changed, std::string *why)
		{
			if (RefusedForAClose(why))
			{
				if (changed)
				{
					*changed = 0;
				}

				return LevelSaveOver::Closing;
			}

			std::string ignored;
			size_t none = 0;
			SaveSteps steps;

			why = why ? why : &ignored;
			changed = changed ? changed : &none;
			*changed = 0;

			try
			{
				return WriteTheViewsBytesUnguarded(open, targetPath, everyObject, changed, why, &steps);
			}
			catch (std::bad_alloc const &)
			{
				if (steps.inPlace)
				{
					throw;   // the copy was written: never called refused
				}

				*changed = 0;
				return RefusedForMemory(steps, nullptr, why);
			}
		}

		LevelSaveOver WriteTheViewsBytesUnguarded(OpenLevelFile *open, char const *targetPath, bool everyObject, size_t *changed, std::string *why, SaveSteps *steps)
		{
			std::string const target = targetPath ? targetPath : "";
			bool exists = false;
			LevelSaveOver const usable = TargetIsUsable(open, target, &exists, why);

			if (usable != LevelSaveOver::Saved)
			{
				return usable;
			}

			// 0. the copy's file is a plain file with one name, or nothing yet (F-a; not compared with the level as opened: a level opened with "Open with" stands for this very file)
			std::vector<char> asItWas;
			LevelSaveOver const mayWrite = MayWriteOver(open, target, false, &asItWas, why);

			if (mayWrite != LevelSaveOver::Saved)
			{
				return mayWrite;
			}

			// 1. the working bytes, built without changing the open level, in a temporary file in the target's own folder
			std::string const temporary = target + ".saving";
			std::vector<char> bytes;

			DeleteFileA(temporary.c_str());
			NoteTemporary(steps, temporary);

			if (!open->BuildLevel(bytes) || bytes.empty())
			{
				*why = "the level as edited could not be put together (its chunks are not paired with its bytes, or not as they were paired): " + target;
				return LevelSaveOver::WriteFailed;
			}

			// the view's own copy: every placed object in every game (level_save.h); none to change, nothing to write
			if (everyObject)
			{
				*changed = LevelSave_EveryPlacedObjectIn(bytes);

				if (*changed == 0)
				{
					why->clear();
					return LevelSaveOver::Saved;
				}
			}

			// the Windows error said with a refused write is the write's own, as LevelSave_Over's (the delete above leaves "file not found" when there was no ".saving")
			SetLastError(0);

			if (!WriteNewFile(temporary, bytes))
			{
				*why = Reason("the level could not be written", temporary);
				DeleteFileA(temporary.c_str());
				return LevelSaveOver::WriteFailed;
			}

			return PutInPlace(target, temporary, exists, false, asItWas, nullptr, why, steps);
		}
	}

	LevelSaveOver LevelSave_ViewCopy(OpenLevelFile *open, char const *targetPath, std::string *why)
	{
		return WriteTheViewsBytes(open, targetPath, false, nullptr, why);
	}

	LevelSaveOver LevelSave_ViewEveryObjectCopy(OpenLevelFile *open, char const *targetPath, size_t *changed, std::string *why)
	{
		return WriteTheViewsBytes(open, targetPath, true, changed, why);
	}

	namespace
	{
		// the whole path, lower case: the sitting's key for a file
		std::string SittingKey(char const *path)
		{
			char whole[MAX_PATH * 2] = "";
			DWORD const got = path ? GetFullPathNameA(path, (DWORD)sizeof(whole), whole, nullptr) : 0;
			std::string key = got > 0 && got < sizeof(whole) ? whole : (path ? path : "");

			for (char &letter : key)
			{
				letter = letter == '/' ? '\\' : (char)tolower((unsigned char)letter);
			}

			return key;
		}
	}

	bool LevelSaveSitting::SavedBefore(char const *targetPath) const
	{
		return saved.count(SittingKey(targetPath)) > 0;
	}

	void LevelSaveSitting::MarkSaved(char const *targetPath)
	{
		std::string const key = SittingKey(targetPath);

		saved.insert(key);
		kept.insert(key);
	}

	LevelSaveOver LevelSaveSitting::Save(OpenLevelFile *open, char const *targetPath, std::string *backupPath, std::string *why)
	{
		std::string const key = SittingKey(targetPath);
		bool const first = saved.count(key) == 0;
		std::string written;

		// What the sitting keeps of a save is made BEFORE it (2026-12-12, Tao 1): after a save that was made nothing may ask for memory. A sitting that missed one would
		// take the file's next save for its first, and replace the .bak of the level as it was opened. The set's entries are made here and moved in after (a node
		// moved from one set to another is not made again), and the .bak's name is swapped in
		std::set<std::string> savedEntry{ key };
		std::set<std::string> keptEntry{ key };
		std::string backup = std::string(targetPath ? targetPath : "") + ".bak";
		LevelSaveOver const result = LevelSave_Over(open, targetPath, first, &written, why);

		if (result == LevelSaveOver::Saved)
		{
			saved.insert(savedEntry.extract(savedEntry.begin()));

			// kept only when the file that was there IS the .bak now: if its rename failed it is "<file>.bak.saving" (written names it), and a later save names no .bak
			if (first && written == backup)
			{
				kept.insert(keptEntry.extract(keptEntry.begin()));
			}
		}

		if (backupPath)
		{
			backupPath->clear();

			if (result == LevelSaveOver::Saved && first)
			{
				backupPath->swap(written);   // the first save's own: the .bak, "<file>.bak.saving", or none
			}
			else if (result == LevelSaveOver::Saved && kept.count(key))
			{
				backupPath->swap(backup);
			}
		}

		return result;
	}
}
