// See autolink_render.h. Written 2026-11-16 by Melanikus (Drake) for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
// THE DIRECT3D 9 SIDE (autolink_render.cpp until 2026-12-19; Windows builds it). The scene's triangles and the camera's matrices are autolink_render_common.cpp's, the
// same for every card; the OpenGL side is autolink_render_gl.cpp.

#include "autolink_render.h"

#include <windows.h>
#include <d3d9.h>

#include <math.h>
#include <string.h>

#include "autolink_render_common.h"
#include "autolink_scene.h"

namespace host
{
	namespace
	{
		UINT const kTrianglesPerDraw = 60000;

		typedef AutoLinkCorner Vertex;   // a place and the ID as a colour: Direct3D's D3DCOLOR is the same four bytes (D3DFVF_XYZ | D3DFVF_DIFFUSE)

		DWORD const kFvf = D3DFVF_XYZ | D3DFVF_DIFFUSE;

		LRESULT CALLBACK QuietWindow(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
		{
			return DefWindowProcW(window, message, wParam, lParam);
		}
	}

	struct AutoLinkRenderer::Parts
	{
		HWND window = NULL;
		IDirect3D9 *d3d = NULL;
		IDirect3DDevice9 *device = NULL;
		IDirect3DSurface9 *readBack = NULL;    // a system-memory copy of the back buffer (GetRenderTargetData)
		IDirect3DVertexBuffer9 *vertices = NULL;
		D3DPRESENT_PARAMETERS present = {};
		AutoLinkHeld scene;                    // the scene's triangles, kept to fill the buffer again after a lost device (and module n's: scene.firstOf)

		void ReleaseVolatile()
		{
			if (readBack) { readBack->Release(); readBack = NULL; }
			if (vertices) { vertices->Release(); vertices = NULL; }
		}

		bool MakeVolatile(std::string *why)
		{
			if (!readBack && FAILED(device->CreateOffscreenPlainSurface(kAutoLinkPictureWidth, kAutoLinkPictureHeight, D3DFMT_X8R8G8B8, D3DPOOL_SYSTEMMEM, &readBack, NULL)))
			{
				*why = "AutoLink: no memory surface for the read-back";
				return false;
			}

			if (!vertices && !scene.corners.empty())
			{
				UINT const bytes = (UINT)(scene.corners.size() * sizeof(Vertex));
				void *at = NULL;

				if (FAILED(device->CreateVertexBuffer(bytes, D3DUSAGE_WRITEONLY, kFvf, D3DPOOL_DEFAULT, &vertices, NULL)) || FAILED(vertices->Lock(0, bytes, &at, 0)))
				{
					*why = "AutoLink: no vertex buffer for the scene";
					ReleaseVolatile();
					return false;
				}

				memcpy(at, scene.corners.data(), bytes);
				vertices->Unlock();
			}

			return true;
		}

		// A lost device (another program took the display) is had back when it can be
		bool Ready(std::string *why)
		{
			HRESULT const state = device->TestCooperativeLevel();

			if (state == D3DERR_DEVICELOST)
			{
				*why = "AutoLink: the display is held by another program (D3DERR_DEVICELOST)";
				return false;
			}

			if (state == D3DERR_DEVICENOTRESET)
			{
				ReleaseVolatile();

				if (FAILED(device->Reset(&present)))
				{
					*why = "AutoLink: the device could not be reset";
					return false;
				}
			}

			return MakeVolatile(why);
		}
	};

	AutoLinkRenderer::AutoLinkRenderer() : parts(new Parts())
	{
	}

	AutoLinkRenderer::~AutoLinkRenderer()
	{
		Close();
		delete parts;
	}

	bool AutoLinkRenderer::Open(std::string *why)
	{
		std::string ignored;

		why = why ? why : &ignored;
		Close();

		HINSTANCE const instance = GetModuleHandleW(NULL);
		WNDCLASSW kind = {};

		kind.lpfnWndProc = QuietWindow;
		kind.hInstance = instance;
		kind.lpszClassName = L"AVP_OpenInteng_AutoLinkPictures";
		RegisterClassW(&kind);   // already registered by an earlier renderer: fine

		// the window never takes the front: WS_EX_NOACTIVATE (a click or a show does not activate it), WS_EX_TOOLWINDOW (no taskbar button, not in Alt+Tab), WS_POPUP without WS_VISIBLE, and
		// nothing here or in the device ever calls ShowWindow or SetForegroundWindow (the device is windowed, this window its device and focus window). host_autolink_render_test checks
		// that the foreground window is the same before Open and after Open, Load and the pictures.
		parts->window = CreateWindowExW(WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW, kind.lpszClassName, L"", WS_POPUP, 0, 0, kAutoLinkPictureWidth, kAutoLinkPictureHeight, NULL, NULL, instance, NULL);
		parts->d3d = parts->window ? Direct3DCreate9(D3D_SDK_VERSION) : NULL;

		if (!parts->d3d)
		{
			*why = "AutoLink: Direct3D 9 is not there";
			Close();
			return false;
		}

		D3DPRESENT_PARAMETERS &p = parts->present;

		memset(&p, 0, sizeof(p));
		p.Windowed = TRUE;
		p.BackBufferWidth = kAutoLinkPictureWidth;
		p.BackBufferHeight = kAutoLinkPictureHeight;
		p.BackBufferFormat = D3DFMT_X8R8G8B8;
		p.BackBufferCount = 1;
		p.SwapEffect = D3DSWAPEFFECT_DISCARD;
		p.hDeviceWindow = parts->window;
		p.EnableAutoDepthStencil = TRUE;
		p.AutoDepthStencilFormat = D3DFMT_D24X8;
		p.PresentationInterval = D3DPRESENT_INTERVAL_IMMEDIATE;

		// FPU_PRESERVE: the worker's floating point stays as it was (the game's code needs its precision)
		DWORD const flags = D3DCREATE_FPU_PRESERVE;

		if (FAILED(parts->d3d->CreateDevice(D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, parts->window, flags | D3DCREATE_HARDWARE_VERTEXPROCESSING, &p, &parts->device)))
		{
			p.AutoDepthStencilFormat = D3DFMT_D16;

			if (FAILED(parts->d3d->CreateDevice(D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, parts->window, flags | D3DCREATE_SOFTWARE_VERTEXPROCESSING, &p, &parts->device)))
			{
				*why = "AutoLink: the card gave no Direct3D 9 device";
				Close();
				return false;
			}
		}

		return parts->MakeVolatile(why);
	}

	void AutoLinkRenderer::Close()
	{
		parts->ReleaseVolatile();

		if (parts->device) { parts->device->Release(); parts->device = NULL; }
		if (parts->d3d) { parts->d3d->Release(); parts->d3d = NULL; }
		if (parts->window) { DestroyWindow(parts->window); parts->window = NULL; }
	}

	size_t AutoLinkRenderer::ModuleCount() const
	{
		return parts->scene.firstOf.empty() ? 0 : parts->scene.firstOf.size() - 1;
	}

	bool AutoLinkRenderer::Load(AutoLinkScene const &scene, size_t *leftOut, std::string *why)
	{
		std::vector<PortalModule> records;

		records.reserve(scene.list.size());

		for (AutoLinkModule const &one : scene.list)
		{
			records.push_back(one.module);
		}

		return Load(records, leftOut, why);
	}

	bool AutoLinkRenderer::Load(std::vector<PortalModule> const &records, size_t *leftOut, std::string *why)
	{
		std::string ignored;

		why = why ? why : &ignored;

		// the card's buffer of the old scene goes first, whatever the new one turns out to be
		if (parts->vertices)
		{
			parts->vertices->Release();
			parts->vertices = NULL;
		}

		if (!parts->scene.Build(records, leftOut, why))
		{
			return false;
		}

		return !parts->device || parts->MakeVolatile(why);
	}

	bool AutoLinkRenderer::Picture(AutoLinkView const &view, std::vector<uint8_t> const &shown, std::vector<uint32_t> *pixels, std::string *why)
	{
		std::string ignored;

		why = why ? why : &ignored;

		if (!pixels || !parts->device)
		{
			*why = "AutoLink: no device";
			return false;
		}

		if (!parts->Ready(why))
		{
			return false;
		}

		IDirect3DDevice9 *const device = parts->device;

		// The camera and the lens (autolink_render_common.h), as Direct3D 9 takes them
		D3DMATRIX camera = {}, lens = {}, identity = {};

		AutoLink_PictureMatrices(view, parts->scene, shown, camera.m, lens.m);
		identity.m[0][0] = identity.m[1][1] = identity.m[2][2] = identity.m[3][3] = 1.0f;

		device->Clear(0, NULL, D3DCLEAR_TARGET | D3DCLEAR_ZBUFFER, D3DCOLOR_XRGB(0, 0, 0), 1.0f, 0);

		if (FAILED(device->BeginScene()))
		{
			*why = "AutoLink: the device would not begin a picture";
			return false;
		}

		device->SetTransform(D3DTS_WORLD, &identity);
		device->SetTransform(D3DTS_VIEW, &camera);
		device->SetTransform(D3DTS_PROJECTION, &lens);
		device->SetRenderState(D3DRS_LIGHTING, FALSE);
		device->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
		device->SetRenderState(D3DRS_ZENABLE, D3DZB_TRUE);
		device->SetRenderState(D3DRS_ZWRITEENABLE, TRUE);
		device->SetRenderState(D3DRS_ZFUNC, D3DCMP_LESSEQUAL);
		device->SetRenderState(D3DRS_SHADEMODE, D3DSHADE_FLAT);
		device->SetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
		device->SetRenderState(D3DRS_DITHERENABLE, FALSE);
		device->SetRenderState(D3DRS_FOGENABLE, FALSE);
		device->SetRenderState(D3DRS_MULTISAMPLEANTIALIAS, FALSE);
		device->SetTexture(0, NULL);
		device->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
		device->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_DIFFUSE);
		device->SetTextureStageState(1, D3DTSS_COLOROP, D3DTOP_DISABLE);
		device->SetFVF(kFvf);

		if (parts->vertices)
		{
			device->SetStreamSource(0, parts->vertices, 0, sizeof(Vertex));

			for (size_t m = 0; m + 1 < parts->scene.firstOf.size() && m < shown.size(); m++)
			{
				if (!shown[m])
				{
					continue;
				}

				for (size_t first = parts->scene.firstOf[m]; first < parts->scene.firstOf[m + 1]; first += kTrianglesPerDraw)
				{
					size_t const left = parts->scene.firstOf[m + 1] - first;

					device->DrawPrimitive(D3DPT_TRIANGLELIST, (UINT)(first * 3), (UINT)(left < kTrianglesPerDraw ? left : kTrianglesPerDraw));
				}
			}
		}

		device->EndScene();

		IDirect3DSurface9 *back = NULL;
		D3DLOCKED_RECT locked = {};

		if (FAILED(device->GetBackBuffer(0, 0, D3DBACKBUFFER_TYPE_MONO, &back)) || FAILED(device->GetRenderTargetData(back, parts->readBack)) ||
		    FAILED(parts->readBack->LockRect(&locked, NULL, D3DLOCK_READONLY)))
		{
			if (back)
			{
				back->Release();
			}

			*why = "AutoLink: the picture could not be read back";
			return false;
		}

		back->Release();
		pixels->resize((size_t)kAutoLinkPictureWidth * kAutoLinkPictureHeight);

		for (int r = 0; r < kAutoLinkPictureHeight; r++)
		{
			uint32_t const *const from = (uint32_t const *)((uint8_t const *)locked.pBits + (size_t)r * (size_t)locked.Pitch);

			for (int c = 0; c < kAutoLinkPictureWidth; c++)
			{
				(*pixels)[(size_t)r * kAutoLinkPictureWidth + c] = from[c] & 0x00FFFFFFu;
			}
		}

		parts->readBack->UnlockRect();
		return true;
	}
}
