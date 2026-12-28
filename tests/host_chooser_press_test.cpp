// The test of a press in the view while the Shape Chooser is up (engine/core/editor_main.cpp, the left press's chain). inteng's chooser reads no mouse word: a press
// there does nothing. Ours sent the first left press in the view down the common chain to a pick, whose result went to the selection, though the chooser had let the
// selection go and nothing of the level is drawn. The chooser has the press outside the panels and does nothing with it, as with its keys. Read from the source, as the
// press needs the editor's whole window to run; the run that counts the picks waits for the screen. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own
// code". The program gives back a non-zero result if any check failed.

#include <stdio.h>

#include <fstream>
#include <sstream>
#include <string>

static int checksFailed = 0;

static void Check(bool good, std::string const &what)
{
	printf("  %s  %s\n", good ? "ok" : "FAILED", what.c_str());
	checksFailed += good ? 0 : 1;
}

// One of the editor's source files as text, found from this file's own place, with Windows line ends made plain. A file that can't be read is empty, and the checks on it fail
static std::string ReadSourceFile(char const *name)
{
	std::string const path = __FILE__;
	std::string::size_type const tests = path.rfind("tests");
	std::string plain;

	if (tests != std::string::npos)
	{
		std::ifstream file((path.substr(0, tests) + name).c_str(), std::ios::binary);
		std::stringstream all;
		all << file.rdbuf();

		for (char const letter : all.str())
		{
			if (letter != '\r')
			{
				plain += letter;
			}
		}
	}

	return plain;
}

int main()
{
	std::string const editor = ReadSourceFile("openinteng/engine/core/editor_main.cpp");
	// (the editor window's own procedure, its body: another window's procedure earlier in the file has a left press of its own)
	std::string::size_type const body = editor.find("static LRESULT EditorWindowProcAsItWas(HWND window, UINT message, WPARAM wParam, LPARAM lParam)\n{");
	std::string::size_type const press = body == std::string::npos ? std::string::npos : editor.find("\t\tcase kMsgLeftDown:", body);
	std::string::size_type const gate = press == std::string::npos ? std::string::npos : editor.find("if (answer == ui::MenuAnswer::Nothing && chooserActive && !OnAPanel(at.x, at.y))", press);
	std::string::size_type const pick = press == std::string::npos ? std::string::npos : editor.find("pickAsked = true;", press);

	Check(press != std::string::npos && pick != std::string::npos, "the left press's chain and its pick are found");
	Check(gate != std::string::npos && gate < pick, "while the Shape Chooser is up, a press outside the panels is stopped before the chain reaches the pick (SC-F2)");
	Check(gate != std::string::npos && editor.find("return 0;", gate) < editor.find("\n\t\t\t}\n", gate), "and it does nothing with the press");

	printf(checksFailed ? "%d check(s) FAILED\n" : "all checks ok\n", checksFailed);
	return checksFailed ? 1 : 0;
}
