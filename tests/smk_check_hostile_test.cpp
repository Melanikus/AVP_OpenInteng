// smk_check_hostile_test.cpp: model::SmkFile_Check (openinteng/engine/model/smk_header.cpp) given crafted films, each in a buffer of exactly its own size (new[]), so a read one byte
// past the film is the address sanitizer's report (run-units-asan.sh) and a refusal says why in words: one case for each of its in-bounds guards. The Video mode checks
// every film it saves with it, read back from the disk (the owner's Blind Melon film, 2026-11-30). Written 2026-11-30 by Melanikus (Drake) for AVP_OpenInteng, in his
// review of vasquez-filmsave 912294c2 (SHOULD 1: the save's own test pinned four of the walk's refusals and none of its guards), folded in by Melanikus (Vasquez).
// AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code". A positive control was measured in that review: with a compressed packet's least cut from 8
// to 4, the sanitizer reports a heap-buffer-overflow in U32.
#include <stdio.h>
#include <string.h>

#include <string>
#include <vector>

#include "smk_header.h"

static int checks = 0, failed = 0;

static void Check(bool good, std::string const &what)
{
	checks++;

	if (!good)
	{
		failed++;
	}

	printf("%s %s\n", good ? "ok    " : "FAILED", what.c_str());
}

static void Put32(std::vector<uint8_t> *b, size_t at, uint32_t v)
{
	(*b)[at] = (uint8_t)v;
	(*b)[at + 1] = (uint8_t)(v >> 8);
	(*b)[at + 2] = (uint8_t)(v >> 16);
	(*b)[at + 3] = (uint8_t)(v >> 24);
}

// A film: the header, the frame sizes, the frame types, trees of `trees` bytes (zeros), then the frames' bytes as given. track0: 0 none, 1 plain, 2 compressed
static std::vector<uint8_t> Film(std::vector<std::vector<uint8_t>> const &frames, std::vector<uint8_t> const &types, int track0, uint32_t largest, uint32_t flags = 0,
	uint32_t treesField = 0, size_t treeBytes = 0, uint32_t headerFrames = 0)
{
	std::vector<uint8_t> b(104, 0);

	memcpy(b.data(), "SMK2", 4);
	Put32(&b, 4, 128);
	Put32(&b, 8, 96);
	Put32(&b, 12, headerFrames ? headerFrames : (uint32_t)frames.size() - ((flags & 1) ? 1 : 0));
	Put32(&b, 16, 66);
	Put32(&b, 20, flags);
	Put32(&b, 24, largest);
	Put32(&b, 52, treesField);
	Put32(&b, 72, track0 == 0 ? 0 : (track0 == 1 ? 0x40000000u : 0xC0000000u) | 22050u);

	for (auto const &f : frames)
	{
		size_t const at = b.size();

		b.resize(at + 4);
		Put32(&b, at, (uint32_t)f.size());
	}

	b.insert(b.end(), types.begin(), types.end());
	b.resize(b.size() + treeBytes, 0);

	for (auto const &f : frames)
	{
		b.insert(b.end(), f.begin(), f.end());
	}

	return b;
}

// a sound packet: its length (counting its 4), then for a compressed one the unpacked size, then `body` bytes
static std::vector<uint8_t> Packet(uint32_t lengthField, int compressedUnpacked, size_t body)
{
	std::vector<uint8_t> p(4, 0);

	Put32(&p, 0, lengthField);

	if (compressedUnpacked >= 0)
	{
		p.resize(8);
		Put32(&p, 4, (uint32_t)compressedUnpacked);
	}

	p.resize(p.size() + body, 0x80);
	return p;
}

static std::vector<uint8_t> Cat(std::vector<uint8_t> a, std::vector<uint8_t> const &b)
{
	a.insert(a.end(), b.begin(), b.end());
	return a;
}

// The film checked from a buffer of exactly its size
static bool Run(std::vector<uint8_t> const &film, model::SmkContents *got, std::string *why)
{
	uint8_t *const exact = new uint8_t[film.size() ? film.size() : 1];

	if (!film.empty())
	{
		memcpy(exact, film.data(), film.size());
	}

	bool const taken = model::SmkFile_Check(film.empty() ? nullptr : exact, film.size(), got, why);

	delete[] exact;
	return taken;
}

static void Refused(std::vector<uint8_t> const &film, char const *wanted, std::string const &what)
{
	model::SmkContents got;
	std::string why;
	bool const taken = Run(film, &got, &why);

	Check(!taken && why.find(wanted) != std::string::npos, what + ": \"" + why + "\"");
}

int main()
{
	std::vector<uint8_t> const picture(6, 0x11);

	// 0. THE CONTROL: a whole film is taken, its sound counted (plain and compressed), a ring frame read and not counted as a frame
	{
		model::SmkContents got;
		std::string why;
		std::vector<uint8_t> const f1 = Cat(Packet(14, -1, 10), picture);
		// (a frame's size keeps its low two bits for flags, so every frame is a whole 4 bytes: 8 + 9 + 7 = 24)
		std::vector<uint8_t> const f2 = Cat(Cat({ 2, 1, 2, 3, 4, 5, 6, 7 }, Packet(9, -1, 5)), std::vector<uint8_t>(7, 0x11));   // a palette of 8 bytes (2 x 4), then 5 of sound
		bool taken = Run(Film({ f1, f2 }, { 2, 3 }, 1, 100), &got, &why);

		Check(taken && got.frames == 2 && got.soundPackets == 2 && got.soundBytes == 15,
			"control: 2 frames, palette + plain sound, taken: frames " + std::to_string(got.frames) + ", sound " + std::to_string(got.soundBytes) + " (" + why + ")");

		got = model::SmkContents();
		taken = Run(Film({ Cat(Packet(12, 40, 4), std::vector<uint8_t>(8, 0x11)) }, { 2 }, 2, 100), &got, &why);
		Check(taken && got.soundBytes == 40, "control: compressed sound counts its unpacked 40 (" + std::to_string(got.soundBytes) + ", " + why + ")");

		got = model::SmkContents();
		taken = Run(Film({ f1, f1 }, { 2, 2 }, 1, 100, 1), &got, &why);
		Check(taken && got.frames == 1, "control: a ring frame (flags 1) is read, the film's frames stay 1 (" + std::to_string(got.frames) + ", " + why + ")");

		got = model::SmkContents();
		taken = Run(Film({ f1 }, { 2 }, 1, 100, 0, 7, 7), &got, &why);
		Check(taken, "control: 7 bytes of trees are stepped over (" + why + ")");
	}

	// 1. THE TABLES: trees said to be 4 GB
	Refused(Film({ picture }, { 0 }, 0, 0, 0, 0xFFFFFFFFu, 0), "frame table and trees", "trees of 0xFFFFFFFF bytes");

	// 2. A FRAME SIZE THAT WOULD WRAP 32-BIT SUMS: 0xFFFFFFFC from inside the file
	{
		std::vector<uint8_t> film = Film({ picture }, { 0 }, 0, 0);

		Put32(&film, 104, 0xFFFFFFFCu);
		Refused(film, "runs past the file's end", "frame size 0xFFFFFFFC (wraps in 32 bits)");
	}

	// 3. PALETTES: an empty frame with the palette bit; a palette of length byte 0; a palette longer than its frame; each the film's last frame
	Refused(Film({ {} }, { 1 }, 0, 0), "palette runs past", "palette bit on a frame of 0 bytes");
	Refused(Film({ { 0, 9, 9, 9 } }, { 1 }, 0, 0), "palette runs past", "palette length byte 0");
	Refused(Film({ { 0xFF, 1, 2, 3 } }, { 1 }, 0, 0), "palette runs past", "palette 1020 bytes in a frame of 4");

	// 4. SOUND: a packet for a track the header lacks; a packet's length cut by the frame's end (2 bytes left); a compressed packet saying 4 (under its 8), at
	// the file's end; a packet saying 3 (under its own 4); a packet longer than its frame; a packet unpacking past the track's largest
	Refused(Film({ Cat(Packet(14, -1, 10), picture) }, { 4 }, 1, 100), "which the header has none of", "a packet for track 1, which isn't there");
	Refused(Film({ { 14, 0 } }, { 2 }, 1, 100), "runs past the frame", "a packet's length cut short at the file's end");
	Refused(Film({ { 4, 0, 0, 0 } }, { 2 }, 2, 100), "says 4 bytes", "compressed packet saying 4 at the file's end (its unpacked size would be read past it)");
	Refused(Film({ Cat({ 3, 0, 0, 0 }, picture) }, { 2 }, 1, 100), "says 3 bytes", "plain packet saying 3, under its own 4");
	Refused(Film({ Cat(Packet(0x7FFFFFFFu, -1, 10), picture) }, { 2 }, 1, 100), "frame can't hold", "packet saying 2 GB");
	Refused(Film({ Cat(Packet(14, -1, 10), picture) }, { 2 }, 1, 9), "more than the film's largest", "10 bytes of sound, the header's largest 9");
	Refused(Film({ Cat(Packet(12, 1000, 4), picture) }, { 2 }, 2, 100), "more than the film's largest", "compressed packet unpacking to 1000, largest 100");

	// 5. THE END: a byte past the last frame; the header saying a frame more than the tables hold; the header alone; nothing
	Refused(Cat(Film({ Cat(Packet(14, -1, 10), picture) }, { 2 }, 1, 100), { 0 }), "past its last frame", "a byte past the last frame");
	Refused(Film({ Cat(Packet(14, -1, 10), picture) }, { 2 }, 1, 100, 0, 0, 0, 2), "", "header says 2 frames, tables hold 1");
	Refused(std::vector<uint8_t>(103, 0), "too short", "103 bytes");
	Refused(std::vector<uint8_t>(), "too short", "no bytes");

	printf("%d checks, %d failed\n", checks, failed);
	return failed == 0 ? 0 : 1;
}
