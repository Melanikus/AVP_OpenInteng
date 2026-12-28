// host_tap_places_test.cpp: the rules of Create's places for a water tap (tap_places.h), pure maths with no level and no window. Written 2026-12-27 for AVP_OpenInteng. AVP_OpenInteng's own code: see
// License.txt, "AVP_OpenInteng's own code".
//
// WHAT IT TESTS:
// - a FLOOR is a face whose normal points up by more than 0.7 of its length (the world's y grows down, so up is -y): straight up, tilted a little, and the edge cases either side of 0.7; never a wall, a
//   ceiling, a face pointing a little up only, or a zero normal;
// - a ROOM UNDER A SOURCE: a box overlapping the footprint's square in x and in z (touching counts) and reaching down to the tap's height less 100; one that stops short in x, in z or above the tap is no room;
//   a tap ABOVE a room's top (smaller y) has the room under it; one more than 100 BELOW the room's lowest side has none;
// - the words are the ones the scenes and the status line say.

#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include <string>

#include "tap_places.h"

static int checks = 0, checksFailed = 0;

static void Check(bool ok, std::string const &what)
{
	checks++;

	if (!ok)
	{
		checksFailed++;
		printf("  FAILED  %s\n", what.c_str());
	}
	else
	{
		printf("  ok  %s\n", what.c_str());
	}
}

static bool Floor(int32_t x, int32_t y, int32_t z)
{
	int32_t const normal[3] = { x, y, z };

	return TapPlaces::IsFloor(normal);
}

int main()
{
	int32_t const one = TapPlaces::kOne;

	// 1. THE FLOOR
	Check(Floor(0, -one, 0), "a normal straight up (y down: -y) is a floor");
	Check(Floor(one / 4, -(one * 96) / 100, 0), "a face tilted a little off up is a floor");
	Check(Floor(0, -(one * 71) / 100, (one * 70) / 100), "an up part of 0.71 is a floor");
	Check(!Floor(0, -(one * 70) / 100, (one * 71) / 100), "an up part of 0.70 is not (it must be over 0.7)");
	Check(!Floor(0, -(one * 69) / 100, (one * 72) / 100), "an up part of 0.69 is not");
	Check(!Floor(one, 0, 0), "a wall (a normal along x) is not a floor");
	Check(!Floor(0, 0, -one), "a wall (a normal along z) is not a floor");
	Check(!Floor(0, one, 0), "a ceiling (a normal pointing down, +y) is not a floor");
	Check(!Floor(0, 0, 0), "no normal is not a floor");

	// 2. THE ROOM UNDER A SOURCE: a room 0..10000 in x and z, y from -3000 (its top) to 0 (its floor)
	long long const low[3] = { 0, -3000, 0 }, high[3] = { 10000, 0, 10000 };

	Check(TapPlaces::RoomUnder(low, high, 5000, -1500, 5000, 500, 500), "a tap inside the room has it under");
	Check(TapPlaces::RoomUnder(low, high, 5000, -9000, 5000, 500, 500), "a tap ABOVE the room's top (a smaller y) has the room under it");
	Check(TapPlaces::RoomUnder(low, high, 5000, 100, 5000, 500, 500), "a tap 100 below the room's lowest side still counts");
	Check(!TapPlaces::RoomUnder(low, high, 5000, 101, 5000, 500, 500), "a tap 101 below the room's lowest side has none");
	Check(!TapPlaces::RoomUnder(low, high, 12000, -1500, 5000, 500, 500), "a tap beside the room in x has none");
	Check(!TapPlaces::RoomUnder(low, high, 5000, -1500, -2000, 500, 500), "a tap beside the room in z has none");
	Check(TapPlaces::RoomUnder(low, high, 10500, -1500, 5000, 500, 500), "a footprint that touches the room's side in x counts");
	Check(!TapPlaces::RoomUnder(low, high, 10501, -1500, 5000, 500, 500), "a footprint one millimetre off the room's side in x does not");
	Check(TapPlaces::RoomUnder(low, high, 5000, -1500, -500, 500, 500), "a footprint that touches the room's side in z counts");
	Check(!TapPlaces::RoomUnder(low, high, 5000, -1500, -501, 500, 500), "a footprint one millimetre off the room's side in z does not");
	Check(TapPlaces::RoomUnder(low, high, 12000, -1500, 5000, 2000, 500), "a wide footprint reaches the room from beside it (half side 2000)");

	// 3. THE WORDS
	Check(strcmp(TapPlaces::kNoFloorWords, "the view's middle meets no floor") == 0, "the drain's words");
	Check(strcmp(TapPlaces::kNoRoomWords, "no room lies under it, and the game pours nothing for it") == 0, "the source's words");
	Check(strcmp(TapPlaces::kNoRoomLineWords, "no room under it") == 0, "the words on a saved tap's line");
	Check(strcmp(TapPlaces::kNamedLimit, "the flood carries water on two floors a cell; a source or drain on a floor under two others does nothing yet") == 0, "the named limit, word for word");

	printf("%d checks, %d failed\n", checks, checksFailed);
	return checksFailed == 0 ? 0 : 1;
}
