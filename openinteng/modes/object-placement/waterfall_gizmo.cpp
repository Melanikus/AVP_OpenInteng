// waterfall_gizmo.cpp: see waterfall_gizmo.h. Written 2026-11-29 for AVP_OpenInteng, after water_gizmo.cpp of the same day. AVP_OpenInteng's
// own code: see License.txt, "AVP_OpenInteng's own code". The includes are water_gizmo.cpp's (editor_shared.h needs them).

#include <windows.h>

#include <ctype.h>
#include <math.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#include <functional>
#include <set>
#include <string>
#include <vector>

#include "click_mode.h"
#include "editor_shared.h"
#include "gizmo.h"
#include "inteng_menus.h"      // kIntengScreens: which screen is shown
#include "level_file.h"
#include "level_chunks.h"       // FindEnvironmentChildren
#include "level_objects.h"
#include "level_view.h"         // LevelView_LevelBox, LevelView_AModuleHoldsSheet: the level's box and modules, as AvPx works them out
#include "menu_bar.h"
#include "panel_paint.h"        // PanelPaint_SafeText: a texture's name is the level's, hostile text
#include "pick_game.h"
#include "selection.h"
#include "shape_picker_screen.h"
#include "special_mode.h"
#include "state_line.h"
#include "text_scale.h"
#include "water_gizmo.h"        // WaterGizmo_Forget: a waterfall made current, no water surface is
#include "water_tap_gizmo.h"
#include "weather_screen.h"   // WeatherScreen_Is: the screen the waterfalls are made, picked and edited on
#include "waterfall_gizmo.h"
#include "texture_add.h"       // TextureAdd_GamePicture: a picture of the game's added to the level's list, picked from the grid
#include "water_picture_grid.h"   // the pictures themselves, to pick by (the owner, 12-01)
#include "avpx_waterfall.h"
#include "bitmap_names.hpp"     // Chunk_With_BMPs: BMPNAMES, the level's own pictures
#include "avpx_switch.h"        // AvPx=0: no gizmo, and no trim written into the level (added 2026-12-18)
#include "dialogs.h"            // Dialogs_Form: the waterfall's own window
#include "waterfall_sheet_gizmo.h"
#include "world_overlay.h"
#include "editor_keys.h"   // the editor's own key and message names

namespace
{
	// THE LEVEL'S WATERFALLS as last read (again on every change of the level: its identity and Changes())
	std::vector<host::Waterfall> falls;
	host::WaterfallRead lastRead;
	host::WaterfallResult lastReadResult = host::WaterfallResult::NothingOpen;
	LevelIdentity readOn;          // which open, and which swap of it (level_file.h), the records were read from; none: read again
	unsigned readChanges = ~0u;    // and its count of edits then

	int32_t current = -1;    // the current waterfall's number in the list, -1 for none
	bool ownWrite = false;   // the level was swapped by this file's own write (WriteAll): the current waterfall stays current through it

	// what the last frame drew: the hits and the drags use exactly that
	bool shown = false;
	bool haveCamera = false;
	host::PickCamera camera = {};
	host::GizmoFrame frame;
	host::Waterfall fall = {};       // the current waterfall as shown (during a drag: as dragged)
	host::FallHandle hover = host::FallHandle::None;
	int32_t pointerX = -1, pointerY = -1;

	// the drag
	bool dragging = false;
	host::FallHandle handle = host::FallHandle::None;
	host::PickCamera dragCamera = {};
	host::GizmoFrame dragFrame;
	host::Waterfall start = {}, now = {};
	int32_t dragIndex = -1;
	double startAlong = 0.0;
	double startPlane[3] = { 0.0, 0.0, 0.0 };   // where the mouse's line met the flat plane at the press (the ball)

	// one step of undo: the waterfall before the last written edit, and after it (taken back only while it is still as it was written)
	bool undoReady = false;
	int32_t undoIndex = -1;
	host::Waterfall undoBefore = {}, undoAfter = {};

	std::vector<host::TrackLine> sent;   // the gizmo's lines as the frame last sent them (waterfalldrawn)
	int32_t frameWidth = 0, frameHeight = 0;
	bool frameCalled = false;
	LevelIdentity trimmedOn;   // the level and its swap last checked for a waterfall past the box
	std::string words;
	std::string last = "none";    // waterfalllast: the last edit written

	char const *const kWhat = "Waterfall (AvPx)";
	char const *const kStockWords[] = { "the fall's stream", "Invasion's pool", "Invasion's shaft", "Derelict's", "Colony's" };   // stock 1 to 5 (AVPXWATR's table)
	int32_t const kStockRows = (int32_t)(sizeof(kStockWords) / sizeof(kStockWords[0]));
	static_assert(sizeof(kStockWords) / sizeof(kStockWords[0]) == (size_t)host::kWaterfallStockPictures, "a name for each of AvPx's stock pictures");

	void Say(std::string const &text)
	{
		words = text;
		statusWords = words.c_str();
	}

	bool Same(host::Waterfall const &a, host::Waterfall const &b)
	{
		return a.along == b.along && a.lipFrom == b.lipFrom && a.lipTo == b.lipTo && a.lipAt == b.lipAt && a.topY == b.topY && a.bottomY == b.bottomY && a.pours == b.pours &&
			a.scroll == b.scroll && a.alpha == b.alpha && a.spray == b.spray && a.textureRepeat == b.textureRepeat && a.stockWater == b.stockWater && a.texture == b.texture;
	}

	std::string N(long long v)
	{
		return std::to_string(v);
	}

	// A length in metres, as the window shows it and takes it: 4000 is "4", 4500 "4.5", 64 "0.064"
	std::string Metres(int32_t mm)
	{
		std::string whole = N(mm / 1000);
		int32_t const part = mm % 1000;

		if (part == 0)
		{
			return whole;
		}

		char three[8];

		_snprintf_s(three, sizeof(three), _TRUNCATE, "%03d", (int)part);

		std::string decimals = three;

		while (!decimals.empty() && decimals.back() == '0')
		{
			decimals.pop_back();
		}

		return whole + "." + decimals;
	}

	// Just its picture: "stock 1 (the fall's stream)", "texture <name>"
	std::string PictureWords(host::Waterfall const &f)
	{
		return f.stockWater >= 1 && f.stockWater <= kStockRows ? "stock " + N(f.stockWater) + " (" + kStockWords[f.stockWater - 1] + ")" :
			"texture " + host::PanelPaint_SafeText(f.texture);
	}

	std::string Look(host::Waterfall const &f)
	{
		return PictureWords(f) + ", " + (f.textureRepeat == 0 ? std::string("stretched once") : "every " + Metres(f.textureRepeat) + " m") + ", scrolling " + Metres(f.scroll) +
			" m a second, solid " + N(f.alpha) + " of 255, spray " + (f.spray ? "on" : "off");
	}

	std::string Words(host::Waterfall const &f)
	{
		char const lip = f.along == 0 ? 'x' : 'z', other = f.along == 0 ? 'z' : 'x';

		return std::string("lip along ") + lip + " " + N(f.lipFrom) + " to " + N(f.lipTo) + " at " + other + " " + N(f.lipAt) + ", from height " + N(f.topY) + " down to " +
			N(f.bottomY) + ", pouring to " + (f.pours > 0 ? "+" : "-") + other;
	}

	std::string Name(int32_t index)
	{
		return "Waterfall " + N((long long)index + 1);
	}

	void Refresh()
	{
		OpenLevelFile *const open = LevelObjects_OpenForEdit();

		if (!open || !open->Level())
		{
			falls.clear();
			lastRead = host::WaterfallRead();
			lastReadResult = host::WaterfallResult::NothingOpen;
			readOn = LevelIdentity();
			current = -1;
			return;
		}

		if (SameLevel(readOn, open->Identity()) && readChanges == open->Changes())
		{
			return;
		}

		// another level, or a level swapped by any edit but this file's own: the number would name another waterfall, so none is current
		if (!ownWrite && !SameLevel(readOn, open->Identity()))
		{
			current = -1;
			undoReady = false;
		}

		lastRead = host::WaterfallRead();
		lastReadResult = host::Waterfalls_Read(open, &lastRead);
		falls = lastRead.falls;
		readOn = open->Identity();
		readChanges = open->Changes();

		if (current >= (int32_t)falls.size())
		{
			current = -1;
		}
	}

	// THE WATERFALL AS AVPX TAKES IT (the reader, 11-29): the lip cut to the level's box on its own axis and the heights to the box's y. *leftOut when AvPx leaves it out
	// at the box (its lip's place outside the box on the other axis, or nothing left after the cut); then, and when the game holds no box yet, it is returned as it is.
	// *cut when it was cut
	host::Waterfall Trimmed(host::Waterfall const &f, bool *cut = nullptr, bool *leftOut = nullptr)
	{
		int32_t lo[3], hi[3];
		host::Waterfall t = f;

		if (cut)
		{
			*cut = false;
		}

		if (leftOut)
		{
			*leftOut = false;
		}

		if (!LevelView_LevelBox(lo, hi))
		{
			return f;
		}

		int const la = host::Fall_LipAxis(f), aa = host::Fall_AtAxis(f);

		t.lipFrom = f.lipFrom < lo[la] ? lo[la] : f.lipFrom;
		t.lipTo = f.lipTo > hi[la] ? hi[la] : f.lipTo;
		t.topY = f.topY < lo[1] ? lo[1] : f.topY;
		t.bottomY = f.bottomY > hi[1] ? hi[1] : f.bottomY;

		if (f.lipAt < lo[aa] || f.lipAt > hi[aa] || !(t.lipFrom < t.lipTo) || !(t.topY < t.bottomY))
		{
			if (leftOut)
			{
				*leftOut = true;
			}

			return f;
		}

		if (cut)
		{
			*cut = t.lipFrom != f.lipFrom || t.lipTo != f.lipTo || t.topY != f.topY || t.bottomY != f.bottomY;
		}

		return t;
	}

	// AvPx's module rule: the sheet touches a module, so AvPx draws it
	bool InAModule(host::Waterfall const &f)
	{
		return LevelView_AModuleHoldsSheet(f.along, f.lipFrom, f.lipTo, f.lipAt, f.topY, f.bottomY);
	}

	// Why AvPx would leave this waterfall out, as it is in the level (empty when it takes it)
	std::string LeftOutWords(host::Waterfall const &f)
	{
		bool leftOut = false;
		host::Waterfall const t = Trimmed(f, nullptr, &leftOut);

		if (leftOut)
		{
			return "outside the level's box";
		}

		int32_t lo[3], hi[3];

		return LevelView_LevelBox(lo, hi) && !InAModule(t) ? "in none of the level's modules" : std::string();
	}

	// The screen the waterfalls are made, picked, moved and edited on: Weather and Water (AvPx) (weather_screen.h), with every other AvPx weather and water thing
	bool OnItsScreen()
	{
		return host::WeatherScreen_Is(barScreen);
	}

	// Object Placement, its 3D view alone, and none of the modal states the gizmo hides in (gizmo_screen.cpp Usable)
	bool Usable()
	{
		return OnItsScreen() && !placementSplit && !ShapePickerScreen_IsOpen() && !PlacementFlyHoldsTheCopy() && !ThreeViewsOn() && !ADialogIsOpen() &&
			promptFor == kPromptNone && !AMenuIsOpen() && !popupBar.IsOpen() && zoomStage == 0 && !rotationPickWaiting && !moveRelWaiting && !setParentPicking &&
			!host::ClickMode_Waiting();   // nor while Set Parent's Pick or a click-mode's wait waits for its click (added 2026-12-12; gizmo_screen.cpp Usable)
	}

	bool SomethingElseIsCurrent()
	{
		return specialMode.haveCurrent || placedHierarchyCurrent >= 0 || host::Selection_Get().kind != host::SelectedKind::Nothing;
	}

	// The waterfall made the current one: nothing else is (the special object, the placed hierarchy, the selection, a water surface)
	void MakeCurrent(int32_t index)
	{
		current = index;
		specialMode.haveCurrent = false;
		placedHierarchyCurrent = -1;
		host::Selection_Clear();
		WaterGizmo_Forget();
		WaterTapGizmo_Forget();   // and no tap (water_tap_gizmo.h)
	}

	void GiveUp()
	{
		dragging = false;
	}

	bool WriteAll(std::vector<host::Waterfall> const &made, std::string const &what)
	{
		OpenLevelFile *const open = LevelObjects_OpenForEdit();
		std::string why;
		host::WaterfallResult const result = host::Waterfalls_Write(open, made, &why);

		if (result != host::WaterfallResult::Done)
		{
			Say(what + ": not done: " + host::WaterfallWords(result) + (why.empty() ? "" : " (" + why + ")"));
			return false;
		}

		LoadTheObjectListAgain();
		ownWrite = true;
		Refresh();
		ownWrite = false;
		return true;
	}

	std::string WhatWasDone(host::FallHandle h, host::Waterfall const &after)
	{
		switch (h)
		{
			case host::FallHandle::LipFrom:
			case host::FallHandle::LipTo: return "its lip now " + N(after.lipFrom) + " to " + N(after.lipTo) + " (" + N((long long)after.lipTo - after.lipFrom) + " long)";
			case host::FallHandle::Top: return "its lip's height now " + N(after.topY) + " (" + N((long long)after.bottomY - after.topY) + " high)";
			case host::FallHandle::Bottom: return "its foot's height now " + N(after.bottomY) + " (" + N((long long)after.bottomY - after.topY) + " high)";
			case host::FallHandle::Pours: return std::string("pouring the other way, to ") + (after.pours > 0 ? "+" : "-") + (after.along == 0 ? "z" : "x");
			default: return "moved to " + Words(after);
		}
	}

	bool WindowPixel(double const point[3], int32_t *x, int32_t *y, double *viewX, double *viewY)
	{
		int32_t world[3];
		double ahead = 0.0;

		for (int i = 0; i < 3; i++)
		{
			if (!(fabs(point[i]) < (double)host::kPickMostPlace))
			{
				return false;
			}

			if (!host::PickRay_Whole(point[i] + 0.5, &world[i]))
			{
				return false;
			}
		}

		if (!host::PickRay_Project(camera, world, viewX, viewY, &ahead) || !(ahead > 0.0) || *viewX < 0.0 || *viewY < 0.0 || *viewX >= (double)camera.viewWidth ||
			*viewY >= (double)camera.viewHeight)
		{
			return false;
		}

		int32_t wholeX = 0, wholeY = 0;

		if (!host::PickRay_Whole(*viewX, &wholeX) || !host::PickRay_Whole(*viewY, &wholeY))   // the one rule (Tao 1)
		{
			return false;
		}

		*x = host::TextScale_ToWindow(wholeX);
		*y = host::TextScale_ToWindow(wholeY);
		return true;
	}

	// A pixel the hit test gives this handle for, as "name x y" in the window's pixels; empty when none is found
	std::string GrabPoint(host::FallHandle wanted)
	{
		int const axis = host::Fall_ArrowAxis(wanted);
		std::vector<std::vector<double> > tries;
		double point[3];

		switch (wanted)
		{
			case host::FallHandle::Ball: tries.push_back({ frame.centre[0], frame.centre[1], frame.centre[2] }); break;
			case host::FallHandle::LipFrom: host::Fall_EndPoint(fall, 0, point); tries.push_back({ point[0], point[1], point[2] }); break;
			case host::FallHandle::LipTo: host::Fall_EndPoint(fall, 1, point); tries.push_back({ point[0], point[1], point[2] }); break;
			case host::FallHandle::Top: host::Fall_TopPoint(fall, point); tries.push_back({ point[0], point[1], point[2] }); break;
			case host::FallHandle::Bottom: host::Fall_BottomPoint(fall, point); tries.push_back({ point[0], point[1], point[2] }); break;
			case host::FallHandle::Pours: host::Fall_PoursTip(fall, point); tries.push_back({ point[0], point[1], point[2] }); break;
			default: break;
		}

		if (axis >= 0)
		{
			for (int k = 0; k < 24; k++)
			{
				double const along = 0.5 + 0.4 * (double)(k % 2 == 0 ? k / 2 : -(k + 1) / 2) / 24.0;

				tries.push_back({ frame.centre[0] + frame.axis[axis][0] * frame.length * along, frame.centre[1] + frame.axis[axis][1] * frame.length * along,
					frame.centre[2] + frame.axis[axis][2] * frame.length * along });
			}
		}

		for (std::vector<double> const &p : tries)
		{
			double const at[3] = { p[0], p[1], p[2] };
			int32_t wx = 0, wy = 0;
			double px = 0.0, py = 0.0;

			if (WindowPixel(at, &wx, &wy, &px, &py) && host::Fall_Hit(camera, frame, fall, floor(px), floor(py)) == wanted)
			{
				return std::string(host::Fall_HandleName(wanted)) + " " + N(wx) + " " + N(wy);
			}
		}

		return std::string();
	}

	// THE LEVEL'S OWN PICTURES for the window: every name of REBENVDT > BMPNAMES that AVPXFALL can hold (1 to 127 printable letters), once each (any capitals), in the
	// level's order (water_gizmo.cpp's LevelPictures). AvPx checks the name again at load.
	std::vector<std::string> LevelPictures(File_Chunk *level)
	{
		std::vector<std::string> names;
		std::set<std::string> seen;
		std::vector<Chunk *> lists;

		if (!level)
		{
			return names;
		}

		host::FindEnvironmentChildren(level, "BMPNAMES", &lists);

		for (Chunk *c : lists)
		{
			Chunk_With_BMPs *const list = dynamic_cast<Chunk_With_BMPs *>(c);

			if (!list)
			{
				continue;
			}

			for (LIF<BMP_Name> i(&list->bmps); !i.done(); i.next())
			{
				char const *const name = i().filename;
				host::Waterfall probe;

				probe.lipTo = 1;
				probe.bottomY = 1;
				probe.stockWater = 0;
				probe.texture = name ? std::string(name, strnlen(name, host::kWaterfallTextureBytes)) : std::string();

				std::string lower = probe.texture;

				for (char &ch : lower)
				{
					ch = (char)tolower((unsigned char)ch);
				}

				if (host::Waterfall_Usable(probe) && seen.insert(lower).second)
				{
					names.push_back(probe.texture);
				}
			}
		}

		return names;
	}

	// A number of metres typed (a comma taken as the decimal point, as this PC writes numbers), as millimetres from 0 to most: false when it is no such number. One
	// typed above 0 that rounds to 0 millimetres is refused, not taken as 0
	bool ReadMetres(std::string typed, int32_t most, int32_t *mm)
	{
		for (char &ch : typed)
		{
			ch = ch == ',' ? '.' : ch;
		}

		size_t a = 0, b = typed.size();

		while (a < b && isspace((unsigned char)typed[a]))
		{
			a++;
		}

		while (b > a && isspace((unsigned char)typed[b - 1]))
		{
			b--;
		}

		std::string const text = typed.substr(a, b - a);

		if (text.empty() || text.size() > 20)
		{
			return false;
		}

		char *end = nullptr;
		double const metres = strtod(text.c_str(), &end);

		// a number, not below 0 and not past the bound (judged before the multiplication, so nothing overflows; NaN fails every compare here)
		if (!end || *end != 0 || !(metres >= 0.0 && metres <= (double)most / 1000.0))
		{
			return false;
		}

		int32_t const made = (int32_t)floor(metres * 1000.0 + 0.5);

		if ((metres > 0.0 && made == 0) || made > most)
		{
			return false;
		}

		*mm = made;
		return true;
	}

	// A whole number typed, from 0 to most
	bool ReadWhole(std::string const &typed, int32_t most, int32_t *out)
	{
		size_t a = 0, b = typed.size();

		while (a < b && isspace((unsigned char)typed[a]))
		{
			a++;
		}

		while (b > a && isspace((unsigned char)typed[b - 1]))
		{
			b--;
		}

		if (b == a || b - a > 6)
		{
			return false;
		}

		long value = 0;

		for (size_t k = a; k < b; k++)
		{
			if (typed[k] < '0' || typed[k] > '9')
			{
				return false;
			}

			value = value * 10 + (typed[k] - '0');
		}

		if (value > most)
		{
			return false;
		}

		*out = (int32_t)value;
		return true;
	}

	// The window as it is opened again after a refusal: the rows picked and the words typed (have false: the waterfall's own)
	struct Typed
	{
		bool have = false;
		int32_t along = -1, pours = -1;   // pours: row 0 the + side, 1 the - side
		std::string repeat, scroll, solid;
		bool spray = true;
	};

	enum : size_t { kAlongAt = 4, kPoursAt = 6, kRepeatAt = 8, kScrollAt = 10, kSolidAt = 12, kSprayAt = 13, kWidgets = 17 };   // the window's parts, in order
	int32_t const kAnswerPickPicture = 4;   // the window's answer for Pick picture... (dialog_box.h's own are 1 to 3)
	void OpenPicturePick(int32_t index, std::function<void()> const &after);   // the waterfall's picture, by the pictures themselves (below)

	// THE WATERFALL'S OWN WINDOW (Object > Edit): its picture in words, with Pick picture..., the lip along x or z, the side it pours to (+ or - along the other axis:
	// the rows name the axis it has as the window opens; a lip turned in the same OK keeps the sign on its new other axis), the repeat (m), the scroll (m a second), how
	// solid (0 to 255), the spray. PICK PICTURE... opens the one grid, as Create's and Water Options' do (plan step 4, AvP-docs director/plan-texture-pickers-every-
	// texture-vasquez.md): a pick is written at once, as every pick from the grid is (one step of Ctrl+Z), and the window opens again with it and the rest as typed.
	// OK writes the rest (the game's loader checking it), with one step of Ctrl+Z; what AVPXFALL can't hold is refused in words and the window opens again as typed
	void OpenLook(int32_t index, Typed const &typed)
	{
		Refresh();

		OpenLevelFile *const open = LevelObjects_OpenForEdit();

		if (!open || index < 0 || index >= (int32_t)falls.size())
		{
			return;
		}

		host::Waterfall const before = falls[(size_t)index];
		host::DialogWidget picture, pick;

		picture.type = host::DialogWidgetType::Label;
		picture.text = PictureWords(before);   // its name is the level's (hostile text): PictureWords makes it safe
		picture.box = { 200, 12, 390, 18 };   // a long name has the whole line
		pick.type = host::DialogWidgetType::Button;
		pick.text = "Pick picture...";
		pick.answer = kAnswerPickPicture;
		pick.box = { 200, 38, 120, 22 };   // a row of its own, under the name

		host::DialogWidget along;

		along.type = host::DialogWidgetType::Combo;
		along.items = { "x", "z" };
		along.selected = typed.have && typed.along >= 0 && typed.along < 2 ? typed.along : before.along;
		along.text = along.items[(size_t)along.selected];
		along.box = { 200, 72, 80, 18 };

		host::DialogWidget pours;
		std::string const other = before.along == 0 ? "z" : "x";

		pours.type = host::DialogWidgetType::Combo;
		pours.items = { "+" + other, "-" + other };
		pours.selected = typed.have && typed.pours >= 0 && typed.pours < 2 ? typed.pours : (before.pours > 0 ? 0 : 1);
		pours.text = pours.items[(size_t)pours.selected];
		pours.box = { 200, 100, 80, 18 };

		auto label = [](char const *text, int32_t y)
		{
			host::DialogWidget w;

			w.type = host::DialogWidgetType::Label;
			w.text = text;
			w.box = { 12, y, 180, 18 };
			return w;
		};
		auto edit = [](std::string const &text, int32_t y)
		{
			host::DialogWidget w;

			w.type = host::DialogWidgetType::Edit;
			w.text = text;
			w.most = 20;
			w.box = { 200, y, 100, 18 };
			return w;
		};

		host::DialogWidget spray, sprayLabel, ok, cancel;

		// a tick box draws only its box and its X (dialogs.cpp): its words are a label beside it, as inteng's windows have them (the box was given the words, never
		// drawn, and drawn as a long empty frame: The order, 2026-12-01)
		spray.type = host::DialogWidgetType::Check;
		spray.checked = typed.have ? typed.spray : before.spray != 0;
		spray.box = { 12, 212, 12, 12 };
		sprayLabel.type = host::DialogWidgetType::Label;
		sprayLabel.text = "Spray at its foot";
		sprayLabel.box = { 28, 212, 230, 18 };
		ok.type = host::DialogWidgetType::Button;
		ok.text = "OK";
		ok.answer = host::kDialogOk;
		ok.box = { 150, 248, 100, 22 };
		cancel.type = host::DialogWidgetType::Button;
		cancel.text = "Cancel";
		cancel.answer = host::kDialogEscape;
		cancel.box = { 270, 248, 100, 22 };

		host::DialogFormSpec spec;

		spec.title = Name(index);
		spec.width = 600;
		spec.height = 288;
		spec.widgets = { label("Picture", 12), picture, pick, label("Lip along", 72), along, label("Pours to", 100), pours, label("Repeat every (m, 0: once)", 128),
			edit(typed.have ? typed.repeat : Metres(before.textureRepeat), 128), label("Scroll down (m a second)", 156), edit(typed.have ? typed.scroll : Metres(before.scroll), 156),
			label("Solid (0 clear, 255 solid)", 184), edit(typed.have ? typed.solid : N(before.alpha), 184), spray, sprayLabel, ok, cancel };

		host::Dialogs_Form(spec, [index, before](int32_t answer, std::vector<host::DialogWidget> const &widgets)
		{
			if (widgets.size() != kWidgets)
			{
				Say(Name(index) + ": not changed: its window came back with " + N((long long)widgets.size()) + " parts");
				return;
			}

			Typed got;

			got.have = true;
			got.along = widgets[kAlongAt].selected;
			got.pours = widgets[kPoursAt].selected;
			got.repeat = widgets[kRepeatAt].text;
			got.scroll = widgets[kScrollAt].text;
			got.solid = widgets[kSolidAt].text;
			got.spray = widgets[kSprayAt].checked;

			if (answer == kAnswerPickPicture)
			{
				OpenPicturePick(index, [index, got]()
				{
					OpenLook(index, got);   // the window again, the picture as it is now and the rest as typed
				});
				return;
			}

			if (answer != host::kDialogOk)
			{
				Say(Name(index) + ": not changed");
				return;
			}

			Refresh();

			if (index >= (int32_t)falls.size() || !Same(falls[(size_t)index], before))
			{
				Say(Name(index) + ": not changed: the level's waterfalls changed while its window was open");
				return;
			}

			int32_t repeat = 0, scroll = 0, solid = 0;
			bool const repeatOk = ReadMetres(got.repeat, host::kWaterfallMostPlace, &repeat) && (repeat == 0 || repeat >= host::kWaterfallShortestRepeat);

			if (got.along < 0 || got.along > 1 || got.pours < 0 || got.pours > 1 || !repeatOk || !ReadMetres(got.scroll, host::kWaterfallMostScroll, &scroll) ||
				!ReadWhole(got.solid, 255, &solid))
			{
				Say(Name(index) + ": not changed: the repeat is 0 (once) or 0.064 to 16777.216 m, the scroll 0 to 100 m a second, solid a whole 0 to 255");
				OpenLook(index, got);
				return;
			}

			host::Waterfall made = before;

			if (got.along != before.along && !host::Fall_AlongSwapped(before, &made))
			{
				Say(Name(index) + ": not changed: its lip can't be turned there");
				return;
			}

			made.pours = got.pours == 0 ? 1 : -1;
			made.textureRepeat = repeat;
			made.scroll = scroll;
			made.alpha = solid;
			made.spray = got.spray ? 1 : 0;

			bool leftOut = false;

			made = Trimmed(made, nullptr, &leftOut);

			if (leftOut || !InAModule(made))
			{
				Say(Name(index) + ": not changed: turned, it would be " + (leftOut ? "outside the level's box" : "in none of the level's modules") + ", and AvPx would leave it out");
				return;
			}

			if (Same(made, before))
			{
				Say(Name(index) + ": not changed (" + Look(made) + ")");
				return;
			}

			std::vector<host::Waterfall> all = falls;

			all[(size_t)index] = made;

			if (WriteAll(all, Name(index)))
			{
				undoReady = true;
				undoIndex = index;
				undoBefore = before;
				undoAfter = made;
				last = "look";
				Say(Name(index) + ": " + Look(made) + (made.along != before.along ? ", " + Words(made) : std::string()) + " (Ctrl+Z takes it back)");
			}
		});
	}

	// The grid's answer for waterfall index (OpenPicturePick, below): row is its choice, AvPx's stock pictures first and then the level's own names; -1 for Esc. A
	// pick is written as the old window's OK wrote it, with one step of Ctrl+Z back to the picture before
	bool TakePicture(int32_t index, host::Waterfall const &before, int32_t row, WaterPictureChoice const &choice)
	{
		if (row < 0)
		{
			Say(Name(index) + ": kept " + PictureWords(before) + " (Water Options (AvPx) picks another)");
			return false;
		}

		Refresh();

		if (index >= (int32_t)falls.size() || !Same(falls[(size_t)index], before))
		{
			Say(Name(index) + ": its picture not changed: the level's waterfalls changed while the pictures were shown");
			return false;
		}

		host::Waterfall made = before;
		bool kept = false;   // a picture of the game's added to the level's list: the grid's texture is the level's now

		if (choice.picture.group == model::GamePictureGroup::Water && choice.picture.stock >= 1 && choice.picture.stock <= kStockRows)
		{
			made.stockWater = choice.picture.stock;
			made.texture.clear();
		}
		else if (choice.picture.group == model::GamePictureGroup::ThisLevel)
		{
			made.stockWater = 0;
			made.texture = choice.picture.name;
		}
		else if (choice.picture.group == model::GamePictureGroup::Game)
		{
			// ONE OF THE GAME'S PICTURES, not in the level's list yet: added to it first (texture_add.h), as AvPx's rule asks, then taken (the owner, 2026-12-01:
			// "Every texture picker on open inteng should show every texture we have availible")
			std::string why;
			host::TextureAddResult const added = host::TextureAdd_GamePicture(LevelObjects_OpenForEdit(), choice.picture.name, choice.width, choice.height,
				choice.texture, &why);

			if (added != host::TextureAddResult::Added && added != host::TextureAddResult::InListAlready)
			{
				Say(Name(index) + ": kept " + PictureWords(before) + " (" + host::PanelPaint_SafeText(choice.picture.name) + " couldn't be added to the level's list: " + why + ")");
				return false;
			}

			kept = added == host::TextureAddResult::Added;
			ownWrite = true;   // the level was swapped by this pick's own add: the current one stays current
			Refresh();
			ownWrite = false;

			if (index >= (int32_t)falls.size() || !Same(falls[(size_t)index], before))
			{
				Say(Name(index) + ": its picture not changed: the level changed while the picture was added");
				return kept;
			}

			made.stockWater = 0;
			made.texture = choice.picture.name;
		}
		else
		{
			Say(Name(index) + ": kept " + PictureWords(before) + " (no picture was picked)");
			return false;
		}

		if (Same(made, before))
		{
			Say(Name(index) + ": kept " + PictureWords(before));
			return kept;
		}

		std::vector<host::Waterfall> all = falls;

		all[(size_t)index] = made;

		if (WriteAll(all, Name(index)))
		{
			undoReady = true;
			undoIndex = index;
			undoBefore = before;
			undoAfter = made;
			last = "picked";
			Say(Name(index) + ": " + PictureWords(made) + " (Ctrl+Z takes it back to " + PictureWords(before) + ")");
		}

		// a picture added to the level's list stays the level's, written or not, so the grid keeps it (this end gave back no answer at all until
		// 2026-12-04: the grid then kept or let go of a picture at random)
		return kept;
	}

	// THE PICTURE, RIGHT AFTER CREATE (the owner, 2026-11-30: "Be able to pick the texture for waterfall and water, when placing it down a small
	// window should popup to select texture"), and from Water Options (AvPx): THE PICTURES THEMSELVES (the owner, 2026-12-01: "I want to see the textures"),
	// AvPx's five stock pictures and then the level's own, in water_picture_grid.h's grid, the picture the waterfall has now framed. A click writes the pick
	// (TakePicture, above); Esc keeps the picture, and the waterfall stays where it was placed either way. after, when given, runs once the grid is done
	void OpenPicturePick(int32_t index, std::function<void()> const &after)
	{
		Refresh();

		OpenLevelFile *const open = LevelObjects_OpenForEdit();

		if (!open || index < 0 || index >= (int32_t)falls.size())
		{
			return;
		}

		host::Waterfall const before = falls[(size_t)index];
		std::vector<WaterPictureChoice> const choices = WaterPictureGrid_Choices(kStockWords, kStockRows, LevelPictures(open->Level()));
		int32_t picked = -1;

		// the picture it has now, framed: its stock number, or its texture's name among the level's own
		for (size_t k = 0; picked < 0 && k < choices.size(); k++)
		{
			model::GamePicture const &p = choices[k].picture;
			bool const same = before.stockWater ? (p.group == model::GamePictureGroup::Water && p.stock == before.stockWater) :
				(p.group == model::GamePictureGroup::ThisLevel && _stricmp(p.name.c_str(), before.texture.c_str()) == 0);

			picked = same ? (int32_t)k : -1;
		}

		// the answer's choice written const-first: Snyk Code skipped this whole file with "WaterPictureChoice const &choice" here (bisected 2026-12-01)
		WaterPictureGrid_Open(Name(index) + "'s picture", choices, picked, [index, before, after](int32_t row, const WaterPictureChoice &choice)
		{
			bool const kept = TakePicture(index, before, row, choice);

			if (after)
			{
				after();
			}

			return kept;
		});
	}

	// The waterfall a click at (x, y) makes current: the nearest within kFallPickPixels of its cross (outline false), or within kFallEdgePickPixels of its outline
	bool PickFall(int32_t x, int32_t y, bool outline)
	{
		int32_t best = -1;
		double bestPixels = (outline ? host::kFallEdgePickPixels : host::kFallPickPixels) + 1e-9;

		for (size_t i = 0; i < falls.size(); i++)
		{
			double px = 0.0, py = 0.0;
			host::Waterfall const drawnAs = Trimmed(falls[i]);
			double const pixels = outline ? host::Fall_OutlineDistance(camera, drawnAs, x, y) :
				(host::Fall_MiddlePixel(camera, drawnAs, &px, &py) ? sqrt((px - x) * (px - x) + (py - y) * (py - y)) : 1e30);

			if (pixels < bestPixels)
			{
				bestPixels = pixels;
				best = (int32_t)i;
			}
		}

		if (best < 0)
		{
			return false;
		}

		MakeCurrent(best);
		Say(Name(best) + " selected (" + Words(falls[(size_t)best]) + "): drag its lip ends, heights and arrows; press its white square to pour the other way; AvPx only");
		return true;
	}

	// Usable as AvPx takes it: inside the level's box (cut to it), and touching a module. *made is it as cut; *cut when the cut changed it
	bool Placeable(host::Waterfall const &f, host::Waterfall *made, bool *cut)
	{
		bool leftOut = false;
		host::Waterfall const t = Trimmed(f, cut, &leftOut);

		if (!host::Waterfall_Usable(t) || leftOut || !InAModule(t))
		{
			return false;
		}

		*made = t;
		return true;
	}
}

void WaterfallGizmo_Forget()
{
	GiveUp();
	current = -1;
}

void WaterfallGizmo_Create()
{
	Refresh();

	if (!OnItsScreen() || !haveCamera)
	{
		Say(std::string(kWhat) + ": open a level first");
		return;
	}

	if (falls.size() >= host::kWaterfallMost)
	{
		Say(std::string(kWhat) + ": not made: " + host::WaterfallWords(host::WaterfallResult::TooMany));
		return;
	}

	// 6 m ahead along the view's middle line, laid flat; the lip across the view on the nearer world axis, pouring toward the camera; 4 m high, its middle at the
	// eye, so its lip, foot and both ends are well inside the view (the first proof's, 4 m ahead and all below the eye, had its foot under the view's last pixels)
	host::PickRay ray;
	double ahead[2] = { 0.0, 0.0 };

	if (host::PickRay_FromClick(camera, camera.viewWidth / 2, camera.viewHeight / 2, &ray) == host::PickRayMade::Made)
	{
		double const flat = sqrt((double)ray.direction[0] * ray.direction[0] + (double)ray.direction[2] * ray.direction[2]);

		if (flat > 655.36)
		{
			ahead[0] = (double)ray.direction[0] / flat;
			ahead[1] = (double)ray.direction[2] / flat;
		}
	}

	double const middle[3] = { (double)camera.place[0] + ahead[0] * 6000.0, (double)camera.place[1], (double)camera.place[2] + ahead[1] * 6000.0 };
	bool const lookingAlongX = fabs(ahead[0]) > fabs(ahead[1]);
	host::Waterfall made;

	made.along = lookingAlongX ? 1 : 0;   // looking along x, the lip runs along z
	made.lipAt = host::Fall_Step(lookingAlongX ? middle[0] : middle[2]);

	int32_t const lipMiddle = host::Fall_Step(lookingAlongX ? middle[2] : middle[0]);

	made.lipFrom = lipMiddle - 2000;
	made.lipTo = lipMiddle + 2000;
	made.pours = (lookingAlongX ? ahead[0] : ahead[1]) > 0.0 ? -1 : 1;   // back toward the camera
	made.topY = host::Fall_Step(middle[1] - 2000.0);                     // 2 m above the eye (y is down) to 2 m below it
	made.bottomY = made.topY + 4000;
	// the look the owner picked (11-29: a curtain with spray at its foot): AvPx's stock picture 1, the fall's own stream, every 4 m, running down at
	// 2 m a second, three quarters solid; Object > Edit picks another
	made.scroll = 2000;
	made.alpha = 192;
	made.spray = 1;
	made.textureRepeat = 4000;
	made.stockWater = 1;
	made.texture.clear();

	host::Waterfall inside;
	bool cut = false;

	if (!Placeable(made, &inside, &cut))
	{
		Say(std::string(kWhat) + ": not made: ahead of the view it would be " + (LeftOutWords(made).empty() ? std::string("no waterfall AvPx reads") : LeftOutWords(made)) +
			" (face into the level and try again)");
		return;
	}

	std::vector<host::Waterfall> all = falls;

	all.push_back(inside);

	if (!WriteAll(all, kWhat))
	{
		return;
	}

	MakeCurrent((int32_t)all.size() - 1);
	undoReady = false;
	last = "made";
	Say(Name(current) + " made ahead of the view (" + Words(inside) + "; " + Look(inside) + ") and selected: drag its lip ends, its lip and foot heights, its arrows; press "
		"its white square to pour the other way; Object > Edit for its look; Object > Delete takes it away. AvPx only: Steam's AvP ignores it");
	OpenPicturePick(current, nullptr);   // and its picture, picked at once by seeing the pictures (the owner, 2026-11-30 and 2026-12-01)
}

bool WaterfallGizmo_PickPicture(std::function<void()> const &after)
{
	Refresh();

	if (!OnItsScreen() || current < 0 || current >= (int32_t)falls.size() || SomethingElseIsCurrent())
	{
		return false;
	}

	GiveUp();
	OpenPicturePick(current, after);
	return true;
}

std::string WaterfallGizmo_CurrentWords()
{
	Refresh();

	if (!OnItsScreen() || current < 0 || current >= (int32_t)falls.size() || SomethingElseIsCurrent())
	{
		return std::string();
	}

	return Name(current) + ": " + PictureWords(falls[(size_t)current]);
}

bool WaterfallGizmo_Edit()
{
	Refresh();

	if (!OnItsScreen() || current < 0 || current >= (int32_t)falls.size() || SomethingElseIsCurrent())
	{
		return false;
	}

	GiveUp();
	OpenLook(current, Typed());
	return true;
}

bool WaterfallGizmo_Delete()
{
	Refresh();

	if (!OnItsScreen() || current < 0 || current >= (int32_t)falls.size() || SomethingElseIsCurrent())
	{
		return false;
	}

	GiveUp();

	int32_t const gone = current;
	std::vector<host::Waterfall> all = falls;

	all.erase(all.begin() + gone);

	if (WriteAll(all, "Delete " + Name(gone)))
	{
		current = -1;
		undoReady = false;
		last = "deleted";
		Say(Name(gone) + " taken away");
	}

	return true;
}

void WaterfallGizmo_AddOutlines(host::PickCamera const &view, std::vector<host::TrackLine> *lines)
{
	Refresh();

	for (size_t i = 0; i < falls.size(); i++)
	{
		bool const isCurrent = (int32_t)i == current;
		host::Waterfall const f = dragging && (int32_t)i == dragIndex ? now : Trimmed(falls[i]);

		host::Fall_Outline(view, f, isCurrent ? host::kFallColourCurrent : host::kFallColour, lines);
	}
}

void WaterfallGizmo_Frame(int32_t viewWidth, int32_t viewHeight)
{
	frameWidth = viewWidth;
	frameHeight = viewHeight;
	frameCalled = true;
	shown = false;
	Refresh();

	// a level read with a waterfall past its box: trimmed IN THE RECORD, as AvPx cuts it, once for each read, on every screen; a Save then keeps it
	OpenLevelFile *const level = LevelObjects_OpenForEdit();

	// AvPx=0 (avpx_switch.h): nothing is trimmed, so a save keeps the level's AVPXDATA byte for byte (AvPx cuts the waterfall itself as it loads)
	if (host::AvPx_Shown() && !dragging && level && level->Level() && !SameLevel(trimmedOn, level->Identity()) && !falls.empty())
	{
		int32_t lo[3], hi[3];

		if (LevelView_LevelBox(lo, hi))
		{
			trimmedOn = level->Identity();

			std::vector<host::Waterfall> all = falls;
			std::string which;

			for (size_t i = 0; i < all.size(); i++)
			{
				bool cut = false;

				all[i] = Trimmed(all[i], &cut);
				which += cut ? (which.empty() ? "" : ", ") + N((long long)i + 1) : std::string();
			}

			if (!which.empty() && WriteAll(all, "Trimming the waterfalls to the level's edge"))
			{
				trimmedOn = level->Identity();
				last = "trimmed";
				Say("Waterfall " + which + " trimmed to the level's edge, as AvPx takes it: Save keeps it");
			}
		}
	}

	if (!OnItsScreen() || !host::AvPx_Shown())   // AvPx=0: no gizmo anywhere (avpx_switch.h)
	{
		GiveUp();
		haveCamera = false;
		hover = host::FallHandle::None;
		return;
	}

	Refresh();
	haveCamera = PickGame_Camera(viewWidth, viewHeight, &camera);

	if (current >= 0 && SomethingElseIsCurrent())
	{
		GiveUp();
		current = -1;
	}

	if (!Usable() || !haveCamera || current < 0 || current >= (int32_t)falls.size())
	{
		if (!Usable())
		{
			GiveUp();
		}

		hover = host::FallHandle::None;
		return;
	}

	fall = dragging ? now : Trimmed(falls[(size_t)current]);

	double middle[3];

	if (!host::Fall_Anchor(camera, fall, middle))
	{
		host::Fall_Middle(fall, middle);
	}

	int32_t place[3] = { 0, 0, 0 };
	bool const placed = host::PickRay_Whole(middle[0] + 0.5, &place[0]) && host::PickRay_Whole(middle[1] + 0.5, &place[1]) && host::PickRay_Whole(middle[2] + 0.5, &place[2]);   // the one rule (Tao 1)

	shown = placed && host::Gizmo_Frame(camera, place, nullptr, false, &frame);

	if (!shown)
	{
		hover = host::FallHandle::None;
		return;
	}

	hover = dragging ? handle : (pointerX >= 0 ? host::Fall_Hit(camera, frame, fall, pointerX, pointerY) : host::FallHandle::None);

	std::vector<host::TrackLine> lines;

	host::Fall_Lines(camera, frame, fall, hover, &lines);
	host::WorldOverlay_Extra(lines);
	sent = lines;
}

void WaterfallGizmo_AfterEyes()
{
	// the frame's camera is in now: The gizmo and the water's have just been made again from it, and with nothing of their own current they sent no lines (or
	// none of this one's), so this one is made again after them, from the same camera
	if (frameCalled)
	{
		WaterfallGizmo_Frame(frameWidth, frameHeight);
	}
}

bool WaterfallGizmo_Press(int32_t x, int32_t y)
{
	if (!OnItsScreen() || !Usable() || !haveCamera || dragging)
	{
		return false;
	}

	if (shown)
	{
		host::FallHandle const hit = host::Fall_Hit(camera, frame, fall, x, y);

		if (hit == host::FallHandle::Pours)
		{
			// a press turns it, written at once (no drag)
			host::Waterfall turned;
			Refresh();

			if (current < 0 || current >= (int32_t)falls.size() || !host::Fall_Turned(falls[(size_t)current], &turned))
			{
				return true;
			}

			host::Waterfall const before = falls[(size_t)current];
			std::vector<host::Waterfall> all = falls;

			all[(size_t)current] = turned;

			if (WriteAll(all, Name(current)))
			{
				undoReady = true;
				undoIndex = current;
				undoBefore = before;
				undoAfter = turned;
				last = host::Fall_HandleName(hit);
				Say(Name(current) + ": " + WhatWasDone(hit, turned) + " (Ctrl+Z takes it back)");
			}

			return true;
		}

		if (hit != host::FallHandle::None)
		{
			int const axis = host::Fall_ArrowAxis(hit);
			host::GizmoFrame along = frame;
			bool started = false;

			if (hit == host::FallHandle::Ball)
			{
				started = host::Fall_OnPlane(camera, frame.centre[1], x, y, startPlane);   // across the flat plane at the gizmo's height

				// A plane through the eye (Create puts the sheet's middle at the eye's height) meets no line from it: the ball is grabbed at its own middle then, so it
				// can still be dragged over a floor (the foot goes onto it: Fall_SnapToFloor); away from a floor such a plane still moves it nowhere
				if (!started)
				{
					for (int i = 0; i < 3; i++)
					{
						startPlane[i] = frame.centre[i];
					}

					started = true;
				}
			}
			else
			{
				int on = axis;

				if (hit == host::FallHandle::LipFrom || hit == host::FallHandle::LipTo)
				{
					host::Fall_EndPoint(fall, hit == host::FallHandle::LipTo ? 1 : 0, along.centre);   // an end is dragged along the lip through itself
					on = host::Fall_LipAxis(fall);
				}
				else if (hit == host::FallHandle::Top || hit == host::FallHandle::Bottom)
				{
					if (hit == host::FallHandle::Top)
					{
						host::Fall_TopPoint(fall, along.centre);
					}
					else
					{
						host::Fall_BottomPoint(fall, along.centre);
					}

					on = 1;   // a height is dragged up and down through itself
				}

				started = on >= 0 && host::Gizmo_AlongAxis(camera, along, on, x, y, &startAlong);
			}

			if (!started)
			{
				return false;   // the mouse's line meets that axis or plane at no usable place: the press goes on as a pick
			}

			handle = hit;
			dragCamera = camera;
			dragFrame = along;
			start = now = fall;
			dragIndex = current;
			dragging = true;
			Say(Name(dragIndex) + ": dragging its " + host::Fall_HandleName(handle) + " (let go to keep it, Esc puts it back, Shift snaps to 100)");
			return true;
		}
	}

	return PickFall(x, y, false);
}

bool WaterfallGizmo_PressOutline(int32_t x, int32_t y)
{
	// AFTER the gizmos (the water's rule, the MUST on b4cdb20f): a handle of what is selected always wins over a waterfall's line that passes within reach of it
	if (!OnItsScreen() || !Usable() || !haveCamera || dragging)
	{
		return false;
	}

	return PickFall(x, y, true);
}

bool WaterfallGizmo_Pointer(int32_t x, int32_t y, bool shift)
{
	pointerX = x;
	pointerY = y;

	if (!dragging)
	{
		return false;
	}

	int const axis = host::Fall_ArrowAxis(handle);
	host::Waterfall made;
	bool usable = false;
	std::string snapWords;   // the centre ball's words when it put the foot on a floor

	if (handle == host::FallHandle::Ball)
	{
		// THE CENTRE BALL OVER THE LEVEL (the owner, 2026-12-01: "the middle waterfall diamond should work like the water but instead of fixed 1m from floor it
		// should take the bottom diamond/lenght of the waterfall"; waterfall_sheet_gizmo.h Fall_SnapToFloor): over a module's floor the fall's FOOT goes onto the
		// point under the mouse and its lip its own height above, and its middle follows that spot (the grab's offset kept); over anything else it moves flat
		// at its heights, following the mouse on the plane at the sheet's middle, as before
		host::PickReport const under = PickGame_AtClick(x, y, frameWidth, frameHeight);
		int32_t lo[3] = { 0, 0, 0 }, hi[3] = { 0, 0, 0 };
		bool const haveBox = LevelView_LevelBox(lo, hi);
		double const eye[3] = { (double)dragCamera.place[0], (double)dragCamera.place[1], (double)dragCamera.place[2] };
		int32_t top = start.topY, bottom = start.bottomY;
		bool heldInLevel = false;
		bool const snapped = under.hasHit && host::Fall_SnapToFloor(under.found == host::PickFound::Module, under.hitPoint, under.hitNormal, eye, haveBox, lo[1],
			hi[1], start.topY, start.bottomY, &top, &bottom, &heldInLevel);
		double point[3] = { (double)under.hitPoint[0], (double)under.hitPoint[1], (double)under.hitPoint[2] };

		if (!snapped && !host::Fall_OnPlane(dragCamera, dragFrame.centre[1], x, y, point))
		{
			return true;
		}

		host::Waterfall across;

		usable = host::Fall_Moved(start, 0, host::Fall_Step(point[0] - startPlane[0]), shift, &across) &&
			host::Fall_Moved(across, 2, host::Fall_Step(point[2] - startPlane[2]), shift, &made);

		if (usable && snapped)
		{
			made.topY = top;
			made.bottomY = bottom;
			snapWords = ", its foot on the floor at height " + std::to_string((long long)bottom) + (heldInLevel ? " (held inside the level)" : "");
		}
	}
	else
	{
		bool const isEnd = handle == host::FallHandle::LipFrom || handle == host::FallHandle::LipTo;
		bool const isHeight = handle == host::FallHandle::Top || handle == host::FallHandle::Bottom;
		int const on = isEnd ? host::Fall_LipAxis(start) : (isHeight ? 1 : axis);
		double along = 0.0;

		if (on < 0 || !host::Gizmo_AlongAxis(dragCamera, dragFrame, on, x, y, &along))
		{
			return true;
		}

		int32_t const by = host::Fall_Step(along - startAlong);

		usable = isEnd ? host::Fall_EndMoved(start, handle == host::FallHandle::LipTo ? 1 : 0, by, shift, &made) :
			(isHeight ? host::Fall_HeightMoved(start, handle == host::FallHandle::Top, by, shift, &made) : host::Fall_Moved(start, axis, by, shift, &made));
	}

	std::string stop;

	if (usable)
	{
		host::Waterfall inside;
		bool cut = false;
		bool const whole = handle == host::FallHandle::Ball || axis >= 0;

		if (!Placeable(made, &inside, &cut))
		{
			stop = ", stopped: there AvPx would leave it out (" + (LeftOutWords(made).empty() ? std::string("no waterfall") : LeftOutWords(made)) + ")";
		}
		else if (cut && whole)
		{
			stop = ", stopped at the level's edge";   // a whole move that would cross it stays where it last was inside (its size kept)
		}
		else
		{
			now = inside;
			stop = cut ? ", stopped at the level's edge" : "";
		}
	}

	Say(Name(dragIndex) + ": " + WhatWasDone(handle, now) + (stop.empty() ? snapWords : std::string()) + stop + " (let go to keep it, Esc puts it back)");
	return true;
}

bool WaterfallGizmo_Release()
{
	if (!dragging)
	{
		return false;
	}

	dragging = false;

	if (Same(start, now))
	{
		Say(Name(dragIndex) + ": not changed");
		return true;
	}

	Refresh();

	if (dragIndex < 0 || dragIndex >= (int32_t)falls.size() || !Same(Trimmed(falls[(size_t)dragIndex]), start))
	{
		Say(Name(dragIndex) + ": not written: the level's waterfalls changed during the drag");
		return true;
	}

	std::vector<host::Waterfall> all = falls;

	all[(size_t)dragIndex] = now;

	if (WriteAll(all, Name(dragIndex)))
	{
		undoReady = true;
		undoIndex = dragIndex;
		undoBefore = start;
		undoAfter = now;
		last = host::Fall_HandleName(handle);
		Say(Name(dragIndex) + ": " + WhatWasDone(handle, now) + " (Ctrl+Z takes it back)");
	}

	return true;
}

void WaterfallGizmo_ButtonUp()
{
	if (dragging)
	{
		WaterfallGizmo_Release();
	}
}

bool WaterfallGizmo_Key(unsigned key, bool shift, bool ctrl)
{
	(void)shift;

	if (key == kKeyEscape && dragging)
	{
		GiveUp();
		Say(Name(dragIndex) + ": the drag was given up; the waterfall is where it was");
		return true;
	}

	if (key == 'Z' && ctrl && undoReady && shown && !dragging && current == undoIndex)
	{
		Refresh();

		if (undoIndex < 0 || undoIndex >= (int32_t)falls.size() || !Same(falls[(size_t)undoIndex], undoAfter))
		{
			undoReady = false;
			Say(Name(undoIndex) + ": the last edit was not taken back: the waterfall has changed since");
			return true;
		}

		std::vector<host::Waterfall> all = falls;

		all[(size_t)undoIndex] = undoBefore;

		if (WriteAll(all, Name(undoIndex) + ": taking the last edit back"))
		{
			undoReady = false;
			last = "undone";
			Say(Name(undoIndex) + ": the last edit taken back (" + Words(undoBefore) + ")");
		}

		return true;
	}

	return false;
}

void WaterfallGizmo_StateLine()
{
	Refresh();

	// waterfall: how many and each one's numbers as the level holds them ("1 | along from to at top bottom pours scroll alpha spray repeat stock[ texture]"), why AvPx
	// would leave one out, then the words of the read (each record kept as it is)
	auto const numbers = [](host::Waterfall const &f)
	{
		return N(f.along) + " " + N(f.lipFrom) + " " + N(f.lipTo) + " " + N(f.lipAt) + " " + N(f.topY) + " " + N(f.bottomY) + " " + N(f.pours) + " " + N(f.scroll) + " " +
			N(f.alpha) + " " + N(f.spray) + " " + N(f.textureRepeat) + " " + N(f.stockWater) + (f.texture.empty() ? "" : " " + host::PanelPaint_SafeText(f.texture));
	};
	std::string read = N((long long)falls.size());

	for (host::Waterfall const &f : falls)
	{
		std::string const out = LeftOutWords(f);

		read += " | " + numbers(f) + (out.empty() ? "" : " (AvPx leaves it out: " + out + ")");
	}

	if (lastReadResult != host::WaterfallResult::Done && lastReadResult != host::WaterfallResult::NothingOpen)
	{
		read += " (" + std::string(host::WaterfallWords(lastReadResult)) + (lastRead.damage.empty() ? "" : ": " + lastRead.damage) + ")";
	}

	for (std::string const &kept : lastRead.kept)
	{
		read += "; " + kept;
	}

	StateLine_Add("waterfall", read);
	StateLine_Add("waterfallcurrent", current >= 0 && current < (int32_t)falls.size() ? N((long long)current + 1) + ": " + numbers(falls[(size_t)current]) : std::string());
	StateLine_Add("waterfallgizmo", !shown ? "off" : (dragging ? std::string("dragging ") + host::Fall_HandleName(handle) : std::string(host::Fall_HandleName(hover))));
	StateLine_Add("waterfalllast", last);
	StateLine_Add("waterfalldrawn", !shown ? "off" : (!sent.empty() && host::WorldOverlay_ExtraIs(sent) ? "yes" : "no"));

	// the current one's handles ("lip from x y" ..., window pixels), and each OTHER waterfall's cross and outline, where a click makes it current: "fallpick <n> x y",
	// "falledge <n> x y" and the points 1 and 5 pixels off the outline, across it ("falledge1 <n>", "falledge5 <n>": the 2 px band, one inside and one past)
	std::string points;

	if (shown && !dragging)
	{
		host::FallHandle const handles[10] = { host::FallHandle::Ball, host::FallHandle::MoveX, host::FallHandle::MoveY, host::FallHandle::MoveZ, host::FallHandle::LipFrom,
			host::FallHandle::LipTo, host::FallHandle::Top, host::FallHandle::Bottom, host::FallHandle::Pours, host::FallHandle::None };

		for (host::FallHandle const h : handles)
		{
			std::string const one = h == host::FallHandle::None ? std::string() : GrabPoint(h);

			if (!one.empty())
			{
				points += (points.empty() ? "" : "|") + one;
			}
		}
	}

	if (haveCamera && OnItsScreen() && !dragging)
	{
		for (size_t i = 0; i < falls.size(); i++)
		{
			if ((int32_t)i == current)
			{
				continue;
			}

			host::Waterfall const drawnAs = Trimmed(falls[i]);
			double middle[3], px = 0.0, py = 0.0, ex = 0.0, ey = 0.0, dx = 1.0, dy = 0.0;
			int32_t wx = 0, wy = 0;

			if (host::Fall_OutlinePixel(camera, drawnAs, &ex, &ey, &dx, &dy))
			{
				char const *const names[3] = { "falledge ", "falledge1 ", "falledge5 " };
				double const off[3] = { 0.0, 1.0, 5.0 };

				for (int k = 0; k < 3; k++)
				{
					int32_t ox = 0, oy = 0;

					if (!host::PickRay_Whole(ex - dy * off[k] + 0.5, &ox) || !host::PickRay_Whole(ey + dx * off[k] + 0.5, &oy))   // the one rule (Tao 1)
					{
						continue;
					}

					points += (points.empty() ? "" : "|") + std::string(names[k]) + N((long long)i + 1) + " " + N(host::TextScale_ToWindow(ox)) + " " + N(host::TextScale_ToWindow(oy));
				}
			}

			host::Fall_Middle(drawnAs, middle);

			if (WindowPixel(middle, &wx, &wy, &px, &py))
			{
				points += (points.empty() ? "" : "|") + std::string("fallpick ") + N((long long)i + 1) + " " + N(wx) + " " + N(wy);
			}
		}
	}

	StateLine_Add("waterfallpoints", points);
}
