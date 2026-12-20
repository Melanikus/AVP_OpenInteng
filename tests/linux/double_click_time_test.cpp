// double_click_time_test.cpp: the double-click time from outside (the X server's resource database) held to the range the editor can use (openinteng/platform/shared/double_click_time.h). Written
// 2026-12-20 for AVP_OpenInteng. It needs no X server and opens nothing: the function is pure.
#include <stdio.h>
#include <limits.h>

#include "double_click_time.h"

using namespace host;

static int checksRun = 0, checksFailed = 0;

static void DoubleClickCheck(bool holds, char const *what)
{
	checksRun++;

	if (!holds)
	{
		checksFailed++;
	}

	printf("  %s %s\n", holds ? "ok" : "FAILED", what);
}

int main()
{
	DoubleClickCheck(DoubleClickTime_Held(0) == 500, "none set (0): Windows' own default, 500");
	DoubleClickCheck(DoubleClickTime_Held(-1) == 500, "a negative number is none set: 500");
	DoubleClickCheck(DoubleClickTime_Held(INT_MIN) == 500, "the smallest int is none set: 500");
	DoubleClickCheck(DoubleClickTime_Held(1) == 200, "1 ms is held up to the least, 200");
	DoubleClickCheck(DoubleClickTime_Held(199) == 200 && DoubleClickTime_Held(200) == 200, "199 and 200 give 200");
	DoubleClickCheck(DoubleClickTime_Held(400) == 400 && DoubleClickTime_Held(250) == 250 && DoubleClickTime_Held(899) == 899, "a number in the range is itself");
	DoubleClickCheck(DoubleClickTime_Held(900) == 900 && DoubleClickTime_Held(901) == 900, "900 is the most: 901 gives 900");
	DoubleClickCheck(DoubleClickTime_Held(100000) == 900 && DoubleClickTime_Held(INT_MAX) == 900, "a huge number is held to 900");

	printf("%d ok, %d failed\n", checksRun - checksFailed, checksFailed);
	return checksFailed == 0 ? 0 : 1;
}
