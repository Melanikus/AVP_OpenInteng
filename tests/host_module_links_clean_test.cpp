// The test of Module Linking's start taking out the links that name no module (openinteng/modes/module-linking/module_links_clean.cpp; inteng's FUN_004c90c0, row ML-E-12 of
// AvP-docs\engine\inteng\reassess\module-linking-map-dietrich.md). Written 2026-11-16 by Melanikus (Dietrich) for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt,
// "AVP_OpenInteng's own code".
//
// USE: host_module_links_clean_test.exe <Invasion .rif> <a folder it may write into> [every stock level, for the count]. The levels are only read; the folder gets the copies.
// THE CASES: (1) the rule on items, each step with its address; (2) on Invasion, gARAGDOR's links get two items that name no module (an object index past the level's, and a PLACED
// object's), put in by the editor's own SetModuleLinks; the pass takes exactly those out, the branch numbers renumbered as FUN_004c90c0 does, and the copy saved is taken by the loader
// (it is also left as dangling-links-orig.rif, before the pass, for acceptance-module-linking-clean); (3) how many such links the stock levels hold (printed, not checked).

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <algorithm>
#include <chrono>
#include <new>
#include <set>
#include <string>
#include <vector>

#include <windows.h>

#include "chunk.hpp"
#include "chunk_object.hpp"
#include "mishchnk.hpp"
#include "level_file.h"
#include "level_chunks.h"
#include "autolink_scene.h"
#include "module_links_clean.h"
#include "object_edit.h"

static int checksFailed = 0;

static void Check(bool good, std::string const &what)
{
	printf("  %s  %s\n", good ? "ok" : "FAILED", what.c_str());

	if (!good)
	{
		checksFailed++;
	}
}

// what the game's chunk code calls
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

// THE OUT-OF-MEMORY SWITCH: when armed with N, the Nth allocation of at least kBig bytes from then on throws std::bad_alloc, once, as a 32-bit editor's would when a list or a level at the
// limits needs more than is left. Off (0), every allocation is malloc's.
static int failBigAllocationIn = 0;
static size_t const kBig = 64 * 1024;

static void *Allocate(size_t size)
{
	if (failBigAllocationIn > 0 && size >= kBig && --failBigAllocationIn == 0)
	{
		throw std::bad_alloc();
	}

	void *const p = malloc(size ? size : 1);

	if (!p)
	{
		throw std::bad_alloc();
	}

	return p;
}

void *operator new(size_t size)
{
	return Allocate(size);
}

void *operator new[](size_t size)
{
	return Allocate(size);
}

// The ONE delete, giving malloc's memory back to free (the other forms of delete call this one)
void operator delete(void *p) noexcept
{
	free(p);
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

static Bytes NameBytes(const char *name)
{
	Bytes out(name, name + strlen(name) + 1);

	while (out.size() % 4 != 0)
	{
		out.push_back(0);
	}

	return out;
}

// A module (flags 0x200, its number at +48, its name after the 60 fixed bytes) whose MODULEDT holds a VMDARRAY of these links (none given: no VMDARRAY): every item's branch number 0
static Bytes ModuleWithLinks(const char *name, int number, std::vector<int> const &linksTo)
{
	Bytes header;

	PutNumber(header, 0x200);
	header.resize(48, 0);
	PutNumber(header, number);
	header.resize(60, 0);

	Bytes const words = NameBytes(name);

	header.insert(header.end(), words.begin(), words.end());

	Bytes moduleData;

	if (!linksTo.empty())
	{
		Bytes array;

		PutNumber(array, (int)linksTo.size());

		for (int const to : linksTo)
		{
			PutNumber(array, to);
			PutNumber(array, 0);
			PutNumber(array, 0);
			PutNumber(array, 0);
		}

		moduleData = MakeChunk("VMDARRAY", array);
	}

	Bytes object = MakeChunk("OBJHEAD1", header);
	Bytes const data = MakeChunk("MODULEDT", moduleData);

	object.insert(object.end(), data.begin(), data.end());
	return MakeChunk("RBOBJECT", object);
}

static bool WriteMadeLevel(std::string const &path, std::vector<Bytes> const &modules)
{
	Bytes inside = MakeChunk("REBENVDT", MakeChunk("RIFFNAME", NameBytes("cleanwrite")));
	Bytes const shape = MakeChunk("REBSHAPE", MakeChunk("SHPHEAD1", Bytes(68, 0)));

	inside.insert(inside.end(), shape.begin(), shape.end());

	for (Bytes const &one : modules)
	{
		inside.insert(inside.end(), one.begin(), one.end());
	}

	Bytes const whole = MakeChunk("REBINFF2", inside);
	HANDLE const file = CreateFileA(path.c_str(), GENERIC_WRITE, 0, 0, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, 0);
	DWORD written = 0;
	bool const good = file != INVALID_HANDLE_VALUE && WriteFile(file, whole.data(), (DWORD)whole.size(), &written, 0) && written == whole.size();

	if (file != INVALID_HANDLE_VALUE)
	{
		CloseHandle(file);
	}

	return good;
}

static host::LinkItem Item(int32_t object, int32_t branchNo)
{
	host::LinkItem one = { branchNo, 0, 0, object };

	return one;
}

static std::string Words(std::vector<host::LinkItem> const &items)
{
	std::string out;

	for (host::LinkItem const &item : items)
	{
		out += (out.empty() ? "" : " ") + std::to_string(item.objectIndex) + "/" + std::to_string(item.branchNo);
	}

	return out.empty() ? "(none)" : out;
}

// The rule one item at a time, as FUN_004c90c0 does it (each dropped item walks the whole array), kept here as the yardstick the one-pass function is held to
static bool OneAtATime(std::vector<host::LinkItem> *items, std::function<bool(int32_t)> const &isModule, size_t *dropped)
{
	std::vector<host::LinkItem> &a = *items;
	size_t const count = a.size();
	size_t kept = 0;
	size_t gone = 0;
	bool changed = false;

	for (size_t i = 0; i < count; i++)
	{
		if (isModule(a[i].objectIndex))
		{
			if (kept != i)
			{
				a[kept] = a[i];
			}

			kept++;
			continue;
		}

		gone++;
		changed = true;

		for (size_t j = 0; j < count; j++)
		{
			if (a[j].branchNo > (int32_t)kept)
			{
				a[j].branchNo--;
			}
		}
	}

	for (size_t j = 0; j < kept; j++)
	{
		if (a[j].branchNo > (int32_t)kept)
		{
			a[j].branchNo = (int32_t)kept;
			changed = true;
		}
	}

	a.resize(kept);
	*dropped = gone;
	return changed;
}

static std::string AllOf(std::vector<host::LinkItem> const &items)
{
	std::string out;

	for (host::LinkItem const &item : items)
	{
		out += std::to_string(item.objectIndex) + "/" + std::to_string(item.branchNo) + "/" + std::to_string(item.flags) + "/" + std::to_string(item.spare) + " ";
	}

	return out;
}

int main(int argc, char **argv)
{
	// ---- (1) the rule: the modules are 1..9; 50 and 60 name none
	auto const isModule = [](int32_t index) { return index >= 1 && index <= 9; };

	{
		std::vector<host::LinkItem> items = { Item(1, 0), Item(50, 0), Item(2, 0) };
		size_t dropped = 0;

		bool const changed = host::ModuleLinks_DropDangling(&items, isModule, &dropped);

		Check(changed && dropped == 1 && Words(items) == "1/0 2/0", "a link to no module is taken out, the rest packed down: " + Words(items));
	}

	{
		// 1 holds a branch of items 1..2 (branch_no 3: the index of the first item after it): 50 and 2; then 3. 50 is dropped when one item is kept: every branch_no above 1 is
		// lowered by one (0x4c9244-0x4c925e): 1's becomes 2, so its branch is 2 alone, and 3 follows it
		std::vector<host::LinkItem> items = { Item(1, 3), Item(50, 0), Item(2, 0), Item(3, 0) };

		bool const changed = host::ModuleLinks_DropDangling(&items, isModule, nullptr);

		Check(changed && Words(items) == "1/2 2/0 3/0", "the branch numbers after the dropped item are lowered: " + Words(items));
	}

	{
		std::vector<host::LinkItem> items = { Item(50, 0), Item(60, 0) };
		size_t dropped = 0;

		Check(host::ModuleLinks_DropDangling(&items, isModule, &dropped) && items.empty() && dropped == 2, "every link to no module: none kept (the VMDARRAY goes)");
	}

	{
		// nothing dropped, but a branch_no past the end (a damaged file): held to the count (0x4c928e-0x4c92a2), and that is a change
		std::vector<host::LinkItem> items = { Item(1, 9), Item(2, 0) };

		bool const changed = host::ModuleLinks_DropDangling(&items, isModule, nullptr);

		Check(changed && Words(items) == "1/2 2/0", "a branch number past the end is held to the count kept: " + Words(items));
	}

	{
		std::vector<host::LinkItem> items = { Item(1, 2), Item(2, 0), Item(3, 0) };

		bool const changed = host::ModuleLinks_DropDangling(&items, isModule, nullptr);

		Check(!changed && Words(items) == "1/2 2/0 3/0", "links that all name modules: nothing changes");
	}

	// ---- (1b) the answer on made lists: dangling items before, inside and after a branch, an empty branch, a branch number that names a dropped place, nothing dangling, everything dangling
	{
		struct Shape { char const *what; std::vector<host::LinkItem> items; char const *want; bool changed; };
		std::vector<Shape> const shapes =
		{
			{ "dangling before a branch", { Item(50, 0), Item(1, 3), Item(2, 0), Item(3, 0) }, "1/2 2/0 3/0", true },
			{ "dangling inside a branch", { Item(1, 4), Item(2, 0), Item(50, 0), Item(3, 0) }, "1/3 2/0 3/0", true },
			{ "dangling after a branch", { Item(1, 2), Item(2, 0), Item(50, 0) }, "1/2 2/0", true },
			{ "an empty branch (its number is its own place)", { Item(1, 1), Item(50, 0), Item(2, 0) }, "1/1 2/0", true },
			{ "a branch number that names the dropped place", { Item(1, 2), Item(50, 0), Item(2, 0) }, "1/1 2/0", true },
			{ "nothing dangling", { Item(1, 3), Item(2, 0), Item(3, 0) }, "1/3 2/0 3/0", false },
			{ "everything dangling", { Item(50, 0), Item(60, 2), Item(50, 0) }, "(none)", true },
			{ "two branches, dangling between them", { Item(1, 2), Item(2, 0), Item(50, 0), Item(3, 5), Item(4, 0), Item(5, 0) }, "1/2 2/0 3/4 4/0 5/0", true },
		};

		for (Shape const &shape : shapes)
		{
			std::vector<host::LinkItem> items = shape.items;
			size_t dropped = 0;
			bool const changed = host::ModuleLinks_DropDangling(&items, isModule, &dropped);

			Check(changed == shape.changed && Words(items) == shape.want, std::string(shape.what) + ": " + Words(items));
		}
	}

	{
		// the same answer as the rule one item at a time, on 5000 made lists (up to 14 items; object indexes, branch numbers (none, negative, past the end too), flags and spare words from a
		// fixed seed)
		unsigned long long seed = 12345;
		auto const next = [&seed](unsigned range) { seed = seed * 6364136223846793005ULL + 1442695040888963407ULL; return (unsigned)((seed >> 33) % range); };
		auto const modulesAre = [](int32_t index) { return index % 3 != 0; };
		int different = 0;

		for (int made = 0; made < 5000; made++)
		{
			std::vector<host::LinkItem> items;
			unsigned const count = next(15);

			for (unsigned i = 0; i < count; i++)
			{
				host::LinkItem one = { (int32_t)next(count + 6) - 2, (int32_t)next(3), (int32_t)next(3), (int32_t)next(12) + 1 };

				items.push_back(one);
			}

			std::vector<host::LinkItem> now = items, old = items;
			size_t nowDropped = 0, oldDropped = 0;
			bool const nowChanged = host::ModuleLinks_DropDangling(&now, modulesAre, &nowDropped);
			bool const oldChanged = OneAtATime(&old, modulesAre, &oldDropped);

			if (nowChanged != oldChanged || nowDropped != oldDropped || AllOf(now) != AllOf(old))
			{
				if (different++ < 3)
				{
					printf("  the lists differ: from %s: now %s, one at a time %s\n", AllOf(items).c_str(), AllOf(now).c_str(), AllOf(old).c_str());
				}
			}
		}

		Check(different == 0, "5000 made lists: the same items, count and 'changed' as the rule one item at a time (" + std::to_string(different) + " differ)");
	}

	{
		// a long list, most of it naming no module: the pass is one walk of the list, not a walk of the list for each item taken out. The old rule on 20,000 items is timed first, then the function
		// on 200,000 (a tenth as many items would take the old rule a hundredth of the time)
		auto const modulesAre = [](int32_t index) { return index % 4 == 0; };
		auto const made = [](int n)
		{
			std::vector<host::LinkItem> items;

			for (int i = 0; i < n; i++)
			{
				host::LinkItem one = { (i % 50 == 0) ? std::min(n, i + 40) : 0, 0, 0, i + 1 };

				items.push_back(one);
			}

			return items;
		};

		std::vector<host::LinkItem> shortList = made(20000);
		size_t dropped = 0;
		auto const startShort = std::chrono::steady_clock::now();

		OneAtATime(&shortList, modulesAre, &dropped);

		long long const oldMilliseconds = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - startShort).count();

		std::vector<host::LinkItem> longList = made(200000);
		auto const startLong = std::chrono::steady_clock::now();
		bool const changed = host::ModuleLinks_DropDangling(&longList, modulesAre, &dropped);
		long long const milliseconds = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - startLong).count();

		printf("  (the rule one item at a time on 20,000 items: %lld ms; the function on 200,000: %lld ms)\n", oldMilliseconds, milliseconds);
		Check(changed && dropped == 150000 && longList.size() == 50000, "200,000 items, three in four naming no module: 150,000 taken out");
		Check(milliseconds < 1500, "and in under 1500 ms: " + std::to_string(milliseconds) + " ms");
	}

	if (argc < 3)
	{
		printf("  FAILED  usage: host_module_links_clean_test <Invasion .rif> <folder> [stock levels]\n");
		return 1;
	}

	// ---- (2) on Invasion: two dangling links put into gARAGDOR's, then the pass
	{
		OpenLevelFile level;

		Check(level.Open(argv[1]) == LevelOpenResult::Opened && level.Level(), std::string("the level opens: ") + argv[1]);

		if (checksFailed)
		{
			printf("%d checks failed\n", checksFailed);
			return 1;
		}

		host::AutoLinkScene scene;
		std::set<int32_t> modules;
		int32_t garage = -1, placed = -1, past = 0;

		host::AutoLinkScene_Build(&level, 1.0, &scene);
		host::ModuleIndexes(level.Level(), &modules);

		for (auto const &one : scene.names)
		{
			garage = one.second == "gARAGDOR" && garage < 0 ? one.first : garage;
		}

		// a placed object: an object index that is not a module
		uint8_t id[8];

		for (int32_t index = 0; index < 100000 && placed < 0; index++)
		{
			placed = host::ObjectIdOfIndex(level.Level(), index, id) && !modules.count(index) ? index : placed;
		}

		for (int32_t const m : modules)
		{
			past = m >= past ? m + 1000 : past;
		}

		std::vector<host::LinkItem> stock;

		Check(garage >= 0 && placed >= 0 && host::ReadModuleLinks(level.Level(), garage, &stock) && stock.size() == 7,
			"the scene: gARAGDOR (object " + std::to_string(garage) + ") with its 7 stock links, a placed object (" + std::to_string(placed) + ")");

		// put in: after the first stock item, a link to the placed object; at the end, a link past the level's objects. Branch numbers past the first insert shift up by one.
		std::vector<host::ModuleLinkItem> planted;
		std::vector<host::LinkItem> expected;

		for (size_t i = 0; i < stock.size(); i++)
		{
			host::ModuleLinkItem const one = { stock[i].objectIndex, stock[i].branchNo > 1 ? stock[i].branchNo + 1 : stock[i].branchNo, stock[i].flags, stock[i].spare };

			planted.push_back(one);
			expected.push_back(stock[i]);

			if (i == 0)
			{
				host::ModuleLinkItem const toPlaced = { placed, 0, 0, 0 };

				planted.push_back(toPlaced);
			}
		}

		host::ModuleLinkItem const toNothing = { past, 0, 0, 0 };

		planted.push_back(toNothing);

		uint8_t garageId[8];

		Check(host::ModuleIdOfIndex(level.Level(), garage, garageId) && host::SetModuleLinks(&level, garageId, planted.data(), planted.size()) == host::ObjectEditResult::Done,
			"9 links written into gARAGDOR, two of them to no module");

		std::string const folder = argv[2];
		std::string const before = folder + "\\dangling-links-orig.rif", after = folder + "\\dangling-links-cleaned.rif";

		CreateDirectoryA(folder.c_str(), nullptr);
		DeleteFileA(before.c_str());
		Check(level.SaveAs(before.c_str()) == LevelSaveResult::Saved, "the level with the dangling links saved as a COPY: " + before);

		host::ModuleLinksCleaned done;
		std::string why;

		Check(host::ModuleLinks_CleanLevel(&level, &done, &why), "the pass ran: " + why);
		Check(done.modules == 1 && done.itemsDropped == 2 && done.emptied == 0, "it changed one module, two links taken out (" + std::to_string(done.modules) + " modules, " +
			std::to_string(done.itemsDropped) + " links)");

		std::vector<host::LinkItem> now;

		host::ReadModuleLinks(level.Level(), garage, &now);
		Check(Words(now) == Words(expected), "gARAGDOR's links are the stock ones again, branch numbers too: " + Words(now) + " (stock " + Words(expected) + ")");

		host::ModuleLinksCleaned again;

		Check(host::ModuleLinks_CleanLevel(&level, &again, &why) && again.modules == 0, "a second pass changes nothing");

		DeleteFileA(after.c_str());
		Check(level.SaveAs(after.c_str()) == LevelSaveResult::Saved, "the cleaned level saved as a COPY");

		OpenLevelFile reopened;
		std::vector<host::LinkItem> read;

		Check(reopened.Open(after.c_str()) == LevelOpenResult::Opened && reopened.Level() && host::ReadModuleLinks(reopened.Level(), garage, &read) && Words(read) == Words(expected),
			"the game's loader takes the copy, with gARAGDOR's stock links");

		// ---- (2b) out of memory in the pass: no, in words, the level as it was. gARAGDOR gets a list of 20,000 links, half of them to no module; the Nth big allocation of the pass fails
		{
			std::vector<host::ModuleLinkItem> longList;

			for (int i = 0; i < 20000; i++)
			{
				host::ModuleLinkItem const one = { (i % 2 == 0) ? garage : past, 0, 0, 0 };

				longList.push_back(one);
			}

			Check(host::SetModuleLinks(&level, garageId, longList.data(), longList.size()) == host::ObjectEditResult::Done, "a list of 20,000 links written into gARAGDOR, half of them to no module");

			unsigned const changes = level.Changes();
			std::vector<host::LinkItem> held;

			host::ReadModuleLinks(level.Level(), garage, &held);

			for (int nth = 1; nth <= 5; nth++)
			{
				host::ModuleLinksCleaned cleaned;
				std::string words;
				bool ok = true, escaped = false;

				try
				{
					failBigAllocationIn = nth;
					ok = host::ModuleLinks_CleanLevel(&level, &cleaned, &words);
				}
				catch (std::bad_alloc const &)
				{
					escaped = true;
				}

				failBigAllocationIn = 0;

				std::vector<host::LinkItem> afterwards;

				host::ReadModuleLinks(level.Level(), garage, &afterwards);
				Check(!escaped && !ok && words.find("not enough memory") != std::string::npos && cleaned.modules == 0 && level.Changes() == changes &&
					Words(afterwards) == Words(held), "out of memory at the big allocation " + std::to_string(nth) + ": no, in words (\"" + words + "\"), the level as it was" +
					(escaped ? "; THE EXCEPTION ESCAPED (it would end the editor)" : ""));
			}

			host::ModuleLinksCleaned cleaned;
			std::string words;

			Check(host::ModuleLinks_CleanLevel(&level, &cleaned, &words) && cleaned.itemsDropped == 10000 && cleaned.modules == 1, "and with memory, the pass takes the 10,000 out: " + words);
		}
	}

	// ---- (2c) a list the writer will not take (more than kModuleLinksMostItems links once cleaned): it is not counted as cleaned, it is said, and it alone does not change the level.
	// Module 1 has 100,001 links to module 3 and one to no module; module 2 (in the second level) has one link to module 3 and one to no module.
	{
		std::vector<int> longList(100001, 3);

		longList.insert(longList.begin() + 500, 99999);

		std::string const folder = argv[2];
		std::string const alone = folder + "\\unwritable-links-alone.rif", beside = folder + "\\unwritable-links-beside.rif";

		CreateDirectoryA(folder.c_str(), nullptr);
		Check(WriteMadeLevel(alone, { ModuleWithLinks("Long", 1, longList), ModuleWithLinks("Empty", 3, {}) }), "a level made: a module with a list too long to write back, beside an empty one");
		Check(WriteMadeLevel(beside, { ModuleWithLinks("Long", 1, longList), ModuleWithLinks("Short", 2, { 3, 99999 }), ModuleWithLinks("Empty", 3, {}) }), "a level made: the same with a module with one link to no module");

		{
			OpenLevelFile level;

			Check(level.Open(alone.c_str()) == LevelOpenResult::Opened && level.Level(), "the game's loader takes the first");

			unsigned const changes = level.Changes();
			host::ModuleLinksCleaned cleaned;
			std::string words;
			bool const ok = host::ModuleLinks_CleanLevel(&level, &cleaned, &words);
			std::vector<host::LinkItem> held;

			host::ReadModuleLinks(level.Level(), 1, &held);
			Check(!ok && cleaned.modules == 0 && cleaned.itemsDropped == 0 && level.Changes() == changes && held.size() == longList.size(),
				"the list too long to write: not counted as cleaned (" + std::to_string(cleaned.modules) + " modules, " + std::to_string(cleaned.itemsDropped) + " links), the level as it was, the list as it was (" +
				std::to_string(held.size()) + " links)");
			Check(words.find("module 1") != std::string::npos, "and said, by number: \"" + words + "\"");
		}

		{
			OpenLevelFile level;

			Check(level.Open(beside.c_str()) == LevelOpenResult::Opened && level.Level(), "the game's loader takes the second");

			host::ModuleLinksCleaned cleaned;
			std::string words;
			bool const ok = host::ModuleLinks_CleanLevel(&level, &cleaned, &words);
			std::vector<host::LinkItem> longHeld, shortHeld;

			host::ReadModuleLinks(level.Level(), 1, &longHeld);
			host::ReadModuleLinks(level.Level(), 2, &shortHeld);
			Check(cleaned.modules == 1 && cleaned.itemsDropped == 1 && Words(shortHeld) == "3/0", "beside it, the module with one dangling link is counted and written: " + Words(shortHeld) + " (" + std::to_string(cleaned.modules) +
				" modules, " + std::to_string(cleaned.itemsDropped) + " links)");
			Check(!ok && longHeld.size() == longList.size() && words.find("module 1") != std::string::npos, "and the long one is left as it was and said: \"" + words + "\"");
		}
	}

	// ---- (2d) two modules that carry one number: the FIRST of them, in the level's order, is the one the number names, for its list and for its ID; a first without a list ends the look
	{
		std::string const folder = argv[2];
		std::string const twins = folder + "\\twin-numbers.rif";

		Check(WriteMadeLevel(twins, { ModuleWithLinks("Plain", 1, {}), ModuleWithLinks("Listed", 1, { 2 }), ModuleWithLinks("Other", 2, { 1, 99999 }) }),
			"a level made: two modules of number 1, the first with no list of links, the second with one");

		OpenLevelFile level;

		Check(level.Open(twins.c_str()) == LevelOpenResult::Opened && level.Level(), "the game's loader takes it");

		std::vector<host::LinkItem> first, other;
		uint8_t id[8];
		List<Object_Chunk *> objects;
		Object_Chunk *firstOne = nullptr;

		level.Level()->list_objects(&objects);

		for (LIF<Object_Chunk *> each(&objects); !each.done() && !firstOne; each.next())
		{
			firstOne = each() && each()->object_data.index_num == 1 ? each() : nullptr;
		}

		Check(!host::ReadModuleLinks(level.Level(), 1, &first), "the number 1 names the first of the two: it has no list, and the look ends there (the second's list is not read)");
		Check(host::ReadModuleLinks(level.Level(), 2, &other) && Words(other) == "1/0 99999/0", "a module of its own number has its list: " + Words(other));
		Check(firstOne && host::ModuleIdOfIndex(level.Level(), 1, id) && memcmp(id, &firstOne->object_data.ID, 8) == 0, "and the ID the number names is the first's");

		host::ModuleLinksCleaned cleaned;
		std::string words;

		Check(host::ModuleLinks_CleanLevel(&level, &cleaned, &words) && cleaned.modules == 1 && cleaned.itemsDropped == 1, "the pass takes the one link to no module out of module 2: " + words);
	}

	// ---- (2e) a level of 20,000 modules, one of them with a link to no module: the pass is not a walk of the whole level for each module
	{
		std::vector<Bytes> modules;

		for (int number = 1; number <= 20000; number++)
		{
			modules.push_back(ModuleWithLinks(("Room" + std::to_string(number)).c_str(), number, number == 7 ? std::vector<int>{ 8, 99999 } : std::vector<int>()));
		}

		std::string const many = std::string(argv[2]) + "\\twenty-thousand-modules.rif";

		Check(WriteMadeLevel(many, modules), "a level made: 20,000 modules, module 7 with links to module 8 and to no module");

		OpenLevelFile level;

		Check(level.Open(many.c_str()) == LevelOpenResult::Opened && level.Level(), "the game's loader takes it");

		host::ModuleLinksCleaned cleaned;
		std::string words;
		auto const start = std::chrono::steady_clock::now();
		bool const ok = host::ModuleLinks_CleanLevel(&level, &cleaned, &words);
		long long const milliseconds = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - start).count();
		std::vector<host::LinkItem> seven;

		host::ReadModuleLinks(level.Level(), 7, &seven);
		Check(ok && cleaned.modules == 1 && cleaned.itemsDropped == 1 && Words(seven) == "8/0", "the pass took the one link out of module 7: " + Words(seven) + " " + words);
		Check(milliseconds < 3000, "and in under 3000 ms: " + std::to_string(milliseconds) + " ms");
	}

	// ---- (2f) lists written and lists taken away in one pass: modules 1..90; the ones that are a multiple of 3 name only modules (nothing to do), the ones that are 1 more than a multiple
	// of 3 hold one link to a module and one to no module (a list written), the others hold one link to no module (the list is taken away). Every module's list afterwards is what the rule item
	// by item gives, and each module is counted once, when its list was written or taken away.
	{
		std::vector<Bytes> modules;
		std::vector<std::vector<int>> given;
		std::set<int> numbers;

		for (int number = 1; number <= 90; number++)
		{
			std::vector<int> links = number % 3 == 0 ? std::vector<int>{ number == 90 ? 1 : number + 1 } : number % 3 == 1 ? std::vector<int>{ number + 2, 99999 } : std::vector<int>{ 99999 };

			given.push_back(links);
			numbers.insert(number);
			modules.push_back(ModuleWithLinks(("Room" + std::to_string(number)).c_str(), number, links));
		}

		std::string const mixed = std::string(argv[2]) + "\\mixed-links.rif";

		Check(WriteMadeLevel(mixed, modules), "a level made: 90 modules, a third with nothing to take out, a third with a link to no module beside a link to a module, a third with only a link to no module");

		OpenLevelFile level;

		Check(level.Open(mixed.c_str()) == LevelOpenResult::Opened && level.Level(), "the game's loader takes it");

		auto const modulesAre = [&numbers](int32_t index) { return numbers.count((int)index) != 0; };
		size_t wantModules = 0, wantDropped = 0, wantEmptied = 0;
		std::vector<std::string> wantWords;

		for (size_t k = 0; k < given.size(); k++)
		{
			std::vector<host::LinkItem> items;

			for (int const to : given[k])
			{
				items.push_back(Item(to, 0));
			}

			size_t dropped = 0;
			bool const changed = OneAtATime(&items, modulesAre, &dropped);

			wantModules += changed ? 1 : 0;
			wantDropped += dropped;
			wantEmptied += changed && items.empty() ? 1 : 0;
			wantWords.push_back(Words(items));
		}

		host::ModuleLinksCleaned cleaned;
		std::string words;
		bool const ok = host::ModuleLinks_CleanLevel(&level, &cleaned, &words);
		int different = 0;

		for (int number = 1; number <= 90; number++)
		{
			std::vector<host::LinkItem> now;

			host::ReadModuleLinks(level.Level(), number, &now);
			different += Words(now) == wantWords[(size_t)number - 1] ? 0 : 1;
		}

		Check(ok && cleaned.modules == wantModules && cleaned.itemsDropped == wantDropped && cleaned.emptied == wantEmptied, "the pass counted each module once: " + std::to_string(cleaned.modules) + " modules, " +
			std::to_string(cleaned.itemsDropped) + " links, " + std::to_string(cleaned.emptied) + " emptied (the rule item by item: " + std::to_string(wantModules) + ", " + std::to_string(wantDropped) + ", " +
			std::to_string(wantEmptied) + ") " + words);
		Check(different == 0, "and the list of every module is what the rule item by item gives (" + std::to_string(different) + " differ)");
	}

	// ---- (2g) a level of 2,000 modules, every one holding one link to no module: every module's list is taken away, and that is not one swap of the level for each
	{
		std::vector<Bytes> modules;

		for (int number = 1; number <= 2000; number++)
		{
			modules.push_back(ModuleWithLinks(("Room" + std::to_string(number)).c_str(), number, { 99999 }));
		}

		std::string const every = std::string(argv[2]) + "\\every-module-emptied.rif";

		Check(WriteMadeLevel(every, modules), "a level made: 2,000 modules, each with one link to no module");

		OpenLevelFile level;

		Check(level.Open(every.c_str()) == LevelOpenResult::Opened && level.Level(), "the game's loader takes it");

		host::ModuleLinksCleaned cleaned;
		std::string words;
		auto const start = std::chrono::steady_clock::now();
		bool const ok = host::ModuleLinks_CleanLevel(&level, &cleaned, &words);
		long long const milliseconds = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - start).count();
		std::vector<host::LinkItem> any;

		Check(ok && cleaned.modules == 2000 && cleaned.itemsDropped == 2000 && cleaned.emptied == 2000 && !host::ReadModuleLinks(level.Level(), 1000, &any), "every list was taken away and counted: " +
			std::to_string(cleaned.modules) + " modules " + words);
		Check(milliseconds < 3000, "and in under 3000 ms: " + std::to_string(milliseconds) + " ms");
	}

	// ---- (2g2) what the two many-writers do with two objects of one number and two of one name, pinned: the FIRST of a number or of a name is the one written, the second stays as it was
	{
		std::string const same = std::string(argv[2]) + "\\same-number-and-name.rif";

		Check(WriteMadeLevel(same, { ModuleWithLinks("A", 1, { 3 }), ModuleWithLinks("B", 1, { 3 }), ModuleWithLinks("Twin", 5, { 3 }), ModuleWithLinks("Twin", 6, { 3 }), ModuleWithLinks("Three", 3, {}) }),
			"a level made: two modules of the number 1 (A, B), two named Twin (numbers 5 and 6), each with a link to module 3");

		OpenLevelFile level;

		Check(level.Open(same.c_str()) == LevelOpenResult::Opened && level.Level(), "the game's loader takes it");

		auto const listsOf = [&level](char const *name) -> int
		{
			List<Object_Chunk *> objects;
			int count = -1;

			level.Level()->list_objects(&objects);

			for (LIF<Object_Chunk *> each(&objects); !each.done(); each.next())
			{
				if (each() && strcmp(each()->object_data.o_name, name) == 0)
				{
					Chunk_With_Children *const module = (Chunk_With_Children *)each()->lookup_single_child("MODULEDT");
					Chunk *const links = module ? module->lookup_single_child("VMDARRAY") : nullptr;

					count = links && !links->r_u_miscellaneous() ? ((VModule_Array_Chunk *)links)->num_array_items : 0;
					break;
				}
			}

			return count;
		};

		// BY NUMBER: a removal for the number 1 takes the list from A, the first of that number
		host::ModuleChildEdit remove;

		remove.objectIndex = 1;
		memset(remove.name, 0, sizeof(remove.name));
		memcpy(remove.name, "VMDARRAY", 8);
		remove.remove = true;

		std::vector<bool> taken;

		Check(host::SetModuleChildrenMany(&level, { remove }, &taken) == host::ObjectEditResult::Done && taken.size() == 1 && taken[0], "a removal for the number 1 is written");
		Check(listsOf("A") == 0 && listsOf("B") == 1, "and it took the list from A, the first of the number: A holds none, B holds its one");

		// BY NAME: an edit by the ID of module 6 (named Twin, as module 5 is) is written to the first object of that name
		host::ModuleLinksFor edit;

		Check(host::ModuleIdOfIndex(level.Level(), 6, edit.id), "module 6 has an ID");

		host::ModuleLinkItem const two[2] = { { 3, 0, 0, 0 }, { 3, 0, 0, 0 } };

		edit.items.assign(two, two + 2);

		std::vector<bool> written;

		Check(host::SetModuleLinksMany(&level, { edit }, &written) == host::ObjectEditResult::Done && written.size() == 1 && written[0], "a list for module 6 is written");
		Check(listsOf("Twin") == 2, "and it went to the first object named Twin (its list is the two links now)");
	}

	// ---- (2h) and (2i) 20,000 modules each with something to take out: every module with one link to no module (every list is taken away: 20,000 removals), and every module with one link
	// to a module and one to no module (every list is written: 20,000 edits). Each in under 3000 ms.
	for (int whole = 0; whole < 2; whole++)
	{
		std::vector<Bytes> modules;

		for (int number = 1; number <= 20000; number++)
		{
			std::vector<int> links = whole == 0 ? std::vector<int>{ 99999 } : std::vector<int>{ number % 20000 + 1, 99999 };

			modules.push_back(ModuleWithLinks(("Room" + std::to_string(number)).c_str(), number, links));
		}

		std::string const path = std::string(argv[2]) + (whole == 0 ? "\\twenty-thousand-emptied.rif" : "\\twenty-thousand-written.rif");

		Check(WriteMadeLevel(path, modules), whole == 0 ? "a level made: 20,000 modules, each with one link to no module" : "a level made: 20,000 modules, each with one link to a module and one to no module");

		OpenLevelFile level;

		Check(level.Open(path.c_str()) == LevelOpenResult::Opened && level.Level(), "the game's loader takes it");

		host::ModuleLinksCleaned cleaned;
		std::string words;
		auto const start = std::chrono::steady_clock::now();
		bool const ok = host::ModuleLinks_CleanLevel(&level, &cleaned, &words);
		long long const milliseconds = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - start).count();

		Check(ok && cleaned.modules == 20000 && cleaned.itemsDropped == 20000 && cleaned.emptied == (whole == 0 ? 20000u : 0u), std::string("every module's list was ") + (whole == 0 ? "taken away" : "written") + " and counted: " +
			std::to_string(cleaned.modules) + " modules, " + std::to_string(cleaned.itemsDropped) + " links, " + std::to_string(cleaned.emptied) + " emptied " + words);
		Check(milliseconds < 3000, std::string(whole == 0 ? "20,000 lists taken away" : "20,000 lists written") + " in under 3000 ms: " + std::to_string(milliseconds) + " ms");
	}

	// ---- (3) the stock levels: how many links name no module (a count, not a check)
	for (int a = 3; a < argc; a++)
	{
		OpenLevelFile level;

		if (level.Open(argv[a]) != LevelOpenResult::Opened || !level.Level())
		{
			printf("  (%s: not opened)\n", argv[a]);
			continue;
		}

		std::set<int32_t> modules;
		size_t links = 0, dangling = 0, withDangling = 0;

		host::ModuleIndexes(level.Level(), &modules);

		for (int32_t const m : modules)
		{
			std::vector<host::LinkItem> items;
			size_t here = 0;

			host::ReadModuleLinks(level.Level(), m, &items);
			links += items.size();

			for (host::LinkItem const &item : items)
			{
				here += modules.count(item.objectIndex) ? 0 : 1;
			}

			dangling += here;
			withDangling += here ? 1 : 0;
		}

		char const *const slash = strrchr(argv[a], '\\');

		printf("  (%s: %zu links, %zu name no module, in %zu modules)\n", slash ? slash + 1 : argv[a], links, dangling, withDangling);
	}

	printf("%d checks failed\n", checksFailed);
	return checksFailed ? 1 : 0;
}
