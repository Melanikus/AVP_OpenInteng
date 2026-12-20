// The test for openinteng/engine/level/object_key: an object's key (its ID, or the editor's own key when its ID is 0 or another object's too) and the
// resolver that turns a key back into its object, in levels made in memory. Written 2026-12-14 for the AvP port. AVP_OpenInteng's own code:
// see License.txt, "AVP_OpenInteng's own code".
//
// It reads no file. Its levels are made with the game's own chunk library, as tests/host_strategy_lookup_test.cpp makes them: an environment
// (REBENVDT) holding the level's name (RIFFNAME), from which and an object's own name the library makes the object's ID (chunk_object.cpp,
// Object_Chunk::CalculateID), and objects made by the game's real constructor from a header's bytes (OBJHEAD1: the flags at +0, the object's
// number at +48, its name from +60). A level with no environment gives every object the ID 0, as a community map with no RIFFNAME does.
//
// What it holds the keys to:
//   - A KEY NEVER NAMES ANOTHER OBJECT. After an object before it is taken out (the list shifts), a key still finds its own object, the same
//     number and name, or it refuses; it never finds another one. The same when a second object of that number, kind and name comes, when
//     the object is renamed, and when the keys are let go of.
//   - AN EDITOR KEY IS NEVER AN ID THE GAME MAKES: its eighth byte is set, which no ID has. (That no writer puts one into a file is held by
//     host_strategy_views_test and host_field_edit_test.)
// The program gives back a non-zero result if any check failed. Each check's words say what it proves.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <memory>
#include <string>
#include <vector>

#include "chunk.hpp"
#include "chunk_type.hpp"
#include "chunk_object.hpp"
#include "mishchnk.hpp"
#include "environment_chunk.hpp"

#include "object_key.h"

// ---- Stand-ins for the parts of the game the chunk code calls (the same as tests/host_strategy_lookup_test.cpp)

HANDLE avp_CreateFile(const char *, DWORD, DWORD, LPSECURITY_ATTRIBUTES, DWORD, DWORD, HANDLE)
{
	return INVALID_HANDLE_VALUE;
}

DWORD avp_GetFileAttributes(const char *)
{
	return INVALID_FILE_ATTRIBUTES;
}

void avp_MessageBox(const char *message, int)
{
	puts(message);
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

// ---- The checks

static int checksFailed = 0;

static void Check(bool good, std::string const &what)
{
	printf("  %s  %s\n", good ? "ok" : "FAILED", what.c_str());

	if (!good)
	{
		checksFailed++;
	}
}

// ---- Making chunks as the level file holds them: an 8-byte name, a 4-byte size that counts these 12 bytes too, then what it holds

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

// A name, its zero, and zeros after it up to a multiple of 4, as the game writes names
static Bytes NameBytes(const char *name)
{
	Bytes out(name, name + strlen(name) + 1);

	while (out.size() % 4 != 0)
	{
		out.push_back(0);
	}

	return out;
}

// An OBJHEAD1 chunk's payload: 60 bytes of numbers (the flags at +0 and the object's number at +48, every other one 0), then the name
static Bytes HeaderPayload(const char *name, int number, int flags)
{
	Bytes inside(60, 0);

	memcpy(inside.data(), &flags, 4);
	memcpy(inside.data() + 48, &number, 4);

	Bytes const words = NameBytes(name);

	inside.insert(inside.end(), words.begin(), words.end());
	return inside;
}

// A level made in memory. The game's chunk library keeps the level (File_Chunk) and its chunks; each chunk lifts itself out of its parent
// when it's deleted, and the objects and the environment are deleted before the level is.
struct TestLevel
{
	File_Chunk file;
	std::unique_ptr<Environment_Data_Chunk> environment;
	std::vector<std::unique_ptr<Object_Chunk> > objects;

	// With a name: an environment holding it, so the library gives each object an ID made from it. Null: none, so every object's ID is 0.
	explicit TestLevel(const char *levelName)
	{
		Parent_File = &file;

		if (levelName)
		{
			Bytes const inside = MakeChunk("RIFFNAME", NameBytes(levelName));
			environment.reset(new Environment_Data_Chunk(&file, inside.data(), inside.size()));
		}
	}

	~TestLevel()
	{
		objects.clear();
		environment.reset();
		Parent_File = 0;
	}

	// An object made from its header's bytes, and given its ID, as the game does after a level is read (Object_Chunk::post_input_processing)
	Object_Chunk *Add(const char *name, int number, int flags = 0)
	{
		Bytes const header = MakeChunk("OBJHEAD1", HeaderPayload(name, number, flags));

		objects.push_back(std::unique_ptr<Object_Chunk>(new Object_Chunk(&file, header.data(), header.size())));
		objects.back()->CalculateID();
		return objects.back().get();
	}

	// The object at that place among those added, taken out of the level (the library lifts it out of the level's list as it goes)
	void TakeOut(size_t at)
	{
		objects.erase(objects.begin() + (std::ptrdiff_t)at);
	}
};

typedef std::vector<uint8_t> Key;

static Key KeyOf(File_Chunk *level, Object_Chunk *object)
{
	Key key(host::kObjectKeyBytes, 0);

	host::ObjectKey_Of(level, object, key.data());
	return key;
}

static Key IdOf(Object_Chunk const *object)
{
	Key id(host::kObjectKeyBytes, 0);

	memcpy(id.data(), &object->object_data.ID, host::kObjectKeyBytes);
	return id;
}

static bool AllZero(Key const &key)
{
	for (uint8_t const one : key)
	{
		if (one != 0)
		{
			return false;
		}
	}

	return true;
}

// What the resolver finds for a key, and its words
static Object_Chunk *Found(File_Chunk *level, Key const &key, std::string *why)
{
	why->clear();
	return host::ObjectKey_Find(level, key.data(), why);
}

static bool Says(std::string const &words, char const *part)
{
	return words.find(part) != std::string::npos;
}

// ---- The keys of objects with IDs of their own: the ID itself

static void TestOwnIds()
{
	puts("objects whose IDs are their own: the key is the ID:");

	TestLevel level("lvl");
	Object_Chunk *const door = level.Add("door", 1);
	Object_Chunk *const lift = level.Add("lift", 2);
	Key const doorKey = KeyOf(&level.file, door);
	std::string why;

	Check(!AllZero(IdOf(door)) && IdOf(door) != IdOf(lift), "the library gives the two objects IDs of their own (the control: the level has a name)");
	Check(doorKey == IdOf(door) && !host::ObjectKey_IsEditorKey(doorKey.data()), "an object whose ID no other object has: its key is its ID, no editor key");
	Check(doorKey[7] == 0, "an ID the game makes has its eighth byte 0 (chunk_object.cpp CalculateID, buffer[7]=0)");
	Check(Found(&level.file, doorKey, &why) == door && why.empty(), "the resolver finds the object by its ID");
	Check(host::ObjectKey_FindOrFirst(&level.file, KeyOf(&level.file, lift).data()) == lift, "and the lookups not yet moved to keys find it the same way");
	Check(host::ObjectKey_MayGoInAFile(doorKey.data()), "an ID may be written into a file");
}

// ---- Objects sharing an ID: each its own editor key

static void TestSharedIds()
{
	puts("three objects sharing an ID (the same name): each its own editor key, and the resolver finds each:");

	TestLevel level("lvl");
	Object_Chunk *const first = level.Add("PACK", 121);
	Object_Chunk *const second = level.Add("PACK", 127);
	Object_Chunk *const third = level.Add("PACK", 130);
	Object_Chunk *const camera = level.Add("cam01", 56);
	Key const shared = IdOf(first);

	Check(IdOf(second) == shared && IdOf(third) == shared && !AllZero(shared), "the library gives the three PACKs one ID (the control: what this is for)");

	Key const firstKey = KeyOf(&level.file, first), secondKey = KeyOf(&level.file, second), thirdKey = KeyOf(&level.file, third);

	Check(host::ObjectKey_IsEditorKey(firstKey.data()) && host::ObjectKey_IsEditorKey(secondKey.data()) && host::ObjectKey_IsEditorKey(thirdKey.data()),
	      "each PACK's key is an editor key (its eighth byte set)");
	Check(firstKey != secondKey && secondKey != thirdKey && firstKey != thirdKey && firstKey != shared && secondKey != shared,
	      "the three keys differ, from each other and from the ID they share");
	Check(!host::ObjectKey_MayGoInAFile(secondKey.data()), "an editor key may never be written into a file");
	Check(KeyOf(&level.file, camera) == IdOf(camera), "the camera beside them keeps its ID as its key");

	std::string why;

	Check(Found(&level.file, firstKey, &why) == first && Found(&level.file, secondKey, &why) == second && Found(&level.file, thirdKey, &why) == third,
	      "the resolver finds each PACK by its own key, never the first of them");
	Check(Found(&level.file, shared, &why) == nullptr && Says(why, "3 objects of the level have that ID"),
	      "the shared ID itself is refused by the resolver, with words: it can't say which (" + why + ")");
	Check(host::ObjectKey_FindOrFirst(&level.file, shared.data()) == first,
	      "a lookup not yet moved to keys, given the shared ID, finds the first, as every lookup by ID did (the lists never give it as a key)");

	std::string words;

	Check(host::ObjectKey_Words(secondKey.data(), &words) && words == "PACK #127", "the key in words: its name and number (" + words + ")");
	Check(!host::ObjectKey_Words(shared.data(), &words), "an ID is no editor key, so it has no such words");

	// THE LIST'S ORDER: the keys are the same however often, and in whatever order, the objects are asked for theirs
	host::ObjectKeys const again(&level.file);
	Key thirdAgain(8, 0), firstAgain(8, 0), secondAgain(8, 0);

	again.KeyOf(third, thirdAgain.data());
	again.KeyOf(first, firstAgain.data());
	again.KeyOf(second, secondAgain.data());
	Check(thirdAgain == thirdKey && firstAgain == firstKey && secondAgain == secondKey,
	      "read again, last first: each object gets the key it had (a selection holding a key still names it)");
}

// ---- A key that no longer names its object refuses; it never finds another

static void TestStaleKeys()
{
	puts("STALE KEYS: after a change in the level, a key finds its own object or refuses, never another:");

	TestLevel level("lvl");
	Object_Chunk *const first = level.Add("PACK", 121);
	Object_Chunk *const second = level.Add("PACK", 127);
	Object_Chunk *const third = level.Add("PACK", 130);
	Key const firstKey = KeyOf(&level.file, first), secondKey = KeyOf(&level.file, second), thirdKey = KeyOf(&level.file, third);
	std::string why;

	// the first one taken out: every later object moves up one place in the level's list
	level.TakeOut(0);

	Object_Chunk *const secondNow = Found(&level.file, secondKey, &why);

	Check(secondNow == second && secondNow->object_data.index_num == 127 && strcmp(secondNow->object_data.o_name, "PACK") == 0,
	      "the object before it taken out (the list shifts): the second PACK's key finds the same object, number 127");
	Check(Found(&level.file, thirdKey, &why) == third, "and the third PACK's key finds the third");
	Check(Found(&level.file, firstKey, &why) == nullptr && Says(why, "isn't in the level now"),
	      "the key of the one taken out finds none, with words (" + why + "), not the object that took its place");

	// a second object of the same number, kind and name: the key can't tell them apart, so it refuses
	Object_Chunk *const twin = level.Add("PACK", 127);

	Check(Found(&level.file, secondKey, &why) == nullptr && Says(why, "2 objects of the level have that number, kind and name"),
	      "a second PACK #127 comes: the key refuses, with words (" + why + "), rather than pick one");
	Check(Found(&level.file, thirdKey, &why) == third, "the third's key still finds the third");

	// the twin taken out again: the key finds its own object once more
	level.TakeOut(level.objects.size() - 1);
	(void)twin;
	Check(Found(&level.file, secondKey, &why) == second, "the twin taken out: the key finds its own object again");

	// renamed (the library's own rename, which makes the ID again): the old key finds none
	ChunkObject renamed = third->object_data;

	strcpy_s(renamed.o_name, sizeof(renamed.o_name), "BOX");
	third->update_my_chunkobject(renamed);
	Check(Found(&level.file, thirdKey, &why) == nullptr && Says(why, "taken out or renamed"),
	      "the third renamed BOX: its old key finds none, with words (" + why + ")");
	Check(KeyOf(&level.file, third) == IdOf(third), "and BOX, the only one of its name, has its new ID as its key");

	// the keys let go of (another level given): none finds anything after that
	host::ObjectKeys_Forget();
	Check(Found(&level.file, secondKey, &why) == nullptr && Says(why, "from before"), "the keys let go of: an old key finds none, with words (" + why + ")");
	Check(host::ObjectKey_FindOrFirst(&level.file, secondKey.data()) == nullptr, "nor does a lookup not yet moved to keys");

	Key const newKey = KeyOf(&level.file, second);

	Check(newKey != secondKey && Found(&level.file, newKey, &why) == second, "read again, the object gets a new key, which finds it");
}

// ---- Objects of a level with no name: every ID 0

static void TestNoIds()
{
	puts("a level with no name (no RIFFNAME): every ID 0, and each object its own key:");

	TestLevel level(nullptr);
	Object_Chunk *const ammo = level.Add("QueenAmmo2", 0);
	Object_Chunk *const more = level.Add("QueenAmmo5", 8);
	Object_Chunk *const rifle = level.Add("pulse rifle1", 45);

	Check(AllZero(IdOf(ammo)) && AllZero(IdOf(more)) && AllZero(IdOf(rifle)), "the library gives each object the ID 0 (the control: what this is for)");

	Key const ammoKey = KeyOf(&level.file, ammo), moreKey = KeyOf(&level.file, more), rifleKey = KeyOf(&level.file, rifle);
	std::string why;

	Check(!AllZero(ammoKey) && host::ObjectKey_IsEditorKey(ammoKey.data()) && host::ObjectKey_IsEditorKey(rifleKey.data()), "each has an editor key, never 0");
	Check(Found(&level.file, rifleKey, &why) == rifle && Found(&level.file, moreKey, &why) == more && Found(&level.file, ammoKey, &why) == ammo,
	      "the resolver finds each one, the first object never standing in for the others");
	Check(Found(&level.file, Key(8, 0), &why) == nullptr && Says(why, "no object picked"), "the ID 0 itself finds none, with words (" + why + ")");
}

// ---- The kind is part of what a key stands for

static void TestKinds()
{
	puts("two objects of one number and name, one placed: each found by its own key:");

	TestLevel level("lvl");
	Object_Chunk *const plain = level.Add("lamp", 3, 0);
	Object_Chunk *const placed = level.Add("lamp", 3, 0x400);
	std::string why;

	Check(Found(&level.file, KeyOf(&level.file, plain), &why) == plain && Found(&level.file, KeyOf(&level.file, placed), &why) == placed,
	      "the placed one and the other: their kinds tell them apart");
}

// ---- An object's header in the level's bytes, matched to what a key stands for

static void TestHeaders()
{
	puts("the header in the level's bytes (OBJHEAD1's payload) and what a key stands for:");

	TestLevel level("lvl");
	Object_Chunk *const pack = level.Add("PACK", 127, 0x400);
	host::ObjectKeyIdentity identity;

	Check(host::ObjectKey_IdentityOf(pack, &identity) && identity.number == 127 && identity.kind == 0x400 && identity.name == "PACK",
	      "the identity: number 127, placed, PACK");

	Bytes const payload = HeaderPayload("PACK", 127, 0x400);
	uint8_t const *const bytes = (uint8_t const *)payload.data();

	Check(host::ObjectKey_HeaderIs(bytes, payload.size(), identity), "its own header's bytes are its");
	Check(!host::ObjectKey_HeaderIs((uint8_t const *)HeaderPayload("PACK", 128, 0x400).data(), payload.size(), identity), "another number's are not");
	Check(!host::ObjectKey_HeaderIs((uint8_t const *)HeaderPayload("PACKS", 127, 0x400).data(), payload.size(), identity), "another name's are not");
	Check(!host::ObjectKey_HeaderIs((uint8_t const *)HeaderPayload("PACK", 127, 0).data(), payload.size(), identity), "another kind's are not");

	// hostile bytes: a header too short to hold a name, and a name with no 0 before the bytes end
	Check(!host::ObjectKey_HeaderIs(bytes, 60, identity), "60 bytes, no name: no one's (nothing read past the length)");

	Bytes unended = payload;

	unended.resize(64);
	unended[63] = 'X';
	Check(!host::ObjectKey_HeaderIs((uint8_t const *)unended.data(), unended.size(), identity), "a name with no 0 before the bytes end: no one's");
	Check(!host::ObjectKey_HeaderIs(nullptr, 100, identity) && !host::ObjectKey_IdentityOf(nullptr, &identity), "no bytes, no object: nothing");
}

// ---- What a writer asks of the numbers it would write

static void TestMayGoInAFile()
{
	puts("what may be written into a file (the eighth byte, of 8 bytes or of a field's two numbers):");

	uint8_t id[8] = { 1, 2, 3, 4, 5, 6, 7, 0 };
	uint8_t key[8] = { 1, 2, 3, 4, 5, 6, 7, 0x80 };

	Check(host::ObjectKey_MayGoInAFile(id) && !host::ObjectKey_MayGoInAFile(key) && !host::ObjectKey_MayGoInAFile(nullptr), "8 bytes: an ID yes, an editor key no");
	Check(host::ObjectKey_MayGoInAFile(0x04030201u, 0x00070605u) && !host::ObjectKey_MayGoInAFile(0x04030201u, 0x80070605u),
	      "a field's two numbers: the second's top byte is the eighth byte");
}

// ---- What a null asks

static void TestNulls()
{
	puts("nothing to go on:");

	TestLevel level("lvl");
	Key key(8, 0xAA);
	std::string why;

	Check(!host::ObjectKey_Of(&level.file, nullptr, key.data()) && AllZero(key), "no object: no key, the 8 bytes 0");
	Check(host::ObjectKey_Find(nullptr, key.data(), &why) == nullptr && Says(why, "no level is open"), "no level: none, with words");
	Check(host::ObjectKey_FindOrFirst(nullptr, key.data()) == nullptr && host::ObjectKey_FindOrFirst(&level.file, nullptr) == nullptr, "nor for a lookup not yet moved");
}

int main()
{
	TestOwnIds();
	TestSharedIds();
	TestStaleKeys();
	TestNoIds();
	TestKinds();
	TestHeaders();
	TestMayGoInAFile();
	TestNulls();

	printf("%s: %d check(s) failed\n", checksFailed ? "FAILED" : "PASSED", checksFailed);
	return checksFailed ? 1 : 0;
}
