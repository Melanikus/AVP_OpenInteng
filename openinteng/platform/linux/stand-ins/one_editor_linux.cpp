// one_editor_linux.cpp: one_editor.h on Linux (written 2026-12-19 for the Open Inteng Linux proof of concept). The Windows file keeps one editor at a time in each program folder with a named token that
// Windows gives back when the program ends. Here the same is done with a lock on a file (flock): the editor's own folder names the file in the temporary folder, the lock is held as long as the program
// runs, and the system lets it go when the program ends, a crash too. A second editor in the same folder finds the lock taken and is told so. This is a real guard, not a stand-in: when the lock
// can't be made for any other reason the answer is a refusal, never "taken".
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/file.h>
#include <unistd.h>

#include <string>
#include <windows.h>

#include "one_editor.h"

const wchar_t kOneEditorName[] = L"Local\\AVP_OpenInteng.OneEditor.";

const char *OneEditor_Words(OneEditorAnswer answer)
{
	switch (answer)
	{
		case OneEditorAnswer::Taken:
			return "this editor is the one running from this folder";
		case OneEditorAnswer::AnotherIsRunning:
			return "another AVP_OpenInteng is already running from this folder. Close it first, then open the level again.";
		case OneEditorAnswer::FolderNotNamed:
			return "the system couldn't give the full name of the program's own folder, so the editor can't tell whether another one is running from it";
		default:
			return "the system wouldn't make the lock that keeps two editors from running from the same folder";
	}
}

OneEditorAnswer OneEditor_Claim()
{
	static int held = -1;   // the lock's file, kept open until the program ends

	if (held >= 0)
	{
		return OneEditorAnswer::Taken;
	}

	char program[PATH_MAX];
	ssize_t const length = readlink("/proc/self/exe", program, sizeof(program) - 1);

	if (length <= 0)
	{
		return OneEditorAnswer::FolderNotNamed;
	}

	program[length] = 0;

	char *const slash = strrchr(program, '/');

	if (!slash)
	{
		return OneEditorAnswer::FolderNotNamed;
	}

	*slash = 0;

	// the lock's name: the folder's name with each / made a _ (the folders of two programs are two names)
	std::string name = "/tmp/avp-openinteng-one-editor";

	for (char const *c = program; *c; c++)
	{
		name += (*c == '/' || *c == '\\') ? '_' : *c;
	}

	name += ".lock";

	int const file = open(name.c_str(), O_RDWR | O_CREAT | O_CLOEXEC | O_NOFOLLOW, 0600);

	if (file < 0)
	{
		return OneEditorAnswer::WindowsWouldNotSay;
	}

	if (flock(file, LOCK_EX | LOCK_NB) != 0)
	{
		bool const taken = errno == EWOULDBLOCK;

		close(file);
		return taken ? OneEditorAnswer::AnotherIsRunning : OneEditorAnswer::WindowsWouldNotSay;
	}

	held = file;
	return OneEditorAnswer::Taken;
}
