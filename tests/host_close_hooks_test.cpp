// host_close_hooks_test.cpp: the rule for giving a function to a level's close (openinteng/modes/shared/close_hooks.h). Written 2026-12-21 for AVP_OpenInteng. AVP_OpenInteng's own code: see
// License.txt, "AVP_OpenInteng's own code". The rule is pure, so the full list, the repeat and the empty function are each seen here without a level or a view. The program gives back a non-zero result
// if any check failed.
#include <stdio.h>

#include <string>

#include "close_hooks.h"

static int checks = 0, checksFailed = 0;

static void Check(bool good, std::string const &what)
{
	checks++;
	checksFailed += good ? 0 : 1;
	printf("  %s  %s\n", good ? "ok" : "FAILED", what.c_str());
}

typedef void (*Hook)();

static int calls = 0;

static void A() { calls += 1; }
static void B() { calls += 10; }
static void C() { calls += 100; }
static void D() { calls += 1000; }
static void E() { calls += 10000; }

int main()
{
	Hook slots[4] = { nullptr, nullptr, nullptr, nullptr };

	Check(host::CloseHooks_Give(slots, (Hook)nullptr) == false, "an empty function is refused");
	Check(slots[0] == nullptr, "...and no slot was taken by it");
	Check(host::CloseHooks_Give(slots, &A) && host::CloseHooks_Give(slots, &B) && host::CloseHooks_Give(slots, &C) && host::CloseHooks_Give(slots, &D), "four different functions are given");
	Check(slots[0] == &A && slots[1] == &B && slots[2] == &C && slots[3] == &D, "each took the next free slot, in the order given");
	Check(host::CloseHooks_Give(slots, &E) == false, "the fifth, with the list full, is REFUSED (the caller must read this)");
	Check(slots[0] == &A && slots[1] == &B && slots[2] == &C && slots[3] == &D, "...and the list is as it was");
	Check(host::CloseHooks_Give(slots, &B) == true, "a function already given is given again with no refusal, though the list is full");
	Check(host::CloseHooks_Give(slots, &E) == false, "...and the fifth is still refused after that");

	for (Hook const hook : slots)
	{
		if (hook)
		{
			hook();
		}
	}

	Check(calls == 1111, "calling every slot runs the four given once each, never the refused one");
	printf("%d checks, %d failed\n", checks, checksFailed);
	return checksFailed ? 1 : 0;
}
