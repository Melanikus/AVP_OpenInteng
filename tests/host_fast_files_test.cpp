// The test for FAST FILES (openinteng/engine/files/fast_files.h): the unpacking of the game's textures from its packs into loose files. Written 2026-12-18 for AVP_OpenInteng. AVP_OpenInteng's
// own code: see License.txt, "AVP_OpenInteng's own code".
//   (1) the name rule: what a member may be called (graphics\ in front, .RIM at the end, the game's own rule for the middle), and each hostile name refused with a reason
//   (2) reading a pack: the good one's members and places; every hostile pack refused or its member left out, in words (not a pack, another version, a heading longer than
//       the file, too many files, a name with no end, a member past the pack's end, a name that goes up a folder, a picture of no bytes)
//   (3) the plan on a folder of copies: what is to be written, what is there with the same bytes, what conflicts (a loose file of other bytes, two packs with one path in
//       other capitals and slashes), what the level names (this level), and the words that say it before anything is written
//   (4) the run: every picture written once, byte for byte, no temp file left; again, all skipped; each of the four answers (use left, use right with the old file kept as
//       .bak, rename, overwrite for all) and cancel; a picture the reader refuses is refused and leaves nothing; a disk that would be left short refuses; a link on the way refuses;
//       nothing is made outside graphics\; the PNG beside each RIM
// All on copies in a folder of the test's own, never the game's.
#include <windows.h>

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <filesystem>
#include <string>
#include <vector>

#include "fast_files.h"
#include "make_junction.h"   // a junction made without a shell (no command line, a buffer of a fixed size)

using namespace host;

static int checks = 0;
static int checksFailed = 0;

static void Check(bool good, std::string const &what)
{
	checks++;
	checksFailed += good ? 0 : 1;
	printf("  %s  %s\n", good ? "ok" : "FAILED", what.c_str());
}

static void PutLittleEnd(std::vector<uint8_t> *to, uint32_t value)
{
	for (int i = 0; i < 4; i++)
	{
		to->push_back((uint8_t)(value >> (8 * i)));
	}
}

struct Entry
{
	std::string name;
	std::vector<uint8_t> bytes;
};

// A pack as the game's FF_Open reads it: RFFL, version 0, the count, the heading's size, the data's size, then each file's place and size and its name (a NUL and padding to
// 4), then the data (each member's bytes padded to 4)
static std::vector<uint8_t> MakePack(std::vector<Entry> const &entries)
{
	std::vector<uint8_t> heading;
	std::vector<uint8_t> data;

	for (Entry const &entry : entries)
	{
		PutLittleEnd(&heading, (uint32_t)data.size());
		PutLittleEnd(&heading, (uint32_t)entry.bytes.size());
		heading.insert(heading.end(), entry.name.begin(), entry.name.end());

		size_t const block = (entry.name.size() + 4) & ~(size_t)3;

		heading.insert(heading.end(), block - entry.name.size(), 0);
		data.insert(data.end(), entry.bytes.begin(), entry.bytes.end());
		data.insert(data.end(), ((entry.bytes.size() + 3) & ~(size_t)3) - entry.bytes.size(), 0);
	}

	std::vector<uint8_t> pack = { 'R', 'F', 'F', 'L' };

	PutLittleEnd(&pack, 0);
	PutLittleEnd(&pack, (uint32_t)entries.size());
	PutLittleEnd(&pack, (uint32_t)heading.size());
	PutLittleEnd(&pack, (uint32_t)data.size());
	pack.insert(pack.end(), heading.begin(), heading.end());
	pack.insert(pack.end(), data.begin(), data.end());
	return pack;
}

// A "RIM" for this test: the stand-in reader takes a file that starts with RIMOK
static std::vector<uint8_t> Rim(std::string const &words)
{
	std::string const text = "RIMOK" + words;

	return std::vector<uint8_t>(text.begin(), text.end());
}

// The test's own file helpers (named apart from Windows' ReadFile and WriteFile, which take a handle: a reader of this file never takes one for the other)
static void PutTestFile(std::string const &path, std::vector<uint8_t> const &bytes)
{
	std::filesystem::create_directories(std::filesystem::path(path).parent_path());
	FILE *file = fopen(path.c_str(), "wb");

	if (file)
	{
		fwrite(bytes.data(), 1, bytes.size(), file);
		fclose(file);
	}
}

static std::vector<uint8_t> BytesOfFile(std::string const &path)
{
	std::vector<uint8_t> bytes;
	FILE *file = fopen(path.c_str(), "rb");

	if (file)
	{
		int c;

		while ((c = fgetc(file)) != EOF)
		{
			bytes.push_back((uint8_t)c);
		}

		fclose(file);
	}

	return bytes;
}

// The temporary folder as Windows gives it (GetTempPathA: TMP, then TEMP, then the user's own folder), with no backslash at its end: the same folder, in the same
// letters, as Fast Files' own TempRoot (fast_files.cpp: GetTempPathW, made narrow in the computer's code page), which makes its look copies there. The test's
// folder of copies is made there too. "." when Windows gives none. (Changed 2026-12-19: the test read the TEMP variable itself, which is not the folder Windows
// gives when TMP is set, and which reached the junction's command line below.)
static std::string TempFolder()
{
	char temp[MAX_PATH + 2] = "";
	DWORD const length = GetTempPathA(MAX_PATH, temp);
	std::string folder = length > 0 && length < MAX_PATH ? std::string(temp) : std::string(".");

	while (folder.size() > 1 && (folder.back() == '\\' || folder.back() == '/'))
	{
		folder.pop_back();
	}

	return folder;
}

static bool Exists(std::string const &path)
{
	return GetFileAttributesA(path.c_str()) != INVALID_FILE_ATTRIBUTES;
}

// the files under a folder whose name has this in it (a temp file left behind)
static size_t Count(std::string const &folder, std::string const &part)
{
	size_t n = 0;

	if (!std::filesystem::exists(folder))
	{
		return 0;
	}

	for (auto const &each : std::filesystem::recursive_directory_iterator(folder))
	{
		n += each.path().filename().string().find(part) != std::string::npos ? 1 : 0;
	}

	return n;
}

// every path the reader was asked to decode, and (when set) a handle held on a temp file being written so that its final move fails
static std::vector<std::string> decoded;
static bool lockTheWrittenCopy = false;
static HANDLE lockedCopy = INVALID_HANDLE_VALUE;

static FastFileEnv TestEnv(uint64_t *free)
{
	FastFileEnv env;

	env.decode = [](std::string const &path, bool) {
		FastFileLook look;
		std::vector<uint8_t> const bytes = BytesOfFile(path);

		decoded.push_back(path);

		if (lockTheWrittenCopy && path.find(".part-") != std::string::npos && lockedCopy == INVALID_HANDLE_VALUE)
		{
			lockedCopy = CreateFileA(path.c_str(), GENERIC_READ, 0, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);   // no sharing: the move of this file will fail
		}

		look.ok = bytes.size() >= 5 && memcmp(bytes.data(), "RIMOK", 5) == 0;
		look.why = look.ok ? "" : "no RIMOK at its start";
		look.width = 4;
		look.height = 4;
		look.bgra.assign(64, 0x80);
		return look;
	};
	env.freeBytes = [free](std::string const &) { return *free; };
	env.stamp = [] { return std::string("20261218-120000"); };
	env.encodePng = [](FastFileLook const &, std::vector<uint8_t> *png, std::string *) {
		*png = { 'P', 'N', 'G' };
		return true;
	};
	return env;
}

static void RunAll(FastFileRun *run, std::vector<FastFileChoice> const &answers, size_t *asked)
{
	*asked = 0;

	for (int guard = 0; guard < 100000; guard++)
	{
		FastFileRun::Step const step = run->Next();

		if (step == FastFileRun::Step::Done)
		{
			return;
		}

		if (step == FastFileRun::Step::Asking)
		{
			run->Answer(*asked < answers.size() ? answers[*asked] : FastFileChoice::UseLeft);
			(*asked)++;
		}
	}
}

int main()
{
	// PART 1: THE NAME RULE
	printf("Part 1: the name rule\n");

	for (char const *good : { "graphics\\Common\\aa_font.RIM", "graphics/Envrnmts/Derelict/Hive01_Normal.rim", "GRAPHICS\\Frame & Panels.RIM", "graphics\\Pipe01-04@256.RIM" })
	{
		Check(FastFile_NameWhy(good).empty(), std::string("a name that passes: ") + good);
	}

	struct Bad
	{
		std::string name;
		char const *about;
	};

	std::vector<Bad> const bad = {
		{ "", "empty" },
		{ "graphics\\..\\..\\evil.RIM", "goes up a folder" },
		{ "..\\graphics\\a.RIM", "starts by going up" },
		{ "\\graphics\\a.RIM", "starts with a slash" },
		{ "graphics\\a.RIMX", "ends in something else" },
		{ "graphics\\a.wav", "a sound" },
		{ "graphics\\a:b.RIM", "a colon" },
		{ "C:\\graphics\\a.RIM", "a drive" },
		{ "graphics\\\\a.RIM", "an empty part" },
		{ "graphics\\CON.RIM", "a device's name" },
		{ "graphics\\a \\b.RIM", "a part ending in a space" },
		{ "graphics\\a*b.RIM", "a wild card" },
		{ std::string("graphics\\a") + (char)1 + "b.RIM", "a control letter" },
		{ std::string("graphics\\a") + (char)0xe9 + ".RIM", "a letter past ASCII" },
		{ "graphics\\" + std::string(300, 'a') + ".RIM", "too long" },
		{ "graphics.RIM", "no folder part" },
		{ "graphicsx\\a.RIM", "another folder's name" },
	};

	for (Bad const &one : bad)
	{
		Check(!FastFile_NameWhy(one.name).empty(), std::string("a name refused: ") + one.about);
	}

	// PART 2: READING A PACK
	printf("Part 2: reading a pack\n");

	{
		std::vector<Entry> const entries = { { "graphics\\Common\\a.RIM", Rim("one") }, { "graphics\\Common\\b.RIM", Rim("two") }, { "sound\\x.wav", { 1, 2, 3 } } };
		std::vector<uint8_t> const pack = MakePack(entries);
		FastFilePack read;
		std::string why;

		Check(FastFile_ParsePack("Tex1.FFL", pack, &read, &why) && read.rims.size() == 2 && read.others == 1 && read.refused.empty(), "a good pack: two pictures and one other");

		bool same = read.rims.size() == 2;

		for (size_t i = 0; same && i < 2; i++)
		{
			same = std::vector<uint8_t>(pack.begin() + (std::ptrdiff_t)read.rims[i].offset, pack.begin() + (std::ptrdiff_t)(read.rims[i].offset + read.rims[i].size)) == entries[i].bytes;
		}

		Check(same, "each picture's place and size give back its bytes");
	}

	{
		FastFilePack read;
		std::string why;
		std::vector<uint8_t> text = { 'c', 'o', 'm', 'm', 'o', 'n', '.', 'f', 'f', 'l', ' ', 't', 'e', 'x', 't', ' ', 'o', 'f', ' ', 'a', ' ', 'l', 'i', 's', 't', '.', '.', '.', '.', '.' };

		Check(!FastFile_ParsePack("common.ffl", text, &read, &why) && why.find("RFFL") != std::string::npos, "common.ffl (not a pack): refused, in words: " + why);
		Check(!FastFile_ParsePack("tiny.ffl", { 'R', 'F', 'F', 'L' }, &read, &why), "a file shorter than a heading: refused");

		std::vector<uint8_t> pack = MakePack({ { "graphics\\a.RIM", Rim("x") } });
		std::vector<uint8_t> changed = pack;

		changed[4] = 1;
		Check(!FastFile_ParsePack("v1.ffl", changed, &read, &why) && why.find("version 1") != std::string::npos, "another version: refused: " + why);

		changed = pack;
		changed[12] = 0xff;
		changed[13] = 0xff;
		changed[14] = 0xff;
		changed[15] = 0x7f;
		Check(!FastFile_ParsePack("long.ffl", changed, &read, &why) && why.find("longer than the file") != std::string::npos, "a heading longer than the file: refused: " + why);

		changed = pack;
		changed[8] = 0xff;
		changed[9] = 0xff;
		changed[10] = 0xff;
		changed[11] = 0xff;
		Check(!FastFile_ParsePack("many.ffl", changed, &read, &why), "billions of files claimed: refused: " + why);

		changed = pack;
		changed[8] = 50;
		Check(!FastFile_ParsePack("short.ffl", changed, &read, &why), "more files claimed than the heading holds: refused: " + why);

		// a name with no end inside the heading: the NUL made a letter
		changed = pack;

		for (size_t i = 28; i < 20 + 4 + 8 + 20 && i < changed.size(); i++)
		{
			changed[i] = changed[i] == 0 ? 'z' : changed[i];
		}

		Check(!FastFile_ParsePack("noend.ffl", changed, &read, &why), "a name with no end: refused: " + why);
	}

	{
		// members that are left out one by one: a '..' name, a place past the end, no bytes, a name that isn't under graphics
		std::vector<Entry> entries = { { "graphics\\ok.RIM", Rim("fine") }, { "graphics\\..\\out.RIM", Rim("up") }, { "..\\other.RIM", Rim("up2") }, { "graphics\\empty.RIM", {} } };
		std::vector<uint8_t> pack = MakePack(entries);
		FastFilePack read;
		std::string why;

		Check(FastFile_ParsePack("mixed.ffl", pack, &read, &why) && read.rims.size() == 1 && read.refused.size() == 3, "three members refused, one kept: " + std::to_string((unsigned long long)read.refused.size()));

		// the second member's size made too big for the pack
		std::vector<uint8_t> past = MakePack({ { "graphics\\a.RIM", Rim("aaaaaaaaaaaa") }, { "graphics\\b.RIM", Rim("bbbbbbbbbb") } });

		past[20 + 24 + 4] = 0xff;
		past[20 + 24 + 5] = 0xff;
		Check(FastFile_ParsePack("past.ffl", past, &read, &why) && read.refused.size() == 1 && read.refused[0].why.find("past the end") != std::string::npos,
		      "a member past the pack's end: left out, in words: " + (read.refused.empty() ? std::string("(none)") : read.refused[0].why));
	}

	// PART 3 AND 4: A FOLDER OF COPIES
	std::string const root = TempFolder() + "\\fast_files_test_" + std::to_string((unsigned long long)GetCurrentProcessId());
	std::string const game = root + "\\game";

	std::filesystem::remove_all(root);
	std::filesystem::create_directories(game + "\\graphics");

	uint64_t free = 500ull * 1024 * 1024 * 1024;
	FastFileEnv const env = TestEnv(&free);

	std::vector<FastFilePack> packs(2);
	std::string why;

	FastFile_ParsePack("TexA.FFL", MakePack({ { "graphics\\Envrnmts\\Derelict\\a.RIM", Rim("a") }, { "graphics\\Envrnmts\\Derelict\\b.RIM", Rim("b") }, { "graphics\\c.RIM", Rim("c") },
		{ "graphics\\..\\evil.RIM", Rim("e") }, { "graphics\\broken.RIM", { 'n', 'o', 'p', 'e', '!' } } }), &packs[0], &why);
	packs[0].bytes = MakePack({ { "graphics\\Envrnmts\\Derelict\\a.RIM", Rim("a") }, { "graphics\\Envrnmts\\Derelict\\b.RIM", Rim("b") }, { "graphics\\c.RIM", Rim("c") },
		{ "graphics\\..\\evil.RIM", Rim("e") }, { "graphics\\broken.RIM", { 'n', 'o', 'p', 'e', '!' } } });
	FastFile_ParsePack("TexA.FFL", packs[0].bytes, &packs[0], &why);

	// the second pack: one path the first has in other capitals and slashes, with other bytes; one of its own
	packs[1].bytes = MakePack({ { "GRAPHICS/ENVRNMTS/DERELICT/A.rim", Rim("a-from-b") }, { "graphics\\d.RIM", Rim("d") } });
	FastFile_ParsePack("TexB.FFL", packs[1].bytes, &packs[1], &why);

	Check(packs[0].rims.size() == 4 && packs[0].refused.size() == 1, "pack A: four pictures that pass, one refused (the .. name)");

	FastFilePlan const plan = FastFile_MakePlan(game, packs, FastFileWhat::AllMaps, {}, env);

	Check(plan.items.size() == 5, "the plan holds five paths (a, b, c, broken, d): " + std::to_string((unsigned long long)plan.items.size()));
	Check(plan.conflicts == 1, "the path two packs hold with other bytes is one conflict");
	Check(plan.toWrite == 4 && plan.refusedInPacks == 1, "four to write, one member refused in the packs");

	std::string const words = FastFilePlan_Words(plan, true);

	Check(words.find("5 pictures") != std::string::npos && words.find("2 fast file packs") != std::string::npos, "the words count the pictures and the packs");
	Check(words.find("AvPx opens a loose file BEFORE the pack") != std::string::npos && words.find("Steam's own AvP opens the pack first") != std::string::npos, "the words say what the game does with a loose copy");
	Check(words.find("20 GB") != std::string::npos && words.find("MB") != std::string::npos, "the words say the disk floor and the size");

	// the run: the conflict is answered Use left
	{
		FastFileRun run(plan, packs, env, false);
		size_t asked = 0;

		RunAll(&run, { FastFileChoice::UseLeft }, &asked);

		FastFileReport const &r = run.Report();

		Check(asked == 1 && r.usedLeft == 1, "one question asked, answered Use left");
		Check(r.written == 4 && r.refused == 2 && !r.cancelled, "written 4 (a is the first pack's, b, c, d), refused 2 (the .. name left out of the pack, and broken: the reader doesn't take it): written " + std::to_string((unsigned long long)r.written) + ", refused " + std::to_string((unsigned long long)r.refused));
		Check(BytesOfFile(game + "\\graphics\\Envrnmts\\Derelict\\a.RIM") == Rim("a"), "Use left: the first pack's picture is what is on the disk, byte for byte");
		Check(BytesOfFile(game + "\\graphics\\d.RIM") == Rim("d") && Exists(game + "\\graphics\\c.RIM"), "the other pictures are there, byte for byte");
		Check(!Exists(game + "\\graphics\\broken.RIM"), "the picture the reader refused is not there");
		Check(Count(root, ".part") == 0 && Count(root, ".look") == 0, "no temp file is left");
		Check(!Exists(root + "\\evil.RIM") && !Exists(game + "\\evil.RIM") && Count(root, "evil") == 0, "nothing was made outside graphics\\ for the '..' name");
		Check(!r.refusals.empty() && r.refusals[r.refusals.size() - 1].find("broken.RIM") != std::string::npos, "the refusal is named with its why: " + (r.refusals.empty() ? std::string("(none)") : r.refusals[r.refusals.size() - 1]));
	}

	// the plan again: everything is there now (the conflict's path holds the first pack's bytes, the second pack's differ: still a conflict)
	{
		FastFilePlan const again = FastFile_MakePlan(game, packs, FastFileWhat::AllMaps, {}, env);

		Check(again.alreadyThere == 3 && again.conflicts == 1 && again.toWrite == 1, "the plan again: 3 already there, 1 conflict, 1 to write (broken, which never came): " + std::to_string((unsigned long long)again.alreadyThere) + "/" + std::to_string((unsigned long long)again.conflicts) + "/" + std::to_string((unsigned long long)again.toWrite));
	}

	// Use right: the second pack's bytes take the place, the old file kept as .bak-<stamp>
	{
		FastFilePlan const next = FastFile_MakePlan(game, packs, FastFileWhat::AllMaps, {}, env);
		FastFileRun run(next, packs, env, false);
		size_t asked = 0;

		RunAll(&run, { FastFileChoice::UseRight }, &asked);

		Check(asked >= 1 && run.Report().usedRight == 1 && run.Report().backups == 1, "Use right: asked, one backup made");
		Check(BytesOfFile(game + "\\graphics\\Envrnmts\\Derelict\\a.RIM") == Rim("a-from-b"), "Use right: the second pack's picture is in place");
		Check(BytesOfFile(game + "\\graphics\\Envrnmts\\Derelict\\a.RIM.bak-20261218-120000") == Rim("a"), "Use right: the old file is kept as .bak-<stamp>, byte for byte");
	}

	// Rename: a loose file of other bytes, the pack's written beside it as _2
	{
		std::string const loose = game + "\\graphics\\c.RIM";

		PutTestFile(loose, Rim("community"));

		FastFilePlan const next = FastFile_MakePlan(game, packs, FastFileWhat::AllMaps, {}, env);
		FastFileRun run(next, packs, env, false);
		size_t asked = 0;

		// the questions come in the plan's order: the second pack's a first (Use left), then c
		RunAll(&run, { FastFileChoice::UseLeft, FastFileChoice::Rename }, &asked);

		Check(run.Report().renamed == 1, "Rename: one picture written under a new name");
		Check(BytesOfFile(game + "\\graphics\\c.RIM") == Rim("community") && BytesOfFile(game + "\\graphics\\c_2.RIM") == Rim("c"), "Rename: the loose file is as it was, the pack's is beside it as c_2.RIM");

		// Overwrite: one answer covers the conflicts after it
		PutTestFile(game + "\\graphics\\c.RIM", Rim("community"));
		PutTestFile(game + "\\graphics\\d.RIM", Rim("community-d"));

		FastFilePlan const third = FastFile_MakePlan(game, packs, FastFileWhat::AllMaps, {}, env);
		FastFileRun again(third, packs, env, false);

		RunAll(&again, { FastFileChoice::Overwrite }, &asked);

		Check(asked == 1, "Overwrite: asked once, though several pictures conflict: " + std::to_string((unsigned long long)asked));
		Check(BytesOfFile(game + "\\graphics\\c.RIM") == Rim("c") && BytesOfFile(game + "\\graphics\\d.RIM") == Rim("d"), "Overwrite: the packs' pictures are in place");
		Check(Exists(game + "\\graphics\\c.RIM.bak-20261218-120000") && Exists(game + "\\graphics\\d.RIM.bak-20261218-120000"), "Overwrite: each replaced file is kept as .bak");
	}

	// Cancel: the rest is not done and nothing is left over
	{
		std::filesystem::remove_all(game + "\\graphics");
		std::filesystem::create_directories(game + "\\graphics");
		PutTestFile(game + "\\graphics\\c.RIM", Rim("community"));
		PutTestFile(game + "\\graphics\\Envrnmts\\Derelict\\b.RIM", Rim("community-b"));

		FastFilePlan const next = FastFile_MakePlan(game, packs, FastFileWhat::AllMaps, {}, env);
		FastFileRun run(next, packs, env, false);
		size_t asked = 0;

		RunAll(&run, { FastFileChoice::Cancel }, &asked);

		Check(run.Report().cancelled && asked == 1, "Cancel: the run stops at the first question");
		Check(BytesOfFile(game + "\\graphics\\c.RIM") == Rim("community") && Count(root, ".part") == 0 && Count(root, ".look") == 0, "Cancel: nothing changed, no temp file left");
	}

	// the disk would be left short: every write refused
	{
		std::filesystem::remove_all(game + "\\graphics");
		std::filesystem::create_directories(game + "\\graphics");
		free = 10ull * 1024 * 1024 * 1024;

		FastFilePlan const next = FastFile_MakePlan(game, packs, FastFileWhat::AllMaps, {}, env);
		FastFileRun run(next, packs, env, false);
		size_t asked = 0;

		RunAll(&run, { FastFileChoice::UseLeft }, &asked);

		Check(run.Report().written == 0 && run.Report().refused >= 4 && run.Report().refusals.back().find("20 GB") != std::string::npos, "10 GB free: every write refused, in words naming the 20 GB floor");
		Check(Count(game, ".RIM") == 0, "no picture written");
		free = 500ull * 1024 * 1024 * 1024;
	}

	// a link on the way: graphics\Envrnmts is a junction to a folder outside
	{
		std::filesystem::remove_all(game + "\\graphics");
		std::filesystem::create_directories(game + "\\graphics");
		std::filesystem::create_directories(root + "\\outside");

		Check(MakeJunction(game + "\\graphics\\Envrnmts", root + "\\outside"), "graphics\\Envrnmts is made a junction to a folder outside (MakeJunction)");

		FastFilePlan const next = FastFile_MakePlan(game, packs, FastFileWhat::AllMaps, {}, env);
		FastFileRun run(next, packs, env, false);
		size_t asked = 0;

		RunAll(&run, { FastFileChoice::UseLeft }, &asked);

		Check(Count(root + "\\outside", ".RIM") == 0, "a junction on the way: nothing was written where it points");
		Check(run.Report().refused >= 1, "a junction on the way: refused, counted");

		RemoveDirectoryA((game + "\\graphics\\Envrnmts").c_str());
	}

	// this level: only the pictures the level names; the loose ones left; the missing ones named
	{
		std::filesystem::remove_all(game + "\\graphics");
		std::filesystem::create_directories(game + "\\graphics");
		PutTestFile(game + "\\graphics\\Loose\\here.RIM", Rim("loose"));

		FastFilePlan const level = FastFile_MakePlan(game, packs, FastFileWhat::ThisLevel, { "Envrnmts\\Derelict\\B.RIM", "d.rim", "Loose\\here.RIM", "Nowhere\\gone.RIM" }, env);

		Check(level.items.size() == 2 && level.alreadyLoose == 1 && level.missing.size() == 1, "this level: two from the packs, one already loose, one nowhere");

		FastFileRun run(level, packs, env, true);
		size_t asked = 0;

		RunAll(&run, {}, &asked);

		Check(run.Report().written == 2 && run.Report().pngs == 2, "this level: two written and two PNGs");
		Check(Exists(game + "\\graphics\\Envrnmts\\Derelict\\b.RIM") && Exists(game + "\\graphics\\Envrnmts\\Derelict\\b.png") && !Exists(game + "\\graphics\\c.RIM"),
		      "this level: the PNG is beside its RIM, and a picture the level doesn't name is not there");
	}

	// the level's names are hostile: one that goes up a folder is never made into a path
	{
		std::filesystem::remove_all(game + "\\graphics");
		std::filesystem::create_directories(game + "\\graphics");

		FastFilePlan const level = FastFile_MakePlan(game, packs, FastFileWhat::ThisLevel, { "..\\..\\secret.RIM", "c.RIM" }, env);

		Check(level.items.size() == 1 && level.missing.size() == 1 && level.missing[0].find("refuses the name") != std::string::npos, "this level: a name that goes up a folder is left out, in words: " + (level.missing.empty() ? std::string("(none)") : level.missing[0]));
	}


	// PART 5: A PNG, read back by this test's own reader of the format (chunk CRCs, the zlib stored blocks, the Adler-32, the rows)
	printf("Part 5: the PNG\n");

	{
		auto crc32 = [](uint8_t const *bytes, size_t count) {
			uint32_t crc = 0xffffffffu;

			for (size_t i = 0; i < count; i++)
			{
				crc ^= bytes[i];

				for (int k = 0; k < 8; k++)
				{
					crc = (crc & 1) ? 0xedb88320u ^ (crc >> 1) : crc >> 1;
				}
			}

			return ~crc;
		};
		auto bigEnd = [](std::vector<uint8_t> const &b, size_t at) { return ((uint32_t)b[at] << 24) | ((uint32_t)b[at + 1] << 16) | ((uint32_t)b[at + 2] << 8) | b[at + 3]; };

		uint32_t const w = 3, h = 2;
		std::vector<uint8_t> bgra;

		for (uint32_t i = 0; i < w * h; i++)
		{
			bgra.push_back((uint8_t)(10 + i));    // blue
			bgra.push_back((uint8_t)(20 + i));    // green
			bgra.push_back((uint8_t)(30 + i));    // red
			bgra.push_back((uint8_t)(200 + i));   // alpha
		}

		std::vector<uint8_t> png;
		std::string pngWhy;

		Check(FastFile_PngBytes(bgra, w, h, &png, &pngWhy), "a 3 x 2 picture is made a PNG");

		bool shape = png.size() > 33 && memcmp(png.data(), "\x89PNG\r\n\x1a\n", 8) == 0;
		size_t at = 8;
		std::vector<uint8_t> idat;
		bool crcsRight = true;
		bool sawHeader = false, sawEnd = false;

		while (shape && at + 12 <= png.size())
		{
			uint32_t const length = bigEnd(png, at);
			std::string const type((char const *)&png[at + 4], 4);

			if (at + 12 + length > png.size())
			{
				shape = false;
				break;
			}

			crcsRight = crcsRight && crc32(&png[at + 4], 4 + length) == bigEnd(png, at + 8 + length);

			if (type == "IHDR")
			{
				sawHeader = length == 13 && bigEnd(png, at + 8) == w && bigEnd(png, at + 12) == h && png[at + 16] == 8 && png[at + 17] == 6;
			}
			else if (type == "IDAT")
			{
				idat.insert(idat.end(), png.begin() + (std::ptrdiff_t)at + 8, png.begin() + (std::ptrdiff_t)at + 8 + length);
			}
			else if (type == "IEND")
			{
				sawEnd = length == 0 && at + 12 == png.size();
			}

			at += 12 + length;
		}

		Check(shape && crcsRight && sawHeader && sawEnd, "the PNG's signature, chunk sizes and CRCs, IHDR (3 x 2, 8 bit, RGBA) and IEND are right");

		// the zlib stream: 78 01, one stored block, the rows, the Adler-32
		std::vector<uint8_t> rows;
		bool stored = idat.size() > 6 && idat[0] == 0x78 && idat[1] == 0x01;
		size_t z = 2;

		while (stored && z + 5 <= idat.size() - 4)
		{
			bool const last = (idat[z] & 1) != 0;
			size_t const count = idat[z + 1] | ((size_t)idat[z + 2] << 8);

			stored = stored && (uint16_t)~count == (uint16_t)(idat[z + 3] | (idat[z + 4] << 8)) && (idat[z] & 6) == 0;
			rows.insert(rows.end(), idat.begin() + (std::ptrdiff_t)z + 5, idat.begin() + (std::ptrdiff_t)(z + 5 + count));
			z += 5 + count;

			if (last)
			{
				break;
			}
		}

		uint32_t a = 1, b = 0;

		for (uint8_t const byte : rows)
		{
			a = (a + byte) % 65521;
			b = (b + a) % 65521;
		}

		Check(stored && z + 4 == idat.size() && bigEnd(idat, z) == ((b << 16) | a), "the zlib stream is stored blocks and its Adler-32 is right");

		bool same = rows.size() == (size_t)(h * (w * 4 + 1));

		for (uint32_t y = 0; same && y < h; y++)
		{
			same = rows[y * (w * 4 + 1)] == 0;

			for (uint32_t x = 0; same && x < w; x++)
			{
				uint8_t const *src = &bgra[((size_t)y * w + x) * 4];
				uint8_t const *out = &rows[y * (w * 4 + 1) + 1 + x * 4];

				same = out[0] == src[2] && out[1] == src[1] && out[2] == src[0] && out[3] == src[3];
			}
		}

		Check(same, "each pixel comes out as red, green, blue, alpha, row by row, with filter 0");

		// a bigger one needs more than one stored block: 200 x 200 x 4 = 160,200 bytes
		std::vector<uint8_t> big(200 * 200 * 4, 0x55);
		std::vector<uint8_t> bigPng;

		Check(FastFile_PngBytes(big, 200, 200, &bigPng, &pngWhy) && bigPng.size() > 160200 && bigPng.size() < 160200 + 200, "a 200 x 200 picture makes a PNG a little over its rows (3 stored blocks)");
		Check(!FastFile_PngBytes(big, 0, 200, &bigPng, &pngWhy) && !FastFile_PngBytes(big, 200, 201, &bigPng, &pngWhy) && !FastFile_PngBytes({}, 1, 1, &bigPng, &pngWhy),
		      "a side of 0, pixels that are not width x height x 4, and no pixels: refused");
	}

	// REVIEW FIXES (2026-12-18): the look copies of a conflict are in the temp folder, never the game's; the move back after a failed move into place is looked at; the plan names the
	// game's folder by its own name only; the packs together are held to a total
	{
		std::string const gameB = root + "\\gameB";
		std::string const temp = TempFolder();
		std::string const lookFolder = temp + "\\AvPxFastFilesLook-" + std::to_string((unsigned long long)GetCurrentProcessId());

		std::filesystem::create_directories(gameB + "\\graphics");
		PutTestFile(gameB + "\\graphics\\c.RIM", Rim("old-c"));

		std::vector<FastFilePack> two(1);
		two[0].bytes = MakePack({ { "graphics\\c.RIM", Rim("new-c") } });
		FastFile_ParsePack("TexC.FFL", two[0].bytes, &two[0], &why);

		FastFilePlan const planB = FastFile_MakePlan(gameB, two, FastFileWhat::AllMaps, {}, env);

		Check(planB.conflicts == 1, "a loose file and a pack with other bytes: one conflict");

		// the words name the game's folder by its own name, not its path
		std::string const wordsB = FastFilePlan_Words(planB, false);

		Check(wordsB.find("(gameB\\graphics\\)") != std::string::npos && wordsB.find(root) == std::string::npos, "the words name the game's folder by its own name only, never its path");

		// the look copies: in the temp folder, none in the game's, and the folder is gone after
		decoded.clear();
		{
			FastFileRun run(planB, two, env, false);
			size_t asked = 0;

			RunAll(&run, { FastFileChoice::UseLeft }, &asked);
			Check(asked == 1 && run.Report().usedLeft == 1, "the conflict is asked and answered Use left");
		}

		size_t looks = 0, inGame = 0;
		bool underTemp = true;

		for (std::string const &path : decoded)
		{
			looks += path.find("AvPxFastFilesLook-") != std::string::npos ? 1 : 0;
			underTemp = underTemp && (path.find("AvPxFastFilesLook-") == std::string::npos || path.find(temp) == 0);
			inGame += path.find(".look") != std::string::npos || (path.find(gameB) == 0 && path.find(".part-") == std::string::npos) ? 1 : 0;
		}

		Check(looks == 2 && underTemp, "the conflict's two sides were decoded from copies in the temp folder: " + std::to_string((unsigned long long)looks));
		Check(inGame == 0 && Count(gameB, ".look") == 0, "no look copy was ever made in the game's folder");
		Check(!Exists(lookFolder), "the temp folder of look copies is gone when the answer is given");
		Check(BytesOfFile(gameB + "\\graphics\\c.RIM") == Rim("old-c"), "Use left left the loose file as it was");

		// a failed move into place: the old file goes back, and the .bak is not counted
		lockTheWrittenCopy = true;
		{
			FastFilePlan const planC = FastFile_MakePlan(gameB, two, FastFileWhat::AllMaps, {}, env);
			FastFileRun run(planC, two, env, false);
			size_t asked = 0;

			RunAll(&run, { FastFileChoice::UseRight }, &asked);

			FastFileReport const &r = run.Report();

			Check(asked == 1 && r.refused == 1 && r.written == 0, "Use right with the new copy held open by something else: refused, nothing written");
			Check(r.backups == 0, "the old file went back, so no .bak is counted: " + std::to_string((unsigned long long)r.backups));
			Check(BytesOfFile(gameB + "\\graphics\\c.RIM") == Rim("old-c"), "the old file is back in its place");
			Check(!r.refusals.empty() && r.refusals[0].find("couldn't be put in place") != std::string::npos && r.refusals[0].find("could not be put back") == std::string::npos,
			      "the refusal says it couldn't be put in place, and (the old file being back) nothing more: " + (r.refusals.empty() ? std::string("(none)") : r.refusals[0]));
		}
		lockTheWrittenCopy = false;

		if (lockedCopy != INVALID_HANDLE_VALUE)
		{
			CloseHandle(lockedCopy);
			lockedCopy = INVALID_HANDLE_VALUE;
		}

		// the words when the old file can't be put back: where it is now, from the stamp it was really kept with
		{
			std::string const said = FastFile_MoveBackFailedWords("Envrnmts\\a.RIM", "20261218-120000", 5);

			Check(said.find("could not be put back") != std::string::npos && said.find("graphics\\Envrnmts\\a.RIM.bak-20261218-120000") != std::string::npos && said.find("(Windows error 5)") != std::string::npos,
			      "the words say the old file could not be put back, and where it is now: " + said);
		}

		// the total of the packs: with the room for one of the two, the second is left alone and said
		std::string const gameD = root + "\\gameD";

		std::filesystem::create_directories(gameD + "\\fastfile");

		std::vector<uint8_t> const one = MakePack({ { "graphics\\a.RIM", Rim("aaaa") } });
		std::vector<uint8_t> const two2 = MakePack({ { "graphics\\b.RIM", Rim("bbbb") } });

		PutTestFile(gameD + "\\fastfile\\TexA.FFL", one);
		PutTestFile(gameD + "\\fastfile\\TexB.FFL", two2);

		{
			std::vector<FastFilePack> read;
			std::vector<std::string> notPacks;
			std::string readWhy;

			Check(FastFile_ReadPacks(gameD, &read, &notPacks, &readWhy, one.size() + one.size() / 2) && read.size() == 1 && read[0].fileName == "TexA.FFL" && notPacks.size() == 1 &&
			      notPacks[0].find("TexB.FFL") == 0, "room for one and a half packs: the first is read, the second is left alone and said: " + (notPacks.empty() ? std::string("(nothing said)") : notPacks[0]));

			read.clear();
			notPacks.clear();
			Check(FastFile_ReadPacks(gameD, &read, &notPacks, &readWhy) && read.size() == 2 && notPacks.empty(), "with the real total (256 MB) both are read");
		}
	}

	std::filesystem::remove_all(root);

	printf("%d checks, %d failed\n", checks, checksFailed);
	return checksFailed == 0 ? 0 : 1;
}
