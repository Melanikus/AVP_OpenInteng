// The test of Sky Map's draft and the level it is for (openinteng/modes/sky-map/star_draft.h). Written 2026-12-26 for AVP_OpenInteng.
// AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// WHAT IT TESTS, on level files it makes itself (no file the game comes with is used):
// - a draft is given back for the level it was made on, and for no other;
// - the level it was made on is ONE OPEN of a level: when the SAME file object is closed and another level opened into it, the draft made on the
//   first is not given back for the second. The file object is the same one, so its address is the same by construction: a draft known by the address
//   of its file object would be shown on the second level, and written into it with the first planet;
// - the same when the first file itself is opened again (it may have changed on the disk in between);
// - a level swapped in memory (an edit) is still the open the draft was made on: Sky Map's own mode changes swap the level, and the draft lives through them;
// - with no level open there is no draft to give;
// - a draft let go because its level has gone is told, once, with the draft it was (the star editor then says so on the status line).
// HOW: the game's real chunk library and loader are built in (the .args lists them); the test's files go in a folder named by its process number, removed at the end.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <string>
#include <vector>

#include <windows.h>

#include "level_file.h"
#include "star_draft.h"

// the game's file and message hooks: a level is only ever read here
HANDLE avp_CreateFile(const char *name, DWORD access, DWORD share, LPSECURITY_ATTRIBUTES security, DWORD creation, DWORD flags, HANDLE model)
{
	if (access != GENERIC_READ || creation != OPEN_EXISTING)
	{
		return INVALID_HANDLE_VALUE;
	}

	return CreateFileA(name, access, share, security, creation, flags, model);
}

DWORD avp_GetFileAttributes(const char *name)
{
	return GetFileAttributesA(name);
}

void avp_MessageBox(const char *, int)
{
}

void avp_exit(int code)
{
	exit(code);
}

void LogErrorStringC(const char *)
{
}

void Sound_ForgetAddressesInside(const void *, size_t)
{
}

static int checks = 0, checksFailed = 0;

static void Check(bool good, std::string const &what)
{
	checks++;
	printf("  %s  %s\n", good ? "ok" : "FAILED", what.c_str());

	if (!good)
	{
		checksFailed++;
	}
}

typedef std::vector<char> Bytes;

// A chunk: the 8 bytes of its name, its size counting this 12-byte heading, then what it holds
static Bytes MakeChunk(const char *name, Bytes const &inside)
{
	Bytes out(name, name + 8);
	int const size = (int)(12 + inside.size());
	char four[4];

	memcpy(four, &size, sizeof(four));
	out.insert(out.end(), four, four + 4);
	out.insert(out.end(), inside.begin(), inside.end());
	return out;
}

// A whole level: its heading, one chunk of a kind the game doesn't know holding these letters, and the level environment every level holds
static Bytes Level(const char *letters)
{
	Bytes const plain = MakeChunk("ZZPLAINZ", Bytes(letters, letters + 4));
	Bytes const environment = MakeChunk("REBENVDT", Bytes());
	Bytes inside(plain);

	inside.insert(inside.end(), environment.begin(), environment.end());
	return MakeChunk("REBINFF2", inside);
}

static bool Write(std::string const &path, Bytes const &bytes)
{
	FILE *const file = fopen(path.c_str(), "wb");

	if (!file)
	{
		return false;
	}

	bool const wrote = fwrite(bytes.data(), 1, bytes.size(), file) == bytes.size();
	return fclose(file) == 0 && wrote;
}

// A system of this many bodies: only the count is read here
static StarSystem::System SystemOf(int bodies)
{
	StarSystem::System system = {};

	system.count = bodies;
	return system;
}

int main()
{
	std::string const folder = "host_star_draft_test_" + std::to_string((unsigned long)GetCurrentProcessId());
	std::string const first = folder + "\\first.rif", second = folder + "\\second.rif";

	if (!CreateDirectoryA(folder.c_str(), 0) || !Write(first, Level("abcd")) || !Write(second, Level("wxyz")))
	{
		printf("  FAILED  the test couldn't make its folder and files\n");
		return 1;
	}

	{
		OpenLevelFile file;
		host::StarDraft draft;

		Check(draft.For(&file) == nullptr, "nothing made: no draft");
		Check(file.Open(first.c_str()) == LevelOpenResult::Opened, "the first level opens");
		draft.Set(SystemOf(2), &file);

		StarSystem::System const *const held = draft.For(&file);
		Check(held && held->count == 2, "a draft of two bodies made on it is the draft for it");

		// an edit swaps the level in memory: the same open, and the draft is still its
		Check(file.ReplaceLevel(Level("efgh")) == LevelOpenResult::Opened, "a level is swapped in, as an edit does");
		Check(draft.For(&file) != nullptr && draft.For(&file)->count == 2, "the draft lives through a swap of its own level");

		// ANOTHER LEVEL INTO THE SAME FILE OBJECT: the address is the same, the level is not
		Check(file.Open(second.c_str()) == LevelOpenResult::Opened, "a second level opens into the same file object");
		Check(draft.For(&file) == nullptr, "the draft made on the first level is NOT the draft for the second (it would be shown on it, and written into it)");

		StarSystem::System gone = {};
		Check(draft.TakeLetGo(&gone) && gone.count == 2, "it was let go, and that is told with the draft it was");
		Check(!draft.TakeLetGo(&gone) && draft.For(&file) == nullptr, "told once; and it stays gone");

		// the first file opened again is another open too
		draft.Set(SystemOf(3), &file);
		Check(draft.For(&file) != nullptr && draft.For(&file)->count == 3, "a draft made on the second level is its draft");
		Check(file.Open(first.c_str()) == LevelOpenResult::Opened, "the first file is opened again into the same file object");
		Check(draft.For(&file) == nullptr, "and the second level's draft is not the draft for it");
		Check(draft.TakeLetGo(&gone) && gone.count == 3, "it was let go too, and told");

		// let go
		draft.Set(SystemOf(1), &file);
		draft.Clear();
		Check(draft.For(&file) == nullptr, "a draft let go is no draft");

		// no level
		draft.Set(SystemOf(1), &file);
		Check(file.Open((folder + "\\not-there.rif").c_str()) == LevelOpenResult::CantRead && file.Level() == 0, "an open that is refused leaves no level held");
		Check(draft.For(&file) == nullptr && draft.For(nullptr) == nullptr, "with no level held, or no file at all, there is no draft to give");
		Check(!draft.TakeLetGo(nullptr), "and it was not let go for that: only another level open lets a draft go");

		// made with no level open: the draft while none is, let go by the first level opened
		host::StarDraft alone;
		alone.Set(SystemOf(4), nullptr);
		Check(alone.For(nullptr) != nullptr && alone.For(nullptr)->count == 4 && alone.For(&file) != nullptr, "a draft made with no level open is the draft while none is");
		Check(file.Open(second.c_str()) == LevelOpenResult::Opened && alone.For(&file) == nullptr && alone.TakeLetGo(&gone) && gone.count == 4,
			"and the first level opened lets it go");
	}

	DeleteFileA(first.c_str());
	DeleteFileA(second.c_str());
	RemoveDirectoryA(folder.c_str());

	printf("%d checks, %d failed\n", checks, checksFailed);
	printf("%s\n", checksFailed ? "SOME CHECKS FAILED" : "All checks passed");
	return checksFailed ? 1 : 0;
}
