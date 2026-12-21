// drop_list_test.cpp: the Linux editor's side of a file dropped on its window: the list Windows' DragQueryFileW reads (OI_DropMake in
// openinteng/platform/linux/stand-ins/windows_calls.cpp) and the look at each dropped name (openinteng/platform/linux/drop_plain_file.h). Written 2026-12-20 for AVP_OpenInteng.
// A program of its own, with no window and no X server: CMakeLists.txt builds it with the editor and "ctest --test-dir <build folder>" runs it. It works in a new folder
// that it makes inside the folder it runs in, and takes that folder away at the end. Prints "N ok, M failed".
//
// THE LIST (what the editor's drop code reads as Windows' own): the count (index 0xFFFFFFFF), the length (no buffer), the text (cut to the room, with its end), an empty place where a
// name was refused, an index past the end, a name that is not UTF-8, at most 256 names, and a handle that is not a list (or that was freed) gives 0 and never a crash.
// THE LOOK AT A NAME: a plain file is let through; and each way a hostile name can lead somewhere else is refused in words, and never opened: a link to a file, a link on the way, a folder,
// a named pipe with nobody on its other end (an open would wait for ever: the test says the look came back at once), a device, a name that is not there, a name that is not full, and the
// words never carry a letter that is not plain ASCII and are at most 60 letters (+ "...").
#include <dirent.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <sys/stat.h>

#include <string>

#include <windows.h>
#include <shellapi.h>

#include "file_picker.h"
#include "drop_plain_file.h"

// windows_calls.cpp hands its file dialogs to the editor's own file picker; this test has none
host::FilePickerAnswer host::FilePicker_Run(host::FilePickerRequest const &, std::string *, std::string *)
{
	return host::FilePickerAnswer::NoFrames;
}

static int checksRun = 0, checksFailed = 0;

static void Check(bool holds, const std::string &words)
{
	checksRun++;

	if (!holds)
	{
		checksFailed++;
	}

	printf("  %s %s\n", holds ? "ok" : "FAILED", words.c_str());
}

static std::string Narrow(const wchar_t *wide)
{
	std::string text;

	for (; *wide; wide++)
	{
		text.push_back(*wide < 0x80 ? (char)*wide : '?');
	}

	return text;
}

static void TestList()
{
	std::string const lines = "/tmp/a.png\n\n/tmp/caf\xc3\xa9.png\n/tmp/bad\xff.png\n";
	HDROP const drop = OI_DropMake(lines.data(), lines.size(), "first words");

	Check(drop != nullptr, "a list is made");
	Check(DragQueryFileW(drop, 0xFFFFFFFFu, nullptr, 0) == 4, "the count is 4 (an empty place counts)");
	Check(std::string(OI_DropWhy(drop)) == "first words", "the words are kept");
	Check(DragQueryFileW(drop, 0, nullptr, 0) == 10, "the length of the first is 10");

	wchar_t big[64];

	Check(DragQueryFileW(drop, 0, big, 64) == 10 && Narrow(big) == "/tmp/a.png", "the first is read whole");

	wchar_t small[6];

	Check(DragQueryFileW(drop, 0, small, 6) == 5 && Narrow(small) == "/tmp/" && small[5] == 0, "a room of 6 holds 5 letters and the end");
	Check(DragQueryFileW(drop, 0, small, 1) == 0 && small[0] == 0, "a room of 1 holds only the end");
	Check(DragQueryFileW(drop, 0, small, 0) == 0, "a room of 0 holds nothing and writes nothing");
	Check(DragQueryFileW(drop, 1, nullptr, 0) == 0 && DragQueryFileW(drop, 1, big, 64) == 0 && big[0] == 0, "an empty place is a name of no letters");
	Check(DragQueryFileW(drop, 2, nullptr, 0) == 13, "a UTF-8 name is its letters (13: /tmp/caf + e acute + .png)");
	Check(DragQueryFileW(drop, 4, big, 64) == 0 && DragQueryFileW(drop, 99, nullptr, 0) == 0, "an index past the end gives 0");
	DragFinish(drop);

	int notAList = 0;
	char fake[64];

	memset(fake, 0, sizeof(fake));
	Check(DragQueryFileW(nullptr, 0xFFFFFFFFu, nullptr, 0) == 0 && DragQueryFileW((HDROP)&notAList, 0xFFFFFFFFu, nullptr, 0) == 0 && DragQueryFileW((HDROP)fake, 0, big, 64) == 0,
		"nothing, and what is not a list, gives 0");
	Check(std::string(OI_DropWhy(nullptr)).empty() && std::string(OI_DropWhy((HDROP)fake)).empty(), "and has no words");
	DragFinish(nullptr);
	DragFinish((HDROP)fake);
	Check(true, "finishing nothing, or what is not a list, does nothing");

	// A HANDLE THAT WAS FREED answers 0 and is never read (run under the address sanitizer, a read of the freed list is a report)
	HDROP const gone = OI_DropMake("/a\n", 3, "words");

	Check(OI_DropIsLive(gone) && !OI_DropIsLive(nullptr), "a list is alive until it is finished");
	DragFinish(gone);
	Check(!OI_DropIsLive(gone), "and not after");
	Check(DragQueryFileW(gone, 0xFFFFFFFFu, nullptr, 0) == 0 && DragQueryFileW(gone, 0, big, 64) == 0, "a list that was freed gives 0");
	Check(std::string(OI_DropWhy(gone)).empty(), "and no words");
	DragFinish(gone);
	Check(true, "and finishing it again does nothing");

	// A LONG NAME is an empty place (the length handed to the converter is an int: a name of 20000 letters is no name), the others stay
	std::string const longLine = "/" + std::string(20000, 'a') + "\n/b\n";
	HDROP const longs = OI_DropMake(longLine.data(), longLine.size(), "");

	Check(DragQueryFileW(longs, 0xFFFFFFFFu, nullptr, 0) == 2 && DragQueryFileW(longs, 0, nullptr, 0) == 0 && DragQueryFileW(longs, 1, nullptr, 0) == 2, "a name of 20000 letters is an empty place and the next name is read");
	DragFinish(longs);

	// A ZERO INSIDE A NAME is an empty place (the look at the name and the extension check would read different names)
	std::string const withZero("/a\0.png\n/b\n", 11);
	HDROP const zeros = OI_DropMake(withZero.data(), withZero.size(), "");

	Check(DragQueryFileW(zeros, 0xFFFFFFFFu, nullptr, 0) == 2 && DragQueryFileW(zeros, 0, nullptr, 0) == 0 && DragQueryFileW(zeros, 1, nullptr, 0) == 2, "a zero inside a name makes it an empty place and the next name is read");
	DragFinish(zeros);

	std::string many;

	for (int i = 0; i < 300; i++)
	{
		many += "/a\n";
	}

	HDROP const lots = OI_DropMake(many.data(), many.size(), "");

	Check(DragQueryFileW(lots, 0xFFFFFFFFu, nullptr, 0) == 256, "300 names are cut to 256");
	DragFinish(lots);

	HDROP const none = OI_DropMake("", 0, nullptr);

	Check(DragQueryFileW(none, 0xFFFFFFFFu, nullptr, 0) == 0 && std::string(OI_DropWhy(none)).empty(), "a list of nothing, with no words");
	DragFinish(none);
}

// A file of one byte, made and closed; false (with errno) when it could not be
static bool Touch(const std::string &path)
{
	FILE *const made = fopen(path.c_str(), "wb");

	if (made == nullptr)
	{
		return false;
	}

	bool const wrote = fputs("x", made) >= 0;

	return fclose(made) == 0 && wrote;
}

static std::string Make(const std::string &folder, const char *name)
{
	return folder + "/" + name;
}

static void TestUtf8()
{
	Check(DropWellFormedUtf8("") && DropWellFormedUtf8("/tmp/a.png") && DropWellFormedUtf8("/tmp/caf\xc3\xa9.png") && DropWellFormedUtf8("\xe2\x82\xac") && DropWellFormedUtf8("\xf0\x9f\x98\x80"), "well-formed UTF-8 is let through (1, 2, 3 and 4 bytes)");
	Check(DropWellFormedUtf8("\xc2\x80") && DropWellFormedUtf8("\xdf\xbf") && DropWellFormedUtf8("\xe0\xa0\x80") && DropWellFormedUtf8("\xef\xbf\xbf") && DropWellFormedUtf8("\xf0\x90\x80\x80") && DropWellFormedUtf8("\xf4\x8f\xbf\xbf"),
		"the first and last letter of each length are let through");
	Check(!DropWellFormedUtf8("bad\xff.png") && !DropWellFormedUtf8("\x80") && !DropWellFormedUtf8("a\xbf"), "a byte that starts no letter is refused (FF, a half letter)");
	Check(!DropWellFormedUtf8("..\xc0\xaf") && !DropWellFormedUtf8("\xc1\xbf") && !DropWellFormedUtf8("\xe0\x80\xaf") && !DropWellFormedUtf8("\xf0\x80\x80\xaf"), "an overlong letter (C0 AF, which a lax reader makes a slash) is refused");
	Check(!DropWellFormedUtf8("\xed\xa0\x80") && !DropWellFormedUtf8("\xed\xbf\xbf"), "a surrogate is refused");
	Check(!DropWellFormedUtf8("\xf4\x90\x80\x80") && !DropWellFormedUtf8("\xf5\x80\x80\x80"), "a letter above U+10FFFF is refused");
	Check(!DropWellFormedUtf8("\xc3") && !DropWellFormedUtf8("a\xe2\x82") && !DropWellFormedUtf8("\xf0\x9f\x98") && !DropWellFormedUtf8("\xc3\x28"), "a letter cut short, or followed by what is not its end, is refused");
}

static void TestLook()
{
	char pattern[] = "drop-look-XXXXXX";

	if (mkdtemp(pattern) == nullptr)
	{
		Check(false, "a folder to work in could not be made");
		return;
	}

	char whole[4096];

	if (realpath(pattern, whole) == nullptr)
	{
		Check(false, "the folder's own name could not be read");
		return;
	}

	std::string const home = whole;
	std::string const file = Make(home, "plain.png");
	std::string const link = Make(home, "link.png");
	std::string const folder = Make(home, "folder");
	std::string const linkedFolder = Make(home, "linked-folder");
	std::string const pipe = Make(home, "pipe.png");

	if (!Touch(file))
	{
		Check(false, "the plain file could not be made (" + std::string(strerror(errno)) + "), so the rows that need it are not tried");
		rmdir(home.c_str());
		return;
	}

	symlink("plain.png", link.c_str());
	mkdir(folder.c_str(), 0700);
	if (!Touch(Make(folder, "inside.png")))
	{
		Check(false, "the file in the folder could not be made (" + std::string(strerror(errno)) + "), so the rows that need it are not tried");
		unlink(file.c_str());
		rmdir(folder.c_str());
		rmdir(home.c_str());
		return;
	}

	symlink("folder", linkedFolder.c_str());
	mkfifo(pipe.c_str(), 0600);

	Check(DropNotPlainWhy(file).empty(), "a plain file is let through");
	Check(DropNotPlainWhy(Make(folder, "inside.png")).empty(), "a plain file in a folder is let through");
	Check(DropNotPlainWhy(home + "//folder//inside.png").empty(), "a name with // in it is the same place");

	std::string why = DropNotPlainWhy(link);

	Check(why.find("is a link") != std::string::npos, "a link to a file is refused: " + why);
	why = DropNotPlainWhy(Make(linkedFolder, "inside.png"));
	Check(why.find("link in its folders") != std::string::npos, "a plain file behind a linked folder is refused: " + why);
	why = DropNotPlainWhy(folder);
	Check(why.find("is a folder") != std::string::npos, "a folder is refused: " + why);
	why = DropNotPlainWhy(folder + "/");
	Check(why.find("is a folder") != std::string::npos, "a folder with its slash is refused: " + why);

	timespec before, after;

	clock_gettime(CLOCK_MONOTONIC, &before);
	why = DropNotPlainWhy(pipe);
	clock_gettime(CLOCK_MONOTONIC, &after);
	Check(why.find("not a plain file") != std::string::npos, "a pipe is refused: " + why);
	Check(after.tv_sec - before.tv_sec < 2, "and the look came back at once (the pipe was never opened)");
	why = DropNotPlainWhy("/dev/null");
	Check(why.find("not a plain file") != std::string::npos, "a device is refused: " + why);
	why = DropNotPlainWhy(Make(home, "not-there.png"));
	Check(why.find("can't be found") != std::string::npos, "a name that is not there is refused: " + why);
	why = DropNotPlainWhy(file + "/");
	Check(why.find("not a folder") != std::string::npos, "a file named with a slash after it is refused: " + why);
	why = DropNotPlainWhy(file + "/x");
	Check(why.find("not a folder") != std::string::npos, "a part of the way that is a file is refused: " + why);
	why = DropNotPlainWhy("plain.png");
	Check(why.find("not a full name") != std::string::npos, "a name that is not full is refused: " + why);
	why = DropNotPlainWhy("");
	Check(why.find("not a full name") != std::string::npos, "no name is refused: " + why);
	why = DropNotPlainWhy(std::string("/tmp/a\0b.png", 13));
	Check(why.find("control character") != std::string::npos, "a zero inside a name is refused: " + why);
	why = DropNotPlainWhy("/tmp/a\x01" "b.png");
	Check(why.find("control character") != std::string::npos, "a letter below a space is refused: " + why);
	why = DropNotPlainWhy("/tmp/a\x7f" "b.png");
	Check(why.find("control character") != std::string::npos, "a DEL is refused: " + why);
	why = DropNotPlainWhy("/tmp/a\nb.png");
	Check(why.find("control character") != std::string::npos, "a new line is refused: " + why);

	std::string const odd = Make(home, "t\x01\xc3\xa9.png");

	why = DropNotPlainWhy(odd);
	Check(why.find("control character") != std::string::npos && why.find('\x01') == std::string::npos && why.find('\xc3') == std::string::npos, "the words carry no letter that is not plain ASCII: " + why);

	std::string const accented = Make(home, "caf\xc3\xa9.png");

	why = DropNotPlainWhy(accented);
	Check(why.find("can't be found") != std::string::npos && why.find('\xc3') == std::string::npos, "a UTF-8 letter is no control character, and the words show it as ?: " + why);

	std::string const longName = "/" + std::string(500, 'a');

	why = DropNotPlainWhy(longName);
	Check(why.size() < 100 && why.find("...") != std::string::npos, "a long name is shortened in the words (" + std::to_string((unsigned long long)why.size()) + " letters)");

	unlink(link.c_str());
	unlink(linkedFolder.c_str());
	unlink(pipe.c_str());
	unlink(file.c_str());
	unlink(Make(folder, "inside.png").c_str());
	rmdir(folder.c_str());
	rmdir(home.c_str());
}

int main()
{
	TestList();
	TestUtf8();
	TestLook();
	printf("%d ok, %d failed\n", checksRun - checksFailed, checksFailed);
	return checksFailed == 0 ? 0 : 1;
}
