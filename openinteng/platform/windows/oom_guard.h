// oom_guard.h: THE OUT-OF-MEMORY GUARD at the editor's ways in (its design accepted 2026-12-12).
// Written 2026-12-12 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// WHY. When memory runs out, C++'s new throws std::bad_alloc. Before this guard nothing caught it at the top: one that came out of an edit closed
// the editor through std::terminate, with nothing in its log and nothing on screen (a crash is a security bug: Tao 1).
//
// WHAT IT DOES. Every way Windows has into the editor's code catches what comes out:
//   - an action that is PROVEN to leave the level as it was says no in words and the editor goes on (OomGuard_Refusable, below). Proven twice:
//     by reading (the action is wrapped only where reading shows nothing is changed before the step that may throw) and at run time (the level
//     the action edits, which it names, is the same object, holds the same open and the same swap of it (its LevelIdentity), and its Changes() are what they
//     were: every change to its bytes moves one of them). One inside another, only the outermost decides;
//   - anything else CLOSES ON PURPOSE (OomGuard_Close): one line in the log, the words on screen, exit code 3. Nothing is ever saved on the way
//     out, so the level file is as it was last saved. The editor never goes on with a level that may be half-changed. A save whose replace
//     is under way on another thread is waited for first, at most 10 seconds (put_in_place.h), so the close never leaves a file under no name
//     of its own; a second line says whether it finished, and names its files when it may not have.
// It asks for no memory when it acts: its words are fixed text, its line is put together in a fixed buffer and written with its own handle to
// the log, and its first step gives back THE RESERVE (8 MiB set aside at the start) so that what comes after it has room.
// Not caught here: a bounds check of the hardened standard library (it ends the program at once, by design) and a crash in the processor's own
// terms (an access violation): those are bugs of another kind, and go on to the game's crash writer (logString.cpp) and Windows' error report.
// Nor, yet, the game's own allocator (our_mem.cpp), which never throws: out of memory it shows "AvP Error" and calls exit (the design review's M1).
#pragma once

#include <stdint.h>

#include <new>
#include <string>

class OpenLevelFile;   // openinteng/engine/files/level_file.h

namespace host
{
	// At the top of main, before anything else is made: THE RESERVE set aside, and the two process-wide catches for what no catch of ours sees
	// (abort's signal, which std::terminate raises on any thread, the game's included; and a C++ exception that leaves a thread of Windows' own
	// making, which ends nowhere near std::terminate). In a Release build abort() with no handler, or one that returns, ends in __fastfail
	// (0xC0000409 and a Windows error report, no line): this handler never returns. The C runtime sets abort's handler back to its default
	// just before calling it, so the handler sets itself again first: a second abort while the first is closing comes back to it and ends at
	// once, exit 3, with one line that says so. And abort's Windows error report is turned off here, so an abort that comes before the
	// handler is set again ends with a plain exit 3, never with __fastfail and a report (a report can carry the player's folders away)
	void OomGuard_Start();

	// Once the log is open (after its first line): the guard's own handle to it, opened the way the log opens it (shared, adding at the end), so
	// that a close can write its line with no memory at all. Nothing is written with no log path given. The crash filter is NOT set again
	// here: the game's log writer sets its own at the log's first line (logString.cpp, WriteLogBeforeCrash), over the guard's, and hands every
	// crash on to it. Set again, the two would hand an access violation to each other for ever
	void OomGuard_LogTo(std::string const &logPath);

	// With nobody at the screen (a test run, nobody_watching.h): a close shows no box, only its line
	void OomGuard_NobodyWatching(bool nobody);

	// Whether a close is under way: the window procedure then does nothing of its own (its box's messages go to Windows' default), so that
	// nothing reads a level that may be half-changed while the box is up
	bool OomGuard_Closing();

	// At each way in: THE RESERVE taken again when a refusal gave it back (no harm when it can't be: the next close needs no memory)
	void OomGuard_TakeTheReserveAgain();

	// Whether THE RESERVE is held now (the guard's own test asks: a refusal gives it back, the next way in takes it again)
	bool OomGuard_HoldsTheReserve();

	// ---- CLOSE ON PURPOSE. Never returns: the line, the wait for a save under way (put_in_place.h), the words on screen (unless nobody is at the
	// screen), ExitProcess(3). where: the way in (fixed text). A close called while a close is under way exits once that wait is done
	enum class OomClose
	{
		OutOfMemory,     // a bad_alloc that nothing proved safe to refuse
		Unexpected,      // any other exception: never go on after something nobody expected
		Aborted,         // std::terminate or abort, on any thread
		LevelHalfMade,   // OpenLevelFile::CantPutBack: an edit couldn't put the level back as it was
	};

	[[noreturn]] void OomGuard_Close(OomClose why, char const *where);

	// THE NOTE a close adds to its words while this lives, for something the close leaves behind that isn't the level (Export map's half-made
	// folder): the words and the path are copied into fixed buffers now, so the close needs no memory for them. The path goes on screen only,
	// never into the log (the log never holds the player's folders: log_files.h). One note at a time: a newer one replaces an older one
	class OomCloseNote
	{
	public:
		OomCloseNote(char const *words, char const *path);
		~OomCloseNote();

		OomCloseNote(OomCloseNote const &) = delete;
		OomCloseNote &operator=(OomCloseNote const &) = delete;

	private:
		int unwindingAtStart;
	};

	// ---- REFUSE AND GO ON. A level's three counters: which open it is and which swap of it (its LevelIdentity, level_file.h) and its count of edits (0 when there is no level)
	void OomGuard_Counters(OpenLevelFile *level, uint64_t *open, uint64_t *swap, unsigned *changes);

	// A bad_alloc came out of action's body: when *watched is the same level object with the same counters, the refusal's words are set
	// (OomGuard_Refusal) and false comes back; otherwise the editor closes on purpose and this never returns. action: fixed text, for the words
	bool OomGuard_RefusedNow(char const *action, OpenLevelFile *const *watched, OpenLevelFile *levelBefore, uint64_t openBefore, uint64_t swapBefore,
	                         unsigned changesBefore);

	// How many OomGuard_Refusable are running now, one inside another (change: +1 at a start, -1 at an end, 0 to ask)
	int OomGuard_RefusableDepth(int change);

	// body() run as one action the editor may refuse when memory runs out. ONLY around an action whose reading shows that nothing (the level, the
	// editor's own copies that later go into it, a file on the disk) is changed before the step that may throw, and with no try of anyone else's
	// between it and the way in: each place it wraps is reviewed.
	// watched: where the editor keeps the level the action edits (&editedLevel for most; Hierarchy mode's edits go to its model file instead:
	// the place of the object they change, the design review's M3), read when the action begins and when it is refused, so a level swapped in meanwhile
	// is seen. One inside another (a refusable action that runs another), the inner one lets the bad_alloc go on and THE OUTERMOST DECIDES:
	// only it knows whether its level changed before the inner one began (M5).
	// True: the body ran to its end. False: it was refused, nothing changed, and the status line will say so
	template <typename Body>
	bool OomGuard_Refusable(char const *action, OpenLevelFile *const *watched, Body &&body)
	{
		OpenLevelFile *const level = watched ? *watched : nullptr;
		uint64_t open = 0, swap = 0;
		unsigned changes = 0;

		OomGuard_Counters(level, &open, &swap, &changes);

		struct Depth
		{
			Depth() { OomGuard_RefusableDepth(1); }
			~Depth() { OomGuard_RefusableDepth(-1); }
		} const depth;

		try
		{
			body();
			return true;
		}
		catch (std::bad_alloc const &)
		{
			if (OomGuard_RefusableDepth(0) > 1)
			{
				throw;   // inside another: the outermost decides
			}

			return OomGuard_RefusedNow(action, watched, level, open, swap, changes);
		}
	}

	// The words of the last refusal, for the status line (fixed text in the guard's own buffer), while they wait to be shown: null when none
	// wait. Once the status line holds them, OomGuard_RefusalShown: until then they are given again at every frame (showing them asks for memory)
	char const *OomGuard_Refusal();
	void OomGuard_RefusalShown();
}
