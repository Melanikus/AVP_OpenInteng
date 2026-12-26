// host_module_links_load_test: a list is loaded into the link tree only when it is sound, and no branch nests past the limit (openinteng/modes/module-linking/module_links.h, LinkTree::Load
// and LinkTree::Branch). Written 2026-12-26 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// Only the tree: no level, no game; every list is made here. A look at a module that never ends is made visible by counting the looks (exists) and throwing past a million, so a list that
// would run forever fails a row and never holds the runner.

#include <stdio.h>

#ifdef _WIN32
#include <windows.h>
#else
#include <pthread.h>
#endif

#include <stdexcept>
#include <string>
#include <vector>

#include "module_links.h"

using namespace host;

// Runs a function on a thread whose stack is small (64 KB): a walk that takes stack for each link of a long chain does not fit, one that takes it only for each level of branches does
static void RunOnASmallStack(void (*work)(void *), void *argument)
{
#ifdef _WIN32
	struct Start { void (*work)(void *); void *argument; } start = { work, argument };
	auto const entry = [](LPVOID given) -> DWORD { Start *const one = (Start *)given; one->work(one->argument); return 0; };
	HANDLE const thread = CreateThread(nullptr, 64 * 1024, entry, &start, 0x00010000 /* the stack size given is the reserved size */, nullptr);

	if (thread)
	{
		WaitForSingleObject(thread, INFINITE);
		CloseHandle(thread);
	}
#else
	struct Start { void (*work)(void *); void *argument; } start = { work, argument };
	pthread_attr_t attributes;
	pthread_t thread;

	pthread_attr_init(&attributes);
	pthread_attr_setstacksize(&attributes, 64 * 1024);

	if (pthread_create(&thread, &attributes, [](void *given) -> void * { Start *const one = (Start *)given; one->work(one->argument); return nullptr; }, &start) == 0)
	{
		pthread_join(thread, nullptr);
	}

	pthread_attr_destroy(&attributes);
#endif
}

static int checks = 0;
static int failures = 0;

static void Check(bool good, std::string const &what)
{
	printf("  %s  %s\n", good ? "ok" : "FAILED", what.c_str());
	checks++;
	failures += good ? 0 : 1;
}

// A list of n items naming modules 1 to n, no branch
static std::vector<LinkItem> Plain(int n)
{
	std::vector<LinkItem> items((size_t)n);

	for (int i = 0; i < n; i++)
	{
		items[(size_t)i] = { 0, 0, 0, i + 1 };
	}

	return items;
}

struct LongChain
{
	bool ran = false;
	bool opened = false, hid = false, viewed = false, notThere = false;
	size_t left = 0;
};

// The longest list a tree takes, every module one link after the other, the last with a branch under it: View, Hide, Open and Delete walk along the chain to its end
static void WorkOnALongChain(void *given)
{
	LongChain *const result = (LongChain *)given;
	LinkTree tree(1000000);
	std::vector<LinkItem> const items = Plain(kLinkListMostItems);

	if (!tree.Load(items.data(), (int)items.size(), [](int32_t) { return true; }) || !tree.Branch(kLinkListMostItems + 5))
	{
		return;
	}

	result->ran = true;
	result->hid = tree.Hide(kLinkListMostItems);
	result->viewed = tree.View(kLinkListMostItems);
	result->opened = tree.Open(kLinkListMostItems);
	result->notThere = !tree.Delete(kLinkListMostItems + 77);
	tree.Delete(kLinkListMostItems);
	result->left = tree.Flatten().size();
}

// What Load does with a list, every module existing: whether it loaded, why not, how many looks it made at the modules, and the items the tree gives back
struct Result
{
	bool loaded = false;
	std::string why;
	long looks = 0;
	bool endless = false;
	std::vector<LinkItem> back;
};

static Result Loaded(std::vector<LinkItem> const &items, std::vector<int> const &missing = std::vector<int>())
{
	Result result;
	LinkTree tree(1000000);
	long looks = 0;

	try
	{
		result.loaded = tree.Load(items.data(), (int)items.size(), [&](int32_t module)
		{
			if (++looks > 1000000)
			{
				throw std::runtime_error("more than a million looks");
			}

			for (int gone : missing)
			{
				if (gone == module)
				{
					return false;
				}
			}

			return true;
		}, &result.why);
	}
	catch (std::runtime_error const &)
	{
		result.endless = true;
	}

	result.looks = looks;

	if (!result.endless)
	{
		result.back = tree.Flatten();
	}

	return result;
}

int main()
{
	puts("1. a list that would never end is refused, not looked at a million times");
	{
		// item 2j (1-based place 2j+1) branches to place 2j+2; item 2j+1 (even place) branches to 128: the second ends AFTER the branch it is in
		std::vector<LinkItem> items = Plain(128);

		for (int p = 0; p < 128; p++)
		{
			items[(size_t)p].branchNo = (p % 2 == 0) ? p + 2 : 128;
		}

		Result const r = Loaded(items);

		Check(!r.endless, "no more than a million looks at the modules");
		Check(!r.loaded && !r.why.empty(), "refused, with words: " + r.why);
		Check(r.back.empty(), "the tree is left as it was (nothing loaded)");
	}

	puts("2. a branch that ends before its own place, or past the end, is refused");
	{
		std::vector<LinkItem> items = Plain(5);

		items[2].branchNo = 2;   // item 3 ends at 2: before its own place
		Check(!Loaded(items).loaded, "a branch that goes back");

		items = Plain(5);
		items[1].branchNo = 6;   // past the end of a list of 5
		Check(!Loaded(items).loaded, "a branch past the end of the list");

		items = Plain(5);
		items[0].branchNo = 3;   // item 1 holds items 2 and 3
		items[1].branchNo = 5;   // item 2 ends after the branch it is in
		Check(!Loaded(items).loaded, "a branch that ends after the branch it is in");
	}

	puts("3. nesting");
	for (int depth : { 64, 65 })
	{
		std::vector<LinkItem> items = Plain(depth + 1);

		for (int p = 0; p < depth; p++)
		{
			items[(size_t)p].branchNo = depth + 1;   // each holds the rest of the list
		}

		Result const r = Loaded(items);

		if (depth <= kLinkMostNesting)
		{
			Check(r.loaded && (int)r.back.size() == depth + 1, "nesting " + std::to_string(depth) + " loads, all " + std::to_string(depth + 1) + " items back");
		}
		else
		{
			Check(!r.loaded && r.back.empty(), "nesting " + std::to_string(depth) + " is refused: " + r.why);
		}
	}

	puts("4. the list's length");
	Check(Loaded(Plain(kLinkListMostItems)).loaded, "16384 items load");
	Check(!Loaded(Plain(kLinkListMostItems + 1)).loaded, "16385 items are refused");
	Check(!Loaded(Plain(0)).endless && Loaded(Plain(0)).loaded, "no items load (an empty list)");

	puts("5. an empty branch keeps loading");
	{
		std::vector<LinkItem> items = Plain(3);

		items[1].branchNo = 2;   // item 2's branch ends at its own 1-based place: nothing in it
		Result const r = Loaded(items);

		Check(r.loaded && r.back.size() == 3, "an item with an empty branch loads, all three items back");
	}

	puts("6. a list shaped like a real one loads as it did");
	{
		// nesting 2, a second branch after the first, and a branch item whose module does not exist. The expected items are what the code gave before the check was added (pinned by a run on it)
		std::vector<LinkItem> items = Plain(10);

		items[0].branchNo = 4;    // item 1 holds 2 to 4
		items[1].branchNo = 3;    // item 2 holds 3
		items[4].branchNo = 9;    // item 5 holds 6 to 9
		items[5].branchNo = 8;    // item 6 holds 7 and 8 (module 6 is gone: it loads as no node and its branch number is not looked at)
		Result const r = Loaded(items, { 6 });

		Check(r.loaded, "loads");

		std::string out;

		for (LinkItem const &one : r.back)
		{
			out += (out.empty() ? "" : " ") + std::to_string(one.objectIndex) + ":" + std::to_string(one.branchNo);
		}

		Check(out == "1:4 2:3 3:0 4:0 5:0 7:0 8:0 9:0 10:0", "the items the tree gives back: " + out);
	}

	puts("7. Branch stops at the limit and leaves the tree as it was");
	{
		LinkTree tree(1000000);
		bool all = true;

		for (int k = 0; k < kLinkMostNesting; k++)
		{
			all = all && tree.Branch(k + 1);
		}

		Check(all, "64 branches, one inside the other");

		tree.ClearChanged();

		size_t const before = tree.Flatten().size();

		bool tooDeep = false;

		Check(!tree.Branch(500, &tooDeep) && tooDeep, "the 65th is refused, and says it is the depth");
		Check(tree.Flatten().size() == before && !tree.Changed(), "the tree is as it was, and not marked changed");
	}

	puts("8. Add Reverse Links' path stops at the limit, so the list written loads again");
	{
		LinkTree tree(1000000);
		std::vector<int32_t> path;

		for (int k = 0; k < kLinkMostNesting + 6; k++)
		{
			path.push_back(2000 + k);
		}

		bool const whole = tree.AddReversePath(path);

		Check(!whole, "a path that had to be cut says so");

		std::vector<LinkItem> const items = tree.Flatten();
		LinkTree again(1000000);
		std::string why;

		bool const loads = again.Load(items.data(), (int)items.size(), [](int32_t) { return true; }, &why);

		Check(loads, "the list the tree gives back loads: " + why);
		Check(items.size() == (size_t)kLinkMostNesting + 1, "the path went in as far as it fits: " + std::to_string((unsigned long long)items.size()) + " items");
	}

	{
		LinkTree tree(1000000);

		Check(tree.AddReversePath(std::vector<int32_t>{ 2000, 2001, 2002 }), "a short path goes in whole, and says so");
	}

	puts("9. a chain of the most items is walked on a small stack");
	{
		LongChain result;

		RunOnASmallStack(WorkOnALongChain, &result);

		Check(result.ran, "the longest list loads and takes a branch under its last item");
		Check(result.hid && result.viewed, "Hide and View of the last item, which has the branch, find it at the end of the chain");
		Check(result.opened, "Open Branch of it finds it too");
		Check(result.notThere, "Delete of a module that is not in the tree walks the whole chain and finds nothing");
		Check(result.left == (size_t)kLinkListMostItems - 1, "Delete of the last item takes it, and its branch, out: " + std::to_string((unsigned long long)result.left) + " items are left");
	}

	printf("%d checks, %d failed\n", checks, failures);
	return failures == 0 ? 0 : 1;
}
