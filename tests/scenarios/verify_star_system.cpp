// verify_star_system.cpp <level.rif> [bodies [start]]: A SAVED LEVEL'S STAR SYSTEM, CHECKED AS THE GAME READS IT (added 2026-12-08: Sky Map's
// star system editing, star_edit.h, on a level that had no AvPx data at all). Walks the file's chunks, each size checked against what is left before it
// is used (the file is hostile input): the file is one REBINFF2 holding exactly its own bytes; its chunks fill it exactly, one of them AVPXDATA; AVPXDATA's
// records fill it exactly, one of them AVPXSYST. Then that record's body is read by the game's own reader (avpx avpx/game/weather-water/star_system.h StarSystem::Read), and
// its system said: its name, its bodies, the one the map stands on, its clock's start and pace. With [bodies], the count must be that; with [start]
// (added 2026-12-12: Sky > Start the level's clock here), the clock's start must be that many hundredths of a system hour. Exit 0 only when every check holds.
// ring=<body>:<ring> (added 2026-12-30: a planet's ring), last or beside pace=: that body's ring must be this one, said as RingWords below says it, or none.

#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <string>
#include <vector>

#include "huffman.hpp"       // the game's own packing of a level (a stock level is packed, and a save keeps it so)
#include "star_system.h"
#include "checker_arguments.h"

// The game's memory call, which its packer (huffman.cpp, built in beside this) names; this program packs nothing, but the packer is in the same file as the
// unpacker, so it is given the game's own plain kind of it
extern "C" void *AllocMem(size_t size)
{
	return malloc(size);
}

namespace
{
	int checks = 0, failed = 0;

	void Check(bool good, char const *what)
	{
		checks++;
		failed += good ? 0 : 1;
		printf("%s  %s\n", good ? "  ok" : "  FAILED", what);
	}

	int SizeAt(unsigned char const *at)
	{
		return (int)((unsigned)at[0] | ((unsigned)at[1] << 8) | ((unsigned)at[2] << 16) | ((unsigned)at[3] << 24));
	}

	// The chunks in data[from, to), each a name and a size that fits what is left; false when the range isn't exactly a run of them. A NAME IS ANY 8
	// BYTES, as the game reads it (avpx win95/chunk.cpp keeps a chunk it doesn't know as a Miscellaneous_Chunk, by its size alone): Rebellion's own
	// Sulaco has one whose name isn't letters (28 00 00 00 00 00 00 00, 140 bytes, an object's parts), so a walk that asked for letters refused the
	// stock level and every save of it (found 2026-12-14). Only the sizes keep the walk inside the file; the names looked for are matched exactly
	struct Chunk
	{
		char name[9];
		size_t at;
		size_t size;
	};

	bool ChunksIn(std::vector<unsigned char> const &data, size_t from, size_t to, std::vector<Chunk> *out)
	{
		size_t at = from;

		while (at < to)
		{
			if (to - at < 12)
			{
				return false;
			}

			int const size = SizeAt(&data[at + 8]);

			if (size < 12 || (size_t)size > to - at)
			{
				return false;
			}

			Chunk chunk;

			memcpy(chunk.name, &data[at], 8);
			chunk.name[8] = 0;
			chunk.at = at;
			chunk.size = (size_t)size;
			out->push_back(chunk);
			at += (size_t)size;
		}

		return true;
	}

	// A body's ring in one word, every number the form shows: material,inner,outer,tilt,way,colour,brightness,density,bands,gaps; "none" for no ring
	std::string RingWords(StarSystem::Ring const &ring)
	{
		if (StarSystem::NoRing(ring))
		{
			return "none";
		}

		char numbers[200];

		snprintf(numbers, sizeof(numbers), ",%d,%d,%d,%d,%06X,%d,%d,%d,%d", ring.inner, ring.outer, ring.tilt, ring.tiltWay, (unsigned)ring.colour,
			ring.brightness, ring.density, ring.shown, ring.gapWidth);

		char const *const name = reinterpret_cast<char const *>(ring.material);

		return std::string(name, strnlen(name, sizeof(ring.material))) + numbers;
	}

	int Count(std::vector<Chunk> const &chunks, char const *name, Chunk *found)
	{
		int count = 0;

		for (Chunk const &chunk : chunks)
		{
			if (strcmp(chunk.name, name) == 0)
			{
				*found = chunk;
				count++;
			}
		}

		return count;
	}
}

int main(int argc, char **argv)
{
	// a word this checker does not take is refused before anything is opened (checker_arguments.h)
	{
		std::string const refused = checker_arguments::Refusal("verify_star_system", argc, argv, 8, {});

		if (!refused.empty())
		{
			printf("  FAILED  %s\n", refused.c_str());
			return 2;
		}
	}

	// field <body> <0|1> (added 2026-12-14): that body's magnetic field off or on (star system layout 5); a start of "-" isn't checked.
	// clouds <body> <strength> (added 2026-12-14): that body's cloud strength (layout 6); a field body of "-" isn't checked
	// pace=<n> (added 2026-12-14: Sky > Pace of the system...), last: the system's pace must be n real milliseconds a system hour
	int paceAsked = -1;

	// ring=<body>:<ring>, taken off the line first: a body's number (one digit) and the ring in RingWords' words
	std::string ringAsked;
	int ringBody = -1;

	if (argc >= 3 && strncmp(argv[argc - 1], "ring=", 5) == 0)
	{
		char const *const word = argv[argc - 1] + 5;

		if (word[0] < '0' || word[0] > '9' || word[1] != ':' || word[2] == 0)
		{
			printf("  FAILED  verify_star_system: ring=<body>:<ring>, the body one digit, not \"%s\"\n", argv[argc - 1]);
			return 2;
		}

		ringBody = word[0] - '0';
		ringAsked = word + 2;
		argc--;
	}

	// the number of a last word pace=<n> (2026-12-29), before the word is taken off the line (checker_arguments.h)
	for (std::string const &refused : {
		(argc >= 3 && strncmp(argv[argc - 1], "pace=", 5) == 0 ? checker_arguments::WholeNumberAfter("verify_star_system", argc, argv, argc - 1, 5, 0, 2147483647L) : std::string())
	})
	{
		if (!refused.empty())
		{
			printf("  FAILED  %s\n", refused.c_str());
			return 2;
		}
	}

	if (argc >= 3 && strncmp(argv[argc - 1], "pace=", 5) == 0)
	{
		paceAsked = atoi(argv[argc - 1] + 5);
		argc--;
	}

	// words it reads by meaning (2026-12-29), after the pace word is off the line: the counts and the body numbers are whole numbers, and "-" stands in for a start or a body that is not checked
	for (std::string const &refused : {
		checker_arguments::WholeNumber("verify_star_system", argc, argv, 2, 0, 1000),
		(argc > 3 && strcmp(argv[3], "-") != 0 ? checker_arguments::WholeNumber("verify_star_system", argc, argv, 3, -2147483647L, 2147483647L) : std::string()),
		(argc > 4 && strcmp(argv[4], "-") != 0 ? checker_arguments::WholeNumber("verify_star_system", argc, argv, 4, 0, 1000) : std::string()),
		(argc > 4 && strcmp(argv[4], "-") != 0 ? checker_arguments::WholeNumber("verify_star_system", argc, argv, 5, -2147483647L, 2147483647L) : std::string()),
		checker_arguments::WholeNumber("verify_star_system", argc, argv, 6, 0, 1000),
		checker_arguments::WholeNumber("verify_star_system", argc, argv, 7, -2147483647L, 2147483647L)
	})
	{
		if (!refused.empty())
		{
			printf("  FAILED  %s\n", refused.c_str());
			return 2;
		}
	}

	if (argc < 2 || argc > 8 || argc == 5 || argc == 7)
	{
		printf("usage: verify_star_system <level.rif> [bodies [start|- [field-body|- 0|1 [clouds-body strength]]]] [pace=<ms an hour>] [ring=<body>:<ring>|none]\n");
		return 2;
	}

	FILE *file = nullptr;

	if (fopen_s(&file, argv[1], "rb") != 0 || !file)
	{
		printf("can't open %s\n", argv[1]);
		return 2;
	}

	std::vector<unsigned char> data;
	unsigned char block[65536];
	size_t got = 0;

	while ((got = fread(block, 1, sizeof(block), file)) > 0 && data.size() < 256u * 1024u * 1024u)
	{
		data.insert(data.end(), block, block + got);
	}

	fclose(file);

	// A PACKED LEVEL (REBCRIF1, as the stock levels are and a save keeps them) is unpacked first, by the game's own unpacker, which refuses one it can't
	// unpack safely and wholly; the size its heading gives is asked first, at least a chunk's heading and at most 256 MB
	if (data.size() >= 8 && memcmp(data.data(), COMPRESSED_RIF_IDENTIFIER, 8) == 0)
	{
		int unpackedBytes = 0;

		if (data.size() >= sizeof(HuffmanPackage))
		{
			memcpy(&unpackedBytes, data.data() + offsetof(HuffmanPackage, UncompressedDataSize), sizeof(unpackedBytes));
		}

		char *const unpacked = (data.size() >= sizeof(HuffmanPackage) && unpackedBytes >= 12 && unpackedBytes <= 256 * 1024 * 1024) ?
			HuffmanDecompressChecked((HuffmanPackage const *)data.data(), (int)data.size()) : nullptr;

		Check(unpacked != nullptr, "the packed level is unpacked by the game's own unpacker");

		if (!unpacked)
		{
			return 1;
		}

		data.assign(unpacked, unpacked + unpackedBytes);
		free(unpacked);
	}

	std::vector<Chunk> top, inFile, inData;
	Chunk level = {}, avpx = {}, system = {};

	Check(ChunksIn(data, 0, data.size(), &top) && top.size() == 1 && strcmp(top[0].name, "REBINFF2") == 0 && top[0].size == data.size(),
		"the file is one REBINFF2, its size its own bytes");

	if (failed)
	{
		return 1;
	}

	level = top[0];
	Check(ChunksIn(data, level.at + 12, level.at + level.size, &inFile), "REBINFF2's chunks fill it exactly (every size right)");
	Check(Count(inFile, "AVPXDATA", &avpx) == 1, "it holds one AVPXDATA");

	if (failed)
	{
		return 1;
	}

	Check(ChunksIn(data, avpx.at + 12, avpx.at + avpx.size, &inData), "AVPXDATA's records fill it exactly (its size right)");
	Check(Count(inData, "AVPXSYST", &system) == 1, "AVPXDATA holds one AVPXSYST");

	if (failed)
	{
		return 1;
	}

	StarSystem::System read = {};
	StarSystem::Reading const reading = StarSystem::Read(&data[system.at + 12], (int)(system.size - 12), &read);

	Check(reading.read, "the game's own reader, StarSystem::Read, takes the AVPXSYST record");

	if (!reading.read)
	{
		printf("    its words: %s\n", reading.why ? reading.why : "");
		return 1;
	}

	printf("    the system \"%.*s\", %d bodies, the map standing on body %d, the clock starting at %d hundredths of a system hour, %d ms an hour\n",
		(int)StarSystem::kNameBytes, read.name, read.count, read.standsOn, read.start, read.pace);

	// the record's layout is the low half of its first number; Read has taken the record, so it is there. The one with rings is written only for a system that has one
	int const layout = SizeAt(&data[system.at + 12]) & 0xFFFF;
	bool anyRing = false;

	for (int i = 0; i < read.count && i < StarSystem::kMostBodies; i++)
	{
		StarSystem::Body const &body = read.bodies[i];

		anyRing = anyRing || !StarSystem::NoRing(body.ring);

		printf("    body %d \"%.*s\": kind %d, round %d, %d km, %d K, %d to %d thousand km, inclination %d, node %d, pulsar turns %d, beams %d, air %d, tint %06X, turn %d, real turn %d, day %d, field %d, strength %d, clouds %d\n", i,
			(int)StarSystem::kNameBytes, body.name, body.kind, body.parent, body.sizeKm, body.heat, body.closest, body.farthest, body.tilt, body.node,
			body.pulseTurns, body.beams, body.airKind, (unsigned)body.airTint, body.turn, body.realTurn, body.day, body.field, body.fieldStrength, body.cloudStrength);
	}

	printf("    the record's layout %d\n", layout);

	if (ringBody >= 0)
	{
		bool const there = ringBody < read.count && ringBody < StarSystem::kMostBodies;
		std::string const found = there ? RingWords(read.bodies[ringBody].ring) : std::string("no such body");

		printf("    body %d's ring: %s\n", ringBody, found.c_str());
		Check(found == ringAsked, "its body's ring is as the scene set it");
		Check(layout == (anyRing ? StarSystem::kRingLayout : StarSystem::kLayout), "its layout is the ring's only when a body has a ring");
	}

	if (argc >= 3)
	{
		Check(read.count == atoi(argv[2]), "it has as many bodies as the scene made");
	}

	if (argc >= 4 && strcmp(argv[3], "-") != 0)
	{
		Check(read.start == atoi(argv[3]), "its clock starts where the scene set it");
	}

	if (argc >= 6 && strcmp(argv[4], "-") != 0)
	{
		int const which = atoi(argv[4]);

		Check(which >= 0 && which < read.count && which < StarSystem::kMostBodies && read.bodies[which].field == atoi(argv[5]),
			"its body's magnetic field is as the scene set it (on 1, off 0)");
	}

	if (argc == 8)
	{
		int const which = atoi(argv[6]);

		Check(which >= 0 && which < read.count && which < StarSystem::kMostBodies && read.bodies[which].cloudStrength == atoi(argv[7]),
			"its body's cloud strength is as the scene set it");
	}

	if (paceAsked >= 0)
	{
		Check(read.pace == paceAsked, "its pace is as the scene asked (real milliseconds a system hour)");
	}

	printf("%d checks, %d failed\n", checks, failed);
	return failed == 0 ? 0 : 1;
}
