// nobody_watching_linux.cpp: nobody_watching.h on Linux (written 2026-12-19 for the Open Inteng Linux proof of concept). The Windows file (openinteng/engine/harness/nobody_watching.cpp) sets a hook that stops every dialog
// before it is made, so a test run with nobody at the screen never waits for a click. On Linux the editor makes no Windows dialog (its own message boxes go to the game's message-box stand-in, which only
// writes the words), so there is nothing to stop: the flag is kept and nothing is counted. A real Linux side must refuse a dialog that would wait for a click when the flag is set.
#include "nobody_watching.h"

static bool nobodyWatching = false;

void NobodyWatching_Set()
{
	nobodyWatching = true;
}

bool NobodyWatching()
{
	return nobodyWatching;
}

int NobodyWatching_DialogsRefused()
{
	return 0;
}

const char *NobodyWatching_LastDialogTitle()
{
	return "";
}
