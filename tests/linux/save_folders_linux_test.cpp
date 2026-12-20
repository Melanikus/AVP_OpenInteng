// save_folders_linux_test.cpp: the test of the places the Linux editor writes besides the level and the settings: the COPIES folder, the data folder, the shapes folder, the recorder's frames folder and the
// folder a shot goes in (all judged by SaveFolder_WhyNotUsable, avpx/avpx/engine/files/save_folder.h, made by CreateDirectoryA), and what is written in them (PlainWrite_FOpen and PlainWrite_WriteWholeFile,
// avpx/avpx/engine/files/plain_write.h with its Linux body, avpx/avpx/platform/linux/plain_write_posix.h): frames.tsv, a shot's picture, a copy of a level.
// Written 2026-12-20 for the Open Inteng Linux release, to run against the game at b301e0911a (GetFileAttributesA no longer follows a link). It is a program of its own and opens no window: CMakeLists.txt
// builds it with the editor, and "ctest --test-dir <build folder>" runs it. It works in a new folder that it makes inside the folder it runs in, and it takes that folder away at the end.
//
// EACH WAY A FOLDER OR A FILE CAN BE HOSTILE, named with its reason: a path from the current folder or with ".." in it (it would reach another folder than the one meant); a name that ends in a dot or a
// space; a link where a folder or a file should be (writing through it changes some other file); a second name of a file; a pipe (a read or write that never ends); read-only; a folder that can't be
// written; a disk that is full (a limit on a file's size); a name or a path too long. A case that is a choice and not a mistake is printed as "FOUND:" and does not fail the test.
// Every case counts the program's open files before and after.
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
#include "save_folder.h"
#include "plain_write.h"

// windows_calls.cpp hands its file dialogs to the editor's own file picker. This test opens no dialog and has no picker.
host::FilePickerAnswer host::FilePicker_Run(host::FilePickerRequest const &, std::string *, std::string *)
{
	return host::FilePickerAnswer::NoFrames;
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

static bool Holds(std::string const &name, std::string const &want)
{
	FILE *file = fopen(name.c_str(), "rb");
	std::string text;
	char chunk[4096];
	size_t got;

	if (!file)
	{
		return false;
	}

	while ((got = fread(chunk, 1, sizeof chunk, file)) > 0)
	{
		text.append(chunk, got);
	}

	fclose(file);
	return text == want;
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

static bool IsLink(std::string const &name)
{
	struct stat seen;

	return lstat(name.c_str(), &seen) == 0 && S_ISLNK(seen.st_mode);
}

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

// The folder as the editor judges it
static const char *Why(std::string const &folder, std::string *out = nullptr)
{
	char checked[MAX_PATH + 16];
	const char *const why = SaveFolder_WhyNotUsable(folder.c_str(), checked, sizeof checked);

	if (out)
	{
		*out = checked;
	}

	return why;
}

// What the editor does for a folder it makes (editor_main.cpp: CreateDirectoryA, then SaveFolder_WhyNotUsable): the folder is usable only when both say so
static bool MadeAndUsable(std::string const &folder)
{
	if (!CreateDirectoryA(folder.c_str(), nullptr) && GetLastError() != ERROR_ALREADY_EXISTS)
	{
		return false;
	}

	return Why(folder) == nullptr;
}

int main()
{
	signal(SIGXFSZ, SIG_IGN);

	char folderMade[] = "save_folders_linux_test.XXXXXX";
	char here[4096];

	if (!mkdtemp(folderMade) || !getcwd(here, sizeof here))
	{
		printf("  FAILED no folder to work in: %s\n", strerror(errno));
		printf("checks 1; failed 1\n");
		return 1;
	}

	root = std::string(here) + "/" + folderMade;
	bool const superuser = geteuid() == 0;

	// ================= SaveFolder_WhyNotUsable =================
	{
		Case c("a folder that is there");
		std::string out;

		Check(Why(c.folder, &out) == nullptr && out == c.folder + "/", "a plain folder: usable, and given back with exactly one slash at its end");
		Check(Why(c.folder + "/", &out) == nullptr && out == c.folder + "/", "a plain folder written with a slash at its end: the same");
		Check(Why(c.folder + "//") == kSaveFolderGivenTwoSlashes, "two slashes at its end: refused (the folder's path ends in more than one slash)");
	}
	{
		Case c("a path that is not whole, or goes up");
		mkdir((c.folder + "/sub").c_str(), 0755);

		Check(Why("settings") == kSaveFolderGivenNotWhole, "a path from the current folder (\"settings\"): refused");
		Check(Why("./settings") == kSaveFolderGivenNotWhole, "a path from the current folder (\"./settings\"): refused");
		Check(Why("/") == kSaveFolderGivenWholeDrive, "the top of the disk: refused");
		Check(Why(c.folder + "/sub/../sub") == kSaveFolderGivenGoesUp, "a \"..\" part in the middle: refused");
		Check(Why(c.folder + "/sub/..") == kSaveFolderGivenGoesUp, "a \"..\" part at the end: refused");
		Check(Why(c.folder + "/sub/.") != nullptr, "a \".\" part at the end: refused");
		Check(Why("") == kSaveFolderGivenNothing && SaveFolder_WhyNotUsable(nullptr, nullptr, 0) == kSaveFolderGivenNothing, "nothing given: refused, and no buffer is read or written");
	}
	{
		Case c("a part that ends in a dot or a space");
		mkdir((c.folder + "/dotted.").c_str(), 0755);
		mkdir((c.folder + "/spaced ").c_str(), 0755);

		Check(Why(c.folder + "/dotted.") == kSaveFolderGivenPartEnding, "a folder whose name ends in a dot: refused (Windows drops it, and the rule is the same here)");
		Check(Why(c.folder + "/spaced ") == kSaveFolderGivenPartEnding, "a folder whose name ends in a space: refused");
	}
	{
		Case c("a folder that is not there, a file, a link");
		std::string const real = c.folder + "/real", link = c.folder + "/link", dangling = c.folder + "/dangling", file = c.folder + "/file";

		mkdir(real.c_str(), 0755);
		symlink("real", link.c_str());
		symlink("nowhere", dangling.c_str());
		SaveTest_Make(file, "a file");

		Check(Why(c.folder + "/missing") == kSaveFolderGivenNotThere, "a folder that is not there: refused (there's no folder there)");
		Check(Why(file) == kSaveFolderGivenAFile, "a file: refused (that's a file, not a folder)");
		Check(Why(link) == kSaveFolderGivenLink, "a link to a folder: refused (that's a link: the game at b301e0911a does not follow the link in asking)");
		Check(Why(link + "/") == kSaveFolderGivenLink, "a link to a folder, written with a slash at its end: refused too (the slash must not make it go through the link)");
		Check(Why(dangling) == kSaveFolderGivenLink, "a link to nothing: refused as a link");
	}
	{
		Case c("a path too long");
		std::string path = c.folder;

		while (path.size() < 300)
		{
			path += "/" + std::string(40, 'x');
		}

		Check(Why(path) == kSaveFolderGivenTooLong, "a path of 300 letters or more: refused as too long (before anything is asked of the disk)");
		Check(Why(std::string(5000, '/') + "a") != nullptr, "a path of 5000 letters: refused, and read no further than the limit");

		// a REAL folder deeper than MAX_PATH, which Linux has no trouble with
		std::string deep = c.folder;
		int made = 0;

		for (int i = 0; i < 6 && deep.size() < 300; i++)
		{
			deep += "/" + std::string(60, 'd');
			made += mkdir(deep.c_str(), 0755) == 0 ? 1 : 0;
		}

		if (deep.size() >= MAX_PATH && made > 0 && Why(deep) == kSaveFolderGivenTooLong)
		{
			Found("a folder whose path is MAX_PATH (260) letters or more is refused although Linux holds paths of 4096: a data folder or a copies folder deep in a home folder is refused, with the words \"too long\"");
		}
	}
	{
		Case c("what the rule does not ask");
		std::string const sub = c.folder + "/inside", odd = c.folder + "/new\nline", real = c.folder + "/real", viaLink = c.folder + "/link/inside";

		mkdir(sub.c_str(), 0755);
		mkdir(odd.c_str(), 0755);
		mkdir(real.c_str(), 0755);
		mkdir((real + "/inside").c_str(), 0755);
		symlink("real", (c.folder + "/link").c_str());

		// A CONTROL CHARACTER IN A FOLDER'S PATH (a new-line, a tab, an escape ...) is refused: Linux allows such names, but every word the editor says about the folder would carry it into a log line
		// or a status line, and one line of a log could then pass for two
		Check(Why(odd) == kSaveFolderGivenControl, std::string("a folder whose name holds a new-line: refused (") + (Why(odd) ? Why(odd) : "judged usable") + ")");

		std::string const tabbed = c.folder + "/tab\there", escaped = c.folder + "/esc\x1b[2Jx", deleted = c.folder + "/del\x7f";

		mkdir(tabbed.c_str(), 0755);
		mkdir(escaped.c_str(), 0755);
		mkdir(deleted.c_str(), 0755);
		Check(Why(tabbed) == kSaveFolderGivenControl && Why(escaped) == kSaveFolderGivenControl && Why(deleted) == kSaveFolderGivenControl, "a tab, an escape and a delete in a folder's name: each refused");
		Check(Why(sub) == nullptr, "a plain folder is still usable");

		if (Why(viaLink) == nullptr)
		{
			Found("a folder reached THROUGH a link in the folders above it is usable (only the last part is judged, as on Windows: the folders above are the player's own)");
		}

		if (!superuser)
		{
			chmod(sub.c_str(), 0555);

			if (Why(sub) == nullptr)
			{
				Found("a folder that can't be written (mode 0555) is judged usable: the rule says what the folder IS, not whether it can be written; the write after it fails and says so");
			}

			chmod(sub.c_str(), 0755);
		}
	}

	// ================= made, then judged =================
	{
		Case c("a folder the editor makes");
		std::string const fresh = c.folder + "/frames", file = c.folder + "/afile", link = c.folder + "/alink";

		Check(MadeAndUsable(fresh) && IsFolder(fresh), "a new folder: made, and usable");
		Check(MadeAndUsable(fresh), "the same folder again: usable (already there)");
		SaveTest_Make(file, "x");
		symlink("frames", link.c_str());
		Check(!MadeAndUsable(file) && Holds(file, "x"), "a file where the folder goes: not usable, and the file is as it was");
		Check(!MadeAndUsable(link) && IsLink(link), "a link where the folder goes: not usable, and still a link");
	}
	if (!superuser)
	{
		Case c("a folder made inside a folder that can't be written");
		chmod(c.folder.c_str(), 0555);
		bool const usable = MadeAndUsable(c.folder + "/frames");

		chmod(c.folder.c_str(), 0755);
		Check(!usable && Absent(c.folder + "/frames"), "no room to make it: not usable, nothing is made");
	}

	// ================= PlainWrite: what is written in those folders =================
	{
		Case c("a file written where none was, then added to (frames.tsv is opened \"wb\" then \"ab\")");
		std::string const name = c.folder + "/frames.tsv", why;
		std::string reason;
		FILE *first = PlainWrite_FOpen(name, "wb", &reason);

		Check(first != nullptr, "wb: opened (" + reason + ")");

		if (first)
		{
			fputs("frame\tms\n", first);
			Check(fclose(first) == 0, "wb: closed");
		}

		FILE *again = PlainWrite_FOpen(name, "ab", &reason);

		if (again)
		{
			fputs("frame-00000.png\t0\n", again);
			fclose(again);
		}

		Check(Holds(name, "frame\tms\nframe-00000.png\t0\n"), "ab: the line is added after the first");
		FILE *replaced = PlainWrite_FOpen(name, "wb", &reason);

		if (replaced)
		{
			fputs("new", replaced);
			fclose(replaced);
		}

		Check(Holds(name, "new"), "wb on a file that is there: emptied and written");
	}
	{
		Case c("the file is a link to a victim");
		std::string const name = c.folder + "/frames.tsv", victim = c.folder + "/victim.txt", dangling = c.folder + "/dangling.tsv";
		std::string reason;

		SaveTest_Make(victim, "the victim");
		symlink("victim.txt", name.c_str());
		symlink("target-that-is-not-there", dangling.c_str());
		Check(PlainWrite_FOpen(name, "wb", &reason) == nullptr, "a link: refused (" + reason + ")");
		Check(Holds(victim, "the victim"), "a link: the file it points at is never emptied or written");
		Check(PlainWrite_FOpen(dangling, "ab", &reason) == nullptr && Absent(c.folder + "/target-that-is-not-there"), "a link to nothing: refused, and nothing is made where it points");
		Check(!PlainWrite_WriteWholeFile(name, "bytes", 5, &reason) && Holds(victim, "the victim"), "a link, a picture written whole: refused, the victim as it was");
	}
	{
		Case c("the file has a second name");
		std::string const name = c.folder + "/shot.png", other = c.folder + "/other.png";
		std::string reason;

		SaveTest_Make(name, "the picture");
		link(name.c_str(), other.c_str());
		Check(PlainWrite_FOpen(name, "wb", &reason) == nullptr, "a second name: refused (" + reason + ")");
		Check(Holds(name, "the picture") && Holds(other, "the picture"), "a second name: both names hold what they held");
	}
	{
		Case c("the name is a folder");
		std::string const name = c.folder + "/shot.png";
		std::string reason;

		mkdir(name.c_str(), 0755);
		Check(PlainWrite_FOpen(name, "wb", &reason) == nullptr && IsFolder(name), "a folder: refused, still a folder");
		Check(!PlainWrite_WriteWholeFile(name, "bytes", 5, &reason) && IsFolder(name), "a folder, written whole: refused, still a folder");
	}
	if (!superuser)
	{
		Case c("the name is a pipe");
		std::string const name = c.folder + "/frames.tsv";
		std::string reason;
		struct stat seen;

		mkfifo(name.c_str(), 0644);
		Check(PlainWrite_FOpen(name, "wb", &reason) == nullptr, "a pipe: refused, and the open did not wait for a reader (" + reason + ")");
		Check(lstat(name.c_str(), &seen) == 0 && S_ISFIFO(seen.st_mode), "a pipe: still a pipe");
	}
	if (!superuser)
	{
		Case c("the file is read-only");
		std::string const name = c.folder + "/frames.tsv";
		std::string reason;

		SaveTest_Make(name, "kept", 0444);
		Check(PlainWrite_FOpen(name, "wb", &reason) == nullptr && Holds(name, "kept"), "read-only: refused, the file as it was");
	}
	if (!superuser)
	{
		Case c("the folder can't be written");
		std::string const name = c.folder + "/frames.tsv";
		std::string reason;

		chmod(c.folder.c_str(), 0555);
		bool const opened = PlainWrite_FOpen(name, "wb", &reason) != nullptr;

		chmod(c.folder.c_str(), 0755);
		Check(!opened && Absent(name), "a folder that can't be written: refused, nothing is made");
	}
	{
		Case c("the folder the file goes in is a link");
		std::string const real = c.folder + "/real", link = c.folder + "/linked";
		std::string reason;

		mkdir(real.c_str(), 0755);
		symlink("real", link.c_str());
		Check(PlainWrite_FOpen(link + "/frames.tsv", "wb", &reason) == nullptr && Absent(real + "/frames.tsv"), "a link as the folder the file goes in: refused, nothing is made in the folder it points at (" + reason + ")");
	}
	{
		Case c("the disk is full (a limit on a file's size)");
		std::string const name = c.folder + "/shot.png";
		std::string reason;
		struct rlimit before, limit;

		getrlimit(RLIMIT_FSIZE, &before);
		limit = before;
		limit.rlim_cur = 4096;
		setrlimit(RLIMIT_FSIZE, &limit);
		bool const whole = PlainWrite_WriteWholeFile(name, std::string(100000, 'p').data(), 100000, &reason);
		FILE *stream = PlainWrite_FOpen(c.folder + "/frames.tsv", "wb", &reason);
		bool streamGood = false;

		if (stream)
		{
			std::string const big(100000, 't');

			fwrite(big.data(), 1, big.size(), stream);
			streamGood = !ferror(stream) && fflush(stream) == 0;
			streamGood = (fclose(stream) == 0) && streamGood;
		}

		setrlimit(RLIMIT_FSIZE, &before);
		Check(!whole, "a full disk, a picture written whole: the call says it was not written whole (" + reason + ")");
		Check(!streamGood, "a full disk, a stream written in bulk: the stream's own error, the flush or the close says so");

		// the recorder's own pattern: a short line (fprintf), then a close, on a file that has no room left: the close says so
		std::string const lines = c.folder + "/lines.tsv";
		FILE *tsv = PlainWrite_FOpen(lines, "wb", &reason);
		bool filled = false;

		setrlimit(RLIMIT_FSIZE, &limit);

		if (tsv)
		{
			std::string const four(4096, 'l');

			fwrite(four.data(), 1, four.size(), tsv);
			filled = fflush(tsv) == 0;
			int const written = fprintf(tsv, "frame-00001.png\t16\tstatus\n");
			bool const closed = fclose(tsv) == 0;

			setrlimit(RLIMIT_FSIZE, &before);
			Check(filled && (written < 0 || !closed), "a full disk, the recorder's line (fprintf then fclose): the call or the close says it did not go (" + std::string(closed ? "fclose ok" : "fclose failed") + ")");
		}
		else
		{
			setrlimit(RLIMIT_FSIZE, &before);
		}
	}
	{
		Case c("a name too long, and a path with ..");
		std::string reason;

		Check(PlainWrite_FOpen(c.folder + "/" + std::string(300, 'n') + ".png", "wb", &reason) == nullptr, "a name of 300 letters: refused");
		Check(Listing(c.folder).empty(), "a name of 300 letters: nothing is made");

		mkdir((c.folder + "/sub").c_str(), 0755);
		FILE *up = PlainWrite_FOpen(c.folder + "/sub/../up.png", "wb", &reason);

		if (up)
		{
			fclose(up);
		}

		Check(Absent(c.folder + "/sub/up.png"), "a path with ..: nothing is made in the folder it passed through");

		if (up && !Absent(c.folder + "/up.png"))
		{
			Found("a path with \"..\" is written where it points (in the folder above): PlainWrite does not refuse \"..\"; the editor's folders pass SaveFolder_WhyNotUsable first, which does");
		}
	}
	{
		Case c("a copy of a file (a level's save-a-copy goes through here)");
		std::string const from = c.folder + "/from.rif", to = c.folder + "/to.rif", victim = c.folder + "/victim.txt", linked = c.folder + "/linked.rif";
		std::string reason;

		SaveTest_Make(from, std::string(200000, 'L'));
		Check(PlainWrite_CopyFile(from, to, true, &reason) && Holds(to, std::string(200000, 'L')), "a copy of a new name: made, byte for byte");
		Check(!PlainWrite_CopyFile(from, to, true, &reason) && Holds(to, std::string(200000, 'L')), "a copy over a name that is there, only-new: refused, the file as it was");
		SaveTest_Make(victim, "the victim");
		symlink("victim.txt", linked.c_str());
		Check(!PlainWrite_CopyFile(from, linked, false, &reason) && Holds(victim, "the victim"), "a copy onto a link: refused, the file it points at as it was");
		Check(!PlainWrite_CopyFile(c.folder + "/not-there.rif", c.folder + "/x.rif", true, &reason) && Absent(c.folder + "/x.rif"), "a file to copy that is not there: refused, nothing is made");
	}
	{
		Case c("a program killed while it writes a picture");
		std::string const name = c.folder + "/shot.png";

		SaveTest_Make(name, std::string(50000, 'o'));

		pid_t const child = fork();

		if (child == 0)
		{
			prctl(PR_SET_PDEATHSIG, SIGKILL);
			std::string reason;

			for (int i = 0; i < 100000; i++)
			{
				PlainWrite_WriteWholeFile(name, std::string(50000, (i & 1) ? 'a' : 'b').data(), 50000, &reason);
			}

			_exit(0);
		}

		struct timespec wait = { 0, 7000000 };

		nanosleep(&wait, nullptr);
		if (child > 0) kill(child, SIGKILL);   // never kill(-1): a failed fork must not end every process of the user
		if (child > 0) waitpid(child, nullptr, 0);

		struct stat seen;
		bool const exists = stat(name.c_str(), &seen) == 0;

		Check(exists, "killed: the file is still there");

		if (exists && seen.st_size != 50000)
		{
			Found("a program killed while it writes a picture (or frames.tsv, or a copy of a level) through PlainWrite leaves a SHORT file under the name: it writes in place, with no new copy swapped in (the level's own save and the settings do swap)");
		}
	}

	Clean(root);
	rmdir(root.c_str());
	printf("checks %d; failed %d; found %d\n", checksRun, checksFailed, found);
	return checksFailed == 0 ? 0 : 1;
}
