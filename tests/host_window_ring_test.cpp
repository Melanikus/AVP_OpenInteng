// host_window_ring_test: the texture window's own take-back ring (openinteng/modes/texture-map/window_ring.h; TM-15): the rules inteng's FUN_0055ff60, FUN_0055f7c0, FUN_0055f960 and FUN_0055fc60 keep, on
// numbers. Written 2026-12-28 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".

#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include <string>
#include <vector>

#include "window_ring.h"

using namespace host;

static int checks = 0;
static int failures = 0;

static void Check(bool good, std::string const &what)
{
	printf("  %s  %s\n", good ? "ok" : "FAILED", what.c_str());
	checks++;
	failures += good ? 0 : 1;
}

// A window of n nodes whose every number is made from a seed, so two windows differ in each of them
static WindowState Window(int32_t seed, size_t n)
{
	WindowState w;

	w.texture = seed;

	for (int i = 0; i < 4; i++)
	{
		w.area[i] = seed * 10 + i;
		w.view[i] = seed * 100 + i;
	}

	for (size_t i = 0; i < n * 2; i++)
	{
		w.nodes.push_back(seed * 1000 + (int32_t)i);
	}

	return w;
}

static bool Same(WindowState const &a, WindowState const &b)
{
	return a.texture == b.texture && a.nodes == b.nodes && a.area[0] == b.area[0] && a.area[1] == b.area[1] && a.area[2] == b.area[2] && a.area[3] == b.area[3] &&
		a.view[0] == b.view[0] && a.view[1] == b.view[1] && a.view[2] == b.view[2] && a.view[3] == b.view[3];
}

int main()
{
	puts("1. the ring's size: 5000 numbers, a record of 9 + 2 n");
	{
		WindowRing ring;

		Check(ring.Start(4) && ring.Stride() == 17 && ring.Records() == 294, "four nodes: stride 17, 294 records");
		Check(ring.Start(3) && ring.Stride() == 15 && ring.Records() == 333, "three nodes: stride 15, 333 records");
		Check(ring.Start(0) && ring.Stride() == 9 && ring.Records() == 555, "no nodes: stride 9, 555 records");
		Check(WindowRing::kNumbers == 5000, "the room is 5000 numbers");

		WindowRing none;

		Check(none.Start(2600) && none.Records() == 0, "a node count whose record does not fit once in the room leaves the ring with no room");
		Check(!none.Record(Window(1, 2600)), "and it records nothing");
		Check(none.Start(1000000) && none.Records() == 0 && !none.Record(Window(1, 1)), "a node count far past the room: taken without trouble, no room, nothing recorded");
	}

	puts("2. a new ring is empty; the same stride at the entry leaves the ring as it is; another stride starts it again");
	{
		WindowRing ring;

		ring.Start(4);

		WindowState now = Window(1, 4);

		Check(!ring.StepBack(&now) && Same(now, Window(1, 4)), "an empty ring has nothing to step back to");
		Check(!ring.StepForward(&now), "and nothing to step forward to");
		Check(ring.Record(Window(1, 4)) && ring.Held() == 1, "a record is held");
		Check(!ring.Start(4) && ring.Held() == 1, "the window entered again with the same node count: the ring is as it was");
		Check(ring.Start(3) && ring.Held() == 0 && ring.StepsForwardOpen() == 0, "entered with another node count: the ring starts empty");
	}

	puts("3. step back swaps the record with the window; step forward swaps it the other way");
	{
		WindowRing ring;

		ring.Start(4);
		ring.Record(Window(1, 4));   // the window as it stood before the first change
		ring.Record(Window(2, 4));   // before the second
		WindowState now = Window(3, 4);   // the window now

		Check(ring.StepBack(&now) && Same(now, Window(2, 4)) && ring.StepsForwardOpen() == 1, "a step back puts the window as it was before the last change");
		Check(ring.StepBack(&now) && Same(now, Window(1, 4)) && ring.StepsForwardOpen() == 2, "a second step back puts the window before the one before");
		Check(!ring.StepBack(&now) && Same(now, Window(1, 4)) && ring.StepsForwardOpen() == 2, "nothing is left to step back to: the window is untouched");
		Check(ring.StepForward(&now) && Same(now, Window(2, 4)) && ring.StepsForwardOpen() == 1, "a step forward undoes the step back: the swap kept the state it took back from");
		Check(ring.StepForward(&now) && Same(now, Window(3, 4)) && ring.StepsForwardOpen() == 0, "and the last one brings the window as it was now");
		Check(!ring.StepForward(&now) && Same(now, Window(3, 4)), "nothing is left to step forward to");
	}

	puts("4. a record after a step back clears what lay ahead");
	{
		WindowRing ring;

		ring.Start(4);
		ring.Record(Window(1, 4));
		ring.Record(Window(2, 4));
		WindowState now = Window(3, 4);

		ring.StepBack(&now);
		Check(ring.StepsForwardOpen() == 1, "one step back is open to go forward");
		Check(ring.Record(Window(9, 4)) && ring.StepsForwardOpen() == 0, "a new record clears the steps back");
		Check(!ring.StepForward(&now), "so there is no step forward any more");
	}

	puts("5. a full ring loses its oldest record");
	{
		WindowRing ring;

		ring.Start(4);

		size_t const room = ring.Records();   // 294

		for (size_t i = 0; i < room + 10; i++)
		{
			ring.Record(Window((int32_t)i + 1, 4));
		}

		Check(ring.Held() == room - 1, "the ring holds one record fewer than its room: 293 steps back at four nodes");

		WindowState now = Window(99999, 4);
		size_t taken = 0;

		while (ring.StepBack(&now))
		{
			taken++;
		}

		Check(taken == room - 1, "so exactly that many steps back are made");
		Check(now.texture == (int32_t)(11 + 1), "that oldest record is the 12th made (the first 11 were lost: 304 made, 293 kept)");
	}

	puts("6. the state and the ring must agree on the node count");
	{
		WindowRing ring;

		ring.Start(4);

		Check(!ring.Record(Window(1, 3)) && ring.Held() == 0, "a state of three nodes is not recorded in a ring of four");
		ring.Record(Window(1, 4));

		WindowState odd = Window(2, 3);

		Check(!ring.StepBack(&odd) && Same(odd, Window(2, 3)) && ring.Held() == 1, "nor stepped with: the state is untouched");
	}

	puts("7. positions wrap round the ring");
	{
		WindowRing ring;

		ring.Start(4);

		size_t const room = ring.Records();

		for (size_t i = 0; i < room * 2 + 5; i++)
		{
			ring.Record(Window((int32_t)i + 1, 4));
		}

		WindowState now = Window(77777, 4);

		Check(ring.StepBack(&now) && now.texture == (int32_t)(room * 2 + 5), "after more records than the room, the last record is the newest made");
		Check(ring.StepForward(&now) && now.texture == 77777, "and a step forward gives the window back");
	}

	puts("the nodes as the floats they are (a node with a fraction, or none, comes back as it went)");
	{
		WindowRing ring;
		WindowState now = Window(1, 2);
		float none = 0.0f;
		uint32_t const noneBits = 0x7fc00001u;

		memcpy(&none, &noneBits, sizeof(none));
		ring.Start(2);
		now.nodes = { 12.375f, -3.0625f, none, 1.0e30f };

		WindowState before = now;

		Check(ring.Record(now), "a window with a fraction, a none and a huge place is recorded");

		WindowState later = Window(2, 2);

		Check(ring.StepBack(&later), "and stepped back to");
		Check(later.nodes.size() == 4 && later.nodes[0] == 12.375f && later.nodes[1] == -3.0625f, "the fractions as they were, not rounded");
		Check(later.nodes.size() == 4 && memcmp(&later.nodes[2], &noneBits, sizeof(noneBits)) == 0 && later.nodes[3] == 1.0e30f, "the none by its bits, and the huge place as it was");
	}

	puts("the ring let go");
	{
		WindowRing ring;

		ring.Start(4);
		ring.Record(Window(1, 4));
		ring.Record(Window(2, 4));

		WindowState now = Window(3, 4);

		Check(ring.Held() == 2, "two records held");
		ring.Clear();
		Check(ring.Held() == 0 && ring.StepsForwardOpen() == 0, "cleared: nothing to step back to, nothing forward");
		Check(!ring.StepBack(&now), "a step back after the clear finds nothing (a level's close empties the ring)");
		Check(ring.Start(4) && ring.Held() == 0, "the next entry starts it afresh, even with the same node count");
	}

	printf("%d checks, %d failed\n", checks, failures);
	return failures ? 1 : 0;
}
