// crash_report_linux.cpp: see crash_report_linux.h. Written 2026-12-20 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// THE ORDER OF WHAT HAPPENS WHEN THE EDITOR GETS A SIGNAL (Handler below):
//   1. the first line is written at once (the signal, and where), before anything that could hang;
//   2. the stack is walked (backtrace) and the second line is written;
//   3. the build, the level and the screen are written;
//   4. the handler that was there before ours is called, if there was one;
//   5. the default action is put back and the signal is raised again, so the program ends by the signal, as it would have.
// An alarm of 3 seconds is set first thing: if the stack walk ever hangs (it takes the loader's lock, which a crash inside a library load may hold), the program still ends, with the
// first line already in the log.
//
// ONLY THE CALLS THE HANDLER MAY MAKE are used inside it (write, open, read, close, sigaction, raise, alarm, errno), plus backtrace() once the library is warm. Every buffer is static.
#include "crash_report_linux.h"

#include <errno.h>
#include <execinfo.h>
#include <fcntl.h>
#include <poll.h>
#include <signal.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <ucontext.h>
#include <unistd.h>

#ifdef OI_CRASH_TEST
#include <thread>
#endif

namespace host
{
	namespace
	{
		int const kMostPlaces = 32;             // the most places on the stack line, as the Windows record's
		size_t const kRecordSize = 8192;
		size_t const kMapsSize = 262144;        // the text of /proc/self/maps: a few hundred lines of about 100 letters
		size_t const kAltStackSize = 131072;
		size_t const kTextSize = 96;            // the build's words, the level's name and the screen's name: kept to this many letters
		int const kHandlerSeconds = 3;

		int const kSignals[] = { SIGSEGV, SIGBUS, SIGFPE, SIGILL, SIGABRT };
		size_t const kSignalCount = sizeof(kSignals) / sizeof(kSignals[0]);

		// A text the editor sets and the handler reads, in two copies: the editor writes the whole new text into the one that is not read and then says which to read, so a crash in the
		// middle of an update leaves the handler a whole text (always ended by a 0).
		struct KeptText
		{
			char copy[2][kTextSize];
			volatile sig_atomic_t read;
		};

		KeptText buildWords = { { "unknown", "unknown" }, 0 };
		KeptText levelName = { { "none", "none" }, 0 };
		KeptText screenName = { { "none", "none" }, 0 };

		char record[kRecordSize];
		size_t recordUsed = 0;
		char mapsText[kMapsSize];
		size_t mapsUsed = 0;
		size_t mapsLimit = kMapsSize;       // the most letters of the maps text kept (a test build can make it smaller)
		bool mapsCut = false;               // the text was longer than that: some places may then read "? 0x.."
		volatile int flusherWake = -1;      // CrashReport_SetFlusher: the log's thread is woken through this one,
		volatile int flusherAnswer = -1;    // and answers through this one
		int mapsDescriptor = -1;            // /proc/self/maps, opened at start and read again from its beginning at a crash: a program that has run out of descriptors can still read it
		alignas(16) char alternateStack[kAltStackSize];
		volatile int logDescriptor = -1;
		bool installed = false;
		struct sigaction before[kSignalCount];

#ifdef OI_CRASH_TEST
		char *volatile faultPage = nullptr;   // TEST ONLY (CrashReport_CrashInTheHandler): a page that cannot be written, so a write to it is a real fault; null while the hook is off
#endif

		// ---- text, with no allocation -------------------------------------------------------------------------------------------------------------------------

		void Put(char const *words)
		{
			while (*words && recordUsed < kRecordSize - 1)
			{
				record[recordUsed++] = *words++;
			}
		}

		void PutPart(char const *words, size_t length)
		{
			for (size_t i = 0; i < length && recordUsed < kRecordSize - 1; i++)
			{
				char const letter = words[i];

				record[recordUsed++] = (letter == ' ' || letter == '+' || (unsigned char)letter < 0x20) ? '_' : letter;   // a name is one word: no space or '+' of its own
			}
		}

		void PutNumber(uintmax_t value, unsigned base, bool capitals)
		{
			char digits[40];
			size_t count = 0;

			do
			{
				unsigned const digit = (unsigned)(value % base);

				digits[count++] = (char)(digit < 10 ? '0' + digit : (capitals ? 'A' : 'a') + (digit - 10));
				value /= base;
			} while (value && count < sizeof(digits));

			while (count > 0 && recordUsed < kRecordSize - 1)
			{
				record[recordUsed++] = digits[--count];
			}
		}

		void WriteAll(int descriptor, char const *text, size_t length)
		{
			while (length > 0)
			{
				ssize_t const wrote = write(descriptor, text, length);

				if (wrote < 0 && errno == EINTR)
				{
					continue;
				}

				if (wrote <= 0)
				{
					return;
				}

				text += wrote;
				length -= (size_t)wrote;
			}
		}

		// what has been put together so far goes to the log's descriptor (if it was opened) and to the error output, and the record starts again
		void Flush()
		{
			int const log = logDescriptor;

			if (log >= 0)
			{
				WriteAll(log, record, recordUsed);
			}

			WriteAll(2, record, recordUsed);
			recordUsed = 0;
		}

		char const *SignalName(int signal)
		{
			switch (signal)
			{
				case SIGSEGV: return "SIGSEGV";
				case SIGBUS: return "SIGBUS";
				case SIGFPE: return "SIGFPE";
				case SIGILL: return "SIGILL";
				case SIGABRT: return "SIGABRT";
				default: return "SIGNAL";
			}
		}

		// ---- where an address is: the mapping it is in, read from /proc/self/maps -------------------------------------------------------------------------------

		void LoadMaps()
		{
			mapsUsed = 0;
			mapsCut = false;

			int file = mapsDescriptor;
			bool const mine = file < 0;   // not opened at start (it failed then): try now, and close it again

			if (mine)
			{
				file = open("/proc/self/maps", O_RDONLY | O_CLOEXEC);
			}
			else if (lseek(file, 0, SEEK_SET) < 0)
			{
				return;
			}

			if (file < 0)
			{
				return;
			}

			while (mapsUsed < mapsLimit - 1)
			{
				ssize_t const got = read(file, mapsText + mapsUsed, mapsLimit - 1 - mapsUsed);

				if (got < 0 && errno == EINTR)
				{
					continue;
				}

				if (got <= 0)
				{
					break;
				}

				mapsUsed += (size_t)got;
			}

			if (mapsUsed >= mapsLimit - 1)
			{
				char more;

				mapsCut = read(file, &more, 1) > 0;   // the buffer is full: is there more?
			}

			if (mine)
			{
				close(file);
			}

			mapsText[mapsUsed] = '\0';
		}

		uintptr_t ReadHex(char const *&at, char const *end)
		{
			uintptr_t value = 0;

			while (at < end)
			{
				char const letter = *at;
				unsigned digit;

				if (letter >= '0' && letter <= '9')
				{
					digit = (unsigned)(letter - '0');
				}
				else if (letter >= 'a' && letter <= 'f')
				{
					digit = (unsigned)(letter - 'a') + 10;
				}
				else
				{
					break;
				}

				value = (value << 4) | digit;
				at++;
			}

			return value;
		}

		// One line of the maps: "start-end perms offset dev inode   path". False for a line that does not read so. The path is empty for an anonymous mapping.
		bool ReadMapLine(char const *line, char const *lineEnd, uintptr_t *start, uintptr_t *end, char const **path, char const **pathEnd)
		{
			char const *at = line;

			*start = ReadHex(at, lineEnd);

			if (at >= lineEnd || *at != '-')
			{
				return false;
			}

			at++;
			*end = ReadHex(at, lineEnd);

			for (int field = 0; field < 4; field++)   // perms, offset, device, inode
			{
				while (at < lineEnd && *at == ' ')
				{
					at++;
				}

				while (at < lineEnd && *at != ' ')
				{
					at++;
				}
			}

			while (at < lineEnd && *at == ' ')
			{
				at++;
			}

			*path = at;
			*pathEnd = lineEnd;
			return true;
		}

		// An address as "<file name>+<distance from the file's load base in capital hex>", the file name with no folder; "? 0x<address>" for an address in no file.
		void PutPlace(uintptr_t address)
		{
			char const *foundPath = nullptr;
			char const *foundEnd = nullptr;
			size_t at = 0;

			while (at < mapsUsed && !foundPath)
			{
				char const *const line = mapsText + at;
				char const *lineEnd = (char const *)memchr(line, '\n', mapsUsed - at);

				if (!lineEnd)
				{
					lineEnd = mapsText + mapsUsed;
				}

				uintptr_t start = 0, end = 0;
				char const *path = nullptr, *pathEnd = nullptr;

				if (ReadMapLine(line, lineEnd, &start, &end, &path, &pathEnd) && address >= start && address < end && path < pathEnd && *path == '/')
				{
					foundPath = path;
					foundEnd = pathEnd;
				}

				at = (size_t)(lineEnd - mapsText) + 1;
			}

			if (!foundPath)
			{
				Put("? 0x");
				PutNumber(address, 16, false);
				return;
			}

			// the load base: the lowest start among the mappings of the same file
			uintptr_t base = address;

			at = 0;

			while (at < mapsUsed)
			{
				char const *const line = mapsText + at;
				char const *lineEnd = (char const *)memchr(line, '\n', mapsUsed - at);

				if (!lineEnd)
				{
					lineEnd = mapsText + mapsUsed;
				}

				uintptr_t start = 0, end = 0;
				char const *path = nullptr, *pathEnd = nullptr;

				if (ReadMapLine(line, lineEnd, &start, &end, &path, &pathEnd) && (size_t)(pathEnd - path) == (size_t)(foundEnd - foundPath) && memcmp(path, foundPath, (size_t)(foundEnd - foundPath)) == 0 && start < base)
				{
					base = start;
				}

				at = (size_t)(lineEnd - mapsText) + 1;
			}

			char const *name = foundPath;

			for (char const *c = foundPath; c < foundEnd; c++)
			{
				if (*c == '/')
				{
					name = c + 1;
				}
			}

			PutPart(name, (size_t)(foundEnd - name));
			Put("+");
			PutNumber(address - base, 16, true);
		}

		// ---- the handler -------------------------------------------------------------------------------------------------------------------------------------

		// The log's own waiting lines first, by the log's thread (it may take the locks, the handler may not): one byte wakes it, and it answers with one byte, or not at all (300 ms at the most:
		// its own wait for a lock is 200).
		void AskTheLogToWriteItsWaitingLines()
		{
			if (flusherWake < 0 || flusherAnswer < 0)
			{
				return;
			}

			ssize_t const woke = write(flusherWake, "x", 1);

			if (woke == 1)
			{
				struct pollfd answer;

				answer.fd = flusherAnswer;
				answer.events = POLLIN;
				answer.revents = 0;

				if (poll(&answer, 1, 300) > 0)
				{
					char byte;
					ssize_t const got = read(flusherAnswer, &byte, 1);

					(void)got;
				}
			}
		}

		void Handler(int signalNumber, siginfo_t *info, void *context)
		{
			int const savedErrno = errno;

			alarm(kHandlerSeconds);   // a hang in here ends the program by SIGALRM (see the top)
			recordUsed = 0;
			LoadMaps();

			AskTheLogToWriteItsWaitingLines();

			uintptr_t counter = 0;

#if defined(__x86_64__)
			counter = (uintptr_t)((ucontext_t const *)context)->uc_mcontext.gregs[REG_RIP];
#elif defined(__i386__)
			counter = (uintptr_t)((ucontext_t const *)context)->uc_mcontext.gregs[REG_EIP];
#else
			(void)context;
#endif

			// 1. the first line, at once
			Put("crash: code ");
			Put(SignalName(signalNumber));
			Put(" (");
			PutNumber((uintmax_t)signalNumber, 10, false);
			Put(") at ");
			PutPlace(counter);
			// a signal the program sent itself (abort, kill, raise) has si_code 0 or below, and what is in the address place is then the sender's process number, not an address
			if (info && info->si_code > 0)
			{
				Put(", address 0x");
				PutNumber((uintptr_t)info->si_addr, 16, false);
			}
			else
			{
				Put(", address none");
			}

			Put("\n");
			Flush();

#ifdef OI_CRASH_TEST
			if (faultPage)
			{
				faultPage[0] = 1;   // a crash inside the handler: the default takes it at once (SA_RESETHAND, and the signal is blocked while the handler runs)
			}
#endif

			// 2. the places on the stack: the crashing instruction first, then the callers (the frames before the crashing instruction are the handler's own and the signal's)
			void *frames[kMostPlaces + 8];
			int const count = backtrace(frames, kMostPlaces + 8);
			int from = 0;
			bool after = false;

			for (int i = 0; counter != 0 && i < count; i++)
			{
				if ((uintptr_t)frames[i] == counter)
				{
					from = i + 1;
					after = true;
					break;
				}
			}

			Put("crash: on the stack:");

			int places = 0;

			if (after)
			{
				Put(" ");
				PutPlace(counter);
				places++;
			}

			for (int i = after ? from : 0; i < count && places < kMostPlaces; i++, places++)
			{
				Put(" ");
				PutPlace((uintptr_t)frames[i]);
			}

			Put("\n");

			if (mapsCut)
			{
				Put("crash: places may be wrong: the list of mappings was cut\n");
			}

			// 3. the build, and what was open
			Put("crash: build ");
			Put(buildWords.copy[buildWords.read & 1]);
			Put("\ncrash: open level ");
			Put(levelName.copy[levelName.read & 1]);
			Put(", screen ");
			Put(screenName.copy[screenName.read & 1]);
			Put("\n");

			if (signalNumber == SIGABRT)
			{
				// an abort is the program stopping itself (an error it could not go on from, or a failed check), not a fault: said in words for whoever reads the log
				Put("crash: stopped by abort: the program ended itself on purpose (an error it could not go on from). Nothing was saved over your level.\n");
			}

			Flush();

			// 4. the handler that was there before, if there was one
			for (size_t i = 0; i < kSignalCount; i++)
			{
				if (kSignals[i] != signalNumber)
				{
					continue;
				}

				struct sigaction const &earlier = before[i];

				if (earlier.sa_flags & SA_SIGINFO)
				{
					if (earlier.sa_sigaction)
					{
						earlier.sa_sigaction(signalNumber, info, context);
					}
				}
				else if (earlier.sa_handler != SIG_DFL && earlier.sa_handler != SIG_IGN)
				{
					earlier.sa_handler(signalNumber);
				}
			}

			// 5. the default action back, and the signal again: the program ends by it
			struct sigaction plain;

			memset(&plain, 0, sizeof(plain));
			plain.sa_handler = SIG_DFL;
			sigemptyset(&plain.sa_mask);
			sigaction(signalNumber, &plain, nullptr);
			errno = savedErrno;
			raise(signalNumber);
		}

		// ---- the kept texts ---------------------------------------------------------------------------------------------------------------------------------

		// words into the spare copy, whole and ended, then the spare becomes the one that is read. cutAtSlash: a path is cut to its last part; else a '/' is written as '_'.
		void Keep(KeptText &kept, char const *words, char const *whenEmpty, bool cutAtSlash)
		{
			char const *const source = words ? words : "";
			char const *from = source;

			if (cutAtSlash)
			{
				for (char const *c = source; *c; c++)
				{
					if (*c == '/')
					{
						from = c + 1;
					}
				}
			}

			int const spare = 1 - (kept.read & 1);
			char *const to = kept.copy[spare];
			size_t used = 0;

			for (char const *c = from; *c && used < kTextSize - 1; c++)
			{
				unsigned char const letter = (unsigned char)*c;

				to[used++] = (letter < 0x20 || letter == 0x7f || (!cutAtSlash && letter == '/')) ? '_' : (char)letter;
			}

			if (used == 0)
			{
				for (char const *c = whenEmpty; *c && used < kTextSize - 1; c++)
				{
					to[used++] = *c;
				}
			}

			to[used] = '\0';
			kept.read = spare;
		}
	}

	void CrashReport_Install()
	{
		if (installed)
		{
			return;
		}

		installed = true;

		// backtrace() loads its library (libgcc) the first time, which asks for memory: do it now, so the handler never does (glibc's manual says to)
		void *warm[4];

		backtrace(warm, 4);
		mapsDescriptor = open("/proc/self/maps", O_RDONLY | O_CLOEXEC);   // kept open for the handler (see mapsDescriptor)

		stack_t alternate;

		memset(&alternate, 0, sizeof(alternate));
		alternate.ss_sp = alternateStack;
		alternate.ss_size = kAltStackSize;
		sigaltstack(&alternate, nullptr);   // for this thread: a stack overflow here is still reported

		for (size_t i = 0; i < kSignalCount; i++)
		{
			struct sigaction ours;

			memset(&ours, 0, sizeof(ours));
			ours.sa_sigaction = Handler;
			ours.sa_flags = SA_SIGINFO | SA_ONSTACK | SA_RESETHAND;   // a crash inside the handler takes the default at once and never loops
			sigemptyset(&ours.sa_mask);
			sigaction(kSignals[i], &ours, &before[i]);
		}
	}

	bool CrashReport_SetLog(char const *path, char const **why)
	{
		char const *reason = "";

		if (!path || !*path)
		{
			reason = "no log name was given: the crash record goes to the error output only";
		}
		else
		{
			// O_NOFOLLOW: a link is refused. O_NONBLOCK: a pipe with no reader is refused at once instead of waiting for one. No O_CREAT: the game made the log at start.
			int const descriptor = open(path, O_WRONLY | O_APPEND | O_NOFOLLOW | O_NONBLOCK | O_CLOEXEC);

			if (descriptor < 0)
			{
				reason = errno == ELOOP ? "the log is a link: no descriptor for the crash record, which goes to the error output only"
					: (errno == EISDIR ? "the log is a folder: no descriptor for the crash record, which goes to the error output only"
						: "the log could not be opened for the crash record, which goes to the error output only");
			}
			else
			{
				struct stat kind;

				if (fstat(descriptor, &kind) != 0 || !S_ISREG(kind.st_mode))
				{
					close(descriptor);
					reason = "the log is not a plain file: no descriptor for the crash record, which goes to the error output only";
				}
				else if (kind.st_nlink != 1)
				{
					// O_NOFOLLOW stops a symbolic link, not a second name for the same file; the game's own log open refuses it too (log_files.h, LogFiles_HandleIsPlainFile)
					close(descriptor);
					reason = "the log has more than one name (a hard link): no descriptor for the crash record, which goes to the error output only";
				}
				else
				{
					int const old = logDescriptor;

					logDescriptor = descriptor;

					if (old >= 0)
					{
						close(old);
					}

					return true;
				}
			}
		}

		if (why)
		{
			*why = reason;
		}

		return false;
	}

	namespace
	{
		// A thread's own alternate stack: taken from the system when the thread asks for it, given back (and the thread's alternate stack taken away) when the thread ends, which runs this destructor
		struct ThreadStack
		{
			void *memory = nullptr;
			size_t size = 0;

			~ThreadStack()
			{
				if (memory)
				{
					stack_t off;

					memset(&off, 0, sizeof(off));
					off.ss_flags = SS_DISABLE;
					sigaltstack(&off, nullptr);
					munmap(memory, size);
				}
			}
		};

		thread_local ThreadStack threadStack;
	}

	void CrashReport_ThisThread()
	{
		stack_t current;

		if (sigaltstack(nullptr, &current) == 0 && !(current.ss_flags & SS_DISABLE))
		{
			return;   // this thread has one already
		}

		void *const memory = mmap(nullptr, kAltStackSize, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);

		if (memory == MAP_FAILED)
		{
			return;   // no memory for it: the thread is reported as before, except for a stack overflow
		}

		stack_t alternate;

		memset(&alternate, 0, sizeof(alternate));
		alternate.ss_sp = memory;
		alternate.ss_size = kAltStackSize;

		if (sigaltstack(&alternate, nullptr) != 0)
		{
			munmap(memory, kAltStackSize);
			return;
		}

		threadStack.memory = memory;
		threadStack.size = kAltStackSize;
	}

	void CrashReport_SetFlusher(int wakeDescriptor, int answerDescriptor)
	{
		flusherAnswer = answerDescriptor;   // the answer first: the handler reads the wake one to know there is a thread
		flusherWake = wakeDescriptor;
	}

	void CrashReport_CloseOnPurpose(char const *words)
	{
		recordUsed = 0;
		AskTheLogToWriteItsWaitingLines();
		Put(words ? words : "");
		Put("\n");
		Flush();
	}

	void CrashReport_SetBuild(char const *words)
	{
		Keep(buildWords, words, "unknown", false);
	}

	void CrashReport_SetOpen(char const *level, char const *screen)
	{
		Keep(levelName, level, "none", true);
		Keep(screenName, screen, "none", true);
	}

#ifdef OI_CRASH_TEST
	namespace
	{
		volatile int zeroForTheTest = 0;
		volatile char *volatile nothingForTheTest = nullptr;
		volatile int endlessRecursionStops = 0;

		// The crashes made on purpose (-crashnow, test builds only), each in a function the undefined-behaviour sanitizer leaves alone (added 2026-12-21, for the tests'
		// sanitizer build, CMakeLists.txt OI_SANITIZE): it would stop the program at them, before the signal the crash record is there to catch. Only these lines are unwatched.
		__attribute__((noinline, no_sanitize("undefined"))) void CrashByANullWrite()
		{
			*nothingForTheTest = 1;
		}

		__attribute__((noinline, no_sanitize("undefined"))) int CrashByADivisionByZero()
		{
			return 100 / zeroForTheTest;
		}

		int RecurseForTheTest(int depth)
		{
			volatile char pad[512];

			pad[0] = (char)depth;

			if (endlessRecursionStops)
			{
				return pad[0];
			}

			return RecurseForTheTest(depth + 1) + pad[0];
		}
	}

	void CrashReport_ShortMapsForTest(unsigned long most)
	{
		mapsLimit = (most > 1 && most < kMapsSize) ? (size_t)most : kMapsSize;
	}

	void CrashReport_CrashInTheHandler(bool on)
	{
		if (on && !faultPage)
		{
			void *const page = mmap(nullptr, 4096, PROT_NONE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);   // taken here, in the ordinary way, so the handler asks for nothing

			if (page != MAP_FAILED)
			{
				faultPage = (char *)page;
			}
		}
		else if (!on)
		{
			faultPage = nullptr;
		}
	}

	void CrashReport_CrashNow(int kind)
	{
		switch (kind)
		{
			case 1:
				abort();
			case 2:
				zeroForTheTest = CrashByADivisionByZero();
				break;
			case 3:
				zeroForTheTest = RecurseForTheTest(0);
				break;
			case 4:
			{
				std::thread crasher([]() { CrashByANullWrite(); });

				crasher.join();
				break;
			}
			default:
				CrashByANullWrite();
				break;
		}
	}
#endif
}
