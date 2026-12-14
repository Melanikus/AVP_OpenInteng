// water_picture_grid.cpp: see water_picture_grid.h. Written 2026-12-01 by Melanikus (Frost) for AVP_OpenInteng; one long scrolled grid of every picture,
// Melanikus (Vasquez), 2026-12-01. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".

#include "3dc.h"
#include "TextureManager.h"        // Tex_CheckExists, Tex_CreateFromRIM, Tex_Release, Tex_GetRealSize
#include "RimLoader.h"             // RimLoaderToolAllowance: the grid's pictures spend none of the open level's allowance
#include "FastFile.h"              // FastFileHandle: the game's packed files, by name

#include <string.h>

#include <algorithm>
#include <chrono>
#include <set>
#include <string>
#include <vector>

#include "level_objects.h"         // LevelObjects_Generation: the level, to close on its change
#include "loose_pictures.h"        // LoosePictures_Below: the loose files below graphics, their names checked
#include "panel_paint.h"           // PanelPaint_SafeText: a picture's name is hostile text
#include "picture_keep.h"          // model::PictureKeep: the pictures read, kept while the level is open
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
	// A FEW MS OF READING A FRAME, NOT A COUNT: pictures are read from their files until a frame has spent this long on them (at least one a frame, so a slow
	// file is read all the same). The editor draws a frame every 40 ms (editor_main.cpp's frame cap) and its own work takes a few of them, so 8 ms of reading
	// leaves the frame its time. Measured 2026-12-12 with six a frame instead: the worst frame was 64 ms (one file took 10 ms at most). Our choice of size.
	uint32_t const kReadMsAFrame = 8;
	size_t const kMostLoose = 4096;        // loose files looked at under graphics\ at most (a folder may hold anything)
	size_t const kMostTimed = 65536;       // frames whose times are kept for the middle one (about 45 minutes at 25 a second); the count and the worst go on

	// THE GRID'S OWN CLOCK (a mapper's report, 2026-12-12: "Texture picker, across all modes, reloads the textures and locks everything up as I scroll up and
	// down"): each frame's time while the grid is open, and the files it read, kept apart for the way down and the way back, so a run can say how a scroll
	// down and back up felt (the worst frame and the middle one) and what the way back read again
	struct Way
	{
		std::vector<uint32_t> frameMs;     // each frame's time, in ms (kMostTimed at most)
		uint32_t frames = 0;
		uint32_t worst = 0;                // the longest frame, in ms
		uint32_t loads = 0;                // picture files read
		uint32_t reading = 0;              // the most ms one frame spent reading picture files (what reading costs a frame, apart from the frame's own ups and downs)
	};

	struct Grid
	{
		bool open = false;
		std::string title;
		std::vector<WaterPictureChoice> choices;
		std::vector<bool> ours;            // choice i's texture is one the keep holds (read from its file by a picker: the keep's to let go, never the game's)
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
		Way down, back;                    // the clock: the frames that scrolled down (and the first ones), and the frames that scrolled back up
		bool goingBack = false;            // the way the rows went last (a frame with no scroll is counted the way they went before it)
		size_t lastFirst = 0;              // the first tile on the screen at the last frame
		bool drawn = false;                // a frame was drawn since the opening (its time is counted from the next)
		std::chrono::steady_clock::time_point lastDraw;
		uint32_t slowestLoad = 0;          // the longest read of one picture file, in ms
		double readingNow = 0.0;           // ms spent reading picture files in this frame (its parts of a ms counted too)
		uint64_t readBytes = 0;            // the pictures read, at 4 bytes a pixel (as the tool's allowance counts them, RimLoader.h)
		uint32_t readTwice = 0;            // picture files read in this opening that the level had read before (ReadOnce)
	};

	uint32_t MsSince(std::chrono::steady_clock::time_point from)
	{
		double const ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - from).count();

		return ms <= 0.0 ? 0 : (ms >= 4.0e9 ? 4000000000u : (uint32_t)(ms + 0.5));
	}

	// The middle frame time of a way (0 with none)
	uint32_t Median(std::vector<uint32_t> times)
	{
		if (times.empty())
		{
			return 0;
		}

		std::nth_element(times.begin(), times.begin() + (std::ptrdiff_t)(times.size() / 2), times.end());
		return times[times.size() / 2];
	}

	Grid grid;

	// THE PICTURES KEPT (model/picture_keep.h): every picture a picker read from its file stays, by that file's name, while the level is open: scrolled away
	// and back, the picker closed and opened again from any mode, it is drawn at once and never read again. It is let go only when the level goes
	// (WaterPictureGrid_LevelGoes), when Texture Map's import writes a file of that name again (WaterPictureGrid_Forget), or past the cap (the one used longest
	// ago first, never one on the screen). A reset of the graphics device keeps them: a picture read from a file is a managed texture, which Direct3D gives
	// back by itself (avpx d3_func.cpp R_CreateTexture, TextureUsage_Normal); only a film's are let go at a reset, and no film is offered here.
	// THE CAP: the editor is a 32-bit program (2 GB to hold everything in), and the open level may hold 256 MB of pictures itself (avpx RimLoader.h), so the
	// pictures kept hold far less: 96 MB. The game's whole offer, measured on 2026-12-12, is about 58 MB: Invasion's grid scrolled all the way down read 875
	// pictures, 58,928 KB (acceptance-texture-picker-scroll-back). 96 MB holds all of it with room for the custom pictures other levels have imported, counted
	// as the tool's allowance counts them (4 bytes a pixel), and under that allowance (RimLoader.h, 256 MB). Our choice of size, for this reason; raise it when
	// the editor can hold 4 GB.
	uint64_t const kKeptMostBytes = 96ull * 1024 * 1024;

	model::PictureKeep keep(kKeptMostBytes);
	uint64_t frameNumber = 0;          // the grid's frames, counted for the keep (the one used longest ago goes first)
	uint64_t keptGeneration = 0;       // the level the kept pictures were read under (LevelObjects_Generation)

	// The file a picture of the rest is read from, as the game names it in its table: "graphics/" and the name, its slashes the game's way
	std::string FilePath(model::GamePicture const &picture)
	{
		std::string path = "graphics/" + picture.name;

		for (char &letter : path)
		{
			letter = letter == '\\' ? '/' : letter;
		}

		return path;
	}

	// Lets go of pictures the keep gave back: each only while the game's table still gives its name that number (else the game let it go already, or the
	// number is another picture's now: not ours to let go). A tile of the open grid that showed one waits for it again (read again if it comes back into view)
	void LetGoKept(std::vector<model::PictureGone> const &gone)
	{
		for (model::PictureGone const &one : gone)
		{
			if (one.texture >= 0 && Tex_CheckExists(one.name) == (texID_t)one.texture)
			{
				Tex_Release((texID_t)one.texture);
			}

			for (size_t i = 0; i < grid.choices.size(); i++)
			{
				if (grid.ours[i] && grid.choices[i].texture == one.texture)
				{
					grid.choices[i].texture = -1;
					grid.tried[i] = false;
					grid.ours[i] = false;
				}
			}
		}
	}

	// The level changed under the kept pictures without saying so (its going lets them go first: WaterPictureGrid_LevelGoes): the new level's load may have
	// been given their numbers by their names, so none of them is let go now (that could take a picture from under the level); they are forgotten, held
	// until the program ends (at most the cap)
	void ForgetForAnotherLevel()
	{
		if (keep.Count() > 0 && keptGeneration != LevelObjects_Generation())
		{
			keep.ForgetAll();
		}

		keptGeneration = LevelObjects_Generation();
	}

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

	// THE PICTURES READ TWICE (a mapper's report, 2026-12-12: the picker "reloads the textures ... as I scroll up and down"): the picture files read from
	// their files while this level is open, by name, so the clock can say how many were read a second time. A picture read once should stay held while the
	// level is open, scrolled away and back or the picker opened again, so a run checks that none is (acceptance-texture-picker-scroll-back: read twice 0).
	// That counts what the report is about, and not the way back's files: under load the way down doesn't reach every picture in its few ms of reading a
	// frame, and the way back then reads the last few for the first time (seen 2026-12-12 beside a 4-shard run: the way down read 875 of 879, the way
	// back the other 4, none of them twice). The names are forgotten when the level goes (WaterPictureGrid_LevelGoes) or a read finds another level
	// (LevelObjects_Generation), and one name when Texture Map's import writes its file again (WaterPictureGrid_Forget): its next read is then its
	// first. At most kMostNamesRead names are kept (one for each file the pickers offer, which is far fewer); past that, a new name isn't kept, and
	// its second read isn't counted. Our choice of size.
	size_t const kMostNamesRead = 65536;

	struct ReadOnce
	{
		uint64_t generation = 0;          // the level the names are for
		std::set<std::string> names;      // the picture files it has read
	};

	ReadOnce readOnce;

	// Counts a picture file about to be read again while the level is open (grid.readTwice), and remembers it
	void CountIfReadBefore(std::string const &path)
	{
		uint64_t const level = LevelObjects_Generation();

		if (readOnce.generation != level)
		{
			readOnce.names.clear();
			readOnce.generation = level;
		}

		if (readOnce.names.count(path) > 0)
		{
			grid.readTwice += grid.readTwice < 0xffffffffu ? 1 : 0;
		}
		else if (readOnce.names.size() < kMostNamesRead)
		{
			readOnce.names.insert(path);
		}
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
			ForgetForAnotherLevel();

			std::string const path = FilePath(picture);
			int32_t const kept = keep.Find(path, frameNumber);
			texID_t const held = Tex_CheckExists(path);

			if (kept >= 0 && held == (texID_t)kept)
			{
				choice.texture = kept;   // KEPT: read before, in this or another opening; drawn at once
				grid.ours[i] = true;
			}
			else if (held != MISSING_TEXTURE)
			{
				// the game holds it (one of the level's, or one a pick handed to the level): never let go here. A kept picture whose name the game's table gives
				// another number now isn't ours any more: forgotten, never let go
				keep.Hand(path);
				choice.texture = held > 0x7fffffffu ? -1 : (int32_t)held;
			}
			else
			{
				keep.Hand(path);   // (kept once, but the game let it go since: forgotten)

				CountIfReadBefore(path);

				RimLoaderToolAllowance allowance;
				auto const readFrom = std::chrono::steady_clock::now();
				texID_t const made = Tex_CreateFromRIM(path);
				uint32_t const took = MsSince(readFrom);

				choice.texture = made == MISSING_TEXTURE || made > 0x7fffffffu ? -1 : (int32_t)made;
				grid.slowestLoad = took > grid.slowestLoad ? took : grid.slowestLoad;
				grid.readingNow += std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - readFrom).count();
				loaded = true;
			}
		}

		uint32_t w = 0, h = 0;

		if (choice.texture >= 0 && Tex_GetRealSize((texID_t)choice.texture, &w, &h))
		{
			choice.width = w;
			choice.height = h;
			grid.readBytes += loaded ? (uint64_t)w * h * 4 : 0;
		}

		// A picture just read is KEPT (its size counted as the tool's allowance counts it). One that can't fit beside the pictures on the screen is given back
		// at once: its tile says it isn't loaded, and it isn't read again in this opening (tried stays)
		if (loaded && choice.texture >= 0)
		{
			std::string const path = FilePath(picture);
			int32_t const made = choice.texture;
			std::vector<model::PictureGone> const gone = keep.Keep(path, made, (uint64_t)w * h * 4, frameNumber);
			bool const refused = std::any_of(gone.begin(), gone.end(), [&path](model::PictureGone const &one) { return one.name == path; });

			grid.ours[i] = !refused;
			LetGoKept(gone);

			if (refused)
			{
				choice.texture = -1;
				choice.width = choice.height = 0;
			}
		}

		return loaded;
	}

	// A tile scrolled more than a row past the screen: a picture the keep holds stays (drawn at once when it comes back); one the game holds is looked up again
	// then (nothing is read for it)
	void LetGo(size_t i)
	{
		if (!grid.ours[i] && grid.choices[i].picture.group == model::GamePictureGroup::Game)
		{
			grid.choices[i].texture = -1;
			grid.tried[i] = false;
		}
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

	// Closes the grid and gives the answer once (the callback may open the grid again, so the state is cleared first). Nothing read is let go: the keep holds
	// it for the next opening. A picked picture of the rest is handed to the picker; when the picker keeps it (the level holds it now), it leaves the keep,
	// which never lets it go then. A picture picked before its tile was loaded (a quick click) is loaded now, so the level's view and AvPx's water have it at
	// once, as one picked after
	void Finish(int32_t row)
	{
		if (row >= 0 && (size_t)row < grid.choices.size() && grid.choices[(size_t)row].texture < 0)
		{
			Load((size_t)row);
		}

		WaterPictureChoice const choice = row >= 0 && (size_t)row < grid.choices.size() ? grid.choices[(size_t)row] : WaterPictureChoice();
		bool const pickedOurs = row >= 0 && (size_t)row < grid.ours.size() && grid.ours[(size_t)row];
		std::function<bool(int32_t, WaterPictureChoice const &)> const done = grid.done;

		grid = Grid();

		bool const kept = done ? done(row, choice) : false;

		if (pickedOurs && kept)
		{
			keep.Hand(FilePath(choice.picture));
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

	// THE CLOCK: the frame that ended now is counted the way the rows went in it; then this frame's way, from where the rows are now
	auto const now = std::chrono::steady_clock::now();

	if (grid.drawn)
	{
		Way &ended = grid.goingBack ? grid.back : grid.down;
		uint32_t const took = MsSince(grid.lastDraw);

		ended.frames++;
		ended.worst = took > ended.worst ? took : ended.worst;

		if (ended.frameMs.size() < kMostTimed)
		{
			ended.frameMs.push_back(took);
		}
	}

	grid.drawn = true;
	grid.lastDraw = now;
	grid.goingBack = grid.view.first < grid.lastFirst ? true : (grid.view.first > grid.lastFirst ? false : grid.goingBack);
	grid.lastFirst = grid.view.first;

	// LOADED AS THEY SCROLL IN, and KEPT (a row's margin either side): the kept pictures on the screen are marked used in this frame first, so no picture
	// read below pushes one of them out of the keep
	size_t from = 0, to = 0;

	InViewRange(&from, &to);
	frameNumber++;

	for (size_t i = 0; i < count; i++)
	{
		if ((i < from || i >= to) && (grid.ours[i] || grid.tried[i]))
		{
			LetGo(i);
		}
		else if (i >= from && i < to && grid.ours[i])
		{
			keep.Find(FilePath(grid.choices[i].picture), frameNumber);
		}
	}

	int32_t loads = 0;

	grid.readingNow = 0.0;
	auto const readingFrom = std::chrono::steady_clock::now();

	for (size_t i = grid.view.first; i < to && (loads == 0 || MsSince(readingFrom) < kReadMsAFrame); i++)
	{
		loads += Load(i) ? 1 : 0;
	}

	Way &way = grid.goingBack ? grid.back : grid.down;

	way.loads += (uint32_t)loads;
	uint32_t const readingMs = grid.readingNow >= 4.0e9 ? 4000000000u : (uint32_t)(grid.readingNow + 0.5);

	way.reading = readingMs > way.reading ? readingMs : way.reading;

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

void WaterPictureGrid_LevelGoes()
{
	WaterPictureGrid_Close();
	ForgetForAnotherLevel();       // (kept under another level: not ours to let go any more)
	LetGoKept(keep.ForgetAll());   // the kept pictures go before the level does, so the next level's load is never given one of their numbers
	readOnce.names.clear();        // and the names of the files read (CountIfReadBefore): they are the level's, and held till the next read otherwise
}

void WaterPictureGrid_Forget(std::string const &file)
{
	LetGoKept(keep.Forget(file));
	readOnce.names.erase(file);   // its file is new: its next read is its first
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

	// waterpicturetimes (the grid's own clock): "closed", or "down frames <n> worst <ms> median <ms> loads <n> reading <ms> | back frames <n> worst <ms> median <ms>
	// loads <n> reading <ms> | slowest load <ms> | read <KB> KB | read twice <n> | held <n> pictures <KB> KB": the frames since the opening, the way down (and the first ones) and the
	// way back apart, the picture files each way read and the most ms one frame spent reading them, the longest read of one, all the grid read (4 bytes a
	// pixel), the picture files read in this opening that the level had read before (ReadOnce), and the pictures kept now and their size
	std::string times = "closed";

	if (grid.open)
	{
		size_t const held = keep.Count();         // every picture kept, from this opening and the ones before
		uint64_t const heldBytes = keep.Bytes();

		times.clear();

		for (Way const *way : {&grid.down, &grid.back})
		{
			times += std::string(way == &grid.down ? "down" : " | back") + " frames " + std::to_string((unsigned long long)way->frames) + " worst " +
				std::to_string((unsigned long long)way->worst) + " median " + std::to_string((unsigned long long)Median(way->frameMs)) + " loads " +
				std::to_string((unsigned long long)way->loads) + " reading " + std::to_string((unsigned long long)way->reading);
		}

		times += " | slowest load " + std::to_string((unsigned long long)grid.slowestLoad) + " | read " + std::to_string((unsigned long long)(grid.readBytes / 1024)) +
			" KB | read twice " + std::to_string((unsigned long long)grid.readTwice) + " | held " + std::to_string((unsigned long long)held) + " pictures " + std::to_string((unsigned long long)(heldBytes / 1024)) + " KB";
	}

	StateLine_Add("waterpicturetimes", times);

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
