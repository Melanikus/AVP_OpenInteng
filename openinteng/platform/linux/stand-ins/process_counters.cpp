// process_counters.cpp (Linux): what this process holds, for the leak and handle runs (openinteng/engine/harness/process_counters.h), which Windows reads with its own calls and DXGI in
// openinteng/engine/harness/process_counters.cpp. Written 2026-12-19 for the Open Inteng Linux proof of concept.
//   NOT YET: ProcessCounters_Read says once that the counters aren't on Linux yet and gives back false (the state line then says "process unreadable", as on a Windows that refuses).
//   REAL: ProcessCounters_Words, the state line's words, the same as process_counters.cpp's (keep the two alike: the harness reads the number after each word).
// WHAT A REAL READ MUST DO: the private bytes from /proc/self (the memory only this process owns), the handles as the files open in /proc/self/fd, no GDI or USER objects (0), the
// video memory from the OpenGL driver when it says it (else "unknown"); and, before any leak run on Linux trusts it, the planted-leak test (tests/host_process_counters_test.cpp)
// run on Linux, so a run that reads flat is known to read a leak when there is one.
#include <string>

#include "process_counters.h"
#include "editor_compat.h"

bool host::ProcessCounters_Read(ProcessCounters *)
{
	OI_NotOnLinuxYet("The process counters (private bytes, handles, GDI and USER objects, video memory)");
	return false;
}

std::string host::ProcessCounters_Words(ProcessCounters const &counters)
{
	return "private " + std::to_string((unsigned long long)(counters.privateBytes / 1024)) + " handles " + std::to_string((unsigned long long)counters.handles) + " gdi " +
		std::to_string((unsigned long long)counters.gdi) + " user " + std::to_string((unsigned long long)counters.user) + " gpu " +
		(counters.gpuKnown ? std::to_string((unsigned long long)(counters.gpuBytes / 1024)) : std::string("-1"));
}
