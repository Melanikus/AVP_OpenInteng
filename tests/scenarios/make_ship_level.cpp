// make_ship_level.cpp: a scene's level with a ship in its sky. Written 2026-12-14 for AVP_OpenInteng. AVP_OpenInteng's own code: see
// License.txt, "AVP_OpenInteng's own code".
//
// USE: make_ship_level <out .rif> <a level with a star system, packed or not> [<body number> [home]]
// Takes the level's AvPx records as they are and adds one AVPXSHIP going round its first planet: a small wedge made here (so no file of
// anybody's is needed), 360 m long, with a striped picture. Prints the planet it chose. Exit 0 only when the level was written.
// With a body number: the ship goes round that body instead, and is a copy of the level's first ship when it has one.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <string>
#include <vector>

#include "avpx_data.h"
#include "huffman.hpp"       // the game's own unpacking of a level (a level the editor saved is packed)
#include "ship_record.h"
#include "checker_arguments.h"

// The game's memory call, which its unpacker (huffman.cpp, built in beside this) names
extern "C" void *AllocMem(size_t size)
{
	return malloc(size);
}

static bool ReadAll(char const *path, std::vector<char> *bytes)
{
	FILE *file = nullptr;

	if (fopen_s(&file, path, "rb") != 0 || !file)
	{
		return false;
	}

	fseek(file, 0, SEEK_END);
	long const size = ftell(file);
	fseek(file, 0, SEEK_SET);
	bytes->resize(size > 0 && size < 64 * 1024 * 1024 ? (size_t)size : 0);
	bool const read = !bytes->empty() && fread(bytes->data(), 1, bytes->size(), file) == bytes->size();
	fclose(file);
	return read;
}

// a wedge, nose toward -z, belly toward +y
static ShipRecord::Ship Wedge()
{
	ShipRecord::Ship ship = {};

	strcpy_s(ship.name, "Testship");
	ship.turn = 200;
	ship.apparent = ShipRecord::kDefaultApparent;
	ship.stepMm = 6;
	ship.width = 64;
	ship.height = 64;
	ship.points = { 0, 0, -30000,  -12000, -5000, 30000,  12000, -5000, 30000,  0, 6000, 30000 };
	ship.corners = { 0, 1, 2,  0, 3, 1,  0, 2, 3,  1, 3, 2 };

	short const corners[6] = { 512, 0, 0, 1008, 1008, 1008 };

	for (int triangle = 0; triangle < 4; triangle++)
	{
		ship.places.insert(ship.places.end(), corners, corners + 6);
	}

	for (int i = 0; i < 256; i++)
	{
		ship.palette.push_back((unsigned char)i);
		ship.palette.push_back((unsigned char)(255 - i));
		ship.palette.push_back(64);
	}

	for (int y = 0; y < 64; y++)
	{
		for (int x = 0; x < 64; x++)
		{
			ship.pixels.push_back((unsigned char)((y / 8) * 36));
		}
	}

	return ship;
}

int main(int argc, char **argv)
{
	// a word this checker does not take is refused before anything is opened (checker_arguments.h)
	{
		std::string const refused = checker_arguments::Refusal("make_ship_level", argc, argv, 4, {});

		if (!refused.empty())
		{
			printf("  FAILED  %s\n", refused.c_str());
			return 2;
		}
	}

	// words it reads by meaning (2026-12-29): a mode word that is none of its words, a number that is none, a group given in part: refused here, before anything is opened (checker_arguments.h)
	for (std::string const &refused : {
		checker_arguments::WholeNumber("make_ship_level", argc, argv, 3, 0, 1000),
		checker_arguments::OneOf("make_ship_level", argc, argv, 4, {"home"})
	})
	{
		if (!refused.empty())
		{
			printf("  FAILED  %s\n", refused.c_str());
			return 2;
		}
	}

	std::vector<char> image, made;
	host::AvpxBlock block;

	// A PACKED LEVEL (REBCRIF1, as a level the editor saved is) is unpacked first, by the game's own unpacker, as verify_star_system does: which refuses one it
	// can't unpack safely and wholly. The size its heading gives is asked first: at least a chunk's heading, at most 256 MB
	bool const readIt = argc >= 3 && ReadAll(argv[2], &image);

	if (readIt && image.size() >= 8 && memcmp(image.data(), COMPRESSED_RIF_IDENTIFIER, 8) == 0)
	{
		int unpackedBytes = 0;

		if (image.size() >= sizeof(HuffmanPackage))
		{
			memcpy(&unpackedBytes, image.data() + offsetof(HuffmanPackage, UncompressedDataSize), sizeof(unpackedBytes));
		}

		char *const unpacked = (image.size() >= sizeof(HuffmanPackage) && unpackedBytes >= 12 && unpackedBytes <= 256 * 1024 * 1024) ?
			HuffmanDecompressChecked((HuffmanPackage const *)image.data(), (int)image.size()) : nullptr;

		if (!unpacked)
		{
			printf("make_ship_level: the source level is packed and the game's unpacker refuses it\n");
			return 1;
		}

		image.assign(unpacked, unpacked + unpackedBytes);
		free(unpacked);
	}

	if (!readIt || !host::AvpxData_FromImage(image, &block) || block.damaged || block.containers != 1)
	{
		printf("make_ship_level: the source level can't be read, or holds no one AVPXDATA\n");
		return 1;
	}

	StarSystem::System system = {};
	bool read = false;

	for (host::AvpxRecord const &record : block.records)
	{
		if (record.kind == StarSystem::kRecordName && record.bytes.size() > 12)
		{
			// an older layout is brought up to this one first, as the game and the editor do (StarSystem::Update)
			unsigned char const *body = reinterpret_cast<unsigned char const *>(record.bytes.data()) + 12;
			int bytes = (int)record.bytes.size() - 12;
			static unsigned char updated[StarSystem::kMostHeaderBytes + StarSystem::kMostBodies * StarSystem::kMostBodyBytes];

			if (bytes >= 4 && ((uint32_t)StarSystem::NumberAt(body, 0) & 0xFFFFu) < (uint32_t)StarSystem::kLayout)
			{
				StarSystem::Updating const updating = StarSystem::Update(body, bytes, updated, (int)sizeof(updated));

				if (updating.done)
				{
					body = updated;
					bytes = updating.bytes;
				}
			}

			read = StarSystem::Read(body, bytes, &system).read;
		}
	}

	int parent = -1;

	for (int i = 0; read && i < system.count && parent < 0; i++)
	{
		if (system.bodies[i].used && system.bodies[i].kind == StarSystem::kPlanet)
		{
			parent = i;
		}
	}

	if (argc > 3)
	{
		int const asked = atoi(argv[3]);
		parent = read && asked >= 0 && asked < system.count && system.bodies[asked].used ? asked : -1;
	}

	if (parent < 0)
	{
		printf("make_ship_level: the source level has no star system with a planet\n");
		return 1;
	}

	ShipRecord::Ship ship = Wedge();

	for (host::AvpxRecord const &record : block.records)
	{
		ShipRecord::Ship held = {};

		if (argc > 3 && record.kind == ShipRecord::kRecordName && record.bytes.size() > 12
			&& ShipRecord::Read(record.bytes.data() + 12, (int)record.bytes.size() - 12, &held).read)
		{
			ship = held;
			break;
		}
	}

	ship.parent = parent;
	ship.home = (argc > 4 && strcmp(argv[4], "home") == 0) ? 1 : 0;   // a fourth word, home: the ship is the home (ship_record.h, layout 2)
	memcpy(ship.parentName, system.bodies[parent].name, sizeof(ship.parentName));
	ship.closestKm = ship.farthestKm = system.bodies[parent].sizeKm / 2 + system.bodies[parent].sizeKm / 4 + 10;

	std::vector<unsigned char> body;
	ShipRecord::Ship back = {};

	if (!ShipRecord::Write(ship, &body) || !ShipRecord::Read(body.data(), (int)body.size(), &back).read)
	{
		printf("make_ship_level: the ship doesn't read back\n");
		return 1;
	}

	std::vector<host::AvpxRecord> records = block.records;
	records.push_back(host::AvpxData_Record(ShipRecord::kRecordName, std::vector<char>(body.begin(), body.end())));
	std::string why;

	if (host::AvpxData_ToImage(image, records, &made, &why) != host::AvpxDataResult::Done)
	{
		printf("make_ship_level: the level can't be written: %s\n", why.c_str());
		return 1;
	}

	FILE *file = nullptr;
	bool const written = fopen_s(&file, argv[1], "wb") == 0 && file && fwrite(made.data(), 1, made.size(), file) == made.size();

	if (file)
	{
		fclose(file);
	}

	if (!written)
	{
		printf("make_ship_level: the file can't be written\n");
		return 1;
	}

	printf("make_ship_level: \"%s\" round \"%s\", %d km out, %u bytes\n", ship.name, ship.parentName, ship.closestKm, (unsigned)body.size());
	return 0;
}
