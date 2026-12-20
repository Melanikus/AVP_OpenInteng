// first_launch_ini_test.cpp: the test of the Linux editor's read of AVP_OpenInteng.ini, FirstLaunch_ReadIni (openinteng/platform/linux/stand-ins/first_launch_screen.cpp).
// Written 2026-12-20 for the Open Inteng Linux stand-ins. It is a program of its own and opens no window: CMakeLists.txt builds it with the editor, and
// "ctest --test-dir <build folder>" runs it. It works in a new folder that it makes inside the folder it runs in, and it takes that folder away at the end.
//
// WHAT IT CHECKS. The ini is read whole before a line of it is written, and is hostile input: a file of exactly 1 MB is read, one byte more is refused before a byte is read,
// and what is not a plain file with one name (a link, a folder, a pipe, a second name of another file) is refused. A file that is not there is no file yet, not a failure.
// What the file holds comes back byte for byte, and nothing comes back from a file that was refused.
#include <errno.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>

#include <functional>
#include <string>

#include "dialogs.h"
#include "file_picker.h"
#include "first_launch_screen.h"
#include "first_launch_ui.h"
#include "panel_paint.h"
#include "panel_pass.h"

// first_launch_screen.cpp also asks a question of its own in a window (the editor's file picker and form, drawn by the editor's frames). This test reads a file and asks no question,
// so everything of that window it stands on is answered here as the editor answers when it has no window to draw in: no font, no form, no picker, nothing said.
host::FilePickerAnswer host::FilePicker_Run(host::FilePickerRequest const &, std::string *, std::string *) { return host::FilePickerAnswer::NoFrames; }
bool PanelPass_HasMenuFont() { return false; }
int32_t PanelPass_MenuFontHeight() { return 0; }
int PanelPass_MenuWidth(int) { return 0; }
int32_t host::Dialogs_ScreenWidth() { return 0; }
bool host::FilePicker_AskForm(host::DialogFormSpec const &, int32_t *) { return false; }
host::FilePickerKind host::FilePicker_Check(std::string const &) { return host::FilePickerKind::Missing; }
void host::FilePicker_CloseScreen() {}
bool host::FilePicker_OpenScreen(std::string *) { return false; }
bool host::FilePicker_Say(std::string const &) { return false; }
void host::FilePicker_StartAgain() {}
host::DialogFormSpec host::FirstLaunch_Form(host::FirstLaunchFacts const &, std::function<int32_t(unsigned char)> const &, int32_t, int32_t) { return host::DialogFormSpec(); }
bool host::FirstLaunch_IniWithLine(std::string const &, std::string const &, std::string const &, std::string const &, std::string *) { return false; }
std::string host::FirstLaunch_Words(host::FirstLaunchFacts const &) { return std::string(); }
std::string host::PanelPaint_SafeText(const std::string &text) { return text; }

static int checksRun = 0, checksFailed = 0;

static void LaunchTest_Check(bool holds, const char *what)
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

static bool MakeFile(const std::string &name, uint64_t size, const std::string &head)
{
	int const file = open(name.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0644);

	if (file < 0)
	{
		return false;
	}

	bool good = ftruncate(file, (off_t)size) == 0 && (head.empty() || pwrite(file, head.data(), head.size(), 0) == (ssize_t)head.size());

	return (close(file) == 0) && good;
}

int main()
{
	char folderMade[] = "first_launch_ini_test.XXXXXX";

	if (!mkdtemp(folderMade))
	{
		printf("  FAILED no folder to work in: %s\n", strerror(errno));
		printf("checks 1; failed 1\n");
		return 1;
	}

	std::string const folder = std::string(folderMade) + "/";
	size_t const kMost = 1024 * 1024;
	std::string text = "left over";
	std::string why;
	bool there = true;

	// 1. A small file comes back byte for byte
	{
		std::string const name = folder + "small.ini";

		MakeFile(name, 22, "[Editor]\nSpeed=3\n");
		bool const read = host::FirstLaunch_ReadIni(name.c_str(), &text, &there, &why);

		LaunchTest_Check(read && there && text.size() == 22 && text.compare(0, 17, "[Editor]\nSpeed=3\n") == 0, "a small file: read whole, byte for byte");
		unlink(name.c_str());
	}

	// 2. A file that is not there is no file yet: no failure, and nothing there
	{
		bool const read = host::FirstLaunch_ReadIni((folder + "missing.ini").c_str(), &text, &there, &why);

		LaunchTest_Check(read && !there && text.empty(), "a file that is not there: no failure, no file yet");
	}

	// 3. An empty file: read, and empty
	{
		std::string const name = folder + "empty.ini";

		MakeFile(name, 0, "");
		bool const read = host::FirstLaunch_ReadIni(name.c_str(), &text, &there, &why);

		LaunchTest_Check(read && there && text.empty(), "an empty file: read, and empty");
		unlink(name.c_str());
	}

	// 4. The most: exactly 1 MB is read whole, one byte more is refused
	{
		std::string const name = folder + "limit.ini";

		MakeFile(name, kMost, "[Editor]\n");
		bool const exact = host::FirstLaunch_ReadIni(name.c_str(), &text, &there, &why);

		LaunchTest_Check(exact && there && text.size() == kMost && text.compare(0, 9, "[Editor]\n") == 0, "a file of exactly 1 MB: read whole");

		MakeFile(name, kMost + 1, "[Editor]\n");
		text = "left over";
		bool const over = host::FirstLaunch_ReadIni(name.c_str(), &text, &there, &why);

		LaunchTest_Check(!over && there && text.empty() && !why.empty(), "a file of 1 MB and one byte: refused, with a reason, nothing handed back");

		MakeFile(name, (uint64_t)4 * 1024 * 1024 * 1024 + 5, "");
		text = "left over";
		bool const huge = host::FirstLaunch_ReadIni(name.c_str(), &text, &there, &why);

		LaunchTest_Check(!huge && there && text.empty(), "a file of 4 GB and five bytes: refused before it is read, nothing handed back");
		unlink(name.c_str());
	}

	// 5. What is not a plain file with one name
	{
		std::string const target = folder + "target.ini", link = folder + "link.ini", second = folder + "second.ini", dir = folder + "folder.d", pipe = folder + "pipe.fifo";

		MakeFile(target, 10, "[Editor]\n");
		text = "left over";
		LaunchTest_Check(symlink("target.ini", link.c_str()) == 0 && !host::FirstLaunch_ReadIni(link.c_str(), &text, &there, &why) && text.empty(), "a link: refused, not followed");
		LaunchTest_Check(::link(target.c_str(), second.c_str()) == 0 && !host::FirstLaunch_ReadIni(target.c_str(), &text, &there, &why) && text.empty(), "a file with a second name: refused");
		LaunchTest_Check(mkdir(dir.c_str(), 0755) == 0 && !host::FirstLaunch_ReadIni(dir.c_str(), &text, &there, &why) && text.empty(), "a folder: refused");
		LaunchTest_Check(mkfifo(pipe.c_str(), 0644) == 0 && !host::FirstLaunch_ReadIni(pipe.c_str(), &text, &there, &why) && text.empty(), "a pipe: refused (and the read did not hang)");
		LaunchTest_Check(!host::FirstLaunch_ReadIni(nullptr, &text, &there, &why), "no name: refused");

		unlink(second.c_str());
		unlink(link.c_str());
		unlink(target.c_str());
		unlink(pipe.c_str());
		rmdir(dir.c_str());
	}

	rmdir(folderMade);
	printf("checks %d; failed %d\n", checksRun, checksFailed);
	return checksFailed == 0 ? 0 : 1;
}
