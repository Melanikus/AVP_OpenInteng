// The test for a new object made of the level's shape with a given NUMBER (openinteng/modes/object-placement/object_make.h CreateObjectFromShapeNumber), as inteng's Create Duplicate and Shape Chooser
// make it. Written 2026-11-23 by Melanikus (Vasquez) for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
// USE: host_object_make_number_test.exe <office.rif> (only read; nothing is saved). Office's offbits.rif gives 7 shapes, its parts told apart only by their EXTOBJNM: Aerosol 150,
// CDBox 151, Game 152, LooRoll 153, Mousemat 154, Mug 155, Speaker 156 (measured 11-23).
//   (1) by number 152 (Game): the new object is shape 152, named "offbits<n>" from the name base given
//   (2) by number 155 (Mug): shape 155
//   (3) a number no shape has: NoSuchShape, and the level is as it was (no object more, nothing imported)
//   (4) by the NAME "offbits" (CreateObjectFromShape): the FIRST outside shape whose file is offbits, 150 (Aerosol), kept exactly as inteng's own lookup by name (FUN_004de260)
// RED FIRST: on a stand-in that makes by the file's name (the bug), (1) to (3) fail: 150 both times, and Done for the missing number.
// THE HIGHEST SHAPE NUMBER (added 2026-12-11 for the AvP port, the release's review). A new shape takes one past the level's highest number. The game's
// loader takes 0 to Max_File_Id_Num only (avpx win95/chunk_shape.hpp; mishchnk.cpp refuses the whole level otherwise). That's 2^30 - 1 since
// 2026-12-12, R-RIF-2 (it was 65,535), and these rows follow the constant:
//   (5a) its first shape and that shape's objects numbered 15,287,738, DM_Corridor's highest (a community map; measured 2026-12-12): the
//       loader takes it, and the next number is 15,287,739 (the game refused that level before R-RIF-2)
//   (5) the level, its first shape and that shape's objects numbered the largest in its bytes, as a file can have them: the loader takes it
//   (6) then ObjectMake_NextShapeNumber gives no number (RED: one past it, which the loader refuses), and says why: the level is full, never that it
//       can't be read (the Predator Pick-up says these words; RED: the code before gave no words)
//   (7) and a shape taken in from the game's avp_huds Disk.RIF is refused as the level having no room, before anything is built, with words that
//       say why, and the level is as it was (RED: refused before anything was built already, by shape_import.cpp's own highest, but as the shape
//       file's fault: ShapeFileRefused, "the shape's file couldn't be used")
//   (7a) on (5a)'s level, the same Disk.RIF taken in is made, its shape numbered 15,287,739 (RED with 65,535 written in shape_import.cpp:
//       ShapeFileRefused, "the shape's file couldn't be used", added 2026-12-12 for R-RIF-2)
//   (8) the same bytes numbered 2,147,483,647: the loader refuses them, so no level the editor holds has a number past the largest

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <string>
#include <vector>

#include <windows.h>

#include "chunk.hpp"
#include "chunk_object.hpp"
#include "chunk_shape.hpp"
#include "mishchnk.hpp"
#include "level_file.h"
#include "object_make.h"

static int checksFailed = 0;

static void Check(bool good, std::string const &what)
{
	printf("  %s  %s\n", good ? "ok" : "FAILED", what.c_str());

	if (!good)
	{
		checksFailed++;
	}
}

// ---- Stand-ins for the parts of the game the chunk code calls: files are read by Windows' own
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

static size_t CountObjects(OpenLevelFile const &open)
{
	List<Object_Chunk *> all;
	size_t count = 0;

	open.Level()->list_objects(&all);

	for (LIF<Object_Chunk *> each(&all); !each.done(); each.next())
	{
		count += each() ? 1 : 0;
	}

	return count;
}

// The SHPHEAD1 number of the shape the game's library gives the object of that name, or -1 (no such object, or no shape)
static int32_t ShapeNumberOf(OpenLevelFile &open, std::string const &name)
{
	List<Object_Chunk *> all;

	open.Level()->list_objects(&all);

	for (LIF<Object_Chunk *> each(&all); !each.done(); each.next())
	{
		Object_Chunk *const object = each();

		if (!object || name != object->object_data.o_name)
		{
			continue;
		}

		Shape_Chunk *const shape = object->get_assoc_shape();
		Chunk *const header = shape ? shape->lookup_single_child("SHPHEAD1") : nullptr;
		std::vector<unsigned char> bytes;
		int32_t number = -1;

		if (header && open.PayloadOf(header, &bytes) && bytes.size() >= 24)
		{
			memcpy(&number, bytes.data() + 20, sizeof(number));
		}

		return number;
	}

	return -1;
}

static bool NamedFrom(std::string const &name, std::string const &base)
{
	if (name.size() <= base.size() || name.compare(0, base.size(), base) != 0)
	{
		return false;
	}

	for (size_t i = base.size(); i < name.size(); i++)
	{
		if (name[i] < '0' || name[i] > '9')
		{
			return false;
		}
	}

	return true;
}

// The number of the level's first shape: its first SHPHEAD1's number, 20 bytes into its payload (avpx win95/chunk_shape.cpp), or -1 for none
static int32_t FirstShapeNumber(std::vector<char> const &image)
{
	for (size_t at = 0; at + 12 + 24 <= image.size(); at++)
	{
		if (memcmp(&image[at], "SHPHEAD1", 8) == 0)
		{
			int32_t number = -1;

			memcpy(&number, &image[at + 12 + 20], sizeof(number));
			return number;
		}
	}

	return -1;
}

// Every shape header numbered `from`, and every object header that names that shape (OBJHEAD1's shape number, 56 bytes into its payload: avpx
// win95/chunk_object.cpp), given the number `to` in the bytes, as a file could have them. Gives back how many headers were changed
static size_t Renumber(std::vector<char> *image, int32_t from, int32_t to)
{
	size_t changed = 0;

	for (size_t at = 0; at + 12 + 60 <= image->size(); at++)
	{
		bool const shape = memcmp(&(*image)[at], "SHPHEAD1", 8) == 0;
		bool const object = memcmp(&(*image)[at], "OBJHEAD1", 8) == 0;
		size_t const field = at + 12 + (shape ? 20 : 56);
		int32_t number = 0;

		if (shape || object)
		{
			memcpy(&number, &(*image)[field], sizeof(number));

			if (number == from)
			{
				memcpy(&(*image)[field], &to, sizeof(to));
				changed++;
			}
		}
	}

	return changed;
}

int main(int argc, char **argv)
{
	if (argc < 2)
	{
		printf("  FAILED  give office.rif: nothing was tested\n");
		return 1;
	}

	OpenLevelFile open;

	Check(open.Open(argv[1]) == LevelOpenResult::Opened && open.Level(), std::string("the level opens: ") + argv[1]);

	if (!open.Level())
	{
		printf("%d checks failed\n", checksFailed);
		return 1;
	}

	int32_t place[3] = { 0, 0, 0 };
	int32_t const matrix[9] = { 65536, 0, 0, 0, 65536, 0, 0, 0, 65536 };

	// ---- (1) by number 152, the part Game
	uint8_t id[8] = {};
	std::string name;
	host::ObjectMakeResult const game = host::CreateObjectFromShapeNumber(&open, 152, "offbits", place, matrix, id, &name);
	int32_t const gameShape = ShapeNumberOf(open, name);

	Check(game == host::ObjectMakeResult::Done && gameShape == 152 && NamedFrom(name, "offbits"),
		std::string("(1) by number 152 (Game): ") + host::ObjectMakeWords(game) + ", " + name + " is shape " + std::to_string(gameShape));

	// ---- (2) by number 155, the part Mug
	place[0] = 1000;

	std::string mugName;
	host::ObjectMakeResult const mug = host::CreateObjectFromShapeNumber(&open, 155, "offbits", place, matrix, id, &mugName);
	int32_t const mugShape = ShapeNumberOf(open, mugName);

	Check(mug == host::ObjectMakeResult::Done && mugShape == 155, std::string("(2) by number 155 (Mug): ") + host::ObjectMakeWords(mug) + ", " + mugName + " is shape " +
		std::to_string(mugShape));

	// ---- (3) a number no shape has
	size_t const before = CountObjects(open);
	std::string noName;
	host::ObjectMakeResult const missing = host::CreateObjectFromShapeNumber(&open, 99999, "offbits", place, matrix, id, &noName);
	size_t const after = CountObjects(open);

	Check(missing == host::ObjectMakeResult::NoSuchShape && after == before, std::string("(3) a number no shape has: ") + host::ObjectMakeWords(missing) + ", objects " +
		std::to_string(before) + " then " + std::to_string(after));

	// ---- (4) by the NAME: inteng's own lookup, the first outside shape of the file
	place[0] = 2000;

	std::string byName;
	host::ObjectMakeResult const named = host::CreateObjectFromShape(&open, "offbits", place, matrix, id, &byName);
	int32_t const namedShape = ShapeNumberOf(open, byName);

	Check(named == host::ObjectMakeResult::Done && namedShape == 150, std::string("(4) by the name \"offbits\": the file's first part, 150 (Aerosol), as inteng: ") +
		host::ObjectMakeWords(named) + ", " + byName + " is shape " + std::to_string(namedShape));

	// ---- (5) to (8): THE HIGHEST SHAPE NUMBER (see the top of this file)
	std::vector<char> image;
	int32_t const first = open.BuildLevel(image) ? FirstShapeNumber(image) : -1;
	int32_t const largest = Shape_Header_Chunk::Max_File_Id_Num;
	std::vector<char> most = image, past = image, corridor = image;
	size_t const renumbered = first >= 0 ? Renumber(&most, first, largest) : 0;

	Renumber(&past, first, 2147483647);

	// the game's avp_huds is beside the folder of its levels (avp_rifs)
	std::string const levelPath = argv[1];
	size_t const slash = levelPath.find_last_of("\\/");
	size_t const up = (slash == std::string::npos || slash == 0) ? std::string::npos : levelPath.find_last_of("\\/", slash - 1);
	std::string const huds = (up == std::string::npos ? std::string(".") : levelPath.substr(0, up)) + "\\avp_huds";

	int32_t corridorNext = 0;
	std::string corridorWhy;
	bool const corridorOpened = first >= 0 && Renumber(&corridor, first, 15287738) >= 2 && open.PutBackLevel(corridor) == LevelOpenResult::Opened;
	bool const corridorNumbered = corridorOpened && host::ObjectMake_NextShapeNumber(&open, &corridorNext, &corridorWhy);

	Check(corridorNumbered && corridorNext == 15287739, "(5a) with its shape numbered 15,287,738, DM_Corridor's highest, the game's loader takes the level" +
		std::string(" and the next shape number is 15,287,739: ") + (corridorNumbered ? "it gave " + std::to_string(corridorNext) : "none given, " + corridorWhy));

	std::string corridorDisc, corridorDiscWhy;
	host::ObjectMakeResult const corridorMade = corridorOpened ?
		host::CreateObjectFromShape(&open, "Disk", place, matrix, id, &corridorDisc, huds.c_str(), &corridorDiscWhy) : host::ObjectMakeResult::NothingOpen;
	int32_t const corridorDiscShape = ShapeNumberOf(open, corridorDisc);

	Check(corridorMade == host::ObjectMakeResult::Done && corridorDiscShape == 15287739, std::string("(7a) on that level, a shape taken in from") +
		" avp_huds Disk.RIF is made, numbered 15,287,739: " + host::ObjectMakeWords(corridorMade) + ", " + corridorDisc + " is shape " +
		std::to_string(corridorDiscShape) + (corridorDiscWhy.empty() ? std::string() : " (" + corridorDiscWhy + ")"));

	Check(renumbered >= 2 && open.PutBackLevel(most) == LevelOpenResult::Opened, "(5) the level with its shape " + std::to_string(first) +
		" and that shape's objects numbered the largest, " + std::to_string(largest) + " (" + std::to_string(renumbered) + " headers), is one the game's loader takes");

	int32_t next = 0;
	std::string nextWhy;
	bool const numbered = host::ObjectMake_NextShapeNumber(&open, &next, &nextWhy);

	Check(!numbered, std::string("(6) no new shape number past the largest: ") + (numbered ? "it gave " + std::to_string(next) : std::string("none given")));
	Check(nextWhy.find(std::to_string(largest)) != std::string::npos, "(6) and the words say the level already has the highest number the game takes: " +
		(nextWhy.empty() ? std::string("none") : nextWhy));

	size_t const objectsBefore = CountObjects(open);
	std::string discName, discWhy;
	host::ObjectMakeResult const disc = host::CreateObjectFromShape(&open, "Disk", place, matrix, id, &discName, huds.c_str(), &discWhy);

	Check(disc == host::ObjectMakeResult::TooManyObjects && CountObjects(open) == objectsBefore && !discWhy.empty(),
		std::string("(7) a shape taken in from the game's avp_huds Disk.RIF is refused before anything is built, the level as it was: ") +
		host::ObjectMakeWords(disc) + (discWhy.empty() ? std::string() : " (" + discWhy + ")"));

	Check(first >= 0 && open.PutBackLevel(past) != LevelOpenResult::Opened,
		"(8) the same level with that shape numbered 2,147,483,647 is refused by the game's loader: no level the editor holds has a number past the largest");

	printf("%d checks failed\n", checksFailed);
	return checksFailed ? 1 : 0;
}
