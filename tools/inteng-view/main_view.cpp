// main_view.cpp: the viewer's main. Written 2026-12-19 by Vasquez for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code". See CMakeLists.txt.
//
//   inteng_view <level name> [frames] [picture.png] [WIDTHxHEIGHT] [wire|outline|-] [panels|panelpass|-] [tint|-] [sky|box|skybox]
//   inteng_view --thumb <shape file.rif> <picture.png> [turn in degrees]
//   inteng_view --autolink-test [shape file.rif]
//
// The editor's start as editor_main.cpp makes it, without its panels: the window (the game's X11 layer), the renderer (the game's OpenGL one), LevelView_Start, LevelView_Open, and frames drawn from
// the camera the level starts at. With a picture name the last frame is saved there through the editor_render.h seam (the OpenGL side reads the window's back buffer and writes a PNG).
// THE WORDS COME FROM OUTSIDE (Tao 3): the level's name is given to LevelView_Open, which holds it to the game's own rule for a level's file name; the frame count is a plain number held to 1..100000.

#include "3dc.h"
#include "platform.h"
#include "renderer.h"
#include "TextureManager.h"   // NO_TEXTURE
#include "renderStates.h"      // TRANSLUCENCY_OFF
#include "panel_pass.h"
#include "menu_font.h"
#include "menu_font_data.h"

#include "editor_render.h"
#include "level_view.h"
#include "view_surface.h"
#include "FastFile.h"
#include "png_write.h"
#include "plain_write.h"
#include "shape_thumb.h"
#include "shape_thumb_render.h"
#include "shape_picker_screen.h"
#include "autolink_render.h"
#include "autolink_portal.h"
#include "autolink_views.h"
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
char const *D3D_BackdropWay();   // avpx d3d_render.cpp: what the last backdrop did, in words
extern int RenderSmallFontString(char *textPtr, int sx, int sy, int alpha, int red, int green, int blue);
extern int WireFrameMode;
extern int DrawFullBright;
extern int DrawFilledOutlines;
extern int DrawFilledOutlinesColour;
extern int DrawFilledOutlinesLit;
extern float DrawFilledOutlinesDepthBias;
extern void R_SetEditorUntextured(bool on, unsigned int colour);   // avpx renderer.h (RenderList.cpp)
extern void R_SetEditorPlainWhite(bool on);                       // avpx renderer.h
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

// AUTOLINK'S PICTURES, drawn by the OpenGL side of autolink_render.h, checked on what a picture must hold: the nearest record covers the farther ones, a record not shown is
// not drawn, and an ID comes back exactly, the largest one (1,000,000: all three of its bytes are not zero) included. A real shape's polygons (the file given, else
// shape_rifs/barrel2.rif) are the records of the first part; the second part is a million records of one triangle. Prints each check; the exit code is 0 when all pass.
static int checksFailed = 0;

static void Check(bool ok, std::string const &what)
{
	printf("inteng_view: %s: %s\n", ok ? "ok" : "FAILED", what.c_str());
	checksFailed += ok ? 0 : 1;
}

// The camera looking along the world's z from z = place: right is x, down is y, forward is z (16.16 rows: right, down, forward)
static host::AutoLinkView LookingAlongZ(int32_t z)
{
	host::AutoLinkView view = {};

	view.place[2] = z;
	view.turn[0] = 65536;   // right = (1, 0, 0)
	view.turn[4] = 65536;   // down = (0, 1, 0)
	view.turn[8] = 65536;   // forward = (0, 0, 1)
	return view;
}

static int AutolinkTestMain(char const *shapePath)
{
	fprintf(stderr, "inteng_view: the window ...\n");
	InitialiseWindowsSystem(nullptr, 0, WinInitFull);
	EchoSense_On = false;

	if (!InitialiseDirect3D())
	{
		fprintf(stderr, "inteng_view: the renderer didn't start: %s\n", GetLastErrorMessage().c_str());
		return 4;
	}

	host::AutoLinkRenderer renderer;
	std::string why;

	if (!renderer.Open(&why))
	{
		fprintf(stderr, "inteng_view: the AutoLink renderer didn't open: %s\n", why.c_str());
		ReleaseDirect3D();
		return 5;
	}

	// ---- (1) a real shape, three of it one behind the other
	FILE *const handle = fopen(shapePath, "rb");
	std::vector<char> file;

	if (handle)
	{
		char block[65536];
		size_t got = 0;

		while ((got = fread(block, 1, sizeof(block), handle)) > 0 && file.size() < 64u * 1024u * 1024u)
		{
			file.insert(file.end(), block, block + got);
		}

		fclose(handle);
	}

	host::ShapeThumbModel model;

	if (!handle || !host::ShapeThumb_Read(file, &model, &why))
	{
		fprintf(stderr, "inteng_view: %s can't be used: %s\n", shapePath, handle ? why.c_str() : "not read");
		renderer.Close();
		ReleaseDirect3D();
		return 3;
	}

	host::PortalShape shape;

	for (float const coordinate : model.points)
	{
		shape.points.push_back((int32_t)coordinate);
	}

	for (host::ShapeThumbPolygon const &polygon : model.polygons)
	{
		shape.polygons.push_back(std::vector<int32_t>(polygon.corners, polygon.corners + polygon.cornerCount));
	}

	int32_t const step = (int32_t)(model.radius * 2.5f);   // the copies are a little more than a width apart in depth
	std::vector<host::PortalModule> records(3);

	for (int n = 0; n < 3; n++)
	{
		host::PortalModule &one = records[(size_t)n];

		memset(&one, 0, sizeof(one));
		one.place[2] = step * n;
		one.shape = &shape;
	}

	size_t leftOut = 0;

	bool const loaded = renderer.Load(records, &leftOut, &why);

	Check(loaded, "three copies of " + std::string(shapePath) + " loaded (" + std::to_string(model.polygons.size()) + " polygons each, " + std::to_string(leftOut) + " left out)");

	host::AutoLinkView const view = LookingAlongZ(-(int32_t)(model.radius * 4.0f));   // the radius is in the same units as the places
	std::vector<uint32_t> pixels;
	std::vector<uint8_t> shown(3, 1);

	// how many pixels hold 0, 1, 2, 3, and any other number
	auto Counts = [&](std::vector<uint32_t> const &picture, size_t out[5]) {
		out[0] = out[1] = out[2] = out[3] = out[4] = 0;

		for (uint32_t const id : picture)
		{
			out[id < 4 ? id : 4]++;
		}
	};

	size_t all[5], onlyThird[5], none[5];

	Check(renderer.Picture(view, shown, &pixels, &why) && pixels.size() == 320u * 240u, "a picture of all three: 320 x 240 pixels (" + why + ")");
	Counts(pixels, all);
	Check(all[1] > 0 && all[0] > 0, "the nearest copy (ID 1) is in it: " + std::to_string(all[1]) + " pixels; the rest of the picture is empty: " + std::to_string(all[0]));

	shown.assign(3, 0);
	shown[2] = 1;
	Check(renderer.Picture(view, shown, &pixels, &why), "a picture of the third alone");
	Counts(pixels, onlyThird);
	Check(onlyThird[1] == 0 && onlyThird[2] == 0 && onlyThird[4] == 0 && onlyThird[3] > 0, "only the third's ID (3) is in it, " + std::to_string(onlyThird[3]) + " pixels");

	shown.assign(3, 1);
	Check(renderer.Picture(view, shown, &pixels, &why), "a picture of all three again");
	Counts(pixels, all);
	Check(all[1] + all[2] + all[3] + all[4] >= onlyThird[3] && all[4] == 0, "the three cover at least what the third does alone, and no other number is in it");

	shown.assign(3, 0);
	Check(renderer.Picture(view, shown, &pixels, &why), "a picture of none");
	Counts(pixels, none);
	Check(none[0] == 320u * 240u, "nothing shown: every pixel is 0");

	// ---- (2) a million records of one triangle: the last one's ID is 1,000,000 (0x0F4240), and every pixel of it must come back as exactly that
	host::PortalShape triangle;

	triangle.points = { -500, -500, 0, 500, -500, 0, 0, 500, 0 };
	triangle.polygons = { { 0, 1, 2 } };

	std::vector<host::PortalModule> many(host::kAutoLinkMostRecords);

	for (host::PortalModule &one : many)
	{
		memset(&one, 0, sizeof(one));
		one.shape = &triangle;
	}

	Check(renderer.Load(many, &leftOut, &why), "a million records loaded (" + why + ")");

	std::vector<uint8_t> last(many.size(), 0);

	last.back() = 1;
	Check(renderer.Picture(LookingAlongZ(-1500), last, &pixels, &why), "a picture of the last one");

	size_t covered = 0, wrong = 0;

	for (uint32_t const id : pixels)
	{
		covered += id != 0 ? 1 : 0;
		wrong += (id != 0 && id != 1000000u) ? 1 : 0;
	}

	Check(covered > 1000 && wrong == 0, "every pixel it covers (" + std::to_string(covered) + ") is exactly 1000000; others wrong: " + std::to_string(wrong));

	// ---- (3) a level of no records, and a hostile point number
	host::PortalShape broken;

	broken.points = { 0, 0, 0 };
	broken.polygons = { { 0, 0, 7 } };

	std::vector<host::PortalModule> bad(1);

	memset(&bad[0], 0, sizeof(bad[0]));
	bad[0].shape = &broken;
	leftOut = 0;

	bool const badLoaded = renderer.Load(bad, &leftOut, &why);

	Check(badLoaded && leftOut == 1, "a polygon naming a point that isn't there is left out and counted (" + std::to_string(leftOut) + ")");

	renderer.Close();
	ReleaseDirect3D();
	printf("inteng_view: autolink test: %d failed\n", checksFailed);
	return checksFailed ? 1 : 0;
}

// What the editor's panels do to the game's frame, with the game's own calls and nothing of the editor's panel code: a grey box and a green box (DrawQuad, no picture: what
// panel_pass.cpp AddBoxes does) and a line of the game's small font (RenderSmallFontString: what its DrawLine does), added after the level and before the frame ends.
static void AddSomePanels(void *)
{
	DrawQuad(0, 0, 400, 32, NO_TEXTURE, 0xFF404060u, TRANSLUCENCY_OFF);
	DrawQuad(20, 60, 200, 60, NO_TEXTURE, 0xFF20C040u, TRANSLUCENCY_OFF);

	char words[] = "File  Mode  Object  Shape  Miscellaneous  Options";

	RenderSmallFontString(words, 10, 10, ONE_FIXED, ONE_FIXED, ONE_FIXED, ONE_FIXED);
}

// The same through the editor's own PanelPass_AddToFrame (panel_pass.cpp), with inteng's menu font as the editor sets it (MenuFontStart): an opaque bar, a green box and two lines
static host::PaintBox testBoxes[2];
static host::PaintText testLines[2];
static PanelExtras testExtras = { testBoxes, 2, testLines, 2 };
static int testWidth = 800, testHeight = 600;

static void AddThePanelPass(void *)
{
	PanelPass_AddToFrame(testWidth, testHeight, testExtras);
}

static void MakeTestPanels(int width, int height)
{
	testWidth = width;
	testHeight = height;
	testBoxes[0].x = 0; testBoxes[0].y = 0; testBoxes[0].width = 400; testBoxes[0].height = 32; testBoxes[0].colour = 0xFF404060u; testBoxes[0].overlay = true;
	testBoxes[1].x = 20; testBoxes[1].y = 60; testBoxes[1].width = 200; testBoxes[1].height = 60; testBoxes[1].colour = 0xFF20C040u;
	testLines[0].text = "File  Mode  Object  Shape  Miscellaneous  Options"; testLines[0].x = 10; testLines[0].y = 10; testLines[0].menuFont = true; testLines[0].overlay = true;
	testLines[1].text = "a line of the game's small font"; testLines[1].x = 30; testLines[1].y = 80;

	host::MenuFont font;
	host::MenuFontRefusal why = host::MenuFontRefusal::None;

	if (!host::MenuFont_Read(host::kIntengMenuFont16, sizeof(host::kIntengMenuFont16), &font, &why))
	{
		fprintf(stderr, "inteng_view: the menu font was refused: %s\n", host::MenuFont_Why(why));
	}
	else if (!PanelPass_SetMenuFont(font))
	{
		fprintf(stderr, "inteng_view: the menu font's letters could not be made\n");
	}
	else
	{
		fprintf(stderr, "inteng_view: the menu font is set (%d high)\n", (int)font.height);
	}
}

// The linker's --wrap=main sends the C runtime's call of main here, not to the game's own main (main_posix.cpp, in the game's portable objects, which come first on the link line)
extern "C" int __wrap_main(int argc, char **argv)
{
	if (argc < 2)
	{
		fprintf(stderr, "usage: inteng_view <level name> [frames] [picture.png] [WIDTHxHEIGHT]\n");
		return 2;
	}

	if (strcmp(argv[1], "--autolink-test") == 0)
	{
		return AutolinkTestMain(argc > 2 ? argv[2] : "shape_rifs/barrel2.rif");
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
	bool const panelPass = argc > 6 && strcmp(argv[6], "panelpass") == 0;   // the editor's own panel pass instead (panel_pass.cpp)
	bool const panels = argc > 6 && strcmp(argv[6], "panels") == 0;   // some boxes and a line of text added to the frame, as the editor's panels are
	bool const sky = argc > 8 && (strcmp(argv[8], "sky") == 0 || strcmp(argv[8], "skybox") == 0);   // the sky behind the level, as the editor's lit and textured views have it (a level with no star system: the nebula)
	bool const box = argc > 8 && (strcmp(argv[8], "box") == 0 || strcmp(argv[8], "skybox") == 0);   // the 3D view in a box of the window (the bottom right: the Sky Map's ground inset's place)
	bool const tint = argc > 7 && strcmp(argv[7], "tint") == 0;   // three modules tinted (the editor's selected objects' tint pass, level_view.h LevelView_SetModuleTints)
	bool const outline = argc > 5 && strcmp(argv[5], "outline") == 0;   // the editor's Filled polyline with the textures off: black faces, hard white edges (view_toggles.cpp hiddenLine)
	bool const wire = argc > 5 && strcmp(argv[5], "wire") == 0;   // the editor's white wire look (view_toggles_game.cpp: the hub and the wire screens)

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

	if (panelPass)
	{
		MakeTestPanels(wantedWidth ? wantedWidth : 800, wantedHeight ? wantedHeight : 600);
	}

	if (sky)
	{
		LevelView_SkyBehind(true);
	}

	if (tint)
	{
		int32_t const modules[3] = { 59, 58, 60 };
		uint32_t const colours[3] = { 0xFFFF0000u, 0xFF00FF00u, 0xFFFF7F00u };

		LevelView_SetModuleTints(modules, colours, 3);
	}

	if (outline)
	{
		R_SetEditorUntextured(true, 0xFF000000u);   // host::kHiddenLineFill
		DrawFullBright = 1;
		DrawFilledOutlines = 1;
		DrawFilledOutlinesColour = 0xFFFFFF;
		DrawFilledOutlinesLit = 0;
		DrawFilledOutlinesDepthBias = -0.0001f;   // host::kHiddenLineDepthBias
		WireFrameMode = 0;
	}

	if (wire)
	{
		R_SetEditorUntextured(true, 0xFFFFFFFFu);
		R_SetEditorPlainWhite(true);
		DrawFullBright = 1;
		WireFrameMode = 3;   // host::kWireFrameEverything
	}

	fprintf(stderr, "inteng_view: the frames ...\n");
	int code = 0;

	for (long frame = 1; frame <= frames && bRunning; frame++)
	{
		CheckForWindowsMessages();

		if (box)
		{
			LevelView_MainBox(true, (wantedWidth ? wantedWidth : 800) * 5 / 8, (wantedHeight ? wantedHeight : 600) * 5 / 8, (wantedWidth ? wantedWidth : 800) * 3 / 8, (wantedHeight ? wantedHeight : 600) * 3 / 8);
		}

		if (wantedWidth != 0 && !ViewSurface_BeforeFrame(wantedWidth, wantedHeight, wantedWidth, wantedHeight))
		{
			fprintf(stderr, "inteng_view: frame %ld: the view surface says no to %dx%d\n", frame, wantedWidth, wantedHeight);
			code = 7;
			continue;
		}

		char const *const save = (picture && frame == frames) ? picture : nullptr;

		if (!LevelView_Draw(camera, save, panelPass ? AddThePanelPass : (panels ? AddSomePanels : nullptr), nullptr))
		{
			fprintf(stderr, "inteng_view: frame %ld: the picture wasn't saved\n", frame);
			code = 6;
		}
	}

	printf("inteng_view: the last frame's backdrop: %s\n", D3D_BackdropWay());
	printf("inteng_view: %ld frames drawn%s\n", frames, picture ? (code ? "; the picture was NOT saved" : "; the last one saved") : "");
	ReleaseDirect3D();
	return code;
}
