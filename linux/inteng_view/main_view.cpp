// main_view.cpp: the viewer's main. Written 2026-12-19 by Vasquez for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code". See CMakeLists.txt.
//
//   inteng_view <level name> [frames] [picture.png] [WIDTHxHEIGHT]
//   inteng_view --thumb <shape file.rif> <picture.png> [turn in degrees]
//
// The editor's start as editor_main.cpp makes it, without its panels: the window (the game's X11 layer), the renderer (the game's OpenGL one), LevelView_Start, LevelView_Open, and frames drawn from
// the camera the level starts at. With a picture name the last frame is saved there through the editor_render.h seam (the OpenGL side reads the window's back buffer and writes a PNG).
// THE WORDS COME FROM OUTSIDE (Tao 3): the level's name is given to LevelView_Open, which holds it to the game's own rule for a level's file name; the frame count is a plain number held to 1..100000.

#include "3dc.h"
#include "platform.h"

#include "editor_render.h"
#include "level_view.h"
#include "view_surface.h"
#include "FastFile.h"
#include "png_write.h"
#include "plain_write.h"
#include "shape_thumb.h"
#include "shape_thumb_render.h"
#include "shape_picker_screen.h"
#include "logstring.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <string>
#include <utility>
#include <vector>

extern bool InitialiseWindowsSystem(HINSTANCE hInstance, int nCmdShow, int WinInitMode);
extern bool InitialiseDirect3D();
extern void ReleaseDirect3D();
extern bool EchoSense_On;
extern bool bRunning;

// THE PICKER'S PICTURE of one shape file, drawn by the OpenGL side of shape_thumb_render.h: the file read as the picker reads it (ShapeThumb_Read), its pictures read as the
// picker reads them (RimLoader, the data folder's graphics), the triangles lit, the camera that frames them, 96 x 96 pixels; saved as a PNG, and again made four times as large (the
// pixels as they are, none made up) beside it, with _x4 before the extension, so a person can look at it.
static bool SavePicture(char const *path, uint8_t const *bgra, uint32_t side)
{
	std::vector<uint8_t> png;
	char const *why = nullptr;
	std::string writeWhy;

	if (!PngWrite_Encode(bgra, side, side, (size_t)side * 4, &png, &why))
	{
		fprintf(stderr, "inteng_view: no PNG: %s\n", why ? why : "it can't be made");
		return false;
	}

	if (!PlainWrite_WriteWholeFile(path, &png[0], png.size(), &writeWhy))
	{
		fprintf(stderr, "inteng_view: couldn't write %s: %s\n", path, writeWhy.c_str());
		return false;
	}

	return true;
}

static int ThumbMain(char const *shapePath, char const *picturePath, float turnDegrees)
{
	FILE *const handle = fopen(shapePath, "rb");

	if (!handle)
	{
		fprintf(stderr, "inteng_view: can't read %s\n", shapePath);
		return 2;
	}

	std::vector<char> file;
	char block[65536];
	size_t got = 0;

	while ((got = fread(block, 1, sizeof(block), handle)) > 0 && file.size() < 64u * 1024u * 1024u)
	{
		file.insert(file.end(), block, block + got);
	}

	fclose(handle);

	host::ShapeThumbModel model;
	std::string why;

	if (!host::ShapeThumb_Read(file, &model, &why))
	{
		fprintf(stderr, "inteng_view: that file can't be drawn: %s\n", why.c_str());
		return 3;
	}

	fprintf(stderr, "inteng_view: the window ...\n");
	InitialiseWindowsSystem(nullptr, 0, WinInitFull);
	EchoSense_On = false;

	if (!InitialiseDirect3D())
	{
		fprintf(stderr, "inteng_view: the renderer didn't start: %s\n", GetLastErrorMessage().c_str());
		return 4;
	}

	// the game's fast files (where every stock picture is), as the editor's view starts them (level_view.cpp), then the pictures as the picker reads them
	FF_Init();
	ShapePickerPictures_Begin();

	std::vector<host::ShapeThumbTexture> textures(model.pictures.size());
	std::vector<std::pair<uint32_t, uint32_t> > sizes(model.pictures.size(), std::make_pair(0u, 0u));
	size_t read = 0;
	uint64_t tileBytes = 0;

	for (size_t i = 0; i < model.pictures.size(); i++)
	{
		std::string pictureWhy;

		if (ShapePickerScreen_ReadPicture(model.pictures[i], &textures[i], &pictureWhy, &tileBytes))
		{
			sizes[i] = std::make_pair(textures[i].width, textures[i].height);
			read++;
		}
		else
		{
			fprintf(stderr, "inteng_view: picture %zu (%s) is drawn shaded: %s\n", i, model.pictures[i].name.c_str(), pictureWhy.c_str());
		}
	}

	float const turn = turnDegrees * 3.14159265f / 180.0f;
	float const fieldOfView = 0.7f;   // the picker's own lens
	float eye[3], at[3];

	host::ShapeThumb_CameraTurned(model, fieldOfView, turn, eye, at);

	std::vector<host::ShapeThumbBatch> const batches = host::ShapeThumb_Triangles(model, sizes, turn);
	host::ShapeThumbRenderer renderer;

	if (!renderer.Open(&why))
	{
		fprintf(stderr, "inteng_view: the picture renderer didn't open: %s\n", why.c_str());
		ShapePickerPictures_End();
		ReleaseDirect3D();
		return 5;
	}

	std::vector<uint8_t> bgra;
	bool tryLater = false;

	if (!renderer.Draw(batches, textures, eye, at, fieldOfView, 0x303840, &bgra, &why, &tryLater))
	{
		fprintf(stderr, "inteng_view: the picture wasn't drawn: %s\n", why.c_str());
		renderer.Close();
		ShapePickerPictures_End();
		ReleaseDirect3D();
		return 6;
	}

	uint32_t const side = (uint32_t)host::kShapeThumbSide;
	bool saved = bgra.size() == (size_t)side * side * 4 && SavePicture(picturePath, &bgra[0], side);

	// four times as large, each pixel four by four (beside the other: name_x4.png)
	std::string big = picturePath;
	size_t const dot = big.rfind('.');

	big.insert(dot == std::string::npos ? big.size() : dot, "_x4");

	std::vector<uint8_t> large((size_t)side * 4 * side * 4 * 4);

	for (uint32_t y = 0; saved && y < side * 4; y++)
	{
		for (uint32_t x = 0; x < side * 4; x++)
		{
			memcpy(&large[((size_t)y * side * 4 + x) * 4], &bgra[((size_t)(y / 4) * side + (x / 4)) * 4], 4);
		}
	}

	saved = saved && SavePicture(big.c_str(), &large[0], side * 4);
	printf("inteng_view: %s: %zu points, %zu polygons, %zu pictures (%zu read); %zu batches; %s\n", shapePath, model.points.size() / 3, model.polygons.size(), model.pictures.size(), read,
		batches.size(), saved ? "the picture is saved" : "the picture was NOT saved");
	renderer.Close();
	ShapePickerPictures_End();
	ReleaseDirect3D();
	return saved ? 0 : 7;
}

// The linker's --wrap=main sends the C runtime's call of main here, not to the game's own main (main_posix.cpp, in the game's portable objects, which come first on the link line)
extern "C" int __wrap_main(int argc, char **argv)
{
	if (argc < 2)
	{
		fprintf(stderr, "usage: inteng_view <level name> [frames] [picture.png] [WIDTHxHEIGHT]\n");
		return 2;
	}

	if (strcmp(argv[1], "--thumb") == 0)
	{
		if (argc < 4)
		{
			fprintf(stderr, "usage: inteng_view --thumb <shape file.rif> <picture.png> [turn in degrees]\n");
			return 2;
		}

		return ThumbMain(argv[2], argv[3], argc > 4 ? (float)atof(argv[4]) : 0.0f);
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
