// oom_sweep.h: THE ALLOCATION-FAILURE SWEEP, the counting allocator and the loop that the sweep programs (tests/host_oom_*_test.cpp) run over the editor's actions.
// Written 2026-12-12 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// WHY. When a computer runs out of memory, C++'s new throws std::bad_alloc. The editor catches nothing on the way out of an edit, so one
// bad_alloc that comes out of an action closes the editor (a crash is a security bug: Tao 1). Each action must instead finish, or say no in
// words with the level and the disk as they were.
//
// HOW. This file replaces the program's operator new. While a run is ARMED it counts every block asked for, and it refuses exactly one: the
// Nth (new throws std::bad_alloc, the nothrow forms give null), as a computer out of memory would. The sweep runs an action once with nothing
// refused, to count its blocks (T), then again for N = 1, 2, ... T, each time with the Nth block refused, and checks every run:
//   - nothing may come out of the action: a bad_alloc, or any other exception, FAILS;
//   - the action said Done: it passes (it got round the missing block);
//   - the action said no: it passes only when it said why in words, and the level (the bytes the next save would write, whether one is open,
//     whether it is marked changed) and every file in the folders it may write in are exactly as they were before the run;
//   - the action did half (a result that says part of it was made): FAILS.
// The run with N = T + 1 must end Done without reaching its Nth block: that shows the sweep reached the action's last block.
// EACH RUN PROVES IT REFUSED ITS OWN BLOCK. Counting alone refuses the block at place N, whichever it is: if a run asked for one block more or
// fewer before it than the dry run did, another block than the dry run's Nth would be refused, and the run would still pass. So the dry run
// that gives T keeps, for every place N, a fingerprint of the path to it (the caller of every block from the first to the Nth, in order; not
// the sizes, see PathWith),
// and each run makes the same fingerprint as it counts: at its refused block the two must be the same, or the run FAILS, saying so.
// THE STARTS. Every run, the dry runs too, starts (a new start: a new level, the folders as they start), takes its Look, then runs.
// REFUSE AND GO ON. A run the action refused cleanly (in words, with the level and the files as they were) is followed at once by the same
// action with nothing refused, from the world the refusal left, and that must be Done. A refusal that leaves something behind that breaks
// the next try (a count left up, a file left open) FAILS there, at the run that left it: "refuse and go on" has to really go on.
// EACH SWEEP IN A PROCESS OF ITS OWN (SweepInItsOwnProcess, at the end): what one sweep leaves behind in the program can't spoil the runs
// of the sweeps after it, so each one's failures are its own.
//
// ONE PROGRAM ONLY. This file DEFINES the program's operator new and delete: include it in exactly one .cpp of a test program.
//
// WHAT IT CAN'T SEE (said in plan-oom-sweep's section 4 too): malloc, calloc and realloc (with /MD they are the C library's own, which a
// program can't replace), HeapAlloc or VirtualAlloc called directly, and COM's own memory (Windows' picture decoders). Only operator new is
// counted, which is what the editor's own code and the standard library's containers use.
#pragma once

#include <windows.h>
#include <intrin.h>     // _ReturnAddress: the caller of each block, for its path's fingerprint
#include <malloc.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <atomic>
#include <exception>
#include <functional>
#include <memory>
#include <new>
#include <string>
#include <utility>
#include <vector>

#include "level_file.h"

namespace oom
{
	// ---- NO WINDOWS ERROR REPORT, EVER (ruled 2026-12-12: a report can carry paths that hold the user's name off the machine). Called first in
	// every program of these tests, and in every child one runs:
	//   - abort() with no handler of its own would end in __fastfail and a report in a Release build (the UCRT's abort.cpp): with
	//     _CALL_REPORTFAULT off it ends with exit code 3 instead, and with _WRITE_ABORT_MSG off it shows no box;
	//   - the C library's answer to a bad argument (_invoke_watson) is a __fastfail too: here it ends the program with exit code 10;
	//   - an exception that nothing catches ends it with exit code 9: this filter is set before anything else's, so any filter set after it
	//     (the out-of-memory guard's) passes on to it what it doesn't take.
	// What is left: the hardened standard library's bounds check and /GS end in __fastfail by design, and only a memory-safety bug reaches them.
	UINT const kExitBadArgument = 10;
	UINT const kExitNothingCaught = 9;

	inline void __cdecl BadArgument(wchar_t const *, wchar_t const *, wchar_t const *, unsigned int, uintptr_t)
	{
		ExitProcess(kExitBadArgument);
	}

	inline LONG WINAPI NothingCaught(EXCEPTION_POINTERS *)
	{
		ExitProcess(kExitNothingCaught);
	}

	inline void NoErrorReports()
	{
		_set_abort_behavior(0, _CALL_REPORTFAULT | _WRITE_ABORT_MSG);
		_set_invalid_parameter_handler(BadArgument);
		SetUnhandledExceptionFilter(NothingCaught);
		SetErrorMode(GetErrorMode() | SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);   // the modes already set kept (every_test.h's SEM_NOOPENFILEERRORBOX)
	}

	// A sweep program stopped by abort (std::terminate: an exception out of a destructor or a noexcept function, under a refused block) says
	// so in a line the runner counts, instead of ending with no word
	inline void __cdecl SayAborted(int)
	{
		fputs("  FAILED  the program was stopped by abort (std::terminate: an exception came out of a destructor or a noexcept function)\n", stdout);
		fflush(stdout);
		ExitProcess(3);
	}

	// ---- THE COUNT. armed: whether blocks are counted now; counted: the blocks asked for since Ready; refuseAt: the one refused (0: none);
	// refused: whether that one was asked for (and so refused) in this run. Atomic, so a block asked for on another thread is counted too.
	static std::atomic<bool> armed(false);
	static std::atomic<size_t> counted(0);
	static std::atomic<size_t> refuseAt(0);
	static std::atomic<bool> refuseFrom(false);
	static std::atomic<bool> refused(false);

	// More blocks than this in one action is no action the editor has: the sweep stops and says so
	size_t const kMostBlocks = 2000000;

	// ---- THE PATH TO EACH BLOCK (see the top: each run proves it refused its own block). A fingerprint (FNV-1a, 64 bits) of the caller of
	// every block counted so far, in order. The sizes are left out on purpose: a size can change with the data while the path doesn't. The
	// game's loader is given a private copy named "AVP_OpenInteng-<process>-<count>.rif" (level_file.cpp, PrivateCopy), and the count goes up
	// by one at every load, so that name's block is a byte longer from the 10th load on (and the 100th, ...): the same block from the same
	// place, in a run that is the dry run's in every other way. A block more or fewer still changes the callers' order.
	// pathAt is the dry run's at each place (pathAt[N - 1] for block N, pathKept of them), in memory of the test's own that is never counted
	// (VirtualAlloc, made by the first sweep); keepThePath says this run is the dry run that keeps it
	uint64_t const kPathStart = 14695981039346656037ull;
	static uint64_t *pathAt = nullptr;
	static size_t pathKept = 0;
	static std::atomic<bool> keepThePath(false);
	static std::atomic<uint64_t> pathNow(kPathStart);
	static std::atomic<bool> refusedItsOwn(false);   // the refused block's path was the dry run's at its place

	inline uint64_t PathWith(uint64_t path, void const *caller)
	{
		uint64_t const part = (uint64_t)(uintptr_t)caller;

		for (int shift = 0; shift < 64; shift += 8)
		{
			path ^= (part >> shift) & 0xFF;
			path *= 1099511628211ull;
		}

		return path;
	}

	// THE TWO MODES. One: only the N-th block is refused, and every block after it is given (a short shortage). From: the N-th block and every
	// one after it are refused until the action returns (memory gone for good, as it is when the computer really runs out; even the words of a
	// refusal can't be made then). Both gate: anything coming out of the action in either one fails
	enum class Mode
	{
		One,
		From,
	};

	inline char const *ModeWords(Mode mode)
	{
		return mode == Mode::One ? "one block refused" : "every block from the refused one on refused";
	}

	// The next run counts from 0 and refuses its n-th block (0: none), and in Mode::From every one after it. It isn't armed yet: the action
	// arms itself around the editor's call
	inline void Ready(size_t n, Mode mode)
	{
		armed = false;
		counted = 0;
		refuseAt = n;
		refuseFrom = mode == Mode::From;
		refused = false;
		refusedItsOwn = false;
		pathNow = kPathStart;
	}

	// THE WINDOW: armed while it lives, around the editor's own call and nothing else, so the test's own words and arguments are never
	// counted and never the block refused. Its end disarms, even when an exception comes out of the call
	class Window
	{
	public:
		Window()
		{
			armed = true;
		}

		~Window()
		{
			armed = false;
		}

		Window(Window const &) = delete;
		Window &operator=(Window const &) = delete;
	};

	// Whether this block is the one to refuse: counted only while armed, and its path's fingerprint made (kept, in the dry run that keeps it)
	inline bool RefuseThisOne(void const *caller)
	{
		if (!armed.load())
		{
			return false;
		}

		size_t const number = ++counted;
		size_t const at = refuseAt.load();
		uint64_t const path = PathWith(pathNow.load(), caller);

		pathNow = path;

		if (keepThePath.load() && pathAt && number <= kMostBlocks)
		{
			pathAt[number - 1] = path;
		}

		if (at != 0 && (number == at || (refuseFrom.load() && number > at)))
		{
			if (number == at)
			{
				refusedItsOwn = pathAt && at <= pathKept && pathAt[at - 1] == path;
			}

			refused = true;
			return true;
		}

		return false;
	}

	// A block, or null when it is the one refused. A block of 0 bytes is asked as 1, as the standard says new must give a unique address.
	// caller: where the operator new that asks was called from (its path's fingerprint)
	inline void *Take(size_t bytes, void const *caller)
	{
		return RefuseThisOne(caller) ? nullptr : HeapAlloc(GetProcessHeap(), 0, bytes ? bytes : 1);
	}

	inline void *TakeAligned(size_t bytes, std::align_val_t alignment, void const *caller)
	{
		return RefuseThisOne(caller) ? nullptr : _aligned_malloc(bytes ? bytes : 1, (size_t)alignment);
	}

	inline void GiveBack(void *block) noexcept
	{
		if (block)
		{
			HeapFree(GetProcessHeap(), 0, block);
		}
	}

	// ---- A LEVEL LEFT HALF-MADE. OpenLevelFile::CantPutBack is called when an edit couldn't put the level back as it was; the editor's handler
	// closes it then. This one notes the edit's name (in a fixed buffer: no block asked for) and comes back, so bad_alloc is thrown, as level_file.h
	// says. With one block refused per run, the put-back's own blocks are all given, so this should never be called: when it is, the run says so
	static char halfMadeBy[160] = "";

	inline void NoteHalfMade(char const *edit)
	{
		size_t i = 0;

		for (; edit && edit[i] && i + 1 < sizeof(halfMadeBy); i++)
		{
			halfMadeBy[i] = edit[i];
		}

		halfMadeBy[i] = 0;
	}

	// ---- WHAT A RUN ENDED IN, as the action says it
	enum class End
	{
		Done,      // the action was made
		Refused,   // the action said no
		Partly,    // the action said part of it was made
	};

	struct Ended
	{
		End end = End::Refused;
		std::string why;
	};

	// ---- WHAT IS LOOKED AT before and after each run
	struct Looked
	{
		bool open = false;               // a level is open
		bool built = false;              // its bytes could be made (BuildLevel)
		std::vector<char> level;         // the level as the next save would write it
		bool changed = false;            // it is marked changed (HasChanges)
		std::vector<std::pair<std::string, std::vector<char>>> files;   // every file and folder under the watched folders: its path, its bytes
	};

	// A file's bytes. Never named after a Windows call (see host_bitmap_edit_test's BytesOfFile: Snyk Code joins functions by their names)
	inline bool BytesOfFile(std::string const &path, std::vector<char> *bytes)
	{
		FILE *f = fopen(path.c_str(), "rb");

		if (!f)
		{
			return false;
		}

		bytes->clear();

		char block[4096];
		size_t got;

		while ((got = fread(block, 1, sizeof(block), f)) > 0)
		{
			bytes->insert(bytes->end(), block, block + got);
		}

		fclose(f);
		return true;
	}

	// Every file and folder below folder, each with its whole path (a folder's ends in a backslash and has no bytes). A link or other reparse
	// point is listed, never followed
	inline void FilesBelow(std::string const &folder, std::vector<std::pair<std::string, std::vector<char>>> *files)
	{
		WIN32_FIND_DATAA found;
		HANDLE const walk = FindFirstFileA((folder + "\\*").c_str(), &found);

		if (walk == INVALID_HANDLE_VALUE)
		{
			return;
		}

		do
		{
			std::string const name = found.cFileName;

			if (name == "." || name == "..")
			{
				continue;
			}

			std::string const path = folder + "\\" + name;
			bool const isFolder = (found.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0;
			bool const isLink = (found.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) != 0;

			if (isFolder)
			{
				files->push_back({ path + "\\", std::vector<char>() });

				if (!isLink)
				{
					FilesBelow(path, files);
				}
			}
			else
			{
				std::vector<char> bytes;

				files->push_back({ path, BytesOfFile(path, &bytes) ? bytes : std::vector<char>{ 'u', 'n', 'r', 'e', 'a', 'd' } });
			}
		} while (FindNextFileA(walk, &found));

		FindClose(walk);
	}

	// Everything below folder deleted. A link or other reparse point is deleted itself, never followed, so nothing outside folder is touched
	inline void DeleteBelow(std::string const &folder)
	{
		WIN32_FIND_DATAA found;
		HANDLE const walk = FindFirstFileA((folder + "\\*").c_str(), &found);

		if (walk == INVALID_HANDLE_VALUE)
		{
			return;
		}

		do
		{
			std::string const name = found.cFileName;

			if (name == "." || name == "..")
			{
				continue;
			}

			std::string const path = folder + "\\" + name;

			if ((found.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0)
			{
				if ((found.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) == 0)
				{
					DeleteBelow(path);
				}

				RemoveDirectoryA(path.c_str());
			}
			else
			{
				SetFileAttributesA(path.c_str(), FILE_ATTRIBUTE_NORMAL);
				DeleteFileA(path.c_str());
			}
		} while (FindNextFileA(walk, &found));

		FindClose(walk);
	}

	// folder made empty: only a folder strictly inside root (the test's own scratch folder, given_paths.h) is ever emptied; any other is
	// refused. True when it is there and empty afterwards
	inline bool EmptyFolder(std::string const &root, std::string const &folder)
	{
		bool const inside = !root.empty() && folder.size() > root.size() + 1 && _strnicmp(folder.c_str(), root.c_str(), root.size()) == 0 &&
			folder[root.size()] == '\\' && folder.find("..") == std::string::npos;

		if (!inside)
		{
			return false;
		}

		DeleteBelow(folder);

		if (!CreateDirectoryA(folder.c_str(), nullptr) && GetLastError() != ERROR_ALREADY_EXISTS)
		{
			return false;
		}

		std::vector<std::pair<std::string, std::vector<char>>> left;

		FilesBelow(folder, &left);
		return left.empty();
	}

	inline void Look(OpenLevelFile *level, std::vector<std::string> const &folders, Looked *looked)
	{
		looked->open = level && level->Level();
		looked->level.clear();
		looked->built = looked->open && level->BuildLevel(looked->level);
		looked->changed = looked->open && level->HasChanges();
		looked->files.clear();

		for (std::string const &folder : folders)
		{
			FilesBelow(folder, &looked->files);
		}
	}

	// What differs between two looks, in words (empty: nothing)
	inline std::string Differs(Looked const &before, Looked const &after)
	{
		std::string said;

		if (before.open != after.open)
		{
			said += after.open ? "; a level is open now" : "; the level isn't open any more";
		}
		else if (before.built != after.built || before.level != after.level)
		{
			said += "; the level's bytes changed (" + std::to_string(before.level.size()) + " bytes before, " + std::to_string(after.level.size()) + " after)";
		}

		if (before.changed != after.changed)
		{
			said += after.changed ? "; the level is marked changed now" : "; the level isn't marked changed any more";
		}

		if (before.files != after.files)
		{
			std::string first;

			for (size_t i = 0; i < after.files.size() && first.empty(); i++)
			{
				first = i >= before.files.size() || before.files[i].first != after.files[i].first ? after.files[i].first + " is there now" :
					before.files[i].second != after.files[i].second ? after.files[i].first + " has other bytes" : std::string();
			}

			first = first.empty() && before.files.size() > after.files.size() ? before.files[after.files.size()].first + " is gone" : first;
			said += "; the files changed (" + std::to_string(before.files.size()) + " before, " + std::to_string(after.files.size()) + " after: " + first + ")";
		}

		return said.empty() ? said : said.substr(2);
	}

	// ---- THE PRINTED LINES. The team's runner counts lines that start "  ok  " and "  FAILED  "
	static int linesOk = 0;
	static int linesFailed = 0;

	inline void Say(bool good, std::string const &what)
	{
		(good ? linesOk : linesFailed)++;
		printf("  %s  %s\n", good ? "ok" : "FAILED", what.c_str());
	}

	// ---- THE LEVELS LEFT HALF-MADE by a bad_alloc that came out of an action. They are kept, not destroyed, until the program ends: the
	// destructor of a level left in the middle of a change could itself fail, and that would hide the report of the runs after it. spoiled says
	// the action's level is one of them, and Fresh puts it here before it gives the action a new one
	static bool spoiled = false;

	inline std::vector<std::unique_ptr<OpenLevelFile>> &HalfMade()
	{
		static std::vector<std::unique_ptr<OpenLevelFile>> kept;
		return kept;
	}

	inline void Fresh(std::unique_ptr<OpenLevelFile> *slot)
	{
		if (spoiled && *slot)
		{
			HalfMade().push_back(std::move(*slot));
		}

		spoiled = false;
		*slot = std::make_unique<OpenLevelFile>();
	}

	// ---- ONE ACTION, as the sweep runs it
	struct Action
	{
		std::string name;
		std::function<bool(std::string *)> start;    // the world as the action starts: a new level opened, its folders as they start. false: why
		std::function<Ended()> run;                  // the action, as the editor calls it, armed only around that call (Window)
		std::function<OpenLevelFile *()> level;      // the level it works on (null: none)
		std::vector<std::string> folders;            // the folders it may write in
	};

	// The first lines of a failing action are printed whole; the rest are counted
	size_t const kFailLinesShown = 12;

	// One run of the action, the n-th block refused (0: none); *escaped says what came out of it (empty: nothing)
	inline Ended RunOnce(Action const &action, size_t n, Mode mode, std::string *escaped)
	{
		Ended got;

		escaped->clear();
		halfMadeBy[0] = 0;
		Ready(n, mode);

		try
		{
			got = action.run();
		}
		catch (std::bad_alloc const &)
		{
			armed = false;
			*escaped = "std::bad_alloc came out of it";
		}
		catch (std::exception const &e)
		{
			armed = false;
			*escaped = std::string("an exception came out of it: ") + e.what();
		}
		catch (...)
		{
			armed = false;
			*escaped = "an exception of no standard kind came out of it";
		}

		armed = false;

		if (!escaped->empty() && halfMadeBy[0])
		{
			*escaped += std::string(", and the level was left half-made (CantPutBack: ") + halfMadeBy + ")";
		}

		return got;
	}

	// THE SWEEP of one action (see the top of this file). Prints its lines; true when every run passed
	inline bool Sweep(Action const &action, Mode mode)
	{
		ULONGLONG const began = GetTickCount64();
		std::string why, escaped;
		std::string const name = action.name + " (" + ModeWords(mode) + ")";

		printf("%s:\n", name.c_str());

		// the memory the dry run keeps its paths in (see the top), the test's own: never counted
		if (!pathAt)
		{
			pathAt = (uint64_t *)VirtualAlloc(NULL, kMostBlocks * sizeof(uint64_t), MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
		}

		if (!pathAt)
		{
			Say(false, name + ": there was no memory for the paths of its blocks, so it wasn't swept");
			return false;
		}

		// THE DRY RUNS, nothing refused, each started and looked at as every run of the sweep is: the first warms what the editor builds once
		// (a table made on first use), the second gives T and keeps the path to each of its blocks. Both Done
		size_t blocks = 0;
		Looked before, after;

		for (int dry = 0; dry < 2; dry++)
		{
			if (!action.start(&why))
			{
				Say(false, name + ": its start couldn't be made, so it wasn't swept: " + why);
				return false;
			}

			Look(action.level(), action.folders, &before);
			pathKept = 0;
			keepThePath = dry == 1;

			Ended const got = RunOnce(action, 0, mode, &escaped);

			keepThePath = false;

			if (!escaped.empty() || got.end != End::Done)
			{
				Say(false, name + ": with nothing refused it isn't Done, so it wasn't swept (" + (escaped.empty() ? got.why : escaped) + ")");
				spoiled = spoiled || !escaped.empty();
				return false;
			}

			blocks = counted.load();
		}

		pathKept = blocks;

		if (blocks == 0 || blocks > kMostBlocks)
		{
			Say(false, name + ": it asks for " + std::to_string(blocks) + " blocks, so it wasn't swept (0 is nothing to sweep; over " +
				std::to_string(kMostBlocks) + " isn't an editor action)");
			return false;
		}

		// THE SWEEP: N = 1 .. T, then T + 1, each run from a new start
		size_t failed = 0, doneAnyway = 0, refusedClean = 0;
		bool reachedTheEnd = false;

		for (size_t n = 1; n <= blocks + 1; n++)
		{
			if (!action.start(&why))
			{
				Say(false, name + ": its start couldn't be made again at block " + std::to_string(n) + ", so the sweep stopped: " + why);
				failed++;
				break;
			}

			Look(action.level(), action.folders, &before);

			Ended const got = RunOnce(action, n, mode, &escaped);
			bool const wasRefused = refused.load();
			bool const itsOwn = refusedItsOwn.load();
			std::string fault;

			if (!wasRefused)
			{
				// it ended before its n-th block: at T + 1 that is the end; before it, the action asked for fewer blocks than its dry run
				if (n <= blocks)
				{
					fault = "it asked for only " + std::to_string(counted.load()) + " blocks, fewer than its dry run's " + std::to_string(blocks) +
						", so the sweep can't reach the rest";
				}
				else if (!escaped.empty() || got.end != End::Done)
				{
					fault = "with nothing refused it wasn't Done this time (" + (escaped.empty() ? got.why : escaped) + ")";
				}
				else
				{
					reachedTheEnd = true;
				}
			}
			else if (!escaped.empty())
			{
				fault = escaped;
				spoiled = true;
			}
			else if (!itsOwn)
			{
				fault = n > blocks ? "it asked for more blocks than its dry run's " + std::to_string(blocks) + ", from a new start as the dry run's, so the sweep can't reach the rest" :
					"the block refused wasn't the dry run's block " + std::to_string(n) + ": from a new start as the dry run's, the blocks before it moved (more or fewer, or " +
					"from another place), so this run would have refused another block than its own";
			}
			else if (got.end == End::Done)
			{
				doneAnyway++;
			}
			else if (got.end == End::Partly)
			{
				fault = "it did part of it (" + got.why + ")";
			}
			else
			{
				Look(action.level(), action.folders, &after);

				std::string const differs = Differs(before, after);

				if (got.why.empty())
				{
					fault = "it said no with no words";
				}
				else if (!differs.empty())
				{
					fault = "it said no (" + got.why + "), but " + differs;
				}
				else
				{
					// REFUSE AND GO ON (see the top): the same action at once, nothing refused, from the world the refusal left
					Ended const again = RunOnce(action, 0, mode, &escaped);

					if (!escaped.empty() || again.end != End::Done)
					{
						fault = "it said no (" + got.why + ") with the level and the files as they were, but then the same action with nothing refused " +
							"wasn't Done (" + (escaped.empty() ? again.why : escaped) + ")";
						spoiled = spoiled || !escaped.empty();
					}
					else
					{
						refusedClean++;
					}
				}
			}

			if (!fault.empty())
			{
				failed++;

				if (failed <= kFailLinesShown)
				{
					Say(false, name + ": block " + std::to_string(n) + " of " + std::to_string(blocks) + " refused: " + fault);
				}
			}

			if (!wasRefused)
			{
				break;
			}
		}

		double const seconds = (double)(GetTickCount64() - began) / 1000.0;
		char took[32];

		snprintf(took, sizeof(took), "%.1f s", seconds);

		if (failed > kFailLinesShown)
		{
			Say(false, name + ": " + std::to_string(failed - kFailLinesShown) + " more runs failed, not printed");
		}

		if (failed == 0 && !reachedTheEnd)
		{
			Say(false, name + ": the sweep never reached a run that ended before its refused block, so it didn't cover the whole action");
			failed++;
		}

		if (failed == 0)
		{
			Say(true, name + ": every one of its " + std::to_string(blocks) + " blocks refused in turn, each run on its own block: " + std::to_string(doneAnyway) +
				" times Done anyway, " + std::to_string(refusedClean) + " times refused in words with the level and the files as they were, and Done at once " +
				"after with nothing refused (" + took + ")");
		}
		else
		{
			printf("  %s: %zu of %zu runs failed (%s)\n", name.c_str(), failed, blocks, took);
		}

		return failed == 0;
	}

	// ---- EACH SWEEP IN A PROCESS OF ITS OWN (see the top). The test program runs itself again for each sweep: its own command line with
	// " --sweep <k>" added, which sweeps only the k-th (SweepAsked), in a folder of its own. The children run side by side (a sweep takes minutes,
	// and each is its own program), each writing its lines to a log of its own; the program prints the logs whole, in order, once every child has
	// ended, then one line for how each ended. A child can't outlive the program: they all run in a job that ends them when the program ends.
	// kSweepMostMs: a child still running after it is stopped, and fails
	DWORD const kSweepMostMs = 50u * 60u * 1000u;
	int const kNotASweep = 1000;

	// The sweep this run was asked for: -1 when none was (the program's own run, which runs each sweep in a child), kNotASweep when the number
	// after "--sweep" isn't one
	inline int SweepAsked(int argc, char **argv)
	{
		for (int i = 1; i + 1 < argc; i++)
		{
			if (strcmp(argv[i], "--sweep") == 0)
			{
				char *end = nullptr;
				long const k = strtol(argv[i + 1], &end, 10);

				return end != argv[i + 1] && *end == 0 && k >= 0 && k < kNotASweep ? (int)k : kNotASweep;
			}
		}

		return -1;
	}

	// Every sweep named in its own child (see above), its log at logFolder\sweep-<k>.txt. True when every child ended with exit code 0
	inline bool SweepsInProcessesOfTheirOwn(std::vector<std::string> const &names, std::string const &logFolder)
	{
		struct Child
		{
			std::string log;
			HANDLE process = nullptr;
			bool held = false;
			bool hung = false;
			DWORD code = 1;
		};

		std::vector<Child> children(names.size());
		HANDLE const job = CreateJobObjectW(nullptr, nullptr);
		JOBOBJECT_EXTENDED_LIMIT_INFORMATION limits = {};

		limits.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;

		bool const limited = job && SetInformationJobObject(job, JobObjectExtendedLimitInformation, &limits, sizeof(limits));

		for (size_t k = 0; k < names.size() && limited; k++)
		{
			Child &child = children[k];
			SECURITY_ATTRIBUTES handed = { sizeof(SECURITY_ATTRIBUTES), nullptr, TRUE };   // the log's handle, handed to the child as its output

			child.log = logFolder + "\\sweep-" + std::to_string(k) + ".txt";

			HANDLE const log = CreateFileA(child.log.c_str(), GENERIC_WRITE, FILE_SHARE_READ, &handed, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
			std::wstring const words = std::wstring(GetCommandLineW()) + L" --sweep " + std::to_wstring(k);
			std::vector<wchar_t> commandLine(words.begin(), words.end());
			STARTUPINFOW start = {};
			PROCESS_INFORMATION made = {};

			commandLine.push_back(0);
			start.cb = sizeof(start);
			start.dwFlags = STARTF_USESTDHANDLES;
			start.hStdInput = GetStdHandle(STD_INPUT_HANDLE);
			start.hStdOutput = log;
			start.hStdError = log;

			// made held (CREATE_SUSPENDED), put in the job, then let go: it never runs a step outside the job
			if (log != INVALID_HANDLE_VALUE &&
			    CreateProcessW(nullptr, commandLine.data(), nullptr, nullptr, TRUE, CREATE_SUSPENDED | CREATE_NO_WINDOW, nullptr, nullptr, &start, &made))
			{
				child.process = made.hProcess;
				child.held = AssignProcessToJobObject(job, made.hProcess) != FALSE;

				if (child.held)
				{
					ResumeThread(made.hThread);
				}
				else
				{
					TerminateProcess(made.hProcess, 1);
				}

				CloseHandle(made.hThread);
			}

			if (log != INVALID_HANDLE_VALUE)
			{
				CloseHandle(log);   // the child holds its own copy
			}
		}

		// every child waited for, against one clock: the most any one may take
		ULONGLONG const began = GetTickCount64();

		for (Child &child : children)
		{
			if (!child.process)
			{
				continue;
			}

			ULONGLONG const spent = GetTickCount64() - began;
			DWORD const left = spent < kSweepMostMs ? (DWORD)(kSweepMostMs - spent) : 0;

			if (WaitForSingleObject(child.process, left) != WAIT_OBJECT_0)
			{
				child.hung = true;
				TerminateProcess(child.process, 99);
				WaitForSingleObject(child.process, 5000);
			}

			GetExitCodeProcess(child.process, &child.code);
			CloseHandle(child.process);
		}

		if (job)
		{
			CloseHandle(job);
		}

		// the logs, whole and in order, then how each child ended
		bool every = limited;

		for (size_t k = 0; k < children.size(); k++)
		{
			Child const &child = children[k];
			std::vector<char> bytes;

			if (BytesOfFile(child.log, &bytes) && !bytes.empty())
			{
				fwrite(bytes.data(), 1, bytes.size(), stdout);
			}

			DeleteFileA(child.log.c_str());

			bool const passed = child.held && !child.hung && child.code == 0;

			Say(passed, names[k] + " in a process of its own: " +
				(!child.held ? std::string("its process couldn't be started in a job") :
				 child.hung ? "still running after " + std::to_string(kSweepMostMs / 60000u) + " minutes, so it was stopped" :
				 "it ended with exit code " + std::to_string((unsigned long)child.code)));
			every = every && passed;
		}

		return every;
	}
}

// ---- THE PROGRAM'S OPERATOR NEW AND DELETE (one program only: see the top). Every form is replaced, so every block the editor's code asks
// for with new is counted, and each one given back goes to the heap it came from: plain blocks to the process heap, aligned ones to
// _aligned_free
void *operator new(size_t bytes)
{
	void *const block = oom::Take(bytes, _ReturnAddress());

	if (!block)
	{
		throw std::bad_alloc();
	}

	return block;
}

void *operator new[](size_t bytes)
{
	void *const block = oom::Take(bytes, _ReturnAddress());

	if (!block)
	{
		throw std::bad_alloc();
	}

	return block;
}

void *operator new(size_t bytes, std::nothrow_t const &) noexcept
{
	return oom::Take(bytes, _ReturnAddress());
}

void *operator new[](size_t bytes, std::nothrow_t const &) noexcept
{
	return oom::Take(bytes, _ReturnAddress());
}

void *operator new(size_t bytes, std::align_val_t alignment)
{
	void *const block = oom::TakeAligned(bytes, alignment, _ReturnAddress());

	if (!block)
	{
		throw std::bad_alloc();
	}

	return block;
}

void *operator new[](size_t bytes, std::align_val_t alignment)
{
	void *const block = oom::TakeAligned(bytes, alignment, _ReturnAddress());

	if (!block)
	{
		throw std::bad_alloc();
	}

	return block;
}

void *operator new(size_t bytes, std::align_val_t alignment, std::nothrow_t const &) noexcept
{
	return oom::TakeAligned(bytes, alignment, _ReturnAddress());
}

void *operator new[](size_t bytes, std::align_val_t alignment, std::nothrow_t const &) noexcept
{
	return oom::TakeAligned(bytes, alignment, _ReturnAddress());
}

void operator delete(void *block) noexcept
{
	oom::GiveBack(block);
}

void operator delete[](void *block) noexcept
{
	oom::GiveBack(block);
}

void operator delete(void *block, size_t) noexcept
{
	oom::GiveBack(block);
}

void operator delete[](void *block, size_t) noexcept
{
	oom::GiveBack(block);
}

void operator delete(void *block, std::nothrow_t const &) noexcept
{
	oom::GiveBack(block);
}

void operator delete[](void *block, std::nothrow_t const &) noexcept
{
	oom::GiveBack(block);
}

void operator delete(void *block, std::align_val_t) noexcept
{
	_aligned_free(block);
}

void operator delete[](void *block, std::align_val_t) noexcept
{
	_aligned_free(block);
}

void operator delete(void *block, size_t, std::align_val_t) noexcept
{
	_aligned_free(block);
}

void operator delete[](void *block, size_t, std::align_val_t) noexcept
{
	_aligned_free(block);
}

void operator delete(void *block, std::align_val_t, std::nothrow_t const &) noexcept
{
	_aligned_free(block);
}

void operator delete[](void *block, std::align_val_t, std::nothrow_t const &) noexcept
{
	_aligned_free(block);
}
