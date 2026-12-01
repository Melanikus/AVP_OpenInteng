// asan_canary_test.cpp: NEVER TO BE MERGED. OI #133's red, on its own branch (vasquez-asanci-red): a test that reads a block of memory after
// giving it back. A plain build doesn't see it: the memory is still there to read, so the test says ok and passes "Unit tests". The address
// sanitizer stops it at that read and "Unit tests under the address sanitizer" fails, naming it. That difference is what OI #133 is for.
// Written 2026-12-01 by Melanikus (Vasquez) for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".

#include <stdio.h>
#include <stdlib.h>

int main()
{
	int *const block = (int *)malloc(16 * sizeof(int));

	if (!block)
	{
		printf("  FAILED  no memory for the block\n");
		return 1;
	}

	block[3] = 7;
	free(block);

	// THE READ AFTER THE BLOCK WAS GIVEN BACK (volatile, so the compiler keeps it)
	int const read = ((int volatile *)block)[3];

	printf("  ok  a block read after it was given back (it held %d then; a plain build reads it and says nothing)\n", read);
	printf("1 checks, 0 failed\n");
	return 0;
}
