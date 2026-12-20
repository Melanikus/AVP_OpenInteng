// process_counters.cpp: see process_counters.h.

#include "process_counters.h"

#include <windows.h>
#include <psapi.h>
#include <dxgi1_4.h>

namespace
{
	// The video memory this process holds, from DXGI, summed over the adapters' local and non-local segments. dxgi.dll is asked for by name, so the editor needs no new library to link and a
	// system without it just says "unknown". Every COM object is let go before the call returns: a measure that leaked would spoil what it measures
	bool VideoMemoryBytes(uint64_t *bytes)
	{
		typedef HRESULT(WINAPI * MakeFactory)(REFIID, void **);

		static HMODULE const library = LoadLibraryW(L"dxgi.dll");
		MakeFactory const make = library ? (MakeFactory)GetProcAddress(library, "CreateDXGIFactory1") : nullptr;
		IDXGIFactory1 *factory = nullptr;

		if (!make || FAILED(make(__uuidof(IDXGIFactory1), (void **)&factory)) || !factory)
		{
			return false;
		}

		uint64_t total = 0;
		bool any = false;

		for (UINT index = 0; index < 16; index++)
		{
			IDXGIAdapter1 *adapter = nullptr;

			if (factory->EnumAdapters1(index, &adapter) != S_OK || !adapter)
			{
				break;
			}

			IDXGIAdapter3 *adapter3 = nullptr;

			if (SUCCEEDED(adapter->QueryInterface(__uuidof(IDXGIAdapter3), (void **)&adapter3)) && adapter3)
			{
				DXGI_QUERY_VIDEO_MEMORY_INFO local = {}, nonLocal = {};

				if (SUCCEEDED(adapter3->QueryVideoMemoryInfo(0, DXGI_MEMORY_SEGMENT_GROUP_LOCAL, &local)))
				{
					total += local.CurrentUsage;
					any = true;
				}

				if (SUCCEEDED(adapter3->QueryVideoMemoryInfo(0, DXGI_MEMORY_SEGMENT_GROUP_NON_LOCAL, &nonLocal)))
				{
					total += nonLocal.CurrentUsage;
					any = true;
				}

				adapter3->Release();
			}

			adapter->Release();
		}

		factory->Release();
		*bytes = total;
		return any;
	}
}

bool host::ProcessCounters_Read(ProcessCounters *out)
{
	if (!out)
	{
		return false;
	}

	PROCESS_MEMORY_COUNTERS_EX memory = {};
	DWORD handles = 0;

	memory.cb = sizeof(memory);

	if (!GetProcessMemoryInfo(GetCurrentProcess(), (PROCESS_MEMORY_COUNTERS *)&memory, sizeof(memory)) || !GetProcessHandleCount(GetCurrentProcess(), &handles))
	{
		return false;
	}

	ProcessCounters counters;

	counters.privateBytes = (uint64_t)memory.PrivateUsage;
	counters.handles = (uint32_t)handles;
	counters.gdi = (uint32_t)GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS);
	counters.user = (uint32_t)GetGuiResources(GetCurrentProcess(), GR_USEROBJECTS);
	counters.gpuKnown = VideoMemoryBytes(&counters.gpuBytes);

	if (!counters.gpuKnown)
	{
		counters.gpuBytes = 0;
	}

	*out = counters;
	return true;
}

std::string host::ProcessCounters_Words(ProcessCounters const &counters)
{
	return "private " + std::to_string((unsigned long long)(counters.privateBytes / 1024)) + " handles " + std::to_string((unsigned long long)counters.handles) + " gdi " + std::to_string((unsigned long long)counters.gdi) +
		" user " + std::to_string((unsigned long long)counters.user) + " gpu " + (counters.gpuKnown ? std::to_string((unsigned long long)(counters.gpuBytes / 1024)) : std::string("-1"));
}
