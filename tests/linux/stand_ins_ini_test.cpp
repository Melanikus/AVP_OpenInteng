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
#include <sys/prctl.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <signal.h>
#include <time.h>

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

static std::string pipeName;

// What a program that is asked about a settings file that is a pipe does: it reads, asks for a number, and writes. A reader that waits for the other end of the pipe never comes back.
static int AskAboutThePipe()
{
	char value[32] = {};
	DWORD const got = GetPrivateProfileStringA("Look", "Speed", "dflt", value, sizeof value, pipeName.c_str());
	UINT const number = GetPrivateProfileIntA("Look", "Speed", 7, pipeName.c_str());
	BOOL const wrote = WritePrivateProfileStringA("Look", "Speed", "2", pipeName.c_str());

	// 0: came back with the default, the default number, and no write (the pipe is not a settings file)
	return (got == 4 && strcmp(value, "dflt") == 0 && number == 7 && !wrote) ? 0 : 3;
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

	// THE HOSTILE FILES AND VALUES (added 2026-12-20 with the checked sizes in windows_calls.cpp). The reader reads at most kLimit bytes (1 MB): a file of exactly that is read whole,
	// one byte more is refused; a line with no end, a value longer than the buffer it is copied into, a buffer of 0 or 1, and numbers past what a 32-bit value holds must each end
	// in a plain answer and never in a copy or a step past the end of anything.
	size_t const kLimit = 1024 * 1024;
	std::string const comment64 = ";" + std::string(62, 'c') + "\n";   // one comment line of exactly 64 bytes

	// a file of exactly `total` bytes: firstLines, comment lines, lastLines
	auto const filled = [&](size_t total)
	{
		std::string text = firstLines;
		size_t pad = total - firstLines.size() - lastLines.size();

		while (pad > 65)
		{
			text += comment64;
			pad -= 64;
		}

		if (pad == 1)
		{
			text += "\n";
		}
		else if (pad >= 2)
		{
			text += ";" + std::string(pad - 2, 'x') + "\n";
		}

		return text + lastLines;
	};

	// 9. A file of exactly 1 MB is read whole (the last section is found, and the key is changed in place); one byte more is not read, and is left as it is
	{
		std::string const name = folder + "limit.ini";
		std::string const exact = filled(kLimit);
		std::string after;
		char kept[16] = {};
		bool const made = IniTest_MakeFile(name, exact);

		GetPrivateProfileStringA("Last", "Kept", "none", kept, sizeof kept, name.c_str());
		IniTest_Check(made && exact.size() == kLimit && strcmp(kept, "yes") == 0, "a file of exactly 1 MB: the reader finds the key in its last section");

		BOOL const wrote = WritePrivateProfileStringA("Look", "Speed", "2", name.c_str());

		IniTest_Check(wrote && IniTest_TextOfFile(name, &after) && after.size() == kLimit && after.compare(0, 15, "[Look]\nSpeed=2\n") == 0, "a file of exactly 1 MB: the change is made, the file is the same size");
		unlink(name.c_str());

		std::string const over = filled(kLimit + 1);
		char keptOver[16] = {};

		IniTest_MakeFile(name, over);
		GetPrivateProfileStringA("Last", "Kept", "none", keptOver, sizeof keptOver, name.c_str());
		IniTest_Check(over.size() == kLimit + 1 && strcmp(keptOver, "none") == 0, "a file of 1 MB and one byte: the reader does not read it (the fallback comes back)");
		IniTest_Check(!WritePrivateProfileStringA("Look", "Speed", "2", name.c_str()) && IniTest_TextOfFile(name, &after) && after == over, "a file of 1 MB and one byte: the change is refused, the file is as it was");
		unlink(name.c_str());
	}

	// 10. A line with no end: the file is one line, 1 MB of letters after "Speed=", with no new-line anywhere
	{
		std::string const name = folder + "noend.ini";
		std::string const text = "[Look]\nSpeed=" + std::string(kLimit - 20, 'a');
		char small[16] = {};
		IniTest_MakeFile(name, text);

		DWORD const got = GetPrivateProfileStringA("Look", "Speed", "none", small, sizeof small, name.c_str());

		IniTest_Check(got == 15 && strcmp(small, std::string(15, 'a').c_str()) == 0, "a line with no end: the value is cut to the buffer, with its closing 0");
		unlink(name.c_str());

		// and a file of nothing but new-lines, a whole megabyte of empty lines, with no key in it
		IniTest_MakeFile(name, std::string(kLimit, '\n'));
		GetPrivateProfileStringA("Look", "Speed", "none", small, sizeof small, name.c_str());
		IniTest_Check(strcmp(small, "none") == 0, "a megabyte of empty lines: no key, the fallback comes back");
		unlink(name.c_str());
	}

	// 11. The buffer the value is copied into: its size is held to, whatever the value and whatever size is claimed
	{
		std::string const name = folder + "buffer.ini";
		char buffer[64];
		IniTest_MakeFile(name, "[Look]\nSpeed=abcdefghij\n");

		memset(buffer, 'Z', sizeof buffer);
		DWORD got = GetPrivateProfileStringA("Look", "Speed", "", buffer, 6, name.c_str());
		IniTest_Check(got == 5 && strcmp(buffer, "abcde") == 0 && buffer[6] == 'Z', "a buffer of 6: five letters and the closing 0, nothing after it touched");

		memset(buffer, 'Z', sizeof buffer);
		got = GetPrivateProfileStringA("Look", "Speed", "", buffer, 1, name.c_str());
		IniTest_Check(got == 0 && buffer[0] == '\0' && buffer[1] == 'Z', "a buffer of 1: only the closing 0");

		memset(buffer, 'Z', sizeof buffer);
		got = GetPrivateProfileStringA("Look", "Speed", "", buffer, 0, name.c_str());
		IniTest_Check(got == 0 && buffer[0] == 'Z', "a buffer of 0: nothing is written");

		memset(buffer, 'Z', sizeof buffer);
		got = GetPrivateProfileStringA("Look", "Speed", "", buffer, 11, name.c_str());
		IniTest_Check(got == 10 && strcmp(buffer, "abcdefghij") == 0 && buffer[11] == 'Z', "a buffer of exactly the value and its 0: all of it");

		memset(buffer, 'Z', sizeof buffer);
		got = GetPrivateProfileStringA("Look", "Speed", "", buffer, 0xFFFFFFFFu, name.c_str());
		IniTest_Check(got == 10 && strcmp(buffer, "abcdefghij") == 0 && buffer[11] == 'Z', "a buffer said to hold 4 billion: only the value's own letters are copied");

		memset(buffer, 'Z', sizeof buffer);
		got = GetPrivateProfileStringA("Look", "Missing", "0123456789", buffer, 4, name.c_str());
		IniTest_Check(got == 3 && strcmp(buffer, "012") == 0 && buffer[4] == 'Z', "a missing key and a longer fallback: the fallback is cut to the buffer too");

		IniTest_Check(GetPrivateProfileStringA("Look", "Speed", "", nullptr, 16, name.c_str()) == 0, "no buffer at all: nothing is copied");
		unlink(name.c_str());
	}

	// 12. A number: what fits in 32 bits is read as it always was; a number past that (or past a long) is not wrapped into another number, the fallback comes back
	{
		std::string const name = folder + "numbers.ini";
		IniTest_MakeFile(name, "[N]\nMax=2147483647\nMaxU=4294967295\nNeg=-1\nMinInt=-2147483648\nOverU=4294967296\nUnderInt=-2147483649\nHuge=99999999999999999999\nJunk=abc\nTrail=12abc\nEmpty=\nPlus=+5\nSpace=  42  \n");
		auto const number = [&](const char *key) { return (unsigned long long)GetPrivateProfileIntA("N", key, 7, name.c_str()); };

		IniTest_Check(number("Max") == 2147483647ull, "a number: the biggest int is read");
		IniTest_Check(number("MaxU") == 4294967295ull, "a number: the biggest unsigned value is read");
		IniTest_Check(number("Neg") == 4294967295ull, "a number: -1 is read as before (the unsigned value of -1)");
		IniTest_Check(number("MinInt") == 2147483648ull, "a number: the smallest int is read");
		IniTest_Check(number("OverU") == 7, "a number: 4294967296 is past 32 bits, the fallback comes back");
		IniTest_Check(number("UnderInt") == 7, "a number: -2147483649 is past 32 bits, the fallback comes back");
		IniTest_Check(number("Huge") == 7, "a number: twenty nines is past any size, the fallback comes back");
		IniTest_Check(number("Junk") == 0, "a number: letters are 0, as before");
		IniTest_Check(number("Trail") == 12, "a number: digits then letters are the digits, as before");
		IniTest_Check(number("Empty") == 7, "a number: nothing after the = is the fallback, as before");
		IniTest_Check(number("Plus") == 5 && number("Space") == 42, "a number: a plus sign and spaces round it are read, as before");
		unlink(name.c_str());
	}

	// 13. A change that would leave a file the reader will not read back is refused, and the file is left as it was
	{
		std::string const name = folder + "grow.ini";
		std::string after;
		bool const made = IniTest_MakeFile(name, firstLines + lastLines);
		BOOL const huge = WritePrivateProfileStringA("Look", "Speed", std::string(kLimit + 1, 'v').c_str(), name.c_str());

		IniTest_Check(made && !huge && IniTest_TextOfFile(name, &after) && after == firstLines + lastLines, "a value bigger than 1 MB: the change is refused, the file is as it was");

		std::string const exact = filled(kLimit);

		IniTest_MakeFile(name, exact);
		BOOL const one = WritePrivateProfileStringA("Look", "Speed", "22", name.c_str());

		IniTest_Check(!one && IniTest_TextOfFile(name, &after) && after == exact, "a file of exactly 1 MB and a change that makes it one byte more: refused, the file is as it was");
		unlink(name.c_str());
	}

	// 14. Words that would make more than the one line asked for, or a line read back as something else, are refused, and the file is left as it was
	{
		std::string const name = folder + "words.ini";
		std::string after;
		bool const made = IniTest_MakeFile(name, firstLines + lastLines);
		bool untouched = true;

		struct Case { const char *section; const char *key; const char *value; const char *what; };
		Case const refused[] = {
			{ "Look", "Speed", "1\n[Other]\nx=1", "a value with a new-line in it (it would write a section of its own)" },
			{ "Look", "Speed", "1\rx=1", "a value with a carriage return in it" },
			{ "Look", "Spe\ned", "1", "a key with a new-line in it" },
			{ "Look", "Spe=ed", "1", "a key with an = in it" },
			{ "Look", "[Speed", "1", "a key that begins with [" },
			{ "Look", ";Speed", "1", "a key that begins with ;" },
			{ "Look", " [Speed", "1", "a key that begins with a blank and then [" },
			{ "Look", "\t;Speed", "1", "a key that begins with a tab and then ;" },
			{ "Look", " \t [Speed", "1", "a key that begins with blanks and then [" },
			{ "Lo]ok", "Speed", "1", "a section with a ] in it" },
			{ "Lo\nok", "Speed", "1", "a section with a new-line in it" },
		};

		for (Case const &one : refused)
		{
			bool const no = !WritePrivateProfileStringA(one.section, one.key, one.value, name.c_str());

			untouched = IniTest_TextOfFile(name, &after) && after == firstLines + lastLines && untouched;
			IniTest_Check(made && no, one.what);
		}

		IniTest_Check(untouched, "words that make more than one line: the file is as it was after every one");

		// the controls: a value with spaces, a ; and an = inside it is one line and is written; so is the key's removal (no value)
		char value[32] = {};

		IniTest_Check(WritePrivateProfileStringA("Look", "Speed", "a b;c=d", name.c_str()), "a value with a space, a ; and an = inside: written");
		GetPrivateProfileStringA("Look", "Speed", "", value, sizeof value, name.c_str());
		IniTest_Check(strcmp(value, "a b;c=d") == 0, "a value with a space, a ; and an = inside: read back as it was written");
		IniTest_Check(WritePrivateProfileStringA("Look", "Speed", nullptr, name.c_str()) && IniTest_TextOfFile(name, &after) && after == "[Look]\n" + lastLines, "no value: the key goes");
		unlink(name.c_str());
	}

	// 3. A pipe at the settings file's name: the three calls come back (with the defaults, no write) and do not wait for ever for the other end of the pipe
	{
		pipeName = folder + "pipe.ini";

		bool const made = mkfifo(pipeName.c_str(), 0644) == 0;
		pid_t const child = made ? fork() : -1;

		if (child == 0)
		{
			prctl(PR_SET_PDEATHSIG, SIGKILL);   // a child that waits in open() must not outlive a test that was stopped
			_exit(AskAboutThePipe());
		}

		bool finished = false;
		int raw = 0;

		for (int tenths = 0; tenths < 100 && child > 0 && !finished; tenths++)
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

		IniTest_Check(made && finished, "a pipe as the settings file: the three calls come back (10 seconds allowed)");
		IniTest_Check(finished && WIFEXITED(raw) && WEXITSTATUS(raw) == 0, "a pipe as the settings file: the defaults come back and nothing is written");
		unlink(pipeName.c_str());
	}

	rmdir(folderMade);
	printf("checks %d; failed %d\n", checksRun, checksFailed);
	return checksFailed == 0 ? 0 : 1;
}
