// construction_modes_screen.cpp: CONSTRUCTION'S MODES: Delete Module's Data and Merge Objects, the Shape Chooser, Adjacent Modules (Link, Base, Find Not Done, Recalculate Entry Points), the Entry Point Markers and their Fly. Moved here whole from editor_main.cpp on 2026-11-17, so that each file stays
// within what Snyk Code reads (editor_shared.h says why); nothing in it changed. AVP_OpenInteng's own code: see License.txt,
// "AVP_OpenInteng's own code".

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
#include <algorithm>
#include <map>
#include <array>
#include <functional>
#include <math.h>
#include <string>

#include "logstring.h"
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
#include "movable_live.h"
#include "movable_matrix.h"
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
#include "png_meta.h"           // #78: ... inside its PNG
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
#include "gizmo_screen.h"
#include "movable.h"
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
#include "autoplot_command.h"
#include "all_stock_maps_screen.h"   // a Waypoint command waits while All stock maps runs
#include "alien_auto_waypoint.h"   // the owner's "Alien auto waypoint" > Modules (11-20)
#include "waypoint_delete.h"       // the owner's Delete Waypoints / Delete All Waypoints (11-21)
#include "can_crawl_offer.h"       // the Can Crawl offer: the module's Airduct flag instead of the bit the game never reads (the owner 11-21)
#include "track_pages.h"
#include "editor_options.h"
#include "shape_chooser.h"
#include "shape_picker.h"          // ShapePicker_SafeName: the picker's shape name in the words
#include "shape_picker_screen.h"   // Create > With shape > Choose: the placement picker
#include "shape_rescale_edit.h"
#include "shape_search.h"          // the picker's file brought in: the lookup order, judged again as Quick-create judges it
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
#include "shape_identity.h"       // typed placement: ShapeIdentity_PlacedAs, the closed list of what a known shape is made as

#include "editor_shared.h"
#include "editor_keys.h"   // the editor's own key and message names

// ---- CONSTRUCTION, OBJECT: Delete Module's Data and Merge Objects (P11 hosts by Vasquez, wired 2026-11-15) ----
// Both work on inteng's list of selected objects (DAT_00631230; here the selection set, in pick order).
//
// Delete Module's Data (FUN_004452b0 case 0x50, menu-reads-1-full.txt:6125-6140): when something is selected, every VMDARRAY inside the MODULEDT of
// the selected object is destroyed and the level is marked changed. inteng asks nothing and says nothing; the words here are ours. NAMED: the
// decompile does not show which object it takes when several are selected (the register argument of FUN_004bd890 is dropped), so with more than one
// selected it is refused (drake-deviations.md).
void DeleteTheModuleData()
{
	OpenLevelFile *const open = LevelObjects_OpenForEdit();
	uint8_t id[host::kSelectionIdBytes];
	size_t const count = host::Selection_SetCount();

	if (!open)
	{
		Answer("No level is held to work on");
		return;
	}

	// nothing in the object selection: the module a click picked is the object this row is for (a module is an object of the file too, found by its name and place); its name goes in the words
	std::string moduleName;
	bool moduleNotFound = false;

	if (count == 0 ? !SelectedObjectOrModule(id, &moduleName, &moduleNotFound) : !host::Selection_SetMember(0, id))
	{
		Answer(moduleNotFound ? "Delete Module's Data: the picked module is not found as an object of the file" : "Delete Module's Data: select an object first");
		return;
	}

	if (count > 1)
	{
		Answer("Delete Module's Data: select just one object (with several selected, which one inteng takes is not shown by its code)");
		return;
	}

	if (moduleName.empty())
	{
		moduleName = ModuleNameOfObjectId(id);
	}

	size_t removed = 0;
	host::ModuleDataResult const result = host::ModuleData_DeleteLinks(open, id, &removed);

	if (result != host::ModuleDataResult::Done)
	{
		Answer(std::string("Delete Module's Data: ") + host::ModuleDataWords(result));
		return;
	}

	LoadTheObjectListAgain();
	Answer((moduleName.empty() ? std::string("Module's data deleted: ") : "Module's data deleted from " + moduleName + ": ") + std::to_string(removed) + " adjacency array" + (removed == 1 ? "" : "s") + " (kept in the editor's bytes until File > Save)");
}

// Merge Objects (FUN_0044a950, menu-reads-5.txt, called from FUN_004452b0 0x445d03): the FIRST selected object's shape takes in each other selected
// object's shape in turn (FUN_00449cf0), and each of those is removed (FUN_0044d160); the selection is empty afterwards. inteng refuses first,
// with its message "Cannot merge objects with morphing ...", when any selected object has a SHPMORPH (the host refuses those too). The host is Vasquez's
// exact SUBSET (shape_merge_edit.h); Melanikus's ruling: it REFUSES when any other object's chunk names the second object (a named deviation,
// carded). With nothing selected inteng's code asserts; with one selected it merges nothing: both are said in words here.
// THE QUESTION FIRST (TB-C1, construction-closeout-frost.md): with more than one object selected inteng asks "Do you want to merge the selected objects?" (FUN_00474a40 at 0x445ce9,
// the words at 0x5cf964, shown by FUN_0057c800(200, 100)); only Yes (3) merges (0x445cfe -> FUN_0044a950), No does nothing.
static void MergeTheSelectedObjectsNow();

void MergeTheSelectedObjects()
{
	OpenLevelFile *const open = LevelObjects_OpenForEdit();
	size_t const count = host::Selection_SetCount();

	if (!open)
	{
		Answer("No level is held to work on");
		return;
	}

	if (count < 2)
	{
		Answer("Merge Objects: select the objects to merge (Shift+click for more): the first one picked keeps the merged shape");
		return;
	}

	DialogConfirm("Do you want to merge the selected objects?", [](bool yes)
	{
		if (yes)
		{
			MergeTheSelectedObjectsNow();
		}
		else
		{
			Answer("Merge Objects: nothing merged");
		}
	});
}

static void MergeTheSelectedObjectsNow()
{
	OpenLevelFile *const open = LevelObjects_OpenForEdit();
	size_t const count = host::Selection_SetCount();

	if (!open || count < 2)
	{
		Answer("Merge Objects: select the objects to merge (Shift+click for more): the first one picked keeps the merged shape");
		return;
	}

	std::vector<std::vector<uint8_t>> ids;

	for (size_t i = 0; i < count; i++)
	{
		std::vector<uint8_t> id(host::kSelectionIdBytes);

		if (!host::Selection_SetMember(i, id.data()))
		{
			Answer("Merge Objects: the selection changed, try again");
			return;
		}

		ids.push_back(id);
	}

	// TB-C8i: every selected object's shape is looked at for morphing data BEFORE anything is merged (FUN_0044a950 0x44a978-0x44aa5c); with any, inteng says
	// "Cannot merge objects with morphing data" (FUN_00474030, the words at 0x5cfbf0, shown by FUN_0057c800(100, 100)) and merges nothing
	for (std::vector<uint8_t> const &id : ids)
	{
		if (host::ShapeEdit_HasMorph(open->Level(), id.data()))
		{
			DialogMessage("Cannot merge objects with morphing data");
			return;
		}
	}

	size_t merged = 0;

	for (size_t i = 1; i < ids.size(); i++)
	{
		std::string why;
		host::ShapeMergeEditResult const result = host::ShapeMergeEdit_Objects(open, ids[0].data(), ids[i].data(), &why);

		if (result != host::ShapeMergeEditResult::Done)
		{
			std::string words = std::string("Merge Objects: ") + host::ShapeMergeEditWords(result);

			if (!why.empty())
			{
				words += " (" + why + ")";
			}

			if (merged > 0)
			{
				words += "; " + std::to_string(merged) + " merged before it";
				host::Selection_Clear();   // the merged ones are gone from the level
				LoadTheObjectListAgain();
				words += "; " + SaveAtIntengsPoint();   // TB-C8j: what was merged is written, as inteng's merge always ends (0x44aba2; inteng refuses no pair)
			}

			Answer(words);
			return;
		}

		merged++;
	}

	host::Selection_Clear();
	LoadTheObjectListAgain();

	// TB-C8j: inteng's merge ends by marking the level changed (DAT_00631264 = 1, 0x44ab98) and leaving the hub, which WRITES THE LEVEL FILE (FUN_004476d0 at 0x44aba2 ->
	// FUN_004719e0), then entering it again (FUN_00447550, 0x44aba7). Before, ours kept the merge in the editor's bytes until a save.
	// the whole leave (LeaveTheHub: the file written, the found list, Module Overlaps and the selection let go of, the camera slot saved) and the start (StartTheHub)
	std::string const saved = LeaveTheHub(false);

	StartTheHub();
	Answer("Merged " + std::to_string(merged) + " object" + (merged == 1 ? "" : "s") + " into the first; " + saved);
}

// ---- THE SHAPE CHOOSER (inteng's screen state 5, FUN_004dd910 enter / FUN_004ddb60 per frame; shape_chooser.h) ----
// Replace shape (0x1d) opens it for the selected placed object: one shape at a time ("Shape '%s'", "Polys %d, Verts %d"), Previous / Next through the list, S for a list pick,
// Return (Exit with shape: the object is given the shape, FUN_004e2e10) and Escape (Exit without shape). The screen's menu (table 0x5e78c8) has the same two exits. OUR LOOK:
// the shape alone in the view, turning as inteng's FUN_0053c4f0 turns it (ShapePreview_Show and its spin, hierarchy_view.cpp), with its text lines; no Show items (All Shapes /
// Sprites / Dynamic Objects: not read). (Added 2026-11-15.)
std::vector<host::ShapeChoice> chooserList;
size_t chooserAt = 0;
static uint8_t chooserObject[host::kSelectionIdBytes];
static std::string chooserWords;   // the status line's words (statusWords points at it)
static size_t chooserBack = 0;   // the screen it was opened from: it goes back there (inteng: FUN_004d68e0, the placement screen)
static std::string createShapeName;     // the shape Create > Choose took (the placement picker's tile), while the name is being asked: the new object's name base
static int32_t createShapeNumber = -1;  // the level's shape of that NUMBER, which the object is made of (2026-11-23); -1: the file is brought in (the picker)
static host::ShapeIdentityRow const *createShapeKnown = nullptr;   // that shape's row in the identity table (a row of the built-in table, never freed), or null: unknown
static std::string createShapeResized;  // when that row was found by the shape's SIZE, not its SHA-256 (shape_resized.h): the picker's words for it, else ""

static size_t ScreenOfTable(const char *table, size_t otherwise)
{
	for (size_t i = 0; i < host::kIntengScreenCount; i++)
	{
		if (strcmp(host::kIntengScreens[i].table, table) == 0)
		{
			return i;
		}
	}

	return otherwise;
}

// THE SCREEN (FUN_004ddb60 every frame): the shape alone in the view (FUN_004dd870 / FUN_004dd6f0 / FUN_0053c4f0: the game's renderer, the identity turn, the camera 2 x the shape's maxx behind it), then FUN_0057b1b0
// writes "S : Select shape from list" at (200, height - 0x3c), "Return : Exit with shape" at (200, height - 0x28), "Escape : Exit without shape" at (200, height - 0x14), "Polys %d, Verts %d" at (10, 0x28) and,
// when the shape names an outside file, "Shape '%s'" at (10, 0x38). Nothing else is on the screen (no status line). Keys: , previous and . next (they wrap), S the list dialog "Select shape" (FUN_004d49e0:
// FUN_00475bf0 then FUN_0057c800), Return exit with the shape, Escape exit without.
static FlyCamera chooserSavedCamera;
static int32_t chooserLastNumber = -1;
int32_t chooserCameraZ = 0;

static void ShapeChooserShow()
{
	chooserText.clear();

	if (!chooserActive || chooserList.empty())
	{
		return;
	}

	host::ShapeChoice const &now = chooserList[chooserAt];

	// The shape the text names, by its place in the game's list (found by the name the game loaded it by). now.number is the FILE's id for it, another numbering, and drew another
	// shape (11-17: "Shape 'Glass01'" over a room piece). A shape the game's list does not hold draws nothing.
	if (!ShapePreview_Show(ShapePreview_PlaceOf(now.gameName.c_str()), &chooserCameraZ))
	{
		chooserCameraZ = -4000;
	}

	LevelView_HideModules(nullptr, 0, true);   // the shape is alone: no module, no placed object
	LevelView_HideObjects(nullptr, 0, true);
}

// Leaves the chooser. With the shape: the selected object is given the chosen shape (host::ShapeReplace_ByNumber, FUN_004e2e10). screen: where the new screen number goes (when
// a menu pick asked), null for a key (the screen is changed here).
// A DIFFERENCE FROM inteng, on purpose: after Replace shape and Escape, inteng's start still calls its replace. Its test (0x4d94e0-0x4d94fd) asks only for the flag, the kept
// object and its kind, and 0x4d9517 hands FUN_004e2e10 the shape DAT_008f4f34, which the Escape set to 0 (0x4de045); FUN_004ff010 then asks that null shape for its SHPEXTFL
// (0x4ff092-0x4ff0ab). Read as an inteng fault (what follows it is not read). Ours replaces nothing on Escape, which is what the row says
static void ShapeChooserLeave(bool withShape, size_t *screen)
{
	std::string words = "Shape Chooser: left without a shape";

	// (Create > With shape > Choose no longer opens this chooser: the placement picker does, shape_picker_screen.h; its shape is handed over by
	// ShapeChooserCreateFromPicker, below)
	if (withShape && chooserActive && !chooserList.empty())
	{
		OpenLevelFile *const open = LevelObjects_OpenForEdit();
		host::ShapeChoice const chosen = chooserList[chooserAt];
		host::ShapeReplaceResult const result = open ? host::ShapeReplace_ByNumber(open, chooserObject, chosen.number) : host::ShapeReplaceResult::BadCall;

		if (result == host::ShapeReplaceResult::Done)
		{
			LoadTheObjectListAgain();
			words = "Shape replaced by '" + chosen.name + "' (kept in the editor's bytes until Mode > Save or Mode > Exit)";
		}
		else
		{
			words = std::string("Replace shape: ") + host::ShapeReplaceWords(result);
		}
	}

	if (chooserActive && !chooserList.empty() && chooserAt < chooserList.size())
	{
		chooserLastNumber = chooserList[chooserAt].number;
	}

	ShapePreview_Close();
	LevelView_HideModules(nullptr, 0, false);
	LevelView_HideObjects(nullptr, 0, false);

	if (theCamera && chooserActive)
	{
		*theCamera = chooserSavedCamera;   // the new object is made at the VIEW'S place, the one it had before the screen
		FlyCamera_Hold(theCamera);
	}

	chooserActive = false;
	chooserText.clear();
	chooserList.clear();

	size_t const back = chooserBack < host::kIntengScreenCount ? chooserBack : host::kIntengHub;

	if (screen)
	{
		*screen = back;
	}
	else if (back != barScreen)
	{
		barScreen = back;

		if (!LoadTheMenus())
		{
			LogString("menus: the bar of screen " + std::to_string(barScreen) + " couldn't be made (editor_bar.cpp), so the editor closed");
			running = false;
			bRunning = false;
		}
	}

	chooserWords = words;
	statusWords = chooserWords.c_str();
}

// THE LEVEL GOES while the chooser is up (CloseTheLevel, before the game's close; the order 2026-11-24, the chooser preview of the reload audit;
// acceptance-shape-chooser-reopen). Its preview is a block of the game's list, which the close resets, and its list holds the level's shape numbers. So the
// chooser is left first, as its Esc leaves it: no shape given, the camera put back, and back on the screen it came from.
void ShapeChooser_LevelGoes()
{
	if (chooserActive)
	{
		ShapeChooserLeave(false, nullptr);
	}
}

static void CreateThePickersObject();

// THE PLACEMENT PICKER'S SHAPE (shape_picker_screen.cpp): the object is made at once, with the editor's automatic name, and follows the mouse until a left click puts it
// down or a right click (or Esc) gives it up (CreateThePickersObject, below; the owner, 2026-11-24: "When I click the shape I want it gets "attached" to my mouse in
// placement "slide" mode ... until I either click it (place it somewhere) or right click it (cancel)", and "Never ask, auto-name"). INTENG DIFFERENCE, NAMED: inteng's
// chooser asked the name ("Name Object", FUN_004d9af0 0x4d9450-0x4d97be) and made the object at the view. number: the level's own shape of that file, by its number; -1:
// the level holds none, so the file is brought in from the folder the lookup order finds it in, judged again then, as Quick-create's Yes does. known: the identity
// table's row of that very shape (null: unknown), so the object is made as the game object its kind says (typed placement, editor_shared.h). resizedWords: how it was known, when by its size
void ShapeChooserCreateFromPicker(std::string const &name, int32_t number, host::ShapeIdentityRow const *known, std::string const &resizedWords)
{
	createShapeName = name;
	createShapeNumber = number;
	createShapeKnown = known;
	createShapeResized = known ? resizedWords : std::string();
	CreateThePickersObject();
}

// what: kChooserStart, kChooserStartCreate, kChooserWith or kChooserWithout. screen: the frame's screen number, changed here when the screen changes.
void ShapeChooserCommand(int32_t what, size_t *screen)
{
	// CREATE > WITH SHAPE > CHOOSE opens THE PLACEMENT PICKER in place of inteng's one-at-a-time chooser (the owner, 2026-11-23: "Grid replaces it"; shape_picker.h):
	// a grid of every shape file the lookup order finds, over the view on this screen. Replace shape (kChooserStart) keeps inteng's chooser, below.
	if (what == kChooserStartCreate)
	{
		if (ShapePickerScreen_Open())
		{
			memset(keyDown, 0, sizeof(keyDown));   // a key held as it opened moves nothing (the picker takes every key while it is open)
		}

		return;
	}

	if (what == kChooserStart)
	{
		OpenLevelFile *const open = LevelObjects_OpenForEdit();
		uint8_t id[host::kSelectionIdBytes] = {};

		if (!open || !LevelObjects_Level() || !SelectedObjectId(id))
		{
			Answer("Replace shape: select a placed object first");
			return;
		}

		if (!host::ShapeChooser_ObjectIsPlaced(LevelObjects_Level(), open, id))
		{
			Answer("Replace shape: only a placed object can be given another shape");
			return;
		}

		if (host::ShapeChooser_List(LevelObjects_Level(), open, &chooserList) == 0)
		{
			Answer("Replace shape: the level holds no outside shapes to choose from");
			return;
		}

		// FUN_004dd910 0x4dda55: the current shape is the list iterator DAT_008f4e90, which is KEPT between uses (it is moved to the list's first only when it stands on the list's end): the screen opens on the shape last
		// looked at, the list's first the first time
		chooserAt = 0;

		for (size_t i = 0; i < chooserList.size(); i++)
		{
			if (chooserList[i].number == chooserLastNumber)
			{
				chooserAt = i;
				break;
			}
		}

		memcpy(chooserObject, id, sizeof(chooserObject));
		chooserBack = *screen;

		if (theCamera)
		{
			chooserSavedCamera = *theCamera;
		}

		CameraPositionSaved(10);   // FUN_004dd910 0x4dd913: FUN_004704d0(10) first (CS-4)

		// FUN_004dd910 0x4dd9b5: no current object (DAT_008f4f3c = 0). INTENG BUG, FIXED (OP-5a, MAPPING-ORDERS section 15): inteng sets it to 0 without the unselect (FUN_004d64a0 / the object's +0x2c),
		// so the old object stays drawn red as selected with nothing current; ours lets it go as Backspace does (OP-82). A flight stops fully as the screen is left (PlacementFlyStop: inteng's half stop at
		// 0x4dd98d-0x4dd9ad, which leaves the arrows moving the hidden object, is the other bug fixed), and the split is taken down (inteng: DAT_008f4f60 = 0 without FUN_004d5d80).
		host::Selection_Clear();
		specialMode.haveCurrent = false;
		placedHierarchyCurrent = -1;
		chooserActive = true;
		*screen = ScreenOfTable("0x5e78c8", *screen);
		memset(keyDown, 0, sizeof(keyDown));
		ShapeChooserShow();
		return;
	}

	if (!chooserActive)
	{
		Answer("Shape Chooser: nothing is being chosen (Replace shape and Create > With shape > Choose in Object Placement open it)");
		return;
	}

	ShapeChooserLeave(what == kChooserWith, screen);
}

bool ShapeChooserKey(WPARAM key)
{
	if (key == kKeyEnter)
	{
		ShapeChooserLeave(true, nullptr);
	}
	else if (key == kKeyEscape)
	{
		ShapeChooserLeave(false, nullptr);
	}
	else if ((key == kKeyComma || key == kKeyPeriod) && !chooserList.empty())
	{
		// the key flags DAT_00d87afc / DAT_00d87afe are the virtual keys 0xbc "," and 0xbe "." (the key-down handler FUN_0058c010 stores a key as DAT_00d87a40 + its code): previous and next, wrapping past the list's ends
		chooserAt = key == kKeyPeriod ? (chooserAt + 1) % chooserList.size() : (chooserAt + chooserList.size() - 1) % chooserList.size();
		ShapeChooserShow();
	}
	else if (key == 'S' && !chooserList.empty())
	{
		// DAT_00d87a93 is 'S' (0x53): FUN_004d49e0, the list dialog "Select shape" over the names; a pick makes that shape the current one
		std::vector<std::string> names;

		for (host::ShapeChoice const &one : chooserList)
		{
			names.push_back(one.name);
		}

		DialogList("Select shape", names, [](int32_t place)
		{
			if (place >= 0 && (size_t)place < chooserList.size())
			{
				chooserAt = (size_t)place;
				ShapeChooserShow();
			}
		});
	}

	return true;   // every key belongs to the chooser while it is open
}

// Create > With shape > Choose, after the shape: a new placed object of that shape is made at the VIEW's place with the view's turn (host::CreateObjectFromShape, the maker,
// the one Quick-create uses), named as Quick-create names one: the first free "<shape><n>" (FUN_004d5620, "%s%d" with a counter from 0; a part's base is its object's name,
// ShapePicker_NameBase). It is made the current object and then follows the surface under the pointer (editor_main.cpp PlacementAttachStart): a left click puts it down there,
// a right click or Esc gives it up, the level put back as it was before it was made (PlacementAttachKeep took it). The object number is inteng's (V-27): the lowest number
// no object has (FUN_004bebc0's first empty slot, given at the save); DAT_00636f4c is the next SHAPE slot, not an object counter.
static void CreateThePickersObject()
{
	OpenLevelFile *const open = LevelObjects_OpenForEdit();
	int32_t matrix[9];

	if (!open || !theCamera || !LevelView_CameraMatrix(matrix))
	{
		Answer("Create: no level is open, or no frame has been drawn yet");
		return;
	}

	int32_t place[3];
	uint8_t newId[host::kSelectionIdBytes] = {};
	std::string autoName;

	ViewFilePlace(place);

	// the chosen shape: the level's own, by its NUMBER (inteng's chooser answers with DAT_00634004[number]: by its file's name, every part of one fragment file is one
	// name, and the file's first part was made; 2026-11-23, office's "Game" made "Aerosol"); or, for a placement picker's file the level doesn't hold
	// (number -1), that file brought in from the folder the lookup order finds it in, judged again now, as Quick-create's Yes does (shape_search.h)
	host::ShapeSearchFolder found;
	bool const bringIn = createShapeNumber < 0;

	if (bringIn)
	{
		std::string searchWhy;
		host::ShapeSearchResult const searched = host::ShapeSearch_Find(host::ShapeSearch_Order(shapeFolderSetting, theGameFolder), createShapeName, &found, &searchWhy);

		if (searched != host::ShapeSearchResult::Found)
		{
			quickCreateWords = createShapeName + ": " + searchWhy;
			statusWords = quickCreateWords.c_str();
			return;
		}

		LogString("Create: " + createShapeName + ".rif from " + found.path);
	}

	// TYPED PLACEMENT (2026-11-23; the owner: "Yes, set the known type"): a shape the identity table knows, by the SHA-256 of its file, is made as the game
	// object its kind says, only ever one of the closed list's, or furniture with its own stock placement (shape_identity.h ShapeIdentity_PlacedWith); any other
	// shape is made static, as before
	host::ShapePlacedWith placedWith;
	bool const typedOne = host::ShapeIdentity_PlacedWith(createShapeKnown, &placedWith);
	host::ObjectStrategyType makeAs;

	makeAs.type = placedWith.type;
	makeAs.extra = placedWith.extra;
	makeAs.mass = placedWith.mass;
	makeAs.integrity = placedWith.integrity;
	makeAs.flags = placedWith.flags;

	// the way back for a give-up: the level as it is now, before the object is made (editor_main.cpp PlacementAttachKeep)
	if (!PlacementAttachKeep())
	{
		Answer("Create: no object was made: the level as it is couldn't be kept to put back if the placement is given up");
		return;
	}

	std::string importWhy;
	host::ObjectMakeResult const result = bringIn ?
		host::CreateObjectFromShape(open, createShapeName.c_str(), place, matrix, newId, &autoName, found.path.c_str(), &importWhy, typedOne ? &makeAs : nullptr) :
		host::CreateObjectFromShapeNumber(open, createShapeNumber, createShapeName.c_str(), place, matrix, newId, &autoName, typedOne ? &makeAs : nullptr);

	if (result != host::ObjectMakeResult::Done)
	{
		PlacementAttachDrop();
		quickCreateWords = createShapeName + ": " + host::ObjectMakeWords(result) + (importWhy.empty() ? "" : " (" + importWhy + ")") +
			(bringIn ? " (its file was in " + found.label + ")" : "");
		statusWords = quickCreateWords.c_str();
		return;
	}

	LoadTheObjectListAgain();
	PutTheNewObjectInPlay();   // OP-26c: in the game's view at once (FUN_004e0ed0 makes it in inteng's scene)
	MakePlacedObjectCurrent(newId);   // FUN_004d64a0 (0x4d97aa): the new object is THE current one (OP-5)

	// which game object it was made as, and why ("placed as health (the game's Type 4 ..."), and where a shape brought in came from, as Quick-create says it
	std::string const shownName = host::ShapePicker_SafeName(autoName);
	std::string const placedAs = host::ShapeIdentity_PlacedAsWords(createShapeKnown) + (createShapeResized.empty() ? "" : "; " + createShapeResized) +   // a resized copy: The words
		(bringIn ? "; its shape " + host::ShapePicker_SafeName(createShapeName) + ".rif came from " + found.label : "") +
		(importWhy.empty() ? std::string() : "; " + importWhy);   // (a picture the file numbered 0: picture_zero.h)

	if (!importWhy.empty())
	{
		LogString("Create: " + importWhy);   // the log keeps it as the status line says it
	}

	if (!PlacementAttachStart(shownName, placedAs))
	{
		// it can't follow the pointer (its box couldn't be read, or the view has no frame of it yet): it stays where it was made, as before the attach
		quickCreateWords = "Object " + shownName + " made at the view (it couldn't follow the pointer); " + placedAs;
		statusWords = quickCreateWords.c_str();
	}
}

// ---- ADJACENT MODULES: Link > Add, Link > Delete, Base > Set Current, Mode > Exit, Base > Show All, Find Not Done (inteng's FUN_00404a20 0x32 / 0x34 / 100 / 10 / 0x66 / 0x68, FUN_004025d0) ----
// The rules are host::AdjacentList's (adjacent_list.h); the write-back (FUN_00404040) is adjacent_write.h's. The module picked is the first of the picked modules (the selection set, as Module Linking's
// are). The list is put into the current module's ADJMDLEP when another module is made current, at Find Not Done and at Exit (the three places inteng calls FUN_00404040), only when it was changed;
// then its entries are worked out with the "modules don't touch" questions and the level file is written (0x404511; AD-6a, WriteTheAdjacentListThen). (Added 2026-11-15.)
std::unique_ptr<host::AdjacentList> adjacentList;
bool adjacentShowAllPaint = false;   // showAllModules / showAllColours hold the Adjacent Modules screen's Show All (blue: has an ADJMDLEP, white: none)
static std::string adjacentWriteWords;      // what the last write-back did, for the answers
bool adjacentExitHeld = false;              // Exit's write-back is asking its questions: RunAction keeps the screen until the last answer (AD-6a)
bool adjacentExitRefused = false;           // Exit's write-back was refused (the answer says why): RunAction keeps the screen
static std::string adjacentExitWords;       // what that write-back did, for the words of the Exit run again after the answers

// FUN_00404040: the list of the current module goes into the level when it was changed, then (0x404361-0x4044a6) each of its entries is worked out again, asking "Warning adjacent
// modules don't touch" for a pair that doesn't touch (StartEntryRecalc kept to the module; a Yes takes that entry out), then the level file is written (FUN_004719e0 at 0x404511, on the
// empty list's way too). then(true) when there is nothing more to do: at once when nothing was to be written or nothing asked, after the last answer otherwise; then(false) when the list
// could not be written (the answer says why and the list stays, so a later Set Current / Exit tries again). INTENG BUG, FIXED (NAMED, adjacent_write.h): only the entry answered Yes
// goes, not every later one. (The questions and the save added 2026-11-17, AD-6a of reassess/adjacent-closeout-dietrich.md; until then nothing was asked and
// the data was kept in the editor's bytes until Save a copy.)
void WriteTheAdjacentListThen(std::function<void(bool)> const &then, bool keepChanged)
{
	adjacentWriteWords.clear();

	if (!adjacentList || adjacentList->Current() < 0 || !adjacentList->Changed())
	{
		then(true);
		return;
	}

	OpenLevelFile *const open = LevelObjects_OpenForEdit();

	// (a refusal's words are kept too, for a caller that says them elsewhere: the window's close, AdjacentModules_Holder)
	if (!open)
	{
		adjacentWriteWords = "No level is held to work on";
		Answer(adjacentWriteWords);
		then(false);
		return;
	}

	int32_t const current = adjacentList->Current();
	host::AdjacentWriteCounts counts;
	host::AdjacentWriteResult const result = host::AdjacentWriteBack(open, current, adjacentList->Members(), &counts, false);

	if (result != host::AdjacentWriteResult::Done)
	{
		adjacentWriteWords = std::string("Adjacent modules of ") + ModuleNameOfIndex(current) + " not written: " + host::AdjacentWriteWords(result);
		Answer(adjacentWriteWords);
		then(false);
		return;
	}

	// FUN_00404040 never clears DAT_0060677c (only Set Current 0x4026ab / 0x4026cc and the Find Not Done row 0x4052e4 do): after Find Not Done's write the list stays changed
	// (keepChanged), so a later Exit / Set Current / Find Not Done writes it again and asks again (AD-6a-2)
	if (!keepChanged)
	{
		adjacentList->MarkWritten();
	}

	if (counts.removed)
	{
		// the empty list (0x4040b8 -> 0x4044ed): the chunk taken out, no entry to work out, then the same save (0x404511)
		std::string const saved = SaveAtIntengsPoint();

		adjacentWriteWords = "the module's adjacent-module chunk was taken out (the list is empty); " + saved;
		then(true);
		return;
	}

	std::string const made = std::to_string(counts.entries) + " adjacent modules written (" + std::to_string(counts.kept) + " kept as they were, " + std::to_string(counts.made) + " new)";
	bool const started = StartEntryRecalc("Adjacent modules of " + ModuleNameOfIndex(current), [made, then](std::string const &words)
	{
		const std::string saved = SaveAtIntengsPoint();   // const first: Snyk Code's parser skips the whole file on "std::string const" in a lambda given to a call

		adjacentWriteWords = made + "; " + words + "; " + saved;
		then(true);
	}, current);

	if (!started)
	{
		adjacentWriteWords = made + "; the entry points were not worked out; " + SaveAtIntengsPoint();
		then(true);
	}
}

// WHAT ADJACENT MODULES HOLDS FOR THE WINDOW'S CLOSE (level_holders.h): the current module's list, changed and not yet put into the level (that happens only at Set Current,
// Find Not Done and Exit). Its write is the one those three use (WriteTheAdjacentListThen, its "modules don't touch" questions included), so the close's Yes writes the
// list as Exit does; a refusal keeps the editor open with the write's own words. After Find Not Done the list stays marked changed, as inteng's (AD-6a-2), so the close
// asks for it again then, as Exit would write it again
host::LevelHolder AdjacentModules_Holder()
{
	host::LevelHolder row;

	row.who = "Adjacent Modules";
	row.holds = [](std::string *what)
	{
		if (!adjacentList || adjacentList->Current() < 0 || !adjacentList->Changed())
		{
			return false;
		}

		if (what)
		{
			*what = "the adjacent modules of " + ModuleNameOfIndex(adjacentList->Current());
		}

		return true;
	};
	row.write = [](host::LevelHolderDone const &then)
	{
		WriteTheAdjacentListThen([then](bool ok)
		{
			then(ok, ok ? std::string() : adjacentWriteWords);
		});
	};

	return row;
}

// Show All (0x66, FUN_00404a20 0x4c: every module with a record is painted, blue when its MODULEDT holds an ADJMDLEP and white when it does not; read as the chunk's presence). It stays until the next
// Add / Delete / Set Current, whose repaint (FUN_004046b0) paints everything white and then the current module and its list again.
static void AdjacentShowAll()
{
	OpenLevelFile *const open = LevelObjects_OpenForEdit();

	if (!open || !open->Level())
	{
		Answer("Show All: no level is open");
		return;
	}

	std::vector<host::ModuleSnapshot> snapshots;
	std::map<int32_t, int32_t> numbers;

	if (host::ReadModuleSnapshots(open, &snapshots) != host::ObjectEditResult::Done)
	{
		Answer("Show All: the modules could not be read");
		return;
	}

	host::GameModuleNumbers(open->Level(), &numbers);
	showAllModules.clear();
	showAllColours.clear();

	size_t with = 0;
	size_t without = 0;

	for (host::ModuleSnapshot const &one : snapshots)
	{
		auto const found = numbers.find(one.index);

		if (!one.module || found == numbers.end() || showAllModules.size() >= kLevelViewMostSelected)
		{
			continue;
		}

		showAllModules.push_back(found->second);
		showAllColours.push_back(one.hasAdjacency ? 0xFF0000FFu : 0xFFFFFFFFu);
		with += one.hasAdjacency ? 1 : 0;
		without += one.hasAdjacency ? 0 : 1;
	}

	adjacentShowAllPaint = true;

	static std::string words;

	// (the counts say their verbs: "1 module has", "2 modules have", "1 has none", "2 have none")
	words = "Show All: " + std::to_string(with) + (with == 1 ? " module has" : " modules have") + " adjacent modules (blue), " + std::to_string(without) + (without == 1 ? " has none (white)" : " have none (white)");
	statusWords = words.c_str();
}

static void AdjacentLetGoOfShowAll()
{
	if (adjacentShowAllPaint)
	{
		showAllModules.clear();
		showAllColours.clear();
		adjacentShowAllPaint = false;
	}
}

// FUN_004045b0 + the current module's set-up (FUN_004025d0's second half; the Find Not Done row's 0x40522b-0x4052e4): the module's own list is loaded from the level (a module with no
// adjacency chunk has no list, and is still made the current one), the pick cleared, the list unchanged
static void MakeTheModuleCurrent(int32_t pick, std::string const &written)
{
	OpenLevelFile *const open = LevelObjects_OpenForEdit();

	if (!open)
	{
		Answer("No level is held to work on");
		return;
	}

	host::LevelStore const store(open);   // made now: a write-back may have made a new image
	std::vector<int32_t> entries;

	host::AdjacentModulesOf(LevelObjects_Level(), &store, pick, &entries);
	adjacentList->SetCurrent(pick, entries);
	host::Selection_Clear();
	Answer("Current module: " + ModuleNameOfIndex(pick) + " (" + std::to_string(adjacentList->Members().size()) + " adjacent modules)" + (written.empty() ? std::string() : "; the one before: " + written));
}

// The scenario's base-gone (editor_main.cpp kHarnessBaseGone): the screen's base is made a module the level has not, with a change in its list, so the screen's write-back is refused
std::string HarnessMakeTheBaseGone()
{
	int32_t const gone = 1000000;

	if (OnModuleLinkingScreen())
	{
		linkTree.reset(new host::LinkTree(gone));
		linkTree->MarkChanged();
		return "Module Linking: the current module is " + std::to_string((long long)gone) + ", which the level has not, and its links are changed";
	}

	if (OnAdjacentModulesScreen())
	{
		if (!adjacentList)
		{
			adjacentList.reset(new host::AdjacentList());
		}

		adjacentList->SetCurrent(gone, std::vector<int32_t>());
		adjacentList->Add(gone + 1);
		return "Adjacent Modules: the base is " + std::to_string((long long)gone) + ", which the level has not, and its list is changed";
	}

	return "not on Module Linking or Adjacent Modules";
}


// Find Not Done's row (FUN_00404a20 0x40522b-0x4052e4): the module picked in the list is made current WITHOUT writing the list of the one before (inteng's row does not go through
// FUN_004025d0: Find Not Done wrote it already, and the row clears the changed mark, 0x4052e4) (AD-6a-2)
void AdjacentMakeCurrentFromList()
{
	if (!adjacentList)
	{
		adjacentList.reset(new host::AdjacentList());
	}

	AdjacentLetGoOfShowAll();   // the row repaints (FUN_004046b0)

	std::vector<int32_t> const picked = PickedModules();

	if (!picked.empty())
	{
		MakeTheModuleCurrent(picked[0], std::string());
	}
}

// THE LEVEL OPENED AGAIN (LevelReopen_Open): the list and its base are let go of, as an entry of the screen lets them go (below). A kept module number is no identity once its
// level has gone, and the base stood on the next open as the module of that number. A CHANGED list never reaches here: it holds the level, so the reopen waits on it
// (AdjacentModules_Holder); an unchanged one holds nothing to write and goes
void AdjacentModules_LevelGoes()
{
	adjacentList.reset(new host::AdjacentList());
	adjacentExitHeld = false;
	adjacentExitRefused = false;
}

// Adjacent Modules is entered (FUN_00404780 0x40484f-0x4048e7): no base, nothing selected, the list emptied. What the last way out left (a refused Exit kept the base and the changed list)
// is let go of
void AdjacentModulesEntered()
{
	adjacentList.reset(new host::AdjacentList());
	adjacentExitHeld = false;
	adjacentExitRefused = false;
	host::Selection_Clear();
}

void AdjacentEdit(int32_t what)
{
	if (!adjacentList)
	{
		adjacentList.reset(new host::AdjacentList());
	}

	if (what == kAdjShowAll)
	{
		AdjacentShowAll();
		return;
	}

	if (what == kAdjViewDistance)
	{
		adjacentViewDistanceOn = !adjacentViewDistanceOn;
		viewWords = adjacentViewDistanceOn ? "View Distance :" + std::to_string(viewDistance / 500000) + " (J and M change it)" : std::string("View distance: off");
		statusWords = viewWords.c_str();
		return;
	}

	if (what == kAdjExit)
	{
		// Exit (command 10): FUN_00404040, then FUN_004049d0 lets go of the screen's state, then the hub (FUN_00447550). The item has already gone to the hub. When the write-back asks its
		// questions (AD-6a), inteng is still on Adjacent Modules: adjacentExitHeld makes RunAction keep the screen, and after the last answer the Exit item is run again, now with nothing
		// left to write, so it leaves as an Exit with nothing to write does (its words kept in adjacentExitWords).
		AdjacentLetGoOfShowAll();

		std::shared_ptr<bool> const answered = std::make_shared<bool>(false), waiting = std::make_shared<bool>(false);

		adjacentExitHeld = false;
		WriteTheAdjacentListThen([answered, waiting](bool ok)
		{
			*answered = true;

			if (!ok)
			{
				adjacentExitRefused = true;   // a refused write keeps the screen, with the refusal's words (WriteTheAdjacentListThen said them): our rule, as the questions keep it
				return;
			}

			if (*waiting)
			{
				const int32_t exitItem = BarActionOfCommand(0xa);   // const first: Snyk Code's parser (a lambda given to a call)

				adjacentExitWords = adjacentWriteWords;
				adjacentExitHeld = false;

				if (exitItem)
				{
					RunAction(exitItem);
				}

				return;
			}

			const std::string done = adjacentWriteWords.empty() ? adjacentExitWords : adjacentWriteWords;

			adjacentExitWords.clear();
			adjacentList->Clear();
			adjacentBoo.clear();
			host::Selection_Clear();
			Answer(done.empty() ? std::string("Adjacent Modules left") : "Adjacent Modules left: " + done);
		});

		if (!*answered)
		{
			*waiting = true;
			adjacentExitHeld = true;
		}

		return;
	}

	AdjacentLetGoOfShowAll();   // Add, Delete and Set Current all repaint (FUN_004046b0)

	std::vector<int32_t> const picked = PickedModules();
	int32_t const pick = picked.empty() ? -1 : picked[0];

	if (what == kAdjSetCurrent)
	{
		if (pick < 0)
		{
			Answer("Set Current: pick a module first (click it)");
			return;
		}

		if (!LevelObjects_OpenForEdit())
		{
			Answer("No level is held to work on");
			return;
		}

		// FUN_004025d0 writes the list of the module that WAS current first (with its questions, AD-6a); the pick is made current once that is done
		WriteTheAdjacentListThen([pick](bool ok)
		{
			if (ok)
			{
				MakeTheModuleCurrent(pick, adjacentWriteWords);
			}
		});
		return;
	}

	if (what == kAdjAdd)
	{
		switch (adjacentList->Add(pick))
		{
			case host::AdjacentAdd::Added:
				host::Selection_Clear();
				Answer("Add: " + ModuleNameOfIndex(pick) + " is adjacent to " + ModuleNameOfIndex(adjacentList->Current()) + " now (written into the level at Set Current, Find Not Done or Exit)");
				break;
			case host::AdjacentAdd::NoCurrent:
				Answer("Add: make a module the current one first (Set Current)");
				break;
			case host::AdjacentAdd::NoPick:
				Answer("Add: pick a module first (click it)");
				break;
			case host::AdjacentAdd::IsCurrent:
				Answer("Add: that is the current module");
				break;
			case host::AdjacentAdd::AlreadyThere:
				Answer("Add: that module is on the list already");
				break;
		}

		return;
	}

	if (what == kAdjDelete)
	{
		if (adjacentList->Delete(pick) == host::AdjacentDelete::Deleted)
		{
			host::Selection_Clear();
			adjacentBoo = "BOO!";   // FUN_0057b1b0(DAT_0060674c, 10, 0x50, "BOO!") at 0x404cbc
			Answer("Delete: " + ModuleNameOfIndex(pick) + " is not adjacent any more (written into the level at Set Current, Find Not Done or Exit)");
		}
		else
		{
			Answer("Delete: pick a module that is on the list");
		}
	}
}

// A module made the current one (Set Current: FUN_004c1a90 0x4c2377-0x4c2959; the follow: FUN_004c96f0 0x4c975c-0x4c9766, FUN_004c10c0(i, 0, 1) then +0x18 = 0): the links of the one
// that was current are written first when it was changed, the module's are loaded from its VMDARRAY, and its tree ends with changed = 0 (a module only looked at is not written when it
// is left). The picks are not touched here. False when the old links could not be written (nothing then changes).
bool LinkMakeCurrent(int32_t module)
{
	if (!WriteTheLinks())
	{
		return false;
	}

	std::set<int32_t> modules;
	std::vector<host::LinkItem> items;

	host::ModuleIndexes(LevelObjects_Level(), &modules);
	linkTree.reset(new host::LinkTree(module));

	if (host::ReadModuleLinks(LevelObjects_Level(), module, &items))
	{
		std::string reason;

		if (!linkTree->Load(items.data(), (int)items.size(), [&modules](int32_t index) { return modules.count(index) != 0; }, &reason))
		{
			// a list that is not sound is not made current and is not written: the module keeps what the level holds
			linkTree.reset();
			Answer("Module " + ModuleNameOfIndex(module) + ": its list of links is not sound (" + reason + "), so it is not made current and nothing of it is written");
			return false;
		}
	}

	// changed = 0 (0x4c2959 / 0x4c9766, row ML-M-19). (Until 2026-11-16 this marked it changed, citing FUN_004c10c0 0x4c14df, which Set Current does not call.)
	linkTree->ClearChanged();
	return true;
}

// Set Current (command 0xc8): the first picked module becomes the current one (LinkMakeCurrent), and the picks are let go of. (The picks are object indexes, the same after the level is swapped.)
void LinkSetCurrent()
{
	// S / Set Current turns Shift+S's follow OFF first (DAT_00704384 = 0, FUN_004c1a90 0x4c2314-0x4c2322), with picks or without (row ML-M-19, the review R2)
	LinkFollowOff();

	std::vector<int32_t> const picked = PickedModules();

	if (picked.empty())
	{
		Answer("Set Current: pick a module first (click it, Shift+click for more)");
		return;
	}

	OpenLevelFile *const open = LevelObjects_OpenForEdit();
	LevelIdentity const before = open ? open->Identity() : LevelIdentity();

	if (!LinkMakeCurrent(picked[0]))
	{
		return;
	}

	// 0x4c2604-0x4c2634: the old current tree, changed, was written into the level, and then the level FILE (FUN_004719e0)
	std::string const saved = open && open->Level() && LevelMoved(before, open->Identity()) ? SaveAtIntengsPoint() : std::string();

	LinkPicksLetGo();
	Answer("Current module: " + ModuleNameOfIndex(picked[0]) + " (" + std::to_string(linkTree->Count()) + " links)" + (saved.empty() ? std::string() : "; " + saved));
}

// AutoLink > Add Reverse Links: Module (0x12c, FUN_004c86b0 with the picked modules) and Environment (0x12d, FUN_004c86b0(0): every module). The rules and what
// is named are in reverse_links.h; here the current module's links are written first (the first make-current does that) and the current module is made
// current again at the end (0x4c88e9). Then the level FILE is written (FUN_004719e0 at 0x4c8903; SaveAtIntengsPoint).
// Returns the words of why it could not be (a list that is not sound is not loaded), else an empty string.
std::string MakeTheCurrentModuleCurrentAgain(int32_t current)
{
	// the module that was current is made current again: its tree is loaded from what was written
	linkTree.reset();

	if (current >= 0)
	{
		std::set<int32_t> modules;
		std::vector<host::LinkItem> items;

		host::ModuleIndexes(LevelObjects_Level(), &modules);
		linkTree.reset(new host::LinkTree(current));

		if (host::ReadModuleLinks(LevelObjects_Level(), current, &items))
		{
			std::string reason;

			if (!linkTree->Load(items.data(), (int)items.size(), [&modules](int32_t index) { return modules.count(index) != 0; }, &reason))
			{
				linkTree.reset();
				return "module " + ModuleNameOfIndex(current) + ": its list of links is not sound (" + reason + "), so it is not the current module";
			}
		}

		linkTree->MarkChanged();
	}

	return std::string();
}

void AddReverseLinksCommand(bool all)
{
	OpenLevelFile *const open = LevelObjects_OpenForEdit();

	if (!open || !LevelObjects_Level())
	{
		Answer("No level is held to work on");
		return;
	}

	std::vector<int32_t> picked;

	if (!all)
	{
		picked = PickedModules();

		if (picked.empty())
		{
			Answer("Add Reverse Links: pick modules first (click, Shift+click for more)");
			return;
		}
	}

	int32_t const current = linkTree ? linkTree->RootModule() : -1;

	if (!WriteTheLinks())
	{
		return;
	}

	host::ReverseLinksCounts counts;
	std::string why;
	host::ReverseLinksResult const result = host::AddReverseLinks(open, all ? nullptr : &picked, &counts, &why);

	if (result != host::ReverseLinksResult::Done)
	{
		Answer(std::string("Add Reverse Links: ") + host::ReverseLinksWords(result) + (why.empty() ? std::string() : " (" + why + ")"));
		LoadTheObjectListAgain();
		return;
	}

	std::string const notCurrent = MakeTheCurrentModuleCurrentAgain(current);
	LoadTheObjectListAgain();

	std::string const saved = SaveAtIntengsPoint();   // FUN_004c86b0's end, 0x4c8903: the level FILE written

	Answer("Add Reverse Links: " + std::to_string(counts.walked) + " modules walked, " + std::to_string(counts.linksAdded) + " links added in " + std::to_string(counts.changed) + " modules" +
		(counts.skipped > 0 ? ", " + std::to_string(counts.skipped) + " with no module data skipped (inteng makes it)" : std::string()) +
		(counts.pathsCut > 0 ? ", " + std::to_string(counts.pathsCut) + " paths put in only as far as a list may nest (" + std::to_string(host::kLinkMostNesting) + ")" : std::string()) + "; " + saved +
		(notCurrent.empty() ? std::string() : "; " + notCurrent));
}

// AutoLink > Module (0xa1), Environment (0xa2), Module (delete old) (0xa5), Environment (delete old) (0xa6): FUN_004c8930 (a copy of the picks, or 0 for every module; delete old 0 or 1),
// run by host::AutoLinkRunner (autolink_runner.h: the pictures on a worker thread, the trees written by the frame; rows ML-A-1..7). The current module's links are written first; the
// display (the autolink_show_draw.h) shows "Right click to cancel", the counter and the pictures; AutoLinkFrame steps the run each frame; at its end every tree is written and the module
// that was current is made current again (FUN_004c8930 0x4c8aa5-0x4c8ad2). The visibility distance is the one Set Visibility holds. NAMED (the owner's ruling): the view goes on while it
// runs; the link commands are refused until it ends (inteng held the program).
// Module Linking's start takes out every link that names no module (FUN_004c90c0 at 0x4c3a15, module_links_clean.h, row ML-E-12): a link to a placed object or to an object the level no
// longer has, with the branch numbers renumbered; with anything changed the object list is drawn again (FUN_004719e0, 0x4c9338). inteng says nothing: nor does this.
void ModuleLinkingCleanTheLinks()
{
	OpenLevelFile *const open = LevelObjects_OpenForEdit();

	if (!open || !LevelObjects_Level())
	{
		return;
	}

	host::ModuleLinksCleaned done;
	std::string why;

	if (!host::ModuleLinks_CleanLevel(open, &done, &why))
	{
		printf("AVP_OpenInteng: Module Linking's start could not take out the links that name no module: %s\n", why.c_str());
		fflush(stdout);
	}

	if (done.modules > 0)
	{
		LoadTheObjectListAgain();
		SaveAtIntengsPoint();   // FUN_004719e0 at 0x4c9338: anything dropped, the level FILE written
	}
}

host::AutoLinkRunner autoLinkRun;
int32_t autoLinkKept = -1;   // the module current when the run began (FUN_004c8930's local: made current again at the end)

// A new level opened in the same sitting (level_reopen.h): the module kept is the level before's, so it is forgotten. Called only when no run is going.
void AutoLink_ForgetLevel()
{
	autoLinkKept = -1;
}
bool autoLinkFromFile = false;   // the run is Load from file's (FUN_004c8be0): the last module done stays current
static bool autoLinkDeleteOld = false;  // the run began with the modules' links thrown away (Module / Environment (delete old)), for the end's words
std::string autoLinkFileWords;   // what Load from file's start found in the module file (records that name no module, or one that moved), for the end's words

bool AutoLinkRunning()
{
	return autoLinkRun.Running();
}

void AutoLinkCommand(bool all, bool deleteOld)
{
	OpenLevelFile *const open = LevelObjects_OpenForEdit();

	if (!open || !LevelObjects_Level())
	{
		Answer("No level is held to work on");
		return;
	}

	if (autoLinkRun.Running() || DeleteLinksRunning())
	{
		Answer("AutoLink is running: right click to cancel");
		return;
	}

	std::vector<int32_t> picked;

	if (!all)
	{
		picked = PickedModules();

		if (picked.empty())
		{
			Answer("AutoLink: pick modules first (click, Shift+click for more)");
			return;
		}
	}

	autoLinkFromFile = false;

	int32_t const current = linkTree ? linkTree->RootModule() : -1;

	if (!WriteTheLinks())
	{
		return;
	}

	std::string why;

	if (!autoLinkRun.Start(open, all ? nullptr : &picked, deleteOld, local_scale > 0.0 ? local_scale : 1.0, visibleDistance, &why))
	{
		Answer("AutoLink: " + why);
		return;
	}

	autoLinkKept = current;
	autoLinkDeleteOld = deleteOld;
	linkTree.reset();   // inteng's current module is the one in hand while the run goes (DAT_00704374); ours are the run's own trees until the end
	CameraPositionSaved(10);   // FUN_004704d0(10) at 0x4c8961, once the setup said yes: the camera in slot 10 and "Camera position saved" (camera-saved-vasquez.md CS-13)
	AutoLinkShow_Begin(host::kAutoLinkWordsY);   // "Right click to cancel" at (200, 220), 0x4c8977
	Answer("AutoLink: running (right click to cancel)");
}

// The run's frame: a right press cancels it (read before each module, 0x4c899c), the posted modules and pictures are put into the trees and on the display, and at its end the trees are
// written and the kept module made current again
void AutoLinkFrame()
{
	if (!autoLinkRun.Running())
	{
		return;
	}

	if (AutoLinkShow_Cancelled())
	{
		autoLinkRun.Cancel();
	}

	host::AutoLinkRunner::Frame frame;

	autoLinkRun.Step(LevelObjects_OpenForEdit(), &frame);

	for (int32_t const record : frame.counters)
	{
		AutoLinkShow_Counter(record);   // "%03d" at (230, 180), 0x4c8a20
	}

	for (std::vector<uint32_t> const &picture : frame.pictures)
	{
		AutoLinkShow_Picture(picture);
	}

	if (!frame.finished)
	{
		return;
	}

	host::AutoLinkRunCounts counts;
	std::string why;
	host::AutoLinkResult const result = autoLinkRun.End(LevelObjects_OpenForEdit(), &counts, &why);

	AutoLinkShow_End();

	// AutoLink makes the module that was current current again (FUN_004c10c0(kept, 0, 0), 0x4c8abc); Load from file does not (FUN_004c8be0 0x4c908e-0x4c90af): its last module stays
	std::string const notCurrent = MakeTheCurrentModuleCurrentAgain(autoLinkFromFile ? counts.lastObject : autoLinkKept);

	if (!notCurrent.empty())
	{
		why += (why.empty() ? std::string() : "; ") + notCurrent;
	}

	LoadTheObjectListAgain();                          // FUN_004719e0, 0x4c8acd / 0x4c909d
	autoLinkKept = -1;

	char const *const name = autoLinkFromFile ? "Load from file: " : "AutoLink: ";

	if (result != host::AutoLinkResult::Done)
	{
		Answer(std::string(name) + host::AutoLinkWords(result) + (why.empty() ? std::string() : " (" + why + ")"));
		return;
	}

	// FUN_004719e0 at 0x4c8acd (AutoLink) / 0x4c909d (Load from file): the level FILE is written, as inteng's run always ends
	std::string const saved = SaveAtIntengsPoint();

	if (autoLinkFromFile)
	{
		Answer("Load from file: " + std::to_string(counts.modules) + " views drawn" + autoLinkFileWords + ", " + std::to_string(counts.pictures) + " pictures, " +
			std::to_string(counts.linksAdded) + " links added, " + std::to_string(counts.written) + " modules written" + (why.empty() ? std::string() : " (" + why + ")") + "; " + saved);
		return;
	}

	// "0 links added" is true when every module the pictures saw is in the module's links already: AutoLink (not "delete old") keeps the links a module has and adds only new ones (FUN_004c10c0(i, 0, 0)
	// reads them first). The owner read it as wrong (Genshd1 SHED06, 11-17: its 20 links kept, none new; Module (delete old) gives 16 added and 16 links), so the words say why
	bool const nothingNew = counts.linksAdded == 0 && !autoLinkDeleteOld && counts.pictures > 0;

	Answer("AutoLink: " + std::to_string(counts.modules) + " modules run, " + std::to_string(counts.pictures) + " pictures, " + std::to_string(counts.linksAdded) + " links added" +
		(nothingNew ? std::string(" (every module seen was linked already; the links there are kept)") : std::string()) + ", " + std::to_string(counts.written) + " modules written" + (counts.badPictures > 0 ? ", " + std::to_string(counts.badPictures) + " pictures with an unexpected colour" : std::string()) +
		(counts.skipped > 0 ? ", " + std::to_string(counts.skipped) + " with no module data skipped" : std::string()) + (why.empty() ? std::string() : " (" + why + ")") + "; " + saved);
}

// Waypoint mode's command (waypoint_mode.h): the module picked in the view is the one the mode works with; what it says goes on the status line; a menu page it asks for is shown on
// both bars; the screen is left when it says so; a level it swapped is made again for the object list.
// ---- ENTRY POINT MARKERS and Fly (entry_markers.h): the markers of the picked AI module are drawn as small orange cubes in the 3D view (FUN_00588260); a click on one picks it (it turns cyan); Fly (0x25 or F) lets the
// movement keys move it instead of the camera ("Moving Entry Point"); turned off, or when another is picked or the screen is left, its new place is written back (FUN_0058a6b0). NAMED: the click picks the marker nearest
// the line the click makes (light_pick.h's rule: inteng picks the marker's box with the game's object pick); the camera's turn and look are not given to the marker (it moves, it does not turn).
static int32_t entryMarkersOf = -2;          // the module (an object index) the markers are of, -2 for none made yet
static LevelIdentity entryMarkersOn;   // which open, and which swap of it (level_file.h), the markers were made from; none: made again
static bool entryRecalcAsking = false;       // Recalculate all is asking its questions: FUN_00588770 let the markers go first, FUN_00588260 makes them again at the end
static std::string entryWords;

static int32_t EntryMarkerModule()
{
	host::Selected const picked = host::Selection_Get();
	OpenLevelFile *const open = LevelObjects_OpenForEdit();
	int32_t index = -1;
	uint8_t id[8];

	if (picked.kind == host::SelectedKind::Module && open && open->Level() && ModuleObject(open, picked.moduleIndex, id) && host::ModuleIndexOfId(open->Level(), id, &index))
	{
		return index;
	}

	// a module picked by its object (the harness's pick-module, the object list)
	if (picked.kind == host::SelectedKind::Object && open && open->Level() && host::ModuleIndexOfId(open->Level(), picked.objectId, &index))
	{
		return index;
	}

	if (waypointMode.CurrentModule() >= 0)
	{
		return waypointMode.CurrentModule();
	}

	return -1;
}

// The markers made again when the module picked or the level changed (FUN_00588260 is called by the pick and by Recalculate all)
void RefreshTheEntryMarkers()
{
	OpenLevelFile *const open = LevelObjects_OpenForEdit();
	bool const wanted = barScreen < host::kIntengScreenCount && strcmp(host::kIntengScreens[barScreen].name, "Waypoint") == 0 && waypointMode.Mode() == 0 && open && open->Level();

	if (entryRecalcAsking)
	{
		entryMarkers.clear();
		entryMarkerPicked = -1;
		return;
	}

	if (!wanted)
	{
		if (entryFlying)
		{
			StopFlyingTheEntryPoint("the screen is left");
		}

		entryMarkers.clear();
		entryMarkersOf = -2;
		entryMarkerPicked = -1;
		return;
	}

	int32_t const module = EntryMarkerModule();

	if (module == entryMarkersOf && SameLevel(entryMarkersOn, open->Identity()))
	{
		return;
	}

	if (entryFlying)
	{
		StopFlyingTheEntryPoint("another module was picked");
	}

	// THE MOUSE GIZMO (ours): the same module's markers made again after a write that was not the Fly's (whose stop forces this by forgetting the level, as before) keep the marker picked,
	// by its place in the list: the list is the same entries in the same order (EntryMarkers_Of), so the gizmo stays on the marker it moved. NAMED: inteng had no gizmo.
	int const keepPicked = module == entryMarkersOf && entryMarkersOn.open != 0 ? entryMarkerPicked : -1;

	entryMarkersOf = module;
	entryMarkersOn = open->Identity();
	entryMarkerPicked = -1;
	entryMarkers.clear();

	if (module >= 0)
	{
		host::EntryMarkers_Of(open, module, &entryMarkers);
	}

	if (keepPicked >= 0 && (size_t)keepPicked < entryMarkers.size())
	{
		entryMarkerPicked = keepPicked;
	}
}

// THE MOUSE GIZMO's entry point (gizmo_screen.h; gizmo_sources.cpp has the other screens'): the marker picked, by the module the markers are of and its place in their list
// (movable_entry_point.cpp); none while Fly moves it, or when no marker is picked
static host::MovableRef EntryPointSource()
{
	host::MovableRef ref;

	if (entryFlying || entryMarkersOf < 0 || entryMarkerPicked < 0 || (size_t)entryMarkerPicked >= entryMarkers.size())
	{
		return ref;
	}

	ref.kind = host::MovableKind::EntryPoint;
	ref.module = entryMarkersOf;
	ref.number = entryMarkerPicked;
	return ref;
}

static bool const entryPointGivenToTheGizmo = (GizmoScreen_UseRefSource("Waypoint", &EntryPointSource), true);

// The marker's place in the game's world (millimetres) and the cube's twelve edges there
void EntryMarkerLines(std::vector<host::TrackLine> *lines)
{
	double const scale = local_scale > 0.0 ? local_scale : 1.0;

	for (size_t i = 0; i < entryMarkers.size(); i++)
	{
		int32_t const place[3] = { entryMarkers[i].point[0], entryMarkers[i].point[1], entryMarkers[i].point[2] };
		bool const flyingThis = entryFlying && (int)i == entryMarkerPicked;
		int32_t centre[3];

		for (int a = 0; a < 3; a++)
		{
			centre[a] = (int32_t)(((double)(flyingThis ? entryFlyPlace[a] : place[a])) * scale);
		}

		int32_t const half = (int32_t)(host::kEntryMarkerHalf * scale);
		uint32_t const colour = (int)i == entryMarkerPicked ? 0xFF40FFFFu : 0xFFFF7F00u;   // cyan when picked (inteng 0x7eff80 + 0xff), orange (0xff7e05 + 0xfb)

		for (int axis = 0; axis < 3; axis++)
		{
			int const u = (axis + 1) % 3, v = (axis + 2) % 3;

			for (int corner = 0; corner < 4; corner++)
			{
				host::TrackLine line;

				line.colour = colour;

				for (int a = 0; a < 3; a++)
				{
					line.from[a] = centre[a];
					line.to[a] = centre[a];
				}

				line.from[axis] = centre[axis] - half;
				line.to[axis] = centre[axis] + half;
				line.from[u] = line.to[u] = centre[u] + ((corner & 1) ? half : -half);
				line.from[v] = line.to[v] = centre[v] + ((corner & 2) ? half : -half);
				lines->push_back(line);
			}
		}
	}
}

// THE LIGHT MARKERS (FUN_004b2590, the descriptor at 0x5e1c28): every light has a marker object of the editor's own shape 2 (the table at 0x5e1138: five points, the apex at the light's place and the square base 107951 memory units behind it along the
// light's direction, +-24650 / 24371 across; five flat polygons of colours 0x0080ff, 0x00c800, 0x008000, 0x000080 for the four sides and 0x808000 for the base). Hide All / Unhide All and the I key hide and show them (the invisible flag); the selected light's is flat red.
// The polygons are filled (the avpx hook R_SetEditorWorldTriangles: the four sides as one triangle each, the base as two); the shape's numbers are inteng's own.
// The memory units are 100 to a world unit (the place is file x 100 x scale in inteng), so the world numbers are the shape's divided by 100.
// (Restored 2026-11-24, the owner's ruling "Any 'art' in inteng's disassemble is OURS ... get them as they were": the numbers below are the
// ones copied before 11-16's 10007079 read them from his inteng.exe at run time, word for word; the code around them moved here from editor_main.cpp since, and
// each face becomes one triangle of LightMarkerTriangle for the marker code below. No inteng.exe is needed or looked for.)
struct LightMarkerTriangle
{
	int32_t p[9];      // the three corners, x y z each, in inteng's memory units
	uint32_t colour;   // the polygon's colour (0xAARRGGBB; the marker code uses the RRGGBB)
};

static std::vector<LightMarkerTriangle> const &LightMarkerShape()
{
	static std::vector<LightMarkerTriangle> shape;

	if (!shape.empty())
	{
		return shape;
	}

	int32_t const points[5][3] = { { -24650, -24371, -107951 }, { -24371, 24650, -107951 }, { 24650, 24371, -107951 }, { 24371, -24650, -107951 }, { 0, 0, 0 } };
	int const faces[6][4] = { { 4, 1, 0, 0 }, { 4, 2, 1, 1 }, { 4, 3, 2, 2 }, { 4, 0, 3, 3 }, { 0, 1, 2, 4 }, { 0, 2, 3, 4 } };   // the three corners, then the polygon's colour (the table at 0x5e12a8: apex 4, corners 0 to 3; the base 0, 1, 2, 3 as two triangles)
	uint32_t const colours[5] = { 0xFF0080FFu, 0xFF00C800u, 0xFF008000u, 0xFF000080u, 0xFF808000u };

	for (auto const &face : faces)
	{
		LightMarkerTriangle t;

		for (int corner = 0; corner < 3; corner++)
		{
			for (int axis = 0; axis < 3; axis++)
			{
				t.p[corner * 3 + axis] = points[face[corner]][axis];
			}
		}

		t.colour = colours[face[3]];
		shape.push_back(t);
	}

	return shape;
}

std::string lightSpinWord;   // the state line's lightspin (LightMarkerTriangles makes it each frame)

// When each turning marker began to turn (LightMarkerTriangles keeps it every frame; the click's marker test reads it, so a marker is met where it is drawn)
static std::map<size_t, ULONGLONG> lightMarkerSpinFrom;
static double const kLightMarkerSpinPerMs = 300.0 / 4096.0 * 2.0 * 3.14159265358979323846 / 1000.0;

// A marker's three axes as drawn at `now`: the light's own rows, the two side ones turned about the third while it turns. True (and *angle, radians) while it turns.
static bool LightMarkerAxes(host::LightMarker const &m, size_t i, ULONGLONG now, double axes[9], double *angle)
{
	for (size_t k = 0; k < 9; k++)
	{
		axes[k] = (double)m.matrix[k] / 65536.0;
	}

	auto const from = lightMarkerSpinFrom.find(i);

	*angle = 0.0;

	if (from == lightMarkerSpinFrom.end())
	{
		return false;
	}

	*angle = (double)(now - from->second) * kLightMarkerSpinPerMs;

	double const c = cos(*angle), s = sin(*angle);

	for (int a = 0; a < 3; a++)
	{
		double const x = axes[a], y = axes[3 + a];

		axes[a] = x * c + y * s;
		axes[3 + a] = -x * s + y * c;
	}

	return true;
}

// One face of a marker in the world: the shape's x, y, z points go along the three rows (the shape's memory units are 100 to a world unit), from the light's place
static void LightMarkerFace(host::LightMarker const &m, double const axes[9], double scale, LightMarkerTriangle const &face, int32_t world[3][3])
{
	for (int corner = 0; corner < 3; corner++)
	{
		for (int a = 0; a < 3; a++)
		{
			double sum = 0.0;

			for (int k = 0; k < 3; k++)
			{
				sum += (double)face.p[corner * 3 + k] / 100.0 * axes[k * 3 + a];
			}

			world[corner][a] = (int32_t)(m.place[a] * scale + sum);
		}
	}
}

void LightMarkerTriangles(std::vector<LevelViewTriangle> *triangles, uint32_t frame)
{
	static std::vector<host::LightMarker> markers;
	OpenLevelFile *const open = LevelObjects_OpenForEdit();

	if (!open)
	{
		return;
	}

	host::LightScene_Markers(open, &markers);   // read every frame: Hide All and the I key change the flag with SetPayload, which does not move the file's generation

	size_t selected = (size_t)-1;
	bool const haveSelected = SelectedLight(&selected);
	double const scale = local_scale > 0.0 ? local_scale : 1.0;
	std::vector<LightMarkerTriangle> const &shape = LightMarkerShape();

	// A CHANGED LIGHT'S MARKER TURNS (FUN_004ab670, every frame of the screen; light-closeout-frost.md TB-L6): each light of the set with the changed flag (4), but the one flying with L (DAT_00703e60 and the
	// selected), gets the turn rate 300 about its own axis (its block's +0x1b4, the third of the three Euler rates, 4096 to a turn: a turn in about 13.7 seconds) and is turned by the game's step FUN_0053c4f0
	// (the rates times the frame time, the block's quaternion times the step: about the block's own z, the light's direction, which so stays). A light that is not changed stands still (nothing else turns a
	// block). Here the marker's two side rows turn about its third from when it was first seen changed; the light's own turn in the file is NOT the turned one: INTENG BUG, FIXED (inteng's write-back takes a
	// light's turn from its block, 0x4ae1cc-0x4ae3ca, so a changed light was saved turned by however long the screen had been open). NAMED: the sense of the turn is not checked against a running inteng.
	lightSpinWord.clear();
	ULONGLONG const now = GetTickCount64();

	// THE DEPTH (as the other editor icons, drake-icondepth; the owner: "do they have Z depth or draw on top of each other?"). inteng's marker is a display block in the game's
	// scene, drawn with the depth buffer. The avpx hook draws these triangles in the order given, compared with the level's depth but not written into it, so the face drawn LAST
	// is seen where two overlap; they were given in the shape's own order, light after light, so the pyramid's base was seen through its sides and a farther marker over a nearer
	// one. So each marker's faces are kept here, and given below FARTHEST FIRST, the painter's order: the farthest marker first, and each marker's own faces farthest first (by
	// each face's middle). (NAMED: two faces that cross each other can't be put right by any order.)
	// DEBT (as editor_main.cpp's icons; the NIT on 5c2283d6): the EXACT fix is in avpx, the hook writing the depth buffer for these triangles (d3d_render.cpp
	// DrawEditorWorldTriangles, D3DRS_ZWRITEENABLE TRUE): a scratch build of it read the same numbers as this order (2026-11-25). For when avpx is next changed.
	struct MarkerFaces { double away; std::vector<LevelViewTriangle> faces; };
	std::vector<MarkerFaces> drawn;
	double const eye[3] = { theCamera ? (double)theCamera->x : 0.0, theCamera ? (double)theCamera->y : 0.0, theCamera ? (double)theCamera->z : 0.0 };
	auto const awayOf = [&eye](int32_t const a[3], int32_t const b[3], int32_t const c[3])
	{
		double sum = 0.0;

		for (int axis = 0; axis < 3; axis++)
		{
			double const middle = ((double)a[axis] + (double)b[axis] + (double)c[axis]) / 3.0 - eye[axis];

			sum += middle * middle;
		}

		return sum;
	};

	for (size_t i = 0; i < markers.size(); i++)
	{
		host::LightMarker m = markers[i];
		host::MovablePose liveLight;
		bool const dragged = host::MovableLive_PoseOfLight(i, &liveLight);   // the light the gizmo is dragging: its marker goes with the drag, not with the level

		if (dragged)
		{
			for (int a = 0; a < 3; a++)
			{
				m.place[a] = (double)liveLight.place[a];
			}

			host::Movable_MatrixOfTurn(liveLight.turn, m.matrix);
		}

		bool const spins = m.changed && !(lightFlying && haveSelected && selected == i);

		if (!spins)
		{
			lightMarkerSpinFrom.erase(i);
		}
		else if (lightMarkerSpinFrom.count(i) == 0)
		{
			lightMarkerSpinFrom[i] = now;
		}

		if (m.hidden)
		{
			continue;
		}

		bool const flashing = haveSelected && selected == i;

		// the light's axes, the two side ones turned about the third while it spins
		double axes[9];
		double angle = 0.0;

		if (LightMarkerAxes(m, i, now, axes, &angle))
		{
			// the state line's lightspin: "<light from 1>:<its turn, tenths of a degree>" for each turning marker
			lightSpinWord += (lightSpinWord.empty() ? "" : "|") + std::to_string(i + 1) + ":" + std::to_string((long long)(fmod(angle * 180.0 / 3.14159265358979323846, 360.0) * 10.0));
		}

		// where the selected light's marker is drawn, for the harness (the state line's currenticon): its place in the world and its axes
		if (flashing)
		{
			double const drawnAt[3] = { m.place[0] * scale, m.place[1] * scale, m.place[2] * scale };

			host::MovableLive_NoteDrawn("light", drawnAt, axes);
		}

		// how far the marker's light is from the camera (squared, as only the order counts)
		MarkerFaces one;

		one.away = 0.0;

		for (int a = 0; a < 3; a++)
		{
			double const off = m.place[a] * scale - eye[a];

			one.away += off * off;
		}

		for (LightMarkerTriangle const &face : shape)
		{
			LevelViewTriangle triangle;
			int32_t world[3][3];

			LightMarkerFace(m, axes, scale, face, world);

			// the SELECTED light's block is the one with the flag 0x40000000 (FUN_004aab60 0x4aaeb0 sets it on the block just picked, FUN_004af660 clears it on the one let go of); a flagged block's polygons take the item flag 0x80 (FUN_004a7cd0 0x4a7eca), drawn flat red,
			// 0xff0000: it does NOT flash (nothing in the screen's frame changes the flag; the only blinking is the text of the attribute, 0x4ac87a)
			triangle.colour = flashing ? 0xFFFF0000u : (0xFF000000u | (face.colour & 0x00FFFFFFu));

			for (int a = 0; a < 3; a++)
			{
				triangle.a[a] = world[0][a];
				triangle.b[a] = world[1][a];
				triangle.c[a] = world[2][a];
			}

			one.faces.push_back(triangle);
		}

		drawn.push_back(std::move(one));
	}

	// given farthest first: the markers, then each one's faces
	std::stable_sort(drawn.begin(), drawn.end(), [](MarkerFaces const &x, MarkerFaces const &y) { return x.away > y.away; });

	for (MarkerFaces &marker : drawn)
	{
		std::stable_sort(marker.faces.begin(), marker.faces.end(), [&awayOf](LevelViewTriangle const &x, LevelViewTriangle const &y)
		{
			return awayOf(x.a, x.b, x.c) > awayOf(y.a, y.b, y.c);
		});

		triangles->insert(triangles->end(), marker.faces.begin(), marker.faces.end());
	}
}

// SELECT: LIGHT's block test for the lights of the set (FUN_00559720 meets a light's MARKER, a block like any other, by its polygons: TB-L3, fixed 2026-11-17): the light whose marker, as it is drawn
// now (turned if it turns), holds the pointer on the screen and is nearest the camera, or SIZE_MAX. *distance: how far that face's middle is from the camera, in the world's millimetres.
// A hidden marker is not drawn and is not met.
size_t LightMarkerUnderPointer(host::PickCamera const &camera, int32_t x, int32_t y, double *distance)
{
	OpenLevelFile *const open = LevelObjects_OpenForEdit();
	std::vector<host::LightMarker> markers;

	*distance = 0.0;

	if (!open)
	{
		return SIZE_MAX;
	}

	host::LightScene_Markers(open, &markers);

	double const scale = local_scale > 0.0 ? local_scale : 1.0;
	std::vector<LightMarkerTriangle> const &shape = LightMarkerShape();
	ULONGLONG const now = GetTickCount64();
	size_t best = SIZE_MAX;
	double bestDistance = 0.0;

	for (size_t i = 0; i < markers.size(); i++)
	{
		host::LightMarker const &m = markers[i];

		if (m.hidden)
		{
			continue;
		}

		double axes[9];
		double angle = 0.0;

		LightMarkerAxes(m, i, now, axes, &angle);

		for (LightMarkerTriangle const &face : shape)
		{
			int32_t world[3][3];
			double sx[3], sy[3];
			bool ahead = true;

			LightMarkerFace(m, axes, scale, face, world);

			for (int corner = 0; corner < 3 && ahead; corner++)
			{
				host::PickCentre point;

				memcpy(point.place, world[corner], sizeof(point.place));
				ahead = host::PickCentre_Project(camera, point, &sx[corner], &sy[corner]);
			}

			if (!ahead)
			{
				continue;
			}

			// the pointer inside the face on the screen, either way round
			double const px = (double)x, py = (double)y;
			double const d1 = (px - sx[1]) * (sy[0] - sy[1]) - (sx[0] - sx[1]) * (py - sy[1]);
			double const d2 = (px - sx[2]) * (sy[1] - sy[2]) - (sx[1] - sx[2]) * (py - sy[2]);
			double const d3 = (px - sx[0]) * (sy[2] - sy[0]) - (sx[2] - sx[0]) * (py - sy[0]);
			bool const someBelow = d1 < 0.0 || d2 < 0.0 || d3 < 0.0;
			bool const someAbove = d1 > 0.0 || d2 > 0.0 || d3 > 0.0;

			if (someBelow && someAbove)
			{
				continue;
			}

			double offset[3];

			for (int a = 0; a < 3; a++)
			{
				offset[a] = ((double)world[0][a] + (double)world[1][a] + (double)world[2][a]) / 3.0 - (double)camera.place[a];
			}

			double const away = sqrt(offset[0] * offset[0] + offset[1] * offset[1] + offset[2] * offset[2]);

			if (best == SIZE_MAX || away < bestDistance)
			{
				best = i;
				bestDistance = away;
			}
		}
	}

	*distance = bestDistance;
	return best;
}

// The box of light n's marker (n from 0, the set's order, as LightMarkerUnderPointer numbers them) as it is drawn now, in the camera's units: every corner of its triangles at its turn
// (LightMarkerAxes / LightMarkerFace, the same as the drawing and the click), so its middle is the marker's body (the light's place is the pyramid's point). For the harness's
// camera-orbit / camera-corner "light <n>" (orbit_command.cpp; 2026-11-18, Bishop: an ordinary light has no name). False when the level has no such light.
bool LightMarkerBox(size_t light, int32_t mins[3], int32_t maxs[3])
{
	OpenLevelFile *const open = LevelObjects_OpenForEdit();
	std::vector<host::LightMarker> markers;

	if (!open || !host::LightScene_Markers(open, &markers) || light >= markers.size())
	{
		return false;
	}

	host::LightMarker const &m = markers[light];
	double const scale = local_scale > 0.0 ? local_scale : 1.0;
	double axes[9];
	double angle = 0.0;
	bool any = false;

	LightMarkerAxes(m, light, GetTickCount64(), axes, &angle);

	for (LightMarkerTriangle const &face : LightMarkerShape())
	{
		int32_t world[3][3];

		LightMarkerFace(m, axes, scale, face, world);

		for (int corner = 0; corner < 3; corner++)
		{
			for (int a = 0; a < 3; a++)
			{
				mins[a] = !any || world[corner][a] < mins[a] ? world[corner][a] : mins[a];
				maxs[a] = !any || world[corner][a] > maxs[a] ? world[corner][a] : maxs[a];
			}

			any = true;
		}
	}

	return any;
}

// Waypoint mode's waypoints (mode 1): a click in the 3D view (FUN_00584ee0 0x58542d-0x58555d): FUN_0046ddb0 measures, for each box of the shown list, the pixels from the pointer to its block's centre
// on the screen (-1 behind the view); the least above 0.0 (from 100,000,000.0) is the one; it becomes the current waypoint unless it is the current one or the base (pick_centre.h does the sums)
void WaypointBoxClick(int32_t x, int32_t y, int32_t viewWidth, int32_t viewHeight)
{
	host::PickCamera camera;
	std::vector<host::WaypointRec> const &list = waypointMode.List();

	if (list.empty() || !PickGame_Camera(viewWidth, viewHeight, &camera))
	{
		return;
	}

	std::vector<host::PickCentre> centres(list.size());

	for (size_t i = 0; i < list.size(); i++)
	{
		host::WaypointView_BoxCentre(waypointMode, i, local_scale, centres[i].place);
	}

	int const taken = host::PickCentre_Nearest(camera, x, y, centres.data(), centres.size());

	if (taken >= 0)
	{
		waypointMode.PickBox(taken);
	}
}

// A click in the 3D view in the AI modules mode: the marker nearest the line it makes is picked (true), or nothing is (false: the click is a module pick)
bool PickAnEntryMarker(int32_t x, int32_t y, int32_t viewWidth, int32_t viewHeight)
{
	if (entryMarkers.empty() || barScreen >= host::kIntengScreenCount || strcmp(host::kIntengScreens[barScreen].name, "Waypoint") != 0 || waypointMode.Mode() != 0)
	{
		return false;
	}

	host::PickRay ray;
	std::vector<int32_t> places;
	double const scale = local_scale > 0.0 ? local_scale : 1.0;

	if (!PickGame_RayAtClick(x, y, viewWidth, viewHeight, &ray))
	{
		return false;
	}

	for (host::EntryMarker const &marker : entryMarkers)
	{
		for (int a = 0; a < 3; a++)
		{
			places.push_back((int32_t)((double)marker.point[a] * scale));
		}
	}

	size_t found = 0;

	if (!host::LightPick_Nearest(ray, places.data(), entryMarkers.size(), &found))
	{
		return false;
	}

	if (entryFlying)
	{
		StopFlyingTheEntryPoint("another entry point was picked");
	}

	entryMarkerPicked = (int)found;
	entryWords = "Entry point " + std::to_string(found + 1) + " of " + std::to_string(entryMarkers.size()) + ": " + ModuleNameOfIndex(entryMarkers[found].main) + " to " + ModuleNameOfIndex(entryMarkers[found].adjacent) + ". Fly (F) moves it with the movement keys";
	statusWords = entryWords.c_str();
	return true;
}

// FUN_0058b550: the movement keys move the marker picked, or move the camera again (and the marker is written)
void FlyTheEntryPoint()
{
	if (entryMarkerPicked < 0 || (size_t)entryMarkerPicked >= entryMarkers.size())
	{
		Answer("Fly: pick an entry point first (click one of the orange cubes)");
		return;
	}

	if (entryFlying)
	{
		StopFlyingTheEntryPoint("Fly turned off");
		return;
	}

	entryFlying = true;

	for (int a = 0; a < 3; a++)
	{
		entryFlyPlace[a] = entryMarkers[(size_t)entryMarkerPicked].point[a];
	}

	Answer("Moving Entry Point: the movement keys move it, Fly (F) again writes it");
}

// FUN_0058b5e0 and the second half of FUN_0058b550: the moving stops and the marker's place is written back
void StopFlyingTheEntryPoint(char const *why)
{
	if (!entryFlying)
	{
		return;
	}

	entryFlying = false;

	if (entryMarkerPicked < 0 || (size_t)entryMarkerPicked >= entryMarkers.size())
	{
		return;
	}

	OpenLevelFile *const open = LevelObjects_OpenForEdit();
	host::EntryMarker const marker = entryMarkers[(size_t)entryMarkerPicked];
	size_t written = 0;
	host::EntryMoveResult const result = host::EntryMarkers_Move(open, marker, entryFlyPlace, &written);

	entryMarkersOn = LevelIdentity();   // the markers are made again from what the level holds now

	switch (result)
	{
		case host::EntryMoveResult::Done:
			entryWords = std::string("Entry point written (") + why + "): " + std::to_string(written) + " entries of " + ModuleNameOfIndex(marker.main) + " and its AI module got the new point (kept in the editor's bytes until Mode > Exit)";
			break;
		case host::EntryMoveResult::NothingMoved:
			entryWords = std::string("Entry point not moved (") + why + ")";
			break;
		default:
			entryWords = std::string("Entry point not written (") + why + "): the game's loader would not take the new entries";
			break;
	}

	statusWords = entryWords.c_str();
}

// The module the editor has picked, as Waypoint mode counts it (its object's place in the level file), or -1.
// A click picks a module by the GAME's module number; Waypoint mode counts objects in the level file, so the pick is turned into its object's place in the file (found by the module's name and
// world place, as the other commands do: ModuleObject). Found by the scenario harness: the number was used as it was, and no click ever picked a module for Edit Module.
int32_t WaypointPickedObject(OpenLevelFile *open)
{
	host::Selected const picked = host::Selection_Get();

	if (picked.kind == host::SelectedKind::Module && open && open->Level())
	{
		uint8_t id[8];
		int32_t objectIndex = -1;

		if (ModuleObject(open, picked.moduleIndex, id) && host::ModuleIndexOfId(open->Level(), id, &objectIndex))
		{
			return objectIndex;
		}
	}

	return -1;
}

// waypoint_mode.h: the multi-module set (11-19), else inteng's pick alone, for the commands that work on the set (the "Auto-plot selected AI modules")
std::vector<int32_t> host::WaypointMode_SelectedModules()
{
	if (!waypointMode.Selection().empty())
	{
		return waypointMode.Selection();
	}

	std::vector<int32_t> one;

	if (waypointMode.PickedModule() >= 0)
	{
		one.push_back(waypointMode.PickedModule());
	}

	return one;
}

void DoWaypointCommand(int32_t command, EditorHostState &host)
{
	// Alien auto waypoint > Modules (ours, the owner's 11-20: alien_auto_waypoint.h); its Environment is the Auto-plot all command below
	if (host::AlienAutoWaypointCommand(command, EntryMarkerModule()))
	{
		return;
	}

	// Delete Waypoints / Delete All Waypoints (ours, the owner's 11-21: waypoint_delete.h)
	if (host::WaypointDeleteCommand(command, EntryMarkerModule()))
	{
		return;
	}

	// Auto-plot alien ways (ours, the owner's addition 11-18: autoplot_command.h)
	if (AutoPlotCommand(command, EntryMarkerModule()))
	{
		return;
	}

	// AN EDIT WAITS FOR THE PLOT (autoplot_waits.h): every other Waypoint command, by the bar or by its key, while a run is going (its Exit writes the waypoints)
	if (AutoPlotCommand_Waits("That Waypoint command") || host::AllStockMapsScreen_Waits("That Waypoint command"))
	{
		return;
	}

	OpenLevelFile *const open = LevelObjects_OpenForEdit();
	host::WaypointContext context;

	context.open = open;
	context.pickedModule = WaypointPickedObject(open);
	context.pickedModules = PickedModules();

	// Help (0x15): a help text screen of the mode (FUN_00584e70 / FUN_00584ea0 / FUN_00585720 through FUN_004724f0); the linking page has none
	if (command == 0x15 && waypointMode.Mode() <= 2)
	{
		textPanelText = waypointMode.Mode() == 0 ? kIntengWaypointModulesHelpText : (waypointMode.Mode() == 1 ? kIntengWaypointWaypointsHelpText : kIntengWaypointExtentsHelpText);
		textPanelNext = nullptr;
		return;
	}

	// Entry points > Fly (0x25): the marker picked is moved by the movement keys instead of the camera; turned off, it is written back (entry_markers.h)
	if (command == 0x25 && waypointMode.Mode() == 0)
	{
		FlyTheEntryPoint();
		return;
	}

	// Entry points > Recalculate all (0x26, FUN_00583d00 0x583fe9-0x583ff8): FUN_00588770 first (a marker being moved is written back, FUN_0058b5e0 at 0x588779, the hover is let go and the
	// markers are gone while it asks), FUN_00403d50 with its "modules don't touch" questions (StartEntryRecalc, as Adjacent's Recalculate Entry Points: a Yes takes that entry out), then the
	// picked AI module's markers made again (FUN_00588260); no box and no save. The written-back marker swaps the level, so it comes before the run is worked out. The mode's own 0x26
	// (waypoint_mode.cpp, the same work with no question) is what its unit test drives. (Added 2026-11-17, AD-6 of reassess/adjacent-closeout-dietrich.md.)
	if (command == 0x26 && waypointMode.Mode() == 0)
	{
		StopFlyingTheEntryPoint("Recalculate all");
		entryRecalcAsking = true;
		entryMarkers.clear();
		entryMarkerPicked = -1;

		bool const started = StartEntryRecalc("Recalculate all", [](std::string const &words)
		{
			LoadTheObjectListAgain();
			entryRecalcAsking = false;
			entryMarkersOn = LevelIdentity();   // the markers are made again from what the level holds now (FUN_00588260)
			Answer("Recalculate all: " + words);
		});

		if (!started)
		{
			entryRecalcAsking = false;
			entryMarkersOn = LevelIdentity();
		}

		return;
	}

	host::WaypointOutcome const outcome = waypointMode.Command(command, context);

	if (outcome.levelChanged)
	{
		LoadTheObjectListAgain();
	}

	Answer(outcome.say);

	// THE CAN CRAWL OFFER (the owner 11-21, can_crawl_offer.h): Can Crawl just turned on, the bit as inteng sets it, which the game never reads; the module's Airduct flag offered
	// instead. Apply Module Flag: on every module of the AI module whose waypoints these are, the plot's own way; No: the module left as it is
	if (outcome.offerAirduct)
	{
		int32_t const module = waypointMode.CurrentModule();
		int32_t const waypoint = waypointMode.CurrentWaypoint();

		host::Dialogs_Form(host::CanCrawlOffer_Form(), [module, waypoint](int32_t answer, std::vector<host::DialogWidget> const &)
		{
			if (answer != host::kDialogOk)
			{
				// the waypoint's own bit was turned on, and written, before the box (inteng's bit, which the game never reads): the words keep saying so after No
				static std::string noWords;

				noWords = "Can Crawl on for waypoint " + std::to_string((long long)waypoint) + ": the module left as it is (no Airduct)";
				Answer(noWords);
				return;
			}

			size_t flagged = 0, of = 0;
			std::string name;

			Answer(AutoPlotCommand_AirductOn(module, &flagged, &of, &name) ? "Can Crawl: Airduct set on " + std::to_string((unsigned long long)flagged) + " of the " +
				std::to_string((unsigned long long)of) + " modules of " + name + " (aliens, marines and predators crawl there)" : std::string("Can Crawl: the Airduct flag could not be set"));
		});
	}

	if (outcome.askExtents)
	{
		OpenAPrompt(kPromptWaypointExtents);
	}

	if (outcome.page >= 0)
	{
		EditorBar_SetPage(outcome.page);

		if (!LoadTheMenus())
		{
			LogString("menus: the bar of the Waypoint screen's page couldn't be made, so the editor closed");
			host.running = false;
		}
	}

	if (outcome.leaveScreen)
	{
		waypointMode.Enter();
		EditorBar_SetPage(0);
		host.screen = host::kIntengHub;
	}
}

