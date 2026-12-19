// first_launch_screen.cpp (Linux): the first-launch setup's own part (src/host/first_launch_screen.h): AVP_OpenInteng.ini read and written, and what the editor says when it finds
// no game. Written 2026-12-19 for the Open Inteng Linux proof of concept. Each part is one of the kinds of linux/stand_ins/windows_calls.cpp:
//   REAL: FirstLaunch_ReadIni, by the Windows one's rule with Linux's own calls; FirstLaunch_WriteIni, the very same call as on Windows (put_in_place.h, which the level's save uses too).
//   NOT YET: FirstLaunch_NotFound. On Windows it asks in Windows' own box and opens Windows' own folder picker; here it says the same words on the error output, says how to write
//   DataFolder= by hand, and answers Not now (the editor closes), as the Windows one does when nobody is at the screen. A real one asks in the editor's own window and checks the
//   folder picked by SaveFolder_WhyNotUsable and its avp_rifs (never a link) before it writes a byte, as first_launch_screen.cpp's WhyNotTheGame does.
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <unistd.h>
#include <sys/stat.h>

#include <string>

#include "first_launch_screen.h"
#include "first_launch_ui.h"
#include "put_in_place.h"   // PutInPlace_WriteSmallFile: the ini written over in one step, nothing deleted that could be its only copy
#include "editor_compat.h"

namespace
{
	size_t const kSettingsMostBytes = 1024 * 1024;   // as first_launch_screen.cpp's: the ini is read whole before a line of it is written, and is never over 1 MB

	// The words to the error output, a line each, as first_launch_screen.cpp's Say writes them ("first launch: ...")
	void Say(std::string const &words)
	{
		std::string line;

		for (char const letter : words)
		{
			line += letter == '\n' ? ' ' : letter;
		}

		fprintf(stderr, "AVP_OpenInteng: first launch: %s\n", line.c_str());
		fflush(stderr);
	}

	// The folder above the editor's own, where the Windows one looks for the game too: "/home/me/games/AVP_OpenInteng" -> "/home/me/games"; the top folder has none
	std::string Above(std::string folder)
	{
		while (folder.size() > 1 && folder.back() == '/')
		{
			folder.pop_back();
		}

		size_t const cut = folder.find_last_of('/');

		if (cut == std::string::npos || folder.size() <= 1)
		{
			return std::string();
		}

		return cut == 0 ? std::string("/") : folder.substr(0, cut);
	}
}

// READ WHOLE, judged on its own handle, its link never followed: a plain file with one name, at most 1 MB (the Windows one's rule). The name is spelled as the disk spells it
// (Posix_SpellPath, as the game's own file calls spell theirs); no file there is no file yet, not a failure.
bool host::FirstLaunch_ReadIni(char const *settingsFile, std::string *text, bool *there, std::string *why)
{
	text->clear();
	*there = false;

	char spelled[4096];

	if (!settingsFile || !Posix_SpellPath(settingsFile, spelled, sizeof spelled))
	{
		*why = "its name is refused";
		return false;
	}

	// O_NOFOLLOW: a link at the name is refused, never followed; O_NONBLOCK: a pipe at the name can't hold the open (it is refused below, as not a plain file)
	int const file = open(spelled, O_RDONLY | O_NOFOLLOW | O_NONBLOCK | O_CLOEXEC);

	if (file < 0)
	{
		if (errno == ENOENT)
		{
			return true;   // no ini yet
		}

		*there = true;
		*why = errno == ELOOP ? "it isn't a plain file (a link)" : "it can't be read";
		return false;
	}

	*there = true;

	struct stat about;

	if (fstat(file, &about) != 0 || !S_ISREG(about.st_mode) || about.st_nlink != 1)
	{
		close(file);
		*why = "it isn't a plain file with one name (a link, a folder, or one name of a file with several)";
		return false;
	}

	if (about.st_size < 0 || (unsigned long long)about.st_size > kSettingsMostBytes)
	{
		close(file);
		*why = "it can't be read, or it is larger than 1 MB";
		return false;
	}

	text->resize((size_t)about.st_size);

	size_t done = 0;

	while (done < text->size())
	{
		ssize_t const got = read(file, &(*text)[done], text->size() - done);

		if (got < 0 && errno == EINTR)
		{
			continue;
		}

		if (got <= 0)
		{
			break;
		}

		done += (size_t)got;
	}

	close(file);

	if (done != text->size())
	{
		text->clear();
		*why = "it couldn't be read whole";
		return false;
	}

	return true;
}

// WRITTEN BACK IN ONE STEP: the very call the Windows one makes (put_in_place.h)
bool host::FirstLaunch_WriteIni(char const *settingsFile, std::string const &written, bool there, std::string *why, bool *filesLeft)
{
	bool left = false;
	bool const done = host::PutInPlace_WriteSmallFile(settingsFile, written, there, why, &left);

	if (filesLeft)
	{
		*filesLeft = left;
	}

	return done;
}

// NOT YET (above): the words, then Not now
bool host::FirstLaunch_NotFound(char const *programFolder, char const *settingsFile, std::string *)
{
	FirstLaunchFacts facts;

	facts.programFolder = programFolder ? programFolder : "";

	std::string const above = Above(facts.programFolder);

	if (!above.empty())
	{
		facts.looked.push_back(above);
	}

	Say(FirstLaunch_Words(facts));
	OI_NotOnLinuxYet("The first launch's folder picker");
	Say(std::string("Not now: picking the game's folder isn't on Linux yet. Write DataFolder=<the folder that holds avp_rifs> under [Editor] in ") +
		(settingsFile ? settingsFile : "AVP_OpenInteng.ini") + ", then start the editor again");
	return false;
}
