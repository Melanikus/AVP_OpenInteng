// The test for openinteng/engine/harness/process_counters.cpp: the numbers the leak and handle runs read. Written 2026-12-18 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// WHY: a leak run that reads "flat" proves nothing unless the same numbers are known to READ a leak. So this is the positive control (the team's rule: a measure that reads 0 needs a positive
// control): it plants a leak in each of the four numbers it can plant one in (memory, kernel handles, GDI objects, USER objects), and each must read at least what was planted; it gives them back,
// and each must read gone. It then runs balanced work (made and given back, 200 times) and each must read flat, and reads the counters themselves 200 times, which must leak nothing either (the
// measure may not spoil what it measures). The video memory number is checked for what it can be checked for here: its words agree with whether it is known.
// It runs none of the editor.

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <windows.h>

#include <string>
#include <vector>

#include "process_counters.h"

static int checksFailed = 0;

static void Check(bool good, std::string const &what)
{
	printf("  %s  %s\n", good ? "ok" : "FAILED", what.c_str());

	if (!good)
	{
		checksFailed++;
	}
}

static host::ProcessCounters Now()
{
	host::ProcessCounters counters;

	if (!host::ProcessCounters_Read(&counters))
	{
		Check(false, "the counters can be read");
	}

	return counters;
}

static long long Difference(uint64_t after, uint64_t before)
{
	return (long long)after - (long long)before;
}

int main()
{
	// WARM-UP: the first read loads dxgi.dll and the first GDI and USER calls make the system's own tables
	(void)Now();
	(void)Now();

	host::ProcessCounters const start = Now();

	Check(start.privateBytes > 1024 * 1024 && start.handles > 0, "the counters read something: private bytes and handles (a console program holds no GDI or USER objects until it makes one)");
	printf("  (private %llu KB, handles %u, gdi %u, user %u, gpu %s)\n", (unsigned long long)(start.privateBytes / 1024), start.handles, start.gdi, start.user, start.gpuKnown ? std::to_string((unsigned long long)(start.gpuBytes / 1024)).c_str() : "unknown");

	// THE PLANTED LEAKS, one at a time: each reads at least what was planted, and reads gone when given back
	{
		size_t const bytes = 8u * 1024u * 1024u;
		host::ProcessCounters const before = Now();
		char *memory = (char *)VirtualAlloc(nullptr, bytes, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);

		for (size_t at = 0; memory && at < bytes; at += 4096)
		{
			memory[at] = 1;   // touched, so it is really owned
		}

		host::ProcessCounters const during = Now();

		Check(memory && Difference(during.privateBytes, before.privateBytes) >= (long long)(bytes - 1024 * 1024), "PLANTED: 8 MB not given back reads as at least 7 MB more private bytes (it read " + std::to_string(Difference(during.privateBytes, before.privateBytes) / 1024) + " KB)");

		if (memory)
		{
			VirtualFree(memory, 0, MEM_RELEASE);
		}

		host::ProcessCounters const after = Now();

		Check(Difference(during.privateBytes, after.privateBytes) >= (long long)(bytes - 1024 * 1024), "and given back it reads gone again (" + std::to_string(Difference(during.privateBytes, after.privateBytes) / 1024) + " KB fewer)");
	}

	{
		std::vector<HANDLE> leaked;
		host::ProcessCounters const before = Now();

		for (int i = 0; i < 64; i++)
		{
			leaked.push_back(CreateEventW(nullptr, TRUE, FALSE, nullptr));
		}

		host::ProcessCounters const during = Now();

		Check(Difference(during.handles, before.handles) >= 64, "PLANTED: 64 events never closed read as at least 64 more handles (it read " + std::to_string(Difference(during.handles, before.handles)) + ")");

		for (HANDLE one : leaked)
		{
			CloseHandle(one);
		}

		Check(Difference(during.handles, Now().handles) >= 64, "and closed they read gone");
	}

	{
		std::vector<HBITMAP> leaked;
		host::ProcessCounters const before = Now();

		for (int i = 0; i < 64; i++)
		{
			leaked.push_back(CreateBitmap(16, 16, 1, 32, nullptr));
		}

		host::ProcessCounters const during = Now();

		Check(Difference(during.gdi, before.gdi) >= 64, "PLANTED: 64 bitmaps never deleted read as at least 64 more GDI objects (it read " + std::to_string(Difference(during.gdi, before.gdi)) + ")");

		for (HBITMAP one : leaked)
		{
			DeleteObject(one);
		}

		Check(Difference(during.gdi, Now().gdi) >= 64, "and deleted they read gone");
	}

	{
		std::vector<HMENU> leaked;
		host::ProcessCounters const before = Now();

		for (int i = 0; i < 64; i++)
		{
			leaked.push_back(CreatePopupMenu());
		}

		host::ProcessCounters const during = Now();

		Check(Difference(during.user, before.user) >= 64, "PLANTED: 64 menus never destroyed read as at least 64 more USER objects (it read " + std::to_string(Difference(during.user, before.user)) + ")");

		for (HMENU one : leaked)
		{
			DestroyMenu(one);
		}

		Check(Difference(during.user, Now().user) >= 64, "and destroyed they read gone");
	}

	// BALANCED WORK reads flat: made and given back 200 times
	{
		host::ProcessCounters const before = Now();

		for (int i = 0; i < 200; i++)
		{
			HANDLE event = CreateEventW(nullptr, TRUE, FALSE, nullptr);
			HBITMAP bitmap = CreateBitmap(16, 16, 1, 32, nullptr);
			HMENU menu = CreatePopupMenu();
			void *memory = VirtualAlloc(nullptr, 256 * 1024, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);

			if (memory)
			{
				memset(memory, 1, 256 * 1024);
				VirtualFree(memory, 0, MEM_RELEASE);
			}

			DestroyMenu(menu);
			DeleteObject(bitmap);
			CloseHandle(event);
		}

		host::ProcessCounters const after = Now();

		Check(abs(Difference(after.handles, before.handles)) <= 2 && abs(Difference(after.gdi, before.gdi)) <= 2 && abs(Difference(after.user, before.user)) <= 2 && abs(Difference(after.privateBytes, before.privateBytes)) <= 1024 * 1024,
			"BALANCED: made and given back 200 times reads flat (handles " + std::to_string(Difference(after.handles, before.handles)) + ", gdi " + std::to_string(Difference(after.gdi, before.gdi)) + ", user " + std::to_string(Difference(after.user, before.user)) +
			", private " + std::to_string(Difference(after.privateBytes, before.privateBytes) / 1024) + " KB)");
	}

	// THE MEASURE LEAKS NOTHING: reading the counters 200 times
	{
		host::ProcessCounters const before = Now();

		for (int i = 0; i < 200; i++)
		{
			(void)Now();
		}

		host::ProcessCounters const after = Now();

		Check(abs(Difference(after.handles, before.handles)) <= 2 && abs(Difference(after.gdi, before.gdi)) <= 2 && abs(Difference(after.user, before.user)) <= 2,
			"reading the counters 200 times leaves no handle, GDI or USER object behind (handles " + std::to_string(Difference(after.handles, before.handles)) + ", gdi " +
			std::to_string(Difference(after.gdi, before.gdi)) + ", user " + std::to_string(Difference(after.user, before.user)) + ")");
#if defined(__SANITIZE_ADDRESS__)
		// UNDER THE ADDRESS SANITIZER the private bytes are no measure of a leak: the sanitizer keeps freed blocks back on purpose (its quarantine, so that a use after
		// free is seen), and they read as private bytes with nothing leaked (measured 2026-12-29: 1024 to 1028 KB over these 200 reads, against a limit of 1024 KB; 0 KB
		// with the quarantine turned off, which is never done here: the sanitizer is not weakened to pass a test). The plain build checks this row, where it stays a gate;
		// here the row is said left out, in the words the runner reads and counts (tests/sanitizer-skips.txt names it)
		printf("  SKIPPED UNDER THE SANITIZER the private bytes after reading the counters 200 times: the sanitizer keeps freed blocks back, so they grow with nothing leaked (%lld KB here); the plain build checks it\n",
			(long long)(Difference(after.privateBytes, before.privateBytes) / 1024));
#else
		Check(abs(Difference(after.privateBytes, before.privateBytes)) <= 1024 * 1024,
			"the private bytes after reading the counters 200 times are as they were, give or take 1 MiB (" + std::to_string(Difference(after.privateBytes, before.privateBytes) / 1024) + " KB)");
#endif
	}

	// THE WORDS: the harness reads the number after each word
	{
		host::ProcessCounters counters;

		counters.privateBytes = 5ull * 1024 * 1024;
		counters.handles = 7;
		counters.gdi = 8;
		counters.user = 9;
		counters.gpuKnown = false;
		Check(host::ProcessCounters_Words(counters) == "private 5120 handles 7 gdi 8 user 9 gpu -1", "the words, with the video memory not known: " + host::ProcessCounters_Words(counters));

		counters.gpuKnown = true;
		counters.gpuBytes = 3ull * 1024 * 1024;
		Check(host::ProcessCounters_Words(counters) == "private 5120 handles 7 gdi 8 user 9 gpu 3072", "the words, with it known: " + host::ProcessCounters_Words(counters));

		Check(Now().gpuKnown == (host::ProcessCounters_Words(Now()).find("gpu -1") == std::string::npos), "the words say gpu -1 exactly when the system has no video memory number for this process");
	}

	printf("%s\n", checksFailed == 0 ? "All checks passed" : "SOME CHECKS FAILED");
	return checksFailed == 0 ? 0 : 1;
}
