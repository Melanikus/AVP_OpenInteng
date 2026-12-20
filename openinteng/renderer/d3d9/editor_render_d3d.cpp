// editor_render_d3d.cpp: editor_render.h, answered with Direct3D 9 (the editor on Windows). Written 2026-12-19 for AVP_OpenInteng. The code is level_view.cpp's own, moved here and
// changed in nothing but its name and where it says why. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".

#include "editor_render.h"

#include "3dc.h"
#include "d3_func.h"   // the Direct3D 9 renderer's own header: since the game's renderer.h names its card objects only, the headers that describe them come from here

#include <stdio.h>
#include <string.h>

// The frame just drawn, saved as a PNG picture, the way the game's own test player saves one (hudson.cpp:1432-1446): the back buffer is
// copied into memory the processor can read, and written out from there.
// A picture's file kind from its name: a BMP for ".bmp" (the Screenshot item's pictures), a PNG for anything else
static D3DXIMAGE_FILEFORMAT PictureKind(const char *path)
{
	size_t const length = strlen(path);

	return length >= 4 && _stricmp(path + length - 4, ".bmp") == 0 ? D3DXIFF_BMP : D3DXIFF_PNG;
}

static bool SaveThePicture(const char *path, std::string *why)
{
	LPDIRECT3DDEVICE9 const device = d3d.lpD3DDevice;
	IDirect3DSurface9 *screen = 0;
	IDirect3DSurface9 *copy = 0;
	D3DSURFACE_DESC size;
	bool saved = false;

	// WHICH STEP FAILED, said in the log with its HRESULT and the editor's own free address space (Dietrich's MUST on c76c9cca, 2026-11-23: a picture of
	// acceptance-all-stock-maps-refusals NOT SAVED during hangar's plot; if it is a 32-bit editor out of memory deep in a run, that is a crash risk to fix, not hide)
	char const *step = "no device";
	HRESULT result = E_FAIL;

	if (device && SUCCEEDED(result = device->GetBackBuffer(0, 0, D3DBACKBUFFER_TYPE_MONO, &screen)))
	{
		step = "GetDesc";

		if (SUCCEEDED(result = screen->GetDesc(&size)) &&
			(step = "CreateOffscreenPlainSurface", SUCCEEDED(result = device->CreateOffscreenPlainSurface(size.Width, size.Height, size.Format, D3DPOOL_SYSTEMMEM, &copy, NULL))))
		{
			step = "GetRenderTargetData";
			saved = SUCCEEDED(result = device->GetRenderTargetData(screen, copy)) &&
				(step = "D3DXSaveSurfaceToFileA", SUCCEEDED(result = D3DXSaveSurfaceToFileA(path, PictureKind(path), copy, NULL, NULL)));
			copy->Release();
		}
		screen->Release();
	}
	else if (device)
	{
		step = "GetBackBuffer";
	}

	if (!saved)
	{
		MEMORYSTATUSEX memory = {};
		char words[200];

		memory.dwLength = sizeof(memory);
		GlobalMemoryStatusEx(&memory);
		snprintf(words, sizeof(words), "picture not saved: %s failed (HRESULT 0x%08lx); the editor's free address space %llu MB", step, (unsigned long)result,
			(unsigned long long)(memory.ullAvailVirtual / (1024 * 1024)));
		*why = words;
	}

	return saved;
}


bool host::EditorRender_SaveScreen(const char *path, std::string *why)
{
	std::string ignored;

	return SaveThePicture(path, why ? why : &ignored);
}
