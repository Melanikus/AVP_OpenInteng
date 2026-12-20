// put_in_place_linux_test.cpp: the test of how the Linux editor puts a new file in an old one's place (openinteng/engine/files/put_in_place.h, with the Linux stand-ins under it:
// ReplaceFileA and WritePrivateProfileStringA in openinteng/platform/linux/stand-ins/windows_calls.cpp, CreateFileA and the rest in the game's os_compat_posix.cpp).
// Written 2026-12-20 for the Open Inteng Linux release. It is a program of its own and opens no window: CMakeLists.txt builds it with the editor, and "ctest --test-dir <build folder>"
// runs it. It works in a new folder that it makes inside the folder it runs in, and it takes that folder away at the end.
//
// WHAT IT IS FOR. The editor keeps its settings, and (through the same call) a level's save, by writing the new bytes to a new file beside the old one and putting it in the old one's place in
// one step. Windows' version of that step was tested on Windows (tests/host_put_in_place_test.cpp); here the SAME code runs over Linux's calls, and each way a file can be hostile is tried:
//   the target is a folder, a link, a pipe, read-only, one of two names of the same file; the new copy's own name is a link or a folder; the folder is not writable; the disk is full (a limit
//   on the size of a file, as a full disk is simulated); a name too long; a path with ".."; and a crash (the program killed at a random moment, again and again) between the new copy and the swap.
// A case that is a choice and not a mistake is printed as "FOUND:" and does not fail the test; the lines are the lead's to read. A case that is plainly wrong fails it.
// Every case counts the program's open files before and after (the entries of /proc/self/fd), and the whole test is built with AddressSanitizer and LeakSanitizer in the sanitizer run.
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <sys/prctl.h>
#include <sys/resource.h>
#include <sys/stat.h>
#include <sys/wait.h>

#include <string>

#include <windows.h>
#include "file_picker.h"
#include "put_in_place.h"

// windows_calls.cpp hands its file dialogs to the editor's own file picker. This test opens no dialog and has no picker.
host::FilePickerAnswer host::FilePicker_Run(host::FilePickerRequest const &, std::string *, std::string *)
{
	return host::FilePickerAnswer::NoFrames;
}

// windows_calls.cpp's ReplaceFileA calls this, when a test has set it, between the two moves of a replace with a backup (a place where a program can end): see the test below
extern void (*OI_TestsBetweenReplaceMoves)();

// ... and GiveOldMode calls this with the new file's name just before it opens that file to give it the old file's mode: a name can be swapped for a link there
extern void (*OI_TestsBeforeGiveMode)(const char *replacement);

static int checksRun = 0, checksFailed = 0, found = 0;

static void Check(bool holds, std::string const &what)
{
	checksRun++;
	printf("  %s %s\n", holds ? "ok" : "FAILED", what.c_str());

	if (!holds)
	{
		checksFailed++;
	}
}

// A thing found that is a choice of the stand-ins or the code, and not a mistake: said, never failed
static void Found(std::string const &what)
{
	found++;
	printf("  FOUND: %s\n", what.c_str());
}

static int OpenDescriptors()
{
	DIR *folder = opendir("/proc/self/fd");
	int count = 0;

	if (!folder)
	{
		return -1;
	}

	while (struct dirent *entry = readdir(folder))
	{
		if (entry->d_name[0] != '.')
		{
			count++;
		}
	}

	closedir(folder);
	return count - 1;
}

static bool SaveTest_Make(std::string const &name, std::string const &text, mode_t mode = 0644)
{
	int const file = open(name.c_str(), O_WRONLY | O_CREAT | O_TRUNC, mode);

	if (file < 0)
	{
		return false;
	}

	bool const good = write(file, text.data(), text.size()) == (ssize_t)text.size();

	return close(file) == 0 && good && chmod(name.c_str(), mode) == 0;
}

static bool SaveTest_Text(std::string const &name, std::string *text)
{
	FILE *file = fopen(name.c_str(), "rb");

	if (!file)
	{
		return false;
	}

	char chunk[4096];
	size_t got;

	text->clear();

	while ((got = fread(chunk, 1, sizeof chunk, file)) > 0)
	{
		text->append(chunk, got);
	}

	fclose(file);
	return true;
}

static bool Holds(std::string const &name, std::string const &want)
{
	std::string text;

	return SaveTest_Text(name, &text) && text == want;
}

static bool Absent(std::string const &name)
{
	struct stat seen;

	return lstat(name.c_str(), &seen) != 0 && errno == ENOENT;
}

static bool IsLink(std::string const &name)
{
	struct stat seen;

	return lstat(name.c_str(), &seen) == 0 && S_ISLNK(seen.st_mode);
}

static bool IsFolder(std::string const &name)
{
	struct stat seen;

	return lstat(name.c_str(), &seen) == 0 && S_ISDIR(seen.st_mode);
}

// No file of this folder is left but the ones named (the new copies, "<file>.writing", must not be left behind by a refusal)
static std::string Listing(std::string const &folder)
{
	DIR *dir = opendir(folder.c_str());
	std::string names;

	if (!dir)
	{
		return "?";
	}

	while (struct dirent *entry = readdir(dir))
	{
		if (entry->d_name[0] != '.')
		{
			names += std::string(names.empty() ? "" : " ") + entry->d_name;
		}
	}

	closedir(dir);
	return names;
}

static void Clean(std::string const &folder)
{
	chmod(folder.c_str(), 0755);

	DIR *dir = opendir(folder.c_str());

	if (!dir)
	{
		return;
	}

	while (struct dirent *entry = readdir(dir))
	{
		std::string const name = entry->d_name;

		if (name == "." || name == "..")
		{
			continue;
		}

		std::string const path = folder + "/" + name;

		if (IsFolder(path))
		{
			Clean(path);
			rmdir(path.c_str());
		}
		else
		{
			chmod(path.c_str(), 0644);
			unlink(path.c_str());
		}
	}

	closedir(dir);
}

static std::string root;
static int caseNumber = 0;

// A new folder of its own for a case, with its open files counted: the folder is gone and the count is the same at its end
struct Case
{
	std::string folder;
	int before;
	char const *name;

	explicit Case(char const *what) : before(OpenDescriptors()), name(what)
	{
		folder = root + "/case" + std::to_string(++caseNumber);
		mkdir(folder.c_str(), 0755);
		printf(" %s\n", what);
	}

	~Case()
	{
		Check(OpenDescriptors() == before, std::string(name) + ": no file is left open");
		Clean(folder);
		rmdir(folder.c_str());
	}
};

static bool Write(std::string const &target, std::string const &bytes, bool there, std::string *why = nullptr, bool *filesLeft = nullptr)
{
	std::string reason;
	bool left = false;
	bool const done = host::PutInPlace_WriteSmallFile(target.c_str(), bytes, there, why ? why : &reason, filesLeft ? filesLeft : &left);

	return done;
}

// Runs work in a program of its own and waits at most seconds for it: true when it finished (its exit status in *status), false when it was still going and was ended (a pipe that is waited for)
static bool FinishesIn(int seconds, int (*work)(), int *status)
{
	pid_t const child = fork();

	if (child == 0)
	{
		prctl(PR_SET_PDEATHSIG, SIGKILL);   // a child that waits in open() must not outlive a test that was stopped
		_exit(work());
	}

	bool finished = false;
	int raw = 0;

	for (int tenths = 0; tenths < seconds * 10 && child > 0 && !finished; tenths++)
	{
		struct timespec tick = { 0, 100000000 };

		finished = waitpid(child, &raw, WNOHANG) == child;

		if (!finished)
		{
			nanosleep(&tick, nullptr);
		}
	}

	if (!finished && child > 0)
	{
		kill(child, SIGKILL);
		waitpid(child, &raw, 0);
	}

	*status = WIFEXITED(raw) ? WEXITSTATUS(raw) : -1;
	return finished;
}

static std::string fifoPath;

static int WriteASettingToTheFifo()
{
	std::string why;
	bool left = false;

	return host::PutInPlace_WriteSetting(fifoPath.c_str(), "Editor", "CameraSpeed", "9", &why, &left) ? 2 : 0;
}

// As the editor's own callers write: whether the target is there is asked of the disk (a folder is not a file, so it is "not there")
static bool WriteAsTheEditorDoes(std::string const &target, std::string const &bytes)
{
	return Write(target, bytes, host::PutInPlace_IsThere(target));
}

int main()
{
	signal(SIGXFSZ, SIG_IGN);   // a file past its size limit (the full disk, below) is an error of the write, not the end of the program

	char folderMade[] = "put_in_place_linux_test.XXXXXX";
	char here[4096];

	if (!mkdtemp(folderMade) || !getcwd(here, sizeof here))
	{
		printf("  FAILED no folder to work in: %s\n", strerror(errno));
		printf("checks 1; failed 1\n");
		return 1;
	}

	root = std::string(here) + "/" + folderMade;
	bool const superuser = geteuid() == 0;
	std::string const oldBytes = "[Editor]\nCameraSpeed=6\n", newBytes = "[Editor]\nCameraSpeed=9\n";

	// 1. THE PLAIN CASES: a file replaced; a file made where none was; no new copy left beside either
	{
		Case c("a small file is replaced");
		std::string const target = c.folder + "/settings.ini", why;

		SaveTest_Make(target, oldBytes);
		Check(Write(target, newBytes, true), "replaced: the call says so");
		Check(Holds(target, newBytes), "replaced: the file holds the new bytes");
		Check(Listing(c.folder) == "settings.ini", "replaced: nothing is left beside it (" + Listing(c.folder) + ")");
	}
	{
		Case c("a small file is made where none was");
		std::string const target = c.folder + "/new.ini";

		Check(Write(target, newBytes, false), "made: the call says so");
		Check(Holds(target, newBytes) && Listing(c.folder) == "new.ini", "made: the file holds the bytes, nothing is left beside it");
	}
	{
		Case c("the mode of the file replaced");
		std::string const target = c.folder + "/private.ini";
		struct stat seen;

		SaveTest_Make(target, oldBytes, 0600);
		Write(target, newBytes, true);

		bool const there = stat(target.c_str(), &seen) == 0;

		Check(there && (seen.st_mode & 07777) == 0600, "a settings file of mode 0600 stays 0600 after a write (Windows' replace merges the old file's attributes into the new one, and so does this)");

		SaveTest_Make(target, oldBytes, 0640);
		Write(target, newBytes, true);
		Check(stat(target.c_str(), &seen) == 0 && (seen.st_mode & 07777) == 0640, "a settings file of mode 0640 stays 0640");
	}

	// 2. THE TARGET IS NOT A PLAIN FILE
	{
		Case c("the target is a folder");
		std::string const target = c.folder + "/settings.ini";

		mkdir(target.c_str(), 0755);
		SaveTest_Make(target + "/inside.txt", "inside");
		Check(!WriteAsTheEditorDoes(target, newBytes), "a folder: the write is refused");
		Check(IsFolder(target) && Holds(target + "/inside.txt", "inside"), "a folder: it is still a folder, with what was in it");
		Check(Listing(c.folder) == "settings.ini", "a folder: no new copy is left beside it (" + Listing(c.folder) + ")");
		Check(!Write(target, newBytes, true), "a folder (the caller wrongly says it is a file): the write is refused too");
		Check(IsFolder(target) && Holds(target + "/inside.txt", "inside"), "a folder (the caller wrongly says it is a file): it is still a folder, with what was in it");
	}
	{
		Case c("the target is a link to a file");
		std::string const real = c.folder + "/real.ini", target = c.folder + "/settings.ini";

		SaveTest_Make(real, oldBytes);
		symlink("real.ini", target.c_str());
		Write(target, newBytes, true);
		Check(Holds(real, oldBytes), "a link: the file it points at is as it was (never written through)");
		// THE CHOICE, kept: a link standing in the settings file's place is a NAME, and the name is taken over by a plain file with the new bytes (the link is gone, the file it pointed at untouched).
		// The write never goes through a link; a settings file that is a link (a dotfile kept elsewhere) becomes a plain file the first time the editor keeps a setting.
		Check(!IsLink(target) && Holds(target, newBytes), "a link: its name is taken over by a plain file with the new bytes");
	}
	{
		Case c("the target is a link to nothing");
		std::string const target = c.folder + "/settings.ini";

		symlink("nowhere.ini", target.c_str());
		bool const done = Write(target, newBytes, false);

		Check(Absent(c.folder + "/nowhere.ini"), "a dangling link: nothing is made at the place it points to");
		(void)done;
	}
	if (!superuser)
	{
		Case c("the target is a pipe");
		std::string const target = c.folder + "/settings.ini";
		struct stat seen;

		mkfifo(target.c_str(), 0644);
		bool const done = WriteAsTheEditorDoes(target, newBytes);

		Check(!done && lstat(target.c_str(), &seen) == 0 && S_ISFIFO(seen.st_mode), "a pipe: refused, and still a pipe");
	}
	{
		Case c("the target is read-only");
		std::string const target = c.folder + "/settings.ini";

		SaveTest_Make(target, oldBytes, 0444);

		std::string why;
		bool left = false;
		bool const done = host::PutInPlace_WriteSmallFile(target.c_str(), newBytes, true, &why, &left);

		Check(!done && Holds(target, oldBytes), "read-only: refused, the file is as it was (Linux's rename would ignore the file's own mode)");
		Check(why.find("read-only") != std::string::npos, "read-only: the words say so (" + why + ")");
		Check(Listing(c.folder) == "settings.ini", "read-only: no new copy is left beside it (" + Listing(c.folder) + ")");

		std::string why2;
		Check(!host::PutInPlace_WriteSetting(target.c_str(), "Editor", "CameraSpeed", "9", &why2, &left) && Holds(target, oldBytes) && why2.find("read-only") != std::string::npos, "read-only, a setting: refused with words, the file as it was");
	}
	{
		Case c("the target has a second name");
		std::string const target = c.folder + "/settings.ini", other = c.folder + "/other-name.ini";

		SaveTest_Make(target, oldBytes);
		link(target.c_str(), other.c_str());
		Check(Write(target, newBytes, true), "a second name: the write is made");
		Check(Holds(target, newBytes), "a second name: the file holds the new bytes");
		Check(Holds(other, oldBytes), "a second name: the other name is as it was (the write put a new file in the name's place, it did not change the one the two names share)");
	}

	if (!superuser)
	{
		Case c("a setting asked of a settings file that is a pipe");
		struct stat seen;
		int status = -2;

		fifoPath = c.folder + "/AVP_OpenInteng.ini";
		mkfifo(fifoPath.c_str(), 0644);

		bool const finished = FinishesIn(10, WriteASettingToTheFifo, &status);

		Check(finished && status == 0, std::string("a pipe as the settings file: the setting is refused and nothing waits for a reader") + (finished ? "" : " (IT WAITED: the program was ended after 10 seconds)"));
		Check(lstat(fifoPath.c_str(), &seen) == 0 && S_ISFIFO(seen.st_mode), "a pipe as the settings file: still a pipe");
	}

	// A SETTING ASKED OF A SETTINGS FILE THAT IS A LINK TO A PRIVATE FILE (a link planted in the program's folder, or unpacked from a downloaded archive): the setting is refused with words, the link is
	// still a link, the private file is as it was, and its bytes are never copied into a file of the settings file's name
	if (!superuser)
	{
		Case c("a setting asked of a settings file that is a link to a private file");
		std::string const secret = "PRIVATE-KEY-BYTES\nnot for anyone else\n", privateFile = c.folder + "/private.key", ini = c.folder + "/AVP_OpenInteng.ini";
		struct stat seen = {};

		SaveTest_Make(privateFile, secret);
		chmod(privateFile.c_str(), 0600);
		symlink("private.key", ini.c_str());

		std::string why2;
		bool left = false;

		Check(!host::PutInPlace_WriteSetting(ini.c_str(), "Editor", "CameraSpeed", "9", &why2, &left), "a link as the settings file: the setting is refused (" + why2 + ")");
		Check(!why2.empty() && why2.find("link") != std::string::npos, "a link as the settings file: the words say it is a link");
		Check(lstat(ini.c_str(), &seen) == 0 && S_ISLNK(seen.st_mode), "a link as the settings file: still a link, never taken over");
		Check(Holds(privateFile, secret) && stat(privateFile.c_str(), &seen) == 0 && (seen.st_mode & 0777) == 0600, "a link as the settings file: the private file is as it was, mode 0600");
		Check(Absent(ini + ".writing") && !left, "a link as the settings file: no new copy is left beside it");
	}

	// THE NEW COPY IS NEVER WIDER THAN THE FILE IT REPLACES, from the moment it is made: a settings file of mode 0600 has its new bytes in "<name>.writing" while they are written, flushed
	// and (when the program ends first) for good; at 0644 another user of the machine could read them there
	{
		Case c("the new copy of a private settings file");
		std::string const target = c.folder + "/AVP_OpenInteng.ini", fresh = target + ".writing";
		struct stat seen = {};
		std::string why2;

		SaveTest_Make(target, oldBytes);
		chmod(target.c_str(), 0600);

		Check(host::PutInPlace_MakeNewCopy(target.c_str(), newBytes, true, &why2), "a private settings file: its new copy is made");
		bool const statted = stat(fresh.c_str(), &seen) == 0;

		Check(statted && (seen.st_mode & 077) == 0, "a private settings file (0600): its new copy has no bit for the group or others (mode " + std::to_string(seen.st_mode & 0777) + ")");
		unlink(fresh.c_str());
	}

	// THE REPLACED FILE'S MODE IS GIVEN THROUGH THE OPEN NEW FILE, NEVER THROUGH ITS NAME (ReplaceFileA's GiveOldMode opens the new file with O_NOFOLLOW and uses fchmod): a name can be swapped for a link to
	// another file after it was looked at, and a chmod by name would then change that other file's mode. Here the new file's name is made a link to a victim (mode 0604) at that very place (the hook),
	// the replaced file has a third mode (0640) and the new file a fourth (0600): the victim must stay 0604 with its bytes. The modes differ so that a chmod by name, which would give the victim 0640, shows.
	{
		Case c("the new file's name is swapped for a link before the old mode is given");
		static std::string victimName;
		std::string const replaced = c.folder + "/replaced.ini", replacement = c.folder + "/replacement.ini", victim = c.folder + "/victim.txt";
		struct stat seen = {};

		SaveTest_Make(replaced, oldBytes);
		chmod(replaced.c_str(), 0640);
		SaveTest_Make(replacement, newBytes);
		chmod(replacement.c_str(), 0600);
		SaveTest_Make(victim, "the victim");
		chmod(victim.c_str(), 0604);
		victimName = "victim.txt";
		OI_TestsBeforeGiveMode = [](const char *name) { unlink(name); symlink(victimName.c_str(), name); };
		ReplaceFileA(replaced.c_str(), replacement.c_str(), nullptr, 0, nullptr, nullptr);
		OI_TestsBeforeGiveMode = nullptr;

		bool const victimThere = stat(victim.c_str(), &seen) == 0;   // (read before the words are made: the order a call's arguments are worked out in is not fixed)

		Check(victimThere && (seen.st_mode & 0777) == 0604 && Holds(victim, "the victim"), "a new file's name swapped for a link: the victim keeps its mode, 0604 (mode " + std::to_string(seen.st_mode & 0777) + "), and its bytes");
	}

	// THE MODE IS GIVEN THROUGH THE OPEN NEW COPY, NEVER THROUGH ITS NAME (OI_NewCopyTakesModeOf uses fchmod on the file it holds): a name can be swapped for a link to another file after the copy
	// is made, and a chmod by name would then change that other file's mode. Here the held copy is moved away and its name made a link to a victim of ANOTHER mode (0604), and the settings file
	// has a third (0640): the held copy must end at 0640 and the victim stay at 0604. The three modes differ so that a chmod by name, which would give the victim 0640, shows.
	{
		Case c("the new copy's name is swapped for a link before its mode is given");
		std::string const target = c.folder + "/settings.ini", fresh = target + ".writing", moved = target + ".moved", victim = c.folder + "/victim.txt";
		struct stat seen = {};

		SaveTest_Make(target, oldBytes);
		chmod(target.c_str(), 0640);
		SaveTest_Make(victim, "the victim");
		chmod(victim.c_str(), 0604);

		HANDLE const held = CreateFileA(fresh.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
		bool const swapped = held != INVALID_HANDLE_VALUE && rename(fresh.c_str(), moved.c_str()) == 0 && symlink("victim.txt", fresh.c_str()) == 0;
		bool const given = swapped && OI_NewCopyTakesModeOf(held, target.c_str());

		Check(swapped && given, "a name swapped for a link: the mode is still given (through the open copy)");
		bool const movedThere = stat(moved.c_str(), &seen) == 0;
		int const movedMode = (int)(seen.st_mode & 0777);
		bool const victimThere = stat(victim.c_str(), &seen) == 0;
		int const victimMode = (int)(seen.st_mode & 0777);

		Check(movedThere && movedMode == 0640, "a name swapped for a link: the open copy took the settings file's mode, 0640 (mode " + std::to_string(movedMode) + ")");
		Check(victimThere && victimMode == 0604 && Holds(victim, "the victim"), "a name swapped for a link: the victim's mode is still 0604 (mode " + std::to_string(victimMode) + "), its bytes as they were");

		if (held != INVALID_HANDLE_VALUE)
		{
			CloseHandle(held);
		}
	}

	// 3. THE NEW COPY'S OWN NAME IS TAKEN BY SOMETHING HOSTILE
	{
		Case c("the new copy's name is a link to a victim file");
		std::string const target = c.folder + "/settings.ini", victim = c.folder + "/victim.txt";

		SaveTest_Make(target, oldBytes);
		SaveTest_Make(victim, "the victim");
		symlink("victim.txt", (target + ".writing").c_str());
		Write(target, newBytes, true);
		Check(Holds(victim, "the victim"), "a link where the new copy goes: the file it points at is never written");
		Check(Holds(target, newBytes) || Holds(target, oldBytes), "a link where the new copy goes: the settings file is whole, old or new");
	}
	{
		Case c("the new copy's name is a folder");
		std::string const target = c.folder + "/settings.ini";

		SaveTest_Make(target, oldBytes);
		mkdir((target + ".writing").c_str(), 0755);
		SaveTest_Make(target + ".writing/inside.txt", "inside");
		bool const done = Write(target, newBytes, true);

		Check(!done, "a folder where the new copy goes: the write is refused");
		Check(Holds(target, oldBytes) && Holds(target + ".writing/inside.txt", "inside"), "a folder where the new copy goes: the settings file is as it was and the folder is as it was");
	}
	{
		Case c("an earlier write's new copy is there, and the file is too");
		std::string const target = c.folder + "/settings.ini";

		SaveTest_Make(target, oldBytes);
		SaveTest_Make(target + ".writing", "an earlier write's");
		Check(Write(target, newBytes, true), "an earlier copy: the write is made");
		Check(Holds(target, newBytes) && Listing(c.folder) == "settings.ini", "an earlier copy: the file holds the new bytes and the old copy is cleared");
	}
	{
		Case c("an earlier write's new copy is there and the file is not (it may be the only copy)");
		std::string const target = c.folder + "/settings.ini";

		SaveTest_Make(target + ".writing", "the only copy there is");
		bool const done = Write(target, newBytes, false);

		Check(!done && Holds(target + ".writing", "the only copy there is"), "the only copy: refused, and the copy is not deleted");
	}

	// 4. THE FOLDER, THE DISK, THE NAME
	if (!superuser)
	{
		Case c("the folder is not writable");
		std::string const target = c.folder + "/settings.ini";

		SaveTest_Make(target, oldBytes);
		chmod(c.folder.c_str(), 0555);
		bool const done = Write(target, newBytes, true);

		chmod(c.folder.c_str(), 0755);
		Check(!done && Holds(target, oldBytes) && Listing(c.folder) == "settings.ini", "a folder that can't be written: refused, the file as it was, nothing left beside it");
	}
	{
		Case c("the disk is full (a limit on a file's size)");
		std::string const target = c.folder + "/settings.ini";
		struct rlimit before, limit;

		SaveTest_Make(target, oldBytes);
		getrlimit(RLIMIT_FSIZE, &before);
		limit = before;
		limit.rlim_cur = 4096;
		setrlimit(RLIMIT_FSIZE, &limit);
		bool const done = Write(target, std::string(100000, 'x'), true);

		setrlimit(RLIMIT_FSIZE, &before);
		Check(!done, "a full disk: the write is refused");
		Check(Holds(target, oldBytes), "a full disk: the file is as it was");
		Check(Listing(c.folder) == "settings.ini", "a full disk: the half-written new copy is not left (" + Listing(c.folder) + ")");
	}
	{
		Case c("a name that is too long");
		std::string const target = c.folder + "/" + std::string(300, 'n') + ".ini";

		Check(!Write(target, newBytes, false), "a name of 300 letters: refused");
		Check(Listing(c.folder).empty(), "a name of 300 letters: nothing is made");
	}
	{
		Case c("a path of more than 4096 letters");
		std::string deep = c.folder;

		for (int i = 0; i < 100; i++)
		{
			deep += "/" + std::string(60, 'd');
		}

		Check(!Write(deep + "/settings.ini", newBytes, false), "a path of 6000 letters: refused");
		Check(Listing(c.folder).empty(), "a path of 6000 letters: nothing is made");
	}
	{
		Case c("a path with ..");
		std::string const sub = c.folder + "/sub";

		mkdir(sub.c_str(), 0755);
		std::string const target = sub + "/../settings.ini";

		Check(Write(target, newBytes, false), "a path with ..: written");
		Check(Holds(c.folder + "/settings.ini", newBytes) && Listing(sub).empty(), "a path with ..: the file is where the path says (in the folder above), nothing is left in the folder it passed through");
	}

	// 5. A CRASH BETWEEN THE NEW COPY AND THE SWAP
	{
		Case c("the program ends after the new copy is made, before the swap");
		std::string const target = c.folder + "/settings.ini";

		SaveTest_Make(target, oldBytes);

		pid_t const child = fork();

		if (child == 0)
		{
			std::string why;

			host::PutInPlace_MakeNewCopy(target.c_str(), newBytes, true, &why);
			_exit(0);   // the program ends here: the new copy is made and flushed, the swap never comes
		}

		if (child > 0) waitpid(child, nullptr, 0);
		Check(Holds(target, oldBytes), "ended before the swap: the file is the old one, whole");
		Check(Holds(target + ".writing", newBytes), "ended before the swap: the new copy is whole beside it");
		Check(Write(target, newBytes, true) && Holds(target, newBytes) && Listing(c.folder) == "settings.ini", "the next write: made, and it clears the copy the crash left");
	}
	{
		Case c("the program is killed again and again while it writes");
		std::string const target = c.folder + "/settings.ini";
		std::string const a = "[A]\n" + std::string(6000, 'a') + "\n", b = "[B]\n" + std::string(6000, 'b') + "\n";
		int whole = 0, bad = 0;

		SaveTest_Make(target, a);
		srand(12345);

		for (int round = 0; round < 80; round++)
		{
			pid_t const child = fork();

			if (child == 0)
			{
				prctl(PR_SET_PDEATHSIG, SIGKILL);
				for (int i = 0; i < 100000; i++)
				{
					Write(target, (i & 1) ? a : b, true);
				}

				_exit(0);
			}

			struct timespec wait = { 0, (long)(rand() % 6000000 + 200000) };

			nanosleep(&wait, nullptr);
			if (child > 0) kill(child, SIGKILL);   // never kill(-1): a failed fork must not end every process of the user
			if (child > 0) waitpid(child, nullptr, 0);

			std::string text;

			if (SaveTest_Text(target, &text) && (text == a || text == b))
			{
				whole++;
			}
			else
			{
				bad++;
			}
		}

		Check(bad == 0 && whole == 80, "killed 80 times at random moments: the settings file was always whole, the old one or the new one (" + std::to_string(whole) + " of 80)");
		unlink((target + ".writing").c_str());
	}

	// 6. THE SETTING'S OWN WRITER (the editor's every kept setting: camera speed, view distance, font scale ...)
	{
		Case c("a setting kept in a settings file, by the full path the Linux editor gives it");
		std::string const target = c.folder + "/AVP_OpenInteng.ini";
		std::string why;
		bool left = false;

		SaveTest_Make(target, "[Editor]\nCameraSpeed=6\nFontScale=1.5\n");
		bool const done = host::PutInPlace_WriteSetting(target.c_str(), "Editor", "CameraSpeed", "9", &why, &left);

		Check(done, "a setting: kept (" + std::string(done ? "" : why) + ")");
		Check(Holds(target, "[Editor]\nCameraSpeed=9\nFontScale=1.5\n"), "a setting: the key is changed and every other line is kept");
		Check(Listing(c.folder) == "AVP_OpenInteng.ini", "a setting: nothing is left beside the file (" + Listing(c.folder) + ")");
	}
	{
		Case c("a setting kept where there is no settings file yet");
		std::string const target = c.folder + "/AVP_OpenInteng.ini";
		std::string why;
		bool left = false;

		bool const done = host::PutInPlace_WriteSetting(target.c_str(), "Editor", "CameraSpeed", "9", &why, &left);

		Check(done && Holds(target, "[Editor]\nCameraSpeed=9\n"), "a setting with no file: the file is made with the key (" + std::string(done ? "" : why) + ")");
	}
	{
		Case c("a setting with words that would make another line");
		std::string const target = c.folder + "/AVP_OpenInteng.ini";
		std::string why;
		bool left = false;

		SaveTest_Make(target, "[Editor]\nCameraSpeed=6\n");
		bool const done = host::PutInPlace_WriteSetting(target.c_str(), "Editor", "CameraSpeed", "9\n[Evil]\nx=1", &why, &left);

		Check(!done && Holds(target, "[Editor]\nCameraSpeed=6\n"), "a value with a new-line: refused, the file is as it was");
	}
	{
		Case c("a setting asked of a name that is not a whole path");
		std::string why;
		bool left = false;

		Check(!host::PutInPlace_WriteSetting("AVP_OpenInteng.ini", "Editor", "CameraSpeed", "9", &why, &left), "a bare name: refused (a relative name would be looked up in two places)");
		Check(Listing(root).find("AVP_OpenInteng.ini") == std::string::npos, "a bare name: nothing is made");
	}

	// 7. THE REPLACE STEP ITSELF, with a backup (the level's save)
	{
		Case c("replace with a backup: the plain way");
		std::string const target = c.folder + "/level.rif", fresh = c.folder + "/level.rif.saving", backup = c.folder + "/level.rif.bak.saving";

		SaveTest_Make(target, "old level");
		SaveTest_Make(fresh, "new level");
		Check(host::PutInPlace_Replace(target.c_str(), fresh.c_str(), backup.c_str()), "with a backup: replaced");
		Check(Holds(target, "new level") && Holds(backup, "old level") && Absent(fresh), "with a backup: the new level is in place, the old one is under the backup's name, the new copy's name is free");
	}
	{
		Case c("replace: the target is a folder, and a backup is named");
		std::string const target = c.folder + "/level.rif", fresh = c.folder + "/level.rif.saving", backup = c.folder + "/level.rif.bak.saving";

		mkdir(target.c_str(), 0755);
		SaveTest_Make(target + "/inside.txt", "inside");
		SaveTest_Make(fresh, "new level");
		bool const done = host::PutInPlace_Replace(target.c_str(), fresh.c_str(), backup.c_str());

		Check(!done, "a folder as the target: the replace is refused (Windows refuses it)");
		Check(IsFolder(target) && Holds(target + "/inside.txt", "inside") && Absent(backup), "a folder as the target: it was not moved to the backup's name, and is as it was");
	}
	{
		Case c("replace: the new copy is a folder");
		std::string const target = c.folder + "/level.rif", fresh = c.folder + "/level.rif.saving", backup = c.folder + "/level.rif.bak.saving";

		SaveTest_Make(target, "old level");
		mkdir(fresh.c_str(), 0755);
		bool const done = host::PutInPlace_Replace(target.c_str(), fresh.c_str(), backup.c_str());

		Check(!done && Holds(target, "old level") && Absent(backup) && IsFolder(fresh), "a folder as the new copy: refused, nothing moved");
	}
	{
		Case c("replace: a file replaced by itself");
		std::string const target = c.folder + "/level.rif";

		SaveTest_Make(target, "the level");
		bool const done = host::PutInPlace_Replace(target.c_str(), target.c_str(), nullptr);

		Check(!done && Holds(target, "the level"), "a file replaced by itself: refused, the file is whole");
	}
	{
		Case c("replace: the backup is the same file as the new copy, or as the file replaced");
		std::string const target = c.folder + "/level.rif", fresh = c.folder + "/level.rif.saving", second = c.folder + "/level.rif.second";

		SaveTest_Make(target, "old level");
		SaveTest_Make(fresh, "new level");
		Check(!host::PutInPlace_Replace(target.c_str(), fresh.c_str(), fresh.c_str()), "the backup named as the new copy: refused");
		Check(Holds(target, "old level") && Holds(fresh, "new level"), "the backup named as the new copy: both files are as they were (the new bytes are not lost)");
		Check(!host::PutInPlace_Replace(target.c_str(), fresh.c_str(), target.c_str()), "the backup named as the file replaced: refused");
		Check(Holds(target, "old level") && Holds(fresh, "new level"), "the backup named as the file replaced: both files are as they were");

		link(fresh.c_str(), second.c_str());   // the backup is another NAME of the new copy
		Check(!host::PutInPlace_Replace(target.c_str(), fresh.c_str(), second.c_str()), "the backup is a second name of the new copy: refused");
		Check(Holds(target, "old level") && Holds(fresh, "new level") && Holds(second, "new level"), "the backup is a second name of the new copy: nothing moved");
	}
	{
		Case c("replace: an older backup is there");
		std::string const target = c.folder + "/level.rif", fresh = c.folder + "/level.rif.saving", backup = c.folder + "/level.rif.bak.saving";

		SaveTest_Make(target, "old level");
		SaveTest_Make(fresh, "new level");
		SaveTest_Make(backup, "an older backup");
		Check(host::PutInPlace_Replace(target.c_str(), fresh.c_str(), backup.c_str()) && Holds(backup, "old level"), "an older backup: replaced by the level that was there, only now");
	}
	{
		Case c("replace with a backup: the program ends between the two moves");
		std::string const target = c.folder + "/level.rif", fresh = c.folder + "/level.rif.saving", backup = c.folder + "/level.rif.bak.saving";

		SaveTest_Make(target, "old level");
		SaveTest_Make(fresh, "new level");

		pid_t const child = fork();

		if (child == 0)
		{
			// the program ends between the two moves of the replace, at the place the stand-in says it can
			OI_TestsBetweenReplaceMoves = []() { _exit(0); };
			host::PutInPlace_Replace(target.c_str(), fresh.c_str(), backup.c_str());
			_exit(1);
		}

		if (child > 0) waitpid(child, nullptr, 0);

		// THE LEVEL'S NAME IS NEVER EMPTY: ended between the moves, the level's name holds a whole level (the old one: the new one is still beside it), and the backup's name holds the old one too
		Check(Holds(target, "old level"), "ended between the moves: the level's name still holds the old level, whole");
		Check(Holds(fresh, "new level"), "ended between the moves: the new level is whole under its own name");
		Check(Holds(backup, "old level") || Absent(backup), "ended between the moves: the backup's name holds the old level, or nothing");
		// ... AND WITH ONE NAME ONLY: a level with two names is one the editor will not save over (the save refuses a hard link's names), so a program ended here must not leave one
		struct stat named = {};
		bool const statted = stat(target.c_str(), &named) == 0;
		Check(statted && named.st_nlink == 1, "ended between the moves: the level's file has one name only (" + std::to_string((long)named.st_nlink) + ")");
	}
	{
		// A refused replace changes nothing, the new file's mode included (the replaced file's mode was given to the new file before the refusal was made)
		Case c("replace: refused because the backup is a second name of the new file");
		std::string const target = c.folder + "/level.rif", fresh = c.folder + "/level.rif.saving", second = c.folder + "/level.rif.bak.saving";
		struct stat seen = {};

		SaveTest_Make(target, "old level");
		chmod(target.c_str(), 0660);
		SaveTest_Make(fresh, "new level");
		chmod(fresh.c_str(), 0600);
		link(fresh.c_str(), second.c_str());

		bool const done = host::PutInPlace_Replace(target.c_str(), fresh.c_str(), second.c_str());
		bool const statted = stat(fresh.c_str(), &seen) == 0;

		Check(!done, "a refused replace: refused");
		Check(statted && (seen.st_mode & 0777) == 0600, "a refused replace: the new file's mode is as it was (0600), not the replaced file's (0660: " + std::to_string(seen.st_mode & 0777) + ")");
	}
	{
		// The replaced file's mode goes to the new one, its set-user-id, set-group-id and sticky bits never do
		Case c("replace: the replaced file has a set-user-id bit");
		std::string const target = c.folder + "/level.rif", fresh = c.folder + "/level.rif.saving", backup = c.folder + "/level.rif.bak.saving";
		struct stat seen = {};

		SaveTest_Make(target, "old level");
		chmod(target.c_str(), 06750);   // set-user-id and set-group-id, and nothing for others
		SaveTest_Make(fresh, "new level");

		bool const done = host::PutInPlace_Replace(target.c_str(), fresh.c_str(), backup.c_str());
		bool const statted = stat(target.c_str(), &seen) == 0;

		Check(done && Holds(target, "new level"), "a set-user-id file replaced: the replace is made");
		Check(statted && (seen.st_mode & 07000) == 0 && (seen.st_mode & 0777) == 0750, "a set-user-id and set-group-id file replaced: the new file has its rwxr-x--- and neither bit (mode " + std::to_string(seen.st_mode & 07777) + ")");
		bool const backupStatted = stat(backup.c_str(), &seen) == 0;

		Check(backupStatted && (seen.st_mode & 07000) == 0 && (seen.st_mode & 0777) == 0750, "a set-user-id file replaced: the backup's copy has neither bit either, and the same rwxr-x---");
	}
	{
		// A FOLDER OR A FILE OF THE NAME THE BACKUP IS FIRST MADE UNDER ("<backup>.holding") does not take the level's safety away: the backup is made under another name of this call's, so the level
		// still has one name and is never empty when a program ends between the moves
		Case c("replace with a backup: a folder where the backup's first name goes");
		std::string const target = c.folder + "/level.rif", fresh = c.folder + "/level.rif.saving", backup = c.folder + "/level.rif.bak.saving", holding = backup + ".holding";

		SaveTest_Make(target, "old level");
		SaveTest_Make(fresh, "new level");
		mkdir(holding.c_str(), 0755);

		pid_t const child = fork();

		if (child == 0)
		{
			OI_TestsBetweenReplaceMoves = []() { _exit(0); };
			host::PutInPlace_Replace(target.c_str(), fresh.c_str(), backup.c_str());
			_exit(1);
		}

		if (child > 0) waitpid(child, nullptr, 0);

		struct stat named = {};
		bool const statted = stat(target.c_str(), &named) == 0;

		Check(Holds(target, "old level"), "a folder in the backup's first name's place, ended between the moves: the level's name still holds the old level");
		Check(statted && named.st_nlink == 1, "a folder in the backup's first name's place, ended between the moves: the level has one name only");
		Check(Holds(backup, "old level"), "a folder in the backup's first name's place, ended between the moves: the backup holds the old level");
		struct stat folderSeen = {};
		Check(lstat(holding.c_str(), &folderSeen) == 0 && S_ISDIR(folderSeen.st_mode), "a folder in the backup's first name's place: the folder is still there, never taken away");
		rmdir(holding.c_str());
	}
	{
		Case c("replace with a backup: the program is killed again and again while it replaces");
		std::string const target = c.folder + "/level.rif", fresh = c.folder + "/level.rif.saving", backup = c.folder + "/level.rif.bak.saving";
		int whole = 0, bad = 0;

		SaveTest_Make(target, "level 0");
		srand(777);

		for (int round = 0; round < 80; round++)
		{
			std::string const was = "level " + std::to_string(round) + std::string(3000, 'o'), now = "level " + std::to_string(round + 1) + std::string(3000, 'n');

			SaveTest_Make(target, was);
			unlink(backup.c_str());
			SaveTest_Make(fresh, now);

			pid_t const child = fork();

			if (child == 0)
			{
				struct timespec pause = { 0, (long)(rand() % 40000) };

				nanosleep(&pause, nullptr);
				host::PutInPlace_Replace(target.c_str(), fresh.c_str(), backup.c_str());
				_exit(0);
			}

			struct timespec wait = { 0, (long)(rand() % 150000) };

			nanosleep(&wait, nullptr);
			if (child > 0) kill(child, SIGKILL);   // never kill(-1): a failed fork must not end every process of the user
			if (child > 0) waitpid(child, nullptr, 0);

			std::string text;

			if (SaveTest_Text(target, &text) && (text == was || text == now))
			{
				whole++;
			}
			else
			{
				bad++;
			}
		}

		Check(bad == 0 && whole == 80, "killed 80 times at random moments: the level's name always held a whole level, the old or the new one (" + std::to_string(whole) + " of 80)");
	}

	rmdir(folderMade);
	printf("checks %d; failed %d; found %d\n", checksRun, checksFailed, found);
	return checksFailed == 0 ? 0 : 1;
}
