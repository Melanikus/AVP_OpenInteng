// water_picture_grid.cpp: see water_picture_grid.h. Written 2026-12-01 by Melanikus (Frost) for AVP_OpenInteng; one long scrolled grid of every picture,
// Melanikus (Vasquez), 2026-12-01. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".

#include "3dc.h"
#include "TextureManager.h"        // Tex_CheckExists, Tex_CreateFromRIM, Tex_Release, Tex_GetRealSize
#include "RimLoader.h"             // RimLoaderToolAllowance: the grid's pictures spend none of the open level's allowance
#include "FastFile.h"              // FastFileHandle: the game's packed files, by name

#include <string.h>

#include <string>
#include <vector>

#include "level_objects.h"         // LevelObjects_Generation: the level, to close on its change
#include "loose_pictures.h"        // LoosePictures_Below: the loose files below graphics, their names checked
#include "panel_paint.h"           // PanelPaint_SafeText: a picture's name is hostile text
#include "shape_picker.h"          // the placement picker's grid: its layout, its rows, its scroll bar
#include "state_line.h"
#include "text_scale.h"            // TextScale_BoxToWindow: a tile in the window's pixels, for the harness
#include "texture_window_paint.h"  // ShapePickerPaint_Draw: the placement picker's look
#include "water_picture_grid.h"

int AvPxStockWater_Picture(int stock);       // avpx d3d_hud.cpp: AvPx's stock water picture 1 to 5, by its fixed path; -1 when it can't be had
char const *AvPxStockWater_Name(int stock);  // avpx d3d_hud.cpp: its path ("" past 1 to 5)
extern texID_t MISSING_TEXTURE;              // avpx d3_func.cpp: the texture a picture that can't be had is given (and Tex_CheckExists's answer for a name it hasn't)
extern std::vector<std::vector<FastFileHandle> > fastFileHandles;   // avpx FastFile.cpp: the files of every fast file, by their names (read at the game's start)

namespace
{
	int32_t const kLoadsAFrame = 6;        // pictures of the rest loaded in one frame at most, so a scroll never stalls the editor
	size_t const kMostLoose = 4096;        // loose files looked at under graphics\ at most (a folder may hold anything)

	struct Grid
	{
		bool open = false;
		std::string title;
		std::vector<WaterPictureChoice> choices;
		std::vector<bool> ours;            // choice i's texture was loaded by the grid (and is the grid's to let go)
		std::vector<bool> tried;           // choice i's picture was looked for (loaded or not there)
		int32_t picked = -1;
		std::function<bool(int32_t, WaterPictureChoice const &)> done;
		int32_t pointerX = -1, pointerY = -1;
		int32_t frameWidth = 0, frameHeight = 0;
		host::ShapePickerLayout layout;
		host::ShapePickerView view;
		bool laidOut = false;
		bool thumbHeld = false;
		int32_t thumbGrab = 0;             // where on the thumb it was taken
		uint64_t generation = 0;           // the level's, at the opening
		int32_t screen = -1;               // the bar's screen at the first frame
	};

	Grid grid;

	// The level's own picture for a name of its BMPNAMES: the one the game's loader made for it as the level opened (avpx projload.cpp load_rif_bitmap: each
	// entry's name with its backslashes made '/', loaded as Tex_CreateFromRIM("graphics/" + that), or with Prefer .BMP as "graphics/<it without its ending>.bmp"),
	// found by that same name in the game's texture table. Nothing is opened or loaded here, so a name the level gives never reaches a file (Tao 3); -1 when the
	// game loaded none
	int32_t LevelPicture(std::string const &name)
	{
		std::string path = name;

		for (char &letter : path)
		{
			letter = letter == '\\' ? '/' : letter;   // as Util::ChangeSlashes does before the load
		}

		if (path.empty())
		{
			return -1;
		}

		texID_t found = Tex_CheckExists("graphics/" + path);
		size_t const dot = path.find_last_of('.');

		if (found == MISSING_TEXTURE && dot != std::string::npos)
		{
			found = Tex_CheckExists("graphics/" + path.substr(0, dot) + ".bmp");
		}

		return found == MISSING_TEXTURE || found > 0x7fffffffu ? -1 : (int32_t)found;
	}

	// EVERY PICTURE OF THE GAME'S, by its path: the fast files' (their names as the game read them, small, with '/') and the loose ones below graphics\ (a
	// listing, bounded; links and folders that can't be read are passed over). model::GamePictures_List keeps the ones to offer
	std::vector<std::string> GamePaths()
	{
		std::vector<std::string> paths;

		for (std::vector<FastFileHandle> const &bucket : fastFileHandles)
		{
			for (FastFileHandle const &file : bucket)
			{
				if (paths.size() < model::kGamePicturesMost * 2 && file.fileName.compare(0, 9, "graphics/") == 0)
				{
					paths.push_back(file.fileName);
				}
			}
		}

		for (std::string const &loose : host::LoosePictures_Below(L"graphics", kMostLoose))   // the names checked letter for letter (loose_pictures.h)
		{
			paths.push_back(loose);
		}

		return paths;
	}

	// Loads choice i's picture if it hasn't been looked for: a stock one, AvPx's own; a level's, the one its load made (nothing loaded); one of the rest, by the
	// game's own loader under a tool's allowance, unless the game holds it already (then it is the game's, never let go here). Gives back whether it loaded a file
	bool Load(size_t i)
	{
		if (grid.tried[i])
		{
			return false;
		}

		grid.tried[i] = true;

		WaterPictureChoice &choice = grid.choices[i];
		model::GamePicture const &picture = choice.picture;
		bool loaded = false;

		if (picture.group == model::GamePictureGroup::Water)
		{
			choice.texture = AvPxStockWater_Picture(picture.stock);
		}
		else if (picture.group == model::GamePictureGroup::ThisLevel)
		{
			choice.texture = LevelPicture(picture.name);
		}
		else
		{
			std::string path = "graphics/" + picture.name;

			for (char &letter : path)
			{
				letter = letter == '\\' ? '/' : letter;
			}

			texID_t const held = Tex_CheckExists(path);

			if (held != MISSING_TEXTURE)
			{
				choice.texture = held > 0x7fffffffu ? -1 : (int32_t)held;
			}
			else
			{
				RimLoaderToolAllowance allowance;
				texID_t const made = Tex_CreateFromRIM(path);

				choice.texture = made == MISSING_TEXTURE || made > 0x7fffffffu ? -1 : (int32_t)made;
				grid.ours[i] = choice.texture >= 0;
				loaded = true;
			}
		}

		uint32_t w = 0, h = 0;

		if (choice.texture >= 0 && Tex_GetRealSize((texID_t)choice.texture, &w, &h))
		{
			choice.width = w;
			choice.height = h;
		}

		return loaded;
	}

	// Lets choice i's picture go when the grid loaded it, and forgets it was looked for (it loads again when it comes back into view)
	void LetGo(size_t i)
	{
		if (grid.ours[i] && grid.choices[i].texture >= 0)
		{
			Tex_Release((texID_t)grid.choices[i].texture);
		}

		if (grid.ours[i] || grid.choices[i].picture.group == model::GamePictureGroup::Game)
		{
			grid.choices[i].texture = -1;
			grid.tried[i] = false;
		}

		grid.ours[i] = false;
	}

	// The tiles in view and the row either side of them
	void InViewRange(size_t *from, size_t *to)
	{
		size_t const columns = (size_t)(grid.layout.columns > 0 ? grid.layout.columns : 1);
		size_t const shown = columns * (size_t)(grid.layout.rows > 0 ? grid.layout.rows : 1);

		*from = grid.view.first > columns ? grid.view.first - columns : 0;
		*to = grid.view.first + shown + columns;
		*to = *to > grid.choices.size() ? grid.choices.size() : *to;
	}

	// Closes the grid and gives the answer once (the callback may open the grid again, so the state is cleared first). A picked picture of the rest is handed to
	// the picker; let go when it isn't kept. A picture picked before its tile was loaded (a quick click) is loaded now, so the level's view and AvPx's water
	// have it at once, as one picked after
	void Finish(int32_t row)
	{
		if (row >= 0 && (size_t)row < grid.choices.size() && grid.choices[(size_t)row].texture < 0)
		{
			Load((size_t)row);
		}

		WaterPictureChoice const choice = row >= 0 && (size_t)row < grid.choices.size() ? grid.choices[(size_t)row] : WaterPictureChoice();
		bool const pickedOurs = row >= 0 && (size_t)row < grid.ours.size() && grid.ours[(size_t)row];
		std::function<bool(int32_t, WaterPictureChoice const &)> const done = grid.done;

		for (size_t i = 0; i < grid.choices.size(); i++)
		{
			if ((int32_t)i != row)
			{
				LetGo(i);
			}
		}

		grid = Grid();

		bool const kept = done ? done(row, choice) : false;

		if (pickedOurs && !kept && choice.texture >= 0)
		{
			Tex_Release((texID_t)choice.texture);
		}
	}

	// The level or the screen changed since the opening: closed, as Esc does
	bool ClosedForAChange(int32_t screen)
	{
		if (!grid.open)
		{
			return false;
		}

		if (grid.screen < 0 && screen >= 0)
		{
			grid.screen = screen;
		}

		if (LevelObjects_Generation() == grid.generation && (screen < 0 || screen == grid.screen))
		{
			return false;
		}

		Finish(-1);
		return true;
	}

	// The file's own name of a picture, for under its tile
	std::string ShortName(std::string const &name)
	{
		size_t const slash = name.find_last_of("\\/");

		return host::PanelPaint_SafeText(slash == std::string::npos ? name : name.substr(slash + 1));
	}

	// What a pick of choice i does, for the line under the grid
	std::string PickWords(WaterPictureChoice const &choice)
	{
		std::string size = choice.width && choice.height ? ", " + std::to_string((unsigned long long)choice.width) + " X " +
			std::to_string((unsigned long long)choice.height) : std::string();

		switch (choice.picture.group)
		{
			case model::GamePictureGroup::Water: return choice.words + size + " (AvPx's own: drawn on any level)";
			case model::GamePictureGroup::ThisLevel: return choice.words + size + " (in this level's list)";
			default: return choice.words + size + " (added to this level's list when picked)";
		}
	}
}

std::vector<WaterPictureChoice> WaterPictureGrid_Choices(char const *const *stockWords, int32_t stockCount, std::vector<std::string> const &levelNames)
{
	std::vector<std::string> stockPaths;

	for (int32_t k = 0; stockWords && k < stockCount; k++)
	{
		stockPaths.push_back(AvPxStockWater_Name(k + 1));
	}

	std::vector<WaterPictureChoice> choices;

	for (model::GamePicture const &picture : model::GamePictures_List(GamePaths(), levelNames, stockPaths))
	{
		WaterPictureChoice one;

		one.picture = picture;

		if (picture.group == model::GamePictureGroup::Water && picture.stock >= 1 && picture.stock <= stockCount)
		{
			one.words = "Stock " + std::to_string((long long)picture.stock) + ": " + stockWords[picture.stock - 1];
		}
		else
		{
			one.words = (picture.group == model::GamePictureGroup::ThisLevel ? "Level: " : "Game: ") + host::PanelPaint_SafeText(picture.name);
		}

		choices.push_back(one);
	}

	return choices;
}

void WaterPictureGrid_Open(std::string const &title, std::vector<WaterPictureChoice> const &choices, int32_t picked,
	std::function<bool(int32_t row, WaterPictureChoice const &choice)> done)
{
	WaterPictureGrid_Close();
	grid = Grid();
	grid.open = true;
	grid.title = title;
	grid.choices = choices;
	grid.ours.assign(choices.size(), false);
	grid.tried.assign(choices.size(), false);
	grid.picked = picked >= 0 && picked < (int32_t)choices.size() ? picked : -1;
	grid.done = done;
	grid.generation = LevelObjects_Generation();
	grid.view.selected = grid.picked >= 0 ? (size_t)grid.picked : 0;
}

bool WaterPictureGrid_IsOpen()
{
	return grid.open;
}

void WaterPictureGrid_Draw(int32_t windowWidth, int32_t windowHeight, int32_t screen)
{
	if (!grid.open || ClosedForAChange(screen))
	{
		return;
	}

	grid.frameWidth = windowWidth;
	grid.frameHeight = windowHeight;
	grid.layout = host::ShapePicker_Layout(windowWidth, windowHeight);

	size_t const count = grid.choices.size();

	if (!grid.laidOut)
	{
		grid.view = host::ShapePicker_Show(grid.view, grid.layout, count);   // the picture the water has now in view at the opening
		grid.laidOut = true;
	}
	else
	{
		grid.view = host::ShapePicker_Scroll(grid.view, grid.layout, count, 0);   // a multiple of the columns, inside the list (the window may have changed)
	}

	// LOADED AS THEY SCROLL IN, let go as they scroll away (a row's margin either side)
	size_t from = 0, to = 0;

	InViewRange(&from, &to);

	for (size_t i = 0; i < count; i++)
	{
		if ((i < from || i >= to) && (grid.ours[i] || grid.tried[i]))
		{
			LetGo(i);
		}
	}

	int32_t loads = 0;

	for (size_t i = grid.view.first; i < to && loads < kLoadsAFrame; i++)
	{
		loads += Load(i) ? 1 : 0;
	}

	// the tiles on the screen
	int32_t const hovered = host::ShapePicker_TileAt(grid.layout, grid.view.first, count, grid.pointerX, grid.pointerY);
	std::vector<ShapePickerPaintTile> tiles;

	for (size_t i = grid.view.first; i < count; i++)
	{
		int32_t box[4];

		if (!host::ShapePicker_TileBox(grid.layout, grid.view.first, i, box))
		{
			break;
		}

		ShapePickerPaintTile t;

		t.texture = grid.choices[i].texture;
		t.x = box[0];
		t.y = box[1];
		t.side = box[2];
		t.nameHeight = host::kShapePickerNameHeight;
		t.selected = (int32_t)i == hovered || (hovered < 0 && (int32_t)i == grid.picked);
		t.name = ShortName(grid.choices[i].picture.name);
		t.words = t.texture >= 0 ? std::string() : (grid.tried[i] ? "not loaded" : "loading...");
		tiles.push_back(t);
	}

	std::vector<std::string> lines;

	lines.push_back(grid.title + ": " + (hovered >= 0 ? PickWords(grid.choices[(size_t)hovered]) :
		(grid.picked >= 0 ? PickWords(grid.choices[(size_t)grid.picked]) + " (its picture now)" : std::string("no picture framed"))));
	lines.push_back("A left click picks the picture; the wheel or the bar on the right scrolls; Esc keeps it as it is. " +
		std::to_string((unsigned long long)count) + " pictures");

	ShapePickerPaint_Draw(windowWidth, windowHeight, tiles, host::ShapePicker_Bar(grid.layout, grid.view, count, windowWidth), lines, grid.layout.wordsX,
		grid.layout.wordsY);
}

void WaterPictureGrid_Pointer(int32_t x, int32_t y)
{
	if (grid.open)
	{
		grid.pointerX = x;
		grid.pointerY = y;
	}
}

bool WaterPictureGrid_Press(int32_t x, int32_t y)
{
	if (!grid.open)
	{
		return false;
	}

	if (ClosedForAChange(-1) || !grid.laidOut)
	{
		return true;
	}

	size_t const count = grid.choices.size();
	host::ShapePickerBar const bar = host::ShapePicker_Bar(grid.layout, grid.view, count, grid.frameWidth);
	host::ShapePickerBarPart const part = host::ShapePicker_BarPartAt(bar, x, y);

	if (part == host::ShapePickerBarPart::Thumb)
	{
		grid.thumbHeld = true;
		grid.thumbGrab = y - bar.thumb[1];
		return true;
	}

	if (part != host::ShapePickerBarPart::None)
	{
		grid.view = host::ShapePicker_BarPress(grid.view, grid.layout, count, part);
		return true;
	}

	int32_t const at = host::ShapePicker_TileAt(grid.layout, grid.view.first, count, x, y);

	if (at >= 0)
	{
		Finish(at);
	}

	return true;   // a press outside the tiles does nothing: the grid stays until a pick or Esc
}

bool WaterPictureGrid_Drag(int32_t y)
{
	if (!grid.open || !grid.thumbHeld)
	{
		return false;
	}

	size_t const count = grid.choices.size();
	host::ShapePickerBar const bar = host::ShapePicker_Bar(grid.layout, grid.view, count, grid.frameWidth);

	grid.view = host::ShapePicker_ThumbTo(grid.view, grid.layout, count, bar, y - grid.thumbGrab);
	return true;
}

bool WaterPictureGrid_Release()
{
	bool const was = grid.open && grid.thumbHeld;

	grid.thumbHeld = false;
	return was;
}

void WaterPictureGrid_Wheel(int32_t delta)
{
	if (!grid.open || delta == 0 || ClosedForAChange(-1))
	{
		return;
	}

	int32_t const notches = delta / 120 != 0 ? delta / 120 : (delta > 0 ? 1 : -1);

	grid.view = host::ShapePicker_Scroll(grid.view, grid.layout, grid.choices.size(), -notches);   // the wheel toward you (a negative delta) scrolls down
}

bool WaterPictureGrid_Escape()
{
	if (!grid.open)
	{
		return false;
	}

	Finish(-1);
	return true;
}

void WaterPictureGrid_Close()
{
	if (grid.open)
	{
		Finish(-1);
	}
}

void WaterPictureGrid_StateLine()
{
	size_t loaded = 0;

	for (size_t i = 0; i < grid.choices.size(); i++)
	{
		loaded += grid.choices[i].texture >= 0 && grid.picked != (int32_t)i ? 1 : 0;
	}

	// waterpictures: "closed", or "open | <title> | <n> choices | picked <k> | count <n> | first <k> | loaded <n>" (loaded: the pictures held for tiles now)
	std::string words = grid.open ? "open | " + grid.title + " | " + std::to_string((unsigned long long)grid.choices.size()) + " choices | picked " +
		std::to_string((long long)grid.picked) + " | count " + std::to_string((unsigned long long)grid.choices.size()) + " | first " +
		std::to_string((unsigned long long)grid.view.first) + " | loaded " + std::to_string((unsigned long long)loaded) : std::string("closed");

	for (char &letter : words)
	{
		letter = letter == '"' ? '\'' : letter;   // the state line's fields are quoted: a level's name never ends one early
	}

	StateLine_Add("waterpictures", words);

	// waterpicturecells: each tile on the screen as "<its words>~<x> <y> <w> <h>" (the words with "_" for each space, '|', '~' and '"': "Stock_2:_Invasion's_pool"),
	// by "|", in the window's pixels as the placement picker's pickerboxes are, so a scenario's click-in presses the middle of one by its name
	std::string cellWords;

	if (grid.open && grid.laidOut)
	{
		bool first = true;

		for (size_t i = grid.view.first; i < grid.choices.size(); i++)
		{
			int32_t box[4], window[4] = {};

			if (!host::ShapePicker_TileBox(grid.layout, grid.view.first, i, box))
			{
				break;
			}

			std::string name = grid.choices[i].words;

			for (char &letter : name)
			{
				letter = letter == ' ' || letter == '|' || letter == '~' || letter == '"' ? '_' : letter;
			}

			host::TextScale_BoxToWindow(box[0], box[1], box[2], box[3], &window[0], &window[1], &window[2], &window[3]);
			cellWords += (first ? "" : "|") + name + "~" + std::to_string((long long)window[0]) + " " + std::to_string((long long)window[1]) + " " +
				std::to_string((long long)window[2]) + " " + std::to_string((long long)window[3]);
			first = false;
		}
	}

	StateLine_Add("waterpicturecells", cellWords);
	StateLine_Add("waterpicturebar", grid.open && grid.laidOut ?
		host::ShapePicker_BarWords(host::ShapePicker_Bar(grid.layout, grid.view, grid.choices.size(), grid.frameWidth)) : std::string());
}
