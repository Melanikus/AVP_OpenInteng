// editor_start_test.cpp: starts the REAL editor program (open_inteng) the way a script does, with no display and no game around it, and reads what it left. Written 2026-12-20 for AVP_OpenInteng.
//
// WHY IT EXISTS. The editor chooses its own settings folder (<the program's folder>/settings/) at its start, and the game keeps its log there. A log line written BEFORE that choice makes the game keep the
// folder it would have used, and the editor then stops: "the editor's own settings folder beside the program can't be used ...". The -sound switch (sound_switch.h) did exactly that: its log line was
// written while the command line was read, so every -sound run stopped at start, and nothing in the Linux job started the editor with the switch, so the job was green. This test starts the real program.
//
// WHAT IT CHECKS, in a folder of its own (mkdtemp), with the program copied in (with the libopenal.so.1 that is beside it, when there is one: the package's layout, which a $ORIGIN run path needs) (the settings folder is made beside the program, never in the build folder), with DISPLAY unset (so the run ends by itself
// at the first thing it needs from the game's folder: where there is a display and a game it would go on, which is not what is tested here):
//   normal:   a start with -picture and no -sound: the editor does not stop on the settings folder (its log may hold no line at all: it ends at once), the program's folder holds only
//             the program and settings/, and the folder the program was started in is EMPTY (a log line written too early would have made the game fall back to the folder it started in, where it makes
//             User_Profiles/ and MPConfig/): this is the check that fails if ANY log line is written before the settings folder is chosen, whoever writes it;
//   sound:    the same with -sound: the same things, and its log (which must exist, in settings/) holds the line that says the sound is on;
//   nopic:    -sound without -picture is refused in words.
// A control: the sound case's log line is looked for in the normal case's log too and must NOT be there, so the "holds the line" check can see a difference.
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#include <dirent.h>
#include <ftw.h>

#include <set>
#include <string>
#include <vector>

namespace
{
	int failures = 0;

	int RemoveOne(const char *path, const struct stat *, int, struct FTW *)
	{
		return remove(path);
	}

	void Check(bool ok, std::string const &what)
	{
		printf("  %s: %s\n", ok ? "ok" : "FAILED", what.c_str());

		if (!ok)
		{
			failures++;
		}
	}

	bool ReadAll(std::string const &path, std::string *into)
	{
		FILE *f = fopen(path.c_str(), "rb");

		if (!f)
		{
			return false;
		}

		char buffer[4096];
		size_t n;

		while ((n = fread(buffer, 1, sizeof(buffer), f)) > 0)
		{
			into->append(buffer, n);

			if (into->size() > (4u << 20))
			{
				break;   // a log or an output that long is not what is looked for: read enough
			}
		}

		fclose(f);
		return true;
	}

	bool CopyProgram(std::string const &from, std::string const &to)
	{
		FILE *in = fopen(from.c_str(), "rb");
		FILE *out = in ? fopen(to.c_str(), "wb") : nullptr;
		bool ok = in && out;
		char buffer[1 << 16];
		size_t n;

		while (ok && (n = fread(buffer, 1, sizeof(buffer), in)) > 0)
		{
			ok = fwrite(buffer, 1, n, out) == n;
		}

		ok = ok && !ferror(in);

		if (in)
		{
			fclose(in);
		}

		if (out)
		{
			ok = (fclose(out) == 0) && ok;
		}

		return ok && chmod(to.c_str(), 0755) == 0;
	}

	std::set<std::string> NamesIn(std::string const &folder)
	{
		std::set<std::string> names;

		if (DIR *d = opendir(folder.c_str()))
		{
			while (dirent *e = readdir(d))
			{
				if (strcmp(e->d_name, ".") != 0 && strcmp(e->d_name, "..") != 0)
				{
					names.insert(e->d_name);
				}
			}

			closedir(d);
		}

		return names;
	}

	// The package's layout: the program and its OpenAL library side by side. A release-style link has the run path $ORIGIN only, so a copy of the program finds the library only if the library is next to it
	// (the release job does the same: it puts build/third_party/install/lib/libopenal.so.1 beside the program); the job's link names that library by its full path, and it is copied all the same.
	// The library's path is fixed when the test is built (OI_OPENAL_PATH, from CMakeLists.txt): none is taken from outside. A missing library is not hidden: the program then says so itself, and exit 127 is read as that.
	bool CopyLibraryBeside(std::string const &toFolder)
	{
		struct stat st;
		std::string const from = OI_OPENAL_PATH;

		if (stat(from.c_str(), &st) != 0)
		{
			return true;   // none there: the program's own run path may still lead to one, or it will say it cannot
		}

		return CopyProgram(from, toFolder + "/libopenal.so.1");
	}

	// One start of the program: its own program folder and its own start folder, DISPLAY unset, a hard kill after 60 s. Gives back how it ended (the exit code, or -1 for a signal or the kill).
	struct Start
	{
		std::string program, work, output;
		int ended = -1;
	};

	Start Run(std::string const &binary, std::string const &root, std::string const &name, std::vector<std::string> const &words)
	{
		Start s;
		std::string const base = root + "/" + name;
		s.program = base + "/program";
		s.work = base + "/start-folder";
		s.output = base + "/output.txt";

		if (mkdir(base.c_str(), 0700) != 0 || mkdir(s.program.c_str(), 0700) != 0 || mkdir(s.work.c_str(), 0700) != 0 ||
			mkdir((base + "/home").c_str(), 0700) != 0 || !CopyProgram(binary, s.program + "/open_inteng") || !CopyLibraryBeside(s.program))
		{
			printf("  FAILED: could not set up the folders for %s (%s)\n", name.c_str(), strerror(errno));
			failures++;
			return s;
		}

		pid_t const child = fork();

		if (child == 0)
		{
			if (chdir(s.work.c_str()) != 0)
			{
				_exit(126);
			}

			int const out = open(s.output.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0600);
			int const in = open("/dev/null", O_RDONLY);

			if (out < 0 || in < 0)
			{
				_exit(126);
			}

			dup2(in, 0);
			dup2(out, 1);
			dup2(out, 2);
			unsetenv("DISPLAY");
			unsetenv("WAYLAND_DISPLAY");
			setenv("HOME", (base + "/home").c_str(), 1);
			alarm(60);   // a program that is still running after a minute is ended by the signal, which is read as "did not end by itself"

			std::string const exe = s.program + "/open_inteng";
			std::vector<char *> argv;
			argv.push_back(const_cast<char *>(exe.c_str()));

			for (std::string const &w : words)
			{
				argv.push_back(const_cast<char *>(w.c_str()));
			}

			argv.push_back(nullptr);
			execv(exe.c_str(), argv.data());
			_exit(127);
		}

		int status = 0;

		if (child < 0 || waitpid(child, &status, 0) != child)
		{
			return s;
		}

		s.ended = WIFEXITED(status) ? WEXITSTATUS(status) : -1;
		return s;
	}

	// The same four checks for a start that went through the settings folder (the normal and the sound case)
	void CheckSettingsChosen(Start const &s, std::string const &name, bool wantLog)
	{
		std::string out, log;
		ReadAll(s.output, &out);
		bool const hasLog = ReadAll(s.program + "/settings/avp_log.txt", &log) && !log.empty();
		if (s.ended == 127)
		{
			printf("    exit 127: the loader could not find a library the program needs (or the program could not be started); its words: %.300s\n", out.c_str());
		}

		Check(s.ended >= 0 && s.ended < 120 && s.ended != 127, name + ": the program ended by itself (exit " + std::to_string(s.ended) + ")");
		Check(out.find("settings folder") == std::string::npos, name + ": the editor did not stop on its settings folder");
		// a start that ends at once may have written no line at all (then there is no log file, which is fine): what it must NOT have done is put one anywhere but here
		Check(hasLog || !wantLog, name + ": the log, where the run wrote lines, is in <program folder>/settings/avp_log.txt");
		std::set<std::string> inProgram = NamesIn(s.program);
		inProgram.erase("libopenal.so.1");   // the library the package keeps beside the program, when the copy was given one
		Check(inProgram == std::set<std::string>({"open_inteng", "settings"}), name + ": the program's folder holds only the program (and its library) and settings/");
		Check(NamesIn(s.work).empty(), name + ": the folder the program was started in is still empty (nothing fell back to it)");

		if (!out.empty() && out.find("settings folder") != std::string::npos)
		{
			printf("    its words: %.300s\n", out.c_str());
		}
	}
}

#if !defined(OI_EDITOR_PATH) || !defined(OI_OPENAL_PATH)
#error "OI_EDITOR_PATH and OI_OPENAL_PATH (full paths) are given by CMakeLists.txt"
#endif

int main(int argc, char **argv)
{
	(void)argv;

	if (argc != 1)
	{
		printf("editor_start_test takes no words: the editor program it starts is named when it is built (OI_EDITOR_PATH, CMake's $<TARGET_FILE:open_inteng>)\n");
		return 2;
	}

	std::string const editor = OI_EDITOR_PATH;

	struct stat st;

	if (stat(editor.c_str(), &st) != 0 || !S_ISREG(st.st_mode))
	{
		printf("  FAILED: %s is not a file\n", editor.c_str());
		return 1;
	}

	char templ[] = "/tmp/oi-editor-start-XXXXXX";
	char const *const root = mkdtemp(templ);

	if (!root)
	{
		printf("  FAILED: no folder of its own (%s)\n", strerror(errno));
		return 1;
	}

	std::string const none = std::string(root) + "/no-such-level.rif";   // no level and no game: the run ends where it first needs the game's folder, after the settings folder is chosen
	char const *const soundLine = "sound: ON in this picture run (-sound)";

	printf("normal start (-picture, no -sound):\n");
	Start const normal = Run(editor.c_str(), root, "normal", {none, "-picture", "3"});
	CheckSettingsChosen(normal, "normal", false);
	std::string normalLog;
	ReadAll(normal.program + "/settings/avp_log.txt", &normalLog);
	Check(normalLog.find(soundLine) == std::string::npos, "normal: the log does NOT hold the sound line (control for the next case)");

	printf("-sound start:\n");
	Start const sound = Run(editor.c_str(), root, "sound", {none, "-picture", "3", "-sound"});
	CheckSettingsChosen(sound, "sound", true);
	std::string soundLog;
	ReadAll(sound.program + "/settings/avp_log.txt", &soundLog);
	Check(soundLog.find(soundLine) != std::string::npos, "sound: the log holds the line that says the sound is on");

	printf("-sound without -picture:\n");
	Start const nopic = Run(editor.c_str(), root, "nopic", {none, "-sound"});
	std::string nopicOut;
	ReadAll(nopic.output, &nopicOut);
	Check(nopic.ended > 0 && nopic.ended < 120 && nopic.ended != 127, "nopic: refused (exit " + std::to_string(nopic.ended) + ")" + (nopic.ended == 127 ? ": the loader could not find a library the program needs" : ""));
	Check(nopicOut.find("-sound is only for a -picture run") != std::string::npos, "nopic: refused in words");

	// The test's own folder goes (nothing in it is wanted: the copies of the program are 20 MB each)
	if (nftw(root, RemoveOne, 16, FTW_DEPTH | FTW_PHYS) != 0)
	{
		printf("  note: the folder %s could not be removed\n", root);
	}

	if (failures)
	{
		printf("editor_start_test: %d FAILED\n", failures);
		return 1;
	}

	printf("editor_start_test: all ok\n");
	return 0;
}
