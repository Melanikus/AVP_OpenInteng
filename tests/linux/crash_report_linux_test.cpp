// crash_report_linux_test.cpp: the test of the Linux editor's crash record (openinteng/platform/linux/stand-ins/crash_report_linux.h). Written 2026-12-20 for AVP_OpenInteng. It is a program of
// its own and opens no window: CMakeLists.txt builds it with the editor, and "ctest --test-dir <build folder>" runs it.
//
// HOW IT WORKS. The program runs ITSELF once for each way of crashing ("child <case> <log file>"): the child installs the handler, opens the log, sets the build, the level and the screen,
// and then crashes. The parent reads what the child did to its log file and how it ended. Nothing here can hurt the parent, and no crash is made in a test's own process.
//
// WHAT IT CHECKS, for each of: a write through a null pointer, a division by zero, abort(), an endless recursion (a stack overflow), and a null write on a second thread:
//   - the child ended by the signal itself (the exit status is the signal's, not an exit code);
//   - the log has "crash: code SIGxxx (n) at <place>, address 0x..", a "crash: on the stack:" line with places, the build line and the level and screen line;
//   - a place is "<file name>+<HEX>" and the crash lines hold no "/" at all: the program's folder, the home folder and the path the level was given with are nowhere in them;
//   - a POSITIVE CONTROL: the same crash with no handler installed leaves no "crash:" line, so a check that finds none can tell the difference.
// And the hostile set-ups: the log's name is a link to another file, a pipe, a folder: no descriptor is opened, nothing is written through the link, and the child still dies by its signal.
// And the chain: a handler that was set before ours still runs, after our lines.
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/resource.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#include <string>
#include <thread>
#include <vector>

#include "../../openinteng/platform/linux/stand-ins/crash_report_linux.h"

static int checksRun = 0, checksFailed = 0;
static std::string programName;   // this program's own file name, with no folder: the name a place in it carries

static void Check(bool holds, std::string const &what)
{
	checksRun++;

	if (holds)
	{
		printf("  ok %s\n", what.c_str());
	}
	else
	{
		checksFailed++;
		printf("  FAILED %s\n", what.c_str());
	}
}

// ---- the child -----------------------------------------------------------------------------------------------------------------------------------------------

static volatile int zero = 0;
static volatile char *volatile nothing = nullptr;

// THE TWO CRASHES MADE ON PURPOSE, each in a function of its own that the undefined-behaviour sanitizer leaves alone (added 2026-12-21, for the tests' sanitizer build,
// CMakeLists.txt OI_SANITIZE): a write through a null pointer and a division by zero ARE what this test is about, and the sanitizer would stop the child at them, before the
// signal its handler is there to record. Only these two lines are left unwatched; the handler and everything else in the test are watched as always. noinline, so they stay
// functions of their own.
__attribute__((noinline, no_sanitize("undefined"))) static void CrashByANullWrite()
{
	*nothing = 1;
}

__attribute__((noinline, no_sanitize("undefined"))) static int CrashByADivisionByZero()
{
	return 100 / zero;
}

static volatile int recursionStops = 0;   // never set: only there so the compiler cannot see the recursion has no end

static int Recurse(int depth)
{
	volatile char pad[512];

	pad[0] = (char)depth;

	if (recursionStops)
	{
		return pad[0];
	}

	return Recurse(depth + 1) + pad[0];
}

static int markerFd = -1;

// A stand-in for the game's log thread: on a byte it writes one line into the log (the line that was "still waiting") and answers. mute: it never answers.
static void FlusherThread(int wakeRead, int answerWrite, std::string log, bool mute)
{
	char byte;

	while (read(wakeRead, &byte, 1) == 1)
	{
		FILE *file = fopen(log.c_str(), "ab");

		if (file)
		{
			fputs("log: the line that was still waiting\n", file);
			fclose(file);
		}

		if (!mute)
		{
			ssize_t const wrote = write(answerWrite, "k", 1);

			(void)wrote;
		}
	}
}

static void EarlierHandlerThatCrashes(int, siginfo_t *, void *)
{
	CrashByANullWrite();   // a second crash, inside the call our handler makes to the one that was set before it
}

static void EarlierHandler(int, siginfo_t *, void *)
{
	if (markerFd >= 0)
	{
		ssize_t const wrote = write(markerFd, "earlier handler ran\n", 20);

		(void)wrote;
	}

	_exit(77);
}

// THE CASES a child may be told by name. The word on the command line is only compared with these, and the child's own name for the case is the entry of this list, never the word given.
static char const *const kCases[] = { "null", "fpe", "abort", "overflow", "thread", "threadoverflow", "threadoverflow-bare", "nomemory", "link", "pipe", "folder", "hard", "chain", "chaincrash",
	"inhandler", "mapscut", "nofiles", "flusher", "flusher-mute", "onpurpose", "plain-null" };

// The child is given no path: it starts in the test's folder (the parent changed to it) and its log has the name avp_log_<case>.txt there
static int Child(char const *word)
{
	std::string which;

	for (char const *known : kCases)
	{
		if (strcmp(known, word) == 0)
		{
			which = known;
		}
	}

	if (which.empty())
	{
		return 2;
	}

	std::string const logName = "avp_log_" + which + ".txt";
	char const *const logPath = logName.c_str();

	alarm(20);   // a child that hangs is ended by SIGALRM, never left behind

	bool const handlerOn = which.compare(0, 6, "plain-") != 0;

	if (which == "chaincrash")
	{
		struct sigaction earlier;

		memset(&earlier, 0, sizeof(earlier));
		earlier.sa_sigaction = EarlierHandlerThatCrashes;
		earlier.sa_flags = SA_SIGINFO;
		sigemptyset(&earlier.sa_mask);
		sigaction(SIGSEGV, &earlier, nullptr);
	}

	if (which == "chain")
	{
		struct sigaction earlier;

		memset(&earlier, 0, sizeof(earlier));
		earlier.sa_sigaction = EarlierHandler;
		earlier.sa_flags = SA_SIGINFO;
		sigemptyset(&earlier.sa_mask);
		sigaction(SIGSEGV, &earlier, nullptr);
		markerFd = open((std::string(logPath) + ".marker").c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0600);
	}

	if (handlerOn)
	{
		host::CrashReport_Install();

		char const *why = "";

		host::CrashReport_SetLog(logPath, &why);
		host::CrashReport_SetBuild("abc1234 test build");
		host::CrashReport_SetOpen("/home/someone/secret-folder/demo.rif", "Object Placement");

		if (which == "flusher" || which == "flusher-mute" || which == "onpurpose")
		{
			int wake[2], answer[2];

			if (pipe(wake) == 0 && pipe(answer) == 0)
			{
				fcntl(wake[1], F_SETFL, O_NONBLOCK);
				fcntl(answer[0], F_SETFL, O_NONBLOCK);
				std::thread(FlusherThread, wake[0], answer[1], std::string(logPath), which == "flusher-mute").detach();
				host::CrashReport_SetFlusher(wake[1], answer[0]);
			}
		}

		if (which == "mapscut")
		{
			host::CrashReport_ShortMapsForTest(2048);   // the program's mappings are longer than this
		}

		if (which == "inhandler")
		{
			host::CrashReport_CrashInTheHandler(true);   // OUR handler crashes itself, after its first line
		}
	}

	std::string what = which;

	if (what.compare(0, 6, "plain-") == 0)
	{
		what = what.substr(6);
	}

	if (what == "null" || what == "inhandler" || what == "flusher" || what == "flusher-mute" || what == "mapscut" || what == "chain" || what == "chaincrash" || what == "link" || what == "pipe" || what == "folder" || what == "hard")
	{
		CrashByANullWrite();
	}
	else if (what == "nofiles")
	{
		while (open("/dev/null", O_RDONLY) >= 0)
		{
		}   // every descriptor taken, as a leak of them would: the handler must not need a new one

		CrashByANullWrite();
	}
	else if (what == "onpurpose")
	{
		host::CrashReport_CloseOnPurpose("Open Inteng closes on purpose: out of memory (a test). Nothing was saved over your level.");
		_exit(3);
	}
	else if (what == "fpe")
	{
		return CrashByADivisionByZero();
	}
	else if (what == "abort")
	{
		abort();
	}
	else if (what == "nomemory")
	{
		// no memory left: the address space is limited to less than the program already uses, so any new mapping or block asked for from now on is refused. The handler must write its record without asking.
		struct rlimit most;

		most.rlim_cur = 1 << 20;
		most.rlim_max = RLIM_INFINITY;
		setrlimit(RLIMIT_AS, &most);

		CrashByANullWrite();
	}
	else if (what == "overflow")
	{
		return Recurse(0);
	}
	else if (what == "threadoverflow" || what == "threadoverflow-bare")
	{
		bool const helper = what == "threadoverflow";
		std::thread crasher([helper]()
		{
			if (helper)
			{
				host::CrashReport_ThisThread();   // what every thread the editor starts does first
			}

			Recurse(0);
		});

		crasher.join();
	}
	else if (what == "thread")
	{
		std::thread crasher([]() { CrashByANullWrite(); });

		crasher.join();
	}

	return 0;
}

// ---- the parent ----------------------------------------------------------------------------------------------------------------------------------------------

static std::string ReadWhole(std::string const &path)
{
	std::string text;
	FILE *file = fopen(path.c_str(), "rb");

	if (!file)
	{
		return text;
	}

	char buffer[4096];
	size_t got;

	while ((got = fread(buffer, 1, sizeof(buffer), file)) > 0)
	{
		text.append(buffer, got);
	}

	fclose(file);
	return text;
}

// The child's end: its signal (above 0), or minus its exit code
static std::string testFolder;   // made by main; every child starts in it

static int RunChild(char const *self, std::string const &which)
{
	pid_t const pid = fork();

	if (pid == 0)
	{
		if (chdir(testFolder.c_str()) != 0)
		{
			_exit(125);
		}

		// THE BARE CONTROL UNDER THE ADDRESS SANITIZER: the sanitizer gives every thread an alternate signal stack of its own (its use_sigaltstack, on by default), so
		// a thread that gave itself none would still have one, and the control would not be bare. For that one child it is put off, the rest of ASAN_OPTIONS kept
		// and every other check of the sanitizer still on: it changes only where a signal's handler can run, not what the sanitizer finds. A build without the
		// sanitizer reads no ASAN_OPTIONS (measured 2026-12-29 under ASan and UBSan: with it the child dies by SIGSEGV with no record, as in the plain build)
		if (which == "threadoverflow-bare")
		{
			char const *const kept = getenv("ASAN_OPTIONS");
			std::string const options = (kept && *kept) ? std::string(kept) + ":use_sigaltstack=0" : std::string("use_sigaltstack=0");

			if (setenv("ASAN_OPTIONS", options.c_str(), 1) != 0)
			{
				_exit(124);
			}
		}

		int const quiet = open("/dev/null", O_WRONLY);

		if (quiet >= 0)
		{
			dup2(quiet, 2);   // the child's own copy of the record on the error output is not needed here
		}

		execl(self, self, "child", which.c_str(), (char *)nullptr);
		_exit(126);
	}

	int status = 0;

	waitpid(pid, &status, 0);
	return WIFSIGNALED(status) ? WTERMSIG(status) : -WEXITSTATUS(status);
}

static std::vector<std::string> Words(std::string const &line)
{
	std::vector<std::string> words;
	size_t at = 0;

	while (at < line.size())
	{
		size_t const space = line.find(' ', at);
		size_t const end = space == std::string::npos ? line.size() : space;

		if (end > at)
		{
			words.push_back(line.substr(at, end - at));
		}

		at = end + 1;
	}

	return words;
}

static std::string LineStarting(std::string const &text, std::string const &start)
{
	size_t at = 0;

	while (at < text.size())
	{
		size_t const end = text.find('\n', at);
		std::string const line = text.substr(at, end == std::string::npos ? std::string::npos : end - at);

		if (line.compare(0, start.size(), start) == 0)
		{
			return line;
		}

		if (end == std::string::npos)
		{
			break;
		}

		at = end + 1;
	}

	return std::string();
}

// "name+HEX": a name with no '/' and no '+', a '+', then capital hex digits
static bool IsAPlace(std::string const &word)
{
	size_t const plus = word.rfind('+');

	if (plus == std::string::npos || plus == 0 || plus + 1 >= word.size() || word.find('/') != std::string::npos)
	{
		return false;
	}

	for (size_t i = plus + 1; i < word.size(); i++)
	{
		if (!((word[i] >= '0' && word[i] <= '9') || (word[i] >= 'A' && word[i] <= 'F')))
		{
			return false;
		}
	}

	return true;
}

static void OneCrash(char const *self, std::string const &folder, char const *which, int signalWanted, char const *signalName)
{
	std::string const log = folder + "/avp_log_" + which + ".txt";
	std::string const label = std::string(which) + ": ";

	{
		FILE *made = fopen(log.c_str(), "wb");   // the game makes its log at start, before anything can crash: the record is appended to it

		if (made)
		{
			fputs("log: the run starts\n", made);
			fclose(made);
		}
	}

	int const ended = RunChild(self, which);
	std::string const text = ReadWhole(log);
	std::string const first = LineStarting(text, "crash: code ");
	std::string const stack = LineStarting(text, "crash: on the stack:");

	Check(ended == signalWanted, label + "the child ended by the signal itself (" + signalName + "), not by an exit code: " + std::to_string(ended));
	Check(text.compare(0, 20, "log: the run starts\n") == 0, label + "what the log held before is still there, first");
	Check(first.compare(0, strlen("crash: code ") + strlen(signalName) + 2, std::string("crash: code ") + signalName + " (") == 0, label + "the first line names the signal: " + first);
	// a signal a program sends itself (abort, a double free's abort) has no address: the number in that place is the sender's process number, so it is not shown as an address
	bool const noAddress = strcmp(which, "abort") == 0;

	Check(first.find(" at ") != std::string::npos && (noAddress ? first.find(", address none") != std::string::npos : first.find(", address 0x") != std::string::npos), label + "and says where, and the address the signal named (none for abort): " + first);

	std::vector<std::string> const places = Words(stack.substr(stack.empty() ? 0 : strlen("crash: on the stack:")));
	bool allPlaces = !places.empty();
	bool mine = false;

	for (std::string const &place : places)
	{
		// an address in no file is "? 0x<address>" (the 32-bit system call page is one): two words, the second all hex
		allPlaces = allPlaces && (IsAPlace(place) || place == "?" || place.compare(0, 2, "0x") == 0);
		mine = mine || place.compare(0, programName.size() + 1, programName + "+") == 0;
	}

	Check(places.size() >= 2 && allPlaces, label + "the stack line holds at least two places, each a file name and a hex distance: " + std::to_string(places.size()) + " places");
	Check(mine, label + "one of them is in this program (its name, no folder)");
	Check(text.find("abc1234 test build") != std::string::npos && LineStarting(text, "crash: build ") == "crash: build abc1234 test build", label + "the build line");
	Check(LineStarting(text, "crash: open level ") == "crash: open level demo.rif, screen Object Placement", label + "the level's name is cut to its name (no folder), and the screen: " + LineStarting(text, "crash: open level "));

	// no private words: only the crash lines are looked at (the line before them is the test's own, with no path)
	size_t const crashAt = text.find("crash: code ");
	std::string const crashLines = crashAt == std::string::npos ? std::string() : text.substr(crashAt);

	// THE CAP (ours): at most 32 places and a record of less than 8,192 letters, whatever the recursion's depth (an endless recursion has a thousand frames)
	Check(places.size() <= 32 && crashLines.size() < 8192, label + "the record is capped: " + std::to_string(places.size()) + " places (at most 32), " + std::to_string(crashLines.size()) + " letters (under 8,192)");
	if (noAddress)
	{
		Check(text.find("crash: stopped by abort: the program ended itself on purpose") != std::string::npos, label + "an abort says in plain words that the program stopped itself");
	}

	Check(!crashLines.empty() && crashLines.find('/') == std::string::npos && crashLines.find("someone") == std::string::npos && crashLines.find("secret-folder") == std::string::npos
		&& crashLines.find(folder) == std::string::npos, label + "no '/', no folder, no home and no user word anywhere in the crash lines");
}

int main(int argc, char **argv)
{
	if (argc == 3 && strcmp(argv[1], "child") == 0)
	{
		return Child(argv[2]);
	}

	char self[4096];
	ssize_t const length = readlink("/proc/self/exe", self, sizeof(self) - 1);

	if (length <= 0)
	{
		printf("  FAILED the program's own path could not be read\n");
		return 1;
	}

	self[length] = '\0';
	programName = strrchr(self, '/') ? strrchr(self, '/') + 1 : self;

	char folderTemplate[] = "/tmp/oi-crash-test-XXXXXX";
	char *const made = mkdtemp(folderTemplate);

	if (!made)
	{
		printf("  FAILED a folder for the test could not be made\n");
		return 1;
	}

	std::string const folder = made;

	testFolder = folder;

	puts("A crash leaves its record:");
	OneCrash(self, folder, "null", SIGSEGV, "SIGSEGV");
	OneCrash(self, folder, "fpe", SIGFPE, "SIGFPE");
	OneCrash(self, folder, "abort", SIGABRT, "SIGABRT");
	OneCrash(self, folder, "overflow", SIGSEGV, "SIGSEGV");
	OneCrash(self, folder, "thread", SIGSEGV, "SIGSEGV");
	OneCrash(self, folder, "threadoverflow", SIGSEGV, "SIGSEGV");   // a stack overflow on a second thread that gave itself an alternate stack: reported as the main thread's is
#ifndef __SANITIZE_ADDRESS__
	OneCrash(self, folder, "nomemory", SIGSEGV, "SIGSEGV");   // with no memory to be had the handler must still write the whole record: it asks for none
#else
	// UNDER THE ADDRESS SANITIZER this case cannot run: it limits the address space to 1 MiB, and the sanitizer's own shadow needs far more, so the child stops
	// before the case can answer. The plain build runs it, where it stays a gate; here it is said left out, in the words the run's check reads and counts
	// (tests/sanitizer-skips.txt names it)
	puts("  SKIPPED UNDER THE SANITIZER (nomemory) a crash with no memory to be had: the address space limited to 1 MiB leaves none for the sanitizer's own shadow; the plain build runs it");
#endif

	puts("A stack overflow on a thread that did not give itself an alternate stack is not reported (why the call exists):");
	{
		std::string const log = folder + "/avp_log_threadoverflow-bare.txt";
		FILE *file = fopen(log.c_str(), "wb");

		if (file)
		{
			fputs("log: the run starts\n", file);
			fclose(file);
		}

		int const ended = RunChild(self, "threadoverflow-bare");

		Check(ended == SIGSEGV && ReadWhole(log).find("crash:") == std::string::npos, "without the call the child still dies by SIGSEGV, and no record can be made (the handler has no stack to run on): the control for the check above");
	}

	puts("The places still have names when every descriptor is taken (the maps file was opened at start):");
	{
		std::string const log = folder + "/avp_log_nofiles.txt";
		FILE *file = fopen(log.c_str(), "wb");

		if (file)
		{
			fputs("log: the run starts\n", file);
			fclose(file);
		}

		int const ended = RunChild(self, "nofiles");
		std::string const stack = LineStarting(ReadWhole(log), "crash: on the stack:");

		Check(ended == SIGSEGV && stack.find(programName + "+") != std::string::npos && stack.find("? 0x") == std::string::npos, "with no descriptor left, the record still names its places (none is \"? 0x..\"): " + stack);
	}

	puts("When the maps text was cut the record says so:");
	{
		std::string const log = folder + "/avp_log_mapscut.txt";
		FILE *file = fopen(log.c_str(), "wb");

		if (file)
		{
			fputs("log: the run starts\n", file);
			fclose(file);
		}

		int const ended = RunChild(self, "mapscut");
		std::string const text = ReadWhole(log);

		Check(ended == SIGSEGV && text.find("crash: places may be wrong: the list of mappings was cut\n") != std::string::npos, "a cut list of mappings is said in the record, on a line of its own");
	}

	puts("The log's waiting lines come out before the crash lines (a thread of the log is woken by the handler):");
	{
		for (int mute = 0; mute < 2; mute++)
		{
			std::string const name = mute ? "flusher-mute" : "flusher";
			std::string const log = folder + "/avp_log_" + name + ".txt";
			FILE *file = fopen(log.c_str(), "wb");

			if (file)
			{
				fputs("log: the run starts\n", file);
				fclose(file);
			}

			timespec started, finished;

			clock_gettime(CLOCK_MONOTONIC, &started);

			int const ended = RunChild(self, name);

			clock_gettime(CLOCK_MONOTONIC, &finished);

			std::string const text = ReadWhole(log);
			size_t const waitingAt = text.find("log: the line that was still waiting\n");
			size_t const crashAt = text.find("crash: code ");
			double const seconds = (double)(finished.tv_sec - started.tv_sec) + (double)(finished.tv_nsec - started.tv_nsec) / 1e9;

			Check(ended == SIGSEGV && crashAt != std::string::npos, name + ": the child ends by its signal and the record is there");

			if (!mute)
			{
				Check(waitingAt != std::string::npos && waitingAt < crashAt, name + ": the line that was still waiting is in the log, BEFORE the crash lines");
			}
			else
			{
				Check(seconds < 2.5, name + ": a thread that never answers delays the record by well under the alarm: " + std::to_string(seconds) + " s in all");
			}
		}
	}

	puts("The editor closing itself on purpose (exit 3) says so in the log, after the log's waiting lines:");
	{
		std::string const log = folder + "/avp_log_onpurpose.txt";
		FILE *file = fopen(log.c_str(), "wb");

		if (file)
		{
			fputs("log: the run starts\n", file);
			fclose(file);
		}

		int const ended = RunChild(self, "onpurpose");
		std::string const text = ReadWhole(log);
		size_t const waitingAt = text.find("log: the line that was still waiting\n");
		size_t const wordsAt = text.find("Open Inteng closes on purpose: out of memory (a test). Nothing was saved over your level.\n");

		Check(ended == -3, "the program ends with exit 3: " + std::to_string(ended));
		Check(waitingAt != std::string::npos && wordsAt != std::string::npos && waitingAt < wordsAt && text.find("crash:") == std::string::npos, "its words are in the log, after the waiting line, and it is no crash record");
	}

	puts("A crash inside OUR handler (a test hook, right after the first line):");
	{
		std::string const log = folder + "/avp_log_inhandler.txt";
		FILE *file = fopen(log.c_str(), "wb");

		if (file)
		{
			fputs("log: the run starts\n", file);
			fclose(file);
		}

		int const ended = RunChild(self, "inhandler");
		std::string const text = ReadWhole(log);

		Check(ended == SIGSEGV, "the child ends at once by the signal, no loop and no hang: " + std::to_string(ended));
		Check(text.find("crash: code SIGSEGV") != std::string::npos && text.find("crash: code ", text.find("crash: code ") + 1) == std::string::npos && text.find("crash: on the stack:") == std::string::npos,
			"the first line is in the log, once, and nothing after it: the handler was stopped where it crashed");
	}

	puts("The positive control (no handler set: no crash line):");
	{
		std::string const log = folder + "/avp_log_plain-null.txt";
		FILE *file = fopen(log.c_str(), "wb");

		if (file)
		{
			fputs("log: the run starts\n", file);
			fclose(file);
		}

		int const ended = RunChild(self, "plain-null");

		Check(ended == SIGSEGV && ReadWhole(log).find("crash:") == std::string::npos, "with no handler the child still dies by SIGSEGV and the log has no crash line");
	}

	puts("The hostile set-ups for the log's name:");
	{
		std::string const target = folder + "/target.txt";
		std::string const linked = folder + "/avp_log_link.txt";
		FILE *file = fopen(target.c_str(), "wb");

		if (file)
		{
			fclose(file);
		}

		Check(symlink(target.c_str(), linked.c_str()) == 0, "the test made its link");

		int const ended = RunChild(self, "link");

		Check(ended == SIGSEGV, "a log that is a link: the child still dies by its signal");
		Check(ReadWhole(target).empty(), "and nothing was written through the link to the file it points at");

		std::string const pipe = folder + "/avp_log_pipe.txt";

		Check(mkfifo(pipe.c_str(), 0600) == 0, "the test made its pipe");

		int const reader = open(pipe.c_str(), O_RDONLY | O_NONBLOCK);
		int const endedPipe = RunChild(self, "pipe");
		char buffer[64];
		ssize_t const got = reader >= 0 ? read(reader, buffer, sizeof(buffer)) : -1;

		Check(endedPipe == SIGSEGV, "a log that is a pipe: the child still dies by its signal, and does not hang on it");
		Check(got <= 0, "and nothing was written into the pipe");

		if (reader >= 0)
		{
			close(reader);
		}

		std::string const directory = folder + "/avp_log_folder.txt";

		Check(mkdir(directory.c_str(), 0700) == 0, "the test made its folder");

		int const endedFolder = RunChild(self, "folder");

		Check(endedFolder == SIGSEGV, "a log that is a folder: the child still dies by its signal");

		// a HARD link: a second name for the same file. O_NOFOLLOW does not stop it and fstat says a plain file, so the file's link count is what refuses it (as the game's own log open does)
		std::string const hard = folder + "/avp_log_hard.txt";
		std::string const otherName = folder + "/some-other-name.txt";
		FILE *hardFile = fopen(hard.c_str(), "wb");

		if (hardFile)
		{
			fputs("log: the run starts\n", hardFile);
			fclose(hardFile);
		}

		Check(link(hard.c_str(), otherName.c_str()) == 0, "the test made a second name for the log");

		int const endedHard = RunChild(self, "hard");

		Check(endedHard == SIGSEGV, "a log with two names (a hard link): the child still dies by its signal");
		Check(ReadWhole(hard) == "log: the run starts\n" && ReadWhole(otherName) == "log: the run starts\n", "and nothing was written into it: the file the other name points at is as it was");
	}

	puts("The handler that was there before ours still runs:");
	{
		std::string const log = folder + "/avp_log_chain.txt";
		FILE *file = fopen(log.c_str(), "wb");

		if (file)
		{
			fputs("log: the run starts\n", file);
			fclose(file);
		}

		int const ended = RunChild(self, "chain");

		Check(ended == -77, "the earlier handler ran (its exit code 77): " + std::to_string(ended));
		Check(ReadWhole(log + ".marker") == "earlier handler ran\n", "it left its mark");
		Check(ReadWhole(log).find("crash: code SIGSEGV") != std::string::npos, "and our lines were written before it ran");
	}

	puts("A crash inside the handler (the earlier handler that ours calls crashes):");
	{
		std::string const log = folder + "/avp_log_chaincrash.txt";
		FILE *file = fopen(log.c_str(), "wb");

		if (file)
		{
			fputs("log: the run starts\n", file);
			fclose(file);
		}

		int const ended = RunChild(self, "chaincrash");
		std::string const text = ReadWhole(log);
		size_t firstAt = text.find("crash: code ");

		Check(ended == SIGSEGV, "the child ends at once by the signal, no loop, no hang: " + std::to_string(ended));
		Check(firstAt != std::string::npos && text.find("crash: code ", firstAt + 1) == std::string::npos, "and the record is there once");
	}

	std::string const clean = std::string("rm -rf ") + folder;
	int const cleaned = system(clean.c_str());

	(void)cleaned;
	printf("%s (%d checks, %d failed)\n", checksFailed ? "SOME CHECKS FAILED" : "All checks passed", checksRun, checksFailed);
	return checksFailed ? 1 : 0;
}
