// main_view.cpp: the viewer's main. Written 2026-12-19 by Vasquez for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code". See CMakeLists.txt.
//
//   inteng_view <level name> [frames] [picture.png] [WIDTHxHEIGHT]
//
// The editor's start as editor_main.cpp makes it, without its panels: the window (the game's X11 layer), the renderer (the game's OpenGL one), LevelView_Start, LevelView_Open, and frames drawn from
// the camera the level starts at. With a picture name the last frame is saved there through the editor_render.h seam (the OpenGL side reads the window's back buffer and writes a PNG).
// THE WORDS COME FROM OUTSIDE (Tao 3): the level's name is given to LevelView_Open, which holds it to the game's own rule for a level's file name; the frame count is a plain number held to 1..100000.

#include "3dc.h"
#include "platform.h"

#include "editor_render.h"
#include "level_view.h"
#include "view_surface.h"
#include "logstring.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern bool InitialiseWindowsSystem(HINSTANCE hInstance, int nCmdShow, int WinInitMode);
extern bool InitialiseDirect3D();
extern void ReleaseDirect3D();
extern bool EchoSense_On;
extern bool bRunning;

// The linker's --wrap=main sends the C runtime's call of main here, not to the game's own main (main_posix.cpp, in the game's portable objects, which come first on the link line)
extern "C" int __wrap_main(int argc, char **argv)
{
	if (argc < 2)
	{
		fprintf(stderr, "usage: inteng_view <level name> [frames] [picture.png] [WIDTHxHEIGHT]\n");
		return 2;
	}

	char const *const level = argv[1];
	long frames = argc > 2 ? strtol(argv[2], nullptr, 10) : 120;
	char const *const picture = argc > 3 ? argv[3] : nullptr;

	frames = frames < 1 ? 1 : (frames > 100000 ? 100000 : frames);

	// the size the view is asked to be each frame (the editor's ViewSurface_BeforeFrame, here the whole window): 0 by 0 leaves the window as it opened. The numbers are held to 1..16384 by it.
	int wantedWidth = 0, wantedHeight = 0;

	if (argc > 4 && sscanf(argv[4], "%dx%d", &wantedWidth, &wantedHeight) != 2)
	{
		fprintf(stderr, "inteng_view: the size must look like 1024x768\n");
		return 2;
	}

	// the window, then the renderer, as the game starts them (winmain.cpp) and the editor does (editor_main.cpp)
	fprintf(stderr, "inteng_view: the window ...\n");
	InitialiseWindowsSystem(nullptr, 0, WinInitFull);
	fprintf(stderr, "inteng_view: the renderer ...\n");
	EchoSense_On = false;   // the editor has no player who sees that way (as editor_main.cpp)

	if (!InitialiseDirect3D())
	{
		fprintf(stderr, "inteng_view: the renderer didn't start: %s\n", GetLastErrorMessage().c_str());
		return 3;
	}

	fprintf(stderr, "inteng_view: the view ...\n");
	char why[400] = "";
	FlyCamera camera = { 0, 0, 0, 0, 0, 0 };

	if (!LevelView_Start(why, sizeof(why)))
	{
		fprintf(stderr, "inteng_view: the view didn't start: %s\n", why);
		ReleaseDirect3D();
		return 4;
	}

	fprintf(stderr, "inteng_view: the level ...\n");

	if (!LevelView_Open(level, &camera, why, sizeof(why)))
	{
		fprintf(stderr, "inteng_view: the level didn't open: %s\n", why);
		ReleaseDirect3D();
		return 5;
	}

	printf("inteng_view: %s open; %s\n", level, LevelView_StartWords());

	fprintf(stderr, "inteng_view: the frames ...\n");
	int code = 0;

	for (long frame = 1; frame <= frames && bRunning; frame++)
	{
		CheckForWindowsMessages();

		if (wantedWidth != 0 && !ViewSurface_BeforeFrame(wantedWidth, wantedHeight, wantedWidth, wantedHeight))
		{
			fprintf(stderr, "inteng_view: frame %ld: the view surface says no to %dx%d\n", frame, wantedWidth, wantedHeight);
			code = 7;
			continue;
		}

		char const *const save = (picture && frame == frames) ? picture : nullptr;

		if (!LevelView_Draw(camera, save))
		{
			fprintf(stderr, "inteng_view: frame %ld: the picture wasn't saved\n", frame);
			code = 6;
		}
	}

	printf("inteng_view: %ld frames drawn%s\n", frames, picture ? (code ? "; the picture was NOT saved" : "; the last one saved") : "");
	ReleaseDirect3D();
	return code;
}
