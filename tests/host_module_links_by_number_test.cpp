// host_module_links_by_number_test: the links of a module are written to the module the key names, by its own number, when two modules share a name
// (openinteng/modes/object-placement/object_edit.h SetModuleLinks and SetModuleLinksMany). Written 2026-12-26 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt,
// "AVP_OpenInteng's own code".
//
// The level is made here (no file the game comes with is used): an environment, a shape with no points, and three modules, the first two named alike (so one ID), each with
// the module data chunk, numbered 1, 2 and 3 in their headers. Each module of the pair is named by its editor key (object_key.h). The program gives back a non-zero result if
// any check failed.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <string>
#include <vector>

#include <windows.h>

#include "chunk.hpp"
#include "chunk_object.hpp"
#include "mishchnk.hpp"

#include "level_chunks.h"
#include "level_file.h"
#include "object_edit.h"
#include "object_key.h"

static int checks = 0, failures = 0;

static void Check(bool good, std::string const &what)
{
	printf("  %s  %s\n", good ? "ok" : "FAILED", what.c_str());
	checks++;
	failures += good ? 0 : 1;
}

HANDLE avp_CreateFile(const char *name, DWORD access, DWORD share, LPSECURITY_ATTRIBUTES security, DWORD creation, DWORD flags, HANDLE model)
{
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

void LogErrorStringC(const char *)
{
}

void Sound_ForgetAddressesInside(const void *, size_t)
{
}

// ---- A level made here: every chunk is an 8-byte name, a 4-byte size (lowest byte first) that counts these 12 bytes too, then what it holds

typedef std::vector<char> Bytes;

static void PutNumber(Bytes &out, int value)
{
	char four[4];

	memcpy(four, &value, sizeof(four));
	out.insert(out.end(), four, four + 4);
}

static Bytes MakeChunk(const char *name, Bytes const &inside)
{
	Bytes out(name, name + 8);

	PutNumber(out, (int)(12 + inside.size()));
	out.insert(out.end(), inside.begin(), inside.end());
	return out;
}

static Bytes Join(Bytes const &a, Bytes const &b)
{
	Bytes out = a;

	out.insert(out.end(), b.begin(), b.end());
	return out;
}

static Bytes NameBytes(const char *name)
{
	Bytes out(name, name + strlen(name) + 1);

	while (out.size() % 4 != 0)
	{
		out.push_back(0);
	}

	return out;
}

// A module: its header (flags 0x200, the number at +48, the name after the 60 fixed bytes) and its module data chunk, empty
static Bytes ModuleBytes(const char *name, int number)
{
	Bytes header;

	PutNumber(header, 0x200);
	header.resize(48, 0);
	PutNumber(header, number);
	header.resize(60, 0);

	Bytes const words = NameBytes(name);

	header.insert(header.end(), words.begin(), words.end());
	return MakeChunk("RBOBJECT", Join(MakeChunk("OBJHEAD1", header), MakeChunk("MODULEDT", Bytes())));
}

static Bytes MadeLevel()
{
	Bytes inside = Join(MakeChunk("REBENVDT", MakeChunk("RIFFNAME", NameBytes("linksnum"))), MakeChunk("REBSHAPE", MakeChunk("SHPHEAD1", Bytes(68, 0))));

	inside = Join(inside, ModuleBytes("Room", 1));
	inside = Join(inside, ModuleBytes("Room", 2));
	inside = Join(inside, ModuleBytes("Hall", 3));
	return MakeChunk("REBINFF2", inside);
}

// A level whose two objects have one identity (the same number, kind and name): a key that names that identity names two objects
static Bytes MadeLevelWithTwins()
{
	Bytes inside = Join(MakeChunk("REBENVDT", MakeChunk("RIFFNAME", NameBytes("linkstwin"))), MakeChunk("REBSHAPE", MakeChunk("SHPHEAD1", Bytes(68, 0))));

	inside = Join(inside, ModuleBytes("Room", 1));
	inside = Join(inside, ModuleBytes("Room", 1));
	inside = Join(inside, ModuleBytes("Hall", 3));
	return MakeChunk("REBINFF2", inside);
}

static bool Items(OpenLevelFile &file, int32_t number, std::vector<host::LinkItem> *items)
{
	return host::ReadModuleLinks(file.Level(), number, items);
}

int main()
{
	puts("a level made here: two modules named alike, and one other");

	char const *const folder = "host_module_links_by_number_test_files";
	std::string const path = std::string(folder) + "\\made.rif";

	CreateDirectoryA(folder, nullptr);

	Bytes const bytes = MadeLevel();
	HANDLE const made = CreateFileA(path.c_str(), GENERIC_WRITE, 0, 0, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, 0);
	DWORD written = 0;

	if (made == INVALID_HANDLE_VALUE || !WriteFile(made, bytes.data(), (DWORD)bytes.size(), &written, 0) || written != bytes.size())
	{
		Check(false, "the made level is written");
		printf("%d checks, %d failed\n", checks, failures);
		return 1;
	}

	CloseHandle(made);

	OpenLevelFile f;

	if (f.Open(path.c_str()) != LevelOpenResult::Opened)
	{
		Check(false, "the made level opens through the game's loader");
		printf("%d checks, %d failed\n", checks, failures);
		return 1;
	}

	List<Object_Chunk *> objects;
	std::vector<Object_Chunk *> rooms;

	f.Level()->list_objects(&objects);

	for (LIF<Object_Chunk *> each(&objects); !each.done(); each.next())
	{
		if (each() && strcmp(each()->object_data.o_name, "Room") == 0)
		{
			rooms.push_back(each());
		}
	}

	Check(rooms.size() == 2, "the two modules named alike are in the made level");

	if (rooms.size() != 2)
	{
		printf("%d checks, %d failed\n", checks, failures);
		return 1;
	}

	uint8_t first[host::kObjectKeyBytes], second[host::kObjectKeyBytes];

	Check(host::ObjectKey_Of(f.Level(), rooms[0], first) && host::ObjectKey_Of(f.Level(), rooms[1], second) && memcmp(first, second, sizeof(first)) != 0 &&
		host::ObjectKey_IsEditorKey(first) && host::ObjectKey_IsEditorKey(second), "each of the pair has an editor key of its own");

	int32_t const firstNumber = rooms[0]->object_data.index_num, secondNumber = rooms[1]->object_data.index_num;

	Check(firstNumber != secondNumber, "and its own number in the file");

	std::vector<host::LinkItem> before;

	Check(!Items(f, firstNumber, &before) && !Items(f, secondNumber, &before), "neither has links yet");

	// the second of the pair gets two links, by the many-write
	host::ModuleLinkItem const items[2] = { { 3, 0, 0, 0 }, { 1, 1, 0, 0 } };
	host::ModuleLinksFor edit;

	memcpy(edit.id, second, sizeof(edit.id));
	edit.items.assign(items, items + 1);

	std::vector<bool> done;
	host::ObjectEditResult const manyResult = host::SetModuleLinksMany(&f, std::vector<host::ModuleLinksFor>{ edit }, &done);

	Check(manyResult == host::ObjectEditResult::Done && done.size() == 1 && done[0], "the second's links are written (many): " + std::to_string((int)manyResult) + " " + std::to_string(done.size()));

	// the level's objects are loaded again by the write: find them again
	objects = List<Object_Chunk *>();
	f.Level()->list_objects(&objects);

	int32_t firstAfter = -1, secondAfter = -1, seen = 0;

	for (LIF<Object_Chunk *> each(&objects); !each.done(); each.next())
	{
		if (each() && strcmp(each()->object_data.o_name, "Room") == 0)
		{
			(seen++ == 0 ? firstAfter : secondAfter) = each()->object_data.index_num;
		}
	}

	std::vector<host::LinkItem> firstLinks, secondLinks;
	bool const firstHas = Items(f, firstAfter, &firstLinks), secondHas = Items(f, secondAfter, &secondLinks);

	Check(secondHas && secondLinks.size() == 1, "read back: the second holds its link");
	Check(!firstHas, "and the first is untouched: no links");

	// and the same for one module, by SetModuleLinks, with the first of the pair
	Check(host::SetModuleLinks(&f, first, items, 1) == host::ObjectEditResult::Done, "the first's link is written (one)");

	std::vector<host::LinkItem> firstNow, secondNow;
	bool const firstHasNow = Items(f, firstAfter, &firstNow), secondHasNow = Items(f, secondAfter, &secondNow);

	Check(firstHasNow && firstNow.size() == 1, "read back: the first holds its one link");
	Check(secondHasNow && secondNow.size() == 1, "and the second still holds its link");

	// an editor key that matches TWO objects of one identity: nothing is written, by either write
	std::string const twinPath = std::string(folder) + "\\twins.rif";
	Bytes const twinBytes = MadeLevelWithTwins();
	HANDLE const twinMade = CreateFileA(twinPath.c_str(), GENERIC_WRITE, 0, 0, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, 0);

	written = 0;

	if (twinMade == INVALID_HANDLE_VALUE || !WriteFile(twinMade, twinBytes.data(), (DWORD)twinBytes.size(), &written, 0) || written != twinBytes.size())
	{
		Check(false, "the level with twins is written");
		printf("%d checks, %d failed\n", checks, failures);
		return 1;
	}

	CloseHandle(twinMade);

	OpenLevelFile twins;

	if (twins.Open(twinPath.c_str()) != LevelOpenResult::Opened)
	{
		Check(false, "the level with twins opens through the game's loader");
		printf("%d checks, %d failed\n", checks, failures);
		return 1;
	}

	List<Object_Chunk *> twinObjects;
	std::vector<Object_Chunk *> twinRooms;

	twins.Level()->list_objects(&twinObjects);

	for (LIF<Object_Chunk *> each(&twinObjects); !each.done(); each.next())
	{
		if (each() && strcmp(each()->object_data.o_name, "Room") == 0)
		{
			twinRooms.push_back(each());
		}
	}

	Check(twinRooms.size() == 2, "the two twins are in the level");

	if (twinRooms.size() == 2)
	{
		uint8_t twinKey[host::kObjectKeyBytes], otherKey[host::kObjectKeyBytes];

		Check(host::ObjectKey_Of(twins.Level(), twinRooms[0], twinKey) && host::ObjectKey_Of(twins.Level(), twinRooms[1], otherKey) && memcmp(twinKey, otherKey, sizeof(twinKey)) == 0,
			"the twins have one key");

		LevelIdentity const before = twins.Identity();   // the level as it is before the two writes: the same open and swap, and the same count of changes, after them
		unsigned const changes = twins.Changes();
		host::ObjectEditResult const one = host::SetModuleLinks(&twins, twinKey, items, 1);

		Check(one != host::ObjectEditResult::Done, "one write by the twins' key is refused: " + std::to_string((int)one));

		host::ModuleLinksFor twinEdit;

		memcpy(twinEdit.id, twinKey, sizeof(twinEdit.id));
		twinEdit.items.assign(items, items + 1);

		std::vector<bool> twinDone;
		host::ObjectEditResult const many = host::SetModuleLinksMany(&twins, std::vector<host::ModuleLinksFor>{ twinEdit }, &twinDone);

		Check(many != host::ObjectEditResult::Done || (twinDone.size() == 1 && !twinDone[0]), "the many-write by the twins' key writes nothing: " + std::to_string((int)many));
		Check(SameLevel(before, twins.Identity()) && twins.Changes() == changes, "the level was not changed");

		std::vector<host::LinkItem> any;

		Check(!Items(twins, twinRooms[0]->object_data.index_num, &any) && !Items(twins, twinRooms[1]->object_data.index_num, &any), "neither twin holds links");
	}

	printf("%d checks, %d failed\n", checks, failures);
	return failures == 0 ? 0 : 1;
}
