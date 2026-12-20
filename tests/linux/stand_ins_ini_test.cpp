// stand_ins_ini_test.cpp: the test of the Linux editor's settings (.ini) calls, WritePrivateProfileStringA and GetPrivateProfileStringA
// (openinteng/platform/linux/stand-ins/windows_calls.cpp). Written 2026-12-20 for the Open Inteng Linux proof of concept.
// It is a program of its own and opens no window: CMakeLists.txt builds it with the editor, and "ctest --test-dir <build folder>" runs it.
// It works in a new folder that it makes inside the folder it runs in, and it takes that folder away at the end.
//
// WHAT IT CHECKS. To change one key, the writer reads the whole file, changes that line in memory, and writes the file again.
// So a file that could not be read whole must be left as it is, and the call must fail: written again from only the part that
// was read, the rest of the settings would be lost. The three cases of a file that can't be read whole:
//   1. a file bigger than 1 MB (the reader stops there),
//   2. a link standing in place of the file (the reader does not follow links),
//   3. a file this user may not read.
// Two controls show that the writer still writes when it should: a file that isn't there is made, and a small file has its one key
// changed and every other line kept.
// And the name of the new file the writer makes beside the old one: something left under that name (a file, a link) does not stop the
// change and is never written, followed or reused; the limit on how many names are tried has its own control.
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>

#include <string>

#include <windows.h>
#include "file_picker.h"

// windows_calls.cpp hands its file dialogs to the editor's own file picker. This test opens no dialog and has no picker, so a
// picker asked for here answers what the editor's answers when it has no frames to show one in.
host::FilePickerAnswer host::FilePicker_Run(host::FilePickerRequest const &, std::string *, std::string *)
{
	return host::FilePickerAnswer::NoFrames;
}

static int checksRun = 0, checksFailed = 0;

static void IniTest_Check(bool holds, const char *what)
{
	checksRun++;

	if (holds)
	{
		printf("  ok %s\n", what);
	}
	else
	{
		checksFailed++;
		printf("  FAILED %s\n", what);
	}
}

// The whole of a file, byte for byte; false when it can't be read
static bool IniTest_TextOfFile(const std::string &name, std::string *text)
{
	FILE *file = fopen(name.c_str(), "rb");

	if (!file)
	{
		return false;
	}

	char chunk[8192];
	size_t got;

	text->clear();

	while ((got = fread(chunk, 1, sizeof chunk, file)) > 0)
	{
		text->append(chunk, got);
	}

	bool const good = !ferror(file);

	fclose(file);
	return good;
}

static bool IniTest_MakeFile(const std::string &name, const std::string &text)
{
	FILE *file = fopen(name.c_str(), "wb");

	if (!file)
	{
		return false;
	}

	bool const good = fwrite(text.data(), 1, text.size(), file) == text.size();

	return (fclose(file) == 0) && good;
}

int main()
{
	char folderMade[] = "stand_ins_ini_test.XXXXXX";

	if (!mkdtemp(folderMade))
	{
		printf("  FAILED no folder to work in: %s\n", strerror(errno));
		printf("checks 1; failed 1\n");
		return 1;
	}

	std::string const folder = std::string(folderMade) + "/";

	// Every case starts from these lines: the section with the key the call changes, and a last section,
	// which the reader only reaches when it reads the whole file
	std::string const firstLines = "[Look]\nSpeed=1\n";
	std::string const lastLines = "[Last]\nKept=yes\n";

	// 1. A file bigger than 1 MB: 1.1 MB of comment lines between the two sections
	{
		std::string const name = folder + "big.ini";
		std::string big = firstLines;

		while (big.size() < 1100 * 1024)
		{
			big += "; a comment line, to make the file bigger than the reader reads\n";
		}

		big += lastLines;

		std::string after;
		bool const made = IniTest_MakeFile(name, big);
		BOOL const wrote = WritePrivateProfileStringA("Look", "Speed", "2", name.c_str());

		IniTest_Check(made && !wrote, "a file bigger than 1 MB: the change is refused");
		IniTest_Check(IniTest_TextOfFile(name, &after) && after == big, "a file bigger than 1 MB: it is left byte for byte as it was");
		unlink(name.c_str());
	}

	// 2. A link standing in place of the file, pointing at a real settings file beside it
	{
		std::string const pointedAt = folder + "pointed_at.ini";
		std::string const link = folder + "link.ini";
		std::string after;
		struct stat seen = {};
		bool const made = IniTest_MakeFile(pointedAt, firstLines + lastLines) && symlink("pointed_at.ini", link.c_str()) == 0;
		BOOL const wrote = WritePrivateProfileStringA("Look", "Speed", "2", link.c_str());

		IniTest_Check(made && !wrote, "a link in place of the file: the change is refused");
		IniTest_Check(lstat(link.c_str(), &seen) == 0 && S_ISLNK(seen.st_mode), "a link in place of the file: the link is still there");
		IniTest_Check(IniTest_TextOfFile(pointedAt, &after) && after == firstLines + lastLines, "a link in place of the file: the file it points at is as it was");
		unlink(link.c_str());
		unlink(pointedAt.c_str());
	}

	// 3. A file this user may not read (it may only write it, mode 0200). The superuser reads every file, so this case can't be tried as the superuser.
	if (geteuid() == 0)
	{
		printf("  (not tried: a file this user may not read; the test runs as the superuser, who may read every file)\n");
	}
	else
	{
		std::string const name = folder + "unreadable.ini";
		std::string after;
		bool const made = IniTest_MakeFile(name, firstLines + lastLines) && chmod(name.c_str(), 0200) == 0;
		BOOL const wrote = WritePrivateProfileStringA("Look", "Speed", "2", name.c_str());

		chmod(name.c_str(), 0600);
		IniTest_Check(made && !wrote, "a file this user may not read: the change is refused");
		IniTest_Check(IniTest_TextOfFile(name, &after) && after == firstLines + lastLines, "a file this user may not read: it is left as it was");
		unlink(name.c_str());
	}

	// 4. The control for a new file: a file that isn't there is made, with the section and the key
	{
		std::string const name = folder + "new.ini";
		std::string after;
		BOOL const wrote = WritePrivateProfileStringA("Look", "Speed", "2", name.c_str());

		IniTest_Check(wrote, "a file that isn't there: the call writes");
		IniTest_Check(IniTest_TextOfFile(name, &after) && after == "[Look]\nSpeed=2\n", "a file that isn't there: it is made with the section and the key");
		unlink(name.c_str());
	}

	// 5. The control for a change: in a small file, the one key is changed and the other lines are kept, and the reader finds both
	{
		std::string const name = folder + "small.ini";
		std::string after;
		char speed[16] = {};
		char kept[16] = {};
		bool const made = IniTest_MakeFile(name, firstLines + lastLines);
		BOOL const wrote = WritePrivateProfileStringA("Look", "Speed", "2", name.c_str());

		IniTest_Check(made && wrote, "a small file: the call writes");
		IniTest_Check(IniTest_TextOfFile(name, &after) && after == "[Look]\nSpeed=2\n" + lastLines, "a small file: the key is changed and the other lines are kept");
		GetPrivateProfileStringA("Look", "Speed", "", speed, sizeof speed, name.c_str());
		GetPrivateProfileStringA("Last", "Kept", "", kept, sizeof kept, name.c_str());
		IniTest_Check(strcmp(speed, "2") == 0 && strcmp(kept, "yes") == 0, "a small file: the reader finds the new value and the kept line");
		unlink(name.c_str());
	}

	// THE NEW FILE'S NAME. The writer makes the new file beside the old one as "<file>.<process number>.tmp", then "<file>.<process number>.1.tmp"
	// and on, up to 16 names (kIniTemporaryTries in windows_calls.cpp), and takes the first that no file or link has. Something left under a
	// name (a run that stopped before it could tidy up) must not stop the change, and must never be written, followed or reused.
	std::string const pid = std::to_string((long long)getpid());

	// 6. A file left under the first name: the change is made under the next name, and the left file is untouched
	{
		std::string const name = folder + "left.ini";
		std::string const left = name + "." + pid + ".tmp";
		std::string after, leftAfter;
		bool const made = IniTest_MakeFile(name, firstLines + lastLines) && IniTest_MakeFile(left, "left by an earlier run");
		BOOL const wrote = WritePrivateProfileStringA("Look", "Speed", "2", name.c_str());

		IniTest_Check(made && wrote, "a file left under the new file's name: the change is made");
		IniTest_Check(IniTest_TextOfFile(name, &after) && after == "[Look]\nSpeed=2\n" + lastLines, "a file left under the new file's name: the key is changed and the other lines are kept");
		IniTest_Check(IniTest_TextOfFile(left, &leftAfter) && leftAfter == "left by an earlier run", "a file left under the new file's name: the left file is untouched");
		unlink(left.c_str());
		unlink(name.c_str());
	}

	// 7. A link left under the first name, pointing at another file: the change is made, the link is not followed, and the file it points at is untouched
	{
		std::string const name = folder + "linked.ini";
		std::string const left = name + "." + pid + ".tmp";
		std::string const pointedAt = folder + "not_settings.txt";
		std::string after, pointedAfter;
		struct stat seen = {};
		bool const made = IniTest_MakeFile(name, firstLines + lastLines) && IniTest_MakeFile(pointedAt, "not settings") &&
			symlink("not_settings.txt", left.c_str()) == 0;
		BOOL const wrote = WritePrivateProfileStringA("Look", "Speed", "2", name.c_str());

		IniTest_Check(made && wrote, "a link left under the new file's name: the change is made");
		IniTest_Check(IniTest_TextOfFile(name, &after) && after == "[Look]\nSpeed=2\n" + lastLines, "a link left under the new file's name: the key is changed and the other lines are kept");
		IniTest_Check(lstat(left.c_str(), &seen) == 0 && S_ISLNK(seen.st_mode), "a link left under the new file's name: the link is still there");
		IniTest_Check(IniTest_TextOfFile(pointedAt, &pointedAfter) && pointedAfter == "not settings", "a link left under the new file's name: the file it points at is untouched");
		unlink(left.c_str());
		unlink(pointedAt.c_str());
		unlink(name.c_str());
	}

	// 8. The control for the limit: with all 16 names taken, the change is refused, and the settings file and the 16 left files are untouched
	{
		std::string const name = folder + "full.ini";
		std::string names[16];
		std::string after;
		bool made = IniTest_MakeFile(name, firstLines + lastLines);

		for (int i = 0; i < 16; i++)
		{
			names[i] = name + "." + pid + (i == 0 ? std::string() : "." + std::to_string(i)) + ".tmp";
			made = IniTest_MakeFile(names[i], "taken") && made;
		}

		BOOL const wrote = WritePrivateProfileStringA("Look", "Speed", "2", name.c_str());
		bool leftUntouched = true;

		for (int i = 0; i < 16; i++)
		{
			std::string leftAfter;

			leftUntouched = IniTest_TextOfFile(names[i], &leftAfter) && leftAfter == "taken" && leftUntouched;
			unlink(names[i].c_str());
		}

		IniTest_Check(made && !wrote, "all 16 names taken: the change is refused");
		IniTest_Check(IniTest_TextOfFile(name, &after) && after == firstLines + lastLines && leftUntouched, "all 16 names taken: the settings file and the 16 left files are untouched");
		unlink(name.c_str());
	}

	rmdir(folderMade);
	printf("checks %d; failed %d\n", checksRun, checksFailed);
	return checksFailed == 0 ? 0 : 1;
}
