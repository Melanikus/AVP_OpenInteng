// The test of what Shape Mode's leave lets go (modes/shape-mode/shape_mode.cpp ShapeMode_ScreenChanged). A piece's drag on the piece gizmo starts at a press and
// ends at its release or Escape; a screen changed while the button is down takes the release to another screen. The leave lets the shape held go, so it must let
// that drag go with it: else, back on Shape Mode with another shape and a piece selected, the first move of the pointer would carry on the old drag and write the
// old drag's start place into the new piece. Read from the source, as the leave needs the editor's whole screen to run. AVP_OpenInteng's own code: see
// License.txt, "AVP_OpenInteng's own code". The program gives back a non-zero result if any check failed.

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
	std::string const mode = ReadSourceFile("openinteng/modes/shape-mode/shape_mode.cpp");
	std::string::size_type const changed = mode.find("void ShapeMode_ScreenChanged(size_t was, size_t now, FlyCamera *camera)");
	std::string::size_type const leave = changed == std::string::npos ? std::string::npos : mode.find("else if (wasHere && !isHere)", changed);
	std::string::size_type const end = leave == std::string::npos ? std::string::npos : mode.find("\n\t}\n", leave);
	std::string const leaving = (leave != std::string::npos && end != std::string::npos) ? mode.substr(leave, end - leave) : std::string();

	Check(!leaving.empty(), "the leave of Shape Mode is found in its screen change");
	Check(leaving.find("held = Held();") != std::string::npos, "the leave lets the shape held go");
	Check(leaving.find("dragging = false;") != std::string::npos, "and the piece gizmo's drag with it, so no drag outlives the visit (SM-4)");

	printf(checksFailed ? "%d check(s) FAILED\n" : "all checks ok\n", checksFailed);
	return checksFailed ? 1 : 0;
}
