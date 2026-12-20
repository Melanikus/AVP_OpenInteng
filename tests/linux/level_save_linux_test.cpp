// level_save_linux_test.cpp: the hostile cases of the level's SAVE on Linux that the Windows test of it (tests/host_level_save_test.cpp, which also runs here, through tests/linux/win_test_compat.h) does not
// make: the file saved over is a folder, a pipe, in a folder that can't be written; the disk is full (a limit on a file's size); a name too long; a path with ".."; and a program killed again and again while it
// saves, between the new file and the swap (the level must be the old one or the new one, never half, and must open). Written 2026-12-20 for the Open Inteng Linux release.
// USE: tests/linux/run-level-save-tests.sh <a stock .rif> (it puts a copy as stock-level.rif beside the program and runs it with no argument). The stock level is only copied; every file written is in a folder of the test's own, in the folder it runs in, removed at the end. It is not run by ctest (a stock
// level is a file only a machine with the game has): tests/linux/run-level-save-tests.sh builds and runs it and the Windows test. It counts the program's open files before and after each case; the run under
// AddressSanitizer, UndefinedBehaviorSanitizer and LeakSanitizer is the leak test. Choices that are not mistakes are printed as "FOUND:" and do not fail the test.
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

#include <algorithm>
#include <string>
#include <vector>

#include <windows.h>

#include "chunk.hpp"
#include "chunk_object.hpp"
#include "mishchnk.hpp"
#include "level_file.h"
#include "level_chunks.h"
#include "level_save.h"
#include "module_links.h"
#include "object_edit.h"

// what the game's chunk code calls (as tests/host_level_save_test.cpp gives it)
HANDLE avp_CreateFile(const char *name, DWORD access, DWORD share, LPSECURITY_ATTRIBUTES security, DWORD creation, DWORD flags, HANDLE model)
{
	return CreateFileA(name, access, share, security, creation, flags, model);
}

DWORD avp_GetFileAttributes(const char *name)
{
	return GetFileAttributesA(name);
}

void avp_MessageBox(const char *message, int)
{
	printf("  the game's code says: %s\n", message ? message : "");
}

void avp_exit(int code)
{
	printf("  FAILED  the game's code stopped the program (code %d)\n", code);
	exit(code ? code : 1);
}

void LogErrorStringC(const char *)
{
}

void Sound_ForgetAddressesInside(const void *, size_t)
{
}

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

static bool SaveTest_Copy(std::string const &from, std::string const &to)
{
	FILE *in = fopen(from.c_str(), "rb");
	FILE *out = fopen(to.c_str(), "wb");
	bool good = in && out;
	char block[65536];
	size_t got;

	while (good && (got = fread(block, 1, sizeof block, in)) > 0)
	{
		good = fwrite(block, 1, got, out) == got;
	}

	if (in)
	{
		fclose(in);
	}

	return out && fclose(out) == 0 && good;
}

static std::vector<char> SaveTest_Bytes(std::string const &path)
{
	std::vector<char> out;
	FILE *in = fopen(path.c_str(), "rb");

	if (in)
	{
		char block[65536];
		size_t got;

		while ((got = fread(block, 1, sizeof block, in)) > 0)
		{
			out.insert(out.end(), block, block + got);
		}

		fclose(in);
	}

	return out;
}

static bool Absent(std::string const &name)
{
	struct stat seen;

	return lstat(name.c_str(), &seen) != 0 && errno == ENOENT;
}

static bool IsFolder(std::string const &name)
{
	struct stat seen;

	return lstat(name.c_str(), &seen) == 0 && S_ISDIR(seen.st_mode);
}

static std::string Listing(std::string const &folder)
{
	DIR *dir = opendir(folder.c_str());
	std::vector<std::string> names;

	if (!dir)
	{
		return "?";
	}

	while (struct dirent *entry = readdir(dir))
	{
		if (entry->d_name[0] != '.')
		{
			names.push_back(entry->d_name);
		}
	}

	closedir(dir);
	std::sort(names.begin(), names.end());

	std::string text;

	for (std::string const &name : names)
	{
		text += (text.empty() ? "" : " ") + name;
	}

	return text;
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

// gARAGDOR's link count in a level file, -1 when it does not load (Invasion's object 54: host_autolink_file_test)
static int LinksIn(std::string const &path, int32_t garage = 54)
{
	OpenLevelFile level;
	std::vector<host::LinkItem> items;

	if (level.Open(path.c_str()) != LevelOpenResult::Opened || !level.Level() || !host::ReadModuleLinks(level.Level(), garage, &items))
	{
		return -1;
	}

	return (int)items.size();
}

static bool CutLinks(OpenLevelFile *open, size_t keep, int32_t garage = 54)
{
	std::vector<host::LinkItem> items;
	uint8_t id[8];

	if (!host::ReadModuleLinks(open->Level(), garage, &items) || items.size() < keep || !host::ModuleIdOfIndex(open->Level(), garage, id))
	{
		return false;
	}

	std::vector<host::ModuleLinkItem> kept;

	for (size_t i = 0; i < keep; i++)
	{
		host::ModuleLinkItem const one = { items[i].objectIndex, items[i].branchNo > (int32_t)keep ? (int32_t)keep : items[i].branchNo, items[i].flags, items[i].spare };

		kept.push_back(one);
	}

	return host::SetModuleLinks(open, id, kept.data(), kept.size()) == host::ObjectEditResult::Done;
}

// THE STOCK LEVEL IS NOT NAMED ON THE COMMAND LINE: this test takes no path from outside. The level it saves is a copy under a name it builds itself, "stock-level.rif" in the folder it runs in, which
// tests/linux/run-level-save-tests.sh puts there (a copy of the level the person running it names, checked there to be a plain .rif file). The name is looked at before it is used: a plain file, no link.
static char const *const kStockLevelName = "stock-level.rif";

static std::string root, stock;
static int caseNumber = 0;

struct Case
{
	std::string folder, target;
	int before;
	char const *name;

	explicit Case(char const *what) : before(OpenDescriptors()), name(what)
	{
		folder = root + "/case" + std::to_string(++caseNumber);
		target = folder + "/Saved-over.rif";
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

int main()
{
	signal(SIGXFSZ, SIG_IGN);

	struct stat stockSeen;

	if (lstat(kStockLevelName, &stockSeen) != 0 || !S_ISREG(stockSeen.st_mode))
	{
		printf("  NOT TRIED: no stock level (a plain file \"%s\" in this folder: tests/linux/run-level-save-tests.sh puts one there)\n", kStockLevelName);
		return 77;   // not 0: a test that ran nothing is not one that passed (77 is what ctest calls a skip)
	}

	char folderMade[] = "level_save_linux_test.XXXXXX";
	char here[4096];

	if (!mkdtemp(folderMade) || !getcwd(here, sizeof here))
	{
		printf("  FAILED no folder to work in\n");
		return 1;
	}

	root = std::string(here) + "/" + folderMade;
	stock = kStockLevelName;

	bool const superuser = geteuid() == 0;
	std::vector<char> const asOpened = SaveTest_Bytes(stock);

	Check(!asOpened.empty(), "the stock level is there: " + std::to_string(asOpened.size()) + " bytes");

	// ---- the plain save, with the open files counted: the first save keeps the file as .bak, nothing else is left
	{
		Case c("a save over a copy, and the files left");
		std::string why, backup;
		host::LevelSaveSitting sitting;
		OpenLevelFile open;

		Check(SaveTest_Copy(stock, c.target) && open.Open(c.target.c_str()) == LevelOpenResult::Opened, "a copy of the stock level opens");
		Check(CutLinks(&open, 6) && sitting.Save(&open, c.target.c_str(), &backup, &why) == host::LevelSaveOver::Saved, "saved: " + why);
		Check(Listing(c.folder) == "Saved-over.rif Saved-over.rif.bak", "only the level and its .bak are in the folder (" + Listing(c.folder) + ")");
		Check(SaveTest_Bytes(c.target + ".bak") == asOpened, "the .bak is the file as it was, byte for byte");
	}

	// ---- the file saved over is not a plain file
	{
		Case c("the target is a folder");
		std::string why, backup;
		host::LevelSaveSitting sitting;
		OpenLevelFile open;
		std::string const real = c.folder + "/Real.rif";

		SaveTest_Copy(stock, real);
		open.Open(real.c_str());
		mkdir(c.target.c_str(), 0755);
		CutLinks(&open, 6);
		host::LevelSaveOver const result = sitting.Save(&open, c.target.c_str(), &backup, &why);

		Check(result != host::LevelSaveOver::Saved && IsFolder(c.target), "a folder named as the level: not saved, still a folder (" + why + ")");
		Check(Listing(c.folder) == "Real.rif Saved-over.rif", "a folder named as the level: no temporary file, no .bak is left (" + Listing(c.folder) + ")");
	}
	if (!superuser)
	{
		// A pipe named as the level. A save that opens it for reading waits for a writer that never comes: the case is run in a program of its own that is ended after 10 seconds, and a hang is a failure,
		// not a stuck test
		Case c("the target is a pipe");
		std::string const real = c.folder + "/Real.rif";
		struct stat seen;

		SaveTest_Copy(stock, real);
		mkfifo(c.target.c_str(), 0644);

		pid_t const child = fork();

		if (child == 0)
		{
			prctl(PR_SET_PDEATHSIG, SIGKILL);   // a child that waits in open() must not outlive a test that was stopped
			std::string why, backup;
			host::LevelSaveSitting sitting;
			OpenLevelFile open;

			open.Open(real.c_str());
			CutLinks(&open, 6);
			_exit(sitting.Save(&open, c.target.c_str(), &backup, &why) == host::LevelSaveOver::Saved ? 2 : 0);
		}

		int status = 0;
		bool finished = false;

		for (int tenths = 0; tenths < 100 && child > 0 && !finished; tenths++)
		{
			struct timespec tick = { 0, 100000000 };

			finished = waitpid(child, &status, WNOHANG) == child;

			if (!finished)
			{
				nanosleep(&tick, nullptr);
			}
		}

		if (!finished && child > 0)
		{
			kill(child, SIGKILL);
			waitpid(child, &status, 0);
		}

		Check(finished && WIFEXITED(status) && WEXITSTATUS(status) == 0, std::string("a pipe named as the level: not saved, and the save did not wait for a reader") + (finished ? "" : " (IT WAITED: the program was ended after 10 seconds)"));
		Check(lstat(c.target.c_str(), &seen) == 0 && S_ISFIFO(seen.st_mode), "a pipe named as the level: still a pipe");
		Check(Listing(c.folder) == "Real.rif Saved-over.rif", "a pipe: no temporary file, no .bak is left (" + Listing(c.folder) + ")");
	}
	if (!superuser)
	{
		Case c("the folder can't be written");
		std::string why, backup;
		host::LevelSaveSitting sitting;
		OpenLevelFile open;

		SaveTest_Copy(stock, c.target);
		open.Open(c.target.c_str());
		CutLinks(&open, 6);
		chmod(c.folder.c_str(), 0555);
		host::LevelSaveOver const result = sitting.Save(&open, c.target.c_str(), &backup, &why);

		chmod(c.folder.c_str(), 0755);
		Check(result != host::LevelSaveOver::Saved && SaveTest_Bytes(c.target) == asOpened && Listing(c.folder) == "Saved-over.rif", "a folder that can't be written: not saved, the level as it was, nothing left (" + why + ")");
	}
	{
		Case c("the disk is full (a limit on a file's size)");
		std::string why, backup;
		host::LevelSaveSitting sitting;
		OpenLevelFile open;
		struct rlimit before, limit;

		SaveTest_Copy(stock, c.target);
		open.Open(c.target.c_str());
		CutLinks(&open, 6);
		getrlimit(RLIMIT_FSIZE, &before);
		limit = before;
		limit.rlim_cur = 100000;   // the level is two million bytes
		setrlimit(RLIMIT_FSIZE, &limit);
		host::LevelSaveOver const result = sitting.Save(&open, c.target.c_str(), &backup, &why);

		setrlimit(RLIMIT_FSIZE, &before);
		Check(result != host::LevelSaveOver::Saved, "a full disk: not saved, and the words say so (" + why + ")");
		Check(SaveTest_Bytes(c.target) == asOpened, "a full disk: the level is as it was, byte for byte");
		Check(Listing(c.folder) == "Saved-over.rif", "a full disk: the half-written new file is not left (" + Listing(c.folder) + ")");

		// and the next save, with room, is made
		host::LevelSaveOver const again = sitting.Save(&open, c.target.c_str(), &backup, &why);

		Check(again == host::LevelSaveOver::Saved && LinksIn(c.target) == 6, "the next save, with room, is made: " + why);
	}
	{
		Case c("a name too long, and a path with ..");
		std::string why, backup;
		host::LevelSaveSitting sitting;
		OpenLevelFile open;
		std::string const real = c.folder + "/Real.rif";

		SaveTest_Copy(stock, real);
		open.Open(real.c_str());
		CutLinks(&open, 6);

		host::LevelSaveOver const longName = sitting.Save(&open, (c.folder + "/" + std::string(300, 'n') + ".rif").c_str(), &backup, &why);

		Check(longName != host::LevelSaveOver::Saved && Listing(c.folder) == "Real.rif", "a name of 300 letters: not saved, nothing is made (" + why + ")");
		Check(why.find("too long") != std::string::npos && why.find("at most 243 letters") != std::string::npos, "a name of 300 letters: the words say the path is too long, and how long it may be (" + why + ")");

		mkdir((c.folder + "/sub").c_str(), 0755);
		host::LevelSaveOver const up = sitting.Save(&open, (c.folder + "/sub/../Up.rif").c_str(), &backup, &why);

		Check(Listing(c.folder + "/sub").empty(), "a path with ..: nothing is made in the folder it passed through");

		// A ".." PART IS REFUSED: the editor's own paths for a save come from the level it opened, and a path typed in a Save window is made whole and cleaned of ".." by the picker, so a ".." that
		// reaches Save came from a command line, a key script or a file, and is written where it points (the folder above) only by a program that was handed it
		Check(up == host::LevelSaveOver::BadTarget, "a path with ..: refused (" + why + ")");
		Check(why.find("..") != std::string::npos, "a path with ..: the words say it has a .. part");
		Check(Absent(c.folder + "/Up.rif"), "a path with ..: nothing is written in the folder above");

		host::LevelSaveOver const dots = sitting.Save(&open, (c.folder + "/sub/..x/Fine.rif").c_str(), &backup, &why);

		Check(dots != host::LevelSaveOver::BadTarget || why.find("..") == std::string::npos, "a part that only begins with two dots (..x) is not a .. part");
	}

	// ---- THE NEXT SAVE REMOVES ITS OWN LEFTOVERS, and only those: the copies a save makes while it keeps the old level ("<level>.bak.saving.holding" and one with a number after it, plain files), and a
	// "<level>.bak.saving" that is byte for byte the level now there (a copy of what is already there); never a ".bak.saving" that differs (it can be the only older copy), never a folder
	{
		Case c("the next save removes its own leftovers");
		std::string why, backup;
		host::LevelSaveSitting sitting;
		OpenLevelFile open;
		std::string const aside = c.target + ".bak.saving", holding = aside + ".holding", numbered = aside + ".holding.4242";

		Check(SaveTest_Copy(stock, c.target) && SaveTest_Copy(stock, aside) && SaveTest_Copy(stock, holding) && SaveTest_Copy(stock, numbered), "the level, and the leftovers of an ended save beside it");
		Check(open.Open(c.target.c_str()) == LevelOpenResult::Opened && CutLinks(&open, 6), "the level opens and is changed");

		host::LevelSaveOver const result = sitting.Save(&open, c.target.c_str(), &backup, &why);

		Check(result == host::LevelSaveOver::Saved, "saved: " + why);
		Check(Listing(c.folder) == "Saved-over.rif Saved-over.rif.bak", "the equal .bak.saving and both holding copies are gone, the level and its .bak are left (" + Listing(c.folder) + ")");
		Check(SaveTest_Bytes(c.target + ".bak") == asOpened, "the .bak is the level as it was, byte for byte");
	}
	{
		Case c("a .bak.saving that differs from the level is kept");
		std::string why, backup;
		host::LevelSaveSitting sitting;
		OpenLevelFile open;
		std::string const aside = c.target + ".bak.saving";
		std::vector<char> older = asOpened;

		older.push_back('X');   // an older copy of the level: it differs, so it may be the only one
		Check(SaveTest_Copy(stock, c.target) && SaveTest_Copy(stock, aside), "the level, and a .bak.saving that is not the level");
		{
			FILE *file = fopen(aside.c_str(), "ab");

			if (file)
			{
				fputc('X', file);
				fclose(file);
			}
		}
		Check(open.Open(c.target.c_str()) == LevelOpenResult::Opened && CutLinks(&open, 6), "the level opens and is changed");

		host::LevelSaveOver const result = sitting.Save(&open, c.target.c_str(), &backup, &why);

		Check(result != host::LevelSaveOver::Saved && SaveTest_Bytes(aside) == older, "a differing .bak.saving: nothing is written and it is left as it was (" + why + ")");
		Check(SaveTest_Bytes(c.target) == asOpened, "a differing .bak.saving: the level is as it was");
	}
	{
		Case c("a folder where a holding copy goes is left");
		std::string why, backup;
		host::LevelSaveSitting sitting;
		OpenLevelFile open;
		std::string const holding = c.target + ".bak.saving.holding.7";

		Check(SaveTest_Copy(stock, c.target) && mkdir(holding.c_str(), 0755) == 0, "the level, and a folder with a holding copy's name");
		Check(open.Open(c.target.c_str()) == LevelOpenResult::Opened && CutLinks(&open, 6), "the level opens and is changed");
		Check(sitting.Save(&open, c.target.c_str(), &backup, &why) == host::LevelSaveOver::Saved, "saved: " + why);
		Check(IsFolder(holding), "the folder is still there, never taken away");
		rmdir(holding.c_str());
	}

	// ---- THE PROGRAM ENDED, again and again, while it saves: the level is the old one or the new one, never half, and opens
	{
		Case c("the program is killed again and again while it saves");
		int whole = 0, bad = 0, leftover = 0;

		SaveTest_Copy(stock, c.target);
		srand(2468);

		for (int round = 0; round < 40; round++)
		{
			pid_t const child = fork();

			if (child == 0)
			{
				prctl(PR_SET_PDEATHSIG, SIGKILL);   // the child saves in a loop: it must not outlive a test that was stopped
				std::string why, backup;
				OpenLevelFile open;
				host::LevelSaveSitting sitting;

				if (open.Open(c.target.c_str()) == LevelOpenResult::Opened)
				{
					for (int i = 0; i < 1000; i++)
					{
						CutLinks(&open, (i & 1) ? 6 : 5);
						sitting.Save(&open, c.target.c_str(), &backup, &why);
					}
				}

				_exit(0);
			}

			struct timespec wait = { 0, (long)(rand() % 600000000 + 300000000) };   // 0.3 to 0.9 s: the child opens the level (2 MB), then saves

			nanosleep(&wait, nullptr);
			if (child > 0) kill(child, SIGKILL);   // never kill(-1): a failed fork must not end every process of the user
			if (child > 0) waitpid(child, nullptr, 0);

			int const links = LinksIn(c.target);

			if (links == 5 || links == 6 || links == 7)
			{
				whole++;
			}
			else
			{
				bad++;
			}

			// what the ended program left beside the level (a temporary file, a .bak.saving) must not stop the next program from saving
			if (Listing(c.folder) != "Saved-over.rif" && Listing(c.folder) != "Saved-over.rif Saved-over.rif.bak")
			{
				leftover++;
			}

			unlink((c.target + ".saving").c_str());
			unlink((c.target + ".bak.saving").c_str());
		}

		Check(bad == 0 && whole == 40, "killed 40 times at random moments: the level always opened, whole (" + std::to_string(whole) + " of 40; links 5, 6 or the stock 7)");

		if (leftover)
		{
			Found(std::to_string(leftover) + " of 40 kills left a new file or a .bak.saving beside the level (nothing lost: the level was whole each time)");
		}
	}

	Clean(root);
	rmdir(root.c_str());
	printf("checks %d; failed %d; found %d\n", checksRun, checksFailed, found);
	return checksFailed == 0 ? 0 : 1;
}
