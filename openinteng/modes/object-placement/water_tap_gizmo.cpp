// See water_tap_gizmo.h. Written 2026-12-27 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".

#define NOMINMAX   // the game's water_taps.h uses std::min and std::max, which windows.h's macros break
#include <windows.h>

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include <string>
#include <vector>

#include "avpx_switch.h"        // AvPx=0: no tap anywhere
#include "avpx_water_taps.h"    // the record: WaterTaps_Read, WaterTaps_Write
#include "click_mode.h"
#include "dialogs.h"            // Dialogs_Form: a tap's own window
#include "editor_shared.h"
#include "inteng_menus.h"       // kIntengScreens: which screen is shown
#include "level_file.h"
#include "level_objects.h"
#include "level_view.h"         // LevelView_LevelBox: the level's box, as the waterfall works it out
#include "menu_bar.h"
#include "pick_game.h"
#include "pick_ray.h"
#include "selection.h"
#include "shape_picker_screen.h"
#include "special_mode.h"
#include "tap_places.h"          // where a new tap may stand, so the game takes its water
#include "state_line.h"
#include "track_view.h"         // TrackLine
#include "water_taps.h"          // AvPxWaterTaps::FromTap (the game's own, pure): the box refusal
#include "weather_screen.h"      // WeatherScreen_Is: the screen the taps live on
#include "water_gizmo.h"        // WaterGizmo_Forget: a tap made current, no water surface is
#include "water_tap_gizmo.h"
#include "waterfall_gizmo.h"    // WaterfallGizmo_Forget: nor a waterfall

namespace
{
	using WaterTapRecord::Tap;

	// THE LEVEL'S TAPS as last read, and the level they were read from, told by its IDENTITY (level_file.h: the open and its swaps), never by the file's address: read
	// again when the level moved (another open, or a swap of this one) or its bytes changed (Changes())
	host::WaterTapsRead lastRead;
	LevelIdentity readFor;
	unsigned readChanges = ~0u;

	int32_t current = 0;   // the current tap's ID, 0 for none (an ID is the tap's name in the level: it holds through the level's own rewrites)

	bool haveCamera = false;
	host::PickCamera camera = {};
	int32_t frameWidth = 0, frameHeight = 0;

	// the colours: a tap's own light blue, the current one brighter (ours)
	uint32_t const kColour = 0xFF3080FFu;
	uint32_t const kColourCurrent = 0xFFB0F0FFu;

	int32_t const kCrossPixels = 8;      // a press this near a tap's cross takes it
	double const kOutlinePixels = 2.0;   // a press this near a tap's outline takes it
	int const kCircleSegments = 32;
	double const kArrowLength = 1000.0;    // the source's arrow, in the game's millimetres
	double const kCrossHalf = 150.0;       // a tap's cross, each way from its middle

	void Say(std::string const &text)
	{
		statusWords = text.c_str();   // the status line copies the words (status_words.h)
	}

	// the screen the taps live on (weather_screen.h): the taps are drawn, picked, made, edited and deleted here and nowhere else
	bool OnWeather()
	{
		return host::WeatherScreen_Is(barScreen);
	}

	bool SomethingElseIsCurrent()
	{
		return specialMode.haveCurrent || placedHierarchyCurrent >= 0 || host::Selection_Get().kind != host::SelectedKind::Nothing;
	}

	double Scale()
	{
		return local_scale > 0.0 ? local_scale : 1.0;
	}

	void Refresh()
	{
		OpenLevelFile *const open = LevelObjects_OpenForEdit();

		if (!open || !open->Level())
		{
			lastRead = host::WaterTapsRead();
			readFor = LevelIdentity();
			current = 0;
			return;
		}

		LevelIdentity const now = open->Identity();

		if (!LevelMoved(readFor, now) && readChanges == open->Changes())
		{
			return;
		}

		if (!SameOpen(readFor, now))
		{
			current = 0;   // another open of a level (or the first): its IDs name other taps
		}

		lastRead = host::WaterTapsRead();

		if (host::WaterTaps_Read(open, &lastRead) != host::WaterTapsResult::Done)
		{
			lastRead = host::WaterTapsRead();
		}

		readFor = now;
		readChanges = open->Changes();

		bool found = false;

		for (Tap const &tap : lastRead.taps)
		{
			found = found || tap.id == current;
		}

		if (!found)
		{
			current = 0;
		}
	}

	Tap const *Find(int32_t id)
	{
		for (Tap const &tap : lastRead.taps)
		{
			if (tap.id == id)
			{
				return &tap;
			}
		}

		return nullptr;
	}

	std::string Kind(Tap const &tap)
	{
		return tap.kind == WaterTapRecord::kDrain ? "drain" : "source";
	}

	std::string Name(Tap const &tap)
	{
		return std::string("Water ") + Kind(tap) + " " + std::to_string(tap.id);
	}

	// the tap now current: nothing else is (the special object, the placed hierarchy, the selection, a water surface, a waterfall)
	void MakeCurrent(int32_t id)
	{
		current = id;
		specialMode.haveCurrent = false;
		placedHierarchyCurrent = -1;
		host::Selection_Clear();
		WaterGizmo_Forget();
		WaterfallGizmo_Forget();
	}

	// a vector turned by a quaternion x y z w (1 long): v + 2w(q x v) + 2 q x (q x v)
	void Turned(double const q[4], double const v[3], double out[3])
	{
		double const x = q[0], y = q[1], z = q[2], w = q[3];
		double const t[3] = { 2.0 * (y * v[2] - z * v[1]), 2.0 * (z * v[0] - x * v[2]), 2.0 * (x * v[1] - y * v[0]) };

		out[0] = v[0] + w * t[0] + (y * t[2] - z * t[1]);
		out[1] = v[1] + w * t[1] + (z * t[0] - x * t[2]);
		out[2] = v[2] + w * t[2] + (x * t[1] - y * t[0]);
	}

	void MiddleOf(Tap const &tap, double out[3])
	{
		for (int i = 0; i < 3; i++)
		{
			out[i] = (double)tap.place[i] * Scale();
		}
	}

	// a point of the tap's own frame (x across, y along its pour: down, z), in the game's world: turned by its turn (a drain has none)
	void Frame(Tap const &tap, double const own[3], double out[3])
	{
		double q[4] = { 0.0, 0.0, 0.0, 1.0 };
		double turned[3];
		double middle[3];

		if (tap.kind == WaterTapRecord::kSource)
		{
			WaterTapRecord::TurnOneLong(tap, q);   // the turn the game pours by: the stored bits made 1 long (a drain is never turned)
		}

		Turned(q, own, turned);
		MiddleOf(tap, middle);

		for (int i = 0; i < 3; i++)
		{
			out[i] = middle[i] + turned[i];
		}
	}

	bool Whole(double const point[3], int32_t out[3])
	{
		for (int i = 0; i < 3; i++)
		{
			if (!host::PickRay_Whole(point[i] + 0.5, &out[i]))
			{
				return false;
			}
		}

		return true;
	}

	void Line(double const a[3], double const b[3], uint32_t colour, std::vector<host::TrackLine> *lines)
	{
		host::TrackLine line;

		if (!lines || !Whole(a, line.from) || !Whole(b, line.to))
		{
			return;
		}

		line.colour = colour;
		lines->push_back(line);
	}

	// the outline as a closed loop of points in the world: a circle of its radius, or (a rectangle another writer made) its four sides
	void Loop(Tap const &tap, std::vector<double> *points)
	{
		points->clear();

		if (tap.shape == WaterTapRecord::kRectangle)
		{
			double const across = (double)tap.across * Scale(), along = (double)tap.along * Scale();
			double const corners[5][2] = { { -across, -along }, { across, -along }, { across, along }, { -across, along }, { -across, -along } };

			for (int k = 0; k < 5; k++)
			{
				double const own[3] = { corners[k][0], 0.0, corners[k][1] };
				double point[3];

				Frame(tap, own, point);
				points->insert(points->end(), point, point + 3);
			}

			return;
		}

		double const radius = (double)tap.across * Scale();

		for (int k = 0; k <= kCircleSegments; k++)
		{
			double const angle = 6.283185307179586 * (double)k / (double)kCircleSegments;
			double const own[3] = { radius * cos(angle), 0.0, radius * sin(angle) };
			double point[3];

			Frame(tap, own, point);
			points->insert(points->end(), point, point + 3);
		}
	}

	// the outline (and, for a source, its arrow) as lines in the world
	void Outline(Tap const &tap, uint32_t colour, std::vector<host::TrackLine> *lines)
	{
		std::vector<double> points;

		Loop(tap, &points);

		for (size_t k = 3; k + 3 <= points.size(); k += 3)
		{
			Line(&points[k - 3], &points[k], colour, lines);
		}

		// the cross at its middle
		for (int axis = 0; axis < 3; axis++)
		{
			double a[3] = { 0.0, 0.0, 0.0 }, b[3] = { 0.0, 0.0, 0.0 };
			double pa[3], pb[3];

			a[axis] = -kCrossHalf;
			b[axis] = kCrossHalf;
			Frame(tap, a, pa);
			Frame(tap, b, pb);
			Line(pa, pb, colour, lines);
		}

		// a source's arrow, along its own +y (y is down: the unturned arrow points down), with its head
		if (tap.kind == WaterTapRecord::kSource)
		{
			double const middle[3] = { 0.0, 0.0, 0.0 };
			double const tip[3] = { 0.0, kArrowLength, 0.0 };
			double const left[3] = { -kArrowLength / 5.0, kArrowLength * 0.8, 0.0 };
			double const right[3] = { kArrowLength / 5.0, kArrowLength * 0.8, 0.0 };
			double pm[3], pt[3], pl[3], pr[3];

			Frame(tap, middle, pm);
			Frame(tap, tip, pt);
			Frame(tap, left, pl);
			Frame(tap, right, pr);
			Line(pm, pt, colour, lines);
			Line(pt, pl, colour, lines);
			Line(pt, pr, colour, lines);
		}
	}

	bool Projected(double const point[3], double *x, double *y)
	{
		int32_t whole[3];
		double ahead = 0.0;

		return haveCamera && Whole(point, whole) && host::PickRay_Project(camera, whole, x, y, &ahead);
	}

	double DistanceToSegment(double px, double py, double ax, double ay, double bx, double by)
	{
		double const dx = bx - ax, dy = by - ay;
		double const length2 = dx * dx + dy * dy;
		double along = length2 > 0.0 ? ((px - ax) * dx + (py - ay) * dy) / length2 : 0.0;

		along = along < 0.0 ? 0.0 : (along > 1.0 ? 1.0 : along);

		double const nx = ax + along * dx - px, ny = ay + along * dy - py;

		return sqrt(nx * nx + ny * ny);
	}

	// the tap a press is on: its cross within kCrossPixels, or (outline) its outline within kOutlinePixels; the nearest one; 0 for none
	int32_t Pick(int32_t x, int32_t y, bool outline)
	{
		int32_t best = 0;
		double bestDistance = 1e9;

		for (Tap const &tap : lastRead.taps)
		{
			double middle[3];
			double mx = 0.0, my = 0.0;

			MiddleOf(tap, middle);

			if (!outline)
			{
				if (Projected(middle, &mx, &my))
				{
					double const d = sqrt(((double)x - mx) * ((double)x - mx) + ((double)y - my) * ((double)y - my));

					if (d <= (double)kCrossPixels && d < bestDistance)
					{
						best = tap.id;
						bestDistance = d;
					}
				}

				continue;
			}

			std::vector<double> points;
			double prevX = 0.0, prevY = 0.0;
			bool havePrev = false;

			Loop(tap, &points);

			for (size_t k = 0; k + 3 <= points.size(); k += 3)
			{
				double sx = 0.0, sy = 0.0;

				if (!Projected(&points[k], &sx, &sy))
				{
					havePrev = false;
					continue;
				}

				if (havePrev)
				{
					double const d = DistanceToSegment((double)x, (double)y, prevX, prevY, sx, sy);

					if (d <= kOutlinePixels && d < bestDistance)
					{
						best = tap.id;
						bestDistance = d;
					}
				}

				prevX = sx;
				prevY = sy;
				havePrev = true;
			}
		}

		return best;
	}

	// the Weather screen, its 3D view alone, and none of the modal states the mouse gizmo hides in (the same as the waterfall's)
	bool Usable()
	{
		return OnWeather() && !placementSplit && !ShapePickerScreen_IsOpen() && !PlacementFlyHoldsTheCopy() && !ThreeViewsOn() && !ADialogIsOpen() &&
			promptFor == kPromptNone && !AMenuIsOpen() && !popupBar.IsOpen() && zoomStage == 0 && !rotationPickWaiting && !moveRelWaiting && !setParentPicking &&
			!host::ClickMode_Waiting();
	}

	std::string Litres(int32_t millilitres)
	{
		char text[32];

		snprintf(text, sizeof(text), "%d.%03d", (int)(millilitres / 1000), (int)(millilitres % 1000));

		std::string shown = text;

		while (!shown.empty() && shown.back() == '0')
		{
			shown.pop_back();
		}

		if (!shown.empty() && shown.back() == '.')
		{
			shown.pop_back();
		}

		return shown;
	}

	// a decimal number typed in a field (digits and at most one point or comma), as millilitres; false when it is not one or is past 1,000,000 litres
	bool ParseLitres(std::string const &typed, int32_t *millilitres)
	{
		std::string clean;
		int points = 0;

		for (char const c : typed)
		{
			if (c == ' ')
			{
				continue;
			}

			if (c == '.' || c == ',')
			{
				points++;
				clean += '.';
			}
			else if (c >= '0' && c <= '9')
			{
				clean += c;
			}
			else
			{
				return false;
			}
		}

		if (clean.empty() || points > 1 || clean.size() > 12)
		{
			return false;
		}

		double const litres = strtod(clean.c_str(), nullptr);

		if (!(litres >= 0.0 && litres <= 1000000.0))
		{
			return false;
		}

		*millilitres = (int32_t)(litres * 1000.0 + 0.5);
		return true;
	}

	bool ParseWhole(std::string const &typed, int32_t *whole)
	{
		if (typed.empty() || typed.size() > 9)
		{
			return false;
		}

		int32_t value = 0;

		for (char const c : typed)
		{
			if (c < '0' || c > '9')
			{
				return false;
			}

			value = value * 10 + (c - '0');
		}

		*whole = value;
		return true;
	}

	// THE BOX REFUSAL: the tap as the game's flood takes it (AvPxWaterTaps::FromTap) at the level's scale inside the level's box (LevelView_LevelBox: the same box a waterfall is held to): "" when it takes it,
	// else the game's own words. The level's scale is what the editor holds (local_scale); the box is in world millimetres
	std::string WhyOutsideTheLevelHere(Tap const &tap)
	{
		int32_t lo[3] = { 0, 0, 0 }, hi[3] = { 0, 0, 0 };

		if (!LevelView_LevelBox(lo, hi))
		{
			return "the level has no box to hold it";
		}

		double least[3], most[3];

		for (int i = 0; i < 3; i++)
		{
			least[i] = (double)lo[i];
			most[i] = (double)hi[i];
		}

		AvPxWaterTaps::Ask ask;
		std::string why;

		return AvPxWaterTaps::FromTap(tap, Scale(), least, most, &ask, &why) ? std::string() : why;
	}

	// A SOURCE'S ROOM (tap_places.h): a room's box lies under the tap's footprint (the square round its radius, a rectangle's longer side) and reaches down to its height, in the world's millimetres
	bool RoomUnder(Tap const &tap)
	{
		double const scale = Scale();
		double const half = (double)(tap.shape == WaterTapRecord::kRectangle && tap.along > tap.across ? tap.along : tap.across) * scale;

		return LevelView_AModuleUnderTap((double)tap.place[0] * scale, (double)tap.place[1] * scale, (double)tap.place[2] * scale, half, half);
	}

	// WHERE A TAP MAY STAND: inside the level's box (the game leaves one out of it), and a source also with a room under it (the game pours nothing for one with none). A drain has no further rule here: a
	// drain raised after it is made is kept
	std::string WhyNotThereHere(Tap const &tap)
	{
		std::string why = WhyOutsideTheLevelHere(tap);

		if (why.empty() && tap.kind == WaterTapRecord::kSource && !RoomUnder(tap))
		{
			why = TapPlaces::kNoRoomWords;
		}

		return why;
	}

	bool Write(std::vector<Tap> const &taps, std::string *why)
	{
		OpenLevelFile *const open = LevelObjects_OpenForEdit();
		std::string detail;
		host::WaterTapsResult const result = host::WaterTaps_Write(open, taps, &detail);

		if (result != host::WaterTapsResult::Done)
		{
			*why = std::string(host::WaterTapsWords(result)) + (detail.empty() ? std::string() : ": " + detail);
			return false;
		}

		int32_t const was = current;   // the same tap stays current through its own write (its ID holds)

		readChanges = ~0u;   // read again, whatever the level's counters say (the same open: the current tap is kept below)
		Refresh();
		current = Find(was) ? was : 0;
		return true;
	}
}

std::string WaterTapGizmo_WhyNotThere(WaterTapRecord::Tap const &tap)
{
	return WhyNotThereHere(tap);
}

void WaterTapGizmo_LevelGoes()
{
	lastRead = host::WaterTapsRead();   // the level the taps were read from is gone: none is current, and the next read is of the one that comes (its identity is another open)
	readFor = LevelIdentity();
	current = 0;
}

int32_t WaterTapGizmo_Current()
{
	Refresh();
	return current;
}

bool WaterTapGizmo_CurrentIsDrain()
{
	Refresh();

	Tap const *const tap = Find(current);

	return tap && tap->kind == WaterTapRecord::kDrain;
}

void WaterTapGizmo_Forget()
{
	current = 0;
}

bool WaterTapGizmo_OnWeather()
{
	return OnWeather();
}

// Entering the Weather screen starts it with nothing current: no tap, and none of Object Placement's things (a selected object, a current special object, a placed hierarchy, a water surface, a waterfall), which would hold a press
// from the taps (SomethingElseIsCurrent) or take their Edit. Leaving it lets the current tap go, so it is not current on the next visit
void WaterTapGizmo_ScreenChanged(size_t was, size_t now)
{
	if (host::WeatherScreen_Is(was) == host::WeatherScreen_Is(now))
	{
		return;
	}

	current = 0;

	if (host::WeatherScreen_Is(now))
	{
		specialMode.haveCurrent = false;
		placedHierarchyCurrent = -1;
		host::Selection_Clear();
		WaterGizmo_Forget();   // a surface or a waterfall made current on Object Placement is not current here: Edit and Delete are the taps' alone
		WaterfallGizmo_Forget();
	}
}

void WaterTapGizmo_Create(bool source)
{
	std::string const what = source ? "Water source" : "Water drain";

	Refresh();

	OpenLevelFile *const open = LevelObjects_OpenForEdit();

	if (!OnWeather() || !haveCamera || !open || !open->Level())
	{
		Say(what + " not made: open a level first");
		return;
	}

	Tap tap;

	tap.kind = source ? WaterTapRecord::kSource : WaterTapRecord::kDrain;
	tap.shape = WaterTapRecord::kCircle;
	tap.across = source ? 500 : 1000;
	tap.along = 0;
	tap.flow = 100000;
	tap.onAtStart = 1;

	host::PickRay ray;

	if (host::PickRay_FromClick(camera, camera.viewWidth / 2, camera.viewHeight / 2, &ray) != host::PickRayMade::Made)
	{
		Say(what + " not made: the view's middle gives no line");
		return;
	}

	double point[3];

	if (source)
	{
		// 4 m ahead along the view's middle line, facing down (unturned)
		for (int i = 0; i < 3; i++)
		{
			point[i] = (double)camera.place[i] + (double)ray.direction[i] / (double)host::kPickOne * 4000.0;
		}
	}
	else
	{
		// where the view's middle meets the level
		host::PickReport const under = PickGame_AtClick(camera.viewWidth / 2, camera.viewHeight / 2, frameWidth > 0 ? frameWidth : camera.viewWidth, frameHeight > 0 ? frameHeight : camera.viewHeight);

		if (!under.hasHit)
		{
			Say(what + " not made: nothing under the view's middle");
			return;
		}

		// a drain is made on a FLOOR only (tap_places.h): a wall or a ceiling is not one
		if (!TapPlaces::IsFloor(under.hitNormal))
		{
			Say(what + " not made: " + TapPlaces::kNoFloorWords);
			return;
		}

		for (int i = 0; i < 3; i++)
		{
			point[i] = (double)under.hitPoint[i];
		}
	}

	for (int i = 0; i < 3; i++)
	{
		double held = 0.0;

		if (!host::PickRay_Held(point[i] / Scale(), &held) || !host::PickRay_Whole(held + (held < 0.0 ? -0.5 : 0.5), &tap.place[i]))
		{
			Say(what + " not made: that place is not one the level can hold");
			return;
		}
	}

	tap.id = host::WaterTaps_NextId(lastRead);

	if (tap.id < 1)
	{
		Say(what + " not made: the level has no id left for it (" + std::to_string((unsigned long long)lastRead.taps.size()) + " taps and " + std::to_string((unsigned long long)lastRead.keptIds.size()) + " kept items hold them all: take one away)");
		return;
	}

	std::string why = host::WaterTaps_WhyNotNew(lastRead, tap);

	if (why.empty())
	{
		why = WhyNotThereHere(tap);
	}

	if (!why.empty())
	{
		Say(what + " not made: " + why);
		return;
	}

	std::vector<Tap> all = lastRead.taps;

	all.push_back(tap);

	if (!Write(all, &why))
	{
		Say(what + " not made: " + why);
		return;
	}

	MakeCurrent(tap.id);
	Say(source ? "Water source " + std::to_string(tap.id) + " made ahead of the view" : "Water drain " + std::to_string(tap.id) + " made on the floor under the view's middle");
}

bool WaterTapGizmo_Delete()
{
	Refresh();

	Tap const *const tap = Find(current);

	if (!OnWeather() || !tap || SomethingElseIsCurrent())
	{
		return false;
	}

	Tap const gone = *tap;
	std::vector<Tap> all;

	for (Tap const &one : lastRead.taps)
	{
		if (one.id != gone.id)
		{
			all.push_back(one);
		}
	}

	std::string why;

	if (!Write(all, &why))
	{
		Say(Name(gone) + " not deleted: " + why);
		return true;
	}

	current = 0;
	Say(Name(gone) + " deleted");
	return true;
}

bool WaterTapGizmo_Edit()
{
	Refresh();

	Tap const *const found = Find(current);

	if (!OnWeather() || !found || SomethingElseIsCurrent())
	{
		return false;
	}

	Tap const before = *found;
	int32_t const id = before.id;
	host::DialogFormSpec spec;
	auto label = [](char const *text, int32_t y)
	{
		host::DialogWidget w;

		w.type = host::DialogWidgetType::Label;
		w.text = text;
		w.box = { 12, y, 170, 18 };
		return w;
	};
	auto edit = [](std::string const &text, int32_t y, size_t most)
	{
		host::DialogWidget w;

		w.type = host::DialogWidgetType::Edit;
		w.text = text;
		w.most = most;
		w.box = { 190, y, 190, 18 };
		return w;
	};
	host::DialogWidget ok, cancel;

	ok.type = host::DialogWidgetType::Button;
	ok.text = "OK";
	ok.answer = host::kDialogOk;
	ok.box = { 100, 120, 100, 22 };
	cancel.type = host::DialogWidgetType::Button;
	cancel.text = "Cancel";
	cancel.answer = host::kDialogEscape;
	cancel.box = { 220, 120, 100, 22 };

	spec.title = Name(before);
	spec.width = 400;
	spec.height = 160;
	spec.widgets = { label("Litres a second", 12), edit(Litres(before.flow), 12, 14), label("Radius (mm)", 40), edit(std::to_string(before.across), 40, 10), label("Name", 68),
		edit(before.name, 68, 31), ok, cancel };

	host::Dialogs_Form(spec, [id, before](int32_t answer, std::vector<host::DialogWidget> const &widgets)
	{
		if (answer != host::kDialogOk || widgets.size() != 8)
		{
			return;
		}

		Refresh();

		Tap const *const found = Find(id);

		if (!found)
		{
			return;
		}

		Tap const valueNow = *found;   // a copy: lastRead is read again by a successful write
		Tap const *const now = &valueNow;
		Tap changed = valueNow;
		int32_t flow = 0, radius = 0;

		if (!ParseLitres(widgets[1].text, &flow))
		{
			Say(Name(*now) + " not changed: Litres a second is not a number from 0 to 1000000");
			return;
		}

		if (!ParseWhole(widgets[3].text, &radius))
		{
			Say(Name(*now) + " not changed: Radius is not a whole number of millimetres");
			return;
		}

		changed.flow = flow;
		changed.across = radius;
		changed.name = widgets[5].text;

		std::string why = host::WaterTaps_WhyNotEdit(lastRead, changed);

		if (why.empty())
		{
			why = WhyNotThereHere(changed);   // the radius is the footprint: a smaller one can take a source off its room
		}

		if (!why.empty())
		{
			Say(Name(*now) + " not changed: " + why);
			return;
		}

		std::vector<Tap> all = lastRead.taps;

		for (Tap &one : all)
		{
			if (one.id == id)
			{
				one = changed;
			}
		}

		if (!Write(all, &why))
		{
			Say(Name(*now) + " not changed: " + why);
			return;
		}

		Say(Name(changed) + ": " + Litres(changed.flow) + " litres a second, radius " + std::to_string(changed.across) + (changed.name.empty() ? std::string() : ", named " + changed.name));
	});

	return true;
}

bool WaterTapGizmo_Press(int32_t x, int32_t y)
{
	if (!OnWeather() || !Usable() || !haveCamera || !host::AvPx_Shown())
	{
		return false;
	}

	Refresh();

	int32_t const hit = Pick(x, y, false);

	if (hit == 0)
	{
		return false;
	}

	MakeCurrent(hit);
	return true;
}

bool WaterTapGizmo_PressOutline(int32_t x, int32_t y)
{
	// AFTER the gizmos: a handle of what is selected always wins over a tap's line that passes within reach of it
	if (!OnWeather() || !Usable() || !haveCamera || !host::AvPx_Shown())
	{
		return false;
	}

	Refresh();

	int32_t const hit = Pick(x, y, true);

	if (hit == 0)
	{
		return false;
	}

	MakeCurrent(hit);
	return true;
}

void WaterTapGizmo_Frame(int32_t viewWidth, int32_t viewHeight)
{
	frameWidth = viewWidth;
	frameHeight = viewHeight;

	if (!OnWeather() || !host::AvPx_Shown())   // AvPx=0: no tap anywhere (avpx_switch.h)
	{
		haveCamera = false;
		return;
	}

	Refresh();
	haveCamera = PickGame_Camera(viewWidth, viewHeight, &camera);

	if (current != 0 && SomethingElseIsCurrent())
	{
		current = 0;   // something else was made current: no tap is
	}
}

void WaterTapGizmo_AddOutlines(host::PickCamera const &view, std::vector<host::TrackLine> *lines)
{
	(void)view;

	if (!OnWeather() || !host::AvPx_Shown())
	{
		return;
	}

	Refresh();

	for (Tap const &tap : lastRead.taps)
	{
		Outline(tap, tap.id == current ? kColourCurrent : kColour, lines);
	}
}

void WaterTapGizmo_StateLine()
{
	Refresh();

	std::string taps = std::to_string((unsigned long long)lastRead.taps.size());

	for (Tap const &tap : lastRead.taps)
	{
		long const turn[4] = { lround((double)tap.turn[0] * 10000.0), lround((double)tap.turn[1] * 10000.0), lround((double)tap.turn[2] * 10000.0), lround((double)tap.turn[3] * 10000.0) };
		bool const drain = tap.kind == WaterTapRecord::kDrain;

		taps += "|" + std::to_string(tap.id) + (drain ? " drain" : " source") + " at " + std::to_string(tap.place[0]) + " " + std::to_string(tap.place[1]) + " " + std::to_string(tap.place[2]) +
			" r " + std::to_string(tap.across) + (tap.shape == WaterTapRecord::kRectangle ? " along " + std::to_string(tap.along) + " rectangle (pours nothing yet)" : std::string()) + " ml " + std::to_string(tap.flow) + " turn " +
			(drain ? std::string("0 0 0 10000") : std::to_string(turn[0]) + " " + std::to_string(turn[1]) + " " + std::to_string(turn[2]) + " " + std::to_string(turn[3])) + " name " + tap.name + (!drain && !RoomUnder(tap) ? std::string(" ") + TapPlaces::kNoRoomLineWords : std::string());   // a saved source with no room under it is said on its line
	}

	StateLine_Add("taps", taps);
	StateLine_Add("tapcurrent", current != 0 ? std::to_string(current) : std::string());
}
