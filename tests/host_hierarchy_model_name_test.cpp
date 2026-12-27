// The test of the rule for a model's name in the Hierarchy view (openinteng/modes/hierarchy/hierarchy_model_name.h): the name the view hands the game's loader is, after the
// folders the view itself puts in front, a plain file name by the game's own rule (avpx engine/files/plain_file_name.h). Written 2026-12-26 for AVP_OpenInteng.
// AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code". No files, no editor.
//   (1) TAKEN: a model of the game's, the opened file, the editor's copy of a file opened from elsewhere, each also with a dot inside its name, with spaces, with 80 bytes
//   (2) REFUSED, each with words: no name, 81 bytes, a way to another folder (\ / .. :), a folder other than the one the copy is in, a wild card, a control character,
//       a name ending in a dot or a space, "." and "..", a device's name with and without an ending, the folders with nothing after them
//   (3) the plain part is where the rule says it starts
// RED FIRST: until 2026-12-26 the view refused every name with a dot in it ("hnpcmarine.v2"), so a file named so showed no model (the scene acceptance-hierarchy-model-name-dot).

#include <stdio.h>
#include <string.h>

#include <string>

#include "hierarchy_model_name.h"

static int checks = 0;
static int checksFailed = 0;

static void Check(bool good, std::string const &what)
{
	checks++;
	printf("  %s  %s\n", good ? "ok" : "FAILED", what.c_str());

	if (!good)
	{
		checksFailed++;
	}
}

static void Taken(char const *name)
{
	std::string const why = HierarchyModelName_Why(name);

	Check(why.empty(), std::string("taken: \"") + name + "\"" + (why.empty() ? "" : " (it says: " + why + ")"));
}

// Refused, and its words hold `words` (so each refusal is for the reason the row is about)
static void Refused(std::string const &name, char const *about, char const *words)
{
	std::string const why = HierarchyModelName_Why(name.c_str());

	Check(!why.empty() && why.find(words) != std::string::npos, std::string("refused: ") + about + " (it says: " + (why.empty() ? "nothing" : why) + ")");
}

int main()
{
	puts("a model's name in the Hierarchy view");

	// (1)
	Taken("hnpcmarine");
	Taken("pred ship fury");
	Taken("avp_rifs/Hangar");
	Taken("avp_rifs/OpenedByEditor/MyModel");
	Taken("avp_rifs/openedbyeditor/MyModel");
	Taken("hnpcmarine.v2");
	Taken("avp_rifs/OpenedByEditor/hnpcmarine.with-a-dot");
	Taken("avp_rifs/OpenedByEditor/a.b.c");
	Taken(std::string(80, 'm').c_str());

	// (2)
	Check(!HierarchyModelName_Why(nullptr).empty() && !HierarchyModelName_Why("").empty(), "refused: no name at all, and an empty one");
	Refused(std::string(81, 'm'), "a name of 81 bytes", "longer than 80");
	Refused("..\\..\\Windows\\x", "a way up and out by backslashes", "not a plain file name");
	Refused("../x", "a way up by a slash", "not a plain file name");
	Refused("sub/x", "a folder in front of a model of the game's", "not a plain file name");
	Refused("avp_rifs/Custom/x", "a folder other than the one the editor's copy is in", "not a plain file name");
	Refused("avp_rifs/OpenedByEditor/sub/x", "a folder under the copy's folder", "not a plain file name");
	Refused("avp_rifs/OpenedByEditor/..", "the folder above, after the copy's folder", "name of a folder");
	Refused("avp_rifs/..", "the folder above, after avp_rifs", "name of a folder");
	Refused("C:x", "a drive's letter", "not a plain file name");
	Refused("x:stream", "a hidden part of a file", "not a plain file name");
	Refused("a*b", "a wild card", "not a plain file name");
	Refused("a?b", "the other wild card", "not a plain file name");
	Refused(std::string("a\x01") + "b", "a control character", "control character");
	Refused("model.", "a name ending in a dot", "ends in a dot or a space");
	Refused("model ", "a name ending in a space", "ends in a dot or a space");
	Refused(".", "the folder itself", "name of a folder");
	Refused("nul", "a device's name", "name of a device");
	Refused("avp_rifs/OpenedByEditor/CON", "a device's name in the copy's folder", "name of a device");
	Refused("avp_rifs/OpenedByEditor/com1.v2", "a device's name with an ending", "name of a device");
	Refused("avp_rifs/", "avp_rifs with nothing after it", "it is empty");
	Refused("avp_rifs/OpenedByEditor/", "the copy's folder with nothing after it", "it is empty");

	// (3)
	Check(strcmp(HierarchyModelName_Plain("hnpcmarine.v2"), "hnpcmarine.v2") == 0, "the plain part of a model of the game's is the whole name");
	Check(strcmp(HierarchyModelName_Plain("avp_rifs/Hangar"), "Hangar") == 0, "of the opened file: what follows avp_rifs/");
	Check(strcmp(HierarchyModelName_Plain("avp_rifs/OpenedByEditor/a.b"), "a.b") == 0, "of the editor's copy: what follows its folder");
	Check(strcmp(HierarchyModelName_Plain("avp_rifs/OpenedByEditorX/a"), "OpenedByEditorX/a") == 0, "a folder whose name only starts like the copy's is not the copy's");
	Check(strcmp(HierarchyModelName_Plain("AVP_RIFS/x"), "AVP_RIFS/x") == 0, "avp_rifs/ is taken in the letters the editor writes it in, no others");

	printf(checksFailed ? "SOME CHECKS FAILED (%d of %d)\n" : "All checks passed (%d)\n", checksFailed ? checksFailed : checks, checks);
	return checksFailed ? 1 : 0;
}
