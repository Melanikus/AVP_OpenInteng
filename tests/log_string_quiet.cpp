// log_string_quiet.cpp: THE GAME'S LogString, QUIET, for the tests that compile a game file which logs (FileStream.cpp does, since its reader says why it refused a file) and need no log. Written 2026-12-18 for
// AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code". The game's own (avpx/engine/files/logString.cpp) writes the log file in the save folder and takes in a dozen more
// of the game's files; a test of the editor's reading of a picture or a shape needs none of that, only the call to have somewhere to go.

#include <string>

void LogString(const std::string &text)
{
	(void)text;
}
