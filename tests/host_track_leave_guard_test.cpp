// The test for Track Editing's LEAVE (TE-F6): a track edited is WRITTEN BEFORE THE SCREEN CHANGES, and a refused write changes nothing. Every way off Track Editing for another screen runs
// TrackEditLeftByOtherWay (Stop Track Edit's own command 0x51c), and the unit's contract (track_editor.cpp LetTheTrackGo) is that when the game's loader refuses the write the editing goes on and
// the track in memory is kept. So the screen change asks for the write FIRST, before barScreen takes the new screen and before any mode's leave or start hook runs, and gives the change up when it
// answers false; and TrackEditLeftByOtherWay never sets the state to Off but on the unit's own Off (it used to, whatever the command answered, and every edit since Edit Track was lost).
// HOW: ChangeTheScreen is the editor's own code and takes the whole program with it, which no unit test links. So, as host_autolink_level_guard_test does for the AutoLink run, this reads the
// source: the order of the calls in ChangeTheScreen, and what TrackEditLeftByOtherWay may set. Written 2026-12-27 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt,
// "AVP_OpenInteng's own code".

#include <stdio.h>

#include <string>

static int checksFailed = 0;

static void Check(bool good, std::string const &what)
{
	printf("  %s  %s\n", good ? "ok" : "FAILED", what.c_str());

	if (!good)
	{
		checksFailed++;
	}
}

static std::string FileText(char const *path)
{
	std::string text;
	FILE *file = nullptr;

	if (fopen_s(&file, path, "rb") != 0 || !file)
	{
		return text;
	}

	char block[4096];
	size_t got = 0;

	while ((got = fread(block, 1, sizeof(block), file)) > 0 && text.size() < (8u << 20))
	{
		text.append(block, got);
	}

	fclose(file);
	return text;
}

// The text from `from` to the next line that is exactly "}" (the end of a function at the left margin), or "" when either is missing
static std::string Body(std::string const &text, std::string const &from)
{
	size_t const start = text.find(from);

	if (start == std::string::npos)
	{
		return std::string();
	}

	size_t const end = text.find("\n}\n", start);

	return end == std::string::npos ? std::string() : text.substr(start, end - start);
}

static size_t Count(std::string const &text, std::string const &words)
{
	size_t count = 0;

	for (size_t at = text.find(words); at != std::string::npos; at = text.find(words, at + words.size()))
	{
		count++;
	}

	return count;
}

int main()
{
	std::string const editor = FileText("openinteng/engine/core/editor_main.cpp");
	std::string const screen = FileText("openinteng/modes/track-editing/track_edit_screen.cpp");

	Check(!editor.empty() && !screen.empty(), "editor_main.cpp and track_edit_screen.cpp are read (" + std::to_string(editor.size()) + " and " + std::to_string(screen.size()) + " bytes)");

	// the screen change
	std::string const change = Body(editor, "static void ChangeTheScreen(EditorHostState &host, bool atStart)\n{\n");
	size_t const askAt = change.find("if (!TrackEditLeftByOtherWay())");
	size_t const takeAt = change.find("barScreen = host.screen;");
	size_t const textureAt = change.find("LeaveTextureMap();");

	Check(!change.empty(), "ChangeTheScreen is found");
	Check(askAt != std::string::npos && takeAt != std::string::npos && askAt < takeAt, "the write is asked for (TrackEditLeftByOtherWay) before barScreen takes the new screen");
	Check(askAt != std::string::npos && textureAt != std::string::npos && askAt < textureAt, "and before Texture Map's leave, so no mode's leave has run when a write is refused");
	Check(askAt != std::string::npos && change.find("host.screen = barScreen;", askAt) != std::string::npos && change.find("host.screen = barScreen;", askAt) < takeAt, "a refusal gives the screen change up (host.screen is barScreen again) before anything changed");
	Check(Count(change, "TrackEditLeftByOtherWay()") == 1, "and it is the only call: no second way to leave the track after the screen changed");

	// the function
	std::string const left = Body(screen, "bool TrackEditLeftByOtherWay()\n{\n");

	Check(!left.empty(), "TrackEditLeftByOtherWay is found and gives back whether the track was let go");
	Check(!left.empty() && left.find("state = host::TrackState::Off") == std::string::npos, "it sets the state to Off nowhere: the state is Off only when the unit's own command made it Off");
	Check(left.find("return false;") != std::string::npos && left.find("return true;") != std::string::npos, "and answers false for a refused write and true for a track let go");

	// the pivot point's own edit is ended by its own item (0x51e) first; when that is refused the state is still the pivot edit and the leave is refused with that item's words, before 0x51c is asked
	// (0x51c is not on the pivot edit's page: asking it would answer "not on this page" in place of the reason)
	size_t const pivotItemAt = left.find("0x51e");
	size_t const stopAt = pivotItemAt == std::string::npos ? std::string::npos : left.find("0x51c", pivotItemAt);
	size_t const stillPivotAt = pivotItemAt == std::string::npos ? std::string::npos : left.find("TrackState::PivotEdit", pivotItemAt);
	size_t const refuseAt = pivotItemAt == std::string::npos ? std::string::npos : left.find("return false;", pivotItemAt);

	Check(pivotItemAt != std::string::npos && stopAt != std::string::npos && stillPivotAt != std::string::npos && refuseAt != std::string::npos && stillPivotAt < refuseAt && refuseAt < stopAt,
		"a pivot edit that 0x51e could not end is still the pivot edit: the leave answers false before 0x51c is asked");
	Check(left.find("pivotWritten") != std::string::npos && left.find("LoadTheObjectListAgain();") != std::string::npos, "and what the pivot's write changed in the level is kept for the list's reload, as the track's own write is");

	// the play's flying copy in the view ends (TrackStopPlaying) BEFORE the list is read again and the selection shown, on the path that ends the editing: a reload first would show the selection with the play still flying
	size_t const lastStopAt = left.rfind("TrackStopPlaying();");
	size_t const lastReloadAt = left.rfind("LoadTheObjectListAgain();");

	Check(lastStopAt != std::string::npos && lastReloadAt != std::string::npos && lastStopAt < lastReloadAt, "on the path that returns true the play is stopped (TrackStopPlaying) before the list is read again");

	printf("%s: %d failed\n", checksFailed ? "FAILED" : "ok", checksFailed);
	return checksFailed ? 1 : 0;
}
