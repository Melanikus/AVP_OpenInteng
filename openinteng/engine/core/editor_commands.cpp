// editor_commands.cpp: THE COMMANDS OF THE CONSTRUCTION, TEXTURE MAP AND OBJECT PLACEMENT SCREENS, AND THE FIELD PANEL, THE CAMERA FILE, SAVE A COPY, THE SCREENSHOT KEY AND THE FORMS:
// Construction's Fix tears, Texture Map's Recentre Shape, Object Placement's split screen, Move relative, Gravity, Snap To Vertex, Delete, quick create, the Predator pickups and Duplicate,
// the field panel's keep, the camera file's slots, Strategy Data's marks, the read-only box, Save a copy, the screenshot key and the typed forms. Moved here whole from editor_main.cpp on
// 2026-12-28 for the AvP port, because editor_main.cpp had grown to the size the checks let a source file be (921,600 bytes, under what Snyk Code reads: editor_shared.h says why);
// nothing in it changed but the names it now shares. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".

#include "3dc.h"
#include "inline.h"
#include "gameplat.h"
#include "platform.h"
#include "renderer.h"
#include "shader_text.h"   // the renderer's shaders, built into the editor (the owner's "baked in", 11-19)
#include "shader_built_in.h"   // the same shaders, compiled while the editor was built (avpx avpx/renderer/shared/shader_built_in.h)
#include "echo_sense.h"    // the game's echo sense, kept off in the editor (below)
#include "frame_timing.h"  // FrameTiming_SetStallMilliseconds: the editor's own bound for the stall list (below)
#include "d3_func.h"
#include <windows.h>
#include <windowsx.h>
#include <shellapi.h>
#include <shlobj.h>   // SHGetFolderPathA, CSIDL_PERSONAL: the user's Documents folder, the folder for copies (save_copy.h)
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include <chrono>   // -fps and -fpsorbit: the wall clock a frame-rate measure counts in (steady_clock)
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
#include "all_stock_maps.h"
#include "level_reopen.h"
#include "field_descriptor_from_model.h"
#include "light_edit.h"
#include "light_paste.h"
#include "light_intensities_edit.h"
#include "light_state.h"
#include "light_pick.h"
#include "level_objects.h"
#include "level_view.h"
#include "world_overlay.h"   // the world lines of more than one owner, the gizmo's in front (P1)
#include "surface_turn.h"    // placement's closest axis: its words on the state line (SurfaceAxis_Name)
#include "gizmo_screen.h"    // the mouse gizmo on Object Placement (P1)
#include "movable_live.h"    // the dragged thing drawn live; where the current thing was drawn (the harness's currenticon)
#include "movable_matrix.h"  // a player start's icon turned by its AVPSTART matrix
#include "water_gizmo.h"     // the water surfaces on Object Placement (the owner's Water Surface (AvPx), 11-29)
#include "ground_proof_view.h"  // Sky Map's ground inset: the view from the ground, a mini screen in Sky Map
#include "star_proof_view.h"  // Sky Map's main view, the level's star system (its orbits) or the level
#include "star_home.h"        // Sky Map's home, the body the map stands on and where on it
#include "star_start.h"       // Sky > Pace of the system...: the pace in words, and as typed
#include "star_edit.h"        // Sky Map's star system edited: a right click's Add, Edit and Remove
#include "water_look.h"      // the water's look in the editor: shown or hidden, flat, and the selected surface's dip and ripples (the owner, 12-01)
#include "waterfall_gizmo.h" // the waterfalls on Object Placement (the owner's Waterfall (AvPx), 11-29)
#include "water_tap_gizmo.h"  // the water sources and drains on the Weather screen
#include "weather_screen.h"   // WeatherScreen_Is: the Weather screen (2026-12-27)
#include "water_options.h"    // Object Placement's Water Options (AvPx) window (the owner's, 12-01)
#include "water_picture_grid.h" // the water's pictures to pick by (the owner's "I want to see the textures", 12-01)
#include "avpx_riders.h"     // a track object that carries its riders (AvPx): Track Properties' fifth box and the object's info line (the owner's, 12-02)
#include "avpx_parents.h"    // Set Parent (AvPx), a placed object that follows a track object (12-08)
#include "avpx_cage.h"       // Set Parent's storage cube, parked in every file written and taken out as a level opens (12-08)
#include "pred_models.h"     // the Predator pistol and speargun pick-ups cut from hnpcpredator.rif (AvP #430, 12-09)
#include "predator_tiles.h"  // the Predator pick-ups as placement picker tiles (AvP #430, answered "Both", 12-09)
#include "avpx_only_notice.h"   // #161: the first pick of an AvPx-only tool in a run says what a Steam player sees instead
#include "waypoint_gizmo.h"  // the waypoint-box gizmo on Waypoint mode 1 (P4 item 4)
#include "autoplot_closers.h"   // the auto-plot's gap closers: their switch (AutoPlotClosers=1)
#include "autoplot_grid.h"   // the alien auto-plot's pathfinder service (the harness's probe)
#include "autoplot_switch.h"   // the owner's "hide auto pilot": AutoPlot= read at start-up
#include "avpx_switch.h"      // AvPx= read at start-up: with 0, the tools and looks only AvPx reads are hidden (added 2026-12-18)
#include "autoplot_budget.h"   // the plot budget's setting, read as text (AutoPlotMostModuleLooks=)
#include "autoplot_command.h"  // a running auto-plot's busy cursor (the window's kMsgSetCursor)
#include "autoplot_waits.h"    // AutoPlot_ItemWaits: the items that only look, which run while a Strategy Data loop holds the bar too
#include "autoplot_preview.h"  // THE PLOT'S PREVIEW: its switch (PlotPreview= read at start-up)
#include "plot_preview_state.h"
#include "plot_preview_view.h"   // its view and its state line, each frame before the level is drawn
#include "floor_is_lava.h"   // FloorIsLavaAsked: the game's own copy of the alien ways is never built in the editor
#include "uv_project.h"
#include "hierarchy_player.h"
#include "hierarchy_view.h"
#include "object_edit.h"
#include "level_chunks.h"
#include "write_c_file.h"
#include "asc_text.h"
#include "module_links.h"
#include "module_link_avp.h"
#include "object_place_edit.h"
#include "object_edit.h"
#include "object_make.h"
#include "object_base.h"
#include "object_type_edit.h"
#include "strategy_mode.h"
#include "strategy_look.h"   // Strategy Data's look: white lines only when No Textures entered it
#include "strategy_views.h"
#include "small_modules.h"
#include "alt_locations_edit.h"
#include "quick_create.h"
#include "level_store.h"
#include "entry_recalc.h"
#include "entry_answers.h"   // one window for a whole entry-point pass (issue #199)
#include "record_edit.h"
#include "save_copy.h"
#include "level_save.h"
#include "put_in_place.h"      // PutInPlace_RefuseWhile: no replace starts once a close has begun; PutInPlace_WriteSetting: the settings file written over only whole
#include "nobody_watching.h"
#include "oom_guard.h"         // the out-of-memory guard at every way in: refuse when proven, else close on purpose
#ifndef _WIN32
#include "../../platform/linux/stand-ins/crash_report_linux.h"   // Linux only: the crash record names the open level and the screen (set below, once a frame)
#endif
#include "key_reader.h"
#include "one_editor.h"
#include "utilities.h"     // SaveFolder_UseThisFolder (SAVE-FOLDER-1)
#include "save_folder.h"   // SaveFolder_WhyNotUsable, for DataFolder too
#include "plain_write.h"   // PlainWrite_FOpen: frames.tsv is written as the pictures are, never through a link
#include "game_folder.h"   // GameFolder_AboveProgram: the data folder when the ini names none (a first start, out of the box)
#include "first_launch_screen.h"   // the first-launch setup: no game found, so the user is asked where it is
#include "video_drop.h"          // kVideoDropTag: the harness's drop-file
#include "video_mode.h"          // VideoMode_Browse: the Video screen's Load > Browse...
#ifdef __linux__
#include <unistd.h>                // execv: the first launch starts the editor again
#include "file_picker.h"         // the editor's own file picker (Linux): the frame it runs is below
#include "platform_gl.h"         // PlatformGL_Describe: -fps says which OpenGL context draws (its version, renderer and vendor)
#endif
#include "export_map.h"              // ExportMap_Run: Construction's File > Export map...
#include "fast_files_ui.h"           // FastFiles_Start: the hub's Fast Files menu (unpacking the game's textures from its packs)
#include "sound_import.h"            // SoundImport_Browse: Object Placement's Create > Load sound...
#include "texture_import_screen.h"   // TextureImportScreen_Browse: Texture Map's Import > Import texture...
#include "bitmap_edit_screen.h"      // BitmapEditScreen_Rename / _Replace: Texture Map's Import > Rename texture... and Replace texture...
#include "all_stock_maps_screen.h"   // Waypoint > Alien auto waypoint > All stock maps: its menu waits, its Esc
#include "shapes_start_screen.h"     // shapes part 3: the FOUND form at the start, the player's maps searched for object shapes, one a frame
#include "sky_map_screen.h"   // Sky Map (2026-12-08): its screen, its Sky menu's window
#include "shape_mode.h"   // Shape Mode (2026-12-18): one shape alone and the pieces it breaks into
#include "shape_mode_help.h"   // its Mode > Help: what each item of the Shape menu does
#include "shape_mode_window.h"   // Shape Mode's slicer window
#include "process_counters.h"   // the state line's "process": private bytes, handles, GDI and USER objects, video memory
#include "save_changes_form.h"   // "Save changes?" when Sky Map is left, or the editor closed, with changes not saved (2026-12-08)
#include "not_saved_words.h"   // the words when a save asked for on leaving did not work and the editor stays open (Quit, the close's Yes)
#include "video_mode_screen.h"   // the owner's Video mode, its screen: its panels, its picture, its presses, its drops
#include "editor_actions.h"
#include "hidden_objects.h"
#include "poly_counts.h"
#include "path_mode.h"
#include "picture_zero_file.h"   // the start word -repair-picture-zero: a file's picture 0 mended in a copy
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
#include "texture_shared.h"
#include "topology_match.h"
#include "texture_anim.h"
#include "polygon_items.h"
#include "module_poly_count.h"
#include "hierarchy_mode.h"
#include "platform_floor.h"   // Hierarchy's platform floor: Platform.rim when it is there (issue #205), the pure offset and corners, the file read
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
#include "sha256_hex.h"   // Sha256Hex: the SHA-256 -open-at names a level's file by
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
#include "waypoint_mouse.h"   // Waypoint mode by mouse (the owner's addition 11-18)
#include "fmv_preview.h"   // the FMV preview, drawn over its window (the owner's addition 11-18)
#include "fmv_files.h"     // FmvFiles_Folder (a test build's -fmvplay)
#include "track_pages.h"
#include "editor_options.h"
#include "shape_chooser.h"
#include "shape_pane_gpu.h"        // the live panes' test switch (ShapePaneGpu_RefuseQueries)
#include "shape_picker_screen.h"   // the placement picker: Create > With shape > Choose (2026-11-23)
#include "shape_rescale_edit.h"
#include "shape_import.h"
#include "sky_clock_window.h"  // the lit and textured modes' AvPx Sky Map: the sky's clock window
#include "sky_ships.h"         // SkyShips_StateLine: the ships in the level's sky
#include "sky_ships_view.h"    // Sky Map's "Add a shape..." and the ships it draws
#include "shape_search.h"     // Quick-create's lookup order: ShapeFolder=, the game's Tools\shape_rifs, the game's shape_rifs
#include "shape_update.h"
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
#include "menu_font_data.h"   // inteng's font16.fnt, host::kIntengMenuFont16
#include "object_list.h"
#include "panel_layout.h"
#include "panel_pass.h"
#include "autolink_show.h"
#include "autolink_show_draw.h"   // AutoLink's display: the counter, "Right click to cancel", the owner's grid (reassess/autolink-display-frost.md)
#include "inteng_text.h"          // FUN_0057be40's new lines, tabs and wrapping (view-state-table.md H-1f)
#include "inteng_options.h"       // the start size: -r, IntengOptions.ini, the monitor (startup-screen-frost.md SS-1..SS-13)
#include "inteng_options_file.h"  // where IntengOptions.ini is read from: IntengTools' folder held to the data folder's rule, the file judged on its handle
#include "texture_window_paint.h"
#include "screen_picture.h"
#include "pick_game.h"
#include "selection.h"
#include "key_script.h"   // -keys: a picture run's keys, clicks and shots, from the command line
#include "key_orbit.h"    // -keys' orbit step: the camera driven round a subject by its own keys
#include "sound_switch.h"   // -sound: a -picture run that keeps its sound on
#include "frame_rate.h"   // -fps, -nocap, -fpsorbit: the cap's wait, the switch's seconds, the log's lines
#include "pick_ray.h"     // PickRay_Project: where the orbit's subject fell on its shot
#include "view_surface.h"
#include "view_toggles.h"
#include "view_toggles_game.h"
#include "window_events.h"
#include "bar_letter.h"   // M-3: a title's underlined letter opens it while the bar waits (inteng's FUN_004b7740)
#include "open_with.h"
#include "open_at.h"   // -at / -shot: the editor opened at a place (11-18)
#include "orbit_command.h"   // the harness's camera-orbit / camera-corner (11-18)
#include "editor_shared.h"   // what this file shares with the files moved out of it (editor_shared.h names them)
#include "camera_speed_step.h"   // the camera's speed and its step for one frame, each held to a stated range
#include "film_grid.h"           // when the next picture of a -frames film is due
#include "placement_lighting.h"   // Object Placement's lighting (OP-3, OP-44)
#include "state_line.h"   // the state line's fields added by their owners (StateLine_Add)
#include "surface_place.h"   // P3 placement mode's pose (the owner's addition 11-18)
#include "text_scale.h"   // the owner's text scale: the panels in the editor's own pixels, the window's divided by it (one-line hooks below; nothing changes at 1.0)
#include "placement_special_alt.h"   // Alt Locations on the current special object (OP-34..38, OP-91; V-28)
#include "placement_hierarchy_fly.h"   // F on a placed hierarchy (V-6)
#include "star_air.h"   // StarAir_ForgetWinds: the Sky Map winds go with the level (CloseTheLevel, OpenTheLevel)
#include "editor_keys.h"   // the editor's own key and message names
#include "editor_window.h"   // its window, messages, keyboard and mouse, on every system
#include "editor_command_line.h"   // the command line as wide text, on every system
#include "sound_device.h"   // SoundDevice_SetStatusSayer: the editor says "no sound device" once, on its status line, where it first opens sound (Linux; nothing on Windows)

// Construction > Miscellaneous > Fix tears between Objects (0x5a Selected, 0x5b All; FUN_0044ad20 / FUN_0044b1f0, p11-shape-handlers.md sections 4, 8, 47, 48): the tolerance in millimetres is typed first
// (inteng: "Fixing tears for selected objects" / "... for ALL objects", "Type in tolerance level for tear fixing (in mm)", the number kept in DAT_005ced28, 5 to start with), then the weld. Selected
// wants exactly two objects ("You need to select two objects for tear fixing") and neither placed ("Tear fixing doesn't work on placed objects"); the FIRST selected is the one whose points move.
bool ModuleObject(OpenLevelFile *open, int32_t moduleIndex, uint8_t id[8]);
int32_t tearTolerance = 5;
bool tearAll = false;

void FixTearsStart(bool all)
{
	OpenLevelFile *const open = LevelObjects_OpenForEdit();

	if (!open || !open->Level())
	{
		Answer("Fix tears: no level is open");
		return;
	}

	if (!all && host::Selection_SetCount() != 2)
	{
		DialogMessage("You need to select two objects for tear fixing");   // the message box (FUN_00474030, 0x445d8a)
		return;
	}

	tearAll = all;
	OpenAPrompt(kPromptTears);
}

void FixTearsDo(std::string const &typed)
{
	OpenLevelFile *const open = LevelObjects_OpenForEdit();
	char *end = nullptr;
	long const value = strtol(typed.c_str(), &end, 10);

	if (typed.empty() || !end || *end != '\0' || value < 0 || value > 1000000)
	{
		Answer("Fix tears: the tolerance is a whole number of millimetres, 0 to 1000000");
		return;
	}

	if (!open || !open->Level())
	{
		Answer("Fix tears: no level is open");
		return;
	}

	tearTolerance = (int32_t)value;

	static std::string words;

	if (tearAll)
	{
		host::FixTearsAllCounts counts;

		host::FixTearsAll(open, open->Level(), tearTolerance, &counts);
		words = "Fixing tears for all objects: " + std::to_string((unsigned long long)counts.pairs) + " pairs of " + std::to_string((unsigned long long)counts.objects) + " objects welded (" +
			std::to_string((unsigned long long)counts.welded) + " points together)";

		if (counts.refused != 0)
		{
			words += "; " + std::to_string((unsigned long long)counts.refused) + " refused (" + counts.firstWhy + ")";
		}
	}
	else
	{
		uint8_t moved[8], reference[8];

		if (host::Selection_SetCount() != 2 || !host::Selection_SetMember(0, moved) || !host::Selection_SetMember(1, reference))
		{
			Answer("You need to select two objects for tear fixing");
			return;
		}

		if (host::ShapeChooser_ObjectIsPlaced(open->Level(), open, moved) || host::ShapeChooser_ObjectIsPlaced(open->Level(), open, reference))
		{
			Answer("Tear fixing doesn't work on placed objects");
			return;
		}

		size_t welded = 0;
		std::string why;
		host::ShapeEditResult const result = host::ShapeEdit_FixTears(open, open->Level(), moved, reference, tearTolerance, &welded, &why);

		if (result != host::ShapeEditResult::Done)
		{
			Answer("Fix tears: " + (why.empty() ? std::string(host::ShapeEditWords(result)) : why));
			return;
		}

		words = "Fixing tears for the selected objects: " + std::to_string((unsigned long long)welded) + " points of the first welded onto the second within " + std::to_string((int)tearTolerance) + " mm";
	}

	LoadTheObjectListAgain();

	// the end of both: the level is marked changed and the hub is left and started again (FUN_0044ad20 0x44b189, FUN_0044b1f0 0x44ba69; d-f-1:58310-58313, 58721-58724): the level FILE written, the
	// found list, Module Overlaps and the selection let go of, the camera slot saved (LeaveTheHub), then the start (StartTheHub)
	std::string const saved = LeaveTheHub(false);

	StartTheHub();
	Answer(saved.empty() ? words : words + "; " + saved);
}

// Texture Map > Recentre Shape (0xd6, FUN_00565bd0): "Recentre object: Select polygon in object to recentre that object to the centre of the polygon". The click names the object and the file polygon; the
// shape is moved so that the polygon's centre is the origin and every user's place is moved the other way (shape_edit.h). Right button cancels (the click mode's).
// (kClickRecentrePoly, the click wait's number for this command: editor_shared.h)

void RecentrePolygonStart()
{
	bool const waiting = host::ClickMode_Start(kClickRecentrePoly, host::ClickWants::Polygon, "Recentre object");

	Answer(waiting ? "Recentre object: select a polygon in the object to recentre that object to the centre of the polygon (right button or Esc: cancel)" : "That command can't wait for a click");
}

void RecentrePolygonClicked(host::PickReport const &report)
{
	OpenLevelFile *const open = LevelObjects_OpenForEdit();

	if (!open || !open->Level() || !theCamera || !report.hasHit)
	{
		Answer("Recentre object: the click found no polygon");
		return;
	}

	uint8_t target[8];

	if (report.found == host::PickFound::Object)
	{
		memcpy(target, report.objectId, 8);
	}
	else if (!ModuleObject(open, report.moduleIndex, target))
	{
		Answer("Recentre object: the level file has no single object for that module");
		return;
	}

	double const scale = local_scale > 0.0 ? local_scale : 1.0;
	host::FilePickRay ray;
	double const camera[3] = { (double)theCamera->x, (double)theCamera->y, (double)theCamera->z };

	for (int axis = 0; axis < 3; axis++)
	{
		ray.from[axis] = camera[axis] / scale;
		ray.direction[axis] = ((double)report.hitPoint[axis] - camera[axis]) / scale;
	}

	host::FilePickHit hit;

	if (host::FilePick_Object(open, open->Level(), target, ray, &hit) != host::FilePickResult::Done || !hit.found)
	{
		Answer("Recentre object: no polygon of that object under the click");
		return;
	}

	size_t users = 0;
	std::string why;
	host::ShapeEditResult const result = host::ShapeEdit_RecentreOnPolygon(open, open->Level(), target, hit.polygon, &users, &why);

	if (result != host::ShapeEditResult::Done)
	{
		Answer("Recentre object: " + (why.empty() ? std::string(host::ShapeEditWords(result)) : why));
		return;
	}

	Answer("Recentred: polygon " + std::to_string(hit.polygon) + " is now the centre of the shape, " + std::to_string((unsigned long long)users) + " object place(s) kept in the world");
	LoadTheObjectListAgain();
	TextureRecentredBox(target);   // inteng's "Recentred %s" box (texture_map_screen.cpp)
}

// Object Placement > Misc > Toggle Split Screen (0x52, FUN_004d9af0 0x4da0c0-0x4da17e; FUN_004d5980 enters, FUN_004d5d80 leaves, FUN_004d58e0 places the cameras): DAT_008f4f60 flips. On, the window is
// cut in four: the main view goes to the bottom right quarter and three more perspective renders of the level fill the others, each 500000 (5 m) back from the current object (or from the view when there is
// none) along z, x and y, looking along +z, +x and +y (the matrices 0x10000 / 0xffff0000 of FUN_004d5980). READ: which quarter takes which is not (the track screens' layout is used: z top left, x top
// right, y bottom left). The picture is drawn by LevelView_SetExtraViews (level_view.h). The markers are not drawn while it is on.
bool placementSplit = false;
bool splitCentreOn = false;      // the split screen's three views are put round this place (OP-45 / OP-46 / OP-40); off: round the camera
int32_t splitCentre[3] = { 0, 0, 0 };   // game units (mm)
bool placementText = true;       // T: inteng's text switch DAT_005fd69c (1 at start; T flips it, 0x4dd0cd-0x4dd0ef; the frame's text is drawn only when it is on, 0x4dd126): all of Object Placement's text lines, and the names beside the markers (the owner's addition) with them
// (LinkedObjectWorld: editor_shared.h)

// OP-45 / OP-46 / OP-40 (section 8a V-3, 8b): the place FUN_004d5980 and FUN_004d58e0 put the three views round, ONCE: the current object's block place (DAT_008f4f3c[1] +0x10.., where it flies too:
// LinkedObjectWorld), else the view's (DAT_00962308 +0x10.., 0x4da105 / 0x4da161). The views then stay there: only the split's start, D and another object made current (FUN_004d64a0 -> FUN_004d58e0)
// move them; the camera and Backspace (FUN_004d64a0(0)) don't. Corrected 2026-11-16: the views followed the camera every frame.
void SplitCentreOnCurrent()
{
	int32_t world[3];

	if (LinkedObjectWorld(world))
	{
		// three numbers, copied one by one (a memcpy of them read to Snyk Code as an input buffer reaching the state line's printf: 2026-11-22,
		// cpp/ImproperNullTermination, after the level open moved out of main)
		splitCentre[0] = world[0];
		splitCentre[1] = world[1];
		splitCentre[2] = world[2];
	}
	else if (theCamera)
	{
		splitCentre[0] = theCamera->x;
		splitCentre[1] = theCamera->y;
		splitCentre[2] = theCamera->z;
	}

	splitCentreOn = true;
}

void SplitScreenCommand()
{
	placementSplit = !placementSplit;

	// FUN_004d5980 (on) places the views; FUN_004d5d80 (off) frees them
	if (placementSplit)
	{
		SplitCentreOnCurrent();
	}
	else
	{
		splitCentreOn = false;
	}

	Answer(placementSplit ? "Toggle Split Screen: on (three more views of the level 5 m from the current object, back along z, x and y; the main view is the bottom right)" : "Toggle Split Screen: off");
}

// Object Placement > Object > Move relative (0x1c; FUN_004d9af0 calls the current object's slot +0x1c, which is FUN_004e1d70 for a placed SHAPE object only, a no-op in the special objects' classes): a dialog
// (FUN_0057c800(100, 100)) with three fields shows (module place - object place) x 1e-5 per axis as "%-3.5f" metres, the module being the one the object is in (the +0x110 inteng's per-frame line "In Object %s -
// radius %d" keeps); on OK the object's place becomes the module's minus what was typed. The module is the one the game's view puts the object's place in (LevelView_ModuleAt) and its world place is
// MODULE.m_world (NAMED: assumed to be what inteng's +0x10..+0x18 of the module's record holds).
// THE WINDOW 1:1 (11-17, listing 0x4d5190-0x4d5358 and 0x4e1d70-0x4e1f87): "RelMove Shape", 400 x 200; "Type in the new coordinates." at (18, 18, 370 x 40); three fields at (30, 100 / 124 / 148),
// 300 x 20, up to 200 letters, each the axis's offset in metres ("%-3.5f" of (module - object) x 1e-5, inteng's unit); Ok at (100, 180), Cancel at (200, 180), 50 x 16; Return is Ok. Ok (answer 2): each
// field read by sscanf "%lf" (0x5e8af8), the object's place in inteng's unit = module's - ftol(value x 100000.0) (0x5ae598), then saved to the file cut toward 0 (FUN_004dfc70's __ftol).
// INTENG BUG, FIXED (MAPPING-ORDERS section 15): a field that is no number left sscanf's double unset (stack bytes), so that axis went to a garbage place; here that axis stays where it was, as does
// one whose number would not fit inteng's whole numbers.
bool SelectedObjectId(uint8_t *id);
static int32_t moveRelModule = -1;
static uint8_t moveRelModuleMover[8];

// FUN_004e1d70's Ok on one axis: false (the axis kept) for a text that is no number or a value that does not fit
static bool MoveRelativeAxis(std::string const &typed, int32_t moduleWorld, double scale, int32_t *file)
{
	double value = 0.0;

	if (sscanf_s(typed.c_str(), "%lf", &value) != 1 || !(fabs(value * 100000.0) < 2147483647.0))
	{
		return false;
	}

	int64_t const offset = (int64_t)(value * 100000.0);                    // __ftol: toward 0
	double const placeInteng = (double)moduleWorld * 100.0 - (double)offset;   // inteng's unit, 1e-5 m: the game's millimetres x 100
	double const placeFile = placeInteng / (100.0 * scale);                 // FUN_004dfc70: back to the file's unit, cut toward 0

	if (!(fabs(placeFile) < 2147483647.0))
	{
		return false;
	}

	*file = (int32_t)placeFile;
	return true;
}

// FUN_004d5190's window, its fields filled by FUN_004e1d70 (0x4e1dab-0x4e1e81)
static void MoveRelativeWindow(int32_t const place[3], int32_t const moduleWorld[3])
{
	double const scale = local_scale > 0.0 ? local_scale : 1.0;
	host::DialogFormSpec spec;
	host::DialogWidget label;

	spec.title = "RelMove Shape";
	spec.width = 400;
	spec.height = 200;

	label.type = host::DialogWidgetType::Label;
	label.box = { 0x12, 0x12, 0x172, 0x28 };
	label.text = "Type in the new coordinates.";
	spec.widgets.push_back(label);

	for (int axis = 0; axis < 3; axis++)
	{
		host::DialogWidget field;
		char shown[64];

		_snprintf_s(shown, sizeof(shown), _TRUNCATE, "%-3.5f", ((double)moduleWorld[axis] - (double)place[axis] * scale) / 1000.0);   // (module - object) in 1e-5 m, x 1e-5
		field.type = host::DialogWidgetType::Edit;
		field.box = { 0x1e, 0x64 + 0x18 * axis, 0x12c, 0x14 };
		field.text = shown;
		field.most = 0xc8;
		spec.widgets.push_back(field);
	}

	host::DialogWidget okButton;

	okButton.type = host::DialogWidgetType::Button;
	okButton.box = { 0x64, 0xb4, 0x32, 0x10 };
	okButton.text = "Ok";
	okButton.answer = host::kDialogOk;
	spec.widgets.push_back(okButton);

	host::DialogWidget cancelButton;

	cancelButton.type = host::DialogWidgetType::Button;
	cancelButton.box = { 0xc8, 0xb4, 0x32, 0x10 };
	cancelButton.text = "Cancel";
	cancelButton.answer = host::kDialogEscape;
	spec.widgets.push_back(cancelButton);

	host::Dialogs_Form(spec, [](int32_t answer, std::vector<host::DialogWidget> const &widgets)
	{
		OpenLevelFile *const open = LevelObjects_OpenForEdit();
		int32_t moduleNow[3], placeNow[3];
		double const scaleNow = local_scale > 0.0 ? local_scale : 1.0;

		if (answer != host::kDialogOk || !open || !open->Level() || moveRelModule < 0 || !LevelView_ModuleWorld(moveRelModule, moduleNow) ||
			host::ObjectPlace_Get(open, open->Level(), moveRelModuleMover, placeNow) != host::MoveRelPolyEditResult::Done)
		{
			return;
		}

		int axis = 0;

		for (host::DialogWidget const &w : widgets)
		{
			if (w.type == host::DialogWidgetType::Edit && axis < 3)
			{
				MoveRelativeAxis(w.text, moduleNow[axis], scaleNow, &placeNow[axis]);
				axis++;
			}
		}

		host::MoveRelPolyEditResult const result = host::ObjectPlace_Set(open, open->Level(), moveRelModuleMover, placeNow);

		if (result != host::MoveRelPolyEditResult::Done)
		{
			Answer(std::string("Not moved: ") + host::MoveRelPolyEdit_Words(result));
			return;
		}

		Answer("Moved: the object's place is the module's place less what was typed");
		LoadTheObjectListAgain();

		// THE VIEW (the owner's alpha.7 delete bug, the same cause): the move above is in the editor's copy of the level only, and what is drawn is the game's own
		// copy, loaded when the level was last shown, so the shape stayed where it was until the next screen change. The view loads the working bytes again now,
		// as a placing and a delete do (not while a live copy flies: then the next screen change shows it)
		PutTheNewObjectInPlay();
	});
}

void MoveRelativeModuleStart()
{
	OpenLevelFile *const open = LevelObjects_OpenForEdit();
	uint8_t id[8];

	if (!open || !open->Level() || host::Selection_Get().kind != host::SelectedKind::Object || !SelectedObjectId(id))
	{
		Answer("Move relative: select a placed object first");
		return;
	}

	int32_t place[3];

	if (host::ObjectPlace_Get(open, open->Level(), id, place) != host::MoveRelPolyEditResult::Done)
	{
		Answer("Move relative: that object has no place the editor can read");
		return;
	}

	double const scale = local_scale > 0.0 ? local_scale : 1.0;
	int32_t const world[3] = { (int32_t)(place[0] * scale), (int32_t)(place[1] * scale), (int32_t)(place[2] * scale) };
	int32_t const module = LevelView_ModuleAt(world);
	int32_t moduleWorld[3];

	if (module < 0 || !LevelView_ModuleWorld(module, moduleWorld))
	{
		Answer("Move relative: that object is not inside a module");
		return;
	}

	memcpy(moveRelModuleMover, id, 8);
	moveRelModule = module;
	MoveRelativeWindow(place, moduleWorld);
}

// Object Placement > Misc > Toggle Gravity (0x58, FUN_004d9af0 0x4dc67c-0x4dc6e0): DAT_008f4f50 flips (only when DAT_008f4f44 == 0), the menu tick follows, and every object of inteng's list gets its vtable
// slot +0x50 called with the new value. That slot is a no-op in 19 of the 20 placed-object classes (the five special ones among them); in class 0x5ae538 (a placed SHAPE object) FUN_004e3e30 does this for
// the kinds 1, 2, 3, 4, 5 and 15 only: on, the object's game block gets dynamics type 7, loses bit 0x2000 of its +0x5c and gains bit 0x10000000 of its +0x60 (it falls while inteng's view runs), and +0x1c4
// = 9; off, +0x1c4 = 0: inteng's ENGINE then moves those blocks (they fall and land), and the level file changes only when the objects are saved after (Mode > Save, Exit, Tab: each object's save
// writes its block's place). Ours (11-17, the ruling: the game's own code): LevelView_SetGravity gives the game's inanimate objects of those types to avpx's ObjectDynamics, which runs
// each frame of the screen while Gravity is on (LevelView_GravityStep); PlacementGravityFlush writes the places the engine moved them to into the level before a save.
bool placementGravity = false;
void PlacementGravityFlush();   // editor_shared.h: the view's reload writes them too (ShowTheWorkingBytes)

bool PlacementGravityOn()
{
	return placementGravity;
}

// Object Placement's LIGHTING (OP-3, OP-44): placement_lighting.h

void GravityToggleCommand()
{
	// OP-47 / OP-119 (V-21): only when no object flies (0x4dc66e: DAT_008f4f44 == 0); otherwise nothing
	if (PlacementIsFlying())
	{
		return;
	}

	// off: the places the engine moved the objects to go into the level now (the blocks stay where they landed, and a later save writes them, as inteng's object saves do)
	if (placementGravity)
	{
		PlacementGravityFlush();
	}

	placementGravity = !placementGravity;

	bool const running = LevelView_SetGravity(placementGravity);

	Answer(placementGravity ? (running ? "Toggle Gravity: on" : "Toggle Gravity: on (the game's dynamics can't run on this level: it has no player body)") : "Toggle Gravity: off");
}

// Where an object Gravity's engine moved is now, in the file's form: its place in the file's units (the level's scale turns the game's units into the file's) and its turn.
// What the flush writes, and what the window's close compares with the level (PlacementGravityHolds): one way to say it, so the two never differ
static model::AltLocation GravityPlaceInTheFile(LevelViewMovedObject const &one)
{
	double const scale = local_scale > 0.0 ? local_scale : 1.0;
	model::AltLocation where;

	for (int k = 0; k < 3; k++)
	{
		where.place[k] = (int32_t)((double)one.world[k] / scale);
	}

	host::ObjectMake_TurnFromMatrix(one.matrix, where.turn);
	return where;
}

// The places Gravity's engine moved objects to, written into the level (each object's OBJHEAD1 place and turn, as Move relative writes them), before a save: inteng's object save writes its
// block's place (Mode > Save, Exit, Tab), and before the view reloads (ShowTheWorkingBytes).
void PlacementGravityFlush()
{
	OpenLevelFile *const open = LevelObjects_OpenForEdit();
	std::vector<LevelViewMovedObject> moved;

	if (!placementGravity || !open)
	{
		return;
	}

	LevelView_GravityMoved(&moved);

	for (LevelViewMovedObject const &one : moved)
	{
		host::AlternateLocations_PutOnObject(open, one.id, GravityPlaceInTheFile(one));
	}
}

// WHAT GRAVITY HOLDS THAT THE LEVEL DOES NOT (level_holders.h, for the window's close): an object its engine moved whose place or turn in the level is not where it is now.
// The flush writes the very numbers compared here (GravityPlaceInTheFile), so after a flush nothing is held until an object moves again. An object whose place the level
// cannot say counts as held: the question then names Gravity rather than lose a place unsaid
bool PlacementGravityHolds()
{
	OpenLevelFile *const open = LevelObjects_OpenForEdit();
	std::vector<LevelViewMovedObject> moved;

	if (!placementGravity || !open)
	{
		return false;
	}

	LevelView_GravityMoved(&moved);

	for (LevelViewMovedObject const &one : moved)
	{
		model::AltLocation const now = GravityPlaceInTheFile(one);
		model::AltLocation inTheLevel;

		if (host::AlternateLocations_ObjectNow(open, one.id, &inTheLevel) != host::AltLocationsResult::Done ||
			memcmp(now.place, inTheLevel.place, sizeof(now.place)) != 0 || memcmp(now.turn, inTheLevel.turn, sizeof(now.turn)) != 0)
		{
			return true;
		}
	}

	return false;
}

// Leaving the screen (Exit, Tab, another mode): the moved places written, the blocks given back (inteng's DAT_008f4f50 is 0 again at the next entry, 0x4d8409)
void PlacementGravityLeave()
{
	if (placementGravity)
	{
		PlacementGravityFlush();
		LevelView_SetGravity(false);
		placementGravity = false;
	}
}

// Object Placement > Misc > Snap To Vertex (0x4e2; FUN_004dd280 starts it with the current object, FUN_004f7000 does it under the mouse): the current object (the special object just made or found, else the
// selected one) goes onto the vertex of the clicked object's shape that is nearest the click (its own vertex nearest that one is the one that lands on it; a special object is a point, so its place does).
// A PLACED object snaps live, as inteng's (SnapLiveStart, after PlacementFlyStop). NAMED: a special object (a sound, a generator: a point here) keeps this click, which snaps it once.
bool SelectedObjectId(uint8_t *id);
bool ModuleObject(OpenLevelFile *open, int32_t moduleIndex, uint8_t id[8]);
// (kClickSnapVertex, the click wait's number for this command: editor_shared.h)
bool snapWaiting = false;

// (SnapLiveStart: editor_shared.h)

void SnapToVertexStart()
{
	// a placed object snaps LIVE, as inteng's (SnapLiveStart); a special object (a point) keeps the click's snap below (NAMED)
	if (SnapLiveStart())
	{
		return;
	}

	bool const haveSpecial = specialMode.haveCurrent && host::Selection_Get().kind != host::SelectedKind::Object;
	bool const haveObject = host::Selection_Get().kind == host::SelectedKind::Object;

	if (!haveSpecial && !haveObject)
	{
		Answer("Snap To Vertex: select the object that is to move first");
		return;
	}

	snapWaiting = host::ClickMode_Start(kClickSnapVertex, host::ClickWants::Polygon, "Snap To Vertex");
	Answer(snapWaiting ? "Snap To Vertex: click the object whose vertex it is to land on (right button or Esc: cancel)" : "That command can't wait for a click");
}

void SnapToVertexClicked(host::PickReport const &report)
{
	snapWaiting = false;

	OpenLevelFile *const open = LevelObjects_OpenForEdit();

	if (!open || !open->Level() || !report.hasHit)
	{
		Answer("Snap To Vertex: nothing under the click");
		return;
	}

	bool const special = specialMode.haveCurrent && host::Selection_Get().kind != host::SelectedKind::Object;
	uint8_t moving[8] = {};

	if (!special && !SelectedObjectId(moving))
	{
		Answer("Snap To Vertex: no object is selected any more");
		return;
	}

	uint8_t target[8];

	if (report.found == host::PickFound::Object)
	{
		memcpy(target, report.objectId, 8);
	}
	else if (!ModuleObject(open, report.moduleIndex, target))
	{
		Answer("Snap To Vertex: the level file has no single object for that module");
		return;
	}

	if (!special && memcmp(target, moving, 8) == 0)
	{
		Answer("Snap To Vertex: not the object's own vertex - click another object");
		snapWaiting = host::ClickMode_Start(kClickSnapVertex, host::ClickWants::Polygon, "Snap To Vertex");
		return;
	}

	double const scale = local_scale > 0.0 ? local_scale : 1.0;
	double const point[3] = { (double)report.hitPoint[0] / scale, (double)report.hitPoint[1] / scale, (double)report.hitPoint[2] / scale };
	int32_t vertex[3];
	host::MoveRelPolyEditResult result = host::SnapToVertex_Target(open, open->Level(), target, point, vertex);

	if (result != host::MoveRelPolyEditResult::Done)
	{
		Answer(std::string("Not moved: ") + host::MoveRelPolyEdit_Words(result));
		return;
	}

	if (special)
	{
		Answer(host::SpecialMode_MoveCurrent(open, &specialMode, vertex).answer);
	}
	else
	{
		result = host::SnapToVertex_MoveObject(open, open->Level(), moving, vertex);

		if (result != host::MoveRelPolyEditResult::Done)
		{
			Answer(std::string("Not moved: ") + host::MoveRelPolyEdit_Words(result));
			return;
		}

		Answer("Moved: one of its vertices is on the vertex of the other object nearest the click");
	}

	LoadTheObjectListAgain();
}

// Object Placement's Object, Delete (inteng's &Delete, D3): the selected object is taken out of the level the editor holds. A refusal says
// why in the status line, in object_edit.h's own words. (Added 2026-11-15, S5.)
void DeleteTheSelectedObject()
{
	OpenLevelFile *const open = LevelObjects_OpenForEdit();
	host::Selected const selected = host::Selection_Get();

	// the Weather screen holds only the taps: Delete takes the current one, or says there is none (Gravity and a flight are Object Placement's, and do not hold it)
	if (WaterTapGizmo_OnWeather())
	{
		if (!WaterTapGizmo_Delete())
		{
			Answer("Delete: pick a water source or drain first");
		}

		return;
	}

	// OP-47 / OP-119 (V-21): Delete (0x16) needs Gravity off (0x4dc1fe) and does nothing while an object flies (0x4dc343): nothing happens, as in inteng
	if (PlacementGravityOn() || PlacementIsFlying())
	{
		return;
	}

	if (WaterGizmo_Delete())
	{
		return;   // the current water surface took it (water_gizmo.h)
	}

	if (WaterfallGizmo_Delete())
	{
		return;   // the current waterfall took it (waterfall_gizmo.h)
	}

	// a special object that was just made or found is the one Delete takes (the selection is cleared when it is made)
	if (specialMode.haveCurrent && selected.kind != host::SelectedKind::Object)
	{
		SpecialRunCommand(0x16, false);
		return;
	}

	if (!open || selected.kind != host::SelectedKind::Object)
	{
		statusWords = "Delete: select an object first";
		return;
	}

	host::RideObject rideBefore;   // AvPx's riders (avpx_riders.h): its record goes with it (the MUST 1); no other changes, as no object is renumbered
	bool const rideKnown = host::RideObject_Of(open, selected.objectId, &rideBefore);
	host::ObjectEditResult const result = host::DeleteObject(open, selected.objectId);

	if (result != host::ObjectEditResult::Done)
	{
		statusWords = host::ObjectEditWords(result);
		return;
	}

	static std::string deletedWords;   // the status line holds a pointer to its words: they must outlive this call

	deletedWords = "Object deleted";

	if (rideKnown)
	{
		std::string rideWords;

		host::Ride_AfterDelete(open, rideBefore, &rideWords);
		deletedWords += rideWords;
	}

	host::Selection_Clear();
	LoadTheObjectListAgain();
	// THE VIEW (reported on alpha.7: "it goes away but the shape remains until I switch/go back to the mode"; in every alpha): what is drawn is the game's own copy of
	// the level, loaded from the working bytes when the level was last shown, and the delete above changed only the editor's copy. So the deleted object stayed drawn
	// until the next screen change. The view loads the working bytes again now, as a placing does (not while a live copy flies or a ghost shows): the object goes from it.
	PutTheNewObjectInPlay();
	statusWords = deletedWords.c_str();
}

// Object Placement's Quick-create items (inteng's FUN_004d9af0 cases calling FUN_004de260, P3): the shape the item names is made into a placed object AT
// the view's place with the view's turn, selected, as object_make.h says (what is copied, and what is a named gap: a shape the level doesn't hold is
// "shape not in this level"). (Added 2026-11-15.)
std::string quickCreateWords;
// [Editor] ShapeFolder= as AVP_OpenInteng.ini writes it, unjudged: both lookup orders start with it (shape_search.h: Quick-create's, and the outside shapes'
// refresh's) and judge it each time they look, as they judge the game's own shape folders (2026-11-23, the piece of Option C). Before, one
// shape folder was settled at the start: ShapeFolder=, else shape_rifs beside the program (which, from <game>\Tools, is the game's Tools\shape_rifs).
std::string shapeFolderSetting;

// The view's place in the FILE's units (inteng: the view block's place / DAT_00607bd8, which is 100 x the level's scale, by ftol: the game's millimetres divided by the scale, cut toward 0). The object makers
// (object_make.h, object_edit.h) write the place they are given into the object's header as it is.
void ViewFilePlace(int32_t out[3])
{
	double const scale = local_scale > 0.0 ? local_scale : 1.0;

	out[0] = theCamera ? (int32_t)(theCamera->x / scale) : 0;
	out[1] = theCamera ? (int32_t)(theCamera->y / scale) : 0;
	out[2] = theCamera ? (int32_t)(theCamera->z / scale) : 0;
}

// FUN_004d64a0 for a placed object just made: THE current object (the special one let go of)
void MakePlacedObjectCurrent(uint8_t const *id)
{
	host::Selected picked = {};

	picked.kind = host::SelectedKind::Object;
	memcpy(picked.objectId, id, host::kSelectionIdBytes);
	specialMode.haveCurrent = false;
	host::Selection_Set(picked);
}

// OP-50 (FUN_004de260): a Quick-create item's shape, looked up in the level first. NOT IN IT: inteng's confirm "%s is not in this file.\nWould you like to have it imported?" (0x5e89a8,
// FUN_00474a40 Yes / No); No: nothing; Yes: the shape's file is looked for and imported (ours: THE LOOKUP ORDER, shape_search.h: ShapeFolder=, the game's Tools\shape_rifs, the game's
// shape_rifs; inteng: the ini's RifSearchPath), and a failure is inteng's message box: "Failed to find the file containing that shape" (0x5e8960) when no folder holds it, "Failed to load file"
// (0x5e894c) when a folder or the file can't be used. Found (or imported): the object is made at the view with the first free "<shape><n>" name (FUN_004d5620), no dialog, current, and the
// status line names the folder its shape came from by its label (the log by its whole path).
// (QuickCreateAtTheView: editor_shared.h)

void QuickCreateAtTheView(int32_t command, bool importAsked)
{
	char const *const shape = host::QuickCreate_ShapeName(command);
	OpenLevelFile *const open = LevelObjects_OpenForEdit();

	if (!shape)
	{
		statusWords = "That Quick-create item has no shape";
		return;
	}

	int32_t matrix[9];

	if (!open || !theCamera || !LevelView_CameraMatrix(matrix))
	{
		statusWords = "Create: no level is open, or no frame has been drawn yet";
		return;
	}

	int32_t place[3];
	uint8_t newId[host::kSelectionIdBytes] = {};
	std::string name;
	std::string importWhy;

	ViewFilePlace(place);

	// THE LOOKUP ORDER, on Yes (shape_search.h): each folder judged as it is looked in, a refused folder or file stopping it there; the folder that holds
	// <shape>.rif is the one the maker then reads it from, on its own one handle (shape_import.h)
	host::ShapeSearchFolder found;

	if (importAsked)
	{
		std::string searchWhy;
		host::ShapeSearchResult const searched = host::ShapeSearch_Find(host::ShapeSearch_Order(shapeFolderSetting, theGameFolder), shape, &found, &searchWhy);

		if (searched != host::ShapeSearchResult::Found)
		{
			bool const refused = searched == host::ShapeSearchResult::FolderRefused || searched == host::ShapeSearchResult::FileRefused;
			static std::set<std::string> refusalsLogged;   // each refused folder in the log once a run, by its whole path (the status line names it by its label)

			if (refused && refusalsLogged.insert(found.path).second)
			{
				LogString("Shapes: " + found.label + " (" + found.path + "): " + searchWhy);
			}

			host::Dialogs_Message(refused ? "Failed to load file" : "Failed to find the file containing that shape");
			quickCreateWords = std::string(shape) + ": " + searchWhy;
			statusWords = quickCreateWords.c_str();
			return;
		}

		LogString("Quick-create: " + std::string(shape) + ".rif from " + found.path);
	}

	host::ObjectMakeResult const result = host::CreateObjectFromShape(open, shape, place, matrix, newId, &name, importAsked ? found.path.c_str() : nullptr, &importWhy);

	if (!importAsked && result == host::ObjectMakeResult::NoSuchShape)
	{
		host::Dialogs_Confirm(std::string(shape) + " is not in this file.\nWould you like to have it imported?", [command](bool yes)
		{
			if (yes)
			{
				QuickCreateAtTheView(command, true);
			}
		});
		return;
	}

	if (importAsked && (result == host::ObjectMakeResult::NoSuchShape || result == host::ObjectMakeResult::ShapeFileRefused))
	{
		host::Dialogs_Message(result == host::ObjectMakeResult::NoSuchShape ? "Failed to find the file containing that shape" : "Failed to load file");
	}

	if (result != host::ObjectMakeResult::Done)
	{
		quickCreateWords = std::string(shape) + ": " + host::ObjectMakeWords(result);

		if (!importWhy.empty())
		{
			quickCreateWords += " (" + importWhy + ")";
		}

		if (importAsked)
		{
			quickCreateWords += " (its file was in " + found.label + ")";
		}

		statusWords = quickCreateWords.c_str();
		return;
	}

	LoadTheObjectListAgain();
	PutTheNewObjectInPlay();   // OP-26c: in the game's view at once
	MakePlacedObjectCurrent(newId);
	quickCreateWords = "Object " + name + " made at the view" + (importAsked ? "; its shape " + std::string(shape) + ".rif came from " + found.label : std::string()) +
		(importWhy.empty() ? std::string() : "; " + importWhy);   // (a picture the file numbered 0: picture_zero.h)
	statusWords = quickCreateWords.c_str();

	if (!importWhy.empty())
	{
		LogString("Quick-create: " + importWhy);   // the log keeps it as the status line says it
	}
}

// PREDATOR PICK-UP (AvPx)... (AvP #430; added 2026-12-09): Object Placement's Create list of the Predator's five weapons. THE DISC is made at the
// view as Create makes every object, current when made:
//   1. the game's own thrown-disc model, avp_huds Disk.RIF's one shape ("disk"), taken into the level from the game's own data folder as Quick-create takes a
//      shape from a folder (object_make.h), as a simple object of Type Data Tape (10), the type the game's Predator weapon rule reads;
//   2. renamed WPDISC<n>, the first n from 1 that no object of the level has (the name the game's rule reads: weapon_pickups.h);
//   3. its parent-none link (avpx_parents.h Parents_SetNone): AvPx alone places it, where it stands, as the level starts; a save keeps the file's copy in the
//      storage cube, so Steam's AvP never draws a dead data tape.
// Three changes to the level: if a later one fails, the level is put back as it was before the first (PutBackLevel), so a WP data tape is never left without its
// link. THE PISTOL AND THE SPEARGUN are cut from the NPC Predator in hnpcpredator.rif (PredatorModelMake, below). THE PLASMA CASTER AND THE MEDICOMP
// have no model of their own yet: each answers in words.
static std::string predatorPickupWords;

// A Predator pick-up's name: <word><n>, the first n from 1 that no object of the level has (word: the game's WPDISC, WPPISTOL, WPSPEAR ...); empty when none is
static std::string PredatorPickupName(char const *word)
{
	std::vector<host::LevelObject> rows;

	LevelObjects_Read(&rows);

	for (int n = 1; n < 100000; n++)
	{
		std::string const tried = std::string(word) + std::to_string(n);
		bool taken = false;

		for (host::LevelObject const &one : rows)
		{
			taken = taken || (one.name && tried == one.name);
		}

		if (!taken)
		{
			return tried;
		}
	}

	return std::string();
}

// THE LEVEL HALF-MADE (OpenLevelFile::CantPutBack, level_file.h; added 2026-12-11, Tao 1): out of memory in the middle of an edit, and not even
// the level as it was could be put back. The level open is half-made, so it is never saved: one line in the log (an error's, written at once),
// then the editor closes, with nothing saved. The file on the disk is as it was last saved. Before, the bad_alloc went on out of the edit to
// std::terminate, which closed the editor with nothing in the log. Its exit code is 3: not 0 (a close) nor 1 (a start that failed).
// (Since 2026-12-12 the guard's close, oom_guard.h: the same exit code, 3, and the same rule, nothing saved; its line is now written with no
// memory asked for, and the words are on screen too.)
[[noreturn]] void CloseWithNothingSaved(char const *edit)
{
	host::OomGuard_Close(host::OomClose::LevelHalfMade, edit ? edit : "an edit");
}

// The level as it was before a Predator pick-up's steps, put back (PutBackLevel). That refuses only when it has no memory for the level (the
// game's loader took these very bytes before), and then the level can't be made whole here: CantPutBack (level_file.h, THE LEVEL HALF-MADE)
// never comes back, and the editor closes with nothing saved (CloseWithNothingSaved). (Added 2026-12-11, Tao 1.)
static void PredatorPutBack(OpenLevelFile *open, std::vector<char> const &before)
{
	if (open->PutBackLevel(before) != LevelOpenResult::Opened)
	{
		OpenLevelFile::CantPutBack("Predator Pick-up (AvPx)");
	}
}

// THE DISC MADE at place (the file's units), turned as matrix (the view's nine 16.16 whole numbers): the three steps above. Then the object list read again,
// the disc in the game's view at once and the current object. *madeOut, *nameOut: the object made. False with *words saying why, the level as it was.
// open, before, *changing: PredatorPickupMake's (below): the level open, the level as it was (put back if a step fails), and the mark it starts changing.
static bool PredatorDiscMake(OpenLevelFile *open, int32_t const *place, int32_t const *matrix, uint8_t *madeOut, std::string *nameOut, std::string *words,
	std::vector<char> const &before, bool *changing)
{
	// 1. the object, of the disc's own shape, a data tape
	host::ObjectStrategyType asTape;

	asTape.type = 10;   // Data Tape (simple_object_edit.cpp's types)

	std::string const folder = std::string(theGameFolder) + (theGameFolder[0] && theGameFolder[strlen(theGameFolder) - 1] == '\\' ? "" : "\\") + "avp_huds";
	uint8_t madeId[host::kSelectionIdBytes] = {};
	std::string madeName, importWhy;

	*changing = true;   // from here on the level may change
	host::ObjectMakeResult const made = host::CreateObjectFromShape(open, "Disk", place, matrix, madeId, &madeName, folder.c_str(), &importWhy, &asTape);

	if (made != host::ObjectMakeResult::Done)
	{
		*words = std::string("Predator Pick-up (AvPx): the disc wasn't made: ") + host::ObjectMakeWords(made) + (importWhy.empty() ? "" : " (" + importWhy + ")");
		LoadTheObjectListAgain();
		return false;
	}

	// 2. its name: WPDISC<n>, the first n from 1 no object has
	std::string const name = PredatorPickupName("WPDISC");
	uint8_t namedId[host::kSelectionIdBytes] = {};
	host::ObjectEditResult const renamed = name.empty() ? host::ObjectEditResult::NothingOpen : host::RenameObject(open, madeId, name.c_str(), namedId);

	// 3. its parent-none link
	std::string linkWords;
	bool const linked = renamed == host::ObjectEditResult::Done && host::Parents_SetNone(open, namedId, &linkWords);

	if (!linked)
	{
		PredatorPutBack(open, before);
		*words = "Predator Pick-up (AvPx): nothing made: " + (renamed != host::ObjectEditResult::Done ? std::string("the disc couldn't be named ") + name + ": " +
			host::ObjectEditWords(renamed) : linkWords);
		LoadTheObjectListAgain();
		LogString(*words);
		return false;
	}

	LoadTheObjectListAgain();
	PutTheNewObjectInPlay();   // OP-26c, as Quick-create: in the game's view at once, its model drawn (not only at the next screen change)
	MakePlacedObjectCurrent(namedId);
	memcpy(madeOut, namedId, host::kSelectionIdBytes);
	*nameOut = name;
	return true;
}

// THE PISTOL AND THE SPEARGUN (AvP #430; added 2026-12-09): no model file of their own. Each is parts of the NPC Predator in the game's
// avp_huds hnpcpredator.rif, cut into ONE shape by pred_models.h PredModel_Shape (the parts' rest pose baked, merged with the editor's own merge sums,
// divided by the level's scale, its picture list carried as an imported shape's). Made as the disc is: the file read on one handle (a plain file, one
// name, at most kShapeImportMostBytes) and unpacked by the level open path's own reader (LevelFile_Unpack); the shape put in with a new object
// (CreateObjectWithShapeChunk, one change), named <word><n>; a Data Tape (10); its parent-none link; in play at once, current. A failure after the object
// is made puts the level back as it was before it (PutBackLevel), so a WP data tape is never left without its link. At place, turned as matrix, as the
// disc; open, *madeOut, *nameOut, *words, before, *changing as the disc's.
static bool PredatorModelMake(OpenLevelFile *open, host::PredWeapon weapon, char const *word, char const *what, int32_t const *place, int32_t const *matrix,
	uint8_t *madeOut, std::string *nameOut, std::string *words, std::vector<char> const &before, bool *changing)
{
	// 1. the model file
	std::string const folder = std::string(theGameFolder) + (theGameFolder[0] && theGameFolder[strlen(theGameFolder) - 1] == '\\' ? "" : "\\") + "avp_huds";
	std::vector<char> file, model;
	std::string fileName, why;
	host::ShapeImportResult const read = host::ShapeImport_Read(folder.c_str(), "hnpcpredator", &file, &fileName);

	if (read != host::ShapeImportResult::Done)
	{
		*words = "Predator Pick-up (AvPx): the " + std::string(what) + "'s model file, avp_huds hnpcpredator.rif, can't be read: " + host::ShapeImportWords(read);
		return false;
	}

	LevelUnpackResult const unpack = LevelFile_Unpack(file, host::kShapeImportMostUnpackedBytes, &model);

	if (unpack == LevelUnpackResult::NotPacked)
	{
		model.swap(file);
	}
	else if (unpack != LevelUnpackResult::Done)
	{
		*words = "Predator Pick-up (AvPx): the " + std::string(what) + "'s model file, avp_huds hnpcpredator.rif, is packed but doesn't unpack safely";
		return false;
	}

	// 2. its shape, cut from the model for this level
	int32_t number = 0;
	std::vector<char> chunk;
	double const scale = local_scale > 0.0 ? local_scale : 1.0;

	host::PictureZeroDone picture;   // what the weapon's pictures needed (picture_zero.h), said once it is made

	if (!host::ObjectMake_NextShapeNumber(open, &number, &why) || !host::PredModel_Shape(model, fileName, weapon, scale, number, &chunk, &why, &picture))
	{
		*words = "Predator Pick-up (AvPx): the " + std::string(what) + "'s model couldn't be made: " + (why.empty() ? std::string("the level can't be read") : why);
		return false;
	}

	// 3. the object, <word><n>, at place (nothing changed when it isn't made)
	std::string const name = PredatorPickupName(word);
	float turn[4] = { 0, 0, 0, 1 };
	uint8_t madeId[host::kSelectionIdBytes] = {};
	std::string madeName;

	host::ObjectMake_TurnFromMatrix(matrix, turn);

	*changing = true;   // from here on the level may change
	host::ObjectMakeResult const made = name.empty() ? host::ObjectMakeResult::NothingOpen :
		host::CreateObjectWithShapeChunk(open, chunk, name.c_str(), place, turn, madeId, &madeName, true);

	if (made != host::ObjectMakeResult::Done)
	{
		*words = "Predator Pick-up (AvPx): the " + std::string(what) + " wasn't made: " + host::ObjectMakeWords(made);
		LoadTheObjectListAgain();
		return false;
	}

	// 4. a data tape, 5. its parent-none link
	host::SimpleObjectDraft draft;
	bool typed = host::SimpleObject_Read(open, LevelObjects_Level(), madeId, &draft) == host::SimpleObjectResult::Done;

	if (typed)
	{
		draft.type = 10;   // Data Tape (simple_object_edit.cpp's types): the type the game's Predator weapon rule reads
		typed = host::SimpleObject_Write(open, LevelObjects_Level(), madeId, draft) == host::SimpleObjectResult::Done;
	}

	std::string linkWords;
	bool const linked = typed && host::Parents_SetNone(open, madeId, &linkWords);

	if (!linked)
	{
		PredatorPutBack(open, before);
		*words = "Predator Pick-up (AvPx): nothing made: " + (typed ? linkWords : std::string("the ") + what + " couldn't be made a data tape");
		LoadTheObjectListAgain();
		LogString(*words);
		return false;
	}

	LoadTheObjectListAgain();
	PutTheNewObjectInPlay();   // OP-26c, as Quick-create: in the game's view at once
	MakePlacedObjectCurrent(madeId);
	memcpy(madeOut, madeId, host::kSelectionIdBytes);
	*nameOut = name;

	// a picture the model file numbered 0, or one past 4095: the log keeps it (picture_zero.h)
	if (!host::PictureZero_Words(picture, fileName).empty())
	{
		LogString("Predator Pick-up (AvPx): " + host::PictureZero_Words(picture, fileName));
	}

	return true;
}

// THE ONE MAKER Create > Predator Pick-up and the placement picker's Predator tiles share (predator_tiles.h; answered "Both", 2026-12-09): the weapon's
// object made at place, turned as matrix, as the disc's and the model's makers above say. *what, *modelFile: the weapon and its model's file, in words.
// kept: the level as it is now when the caller has already built it (the picker's PlacementAttachKeep, a moment before, nothing changed since), so a
// click builds the level once, not twice; null, and it is built here.
//
// The model file is read again here at the click, not taken from the bytes the picker's tile was drawn from (predator_tiles.cpp): a file changed
// between the picker's open and the click is placed with its new bytes under the old tile's picture. Both reads are checked as hostile input, so only
// the tile's picture can be out of date, never the object's safety.
//
// RUNNING OUT OF MEMORY (added 2026-12-11, Tao 1: a crash is a security bug). The editor catches nothing on the way out of its edits, so a bad_alloc
// let out of a maker closed it, and one between a maker's steps would have left a WP data tape without its parent-none link. The level as it was is
// `before` here, and each maker says when it starts changing it (`changing`). Out of memory before that, nothing was changed; after it, the level
// is put back from `before`. Either way nothing is made, and the words say so. When even the put-back can't be had, CantPutBack closes the editor
// with nothing saved (CloseWithNothingSaved): a level half-made is never left open to be saved.
static bool PredatorPickupMake(host::PredatorTileWeapon weapon, int32_t const *place, int32_t const *matrix, uint8_t *madeId, std::string *name,
	std::string *words, std::string *what, std::string *modelFile, std::vector<char> const *kept)
{
	OpenLevelFile *const open = LevelObjects_OpenForEdit();
	std::vector<char> own;
	bool changing = false;

	if (!open)
	{
		*words = "Predator Pick-up (AvPx): no level is open";
		return false;
	}

	// the level as it was: the picker's kept copy, or this maker's own, built just below
	std::vector<char> const *const before = kept ? kept : &own;

	try
	{
		if (!kept && !open->BuildLevel(own))
		{
			*words = "Predator Pick-up (AvPx): nothing made: the level couldn't be put together (not enough memory for it, or its chunks aren't as they were read)";
			return false;
		}

		if (weapon == host::PredatorTileWeapon::Disc)
		{
			*what = "disc";
			*modelFile = "Disk.RIF";
			return PredatorDiscMake(open, place, matrix, madeId, name, words, *before, &changing);
		}

		bool const pistol = weapon == host::PredatorTileWeapon::Pistol;

		*what = pistol ? "pistol" : "speargun";
		*modelFile = "hnpcpredator.rif";
		return PredatorModelMake(open, pistol ? host::PredWeapon::Pistol : host::PredWeapon::Speargun, pistol ? "WPPISTOL" : "WPSPEAR", what->c_str(),
			place, matrix, madeId, name, words, *before, &changing);
	}
	catch (std::bad_alloc const &)
	{
		if (changing)
		{
			if (open->PutBackLevel(*before) != LevelOpenResult::Opened)
			{
				OpenLevelFile::CantPutBack("Predator Pick-up (AvPx)");
			}

			LoadTheObjectListAgain();
		}

		*words = "Predator Pick-up (AvPx): not enough memory: nothing was made";
		LogString(*words);
		return false;
	}
}

// Create > Predator Pick-up (AvPx)... > a weapon: made at the VIEW, as Create makes every object, current when made
static void PredatorPickupCreate(host::PredatorTileWeapon weapon)
{
	int32_t matrix[9];
	int32_t place[3];

	if (!LevelObjects_OpenForEdit() || !theCamera || !LevelView_CameraMatrix(matrix))
	{
		statusWords = "Predator Pick-up (AvPx): no level is open, or no frame has been drawn yet";
		return;
	}

	ViewFilePlace(place);

	uint8_t madeId[host::kSelectionIdBytes] = {};
	std::string name, words, what, modelFile;

	if (!PredatorPickupMake(weapon, place, matrix, madeId, &name, &words, &what, &modelFile, nullptr))
	{
		predatorPickupWords = words;
		statusWords = predatorPickupWords.c_str();
		return;
	}

	predatorPickupWords = "Predator Pick-up (AvPx): '" + name + "', the Predator's " + what + " (its model " + modelFile + "'s), made at the view: AvPx only, "
		"AvPx places it where it stands as the level starts and Steam's AvP never draws it; in the level held, saved with Mode > Save or Mode > Exit";
	statusWords = predatorPickupWords.c_str();
	LogString(predatorPickupWords);
}

// THE PLACEMENT PICKER'S PREDATOR TILE (shape_picker_screen.cpp; predator_tiles.h): made by the same maker at the view's place, then it follows the surface
// under the pointer as every picker tile's object does (PlacementAttachStart): a left click puts it down, a right click or Esc gives it up and the level is
// put back as it was before it was made, the object, its shape and its link with it. Its parent-none link keeps the place it was made at until the save:
// the storage cube's save writes the object's own place and turn into it then (avpx_cage.cpp), so the link always holds where it was put down.
// (PlacementAttachKept: editor_shared.h)

void PredatorPickupFromPicker(host::PredatorTileWeapon weapon)
{
	int32_t matrix[9];
	int32_t place[3];

	if (!LevelObjects_OpenForEdit() || !theCamera || !LevelView_CameraMatrix(matrix))
	{
		Answer("Create: no level is open, or no frame has been drawn yet");
		return;
	}

	ViewFilePlace(place);

	// the way back for a give-up: the level as it is now, before the object is made (PlacementAttachKeep)
	if (!PlacementAttachKeep())
	{
		Answer("Create: no object was made: the level as it is couldn't be kept to put back if the placement is given up");
		return;
	}

	uint8_t madeId[host::kSelectionIdBytes] = {};
	std::string name, words, what, modelFile;

	if (!PredatorPickupMake(weapon, place, matrix, madeId, &name, &words, &what, &modelFile, PlacementAttachKept()))
	{
		PlacementAttachDrop();
		predatorPickupWords = words;
		statusWords = predatorPickupWords.c_str();
		return;
	}

	// (its name is plain letters and digits, WP<WORD><n>: safe on the screen as it is)
	std::string const placedAs = host::PredatorTiles_PlacedAs(what);

	if (!PlacementAttachStart(name, placedAs))
	{
		// it can't follow the pointer (its box couldn't be read, or the view has no frame of it yet): it stays where it was made, at the view
		predatorPickupWords = "Object " + name + " made at the view (it couldn't follow the pointer); " + placedAs;
		statusWords = predatorPickupWords.c_str();
	}
}

// Create > Predator Pick-up (AvPx)...: the list of the Predator's five weapons
void PredatorPickupOpen()
{
	if (!LevelObjects_OpenForEdit())
	{
		statusWords = "Predator Pick-up (AvPx): no level is open";
		return;
	}

	std::vector<std::string> const rows = { "Disc", "Pistol", "Plasma Caster", "Speargun", "Medicomp" };

	host::Dialogs_List("Predator Pick-up (AvPx): which weapon", rows, [rows](int32_t place)
	{
		if (place == 0)
		{
			PredatorPickupCreate(host::PredatorTileWeapon::Disc);
		}
		else if (place == 1)
		{
			PredatorPickupCreate(host::PredatorTileWeapon::Pistol);
		}
		else if (place == 3)
		{
			PredatorPickupCreate(host::PredatorTileWeapon::Speargun);
		}
		else if (place > 0 && (size_t)place < rows.size())
		{
			// the plasma caster and the medicomp wait for choices made at the look map (which parts; the medicomp's model is the player's, pred_hud.RIF)
			predatorPickupWords = "Predator Pick-up (AvPx): the " + rows[(size_t)place] + "'s model isn't made yet: it waits for a choice at the look map; the Disc, "
				"the Pistol and the Speargun are ready";
			statusWords = predatorPickupWords.c_str();
		}
	});
}

// Create > With shape > Selected (0x33) and key P (OP-26 / OP-88, FUN_004d9af0 0x4db0b2-0x4dc098): needs a current object. A PLACED SHAPE: the Name Object dialog (as OP-24); OK with a free name makes a NEW placed
// object of the SAME shape at the VIEW's place with the view's turn (FUN_004e0ed0), its simple-object properties (+0x44..+0x58: type, extra, flags, mass, integrity, explosion) the current one's; it is made
// current. A SOUND: the Name Object dialog; OK: the current sound's ranges, volume, pitch, flags and probability become the new-sound defaults and a new sound is made at the view's place with them, current.
// Any other kind (generator, bad guy, particle generator, player start): nothing. Here the new placed object is made by name from the shape's outside file (CreateObjectFromShape, as the chooser's create)
// and renamed to the typed name; NAMED: a shape with no outside file name is copied with the whole object instead (CreateObjectLike: its strategy, notes, track and alternate locations come too) and turned
// to the view's turn.
static uint8_t duplicateFrom[host::kSelectionIdBytes];
static std::string duplicateWords;

// OP-26c (found 11-18 on the kens-co-op bunker switch): a NEW object is in play at once, as inteng's FUN_004e0ed0 makes it in its own scene. Ours made it in the working bytes only, and the
// game's view loads them at a screen change (ShowTheWorkingBytes, the view gap), so a P copy was not drawn ("selection: in play no") until the next screen. Now the view loads the working bytes
// as soon as the object is made (the camera stays the editor's own). Not while a live copy flies or a ghost shows (their blocks belong to the level loaded): the next screen change shows it.
void PutTheNewObjectInPlay()
{
	if (!LevelView_FlyActive() && !LevelView_GhostActive())
	{
		ShowTheWorkingBytes();
	}
}

static void PlacementDuplicateNamed(std::string const &typed)
{
	OpenLevelFile *const open = LevelObjects_OpenForEdit();
	int32_t matrix[9];

	if (typed.empty())
	{
		Answer("Create Duplicate: no object was made (no name typed)");
		return;
	}

	if (!open || !open->Level() || !theCamera || !LevelView_CameraMatrix(matrix))
	{
		Answer("Create Duplicate: no level is open, or no frame has been drawn yet");
		return;
	}

	int32_t place[3];
	int32_t shapeNumber = -1;
	std::vector<host::ShapeChoice> shapes;
	std::string shapeName;
	uint8_t madeId[host::kSelectionIdBytes] = {};

	ViewFilePlace(place);

	if (host::ShapeChooser_ShapeOfObject(open->Level(), open, duplicateFrom, &shapeNumber) && host::ShapeChooser_List(open->Level(), open, &shapes) > 0)
	{
		for (host::ShapeChoice const &one : shapes)
		{
			if (one.number == shapeNumber)
			{
				shapeName = one.name;
				break;
			}
		}
	}

	host::SimpleObjectDraft properties;
	bool const haveProperties = host::SimpleObject_Read(open, open->Level(), duplicateFrom, &properties) == host::SimpleObjectResult::Done;

	if (!shapeName.empty())
	{
		uint8_t newId[host::kSelectionIdBytes] = {};
		std::string autoName;
		// the current object's OWN shape, by its NUMBER, as inteng's FUN_004e0ed0 is given it (2026-11-23): by its file's name, every part of one fragment file
		// is one name, and the file's first part was made (office's gamebox, offbits' "Game", came out "Aerosol"). The name is only the new object's name base
		host::ObjectMakeResult const made = host::CreateObjectFromShapeNumber(open, shapeNumber, shapeName.c_str(), place, matrix, newId, &autoName);

		if (made != host::ObjectMakeResult::Done)
		{
			duplicateWords = "Create Duplicate: " + shapeName + ": " + host::ObjectMakeWords(made);
			Answer(duplicateWords);
			return;
		}

		LoadTheObjectListAgain();

		std::string why;
		host::ObjectEditAnswer const renamed = host::ObjectEdit_Rename(open, LevelObjects_Level(), newId, typed.c_str(), madeId, &why);

		if (renamed != host::ObjectEditAnswer::Done)
		{
			memcpy(madeId, newId, sizeof(madeId));
		}

		LoadTheObjectListAgain();

		if (haveProperties)
		{
			host::SimpleObject_Write(open, LevelObjects_Level(), madeId, properties);
			LoadTheObjectListAgain();
		}

		duplicateWords = renamed == host::ObjectEditAnswer::Done ? "Object " + typed + " made at the view" : "Object " + autoName + " made at the view; the name \"" + typed + "\" was refused: " + why;
	}
	else
	{
		host::ObjectEditResult const copied = host::CreateObjectLike(open, duplicateFrom, typed.c_str(), place, madeId);

		if (copied != host::ObjectEditResult::Done)
		{
			duplicateWords = std::string("Create Duplicate: ") + host::ObjectEditWords(copied);
			Answer(duplicateWords);
			return;
		}

		float turn[4];

		host::ObjectMake_TurnFromMatrix(matrix, turn);
		host::TrackSetObjectPose(open, madeId, place, turn);
		LoadTheObjectListAgain();
		duplicateWords = "Object " + typed + " made at the view (a copy of the whole object: its shape has no outside file name)";
	}

	// AvPx's riders (avpx_riders.h): the copy of an object that carries carries too, its own record, while AvPx's 32 allow (the MUST 1, the call)
	{
		std::string rideWords;

		host::Ride_AfterCopy(open, duplicateFrom, madeId, &rideWords);

		if (!rideWords.empty())
		{
			duplicateWords += rideWords;
			LoadTheObjectListAgain();
		}
	}

	PutTheNewObjectInPlay();
	MakePlacedObjectCurrent(madeId);
	Answer(duplicateWords);
}

void PlacementDuplicate()
{
	OpenLevelFile *const open = LevelObjects_OpenForEdit();
	host::Selected const selected = host::Selection_Get();

	if (!open || !open->Level())
	{
		Answer("No level is held to work on");
		return;
	}

	// the current object as the commands take it: a selected placed object first, else the current special object
	if (selected.kind == host::SelectedKind::Object)
	{
		memcpy(duplicateFrom, selected.objectId, sizeof(duplicateFrom));
		NameObjectBox("", PlacementDuplicateNamed);
		return;
	}

	if (!specialMode.haveCurrent)
	{
		Answer("Create Duplicate: select an object first");
		return;
	}

	if (specialMode.kind != host::SpecialKind::Sound)
	{
		return;   // a generator, bad guy, particle generator or player start: nothing (0x4dc07e)
	}

	NameObjectBox("", [](std::string const &name)
	{
		OpenLevelFile *const file = LevelObjects_OpenForEdit();
		std::vector<host::SpecialObject> all;

		if (!file || host::SpecialObjects_Read(file, &all) != host::SpecialResult::Done)
		{
			Answer("Create Duplicate: the level's special objects could not be read");
			return;
		}

		double const scale = local_scale > 0.0 ? local_scale : 1.0;

		for (host::SpecialObject const &one : all)
		{
			if (one.kind == host::SpecialKind::Sound && specialMode.haveCurrent && specialMode.kind == host::SpecialKind::Sound && one.number == specialMode.number)
			{
				soundDefaults.set = true;
				soundDefaults.innerMm = one.inner * scale;
				soundDefaults.outerMm = one.outer * scale;
				soundDefaults.volume = one.volume;
				soundDefaults.pitch = one.pitch;
				soundDefaults.flags = one.soundFlags;
				soundDefaults.probability = one.probability;
				break;
			}
		}

		specialMode.createName = name;
		specialNameGiven = true;
		SpecialRunCommand(0x37, false);
		specialNameGiven = false;
	});
}

// The field panel kept a value in a field (S3d): it is made an edit of the bytes the level holds, checked by the field model's own refusals
// (record_edit.h, ApplyKeptStrategyField), and the panel is shown again from those bytes, so what it shows is what the level holds: a value the
// model refused is shown as it was, with the model's reason on the status line. The field with focus keeps it. Nothing is written to a file:
// that's Save a copy. (Added 2026-11-15, S3d.)
// A target picked by name (record_edit.h): the first object of the level (virtual objects included) with that name, the letters of either case alike
bool ObjectByName(char const *name, size_t length, uint32_t *first, uint32_t *second)
{
	std::vector<host::LevelObject> rows;

	if (!LevelObjects_Read(&rows))
	{
		return false;
	}

	for (host::LevelObject const &row : rows)
	{
		if (row.name && strlen(row.name) == length && _strnicmp(row.name, name, length) == 0)
		{
			memcpy(first, row.id, 4);
			memcpy(second, row.id + 4, 4);
			return true;
		}
	}

	return false;
}

bool SelectedObjectId(uint8_t *id);

// The field panel follows the selection on every screen, so what it says after a change names the save of the screen shown, as that screen's own bar
// has it (ExitTheMode, below, has what each Exit does). A screen not listed here gets words that name no menu: they are true wherever they are said.
static char const *TheSaveOfThisScreen()
{
	char const *const name = barScreen < host::kIntengScreenCount ? host::kIntengScreens[barScreen].name : "";

	if (barScreen == host::kIntengHub)
	{
		return "File > Save writes it to a file";
	}

	if (OnAPlacementScreen())
	{
		return "Mode > Save or Mode > Exit writes it to a file";
	}

	if (strcmp(name, "Strategy Data") == 0)
	{
		return "Save > Save writes it to a file";
	}

	if (host::SkyMapScreen_Is(barScreen))
	{
		return "Mode > Exit asks to save it";
	}

	// (Waypoint: only in its mode 0, where Mode > Exit leaves the screen; in a deeper mode the first Exit only goes back one mode)
	if (strncmp(name, "Light Sourcing", 14) == 0 || (strcmp(name, "Waypoint") == 0 && waypointMode.Mode() == 0) || strcmp(name, "Path") == 0)
	{
		return "Mode > Exit writes it to a file";
	}

	return "it is not in a file yet";
}

static void KeepTheField(size_t field)
{
	OpenLevelFile *const open = LevelObjects_OpenForEdit();
	host::EditPart const *const part = shownEdit.PartOf(field);

	if (!open || !part || !part->chunk)
	{
		statusWords = "There is nothing here the editor can change";
		return;
	}

	int32_t const focus = fieldHost.FocusedField();
	host::LevelStore store(open);
	host::EditAnswer editAnswer = host::EditAnswer::Applied;
	char const *why = nullptr;
	host::KeptAnswer answer = host::KeptAnswer::BadCall;

	// A MODULE'S FLAGS typed in the panel go through the Strategy code, as the bar's Add / Remove Flag items do (strategy_mode.h StrategyMode_FlagWordChanged, FUN_0052f360's rules)
	bool flagsDone = false;

	if (part->chunkKind && !part->strategyKind && strcmp(part->chunkKind->id, "MODFLAGS") == 0 && field < shownRecord.sources.size() && shownRecord.sources[field].field)
	{
		uint8_t selected[8];
		std::vector<unsigned char> bytes;
		double number = 0;
		model::Field const &flagField = *shownRecord.sources[field].field;

		if (SelectedObjectId(selected) && store.PayloadOf(part->chunk, &bytes) && model::ReadChunkField(*part->chunkKind, flagField, bytes.data(), bytes.size(), &number, 0))
		{
			uint32_t const wordNow = bytes.size() >= 4 ? *(uint32_t const *)bytes.data() : 0;
			host::FieldEdit made;
			char const *refused = nullptr;
			uint32_t wordNew = wordNow;

			// the edit says the new value of the field as it stores it (after its mask); the word it makes is worked out here from the bytes the store holds now
			if (host::EditFromPanel(shownRecord, fieldHost.Panel(), field, wordNow, &made, &refused) == host::PanelEditAnswer::Made && made.what == host::EditWhat::Number && made.number >= 0 && made.number <= 4294967295.0)
			{
				uint32_t const value = (uint32_t)made.number;

				if (flagField.mask == 0)
				{
					wordNew = value;
				}
				else
				{
					uint32_t shift = 0;

					while (shift < 31 && ((flagField.mask >> shift) & 1u) == 0)
					{
						shift++;
					}

					wordNew = (wordNow & ~flagField.mask) | ((value << shift) & flagField.mask);
				}

				size_t changedModules = 0;
				host::StrategyModeResult const flagResult = host::StrategyMode_FlagWordChanged(open, selected, wordNow, wordNew, &changedModules);

				answer = flagResult == host::StrategyModeResult::Done ? host::KeptAnswer::Applied : host::KeptAnswer::EditRefused;
				flagsDone = true;

				if (flagResult != host::StrategyModeResult::Done)
				{
					why = host::StrategyModeWords(flagResult);
				}
				else
				{
					LoadTheObjectListAgain();
				}
			}
			else if (refused)
			{
				answer = host::KeptAnswer::ValueRefused;
				why = refused;
				flagsDone = true;
			}
		}
	}

	// A strategy's field, or a chunk's the model has a table for (the module's flags, the level's settings)
	if (flagsDone)
	{
	}
	else if (part->strategyKind)
	{
		answer = host::ApplyKeptStrategyField(&store, part->chunk, *part->strategyKind, shownRecord, fieldHost.Panel(), field, &editAnswer, &why);
	}
	else if (part->chunkKind)
	{
		answer = host::ApplyKeptChunkField(&store, part->chunk, *part->chunkKind, shownRecord, fieldHost.Panel(), field, &editAnswer, &why);

		// inteng's coupling: No PreLight on also leaves the Omni bit on in what it saves (F-LIGHT-COUPLING)
		if (answer == host::KeptAnswer::Applied)
		{
			host::ApplyLightCoupling(&store, part->chunk, *part->chunkKind, shownRecord, field);
		}
	}

	switch (answer)
	{
		case host::KeptAnswer::Applied:
		{
			// the words are built here, before the line that sets them, never in a temporary (status_words.h copies them)
			static std::string changedWords;

			changedWords = std::string("Changed in the open level; ") + TheSaveOfThisScreen();
			statusWords = changedWords.c_str();
			trackDirty = true;
			break;
		}
		case host::KeptAnswer::ValueRefused:
		case host::KeptAnswer::EditRefused:
			statusWords = why ? why : "The level can't take that value";
			break;
		case host::KeptAnswer::NotEditable:
			statusWords = "That field can't be changed";
			break;
		default:
			statusWords = "That change couldn't be made";
			break;
	}

	// What the panel shows is made again from the bytes the level holds, and focus goes back where it was
	ShowTheFieldsAgain();

	if (fieldHost.Showing() && focus >= 0)
	{
		fieldHost.ClickField((size_t)focus);
	}
}

// What a key or a click did in the field panel: when the field it left, or the one it's in, now holds a value the level doesn't (the panel
// keeps a value when Enter is pressed, or focus moves off a field being edited), that value is applied. previous is the field that had focus
// before the event, or -1.
void ThePanelAnswered(ui::PanelAnswer answer, int32_t previous)
{
	if (answer == ui::PanelAnswer::Refused)
	{
		// The panel says why on its own status line
		if (fieldHost.Showing() && fieldHost.Panel().StatusWords())
		{
			statusWords = fieldHost.Panel().StatusWords();
		}

		return;
	}

	if ((answer == ui::PanelAnswer::Kept || answer == ui::PanelAnswer::FocusMoved) && previous >= 0 && fieldHost.Showing() &&
		fieldHost.Panel().Changed((size_t)previous))
	{
		KeepTheField((size_t)previous);
	}
	else if (fieldHost.Showing() && fieldHost.Panel().StatusWords())
	{
		statusWords = fieldHost.Panel().StatusWords();
	}
}

// Save a copy (Construction's File > Save, a mode's own Save, and the Exits that save): the open level is written to <Documents>\AVP_OpenInteng\edited\<name>-edited.rif, and the status line says where.
// NEVER over the file that was opened or anything in the game's folder (owner-intent 7; save_copy.h works the place out and refuses those).
// The game's own loader checks the new file before it is put in place (level_file.h). (Added 2026-11-15, S3d.)
std::string savedWords;   // the status line's words after a save: kept here so statusWords can point at them
int32_t strategyViewAdd = 0;   // the Add Flag command of the flag in view (the Remove is the next one): the F key does it, Shift+F the Remove (FUN_00525700 0x52578c: DAT_0091494c / DAT_00914948)
// THE CAMERA POSITIONS (every 3D screen: "F-Keys: Restore camera position", "Shift+F-Keys: Save camera position"): FUN_004705a0 looks at inteng's key codes 8 to 0x13 (F1 to F12): without the Shift-like slot the
// position of slot code - 8 is restored (0..11), with it (codes 8 to 0x11, F1 to F10) saved (FUN_004704d0 says "Camera position saved"). Slot 10 is the one every mode's Exit saves (FUN_004704d0(10)) and
// every mode's start restores. F10 is slot 9 like the others (Windows sends it as a system key; the editor's window handles it as the F key it is, 2026-11-16).
FlyCamera cameraSlots[12];

// The camera file's slots and the editor's camera. form: slot.matrix is CreateEulerMatrix's own (the game's, VDB_Mat for no look); camera_file.cpp turns the file's inteng form over.
// form: MatrixToEuler takes CreateEulerMatrix's TURNED OVER (as LevelView_CameraHeading), so the slot's is turned over first.
FlyCamera CameraOfFileSlot(host::CameraFileSlot const &slot)
{
	MATRIXCH matrix;
	EULER euler;

	matrix.mat11 = slot.matrix[0]; matrix.mat21 = slot.matrix[1]; matrix.mat31 = slot.matrix[2];
	matrix.mat12 = slot.matrix[3]; matrix.mat22 = slot.matrix[4]; matrix.mat32 = slot.matrix[5];
	matrix.mat13 = slot.matrix[6]; matrix.mat23 = slot.matrix[7]; matrix.mat33 = slot.matrix[8];
	MatrixToEuler(&matrix, &euler);

	FlyCamera camera;

	camera.x = slot.place[0];
	camera.y = slot.place[1];
	camera.z = slot.place[2];
	camera.look = euler.EulerX & 4095;
	camera.turn = euler.EulerY & 4095;
	camera.roll = euler.EulerZ & 4095;

	if (camera.look > 2048)
	{
		camera.look -= 4096;
	}

	FlyCamera_Hold(&camera);
	return camera;
}

static host::CameraFileSlot FileSlotOfCamera(FlyCamera const &camera)
{
	EULER euler = { camera.look & 4095, camera.turn & 4095, camera.roll & 4095 };
	MATRIXCH matrix;
	host::CameraFileSlot slot;

	CreateEulerMatrix(&euler, &matrix);
	slot.place[0] = camera.x;
	slot.place[1] = camera.y;
	slot.place[2] = camera.z;
	slot.matrix[0] = matrix.mat11; slot.matrix[1] = matrix.mat12; slot.matrix[2] = matrix.mat13;
	slot.matrix[3] = matrix.mat21; slot.matrix[4] = matrix.mat22; slot.matrix[5] = matrix.mat23;
	slot.matrix[6] = matrix.mat31; slot.matrix[7] = matrix.mat32; slot.matrix[8] = matrix.mat33;
	return slot;
}
bool cameraSlotSet[12];
std::string cameraWords;

// THE CAMERA FILE (FUN_00470610): the open level's <RIFFNAME>.cam in the editor's own camera folder (camera_file.h), its name and CAMORIGN offset set when the level opens (no name: none is written).
// inteng writes it at EVERY save of a slot (FUN_004704d0 0x47053c: every Shift+F and every mode's Exit) and when the program ends (FUN_0058c9e0 0x58d06e), so a position saved is on disk at once:
// a crash or a hard kill keeps it (11-18; until then ours wrote it only on its way out).
std::string cameraFileName;
std::string cameraFolder;
int32_t cameraFileOffset[3];

bool WriteTheCameraFile()
{
	if (cameraFileName.empty())
	{
		return false;
	}

	host::CameraFileSlot toWrite[host::kCameraFileSlots];

	for (size_t s = 0; s < host::kCameraFileSlots; s++)
	{
		toWrite[s] = FileSlotOfCamera(cameraSlots[s]);
	}

	return host::CameraFile_Write(cameraFolder, cameraFileName, cameraFileOffset, toWrite);
}

static void SaveCameraSlot(int slot)
{
	if (theCamera && slot >= 0 && slot < 12)
	{
		cameraSlots[slot] = *theCamera;
		cameraSlotSet[slot] = true;
	}
}

// FUN_004704d0(slot) as inteng runs it (reassess/camera-saved-vasquez.md CS-1..CS-18): the camera saved in the slot AND "Camera position saved" (0x5d3d54) written at once at (200, 100) of the window
// (FUN_0057bd40: straight onto the screen, so it is gone with the next frame drawn). Ours draws it in the next frame only; cameraSavedCount is the state line's camerasaved (how many times it ran).
bool cameraSavedDraw = false;
unsigned cameraSavedCount = 0;
unsigned cameraSavedDrawn = 0;   // the frames that drew the words (the state line's camerasaveddrawn: the proof they were on the screen, as a picture can't catch one frame)

void CameraPositionSaved(int slot)
{
	SaveCameraSlot(slot);
	WriteTheCameraFile();   // 0x47053c: FUN_00470610, the file written at once
	cameraSavedDraw = true;
	cameraSavedCount++;
}

void CameraKey(int n, bool save)
{
	int const slot = n - 1;   // F1 is slot 0

	if (!theCamera || slot < 0 || slot > 11)
	{
		return;
	}

	if (save && slot > 9)
	{
		// with Shift held, FUN_004705a0 saves only codes 8 to 0x11 (F1 to F10; 0x4705c8): Shift + F11 and Shift + F12 do nothing in inteng. OUR BUG, FIXED (2026-11-17): they
		// saved slots 10 and 11 here, and slot 10 is the one every mode's Exit saves and every mode's start restores, so a Shift + F11 moved the camera at the next mode change
		return;
	}

	if (save)
	{
		CameraPositionSaved(slot);   // FUN_004705a0 0x4705ca: Shift + F1 .. F10
		cameraWords = "Camera position saved (F" + std::to_string((long long)n + 0) + ")";
	}
	else if (cameraSlotSet[slot])
	{
		*theCamera = cameraSlots[slot];
		FlyCamera_Hold(theCamera);
		cameraWords = "Camera position restored (F" + std::to_string((long long)n) + ")";
	}
	else
	{
		// Shift saves F1 to F10 only; slot 10 (F11) is saved by every mode's Exit, slot 11 (F12) by nothing
		cameraWords = "No camera position is saved in F" + std::to_string((long long)n) + (n <= 10 ? " (Shift+F" + std::to_string((long long)n) + " saves one)" : n == 11 ? std::string(" (a mode's Exit saves it)") : std::string());
	}

	statusWords = cameraWords.c_str();
}

bool strategyFromPlacement = false;   // Strategy mode was entered from Object Placement (Tab, DAT_0091493c): its Exit and Tab go back there, not to the hub
bool strategyMarkedChanged = false;   // inteng's "changed" mark DAT_00914950 for what changes no bytes (an Edit view opened: FUN_005286b0 0x5286cc): Exit asks "Would you like to save first?"; Save (0x52831b) and leaving the screen clear it
uint32_t strategyViewBit = 0;   // Strategy mode's View Flag (FUN_0052f680 sets DAT_00914944 to the bit, FUN_00522650 colours the modules that hold it): 0 is none
unsigned copySavedChanges = ~0u;   // defined with the mode's Exit below: the level's Changes() at the opening, then at each Save a copy (its Generation() until 2026-11-17: a same-size edit, SetPayload, moves only Changes(), so the Exit did not save it; the view gap)
// (Generation() was the level's count of swaps until 2026-12-26; the identity's swap is that count now (level_file.h Identity()))
// the level's Changes() when "Save changes?" was answered No on leaving Sky Map (~0u: never): the changes the person chose not to save yet. Let go
// where copySavedChanges is taken, at a level's open and at each save: a level's count starts again at its open, so a No kept past it could match
// another level's count (save_changes_form.h; let go there since 2026-12-11, the AvP port's release review)
unsigned declinedChanges = ~0u;
static host::LevelSaveSitting levelSaveSitting;   // this run's saves: the first save of the level keeps it as .bak, later ones leave that .bak alone (level_save.h, the ruling B)

// The sitting's saves, for All stock maps (all_stock_maps_host.cpp): it marks each level it saved with its own .bak (LevelSaveSitting::MarkSaved)
host::LevelSaveSitting &EditorSaveSitting()
{
	return levelSaveSitting;
}

// STRATEGY DATA'S "CHANGED" (strategy-data.md S-10, S-5; reassess/strategy-data-verify-frost.md W-3): inteng's mark DAT_00914950 is cleared on EVERY entry of the mode (FUN_00522ab0 0x522ae2,
// Object Placement's Tab included) and by its Save (FUN_005282d0 0x52831b), and set only by the mode's own edits (its 30 writers, all in 0x5286b0-0x53b7a9). So a change made before the mode
// was entered (Object Placement's, carried in by Tab) does not make Exit ask. Ours: the level's identity (which open, which swap: level_file.h) at the entry or the last Save, and strategyMarkedChanged for the marks that change no bytes.
LevelIdentity strategyCleanOn;   // none: no level then

void StrategyCleanNow()   // W-3: the entry (FUN_00522ab0 0x522ae2) and Save (0x52831b)
{
	OpenLevelFile *const open = LevelObjects_OpenForEdit();

	strategyCleanOn = open ? open->Identity() : LevelIdentity();
	strategyMarkedChanged = false;
}

bool StrategyChanged()   // W-3: DAT_00914950 as FUN_00524d00 0x524d1d reads it
{
	OpenLevelFile *const open = LevelObjects_OpenForEdit();

	return strategyMarkedChanged || (open && strategyCleanOn.open != 0 && !SameLevel(strategyCleanOn, open->Identity()));
}

void TextureAnimFlush();

void TexturePolyApplyRemoved();

// THE COLLECTIONS' TEXT FILE (FUN_0048cac0, run after inteng's save of the file by Hierarchy's Exit 0x488991 and Return 0x488a7b; reassess/hierarchy-play-frost.md HP-29): with no HSETCOLL in the file
// nothing; else a text file of one line per shape-set collection, "%d\t%s\n" (0x5d5d14: its number +0x2c, its name +0x28), in the file's order, written over any earlier one (CreateFile GENERIC_WRITE,
// CREATE_ALWAYS). Its name: DAT_0091506c (set to "." at the start, 0x57a969-0x57a973) + the RIFFNAME, cut at the FIRST '.' (_strchr 0x48cbed), + ".txt" (0x5d5d1c): the cut falls on the leading
// ".", so inteng's file is always named ".txt", in its working folder. INTENG BUG, FIXED (MAPPING-ORDERS section 15, HP-29): what it meant is the RIFFNAME without its extension, + ".txt"
// ("hnpcmarine.txt" for MelPyth's ShotgunBot); the name cleaned as the camera file's is (CameraFile_Name: the last part only, letters, digits and . - _), and a file with no RIFFNAME gets
// "collections.txt" (named). Ours writes it beside the saved copy, in the editor's own folder for copies (Melanikus's standing ruling: nothing is written in the game folder). Security:
// each line is bounded (inteng's sprintf into 1000 bytes had none); the names are the file's own, written as text.
static void WriteTheCollectionsText(OpenLevelFile *model, std::string const &folder)
{
	std::vector<model::ShapeSetCollection> collections;

	if (host::HierarchyEdit_Collections(model, &collections) != host::HierarchyEditResult::Done || collections.empty())
	{
		return;
	}

	std::string base;

	if (!model || !host::CameraFile_Name(model->Level(), &base) || base.size() <= 4)
	{
		base.clear();
	}
	else
	{
		base.resize(base.size() - 4);   // CameraFile_Name's ".cam"
	}

	if (base.find('.') != std::string::npos)
	{
		base.resize(base.find('.'));   // the RIFFNAME's own extension, as inteng meant the cut (0x48cbed)
	}

	std::string const path = folder + "\\" + (base.empty() ? std::string("collections") : base) + ".txt";
	HANDLE const file = CreateFileA(path.c_str(), GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);

	if (file == INVALID_HANDLE_VALUE)
	{
		LogString("collections text: not written, " + path);
		return;
	}

	for (model::ShapeSetCollection const &each : collections)
	{
		char line[1000];
		int const length = _snprintf_s(line, sizeof(line), _TRUNCATE, "%d\t%s\n", (int)each.number, each.name.c_str());
		DWORD written = 0;

		if (length > 0)
		{
			WriteFile(file, line, (DWORD)length, &written, NULL);
		}
	}

	CloseHandle(file);
	LogString("collections text: " + path);
}

// The file a level was opened from, as a whole path, from the game's own path of the level it loaded (LevelView_FilePath: avp_rifs\<name>.rif, or its copy in avp_rifs\OpenedByEditor):
// the copy's is the file named on the command line (levelSourcePath) when the two names agree; any other is the game folder's own file. Empty when it can't be told (a model's copy).
static std::string OpenedFileOf(std::string const &opened, bool ofModel)
{
	std::string relative = opened;
	std::string openedFile;

	for (char &letter : relative)
	{
		letter = letter == '/' ? '\\' : letter;
	}

	bool const ofOpenedByEditor = relative.find("OpenedByEditor") != std::string::npos;

	if (ofOpenedByEditor && !ofModel && !levelSourcePath.empty())
	{
		char narrow[MAX_PATH * 2] = "";

		if (WideCharToMultiByte(CP_ACP, 0, levelSourcePath.c_str(), -1, narrow, (int)sizeof(narrow), nullptr, nullptr) > 0)
		{
			std::string const source = narrow;
			size_t const a = relative.find_last_of('\\'), b = source.find_last_of("/\\");
			std::string stemOpened = a == std::string::npos ? relative : relative.substr(a + 1), stemSource = b == std::string::npos ? source : source.substr(b + 1);

			stemOpened = stemOpened.substr(0, stemOpened.find_last_of('.'));
			stemSource = stemSource.substr(0, stemSource.find_last_of('.'));
			openedFile = _stricmp(stemOpened.c_str(), stemSource.c_str()) == 0 ? source : std::string();
		}
	}
	else if (!ofOpenedByEditor && theGameFolder[0])
	{
		openedFile = std::string(theGameFolder) + (theGameFolder[strlen(theGameFolder) - 1] == '\\' ? "" : "\\") + relative;
	}

	return openedFile;
}

// THE HUB'S READ-ONLY BOX (TB-C10, construction-closeout-frost.md; FUN_00447550 0x4476bd -> FUN_00444be0): at every start of the hub, with a level open, the level's file is looked at
// (FUN_0046c5c0: GetFileAttributesA; 2 = a file that can be written, 1 = read-only, 0 = missing or a folder) and anything but 2 shows the message box "This file is read only\n(Press escape to
// continue)" (0x5cf518, FUN_00474030 + FUN_0057c800(100, 100)). Ours looks at the file the level was opened from (OpenedFileOf: the one Save writes over). NAMED: a file that can't be
// told (an empty path) shows nothing.
void HubReadOnlyBox()
{
	char opened[MAX_PATH] = "";

	if (!LevelObjects_Level() || !LevelView_FilePath(opened, sizeof(opened)))
	{
		return;
	}

	std::string const file = OpenedFileOf(opened, false);

	if (file.empty())
	{
		return;
	}

	DWORD const attributes = GetFileAttributesA(file.c_str());
	bool const writable = attributes != INVALID_FILE_ATTRIBUTES && !(attributes & FILE_ATTRIBUTE_DIRECTORY) && !(attributes & FILE_ATTRIBUTE_READONLY);

	if (!writable)
	{
		LogString("hub: " + file + " is read only: the box says so (FUN_00444be0)");
		DialogMessage("This file is read only\n(Press escape to continue)");
	}
}

// MODULE OVERLAPS OFF (row "00448440, 004484c0" of construction-closeout-frost.md; 2026-11-18): inteng's Off is FUN_00445270, the hub's LEAVE FUN_004476d0 and then its START
// FUN_00447550. The leave writes the level FILE when the hub changed it (DAT_00631264, 0x4476d0-0x4476eb: FUN_004719e0), frees Find Small Modules' list and the selection lists (0x4476f1,
// SEL-2), turns the overlaps off (FUN_00448440 at 0x44777b) and saves the camera (0x447804, in ToggleModuleOverlaps); the start puts the rotation centre on the objects' average
// (ToggleModuleOverlaps) and looks at the file again: the read-only box (FUN_00444be0). Gives the save's words when the level was written, else none (acceptance-hub-overlaps-off).
std::string ModuleOverlapsOffLeavesTheHub()
{
	std::string const saved = LeaveTheHub(false);

	StartTheHub();
	return saved;
}

void SaveTheCopy()
{
	// a close under way (on another thread: oom_guard.h): nothing is saved on the way out, and nothing of the level is touched (the steps below change it before the save).
	// The words are only emptied (no memory asked for), so an earlier save's "Saved a copy" never stands for this one
	if (host::OomGuard_Closing())
	{
		savedWords.clear();
		return;
	}

	// CUT PIECES NOT APPLIED on the Shape Mode screen are not in a save made while it is up (no menu of that screen saves; the harness can): the log says so
	if (host::ShapeMode_HasUnapplied())
	{
		LogString("Shape Mode: " + host::ShapeMode_UnappliedNote() + ": the save does not hold them");
	}

	// whatever stops this save, its words are this save's: an Exit reads them to say whether the level was saved, so the last save's "Saved a copy" must never stand
	savedWords = "Not saved: the save did not finish";
	statusWords.Tag(savedWords.c_str(), StatusTag::SaveNotFinished);

	// the places Object Placement's Gravity moved objects to (OP-47: inteng's object save writes its block's place)
	PlacementGravityFlush();

	// the polygons flagged for deletion are taken out of their shapes first (inteng does it when the Texture Map mode is left)
	TexturePolyApplyRemoved();

	// the frame the polygons of the current animation show goes into its chunk (the Texture Map's Anim menu, TextureAnimFlush)
	TextureAnimFlush();

	// NAMED DEVIATION D-LINK-FLUSH: inteng writes the current module's links into the level when another module is made current or at its Exit
	// items; a copy saved now would lack them, so they are written first. What is written is the same; only the moment differs.
	if (!WriteTheLinks())
	{
		std::string const why(statusWords && !statusWords.From(StatusTag::SaveNotFinished) ? statusWords : "");   // WriteTheLinks said why (Answer), when it did

		savedWords = std::string("Not saved: the current module's links could not be written first") + (why.empty() ? std::string() : " (" + why + ")");
		statusWords = savedWords.c_str();
		return;
	}

	// In Hierarchy mode with a model of avp_huds open BESIDE the level, the file saved is that MODEL (the file the hierarchy edits were made in), saved the same way. When the mode's file is the
	// opened file itself it is the level (editor_main.cpp, HierarchyModelFile): then this is the level's own save, over the file it was opened from, with every check below
	bool const saveTheModel = onHierarchy && hierarchyModelOpen && !hierarchyModelIsTheLevel;
	OpenLevelFile *const open = saveTheModel ? &hierarchyModelFile : LevelObjects_OpenForEdit();
	char opened[MAX_PATH] = "";

	if (saveTheModel)
	{
		// a model of the opened level's own file is named "avp_rifs/<file>", any other is a file of avp_huds
		bool const ofTheLevel = hierarchyMode.modelName.compare(0, 9, "avp_rifs/") == 0;

		_snprintf_s(opened, sizeof(opened), _TRUNCATE, ofTheLevel ? "avp_rifs\\%s.rif" : "avp_huds\\%s.rif", ofTheLevel ? hierarchyMode.modelName.c_str() + 9 : hierarchyMode.modelName.c_str());
	}

	if (!open || (!saveTheModel && !LevelView_FilePath(opened, sizeof(opened))))
	{
		savedWords = "Not saved: no level is open";
		statusWords = savedWords.c_str();
		return;
	}

	// THE OWNER'S RULING (Melanikus 2026-11-16: "Overwrite, with backup"; it replaces owner-intent 7's save-a-copy): Save writes the level OVER the file it was opened from,
	// the one before kept beside it as "<file>.bak" (level_save.h: a temporary file, read back through the game's loader, then put in place; on any failure the file is untouched); ONE .bak A
	// SITTING (the ruling B): the run's first save keeps the level as it was opened, later saves leave that .bak alone (levelSaveSitting). The file
	// it was opened from: the one named on the command line when the game's level is its copy in avp_rifs\OpenedByEditor (open_with.h), else the game folder's own (avp_rifs\<name>.rif, or a
	// model's avp_huds\<name>.rif). A HIDDEN TEST RUN (-picture) never writes a file that was opened: its stand-in is the copy in its own folder for copies, as before (save_copy.h), first
	// filled from the opened file so its .bak is real, and its words are the old "Saved a copy: <path>" (the harness reads them).
	std::string copyPath;
	std::string copyFolder;
	char const *why = nullptr;
	bool const copyPlace = host::SaveCopyPlace(opened, theCopiesFolder, theGameFolder, &copyPath, &copyFolder, &why);

	// The folders for copies are the editor's own (Documents\AVP_OpenInteng, then its edited), plain folders (not links): the same check the editor's settings folder passes. Still made for
	// the exports a save writes beside it (the hierarchy's collections text), and for a hidden run's stand-in.
	bool copyFolderUsable = false;
	std::string copiesWhy;   // when not usable: why, naming the folder (11-16: a refusal says which path; kept through the merge of 6b85e7f)

	if (copyPlace)
	{
		copiesWhy = MakeTheCopiesFolder();

		if (copiesWhy.empty())
		{
			char checked[MAX_PATH];

			if (!CreateDirectoryA(copyFolder.c_str(), NULL))
			{
				DWORD const error = GetLastError();

				if (error != ERROR_ALREADY_EXISTS)
				{
					copiesWhy = "the editor couldn't make " + copyFolder + " (Windows error " + std::to_string((unsigned long long)error) + ")";
				}
			}

			if (copiesWhy.empty())
			{
				if (char const *const notUsable = SaveFolder_WhyNotUsable(copyFolder.c_str(), checked, sizeof(checked)))
				{
					copiesWhy = copyFolder + ": " + notUsable;
				}
				else
				{
					copyFolderUsable = true;
				}
			}
		}
	}

	// the file the level was opened from, as a whole path
	std::string const openedFile = OpenedFileOf(opened, saveTheModel);

	std::string target;

	if (editorHiddenRun)
	{
		if (!copyFolderUsable)
		{
			savedWords = !copyPlace ? std::string("Not saved: ") + (why ? why : "there is no place for the copy") : "Not saved: the folder for copies can't be used: " + copiesWhy;
			statusWords = savedWords.c_str();
			return;
		}

		target = copyPath;

		// the stand-in starts the sitting as the opened file (one from an earlier run replaced), so the sitting's .bak is the level as it was opened
		if (!levelSaveSitting.SavedBefore(target.c_str()) && !openedFile.empty())
		{
			CopyFileA(openedFile.c_str(), target.c_str(), FALSE);
		}
	}
	else
	{
		if (openedFile.empty())
		{
			savedWords = std::string("Not saved: the file this level was opened from is not known (") + opened + ")";
			statusWords = savedWords.c_str();
			return;
		}

		target = openedFile;

		// an "Open with" level's FIRST save over the user's own file: that file must still be the bytes taken from it at the open (open_with.h
		// OpenWith_StillAsTaken; the review of F-a, SHOULD 1). Later saves compare it with what they wrote (level_save.h)
		// The look reads the user's file whole, and changes nothing: out of memory, the save is refused in words and the editor goes on (oom_guard.h; inventory B2)
		bool changedSinceTaken = false;

		auto const look = [&]() { changedSinceTaken = !levelSaveSitting.SavedBefore(target.c_str()) && !levelSourcePath.empty() && !OpenWith_StillAsTaken(levelSourcePath.c_str()); };

		if (!host::OomGuard_Refusable("Save", &editedLevel, look))
		{
			// refused for lack of memory: the save's words say so, for the callers that read them (a mode's Exit, Hierarchy's message box). SHORT ON PURPOSE: they fit in what savedWords already
			// holds ("Not saved: the save did not finish", set above), so no memory is asked for here. The status line keeps the guard's own, fuller words
			savedWords = "Not saved: out of memory";
			return;
		}

		if (changedSinceTaken)
		{
			savedWords = std::string("Not saved (the file is as it was): the level file was changed on disk by another program since it was opened, so it is not "
				"written over: ") + target;
			statusWords = savedWords.c_str();
			return;
		}

		// a level opened by its name is saved through the data folder's own folders: each a plain one, never a link (game_folder.h, F-d)
		std::string notPlainAt;
		if (char const *const notPlain = host::GameFolder_WhyNotPlainBelow(theGameFolder, target, &notPlainAt))
		{
			savedWords = std::string("Not saved (the file is as it was): ") + notPlain + ": " + notPlainAt;
			statusWords = savedWords.c_str();
			return;
		}
	}

	// the view's key across the save (editor_screen_keys.cpp, ViewKey_BeforeSave): the save prepares the level it holds, so the view's level is keyed again after it
	double keyBeforeMs = 0.0;
	bool const savingTheViewsLevel = !saveTheModel && ViewKey_BeforeSave(open, &keyBeforeMs);

	std::string backup, overWhy;
	host::LevelSaveOver const result = levelSaveSitting.Save(open, target.c_str(), &backup, &overWhy);   // the sitting's first save keeps the file as .bak, later ones leave it (ruling B)

	if (savingTheViewsLevel && result == host::LevelSaveOver::Saved)
	{
		ViewKey_AfterSave(open, keyBeforeMs);
	}

	if (result != host::LevelSaveOver::Saved)
	{
		// a replace that failed partway may have moved the file: its words name every file there instead (level_save.h, ReplaceLeftFiles)
		savedWords = std::string("Not saved (") + host::LevelSaveOverWords(result) + (result == host::LevelSaveOver::ReplaceLeftFiles ? "): " : "; the file is as it was): ") + overWhy;
		statusWords = savedWords.c_str();
		LogString("save: refused, " + overWhy);
		return;
	}

	if (editorHiddenRun)
	{
		savedWords = "Saved a copy: " + target;
	}
	else
	{
		size_t const slash = backup.find_last_of('\\');

		savedWords = "Saved: " + target + (backup.empty() ? std::string(" | there was no file before it") : " | the level as you opened it is kept as " + backup.substr(slash == std::string::npos ? 0 : slash + 1));
	}

	statusWords = savedWords.c_str();
	copySavedChanges = open->Changes();
	declinedChanges = ~0u;   // every change is saved: none is one a No was said for

	// the saved bytes carry the map's shapes answer over to the file written (a decline is kept: shapes_start_screen.h): the SHA-256 of the bytes the save wrote, as the next start reads the file
	{
		std::string savedSum;

		if (host::ShapesStartScreen_WantsSavedSum(opened) && open->FileBytesSumHex(&savedSum))
		{
			// over the file it was opened from, the saved bytes take the place of the map's decline; to another file (a hidden run's copy) both stay
			host::ShapesStartScreen_LevelSaved(opened, savedSum, target, _stricmp(target.c_str(), openedFile.c_str()) == 0);
		}
	}

	// Hierarchy mode's file is saved (the level itself, or the model beside it): its "changed" mark follows, and its collections are written as text beside the copies, as inteng does
	if (onHierarchy && hierarchyModelOpen)
	{
		hierarchyModelSavedOn = open->Identity();

		if (copyFolderUsable)
		{
			WriteTheCollectionsText(open, copyFolder);
		}
	}
	StrategyCleanNow();   // FUN_005282d0 0x52831b: DAT_00914950 = 0 (W-3)
	LogString("save: " + target + (backup.empty() ? std::string() : ", the level as it was opened kept as " + backup));
}

// INTENG'S SAVE AT ITS OWN POINTS (the ruling 2026-11-16 23:3x, rule 10d "like inteng did"): inteng writes the level file (FUN_004719e0) with no question at Module Linking's Exit
// when the tree changed (0x4c3ea3 / 0x4c3f5e), at Set Current (0x4c2634), at the follow's make-current with a write pending (0x4c16c2), at the ends of AutoLink (0x4c8acd), Delete Links
// (0x4c8bbf), Load from file (0x4c909d), Add Reverse Links (0x4c8903) and the link clean (0x4c9338), at Adjacent Modules' Recalculate Entry Points once its box is closed (0x4054a6,
// changed or not), at every mode's Exit (ExitTheMode) and when the hub is left with the hub changed
// (FUN_004476d0 0x4476e3; Quit goes through it); a window closed writes nothing. Ours saves at the same points with SaveTheCopy (over the opened file, the level as it was opened kept as .bak at
// the run's first save; a hidden run's stand-in). Gives the save's words, for the command's own words to carry.
std::string SaveAtIntengsPoint()
{
	SaveTheCopy();
	return savedWords;   // the save's own words, "Not saved: ..." with the path and the reason when it was not (b3d3e16)
}

// (LIGHT SOURCING: in light_screen.cpp)
// ---- THE SCREENSHOT KEYS (GitHub #78; the owner's addition, shot_context.h): Print Screen, and Shift+F12 where Windows keeps Print Screen for its own capture. The next frame drawn
// is saved as it is shown (the bar, an open menu, pop-up or dialog with it) as <Documents>\AVP_OpenInteng\shots\<map>-<YYYYMMDD>-<HHMMSS>.png (a hidden test run: the folder for copies
// it was given), and the editor's context goes into the PNG as JSON (png_meta.h). The keys are taken before anything else sees them, so nothing open is closed or changed, and the status
// line says where the picture went only after the frame was saved (the picture shows the screen as it was). inteng has neither key (FUN_004705a0: Shift saves F1 to F10 only).
std::string shotPending;            // the path the next frame drawn is saved to; empty for none
std::string shotWords;              // the status line's words about it
bool shotPrintScreenSeen = false;   // a Print Screen reached the window since the editor started
bool shotHintGiven = false;         // the words about Print Screen and Windows' own capture were said once
bool shotFromShiftF12 = false;
static bool shotShiftHeld = false;         // Shift went down and not up yet, as ShotKey saw it (before any menu or dialog takes the key)

// The place the status line names: the folder for copies' own part only, never the user's folder in front of it (the status line is in later pictures, which may be sent to strangers)
std::string ShotShownPlace(std::string const &name)
{
	return std::string(editorHiddenRun ? "" : "Documents\\") + "AVP_OpenInteng\\shots\\" + name;
}

static void ShotAsk(bool fromShiftF12)
{
	if (!shotPending.empty())
	{
		return;   // one waits for its frame already
	}

	if (!MakeTheCopiesFolder().empty())
	{
		shotWords = "Screenshot not saved: the folder Documents\\AVP_OpenInteng can't be used";
		statusWords = shotWords.c_str();
		return;
	}

	std::string folder = theCopiesFolder;

	if (!folder.empty() && folder.back() != '\\' && folder.back() != '/')
	{
		folder += '\\';
	}

	folder += "shots\\";

	char checked[MAX_PATH];

	if ((!CreateDirectoryA(folder.c_str(), NULL) && GetLastError() != ERROR_ALREADY_EXISTS) || SaveFolder_WhyNotUsable(folder.c_str(), checked, sizeof(checked)) != nullptr)
	{
		shotWords = "Screenshot not saved: the folder " + ShotShownPlace("") + " can't be made or used";
		statusWords = shotWords.c_str();
		return;
	}

	char opened[MAX_PATH] = "";
	std::string const map = LevelView_FilePath(opened, sizeof(opened)) ? std::string(opened) : openLevelName;
	SYSTEMTIME clock = {};

	GetLocalTime(&clock);

	host::ShotTime when;

	when.year = clock.wYear, when.month = clock.wMonth, when.day = clock.wDay, when.hour = clock.wHour, when.minute = clock.wMinute, when.second = clock.wSecond;

	for (int number = 0; number < host::kShotNumbers; number++)
	{
		std::string const name = host::Shot_FileName(map, when, number);

		if (!name.empty() && !ScreenshotNameTaken(name, (void *)&folder))
		{
			shotPending = folder + name;
			shotFromShiftF12 = fromShiftF12;
			return;
		}
	}

	shotWords = "Screenshot not saved: 100 shots of this level in this second already in " + ShotShownPlace("");
	statusWords = shotWords.c_str();
}

// The screenshot keys, before anything else sees a key: Print Screen's letting go (Windows hands Print Screen to a window as a key-up only, kMsgKeyUp, or kMsgSysKeyUp with Alt) and Shift+F12's
// press (its repeats ignored). Both are swallowed whole, press and letting go, so no menu, pop-up, dialog, prompt or view gets them. True when the message was one of them.
bool ShotKey(UINT message, WPARAM wParam, LPARAM lParam)
{
	bool const press = message == kMsgKeyDown || message == kMsgSysKeyDown;
	bool const letGo = message == kMsgKeyUp || message == kMsgSysKeyUp;

	if (wParam == kKeyPrintScreen && (press || letGo))
	{
		if (letGo)
		{
			shotPrintScreenSeen = true;
			ShotAsk(false);
		}

		return true;
	}

	// Shift is followed here too, and let through: with a drop-down or a dialog open, their code takes the key before the editor's table of keys held (keyDown) records it, so ShiftDown()
	// alone would miss a Shift+F12 pressed over an open menu. Losing the keyboard forgets it (its letting go may go to another window).
	if (message == kMsgFocusLost)
	{
		shotShiftHeld = false;
	}

	if ((wParam == kKeyShift || wParam == kKeyLeftShift || wParam == kKeyRightShift) && (press || letGo))
	{
		shotShiftHeld = press;
		return false;
	}

	if (wParam == kKeyF12 && (press || letGo) && (shotShiftHeld || ShiftDown()))
	{
		if (press && (lParam & (1L << 30)) == 0)
		{
			ShotAsk(true);
		}

		return true;
	}

	return false;
}


// ---- THE TRACK DIALOGS as inteng draws them (Track Properties: check boxes "Loop Track", "Loop back and forth", "Playing at start", "Use Track Smoothing" with OK and Cancel, FUN_004f4090; the sound dialog:
// a file name, the ranges, the volume and pitch, loop, with OK and Cancel, edit_sound): a form over the level, in the same gray overlay as a prompt. Up / Down / Tab move between the rows, Space ticks a
// box, letters go into the row that has a text, Enter is OK, Esc is Cancel; a click on a row selects it (and ticks a box), a click on OK or Cancel does that. The form answers the same functions as the
// prompts' typed answers do (the letters L B P S; "name inner outer volume pitch loop"), so the checks are the same. (2026-11-15)

std::vector<FormRow> formRows;   // not empty: the open prompt is a form
static size_t formFocus = 0;

void RunThePrompt();
void DeleteMultipleForm();
bool OnStrategyScreen();

// A question inteng asks with a Yes / No box (FUN_00474a40): shown as the dialog, and answered through the code the typed prompt ran (RunThePrompt reads promptFor and promptText)
void ConfirmAs(int32_t kind, std::string const &text)
{
	DialogConfirm(text, [kind](bool yes)
	{
		promptFor = kind;
		promptText = yes ? "yes" : "no";
		RunThePrompt();
	});
}

// A question inteng asks with a text dialog (FUN_00474bc0: the words, one edit, Ok / Cancel): shown as the dialog, and answered through the code the typed prompt ran (RunThePrompt reads promptFor and promptText)
void TextAs(int32_t kind, std::string const &text, std::string const &initial)
{
	host::DialogField field;

	field.text = initial;
	DialogText(text, std::vector<host::DialogField>(1, field), [kind](int32_t answer, std::vector<std::string> const &texts)
	{
		if (answer == host::kDialogOk && !texts.empty())
		{
			promptFor = kind;
			promptText = texts[0];
			RunThePrompt();
		}
	});
}

static void FormOpen(int32_t kind, std::vector<FormRow> const &rows)
{
	memset(keyDown, 0, sizeof(keyDown));
	promptFor = kind;
	promptText.clear();
	formRows = rows;
	formFocus = 0;
}

// What the form says, as the typed answer the prompt functions take
static std::string FormTyped()
{
	if (promptFor == 38)   // kPromptTrackFlags: the letters of the boxes that are ticked
	{
		static char const letters[4] = { 'L', 'B', 'P', 'S' };
		std::string typed;

		for (size_t i = 0; i < formRows.size() && i < 4; i++)
		{
			typed += formRows[i].checked ? std::string(1, letters[i]) : std::string();
		}

		return typed.empty() ? std::string("0") : typed;
	}

	// the sound: name, inner range, outer range, volume, pitch, loop
	std::string typed;

	for (size_t i = 0; i < formRows.size(); i++)
	{
		std::string const part = formRows[i].isCheck ? std::string(formRows[i].checked ? "1" : "0") : formRows[i].text;

		typed += (i ? " " : "") + (part.empty() ? std::string("!") : part);
	}

	return typed;
}

static void FormOk()
{
	promptText = FormTyped();
	RunThePrompt();
}

static void FormCancel()
{
	formRows.clear();
	promptFor = kPromptNone;
	promptText.clear();
	trackEditWords = "Cancelled";
	statusWords = trackEditWords.c_str();
}

void FormKey(UINT message, WPARAM key)
{
	if (formRows.empty())
	{
		return;
	}

	FormRow &row = formRows[formFocus];

	if (message == kMsgChar)
	{
		if (key == ' ' && row.isCheck)
		{
			row.checked = !row.checked;
		}
		else if (!row.isCheck && key >= 32 && key <= 126 && row.text.size() < 63)
		{
			row.text += (char)key;
		}

		return;
	}

	if (message != kMsgKeyDown)
	{
		return;
	}

	if (key == kKeyEscape)
	{
		FormCancel();
	}
	else if (key == kKeyEnter)
	{
		FormOk();
	}
	else if (key == kKeyBackspace && !row.isCheck && !row.text.empty())
	{
		row.text.pop_back();
	}
	else if (key == kKeyDown || key == kKeyTab)
	{
		formFocus = (formFocus + 1) % formRows.size();
	}
	else if (key == kKeyUp)
	{
		formFocus = (formFocus + formRows.size() - 1) % formRows.size();
	}
}

// A press at x, y in the window: rows are lines 1 to n of the overlay, the OK / Cancel line follows
void FormClick(ui::Box const &box, int32_t x, int32_t y, int32_t lineHeight)
{
	if (formRows.empty() || !ui::BoxHolds(box, x, y))
	{
		return;
	}

	int32_t const line = (y - box.y - 3) / (lineHeight > 0 ? lineHeight : 1);

	if (line >= 1 && (size_t)line <= formRows.size())
	{
		formFocus = (size_t)line - 1;

		if (formRows[formFocus].isCheck)
		{
			formRows[formFocus].checked = !formRows[formFocus].checked;
		}
	}
	else if ((size_t)line == formRows.size() + 1)
	{
		if (x < box.x + box.width / 2)
		{
			FormOk();
		}
		else
		{
			FormCancel();
		}
	}
}

// The words of the form's lines: the title, a line a row, then "OK / Cancel" and the keys
void FormLines(std::string const &title, std::vector<std::string> *words)
{
	words->push_back(title);

	for (size_t i = 0; i < formRows.size(); i++)
	{
		FormRow const &row = formRows[i];
		std::string line = i == formFocus ? "> " : "  ";

		line += row.isCheck ? (row.checked ? "[x] " : "[ ] ") + row.label : row.label + ": " + row.text + (i == formFocus ? "_" : "");
		words->push_back(line);
	}

	words->push_back("      [ OK ]                [ Cancel ]");
	words->push_back("Up / Down: move, Space: tick, Enter: OK, Esc: Cancel");
}
