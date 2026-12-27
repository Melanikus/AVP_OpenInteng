// host_movable_placed_object_test.cpp: movable.h's PLACED OBJECT adapter on the stock levels: an object's place and turn read, a new pose written through the game's
// loader (TrackSetObjectPose) and read back, the other objects left where they were, and an ID no object has refused. Written 2026-11-18 by Melanikus (Drake) for
// AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
#include <math.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#include <string>
#include <vector>

#include <windows.h>

#include "chunk.hpp"
#include "chunk_object.hpp"
#include "mishchnk.hpp"

#include "level_file.h"
#include "movable.h"
#include "given_paths.h"   // GivenScratchFolder: the scratch folder the runner gives, made whole and checked

// the game's file and message hooks, as host_track_editor_test has them: a level is only ever read here (the writer works on the bytes in memory)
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

static void Check(bool ok, std::string const &what)
{
	checks++;

	if (!ok)
	{
		checksFailed++;
	}

	printf("  %s  %s\n", ok ? "ok" : "FAILED", what.c_str());
}

static host::MovableRef RefOf(std::vector<uint8_t> const &id)
{
	host::MovableRef ref;

	ref.kind = host::MovableKind::PlacedObject;
	memcpy(ref.id, id.data(), 8);
	return ref;
}

static bool SameTurn(float const a[4], float const b[4])
{
	// a turn and its negative are the same turn
	double same = 0.0, opposite = 0.0;

	for (int i = 0; i < 4; i++)
	{
		same += fabs((double)a[i] - (double)b[i]);
		opposite += fabs((double)a[i] + (double)b[i]);
	}

	return same < 1e-4 || opposite < 1e-4;
}

// ---- A level made here, with a module in it: no file the game comes with is used. Every chunk is an 8-byte name, then a 4-byte size (lowest byte first) that counts these 12 bytes too,
// then what it holds (avpx/avpx/engine/files/chunk.hpp); a level file is one chunk named REBINFF2. Written 2026-12-26.

typedef std::vector<char> Bytes;

static void PutNumber(Bytes &out, int value)
{
	char four[4];

	memcpy(four, &value, sizeof(four));
	out.insert(out.end(), four, four + 4);
}

static void PutFloat(Bytes &out, float value)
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

// A name, its zero, and zeros after it up to a multiple of 4
static Bytes NameBytes(const char *name)
{
	Bytes out(name, name + strlen(name) + 1);

	while (out.size() % 4 != 0)
	{
		out.push_back(0);
	}

	return out;
}

// An object made here: its OBJHEAD1 holds the flags (+0), 16 bytes for the user who locked it, the place (+20, three numbers), the turn (+32, four floats x y z w), the index (+48),
// the version (+52) and the shape number (+56), then the name (chunk_object.cpp, Object_Header_Chunk)
struct MadeObject
{
	const char *name;
	int flags;
	int place[3];
	float turn[4];
};

static Bytes ObjectBytes(MadeObject const &object)
{
	Bytes inside;

	PutNumber(inside, object.flags);
	inside.resize(20, 0);

	for (int i = 0; i < 3; i++)
	{
		PutNumber(inside, object.place[i]);
	}

	for (int i = 0; i < 4; i++)
	{
		PutFloat(inside, object.turn[i]);
	}

	inside.resize(60, 0);

	Bytes const words = NameBytes(object.name);

	inside.insert(inside.end(), words.begin(), words.end());
	return MakeChunk("RBOBJECT", MakeChunk("OBJHEAD1", inside));
}

// A level: its environment (the level's name), a shape with no points (every object names shape 0; the loader refuses an object that names none) and the objects
static Bytes MadeLevel(std::vector<MadeObject> const &objects)
{
	Bytes inside = Join(MakeChunk("REBENVDT", MakeChunk("RIFFNAME", NameBytes("madelvl"))), MakeChunk("REBSHAPE", MakeChunk("SHPHEAD1", Bytes(68, 0))));

	for (MadeObject const &object : objects)
	{
		inside = Join(inside, ObjectBytes(object));
	}

	return MakeChunk("REBINFF2", inside);
}

// The object of that name, as the level holds it
static Object_Chunk *ObjectNamed(OpenLevelFile &file, const char *name)
{
	List<Object_Chunk *> objects;

	file.Level()->list_objects(&objects);

	for (LIF<Object_Chunk *> each(&objects); !each.done(); each.next())
	{
		if (each() && strcmp(each()->object_data.o_name, name) == 0)
		{
			return each();
		}
	}

	return nullptr;
}

static std::vector<uint8_t> IdOfObject(Object_Chunk *object)
{
	return std::vector<uint8_t>((uint8_t const *)&object->object_data.ID, (uint8_t const *)&object->object_data.ID + 8);
}

// A MODULE is no placed object: the gizmo reads and writes a place only for a placed one. A module with a real turn (a placed object made a module by Change Object Type keeps its
// turn) answers like a placed object when nothing asks what it is; one with no turn is refused by the pose check alone (movable.cpp Movable_CheckPose)
// The made level is written into folder (the test's own, in the runner's scratch folder: main makes it and takes it away)
static void TestMadeModules(std::string const &folder)
{
	puts("a level made here: a placed object, modules, and objects with neither flag and with both");

	std::string const path = folder + "\\made.rif";

	std::vector<MadeObject> const objects = {
		{ "PlacedTurn", 0x400, { 1000, 2000, 3000 }, { 0.0f, 0.0f, 0.0f, 1.0f } },
		{ "ModuleTurn", 0x200, { 4000, 5000, 6000 }, { 0.0f, 0.0f, 0.0f, 1.0f } },
		{ "ModuleNoTurn", 0x200, { 7000, 8000, 9000 }, { 0.0f, 0.0f, 0.0f, 0.0f } },
		{ "NeitherFlag", 0, { 1100, 1200, 1300 }, { 0.0f, 0.0f, 0.0f, 1.0f } },
		{ "BothFlags", 0x600, { 2100, 2200, 2300 }, { 0.0f, 0.0f, 0.0f, 1.0f } } };
	Bytes const bytes = MadeLevel(objects);
	HANDLE const made = CreateFileA(path.c_str(), GENERIC_WRITE, 0, 0, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, 0);
	DWORD written = 0;

	if (made == INVALID_HANDLE_VALUE || !WriteFile(made, bytes.data(), (DWORD)bytes.size(), &written, 0) || written != bytes.size())
	{
		if (made != INVALID_HANDLE_VALUE)
		{
			CloseHandle(made);   // (so main can take the half-written file away)
		}

		Check(false, "the made level is written");
		return;
	}

	CloseHandle(made);

	OpenLevelFile f;

	if (f.Open(path.c_str()) != LevelOpenResult::Opened)
	{
		Check(false, "the made level opens through the game's loader");
		return;
	}

	Object_Chunk *const placedObject = ObjectNamed(f, "PlacedTurn"), *const turned = ObjectNamed(f, "ModuleTurn"), *const unturned = ObjectNamed(f, "ModuleNoTurn");

	Check(placedObject && turned && unturned, "the three objects are in the made level");

	if (!placedObject || !turned || !unturned)
	{
		return;
	}

	std::vector<uint8_t> const placedId = IdOfObject(placedObject), turnedId = IdOfObject(turned), unturnedId = IdOfObject(unturned);
	host::MovablePose pose;

	Check(host::MovablePlacedObject_Get(&f, RefOf(placedId), &pose) == host::MovableResult::Done && pose.place[0] == 1000 && pose.place[1] == 2000 && pose.place[2] == 3000,
		"the placed object's place is read (control)");

	host::MovablePose moved = pose;

	moved.place[0] += 250;
	Check(host::MovablePlacedObject_Set(&f, RefOf(placedId), moved) == host::MovableResult::Done, "and written (control)");

	// the made module is found again after the write (the level is loaded again by it: every chunk pointer is new)
	Object_Chunk *const turnedNow = ObjectNamed(f, "ModuleTurn");

	Check(turnedNow != nullptr, "the module is still in the level after the placed object's write");

	if (!turnedNow)
	{
		return;
	}

	LevelIdentity const levelBefore = f.Identity();
	unsigned const changes = f.Changes();
	bool const hadChanges = f.HasChanges();
	int const before[3] = { turnedNow->object_data.location.x, turnedNow->object_data.location.y, turnedNow->object_data.location.z };
	host::MovablePose unusedPose;

	unusedPose.place[0] = 12345;
	Check(host::MovablePlacedObject_Get(&f, RefOf(turnedId), &unusedPose) == host::MovableResult::NoSuchThing && unusedPose.place[0] == 12345,
		"a module with a real turn is not a placed object: no pose is read");

	host::MovablePose wanted;

	wanted.place[0] = before[0] + 500;
	wanted.place[1] = before[1];
	wanted.place[2] = before[2];
	wanted.turn[0] = 0.0f;
	wanted.turn[1] = 0.0f;
	wanted.turn[2] = 0.0f;
	wanted.turn[3] = 1.0f;
	Check(host::MovablePlacedObject_Set(&f, RefOf(turnedId), wanted) == host::MovableResult::NoSuchThing, "and none is written");

	Object_Chunk *const turnedAfter = ObjectNamed(f, "ModuleTurn");

	Check(turnedAfter && turnedAfter->object_data.location.x == before[0] && turnedAfter->object_data.location.y == before[1] && turnedAfter->object_data.location.z == before[2] &&
		SameLevel(levelBefore, f.Identity()) && f.Changes() == changes && f.HasChanges() == hadChanges, "the level is as it was: the module's place, its identity and the count of changes");

	Check(host::MovablePlacedObject_Get(&f, RefOf(unturnedId), &unusedPose) == host::MovableResult::NoSuchThing && host::MovablePlacedObject_Set(&f, RefOf(unturnedId), wanted) ==
		host::MovableResult::NoSuchThing, "a module with no turn is refused by the adapter itself, whatever the turn holds");
	Check(SameLevel(levelBefore, f.Identity()) && f.Changes() == changes, "and the level is as it was");

	// the game's rule is every object without the placed flag: the editor itself takes the module flag off a module in normal use (WriteTheLinks), so such a module has neither flag
	Object_Chunk *const neither = ObjectNamed(f, "NeitherFlag"), *const both = ObjectNamed(f, "BothFlags");

	Check(neither && both, "the objects with neither flag and with both are in the made level");

	if (!neither || !both)
	{
		return;
	}

	std::vector<uint8_t> const neitherId = IdOfObject(neither), bothId = IdOfObject(both);

	Check(host::MovablePlacedObject_Get(&f, RefOf(neitherId), &unusedPose) == host::MovableResult::NoSuchThing && host::MovablePlacedObject_Set(&f, RefOf(neitherId), wanted) ==
		host::MovableResult::NoSuchThing, "an object with neither flag is a module (no placed flag): not read, not written");
	Check(SameLevel(levelBefore, f.Identity()) && f.Changes() == changes, "and the level is as it was");
	Check(host::MovablePlacedObject_Get(&f, RefOf(bothId), &pose) == host::MovableResult::Done && pose.place[0] == 2100, "an object with both flags is a placed object: its place is read");

	host::MovablePose bothMoved = pose;

	bothMoved.place[0] += 100;
	Check(host::MovablePlacedObject_Set(&f, RefOf(bothId), bothMoved) == host::MovableResult::Done, "and written");
}

int main(int argc, char **argv)
{
	int levels = 0;
	std::string scratch;

	// the first word is the scratch folder ({OUT}); the stock levels follow it
	if (argc < 2 || !GivenScratchFolder(argv[1], &scratch))
	{
		printf("  FAILED  usage: host_movable_placed_object_test <a scratch folder> <levels...>: nothing was tested\n");
		return 1;
	}

	// the test's own folder in the scratch folder, with a name it makes itself, taken away with what it holds once the made level is done with
	std::string const folder = scratch + "\\host_movable_placed_object_test_" + std::to_string(GetCurrentProcessId());

	if (GetFileAttributesA(folder.c_str()) != INVALID_FILE_ATTRIBUTES || !CreateDirectoryA(folder.c_str(), nullptr))
	{
		printf("  FAILED  the test's folder %s is already there, or can't be made\n", folder.c_str());
		return 1;
	}

	TestMadeModules(folder);
	DeleteFileA((folder + "\\made.rif").c_str());
	Check(RemoveDirectoryA(folder.c_str()) != 0, "the test's own folder is taken away, with the made level");

	// every write puts the whole level together again: the first three levels that open are enough for the adapter (the writer itself is host_track_editor_test's)
	for (int a = 2; a < argc && levels < 3; a++)
	{
		OpenLevelFile f;

		if (f.Open(argv[a]) != LevelOpenResult::Opened)
		{
			continue;
		}

		levels++;

		std::string const where = argv[a];
		List<Object_Chunk *> objects;
		std::vector<std::vector<uint8_t> > ids;

		f.Level()->list_objects(&objects);

		for (LIF<Object_Chunk *> each(&objects); !each.done() && ids.size() < 2; each.next())
		{
			// the first two PLACED objects: a module is no placed object (the stock levels' first objects are modules)
			Object_Header_Chunk *const header = each() ? each()->get_header() : nullptr;

			if (header && (header->flags & OBJECT_FLAG_PLACED_OBJECT) != 0 && (header->flags & OBJECT_FLAG_MODULE_OBJECT) == 0)
			{
				ids.push_back(std::vector<uint8_t>((uint8_t const *)&each()->object_data.ID, (uint8_t const *)&each()->object_data.ID + 8));
			}
		}

		if (ids.size() < 2)
		{
			levels--;   // a level with fewer than two placed objects (Base.RIF) shows nothing here: the next one is tried
			continue;
		}

		host::MovablePose first, other;

		Check(host::MovablePlacedObject_Get(&f, RefOf(ids[0]), &first) == host::MovableResult::Done, where + ": the first object's pose is read");
		Check(host::MovablePlacedObject_Get(&f, RefOf(ids[1]), &other) == host::MovableResult::Done, where + ": and the second's");

		// moved 250 mm across and 100 up (y is down), and turned a quarter about the up axis
		host::MovablePose moved = first;

		moved.place[0] += 250;
		moved.place[1] -= 100;
		moved.turn[0] = 0.0f;
		moved.turn[1] = 0.70710678f;
		moved.turn[2] = 0.0f;
		moved.turn[3] = 0.70710678f;

		Check(host::MovablePlacedObject_Set(&f, RefOf(ids[0]), moved) == host::MovableResult::Done, where + ": the new pose is written (the game's loader took the level)");

		host::MovablePose back, otherBack;

		Check(host::MovablePlacedObject_Get(&f, RefOf(ids[0]), &back) == host::MovableResult::Done && back.place[0] == moved.place[0] && back.place[1] == moved.place[1] &&
			back.place[2] == moved.place[2] && SameTurn(back.turn, moved.turn), where + ": read back: the new place and the quarter turn (" + std::to_string(back.place[0]) + " " +
			std::to_string(back.place[1]) + " " + std::to_string(back.place[2]) + ")");
		Check(host::MovablePlacedObject_Get(&f, RefOf(ids[1]), &otherBack) == host::MovableResult::Done && memcmp(otherBack.place, other.place, sizeof(other.place)) == 0 &&
			SameTurn(otherBack.turn, other.turn), where + ": the other object is where it was");

		// back where it was: the level as it was read
		Check(host::MovablePlacedObject_Set(&f, RefOf(ids[0]), first) == host::MovableResult::Done && host::MovablePlacedObject_Get(&f, RefOf(ids[0]), &back) ==
			host::MovableResult::Done && memcmp(back.place, first.place, sizeof(first.place)) == 0, where + ": and written back to its first place");

		std::vector<uint8_t> const nobody(8, 0xEE), zero(8, 0);
		host::MovablePose untouched;

		untouched.place[0] = 12345;
		Check(host::MovablePlacedObject_Get(&f, RefOf(nobody), &untouched) == host::MovableResult::NoSuchThing && untouched.place[0] == 12345, where + ": an ID no object has: NoSuchThing");
		Check(host::MovablePlacedObject_Set(&f, RefOf(nobody), moved) == host::MovableResult::NoSuchThing, where + ": and it is not written");
		Check(host::MovablePlacedObject_Get(&f, RefOf(zero), &untouched) == host::MovableResult::NoSuchThing && host::MovablePlacedObject_Set(&f, RefOf(zero), moved) ==
			host::MovableResult::NoSuchThing, where + ": an all-0 ID names nothing");
	}

	Check(levels > 0, "at least one stock level opened (" + std::to_string(levels) + ")");
	printf("%d checks, %d failed\n", checks, checksFailed);
	return checksFailed == 0 ? 0 : 1;
}
