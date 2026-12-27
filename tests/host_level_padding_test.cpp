// The test of how the editor pairs a chunk whose size in the file is not the size the game's chunk library would write it as (openinteng/engine/files/level_file.cpp, Pair).
// Written 2026-12-26 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// THE RULE: the editor holds every level the game's loader takes. A chunk that holds only numbers is paired with its bytes when the library would write it at the file's size, or at
// a size that differs from it by PADDING alone: at most 4 bytes, and where the file is the longer one its extra bytes are zeros. (The library rounds a placed sound up to a multiple
// of 4 by adding a FULL 4 when it is one already, chunk_sound.hpp; another program's writer adds none there, and the game reads both.) A chunk nobody changed is still written back
// as the very bytes it was read from; a changed one is written by the library, at the library's size. Anything further apart is refused, and the words name the chunk, its place
// and the two sizes.
// HOW: levels made here in memory, with a placed sound (SOUNDOB2) named "ab" at each size, written to a folder of the test's own and opened through the game's real loader.

#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <string>
#include <vector>

#include "chunk.hpp"
#include "mishchnk.hpp"
#include "level_file.h"

typedef std::vector<char> Bytes;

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

// ---- Stand-ins for the parts of the game the chunk code calls (as tests/host_strategy_mode_has_test)
HANDLE avp_CreateFile(const char *name, DWORD access, DWORD share, LPSECURITY_ATTRIBUTES security, DWORD creation, DWORD flags, HANDLE model)
{
	if (!(access & (GENERIC_WRITE | GENERIC_ALL | FILE_WRITE_DATA | FILE_APPEND_DATA | DELETE)))
	{
		share |= FILE_SHARE_READ;
	}

	return CreateFileA(name, access, share, security, creation, flags, model);
}

DWORD avp_GetFileAttributes(const char *name)
{
	return GetFileAttributesA(name);
}

void avp_MessageBox(const char *message, int)
{
	printf("  the game's code says: %s\n", message ? message : "");
}

void avp_exit(int code)
{
	printf("  FAILED  the game's code stopped the program (code %d)\n", code);
	exit(code ? code : 1);
}

void LogErrorStringC(const char *words)
{
	printf("  the game's log: %s\n", words ? words : "");
}

void Sound_ForgetAddressesInside(const void *, size_t)
{
}

// ---- the levels
static void PutNumber(Bytes *out, int value)
{
	for (int i = 0; i < 4; i++)
	{
		out->push_back((char)((unsigned)value >> (8 * i)));
	}
}

static Bytes MakeChunk(char const *name, Bytes const &inside)
{
	Bytes chunk(name, name + 8);

	PutNumber(&chunk, (int)(12 + inside.size()));
	chunk.insert(chunk.end(), inside.begin(), inside.end());
	return chunk;
}

// A placed sound named "ab" with no wav name: its place (3 numbers), 7 numbers, the name and its zero, then `after`
static Bytes Sound(Bytes const &after)
{
	Bytes inside;

	for (int value : { 100, 200, 300, 5000, 10000, 127, 0, 0, 100, 0 })
	{
		PutNumber(&inside, value);
	}

	inside.push_back('a');
	inside.push_back('b');
	inside.push_back(0);
	inside.insert(inside.end(), after.begin(), after.end());
	return MakeChunk("SOUNDOB2", inside);
}

static Bytes Level(Bytes const &sound)
{
	return MakeChunk("REBINFF2", MakeChunk("REBENVDT", MakeChunk("SPECLOBJ", sound)));   // (the loader takes no level without its environment)
}

// The same level with a piece the game's loader LEAVES OUT as it reads it: a fragment type whose one piece gives a count of pieces no break can make (the loader makes it 0
// and says so in the level's log; avpx engine/files/chunk_fragments.cpp). The piece's name is "ab", then the count, a place and three spare numbers.
static Bytes LevelWithAPieceLeftOut(Bytes const &sound)
{
	Bytes piece = { 'a', 'b', 0, 0 };

	for (int value : { 2000000000, 0, 0, 0, 0, 0, 0 })
	{
		PutNumber(&piece, value);
	}

	Bytes inside = MakeChunk("SPECLOBJ", sound);
	Bytes const fragments = MakeChunk("FRAGTYPE", MakeChunk("FRGTYPSC", piece));

	inside.insert(inside.end(), fragments.begin(), fragments.end());
	return MakeChunk("REBINFF2", MakeChunk("REBENVDT", inside));
}

// Whether a level's bytes hold a placed sound (SOUNDOB2) of exactly this size
static bool HoldsASoundOf(Bytes const &level, int bytes)
{
	for (size_t at = 0; at + 12 <= level.size(); at++)
	{
		if (memcmp(level.data() + at, "SOUNDOB2", 8) == 0)
		{
			int size = 0;

			memcpy(&size, level.data() + at + 8, 4);
			return size == bytes;
		}
	}

	return false;
}

static std::string room;

static std::string Written(char const *name, Bytes const &level)
{
	std::string const path = room + "\\" + name;
	FILE *file = nullptr;

	if (fopen_s(&file, path.c_str(), "wb") == 0 && file)
	{
		fwrite(level.data(), 1, level.size(), file);
		fclose(file);
	}

	return path;
}

int main()
{
	setvbuf(stdout, NULL, _IONBF, 0);

	// its own folder, in the temp folder (never in the folder the test is run from, which is the source tree's)
	char temp[MAX_PATH] = "";

	if (GetTempPathA(sizeof(temp), temp) == 0 || temp[0] == 0)
	{
		printf("  FAILED  the temp folder could not be asked for\n");
		return 1;
	}

	room = std::string(temp) + "level_padding_test_" + std::to_string(GetCurrentProcessId());

	if (!CreateDirectoryA(room.c_str(), nullptr))
	{
		printf("  FAILED  the test couldn't make its folder\n");
		return 1;
	}

	Bytes const asAnotherWriter = Sound(Bytes(1, 0));        // 56 bytes: the name's zero and one more, a multiple of 4 already
	Bytes const asTheLibrary = Sound(Bytes(5, 0));           // 60 bytes: the library adds a full 4 there
	Bytes const fourZerosMore = Sound(Bytes(9, 0));          // 64 bytes
	Bytes fourOthersMore = Sound(Bytes(9, 0));               // 64 bytes, the last four not zeros
	Bytes const eightZerosMore = Sound(Bytes(13, 0));        // 68 bytes

	for (size_t i = fourOthersMore.size() - 4; i < fourOthersMore.size(); i++)
	{
		fourOthersMore[i] = 0x5a;
	}

	printf("1. the library's own size (the control)\n");
	{
		OpenLevelFile opened;
		Bytes built;
		LevelOpenResult const result = opened.Open(Written("library.rif", Level(asTheLibrary)).c_str());

		Check(asTheLibrary.size() == 60 && result == LevelOpenResult::Opened && opened.BuildLevel(built) && built == Level(asTheLibrary),
			"a placed sound of 60 bytes, as the library writes it, opens, and the level built is the file's own bytes");
	}

	printf("2. another writer's size: 4 bytes shorter than the library's\n");
	{
		OpenLevelFile opened;
		Bytes built;
		LevelOpenResult const result = opened.Open(Written("shorter.rif", Level(asAnotherWriter)).c_str());

		Check(asAnotherWriter.size() == 56 && result == LevelOpenResult::Opened, "a placed sound of 56 bytes, which the game reads, opens (" + std::to_string((int)result) + ")");
		Check(result == LevelOpenResult::Opened && opened.BuildLevel(built) && built == Level(asAnotherWriter), "with nothing changed the level built is the file's own bytes: the sound still 56");

		if (result == LevelOpenResult::Opened)
		{
			Chunk *const environment = opened.Level()->lookup_single_child("REBENVDT");
			Chunk *const specials = environment ? ((Chunk_With_Children *)environment)->lookup_single_child("SPECLOBJ") : nullptr;
			Chunk *const sound = specials ? ((Chunk_With_Children *)specials)->lookup_single_child("SOUNDOB2") : nullptr;
			Bytes changed;

			Check(sound && opened.MarkChanged(sound) && opened.BuildLevel(changed) && changed == Level(asTheLibrary),
				"marked changed, it is written by the library, at the library's 60 bytes, with every number and the name as they were");

			OpenLevelFile again;

			Check(!changed.empty() && again.Open(Written("shorter-changed.rif", changed).c_str()) == LevelOpenResult::Opened, "and that level opens again");
		}
	}

	printf("3. four zeros more than the library's size\n");
	{
		OpenLevelFile opened;
		Bytes built;
		LevelOpenResult const result = opened.Open(Written("longer.rif", Level(fourZerosMore)).c_str());

		Check(result == LevelOpenResult::Opened && opened.BuildLevel(built) && built == Level(fourZerosMore),
			"a placed sound of 64 bytes, its last four zeros, opens, and the level built is the file's own bytes (" + std::to_string((int)result) + ")");
	}

	printf("4. further apart than padding: refused, and the words name the chunk\n");
	{
		OpenLevelFile opened;
		LevelOpenResult const result = opened.Open(Written("others.rif", Level(fourOthersMore)).c_str());
		std::string const words = opened.WhyNotPaired();

		Check(result == LevelOpenResult::DoesntPair, "a placed sound of 64 bytes whose last four are not zeros is not paired (" + std::to_string((int)result) + ")");
		Check(words.find("SOUNDOB2") != std::string::npos && words.find("64") != std::string::npos && words.find("60") != std::string::npos,
			"and the words name the chunk and the two sizes (" + words + ")");
	}

	{
		OpenLevelFile opened;
		LevelOpenResult const result = opened.Open(Written("eight.rif", Level(eightZerosMore)).c_str());
		std::string const words = opened.WhyNotPaired();

		Check(result == LevelOpenResult::DoesntPair && words.find("SOUNDOB2") != std::string::npos,
			"a placed sound 8 bytes longer than the library's, all zeros, is not paired either: more than padding (" + std::to_string((int)result) + "; " + words + ")");
	}

	{
		OpenLevelFile opened;

		Check(opened.Open(Written("library-again.rif", Level(asTheLibrary)).c_str()) == LevelOpenResult::Opened && opened.WhyNotPaired().empty(), "a level that opens has no such words");
	}

	printf("5. a level the loader repaired keeps the strict rule\n");
	{
		// the control: the piece left out alone. Its chunk is the size the library writes, so the level pairs, and is held as its file is
		OpenLevelFile whole;
		Bytes builtWhole;
		LevelOpenResult const control = whole.Open(Written("leftout-library.rif", LevelWithAPieceLeftOut(asTheLibrary)).c_str());

		Check(control == LevelOpenResult::Opened && whole.BuildLevel(builtWhole) && builtWhole == LevelWithAPieceLeftOut(asTheLibrary),
			"the control: a level with a piece the loader leaves out, its sound the library's 60 bytes, opens as its file is (" + std::to_string((int)control) + ")");

		// the same with the sound 4 bytes short: across padding it would pair, but in a level the loader repaired a chunk that is short may be one the loader read short
		// and made numbers up for, so the strict rule stays: it does not pair, and the level is held as the game made it (the sound the library's 60 bytes)
		OpenLevelFile opened;
		Bytes built;
		LevelOpenResult const result = opened.Open(Written("leftout-shorter.rif", LevelWithAPieceLeftOut(asAnotherWriter)).c_str());

		Check(result == LevelOpenResult::Opened && opened.RepairedAtOpen() > 0,
			"with the sound 4 bytes short the level is held as the game made it, not paired across padding (" + std::to_string((int)result) + ", repaired " +
			std::to_string((unsigned long long)opened.RepairedAtOpen()) + ")");
		Check(result == LevelOpenResult::Opened && opened.BuildLevel(built) && HoldsASoundOf(built, 60) && !HoldsASoundOf(built, 56),
			"and the level it holds has the sound as the library writes it, 60 bytes, not the file's 56");
	}

	printf("6. the name said of a chunk that does not pair is made safe\n");
	{
		char const odd[8] = { 'S', 'O', 0x01, 'N', (char)0xff, '_', '9', ' ' };
		char const cut[8] = { 'A', 'b', 0, 'C', 'D', 'E', 'F', 'G' };

		Check(LevelFile_ChunkNameForWords(odd, 8) == "SO?N?_9?", "a name with bytes that are not letters, digits or '_' shows a '?' for each (" + LevelFile_ChunkNameForWords(odd, 8) + ")");
		Check(LevelFile_ChunkNameForWords(cut, 8) == "Ab", "a name stops at its zero (" + LevelFile_ChunkNameForWords(cut, 8) + ")");
		Check(LevelFile_ChunkNameForWords(odd, 3) == "SO?" && LevelFile_ChunkNameForWords(odd, 0).empty() && LevelFile_ChunkNameForWords(nullptr, 8).empty(),
			"only the bytes that are there are read: 3 of them, none, and no bytes at all");
	}

	// the test's own folder and files
	for (char const *name : { "library.rif", "shorter.rif", "shorter-changed.rif", "longer.rif", "others.rif", "eight.rif", "library-again.rif", "leftout-library.rif", "leftout-shorter.rif" })
	{
		DeleteFileA((room + "\\" + name).c_str());
	}

	RemoveDirectoryA(room.c_str());
	printf("%d checks, %d failed\n", checks, checksFailed);
	return checksFailed ? 1 : 0;
}
