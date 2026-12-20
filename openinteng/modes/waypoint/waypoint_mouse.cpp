// See waypoint_mouse.h. Written 2026-11-18 by Melanikus (Dietrich) for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
// The includes are construction_modes_screen.cpp's (editor_shared.h needs them).

#include "3dc.h"
#include "inline.h"
#include "gameplat.h"
#include "platform.h"
#include "renderer.h"
#include "d3_func.h"

#include <windows.h>
#include <windowsx.h>
#include <shellapi.h>
#include <shlobj.h>   // SHGetFolderPathA, CSIDL_PERSONAL: the user's Documents folder, the folder for copies (save_copy.h)
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include <map>
#include <array>
#include <functional>
#include <math.h>
#include <string>

#include "logstring.h"
#include <ctype.h>
#include <memory>
#include <set>
#include <utility>
#include <vector>

#include "inteng_menus.h"
#include "level_file.h"
#include "field_descriptor_from_model.h"
#include "light_edit.h"
#include "light_paste.h"
#include "light_intensities_edit.h"
#include "light_state.h"
#include "light_pick.h"
#include "level_objects.h"
#include "level_view.h"
#include "uv_project.h"
#include "hierarchy_player.h"
#include "hierarchy_view.h"
#include "object_edit.h"
#include "level_chunks.h"
#include "asc_text.h"
#include "module_links.h"
#include "object_place_edit.h"
#include "object_edit.h"
#include "object_make.h"
#include "object_base.h"
#include "object_type_edit.h"
#include "strategy_mode.h"
#include "strategy_views.h"
#include "small_modules.h"
#include "alt_locations_edit.h"
#include "quick_create.h"
#include "level_store.h"
#include "entry_recalc.h"
#include "record_edit.h"
#include "save_copy.h"
#include "level_save.h"
#include "nobody_watching.h"
#include "key_reader.h"
#include "one_editor.h"
#include "utilities.h"     // SaveFolder_UseThisFolder (SAVE-FOLDER-1)
#include "save_folder.h"   // SaveFolder_WhyNotUsable, for DataFolder too
#include "editor_actions.h"
#include "hidden_objects.h"
#include "poly_counts.h"
#include "path_mode.h"
#include "virtual_object.h"
#include "strategy_edit.h"
#include "strategy_lookup.h"
#include "pick_centre.h"
#include "vertex_pick.h"
#include "editor_bar.h"
#include "inteng_help.h"
#include "click_mode.h"
#include "screenshot_name.h"
#include "shot_context.h"       // #78: what a screenshot says about itself
#include "png_meta.h"           // #78: ... inside its PNG (Dietrich)
#include "log_files.h"          // #78: the log's own way of leaving the player out
#include "place_at_view.h"
#include "tool_buttons.h"
#include "file_pick.h"
#include "move_rel_poly.h"
#include "move_rel_poly_edit.h"
#include "shape_edit.h"
#include "uv_edit.h"
#include "anim_edit.h"
#include "texture_keys.h"
#include "topology_match.h"
#include "texture_anim.h"
#include "polygon_items.h"
#include "module_poly_count.h"
#include "hierarchy_mode.h"
#include "list_picker.h"
#include "dialog_box.h"
#include "dialogs.h"
#include "camera_file.h"
#include "strategy_repair.h"
#include "special_mode.h"
#include "generator_settings.h"
#include "bad_guy_edit.h"
#include "particle_edit.h"
#include "simple_object_edit.h"
#include "editor_icons.h"
#include "virtual_object.h"
#include "generator_strategy.h"
#include "placed_hierarchy_strategy.h"
#include "fix_tears_all.h"
#include "shape_recalc_edit.h"
#include "shape_replace_edit.h"
#include "adjacent_list.h"
#include "adjacent_write.h"
#include "screen_keys.h"
#include "entry_markers.h"
#include "light_keys.h"
#include "reverse_links.h"
#include "autolink_edit.h"
#include "autolink_runner.h"
#include "autolink_scene.h"
#include "module_links_clean.h"
#include "autolink_mlf.h"
#include "adjacency_generate.h"
#include "waypoint_mode.h"
#include "waypoint_view.h"
#include "track_pages.h"
#include "editor_options.h"
#include "shape_chooser.h"
#include "shape_rescale_edit.h"
#include "module_site.h"
#include "shape_soften_edit.h"
#include "module_data_edit.h"
#include "acoustic_mode.h"
#include "shape_merge_edit.h"
#include "poly_edit.h"
#include "module_overlaps.h"
#include "track_edit.h"
#include "sound_edit.h"
#include "placed_sounds_game.h"
#include "track_editor.h"
#include "track_play_game.h"
#include "three_view.h"
#include "field_adapters.h"
#include "field_panel_host.h"
#include "harness_select.h"
#include "host_frame.h"
#include "menu_bar.h"
#include "menu_paint.h"
#include "menu_font.h"
#include "object_list.h"
#include "panel_layout.h"
#include "panel_pass.h"
#include "autolink_show.h"
#include "autolink_show_draw.h"   // AutoLink's display: the counter, "Right click to cancel", the owner's grid (reassess/autolink-display-frost.md)
#include "inteng_text.h"          // FUN_0057be40's new lines, tabs and wrapping (view-state-table.md H-1f)
#include "inteng_options.h"       // the start size: -r, IntengOptions.ini, the monitor (startup-screen-frost.md SS-1..SS-13)
#include "texture_window_paint.h"
#include "screen_picture.h"
#include "pick_game.h"
#include "selection.h"
#include "view_surface.h"
#include "view_toggles.h"
#include "view_toggles_game.h"
#include "window_events.h"
#include "open_with.h"

#include "editor_shared.h"

#include <algorithm>

#include "waypoint_mouse.h"
#include "waypoint_pick.h"
#include "chunk.hpp"          // the level's object names (WaypointNames_Lines)
#include "chunk_object.hpp"
#include "mishchnk.hpp"
#include "waypoint_press.h"   // what a press makes once the frame's pick has taken it (a click, a drag, a drag already let go of)
#include "waypoint_all.h"   // THE WAYPOINT DISPLAY: every AI module's alien list (WaypointAllClick)
#include "autoplot_command.h"   // AN EDIT WAITS FOR THE PLOT: a click in the view while a run is going (AutoPlotCommand_Waits)
#include "all_stock_maps_screen.h"   // ... and while All stock maps runs (AllStockMapsScreen_Waits)

namespace
{
	std::string mouseWords;   // the status line's words (statusWords copies them)

	// ITEM 3, THE DRAG: a press that took a box remembers it and its keys; a release far enough from it asks the next frame's pick there (linkEndAsked), which ends the drag
	int32_t pressBox = -1;
	int32_t pressX = 0, pressY = 0;
	bool pickPending = false;     // a left press asked the pick and it has not been taken yet (WaypointMouse_LeftButton)
	bool releasedEarly = false;   // ... and the button came up before the pick, at releaseX, releaseY
	int32_t releaseX = 0, releaseY = 0;   // (the window's own pixels, as the press's below)
	int32_t pressAbsX = 0, pressAbsY = 0;   // the left press's place in the window's own pixels (the pick place the click is handed is the quarter's own with the three views shown)
	bool pressShift = false, pressCtrl = false;
	bool linkEndAsked = false;
	int32_t const kDragLeast = host::kWaypointDragLeast;

	// said by Waypoint by mouse: the Waypoint screen draws them (the owner's call 11-19, status_words.h)
	void Say(std::string const &words)
	{
		mouseWords = words;
		statusWords.Say(mouseWords.c_str(), StatusSayer::WaypointMouse);
	}
}

void WaypointMouse_LeftButton(bool down, int32_t x, int32_t y)
{
	if (down)
	{
		pickPending = true;
		releasedEarly = false;
		pressAbsX = x;
		pressAbsY = y;
		return;
	}

	if (pickPending)
	{
		releasedEarly = true;   // the button is up and the pick has not come: where, for the pick to tell a drag from a click
		releaseX = x;
		releaseY = y;
	}
}

bool WaypointMouse_Release(int32_t x, int32_t y)
{
	int32_t const from = pressBox;

	pressBox = -1;

	if (from >= 0 && (AutoPlotCommand_Waits("A box dragged in the view") || host::AllStockMapsScreen_Waits("A box dragged in the view")))
	{
		return true;   // (the drag let go of, nothing moved)
	}

	if (from < 0 || !OnWaypointScreen() || waypointMode.Mode() != 1 || !waypointMode.AlienList() || abs(x - pressX) + abs(y - pressY) < kDragLeast)
	{
		return false;
	}

	// the next frame's pick, where the button was let go (mode 1 has no three views: the whole view's pixels)
	pressBox = from;
	linkEndAsked = true;
	pickX = x;
	pickY = y;
	pickInBox = false;
	pickAsked = true;
	return true;
}

void WaypointMouseClick(host::PickReport const &picked, int32_t x, int32_t y, int32_t viewWidth, int32_t viewHeight, bool shift, bool ctrl)
{
	if (AutoPlotCommand_Waits("A click in the view") || host::AllStockMapsScreen_Waits("A click in the view"))
	{
		return;
	}

	bool const early = pickPending && releasedEarly;   // the press this pick takes was let go of before it
	int32_t const earlyX = releaseX, earlyY = releaseY;

	pickPending = false;
	releasedEarly = false;

	bool const linkEnd = linkEndAsked;
	int32_t const linkFrom = pressBox;

	linkEndAsked = false;
	pressBox = -1;

	// Edit Extents' press in the 3D quarter, and the ground list: inteng's own pick
	if (waypointMode.Mode() != 1 || !waypointMode.AlienList())
	{
		WaypointBoxClick(x, y, viewWidth, viewHeight);

		if (waypointMode.Mode() == 1)
		{
			Say("Waypoint by mouse works on the alien list only: the game never reads the ground list, so here a click picks as inteng's (the box nearest the pointer)");
		}

		return;
	}

	host::PickRay ray;

	if (!PickGame_RayAtClick(x, y, viewWidth, viewHeight, &ray))
	{
		Say("Waypoint by mouse: no line through that point of the view");
		return;
	}

	double const from[3] = { (double)ray.from[0], (double)ray.from[1], (double)ray.from[2] };
	double const direction[3] = { (double)ray.direction[0], (double)ray.direction[1], (double)ray.direction[2] };
	bool const metSomething = picked.found == host::PickFound::Module || picked.found == host::PickFound::Object;
	double const wallAt = metSomething ? (double)picked.distance : -1.0;

	// the box the line meets first, in front of the wall it met: the current one (any: the current and the base too)
	int32_t const box = host::WaypointPick_BoxOnRay(waypointMode.List(), local_scale, waypointMode.Minimised(), waypointMode.CurrentWaypoint(), from, direction, wallAt);

	// the drag's end: let go on another box, the two linked (plain both ways, Shift aliens only, Ctrl one way from the first; both: both), written at once
	if (linkEnd)
	{
		OpenLevelFile *const openForLink = LevelObjects_OpenForEdit();

		if (box < 0 || box == linkFrom)
		{
			Say("Link: let go on another waypoint's box to link it with waypoint " + std::to_string((long long)linkFrom));
			return;
		}

		int32_t const flags = (pressShift ? host::kLinkAlien : 0) | (pressCtrl ? host::kLinkOneWay : 0);
		host::WaypointOutcome const linked = waypointMode.MouseLink(openForLink, linkFrom, box, flags);

		if (linked.levelChanged)
		{
			LoadTheObjectListAgain();
		}

		Say(linked.say);
		return;
	}

	// ITEM 3b, A LINK: the line nearest the pointer of those it takes (waypoint_pick.h WaypointPick_NearLink: within 4 px, 12 px clear of both ends), each pair once as the view draws it;
	// asked before the boxes, as a link lies inside them. Clicked once it is SELECTED (its ends the base and the current one); clicked again, its flags go one on in the cycle
	host::PickCamera camera;
	std::vector<host::WaypointRec> const &list = waypointMode.List();
	int32_t linkA = -1, linkB = -1;
	double linkPixels = 1e300;

	if (PickGame_Camera(viewWidth, viewHeight, &camera))
	{
		for (size_t w = 0; w < list.size(); w++)
		{
			for (host::WaypointLinkRec const &link : list[w].links)
			{
				if (link.index < 0 || (size_t)link.index >= list.size() || (size_t)link.index == w)
				{
					continue;
				}

				// drawn once a pair: by the earlier waypoint when the later one links back (waypoint_view.cpp)
				host::WaypointRec const &other = list[(size_t)link.index];
				bool const back = std::any_of(other.links.begin(), other.links.end(), [w](host::WaypointLinkRec const &l) { return l.index == (int32_t)w; });

				if ((size_t)link.index < w && back)
				{
					continue;
				}

				int32_t a[3], b[3];
				double ax = 0, ay = 0, bx = 0, by = 0, aAhead = 0, bAhead = 0, pixels = 0;

				host::WaypointPick_AimWorld(list[w], local_scale, a);
				host::WaypointPick_AimWorld(other, local_scale, b);

				if (host::PickRay_Project(camera, a, &ax, &ay, &aAhead) && host::PickRay_Project(camera, b, &bx, &by, &bAhead) &&
					host::WaypointPick_NearLink(ax, ay, bx, by, (double)x, (double)y, &pixels) && pixels < linkPixels)
				{
					linkA = (int32_t)w;
					linkB = link.index;
					linkPixels = pixels;
				}
			}
		}
	}

	if (linkA >= 0)
	{
		bool const again = waypointMode.LinkSelected() && ((waypointMode.BaseWaypoint() == linkA && waypointMode.CurrentWaypoint() == linkB) ||
			(waypointMode.BaseWaypoint() == linkB && waypointMode.CurrentWaypoint() == linkA));

		if (!again)
		{
			Say(waypointMode.MouseSelectLink(linkA, linkB).say);
			return;
		}

		OpenLevelFile *const openForFlags = LevelObjects_OpenForEdit();
		int32_t const now = waypointMode.LinkFlagsOf(waypointMode.BaseWaypoint(), waypointMode.CurrentWaypoint());
		host::WaypointOutcome const changed = waypointMode.MouseSetLinkFlags(openForFlags, host::WaypointPick_NextLinkFlags(now));

		if (changed.levelChanged)
		{
			LoadTheObjectListAgain();
		}

		Say(changed.say);
		return;
	}

	if (box >= 0)
	{
		waypointMode.MousePick(box);
		Say("Waypoint " + std::to_string((long long)box) + " is the current one");

		// a drag may start here (WaypointMouse_Release), if the button is still down; if it came up before this pick it is a click (nothing armed) or a drag already let go of (ended at once)
		host::WaypointPressDecision const decision = host::WaypointPress_Decide(early, pressAbsX, pressAbsY, x, y, earlyX, earlyY);
		host::WaypointPressKind const kind = decision.kind;
		bool const inQuarter = pickInBox;   // the press's own space, kept for the pick of a drag's end

		pressBox = kind == host::WaypointPressKind::Click ? -1 : box;
		pressX = x;
		pressY = y;
		pressShift = shift;
		pressCtrl = ctrl;

		if (kind == host::WaypointPressKind::DragEnd)
		{
			linkEndAsked = true;   // the next frame's pick, where the button was let go (as WaypointMouse_Release asks it)
			pickX = decision.pickX;   // the release, in the press's own space
			pickY = decision.pickY;
			pickInBox = inQuarter;
			pickAsked = true;
		}
		return;
	}

	// ITEM 1, a FLOOR (its face within 45 degrees of up) of a module: in the AI module, a new 2 x 2 x 2 m box on it, the current one, written at once; another AI module's, refused
	OpenLevelFile *const open = LevelObjects_OpenForEdit();

	if (picked.found == host::PickFound::Module && picked.hasHit && host::WaypointPick_IsFloor(picked.hitNormal) && open && open->Level())
	{
		uint8_t id[8];
		int32_t objectIndex = -1;
		std::vector<int32_t> const group = waypointMode.CurrentGroup();

		if (!ModuleObject(open, picked.moduleIndex, id) || !host::ModuleIndexOfId(open->Level(), id, &objectIndex))
		{
			Say("That floor's module is not one of the level file's: no waypoint made");
			return;
		}

		if (std::find(group.begin(), group.end(), objectIndex) == group.end())
		{
			Say("That floor is not in AI module " + std::to_string((long long)waypointMode.CurrentModule()) + " (module " + std::to_string((long long)objectIndex) +
				" belongs to another): no waypoint made; Exit and Edit Module to work there");
			return;
		}

		host::WaypointOutcome const made = waypointMode.MouseCreate(open, host::WaypointPick_NewBox(picked.hitPoint, local_scale));

		if (made.levelChanged)
		{
			LoadTheObjectListAgain();
		}

		Say(made.say);
		return;
	}

	// nothing (a wall, a ceiling, nothing at all): the current one let go
	bool const had = waypointMode.CurrentWaypoint() >= 0;

	waypointMode.MousePick(-1);
	Say(had ? "No waypoint under the pointer: none is current now" : "No waypoint under the pointer");
}

bool WaypointAllClick(host::PickReport const &picked, int32_t x, int32_t y, int32_t viewWidth, int32_t viewHeight)
{
	if (AutoPlotCommand_Waits("A click in the view") || host::AllStockMapsScreen_Waits("A click in the view"))
	{
		return true;   // (taken: nothing picked)
	}

	OpenLevelFile *const open = LevelObjects_OpenForEdit();

	if (!OnWaypointScreen() || waypointMode.Mode() != 0 || !open || !open->Level())
	{
		return false;
	}

	host::PickRay ray;

	if (!PickGame_RayAtClick(x, y, viewWidth, viewHeight, &ray))
	{
		return false;
	}

	double const from[3] = { (double)ray.from[0], (double)ray.from[1], (double)ray.from[2] };
	double const direction[3] = { (double)ray.direction[0], (double)ray.direction[1], (double)ray.direction[2] };
	bool const metSomething = picked.found == host::PickFound::Module || picked.found == host::PickFound::Object;
	double const wallAt = metSomething ? (double)picked.distance : -1.0;
	std::vector<host::AlienNet> const &nets = host::WaypointAll_AlienNets(open);
	int32_t bestMaster = -1, bestBox = -1;
	double bestDistance = 0.0;

	// each network's first box on the line, then the nearest of those
	for (host::AlienNet const &net : nets)
	{
		int32_t const box = host::WaypointPick_BoxOnRay(net.alien, local_scale, false, -1, from, direction, wallAt);

		if (box < 0 || (size_t)box >= net.alien.size())
		{
			continue;
		}

		double lo[3], hi[3], distance = 0.0;

		host::WaypointPick_WorldBox(net.alien[(size_t)box], local_scale, false, lo, hi);

		if (host::WaypointPick_RayEnters(from, direction, lo, hi, &distance) && (bestBox < 0 || distance < bestDistance))
		{
			bestMaster = net.master;
			bestBox = box;
			bestDistance = distance;
		}
	}

	// the FIRST click is inteng's pick (FUN_00583d00: the AI module under the pointer, red); a click on a box of the AI module ALREADY picked opens it (in inteng that click changes
	// nothing): so inteng's single click, Edit Module, Show Waypoints and the multi-module set work as they did
	if (bestBox < 0 || bestMaster != waypointMode.PickedModule())
	{
		return false;
	}

	host::WaypointOutcome const out = waypointMode.OpenAt(open, bestMaster, bestBox);

	Say(out.say);

	if (out.page >= 0)
	{
		EditorBar_SetPage(out.page);

		if (!LoadTheMenus())
		{
			LogString("menus: the bar of the Waypoint screen's page couldn't be made after the display's click");
		}
	}

	return true;
}

namespace
{
	int32_t namesX = -1, namesY = -1;     // the pointer on the view (the editor's pixels), -1 before it moved there
	std::string underMouse;                // "<name> (box <n>)" of the box under the pointer this frame, or empty

	// the level's object names by object index, read again when the level changes
	std::string NameOfObject(OpenLevelFile *open, int32_t index)
	{
		static std::map<int32_t, std::string> names;
		static OpenLevelFile *namesOpen = nullptr;
		static unsigned namesGeneration = ~0u, namesChanges = ~0u;

		if (!open || !open->Level())
		{
			return std::string();
		}

		if (open != namesOpen || open->Generation() != namesGeneration || open->Changes() != namesChanges)
		{
			names.clear();

			::List<Object_Chunk *> all;

			open->Level()->list_objects(&all);

			for (LIF<Object_Chunk *> each(&all); !each.done(); each.next())
			{
				size_t length = 0;

				while (length < sizeof(each()->object_data.o_name) && each()->object_data.o_name[length] != 0)
				{
					length++;
				}

				names[(int32_t)each()->object_data.index_num] = std::string(each()->object_data.o_name, length);
			}

			namesOpen = open;
			namesGeneration = open->Generation();
			namesChanges = open->Changes();
		}

		const std::map<int32_t, std::string>::const_iterator found = names.find(index);   // const first: Snyk Code cannot parse an iterator declared "<type> const" (11-19, 11-20)

		return found == names.end() ? std::string() : found->second;
	}
}

void WaypointNames_Pointer(int32_t x, int32_t y)
{
	namesX = x;
	namesY = y;
}

void WaypointNames_Frame(int32_t viewWidth, int32_t viewHeight)
{
	underMouse.clear();

	OpenLevelFile *const open = LevelObjects_OpenForEdit();
	host::PickRay ray;

	if (!OnWaypointScreen() || !open || !open->Level() || namesX < 0 || namesY < 0 || !PickGame_RayAtClick(namesX, namesY, viewWidth, viewHeight, &ray))
	{
		return;
	}

	double const from[3] = { (double)ray.from[0], (double)ray.from[1], (double)ray.from[2] };
	double const direction[3] = { (double)ray.direction[0], (double)ray.direction[1], (double)ray.direction[2] };
	std::vector<host::AlienNet> const &nets = host::WaypointAll_AlienNets(open);
	std::string bestName;
	int32_t bestBox = -1;
	double bestDistance = 0.0;

	// the box the line meets first among every network (the wall not asked: the name of what is drawn there)
	for (host::AlienNet const &net : nets)
	{
		int32_t const box = host::WaypointPick_BoxOnRay(net.alien, local_scale, false, -1, from, direction, -1.0);

		if (box < 0 || (size_t)box >= net.alien.size())
		{
			continue;
		}

		double lo[3], hi[3], distance = 0.0;

		host::WaypointPick_WorldBox(net.alien[(size_t)box], local_scale, false, lo, hi);

		if (host::WaypointPick_RayEnters(from, direction, lo, hi, &distance) && (bestBox < 0 || distance < bestDistance))
		{
			bestName = net.name;
			bestBox = box;
			bestDistance = distance;
		}
	}

	if (bestBox >= 0)
	{
		underMouse = bestName + " (box " + std::to_string((long long)bestBox) + ")";
	}
}

void WaypointNames_Lines(std::vector<HierarchyTextLine> *out)
{
	OpenLevelFile *const open = LevelObjects_OpenForEdit();

	if (!OnWaypointScreen() || !open || !open->Level())
	{
		return;
	}

	int32_t row = 2;

	for (HierarchyTextLine const &line : *out)
	{
		row = line.row >= row ? line.row + 1 : row;
	}

	auto put = [&](std::string const &text)
	{
		HierarchyTextLine line = { 0, row++, text };

		line.grayBehind = true;   // readable over the networks' lines
		out->push_back(line);
	};

	if (waypointMode.Mode() == 0)
	{
		if (waypointMode.PickedModule() >= 0)
		{
			put("Picked: " + NameOfObject(open, waypointMode.PickedModule()));
		}

		if (!waypointMode.Selection().empty())
		{
			std::string words;

			for (int32_t const master : waypointMode.Selection())
			{
				words += (words.empty() ? "" : ", ") + NameOfObject(open, master);
			}

			put("Selected: " + words);
		}
	}
	else if (waypointMode.CurrentModule() >= 0)
	{
		put("Module: " + NameOfObject(open, waypointMode.CurrentModule()));
	}

	if (!underMouse.empty())
	{
		put("Under the mouse: " + underMouse);
	}
}
