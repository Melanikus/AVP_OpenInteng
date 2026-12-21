// host_parent_sums_test.cpp: SET PARENT'S SUMS (avpx_parent_sums.h), the editor's side of the game's own test (avpx tests/parent_transform_test.cpp,
// Set Parent's game side at f75f1d64), row for row: the same six turns and the same two places, each pair's stored turn and stored place against the game's test's
// own (its rows file, parent_transform_rows-f75f1d64.txt, copied in below: this test needs nothing outside the tree). Written 2026-12-08 for
// AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <limits>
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

	// THE POSE THE GAME PUTS A CHILD AT EVERY FRAME (ParentSums_CarriedPose; the editor's Play Track carries riders by it)
	// 1. the same 36 pairs the other way: the stored turn and place the game's test gives, carried from the parent's pose at its start, put the child back where it was and as it was turned
	{
		int carried = 0;

		for (int parent = 0; parent < 6; parent++)
		{
			for (int child = 0; child < 6; child++)
			{
				int32_t p[9], c[9], stored[3], world[3], matrix[9];
				float storedTurn[4];

				host::ParentSums_TrackTurn(kTurns[parent], p);
				host::ParentSums_TrackTurn(kTurns[child], c);   // a placed object's turn is QuatToMat's own matrix of its quaternion (avpx_parent_sums.h)

				bool const made = host::ParentSums_ChildInParentFrame(parentAt, p, childAt, kTurns[child], stored, storedTurn) && host::ParentSums_CarriedPose(parentAt, p, stored, storedTurn, 1.0, world, matrix);
				bool back = made;

				// the library's own give for a place: kParentPlaceGive and 1% of the offset's length
				double const length = sqrt(500.0 * 500.0 + 500.0 * 500.0 + 1200.0 * 1200.0);

				for (int i = 0; i < 3; i++)
				{
					back = back && fabs((double)world[i] - childAt[i]) <= host::kParentPlaceGive + length / 100.0;
				}

				for (int i = 0; i < 9; i++)
				{
					// a placed object's turn is made through Euler angles of 4096 steps to a turn (the game's loader), so it is the quaternion's own matrix only to about 210 in 65536ths (found: 202 to 210 for the
					// 30 degree and the three-axis turns); twice kParentTurnGive holds that, and still refuses a turn that is really another
					back = back && abs(matrix[i] - c[i]) <= 2 * host::kParentTurnGive;
				}

				carried += back ? 1 : 0;
			}
		}

		Check(carried == 36, "carried from the parent's start pose, all 36 pairs of the game's test come back to the child's own place (within the library's own give) and turn (within twice kParentTurnGive, the Euler steps of a placed turn): " + std::to_string(carried) + " of 36");
	}

	// 2. an unturned parent that has moved, a level scale of 2 and a turned child: the child's place is the parent's and the stored place times 2, its turn the stored turn's own matrix
	{
		int32_t identity[9] = { 65536, 0, 0, 0, 65536, 0, 0, 0, 65536 };
		int32_t const moved[3] = { 10000, -20000, 30000 };
		int32_t const stored[3] = { 500, -500, 1200 };
		int32_t world[3], matrix[9], own[9];
		bool const made = host::ParentSums_CarriedPose(moved, identity, stored, kTurns[3], 2.0, world, matrix);

		host::ParentSums_TrackTurn(kTurns[3], own);

		bool same = made && world[0] == 10000 + 1000 && world[1] == -20000 - 1000 && world[2] == 30000 + 2400;

		for (int i = 0; i < 9; i++)
		{
			same = same && abs(matrix[i] - own[i]) <= 2 * host::kParentTurnGive;
		}

		Check(same, "an unturned parent moved to 10000 -20000 30000, a scale of 2: the child is 1000 -1000 2400 from it, turned as stored");
	}

	// 3. the scale cuts toward 0 as the loader's ScaledWithin does: 3 times 0.5 is 1, -3 times 0.5 is -1
	{
		int32_t identity[9] = { 65536, 0, 0, 0, 65536, 0, 0, 0, 65536 };
		int32_t const origin[3] = { 0, 0, 0 };
		int32_t const stored[3] = { 3, -3, 5 };
		int32_t world[3], matrix[9];

		Check(host::ParentSums_CarriedPose(origin, identity, stored, kTurns[0], 0.5, world, matrix) && world[0] == 1 && world[1] == -1 && world[2] == 2, "a scale of 0.5 cuts toward 0: 3 -3 5 become 1 -1 2");
	}

	// 4. hostile: a scale that is not above 0 or not a number, an endless one, and a stored place past the record's limit, each refused with nothing given
	{
		int32_t identity[9] = { 65536, 0, 0, 0, 65536, 0, 0, 0, 65536 };
		int32_t const origin[3] = { 0, 0, 0 };
		int32_t const stored[3] = { 1, 2, 3 };
		int32_t const huge[3] = { (1 << 24) + 1, 0, 0 };
		int32_t world[3] = { 7, 7, 7 }, matrix[9] = { 7, 7, 7, 7, 7, 7, 7, 7, 7 };
		double const notANumber = std::numeric_limits<double>::quiet_NaN();
		double const endless = std::numeric_limits<double>::infinity();

		Check(!host::ParentSums_CarriedPose(origin, identity, stored, kTurns[0], 0.0, world, matrix) && !host::ParentSums_CarriedPose(origin, identity, stored, kTurns[0], -1.0, world, matrix) &&
			!host::ParentSums_CarriedPose(origin, identity, stored, kTurns[0], notANumber, world, matrix) && !host::ParentSums_CarriedPose(origin, identity, stored, kTurns[0], endless, world, matrix) &&
			!host::ParentSums_CarriedPose(origin, identity, huge, kTurns[0], 1.0, world, matrix) && world[0] == 7 && matrix[0] == 7, "a scale of 0, below 0, a NaN or endless, and a stored place past 2^24: refused, nothing given");
	}

	// A stored turn that is no number: the game's cast of it to a whole number is undefined, so none of these reach it (nothing given, the outputs untouched)
	{
		int32_t identity[9] = { 65536, 0, 0, 0, 65536, 0, 0, 0, 65536 };
		int32_t const origin[3] = { 0, 0, 0 };
		int32_t const stored[3] = { 1, 2, 3 };
		float const nan = std::numeric_limits<float>::quiet_NaN(), endless = std::numeric_limits<float>::infinity();
		float const turns[][4] = { { nan, 0, 0, 1 }, { 0, endless, 0, 1 }, { 0, 0, -endless, 1 }, { 0, 0, 0, nan }, { 1e30f, 0, 0, 1 }, { 0, 0, 0, 32768.0f }, { 0, 0, 0, 0 } };
		float const biggest[4] = { 0, 0, 0, 32767.0f };
		int refused = 0;
		int32_t world[3] = { 7, 7, 7 }, matrix[9] = { 7, 7, 7, 7, 7, 7, 7, 7, 7 };

		for (float const *turn : turns)
		{
			refused += !host::ParentSums_CarriedPose(origin, identity, stored, turn, 1.0, world, matrix) ? 1 : 0;
		}

		Check(refused == 7 && world[0] == 7 && matrix[0] == 7, "a stored turn with a NaN, an infinity (either sign), 1e30, 32768 or no length: 7 of 7 refused, nothing given");
		Check(host::ParentSums_CarriedPose(origin, identity, stored, kTurns[1], 1.0, world, matrix) && host::ParentSums_CarriedPose(origin, identity, stored, biggest, 1.0, world, matrix), "and an ordinary turn, and one of 32767, are still taken");
	}

	// A RIDER ON ITS OWN TRACK (ParentSums_TrackRiderPose, the game's AvPxParent_TrackChildInWorld)
	{
		int32_t identity[9] = { 65536, 0, 0, 0, 65536, 0, 0, 0, 65536 };
		int32_t const startPlace[3] = { 1000, 2000, 3000 };      // the carrier at its start, file units
		int32_t const ownPlace[3] = { 1500, 2000, 3800 };        // the rider's own pose at its track's start
		int32_t world[3], matrix[9];

		// 1. the carrier still at its start (scale 1): the rider is exactly at its own pose
		int32_t const startWorld[3] = { 1000, 2000, 3000 };

		Check(host::ParentSums_TrackRiderPose(startPlace, identity, startWorld, identity, ownPlace, identity, 1.0, world, matrix) && world[0] == 1500 && world[1] == 2000 && world[2] == 3800 && memcmp(matrix, identity, sizeof(identity)) == 0,
			"the carrier at its start: the rider on its own track is exactly at its own pose");

		// 2. the carrier moved by (700, -300, 50), unturned: the rider moves by the same, at a scale of 2 the places are twice (game units)
		int32_t const moved[3] = { 2000 + 700, 4000 - 300, 6000 + 50 };

		Check(host::ParentSums_TrackRiderPose(startPlace, identity, moved, identity, ownPlace, identity, 2.0, world, matrix) && world[0] == 3000 + 700 && world[1] == 4000 - 300 && world[2] == 7600 + 50,
			"the carrier moved: the rider is carried by the same move (at a scale of 2, from its place doubled)");

		// 3. the carrier turned a quarter turn about y at its place: the rider's offset from the carrier turns with it (its length stays), its own turn is carried too
		int32_t p[9];
		int32_t const quarter[3] = { 1000, 2000, 3000 };

		host::ParentSums_TrackTurn(kTurns[1], p);   // 90 degrees about y

		bool const made = host::ParentSums_TrackRiderPose(startPlace, identity, quarter, p, ownPlace, identity, 1.0, world, matrix);
		double const before = sqrt(500.0 * 500.0 + 800.0 * 800.0), after = sqrt((double)(world[0] - 1000) * (world[0] - 1000) + (double)(world[2] - 3000) * (world[2] - 3000));

		Check(made && world[1] == 2000 && fabs(before - after) < 3.0 && (abs(world[0] - 1500) > 100 || abs(world[2] - 3800) > 100), "the carrier turned: the rider swings round it at the same distance, and is no longer where it was");

		// 3b. a rider PLAYED along its own track: ParentSums_TrackRiderPoseNow with its own pose given where its track has put it now (game units). With the own place its start place times the scale it is
		// the same as ParentSums_TrackRiderPose; with the rider moved by (400, -900, 250) on its own track and the carrier unturned and moved by (700, -300, 50), the rider is carried by the carrier's move on top
		{
			int32_t const scaledOwn[3] = { 1500 * 2, 2000 * 2, 3800 * 2 };
			int32_t const movedCarrier[3] = { 2000 + 700, 4000 - 300, 6000 + 50 };
			int32_t viaStart[3], viaNow[3], mA[9], mB[9];
			bool const a = host::ParentSums_TrackRiderPose(startPlace, identity, movedCarrier, identity, ownPlace, identity, 2.0, viaStart, mA);
			bool const b = host::ParentSums_TrackRiderPoseNow(startPlace, identity, movedCarrier, identity, scaledOwn, identity, 2.0, viaNow, mB);

			Check(a && b && memcmp(viaStart, viaNow, sizeof(viaNow)) == 0 && memcmp(mA, mB, sizeof(mB)) == 0, "a rider whose own pose is its start pose gives the same carried either way (Now and the start-pose call)");

			int32_t const playedOwn[3] = { scaledOwn[0] + 400, scaledOwn[1] - 900, scaledOwn[2] + 250 };
			int32_t played[3], mC[9];

			Check(host::ParentSums_TrackRiderPoseNow(startPlace, identity, movedCarrier, identity, playedOwn, identity, 2.0, played, mC) && played[0] == viaNow[0] + 400 && played[1] == viaNow[1] - 900 && played[2] == viaNow[2] + 250,
				"the rider moved by (400, -900, 250) on its own track, the carrier unturned: it is carried by the carrier's move and is that far on its own as well");

			int32_t const farWorld[3] = { 2000000000, 0, 0 };
			int32_t none[3] = { 7, 7, 7 }, noneM[9];

			Check(!host::ParentSums_TrackRiderPoseNow(startPlace, identity, movedCarrier, identity, farWorld, identity, 2.0, none, noneM) && !host::ParentSums_TrackRiderPoseNow(startPlace, identity, movedCarrier, identity, scaledOwn, identity, 0.0, none, noneM) && none[0] == 7,
				"an own place past 2^30 or a scale of 0 is refused, nothing given");
		}

		// 4. hostile: a scale that is not above 0, a place past 2^30
		int32_t const far[3] = { 2000000000, 0, 0 };

		Check(!host::ParentSums_TrackRiderPose(startPlace, identity, startWorld, identity, ownPlace, identity, 0.0, world, matrix) && !host::ParentSums_TrackRiderPose(startPlace, identity, far, identity, ownPlace, identity, 1.0, world, matrix),
			"a scale of 0 and a carrier place past 2^30: refused");
	}

	printf("%d checks, %d failed\n", checks, checksFailed);
	return checksFailed == 0 ? 0 : 1;
}
