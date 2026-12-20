// put_in_place.h: A NEW FILE PUT IN PLACE OF AN OLD ONE, with nothing deleted that could be the only copy (2026-12-12, Tao 1). Written 2026-12-12 for
// AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// The editor's two files that are written over in one step go through here: a level's save (level_save.cpp, which also keeps the old one as .bak) and
// the settings file, AVP_OpenInteng.ini (first_launch_screen.cpp's DataFolder=, PutInPlace_WriteSmallFile below; and since 2026-12-12 every other setting
// the editor keeps there, PutInPlace_WriteSetting below). The new bytes go to a new file beside the old one, then Windows' ReplaceFile puts it in the old
// one's place in one step.
//
// WHY THE CARE. ReplaceFile can fail AFTER it has moved the old file out of the way. Windows' documentation of ReplaceFile says:
//   - ERROR_UNABLE_TO_REMOVE_REPLACED (1175): both files keep their names;
//   - ERROR_UNABLE_TO_MOVE_REPLACEMENT (1176): with a backup name both keep their names; with none, the old file is GONE and the new one keeps its name;
//   - ERROR_UNABLE_TO_MOVE_REPLACEMENT_2 (1177): the old file is under another name (the backup's, when one was given), and the new one keeps its name.
// Until 2026-12-12 both writers deleted the new file after any failed replace, so after a 1176 or a 1177 neither the old bytes nor the new ones were left
// under the file's name. Now the disk is looked at first: the old file still there means nothing moved, and the new copy goes; the old file gone means
// the move is finished; anything else deletes nothing and names what is there.
//
// THE REPLACE STEP is Windows' ReplaceFileA, unless a test gives its own (PutInPlace_TestsStep) to fail the ways above, which no test can make Windows do.
// And 1177 can come where no backup name is given too (a later save, the settings file): then the old file is under a name Windows chose, which this code
// can't know. The new file is still put in place as above, and the old one is left where Windows put it, never deleted.
//
// THE REPLACE UNDER WAY. A replace is not one step on the disk either: it moves the old file aside, then the new one into its name. A program that ends
// between the two leaves the file under no name of its own, and a close on purpose (oom_guard.h) can end it from any thread, at any moment. So from just
// before a replace to the end of what finishes it (the move after a failed one, the old file's rename to .bak), PutInPlace_UnderWay marks it, and a close
// waits for every replace another thread has under way (PutInPlace_WaitForReplaces), a bounded while, before it ends the program. Never for its own: a
// close that starts inside a replace on its own thread would wait on itself. And a replace that starts once a close has begun is refused
// (PutInPlace_RefuseWhile): it never starts, so nothing is cut.
// Header only, so each program that writes these files, and each test of them, gets the same code with no other file to build.
#pragma once

#include <windows.h>

#include <string.h>

#include <atomic>
#include <string>

#if defined(OPEN_INTENG_LINUX)
// The text of a settings file with one change made, in memory and nothing on the disk (openinteng/platform/linux/stand-ins/windows_calls.cpp); false when the words can't be one line each or the
// result would be bigger than is read back. PutInPlace_WriteSetting uses it on Linux (below).
bool OI_IniTextChanged(const std::string &text, const char *section, const char *key, const char *value, std::string *changed);
bool OI_NewCopyTakesModeOf(HANDLE newCopy, const char *target);   // windows_calls.cpp: the new copy given the mode of the file it will replace, before a byte is written
#endif

namespace host
{
	// The replace step's shape: ReplaceFileA's own arguments and answer, GetLastError set on a failure
	using PutInPlaceStep = BOOL(WINAPI *)(LPCSTR replaced, LPCSTR replacement, LPCSTR backup, DWORD flags, LPVOID exclude, LPVOID reserved);

	// The test's replace step (null: Windows' own). One for the whole program: a static inside an inline function is one object, whichever file asks
	inline PutInPlaceStep &PutInPlace_TestsStep()
	{
		static PutInPlaceStep step = nullptr;
		return step;
	}

	// replacement put in replaced's place in one step, the old file under backup's name when one is given (null: none). False with GetLastError as the
	// replace step left it
	inline bool PutInPlace_Replace(char const *replaced, char const *replacement, char const *backup)
	{
		PutInPlaceStep const step = PutInPlace_TestsStep();
		BOOL const done = step ? step(replaced, replacement, backup, REPLACEFILE_IGNORE_MERGE_ERRORS, nullptr, nullptr) :
		                         ReplaceFileA(replaced, replacement, backup, REPLACEFILE_IGNORE_MERGE_ERRORS, nullptr, nullptr);

		return done != FALSE;
	}

	// A FILE is at the path. A folder there is not the file: after a failed replace, a folder that took the file's name means the old
	// file is gone, and the new copy may be the only one left, so the folder must never pass for "the old file is still there"
	inline bool PutInPlace_IsThere(std::string const &path)
	{
		DWORD const attributes = GetFileAttributesA(path.c_str());

		return attributes != INVALID_FILE_ATTRIBUTES && (attributes & FILE_ATTRIBUTE_DIRECTORY) == 0;
	}

	// A path's last part, the file's own name: these words say names, never folders (the editor's log never holds a player's folders)
	inline std::string PutInPlace_NameOf(std::string const &path)
	{
		size_t const slash = path.find_last_of("\\/");

		return slash == std::string::npos ? path : path.substr(slash + 1);
	}

	// ---- THE REPLACE UNDER WAY (see the top). Nothing here asks for memory: a close calls it.
	//
	// The close's wait, 10 seconds at most: a replace is two renames in one folder, done in milliseconds, and a virus scanner looking at the
	// new file can hold it a few seconds more. One still under way after 10 seconds is stuck (its thread may be waiting on something the
	// closing thread holds), and the close ends the program anyway, naming its files (host_oom_guard_test case 24 holds one for ever)
	DWORD const kPutInPlace_MostWaitMs = 10000;

	// Whether the program is closing on purpose (null: never), set once at the start (editor_main.cpp: OomGuard_Closing). A replace asks it
	// once its mark is up, and is refused when it says yes: so either the close sees the mark and waits for it, or the replace sees the close
	// and never starts (each looks after it has set its own: the replace its mark, the close its closing)
	using PutInPlaceClosing = bool (*)();

	inline PutInPlaceClosing &PutInPlace_RefuseWhile()
	{
		static PutInPlaceClosing closing = nullptr;
		return closing;
	}

	inline bool PutInPlace_Closing()
	{
		PutInPlaceClosing const closing = PutInPlace_RefuseWhile();

		return closing && closing();
	}

	// The marks of the whole program: how many replaces are under way, every thread's, and kSlots slots naming their files (names, never
	// folders) for a close whose wait runs out. A slot is free (0), being written (1) or held (2); a replace that finds none free is still
	// counted, with no words. The words are atomic letters, so a close that reads them while a replace ends reads letters, never half of one.
	// All zero at the start: the one object is a static (PutInPlace_TheMarks)
	struct PutInPlace_Marks
	{
		static int const kSlots = 4;
		static size_t const kWordsSize = 4 * MAX_PATH + 192;

		std::atomic<int> underWay;
		std::atomic<int> state[kSlots];
		std::atomic<char> words[kSlots][kWordsSize];
	};

	inline PutInPlace_Marks &PutInPlace_TheMarks()
	{
		static PutInPlace_Marks marks;
		return marks;
	}

	// How many of the replaces under way are this thread's own
	inline int &PutInPlace_MarksHere()
	{
		thread_local int here = 0;
		return here;
	}

	// text put on the end of a fixed buffer, cut where it ends; with lastPartOnly, only what follows the path's last slash (its file name)
	inline void PutInPlace_AddWords(char *buffer, size_t size, char const *text, bool lastPartOnly)
	{
		size_t used = strnlen(buffer, size);
		char const *from = text ? text : "";

		for (char const *letter = from; lastPartOnly && *letter; letter++)
		{
			from = *letter == '\\' || *letter == '/' ? letter + 1 : from;
		}

		for (size_t i = 0; from[i] && used + 1 < size; i++)
		{
			buffer[used++] = from[i];
		}

		buffer[used < size ? used : size - 1] = 0;
	}

	// Held while a replace is under way: from just before the replace step to the end of what finishes it. target: the file replaced;
	// replacement: the new file put in its place; aside: the name the old file is moved to (null: none given). Their file names are kept in a
	// slot, as the words a close says when the replace may not have finished
	class PutInPlace_UnderWay
	{
	public:
		PutInPlace_UnderWay(char const *target, char const *replacement, char const *aside)
		{
			PutInPlace_Marks &marks = PutInPlace_TheMarks();
			char words[PutInPlace_Marks::kWordsSize] = "";   // made on this thread's stack, then copied into a slot

			PutInPlace_AddWords(words, sizeof(words), "\"", false);
			PutInPlace_AddWords(words, sizeof(words), target, true);
			PutInPlace_AddWords(words, sizeof(words), "\" may not be there: the new file is \"", false);
			PutInPlace_AddWords(words, sizeof(words), replacement, true);
			PutInPlace_AddWords(words, sizeof(words), aside ? "\", and the one before it \"" : "\", and the one before it may be under another name", false);
			PutInPlace_AddWords(words, sizeof(words), aside, true);
			PutInPlace_AddWords(words, sizeof(words), aside ? "\"; keep the one you want as \"" : "; keep the one you want as \"", false);
			PutInPlace_AddWords(words, sizeof(words), target, true);
			PutInPlace_AddWords(words, sizeof(words), "\"", false);

			for (int i = 0; slot < 0 && i < PutInPlace_Marks::kSlots; i++)
			{
				int expected = 0;

				slot = marks.state[i].compare_exchange_strong(expected, 1) ? i : -1;
			}

			if (slot >= 0)
			{
				for (size_t i = 0; i < sizeof(words); i++)
				{
					marks.words[slot][i].store(words[i], std::memory_order_relaxed);
				}

				marks.state[slot].store(2);   // after the letters: a close that sees 2 sees them
			}

			PutInPlace_MarksHere()++;
			marks.underWay++;
		}

		~PutInPlace_UnderWay()
		{
			PutInPlace_Marks &marks = PutInPlace_TheMarks();

			marks.underWay--;
			PutInPlace_MarksHere()--;

			if (slot >= 0)
			{
				marks.state[slot].store(0);
			}
		}

		PutInPlace_UnderWay(PutInPlace_UnderWay const &) = delete;
		PutInPlace_UnderWay &operator=(PutInPlace_UnderWay const &) = delete;

	private:
		int slot = -1;
	};

	inline bool PutInPlace_AnyUnderWay()
	{
		return PutInPlace_TheMarks().underWay.load() > 0;
	}

	// For a close: waits while a replace is under way on another thread (never for this thread's own: it would wait on itself), 10 ms at a
	// time, at most mostMs. True when none of theirs is left; false when the wait ran out with one still under way
	inline bool PutInPlace_WaitForReplaces(DWORD mostMs)
	{
		ULONGLONG const until = GetTickCount64() + mostMs;

		while (PutInPlace_TheMarks().underWay.load() - PutInPlace_MarksHere() > 0)
		{
			if (GetTickCount64() >= until)
			{
				return false;
			}

			Sleep(10);
		}

		return true;
	}

	// For a close: the words of every replace under way ("; and " between two), put on the end of buffer, cut where it ends. A slot whose
	// replace ends while it is read is left out
	inline void PutInPlace_AddUnderWayWords(char *buffer, size_t size)
	{
		PutInPlace_Marks &marks = PutInPlace_TheMarks();
		bool none = true;

		for (int slot = 0; slot < PutInPlace_Marks::kSlots; slot++)
		{
			char words[PutInPlace_Marks::kWordsSize];

			if (marks.state[slot].load() != 2)
			{
				continue;
			}

			for (size_t i = 0; i < sizeof(words); i++)
			{
				words[i] = marks.words[slot][i].load(std::memory_order_relaxed);
			}

			words[sizeof(words) - 1] = 0;
			std::atomic_thread_fence(std::memory_order_acquire);   // the letters read before the second look below

			if (marks.state[slot].load() != 2)
			{
				continue;
			}

			PutInPlace_AddWords(buffer, size, none ? "" : "; and ", false);
			PutInPlace_AddWords(buffer, size, words, false);
			none = false;
		}

		PutInPlace_AddWords(buffer, size, none ? "its files couldn't be named" : "", false);
	}

	// A SMALL FILE WRITTEN OVER IN ONE STEP (the settings file), in two halves: PutInPlace_MakeNewCopy, then PutInPlace_NewCopyIntoPlace
	// (PutInPlace_WriteSmallFile below runs both; PutInPlace_WriteSetting has Windows' own writer change the new copy between them).
	//
	// THE NEW COPY. The bytes go to "<target>.writing", made new (never written through a file or a link already there) and flushed. True: the new copy holds
	// the bytes. False with *why: nothing made.
	// A "<target>.writing" already there is an earlier write's: deleted when target is there (then target holds the file), never when it isn't (then
	// it may be the only copy, as a write Windows stopped halfway leaves it): that is refused, and named. A link of that name is itself deleted, never
	// its target. made (when not null) gets the new copy's numbers on the disk, read through the handle it was made with
	inline bool PutInPlace_MakeNewCopy(char const *target, std::string const &bytes, bool targetThere, std::string *why, BY_HANDLE_FILE_INFORMATION *made = nullptr)
	{
#if defined(OPEN_INTENG_LINUX)
		// A READ-ONLY FILE IS NOT WRITTEN OVER. Linux's rename takes a name over whatever the file's own mode says (only the folder's mode is asked), so the refusal is made here, with words, as the
		// level's save asks the mode itself (OpenLevelFile::MayWriteOver). The mode is the stand-in's own word for it: no write bit at all (GetFileAttributesA). (Added 2026-12-20:
		// tests/linux/put_in_place_linux_test.cpp.)
		if (targetThere)
		{
			DWORD const attributes = GetFileAttributesA(target);

			if (attributes != INVALID_FILE_ATTRIBUTES && (attributes & FILE_ATTRIBUTE_READONLY) != 0)
			{
				*why = "\"" + PutInPlace_NameOf(target) + "\" is read-only, so it is left as it is";
				return false;
			}
		}
#endif

		std::string const newCopy = std::string(target) + ".writing";
		HANDLE out = CreateFileA(newCopy.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);

		if (out == INVALID_HANDLE_VALUE && GetLastError() == ERROR_FILE_EXISTS)
		{
			if (!targetThere)
			{
				*why = "a new copy an earlier write left, \"" + PutInPlace_NameOf(newCopy) + "\", is beside it while the file itself is not there, so it is kept (it may hold "
				       "the only copy): rename it \"" + PutInPlace_NameOf(target) + "\" to keep what it holds, or delete it";
				return false;
			}

			if (DeleteFileA(newCopy.c_str()))
			{
				out = CreateFileA(newCopy.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
			}
		}

		if (out == INVALID_HANDLE_VALUE)
		{
			*why = "its new copy couldn't be made beside it";
			return false;
		}

#if defined(OPEN_INTENG_LINUX)
		// THE NEW COPY IS NEVER WIDER THAN THE FILE IT REPLACES: a private settings file (0600) must not have its new bytes in a file the other users of the machine can read, while they are written or
		// (when the program ends first) for good. The old file's mode is given to the new copy through the open handle, before a byte is written. (Fixed 2026-12-20: tests/linux/put_in_place_linux_test.cpp.)
		if (targetThere)
		{
			OI_NewCopyTakesModeOf(out, target);
		}
#endif

		DWORD wrote = 0;
		bool const all = WriteFile(out, bytes.data(), (DWORD)bytes.size(), &wrote, nullptr) && wrote == bytes.size() && FlushFileBuffers(out) &&
		                 (!made || GetFileInformationByHandle(out, made));

		CloseHandle(out);

		if (!all)
		{
			DeleteFileA(newCopy.c_str());
			*why = "its new copy couldn't be written";
			return false;
		}

		return true;
	}

	// THE NEW COPY PUT IN PLACE: "<target>.writing" into target's place, replaced when targetThere (target was there when it was read), else moved there
	// (a move that never replaces). True: target holds the new copy. False with *why, and either target as it was and the new copy deleted (*filesLeft
	// false), or, when Windows stopped halfway (*filesLeft true), NOTHING deleted and *why naming the new copy beside it
	inline bool PutInPlace_NewCopyIntoPlace(char const *target, bool targetThere, std::string *why, bool *filesLeft)
	{
		std::string const newCopy = std::string(target) + ".writing";

		*filesLeft = false;

		// no file there before: a move that never replaces; if it fails there is no old file to lose, and the bytes are still the caller's
		if (!targetThere)
		{
			if (MoveFileExA(newCopy.c_str(), target, MOVEFILE_WRITE_THROUGH))
			{
				return true;
			}

			DeleteFileA(newCopy.c_str());
			*why = "Windows wouldn't put the new copy in its place";
			return false;
		}

		// the replace under way, to the end of what finishes it: a close waits for it, and one that came first refuses it (the file as it was)
		PutInPlace_UnderWay const underWay(target, newCopy.c_str(), nullptr);

		if (PutInPlace_Closing())
		{
			DeleteFileA(newCopy.c_str());
			*why = "the editor is closing on purpose, and nothing is written over on the way out";
			return false;
		}

		if (PutInPlace_Replace(target, newCopy.c_str(), nullptr))
		{
			return true;
		}

		// THE REPLACE FAILED: the error first, then the disk looked at, before anything is deleted
		DWORD const error = GetLastError();
		std::string const code = " (Windows error " + std::to_string((unsigned long)error) + ")";

		if (PutInPlace_IsThere(target))
		{
			DeleteFileA(newCopy.c_str());   // nothing moved (1175, or 1176 with a backup name): the old file is there, so the new copy is only the caller's bytes
			*why = "Windows wouldn't put the new copy in its place" + code;
			return false;
		}

		if (PutInPlace_IsThere(newCopy) && MoveFileExA(newCopy.c_str(), target, MOVEFILE_WRITE_THROUGH))
		{
			return true;   // the old file gone (1176, 1177): the move is finished
		}

		*filesLeft = true;
		*why = "Windows stopped halfway putting the new copy in its place" + code + ", so nothing was deleted: " +
		       (PutInPlace_IsThere(newCopy) ? "the new copy is \"" + PutInPlace_NameOf(newCopy) + "\" beside it; rename it \"" + PutInPlace_NameOf(target) + "\" to use it" :
		                                      std::string("the new copy is not beside it either"));
		return false;
	}

	// The two halves, for bytes the caller has whole (the first launch's DataFolder=, first_launch_screen.cpp)
	inline bool PutInPlace_WriteSmallFile(char const *target, std::string const &bytes, bool targetThere, std::string *why, bool *filesLeft)
	{
		*filesLeft = false;

		return PutInPlace_MakeNewCopy(target, bytes, targetThere, why) && PutInPlace_NewCopyIntoPlace(target, targetThere, why, filesLeft);
	}

	// The words of the last setting that couldn't be kept with files left beside the settings file (Windows stopped halfway putting its new copy in place):
	// the editor says them on its status line and in its log at its next frame (editor_main.cpp), whichever of its places wrote the setting. Empty: none.
	// One for the whole program
	inline std::string &PutInPlace_SettingsLeftWords()
	{
		static std::string words;
		return words;
	}

	// The most a settings file may hold to be read whole: the editor's is a few hundred bytes, and a bigger one is not taken for it (input is hostile)
	size_t const kPutInPlaceMostSettingsBytes = 1 << 20;

	// A SETTING KEPT IN THE SETTINGS FILE (AVP_OpenInteng.ini), by Windows' own writer, pointed at a new copy (2026-12-12, Tao 1). WritePrivateProfileStringA
	// rewrites the file it is given in place, and Windows promises no single step for it: a crash or a power cut in the middle could leave the settings
	// file without DataFolder=, and the editor would then start as on its first launch. Now the file itself is only ever replaced whole:
	//   1. its bytes are read whole, and go to its new copy, "<file>.writing" (PutInPlace_MakeNewCopy above: made new and flushed; an earlier write's copy
	//      is deleted only when the file is there);
	//   2. Windows' writer puts the key in the NEW COPY, and the call with nothing but the file's name writes out Windows' cache of it;
	//   3. the new copy is checked to be the very file made in step 1 (its numbers on the disk). If it went in the meantime (another editor writing the
	//      same settings file deletes a copy it finds there), Windows' writer made a new file of that name holding this one key alone, which must never
	//      take the settings file's place: then nothing is put in place, and that file is left for the next write to clear.
	//      What this check doesn't close: with THREE writers at once, one could pass it, a second delete its checked copy, and a third's Windows writer
	//      make that name anew with one key (in the instant between the second's delete and the second's own copy), which the first then puts in place.
	//      Two writers can't. The one that finds the other's copy deletes it, then makes its own (CREATE_NEW), and in the instant between, the other's
	//      Windows writer (its step 2) can make that name anew with one key; but then the deleter's CREATE_NEW fails, so it refuses and touches
	//      nothing, and the other's check here refuses too: that one-key file is never put in place, and only a third writer, past this check
	//      already, could put it there. What two at once can do is lose one writer's own key while it says it was kept (the other's whole copy,
	//      made before that key, put in place); the file stays whole, as when Windows' writer wrote the file itself. Writers at once need sign-ins:
	//      one_editor.h lets one editor run per program folder IN EACH SIGN-IN (its name is in Windows' "Local\" space), and the settings file is
	//      that folder's own, so one sign-in's writes come one after another. The gap needs three sign-ins on one computer writing settings into
	//      one program folder in the same instant;
	//   4. the new copy is flushed to the disk and put in the file's place in one step (PutInPlace_NewCopyIntoPlace above).
	// With no file there, Windows' writer makes the copy with this key, and it is moved into place, as the writer made the file itself before.
	// file must be a whole path (a drive, or a network share, never one of Windows' device names): anything else is refused before anything is read or made.
	// True: the file holds the key. False with *why (the file's name, never its folder): the file as it was and nothing left beside it (or, when step 3
	// couldn't use the new copy as the one it made, that copy left beside it for the next write to clear), or (*filesLeft)
	// Windows stopped halfway, NOTHING deleted, and *why naming the new copy; those words are also kept in PutInPlace_SettingsLeftWords
	inline bool PutInPlace_WriteSetting(char const *file, char const *section, char const *key, char const *value, std::string *why, bool *filesLeft)
	{
		*filesLeft = false;

		if (!file || !file[0] || !section || !key || !value)
		{
			*why = "no settings file or setting was named";
			return false;
		}

		std::string const named = "the setting " + std::string(key) + " couldn't be kept in \"" + PutInPlace_NameOf(file) + "\": ";

		// A WHOLE PATH ONLY: a drive and a backslash ("C:\"), or another computer's share ("\\server\share\..."): an editor run from a share keeps its
		// settings file there. Windows' writer looks a bare or relative name up in the Windows folder, while the copy and the replace here look it up in
		// the current folder, so the two halves would touch two different files (input is hostile: the editor itself always gives a whole path). "C:/" is
		// refused too: Windows doesn't say how its writer reads a forward slash. And Windows' own device names, "\\.\" and "\\?\", are refused before
		// step 1 opens anything, as the game's rule for its data folder refuses them (avpx save_folder.h). Each letter is read only after the one before
		// it was seen to be there, so a short name is never read past its end
		bool const drive = ((file[0] >= 'A' && file[0] <= 'Z') || (file[0] >= 'a' && file[0] <= 'z')) && file[1] == ':' && file[2] == '\\';
		bool const share = file[0] == '\\' && file[1] == '\\' && file[2] != '.' && file[2] != '?';
#if defined(OPEN_INTENG_LINUX)
		// On Linux a whole path is one that begins at the root: "/" and a name. (Until 2026-12-20 only the Windows two were taken, so no setting the Linux editor keeps was ever written:
		// every one was refused as "not a whole path". tests/linux/put_in_place_linux_test.cpp.) A name that begins "//" is refused as the Windows share's twin is not here.
		bool const root = file[0] == '/' && file[1] != '/' && file[1] != '\0';
#else
		bool const root = false;
#endif

		if (!drive && !share && !root)
		{
			*why = named + "the settings file isn't named by a whole path (a drive, a network share or, on Linux, a path from the root), so nothing is written";
			return false;
		}

		// 1. the file's bytes (none when it isn't there), read only while no other program has it open to write
		std::string bytes;
		bool const there = PutInPlace_IsThere(file);

#if defined(OPEN_INTENG_LINUX)
		// A SETTINGS FILE THAT IS A LINK IS NOT READ THROUGH. Its bytes would be read from the file the link points at (any file of the user's of up to 1 MiB: a key, a password store), and put, with the
		// setting, into a plain file of the settings file's own name, readable by others. A link is refused with words, as the editor's two readers of the same file refuse it; a link put there since the
		// look (a race) is refused by the open itself: FILE_FLAG_OPEN_REPARSE_POINT is O_NOFOLLOW on Linux. (Fixed 2026-12-20: tests/linux/put_in_place_linux_test.cpp.)
		if (there)
		{
			DWORD const kind = GetFileAttributesA(file);

			if (kind != INVALID_FILE_ATTRIBUTES && (kind & FILE_ATTRIBUTE_REPARSE_POINT) != 0)
			{
				*why = named + "the settings file is a link (a shortcut to another file): it is never read through or written, so it is as it was; make it a plain file to keep settings";
				return false;
			}
		}

		DWORD const readFlags = FILE_ATTRIBUTE_NORMAL | FILE_FLAG_OPEN_REPARSE_POINT;
#else
		DWORD const readFlags = FILE_ATTRIBUTE_NORMAL;
#endif

		if (there)
		{
			HANDLE const in = CreateFileA(file, GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, readFlags, nullptr);
			LARGE_INTEGER size;
			DWORD got = 0;
			bool read = in != INVALID_HANDLE_VALUE && GetFileSizeEx(in, &size) && size.QuadPart >= 0 && size.QuadPart <= (LONGLONG)kPutInPlaceMostSettingsBytes;

			if (read && size.QuadPart > 0)
			{
				bytes.resize((size_t)size.QuadPart);
				read = ReadFile(in, &bytes[0], (DWORD)bytes.size(), &got, nullptr) && got == bytes.size();
			}

			if (in != INVALID_HANDLE_VALUE)
			{
				CloseHandle(in);
			}

			if (!read)
			{
				*why = named + "it couldn't be read whole (another program writing it, or over 1 MiB), so it is as it was";
				return false;
			}
		}

#if defined(OPEN_INTENG_LINUX)
		// ON LINUX the key is put in the bytes IN MEMORY (OI_IniTextChanged, the same edit the settings call makes), and the whole result is put in place by the two halves above: the new copy made
		// and flushed, then swapped in one step. Windows' way (its writer pointed at the new copy, then the copy's numbers checked) needs a writer that changes the copy IN PLACE; the Linux call
		// writes a new file and moves it over (never half a file), which is a new file for the check, so it could never pass. (Until 2026-12-20 no setting was kept on Linux at all.
		// tests/linux/put_in_place_linux_test.cpp.) Nothing is written but the one new copy, so there is no gap for another writer to put a one-key file in.
		std::string changed;

		if (!OI_IniTextChanged(bytes, section, key, value, &changed))
		{
			*why = named + "the setting can't be written as one line of a settings file, or the file would be bigger than is read back, so it is as it was";
			return false;
		}

		if (PutInPlace_WriteSmallFile(file, changed, there, why, filesLeft))
		{
			return true;
		}

		*why = named + *why;

		if (*filesLeft)
		{
			PutInPlace_SettingsLeftWords() = *why;
		}

		return false;
#endif

		BY_HANDLE_FILE_INFORMATION made;

		if (!PutInPlace_MakeNewCopy(file, bytes, there, why, &made))
		{
			*why = named + *why;
			return false;
		}

		// 2. the key in the new copy, by Windows' own writer
		std::string const newCopy = std::string(file) + ".writing";
		bool const written = WritePrivateProfileStringA(section, key, value, newCopy.c_str()) != FALSE;

		WritePrivateProfileStringA(nullptr, nullptr, nullptr, newCopy.c_str());

		// 3. the very file made in step 1, opened to be flushed or deleted through this handle (so a file put there in the meantime is never the one deleted).
		// What the numbers prove: on NTFS, the volume's serial number and the file's index name one file. On ReFS this 64-bit index isn't promised to be
		// unique, and on FAT and some network shares it can be 0 or change, so there the check proves less; it is never worse than no check. And a program
		// that could swap this copy in the settings file's folder could write the settings file itself
		HANDLE const again = CreateFileA(newCopy.c_str(), GENERIC_WRITE | DELETE, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
		BY_HANDLE_FILE_INFORMATION now;
		bool const opened = again != INVALID_HANDLE_VALUE;
		bool const looked = opened && GetFileInformationByHandle(again, &now);
		bool const same = looked && now.dwVolumeSerialNumber == made.dwVolumeSerialNumber && now.nFileIndexHigh == made.nFileIndexHigh &&
		                  now.nFileIndexLow == made.nFileIndexLow;
		bool const flushed = same && written && FlushFileBuffers(again);

		if (same && !flushed)
		{
			FILE_DISPOSITION_INFO gone = { TRUE };

			SetFileInformationByHandle(again, FileDispositionInfo, &gone, sizeof(gone));   // ours, made in step 1: deleted as the handle closes
		}

		if (again != INVALID_HANDLE_VALUE)
		{
			CloseHandle(again);
		}

		if (!opened)
		{
			*why = named + "its new copy \"" + PutInPlace_NameOf(newCopy) + "\" couldn't be opened again as the copy that was made (another program may be "
			       "holding it), so it isn't used: the file is as it was, and that copy is left beside it for the next write to clear";
			return false;
		}

		if (!looked)
		{
			*why = named + "its new copy \"" + PutInPlace_NameOf(newCopy) + "\" couldn't be checked to be the copy that was made, so it isn't used: the file is "
			       "as it was, and that copy is left beside it for the next write to clear";
			return false;
		}

		if (!same)
		{
			*why = named + "its new copy \"" + PutInPlace_NameOf(newCopy) + "\" was changed by something else while the key was written in it, so it isn't used: the "
			       "file is as it was";
			return false;
		}

		if (!flushed)
		{
			*why = named + "Windows couldn't write the key into its new copy, so the file is as it was";
			return false;
		}

		// 4. into the file's place, in one step
		if (PutInPlace_NewCopyIntoPlace(file, there, why, filesLeft))
		{
			return true;
		}

		*why = named + *why;

		if (*filesLeft)
		{
			PutInPlace_SettingsLeftWords() = *why;
		}

		return false;
	}
}
