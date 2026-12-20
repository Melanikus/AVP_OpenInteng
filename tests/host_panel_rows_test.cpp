// The test for one row put on a panel's list of lines (openinteng/engine/core/panel_rows.h, Frost's NIT 2 on acce9e99, Bishop's order 12-01): a row is put while there is
// room and counted; at the array's end it is left out, counted in leftOut, and nothing is written past the array. The array here is ONE LONGER than the size it
// is given (most), its last place a sentinel, so a row written past the end shows as the sentinel changed, never as memory outside the array. Written
// 2026-12-01 by Melanikus (Vasquez) for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".

#include <stdio.h>

#include <string>

#include "panel_rows.h"

static int checks = 0, checksFailed = 0;

static void Check(bool good, std::string const &what)
{
	checks++;
	printf("  %s  %s\n", good ? "ok" : "FAILED", what.c_str());

	if (!good)
	{
		checksFailed++;
	}
}

int main()
{
	printf("One row put on a panel's lines, never past their end:\n");

	size_t const most = 10;   // the flag page's rows: the flag viewed and its two keys, "Flags for", 4 flags, the rain, its wind
	int lines[most + 1];
	int const sentinel = -12345;

	for (size_t i = 0; i <= most; i++)
	{
		lines[i] = 0;
	}

	lines[most] = sentinel;

	size_t count = 0, leftOut = 0;
	bool allPut = true;

	for (int row = 1; row <= (int)most; row++)
	{
		allPut = host::PanelRows_Put(lines, &count, most, row, &leftOut) && allPut;
	}

	Check(allPut && count == most && leftOut == 0 && lines[0] == 1 && lines[most - 1] == (int)most, "10 rows in room for 10: every one put, in order, none left out");

	bool const eleventh = host::PanelRows_Put(lines, &count, most, 11, &leftOut);

	Check(!eleventh && count == most && leftOut == 1, "an 11th row: left out, said (leftOut 1), the count stays 10");
	Check(lines[most] == sentinel, "nothing written past the array: its next place (the sentinel) as it was");

	// a 12th only when the 11th was left out: if it wasn't, the count is already past the array, and one more row would be written outside it (this test's
	// own array, which a failing check must never do)
	bool const twelfth = count == most ? host::PanelRows_Put(lines, &count, most, 12, &leftOut) : true;

	Check(!twelfth && count == most && leftOut == 2 && lines[most] == sentinel, "a 12th: left out too, counted (2), still nothing past the array");

	size_t emptyCount = 0, emptyLeft = 0;
	int none[1] = { sentinel };

	Check(!host::PanelRows_Put(none, &emptyCount, 0, 7, &emptyLeft) && emptyCount == 0 && emptyLeft == 1 && none[0] == sentinel,
		"room for none (most 0): nothing put, the row left out");

	printf("%d checks, %d failed\n", checks, checksFailed);
	return checksFailed == 0 ? 0 : 1;
}
