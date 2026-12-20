// first_launch_screen.cpp (Linux): the first-launch setup's own part (openinteng/engine/core/first_launch_screen.h): AVP_OpenInteng.ini read and written, and what the editor says when it finds
// no game. Written 2026-12-19 for the Open Inteng Linux proof of concept. Each part is one of the kinds of openinteng/platform/linux/stand-ins/windows_calls.cpp:
//   REAL: FirstLaunch_ReadIni, by the Windows one's rule with Linux's own calls; FirstLaunch_WriteIni, the very same call as on Windows (put_in_place.h, which the level's save uses too).
//   REAL, from 2026-12-19: FirstLaunch_NotFound. On Windows it asks in Windows' own box and opens Windows' own folder picker. Here the editor opens a window of its own for the question (the editor's
//   font, no game file needed: file_picker.h FilePicker_UseScreen), shows the same words in its own form (first_launch_ui.h: Browse... / Not now), and Browse... opens the editor's own folder picker
//   (file_picker.h). The folder picked is held to the data folder's checks (SaveFolder_WhyNotUsable, then its avp_rifs, never a link) before a byte is written, as first_launch_screen.cpp's
//   WhyNotTheGame does, written as DataFolder= in the ini as WriteDataFolder does, and the editor then starts itself again (one start for every run), now finding the folder.
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <unistd.h>
#include <sys/stat.h>

#include <string>

#include "dialogs.h"
#include "file_picker.h"       // the editor's own picker and the window it asks in (the first launch has none yet)
#include "first_launch_screen.h"
#include "first_launch_ui.h"
#include "nobody_watching.h"
#include "panel_paint.h"       // PanelPaint_SafeText: the editor's one rule for safe text
#include "panel_pass.h"        // the letters the dialogs draw with
#include "save_folder.h"       // SaveFolder_WhyNotUsable: the data folder's own rule
#include "put_in_place.h"   // PutInPlace_WriteSmallFile: the ini written over in one step, nothing deleted that could be its only copy
#include "editor_compat.h"
#include "checked_size.h"   // SizeSub and SizeAdd: a size or a place worked out from a file says "no" where a plain - or + would wrap round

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

	size_t const total = (size_t)about.st_size;   // not above kSettingsMostBytes: held just above

	text->resize(total);

	size_t done = 0;

	while (done < total)
	{
		size_t left = 0;

		// what is left to read is worked out checked (done is never past the total)
		if (!SizeSub(total, done, &left))
		{
			break;
		}

		ssize_t const got = read(file, &(*text)[done], left);

		if (got < 0 && errno == EINTR)
		{
			continue;
		}

		// no more to read, a failure, or a read that says it gave more than was asked: the file was not read whole
		if (got <= 0 || (size_t)got > left || !SizeAdd(done, (size_t)got, &done))
		{
			break;
		}
	}

	close(file);

	if (done != total)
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

namespace
{
	// The data folder's checks, before anything is written: the same as the start makes of a written DataFolder= (editor_main.cpp), and the Windows setup's WhyNotTheGame. A link is never followed:
	// the folder and its avp_rifs are asked with lstat.
	char const *WhyNotTheGame(std::string const &folder, std::string *checked)
	{
		char usable[4096];

		if (char const *const why = SaveFolder_WhyNotUsable(folder.c_str(), usable, sizeof(usable)))
		{
			return why;
		}

		std::string clean = usable;

		while (clean.size() > 1 && clean.back() == '/')
		{
			clean.pop_back();
		}

		switch (host::FilePicker_Check(clean + "/avp_rifs"))
		{
			case host::FilePickerKind::Folder:
				break;
			case host::FilePickerKind::Other:
				return "its avp_rifs folder is a link, or another special file, not a plain folder";
			default:
				return "it has no avp_rifs folder in it, so it isn't the game's folder";
		}

		*checked = clean;
		return nullptr;
	}

	// DataFolder=<folder> into AVP_OpenInteng.ini, every other byte kept (first_launch_ui.h), read and written as FirstLaunch_ReadIni and FirstLaunch_WriteIni do
	bool WriteDataFolder(char const *settingsFile, std::string const &folder, std::string *why, bool *filesLeft)
	{
		std::string text;
		std::string written;
		bool there = false;

		if (!host::FirstLaunch_ReadIni(settingsFile, &text, &there, why))
		{
			return false;
		}

		if (!host::FirstLaunch_IniWithLine(text, "Editor", "DataFolder", folder, &written))
		{
			*why = "the folder's name can't be written as one line";
			return false;
		}

		return host::FirstLaunch_WriteIni(settingsFile, written, there, why, filesLeft);
	}
}

// The words (and the error output's lines), the editor's own window with the form, Browse... to the folder picker, the checks, the line written, and the editor started again. Not now, or a closed
// window, or a refusal that can't be answered: false, as the Windows one does when nobody is at the screen.
bool host::FirstLaunch_NotFound(char const *programFolder, char const *settingsFile, std::string *dataFolder)
{
	FirstLaunchFacts facts;

	facts.programFolder = programFolder ? programFolder : "";

	std::string const above = Above(facts.programFolder);

	if (!above.empty())
	{
		facts.looked.push_back(above);
	}

	Say(FirstLaunch_Words(facts));

	if (!dataFolder || !settingsFile)
	{
		Say("Not now");
		return false;
	}

	std::string why;

	if (!FilePicker_OpenScreen(&why))
	{
		Say("Not now (" + why + ")");
		FilePicker_CloseScreen();
		return false;
	}

	bool const inteng = PanelPass_HasMenuFont();
	int32_t const fontHeight = inteng ? PanelPass_MenuFontHeight() : kPanelPassLineHeight;
	DialogFormSpec const form = FirstLaunch_Form(facts, [](unsigned char letter) { return (int32_t)PanelPass_MenuWidth(letter); }, fontHeight, Dialogs_ScreenWidth());

	for (;;)
	{
		int32_t answer = kFirstLaunchNotNow;

		// Return is the form's own Ok (dialog_box.h), and the one button that is not Not now is Browse...: Return takes it, as a click does
		if (!FilePicker_AskForm(form, &answer) || (answer != kFirstLaunchBrowse && answer != kDialogOk))
		{
			Say("Not now");
			FilePicker_CloseScreen();
			return false;
		}

		FilePickerRequest request;
		std::string picked;
		std::string pickWords;

		request.title = "The game's folder";
		request.mode = FilePickerMode::Folder;
		request.startFolder = above;

		if (FilePicker_Run(request, &picked, &pickWords) != FilePickerAnswer::Picked)
		{
			if (!pickWords.empty() && !FilePicker_Say(pickWords))
			{
				break;
			}

			continue;   // cancelled: the form is asked again, as Windows' is
		}

		std::string checked;

		if (char const *const whyNot = WhyNotTheGame(picked, &checked))
		{
			std::string const words = "That folder can't be used: " + std::string(whyNot) + ". Nothing was written.\n\n" + PanelPaint_SafeText(picked);

			Say(words);

			if (!FilePicker_Say(words))
			{
				break;
			}

			continue;
		}

		bool filesLeft = false;

		if (!WriteDataFolder(settingsFile, checked, &why, &filesLeft))
		{
			std::string const words = "That folder is right, but AVP_OpenInteng.ini couldn't be written: " + why + (filesLeft ? "." : ". Nothing was written.");

			Say(words);

			if (!FilePicker_Say(words))
			{
				break;
			}

			continue;
		}

		Say("DataFolder=" + PanelPaint_SafeText(checked) + " written in AVP_OpenInteng.ini");
		*dataFolder = checked;
		FilePicker_StartAgain();   // the editor starts itself again, now finding the folder; it comes back here only when it could not
		Say("The folder is written, but the editor could not start itself again: start it again by hand");
		FilePicker_CloseScreen();
		return false;
	}

	Say("Not now");
	FilePicker_CloseScreen();
	return false;
}
