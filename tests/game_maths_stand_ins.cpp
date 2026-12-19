// Stand-ins for what the game's maths.cpp takes from plspecfn.cpp: four functions (MakeNormal, Normalise, Magnitude, _Dot) and one value
// (ll_zero), for the tests that link maths.cpp without plspecfn.cpp: host_parent_sums_test, host_cage_test, tests/scenarios/verify_cage and
// host_movable_special_test (its heading checks, since 2026-12-17).
// Written 2026-12-11 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// Why not plspecfn.cpp itself: it needs the game's modules, strategies and drawing order (module.h, strategy_def.h, kzsort.h, ...), and
// those need most of the game. The code these tests check never calls these four (maths.cpp's VectorDistance, GetNormalVector, MNormalise,
// MatrixFromZVector and MagnitudeOfCrossProduct do, and none of the tested code calls those).
//
// If it ever does, the test must not go on with a made-up number. Each stand-in prints which function was called and ends the test at once
// with exit code 3, so the test fails and names it. Then link the real function, or test that code another way.
//
// These replace the link's /FORCE:UNRESOLVED, which let ANY missing function through: a new call to one linked silently and crashed only
// when the test reached it. Now a function missing from the link stops the build, and the only ones let through are these, by name. (The rest
// maths.cpp needs is linked for real: fast_random.cpp, and winmm.lib for timeGetTime.)

#include <stdio.h>
#include <stdlib.h>   // _exit

#include "3dc.h"
#include "inline.h"     // _Dot's declaration, so a stand-in that doesn't match the game's own doesn't build
#include "prototyp.h"   // MakeNormal's, Normalise's and Magnitude's

// The game's own zero for its 64-bit sums (plspecfn.cpp: {0, 0}), with the same value: maths.cpp declares it extern and compares with it
LONGLONGCH ll_zero = {0, 0};

// Says which stand-in was called, and ends the test as failed
[[noreturn]] static void StandInCalled(char const *name)
{
	printf("  FAILED  %s was called, and this test has only a stand-in for it (tests/game_maths_stand_ins.cpp): link the game's own "
		"(avpx/avpx/engine/maths/plspecfn.cpp) or test that code another way\n", name);
	fflush(stdout);
	_exit(3);
}

void MakeNormal(VECTORCH *, VECTORCH *, VECTORCH *, VECTORCH *)
{
	StandInCalled("MakeNormal");
}

void Normalise(VECTORCH *)
{
	StandInCalled("Normalise");
}

int Magnitude(VECTORCH *)
{
	StandInCalled("Magnitude");
}

int _Dot(VECTORCH *, VECTORCH *)
{
	StandInCalled("_Dot");
}
