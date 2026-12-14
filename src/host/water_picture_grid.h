// water_picture_grid.h: THE PICTURE GRID, every picture of the game's to pick a Water Surface's or a Waterfall's picture by (the owner, 2026-12-01, through
// Bishop: "I want to see the textures", "show texture also when creating it", then "I wanted all textures in the game (with the ones used on water/waterfalls
// at the top)", "Every texture picker on open inteng should show every texture we have availible", "One long scroll grid, for water, starting with all water
// texture"). Written 2026-12-01 by Melanikus (Frost) for AVP_OpenInteng; made one long scrolled grid of every picture by Melanikus (Vasquez), 2026-12-01.
// AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// WHAT IT SHOWS: the placement picker's grid (shape_picker.h: its layout, its rows that the wheel scrolls, and its scroll bar down the right, whose thumb is
// dragged; texture_window_paint.h ShapePickerPaint_Draw), a tile for each picture, its file's name under it. The list is model/game_pictures.h's: AvPx's five
// stock waters first, then this level's own pictures, then every other picture of the game's environments and every level's custom imports, by name. The
// pointer over a tile says its whole name, its size and what a pick does, under the grid; a left click picks it; Esc keeps the picture as it was.
// LOADED AS THEY SCROLL INTO VIEW ("One long scroll grid"): a picture is loaded when its tile comes on the screen, a few ms of reading a frame, and KEPT while
// the level is open (model/picture_keep.h: scrolled away and back, or the grid opened again from any mode, it is drawn at once and never read again; a cap
// bounds them, water_picture_grid.cpp says its size). A stock or a level's picture is the one the game already holds, and is never let go here; one of the
// rest is loaded by the game's own loader, as a level's picture is (graphics\ + its name), under a tool's allowance of its own (RimLoader.h), so it spends
// none of the open level's. The picture picked from the rest is handed to the picker (done): the level's when the picker keeps it.
// WHERE THE NAMES COME FROM (Tao 3): the game's pictures from its own fast files' index (FastFile.cpp fastFileHandles, read once at the game's start) and a
// listing of the game folder's `graphics\`; the level's own from its list, each held to the game's rule for a name (model/game_pictures.h). No file is ever
// opened by a name a level gives: a level's picture is the one its load already made, looked up by name in the game's table (Tex_CheckExists).
// IT CLOSES BY ITSELF, as Esc does, when the level changes (another level, or a swap of it: LevelObjects_Generation) or the screen does.
#pragma once

#include <stdint.h>

#include <functional>
#include <string>
#include <vector>

#include "game_pictures.h"   // model::GamePicture: a choice's picture, its group and its stock number

// One choice of the grid: its words (already safe to show), its picture, and the game's texture number while it is loaded (-1 when it isn't)
struct WaterPictureChoice
{
	std::string words;
	model::GamePicture picture;
	int32_t texture = -1;
	uint32_t width = 0, height = 0;   // the picture's size, once loaded
};

// The choices for a water's or a waterfall's picture, in the grid's order: AvPx's stock pictures 1 to stockCount ("Stock <n>: <words>"), then the level's own
// (levelNames, the names as the level's BMPNAMES spells them: "Level: <name>"), then every other picture of the game's ("Game: <name>"). Nothing is loaded yet
std::vector<WaterPictureChoice> WaterPictureGrid_Choices(char const *const *stockWords, int32_t stockCount, std::vector<std::string> const &levelNames);

// Opens the grid. picked: the choice framed at the start (-1: none). done is called once: with the choice clicked and its picture (choice.texture, .width,
// .height: the game's texture number and size), or -1 and an empty choice for Esc, a level change or a screen change. done gives back true when the picker
// KEEPS a picture of the rest (the level holds it now); false, and the grid lets it go
void WaterPictureGrid_Open(std::string const &title, std::vector<WaterPictureChoice> const &choices, int32_t picked,
	std::function<bool(int32_t row, WaterPictureChoice const &choice)> done);
bool WaterPictureGrid_IsOpen();
void WaterPictureGrid_Draw(int32_t windowWidth, int32_t windowHeight, int32_t screen);   // each frame (the editor's own pixels): screen, the bar's screen now
void WaterPictureGrid_Pointer(int32_t x, int32_t y);   // the pointer, in the editor's own pixels (as the texture chooser's)
bool WaterPictureGrid_Press(int32_t x, int32_t y);     // a left press: true when the grid is open (it takes every press): a tile picks, the bar scrolls
bool WaterPictureGrid_Drag(int32_t y);                 // the left button held: true while the bar's thumb is dragged (the rows follow it)
bool WaterPictureGrid_Release();                       // the left button up: true when it let the thumb go
void WaterPictureGrid_Wheel(int32_t delta);            // the wheel (WM_MOUSEWHEEL's delta): the rows scroll
bool WaterPictureGrid_Escape();                        // Esc: true when the grid was open (it closes, the picture kept)
void WaterPictureGrid_Close();                         // closes it, as Esc does, if it is open
// The level is going: the grid closes, and every picture the pickers kept (model/picture_keep.h) is let go, before the level is, so the next level's load is
// never given one of their numbers by a name
void WaterPictureGrid_LevelGoes();
// Texture Map's import is about to read `file` ("graphics/<entry>", '/' between folders) again: a kept picture of that name, read from the file before it
// was written, is let go first, so the import reads the new one and the level never shares a texture with the keep
void WaterPictureGrid_Forget(std::string const &file);
// The harness's fields: waterpictures ("closed", or "open | <title> | <n> choices | picked <k> | count <n> | first <k> | loaded <n>"), waterpicturecells (the
// tiles on the screen: "<words, spaces as _>~x y w h|..." in the window's pixels), waterpicturebar (the scroll bar's boxes), waterpicturetimes (the grid's own
// clock since the opening: the frames' worst and middle time and the picture files read, the way down and the way back apart; water_picture_grid.cpp says its words)
void WaterPictureGrid_StateLine();
