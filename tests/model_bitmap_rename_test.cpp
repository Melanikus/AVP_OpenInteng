// The test for a picture's name changed in a level's BMPNAMES list (openinteng/engine/model/bitmap_add.h BitmapRename_InImage: Texture Map's Rename texture... and
// Replace texture..., AvP-docs director/design-vasquez-bitmaps-rename-replace.md). Written 2026-11-27 by Melanikus (Vasquez) for AVP_OpenInteng.
// AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
// As model_bitmap_add_test: each level is made by hand, chunk by chunk, and what comes back is compared with the level made by hand WITH the new name, byte for
// byte, so every size, the entry's five numbers (kept), the name's zeros, and every byte that mustn't move are checked at once.
//   (1) the first of three entries renamed: its numbers kept (index 1, flags, version, priority, size word), the others and BMNAMVER as they were
//   (2) the last one renamed, to a longer name (16 letters: four zeros) and to a shorter one (15 letters: one zero)
//   (3) the name compared in any capitals, as the game compares names: "custom\test\wall01.rim" finds "Custom\Test\Wall01.RIM"
//   (4) refused, nothing given back (the words saying why): a name not in the list; a new name the list has already (in other capitals); the same name
//       again; a new name going up a folder, or with a zero in it; no REBENVDT; no BMPNAMES; two BMPNAMES; a count word's top bits set; an entry name with
//       no end; the file's own size wrong; no bytes; no room for the answer
//   (5) the list's entries by the same walk
//   (6) Texture Map's current texture to its entry (BitmapList_EntryAt: exactly one entry with that index, none guessed between two), the size word's sides
//       (BitmapList_SizeOf, read as 32 bits), and the short name Rename's box starts with (BitmapList_ShortName)
// RED FIRST: before BitmapRename_InImage, this doesn't build.

#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include <string>
#include <vector>

#include "bitmap_add.h"

using namespace model;

typedef std::vector<char> Bytes;

static int checksFailed = 0;

static void Check(bool good, std::string const &what)
{
	printf("  %s  %s\n", good ? "ok" : "FAILED", what.c_str());

	if (!good)
	{
		checksFailed++;
	}
}

static void AddInt(Bytes *bytes, int32_t value)
{
	char raw[4];

	memcpy(raw, &value, 4);
	bytes->insert(bytes->end(), raw, raw + 4);
}

static Bytes Join(std::vector<Bytes> const &parts)
{
	Bytes all;

	for (Bytes const &part : parts)
	{
		all.insert(all.end(), part.begin(), part.end());
	}

	return all;
}

// A whole chunk: its 8-letter name, its size (these 12 bytes too), then the payload
static Bytes Chunk(char const *name, Bytes const &payload)
{
	Bytes chunk(name, name + 8);

	AddInt(&chunk, (int32_t)(12 + payload.size()));
	chunk.insert(chunk.end(), payload.begin(), payload.end());
	return chunk;
}

static Bytes Number(int32_t value)
{
	Bytes bytes;

	AddInt(&bytes, value);
	return bytes;
}

// One entry as the game writes it: five numbers, the name, its zero and zeros to a multiple of 4 (written out here on its own, not taken from the code tested)
static Bytes Entry(int32_t flags, int32_t index, int32_t d1, int32_t priority, int32_t size, std::string const &name)
{
	Bytes entry;

	AddInt(&entry, flags);
	AddInt(&entry, index);
	AddInt(&entry, d1);
	AddInt(&entry, priority);
	AddInt(&entry, size);
	entry.insert(entry.end(), name.begin(), name.end());

	size_t const zeros = name.size() % 4 == 0 ? 4 : 4 - name.size() % 4;

	entry.insert(entry.end(), zeros, 0);
	return entry;
}

static Bytes List(int32_t word, std::vector<Bytes> const &entries)
{
	return Chunk("BMPNAMES", Join({ Number(word), Join(entries) }));
}

static Bytes Level(std::vector<Bytes> const &top)
{
	return Chunk("REBINFF2", Join(top));
}

static void Refused(Bytes const &image, std::string const &oldName, std::string const &newName, BitmapRenameResult wanted, std::string const &what)
{
	Bytes out(3, 'x');
	std::string why;
	BitmapRenameResult const got = BitmapRename_InImage(image, oldName, newName, &out, &why);

	Check(got == wanted && out.empty() && !why.empty(), "(4) refused, " + what + ": " + BitmapRenameResultWords(got) + " (" + why + "), nothing given back");
}

int main()
{
	std::string const wall = "Custom\\Test\\Wall01.RIM";   // 22 letters: two zeros
	Bytes const floor = Entry(0x0100010C, 1, (3 << 8) | 1, 6, (128 << 16) | 128, "Envrnmts\\Test\\Floor.RIM");
	Bytes const frame = Entry(0x0100010C, 5, 6 << 8, 6, (121 << 16) | 128, "Envrnmts\\Test\\Frame & Panels.RIM");
	Bytes const own = Entry(0x0100010C, 6, 7 << 8, 6, (64 << 16) | 128, wall);
	Bytes const before = Chunk("OTHERCHK", { 1, 2, 3, 4 });
	Bytes const acoustics = Chunk("ENVACOUS", { 9, 9, 9, 9, 9, 9, 9, 9 });
	Bytes const after = Chunk("RBOBJECT", Chunk("OBJHEAD1", Bytes(64, 'o')));
	auto levelOf = [&](std::vector<Bytes> const &entries) {
		return Level({ before, Chunk("REBENVDT", Join({ List((int32_t)entries.size(), entries), Chunk("BMNAMVER", Number(8)), acoustics })), after });
	};
	Bytes const level = levelOf({ floor, frame, own });
	Bytes out;
	std::string why;

	// ---- (1) the first entry renamed: its five numbers kept
	puts("Renamed:");
	std::string const floorNew = "Custom\\Test\\Floor_own.RIM";   // 25 letters: three zeros
	BitmapRenameResult const first = BitmapRename_InImage(level, "Envrnmts\\Test\\Floor.RIM", floorNew, &out, &why);
	Bytes const firstWanted = levelOf({ Entry(0x0100010C, 1, (3 << 8) | 1, 6, (128 << 16) | 128, floorNew), frame, own });

	Check(first == BitmapRenameResult::Renamed, std::string("(1) renamed (") + BitmapRenameResultWords(first) + ", " + why + ")");
	Check(out == firstWanted, "(1) the level's bytes are the hand-made level with the new name, its index, flags, version, priority and size word kept, byte for byte (" +
		std::to_string(out.size()) + " of " + std::to_string(firstWanted.size()) + ")");

	// ---- (2) the last entry, to a longer name and a shorter one (the zeros after each)
	std::string const sixteen = "Custom\\Te\\A1.RIM";   // 16 letters: four zeros
	std::string const fifteen = "Custom\\Te\\A.RIM";    // 15 letters: one zero

	Check(sixteen.size() == 16 && fifteen.size() == 15, "(2) the names are 16 and 15 letters");
	Check(BitmapRename_InImage(level, wall, sixteen, &out, &why) == BitmapRenameResult::Renamed &&
		out == levelOf({ floor, frame, Entry(0x0100010C, 6, 7 << 8, 6, (64 << 16) | 128, sixteen) }), "(2) the last entry renamed to 16 letters: four zeros after it, byte for byte");
	Check(BitmapRename_InImage(level, wall, fifteen, &out, &why) == BitmapRenameResult::Renamed &&
		out == levelOf({ floor, frame, Entry(0x0100010C, 6, 7 << 8, 6, (64 << 16) | 128, fifteen) }), "(2) and to 15 letters: one zero, byte for byte");

	// ---- (3) any capitals, as the game compares names
	Check(BitmapRename_InImage(level, "custom\\test\\wall01.rim", sixteen, &out, &why) == BitmapRenameResult::Renamed &&
		out == levelOf({ floor, frame, Entry(0x0100010C, 6, 7 << 8, 6, (64 << 16) | 128, sixteen) }), "(3) the old name found in other capitals");

	// ---- (4) refused
	puts("Refused:");
	Refused(level, "Custom\\Test\\Nothing.RIM", sixteen, BitmapRenameResult::NotInList, "a name not in the list");
	Refused(level, wall, "envrnmts\\test\\FLOOR.rim", BitmapRenameResult::NameInList, "a new name the list has already, in other capitals");
	Refused(level, wall, "CUSTOM\\TEST\\WALL01.RIM", BitmapRenameResult::NameInList, "the same name again (in other capitals)");
	Refused(level, wall, "Custom\\..\\Wall01.RIM", BitmapRenameResult::BadCall, "a new name going up a folder");
	Refused(level, wall, std::string("Custom\\A\0B.RIM", 15), BitmapRenameResult::BadCall, "a new name with a zero in it");
	Refused(Level({ before, after }), wall, sixteen, BitmapRenameResult::NoPictureList, "no REBENVDT");
	Refused(Level({ before, Chunk("REBENVDT", acoustics), after }), wall, sixteen, BitmapRenameResult::NoPictureList, "no BMPNAMES");
	Refused(Level({ Chunk("REBENVDT", Join({ List(1, { own }), List(1, { floor }) })) }), wall, sixteen, BitmapRenameResult::Unusual, "two BMPNAMES");
	Refused(Level({ Chunk("REBENVDT", List((1 << 16) | 1, { own })) }), wall, sixteen, BitmapRenameResult::Unusual, "a count word's top bits set");

	Bytes noEnd = Level({ Chunk("REBENVDT", List(1, { Join({ Number(0x0100010C), Number(1), Number(0), Number(6), Number(0), Bytes(8, 'n') }) })) });

	Refused(noEnd, wall, sixteen, BitmapRenameResult::CantWalk, "an entry name with no end");

	Bytes wrongSize = level;
	int32_t const lie = (int32_t)wrongSize.size() + 4;

	memcpy(wrongSize.data() + 8, &lie, 4);
	Refused(wrongSize, wall, sixteen, BitmapRenameResult::CantWalk, "the file's own size wrong");
	Refused(Bytes(), wall, sixteen, BitmapRenameResult::CantWalk, "no bytes");

	why.clear();
	Check(BitmapRename_InImage(level, wall, sixteen, nullptr, &why) == BitmapRenameResult::BadCall && !why.empty(), "(4) refused, no room for the answer");

	// ---- (5) the list's entries, read by the same walk: each name, index and size word, in order; nothing for a list it can't walk
	puts("Entries:");
	std::vector<BitmapListEntry> entries;

	Check(BitmapList_Entries(level, &entries) && entries.size() == 3 && entries[0].name == "Envrnmts\\Test\\Floor.RIM" && entries[0].index == 1 &&
		entries[0].sizeWord == ((128 << 16) | 128) && entries[1].name == "Envrnmts\\Test\\Frame & Panels.RIM" && entries[1].index == 5 && entries[2].name == wall &&
		entries[2].index == 6 && entries[2].sizeWord == ((64 << 16) | 128), "(5) the three entries: names, indices 1, 5, 6, and size words");
	Check(!BitmapList_Entries(noEnd, &entries) && entries.empty() && !BitmapList_Entries(Bytes(), &entries) && !BitmapList_Entries(level, nullptr),
		"(5) a list it can't walk, no bytes, no room: false, nothing given");

	// ---- (6) Texture Map's current texture to its entry (Rename / Replace texture...): by its picture number, exactly one entry holding it; the size word's sides;
	// the short name the Rename box starts with
	puts("Current entry:");
	BitmapListEntry at;

	Check(BitmapList_Entries(level, &entries) && BitmapList_EntryAt(entries, 5, &at) && at.name == "Envrnmts\\Test\\Frame & Panels.RIM" && at.index == 5,
		"(6) the entry with index 5: Frame & Panels");
	Check(!BitmapList_EntryAt(entries, 2, &at) && !BitmapList_EntryAt(entries, -1, &at) && !BitmapList_EntryAt(entries, 5, nullptr),
		"(6) an index no entry holds (2, -1), or no room for the answer: false");

	std::vector<BitmapListEntry> twice = entries;

	twice.push_back(entries[1]);
	twice.back().name = "Envrnmts\\Test\\Other.RIM";
	Check(!BitmapList_EntryAt(twice, 5, &at) && BitmapList_EntryAt(twice, 6, &at) && at.name == wall,
		"(6) two entries holding index 5: false, neither guessed; index 6, still one: found");

	uint32_t width = 0, height = 0;

	BitmapList_SizeOf((121 << 16) | 128, &width, &height);
	Check(width == 128 && height == 121, "(6) the size word (121 << 16) | 128: 128 x 121 (" + std::to_string(width) + " x " + std::to_string(height) + ")");
	BitmapList_SizeOf((int32_t)0xffff0010u, &width, &height);
	Check(width == 16 && height == 65535, "(6) a word with its top bit set: 16 x 65535, read as its 32 bits, never as a sign");
	Check(BitmapList_ShortName("Custom\\lvl\\Wall.RIM") == "Wall" && BitmapList_ShortName("Envrnmts/Test/Floor.RIM") == "Floor" &&
		BitmapList_ShortName("a.b.RIM") == "a.b" && BitmapList_ShortName("NoEnding") == "NoEnding" && BitmapList_ShortName("x\\.RIM") == ".RIM" &&
		BitmapList_ShortName("") == "", "(6) the short name: the last part without its ending, either slash; a name that is only an ending kept whole");

	printf(checksFailed ? "SOME CHECKS FAILED: %d\n" : "All checks passed\n", checksFailed);
	return checksFailed ? 1 : 0;
}
