// process_counters.h: WHAT THIS PROCESS HOLDS, for the leak and handle runs of the careful tests (Tao 0's second half: "memory leak test it"). Written 2026-12-18 for AVP_OpenInteng.
// AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// A run that enters and leaves a screen a hundred times, or plays and takes back a break a hundred times, leaks when something it makes is never given back. What a leak leaves behind shows in
// five numbers of the process itself, read by the system's own calls:
//   - private bytes   the memory only this process owns (GetProcessMemoryInfo, PrivateUsage): what the game's level memory, the editor's lists and the drivers' copies add up to;
//   - handles         the kernel's handles open (GetProcessHandleCount): events, files, threads, sections;
//   - GDI objects     (GetGuiResources, GR_GDIOBJECTS): bitmaps, fonts, brushes, device contexts;
//   - USER objects    (GetGuiResources, GR_USEROBJECTS): windows, menus, cursors, icons;
//   - video memory    what this process holds on the graphics card, from DXGI (IDXGIAdapter3::QueryVideoMemoryInfo, summed over the adapters); "unknown" when the system has none to say.
// The editor puts them on the state line as "process" (editor_main.cpp), so a scene can keep a number and compare it after a loop (the harness's keep-number and expect-grown-within).
// THE MEASURE IS PROVEN BY A PLANTED LEAK (tests/host_process_counters_test.cpp): each of the four numbers it can plant a leak in reads the leak, and reads it gone when it is given back. A run that
// reads flat means something only because that test shows the same numbers do not read flat when something leaks.
#pragma once

#include <stdint.h>

#include <string>

namespace host
{
	struct ProcessCounters
	{
		uint64_t privateBytes = 0;
		uint32_t handles = 0;
		uint32_t gdi = 0;
		uint32_t user = 0;
		bool gpuKnown = false;   // the system said how much video memory this process holds
		uint64_t gpuBytes = 0;   // that, in bytes (0 when it is not known)
	};

	// This process's numbers now. False, with nothing set, when the system refuses the memory or handle count
	bool ProcessCounters_Read(ProcessCounters *out);

	// The state line's words: "private <KB> handles <n> gdi <n> user <n> gpu <KB>", the sizes in kilobytes, gpu -1 when it is not known. The harness reads the number after each word
	std::string ProcessCounters_Words(ProcessCounters const &counters);
}
