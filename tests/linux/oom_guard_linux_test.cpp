// oom_guard_linux_test.cpp: the test of the Linux editor's out-of-memory guard (openinteng/platform/linux/stand-ins/oom_guard_linux.cpp). Written 2026-12-20 for AVP_OpenInteng.
// It is a program of its own and opens no window: CMakeLists.txt builds it with the editor, and "ctest --test-dir <build folder>" runs it.
//
// HOW IT WORKS. As the crash record's test: the program runs ITSELF once for each case ("child <case>"), in a folder of its own, and the parent reads what the child did to the files there and how
// it ended. A child that ends the program on purpose (the guard's close, exit 3) cannot be checked from inside, which is why each case is a child.
//
// WHAT IT CHECKS.
//   refuse:    a std::bad_alloc out of an action wrapped in OomGuard_Refusable, with the level untouched, is REFUSED: the call comes back false, the words ("Not enough memory for Save: nothing was
//              changed. Save your work soon.") wait for the status line, the 8 MiB reserve was given back and is taken again at the next way in, and the editor goes on (the next action runs).
//   changed:   the same, but the level's counters have moved (the action changed something before it threw): the editor CLOSES ON PURPOSE (exit 3), its line in the log.
//   reserve:   the reserve is held after the guard starts, and held again after a refusal and OomGuard_TakeTheReserveAgain.
//   closewait: THE WINDOW A LEVEL SAVE HAS. level_save.cpp puts the new file in place with a backup name: the old file first moves to the backup's name, then the new one takes the level's name, and
//              between the two the level's name is under NO file. The case does exactly that with a pause between the two moves, and the guard closes the editor in the middle of the pause: the
//              close must WAIT for the replace under way (it is marked by PutInPlace_UnderWay), so that when the program has ended the level's name holds the NEW file and the old one is under
//              the backup's name, and the log's second line says the save finished. (Without the wait the program ended inside the pause and the name was empty: the mutant run in the commit.)
//   closestuck: a replace that never finishes: the close waits kPutInPlace_MostWaitMs (10 s) and ends the program anyway, with exit 3 and a second line that names the files (their names, never a folder).
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#include <atomic>
#include <new>
#include <string>
#include <thread>

#include "oom_guard.h"
#include "put_in_place.h"
#include "../../openinteng/platform/linux/stand-ins/crash_report_linux.h"

// the game's log, which oom_guard_linux.cpp's OomGuard_LogTo writes a plain line to: nothing is read from it here
void LogString(const std::string &)
{
}

// The game's log also has a thread that writes its waiting lines for the crash handler (logString.cpp, LogStartCrashFlush), which OomGuard_LogTo starts and whose two descriptors it hands to the
// crash record. The game's own file is not linked here (it needs the game's whole log); this stand-in has the same protocol: it makes the two pipes and a thread that, on a byte, writes what the
// case below looks for (a file "flush-woken.txt" holding how many times it was started) and answers with a byte. The real one is tried by the game's tests/linux/log_crash_flush_test.cpp.
static int flushStarts = 0;

bool LogStartCrashFlush(int *wakeDescriptor, int *answerDescriptor)
{
	int wake[2], answer[2];

	flushStarts++;

	if (!wakeDescriptor || !answerDescriptor || pipe2(wake, O_CLOEXEC) != 0)
	{
		return false;
	}

	if (pipe2(answer, O_CLOEXEC | O_NONBLOCK) != 0)
	{
		close(wake[0]);
		close(wake[1]);
		return false;
	}

	fcntl(wake[1], F_SETFL, O_NONBLOCK);

	std::thread([readEnd = wake[0], answerEnd = answer[1], starts = flushStarts]()
	{
		char byte;

		while (read(readEnd, &byte, 1) == 1)
		{
			if (FILE *file = fopen("flush-woken.txt", "wb"))
			{
				fprintf(file, "woken after %d start(s)\n", starts);
				fclose(file);
			}

			ssize_t const wrote = write(answerEnd, "k", 1);

			(void)wrote;
		}
	}).detach();

	*wakeDescriptor = wake[1];
	*answerDescriptor = answer[0];
	return true;
}

static int checksRun = 0, checksFailed = 0;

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

static char const *const kCases[] = { "refuse", "changed", "reserve", "closewait", "closestuck", "flushstart" };

// a replace the way level_save.cpp does it with a backup name: the old file first moves aside, the new one then takes the name: two moves, with the level's name under NO file between them.
// The pause between them is the window. pauseMs 0 would be the real one (microseconds); here it is long enough to close the editor inside it.
static int windowPauseMs = 700;

static BOOL TwoMovesWithAPause(LPCSTR replaced, LPCSTR replacement, LPCSTR backup, DWORD, LPVOID, LPVOID)
{
	if (rename(replaced, backup) != 0)
	{
		return FALSE;
	}

	usleep((useconds_t)windowPauseMs * 1000);   // in the window: the level's name holds nothing

	return rename(replacement, replaced) == 0 ? TRUE : FALSE;
}

static void MakeFile(char const *name, char const *bytes)
{
	FILE *file = fopen(name, "wb");

	if (file)
	{
		fputs(bytes, file);
		fclose(file);
	}
}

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

	alarm(40);

	host::CrashReport_Install();

	char const *why = "";

	host::CrashReport_SetLog("avp_log.txt", &why);
	host::OomGuard_Start();
	host::OomGuard_NobodyWatching(true);

	OpenLevelFile *level = nullptr;

	if (which == "flushstart")
	{
		// the editor's start: OomGuard_LogTo starts the log's flush thread once and hands both descriptors to the crash record; then a crash must wake that thread (the record's lines wait for it)
		host::OomGuard_LogTo("avp_log.txt");
		printf("  %s the guard started the log's flush thread once (%d)\n", flushStarts == 1 ? "ok" : "FAILED", flushStarts);
		fflush(stdout);
		host::CrashReport_CrashNow(0);
		return 0;   // not reached: the crash does not come back
	}

	if (which == "refuse")
	{
		bool const heldAtStart = host::OomGuard_HoldsTheReserve();
		bool ran = false;
		bool const first = host::OomGuard_Refusable("Save", &level, []() { throw std::bad_alloc(); });
		char const *const words = host::OomGuard_Refusal();
		bool const gaveBack = !host::OomGuard_HoldsTheReserve();

		host::OomGuard_TakeTheReserveAgain();

		bool const tookAgain = host::OomGuard_HoldsTheReserve();

		host::OomGuard_RefusalShown();

		bool const second = host::OomGuard_Refusable("Save", &level, [&ran]() { ran = true; });

		printf("%s\n", heldAtStart ? "  ok the reserve is held after the guard starts" : "  FAILED the reserve is held after the guard starts");
		printf("%s\n", !first ? "  ok the bad_alloc out of the action is refused: the call says false" : "  FAILED the bad_alloc out of the action is refused: the call says false");
		printf("%s\n", words && strcmp(words, "Not enough memory for Save: nothing was changed. Save your work soon.") == 0 ? "  ok the words wait for the status line" : "  FAILED the words wait for the status line");
		printf("%s\n", gaveBack ? "  ok the reserve was given back by the refusal" : "  FAILED the reserve was given back by the refusal");
		printf("%s\n", tookAgain ? "  ok and taken again at the next way in" : "  FAILED and taken again at the next way in");
		printf("%s\n", host::OomGuard_Refusal() == nullptr ? "  ok once shown, no words wait" : "  FAILED once shown, no words wait");
		printf("%s\n", second && ran ? "  ok the editor goes on: the next action runs" : "  FAILED the editor goes on: the next action runs");
		return 0;
	}

	if (which == "changed")
	{
		host::OomGuard_RefusedNow("Save", &level, nullptr, 0, 5, 0);   // the counters read 0, 0 and 0 now: one has moved since the action began (5)
		return 0;   // not reached: the close ends the program
	}

	if (which == "reserve")
	{
		printf("%s\n", host::OomGuard_HoldsTheReserve() ? "  ok the reserve is held after the guard starts" : "  FAILED the reserve is held after the guard starts");
		host::OomGuard_TakeTheReserveAgain();
		printf("%s\n", host::OomGuard_HoldsTheReserve() ? "  ok and still held after taking it again" : "  FAILED and still held after taking it again");
		return 0;
	}

	if (which == "closewait" || which == "closestuck")
	{
		MakeFile("level.rif", "the old level");
		MakeFile("level.rif.writing", "the new level");

		windowPauseMs = which == "closewait" ? 700 : 60000;
		host::PutInPlace_TestsStep() = TwoMovesWithAPause;

		std::thread saver([]()
		{
			host::PutInPlace_UnderWay const underWay("level.rif", "level.rif.writing", "level.rif.bak");

			host::PutInPlace_Replace("level.rif", "level.rif.writing", "level.rif.bak");
		});

		saver.detach();

		while (!host::PutInPlace_AnyUnderWay())
		{
			usleep(1000);
		}

		usleep(150000);   // inside the window now (the old file is already under the backup's name)
		host::OomGuard_Close(host::OomClose::OutOfMemory, "Save");
	}

	return 0;
}

// ---- the parent ----------------------------------------------------------------------------------------------------------------------------------------------

static std::string testFolder;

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

static bool Exists(std::string const &path)
{
	struct stat kind;

	return stat(path.c_str(), &kind) == 0;
}

// the child's end: its signal, or minus its exit code; seconds: how long it ran; its own printed checks are added to this program's count
static int RunChild(char const *self, char const *which, double *seconds)
{
	std::string const out = testFolder + "/" + which + ".out";

	MakeFile((testFolder + "/avp_log.txt").c_str(), "log: the run starts\n");

	timespec started, finished;

	clock_gettime(CLOCK_MONOTONIC, &started);

	pid_t const pid = fork();

	if (pid == 0)
	{
		int const to = open(out.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0600);

		if (to >= 0)
		{
			dup2(to, 1);
			dup2(to, 2);
		}

		if (chdir(testFolder.c_str()) != 0)
		{
			_exit(125);
		}

		execl(self, self, "child", which, (char *)nullptr);
		_exit(126);
	}

	int status = 0;

	waitpid(pid, &status, 0);
	clock_gettime(CLOCK_MONOTONIC, &finished);

	if (seconds)
	{
		*seconds = (double)(finished.tv_sec - started.tv_sec) + (double)(finished.tv_nsec - started.tv_nsec) / 1e9;
	}

	std::string const said = ReadWhole(out);
	size_t at = 0;

	while (at < said.size())
	{
		size_t const end = said.find('\n', at);
		std::string const line = said.substr(at, end == std::string::npos ? std::string::npos : end - at);

		if (line.compare(0, 5, "  ok ") == 0 || line.compare(0, 9, "  FAILED ") == 0)
		{
			checksRun++;

			if (line[2] == 'F')
			{
				checksFailed++;
			}

			printf("%s\n", line.c_str());
		}

		if (end == std::string::npos)
		{
			break;
		}

		at = end + 1;
	}

	return WIFSIGNALED(status) ? WTERMSIG(status) : -WEXITSTATUS(status);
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

	char folderTemplate[] = "/tmp/oi-oom-test-XXXXXX";
	char *const made = mkdtemp(folderTemplate);

	if (!made)
	{
		printf("  FAILED a folder for the test could not be made\n");
		return 1;
	}

	testFolder = made;

	puts("A bad_alloc out of an action the guard may refuse, with the level untouched:");
	{
		int const ended = RunChild(self, "refuse", nullptr);

		Check(ended == 0, "the editor was not closed: the case ended by its own return");
	}

	puts("The same with the level changed before the throw: the editor closes on purpose:");
	{
		int const ended = RunChild(self, "changed", nullptr);
		std::string const log = ReadWhole(testFolder + "/avp_log.txt");

		Check(ended == -3, "exit 3, closed on purpose: " + std::to_string(ended));
		Check(log.find("Open Inteng closes on purpose: out of memory (Save)") != std::string::npos, "and its line is in the log");
	}

	puts("The editor's start asks the log for its flush thread and gives the crash record both descriptors, so a crash wakes it:");
	{
		RunChild(self, "flushstart", nullptr);

		std::string const woken = ReadWhole(testFolder + "/flush-woken.txt");
		std::string const log = ReadWhole(testFolder + "/avp_log.txt");

		Check(woken == "woken after 1 start(s)\n", "the crash woke the flush thread the guard started: " + woken);
		Check(log.find("crash: ") != std::string::npos, "and the crash record is in the log");
	}

	puts("The reserve:");
	RunChild(self, "reserve", nullptr);

	puts("A close in the middle of a level save's replace (the level's name is under no file between its two moves):");
	{
		double seconds = 0;
		int const ended = RunChild(self, "closewait", &seconds);
		std::string const log = ReadWhole(testFolder + "/avp_log.txt");

		Check(ended == -3, "the program ends with exit 3: " + std::to_string(ended));
		Check(Exists(testFolder + "/level.rif") && ReadWhole(testFolder + "/level.rif") == "the new level", "the level's name is NOT left empty: it holds the new file");
		Check(ReadWhole(testFolder + "/level.rif.bak") == "the old level", "and the old file is under the backup's name");
		Check(log.find("A save is under way, and the next line says whether it finished.") != std::string::npos && log.find("The save that was under way finished before Open Inteng closed.") != std::string::npos,
			"the log says a save was under way, and then that it finished");
		Check(seconds >= 0.6 && seconds < 5.0, "the close waited for it, and not for long: " + std::to_string(seconds) + " s");
	}

	puts("A close while a replace never ends: the wait has its limit (10 s), the names of the files are said, and no folder:");
	{
		double seconds = 0;
		int const ended = RunChild(self, "closestuck", &seconds);
		std::string const log = ReadWhole(testFolder + "/avp_log.txt");

		Check(ended == -3, "the program still ends with exit 3: " + std::to_string(ended));
		Check(seconds >= 9.5 && seconds < 15.0, "after about 10 s: " + std::to_string(seconds) + " s");
		Check(log.find("may not have finished, and nothing was deleted: ") != std::string::npos && log.find("level.rif") != std::string::npos && log.find(testFolder) == std::string::npos,
			"the second line names the files (names only: the test's folder is nowhere in the log)");
	}

	std::string const clean = std::string("rm -rf ") + testFolder;
	int const cleaned = system(clean.c_str());

	(void)cleaned;
	printf("%s (%d checks, %d failed)\n", checksFailed ? "SOME CHECKS FAILED" : "All checks passed", checksRun, checksFailed);
	return checksFailed ? 1 : 0;
}
