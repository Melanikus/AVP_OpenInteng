// host_parent_sums_test.cpp: SET PARENT'S SUMS (avpx_parent_sums.h), the editor's side of the game's own test (avpx tests/parent_transform_test.cpp,
// Set Parent's game side at f75f1d64), row for row: the same six turns and the same two places, each pair's stored turn and stored place against the game's test's
// own (its rows file, parent_transform_rows-f75f1d64.txt, copied in below: this test needs nothing outside the tree). Written 2026-12-08 for
// AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#include <string>

#include "avpx_parent_sums.h"

static int checks = 0, checksFailed = 0;

static void Check(bool good, std::string const &what)
{
	checks++;
	checksFailed += good ? 0 : 1;
	printf("  %s  %s\n", good ? "ok" : "FAILED", what.c_str());
}

int main()
{
	// the game's test's turns, as a level file holds them (x y z w): none, 90 degrees about y, 30 about x, -60 about z, 45 about y, one about all three
	float const kTurns[6][4] = {
		{ 0.0f, 0.0f, 0.0f, 1.0f },
		{ 0.0f, 0.70710678f, 0.0f, 0.70710678f },
		{ 0.25881905f, 0.0f, 0.0f, 0.96592583f },
		{ 0.0f, 0.0f, -0.5f, 0.86602540f },
		{ 0.0f, 0.38268343f, 0.0f, 0.92387953f },
		{ 0.10050378f, 0.30151134f, -0.20100756f, 0.92614197f },
	};
	int32_t const parentAt[3] = { 1000, -2000, 3000 };
	int32_t const childAt[3] = { 1500, -2500, 4200 };

	// the game's test's answers (Part 2): parent turn, child turn, the stored turn (6 decimals), the stored place
	struct Row
	{
		int parent, child;
		float turn[4];
		int32_t place[3];
	};

	Row const kRows[] = {
		{ 0, 0, { 0.0f, 0.0f, 0.0f, 1.000000f }, { 500, -500, 1200 } },
		{ 0, 1, { 0.0f, 0.707101f, 0.0f, 0.707112f }, { 500, -500, 1200 } },
		{ 0, 2, { 0.257826f, 0.0f, 0.0f, 0.966191f }, { 500, -500, 1200 } },
		{ 0, 3, { 0.0f, 0.0f, -0.499562f, 0.866278f }, { 500, -500, 1200 } },
		{ 0, 4, { 0.0f, 0.382680f, 0.0f, 0.923881f }, { 500, -500, 1200 } },
		{ 0, 5, { 0.100132f, 0.300372f, -0.200960f, 0.927020f }, { 500, -500, 1200 } },
		{ 1, 0, { 0.0f, -0.707080f, 0.0f, 0.707134f }, { -1200, -500, 499 } },
		{ 1, 1, { 0.0f, 0.000019f, 0.0f, 1.000000f }, { -1200, -500, 499 } },
		{ 1, 2, { 0.182321f, -0.683174f, -0.182310f, 0.683224f }, { -1200, -500, 499 } },
		{ 1, 3, { -0.353229f, -0.612529f, -0.353260f, 0.612572f }, { -1200, -500, 499 } },
		{ 1, 4, { 0.0f, -0.382651f, 0.0f, 0.923893f }, { -1200, -500, 499 } },
		{ 1, 5, { -0.071294f, -0.443083f, -0.212911f, 0.867907f }, { -1200, -500, 499 } },
		{ 2, 0, { -0.258802f, 0.0f, 0.0f, 0.965930f }, { 500, 165, 1288 } },
		{ 2, 1, { -0.183002f, 0.683010f, 0.183002f, 0.683021f }, { 500, 165, 1288 } },
		{ 2, 2, { -0.001007f, 0.0f, 0.0f, 0.999999f }, { 500, 165, 1288 } },
		{ 2, 3, { -0.224191f, 0.129285f, -0.482542f, 0.836766f }, { 500, 165, 1288 } },
		{ 2, 4, { -0.239104f, 0.369641f, 0.099040f, 0.892405f }, { 500, 165, 1288 } },
		{ 2, 5, { -0.143189f, 0.342145f, -0.116380f, 0.921352f }, { 500, 165, 1288 } },
		{ 3, 0, { 0.0f, 0.0f, 0.499994f, 0.866029f }, { 683, 183, 1200 } },
		{ 3, 1, { 0.353545f, 0.612372f, 0.353552f, 0.612378f }, { 683, 183, 1200 } },
		{ 3, 2, { 0.223283f, -0.128911f, 0.483089f, 0.836751f }, { 683, 183, 1200 } },
		{ 3, 3, { 0.0f, 0.0f, 0.000504f, 1.000000f }, { 683, 183, 1200 } },
		{ 3, 4, { 0.191337f, 0.331411f, 0.461939f, 0.800106f }, { 683, 183, 1200 } },
		{ 3, 5, { 0.236906f, 0.210068f, 0.289467f, 0.903303f }, { 683, 183, 1200 } },
		{ 4, 0, { 0.0f, -0.382674f, 0.0f, 0.923884f }, { -496, -500, 1201 } },
		{ 4, 1, { 0.0f, 0.382693f, 0.0f, 0.923876f }, { -496, -500, 1201 } },
		{ 4, 2, { 0.238205f, -0.369734f, -0.098666f, 0.892648f }, { -496, -500, 1201 } },
		{ 4, 3, { -0.191167f, -0.331506f, -0.461540f, 0.800338f }, { -496, -500, 1201 } },
		{ 4, 4, { 0.0f, 0.000015f, 0.0f, 1.000000f }, { -496, -500, 1201 } },
		{ 4, 5, { 0.015610f, -0.077238f, -0.223989f, 0.971401f }, { -496, -500, 1201 } },
		{ 5, 0, { -0.100457f, -0.301363f, 0.200906f, 0.926675f }, { -196, -157, 1369 } },
		{ 5, 1, { 0.071047f, 0.442095f, 0.213146f, 0.868374f }, { -196, -157, 1369 } },
		{ 5, 2, { 0.141860f, -0.342979f, 0.116415f, 0.921243f }, { -196, -157, 1369 } },
		{ 5, 3, { -0.237597f, -0.210912f, -0.288864f, 0.903118f }, { -196, -157, 1369 } },
		{ 5, 4, { -0.015929f, 0.076166f, 0.224086f, 0.971458f }, { -196, -157, 1369 } },
		{ 5, 5, { -0.000561f, -0.000992f, 0.000046f, 0.999999f }, { -196, -157, 1369 } },
	};

	int rows = 0;

	for (Row const &row : kRows)
	{
		int32_t p[9], place[3] = {};
		float turn[4] = {};

		host::ParentSums_TrackTurn(kTurns[row.parent], p);

		bool const made = host::ParentSums_ChildInParentFrame(parentAt, p, childAt, kTurns[row.child], place, turn);
		bool turnSame = made, placeSame = made;

		for (int i = 0; i < 4; i++)
		{
			turnSame = turnSame && fabs(turn[i] - row.turn[i]) <= 0.00001;
		}

		for (int i = 0; i < 3; i++)
		{
			placeSame = placeSame && abs(place[i] - row.place[i]) <= 1;
		}

		char words[200];

		snprintf(words, sizeof(words), "parent %d, child %d: stored turn %.6f %.6f %.6f %.6f, place %d %d %d (the game's test: %.6f %.6f %.6f %.6f, %d %d %d)",
			row.parent, row.child, turn[0], turn[1], turn[2], turn[3], place[0], place[1], place[2], row.turn[0], row.turn[1], row.turn[2], row.turn[3],
			row.place[0], row.place[1], row.place[2]);
		Check(made && turnSame && placeSame, words);
		rows++;
	}

	Check(rows == 36, "every pair of the game's test's six turns: 36 rows");

	// HOSTILE PLACES: a difference past 2^25 is refused, nothing given
	{
		int32_t p[9], place[3] = { 7, 7, 7 };
		float turn[4] = { 7, 7, 7, 7 };
		int32_t const far[3] = { parentAt[0] + (1 << 26), parentAt[1], parentAt[2] };

		host::ParentSums_TrackTurn(kTurns[5], p);
		Check(!host::ParentSums_ChildInParentFrame(parentAt, p, far, kTurns[1], place, turn) && place[0] == 7 && turn[0] == 7,
			"a child 2^26 units from its parent: refused, nothing given (the game's RotateVector would run past a whole number)");
	}

	printf("%d checks, %d failed\n", checks, checksFailed);
	return checksFailed == 0 ? 0 : 1;
}
