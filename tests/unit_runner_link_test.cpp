// unit_runner_link_test.cpp: the linker is given every word after /link in a test's settings (tools/run-unit-tests.ps1 writes the link's response file). Written 2026-12-29 for
// AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// This test's settings (tests/unit_runner_link_test.args) end with /link and two of the linker's words: a stack of 2 MiB and a heap of 4 MiB to reserve. cl reads a response
// file a line at a time and passes on to the linker only what follows /link ON THE SAME LINE: a linker word on a line of its own is read as one of cl's own (it is "ignoring
// unknown option", or for /FORCE:UNRESOLVED "invalid numeric argument", and the build stops) and never reaches the linker. So the program reads its own file's header and
// checks the two reserves the linker wrote there: the default, 1 MiB each, says the runner lost them. Its last line says how many checks there were and how many failed.
#include <stdio.h>
#include <windows.h>

#include <string>

static int checks = 0, checksFailed = 0;

static void Check(bool good, std::string const &what)
{
	checks++;
	checksFailed += good ? 0 : 1;
	printf("  %s  %s\n", good ? "ok" : "FAILED", what.c_str());
}

int main()
{
	// the program's own file as Windows mapped it: its DOS header, then the PE header it points to, each with its mark checked before it is read
	HMODULE const self = GetModuleHandleW(NULL);
	IMAGE_DOS_HEADER const *const dos = (IMAGE_DOS_HEADER const *)self;
	bool const dosOk = self != NULL && dos->e_magic == IMAGE_DOS_SIGNATURE && dos->e_lfanew > 0 && dos->e_lfanew < 4096;
	IMAGE_NT_HEADERS const *const nt = dosOk ? (IMAGE_NT_HEADERS const *)((BYTE const *)self + dos->e_lfanew) : NULL;
	bool const ntOk = nt != NULL && nt->Signature == IMAGE_NT_SIGNATURE;
	unsigned long long const stack = ntOk ? (unsigned long long)nt->OptionalHeader.SizeOfStackReserve : 0;
	unsigned long long const heap = ntOk ? (unsigned long long)nt->OptionalHeader.SizeOfHeapReserve : 0;

	Check(ntOk, "the program reads its own file's header");
	Check(stack == 2ull * 1024 * 1024, "the stack to reserve is the 2 MiB of /STACK:2097152, the first word after /link (it is " + std::to_string(stack) + " bytes)");
	Check(heap == 4ull * 1024 * 1024, "the heap to reserve is the 4 MiB of /HEAP:4194304, the second word after /link (it is " + std::to_string(heap) + " bytes)");

	printf("%d checks, %d failed\n", checks, checksFailed);
	return checksFailed == 0 ? 0 : 1;
}
