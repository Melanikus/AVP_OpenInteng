// checked_size_test.cpp: the test of SizeSub and SizeAdd (openinteng/platform/linux/stand-ins/checked_size.h). Written 2026-12-20 for the Open Inteng Linux stand-ins.
// It is a program of its own and opens no window: CMakeLists.txt builds it with the editor, and "ctest --test-dir <build folder>" runs it.
//
// WHAT IT CHECKS. The two say "yes" with the right answer when the answer fits, and "no" (false, the answer left as it was) at the edges where a plain - or + would wrap round:
// 0 - 1, the same number twice, the biggest size and 1, INT_MAX and a size around it, and the biggest size twice.
#include <limits.h>
#include <stdint.h>
#include <stdio.h>

#include "../../openinteng/platform/linux/stand-ins/checked_size.h"

static int checksRun = 0, checksFailed = 0;

static void SizeTest_Check(bool holds, const char *what)
{
	checksRun++;

	if (holds)
	{
		printf("  ok %s\n", what);
	}
	else
	{
		checksFailed++;
		printf("  FAILED %s\n", what);
	}
}

int main()
{
	size_t const most = ~(size_t)0;
	size_t answer = 12345;

	// SizeSub
	SizeTest_Check(SizeSub(5, 3, &answer) && answer == 2, "5 - 3 is 2");
	answer = 12345;
	SizeTest_Check(!SizeSub(0, 1, &answer) && answer == 12345, "0 - 1 is refused and the answer is left as it was");
	answer = 12345;
	SizeTest_Check(!SizeSub(3, 5, &answer) && answer == 12345, "3 - 5 is refused");
	SizeTest_Check(SizeSub(7, 7, &answer) && answer == 0, "7 - 7 is 0");
	SizeTest_Check(SizeSub(most, most, &answer) && answer == 0, "the biggest size minus itself is 0");
	SizeTest_Check(SizeSub(most, 0, &answer) && answer == most, "the biggest size minus 0 is itself");
	answer = 12345;
	SizeTest_Check(!SizeSub(0, most, &answer) && answer == 12345, "0 - the biggest size is refused");
	SizeTest_Check(SizeSub((size_t)INT_MAX, (size_t)INT_MAX, &answer) && answer == 0, "INT_MAX - INT_MAX is 0");
	answer = 12345;
	SizeTest_Check(!SizeSub((size_t)INT_MAX, (size_t)INT_MAX + 1, &answer) && answer == 12345, "INT_MAX - (INT_MAX + 1) is refused");

	// SizeAdd
	SizeTest_Check(SizeAdd(2, 3, &answer) && answer == 5, "2 + 3 is 5");
	SizeTest_Check(SizeAdd(0, 0, &answer) && answer == 0, "0 + 0 is 0");
	SizeTest_Check(SizeAdd(most - 1, 1, &answer) && answer == most, "the biggest size less one, plus 1, is the biggest size");
	answer = 12345;
	SizeTest_Check(!SizeAdd(most, 1, &answer) && answer == 12345, "the biggest size + 1 is refused and the answer is left as it was");
	answer = 12345;
	SizeTest_Check(!SizeAdd(1, most, &answer) && answer == 12345, "1 + the biggest size is refused");
	answer = 12345;
	SizeTest_Check(!SizeAdd(most, most, &answer) && answer == 12345, "the biggest size twice is refused");
	SizeTest_Check(SizeAdd((size_t)INT_MAX, 1, &answer) && answer == (size_t)INT_MAX + 1, "INT_MAX + 1 is read as a size, not as a wrapped int");
	SizeTest_Check(SizeAdd(most, 0, &answer) && answer == most, "the biggest size + 0 is itself");

	printf("checks %d; failed %d\n", checksRun, checksFailed);
	return checksFailed == 0 ? 0 : 1;
}
