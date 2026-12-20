// editor_main.cpp: the editor's start (the phase 2 plan, F3 and F4). Written 2026-11-14 by Melanikus (Hicks) for AVP_OpenInteng.
// AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// It reads its settings, opens a window that never takes the mouse, makes the game's own Direct3D device in the level view's child
// window, opens one level and draws it from a fly camera, with the editor's panels around it: the menu bar along the toolbar and the
// status line at the foot, until the window is closed. (Modified 2026-11-14 by Melanikus (Dietrich), F3: the view's child window, the
// panels and the menu bar. Modified 2026-11-14 by Melanikus (Frost): a click on the level's view picks what it shows there.)
//
// SETTINGS: AVP_OpenInteng.ini, beside the program:
//     [Editor]
//     DataFolder=<the editor's own copy of the game's data: a folder that holds avp_rifs. With no such line, the game's folder above the program's own, when the
//                 editor sits in the game's Tools folder (game_folder.h): the release zip's file names none, so a first start works out of the box>
//     Level=<a level's file name, without .rif: the level a hidden test run (-picture) opens when none is given on the command line. With someone at the
//            screen it is never read: started with no file, the editor says so, as inteng does (NoFileScreen)>
//     StartWidth=, StartHeight=, Windowed=<the start size and a framed window (editor_options.h; the release zip's own file says 1280, 720, true)>
// The game's files are opened from that folder, as the game opens them from its own. The only thing ever written there is a level
// file given on the command line, copied into its avp_rifs (open_with.h). (A KeyLayout= line, left from the two layouts of 11-14 to 11-16, is
// never read: the keys are inteng's.)
//
// ON THE COMMAND LINE:
// - A level file, as Windows' "Open with" gives it: AVP_OpenInteng.exe <file.rif>. It's copied into the data folder's avp_rifs under
//   its own name, if it isn't there already, and opened instead of Level=. open_with.h has the rules it's held to. The command line is
//   read as the wide text Windows keeps for it (CommandLineToArgvW), never as main's narrow argv: open_with.h says why.
// Whatever stops the editor (a refused file, a command line or settings it can't use) is said on the error output, and with someone at
// the screen in a message box too, as "Open with" and a double-click give no console. A command line with -picture on it has nobody at
// the screen, so it never shows one.
// - -picture <frames>. After that many frames, the last one is saved as first-picture.png beside the program, and the editor closes.
//   That's how a run proves it drew the level, with nobody at the screen. The window then opens without taking the keyboard from
//   whoever is using the machine.
// - -viewmode <normal|polygon|polyline|filledpolyline|wire-textured|unlit|headlight|polyline+unlit|wire-textured+unlit|
//   normal+headlight>: the View menu's items, used before the first frame with no click, so a -picture run proves that mode draws. Only
//   those words. (Added 2026-11-14 by Melanikus (Frost).)
// - -screen <name>: the editor starts on that screen's bar (Track Editing, Light Sourcing (with Doors), ...), so a proof run can show
//   any screen. The name has to be EXACTLY one of the screens' (inteng_menus.h, IntengMenus_ScreenFromCommandWord); anything else is
//   refused, naming the allowed ones, and nothing opens. (Added 2026-11-15 by Melanikus (Apone).)
// - -shown, with -picture: the run's window is shown, for someone watching the run rather than using the machine. Everything else stays
//   as in any -picture run: no message box, no sound, the picture saved and the editor closed after its frames. A shown window can take
//   the keyboard (it did on Windows, 2026-11-14), which is why a plain -picture run never shows one.
// - -select <name>, with -picture: the level's object of that name is selected once the first frame is drawn, so that a picture shows
//   how a selection is drawn (its tint and outline), the same on every system. A name no object of the level has is said in the run's
//   output, and nothing is selected. The name is read as hostile: 1 to 128 plain printable letters, or the command line is refused.
// - -keys <script>, with -picture: keys, clicks and shots played a frame at a time (key_script.h has the format), each frame counted as
//   1/30 s for the camera, so the same script moves the same distance on every system; each shot saves shot-01.png, shot-02.png, ...
//   beside the program. The run is made long enough for the script, and ends two frames after it. The game's own clock counts every
//   frame as 16 ms in such a run (RenderSeam_FixedTime), so what the game times (a spinning preview, water, a track) is the same too.
//   Its orbit:NAME step drives the camera round an object or module with the camera's own keys, a shot at each stop (key_orbit.h).
//
// NO CONSOLE: the editor is a Windows program, not a console one (the project's SubSystem), so "Open with" and a double-click open its
// window and nothing else: no black console window flashing up and closing with the reason in it. What it says on its error and normal
// output still reaches a program that starts it with those caught, as a -picture run does.
//
// ONE EDITOR AT A TIME (one_editor.h): a second editor says another is running, and stops before it reads or writes anything.
//
// KEYS: inteng's own (the owner: "Integ is perfect with keypad+mouse"; the Modern WASD layout of 11-14 was switched off on 11-16 and its
// code removed on 11-25). As inteng had them (with NumLock on): A and Z move forward and back, the numeric keypad's 1 and 3 sideways, its
// minus and plus up and down, its 4 and 6 turn, and its 2 and 8 look up and down. Moving the mouse with its right button held down turns
// and looks too. The mouse
// is only read: never held, moved, hidden or kept inside the window. Help, Keys says the keys in use.
// (F10 and an Alt tap no longer open the menu bar: they are not inteng's; F10 is camera slot 9.) Once the bar is open, the arrows, Enter and Esc work it; a click on a menu opens it too. A key
// the table of actions gives an action in the layout in use (editor_actions.cpp), such as Ctrl+O or the main row's 8 for Polyline, does
// it. Those keys are read as the keys themselves, so the keypad's 8 and the main row's 8 are different keys. (Modified 2026-11-14 by
// Melanikus (Dietrich), F3: the two key layouts.)
// A click with the left button on the level's view, while no menu is open, picks the thing the game shows at that pixel (pick_game.h),
// and the status line says what it was.
// The object list, in the list's column, has a row for each of the level's objects. A click on a row selects that object; a pick in the
// view of an object the list has chooses its row. Only clicks work it for now.
// The field panel, at the foot of the list's column, shows what's selected: for now only a title, a stand-in (field_adapters.h says why).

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

// avpx's sun_light.cpp (declared in its sun_light.h, which needs Direct3D's headers first): THE SUN'S LABEL, the game's caption of the star
// and the air for a film (d3d_render.cpp DrawTheSunsLabel draws it whenever SunLight_Label gives words). A map's own sun (AVPXSUNS) can ask
// for it as the game's loader reads the level, even before the editor's first frame (56 frames of it at the start, 2026-12-08), so the editor
// says once, as it starts, that it is never shown (SunLight_NeverShowLabel): never painted over the editor's own text, not for one frame
void SunLight_NeverShowLabel();
const char *SunLight_Label();
char const *SunLight_StarsOutWords();   // avpx sun_light.h: a proof probe, the numbers the stars' rule reads (the state line's starsout)
char const *SunLight_SkyShipsWords();   // avpx sun_light.h: a proof probe, the ships in the sky and the pixels of each shown (the state line's skyshipseen)
char const *SunLight_StarLookWords();   // avpx sun_light.h: a proof probe, the lattice numbers the sun pass was last given for the star (the state line's starlook)
char const *SunLight_PulsarSunWords();   // avpx sun_light.h: a proof probe, a lone pulsar as the sun (the state line's pulsarsun)
void SunLight_SkyDriftHold(int64_t ms);   // avpx sun_light.h: a test run only, the sky's drifts held at a moment (the scene's sky-drift-ms)
char const *SunLight_PulsarsWords();     // avpx sun_light.h: a proof probe, every pulsar the sky draws and its own turn (the state line's skypulsars)
char const *SunLight_SeenWords();        // avpx sun_light.h: a proof probe, each body of the last frame's sky, where, and whether it was drawn (the state line's skyseen)
char const *SunLight_CloudLightWords();   // avpx sun_light.h: a proof probe, the light the sky's clouds were given (the state line's cloudlight)
int R_SunLabelFramesDrawn();   // avpx renderer.h: the frames the game drew the label in, from the start (the harness's sunlabeldrawn)
#include "water_look.h"      // the water's look in the editor: shown or hidden, flat, and the selected surface's dip and ripples (the owner, 12-01)
#include "waterfall_gizmo.h" // the waterfalls on Object Placement (the owner's Waterfall (AvPx), 11-29)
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
#include "strategy_views.h"
#include "small_modules.h"
#include "alt_locations_edit.h"
#include "quick_create.h"
#include "level_store.h"
#include "entry_recalc.h"
#include "record_edit.h"
#include "save_copy.h"
#include "level_save.h"
#include "put_in_place.h"      // PutInPlace_RefuseWhile: no replace starts once a close has begun; PutInPlace_WriteSetting: the settings file written over only whole
#include "nobody_watching.h"
#include "oom_guard.h"         // the out-of-memory guard at every way in: refuse when proven, else close on purpose
#include "key_reader.h"
#include "one_editor.h"
#include "utilities.h"     // SaveFolder_UseThisFolder (SAVE-FOLDER-1)
extern std::string logFilename;   // logString.cpp: avp_log.txt, in the save folder (the guard's own handle to the log, oom_guard.h)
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
#include "video_mode_screen.h"   // the owner's Video mode, its screen: its panels, its picture, its presses, its drops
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
#include "texture_shared.h"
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
#include "track_pages.h"
#include "editor_options.h"
#include "shape_chooser.h"
#include "shape_pane_gpu.h"        // the live panes' test switch (ShapePaneGpu_RefuseQueries)
#include "shape_picker_screen.h"   // the placement picker: Create > With shape > Choose (Vasquez 2026-11-23)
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
#include "frame_rate.h"   // -fps, -nocap, -fpsorbit: the cap's wait, the switch's seconds, the log's lines
#include "pick_ray.h"     // PickRay_Project: where the orbit's subject fell on its shot
#include "view_surface.h"
#include "view_toggles.h"
#include "view_toggles_game.h"
#include "window_events.h"
#include "bar_letter.h"   // M-3: a title's underlined letter opens it while the bar waits (inteng's FUN_004b7740)
#include "open_with.h"
#include "open_at.h"   // -at / -shot: the editor opened at a place (Drake 11-18)
#include "orbit_command.h"   // the harness's camera-orbit / camera-corner (Drake 11-18)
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

char const *SkyClouds_From();   // avpx d3d_hud.h (its header needs the game's HUD types): which picture the sky's clouds are
void AvPxPictures_SetSecondFolder(std::string const &folder);   // avpx planet_picture.h, THE SECOND FOLDER: our pictures' copy beside the editor

extern HWND hWndMain;                   // win_proj.cpp:78: the window the game's renderer draws into: here, the view's child window
extern bool bRunning;                   // win_proj.cpp:82: the game's own "keep going", which its waits look at

HWND editorWindow = NULL;        // the editor's own window, which holds the panels and the view's child window

// The menu bar (menu_bar.h), made once from the editor's table of actions (editor_actions.h), and what the status line says
ui::MenuBar menuBar;       // the first PHYSICAL row of the bars
// The bars' titles WRAP onto more rows when they are wider than the window (editor_bar.h, EditorBar_MakeRows): the rows under the first are these, loaded only while there are that many rows
ui::MenuBar lowerBar[kEditorBarMostRows - 1];
size_t barRowCount = 1;    // how many physical rows the bars have now, 1 to kEditorBarMostRows; the toolbar is that many bars tall
static int32_t barWrapWidth = 0;  // the window width the rows were wrapped for; the bars are made again when the window's width is another
// The bars of the old editor's screen in use (editor_bar.h): inteng's menus with their tags, then the editor's own, as logical rows (barRows.logical) cut into physical rows (barRows.menus) to fit the window. They're
// made again when a pick goes to another screen, or the key layout changes, or the window's width does. (Modified 2026-11-15 by Melanikus (Dietrich), A6 (iii-b): it was the editor's own four menus.)
EditorBarRows barRows;
size_t barScreen = host::kIntengHub;
static int32_t barMinClientWidth = 0;     // the least the client area is wide, so no title of any screen's bar is past its edge
char cutOffWords[160] = "";        // which titles are past the toolbar's edge, for the status line, while any are
static AltTap altTap = { false, false };
StatusWords statusWords;   // a copy the status line owns (status_words.h): never a pointer into a string changed later

// The settings file, AVP_OpenInteng.ini beside the program (its name is from the key layouts of 11-14, which it kept first)
char layoutSettingsFile[MAX_PATH] = "";
// The Options switches kept in the settings file (editor_options.h): Select by polygons (a click takes the object under the pointer, else the object whose centre is nearest it), Prefer .BMP over .RIM, Use Polygon View Distance
host::EditorOptions editorOptions = host::EditorOptions_Defaults();

// The view's child window goes where the panels' layout puts the view in the editor's window (panel_layout.h). It's asked every frame,
// and moves the window only when it isn't there: the layout changes whenever the editor's window is resized, and the game's own
// InitialiseDirect3D moves hWndMain to the top left at its picture's size (ChangeWindowsSize, d3_func.cpp:2509). Nothing else moves it:
// the device's reset (view_surface_d3d.cpp) doesn't call ChangeWindowsSize. A view the layout gives no room is kept 1 by 1, as
// view_surface.h draws it. (Added 2026-11-14 by Melanikus (Dietrich), F3.)
// The panels' sizes are host_frame.h's, so the level's view is the main part of the window at every size. (Modified 2026-11-14 by
// Melanikus (Dietrich), F3: it was a narrow strip between two empty grey columns.)

bool LoadTheMenus();

static ui::PanelLayout PlaceTheView(int windowWidth, int windowHeight)
{
	// TEXT SCALE (text_scale.h): the panels are laid out in the editor's own pixels, the window's divided by the scale; the view's child window keeps the window's
	int const realWidth = windowWidth, realHeight = windowHeight;
	windowWidth = windowWidth > 0 ? host::TextScale_ToOwn(windowWidth) : windowWidth;
	windowHeight = windowHeight > 0 ? host::TextScale_ToOwn(windowHeight) : windowHeight;

	// the bars' titles wrap to the window's width: when the width is another, the rows are made again (so the toolbar's height below is right for this width)
	if (windowWidth > 0 && windowWidth != barWrapWidth)
	{
		barWrapWidth = windowWidth;
		LoadTheMenus();
	}

	// a screen with more than one row of bars has a toolbar that many bars tall (the first on top), so the panels below it and the tool row move down
	ui::PanelLayout layout = ui::LayOutPanels(windowWidth, windowHeight, EditorBar_SizesRows(HostFrame_PanelSizes(windowWidth), barRowCount));

	// L-1: the level's view covers the whole client area, and the panels are drawn over it (see PlanThePanels). The layout's other boxes are
	// where the panels go, not where the view is. (Modified 2026-11-15 by Melanikus (Dietrich), L-1: the view was the room between them.)
	layout.view.x = 0;
	layout.view.y = 0;
	layout.view.width = windowWidth > 0 ? windowWidth : 0;
	layout.view.height = windowHeight > 0 ? windowHeight : 0;

	int const width = realWidth > 0 ? realWidth : 1;   // (the window's pixels: the level is drawn in all of them)
	int const height = realHeight > 0 ? realHeight : 1;
	EditorWindow_PlaceView(hWndMain, layout.view.x, layout.view.y, width, height);   // (nothing is done when it is there already)

	return layout;
}

bool keyDown[256];

// Shift is down: the real key, or the harness's (a hidden run posts messages, which never move GetKeyState: the scenario's `chord Shift D` posts a Shift key-down the table above records, and a posted click carries kHeldShift)
// A key held now (key_reader.h): the editor's own table, and the real keyboard only when no scenario drives the editor (a -picture run: then the person at the computer
// cannot change what the scenario's keys do, Bishop 2026-11-16). Every key the editor reads itself goes through here.
bool KeyHeldNow(int vk)
{
	return host::KeyReader_Held(vk, keyDown, NobodyWatching());
}

bool ShiftDown()
{
	return KeyHeldNow(kKeyShift);
}
static int screenKeySwallowChar = 0;   // a screen key (screen_keys.h) was done on its key message: the character message that follows it (L types "l", which would also deselect all) is let go of
static int dialogKeySwallowChar = 0;   // a key opened one of inteng's windows (dialog_box.h): the letter its character message brings is not typed into it, as inteng's modal window never gets it (Vasquez 11-16)

// THE CAMERA'S MOVER, inteng's LIVE one (Bishop's trace 2026-11-16, AvP-docs\engine\inteng\reassess\camera-mover-trace.md; the code is FUN_0053db40, an orphan in dump-orphans-3.txt line
// 12615: the camera block's strategy slot 2, table 0x5f0754, run each frame by FUN_0053c350). The mover this editor was first built from, FUN_0053d7f0, never runs (DAT_0093110c, read once
// at 0x53dbed, is never written). Each frame, in inteng's order (MoveTheCamera):
//  - ] / [ change the speed by 3, at least 3 (0x53db60-0x53dbc2; ChangeTheSpeed);
//  - C held: nothing moves this frame, the glide neither (0x53dc0e JNZ 0x53e58b, past the glide at 0x53e582);
//  - Shift NOT held: A forward, Z back, Left / Right (and numpad 1 / 3) along the camera's right axis, Up / Down (and numpad - / +) along its up axis, each by the step below, and EVERY
//    one of them sets the glide to 0 (0x53e216-0x53e362);
//  - Shift HELD: no step at all; Shift+A adds 100000 to the glide each frame, Shift+Z takes 100000 off (0x53e088-0x53e0f6); Shift with an arrow does nothing;
//  - Space held: the glide is 0 (0x53e54d);
//  - the glide (block +0x168, inteng's units a second, 100 to the millimetre) moves the camera along the way it faces by glide x the frame's time, NOT held to 0.1 s (FUN_0053c7d0,
//    0x53e582): nothing slows it, letting go of the keys keeps it going. Melanikus remembers exactly that: "A makes you move slowly, holding shift speeds you up, letting go of both
//    makes you keep moving, pressing space stops you".
//  - numpad * held (0x53e403): the view levelled, with Shift squared to the world's axes (0x53e41b-0x53e51a / FUN_0053d1e0; M-2, Drake 11-18), after the steps, before Space and the glide;
// NOT HERE: the joystick's glide (DAT_00d881a0), and Object Placement's world-axis movement (DAT_00914af8, toggled by its key at
// 0x4dc5bf: the same keys along the level's axes; its Down / numpad + add 0x3e87360 to the y sum where the others add 0x10000, 0x53e1ca: inteng's own oddity, named for Vasquez).
static int const kGlidePerFrame = 100000;   // Shift+A / Shift+Z: the glide's change each frame (0x53e0b9 ADD +0x168, 0x186a0; 0x53e0f6 ADD +0x168, 0xfffe7960: listing read)
static int32_t cameraGlide = 0;              // the camera block's +0x168: inteng's units a second along the way it faces

// THE CAMERA'S STEP (FUN_0053db40 0x53e37f-0x53e3ee): each move key held without Shift moves the camera by FUN_0053d7d0(speed x the axis' component, t) >> 2 along that axis, where speed is DAT_005f071c (6 at the start:
// .data; the text shows it divided by 3, FUN_00471bcb), the component is +-65536 (a unit vector in 16.16) and t is the FRAME TIME DAT_00d876dc in 16.16 seconds, held to 0x199a (0.1 s). So the distance is speed x 16384
// engine units for each second held; the engine's units are 100 to the game's millimetre, so at the start the camera moves 6 x 163.84 = 983 mm a second, whatever the frame rate. ] and [ are the speed keys (one
// takes 3 off and holds it at 3 at the least, the other adds 3, no limit). Shift and Space: THE CAMERA'S MOVER above (the glide). (Frost 2026-11-16: the step is time-based; Dietrich 2026-11-16: the live mover.)
static int const kSpeedStart = host::kCameraSpeedStart;   // the speed's numbers are stated once, in camera_speed_step.h
static int const kSpeedLeast = host::kCameraSpeedLeast;
int speedUnits = kSpeedStart;       // inteng's DAT_005f071c
static double stepMillimetres = 0.0;       // this frame's distance in whole millimetres, from the frame's time
static double stepCarry = 0.0;             // what is left of a fraction of a millimetre, carried to the next frame
static LARGE_INTEGER stepClock = {};
static double frameSeconds = 0.0;          // this frame's time, NOT held to 0.1 s: the glide's (FUN_0053c7d0 reads DAT_00d876dc as it is)
static char speedWords[80];

// The speed a saved CameraSpeed= gives (the settings file is the editor's own, but anyone can write it): kSpeedLeast at the least, as ] and [
// hold it, and 3000 at the most
static int CameraSpeedHeld(UINT saved)
{
	return host::CameraSpeed_Held(saved);
}

// -keys (key_script.h): in a run that plays a script, every frame counts as this long for the camera's step and its glide, whatever the
// machine and its frame rate, so the same keys move the camera the same distance on every system (the pictures taken along the way are
// compared pixel by pixel, Windows against Linux)
static double const kKeyScriptFrameSeconds = 1.0 / 30.0;
static double keyScriptFrameSeconds = kKeyScriptFrameSeconds;   // the next frame's: an orbit step's travel counts each frame as host::kKeyOrbitFastSeconds
static bool keyScriptGiven = false;

// Called once at the top of each frame, before the camera moves: works the frame's step out from the time since the last (at most 0.1 s, as inteng)
static void BeginTheFrameStep()
{
	LARGE_INTEGER now, frequency;

	QueryPerformanceCounter(&now);
	QueryPerformanceFrequency(&frequency);

	double seconds = stepClock.QuadPart != 0 && frequency.QuadPart > 0 ? (double)(now.QuadPart - stepClock.QuadPart) / (double)frequency.QuadPart : 0.0;

	if (keyScriptGiven)
	{
		seconds = keyScriptFrameSeconds;   // frame-locked (above)
	}

	stepClock = now;
	frameSeconds = seconds < 0.0 ? 0.0 : (seconds > 10.0 ? 10.0 : seconds);   // the glide's time is not held to 0.1 s; held to 10 s only so a stalled frame can't throw the camera far
	seconds = seconds < 0.0 ? 0.0 : (seconds > 0.1 ? 0.1 : seconds);

	// speed x 16384 of inteng's engine units a second; its engine unit is a hundredth of the game's millimetre (DAT_00607bd8 = 100 x the file's scale, and the game's world is the file's
	// units x that same scale), so the step is speed x 163.84 game millimetres a second on every level, with NO scale factor (Vasquez's read through Bishop, 2026-11-16: the step was
	// multiplied by local_scale, too fast or too slow on any level whose scale isn't 1)
	stepCarry += (double)speedUnits * 16384.0 / 100.0 * seconds;
	stepMillimetres = floor(stepCarry);
	stepCarry -= stepMillimetres;
}

// -keys' script (key_script.h), played one frame at a time: where it is, and the shots it took
static std::vector<host::KeyStep> keySteps;
static size_t keyStepAt = 0;     // the step being played
static int keyStepFrame = 0;     // that step's frames played so far
static int keyShotsTaken = 0;    // shot-01.png, shot-02.png, ...
static int keyShotAsked = 0;     // a shot asked for: its number; the next frame drawn is saved as it
static size_t keyCameraPending = 0;   // a camera: step played last frame (its number, from 1; 0 for none): the camera is put at the start of this frame's script
static long keyScriptEnd = 0;    // the frame the script ends by (0 until it starts)
static long keyScriptDoneAt = 0; // the frame the script ended at (0 until then): the run ends two frames later
static long keyPictureAsked = 0; // the run's own -picture frames, before the script made it longer
static long keyFrameNow = 0;     // the frame the script is at, for the lines the window's messages print
// -frames <ms> (a -keys run): the editor's own picture of the whole run every <ms> of the script's clock (16 ms a script frame, as the game's fixed clock counts), saved as frames\\frame-NNNNN.png beside the program with a
// frames.tsv (frame, ms, the status line's words), so a person can make a film of the run. Written 2026-12-20 for the Shape Mode wiki run. The pictures are the same readback as a shot's, never a screen grab.
static long videoEveryMs = 0;
static long videoNextMs = 0;       // the script time the next frame is due at: its number x videoEveryMs
static long videoCount = 0;        // the frames saved so far
static long const kVideoMostFrames = host::kFilmMostFrames;   // stated once, in film_grid.h
static bool videoStopped = false;  // the film is over (the most pictures, a folder it must not write in, a picture or the tsv that could not be written): said once, no more pictures, the script goes on

// The film is over: said once in the log, with the reason and the pictures saved (a film cut short must not look whole)
static void VideoStop(std::string const &why)
{
	if (!videoStopped)
	{
		videoStopped = true;
		printf("AVP_OpenInteng: frames: stopped after %ld pictures: %s\n", videoCount, why.c_str());
		fflush(stdout);
	}
}

// The status line's words as one plain line (a tab, a return or a new line made a space), for the lines a run writes: a shot's, and a film frame's
static std::string StatusLineOneLine()
{
	std::string words = statusWords ? std::string((char const *)statusWords) : std::string();

	for (char &letter : words)
	{
		letter = (letter == '\t' || letter == '\r' || letter == '\n') ? ' ' : letter;
	}

	return words;
}

// A key message as the keyboard gives one, to the editor's own window. The editor's handler records it in keyDown, which a -picture run
// reads instead of the real keyboard (KeyHeldNow), so the key is held for the editor on every system alike.
static void KeyScriptKey(uint8_t key, bool down, bool alt)
{
	unsigned int const message = alt ? (down ? kMsgSysKeyDown : kMsgSysKeyUp) : (down ? kMsgKeyDown : kMsgKeyUp);

	EditorWindow_Post(editorWindow, message, key, (down ? (LPARAM)1 : (LPARAM)(1u | (1u << 30) | (1u << 31))) | kScriptKeyMark);   // the mark: editor_window.h
}

// The letter Windows makes of a key as it is pressed (TranslateMessage, a US keyboard), which the editor also gets; 0 for a key that makes none
static int KeyScriptLetter(uint8_t key, bool shift, bool ctrl)
{
	if (key >= 'A' && key <= 'Z')
	{
		return ctrl ? key - 'A' + 1 : (shift ? key : key - 'A' + 'a');
	}

	if (ctrl)
	{
		return 0;
	}

	if (key >= '0' && key <= '9')
	{
		return shift ? ")!@#$%^&*("[key - '0'] : key;
	}

	if (key >= kKeyPad0 && key <= kKeyPad9)
	{
		return '0' + (key - kKeyPad0);
	}

	switch (key)
	{
		case kKeySpace: return ' ';
		case kKeyEnter: return 13;
		case kKeyEscape: return 27;
		case kKeyTab: return 9;
		case kKeyBackspace: return 8;
		case kKeyPadPlus: return '+';
		case kKeyPadMinus: return '-';
		case kKeyPadStar: return '*';
		case kKeyPadSlash: return '/';
		case kKeyComma: return shift ? '<' : ',';
		case kKeyPeriod: return shift ? '>' : '.';
		case kKeySlash: return shift ? '?' : '/';
		case kKeySemicolon: return shift ? ':' : ';';
		case kKeyQuote: return shift ? '"' : '\'';
		case kKeyMinus: return shift ? '_' : '-';
		case kKeyPlus: return shift ? '+' : '=';
		case kKeyOpenBracket: return shift ? '{' : '[';
		case kKeyCloseBracket: return shift ? '}' : ']';
		default: return 0;
	}
}

// A mouse message at the editor window's pixel (x, y), sent to the window under it as a real one is: the view's own window inside the view,
// the editor's outside it. False, and nothing sent, for a pixel outside the editor's window.
static bool KeyScriptMouse(unsigned int message, WPARAM held, int x, int y)
{
	RECT inside = {};

	if (!EditorWindow_Inside(editorWindow, &inside) || x >= inside.right - inside.left || y >= inside.bottom - inside.top)
	{
		return false;
	}

	HWND target = editorWindow;
	POINT at = { x, y };
	POINT inView = { x, y };
	RECT view = {};

	if (hWndMain && EditorWindow_Inside(hWndMain, &view))
	{
		EditorWindow_MapPoint(editorWindow, hWndMain, &inView);

		if (inView.x >= 0 && inView.y >= 0 && inView.x < view.right - view.left && inView.y < view.bottom - view.top)
		{
			target = hWndMain;
			at = inView;
		}
	}

	EditorWindow_Post(target, message, held, (LPARAM)(((uint32_t)(uint16_t)at.y << 16) | (uint16_t)at.x));
	return true;
}

// One click (or a double one) at the window's pixel, said in the output when the pixel is outside the window
static void KeyScriptClick(host::KeyStep const &step)
{
	bool const right = step.kind == host::KeyStepKind::RightClick;
	unsigned int const down = right ? kMsgRightDown : kMsgLeftDown;
	unsigned int const up = right ? kMsgRightUp : kMsgLeftUp;
	WPARAM const button = right ? kHeldRight : kHeldLeft;
	bool sent = KeyScriptMouse(kMsgMouseMove, 0, step.x1, step.y1);

	for (int times = step.kind == host::KeyStepKind::DoubleClick ? 2 : 1; sent && times > 0; times--)
	{
		sent = KeyScriptMouse(down, button, step.x1, step.y1) && KeyScriptMouse(up, 0, step.x1, step.y1);
	}

	if (!sent)
	{
		printf("AVP_OpenInteng: keys: step %zu's pixel %d,%d is outside the window: refused, nothing clicked\n", keyStepAt + 1, step.x1, step.y1);
		fflush(stdout);
	}
}

// THE ORBIT STEP (key_orbit.h): which camera key each of the orbit's keys is (the ones a person has: EditorActions_MoveKey), the ones it holds now,
// and the shot whose report is due
static host::KeyOrbit keyOrbit;
static bool keyOrbitOn = false;
static bool keyOrbitHeld[(size_t)host::KeyOrbitKey::Count] = {};
static int keyOrbitReport = 0;

static uint8_t KeyOfTheOrbit(size_t key)
{
	static EditorMove const kMoves[(size_t)host::KeyOrbitKey::Level] = { EditorMove::Forward, EditorMove::Back, EditorMove::Left, EditorMove::Right, EditorMove::Up,
		EditorMove::Down, EditorMove::TurnLeft, EditorMove::TurnRight, EditorMove::LookUp, EditorMove::LookDown, EditorMove::RollLeft, EditorMove::RollRight };

	if (key == (size_t)host::KeyOrbitKey::Level)
	{
		return kKeyPadStar;   // held: the view levelled (MoveTheCamera, M-2)
	}

	return key < (size_t)host::KeyOrbitKey::Level ? EditorActions_MoveKey(kMoves[key]) : 0;
}

// One frame of an orbit step; true when it has ended (its keys all let go)
static bool PlayTheOrbit(host::KeyStep const &step, int viewWidth, int viewHeight)
{
	if (!theCamera)
	{
		return false;   // no level drawn yet: the orbit waits for one
	}

	// the shot asked last frame was drawn from the frame before this one (no key moved the camera between): where the subject's centre fell on it, and
	// whether the middle of the view picks it (a wall or another thing in the way otherwise, as camera-corner tests a spot)
	if (keyOrbitReport)
	{
		host::PickCamera drawn;
		int32_t const centre[3] = { (int32_t)floor(keyOrbit.centre[0] + 0.5), (int32_t)floor(keyOrbit.centre[1] + 0.5), (int32_t)floor(keyOrbit.centre[2] + 0.5) };
		double x = 0.0, y = 0.0, ahead = 0.0;
		std::string sees;
		bool const placed = PickGame_Camera(viewWidth, viewHeight, &drawn) && host::PickRay_Project(drawn, centre, &x, &y, &ahead);

		OrbitCommand_MiddleSees(keyOrbit.name, viewWidth, viewHeight, &sees);

		if (placed)
		{
			printf("AVP_OpenInteng: keys: orbit %s: shot-%02d: its centre is %+.1f, %+.1f pixels from the middle of the view; %s\n", keyOrbit.name.c_str(), keyOrbitReport,
				x - viewWidth / 2.0, y - viewHeight / 2.0, sees.c_str());
		}
		else
		{
			printf("AVP_OpenInteng: keys: orbit %s: shot-%02d: its centre is not ahead of the camera; %s\n", keyOrbit.name.c_str(), keyOrbitReport, sees.c_str());
		}

		fflush(stdout);
		keyOrbitReport = 0;
	}

	host::KeyOrbitSeen seen = {};

	seen.place[0] = theCamera->x;
	seen.place[1] = theCamera->y;
	seen.place[2] = theCamera->z;
	seen.turn = theCamera->turn;
	seen.look = theCamera->look;
	seen.roll = theCamera->roll;
	seen.axes = LevelView_CameraAxes(seen.forward, seen.right, seen.down);
	seen.stepMm = (double)speedUnits * 16384.0 / 100.0 * kKeyScriptFrameSeconds;   // BeginTheFrameStep's step at this speed, for a -keys frame
	seen.fastStepMm = (double)speedUnits * 16384.0 / 100.0 * host::kKeyOrbitFastSeconds;   // and for a fast one
	seen.speed = speedUnits;
	seen.speedLeast = kSpeedLeast;

	if (!keyOrbitOn)
	{
		int32_t mins[3], maxs[3];
		std::string what, why;

		if (!OrbitCommand_SubjectBox(step.text, mins, maxs, &what))
		{
			printf("AVP_OpenInteng: keys: step %zu: orbit %s: refused: no object or module of that name is in the level, nor is it a light (light_<n>), a sound (sound_<n>) or a special object by its name or, on Waypoint and Path, a waypoint (waypoint_<n>); the level has %s\n", keyStepAt + 1, step.text.c_str(),
				OrbitCommand_SomeNames(400).c_str());
			fflush(stdout);
			return true;
		}

		if (!host::KeyOrbit_Start(&keyOrbit, step.text, mins, maxs, step.up, step.around, step.distance, step.from, seen, &why))
		{
			printf("AVP_OpenInteng: keys: step %zu: orbit %s: refused: %s\n", keyStepAt + 1, step.text.c_str(), why.c_str());
			fflush(stdout);
			return true;
		}

		keyOrbitOn = true;
		printf("AVP_OpenInteng: keys: orbit %s: %s, its box %d..%d %d..%d %d..%d: %zu stops, %d up, %d round each, %.0f mm from its centre, from the stop at %.0f round; the camera at %d %d %d turn %d look %d\n",
			step.text.c_str(), what.c_str(), mins[0], maxs[0], mins[1], maxs[1], mins[2], maxs[2], keyOrbit.stops.size(), step.up, step.around, keyOrbit.distance,
			host::KeyOrbit_AroundOf(keyOrbit, 0), seen.place[0], seen.place[1], seen.place[2], seen.turn, seen.look);
		fflush(stdout);
	}

	host::KeyOrbitDo todo;
	int const phaseWas = keyOrbit.phase;

	host::KeyOrbit_Frame(&keyOrbit, seen, &todo);

	keyScriptFrameSeconds = todo.fast && !todo.done ? host::kKeyOrbitFastSeconds : kKeyScriptFrameSeconds;

	// THE WALL CHECK: a stop is only good when nothing solid lies between the camera and the subject (orbit_command.h). It is made at the stop, where the camera really is, in place of the
	// shot: a stop that is not clear gets no picture (an orbit of several stops goes on to the next one; a one-stop orbit goes 45 degrees further round to the right and tries again)
	if (todo.shot)
	{
		int32_t const here[3] = { seen.place[0], seen.place[1], seen.place[2] };
		std::string wallWords;
		OrbitWall const wall = OrbitCommand_WallCheck(keyOrbit.name, here, &wallWords);
		int const stopNumber = keyOrbit.at + 1;

		printf("AVP_OpenInteng: keys: orbit %s: stop %d: %s\n", keyOrbit.name.c_str(), stopNumber, wallWords.c_str());

		if (wall == OrbitWall::Clear || wall == OrbitWall::NoSubject)
		{
			keyOrbit.good++;
		}
		else
		{
			std::string said;
			host::KeyOrbitReject const what = host::KeyOrbit_NotClear(&keyOrbit, &said);

			printf("AVP_OpenInteng: %s\n", said.c_str());
			todo.shot = false;
			todo.done = todo.done || what == host::KeyOrbitReject::Failed;

			// a stop left out still uses its shot's number (no picture is made), so the numbers of the steps after it stay where a plan counted them
			if (what != host::KeyOrbitReject::Retry)
			{
				printf("AVP_OpenInteng: keys: shot-%02d.png skipped at frame %ld; status: not clear: %s\n", ++keyShotsTaken, keyFrameNow, wallWords.c_str());
			}
		}

		fflush(stdout);
	}

	// frames whose keys moved nothing (a screen that takes those keys for something else): which keys, so the reason can be found
	if (keyOrbit.still > 0)
	{
		std::string held;

		for (size_t k = 0; k < (size_t)host::KeyOrbitKey::Count; k++)
		{
			held += keyOrbitHeld[k] ? " " + std::to_string(KeyOfTheOrbit(k)) : std::string();
		}

		printf("AVP_OpenInteng: keys: orbit %s: frame %d: the keys held (%s) moved nothing: camera %d %d %d turn %d look %d roll %d, speed %d\n", keyOrbit.name.c_str(),
			keyOrbit.frames, held.empty() ? "none" : held.c_str() + 1, seen.place[0], seen.place[1], seen.place[2], seen.turn, seen.look, seen.roll, seen.speed);
	}

	// each phase's start, with the camera then: the orbit's way can be followed in the output
	if (keyOrbit.phase != phaseWas && keyOrbit.phase < 4)
	{
		static char const *const kPhases[4] = { "level", "travel", "pitch", "centre" };

		printf("AVP_OpenInteng: keys: orbit %s: stop %d, %s from frame %d: camera %d %d %d turn %d look %d roll %d, speed %d\n", keyOrbit.name.c_str(), keyOrbit.at + 1,
			kPhases[keyOrbit.phase], keyOrbit.frames, seen.place[0], seen.place[1], seen.place[2], seen.turn, seen.look, seen.roll, seen.speed);
	}

	if (!todo.said.empty())
	{
		printf("AVP_OpenInteng: %s\n", todo.said.c_str());
		fflush(stdout);
	}

	// the keys as a person's: a key it wants goes down and stays down, one it no longer wants comes up; a shot and the end let every key go
	for (size_t k = 0; k < (size_t)host::KeyOrbitKey::Count; k++)
	{
		bool const want = todo.hold[k] && !todo.shot && !todo.done;

		if (want != keyOrbitHeld[k] && KeyOfTheOrbit(k))
		{
			KeyScriptKey(KeyOfTheOrbit(k), want, false);
		}

		keyOrbitHeld[k] = want;
	}

	// ] or [: one press, as the speed's keys are read (their letter)
	if (todo.speedPress != 0 && !todo.shot && !todo.done)
	{
		uint8_t const key = todo.speedPress > 0 ? kKeyCloseBracket : kKeyOpenBracket;

		KeyScriptKey(key, true, false);
		EditorWindow_Post(editorWindow, kMsgChar, (WPARAM)(todo.speedPress > 0 ? ']' : '['), 1 | kScriptKeyMark);
		KeyScriptKey(key, false, false);
	}

	if (todo.shot)
	{
		keyShotAsked = ++keyShotsTaken;
		keyOrbitReport = keyShotsTaken;
	}

	if (todo.done)
	{
		if (!keyOrbit.failed && keyOrbit.good == 0 && keyOrbit.stops.size() > 1)
		{
			printf("AVP_OpenInteng: keys: orbit %s: no stop is clear: all %zu were left out for a wall: the step fails\n", keyOrbit.name.c_str(), keyOrbit.stops.size());
			fflush(stdout);
		}

		keyOrbitOn = false;
		return true;
	}

	return false;
}

// ---- -fps, -nocap and -fpsorbit <seconds>: a measure of the frame rate on a graphics card (written 2026-12-20) ----
// -fps: the log says once which renderer draws (on Linux the OpenGL context's own words: its version, renderer and vendor, as glGetString gives them), then every
// second how many frames were drawn in it. -nocap: THE FRAME CAP (in the main loop) is not waited for, so the frames come as fast as the machine draws them.
// -fpsorbit <seconds>: when the -keys script has ended, the camera goes once round the centre of the script's last orbit step, at that step's height and distance,
// by the WALL clock: each frame it is put at 360 degrees times the seconds gone over the seconds asked, so a fast machine and a slow one, and a run with the cap and
// one without, see the same views in the same seconds. The camera is PUT there (CameraOrbit_Place), not driven by keys: this is a measure, not a test of the keys.
// A script with no orbit step is measured still: the view as the script left it, for the same seconds.
// When the seconds are up the log says the frames drawn and the seconds they took, and the run ends two frames later.
using FrameRateClock = std::chrono::steady_clock;

static void FrameRate_Count(bool capOff)
{
	static bool said = false;
	static FrameRateClock::time_point secondStart;
	static long secondFrames = 0;

	if (!said)
	{
		said = true;
#ifdef __linux__
		char const *const describe = PlatformGL_Describe();

		printf("AVP_OpenInteng: fps: renderer: %s\n", describe && describe[0] ? describe : "(the OpenGL context has not said)");
#else
		printf("AVP_OpenInteng: fps: renderer: Direct3D 9\n");
#endif
		printf("AVP_OpenInteng: fps: the frame cap is %s\n", capOff ? "off (-nocap)" : "on (25 frames a second at most)");
		fflush(stdout);
		secondStart = FrameRateClock::now();
		return;
	}

	secondFrames++;

	double const seconds = std::chrono::duration<double>(FrameRateClock::now() - secondStart).count();

	if (seconds >= 1.0)
	{
		printf("AVP_OpenInteng: %s\n", host::FrameRate_SecondLine(secondFrames, seconds).c_str());
		fflush(stdout);
		secondFrames = 0;
		secondStart = FrameRateClock::now();
	}
}

static bool fpsOrbitOver = false;   // -fpsorbit's measure has ended (or could not start): the run ends

// A frame of the -fpsorbit measure, called once the script has ended: the camera put round the last orbit's centre (or held still). True while it goes on.
static bool FpsOrbit_Frame(FlyCamera *camera, long seconds, bool capOff)
{
	static bool started = false;
	static FrameRateClock::time_point start;
	static long drawn = 0;
	static double around0 = 0.0;
	static int32_t centre[3] = {};
	static bool still = false;   // no orbit in the script: the view is not moved

	if (fpsOrbitOver || seconds <= 0)
	{
		return false;
	}

	if (!started)
	{
		// the script's last orbit step gives the centre, the height and the distance. A script with none (Sky Map's main view is the star system's own camera,
		// turned by right drags, not the fly camera an orbit drives) is measured STILL: the view as the script left it, for the same seconds
		still = keyOrbit.stops.empty() || keyOrbit.at <= 0 || !(keyOrbit.distance > 0.0);

		for (int axis = 0; axis < 3 && !still; axis++)
		{
			centre[axis] = (int32_t)lround(keyOrbit.centre[axis]);   // inside the level's box: CameraOrbit_Place refuses a place past the camera's limits
		}

		around0 = still ? 0.0 : host::KeyOrbit_AroundOf(keyOrbit, keyOrbit.at - 1);   // where the last stop left the camera
		started = true;
		start = FrameRateClock::now();

		if (still)
		{
			printf("AVP_OpenInteng: fps orbit: the script made no orbit: the view is measured still, as the script left it, for %ld s, the frame cap %s\n", seconds, capOff ? "off" : "on");
		}
		else
		{
			printf("AVP_OpenInteng: fps orbit: round %s's centre %d %d %d, %.0f mm away, %.0f degrees up, from %.0f degrees round, once in %ld s, the frame cap %s\n",
				keyOrbit.name.c_str(), centre[0], centre[1], centre[2], keyOrbit.distance, keyOrbit.up, around0, seconds, capOff ? "off" : "on");
		}

		fflush(stdout);
	}

	double const gone = std::chrono::duration<double>(FrameRateClock::now() - start).count();

	if (gone >= (double)seconds)
	{
		printf("AVP_OpenInteng: %s\n", host::FrameRate_OrbitLine(drawn, gone, still, capOff).c_str());
		fflush(stdout);
		fpsOrbitOver = true;
		return false;
	}

	host::OrbitCamera place = {};

	if (!still && host::CameraOrbit_Place(centre, centre, host::FrameRate_AroundAt(around0, gone, seconds), keyOrbit.up, keyOrbit.distance, &place, nullptr))
	{
		camera->x = place.place[0];
		camera->y = place.place[1];
		camera->z = place.place[2];
		camera->turn = place.turn;
		camera->look = place.look;
		camera->roll = 0;
		FlyCamera_Hold(camera);   // held to the camera's limits, as after every move
	}

	drawn++;
	return true;
}

// ---- menu:TITLE>ITEM... (key_script.h): a menu of the editor's bar picked the way a mouse picks it ----
// The bar is hidden until the pointer is at the top edge of the window (y < 3) or Control is held, and shows while the pointer stays in it (BarDecide, editor_panels.cpp),
// so the step takes the title two frames: the pointer goes to the top edge over the title, and the next frame (the bar is shown by then) presses the title. Each item then takes
// a frame: the open drop-down is read as it is that frame (the row's place from its box), and the row is pressed. Everything goes through the window's own mouse messages
// (KeyScriptMouse), so the bar's own code is what is tested, on every system alike. A part the menu has not says which it has, lets go of the menu with Escape, and the step
// presses nothing more.
static bool keyMenuStopped = false;   // this step found nothing to press: the rest of its frames press nothing
static int keyMenuRow = -1;           // the bar row (physical) and the title in it that the step opened
static int keyMenuTitle = -1;
static bool keyMenuDirect = false;    // the title's menu has ONE row: pressing the title runs it, no drop-down opens (Strategy Data's Find Object, Find Errors, Help, and Mode > Exit on the flag page)

// A menu's or an item's words as a script names them: lower case, the & mark and any shortcut text after a tab taken out
static std::string KeyScriptMenuWords(char const *shown)
{
	std::string words;

	for (char const *at = shown; at && *at && *at != '\t'; at++)
	{
		if (*at != '&')
		{
			words += (char)((*at >= 'A' && *at <= 'Z') ? *at - 'A' + 'a' : *at);
		}
	}

	while (!words.empty() && words.back() == ' ')
	{
		words.pop_back();
	}

	return words;
}

// A place in the panels' own pixels (the bar's boxes) as the window's pixel a real mouse would be at: InThePanels backwards (the text scale, then the stretch of the
// panels' picture over the window, which is none when the two sizes agree)
static void KeyScriptPanelsToWindow(int32_t ownX, int32_t ownY, int *windowX, int *windowY)
{
	int64_t x = host::TextScale_ToWindow(ownX);
	int64_t y = host::TextScale_ToWindow(ownY);
	RECT inside = {};
	int32_t panelsWidth = 0, panelsHeight = 0;

	if (ViewSurface_PanelsSize(&panelsWidth, &panelsHeight) && panelsWidth > 0 && panelsHeight > 0 && EditorWindow_Inside(editorWindow, &inside))
	{
		x = x * (inside.right - inside.left) / panelsWidth;
		y = y * (inside.bottom - inside.top) / panelsHeight;
	}

	*windowX = (int)x;
	*windowY = (int)y;
}

// One left click at a place of the panels' pixels: the pointer there, the button down and up
static bool KeyScriptPressAt(int32_t ownX, int32_t ownY)
{
	int x = 0, y = 0;

	KeyScriptPanelsToWindow(ownX, ownY, &x, &y);
	return KeyScriptMouse(kMsgMouseMove, 0, x, y) && KeyScriptMouse(kMsgLeftDown, kHeldLeft, x, y) && KeyScriptMouse(kMsgLeftUp, 0, x, y);
}

// A place of the panels' pixels: the pointer put there and nothing pressed (menulit:), or one left click there (menu:)
static void KeyScriptPointOrPress(bool pointOnly, int32_t ownX, int32_t ownY)
{
	int x = 0, y = 0;

	if (!pointOnly)
	{
		KeyScriptPressAt(ownX, ownY);
		return;
	}

	KeyScriptPanelsToWindow(ownX, ownY, &x, &y);
	KeyScriptMouse(kMsgMouseMove, 0, x, y);
}

static void KeyScriptMenuStop(std::string const &said)
{
	printf("AVP_OpenInteng: keys: menu: %s\n", said.c_str());
	fflush(stdout);
	KeyScriptKey(kKeyEscape, true, false);   // lets go of a menu that may be open; Escape closes nothing else that matters here
	KeyScriptKey(kKeyEscape, false, false);
	keyMenuStopped = true;
}

static void PlayTheMenu(host::KeyStep const &step, int frame)
{
	std::vector<std::string> parts(1);

	for (char const letter : step.text)
	{
		if (letter == '>')
		{
			parts.emplace_back();
		}
		else
		{
			parts.back() += letter;
		}
	}

	ui::MenuBar &bar = keyMenuRow == 0 ? menuBar : lowerBar[(keyMenuRow > 0 ? keyMenuRow : 1) - 1];

	if (frame == 0)
	{
		keyMenuStopped = false;
		keyMenuRow = -1;
		keyMenuTitle = -1;
		std::string titles;

		for (size_t row = 0; row < barRowCount && row < barRows.rowCount && keyMenuRow < 0; row++)
		{
			for (size_t m = 0; m < barRows.menuCount[row]; m++)
			{
				titles += (titles.empty() ? "" : ", ") + std::string(barRows.menus[row][m].title ? barRows.menus[row][m].title : "?");

				if (KeyScriptMenuWords(barRows.menus[row][m].title) == parts[0])
				{
					keyMenuRow = (int)row;
					keyMenuTitle = (int)m;
					keyMenuDirect = barRows.menus[row][m].count == 1;
					break;
				}
			}
		}

		if (keyMenuRow < 0)
		{
			KeyScriptMenuStop("no menu titled \"" + parts[0] + "\" on the bar; the titles are: " + titles);
			return;
		}

		// a title that is its own row: its press runs it, so the row asked for is checked BEFORE the press, never after
		if (keyMenuDirect && parts.size() == 2)
		{
			ui::Menu const &only = barRows.menus[keyMenuRow][keyMenuTitle];

			if (KeyScriptMenuWords(only.items[0].name) != parts[1])
			{
				KeyScriptMenuStop("no item \"" + parts[1] + "\" in \"" + parts[0] + "\"; its one row is: " + std::string(only.items[0].name) + " (nothing pressed)");
				return;
			}
		}

		// the pointer to the top edge, over the title: the bar shows while it is there (the title's own row too: the pointer stays inside the bars' height)
		ui::Box const title = (keyMenuRow == 0 ? menuBar : lowerBar[keyMenuRow - 1]).TitleBox((size_t)keyMenuTitle);
		int x = 0, y = 0;

		KeyScriptPanelsToWindow(title.x + title.width / 2, 1, &x, &y);

		if (!KeyScriptMouse(kMsgMouseMove, 0, x, 1))
		{
			KeyScriptMenuStop("the title \"" + parts[0] + "\" is outside the window");
		}

		return;
	}

	if (keyMenuStopped || keyMenuRow < 0)
	{
		return;
	}

	if (frame == 1)
	{
		ui::Box const title = bar.TitleBox((size_t)keyMenuTitle);
		char const *const verbWord = step.kind == host::KeyStepKind::MenuLit ? "menulit" : "menu";

		// a title that is its own row, only pointed at (menulit:): the pointer goes on the title and nothing is pressed
		if (keyMenuDirect && step.kind == host::KeyStepKind::MenuLit && parts.size() == 2)
		{
			int pointX = 0, pointY = 0;

			KeyScriptPanelsToWindow(title.x + title.width / 2, title.y + title.height / 2, &pointX, &pointY);
			KeyScriptMouse(kMsgMouseMove, 0, pointX, pointY);
			printf("AVP_OpenInteng: keys: menulit %s: pointer on the title \"%s\", which is the row itself\n", step.text.c_str(), parts[0].c_str());
			fflush(stdout);
			return;
		}

		// the title's menu is open already (a menulit: left it open with its row lit): a press on the title would close it, so a menu: step after it goes on from the open menu
		if (bar.IsOpen() && bar.OpenMenu() == keyMenuTitle)
		{
			printf("AVP_OpenInteng: keys: %s %s: the menu is open already, its title not pressed\n", verbWord, step.text.c_str());
			fflush(stdout);
			return;
		}

		if (!KeyScriptPressAt(title.x + title.width / 2, title.y + title.height / 2))
		{
			KeyScriptMenuStop("the title \"" + parts[0] + "\" is outside the window");
			return;
		}

		printf("AVP_OpenInteng: keys: %s %s: clicked the title at %d,%d\n", verbWord, step.text.c_str(), (int)(title.x + title.width / 2), (int)(title.y + title.height / 2));
		fflush(stdout);
		return;
	}

	// an item: frame 2 is the second part, and so on (the parser gives a menu step parts + 1 frames; the check keeps this read inside the parts however the step was made)
	if ((size_t)frame - 1 >= parts.size())
	{
		return;
	}

	std::string const &want = parts[(size_t)frame - 1];

	// A TITLE THAT IS ITS OWN ROW (one row, no drop-down): its press already ran it, or menulit's pointer is on it: the row's words must be its own, and there is nothing more to press
	if (keyMenuDirect && parts.size() == 2 && !bar.IsOpen())
	{
		ui::Menu const &only = barRows.menus[keyMenuRow][keyMenuTitle];

		if (only.count != 1 || KeyScriptMenuWords(only.items[0].name) != want)
		{
			KeyScriptMenuStop("no item \"" + want + "\" in \"" + parts[0] + "\"; its one row is: " + std::string(only.count ? only.items[0].name : "?"));
			return;
		}

		printf("AVP_OpenInteng: keys: %s %s: the title is the row \"%s\": %s\n", step.kind == host::KeyStepKind::MenuLit ? "menulit" : "menu", step.text.c_str(), want.c_str(),
			step.kind == host::KeyStepKind::MenuLit ? "only pointed at" : "its press ran it");
		fflush(stdout);
		return;
	}

	// menulit:'s last part is only pointed at (the row is lit for the next shot), and the row must be the only one with those words; every other part is clicked as menu: does
	bool const lit = step.kind == host::KeyStepKind::MenuLit && (size_t)frame == parts.size();
	char const *const verb = step.kind == host::KeyStepKind::MenuLit ? "menulit" : "menu";

	if (!bar.IsOpen())
	{
		KeyScriptMenuStop("\"" + parts[0] + "\" is not open for \"" + want + "\" (the title's press did not open it)");
		return;
	}

	ui::Menu const &open = barRows.menus[keyMenuRow][bar.OpenMenu()];
	std::string rows;

	// a cascade that is shown (an item with rows of its own, pressed the frame before) is looked at first, then the drop-down
	int const holderAt = bar.CascadeOf();

	if (holderAt >= 0)
	{
		ui::Box const cascade = bar.CascadeBox();
		ui::MenuItem const &holder = open.items[holderAt];

		size_t same = 0;

		for (size_t k = 0; lit && k < holder.subCount && cascade.height > 0; k++)
		{
			same += KeyScriptMenuWords(holder.subItems[k].name) == want ? 1u : 0u;
		}

		if (same > 1)
		{
			KeyScriptMenuStop(std::to_string(same) + " rows of the cascade have the words \"" + want + "\": refused, the pointer not moved");
			return;
		}

		for (size_t k = 0; k < holder.subCount && cascade.height > 0; k++)
		{
			rows += (rows.empty() ? "" : ", ") + std::string(holder.subItems[k].name);

			if (KeyScriptMenuWords(holder.subItems[k].name) == want)
			{
				int32_t const x = cascade.x + cascade.width / 2, y = cascade.y + (int32_t)k * bar.ItemHeight() + bar.ItemHeight() / 2;

				KeyScriptPointOrPress(lit, x, y);
				printf("AVP_OpenInteng: keys: %s %s: %s \"%s\" in the cascade at %d,%d\n", verb, step.text.c_str(), lit ? "pointer on" : "clicked", want.c_str(), (int)x, (int)y);
				fflush(stdout);
				return;
			}
		}
	}

	ui::Box const drop = bar.DropBox();
	size_t sameShown = 0;

	for (size_t k = 0; lit && k < bar.ShownItems(); k++)
	{
		sameShown += KeyScriptMenuWords(open.items[bar.FirstShownItem() + k].name) == want ? 1u : 0u;
	}

	if (sameShown > 1)
	{
		KeyScriptMenuStop(std::to_string(sameShown) + " rows of \"" + parts[0] + "\" have the words \"" + want + "\": refused, the pointer not moved");
		return;
	}

	for (size_t k = 0; k < bar.ShownItems(); k++)
	{
		ui::MenuItem const &item = open.items[bar.FirstShownItem() + k];

		if (holderAt < 0)
		{
			rows += (rows.empty() ? "" : ", ") + std::string(item.name);
		}

		if (KeyScriptMenuWords(item.name) == want)
		{
			int32_t const x = drop.x + drop.width / 2, y = drop.y + (int32_t)k * bar.ItemHeight() + bar.ItemHeight() / 2;

			KeyScriptPointOrPress(lit, x, y);
			printf("AVP_OpenInteng: keys: %s %s: %s \"%s\" at %d,%d\n", verb, step.text.c_str(), lit ? "pointer on" : "clicked", want.c_str(), (int)x, (int)y);
			fflush(stdout);
			return;
		}
	}

	KeyScriptMenuStop("no item \"" + want + "\" in \"" + parts[0] + "\"; the items shown are: " + rows);
}

static void PlayThePopup(host::KeyStep const &step, int frame);   // below, with the pop-up's own variables

// camera:X:Y:Z:TURN:LOOK (step `number`, from 1): the camera put there, as a scenario's "camera" and "camera-look" lines put it (kHarnessCamera), and the
// same "camera:" line said. The numbers were bounded when the script was read (key_script.h). It is called at the start of the frame AFTER the step's
// own (keyCameraPending), as a key pressed in a step is read at the next frame's pump: the frame drawn in the step's own frame (a shot asked just before
// it) still shows the camera as it was.
static void PlayTheCamera(host::KeyStep const &step, size_t number)
{
	if (!theCamera)
	{
		printf("AVP_OpenInteng: keys: step %zu: camera: refused: no level is open, so there is no camera to put\n", number);
		fflush(stdout);
		return;
	}

	// on Sky Map the orbit camera would put its own eye back the next frame: it stands aside while the script holds the camera, as for a scenario's
	if (host::SkyMapScreen_Is(barScreen))
	{
		host::StarProof_HarnessCameraHold();
	}

	theCamera->x = step.place[0];
	theCamera->y = step.place[1];
	theCamera->z = step.place[2];
	theCamera->turn = step.turn;
	theCamera->look = step.look;
	theCamera->roll = 0;   // the five numbers name a camera with no roll (as -at's): a roll left by the steps before (an orbit's stop, a roll key) is taken off
	FlyCamera_Hold(theCamera);
	printf("AVP_OpenInteng: camera: %d %d %d %d look %d roll %d\n", theCamera->x, theCamera->y, theCamera->z, theCamera->turn, theCamera->look, theCamera->roll);
	fflush(stdout);
}

// One frame of the script. The step being played gets this frame's messages (the editor reads them at the next frame's pump, as a real
// key's), and a step that has had its frames moves on to the next. A shot asks for the next frame drawn and takes this frame for itself:
// nothing else is pressed in it, so the next frame (the one saved) shows what the steps before the shot did, and none of what comes after.
// A pixel of the editor's window as a place of the panels' own pixels (a press's place, as InThePanels gives it): KeyScriptPanelsToWindow backwards
static void KeyScriptWindowToPanels(int windowX, int windowY, int32_t *ownX, int32_t *ownY)
{
	int64_t x = windowX;
	int64_t y = windowY;
	RECT inside = {};
	int32_t panelsWidth = 0, panelsHeight = 0;

	if (ViewSurface_PanelsSize(&panelsWidth, &panelsHeight) && panelsWidth > 0 && panelsHeight > 0 && EditorWindow_Inside(editorWindow, &inside) && inside.right > inside.left &&
		inside.bottom > inside.top)
	{
		x = x * panelsWidth / (inside.right - inside.left);
		y = y * panelsHeight / (inside.bottom - inside.top);
	}

	*ownX = host::TextScale_ToOwn((int32_t)x);
	*ownY = host::TextScale_ToOwn((int32_t)y);
}

// A click:, rclick: or dclick: whose pixel lands in a window of ours is said (before the click is handled), so a tour can warn that the step clicks by pixel
// what press:, tick:, untick: or field: would name: a pixel misses when the window moves or grows, and a reader can't tell what it clicked
static void KeyScriptClickInWindow(host::KeyStep const &step)
{
	int32_t x = 0, y = 0;

	KeyScriptWindowToPanels(step.x1, step.y1, &x, &y);

	if (host::Dialogs_InWindow(x, y))
	{
		printf("AVP_OpenInteng: keys: step %zu's click at %d,%d is inside the window \"%s\": press:, tick:, untick: or field: would name what it clicks\n", keyStepAt + 1, step.x1,
			step.y1, host::Dialogs_OpenName().c_str());
		fflush(stdout);
	}
}

// press:, tick:, untick: and field: (key_script.h): the open window's part found BY ITS WORDS (dialogs.h Dialogs_FindPart), then one left click at its middle
// through the same path a real click takes (KeyScriptPressAt: the pointer put there, the button down and up, as the window's own messages). The log says what
// was hit and where, or why nothing was clicked. tick: on a box that is ticked already (untick: on one that isn't) leaves it as it is and says so
// A LIST window's row picked by its words (press: on a list, as the scenarios' click-choice does): the rows of the page shown are the state's cells, "words@x,y,width,height" separated
// by |. An exact match of the words wins, else the start of the words at a word boundary; no row, or two rows with them, picks nothing and says which. false when no list is open
static bool PressAListRow(std::string const &want)
{
	std::string const cells = host::Dialogs_State().cells;
	std::string const window = host::Dialogs_OpenName();

	if (cells.empty())
	{
		return false;
	}

	std::vector<std::string> exact, starts;
	std::string boxes[2];
	size_t at = 0;

	while (at <= cells.size())
	{
		size_t const end = cells.find('|', at) == std::string::npos ? cells.size() : cells.find('|', at);
		std::string const cell = cells.substr(at, end - at);
		size_t const mark = cell.rfind('@');

		at = end + 1;

		if (mark == std::string::npos)
		{
			continue;
		}

		std::string const words = KeyScriptMenuWords(cell.substr(0, mark).c_str());

		if (words == want)
		{
			exact.push_back(cell);
		}
		else if (words.compare(0, want.size(), want) == 0 && words.size() > want.size() && words[want.size()] == ' ')
		{
			starts.push_back(cell);
		}
	}

	std::vector<std::string> const &found = exact.empty() ? starts : exact;

	if (found.size() != 1)
	{
		printf("AVP_OpenInteng: keys: press %s: %s in the list \"%s\": nothing clicked\n", want.c_str(), found.empty() ? "no row has those words" : (std::to_string(found.size()) + " rows have those words").c_str(), window.c_str());
		fflush(stdout);
		return true;
	}

	int x = 0, y = 0, w = 0, h = 0;
	size_t const mark = found[0].rfind('@');

	if (sscanf(found[0].c_str() + mark + 1, "%d,%d,%d,%d", &x, &y, &w, &h) != 4)
	{
		printf("AVP_OpenInteng: keys: press %s: the list's row has no place: nothing clicked\n", want.c_str());
		fflush(stdout);
		return true;
	}

	bool const sent = KeyScriptPressAt(x + w / 2, y + h / 2);

	printf("AVP_OpenInteng: keys: press %s: %s the row \"%s\" at %d,%d in the list \"%s\"\n", want.c_str(), sent ? "picked" : "nothing picked, its middle is outside the editor's window:",
		found[0].substr(0, mark).c_str(), x + w / 2, y + h / 2, window.c_str());
	fflush(stdout);
	return true;
}

static void PlayTheWidget(host::KeyStep const &step)
{
	if (step.kind == host::KeyStepKind::Press && PressAListRow(step.text))
	{
		return;
	}

	bool const tick = step.kind == host::KeyStepKind::Tick;
	bool const untick = step.kind == host::KeyStepKind::Untick;
	char const *const verb = step.kind == host::KeyStepKind::Press ? "press" : tick ? "tick" : untick ? "untick" : "field";
	host::DialogPartKind const kind = step.kind == host::KeyStepKind::Press ? host::DialogPartKind::Button : (tick || untick) ? host::DialogPartKind::Check : host::DialogPartKind::Field;
	std::string const window = host::Dialogs_OpenName();
	host::DialogFoundPart part;
	std::string why;

	if (!host::Dialogs_FindPart(kind, step.text, &part, &why))
	{
		printf("AVP_OpenInteng: keys: %s %s: %s: nothing clicked\n", verb, step.text.c_str(), why.c_str());
	}
	else if ((tick && part.checked) || (untick && !part.checked))
	{
		printf("AVP_OpenInteng: keys: %s %s: \"%s\" is %s already: left as it is\n", verb, step.text.c_str(), part.words.c_str(), tick ? "ticked" : "not ticked");
	}
	else
	{
		int32_t const x = part.box.x + part.box.width / 2;
		int32_t const y = part.box.y + part.box.height / 2;
		bool const sent = KeyScriptPressAt(x, y);

		printf("AVP_OpenInteng: keys: %s %s: %s \"%s\" at %d,%d in \"%s\"%s\n", verb, step.text.c_str(), sent ? "clicked" : "nothing clicked, its middle is outside the editor's window:",
			part.words.c_str(), (int)x, (int)y, window.c_str(), part.enabled ? "" : " (it is off: a click on it does what a real one does, and the window may say why)");
	}

	fflush(stdout);
}

// gizmo:move and gizmo:turn (key_script.h). On the step's first frame the drag is worked out from the gizmo shown then (Shape Mode's piece gizmo on that screen, else
// the screen's own: gizmo_screen.h), with the gizmo's own sums (gizmo.h Gizmo_ScriptDrag); then it is played as drag: plays its pixels, the left button held from the
// press to the release. A turn of a whole number of 15 degrees is dragged with Shift held, the gizmo's own snap, so the turn is exactly that and a turn back is exact
// too. A refused step presses nothing. A few frames after the release (the release is read in between) the log says where the thing is and how it is turned
struct KeyGizmoDrag
{
	bool on = false;
	bool shift = false;
	int x1 = 0, y1 = 0, x2 = 0, y2 = 0;   // the editor's window's pixels, as click: and drag: take them
};

static KeyGizmoDrag keyGizmoDrag;
static int keyGizmoPoseIn = 0;            // frames until the place and turn after a gizmo: drag are logged
static std::string keyGizmoPoseWhat;      // that step's words, for the line

// A place in the editor's own pixels of the 3D view's window as the pixel of the editor's window a real mouse would be at: the text scale undone, then the view
// window's place in the editor's (the way KeyScriptMouse maps it back)
static void KeyScriptViewToWindow(int32_t ownX, int32_t ownY, int *x, int *y)
{
	POINT at = { (LONG)host::TextScale_ToWindow(ownX), (LONG)host::TextScale_ToWindow(ownY) };

	if (hWndMain && hWndMain != editorWindow)
	{
		EditorWindow_MapPoint(hWndMain, editorWindow, &at);
	}

	*x = (int)at.x;
	*y = (int)at.y;
}

static std::string KeyGizmoPoseWords()
{
	std::string const words = host::ShapeModeScreen_Is(barScreen) ? host::ShapeMode_PickedPieceWords() : GizmoScreen_PoseWords();

	return words.empty() ? std::string("nothing is picked") : words;
}

static void PlayTheGizmo(host::KeyStep const &step, int at, bool first, bool last)
{
	host::GizmoHandle const handle = (host::GizmoHandle)((int)(step.gizmoTurn ? host::GizmoHandle::TurnX : host::GizmoHandle::MoveX) + step.gizmoAxis);
	std::string const what = std::string("gizmo ") + (step.gizmoTurn ? "turn " : "move ") + (char)('x' + step.gizmoAxis) + " " + std::to_string(step.amount);

	if (first)
	{
		host::GizmoShown shown;
		bool const has = host::ShapeModeScreen_Is(barScreen) ? host::ShapeMode_GizmoShown(&shown) : GizmoScreen_Shown(&shown);
		std::string why = "no gizmo is shown (a thing must be picked; none shows while a window, a menu or one of the screen's waits is up)";
		int32_t press[2] = { 0, 0 }, release[2] = { 0, 0 };
		double got = 0.0;

		keyGizmoDrag = KeyGizmoDrag();

		if (has && host::Gizmo_ScriptDrag(shown, handle, (double)step.amount, press, release, &got, &why))
		{
			KeyScriptViewToWindow(press[0] + shown.viewX, press[1] + shown.viewY, &keyGizmoDrag.x1, &keyGizmoDrag.y1);
			KeyScriptViewToWindow(release[0] + shown.viewX, release[1] + shown.viewY, &keyGizmoDrag.x2, &keyGizmoDrag.y2);
			keyGizmoDrag.shift = step.gizmoTurn && step.amount % 15 == 0 && fabs(got - (double)step.amount) < 7.5;
			keyGizmoDrag.on = true;
			printf("AVP_OpenInteng: keys: %s: pressing \"%s\" at %d,%d, letting go at %d,%d over %d frames%s; those pixels give %.1f %s; before it, %s\n", what.c_str(),
				host::Gizmo_HandleName(handle), keyGizmoDrag.x1, keyGizmoDrag.y1, keyGizmoDrag.x2, keyGizmoDrag.y2, step.frames,
				keyGizmoDrag.shift ? " with Shift held (15-degree steps)" : "", got, step.gizmoTurn ? "degrees" : "mm", KeyGizmoPoseWords().c_str());
		}
		else
		{
			printf("AVP_OpenInteng: keys: %s: %s: nothing pressed\n", what.c_str(), why.c_str());
		}

		fflush(stdout);
	}

	if (!keyGizmoDrag.on)
	{
		return;
	}

	// as drag: plays it (PlayTheKeyScript), the pointer on the straight line from the press to the release
	WPARAM const held = kHeldLeft | (keyGizmoDrag.shift ? kHeldShift : 0);
	int const along = step.frames > 1 ? at : 1;
	int const of = step.frames > 1 ? step.frames - 1 : 1;
	int const x = keyGizmoDrag.x1 + (keyGizmoDrag.x2 - keyGizmoDrag.x1) * along / of;
	int const y = keyGizmoDrag.y1 + (keyGizmoDrag.y2 - keyGizmoDrag.y1) * along / of;
	bool sent = true;

	if (first)
	{
		sent = KeyScriptMouse(kMsgMouseMove, 0, keyGizmoDrag.x1, keyGizmoDrag.y1) && KeyScriptMouse(kMsgLeftDown, kHeldLeft, keyGizmoDrag.x1, keyGizmoDrag.y1);
	}

	sent = sent && (step.frames == 1 || !first ? KeyScriptMouse(kMsgMouseMove, held, x, y) : true);

	if (last)
	{
		sent = KeyScriptMouse(kMsgLeftUp, keyGizmoDrag.shift ? kHeldShift : 0, keyGizmoDrag.x2, keyGizmoDrag.y2) && sent;
		keyGizmoDrag.on = false;
		keyGizmoPoseIn = 3;
		keyGizmoPoseWhat = what;
	}

	if (!sent)
	{
		printf("AVP_OpenInteng: keys: %s: a part of the drag was outside the editor's window and refused\n", what.c_str());
		fflush(stdout);
	}
}

static void PlayTheKeyScript(long frame, int viewWidth, int viewHeight)
{
	// a gizmo: drag let go a few frames ago: where the thing is now (PlayTheGizmo)
	if (keyGizmoPoseIn > 0 && --keyGizmoPoseIn == 0)
	{
		printf("AVP_OpenInteng: keys: %s: after it, %s\n", keyGizmoPoseWhat.c_str(), KeyGizmoPoseWords().c_str());
		fflush(stdout);
	}

	// a camera: step played last frame is put now, before this frame is drawn (PlayTheCamera says why)
	if (keyCameraPending > 0 && keyCameraPending <= keySteps.size())
	{
		PlayTheCamera(keySteps[keyCameraPending - 1], keyCameraPending);
	}

	keyCameraPending = 0;

	while (keyStepAt < keySteps.size())
	{
		host::KeyStep const &step = keySteps[keyStepAt];

		if (step.kind == host::KeyStepKind::Orbit)
		{
			// as many frames as it needs: the next step starts on the frame after it ends
			if (PlayTheOrbit(step, viewWidth, viewHeight))
			{
				keyStepAt++;
				keyStepFrame = 0;
			}

			return;
		}

		if (step.kind == host::KeyStepKind::Shot)
		{
			keyShotAsked = ++keyShotsTaken;
			keyStepAt++;
			return;   // the next step starts on the frame the shot is saved at, so its first key is read the frame after
		}

		bool const first = keyStepFrame == 0;
		bool const last = keyStepFrame + 1 >= step.frames;

		switch (step.kind)
		{
			case host::KeyStepKind::Key:
				if (first)
				{
					if (step.ctrl) KeyScriptKey(kKeyCtrl, true, false);
					if (step.shift) KeyScriptKey(kKeyShift, true, false);
					if (step.alt) KeyScriptKey(kKeyAlt, true, true);

					KeyScriptKey(step.key, true, step.alt);

					int const letter = KeyScriptLetter(step.key, step.shift, step.ctrl);

					if (letter)
					{
						EditorWindow_Post(editorWindow, step.alt ? kMsgSysChar : kMsgChar, (WPARAM)letter, 1 | kScriptKeyMark);
					}
				}

				if (last)
				{
					KeyScriptKey(step.key, false, step.alt);

					if (step.alt) KeyScriptKey(kKeyAlt, false, true);
					if (step.shift) KeyScriptKey(kKeyShift, false, false);
					if (step.ctrl) KeyScriptKey(kKeyCtrl, false, false);
				}

				break;
			case host::KeyStepKind::Click:
			case host::KeyStepKind::RightClick:
			case host::KeyStepKind::DoubleClick:
				KeyScriptClickInWindow(step);
				KeyScriptClick(step);
				break;
			case host::KeyStepKind::Drag:
			{
				// the pointer's place this frame, on the straight line from the first pixel to the second; the left button, or the right for rdrag, or
				// none for point (only the pointer moves: no button goes down or up, and the moves say no button is held)
				unsigned int const down = step.right ? kMsgRightDown : kMsgLeftDown;
				unsigned int const up = step.right ? kMsgRightUp : kMsgLeftUp;
				WPARAM const button = step.noButton ? 0 : (step.right ? kHeldRight : kHeldLeft);
				int const along = step.frames > 1 ? keyStepFrame : 1;
				int const of = step.frames > 1 ? step.frames - 1 : 1;
				int const x = step.x1 + (step.x2 - step.x1) * along / of;
				int const y = step.y1 + (step.y2 - step.y1) * along / of;
				bool sent = true;

				if (first)
				{
					sent = KeyScriptMouse(kMsgMouseMove, 0, step.x1, step.y1) && (step.noButton || KeyScriptMouse(down, button, step.x1, step.y1));
				}

				sent = sent && (step.frames == 1 || !first ? KeyScriptMouse(kMsgMouseMove, button, x, y) : true);

				if (last && !step.noButton)
				{
					sent = KeyScriptMouse(up, 0, step.x2, step.y2) && sent;
				}

				if (!sent)
				{
					printf("AVP_OpenInteng: keys: step %zu's drag goes outside the window: a part of it was refused\n", keyStepAt + 1);
					fflush(stdout);
				}

				break;
			}
			case host::KeyStepKind::Type:
			{
				char const typed = step.text[(size_t)keyStepFrame];
				uint8_t const key = host::KeyScript_KeyOfLetter(typed);
				bool const upper = typed >= 'A' && typed <= 'Z';

				if (upper) KeyScriptKey(kKeyShift, true, false);

				KeyScriptKey(key, true, false);
				EditorWindow_Post(editorWindow, kMsgChar, (WPARAM)(uint8_t)typed, 1 | kScriptKeyMark);
				KeyScriptKey(key, false, false);

				if (upper) KeyScriptKey(kKeyShift, false, false);

				break;
			}
			case host::KeyStepKind::Menu:
			case host::KeyStepKind::MenuLit:
				PlayTheMenu(step, keyStepFrame);
				break;
			case host::KeyStepKind::Popup:
			case host::KeyStepKind::PopupLit:
				PlayThePopup(step, keyStepFrame);
				break;
			case host::KeyStepKind::Camera:
				keyCameraPending = keyStepAt + 1;   // put at the start of the next frame's script
				break;
			case host::KeyStepKind::Press:
			case host::KeyStepKind::Tick:
			case host::KeyStepKind::Untick:
			case host::KeyStepKind::Field:
				PlayTheWidget(step);
				break;
			case host::KeyStepKind::Gizmo:
				PlayTheGizmo(step, keyStepFrame, first, last);
				break;
			default:   // Wait: nothing pressed
				break;
		}

		keyStepFrame++;

		if (keyStepFrame >= step.frames)
		{
			keyStepAt++;
			keyStepFrame = 0;
		}

		break;
	}

	if (keyStepAt >= keySteps.size() && keyStepFrame == 0 && !keySteps.empty())
	{
		printf("AVP_OpenInteng: keys: done at frame %ld, %zu steps, %d shots\n", frame, keySteps.size(), keyShotsTaken);
		fflush(stdout);
		keyStepFrame = -1;   // said once
		keyScriptDoneAt = frame;
	}
}

// This frame's step in whole millimetres, held to the range one frame can move the camera (camera_speed_step.h)
static int StepAtTheSpeed()
{
	return host::CameraStep_Held(stepMillimetres);
}

static void SaySpeed()
{
	extern double local_scale;

	_snprintf_s(speedWords, sizeof(speedWords), _TRUNCATE, "Camera speed: %d (%d mm a second)", speedUnits / 3, (int)((double)speedUnits * 16384.0 / 100.0 * (local_scale > 0.0 ? local_scale : 1.0)));
	statusWords = speedWords;
}

// A change of speed, by 3 a press as inteng, 3 at the least and 3000 at the most (camera_speed_step.h: inteng has no top); says the speed
static void ChangeTheSpeed(int by)
{
	if (by != 0)
	{
		speedUnits = host::CameraSpeed_Pressed(speedUnits, by > 0);
	}

	// kept for the next start (inteng writes it when it ends); the settings file is the editor's own, written over only whole (put_in_place.h): a failure
	// leaves it as it was and says nothing here, as before, unless Windows stopped halfway (then the next frame says so)
	if (layoutSettingsFile[0])
	{
		char number[16];
		std::string why;
		bool filesLeft = false;

		_snprintf_s(number, sizeof(number), _TRUNCATE, "%d", speedUnits);
		host::PutInPlace_WriteSetting(layoutSettingsFile, "Editor", "CameraSpeed", number, &why, &filesLeft);
	}

	SaySpeed();
}
bool running = true;
static bool rightButtonDown = false;

// THE RIGHT-CLICK POP-UP (editor_bar.h): a screen's second menu, opened by a click of the RIGHT button that didn't drag (a drag turns and looks). It
// opens at the pointer, closes on a pick, a click elsewhere or Esc, and its items do what they do on a bar. (Added 2026-11-15 by Melanikus (Dietrich).)
ui::MenuBar popupBar;
EditorBarRoom popupRoom;
// the pop-up row whose sub-menu (cascade) a left press chose: the state line reports that cascade as the level shown only then, so a pop-up opened under the pointer on a
// cascade's row (which shows it at once, as inteng's) still reports its own rows until a row is clicked, as the harness's click-popup expects; -1 none (Drake 2026-11-24)
static int popupCascadeChosen = -1;
POINT popupAt = { 0, 0 };        // where it opens, in the editor window
static POINT rightPressedAt = { 0, 0 }; // where the right button went down
static bool rightDragged = false;       // the pointer moved while the right button was down
static int rightRawX = 0;               // where the right button went down, in the window that got the message
static int rightRawY = 0;

// A pop-up row's words as the script names them (KeyScriptMenuWords), the cascade's own mark " >" (editor_bar.cpp) taken out
static std::string KeyScriptPopupWords(char const *shown)
{
	std::string words = shown ? shown : "";

	if (words.size() > 2 && words.compare(words.size() - 2, 2, " >") == 0)
	{
		words.resize(words.size() - 2);
	}

	return KeyScriptMenuWords(words.c_str());
}

// popup:ROW[>ITEM] and popuplit:ROW (key_script.h), a row of the right-click pop-up that is open, found by its words in the shown rows (as the bar's menu: step finds its items): clicked,
// or only the pointer put on it so that it is lit. A part is one frame: the first is a row of the pop-up, the second an item of the cascade that row's click opened. Refused (nothing
// clicked, the log says why, Escape lets go of whatever is open): no pop-up open, no row with those words, or more than one
static void PlayThePopup(host::KeyStep const &step, int frame)
{
	std::vector<std::string> parts(1);

	for (char const letter : step.text)
	{
		if (letter == '>')
		{
			parts.emplace_back();
		}
		else
		{
			parts.back() += letter;
		}
	}

	if (frame == 0)
	{
		keyMenuStopped = false;
	}

	if (keyMenuStopped || (size_t)frame >= parts.size())
	{
		return;
	}

	std::string const &want = parts[(size_t)frame];
	bool const lit = step.kind == host::KeyStepKind::PopupLit;
	auto const stop = [&](std::string const &said)
	{
		printf("AVP_OpenInteng: keys: %s %s: %s\n", lit ? "popuplit" : "popup", step.text.c_str(), said.c_str());
		fflush(stdout);
		KeyScriptKey(kKeyEscape, true, false);   // lets go of the pop-up (or whatever is open instead of it)
		KeyScriptKey(kKeyEscape, false, false);
		keyMenuStopped = true;
	};

	if (!popupBar.IsOpen() || popupRoom.menuCount != 1)
	{
		stop(std::string("no pop-up is open for \"") + want + "\"" + (ADialogIsOpen() ? " (a list window is open instead)" : ""));
		return;
	}

	// the rows shown now: the cascade's when a row's click chose it (frame 1 on), else the pop-up's own
	ui::MenuItem const *rowItems = popupRoom.menus[0].items;
	size_t rowCount = popupRoom.menus[0].count, firstShown = popupBar.FirstShownItem(), shown = popupBar.ShownItems();
	ui::Box drop = popupBar.DropBox();
	int const holder = popupBar.LitItem();

	if (frame > 0)
	{
		ui::Box const cascade = popupBar.CascadeBox();

		if (!(cascade.width > 0 && cascade.height > 0 && holder >= 0 && holder == popupCascadeChosen && (size_t)holder < rowCount && rowItems[holder].subCount > 0))
		{
			stop(std::string("the row \"") + parts[0] + "\" opened no cascade for \"" + want + "\"");
			return;
		}

		rowCount = rowItems[holder].subCount;
		rowItems = rowItems[holder].subItems;
		firstShown = 0;
		shown = rowCount;
		drop = cascade;
	}

	std::string rows;
	size_t found = 0, at = 0;

	for (size_t k = 0; k < shown && firstShown + k < rowCount; k++)
	{
		std::string const words = KeyScriptPopupWords(rowItems[firstShown + k].name);

		rows += (rows.empty() ? "" : ", ") + std::string(rowItems[firstShown + k].name ? rowItems[firstShown + k].name : "?");

		if (words == want)
		{
			found++;
			at = k;
		}
	}

	if (found != 1)
	{
		stop(found == 0 ? "no row \"" + want + "\"; the rows shown are: " + rows : std::to_string(found) + " rows have the words \"" + want + "\": refused, nothing clicked");
		return;
	}

	int32_t const x = drop.x + drop.width / 2, y = drop.y + (int32_t)at * popupBar.ItemHeight() + popupBar.ItemHeight() / 2;
	int windowX = 0, windowY = 0;

	KeyScriptPanelsToWindow(x, y, &windowX, &windowY);

	bool const sent = lit ? KeyScriptMouse(kMsgMouseMove, 0, windowX, windowY) : KeyScriptPressAt(x, y);

	if (!sent)
	{
		stop(std::string("the row \"") + want + "\" is outside the window");
		return;
	}

	printf("AVP_OpenInteng: keys: %s %s: %s \"%s\" at %d,%d\n", lit ? "popuplit" : "popup", step.text.c_str(), lit ? "pointer on" : "clicked", want.c_str(), (int)x, (int)y);
	fflush(stdout);
}

// THE BUTTONS (A8, tool_buttons.h): the tool row at the top of the view and the action buttons above the status line. Planned each frame, with the
// boxes kept for the presses.
host::ToolButton toolButtons[host::kToolButtonMost];
host::ToolButton panelButtons[host::kToolButtonMost];
ui::Box toolBoxes[host::kToolButtonMost];
ui::Box panelBoxes[host::kToolButtonMost];
size_t toolPlaced = 0;
size_t panelPlaced = 0;

// THE THREE VIEWS (three_view.h): on inteng's Track Editing and Point Editing screens. Their numbers are fitted to the level (ours until read); the shared
// 3D cursor starts at 0, 0, 0 as inteng's does.
static host::ThreeViews threeViews;
static bool threeViewsFitted = false;
int32_t threeCursor[3] = { 0, 0, 0 };
static ui::Box threeBox = { 0, 0, 0, 0 };
int32_t trackSection = 0;          // the CURRENT section of the track, whose start and end markers the views show (FUN_004f0da0); stepped by , and . (ours)
static size_t trackSectionCount = 0;
static char trackWords[96];
bool trackDirty = false;           // the selected object's track changed (a paste, a field kept): its lines are made again
static uint32_t trackSeenChanges = 0xFFFFFFFFu;
static char threeWords[64];
static ui::Box threeMainBox = { 0, 0, 0, 0 };   // the bottom right quarter of the window's middle, where the 3D view is while the three views are shown

host::WaypointMode waypointMode;   // Waypoint mode's state (waypoint_mode.h)

// The screens AvPx's water is drawn on (water_look.h): Object Placement, Track Editing (which Object Placement enters with a tracked object selected: inteng's two are one menu object,
// and the water was left out of it, OI #169) and Strategy Data. Not the hub, nor any other screen.
static bool OnAWaterScreen()
{
	if (barScreen >= host::kIntengScreenCount)
	{
		return false;
	}

	char const *const name = host::kIntengScreens[barScreen].name;

	return strcmp(name, "Object Placement") == 0 || strcmp(name, "Track Editing") == 0 || strcmp(name, "Strategy Data") == 0;
}

bool OnWaypointScreen()
{
	return barScreen < host::kIntengScreenCount && strcmp(host::kIntengScreens[barScreen].name, "Waypoint") == 0;
}

// Waypoint mode's Edit Extents (mode 2) shows the waypoints' boxes and links in the three views (waypoint_view.h): inteng makes them in FUN_005846b0 only (W-5); modes 1 and 3 are the 3D view
static bool WaypointViewsOn()
{
	return OnWaypointScreen() && waypointMode.Mode() == 2;
}

// Waypoint mode's AI modules mode (mode 0): its click and its module colours (waypoint_mode.h, MODE 0's PICK AND CURRENT)
static bool OnWaypointModules()
{
	return OnWaypointScreen() && waypointMode.Mode() == 0;
}

// Waypoint mode's modes 1 to 3: the 3D view draws the boxes and the links in inteng's colours, and only the AI module's modules (waypoint_view.h, W-2 / W-3)
bool WaypointWorldOn()
{
	return OnWaypointScreen() && waypointMode.Mode() >= 1;
}


// inteng's three orthographic views on the track screens are PIVOT EDIT's alone (state 5: FUN_004f3770 turns the split screen off and makes them, 0x4f37aa-0x4f3838; its page has only Move Pivot To Centre and Stop Pivot Edit).
// The other states (2 a track loaded, 3 the end edit, 4 play) use the normal 3D view, where the track is drawn as lines in the world (TrackWorldLines, the avpx hook R_SetEditorWorldLines).
bool ThreeViewsOn()
{
	if (barScreen < host::kIntengScreenCount && (strcmp(host::kIntengScreens[barScreen].table, "0x5e6e98") == 0 || strcmp(host::kIntengScreens[barScreen].name, "Track Editing") == 0))
	{
		return TrackPivotEditing();
	}

	return (barScreen < host::kIntengScreenCount && strcmp(host::kIntengScreens[barScreen].table, "0x5e7618") == 0) || WaypointViewsOn();
}

bool texturesSaved = true;   // what the settings file holds for Textured: the start is textured

// A physical row of the bars: 0 is the first, the others are under it
ui::MenuBar &BarRow(size_t row)
{
	return row == 0 ? menuBar : lowerBar[row - 1];
}

bool ALowerMenuIsOpen()
{
	for (size_t row = 1; row < barRowCount; row++)
	{
		if (lowerBar[row - 1].IsOpen())
		{
			return true;
		}
	}

	return false;
}

bool AMenuIsOpen()
{
	return menuBar.IsOpen() || ALowerMenuIsOpen() || popupBar.IsOpen();
}

static int lastMouseX = 0;
static int lastMouseY = 0;
static int mouseTurn = 0;               // how far the mouse has asked to turn and look since the last frame, in the game's angle units
static int mouseLook = 0;

// THE HARNESS'S QUESTIONS. Hicks's simulated-input harness (AvP-docs\review\sim-input-harness-hicks.md) drives a -picture run with posted
// keys and clicks, and asks three things with three messages of the editor's own (kMsgOwn is where a program's own messages start):
// - kHarnessPicture, with wParam n from 1 to 999: on the next frame drawn, picture-<n>.png (the level's back buffer, as
//   first-picture.png) and screen-<n>.png (the window as Windows shows it, as first-screen.png, with its self-check) beside the program,
//   then one line saying so;
// - kHarnessState: one line of the editor's state after the next frame: the open menu and its lit item, the camera, the View menu's
//   modes, and the view's, the window's and the panels' sizes.
// - kHarnessSelectRow, with wParam a row of the object list from 0: that row's object is selected and the row chosen, as a click on it
//   does (harness_select.h), and on the next frame drawn, one line for each line the field panel draws, then their count; a row the list
//   hasn't got (or an object the selection refuses) is refused, saying so. (Added 2026-11-14 by Melanikus (Dietrich), checkpoint 1.)
// Any program can post a message to a window, so they're input from outside: they're answered only in a -picture run, where nobody
// is at the screen (nobody_watching.h), and otherwise ignored, with nothing saved or printed. An n outside 1 to 999 is refused, saying
// so. Nothing else in the editor changes for them. (Added 2026-11-14 by Melanikus (Dietrich), F3.)
static UINT const kHarnessPicture = kMsgOwn + 1;
static UINT const kHarnessState = kMsgOwn + 2;
static UINT const kHarnessSelectRow = kMsgOwn + 3;
// THE SCENARIO HARNESS'S THREE MORE QUESTIONS (tests/drive_scenario; added 2026-11-15 by Melanikus (Apone), Bishop's order: "a mode's MVP claim needs its scenario passing"). Like the three above they are
// answered only in a -picture run (nobody_watching.h) and ignored otherwise:
// - kHarnessItem, wParam an inteng command number: the item of the bars on the screen (the first bar, then the second) whose command is that one is done as a click on it is (RunAction), and a line says
//   which item it was or that no item has that command;
// - kHarnessSave: Save a copy, the same SaveTheCopy File > Save a copy does (its status words say where the copy went); on Object Placement every placed shape's save
//   first, as its own Save does (SaveEveryPlacedShape; added 2026-12-07: until then a scenario's copy skipped it); on Strategy Data its own Save (StrategySave: the repair
//   pass, every switch's Links, then the copy; added 2026-12-17, OI #159: until then a scenario's copy skipped the first two);
// - kHarnessScenarioState: one line, on the next frame drawn: the screen, the titles of the bars, the open prompt (its kPrompt number, 0 for none) and the status words. Every item and every save asks for it too.
static UINT const kHarnessItem = kMsgOwn + 4;
static UINT const kHarnessSave = kMsgOwn + 5;
static UINT const kHarnessScenarioState = kMsgOwn + 6;
// - kHarnessLocate, wParam a waypoint's number in the active list (Waypoint mode, mode 1), or 0xffff for the current one: one line with where the middle of that waypoint's box is in each of the three
//   views, in the window's own client pixels (a click posted there is a click on the waypoint; a view the waypoint is not in says -1 -1), so a scenario can click on what it made without knowing the fit.
static UINT const kHarnessLocate = kMsgOwn + 7;
// - kHarnessPage (kMsgOwn + 9: 8 is Drake's face-light), wParam a page number of the code-built bars: the bars show that page now (a hidden run takes a picture of each page of Track Editing, which only a
//   command of the track's handlers reaches in inteng and the editor has not all of them); the state line follows
static UINT const kHarnessPage = kMsgOwn + 9;
static void HarnessShowPage(int page);
// - kHarnessFaceLight, wParam a light's number from 1 (Light Sourcing): that light is selected and the camera turns on the spot to face it (the turn only: the camera's place and look stay), so a scenario can switch a light
//   that is in the picture on and off and measure what the picture does. A line "AVP_OpenInteng: face-light: ..." says what was done. Only in a -picture run.
static UINT const kHarnessFaceLight = kMsgOwn + 8;
void HarnessFaceLight(size_t light);
// - kHarnessCamera, wParam 0 to 3 and lParam a whole number: sets the camera's x, y, z (millimetres) or turn (0 to 4095: 0 looks along z, 1024 along x) as the scenario says. Only in a -picture run. A line "AVP_OpenInteng: camera: x y z turn" says where it is.
static UINT const kHarnessCamera = kMsgOwn + 10;
// - kHarnessPickPoly (kMsgOwn + 13: 10 is Drake's camera), wParam a row of the object list from 0, lParam a polygon number of that object's shape (bit 0x40000000: deselect): what a click on that polygon does in Texture Map, by number, so a scenario need not find the polygon on the screen
static UINT const kHarnessPickPoly = kMsgOwn + 13;
void TexturePolygonClicked(OpenLevelFile *open, uint8_t const *target, bool isModule, int32_t moduleIndex, int32_t polygon, bool deselect, bool copyNow);
static void HarnessLocate(int32_t index);
// - kHarnessPickModule, wParam a module's object number (the number the level file gives its object, as the Adjacent Modules screen counts them): that module is picked, as a click on it would (on the Path screen by
//   the game's module number, as that screen's click does; on Module Linking into the screen's own picks, as its plain click, LinkClick). A line "AVP_OpenInteng: pick-module: ..." says what was done. Only in a -picture run.
static UINT const kHarnessPickModule = kMsgOwn + 11;
// - kHarnessPickMarker, wParam an entry point marker's number from 0 (Waypoint, AI modules): that marker is picked, as a click on its cube would (the click's own rule is light_pick.h's, tested there). A line
//   "AVP_OpenInteng: pick-marker: ..." says what was done. Only in a -picture run.
static UINT const kHarnessPickMarker = kMsgOwn + 12;
// - kHarnessReopen (kMsgOwn + 14; 13 is the pick-polygon): the open level opened again from its file, as the shapes search's reopen and All stock maps open it
// (LevelReopen_Open; a failed open is tried once more, as the shapes' reopen does), in a -picture run only: the harness's reopen-level, for the proofs of what a
// level change does to what is open (the placement picker closes on it: Vasquez; the live panes' picture must never outlive its texture: Frost's safety case,
// hole 1). Its answer is one line, "reopen: ...". Added 2026-11-23 by Melanikus (Dietrich)
static UINT const kHarnessReopen = kMsgOwn + 14;
// - kHarnessSkyClock (kMsgOwn + 16; 15 is Set Parent's Pick, kSetParentPicked), wParam a number of eighths: Sky Map's clock at the system's start and that many eighths of its first body's turn on,
//   held (star_proof_view.h StarProof_ClockToEighths), so a scene's bodies stand in the same places every run. Answered with "skyclock: <words>".
//   Added 2026-12-08 for the AvP port: F8 stepped the clock by eighths, and P plays it by real time now. lParam 1: hundredths of a system hour;
//   lParam 2: the sky's drifts held at wParam milliseconds of the machine's clock, or drifting on for a number under 0 (added 2026-12-14)
static UINT const kHarnessSkyClock = kMsgOwn + 16;
// - kHarnessInsetGround (kMsgOwn + 17), wParam 0 or 1: Sky Map's ground inset with its ground off or on (ground_proof_view.h GroundInset_SetGround), as a ship's home will
//   set it. Answered with "insetground: on" or "insetground: off". Added 2026-12-14
static UINT const kHarnessInsetGround = kMsgOwn + 17;
// - kHarnessSkyDistance (kMsgOwn + 18), lParam a whole number of kilometres: Sky Map's orbit camera that far from what it goes round (the scenario's "sky-distance"), so a
//   scene zooms to the same place on a busy machine, which a zoom key held for a time does not. Answered with "sky-distance: <km> km", or "sky-distance: no orbit camera"
static UINT const kHarnessSkyDistance = kMsgOwn + 18;
void HarnessPickModule(int32_t index);
void LinkClick(host::PickReport const &used, bool shift, bool held);
static bool harnessScenarioAsked = false;
static void HarnessRunItem(int32_t command);
int harnessPictureAsked = 0;
// THE PICTURE HELD (Drake 2026-11-23, Bishop 2's card for alpha.6): when a picture was first held for a frame that couldn't save it (0: none held), and how long
// it may be held; well inside the 20 s the harness waits for it (drive_editor.cpp TakePictures)
static ULONGLONG harnessPictureHeldSince = 0;
ULONGLONG const kHarnessPictureMostHeldMs = 8000;
static bool harnessStateAsked = false;
bool harnessPanelAsked = false;

// The menu bar, made from the table of actions for the key layout in use, with the items that can't be used now shown switched off:
// Back faces and Filled polyline until the game can show them (view_toggles.h), and the key layout already in use. Gives back false if
// the bar refuses the menus, which would be a mistake in the editor's own table. (Added 2026-11-14 by Melanikus (Dietrich), F3.)
bool LoadTheMenus()
{
	// the bars' rows, wrapped to the window's width (1008 before the first frame has said): every title is in the window, whatever the width
	if (!EditorBar_MakeRows(barScreen, barWrapWidth > 0 ? barWrapWidth : 1008, PanelPass_MenuWidth, &barRows) || (barRows.menuCount[0] > 0 ? !menuBar.Load(barRows.menus[0], barRows.menuCount[0]) : (menuBar.Load(nullptr, 0), false)))
	{
		return false;
	}

	// the rows under the first; a row the bar refuses is left off, never a reason to close the editor
	barRowCount = 1;

	for (size_t row = 1; row < kEditorBarMostRows; row++)
	{
		if (row < barRows.rowCount && lowerBar[row - 1].Load(barRows.menus[row], barRows.menuCount[row]))
		{
			barRowCount = row + 1;
		}
		else
		{
			lowerBar[row - 1].Load(nullptr, 0);
		}
	}

	// the editor's own items are in whichever row they fell in: every row is told (an item a row does not hold is not found, and nothing happens)
	for (size_t row = 0; row < barRowCount; row++)
	{
		ui::MenuBar &bar = BarRow(row);

		bar.SetEnabled(kActionViewBackFaces, ViewToggles_BackFacesCanBeShown());
		bar.SetEnabled(kActionViewPolyline, ViewToggles_OutlinesCanBeShown());
		bar.SetEnabled(kActionViewFilledPolyline, ViewToggles_OutlinesCanBeShown());
		bar.SetEnabled(kActionViewGouraudLevelOnly, false);   // inteng's Gouraud state 2: not built yet
	}

	return true;
}
// A click on the level's view waits here until the next frame has been drawn, because the game's camera and its list of what's on screen
// are only that frame's right after it's drawn (pick_game.h). The place is in the view's own pixels. (Added 2026-11-14 by Melanikus
// (Frost).)
bool pickAsked = false;
bool pickInBox = false;   // the pick is a click in the 3D view's quarter of the window (the three views): its place is from the quarter's corner
bool pickWithS = false;   // S was held at the press on the Strategy Data screen (inteng's S + click: select by texture)
static bool pickDelete = false;   // the Delete key was held at the press (Module Linking's un-pick, row ML-M-61)
bool pickShift = false;   // Shift was held at the press: the click adds to the selection or takes out (inteng's Shift+LMB)
static bool pickCtrl = false;    // Ctrl was held at the press: Strategy Data's collector adds the clicked object's whole shape group (FUN_00526bf0 0x526e3b, S-79)
int pickX = 0;
int pickY = 0;

// The object list, in the list's column (object_list.h): the open level's objects, with the one selection a pick in the view uses too
// (selection.h). listSawChanges is the selection's count of changes when the list last followed it. At most kListMostRows rows show
// at once, so the rows, the menu bar's titles and the chosen row's band always fit in what one frame of the panels draws
// (kPanelPassMostExtras, panel_pass.h). (Added 2026-11-14 by Melanikus (Dietrich), F3.)
host::ObjectList objectList;
uint32_t listSawChanges = 0;
static const char kListCutWords[] = "This level has more objects than the object list holds, so the list shows only the first of them";
static_assert(host::kObjectIdBytes == host::kSelectionIdBytes, "the list and the selection know an object by the same 8 bytes");

// The level as the editor holds it, for everything it looks up in the level: the object list, the field panel's headers and strategies,
// and later the edits and the save. level_objects.h says why it isn't the game's own copy: the game lets go of that as soon as the level
// is loaded. openLevel, in main, is that hold. When the hold fails the level still shows, but there's no object list and the field panel
// has nothing to read: the status line says why, and so does a -picture run's output. Gives back null when the level is held. These
// are fixed texts of the editor's own, never the level's words. (Added 2026-11-15 by Melanikus (Dietrich).)
const char *NotHeldWords(LevelOpenResult result)
{
	switch (result)
	{
	case LevelOpenResult::Opened:
		return nullptr;
	case LevelOpenResult::NoPath:
		return "No object list: the editor has no usable path to the level's file";
	case LevelOpenResult::CantRead:
		return "No object list: the level's file couldn't be read whole";
	case LevelOpenResult::LoaderRefused:
		return "No object list: the game's loader refuses the level's file";
	case LevelOpenResult::ChangedWhileOpening:
		return "No object list: the level's file changed while it was being read";
	case LevelOpenResult::DoesntPair:
		return "No object list: the level's chunks don't match its file's, one for one";
	case LevelOpenResult::TooManyChunks:
		return "No object list: the level has more chunks than the editor takes";
	}

	return "No object list: the editor couldn't hold the level's file, for a reason it doesn't know";
}

// The object list's chosen row becomes the editor's one selection. The selection refuses an object whose ID is all 0, the game's "no
// name", and then stays as it was.
static void SelectTheChosenObject()
{
	int32_t const row = objectList.Chosen();
	const uint8_t *const id = row >= 0 ? objectList.Id((size_t)row) : nullptr;

	if (id)
	{
		host::Selected picked = {};

		picked.kind = host::SelectedKind::Object;
		memcpy(picked.objectId, id, host::kSelectionIdBytes);
		host::Selection_Set(picked);
	}
}

// The field panel host (field_panel_host.h), at the foot of the list's column (HostFrame_ShareTheColumn). It follows the selection as the
// list does: when the selection changes, the record the field adapters build for it (field_adapters.h) is shown. The host copies a record's
// descriptors but not the words they point to, so shownRecord keeps the record alive while it's shown, and lets go of it only after the
// host has. fieldsSawChanges is the selection's count of changes when the panel last followed it. (Added 2026-11-14 by Melanikus
// (Dietrich), F3.)
host::FieldPanelHost fieldHost;
static host::FieldRecord shownRecord;
static unsigned fieldsGeneration = 0;   // V-30b: the level generation (OpenLevelFile::Generation) the field panel's record, and the chunks it holds, are of
uint32_t fieldsSawChanges = 0;

// What the shown record writes to when a field is changed (S3d): the chunk and its kind, empty when the record has nothing to edit. And whether
// the keyboard is in the field panel: a click on one of its fields puts it there, and Esc or a click elsewhere takes it out. While it is, keys
// go to the panel and not to the camera and the shortcuts. (Added 2026-11-15 by Melanikus (Drake), S3d.)
static host::ShownEdit shownEdit;
bool fieldsHaveKeys = false;
static bool showingLevelSettings = false;   // the panel shows the level's own settings (L), not what's selected

// The folder for copies, <Documents>\AVP_OpenInteng\ (save_copy.h, SaveCopyBase), and the game's folder (set in main): a copy, an export or a screenshot is written in the first,
// never in the second. Empty when Windows gave no usable Documents folder: then nothing is saved, and the status line says why.
char theCopiesFolder[MAX_PATH] = "";
char theGameFolder[MAX_PATH] = "";

// The folder for copies is made when it isn't there yet (the user's Documents\AVP_OpenInteng), and it has to be a plain folder, not a link: the same check as the folder made inside it.
// Gives back nullptr when it can be used, else why not.
// Empty when the folder is there and usable; else why not, naming the folder (Bishop 11-16: a refusal says which path)
std::string MakeTheCopiesFolder()
{
	char checked[MAX_PATH];

	if (!theCopiesFolder[0])
	{
		return "the folder for copies (Documents\\AVP_OpenInteng) isn't known: Windows gave no usable Documents folder";
	}

	if (!CreateDirectoryA(theCopiesFolder, NULL) && GetLastError() != ERROR_ALREADY_EXISTS)
	{
		return std::string("the editor couldn't make ") + theCopiesFolder + " (Windows error " + std::to_string((unsigned long long)GetLastError()) + ")";
	}

	if (char const *const why = SaveFolder_WhyNotUsable(theCopiesFolder, checked, sizeof(checked)))
	{
		return std::string(theCopiesFolder) + ": " + why;
	}

	return std::string();
}

// Shows what's selected in the field panel, or nothing when there's nothing to show. A record the panel's own check refuses is a mistake
// in an adapter: nothing is shown, and the log says which field and why (with the title read through the safe text, as it may hold a
// level's name).
extern double local_scale;   // the level's scale, as the game's loader left it (chunk_load.cpp:63)

bool OnALightScreen();

// Strategy Data draws no field panel for what is current (FUN_00524e90 draws two text lines, nothing else): the panel is let go of, and Edit Strategy opens it on purpose (our stand-in for the strategy's own view)
void LetGoOfTheFieldPanel()
{
	fieldHost.Clear();
	shownRecord = host::FieldRecord();
	shownEdit = host::ShownEdit();
	showingLevelSettings = false;
}

void ShowTheSelected(const host::Selected &selected)
{
	host::FieldRecord next;

	host::SetDisplayLevelScale(local_scale);   // a light's range is shown in metres as inteng shows it, which takes the level's scale

	// The host lets go of the record it shows first, so it never points into one that's gone
	fieldHost.Clear();
	shownRecord = host::FieldRecord();
	shownEdit = host::ShownEdit();

	// The record is built from the bytes the open level holds now, with the fields the model can set open for typing (S3d)
	OpenLevelFile *const open = LevelObjects_OpenForEdit();
	host::LevelStore store(open);

	showingLevelSettings = false;

	// a light selected on a Light Sourcing screen has no panel of fields: inteng DRAWS its numbers as a text block (FUN_004ac430) and changes them with the keys (+ - < >), see LightTextBlock
	if (selected.kind == host::SelectedKind::Light && OnALightScreen())
	{
		return;
	}

	if (!(open ? host::FieldAdapters_Build(selected, &next, &store, &shownEdit) : host::FieldAdapters_Build(selected, &next)))
	{
		return;
	}

	shownRecord = std::move(next);
	fieldsGeneration = LevelObjects_OpenForEdit() ? LevelObjects_OpenForEdit()->Generation() : 0;   // V-30b

	ui::FieldListProblem problem = { 0, ui::FieldListRefusal::None };

	if (!fieldHost.Show(shownRecord.title.c_str(), shownRecord.list.data(), shownRecord.list.size(), shownRecord.values.data(), &problem,
		!shownEdit.parts.empty()))
	{
		shownEdit = host::ShownEdit();
		LogString("field panel: the record \"" + host::PanelPaint_SafeText(shownRecord.title) + "\" was refused: field "
			+ std::to_string(problem.field) + ", reason " + std::to_string((int)problem.why));
		shownRecord = host::FieldRecord();
	}
}

// Does one action of the table (editor_actions.h): it changes the editor only through what it's handed back. Quitting ends the game's
// own waits too, as closing the window does. (Added 2026-11-14 by Melanikus (Dietrich), F3.)
// The panels over the level (L-1): which are open, and where each is this frame. PlanThePanels, below, works them out.
uint32_t openClock = 0;
uint32_t listOpenedAt = 0;     // 0 while the list is closed; otherwise when it opened (openClock), so the later one is the top one
uint32_t fieldsOpenedAt = 0;   // the same, for the field panel
ui::Box hitLower[kEditorBarMostRows - 1] = { { 0, 0, 0, 0 }, { 0, 0, 0, 0 }, { 0, 0, 0, 0 } };   // the gray of each row under the first this frame, for clicks; empty for a row there is not
ui::Box hitBar = { 0, 0, 0, 0 };      // where each panel's gray is this frame, for clicks; empty while it isn't shown
ui::Box hitList = { 0, 0, 0, 0 };
ui::Box hitFields = { 0, 0, 0, 0 };
ui::Box hitStatus = { 0, 0, 0, 0 };

// The prompt (M-1): a line the user types for Find, Move relative or Name object, drawn over the level, which takes every key and every press
// until Enter does it or Esc cancels it. promptFor is one of the kPrompt numbers (editor_actions.h).
int32_t promptFor = kPromptNone;
std::string promptText;
ui::Box hitPrompt = { 0, 0, 0, 0 };
// THE BAR IS HIDDEN until asked for (FUN_004b7c50 0x4b7d12: the menu's per-frame input shows the bar, method +8 FUN_004b7dd0, only while the pointer is at the very top of the screen (y < 3) or the Control key
// (VK 0x11, DAT_00d87a5f) is held; method +8 then keeps it up while the pointer stays inside the bar's height or Control stays down, and a left press in it picks; FUN_004b6a00 draws the bar and is called nowhere else, so nothing
// draws it at any other time). barPointerY is the pointer's y in the panels' pixels from the last mouse message; barVisible is decided each frame (BarDecide).
int32_t barPointerY = -1;
int32_t barPointerX = -1;   // and its x (the Strategy view box's pointer keys, strategy_screen.cpp PointerRowInBox)
bool barVisible = false;
// inteng's menu loop is up: FUN_004b7c50 runs the bar (FUN_004b7dd0) while the bar shows, and the pop-up (+0xc) while it is open, modally, from the mode's command step; what the mode
// draws after that step is not on the screen meanwhile (reassess/dialog-look-drake.md BAR-6, BAR-8)
bool MenuLoopUp()
{
	return barVisible || AMenuIsOpen();
}
// The Hierarchy mode's questions that list their choices are inteng's list dialog (DialogList below, FUN_00475bf0): a click or Return answers with the row's place in the list, Esc cancels

// ---- inteng's DIALOGS (dialogs.h: message, confirm, text, list and the form toolkit; one open at a time, modal). These are thin names for the editor's own code.
std::string adjacentBoo;   // Adjacent Modules: the text inteng draws after a Delete ("BOO!", FUN_0057b1b0 0x404cbc), drawn at (10, 0x50) of the view until the screen is left

bool ADialogIsOpen()
{
	return host::Dialogs_IsOpen();
}

// A window open that holds the 3D view: any but a form whose view stays live (Water Options, dialogs.h Dialogs_ViewLive; added 2026-12-04 for the AvP port)
bool ADialogHoldsTheView()
{
	return host::Dialogs_IsOpen() && !host::Dialogs_ViewLive();
}

void DialogMessage(std::string const &text, std::function<void()> const &then)
{
	host::Dialogs_Message(text, then);
}

void DialogConfirm(std::string const &text, std::function<void(bool)> const &then)
{
	host::Dialogs_Confirm(text, then);
}

// Added 2026-12-08 (Sky Map's HOME, star_home.h): the words a home command leaves on the status line (a copy it owns)
static std::string skyHomeWords;

// STAR SYSTEM EDITING's host (star_edit.h): its words on the status line, and the object list read again after a write (the level was
// swapped in whole: every Chunk * held before is gone)
host::StarEditHost host::StarEditHostNow()
{
	StarEditHost made;

	made.say = [](std::string const &words) { statusWords = words.c_str(); };   // a copy (status_words.h)
	made.levelSwapped = []() { LoadTheObjectListAgain(); };
	return made;
}

// A right click on Sky Map's orbits (star_edit.h): the body under it selected first, as a left click selects it (the ground inset's box first, then the
// orbits: the frame's own pick, editor_main's left click), then the star system's list. The click's place and the view's size as the left click's pick
// makes them (RotationPickPress)
static POINT InThePanels(HWND window, LPARAM lParam);   // below: a press's place in the panels' own pixels

// A place of the mouse in Sky Map's 3D view, as the left click's pick makes it: the view's own pixels (the main box's, when the views are boxed) and
// the view's size
static void SkyMapViewPoint(HWND window, LPARAM lParam, int32_t *x, int32_t *y, int32_t *viewWidth, int32_t *viewHeight)
{
	POINT const at = InThePanels(window, lParam);
	RECT view = { 0, 0, 0, 0 };
	bool const inBox = threeMainBox.width > 0;

	EditorWindow_Inside(hWndMain, &view);
	*x = inBox ? at.x - threeMainBox.x : host::TextScale_ToOwn(MsgX(lParam));
	*y = inBox ? at.y - threeMainBox.y : host::TextScale_ToOwn(MsgY(lParam));
	*viewWidth = inBox ? threeMainBox.width : view.right - view.left;
	*viewHeight = inBox ? threeMainBox.height : view.bottom - view.top;
}

// SKY MAP'S DOUBLE CLICK (added 2026-12-14 (the ask of 2026-12-14: "Single click used to aim home planet sky at the target, I want that back", "Double click selects next element", "the viewport always show your view from the sky regardless from where you double click")): whether the last left press on the
// editor's window was a double click's second, by Windows' own rule: within its double-click time of the one before and inside its double-click box
// round it (a third press starts again). A single click on a body turns the ground view to it; a double click selects it (star_proof_view.h)
static bool skyPressTwice = false;
static bool skyPressHad = false;
static int32_t skyPressX = 0, skyPressY = 0;
static uint32_t skyPressTime = 0;

static void SkyMapPressed(int32_t x, int32_t y, uint32_t time)
{
	uint32_t rule = 0;
	int ruleWidth = 0, ruleHeight = 0;

	EditorWindow_DoubleClickRule(&rule, &ruleWidth, &ruleHeight);

	int32_t const boxX = host::TextScale_ToOwn((int32_t)ruleWidth) / 2;
	int32_t const boxY = host::TextScale_ToOwn((int32_t)ruleHeight) / 2;

	skyPressTwice = skyPressHad && (uint32_t)(time - skyPressTime) <= rule && abs(x - skyPressX) <= boxX && abs(y - skyPressY) <= boxY;
	skyPressHad = !skyPressTwice;
	skyPressX = x;
	skyPressY = y;
	skyPressTime = time;
}

// SKY MAP'S HANDLES (star_proof_view.h StarProof_HandlePress; added 2026-12-12, the Sky Map redesign): a left press on a grip of the selected body's
// orbit, or on a planet or a moon, starts a drag and nothing else picks; the ground inset's box keeps its own clicks
static bool SkyMapHandlePress(HWND window, LPARAM lParam)
{
	int32_t x = 0, y = 0, viewWidth = 0, viewHeight = 0;
	std::string words;

	SkyMapViewPoint(window, lParam, &x, &y, &viewWidth, &viewHeight);

	if (host::GroundInset_LookPress(x, y) || !host::StarProof_HandlePress(x, y, viewWidth, viewHeight, skyPressTwice, &words))
	{
		return false;   // in the inset's box: its click picks as before, and a drag from it turns the inset's view (GroundInset_LookPointer)
	}

	statusWords = words.c_str();   // a copy (status_words.h)
	return true;
}

static bool SkyMapHandleRelease()
{
	std::string words;

	if (!host::StarProof_HandleRelease(&words))
	{
		return false;
	}

	if (!words.empty())
	{
		statusWords = words.c_str();   // a copy (status_words.h); a change kept has said its own words already (StarEdit_Keep)
	}

	return true;
}

// Whether Sky > Set home here would set the home now: true, else false and *words what it says instead. Set home here asks it first, and Sky Map's
// right-click pop-up shows its Set home row off while it is false (added 2026-12-14)
static bool SkyMapHomeCanBeSet(std::string *words)
{
	OpenLevelFile *const open = LevelObjects_OpenForEdit();
	host::StarHome const home = host::StarHome_Get(open);
	int const selected = host::StarProof_Selected();

	if (!home.read)
	{
		*words = "Sky Map: no home to set: " + home.why;
		return false;
	}

	// a ship selected (a click on its icon): the home is that ship (star_home.h StarHome_SetShip)
	if (host::SkyShips_Selected() >= 0)
	{
		return host::StarHome_CheckShip(open, host::SkyShips_Selected(), words);
	}

	if (selected < 0)
	{
		*words = "Sky Map: select a body or a ship first (click one on the orbits), then Sky > Set home here";
		return false;
	}

	return host::StarHome_Check(open, selected, home.latitude, home.longitude, words);
}

// THE SKY MAP POP-UP (asked for on 2026-12-14: "Right click should be a little pop up menu, not a modal box (to add planets, moons, stars) and I want a
// "Set home""). A right click on the orbits selects the body under it, then opens the editor's pop-up (popupBar, as the other screens' right clicks)
// at the click, with the star system's rows (star_edit.h StarEdit_PopupRows), Set home, and Add a shape (sky_ships_view.h). Sky Map has no second menu table of its own
// (editor_bar.cpp), so its room is made here, by hand. A row the rules refuse right now is off: grey, a press on it says why and the pop-up stays.
// Before, the right click opened the same rows as a list in a window of its own
int32_t const kSkyPopupFirst = 0x7d000000;   // a row's action: this + its place (no command has a number near it; kEditorPopupGroupBase is above it)
int const kSkyPopupRows = host::kStarEditRows + 5;   // the star system's rows, then Set home, Add a shape..., Edit a ship... and, on a ship, Set orientation and Line up the rooms
int const kSkyLineUpRows = 6;   // while lining up the rooms (sky_ships_view.h): a quarter turn about up, the right, the nose, the ship sized, the rooms
                                // centred, Done
extern std::string shapeFolderSetting;              // [Editor] ShapeFolder= (below)
static std::string skyPopupNames[kSkyPopupRows];   // the rows' words, which the pop-up's items point at while it is open
static std::string skyPopupWhyOff[kSkyPopupRows];  // what a press on an off row says

static void SkyMapSetHomeHere();
// Sky Map's ground view is the game's own sky, lit whichever lighting look is picked: the words say so when the level is set unlit, so that
// is not taken to mean the ground view too
static char const *SkyMapLitWords(char const *words, host::LitLook look)
{
	return (host::SkyMapScreen_Is(barScreen) && look == host::LitLook::AsBefore) ? "Lighting: as before (unlit), Strategy Data > Normal is drawn as before; the ground view stays lit" : words;
}

static void OpenSkyMapPopup()
{
	std::vector<host::StarEditRow> rows = host::StarEdit_PopupRows();
	std::string const shipName = host::SkyShips_SelectedName();

	// LINING UP THE ROOMS: the pop-up is the mode's own rows
	if (host::SkyShips_LiningUp())
	{
		static char const *const kLineUpWords[kSkyLineUpRows] = { "Turn the rooms about up (90)", "Turn the rooms about the right (90)",
			"Turn the rooms about the nose (90)", "Size the ship to fit the rooms", "Centre the rooms in the hull", "Done lining up" };

		rows.clear();

		for (char const *words : kLineUpWords)
		{
			host::StarEditRow row;
			row.words = words;
			row.on = true;
			rows.push_back(row);
		}
	}

	// a ship is selected (sky_ships_view.h): the Edit and Remove rows are the ship's
	if (!shipName.empty() && rows.size() == (size_t)host::kStarEditRows)
	{
		rows[3].words = "Edit " + shipName;
		rows[3].on = true;
		rows[3].whyOff.clear();
		rows[4].words = "Remove " + shipName;
		rows[4].on = true;
		rows[4].whyOff.clear();
	}

	host::StarEditRow home;

	home.words = "Set home";
	home.on = SkyMapHomeCanBeSet(&home.whyOff);

	if (home.on)
	{
		home.whyOff.clear();
	}

	rows.push_back(home);

	host::StarEditRow shape;

	shape.words = "Add a shape...";
	shape.on = host::SkyShips_CanAdd(&shape.whyOff);

	if (shape.on)
	{
		shape.whyOff.clear();
	}

	rows.push_back(shape);

	host::StarEditRow shipRow;

	shipRow.words = "Edit a ship...";
	shipRow.on = host::SkyShips_CanEdit(&shipRow.whyOff);

	if (shipRow.on)
	{
		shipRow.whyOff.clear();
	}

	rows.push_back(shipRow);

	// a ship selected: its three rings, on ask (sky_ships_view.h), and lining the level's rooms up with it, on when it is the home
	if (!shipName.empty())
	{
		host::StarEditRow turn;

		turn.words = "Set orientation";
		turn.on = true;
		rows.push_back(turn);

		host::StarEditRow lineUp;

		lineUp.words = "Line up the rooms";
		lineUp.on = host::SkyShips_CanLineUp(&lineUp.whyOff);

		if (lineUp.on)
		{
			lineUp.whyOff.clear();
		}

		rows.push_back(lineUp);
	}

	if (host::SkyShips_LiningUp())
	{
		rows.resize(kSkyLineUpRows);   // (the mode's rows were made above; the orbits' rows after them are not shown)
	}
	else if ((int)rows.size() != kSkyPopupRows && (int)rows.size() != kSkyPopupRows - 2)
	{
		return;
	}

	int const shown = (int)rows.size();

	for (int i = 0; i < shown; i++)
	{
		skyPopupNames[i] = rows[(size_t)i].words;
		skyPopupWhyOff[i] = rows[(size_t)i].whyOff;
		popupRoom.items[i] = ui::MenuItem();
		popupRoom.items[i].name = skyPopupNames[i].c_str();
		popupRoom.items[i].action = kSkyPopupFirst + i;
	}

	popupRoom.menus[0] = ui::Menu{ "Sky Map", popupRoom.items, (size_t)shown };
	popupRoom.menuCount = 1;

	if (!popupBar.Load(popupRoom.menus, popupRoom.menuCount))
	{
		statusWords = "Sky Map: the right-click menu couldn't be made";
		return;
	}

	for (int i = 0; i < shown; i++)
	{
		popupBar.SetEnabled(kSkyPopupFirst + i, rows[(size_t)i].on);
	}

	popupAt = rightPressedAt;
	popupCascadeChosen = -1;   // a new pop-up: no sub-menu chosen yet
	popupBar.Handle(ui::KeyEvent(ui::Key::Menu));
	memset(keyDown, 0, sizeof(keyDown));
}

// A pick in the pop-up that is Sky Map's (true): the row's place done; else false, for the screen's own pop-up
static bool SkyMapPopupPicked(int32_t action)
{
	if (action < kSkyPopupFirst || action >= kSkyPopupFirst + kSkyPopupRows)
	{
		return false;
	}

	int const place = action - kSkyPopupFirst;

	if (host::SkyShips_LiningUp())
	{
		if (place < 3)
		{
			host::SkyShips_LineUpTurn(place, host::StarEditHostNow());
		}
		else if (place == 3)
		{
			host::SkyShips_LineUpFit(host::StarEditHostNow());
		}
		else if (place == 4)
		{
			host::SkyShips_LineUpCentre(host::StarEditHostNow());
		}
		else
		{
			std::string words;
			host::SkyShips_LineUpEnd(&words);
			statusWords = words.c_str();   // a copy (status_words.h)
		}
	}
	else if (place == 3 && host::SkyShips_Selected() >= 0)
	{
		host::SkyShips_EditSelected(host::StarEditHostNow());
	}
	else if (place == 4 && host::SkyShips_Selected() >= 0)
	{
		host::SkyShips_RemoveSelected(host::StarEditHostNow());
	}
	else if (place < host::kStarEditRows)
	{
		host::StarEdit_PopupPick(host::StarEditHostNow(), place);
	}
	else if (place == host::kStarEditRows)
	{
		SkyMapSetHomeHere();
	}
	else if (place == host::kStarEditRows + 1)
	{
		host::SkyShips_Add(shapeFolderSetting, theGameFolder, host::StarEditHostNow());
	}
	else if (place == host::kStarEditRows + 3)
	{
		host::SkyShips_ShowRings(true);
		statusWords = "Sky Map: drag a ring to turn the ship; Esc or a click elsewhere puts them away";
	}
	else if (place == host::kStarEditRows + 4)
	{
		std::string words;
		host::SkyShips_LineUpStart(&words);
		statusWords = words.c_str();   // a copy (status_words.h)
	}
	else
	{
		host::SkyShips_Edit(host::StarEditHostNow());
	}

	return true;
}

// A press on a pop-up row that's off (MenuBar::Refused): Sky Map's says why, in the words its pick would have said; any other says it's off
static void PopupRowRefused(int32_t action)
{
	if (action >= kSkyPopupFirst && action < kSkyPopupFirst + kSkyPopupRows)
	{
		statusWords = skyPopupWhyOff[action - kSkyPopupFirst].c_str();
		return;
	}

	statusWords = "That item is off at the moment";
}

static void SkyMapRightClick(HWND window, LPARAM lParam)
{
	POINT const at = InThePanels(window, lParam);
	RECT view = { 0, 0, 0, 0 };
	bool const inBox = threeMainBox.width > 0;
	int32_t x = host::TextScale_ToOwn(MsgX(lParam)), y = host::TextScale_ToOwn(MsgY(lParam));

	EditorWindow_Inside(hWndMain, &view);

	if (inBox)
	{
		x = at.x - threeMainBox.x;
		y = at.y - threeMainBox.y;
	}

	int32_t const viewWidth = inBox ? threeMainBox.width : view.right - view.left, viewHeight = inBox ? threeMainBox.height : view.bottom - view.top;
	std::string bodyWords;

	if (host::SkyShips_LiningUp())
	{
		OpenSkyMapPopup();   // lining up the rooms: nothing to select, the mode's rows
		return;
	}

	if (host::GroundInset_Holds(x, y))
	{
		bodyWords = host::GroundInset_Click(x, y, viewWidth, viewHeight);
	}
	else
	{
		host::StarProof_ClickBody(x, y, viewWidth, viewHeight, true, &bodyWords);   // the right button's click selects the body the pop-up is about
	}

	statusWords = bodyWords.c_str();   // a copy (status_words.h)
	OpenSkyMapPopup();
}

// SET PARENT (AvPx) (avpx_parents.h; asked for on 2026-12-08: "right click it, 'Set Parent (AvPx)'"). In Object Placement, with a placed object or a placed sound
// selected (a left click selects it), a right click that didn't drag, wherever it lands, opens the screen's own pop-up, and the pop-up's last rows are Set Parent
// (AvPx)..., Clear Parent (AvPx) when it follows one, and Shape Mode (MakeTheScreensPopup). Set Parent's list: every track object of the level (the ones that carry riders
// marked * and so listed first), and Pick, which takes the object of the next left click in the 3D view (the right button gives it up). The link is written
// from a message of the editor's own (kSetParentPicked), never in the middle of the frame's pick: the write puts the level together again. Every refusal
// is said on the status line, and nothing changes then. A PLACED SOUND takes a parent the same way: selected by a left click, then the pop-up's row
// (avpx_parents.h: named in its link by its name alone; no sound file, or a name another sound has, refused).
static int32_t const kSetParentNear = 32;                   // pixels: Pick's left click this near an object's centre on the screen is a click on it
static UINT const kSetParentPicked = kMsgOwn + 15;           // Pick's object taken: the link is made when the window reads this
bool setParentPicking = false;                              // Pick: the next left click in Object Placement takes the parent (editor_shared.h)
static uint8_t setParentChild[8] = {};                      // the child the list or the pick is for
static uint8_t setParentPickedId[8] = {};                   // the parent Pick took, for kSetParentPicked
// A PLACED SOUND as the child (a special object, made current by the pick, not an object of the selection): its number among the level's sounds, and its
// name, to be sure at the write that the sound of that number is still the same one
static bool setParentChildIsASound = false;
static size_t setParentSoundNumber = 0;
static std::string setParentSoundName;
void LoadTheObjectListAgain();                              // below

static bool OnObjectPlacement()
{
	return barScreen < host::kIntengScreenCount && strcmp(host::kIntengScreens[barScreen].name, "Object Placement") == 0;
}

// The link made, then the object list loaded again when the level was put together again (every Chunk * of the old one is gone)
static void SetParentTo(uint8_t const *parentId)
{
	OpenLevelFile *const open = LevelObjects_OpenForEdit();
	std::string words = "Set Parent (AvPx): no level is open";
	unsigned const generation = open ? open->Generation() : 0;
	bool written = false;

	if (open && setParentChildIsASound)
	{
		// the sound of that number, still the one chosen (the level may have changed since the list opened)
		host::ParentSound sound;

		if (!host::Parents_SoundOf(open, setParentSoundNumber, &sound) || sound.name != setParentSoundName)
		{
			words = "Set Parent (AvPx): the placed sound '" + setParentSoundName + "' isn't where it was; select it and right-click it again";
		}
		else
		{
			written = host::Parents_SetSound(open, setParentSoundNumber, parentId, &words);
		}
	}
	else if (open)
	{
		written = host::Parents_Set(open, setParentChild, parentId, &words);
	}

	if (open && open->Generation() != generation)
	{
		LoadTheObjectListAgain();
	}

	statusWords = words.c_str();   // a copy (status_words.h)
	LogString(std::string(written ? "set parent: " : "set parent refused: ") + words);
}

// The current special object when it is a placed sound (Object Placement's pick makes a special object current, not the selection): true, with it.
// SetParentChoose and ClearParentNow ask this BEFORE the object selection, which is safe only because their one way in is the pop-up's rows, which are shown by the
// same question (CurrentCanHaveAParent), and because the left click's PlacementClickUse makes exactly one thing current (a placed object clears specialMode.haveCurrent,
// a special one the selection). A second way in (a bar item, a key) must hand them the child instead, or a stale special object would win over a fresh object selection.
static bool CurrentPlacedSound(OpenLevelFile *open, host::ParentSound *sound)
{
	return open && specialMode.haveCurrent && specialMode.kind == host::SpecialKind::Sound && host::Parents_SoundOf(open, specialMode.number, sound);
}

// The name of the placed object or placed sound that is current on Object Placement, "" when none (the state line's selectedname: a scene says which one a click took, as the
// title of the list a right click near an object used to open said it)
static std::string CurrentPlacedName()
{
	OpenLevelFile *const open = LevelObjects_OpenForEdit();
	host::ParentSound sound;
	host::RideObject named;

	if (!open || !OnObjectPlacement())
	{
		return std::string();
	}

	if (CurrentPlacedSound(open, &sound))
	{
		return sound.name;
	}

	host::Selected const now = host::Selection_Get();

	return now.kind == host::SelectedKind::Object && host::RideObject_Of(open, now.objectId, &named) ? named.name : std::string();
}

// Set Parent (AvPx)...: the current object must be one that can follow; then the list of the level's track objects, and Pick
static void SetParentChoose()
{
	OpenLevelFile *const open = LevelObjects_OpenForEdit();
	host::Selected const now = host::Selection_Get();
	std::string kindWords;
	host::ParentSound sound;

	if (CurrentPlacedSound(open, &sound))
	{
		// A PLACED SOUND: the game's ways with one said before the list opens (no sound file, a name another sound has)
		if (!host::Parents_SoundCanFollow(sound, &kindWords))
		{
			statusWords = kindWords.c_str();   // a copy (status_words.h)
			return;
		}

		setParentChildIsASound = true;
		setParentSoundNumber = specialMode.number;
		setParentSoundName = sound.name;
	}
	else
	{
		if (open && now.kind == host::SelectedKind::Light)
		{
			statusWords = "Set Parent (AvPx): a light of the level's light set can't take a parent (it is lit into its module); a placed light can";
			return;
		}

		if (!open || now.kind != host::SelectedKind::Object)
		{
			statusWords = "Set Parent (AvPx): select a placed object first";
			return;
		}

		memcpy(setParentChild, now.objectId, sizeof(setParentChild));
		setParentChildIsASound = false;

		if (host::Parents_ChildKind(open, setParentChild, &kindWords) != host::ParentChildKind::Follows)
		{
			host::RideObject named;
			std::string const words = "Set Parent (AvPx): " + (host::RideObject_Of(open, setParentChild, &named) ? "'" + named.name + "'" : std::string("the selected object")) +
				": " + kindWords;

			statusWords = words.c_str();
			return;
		}
	}

	// the rows (the list shows them sorted, by their bytes: "(" before "*" before any name; the answer is a row's place here)
	std::vector<host::ParentTrackObject> const tracks = host::Parents_TrackObjects(open);
	std::vector<std::string> rows = { "(Pick it in the 3D view)" };

	for (host::ParentTrackObject const &one : tracks)
	{
		rows.push_back(std::string(one.carries ? "* " : "") + one.name + " #" + std::to_string(one.index) + (one.carries ? ", carries riders" : "") +
			(one.hasTrack ? "" : ", no track yet"));
	}

	host::Dialogs_List("Set Parent (AvPx): the track object to follow", rows, [tracks](int32_t place)
	{
		if (place == 0)
		{
			setParentPicking = true;
			statusWords = "Set Parent (AvPx): click the track object to follow (right button or Esc: cancel)";
		}
		else if (place > 0 && (size_t)place <= tracks.size())
		{
			SetParentTo(tracks[(size_t)place - 1].id);
		}
	});
}

// Clear Parent (AvPx): the current object's link taken out (it stays where it was placed), then the object list loaded again when the level was put
// together again
static void ClearParentNow()
{
	OpenLevelFile *const open = LevelObjects_OpenForEdit();
	host::Selected const now = host::Selection_Get();
	std::string words = "Clear Parent (AvPx): select a placed object first";
	unsigned const generation = open ? open->Generation() : 0;
	host::ParentSound sound;
	bool const written = CurrentPlacedSound(open, &sound) ? host::Parents_ClearSound(open, sound.name, &words) :
		open && now.kind == host::SelectedKind::Object && host::Parents_Clear(open, now.objectId, &words);

	if (open && open->Generation() != generation)
	{
		LoadTheObjectListAgain();
	}

	statusWords = words.c_str();   // a copy (status_words.h)
	LogString(std::string(written ? "clear parent: " : "clear parent refused: ") + words);
}

// SET PARENT'S STORAGE CUBE, THE OPEN SIDE (avpx_cage.h; added 2026-12-08). A file the editor wrote parks every object that follows a track
// object in one cage module far from the level (AVPXCAGE). As the level opens, before anything holds its chunks, each caged object is put back where the
// game puts it as the level starts (its parent's pose at its track's start, by the game's own track code, plus its stored place: Cage_Take), and that level
// is the level as opened (OpenLevelFile::TakeAtOpen: not a change, the file untouched). So the editor shows, edits and clears each one where it really is.
// The cage module itself is never in the object list (TheObjectsShown); Object Placement's click and Find take placed objects only, never a module.

// A track object's pose at its track's start, from its OBJTRAK2's body, by the game's own track code (a CagePoseFn)
static bool CagePoseOfTrack(uint8_t const *track, size_t bytes, int32_t place[3], int32_t matrix[9])
{
	host::TrackData parsed;

	return host::TrackData_Parse(track, bytes, &parsed) && host::TrackPlay_PoseAtStart(parsed, place, matrix);
}

// The caged objects taken out of the cage in the level just opened (above): true when the level was made again; the log says what was done, or why not
static bool TakeTheCageAtOpen(OpenLevelFile *open)
{
	std::vector<char> image, taken;
	std::string why;

	if (!open || !open->BuildLevel(image))
	{
		return false;
	}

	host::CageResult const result = host::Cage_Take(image, CagePoseOfTrack, &taken, &why);

	// a child Cage_Take couldn't put back stays in the cage, with the reason in why, whatever became of the others: said in the log
	if (result != host::CageResult::Refused && !why.empty())
	{
		LogString("cage at open: one stays in the cage: " + why);
	}

	if (result == host::CageResult::Unchanged)
	{
		return false;
	}

	if (result == host::CageResult::Refused)
	{
		LogString("cage at open: left as the file has it: " + why);
		return false;
	}

	LevelOpenResult const made = open->TakeAtOpen(taken);

	LogString(made == LevelOpenResult::Opened ? std::string("cage at open: its objects put back where the game puts them") :
		std::string("cage at open: the level made without the cage was refused by the game's loader; the level is as the file has it"));
	return made == LevelOpenResult::Opened;
}

// The object list's rows: every object the level reads, but the storage cube's cage module (a level's own module, the editor's to keep, never the map maker's)
static void TheObjectsShown(std::vector<host::LevelObject> *rows)
{
	size_t kept = 0;

	for (size_t i = 0; i < rows->size(); i++)
	{
		if (!((*rows)[i].name && strcmp((*rows)[i].name, host::kCageName) == 0))
		{
			(*rows)[kept++] = (*rows)[i];
		}
	}

	rows->resize(kept);
}

// SET PARENT (AvPx) AND CLEAR PARENT (AvPx) IN THE RIGHT-CLICK POP-UP (OI #170; asked for on 2026-12-17: "remove the 'have to click center of object near gizmo' right click to
// putting it in the right click menu (when object is selected show the avpx option with the 'create' menus"). With a placed object or a placed sound selected on Object Placement, the
// screen's own pop-up (the one with the Quick-create Lists) ends with Set Parent (AvPx)..., and with Clear Parent (AvPx) too when the one selected follows a parent now. A right click
// anywhere opens it: the click need not be near the object, and a click on the object opens the same pop-up (the list a right click near an object used to open, with only Set Parent
// and Quick-create Lists, is gone: asked for on 2026-12-17 in the words above, and again on 2026-12-20: "remove that damn 'if clicked in the middle set parent' we have menu
// entry"). The rows do what they do (SetParentChoose, ClearParentNow), the AvPx-only notice first (#161). They are added at the END, so no row of the pop-up changes its place.
static int32_t const kPopupSetParent = 0x7c000001;     // above every command of the editor's table, below Sky Map's pop-up rows (kSkyPopupFirst, 0x7d000000) and the groups (kEditorPopupGroupBase)
static int32_t const kPopupClearParent = 0x7c000002;
static int32_t const kPopupShapeMode = 0x7c000003;    // Shape Mode: the pop-up's row for the selected placed object's shape (shape_mode.h)
static std::string shapeModeWords;                    // the status line's words for Shape Mode, kept here so the line never points into a temporary

// True when the current one is a placed object or a placed sound on Object Placement, and *hasParent says whether it follows a parent now
static bool CurrentCanHaveAParent(bool *hasParent)
{
	*hasParent = false;

	if (!OnObjectPlacement())
	{
		return false;
	}

	OpenLevelFile *const open = LevelObjects_OpenForEdit();

	if (!open)
	{
		return false;
	}

	std::string parentName;
	host::ParentSound sound;

	if (CurrentPlacedSound(open, &sound))
	{
		*hasParent = host::Parents_ParentOfSound(open, sound.name, &parentName);
		return true;
	}

	host::Selected const now = host::Selection_Get();

	if (now.kind != host::SelectedKind::Object)
	{
		return false;
	}

	*hasParent = host::Parents_ParentOf(open, now.objectId, &parentName);
	return true;
}

// True when the current one is a placed object (not a sound) on Object Placement: the pop-up's Shape Mode row is for it (shape_mode.h)
static bool CurrentHasAShape()
{
	if (!OnObjectPlacement() || host::ShapeModeScreen_Number() >= host::kIntengScreenCount)
	{
		return false;
	}

	OpenLevelFile *const open = LevelObjects_OpenForEdit();
	host::ParentSound sound;

	if (!open || CurrentPlacedSound(open, &sound))
	{
		return false;
	}

	return host::Selection_Get().kind == host::SelectedKind::Object;
}

// The pop-up's Shape Mode: the selected placed object's shape taken and the Shape Mode screen shown; its Exit goes back to Object Placement. Nothing is written
static void EnterShapeModeFromPlacement()
{
	OpenLevelFile *const open = LevelObjects_OpenForEdit();
	host::Selected const now = host::Selection_Get();
	size_t const screen = host::ShapeModeScreen_Number();

	if (!open || !open->Level() || now.kind != host::SelectedKind::Object || screen >= host::kIntengScreenCount)
	{
		statusWords = "Shape Mode: select a placed object first";
		return;
	}

	std::string words;

	if (!host::ShapeMode_Take(open->Level(), open, now.objectId, &words))
	{
		shapeModeWords = words;
		statusWords = shapeModeWords.c_str();
		return;
	}

	host::ShapeMode_SetFromPlacement(true);
	ShowTheScreen(screen);
	shapeModeWords = host::ShapeMode_Words();
	statusWords = shapeModeWords.c_str();
}

// The screen's own pop-up made in popupRoom, with Set Parent (AvPx)... and Clear Parent (AvPx) at its end when they apply (nothing is added when no placed object or sound is current,
// or when the pop-up has no room for them). False when the screen has no pop-up
static bool MakeTheScreensPopup()
{
	if (!EditorBar_MakePopup(barScreen, &popupRoom))
	{
		return false;
	}

	bool hasParent = false;
	bool const canHaveAParent = host::AvPx_Shown() && CurrentCanHaveAParent(&hasParent);   // AvPx=0 (avpx_switch.h): no Set Parent row; Shape Mode stays (stock game too)
	bool const shapeRow = CurrentHasAShape();

	if ((!canHaveAParent && !shapeRow) || popupRoom.menuCount != 1 || popupRoom.menus[0].items != popupRoom.items)
	{
		return true;
	}

	size_t used = popupRoom.menus[0].count;
	size_t const wanted = (canHaveAParent ? (hasParent ? 2u : 1u) : 0u) + (shapeRow ? 1u : 0u);

	if (used + wanted > ui::kMenuMostItems || used + wanted > kEditorBarMostItems)
	{
		return true;
	}

	ui::MenuItem const setParent = { "Set Parent (AvPx)...", nullptr, kPopupSetParent, nullptr, -1 };
	ui::MenuItem const clearParent = { "Clear Parent (AvPx)", nullptr, kPopupClearParent, nullptr, -1 };

	ui::MenuItem const shapeMode = { "Shape Mode", nullptr, kPopupShapeMode, nullptr, -1 };

	if (canHaveAParent)
	{
		popupRoom.items[used++] = setParent;

		if (hasParent)
		{
			popupRoom.items[used++] = clearParent;
		}
	}

	if (shapeRow)
	{
		popupRoom.items[used++] = shapeMode;
	}

	popupRoom.menus[0].count = used;
	return true;
}

// The screen's own pop-up at the right press's place, as a right click that didn't drag opens it (EditorWindowProc, kMsgRightUp)
static void OpenTheScreensPopup()
{
	if (MakeTheScreensPopup() && popupBar.Load(popupRoom.menus, popupRoom.menuCount))
	{
		popupAt = rightPressedAt;
		popupCascadeChosen = -1;   // a new pop-up: no sub-menu chosen yet
		popupBar.Handle(ui::KeyEvent(ui::Key::Menu));
		memset(keyDown, 0, sizeof(keyDown));
	}
}

// Sky > Set home here: the body selected on the orbits (the one the ground inset follows) becomes the body the map stands on, where on it as it was.
// The game's own reader says no to a star or a body that doesn't spin, in its own words. Sky Map's right-click pop-up's Set home does it too
static void SkyMapSetHomeHere()
{
	OpenLevelFile *const open = LevelObjects_OpenForEdit();
	host::StarHome const home = host::StarHome_Get(open);
	int const selected = host::StarProof_Selected();
	// for Ctrl+Z (star_edit.h): the records as they are, the star system's and the ships' home marks both
	std::vector<host::AvpxRecord> const records = host::StarEdit_Records();

	// A SHIP SELECTED: it becomes the home, the map stands on it with no ground (star_home.h StarHome_SetShip)
	if (host::SkyShips_Selected() >= 0)
	{
		if (SkyMapHomeCanBeSet(&skyHomeWords) && host::StarHome_SetShip(open, host::SkyShips_Selected(), &skyHomeWords))
		{
			LoadTheObjectListAgain();   // the level was swapped in whole
			host::GroundInset_AimAgain();   // the ground view looks again from the ship, at its sun
			host::StarEdit_RecordsChanged(records);
			skyHomeWords += "; the ground view looks from the ship, with no ground";
		}

		statusWords = skyHomeWords.c_str();
		return;
	}

	// refused: skyHomeWords says why (no home to set, no body selected, or the game would refuse it)
	if (SkyMapHomeCanBeSet(&skyHomeWords) && host::StarHome_Set(open, selected, home.latitude, home.longitude, &skyHomeWords))
	{
		LoadTheObjectListAgain();   // the level was swapped in whole: every Chunk * held before is gone (as the sun window's write)
		host::GroundInset_AimAgain();   // the ground view turns to the sun from the new home (the body selected is the home now: not on its own sky)
		host::StarEdit_RecordsChanged(records);   // Ctrl+Z takes it back, a ship's home mark it took off too
		skyHomeWords += "; the ground view looks from there, at its sun";
	}

	statusWords = skyHomeWords.c_str();
}

// Sky > Start the level's clock here (added 2026-12-12, asked that day: "We want to be able to set the start time of the system... obviously"): the
// level's star system starts its clock where Sky Map's clock reads now, in the level held (star_home.h StarClock_SetStart), saved with Mode > Exit,
// then Yes, or the hub's File > Save
static void SkyMapStartTheClockHere()
{
	int64_t hundredths = 0;
	host::StarEditBefore const before = host::StarEdit_Before();   // for Ctrl+Z (star_edit.h)

	if (!host::StarProof_ClockHundredths(&hundredths))
	{
		skyHomeWords = "Sky Map: no clock to start from: the level has no star system the game reads (a draft is not in the level yet)";
	}
	else if (host::StarClock_SetStart(LevelObjects_OpenForEdit(), hundredths, &skyHomeWords))
	{
		LoadTheObjectListAgain();   // the level was swapped in whole (as the home's write)
		host::StarEdit_Changed(before);   // Ctrl+Z takes it back
	}

	statusWords = skyHomeWords.c_str();
}

// Sky > Pace of the system... (added 2026-12-14): the whole system's pace, as times real time, asked and written (star_home.h StarPace_Set), with no
// body selected. typedAgain: what was typed, when it is asked again after a refusal
static void SkyMapPace(std::string const &typedAgain)
{
	int pace = 0;

	if (!host::StarPace_Get(LevelObjects_OpenForEdit(), &pace, &skyHomeWords))
	{
		statusWords = skyHomeWords.c_str();
		return;
	}

	host::DialogField field;

	field.text = typedAgain.empty() ? host::StarPace_Shown(pace) : typedAgain;
	field.label = "times real time (now " + host::StarPace_Words(pace) + "): 1 is real time, 60 a system hour a real minute";

	host::Dialogs_Text("Sky Map: the system's pace", { field }, [pace](int32_t answer, std::vector<std::string> const &texts)
	{
		if (answer != host::kDialogOk || texts.size() != 1)
		{
			skyHomeWords = "Sky Map: the system's pace: nothing changed (" + host::StarPace_Words(pace) + ")";   // what it is, read from the record
			statusWords = skyHomeWords.c_str();
			return;
		}

		int asked = pace;

		// as it was shown: the record's own pace kept exactly (an old record's is never rewritten by rounding)
		if (texts[0] == host::StarPace_Shown(pace))
		{
			skyHomeWords = "Sky Map: the system's pace: nothing changed (" + host::StarPace_Words(pace) + ")";
			statusWords = skyHomeWords.c_str();
			return;
		}

		if (!host::StarPace_Read(texts[0], &asked))
		{
			skyHomeWords = "Sky Map: the system's pace: times real time, 1 (real time) to 360000, a number with at most 2 decimals (60, 2.5)";
			statusWords = skyHomeWords.c_str();
			SkyMapPace(texts[0]);
			return;
		}

		host::StarEditBefore const before = host::StarEdit_Before();   // for Ctrl+Z (star_edit.h)

		if (host::StarPace_Set(LevelObjects_OpenForEdit(), asked, &skyHomeWords))
		{
			LoadTheObjectListAgain();   // the level was swapped in whole (as the clock's start)
			host::StarEdit_Changed(before);   // Ctrl+Z takes it back
		}

		statusWords = skyHomeWords.c_str();
	});
}

// Sky > Where on home...: the latitude and longitude on the home, in degrees, asked and written; typedAgain: what was typed, when it is asked again
static void SkyMapWhereOnHome(std::vector<std::string> const &typedAgain)
{
	host::StarHome const home = host::StarHome_Get(LevelObjects_OpenForEdit());

	if (!home.read)
	{
		skyHomeWords = "Sky Map: no home: " + home.why;
		statusWords = skyHomeWords.c_str();
		return;
	}

	bool const again = typedAgain.size() == 2;
	host::DialogField latitude, longitude;

	latitude.text = again ? typedAgain[0] : host::StarHome_DegreesWords(home.latitude);
	latitude.label = "latitude, degrees (-90 south pole to 90 north pole)";
	longitude.text = again ? typedAgain[1] : host::StarHome_DegreesWords(home.longitude);
	longitude.label = "longitude, degrees (0 to 359.99)";

	host::Dialogs_Text("Sky Map: where on home (" + host::PanelPaint_SafeText(home.standsOnName) + ") the map stands", { latitude, longitude },
		[](int32_t answer, std::vector<std::string> const &texts)
	{
		if (answer != host::kDialogOk || texts.size() != 2)
		{
			skyHomeWords = "Sky Map: where on home: nothing changed";
			statusWords = skyHomeWords.c_str();
			return;
		}

		int32_t latitudeAsked = 0, longitudeAsked = 0;

		if (!host::StarHome_ReadDegrees(texts[0], &latitudeAsked) || !host::StarHome_ReadDegrees(texts[1], &longitudeAsked))
		{
			skyHomeWords = "Sky Map: where on home: " + host::PanelPaint_SafeText(texts[0]) + ", " + host::PanelPaint_SafeText(texts[1]) +
				": degrees are a number with at most 2 decimals (12.5, -30, 359.99)";
			statusWords = skyHomeWords.c_str();
			SkyMapWhereOnHome(texts);
			return;
		}

		OpenLevelFile *const open = LevelObjects_OpenForEdit();
		host::StarHome const now = host::StarHome_Get(open);
		std::vector<host::AvpxRecord> const records = host::StarEdit_Records();   // for Ctrl+Z (star_edit.h): a ship's home mark it takes off too

		if (!now.read)
		{
			skyHomeWords = "Sky Map: no home: " + now.why;
		}
		else if (host::StarHome_Set(open, now.standsOn, latitudeAsked, longitudeAsked, &skyHomeWords))
		{
			LoadTheObjectListAgain();   // the level was swapped in whole
			host::StarEdit_RecordsChanged(records);   // Ctrl+Z takes it back
		}

		statusWords = skyHomeWords.c_str();
	});
}

void DialogText(std::string const &text, std::vector<host::DialogField> const &fields, std::function<void(int32_t, std::vector<std::string> const &)> const &then)
{
	host::Dialogs_Text(text, fields, then);
}

void DialogList(std::string const &title, std::vector<std::string> const &rows, std::function<void(int32_t)> const &then, std::function<void(int32_t)> const &onRight)
{
	host::Dialogs_List(title, rows, then, onRight);
}

static void DialogPress(int32_t x, int32_t y)
{
	host::Dialogs_Press(x, y);
}

static void DialogKey(UINT message, WPARAM key)
{
	host::Dialogs_Key(message == kMsgChar, (uint32_t)key);
}

bool editorHiddenRun = false;           // a -picture run: nobody is at the screen, so nothing is played aloud
FlyCamera *theCamera = nullptr;          // the editor's camera: Find moves it (S8, M-1) and the edits that put something at the view's place use it (S5). Set in main once the level is open, and null again before it goes.
OpenLevelFile *editedLevel = nullptr;    // the level as the editor holds it, which Move and Name change
const char *textPanelText = nullptr;      // a help text of inteng's, shown over the level until a key or a press (Keys - Mode)
const char *textPanelNext = nullptr;      // the help text that follows it (Light Sourcing's Help shows two texts in a row), or null
static char answerWords[240] = "";              // the status line's words for what the last prompt did

void OpenAPrompt(int32_t kind);
bool onHierarchy = false;                // the Hierarchy screen is the one shown (hierarchy_mode.h)
OpenLevelFile hierarchyModelFile;         // the model file (avp_huds\<name>.rif) Hierarchy mode works on once one is opened: hierarchies live in models, not levels
bool hierarchyModelOpen = false;
unsigned hierarchyModelSavedGeneration = ~0u;   // the model's generation when it was opened or last saved as a copy: inteng's "changed" DAT_00637134 is the model differing from it
int hierarchySaveAsked = 0;   // Return (C-47): 2 = "Saving" is drawn this frame, 1 = the frame with it was drawn, so the save runs now (HierarchySaveIfAsked); 0 = none
std::string openLevelName;   // the level the editor opened (its file is avp_rifs\<name>.rif in the data folder): inteng's Hierarchy mode works on the OPENED FILE
// The model and hierarchy the view shows now (so a change of either shows it again, and a change of sequence only switches it)
DWORD hierarchyAnswerUntil = 0;           // a command's own words stay on the status line until this tick; the playing view's per-frame words come back after it
bool hierarchyPromptFresh = false;        // the open prompt holds the question's default text: the first typed letter replaces it (as a selected field in inteng's dialogs does)
std::string hierarchyShownModel;
std::string hierarchyShownName;
static int promptSwallow = 0;   // a key that opened a prompt also sends its letter as a character a moment later: that one letter is not typed into the prompt
host::HierarchyMode hierarchyMode;      // its state: the current hierarchy, sequence and collection, the platform numbers
std::string hierarchyTitle;             // the words of the question the mode asked
bool IsTheHierarchyScreen(size_t screen);
static bool IsTheTrackScreen(size_t screen);
static void ShowTrackPageAfter(int32_t command);
void LeaveHierarchy();
void TextureMapCommand(int32_t command);
// OP-47 / section 8a (V-6, V-7, V-8, V-11, V-21; FUN_004d9af0 0x4dc12c-0x4dc204, 0x4dc343, 0x4dc66e): Gravity on (DAT_008f4f50) skips the current object's commands and keys; a flying object
// (DAT_008f4f44) can't be deleted and Gravity can't be switched while it flies
bool PlacementGravityOn();
void NameObjectBox(std::string const &start, std::function<void(std::string const &)> const &named);   // inteng's "Name Object" dialog (FUN_004d4c70 / FUN_004d53d0)
// Every editor object's icon as it is drawn, with the object's id, for Strategy Data's click (an icon is a thing the click can land on, as inteng's display blocks are)
static bool OnAPlacementScreen();
std::vector<std::string> promptList;   // extra lines under an open prompt: the chooser's rows (Find Small Modules)
static void FindNotDoneAdjacent();
void AdjacentEdit(int32_t what);
bool chooserActive = false;              // the Shape Chooser is open (shape_chooser.h)
std::string chooserText;                  // its lines, shown over the level
void ShapeChooserCommand(int32_t what, size_t *screen);
void CameraPositionSaved(int slot);   // FUN_004704d0 (below, with the camera slots)
bool ShapeChooserKey(WPARAM key);
void LinkExit();
void DeleteModuleLinks(bool all);
void AddReverseLinksCommand(bool all);
void AutoLinkCommand(bool all, bool deleteOld);
bool AutoLinkRunning();
void AutoLinkFrame();
void ModuleLinkingCleanTheLinks();
std::wstring levelSourcePath;   // the level file named on the command line, where it is (the editor opens its copy in avp_rifs\OpenedByEditor, open_with.h)
void DeleteLinksFrame();
bool DeleteLinksRunning();
void ShowTheWorkingBytes();   // the view gap: the game's view loads the editor's working bytes at a screen change (defined after Delete Links' run)
void AutoLinkLoadFileCommand();
void GenerateAdjacency(bool newOnly);

// MODULE LINKING'S ADJACENCY MESSAGE (module-linking-closeout-vasquez.md ML-T1; Vasquez 11-17): Exit + New Adjacencies puts "Calculating new module adjacency" (0x5e3a9c) and Exit + All
// Adjacencies, after its Yes, "Calculating adjacency data" (0x5e3a0c) on the screen at (200, 100) (FUN_0057bd40, 0x4c1e56 / 0x4c1eb1) BEFORE FUN_004c5a30 works the data out, so they stay
// while it works. Ours: the words are drawn, and the work is done two frames later (as Light Sourcing's save, lightSavePending); linkMessageShown is the last one drawn (the state line's
// linkmessage, for the harness: the words are gone when the work is done). The work ends with FUN_00403d50's questions (AD-6): the words stay under the boxes until the last answer, so
// GenerateAdjacency lets them go on each of its ways out (editor_screen_keys.cpp).
std::string linkMessage;
std::string linkMessageShown;
static int linkAdjacencyPending = 0;
static bool linkAdjacencyNewOnly = false;

static void AdjacencyWithMessage(bool newOnly)
{
	linkMessage = newOnly ? "Calculating new module adjacency" : "Calculating adjacency data";
	linkAdjacencyNewOnly = newOnly;
	linkAdjacencyPending = 2;
}

static void AdjacencyEveryFrame()
{
	if (linkAdjacencyPending > 0 && --linkAdjacencyPending == 0)
	{
		GenerateAdjacency(linkAdjacencyNewOnly);
	}
}

void DoWaypointCommand(int32_t command, EditorHostState &host);
static int waypointDragMask = 0;   // the three-view quarter (its axes) a face of a waypoint's box was taken in; the drag only follows the mouse in that quarter
static int64_t waypointViewCentre[3] = { 0, 0, 0 };   // Edit Extents' views' centre in the world (DAT_0091bee8: the master's place, moved by Shift + right drag)
static unsigned waypointViewsSeen = ~0u;             // WaypointMode::ViewsMade when the centre was last taken
static bool waypointPanning = false;                 // Shift + right drag in a pane of Edit Extents (DAT_0091bf08)
static int waypointPanPane = 0;                      // its pane (DAT_0091bf18: 0 top left, 1 top right, 2 bottom left)
static int32_t waypointPanAt[2] = { 0, 0 };          // where the mouse was, in the 640 x 480 picture (DAT_0091bf10 / bf14)
void MakeTheCurrentModuleCurrentAgain(int32_t current);
int32_t visibleDistance = 0;   // AutoLink > Set Visibility (DAT_00704378): metres x 100000; 0 keeps every module (inteng's start value is not on disk: 0 is assumed)
extern double local_scale;
void DeleteTheModuleData();
void MergeTheSelectedObjects();
static void RecalculateEntryPoints();
void LinkSetCurrent();
void LinkFollowOff();
bool RunScreenKey(uint8_t key, bool shift);
bool RunLightKey(int32_t command);
void LightKeysEveryFrame();
std::string lightMessage;      // an on-screen message of Light Sourcing (FUN_0057bd40(200, 100, 0, words)), empty for none
int lightSavePending = 0;      // frames before Save Intensities does its work (the message is seen first)
bool lightSaveTools = false;
void SaveTheCopy();
void StrategySave();   // Strategy Data's Save (FUN_005282d0): every switch's Links made again, then SaveTheCopy (below, with the switches)
void LoadTheObjectListAgain();
bool OnALightScreen();
bool PickAnEntryMarker(int32_t x, int32_t y, int32_t viewWidth, int32_t viewHeight);
void StopFlyingTheEntryPoint(char const *why);
void FlyTheEntryPoint();
void RefreshTheEntryMarkers();
void EntryMarkerLines(std::vector<host::TrackLine> *lines);
bool entryFlying = false;
std::vector<host::EntryMarker> entryMarkers;   // the entry point markers of the AI module picked (Waypoint, AI modules)
int entryMarkerPicked = -1;
int32_t entryFlyPlace[3];
void LinkFollowPass(bool onModuleLinking);
void LinkEdit(int32_t what);
void HideObjectsCommand(int32_t what);
std::vector<uint8_t> PickedModuleIdBytes();
bool OnModuleLinkingScreen();
bool OnAdjacentModulesScreen();
void Answer(const std::string &words);
// Select With Centres (0xcd, FUN_004c1a90: flips DAT_0070437c; the screen's start sets it to 0): the click reads it (the nearest module centre, FUN_004c3760)
static bool selectWithCentres = false;
void PolyCountsCommand();
bool polyScreenOpen = false;
void PolyScreenPage(int32_t direction);
void PolyScreenPress(int32_t x, int32_t y, bool right);
bool WriteTheLinks();
// MODULE LINKING'S VIEW RULES (module-linking-reads.md section 2, FUN_004c1a90 / FUN_004c36f0 / FUN_004c17a0). inteng marks records NotVis (ObFlags bit 4, not drawn): Toggle View Distance (0x49,
// DAT_005e2c80, STARTS ON, the exe's data holds 1) makes every frame hide each record whose distance from the camera less its radius is at least the view distance (DAT_005fd678, starts at
// 1,000,000, inteng's units: 100 to the millimetre, so 10 m (H-6); the status line "View Distance :%d" shows it divided by 500,000); the keys J and M add and take away 500,000 for each frame they are held, never below 0, only while the toggle is on. Only
// Draw Linked Modules (0x4b, DAT_00704388, off on entering the mode) hides EVERY record at once and then shows the selected module and the modules linked from it; while it is on the distance rule is
// skipped and the status line reads "Draw Linked Modules Only". Turning the toggle off shows everything again. Here the hiding is LevelView_HideBeyond / HideModules / HideObjects (avpx
// R_SetEditorHiddenBlocks). NAMED: the key repeat is per frame of OUR window (60 a second, so a held J is fast; held to kViewDistanceMost); leaving the screen shows everything (other modes' use of the
// same rule, FUN_00405620, is not wired); the modules kept are those the link tree colours (the current one and the linked ones).
std::vector<int32_t> showAllModules;      // Show All's paint: the game's module numbers and their colours
std::vector<uint32_t> showAllColours;
// Module Linking's Show All HOLDS the screen (DAT_0070439c, set by 0xca at 0x4c214a; FUN_004c1a90 0x4c1aee-0x4c1b74, row ML-M-3 of module-linking-map-dietrich.md): while it is on, the frame draws
// the four legend rows and ENDS before the command is read, so no menu item or key does anything; the Escape key (slot 0x45) or a mouse button lets it go, and the modules are drawn as before
// it (the tree's colours, FUN_004c17a0). The button that lets it go is still read as a click that frame (0x4c36a8).
bool showAllHeld = false;

void ShowAllRelease()
{
	showAllHeld = false;
	showAllModules.clear();
	showAllColours.clear();
}

bool viewDistanceOn = true;
bool adjacentViewDistanceOn = false;   // the Adjacent Modules screen's own switch (DAT_00606780: off; the distance itself, DAT_005fd678, is the one Module Linking uses)
int32_t viewDistance = 1000000;
// THE DISTANCE'S UPPER BOUND (Bishop's ruling 2026-11-16, row ML-E-8 of module-linking-map-dietrich.md): 2,147,000,000, the largest multiple of 500,000 below 2^31, for every key
// that changes it, the ini and the command line. A FAULT GUARD, the only difference from inteng: inteng's keys have no bound, so a held key wraps its signed int past 2^31 and
// every record is hidden (signed overflow is undefined behaviour in C++).
static int32_t const kViewDistanceMost = host::kViewDistanceMostUnits;   // stated once, in view_distance_step.h

int32_t ViewDistanceHeld(int64_t next)
{
	return host::ViewDistance_Held(next);
}
static bool viewDistanceFromCommandLine = false;   // -viewdistance gave it (a proof run): not read from the ini, not kept (H-7)
bool onlyDrawLinked = false;
std::vector<int32_t> linkedGameModules;   // the game's numbers of the modules the link tree colours, from UpdateModuleTints
std::string viewWords;                     // kept here so statusWords can point at it

static void SayTheViewDistance()
{
	viewWords = onlyDrawLinked ? std::string("Draw Linked Modules Only") : (viewDistanceOn ? "View Distance :" + std::to_string(viewDistance / 500000) : std::string("View distance: off"));
	statusWords = viewWords.c_str();
}

// USE POLYGON VIEW DISTANCE (0x1f6): inteng's FUN_00474ee0 sets, every frame, the haze bit (0x100) and two haze numbers (+0x154, +0x158 of the block its view object points to) of its own view block, or clears the
// bit. This program's VIEWDESCRIPTORBLOCK is not that block (its haze numbers are at +0x104 and +0x108, and the D3D renderer reads none of them), so nothing is set: the switch is the setting, kept and ticked.

// THE SCREENS' ENTRY LOOKS (view-state-table.md section 0, R-1 to R-17; Bishop verified R-1 in the listing). Each inteng screen's start reloads the level with its own load flags and
// sets what every polygon is: the CONSTRUCTION hub (FUN_00447550 0x4475e0-0x447626: flags 0x82, no textures, every level shape painted white, every polygon 0xe | 2), MODULE LINKING
// (FUN_004c3a00, 0x481), ADJACENT MODULES (FUN_00404780, 0x481), PATH (FUN_004f9780, 0x483) and WAYPOINT (FUN_00581650, 0x83) all start as a WHITE WIREFRAME, unlit and see-through;
// Object Placement (0x6017), Texture Map (0x22007), Light Sourcing (0x8253), Hierarchy (0x3) and Strategy Data (0x13) start TEXTURED. Every mode's Exit goes through the hub's start
// again, so leaving a screen gives the hub's wire back. A screen's own View Mode items then change it (Module Linking 0x46 / 0x47 / 0x48, Adjacent Modules 0xc8 / 0xc9): Polyline is
// the white wire again, the others leave it for the draw mode they pick. The wire itself is the Module Linking look (view_toggles_game.h, ViewToggles_SetModuleWire).
// Module Linking's pop-up ("Module Linking: links", a screen of its own here) is the same screen as Module Linking: going to it is not an entry.
// Waypoint's green modules (R-11) are the AI modules mode's paint (waypoint_mode.h, UpdateModuleTints). NOT YET (rows of the table): Module Linking's hidden see-through polygons (flag 0x10 -> 1, R-3),
// Light Sourcing's and Hierarchy's unlit shapes (R-14, R-15).
static bool screenWire = true;   // the first frame is the hub's
static std::string screenWireFor = "Construction";

static std::string ScreenLookGroup(size_t screen)
{
	if (screen >= host::kIntengScreenCount)
	{
		return std::string();
	}

	char const *const name = host::kIntengScreens[screen].name;

	return strncmp(name, "Module Linking", 14) == 0 ? std::string("Module Linking") : std::string(name);
}

static bool ScreenStartsAsWire(std::string const &group)
{
	return group == "Construction" || group == "Module Linking" || group == "Adjacent Modules" || group == "Path" || group == "Waypoint";
}

// Once a frame, before the level is drawn: entering a screen gives it its start's look. On a wire screen a change of the draw mode (its View Mode items, the 8 / 9 keys that
// Module Linking, Adjacent Modules and Path read in slots DAT_00d87a78 / DAT_00d87a79: R-5, R-6, R-8, R-10) picks the look: Polyline is the white wire (FUN_0046daa0), Filled polyline
// the white hidden-line look (FUN_0046dae0), Polygon white and lit (FUN_0046db20); these screens have no textures loaded (ViewToggles_SetScreenNoTextures).
static void ScreenLookPass()
{
	static host::DrawMode drawModeSeen = host::DrawMode::Polygon;
	std::string const group = ScreenLookGroup(barScreen);
	bool const wireScreen = ScreenStartsAsWire(group);
	host::DrawMode const drawModeNow = ViewToggles_Now().drawMode;

	if (group != screenWireFor)
	{
		screenWireFor = group;
		screenWire = wireScreen;
	}
	else if (wireScreen && drawModeNow != drawModeSeen)
	{
		screenWire = drawModeNow == host::DrawMode::Polyline;
	}

	drawModeSeen = drawModeNow;
	ViewToggles_SetModuleWire(screenWire);
	ViewToggles_SetScreenNoTextures(wireScreen);
	ViewToggles_SetStrategyData(group == "Strategy Data" || group == "Sky Map");   // where AvPx lighting works (view_toggles.h, AVPX LIGHTING): Sky Map shows the level's sky by it
}

static void ModuleLinkingViewPass(bool onModuleLinking, bool onAdjacent)
{
	static bool applied = false;
	static bool wasOnModuleLinking = false;

	// THE SCREEN'S START (FUN_004c3a00 0x4c3a03-0x4c3b0e, row ML-E-2 of module-linking-map-dietrich.md): Mixed, Shift+S's follow and Only Draw Linked Modules off, Select With
	// Centres off, "the last hidden" forgotten (the hidden ones stay hidden). Toggle View Distance keeps its value (inteng does not reset DAT_005e2c80), and so does the distance.
	if (onModuleLinking && !wasOnModuleLinking)
	{
		ModuleLinkingCleanTheLinks();   // FUN_004c90c0, called first (0x4c3a15): the links that name no module taken out (row ML-E-12)
		ViewToggles_SetMixed(false);
		LinkFollowOff();
		onlyDrawLinked = false;
		selectWithCentres = false;
		host::HiddenObjects_ForgetLast();
	}

	wasOnModuleLinking = onModuleLinking;

	if (onAdjacent)
	{
		// Adjacent Modules' View Distance (FUN_00404a20 0x40555f-0x4055e7): when on, J adds and M takes away 500,000 each frame, never below 0, and every frame the modules beyond the distance are hidden (FUN_00405620)
		applied = true;

		if (adjacentViewDistanceOn && (keyDown['J'] || keyDown['M']))
		{
			// one frame of the keys: the step asks first whether it would pass an end (view_distance_step.h)
			viewDistance = host::ViewDistance_Stepped(viewDistance, keyDown['J'] != 0, keyDown['M'] != 0);
			viewWords = "View Distance :" + std::to_string(viewDistance / 500000);
			statusWords = viewWords.c_str();
		}

		LevelView_HideByRule(nullptr, 0, false);
		LevelView_HideBeyond(adjacentViewDistanceOn, viewDistance / 100);   // inteng's DAT_005fd678 is 100 to the millimetre (H-6); the hiding is in millimetres
		return;
	}

	if (!onModuleLinking)
	{
		if (applied)
		{
			ViewToggles_SetMixed(false);
			showAllModules.clear();
			showAllColours.clear();
			LevelView_HideByRule(nullptr, 0, false);
			LevelView_HideBeyond(false, 0);
			applied = false;
		}

		return;
	}

	applied = true;

	if (viewDistanceOn && !onlyDrawLinked && (keyDown['J'] || keyDown['M']))
	{
		// one frame of the keys: the step asks first whether it would pass an end (view_distance_step.h)
		viewDistance = host::ViewDistance_Stepped(viewDistance, keyDown['J'] != 0, keyDown['M'] != 0);
		SayTheViewDistance();
	}

	if (onlyDrawLinked)
	{
		std::vector<int32_t> others;

		for (int32_t m = 0; m < LevelView_ModuleCount(); m++)
		{
			if (std::find(linkedGameModules.begin(), linkedGameModules.end(), m) == linkedGameModules.end())
			{
				others.push_back(m);
			}
		}

		LevelView_HideByRule(others.data(), others.size(), true);
		LevelView_HideBeyond(false, 0);
	}
	else
	{
		LevelView_HideByRule(nullptr, 0, false);
		LevelView_HideBeyond(viewDistanceOn, viewDistance / 100);   // inteng's DAT_005fd678 is 100 to the millimetre (H-6); the hiding is in millimetres
	}
}

// The action number of the item of a table that has this command, for the ticks (0 when there is none)
int32_t ActionOfCommand(char const *table, int32_t command)
{
	for (size_t s = 0; s < host::kIntengScreenCount; s++)
	{
		if (strcmp(host::kIntengScreens[s].table, table) != 0)
		{
			continue;
		}

		for (size_t m = 0; m < host::kIntengScreens[s].count; m++)
		{
			for (size_t i = 0; i < host::kIntengScreens[s].menus[m].count; i++)
			{
				if (host::kIntengScreens[s].menus[m].items[i].command == command)
				{
					return host::kIntengScreens[s].menus[m].items[i].action;
				}
			}
		}
	}

	return 0;
}

// The same for Hierarchy's code-built bar (its first row, page 0: AvP's set 1), found by the screen's name (a code-built screen has no table address)
int32_t HierarchyBarAction(int32_t command)
{
	for (size_t s = 0; s < host::kIntengScreenCount; s++)
	{
		if (strcmp(host::kIntengScreens[s].name, "Hierarchy") != 0)
		{
			continue;
		}

		for (size_t m = 0; m < host::kIntengScreens[s].count; m++)
		{
			for (size_t i = 0; i < host::kIntengScreens[s].menus[m].count; i++)
			{
				if (host::kIntengScreens[s].menus[m].items[i].command == command)
				{
					return host::kIntengScreens[s].menus[m].items[i].action;
				}
			}
		}
	}

	return 0;
}

void UpdateModuleTints(bool onAdjacent);
std::string ModuleNameOfIndex(int32_t index);
void ToggleModuleOverlaps();
static bool SmallModuleStep(bool back);
static void SmallModulesForget();
static void TurnTheSelectedQuarter();
void UpdateHiddenModules();
static void SetTheBaseModule();
static void ChangeTheObjectType(int32_t which);
void StrategyModeCommand(int32_t command);
void RunStrategyDelete(std::string const &typed);
int strategyPick = 0;   // a click in the view is waited for: 1 a target (T, Change Target)
static void RunVirtualName(std::string const &typed);
size_t KindsTheObjectCanTake(uint8_t const *id, int32_t *kinds);
std::vector<host::VirtualObjectInfo> destroyChoices;
uint8_t destroyId[8];
uint8_t assignId[8];
int32_t assignKind = 0;
int64_t virtualPlace[3];
uint8_t stabilityId[8];
void PathModeCommand(int32_t command);
bool OnThePathScreen();
void RunPathPrompt(int32_t kind, std::string const &typed);
static void StopTheTypeQuestions();
static void AltLocationCommand(int32_t command);

// OP-29: a player start's name as inteng shows it. FUN_004216d0 names a new one "Default name" (0x5cd0cc), but FUN_00422110 then names EVERY player start "Player Start %d" (0x5cd1e0),
// 1, 2, ... in the list's order, at the screen's start (0x4d90fb) and after each Create (0x4db30f): the order of the level's AVPSTART chunks, a new one last. `number` from 0.
static std::string PlayerStartName(size_t number)
{
	return "Player Start " + std::to_string((unsigned long long)number + 1);
}
static void AltAssignGroup(int64_t typed);
static void AltChangeShown(int64_t typed);
static void PromptKey(UINT message, WPARAM key);

static void ToggleTheObjectList();   // below, with the panels over the level (L-1)
static void CloseTheTopPanel();
static bool OnAPanel(int32_t x, int32_t y);


// The level's own settings in the field panel (L), editable, in place of what's selected: the sky colour and kit, the enemy generated, the scale
// and the sound folder, as the open level holds them (field_adapters.h). Shown until the selection changes. (Added 2026-11-15 by Melanikus
// (Drake), L.)
static void ShowTheLevelSettings()
{
	host::FieldRecord next;

	fieldHost.Clear();
	shownRecord = host::FieldRecord();
	shownEdit = host::ShownEdit();
	showingLevelSettings = true;

	OpenLevelFile *const open = LevelObjects_OpenForEdit();
	host::LevelStore store(open);

	if (!open || !host::FieldAdapters_BuildLevelSettings(&store, &next, &shownEdit))
	{
		showingLevelSettings = false;
		statusWords = "This level has no settings the editor can show";
		return;
	}

	shownRecord = std::move(next);
	fieldsGeneration = LevelObjects_OpenForEdit() ? LevelObjects_OpenForEdit()->Generation() : 0;   // V-30b

	ui::FieldListProblem problem = { 0, ui::FieldListRefusal::None };

	if (!fieldHost.Show(shownRecord.title.c_str(), shownRecord.list.data(), shownRecord.list.size(), shownRecord.values.data(), &problem, true))
	{
		showingLevelSettings = false;
		shownEdit = host::ShownEdit();
		LogString("field panel: the level settings were refused: field " + std::to_string(problem.field) + ", reason " + std::to_string((int)problem.why));
		shownRecord = host::FieldRecord();
		return;
	}

	fieldsOpenedAt = ++openClock;
}

// What the panel shows, made again from the bytes the level holds: the settings if it shows them, else what's selected
void ShowTheFieldsAgain()
{
	if (showingLevelSettings)
	{
		ShowTheLevelSettings();
	}
	else
	{
		ShowTheSelected(host::Selection_Get());
	}
}

// The object list made again from the level the editor holds now, and what the field panel showed of the old one let go of. For after an
// edit that swaps the level (object_edit.h), which leaves no Chunk * of the old level alive. (Added 2026-11-15 by Melanikus (Drake), S5.)
// V-30b, for the scenario line (fieldsfresh): the field panel holds no record, or one of the level held now. A swap (ReplaceLevel) leaves the old level's chunks gone, so a record
// of an older generation points at nothing: the edit that swaps must let go of it (LoadTheObjectListAgain).
static bool FieldsFresh()
{
	OpenLevelFile *const open = LevelObjects_OpenForEdit();

	return (shownRecord.title.empty() && shownRecord.list.empty()) || !open || fieldsGeneration == open->Generation();
}

void LoadTheObjectListAgain()
{
	std::vector<host::LevelObject> found;

	LevelObjects_Read(&found);
	TheObjectsShown(&found);
	objectList.Load(found.data(), found.size());
	showingLevelSettings = false;
	fieldHost.Clear();
	shownRecord = host::FieldRecord();
	StrategyRecordsChanged();   // every strategy given or taken away, and a level swapped in, comes here: Strategy Data lists the records again at its next question (strategy_screen.cpp)
}


bool specialNameGiven = false;   // SpecialRunCommand is running again from the Name Object dialog's OK

// THE PLACED HIERARCHIES of Object Placement (OP-2, OP-105, NA-6): inteng makes an object of class 0x5ae6c4 (kind 5) for every PLACHIER of SPECLOBJ on entry (FUN_004e8cc0 <- 0x4d8e96), drawn as the
// editor's icon shape 4 at its place with its turn (FUN_004e4ae0(5, ..., shape 4) at 0x4e8ce3-0x4e8d4a); it is in the placement list, so the click, Find and Num Objects take it, and it can be THE current
// object (its select FUN_004e9b20 also puts the right-click pop-up on page 6: NOT BUILT here yet). The list is read again whenever the level changes (PlacementFrame).
std::vector<host::PlacedHierarchyInfo> placementHierarchies;
int placedHierarchyCurrent = -1;   // its place in placementHierarchies; -1: none is current

SoundDefaults soundDefaults;

// Object > Edit / E on a SOUND (OP-133a..c): inteng's Sound Edit window 1:1 (below, with the hierarchy's sound window)

// Object > Find (0x19) on Object Placement (OP-10; FUN_004d9af0 0x4da22b-0x4da528): inteng's list dialog FUN_00475bf0 titled "Select Object" (0x5cf744) holds the name of EVERY object of the placement list, in the
// list's order (OP-2: the placed objects in the level's order, then the SPECLOBJ children in the file's order); Escape: nothing. A pick: the VIEW jumps to the object's place (the camera block's place, its turn
// kept) and the object is made current (FUN_004d64a0, OP-40). The placed hierarchies are listed too (since 35cc2522; inteng's list holds them, FUN_004d68e0 0x4d8e96 / 0x4d8eec); NAMED: ours lists them after
// every special object, inteng's between the sounds and the particle generators (the dialog sorts its rows, so only two of one name could show it). (Note made current 11-17 by Drake, OP-10.)
static std::string placementFindWords;

void PlacementFind()
{
	OpenLevelFile *const open = LevelObjects_OpenForEdit();
	std::vector<host::PolyCountRow> rows;
	std::vector<host::SpecialObject> specials;

	if (LevelObjects_Level())
	{
		host::PolyCounts_Read(LevelObjects_Level(), &rows);
	}

	if (open)
	{
		host::SpecialObjects_Read(open, &specials);
	}

	std::vector<host::PolyCountRow> placed;
	std::vector<std::string> names;

	for (host::PolyCountRow const &row : rows)
	{
		if (row.placed)
		{
			placed.push_back(row);
			names.push_back(row.name);
		}
	}

	for (host::SpecialObject const &one : specials)
	{
		names.push_back(one.kind == host::SpecialKind::PlayerStart ? PlayerStartName(one.number) : one.name);   // OP-29: FUN_00422110 names every player start "Player Start %d" in order
	}

	std::vector<host::PlacedHierarchyInfo> hierarchies;

	if (open)
	{
		host::PlacedHierarchies_Read(open, &hierarchies);
	}

	for (host::PlacedHierarchyInfo const &one : hierarchies)
	{
		names.push_back(one.name);   // NAMED: inteng lists them among the SPECLOBJ children in the file's order; here after the other special objects (the dialog sorts the names)
	}

	DialogList("Select Object", names, [placed, specials, hierarchies](int32_t at)
	{
		if (at < 0 || (size_t)at >= placed.size() + specials.size() + hierarchies.size())
		{
			return;
		}

		placedHierarchyCurrent = -1;

		double const scale = local_scale > 0.0 ? local_scale : 1.0;
		int32_t const *place = nullptr;
		std::string name;
		bool refused = false;   // the selection took none: said so, never "Selected" (an all-0 key: the editor could make it no key of its own, object_key.h)

		if ((size_t)at < placed.size())
		{
			host::Selected picked = {};

			picked.kind = host::SelectedKind::Object;
			memcpy(picked.objectId, placed[(size_t)at].id, host::kSelectionIdBytes);
			specialMode.haveCurrent = false;
			refused = !host::Selection_Set(picked);
			place = placed[(size_t)at].place;
			name = placed[(size_t)at].name;
		}
		else if ((size_t)at >= placed.size() + specials.size())
		{
			host::PlacedHierarchyInfo const &one = hierarchies[(size_t)at - placed.size() - specials.size()];

			host::Selection_Clear();
			specialMode.haveCurrent = false;
			placedHierarchyCurrent = (int)one.number;
			place = one.place;
			name = one.name;
		}
		else
		{
			host::SpecialObject const &one = specials[(size_t)at - placed.size()];

			host::Selection_Clear();
			specialMode.haveCurrent = true;
			specialMode.kind = one.kind;
			specialMode.number = one.number;
			place = one.place;
			name = one.name;
		}

		if (theCamera)
		{
			// a hostile place times the scale is held inside what an int holds before the camera's own limits (FlyCamera_Hold)
			auto const held = [scale](int32_t file) { double const world = file * scale; return world > 2147483000.0 ? 2147483000 : (world < -2147483000.0 ? -2147483000 : (int)world); };

			theCamera->x = held(place[0]);
			theCamera->y = held(place[1]);
			theCamera->z = held(place[2]);
			FlyCamera_Hold(theCamera);
		}

		placementFindWords = (refused ? "Not selected (the editor has no key for it): " : "Selected: ") + (name.empty() ? std::string("(no name)") : name);
		Answer(placementFindWords);
	});
}


// Construction > Miscellaneous > Fix tears between Objects (0x5a Selected, 0x5b All; FUN_0044ad20 / FUN_0044b1f0, p11-shape-handlers.md sections 4, 8, 47, 48): the tolerance in millimetres is typed first
// (inteng: "Fixing tears for selected objects" / "... for ALL objects", "Type in tolerance level for tear fixing (in mm)", the number kept in DAT_005ced28, 5 to start with), then the weld. Selected
// wants exactly two objects ("You need to select two objects for tear fixing") and neither placed ("Tear fixing doesn't work on placed objects"); the FIRST selected is the one whose points move.
bool ModuleObject(OpenLevelFile *open, int32_t moduleIndex, uint8_t id[8]);
int32_t tearTolerance = 5;
bool tearAll = false;

static void FixTearsStart(bool all)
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

static void FixTearsDo(std::string const &typed)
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

	Answer(words);
	LoadTheObjectListAgain();
	CameraPositionSaved(10);   // then the hub is left and entered again: FUN_004476d0 (FUN_0044ad20 0x44b189, FUN_0044b1f0 0x44ba69; camera-saved-vasquez.md CS-2)
	RotationCentreDefault();   // and its set-up FUN_00447550 (0x44b18e, 0x44ba6e) puts the rotation centre back on the objects' average (0x447652, CAM-7)
}

// Texture Map > Recentre Shape (0xd6, FUN_00565bd0): "Recentre object: Select polygon in object to recentre that object to the centre of the polygon". The click names the object and the file polygon; the
// shape is moved so that the polygon's centre is the origin and every user's place is moved the other way (shape_edit.h). Right button cancels (the click mode's).
static const int32_t kClickRecentrePoly = 0xd6;

static void RecentrePolygonStart()
{
	bool const waiting = host::ClickMode_Start(kClickRecentrePoly, host::ClickWants::Polygon, "Recentre object");

	Answer(waiting ? "Recentre object: select a polygon in the object to recentre that object to the centre of the polygon (right button or Esc: cancel)" : "That command can't wait for a click");
}

static void RecentrePolygonClicked(host::PickReport const &report)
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
static int32_t splitCentre[3] = { 0, 0, 0 };   // game units (mm)
static bool placementText = true;       // T: inteng's text switch DAT_005fd69c (1 at start; T flips it, 0x4dd0cd-0x4dd0ef; the frame's text is drawn only when it is on, 0x4dd126): all of Object Placement's text lines, and the names beside the markers (the owner's addition) with them
static bool LinkedObjectWorld(int32_t out[3], int32_t *radius = nullptr, bool *special = nullptr, uint8_t *idOut = nullptr);

// OP-45 / OP-46 / OP-40 (section 8a V-3, 8b): the place FUN_004d5980 and FUN_004d58e0 put the three views round, ONCE: the current object's block place (DAT_008f4f3c[1] +0x10.., where it flies too:
// LinkedObjectWorld), else the view's (DAT_00962308 +0x10.., 0x4da105 / 0x4da161). The views then stay there: only the split's start, D and another object made current (FUN_004d64a0 -> FUN_004d58e0)
// move them; the camera and Backspace (FUN_004d64a0(0)) don't. Corrected 2026-11-16 by Melanikus (Vasquez): the views followed the camera every frame.
static void SplitCentreOnCurrent()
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

static void SplitScreenCommand()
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
// THE WINDOW 1:1 (Vasquez 11-17, listing 0x4d5190-0x4d5358 and 0x4e1d70-0x4e1f87): "RelMove Shape", 400 x 200; "Type in the new coordinates." at (18, 18, 370 x 40); three fields at (30, 100 / 124 / 148),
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

static void MoveRelativeModuleStart()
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
// writes its block's place). Ours (Drake 11-17, Bishop's ruling: the game's own code): LevelView_SetGravity gives the game's inanimate objects of those types to avpx's ObjectDynamics, which runs
// each frame of the screen while Gravity is on (LevelView_GravityStep); PlacementGravityFlush writes the places the engine moved them to into the level before a save.
bool placementGravity = false;
void PlacementGravityFlush();   // editor_shared.h: the view's reload writes them too (ShowTheWorkingBytes)

bool PlacementGravityOn()
{
	return placementGravity;
}

// Object Placement's LIGHTING (OP-3, OP-44): placement_lighting.h

static void GravityToggleCommand()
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

// The places Gravity's engine moved objects to, written into the level (each object's OBJHEAD1 place and turn, as Move relative writes them), before a save: inteng's object save writes its
// block's place (Mode > Save, Exit, Tab), and before the view reloads (ShowTheWorkingBytes). The level's scale turns the game's units into the file's.
void PlacementGravityFlush()
{
	OpenLevelFile *const open = LevelObjects_OpenForEdit();
	std::vector<LevelViewMovedObject> moved;

	if (!placementGravity || !open)
	{
		return;
	}

	LevelView_GravityMoved(&moved);

	double const scale = local_scale > 0.0 ? local_scale : 1.0;

	for (LevelViewMovedObject const &one : moved)
	{
		model::AltLocation where;

		for (int k = 0; k < 3; k++)
		{
			where.place[k] = (int32_t)((double)one.world[k] / scale);
		}

		host::ObjectMake_TurnFromMatrix(one.matrix, where.turn);
		host::AlternateLocations_PutOnObject(open, one.id, where);
	}
}

// Leaving the screen (Exit, Tab, another mode): the moved places written, the blocks given back (inteng's DAT_008f4f50 is 0 again at the next entry, 0x4d8409)
static void PlacementGravityLeave()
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
static const int32_t kClickSnapVertex = 0x4e2;
static bool snapWaiting = false;

static bool SnapLiveStart();

static void SnapToVertexStart()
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

static void SnapToVertexClicked(host::PickReport const &report)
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
// why in the status line, in object_edit.h's own words. (Added 2026-11-15 by Melanikus (Drake), S5.)
static void DeleteTheSelectedObject()
{
	OpenLevelFile *const open = LevelObjects_OpenForEdit();
	host::Selected const selected = host::Selection_Get();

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

	host::RideObject rideBefore;   // AvPx's riders (avpx_riders.h): its record goes with it (Drake's MUST 1); no other changes, as no object is renumbered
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
// "shape not in this level"). (Added 2026-11-15 by Melanikus (Frost).)
std::string quickCreateWords;
// [Editor] ShapeFolder= as AVP_OpenInteng.ini writes it, unjudged: both lookup orders start with it (shape_search.h: Quick-create's, and the outside shapes'
// refresh's) and judge it each time they look, as they judge the game's own shape folders (Vasquez 2026-11-23, Frost's piece of Option C). Before, one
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
static void QuickCreateAtTheView(int32_t command, bool importAsked = false);

static void QuickCreateAtTheView(int32_t command, bool importAsked)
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
	quickCreateWords = "Object " + name + " made at the view" + (importAsked ? "; its shape " + std::string(shape) + ".rif came from " + found.label : std::string());
	statusWords = quickCreateWords.c_str();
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
[[noreturn]] static void CloseWithNothingSaved(char const *edit)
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

	if (!host::ObjectMake_NextShapeNumber(open, &number, &why) || !host::PredModel_Shape(model, fileName, weapon, scale, number, &chunk, &why))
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
static std::vector<char> const *PlacementAttachKept();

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
static void PredatorPickupOpen()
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
		// the current object's OWN shape, by its NUMBER, as inteng's FUN_004e0ed0 is given it (Vasquez 2026-11-23): by its file's name, every part of one fragment file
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

	// AvPx's riders (avpx_riders.h): the copy of an object that carries carries too, its own record, while AvPx's 32 allow (Drake's MUST 1, Bishop's call)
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

static void PlacementDuplicate()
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
// that's Save a copy. (Added 2026-11-15 by Melanikus (Drake), S3d.)
// A target picked by name (record_edit.h): the first object of the level (virtual objects included) with that name, the letters of either case alike
static bool ObjectByName(char const *name, size_t length, uint32_t *first, uint32_t *second)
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
static void ThePanelAnswered(ui::PanelAnswer answer, int32_t previous)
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
// The game's own loader checks the new file before it is put in place (level_file.h). (Added 2026-11-15 by Melanikus (Drake), S3d.)
std::string savedWords;   // the status line's words after a save: kept here so statusWords can point at them
int32_t strategyViewAdd = 0;   // the Add Flag command of the flag in view (the Remove is the next one): the F key does it, Shift+F the Remove (FUN_00525700 0x52578c: DAT_0091494c / DAT_00914948)
// THE CAMERA POSITIONS (every 3D screen: "F-Keys: Restore camera position", "Shift+F-Keys: Save camera position"): FUN_004705a0 looks at inteng's key codes 8 to 0x13 (F1 to F12): without the Shift-like slot the
// position of slot code - 8 is restored (0..11), with it (codes 8 to 0x11, F1 to F10) saved (FUN_004704d0 says "Camera position saved"). Slot 10 is the one every mode's Exit saves (FUN_004704d0(10)) and
// every mode's start restores. F10 is slot 9 like the others (Windows sends it as a system key; the editor's window handles it as the F key it is, Bishop 2026-11-16).
static FlyCamera cameraSlots[12];

// The camera file's slots and the editor's camera. form: slot.matrix is CreateEulerMatrix's own (the game's, VDB_Mat for no look); camera_file.cpp turns the file's inteng form over.
// form: MatrixToEuler takes CreateEulerMatrix's TURNED OVER (as LevelView_CameraHeading), so the slot's is turned over first.
static FlyCamera CameraOfFileSlot(host::CameraFileSlot const &slot)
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
static bool cameraSlotSet[12];
std::string cameraWords;

// THE CAMERA FILE (FUN_00470610): the open level's <RIFFNAME>.cam in the editor's own camera folder (camera_file.h), its name and CAMORIGN offset set when the level opens (no name: none is written).
// inteng writes it at EVERY save of a slot (FUN_004704d0 0x47053c: every Shift+F and every mode's Exit) and when the program ends (FUN_0058c9e0 0x58d06e), so a position saved is on disk at once:
// a crash or a hard kill keeps it (Vasquez 11-18; until then ours wrote it only on its way out).
static std::string cameraFileName;
static std::string cameraFolder;
static int32_t cameraFileOffset[3];

static bool WriteTheCameraFile()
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
static unsigned cameraSavedCount = 0;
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
		// with Shift held, FUN_004705a0 saves only codes 8 to 0x11 (F1 to F10; 0x4705c8): Shift + F11 and Shift + F12 do nothing in inteng. OUR BUG, FIXED (Drake 2026-11-17): they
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
static unsigned copySavedChanges = ~0u;   // defined with the mode's Exit below: the level's Changes() at the opening, then at each Save a copy (its Generation() until 2026-11-17: a same-size edit, SetPayload, moves only Changes(), so the Exit did not save it; the view gap, Dietrich)
// the level's Changes() when "Save changes?" was answered No on leaving Sky Map (~0u: never): the changes the person chose not to save yet. Let go
// where copySavedChanges is taken, at a level's open and at each save: a level's count starts again at its open, so a No kept past it could match
// another level's count (save_changes_form.h; let go there since 2026-12-11, the AvP port's release review)
static unsigned declinedChanges = ~0u;
static host::LevelSaveSitting levelSaveSitting;   // this run's saves: the first save of the level keeps it as .bak, later ones leave that .bak alone (level_save.h, Bishop's ruling B)

// The sitting's saves, for All stock maps (all_stock_maps_host.cpp): it marks each level it saved with its own .bak (LevelSaveSitting::MarkSaved)
host::LevelSaveSitting &EditorSaveSitting()
{
	return levelSaveSitting;
}

// STRATEGY DATA'S "CHANGED" (strategy-data.md S-10, S-5; reassess/strategy-data-verify-frost.md W-3): inteng's mark DAT_00914950 is cleared on EVERY entry of the mode (FUN_00522ab0 0x522ae2,
// Object Placement's Tab included) and by its Save (FUN_005282d0 0x52831b), and set only by the mode's own edits (its 30 writers, all in 0x5286b0-0x53b7a9). So a change made before the mode
// was entered (Object Placement's, carried in by Tab) does not make Exit ask. Ours: the level's generation at the entry or the last Save, and strategyMarkedChanged for the marks that change no bytes.
unsigned strategyCleanGeneration = ~0u;

void StrategyCleanNow()   // W-3: the entry (FUN_00522ab0 0x522ae2) and Save (0x52831b)
{
	OpenLevelFile *const open = LevelObjects_OpenForEdit();

	strategyCleanGeneration = open ? open->Generation() : ~0u;
	strategyMarkedChanged = false;
}

bool StrategyChanged()   // W-3: DAT_00914950 as FUN_00524d00 0x524d1d reads it
{
	OpenLevelFile *const open = LevelObjects_OpenForEdit();

	return strategyMarkedChanged || (open && strategyCleanGeneration != ~0u && open->Generation() != strategyCleanGeneration);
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
static void HubReadOnlyBox()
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

// MODULE OVERLAPS OFF (row "00448440, 004484c0" of construction-closeout-frost.md; Dietrich 2026-11-18): inteng's Off is FUN_00445270, the hub's LEAVE FUN_004476d0 and then its START
// FUN_00447550. The leave writes the level FILE when the hub changed it (DAT_00631264, 0x4476d0-0x4476eb: FUN_004719e0), frees Find Small Modules' list and the selection lists (0x4476f1,
// SEL-2), turns the overlaps off (FUN_00448440 at 0x44777b) and saves the camera (0x447804, in ToggleModuleOverlaps); the start puts the rotation centre on the objects' average
// (ToggleModuleOverlaps) and looks at the file again: the read-only box (FUN_00444be0). Gives the save's words when the level was written, else none (acceptance-hub-overlaps-off).
static std::string ModuleOverlapsOffLeavesTheHub()
{
	std::string const saved = LevelChangedSinceSave() ? SaveAtIntengsPoint() : std::string();

	SmallModulesForget();
	host::Selection_Clear();
	HubReadOnlyBox();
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

	// In Hierarchy mode with a model open, the copy is the MODEL (the file the hierarchy edits were made in), saved the same way
	bool const saveTheModel = onHierarchy && hierarchyModelOpen;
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

	// THE OWNER'S RULING (Melanikus 2026-11-16, through Bishop: "Overwrite, with backup"; it replaces owner-intent 7's save-a-copy): Save writes the level OVER the file it was opened from,
	// the one before kept beside it as "<file>.bak" (level_save.h: a temporary file, read back through the game's loader, then put in place; on any failure the file is untouched); ONE .bak A
	// SITTING (Bishop's ruling B): the run's first save keeps the level as it was opened, later saves leave that .bak alone (levelSaveSitting). The file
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
	std::string copiesWhy;   // when not usable: why, naming the folder (Bishop 11-16: a refusal says which path; kept through the merge of 6b85e7f)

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
		// OpenWith_StillAsTaken; Frost's review of F-a, SHOULD 1). Later saves compare it with what they wrote (level_save.h)
		// The look reads the user's file whole, and changes nothing: out of memory, the save is refused in words and the editor goes on (oom_guard.h; inventory B2)
		bool changedSinceTaken = false;

		auto const look = [&]() { changedSinceTaken = !levelSaveSitting.SavedBefore(target.c_str()) && !levelSourcePath.empty() && !OpenWith_StillAsTaken(levelSourcePath.c_str()); };

		if (!host::OomGuard_Refusable("Save", &editedLevel, look))
		{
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

	if (saveTheModel)
	{
		hierarchyModelSavedGeneration = open->Generation();

		if (copyFolderUsable)
		{
			WriteTheCollectionsText(open, copyFolder);
		}
	}
	StrategyCleanNow();   // FUN_005282d0 0x52831b: DAT_00914950 = 0 (W-3)
	LogString("save: " + target + (backup.empty() ? std::string() : ", the level as it was opened kept as " + backup));
}

// INTENG'S SAVE AT ITS OWN POINTS (Bishop's ruling 2026-11-16 23:3x, rule 10d "like inteng did"): inteng writes the level file (FUN_004719e0) with no question at Module Linking's Exit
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
static bool ShotKey(UINT message, WPARAM wParam, LPARAM lParam)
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
// prompts' typed answers do (the letters L B P S; "name inner outer volume pitch loop"), so the checks are the same. (Frost, 2026-11-15)

std::vector<FormRow> formRows;   // not empty: the open prompt is a form
static size_t formFocus = 0;

void RunThePrompt();
void DeleteMultipleForm();
static void CopyCollectEnd();
static void StabilityEnd();
static void StabilityToggleLines();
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
static void FormClick(ui::Box const &box, int32_t x, int32_t y, int32_t lineHeight)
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


// ---- THE MODE'S EXIT (the exit sweep). Every inteng mode's Exit does the same four things, read in each handler: (1) the mode's own write-back of what it holds (Path: the working path, FUN_004fab40; Hierarchy:
// FUN_00481b60 when it changed; Waypoint, Light Sourcing, Object Placement, the others: what they hold is in the level already here), (2) FUN_004719e0: the LEVEL FILE IS WRITTEN (silently, the old editor
// wrote over the opened file; here the level is saved as a COPY, never over the opened file: Save a copy's own place), (3) FUN_004704d0(10): "Camera position saved" (the one camera slot every mode shares, so the
// camera is where it was when the next mode starts: the editor has one camera, which already does that), (4) the hub (FUN_00447550). Strategy Data's Exit (0x5, FUN_00524e90 -> FUN_00524d80 -> FUN_00524d00)
// first asks "Would you like to save first?" when the mode changed something (its flag DAT_00914950, set by every edit), and saves (FUN_005282d0 "Saving") on yes; no leaves without saving. Ours: the level is
// "changed" when its Changes() is not the one the last Save a copy (or the opening) left. AvP-docs\engine\inteng\exit-and-strategy-leftovers.md has every address.
std::string exitWords;
void ExitCleanup(size_t screen);

// "SAVE CHANGES?" on closing (save_changes_form.h): the question is up, and it was answered (then the close goes ahead without asking again)
static bool closeAsking = false;
static bool closeAnswered = false;
static bool shapeCloseAsking = false;      // the question about cut pieces not applied (Shape Mode) is up, or was answered Leave out / Apply: the close goes on to its own questions
static bool shapeCloseAnswered = false;

bool LevelChangedSinceSave()
{
	OpenLevelFile *const open = LevelObjects_OpenForEdit();

	return open && copySavedChanges != ~0u && open->Changes() != copySavedChanges;
}

// SHAPE MODE'S TRIAL (shape_mode.h): the slicer's pieces are put into the level for a look and taken out again, and each of those is a swap of the level (ReplaceLevel) that moves its Changes(), so the
// "changed since save" mark would read changed after a trial the mapper never made a change with. As the placement give-up does it (attachedWasChanged): the mark is kept at the Try, and after the
// put-back, when the level was not changed before and nothing was saved since, the mark follows the level's count again
void LevelMark_Keep(bool *wasChanged, unsigned *savedAt)
{
	*wasChanged = LevelChangedSinceSave();
	*savedAt = copySavedChanges;
}

void LevelMark_FollowAfterPutBack(bool wasChanged, unsigned savedAt)
{
	OpenLevelFile *const open = LevelObjects_OpenForEdit();

	if (open && !wasChanged && copySavedChanges == savedAt)
	{
		copySavedChanges = open->Changes();
	}
}

// Whether the level's only changes not saved are those "Save changes?" was answered No for (nothing changed since that No): then nothing saves
// them unasked (the hub's leave, its Quit), and closing the editor asks again
static bool OnlyDeclinedChanges()
{
	OpenLevelFile *const open = LevelObjects_OpenForEdit();

	return open && declinedChanges != ~0u && open->Changes() == declinedChanges;
}

// ---- THE ROTATION CENTRE (camera-closeout-drake.md CAM-3 / CAM-7 / CAM-8; inteng's DAT_00931110 / 14 / 18): the point '/' and numpad / swing the camera round (MoveTheCamera). Every start of the hub
// sets it to the average place of the level's objects (FUN_00470e70, called by the hub's set-up FUN_00447550 at 0x447652: the blocks of the level's own shapes, one for each of its objects, modules and
// placed objects alike; each place divided by their count before it is added, inteng's rounding; 0, 0, 0 for none). Scroll Lock (FUN_004720c0, WinMain 0x58d004: slot 0x22) puts it on the object or
// module the next left press hits: "Choose object for centre of rotation" at (200, 100) and "RMB or escape to cancel" at (200, 0x74) until then; a press that hits nothing waits on; the right button or
// Esc gives up. OURS, NAMED: the places are the game's (the file's times the level's scale, local_scale), so the rounding is in millimetres; inteng's wait is modal (the view stands still), ours draws on.
int32_t rotationCentre[3] = { 0, 0, 0 };
bool rotationPickWaiting = false;
static bool rotationPickButtonHeld = false;   // a left or middle press of the wait is still down: a miss picks again on each move, and Esc pressed then gives up (FUN_004720c0's loop goes round with the button bits kept)

void RotationCentreDefault()
{
	rotationCentre[0] = rotationCentre[1] = rotationCentre[2] = 0;

	std::vector<int32_t> places;

	if (!LevelObjects_Places(&places) || places.size() < 3)
	{
		return;
	}

	int const count = (int)(places.size() / 3);
	double const scale = local_scale > 0.0 ? local_scale : 1.0;

	for (size_t at = 0; at + 2 < places.size(); at += 3)
	{
		for (int i = 0; i < 3; i++)
		{
			int32_t const world = (int32_t)floor(places[at + (size_t)i] * scale + 0.5);

			rotationCentre[i] += world / count;   // FUN_00470e70 0x470ebf-0x470ee7: each divided first (IDIV, toward 0, as C++'s /)
		}
	}
}

// Scroll Lock's press answered (FUN_004720c0 0x472142-0x472180): the place of the module or object the pick hit (a module: MODULE.m_world; an object: its file place times the level's scale); false, and the
// wait goes on, for a press that hit neither
static bool RotationPickAnswer(host::PickReport const &picked)
{
	int32_t world[3] = { 0, 0, 0 };
	bool found = false;

	if (picked.found == host::PickFound::Module)
	{
		found = LevelView_ModuleWorld(picked.moduleIndex, world);
	}
	else if (picked.found == host::PickFound::Object)
	{
		int32_t place[3] = { 0, 0, 0 };
		double const scale = local_scale > 0.0 ? local_scale : 1.0;

		found = LevelObjects_PlaceOf(picked.objectId, place);

		for (int i = 0; i < 3 && found; i++)
		{
			world[i] = (int32_t)floor(place[i] * scale + 0.5);
		}
	}

	if (found)
	{
		memcpy(rotationCentre, world, sizeof(rotationCentre));
		rotationPickWaiting = false;
		rotationPickButtonHeld = false;
	}

	return found;
}

// After the mode's Exit has saved or not: the mode's own state is let go, the camera position is said to be saved, the hub is shown
static void LeaveTheMode(char const *saved, bool cameraSaved = true, size_t target = host::kIntengHub)
{
	size_t const was = barScreen;

	ExitCleanup(was);

	// a mode's Exit frees its own list (Object Placement FUN_004d9af0 0x4d9d58-0x4d9e99, Texture Map FUN_0054bfd0 ...) and the hub starts with nothing selected (FUN_00447550; its lists were freed
	// when it was left, FUN_004476d0): nothing picked in one mode is selected in the next (reassess/mode-entry-exit-frost.md SEL-1)
	host::Selection_Clear();

	if (host::SkyMapScreen_Is(was))
	{
		host::StarEdit_LeftSkyMap(theCamera);   // the level's camera back before its slot is saved: never Sky Map's view from above (star_edit.h)
	}

	if (cameraSaved)
	{
		CameraPositionSaved(10);   // FUN_004704d0(10): the slot the next mode starts from (the modes' exits, camera-saved-vasquez.md CS-5 .. CS-12)
	}

	exitWords = std::string(saved && *saved ? saved : "") + (saved && *saved && cameraSaved ? "; " : "") + (cameraSaved ? "Camera position saved" : "");
	exitWords = exitWords.empty() ? std::string(target == host::kIntengHub ? "Construction" : "Object Placement") : exitWords;
	ShowTheScreen(target);

	// the next screen's start loads the level from inteng's tree in memory (the hub's FUN_00447550, FUN_0046e700), so the view shows what the mode changed: ShowTheWorkingBytes, as the
	// screen change of a bar pick does (RunAction). ShowTheScreen sets barScreen itself, so a mode's Exit never reached that screen change and the hub kept the picture of the level as it
	// was opened. (Added 2026-11-17 by Melanikus (Dietrich), the view gap; found by a read-only trace of acceptance-view-gap-same-size.)
	ShowTheWorkingBytes();
	statusWords = exitWords.c_str();

	if (target == host::kIntengHub)
	{
		RotationCentreDefault();   // the hub's start (FUN_00447550 0x447652): a Scroll Lock pick lasts until then
	}
}

// Strategy Data's Module flags mode (command 0x2, FUN_00525700): bar page 1 of both sets is shown (+0x18(1) at 0x525725): bar A = Mode > Exit, Help; bar B = the flag menus (Add Flag, Remove Flag, View Flag, Save); its Exit (0x5) gives page 0 back (+0x18(0) at 0x5267e3) and does not leave the screen
bool strategyFlagPage = false;
bool strategyPanelOn = false;   // Edit Strategy opened the field panel (our stand-in for the strategy's own view): until the next click on the screen the panel may show; otherwise Strategy Data draws none
// THE VOLUME EDITOR (FUN_005277c0, "V : Edit Volume"; Frost 2026-11-16): inteng takes the screen over: the volume is drawn as a RED WIREFRAME CUBE (FUN_00583130 with 0xff0000, block flag 0x10000000); the text lines at (16, 0 ..):
// "S : Set volume to module extents" (0x5ee12c), "X : Expand volume to include module" (0x5ee108), "Shift+Left Click : Select face of cube" (0x5ee0e0), "+/- : Move selected face" (0x5ee0c4), "Hold shift to move face faster"
// (0x5ee0a4), "Press return when finished" (0x5edfe4). A left click picks a MODULE (it turns red: FUN_00529470); Shift + left click picks a FACE of the cube (FUN_00559a60: 0 min X, 1 max X, 2 min Y, 3 max Y, 4 min Z, 5 max Z; the
// face turns green, 0x00ff00); S sets the cube to the picked module's box, X grows it to include that box; + / - move the selected face out / in by 200000 units a second (2 metres, 20 with Shift: FUN_00527e00 is the 16.16 product of
// the speed and the frame time, at most 0x199a = 0.1 s), a face never crossing its opposite; Return or the right button ends (Escape does nothing). The numbers are in inteng's units (file x 100 x scale); here the cube is in millimetres.
VolumeEditor volume;
static void VolumeEnd();
void VolumeBegin();
static bool VolumeKey(WPARAM key);
static void VolumeClick(host::PickReport const &report, bool shift, int32_t x, int32_t y, int32_t viewWidth, int32_t viewHeight);
int32_t strategyViewTop = 0;   // the y of the Edit view's box's top in the panels' pixels: the view's lines and clicks are measured from it (inteng's FUN_0057bd90 y 0 is its screen's top)
int32_t strategyViewLeft = 0;  // and its left (the owner's box, 11-17: the views are drawn in a centred box; the object pick stays the whole window, from 0)
int32_t strategyViewBox[4] = { 0, 0, 0, 0 };   // the Edit view's box as drawn (x, y, width, height), all 0 when none is up or the pick runs: the state line's strategybox
int32_t textAreaTop = 0;   // where inteng's text area starts under the menu bars (the lowest bottom of the bars), set each frame by the drawing code
std::string strategyViewWord;           // the lines of the Edit view of the frame, "x@y:text|..." (the state line's strategyview)
std::string strategyPickField;       // the object field a Pick line waits to fill (the next click on an object in the view fills it), empty for none
std::string strategyViewPickWords;   // the words drawn along the foot while it waits ("Select associated door")
int32_t strategyEditKind = 0;     // the strategy kind whose Edit view is up (strategy_views.h), 0 for none
std::vector<std::array<uint8_t, 8>> strategyViewLinks;   // a Linked / Multi / Area switch's Links, made again as its view opened (FUN_0052dc90; S-K61-1)
bool strategyEditFan = false;   // the Fan's Edit Strategy view is up (FUN_005356b0: drawn lines, a click on one asks its number, Escape ends)
void StrategyViewEnd();   // below, with the views
uint8_t strategyEditId[8];        // the object whose view is up: the current object when Edit / Assign called its method +0x14 (DAT_0091496c), kept while a pick makes another one red
bool strategyPickHave = false;    // the object pick holds an object (FUN_00527540's param_1, drawn red)
uint8_t strategyPickId[8];
int32_t strategyPickRow = 0;      // what the end of the pick does (host::StrategyPickRow)
std::string strategyPickRequest;  // kPickTarget: the request field set to 1 when the target changed
void StrategyPickEnd();
void LiftPositionsEnd();   // the Lift's positions collector ends (FUN_0052b360 after FUN_00526bf0)
void MissionTargetsEnd();  // the Mission Objective's targets collector ends (FUN_00532ea0)
void MissionToggleUnderPointer(int32_t bit);   // the Mission Objective's P / V (S-K70-8)
int32_t trackPage = -1;    // a Track Object's view: -1 its main page, else the point whose page is open (S-K72-4)
int32_t multiPage = 0;     // a Multiple Target Switch's view: its page of 15 targets, from 0 (FUN_0052f700 local_6c; Space the next, S-K66-2)
void MultiNextPage();      // Space on that view (below)
void MultiKeyUnderPointer(int key, bool shift);   // S / D / T on that view (below)
void MultiTargetsEnd();    // its targets' collector ends (FUN_0052ff10, below)
bool requestPageOn = false;          // E: a target's extra request data page is up over the view (S-KC-8: FUN_00529b30 -> the target's wrapper +0x10)
host::RequestPageState requestPage;  // what the page edits (strategy_views.h)
uint8_t requestPageTarget[8] = { 0 };   // the target the page is about (a placed hierarchy's page lists its sequences, S-K76-E)
std::string requestPageField;        // the view's request field the page puts its word back into (62 / 80 "target_request", 69 "request"); empty for a point page's target
int32_t requestPageRow = -1;         // the Track point page's target row whose request word the page edits (S-K72-6)
void RequestPageEnd(bool escaped);   // below, with the views
void StrategyRequestE();             // E on a view (below)
void TrackTargetsEnd();    // a point page's targets collector ends (FUN_00534df0)
void TrackPageBack();      // the right button on a point page (S-K72-7)
void TrackAskPoint(uint8_t const *subject);   // "Which track point?" (S-K72-2)
void StrategyViewClickAt(int32_t x, int32_t y);   // below, with the views

// COPY STRATEGY (FUN_00528340 with the collector FUN_00526bf0): the object to copy from is the current one; then the collector runs: a click adds the object under the pointer to the list (when it is not in it), Shift + click takes it out, L empties the list,
// Return or the right button ends; the screen draws "Press return when finished" at (16, 0) and the names from the third row on (rows of 16; DAT_00914928 is incremented twice before the first name), and "Select objects to copy to" along the foot (200, height - 20).
// Then each target in the list is dealt with in order: the source itself and a target whose class cannot take the kind are passed; one that has a strategy FUN_00521860 does not call replaceable gets the four-answer question (CopyQuestion, FUN_00529f30: Yes All / Yes / No / No All; Escape replaces); a copy that fails says "Unable to copy this strategy" and the rest is abandoned.
// Ctrl + click (S-79, 0x526e3b-0x526ecc) adds every object of the level that uses the clicked object's shape (CopyCollectShapeGroup).
bool copyCollecting = false;
int32_t copyPurpose = 0;   // what the collector's list is for: 0 Copy Strategy's targets, 1 a Lift's positions (FUN_0052b360, the Lift view's positions block)
uint8_t copyFrom[8];
int32_t copyKind = 0;
static size_t copyDone = 0;
std::vector<CopyTarget> copyTargets;
// STABILITY FLAGS (0x37, FUN_00527370 with FUN_00527020 and FUN_00527210): the picked module's box is drawn (FUN_00447f10: eight corners from the shape's extremes, six faces: x min, x max, y min, y max, z min, z max, in the order of the six bits 0x80000 .. 0x4000 of the
// shape's flag word), each face RED when its bit is set (stable) or GREEN when not; the screen says "Red : stable", "Green : unstable", "T : toggle polyline on/off", "Press return when finished" (rows of 16 from (16, 0)); a click on a face (the polygon under the pointer, FUN_00559750) turns it red <-> green;
// T switches the faces between filled and lines; Return or the right button ends and asks "Would you like to keep the changes?" (Yes writes the six bits into the shape's flag word).
// The faces are filled (the avpx hook R_SetEditorWorldTriangles); T switches them to their outlines (lines in the face's colour).
bool stabilityActive = false;
static uint8_t stabilityObject[8];
static uint32_t stabilityFaces = 0;     // bit i set: face i is red (stable)
static bool stabilityPolygons = false;   // T: the faces as polygons (the cross) or as lines only; they START as lines (FUN_00447f10 0x44816a: polygon type 0xe; T at 0x5274c9 switches 0xe <-> 2)
static int32_t stabilityMin[3], stabilityMax[3];

// Strategy Data runs one of the loops whose frame is FUN_00529370 (the flag page FUN_00525700, Stability FUN_00527370, the volume editor FUN_005277c0, the collector FUN_00526bf0, the pick loop
// FUN_00527540): only there Insert / Home zoom (0x5293a2 / 0x5293b0). The screen's own page 0 (FUN_00522980) and a kind's Edit view (its own loop) read neither (strategy-data.md S-57).
// The volume editor, the collector and the pick also run FROM a kind's Edit view (V; a Lift's positions FUN_0052b360 0x52b42c, a switch's, a mission's or a track's targets; every object line's pick
// FUN_00527540), so strategyEditFan is still set while they do: their loop is FUN_00529370's all the same (S-VOL-11, Drake 11-17; the collector and the pick, S-57, Bishop 11-18: before, the view's
// flag shut them out, so H / N, Insert / Home and the "View Distance" line did nothing there). Only the view's own loop, with none of them running, reads none of these.
bool StrategyInASubLoop()
{
	return OnStrategyScreen() && (volume.on || strategyFlagPage || stabilityActive || copyCollecting || strategyPick != 0 || !strategyPickField.empty());
}

std::string strategyMessage;          // an on-screen message of Strategy Data at (200, 100) (FUN_0057bd40(200, 100, 0, words)), gone after 700 ms (FUN_00529220 waits that long for a click or key)
ULONGLONG strategyMessageAt = 0;

void StrategyMessage(std::string const &words)
{
	strategyMessage = words;
	strategyMessageAt = GetTickCount64();
}

static bool OnAPlacementScreen();

// OBJECT PLACEMENT'S EXIT (0xa) AND SAVE (0xe) run every placed shape's save first (FUN_004d9af0 0x4d9d66 / 0x4d9eba: each object of the placement list, its +0xc = FUN_004e1f90; OP-130a), which also
// gives an object of Type "Placed light" its default light and takes a light off any other Type (light-closeout-frost.md TB-L2): simple_object_edit.h SimpleObject_SaveAll. A refusal is said and
// the Exit / Save goes on with the objects saved before it. Gives the refusal's words, for the Exit and the Save to put on the status line (AfterThePlacedSave); "" when there was none.
static std::string SaveEveryPlacedShape()
{
	if (!OnAPlacementScreen())
	{
		return std::string();
	}

	OpenLevelFile *const open = LevelObjects_OpenForEdit();

	if (!open || !open->Level())
	{
		return std::string();
	}

	unsigned const generation = open->Generation();
	size_t saved = 0, changed = 0;
	host::SimpleObjectResult const result = host::SimpleObject_SaveAll(open, &saved, &changed);

	if (open->Generation() != generation)
	{
		LoadTheObjectListAgain();
	}

	if (result == host::SimpleObjectResult::Done)
	{
		return std::string();
	}

	std::string const refused = std::string("The placed objects' save stopped after ") + std::to_string(saved) + ": " + host::SimpleObjectWords(result);

	LogString(refused.c_str());
	return refused;
}

// The status line's words after the Exit's or the Save's own save: a refusal of the placed objects' save first (SaveEveryPlacedShape), so it is seen even when the line is cut at
// the window's edge, then the save's own words (none when the Exit had nothing to save)
static std::string AfterThePlacedSave(std::string const &refused, std::string const &saved)
{
	return refused.empty() || saved.empty() ? refused + saved : refused + "; " + saved;
}

// "SAVE CHANGES?" (save_changes_form.h; asked for on 2026-12-08): the form, in the dialogs' own letters, and what is done with its answer (kDialogOk Yes,
// kDialogNo No, anything else Cancel)
static void AskSaveChanges(host::SaveChangesWhen when, std::function<void(int32_t)> const &then)
{
	bool const ownLetters = PanelPass_HasMenuFont();
	int32_t const letterHeight = ownLetters ? PanelPass_MenuFontHeight() : kPanelPassLineHeight;

	host::Dialogs_Form(host::SaveChanges_Form(when, [](unsigned char letter) { return (int32_t)PanelPass_MenuWidth(letter); }, letterHeight),
		[then](int32_t answer, std::vector<host::DialogWidget> const &) { then(answer); });
}

void ExitTheMode()
{
	if (barScreen >= host::kIntengScreenCount || barScreen == host::kIntengHub)
	{
		return;
	}

	if (onTextureMap && TextureMergeHoldsTheExit())
	{
		return;   // Texture Map's Merge asks its save question first (texture_submodes.cpp)
	}

	// THE VIDEO SCREEN'S EXIT (video_mode_screen.h): it touches no level, so nothing is saved and no camera slot is said: the hub, as Shape Morph's Exit (its leaving lets go of
	// the video: OnScreenChanged)
	if (host::VideoModeScreen_Is(barScreen))
	{
		if (host::VideoModeScreen_HoldTheLeave([]() { ExitTheMode(); }))
		{
			return;   // a film being saved: asked first, and the exit goes ahead once it has ended (video_mode_screen.h)
		}

		LeaveTheMode("", false);
		return;
	}

	// THE SHAPE MODE SCREEN'S EXIT (shape_mode.h): Apply and Remove are the only things in it that write the level, so nothing is saved and no camera slot is said; it goes back to Object Placement when it was entered from there.
	// CUT PIECES NOT APPLIED are asked about first (shape_mode_window.h: Apply, Leave out, Go back): leaving threw them away and said "nothing was changed"
	if (host::ShapeModeScreen_Is(barScreen))
	{
		static bool leaveAnswered = false;

		if (!leaveAnswered && host::ShapeMode_HasUnapplied())
		{
			host::ShapeModeWindow_AskUnapplied(host::ShapeModeWhen::LeavingShapeMode, [](bool go)
			{
				if (go)
				{
					leaveAnswered = true;
					ExitTheMode();
					leaveAnswered = false;
				}
			});
			return;
		}

		bool const back = host::ShapeMode_CameFromPlacement();
		host::Selected const was = host::Selection_Get();   // LeaveTheMode clears the selection (as every mode's Exit does): the object is selected again, so Object Placement is as it was left

		static std::string exitWords;   // the status line keeps a pointer to its words, so they live here (never a temporary)

		exitWords = host::ShapeMode_ExitWords();
		LeaveTheMode(exitWords.c_str(), false, back ? ScreenOfTable("0x5e51b8") : host::kIntengHub);

		if (back && was.kind == host::SelectedKind::Object)
		{
			host::Selection_Set(was);
		}

		return;
	}

	// OP-6: Object Placement's Exit saves every object (its block's place): the places Gravity moved them go into the level first, then every placed shape is saved
	PlacementGravityFlush();
	std::string const placedRefused = SaveEveryPlacedShape();   // "" on every screen but Object Placement's two, so the Strategy Data and Shape Morph ways out below never have one

	bool const strategy = strcmp(host::kIntengScreens[barScreen].name, "Strategy Data") == 0;
	// Hierarchy: inteng's Exit (FUN_004888d0 0x488967) saves when the hierarchy code marked the file changed (DAT_00637134): ours, the model differing from its last save
	bool const hierarchyChanged = IsTheHierarchyScreen(barScreen) && hierarchyModelOpen && hierarchyModelFile.Generation() != hierarchyModelSavedGeneration;
	// Strategy Data: ONLY its own mark (FUN_00524d00 0x524d1d: DAT_00914950, W-3): a change carried in from Object Placement is not asked about, and the mode's Exit writes nothing
	// silently (FUN_00524d80 calls no FUN_004719e0). The other modes: the level changed since the last save (their Exits write the level).
	bool const changed = strategy ? StrategyChanged() : (LevelChangedSinceSave() || hierarchyChanged);

	// THE FLAG PAGE'S EXIT (strategy-data.md S-14, FUN_00525700 0x5267cd-0x526845): the bar's page 0 (+0x18(0)), every listed module's red off and the list freed, the flag view STOPPED
	// (FUN_0052f680(0): DAT_00914944 = 0, nothing coloured for a flag) and F / Shift + F's commands DAT_00914948 / DAT_0091494c = 0; back on the screen, not out of Strategy Data
	if (strategy && strategyFlagPage)
	{
		strategyFlagPage = false;
		host::Selection_Clear();   // the loop's list goes with it
		strategyViewBit = 0;       // S-14: FUN_0052f680(0) 0x526831
		strategyViewAdd = 0;       // S-14: 0x52683f / 0x526845
		EditorBar_SetPage(0);

		if (!LoadTheMenus())
		{
			LogString("menus: the Strategy Data bars couldn't be made, so the editor closed");
			running = false;
			bRunning = false;
		}

		statusWords = "Strategy Data";
		return;
	}

	// Shape Morph's Exit (FUN_004ca190, command 10): the menu object and the mode's state are let go (FUN_004ca170) and the hub is shown: no save, no camera slot
	if (strcmp(host::kIntengScreens[barScreen].name, "Shape Morph") == 0)
	{
		LeaveTheMode("", false);
		return;
	}

	if (strategy && changed)
	{
		memset(keyDown, 0, sizeof(keyDown));
		ConfirmAs(kPromptExitSave, "Would you like to save first?");   // 0x5edd8c, FUN_00474a40: Yes / No
		return;
	}

	// SAVE CHANGES? (save_changes_form.h): Sky Map asks before it is left with changes not saved, in place of saving them unasked as the other modes'
	// Exits do (its edits are a night's work on the star system: it was asked for). Yes saves as an Exit does, No leaves without saving
	// (the changes stay in the editor: closing it asks again), Cancel stays
	if (host::SkyMapScreen_Is(barScreen) && changed)
	{
		memset(keyDown, 0, sizeof(keyDown));
		AskSaveChanges(host::SaveChangesWhen::LeavingSkyMap, [placedRefused](int32_t answer)
		{
			if (answer == host::kDialogOk)
			{
				SaveTheCopy();
				LeaveTheMode(AfterThePlacedSave(placedRefused, savedWords).c_str(), true, host::kIntengHub);
			}
			else if (answer == host::kDialogNo)
			{
				OpenLevelFile *const open = LevelObjects_OpenForEdit();

				declinedChanges = open ? open->Changes() : ~0u;
				LeaveTheMode("Sky Map left: its changes are not saved (closing the editor asks again)", true, host::kIntengHub);
			}
			else
			{
				statusWords = "Sky Map stays open: its changes are not saved yet";
			}
		});
		return;
	}

	bool const back = strategy && strategyFromPlacement;

	if (changed && !strategy)
	{
		SaveTheCopy();
		LeaveTheMode(AfterThePlacedSave(placedRefused, savedWords).c_str(), !back, back ? ScreenOfTable("0x5e51b8") : host::kIntengHub);
		return;
	}

	LeaveTheMode(placedRefused.c_str(), !back, back ? ScreenOfTable("0x5e51b8") : host::kIntengHub);
}

// "Would you like to save first?": yes saves a copy and leaves, no leaves, anything else stays
static void RunExitSavePrompt(std::string const &typed)
{
	std::string lower;

	for (char ch : typed)
	{
		lower += (char)tolower((unsigned char)ch);
	}

	bool const back = strategyFromPlacement;   // only Strategy Data asks
	size_t const target = back ? ScreenOfTable("0x5e51b8") : host::kIntengHub;

	if (lower == "yes" || lower == "y")
	{
		StrategySave();   // FUN_00524d00: Yes -> FUN_005282d0 (the Links made again, S-K61-3)
		LeaveTheMode(savedWords.c_str(), !back, target);
	}
	else if (lower == "no" || lower == "n")
	{
		LeaveTheMode("not saved", !back, target);
	}
	else
	{
		statusWords = "Strategy Data stays open: Exit asks \"Would you like to save first?\" and takes yes or no";
	}
}

// Move rel. to poly (0x51, inteng FUN_00564b60 + FUN_005633e0): the item waits for a click on a polygon of ANOTHER object (the right button gives it up), then asks the distance
// from the polygon in metres in inteng's number window, its start the last distance used, and puts the mover there (move_rel_poly_edit.h): the flying object, or the camera (StartMoveRelPoly).
extern double local_scale;   // the level's scale, as the game's loader left it (chunk_load.cpp:63)

// The object of the level file that a module of the game is (polygon_items.h PolygonItems_ModuleObject): by the name and the world place the game keeps for the module
bool ModuleObject(OpenLevelFile *open, int32_t moduleIndex, uint8_t id[8])
{
	std::string name;
	int32_t world[3];

	return open && open->Level() && LevelView_ModuleName(moduleIndex, &name) && LevelView_ModuleWorld(moduleIndex, world) &&
		host::PolygonItems_ModuleObject(open->Level(), name.c_str(), world, local_scale > 0.0 ? local_scale : 1.0, id);
}

static const int32_t kClickMoveRelPoly = 0x51;
bool moveRelWaiting = false;
static bool parentWaiting = false;   // Q's "Click on parent for generator" is waiting (OP-90): a right press gives it up with nothing changed
static uint8_t moveRelMover[8];
static uint8_t moveRelTarget[8];
static int32_t moveRelPolygon = -1;
static int32_t moveRelHit[3];
static int32_t moveRelLastDistance = 0;   // inteng keeps the last distance and offers it again (FUN_00564b60)

// WHAT MOVES (OP-42; listing-all-3 0x4da1d5-0x4da214, read by Vasquez 11-17): the current object when it is FLYING and the camera is not linked to it (DAT_008f4f44, DAT_005e78bc == 0: FUN_00564b60 of its
// block); otherwise the CAMERA's own block (DAT_00962304 +0x68): the VIEW goes to the polygon. No selection is needed. (Until 11-17 ours moved the selected object in the file, flying or not.)
static int moveRelMoverKind = 0;   // 1: the flying object (its live pose; the file gets it when the flight stops, as inteng's block); 2: the camera
static bool PlacementFlyIsTheMover(uint8_t id[8]);                            // defined with the fly's state
static void PlacementFlyTakePose(int32_t const world[3], float const turn[4]);   // defined with the fly's state
static std::string AcousticShown(float value);
static bool AcousticTyped(std::string const &typed, float *value);

static void StartMoveRelPoly()
{
	moveRelMoverKind = PlacementFlyIsTheMover(moveRelMover) ? 1 : 2;

	if (moveRelMoverKind == 2)
	{
		memset(moveRelMover, 0, sizeof(moveRelMover));
	}

	// FUN_00564b60 0x564ba2-0x564bb0: "Move relative to which poly" at (200, 100) while it waits (drawn with the frame's text: MoveRelPolyWaitingLine)
	moveRelWaiting = host::ClickMode_Start(kClickMoveRelPoly, host::ClickWants::Polygon, "Move relative to which poly");

	if (!moveRelWaiting)
	{
		statusWords = "That command can't wait for a click";
	}
}

// FUN_00564b60 0x564c5d-0x564ca0, the window's Ok: the typed metres read as FUN_00474a10 reads them (sscanf "%f"), times 100000.0 (the float at 0x5ac9a0) and cut toward 0 (__ftol): the distance,
// kept as the next one offered (DAT_00914d2c); then FUN_005633e0's place and matrix put on the mover. INTENG BUG, FIXED (as Acoustic Mode's reverb): a word that is no number left FUN_00474a10's
// float unset (the window's own address), so inteng moved to a garbage distance; here it does nothing.
static void MoveRelPolyAnswer(std::string const &typed)
{
	float metres = 0.0f;

	if (!AcousticTyped(typed, &metres) || !(fabs((double)metres * 100000.0) < 2147483647.0))
	{
		return;
	}

	int32_t const distance = (int32_t)((double)metres * 100000.0);   // a float times a float, held by the x87 in more bits: the double gives the same product
	OpenLevelFile *const open = LevelObjects_OpenForEdit();

	moveRelLastDistance = distance;

	if (!open || !open->Level())
	{
		return;
	}

	int32_t place[3], matrix[9];
	std::string why;
	host::MoveRelPolyEditResult const result = host::MoveRelPolyEdit_Pose(open, open->Level(), moveRelTarget, moveRelPolygon, distance, moveRelHit, local_scale > 0.0 ? local_scale : 1.0,
		place, matrix, &why);

	if (result != host::MoveRelPolyEditResult::Done)
	{
		Answer(std::string("Not moved: ") + host::MoveRelPolyEdit_Words(result));
		return;
	}

	int32_t const world[3] = { place[0] / 100, place[1] / 100, place[2] / 100 };   // inteng's unit (1e-5 m) to the game's millimetres, cut toward 0

	if (moveRelMoverKind == 1)
	{
		float turn[4];

		host::MoveRelPolyEdit_MatrixToTurn(matrix, turn);
		PlacementFlyTakePose(world, turn);
	}
	else if (theCamera)
	{
		host::CameraFileSlot slot;

		memcpy(slot.place, world, sizeof(slot.place));
		memcpy(slot.matrix, matrix, sizeof(slot.matrix));
		*theCamera = CameraOfFileSlot(slot);   // the camera's block +0x38 and +0x10, as a camera position is kept (camera_file.h)
	}
}

// The click that names the polygon: the object under it, then which of the object's FILE polygons the click's line meets (file_pick.h), then the prompt for the distance
static void MoveRelPolyClicked(host::PickReport const &report)
{
	moveRelWaiting = false;

	OpenLevelFile *const open = LevelObjects_OpenForEdit();

	if (!open || !open->Level() || !theCamera || !report.hasHit)
	{
		statusWords = "Move rel. to poly: nothing to measure from";
		return;
	}

	uint8_t target[8];
	if (report.found == host::PickFound::Object)
	{
		memcpy(target, report.objectId, 8);
	}
	else if (!ModuleObject(open, report.moduleIndex, target))
	{
		statusWords = "Move rel. to poly: the level file has no single object for that module";
		moveRelWaiting = host::ClickMode_Start(kClickMoveRelPoly, host::ClickWants::Polygon, "Move relative to which poly");
		return;
	}

	if (moveRelMoverKind == 1 && memcmp(target, moveRelMover, 8) == 0)
	{
		// the moving block's own polygon ENDS it, nothing moved (0x564c12-0x564c1c -> 0x564ce2)
		return;
	}

	// the click's line in FILE units: from the camera through the point the game's pick hit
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
		statusWords = "Move relative to which poly: no polygon of that object under the click - click again";
		moveRelWaiting = host::ClickMode_Start(kClickMoveRelPoly, host::ClickWants::Polygon, "Move relative to which poly");
		return;
	}

	memcpy(moveRelTarget, target, 8);
	moveRelPolygon = hit.polygon;
	memcpy(moveRelHit, hit.point, sizeof(moveRelHit));

	// 0x564c22-0x564c53: FUN_004747f0's window "distance to move from the poly in metres :" (0x6013e0), its start the last distance x 1e-5 as a float (0x5ac358); FUN_0057c800, answer 3 is Ok
	DialogLine(std::string(), "distance to move from the poly in metres :", AcousticShown((float)((double)moveRelLastDistance * 1e-05)), 200, 0x12, [](std::string const &typed)
	{
		MoveRelPolyAnswer(typed);
	});
}

// Module Linking > Show All (0xca, FUN_004c1a90 0x4c1eda-0x4c2158): every module that has an object is painted by its polygon figure (module_poly_count.h: its own polygons plus those of the modules its
// VMDARRAY lists): green 0x00ff00 below 1200, blue 0x0000ff 1200 to 1499, orange 0xff7f00 1500 to 1999, RED 0xff0000 2000 and up (0x4c207b: 0xfa + 0xfeff06; inteng's own legend says "2000+(Quads) RED"),
// white when it has no MODULEDT or no VMDARRAY (the colours are 0xRRGGBB as the tree's are: the base blue 0x0000ff, a link yellow 0xffff00, as the manual says). NAMED: inteng REPAINTS the shape's
// polygons in that colour, here the colour is the editor's half see-through tint over the level. On Module Linking the screen is then HELD until Escape or a mouse button (showAllHeld, row ML-M-3).
// everyFigure: Object Placement's Show Polygon Counts (OP-48): FUN_004d5e60 counts a module's own polygons and adds those of its VMDARRAY only when it has a MODULEDT, so a module with no link data
// is painted by its own figure there, never white (white for "no data" is Module Linking's Show All rule)
static void ShowAllTheModules(bool everyFigure = false)
{
	OpenLevelFile *const open = LevelObjects_OpenForEdit();

	if (!open || !open->Level())
	{
		statusWords = "Show All: no level is open";
		return;
	}

	showAllModules.clear();
	showAllColours.clear();
	showAllHeld = OnModuleLinkingScreen();   // DAT_0070439c = 1 (0x4c214a); Object Placement's Show Polygon Counts uses the paint without the hold

	size_t byColour[5] = { 0, 0, 0, 0, 0 };

	for (int32_t m = 0; m < LevelView_ModuleCount(); m++)
	{
		uint8_t id[8];
		int32_t count = 0;
		bool figure = false;

		if (!ModuleObject(open, m, id) || !host::ModulePolyCount_Of(open, open->Level(), id, &count, &figure))
		{
			continue;
		}

		showAllModules.push_back(m);
		figure = figure || everyFigure;
		showAllColours.push_back(host::ModulePolyCount_Colour(figure, count));
		byColour[!figure ? 4 : count >= 2000 ? 3 : count >= 1500 ? 2 : count >= 1200 ? 1 : 0]++;
	}

	static std::string words;

	words = std::string(everyFigure ? "Show Polygon Counts: on: " : "Show All: ") + std::to_string(showAllModules.size()) + " modules painted by polygon count: " + std::to_string(byColour[0]) + " green (under 1200), " + std::to_string(byColour[1]) +
		" blue (1200 up), " + std::to_string(byColour[2]) + " orange (1500 up), " + std::to_string(byColour[3]) + " red (2000 up), " + std::to_string(byColour[4]) + " white (no data)";
	statusWords = words.c_str();
}

// Object Placement > Misc > Show Polygon Counts (0x5a, FUN_004d9af0 0x4d9f96-0x4da05f): flips DAT_008f4f5c, then every loaded module that is a module (flag 0x200) is painted by its polygon count (FUN_004d5e60;
// under 1200, 1200 to 1499, 1500 to 1999, 2000 and up: the same figure and colours as Module Linking's Show All) or, flipped off, painted as it was (FUN_0046dbf0). NAMED: the editor's tint over the level
// as in Show All (inteng ORs the figure's bits into the module shape's items for the renderer: the same colours); a module with no link data is painted by its own figure (ShowAllTheModules(true)).
bool placementPolyCounts = false;

static void PlacementPolyCountsToggle()
{
	placementPolyCounts = !placementPolyCounts;

	if (placementPolyCounts)
	{
		ShowAllTheModules(true);   // its words: "Show Polygon Counts: on: N modules painted by polygon count: ..."
	}
	else
	{
		showAllModules.clear();
		showAllColours.clear();
		LevelView_SetModuleTints(nullptr, nullptr, 0);
		statusWords = "Show Polygon Counts: off";
	}
}

// Construction > Mode > Texture Map (0x46, inteng FUN_00544510 starts it, FUN_0054bfd0 leaves it; p11-shape-handlers.md sections 51-54). WHAT IS DONE so far: the mode is a
// screen of its own ("Texture Map", a stand-in menu until its code-built menus are paired); entering it draws the level as Polygon (inteng's start sets its draw mode 2) and
// leaving puts the draw mode back; a LEFT click selects a polygon and SHIFT+left click deselects it, L deselects all (inteng's own words for the mouse, section 52). The texture
// commands themselves (flips, wrap, tile, rotate, apply) are not wired yet.
// NAMED DEVIATIONS: (1) inteng's start first checks that the level's textures are loaded (FUN_00544110) and goes back to Construction when one failed; here the game's own loader has
// the textures and there is no such check. (2) inteng selects the game's split triangles of a quad (Q switches to whole quads); here a click selects the FILE polygon whole (file_pick.h,
// the polygon the level file names), which is what the texture model edits (uv_edit.h). (3) The selection is not drawn in the view yet (inteng recolours the polygon): the status line
// says what was selected; the highlight waits for an editor-only AvPx hook. (4) The click picks the nearest polygon of the object the game's pick found, not inteng's nearest over every
// object (FUN_00559750 mode B).
bool onTextureMap = false;

// THE SKY BEHIND THE EDITING VIEWS (asked 2026-12-14: "I want to be able to see the sky outside from inside the ship's rif in other modes so I
// can better place lights and objects and strategies", his pick "Lit + textured", and "Not in heirarchy mode"): Light Sourcing, Object
// Placement, Strategy Data with its flag views, and Texture Map. The wireframe modes draw no surfaces to see it past
static bool EditingViewShowsSky()
{
	if (!host::AvPx_Shown())
	{
		return false;   // AvPx=0 (avpx_switch.h): the game draws its sky as it always has, in its sky rooms only
	}

	if (onTextureMap)
	{
		return true;
	}

	if (barScreen >= host::kIntengScreenCount)
	{
		return false;
	}

	char const *const name = host::kIntengScreens[barScreen].name;

	return strncmp(name, "Light Sourcing", 14) == 0 || strcmp(name, "Object Placement") == 0 || OnStrategyScreen();
}
static host::DrawMode textureMapSavedMode = host::DrawMode::Polygon;


std::vector<TexturePolygon> texturePolygons;
std::string textureWords;   // kept here so statusWords can point at it

void ShowTheTexturePolygons();
void TextureForEveryShape(OpenLevelFile *open, std::function<void(uint8_t const *id, bool isModule, int32_t moduleIndex)> const &each);
int texturePlaneMode = 0;   // 0 = none; 1 = the next click names the plane for WRAP; 2 = for TILE
size_t TextureSelectedIndex(uint8_t const *id, int32_t polygon);
bool TextureSelectPolygon(uint8_t const *id, bool isModule, int32_t moduleIndex, int32_t polygon, bool select);
uint32_t textureFlagViewMask = 0;
size_t textureFlagViewCount = 0;   // how many polygons the last Flags > View found
bool TexturePolyMarkedForSplit(uint8_t const *id, int32_t polygon);
bool textureViewAnimated = false;

bool IsTheTextureMapScreen(size_t screen)
{
	return screen < host::kIntengScreenCount && strcmp(host::kIntengScreens[screen].name, "Texture Map") == 0;
}

void TextureModeStateReset();   // the mode's held states (reassess/mode-entry-exit-frost.md TM-E1 / TM-X2), defined with them below
void TextureLeaveQuestion();   // FUN_0055c070(1): the question when the mode is left (texture_map_screen.cpp)

static void EnterTextureMap()
{
	if (onTextureMap)
	{
		return;
	}

	onTextureMap = true;
	TextureModeStateReset();   // FUN_00544510 0x544551: the selection mode DAT_00914d9c = 0 on every entry (TM-E1)
	if (ViewToggles_Now().headlight) ViewToggles_UseNow(host::ViewToggle::Headlight);   // 0x54bd9b: the headlight off at every entry (DAT_00962308 +0x84 = 0); Ctrl+B (0x13e) turns it on again
	textureMapSavedMode = ViewToggles_Now().drawMode;
	texturePolygons.clear();
	ShowTheTexturePolygons();

	if (textureMapSavedMode != host::DrawMode::Polygon)
	{
		ViewToggles_UseNow(host::ViewToggle::Polygon);
	}

	statusWords = "Texture Map: left click selects a polygon, Shift+left click deselects it, L deselects all";
}

void LeaveTextureMap()
{
	if (!onTextureMap)
	{
		return;
	}

	TextureMergeLeave();   // Merge (sub-mode 2) lets its view and picks go (texture_submodes.cpp)
	TextureMultiLeave();   // the multiple node mode (sub-mode 3) is left first (FUN_005604f0, texture_submodes.cpp)

	onTextureMap = false;
	TextureWrapPolygons(texturePolygons);   // FUN_0054bfd0 0x54c0af: FUN_0056e0a0 brings each selected polygon onto its picture as it clears the list (texture_shared.h)
	texturePolygons.clear();   // FUN_0054bfd0 "delete poly list": DAT_00914dcc freed (TM-X2)
	TextureLeaveQuestion();   // 0x54c0d6: FUN_0055c070(1) asks to save; Yes saves, then takes the flagged polygons out (FUN_00563d90); No drops them
	TextureModeStateReset();   // FUN_0054bfd0 frees the rest of the mode (TM-X2)
	ShowTheTexturePolygons();

	switch (textureMapSavedMode)
	{
		case host::DrawMode::Polyline:
			ViewToggles_UseNow(host::ViewToggle::Polyline);
			break;
		case host::DrawMode::FilledPolyline:
			ViewToggles_UseNow(host::ViewToggle::FilledPolyline);
			break;
		case host::DrawMode::WireTextured:
			ViewToggles_UseNow(host::ViewToggle::WireTextured);
			break;
		default:
			break;   // it was Polygon already
	}
}

// The selected polygons drawn in the view: each file polygon is turned into the game's item of the same shape (polygon_items.h: a pair the loader joined into a quad is one item for
// both of its file polygons), and the view draws those items again in yellow. A shape the map is refused for (hostile merge data, a shape the game has not loaded) is not drawn and
// is counted; the selection itself is kept.
size_t textureShapesNotDrawn = 0;

void ShowTheTexturePolygons()
{
	textureShapesNotDrawn = 0;

	OpenLevelFile *const open = LevelObjects_OpenForEdit();
	std::vector<LevelViewHighlight> shown;

	if (!open || !open->Level())
	{
		LevelView_SetHighlightedItems(nullptr, 0);
		return;
	}

	std::vector<bool> done(texturePolygons.size(), false);

	for (size_t first = 0; first < texturePolygons.size(); first++)
	{
		if (done[first])
		{
			continue;
		}

		// every selected polygon of this one's shape, worked out together
		TexturePolygon const &lead = texturePolygons[first];
		LevelViewShapeOf shape = {};

		shape.isModule = lead.isModule;
		shape.moduleIndex = lead.moduleIndex;
		memcpy(shape.objectId, lead.id, 8);

		model::ShapeModel model;
		std::string why;
		std::vector<uint8_t> corners;
		std::vector<int32_t> numbers, toItem, firstFile;
		bool hasMerge = false;

		bool const worked = host::ShapeEdit_Read(open->Level(), open, lead.id, &model, nullptr, &why) == host::ShapeEditResult::Done && LevelView_ItemCorners(shape, &corners) &&
			host::PolygonItems_ReadMergeData(open, open->Level(), lead.id, &numbers, &hasMerge) &&
			host::PolygonItems_Map(hasMerge ? numbers.data() : nullptr, numbers.size(), model.polygons.size(), corners.data(), corners.size(), &toItem, &firstFile) == host::PolygonItemResult::Ok;

		for (size_t i = first; i < texturePolygons.size(); i++)
		{
			TexturePolygon const &one = texturePolygons[i];

			if (done[i] || one.isModule != lead.isModule || one.moduleIndex != lead.moduleIndex || memcmp(one.id, lead.id, 8) != 0)
			{
				continue;
			}

			done[i] = true;

			if (worked && one.polygon >= 0 && (size_t)one.polygon < toItem.size() && shown.size() < kLevelViewMostHighlighted && !TexturePolygonOutlineOff(one))   // (I, 0x105: hidden)
			{
				LevelViewHighlight item;

				item.shape = shape;
				item.item = toItem[(size_t)one.polygon];
				shown.push_back(item);
			}
		}

		if (!worked)
		{
			textureShapesNotDrawn++;
		}
	}

	// Flags > View: the polygons that have the viewed flag (or an animation) are drawn in the highlight too
	textureFlagViewCount = 0;

	if (textureFlagViewMask != 0 || textureViewAnimated)
	{
		TextureForEveryShape(open, [&](uint8_t const *id, bool isModule, int32_t moduleIndex)
		{
			model::ShapeModel model;
			std::string why;
			std::vector<uint8_t> corners;
			std::vector<int32_t> numbers, toItem, firstFile;
			bool hasMerge = false;
			LevelViewShapeOf shape = {};

			shape.isModule = isModule;
			shape.moduleIndex = moduleIndex;
			memcpy(shape.objectId, id, 8);

			if (host::ShapeEdit_Read(open->Level(), open, id, &model, nullptr, &why) != host::ShapeEditResult::Done || !LevelView_ItemCorners(shape, &corners) || !host::PolygonItems_ReadMergeData(open, open->Level(), id, &numbers, &hasMerge) ||
				host::PolygonItems_Map(hasMerge ? numbers.data() : nullptr, numbers.size(), model.polygons.size(), corners.data(), corners.size(), &toItem, &firstFile) != host::PolygonItemResult::Ok)
			{
				return;
			}

			std::set<int32_t> animated;

			if (textureViewAnimated)
			{
				int32_t number = 0;
				model::TextureAnim anim;

				if (host::AnimEdit_Read(open, id, &number, &anim) == host::AnimEditResult::Done)
				{
					for (model::AnimPolygon const &record : anim.polygons)
					{
						animated.insert(record.polygon);
					}
				}
			}

			for (size_t p = 0; p < model.polygons.size() && p < toItem.size() && shown.size() < kLevelViewMostHighlighted; p++)
			{
				bool const take = textureViewAnimated ? animated.count((int32_t)p) != 0 : (((uint32_t)model.polygons[p].flags & textureFlagViewMask) != 0) || (textureFlagViewMask == 0x80000000u && TexturePolyMarkedForSplit(id, (int32_t)p));   // 0x80000000 is Split Object's mark (kept in the waiting list, not in the file)

				if (take)
				{
					LevelViewHighlight item;

					textureFlagViewCount++;
					item.shape = shape;
					item.item = toItem[p];
					shown.push_back(item);
				}
			}
		});
	}

	LevelView_SetHighlightedItems(shown.data(), shown.size());
}

// HIERARCHY VIEW (hierarchy_view.h): a model shown in front of the camera, and the keys that run it. The game draws a free object only inside a room the camera sees, so the place is the lowest and farthest one
// in front of the camera that is inside a room; AVP_HV_DIST and AVP_HV_DROP (millimetres) choose another, for finding a good one in a proof run.
std::string hierarchyWords;   // kept here so statusWords can point at it

int32_t hierarchyShownPlace[3] = { 0, 0, 0 };   // where the model was last put in the world (mm): the dummy object is drawn there

// WHERE THE MODEL IS DRAWN (inteng, traced: AvP-docs\engine\inteng\reassess\hierarchy-view-trace.md): at the world ORIGIN of the opened file with the identity turn (FUN_0047ef70 takes its base place from DAT_00637068 /
// DAT_0063706c / DAT_00637070, which nothing ever writes, and the matrix from the identity block DAT_005d45d0), the root section at the frame's own offset from it (FUN_00480bf0); a sequence that travels travels.
// The camera is not touched: no camera write is in the open path (FUN_0048b550, FUN_0048bc10) or in the per-frame step (FUN_00478850); it is the level's own camera (File > Open ends with FUN_00470550(10): slot 10, the origin,
// identity, looking +z, unless the file gives one). The earlier "in front of the camera, framed, played in place" was ours and is gone (Melanikus: "behaves EXACTLY").
bool ShowTheModelInFront(char const *model, char const *hierarchy, int sequence, int sub, int32_t place[3], std::string *why, int32_t seconds)
{
	place[0] = 0;
	place[1] = 0;
	place[2] = 0;
	hierarchyShownPlace[0] = 0;
	hierarchyShownPlace[1] = 0;
	hierarchyShownPlace[2] = 0;
	HierarchyView_SetInPlace(false, place);

	return HierarchyView_Show(model, hierarchy, sequence, sub, seconds, place, 0, why);
}

// Hierarchy mode's T, W, C and Y switches (inteng's help keys)
bool hierarchyText = true;
bool hierarchyWire = false;
bool hierarchyCameraRoot = false;
bool hierarchyPlayAll = false;   // Y, "Play commands affect all sequences" (the player's +0x88); Texture Map's + / - read it too
// V / Shift+V (vertex selection): the points of the attached object's shape as the attachment sees them (hierarchy space, mm), drawn at the model's place; clicks take the nearest one on the screen
std::vector<int32_t> hierarchySkin;
std::vector<int32_t> hierarchySkinFaces;   // its polygons (HierarchyEdit_SkinFaces): the vertex click must be on one of them (FUN_00485290, TB-2)
int hierarchyPickViewW = 0, hierarchyPickViewH = 0;   // the size of the view the last Hierarchy click was made in
bool hierarchyBones = false;   // B (command 0x5f, DAT_00637128): the box round the hierarchy's sections is shown (FUN_0047f4a0 makes it, FUN_0047f6fc hides it when off)
int hierarchyDetail = 0;   // U / I: the detail level shown (inteng's view +0x3c, 0 to 9; 0 the full shape): FUN_00477fb0 via the commands 0x41 / 0x42

// The Hierarchy view's words are NOT on the status line: inteng draws them over the view every frame (HierarchyTextLines below, FUN_004889d0 0x48a07a-0x48a96b). The old status words are gone.
void HierarchyStatus()
{
}

// THE HIERARCHY VIEW'S TEXT, as inteng draws it (FUN_004889d0 0x48a07a to 0x48a96b, every frame, FUN_0057b1b0(font, x, y, format, ...)): lines at x 0, y = 16 * row, the row starting at 3 and going down by one per line
// (the first, at 200, doesn't count). The order and the words are the exe's: "(Text off)" when T has turned the text off, then, as each applies, "Play commands affect all sequences" (x 200), "Vertex Selection Mode", Offset / Rel Quat
// of the selected section, "Platform speed %.3f m/s (%.3f)", "Poly Count %d", "Use Camera Root", "Detail level %d", "Detail distance %.3fm", "Current distance %.3fm", the main sequence's name, its flags (FUN_0047dc80:
// Upper / Lower Sequence, No Interpolation, 1/2 Frame Rate), the frame flags and sounds (FUN_00478bb0: "Flag %s at 3,7", "Sound %d at %d"; the names FUN_00478f00), "Key frame :%d" (FUN_004790a0), "Timer :%d" (the
// player's position, 0 to 65535: FUN_0047dbc0 adds the frame time to it while it runs and wraps it), "Seq. Time :%.1f sec" or "... sec  (%.1f)" with its OBASEQTM time, "(Saving Seq. Times)".
// NOT A GAP (Vasquez 11-17, hierarchy-closeout-frost.md TB-5): "Variant %d of %s" (0x48a0e0-0x48a124) is drawn only when FUN_0057aa00(4) says the game kind DAT_00915104 is 4, and AvP's inteng
// only ever sets it to 0 (FUN_0057a850 0x57a918): never in AvP. NAMED GAPS (not built, the lines are missing when they would show): the delta-state lines of the other game's mode; Poly Count shows 0 (the exe's hierarchy code only ever sets it to 0). The selected section's
// Offset / Rel Quat are the constants the exe's own code leaves in them (0 and the identity: FUN_0047ef70 writes them each frame); the order of the delta players' blocks is the game's list order (newest first).

std::vector<HierarchyTextLine> hierarchyTextNow;   // the lines of the frame being drawn (the state line says them as hierarchylines)
std::string screenTextNow;   // every screen's top-left text of the frame being drawn (view-state-table.md H-1, H-2), lines joined by '|' (the state line says it as screentext)
std::string pathLinesNow;    // the Path screen's drawn rows of the frame being drawn (FUN_004f9d10 0x4f9f70), lines joined by '|' (the state line says them as pathlines)
static void PlacementFrame();
static void PlacementFlyStop();
static void AcousticEnter();
static void AcousticLeave();
static void AcousticCommand(int32_t command);
static void AcousticClick(host::PickReport const &used, bool shift);
static void AcousticPointerFrame(int32_t viewWidth, int32_t viewHeight);
void AcousticTextLines(std::vector<HierarchyTextLine> *out);
static void SnapLiveEnd(bool keep);
// Acoustic Mode's state (the functions are after PickedModules)
std::vector<std::array<uint8_t, 8>> acousticPicks;   // the picked modules (inteng's list DAT_008f4af0), in pick order, by their objects' IDs
static int acousticPointerX = -1, acousticPointerY = -1;       // the pointer on the view, kept from the last move (FUN_00559720 picks under it every frame)
static bool acousticPointerOn = false;                          // a module is under the pointer: acousticPointerId
static uint8_t acousticPointerId[8];
void PlacementTextLines(std::vector<HierarchyTextLine> *out);
static void CurrentObjectTextLines(std::function<void(std::string const &)> const &put, bool trackEditing);
static model::AltLocations const *PlacementAltShown(OpenLevelFile *open, uint8_t const *id);


// TRACK EDITING DRAWS THIS (FUN_004d9af0's frame, FUN_0057b1b0 at x 0x10, y 16 x row; the rows count from 2: 0x4dc742-0x4dc79f): "View Distance :%d" (DAT_005fd678 over 500,000), "Num Objects :%d", the current
// object's lines (CurrentObjectTextLines, 0x4dc7be: T-4, 11-17), then the state's
// header ("Track Edit" in state 2, "Track Edit : Edit Section End" in 3, "Playing" in 4), "Section %d/%d" (the current section's number from 0 and the count: DAT_008f4b90 / DAT_008f4b7c, 0x4dcf86-0x4dcfac), "Has Sound"
// or "Has Sound (looped)" when the track has a middle sound (0x4dcfb1-0x4dcffe) and "Using pivot point" when the turn is about the pivot (0x4dd001-0x4dd029). NAMED GAPS: "Visible polygons %d" (inteng draws it with the
// polygon counts switch on), and the text drawn while an object flies (0x4dc6f9-0x4dc73f). Our field panel and status line are not drawn on these screens.
void TrackTextLines(std::vector<HierarchyTextLine> *out)
{
	out->clear();

	// T-4c, FIXED 11-18: in state 5 (Edit Pivot Point) FUN_004d9af0 calls FUN_004f3e30 and returns at 0x4d9b51, before every line below; FUN_004f3e30 (menu-reads-2.txt:9158-9235) draws a
	// cross in each of the three views and no text. So nothing here in that state (ours drew View Distance, Num Objects, the Section and "Using pivot point")
	if (!OnTheTrackScreen() || trackEd.state == host::TrackState::Off || trackEd.state == host::TrackState::PivotEdit)
	{
		return;
	}

	int32_t row = 2;

	auto put = [&](std::string const &text) { out->push_back({ 16, row++, text }); };

	put("View Distance :" + std::to_string((long long)(viewDistance / 500000)));
	put("Num Objects :" + std::to_string((unsigned long long)PlacementObjectCount()));   // the same global as Object Placement's (T-4b)

	// the current object's lines (0x4dc7be), then the state's header: inteng's line counter runs on, so the header comes after them (until 11-17 it was held at row 4)
	CurrentObjectTextLines(put, true);

	if (trackEd.state == host::TrackState::Playing)
	{
		put("Playing");
	}
	else if (trackEd.state == host::TrackState::EndEdit)
	{
		put("Track Edit : Edit Section End");
	}
	else if (trackEd.state == host::TrackState::Loaded)
	{
		put("Track Edit");
	}

	size_t const count = trackEd.working ? trackEd.working->track.sections.size() : 0;

	put("Section " + std::to_string((unsigned long long)trackEd.current) + "/" + std::to_string((unsigned long long)count));

	if (trackEd.working)
	{
		for (host::TrackSound const &sound : trackEd.working->sounds)
		{
			if (sound.index == 0)
			{
				put((sound.flags & 1) ? "Has Sound (looped)" : "Has Sound");
			}
		}
	}

	if (trackTurnAboutPivot)
	{
		put("Using pivot point");
	}
}

// WAYPOINT MODE DRAWS THIS AND NOTHING ELSE (FUN_0057b1b0 at x 0, y = 16 x row, the row counter DAT_0091bed0 starting at 2: AvP-docs/engine/inteng/reassess/waypoint.md finding 1): mode 0 (FUN_00583d00 0x58420f / 0x584239)
// "View Distance :%d" and, while an entry point is flown, "Moving Entry Point"; mode 1 (FUN_00584ee0 0x585562-0x58566f) "Waypoint :%d" (with a current waypoint), "Can Crawl", "Alien Mode" or "Ground Mode",
// "Highlight Alien Link" / "Highlight Deviation Link"; mode 2 (FUN_00585750 0x5862e8) "Centre Edit". Mode 3 draws no text. No status line, no field panel.
void WaypointTextLines(std::vector<HierarchyTextLine> *out)
{
	out->clear();

	if (barScreen >= host::kIntengScreenCount || strcmp(host::kIntengScreens[barScreen].name, "Waypoint") != 0)
	{
		return;
	}

	int32_t row = 2;

	auto put = [&](std::string const &text) { out->push_back({ 0, row++, text }); };

	if (waypointMode.Mode() == 0)
	{
		put("View Distance :" + std::to_string((long long)(viewDistance / 500000)));

		if (entryFlying)
		{
			put("Moving Entry Point");
		}
	}
	else if (waypointMode.Mode() == 1)
	{
		std::vector<host::WaypointRec> const &list = waypointMode.List();
		int32_t const at = waypointMode.CurrentWaypoint();

		if (at >= 0 && (size_t)at < list.size())
		{
			put("Waypoint :" + std::to_string((long long)at));

			if (list[(size_t)at].flags & 1)
			{
				put("Can Crawl");
			}
		}

		put(waypointMode.AlienList() ? "Alien Mode" : "Ground Mode");

		if (waypointMode.HighlightFlag() == host::kLinkAlien)
		{
			put("Highlight Alien Link");
		}

		if (waypointMode.HighlightFlag() == host::kLinkDeviation)
		{
			put("Highlight Deviation Link");
		}
	}
	else if (waypointMode.Mode() == 2)
	{
		std::vector<host::WaypointRec> const &list = waypointMode.List();
		int32_t const at = waypointMode.CurrentWaypoint();

		if (waypointMode.CentreEdit())
		{
			put("Centre Edit");
		}

		// FUN_00585750 0x58631e-0x58637a (W-5): the current box's size on each axis, "%d" (0x5d1268) of (max - min) / 100 of inteng's units: millimetres
		if (at >= 0 && (size_t)at < list.size())
		{
			double const scale = local_scale > 0.0 ? local_scale : 1.0;
			host::WaypointRec const &wp = list[(size_t)at];

			for (int axis = 0; axis < 3; axis++)
			{
				put(std::to_string((long long)(((double)wp.max[axis] - (double)wp.min[axis]) * scale)));
			}
		}
	}

	WaypointNames_Lines(out);   // ours (Vasquez 11-20): the modules' names, the owner: "I don't know module names" (waypoint_mouse.h)
}


// Object Placement's keys (inteng's help, AvP-docs/engine/inteng/inteng-help-keys.md): Backspace deselects, T text on and off, S split screen, D centre the split screen on the selected object, E edit the
// selected object, P duplicate it, V snap it to a vertex, Q set the particle generator's parent (click an object). Not on the Modern WASD layout's movement keys (S, D, F, R there move the camera).
// F (fly), L (collisions), X and B (while flying), R / Shift+R and C (the camera linked to the flying object) and Tab (Strategy) are below too; their rows and what still differs from inteng:
// reassess/object-placement.md section 8a (V-1..V-22). O, < and > and P-about-the-pivot belong to Track Editing.
static const int32_t kClickParentGenerator = 0x4e7;

static bool IsAMoveKey(WPARAM key)
{
	for (size_t m = 0; m < (size_t)EditorMove::Count; m++)
	{
		if (EditorActions_MoveKey((EditorMove)m) == (uint8_t)key)
		{
			return true;
		}
	}

	return false;
}

// R / Shift+R: "Toggle camera link to object" / "Camera link to object, with camera at centre of object", and C held: "Move camera relative to object (while camera linked)" (inteng's help). The camera
// keeps its place relative to the object (the selected one, else the current special object) as that moves; with Shift+R the camera is AT the object's centre; while C is held the camera moves freely and the
// place it holds relative to the object is taken again. NAMED: how inteng links (a chase of the object's block each frame) is not read; this keeps the offset.
bool PressTheBarItem(char const *words);
static bool Held(EditorMove move);
static FlyCamera cameraDrawn = { 0, 0, 0, 0, 0 };   // the camera as the last frame had it (the link takes its offset from it)
static bool cameraLinked = false;
static int32_t cameraLinkDistance = 0;     // the camera object's +0x7c: mm from the object's centre, back along the orbit's forward (inteng: 2 x the object's radius, or 0 with Shift+R: FUN_004d9af0 0x4dc3d8-0x4dc41e)
static int cameraOrbitPitch = 0;           // the camera object's +0x74 (hold C: numpad 8 / 2), 4096ths
static int cameraOrbitYaw = 0;             // its +0x78 (hold C: numpad 4 / 6)

// THE LINK LET GO (V-17): R again (0x4dc534-0x4dc593) and the fly's stop (FUN_004df090 0x4df11a-0x4df18b): the camera block takes the camera object's place and matrix, which ours already has (UpdateCameraLink
// puts the orbit's place and its angles in the camera each frame), and the orbit's angles are 0 again; R also makes the distance 0 (the stop leaves it: it is set again by the next R). NAMED: the camera keeps the
// orbit's view as its turn, look and roll in 4096ths (LevelView_AnglesOfMatrix), where inteng keeps the matrix itself.
static void PlacementCameraUnlink(bool byR)
{
	cameraLinked = false;
	cameraOrbitPitch = 0;
	cameraOrbitYaw = 0;

	if (byR)
	{
		cameraLinkDistance = 0;
	}

	LevelView_SetViewMatrix(nullptr);
}
// J (inteng's F): "Fly selected object" (FUN_004def60 = slot +0x48 of the current object, DAT_008f4f44): the object takes the camera's place as it moves, and the camera is let go of it when J is pressed again. The object
// keeps the offset from the camera it had when J was pressed; its place is written when J is pressed again (the editor draws no live copy of an ordinary object: a cube marks where it is meanwhile).
// THE FLY'S KEY, J: A NAMED DIFFERENCE FROM INTENG, whose key is F (its Object Placement Keys text, 0x5e853c: "F Fly selected object"; inteng_help.cpp keeps all but that line of
// inteng's words as they are). The owner, 2026-11-24, once F became the slide's flip (SurfaceFlipKey): "Put the old FLY on another key"; first H, but H is
// View Distance here (the held keys H and N are read every frame: keyDown['H'], below), so again, of the keys Object Placement leaves free in both key
// layouts, I, U and J (I and U are read only on Hierarchy mode's own screen, J and M only by Module Linking's and Adjacent's view pass), "J (Recommended)":
// next to H on the home row. In Modern WASD, F is the camera's down key, so Fly had no key there at all before.
static WPARAM const kFlyKey = 'J';
static bool flyOn = false;

bool PlacementIsFlying()
{
	return flyOn;
}

static bool flyIsSpecial = false;
static bool flyIsHierarchy = false;   // the flying object is a placed hierarchy (V-6: F flies its block +4; placement_hierarchy_fly.h)
static int flyHierarchy = -1;         // which (its place in placementHierarchies)
static bool linkedWasHierarchy = false;   // LinkedObjectWorldInFile's last answer was a placed hierarchy's
static uint8_t flyId[8];
static int32_t flyWorld[3] = { 0, 0, 0 };
// OP-110 / OP-111: the FLY SPEED. F puts it in the camera speed's place (DAT_005f071c = DAT_005e51b4, 2 at start, 0x4def60-0x4defc5), keeping the camera speed (DAT_008f4e88), so the speed keys change the fly
// speed while flying and the step of the movement keys is the engine's at that speed (OP-112: FUN_0053d7d0(speed x component, the frame time) >> 2, StepAtTheSpeed); the stop (FUN_004df090) remembers it for the
// next flight and gives the camera its speed back
static int flySpeedUnits = 2;
static int flyCameraSpeedKept = 6;
static host::SpecialKind flyKind = host::SpecialKind::Generator;   // the flying special object (the current one when F was pressed)
static size_t flyNumber = 0;
static int flyTurnAcc[3] = { 0, 0, 0 };      // how far the turn keys have turned the flying object since F: turn, look and roll, in 4096ths of a turn
// THE FLOWN OBJECT'S GLIDE (A-5, OP-112): inteng gives the flown object the camera's own mover (FUN_0053db40, strategy slot 2 at 0x4df0b7; the camera gets slot 0), so the object's block +0x168 glides it as
// the camera's glides the camera: Shift+A / Shift+Z add or take 100000 a frame, any plain move key or Space stops it, and it carries the object along its own forward axis by glide x the frame's time (MoveTheFlyingObject).
// Neither the start (FUN_004df090 0x4df0b1-0x4df0fb) nor the stop (0x4df104-0x4df1c7) touches +0x168, so an object let go while it glides glides on when it is flown again. NAMED: inteng keeps it in the object's block,
// which lasts until the level is loaded again (the hub's entry, FUN_0046e700); ours keeps it by the object until Object Placement (with its Track and Acoustic pages) is left, which in inteng goes through the hub.
static int32_t flyGlide = 0;                         // the flying object's
static std::map<std::string, int32_t> flyGlides;     // every object flown since Object Placement was entered, by FlyGlideKey: its glide when it was let go
static double flyGlideCarry[3] = { 0.0, 0.0, 0.0 };  // the part of a millimetre the glide has not moved it yet

// Which object flies, as flyGlides keeps it: a special object by its kind and number, a placed one by its ID
static std::string FlyGlideKey()
{
	char key[40];

	if (flyIsHierarchy)
	{
		snprintf(key, sizeof(key), "hierarchy %d", flyHierarchy);
	}
	else if (flyIsSpecial)
	{
		snprintf(key, sizeof(key), "special %d %zu", (int)flyKind, flyNumber);
	}
	else
	{
		snprintf(key, sizeof(key), "object %02x%02x%02x%02x%02x%02x%02x%02x", flyId[0], flyId[1], flyId[2], flyId[3], flyId[4], flyId[5], flyId[6], flyId[7]);
	}

	return key;
}
// The ordinary object flies AS ITSELF (level_view.h LevelView_FlyBegin: a live copy of its display block, shared with Track Editing's end marker): its turn is the turn it had when F was pressed, turned with the camera
static bool flyReal = false;                 // the live copy is there (false: a cube marks the object)
// SNAP TO VERTEX, LIVE (OP-43): on (DAT_008f4f10); the moving object; its pose saved at the start (DAT_008f4b60.., DAT_008f4bb8..) and the one shown now (file units and the file's turn); the pointer;
// the view's height of the last frame (the help lines are placed from it)
static bool snapLive = false;
static uint8_t snapId[8];
static int32_t snapSavedPlace[3];
static float snapSavedTurn[4];
static int32_t snapNowPlace[3];
static float snapNowTurn[4];
static int snapPointerX = -1, snapPointerY = -1;
static int32_t snapViewHeight = 0;
static bool snapForTrack = false;   // T-3b: the live snap is Track Editing's, on the flying end marker (the marker's pose, not the object's record, is what it keeps)
static bool snapForSurface = false; // P3 placement mode (the owner's addition): the live loop puts the object on the surface under the pointer (surface_place.h), not on a vertex
// THE SLIDE ON A PLAYER START (Frost 2026-11-29; the owner: "the middle diamond does not work on player start (and because of it I cannot use G/F)"): a start isn't a placed object, so
// its slide reads and writes it through Movable (movable_special.cpp, SpecialObject_Write) and draws it where the slide has it as the gizmo's drag does (MovableLive_Show)
static bool snapSpecial = false;
static host::MovableRef snapRef;

// Whether the start the slide stands for is still the current object. Keys still work while a slide is held (Backspace lets the current object go, Delete takes it away, Find
// picks another), and a start's number is its place among the level's starts, so a slide whose start is no longer current is given up, never written onto another start
static bool SlidStartStillCurrent()
{
	return specialMode.haveCurrent && specialMode.kind == host::SpecialKind::PlayerStart && specialMode.ask == host::SpecialAsk::None && (int32_t)specialMode.number == snapRef.number;
}
static int32_t surfaceBoxMinWorld[3] = {}, surfaceBoxMaxWorld[3] = {};  // the object's box about its place, in the game's units, read at the start (its box less its place; Bishop 11-19)
static bool surfaceReleaseWaiting = false;   // P3 step 3: the centre ball was let go; the next frame casts at the release's pointer, then keeps (the pick needs a drawn frame)
static std::string surfaceLast;              // the harness's: what the last cast met (state line surfacelast)
static bool surfaceAlignUp = false;          // the owner's G while the centre ball is held (11-19): UP ("up to surface") instead of CLOSEST; every drag starts CLOSEST
static int surfaceAxis = -1;                 // the local axis CLOSEST last chose (surface_turn.h), kept near a tie (no flicker), kept while UP is on; -1 at each drag's start

// THE PICKER'S NEW OBJECT ATTACHED TO THE MOUSE (Drake 2026-11-24, the owner: "When I click the shape I want it gets "attached" to my mouse in placement "slide" mode (like I was
// clicking the middle white diamond) until I either click it (place it somewhere) or right click it (cancel)"; his answers: two clicks on a tile as before, and no name box,
// the editor's automatic name). The picker's object is made as today (construction_modes_screen.cpp, the same create path, typed placement's fields with it), then the centre
// ball's slide starts on it with NO button held: it follows the surface under the pointer. A left press puts it down where it shows. Anything else that ends the slide (a right
// press, Esc, a screen change, another snap) gives it up: the level is put back from the image taken before the object was made (OpenLevelFile::BuildLevel, then PutBackLevel),
// the same bytes, a shape brought in for it gone too, and the same CHANGED mark (Bishop's order: a level that wasn't changed is still not changed, so Exit saves nothing it
// wouldn't have before). Handled in SnapLiveEnd, so no way out of the slide leaves the object behind.
static bool attachedNew = false;              // the slide is on the picker's new object
static std::vector<char> attachedBefore;      // the level as the next save would have written it before the object was made (PlacementAttachKeep)
static bool attachedWasChanged = false;       // and whether it was changed since its last save then (LevelChangedSinceSave: the mark Exit's save reads)
static unsigned attachedSavedChanges = ~0u;   // and the count of the last save then (copySavedChanges): a save while it follows moves it, and the level put back is a change then
static host::Selected attachedSelection = {}; // what was selected then, and whether a special object was current (MakePlacedObjectCurrent lets it go)
static bool attachedSpecialCurrent = false;
static OpenLevelFile *attachedLevel = nullptr;  // the level it was made in, which swap of it (Generation) and its count of edits (Changes) once it was made: the level is put
static unsigned attachedGeneration = 0;         // back only while all three are the same, so another level, or an edit made while it follows, is never undone by a give-up
static unsigned attachedChanges = 0;
static std::string attachedName;              // the new object's name (its automatic one)
static std::string attachedPlacedAs;          // which game object it was made as (shape_identity.h ShapeIdentity_PlacedAsWords), and where its shape came from when brought in
static std::string attachedWords;             // the status line's words while it follows, and after

// WHILE IT FOLLOWS, NOTHING ELSE RUNS (Frost's SHOULD 1 on 4bd46a3c; the owner: "until I either click it ... or right click it"): a press on a panel (the menu bars, the
// object's card) and every command, a menu's or a key's (RunAction), are refused with these words, so no menu half-opens and no command (Exit, Save) ever sees the level
// with the new object where it was made. The camera still moves (its keys are not commands), and F, G and Esc are the slide's own. True when it refused.
static bool PlacementAttachRefuses()
{
	if (!(attachedNew && snapLive))
	{
		return false;
	}

	attachedWords = "Placing " + attachedName + ": put it down first (a left click in the view) or give it up (right click or Esc)";
	statusWords = attachedWords.c_str();
	return true;
}

bool PlacementFlyHoldsTheCopy()
{
	return (flyOn && flyReal) || snapLive;   // (the live snap shows the object as the same live copy)
}

bool TrackMarkerSnapping()
{
	return snapLive && snapForTrack;
}
static float flyStartQuat[4] = { 0, 0, 0, 1 };
static float flyTurnNow[4] = { 0, 0, 0, 1 };
// A-7 (OP-113): the flown object's own matrix (its block's +0x38, the game's ObMat), which the turn keys turn about its own axes each frame as inteng's mover does (MoveTheFlyingObject), and the part of
// a 4096th of each axis' turn not turned yet (the block's +0x1b8 / +0x1bc / +0x1c0, FUN_0053c6c0). The file's turn (flyTurnNow) is taken from the matrix when the object is let go.
static int32_t flyMatrix[9] = { 65536, 0, 0, 0, 65536, 0, 0, 0, 65536 };
static int flyTurnCarry[3] = { 0, 0, 0 };

// Move rel. to poly's mover (OP-42): the current object flies and the camera is not linked to it; its ID (a special object's: all 0)
static bool PlacementFlyIsTheMover(uint8_t id[8])
{
	if (!flyOn || cameraLinked)
	{
		return false;
	}

	if (flyReal)
	{
		memcpy(id, flyId, 8);
	}
	else
	{
		memset(id, 0, 8);
	}

	return true;
}

// The flying object put at a place (the game's millimetres) and turn (the file's four floats): its block, as FUN_005633e0 moves it; the file gets it when the flight stops (PlacementFlyStop)
static void PlacementFlyTakePose(int32_t const world[3], float const turn[4])
{
	if (!flyOn)
	{
		return;
	}

	// the place, a number at a time (as the fly's other copies of it): numbers, never text (Snyk took a memcpy here for an unterminated text)
	flyWorld[0] = world[0];
	flyWorld[1] = world[1];
	flyWorld[2] = world[2];

	if (flyReal)
	{
		memcpy(flyStartQuat, turn, sizeof(flyStartQuat));
		memcpy(flyTurnNow, turn, sizeof(flyTurnNow));
		flyTurnAcc[0] = flyTurnAcc[1] = flyTurnAcc[2] = 0;

		// the flown object's own matrix is its turn's (A-7: the frame draws the copy from flyMatrix, and the stop takes the file's turn from it)
		LevelView_MatrixOfTurn(turn, flyMatrix);
	}
}
// X: "Toggle movement relative to axes" and B: "Toggle bounding box increase" (FUN_004d9af0 0x4dc59f-0x4dc5f1, only while an object flies, DAT_005e78c4): X flips DAT_00914af8 ("Move Rel to Axes" in the flying
// object's text, FUN_004e9b10), read by the engine's key movement of the flying object (0x53e123: its movement keys then go along the world's axes, not the object's own); B widens the flying object's bounds
// by 2000 each way (FUN_004df1e0, and back with FUN_004df2d0, DAT_008f4f08, "Inc Bounding Box"), for its collisions. OURS: the switches and their words only (here the object takes the camera's place and flies
// through the level, as with L: Toggle collisions).
bool flyRelAxes = false;
bool flyIncBox = false;
// F in Track Editing's end edit (inteng flies the END MARKER OBJECT there, the same F as Object Placement's: state 3's frame code 0x4dc850-0x4dc9a1 copies the marker's place into the track's end): the 3D cursor,
// which is the marker here, takes the camera's place plus the offset it had when F was pressed; F again lets it go there; Finish End Pos Edit takes it.
bool trackFly = false;
// (trackFlyOffset is declared with trackFlyBase)
// L: "Toggle collisions" (V-7, OP-86; FUN_004d9af0 0x4dc124-0x4dc1db): a current object (DAT_008f4f3c), Gravity off (0x4dc133), state 0 or 3 (0x4dc14f), L (slot 0x4c): the CURRENT object's block
// gets +0x20c = 7, +0x5c ^= 0x2000 (set: it does NOT collide) and +0x60 |= 0x10000000. A mark of THAT object: "Colliding" (FUN_004df3c0 0x4df4ea flying; FUN_004e9b60 0x4e9bfc, a placed hierarchy) is
// its own. Every start of the mode clears every mark (0x4d847d); each frame with nothing current FUN_004dd2f0 (0x4dd343-0x4dd37c) clears it on the level objects (a rif object +0x154, a level shape,
// not +0x64 bit 0x1000000) that are within the view distance (the camera's distance to the block less its radius +0x100, under DAT_005fd678). Was: one switch for every object (Drake 11-17).
// NAMED: Gravity on clears it on the shapes of kinds 1-5 and 15 (FUN_004e3e30), which needs the objects' kinds (with OP-47's physics); Track Editing's markers and FUN_004f49f0's hidden shapes set
// it on blocks that are not level objects (0x4f03c2, 0x4f4be5); the radius here is half the object's drawn box's diagonal (inteng's +0x100, the shape's radius)
static std::set<std::string> placementNoCollide;   // the objects marked "not colliding": PlacementCurrentKey's keys

// The current object of Object Placement as a key (inteng's DAT_008f4f3c: the special object just made or found, a placed hierarchy, else the selected placed object); empty for none
static std::string PlacementCurrentKey()
{
	if (specialMode.haveCurrent)
	{
		return "special " + std::to_string((int)specialMode.kind) + " " + std::to_string(specialMode.number);
	}

	if (placedHierarchyCurrent >= 0)
	{
		return "hierarchy " + std::to_string(placedHierarchyCurrent);
	}

	uint8_t id[8];

	return SelectedObjectId(id) ? "object " + std::string((char const *)id, 8) : std::string();
}

// "Colliding" for the current object: its block's +0x5c bit 0x2000 is clear
static bool PlacementCurrentCollides()
{
	std::string const key = PlacementCurrentKey();

	return !key.empty() && placementNoCollide.count(key) == 0;
}

// EVERY CLICK WAIT GIVEN UP, by Esc or by any screen change (added 2026-12-12 for the AvP port; our rule, made with the fix that hides the gizmos while a
// click is waited for, as a wait left behind kept every gizmo hidden until a right click): Set Parent (AvPx)'s Pick, and a click-mode's wait (click_mode.h:
// V's Snap To Vertex on a special object, Q's generator parent, Move rel. to poly, Recentre object, inteng's click commands) with the flags its commands keep
// beside it. Nothing changes, and the status line says what was given up, as the right button's words do. False when nothing was waiting. Scroll Lock's pick
// is not one: inteng gives it up only with a button (RotationPickButton)
static bool GiveUpTheClickWaits()
{
	bool const picking = setParentPicking;
	std::string const command = host::ClickMode_CommandName();
	bool const waiting = host::ClickMode_Cancel();

	// the flags beside a click-mode's wait: each is cleared by its own click or its right button, and Esc used to leave Move rel. to poly's set (moveRelWaiting
	// keeps the gizmos hidden)
	setParentPicking = false;
	snapWaiting = false;
	moveRelWaiting = false;
	parentWaiting = false;

	if (!picking && !waiting)
	{
		return false;
	}

	static std::string givenUpWords;   // built here, before the line that sets them, never in a temporary (status_words.h copies them)

	givenUpWords = waiting ? command + ": given up, nothing changed" : std::string("Set Parent (AvPx): Pick given up, nothing changed");
	statusWords = givenUpWords.c_str();
	return true;
}

// EVERY SCREEN CHANGE, whoever makes it: a bar pick (the frame's screen change, RunAction) or a mode's own Exit or Tab (LeaveTheMode -> ShowTheScreen, which sets barScreen itself and so
// never reached the frame's screen change: the view gap Dietrich found, the lighting look Drake found, 11-17). Called once per change, with barScreen already the new one. A mode's own
// start and leave hooks go here, one line each. (Added 2026-11-17 by Drake: Bishop's ruling, a shared API, editor_shared.h.)
void OnScreenChanged(size_t was, size_t now)
{
	if (was == now)
	{
	return;
	}

	// a click wait left waiting is given up: its click would land on another screen's view, and no gizmo shows while one waits (GiveUpTheClickWaits)
	GiveUpTheClickWaits();

	if (!host::SkyMapScreen_Is(was) && host::SkyMapScreen_Is(now))
	{
		host::StarEdit_EnteredSkyMap(theCamera);   // the level's camera kept, the camera from above the system's middle (star_edit.h)
	}
	else if (host::SkyMapScreen_Is(was) && !host::SkyMapScreen_Is(now))
	{
		host::StarEdit_LeftSkyMap(theCamera);   // the level's camera given back, if the mode's Exit didn't already (star_edit.h)
	}

	host::ShapeMode_ScreenChanged(was, now, theCamera);   // Shape Mode entered (the level's camera kept) or left (given back, the shape let go): shape_mode.h

	if (!host::ShapeModeScreen_Is(was) && host::ShapeModeScreen_Is(now))
	{
		fieldsOpenedAt = 0;   // the object's field panel and the object list are put away: their fields would change the object from a screen that writes nothing
		listOpenedAt = 0;
		fieldsHaveKeys = false;
	}

	if (!host::ShapeModeScreen_Is(was) && host::ShapeModeScreen_Is(now) && !host::ShapeMode_Has())
	{
		shapeModeWords = host::ShapeMode_Words();
		statusWords = shapeModeWords.c_str();
	}

	host::VideoModeScreen_ScreenChanged(was, now);   // the Video screen entered (its preview's place) or left by any way (its video let go: video_mode_screen.h)
	host::BitmapEditScreen_ScreenChanged(was, now);  // Replace texture waiting for a dropped picture gives the wait up (bitmap_edit_screen.h)

	// Object Placement left (its Track Editing and Acoustic pages are its own): every flown object's glide is let go of, as inteng's are when the hub loads the level again (THE FLOWN OBJECT'S GLIDE),
	// and Gravity's places are written and its blocks given back. The Shape Chooser is the mode's own too: inteng comes back from it through its entry with DAT_008f4f38 = 1, which keeps Gravity
	// (0x4d83b3 skips 0x4d83fe) and loads no level, so the blocks stay where they fell (V-24; the chooser's screen runs no Gravity step, PlacementFrame)
	auto const placementFamily = [](size_t screen) {
		return screen < host::kIntengScreenCount && (strcmp(host::kIntengScreens[screen].name, "Object Placement") == 0 || strcmp(host::kIntengScreens[screen].name, "Placement mode 1 (sounds)") == 0 ||
			strcmp(host::kIntengScreens[screen].name, "Track Editing") == 0 || strcmp(host::kIntengScreens[screen].name, "Shape Chooser") == 0);
	};

	if (placementFamily(was) && !placementFamily(now))
	{
		PlacementGravityLeave();
		flyGlides.clear();
	}

	// Object Placement STARTED (V-24, OP-1): inteng's entry FUN_004d68e0, called only by the hub (FUN_004452b0) and by the Shape Chooser's return, sets DAT_008f4f50 = 0 (0x4d83fe)
	// unless it comes back from the chooser (DAT_008f4f38 = 1: 0x4d83b3 skips it; our chooser's return does not come through here); the Misc item 0x58 is ticked by it (0x4d8422-0x4d842c,
	// the panels' loop: editor_panels.cpp). Its own pages (Track Editing, the sounds' page) are no new start.
	auto const placementAny = [](size_t screen) {
		if (screen >= host::kIntengScreenCount)
		{
			return false;
		}

		char const *const name = host::kIntengScreens[screen].name;

		return strncmp(name, "Object Placement", 16) == 0 || strncmp(name, "Placement mode", 14) == 0 || strcmp(name, "Track Editing") == 0 || strcmp(name, "Shape Chooser") == 0;
	};

	if (placementAny(now) && !placementAny(was))
	{
		placementGravity = false;
		placementNoCollide.clear();   // and every block collides again (0x4d847d: +0x5c bit 0x2000 cleared; V-7)
		PlacementLighting_Start();   // the modules unlit, the objects as Lighting says (OP-3)
	}
}


// OBJECT PLACEMENT'S TEXT (reassess/object-placement.md OP-100..OP-105, OP-80, OP-83). inteng draws, every frame, at x 16 (FUN_004d9af0 0x4dc74e-0x4dc832): "View Distance :%d" (0x5c39b0) at y 32,
// "Num Objects :%d" (0x5e8354, the placement list's count) at y 48, then from y 64 the CURRENT object's lines (its +0x4c), then "Visible polygons %d" (0x5e8340) when the camera's target is in a module.
// All of it only while T is on. The current object's lines (FUN_004df3c0 and the classes' own): generator and bad guy "Difficulty (" + E / M / H for each difficulty it appears at + ")"; a bad guy "%s (%s)"
// (type and subtype); a sound "%s i_r %f o_r %f" (name, ranges in metres); a particle generator "Particle Generator", "Type :%s", "Parent :%s" ("None" / the parent's name / "Unknown"), "Sound :%s";
// then the common lines: "Location %d/%d" and "Location group %d" (alternate locations: placed objects here; NAMED: a special object's ALTLOCAT is not read yet), the name (not for a bad guy), while
// flying "Flying object" / "Flying object, camlink", "Move Rel to Axes", "Inc Bounding Box", "Colliding"; "Has Track"; a special object's "In Object %s"; a placed shape's "In Object %s - radius %d"
// (the radius in inteng's units, the game's x 100). NAMED: a placed shape's "Object scale %-5.6f" line is not drawn yet (the outside file's scale is not read here).
static std::vector<host::PolyCountRow> placementRows;
static std::vector<host::SpecialObject> placementSpecials;

// "Num Objects :%d" (DAT_008f4ef4) is inteng's object-record list's size: +1 for each object its mode's start makes (0x4d8a80-0x4d9789), -1 for each one deleted (0x4e4e95), emptied when
// the list is freed (0x4d4488). FUN_004d9af0's frame prints it (0x4dc788) in Object Placement AND in Track Editing: one frame function, one global, and Track Editing builds no list. Ours: the
// placement list (placed objects, specials, placed hierarchies) in both. T-4b, FIXED 11-18: the track screen counted every object of the level, modules too (Invasion 599 for 301,
// kens-co-op 93 for 54).
size_t PlacementObjectCount()
{
	size_t placed = 0;

	for (host::PolyCountRow const &one : placementRows)
	{
		placed += one.placed ? 1 : 0;
	}

	return placed + placementSpecials.size() + placementHierarchies.size();
}

// THE '=' AND '-' KEYS (OP-14, FUN_004d9af0 0x4dc2c3-0x4dc308): with a current object, the keys live and Gravity off (0x4dc1ea), the main keyboard's '=' (slot 0xd87afb) calls the current
// object's +0x14 with 10/7 and '-' (0xd87afd) with 0.7, EVERY FRAME the key is held (the slots are set on key-down and cleared on key-up, never by this code; both held: '=' first). A placed shape
// whose shape has an outside file (SHPEXTFL) is scaled (FUN_004e1340): the file's bytes by ShapeRescale_ByFactor (the points, extents, radius and the SHPEXTFN's rescale), the drawn shape
// at once by LevelView_ScaleObjectShape. Every other kind's +0x14 does nothing, and so does a shape with no outside file. NAMED (shape_rescale_edit.h): a shape other objects use too is
// refused here. The status line says how much the shape has been scaled since the key went down; inteng says nothing. Added 2026-11-17 by Drake.
static double scaleKeysTotal = 1.0;   // the product of the factors since the keys were last both up
static bool scaleKeysDrawn = true;     // every step since then scaled the view's own shape too
static std::string scaleKeysWords;

static void ScaleKeysFrame(bool up, bool down)
{
	host::Selected const current = host::Selection_Get();
	OpenLevelFile *const open = LevelObjects_OpenForEdit();

	if (!up && !down)
	{
		scaleKeysTotal = 1.0;
		scaleKeysDrawn = true;
		return;
	}

	// a placed shape that is THE current object (a special object current has the +0x14 that does nothing)
	if (specialMode.haveCurrent || current.kind != host::SelectedKind::Object || !open || !LevelObjects_Level())
	{
		return;
	}

	double const factors[2] = { host::kScaleKeyUp, host::kScaleKeyDown };
	bool const held[2] = { up, down };

	for (int k = 0; k < 2; k++)
	{
		if (!held[k])
		{
			continue;
		}

		std::string why;
		unsigned const generation = open->Generation();
		host::ShapeRescaleResult const result = host::ShapeRescale_ByFactor(open, LevelObjects_Level(), current.objectId, factors[k], &why);

		if (open->Generation() != generation)
		{
			LoadTheObjectListAgain();   // V-30b: the SHPCENTR was made by putting the level together again (the first frame of a shape that had none)
		}

		if (result == host::ShapeRescaleResult::NoExternal)
		{
			return;   // inteng: nothing
		}

		if (result != host::ShapeRescaleResult::Done)
		{
			scaleKeysWords = std::string("Scale: ") + host::ShapeRescaleWords(result) + (why.empty() ? std::string() : " (" + why + ")");
			Answer(scaleKeysWords);
			return;
		}

		LevelViewShapeOf drawn = {};

		drawn.isModule = false;
		memcpy(drawn.objectId, current.objectId, 8);
		scaleKeysDrawn = LevelView_ScaleObjectShape(drawn, factors[k]) && scaleKeysDrawn;
		scaleKeysTotal *= factors[k];
	}

	char words[240];

	// the words say whether the view's own shape was scaled too (the game holds a block for the object), else the next screen change shows it
	_snprintf_s(words, sizeof(words), _TRUNCATE, "Scaled: the shape is %.4g times its size when the key went down, %s (kept in the editor's bytes until Mode > Save or Mode > Exit)", scaleKeysTotal,
		scaleKeysDrawn ? "drawn so now" : "drawn so at the next screen change");
	scaleKeysWords = words;
	Answer(scaleKeysWords);
}

// OBJECT PLACEMENT'S FRAME, called every frame (OP-80, OP-4 (5)): on its screen, H / N held change the view distance (the shared DAT_005fd678, `viewDistance`: the key flags are set on key-down and cleared
// on key-up, FUN_0058c010 / 0x58c74b, and 0x4d9f64-0x4d9f81 does not clear them, so it changes every frame a key is held; never below 0); FUN_004dd2f0 then hides every block whose distance from the camera
// less its radius is not below the distance, except the current object's (LevelView_HideBeyond / HideBeyondKeep; the special objects' icons by the same rule in SpecialIconTriangles). Off its screen the
// rule is taken away. NAMED: inteng's Track Editing state 5 frame skips FUN_004dd2f0 (the blocks keep the hiding they had); here that screen shows everything. Acoustic Mode's frame
// (FUN_004f57b0 0x4f5b6a / 0x4f5b6f) runs FUN_004dd2f0 and FUN_004dd3c0 (the hiding, the placed sounds) but not the keys of FUN_004d9af0 (it returns at 0x4d9b69): H / N do nothing there.
static void PlacementFrame()
{
	bool const acoustic = OnAcousticScreen();
	bool const here = acoustic || (barScreen < host::kIntengScreenCount && strcmp(host::kIntengScreens[barScreen].name, "Object Placement") == 0);

	// OP-47: while Gravity is on, the engine moves the chosen objects one frame (inteng's frame runs its engine on its blocks)
	if (here && placementGravity)
	{
		LevelView_GravityStep();
	}

	// OP-40 / OP-111: making ANOTHER object current stops the flight (FUN_004d64a0 calls FUN_004df090(0) for the old one), and so does leaving the screen (Acoustic Mode AC-1, the chooser, Exit). NAMED: Track
	// Editing (inteng's state 3 of this screen) keeps it here as inteng does; its pivot edit (TE-5) stops it there.
	if (flyOn)
	{
		host::Selected const flyingNow = host::Selection_Get();
		// the current object as F takes it (LinkedObjectWorldInFile: a selected placed object first, else the current special object)
		bool const sameObject = flyIsHierarchy ? placedHierarchyCurrent == flyHierarchy
			: flyIsSpecial ? flyingNow.kind != host::SelectedKind::Object && specialMode.haveCurrent && specialMode.kind == flyKind && specialMode.number == flyNumber
			: flyingNow.kind == host::SelectedKind::Object && memcmp(flyingNow.objectId, flyId, 8) == 0;
		bool const onTrack = barScreen < host::kIntengScreenCount && strcmp(host::kIntengScreens[barScreen].name, "Track Editing") == 0;

		if (!sameObject || (!here && !onTrack))
		{
			PlacementFlyStop();
		}
	}

	// PH-1 / PH-14: the current placed hierarchy's player follows the current object
	PlacedHierarchyFrame(here);

	if (!here)
	{
		if (placementHideOn)
		{
			LevelView_HideBeyond(false, 0);
			LevelView_HideBeyondKeep(nullptr);
			placementHideOn = false;
		}

		// the screen left: a live Snap To Vertex ends with the object where it was (Track Editing's snap on its end marker is not this screen's: SnapLiveFrame ends it when the end edit is left)
		if (!snapForTrack)
		{
			SnapLiveEnd(false);
		}

		// the screen left: its sounds stop and are let go (placed_sounds_game.h)
		if (placedSoundsOpen)
		{
			host::PlacedSounds_LetGo();
			host::HierarchySounds_LetGo();
			placedSoundsOpen = nullptr;
		}

		return;
	}

	if (!acoustic && !AMenuIsOpen() && !host::Dialogs_IsOpen() && (keyDown['H'] || keyDown['N']))
	{
		// one frame of the keys: the step asks first whether it would pass an end (view_distance_step.h)
		viewDistance = host::ViewDistance_Stepped(viewDistance, keyDown['H'] != 0, keyDown['N'] != 0);
	}

	// OP-14: '=' / '-' held scale the current placed shape every frame (Gravity off; Acoustic Mode's frame does not run these keys)
	if (!acoustic && !AMenuIsOpen() && !host::Dialogs_IsOpen() && !PlacementGravityOn())
	{
		ScaleKeysFrame(keyDown[kKeyPlus], keyDown[kKeyMinus]);
	}

	host::Selected const selectedNow = host::Selection_Get();

	LevelView_HideBeyondKeep(!specialMode.haveCurrent && selectedNow.kind == host::SelectedKind::Object ? selectedNow.objectId : nullptr);
	LevelView_HideBeyond(true, PlacementHideDistance());
	placementHideOn = true;

	// one current object (FUN_004d64a0): another made current lets go of the placed hierarchy; one past the list's end (the level changed) is none
	if (specialMode.haveCurrent || host::Selection_Get().kind == host::SelectedKind::Object || placedHierarchyCurrent >= (int)placementHierarchies.size())
	{
		placedHierarchyCurrent = -1;
	}

	// OP-40 (FUN_004d64a0 0x4d64f7-0x4d6507): ANOTHER object made current puts the split screen's views round its place (FUN_004d58e0, which does nothing while the split is off); none made
	// current (Backspace) leaves them
	{
		static std::string currentWas;
		std::string now;
		host::Selected const current = host::Selection_Get();

		if (current.kind == host::SelectedKind::Object)
		{
			now.assign((char const *)current.objectId, 8);
			now.insert(0, "o");
		}
		else if (specialMode.haveCurrent)
		{
			now = "s" + std::to_string((int)specialMode.kind) + ":" + std::to_string(specialMode.number);
		}
		else if (placedHierarchyCurrent >= 0)
		{
			now = "h" + std::to_string(placedHierarchyCurrent);
		}

		if (now != currentWas)
		{
			if (!now.empty() && placementSplit)
			{
				SplitCentreOnCurrent();
			}

			currentWas = now;
		}
	}

	// with no current object the level's objects within the view distance collide again (FUN_004dd2f0 0x4dd343-0x4dd37c clears block +0x5c bit 0x2000 on the blocks with a rif object and a level
	// shape: not the special objects' or the hierarchies' records); one beyond it keeps its mark
	if (PlacementCurrentKey().empty() && theCamera)
	{
		double const scale = local_scale > 0.0 ? local_scale : 1.0;

		for (auto mark = placementNoCollide.begin(); mark != placementNoCollide.end(); )
		{
			int32_t place[3] = { 0, 0, 0 }, mins[3] = { 0, 0, 0 }, maxs[3] = { 0, 0, 0 };
			bool const isObject = mark->size() == 15 && mark->compare(0, 7, "object ") == 0;
			uint8_t id[8];

			if (isObject)
			{
				memcpy(id, mark->data() + 7, 8);
			}

			if (!isObject || !LevelObjects_PlaceOf(id, place))
			{
				++mark;
				continue;
			}

			double const d[3] = { place[0] * scale - theCamera->x, place[1] * scale - theCamera->y, place[2] * scale - theCamera->z };
			double radius = 0.0;

			if (LevelView_ObjectBox(id, mins, maxs))
			{
				double const half[3] = { (maxs[0] - mins[0]) / 2.0, (maxs[1] - mins[1]) / 2.0, (maxs[2] - mins[2]) / 2.0 };

				radius = sqrt(half[0] * half[0] + half[1] * half[1] + half[2] * half[2]);
			}

			// FUN_004b31b0 the distance, less the block's radius, under DAT_005fd678 (100 to the millimetre)
			if (sqrt(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]) - radius < viewDistance / 100.0)
			{
				mark = placementNoCollide.erase(mark);
			}
			else
			{
				++mark;
			}
		}
	}

	OpenLevelFile *const open = LevelObjects_OpenForEdit();

	// read again on every change of the level (Changes(): Generation() misses a same-size edit, as a moved special object or placed hierarchy is)
	if (open && (placementRowsOpen != open || placementRowsFor != open->Changes() || placementRowsGeneration != open->Generation()))
	{
		placementRows.clear();
		placementSpecials.clear();

		if (LevelObjects_Level())
		{
			host::PolyCounts_Read(LevelObjects_Level(), &placementRows);
		}

		host::SpecialObjects_Read(open, &placementSpecials);
		host::PlacedHierarchies_Read(open, &placementHierarchies);
		placementRowsOpen = open;
		placementRowsFor = open->Changes();
		placementRowsGeneration = open->Generation();
	}

	// THE PLACED SOUNDS (placed_sounds_game.h): made when the screen shows them (FUN_004d68e0 -> FUN_004ecd40) and when the level's objects changed, then FUN_004ed7e0 for each, every frame
	if (open && placementRowsOpen == open && (placedSoundsOpen != open || placedSoundsFor != placementRowsFor || placedSoundsGeneration != placementRowsGeneration))
	{
		host::SoundGame_UseSilence(editorHiddenRun);
		host::SoundGame_UseSoundDirectory(host::TrackLevelSoundDirectory(open));
		host::PlacedSounds_Sync(PlacedSoundsOfLevel(placementSpecials));
		placedSoundsOpen = open;
		placedSoundsFor = placementRowsFor;
		placedSoundsGeneration = placementRowsGeneration;
	}

	int32_t eye[3];

	if (LevelView_EyePlace(eye))
	{
		host::PlacedSounds_Frame(eye);
	}
}

// a bad guy's "%s (%s)" (0x4e5f30 0x4e6097-0x4e6264): the type's words (1 Alien, 2 Predator, 3 Facehugger, 4 Xenoborg, 5 PredAlien, 6 AlienQueen, 7 by the marine subtype, 8 Praetorian, 9 Sentry Gun, any other "Type %d")
// and the object's name
static std::string SpecialTypeLine(host::SpecialObject const &o)
{
	char words[64];

	switch (o.type)
	{
	case 1: snprintf(words, sizeof(words), "Alien"); break;
	case 2: snprintf(words, sizeof(words), "Predator"); break;
	case 3: snprintf(words, sizeof(words), "Facehugger"); break;
	case 4: snprintf(words, sizeof(words), "Xenoborg"); break;
	case 5: snprintf(words, sizeof(words), "PredAlien"); break;
	case 6: snprintf(words, sizeof(words), "AlienQueen"); break;
	case 8: snprintf(words, sizeof(words), "Praetorian"); break;
	case 9: snprintf(words, sizeof(words), "Sentry Gun"); break;
	case 7:
		switch (o.subType)
		{
		case 0: snprintf(words, sizeof(words), "Marine - Pulse Rifle"); break;
		case 5: snprintf(words, sizeof(words), "Marine - Pistol"); break;
		case 10: snprintf(words, sizeof(words), "Marine - Smartgun"); break;
		case 20: snprintf(words, sizeof(words), "Marine - Grenade Launcher"); break;
		case 50: snprintf(words, sizeof(words), "Marine - FlameThrower"); break;
		case 60: snprintf(words, sizeof(words), "Marine - Sadar"); break;
		case 70: snprintf(words, sizeof(words), "Marine - Minigun"); break;
		case 30: case 31: case 32: snprintf(words, sizeof(words), "Civ - Shotgun"); break;
		case 40: case 41: snprintf(words, sizeof(words), "Civ - Pistol"); break;
		case 100: snprintf(words, sizeof(words), "Civ - Flamer"); break;
		case 80: snprintf(words, sizeof(words), "Civ - Molotov"); break;
		case 110: snprintf(words, sizeof(words), "Civ - Unarmed"); break;
		case 90: case 91: snprintf(words, sizeof(words), "Civ - Scientist"); break;
		case 120: snprintf(words, sizeof(words), "Android"); break;
		default: snprintf(words, sizeof(words), "Marine"); break;
		}
		break;
	default: snprintf(words, sizeof(words), "Type %d", (int)o.type); break;
	}

	return std::string(words) + " (" + o.name + ")";
}

// a particle generator's "Parent :%s" (FUN_004e71f0): "None" for the no-parent ID, else the name of the placed object with that ID, else "Unknown"
static std::string SpecialParentName(host::SpecialObject const &o)
{
	static uint8_t const none[8] = { 0, 0, 0, 0, 0, 0, 0, 0 };

	if (memcmp(o.parentId, none, 8) == 0)
	{
		return "None";
	}

	for (host::PolyCountRow const &one : placementRows)
	{
		if (one.placed && memcmp(one.id, o.parentId, 8) == 0)
		{
			return one.name;
		}
	}

	return "Unknown";
}

static std::string PlacementDifficulty(uint32_t notBits)
{
	std::string text = "Difficulty (";

	text += (notBits & 0x100000) ? "" : "E";
	text += (notBits & 0x200000) ? "" : "M";
	text += (notBits & 0x400000) ? "" : "H";
	return text + ")";
}

// THE CURRENT OBJECT'S LINES: its class's +0x4c, which FUN_004d9af0 calls at 0x4dc7be on DAT_008f4f3c whenever the frame draws text: in Object Placement AND in Track Editing's
// states 2, 3 and 4 (DAT_008f4f2c; the object whose track is edited stays current, and entering Track Editing never clears it). Traced twice, independently, 11-17 (T-4 of
// reassess/track-editing-closeout-vasquez.md: the close-out had Track Editing draw its own lines only, WRONG). For a placed shape (FUN_004e3600) only "In Object %s - radius %d"
// (and the module's own "Has Track", not drawn here: a NAMED gap of OP-102) wait for state 0. Moved here from PlacementTextLines unchanged but for that one test.
static void CurrentObjectTextLines(std::function<void(std::string const &)> const &put, bool trackEditing)
{
	char line[300];
	double const scale = local_scale > 0.0 ? local_scale : 1.0;

	OpenLevelFile *const open = LevelObjects_OpenForEdit();
	host::Selected const selected = host::Selection_Get();
	auto const moduleNameAt = [scale](int32_t const file[3], std::string *name, int32_t *radius) -> bool
	{
		int32_t const world[3] = { (int32_t)(file[0] * scale), (int32_t)(file[1] * scale), (int32_t)(file[2] * scale) };
		int32_t const index = LevelView_ModuleAt(world);

		if (index < 0 || !LevelView_ModuleName(index, name))
		{
			return false;
		}

		if (radius && !LevelView_ModuleRadius(index, radius))
		{
			*radius = 0;
		}

		return true;
	};
	auto const flyLines = [&](bool flyingThis)
	{
		if (!flyingThis)
		{
			return;
		}

		put(cameraLinked ? "Flying object, camlink" : "Flying object");

		if (flyRelAxes)
		{
			put("Move Rel to Axes");
		}

		if (flyIncBox)
		{
			put("Inc Bounding Box");
		}

		if (PlacementCurrentCollides())
		{
			put("Colliding");
		}
	};

	if (placedHierarchyCurrent >= 0 && (size_t)placedHierarchyCurrent < placementHierarchies.size())
	{
		flyLines(flyOn && flyIsHierarchy && flyHierarchy == placedHierarchyCurrent);   // V-6

		// FUN_004e9b60 (the class 0x5ae6c4's +0x4c): while it flies the fly lines, "Colliding" when its block collides, then (PH-15) "Sequence %d" (the current
		// record's index, 0x4e9c24) when there is a current record, and "Timer %d" (the main player's +0x10) and "Frame %d" (FUN_004790a0) when the player has a main sequence: no name line and none
		// of FUN_004df3c0's common lines
		if (PlacementCurrentCollides())
		{
			put("Colliding");
		}

		host::PlacedHierarchyInfo const &current = placementHierarchies[(size_t)placedHierarchyCurrent];

		if (placedHierarchyShown == placedHierarchyCurrent && placedHierarchyRecord < current.sequences.size())
		{
			put("Sequence " + std::to_string(current.sequences[placedHierarchyRecord].index));
		}

		if (placedHierarchyShown == placedHierarchyCurrent && HierarchyView_IsShown())
		{
			put("Timer " + std::to_string(HierarchyView_Position()));
			put("Frame " + std::to_string(HierarchyView_KeyFrame()));
		}
	}
	else if (specialMode.haveCurrent)
	{
		for (host::SpecialObject const &o : placementSpecials)
		{
			if (o.kind != specialMode.kind || o.number != specialMode.number)
			{
				continue;
			}

			if (o.kind == host::SpecialKind::Generator)
			{
				put(PlacementDifficulty(o.flags));
			}
			else if (o.kind == host::SpecialKind::BadGuy)
			{
				put(PlacementDifficulty(o.flags));
				put(SpecialTypeLine(o));
			}
			else if (o.kind == host::SpecialKind::Sound)
			{
				snprintf(line, sizeof(line), "%s i_r %f o_r %f", o.name.c_str(), o.inner * scale * 0.001, o.outer * scale * 0.001);
				put(line);
			}
			else if (o.kind == host::SpecialKind::ParticleGenerator)
			{
				static char const *const kTypes[] = { "Intermittent Sparks", "Steam", "Black smoke", "Flame", "Unknown" };

				put("Particle Generator");
				put(std::string("Type :") + kTypes[o.particleType >= 0 && o.particleType <= 3 ? o.particleType : 4]);
				put(std::string("Parent :") + SpecialParentName(o));

				if (o.hasSound)
				{
					put("Sound :" + o.wav);
				}
			}

			for (std::string const &one : SpecialAlt_ShownLines(LevelObjects_OpenForEdit(), (int)o.kind, o.number))   // "Location %d/%d", "Location group %d" (FUN_004df3c0 0x4df3cb-0x4df40e)
			{
				put(one);
			}

			if (o.kind != host::SpecialKind::BadGuy)
			{
				put(o.kind == host::SpecialKind::PlayerStart ? PlayerStartName(o.number) : o.name);   // OP-29: "Player Start %d" (FUN_00422110), not FUN_004216d0's first "Default name"
			}

			flyLines(flyOn && flyIsSpecial);

			std::string module;

			if (moduleNameAt(o.place, &module, nullptr))
			{
				put("In Object " + module);
			}

			break;
		}
	}
	else if (selected.kind == host::SelectedKind::Object && open)
	{
		for (host::PolyCountRow const &one : placementRows)
		{
			if (!one.placed || memcmp(one.id, selected.objectId, host::kSelectionIdBytes) != 0)
			{
				continue;
			}

			host::SimpleObjectDraft draft;

			if (host::SimpleObject_Read(open, LevelObjects_Level(), one.id, &draft) == host::SimpleObjectResult::Done)
			{
				put(PlacementDifficulty(draft.flags));
			}

			// FUN_004df3c0 0x4df3cb-0x4df40e: with 2 or more locations, "Location %d/%d" (the shown one, from 0, and the count), and inside that, "Location group %d" when the group is not 0
			model::AltLocations const *const alternates = PlacementAltShown(open, one.id);

			if (alternates && alternates->list.size() > 1)
			{
				snprintf(line, sizeof(line), "Location %d/%d", (int)alternates->current, (int)alternates->list.size());
				put(line);

				if (alternates->group != 0)
				{
					snprintf(line, sizeof(line), "Location group %d", (int)alternates->group);
					put(line);
				}
			}

			put(one.name);
			flyLines(flyOn && !flyIsSpecial && memcmp(flyId, one.id, 8) == 0);

			if (host::TrackExists(open, one.id))
			{
				put("Has Track");
			}

			// AVPX'S RIDERS (avpx_riders.h; the owner's, 2026-12-02), after inteng's "Has Track": "Carries riders (AvPx)" when it does (while its track is edited, the
			// Track Properties tick as it stands, written at Stop Track Edit), or why AvPx leaves out a record it has (renamed since, no track, past the 32)
			{
				bool const edited = trackEditing && trackEd.working && memcmp(trackEd.id, one.id, 8) == 0;
				host::RideState const riders = (edited || !host::AvPx_Shown()) ? host::RideState() : host::Ride_StateOf(open, one.id);   // AvPx=0: no riders line (avpx_switch.h)

				if (edited ? trackEd.working->ridersOffered && trackEd.working->carriesRiders : riders.carries)
				{
					put("Carries riders (AvPx)");
				}
				else if (!riders.note.empty())
				{
					put("Riders (AvPx) left out: " + riders.note);
				}
			}

			// OP-102 (FUN_004e3600 0x4e3783-0x4e39f6), after the common lines (FUN_004df3c0): when the object's OWN shape has an SHPEXTFL holding an SHPEXTFN (the first of each;
			// no level-wide test), "Object scale %-5.6f" (0x5e8bec) = DAT_00607bd8 x 0.01 (0x5ac438) x that SHPEXTFN's rescale, multiplied in that order (0x4e39d4-0x4e39f6).
			// DAT_00607bd8 is 100 x the first REBENVDT's first ENVSDSCL, or 100 with none (FUN_0046e700 / FUN_0046e140): 100 x local_scale here, as Rescale works its factor out.
			double rescale = 0.0;

			if (host::ShapeRescale_Current(open, LevelObjects_Level(), one.id, &rescale))
			{
				snprintf(line, sizeof(line), "Object scale %-5.6f", ((100.0 * (local_scale > 0.0 ? local_scale : 1.0)) * host::kRescaleHundredth) * rescale);
				put(line);
			}

			std::string module;
			int32_t radius = 0;

			// only when no track is edited (FUN_004e3600 0x4e3ba7: DAT_008f4f2c != 0 skips it; the module is still kept in +0x110)
			if (!trackEditing && moduleNameAt(one.place, &module, &radius))
			{
				snprintf(line, sizeof(line), "In Object %s - radius %d", module.c_str(), radius * 100);
				put(line);
			}

			break;
		}
	}
}

void PlacementTextLines(std::vector<HierarchyTextLine> *out)
{
	out->clear();

	// THE PLACEMENT PICKER UP: none of Object Placement's lines (View Distance, Num Objects, Visible polygons ...), which drew over its first row. inteng's
	// chooser, which the picker stands in for, was a pop-up: while one is up inteng's frame waits at the mode's command step, before this text (editor_panels.cpp)
	if (ShapePickerScreen_IsOpen())
	{
		return;
	}

	// the live Snap To Vertex's words (0x5e8364, three lines) at x 20, y = the window's height - 60 (0x4dc6f9-0x4dc73f), a new line the letters' height (16) down
	if (snapLive && !snapForSurface && snapViewHeight > 60)   // (placement mode, ours, says its words on the status line)
	{
		static char const *const kSnapWords[3] = { "Press LMB to snap to vertex", "Hold shift to align to polygon", "Press escape to cancel (and return to original position)" };

		for (int i = 0; i < 3; i++)
		{
			int32_t const y = snapViewHeight - 60 + 16 * i;
			HierarchyTextLine line = { 20, y / 16, kSnapWords[i] };

			line.pixelY = y;
			out->push_back(line);
		}
	}

	if (!placementText)
	{
		return;
	}

	int32_t row = 2;
	auto put = [&](std::string const &text) { out->push_back({ 16, row++, text }); };
	char line[300];
	double const scale = local_scale > 0.0 ? local_scale : 1.0;

	snprintf(line, sizeof(line), "View Distance :%d", viewDistance / 500000);   // 0x4dc746-0x4dc768: DAT_005fd678 / 500000 (the multiply by 0x431bde83, shift 49)
	put(line);
	snprintf(line, sizeof(line), "Num Objects :%d", (int)PlacementObjectCount());
	put(line);

	CurrentObjectTextLines(put, false);

	// the module the camera's target is in (FUN_004d63b0) and its count (FUN_004d5e60, Module Linking's figure)
	if (theCamera)
	{
		int32_t const target[3] = { theCamera->x, theCamera->y, theCamera->z };
		int32_t const index = LevelView_ModuleAt(target);
		std::string name;

		if (index >= 0 && LevelView_ModuleName(index, &name))
		{
			for (host::PolyCountRow const &one : placementRows)
			{
				if (!one.placed && one.name == name)
				{
					snprintf(line, sizeof(line), "Visible polygons %d", one.count);
					put(line);
					break;
				}
			}
		}
	}
}

// The linked object's place in the game's units (mm); false when no object is there to follow
static bool LinkedObjectWorldInFile(int32_t out[3], int32_t *radius, bool *special, uint8_t *idOut)
{
	if (radius)
	{
		*radius = 1000;
	}

	if (special)
	{
		*special = false;
	}

	linkedWasHierarchy = false;

	OpenLevelFile *const open = LevelObjects_OpenForEdit();
	double const scale = local_scale > 0.0 ? local_scale : 1.0;
	uint8_t id[8];
	int32_t place[3];

	if (!open || !open->Level())
	{
		return false;
	}

	if (host::Selection_Get().kind == host::SelectedKind::Object && SelectedObjectId(id) && host::ObjectPlace_Get(open, open->Level(), id, place) == host::MoveRelPolyEditResult::Done)
	{
		for (int axis = 0; axis < 3; axis++)
		{
			out[axis] = (int32_t)(place[axis] * scale);
		}

		if (idOut)
		{
			memcpy(idOut, id, 8);
		}

		if (radius)
		{
			model::ShapeModel shape;
			std::string why;

			if (host::ShapeEdit_Read(open->Level(), open, id, &shape, nullptr, &why) == host::ShapeEditResult::Done)
			{
				*radius = (int32_t)(shape.radius * scale);
			}
		}

		return true;
	}

	if (specialMode.haveCurrent)
	{
		std::vector<host::SpecialObject> shown;

		if (host::SpecialObjects_Read(open, &shown) == host::SpecialResult::Done)
		{
			for (host::SpecialObject const &o : shown)
			{
				if (o.kind == specialMode.kind && o.number == specialMode.number)
				{
					if (special)
					{
						*special = true;
					}

					for (int axis = 0; axis < 3; axis++)
					{
						out[axis] = (int32_t)(o.place[axis] * scale);
					}

					return true;
				}
			}
		}
	}

	// a current placed hierarchy: its block +4's place (V-6: F flies it, 0x4def60; V-23: the split views go round it, FUN_004d5980 / FUN_004d58e0); R's radius stays the icon's 1000 (NAMED)
	if (placedHierarchyCurrent >= 0 && PlacedHierarchyFly_World(open, (size_t)placedHierarchyCurrent, scale, out))
	{
		linkedWasHierarchy = true;
		return true;
	}

	return false;
}

// While an object flies the camera link follows IT where the keys have taken it (the file still holds where it was)
static bool LinkedObjectWorld(int32_t out[3], int32_t *radius, bool *special, uint8_t *idOut)
{
	if (!LinkedObjectWorldInFile(out, radius, special, idOut))
	{
		return false;
	}

	if (flyOn)
	{
		memcpy(out, flyWorld, sizeof(flyWorld));
	}

	return true;
}

static void UpdateCameraLink(FlyCamera *camera)
{
	int32_t world[3];

	// F in the track's end edit: the marker (the 3D cursor) takes the camera's place plus its offset; it lets go when the end edit is left. While V snaps it (T-3b) it is not carried: inteng puts
	// the flying marker back to its saved pose every frame before the snap (0x4dc9a6-0x4dc9e4)
	if (trackFly && !snapLive)
	{
		if (!OnTheTrackScreen() || trackEd.state != host::TrackState::EndEdit)
		{
			trackFly = false;
			flyRelAxes = false;
			flyIncBox = false;
		}
		else
		{
			// the track's places are the file's units, the camera's the world's (file x scale)
			double const scale = local_scale > 0.0 ? local_scale : 1.0;

			threeCursor[0] = (int32_t)floor(((double)camera->x + (double)trackFlyOffset[0]) / scale + 0.5);
			threeCursor[1] = (int32_t)floor(((double)camera->y + (double)trackFlyOffset[1]) / scale + 0.5);
			threeCursor[2] = (int32_t)floor(((double)camera->z + (double)trackFlyOffset[2]) / scale + 0.5);

			// the marker is turned with the camera: the turn since it was last taken, in degrees (4096 to a turn)
			auto const since = [](int now, int base) { int d = (now - base) & 4095; return (double)(d > 2048 ? d - 4096 : d) * 360.0 / 4096.0; };

			trackEd.markerTurn[0] = since(camera->turn, trackFlyBase[0]);
			trackEd.markerTurn[1] = since(camera->look, trackFlyBase[1]);
			trackEd.markerTurn[2] = since(camera->roll, trackFlyBase[2]);

			// CAM-4 (camera-closeout-drake.md; Vasquez 11-17): with P on (inteng's DAT_005e5188, copied to DAT_00914afc while the marker flies, 0x4dc184 / 0x4dc8b3) the mover turns the marker about
			// its PIVOT, not its centre: the point place + M d stays still (0x53dedc-0x53df73: V = d turned by the old matrix is added to the place, the matrix turned, V turned by the new one
			// taken away), d being minus the section's object offset (FUN_004f0c70 0x4f0c97). Ours carries the marker with the camera (NAMED), so the place carried is swung by
			// (M_now - M_base) x offset: the pivot is carried, the object swings round it, and Finish End finds the pivot where it was
			if (trackTurnAboutPivot && trackEd.working && trackEd.current < trackEd.working->track.sections.size())
			{
				int32_t const *const offset = trackEd.working->track.sections[trackEd.current].offset;
				float base[4], turned[4];
				double before[9], after[9];

				if ((offset[0] || offset[1] || offset[2]) && host::TrackEdit_MarkerBase(trackEd, base) && host::TrackPlay_QuatAxes(base, before) &&
					host::TrackPlay_TurnedBy(base, trackEd.markerTurn[0], trackEd.markerTurn[1], trackEd.markerTurn[2], turned) && host::TrackPlay_QuatAxes(turned, after))
				{
					double const at[3] = { (double)camera->x, (double)camera->y, (double)camera->z };

					for (int axis = 0; axis < 3; axis++)
					{
						double swing = 0.0;

						for (int i = 0; i < 3; i++)
						{
							swing += (double)offset[i] * (after[i * 3 + axis] - before[i * 3 + axis]);   // the local offset in the world: its parts along the rows (the local axes)
						}

						threeCursor[axis] = (int32_t)floor((at[axis] + (double)trackFlyOffset[axis]) / scale + swing + 0.5);
					}
				}
			}
		}
	}

	// F: the flying object is drawn where the keys have taken it and turned as they have turned it (MoveTheFlyingObject: its own matrix, A-7): the camera stays where it is, unless R links it
	if (flyOn && flyReal)
	{
		LevelView_FlyPutMatrix(flyWorld, flyMatrix);
	}

	if (flyOn && flyIsHierarchy)
	{
		HierarchyView_MoveTo(flyWorld);   // the model follows its block (FUN_004e9cb0 -> FUN_0047ef70 lays it out from block +4 each frame)
	}

	if (!cameraLinked)
	{
		LevelView_SetViewMatrix(nullptr);
		return;
	}

	if (!LinkedObjectWorld(world))
	{
		PlacementCameraUnlink(true);
		return;
	}

	// THE ORBIT (V-17): hold C, while it flies and the camera is linked (FUN_004d9af0 0x4dc390-0x4dc49f, every frame C is held; C also stops the object's mover, MoveTheFlyingObject): numpad 8 / 2 turn the
	// orbit's pitch (+0x74) by +50 / -50, numpad 4 / 6 its yaw (+0x78) by -50 / +50, each kept in 0 .. 4095; A / Z bring the camera 50000 of inteng's units (500 mm) nearer / farther (+0x7c), never past the object
	if (keyDown['C'])
	{
		cameraOrbitPitch = (cameraOrbitPitch + (keyDown[kKeyPad8] ? 50 : 0) - (keyDown[kKeyPad2] ? 50 : 0)) & 4095;
		cameraOrbitYaw = (cameraOrbitYaw - (keyDown[kKeyPad4] ? 50 : 0) + (keyDown[kKeyPad6] ? 50 : 0)) & 4095;

		long long distance = (long long)cameraLinkDistance - (keyDown['A'] ? 500 : 0) + (keyDown['Z'] ? 500 : 0);

		cameraLinkDistance = (int32_t)(distance < 1 ? 0 : (distance > kFlyCameraMostPlace ? kFlyCameraMostPlace : distance));
	}

	// the camera object of kind 1 (FUN_00580a40): the object's matrix (the live copy's, as drawn; a special object's is the world's), turned by the yaw and the pitch, and the camera that far back along it
	int32_t blockMatrix[9] = { 65536, 0, 0, 0, 65536, 0, 0, 0, 65536 };
	int32_t place[3], matrix[9];

	if (flyReal)
	{
		LevelView_FlyMatrix(blockMatrix);
	}

	LevelView_OrbitOf(world, blockMatrix, cameraOrbitPitch, cameraOrbitYaw, cameraLinkDistance, place, matrix);
	camera->x = place[0];
	camera->y = place[1];
	camera->z = place[2];
	LevelView_AnglesOfMatrix(matrix, &camera->turn, &camera->look, &camera->roll);
	LevelView_SetViewMatrix(matrix);
}

// X and B while an object flies: the words are inteng's ("Move Rel to Axes", "Inc Bounding Box", FUN_004e9b10)
// OP-117 (FUN_004df1e0 / FUN_004df2d0): B grows the flying object's box (its block's extents, the box the engine collides it by) by 2000 each way, and puts it back; every stop of the flight puts it back.
// NAMED: inteng grows the SHAPE's extents too (+0x38..+0x4c), which only its visibility test reads; ours grows the block's only.
static void FlyBoxSet(bool on)
{
	if (on != flyIncBox && flyReal && !trackFly)
	{
		LevelView_FlyBoxGrow(flyId, on);
	}

	flyIncBox = on;
}

static void FlySwitchKey(bool x)
{
	if (x)
	{
		flyRelAxes = !flyRelAxes;
		Answer(flyRelAxes ? "Move Rel to Axes: on (the movement keys go along the world's axes, not the object's own)" : "Move Rel to Axes: off");
	}
	else
	{
		FlyBoxSet(!flyIncBox);
		Answer(flyIncBox ? "Inc Bounding Box: on (the flying object's bounds are 2000 wider each way, for its collisions)" : "Inc Bounding Box: off");
	}
}

// THE FLY STOP (FUN_004df090(0), OP-111): J again (inteng's F), and every other stop (another object made current, FUN_004d64a0; leaving the screen): the object stays where it flew (written into the level here), the
// camera is let go of it (the link off: the view stays where it is), the fly speed is remembered and the camera speed given back, "Move Rel to Axes" and the box increase off
static void PlacementFlyStop()
{
	if (!flyOn)
	{
		return;
	}

	OpenLevelFile *const open = LevelObjects_OpenForEdit();
	double const scale = local_scale > 0.0 ? local_scale : 1.0;
	int32_t place[3] = { (int32_t)(flyWorld[0] / scale), (int32_t)(flyWorld[1] / scale), (int32_t)(flyWorld[2] / scale) };

	FlyBoxSet(false);
	flyOn = false;
	PlacementCameraUnlink(false);
	flyRelAxes = false;
	flySpeedUnits = speedUnits;
	speedUnits = flyCameraSpeedKept;
	flyGlides[FlyGlideKey()] = flyGlide;   // the stop leaves the block's +0x168 as it is (THE FLOWN OBJECT'S GLIDE)
	flyGlide = 0;

	if (!open || !open->Level())
	{
		Answer("Fly selected object: no level");
	}
	else if (flyIsHierarchy)
	{
		Answer(PlacedHierarchyFly_Stop(open, (size_t)flyHierarchy, place));   // its PLACHIDT's place (Vasquez's writer; the turn kept); the list is read again on the level's change
		flyIsHierarchy = false;
	}
	else if (flyIsSpecial)
	{
		// the object that flew, whichever is current now
		host::SpecialMode flying = specialMode;

		flying.haveCurrent = true;
		flying.kind = flyKind;
		flying.number = flyNumber;
		Answer(host::SpecialMode_MoveCurrent(open, &flying, place, true).answer);
	}
	else if (flyReal)
	{
		// the real object: its place AND turn are written (OBJHEAD1), the turn the file's of its own matrix (A-7), then the live copy is taken away and the real block shows where the level's bytes put it
		LevelView_TurnOfMatrix(flyMatrix, flyTurnNow);

		host::TrackEditResult const result = host::TrackSetObjectPose(open, flyId, place, flyTurnNow);

		flyReal = false;
		LevelView_FlyEnd();
		if (result == host::TrackEditResult::Done) { LevelView_PutObjectAt(flyId, flyWorld, flyTurnNow); }   // the real block where it flew: the level's bytes never move it (Vasquez 11-18)
		Answer(result == host::TrackEditResult::Done ? "Fly selected object: off, the object is where it flew to" : std::string("Fly selected object: not moved: ") + host::TrackEditWords(result));
		LoadTheObjectListAgain();
	}
	else
	{
		host::MoveRelPolyEditResult const result = host::ObjectPlace_Set(open, open->Level(), flyId, place);

		Answer(result == host::MoveRelPolyEditResult::Done ? "Fly selected object: off, the object is where it flew to" : std::string("Fly selected object: not moved: ") + host::MoveRelPolyEdit_Words(result));
		LoadTheObjectListAgain();
	}
}

// SNAP TO VERTEX, LIVE (reassess/object-placement.md OP-43 and V-10; read 11-17 on dump-full-3 / listing-all-3): FUN_004dd280 starts it with the current object, FUN_004d9af0 0x4da855-0x4da944 runs
// it every frame, FUN_004f7000 snaps under the pointer. The start stops a flight (FUN_004df090(0)) and saves the object's place and turn; every frame the object is put back to them, then
// snapped: with ANOTHER object under the pointer (the moving one left out of the pick), that object's vertex nearest the point under the pointer is T, and the moving object's own vertex
// nearest T lands on it, the object first turned to the hit polygon's normal and squared up when Shift is held (host::SnapToVertex_Pose). A LEFT press keeps what is shown (written into
// the level); Esc puts the saved pose back, nothing written. While it is on, a click picks nothing else (FUN_004d6520 is skipped). Here the object is shown as the fly's live copy.

// the pose drawn: the live copy at the place (file units times the level's scale, as the fly's) and turn
static void SnapLiveShow(int32_t const place[3], float const turn[4])
{
	if (snapSpecial)
	{
		// a player start: drawn where the slide has it, as the gizmo's drag draws it (its icon's live pose)
		host::MovablePose pose;

		memcpy(pose.place, place, sizeof(pose.place));
		memcpy(pose.turn, turn, sizeof(pose.turn));
		host::MovableLive_Show(snapRef, pose);
		return;
	}

	double const scale = local_scale > 0.0 ? local_scale : 1.0;
	int32_t const world[3] = { (int32_t)floor((double)place[0] * scale + 0.5), (int32_t)floor((double)place[1] * scale + 0.5), (int32_t)floor((double)place[2] * scale + 0.5) };

	LevelView_FlyPut(world, turn);
}

// Esc (keep false: the saved pose stays, nothing written) or the left press (keep true: the pose shown is written, OBJHEAD1's place and turn)
static void TrackMarkerSnapPut(int32_t const place[3], float const turn[4], bool kept);
static bool SnapLiveEndOfTheSlide(bool keep);

// Every end of a slide comes here. A slide on the picker's new object (attachedNew, above) is put down or given up as a whole: kept, the object stands where the slide shows
// it; given up, the level is put back as it was before the object was made. Any other slide ends as it always has (SnapLiveEndOfTheSlide).
static void SnapLiveEnd(bool keep)
{
	if (!attachedNew)
	{
		SnapLiveEndOfTheSlide(keep);
		return;
	}

	attachedNew = false;   // first, so nothing below ends the attach a second time

	std::vector<char> before;

	before.swap(attachedBefore);   // (let go of here, whichever way it ends)

	if (keep && snapLive)
	{
		// put down: the pose shown written into the level, as the centre ball's release writes it. Not moved: no wall or floor was under the pointer, and the object stays where it
		// was made, at the view
		bool const moved = memcmp(snapNowPlace, snapSavedPlace, sizeof(snapNowPlace)) != 0 || memcmp(snapNowTurn, snapSavedTurn, sizeof(snapNowTurn)) != 0;
		bool const written = SnapLiveEndOfTheSlide(true);
		char const *const slideSaid = statusWords;
		std::string const why = slideSaid ? slideSaid : "";

		attachedWords = "Object " + attachedName + (written ? " placed on the surface" : moved ? " placed at the view (" + why + ")" : " placed at the view (no wall or floor was under the pointer)") +
			"; " + attachedPlacedAs;
		statusWords = attachedWords.c_str();
		return;
	}

	SnapLiveEndOfTheSlide(false);

	// given up: the level put back, only if it is still the one the object was made in, with no edit made since (another level, or an edit made while it followed, is never undone)
	OpenLevelFile *const open = LevelObjects_OpenForEdit();

	if (!open || open != attachedLevel || open->Generation() != attachedGeneration || open->Changes() != attachedChanges || before.empty())
	{
		attachedWords = "Placement: given up, but the level was edited while " + attachedName + " followed the pointer, so it is left as it is now (nothing put back)";
		statusWords = attachedWords.c_str();
		return;
	}

	LevelOpenResult const back = open->PutBackLevel(before);

	if (back != LevelOpenResult::Opened)
	{
		char const *const why = back == LevelOpenResult::LoaderRefused ? "the game's own loader refused it" : back == LevelOpenResult::NothingOpen ? "no level is open" :
			"it couldn't be read or paired again";

		attachedWords = "Placement: given up, but the level couldn't be put back as it was (" + std::string(why) + "): " + attachedName + " is where it was made";
		statusWords = attachedWords.c_str();
		return;
	}

	// The level's bytes are the ones from before (PutBackLevel: the file's own mark too). The editor's mark, Exit's: not changed then and no save since, so not changed now
	if (!attachedWasChanged && copySavedChanges == attachedSavedChanges)
	{
		copySavedChanges = open->Changes();
	}

	LoadTheObjectListAgain();
	PutTheNewObjectInPlay();   // the view loads the level as it was: the object's block gone with it

	if (attachedSelection.kind == host::SelectedKind::Nothing || !host::Selection_Set(attachedSelection))
	{
		host::Selection_Clear();
	}

	specialMode.haveCurrent = attachedSpecialCurrent;
	attachedWords = "Placement: given up, nothing placed (the level as it was)";
	statusWords = attachedWords.c_str();
}

// The slide's own end: false when nothing was written (given up, not moved, or the level refused the pose)
static bool SnapLiveEndOfTheSlide(bool keep)
{
	if (!snapLive)
	{
		return false;
	}

	snapLive = false;

	bool const forSurface = snapForSurface;

	snapForSurface = false;
	surfaceReleaseWaiting = false;

	// Track Editing's (T-3b): the marker flies on (its live copy stays); a left press makes the pose shown the marker's: the 3D cursor its place, its turn the one the keys turn from, the
	// camera's carry counted from here (inteng: DAT_008f4f10 = 0 with the flying marker where the snap put it, 0x4dca24); Escape: the marker as it was (0x4dca33)
	if (snapForTrack)
	{
		snapForTrack = false;

		// kept: the pose shown; Escape: the pose saved at V (the camera may have flown meanwhile, so the carry is counted again from it)
		TrackMarkerSnapPut(keep ? snapNowPlace : snapSavedPlace, keep ? snapNowTurn : snapSavedTurn, keep);
		return false;
	}

	// a player start's slide: its live pose let go of; kept, the pose shown is written through Movable (its place and its turn: a crooked start is his to make)
	if (snapSpecial)
	{
		snapSpecial = false;
		host::MovableLive_Clear();

		if (keep && !SlidStartStillCurrent())
		{
			statusWords = "Placement: given up, the player start is no longer the current object (nothing written)";
			return false;
		}

		if (!keep || (memcmp(snapNowPlace, snapSavedPlace, sizeof(snapNowPlace)) == 0 && memcmp(snapNowTurn, snapSavedTurn, sizeof(snapNowTurn)) == 0))
		{
			statusWords = keep ? "Placement: not moved (no wall or floor was under the pointer)" : "Placement: given up, the object is where it was";
			return false;
		}

		host::MovablePose pose;

		memcpy(pose.place, snapNowPlace, sizeof(pose.place));
		memcpy(pose.turn, snapNowTurn, sizeof(pose.turn));

		host::MovableResult const written = host::Movable_Set(LevelObjects_OpenForEdit(), snapRef, pose);

		if (written != host::MovableResult::Done)
		{
			Answer(std::string("Placement: not moved: ") + host::Movable_ResultWords(written));
			return false;
		}

		LoadTheObjectListAgain();
		statusWords = "Placement: the object stands on the surface (the state line's surfacelast has the place)";
		return true;
	}

	LevelView_FlyEnd();

	if (!keep || (memcmp(snapNowPlace, snapSavedPlace, sizeof(snapNowPlace)) == 0 && memcmp(snapNowTurn, snapSavedTurn, sizeof(snapNowTurn)) == 0))
	{
		if (forSurface)
		{
			statusWords = keep ? "Placement: not moved (no wall or floor was under the pointer)" : "Placement: given up, the object is where it was";
		}

		return false;
	}

	OpenLevelFile *const open = LevelObjects_OpenForEdit();
	host::TrackEditResult const result = open ? host::TrackSetObjectPose(open, snapId, snapNowPlace, snapNowTurn) : host::TrackEditResult::NothingOpen;

	if (result != host::TrackEditResult::Done)
	{
		Answer(std::string(forSurface ? "Placement: not moved: " : "Snap To Vertex: not moved: ") + host::TrackEditWords(result));
		return false;
	}

	// the real object drawn at the pose written (the level's bytes alone never move a block already made: LevelView_PutObjectAt, as the gizmo's release does)
	{
		double const scale = local_scale > 0.0 ? local_scale : 1.0;
		int32_t const world[3] = { (int32_t)floor((double)snapNowPlace[0] * scale + 0.5), (int32_t)floor((double)snapNowPlace[1] * scale + 0.5), (int32_t)floor((double)snapNowPlace[2] * scale + 0.5) };

		LevelView_PutObjectAt(snapId, world, snapNowTurn);
	}

	LoadTheObjectListAgain();

	if (forSurface)
	{
		statusWords = "Placement: the object stands on the surface (the state line's surfacelast has the place)";
	}

	return true;
}

// The start (FUN_004dd280) for a placed object: false when the current object is none of those (a special object keeps the click's snap)
static bool SnapLiveStart()
{
	OpenLevelFile *const open = LevelObjects_OpenForEdit();
	uint8_t id[8];

	if (!open || !open->Level() || host::Selection_Get().kind != host::SelectedKind::Object || !SelectedObjectId(id))
	{
		return false;
	}

	SnapLiveEnd(false);

	if (flyOn)
	{
		PlacementFlyStop();
	}

	if (host::ObjectPose_Get(open, open->Level(), id, snapSavedPlace, snapSavedTurn) != host::MoveRelPolyEditResult::Done || !LevelView_FlyBegin(id))
	{
		Answer("Snap To Vertex: the object's place and turn couldn't be read");
		return true;
	}

	memcpy(snapId, id, sizeof(snapId));
	memcpy(snapNowPlace, snapSavedPlace, sizeof(snapNowPlace));
	memcpy(snapNowTurn, snapSavedTurn, sizeof(snapNowTurn));
	snapLive = true;
	SnapLiveShow(snapNowPlace, snapNowTurn);
	return true;
}

// The start for the CURRENT PLAYER START (the owner, 2026-11-29: "the middle diamond does not work on player start (and because of it I cannot use G/F)"; Bishop: the start
// ONLY, the other special objects on a card): false when the current thing is no player start, or a question of Find's or Edit's holds the screen. Its pose is read through
// Movable (movable_special.cpp: AVPSTART's place, and its matrix as a turn); nothing flies, as nothing does for the gizmo's own drag of a start: its icon is drawn where the
// slide has it (SnapLiveShow, MovableLive_Show). snapId stays all zero: the pick's "the object itself" is never asked for a start (SurfaceLiveFrame).
static bool SnapLiveStartSpecial()
{
	OpenLevelFile *const open = LevelObjects_OpenForEdit();

	if (!open || !open->Level() || !specialMode.haveCurrent || specialMode.kind != host::SpecialKind::PlayerStart || specialMode.ask != host::SpecialAsk::None)
	{
		return false;
	}

	SnapLiveEnd(false);

	if (flyOn)
	{
		PlacementFlyStop();
	}

	host::MovableRef ref;
	host::MovablePose pose;

	ref.kind = host::MovableKind::PlayerStart;
	ref.number = (int32_t)specialMode.number;

	host::MovableResult const read = host::Movable_Get(open, ref, &pose);

	if (read != host::MovableResult::Done)
	{
		Answer(std::string("Placement: the player start's place and turn couldn't be read: ") + host::Movable_ResultWords(read));
		return true;   // (as SnapLiveStart's own: started and over at once, nothing slides)
	}

	memset(snapId, 0, sizeof(snapId));
	memcpy(snapSavedPlace, pose.place, sizeof(snapSavedPlace));
	memcpy(snapSavedTurn, pose.turn, sizeof(snapSavedTurn));
	memcpy(snapNowPlace, snapSavedPlace, sizeof(snapNowPlace));
	memcpy(snapNowTurn, snapSavedTurn, sizeof(snapNowTurn));
	snapRef = ref;
	snapSpecial = true;
	snapLive = true;
	SnapLiveShow(snapNowPlace, snapNowTurn);
	return true;
}

// V IN TRACK EDITING'S END EDIT (T-3b of reassess/track-editing-closeout-vasquez.md; Vasquez 11-17): inteng's state 3 sends V (slot 0xd87a96, 0x4dc8f6-0x4dc902) to FUN_004dd280 as Object
// Placement does, on the FLYING object, which in the end edit is the end marker (F flies it): its place and matrix are saved (DAT_008f4b60.., DAT_008f4bb8..), and every frame it is put back to them
// and snapped under the pointer (0x4dc995-0x4dca28, FUN_004f7000); a left press keeps the snap, Escape (0x4dca33) puts the saved pose back. With the marker not flying, V does nothing.
// Ours: Object Placement's live snap (SnapLiveFrame, SnapToVertex_Pose) on the marker's live copy, from the marker's pose (the 3D cursor, its turn); what is kept is the marker's pose.
static bool TrackSnapLiveStart()
{
	if (!OnTheTrackScreen() || trackEd.state != host::TrackState::EndEdit || !trackFly || !LevelView_FlyActive() || !trackEd.working)
	{
		return false;
	}

	float base[4], turned[4];

	if (!host::TrackEdit_MarkerBase(trackEd, base) || !host::TrackPlay_TurnedBy(base, trackEd.markerTurn[0], trackEd.markerTurn[1], trackEd.markerTurn[2], turned))
	{
		return false;
	}

	SnapLiveEnd(false);
	memcpy(snapId, trackEd.id, sizeof(snapId));
	memcpy(snapSavedPlace, threeCursor, sizeof(snapSavedPlace));
	memcpy(snapSavedTurn, turned, sizeof(snapSavedTurn));
	memcpy(snapNowPlace, snapSavedPlace, sizeof(snapNowPlace));
	memcpy(snapNowTurn, snapSavedTurn, sizeof(snapNowTurn));
	// the pointer where it is now (V is a key: no mouse move need come before the snap's first frame)
	POINT pointer = { -1, -1 };

	if (EditorWindow_PointerOver(hWndMain, &pointer))   // (over the view only)
	{
		snapPointerX = host::TextScale_ToOwn(pointer.x);   // the editor's own pixels (text_scale.h)
		snapPointerY = host::TextScale_ToOwn(pointer.y);
	}

	snapLive = true;
	snapForTrack = true;
	SnapLiveShow(snapNowPlace, snapNowTurn);
	return true;
}

// The track's snap over: the marker at this pose (kept: where the snap put it; Escape: where it was at V), its turn the one the keys turn from, the camera's carry counted from here
static void TrackMarkerSnapPut(int32_t const place[3], float const turn[4], bool kept)
{
	double const scale = local_scale > 0.0 ? local_scale : 1.0;

	memcpy(threeCursor, place, sizeof(threeCursor));

	for (int i = 0; i < 4; i++)
	{
		trackEd.markerBase[i] = turn[i];
	}

	trackEd.markerBaseSet = true;
	trackEd.markerBaseSection = trackEd.current;
	trackEd.markerTurn[0] = trackEd.markerTurn[1] = trackEd.markerTurn[2] = 0.0;

	if (theCamera)
	{
		trackFlyBase[0] = theCamera->turn;
		trackFlyBase[1] = theCamera->look;
		trackFlyBase[2] = theCamera->roll;
		trackFlyOffset[0] = (int32_t)floor((double)threeCursor[0] * scale + 0.5) - theCamera->x;
		trackFlyOffset[1] = (int32_t)floor((double)threeCursor[1] * scale + 0.5) - theCamera->y;
		trackFlyOffset[2] = (int32_t)floor((double)threeCursor[2] * scale + 0.5) - theCamera->z;
	}

	trackDirty = true;
	statusWords = kept ? "Snap To Vertex: the end marker is on the vertex (Finish End Pos Edit takes it)" : "Snap To Vertex: cancelled, the end marker is where it was";
}

// THE FLIP while sliding (Frost 2026-11-24; the owner: "I want "F" for "Flip" each press rotates 90% around an axis, after 4 presses goes to next axis", "So 6x "faces" of a
// cube times 4x angles"): which of the 24 ways a box can stand (surface_turn.h SurfaceFlip_*) the slide starts each frame from, on top of the pose the drag started from; 0 at
// every slide's start. surfaceFlipWords holds the status line's words while they are shown.
static int surfaceFlip = 0;
static std::string surfaceFlipWords;

// P3 PLACEMENT MODE (the owner's addition 11-18, Hicks's plan section 5; inteng had none): the selected placed object slides over walls and floors under the pointer, its base on
// the surface, on Snap To Vertex's live loop: its live copy shows the pose, Esc puts the saved pose back, the left press keeps what is shown (step 3: the gizmo's centre ball starts it and
// its release keeps it). The pointer is in the editor's own pixels. False when neither a placed object nor a player start is current (SnapLiveStart's and
// SnapLiveStartSpecial's own refusals).
static bool SurfaceLiveStart(int pointerX, int pointerY)
{
	// the current start first, as the gizmo takes the current special object before the selection (gizmo_sources.cpp PlacementSource)
	if (!(SnapLiveStartSpecial() || SnapLiveStart()) || !snapLive)
	{
		return false;
	}

	double const scale = local_scale > 0.0 ? local_scale : 1.0;

	if (snapSpecial)
	{
		// a player start's box is its ICON's (editor_icons.h EditorIcon_WorldBox, in the start's own frame as the box below is in the object's): a figure about 2 m tall whose feet
		// are 150 below the start's place, so a start slid onto a floor stands on it as its icon shows
		if (!host::EditorIcon_WorldBox(host::kPlayerStartIconShape, surfaceBoxMinWorld, surfaceBoxMaxWorld))
		{
			SnapLiveEnd(false);
			Answer("Placement: the player start's icon has no box");
			return true;
		}
	}
	else
	{
		int32_t mins[3], maxs[3];

		if (!LevelView_ObjectBox(snapId, mins, maxs))
		{
			SnapLiveEnd(false);
			Answer("Placement: the object's box couldn't be read");
			return true;
		}

		// the whole box, not only its base: with the closest axis the side that meets the surface pushes it out (Bishop's order 11-19)
		for (int i = 0; i < 3; i++)
		{
			int32_t const placeWorld = (int32_t)floor((double)snapSavedPlace[i] * scale + 0.5);

			surfaceBoxMinWorld[i] = mins[i] - placeWorld;
			surfaceBoxMaxWorld[i] = maxs[i] - placeWorld;
		}
	}

	snapForSurface = true;
	snapPointerX = pointerX;
	snapPointerY = pointerY;
	surfaceAlignUp = false;   // every drag starts CLOSEST (the owner, 11-19)
	surfaceAxis = -1;
	surfaceFlip = 0;   // and as it stands (the flip: F)
	statusWords = "Placement: the object follows the wall or floor under the pointer (Esc puts it back); Align: closest axis (G: up to surface)";
	return true;
}

// THE PICKER'S NEW OBJECT ATTACHED TO THE MOUSE (the statics above SnapLiveEnd say what it is). The picker's create (construction_modes_screen.cpp) calls these three.
// PlacementAttachKeep, before the object is made: the level as it is now, kept for a give-up (BuildLevel: the bytes the next save would write), with the editor's changed mark
// and what is selected. False, keeping nothing, when the level can't be built (nor would the object be made then).
bool PlacementAttachKeep()
{
	SnapLiveEnd(false);   // a slide still on ends first

	OpenLevelFile *const open = LevelObjects_OpenForEdit();
	bool built = false;

	try
	{
		built = open && open->BuildLevel(attachedBefore);
	}
	catch (std::bad_alloc const &)
	{
		built = false;
	}

	if (!built)
	{
		std::vector<char>().swap(attachedBefore);
		return false;
	}

	attachedWasChanged = LevelChangedSinceSave();
	attachedSavedChanges = copySavedChanges;
	attachedSelection = host::Selection_Get();
	attachedSpecialCurrent = specialMode.haveCurrent;
	return true;
}

// The object wasn't made after all: nothing to give up
void PlacementAttachDrop()
{
	std::vector<char>().swap(attachedBefore);
}

// The level PlacementAttachKeep kept, for a maker to put back from if it fails, so a click builds the level once (PredatorPickupMake). It stays as it is
// while the object is made: only Keep, Drop and the end of the attached slide (SnapLiveEnd, once PlacementAttachStart has begun it) change it.
// (Added 2026-12-11, Tao 1.)
static std::vector<char> const *PlacementAttachKept()
{
	return &attachedBefore;
}

// After the object is made, and made the current one: it follows the surface under the pointer, as with the centre ball held, with no button held. shownName: its name made safe
// for the screen (ShapePicker_SafeName); placedAs: which game object it was made as (ShapeIdentity_PlacedAsWords), for the words when it is put down. False when the slide
// can't start: the object is then where it was made, at the view, as it was before the attach.
bool PlacementAttachStart(std::string const &shownName, std::string const &placedAs)
{
	OpenLevelFile *const open = LevelObjects_OpenForEdit();

	if (flyOn)
	{
		PlacementFlyStop();   // (a flying copy keeps the view from loading the new object)
	}

	PutTheNewObjectInPlay();   // the view has the new object's block, which the slide's live copy is made from

	// the pointer where it is now (the press was on the picker's tile: no mouse move need come before the slide's first frame)
	int pointerX = -1, pointerY = -1;
	POINT pointer = { -1, -1 };
	if (EditorWindow_PointerOver(hWndMain, &pointer))
	{
		pointerX = host::TextScale_ToOwn(pointer.x);   // the editor's own pixels (text_scale.h)
		pointerY = host::TextScale_ToOwn(pointer.y);
	}

	attachedName = shownName;
	attachedPlacedAs = placedAs;

	if (!open || !SurfaceLiveStart(pointerX, pointerY) || !snapLive || !snapForSurface)
	{
		PlacementAttachDrop();
		return false;
	}

	attachedNew = true;
	attachedLevel = open;
	attachedGeneration = open->Generation();
	attachedChanges = open->Changes();
	attachedWords = "Placing " + shownName + ": it follows the surface under the pointer; left click puts it down, right click or Esc gives it up";
	statusWords = attachedWords.c_str();
	return true;
}

// The owner's G while the centre ball is held (11-19: "as you drag, if you are dragging and press G it aligns objects normal to face normal, pressing again goes back to our 'align
// closest angle'"): the align toggled between CLOSEST and UP; the next frame makes the pose again from the drag's start (SurfaceLiveFrame). False when no placement drag is held:
// G is then the gizmo's own (world / local)
static bool SurfaceAlignKey()
{
	if (!(snapLive && snapForSurface))
	{
		return false;
	}

	// both rules start from the drag's start pose, never the shown one, and CLOSEST keeps its own no-flicker memory while UP is on: G then G at one spot gives back exactly the pose
	// shown before (the owner, 11-19: "what if I press G again?")
	surfaceAlignUp = !surfaceAlignUp;
	statusWords = surfaceAlignUp ? "Align: up to surface (G: closest axis)" : "Align: closest axis (G: up to surface)";
	return true;
}

// THE OWNER'S F while the object slides (2026-11-24, Bishop's order: "F when in slide mode right"): the next of the 24 ways it can stand, in his order (upright, on its left
// side, right, front, back, upside down; four quarter turns about up each; then back to upright); the next frame makes the pose again from the drag's start, flipped. The
// owner: "Flip needs to auto switch to "snap to closest angle" G mode right, or they'll conflict": UP would put the object's own up back onto the surface and undo the flip,
// so the first F in UP switches the slide to CLOSEST, and says so. False when no slide is held: F is then "Fly selected object", as before.
static bool SurfaceFlipKey()
{
	if (!(snapLive && snapForSurface))
	{
		return false;
	}

	bool const switched = surfaceAlignUp;

	surfaceAlignUp = false;
	surfaceFlip = (surfaceFlip + 1) % host::kSurfaceFlipCount;
	surfaceAxis = -1;   // the closest axis looked for again: the flip turned which side is nearest the surface
	surfaceFlipWords = "Flip " + std::to_string(surfaceFlip + 1) + " of " + std::to_string(host::kSurfaceFlipCount) + ": " + host::SurfaceFlip_Words(surfaceFlip) +
		(switched ? "; Align: closest axis, so the flip holds (G: up to surface)" : "") + " (F: the next)";
	statusWords = surfaceFlipWords.c_str();
	return true;
}

// One frame of it: the surface under the pointer (a module's face or another object's), the object turned and placed on it from the pose the drag started from; over nothing, the last
// pose shown stays (surface_place.h SurfacePlace_Live)
static void SurfaceLiveFrame(int32_t viewX, int32_t viewY, int32_t viewWidth, int32_t viewHeight)
{
	OpenLevelFile *const open = LevelObjects_OpenForEdit();

	if (!open || !open->Level() || !theCamera || snapPointerX < 0 || snapPointerY < 0)
	{
		return;
	}

	host::PickReport const pick = PickGame_AtClickLeavingOutTwo(snapPointerX - viewX, snapPointerY - viewY, viewWidth, viewHeight, LevelView_FlyCopyBlock(), LevelView_FlyOriginalBlock());   // the live copy and the real block both left out

	// never the moving object's own face (its live copy is left out of the pick and the real one isn't drawn: this is for safety)
	if (!pick.hasHit || (pick.found != host::PickFound::Module && pick.found != host::PickFound::Object))
	{
		surfaceLast = "nothing under the pointer";
		return;
	}

	if (!snapSpecial && pick.found == host::PickFound::Object && memcmp(pick.objectId, snapId, sizeof(snapId)) == 0)   // (a start is no game object: its icon isn't picked)
	{
		surfaceLast = "the object itself";
		return;
	}

	host::SurfaceLiveInput in = {};

	memcpy(in.hitWorld, pick.hitPoint, sizeof(in.hitWorld));
	memcpy(in.hitNormal, pick.hitNormal, sizeof(in.hitNormal));
	in.cameraWorld[0] = theCamera->x;
	in.cameraWorld[1] = theCamera->y;
	in.cameraWorld[2] = theCamera->z;
	in.scale = local_scale > 0.0 ? local_scale : 1.0;
	memcpy(in.boxMinWorld, surfaceBoxMinWorld, sizeof(in.boxMinWorld));
	memcpy(in.boxMaxWorld, surfaceBoxMaxWorld, sizeof(in.boxMaxWorld));
	memcpy(in.turn, snapSavedTurn, sizeof(in.turn));

	if (surfaceFlip != 0)   // THE FLIP (F): the drag's start pose with the flip done first, in the object's own frame, so the axes snapped and the box pushed out stay its own
	{
		float flip[4], flipped[4];

		host::SurfaceFlip_Turn(surfaceFlip, flip);

		if (host::SurfaceTurn_Then(snapSavedTurn, flip, flipped))
		{
			memcpy(in.turn, flipped, sizeof(in.turn));
		}
	}

	in.canTurn = true;   // a placed object holds a turn (movable.h's table)
	in.align = surfaceAlignUp ? host::SurfaceAlign::Up : host::SurfaceAlign::Closest;   // the owner's rule, 11-19 (G toggles it)
	in.previousAxis = surfaceAxis;

	host::SurfacePlacePose pose;
	std::string const met = std::string(pick.found == host::PickFound::Module ? "module" : "object") + ", normal " + std::to_string(pick.hitNormal[0]) + " " + std::to_string(pick.hitNormal[1]) + " " +
		std::to_string(pick.hitNormal[2]);

	if (host::SurfacePlace_Live(in, &pose))
	{
		memcpy(snapNowPlace, pose.place, sizeof(snapNowPlace));
		memcpy(snapNowTurn, pose.turn, sizeof(snapNowTurn));
		if (!surfaceAlignUp)
		{
			surfaceAxis = pose.axis;   // CLOSEST's own memory (UP's frames don't touch it)
		}

		surfaceLast = met + ", place " + std::to_string(pose.place[0]) + " " + std::to_string(pose.place[1]) + " " + std::to_string(pose.place[2]) + ", axis " + host::SurfaceAxis_Name(pose.axis) +
			(surfaceAlignUp ? " (up to surface)" : " (closest)") + ", turn " + std::to_string((long long)floor(pose.turn[0] * 10000.0 + 0.5)) + " " +
			std::to_string((long long)floor(pose.turn[1] * 10000.0 + 0.5)) + " " + std::to_string((long long)floor(pose.turn[2] * 10000.0 + 0.5)) + " " +
			std::to_string((long long)floor(pose.turn[3] * 10000.0 + 0.5));
	}
	else
	{
		surfaceLast = met + ": refused";
	}
}

// Every frame while it is on, after the frame was drawn (its list of what is on screen is the pick's): the saved pose, then the snap under the pointer
// viewX, viewY: the 3D view's top left in the editor's own pixels (the split screen's bottom right quarter, else 0 0), viewWidth x viewHeight its size: the pointer is counted
// from there, as the picks count theirs (pickX = at.x - threeMainBox.x)
static void SnapLiveFrame(int32_t viewX, int32_t viewY, int32_t viewWidth, int32_t viewHeight)
{
	if (!snapLive)
	{
		return;
	}

	// Track Editing's snap ends, the marker as it was, when the end edit or the marker's flight is over (Finish End, Stop, F, Shift+T, another screen)
	if (snapForTrack && (!OnTheTrackScreen() || trackEd.state != host::TrackState::EndEdit || !trackFly))
	{
		SnapLiveEnd(false);
		return;
	}

	// a player start's slide ends, the start where it was, as soon as that start is no longer the current object (SlidStartStillCurrent)
	if (snapSpecial && !SlidStartStillCurrent())
	{
		SnapLiveEnd(false);
		statusWords = "Placement: given up, the player start is no longer the current object (nothing written)";
		return;
	}

	snapViewHeight = viewY + viewHeight;   // (the help lines sit above the 3D view's bottom, the window's on the split screen too)

	// P3 placement mode: the surface under the pointer instead of a vertex
	if (snapForSurface)
	{
		SurfaceLiveFrame(viewX, viewY, viewWidth, viewHeight);
		SnapLiveShow(snapNowPlace, snapNowTurn);

		// the ball let go: this frame's cast was at the release's pointer, so its pose is kept now
		if (surfaceReleaseWaiting)
		{
			SnapLiveEnd(true);
		}

		return;
	}

	memcpy(snapNowPlace, snapSavedPlace, sizeof(snapNowPlace));   // 0x4da865-0x4da89b: back to the saved place and matrix first
	memcpy(snapNowTurn, snapSavedTurn, sizeof(snapNowTurn));

	OpenLevelFile *const open = LevelObjects_OpenForEdit();

	if (open && open->Level() && snapPointerX >= 0 && snapPointerY >= 0)
	{
		host::PickReport const pick = PickGame_AtClickLeavingOut(snapPointerX - viewX, snapPointerY - viewY, viewWidth, viewHeight, LevelView_FlyCopyBlock());
		uint8_t target[8];
		bool found = false;

		if (pick.hasHit && pick.found == host::PickFound::Object)
		{
			memcpy(target, pick.objectId, sizeof(target));
			found = true;
		}
		else if (pick.hasHit && pick.found == host::PickFound::Module)
		{
			found = ModuleObject(open, pick.moduleIndex, target);
		}

		// another object under the pointer, and the point on it (FUN_00473680); nothing hit: nothing moves (0x4f72be)
		if (found && memcmp(target, snapId, sizeof(target)) != 0)
		{
			double const scale = local_scale > 0.0 ? local_scale : 1.0;
			double const point[3] = { (double)pick.hitPoint[0] / scale, (double)pick.hitPoint[1] / scale, (double)pick.hitPoint[2] / scale };
			bool const align = keyDown[kKeyShift] || EditorWindow_KeyHeld(kKeyShift);   // 0x4da8a4: DAT_00d87a5e, the Shift slot
			int32_t place[3];
			float turn[4];

			if (host::SnapToVertex_Pose(open, open->Level(), snapId, target, point, pick.polygonNumber, align, place, turn, snapForTrack ? snapSavedPlace : nullptr, snapForTrack ? snapSavedTurn : nullptr) == host::MoveRelPolyEditResult::Done)
			{
				memcpy(snapNowPlace, place, sizeof(snapNowPlace));
				memcpy(snapNowTurn, turn, sizeof(snapNowTurn));
			}
		}
	}

	SnapLiveShow(snapNowPlace, snapNowTurn);
}

static bool PlacementKey(WPARAM key, bool shift)
{
	if (barScreen >= host::kIntengScreenCount || KeyHeldNow(kKeyCtrl))
	{
		return false;
	}

	char const *const screen = host::kIntengScreens[barScreen].name;

	if (strcmp(screen, "Object Placement") != 0 && strcmp(screen, "Placement mode 1 (sounds)") != 0)
	{
		return false;
	}

	bool const sounds = strcmp(screen, "Object Placement") != 0;

	// the picker's object following the mouse: none of the screen's own keys runs (the key chain refuses them first; this is for any other way here), the camera's go on
	if (!IsAMoveKey(key) && key != kKeyInsert && key != kKeyHome && PlacementAttachRefuses())
	{
		return true;
	}

	// OP-91: ',' and '.' (slots 0xd87afc / 0xd87afe) step the current object's alternate locations: Prev and Next (FUN_004df990 / FUN_004df8c0, OP-37), from the object's +0x34 (FUN_004e01e0),
	// which runs each frame in mode 0 with Gravity off (0x4dc144). Ours: for a placed object (our Alt Locations' own reach); no current object: nothing, the key goes on
	if ((key == kKeyComma || key == kKeyPeriod) && !sounds && trackEd.state == host::TrackState::Off && !PlacementGravityOn())
	{
		uint8_t id[8];

		if (!SelectedObjectId(id) && !specialMode.haveCurrent)   // a current special object's too (OP-91: +0x34 of every class but the player start and the hierarchy)
		{
			return false;
		}

		AltLocationCommand(key == kKeyPeriod ? 0x67 : 0x68);
		return true;
	}

	if (key == kKeyBackspace)
	{
		host::Selection_Clear();
		specialMode.haveCurrent = false;
		placedHierarchyCurrent = -1;
		// OP-82 (V-3): FUN_004d64a0(0) leaves the split screen's views where they are
		Answer("Deselected");
		return true;
	}

	if (key == 'R' && !IsAMoveKey(key))
	{
		// OP-114 (V-16): R and Shift+R are fly keys: FUN_004d9af0 0x4dc37f-0x4dc385 skips them unless an object flies (DAT_008f4f44); not flying, nothing
		if (!flyOn)
		{
			return true;
		}

		if (cameraLinked)
		{
			PlacementCameraUnlink(true);
			Answer("Camera link to object: off");
		}
		else
		{
			int32_t world[3];
			int32_t radius = 1000;

			if (!LinkedObjectWorld(world, &radius))
			{
				Answer("Camera link to object: select an object first");
			}
			else
			{
				cameraLinked = true;
				cameraLinkDistance = shift ? 0 : radius * 2;
				Answer(shift ? "Camera link to object: on, the camera at the centre of the object" :
					"Camera link to object: on, 2 radii back (the camera turns with the object; hold C: numpad 8 / 2 and 4 / 6 swing it round, A / Z bring it nearer or farther)");
			}
		}

		return true;
	}

	if (key == kFlyKey && !shift && !IsAMoveKey(key))
	{
		// OP-85 (V-6): the fly (J, inteng's F) needs Gravity off (0x4dc13a); with it on, nothing
		if (PlacementGravityOn())
		{
			return true;
		}

		if (flyOn)
		{
			PlacementFlyStop();
		}
		else
		{
			int32_t world[3];
			bool special = false;

			if (!LinkedObjectWorld(world, nullptr, &special, flyId))
			{
				Answer("Fly selected object: select an object first");
			}
			else
			{
				flyOn = true;
				flyIsSpecial = special;
				flyIsHierarchy = linkedWasHierarchy;   // a placed hierarchy (V-6): no live copy of a placed object (flyId is not its)
				flyHierarchy = placedHierarchyCurrent;
				flyKind = specialMode.kind;
				flyNumber = specialMode.number;
				flyCameraSpeedKept = speedUnits;   // OP-110: DAT_008f4e88 = DAT_005f071c; DAT_005f071c = DAT_005e51b4; the link off (DAT_005e78bc = 0)
				speedUnits = flySpeedUnits;
				cameraLinked = false;
				flyTurnAcc[0] = flyTurnAcc[1] = flyTurnAcc[2] = 0;
				flyRelAxes = false;
				flyIncBox = false;
				flyWorld[0] = world[0];
				flyWorld[1] = world[1];
				flyWorld[2] = world[2];

				// its glide is the one it had when it was last let go (the block's +0x168: the start leaves it as it is)
				auto const glided = flyGlides.find(FlyGlideKey());

				flyGlide = glided == flyGlides.end() ? 0 : glided->second;
				flyGlideCarry[0] = flyGlideCarry[1] = flyGlideCarry[2] = 0.0;
				flyReal = false;

				if (!special && !flyIsHierarchy)
				{
					OpenLevelFile *const flyOpen = LevelObjects_OpenForEdit();
					int32_t startPlace[3];

					if (flyOpen && host::TrackObjectPlace(flyOpen, flyId, startPlace, flyStartQuat) && LevelView_FlyBegin(flyId))
					{
						flyReal = true;
						memcpy(flyTurnNow, flyStartQuat, sizeof(flyTurnNow));

						// its own matrix, as the game holds it (the live copy's ObMat is the object's: LevelView_FlyBegin), and no part of a turn carried yet (A-7)
						LevelView_FlyMatrix(flyMatrix);
						flyTurnCarry[0] = flyTurnCarry[1] = flyTurnCarry[2] = 0;
					}
				}

				Answer("Fly selected object: on (the movement keys move the object, the camera stays; R links the camera to it; J again lets it go there)");
			}
		}

		return true;
	}

	if ((key == 'X' || key == 'B') && !shift && !IsAMoveKey(key) && flyOn)
	{
		FlySwitchKey(key == 'X');
		return true;
	}

	if (key == 'L' && !shift && !IsAMoveKey(key))
	{
		// OP-86 (V-7): L needs Gravity off (0x4dc13a), state 0 or 3 (0x4dc14f: no track loaded, or its end being edited) and a current object (0x4dc124); then THAT object's mark flips
		std::string const key = PlacementCurrentKey();

		if (PlacementGravityOn() || !(trackEd.state == host::TrackState::Off || trackEd.state == host::TrackState::EndEdit) || key.empty())
		{
			return true;
		}

		if (placementNoCollide.count(key) != 0)
		{
			placementNoCollide.erase(key);
		}
		else
		{
			placementNoCollide.insert(key);
		}

		Answer(PlacementCurrentCollides() ? "Collisions: on for the current object" : "Collisions: off for the current object");
		return true;
	}

	if (key == kKeyTab)
	{
		// Tab: Enter Strategy Mode (inteng's help): the Construction hub's Strategy Data item
		ShowTheScreen(host::kIntengHub);

		bool const entered = PressTheBarItem("Strategy Data: Normal");

		// entered from Object Placement (DAT_0091493c): Tab and Exit there go back to Object Placement, not to the hub (FUN_00524e90 0x524eca)
		strategyFromPlacement = entered;
		Answer(entered ? "Strategy mode" : "Strategy mode: the item is not on the bar");
		return true;
	}

	// Shift+T: "Updating track positions" (FUN_004efd50, OP-83): T without Shift turns the text off and on (below)
	if (shift && key == 'T')
	{
		UpdateTrackPositions();
		return true;
	}

	if (shift || IsAMoveKey(key))
	{
		return false;
	}

	switch (key)
	{
	case 'T':
		placementText = !placementText;
		Answer(placementText ? "Text: on" : "Text: off");
		return true;

	case 'S':
		SplitScreenCommand();
		return true;

	case 'D':
		// OP-46 (FUN_004d9af0 0x4da131-0x4da17e): FUN_004d58e0 with the current object's place, else the VIEW's; it does nothing while the split screen is off (DAT_008f4f60 == 0)
		if (!placementSplit)
		{
			Answer("Centre view on object: only in the split screen mode (S)");
		}
		else
		{
			SplitCentreOnCurrent();
			Answer("The split screen is centred on the current object (on the view when there is none)");
		}

		return true;

	case 'E':
		SpecialRunCommand(0x18, sounds);
		return true;

	case 'P':
		if (!sounds)
		{
			PlacementDuplicate();
			return true;
		}

		return false;

	case 'V':
		SnapToVertexStart();
		return true;

	case 'Q':
		// OP-90 (V-11): Q is read inside the current object's per-frame +0x30, which runs only with Gravity off (0x4dc13a); with it on, nothing
		if (PlacementGravityOn())
		{
			return true;
		}

		if (specialMode.haveCurrent && specialMode.kind == host::SpecialKind::ParticleGenerator)
		{
			// OP-90 (V-11): FUN_004e7100 waits for a press on ANY block (FUN_00559720), a module too; a press on nothing keeps it waiting, a right press ends it with nothing changed
			bool const waiting = host::ClickMode_Start(kClickParentGenerator, host::ClickWants::Polygon, "Click on parent for generator");

			parentWaiting = waiting;   // the right button ends it (kMsgRightUp, FUN_004e7100 0x4e7184)
			Answer(waiting ? "Click on parent for generator (right button or Esc: cancel)" : "That command can't wait for a click");
		}
		else
		{
			Answer("Set particle generator parent: select a particle generator first");
		}

		return true;

	default:
		return false;
	}
}

static void ParentClicked(host::PickReport const &report)
{
	OpenLevelFile *const open = LevelObjects_OpenForEdit();
	uint8_t target[8] = { 0, 0, 0, 0, 0, 0, 0, 0 };   // the null ID (DAT_00914930/34): "None"

	parentWaiting = false;

	if (!open || !open->Level())
	{
		Answer("Click on parent for generator: no level");
		return;
	}

	// OP-90 (V-11), FUN_004e7100 0x4e7184-0x4e71d7: a block whose rif object (+0x154) is a PLACED object (its definition's 0x400, FUN_004d0fc0; poly_counts' `placed`) becomes the parent
	// (+0x60/+0x64 = its ID +0x9c/+0xa0); the generator's own block, a module, or any other block makes the parent the null ID
	if (report.found == host::PickFound::Object)
	{
		for (host::PolyCountRow const &one : placementRows)
		{
			if (one.placed && memcmp(one.id, report.objectId, 8) == 0)
			{
				memcpy(target, report.objectId, 8);
				break;
			}
		}
	}

	Answer(host::SpecialMode_SetParent(open, &specialMode, target).answer);
}

// Space plays / stops, comma and period step one keyframe back / forward, Home and End take the previous / next sequence of the hierarchy (the keys are ours). True when the key was one of these and a model is shown.
static bool HierarchyKey(WPARAM key)
{
	if (onHierarchy && HierarchyModeKey(key))
	{
		return true;
	}

	if (!HierarchyView_IsShown())
	{
		return false;
	}

	bool const shift = ShiftDown();
	bool const inMode = onHierarchy && hierarchyModelOpen;
	DWORD const answerWas = hierarchyAnswerUntil;   // a key whose command gave an answer (the time keys, the sound keys) keeps those words; the position words are for the other keys

	// (Space was ours: inteng's keys are P to start and O to stop; Shift+P / Shift+O, the delta's, are HierarchyModeKey's)
	if (key == 'P' || key == 'O')
	{
		HierarchyView_Play(key == 'P', true, hierarchyPlayAll);   // the main only unless Y's switch is on (FUN_0047b8b0 0x47b8c3)
	}
	else if (key == 'N' || key == 'M')
	{
		// N (0x3b, FUN_00479290) / M (0x3a, FUN_00479110): the main to its previous / next key frame; with Y on the turret and the deltas by the same time (HP-78)
		HierarchyView_StepFrame(key == 'M' ? 1 : -1, hierarchyPlayAll);
	}
	else if ((key == kKeyPlus || key == kKeyMinus) && shift)
	{
		// Shift + and Shift -: the delta sequence's time (commands 0xf / 0x10), as + and - do the main one's
		if (!inMode)
		{
			Answer("Delta time: open a model with Select Hierarchy first");
			return true;
		}

		HierarchyRunCommand(key == kKeyPlus ? 0xf : 0x10);
	}
	else if (key == kKeyPlus || key == kKeyMinus)
	{
		if (inMode)
		{
			HierarchyRunCommand(key == kKeyPlus ? 0xd : 0xe);
			HierarchyView_ChangeTime(hierarchyMode.sequenceMs - HierarchyView_SequenceMilliseconds());
		}
		else
		{
			HierarchyView_ChangeTime(key == kKeyPlus ? 100 : -100);
		}
	}
	else if (key == kKeyComma || key == kKeyPeriod)
	{
		// , and . are HELD keys in inteng (key slots 0xd87afc / 0xd87afe read each frame, FUN_004889d0 0x489f9d-0x48a030): the frame loop scrubs (HierarchyScrubEveryFrame); a press does nothing more
	}
	else if (key == 'K' || key == 'L')
	{
		// inteng's K / L: the key translator FUN_0048cde0 gives K 0x64 and L 0x65 (the exe's key table 0x48d16c -> 0x48d0e4, Drake); 0x64 is FUN_0047b800, the player's +0x80 += 10 kept to
		// 0..359, and 0x65 FUN_0047b820, += 350 (10 the other way). So K adds 10 and L takes 10 away (reassess/hierarchy-deltas-vasquez.md; it was the other way round here)
		HierarchyView_TurnTurret(key == 'K' ? 10 : -10);
		hierarchyWords = "Hierarchy: turret elevation " + std::to_string(HierarchyView_Elevation()) + " degrees" + (HierarchyView_HasTurret() ? "" : " (this hierarchy has no turret section: nothing turns)");
		statusWords = hierarchyWords.c_str();
		return true;
	}
	else if (key == 'R')
	{
		HierarchyView_RestartAll();   // inteng's R: every sequence's position back to 0
	}
	else if (key == 'Y')
	{
		// Y (FUN_0048cde0 -> 0x67, case 0x67 0x489d30): the player's +0x88 flips, "Play commands affect all sequences": P / O (FUN_0047b8b0 0x47b8c3) and , / . (FUN_0047b9c0) then act on the turret
		// and the deltas as well; the text row says so at x 200 (0x48a088), no other words (hierarchy-play-frost.md HP-4)
		hierarchyPlayAll = !hierarchyPlayAll;

		if (HierarchyView_ToggleTurretFollows() != hierarchyPlayAll)
		{
			HierarchyView_ToggleTurretFollows();
		}

		return true;
	}
	else if (key == 'T' && shift)
	{
		// Add 'turret delta' (0x7, Shift+T: the key translator FUN_0048cde0 0x48ce58; AvP's menus do not carry it): FUN_0048c070, in its order, with inteng's MESSAGE BOXES (FUN_00474030 +
		// FUN_0057c800(100, 100)): no hierarchy: "Please select hierarchy first"; no turret section (player +0x21, "dum turret"): "This hierarchy hasn't got a turret section"; then the main sequence
		// and the sequences (case 0x07 of hierarchy_mode); then "Select Turret Sequence" and the chosen sequence plays on the sections under the turret (reassess/hierarchy-deltas-vasquez.md HD-18)
		if (!inMode || hierarchyMode.hierarchy.empty())
		{
			DialogMessage("Please select hierarchy first");
			return true;
		}

		if (!HierarchyView_HasTurret())
		{
			DialogMessage("This hierarchy hasn't got a turret section");
			return true;
		}

		HierarchyRunCommand(0x07);
		promptSwallow = promptFor != kPromptNone ? 'g' : 0;   // the key's own letter (G, or T with Shift) arrives as a character next
		if (promptSwallow && key == 'T')
		{
			promptSwallow = 't';
		}

		return true;
	}
	else if (inMode && ((key >= '0' && key <= '9') || key == 'Q'))
	{
		hierarchyMode.position = HierarchyView_Position();
		HierarchyRunCommand(key == 'Q' ? (shift ? 0x51 : 0x50) : (shift ? 0x26 : 0x15) + (int32_t)(key - '0'));
	}
	else if (inMode && !shift && (key == 'D' || key == 'F'))
	{
		// D / F: the previous / next sequence (FUN_0048cde0: D -> 0x40, F -> 0x3f; reassess/hierarchy-play-frost.md HP-11 / HP-12), on the Hierarchy screen. DECIDED PH-14 (Drake 11-18): in Object
		// Placement a placed hierarchy's frame (FUN_004e9cb0) reads only ',' and '.', so there D re-centres the split screen (0x4da131) and F flies it (0x4dc14f, V-6): the keys go on to the mode
		HierarchyStepSequence(key == 'F' ? 1 : -1);
	}
	else if (key == kKeyHome || key == kKeyEnd)
	{
		if (inMode)
		{
			std::vector<host::SequenceInfo> sequences;

			if (host::HierarchyEdit_Sequences(&hierarchyModelFile, hierarchyMode.hierarchy, &sequences) == host::HierarchyEditResult::Done && !sequences.empty())
			{
				size_t const now = hierarchyMode.sequenceSelected && hierarchyMode.sequence < sequences.size() ? hierarchyMode.sequence : 0;

				hierarchyMode.sequence = (now + (key == kKeyEnd ? 1 : sequences.size() - 1)) % sequences.size();
				hierarchyMode.sequenceSelected = true;
			}
		}
		else
		{
			std::vector<HierarchyViewSequence> sequences;
			int sequence = 0, sub = 0;

			if (HierarchyView_Sequences(&sequences) && !sequences.empty() && HierarchyView_CurrentSequence(&sequence, &sub))
			{
				size_t at = 0;

				for (size_t i = 0; i < sequences.size(); i++)
				{
					at = sequences[i].sequence == sequence && sequences[i].sub == sub ? i : at;
				}

				at = (at + (key == kKeyEnd ? 1 : sequences.size() - 1)) % sequences.size();
				HierarchyView_SetSequence(sequences[at].sequence, sequences[at].sub);
			}
		}
	}
	else
	{
		return false;
	}

	HierarchySyncView();

	if (hierarchyAnswerUntil == answerWas)
	{
		HierarchyStatus();
	}

	return true;
}
// (TEXTURE MAPPING: in texture_map_screen.cpp)

void RunAction(int32_t id)
{
	if (PlacementAttachRefuses()) return;   // the picker's object follows the mouse: no command runs until it is put down or given up (PlacementAttachRefuses)
	if (AutoPlotCommand_ItemWaits(id)) return;   // AN EDIT WAITS FOR THE PLOT (autoplot_waits.h): while Alien auto waypoint plots, what would change the level waits, and the status line says so
	if (host::AllStockMapsScreen_ItemWaits(id)) return;   // ... and for All stock maps' whole run (all_stock_maps_screen.h), its levels' opening and saving included

	// #161, THE AVPX-ONLY NOTICE (avpx_only_notice.h): the first pick in this run of an item of an AvPx-only tool (Sky Map, its sun, the rain, the water, the
	// waterfall) shows the tool's notice first, and the item runs when the notice is closed; every other pick runs at once
	if (host::IntengItem const *const picked = host::IntengMenus_Find(id))
	{
		host::AvpxOnlyTool const tool = host::AvpxOnlyNotice_ToolOf(picked->work, picked->command);

		if (tool != host::AvpxOnlyTool::Count && host::AvpxOnlyNotice_Due(tool))
		{
			host::AvpxOnlyNotice_Then(tool, [id]() { RunAction(id); });
			return;
		}
	}

	EditorHostState host = {};

	host.running = running;
	host.screen = barScreen;
	host.prompt = kPromptNone;

	// The editor's own items and inteng's, through the bar's one door (editor_bar.h)
	if (!EditorBar_Run(id, &host))
	{
		return;
	}

	// An Options text size (the owner's addition, text_scale.h): set at once and kept; the next frame lays the panels out again; its tick is drawn from the scale every frame
	if (host.textScaleStep != 0) { statusWords = host::TextScale_Choose(host.textScaleStep, layoutSettingsFile); }

	// An Options switch (editor_options.h): flipped, kept in the settings file, said on the status line; its tick is drawn from the state every frame
	if (host.optionToggle != 0)
	{
		bool *const slot = host.optionToggle == 1 ? &editorOptions.selectByPolygons : host.optionToggle == 2 ? &editorOptions.preferBmp : &editorOptions.polygonViewDistance;
		char const *const key = host.optionToggle == 1 ? "SelectByPolygons" : host.optionToggle == 2 ? "PreferBmp" : "PolygonViewDistance";
		static std::string optionWords;

		*slot = !*slot;
		R_SetEditorPreferBmp(editorOptions.preferBmp);   // read by the level's picture loader at the next open (bible-check.md M-4)
		optionWords = host.optionToggle == 1 ? (*slot ? "Select by polygons: on (a click takes the object under the pointer)" : "Select by polygons: off (a click takes the object whose centre is nearest the pointer)")
			: host.optionToggle == 2 ? (*slot ? "Prefer .BMP over .RIM: on (the pictures of the next level opened are tried as .bmp first)" : "Prefer .BMP over .RIM: off")
			: (*slot ? "Use Polygon View Distance: on (the view distance cuts the level polygon by polygon)" : "Use Polygon View Distance: off");

		if (!layoutSettingsFile[0] || !host::EditorOptions_Save(layoutSettingsFile, key, *slot))
		{
			optionWords += " - the setting could not be written to the settings file";
		}

		statusWords = optionWords.c_str();
	}

	// An item of Track Editing's bars that DOES something (an item that says it is not done does nothing, and so shows no other page): the page its command shows, as inteng's handler does (track_pages.h)
	if (IsTheTrackScreen(barScreen) && host.screen == barScreen)
	{
		host::IntengItem const *const done = host::IntengMenus_Find(id);

		if (done && done->work != host::IntengWork::None)
		{
			ShowTrackPageAfter(done->command);
		}
	}

	if (host.toggleObjectList)
	{
		ToggleTheObjectList();
	}

	// Taking an object out of the level, or adding a copy of one (S5): the bar gave no status words for these, so each says its own
	if (host.deleteSelectedObject)
	{
		DeleteTheSelectedObject();
	}

	if (host.createLikeSelected)
	{
		PlacementDuplicate();
	}

	if (host.copyTrack)
	{
		CopyTheTrack();
	}

	if (host.pasteTrackAbsolute)
	{
		PasteTheTrackAbsolute();
		host.screen = barScreen;
	}

	if (host.pasteTrackRelative)
	{
		PasteTheTrackRelative();
		host.screen = barScreen;
	}

	if (host.setBaseModule)
	{
		SetTheBaseModule();
	}

	if (host.changeType != 0)
	{
		ChangeTheObjectType(host.changeType);
	}

	if (host.pathCommand != 0)
	{
		PathModeCommand(host.pathCommand);
	}

	if (host.strategyCommand != 0)
	{
		StrategyModeCommand(host.strategyCommand);
	}

	// WAYPOINT'S EXIT in a deeper mode goes back one mode (FUN_00583c10: the waypoints are written, mode 0 again), it is not the screen's Exit: the command is taken by the mode (DoWaypointCommand, below)
	if (host.exitMode && barScreen < host::kIntengScreenCount && strcmp(host::kIntengScreens[barScreen].name, "Waypoint") == 0 && waypointMode.Mode() != 0)
	{
		host.exitMode = false;
		host.waypointCommand = 2;
		host.waypointAsked = true;
	}

	// Light Sourcing's Exit: its write-back (every light un-hidden, bits 0x300 out of the engine's lights) comes BEFORE the mode's Exit saves the copy
	if (host.exitMode && host.lightWork == kLightExit)
	{
		RunLightWork(kLightExit);
		host.lightWork = kLightNone;
	}

	if (host.exitMode)
	{
		ExitTheMode();
		host.screen = barScreen;
	}

	if (host.trackCommand != 0)
	{
		TrackEditCommand(host.trackCommand);
		host.screen = barScreen;   // Stop Track Edit may have shown another screen already
	}

	// Acoustic Mode's items: Exit (0xa, FUN_004f56c0) goes back to Object Placement (the screen change below lets go of the picks: AcousticLeave); the others are AcousticCommand's
	if (host.acousticCommand == 0xa)
	{
		host.screen = ScreenOfName("Object Placement");
	}
	else if (host.acousticCommand != 0)
	{
		AcousticCommand(host.acousticCommand);
	}

	// OP-47 (V-21): the alternate-location commands 0x64, 0x65, 0x66, 0x67, 0x68 (0x4dc235-0x4dc28d), Move relative 0x1c and Replace 0x1d need Gravity off (FUN_004d9af0 0x4dc1fe); with it on, nothing
	if (host.altLocation != 0 && (host.altLocation == 0x69 || !PlacementGravityOn()))   // 0x69 is read before the Gravity block (0x4dc0a3); the others inside it
	{
		AltLocationCommand(host.altLocation);
	}

	if (host.quickCreate != 0)
	{
		QuickCreateAtTheView(host.quickCreate);
	}

	if (host.moveRelToPoly)
	{
		StartMoveRelPoly();
	}

	if (host.moveCentre != 0)
	{
		MoveTheCentre(host.moveCentre == 1);
	}

	if (host.recalculateNormals)
	{
		RecalculateTheNormals();
	}

	if (host.moduleOverlaps)
	{
		ToggleModuleOverlaps();

		if (!moduleOverlapsOn)
		{
			std::string const saved = ModuleOverlapsOffLeavesTheHub();   // FUN_00445270: the hub left and started again
			std::string const offWords = "Module Overlaps off" + (saved.empty() ? std::string() : "; " + saved);

			statusWords = offWords.c_str();   // statusWords keeps a copy (status_words.h)
		}
	}

	if (host.takeScreenshot)
	{
		TakeAScreenshot();
	}

	// Save a copy (S3d): says where it went itself. On Strategy Data (its bar's Save, the flag pages' too: FUN_00524e90 / FUN_00525700 -> FUN_005282d0) every switch's Links first (S-K61-3)
	if (host.saveCopy)
	{
		if (OnStrategyScreen())
		{
			StrategySave();
		}
		else
		{
			std::string const placedRefused = SaveEveryPlacedShape();   // Object Placement's Save (0xe): every placed shape's save first (OP-130a, TB-L2)

			SaveTheCopy();

			if (!placedRefused.empty())
			{
				statusWords = AfterThePlacedSave(placedRefused, savedWords).c_str();   // copied (status_words.h); with no refusal the line keeps the save's own words, as before
			}
		}
	}

	// The level's settings in the field panel (L)
	if (host.levelSettings)
	{
		ShowTheLevelSettings();
	}

	if (host.prompt != kPromptNone)
	{
		OpenAPrompt(host.prompt);
	}

	// Light Sourcing's bar items (M-3)
	if (host.lightWork != kLightNone)
	{
		RunLightWork(host.lightWork);
	}

	// Construction's Keys - Mode: inteng copies its text and shows it (FUN_00445280); here it is a text over the level, closed by any key or press
	if (host.showConstructionKeys)
	{
		textPanelText = kIntengConstructionKeysText;
		memset(keyDown, 0, sizeof(keyDown));
	}

	// Construction's Keys - Movement (0x2be, FUN_004452b0 0x445f40 -> FUN_005573c0): the camera keys' text, the one Texture Map's Help > Movement shows (the words at 0x600394), on the
	// shared text screen (FUN_004724f0), closed by any key or press (TB-C6)
	if (host.showMovementKeys)
	{
		textPanelText = kIntengTextureMapMovementText;
		memset(keyDown, 0, sizeof(keyDown));
	}

	// Object Placement's Keys (0x53): FUN_004724f0 over the key list of FUN_004d9af0
	if (host.showPlacementKeys)
	{
		textPanelText = kIntengPlacementKeysText;
		memset(keyDown, 0, sizeof(keyDown));
	}

	// Module Linking's Help (0xd2, FUN_004c0ed0): inteng copies its text and shows it (FUN_004724f0)
	if (host.showLinkHelp)
	{
		textPanelText = kIntengLinkHelpText;
		memset(keyDown, 0, sizeof(keyDown));
	}

	// Command, then click (P4): an item that waits for the next click in the view. The status line says what it waits for; Esc cancels.
	if (host.clickWants != 0)
	{
		if (host::ClickMode_Start(host.clickCommand, static_cast<host::ClickWants>(host.clickWants), host.clickWords))
		{
			statusWords = host::ClickMode_Words();
		}
		else
		{
			statusWords = "That command can't wait for a click";
		}
	}

	if (host.chooserOp != kChooserNone && !(host.chooserOp == kChooserStart && PlacementGravityOn()))
	{
		ShapeChooserCommand(host.chooserOp, &host.screen);
	}

	if (host.hierarchyCommand != 0)
	{
		HierarchyRunCommand(host.hierarchyCommand);
	}

	if (host.placedHierarchyCommand != 0)
	{
		PlacedHierarchyCommand(host.placedHierarchyCommand);
	}

	// Shape Mode's Shape menu (shape_mode.h)
	if (host.shapeModeCommand == host::kShapeModeResetCommand)
	{
		shapeModeWords = host::ShapeMode_ResetView();
		statusWords = shapeModeWords.c_str();
	}
	else if (host.shapeModeCommand == host::kShapeModePiecesCommand)
	{
		shapeModeWords = host::ShapeMode_TogglePieces();
		statusWords = shapeModeWords.c_str();
	}
	else if (host.shapeModeCommand == host::kShapeModeSliceCommand)
	{
		host::ShapeModeWindow_Open();   // the slicer's window (shape_mode_window.h)
	}
	else if (host.shapeModeCommand == host::kShapeModePiecesListCommand)
	{
		host::ShapeModeWindow_OpenPieces();   // the stack view's list of the shape's own pieces (shape_mode_window.h)
	}
	else if (host.shapeModeCommand == host::kShapeModePullApartCommand)
	{
		shapeModeWords = host::ShapeMode_TogglePullApart();
		statusWords = shapeModeWords.c_str();
	}
	else if (host.shapeModeCommand == host::kShapeModeEditCommand)
	{
		shapeModeWords = host::ShapeMode_ToggleEdit();
		statusWords = shapeModeWords.c_str();
	}
	else if (host.shapeModeCommand == host::kShapeModeDeleteCommand)
	{
		shapeModeWords = host::ShapeMode_DeletePicked();   // the gizmo's picked piece taken out of the working pieces (shape_mode.h)
		statusWords = shapeModeWords.c_str();
	}
	else if (host.shapeModeCommand == host::kShapeModeHelpCommand)
	{
		host::ShapeModeHelp_Open();   // the table of the Shape menu: what each item does and whether it changes the level (shape_mode_help.h)
	}
	else if (host.shapeModeCommand == host::kShapeModeRemoveCommand)
	{
		host::ShapeModeWindow_OpenRemove();   // the question, then the pieces taken out of the level on the mapper's yes (shape_mode_window.h)
	}
	else if (host.shapeModeCommand == host::kShapeModeApplyCommand)
	{
		host::ShapeModeWindow_OpenApply();   // the question, then the pieces written into the level on the mapper's yes (shape_mode_window.h)
	}
	else if (host.shapeModeCommand == host::kShapeModePutBackCommand)
	{
		shapeModeWords = host::ShapeMode_PutBackApplied();
		statusWords = shapeModeWords.c_str();
	}
	else if (host.shapeModeCommand == host::kShapeModePlayCommand)
	{
		shapeModeWords = host::ShapeMode_PlayStart();
		statusWords = shapeModeWords.c_str();
	}
	else if (host.shapeModeCommand == host::kShapeModeTexturesCommand)
	{
		shapeModeWords = host::ShapeMode_ToggleTextures();
		statusWords = shapeModeWords.c_str();
	}
	else if (host.shapeModeCommand == host::kShapeModeNewPiecesCommand)
	{
		shapeModeWords = host::ShapeMode_ToggleNewPieces();
		statusWords = shapeModeWords.c_str();
	}

	// Sky Map's Sky menu (sky_map_screen.h): the sky window, or one of the three Lighting looks, the same commands and the same looks as Strategy Data's
	if (host.skyMapCommand == host::kSkyMapSunCommand)
	{
		host::SkyMapSky_Open();
	}
	else if (host.skyMapCommand == host::kSkyMapShowOrbitsCommand)
	{
		host::StarProof_ShowOrbits(true);   // Sky Map's main view back to the orbits, as W does from the level (star_proof_view.h)
		statusWords = "Sky Map: the orbits (W: the level)";
	}
	else if (host.skyMapCommand == host::kSkyMapSetHomeCommand)
	{
		SkyMapSetHomeHere();   // the selected body becomes the home (star_home.h)
	}
	else if (host.skyMapCommand == host::kSkyMapWhereOnHomeCommand)
	{
		SkyMapWhereOnHome(std::vector<std::string>());   // where on the home the map stands (star_home.h)
	}
	else if (host.skyMapCommand == host::kSkyMapClockStartCommand)
	{
		SkyMapStartTheClockHere();   // the level's clock starts where it reads now (star_home.h)
	}
	else if (host.skyMapCommand == host::kSkyMapPaceCommand)
	{
		SkyMapPace(std::string());   // the whole system's pace (star_home.h)
	}
	else if (host.skyMapCommand != 0)
	{
		host::LitLook look = host::LitLook::AsBefore;

		if (host::ViewToggles_CommandLook(host.skyMapCommand, &look))
		{
			statusWords = ViewToggles_UseNow(look == host::LitLook::AllLit ? host::ViewToggle::LightingAllLit
			                                 : look == host::LitLook::MarksUnlit ? host::ViewToggle::LightingMarksUnlit : host::ViewToggle::LightingAsBefore);
			statusWords = SkyMapLitWords(statusWords, look);
		}
	}

	if (host.videoBrowse)
	{
		host::VideoMode_Browse(editorWindow);   // the Video screen's Load > Browse...: Windows' own Open dialog, the file taken as a drop of one (video_mode.h)
	}

	if (host.exportMap)
	{
		host::ExportMap_Run();   // Construction's File > Export map...: the open level's tree, to paste at the AvP root (export_map.h)
	}

	if (host.fastFiles)
	{
		host::FastFiles_Start(host.fastFiles == 2);   // the hub's Fast Files menu: Unpack Textures (this level) / (All maps) (fast_files_ui.h)
	}

	if (host.waterSurface)
	{
		WaterGizmo_Create();   // Object Placement's Create > Water Surface (AvPx): a surface made ahead of the view (water_gizmo.h)
	}

	if (host.waterOptions)
	{
		WaterOptions_Open();   // Object Placement's Water Options (AvPx) > Water Options...: the water's window (water_options.h)
	}

	if (host.skyClock)
	{
		host::SkyClockWindow_Open();   // the lit and textured modes' AvPx Sky Map > Play the sky...: the sky's clock window (sky_clock_window.h)
	}

	if (host.predatorPickup)
	{
		PredatorPickupOpen();   // Object Placement's Create > Predator Pick-up (AvPx)...: the Predator's five weapons, the disc made at the view (AvP #430)
	}

	if (host.waterfall)
	{
		WaterfallGizmo_Create();   // Object Placement's Create > Waterfall (AvPx): a sheet made ahead of the view (waterfall_gizmo.h)
	}

	if (host.soundLoad)
	{
		host::SoundImport_Browse(editorWindow);   // Object Placement's Create > Load sound...: Windows' own Open dialog, each WAV taken as a drop (sound_import.h)
	}

	if (host.textureImport)
	{
		host::TextureImportScreen_Browse();   // Texture Map's Import > Import texture...: Windows' own Open dialog, the picture taken as a drop of one (texture_import_screen.h)
	}

	if (host.textureRename)
	{
		host::BitmapEditScreen_Rename();    // Texture Map's Import > Rename texture...: the current texture's new name asked (bitmap_edit_screen.h)
	}

	if (host.textureReplace)
	{
		host::BitmapEditScreen_Replace();   // Texture Map's Import > Replace texture...: a picture picked, then the import's form locked to its size (bitmap_edit_screen.h)
	}

	if (host.fixTears != 0)
	{
		FixTearsStart(host.fixTears == 2);
	}

	if (host.recentrePolygon)
	{
		RecentrePolygonStart();
	}

	if (host.moveRelativeModule && !PlacementGravityOn())
	{
		MoveRelativeModuleStart();
	}

	if (host.splitScreen)
	{
		SplitScreenCommand();
	}

	if (host.gravityToggle)
	{
		GravityToggleCommand();
	}

	if (host.snapToVertex)
	{
		SnapToVertexStart();
	}

	if (host.placementPolyCounts)
	{
		PlacementPolyCountsToggle();
	}

	if (host.specialCommand != 0)
	{
		SpecialRunCommand(host.specialCommand, host.screen < host::kIntengScreenCount && strcmp(host::kIntengScreens[host.screen].name, "Placement mode 1 (sounds)") == 0);
	}

	if (host.textureCommand != 0)
	{
		TextureMapCommand(host.textureCommand);
	}

	if (host.deleteModuleData)
	{
		DeleteTheModuleData();
	}

	if (host.mergeObjects)
	{
		MergeTheSelectedObjects();
	}

	if (host.findNotDone)
	{
		FindNotDoneAdjacent();
	}

	if (host.recalcEntryPoints)
	{
		RecalculateEntryPoints();
	}

	// A screen's own View Mode items (Module Linking 0x46 / 0x47 / 0x48, Adjacent Modules 0xc8 / 0xc9): the draw mode every shape is drawn in. inteng calls
	// FUN_0046daa0 / FUN_0046dae0 / FUN_0046db20 on each shape of its table, and (Module Linking) lets go of its Mixed colouring first; the editor's
	// draw modes are global and the status line and the buttons follow them (view_toggles.h).
	// Object Placement's Misc > Lighting (0x54, OP-44; only Object Placement's and Track Editing's tables hold it): DAT_008f4f0c flips (0x4d9f31-0x4d9f5f), the objects follow at the next frame
	// (LevelView_PlacementLighting) and the item is ticked by it (editor_panels.cpp). inteng says nothing; the status words are ours. Was: the whole level's Gouraud switch
	char const *lightingWords = nullptr;

	host.viewMode = host.viewMode == 4 && PlacementLighting_Flip(&lightingWords) ? 0 : host.viewMode;
	if (lightingWords) statusWords = lightingWords;   // (not re-set from its own words otherwise: that forgets who said them, status_words.h; Vasquez 11-19)

	if (host.viewMode != 0)
	{
		host::ViewToggle const which = host.viewMode == 1 ? host::ViewToggle::Polygon : host.viewMode == 2 ? host::ViewToggle::Polyline : host.viewMode == 4 ? host::ViewToggle::GouraudSwitch : host::ViewToggle::FilledPolyline;

		if (host.viewMode != 4)
		{
			ViewToggles_SetMixed(false);

			// on a screen that starts as the white wire (ScreenLookPass), Polyline is that wire (FUN_0046daa0) and the others leave it (FUN_0046db20 / FUN_0046dae0)
			if (ScreenStartsAsWire(ScreenLookGroup(barScreen)))
			{
				screenWire = host.viewMode == 2;
			}
		}

		statusWords = ViewToggles_UseNow(which);
	}

	// Adjacent Modules' Add, Delete and Set Current (the list only: the write-back is not read, see adjacent_list.h)
	if (host.adjacentOp != kAdjNone)
	{
		AdjacentEdit(host.adjacentOp);

		// Exit whose write-back is asking its questions (AD-6a): the screen stays on Adjacent Modules, and the status on the question's words, until the last answer runs the Exit again
		if (host.adjacentOp == kAdjExit && adjacentExitHeld)
		{
			host.screen = barScreen;
			host.statusWords = nullptr;
		}
	}

	// While Show All holds the screen, inteng's frame ends before it reads the command (0x4c1b74): the item chosen does nothing (row ML-M-3)
	if (showAllHeld && OnModuleLinkingScreen())
	{
		host.linkOp = kLinkNone;
	}

	// While AutoLink or Delete Links runs (inteng holds the program; ours keeps the view going, autolink_runner.h, DeleteLinksFrame): no link command, the trees are the run's
	if (host.linkOp != kLinkNone && (AutoLinkRunning() || DeleteLinksRunning()))
	{
		host.linkOp = kLinkNone;
		Answer("AutoLink is running: right click to cancel");
	}

	// A link made (any Module Linking action but the view ones) lets go of Show All's paint
	if (host.linkOp != kLinkNone && host.linkOp != kLinkShowAll && host.linkOp != kLinkViewDistance && host.linkOp != kLinkOnlyLinked && host.linkOp != kLinkWithAvp)
	{
		showAllModules.clear();
		showAllColours.clear();
	}

	// Module Linking (P5)
	if (host.linkOp == kLinkExit)
	{
		LinkExit();
	}
	else if (host.linkOp == kLinkDeleteLinks)
	{
		DeleteModuleLinks(false);
	}
	else if (host.linkOp == kLinkReverseModule || host.linkOp == kLinkReverseAll)
	{
		AddReverseLinksCommand(host.linkOp == kLinkReverseAll);
	}
	else if (host.linkOp == kLinkLoadFile)
	{
		AutoLinkLoadFileCommand();
	}
	else if (host.linkOp == kLinkExitNew)
	{
		// Exit + New Adjacencies (0x66, FUN_004c1a90 0x4c1e3f-0x4c1e76): the current module's links are written (FUN_004c3b90), the adjacency is worked out for the modules with none,
		// the screen's state is let go of. Ours: the exit first (LinkExit writes the links and lets go), then the work.
		LinkExit();
		AdjacencyWithMessage(true);   // "Calculating new module adjacency" (0x4c1e56), then FUN_004c5a30(1)
	}
	else if (host.linkOp == kLinkExitAll)
	{
		// Exit + All Adjacencies (0x65, 0x4c1e77-0x4c1ed9): asks "Do you want to regenerate adjacent module data?"; only an OK works it out. The exit happens either way.
		LinkExit();
		OpenAPrompt(kPromptRegenAdjacency);
	}
	else if (host.linkOp == kLinkAutoModule || host.linkOp == kLinkAutoEnvironment || host.linkOp == kLinkAutoModuleNew || host.linkOp == kLinkAutoEnvironmentNew)
	{
		AutoLinkCommand(host.linkOp == kLinkAutoEnvironment || host.linkOp == kLinkAutoEnvironmentNew, host.linkOp == kLinkAutoModuleNew || host.linkOp == kLinkAutoEnvironmentNew);
	}
	else if (host.linkOp == kLinkSetCurrent)
	{
		LinkSetCurrent();
	}
	else if (host.linkOp == kLinkMixed)
	{
		// inteng: Mixed colour set, every shape in Polyline lines, the tree's modules painted (FUN_004c17a0). Here: the Polyline draw mode, orange lines, the tinted modules solid.
		if (!ViewToggles_OutlinesCanBeShown())
		{
			statusWords = "Outlines can't be shown yet: the game's renderer can't draw them in this build";
		}
		else
		{
			ViewToggles_UseNow(host::ViewToggle::Polyline);
			ViewToggles_SetMixed(true);
			statusWords = "Mixed: every module as lines, the current and linked modules solid";
		}
	}
	else if (host.linkOp == kLinkShowAll)
	{
		ShowAllTheModules();
	}
	else if (host.linkOp == kLinkViewDistance)
	{
		viewDistanceOn = !viewDistanceOn;
		SayTheViewDistance();
	}
	else if (host.linkOp == kLinkOnlyLinked)
	{
		onlyDrawLinked = !onlyDrawLinked;
		SayTheViewDistance();
	}
	else if (host.linkOp == kLinkWithAvp)
	{
		host::ModuleLinkAvp_Toggle();
	}
	else if (host.linkOp == kLinkPolyCounts)
	{
		PolyCountsCommand();
	}
	else if (host.linkOp == kLinkCentres)
	{
		selectWithCentres = !selectWithCentres;
		Answer(selectWithCentres ? "Select With Centres: on (a click takes the module whose centre is nearest the pointer)" : "Select With Centres: off");
	}
	else if (host.linkOp == kLinkHideObjects || host.linkOp == kLinkUnhideLast || host.linkOp == kLinkUnhideAll)
	{
		HideObjectsCommand(host.linkOp);
	}
	else if (host.linkOp != kLinkNone)
	{
		LinkEdit(host.linkOp);
	}

	// WAYPOINT MODE (waypoint_mode.h): an item of its code-built menus was chosen. Exit is the menu's own "back to Construction" item, so in a deeper mode of the screen it is
	// taken here instead and goes back one mode.
	{
		bool const onWaypoint = barScreen < host::kIntengScreenCount && strcmp(host::kIntengScreens[barScreen].name, "Waypoint") == 0;

		if (onWaypoint && !host.waypointAsked && host.screen != barScreen && waypointMode.Mode() != 0)
		{
			host.screen = barScreen;
			host.waypointCommand = 2;
			host.waypointAsked = true;
		}

		if (onWaypoint && host.waypointAsked)
		{
			DoWaypointCommand(host.waypointCommand, host);
		}
	}

	// Mode > Strategy Data: No Textures draws the level as a white wireframe while the Strategy Data screen is the one in use (a screen change away from it puts the look back: ours,
	// inteng reloads the level at each screen's start); Mode > Normal and the others leave it as it is
	{
		static bool paintWhite = false;
		bool const toStrategy = host.screen < host::kIntengScreenCount && strcmp(host::kIntengScreens[host.screen].name, "Strategy Data") == 0;

		if (host.paintWhite)
		{
			paintWhite = true;
		}
		else if (host.screen != barScreen && !toStrategy)
		{
			paintWhite = false;
		}

		ViewToggles_SetPaintWhite(paintWhite);
	}

	// LIGHT SOURCING'S BAR IS THE LEVEL'S CHOICE, NOT THE USER'S (FUN_004aa440 0x4aa4d7-0x4aa59b): the start looks for OBJCHIER chunks in the level (FUN_004316e0 with "OBJCHIER" 0x5ccbe0); with none it registers the table at 0x5e1360 (the Doors
	// menu), with any the table at 0x5e1750 (the Hierarchy menu). So the hub's Light Sourcing item shows the one the level calls for.
	if (host.screen != barScreen && host.screen == ScreenOfTable("0x5e1360") && host::LevelHasHierarchies(LevelObjects_Level()))
	{
		host.screen = ScreenOfTable("0x5e1750");
	}

	// A pick that went to another screen: that screen's bar is made and shown
	if (host.screen != barScreen)
	{
		bool const intoTextureMap = !IsTheTextureMapScreen(barScreen) && IsTheTextureMapScreen(host.screen), outOfTextureMap = IsTheTextureMapScreen(barScreen) && !IsTheTextureMapScreen(host.screen);
		bool const intoLight = !IsALightScreen(barScreen) && IsALightScreen(host.screen), outOfLight = IsALightScreen(barScreen) && !IsALightScreen(host.screen);
		bool const intoHierarchy = !IsTheHierarchyScreen(barScreen) && IsTheHierarchyScreen(host.screen), outOfHierarchy = IsTheHierarchyScreen(barScreen) && !IsTheHierarchyScreen(host.screen);

		// the mode left lets go of its own first (Texture Map's removed polygons go into the bytes), then the view loads the working bytes when they changed (the view gap), then the mode
		// entered starts on that view
		if (outOfTextureMap)
		{
			LeaveTextureMap();
		}

		if (outOfLight)
		{
			LeaveLightSourcing();
		}

		if (outOfHierarchy)
		{
			LeaveHierarchy();
		}

		ShowTheWorkingBytes();

		if (intoTextureMap)
		{
			EnterTextureMap();
		}

		size_t const wasScreen = barScreen;

		// Construction left for a mode: the hub's leave FUN_004476d0 runs FUN_004704d0(10) (0x447804) before the mode's start (camera-saved-vasquez.md CS-2)
		if (wasScreen == host::kIntengHub && host.screen != host::kIntengHub)
		{
			CameraPositionSaved(10);
			SmallModulesForget();   // and its first loop empties Find Small Modules' list (DAT_00631250, 0x4476f1; TB-C4)
		}
		else if (host.screen == host::kIntengHub && wasScreen < host::kIntengScreenCount && strcmp(host::kIntengScreens[wasScreen].name, "Shape Morph") != 0)
		{
			// a mode left for Construction by an item of its own that is not the exit sweep's (Object Placement's Acoustic page Exit: FUN_004d9820 0x4d9925): every mode's exit but Shape Morph's
			// runs FUN_004704d0(10) (CS-5 .. CS-16; Shape Morph FUN_004ca190 does not)
			CameraPositionSaved(10);
		}

		// every arrival at Construction is the hub's set-up FUN_00447550, which puts the rotation centre back on the objects' average (0x447652, CAM-7), Shape Morph's way back too
		if (host.screen == host::kIntengHub && wasScreen != host::kIntengHub)
		{
			RotationCentreDefault();
		}

		if (intoLight)
		{
			EnterLightSourcing();
		}

		if (intoHierarchy)
		{
			EnterHierarchy();
		}

		barScreen = host.screen;

		OnScreenChanged(wasScreen, barScreen);   // every mode's start and leave hooks (also run by ShowTheScreen, a mode's own Exit or Tab)

		// leaving the hub for a mode: the hub's selection lists are freed (FUN_004476d0) and the mode builds its own (SEL-2): nothing selected in the hub is current in the mode. First, with the
		// hub's changes not yet in the file (DAT_00631264), the level FILE is written (FUN_004719e0 at 0x4476e3)
		if (wasScreen == host::kIntengHub)
		{
			// (not changes "Save changes?" was answered No for, while they are the only ones: save_changes_form.h)
			if (LevelChangedSinceSave() && !OnlyDeclinedChanges())
			{
				SaveAtIntengsPoint();
			}

			host::Selection_Clear();
		}

		if (barScreen < host::kIntengScreenCount && strcmp(host::kIntengScreens[barScreen].name, "Strategy Data") == 0)
		{
			StrategyCleanNow();   // FUN_00524cc0 -> FUN_00522ab0 0x522ae2: DAT_00914950 = 0 on entry from the hub (W-3)
		}

		// a screen starts on its first page (Track Editing on page 2: a track is loaded when it is entered, host::kTrackPageEntry); Waypoint mode starts in its first mode
		EditorBar_SetPage(IsTheTrackScreen(barScreen) ? host::kTrackPageEntry : 0);
		waypointMode.Enter();

		if (!LoadTheMenus())
		{
			LogString("menus: the bar of screen " + std::to_string(barScreen) + " couldn't be made (editor_bar.cpp), so the editor closed");
			host.running = false;
		}

		// Object Placement's Edit Track (0x36) goes to the Track Edit screen: the selected object's track is loaded there, or the screen does not change
		if (OnTheTrackScreen() && trackEd.state == host::TrackState::Off)
		{
			if (!TrackEditEnter())
			{
				barScreen = wasScreen;
				LoadTheMenus();
			}

			host.statusWords = nullptr;   // Edit Track's own words stay on the status line
		}
		else if (!OnTheTrackScreen() && trackEd.state != host::TrackState::Off)
		{
			TrackEditLeftByOtherWay();
		}

		// Acoustic Mode: entered (AC-1, FUN_004f5620), or left by its Exit or any other way (AC-8, FUN_004f56c0: the picks let go of)
		if (IsTheAcousticScreen(barScreen) && !IsTheAcousticScreen(wasScreen))
		{
			AcousticEnter();
		}
		else if (!IsTheAcousticScreen(barScreen) && IsTheAcousticScreen(wasScreen))
		{
			AcousticLeave();
		}
	}

	if (host.statusWords)
	{
		statusWords = host.statusWords;
	}

	if (!host.running)
	{
		// the hub's Quit (DAT_0091c01c, the main loop's end 0x58d07d): the hub is left (FUN_004476d0), so the level FILE is written when it changed. A window closed writes nothing (inteng:
		// kMsgClose goes to DefWindowProc, kMsgDestroy quits)
		// SAVE CHANGES? (save_changes_form.h): a level whose only changes not saved are those "Save changes?" was answered No for is asked again, as
		// closing the window asks, never saved unasked: the window's own close asks the question
		if (barScreen == host::kIntengHub && LevelChangedSinceSave() && OnlyDeclinedChanges())
		{
			EditorWindow_Post(editorWindow, kMsgClose, 0, 0);
		}
		else
		{
			if (barScreen == host::kIntengHub && LevelChangedSinceSave())
			{
				SaveAtIntengsPoint();
			}

			running = false;
			bRunning = false;
		}
	}
}

// The action of the menu's item whose inteng command number is command, or 0: a cascade's rows are searched too (BAR-10: "Choose" under Object Placement's "Choose/Selected" is command
// 0x32), and an item that opens a cascade is passed over (it picks nothing, FUN_004b7dd0 0x4b821e-0x4b8248)
static int32_t MenuActionOfCommand(ui::Menu const &menu, int32_t command)
{
	for (size_t i = 0; i < menu.count; i++)
	{
		ui::MenuItem const &entry = menu.items[i];

		for (size_t k = 0; k < entry.subCount; k++)
		{
			host::IntengItem const *const row = host::IntengMenus_Find(entry.subItems[k].action);

			if (row && row->command == command)
			{
				return entry.subItems[k].action;
			}
		}

		host::IntengItem const *const item = entry.subCount == 0 ? host::IntengMenus_Find(entry.action) : nullptr;

		if (item && item->command == command)
		{
			return entry.action;
		}
	}

	return 0;
}

// The action of the item of the bars whose inteng command number is command (the first bar is searched, then the second), or 0
int32_t BarActionOfCommand(int32_t command)
{
	int32_t found = 0;

	for (size_t row = 0; row < barRowCount && !found; row++)
	{
		for (size_t m = 0; m < barRows.menuCount[row] && !found; m++)
		{
			found = MenuActionOfCommand(barRows.menus[row][m], command);
		}
	}

	// then the right-click pop-up's table (method +0x14, FUN_004b8350): its items are the same commands (FUN_004b7c50 returns the pick to the screen's command switch)
	for (size_t m = 0; m < barRows.logical[1].menuCount && !found; m++)
	{
		found = MenuActionOfCommand(barRows.logical[1].menus[m], command);
	}

	return found;
}

// The scenario harness's item (kHarnessItem): the item of the bars whose inteng command number is command, done as a click on it is. The first bar is searched, then the second.
static void HarnessRunItem(int32_t command)
{
	int32_t const found = BarActionOfCommand(command);   // a cascade's rows included (BAR-10)

	if (!found)
	{
		printf("AVP_OpenInteng: item 0x%x refused: no item of the bars has that command\n", (unsigned)command);
		fflush(stdout);
		harnessScenarioAsked = true;
		return;
	}

	host::IntengItem const *const item = host::IntengMenus_Find(found);

	printf("AVP_OpenInteng: item 0x%x done: \"%s\"\n", (unsigned)command, item ? item->name : "?");
	fflush(stdout);
	RunAction(found);
	harnessScenarioAsked = true;
}

// The scenario harness's locate (kHarnessLocate): the window pixel of the middle of waypoint index's box in each of the three views
static void HarnessLocate(int32_t index)
{
	std::vector<host::WaypointRec> const &list = waypointMode.List();
	int32_t const at = index < 0 ? waypointMode.CurrentWaypoint() : index;
	RECT inside = { 0, 0, 0, 0 };
	int32_t panelsWidth = 0, panelsHeight = 0;

	// no panels' surface to ask (a hidden run may have none, and the Linux window never does): the window's pixels are then the panels' (InThePanels does the same), so the scale is 1
	bool const haveChain = ViewSurface_PanelsSize(&panelsWidth, &panelsHeight);

	// modes 1 and 3 draw the boxes in the 3D view: "3d x y" is where the box's block centre is on the screen (what mode 1's click measures to: WaypointBoxClick), in the window's client pixels
	if (WaypointWorldOn() && !WaypointViewsOn())
	{
		RECT view = { 0, 0, 0, 0 };
		host::PickCamera camera;
		host::PickCentre centre;
		double vx = 0.0, vy = 0.0;

		if (at >= 0 && (size_t)at < list.size() && EditorWindow_Inside(hWndMain, &view) && PickGame_Camera(view.right - view.left, view.bottom - view.top, &camera))
		{
			host::WaypointView_BoxCentre(waypointMode, (size_t)at, local_scale, centre.place);

			if (host::PickCentre_Project(camera, centre, &vx, &vy))
			{
				POINT point = { (LONG)floor(vx + 0.5), (LONG)floor(vy + 0.5) };

				EditorWindow_MapPoint(hWndMain, editorWindow, &point);
				printf("AVP_OpenInteng: locate: waypoint %d of %zu; 3d %ld %ld\n", (int)at, list.size(), (long)point.x, (long)point.y);
				fflush(stdout);
				return;
			}
		}

		printf("AVP_OpenInteng: locate: no (waypoint %d, %zu in the list, the 3D view: not in front of the camera)\n", (int)at, list.size());
		fflush(stdout);
		return;
	}

	if (!WaypointViewsOn() || at < 0 || (size_t)at >= list.size() || !threeViewsFitted || threeBox.width < 64 || !EditorWindow_Inside(editorWindow, &inside))
	{
		printf("AVP_OpenInteng: locate: no (waypoint %d, %zu in the list, views %s)\n", (int)at, list.size(), WaypointViewsOn() ? "on" : "off");
		fflush(stdout);
		return;
	}

	host::WaypointRec const &wp = list[(size_t)at];
	double const scale = local_scale > 0.0 ? local_scale : 1.0;
	int32_t world[3];

	for (int i = 0; i < 3; i++)
	{
		world[i] = (int32_t)(((double)wp.min[i] + (double)wp.max[i]) / 2.0 * scale);
	}

	// the window pixel of a world place in one of the views (0 top, 1 side, 2 front), or -1 -1 when it is outside that view's quarter
	auto project = [&](int32_t const place[3], int v, int32_t out[2])
	{
		int32_t lx = 0, ly = 0;

		out[0] = out[1] = -1;

		if (v == 0 ? host::ThreeView_CrosshairTop(threeViews, place, &lx, &ly) : v == 1 ? host::ThreeView_CrosshairSide(threeViews, place, &lx, &ly) : host::ThreeView_CrosshairFront(threeViews, place, &lx, &ly))
		{
			int64_t const panelX = threeBox.x + (int64_t)lx * threeBox.width / 640;
			int64_t const panelY = threeBox.y + (int64_t)ly * threeBox.height / 480;
			int64_t const cw = inside.right - inside.left, ch = inside.bottom - inside.top;
			int64_t const pw = haveChain ? (int64_t)panelsWidth : cw, ph = haveChain ? (int64_t)panelsHeight : ch;

			out[0] = pw > 0 ? (int32_t)(panelX * cw / pw) : -1;
			out[1] = ph > 0 ? (int32_t)(panelY * ch / ph) : -1;
		}
	};

	int32_t lo[3], hi[3];

	for (int i = 0; i < 3; i++)
	{
		lo[i] = (int32_t)((double)wp.min[i] * scale);
		hi[i] = (int32_t)((double)wp.max[i] * scale);
	}

	int32_t mid[3][2], low[3][2], high[3][2];

	for (int v = 0; v < 3; v++)
	{
		project(world, v, mid[v]);
		project(lo, v, low[v]);
		project(hi, v, high[v]);
	}

	// each view: the middle of the box, then its lower corner and its upper corner (the box's faces are the lines through them)
	printf("AVP_OpenInteng: locate: waypoint %d of %zu; top %d %d; side %d %d; front %d %d; toplow %d %d; tophigh %d %d; sidelow %d %d; sidehigh %d %d; frontlow %d %d; fronthigh %d %d\n", (int)at, list.size(),
		mid[0][0], mid[0][1], mid[1][0], mid[1][1], mid[2][0], mid[2][1], low[0][0], low[0][1], high[0][0], high[0][1], low[1][0], low[1][1], high[1][0], high[1][1], low[2][0], low[2][1], high[2][0], high[2][1]);
	fflush(stdout);
}

// What a menu answer means to the editor: a pick does its action, and a menu opening stops the camera, as its keys go to the menu now
static void AfterMenu(ui::MenuAnswer answer, ui::MenuBar &bar)
{
	// A press on an item that's off says why on the status line (MenuBar::Refused), and the menu stays open
	if (answer == ui::MenuAnswer::Refused)
	{
		switch (bar.Refused())
		{
			case kActionViewBackFaces:
				statusWords = "Back faces can't be shown yet: the game has no switch for them";
				break;
			case kActionViewPolyline:
			case kActionViewFilledPolyline:
				statusWords = "Outlines can't be shown yet: the game's renderer can't draw them in this build";
				break;
			case kActionViewGouraudLevelOnly:
				statusWords = "Gouraud, the level's own only (inteng's third state, command 0xcc): not built yet";
				break;
			default:
				statusWords = "That item is off at the moment";
				break;
		}
	}

	if (answer == ui::MenuAnswer::Opened)
	{
		memset(keyDown, 0, sizeof(keyDown));

		// A BARE TITLE runs at once: inteng's bar (FUN_004b7dd0 0x4b7fe1-0x4b7ff8) returns a title's own command on the press when the title has no items (+4 == 0) and its +0xc is 0, and
		// opens no drop-down (Hierarchy's Help, command 0x38, row M-HELP). A code-built screen's bare title (a kind-0 record with a command and nothing under it) is made by
		// tools/make-inteng-menus.js as a menu of ONE item with the title's own words: that menu runs its item on the press that opens it. Only the code-built screens' tables are made
		// that way (a data table's one-item menu is a real drop-down).
		size_t row = 0;

		while (row < barRowCount && &BarRow(row) != &bar)
		{
			row++;
		}

		int const open = bar.OpenMenu();

		if (row < barRowCount && open >= 0 && (size_t)open < barRows.menuCount[row] && barScreen < host::kIntengScreenCount && host::kIntengScreens[barScreen].pages)
		{
			ui::Menu const &menu = barRows.menus[row][open];

			if (menu.count == 1 && menu.title && menu.items[0].name && strcmp(menu.title, menu.items[0].name) == 0)
			{
				int32_t const action = menu.items[0].action;

				bar.Handle(ui::KeyEvent(ui::Key::Escape));
				RunAction(action);
				return;
			}
		}
	}

	if (answer == ui::MenuAnswer::Picked)
	{
		RunAction(bar.Picked());
	}
}

// The pop-up's pick: an entry with items under it (a cascade entry) opens them as the next pop-up in the same place; anything else is the command (inteng's pop-up, FUN_004b8350, opens sub-levels to the side)
static void PopupPicked(int32_t action)
{
	if (SkyMapPopupPicked(action))
	{
		return;   // Sky Map's own pop-up (OpenSkyMapPopup)
	}

	if (action >= kEditorPopupGroupBase)
	{
		if (EditorBar_MakePopupLevel(barScreen, action - kEditorPopupGroupBase, &popupRoom) && popupBar.Load(popupRoom.menus, popupRoom.menuCount))
		{
			popupCascadeChosen = -1;   // a new level in the pop-up's place: no sub-menu chosen yet
			popupBar.Handle(ui::KeyEvent(ui::Key::Menu));
			memset(keyDown, 0, sizeof(keyDown));
		}

		return;
	}

	// Set Parent (AvPx) and Clear Parent (AvPx), the pop-up's last rows (MakeTheScreensPopup): the AvPx-only notice first, the first time in this run (#161)
	if (action == kPopupSetParent && host::AvPx_Shown())   // AvPx=0: the row is not shown, and its number does nothing (avpx_switch.h)
	{
		host::AvpxOnlyNotice_Then(host::AvpxOnlyTool::SetParent, []() { SetParentChoose(); });
		return;
	}

	if (action == kPopupClearParent && host::AvPx_Shown())
	{
		host::AvpxOnlyNotice_Then(host::AvpxOnlyTool::SetParent, []() { ClearParentNow(); });
		return;
	}

	if (action == kPopupShapeMode)
	{
		EnterShapeModeFromPlacement();
		return;
	}

	RunAction(action);
}

// One event from the keyboard (window_events.h), for the menu bar: while a menu is open it takes every key, and the menu key opens one.
// The layout's keys are read as keys, in the window's procedure. Nothing else in the editor takes typing yet. (Modified 2026-11-14 by
// Melanikus (Dietrich), F3: the shortcuts went to the layout's keys.)
static void HandleEvent(const ui::Event &event)
{
	// An open pop-up takes every key
	if (popupBar.IsOpen())
	{
		ui::MenuAnswer const answer = popupBar.Handle(event);

		if (answer == ui::MenuAnswer::Picked)
		{
			PopupPicked(popupBar.Picked());
		}

		return;
	}

	// an open row under the first takes every key too
	for (size_t row = 1; row < barRowCount; row++)
	{
		if (lowerBar[row - 1].IsOpen())
		{
			AfterMenu(lowerBar[row - 1].Handle(event), lowerBar[row - 1]);
			return;
		}
	}

	if (menuBar.IsOpen() || event.key == ui::Key::Menu)
	{
		AfterMenu(menuBar.Handle(event), menuBar);
		return;
	}

	// With the keyboard in the field panel (a click on one of its fields), every key goes to the field with focus: typing, Tab, Enter. A value
	// it keeps is made an edit (ThePanelAnswered). (Added 2026-11-15 by Melanikus (Drake), S3d.)
	if (fieldsHaveKeys && fieldHost.Showing())
	{
		int32_t const before = fieldHost.FocusedField();

		ThePanelAnswered(fieldHost.Handle(event), before);
	}
}

// Where a press or a release of the mouse's button is in the panels' own picture. The menu bar's places are the editor window's, so a
// place on the view's child window is moved into them first; and the panels are drawn into a picture of their own, which Windows
// stretches over the window if the two sizes differ, so the place is moved into that picture's pixels (host_frame.h). A press and its
// release are placed the same way, here. (Added 2026-11-14 by Melanikus (Dietrich), F3.)
// ---- ZOOM (Insert) and RESET ZOOM (Home), the Movement help of every 3D screen: "Insert  Zoom : Left click to choose centre of zoom, then after choosing area, left click to zoom in or right click to zoom out. (escape cancels
// process)", "Home  Reset to default zoom level." FUN_00471cb0 (0x471cb0) is the zoom, FUN_004721a0 (0x4721a0) the reset, both called by the shared 3D frame FUN_00529370 when the key slots 0xd87a54 (Insert) / 0xd87a57 (Home) are
// down (0x5293a2-0x5293b4). The zoom shows "Zoom... Choose centre" (0x5d3e80), waits for a press (any button) = the CENTRE; then the mouse moves a RECTANGLE of the screen's own shape about the centre (half the
// width = the larger of the horizontal distance and the vertical distance times width / height, kept on the screen: 0x471ea6-0x471f3e; it is drawn with FUN_00472200); a press ends it, Esc (0xd87a45) cancels. The press does
// (0x471f8b-0x471fbe): the view's projection scale (+0x34 and +0x38 of the view block, then the larger in +0x3c) times width / (2 x half the rectangle's width) for the LEFT button, times (2 x half the width) / width for the
// RIGHT one, held to 10 .. 1,000,000 (whole numbers; the default is half the width, 0x4721a0 puts it back); and the camera is turned toward the centre first chosen: by the angles whose tangents are the centre's distance from the
// middle over the scale now (FUN_0053ca80 with 0x10000 and the scale, 0x471d15-0x471d38), as a rotation multiplied into the camera's matrix (FUN_004b34b0 at 0x47207d).
// OURS, named: the scale is the view's own projection scale (LevelView_SetProjectionScale: from 0.1 to 10 times the game's, where inteng's whole numbers reach 1000000 / (half the width)); the turn is added to the camera's turn and
// look (the same rotation when the camera is not rolled); a zoom is kept while the level is open.
int zoomStage = 0;               // 0 none, 1 waiting for the centre, 2 the rectangle moves

// inteng's modal waits that stand the screen's frame still: Scroll Lock's pick (FUN_004720c0) and Insert's zoom (FUN_00471cb0: its own loops 0x471cda-0x471ce6 and 0x471e80-0x471f71 read only the
// mouse word, the pointer and Escape). Meanwhile no key acts (a key down is only held), no screen frame reads a held key, the camera's mover does not run (a review of S-VOL-11, 11-17)
static bool ModalWaitOn()
{
	return rotationPickWaiting || zoomStage != 0;
}
float zoomScale = 1.0f;          // the projection scale the zoom gives (1 = the game's own, what Home puts back)
int zoomCentre[2] = { 0, 0 };    // the centre chosen, in the view's own pixels from its middle
int zoomHalf = 0;                // half the rectangle's width, in pixels
ui::Box zoomViewBox = { 0, 0, 0, 0 };   // the 3D view's box in the panels' coordinates, as the last frame drew it
static std::string zoomWords;

static void ZoomCancel()
{
	zoomStage = 0;
	zoomHalf = 0;
}

static void ZoomStart()
{
	zoomStage = 1;
	zoomWords = "Zoom... Choose centre";   // inteng's words (0x5d3e80)
	statusWords = zoomWords.c_str();
}

// The rectangle for the pointer at x, y (panels' coordinates): FUN_00471cb0 0x471ea6-0x471f3e. Gives the half-width in pixels (0 when it has none).
static int ZoomRectangle(int x, int y)
{
	int const width = zoomViewBox.width;
	int const height = zoomViewBox.height;

	if (width < 8 || height < 8)
	{
		return 0;
	}

	int const cx = width / 2 + zoomCentre[0];   // the centre in the view's own pixels from its top left
	int const cy = height / 2 + zoomCentre[1];
	int dx = abs((x - zoomViewBox.x) - cx);
	int dy = abs((y - zoomViewBox.y) - cy);
	int const scaled = (dy * width) / height;

	dx = dx < scaled ? scaled : dx;
	dx = dx > cx ? cx : dx;
	dx = dx > (width - cx - 1) ? (width - cx - 1) : dx;

	int half = (height * dx) / width;

	half = half > cy ? cy : half;
	half = half > (height - cy - 1) ? (height - cy - 1) : half;
	return (half * width) / height;
}

// A press at x, y (panels' coordinates) with the right button or the left: the centre, then the zoom. Gives back false when no zoom is waiting.
bool ZoomPress(int x, int y, bool right)
{
	if (zoomStage == 0 || !theCamera || zoomViewBox.width < 8 || zoomViewBox.height < 8)
	{
		return false;
	}

	if (zoomStage == 1)
	{
		zoomCentre[0] = (x - zoomViewBox.x) - zoomViewBox.width / 2;
		zoomCentre[1] = (y - zoomViewBox.y) - zoomViewBox.height / 2;
		zoomHalf = 0;
		zoomStage = 2;
		return true;
	}

	int const half = zoomHalf;

	if (half > 0)
	{
		double const wide = (double)zoomViewBox.width;
		double const factor = right ? (2.0 * (double)half) / wide : wide / (2.0 * (double)half);
		float scale = (float)((double)zoomScale * factor);

		scale = scale < 0.1f ? 0.1f : (scale > 10.0f ? 10.0f : scale);

		// the turn toward the centre first chosen, by the focal length as it was (FUN_00471cb0 0x471d15: the scale before the click)
		double const focal = LevelView_FocalLength(zoomViewBox.width);

		if (focal > 1.0)
		{
			double const turn = atan((double)zoomCentre[0] / focal) * (double)kFlyCameraWholeTurn / 6.28318530717959;
			double const look = atan((double)zoomCentre[1] / focal) * (double)kFlyCameraWholeTurn / 6.28318530717959;

			theCamera->turn -= (int)floor(turn + (turn < 0 ? -0.5 : 0.5));   // the game's angles turn the other way (MoveTheCamera): a centre to the right turns right
			theCamera->look -= (int)floor(look + (look < 0 ? -0.5 : 0.5));   // a centre above the middle looks up
			FlyCamera_Hold(theCamera);
		}

		zoomScale = scale;
		zoomWords = std::string("Zoom: ") + (right ? "out" : "in") + ", the view is " + std::to_string((long long)(zoomScale * 100.0f + 0.5f)) + "% of the game's own (Home puts it back)";
		statusWords = zoomWords.c_str();
	}

	zoomStage = 0;
	zoomHalf = 0;
	return true;
}

void ZoomMove(int x, int y)
{
	if (zoomStage == 2)
	{
		zoomHalf = ZoomRectangle(x, y);
	}
}

static void ZoomReset()
{
	zoomScale = 1.0f;   // FUN_004721a0
	zoomStage = 0;
}

static POINT InThePanels(HWND window, LPARAM lParam);

// A PRESS FOR THE VIEW UNDER A LIVE WINDOW (added 2026-12-04 for the AvP port, asked: "allow mouse to still deform water if window is up (it's small we can see
// real time effect on the sides)"): a press in the 3D view, outside the open window of a form whose view stays live (Water Options: dialogs.h
// Dialogs_ViewLive), at pressedAt (InThePanels' pixels, as the window's own). It goes to the water alone: its dip, and the selected water surface's handles.
// Everything else in the view stays still while the window is open: no pick (another surface, an object, a module: the window writes the surface it was
// opened for, and in its all-surfaces mode a pick would make it one), no other gizmo, no menu or panel (they open another window or change the level under
// this one); every key is the window's, so Delete, Ctrl+Z and the camera keys wait for Close
static bool PressForTheLiveView(HWND window, POINT pressedAt)
{
	return window == hWndMain && host::Dialogs_ViewLive() && !host::Dialogs_InWindow(pressedAt.x, pressedAt.y) && !OnAPanel(pressedAt.x, pressedAt.y);
}

static POINT InThePanels(HWND window, LPARAM lParam)
{
	POINT at = { MsgX(lParam), MsgY(lParam) };

	if (window != editorWindow)
	{
		EditorWindow_MapPoint(window, editorWindow, &at);
	}

	RECT inside = { 0, 0, 0, 0 };
	int32_t panelsWidth = 0, panelsHeight = 0;

	if (ViewSurface_PanelsSize(&panelsWidth, &panelsHeight) && EditorWindow_Inside(editorWindow, &inside))
	{
		int32_t panelsX = at.x;
		int32_t panelsY = at.y;

		HostFrame_WindowToPanels(at.x, at.y, inside.right - inside.left, inside.bottom - inside.top, panelsWidth,
			panelsHeight, &panelsX, &panelsY);
		at.x = panelsX;
		at.y = panelsY;
	}

	at.x = host::TextScale_ToOwn(at.x);   // the editor's own pixels (text_scale.h)
	at.y = host::TextScale_ToOwn(at.y);
	return at;
}

// The window's messages. Keys and the mouse are only noted here; the camera moves once a frame, in MoveTheCamera.
// (Modified 2026-11-14 by Melanikus (Dietrich), F3: keys go through window_events.h to the menu bar and the shortcuts as well, a press of
// the left button goes to the menu bar, and Windows' own key menu is swallowed for Alt alone and F10, as the editor's bar has those.)
// STARTED WITH NO FILE (inteng: FUN_00447ed0 = FUN_00474030 + FUN_0057c800 + FUN_0057d2b0, in the window WinMain made first): the window holds only inteng's message box. Written 2026-11-16 by Melanikus (Dietrich).
static bool noFileScreenOn = false;   // the windows' procedure is the message's alone
static bool noFileScreenOpen = true;

static LRESULT CALLBACK NoFileProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
	switch (message)
	{
		case kMsgLeftDown:
			DialogPress(host::TextScale_ToOwn((int32_t)MsgX(lParam)), host::TextScale_ToOwn((int32_t)MsgY(lParam)));   // in the editor's own pixels (text_scale.h)
			return 0;
		case kMsgKeyDown:
		case kMsgChar:
			DialogKey(message, wParam);
			return 0;
		case kMsgClose:
			noFileScreenOpen = false;
			return 0;
	}

	return EditorWindow_Default(window, message, wParam, lParam);
}

struct NoFileFrame
{
	int32_t width, height;
};

static void AddTheNoFilePanels(void *context)
{
	NoFileFrame const *const frame = (NoFileFrame const *)context;
	std::vector<host::PaintBox> boxes;
	std::vector<host::PaintText> lines;

	host::Dialogs_Draw(&boxes, &lines, kPanelPassBackground, host::kMenuLitColour);

	PanelExtras extras = { boxes.data(), boxes.size(), lines.data(), lines.size() };

	PanelPass_AddToFrame(frame->width, frame->height, extras);
}

// The message, drawn each frame until Ok (a click, or Return / Escape) is used. A hidden run saves the picture on its third frame, says what the box holds, and presses Ok itself on the fifth.
static int NoFileScreen(int width, int height, char const *picturePath)
{
	char const *const words = "Please load a rif file by double clicking on it";
	bool answered = false;
	NoFileFrame frame = { width, height };

	host::Dialogs_SetScreen(0, 0, width, height);
	DialogMessage(words, [&answered]() { answered = true; });

	for (long frames = 1; !answered && noFileScreenOpen; frames++)
	{
		EditorWindow_Pump();

		// the game's picture is made the size of the window (as every frame of the editor does it, view_surface.h)
		if (!ViewSurface_BeforeFrame(width, height, width, height))
		{
			if (ViewSurface_IsBroken())
			{
				break;
			}

			EditorWindow_Wait(10);
			frames--;
			continue;
		}

		bool const saveNow = picturePath && frames == 3;

		LevelView_DrawNoLevel(saveNow ? picturePath : nullptr, AddTheNoFilePanels, &frame);

		if (picturePath && frames == 3)
		{
			host::DialogsState const now = host::Dialogs_State();

			printf("AVP_OpenInteng: message: %s (dialog kind %s, buttons %s)\n", now.title.c_str(), now.kind.c_str(), now.buttons.c_str());
			fflush(stdout);
		}

		if (picturePath && frames == 5)
		{
			host::DialogsState const now = host::Dialogs_State();
			int bx = 0, by = 0, bw = 0, bh = 0;
			char const *const at = strchr(now.buttons.c_str(), ' ');

			if (at && sscanf_s(at + 1, "%d %d %d %d", &bx, &by, &bw, &bh) == 4)
			{
				DialogPress(bx + bw / 2, by + bh / 2);
			}
		}

		Sleep(15);
	}

	if (picturePath)
	{
		printf("AVP_OpenInteng: message answered: %s\n", answered ? "Ok" : "no");
		fflush(stdout);
	}

	return 0;
}

// SCROLL LOCK'S PICK, a press or a held button's move while it waits (CAM-8; FUN_004720c0 0x472114-0x472166, modal: it takes every press, before any screen's own): the frame picks at the pointer
// (RotationPickAnswer). Only the 3D view counts: with the three views up, its quarter (inteng's FUN_00559750 tests the press against the outlines drawn where it is, so a 2D quarter's or the bars'
// press most likely hits nothing); elsewhere a press hits nothing and the wait goes on.
static void RotationPickPress(HWND window, LPARAM lParam)
{
	POINT const at = InThePanels(window, lParam);

	if (OnAPanel(at.x, at.y) || window != hWndMain || (threeMainBox.width > 0 && !ui::BoxHolds(threeMainBox, at.x, at.y)))
	{
		return;
	}

	pickAsked = true;
	pickShift = false;
	pickCtrl = false;
	pickDelete = false;
	pickWithS = false;
	pickX = host::TextScale_ToOwn(MsgX(lParam));   // the editor's own pixels, as the view's size the pick is made against (text_scale.h)
	pickY = host::TextScale_ToOwn(MsgY(lParam));
	pickInBox = threeMainBox.width > 0;

	if (pickInBox)
	{
		pickX = at.x - threeMainBox.x;
		pickY = at.y - threeMainBox.y;
	}
}

// Scroll Lock's pick given up (the right button, or Esc held while a button is down): the centre as it was; a held button's move may have asked the frame for a pick, which is then no click either
static void RotationPickGiveUp()
{
	rotationPickWaiting = false;
	rotationPickButtonHeld = false;
	pickAsked = false;
}

// A button pressed while Scroll Lock's pick waits (FUN_004720c0 0x472130-0x472140): the right one gives up (bit 2), so does any with Esc held at that moment (the Esc slot is read only then: Esc on its
// own does nothing); the left and the middle pick (any bit but 2 reaches FUN_00559750). True: the press is the pick's.
static bool RotationPickButton(HWND window, LPARAM lParam, bool right)
{
	if (!rotationPickWaiting)
	{
		return false;
	}

	if (right || KeyHeldNow(kKeyEscape))
	{
		RotationPickGiveUp();
	}
	else
	{
		rotationPickButtonHeld = true;
		RotationPickPress(window, lParam);
	}

	return true;
}

static LRESULT EditorWindowProcAsItWas(HWND window, UINT message, WPARAM wParam, LPARAM lParam);

// A close under way on another thread (its box up there: oom_guard.h): this one, the frames' thread, draws nothing, saves nothing and reads nothing of the level, a timed save
// included, until the close ends the program. It only hands its windows' messages on (EditorWindowProc gives them to Windows' default while a close is under way), so they
// never hang
static void WaitWhileTheEditorCloses()
{
	while (host::OomGuard_Closing())
	{
		EditorWindow_Pump();

		EditorWindow_Wait(50);
	}
}

#ifdef __linux__
static bool ProgramFolder(char *folder, size_t size);   // below: the folder the program is in, ending in a separator
static bool firstLaunchWindowMade = false;     // the first launch's own window (main, FilePicker_UseScreen) is up
static bool firstLaunchRendererMade = false;   // and its renderer

// THE FILE PICKER'S FRAME (file_picker.h; Linux only: Windows has its own dialogs). The picker is modal for its caller, so it runs this frame over and over until its answer is given: the window's
// messages are pumped (a key or a click reaches the open dialog as it reaches any other), a -keys shot asked for is saved with the frame that follows it, the open dialogs are drawn over a plain frame
// (as the screen with no file draws its box), and the script goes on (the step in hand was the one that opened the picker). False: the editor is closing, or the script has ended and the run would
// otherwise never end, so the picker is given up. Nothing of the level is touched: the main loop comes back to the frame it was in.
static bool EditorPickerFrame(void *)
{
	static long frames = 0;

	if (!running || host::OomGuard_Closing())
	{
		return false;
	}

	if (frames == 0)
	{
		frames = keyFrameNow;
	}

	frames++;
	EditorWindow_Pump();
	WaitWhileTheEditorCloses();

	RECT client = { 0, 0, 0, 0 };

	EditorWindow_Inside(editorWindow, &client);

	int const width = client.right - client.left, height = client.bottom - client.top;

	if (!running || width < 64 || height < 48)
	{
		return running;
	}

	// a run whose script has ended while the picker is still open is over: the picker is given up so the main loop can end it
	if (keyScriptDoneAt && frames > keyScriptDoneAt + 3)
	{
		return false;
	}

	host::Dialogs_SetScreen(0, 0, width, height);

	if (!ViewSurface_BeforeFrame(width, height, width, height))
	{
		if (ViewSurface_IsBroken())
		{
			return false;
		}

		EditorWindow_Wait(10);
		return true;
	}

	// the shot the script asked for on the frame before is this frame (as the main loop saves it)
	int const keyShot = keyShotAsked;
	char shotPath[MAX_PATH] = "";
	char programFolder[MAX_PATH];

	keyShotAsked = 0;

	bool const shotMade = keyShot && ProgramFolder(programFolder, sizeof(programFolder)) && _snprintf_s(shotPath, sizeof(shotPath), _TRUNCATE, "%sshot-%02d.png", programFolder, keyShot) >= 0;
	NoFileFrame frame = { width, height };

	LevelView_DrawNoLevel(shotMade ? shotPath : nullptr, AddTheNoFilePanels, &frame);

	if (keyScriptGiven)
	{
		keyFrameNow = frames;
		PlayTheKeyScript(frames, width, height);
	}

	Sleep(15);
	return true;
}
#endif   // __linux__

// THE WAY IN FROM WINDOWS (both windows, the editor's and the view, and every message: keys, mouse, menus, dropped files, painting). What comes out of
// the procedure as it was is caught here, inside, so no exception ever crosses Windows' own code (in a 32-bit program on 64-bit Windows one
// can be swallowed there without a word). A bad_alloc that reaches here wasn't proven safe to refuse (an action that was is refused inside it,
// OomGuard_Refusable), so the editor closes on purpose, as on anything else nobody expected: oom_guard.h. (Added 2026-12-12, Tao 1.)
static LRESULT CALLBACK EditorWindowProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
	// while a close's box is up, its messages go to Windows' default: nothing of the editor's reads a level that may be half-changed
	if (host::OomGuard_Closing())
	{
		return EditorWindow_Default(window, message, wParam, lParam);
	}

	host::OomGuard_TakeTheReserveAgain();

	try
	{
		return EditorWindowProcAsItWas(window, message, wParam, lParam);
	}
	catch (std::bad_alloc const &)
	{
		host::OomGuard_Close(host::OomClose::OutOfMemory, "the editor's window (a message)");
	}
	catch (std::exception const &)
	{
		host::OomGuard_Close(host::OomClose::Unexpected, "the editor's window (a message)");
	}
	catch (...)
	{
		host::OomGuard_Close(host::OomClose::Unexpected, "the editor's window (a message)");
	}
}

static LRESULT EditorWindowProcAsItWas(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
	if (noFileScreenOn)
	{
		return NoFileProc(window, message, wParam, lParam);
	}

	// the screenshot keys come before anything else (#78): no menu, pop-up, dialog or prompt sees them
	if (ShotKey(message, wParam, lParam))
	{
		return 0;
	}

	// Alt+P on Sky Map is P (it played the clock back until 2026-12-14; star_proof_view.h): the character Windows sends after it is taken here, or it would ring the bell (2026-12-08)
	if (message == kMsgSysChar && (wParam == 'p' || wParam == 'P') && host::SkyMapScreen_Is(barScreen))
	{
		return 0;
	}

	// F10 is an F key like the others (camera slot 9): Windows sends it as a system key, which the editor takes as the plain key it is
	if ((message == kMsgSysKeyDown || message == kMsgSysKeyUp) && wParam == kKeyF10)
	{
		message = message == kMsgSysKeyDown ? kMsgKeyDown : kMsgKeyUp;
	}

	// DELETE ON THE SHAPE MODE SCREEN takes the piece the gizmo has picked out of the working pieces, and nothing else: the key is the screen's for good, so it never reaches the level behind (a key down
	// once, not its repeats; its key-up and every other key are dropped below)
	if (host::ShapeModeScreen_Is(barScreen) && message == kMsgKeyDown && wParam == kKeyDelete && !(lParam & (1 << 30)) && !AMenuIsOpen() && !popupBar.IsOpen() && !ADialogIsOpen() && promptFor == kPromptNone)
	{
		shapeModeWords = host::ShapeMode_DeletePicked();
		statusWords = shapeModeWords.c_str();
		keyDown[wParam & 0xFF] = false;
		return 0;
	}

	// THE SHAPE MODE SCREEN'S KEYS (shape_mode.h): with no menu, window or prompt open, a key that is not the screen's own (A, Z, P) does nothing: the level behind is hidden, and Delete, the
	// zoom (Insert), the fly keys, the camera slots and Object Placement's keys would change it (the report of 2026-12-18: the level was reached through the mode). System keys are the menu bar's
	if (host::ShapeModeScreen_Is(barScreen) && (message == kMsgKeyDown || message == kMsgKeyUp) && !AMenuIsOpen() && !popupBar.IsOpen() && !ADialogIsOpen() && promptFor == kPromptNone &&
		!host::ShapeMode_OwnsKey((int)wParam))
	{
		keyDown[wParam & 0xFF] = false;
		return 0;
	}

	// Esc gives a piece gizmo's drag up (shape_mode.h)
	if (host::ShapeModeScreen_Is(barScreen) && message == kMsgKeyDown && wParam == kKeyEscape && !AMenuIsOpen() && !popupBar.IsOpen() && !ADialogIsOpen() && promptFor == kPromptNone && host::ShapeMode_EditEscape())
	{
		return 0;
	}

	// P plays the break (shape_mode.h): the key goes down once (not its repeats), with no menu, window or prompt open
	if (host::ShapeModeScreen_Is(barScreen) && message == kMsgKeyDown && wParam == 'P' && !(lParam & (1 << 30)) && !AMenuIsOpen() && !popupBar.IsOpen() && !ADialogIsOpen() && promptFor == kPromptNone)
	{
		shapeModeWords = host::ShapeMode_PlayStart();
		statusWords = shapeModeWords.c_str();
		return 0;
	}

#ifdef _WIN32
	if (message == kMsgSetCursor && LOWORD(lParam) == HTCLIENT && AutoPlotCommand_BusyCursor()) return TRUE;   // a running auto-plot: the busy cursor (autoplot_command.h)
#endif

	if (message == kMsgMouseMove || message == kMsgLeftDown || message == kMsgLeftUp || message == kMsgRightDown || message == kMsgRightUp)
	{
		barPointerY = InThePanels(window, lParam).y;
		barPointerX = InThePanels(window, lParam).x;
	}

	// an open menu's row under the pointer is the pointed one, orange (FUN_004b7dd0 -> FUN_004b7590, view-state-table.md H-5d)
	if (message == kMsgMouseMove)
	{
		POINT const pointed = InThePanels(window, lParam);

		menuBar.PointAt(pointed.x, pointed.y);
		popupBar.PointAt(pointed.x, pointed.y);

		for (ui::MenuBar &lower : lowerBar)
		{
			lower.PointAt(pointed.x, pointed.y);
		}

		// BAR-5 across our rows (inteng's bar is one row; ours wraps its titles into rows, each its own MenuBar): with a menu open in one row, the pointer on a title of ANOTHER row opens
		// that title's menu and closes the other, with no press (FUN_004b7dd0 0x4b81de-0x4b82da), as MenuBar::PointAt does inside one row
		for (size_t row = 0; row < barRowCount; row++)
		{
			ui::MenuBar &here = BarRow(row);
			bool otherOpen = false;

			for (size_t other = 0; other < barRowCount; other++)
			{
				otherOpen = otherOpen || (other != row && BarRow(other).IsOpen());
			}

			if (!otherOpen || here.IsOpen())
			{
				continue;
			}

			for (size_t m = 0; m < barRows.menuCount[row]; m++)
			{
				ui::Box const title = here.TitleBox(m);

				if (pointed.x >= title.x && pointed.x < title.x + title.width && pointed.y >= title.y && pointed.y < title.y + title.height)
				{
					for (size_t other = 0; other < barRowCount; other++)
					{
						if (other != row && BarRow(other).IsOpen())
						{
							BarRow(other).Handle(ui::KeyEvent(ui::Key::Escape));
						}
					}

					here.Press(pointed.x, pointed.y);
					break;
				}
			}
		}
	}

	// No Alt tap and no F10 for the menu bar: inteng shows its bar with a press at the top of the window or with Control held (FUN_004b7c50, DAT_00d87a5f = Control, FUN_0058c010 case 0x11; Vasquez), and F10 is camera slot 9

	// Show Poly Counts' screen takes every press and the page keys (FUN_004c0950: it waits for a mouse button, Page Down or Page Up)
	if (polyScreenOpen)
	{
		if (message == kMsgKeyDown && (wParam == kKeyPageDown || wParam == kKeyPageUp))
		{
			PolyScreenPage(wParam == kKeyPageDown ? 1 : -1);
			return 0;
		}

		if (message == kMsgLeftDown || message == kMsgRightDown)
		{
			POINT const at = InThePanels(window, lParam);

			PolyScreenPress(at.x, at.y, message == kMsgRightDown);
			return 0;
		}

		if (message == kMsgKeyDown || message == kMsgChar || message == kMsgLeftUp || message == kMsgRightUp)
		{
			return 0;
		}
	}


	switch (message)
	{
		case kMsgSysCommand:
			if (WindowEvents_SwallowSysCommand(wParam, lParam))
			{
				return 0;
			}
			break;
		case kMsgKeyDown:
		case kMsgSysKeyDown:
		case kMsgChar:
		{
			if (message == kMsgKeyDown && wParam == kKeyPause) { TakeAScreenshot(); return 0; }   // Pause: a screenshot in every mode (FUN_0058c010 case 0x13 sets DAT_0091c010, the frame loop 0x58cfae calls FUN_00472930; bible-check.md M-1)

			// ALL STOCK MAPS running (all_stock_maps_screen.h): Esc stops it after the level it is on, and does nothing else
			if (message == kMsgKeyDown && wParam == kKeyEscape && !ADialogIsOpen() && host::AllStockMapsScreen_Esc())   // not while a dialog is open: its Esc is the dialog's
			{
				return 0;
			}

			if (textureColourPicking) { return 0; }   // Select Colour's grid: FUN_00560620's loop reads no key, only a mouse press (0x56086a)

			// AN OPEN DIALOG TAKES THE KEYS FIRST (moved here 2026-12-12 by Melanikus): it is drawn over everything but Select Colour's grid (just above), so a
			// key goes to it before anything under it: a help text over the level, a pick or a zoom waiting, the volume editor, Stability flags, the collector.
			// Before, a help text under "Save changes?" took every key, so the question could not be answered by Enter or Esc
			// the letter of the key that opened the window (dialogKeySwallowChar): only the one character message that comes next
			if (message == kMsgChar && dialogKeySwallowChar != 0)
			{
				int const swallowed = dialogKeySwallowChar;

				dialogKeySwallowChar = 0;

				if (tolower((int)wParam) == swallowed && ADialogIsOpen())
				{
					screenKeySwallowChar = 0;   // the same character message, if a screen key opened the window
					return 0;
				}
			}

			// a dialog of inteng's (dialog_box.h, list_picker.h) takes every key; but under a form whose view stays live (Water Options), Esc during a water surface's
			// drag puts the surface back, as the drag's own words say, and the window stays open
			if (ADialogIsOpen() && host::Dialogs_ViewLive() && message == kMsgKeyDown && wParam == kKeyEscape && WaterGizmo_Key(kKeyEscape, false, false))
			{
				return 0;
			}

			if (ADialogIsOpen() && message != kMsgSysKeyDown)
			{
				DialogKey(message, wParam);
				return 0;
			}

			// Scroll Lock's pick waiting (CAM-8): FUN_004720c0's loop reads no key, so no key acts; a key down is only HELD (inteng's key tables follow the keys during the loop, FUN_0058c010),
			// which is how Esc held at a press gives the pick up (0x472139) and how keys held through the wait act after it
			if (rotationPickWaiting)
			{
				if (message == kMsgKeyDown)
				{
					keyDown[wParam & 0xFF] = true;

					// Esc pressed while a press of the wait is still down: the loop's next round sees the button and Esc together and gives up (0x472139)
					if (wParam == kKeyEscape && rotationPickButtonHeld)
					{
						RotationPickGiveUp();
					}
				}

				// Windows' own system keys go on to it (Alt+F4 closes the window, as it does in inteng's wait: the pump FUN_0058b700 dispatches them)
				if (message == kMsgSysKeyDown)
				{
					break;
				}

				return 0;
			}

			// Insert's zoom waiting (FUN_00471cb0): its loops read only the mouse word, the pointer and Escape (0x471ce6 / 0x471f69: Escape gives it up), so no other key acts meanwhile, Home
			// included; a key down is only held (a review of S-VOL-11, 11-17: Home, H / N, F keys and the volume editor's keys acted during the wait)
			if (zoomStage != 0)
			{
				if (message == kMsgKeyDown)
				{
					keyDown[wParam & 0xFF] = true;

					if (wParam == kKeyEscape)
					{
						ZoomCancel();   // "(escape cancels process)"
						statusWords = "Zoom cancelled";
					}
				}

				if (message == kMsgSysKeyDown)
				{
					break;
				}

				return 0;
			}

			// the live Snap To Vertex: Escape (slot 0xd87a45) puts the object back where it was, nothing written (0x4da8ef-0x4da941)
			if (snapLive && message == kMsgKeyDown && wParam == kKeyEscape)
			{
				SnapLiveEnd(false);
				return 0;
			}

			// Module Linking's Show All is let go by Escape (slot 0x45, FUN_004c1a90 0x4c1aff), which does nothing else (row ML-M-3)
			if (showAllHeld && OnModuleLinkingScreen() && message == kMsgKeyDown && wParam == kKeyEscape)
			{
				ShowAllRelease();
				return 0;
			}

			// the volume editor (FUN_005277c0): S, X, Return and the keys of the screen it shadows
			if (volume.on && (message == kMsgKeyDown || message == kMsgSysKeyDown) && VolumeKey(wParam))
			{
				return 0;
			}

			if (volume.on && message == kMsgChar)
			{
				return 0;
			}

			// Stability flags' keys (FUN_00527370): Return ends (slot 0xd87a46), T switches the polygons / lines (slot 0xd87a94)
			if (stabilityActive && OnStrategyScreen() && (message == kMsgKeyDown || message == kMsgSysKeyDown) && (wParam == kKeyEnter || wParam == 'T'))
			{
				if (wParam == kKeyEnter)
				{
					StabilityEnd();
				}
				else
				{
					StabilityToggleLines();
				}

				return 0;
			}

			// the collector's keys (FUN_00526bf0): Return ends (slot 0xd87a46), L empties the list (slot 0xd87a8c)
			if (copyCollecting && OnStrategyScreen() && (message == kMsgKeyDown || message == kMsgSysKeyDown) && (wParam == kKeyEnter || wParam == 'L'))
			{
				if (wParam == kKeyEnter)
				{
					CopyCollectEnd();
				}
				else
				{
					copyTargets.clear();
				}

				return 0;
			}

			// the object pick of a view (S-KC-5) and the Lift's positions collector (FUN_00526bf0): Return (slot 0xd87a46) ends the pick; neither reads Escape: its slot is only HELD (kept in keyDown), and the view
			// ends after them when it is still down
			if (strategyEditFan && (!strategyPickField.empty() || copyCollecting) && !ADialogIsOpen() && (message == kMsgKeyDown || message == kMsgSysKeyDown) && (wParam == kKeyEnter || wParam == kKeyEscape))
			{
				if (wParam == kKeyEscape)
				{
					keyDown[kKeyEscape] = true;
				}
				else if (!strategyPickField.empty())
				{
					StrategyPickEnd();
				}

				return 0;
			}

			// the pick (FUN_00527540) and the collector (FUN_00526bf0) are loops of their own: each reads the mouse and Return (the collector also its L, Ctrl and Shift) and runs FUN_00529370's frame
			// (the view distance, Insert / Home), never the mode's own key reader FUN_00524e90 (E = Edit Strategy 0x524ee7, Tab = back to Object Placement 0x524eca) nor a view's V. So E, V and Tab do
			// nothing while either waits. Before, they fell through to the mode: E opened the view again and left the pick's choice the selection, drawn red with nothing picked (S-62's review, 11-17)
			if (OnStrategyScreen() && (!strategyPickField.empty() || copyCollecting) && !ADialogIsOpen() && message == kMsgKeyDown && (wParam == 'E' || wParam == 'V' || wParam == kKeyTab))
			{
				return 0;
			}

			// a kind's Edit view is a loop of its own as well (S-KC-1: its lines drawn, then FUN_0057bd90), which never calls the mode's key reader either: so Tab, the mode's way back to
			// Object Placement (0x524eca), does nothing while a view is up. A form's window takes every key itself; a view with no form (a Binary Switch's, 52) does not. Before (found
			// 2026-12-11), Tab there was the mode's Tab: it asked to save first, and the answer left Strategy Data without ending the view (no StrategyViewEnd on that way out)
			if (OnStrategyScreen() && strategyEditFan && !ADialogIsOpen() && message == kMsgKeyDown && wParam == kKeyTab)
			{
				return 0;
			}

			// the Mission Objective's P / V (S-K70-8, 0x532dc3: slots 0xd87a90 / 0xd87a96): the alteration row under the POINTER's y has its word bit 2 / bit 1 flipped
			// a Track Object's main page: P (slot 0xd87a90) acts as a click at y 32 (S-K72-2)
			// (the "Which ...?" window P opens never gets P's own letter: dialogKeySwallowChar, as for every key that opens one of inteng's windows)
			if (strategyEditFan && !volume.on && (strategyEditKind == 72 || strategyEditKind == 80) && trackPage < 0 && strategyPickField.empty() && !copyCollecting && !ADialogIsOpen() && message == kMsgKeyDown && wParam == 'P')
			{
				StrategyViewClickAt(0, 32);
				dialogKeySwallowChar = ADialogIsOpen() ? 'p' : 0;
				return 0;
			}

			// a Hierarchy Object's main page: P (slot 0xd87a90) acts as a click at y 16 (FUN_00533a40 0x533ba5; S-K76-2)
			if (strategyEditFan && !volume.on && strategyEditKind == 76 && trackPage < 0 && strategyPickField.empty() && !copyCollecting && !ADialogIsOpen() && message == kMsgKeyDown && wParam == 'P')
			{
				StrategyViewClickAt(0, 16);
				dialogKeySwallowChar = ADialogIsOpen() ? 'p' : 0;
				return 0;
			}

			// a Binary or Linked Switch's T (slot 0xd87a94, FUN_0052d700 0x52d9ee): the target pick, as a press on its line (S-K52-4); P (slot 0xd87a90, 0x52da56): the Switch Properties form (S-K52-3)
			if (strategyEditFan && !volume.on && (strategyEditKind == 52 || strategyEditKind == 61) && strategyPickField.empty() && !copyCollecting && !ADialogIsOpen() && message == kMsgKeyDown && (wParam == 'T' || wParam == 'P'))
			{
				StrategyViewClickAt(0, wParam == 'T' ? 0x50 : 0x20);
				dialogKeySwallowChar = wParam == 'P' && ADialogIsOpen() ? 'p' : 0;   // P's letter is not typed into the form's seconds field
				return 0;
			}

			// a Multiple Target Switch's keys (FUN_0052f700 0x52fbda-0x52feb0; S-K66-3..7), each on the target row under the POINTER (StrategyView_MultiTargetAt): S flips its request's bit 0 (slot 0xd87a93),
			// D duplicates it, Shift + D removes it (0xd87a84, FUN_00530430 / FUN_005304a0), T flies to it and opens the targets' collector (0xd87a94, FUN_0052ff10), P the form (0xd87a90); E is the common E
			if (strategyEditFan && !volume.on && (strategyEditKind == 66 || strategyEditKind == 68) && strategyPickField.empty() && !copyCollecting && !ADialogIsOpen() && message == kMsgKeyDown && (wParam == 'S' || wParam == 'D' || wParam == 'T' || wParam == 'P'))
			{
				if (wParam == 'P')
				{
					StrategyViewClickAt(0, 0x20);
					dialogKeySwallowChar = ADialogIsOpen() ? 'p' : 0;   // P's letter is not typed into the form's seconds field
				}
				else
				{
					MultiKeyUnderPointer((int)wParam, ShiftDown());
				}

				return 0;
			}

			// a Multiple Target Switch's Space (slot 0xd87a5d, 0x52fdbc-0x52fdcf): the next page of 15 targets, back to the first past the last
			if (strategyEditFan && !volume.on && (strategyEditKind == 66 || strategyEditKind == 68) && strategyPickField.empty() && !copyCollecting && !ADialogIsOpen() && message == kMsgKeyDown && wParam == kKeySpace)
			{
				MultiNextPage();
				return 0;
			}

			if (strategyEditFan && !volume.on && strategyEditKind == 70 && strategyPickField.empty() && !copyCollecting && !ADialogIsOpen() && message == kMsgKeyDown && (wParam == 'P' || wParam == 'V'))
			{
				MissionToggleUnderPointer(wParam == 'P' ? 2 : 1);
				return 0;
			}

			// an Edit view ends with Escape (slot 0xd87a45, FUN_0058c010 case 0x1b; S-KC-3). A dialog open over the view takes the Escape itself (FUN_0057c800 0x57cc91: it answers 1 and clears the slot), so the view goes on
			// E on a view with a target (S-K62-5, S-K69-6, S-K72-6, the Track main page 0x534a82): the target's extra request data page (S-KC-8)
			if (strategyEditFan && !volume.on && !requestPageOn && strategyPickField.empty() && !copyCollecting && !ADialogIsOpen() && message == kMsgKeyDown && wParam == 'E')
			{
				StrategyRequestE();
				return 0;
			}

			// Escape on the page ends it, and only it (INTENG BUG, FIXED: inteng's Mission, Track and Message pages left the Escape slot set and ended the view under them too; StrategyView_RequestEscapeEndsView)
			if (strategyEditFan && requestPageOn && !ADialogIsOpen() && wParam == kKeyEscape && (message == kMsgKeyDown || message == kMsgSysKeyDown))
			{
				RequestPageEnd(true);
				return 0;
			}

			if (strategyEditFan && !ADialogIsOpen() && wParam == kKeyEscape && (message == kMsgKeyDown || message == kMsgSysKeyDown))
			{
				StrategyViewEnd();
				return 0;
			}

			// A help text over the level waits for a MOUSE BUTTON only ("Click to continue.": FUN_004724f0 loops on the mouse flag _DAT_00d8806a and reads no key): a key does nothing
			if (textPanelText && (message == kMsgKeyDown || message == kMsgSysKeyDown))
			{
				return 0;
			}

			// An open prompt takes every key (M-1)
			if (promptFor != kPromptNone && message != kMsgSysKeyDown)
			{
				if (message == kMsgChar && promptSwallow)
				{
					int const swallowed = promptSwallow;

					promptSwallow = 0;

					if (tolower((int)wParam) == swallowed)
					{
						return 0;
					}
				}

				if (!formRows.empty())
				{
					FormKey(message, wParam);
				}
				else
				{
					PromptKey(message, wParam);
				}

				return 0;
			}

			// the character of a screen key already done (see screenKeySwallowChar)
			if (message == kMsgChar && screenKeySwallowChar != 0)
			{
				int const swallowed = screenKeySwallowChar;

				screenKeySwallowChar = 0;

				if (tolower((int)wParam) == swallowed)
				{
					return 0;
				}
			}

			// The Shape Chooser takes its own keys while it is open (Return: with the shape, Escape: without, Page Up / Page Down: the previous / next shape, S: pick from the list)
			if (chooserActive && message == kMsgKeyDown && ShapeChooserKey(wParam))
			{
				return 0;
			}

			// and the placement picker takes every key while it is open, a dialog or the name's prompt aside (shape_picker_screen.h)
			if (ShapePickerScreen_IsOpen() && message == kMsgKeyDown && !host::Dialogs_IsOpen() && promptFor == kPromptNone && ShapePickerScreen_Key(wParam))
			{
				return 0;
			}

			// M-3 (bar_letter.h; reassess/bible-check.md): while the bar waits (Control held, or the pointer on it; not over a Strategy Edit view, nor Texture Map's own bars, FUN_0057b6f0) and
			// nothing else has the keyboard, a letter that is a first-row title's underlined one opens that title as a press on it would (inteng's FUN_004b7740, 0x4b7fb0), and is taken
			if (message == kMsgKeyDown && !(lParam & (1 << 30)) && !AMenuIsOpen() && !(fieldsHaveKeys && fieldHost.Showing()) && promptFor == kPromptNone && !host::Dialogs_IsOpen() &&
				!strategyEditFan && !TextureBarsAlwaysShown() && (KeyHeldNow(kKeyCtrl) || barVisible))
			{
				int32_t const title = host::BarLetter_Title(barRows.menus[0], barRows.menuCount[0], (uint32_t)wParam);

				if (title >= 0 && (size_t)title < barRows.menuCount[0])
				{
					ui::Box const box = menuBar.TitleBox((size_t)title);

					AfterMenu(menuBar.Press(box.x + box.width / 2, box.y + box.height / 2), menuBar);
					return 0;
				}
			}

			ui::Event event;
			bool const menuWasOpen = AMenuIsOpen();
			bool const typingHere = fieldsHaveKeys && fieldHost.Showing();   // the keyboard is in the field panel (S3d)
			bool const shiftHeld = ShiftDown();
			bool const ctrlHeld = KeyHeldNow(kKeyCtrl);
			bool const altHeld = KeyHeldNow(kKeyAlt);

			if (WindowEvents_FromMessage(message, wParam, shiftHeld, ctrlHeld, altHeld, &event))
			{
				HandleEvent(event);
			}

			// Esc, with no menu open (an open menu took it: menuWasOpen), closes the panel opened last (L-1)
			// the mouse gizmo's keys first (gizmo_screen.h): G, Esc while a drag is held, Ctrl+Z (none of them a key of inteng's Object Placement)
			if (message == kMsgKeyDown && !typingHere && !menuWasOpen && !AMenuIsOpen() && !altHeld && !(lParam & (1 << 30)) && wParam == 'G' && !ctrlHeld && SurfaceAlignKey()) { return 0; }   // G while the centre ball is held: the align (the owner, 11-19)
			if (message == kMsgKeyDown && !typingHere && !menuWasOpen && !AMenuIsOpen() && !altHeld && !(lParam & (1 << 30)) && wParam == 'F' && !ctrlHeld && !shiftHeld && SurfaceFlipKey()) { return 0; }   // F while the object slides: the flip (the owner, 11-24); else Fly selected object
			// the picker's object following the mouse: no other key runs anything (PlacementAttachRefuses) but the slide's own (G and F above, Esc before) and the camera's, whose held
			// state is read each frame (the move keys, Insert's zoom, Home, and Shift, Ctrl and Alt on their own). Frost's MUST 1 on 3270e559: J would fly the very object the slide
			// moves, ',' and '.' edit its alternate locations, the gizmo's Ctrl+Z undoes a move, and none of them goes through RunAction
			if (message == kMsgKeyDown && attachedNew && snapLive && !IsAMoveKey(wParam) && wParam != kKeyInsert && wParam != kKeyHome && wParam != kKeyShift && wParam != kKeyCtrl &&
				wParam != kKeyAlt && PlacementAttachRefuses()) { return 0; }
			if (message == kMsgKeyDown && WaterPictureGrid_IsOpen()) { if (wParam == kKeyEscape) { WaterPictureGrid_Escape(); } return 0; }   // the water's picture grid keeps the keys: Esc keeps the picture (water_picture_grid.h)
			if (message == kMsgKeyDown && wParam == kKeyF6 && host::SkyMapScreen_Is(barScreen)) { statusWords = shiftHeld ? host::GroundInset_Toggle() : host::GroundInset_AimNext(); return 0; }   // Sky Map's ground inset, F6 the next body, Shift+F6 hide or show (ground_proof_view.h)
			// THE CLOCK'S KEYS on Sky Map (star_proof_view.h; his words 2026-12-08, "Also, P, not F8", "O stops, like in hierarchy mode"): P plays, O plays back,
			// each again faster, the other key stops, Home goes back to the start (his words 2026-12-14: "let's remove the shift and alt stuff and make it
			// simpler": Shift and Alt change nothing); a key's repeats change nothing. Alt+P comes as kMsgSysKeyDown, taken here as P before the
			// menus see Alt; F8 is free here again (it jumped the clock, then ran it while held). Ctrl+P is not the clock's (since 2026-12-12: it was slower, and
			// Ctrl shows the menu bar, so the two clashed): Ctrl with P alone is left to the bar, as any letter with Ctrl (Ctrl+Alt+P, AltGr on some keyboards, is P)
			if ((message == kMsgKeyDown || message == kMsgSysKeyDown) && wParam == 'P' && host::SkyMapScreen_Is(barScreen) && !ADialogIsOpen() && !(lParam & (1 << 30)) &&
			    !(ctrlHeld && !altHeld && message == kMsgKeyDown))
			{
				statusWords = host::StarProof_ClockPress(true);   // P forward; Shift and Alt change nothing since 2026-12-14 ("remove the shift and alt stuff")
				return 0;
			}
			// Ctrl+O and Ctrl+Shift+O are not the clock's either (since 2026-12-12, as Ctrl+P): Ctrl with O is left to the bar
			if (message == kMsgKeyDown && wParam == 'O' && host::SkyMapScreen_Is(barScreen) && !ADialogIsOpen() && !typingHere && !(lParam & (1 << 30)) &&
			    !(ctrlHeld && !altHeld))
			{
				statusWords = host::StarProof_ClockPress(false);   // O back: stops a clock playing forward, plays back from stopped, faster back again
				return 0;
			}
			if (message == kMsgKeyDown && wParam == kKeyHome && host::SkyMapScreen_Is(barScreen) && !ADialogIsOpen() && !typingHere) { statusWords = host::StarProof_ClockToStart(); return 0; }
   // Sky Map's one clock held or run, Shift: back to the system's start, held (star_proof_view.h)
			// W (was O, which stops the clock now, as in Hierarchy): the orbits or the level (2026-12-08; L is the lighting's look here)
			if (message == kMsgKeyDown && wParam == 'W' && !typingHere && !menuWasOpen && !AMenuIsOpen() && !altHeld && !(lParam & (1 << 30)) && !ADialogIsOpen() &&
			    host::SkyMapScreen_Is(barScreen)) { host::StarProof_ShowOrbits(!host::StarProof_OrbitsShown()); statusWords = host::StarProof_OrbitsShown() ? "Sky Map: the orbits (W: the level)" : "Sky Map: the level (W: the orbits)"; return 0; }   // the one Sky Map's key to the level view (star_proof_view.h)
			if (message == kMsgKeyDown && wParam == kKeyEscape && (host::StarProof_HandleDragging() || host::SkyShips_RingsShown() || host::SkyShips_LiningUp())) { std::string words; host::StarProof_HandleEscape(&words); statusWords = words.c_str(); return 0; }   // Sky Map's handle drag given up (star_proof_view.h)
			// Esc on Sky Map, with no drag, dialog or menu to give up first: nothing selected, and the ground inset looks free (ground_proof_view.h, LOOKING FREE)
			if (message == kMsgKeyDown && wParam == kKeyEscape && host::SkyMapScreen_Is(barScreen) && !ADialogIsOpen() && !typingHere && !menuWasOpen && !AMenuIsOpen() &&
			    !(lParam & (1 << 30)) && host::GroundInset_Shown())
			{
				host::StarProof_Select(-1);
				statusWords = host::GroundInset_LookFree();
				return 0;
			}
			// Ctrl+Z on Sky Map takes back its last change, once (star_edit.h StarEdit_TakeBack; added 2026-12-12), not while a handle's drag is held
			if (message == kMsgKeyDown && wParam == 'Z' && ctrlHeld && !shiftHeld && !altHeld && host::SkyMapScreen_Is(barScreen) && !ADialogIsOpen() && !typingHere &&
			    !menuWasOpen && !AMenuIsOpen() && !(lParam & (1 << 30)) && !host::StarProof_HandleDragging()) { host::StarEdit_TakeBack(host::StarEditHostNow()); return 0; }
			if (message == kMsgKeyDown && !typingHere && !menuWasOpen && !AMenuIsOpen() && !altHeld && !(lParam & (1 << 30)) && WaterGizmo_Key((unsigned)wParam, shiftHeld, ctrlHeld)) { return 0; }   // the water surface's Esc / Ctrl+Z (water_gizmo.h)
			if (message == kMsgKeyDown && !typingHere && !menuWasOpen && !AMenuIsOpen() && !altHeld && !(lParam & (1 << 30)) && WaterfallGizmo_Key((unsigned)wParam, shiftHeld, ctrlHeld)) { return 0; }   // the waterfall's Esc / Ctrl+Z (waterfall_gizmo.h)
			if (message == kMsgKeyDown && !typingHere && !menuWasOpen && !AMenuIsOpen() && !altHeld && !(lParam & (1 << 30)) && WaypointGizmo_Key((unsigned)wParam, shiftHeld, ctrlHeld)) { return 0; }   // the waypoint-box gizmo's Esc / Ctrl+Z first (waypoint_gizmo.h)
			if (message == kMsgKeyDown && !typingHere && !menuWasOpen && !AMenuIsOpen() && !altHeld && !(lParam & (1 << 30)) && GizmoScreen_Key((unsigned)wParam, shiftHeld, ctrlHeld)) { return 0; }

			// Esc in the field panel (S3d) gives up the edit (the panel did, as it got the key) and takes the keyboard out of the panel; it
			// closes nothing
			if (message == kMsgKeyDown && wParam == kKeyEscape && typingHere)
			{
				fieldsHaveKeys = false;
			}
			else if (message == kMsgKeyDown && wParam == kKeyEscape && !menuWasOpen && !(lParam & (1 << 30)) && GiveUpTheClickWaits())
			{
				// A command was waiting for a click (P4), or Set Parent's Pick (since 2026-12-12): Esc gave it up and said so, and does nothing else
			}
			else if (message == kMsgKeyDown && wParam == kKeyEscape && !menuWasOpen && !(lParam & (1 << 30)) && host::BitmapEditScreen_CancelWait())
			{
				// Replace texture was waiting for a dropped picture (bitmap_edit_screen.h): Esc gives it up, and does nothing else
				statusWords = "Replace texture: given up, nothing replaced";
			}
			else if (message == kMsgKeyDown && wParam == kKeyEscape && !menuWasOpen && !(lParam & (1 << 30)))
			{
				CloseTheTopPanel();
			}

			// A key of the layout in use does its action (editor_actions.h), read as the key itself, never as the letter it types. Not while
			// a menu has the keys, not with Alt (or AltGr, Ctrl and Alt) held, and only on the key's first press: a key held down sends
			// kMsgKeyDown again and again, with bit 30 of lParam saying it was down already. (Added 2026-11-14 by Melanikus (Dietrich), F3.)
			bool screenKeyDone = false;

			// A key a SCREEN of inteng reads itself (screen_keys.h): the screen's own key wins over the editor's, as inteng's handler is the one that reads the key there
			if (message == kMsgKeyDown && !typingHere && !menuWasOpen && !AMenuIsOpen() && wParam <= 0xFF && !(lParam & (1 << 30)) && !altHeld && !ctrlHeld)
			{
				screenKeyDone = RunScreenKey((uint8_t)wParam, shiftHeld);
				screenKeySwallowChar = screenKeyDone && ((wParam >= 'A' && wParam <= 'Z') || (wParam >= '0' && wParam <= '9')) ? tolower((int)wParam) : 0;
			}

			if (!screenKeyDone && message == kMsgKeyDown && !typingHere && !menuWasOpen && !AMenuIsOpen() && wParam <= 0xFF && !(lParam & (1 << 30)))
			{
				const EditorAction *const action =
					EditorActions_ForKey(kEditorActions, kEditorActionCount, (uint8_t)wParam, shiftHeld, ctrlHeld, altHeld);

				if (action)
				{
					RunAction(action->id);
				}
			}

			// Hierarchy's Ctrl+R / Ctrl+F: the keys below want no Ctrl, so these are read here, with Ctrl held (HierarchyCtrlKey)
			if (message == kMsgKeyDown && !typingHere && !menuWasOpen && !AMenuIsOpen() && !altHeld && ctrlHeld)
			{
				HierarchyCtrlKey(wParam);
			}

			// The Texture Map's Ctrl keys (TM-A2): inteng's key table gives them as it gives the others (FUN_00557ea0 0x557ee7; texture_map_screen.cpp TextureMapKeyCommandRun),
			// read here because the keys below want no Ctrl
			if (message == kMsgKeyDown && !typingHere && !menuWasOpen && !AMenuIsOpen() && !altHeld && ctrlHeld && onTextureMap && !textureChooserOn && wParam <= 0xFF && !(lParam & (1 << 30)))
			{
				TextureMapKeyCommandRun((uint8_t)wParam, shiftHeld, true);
			}

			// The camera's speed keys (above): ] and [ as typed, so they are the ones on the keyboard's own layout; Space; and Classic's Shift+A and
			// Shift+Z, on a key's first press
			if (!typingHere && !menuWasOpen && !AMenuIsOpen() && !altHeld && !ctrlHeld)
			{
				if (message == kMsgChar)
				{
					if ((wParam == ',' || wParam == '.') && WaypointViewsOn())
					{
						// Waypoint mode: the previous / next waypoint of the list is the current one (ours: inteng picks the box nearest the click in its 3D view)
						if (waypointMode.Mode() == 2)
						{
							// Edit Extents: < zooms out and > zooms in (inteng's help of the screen)
							waypointMode.Zoom(wParam == '.' ? 1 : -1);
						}
						else
						{
							waypointMode.Step(wParam == '.' ? 1 : -1);
						}

						snprintf(threeWords, sizeof(threeWords), "%s", waypointMode.Words().c_str());
						statusWords = threeWords;
					}
					else if ((wParam == ',' || wParam == '.') && OnTheTrackScreen() && trackEd.state != host::TrackState::Off)
					{
						// inteng's < and > step the section's extra spin (FUN_004f2380 / FUN_004f2400 with the section's [+0xb4] -/+ 1.0), which only a section with the raw-turn flag has (FUN_004f2470 does nothing else): not built; Next / Previous Section are Page Down / Page Up
						statusWords = "< and > step a spin section's angle in inteng, and no menu there can make a spin section (unfinished in inteng; the stock levels have none): nothing to step. Page Down / Page Up are Next / Previous Section";
					}
					else if ((wParam == ',' || wParam == '.') && ThreeViewsOn() && trackSectionCount > 0)
					{
						// The current section of the track, stepped (ours: inteng's keys for it are not read yet): the views show its start and end markers
						trackSection += wParam == '.' ? 1 : -1;
						trackDirty = true;
						_snprintf_s(trackWords, sizeof(trackWords), _TRUNCATE, "Section %d of %d (, and . step it: ours, inteng's keys are unread)",
							(int)(((int64_t)trackSection % (int64_t)trackSectionCount + (int64_t)trackSectionCount) % (int64_t)trackSectionCount) + 1, (int)trackSectionCount);
						statusWords = trackWords;
					}
					else if (wParam == ']')
					{
						ChangeTheSpeed(1);
					}
					else if (wParam == '[')
					{
						ChangeTheSpeed(-1);
					}
				}
				else if (message == kMsgKeyDown && !(lParam & (1 << 30)) && !screenKeyDone)   // a key a screen did (screen_keys.h) is not also the editor's
				{
					bool multiTookKey = false;   // Copy Texturing > multiple took this key (T and P at its choice, Esc): the mode's own T (wrap) and the others do not hear it

					if (onTextureMap && textureMultiMode != 0 && (wParam == kKeyEscape || (textureMultiMode == 5 && (wParam == 'T' || wParam == 'P'))))
					{
						multiTookKey = true;
						if (wParam == kKeyEscape)
						{
							textureMultiMode = 0;
							statusWords = "Texture Map: copying multiple polygons was cancelled";
						}
						else
						{
							TextureMultiDo(wParam == 'P');
						}
					}
					else if (onTextureMap && textureChooserOn && wParam == kKeyEscape)
					{
						textureChooserOn = false;
						statusWords = "Texture Map: the texture chooser was cancelled";
					}
					else if (onTextureMap && textureChooserOn)
					{
						// the chooser keeps the keys (its own are not built)
					}
					else if (onTextureMap && wParam == 'S')
					{
						textureSHeld = true;
					}

					if (multiTookKey)
					{
						// done above
					}
					else if (onTextureMap && AnimPlayStop())
					{
						// the key only ended the play
					}
					else if (onTextureMap && !textureChooserOn && !textureAnimPick && !textureAnimCopyPick && !textureCopyObject && !textureCopyPending && !textureInvertPending &&
						!(textureSHeld && (wParam == kKeyUp || wParam == kKeyLeft || wParam == kKeyRight || wParam == kKeyDown)) && TextureMapKeyCommandRun((uint8_t)wParam, shiftHeld, false))
					{
						// inteng's key table took the key (FUN_00557ea0; texture_map_screen.cpp TextureMapKeyCommandRun): the X / Y / E / R, G, U, T, C and L branches below are only
						// reached by keys it gives no command
					}
					else if (HierarchyKey(wParam))
					{
						// the Hierarchy view's keys (Space, comma, period, Home, End)
					}
					else if (PlacementKey(wParam, shiftHeld))
					{
						// Object Placement's keys (inteng's help)
					}
					else if (wParam == kKeyInsert && !(onTextureMap && TextureMapLoopWaits()) && (!OnStrategyScreen() || StrategyInASubLoop()))
					{
						// CAM-9: in Texture Map too (WinMain 0x58cff6 after every screen's frame, Texture Map's FUN_00543fa0 included; its key tables give Insert and Home nothing), not while
						// one of its waits that are loops of their own is up (TextureMapLoopWaits)
						ZoomStart();   // the Movement help's Insert
					}
					else if (wParam == kKeyHome && !(onTextureMap && TextureMapLoopWaits()) && (!OnStrategyScreen() || StrategyInASubLoop()))
					{
						ZoomReset();   // the Movement help's Home: back to the default zoom level
						statusWords = "The zoom is back to the default level";
					}
					else if (wParam == kKeyScrollLock && !(lParam & 0x40000000) && !(OnStrategyScreen() && (StrategyInASubLoop() || strategyEditFan)) && !volume.on && zoomStage == 0 &&
						!host::ClickMode_Waiting() && !moveRelWaiting && !snapLive && !AutoLinkShow_On())
					{
						// nor while another of inteng's modal waits holds the frame (Insert's zoom FUN_00471cb0, a click-mode's or Move rel. to poly's wait, the live Snap To Vertex, AutoLink's run): WinMain
						// does not get round to 0x58d004 until it ends (a review of the camera close-out, 11-17)
						// Scroll Lock (WinMain 0x58d004-0x58d00d, after every screen's frame): the rotation centre's pick waits for its press (FUN_004720c0, CAM-8). Not where inteng's frame is inside a
						// loop of its own and never gets back to WinMain: Strategy Data's flag page, Stability, the collectors, the pick loop and the volume editor (FUN_00529370's loops) and a kind's Edit
						// view (FUN_0052cbb0's wait). Texture Map too (read 11-18: WinMain reaches 0x58d009 after its frame, FUN_00543fa0, and its key tables give Scroll Lock nothing; the
						// Bible's "Misc > Screenshot (Scroll Lock)" is the menu row 0xb6 alone: acceptance-camera-scroll-lock-texture-map). NAMED: inteng runs it each frame the
						// key is HELD (a pick made with the key still down starts another); ours, once a press
						rotationPickWaiting = true;
					}
					else if (zoomStage != 0 && wParam == kKeyEscape)
					{
						ZoomCancel();   // "(escape cancels process)"
						statusWords = "Zoom cancelled";
					}
					else if (onTextureMap && textureWindowOn && (wParam == kKeyLeft || wParam == kKeyRight || wParam == kKeyUp || wParam == kKeyDown))
					{
						float const step = shiftHeld ? 10.0f : 1.0f;

						TextureWindowMoveNode(textureWinNode, wParam == kKeyLeft ? -step : wParam == kKeyRight ? step : 0.0f, wParam == kKeyUp ? -step : wParam == kKeyDown ? step : 0.0f, ctrlHeld || textureWinAllNodes);
						TextureWindowApply();
					}
					else if (onTextureMap && textureWindowOn && (wParam == kKeyPlus || wParam == kKeyMinus))
					{
						TextureWindowScale(wParam == kKeyPlus ? 0xf1 : 0xf3);   // ours, kept by the owner's ruling (board 17:52): = / - step the scale as 9 / 7 do
					}
					else if (onTextureMap && textureWindowOn && wParam == kKeyEscape)
					{
						TextureWindowToggle();
					}
					else if (onTextureMap && !textureWindowOn && textureSHeld && (wParam == kKeyUp || wParam == kKeyLeft || wParam == kKeyRight || wParam == kKeyDown))
					{
						// S and an arrow key: arrow selection
						textureArrowAsked = wParam == kKeyUp ? 1 : wParam == kKeyLeft ? 2 : wParam == kKeyRight ? 3 : 4;
					}
					else if (onTextureMap && (textureAnimPick || textureAnimCopyPick || textureCopyObject) && wParam == kKeyEscape)
					{
						textureAnimPick = false;
						textureAnimCopyPick = false;
						textureCopyObject = 0;
						statusWords = "Anim: cancelled";
					}
					else if (onTextureMap && textureCopyPending && wParam == kKeyEscape)
					{
						textureCopyPending = false;
						statusWords = "Texture Map: copy texturing cancelled";
					}
					else if (onTextureMap && wParam == kKeyEscape && TextureAlignCancel()) {}   // Texture Alignment's click stopped (texture_shared.h)
					else if (onTextureMap && textureInvertPending && (wParam == 'A' || wParam == kKeyEscape))
					{
						textureInvertPending = false;

						if (wParam == 'A')
						{
							OpenLevelFile *const open = LevelObjects_OpenForEdit();

							if (open && open->Level())
							{
								TextureInvert(open, nullptr, false, -1, true);
							}
						}
						else
						{
							statusWords = "Texture Map: invert cancelled";
						}
					}
					else if (onTextureMap && (wParam == kKeyPageDown || wParam == kKeyPageUp))
					{
						// Next Texture / Prev Texture (inteng's items 0xa and 0xb; the keys are ours)
						TextureMapStepPicture(wParam == kKeyPageDown ? 1 : -1);
					}
					else if (wParam >= kKeyF1 && wParam <= kKeyF12 && host::SkyMapScreen_Is(barScreen))
					{
						// SKY MAP KEEPS NO CAMERA PLACES (added 2026-12-12 by Melanikus): F1 to F12 bring back the level modes' camera places, and Shift with them
						// keeps one. Over the star system they mean nothing: a level opens with every place at its middle (inteng's, the first frame below), so F8
						// here put the camera at the system's middle, and Shift+F8 kept Sky Map's camera as a place the level modes brought back later. Sky
						// Map's own F keys are taken above (F6 the ground view), and Shift+F12's screenshot before everything: the rest do nothing
						statusWords = "Sky Map keeps no camera places: F6 is the ground view's next body";
					}
					else if (wParam >= kKeyF1 && wParam <= kKeyF12)
					{
						CameraKey((int)(wParam - kKeyF1) + 1, shiftHeld);
					}
					else if (barScreen < host::kIntengScreenCount && strcmp(host::kIntengScreens[barScreen].name, "Strategy Data") == 0 && wParam == 'M' && !shiftHeld && !strategyFlagPage)
					{
						// page 0 (FUN_00522980 / FUN_00524e90) reads no M (strategy-data.md S-58): nothing
					}
					else if (barScreen < host::kIntengScreenCount && strcmp(host::kIntengScreens[barScreen].name, "Strategy Data") == 0 && wParam == 'M' && !shiftHeld)
					{
						// the Movement help's "M: Select all modules": every module object joins the selection set (at most the set's 256: named)
						std::vector<host::LevelObject> rows;

						LevelObjects_Read(&rows);
						host::Selection_Clear();

						size_t picked = 0;
						size_t modules = 0;

						for (host::LevelObject const &row : rows)
						{
							int32_t index = 0;

							if (host::ModuleIndexOfId(LevelObjects_Level(), row.id, &index))
							{
								modules++;

								host::Selected one = {};

								one.kind = host::SelectedKind::Object;
								memcpy(one.objectId, row.id, host::kSelectionIdBytes);
								picked += host::Selection_Toggle(one) ? 1 : 0;
							}
						}

						cameraWords = "Selected " + std::to_string((unsigned long long)picked) + " of the level's " + std::to_string((unsigned long long)modules) + " modules" + (picked < modules ? " (the selection holds at most 256)" : "");
						statusWords = cameraWords.c_str();
					}
					else if (barScreen < host::kIntengScreenCount && strcmp(host::kIntengScreens[barScreen].name, "Path") == 0 && (wParam == 'L' || wParam == 'P' || wParam == 'D'))
					{
						// Path mode's keys (FUN_004f9d10: slot 0xd87a8c L = Add selected module to path, 0xd87a84 D = Delete last module, 0xd87a90 P = Properties); D is a movement key in the Modern layout
						PathModeCommand(wParam == 'L' ? 3 : (wParam == 'D' ? 4 : 9));
					}
					else if (barScreen < host::kIntengScreenCount && strcmp(host::kIntengScreens[barScreen].name, "Strategy Data") == 0 && wParam == 'V' && !shiftHeld)
					{
						// the Edit Strategy dialog's "V : Edit Volume" (inteng's string), as a key on the Strategy screen: the same click pick as the item. (S-59, Vasquez 11-17: T no longer does the
						// same with "T : Change Target": inteng reads T only inside the switch kinds' Edit views, which take it before this (52 / 61 / 66 / 68), and does nothing with it on page 0)
						StrategyModeCommand(0x101);
					}
					else if (barScreen < host::kIntengScreenCount && strcmp(host::kIntengScreens[barScreen].name, "Strategy Data") == 0 && wParam == 'E' && (strategyFlagPage || stabilityActive))
					{
						// the flag page (FUN_00525700) and Stability (FUN_00527370) are loops of their own: neither reads E's slot 0xd87a85, and the one reader of it on the screen, page 0's dispatcher
						// FUN_00524e90, is not called while they run (only page 0's frame FUN_00522980 calls it, 0x522a0c): nothing (strategy-data.md S-52)
					}
					else if (barScreen < host::kIntengScreenCount && strcmp(host::kIntengScreens[barScreen].name, "Strategy Data") == 0 && wParam == 'E')
					{
						// Strategy mode's E (FUN_00524e90 0x524ee7: slot 0xd87a85 makes the command 7): Edit Strategy. Shift too: the slot is set whatever Shift is (FUN_0058c010 0x58c182; S-52, Vasquez 11-18)
						StrategyModeCommand(7);
					}
					else if (barScreen < host::kIntengScreenCount && strcmp(host::kIntengScreens[barScreen].name, "Strategy Data") == 0 && wParam == kKeyTab && strategyFromPlacement)
					{
						// Tab in Strategy mode entered from Object Placement: "Press Tab for Object Placement" (0x5eddac), the same as Exit (FUN_00524e90 0x524eca)
						ExitTheMode();
					}
					else if (barScreen < host::kIntengScreenCount && strcmp(host::kIntengScreens[barScreen].name, "Object Placement") == 0 && wParam == kKeyTab)
					{
						// Object Placement's Tab: "Enter Strategy Mode" (inteng's help): Strategy mode, which Exit and Tab give back Object Placement
						size_t const strategyScreen = ScreenOfName("Strategy Data");

						strategyFromPlacement = true;
						ShowTheScreen(strategyScreen);
						statusWords = "Strategy Data: Tab or Exit goes back to Object Placement";
					}
					else if (OnTheTrackScreen() && trackEd.state == host::TrackState::EndEdit && wParam == 'V' && !shiftHeld)
					{
						// V in the end edit: Snap To Vertex, live, on the flying marker (T-3b); with the marker not flying inteng does nothing
						if (!TrackSnapLiveStart())
						{
							statusWords = "Snap To Vertex: the end marker is not flying (F flies it)";
						}
					}
					else if (OnTheTrackScreen() && wParam == 'T' && shiftHeld)
					{
						UpdateTrackPositions();   // Shift+T in Track Editing too (FUN_004efd50): the edited track first, then back to Object Placement (TB-T2)
					}
					else if (OnTheTrackScreen() && trackEd.state != host::TrackState::Off && wParam == 'O')
					{
						trackShowStart = !trackShowStart;
						trackDirty = true;
						statusWords = trackShowStart ? "The section's start position is shown" : "The section's start position is hidden";
					}
					else if (OnTheTrackScreen() && trackEd.state == host::TrackState::EndEdit && wParam == 'F' && !shiftHeld)
					{
						if (trackFly)
						{
							trackFly = false;
							flyRelAxes = false;
							flyIncBox = false;
							statusWords = "Fly end marker: off, the marker is where it flew to (Finish End Pos Edit takes it)";
						}
						else if (theCamera)
						{
							double const scale = local_scale > 0.0 ? local_scale : 1.0;

							trackFlyOffset[0] = (int32_t)floor((double)threeCursor[0] * scale + 0.5) - theCamera->x;
							trackFlyOffset[1] = (int32_t)floor((double)threeCursor[1] * scale + 0.5) - theCamera->y;
							trackFlyOffset[2] = (int32_t)floor((double)threeCursor[2] * scale + 0.5) - theCamera->z;
							trackFlyBase[0] = theCamera->turn;
							trackFlyBase[1] = theCamera->look;
							trackFlyBase[2] = theCamera->roll;
							trackEd.markerTurn[0] = trackEd.markerTurn[1] = trackEd.markerTurn[2] = 0.0;
							trackFly = true;
							statusWords = "Fly end marker: on (the marker moves and turns with the camera: the movement and turn keys; F again lets it go; X and B switch Move Rel to Axes and Inc Bounding Box)";
						}
					}
					else if (trackFly && (wParam == 'X' || wParam == 'B') && !shiftHeld)
					{
						FlySwitchKey(wParam == 'X');
					}
					else if (OnTheTrackScreen() && trackEd.state != host::TrackState::Off && wParam == 'P')
					{
						// CAM-4: while the marker flies, the turn so far is kept and the swing about the pivot counts from here (inteng flips DAT_00914afc with it, 0x4dc8bd, so the next frames turn
						// the other way; the place the marker has stays)
						float base[4], turned[4];

						if (trackFly && trackEd.state == host::TrackState::EndEdit && host::TrackEdit_MarkerBase(trackEd, base) &&
							host::TrackPlay_TurnedBy(base, trackEd.markerTurn[0], trackEd.markerTurn[1], trackEd.markerTurn[2], turned))
						{
							int32_t const at[3] = { threeCursor[0], threeCursor[1], threeCursor[2] };

							TrackMarkerSnapPut(at, turned, true);
						}

						trackTurnAboutPivot = !trackTurnAboutPivot;
						trackEd.markerAboutPivot = trackTurnAboutPivot;
						statusWords = trackTurnAboutPivot ? "The marker's turn is about the pivot" : "The marker's turn is about the centre (the object stays at its end place)";
					}
					else if (OnTheTrackScreen() && trackEd.state != host::TrackState::Off && (wParam == kKeyPageDown || wParam == kKeyPageUp))
					{
						TrackEditCommand(wParam == kKeyPageDown ? 0x519 : 0x51a);   // Next / Previous Section: Page Down / Page Up here (inteng's < and > step the section's spin)
					}
					else if (wParam == 'F' && strategyViewBit != 0 && barScreen < host::kIntengScreenCount && strcmp(host::kIntengScreens[barScreen].name, "Strategy Data") == 0)
					{
						// with a flag in view, F does the flag's Add on the picked modules, Shift+F its Remove (FUN_00525700 0x525779: the slot 0xd87a86 is F, 0xd87a5e the Shift-like slot)
						StrategyModeCommand(shiftHeld ? strategyViewAdd + 1 : strategyViewAdd);
					}
					else if (wParam == 'L' && !shiftHeld && host::AvPx_Shown() && ((OnStrategyScreen() && !strategyFlagPage) || host::SkyMapScreen_Is(barScreen)))   // AvPx=0: no lit look (avpx_switch.h)
					{
						// Strategy Data's page 0 (and a kind's view) reads no L (strategy-data.md S-58), so ours is free here: the next of AvPx
						// lighting's three looks (view_toggles.h, AVPX LIGHTING; asked 2026-12-06). Copy Strategy's collector keeps its own L above. Sky Map (2026-12-08) has no L of
						// its own, and its Sky menu carries the same three looks, so L steps through them there too (sky_map_screen.h)
						char const *const said = ViewToggles_UseNow(host::ViewToggle::LightingNext);   // first: the look read below is the new one
						statusWords = SkyMapLitWords(said, ViewToggles_Now().litLook);
					}
					else if (wParam == 'L' && OnAcousticScreen())
					{
						// Acoustic Mode's L (slot 0xd87a8c, FUN_004f57b0 0x4f5a86): every pick let go of, its red cleared
						AcousticLeave();
					}
					else if (wParam == 'G' && barScreen == host::kIntengHub && SmallModuleStep(shiftHeld))
					{
						// the hub's G / Shift+G (slots 0xd87a87 / 0xd87a5e, FUN_004452b0 0x446b11-0x446c38): Find Small Modules' next / previous one (TB-C4)
					}
					else if (wParam == 'R' && barScreen == host::kIntengHub)
					{
						// the hub's R (slot 0xd87a92, with Shift too: the slot is the key's): the first selected object's shape a quarter turn (TB-C5)
						TurnTheSelectedQuarter();
					}
					else if (wParam == 'L' && !shiftHeld)
					{
						// inteng's "L: Deselect all objects"; with Module Overlaps on the hub works every module against every other again (0x446acc -> FUN_00445070, TB-C11)
						host::Selection_Clear();
						statusWords = "Deselected all objects";

						if (barScreen == host::kIntengHub && moduleOverlapsOn)
						{
							ModuleOverlapsAll();
						}
					}
				}
			}

			// No window was open when this key came (an open one took the key above): one is open now, so this key opened it (Object Placement's E opens Sound Edit, FUN_004d9af0 -> 0x4ed060)
			if (message == kMsgKeyDown && ADialogIsOpen() && ((wParam >= 'A' && wParam <= 'Z') || (wParam >= '0' && wParam <= '9')))
			{
				dialogKeySwallowChar = tolower((int)wParam);
			}

			// The camera's keys are held only while no menu is open
			// (in Texture Map the mode's own keys win over the camera's: texture_keys.h)
			if (message == kMsgKeyDown && !typingHere && !AMenuIsOpen() && !(onTextureMap && host::TextureMapKeys_OwnInSubMode((uint8_t)(wParam & 0xFF), textureSubMode)))
			{
				keyDown[wParam & 0xFF] = true;
			}

			// Windows' own system keys go on to it: Alt+F4 closes the window, and Alt+Space opens its menu for the window
			if (message == kMsgSysKeyDown)
			{
				break;
			}
			return 0;
		}
		case kMsgLeftDown:
		{
			// Scroll Lock's pick waiting takes the press before anything else (CAM-8), but an open dialog (below): the dialog is drawn over the view
			if (!ADialogIsOpen() && RotationPickButton(window, lParam, false))
			{
				return 0;
			}

			// every left press on the editor's window, where and when, so that the next can tell whether it is a double click's second (water_gizmo.h: a double
			// click on the water selects it; added 2026-12-05 for the AvP port)
			if (window == hWndMain)
			{
				WaterGizmo_ViewPress(host::TextScale_ToOwn(MsgX(lParam)), host::TextScale_ToOwn(MsgY(lParam)), (uint32_t)EditorWindow_MessageTime());
				SkyMapPressed(host::TextScale_ToOwn(MsgX(lParam)), host::TextScale_ToOwn(MsgY(lParam)), (uint32_t)EditorWindow_MessageTime());
			}

			// THE WATER'S DIP (water_look.h; the owner, 2026-12-01: "any click that falls within water plane deforms it"): a press in the 3D view whose line meets a
			// drawn water surface dips it there. Only watched: the press goes on below exactly as before. Not a press on a panel, a menu, a dialog, the picture grid,
			// the placement picker, Strategy Data's Edit view, or the split screen's views (not the 3D view, or not its camera)
			{
				POINT const pressedAt = InThePanels(window, lParam);

				if (window == hWndMain && !OnAPanel(pressedAt.x, pressedAt.y) && (!ADialogIsOpen() || PressForTheLiveView(window, pressedAt)) && !AMenuIsOpen() && !host::ShapeModeScreen_Is(barScreen) &&
					!popupBar.IsOpen() && !WaterPictureGrid_IsOpen() && !ShapePickerScreen_IsOpen() && strategyViewBox[2] <= 0 && threeMainBox.width <= 0)
				{
					host::WaterLook_Press(host::TextScale_ToOwn(MsgX(lParam)), host::TextScale_ToOwn(MsgY(lParam)));
				}
			}

			// the picker's object following the mouse: a press in the view puts it down where the pointer is (the next frame casts there and keeps it, as the centre ball's
			// release does), before the gizmo or a pick could take the press. A press on a panel (a menu bar, the card) opens nothing: the words say how to finish
			// (PlacementAttachRefuses). Its release is swallowed with every other while it follows (kMsgLeftUp).
			if (attachedNew && snapLive && !ADialogIsOpen())   // an open dialog has the press (below)
			{
				POINT const pressedAt = InThePanels(window, lParam);

				if (window == hWndMain && !OnAPanel(pressedAt.x, pressedAt.y))
				{
					snapPointerX = host::TextScale_ToOwn(MsgX(lParam));
					snapPointerY = host::TextScale_ToOwn(MsgY(lParam));
					surfaceReleaseWaiting = true;
					return 0;
				}

				PlacementAttachRefuses();
				return 0;
			}

			if (textureColourPicking) { POINT const at = InThePanels(window, lParam); TextureColourPickPress(at.x, at.y, true); return 0; }   // Select Colour's grid (Shift+K, FUN_00560620)

			// AN OPEN DIALOG TAKES THE PRESS FIRST (moved here 2026-12-12 by Melanikus): it is drawn over everything but Select Colour's grid (just above), so a
			// press goes to it before anything under it: the water's picture grid, the texture chooser, an animation playing, a help text over the level.
			// Before, a help text under "Save changes?" took the press on No, and the question stayed up
			// inteng's message / confirm / text / list dialogs (dialog_box.h, list_picker.h) take every press; under a form whose view stays live (Water Options), a
			// press in the view outside its window is the selected water surface's handles' (the water's dip took it above), and nothing else's
			// (PressForTheLiveView says why)
			if (ADialogIsOpen())
			{
				POINT const press = InThePanels(window, lParam);

				if (PressForTheLiveView(window, press))
				{
					WaterGizmo_Press(host::TextScale_ToOwn(MsgX(lParam)), host::TextScale_ToOwn(MsgY(lParam)));
					return 0;
				}

				DialogPress(press.x, press.y);
				return 0;
			}

			// Module Linking's Show All is let go by a mouse button (_DAT_00d8806a, 0x4c1aff); the press then goes on as a click (0x4c36a8) (row ML-M-3)
			if (showAllHeld && OnModuleLinkingScreen())
			{
				ShowAllRelease();
			}

			// the water's picture grid takes every press while it is open: a cell picks (water_picture_grid.h)
			if (WaterPictureGrid_IsOpen())
			{
				POINT const chosen = InThePanels(window, lParam);

				WaterPictureGrid_Press(chosen.x, chosen.y);
				return 0;
			}

			// the texture chooser takes a press: the cell under it is the texture
			if (onTextureMap && textureChooserOn)
			{
				POINT const chosen = InThePanels(window, lParam);

				TextureChooserClick(chosen.x, chosen.y);
				return 0;
			}

			// the placement picker takes a press: the tile under it is selected, or placed when it was (shape_picker_screen.h)
			if (ShapePickerScreen_IsOpen() && !host::Dialogs_IsOpen() && promptFor == kPromptNone)
			{
				POINT const pressed = InThePanels(window, lParam);

				ShapePickerScreen_Click(pressed.x, pressed.y);
				return 0;
			}

			// a click ends an animation that is playing, and does nothing else (FUN_00541b70 is called on a press)
			if (onTextureMap && AnimPlayStop())
			{
				return 0;
			}

			// A help text over the level is closed by a press, which does nothing else
			if (textPanelText)
			{
				textPanelText = textPanelNext;
				textPanelNext = nullptr;
				return 0;
			}

			if (promptFor != kPromptNone)
			{
				if (!formRows.empty())
				{
					POINT const press = InThePanels(window, lParam);

					FormClick(hitPrompt, press.x, press.y, kPanelPassLineHeight + 2);
				}

				return 0;
			}

			// A zoom waiting (Insert): the press is its centre, then its zoom in
			if (zoomStage != 0)
			{
				POINT const zoomAt = InThePanels(window, lParam);

				ZoomPress(zoomAt.x, zoomAt.y, false);
				return 0;
			}

			POINT const at = InThePanels(window, lParam);

			// An open pop-up has this press: on one of its items it picks it; anywhere else it closes, and the press does nothing more
			if (popupBar.IsOpen())
			{
				ui::MenuAnswer const popAnswer = popupBar.Press(at.x, at.y);

				// a press on a row that opens a sub-menu picks nothing and the pop-up stays: that row's sub-menu is the one chosen (popupCascadeChosen)
				popupCascadeChosen = popAnswer != ui::MenuAnswer::Picked && popupBar.IsOpen() ? popupBar.LitItem() : -1;

				if (popAnswer == ui::MenuAnswer::Picked)
				{
					PopupPicked(popupBar.Picked());
				}
				else if (popAnswer == ui::MenuAnswer::Refused)
				{
					PopupRowRefused(popupBar.Refused());   // a row that's off: why, and the pop-up stays
				}

				return 0;
			}

			// Two bars: a press on one bar's strip while the other has a menu open closes that one first, then the press is the strip's own; a press anywhere else goes to the bar
			// with a menu open (which closes or picks), else to the first
			ui::MenuBar *bar = &menuBar;

			if (barRowCount > 1)
			{
				// the row whose strip the press is on, if any
				int onRow = -1;

				for (size_t row = 0; row < barRowCount; row++)
				{
					if (ui::BoxHolds(row == 0 ? hitBar : hitLower[row - 1], at.x, at.y))
					{
						onRow = (int)row;
					}
				}

				// a press on a row's strip closes a menu open on any other row first
				if (onRow >= 0)
				{
					for (size_t row = 0; row < barRowCount; row++)
					{
						if ((int)row != onRow && BarRow(row).IsOpen())
						{
							BarRow(row).Handle(ui::KeyEvent(ui::Key::Escape));
						}
					}

					bar = &BarRow((size_t)onRow);
				}
				else
				{
					for (size_t row = 0; row < barRowCount; row++)
					{
						if (BarRow(row).IsOpen())
						{
							bar = &BarRow(row);
							break;
						}
					}
				}
			}

			ui::MenuAnswer const answer = barVisible || bar->IsOpen() ? bar->Press(at.x, at.y) : ui::MenuAnswer::Nothing;
			AfterMenu(answer, *bar);

			// A press on a button (A8) does what its menu item does; on one that's off it says so
			if (answer == ui::MenuAnswer::Nothing)
			{
				int const tool = host::ToolButtons_At(toolBoxes, toolPlaced, at.x, at.y);
				int const panel = tool >= 0 ? -1 : host::ToolButtons_At(panelBoxes, panelPlaced, at.x, at.y);

				if (tool >= 0 || panel >= 0)
				{
					host::ToolButton const &pressed = tool >= 0 ? toolButtons[tool] : panelButtons[panel];

					fieldsHaveKeys = false;

					if (pressed.off)
					{
						statusWords = "That button is off at the moment (its menu item is off, or nothing is selected)";
					}
					else
					{
						RunAction(pressed.action);
					}

					return 0;
				}
			}

			// THE VIDEO SCREEN (video_mode_screen.h): a press on one of its controls presses it; any other press outside the panels does nothing (the screen shows no level
			// to pick from)
			if (answer == ui::MenuAnswer::Nothing && host::VideoModeScreen_Is(barScreen) && !OnAPanel(at.x, at.y))
			{
				host::VideoModeScreen_Press(at.x, at.y);
				return 0;
			}

			// THE SHAPE MODE SCREEN (shape_mode.h): the level is hidden, so a press outside the panels reaches nothing of it: no pick (the module lying behind the shape was picked before this),
			// no drag, no gizmo. The right button's drag, which swings the camera round the shape, is its own (kMsgMouseMove) and is not touched
			if (answer == ui::MenuAnswer::Nothing && host::ShapeModeScreen_Is(barScreen) && !OnAPanel(at.x, at.y))
			{
				host::ShapeMode_EditPress(host::TextScale_ToOwn(MsgX(lParam)), host::TextScale_ToOwn(MsgY(lParam)));   // the piece gizmo: a handle of it, or a pick of a piece (shape_mode.h)
				return 0;
			}

			// A press the menu bar took nothing from goes to the panels first (L-1: they are over the level): on a row of the object list it
			// selects that row's object, even when the row was chosen already, as the selection may be something else by now (Added
			// 2026-11-14 by Melanikus (Dietrich), F3); on any other panel's gray it does nothing. Only a press outside every panel reaches the
			// level, where it is a pick, in the view's own pixels (Added 2026-11-14 by Melanikus (Frost)).
			if (answer == ui::MenuAnswer::Nothing)
			{
				bool onRow = false;

				// A press anywhere takes the keyboard out of the field panel; one on a field of it puts it back in, on that field (S3d)
				fieldsHaveKeys = false;

				if (listOpenedAt && objectList.Press(at.x, at.y, &onRow))
				{
					if (onRow)
					{
						SelectTheChosenObject();
					}
				}
				else if (fieldsOpenedAt && fieldHost.Showing() && ui::BoxHolds(hitFields, at.x, at.y))
				{
					int32_t const field = fieldHost.FieldAt(at.x, at.y);

					if (field >= 0)
					{
						int32_t const before = fieldHost.FocusedField();

						fieldsHaveKeys = true;
						ThePanelAnswered(fieldHost.ClickField((size_t)field), before);
					}
				}
				else if (!OnAPanel(at.x, at.y) && ThreeViewsOn() && threeViewsFitted && threeBox.width >= 64 && threeBox.height >= 48
					&& ui::BoxHolds(threeBox, at.x, at.y)
					&& host::ThreeView_Click(threeViews, (at.x - threeBox.x) * 640 / threeBox.width, (at.y - threeBox.y) * 480 / threeBox.height, threeCursor))
				{
					// A click in one of the three views sets the shared 3D cursor, and is no pick
					_snprintf_s(threeWords, sizeof(threeWords), _TRUNCATE, "Cursor: x %d, y %d, z %d", (int)threeCursor[0], (int)threeCursor[1], (int)threeCursor[2]);
					statusWords = threeWords;

					// Edit Extents (FUN_00585750): the press sizes a new box, sets the aim point (Centre Edit) or takes a face of the current box (waypoint_mode.h BeginDrag); a press near no face
					// takes nothing (inteng picks a waypoint only in the 3D quarter: WaypointBoxClick)
					if (WaypointViewsOn())
					{
						int32_t const sx = (at.x - threeBox.x) * 640 / threeBox.width;
						int32_t const sy = (at.y - threeBox.y) * 480 / threeBox.height;
						int const mask = sy < 240 ? (sx < 320 ? 3 : 6) : (sx < 320 ? 5 : 0);   // top x and y, side z and y, front x and z; the 3D quarter picks nothing
						int32_t file[3];

						host::WaypointView_FileUnits(threeCursor, local_scale, file);

						// a press within 3 pixels of a face of the current waypoint's box takes that face (the drag is MOUSEMOVE's, the release writes it: FUN_00585750); else it picks
						int32_t const pixelFile = threeViews.top.scaleX > 0 ? (int32_t)(threeViews.top.scaleX / (local_scale > 0.0 ? local_scale : 1.0)) : 1;

						if (mask != 0 && waypointMode.BeginDrag(file, mask, pixelFile > 0 ? pixelFile : 1))
						{
							waypointDragMask = mask;
							snprintf(threeWords, sizeof(threeWords), "Dragging a face of waypoint %d: let go to keep it", (int)waypointMode.CurrentWaypoint());
							statusWords = threeWords;
						}
					}
				}
				else if (!OnAPanel(at.x, at.y) && threeMainBox.width > 0 && ui::BoxHolds(threeBox, at.x, at.y) && !ui::BoxHolds(threeMainBox, at.x, at.y))
				{
					// The middle lines of the three views belong to none of them: no pick (inteng's handler sets nothing there either)
				}
				else if (!OnAPanel(at.x, at.y) && window == hWndMain && onTextureMap && textureWindowOn)
				{
					// the texture window has the press: a node near it is taken, and nothing else is picked
					TextureWindowPress(at.x, at.y, textureWinFrameW, textureWinFrameH);
				}
				else if (!OnAPanel(at.x, at.y) && window == hWndMain && onTextureMap && (textureSelectMode == 2 || textureSelectMode == 3) && !texturePlaneMode && !textureInvertPending)
				{
					// Rect (In or On) / Rect (In): the press is the rectangle's first corner (FUN_005590c0); the release picks
					textureRectActive = true;
					textureRectShift = ShiftDown() || (wParam & kHeldShift) != 0;
					textureRectX0 = textureRectX1 = host::TextScale_ToOwn(MsgX(lParam));   // the editor's own pixels (text_scale.h)
					textureRectY0 = textureRectY1 = host::TextScale_ToOwn(MsgY(lParam));
				}
				else if (!OnAPanel(at.x, at.y) && window == hWndMain && host::SkyMapScreen_Is(barScreen) && SkyMapHandlePress(window, lParam)) {}   // Sky Map: a grip of the selected orbit, or a planet or a moon, took it: a drag, no pick (star_proof_view.h)
				else if (!OnAPanel(at.x, at.y) && window == hWndMain && WaterGizmo_Press(host::TextScale_ToOwn(MsgX(lParam)), host::TextScale_ToOwn(MsgY(lParam)))) {}   // a water surface's handle or cross took it: no pick (water_gizmo.h)
				else if (!OnAPanel(at.x, at.y) && window == hWndMain && WaterfallGizmo_Press(host::TextScale_ToOwn(MsgX(lParam)), host::TextScale_ToOwn(MsgY(lParam)))) {}   // a waterfall's handle or cross took it: no pick (waterfall_gizmo.h)
				else if (!OnAPanel(at.x, at.y) && window == hWndMain && WaypointGizmo_Press(host::TextScale_ToOwn(MsgX(lParam)), host::TextScale_ToOwn(MsgY(lParam)))) {}   // a waypoint-box handle took it: no pick (waypoint_gizmo.h)
				else if (!OnAPanel(at.x, at.y) && window == hWndMain && GizmoScreen_CentreAt(host::TextScale_ToOwn(MsgX(lParam)), host::TextScale_ToOwn(MsgY(lParam))) &&
					SurfaceLiveStart(host::TextScale_ToOwn(MsgX(lParam)), host::TextScale_ToOwn(MsgY(lParam)))) {}   // P3: the gizmo's centre ball: placement mode (no pick)
				else if (!OnAPanel(at.x, at.y) && window == hWndMain && GizmoScreen_Press(host::TextScale_ToOwn(MsgX(lParam)), host::TextScale_ToOwn(MsgY(lParam)))) {}   // a gizmo handle took it: no pick
				else if (!OnAPanel(at.x, at.y) && window == hWndMain && WaterGizmo_PressOutline(host::TextScale_ToOwn(MsgX(lParam)), host::TextScale_ToOwn(MsgY(lParam)))) {}   // a water surface's outline: after every gizmo, so a selected thing's handle wins (water_gizmo.h)
				else if (!OnAPanel(at.x, at.y) && window == hWndMain && WaterfallGizmo_PressOutline(host::TextScale_ToOwn(MsgX(lParam)), host::TextScale_ToOwn(MsgY(lParam)))) {}   // a waterfall's outline: after every gizmo (waterfall_gizmo.h)
				else if (!OnAPanel(at.x, at.y) && window == hWndMain)
				{
					pickAsked = true;
					pickShift = ShiftDown() || (wParam & kHeldShift) != 0;
					pickCtrl = KeyHeldNow(kKeyCtrl) || (wParam & kHeldCtrl) != 0;
					pickDelete = KeyHeldNow(kKeyDelete);   // Module Linking: Delete + click takes a module off the picks (slot 0x55 = VK 0x2e, FUN_004c3880)
					pickWithS = keyDown['S'] && barScreen < host::kIntengScreenCount && strcmp(host::kIntengScreens[barScreen].name, "Strategy Data") == 0 && strategyFlagPage && !pickShift;   // S + click is the flag page's (FUN_00525700 0x525db2 / 0x525dbf), but Shift is tested first (0x525cba-0x525cc1: Shift down skips the S read): Shift + S + click is Shift + click (0x525cc7, out of the list, red off 0x525da8; S-69); page 0 takes it as a plain click (S-58)
					pickX = host::TextScale_ToOwn(MsgX(lParam));   // the editor's own pixels, as the view's size the pick is made against (text_scale.h)
					pickY = host::TextScale_ToOwn(MsgY(lParam));
					pickInBox = threeMainBox.width > 0 && ui::BoxHolds(threeMainBox, at.x, at.y);

					// With the three views shown, the 3D view is the bottom right quarter: a pick there is from the quarter's own pixels
					if (pickInBox)
					{
						pickX = at.x - threeMainBox.x;
						pickY = at.y - threeMainBox.y;
					}

					// and whether this press is a double click's second: on Object Placement a double click on the water selects it (water_gizmo.h; added
					// 2026-12-05 for the AvP port)
					WaterGizmo_PickPressed();
				}
			}
			return 0;
		}
		case kMsgLeftUp:
		{
			host::WaterLook_Release();   // the water's drag ends (water_look.h: only watched; the release goes on below as before)

			// Scroll Lock's pick waiting: the release is the wait's own (its press was), and a miss now waits for a new press (0x472119)
			if (rotationPickWaiting)
			{
				rotationPickButtonHeld = false;
				return 0;
			}

			// P3: the centre ball let go: the next frame casts at this pointer and keeps (SnapLiveFrame)
			// (the picker's object following the mouse is put down by a press, below: no release is any part of it, the one of the press on the picker's tile neither)
			if (attachedNew && snapLive) { return 0; }

			if (snapLive && snapForSurface && window == hWndMain) { snapPointerX = host::TextScale_ToOwn(MsgX(lParam)); snapPointerY = host::TextScale_ToOwn(MsgY(lParam)); surfaceReleaseWaiting = true; return 0; }

			if (ShapePickerScreen_Release()) { return 0; }   // the placement picker's scroll thumb let go (shape_picker_screen.h)
			host::GroundInset_LookRelease();   // a press in Sky Map's ground inset let go (ground_proof_view.h)
			if (SkyMapHandleRelease()) { return 0; }   // Sky Map's handle drag let go: kept (star_proof_view.h)
			if (WaterPictureGrid_Release()) { return 0; }   // the picture grid's scroll thumb let go (water_picture_grid.h)
			if (WaterGizmo_Release()) { return 0; }   // a water surface's drag let go: written (water_gizmo.h)
			if (WaterfallGizmo_Release()) { return 0; }   // a waterfall's drag let go: written (waterfall_gizmo.h)
			if (WaypointGizmo_Release()) { return 0; }   // a waypoint-box drag let go: written (waypoint_gizmo.h)
			if (host::ShapeModeScreen_Is(barScreen) && host::ShapeMode_EditRelease()) { return 0; }   // the piece gizmo's drag let go (shape_mode.h)
			if (GizmoScreen_Release()) { return 0; }   // a gizmo drag let go: written (gizmo_screen.h)
			if (OnWaypointScreen() && WaypointMouse_Release(host::TextScale_ToOwn(MsgX(lParam)), host::TextScale_ToOwn(MsgY(lParam)))) { return 0; }   // a waypoint box dragged onto another: linked (waypoint_mouse.h)

			if (textureWinDrag)
			{
				POINT const dropped = InThePanels(window, lParam);

				TextureWindowDragTo(dropped.x, dropped.y, textureWinFrameW, textureWinFrameH);
				textureWinDrag = false;
				TextureWindowApply();
			}

			if (textureRectActive)
			{
				// the other corner: the drag is let go and the frame selects with it
				textureRectActive = false;
				textureRectX1 = host::TextScale_ToOwn(MsgX(lParam));
				textureRectY1 = host::TextScale_ToOwn(MsgY(lParam));
				textureRectAsked = true;
			}

			// The button let go: a press on a menu's title, a drag and a release on an item picks it, as Windows' own menus do
			// (MenuBar::Release). (Added 2026-11-14 by Melanikus (Dietrich), F3.)
			POINT const at = InThePanels(window, lParam);

			AfterMenu(menuBar.Release(at.x, at.y), menuBar);

			for (size_t row = 1; row < barRowCount; row++)
			{
				AfterMenu(lowerBar[row - 1].Release(at.x, at.y), lowerBar[row - 1]);
			}

			// A face of a waypoint's box that is being dragged is let go of: each axis put in order, written (Waypoint mode, FUN_00585750)
			if (waypointMode.Dragging())
			{
				host::WaypointContext context;

				context.open = LevelObjects_OpenForEdit();
				context.pickedModule = -1;

				host::WaypointOutcome const done = waypointMode.EndDrag(context);

				waypointDragMask = 0;

				if (done.levelChanged)
				{
					LoadTheObjectListAgain();
				}

				if (!done.say.empty())
				{
					snprintf(threeWords, sizeof(threeWords), "%s", done.say.c_str());
					statusWords = threeWords;
				}
			}

			return 0;
		}
		case kMsgKeyUp:
			keyDown[wParam & 0xFF] = false;


			if (wParam == 'S')
			{
				textureSHeld = false;
			}
			return 0;
		case kMsgSysKeyUp:
			// A key let go of while Alt is down comes as kMsgSysKeyUp, not kMsgKeyUp: without this it stayed held in the table (Ctrl let go under Alt, then a plain B ran
			// Ctrl+B, the Headlight: ML-M-76 of module-linking-map-dietrich.md). inteng reads its key table from the keys' real state, so a key let go is up. The message
			// still goes on to DefWindowProc, as before. (Added 2026-11-17 by Melanikus (Dietrich).)
			keyDown[wParam & 0xFF] = false;

			if (wParam == 'S')
			{
				textureSHeld = false;
			}
			break;
		case kMsgActivateApp:
			host::ModuleLinkAvp_AppActive(wParam != 0);   // Link with AVP (0x58ba6f-0x58bc26, module_link_avp.h)
			return 0;
		case kMsgFocusLost:
			// A -keys run: the script holds the keys, never the keyboard, so another window taking the keyboard lets go of none of them, and Sky Map's clock goes on. (Two
			// editors on one screen took the keyboard from each other mid-script: the keys held let go, and the rest of a held move moved nothing.) Said with the frame
			if (keyScriptGiven)
			{
				printf("AVP_OpenInteng: keys: frame %ld: the window lost the keyboard; the script's keys are kept\n", keyFrameNow);
				fflush(stdout);
				return 0;
			}

			// A key let go of while another window has the keyboard never reaches this one, so every key counts as up
			memset(keyDown, 0, sizeof(keyDown));

			// and Sky Map's clock, played, stops (star_proof_view.h; 2026-12-08)
			{
				std::string const stopped = host::StarProof_StopOffTheWindow();

				if (!stopped.empty())
				{
					LogString(stopped);
				}
			}

			rightButtonDown = false;
			return 0;
		case kMsgMiddleDown:
			// Scroll Lock's pick waiting: the middle button picks too (bit 4 is not the cancel's bit 2); not under an open dialog, which is drawn over the view
			if (!ADialogIsOpen() && RotationPickButton(window, lParam, false))
			{
				return 0;
			}

			break;
		case kMsgMiddleUp:
			if (rotationPickWaiting)
			{
				rotationPickButtonHeld = false;
				return 0;
			}

			break;
		case kMsgRightDown:
			// Scroll Lock's pick waiting takes the press before anything else but an open dialog (below): the right button gives up (CAM-8)
			if (!ADialogIsOpen() && RotationPickButton(window, lParam, true))
			{
				return 0;
			}

			// the picker's object following the mouse: the right button gives it up, the level as it was (SnapLiveEnd), and does nothing else
			if (attachedNew && snapLive && !ADialogIsOpen()) { SnapLiveEnd(false); return 0; }   // an open dialog has the press (below)

			if (textureColourPicking) { POINT const at = InThePanels(window, lParam); TextureColourPickPress(at.x, at.y, false); return 0; }   // Select Colour's grid: not a colour

			// (moved here 2026-12-12 by Melanikus: before AutoLink's cancel, the texture windows and Show All, which are drawn under the dialog)
			// an open dialog takes the right press too: a list's right-click handler (the sound chooser's listen), else nothing
			if (ADialogIsOpen())
			{
				POINT const press = InThePanels(window, lParam);

				host::Dialogs_RightPress(press.x, press.y);
				return 0;
			}

			// while AutoLink runs, a right press cancels it (inteng: DAT_00d8806a & 2 at the top of each record, 0x4c899c; AD-4) and does nothing else: no pop-up
			if (AutoLinkShow_On())
			{
				AutoLinkShow_RightPress();
				return 0;
			}

			// the texture windows take a right press on them: the right drag turns or scales the nodes (FUN_005557a0, texture_map_screen.cpp)
			if (onTextureMap && textureWindowOn && window == hWndMain) { POINT const pressed = InThePanels(window, lParam); if (TextureWindowRightPress(pressed.x, pressed.y, textureWinFrameW, textureWinFrameH)) { rightButtonDown = false; return 0; } }

			// Module Linking's Show All is let go by a mouse button, the right one too (row ML-M-3)
			if (showAllHeld && OnModuleLinkingScreen())
			{
				ShowAllRelease();
			}

			// A zoom waiting: any button chooses the centre, the right one then zooms out. Its loop is modal (FUN_00471cb0 reads only the mouse and Escape, and clears the mouse word at its end,
			// 0x471e48 / 0x4720ad), so no end test of a loop under it sees the press: not the volume editor's, not an Edit view's (the volume editor runs from a kind's view), not a pick's or a collector's
			if (zoomStage != 0)
			{
				POINT const zoomAt = InThePanels(window, lParam);

				ZoomPress(zoomAt.x, zoomAt.y, true);
				return 0;
			}

			if (volume.on)
			{
				VolumeEnd();   // the right button ends the volume editor (_DAT_00d8806a & 2)
				return 0;
			}

			// Edit Extents' Shift + right drag in one of the three views moves them all (FUN_00585750 0x585bc4-0x5861c8; inteng reads no menu while Shift is down, so no pop-up)
			if (WaypointViewsOn() && (ShiftDown() || (wParam & kHeldShift) != 0) && threeBox.width >= 64 && threeBox.height >= 48)
			{
				POINT const press = InThePanels(window, lParam);

				if (ui::BoxHolds(threeBox, press.x, press.y))
				{
					int32_t const sx = (press.x - threeBox.x) * 640 / threeBox.width;
					int32_t const sy = (press.y - threeBox.y) * 480 / threeBox.height;

					waypointPanning = true;
					waypointPanPane = sx / 320 + (sy / 240) * 2;   // DAT_0091bf18
					waypointPanAt[0] = sx;
					waypointPanAt[1] = sy;
					return 0;
				}
			}

			// an Edit view ends with the RIGHT button too (_DAT_00d8806a & 2, e.g. FUN_0052cbb0 0x52ce16; S-KC-3): it opens no pop-up
			if (strategyEditFan && OnStrategyScreen() && !ADialogIsOpen())
			{
				if (requestPageOn)
				{
					RequestPageEnd(false);   // E's page: the right button ends it (every page clears the mouse word at its end), the view goes on
				}
				else if (copyCollecting)
				{
					CopyCollectEnd();   // the Lift's positions collector (FUN_00526bf0): the right button ends it, the view goes on
				}
				else if (!strategyPickField.empty())
				{
					StrategyPickEnd();   // the pick ends on the right button (FUN_00527540 0x52764e), the view goes on
				}
				else if ((strategyEditKind == 72 || strategyEditKind == 80 || strategyEditKind == 76) && trackPage >= 0)
				{
					TrackPageBack();   // a point page (a Hierarchy Object's flag page, 0x533f66): back to the main page (0x534d29), the view goes on
				}
				else
				{
					StrategyViewEnd();
				}

				return 0;
			}

			if (stabilityActive && OnStrategyScreen())
			{
				StabilityEnd();   // the right button ends it too (_DAT_00d8806a & 2)
				return 0;
			}

			if (copyCollecting && OnStrategyScreen())
			{
				CopyCollectEnd();   // the right button ends the collector too (_DAT_00d8806a & 2)
				return 0;
			}

			// With a pop-up open, a right press elsewhere closes it (a press on one of its items picks it)
			if (popupBar.IsOpen())
			{
				POINT const at = InThePanels(window, lParam);

				ui::MenuAnswer const popAnswer = popupBar.Press(at.x, at.y);

				if (popAnswer == ui::MenuAnswer::Picked)
				{
					PopupPicked(popupBar.Picked());
				}
				else if (popAnswer == ui::MenuAnswer::Refused)
				{
					PopupRowRefused(popupBar.Refused());   // a row that's off: why, and the pop-up stays
				}

				return 0;
			}

			rightButtonDown = true;
			rightDragged = false;
			rightPressedAt = InThePanels(window, lParam);
			rightRawX = MsgX(lParam);
			rightRawY = MsgY(lParam);
			lastMouseX = MsgX(lParam);
			lastMouseY = MsgY(lParam);
			return 0;
		case kMsgRightUp:
			if (textureWinRightDrag) { POINT const let = InThePanels(window, lParam); TextureWindowRightDragTo(let.x, let.y, textureWinFrameW, textureWinFrameH, (wParam & kHeldCtrl) != 0); TextureWindowRightRelease(textureWinFrameW, textureWinFrameH); return 0; }   // the texture windows' right drag ends

			// Edit Extents' Shift + right drag ends with the button (DAT_0091bf08 = 0, 0x585be1)
			if (waypointPanning)
			{
				waypointPanning = false;
				return 0;
			}

			// Move rel. to poly waiting for its click: the right button gives it up (inteng, FUN_00564b60)
			if (rightButtonDown && !rightDragged && moveRelWaiting && host::ClickMode_Waiting())
			{
				host::ClickMode_Cancel();
				moveRelWaiting = false;
				statusWords = "Move rel. to poly: given up";
				rightButtonDown = false;
				return 0;
			}

			// Q waiting for the generator's parent: a RIGHT press ends it with the parent as it was (OP-90, FUN_004e7100 0x4e7177 / 0x4e7184)
			if (rightButtonDown && !rightDragged && parentWaiting && host::ClickMode_Waiting())
			{
				host::ClickMode_Cancel();
				parentWaiting = false;
				statusWords = "Click on parent for generator: given up, the parent is as it was";
				rightButtonDown = false;
				return 0;
			}

			// a right click that didn't drag on Sky Map's orbits is the star system's: Add, Edit, Remove (star_edit.h)
			if (rightButtonDown && !rightDragged && window == hWndMain && host::SkyMapScreen_Is(barScreen) && host::StarProof_OrbitsShown() && !menuBar.IsOpen() &&
				!ALowerMenuIsOpen() && !ADialogIsOpen())
			{
				rightButtonDown = false;
				SkyMapRightClick(window, lParam);
				return 0;
			}

			// SET PARENT (AvPx)'s Pick waiting for its click: the right button gives it up, nothing changed
			if (rightButtonDown && !rightDragged && setParentPicking)
			{
				setParentPicking = false;
				statusWords = "Set Parent (AvPx): Pick given up, nothing changed";
				rightButtonDown = false;
				return 0;
			}

			// A right click that didn't drag, on a screen with a second menu table, opens it at the pointer (inteng's pop-up)
			if (rightButtonDown && !rightDragged && !menuBar.IsOpen() && !ALowerMenuIsOpen() && promptFor == kPromptNone && !textPanelText
				&& MakeTheScreensPopup() && popupBar.Load(popupRoom.menus, popupRoom.menuCount))
			{
				popupAt = rightPressedAt;
				popupCascadeChosen = -1;   // a new pop-up: no sub-menu chosen yet
				popupBar.Handle(ui::KeyEvent(ui::Key::Menu));
				memset(keyDown, 0, sizeof(keyDown));
			}

			rightButtonDown = false;
			return 0;
		case kMsgWheel:
			if (ADialogIsOpen() && host::Dialogs_Wheel((int32_t)MsgWheelTurn(wParam)))   // an open combo list scrolls (dialog_box.h); the editor had no use for the wheel before
			{
				return 0;
			}

			if (ShapePickerScreen_IsOpen() && !ADialogIsOpen())
			{
				ShapePickerScreen_Wheel((int)MsgWheelTurn(wParam));   // the placement picker's rows (shape_picker_screen.h)
				return 0;
			}

			if (WaterPictureGrid_IsOpen() && !ADialogIsOpen())
			{
				WaterPictureGrid_Wheel((int32_t)MsgWheelTurn(wParam));   // the picture grid's rows (water_picture_grid.h)
				return 0;
			}

			break;
		case kMsgMouseMove:
			// Scroll Lock's pick waiting with the left or middle button still held: a press that hit nothing picks again where the pointer is now (FUN_004720c0 0x472166 jumps back with the button
			// bits kept, and the pointer is read again each time round, so dragging onto an object picks it); nothing else follows the pointer meanwhile
			if (rotationPickWaiting)
			{
				if ((wParam & (kHeldLeft | kHeldMiddle)) && !(wParam & kHeldRight) && !KeyHeldNow(kKeyEscape) && !ADialogIsOpen())   // a button held on an open dialog picks nothing
				{
					RotationPickPress(window, lParam);
				}

				return 0;
			}

			if (ShapePickerScreen_IsOpen()) { POINT const at = InThePanels(window, lParam); ShapePickerScreen_Hover(at.x, at.y); }   // the placement picker's tile under the pointer says what it is (typed placement)
			if ((wParam & kHeldLeft) && ShapePickerScreen_IsOpen() && ShapePickerScreen_Drag(InThePanels(window, lParam).y)) { return 0; }   // the placement picker's scroll thumb held: the rows follow it
			if (!(wParam & kHeldLeft)) { ShapePickerScreen_Release(); }   // the left button is up: a thumb still held (let go outside the window) is let go (Frost's SHOULD 1)
			if ((wParam & kHeldLeft) && WaterPictureGrid_IsOpen() && WaterPictureGrid_Drag(InThePanels(window, lParam).y)) { return 0; }   // the picture grid's thumb held: the rows follow it
			if (!(wParam & kHeldLeft)) { WaterPictureGrid_Release(); }   // and the picture grid's, let go outside the window
			if (!(wParam & kHeldLeft)) { WaterGizmo_ButtonUp(); }   // and a water surface's drag let go outside the window ends there (water_gizmo.h; Vasquez's SHOULD 1)
			if (!(wParam & kHeldLeft)) { WaterfallGizmo_ButtonUp(); }   // and a waterfall's (waterfall_gizmo.h)
			if (!(wParam & kHeldLeft)) { host::WaterLook_Release(); }   // and the water's drag let go outside the window (water_look.h)
			if (!(wParam & kHeldLeft)) { SkyMapHandleRelease(); }   // and Sky Map's handle drag, let go outside the window: kept as a release keeps it (star_proof_view.h)
			if (!(wParam & kHeldLeft)) { host::GroundInset_LookRelease(); }   // and a press in the ground inset's box (ground_proof_view.h)
			if ((wParam & kHeldLeft) && host::GroundInset_LookHeld() && host::SkyMapScreen_Is(barScreen))
			{
				int32_t x = 0, y = 0, viewWidth = 0, viewHeight = 0;

				SkyMapViewPoint(window, lParam, &x, &y, &viewWidth, &viewHeight);
				std::string const words = host::GroundInset_LookPointer(x, y, viewWidth, viewHeight);   // the inset's view turned by the drag (ground_proof_view.h)

				if (!words.empty())
				{
					statusWords = words.c_str();   // a copy (status_words.h)
				}

				return 0;
			}
			if ((wParam & kHeldLeft) && host::StarProof_HandleDragging())
			{
				int32_t x = 0, y = 0, viewWidth = 0, viewHeight = 0;

				SkyMapViewPoint(window, lParam, &x, &y, &viewWidth, &viewHeight);
				std::string words;

				host::StarProof_HandlePointer(x, y, &words);   // Sky Map's handle drag has the pointer (star_proof_view.h)
				statusWords = words.c_str();   // a copy (status_words.h): the number as the drag makes it
				return 0;
			}

			// Sky Map with no button held: the handle under the pointer is drawn lit (star_proof_view.h StarProof_HandleHover; added 2026-12-14)
			if (window == hWndMain && !(wParam & (kHeldLeft | kHeldRight | kHeldMiddle)) && host::SkyMapScreen_Is(barScreen))
			{
				int32_t x = 0, y = 0, viewWidth = 0, viewHeight = 0;
				POINT const at = InThePanels(window, lParam);

				SkyMapViewPoint(window, lParam, &x, &y, &viewWidth, &viewHeight);
				host::StarProof_HandleHover((OnAPanel(at.x, at.y) || host::GroundInset_Holds(x, y)) ? -1 : x, y, viewWidth, viewHeight);
			}

			if (window == hWndMain && WaterGizmo_Pointer(host::TextScale_ToOwn(MsgX(lParam)), host::TextScale_ToOwn(MsgY(lParam)), (wParam & kHeldShift) != 0 || ShiftDown())) { return 0; }   // a water surface's drag has the pointer
			if (window == hWndMain && WaterfallGizmo_Pointer(host::TextScale_ToOwn(MsgX(lParam)), host::TextScale_ToOwn(MsgY(lParam)), (wParam & kHeldShift) != 0 || ShiftDown())) { return 0; }   // a waterfall's drag has the pointer (waterfall_gizmo.h)
			if (window == hWndMain && WaypointGizmo_Pointer(host::TextScale_ToOwn(MsgX(lParam)), host::TextScale_ToOwn(MsgY(lParam)), (wParam & kHeldShift) != 0 || ShiftDown())) { return 0; }   // a waypoint-box drag has the pointer
			if (window == hWndMain && host::ShapeModeScreen_Is(barScreen) && host::ShapeMode_EditPointer(host::TextScale_ToOwn(MsgX(lParam)), host::TextScale_ToOwn(MsgY(lParam)), (wParam & kHeldShift) != 0 || ShiftDown())) { return 0; }   // the piece gizmo's drag has the pointer (shape_mode.h)
			if (window == hWndMain && GizmoScreen_Pointer(host::TextScale_ToOwn(MsgX(lParam)), host::TextScale_ToOwn(MsgY(lParam)), (wParam & kHeldShift) != 0 || ShiftDown())) { return 0; }   // a gizmo drag has the pointer
			if (window == hWndMain && (wParam & kHeldLeft)) { host::WaterLook_Pointer(host::TextScale_ToOwn(MsgX(lParam)), host::TextScale_ToOwn(MsgY(lParam))); }   // no gizmo's drag: the water's drag follows the pointer (water_look.h: only watched)

			if (WaterPictureGrid_IsOpen())
			{
				POINT const over = InThePanels(window, lParam);

				WaterPictureGrid_Pointer(over.x, over.y);
			}

			if (snapLive && window == hWndMain)
			{
				snapPointerX = host::TextScale_ToOwn(MsgX(lParam));   // the editor's own pixels (text_scale.h)
				snapPointerY = host::TextScale_ToOwn(MsgY(lParam));
			}

			if (OnAcousticScreen() && window == hWndMain)
			{
				acousticPointerX = host::TextScale_ToOwn(MsgX(lParam));
				acousticPointerY = host::TextScale_ToOwn(MsgY(lParam));
			}
			if (OnWaypointScreen() && window == hWndMain) WaypointNames_Pointer(host::TextScale_ToOwn(MsgX(lParam)), host::TextScale_ToOwn(MsgY(lParam)));   // the names under the mouse (Vasquez 11-20)

			if (onTextureMap && textureFlagList && window == hWndMain)
			{
				textureHoverX = host::TextScale_ToOwn(MsgX(lParam));
				textureHoverY = host::TextScale_ToOwn(MsgY(lParam));
				textureHoverSet = true;
			}

			if (zoomStage == 2)
			{
				POINT const zoomAt = InThePanels(window, lParam);

				ZoomMove(zoomAt.x, zoomAt.y);
			}

			if (onTextureMap && textureWindowOn) { POINT const over = InThePanels(window, lParam); TextureWindowMouseAt(over.x, over.y); }   // the scale keys zoom about the mouse (FUN_0055d350)
			if (textureWinRightDrag) { POINT const turned = InThePanels(window, lParam); TextureWindowRightDragTo(turned.x, turned.y, textureWinFrameW, textureWinFrameH, (wParam & kHeldCtrl) != 0); }   // the texture windows' right drag

			if (textureWinDrag)
			{
				POINT const dragged = InThePanels(window, lParam);

				TextureWindowDragTo(dragged.x, dragged.y, textureWinFrameW, textureWinFrameH);
			}

			// Edit Extents' Shift + right drag (FUN_00585750 0x585bed-0x5862cc): the mouse's move since the last one, times the scale, moves the views' centre on the pane's axes (the picture follows the mouse)
			if (waypointPanning && threeBox.width >= 64 && threeBox.height >= 48)
			{
				POINT const where = InThePanels(window, lParam);
				int32_t const sx = (where.x - threeBox.x) * 640 / threeBox.width;
				int32_t const sy = (where.y - threeBox.y) * 480 / threeBox.height;
				int64_t const s = waypointMode.ViewScale() / 100 > 0 ? waypointMode.ViewScale() / 100 : 1;

				if (waypointPanPane == 0)
				{
					waypointViewCentre[0] += (int64_t)(waypointPanAt[0] - sx) * s;
					waypointViewCentre[1] += (int64_t)(waypointPanAt[1] - sy) * s;
				}
				else if (waypointPanPane == 1)
				{
					waypointViewCentre[2] += (int64_t)(sx - waypointPanAt[0]) * s;
					waypointViewCentre[1] += (int64_t)(waypointPanAt[1] - sy) * s;
				}
				else if (waypointPanPane == 2)
				{
					waypointViewCentre[0] += (int64_t)(waypointPanAt[0] - sx) * s;
					waypointViewCentre[2] += (int64_t)(sy - waypointPanAt[1]) * s;
				}

				waypointPanAt[0] = sx;
				waypointPanAt[1] = sy;
			}

			// A face of a waypoint's box taken by a press follows the mouse in its quarter of the three views (the box is drawn from the list as it is now)
			if (waypointMode.Dragging() && threeBox.width >= 64 && threeBox.height >= 48)
			{
				POINT const where = InThePanels(window, lParam);
				int32_t const sx = (where.x - threeBox.x) * 640 / threeBox.width;
				int32_t const sy = (where.y - threeBox.y) * 480 / threeBox.height;
				int const mask = sy < 240 ? (sx < 320 ? 3 : 6) : (sx < 320 ? 5 : 0);
				int32_t scratch[3] = { threeCursor[0], threeCursor[1], threeCursor[2] };

				if (mask == waypointDragMask && host::ThreeView_Click(threeViews, sx, sy, scratch))
				{
					int32_t file[3];

					host::WaypointView_FileUnits(scratch, local_scale, file);
					if (ShiftDown() || (wParam & kHeldShift) != 0)
					{
						waypointMode.DragToSnapped(file);   // Shift: onto the nearest side of the other waypoints and of the modules (FUN_00588ac0)
					}
					else
					{
						waypointMode.DragTo(file);
					}
				}
			}

			if (rightButtonDown)
			{
				// What the mouse asks for between two frames is held to a whole turn each way, however many moves come in between
				int const x = MsgX(lParam);
				int const y = MsgY(lParam);

				if (abs(x - lastMouseX) + abs(y - lastMouseY) > 0 && (abs(x - rightRawX) > 4 || abs(y - rightRawY) > 4))
				{
					rightDragged = true;
				}

				mouseTurn = FlyCamera_HeldTo((long long)mouseTurn + (long long)(x - lastMouseX) * 4, kFlyCameraWholeTurn);
				mouseLook = FlyCamera_HeldTo((long long)mouseLook + (long long)(y - lastMouseY) * 4, kFlyCameraWholeTurn);
				lastMouseX = x;
				lastMouseY = y;
			}
			return 0;
		case kSetParentPicked:
			// SET PARENT (AvPx)'s Pick took its object in the frame's pick: the link is made now, outside the frame
			SetParentTo(setParentPickedId);
			return 0;
		case kHarnessPicture:
			if (NobodyWatching())
			{
				if (wParam >= 1 && wParam <= 999)
				{
					harnessPictureAsked = (int)wParam;
				}
				else
				{
					printf("AVP_OpenInteng: picture refused, %llu isn't 1 to 999\n", (unsigned long long)wParam);
					fflush(stdout);
				}
			}
			return 0;
		case kHarnessState:
			harnessStateAsked = harnessStateAsked || NobodyWatching();
			return 0;
		case kHarnessItem:
			if (NobodyWatching())
			{
				HarnessRunItem((int32_t)wParam);
			}
			return 0;
		case kHarnessSave:
			if (NobodyWatching())
			{
				// on Object Placement every placed shape's save first, as its own Save and Exit do (SaveEveryPlacedShape), so a scenario's copy is the one the mapper's Save writes; a
				// refusal goes on the status line as theirs does. On Strategy Data the screen's own Save, which is the bar's, File > Save a copy's and Exit's Yes (StrategySave: the
				// repair pass, the Links, then the copy), for the same reason (OI #159)
				if (OnStrategyScreen())
				{
					StrategySave();
				}
				else
				{
					std::string const placedRefused = SaveEveryPlacedShape();

					SaveTheCopy();

					if (!placedRefused.empty())
					{
						statusWords = AfterThePlacedSave(placedRefused, savedWords).c_str();   // copied (status_words.h)
					}
				}

				// said at once (the next frame's own status words may replace them), and the save's OWN words: this line is the harness's, never on the screen, so it keeps the
				// copy's full path ({copy}, {save1}, ...); the status line's copy of them has its path cut to the name (screen_names.h)
				printf("AVP_OpenInteng: copy: %s\n", savedWords.c_str());
				fflush(stdout);
				harnessScenarioAsked = true;
			}
			return 0;
		case kHarnessSkyClock:
			if (NobodyWatching())
			{
				// lParam 1: wParam is hundredths of a system hour from the start, a signed number (StarProof_ClockToHundredths, a test run's finer clock)
				// lParam 2: wParam is milliseconds of the machine's clock the sky's drifts (clouds, made banks, a hole's gas, the aurora's curtains) are
				// drawn at and held, or under 0 to let them drift on (avpx sun_light.h SunLight_SkyDriftHold; added 2026-12-14 so a still of them is the
				// same every run)
				if (lParam == 2)
				{
					int const ms = (int)(INT_PTR)wParam;

					SunLight_SkyDriftHold(ms);
					printf("AVP_OpenInteng: skyclock: the sky's drifts %s\n", (ms >= 0) ? (std::string("held at ") + std::to_string(ms) + " ms").c_str() : "drift on");
					fflush(stdout);
					return 0;
				}

				printf("AVP_OpenInteng: skyclock: %s\n", (lParam == 1) ? host::StarProof_ClockToHundredths((int)(INT_PTR)wParam)
					: host::StarProof_ClockToEighths(wParam > 4096 ? -1 : (int)wParam));
				fflush(stdout);
			}
			return 0;
		case kHarnessSkyDistance:
			if (NobodyWatching())
			{
				double const now = host::SkyMapScreen_Is(barScreen) ? host::StarProof_HarnessCameraDistance((double)lParam) : 0.0;

				if (now > 0.0)
				{
					printf("AVP_OpenInteng: sky-distance: %.0f km\n", now);
				}
				else
				{
					printf("AVP_OpenInteng: sky-distance: no orbit camera\n");
				}
				fflush(stdout);
			}
			return 0;
		case kHarnessInsetGround:
			if (NobodyWatching())
			{
				host::GroundInset_SetGround(wParam != 0);
				printf("AVP_OpenInteng: insetground: %s\n", host::GroundInset_GroundOn() ? "on" : "off");
				fflush(stdout);
			}
			return 0;
		case kHarnessReopen:
			if (NobodyWatching())
			{
				std::string const name = openLevelName;   // (a copy: the open writes openLevelName)
				std::string why;
				// REFUSED WHILE SOMETHING RUNS ON THE LEVEL, as the editor's own reopen is (ShapesReopenTheLevel): a plot's worker, AutoLink, a links delete or All
				// stock maps reads the level, and a plot's worker is only stopped at the program's end (CloseTheLevel), so the level is never freed under one
				// (Vasquez's MUST 1 on 5422d4f3). Changes not saved don't refuse it: a test may throw its changes away
				char const *const running = host::AllStockMaps_Busy() ? "All stock maps runs on the level" : AutoPlotCommand_Busy() ? "a plot runs on the level" :
					AutoLinkRunning() ? "AutoLink runs on the level" : DeleteLinksRunning() ? "a links delete runs on the level" : nullptr;

				if (running)
				{
					why = running;
				}

				bool const reopened = !running && !name.empty() && (LevelReopen_Open(name.c_str(), &why) || LevelReopen_Open(name.c_str(), &why));

				printf("AVP_OpenInteng: reopen: %s\n", reopened ? ("the level " + name + " opened again").c_str() : ("not opened again: " + (name.empty() ? std::string("no level is open") : why)).c_str());
				fflush(stdout);
				harnessScenarioAsked = true;
			}
			return 0;
#ifdef _WIN32   // Windows' own messages, which X11's side never sends: a block from the harness, dropped files
		case kMsgCopyData:
			// the harness's camera-orbit / camera-corner (orbit_command.h): its text, at most 256 bytes, in a -picture run only
			if (NobodyWatching() && lParam && ((COPYDATASTRUCT const *)lParam)->dwData == kOrbitCommandTag && ((COPYDATASTRUCT const *)lParam)->lpData && ((COPYDATASTRUCT const *)lParam)->cbData <= 256)
			{
				std::string orbitWords;

				OrbitCommand_Run(std::string((char const *)((COPYDATASTRUCT const *)lParam)->lpData, ((COPYDATASTRUCT const *)lParam)->cbData), &orbitWords);
				LogString(orbitWords);
				Answer(orbitWords);
				return TRUE;
			}

			// the harness's drop-file (video_drop.h kVideoDropTag): its paths as a real drop hands them over, taken the same way (video_mode_screen.h), in a -picture run only
			if (NobodyWatching() && lParam && ((COPYDATASTRUCT const *)lParam)->dwData == host::kVideoDropTag && ((COPYDATASTRUCT const *)lParam)->lpData)
			{
				host::VideoModeScreen_DropText((char const *)((COPYDATASTRUCT const *)lParam)->lpData, ((COPYDATASTRUCT const *)lParam)->cbData, barScreen);
				return TRUE;
			}
			break;
		case kMsgDropFiles:
			// files dragged from Explorer and let go over the window: the Video screen's; off it a WAV is the sound import's and a picture the texture import's (video_mode_screen.h); the handle is released there
			host::VideoModeScreen_DropHandle((void *)wParam, barScreen);
			return 0;
#endif
		case kHarnessCamera:
			if (NobodyWatching() && theCamera && wParam <= 5)
			{
				// 0 to 3: x, y, z, turn (the scenario's "camera"); 4 and 5: look (signed, a quarter turn either way) and roll (its "camera-look", for the camera turn's acceptance)
				int *const part[6] = { &theCamera->x, &theCamera->y, &theCamera->z, &theCamera->turn, &theCamera->look, &theCamera->roll };

				// on Sky Map the orbit camera would put its own eye back the next frame: it stands aside while the scene holds the camera
				if (host::SkyMapScreen_Is(barScreen))
				{
					host::StarProof_HarnessCameraHold();
				}

				*part[wParam] = (int)lParam;
				FlyCamera_Hold(theCamera);

				if (wParam == 3 || wParam == 5)
				{
					printf("AVP_OpenInteng: camera: %d %d %d %d look %d roll %d\n", theCamera->x, theCamera->y, theCamera->z, theCamera->turn, theCamera->look, theCamera->roll);
					fflush(stdout);
				}
			}
			return 0;
		case kHarnessFaceLight:
			if (NobodyWatching() && wParam >= 1)
			{
				HarnessFaceLight((size_t)wParam - 1);
			}
			return 0;
		case kHarnessPickMarker:
			if (NobodyWatching())
			{
				if ((size_t)wParam < entryMarkers.size())
				{
					if (entryFlying)
					{
						StopFlyingTheEntryPoint("another entry point was picked");
					}

					entryMarkerPicked = (int)wParam;
					printf("AVP_OpenInteng: pick-marker: marker %d of %zu picked (the entry from module %d to module %d, point %d %d %d)\n", (int)wParam, entryMarkers.size(), (int)entryMarkers[(size_t)wParam].main, (int)entryMarkers[(size_t)wParam].adjacent,
						(int)entryMarkers[(size_t)wParam].point[0], (int)entryMarkers[(size_t)wParam].point[1], (int)entryMarkers[(size_t)wParam].point[2]);
				}
				else
				{
					printf("AVP_OpenInteng: pick-marker: no marker %d (there are %zu)\n", (int)wParam, entryMarkers.size());
				}

				fflush(stdout);
			}
			return 0;
		case kHarnessPickModule:
			if (NobodyWatching())
			{
				HarnessPickModule((int32_t)wParam);
			}
			return 0;
		case kHarnessLocate:
			if (NobodyWatching())
			{
				HarnessLocate(wParam == 0xffff ? -1 : (int32_t)wParam);
			}
			return 0;
		case kHarnessPage:
			if (NobodyWatching() && wParam < 64)
			{
				HarnessShowPage((int)wParam);
			}
			return 0;
		case kHarnessScenarioState:
			harnessScenarioAsked = harnessScenarioAsked || NobodyWatching();
			return 0;
		case kHarnessPickPoly:
			if (NobodyWatching() && onTextureMap)
			{
				std::vector<host::LevelObject> everyObject;
				OpenLevelFile *const here = LevelObjects_OpenForEdit();

				LevelObjects_Read(&everyObject);

				if (here && here->Level() && (size_t)wParam < everyObject.size())
				{
					TexturePolygonClicked(here, everyObject[(size_t)wParam].id, false, -1, (int32_t)((uint32_t)lParam & 0x3fffffffu), (lParam & 0x40000000) != 0, false);
				}

				harnessScenarioAsked = true;
			}
			return 0;
		case kHarnessSelectRow:
			switch (host::HarnessSelect_Row(NobodyWatching(), &objectList, (uint64_t)wParam, lParam != 0))
			{
				case host::HarnessSelectAnswer::Selected:
					harnessPanelAsked = true;
					break;
				case host::HarnessSelectAnswer::Refused:
					printf("AVP_OpenInteng: select refused, row %llu\n", (unsigned long long)wParam);
					fflush(stdout);
					break;
				default:
					break;
			}
			return 0;
#ifdef _WIN32   // Windows' own messages, which X11's side never sends: the least size, a screen of another scale
		case kMsgGetMinMaxInfo:
			// The editor's window is never narrower than its widest bar needs, so no title is past the toolbar's edge (editor_bar.h). The
			// least is of the client area, so the frame's own width is added.
			if (window == editorWindow && lParam && barMinClientWidth > 0)
			{
				RECT least = { 0, 0, host::TextScale_ToWindow(barMinClientWidth), 200 };   // the bars' least, in the window's pixels (text_scale.h)

				AdjustWindowRectEx(&least, (DWORD)GetWindowLongA(window, GWL_STYLE), FALSE, (DWORD)GetWindowLongA(window, GWL_EXSTYLE));
				((MINMAXINFO *)lParam)->ptMinTrackSize.x = least.right - least.left;
				return 0;
			}
			break;
		case kMsgDpiChanged:
			// Moved to a screen with another scaling: Windows suggests the window's place and size there, which keeps it looking as big as it
			// did. Only the editor's own window takes it; the panels and the view follow its new size on the next frame. (Added 2026-11-14 by
			// Melanikus (Dietrich), F3.)
			if (window == editorWindow && lParam)
			{
				RECT const *const suggested = (const RECT *)lParam;

				SetWindowPos(window, NULL, suggested->left, suggested->top, suggested->right - suggested->left, suggested->bottom - suggested->top,
					SWP_NOZORDER | SWP_NOACTIVATE);
			}
			return 0;
#endif
		case kMsgClose:
			// A film being saved on the Video screen holds the close: asked first, and the editor closes once the save has ended (video_mode_screen.h; the owner's
			// Blind Melon film, 2026-11-30)
			if (host::VideoModeScreen_Is(barScreen) && host::VideoModeScreen_HoldTheLeave([]() { running = false; bRunning = false; }))
			{
				return 0;
			}

			// CUT PIECES NOT APPLIED on the Shape Mode screen are asked about first (shape_mode_window.h): closing threw them away unsaid. Go back keeps the editor open; the close goes on after Apply or Leave out
			if (!shapeCloseAnswered && host::ShapeModeScreen_Is(barScreen) && host::ShapeMode_HasUnapplied())
			{
				if (!shapeCloseAsking)
				{
					shapeCloseAsking = true;
					host::ShapeModeWindow_AskUnapplied(host::ShapeModeWhen::ClosingTheEditor, [](bool go)
					{
						shapeCloseAsking = false;

						if (go)
						{
							shapeCloseAnswered = true;
							EditorWindow_Post(editorWindow, kMsgClose, 0, 0);
						}
						else
						{
							statusWords = "The editor stays open: the cut pieces are not applied yet";
						}
					});
				}

				return 0;
			}

			// SAVE CHANGES? (save_changes_form.h; asked for on 2026-12-08, after a Sky Map edit was lost on closing): a level with changes not saved asks
			// before the editor closes. Yes saves (the editor's own save) and closes, or says why not and stays open; No closes; Cancel stays. Asked
			// once: a second close while the question is up waits for its answer
			if (!closeAnswered && LevelChangedSinceSave())
			{
				if (!closeAsking)
				{
					closeAsking = true;
					AskSaveChanges(host::SaveChangesWhen::ClosingTheEditor, [](int32_t answer)
					{
						closeAsking = false;

						if (answer == host::kDialogOk)
						{
							std::string const saved = SaveAtIntengsPoint();

							if (LevelChangedSinceSave())
							{
								static std::string notSavedWords;   // built here, before the line that sets them, never in a temporary (status_words.h copies them)

								notSavedWords = "The editor stays open: the level was not saved (" + saved + ")";
								statusWords = notSavedWords.c_str();
								shapeCloseAnswered = false;
								return;
							}
						}
						else if (answer != host::kDialogNo)
						{
							statusWords = "The editor stays open: its changes are not saved yet";
							shapeCloseAnswered = false;
							return;
						}

						closeAnswered = true;
						running = false;
						bRunning = false;
					});
				}

				return 0;
			}

			// The game's own wait for a lost device (R_BeginScene, d3_func.cpp:352) pumps the messages and ends only on !bRunning, so
			// closing the window has to say so to the game as well, or the editor would never close while the device was lost.
			// (Modified 2026-11-14 by Melanikus (Dietrich), F3.)
			running = false;
			bRunning = false;
			return 0;
	}
	return EditorWindow_Default(window, message, wParam, lParam);
}

// Whether a move's key is held down (Added 2026-11-14 by Melanikus (Dietrich), F3.)
static bool Held(EditorMove move)
{
	uint8_t const key = EditorActions_MoveKey(move);

	if (key != 0 && keyDown[key])
	{
		return true;
	}

	// the arrow keys are the other strafe keys (the manual's General Keys, menu.txt: "1 / Left Arrow" strafe left, "3 / Right Arrow" strafe right, "- / Up Arrow" strafe up, "+ / Down Arrow" strafe down; inteng reads both slots)
	{
		if (move == EditorMove::Left)
		{
			return keyDown[kKeyLeft];
		}

		if (move == EditorMove::Right)
		{
			return keyDown[kKeyRight];
		}

		if (move == EditorMove::Up)
		{
			return keyDown[kKeyUp];
		}

		if (move == EditorMove::Down)
		{
			return keyDown[kKeyDown];
		}
	}

	return false;
}

// One frame's move of the camera, from the layout's keys held down and the mouse. The game's angles are 4096ths of a full turn, and its
// distances are millimetres: 4096 is a whole turn, and 100 a step of 10 centimetres.
// ADAPTIVE DEGRADATION (row C-45): each frame while it is on and a sequence is open (FUN_004889d0 0x48a03a -> FUN_00479b80), the distance table (the model's HIDEGDIS; with none, the one
// FUN_00484380 makes: level x 10000) is read from level 9 down, and the first level whose distance is no more than the camera's distance from the world's origin (FUN_004fd830 of the camera's
// place, / 100: mm) becomes the level (FUN_00477fb0); none: no change. The table is read again only when the model's bytes changed (Shift+D writes it).
static void HierarchyAdaptivePick()
{
	static unsigned readGeneration = ~0u;
	static std::string readModel;
	static int32_t distances[10] = { 0, 10000, 20000, 30000, 40000, 50000, 60000, 70000, 80000, 90000 };

	if (!onHierarchy || !hierarchyMode.adaptiveDegradation || !hierarchyMode.sequenceSelected || !hierarchyModelOpen || !theCamera)
	{
		return;
	}

	if (hierarchyModelFile.Generation() != readGeneration || hierarchyMode.modelName != readModel)
	{
		bool present = false;

		if (host::HierarchyEdit_ReadDegradation(&hierarchyModelFile, distances, &present) != host::HierarchyEditResult::Done)
		{
			return;
		}

		readGeneration = hierarchyModelFile.Generation();
		readModel = hierarchyMode.modelName;
	}

	double const length = sqrt((double)theCamera->x * theCamera->x + (double)theCamera->y * theCamera->y + (double)theCamera->z * theCamera->z);
	int32_t const distance = length < 2147483647.0 ? (int32_t)length : 2147483647;

	for (int level = 9; level >= 0; level--)
	{
		if (distances[level] <= distance)
		{
			hierarchyDetail = level;
			return;
		}
	}
}

// Hierarchy's Return (C-47): once the frame with "Saving" has been drawn, the changed model is saved as a copy with its collections' text (SaveTheCopy, as Exit's HP-1), and the saved
// words are the state line's; nothing is said otherwise (the Hierarchy screen has no status line)
static void HierarchySaveIfAsked()
{
	if (hierarchySaveAsked != 1)
	{
		return;
	}

	hierarchySaveAsked = 0;

	if (!onHierarchy || !hierarchyModelOpen)
	{
		return;
	}

	SaveTheCopy();
	Answer(savedWords.c_str());
	hierarchyAnswerUntil = GetTickCount() + 5000;
}

// USE CAMERA ROOT (C, command 0x37), traced from inteng.exe. The hierarchy player's section update FUN_0047ef70 (0x47f29a-0x47f2dd) puts the object tied to a section ([section + 4]) at the section's place and matrix every
// frame. FUN_0047e320 (0x47e582-0x47e5ae) ties NO object to the section named "Camera Root" (DAT_006370ec) unless the C flag DAT_006370f0 is on, and then ties the CAMERA object (DAT_00962308): command 0x37 (0x488da5) flips
// the flag and sets or clears [DAT_006370ec + 4] the same way. So with C on the camera is moved to the Camera Root section's place each frame (the gun then shows as the game's HUD camera sees it), and the frame code of
// FUN_004889d0 (0x48a05d) then sets the camera's 3 x 3 matrix to the constant DAT_005d4e28 = identity (read from the exe), whether or not a Camera Root section exists. The text "Use Camera Root" is shown while it is on.
// Ours: the section's world place is the one the hierarchy view's own pose gives (HierarchyView_Sections), the camera's facing is turn 0, look 0, roll 0 (identity).
static void HierarchyCameraRootFrame(FlyCamera *camera)
{
	if (!onHierarchy || !hierarchyCameraRoot || !camera)
	{
		return;
	}

	std::vector<HierarchyViewSection> sections;

	if (HierarchyView_IsShown() && HierarchyView_Sections(&sections))
	{
		for (HierarchyViewSection const &section : sections)
		{
			if (section.name == "Camera Root")
			{
				camera->x = section.world[0];
				camera->y = section.world[1];
				camera->z = section.world[2];
				break;
			}
		}
	}

	camera->turn = 0;
	camera->look = 0;
	camera->roll = 0;
}

// THE TURN KEYS' ANGLES OF A FRAME, inteng's mover FUN_0053db40 for whichever block has it (the camera's, or the flown object's: A-7, reassess/op-moving-dietrich.md): the held turn keys' speeds
// (LevelView_TurnSpeedsOfKeys: a 10 degree matrix a key, in inteng's order, its Euler angles: 4096ths a second); this frame's share of each (FUN_0053c6c0: the speed x the frame's time in 65536ths of a
// second, the part of a 4096th carried to the next frame in carry, the sign put back), x 6 (0x53dd78), and when the frame took over 0.1 s each over 80 held to 81 (0x53dda4-0x53ddeb). angles: x, y, z.
static void TurnKeysOfFrame(int carry[3], int angles[3])
{
	int speeds[3];

	LevelView_TurnSpeedsOfKeys(Held(EditorMove::TurnLeft), Held(EditorMove::TurnRight), Held(EditorMove::RollLeft), Held(EditorMove::RollRight), Held(EditorMove::LookDown), Held(EditorMove::LookUp), speeds);

	int const frameTime = (int)(frameSeconds * 65536.0);

	for (int i = 0; i < 3; i++)
	{
		int const product = speeds[i] * frameTime;
		bool const negative = product < 0;
		unsigned const size = negative ? 0u - (unsigned)product : (unsigned)product;
		int whole = (int)(size >> 16);

		carry[i] -= (int)(size & 0xffff);

		if (carry[i] < 0)
		{
			whole++;
			carry[i] += 0x10000;
		}

		int angle = (negative ? -whole : whole) * 6;

		if (frameTime > 0x1999)
		{
			angle = angle > 0x50 ? 0x51 : (angle < -0x50 ? -0x51 : angle);
		}

		angles[i] = angle;
	}
}

// SKY MAP'S ORBIT CAMERA, each frame on its orbits (star_proof_view.h StarProof_CameraFrame): the camera round the selected body, the mouse's
// right drag swinging it round, A and Z its distance. Asked 2026-12-14: "A closer, z further" (as inteng's own camera has A forward; the
// first ask that day had them the other way round, so it is this one constant: -1 A nearer, +1 A farther). Never with Ctrl held (Ctrl+Z is Sky
// Map's undo), nor while a menu, a window or a prompt is open. False when Sky Map has no system to go round: the fly camera moves as before
static int const kSkyMapAZooms = -1;

static bool SkyMapOrbitFrame(FlyCamera *camera)
{
	bool const keysFree = !AMenuIsOpen() && !ADialogIsOpen() && promptFor == kPromptNone && !EditorWindow_KeyHeld(kKeyCtrl);
	int const zoom = (keysFree && keyDown['A'] ? kSkyMapAZooms : 0) - (keysFree && keyDown['Z'] ? kSkyMapAZooms : 0);

	if (!host::StarProof_CameraFrame(camera, zoom, frameSeconds, mouseTurn, mouseLook))
	{
		return false;
	}

	mouseTurn = 0;
	mouseLook = 0;
	return true;
}

// SHAPE MODE'S ORBIT CAMERA (shape_mode.h): round the shape, the right drag swinging it, A nearer and Z farther as on Sky Map. False when no shape is held: the fly camera moves as before
static bool ShapeModeOrbitFrame(FlyCamera *camera)
{
	bool const keysFree = !AMenuIsOpen() && !ADialogIsOpen() && promptFor == kPromptNone && !EditorWindow_KeyHeld(kKeyCtrl);
	int const zoom = (keysFree && keyDown['A'] ? kSkyMapAZooms : 0) - (keysFree && keyDown['Z'] ? kSkyMapAZooms : 0);

	if (!host::ShapeMode_CameraFrame(camera, zoom, frameSeconds, mouseTurn, mouseLook))
	{
		return false;
	}

	mouseTurn = 0;
	mouseLook = 0;
	return true;
}

static int cameraTurnCarry[3] = { 0, 0, 0 };   // the camera block's +0x1b8 / +0x1bc / +0x1c0: the part of a 4096th of each axis' turn not turned yet
static int frameViewWidth = 0;                 // the view's width this frame, in pixels (the wide view's turn, MoveTheCamera)

static void MoveTheCamera(FlyCamera *camera, bool moves = true)
{
	// inteng's live mover, FUN_0053db40 (THE CAMERA'S MOVER above). With moves false the keys only TURN the camera (a flying object is moved by them: MoveTheFlyingObject), and the
	// camera does not glide (inteng gives the flown object the mover, slot 2, and the camera slot 0: 0x4ad474 / 0x4df0b7)

	// C held: nothing moves this frame, the glide neither (0x53dc0e: JNZ 0x53e58b, past the glide)
	if (keyDown['C'])
	{
		mouseTurn = 0;
		mouseLook = 0;
		return;
	}

	// THE CAMERA'S TURN KEYS (Bishop 11-17 ~06:00; A-7's mapping, reassess/op-moving-dietrich.md): the camera block has the same mover as a flown object, so its turn is the same: this frame's angles
	// (TurnKeysOfFrame: about 684 of 4096 a second for one key, at any frame rate), then THE WIDE VIEW (0x53de00-0x53de84: the camera block holds the camera object, +0x6c; when its view's +0x34 / +0x38,
	// half the screen's width unless zoomed (FUN_004721a0), is over 512, the y turn becomes y x 512 / it and the x turn x x 512 / it (FUN_0053e5a0, cut toward 0), never 0 for a key that turned: +-1),
	// then the view's matrix turned by them about its OWN axes (MatrixMultiply(+0x38, M, +0x38), MNormalise). Ours keeps the camera as its turn, look and roll: the view's matrix is made of them
	// (LevelView_MatrixOfAngles), turned (LevelView_TurnMatrix), and they are taken back from it (LevelView_AnglesOfMatrix). NAMED: those angles are whole 4096ths, so the view is held to them each
	// frame a key turns it (inteng's matrix is not); a frame no key turns leaves them as they are (inteng squares the matrix again each frame). OUR BUG, FIXED (section 15): the pitch was the wrong way
	// round, numpad 8 looked up and 2 down; inteng's manual (menu.txt: "8 Turn Down / Pitch Down", the help's "2/8 Pitch up/down") and its matrices (0x5f0590, 0x5f05b8) have 8 down, 2 up.
	// Was: 24 of 4096 every frame (the rate was the frame rate's), added to turn / look / roll. The mouse is as it was: its turn and look added to the angles.
	{
		int angles[3];

		TurnKeysOfFrame(cameraTurnCarry, angles);

		// the view's scale (+0x34 / +0x38): half the width, times Insert's zoom (FUN_00471cb0 multiplies the scale, FUN_004721a0 puts half the width back), so a zoom in slows the turn
		// (camera-closeout-drake.md CAM-2, Drake 11-17: the zoom was left out)
		int const half = (int)((double)(frameViewWidth / 2) * (double)zoomScale);

		if (half > 0x200)
		{
			for (int i = 1; i >= 0; i--)
			{
				int const was = angles[i];

				if (was != 0)
				{
					int const scaled = (int)((long long)was * 0x200 / half);

					angles[i] = scaled != 0 ? scaled : (was < 1 ? -1 : 1);
				}
			}
		}

		if (angles[0] != 0 || angles[1] != 0 || angles[2] != 0)
		{
			int32_t view[9];

			LevelView_MatrixOfAngles(camera->turn, camera->look, camera->roll, view);

			// '/' or numpad / held (0x53dec0-0x53ded6, the manual's "Rotate Camera Around Environment"): the camera SWINGS ROUND the rotation centre by the turn, about the world's axes with '/',
			// about its own with numpad / (LevelView_OrbitTurn, CAM-3); else it turns where it is (0x53df78). NOT BUILT HERE: DAT_00914afc's turn about a point the camera carries (CAM-4,
			// Track Editing's, Vasquez). NAMED: while an entry point flies (Waypoint's F, FUN_0058b550: the marker has the mover) inteng would swing the MARKER round the centre; ours turns the
			// camera in place then (the entry fly takes only the camera's place change, which an orbit of the camera would move the marker by wrongly)
			if (!entryFlying && (KeyHeldNow(kKeySlash) || KeyHeldNow(kKeyPadSlash)))
			{
				int32_t place[3] = { camera->x, camera->y, camera->z };

				LevelView_OrbitTurn(view, place, rotationCentre, angles, KeyHeldNow(kKeyPadSlash));
				camera->x = place[0];
				camera->y = place[1];
				camera->z = place[2];
				FlyCamera_Hold(camera);
			}
			else
			{
				LevelView_TurnMatrix(view, angles);
			}

			LevelView_AnglesOfMatrix(view, &camera->turn, &camera->look, &camera->roll);
		}
	}

	camera->turn -= mouseTurn;
	camera->look -= mouseLook;
	mouseTurn = 0;
	mouseLook = 0;

	// The camera's own axes, as the game drew it last (level_view.h): the way it faces, its right and its down (the look up or down included)
	int facing[3];
	int toTheRight[3];
	int down[3];
	bool const axes = LevelView_CameraAxes(facing, toTheRight, down);

	if (moves)
	{
		if (!ShiftDown())
		{
			// Shift NOT held (0x53e216-0x53e3ee): A forward, Z back, Left / Right along the right axis, Up / Down along the up axis (Up rises), each by the step; every one of
			// them stops the glide
			int const step = StepAtTheSpeed();
			int const forward = host::CameraStep_Along(Held(EditorMove::Forward), Held(EditorMove::Back), step);
			int const sideways = host::CameraStep_Along(Held(EditorMove::Right), Held(EditorMove::Left), step);
			int const downwards = host::CameraStep_Along(Held(EditorMove::Down), Held(EditorMove::Up), step);

			if (Held(EditorMove::Forward) || Held(EditorMove::Back) || Held(EditorMove::Left) || Held(EditorMove::Right) || Held(EditorMove::Up) || Held(EditorMove::Down))
			{
				cameraGlide = 0;
			}

			if (axes)
			{
				camera->x += MUL_FIXED(forward, facing[0]) + MUL_FIXED(sideways, toTheRight[0]) + MUL_FIXED(downwards, down[0]);
				camera->y += MUL_FIXED(forward, facing[1]) + MUL_FIXED(sideways, toTheRight[1]) + MUL_FIXED(downwards, down[1]);
				camera->z += MUL_FIXED(forward, facing[2]) + MUL_FIXED(sideways, toTheRight[2]) + MUL_FIXED(downwards, down[2]);
			}
		}
		else
		{
			// Shift HELD (0x53e088-0x53e0f6): no step; Shift+A speeds the glide up, Shift+Z down, every frame (inteng's int wraps: so does this one, by unsigned sums)
			if (Held(EditorMove::Forward))
			{
				cameraGlide = (int32_t)((uint32_t)cameraGlide + (uint32_t)kGlidePerFrame);
			}

			if (Held(EditorMove::Back))
			{
				cameraGlide = (int32_t)((uint32_t)cameraGlide - (uint32_t)kGlidePerFrame);
			}
		}

		// M-2 (reassess/bible-check.md, the Bible's MN-13), numpad '*' held (0x53e403, every frame it is held), after the steps and before Space and the glide, on the camera as on a flown object
		// (A-7b): the view LEVELLED (0x53e41b-0x53e51a: its forward made level, the heading kept, straight down its down; LevelView_LevelMatrix), or with Shift SQUARED to the world's axes
		// (FUN_0053d1e0 at 0x53e532; LevelView_SquareMatrix). Those take the block's matrix (rows: right, down, forward), which is the view's matrix turned over: so it is turned over,
		// levelled or squared, turned back, and the camera's angles taken from it (as the turn keys' above). Was: NOT HERE, the flown object's only.
		if (keyDown[kKeyPadStar])
		{
			int32_t view[9];
			int32_t block[9];

			LevelView_MatrixOfAngles(camera->turn, camera->look, camera->roll, view);

			for (int i = 0; i < 9; i++)
			{
				block[(i % 3) * 3 + i / 3] = view[i];
			}

			if (ShiftDown())
			{
				LevelView_SquareMatrix(block);
			}
			else
			{
				LevelView_LevelMatrix(block);
			}

			for (int i = 0; i < 9; i++)
			{
				view[(i % 3) * 3 + i / 3] = block[i];
			}

			LevelView_AnglesOfMatrix(view, &camera->turn, &camera->look, &camera->roll);
		}

		// Space held: the glide stops (0x53e54d)
		if (keyDown[kKeySpace])
		{
			cameraGlide = 0;
		}

		// THE GLIDE (FUN_0053c7d0, 0x53e582): along the way the camera faces now, glide x the frame's time (not held to 0.1 s), in inteng's units, 100 to the millimetre; the
		// part of a millimetre left over is carried to the next frame
		static double glideCarry[3] = { 0.0, 0.0, 0.0 };

		if (cameraGlide != 0 && axes)
		{
			double const millimetres = (double)cameraGlide * frameSeconds / 100.0;
			int *const place[3] = { &camera->x, &camera->y, &camera->z };

			for (int i = 0; i < 3; i++)
			{
				glideCarry[i] += millimetres * (double)facing[i] / 65536.0;

				double const whole = glideCarry[i] < 0.0 ? ceil(glideCarry[i]) : floor(glideCarry[i]);

				glideCarry[i] -= whole;
				*place[i] = (int)((double)*place[i] + whole);
			}
		}
	}

	// And held to the camera's limits (level_view.h), so no key held for days (nor a glide) can carry a number past what an int holds
	FlyCamera_Hold(camera);
}

// F, the flying object's keys: inteng's LIVE mover FUN_0053db40 on the flown object's block (slot 2, 0x4df0b7; THE CAMERA'S MOVER above, the same code), each frame in its order (A-5, OP-112):
//  - C held: nothing moves this frame, the glide neither (0x53dc0e: JNZ 0x53e58b, past the glide at 0x53e582); the speed keys [ ] have been read before it (0x53db60-0x53dbc2);
//  - the turn keys turn the object (0x53dc1e-0x53dd11), unless the camera is linked to it (R), when they swing the camera round it;
//  - Shift NOT held (0x53e080): one step per key along a row of the object's matrix (the game's, QuatToMat: row 0 right, row 1 down, row 2 forward, the block's +0x38 / +0x44 / +0x50): Left or numpad 1 -row 0,
//    Right or numpad 3 +row 0, Up or numpad '-' -row 1, Down or numpad '+' +row 1, A +row 2, Z -row 2 (0x53e216-0x53e362); with X ("Move Rel to Axes", DAT_00914af8) along the world's axes (0x53e139-0x53e208).
//    Every one of them stops the glide. The step is the engine's at the FLY speed (F swaps it into speedUnits, OP-110, so StepAtTheSpeed gives it);
//  - Shift HELD (0x53e088-0x53e0f6): no step at all (Shift with an arrow does nothing); Shift+A adds 100000 to the glide each frame, Shift+Z takes 100000 off (an int: it wraps, as inteng's does);
//  - Space held: the glide stops (0x53e54d);
//  - THE GLIDE (FUN_0053c7d0, 0x53e582): along the object's OWN forward axis (+0x50, with X too), glide x the frame's time (not held to 0.1 s), 100 to the millimetre.
// INTENG BUG FIXED, NAMED (section 15): with X, Down adds 0x3e87360 to the world y where every other key adds 0x10000 (0x53e1c6: 81 c1 60 73 e8 03, ADD ECX,0x3e87360; the exe's bytes read), so Down went
// about 1000 times as far as Up; ours steps once, as Up does.
// NOT HERE: Space's turn speeds +0x190.. (always 0 for a flown object: no joystick). The turn keys' +0x1ac.. are worked out again each frame from the keys (A-7), so Space zeroing them changes nothing.
static void MoveTheFlyingObjectFree(bool turns);

// OP-118: with L on (the object collides: every block does on the screen's entry, OP-3, and L flips it), the frame's move goes through the object's own strategy block in the game's ObjectDynamics
// (LevelView_FlyCollideMove: gravity off, the level's polygons and the other objects in its way), so the object stops at a wall as inteng's engine stops its block (inteng: strategy 7, the ellipsoid;
// ours: the game's own collision shape for that object, NAMED). L off: it goes through.
static void MoveTheFlyingObject(bool turns)
{
	int32_t const before[3] = { flyWorld[0], flyWorld[1], flyWorld[2] };

	MoveTheFlyingObjectFree(turns);

	if (flyOn && flyReal && PlacementCurrentCollides() && (flyWorld[0] != before[0] || flyWorld[1] != before[1] || flyWorld[2] != before[2]))
	{
		int32_t reached[3];

		if (LevelView_FlyCollideMove(flyId, before, flyWorld, reached))
		{
			flyWorld[0] = reached[0];
			flyWorld[1] = reached[1];
			flyWorld[2] = reached[2];
		}
	}
}

static void MoveTheFlyingObjectFree(bool turns)
{
	// C held: nothing moves, the glide neither
	if (keyDown['C'])
	{
		mouseTurn = 0;
		mouseLook = 0;
		return;
	}

	int const step = StepAtTheSpeed();

	// A-7 (OP-113), THE TURN (0x53dc1a-0x53df8d): the held turn keys' speeds (LevelView_TurnSpeedsOfKeys: a 10 degree matrix a key, in inteng's order, its Euler angles: 4096ths a second); this frame's share of
	// each (FUN_0053c6c0: the speed x the frame's time in 65536ths of a second, the part of a 4096th carried to the next frame, the sign put back), x 6 (0x53dd78), and when the frame took over 0.1 s each over 80
	// held to 81 (0x53dda4-0x53ddeb); the object's own matrix then turned by those angles about its own axes (LevelView_TurnMatrix). NAMED: the mouse's turn and look are added to the frame's y and x (inteng's
	// mouse look is not read here). A special object (no live copy) is not turned, as before.
	if (turns && flyReal)
	{
		int angles[3];

		TurnKeysOfFrame(flyTurnCarry, angles);
		angles[0] -= mouseLook;
		angles[1] -= mouseTurn;
		mouseTurn = 0;
		mouseLook = 0;

		// the turned angles kept as before: turn (y), look (x), roll (z), for the scenario's state lines only
		flyTurnAcc[0] = (flyTurnAcc[0] + angles[1]) & 4095;
		flyTurnAcc[1] = (flyTurnAcc[1] + angles[0]) & 4095;
		flyTurnAcc[2] = (flyTurnAcc[2] + angles[2]) & 4095;

		// every frame, a turn or none (inteng multiplies and squares the matrix again each frame: 0x53df7b-0x53df88)
		LevelView_TurnMatrix(flyMatrix, angles);
	}
	else if (turns)
	{
		mouseTurn = 0;
		mouseLook = 0;
	}

	// the object's own axes (right, down, forward: the rows of its matrix, turned by this frame's keys first: the mover turns before it moves); a special object (no turn of its own here) has the world's
	double own[9] = { 1, 0, 0, 0, 1, 0, 0, 0, 1 };

	if (flyReal)
	{
		for (int i = 0; i < 9; i++)
		{
			own[i] = (double)flyMatrix[i] / 65536.0;
		}
	}

	// the keys' axes: the object's own, or the world's with X
	double const world[9] = { 1, 0, 0, 0, 1, 0, 0, 0, 1 };
	double const *const axes = flyRelAxes ? world : own;

	if (!ShiftDown())
	{
		// each a whole number of millimetres (-step, 0 or step), made a double here, in so many words, for the products with the axes below
		double const forward = (double)host::CameraStep_Along(Held(EditorMove::Forward), Held(EditorMove::Back), step);
		double const sideways = (double)host::CameraStep_Along(Held(EditorMove::Right), Held(EditorMove::Left), step);
		double const down = (double)host::CameraStep_Along(Held(EditorMove::Down), Held(EditorMove::Up), step);

		if (Held(EditorMove::Forward) || Held(EditorMove::Back) || Held(EditorMove::Left) || Held(EditorMove::Right) || Held(EditorMove::Up) || Held(EditorMove::Down))
		{
			flyGlide = 0;
		}

		for (int k = 0; k < 3; k++)
		{
			flyWorld[k] = FlyCamera_HeldTo((long long)flyWorld[k] + (long long)floor(forward * axes[6 + k] + sideways * axes[k] + down * axes[3 + k] + 0.5), kFlyCameraMostPlace);
		}
	}
	else
	{
		if (Held(EditorMove::Forward))
		{
			flyGlide = (int32_t)((uint32_t)flyGlide + (uint32_t)kGlidePerFrame);
		}

		if (Held(EditorMove::Back))
		{
			flyGlide = (int32_t)((uint32_t)flyGlide - (uint32_t)kGlidePerFrame);
		}
	}

	// A-7b, numpad '*' (0x53e403, the held key: every frame it is held), after the steps and before the glide: levelled, or with Shift snapped to right angles (FUN_0053d1e0); the glide then goes along the new forward
	if (flyReal && keyDown[kKeyPadStar])
	{
		if (ShiftDown())
		{
			LevelView_SquareMatrix(flyMatrix);
		}
		else
		{
			LevelView_LevelMatrix(flyMatrix);
		}

		for (int i = 0; i < 9; i++)
		{
			own[i] = (double)flyMatrix[i] / 65536.0;
		}
	}

	if (keyDown[kKeySpace])
	{
		flyGlide = 0;
	}

	// THE GLIDE: along the object's own forward axis, glide x the frame's time, 100 to the millimetre; the part of a millimetre left over is carried to the next frame
	if (flyGlide != 0)
	{
		double const millimetres = (double)flyGlide * frameSeconds / 100.0;

		for (int k = 0; k < 3; k++)
		{
			flyGlideCarry[k] += millimetres * own[6 + k];

			double const whole = flyGlideCarry[k] < 0.0 ? ceil(flyGlideCarry[k]) : floor(flyGlideCarry[k]);

			flyGlideCarry[k] -= whole;
			flyWorld[k] = FlyCamera_HeldTo((long long)flyWorld[k] + (long long)whole, kFlyCameraMostPlace);
		}
	}
}

// The folder this program is in, with its last "\" (on Linux its last "/"), or false if it doesn't fit
static bool ProgramFolder(char *folder, size_t size)
{
	DWORD const length = GetModuleFileNameA(NULL, folder, (DWORD)size);
	if (length == 0 || length >= size)
	{
		return false;
	}
#ifdef _WIN32
	char *const lastSlash = strrchr(folder, '\\');
#else
	char *const lastSlash = strrchr(folder, '/');   // the program's place as Linux gives it (/proc/self/exe). Added 2026-12-19 for the Linux editor
#endif
	if (!lastSlash)
	{
		return false;
	}
	lastSlash[1] = '\0';
	return true;
}

// A setting from the editor's settings file, or false if it's missing or too long for buf
static bool ReadSetting(const char *settingsFile, const char *name, char *buf, size_t size)
{
	DWORD const length = GetPrivateProfileStringA("Editor", name, "", buf, (DWORD)size, settingsFile);
	return length > 0 && length < size - 1;
}

// The settings file has the line name= with something after the "=", however long: a written setting, which then wins over any default. Only its first letter
// is read, into room for one letter and the 0 after it (a longer value is cut there, and the count is still above 0)
static bool SettingWritten(const char *settingsFile, const char *name)
{
	char first[2];
	return GetPrivateProfileStringA("Editor", name, "", first, (DWORD)sizeof(first), settingsFile) > 0;
}

// INTENG'S MENU FONT (view-state-table.md H-5b, H-5c, H-5e): its Tools\font16.fnt, in the editor itself (menu_font_data.h, its 4428 bytes copied one for one from the file).
// Modified 2026-11-24 by Melanikus (Frost), the owner's ruling made plain ("Dude, I was specific about RIFs", "This ONLY applied to rifs": only Rebellion's RIF data stays
// out of our source): it was read at run time from Tools\font16.fnt beside the program or in the IntengTools folder, so a player without inteng's files had the game's
// smoothed font. The bytes are still read through MenuFont_Read's checks, as a file was (menu_font.h); refused, the menus keep the game's small font and the status line
// says why.
static std::string menuFontWords;

static void MenuFontStart()
{
	host::MenuFont font;
	host::MenuFontRefusal why = host::MenuFontRefusal::None;

	if (!host::MenuFont_Read(host::kIntengMenuFont16, sizeof(host::kIntengMenuFont16), &font, &why))
	{
		menuFontWords = std::string("inteng's font (in the editor) refused, ") + host::MenuFont_Why(why) + "; the menus and every text use the game's font";
		statusWords = menuFontWords.c_str();
		return;
	}

	if (!PanelPass_SetMenuFont(font))
	{
		menuFontWords = "inteng's font (in the editor): its letters could not be made; the menus and every text use the game's font";
		statusWords = menuFontWords.c_str();
		return;
	}

	host::MenuPaint_SetUnderlineRow(font.height - 1);   // the letter's last row (FUN_0046ce70 0x46cffb)
	host::MenuPaint_SetMenuGlyphs(true);                 // glyph 2 marks a sub-menu's row
}

// THE SIZE THE EDITOR STARTS AT (reassess/startup-screen-frost.md SS-1..SS-13; Bishop's order 11-16 from Melanikus, "Set my inteng to start at max resolution", and his rulings). Inteng: 640 x 480,
// then -r, then IntengOptions.ini's Screen Width / Height (read last: the file wins), full screen unless -w (FUN_0058c9e0, FUN_00493ce0, FUN_0058bdf0). Ours: IntengOptions.ini next to this
// program first, then in the folder the setting IntengTools names, read as hostile input (at most 64 KB, inteng_options.h) and NEVER written (it is classic inteng's own file, SS-11); none
// found: inteng's 640 x 480 (SS-12). The size is bounded to the primary monitor (at least 640 x 480); a popup over the whole monitor when the framed window wouldn't fit its work area (inteng's
// full screen, without its display mode change or its exclusive screen: SS-8, SS-10), else a framed window whose client is that size, at the work area's corner (as -w's 0,0). -w: always
// framed. A hidden test run (-picture) reads no IntengOptions.ini and keeps its 1024 x 768 window, which every acceptance's places hang on, unless -options <folder> or -r is given (SS-13).
// Written 2026-11-16 by Melanikus (Frost). Modified 2026-11-18 by Melanikus (Frost), the owner's ruling (SS-14, named): our own AVP_OpenInteng.ini's StartWidth / StartHeight are the size over
// inteng's 640 x 480 and under -r and IntengOptions.ini, and its Windowed=true frames the window as -w does (editor_options.h EditorOptions_Start); the release zip ships 1280 x 720, windowed.
// Modified 2026-12-12 by Melanikus (Tao 1): the folder IntengTools names is held to the data folder's rule before anything is opened, so never another
// computer's share or a device's name, and each IntengOptions.ini is judged on its open handle before a byte is read (inteng_options_file.h). A refusal is
// said in the log without the path, and the size stays as with no file.
struct StartPlace
{
	bool popup = false;   // a popup over the whole monitor, else a framed window (editor_window.h)
	int x = kEditorWindowAnyPlace;
	int y = kEditorWindowAnyPlace;
	int width = 1024;
	int height = 768;
	std::string words;   // for the log: the size and where it came from
};

static StartPlace ChooseTheStartPlace(bool hidden, host::IntengScreenSize size, bool sizeGiven, bool framed, std::string const &optionsFolder)
{
	StartPlace place;

	if (hidden && !sizeGiven && optionsFolder.empty())
	{
		place.words = "the start size: a hidden test run's 1024 x 768 window (no IntengOptions.ini is read without -options)";
		return place;
	}

	// Our own AVP_OpenInteng.ini's [Editor] StartWidth / StartHeight / Windowed (editor_options.h, the owner's ruling 11-18, SS-14, named): the size over inteng's 640 x 480 and under -r and
	// IntengOptions.ini (read below, it wins as in inteng); Windowed=true frames the window as -w does. Read as hostile input; a value refused is said in the log and not used.
	char const *ownWhy = nullptr;
	host::EditorStart const own = host::EditorOptions_Start(layoutSettingsFile[0] ? layoutSettingsFile : nullptr, &ownWhy);

	if (ownWhy)
	{
		LogString(std::string("settings: ") + ownWhy + " in AVP_OpenInteng.ini is not used: a size is 1 to 16384, Windowed is true or false");
	}

	bool const ownSize = own.sizeGiven && !sizeGiven;
	bool const windowedByOwn = own.windowed && !framed;

	if (ownSize)
	{
		size.width = own.width;
		size.height = own.height;
	}

	framed = framed || own.windowed;

	// Where IntengOptions.ini is looked for, in order (inteng_options_file.h). For each: the folder to read it from (ending in a slash, or as IntengTools
	// gives it); whether that folder came from outside, so it is held to the data folder's rule first; the file's path, as the log names a file it read;
	// and the words the log names a refusal by. Those never hold a path: IntengTools is text anyone can write into the ini.
	struct IntengOptionsPlace
	{
		std::string folder;
		bool heldToTheRule;
		std::string path;
		char const *named;
	};

	std::vector<IntengOptionsPlace> tries;

	if (hidden)
	{
		if (!optionsFolder.empty())
		{
			tries.push_back({ optionsFolder + "\\", false, optionsFolder + "\\IntengOptions.ini", "-options' folder" });
		}
	}
	else
	{
		char folder[MAX_PATH];
		char named[MAX_PATH];

		if (ProgramFolder(folder, sizeof(folder)))
		{
			tries.push_back({ folder, false, std::string(folder) + "IntengOptions.ini", "this program's folder" });
		}

		if (layoutSettingsFile[0] && ReadSetting(layoutSettingsFile, "IntengTools", named, sizeof(named)))
		{
			tries.push_back({ named, true, std::string(named) + "\\IntengOptions.ini", "the folder AVP_OpenInteng.ini's IntengTools names" });
		}
	}

	// The first file there decides, as inteng reads one. A file there that is refused decides too: it isn't read, and the size stays as with no file.
	std::string const noFile = ownSize ? "AVP_OpenInteng.ini's StartWidth / StartHeight" : "inteng's 640 x 480";
	std::string from = "no IntengOptions.ini found, " + noFile;

	for (IntengOptionsPlace const &place : tries)
	{
		std::vector<uint8_t> bytes;
		char const *why = nullptr;
		host::IntengOptionsRead const read = host::IntengOptions_ReadFile(place.folder, place.heldToTheRule, &bytes, &why);

		if (read == host::IntengOptionsRead::NotThere)
		{
			continue;
		}

		if (read == host::IntengOptionsRead::Refused)
		{
			from = std::string("IntengOptions.ini in ") + place.named + " not read: " + why + "; " + noFile;
			break;
		}

		host::IntengOptions_ScreenSize(bytes.data(), bytes.size(), &size);
		from = place.path;
		break;
	}

	RECT whole = { 0, 0, 0, 0 };
	RECT work = { 0, 0, 0, 0 };
	RECT frame = { 0, 0, 0, 0 };

	EditorWindow_MainScreen(&whole, &work);
	EditorWindow_FramedOutside(&frame);

	host::IntengStartWindow const start = host::IntengOptions_StartWindow(size, whole.right - whole.left, whole.bottom - whole.top, work.right - work.left, work.bottom - work.top,
		frame.right - frame.left, frame.bottom - frame.top, framed);

	if (start.popup)
	{
		place.popup = true;
		place.x = whole.left;
		place.y = whole.top;
		place.width = start.width;
		place.height = start.height;
	}
	else
	{
		RECT outer = { 0, 0, start.width, start.height };

		EditorWindow_FramedOutside(&outer);
		place.x = work.left;
		place.y = work.top;
		place.width = outer.right - outer.left;
		place.height = outer.bottom - outer.top;
	}

	place.words = "the start size: " + std::to_string(size.width) + " x " + std::to_string(size.height) + (sizeGiven ? " (-r, then " : " (") + from + "), " +
		(start.popup ? "a popup over the whole monitor, " : (windowedByOwn ? "a framed window (Windowed=true), its client " : framed ? "a framed window (-w), its client " : "a framed window, its client ")) + std::to_string(start.width) + " x " +
		std::to_string(start.height);
	return place;
}

// The editor stops before it starts, and says why: on the error output, and with someone at the screen in a message box too. Windows'
// "Open with", or a double-click, starts the editor with no console to read, so the reason would go by unseen. The box belongs to no
// window, and the reason is given to it as text, never as a format. With nobody at the screen, there's no box (nobody_watching.h).
static int Stop(const char *why)
{
	fprintf(stderr, "AVP_OpenInteng: %s\n", why);
	if (!NobodyWatching())
	{
		MessageBoxA(NULL, host::ScreenNames_Cut(why).c_str(), "AVP_OpenInteng", MB_OK | MB_ICONWARNING);   // on the screen: no full path (screen_names.h); the error output keeps it
	}
	return 1;
}

// L-1, NO GRAY BORDER (Melanikus, 2026-11-15: "no gray border, we render as much as the window has to render, the buttons/menus just have a
// gray background"; the panels are "over the view, when open"). The level's view covers the whole of the editor's window. The menu bar, its
// drop-downs and the status line are drawn on top of it, on gray only behind themselves. The object list and the field panel are drawn over
// the level only while they are OPEN: the field panel opens when something is selected, the list from the View menu's Object list, and Esc
// closes the one opened last. They share the left column below the bar (HostFrame_ShareTheColumn). Everything is added to the game's own
// frame, after the level and before the frame is finished (LevelView_Draw), so it is in the shown frame and in every picture. A click goes to
// the topmost panel under it first, and reaches the level only outside them all. (Added 2026-11-15 by Melanikus (Dietrich), L-1.)

static void ToggleTheObjectList()
{
	listOpenedAt = listOpenedAt ? 0 : ++openClock;
}

// Esc: the panel opened last closes, and nothing else changes
static void CloseTheTopPanel()
{
	if (fieldsOpenedAt > listOpenedAt)
	{
		fieldsOpenedAt = 0;
	}
	else
	{
		listOpenedAt = 0;
	}
}

// Whether a press at a place of the window is on one of the panels shown this frame, and so is theirs and never the level's
static bool OnAPanel(int32_t x, int32_t y)
{
	return host::ToolButtons_At(toolBoxes, toolPlaced, x, y) >= 0 || host::ToolButtons_At(panelBoxes, panelPlaced, x, y) >= 0
		|| ui::BoxHolds(hitBar, x, y) || ui::BoxHolds(hitLower[0], x, y) || ui::BoxHolds(hitLower[1], x, y) || ui::BoxHolds(hitLower[2], x, y)
		|| ui::BoxHolds(hitList, x, y) || ui::BoxHolds(hitFields, x, y) || ui::BoxHolds(hitStatus, x, y);
}

// THE SCREEN SELF-CHECK'S PATCH (-picture, F3): the small box of the screen picture that has to show a colour the editor knows it drew on this
// frame, or the picture isn't the editor's window. It has to be part of a panel that IS drawn on this frame, and inteng draws few of them:
// - the status line, when it is drawn: its left margin, before the first letter, all of the line's height: the panels' own grey (GrayBehind);
// - else the menu bar, when it shows: its right end, past every menu title: the bar's blue (inteng's look, kMenuBlueColour);
// - else none. The bar is hidden until the pointer is at the top edge or Control is held, and inteng draws no status line on some screens
//   (Track Editing while a track is edited, the Shape Chooser, Hierarchy, Module Linking and others) or when there are no words to say. Then
//   nothing on the frame is known to be the editor's, so the check can't be made: where is nullptr, and the run says so instead of failing.
// The bar's right end alone was the patch until 2026-12-19; with the bar hidden it held the level or the sky, so every shown run failed.
// The box is in the window's pixels, as the picture is (the panels are laid out in the editor's own: text_scale.h).
struct ScreenCheckPatch
{
	ui::Box box;
	uint32_t colour;
	char const *where;   // "the status line", "the menu bar", or nullptr when no panel is drawn on this frame
};

static ScreenCheckPatch ScreenCheck_Patch()
{
	ScreenCheckPatch patch = { ui::Box{ 0, 0, 0, 0 }, kPanelPassBackground, nullptr };
	ui::Box own = { 0, 0, 0, 0 };

	if (hitStatus.width > host::kPaintMarginAcross && hitStatus.height > 0)
	{
		own = ui::Box{ hitStatus.x, hitStatus.y, host::kPaintMarginAcross, hitStatus.height };
		patch.where = "the status line";
	}
	else if (barVisible && hitBar.width > 10 && hitBar.height > 12)
	{
		own = ui::Box{ hitBar.x + hitBar.width - 10, hitBar.y + 4, 8, 8 };
		patch.colour = host::kMenuBlueColour;
		patch.where = "the menu bar";
	}

	if (patch.where)
	{
		host::TextScale_BoxToWindow(own.x, own.y, own.width, own.height, &patch.box.x, &patch.box.y, &patch.box.width, &patch.box.height);
	}

	return patch;
}

// A plain gray box behind something, as one box for the panels' pass
host::PaintBox GrayBehind(int32_t x, int32_t y, int32_t width, int32_t height)
{
	host::PaintBox const box = { x, y, width, height, kPanelPassBackground };
	return box;
}

// ---- THE PROMPTS (M-1, object placement: inteng's Find and Move relative, and the editor's Name object) ----
// A prompt is a line typed over the level: its words, what was typed so far and a hint, on gray, and nothing else takes a key or a press until
// Enter answers it or Esc cancels it. What is typed is from a person, so it is checked as hostile: letters 32 to 126 only, at most 63. The
// answers go through object_place_edit.h, which holds every limit. (Added 2026-11-15 by Melanikus (Dietrich), M-1.)

// What a prompt's status line says, in the buffer the status line reads from
void Answer(const std::string &words)
{
	_snprintf_s(answerWords, sizeof(answerWords), _TRUNCATE, "%s", host::PanelPaint_SafeText(words).c_str());
	statusWords = answerWords;
}

// Hierarchy mode (Construction > Mode > Hierarchy, 0xcf; inteng's state 0xc, FUN_004889d0 is its command switch; p11-shape-handlers.md sections 59 to 63, hierarchy_mode.h).
// WHAT IS DONE: the screen is a mode of its own: entering it clears the mode's state, and its items run by inteng's command numbers (hierarchy_mode.h lists them): select a
// hierarchy, sequence or shape set collection, Copy Hierarchy, the collection commands, Add to / Remove from Collection, the platform speed, angle and switch. Each one that
// changes the level rebuilds it through the game's loader (hierarchy_edit.h) and says so on the status line. The other items stay [wip].
// NAMED DEVIATIONS: (1) inteng draws the selected hierarchy in a view of its own; here nothing is drawn for it. (2) inteng's choosers are lists you click; here the list is shown
// over the level and the choice is typed (its number, or part of its name). (3) Hierarchy names are 1 to 255 plain letters.
bool IsTheHierarchyScreen(size_t screen)
{
	return screen < host::kIntengScreenCount && strcmp(host::kIntengScreens[screen].name, "Hierarchy") == 0;
}

static bool IsTheTrackScreen(size_t screen)
{
	return screen < host::kIntengScreenCount && strcmp(host::kIntengScreens[screen].name, "Track Editing") == 0;
}

// The bars show another page (inteng's menu method +0x18), made again for the window's width
static bool ShowBarPage(int page)
{
	EditorBar_SetPage(page);

	if (!LoadTheMenus())
	{
		LogString("menus: the bars of page " + std::to_string(page) + " of screen " + std::to_string(barScreen) + " couldn't be made, so the editor closed");
		running = false;
		bRunning = false;
		return false;
	}

	return true;
}

static void ShowTrackPageAfter(int32_t command)
{
	int const next = host::TrackPages_After(EditorBar_Page(), command);

	if (next >= 0 && next != EditorBar_Page())
	{
		ShowBarPage(next);
	}
}

static void HarnessShowPage(int page)
{
	ShowBarPage(page);
	harnessScenarioAsked = true;
}


// The selected object's ID, when an object is selected
bool SelectedObjectId(uint8_t *id)
{
	host::Selected const selected = host::Selection_Get();

	if (selected.kind != host::SelectedKind::Object)
	{
		return false;
	}

	memcpy(id, selected.objectId, host::kSelectionIdBytes);
	return true;
}

// The object Light Sourcing's Edge > Soft works on: the selected object, or the module picked in Select Object mode (a module is an object of the file too, found by its name and place)
bool SelectedObjectOrModuleId(uint8_t *id)
{
	if (SelectedObjectId(id))
	{
		return true;
	}

	host::Selected const selected = host::Selection_Get();
	std::string name;
	int32_t world[3];
	OpenLevelFile *const open = LevelObjects_OpenForEdit();

	return selected.kind == host::SelectedKind::Module && open && open->Level() && LevelView_ModuleSite(selected.moduleIndex, &name, world) &&
		host::ModuleObjectBySite(open->Level(), name.c_str(), world, local_scale > 0.0 ? local_scale : 1.0, id);
}

std::string HexOf(const uint8_t *id)
{
	char hex[17];

	for (int i = 0; i < 8; i++)
	{
		_snprintf_s(hex + 2 * i, 3, _TRUNCATE, "%02X", (unsigned)id[i]);
	}

	return std::string(hex, 16);
}


// Adjacent Modules, Find Not Done (inteng's FUN_00404a20, command 0x68): the modules that have no adjacent modules. inteng says "All modules have
// adjacent modules" when there are none, and otherwise lists them in a chooser titled "Modules without adjacent modules". Here the status line
// says how many there are and names the one now selected, and each press goes on to the next (the UI is ours, what is listed is inteng's).
// matches FUN_00404a20 (menu-reads-1-full.txt:7332-7420). Its first step, FUN_00404040, writes the CURRENT module's list back, and does nothing while
// no module is current (DAT_005c3868 < 0), which is always so until Set Current is built. (Added 2026-11-15 by Melanikus (Drake).)
static void FindNotDoneAfterTheWrite();

static void FindNotDoneAdjacent()
{
	// FUN_00404a20 0x68 calls the write-back first (FUN_00404040): a module made adjacent just now counts. Its questions come first (AD-6a); the scan once they are answered
	WriteTheAdjacentListThen([](bool ok)
	{
		if (ok)
		{
			FindNotDoneAfterTheWrite();
		}
	}, true);   // the list stays changed (AD-6a-2)
}

static void FindNotDoneAfterTheWrite()
{
	static size_t next = 0;
	std::vector<host::ModuleWithoutAdjacency> none;

	if (!LevelObjects_Level())
	{
		Answer("No level is held to work on");
		return;
	}

	host::FindModulesWithoutAdjacency(LevelObjects_Level(), &none);
	(void)next;

	// FUN_00404a20 0x404f09-0x4052e4: none: the message "All modules have adjacent modules"; else the LIST dialog "Modules without adjacent modules" (rows shown sorted), and on a row: the view goes to the module's place, the current module's list is let go of,
	// the module becomes the current one with its own list loaded (FUN_004045b0), its pick cleared
	if (none.empty())
	{
		DialogMessage("All modules have adjacent modules");
		return;
	}

	std::vector<std::string> rows;

	for (host::ModuleWithoutAdjacency const &one : none)
	{
		rows.push_back(one.name);
	}

	DialogList("Modules without adjacent modules", rows, [none](int32_t choice)
	{
		if (choice < 0 || (size_t)choice >= none.size())
		{
			return;
		}

		host::Selected picked = {};

		picked.kind = host::SelectedKind::Object;
		memcpy(picked.objectId, none[(size_t)choice].id, host::kSelectionIdBytes);
		host::Selection_Set(picked);

		host::FoundObject where;

		if (theCamera && host::ObjectEdit_Find(LevelObjects_Level(), editedLevel, HexOf(none[(size_t)choice].id).c_str(), &where))
		{
			theCamera->x = (int)(where.x * local_scale);
			theCamera->y = (int)(where.y * local_scale);
			theCamera->z = (int)(where.z * local_scale);
			FlyCamera_Hold(theCamera);
		}

		AdjacentMakeCurrentFromList();   // no second write (AD-6a-2)
	});
}


// Adjacent Modules, Misc, Recalculate Entry Points (inteng's FUN_00403d50, menu-reads-2.txt:60-194): every entry of every module's adjacent-module
// list is worked out again (entry_recalc.h: the data side, as inteng's FUN_00402ae0 does it, AI groups included) and written into the level.
// For each pair that doesn't touch inteng asks "Warning adjacent modules don't touch\nFrom %s To %s\nWould you like to delete the adjacency?"
// (0x5c38b4, FUN_00474a40: Yes / No): Yes takes THAT entry out and the run goes on (FUN_00403d50 0x403f9f, 0x403fd4: FUN_00429820), No works it out
// as any other; an entry naming no object of the level is taken out without a word (0x403fb5-0x403fd4). Ours works the whole run out first, asks
// the questions in the run's order, then writes it all (NAMED: inteng works each entry out after the answers before it; an answer takes out one
// entry only, so a later one comes out the same unless its AI group reads that list). inteng says "Entry points calculated" (0x5c39c8) and, once
// the box is closed, WRITES THE LEVEL FILE (FUN_004719e0(DAT_0060801c, 0) at 0x4054a6, whether anything changed or not): ours saves there too
// (SaveAtIntengsPoint), and the status line carries the save's words. (Added 2026-11-15 by Melanikus (Drake). The save added 2026-11-17 by
// Melanikus (Dietrich), AD-1; the questions and the taking out, AD-2 / AD-5 of reassess/adjacent-closeout-dietrich.md.)
// FUN_00403d50 has three callers, and each goes on its own way once the run is done (AD-6): Adjacent's Recalculate Entry Points (0x405474: the box, then the save),
// Module Linking's Exit + New / All Adjacencies (FUN_004c5a30 0x4c603a: the save, no box) and Waypoint's Recalculate all (FUN_00583d00 0x583fee: the markers made
// again, no save). So the run is started by StartEntryRecalc (editor_shared.h) with what comes after it (done, given the run's words once all is written).
struct EntryRecalcRun
{
	std::vector<host::EntryChange> changes;
	std::vector<host::EntryDelete> deletes;   // the entries naming no object of the level (AD-5)
	std::vector<size_t> asks;                 // the changes whose modules don't touch, in the run's order
	std::vector<bool> takeOut;                // per change: the mapper answered Yes
	host::EntryRecalcCounts counts;
	unsigned generation;                      // the level's swap count when the run was worked out: the chunks it names are still the level's
	std::string who;                          // the command, for the words when the run cannot be written
	std::function<void(std::string const &)> done;   // the caller's way on, with the run's words (AD-6)
};

static void RecalculateEntryPointsFinish(std::shared_ptr<EntryRecalcRun> const &run)
{
	OpenLevelFile *const open = LevelObjects_OpenForEdit();

	if (!open || !LevelObjects_Level() || open->Generation() != run->generation)
	{
		Answer(run->who + ": the level changed while it asked; nothing was written");
		return;
	}

	std::vector<host::EntryChange> write;
	std::vector<host::EntryDelete> drop = run->deletes;
	size_t answeredYes = 0;

	for (size_t i = 0; i < run->changes.size(); i++)
	{
		host::EntryChange const &change = run->changes[i];

		if (run->takeOut[i])
		{
			host::EntryDelete const one = { change.adjacency, change.mainIndex, change.adjacentIndex, change.entry };

			drop.push_back(one);
			answeredYes++;
		}
		else if (!change.keep)
		{
			write.push_back(change);
		}
	}

	size_t refused = 0;
	size_t written = 0;
	size_t deleted = 0;

	{
		host::LevelStore store(open);

		written = host::ApplyEntryRecalc(&store, write, &refused);   // in place, before the image is made again for the deletions
	}

	host::AdjacentWriteResult const dropped = host::DeleteAdjacencyEntries(open, drop, &deleted);

	if (deleted > 0)
	{
		LoadTheObjectListAgain();   // the deletions made a new image: the object list is read from it again
	}

	std::string words = "Entry points calculated: " + std::to_string(run->counts.recalculated) + " worked out, " + std::to_string(written) + " changed";

	if (refused > 0)
	{
		words += ", " + std::to_string(refused) + " could not be written";
	}

	if (run->counts.notTouching > 0)
	{
		words += ", " + std::to_string(run->counts.notTouching) + " pairs of modules do not touch (" + std::to_string(answeredYes) + " taken out)";
	}

	if (run->counts.noObject > 0)
	{
		words += ", " + std::to_string(run->counts.noObject) + " naming no module taken out";
	}

	if (run->counts.failedToPlace > 0)
	{
		words += ", " + std::to_string(run->counts.failedToPlace) + " failed to place in the adjacent module";
	}

	if (dropped != host::AdjacentWriteResult::Done || deleted != drop.size())
	{
		words += ", " + std::to_string(drop.size() - deleted) + " could not be taken out";
	}

	if (run->done)
	{
		run->done(words);
	}
}

// FUN_00402ae0 0x4036c9-0x403730 (AD-7): when the worked-out point lies in no member of the adjacent list, the one-button box "Failed to placed entrypoint in adjacent
// module\nFrom %s To %s" (0x5c3874, inteng's own spelling; FUN_00474030 + FUN_0057c800, its answer not read); the point is written all the same (it returns 1)
static void RecalculateEntryPointsAsk(std::shared_ptr<EntryRecalcRun> const &run, size_t k);

static void RecalculateEntryPointsFailedBox(std::shared_ptr<EntryRecalcRun> const &run, size_t k)
{
	host::EntryChange const &pair = run->changes[run->asks[k]];

	DialogMessage("Failed to placed entrypoint in adjacent module\nFrom " + pair.mainName + " To " + pair.adjacentName, [run, k]()
	{
		RecalculateEntryPointsAsk(run, k + 1);
	});
}

// One pair a step, in the run's order: the question for a pair that doesn't touch (0x4032a7: sprintf of 0x5c38b4 with the two modules' names, FUN_00474a40 + FUN_0057c800(100, 100)),
// a Yes (3) taking that entry out (FUN_00402ae0 returns 0 at 0x403448, before the Failed box); then, unless the answer was Yes, the Failed box for a pair that failed to place
// (the two are not exclusive: a No can be followed by the box for the same pair). After the last, the run is written.
static void RecalculateEntryPointsAsk(std::shared_ptr<EntryRecalcRun> const &run, size_t k)
{
	if (k >= run->asks.size())
	{
		RecalculateEntryPointsFinish(run);
		return;
	}

	host::EntryChange const &pair = run->changes[run->asks[k]];

	if (!pair.notTouching)
	{
		RecalculateEntryPointsFailedBox(run, k);   // only the Failed box for this pair
		return;
	}

	DialogConfirm("Warning adjacent modules don't touch\nFrom " + pair.mainName + " To " + pair.adjacentName + "\nWould you like to delete the adjacency?", [run, k](bool yes)
	{
		run->takeOut[run->asks[k]] = yes;

		if (!yes && run->changes[run->asks[k]].failedToPlace)
		{
			RecalculateEntryPointsFailedBox(run, k);
			return;
		}

		RecalculateEntryPointsAsk(run, k + 1);
	});
}

bool StartEntryRecalc(std::string const &who, std::function<void(std::string const &)> const &done, int32_t onlyModule)
{
	OpenLevelFile *const open = LevelObjects_OpenForEdit();

	if (!open || !LevelObjects_Level())
	{
		Answer("No level is held to work on");
		return false;
	}

	std::shared_ptr<EntryRecalcRun> const run = std::make_shared<EntryRecalcRun>();
	host::LevelStore store(open);

	if (!host::PlanEntryRecalc(LevelObjects_Level(), &store, &run->changes, &run->counts, &run->deletes, onlyModule))
	{
		Answer(who + ": the entry points could not be worked out");
		return false;
	}

	run->generation = open->Generation();
	run->takeOut.assign(run->changes.size(), false);
	run->who = who;
	run->done = done;

	for (size_t i = 0; i < run->changes.size(); i++)
	{
		if (run->changes[i].notTouching || run->changes[i].failedToPlace)
		{
			run->asks.push_back(i);   // a step: the question, the Failed box (AD-7), or both
		}
	}

	RecalculateEntryPointsAsk(run, 0);
	return true;
}

static void RecalculateEntryPoints()
{
	StartEntryRecalc("Recalculate Entry Points", [](std::string const &words)
	{
		Answer(words);

		// FUN_00404a20 0x405479-0x4054a6: the message box after the work; when it is closed, the level file is written (0x4054a6)
		DialogMessage("Entry points calculated", [words]()
		{
			const std::string saved = SaveAtIntengsPoint();   // const first: Snyk Code's parser skips the whole file on "std::string const" in a lambda given to a call

			Answer(words + "; " + saved);
		});
	});
}


// ---- MODULE LINKING (P5): the current module and its links, exactly as inteng's Module Linking does (FUN_004c1a90, menu-reads-1-full.txt:8409-8940) ----
// inteng keeps the current module's links as a tree in memory (module_links.h) and writes them into the level only when another module is made
// current (FUN_004c10c0's write, here WriteTheLinks): the module's VMDARRAY is rebuilt from the tree when the tree was changed and has at least one
// link. Its list of picked modules is the selection set here (selection.h: Shift+click adds), in the order they were picked. (Added 2026-11-15 by
// Melanikus (Drake), P5.)
std::unique_ptr<host::LinkTree> linkTree;

// For the harness's state line only (the bot reads it, the screen does not show it): the current module's tree, "none" or "module M changed C links N"
static std::string LinkTreeStateWords()
{
	if (!linkTree)
	{
		return "none";
	}

	return "module " + std::to_string(linkTree->RootModule()) + " changed " + std::to_string(linkTree->Changed() ? 1 : 0) + " links " + std::to_string((unsigned long long)linkTree->Count());
}

// MODULE LINKING'S PICKS (inteng's list DAT_00704320, DAT_00704324 how many; row ML-M-61 of module-linking-map-dietrich.md): the modules' object indexes in pick order, changed only by its clicks
// (LinkClick) and let go of by the link commands that let them go (LinkPicksLetGo). Each is drawn 0x7f007f over the tree's colours (FUN_004c17a0 paints the picks last).
std::vector<int32_t> linkPicks;

void LinkPicksLetGo()
{
	linkPicks.clear();
	host::Selection_Clear();
}

// A click on Module Linking (FUN_004c3760): the module it found (none: NOTHING happens, 0x4c3842 / 0x4c37ed). With the Delete key held (FUN_004c3880) the module is taken off the picks;
// else FUN_004c0cb0(module, Shift): without Shift every pick is let go and the module is the one pick; with Shift it is added at the end unless it is picked already (then nothing).
void LinkClick(host::PickReport const &used, bool shift, bool held)
{
	OpenLevelFile *const open = LevelObjects_OpenForEdit();
	uint8_t id[8];
	int32_t index = -1;

	if (!open || !open->Level())
	{
		return;
	}

	// The module under the pointer (inteng's FUN_00559720 gives the module record whatever it holds). A module the game gave a STRATEGY (a door, a lift) is picked as an Object by its
	// strategy's ID (pick_game.cpp: the block's SBname), which is the module object's own ID: it is that module. (Until 2026-11-16 only a plain module was taken here, so since e6ef0b4
	// a door could not be picked at all: Melanikus, "I can't select the doors to open/close branch anymore".)
	if (used.found == host::PickFound::Module)
	{
		if (!ModuleObject(open, used.moduleIndex, id) || !host::ModuleIndexOfId(open->Level(), id, &index))
		{
			return;
		}
	}
	else if (used.found == host::PickFound::Object)
	{
		memcpy(id, used.objectId, 8);

		if (!host::ModuleIndexOfId(open->Level(), id, &index))
		{
			return;   // a placed object, not a module: Module Linking picks modules only
		}
	}
	else
	{
		return;
	}

	const std::vector<int32_t>::iterator at = std::find(linkPicks.begin(), linkPicks.end(), index);

	if (held)
	{
		if (at != linkPicks.end())
		{
			linkPicks.erase(at);
		}

		host::Selection_Clear();
		return;
	}

	if (!shift)
	{
		linkPicks.clear();
		linkPicks.push_back(index);
	}
	else if (at == linkPicks.end())
	{
		linkPicks.push_back(index);
	}

	statusWords = host::Selection_UsePick(used);   // the module clicked is the selection too (the field panel, the harness's "selection")
}

// The picked modules, as object indexes, in pick order; an object that is not a module is not one. On Module Linking: its own list (linkPicks).
std::vector<int32_t> PickedModules()
{
	if (OnModuleLinkingScreen())
	{
		return linkPicks;
	}

	std::vector<int32_t> picked;

	for (size_t i = 0; i < host::Selection_SetCount(); i++)
	{
		uint8_t id[host::kSelectionIdBytes];
		int32_t index = 0;

		if (host::Selection_SetMember(i, id) && host::ModuleIndexOfId(LevelObjects_Level(), id, &index))
		{
			picked.push_back(index);
		}
	}

	// A plain click on a module picks it by the GAME's module number (the selection's kind Module), which the set above never holds: its object's place in the file joins the list, as the click means.
	// (Found by the Module Linking scenario: a click then Base > Set Current said "pick a module first" every time.)
	host::Selected const clicked = host::Selection_Get();
	OpenLevelFile *const open = LevelObjects_OpenForEdit();

	if (clicked.kind == host::SelectedKind::Module && open && open->Level())
	{
		uint8_t id[8];
		int32_t index = -1;

		if (ModuleObject(open, clicked.moduleIndex, id) && host::ModuleIndexOfId(open->Level(), id, &index) && std::find(picked.begin(), picked.end(), index) == picked.end())
		{
			picked.insert(picked.begin(), index);
		}
	}

	return picked;
}

// ---- ACOUSTIC MODE (reassess/object-placement.md section 2, AC-1 .. AC-9; the data side is acoustic_mode.h). inteng's is Object Placement's menu page 7 with
// DAT_008f4f30 = 1, so that FUN_004d9af0 runs only FUN_004f57b0 each frame; here it is the screen "Acoustic", entered by Mode > Acoustic Mode (0x10) and left by its
// Mode > Exit (0xa) for Object Placement. Its bar is inteng's page 7 (menu-status.json's Acoustic stand-in: Mode, Module, Default).
int32_t GameModuleOfNumber(int32_t number);


// The MODULE a pick found, by its object's ID (0x4f581e-0x4f5838: a block with a rif object whose definition is not a placed one, flag 0x400); anything else: false
static bool AcousticModuleOfPick(host::PickReport const &used, uint8_t id[8])
{
	OpenLevelFile *const open = LevelObjects_OpenForEdit();
	int32_t index = -1;

	if (!open || !open->Level())
	{
		return false;
	}

	if (used.found == host::PickFound::Module)
	{
		return ModuleObject(open, used.moduleIndex, id) && host::ModuleIndexOfId(open->Level(), id, &index);
	}

	if (used.found == host::PickFound::Object)
	{
		memcpy(id, used.objectId, 8);
		return host::ModuleIndexOfId(open->Level(), id, &index);   // a module the game gave a strategy (a door) is picked as an object; a placed object is no module
	}

	return false;
}

// AC-1 (FUN_004f5620): a flying current object stops flying and none is current; the picks start empty
static void AcousticEnter()
{
	if (flyOn)
	{
		PlacementFlyStop();
	}

	host::Selection_Clear();
	specialMode.haveCurrent = false;
	placedHierarchyCurrent = -1;
	acousticPicks.clear();
	acousticPointerOn = false;
}

// AC-8 (FUN_004f56c0) and any other way out: every pick let go of, its red with it
static void AcousticLeave()
{
	acousticPicks.clear();
	acousticPointerOn = false;
}

// AC-2, a LEFT press on the view (FUN_004f57b0 0x4f57fe-0x4f5a7b): the module under the pointer; without Shift it is added at the end when it is not picked yet (and drawn red),
// with Shift it is taken out of the list (its red cleared); anything that is not a module: nothing
static void AcousticClick(host::PickReport const &used, bool shift)
{
	std::array<uint8_t, 8> id;

	if (!AcousticModuleOfPick(used, id.data()))
	{
		return;
	}

	const std::vector<std::array<uint8_t, 8>>::iterator at = std::find(acousticPicks.begin(), acousticPicks.end(), id);

	if (shift)
	{
		if (at != acousticPicks.end())
		{
			acousticPicks.erase(at);
		}
	}
	else if (at == acousticPicks.end())
	{
		acousticPicks.push_back(id);
	}
}

// The module under the pointer, picked again every frame (FUN_004f57b0 0x4f5bd6: FUN_00559720 at the pointer), for the frame's lines
static void AcousticPointerFrame(int32_t viewWidth, int32_t viewHeight)
{
	acousticPointerOn = acousticPointerX >= 0 && acousticPointerY >= 0 && AcousticModuleOfPick(PickGame_AtClick(acousticPointerX, acousticPointerY, viewWidth, viewHeight), acousticPointerId);
}

// AC-9: the mode's text, at x 16 from y 32 (rows of 16)
void AcousticTextLines(std::vector<HierarchyTextLine> *out)
{
	std::vector<host::AcousticLine> lines;

	out->clear();
	host::Acoustic_FrameLines(LevelObjects_OpenForEdit(), acousticPointerOn ? acousticPointerId : nullptr, &lines);

	for (host::AcousticLine const &line : lines)
	{
		out->push_back({ line.x, line.y / 16, line.words });
	}
}

// FUN_004747f0's start text for a number (0x4749e5): "%f", the zeros at its end taken off, then a point left alone
static std::string AcousticShown(float value)
{
	char shown[64];

	_snprintf_s(shown, sizeof(shown), _TRUNCATE, "%f", (double)value);

	if (strchr(shown, '.'))
	{
		size_t length = strlen(shown);

		while (length > 0 && shown[length - 1] == '0')
		{
			shown[--length] = 0;
		}

		if (length > 0 && shown[length - 1] == '.')
		{
			shown[--length] = 0;
		}
	}

	return shown;
}

// The window's answer read as FUN_00474a10 reads it (sscanf "%f" of the edit's text). INTENG BUG, FIXED (MAPPING-ORDERS section 15): its float is never set before the
// sscanf (0x474a10 PUSH ECX keeps the window's own address there), so a text that is no number gave that address's bits as the reverb; here such a text changes nothing
static bool AcousticTyped(std::string const &typed, float *value)
{
	return sscanf_s(typed.c_str(), "%f", value) == 1;
}

// After a write: a level swapped for a new one (a record made) has its object list made again; a refusal is said
static void AcousticAfter(host::AcousticResult result, unsigned generationBefore)
{
	OpenLevelFile *const open = LevelObjects_OpenForEdit();

	if (open && open->Generation() != generationBefore)
	{
		LoadTheObjectListAgain();
	}

	if (result != host::AcousticResult::Done)
	{
		Answer(std::string("Acoustic Mode: ") + host::AcousticWords(result));
	}
}

static void AcousticSetPicked(host::AcousticField field, int32_t type, float reverb, bool make)
{
	OpenLevelFile *const open = LevelObjects_OpenForEdit();

	if (!open || acousticPicks.empty())
	{
		return;
	}

	unsigned const before = open->Generation();

	AcousticAfter(host::Acoustic_SetModules(open, acousticPicks, field, type, reverb, make, nullptr), before);
}

static void AcousticSetLevel(host::AcousticField field, int32_t type, float reverb)
{
	OpenLevelFile *const open = LevelObjects_OpenForEdit();

	if (!open)
	{
		return;
	}

	unsigned const before = open->Generation();

	AcousticAfter(host::Acoustic_SetLevel(open, field, type, reverb), before);
}

// The 26 names in their order: the list dialog shows them sorted, and answers with a name's place here, which is its type (FUN_004f5cf0's second list, 0..25)
static std::vector<std::string> AcousticTypeRows()
{
	std::vector<std::string> rows;

	for (int32_t type = 0; type < host::kAcousticTypeCount; type++)
	{
		rows.push_back(host::AcousticTypeName(type));
	}

	return rows;
}

// AC-3 .. AC-7: the items of the Module and Default menus (Exit is the screen change, in the frame)
static void AcousticCommand(int32_t command)
{
	OpenLevelFile *const open = LevelObjects_OpenForEdit();

	if (!open || !open->Level())
	{
		return;
	}

	switch (command)
	{
	case 0xbb8:
		// Module > Acoustic type (FUN_004f5cf0): only with picked modules; the list "Select Module Acoustics Type" (0x5e95bc); a pick: every picked module's record (made when missing)
		if (!acousticPicks.empty())
		{
			DialogList("Select Module Acoustics Type", AcousticTypeRows(), [](int32_t place)
			{
				if (place >= 0 && place < host::kAcousticTypeCount)
				{
					AcousticSetPicked(host::AcousticField::Type, place, 0.0f, true);
				}
			});
		}

		break;
	case 0xbb9:
		// Module > Reverb (FUN_004f63a0): only with picked modules; the number window starts at the first picked record's reverb that is not -1.0, else 2.0
		if (!acousticPicks.empty())
		{
			DialogLine(std::string(), "Select reverb for module (>1 = default reverb)", AcousticShown(host::Acoustic_ModuleReverbStart(open, acousticPicks)), 200, 0x12, [](std::string const &typed)
			{
				float value = 0.0f;

				if (AcousticTyped(typed, &value))
				{
					AcousticSetPicked(host::AcousticField::Reverb, 0, host::AcousticReverbKept(value), true);
				}
			});
		}

		break;
	case 0xbba:
		// Module > Set To Default Acoustic Type (0x4f58b8): each picked module that HAS a record, type -1; none is made
		AcousticSetPicked(host::AcousticField::Type, -1, 0.0f, false);
		break;
	case 0xbbb:
		// Module > Set To Default Reverb (0x4f592f): each picked module that has a record, reverb -1.0
		AcousticSetPicked(host::AcousticField::Reverb, 0, -1.0f, false);
		break;
	case 0xbbc:
		// Default > Acoustic type (FUN_004f6010): the list "Select Environment Acoustics Type" (0x5e95dc); a pick: the level's record (made when missing)
		DialogList("Select Environment Acoustics Type", AcousticTypeRows(), [](int32_t place)
		{
			if (place >= 0 && place < host::kAcousticTypeCount)
			{
				AcousticSetLevel(host::AcousticField::Type, place, 0.0f);
			}
		});
		break;
	case 0xbbd:
	{
		// Default > Reverb (FUN_004f6560): the level's record made when missing BEFORE the window (0x4f657e), then the window at its reverb; Ok writes the kept number
		unsigned const before = open->Generation();
		host::AcousticResult const made = host::Acoustic_MakeLevelRecord(open);
		host::AcousticRecord record;

		AcousticAfter(made, before);

		if (made != host::AcousticResult::Done || !host::Acoustic_LevelRecord(LevelObjects_OpenForEdit(), &record))
		{
			break;
		}

		DialogLine(std::string(), "Select reverb for environment (>1 = default reverb)", AcousticShown(record.reverb), 200, 0x12, [](std::string const &typed)
		{
			float value = 0.0f;

			if (AcousticTyped(typed, &value))
			{
				AcousticSetLevel(host::AcousticField::Reverb, 0, host::AcousticReverbKept(value));
			}
		});
		break;
	}
	default:
		break;
	}
}

// FUN_004c10c0's write (0x4c10e2-0x4c1430, menu-reads-4.txt) and Set Current's (FUN_004c1a90 0x4c2377-0x4c26a3, row ML-M-19): when the tree was changed and has a link, the current
// module's VMDARRAY is rebuilt from it and the object's module flag (0x200) goes in (0x4c13b0 / 0x4c2611); when it was changed and has NO link, ONLY the flag comes out (0x4c1410 /
// 0x4c267d): the old VMDARRAY is LEFT, as inteng leaves it (Bishop's ruling 2026-11-16, rule 10b: the earlier named deviation that destroyed it is gone), so a module made current again
// loads its old links. Gives false when that was needed and could not be done (the level is then as it was). The level is swapped for a new one, so what was made of the old one is made again.
bool WriteTheLinks()
{
	if (!linkTree || !linkTree->Changed())
	{
		return true;
	}

	OpenLevelFile *const open = LevelObjects_OpenForEdit();
	uint8_t id[host::kSelectionIdBytes];

	if (!open || !host::ModuleIdOfIndex(LevelObjects_Level(), linkTree->RootModule(), id))
	{
		return false;
	}

	if (!linkTree->HasLinks())
	{
		// inteng takes the flag out and leaves the old VMDARRAY (0x4c267d; a module with links and no flag): the same here (row ML-M-19)
		host::BaseObjectResult const flagged = host::SetModuleObjectFlag(open, id, false);

		if (flagged != host::BaseObjectResult::Done)
		{
			Answer(std::string("Module flag not changed: ") + host::BaseObjectWords(flagged));
			return false;
		}

		linkTree->ClearChanged();
		return true;
	}

	std::vector<host::LinkItem> const items = linkTree->Flatten();
	std::vector<host::ModuleLinkItem> written;

	for (host::LinkItem const &item : items)
	{
		host::ModuleLinkItem const one = { item.objectIndex, item.branchNo, item.flags, item.spare };

		written.push_back(one);
	}

	host::ObjectEditResult const result = host::SetModuleLinks(open, id, written.data(), written.size());

	if (result != host::ObjectEditResult::Done)
	{
		Answer(std::string("Module links not written: ") + host::ObjectEditWords(result));
		return false;
	}

	// the module flag goes in after the new chunk (the level was swapped: the ID names the object in the new one)
	host::BaseObjectResult const flagged = host::SetModuleObjectFlag(open, id, true);

	if (flagged != host::BaseObjectResult::Done)
	{
		Answer(std::string("Module links written, module flag not set: ") + host::BaseObjectWords(flagged));
	}

	linkTree->ClearChanged();
	LoadTheObjectListAgain();
	return true;
}

// ---- Object Placement's Alt Locations items (inteng's &Alt Locations, P9): the list of one object's other places, and what each item does to it ----
// The rules are model::AltLocations_* (alt_locations.h: Add new FUN_004df820, Delete Current FUN_004df6b0, Next FUN_004df8c0, Prev FUN_004df990, Change
// shown location FUN_004dfb90, Assign Group Number FUN_004dfa60); the list is read from and written to the object's ALTLOCAT through the edit store
// (alt_locations_edit.h), and the object's place and turn are the current location's after Delete, Next and Prev, as FUN_004dfae0 does. The editor's
// current number for an object lives here, as inteng's lived in its object. NAMED GAPS: inteng's Add new only works for the object kinds 0, 1, 2, 3 and 7
// (FUN_004df820 :8141): here any object does; the object's turn is the file's four floats, not inteng's matrix. (Added 2026-11-15 by Melanikus (Frost).)
static std::map<std::string, model::AltLocations> altLists;
static std::string altWords;

static bool AltListOf(OpenLevelFile *open, uint8_t const *id, model::AltLocations **list)
{
	std::string const key = HexOf(id);
	std::map<std::string, model::AltLocations>::iterator found = altLists.find(key);

	if (found == altLists.end())
	{
		model::AltLocations loaded;
		host::AltLocationsResult const result = host::AlternateLocations_Load(open, id, &loaded);

		if (result != host::AltLocationsResult::Done)
		{
			altWords = std::string("Alt Locations: ") + host::AltLocationsWords(result);
			statusWords = altWords.c_str();
			return false;
		}

		found = altLists.insert(std::make_pair(key, loaded)).first;
	}

	*list = &found->second;
	return true;
}

// The object's list with the shown location, for Object Placement's text (OP-101), read each frame: no status words; a list that does not load is not tried again until the level changes
static model::AltLocations const *PlacementAltShown(OpenLevelFile *open, uint8_t const *id)
{
	static std::string failedKey;
	static unsigned failedFor = 0;
	std::string const key = HexOf(id);
	const std::map<std::string, model::AltLocations>::const_iterator found = altLists.find(key);

	if (found != altLists.end())
	{
		return &found->second;
	}

	if (!open || (key == failedKey && failedFor == open->Generation()))
	{
		return nullptr;
	}

	model::AltLocations loaded;

	if (host::AlternateLocations_Load(open, id, &loaded) != host::AltLocationsResult::Done)
	{
		failedKey = key;
		failedFor = open->Generation();
		return nullptr;
	}

	return &altLists.insert(std::make_pair(key, loaded)).first->second;
}

// Writes the list into the object's ALTLOCAT; the object list is made again from the level. Gives back whether it was written.
static bool AltSave(OpenLevelFile *open, uint8_t const *id, model::AltLocations const &list)
{
	host::AltLocationsResult const result = host::AlternateLocations_Save(open, id, list);

	if (result != host::AltLocationsResult::Done)
	{
		altWords = std::string("Alt Locations: ") + host::AltLocationsWords(result);
		statusWords = altWords.c_str();
		altLists.erase(HexOf(id));
		return false;
	}
	LoadTheObjectListAgain();
	return true;
}

std::string ModuleNameOfIndex(int32_t index)
{
	uint8_t id[host::kSelectionIdBytes];
	host::FoundObject found;

	if (host::ModuleIdOfIndex(LevelObjects_Level(), index, id) && host::ObjectEdit_Find(LevelObjects_Level(), editedLevel, HexOf(id).c_str(), &found))
	{
		return found.name;
	}

	return "module " + std::to_string(index);
}

// (CONSTRUCTION'S MODES: in construction_modes_screen.cpp)
// (THE SCREEN KEYS: in editor_screen_keys.cpp)
// (STRATEGY DATA'S SELECTION and the screens' picks and tints: in strategy_data_screen.cpp)

// ALTERNATE LOCATIONS IN THE VIEW (the owner on alpha.7, through Bishop; Vasquez 2026-11-25). What is drawn is the game's own copy of the level, made by the game's
// own loader, and for every object with two or more alternate locations that loader ROLLS which one to use (avpx object_setup.cpp, select_alternate_location: a random
// number unless QuantumObjectDieRollOveride is set). So the view drew such an object at a location picked by chance, not at the one the level shows, and an Alt
// Locations command (Next, Prev, Delete Current, Change shown location) changed only the editor's copy, so the shape stayed where it was. The level shows a location by
// putting it on the object (its OBJHEAD1 place and turn, AlternateLocations_PutOnObject), so the object's real block is put there, as the gizmo's release puts a moved one
// (LevelView_PutObjectAt; the file's units times the level's scale are the world's).
static void WorldOfFilePlace(int32_t const file[3], int32_t world[3])
{
	double const scale = local_scale > 0.0 ? local_scale : 1.0;

	for (int i = 0; i < 3; i++)
	{
		world[i] = (int32_t)floor((double)file[i] * scale + 0.5);
	}
}

static void PutTheBlockWhereTheLevelShows(uint8_t const *id, model::AltLocation const &shown)
{
	int32_t world[3];

	WorldOfFilePlace(shown.place, world);
	LevelView_PutObjectAt(id, world, shown.turn);   // an object with no block of its own in the view is left as it is (a special object's icon is drawn from the level's list)
}

// EACH FRAME, THE ROLL PUT RIGHT (acceptance-object-altloc-view-load). Putting the blocks right once after a load of the view is not enough: just after it the game
// has made no block yet, and it makes an object's block later, when the object's module comes into view, each time at the rolled place. So each frame, an object
// whose block stands on one of its OTHER locations (the roll's mark) is put on the one the level shows. A block moved any other way (Gravity, a track played, a
// drag) stands on none of its locations and is left alone. The list is made again when the level changes.
struct ShownLocation
{
	uint8_t id[8];
	int32_t world[3];                            // where the level shows it, in the world's units
	float turn[4];
	std::vector<std::array<int32_t, 3>> others;   // its other locations, where the roll may have put it
};

static std::vector<ShownLocation> shownLocations;
static OpenLevelFile *shownLocationsOpen = nullptr;   // the level, its Changes() and its Generation() the list was made for
static unsigned shownLocationsFor = 0;
static unsigned shownLocationsGeneration = 0;

static bool NearPlace(int32_t const a[3], int32_t const b[3])
{
	int32_t const kWithin = 4;   // the game's own rounding of a place from the file to the world may differ from ours by a unit or two

	return abs(a[0] - b[0]) <= kWithin && abs(a[1] - b[1]) <= kWithin && abs(a[2] - b[2]) <= kWithin;
}

void KeepTheShownLocationsInPlay()
{
	OpenLevelFile *const open = LevelObjects_OpenForEdit();

	if (!open || !open->Level())
	{
		return;
	}

	if (open != shownLocationsOpen || open->Changes() != shownLocationsFor || open->Generation() != shownLocationsGeneration)
	{
		std::vector<uint8_t> ids;

		shownLocations.clear();
		shownLocationsOpen = open;
		shownLocationsFor = open->Changes();
		shownLocationsGeneration = open->Generation();

		if (host::AlternateLocations_ObjectsWithLocations(open, &ids) == host::AltLocationsResult::Done)
		{
			for (size_t at = 0; at + 8 <= ids.size(); at += 8)
			{
				model::AltLocation shown;
				model::AltLocations list;

				// the game rolls only for two locations or more (select_alternate_location)
				if (host::AlternateLocations_ObjectNow(open, &ids[at], &shown) != host::AltLocationsResult::Done ||
				    host::AlternateLocations_Load(open, &ids[at], &list) != host::AltLocationsResult::Done || list.list.size() < 2)
				{
					continue;
				}

				ShownLocation one;

				memcpy(one.id, &ids[at], sizeof(one.id));
				WorldOfFilePlace(shown.place, one.world);
				memcpy(one.turn, shown.turn, sizeof(one.turn));

				for (model::AltLocation const &location : list.list)
				{
					std::array<int32_t, 3> other;

					WorldOfFilePlace(location.place, other.data());

					if (!NearPlace(other.data(), one.world))
					{
						one.others.push_back(other);
					}
				}

				shownLocations.push_back(one);
			}
		}
	}

	// for the harness: how many objects have two or more locations, then each, where the level shows it and where its block is drawn ("none": the view has no block for it). The count
	// comes first and the list is never cut inside an entry: at 400 characters it once hid Derelict's and Vaults-M's last three of nine. Past 64 entries the rest is counted, not listed.
	size_t const kAltLocationsListed = 64;
	std::string words = std::to_string((unsigned long long)shownLocations.size()) + " objects";
	size_t listed = 0;

	for (ShownLocation const &one : shownLocations)
	{
		int32_t drawn[3];
		bool const haveBlock = LevelView_ObjectBlockAt(one.id, drawn);

		if (haveBlock && !NearPlace(drawn, one.world))
		{
			for (std::array<int32_t, 3> const &other : one.others)
			{
				if (NearPlace(drawn, other.data()))
				{
					LevelView_PutObjectAt(one.id, one.world, one.turn);
					LevelView_ObjectBlockAt(one.id, drawn);
					break;
				}
			}
		}

		if (listed < kAltLocationsListed)
		{
			words += "|" + HexOf(one.id) + " shown " + std::to_string(one.world[0]) + " " + std::to_string(one.world[1]) + " " + std::to_string(one.world[2]) +
				" drawn " + (haveBlock ? std::to_string(drawn[0]) + " " + std::to_string(drawn[1]) + " " + std::to_string(drawn[2]) : std::string("none"));
			listed++;
		}
	}

	if (listed < shownLocations.size())
	{
		words += "|and " + std::to_string((unsigned long long)(shownLocations.size() - listed)) + " more";
	}

	StateLine_Add("altlocations", words);
}

// THE VIEW'S PLACED OBJECTS, for the harness only (ViewObjectsProbe=1 in the editor's settings file, read once at the start; acceptance-op-every-object-*): each frame, how many of the
// level's placed objects the view has no block for, and how many have one away from their place (NearPlace), each of those named with its ID: "placed <n> noblock <n> elsewhere <n>",
// then, for up to 64 of them, "|<ID> <name> none" or "|<ID> <name> at <x> <y> <z>". The owner's rule it measures: "Every object, always" (level_save.h, LevelSave_ViewFlags).
// Without the setting the field is not added: it looks every placed object up in the view each frame.
static bool viewObjectsProbe = false;

static std::string BadGuyBlocksWords(OpenLevelFile *open);   // the harness's viewbadguys field (below, where the generators' IDs are)

static void SayTheViewsPlacedObjects()
{
	OpenLevelFile *const open = viewObjectsProbe ? LevelObjects_OpenForEdit() : nullptr;

	if (!open || !open->Level())
	{
		return;
	}

	std::vector<host::ViewPlacedObject> placed;
	size_t noBlock = 0, elsewhere = 0, named = 0;
	std::string list;

	host::LevelSave_ViewsPlacedObjects(open, &placed);

	for (host::ViewPlacedObject const &one : placed)
	{
		int32_t world[3], drawn[3];

		WorldOfFilePlace(one.place, world);

		bool const haveBlock = LevelView_ObjectBlockAt(one.id, drawn);

		if (haveBlock && NearPlace(drawn, world))
		{
			continue;
		}

		(haveBlock ? elsewhere : noBlock)++;

		if (named < 64)
		{
			list += "|" + HexOf(one.id) + " " + one.name + (haveBlock ? " at " + std::to_string(drawn[0]) + " " + std::to_string(drawn[1]) + " " + std::to_string(drawn[2]) :
				std::string(" none"));
			named++;
		}
	}

	StateLine_Add("viewobjects", "placed " + std::to_string((unsigned long long)placed.size()) + " noblock " + std::to_string((unsigned long long)noBlock) + " elsewhere " +
		std::to_string((unsigned long long)elsewhere) + list);
	StateLine_Add("viewbadguys", BadGuyBlocksWords(open));
}

// A location put on the object (Next, Prev, Delete Current, Change shown location): in the level, then in the view (see above). acceptance-object-altloc-delete-,
// -next- and -showall-leaves-view
static bool AltPutOn(OpenLevelFile *open, uint8_t const *id, model::AltLocation const &location)
{
	host::AltLocationsResult const result = host::AlternateLocations_PutOnObject(open, id, location);

	if (result != host::AltLocationsResult::Done)
	{
		altWords = std::string("Alt Locations: ") + host::AltLocationsWords(result);
		statusWords = altWords.c_str();
		return false;
	}

	PutTheBlockWhereTheLevelShows(id, location);
	return true;
}

static void AltSay(char const *what, model::AltLocations const &list)
{
	altWords = std::string(what) + ": " + std::to_string((unsigned long long)list.list.size()) + " location" + (list.list.size() == 1 ? "" : "s") +
		(list.list.empty() ? std::string() : ", the shown one is " + std::to_string((unsigned long long)list.current + 1));
	statusWords = altWords.c_str();
}

// The number typed into inteng's number window (FUN_00474170) for Assign Group Number / Change shown location: a whole number; one it can't read leaves things as they were
static bool AltTypedWhole(std::string const &typed, int64_t *number)
{
	char *end = nullptr;

	errno = 0;

	long long const read = _strtoi64(typed.c_str(), &end, 10);

	if (typed.empty() || end == typed.c_str() || *end != '\0' || errno != 0)
	{
		Answer("Type a whole number");
		return false;
	}

	*number = read;
	return true;
}

static void AltLocationCommand(int32_t command)
{
	OpenLevelFile *const open = LevelObjects_OpenForEdit();
	uint8_t id[8];
	model::AltLocations *list = nullptr;
	model::AltLocation now;

	// Change shown location (all objects) (0x69, OP-38): FUN_004dfb90 needs no current object; inteng's number window (FUN_00474170: 400 x 200, the words at 18,18, the number at
	// 30,100 300 x 18 starting at 0, Ok / Cancel), then every object with locations is put at that index
	if (command == 0x69)
	{
		DialogLine(std::string(), "Select alternate location index for all objects", "0", 10, 0x12, [](std::string const &typed)
		{
			int64_t number = 0;

			if (AltTypedWhole(typed, &number))
			{
				AltChangeShown(number);
			}
		});
		return;
	}

	int64_t specialGroup = 0;   // a current special object's own items (placement_special_alt.cpp; inteng's current object DAT_008f4f3c is the special one first)

	if (command == 0x66 && SpecialAlt_CurrentGroup(&specialGroup))
	{
		DialogLine(std::string(), "Select alternate location group number\n(0 means no group)", std::to_string((long long)specialGroup), 10, 0x12, [](std::string const &typed) { int64_t number = 0; if (AltTypedWhole(typed, &number)) { AltAssignGroup(number); } });
		return;
	}

	if (command != 0x66 && SpecialAlt_Command(command))
	{
		return;
	}

	if (!open || !SelectedObjectId(id))
	{
		statusWords = "Alt Locations: select an object first";
		return;
	}

	// Assign Group Number (0x66, OP-36): FUN_004dfa60's number window starts at the object's group (+0x38); Ok with a number 0 or more sets it
	if (command == 0x66)
	{
		if (!AltListOf(open, id, &list))
		{
			return;
		}

		DialogLine(std::string(), "Select alternate location group number\n(0 means no group)", std::to_string((long long)list->group), 10, 0x12, [](std::string const &typed)
		{
			int64_t number = 0;

			if (AltTypedWhole(typed, &number))
			{
				AltAssignGroup(number);
			}
		});
		return;
	}

	if (!AltListOf(open, id, &list) || host::AlternateLocations_ObjectNow(open, id, &now) != host::AltLocationsResult::Done)
	{
		return;
	}

	if (command == 0x64)   // Add new
	{
		if (!model::AltLocations_Add(list, now))
		{
			statusWords = "Alt Locations: there are as many locations as a chunk can say";
			return;
		}

		if (AltSave(open, id, *list))
		{
			AltSay("Location added", *list);
		}
	}
	else if (command == 0x65)   // Delete Current
	{
		if (list->list.empty())
		{
			statusWords = "Alt Locations: this object has none";
			return;
		}

		// FUN_004df6b0 puts the NEXT location (or the first, after the last) on the object before it empties a list that is left with one
		bool const haveNext = list->list.size() >= 2;
		size_t const nextAt = list->current + 1 < list->list.size() ? list->current + 1 : 0;
		model::AltLocation const next = haveNext ? list->list[nextAt] : model::AltLocation();

		model::AltLocations_DeleteCurrent(list);

		if (haveNext && !AltPutOn(open, id, next))
		{
			return;
		}

		if (AltSave(open, id, *list))
		{
			AltSay("Location deleted", *list);
		}
	}
	else if (command == 0x67 || command == 0x68)   // Next, Prev
	{
		if (list->list.empty())
		{
			statusWords = "Alt Locations: this object has none";
			return;
		}

		if (command == 0x67)
		{
			model::AltLocations_Next(list, now);
		}
		else
		{
			model::AltLocations_Prev(list, now);
		}

		if (!AltPutOn(open, id, list->list[list->current]))
		{
			return;
		}

		if (AltSave(open, id, *list))
		{
			AltSay(command == 0x67 ? "Next location" : "Previous location", *list);
		}
	}
}

// Assign Group Number: the typed number, taken when it is 0 or more (FUN_004dfa60)
static void AltAssignGroup(int64_t typed)
{
	if (SpecialAlt_AssignGroup(typed))   // the current special object's (placement_special_alt.cpp)
	{
		return;
	}

	OpenLevelFile *const open = LevelObjects_OpenForEdit();
	uint8_t id[8];
	model::AltLocations *list = nullptr;

	if (!open || !SelectedObjectId(id) || !AltListOf(open, id, &list))
	{
		return;
	}

	if (!model::AltLocations_SetGroup(list, true, typed))
	{
		statusWords = "Alt Locations: the group number has to be 0 or more (0 means no group)";
		return;
	}

	if (list->list.empty())
	{
		// an empty list has no chunk (FUN_004dfc70): the number has nowhere to be kept in the file
		altWords = "Alt Locations: group " + std::to_string((long long)typed) + " set; this object has no locations to write it with";
		statusWords = altWords.c_str();
		return;
	}

	if (AltSave(open, id, *list))
	{
		altWords = "Alt Locations: the group number is " + std::to_string((long long)typed);
		statusWords = altWords.c_str();
	}
}

// Change shown location (all objects): every object with locations shows the typed one (FUN_004dfb90)
static void AltChangeShown(int64_t typed)
{
	OpenLevelFile *const open = LevelObjects_OpenForEdit();
	std::vector<uint8_t> ids;

	if (!open || typed < 0)
	{
		statusWords = "Alt Locations: type 0 or more";
		return;
	}

	if (host::AlternateLocations_ObjectsWithLocations(open, &ids) != host::AltLocationsResult::Done)
	{
		statusWords = "Alt Locations: no level is open";
		return;
	}

	size_t changed = 0;

	for (size_t at = 0; at + 8 <= ids.size(); at += 8)
	{
		model::AltLocations *list = nullptr;
		model::AltLocation now;

		if (!AltListOf(open, &ids[at], &list) || list->list.empty() ||
		    host::AlternateLocations_ObjectNow(open, &ids[at], &now) != host::AltLocationsResult::Done)
		{
			continue;
		}

		model::AltLocations_JumpTo(list, now, typed);

		if (!AltPutOn(open, &ids[at], list->list[list->current]) || !AltSave(open, &ids[at], *list))
		{
			return;
		}

		changed++;
	}

	changed += SpecialAlt_ChangeShown(open, typed);   // and the special objects' (placement_special_alt.cpp)
	altWords = "Alt Locations: " + std::to_string((unsigned long long)changed) + " objects show their location " + std::to_string((long long)typed);
	statusWords = altWords.c_str();
}

// ---- Construction's Object, Find Small Modules (inteng's case 0x2bd of FUN_004452b0 and FUN_0044be50, small_modules.h) ----
// The prompt for the limit, the search, the chooser, and the view's move to the one chosen. (Added 2026-11-15 by Melanikus (Frost).)
// OUR BUG, FIXED (TB-C4, construction-closeout-frost.md; ours until 2026-11-17 selected every small module found): FUN_0044be50 keeps the small modules in ITS OWN LIST, DAT_00631250 /
// DAT_00631254 (the found list; DAT_0063122c = &DAT_00631250, 0x444735), and never touches the selection (DAT_00631230 / DAT_00631234); the one chosen in the chooser is selected ALONE
// (FUN_00444750(module, 0) at 0x44c31f: with 0 the selection is let go of first) and the list's iterator DAT_00631228 stands on it (0x44c32c-0x44c349; the first one without a choice,
// 0x44c293). Then the hub's G steps to the list's next one and Shift+G to the one before (FUN_004452b0 0x446b11-0x446c38, round the list), each time the view to its place and it
// selected alone. The list is emptied by the next search and when the hub is left (FUN_004476d0's first loop).
extern double local_scale;   // the level's scale (declared again below, where Find uses it)
int32_t smallLimit = 500;                      // DAT_005cf510: the limit, in millimetres (its start is the data word 0x1f4 = 500, read from inteng.exe's data, 0x5cf510)
static std::vector<host::SmallModule> smallFound;      // the found list (DAT_00631250), in the level's order: the chooser's rows
static size_t smallAt = 0;                             // where the list's iterator stands (DAT_00631228)
static std::string smallWords;

// The hub's G / Shift+G (and the chooser): the found list's module at `at` becomes the current one ALONE and the view goes to its place
static void SmallModuleGoTo(size_t at)
{
	if (at >= smallFound.size())
	{
		return;
	}

	smallAt = at;

	host::SmallModule const &chosen = smallFound[at];
	host::Selected picked = {};

	picked.kind = host::SelectedKind::Object;
	memcpy(picked.objectId, chosen.id, host::kSelectionIdBytes);
	host::Selection_Set(picked);

	if (theCamera)
	{
		theCamera->x = (int)(chosen.place[0] * local_scale);
		theCamera->y = (int)(chosen.place[1] * local_scale);
		theCamera->z = (int)(chosen.place[2] * local_scale);
		FlyCamera_Hold(theCamera);
	}

	smallWords = "Small module " + chosen.name + " (" + std::to_string((unsigned long long)at + 1) + " of " + std::to_string((unsigned long long)smallFound.size()) + "): the view is at its place";
	Answer(smallWords);
}

// G (forward) / Shift+G (back) on the hub, with the found list not empty (0x446b11: DAT_00631254 != 0)
static bool SmallModuleStep(bool back)
{
	if (smallFound.empty())
	{
		return false;
	}

	size_t const count = smallFound.size();

	SmallModuleGoTo(back ? (smallAt + count - 1) % count : (smallAt + 1) % count);
	return true;
}

// The hub is left (FUN_004476d0): the found list goes
static void SmallModulesForget()
{
	smallFound.clear();
	smallAt = 0;
}

// The number typed in the first prompt: the search runs and the chooser opens (or "No small module found.")
static void RunSmallPick(std::string const &typed);

static void RunSmallLimit(std::string const &typed)
{
	char *end = nullptr;

	errno = 0;

	double const metres = strtod(typed.c_str(), &end);

	if (typed.empty() || end == typed.c_str() || *end != '\0' || errno != 0 || metres != metres)
	{
		Answer("Type a number of metres");
		return;
	}

	OpenLevelFile *const open = LevelObjects_OpenForEdit();

	smallLimit = host::SmallModules_LimitFromMetres(metres);
	SmallModulesForget();   // FUN_0044be50 empties the found list first (0x44beae: DAT_00631254); the selection is not touched

	if (!open || host::SmallModules_Find(open, smallLimit, &smallFound) != host::SmallModulesResult::Done)
	{
		smallFound.clear();
		Answer("No level is open");
		return;
	}

	if (smallFound.empty())
	{
		DialogMessage("No small module found.");   // inteng's own words (0x5cfccc): the message box (FUN_00474030, 0x44c199)
		return;
	}

	smallAt = 0;   // the iterator on the list's first (0x44c293)

	// the chooser is inteng's list dialog "Small Modules : Select one to go to" (FUN_00475bf0, 0x44c2bc), every name in it, sorted by the dialog
	std::vector<std::string> rows;

	for (host::SmallModule const &one : smallFound)
	{
		rows.push_back(one.name);
	}

	DialogList("Small Modules : Select one to go to", rows, [](int32_t place)
	{
		if (place >= 0)
		{
			RunSmallPick(std::to_string((long long)place + 1));
		}
	});
}

// The number typed in the chooser: that module becomes the current one and the view goes to its place (FUN_0044be50 :0x44c2f1-0x44c351)
static void RunSmallPick(std::string const &typed)
{
	char *end = nullptr;

	errno = 0;

	long long const number = _strtoi64(typed.c_str(), &end, 10);

	if (typed.empty() || end == typed.c_str() || *end != '\0' || errno != 0 || number < 1 || (unsigned long long)number > smallFound.size())
	{
		Answer("Type the number of a module in the list");
		return;
	}

	promptList.clear();
	SmallModuleGoTo((size_t)number - 1);   // selected alone, the view to it, the iterator on it (0x44c2fd-0x44c349)
}

// Construction's R, "Rotate object 90 degrees" (the hub's key list, 0x1cf54c; FUN_004452b0 0x4472aa-0x44750c, TB-C5): on a press of R (slot 0xd87a92, cleared after use) with something selected,
// the FIRST selected object's shape (FUN_004d0fd0) is turned a quarter turn about y, (x, y, z) -> (-z, y, x), and written (FUN_0050f570, FUN_004bd8e0); the level is changed (DAT_00631264).
// ShapeEdit_TurnQuarter does it (shape_edit.h: inteng's extents bug fixed there, a morphing shape refused). An object with no shape: nothing.
static std::string turnWords;

static void TurnTheSelectedQuarter()
{
	OpenLevelFile *const open = LevelObjects_OpenForEdit();
	uint8_t id[8];

	// the first of the selection set, else the one picked: a module a click picked is held by its game module number, its object found by its name and place (as Soft's)
	bool const picked = host::Selection_SetCount() != 0 ? host::Selection_SetMember(0, id) : SelectedObjectOrModuleId(id);

	if (!open || !open->Level() || !picked)
	{
		return;
	}

	std::string why;
	host::ShapeEditResult const result = host::ShapeEdit_TurnQuarter(open, open->Level(), id, &why);

	if (result == host::ShapeEditResult::NoShape || result == host::ShapeEditResult::NoObject)
	{
		return;
	}

	if (result != host::ShapeEditResult::Done)
	{
		turnWords = "Rotate object 90 degrees: not turned (" + (why.empty() ? std::string(host::ShapeEditWords(result)) : why) + ")";
		statusWords = turnWords.c_str();
		return;
	}

	// the game's own loaded shape turned the same way, so the view shows it at once (0x447474-0x447505): a module's by its game module number, any other object's by its ID
	LevelViewShapeOf drawn = {};

	memcpy(drawn.objectId, id, 8);

	for (int32_t m = 0; m < LevelView_ModuleCount(); m++)
	{
		uint8_t moduleId[8];

		if (ModuleObject(open, m, moduleId) && memcmp(moduleId, id, 8) == 0)
		{
			drawn.isModule = true;
			drawn.moduleIndex = m;
			break;
		}
	}

	bool const shown = LevelView_TurnObjectShape(drawn);

	turnWords = std::string("Rotate object 90 degrees: the selected object's shape is turned") + (shown ? "" : " (in the file; the view's shape was not found to turn)");
	statusWords = turnWords.c_str();
	LoadTheObjectListAgain();
}

// Construction's Object, Set Base Module (inteng's case 0x140, object_base.h): the selected object becomes the level's base object. (Added 2026-11-15 by Melanikus (Frost).)
static std::string baseWords;

static void SetTheBaseModule()
{
	OpenLevelFile *const open = LevelObjects_OpenForEdit();
	uint8_t id[8];

	if (!open || !SelectedObjectId(id))
	{
		statusWords = "Set Base Module: select one object first";
		return;
	}

	int changed = 0;
	host::BaseObjectResult const result = host::SetBaseObject(open, id, &changed);

	if (result != host::BaseObjectResult::Done)
	{
		baseWords = std::string("Set Base Module: ") + host::BaseObjectWords(result);
		statusWords = baseWords.c_str();
		return;
	}

	baseWords = "The selected object is the base module now (" + std::to_string(changed) + " headers changed; kept in the editor's bytes until File > Save)";
	statusWords = baseWords.c_str();
}

// Construction's Object, Change Object Type: Module (0x12d) and Placed (0x12e): inteng's handlers run once for EVERY SELECTED OBJECT (object_type_edit.h).
// Placed asks "<name> has module linking data. Do you want to delete it?" for each object that has a MODULEDT, in the selection's order; yes destroys
// the data, anything else leaves THAT object as it was. Here the questions come first, then one change for all the objects (all or nothing).
// Esc answers "no" to the question it is on (inteng's dialog gave an answer that wasn't yes the same way). (Added 2026-11-15 by Melanikus (Frost).)
std::vector<host::ObjectTypeCall> typeCalls;     // the selected objects, with the answers so far
static std::vector<bool> typeHasLinks;                  // which of them hold a MODULEDT
size_t typeAsking = 0;                           // the object the open question is about (an index in typeCalls)
static std::string typeWords;

static void ApplyTheObjectType(host::ObjectTypeWhat what)
{
	OpenLevelFile *const open = LevelObjects_OpenForEdit();

	if (!open || typeCalls.empty())
	{
		statusWords = "Change Object Type: no level is held to work on";
		return;
	}

	std::vector<host::ObjectTypeOutcome> outcomes(typeCalls.size(), host::ObjectTypeOutcome::NoObject);
	host::ObjectTypeResult const result = host::ObjectType_Change(open, what, typeCalls.data(), typeCalls.size(), outcomes.data());

	if (result != host::ObjectTypeResult::Done)
	{
		typeWords = std::string("Change Object Type: ") + host::ObjectTypeWords(result);
		statusWords = typeWords.c_str();
		typeCalls.clear();
		return;
	}

	size_t changed = 0;
	size_t kept = 0;
	size_t missing = 0;

	for (host::ObjectTypeOutcome const outcome : outcomes)
	{
		if (outcome == host::ObjectTypeOutcome::Changed)
		{
			changed++;
		}
		else if (outcome == host::ObjectTypeOutcome::HasModuleData)
		{
			kept++;
		}
		else
		{
			missing++;
		}
	}

	if (changed != 0)
	{
		LoadTheObjectListAgain();
	}

	typeWords = std::string("Change Object Type: ") + std::to_string((unsigned long long)changed) + (what == host::ObjectTypeWhat::Module ? " object(s) are modules now" : " object(s) are placed objects now");

	if (kept != 0)
	{
		typeWords += std::string(", ") + std::to_string((unsigned long long)kept) + (what == host::ObjectTypeWhat::Module ? " left alone (they have module linking data)" : " left as they were (module linking data kept)");
	}

	if (missing != 0)
	{
		typeWords += std::string(", ") + std::to_string((unsigned long long)missing) + " not found in the level";
	}

	if (changed != 0)
	{
		typeWords += " (kept in the editor's bytes until File > Save)";
	}

	statusWords = typeWords.c_str();
	typeCalls.clear();
}

// The next object that has module data and wasn't asked yet: its question opens. None left: the change is made.
static void AskTheNextTypeObject()
{
	while (typeAsking < typeCalls.size() && !typeHasLinks[typeAsking])
	{
		typeAsking++;
	}

	if (typeAsking >= typeCalls.size())
	{
		ApplyTheObjectType(host::ObjectTypeWhat::Placed);
		return;
	}

	OpenAPrompt(kPromptTypeLinks);
}

static void ChangeTheObjectType(int32_t which)
{
	OpenLevelFile *const open = LevelObjects_OpenForEdit();
	size_t const selectedCount = host::Selection_SetCount();

	typeCalls.clear();

	if (!open || selectedCount == 0)
	{
		statusWords = "Change Object Type: select an object first";
		return;
	}

	for (size_t i = 0; i < selectedCount && i < host::kObjectTypeMostCalls; i++)
	{
		host::ObjectTypeCall call;

		memset(&call, 0, sizeof(call));

		if (host::Selection_SetMember(i, call.id))
		{
			typeCalls.push_back(call);
		}
	}

	if (typeCalls.empty())
	{
		statusWords = "Change Object Type: select an object first";
		return;
	}

	if (which == 1)
	{
		ApplyTheObjectType(host::ObjectTypeWhat::Module);
		return;
	}

	// Placed: which objects hold module data, and the question for each
	std::vector<uint8_t> ids;
	std::unique_ptr<bool[]> hasBool(new bool[typeCalls.size()]);

	for (host::ObjectTypeCall const &call : typeCalls)
	{
		ids.insert(ids.end(), call.id, call.id + 8);
	}

	if (!host::ObjectType_HaveModuleData(open, ids.data(), typeCalls.size(), hasBool.get()))
	{
		statusWords = "Change Object Type: the level couldn't be put together from its bytes";
		typeCalls.clear();
		return;
	}

	typeHasLinks.assign(typeCalls.size(), false);

	for (size_t i = 0; i < typeCalls.size(); i++)
	{
		typeHasLinks[i] = hasBool[i];
	}

	typeAsking = 0;
	AskTheNextTypeObject();
}

// Enter on the question: "y" or "yes" (any case) destroys the object's module data; anything else leaves the object as it was
void RunTypeAnswer(std::string const &typed)
{
	if (typeAsking >= typeCalls.size())
	{
		return;
	}

	std::string lower;

	for (char const letter : typed)
	{
		lower += (char)tolower((unsigned char)letter);
	}

	typeCalls[typeAsking].deleteModuleData = lower == "y" || lower == "yes";
	typeAsking++;
	AskTheNextTypeObject();
}

static void StopTheTypeQuestions()
{
	// Esc: "no" to this object, and the questions go on
	RunTypeAnswer(std::string());
}

// Strategy mode (inteng's screen 9, FUN_00524e90): an item's command number comes here (strategy_mode.h; the numbers are strategy-menu-pairs.md's). Delete
// Strategy (0xc, FUN_00528790) asks inteng's question and, only on yes, destroys the current object's strategy chunk. Nothing else is built yet: any other number says
// so. (Added 2026-11-15 by Melanikus (Frost).)
std::string strategyWords;
uint8_t strategyDeleteId[8];

static int32_t ModuleGameIndexOfObject(uint8_t const *id)
{
	OpenLevelFile *const open = LevelObjects_OpenForEdit();

	for (int32_t m = 0; open && m < LevelView_ModuleCount(); m++)
	{
		uint8_t other[8];

		if (ModuleObject(open, m, other) && memcmp(other, id, 8) == 0)
		{
			return m;
		}
	}

	return -1;
}

// S-9 (traced 11-18, Vasquez): case 0x37 runs FUN_00527370 on the CURRENT record, whatever it is (0x524f53); FUN_00527020 reads the six stability bits from that record's SHAPE header
// (FUN_004d0fd0 -> FUN_0050e9e0, SHPHEAD1 +0x50), so a placed object's shape takes them as a module's does. Ours took modules only. A virtual object has no shape: refused with words
// (inteng would read a header that is not there).
void StabilityBegin()
{
	OpenLevelFile *const open = LevelObjects_OpenForEdit();
	uint8_t id[8];
	uint32_t faces = 0;

	if (!open || !SelectedObjectId(id))
	{
		statusWords = "Stability flags: pick an object first";
		return;
	}

	host::StrategyModeResult const got = host::StrategyMode_GetStability(open, id, &faces);

	if (got != host::StrategyModeResult::Done)
	{
		strategyWords = std::string("Stability flags: ") + host::StrategyModeWords(got);
		statusWords = strategyWords.c_str();
		return;
	}

	int32_t const index = ModuleGameIndexOfObject(id);

	if (index >= 0 ? !LevelView_ModuleBox(index, stabilityMin, stabilityMax) : !LevelView_ObjectBox(id, stabilityMin, stabilityMax))
	{
		statusWords = "Stability flags: the game has no shape for that object to draw the box of";
		return;
	}

	memcpy(stabilityObject, id, sizeof(stabilityObject));
	stabilityFaces = faces;
	stabilityPolygons = false;   // FUN_00447f10: the faces start as polylines (strategy-data.md S-75)
	stabilityActive = true;
	strategyEditFan = false;
	copyCollecting = false;
	statusWords = "Stability flags: click a face to turn it red or green; Return ends";
}

static void StabilityToggleLines()
{
	stabilityPolygons = !stabilityPolygons;
}

static void StabilityClick(int32_t x, int32_t y, int32_t viewWidth, int32_t viewHeight)
{
	host::PickRay ray;

	if (!PickGame_RayAtClick(x, y, viewWidth, viewHeight, &ray))
	{
		return;
	}

	double tmin = -1.0e30, tmax = 1.0e30;
	int enterAxis = -1, exitAxis = -1;
	bool enterIsMin = true, exitIsMax = true;

	for (int a = 0; a < 3; a++)
	{
		double const d = (double)ray.direction[a], o = (double)ray.from[a], lo = (double)stabilityMin[a], hi = (double)stabilityMax[a];

		if (d == 0.0)
		{
			if (o < lo || o > hi)
			{
				return;
			}

			continue;
		}

		double const t1 = (lo - o) / d, t2 = (hi - o) / d;
		double const nearT = t1 < t2 ? t1 : t2, farT = t1 < t2 ? t2 : t1;

		if (nearT > tmin)
		{
			tmin = nearT;
			enterAxis = a;
			enterIsMin = d > 0.0;
		}

		if (farT < tmax)
		{
			tmax = farT;
			exitAxis = a;
			exitIsMax = d > 0.0;
		}
	}

	if (tmin > tmax || tmax < 0.0 || exitAxis < 0)
	{
		return;
	}

	int const face = (tmin >= 0.0 && enterAxis >= 0) ? 2 * enterAxis + (enterIsMin ? 0 : 1) : 2 * exitAxis + (exitIsMax ? 1 : 0);

	stabilityFaces ^= 1u << face;
}

static void StabilityEnd()
{
	stabilityActive = false;
	DialogConfirm("Would you like to keep the changes?", [](bool yes)   // 0x5ee000, FUN_00474a40
	{
		OpenLevelFile *const open = LevelObjects_OpenForEdit();

		if (!yes || !open)
		{
			return;
		}

		host::StrategyModeResult const result = host::StrategyMode_SetStability(open, stabilityObject, stabilityFaces);

		if (result != host::StrategyModeResult::Done)
		{
			strategyWords = std::string("Stability flags: ") + host::StrategyModeWords(result);
			statusWords = strategyWords.c_str();
			return;
		}

		LoadTheObjectListAgain();

		// FUN_00527210 0x527329: Yes saves the level at once (FUN_005282d0, with every switch's Links made again: S-K61-3), as Save does (strategy-data.md S-78)
		StrategySave();
		strategyWords = std::string("Stability flags: the six faces are written into the module's shape; ") + savedWords;
		statusWords = strategyWords.c_str();
	});
}

static void StabilityShapes(std::vector<host::TrackLine> *lines, std::vector<LevelViewTriangle> *triangles)
{
	for (int face = 0; face < 6; face++)
	{
		int const a = face / 2, b = (a + 1) % 3, c = (a + 2) % 3;
		int32_t const plane = (face & 1) ? stabilityMax[a] : stabilityMin[a];
		int32_t const bLo = stabilityMin[b], bHi = stabilityMax[b];
		int32_t const cLo = stabilityMin[c], cHi = stabilityMax[c];
		uint32_t const colour = (stabilityFaces & (1u << face)) ? 0xFFFF0000u : 0xFF00FF00u;
		int32_t const corner[4][2] = { { bLo, cLo }, { bHi, cLo }, { bHi, cHi }, { bLo, cHi } };

		if (stabilityPolygons)
		{
			// the face as two filled triangles
			int const split[2][3] = { { 0, 1, 2 }, { 0, 2, 3 } };

			for (auto const &part : split)
			{
				LevelViewTriangle triangle;

				triangle.colour = colour;
				triangle.a[a] = triangle.b[a] = triangle.c[a] = plane;
				triangle.a[b] = corner[part[0]][0]; triangle.a[c] = corner[part[0]][1];
				triangle.b[b] = corner[part[1]][0]; triangle.b[c] = corner[part[1]][1];
				triangle.c[b] = corner[part[2]][0]; triangle.c[c] = corner[part[2]][1];
				triangles->push_back(triangle);
			}

			continue;
		}

		for (int k = 0; k < 4; k++)
		{
			int const from = k, to = (k + 1) % 4;
			host::TrackLine line;

			line.colour = colour;
			line.from[a] = line.to[a] = plane;
			line.from[b] = corner[from][0];
			line.from[c] = corner[from][1];
			line.to[b] = corner[to][0];
			line.to[c] = corner[to][1];
			lines->push_back(line);
		}
	}
}

static void CopyNext(size_t index);
bool StrategyReplaceableWithoutAsking(std::vector<uint8_t> const &payload);
static void CopyDo(size_t index);

// FUN_00528340: the answer kept from the last replace question (2 at the start, 0x528436); "Yes All" (10) and "No All" (0xb) hold for the rest of the list (0x5284a7 / 0x5284b0)
static int32_t copyAnswer = 2;

// Copy's replace question (FUN_00529f30, strategy-data.md S-80): 400 x 200, no title, the words "%s already has a strategy\nDo you want to replace it?" (0x5ee1b4) at (0x12, 0x12) 0x172 x 100,
// four 0x32 x 0x10 buttons at y 0x96: "Yes All" (0x5ee5a8) x 0x28 answers 10, "Yes" x 0x82 answers 3, "No" x 0xdc answers 2, "No All" (0x5ee5a0) x 0x136 answers 0xb (the class's method 0x52a100);
// Escape answers 1 (FUN_0057c800 0x57cca4). 2 and 0xb pass the target by; any other answer (Escape too) replaces its strategy (0x5284fb)
static void CopyQuestion(size_t index, std::string const &name)
{
	host::DialogFormSpec spec;

	spec.title = "";
	spec.width = 400;
	spec.height = 200;

	host::DialogWidget words;

	words.type = host::DialogWidgetType::Label;
	words.box.x = 0x12;
	words.box.y = 0x12;
	words.box.width = 0x172;
	words.box.height = 100;
	words.text = name + " already has a strategy\nDo you want to replace it?";
	spec.widgets.push_back(words);

	struct Answer { char const *label; int32_t x; int32_t answer; };
	static Answer const answers[4] = { { "Yes All", 0x28, 10 }, { "Yes", 0x82, 3 }, { "No", 0xdc, 2 }, { "No All", 0x136, 0xb } };

	for (Answer const &one : answers)
	{
		host::DialogWidget button;

		button.type = host::DialogWidgetType::Button;
		button.box.x = one.x;
		button.box.y = 0x96;
		button.box.width = 0x32;
		button.box.height = 0x10;
		button.text = one.label;
		button.answer = one.answer;
		spec.widgets.push_back(button);
	}

	host::Dialogs_Form(spec, [index](int32_t answer, std::vector<host::DialogWidget> const &)
	{
		copyAnswer = answer;

		if (answer == 2 || answer == 0xb)
		{
			CopyNext(index + 1);
		}
		else
		{
			CopyDo(index);
		}
	});
}

static void CopyFinished()
{
	LoadTheObjectListAgain();
	strategyWords = "Copy Strategy: " + std::to_string((unsigned long long)copyDone) + " object(s) got the strategy (kept in the editor's bytes until Save > Save)";
	statusWords = strategyWords.c_str();
	copyTargets.clear();
}

host::ObjectEditResult WriteStrategyBytes(OpenLevelFile *open, uint8_t const *id, std::vector<uint8_t> const &bytes);   // below, with the views

// One target gets the copy (0x528567): the source kind's own copy (its +0xc; model::CopyStrategyAsTheOldEditor, close-out F-2: a Door, Placed Object or Light Object without the head's Type and
// ExtraData, a switch's links emptied, a Linked Switch kept a Linked Switch, INTENG BUG, FIXED), made from the source's strategy as edited so far and written through WriteStrategyBytes, so a
// VIRTUAL object (where most switches live) is a source or a target as a placed object or a module is (inteng's Copy takes any object that has a wrapper)
static void CopyDo(size_t index)
{
	OpenLevelFile *const open = LevelObjects_OpenForEdit();
	host::ObjectStrategy source;
	std::vector<uint8_t> copy;
	size_t length = 0;
	bool made = false;

	if (open && host::LookUpStrategyBytes(LevelObjects_Level(), host::LevelStore(open), copyFrom, &source) == host::StrategyFound::Found)
	{
		copy.resize(source.payload.size());   // no kind's copy is longer than its source
		made = model::CopyStrategyAsTheOldEditor(source.payload.data(), source.payload.size(), copy.data(), copy.size(), &length);
		copy.resize(made ? length : 0);
	}

	if (!made || WriteStrategyBytes(open, copyTargets[index].id, copy) != host::ObjectEditResult::Done)
	{
		StrategyMessage("Unable to copy this strategy");   // 0x5ee194: the rest is given up
		LoadTheObjectListAgain();
		copyTargets.clear();
		return;
	}

	copyDone++;
	CopyNext(index + 1);
}

static void CopyNext(size_t index)
{
	for (; index < copyTargets.size(); index++)
	{
		uint8_t const *const id = copyTargets[index].id;

		if (memcmp(id, copyFrom, 8) == 0)
		{
			continue;
		}

		// the target's class's method +8 with the source's kind (0x52846a): it takes the chooser's kinds and more (KindsTheObjectCanTake's note): a Binary Switch 52 on a placed or a virtual object,
		// 53 and 63 on a placed object, 60 on a module. The chooser's list says which class: only a virtual object takes a Mission Objective (70), only a placed object a Placed Object (62), only a
		// module a Light Object (64)
		int32_t kinds[16];
		size_t const count = KindsTheObjectCanTake(id, kinds);
		bool can = false, isVirtual = false, isPlaced = false, isModule = false;

		for (size_t k = 0; k < count; k++)
		{
			can = can || kinds[k] == copyKind;
			isVirtual = isVirtual || kinds[k] == 70;
			isPlaced = isPlaced || kinds[k] == 62;
			isModule = isModule || kinds[k] == 64;
		}

		can = can || ((isVirtual || isPlaced) && copyKind == 52) || (isPlaced && (copyKind == 53 || copyKind == 63)) || (isModule && copyKind == 60);

		if (!can)
		{
			continue;
		}

		host::ObjectStrategy now;

		// the target's strategy as edited so far (the store); one FUN_00521860 calls replaceable goes without a question (0x528497), "No All" passes the rest by, "Yes All" replaces them (0x5284a7 / 0x5284b0)
		if (host::LookUpStrategyBytes(LevelObjects_Level(), host::LevelStore(LevelObjects_OpenForEdit()), id, &now) == host::StrategyFound::Found && !StrategyReplaceableWithoutAsking(now.payload))
		{
			if (copyAnswer == 0xb)
			{
				continue;
			}

			if (copyAnswer != 10)
			{
				host::FoundObject found;
				std::string const name = host::ObjectEdit_Find(LevelObjects_Level(), editedLevel, HexOf(id).c_str(), &found) ? found.name : std::string("The object");

				CopyQuestion(index, name);
				return;
			}
		}

		CopyDo(index);
		return;
	}

	CopyFinished();
}

// The collector's Ctrl + click (FUN_00526bf0 0x526e3b-0x526ecc, S-79): only on an object of the level, a record with an object (+0x154); on anything else (a virtual object's icon, which has
// none) the click does nothing at all (0x526e43), not even the plain click's add. The clicked object's shape is FUN_004d0fd0's (Object_Chunk::get_assoc_shape: the header's shape, none without
// a header); every object of the level whose shape is that one (the record table 0x93d120 in its order, from the level's first record DAT_008f588c), the clicked one too, joins the list
// when it is not in it, RED. Every such record has a wrapper (FUN_00521cb0 makes one for each record with an object), so each is a target the copy can deal with. The group is
// LevelObjects_ShapeGroup's (level_objects.h); none (a virtual object's icon) adds nothing.
static void CopyCollectShapeGroup(uint8_t const *clicked)
{
	std::vector<host::LevelObject> group;

	if (!LevelObjects_ShapeGroup(clicked, &group))
	{
		return;
	}

	for (host::LevelObject const &member : group)
	{
		CopyTarget one = {};
		bool listed = false;

		memcpy(one.id, member.id, sizeof(one.id));

		for (CopyTarget const &target : copyTargets)
		{
			listed = listed || memcmp(target.id, one.id, 8) == 0;
		}

		if (!listed)
		{
			copyTargets.push_back(one);
		}
	}
}

static void CopyCollectClick(host::PickReport const &report, bool shift, bool ctrl, int32_t x, int32_t y, int32_t viewWidth, int32_t viewHeight)
{
	OpenLevelFile *const open = LevelObjects_OpenForEdit();
	CopyTarget one = {};
	bool have = false;

	if (open && open->Level())
	{
		if (report.found == host::PickFound::Module)
		{
			have = ModuleObject(open, report.moduleIndex, one.id);
		}
		else if (report.found == host::PickFound::Object)
		{
			memcpy(one.id, report.objectId, sizeof(one.id));
			have = true;
		}
	}

	// an icon nearer than what the level's pick met is what the click took (FUN_00526bf0 takes any object that has a wrapper: a virtual object's V and the like)
	if (open && open->Level())
	{
		bool const levelHit = report.found == host::PickFound::Module || report.found == host::PickFound::Object;

		have = StrategyIconUnderClick(x, y, viewWidth, viewHeight, levelHit ? report.distance : -1, one.id) || have;
	}

	if (!have)
	{
		return;
	}

	// Shift is read first (0x526d7c: Shift takes the clicked one out, whatever Ctrl is); then Ctrl (0x526e33) adds the shape group
	if (!shift && ctrl)
	{
		CopyCollectShapeGroup(one.id);
		return;
	}

	for (size_t i = 0; i < copyTargets.size(); i++)
	{
		if (memcmp(copyTargets[i].id, one.id, 8) == 0)
		{
			if (shift)
			{
				copyTargets.erase(copyTargets.begin() + (long)i);
			}

			return;
		}
	}

	if (!shift)
	{
		copyTargets.push_back(one);
	}
}

// Return or the right button: the collector ends and the targets are dealt with
static void CopyCollectEnd()
{
	copyCollecting = false;

	if (copyPurpose == 1)
	{
		LiftPositionsEnd();   // a Lift's positions (FUN_0052b360), not Copy Strategy's targets
		return;
	}

	if (copyPurpose == 2)
	{
		MissionTargetsEnd();   // a Mission Objective's alteration targets (FUN_00532ea0)
		return;
	}

	if (copyPurpose == 3)
	{
		TrackTargetsEnd();   // a Track Object's point page targets (FUN_00534df0)
		return;
	}

	if (copyPurpose == 4)
	{
		MultiTargetsEnd();   // a Multiple Target Switch's targets (FUN_0052ff10)
		return;
	}

	copyDone = 0;
	copyAnswer = 2;   // 0x528436
	CopyNext(0);
}
// (STRATEGY: in strategy_screen.cpp)

// (PATH MODE: in path_screen.cpp)

// Enter on the name of the new virtual object (FUN_005396d0): the answer makes it; a name already in use gives inteng's "Please try another name" and the question again. The place is in inteng's memory units and inteng's divisor is 100 x the level's scale (virtual_object.h "INTENG'S UNITS")
static void RunVirtualName(std::string const &typed)
{
	OpenLevelFile *const open = LevelObjects_OpenForEdit();
	host::VirtualObjectResult const result = open ? host::VirtualObject_Create(open, typed.c_str(), virtualPlace, (double)host::kIntengUnitsPerFileUnit * (local_scale > 0.0 ? local_scale : 1.0)) : host::VirtualObjectResult::BadCall;

	if (result == host::VirtualObjectResult::NameUsed || result == host::VirtualObjectResult::BadName)
	{
		strategyWords = std::string("Create Virtual Object: ") + host::VirtualObjectWords(result);
		statusWords = strategyWords.c_str();

		if (result == host::VirtualObjectResult::NameUsed)
		{
			// FUN_005396d0 0x5399a1: the box "Please try another name" (0x5f0298, FUN_00474030 + FUN_0057c800), then the name is asked again
			DialogMessage("Please try another name", []() { TextAs(kPromptVirtualName, "Type name for new virtual object", ""); });
			return;
		}

		TextAs(kPromptVirtualName, "Type name for new virtual object", "");   // 0x5f02b0, FUN_00474bc0: a text dialog (Ok / Cancel)
		return;
	}

	if (result != host::VirtualObjectResult::Done)
	{
		strategyWords = std::string("Create Virtual Object: ") + host::VirtualObjectWords(result);
		statusWords = strategyWords.c_str();
		return;
	}

	LoadTheObjectListAgain();

	strategyWords = "Virtual object " + typed + " is in the level (kept in the editor's bytes until Save > Save); the game uses it once a strategy is assigned to it";
	statusWords = strategyWords.c_str();
}


// The words of the prompt's lines
void PromptWords(std::string *title, std::string *hint)
{
	switch (promptFor)
	{
		case kPromptFind:
			*title = "Find: type part of an object's name, or its 16-digit ID";
			break;
		case kPromptFindSelect:
			*title = "Select Object: type part of an object's name, or its 16-digit ID";
			break;
		case kPromptAsc:
		case kPromptAscDoors:
			*title = "Write asc file: type the filename (without .asc extension)";
			break;
		case kPromptWriteC:
			*title = "Write .c file: type the filename for the shape (without .c extension)";
			break;
		case kPromptMove:
			*title = "Move relative: type how far to move it, as three whole numbers: x y z";
			break;
		case kPromptSmallLimit:
			*title = "Search for modules with x or z extents smaller than what?(in m)   now: " + std::to_string(host::SmallModules_MetresOfLimit(smallLimit)) + " m";
			break;
		case kPromptSmallPick:
			*title = "Small Modules : Select one to go to (type its number)";
			break;
		case kPromptPathName:
			*title = "Name of path (optional)";   // inteng's words (0x5e982c)
			break;
		case kPromptPathPick:
			*title = "Select Path: type the number of the path to work on";
			break;
		case kPromptPathDelete:
			*title = "Delete this path?  (type yes or no)";   // inteng's words (0x5e9818)
			break;
		case kPromptPathProps:
			*title = "Path Properties: type Loop path or Go back and forth";   // inteng's words (0x5e98c8, 0x5e98bc, 0x5e98a8)
			break;
		case kPromptExitSave:
			*title = "Would you like to save first?  (type yes or no)";   // inteng's words (0x5edd8c)
			break;
		case kPromptTrackTime:
			*title = "Time for section: type the seconds";   // inteng's words (0x5e9340)
			break;
		case kPromptTrackFlags:
			*title = "Track Properties";   // inteng's dialog (0x5e9498)
			break;
		case kPromptTrackSound:
			*title = trackPromptSound == 0 ? "Track Sound" : (trackPromptSound == 1 ? "Start Sound" : "End Sound");
			break;
		case kPromptTrackDelete:
			*title = "Delete this track?  (type yes or no)";
			break;
		case kPromptDestroyPick:
			*title = "Destroy Virtual Object: type the number of the virtual object";
			break;
		case kPromptDestroyAsk:
			*title = "Delete this object?  (type yes or no)";   // inteng's words (0x5eddec)
			break;
		case kPromptAssignKind:
			*title = "Assign Strategy: type the number of the strategy";
			break;
		case kPromptAssignReplace:
			*title = "Object already has a strategy. Would you like to replace it?  (type yes or no)";   // inteng's words (0x5ee2b4)
			break;
		case kPromptDeleteMulti:
			*title = "Select Strategies To Delete: type the numbers of the groups (for example 1 3)";   // inteng's words (0x5f027c)
			break;
		case kPromptVirtualName:
			*title = "Type name for new virtual object";   // inteng's words (0x5f02b0)
			break;
		case kPromptStability:
			*title = "Stability flags: six letters for the faces, r red (stable) or g green (unstable)";
			break;
		case kPromptStrategyMessage:
			*title = "Type in a message number from 1 to 127";   // inteng's words (0x5edf94); 0 is taken too, as FUN_00525700 does
			break;
		case kPromptStrategyDelete:
		{
			// inteng's words (the string at 0x5ee254, line break kept as a space on one line); the answer is typed here
			std::string question = host::StrategyMode_DeleteQuestion();

			for (char &letter : question)
			{
				letter = letter == '\n' ? ' ' : letter;
			}

			*title = question + "  (type yes or no)";
			break;
		}
		case kPromptStrategyFans:
			*title = std::string(host::StrategyMode_ResetFansQuestion()) + "  (type yes or no)";
			break;
		case kPromptTypeLinks:
		{
			// inteng's words (FUN_00448530: "%s has module linking data. Do you want to delete it?"); the answer is typed here
			host::FoundObject asked;
			bool const found = typeAsking < typeCalls.size() && host::ObjectEdit_Find(LevelObjects_Level(), editedLevel, HexOf(typeCalls[typeAsking].id).c_str(), &asked);

			*title = (found ? asked.name : std::string("The object")) + " has module linking data. Do you want to delete it?  (type yes or no)";
			break;
		}
		case kPromptHierarchy:
			*title = hierarchyTitle;
			break;
		case kPromptSpecial:
			*title = specialTitle;
			break;
		case kPromptTears:
			*title = tearAll ? "Fixing tears for ALL objects - type in tolerance level for tear fixing (in mm)" : "Fixing tears for selected objects - type in tolerance level for tear fixing (in mm)";
		case kPromptTextureMap:
			*title = textureAsk >= 4 ? TextureAnimTitle(textureAsk) : textureAsk == 1 ? "Select polygons based on angle away from vertical. Please enter an angle from 0 to 180" : textureAsk == 3 ? "Select number of repeats of texture to use: type the repeats across and down, each 1 to 10 or inf (now " + std::string(textureRepeatX == 11 ? "inf" : std::to_string(textureRepeatX)) + " " + (textureRepeatY == 11 ? "inf" : std::to_string(textureRepeatY)) + "; 1 1 is the picture itself)" : "Arrow Selection Step Size: type the vertical step and the horizontal step (whole numbers, at least 1; now " + std::to_string(textureArrowVertical) + " " + std::to_string(textureArrowHorizontal) + ")";
			break;
		case kPromptWaypointExtents:
			*title = "Edit Extents: type the box as six numbers (lowest x y z, highest x y z, in millimetres), or aim x y z, or reset";
			break;
		case kPromptRegenAdjacency:
			*title = "Do you want to regenerate adjacent module data? This will mess up any one-way adjacencies that have been set up. Type yes to do it";
			break;
		case kPromptVisibility:
			*title = "Visible distance in metres: type a whole number (now " + std::to_string(visibleDistance / 100000) + "; 0 keeps every module seen)";
			break;
		case kPromptDeleteAllLinks:
			*title = "Delete all module linking for the whole level? Type yes to do it (inteng's own words for this are not read)";
			break;
		case kPromptSoftEdge:
			*title = "Type in the maximum angle for soft edges (flat is 0).";
			break;
		default:
			*title = "Name object: type its new name";
			break;
	}

	*hint = "Enter: do it     Esc: cancel";
}

// The level's scale, as the game's loader left it (chunk_load.cpp:63): a file place times it is the game's world place (projload.cpp:2248)
extern double local_scale;

// Enter: what was typed is acted on. Whatever happens, the prompt closes, with the answer on the status line.
void RunThePrompt()
{
	int32_t const kind = promptFor;
	std::string const typed = promptText;
	std::string why;
	uint8_t id[8];

	promptFor = kPromptNone;
	promptText.clear();
	formRows.clear();

	if (kind == kPromptAsc || kind == kPromptAscDoors)
	{
		WriteTheAsc(typed, kind == kPromptAscDoors);
		return;
	}

	if (kind == kPromptWriteC)
	{
		WriteTheC(typed);   // write_c_file.h
		return;
	}

	if (kind == kPromptFind || kind == kPromptFindSelect)
	{
		host::FoundObject found;

		if (!host::ObjectEdit_Find(LevelObjects_Level(), editedLevel, typed.c_str(), &found))
		{
			Answer("No object matches \"" + typed + "\"");
			return;
		}

		// The view goes to the object's place. The look and the turn stay as they are. Object Placement's Find doesn't select, as inteng's didn't; Construction's Find Object (0x52) does
		// (FUN_004452b0 0x446636-0x44696e: the view's place = the object's, then FUN_00444750 selects it).
		if (kind == kPromptFindSelect)
		{
			host::Selected picked = {};

			picked.kind = host::SelectedKind::Object;
			memcpy(picked.objectId, found.id, host::kSelectionIdBytes);
			host::Selection_Set(picked);
		}

		if (theCamera)
		{
			theCamera->x = (int)(found.x * local_scale);
			theCamera->y = (int)(found.y * local_scale);
			theCamera->z = (int)(found.z * local_scale);
			FlyCamera_Hold(theCamera);
		}

		Answer("Found " + found.name + (found.matches > 1 ? " (first of " + std::to_string(found.matches) + ")" : std::string()) +
			": the view is at its place");
		return;
	}

	if (kind == kPromptTypeLinks)
	{
		RunTypeAnswer(typed);
		return;
	}

	if (kind == kPromptStrategyDelete)
	{
		RunStrategyDelete(typed);
		return;
	}

	if (kind == kPromptStrategyFans)
	{
		RunStrategyFans(typed);
		return;
	}

	if (kind == kPromptSmallLimit)
	{
		RunSmallLimit(typed);
		return;
	}

	if (kind == kPromptSmallPick)
	{
		RunSmallPick(typed);
		return;
	}

	if (kind == kPromptPathName || kind == kPromptPathPick || kind == kPromptPathDelete || kind == kPromptPathProps)
	{
		promptList.clear();
		RunPathPrompt(kind, typed);
		return;
	}

	if (kind == kPromptExitSave)
	{
		RunExitSavePrompt(typed);
		return;
	}

	if (kind == kPromptTrackTime || kind == kPromptTrackFlags || kind == kPromptTrackSound || kind == kPromptTrackDelete)
	{
		promptList.clear();
		RunTrackPrompt(kind, typed);
		return;
	}

	if (kind == kPromptDestroyPick || kind == kPromptDestroyAsk)
	{
		promptList.clear();
		RunDestroyPrompt(kind, typed);
		return;
	}

	if (kind == kPromptAssignKind || kind == kPromptAssignReplace)
	{
		promptList.clear();
		RunAssignPrompt(kind, typed);
		return;
	}

	if (kind == kPromptDeleteMulti)
	{
		promptList.clear();
		RunDeleteMulti(typed);
		return;
	}

	if (kind == kPromptVirtualName)
	{
		RunVirtualName(typed);
		return;
	}

	if (kind == kPromptStability)
	{
		promptList.clear();
		RunStrategyStability(typed);
		return;
	}

	if (kind == kPromptStrategyMessage)
	{
		RunStrategyMessage(typed);
		return;
	}

	if (kind == kPromptHierarchy)
	{
		HierarchyTypedAnswer(typed);
		return;
	}

	if (kind == kPromptSpecial)
	{
		SpecialTypedAnswer(typed);
		return;
	}

	if (kind == kPromptTears)
	{
		FixTearsDo(typed);
		return;
	}

	if (kind == kPromptTextureMap)
	{
		TextureMapTypedAnswer(typed);
		return;
	}

	if (kind == kPromptWaypointExtents)
	{
		host::WaypointContext context;

		context.open = LevelObjects_OpenForEdit();
		context.pickedModule = -1;

		host::WaypointOutcome const outcome = waypointMode.ApplyExtentsText(typed, context);

		if (outcome.levelChanged)
		{
			LoadTheObjectListAgain();
		}

		Answer(outcome.say);
		return;
	}

	if (kind == kPromptRegenAdjacency)
	{
		if (_stricmp(typed.c_str(), "yes") == 0 || _stricmp(typed.c_str(), "y") == 0)
		{
			AdjacencyWithMessage(false);   // "Calculating adjacency data" (0x4c1eb1), then FUN_004c5a30(0)
		}
		else
		{
			Answer("Exit + All Adjacencies: the adjacent module data was left as it was (it wants yes)");
		}

		return;
	}

	if (kind == kPromptVisibility)
	{
		// Set Visibility (0xa4, FUN_004c3620): the typed whole number of metres (FUN_00474340) times 100000 is the distance AutoLink keeps modules within. Ours: a
		// number that cannot be read, is below 0 or is above 20000 metres leaves it as it was (inteng's box takes any int; the product would overflow past 21474).
		char *end = nullptr;

		errno = 0;

		long long const metres = _strtoi64(typed.c_str(), &end, 10);

		if (typed.empty() || end == typed.c_str() || *end != '\0' || errno != 0 || metres < 0 || metres > 20000)
		{
			Answer("Set Visibility: type a whole number of metres, 0 to 20000 (0 keeps every module seen)");
			return;
		}

		visibleDistance = (int32_t)(metres * 100000);
		Answer("Visible distance: " + std::to_string(metres) + " metres" + (metres == 0 ? " (no limit)" : ""));
		return;
	}

	if (kind == kPromptDeleteAllLinks)
	{
		// inteng asks "Delete all module linking for th..." and goes on only on its OK (FUN_0057c800 == 3); here the answer is typed
		if (_stricmp(typed.c_str(), "yes") == 0 || _stricmp(typed.c_str(), "y") == 0)
		{
			DeleteModuleLinks(true);
		}
		else
		{
			Answer("Delete Links: nothing deleted (it wants yes)");
		}

		return;
	}


	if (kind == kPromptSoftEdge ? !SelectedObjectOrModuleId(id) : !SelectedObjectId(id))
	{
		Answer("No object is selected any more");
		return;
	}

	if (kind == kPromptSoftEdge)
	{
		// Edge > Soft (FUN_004af810): the typed angle is read as a whole number (sscanf %d) and taken when it is 0 to 180; the vertex normals of the selected object's shape are made again, and the view is lit again
		OpenLevelFile *const open = LevelObjects_OpenForEdit();
		int angle = 0;

		if (!open || !host::ShapeSoften_ReadAngle(typed, &angle))
		{
			Answer("Soft: type a whole number from 0 to 180 (flat is 0)");
			return;
		}

		size_t changed = 0;
		std::string reason;
		host::ShapeSoftenResult const result = host::ShapeSoften_ByAngle(open, LevelObjects_Level(), id, angle, local_scale > 0.0 ? local_scale : 1.0, &changed, &reason);

		if (result != host::ShapeSoftenResult::Done)
		{
			Answer(std::string("Soft: ") + host::ShapeSoftenWords(result) + (reason.empty() ? std::string() : " (" + reason + ")"));
			return;
		}

		RelightTheView();
		trackDirty = true;
		Answer("Soft edges at " + std::to_string(angle) + " degrees: " + std::to_string(changed) + " points have a new normal, the view is lit again (kept in the editor's bytes until Mode > Exit)");
		return;
	}

	if (kind == kPromptMove)
	{
		long long by[3] = { 0, 0, 0 };
		const char *at = typed.c_str();
		bool good = true;

		for (int i = 0; i < 3 && good; i++)
		{
			char *end = nullptr;

			errno = 0;
			by[i] = _strtoi64(at, &end, 10);
			good = end != at && errno == 0;
			at = end;

			while (good && (*at == ' ' || *at == ',' || *at == '\t'))
			{
				at++;
			}
		}

		if (!good || *at != '\0')
		{
			Answer("Move relative wants three whole numbers, such as: 0 0 -500");
			return;
		}

		if (host::ObjectEdit_Move(editedLevel, LevelObjects_Level(), id, by[0], by[1], by[2], &why) != host::ObjectEditAnswer::Done)
		{
			Answer("Not moved: " + why);
			return;
		}

		host::FoundObject now;

		if (host::ObjectEdit_Find(LevelObjects_Level(), editedLevel, HexOf(id).c_str(), &now))
		{
			Answer("Moved " + now.name + " to " + std::to_string(now.x) + " " + std::to_string(now.y) + " " + std::to_string(now.z) +
				" (kept in the editor's bytes; the view shows the level as it was opened)");
		}

		return;
	}

	uint8_t newId[8];
	host::RideObject rideBefore;   // AvPx's riders (avpx_riders.h): its record follows the new name (Frost's rule, Drake's MUST 1)
	bool const rideKnown = host::RideObject_Of(editedLevel, id, &rideBefore);

	if (host::ObjectEdit_Rename(editedLevel, LevelObjects_Level(), id, typed.c_str(), newId, &why) != host::ObjectEditAnswer::Done)
	{
		Answer("Not renamed: " + why);
		return;
	}

	std::string rideWords;

	if (rideKnown)
	{
		host::Ride_AfterRename(editedLevel, rideBefore, newId, &rideWords);
	}

	// The rename made the level again (RenameObject, a structural edit, 11-17): the list is made again and the field panel lets go of the old level, and the selection
	// follows the object
	LoadTheObjectListAgain();

	host::Selected renamed = {};

	renamed.kind = host::SelectedKind::Object;
	memcpy(renamed.objectId, newId, host::kSelectionIdBytes);
	host::Selection_Set(renamed);
	Answer("Named " + typed + " (its ID is now " + HexOf(newId) + ")" + rideWords);
}

static void PromptKey(UINT message, WPARAM key)
{
	if (message == kMsgChar)
	{
		if (key >= 32 && key <= 126 && promptText.size() < host::kObjectEditTextMost)
		{
			if ((hierarchyPromptFresh && promptFor == kPromptHierarchy) || (specialPromptFresh && promptFor == kPromptSpecial))
			{
				promptText.clear();
			}

			hierarchyPromptFresh = false;
			specialPromptFresh = false;
			promptText += (char)key;
		}

		return;
	}

	if (message != kMsgKeyDown)
	{
		return;
	}

	if (key == kKeyEscape)
	{
		bool const wasTypeQuestion = promptFor == kPromptTypeLinks;

		if (promptFor == kPromptHierarchy)
		{
			host::HierarchyMode_Cancel(&hierarchyMode);
		}

		if (promptFor == kPromptSpecial)
		{
			host::SpecialMode_Cancel(&specialMode);
		}

		promptFor = kPromptNone;
		promptText.clear();
		promptList.clear();

		if (wasTypeQuestion)
		{
			StopTheTypeQuestions();
		}
	}
	else if (key == kKeyEnter)
	{
		RunThePrompt();
	}
	else if (key == kKeyBackspace && !promptText.empty())
	{
		hierarchyPromptFresh = false;
		specialPromptFresh = false;
		promptText.pop_back();
	}
}

// What this frame's panels are, as the boxes and lines the panel pass adds to the game's frame (panel_pass.h): the gray behind each, in
// order before every line. titleBoxes gets the menu bar's titles' boxes, for a run's report. lines and boxes have room for
// kPanelPassMostExtras each.
// Object Placement's special objects in the view: each is drawn as inteng's own built-in shape (FUN_004e4ae0's display block with the class's shape slot; SpecialIconTriangles, editor_icons.h, the
// shapes inteng's own, in our source: editor_icon_shapes.inc; object-placement.md section 8b V-25), and the owner's addition, its short name beside it while the shape is seen (the label pass below; the panel pass
// holds 64 boxes and lines in all, the nearest ones in front of the camera first). (Added 2026-11-15 by Melanikus (Vasquez); the comment corrected 2026-11-16: the 2D boxes are long gone.)
static std::vector<host::SpecialObject> specialMarkers;
static unsigned specialMarkersFor = ~0u;
static unsigned specialMarkersGeneration = 0;   // and which open of it (Generation(): a level opened in the same sitting may get the same address and Changes() count)
static OpenLevelFile *specialMarkersOpen = nullptr;

// An enemy's or a generator's ID by its name (the game's own, AVP_Generator_Chunk::CalculateID: the first of a name, as the game's lookups take the first), read again when the level changes
static std::map<std::string, std::array<uint8_t, 8>> generatorIdsByName;
static unsigned generatorIdsFor = ~0u;
static OpenLevelFile *generatorIdsOpen = nullptr;

static void GeneratorIdsRefresh(OpenLevelFile *open)
{
	if (!open || !open->Level() || (generatorIdsOpen == open && generatorIdsFor == open->Generation()))
	{
		return;
	}

	std::vector<host::GeneratorRef> generators;

	host::ListGenerators(open->Level(), &generators);
	generatorIdsByName.clear();

	for (host::GeneratorRef const &one : generators)
	{
		if (generatorIdsByName.count(one.name) == 0)
		{
			std::array<uint8_t, 8> id;

			memcpy(id.data(), one.id, 8);
			generatorIdsByName[one.name] = id;
		}
	}

	generatorIdsOpen = open;
	generatorIdsFor = open->Generation();
}

// THE VIEW'S BAD GUYS, for the harness only (with viewobjects, ViewObjectsProbe=1; OI #172): each bad guy of the level and the game's block for it in the view (its model, found by the game's own ID,
// as a placed object's is), "bad <n> withblock <n>", then "|<name> behaviour <n> at <x> <y> <z>" (its strategy's behaviour type: 4 an Alien, 7 a Predator, 19 a sentry gun) or "|<name> none" for each. A bad guy made or changed in the sitting has its block only once the
// view has loaded the working bytes (PutTheNewObjectInPlay).
// Since 2026-12-17 (issue #171: the model follows the gizmo's move and turn) each entry with a block ends " facing <x> <y> <z>": which way the block faces, in thousandths
// (LevelView_ObjectBlockFacing).
static std::string BadGuyBlocksWords(OpenLevelFile *open)
{
	std::vector<host::SpecialObject> all;
	std::string list;
	size_t bad = 0, withBlock = 0;

	if (host::SpecialObjects_Read(open, &all) != host::SpecialResult::Done)
	{
		return "unread";
	}

	GeneratorIdsRefresh(open);

	for (host::SpecialObject const &one : all)
	{
		if (one.kind != host::SpecialKind::BadGuy)
		{
			continue;
		}

		int32_t at[3] = { 0, 0, 0 };
		auto const found = generatorIdsByName.find(one.name);
		bool const haveBlock = found != generatorIdsByName.end() && LevelView_ObjectBlockAt(found->second.data(), at);

		bad++;
		withBlock += haveBlock ? 1 : 0;

		if (list.size() < 6000)
		{
			int32_t facing[3] = { 0, 0, 0 };

			list += "|" + one.name + (haveBlock ? " behaviour " + std::to_string(LevelView_ObjectBlockBehaviour(found->second.data())) + " at " + std::to_string(at[0]) + " " + std::to_string(at[1]) + " " + std::to_string(at[2]) : std::string(" none"));

			if (haveBlock && LevelView_ObjectBlockFacing(found->second.data(), facing))
			{
				list += " facing " + std::to_string(facing[0]) + " " + std::to_string(facing[1]) + " " + std::to_string(facing[2]);
			}
		}
	}

	return "bad " + std::to_string((unsigned long long)bad) + " withblock " + std::to_string((unsigned long long)withBlock) + list;
}

// The special objects as boxes in the world (R_SetEditorWorldLines, depth-tested): the twelve edges of a cube round each place, 300 mm (the current one 500 mm), in the kind's colour. The nearest 120 that the view
// sees. The text beside them is the panel pass's. Cleared when the screen is left. (inteng gives each a render block of its own: unread, unfinished-in-inteng.md.)
static std::vector<host::TrackLine> specialWorldLines;
static bool specialWorldLinesDrawn = false;

struct SpecialWorldLinesFlush
{
	~SpecialWorldLinesFlush()
	{
		if (!specialWorldLines.empty())
		{
			host::WorldOverlay_Lines(specialWorldLines.data(), specialWorldLines.size());
			specialWorldLinesDrawn = true;
		}
		else if (specialWorldLinesDrawn)
		{
			host::WorldOverlay_Lines(nullptr, 0);
			specialWorldLinesDrawn = false;
		}
	}
};

static void AddCubeLines(int32_t const centre[3], int32_t half, uint32_t colour)
{
	for (int c = 0; c < 8; c++)
	{
		for (int axis = 0; axis < 3; axis++)
		{
			if ((c & (1 << axis)) != 0)
			{
				continue;
			}

			host::TrackLine line;

			for (int k = 0; k < 3; k++)
			{
				line.from[k] = centre[k] + ((c & (1 << k)) ? half : -half);
				line.to[k] = line.from[k];
			}

			line.to[axis] = centre[axis] + half;
			line.colour = colour;
			specialWorldLines.push_back(line);
		}
	}
}

// the model's names of the volume's two corners, for the kinds that have one (Volume of Death: volume_min / volume_max; Area Switch: trigger_min / trigger_max)
static bool VolumeNames(int32_t kind, char const **lo, char const **hi)
{
	if (kind == 77)
	{
		*lo = "volume_min";
		*hi = "volume_max";
		return true;
	}

	if (kind == 68)
	{
		*lo = "trigger_min";
		*hi = "trigger_max";
		return true;
	}

	return false;
}

// V (FUN_00535970's V key, FUN_00530900's, and the others): the current object's strategy gives the volume, and the editor takes the screen over
void VolumeBegin()
{
	OpenLevelFile *const open = LevelObjects_OpenForEdit();
	uint8_t selected[8];
	host::ObjectStrategy now;

	// the bytes as edited so far (the store keeps every edit until Save a copy; FindObjectStrategy alone would give the file's own bytes)
	if (!open || !SelectedObjectId(selected) || host::LookUpStrategyBytes(LevelObjects_Level(), host::LevelStore(open), selected, &now) != host::StrategyFound::Found || now.payload.size() < 12)
	{
		statusWords = "Select an object that has a strategy first";
		return;
	}

	int32_t const kind = *(int32_t const *)(now.payload.data() + 8);
	model::StrategyKind const *const kindModel = model::FindStrategyKind(kind);
	char const *loName = nullptr;
	char const *hiName = nullptr;

	if (!kindModel || !VolumeNames(kind, &loName, &hiName))
	{
		statusWords = "V : Edit Volume is for a strategy that has a volume (Area Switch, Volume of Death)";
		return;
	}

	// a Volume of Death and an Area Switch: V is read by their Edit views only (FUN_00535970 0x535b20; FUN_0052f700 0x52fd91 -> FUN_00530900, S-K68-10); on page 0 it does nothing (strategy-data.md S-59)
	if ((kind == 77 || kind == 68) && !(strategyEditFan && strategyEditKind == kind))
	{
		return;
	}

	model::Field const *loField = nullptr;
	model::Field const *hiField = nullptr;

	for (size_t i = 0; i < kindModel->fieldCount; i++)
	{
		if (strcmp(kindModel->fields[i].name, loName) == 0)
		{
			loField = &kindModel->fields[i];
		}

		if (strcmp(kindModel->fields[i].name, hiName) == 0)
		{
			hiField = &kindModel->fields[i];
		}
	}

	double const scale = local_scale > 0.0 ? local_scale : 1.0;
	double lo[3], hi[3];

	for (int axis = 0; axis < 3; axis++)
	{
		int32_t a = 0, b = 0;
		char const *why = nullptr;

		if (!loField || !hiField || !model::ReadFieldAxis(*kindModel, *loField, now.payload.data(), now.payload.size(), axis, &a, &why) ||
			!model::ReadFieldAxis(*kindModel, *hiField, now.payload.data(), now.payload.size(), axis, &b, &why))
		{
			statusWords = "Edit Volume: the volume's numbers can't be read";
			return;
		}

		lo[axis] = (a < b ? a : b) * scale;
		hi[axis] = (a < b ? b : a) * scale;
	}

	memcpy(volume.id, selected, sizeof(volume.id));
	memcpy(volume.lo, lo, sizeof(lo));
	memcpy(volume.hi, hi, sizeof(hi));

	// a box that is not empty (some corner number differs, 0x5277fa): FUN_00529280(cube, 0) puts the camera at the cube's place, its centre (FUN_00582f40 0x5830c4), less ten times the camera's
	// FORWARD axis (+0x50..+0x58, 16.16: 0x5292c1-0x529321; S-11, as Find Object's move, StrategyFlyTo: forward / 10 in the game's millimetres), its turn and look kept; the current object stays
	// (strategy-data.md S-VOL-2). Was: the camera AT the centre (its comment read +0x50.. as motion numbers, 0 at rest)
	if (theCamera && (lo[0] != hi[0] || lo[1] != hi[1] || lo[2] != hi[2]))
	{
		int32_t view[9];

		// the camera's OWN forward (inteng's +0x50..+0x58: its live matrix's third row), from its angles: not LevelView_CameraAxes, which reads the last DRAWN frame, and V is pressed in
		// a kind's Edit view, which drew no level (before the owner's box) and still need not have drawn the turn, so a turn made there would be missed (a skeptic's correction to the brief, 11-17)
		LevelView_MatrixOfAngles(theCamera->turn, theCamera->look, theCamera->roll, view);
		theCamera->x = (int)((lo[0] + hi[0]) / 2) - view[6] / 10;
		theCamera->y = (int)((lo[1] + hi[1]) / 2) - view[7] / 10;
		theCamera->z = (int)((lo[2] + hi[2]) / 2) - view[8] / 10;
		FlyCamera_Hold(theCamera);
	}
	volume.kind = kind;
	volume.face = -1;
	volume.module = -1;
	volume.objectPicked = false;
	volume.iconPicked = false;
	volume.last = 0;
	volume.on = true;
	strategyPick = 0;
	copyCollecting = false;
	statusWords = "Edit Volume: Return or the right button ends";
}

// the cube's twelve edges in red, the selected face's four in green (FUN_00583130's wire object; its items' colours are 0xff0000 and the selected face's 0x00ff00)
static void VolumeAddLines()
{
	if (!volume.on)
	{
		return;
	}

	int32_t c[2][3];

	for (int a = 0; a < 3; a++)
	{
		c[0][a] = (int32_t)volume.lo[a];
		c[1][a] = (int32_t)volume.hi[a];
	}

	for (int corner = 0; corner < 8; corner++)
	{
		for (int axis = 0; axis < 3; axis++)
		{
			if ((corner & (1 << axis)) != 0)
			{
				continue;
			}

			host::TrackLine line;

			for (int k = 0; k < 3; k++)
			{
				line.from[k] = c[(corner >> k) & 1][k];
				line.to[k] = line.from[k];
			}

			line.to[axis] = c[1][axis];
			line.colour = 0xFFFF0000u;
			specialWorldLines.push_back(line);
		}
	}

	if (volume.face >= 0 && volume.face < 6)
	{
		int const axis = volume.face / 2;
		int const side = volume.face % 2;
		int const u = (axis + 1) % 3;
		int const v = (axis + 2) % 3;

		for (int along = 0; along < 2; along++)
		{
			for (int other = 0; other < 2; other++)
			{
				host::TrackLine line;

				line.from[axis] = line.to[axis] = c[side][axis];

				// along 0: the edge runs in u at the v value `other`; along 1: it runs in v at the u value `other`
				int const run = along == 0 ? u : v;
				int const fixed = along == 0 ? v : u;

				line.from[run] = c[0][run];
				line.to[run] = c[1][run];
				line.from[fixed] = line.to[fixed] = c[other][fixed];
				line.colour = 0xFF00FF00u;
				specialWorldLines.push_back(line);
			}
		}
	}
}

// each frame: + / - move the selected face (FUN_005277c0 0x527bf2-0x527cf4)
static void VolumeFrame()
{
	if (!volume.on)
	{
		return;
	}

	ULONGLONG const now = GetTickCount64();
	double dt = volume.last ? (double)(now - volume.last) / 1000.0 : 0.0;
	double const longest = 6554.0 / 65536.0;   // 0x199a in 16.16: the frame time is held to 0.1 s

	volume.last = now;

	if (dt > longest)
	{
		dt = longest;
	}

	// the main keyboard's =/+ and - keys only (slots 0xd87afb / 0xd87afd = 0xd87a40 + VK 0xbb / 0xbd, FUN_0058c010 0x58c182); the numpad's + and - (slots 0xd87aab / 0xd87aad) stay the camera's
	bool const plus = keyDown[kKeyPlus];
	bool const minus = keyDown[kKeyMinus];

	if (volume.face < 0 || plus == minus || dt <= 0.0 || zoomStage != 0)   // no face moves while Insert's zoom waits (its own loop, S-VOL-11)
	{
		return;
	}

	double const step = (plus ? 1.0 : -1.0) * 2000.0 * dt * (ShiftDown() ? 10.0 : 1.0);   // 200000 inteng units a second = 2000 mm a second
	int const axis = volume.face / 2;

	if (volume.face % 2 == 0)
	{
		double const now_ = volume.lo[axis] - step;

		volume.lo[axis] = now_ >= volume.hi[axis] ? volume.hi[axis] : now_;
	}
	else
	{
		double const now_ = volume.hi[axis] + step;

		volume.hi[axis] = now_ < volume.lo[axis] ? volume.lo[axis] : now_;
	}
}

// Return or the right button: the cube's numbers go into the strategy (truncated to file units as inteng's __ftol does), the editor is let go (FUN_00583560 destroys the cube)
static void VolumeEnd()
{
	if (!volume.on)
	{
		return;
	}

	volume.on = false;
	volume.face = -1;
	volume.module = -1;
	volume.objectPicked = false;
	volume.iconPicked = false;

	OpenLevelFile *const open = LevelObjects_OpenForEdit();
	char const *loName = nullptr;
	char const *hiName = nullptr;

	if (!open || !VolumeNames(volume.kind, &loName, &hiName))
	{
		return;
	}

	double const scale = local_scale > 0.0 ? local_scale : 1.0;
	host::LevelStore store(open);
	bool good = true;
	char const *why = nullptr;

	for (int axis = 0; axis < 3 && good; axis++)
	{
		host::FieldEdit lowEdit, highEdit;

		lowEdit.field = loName;
		lowEdit.what = host::EditWhat::Axis;
		lowEdit.axis = axis;
		lowEdit.axisValue = (int32_t)(volume.lo[axis] / scale);
		highEdit.field = hiName;
		highEdit.what = host::EditWhat::Axis;
		highEdit.axis = axis;
		highEdit.axisValue = (int32_t)(volume.hi[axis] / scale);

		host::StrategyFound lookup;

		good = host::ApplyStrategyEdit(LevelObjects_Level(), volume.id, volume.kind, lowEdit, &store, &why, &lookup) == host::EditAnswer::Applied &&
			host::ApplyStrategyEdit(LevelObjects_Level(), volume.id, volume.kind, highEdit, &store, &why, &lookup) == host::EditAnswer::Applied;
	}

	static std::string endWords;

	endWords = good ? std::string("The volume is written into the strategy (kept in the editor's bytes until Save > Save)") : std::string("Edit Volume: ") + (why ? why : "the strategy would not take the box");
	statusWords = endWords.c_str();
}

// S, X and Return of the volume editor, and the keys of the screen it shadows (T, V, E: the loop reads none of them); true when the key is taken
static bool VolumeKey(WPARAM key)
{
	if (!volume.on)
	{
		return false;
	}

	// Insert's zoom waiting (S-VOL-11): its own loop FUN_00471cb0 reads only the mouse, the pointer and Escape (0x471cda-0x471f71), and a tapped key's slot is cleared at its key-up
	// (FUN_0058c5e0 0x58c6fe), so the editor's Return, S and X do nothing meanwhile, and Escape gives the zoom up
	if (zoomStage != 0 && (key == kKeyEnter || key == 'S' || key == 'X'))
	{
		return true;
	}

	if (zoomStage != 0 && key == kKeyEscape)
	{
		ZoomCancel();
		statusWords = "Zoom cancelled";
		return true;
	}

	if (key == kKeyEnter)
	{
		VolumeEnd();
		return true;
	}

	if (key == 'S' || key == 'X')
	{
		int32_t mins[3], maxs[3];

		if ((volume.module >= 0 && LevelView_ModuleBox(volume.module, mins, maxs)) || (volume.objectPicked && (volume.iconPicked ? StrategyIconBox(volume.object, mins, maxs) : LevelView_ObjectBox(volume.object, mins, maxs))))
		{
			for (int a = 0; a < 3; a++)
			{
				if (key == 'S')
				{
					volume.lo[a] = mins[a];
					volume.hi[a] = maxs[a];
				}
				else
				{
					volume.lo[a] = volume.lo[a] < mins[a] ? volume.lo[a] : mins[a];
					volume.hi[a] = volume.hi[a] > maxs[a] ? volume.hi[a] : maxs[a];
				}
			}
		}

		return true;
	}

	// Escape: the editor's loop reads none (S-VOL-11). Nor Tab, the mode's way back to Object Placement on a Strategy Data entered from there (FUN_00524e90 0x524eca), a
	// reader the editor's loop never calls. Before (found 2026-12-11), Tab here was that reader's Tab: with a change it asked to save first, and the screen was left (at
	// once, or on either answer) with the editor still on
	return key == 'T' || key == 'V' || key == 'E' || key == kKeyEscape || key == kKeyTab;
}

// a click in the volume editor: no Shift picks a module (FUN_00559720; nothing hit lets it go), Shift picks the cube's face the line meets first (FUN_00559a60)
static void VolumeClick(host::PickReport const &report, bool shift, int32_t x, int32_t y, int32_t viewWidth, int32_t viewHeight)
{
	if (!shift)
	{
		// FUN_00559720 gives the record under the pointer, module or object (0x527a5b): it is the picked one (strategy-data.md S-VOL-4). Its records are inteng's display blocks, the editor's
		// icons among them (a virtual object, a generator, a bad guy, a sound, a particle generator), so an icon nearer than what the level's pick met is the record, as on the screen's own
		// click (StrategyIconUnderClick; Drake 11-17: the icons could not be picked here). S / X then take the icon's drawn box (StrategyIconBox; inteng's record box, 0x527b51-0x527ba4).
		// NAMED: a placed hierarchy's icon (shape 4, PLACHIER, 0x53b66c) is not drawn on Strategy Data in ours (SpecialIconTriangles' !strategy gate), so it cannot be picked here
		uint8_t icon[8];
		bool const levelHit = report.found == host::PickFound::Module || report.found == host::PickFound::Object;

		if (StrategyIconUnderClick(x, y, viewWidth, viewHeight, levelHit ? report.distance : -1, icon))
		{
			volume.module = -1;
			volume.objectPicked = true;
			volume.iconPicked = true;
			memcpy(volume.object, icon, sizeof(volume.object));
			return;
		}

		if (report.found == host::PickFound::Module)
		{
			volume.module = report.moduleIndex;
			volume.objectPicked = false;
			volume.iconPicked = false;
		}
		else if (report.found == host::PickFound::Object)
		{
			volume.module = -1;
			volume.objectPicked = true;
			volume.iconPicked = false;
			memcpy(volume.object, report.objectId, sizeof(volume.object));
		}
		else if (report.found == host::PickFound::Nothing || report.found == host::PickFound::NoLine)
		{
			volume.module = -1;
			volume.objectPicked = false;
			volume.iconPicked = false;
		}

		return;
	}

	host::PickRay ray;

	if (!PickGame_RayAtClick(x, y, viewWidth, viewHeight, &ray))
	{
		volume.face = -1;
		return;
	}

	int best = -1;
	double bestT = 1e300;

	for (int face = 0; face < 6; face++)
	{
		int const axis = face / 2;
		double const plane = face % 2 == 0 ? volume.lo[axis] : volume.hi[axis];

		if (ray.direction[axis] == 0)
		{
			continue;
		}

		double const t = (plane - ray.from[axis]) / (double)ray.direction[axis];

		if (t <= 0.0 || t >= bestT)
		{
			continue;
		}

		bool inside = true;

		for (int other = 0; other < 3 && inside; other++)
		{
			if (other == axis)
			{
				continue;
			}

			double const at = ray.from[other] + ray.direction[other] * t;

			inside = at >= volume.lo[other] && at <= volume.hi[other];
		}

		if (inside)
		{
			best = face;
			bestT = t;
		}
	}

	volume.face = best;
}

// STRATEGY DATA'S VIEW DISTANCE (strategy-data.md S-53 / S-54 / S-65): the screen's frame FUN_00522980 (0x5229a0-0x5229e0) and the sub-loops' FUN_00529370 (0x52940b-0x52944b): H held (slot 0xd87a88) adds 500000 to
// the shared distance DAT_005fd678 (1,000,000 at the start) each frame, N held (0xd87a8e) takes 500000 away, never below 0; then FUN_00522a30 every frame: a module whose distance from the camera, less its radius (+0x100),
// is not under the distance is not drawn. A kind's Edit view runs its own loop (FUN_0058b700 only): no H / N and no culling pass while it is up.
// THE EDITOR'S ICONS ARE NEVER CULLED (S-65, read 11-18): FUN_00522a30 0x522a48 looks only at records whose shape (+0, the map block's shape, FUN_004b2590 0x4b268a) is at or after DAT_008f588c, the
// level's first shape: FUN_0042c700 puts inteng's 0x13 built-in shapes first and gives back 0x13 (0x42c7ca), which FUN_0046e700 keeps there (0x46ed8e). The icons of the virtual objects (13), generators
// (3), bad guys (7), sounds (8), particle generators (2) and placed hierarchies (4) are built-in shapes (editor_icons.h), so the distance never hides them: SpecialIconTriangles hides them by distance
// only off Strategy, as ours always did. NAMED: a record flagged 0x800000 (+0x64) is ALWAYS hidden (0x522a79: the flag sends it to +0x5c |= 4 whatever its distance); ours has no such flag.
static bool strategyDistanceApplied = false;

static void StrategyViewDistanceEveryFrame()
{
	if (!OnStrategyScreen())
	{
		if (strategyDistanceApplied)
		{
			strategyDistanceApplied = false;
			LevelView_HideBeyond(false, 0);
		}

		return;
	}

	// a kind's Edit view reads neither H nor N; the volume editor, the collector and the object pick it starts are FUN_00529370's loops, where H / N and the hiding go on (S-VOL-11, Drake 11-17;
	// S-57, Bishop 11-18)
	if (strategyEditFan && !StrategyInASubLoop())
	{
		return;
	}

	if (!AMenuIsOpen() && !ADialogIsOpen() && promptFor == kPromptNone && (keyDown['H'] || keyDown['N']))
	{
		// one frame of the keys: the step asks first whether it would pass an end (view_distance_step.h)
		viewDistance = host::ViewDistance_Stepped(viewDistance, keyDown['H'] != 0, keyDown['N'] != 0);
	}

	LevelView_HideBeyond(true, viewDistance / 100);   // inteng's DAT_005fd678 is 100 to the millimetre (H-6, merged 399a933); the hiding is in millimetres: 1,000,000 = 10 m
	strategyDistanceApplied = true;
}

// THE HUB'S VIEW DISTANCE (row ML-E-11 of module-linking-map-dietrich.md): the hub's frame FUN_004452b0, after its commands, adds 500,000 to the shared distance DAT_005fd678 for
// each frame H is held (slot 0xd87a88, 0x446ada-0x446ae3) and takes 500,000 away for N (0xd87a8e, 0x446af3-0x446af7, never below 0); then EVERY frame, with no switch, FUN_00444b70
// (LAB_00446c46) hides each record whose distance from the camera, less its radius, is at least the distance (the same rule as Module Linking's FUN_004c36f0; 100 to the millimetre,
// row ML-E-7): 1,000,000 = 10 m. (Until 2026-11-16 ours' hub drew every module at any distance and had no H / N: going hub -> Module Linking looked as if the map vanished.)
static bool hubDistanceApplied = false;

static void HubViewDistanceEveryFrame()
{
	// THE HUB'S START (FUN_00447550: the editor's first screen, and every mode's way back to it): the read-only box (TB-C10) once each time the hub begins with a level
	static size_t hubStartScreen = (size_t)-1;
	static File_Chunk *hubStartLevel = nullptr;
	bool const hubStarts = barScreen == host::kIntengHub && LevelObjects_Level() && (hubStartScreen != host::kIntengHub || hubStartLevel != LevelObjects_Level());

	hubStartScreen = barScreen;
	hubStartLevel = LevelObjects_Level();

	if (hubStarts)
	{
		HubReadOnlyBox();
	}

	if (barScreen != host::kIntengHub || !LevelObjects_Level())
	{
		if (hubDistanceApplied)
		{
			hubDistanceApplied = false;
			LevelView_HideBeyond(false, 0);
		}

		return;
	}

	if (!AMenuIsOpen() && !ADialogIsOpen() && promptFor == kPromptNone && (keyDown['H'] || keyDown['N']))
	{
		// one frame of the keys: the step asks first whether it would pass an end (view_distance_step.h)
		viewDistance = host::ViewDistance_Stepped(viewDistance, keyDown['H'] != 0, keyDown['N'] != 0);
	}

	LevelView_HideBeyond(true, viewDistance / 100);
	hubDistanceApplied = true;
}

static bool OnAPlacementScreen()
{
	return barScreen < host::kIntengScreenCount && (strcmp(host::kIntengScreens[barScreen].name, "Object Placement") == 0 || strcmp(host::kIntengScreens[barScreen].name, "Placement mode 1 (sounds)") == 0);
}

// The EDITOR OBJECTS' ICONS (editor_icons.h): every special object is drawn as inteng's own built-in shape for its kind, filled, flat-coloured, at its place and turn; the selected one flashes (white, then its colours, every
// three frames, as the light markers do). Object Placement draws all five kinds (its sounds screen only the sounds); Strategy Data draws the generators, bad guys, sounds, particle generators and the virtual objects.
void SpecialIconTriangles(std::vector<LevelViewTriangle> *triangles, uint32_t frame, bool strategy, std::vector<IconForPick> *forPick)
{
	OpenLevelFile *const open = LevelObjects_OpenForEdit();

	if (!forPick) { host::MovableLive_ForgetDrawn(); }   // the harness's currenticon: noted again below for the current thing it draws (movable_live.h)

	if (!open || !open->Level())
	{
		return;
	}

	// read again on every change of the level (Changes(): Generation() misses a same-size edit, and a moved place is one: the icon stayed where it was until a save)
	if (specialMarkersOpen != open || specialMarkersFor != open->Changes() || specialMarkersGeneration != open->Generation())
	{
		specialMarkers.clear();
		host::SpecialObjects_Read(open, &specialMarkers);
		specialMarkersOpen = open;
		specialMarkersFor = open->Changes();
		specialMarkersGeneration = open->Generation();
	}

	double const scale = local_scale > 0.0 ? local_scale : 1.0;
	bool const soundsOnly = !strategy && strcmp(host::kIntengScreens[barScreen].name, "Object Placement") != 0;
	// Which icon is RED (S-62): the current one; but while Strategy Data's collector runs, its members are and the current is not (FUN_00526bf0 FUN_00529470 on each member;
	// Copy took the source's red off first, 0x5283a5)
	auto const isRed = [strategy](bool current, uint8_t const *id)
	{
		// in the volume editor the ONLY red record is the one it picked (FUN_005277c0 0x527a8b FUN_00529470 on it, an icon too, S-VOL-4): the view's own object lost its red before the view
		// ran (FUN_00528830 0x52897d / FUN_005286b0 0x5286d7), so the subject's icon is not red (a review of S-VOL-4, 11-17: it stayed red)
		if (strategy && volume.on)
		{
			return volume.objectPicked && memcmp(volume.object, id, 8) == 0;
		}

		if (!(strategy && copyCollecting))
		{
			return current;
		}

		for (CopyTarget const &target : copyTargets)
		{
			if (memcmp(target.id, id, 8) == 0)
			{
				return true;
			}
		}

		return false;
	};
	// the triangle hook takes 65536 at most (avpx editor-world-triangles): the objects NEAREST the camera are given first, each whole
	struct Piece { double away; int group; uint8_t id[8]; std::vector<host::IconWorldTriangle> triangles; };
	std::vector<Piece> pieces;
	double const eye[3] = { theCamera ? (double)theCamera->x : 0.0, theCamera ? (double)theCamera->y : 0.0, theCamera ? (double)theCamera->z : 0.0 };

	for (size_t markerAt = 0; markerAt < specialMarkers.size(); markerAt++)
	{
		host::SpecialObject const &o = specialMarkers[markerAt];
		int shape = 0;

		switch (o.kind)
		{
		case host::SpecialKind::Generator: shape = 3; break;
		case host::SpecialKind::BadGuy: shape = 7; break;
		case host::SpecialKind::PlayerStart: shape = strategy ? 0 : 9; break;
		case host::SpecialKind::Sound: shape = 8; break;
		case host::SpecialKind::ParticleGenerator: shape = 2; break;
		}

		if (shape == 0 || (soundsOnly && o.kind != host::SpecialKind::Sound))
		{
			continue;
		}

		// the one a gizmo drag is moving is drawn where the drag has it (movable_live.h; the owner, 11-19: "the object doesn't move with it")
		host::MovablePose live;
		bool const isLive = host::MovableLive_PoseOfSpecial(o.kind, o.number, &live);
		double const place[3] = { (isLive ? live.place[0] : o.place[0]) * scale, (isLive ? live.place[1] : o.place[1]) * scale, (isLive ? live.place[2] : o.place[2]) * scale };
		double axes[9];
		bool haveAxes = false;

		if (o.kind == host::SpecialKind::Generator || o.kind == host::SpecialKind::BadGuy)
		{
			// about the vertical axis by the heading (4096 to a turn), as the game makes the thing's matrix: CreateEulerMatrix turned the other way round
			// (movable_matrix.h Movable_MatrixOfHeading; bh_agun.cpp:372-374 for a sentry gun). While a drag holds it, by that drag's turn. (Changed 2026-12-17
			// for issue #171: the icon was drawn by CreateEulerMatrix itself, not turned round, so it faced the mirror of the game's way, (-sin, 0, cos) for
			// (sin, 0, cos), at every heading but 0 and 2048; and it stood still during a drag.)
			int32_t headingMatrix[9];

			if (isLive) { host::Movable_MatrixOfTurn(live.turn, headingMatrix); } else { host::Movable_MatrixOfHeading(o.heading, headingMatrix); }

			haveAxes = host::Movable_MatrixAxes(headingMatrix, axes);
		}
		else if (o.kind == host::SpecialKind::ParticleGenerator)
		{
			// its live turn is its PARGENDA turn as the gizmo has it (movable_special.cpp)
			haveAxes = host::TrackPlay_QuatAxes(isLive ? live.turn : o.turn, axes);
		}
		else if (o.kind == host::SpecialKind::PlayerStart)
		{
			// turned by its AVPSTART matrix, which the game takes as the player's own (its reader leaves o.turn the identity, so the icon never turned: Bishop's item 4, 11-19); while a
			// drag holds it, by the matrix that drag's turn is written as (movable_matrix.h)
			int32_t startMatrix[9];

			if (isLive) { host::Movable_MatrixOfTurn(live.turn, startMatrix); } else { memcpy(startMatrix, o.matrix, sizeof(startMatrix)); }

			haveAxes = host::Movable_MatrixAxes(startMatrix, axes);
		}

		bool const current = !strategy && specialMode.haveCurrent && specialMode.kind == o.kind && specialMode.number == o.number;

		if (current && !forPick) { host::MovableLive_NoteDrawn(o.kind == host::SpecialKind::PlayerStart ? "player start" : o.kind == host::SpecialKind::ParticleGenerator ? "particle generator" : o.kind == host::SpecialKind::Sound ? "sound" : o.kind == host::SpecialKind::BadGuy ? "bad guy" : "generator", place, haveAxes ? axes : nullptr); }

		// Object Placement's view distance (FUN_004dd2f0): an object whose distance from the camera less its radius is not below the distance is hidden; the current object never is
		if (!strategy && placementHideOn && !current)
		{
			double const dx = place[0] - eye[0], dy = place[1] - eye[1], dz = place[2] - eye[2];

			if (sqrt(dx * dx + dy * dy + dz * dz) - host::EditorIcon_Radius(shape) >= (double)PlacementHideDistance())
			{
				continue;
			}
		}

		Piece piece;

		piece.group = (int)markerAt;   // the triangle group is the marker's place in the list: its label asks LevelView_TriangleGroupPixels with the same number
		memcpy(piece.id, o.id, sizeof(piece.id));

		// an enemy or a generator is named by the game's own ID (Strategy Data selects it by that, and finds its strategy in the AVPGENEX of its name)
		if (o.kind == host::SpecialKind::Generator || o.kind == host::SpecialKind::BadGuy)
		{
			GeneratorIdsRefresh(open);

			if (generatorIdsByName.count(o.name))
			{
				memcpy(piece.id, generatorIdsByName[o.name].data(), sizeof(piece.id));
			}
		}

		uint32_t const flash = isRed(current, piece.id) ? 0xFFFF0000u : 0u;   // the current object steady RED (OP-106: 0x4e4f40 sets block +0x64 bit 0x40000000, drawn 0xff0000 by FUN_004a7cd0 0x4a7eca)

		piece.away = (place[0] - eye[0]) * (place[0] - eye[0]) + (place[1] - eye[1]) * (place[1] - eye[1]) + (place[2] - eye[2]) * (place[2] - eye[2]);
		host::EditorIcon_Add(shape, place, haveAxes ? axes : nullptr, flash, &piece.triangles);
		pieces.push_back(piece);
	}

	// the placed hierarchies of Object Placement: the editor's icon shape 4 at the place, turned by the PLACHIDT's turn, red when current, under the view distance rule (no name label: NAMED)
	if (!strategy && !soundsOnly && !forPick)
	{
		// the list PlacementFrame keeps (read again only when the level changes: not each frame)
		std::vector<host::PlacedHierarchyInfo> const &hierarchies = placementHierarchies;

		for (host::PlacedHierarchyInfo const &one : hierarchies)
		{
			// the one a gizmo drag is moving is drawn where the drag has it (movable_live.h)
			host::MovablePose live;
			bool const isLive = host::MovableLive_PoseOfHierarchy(one.id, one.number, &live);
			double const place[3] = { (isLive ? live.place[0] : one.place[0]) * scale, (isLive ? live.place[1] : one.place[1]) * scale, (isLive ? live.place[2] : one.place[2]) * scale };
			double axes[9];
			bool const haveAxes = host::TrackPlay_QuatAxes(isLive ? live.turn : one.turn, axes);
			bool const current = placedHierarchyCurrent == (int)one.number;
			int32_t modelAt[3];

			// its MODEL, while shown in its place (PH-1), is kept where the drag has it, else where the level holds it (written, Esc, Ctrl+Z: the list is read again on each change)
			if (current && placedHierarchyShown == (int)one.number && HierarchyView_IsShown()) { int32_t const at[3] = { (int32_t)place[0], (int32_t)place[1], (int32_t)place[2] }; HierarchyView_MovePlaced(at, isLive ? live.turn : one.turn); }

			// the harness's currenticon (movable_live.h): its model when that is shown in its place (PH-1), else its icon
			if (current && placedHierarchyShown == (int)one.number && HierarchyView_ShownPlace(modelAt)) { double const at[3] = { (double)modelAt[0], (double)modelAt[1], (double)modelAt[2] }; host::MovableLive_NoteDrawn("hierarchy model", at); }
			else if (current) { host::MovableLive_NoteDrawn("placed hierarchy", place); }

			// PH-1: while it is current its model is shown and its own icon is not (FUN_004e9520 0x4e95ac: the object's record +0x64 |= 0x800000)
			if (current && placedHierarchyShown == (int)one.number && HierarchyView_IsShown())
			{
				continue;
			}

			if (placementHideOn && !current)
			{
				double const dx = place[0] - eye[0], dy = place[1] - eye[1], dz = place[2] - eye[2];

				if (sqrt(dx * dx + dy * dy + dz * dz) - host::EditorIcon_Radius(4) >= (double)PlacementHideDistance())
				{
					continue;
				}
			}

			Piece piece;

			piece.group = -1;
			memcpy(piece.id, one.id, sizeof(piece.id));
			piece.away = (place[0] - eye[0]) * (place[0] - eye[0]) + (place[1] - eye[1]) * (place[1] - eye[1]) + (place[2] - eye[2]) * (place[2] - eye[2]);
			host::EditorIcon_Add(4, place, haveAxes ? axes : nullptr, isRed(current, piece.id) ? 0xFFFF0000u : 0u, &piece.triangles);
			pieces.push_back(piece);
		}
	}

	if (strategy)
	{
		std::vector<host::VirtualObjectInfo> virtuals;

		if (host::VirtualObject_List(open, &virtuals))
		{
			host::Selected const selected = host::Selection_Get();

			for (host::VirtualObjectInfo const &v : virtuals)
			{
				// the one a gizmo drag is moving is drawn where the drag has it (movable_live.h)
				host::MovablePose live;
				bool const isLive = host::MovableLive_PoseOfVirtual(v.id, &live);
				double const place[3] = { (isLive ? live.place[0] : v.place[0]) * scale, (isLive ? live.place[1] : v.place[1]) * scale, (isLive ? live.place[2] : v.place[2]) * scale };

				// a virtual object's record is coloured as every record of the screen (S-61 / S-62): the CURRENT one red (+0x64 0x40000000 -> FUN_004a7cd0 0x4a7eca item 0x80 -> FUN_004980f0
				// 0xff0000), else one holding a strategy green (FUN_00522680 0x522935 0x2000000 -> item 0x100 -> 0x00ff00), else its own colours
				bool const current = selected.kind == host::SelectedKind::Object && memcmp(selected.objectId, v.id, sizeof(v.id)) == 0;

				if (current && !forPick) { host::MovableLive_NoteDrawn("virtual object", place); }
				uint32_t const tint = isRed(current, v.id) ? 0xFFFF0000u : (v.hasStrategy ? 0xFF00FF00u : 0u);

				Piece piece;

				piece.group = -1;
				memcpy(piece.id, v.id, sizeof(piece.id));
				piece.away = (place[0] - eye[0]) * (place[0] - eye[0]) + (place[1] - eye[1]) * (place[1] - eye[1]) + (place[2] - eye[2]) * (place[2] - eye[2]);
				host::EditorIcon_Add(13, place, nullptr, tint, &piece.triangles);
				pieces.push_back(piece);
			}
		}
	}

	if (forPick)
	{
		for (Piece const &piece : pieces)
		{
			IconForPick one;

			memcpy(one.id, piece.id, sizeof(one.id));
			one.triangles = piece.triangles;
			forPick->push_back(std::move(one));
		}

		return;
	}

	std::sort(pieces.begin(), pieces.end(), [](Piece const &a, Piece const &b) { return a.away < b.away; });

	// which objects are drawn: the nearest first, each whole, while the hook's 65536 last
	std::vector<Piece const *> kept;
	size_t keptTriangles = triangles->size();

	for (Piece const &piece : pieces)
	{
		if (keptTriangles + piece.triangles.size() > 65536)
		{
			continue;
		}

		keptTriangles += piece.triangles.size();
		kept.push_back(&piece);
	}

	// THE DEPTH (the owner: "do they have Z depth or draw on top of each other?"). inteng's icons are display blocks in the game's scene, drawn with the depth buffer, so a nearer
	// icon hides a farther one. The avpx hook draws our triangles in the order given, compared with the level's depth (a wall hides them) but not written into it, so where two
	// overlap the one drawn LAST is seen. They were given nearest first, so a farther icon was painted over a nearer one (a V made Behind another, seen from behind, looked to
	// be behind it). So they are given FARTHEST FIRST, the painter's order: the farthest object first, and each object's own faces farthest first too, so a nearer face is
	// drawn over a farther one. (NAMED: the order is by each face's middle, as a painter's is; two faces that cross each other can't be put right by any order.)
	// DEBT (Frost's NIT on 5c2283d6): the EXACT fix is in avpx, the hook writing the depth buffer for these triangles (d3d_render.cpp DrawEditorWorldTriangles,
	// D3DRS_ZWRITEENABLE TRUE): a scratch build of it read the same numbers as this order on every depth scenario (Drake, 2026-11-25). For when avpx is next changed.
	auto const distance = [&eye](int32_t const a[3], int32_t const b[3], int32_t const c[3])
	{
		double sum = 0.0;

		for (int axis = 0; axis < 3; axis++)
		{
			double const middle = ((double)a[axis] + (double)b[axis] + (double)c[axis]) / 3.0 - eye[axis];

			sum += middle * middle;
		}

		return sum;
	};

	for (size_t k = kept.size(); k-- > 0; )
	{
		std::vector<host::IconWorldTriangle> faces = kept[k]->triangles;

		std::stable_sort(faces.begin(), faces.end(), [&distance](host::IconWorldTriangle const &x, host::IconWorldTriangle const &y)
		{
			return distance(x.a, x.b, x.c) > distance(y.a, y.b, y.c);
		});

		for (host::IconWorldTriangle const &t : faces)
		{
			LevelViewTriangle one;

			memcpy(one.a, t.a, sizeof(one.a));
			memcpy(one.b, t.b, sizeof(one.b));
			memcpy(one.c, t.c, sizeof(one.c));
			one.colour = t.colour;
			one.group = kept[k]->group;
			triangles->push_back(one);
		}
	}
}

void AddSpecialMarkers(const ui::PanelLayout &layout, host::PaintText *lines, size_t *lineCount, host::PaintBox *boxes, size_t *boxCount)
{
	specialWorldLines.clear();
	SpecialWorldLinesFlush flushLines;

	// the volume editor: the cube, and the face that + / - move
	VolumeFrame();
	VolumeAddLines();

	// the object that is being flown (J) is marked where it is now
	if (flyOn && !flyReal)
	{
		AddCubeLines(flyWorld, 250, 0xFFFFFF00u);
	}

	if (barScreen >= host::kIntengScreenCount)
	{
		return;
	}

	char const *const screen = host::kIntengScreens[barScreen].name;

	if (strcmp(screen, "Track Editing") == 0)
	{
		return;   // the split screen stays on while a track is edited (inteng's 0x52 is in Track Editing's menu object too); the special markers are Object Placement's
	}

	if (strcmp(screen, "Object Placement") != 0 && strcmp(screen, "Placement mode 1 (sounds)") != 0)
	{
		placementSplit = false;     // leaving the screen puts the window back (FUN_004d5d80)
		return;
	}

	if (ShapePickerScreen_IsOpen())
	{
		return;   // the placement picker covers the view: no level marker or label through its grid (its first acceptance run showed "sound sound11" there)
	}

	if (placementSplit)
	{
		return;
	}

	OpenLevelFile *const open = LevelObjects_OpenForEdit();
	host::PickCamera camera;

	if (!open || !open->Level() || !PickGame_Camera(layout.view.width, layout.view.height, &camera))
	{
		return;
	}

	WaterGizmo_AddOutlines(camera, &specialWorldLines);   // the water surfaces' outlines and crosses (water_gizmo.h)
	WaterfallGizmo_AddOutlines(camera, &specialWorldLines);   // the waterfalls' outlines, pour arrows and crosses (waterfall_gizmo.h)

	// read again on every change of the level (Changes(): Generation() misses a same-size edit, and a moved place is one: the icon stayed where it was until a save)
	if (specialMarkersOpen != open || specialMarkersFor != open->Changes() || specialMarkersGeneration != open->Generation())
	{
		specialMarkers.clear();
		host::SpecialObjects_Read(open, &specialMarkers);
		specialMarkersOpen = open;
		specialMarkersFor = open->Changes();
		specialMarkersGeneration = open->Generation();
	}

	struct Seen
	{
		double depth;
		double x, y;
		size_t at;
	};

	std::vector<Seen> seen;
	double const scale = local_scale > 0.0 ? local_scale : 1.0;
	bool const soundsOnly = strcmp(screen, "Object Placement") != 0;

	for (size_t i = 0; i < specialMarkers.size(); i++)
	{
		host::SpecialObject const &o = specialMarkers[i];

		if (soundsOnly && o.kind != host::SpecialKind::Sound)
		{
			continue;
		}

		host::PickCentre centre = { { (int32_t)(o.place[0] * scale), (int32_t)(o.place[1] * scale), (int32_t)(o.place[2] * scale) } };
		double x = 0.0, y = 0.0;

		if (!host::PickCentre_Project(camera, centre, &x, &y) || x < 0 || y < 0 || x >= layout.view.width || y >= layout.view.height)
		{
			continue;
		}

		double const away[3] = { (double)centre.place[0] - camera.place[0], (double)centre.place[1] - camera.place[1], (double)centre.place[2] - camera.place[2] };
		Seen one = { away[0] * away[0] + away[1] * away[1] + away[2] * away[2], x, y, i };

		seen.push_back(one);
	}

	std::sort(seen.begin(), seen.end(), [](Seen const &a, Seen const &b) { return a.depth < b.depth; });

	for (Seen const &one : seen)
	{
		if (*boxCount + 1 > kPanelPassMostExtras || *lineCount + 1 > kPanelPassMostExtras)
		{
			break;
		}

		host::SpecialObject const &o = specialMarkers[one.at];
		bool const current = specialMode.haveCurrent && specialMode.kind == o.kind && specialMode.number == o.number;
		int32_t const half = current ? 6 : 4;
		uint32_t colour = 0xFFFFFFFFu;
		char const *tag = "start";

		switch (o.kind)
		{
		case host::SpecialKind::Generator: colour = 0xFF30D030u; tag = "gen"; break;
		case host::SpecialKind::BadGuy: colour = 0xFFE03030u; tag = "bad"; break;
		case host::SpecialKind::PlayerStart: colour = 0xFFFFFFFFu; tag = "start"; break;
		case host::SpecialKind::Sound: colour = 0xFF30D0E0u; tag = "sound"; break;
		case host::SpecialKind::ParticleGenerator: colour = 0xFFF0A030u; tag = "particle"; break;
		}

		(void)colour;   // the object is drawn as inteng's own icon (SpecialIconTriangles); the cube is gone

		// the name is drawn only when the object's icon is SEEN (an occlusion query on its triangles, a frame late): a wall hides the name as it hides the icon (Melanikus 2026-11-16: "make it have a Z")
		if (LevelView_TriangleGroupPixels((int)one.at) <= 0)
		{
			continue;
		}

		host::PaintText label;

		if (!placementText)
		{
			continue;
		}

		label.text = std::string(tag) + (o.name.empty() || o.kind == host::SpecialKind::PlayerStart ? std::string() : " " + o.name);
		label.x = (int32_t)one.x + half + 3;
		label.y = (int32_t)one.y - 7;
		lines[(*lineCount)++] = label;
	}
}

// (THE PANELS OF THE FRAME: in editor_panels.cpp)

// What the frame adds to the game's own: the panels' boxes and lines this frame (PlanThePanels), at the window's size
struct FramePanels
{
	int32_t width;
	int32_t height;
	PanelExtras extras;
};

static void AddThePanels(void *context)
{
	FramePanels const *const frame = (FramePanels const *)context;

	LevelView_BreakDrawEffects();   // Shape Mode's Play: the game's explosion and particles, moved and drawn inside the frame (level_view.h)

	if (frame)
	{
		if (host::VideoModeScreen_Is(barScreen))
		{
			host::VideoModeScreen_DrawUnder();   // the Video screen: the view black, the source's picture and its rectangle, under the panels (video_mode_screen.h)
		}

		if (onTextureMap && textureWindowOn)
		{
			TextureWindowDraw(frame->width, frame->height);
		}

		if (onTextureMap && textureChooserOn)
		{
			TextureChooserDraw(frame->width, frame->height);
		}

		WaterPictureGrid_Draw(frame->width, frame->height, (int32_t)barScreen);   // a water's or waterfall's pictures to pick by, while the grid is open (water_picture_grid.h)

		ShapePickerScreen_Frame(frame->width, frame->height);   // the placement picker's grid, while it is open (shape_picker_screen.h): its paint is in the panels' pass below

		if (onTextureMap && textureFlagList && !textureFlagLines.empty())
		{
			TextureWindowPaint_Lines(frame->width, frame->height, textureFlagLines, 8, 66);   // below the two menu bars
		}

		// AutoLink's display, while a run is on: the owner's grid of pictures, then over it inteng's counter and words (AD-5 .. AD-7); the menu bar and the dialogs over all
		AutoLinkShow_Draw(frame->width, frame->height);
		PlotPreviewView_DrawFrame(frame->width, frame->height);   // THE PLOT'S PREVIEW's white frame round its inset, under the bar and the dialogs (plot_preview_view.h)
		// the FMV preview: over the window that plays it, under its open list (Strategy's Message window); or, the Video mode's, on the screen under every panel, the bar
		// and every dialog (fmv_preview.h FmvPreviewLayer). THE PLACEMENT PICKER is painted between the view's panels and the overlay (panel_pass.h overPanels): over the
		// object's card and the list, under the bar and every dialog (the owner 11-23: "It should be drawing using inteng look and overlayed by our shapes")
		PanelPass_AddToFrame(frame->width, frame->height, frame->extras, host::FmvPreview_Draw, host::FmvPreview_DrawUnderThePanels, ShapePickerScreen_Paint);
		TextureColourDraw(frame->width, frame->height);   // Select Colour's grid, over the bars too (Shift+K, FUN_00560620)
	}
}
// (THE PROOF RUNS: in editor_proofs.cpp)

// THE LEVEL THE EDITOR HOLDS, AND ITS OPEN AND CLOSE (moved out of main() unchanged in order, 2026-11-22 by Melanikus (Dietrich), for All stock maps:
// Vasquez's plan, AvP-docs director/plan-all-stock-maps.md). main() opens the first level and closes the last through them, so a level can be
// closed and the next opened in the same sitting. heldLevel was main()'s own openLevel.
static std::unique_ptr<OpenLevelFile> heldLevel;

// main()'s open, as it was: the game's level for the view (LevelView_Open), the editor's hold of the same file, the camera and its file, the
// first frame's toggles, and the object list. False, with why, when the game's level can't be opened (main() then stops). ownFolder: the
// editor's own folder (the camera files are kept under it). openedByName: no
// file on the command line (the outside shapes are refreshed in memory); gouraudAsInteng: no -viewmode asked for another start
static bool OpenTheLevel(char const *levelName, FlyCamera *camera, char const *ownFolder, bool openedByName, long pictureAfter, bool gouraudAsInteng,
	std::string *outsideShapesWords, char *why, size_t whySize)
{
	openLevelName = levelName;
	viewWantsEveryObject = false;   // a new level asks again below (Drake's NIT 2 on 025a79b6: a flag left by the last level's failed reload carried over to this open)

	// THE SKY MAP WINDS belong to a level's bodies, by their numbers, and are held only while the editor runs (star_air.h): none set on a level before this one is this one's
	host::StarAir_ForgetWinds();

	if (!LevelView_Open(levelName, camera, why, whySize))
	{
		return false;
	}

	statusWords = LevelView_SayMissingPictures(statusWords);   // MISSING PICTURES: the user is told how many (level_view.h)
	statusWords = host::FmvScreens_SayAtOpen(theGameFolder, statusWords);   // VIDEO SCREENS that will stay still, and why (fmv_preview.h)
	statusWords = LevelView_SayMemory(statusWords);   // LEVEL MEMORY: blocks taken and MB free, after whatever else is said (level_view.h)

	// THE FIRST FRAME, as inteng's: the hub (FUN_00447550) ends with FUN_00470550(10), the camera from slot 10, which holds the origin (0, 0, 0) and the identity turn (DAT_00636f90 + 0x78,
	// DAT_005d3b38 + 0x168: nothing but a camera file beside the level, <RIFFNAME>.cam, written by inteng's own Exit, fills them in, and the level's CAMORIGN adds its offset to every slot
	// at FUN_00470950: both still to be read, the camera file by this editor never being written), and the Gouraud switch is OFF (lighting starts off: FUN_004d67f0's DAT_008f4f0c = 0). Every
	// other slot starts the same. (Joined 2026-11-16 by Melanikus (Dietrich), startup-trace.md section 6.)
	{
		FlyCamera const atTheOrigin = { 0, 0, 0, 0, 0, 0 };

		*camera = atTheOrigin;

		for (int slot = 0; slot <= 10; slot++)
		{
			cameraSlots[slot] = atTheOrigin;
			cameraSlotSet[slot] = true;
		}

		if (ViewToggles_Now().gouraud == host::Gouraud::On)
		{
			ViewToggles_UseNow(host::ViewToggle::GouraudSwitch);
		}
	}


	// A -picture run says at once where the level put things and where the camera starts (level_view.h), so a run cut short has it too.
	// (Added 2026-11-14 by Melanikus (Dietrich), F3.)
	if (pictureAfter)
	{
		printf("AVP_OpenInteng: start: %s\n", LevelView_StartWords());
		fflush(stdout);
	}

	// The level as the editor holds it (NotHeldWords says what a failure means): its file's bytes, and the chunks the game's own loader
	// made from exactly those bytes (level_file.h). LevelObjects_Hold opens it from the path the game loaded the level from, so the
	// picture and the objects are of one file, and hands it to the lookups (level_objects.h); the stock proof opens its levels through
	// the same call. It's let go of at the end, before the game's level is closed. (Added 2026-11-15 by Melanikus (Dietrich), after
	// checkpoint 1's hidden run found the object list empty: the game's own copy of the level's file is gone once the level is loaded.)
	heldLevel.reset(new OpenLevelFile);
	OpenLevelFile *const openLevel = heldLevel.get();
	const char *const notHeldWords = NotHeldWords(LevelObjects_Hold(openLevel));
	editedLevel = openLevel;

	// A LEVEL THE GAME REPAIRED AS IT LOADED IT (level_file.h RepairedAtOpen; R-RIF-2 item 7, added 2026-12-12): held as the game made it. The log and
	// a -picture run say how many pieces at once; the status line leads with it (below)
	static std::string repairedWords;
	repairedWords.clear();

	if (!notHeldWords && openLevel->RepairedAtOpen() > 0)
	{
		unsigned long const pieces = openLevel->RepairedAtOpen();

		repairedWords = "The game left out or repaired " + std::to_string(pieces) + (pieces == 1 ? " piece" : " pieces") +
			" of this level as it loaded it (its log names them): the editor holds the level as the game made it, and a save writes it so";
		LogString("level: " + repairedWords);

		if (pictureAfter)
		{
			printf("AVP_OpenInteng: repaired at open: %lu pieces left out or repaired by the game; the level held as the game made it\n", pieces);
			fflush(stdout);
		}
	}

	// SET PARENT'S STORAGE CUBE (TakeTheCageAtOpen, above): its objects put back where the game puts them, before anything holds the level's chunks, as the level
	// as opened (not a change). The game's view loaded the FILE, with the cage: it is given the working bytes on the next frame (viewChanges below)
	unsigned const changesAsLoaded = openLevel->Changes();
	bool const cageTaken = !notHeldWords && TakeTheCageAtOpen(openLevel);

	// OP-137 / OP-137a (inteng FUN_005149e0 -> FUN_00512fc0(0) while the rif is read): the open path refreshes the editor's own copy of the file with OutsideShapes_RefreshFile BEFORE the
	// game loads it for the view, so the view and this held level are both read from the refreshed bytes (the call is just after OpenWith_TakeLevel; the refresh itself is not done here).
	copySavedChanges = openLevel->Changes();   // Move relative and Name object change its bytes (M-1)
	declinedChanges = ~0u;   // a No said for the level before goes with it
	viewChanges = cageTaken ? changesAsLoaded : openLevel->Changes();   // the game's view is of these bytes (ShowTheWorkingBytes); of the file's, with the cage, when the cage was taken
	ViewKey_AtOpen(openLevel, !notHeldWords && !cageTaken);   // and its key (editor_screen_keys.cpp: a change of the sky alone doesn't load the view again); none with the cage taken

	// OP-137b (Bishop's ruling Q2, 11-17: EVERY open path, as inteng refreshes at every load, FUN_005149e0): a level opened by its NAME from the data folder (Level=, no file on the command
	// line) is never written, so its outside shapes are brought up to date on the HELD level, in memory (ReplaceLevel). Its Changes() then differs from the view's, so the view loads those
	// working bytes on the next frame (ShowTheWorkingBytes); a save writes them, to the copy the user picks. The double-click path did it on the editor's own copy, above.
	if (openedByName && !notHeldWords)
	{
		std::vector<std::string> refreshed;

		if (OutsideShapesUpdate(openLevel, false, std::string(), nullptr, nullptr, &refreshed) > 0)
		{
			*outsideShapesWords = OutsideShapesWordsOf(refreshed);
		}
	}

	// THE CAMERA FILE (inteng, FUN_00470950): the eleven saved camera places of this level, from <RIFFNAME>.cam, read after the first frame's camera is set (so they are used from the next F key or mode start). Ours is read from and
	// written to the editor's own folder (camera_file.h says what is named); written at every slot save and when the program ends (WriteTheCameraFile, FUN_00470610).
	cameraFileName.clear();
	cameraFolder = std::string(ownFolder) + "camera\\";
	cameraFileOffset[0] = cameraFileOffset[1] = cameraFileOffset[2] = 0;

	if (host::CameraFile_Name(LevelObjects_Level(), &cameraFileName))
	{
		host::CameraFileSlot loaded[host::kCameraFileSlots];

		host::CameraFile_Offset(LevelObjects_Level(), cameraFileOffset);

		if (host::CameraFile_Read(cameraFolder + cameraFileName, cameraFileOffset, loaded))
		{
			for (size_t s = 0; s < host::kCameraFileSlots; s++)
			{
				cameraSlots[s] = CameraOfFileSlot(loaded[s]);
				cameraSlotSet[s] = true;
			}

			if (pictureAfter)
			{
				printf("AVP_OpenInteng: camera file: read %s\n", cameraFileName.c_str());
				fflush(stdout);
			}
		}
	}

	// A file of objects with no modules (the HUD weapons, the character models) draws nothing through the game's modules: every object of it is made a display block of the game's own, where the file puts it
	// (hierarchy_view.h, ModelObjects_Build), and the camera starts in front of them all. (Added 2026-11-15 by Melanikus (Frost), the marwep fix.)
	if (pictureAfter)
	{
		printf("AVP_OpenInteng: model objects: the game has %d modules (ModuleArraySize)\n", (int)LevelView_ModuleCount());
		fflush(stdout);
	}

	// inteng starts with LIGHTING OFF in every file (Misc > Lighting, item 0x54, FUN_004d67f0 (0x4d67f0): its flag DAT_008f4f0c is 0 in .bss at the start and FUN_004d68e0 ticks the item from it at 0x4d8409; with the flag 0 the
	// function keeps the textured polygons plain, item types 6 -> 5 and 0x18 -> 7): textures at their full colours, unshaded. The editor's Gouraud switch is that item; a -viewmode on the command line is what a person asked for and is kept.
	// (Bishop 11-16 00:05, Melanikus's rule 10a: no substitutes. Added 2026-11-15 by Melanikus (Frost).)
	if (gouraudAsInteng && ViewToggles_Now().gouraud == host::Gouraud::On)
	{
		statusWords = ViewToggles_UseNow(host::ViewToggle::GouraudSwitch);
	}

	bool anyModule = false;

	for (int32_t m = 0; m < LevelView_ModuleCount() && !anyModule; m++)
	{
		std::string moduleName;

		anyModule = LevelView_ModuleName(m, &moduleName);   // a module the game has in play (the game's own array always holds its terminator)
	}

	if (!anyModule && LevelObjects_Level())
	{
		std::string said;
		size_t const made = ModelObjects_Build(LevelObjects_Level(), &said);

		LevelView_DrawObjectsOutsideModules(made > 0);
		int32_t mins[3], maxs[3];

		if (pictureAfter)
		{
			printf("AVP_OpenInteng: model objects: %s\n", said.c_str());
			fflush(stdout);
		}

		if (made > 0)
		{
			ModelObjects_Bounds(mins, maxs);

			// WHERE inteng puts the camera when a file opens (traced from inteng.exe): FUN_00447d50 (the file open) loads the file (FUN_0042b8c0), then FUN_00447550 (the hub's set-up) restores the camera from SLOT 10 (FUN_00470550(10): the
			// position at DAT_00636f90 + 10 x 12 and the 3 x 3 matrix at DAT_005d3b38 + 10 x 36 into the camera object, DAT_00962304's +0x68), and only then FUN_00470950 reads the file's saved camera slots (a file named after the RIF, never
			// applied until an F key). The slots start as zero places and identity matrices (inteng.exe's .bss and .data), so a file opened first, with no camera file, shows from 0 0 0, looking along +z, level. The objects of a
			// file are drawn where the file puts them.
			camera->x = 0;
			camera->y = 0;
			camera->z = 0;
			camera->turn = 0;
			camera->look = 0;
			FlyCamera_Hold(camera);

			if (pictureAfter)
			{
				printf("AVP_OpenInteng: model objects: bounds %d %d %d to %d %d %d; the camera at %d %d %d (inteng's slot 10: the origin, level); Gouraud switched off as inteng's Lighting starts\n", (int)mins[0], (int)mins[1], (int)mins[2], (int)maxs[0], (int)maxs[1], (int)maxs[2], camera->x, camera->y, camera->z);
				fflush(stdout);
			}
		}
	}

	// THE STAR SYSTEM brought up to date as the level opens (star_home.h StarRecords_UpdateAtOpen; 2026-12-08): an older one updated, or cleared, in the
	// level held (written at File > Save); its words on the line before the rest
	static std::string starRecordsWords;

	starRecordsWords = notHeldWords ? std::string() : host::StarRecords_UpdateAtOpen(openLevel);

	if (!starRecordsWords.empty())
	{
		LogString("star system: " + starRecordsWords);

		if (statusWords && statusWords[0])
		{
			starRecordsWords += std::string(" - ") + (char const *)statusWords;
		}

		statusWords = starRecordsWords.c_str();
	}

	// OP-140 (Bishop's ruling 11-17, a named difference): which outside shapes the open brought up to date; after the start's Gouraud words, and a level not held says so over it
	if (!outsideShapesWords->empty())
	{
		// whatever the start put on the line stays after them: a -viewmode's words (open-path-6), how many pictures are missing
		// (LevelView_SayMissingPictures, which hands back words of its own, so the warning can't be told by its pointer: 11-18, after bishop-int's ad73774b)
		if (statusWords && statusWords[0])
		{
			*outsideShapesWords += std::string(" - ") + (char const *)statusWords;
		}

		statusWords = outsideShapesWords->c_str();
	}

	// The words for a level the game repaired (above) lead the line, with whatever was on it after them
	if (!repairedWords.empty())
	{
		if (statusWords && statusWords[0])
		{
			repairedWords += std::string(" - ") + (char const *)statusWords;
		}

		statusWords = repairedWords.c_str();
	}

	if (notHeldWords)
	{
		statusWords = notHeldWords;
	}

	// The object list, from the level just opened (level_objects.h). The list copies what it shows at once, as the level's own bytes are
	// only good while it stays open. (Added 2026-11-14 by Melanikus (Dietrich), F3.)
	{
		std::vector<host::LevelObject> found;

		bool const listRead = LevelObjects_Read(&found);
		TheObjectsShown(&found);
		objectList.Load(found.data(), found.size());
		RotationCentreDefault();   // the file open's hub set-up (FUN_00447d50 -> FUN_00447550 0x447652, CAM-7)
		fieldHost.Clear();
		shownRecord = host::FieldRecord();
		fieldsSawChanges = host::Selection_Changes();
		listSawChanges = host::Selection_Changes();

		// A -picture run says how many rows the list got, its first row's ID and name, and whether the level's tree was read at all, so a
		// list that came up empty (no tree, no objects in it, or every ID 0) is seen at once. (Added 2026-11-14 by Melanikus (Dietrich),
		// after checkpoint 1's hidden run found the list empty.)
		if (pictureAfter)
		{
			char firstId[2 * host::kObjectIdBytes + 1] = "none";
			const uint8_t *const id = objectList.Id(0);

			for (size_t i = 0; id && i < host::kObjectIdBytes; i++)
			{
				_snprintf_s(firstId + i * 2, 3, _TRUNCATE, "%02X", (unsigned)id[i]);
			}

			printf("AVP_OpenInteng: object list: %u rows, first id %s, first name \"%s\", LevelObjects_Read returned %s, the level's file held by the "
				"editor: %s\n", (unsigned)objectList.Count(), firstId, objectList.Count() ? objectList.Name(0).c_str() : "",
				listRead ? "true" : "false", notHeldWords ? notHeldWords : "yes");
			fflush(stdout);
		}

		if (objectList.Cut())
		{
			statusWords = kListCutWords;
		}
	}

	// EVERY PLACED OBJECT IN THE VIEW (the owner, 2026-11-25: "Every object, always"; level_save.h): the game loaded the opened file itself, and its loader left out each placed object
	// whose flags keep it out of a Marine's Medium game. When the level holds one, the view loads its own copy at once, with every placed object in every game (ShowTheWorkingBytes);
	// the status line keeps what the open said
	if (!notHeldWords && host::LevelSave_ViewNeedsItsOwnCopy(openLevel))
	{
		char const *const said = statusWords;

		viewWantsEveryObject = true;
		ShowTheWorkingBytes();
		statusWords = said;
	}

	return true;
}

// THE LEVEL'S SOUNDS LET GO, every one the editor holds, BEFORE THE GAME'S LEVEL GOES: at CloseTheLevel, and before the game's view loads the level again
// (ShowTheWorkingBytes: at each new object, OP-26c, and at a screen change). ONE LIST for both (Frost's track player sounds join it). Vasquez 2026-11-24, the owner's "every
// object I place starts a loop of some sound, looks like gun reload"): the game's teardown lets go of every loaded sound and the load fills its table again, so
// every sound the editor holds goes FIRST, as CloseTheLevel does, and the placed sounds are made again on the new table the next frame (placedSoundsOpen
// cleared: Object Placement's frame syncs them). Before, they were kept across the reload with their old sample numbers and pointers into the freed sounds:
// their loops played whatever sample took those numbers (MEASURED on Derelict: its SIREN.WAV x 2 and BrokenLight02.wav became wil_pulse_rifle_ready.wav x 2
// and Ed_Sadar_reload.wav at the first placement), their OpenAL sources left on freed buffers (the owner's log: about 320 AL_INVALID_OPERATION a sitting),
// and their next let-go (LoseSound) worked on freed sound data: a memory-safety bug (Tao 1). In every published alpha too (0 to 5)
// THE FILM PREVIEW FIRST (Dietrich 2026-11-30, Bishop's order on the owner's "the audio just died and video kept going"): Video mode's or a Message window's
// preview plays its sound from an OpenAL source of its own, made in the game's sound system, which TrackPlay_EndSounds ends below. Left playing, its picture
// went on with its source and buffers gone with that sound system: silent (acceptance-film-preview-reopen). A screen change already stopped it first; a
// close (the level opened again, the program's end) didn't.
void LetGoOfTheLevelsSounds()
{
	host::FmvPreview_Stop();
	host::SoundGame_PreviewStop();
	host::PlacedSounds_LetGo();
	host::HierarchySounds_LetGo();   // (they play only while the hierarchy view is shown, when the view never reloads, and are synced each frame then)
	host::TrackPlay_EndSounds();
	placedSoundsOpen = nullptr;      // made again on the new table the next frame
}

// main()'s leaving, as it was, the order kept: the camera file written, the editor's hold of the level let go before the game's level, the sounds
// before the game's teardown. programEnd: also the plot's and the Video screen's workers stopped and waited for, and the camera let go
static void CloseTheLevel(bool programEnd, long pictureAfter)
{
	// Leaving: the camera file is written (FUN_00470610), into the editor's own folder
	if (!cameraFileName.empty())
	{
		bool const written = WriteTheCameraFile();

		if (pictureAfter)
		{
			printf("AVP_OpenInteng: camera file: %s %s\n", written ? "written" : "NOT written", cameraFileName.c_str());
			fflush(stdout);
		}
	}

	// AT THE PROGRAM'S END ONLY: a plot's worker still searching is stopped and waited for first, while the level and its grid are still there
	// (autoplot_command.h; never between two levels: All stock maps closes a level only when no plot runs, and AutoPlotCommand_Stop is no cancel,
	// Vasquez 11-22), and the Video screen's worker (a video read or a film made) stopped and waited for (video_mode_screen.h)
	if (programEnd)
	{
		AutoPlotCommand_Stop();
		host::VideoModeScreen_Close();
	}

	// The editor's hold of the level goes before the game's level does, so no chunk of it is let go of after the game's own teardown
	if (programEnd)
	{
		theCamera = nullptr;   // between levels the camera stays: it is main()'s own, and the next level's open sets it
	}

	// THE PLACEMENT PICKER closes before its level goes (Frost's lead, Bishop's order, 2026-11-23): its list and its tiles' shape numbers are this level's, and
	// left open across a reopen a tile could draw and place another shape than the one it names. (Its check of the level's generation catches any other way.)
	ShapePickerScreen_Close(false);
	host::FastFiles_Close();   // a Fast Files window still up: its pictures' textures go back before the renderer's end (fast_files_ui.h)
	WaterPictureGrid_LevelGoes();   // the picture grid too: its choices are this level's, and the pictures it kept go before the level does (water_picture_grid.h)

	// THE SHAPE CHOOSER is left before its level goes, as its Esc leaves it (Bishop's order 2026-11-24, acceptance-shape-chooser-reopen): its preview is a block of the
	// game's list, and its list holds the level's shape numbers. Not at the program's end: nothing is drawn after it, and leaving loads another screen's menus.
	if (!programEnd)
	{
		ShapeChooser_LevelGoes();
	}

	// THE HIERARCHY VIEW'S MODEL goes before its level does (Bishop's LEAD A from Frost's reload audit, 2026-11-24). Its display block and its hierarchy are the game's level's
	// memory, and the game's close empties both. The view went on moving them every frame, so a reopen while the Hierarchy screen or Object Placement's placed hierarchy showed
	// a model crashed the editor (acceptance-hierarchy-reopen-shown, acceptance-placed-hierarchy-reopen). The screens' own knowledge of the model goes with it.
	PlacedHierarchy_LevelGoes();
	HierarchyScreen_LevelGoes();
	HierarchyView_LevelGoes();

	// THE SKY MAP WINDS go with the level they were set on (star_air.h): one set on a body of this level must not be the wind of the same number in the next
	// level opened in this run, and a level that is refused after this one let go holds none
	host::StarAir_ForgetWinds();

	editedLevel = nullptr;
	LevelObjects_Use(nullptr);
	heldLevel.reset();

	// the sounds the editor holds go before the game's level does (its teardown lets go of every loaded sound): the one list (LetGoOfTheLevelsSounds, above)
	LetGoOfTheLevelsSounds();
	LevelView_Close();
}

void AutoLink_ForgetLevel();     // construction_modes_screen.cpp
void DeleteLinks_ForgetLevel();  // editor_screen_keys.cpp

// The words the open puts on the status line point into this, so it lives as long as the program, as main()'s own does
static std::string reopenOutsideShapesWords;

// level_reopen.h. The close and the open are main()'s own; between them, what nothing else lets go of from one level to the next
// SHAPES PART 3 (shapes_start_screen.h): the level just opened, by the file the game read it from, joins the search for object shapes
static void ShapesSearchTheOpenedLevel()
{
	char opened[MAX_PATH] = "";

	if (LevelView_FilePath(opened, sizeof(opened)))
	{
		host::ShapesStartScreen_LevelOpened(opened);
	}
}

bool LevelReopen_Open(char const *levelName, std::string *why)
{
	char ownFolder[MAX_PATH];

	if (!theCamera || !levelName || !levelName[0] || !ProgramFolder(ownFolder, sizeof(ownFolder)))
	{
		if (why)
		{
			*why = "the editor holds no camera, the level has no name, or its own folder can't be found";
		}

		return false;
	}

	CloseTheLevel(false, 0);

	// WAYPOINT MODE as it is when its screen is entered (Vasquez's review, MUST 1: a use-after-free): its lastOpen points at the level just let go,
	// and a Shift-drag reads it (SnapTo); its current module, group, picks and waypoint list are the level before's. A screen change does this
	// (OnScreenChanged); a reopen stays on the screen, so it does it here
	waypointMode.Enter();

	// Module Linking's tree and picks: left over, every save's WriteTheLinks would write them into the next level (R1)
	linkTree.reset();
	linkPicks.clear();
	AutoLink_ForgetLevel();
	DeleteLinks_ForgetLevel();
	host::Selection_Clear();
	levelSourcePath.clear();
	host::Dialogs_DismissList();

	// opened by its name from the data folder, as main() opens one named with Level=: the outside shapes refreshed in memory, lighting off as
	// inteng starts every file
	char said[300] = "";

	reopenOutsideShapesWords.clear();

	if (!OpenTheLevel(levelName, theCamera, ownFolder, true, 0, true, &reopenOutsideShapesWords, said, sizeof(said)))
	{
		if (why)
		{
			*why = said[0] ? said : "the game could not open the level";
		}

		return false;
	}

	ShapesSearchTheOpenedLevel();   // a level opened again joins the search for object shapes (shapes_start_screen.h)
	return true;
}

// SHAPES PART 3 (shapes_start_screen.h, Drake's condition): after the first search wrote shapes, the open level is opened again so they are drawn, as All
// stock maps opens a level (level_reopen.h): only when nothing runs on it and it has no changes not saved; else the status line says how to see them
static void ShapesReopenTheLevel()
{
	if (host::AllStockMaps_Busy() || host::AllStockMaps_ChangesNotSaved() || AutoPlotCommand_Busy() || AutoLinkRunning() || DeleteLinksRunning())
	{
		statusWords.Say("Shapes: new object shapes written; open the level again to see them (it has changes not saved, or something runs on it)", StatusSayer::Other);
		return;
	}

	// THE SHAPE CHOOSER is left FIRST (Vasquez's NIT on ee706f38, Frost 2026-11-24, acceptance-shape-chooser-search-reopen): while it is up the camera is its own,
	// looking at its preview, so the view taken below would be the chooser's and the player would be left there after the open. Left as its Esc leaves it, the
	// camera is the player's again (CloseTheLevel would leave it too, but only after the view below is taken). Nothing when it isn't up.
	ShapeChooser_LevelGoes();

	// THE PLAYER'S VIEW KEPT (Drake's review of 6fda3ba5, SHOULD 1): the open sets the camera, its slots and the Gouraud switch as inteng's first frame has
	// them (OpenTheLevel: all at the origin, Gouraud off). This reopen is the editor's own, not the player's, so the view they had is put back after it, as
	// All stock maps puts its camera back (all_stock_maps_host.cpp PutTheCameraBack); the slots and the switch too, which a Yes must never wipe.
	// (the slots' count is the arrays' own, so a change to it can't miss one: Drake's nit)
	size_t const slotCount = sizeof(cameraSlots) / sizeof(cameraSlots[0]);
	static_assert(sizeof(cameraSlots) / sizeof(cameraSlots[0]) == sizeof(cameraSlotSet) / sizeof(cameraSlotSet[0]), "a camera slot and its set flag, one each");
	FlyCamera const camera = theCamera ? *theCamera : FlyCamera();
	FlyCamera slots[sizeof(cameraSlots) / sizeof(cameraSlots[0])];
	bool slotsSet[sizeof(cameraSlotSet) / sizeof(cameraSlotSet[0])];
	bool const gouraudOn = ViewToggles_Now().gouraud == host::Gouraud::On;

	for (size_t s = 0; s < slotCount; s++)
	{
		slots[s] = cameraSlots[s];
		slotsSet[s] = cameraSlotSet[s];
	}

	std::string const name = openLevelName;   // (a copy: the open writes openLevelName)
	std::string why;

	// A failed open leaves the editor holding NO level, and its caller opens the level before again (level_reopen.h): here that is this same level, so the
	// second call IS that open again (Drake's SHOULD 2). Both failing: the status line says so.
	bool const opened = LevelReopen_Open(name.c_str(), &why) || LevelReopen_Open(name.c_str(), &why);

	if (!opened)
	{
		statusWords.Say(("Shapes: the level couldn't be opened again to show its new shapes: " + why).c_str(), StatusSayer::Other);
		return;
	}

	if (theCamera)
	{
		*theCamera = camera;
	}

	for (size_t s = 0; s < slotCount; s++)
	{
		cameraSlots[s] = slots[s];
		cameraSlotSet[s] = slotsSet[s];
	}

	if (gouraudOn && ViewToggles_Now().gouraud != host::Gouraud::On)
	{
		ViewToggles_UseNow(host::ViewToggle::GouraudSwitch);
	}
}

static int MainAsItWas(int, char **);

// THE OTHER WAY IN: main itself, which opens the first level, makes the windows and runs every frame after its messages. The guard starts before
// anything else (its reserve, and its catch for abort and for a thread with no catch of its own), and what comes out of main as it was closes on
// purpose: nothing in a frame is proven safe to refuse at this level (oom_guard.h). (Added 2026-12-12, Tao 1.)
int main(int argc, char **argv)
{
	host::OomGuard_Start();
	host::LevelSave_RefuseWhile(host::OomGuard_Closing);   // nothing is saved while a close is under way, on any thread (level_save.h)
	host::PutInPlace_RefuseWhile() = host::OomGuard_Closing;   // nor the settings file written over (put_in_place.h)

	try
	{
		return MainAsItWas(argc, argv);
	}
	catch (std::bad_alloc const &)
	{
		host::OomGuard_Close(host::OomClose::OutOfMemory, "the editor's start or a frame");
	}
	catch (std::exception const &)
	{
		host::OomGuard_Close(host::OomClose::Unexpected, "the editor's start or a frame");
	}
	catch (...)
	{
		host::OomGuard_Close(host::OomClose::Unexpected, "the editor's start or a frame");
	}
}

static int MainAsItWas(int argc, char **argv)   // (argc and argv read on Linux only: editor_command_line.h)
{
	SunLight_NeverShowLabel();   // the game's sun caption is a film's, never the editor's: before anything reads a level (see the declaration's note)
	host::TrackEdit_UsePose(host::TrackPlay_PoseAtStartAsFile);   // Stop Track Edit gives the object the pose its track has at the timer start (inteng FUN_004eff90 0x4effba)
	host::TrackEdit_UseRiders(host::Ride_TrackRead, host::Ride_TrackWrite);   // AvPx's riders: Track Properties' fifth box, written at Stop Track Edit (avpx_ride.h)
	host::TrackEdit_UseRebase(host::TrackPlay_Rebase);   // Paste Track Relative turns and moves the pasted track with the game's maths (track_play_game.h)
	host::TrackEdit_UseTurn(host::TrackPlay_TurnedBy);
	host::TrackEdit_UseObjectPlace(host::TrackPlay_ObjectPlace);   // the object's place at an end of a section is the game's own (track_play_game.h)
	host::SetObjectNameResolver(ObjectByName);   // an object field takes a name as well as its two numbers (record_edit.h)
	OpenLevelFile::SetFileTransform(host::Cage_ForTheFile);   // every save parks the objects that follow a track object in the storage cube (avpx_cage.h)
	OpenLevelFile::SetCantPutBack(CloseWithNothingSaved);   // a level an edit couldn't put back is never saved: one log line, then the editor closes

	EditorWindow_NeverStretched();   // before any window is made (editor_window.h)

	// The command line as wide text (open_with.h says why main's narrow argv isn't used on Windows): Windows' own text of it, or on Linux
	// argv read as UTF-8 (editor_command_line.h). The list is freed as soon as it's read.
	int argCount = 0;
	wchar_t **const args = EditorCommandLine_Read(argc, argv, &argCount);
	if (!args)
	{
		// Whether -picture was asked for can't be told, so nobody may be at the screen: the reason goes to the error output only
		fprintf(stderr, "AVP_OpenInteng: the command line couldn't be read\n");
		return 1;
	}

	// A run with -picture anywhere on its command line has nobody at the screen, so that's known first, before anything on the line
	// can be refused: a refusal then never shows a box
	for (int i = 1; i < argCount; i++)
	{
		if (wcscmp(args[i], L"-picture") == 0)
		{
			NobodyWatching_Set();
			host::OomGuard_NobodyWatching(true);   // a close on purpose shows no box either, only its line
			break;
		}
	}

	// -picture <frames>: a whole number from 1 to 100000, nothing else. -viewmode <word>: one of the View menu's modes, for a proof run
	// (ViewToggles_FromCommandWord, view_toggles.h; added 2026-11-14 by Melanikus (Frost)). And at most one level file.
	long pictureAfter = 0;
	size_t startScreen = host::kIntengHub;
	bool screenGiven = false;
	bool pictureShown = false;   // -shown: a -picture run shows its window, for someone watching the run
	bool frameCapOff = false;   // -nocap: THE FRAME CAP is not waited for (a frame-rate measure: FrameRate_Count)
	bool frameRateSaid = false;   // -fps: the renderer once, then the frames drawn every second, in the log
	long fpsOrbitSeconds = 0;   // -fpsorbit <seconds>: after the -keys script, once round its last orbit by the wall clock, then the frames and seconds (FpsOrbit_Frame)
	bool mixedProof = false;   // -mixed: a proof run does Module Linking's Mixed on the fifth frame, with the room the camera is in tinted purple (as the current module is)
	bool showAllProof = false;   // -showall: a proof run does Module Linking's Show All on the fifth frame and says what it painted
	bool fastFilesProof = false;   // -fastfilesproof: a proof run does the hub's Fast Files, Unpack Textures (this level), on the fifth frame: the packs read, the plan shown, nothing written
	bool strategyAllKinds = false;   // -strategyallkinds: one run that edits a field of every kind Assign Strategy can give
	bool modelProof = false;   // -modelproof: a proof run on a file with no modules: its objects drawn, one picked, Hierarchy opened on its hierarchy, the sequence playing
	bool sClickProof = false;   // -sclickproof: a proof run does Strategy Data's S + click (select by texture) and says whether it works
	bool exitProof = false;   // -exitproof: a proof run does the Strategy leftovers (View Flag, Stop Flag View, Help) and the Exit sweep (Strategy asks, Object Placement saves) and says whether it works
	bool movementProof = false;   // -movementproof: a proof run does the Movement help's keys (roll, zoom, Home) and says whether they work
	bool autoLinkShowFeed = false;   // -autolinkshowfeed: feeds AutoLink's display as the driver will (FeedTheAutoLinkShow), so the display is proven before the driver is in
	bool trackProof = false;   // -trackproof: a proof run does Track Editing's main job (Edit Track, Add Section, the three views, Play, Save a copy, the loader) and says whether it works
	bool strategyProof = false;   // -strategyproof: a proof run does Strategy mode's main job (Assign, Edit, Copy, Save a copy, the loader) and says whether it works
	bool hideProof = false;   // -hideobjects: a proof run hides every object the level places, on the fifth frame
	bool hierarchyProof = false;   // -hierarchyproof: a proof run shows a stock model in front of the camera at one point of one sequence
	std::string hierarchyProofModel, hierarchyProofHierarchy;
	int hierarchyProofSequence = 0, hierarchyProofSub = 0, hierarchyProofPosition = 0;
	host::OpenAt openAt;   // -at x y z turn look [screen] / -shot <png> (open_at.h)
	std::string openAtWhy;
	std::string startSelect;       // -select NAME (with -picture): that object selected on the first frame (a picture of the selection's look)
	std::string startGotoObject;   // -gotoobject NAME: the camera is put 2.5 metres in front of the first textured polygon of that object on the first frame (a proof run's way to look at an object)
	bool texMapProof = false;   // -texmapproof: a proof run checks the polygon map against the game's shapes and selects some polygons for the picture
	std::string screenWhy;
	host::IntengScreenSize startSize;   // inteng's 640 x 480, then -r's (startup-screen-frost.md SS-1), then IntengOptions.ini's
	bool startSizeGiven = false;        // -r was given
	bool startFramed = false;           // -w: always a framed window
	std::string optionsFolder;          // -options <folder> (only with -picture): the folder whose IntengOptions.ini a hidden test run reads (SS-13)
	host::ViewToggle startToggles[kCommandWordMostToggles] = { host::ViewToggle::Polygon, host::ViewToggle::Polygon };
	size_t startToggleCount = 0;
	std::wstring levelFile;
	bool noFileProof = false;   // -nofile (only with -picture): a proof run starts as inteng does when it is started with no file (the ini's Level= is not looked at)
	std::string testDocuments;   // -documents <folder> (only with -picture): a hidden test run's Documents folder, where its copies go (Documents\AVP_OpenInteng\edited); without it, the program's own folder
	const char *badCommandLine = nullptr;
	for (int i = 1; i < argCount && !badCommandLine; i++)
	{
		if (wcscmp(args[i], L"-documents") == 0 && i + 1 < argCount)
		{
			char narrow[MAX_PATH] = "";
			BOOL lost = FALSE;
			int const length = WideCharToMultiByte(CP_ACP, WC_NO_BEST_FIT_CHARS, args[i + 1], -1, narrow, sizeof(narrow), NULL, &lost);

			if (length <= 1 || lost)
			{
				badCommandLine = "-documents takes a folder whose name this program can write";
			}

			testDocuments = narrow;
			i++;
			continue;
		}

		if (wcscmp(args[i], L"-picture") == 0 && i + 1 < argCount)
		{
			wchar_t *end = nullptr;
			long const frames = wcstol(args[i + 1], &end, 10);
			if (!end || *end != L'\0' || frames < 1 || frames > 100000)
			{
				badCommandLine = "-picture takes a number of frames from 1 to 100000";
			}
			pictureAfter = frames;
			editorHiddenRun = true;   // a -picture run: nobody at the screen, and no sound (the sound system's volume is 0)
			i++;
		}
		else if (wcscmp(args[i], L"-viewdistance") == 0 && i + 1 < argCount)
		{
			// a proof run: the view distance starts at this many of inteng's units (100 to the millimetre, row ML-E-7; 0 to kViewDistanceMost) instead of 1,000,000
			wchar_t *end = nullptr;
			long long const units = wcstoll(args[i + 1], &end, 10);

			if (!end || *end != L'\0' || units < 0 || units > kViewDistanceMost)
			{
				badCommandLine = "-viewdistance takes inteng's units (100 to the millimetre) from 0 to 2147000000";
			}

			viewDistance = ViewDistanceHeld(units);
			viewDistanceFromCommandLine = true;
			i++;
		}
		else if (wcscmp(args[i], L"-nofile") == 0)
		{
			noFileProof = true;
		}
		else if (wcscmp(args[i], L"-shown") == 0)
		{
			pictureShown = true;
		}
		else if (wcscmp(args[i], L"-nocap") == 0)
		{
			frameCapOff = true;
		}
		else if (wcscmp(args[i], L"-fps") == 0)
		{
			frameRateSaid = true;
		}
		else if (wcscmp(args[i], L"-fpsorbit") == 0 && i + 1 < argCount)
		{
			// seconds, digits only, 1 to 600: a run's own switch, read as hostile input like every other (frame_rate.h)
			long asked = 0;

			if (!host::FrameRate_ParseSeconds(args[i + 1], &asked))
			{
				badCommandLine = "-fpsorbit takes seconds, 1 to 600 (digits only)";
			}
			else
			{
				fpsOrbitSeconds = asked;
				frameRateSaid = true;   // the measure's own lines come with the renderer's
			}

			i++;
		}
		else if (wcscmp(args[i], L"-mixed") == 0)
		{
			mixedProof = true;
		}
		else if (wcscmp(args[i], L"-showall") == 0)
		{
			showAllProof = true;
		}
		else if (wcscmp(args[i], L"-fastfilesproof") == 0)
		{
			fastFilesProof = true;
		}
		else if (wcscmp(args[i], L"-strategyallkinds") == 0)
		{
			strategyAllKinds = true;
		}
		else if (wcscmp(args[i], L"-strategyproof") == 0)
		{
			strategyProof = true;
		}
		else if (wcscmp(args[i], L"-trackproof") == 0)
		{
			trackProof = true;
		}
		else if (wcscmp(args[i], L"-autolinkshowfeed") == 0)
		{
			autoLinkShowFeed = true;
		}
		else if (wcscmp(args[i], L"-tracksoundproof") == 0)
		{
			trackProof = true;
			trackSoundOnly = true;
		}
		else if (wcscmp(args[i], L"-trackposeproof") == 0)
		{
			trackProof = true;
			trackPoseOnly = true;
		}
		else if (wcscmp(args[i], L"-exitproof") == 0)
		{
			exitProof = true;
		}
		else if (wcscmp(args[i], L"-modelproof") == 0)
		{
			modelProof = true;
		}
		else if (wcscmp(args[i], L"-sclickproof") == 0)
		{
			sClickProof = true;
		}
		else if (wcscmp(args[i], L"-movementproof") == 0)
		{
			movementProof = true;
		}
		else if (wcscmp(args[i], L"-hideobjects") == 0)
		{
			hideProof = true;
		}
		else if (wcscmp(args[i], L"-avpxnotices") == 0)
		{
			// #161: the AvPx-only notices shown even with nobody watching (-picture), for the scene that proves them (avpx_only_notice.h)
			host::AvpxOnlyNotice_ShowWithNobodyWatching();
		}
		else if (wcscmp(args[i], L"-texmapproof") == 0)
		{
			texMapProof = true;
		}
		else if (wcscmp(args[i], L"-hierarchyproof") == 0 && i + 5 < argCount)
		{
			// -hierarchyproof <model file name> <hierarchy name> <sequence> <sub sequence> <position 0..65535>: on the fifth frame the model is shown in front of the camera and put at that point of the sequence
			char name[64] = "";

			if (WideCharToMultiByte(CP_ACP, 0, args[i + 1], -1, name, sizeof(name), nullptr, nullptr) == 0)
			{
				badCommandLine = "-hierarchyproof takes a model name, a sequence number, a sub sequence number and a position";
			}

			char hierarchy[64] = "";

			WideCharToMultiByte(CP_ACP, 0, args[i + 2], -1, hierarchy, sizeof(hierarchy), nullptr, nullptr);
			hierarchyProofModel = name;
			hierarchyProofHierarchy = hierarchy;
			hierarchyProofSequence = _wtoi(args[i + 3]);
			hierarchyProofSub = _wtoi(args[i + 4]);
			hierarchyProofPosition = _wtoi(args[i + 5]);
			hierarchyProof = true;
			i += 5;
		}
		else if (wcscmp(args[i], L"-viewmode") == 0 && i + 1 < argCount)
		{
			if (!ViewToggles_FromCommandWord(args[i + 1], startToggles, kCommandWordMostToggles, &startToggleCount))
			{
				badCommandLine = "-viewmode takes one of normal, polygon, polyline, filledpolyline, wire-textured, unlit, headlight, "
					"polyline+unlit, wire-textured+unlit and normal+headlight";
			}
			i++;
		}
		else if (wcscmp(args[i], L"-gotoobject") == 0 && i + 1 < argCount)
		{
			for (wchar_t const *letter = args[i + 1]; *letter; letter++)
			{
				startGotoObject += *letter < 128 ? (char)*letter : '?';
			}

			i++;
		}
		else if (wcscmp(args[i], L"-keys") == 0 && i + 1 < argCount)
		{
			// The script, letter by letter: one that isn't plain printable ASCII is kept as 0x01, which the reader refuses (key_script.h); the loop
			// stops one letter past the most, so a long word is refused without being copied whole
			static std::string keysWhy;   // a refusal's words outlive this loop: badCommandLine points into them
			std::string script;

			for (wchar_t const *letter = args[i + 1]; *letter && script.size() <= host::kKeyScriptMostLetters; letter++)
			{
				script += (*letter >= 32 && *letter < 127) ? (char)*letter : '\x01';
			}

			if (!host::KeyScript_Parse(script.c_str(), &keySteps, &keysWhy))
			{
				badCommandLine = keysWhy.c_str();
			}

			keyScriptGiven = true;
			EditorWindow_KeyboardIsTheScripts(true);   // the script holds the keys from here: the keyboard's are left out (editor_window.h)
			i++;
		}
		else if (wcscmp(args[i], L"-frames") == 0 && i + 1 < argCount)
		{
			// milliseconds, digits only, 16 to 5000 (the script's clock is 16 ms a frame): a run's own switch, read as hostile input like every other
			wchar_t const *const text = args[i + 1];
			bool digits = text[0] != L'\0';
			size_t length = 0;

			for (; text[length] != L'\0' && length < 8; length++)
			{
				digits = digits && text[length] >= L'0' && text[length] <= L'9';
			}

			long const asked = digits && length <= 4 ? (long)wcstol(text, nullptr, 10) : 0;

			if (!host::Film_SpacingIsGood(asked))
			{
				badCommandLine = "-frames takes milliseconds, 16 to 5000 (digits only)";
			}
			else
			{
				videoEveryMs = asked;
			}

			i++;
		}
		else if (wcscmp(args[i], L"-select") == 0 && i + 1 < argCount)
		{
			// An object's name as the level keeps one. A letter that isn't plain printable ASCII is kept as 0x01, which no name has, so the
			// check below refuses it; the loop stops one letter past 128, so a long word is refused without being copied whole.
			for (wchar_t const *letter = args[i + 1]; *letter && startSelect.size() <= 128; letter++)
			{
				startSelect += (*letter >= 32 && *letter < 127) ? (char)*letter : '\x01';
			}

			if (startSelect.empty() || startSelect.size() > 128 || startSelect.find('\x01') != std::string::npos)
			{
				badCommandLine = "-select takes an object's name: 1 to 128 plain printable letters";
			}

			i++;
		}
		else if (wcscmp(args[i], L"-gotodistance") == 0 && i + 1 < argCount)
		{
			textureGotoDistance = _wtof(args[i + 1]);

			if (!(textureGotoDistance >= 100.0 && textureGotoDistance <= 2000000.0))
			{
				textureGotoDistance = 2500.0;
			}

			i++;
		}
		else if (wcscmp(args[i], L"-screen") == 0 && i + 1 < argCount)
		{
			if (screenGiven)
			{
				badCommandLine = "-screen is given once";
			}
			else if (!host::IntengMenus_ScreenFromCommandWord(args[i + 1], &startScreen, &screenWhy))
			{
				badCommandLine = screenWhy.c_str();
			}

			screenGiven = true;
			i++;
		}
		else if (wcscmp(args[i], L"-w") == 0)
		{
			// inteng's -w (0x58cae5): a framed window, even when the size fills the monitor (Bishop's ruling 11-16, startup-screen-frost.md SS-1)
			startFramed = true;
		}
		else if (wcsncmp(args[i], L"-r", 2) == 0 && (args[i][2] != L'\0' || i + 1 < argCount))
		{
			// inteng's -r<w>x<h> (0x58cc0d: sscanf "%dx%d" of what follows the letter), as one word or two ("-r 1280x720"): the size between inteng's default and IntengOptions.ini, which wins
			wchar_t const *const words = args[i][2] != L'\0' ? args[i] + 2 : args[i + 1];
			char narrow[32] = "";
			size_t n = 0;

			while (words[n] != L'\0' && n + 1 < sizeof(narrow) && words[n] < 0x80)
			{
				narrow[n] = (char)words[n];
				n++;
			}

			if (words[n] != L'\0' || !host::IntengOptions_Resolution(narrow, n, &startSize))
			{
				badCommandLine = "-r takes a size as inteng did: -r<width>x<height>, for example -r1280x720";
			}

			startSizeGiven = true;

			if (args[i][2] == L'\0')
			{
				i++;
			}
		}
		else if (wcscmp(args[i], L"-options") == 0 && i + 1 < argCount)
		{
			char narrow[MAX_PATH] = "";
			BOOL lost = FALSE;
			int const length = WideCharToMultiByte(CP_ACP, WC_NO_BEST_FIT_CHARS, args[i + 1], -1, narrow, sizeof(narrow), NULL, &lost);

			if (length <= 1 || lost)
			{
				badCommandLine = "-options takes a folder whose name this program can read";
			}

			optionsFolder = narrow;
			i++;
		}
		else if (host::OpenAt_Argument(args, argCount, &i, &openAt, &openAtWhy))
		{
			badCommandLine = openAtWhy.empty() ? badCommandLine : openAtWhy.c_str();   // -at / -shot (open_at.h)
		}
		else if (args[i][0] != L'\0' && args[i][0] != L'-' && levelFile.empty())
		{
			levelFile = args[i];
		}
		else
		{
			badCommandLine = "the command line takes one level file, -picture <frames>, -shown, -viewmode <mode>, -screen <name>, -r<width>x<height>, -w, -select <name>, -keys <script>, -fps, -nocap, -fpsorbit <seconds>, <level> -at <x> <y> <z> <turn> <look> [<screen>] and -shot <png>";
		}
	}
	if (!badCommandLine && !openAt.place.screen.empty() && !host::OpenAt_Screen(openAt, screenGiven, &startScreen, &openAtWhy))
	{
		badCommandLine = openAtWhy.c_str();   // the screen -at or the shot names, by -screen's own reader (open_at.h)
	}
	EditorCommandLine_Free(args);
	if (!badCommandLine && keyScriptGiven && !pictureAfter)
	{
		badCommandLine = "-keys is only for a -picture run (someone at the screen presses the keys)";
	}
	if (!badCommandLine && fpsOrbitSeconds > 0 && !keyScriptGiven)
	{
		badCommandLine = "-fpsorbit goes round the last orbit of a -keys script: it needs -keys";
	}
	if (!badCommandLine && videoEveryMs && !(keyScriptGiven && pictureAfter))
	{
		badCommandLine = "-frames is only for a -picture run with -keys (the script's clock times the frames)";
	}
	if (!badCommandLine && !startSelect.empty() && !pictureAfter)
	{
		badCommandLine = "-select is only for a -picture run (someone at the screen selects with the mouse)";
	}
	if (!badCommandLine && !testDocuments.empty() && !editorHiddenRun)
	{
		badCommandLine = "-documents is only for a hidden test run (-picture): the copies of a run with someone at the screen go to their own Documents\\AVP_OpenInteng";
	}
	if (!badCommandLine && !optionsFolder.empty() && !editorHiddenRun)
	{
		badCommandLine = "-options is only for a hidden test run (-picture): with someone at the screen, IntengOptions.ini is read next to this program or in the IntengTools folder";
	}
	if (badCommandLine)
	{
		return Stop(badCommandLine);
	}

	// STARTED WITH NO FILE (inteng: FUN_0058c9e0 -> FUN_0042b8c0 finds no file, FUN_00447ed0: FUN_00474030 message, FUN_0057c800 run it, FUN_0057d2b0, and WinMain returns 0): the words
	// "Please load a rif file by double clicking on it", Ok, and the program ends. Nothing else is read or opened. The ini's Level= is not looked at, as inteng has no such thing; only a
	// -picture run (nobody at the screen, the hidden proofs) may still take its level from there, unless it says -nofile. (Written 2026-11-16 by Melanikus (Dietrich), Bishop's start-up order;
	// startup-trace.md. The box is Windows' for now: inteng's own toolkit window needs the level's view up, which has no level to open.)
	bool const noFile = levelFile.empty() && !openAt.shot && (!pictureAfter || noFileProof);   // the window is made as for any start, and the message is shown in it (NoFileScreen); no level is opened

	// The bar the editor starts with: the hub, or the screen -screen named
	barScreen = startScreen;
	EditorBar_SetPage(IsTheTrackScreen(barScreen) ? host::kTrackPageEntry : 0);   // Track Editing starts on page 2, as when it is entered from another screen

	// One editor at a time in this folder (one_editor.h), known before anything is read or written: the settings, a level copied in,
	// the game's log
	OneEditorAnswer const token = OneEditor_Claim();
	if (token != OneEditorAnswer::Taken)
	{
		return Stop(OneEditor_Words(token));
	}

	// THE EDITOR'S OWN FOLDER FOR THE GAME'S FILES (SAVE-FOLDER-1). The game's code keeps its log and its other files in its save folder,
	// which is the player's own Documents\My Games\Aliens versus Predator, and the editor must never write there (CODING-STANDARD rule 2).
	// So before any of the game's code can ask for that folder, or write a line of its log, the editor gives it its own:
	// <the program's folder>\settings\, made if it isn't there. If the game won't take it, the editor stops: it never falls back to the
	// player's folder.
#ifdef __linux__
	host::FilePicker_UseFrame(EditorPickerFrame, nullptr);   // the file picker runs the editor's own frames (file_picker.h): set before any picker is asked for, the first launch's too
#endif
	// The table of actions and the camera's keys, checked whole (editor_actions.h). A table that isn't sound is a mistake in the editor's
	// own code, so the editor doesn't start. (Added 2026-11-14 by Melanikus (Dietrich), F3.)
	if (const char *const tableWrong = EditorActions_CheckTable(kEditorActions, kEditorActionCount, kEditorMoves, (size_t)EditorMove::Count))
	{
		return Stop(tableWrong);
	}

	char ownFolder[MAX_PATH];
	char settingsFolder[MAX_PATH];
	if (!ProgramFolder(ownFolder, sizeof(ownFolder)) ||
		_snprintf_s(settingsFolder, sizeof(settingsFolder), _TRUNCATE, "%ssettings\\", ownFolder) < 0)
	{
		return Stop("the program's own folder has too long a name");
	}
	if (!CreateDirectoryA(settingsFolder, NULL) && GetLastError() != ERROR_ALREADY_EXISTS)
	{
		return Stop("the editor couldn't make its own settings folder beside the program");
	}
	if (!SaveFolder_UseThisFolder(settingsFolder))
	{
		return Stop("the editor's own settings folder beside the program can't be used (it has to be a plain folder, not a link), so the "
			"editor stopped rather than write into the game's own folder");
	}

	// A FRESH LOG AT EACH START, as the game has (winmain.cpp's ClearLog): the last five runs' logs are kept as avp_log.1.txt to .5. Without
	// it the editor's log only grew: one from real use had reached 129 MB. Only one editor runs from this folder (above), so no other is
	// writing it. Added 2026-12-14 for the AvP port.
	ClearLog();

	// The game lists a frame of 33 ms or more as a stall (frame_timing.cpp). The editor's frames are often slower than that with nothing
	// wrong, and in that log most of the lines were these. A tenth of a second, a pause a person notices, is the editor's bound: our choice.
	FrameTiming_SetStallMilliseconds(100.0f);

	char why[300];
	char folder[MAX_PATH];
	char settingsFile[MAX_PATH];
	char dataFolder[MAX_PATH];
	char levelName[MAX_PATH];
	char picture[MAX_PATH];
	char screenPicture[MAX_PATH];
	char panelsPicture[MAX_PATH];
	if (!ProgramFolder(folder, sizeof(folder)) ||
		_snprintf_s(settingsFile, sizeof(settingsFile), _TRUNCATE, "%sAVP_OpenInteng.ini", folder) < 0 ||
		_snprintf_s(picture, sizeof(picture), _TRUNCATE, "%sfirst-picture.png", folder) < 0 ||
		_snprintf_s(screenPicture, sizeof(screenPicture), _TRUNCATE, "%sfirst-screen.png", folder) < 0 ||
		_snprintf_s(panelsPicture, sizeof(panelsPicture), _TRUNCATE, "%sfirst-panels.png", folder) < 0)
	{
		return Stop("the program's own folder has too long a name");
	}
	// THE DATA FOLDER (Drake 2026-11-22, alpha.5; Bishop 2's order "FIRST LAUNCH MUST WORK OUT OF THE BOX"): the ini's DataFolder= when it has that line with
	// something after the "="; with none, the game's folder above the program's own, when the editor sits in the game's Tools folder (game_folder.h): the release
	// zip's file names none. Either one is held to the same checks below. A written line always wins, even one too long to read: that stops the editor here, in
	// words, and is never swapped for the game's folder.
	bool dataFolderWritten = SettingWritten(settingsFile, "DataFolder");   // (made true below when the first-launch setup writes the line)
	if (dataFolderWritten && !ReadSetting(settingsFile, "DataFolder", dataFolder, sizeof(dataFolder)))
	{
		return Stop("DataFolder= in AVP_OpenInteng.ini beside the program is too long: it has to be shorter than 259 letters");
	}
#ifdef __linux__
	// THE FIRST LAUNCH'S WINDOW (Linux; file_picker.h FilePicker_UseScreen). Windows asks the first launch's question in its own boxes; here the editor draws it, so it needs a window and a renderer
	// before it knows the game's folder. They are made as every start makes them (below), with the editor's own font (no game file is read), and what the first launch needs is handed over: the
	// window, taking it away, and starting the editor again once the folder is written (the one start every run takes, so the window and the renderer are never made twice in one program).
	// A hidden test run (-picture) with no -keys script has nobody at the screen to ask, as on Windows; a script stands in for the person.
	{
		host::FilePickerScreen screen;

		screen.open = [&](std::string *whyNot) -> bool
		{
			if (NobodyWatching() && !keyScriptGiven)
			{
				*whyNot = "nobody at the screen";
				return false;
			}

			StartPlace const place = ChooseTheStartPlace(pictureAfter != 0, startSize, startSizeGiven, startFramed, optionsFolder);
			EditorWindowStart const windowStart = { place.x, place.y, place.width, place.height, place.popup, pictureAfter != 0 && !pictureShown };
			char const *windowWhy = "";

			LogString(place.words);

			if (!EditorWindow_Open(EditorWindowProc, windowStart, &editorWindow, &hWndMain, &windowWhy))
			{
				*whyNot = windowWhy;
				return false;
			}

			firstLaunchWindowMade = true;

			RECT inside = { 0, 0, 0, 0 };

			EditorWindow_Inside(editorWindow, &inside);
			PlaceTheView(inside.right - inside.left, inside.bottom - inside.top);
			noFileScreenOn = true;   // the windows' procedure is the dialogs' alone, as for the screen with no file
			EditorWindow_PlaceView(hWndMain, 0, 0, inside.right - inside.left, inside.bottom - inside.top);
			EditorWindow_Show(editorWindow);
			WindowMode = WindowModeSubWindow;
			R_SetShaderTextSource(&host::ShaderText_Find);

			size_t shaderCount = 0;
			const BuiltInShader *const shaders = BuiltInShaders(&shaderCount);

			R_SetBuiltInShaders(shaders, shaderCount);
			EchoSense_On = false;

			char startWhy[300];

			if (!InitialiseDirect3D())
			{
				*whyNot = "the editor's renderer could not start";
				return false;
			}

			firstLaunchRendererMade = true;

			// the part of the game's start that reads no game file: language.txt and the game's font are in the folder that isn't known yet
			if (!LevelView_StartBare(startWhy, sizeof(startWhy)))
			{
				*whyNot = startWhy;
				return false;
			}

			MenuFontStart();
			return true;
		};

		screen.close = []()
		{
			if (firstLaunchRendererMade)
			{
				ReleaseDirect3D();
				firstLaunchRendererMade = false;
			}

			if (firstLaunchWindowMade)
			{
				EditorWindow_Close(editorWindow);
				firstLaunchWindowMade = false;
			}
		};

		screen.startAgain = [&]()
		{
			// the same arguments but the key script, which was for this run's own boxes (its steps would be typed into the level the next start opens)
			std::vector<char *> again;

			for (int a = 0; a < argc; a++)
			{
				if (strcmp(argv[a], "-keys") == 0 && a + 1 < argc)
				{
					a++;
					continue;
				}

				again.push_back(argv[a]);
			}

			again.push_back(nullptr);
			fflush(nullptr);
			execv("/proc/self/exe", again.data());   // the program itself, never found by a name on a path; it comes back here only when it could not
		};

		host::FilePicker_UseScreen(screen);
	}
#endif
	if (!dataFolderWritten)
	{
		std::string gameFolder;

		if (!host::GameFolder_AboveProgram(folder, &gameFolder) || strcpy_s(dataFolder, sizeof(dataFolder), gameFolder.c_str()) != 0)
		{
			// THE FIRST-LAUNCH SETUP (first_launch_screen.h; the owner, 11-23): where Open Inteng is, where it belongs, that no levels were found and where it looked,
			// and "Set the game's folder now?": a folder picked and checked is written as DataFolder= and the start goes on with it, held to every check below as any
			// written line is. Not now closes the editor, as before; the box has said how to fix it, so no second box: the reason only on the error output
			std::string picked;

			if (!host::FirstLaunch_NotFound(folder, settingsFile, &picked) || strcpy_s(dataFolder, sizeof(dataFolder), picked.c_str()) != 0)
			{
				fprintf(stderr, "AVP_OpenInteng: %s\n", "the editor can't find the game's files. Put it in the game's own Tools folder (the game's folder, the one "
					"that holds avp_rifs, is then the one above it), or name the game's folder in AVP_OpenInteng.ini beside the program, as DataFolder= under [Editor]");
				return 1;
			}

			dataFolderWritten = true;
		}
	}
	char const *const dataFolderFrom = dataFolderWritten ? "DataFolder in AVP_OpenInteng.ini" : "The game's folder, the one above the editor's,";
	// Level= is read only by a hidden test run (-picture) given no level file: with someone at the screen, no file is NoFileScreen's, as inteng's
	if (levelFile.empty() && !noFile && !openAt.shot && !ReadSetting(settingsFile, "Level", levelName, sizeof(levelName)))
	{
		return Stop("AVP_OpenInteng.ini beside the program needs Level= under [Editor] for a test run given no level file (shorter than 259 letters)");
	}

	// The settings file, kept for the settings written later (the camera speed, the view distance, the Options switches ...)
	strcpy_s(layoutSettingsFile, sizeof(layoutSettingsFile), settingsFile);
	{
		char const *optionWhy = nullptr;

		editorOptions = host::EditorOptions_Load(settingsFile, &optionWhy);
		R_SetEditorPreferBmp(editorOptions.preferBmp);   // Prefer .BMP over .RIM (0x1f5): the level's pictures are tried as .bmp first (FUN_0046df30; bible-check.md M-4)

		if (optionWhy)
		{
			LogString(std::string("settings: ") + optionWhy + " is not 0 or 1 in the settings file, so its start value is used");
		}
	}
	// The keys are inteng's (A and Z forward and back, 1 / 3 or Left / Right strafe, - / + or Up / Down strafe up and down, 4 6 8 2 turn and pitch, 7 9 roll), nothing else: the owner's word 11-16 ~10:45, "Let's us
	// remove the wasd layout", and 11-24 "WASD mode is off". A KeyLayout= line in the ini is never read (acceptance-keys-modern-off).

	// The camera speed is SAVED, as inteng does (FUN_004732a0 writes DAT_005f071c at the end, WriteFile at 0x473336; FUN_00473430 reads it back at the start, 0x4734f3): kept in the ini as CameraSpeed=, from the floor (3) up
	{
		UINT const saved = GetPrivateProfileIntA("Editor", "CameraSpeed", (INT)kSpeedStart, layoutSettingsFile);

		speedUnits = CameraSpeedHeld(saved);
	}

	// THE ALIEN WAYS: the game builds its own grid at every level's start while FloorIsLavaAsked is set; the editor never needs it (32-bit memory: 28 to 47 MB a level), and
	// builds its own only when the auto-plot asks (autoplot_grid.h). Before the level is opened below.
	FloorIsLavaAsked = 0;
	host::AutoPlotGrid_ProbeLoad(layoutSettingsFile);   // the harness's AutoPlotProbe=1
	viewObjectsProbe = GetPrivateProfileIntA("Editor", "ViewObjectsProbe", 0, layoutSettingsFile) == 1;   // the harness's viewobjects field (SayTheViewsPlacedObjects)
	host::VideoMode_SetSaveHoldMs((int64_t)(int32_t)GetPrivateProfileIntA("Editor", "FilmSaveHoldMs", 0, layoutSettingsFile));   // the harness's FilmSaveHoldMs (video_mode.h)
	host::AutoPlotClosers_Load(layoutSettingsFile);   // the gap closers' switch (autoplot_closers.h): AutoPlotClosers=1, a scored candidate, off unless asked
	host::AutoPlot_SetShown(GetPrivateProfileIntA("Editor", "AutoPlot", 0, layoutSettingsFile) == 1);   // the owner's "hide auto pilot" (11-19): Waypoint's Auto-plot items only with AutoPlot=1 (autoplot_switch.h)
	host::PlotPreview_SetOn(GetPrivateProfileIntA("Editor", "PlotPreview", 1, layoutSettingsFile) != 0);   // THE PLOT'S PREVIEW: on unless the ini says 0 (Frost's timing)
	// THE AVPX SWITCH (avpx_switch.h): AvPx= read as text and judged whole; a line that is missing reads as 1 (the default text has a line break, which no ini
	// value can hold). With 0: no Carries riders box, AvPx's look taken off after every open, and a start on Sky Map (-screen) starts on Construction
	{
		char avpxText[32] = "";
		std::string avpxWhy;

		GetPrivateProfileStringA("Editor", "AvPx", "\n", avpxText, sizeof(avpxText), layoutSettingsFile);
		host::AvPx_SetShown(host::AvPx_FromText(avpxText, strcmp(avpxText, "\n") == 0, &avpxWhy));

		if (!avpxWhy.empty())
		{
			LogString("settings: " + avpxWhy);
		}

		if (!host::AvPx_Shown())
		{
			LogString("settings: AvPx=0: the tools and the look only AvPx reads are hidden (Sky Map, water, rain, Set Parent, riders, the AvPx lighting); the level's AvPx data is kept as it is");
			host::TrackEdit_UseRiders(nullptr, nullptr);
			LevelView_SetAfterOpen(host::WaterLook_TakeTheAvPxLookOff);

			if (host::SkyMapScreen_Is(barScreen))
			{
				LogString("settings: AvPx=0: Sky Map is AvPx only, so the editor starts on Construction");
				barScreen = host::kIntengHub;
				startScreen = host::kIntengHub;
				EditorBar_SetPage(0);
			}
		}
	}
	// THE PLOT'S BUDGET (autoplot_command.h): AutoPlotMostModuleLooks= lowers or raises it, 1 to 16000000. Read as TEXT and judged whole (autoplot_budget.h): the
	// number read straight from the ini kept a number's leading digits and wrapped past 32 bits, so 8,000,000 gave a budget of 8 (Drake's review of 6774ce25, MUST 1).
	// One that is refused or held is said in the log now, and on the status line once the first level is open (its own words are made then, and would replace them)
	std::string budgetWords;
	{
		char budgetText[64] = "";

		GetPrivateProfileStringA("Editor", "AutoPlotMostModuleLooks", "", budgetText, sizeof(budgetText), layoutSettingsFile);
		AutoPlotCommand_SetModuleBudget(host::AutoPlotBudget_FromText(budgetText, &budgetWords));

		if (!budgetWords.empty())
		{
			LogString("settings: " + budgetWords);
		}
	}

	// THE TEXT SCALE (the owner's addition, text_scale.h): FontScale= in the same file, a plain number from 1 to 3 (1, inteng's own size, when it isn't there); anything else is refused
	// and said, and the text stays inteng's size
	if (!host::TextScale_Load(layoutSettingsFile))
	{
		statusWords = host::TextScale_Refusal();
	}

	// THE VIEW DISTANCE is saved too (view-state-table.md H-7: FUN_00473430 reads it FIRST from inteng.ini, ReadFile 0x4734b5 -> DAT_005fd678 0x4734d4; FUN_004732a0 writes it at the
	// end): ViewDistance= in the same file, in inteng's units (100 to the millimetre), 0 to kViewDistanceMost. A -viewdistance on the command line (a proof run) wins and is not kept.
	if (!viewDistanceFromCommandLine)
	{
		int const saved = (int)GetPrivateProfileIntA("Editor", "ViewDistance", (INT)viewDistance, layoutSettingsFile);

		viewDistance = ViewDistanceHeld(saved);
	}


	// ShapeFolder= (shape_search.h): the first folder both lookup orders look in. Anyone can write it, so the orders judge it each time they look (the data folder's
	// check, a local drive); one that fails it now is said in the log at the start too, so it is found early. (Added 2026-11-15 by Melanikus (Frost); the orders
	// 2026-11-23 by Melanikus (Vasquez).)
	{
		char shapeSetting[MAX_PATH] = "";

		if (ReadSetting(settingsFile, "ShapeFolder", shapeSetting, sizeof(shapeSetting)) && shapeSetting[0] != '\0')
		{
			char checkedShapeFolder[MAX_PATH];

			shapeFolderSetting = shapeSetting;

			if (char const *const notUsable = SaveFolder_WhyNotUsable(shapeSetting, checkedShapeFolder, sizeof(checkedShapeFolder)))
			{
				LogString(std::string("ShapeFolder in AVP_OpenInteng.ini can't be used now: ") + notUsable + "; a shape isn't looked for past it while it can't");
			}
		}
	}

	// Textured or Untextured, kept in the same file (inteng keeps its own in inteng.ini, run 25); anything but "0" is textured, inteng's start
	{
		char texturedSetting[8] = "";

		if (ReadSetting(settingsFile, "Textured", texturedSetting, sizeof(texturedSetting)) && texturedSetting[0] == '0')
		{
			ViewToggles_SetTextured(false);
			texturesSaved = false;
		}
	}

	// The data folder is held to the same rules as the editor's own settings folder (save_folder.h, SaveFolder_WhyNotUsable): a drive's
	// letter, a colon and a slash, then a plain folder that's there, with no ".." part, no other colon, no network share or device form,
	// and no link. The editor moves into it below and copies "Open with" levels into it, so a relative one would be read from inside
	// itself (Vasquez's find, 2026-11-14), and a share, a device or a link would send its reads and that copy somewhere else (Apone's
	// cold read, F1). Its checked form is only looked at, never used: the folder is used as it was written.
	char checkedDataFolder[MAX_PATH];
	if (char const *const notUsable = SaveFolder_WhyNotUsable(dataFolder, checkedDataFolder, sizeof(checkedDataFolder)))
	{
		return Stop((std::string(dataFolderFrom) + " can't be used: " + notUsable + (dataFolderWritten ? ". It has to be a plain folder on a drive, such as "
			"C:\\AVP_OpenInteng\\data" : ". Name a plain folder on a drive that holds the game's files in AVP_OpenInteng.ini beside the program, as DataFolder= "
			"under [Editor]")).c_str());
	}

	// The data folder has to be the game's: one that holds avp_rifs
	char rifs[MAX_PATH];
	if (_snprintf_s(rifs, sizeof(rifs), _TRUNCATE, "%s\\avp_rifs", dataFolder) < 0)
	{
		return Stop("DataFolder's name is too long");
	}
	DWORD const rifsKind = GetFileAttributesA(rifs);
	// ... and its avp_rifs is held to the data folder's own rule: a plain folder, never a link or any other reparse point (a junction is a folder too, so the folder check below let one
	// through), as every level the editor reads, saves and copies goes through it (Vasquez's find F-b, 2026-11-22; Bishop 2's order, Tao 1). GetFileAttributesA asks of the name itself.
	if (rifsKind != INVALID_FILE_ATTRIBUTES && (rifsKind & FILE_ATTRIBUTE_REPARSE_POINT))
	{
		return Stop((std::string(dataFolderFrom) + " can't be used: its avp_rifs folder is a link, or another reparse point, not a plain folder, and every level is read and saved "
			"through it. Name the game's own folder, whose avp_rifs is a plain folder").c_str());
	}
	if (rifsKind == INVALID_FILE_ATTRIBUTES || !(rifsKind & FILE_ATTRIBUTE_DIRECTORY) || !SetCurrentDirectoryA(dataFolder))
	{
		return Stop(dataFolderWritten ? "DataFolder isn't the game's folder: it has no avp_rifs folder in it" : "the game's folder, the one above the editor's, can't be opened");
	}
	LogString(std::string("the data folder: ") + dataFolder + (dataFolderWritten ? " (DataFolder= in AVP_OpenInteng.ini)" :
		" (the game's folder, the one above the editor's: AVP_OpenInteng.ini names no DataFolder)"));

	// OUR PICTURES' SECOND FOLDER (added 2026-12-14; avpx planet_picture.h, THE SECOND FOLDER): the editor's zip carries the planets' pictures and the
	// sky's clouds in graphics\AvPx beside the program, read only when the game's folder has none. The program's own folder, as Windows gives it:
	// never a setting
	AvPxPictures_SetSecondFolder(ownFolder);

	// A run started on the Hierarchy screen is IN the mode as one that moved there is (its models listed from the data folder's avp_huds, the view ready): the hidden scenario runs start so
	if (IsTheHierarchyScreen(startScreen))
	{
		EnterHierarchy();
	}

	// Where a save may write (save_copy.h): the folder for copies, <the user's Documents>\AVP_OpenInteng\ (Melanikus 2026-11-16 ~11:2x: the editor now lives in the game's
	// Tools folder), never the game's folder nor inside it. The Documents folder is Windows' own (the shell's folder API, CSIDL_PERSONAL: the Documents known folder), never a
	// typed path. A hidden test run (-picture) never writes into the user's Documents (a test copy would replace a copy of theirs with the same name): its Documents folder is
	// the one -documents gives, else the program's own folder. Nothing is made here: a save makes the folders. The process is in the game's folder from here on, so every path
	// a save uses is a whole one.
	{
		std::string documents;

		if (editorHiddenRun)
		{
			documents = testDocuments.empty() ? std::string(ownFolder) : testDocuments;
		}
		else
		{
			char shellDocuments[MAX_PATH] = "";

			// a letter Windows can't give in this program's code page comes back as '?', which no path may hold: no Documents folder then
			if (SUCCEEDED(SHGetFolderPathA(NULL, CSIDL_PERSONAL, NULL, SHGFP_TYPE_CURRENT, shellDocuments)) && strchr(shellDocuments, '?') == nullptr)
			{
				documents = shellDocuments;
			}
		}

		std::string const base = host::SaveCopyBase(documents.c_str());

		if (base.empty() || strcpy_s(theCopiesFolder, sizeof(theCopiesFolder), base.c_str()) != 0)
		{
			theCopiesFolder[0] = '\0';
			LogString("the folder for copies: Windows gave no usable Documents folder, so Save a copy, Write Asc File and the screenshots save nothing and say why");
		}
		else
		{
			LogString(std::string("the folder for copies: ") + theCopiesFolder);
		}
	}

	if (strcpy_s(theGameFolder, sizeof(theGameFolder), dataFolder) != 0)
	{
		return Stop("the game's folder has too long a name");
	}

	// -at's level word or -shot's map: a NAME of the data folder's levels, opened by its name (a shot's only with its sha256), so no file is copied in (open_at.h)
	if ((openAt.at || openAt.shot) && !host::OpenAt_Level(openAt, levelFile, dataFolder, levelName, sizeof(levelName), host::Sha256Hex, &openAtWhy))
	{
		return Stop(openAtWhy.c_str());
	}
	if (openAt.at || openAt.shot)
	{
		levelFile.clear();
	}

	// A level file given on the command line is copied into the data folder's avp_rifs if it isn't there yet, and opened by its name
	if (!levelFile.empty() && !OpenWith_TakeLevel(levelFile.c_str(), dataFolder, levelName, sizeof(levelName), why, sizeof(why)))
	{
		return Stop((std::string("can't open that file: ") + why).c_str());
	}

	// OP-137 / OP-137a (inteng FUN_005149e0 -> FUN_00512fc0(0) while the rif is read, so nothing is drawn with a file's old outside shapes): the outside shapes of the editor's OWN copy
	// (avp_rifs\OpenedByEditor\, OpenWith_TakeLevel's) are brought up to date from their files in the shape folder ([Editor] ShapeFolder=, else shape_rifs beside the program: Bishop's
	// ruling OP-137) BEFORE the game loads it for the view, so the view and the held level read the same bytes. A level opened by its name from the data folder is never written.
	if (!levelFile.empty())
	{
		std::string const ownCopy = std::string(dataFolder) + "\\avp_rifs\\" + levelName + ".rif";
		std::string refreshWords;

		if (OutsideShapes_RefreshFile(ownCopy.c_str(), &refreshWords) == OutsideRefresh::Changed)
		{
			outsideShapesWords = refreshWords;
		}
	}

	levelSourcePath = levelFile;   // where the level really is (Load from file reads the module file beside it, as inteng reads it beside the level it opened)

	// The windows (view_surface.h). The editor's own window holds the panels, and the level's view is a child window over the view's
	// box, which is the window the game's renderer draws into: hWndMain, as a window of its own (WindowModeSubWindow), never the whole
	// screen. The editor's window clips its children, so the panels never draw over the view. Both windows share one window procedure:
	// the keyboard stays with the editor's window, and the view only reads the mouse. (Modified 2026-11-14 by Melanikus (Dietrich), F3:
	// the view used to be the editor's window itself.)
	// (Both made by editor_window.h's EditorWindow_Open since 2026-12-19, the beta.0 plan's piece C: the Windows side is editor_window_win32.cpp.)
	// With nobody at the screen the editor's window is made so that it can't become the active one (WS_EX_NOACTIVATE, as the game makes
	// its own for a test run, win_proj.cpp:593), and it's never shown: the frames are drawn into the view's child window all the same, and
	// saved from there. That's how the F4 stock proof treats its window, and it never took the keyboard in 63 levels; a -picture run that
	// showed its window with ShowWindow(SW_SHOWNOACTIVATE), without WS_EX_NOACTIVATE, did (2026-11-14). Which of the two let it happen
	// wasn't pinned down, so both are done the proof's way. (Joined 2026-11-14 by Melanikus (Hicks) with Dietrich's child window.)
	StartPlace const startPlace = ChooseTheStartPlace(pictureAfter != 0, startSize, startSizeGiven, startFramed, optionsFolder);   // -r, IntengOptions.ini, the monitor (SS-1..SS-13)

	LogString(startPlace.words);
	host::OomGuard_LogTo(std::string(GetSaveFolderPath()) + logFilename);   // after the log's first line: the run's own log, never the one moved along
	EditorWindowStart const windowStart = { startPlace.x, startPlace.y, startPlace.width, startPlace.height, startPlace.popup, pictureAfter != 0 && !pictureShown };
	char const *windowWhy = "";

	if (!EditorWindow_Open(EditorWindowProc, windowStart, &editorWindow, &hWndMain, &windowWhy))
	{
		return Stop(windowWhy);
	}
	RECT client = { 0, 0, 0, 0 };
	EditorWindow_Inside(editorWindow, &client);
	PlaceTheView(client.right - client.left, client.bottom - client.top);
	if (noFile)
	{
		// the game's view is the whole window: the message is shown in the middle of it
		noFileScreenOn = true;
		EditorWindow_PlaceView(hWndMain, 0, 0, client.right - client.left, client.bottom - client.top);
	}
	// A -picture run's window stays hidden, unless -shown asks for it to be on the screen for someone watching (on Windows it was made
	// but never shown until 2026-12-19: -shown only let it become the active window)
	if (!pictureAfter || pictureShown)
	{
		EditorWindow_Show(editorWindow);
	}
	// Files dropped on either window go to the Video screen (video_mode_screen.h), which takes them only while it is up and checks every path first (video_drop.h):
	// EditorWindow_Open lets both take them
	WindowMode = WindowModeSubWindow;

	R_SetShaderTextSource(&host::ShaderText_Find);   // the renderer's shaders from the editor itself, never a shaders folder (shader_text.h): set before Direct3D starts
	// The shaders compiled while the editor was built (added 2026-12-12 for the AvP port; AVP_OpenInteng.vcxproj, BakeShaders), handed to the
	// renderer before Direct3D starts, as the game's own start does (avpx winmain.cpp). Each is taken from here, not compiled again, while the
	// editor's text of it (the line above) is what the build compiled; else it is compiled from that text, as before. Compiling them all took
	// about 2.5 s of every open.
	size_t builtInShaderCount = 0;
	const BuiltInShader *const builtInShaders = BuiltInShaders(&builtInShaderCount);
	R_SetBuiltInShaders(builtInShaders, builtInShaderCount);
	// The Alien's echo sense (avpx echo_sense.h) is a way a player sees, and the editor has no player who sees that way. It is on by default
	// in the game, and the game reads its setting at start; the editor reads no game settings. So it is turned off here, before Direct3D
	// starts: no echo shader is compiled, no sound's samples are read for it, and nothing is drawn differently. Added 2026-12-03 for the
	// AvP port, with the avpx pin that brought it.
	EchoSense_On = false;

	// Direct3D couldn't start: the box says why, with the last error the game's own start noted (logString.h), as plain text. The game
	// writes the same line into its log, avp_log.txt.
	if (!InitialiseDirect3D())
	{
		std::string reason = GetLastErrorMessage();
		while (!reason.empty() && (reason.back() == '\n' || reason.back() == '\r'))
		{
			reason.pop_back();
		}
		// A LOST DEVICE AT START (added 2026-12-14): a program holding the screen in full screen, a game, takes Direct3D's device from every other
		// program, so the editor's can't be made until it lets go. Said as that, with what to do: nothing is wrong with the editor or the level.
		// (A scenario run reads the game's own lines in avp_log.txt and ends as NOT A RESULT: tests/drive_scenario/editor_ended.h.)
		if (reason.find("D3DERR_DEVICELOST") != std::string::npos)
		{
			return Stop((std::string("Direct3D's device was lost as the editor started (the last error the game noted: ") + reason +
				"). Another program holds the screen in full screen, a game perhaps: close it or take it out of full screen, then start the editor again.").c_str());
		}
		return Stop((std::string("Direct3D couldn't start in the editor's window. The last error the game noted: ") +
			(reason.empty() ? std::string("none (the game's log, avp_log.txt, may say more)") : reason)).c_str());
	}
	// No panels' swap chain (ViewSurface_Start): the panels are drawn in the game's own frame, over the level (L-1)
	if (!LevelView_Start(why, sizeof(why)))
	{
		ReleaseDirect3D();
		return Stop(why);
	}

	if (noFile)
	{
		int const code = NoFileScreen(client.right - client.left, client.bottom - client.top, pictureAfter ? picture : nullptr);

		ReleaseDirect3D();
		return code;
	}

	// The small font the panels' text and the menu bar are drawn in is loaded by LevelView_Start above, as the game's own start loads it
	// (winmain.cpp:915-934): its picture, its letters' widths, the red grid taken off it, and the menus' two slider pictures. (Joined
	// 2026-11-14 by Melanikus (Hicks): F3 loaded it here too, which would have made it twice.)

	// The menu bar, from the table of actions for the key layout in use (LoadTheMenus, which also switches off the items that can't be
	// used now). A table the bar refuses is a mistake in the editor's own code: it stops here, saying so.
	// The widest bar's titles, with the room the gray behind them takes past the last (PlanThePanels), as the least client width
	// the titles wrap onto up to kEditorBarMostRows rows, so the least width is the one where the widest page of every screen still wraps into that many (and no title is wider than the window)
	MenuFontStart();   // inteng's own menu font, before the bar is measured with it
	barMinClientWidth = EditorBar_LeastWidth(PanelPass_MenuWidth);

	if (!LoadTheMenus())
	{
		ReleaseDirect3D();
		return Stop("the editor's own table of actions doesn't make a menu bar (editor_actions.cpp)");
	}

	// A -viewmode from the command line: the View menu's own toggles, each used once, in order, before the first frame, and the status
	// line says what the last one did
	for (size_t t = 0; t < startToggleCount && t < kCommandWordMostToggles; t++)
	{
		statusWords = ViewToggles_UseNow(startToggles[t]);
	}

	// A proof run that starts on the Texture Map screen is in the mode, as if its item had been used (the draw mode is Polygon, the previous one kept for the way out)
	if (IsTheTextureMapScreen(barScreen))
	{
		EnterTextureMap();
	}

	FlyCamera camera;
	theCamera = &camera;   // Find moves it (M-1)
	if (!OpenTheLevel(levelName, &camera, ownFolder, levelFile.empty(), pictureAfter, startToggleCount == 0, &outsideShapesWords, why, sizeof(why)))
	{
		ReleaseDirect3D();
		return Stop(why);
	}

	// the plot budget's setting, refused or held (read above): first on the status line, before the level's own words (the run's first look at the line, Dietrich 11-23:
	// set before the level opened, the level's missing-pictures words replaced it)
	if (!budgetWords.empty())
	{
		std::string const both = budgetWords + (statusWords && *statusWords ? std::string("; ") + (char const *)statusWords : std::string());

		statusWords = both.c_str();   // a copy (status_words.h)
	}

	// THE LIVE PANES' TEST SWITCH (shape_pane_gpu.h ShapePaneGpu_RefuseQueries; Dietrich's proof of rule 6): PickerPaneQueriesRefused=1 under [Editor], read
	// ONLY in a hidden run, as ShapesInTests below
	{
		char refused[8] = "";

		if (pictureAfter && ReadSetting(settingsFile, "PickerPaneQueriesRefused", refused, sizeof(refused)) && strcmp(refused, "1") == 0)
		{
			host::ShapePaneGpu_RefuseQueries();
		}
	}

	// SHAPES PART 3 (shapes_start_screen.h; the owner's Option C rule, Drake's spec): the FOUND form, or the search of the maps not yet searched, from the
	// first frame. A hidden test run does none of it unless its ini says ShapesInTests=1 under [Editor], and that line is read ONLY in a hidden run, so a
	// player's ini can't switch anything with it (Drake, 11-23)
	{
		char inTests[8] = "";
		bool const testsAsk = pictureAfter && ReadSetting(settingsFile, "ShapesInTests", inTests, sizeof(inTests)) && strcmp(inTests, "1") == 0;
		host::ShapesStartSetting shapes;
		std::string own = folder;

		while (own.size() > 3 && (own.back() == '\\' || own.back() == '/'))
		{
			own.pop_back();
		}

		shapes.programFolder = own;
		shapes.dataFolder = theGameFolder;
		shapes.settingsFile = settingsFile;
		shapes.fromIni = dataFolderWritten;
		shapes.on = theGameFolder[0] && (!pictureAfter || testsAsk);
		shapes.say = [](std::string const &words) { statusWords.Say(words.c_str(), StatusSayer::Other); };
		shapes.reopen = ShapesReopenTheLevel;
		host::ShapesStartScreen_Begin(shapes);
		ShapesSearchTheOpenedLevel();
	}

	long frames = 0;
	bool pictureSaved = false;
	bool deviceBroken = false;
	bool tookTheKeyboard = false;
	// For a -picture run's report: the sizes the last frame was drawn at, and how many frames waited for the device instead (Added
	// 2026-11-14 by Melanikus (Dietrich), F3.)
	ui::Box drawnView = { 0, 0, 0, 0 };
	int drawnWindowWidth = 0;
	int drawnWindowHeight = 0;
	long framesWaited = 0;
	ScreenPictureReport screenReport = { false, false, 0.0, 0.0 };
	bool screenHidden = false;         // the window wasn't on the screen, so no screen picture could be taken
	ScreenCheckPatch screenPatch = { ui::Box{ 0, 0, 0, 0 }, kPanelPassBackground, nullptr };   // where the screen picture was checked (ScreenCheck_Patch)
	bool firstPanelsSaved = false;     // and the last frame's, as first-panels.png
	ui::Box drawnTitles[ui::kMenuMostMenus] = {};
	while (running)
	{
		StateLine_NewFrame();   // the state line's added fields are this frame's (state_line.h)

		// With nobody at the screen, the editor's window must never become the one with the keyboard (nobody_watching.h). If it ever
		// does, the run says so and fails, so that's never missed. (It's the editor's own window that could: the view is its child.) A -shown run's
		// window is shown for someone watching, and may take the keyboard, so it isn't checked there.
		if (pictureAfter && !pictureShown && EditorWindow_HasKeyboard(editorWindow))
		{
			tookTheKeyboard = true;
		}
		EditorWindow_Pump();
		WaitWhileTheEditorCloses();
		host::VideoModeScreen_TakeTheLeave();   // a leave that waited for a film being saved goes ahead once it has ended (video_mode_screen.h)
		// a setting the settings file couldn't take, with Windows stopped halfway and files left beside it (put_in_place.h): said on the status line and in the
		// log once, whichever of the editor's places wrote it (the words name the files, never their folder). Copying them asks for memory: with none, they
		// stay and are tried again at the next frame, as a refusal's words are below. The log is the sure place: in a frame where a refusal's words wait too,
		// those take the status line right after
		if (!host::PutInPlace_SettingsLeftWords().empty())
		{
			try
			{
				statusWords = host::PutInPlace_SettingsLeftWords().c_str();
				LogString("settings file: " + host::PutInPlace_SettingsLeftWords());
				host::PutInPlace_SettingsLeftWords().clear();
			}
			catch (std::bad_alloc const &)
			{
			}
		}
		if (char const *const refused = host::OomGuard_Refusal())   // an action refused for want of memory says so (oom_guard.h)
		{
			// the words are copied (status_words.h), which asks for memory: with none, the line keeps the words it had (a copy that fails changes nothing), and
			// they are tried again at the next frame. The level is as it was, so this is the one bad_alloc a frame doesn't close for
			try
			{
				statusWords = refused;
				host::OomGuard_RefusalShown();
			}
			catch (std::bad_alloc const &)
			{
			}
		}

		host::OomGuard_TakeTheReserveAgain();   // once a frame too: a refusal gave it back (oom_guard.h)
		if (!running)
		{
			break;
		}

		// Whether this frame can be drawn (view_surface.h), with the view's child window where the layout puts it. When it can't, while
		// the window is minimised or the device is lost, the processor is given back for about 10 ms, or until a message comes, so the
		// editor never spins a whole core waiting. (Added 2026-11-14 by Melanikus (Dietrich), F3.)
		RECT window = { 0, 0, 0, 0 };
		RECT view = { 0, 0, 0, 0 };
		EditorWindow_Inside(editorWindow, &window);
		int const windowWidth = window.right - window.left;
		int const windowHeight = window.bottom - window.top;
		ui::PanelLayout const layout = PlaceTheView(windowWidth, windowHeight);
		EditorWindow_Inside(hWndMain, &view);
		frameViewWidth = view.right - view.left;   // the camera's wide-view turn (MoveTheCamera)
		bool const canDraw = ViewSurface_BeforeFrame(view.right - view.left, view.bottom - view.top, windowWidth, windowHeight);
		view.right = view.left + host::TextScale_ToOwn(view.right - view.left);   // from here the view's size is in the editor's own pixels, as the mouse is (text_scale.h)
		view.bottom = view.top + host::TextScale_ToOwn(view.bottom - view.top);
		if (!canDraw)
		{
			framesWaited++;

			// A device that will never come back: say so and close, rather than show a blank window for good
			if (ViewSurface_IsBroken())
			{
				deviceBroken = true;
				break;
			}

			EditorWindow_Wait(10);
			continue;
		}

		BeginTheFrameStep();   // the frame's distance for the move keys, from the time since the last frame (inteng's speed x frame time)

		// Scroll Lock's pick waiting (CAM-8): inteng's frame stands still inside FUN_004720c0's loop, so nothing moves (the keys held meanwhile act after it, as inteng's held table has them)
		if (ModalWaitOn())
		{
		}
		// Fly (entry points): the keys move the marker picked, the camera stays where it is (FUN_0058b550 swaps the movement state of the camera and the marker)
		else if (entryFlying)
		{
			FlyCamera const before = camera;

			MoveTheCamera(&camera);

			double const scale = local_scale > 0.0 ? local_scale : 1.0;

			entryFlyPlace[0] += (int32_t)((double)(camera.x - before.x) / scale);
			entryFlyPlace[1] += (int32_t)((double)(camera.y - before.y) / scale);
			entryFlyPlace[2] += (int32_t)((double)(camera.z - before.z) / scale);
			camera = before;
			statusWords = "Moving Entry Point";
		}
		else if (flyOn)
		{
			// F: the keys move and turn the flying object, linked or not: it has the mover (slot 2), the camera block slot 0 (0x4df0b1-0x4df0b7); linked (R), the camera follows it in UpdateCameraLink,
			// the orbit's C turned with the object's matrix (V-17)
			MoveTheFlyingObject(true);

		}
		else if (host::SkyMapScreen_Is(barScreen) && host::StarProof_OrbitsShown() && SkyMapOrbitFrame(&camera))
		{
		}
		else if (host::ShapeModeScreen_Is(barScreen) && ShapeModeOrbitFrame(&camera))
		{
		}
		else
		{
			MoveTheCamera(&camera);
		}

		if (!ModalWaitOn())   // Scroll Lock's wait stands the frame still (FUN_004720c0's own loop): no screen frame reads a key or moves anything
		{
			UpdateCameraLink(&camera);
			HierarchyCameraRootFrame(&camera);
		}
		HierarchySaveIfAsked();

		// -fpsorbit: once the script has ended, the camera is put round its last orbit by the wall clock (FpsOrbit_Frame), over what the keys did this frame
		if (fpsOrbitSeconds > 0 && keyScriptDoneAt != 0)
		{
			FpsOrbit_Frame(&camera, fpsOrbitSeconds, frameCapOff);
		}

		if (chooserActive)
		{
			// the preview: the camera is where FUN_004dd6f0 puts it, 2 x the shape's maxx behind the origin, level
			camera.x = 0;
			camera.y = 0;
			camera.z = chooserCameraZ;
			camera.turn = 0;
			camera.look = 0;
			camera.roll = 0;
			FlyCamera_Hold(&camera);   // the game's own camera is set from this one
			LevelView_HideModules(nullptr, 0, true);
			LevelView_HideObjects(nullptr, 0, true);
			ShapePreview_Spin();   // the preview turns, as inteng's does every frame (FUN_004ddb60 0x4ddba2-0x4ddbc2)
		}

		cameraDrawn = camera;
		ScreenLookPass();      // the screen's entry look: the white wire of the hub, Module Linking, Adjacent Modules, Path and Waypoint
		ViewToggles_Apply();   // the View menu's switches, given to the game before it draws the level (view_toggles_game.h)
		frames++;

		// THE FRAME CAP (view-state-table.md H-8; Bishop's ruling 11-16, 10b: copy inteng). inteng's loop waits, after its text and before it draws (WinMain 0x58d012-0x58d02e: GetTickCount
		// again and again), until 40 ms (0x28) have passed since the last frame: at most 25 frames a second (his screenshot: "Frame Rate = 21", GetTickCount's own steps). What depends
		// on frames runs at inteng's speed then: Light Sourcing's blinking attribute (frame % 3, FUN_004ac430), keys held for a number of frames. NAMED: ours sleeps to that moment
		// instead of spinning.
		{
			static DWORD lastFrameTick = 0;
			DWORD const sinceLast = GetTickCount() - lastFrameTick;

			long const capWait = lastFrameTick != 0 ? host::FrameRate_CapWaitMs(sinceLast, frameCapOff) : 0;   // -nocap: no wait, for a frame-rate measure

			if (capWait > 0)
			{
				Sleep((DWORD)capWait);
			}

			lastFrameTick = GetTickCount();
		}

		// -fps: the renderer once, then the frames drawn every second (FrameRate_Count)
		if (frameRateSaid)
		{
			FrameRate_Count(frameCapOff);
		}

		// the view distance, kept for the next start whenever it changed (H-7; inteng writes it at the end, FUN_004732a0: kept at once here, as the speed is). When the settings file can't
		// be written the status line says so, and the log once with the file and the error (row ML-E-10 of module-linking-map-dietrich.md: "doesn't remember"; inteng says nothing)
		{
			static int32_t viewDistanceWritten = -1;
			static bool viewDistanceNotKeptLogged = false;

			if (viewDistance != viewDistanceWritten && layoutSettingsFile[0] && !viewDistanceFromCommandLine)
			{
				char number[16];

				_snprintf_s(number, sizeof(number), _TRUNCATE, "%d", viewDistance);

				std::string why;
				bool filesLeft = false;
				bool const kept = host::PutInPlace_WriteSetting(layoutSettingsFile, "Editor", "ViewDistance", number, &why, &filesLeft);   // written over only whole (put_in_place.h)
				bool const changedSinceStart = viewDistanceWritten != -1;   // the first write is the start's own distance: nothing was changed yet, so nothing is said

				viewDistanceWritten = viewDistance;

				// files left beside the settings file are said by the next frame's look at PutInPlace_SettingsLeftWords, whatever wrote the setting
				if (!kept && changedSinceStart && !filesLeft)
				{
					statusWords = "The view distance has changed, but AVP_OpenInteng.ini couldn't be written, so the editor starts with the distance it had before next time";

					if (!viewDistanceNotKeptLogged)
					{
						LogString("view distance: not kept, " + why);   // the file's name, never its folder (put_in_place.h)
					}
				}

				viewDistanceNotKeptLogged = changedSinceStart ? !kept : viewDistanceNotKeptLogged;
			}
		}

		if (mixedProof && pictureAfter && frames == 5)
		{
			ViewToggles_UseNow(host::ViewToggle::Polyline);
			ViewToggles_SetMixed(true);

			int32_t const here[3] = { (int32_t)theCamera->x, (int32_t)theCamera->y, (int32_t)theCamera->z };
			int32_t const room = LevelView_ModuleAt(here);

			if (room >= 0)
			{
				showAllModules.assign(1, room);
				showAllColours.assign(1, 0xFF7F007Fu);
			}

			printf("AVP_OpenInteng: mixed proof: the room under the camera is %d\n", room);
		}

		if (showAllProof && pictureAfter && frames == 5)
		{
			ShowAllTheModules();
			printf("AVP_OpenInteng: %s\n", statusWords ? statusWords : "");
		}

		// the Fast Files proof: the same call as the hub's menu item; its plan window stays up (nothing is written until Ok, and a proof run never clicks it)
		if (fastFilesProof && pictureAfter && frames == 5)
		{
			host::FastFiles_Start(false);
			printf("AVP_OpenInteng: fast files proof: %s\n", statusWords ? statusWords : "");
		}

		if (strategyAllKinds && pictureAfter)
		{
			RunTheAllKindsProof(frames);
		}

		if (strategyProof && pictureAfter)
		{
			RunTheStrategyProof(frames);
		}

		AutoLinkFrame();   // AutoLink's run, when one is on (autolink_runner.h): its trees, its display, its end
		DeleteLinksFrame();   // Delete Links' run, when one is on: one module a frame

		if (autoLinkShowFeed)   // in a harness run too (its -picture names the level, so pictureAfter is 0 there)
		{
			FeedTheAutoLinkShow(frames);
		}

		if (trackProof && pictureAfter)
		{
			RunTheTrackProof(frames);
		}

		if (exitProof && pictureAfter)
		{
			RunTheExitProof(frames);
		}

		if (modelProof && pictureAfter)
		{
			RunTheModelProof(frames);
		}

		if (sClickProof && pictureAfter)
		{
			RunTheSClickProof(frames);
		}

		if (movementProof && pictureAfter)
		{
			RunTheMovementProof(frames);
		}

		if (hideProof && pictureAfter && frames == 5)
		{
			LevelView_HideObjects(nullptr, 0, true);
		}

		// -hierarchyproof: the model is shown three metres in front of the camera on the fifth frame, at its point of its sequence
		if (hierarchyProof && pictureAfter && frames == 5)
		{
			int32_t place[3] = { camera.x, camera.y, camera.z };
			std::string why;
			bool const shownIt = ShowTheModelInFront(hierarchyProofModel.c_str(), hierarchyProofHierarchy.c_str(), hierarchyProofSequence, hierarchyProofSub, place, &why);

			if (hierarchyProofPosition < 0)
			{
				HierarchyView_Play(true, true);   // a position below 0 means play it: the picture is taken after as many frames as -picture says, 50 ms each
			}
			else
			{
				HierarchyView_SetPosition(hierarchyProofPosition);
			}
			int32_t const cameraPlace[3] = { camera.x, camera.y, camera.z };

			printf("AVP_OpenInteng: hierarchy proof: model %s sequence %d.%d at %d: %s%s (the camera is in room %d, the model in room %d)\n", hierarchyProofModel.c_str(), hierarchyProofSequence, hierarchyProofSub,
				hierarchyProofPosition, shownIt ? "shown at " : "NOT SHOWN: ", shownIt ? (std::to_string(place[0]) + " " + std::to_string(place[1]) + " " + std::to_string(place[2])).c_str() : why.c_str(),
				(int)LevelView_ModuleAt(cameraPlace), (int)LevelView_ModuleAt(place));

			std::vector<HierarchyViewSequence> sequences;

			{
				std::vector<HierarchyViewSection> sections;

				if (HierarchyView_Sections(&sections))
				{
					printf("AVP_OpenInteng: hierarchy proof: sections (%s):", HierarchyView_HasTurret() ? "has a dum turret" : "no dum turret");

					for (HierarchyViewSection const &one : sections)
					{
						printf(" [%s]", one.name.c_str());
					}

					printf("\n");
				}
			}

			if (HierarchyView_Sequences(&sequences))
			{
				printf("AVP_OpenInteng: hierarchy proof: the hierarchy's sequences (type.sub: frames, length):");

				for (HierarchyViewSequence const &one : sequences)
				{
					printf(" %d.%d: %d, %d;", one.sequence, one.sub, one.frames, one.time);
				}

				printf("\n");
			}
		}

		if (HierarchyView_IsShown() && onHierarchy)
		{
			hierarchyMode.position = HierarchyView_Position();
		}

		if (HierarchyView_IsShown())
		{
			static DWORD lastHierarchyTick = 0;
			DWORD const nowTick = GetTickCount();
			int const elapsed = lastHierarchyTick == 0 ? 0 : (int)(nowTick - lastHierarchyTick);

			lastHierarchyTick = nowTick;

			int const frameMs = pictureAfter ? 50 : (elapsed > 250 ? 250 : elapsed);

			// , / . HELD (HP-17, FUN_004889d0 0x489f9d-0x48a030): each frame a quarter of the frame time (DAT_00d876dc, 16.16 seconds; (t + (t >> 31 & 3)) >> 2), ',' first then '.'.
			// No Shift: FUN_0047bb20 / FUN_0047b9c0 move a STOPPED main's timer (and with Y's switch the stopped turret and deltas); Shift: inteng's [2] (the newest delta, else the turret), running or not.
			// inteng's FUN_0047b9c0 / FUN_0047bb20 add a stopped delta's step to its +0x28 (the running word, 0x47baaa / 0x47bbfd), so it starts running: INTENG BUG, FIXED (section 15, HP-17): its timer moves.
			if (onHierarchy && !AMenuIsOpen() && !ADialogIsOpen() && promptFor == kPromptNone && !ModalWaitOn() && (keyDown[kKeyComma] || keyDown[kKeyPeriod]))
			{
				int32_t const frameTime = (int32_t)(((int64_t)frameMs * 65536) / 1000);
				int32_t const quarter = (frameTime + ((frameTime >> 31) & 3)) >> 2;

				// ',' first, then '.', each its own call as inteng's two tests (0x48a018 / 0x48a026): with both held a stopped delta is already running after ',' (Vasquez's review)
				if (keyDown[kKeyComma])
				{
					ShiftDown() ? HierarchyView_ScrubSecond(-quarter, hierarchyMode.deltaSelected) : HierarchyView_ScrubMain(-quarter, hierarchyPlayAll);
				}

				if (keyDown[kKeyPeriod])
				{
					ShiftDown() ? HierarchyView_ScrubSecond(quarter, hierarchyMode.deltaSelected) : HierarchyView_ScrubMain(quarter, hierarchyPlayAll);
				}
			}

			// every new player starts with "Play commands affect all sequences" off (FUN_00477450 0x477603: +0x88 = 0)
			{
				static uint32_t playersSeen = 0;

				if (hierarchyMode.playersMade != playersSeen)
				{
					playersSeen = hierarchyMode.playersMade;

					if (hierarchyPlayAll)
					{
						hierarchyPlayAll = false;

						if (HierarchyView_ToggleTurretFollows())
						{
							HierarchyView_ToggleTurretFollows();
						}
					}
				}
			}

			// the applied shape sets on the model (HF-0x43, inteng FUN_00477b40 -> FUN_0047e9f0): put on again when the list or the model shown changes
			{
				static std::string appliedKey;
				std::string key = std::to_string(HierarchyView_ShowCount()) + ":";

				for (int32_t const member : hierarchyMode.applied)
				{
					key += std::to_string(member) + ",";
				}

				if (key != appliedKey && hierarchyModelOpen)
				{
					std::vector<model::AlternateSetInfo> alternates;
					std::vector<std::string> names;

					if (!hierarchyMode.applied.empty() && host::HierarchyEdit_AlternateSets(&hierarchyModelFile, &alternates) == host::HierarchyEditResult::Done)
					{
						for (int32_t const member : hierarchyMode.applied)
						{
							for (model::AlternateSetInfo const &one : alternates)
							{
								if (one.number == member)
								{
									names.push_back(one.name);
								}
							}
						}
					}

					HierarchyView_ApplyShapeSets(names);
					appliedKey = key;
				}
			}

			HierarchyView_Frame(frameMs);
			if (onHierarchy && HierarchyView_IsPlaying() && !pictureAfter && GetTickCount() > hierarchyAnswerUntil)
			{
				HierarchyStatus();
			}
		}

		// -texmapproof: on the fifth frame, the game has its blocks in play: the polygon map is checked against them and some polygons are selected for the picture
		if (texMapProof && pictureAfter && frames == 5)
		{
			EnterTextureMap();
			RunThePolygonMapCheck();
			SelectSomePolygonsForTheProof();
			RunTheFlipProof();
		}

		bool const lastFrame = pictureAfter && frames >= pictureAfter;
		// A harness picture asked for since the last frame is saved as this frame is drawn, before it's shown, as first-picture.png is. On
		// a -picture run's last frame, first-picture.png is saved instead, and the harness is told its picture wasn't.
		int const harnessPicture = harnessPictureAsked;
		char harnessPicturePath[MAX_PATH] = "";
		char harnessScreenPath[MAX_PATH] = "";
		char harnessPanelsPath[MAX_PATH] = "";

		harnessPictureAsked = 0;

		bool const harnessPathsMade = harnessPicture && !lastFrame
			&& _snprintf_s(harnessPicturePath, sizeof(harnessPicturePath), _TRUNCATE, "%spicture-%d.png", folder, harnessPicture) >= 0
			&& _snprintf_s(harnessScreenPath, sizeof(harnessScreenPath), _TRUNCATE, "%sscreen-%d.png", folder, harnessPicture) >= 0
			&& _snprintf_s(harnessPanelsPath, sizeof(harnessPanelsPath), _TRUNCATE, "%spanels-%d.png", folder, harnessPicture) >= 0;

		// This frame's panels, worked out first and added to the game's own frame as it is drawn, over the level (L-1)
		host::PaintText panelLines[kPanelPassMostExtras];
		host::PaintBox panelBoxes[kPanelPassMostExtras];
		FramePanels framePanels = { host::TextScale_ToOwn(windowWidth), host::TextScale_ToOwn(windowHeight), PlanThePanels(layout, panelLines, panelBoxes, drawnTitles) };   // (the editor's own pixels)
		// The selected object is drawn in green (level_view.h)
		{
			uint8_t ids[kLevelViewMostSelected][host::kSelectionIdBytes];
			size_t const count = host::Selection_SetCount() < kLevelViewMostSelected ? host::Selection_SetCount() : kLevelViewMostSelected;

			for (size_t i = 0; i < count; i++)
			{
				host::Selection_SetMember(i, ids[i]);
			}

			LevelView_SelectObjects(ids, count);
		}

		// The three orthographic views, on the track and point screens: over the whole middle of the window, fitted to the level once it is known
		{
			bool const on = ThreeViewsOn() && !(placementSplit && barScreen < host::kIntengScreenCount && strcmp(host::kIntengScreens[barScreen].name, "Track Editing") == 0);

			threeBox = ui::Box{ 0, layout.view.y, layout.view.width, layout.view.height };   // (the editor's own pixels, as the layout: text_scale.h)

			// The lines in the 3D view (Waypoint mode's boxes, the entry point markers) are taken away when that mode is not shown
			static bool worldLinesShown = false;

			RefreshTheEntryMarkers();

			// Scroll Lock's wait stands the screen's frame still (FUN_004720c0's own loop runs only the message pump and its pick): the keys held meanwhile change nothing (no light, no view distance,
			// no scale) until it ends (camera-closeout-drake.md CAM-8)
			if (!ModalWaitOn())
			{
				LightKeysEveryFrame();
			}

			AdjacencyEveryFrame();

			PathTintsEveryFrame();

			R_SetEditorFarPlane(editorOptions.polygonViewDistance ? (float)viewDistance / 100.0f : 0.0f);   // Use Polygon View Distance (0x1f6): FUN_00474ee0 every frame, in every mode (bible-check.md M-5)

			if (!ModalWaitOn())
			{
				StrategyViewDistanceEveryFrame();
				HubViewDistanceEveryFrame();
			}

			// Path mode's H and N (FUN_004f9d10 0x4f9e74: slots 0xd87a88 / 0xd87a8e): the view distance +500000 for each frame H is held, -500000 for N (never below 0)
			if (OnThePathScreen() && !AMenuIsOpen() && !ModalWaitOn())
			{
				// one frame of the keys: the step asks first whether it would pass an end (view_distance_step.h)
				viewDistance = host::ViewDistance_Stepped(viewDistance, keyDown['H'] != 0, keyDown['N'] != 0);
			}

			// Object Placement's H and N, its view distance rule and the data of its text lines (PlacementFrame: OP-80, OP-4 (5)); off that screen it takes its rule away
			if (!ModalWaitOn())
			{
				PlacementFrame();
			}

			static bool trianglesShown = false;

			// the selected object is RED in Object Placement and Strategy Data (inteng's block mark 0x40000000 -> item flag 0x80 -> 0xff0000), green elsewhere
			// while a kind's Edit view runs, the current object is not red (FUN_005286b0 0x5286d7 FUN_00529480 before the view, 0x5286f9 FUN_00529470 after it): its green shows
			// the Construction hub's selection (view-state-table.md H-2a, H-2c: FUN_00444750 0x4449b7 / 0x44498c): ORANGE 0xff7f00 for a module and an object alike, GREEN while Module Overlaps is on
			bool const onTheHub = barScreen < host::kIntengScreenCount && strcmp(host::kIntengScreens[barScreen].table, "0x5ced30") == 0;
			uint32_t const hubSelection = moduleOverlapsOn ? 0xFF00FF00u : 0xFFFF7F00u;

			// Module Linking draws no selection colour: only the tree's colours (FUN_004c0720) and its picks 0x7f007f (FUN_004c17a0 0x4c18b2). Our selection's green went to a picked DOOR
			// (an object by its ID) before the pick's colour, and the first colour given to a block wins: the door showed green, not 0x7f007f (Dietrich 11-16)
			// Copy Strategy's collector: the source (the selection) is not red while it runs (FUN_00528340 0x5283a5 FUN_00529480; back at 0x5285bd); its members are (FlagViewTints)
			// while a view's OBJECT PICK runs (FUN_00527540) the selection is the pick, and it IS red: 0x52754a / 0x527629 FUN_00529470, off at 0x527620 / 0x52763a / 0x527676 (S-62)
			// LIGHT SOURCING (light-closeout-frost.md TB-L4, Vasquez 11-18): RED too. Its Object mode's pick sets item flag 0x80 on the object straight (FUN_004ab200 -> FUN_0046db60; the last one's
			// taken off, FUN_0046db90, and by Select > Light, 0x4aac7a) and Light mode's pick marks the block 0x40000000 (0x4aaeb0), both drawn 0xff0000 by FUN_004980f0; ours was green there
			uint32_t const selectedColour = OnModuleLinkingScreen() || (OnStrategyScreen() && ((strategyEditFan && strategyPickField.empty()) || copyCollecting)) ? 0u :
				(OnAPlacementScreen() || OnStrategyScreen() || OnALightScreen() ? 0xFFFF0000u : (onTheHub ? hubSelection : 0xFF00FF00u));
			char selectedColourWord[16];

			LevelView_SetSelectedColour(selectedColour);
			snprintf(selectedColourWord, sizeof(selectedColourWord), "%06x", (unsigned)(selectedColour & 0xFFFFFFu));
			StateLine_Add("selectedcolour", selectedColour ? selectedColourWord : "");   // the harness's: the colour the selected objects are drawn in ("" none)
			StateLine_Add("selectedname", CurrentPlacedName());   // the harness's: the name of the placed object or sound that is current on Object Placement ("" none)

			bool const iconsWanted = !OnALightScreen() && !(stabilityActive && OnStrategyScreen()) && (OnAPlacementScreen() || OnStrategyScreen()) && !placementSplit;   // (inteng's Edit view's black screen showed none, S-KC-1; the owner's box draws the level, its icons too, round the view's box, which covers what is behind it)

			// HIERARCHY'S PLATFORM FLOOR (hierarchy-closeout-frost.md TB-4; Vasquez 11-17): FUN_0048d230 makes it at the mode's start (0x4887e0), one polygon of four points 100,000 of inteng's units
			// either side across x and 1,000,000 along z at y 0 (1 m and 10 m of the world's), the texture "Platform.rim" (FUN_0057a850 0x57a978: DAT_00915078) loaded through CL_LoadImageOnce,
			// and when that finds no file a flat WHITE polygon (0x48d30e: kind 2, colour 0xffffff); FUN_0048d5c0 shows it while the platform is on (Toggle on/off, DAT_00637118) and hides it
			// when it is off, scrolling the texture's v by the speed. His Tools folder (and the tools' own install) has no Platform.rim, so inteng draws the white floor: ours draws that.
			// NAMED: a Platform.rim is never looked for here (no textured floor, so no scrolling).
			bool const platformWanted = onHierarchy && hierarchyMode.platformOn;
			std::vector<LevelViewTriangle> mergeTriangles;
			bool const mergeWanted = TextureMergeFrame(&mergeTriangles);   // Texture Map's Merge viewing: the shape's polygons in their colours (texture_submodes.cpp)

			if (trianglesShown && !OnALightScreen() && !(stabilityActive && OnStrategyScreen()) && !iconsWanted && !platformWanted && !mergeWanted)
			{
				LevelView_WorldTriangles(nullptr, 0);
				trianglesShown = false;
			}

			// the platform floor: its four points, two triangles, white (Hierarchy is none of the screens below, which draw their own triangles)
			if (platformWanted)
			{
				int32_t const corner[4][3] = { { -1000, 0, 10000 }, { 1000, 0, 10000 }, { 1000, 0, -10000 }, { -1000, 0, -10000 } };
				LevelViewTriangle floor[2];

				for (int i = 0; i < 3; i++)
				{
					floor[0].a[i] = corner[0][i];
					floor[0].b[i] = corner[1][i];
					floor[0].c[i] = corner[2][i];
					floor[1].a[i] = corner[0][i];
					floor[1].b[i] = corner[2][i];
					floor[1].c[i] = corner[3][i];
				}

				floor[0].colour = floor[1].colour = 0xFFFFFFFFu;
				trianglesShown = true;
				LevelView_WorldTriangles(floor, 2);
			}

			if (mergeWanted)
			{
				trianglesShown = true;
				LevelView_WorldTriangles(mergeTriangles.data(), mergeTriangles.size());
			}
			else if (OnALightScreen())
			{
				static uint32_t markerFrame = 0;
				std::vector<LevelViewTriangle> lightTriangles;

				LightMarkerTriangles(&lightTriangles, markerFrame++);
				worldLinesShown = true;
				trianglesShown = true;
				host::WorldOverlay_Lines(nullptr, 0);
				LevelView_WorldTriangles(lightTriangles.data(), lightTriangles.size());
			}
			else if (iconsWanted)
			{
				static uint32_t iconFrame = 0;
				std::vector<LevelViewTriangle> iconTriangles;

				SpecialIconTriangles(&iconTriangles, iconFrame++, OnStrategyScreen());
				trianglesShown = true;
				LevelView_WorldTriangles(iconTriangles.data(), iconTriangles.size());
			}
			else if (stabilityActive && OnStrategyScreen())
			{
				std::vector<host::TrackLine> boxLines;
				std::vector<LevelViewTriangle> boxTriangles;

				StabilityShapes(&boxLines, &boxTriangles);
				worldLinesShown = true;
				trianglesShown = true;
				host::WorldOverlay_Lines(boxLines.data(), boxLines.size());
				LevelView_WorldTriangles(boxTriangles.data(), boxTriangles.size());
			}
			else if (!entryMarkers.empty() && !OnWaypointModules())   // (Waypoint mode 0: WaypointAllPass sends the markers with every network, one list)
			{
				std::vector<host::TrackLine> markerLines;

				EntryMarkerLines(&markerLines);
				worldLinesShown = true;
				host::WorldOverlay_Lines(markerLines.data(), markerLines.size());
			}
			else if (worldLinesShown && !WaypointWorldOn() && !OnWaypointModules() && !RainPreviewWanted())   // (mode 0: WaypointAllPass; the rain's view: RainPreviewPass)
			{
				host::WorldOverlay_Lines(nullptr, 0);
				worldLinesShown = false;
			}

			GizmoScreen_ViewAt(threeMainBox.width > 0 ? threeMainBox.x : 0, threeMainBox.width > 0 ? threeMainBox.y : 0);   // the split screen's 3D view is its bottom right quarter (its pick's box)
			GizmoScreen_Frame(threeMainBox.width > 0 ? threeMainBox.width : layout.view.width, threeMainBox.width > 0 ? threeMainBox.height : layout.view.height, barScreen < host::kIntengScreenCount ? host::kIntengScreens[barScreen].name : nullptr);   // the mouse gizmo's lines (P1)
			WaypointGizmo_Frame(layout.view.width, layout.view.height);   // the waypoint-box gizmo's lines, after Drake's (waypoint_gizmo.h)
			WaterGizmo_Frame(layout.view.width, layout.view.height);   // the water surface's gizmo lines, after Drake's (water_gizmo.h)
			WaterfallGizmo_Frame(layout.view.width, layout.view.height);   // the waterfall's gizmo lines, after the water's (waterfall_gizmo.h)
			host::ShapeMode_EditFrame(threeMainBox.width > 0 ? threeMainBox.x : 0, threeMainBox.width > 0 ? threeMainBox.y : 0, threeMainBox.width > 0 ? threeMainBox.width : layout.view.width, threeMainBox.width > 0 ? threeMainBox.height : layout.view.height);   // Shape Mode's piece gizmo, after the other gizmos' (shape_mode.h)

			// inteng's 3-view screen shows the TRACK of the selected object, in the object's own space, centre at 0, 0, 0 (run 18). Its lines are made again when
			// the selection changes or the track does.
			TrackPlayFrame();
			TrackWorldLines();
			host::AutoPlotGrid_ProbeFrame(LevelObjects_OpenForEdit());   // the harness's AutoPlotProbe (autoplot_grid.h)

			// Edit Extents' three views: inteng's are cameras on the same scene (FUN_005846b0), so they show the boxes and links as the 3D view draws them (WaypointView_WorldLines, W-2 / W-3)
			if (on && WaypointViewsOn())
			{
				std::vector<host::TrackLine> wpLines;

				host::WaypointView_WorldLines(waypointMode, local_scale, &wpLines);

				// FUN_005846b0 / FUN_005880e0 (W-5): each view centred on the AI module's master's place (made again each time Edit Extents is entered) and moved by Shift + right drag
				// (WaypointPanDrag), at the mode's scale of inteng's units a pixel (100 to the millimetre: 5000 is 50 mm a pixel)
				if (waypointMode.ViewsMade() != waypointViewsSeen)
				{
					int32_t centreFile[3];
					double const scale = local_scale > 0.0 ? local_scale : 1.0;

					waypointMode.ViewsCentre(centreFile);

					for (int i = 0; i < 3; i++)
					{
						waypointViewCentre[i] = (int64_t)floor((double)centreFile[i] * scale + 0.5);
					}

					waypointViewsSeen = waypointMode.ViewsMade();
				}

				host::ThreeView_Centre(waypointViewCentre, waypointMode.ViewScale() / 100 > 0 ? waypointMode.ViewScale() / 100 : 1, &threeViews);
				threeViewsFitted = true;
				LevelView_ThreeViewLines(wpLines.data(), wpLines.size());
				trackSeenChanges = 0xFFFFFFFFu;   // the track's own lines are made again when a track screen comes back
			}
			else if (on && (host::Selection_Changes() != trackSeenChanges || trackDirty || trackPlaying))
			{
				std::vector<host::TrackLine> trackLines;
				bool const remake = host::Selection_Changes() != trackSeenChanges || trackDirty;
				int32_t maxAbs[3] = { 0, 0, 0 };
				host::Selected const shown = host::Selection_Get();
				host::TrackClip clip;

				if (!remake)
				{
					trackLines = trackPlayBase;   // the track as it was when the play began: only the cross moves
				}
				else
				{
				trackDirty = false;
				trackSeenChanges = host::Selection_Changes();

				// THE OBJECT ITSELF (his report 2026-12-12: "Edit pivot switches to 4 view and I see nothing on the other 3 views"). inteng's pivot edit shows the object's own shape
				// at 0,0,0, unturned, with the level hidden (FUN_004f3770 with FUN_004eff90's copy of the object), so the pivot is placed against it; ours drew only the track's
				// crosses there, with nothing to place them against. Its sides go first, in the selection's green, so the track's crosses are drawn over them. The views are fitted
				// to the shape alone, as inteng's are sized to the object (its scale R / 100, three_view.h): fitted to the track too, a switch was 90 by 25 pixels and hidden under the
				// cursor. The track's crosses past the shape's size fall outside the views and are cut off at each view's edge (the renderer draws each view in its own box)
				std::vector<host::TrackLine> shapeLines;
				int32_t shapeAbs[3] = { 0, 0, 0 };

				if (shown.kind == host::SelectedKind::Object && TrackPivotEditing())
				{
					LevelView_ObjectShapeLines(shown.objectId, 0xFF00FF00u, 4000, &shapeLines, shapeAbs);   // (4000: the views take 4096 lines, the rest is the track's)

					// THE GAME HOLDS NO BLOCK FOR EVERY OBJECT (reported 2026-12-20: the pivot edit's views still black but for the track's crosses). The lookup above finds an object's block by its strategy's name,
					// the object's ID, and the game keeps no such block for 68 of Stranded's 107 objects (the ground, the canyon walls, ...), so it gave nothing and the views had only the crosses to show. Such an
					// object's shape is read from the level file instead, as Shape Mode and the orbit read it (the shape's own points and polygons, unturned, about the object's place), and drawn the same
					// green. An object with no shape in the file either (a trigger volume) has none to show: the views have the crosses alone, as they had.
					if (shapeLines.empty())
					{
						OpenLevelFile *const shapeFile = LevelObjects_OpenForEdit();
						model::ShapeModel fileShape;
						std::string shapeWhy;

						if (shapeFile && shapeFile->Level() && host::ShapeEdit_Read(shapeFile->Level(), shapeFile, shown.objectId, &fileShape, nullptr, &shapeWhy) == host::ShapeEditResult::Done)
						{
							std::vector<int32_t> xyz;
							std::vector<host::OutlinePolygon> polygons;

							xyz.reserve(fileShape.points.size() * 3);
							polygons.reserve(fileShape.polygons.size());

							for (model::ShapePoint const &point : fileShape.points)
							{
								xyz.push_back(point.x);
								xyz.push_back(point.y);
								xyz.push_back(point.z);
							}

							for (model::ShapePolygon const &polygon : fileShape.polygons)
							{
								host::OutlinePolygon one = {};

								for (int k = 0; k < 5; k++)
								{
									one.corners[k] = polygon.corners[k];
								}

								one.count = polygon.cornerCount;
								polygons.push_back(one);
							}

							host::TrackView_ShapeOutline(xyz.data(), fileShape.points.size(), polygons.data(), polygons.size(), 0xFF00FF00u, 4000, &shapeLines, shapeAbs);
						}
					}
				}

				if (shown.kind == host::SelectedKind::Object && TrackClipNow(LevelObjects_OpenForEdit(), shown.objectId, &clip) == host::TrackEditResult::Done
					&& clip.track.size() > 12)
				{
					uint8_t const *const payload = (uint8_t const *)clip.track.data() + 12;
					size_t const length = clip.track.size() - 12;

					if (host::TrackView_Section(payload, length, 0, -1, &trackLines, maxAbs, &trackSectionCount))
					{
						host::ThreeView_FitTrack(shapeLines.empty() ? maxAbs : shapeAbs, &threeViews);

						// the current section's start and end markers only, as FUN_004f0da0 shows them; the number wraps round the count as it does
						trackSection = trackSectionCount ? (int32_t)(((int64_t)trackSection % (int64_t)trackSectionCount + (int64_t)trackSectionCount) % (int64_t)trackSectionCount) : 0;
						host::TrackView_Section(payload, length, 6 * threeViews.top.scaleX, trackSection, &trackLines, maxAbs, nullptr, !trackShowStart && OnTheTrackScreen());
					}
				}

				if (trackLines.empty())
				{
					host::ThreeView_FitTrack(shapeLines.empty() ? maxAbs : shapeAbs, &threeViews);
					trackSectionCount = 0;
				}

				trackLines.insert(trackLines.begin(), shapeLines.begin(), shapeLines.end());

				if (trackPlayBaseWanted)
				{
					trackPlayBase = trackLines;
					trackPlayBaseWanted = false;
				}
				}

				// the object being played along the track, as the game's own track code places it: a cross in the three views
				if (trackPlaying)
				{
					int32_t half = 6 * threeViews.top.scaleX;

					half = half > 0 ? half : 1000;

					for (int axis = 0; axis < 3; axis++)
					{
						host::TrackLine line = {};

						memcpy(line.from, trackPose.place, sizeof(line.from));
						memcpy(line.to, trackPose.place, sizeof(line.to));
						line.from[axis] -= half;
						line.to[axis] += half;
						line.colour = host::kTrackOffsetColour;
						trackLines.push_back(line);
					}
				}

				threeViewsFitted = true;
				LevelView_ThreeViewLines(trackLines.data(), trackLines.size());
			}

			// Waypoint mode's modes 1 to 3: the 3D view draws the boxes and the links in inteng's colours (waypoint_view.h WaypointView_WorldLines, W-2 / W-3; the avpx hook R_SetEditorWorldLines)
			if (WaypointWorldOn())
			{
				std::vector<host::TrackLine> worldWaypoints;

				host::WaypointView_WorldLines(waypointMode, local_scale, &worldWaypoints);
				worldLinesShown = true;
				host::WorldOverlay_Lines(worldWaypoints.data(), worldWaypoints.size());
			}
			else if (!PlotPreviewView_Shown().on && WaypointAllPass()) worldLinesShown = true;   // THE WAYPOINT DISPLAY (Vasquez 11-19): mode 0 draws every AI module's alien network (strategy_data_screen.cpp); not while THE PLOT'S PREVIEW sends its own lines (plot_preview_view.h)
			else if (RainPreviewPass()) worldLinesShown = true;   // RAIN (AvPx)'S ROOF PREVIEW (Drake 11-29): View Flag > Rain (AvPx) shows where each ticked module's rain lands (strategy_data_screen.cpp)

			// The current module of the module screens is drawn purple, as inteng draws the picked module there (Construction, Adjacent Modules, Module Linking)
			{
				bool moduleScreen = false;

				if (barScreen < host::kIntengScreenCount)
				{
					char const *const table = host::kIntengScreens[barScreen].table;

					moduleScreen = strcmp(table, "0x5ced30") == 0 || strcmp(table, "0x5c3508") == 0 || strcmp(table, "0x5e2e38") == 0 || strcmp(table, "0x5e2c88") == 0;
				}

				host::Selected const current = host::Selection_Get();

				LevelView_SetCurrentModule(moduleScreen && current.kind == host::SelectedKind::Module ? current.moduleIndex : -1);
				// H-2a: on the hub the selected module is the selection's ORANGE (green with Module Overlaps on), not the module screens' purple
				LevelView_SetCurrentModuleColour(onTheHub ? hubSelection : 0xFF7F007Fu);

				// Module Linking's own view rules (view distance, only the linked modules)
				LinkFollowPass(barScreen < host::kIntengScreenCount && strcmp(host::kIntengScreens[barScreen].table, "0x5e2e38") == 0);
				ModuleLinkingViewPass(barScreen < host::kIntengScreenCount && strcmp(host::kIntengScreens[barScreen].table, "0x5e2e38") == 0, barScreen < host::kIntengScreenCount && strcmp(host::kIntengScreens[barScreen].table, "0x5c3508") == 0);
				TextureMapViewPass(onTextureMap);   // Texture Map's view distance rule (FUN_00544070; texture_map_screen.cpp)
			}


			LevelView_ThreeViews(on, threeViews, threeCursor, threeBox.x, threeBox.y, threeBox.width, threeBox.height);
			WaypointHidePass();
			UpdateModuleTints(barScreen < host::kIntengScreenCount && strcmp(host::kIntengScreens[barScreen].table, "0x5c3508") == 0);
			UpdateDummyObject();
			LevelView_SetProjectionScale((onHierarchy && hierarchyMode.viewKind == 1 ? 0.5f : 1.0f) * zoomScale);
			zoomViewBox = threeMainBox.width > 0 ? threeMainBox : layout.view;
			// Hierarchy's detail level is always the mode's own (off at the start, 0x4887da): with Adaptive Degradation on, inteng's pick sets it each frame (HierarchyAdaptivePick, FUN_00479b80),
			// never the game's own pick by the depth to the model
			LevelView_SetAdaptiveDegradation(!onHierarchy);
			HierarchyAdaptivePick();
			HierarchyView_SetDetailLevel(onHierarchy ? hierarchyDetail : -1);
			if (onHierarchy)
			{
				HierarchyView_ApplyDetail();
			}
			UpdateHiddenModules();

			// THE VIEW SWITCH (reassess/hierarchy.md H-VS-1 / H-VS-2 / H-VS-5): a hierarchy chosen in Hierarchy mode makes inteng's player, FUN_0048b550 -> FUN_00477450(hier, 0, list of EVERY record of
			// the level, 0x48b5ea-0x48b606), which sets +0x5c |= 4 (not drawn) and +0x64 |= 0x800000 (never shown again by a view-distance pass) on each of them (0x4776f0-0x477765): every module and every
			// placed object disappears and only the hierarchy's own sections are drawn (FUN_0047dc90), the "animation player" Melanikus saw. Choosing another hierarchy hands the hidden list on (0x48b729-
			// 0x48b779): the level stays hidden. Exit (FUN_004888d0) frees the player; the level's records come back with the next screen. Ours: every module and every object the level places is not drawn
			// while the Hierarchy screen has a hierarchy chosen (re-asserted each frame, after the hidden set); the model's blocks are no placed objects (no strategy block), so they are drawn.
			// NAMED DIFFERENCE: inteng draws the chosen hierarchy's sections in their rest place before a sequence is chosen (the player has no main sequence, [0] = 0); ours shows the model once a
			// sequence is chosen (the game's pose code needs one): between the two dialogs the view is empty.
			{
				static bool levelHiddenForHierarchy = false;
				bool const want = onHierarchy && hierarchyModelOpen && !hierarchyMode.hierarchy.empty();

				// BEFORE A SEQUENCE (HP-31): the chosen hierarchy's sections are the file's own objects at the origin with the identity turn (FUN_0047e320), drawn there until a main sequence places them;
				// once the view shows the model (a sequence chosen) they are hidden with the rest. NAMED: done for a file of objects with no modules (his HUD and weapon files, ModelObjects); in a level
				// with modules the sections' placed objects are not moved.
				{
					static std::string collapsedFor;
					bool const collapseWanted = want && !HierarchyView_IsShown() && ModelObjects_Count() > 0;
					std::string const key = hierarchyMode.modelName + "|" + hierarchyMode.hierarchy;

					if (collapseWanted && collapsedFor != key)
					{
						std::vector<std::string> sectionNames;
						std::vector<host::LevelObject> objects;
						std::vector<std::vector<uint8_t>> ids;

						if (host::HierarchyEdit_SectionObjects(&hierarchyModelFile, hierarchyMode.hierarchy, &sectionNames) == host::HierarchyEditResult::Done && LevelObjects_Read(&objects))
						{
							for (host::LevelObject const &object : objects)
							{
								for (std::string const &name : sectionNames)
								{
									if (object.name && _stricmp(object.name, name.c_str()) == 0)
									{
										ids.push_back(std::vector<uint8_t>(object.id, object.id + 8));
										break;
									}
								}
							}
						}

						ModelObjects_Collapse(ids);
						collapsedFor = key;
					}
					else if (!collapseWanted && !collapsedFor.empty())
					{
						ModelObjects_Uncollapse();
						collapsedFor.clear();
					}
				}

				if (want)
				{
					// the file's objects: placed objects of the level (strategy blocks), and for a file with no modules (his HUD and weapon files) the blocks the editor made for them
					std::vector<const struct displayblock *> fileObjects;

					ModelObjects_Blocks(&fileObjects);
					LevelView_HideModules(nullptr, 0, true);
					LevelView_HideObjects(nullptr, 0, true);
					LevelView_HideBlocks(fileObjects.data(), fileObjects.size());
				}
				else if (levelHiddenForHierarchy)
				{
					LevelView_HideModules(nullptr, 0, false);
					LevelView_HideObjects(nullptr, 0, false);
					LevelView_HideBlocks(nullptr, 0);
					hiddenModulesStale = true;   // Module Linking's hidden set comes back on the next frame
				}

				levelHiddenForHierarchy = want;
			}

			// The bottom right quarter is the 3D view (inteng's layout): the world is drawn into it, so a click in it picks from its own pixels
			bool const split = placementSplit && !on;

			threeMainBox = (on || split) && threeBox.width >= 64 && threeBox.height >= 48
				? ui::Box{ threeBox.x + threeBox.width / 2, threeBox.y + threeBox.height / 2, threeBox.width / 2, threeBox.height / 2 } : ui::Box{ 0, 0, 0, 0 };
			{
				int32_t mainX = 0, mainY = 0, mainWidth = 0, mainHeight = 0;   // the level is drawn in the window's pixels (text_scale.h)
				host::TextScale_BoxToWindow(threeMainBox.x, threeMainBox.y, threeMainBox.width, threeMainBox.height, &mainX, &mainY, &mainWidth, &mainHeight);
				LevelView_MainBox(threeMainBox.width > 0, mainX, mainY, mainWidth, mainHeight);
			}

			// Toggle Split Screen: three more cameras round the current object (or the view), 5 m (5000 mm, the game's unit) back along z, x and y
			if (split && threeMainBox.width > 0)
			{
				int centre[3] = { camera.x, camera.y, camera.z };

				// OP-45 / OP-46 / OP-40: the place the views were put round (SplitCentreOnCurrent); they don't follow the camera
				if (splitCentreOn)
				{
					centre[0] = splitCentre[0];
					centre[1] = splitCentre[1];
					centre[2] = splitCentre[2];
				}

				int const halfW = threeBox.width / 2;
				int const halfH = threeBox.height / 2;
				LevelViewExtra views[3] =
				{
					{ { centre[0], centre[1], centre[2] - 5000, 0, 0 }, threeBox.x, threeBox.y, halfW, halfH },                   // along +z
					{ { centre[0] - 5000, centre[1], centre[2], 3072, 0 }, threeBox.x + halfW, threeBox.y, halfW, halfH },        // along +x: turn 3072 in the editor's camera (1024 looked along -x, away from the object; Drake 11-19)
					{ { centre[0], centre[1] - 5000, centre[2], 0, 1024 }, threeBox.x, threeBox.y + halfH, halfW, halfH },        // along +y: down, look +1024 (the editor's look is plus-down; 3072 looked up; Drake 11-19)
				};

				LevelView_SetExtraViews(views, 3);
			}
			else
			{
				LevelView_SetExtraViews(nullptr, 0);
			}
		}

		// -keys' shot (PlayTheKeyScript asked for it last frame): this frame is saved as shot-NN.png, unless the run's last picture or a harness
		// picture takes the frame; the output says which
		int const keyShot = keyShotAsked;
		char keyShotPath[MAX_PATH] = "";

		keyShotAsked = 0;

		bool const keyShotPathMade = keyShot && !lastFrame && !harnessPathsMade
			&& _snprintf_s(keyShotPath, sizeof(keyShotPath), _TRUNCATE, "%sshot-%02d.png", folder, keyShot) >= 0;
		char const *const askedPicture = lastFrame ? picture : (harnessPathsMade ? harnessPicturePath : (keyShotPathMade ? keyShotPath : nullptr));
		char const *const screenshotTo = !askedPicture && !screenshotPending.empty() ? screenshotPending.c_str() : nullptr;
		char const *const shotTo = !askedPicture && !screenshotTo && !shotPending.empty() ? shotPending.c_str() : nullptr;   // #78
		// -frames: this frame is the next of the run's film when the script's clock has reached its time and no other picture has the frame (the film's frame waits for the next one then)
		char videoPath[MAX_PATH] = "";
		if (videoEveryMs && videoCount >= kVideoMostFrames)
		{
			VideoStop("the most a run saves (" + std::to_string(kVideoMostFrames) + ")");
		}

		bool const videoNow = videoEveryMs && !videoStopped && keyScriptGiven && keyScriptEnd && !lastFrame && !askedPicture && !screenshotTo && !shotTo && videoCount < kVideoMostFrames &&
			keyFrameNow * 16 >= videoNextMs;
		bool videoPathMade = false;

		if (videoNow)
		{
			char framesFolder[MAX_PATH];

			char checkedFolder[MAX_PATH];

			if (_snprintf_s(framesFolder, sizeof(framesFolder), _TRUNCATE, "%sframes", folder) < 0)
			{
				VideoStop("the path of the frames folder is too long");
			}
			else if (!CreateDirectoryA(framesFolder, NULL) && GetLastError() != ERROR_ALREADY_EXISTS)
			{
				VideoStop("the folder frames beside the program could not be made");
			}
			else if (char const *const notUsable = SaveFolder_WhyNotUsable(framesFolder, checkedFolder, sizeof(checkedFolder)))
			{
				// the same rule as the shots folder's: a plain folder, never a link that would send every picture where it points
				VideoStop(std::string("the folder frames beside the program can't be used: ") + notUsable);
			}
			else
			{
				videoPathMade = _snprintf_s(videoPath, sizeof(videoPath), _TRUNCATE, "%s\\frame-%05ld.png", framesFolder, videoCount) >= 0;

				// pictures of an earlier run are not taken away: this run's frames.tsv is the list of its own, said once when the first one finds a picture already there
				if (videoPathMade && videoCount == 0 && GetFileAttributesA(videoPath) != INVALID_FILE_ATTRIBUTES)
				{
					printf("AVP_OpenInteng: frames: the folder frames already holds pictures of an earlier run: this run replaces frame-00000.png on, the later old ones stay; frames.tsv lists this run's\n");
					fflush(stdout);
				}
			}
		}

		if ((openAt.at || openAt.shot) && !openAt.applied && LevelObjects_OpenForEdit())
		{
			std::string openedAt;

			host::OpenAt_Apply(&openAt, &openedAt);   // -at / -shot: the camera and the selection, once the level is up (open_at.h)
			LogString(openedAt);
			Answer(openedAt);
		}
		if (!startGotoObject.empty())
		{
			OpenLevelFile *const here = LevelObjects_OpenForEdit();
			std::vector<host::LevelObject> everyObject;

			if (here && here->Level())
			{
				LevelObjects_Read(&everyObject);

				for (host::LevelObject const &one : everyObject)
				{
					model::ShapeModel model;
					std::string why;

					if (one.name && startGotoObject == one.name && host::ShapeEdit_Read(here->Level(), here, one.id, &model, nullptr, &why) == host::ShapeEditResult::Done)
					{
						for (size_t p = 0; p < model.polygons.size(); p++)
						{
							if (model::EngineTypeIsTextured(model.polygons[p].engineType))
							{
								TextureFound found = {};

								memcpy(found.id, one.id, 8);
								found.polygon = (int32_t)p;
								textureFound.assign(1, found);
								textureFoundAt = 0;
								TextureGoto(1);
								break;
							}
						}

						break;
					}
				}

				startGotoObject.clear();
			}
		}

		// -select: the object of that name selected, once the level is up (as -at's shot selects one, open_at.cpp), and said in the output
		if (!startSelect.empty() && LevelObjects_OpenForEdit())
		{
			std::vector<host::LevelObject> everyObject;
			bool selected = false;

			if (LevelObjects_Read(&everyObject))
			{
				for (host::LevelObject const &one : everyObject)
				{
					if (one.name && startSelect == one.name)
					{
						host::Selected picked = {};

						picked.kind = host::SelectedKind::Object;
						memcpy(picked.objectId, one.id, host::kSelectionIdBytes);
						selected = host::Selection_Set(picked);
						break;
					}
				}
			}

			printf("AVP_OpenInteng: -select: %s %s\n", startSelect.c_str(), selected ? "is selected" : "is not selected: no object of the level has that name");
			fflush(stdout);
			startSelect.clear();
		}

		// -keys (key_script.h): the script played a frame at a time from the first frame the level is up. The run is made long enough to end
		// two frames after the script, so its last shot is saved before the run's own last picture.
		if (keyScriptGiven && LevelObjects_OpenForEdit())
		{
			if (keyScriptEnd == 0)
			{
				long shots = 0;

				for (host::KeyStep const &step : keySteps)
				{
					shots += step.kind == host::KeyStepKind::Shot ? 1 : 0;
				}

				keyScriptEnd = frames + host::KeyScript_Frames(keySteps) + shots;
				keyPictureAsked = pictureAfter;
				pictureAfter = pictureAfter > keyScriptEnd + 2 ? pictureAfter : keyScriptEnd + 2;

				// the game's clock: every frame 16 ms from here (render_seam.h's -renderfixedtime), so what it times is the same on every system
				extern bool RenderSeam_FixedTime;

				RenderSeam_FixedTime = true;
				printf("AVP_OpenInteng: keys: %zu steps from frame %ld, each frame %.4f s for the camera; the run ends at frame %ld\n", keySteps.size(), frames,
					kKeyScriptFrameSeconds, pictureAfter);
				fflush(stdout);
			}

			keyFrameNow = frames;
			PlayTheKeyScript(frames, view.right - view.left, view.bottom - view.top);

			// a key from the keyboard while the script holds them is left out, and said, so a pair that differs says why
			unsigned int leftOutCode = 0;
			int const leftOut = EditorWindow_KeyboardLeftOut(&leftOutCode);

			if (leftOut > 0)
			{
				printf("AVP_OpenInteng: keys: frame %ld: %d key events from the keyboard left out (the script holds the keys), the last code %u\n", frames, leftOut, leftOutCode);
				fflush(stdout);
			}

			// an orbit takes the frames it needs, less than the most the run was made long enough for: the run ends two frames after the script
			long const runEnd = keyScriptDoneAt + 2 > keyPictureAsked ? keyScriptDoneAt + 2 : keyPictureAsked;

			if (keyScriptDoneAt && fpsOrbitSeconds > 0 && !fpsOrbitOver)
			{
				pictureAfter = frames + 3;   // -fpsorbit: the run goes on while the measure goes round (FpsOrbit_Frame), and ends after it
			}
			else if (keyScriptDoneAt && pictureAfter > runEnd)
			{
				pictureAfter = runEnd;
			}
		}

		if (textureAutoMinutes > 0 && onTextureMap && promptFor == kPromptNone && GetTickCount() - textureAutoLast > (DWORD)textureAutoMinutes * 60000u)
		{
			textureAutoLast = GetTickCount();

			if (textureAutoPrompt)
			{
				textureAsk = 14;
				memset(keyDown, 0, sizeof(keyDown));
				promptFor = kPromptTextureMap;
				promptText.clear();
			}
			else
			{
				SaveTheCopy();
			}
		}

		AnimPlayTick();

		// A strategy's Edit view (each kind's method +0x14) fills the WHOLE window black every pass in inteng (FUN_00418b80(&DAT_0091f6c0, 0), e.g. FUN_0052cbb0 0x52cbe7) and draws only its own lines:
		// the level is not drawn while it is up (reassess/strategy-data-kinds.md S-KC-1). THE OWNER'S BOX (11-17, NAMED): ours draws the view, its pages and E's pages in a black box centred in
		// the window (editor_panels.cpp StrategyViewBoxIn) and the level round it, as round Generator Settings. A pick or the Lift's collector draws the screen as usual (S-KC-5); the volume
		// editor (FUN_005277c0) draws the level with its red cube and the picked module red (S-VOL-1)
		// Object Placement's look (OP-3 / OP-44): the call does only what changed since the last frame (the look's start or end, a Lighting flip, a level opened again)
		PlacementLighting_Frame(barScreen < host::kIntengScreenCount ? host::kIntengScreens[barScreen].name : nullptr);
		char const *const savedTo = askedPicture ? askedPicture : (screenshotTo ? screenshotTo : (shotTo ? shotTo : (videoPathMade ? videoPath : nullptr)));
		FlyCamera const drawCamera = PlotPreviewView_Frame(camera, 0, 0, windowWidth, windowHeight);   // THE PLOT'S PREVIEW (plot_preview_view.h): its camera while the plot runs
		PlotPreviewState_Line();
		// the gizmo made again once this frame's camera is in, so it is drawn with the camera it was made from (gizmo_screen.h GizmoScreen_AfterEyes; the owner: it "flickers alot")
		LevelView_SetAfterEyes([](void *) { GizmoScreen_AfterEyes(); WaypointGizmo_AfterEyes(); WaterGizmo_AfterEyes(); WaterfallGizmo_AfterEyes(); host::ShapeMode_EditAfterEyes(); }, nullptr);   // the waypoint-box, water and piece gizmos after the object gizmo's: each, with nothing of its own, sends no lines (waypoint_gizmo.h, water_gizmo.h, shape_mode.h)
		KeepTheShownLocationsInPlay();   // an object the game's loader rolled onto another of its alternate locations is drawn where the level shows it (Alt Locations, above)
		SayTheViewsPlacedObjects();      // the harness's viewobjects field (ViewObjectsProbe=1): every placed object's block in the view, after the keeper above
		host::WaterLook_Frame(OnAWaterScreen(), layout.view.width, layout.view.height);   // the water's look given to AvPx (drawn on Object Placement, Track Editing and Strategy Data only,
			// shown or hidden, flat), a drag's ripple, and the game's ripples moved on (water_look.h)
		host::SkyClockWindow_Frame();   // the clock window's top line keeps the hour (sky_clock_window.h)
		host::StarProof_Frame(host::SkyMapScreen_Is(barScreen));   // Sky Map's main view, the orbits (or the level: star_proof_view.h)
		if (host::ShapeModeScreen_Is(barScreen))
		{
			static std::string playSaid;   // a copy: the status line never points into a temporary

			playSaid = host::ShapeMode_PlayFrame(frameSeconds);   // Play the break: the game's own break stepped a frame, in its room

			if (!playSaid.empty())
			{
				statusWords = playSaid.c_str();
			}

			std::string const playNotes = host::ShapeMode_PlayNotesForWindow();   // a Play on a track object that ended: what the game would also do, too long for the status line

			if (!playNotes.empty())
			{
				host::ShapeModeWindow_OpenPlayNotes(playNotes);
			}
		}

		host::ShapeMode_Frame(host::ShapeModeScreen_Is(barScreen));   // Shape Mode: the level hidden and the shape's triangles given, or the level shown again (shape_mode.h)

		if (char const *const clockSaid = host::StarProof_ClockNews())
		{
			statusWords = clockSaid;   // the clock played back to its very beginning, and stopped there (star_proof_view.h)
		}
		{
			// a ship as the home: no ground under it, so the view can look down (ground_proof_view.h); set when that changes, so a test scene's own switch stays
			static bool shipHomeSeen = false;
			bool const shipHome = host::SkyShips_HomeIsShip();

			if (shipHome != shipHomeSeen)
			{
				shipHomeSeen = shipHome;
				host::GroundInset_SetGround(!shipHome);
			}
		}
		LevelView_SkyBehind(EditingViewShowsSky());
		host::GroundInset_Frame(host::SkyMapScreen_Is(barScreen), windowWidth, windowHeight);   // Sky Map's ground inset, after the plot's preview set its own (ground_proof_view.h)
		bool const drawn = LevelView_Draw(drawCamera, savedTo, AddThePanels, &framePanels);

		if (videoPathMade && !drawn)
		{
			// the picture was not written (the disk is full, the folder can't be written in, or the picture was refused): the same picture would fail every frame to the run's end
			VideoStop("a picture could not be written (the folder, or the disk)");
		}

		if (videoPathMade && drawn)
		{
			char tsvPath[MAX_PATH];
			bool tsvWritten = false;
			std::string tsvWhy = "the path of frames.tsv is too long";

			if (_snprintf_s(tsvPath, sizeof(tsvPath), _TRUNCATE, "%sframes/frames.tsv", folder) >= 0)
			{
				// opened as the pictures' own writer opens: a link (frames.tsv named as another file, or a second name of one) is refused, never written through
				FILE *const tsv = PlainWrite_FOpen(tsvPath, videoCount == 0 ? "wb" : "ab", &tsvWhy);

				if (tsv)
				{
					std::string const words = StatusLineOneLine();
					int written = videoCount == 0 ? fprintf(tsv, "frame\tms (the script's clock, 16 ms a script frame)\tstatus line\n") : 0;

					written = written < 0 ? written : fprintf(tsv, "frame-%05ld.png\t%ld\t%s\n", videoCount, keyFrameNow * 16, words.c_str());

					bool const closed = fclose(tsv) == 0;

					tsvWritten = written >= 0 && closed;
					tsvWhy = "a line of it could not be written";
				}
			}

			videoCount++;
			videoNextMs = host::Film_DueAtMs(videoCount, videoEveryMs);   // the grid is the clock's, not the last frame's: a frame that came late does not push the next

			if (!tsvWritten)
			{
				VideoStop("frames.tsv could not be written: " + tsvWhy);
			}
		}

		if (keyShot)
		{
			printf("AVP_OpenInteng: keys: shot-%02d.png %s at frame %ld; status: %s\n", keyShot, keyShotPathMade && drawn ? "saved" : "NOT SAVED (the run's last picture or a harness picture had the frame, or it wasn't drawn)", frames, StatusLineOneLine().c_str());

			// the window of ours the shot shows, on a line of its own so the shot's line stays as its readers know it (a tour checks "expect window" by it)
			std::string const window = host::Dialogs_OpenName();

			printf("AVP_OpenInteng: keys: shot-%02d.png: window %s\n", keyShot, window.empty() ? "none" : ("\"" + window + "\"").c_str());
			fflush(stdout);
		}
		GizmoScreen_AfterDraw();   // how far its arrow is off its length on the screen, with the camera the frame was drawn from (gizmolag)
		StateLine_Add("plotmessage", AutoPlotCommand_MessageShown().empty() ? std::string("off") : AutoPlotCommand_MessageShown());   // the auto-plot's start message this frame drew
		StateLine_Add("plotmessagebox", AutoPlotCommand_MessageBox().empty() ? std::string("off") : AutoPlotCommand_MessageBox());   // and its black box
		StateLine_Add("shapemode", host::ShapeMode_StateWords());   // Shape Mode: off, or the shape's polygons, triangles, pieces and what is shown (shape_mode.h)
		StateLine_Add("allstockmaps", host::AllStockMaps_StateWords());   // All stock maps: busy or idle, level N of M, file, stage, the last verdict, the worst frame while plotting (all_stock_maps.h)
		StateLine_Add("plotbudget", std::to_string((unsigned long long)AutoPlotCommand_ModuleBudget()));   // THE PLOT'S BUDGET a run uses: the cells an AI module's searches may look at (autoplot_command.h)
		StateLine_Add("shapes", host::ShapesStartScreen_StateWords());   // shapes part 3: off, asking, not now, searching N of M, done and its words (shapes_start_screen.h)
		ShapePickerScreen_StateFields();   // the placement picker: picker, pickerboxes, pickertiles, pickernotes (shape_picker_screen.h)
		PlotPreviewView_Drawn();   // IN STEP WITH THE PLOT (plot_preview_view.h): the copy this frame showed is drawn, the plot's worker may go on

		if (shotTo)
		{
			ShotFinish(drawn, camera, true, windowWidth, windowHeight);
		}

		if (screenshotTo)
		{
			screenshotWords = (drawn ? "Screenshot saved: " : "Screenshot NOT saved: ") + screenshotPending;
			statusWords = screenshotWords.c_str();
			screenshotPending.clear();
		}

		pictureSaved = drawn && lastFrame;
		drawnView = layout.view;
		proofViewWidth = drawnView.width;
		proofViewHeight = drawnView.height;
		drawnWindowWidth = windowWidth;
		drawnWindowHeight = windowHeight;

		if (onTextureMap) TextureSelectionUndo_BeginStep();   // FUN_00543fa0 0x543fa5: every frame of Texture Map starts a selection step (texture_shared.h)

		// A click waiting from before this frame picks from it now, while the game's camera and its list of what's on screen are this
		// frame's (pick_game.h). The place was in the view's pixels then; a view resized since only moves the line a little, and
		// PickGame_AtClick refuses a place outside it. (Added 2026-11-14 by Melanikus (Frost).)
		if (textureArrowAsked)
		{
			int const asked = textureArrowAsked;

			textureArrowAsked = 0;

			if (onTextureMap)
			{
				TextureArrowSelect(asked - 1, (asked == 1 || asked == 4) ? textureArrowVertical : textureArrowHorizontal, view.right - view.left, view.bottom - view.top);
			}
		}

		if (textureRectAsked)
		{
			textureRectAsked = false;

			if (onTextureMap && (textureSelectMode == 2 || textureSelectMode == 3) && (textureRectX1 != textureRectX0 || textureRectY1 != textureRectY0))
			{
				TextureSelectRect(textureRectX0, textureRectY0, textureRectX1, textureRectY1, view.right - view.left, view.bottom - view.top, textureSelectMode == 3, textureRectShift);
			}
		}

		// the live Snap To Vertex: the snap under the pointer, every frame (FUN_004d9af0 0x4da855-0x4da8ce)
		SnapLiveFrame(threeMainBox.width > 0 ? threeMainBox.x : 0, threeMainBox.width > 0 ? threeMainBox.y : 0, threeMainBox.width > 0 ? threeMainBox.width : view.right - view.left,
			threeMainBox.width > 0 ? threeMainBox.height : view.bottom - view.top);   // (the split screen's 3D view is its bottom right quarter)

		{
			std::string cornerWords;

			OrbitCommand_Frame(view.right - view.left, view.bottom - view.top, &cornerWords);   // the harness's camera-corner trial (orbit_command.h)

			if (!cornerWords.empty())
			{
				LogString(cornerWords);
				Answer(cornerWords);
			}
		}

		// Acoustic Mode: the module under the pointer, every frame (FUN_004f57b0 0x4f5bd6), for its lines
		if (OnAcousticScreen())
		{
			AcousticPointerFrame(view.right - view.left, view.bottom - view.top);
		}
		if (OnWaypointScreen()) WaypointNames_Frame(view.right - view.left, view.bottom - view.top);   // the AI module whose box is under the mouse (Vasquez 11-20)

		if (onTextureMap && textureFlagList && textureHoverSet)
		{
			textureHoverSet = false;
			TextureFlagListMake(PickGame_AtClick(textureHoverX, textureHoverY, view.right - view.left, view.bottom - view.top));
		}

		if (pickAsked)
		{
			pickAsked = false;
			host::PickReport const picked = pickInBox ? PickGame_AtClick(pickX, pickY, threeMainBox.width, threeMainBox.height)
				: PickGame_AtClick(pickX, pickY, view.right - view.left, view.bottom - view.top);

			// A command waiting for its click (P4) takes this one, and the click then doesn't change the selection
			// the live Snap To Vertex: the left press keeps the pose shown, and picks nothing else (FUN_004d9af0 0x4da8d6: DAT_008f4f10 = 0; FUN_004d6520 skipped)
			// Scroll Lock's pick first (CAM-8: WinMain's modal FUN_004720c0): the place of what it hit becomes the rotation centre; a press that hit nothing waits on
			if (rotationPickWaiting)
			{
				RotationPickAnswer(picked);
			}
			else if (snapLive)
			{
				SnapLiveEnd(true);
			}
			else if (host::ClickMode_Waiting())
			{
				host::ClickAnswer const answer = host::ClickMode_Click(picked);

				if (answer.done && answer.command == kClickMoveRelPoly)
				{
					MoveRelPolyClicked(answer.report);
				}
				else if (answer.done && answer.command == kClickSnapVertex)
				{
					SnapToVertexClicked(answer.report);
				}
				else if (answer.done && answer.command == kClickParentGenerator)
				{
					ParentClicked(answer.report);
				}
				else if (answer.done && answer.command == kClickRecentrePoly)
				{
					RecentrePolygonClicked(answer.report);
				}
				else
				{
					statusWords = answer.done ? "Picked what the command waited for (no item reads it yet)" : host::ClickMode_Words();
				}
			}
			else if (strategyPick != 0)
			{
				// Strategy mode's T (change target) and V (edit volume): the click is the pick, and the selection stays as it is
				StrategyPickClicked(picked);
			}
			else if (volume.on)
			{
				VolumeClick(picked, pickShift, pickX, pickY, pickInBox ? threeMainBox.width : view.right - view.left, pickInBox ? threeMainBox.height : view.bottom - view.top);
			}
			else if (onHierarchy && HierarchyView_IsShown())
			{
				hierarchyPickViewW = pickInBox ? threeMainBox.width : view.right - view.left;
				hierarchyPickViewH = pickInBox ? threeMainBox.height : view.bottom - view.top;
				HierarchyClicked(picked);
			}
			else if (stabilityActive && OnStrategyScreen())
			{
				StabilityClick(pickX, pickY, pickInBox ? threeMainBox.width : view.right - view.left, pickInBox ? threeMainBox.height : view.bottom - view.top);
			}
			else if (copyCollecting && OnStrategyScreen())
			{
				CopyCollectClick(picked, pickShift, pickCtrl, pickX, pickY, pickInBox ? threeMainBox.width : view.right - view.left, pickInBox ? threeMainBox.height : view.bottom - view.top);
			}
			else if (strategyEditFan && OnStrategyScreen() && !strategyPickField.empty())
			{
				StrategyViewPickClicked(picked, pickX, pickY, pickInBox ? threeMainBox.width : view.right - view.left, pickInBox ? threeMainBox.height : view.bottom - view.top);
			}
			else if (strategyEditFan && OnStrategyScreen())
			{
				// from the box's top left (x too: the Track, Hierarchy and Multi pages read x bands, strategy_views.h). A left click outside the box does nothing: inteng's page was the whole screen,
				// so it had no outside (NAMED, with the box); the right button ends the view anywhere, as before
				if (strategyViewBox[2] <= 0 || (pickX >= strategyViewBox[0] && pickX < strategyViewBox[0] + strategyViewBox[2] && pickY >= strategyViewBox[1] && pickY < strategyViewBox[1] + strategyViewBox[3]))
				{
					StrategyViewClickAt(pickX - strategyViewLeft, pickY - strategyViewTop);
				}
			}
			else if (host::SkyMapScreen_Is(barScreen))
			{
				std::string bodyWords;
				int32_t const pickViewWidth = pickInBox ? threeMainBox.width : view.right - view.left, pickViewHeight = pickInBox ? threeMainBox.height : view.bottom - view.top;

				// a click in the ground inset's box is the inset's, over either main view: it selects the body under it there
				// (ground_proof_view.h GroundInset_Click); on the orbits a single click turns the ground view to the body under it and a double click selects
				// it (star_proof_view.h StarProof_ClickBody, changed 2026-12-14)
				if (host::GroundInset_Holds(pickX, pickY))
				{
					bodyWords = host::GroundInset_Click(pickX, pickY, pickViewWidth, pickViewHeight);
					statusWords = bodyWords.c_str();   // a copy (status_words.h)
				}
				else if (host::StarProof_ClickBody(pickX, pickY, pickViewWidth, pickViewHeight, skyPressTwice, &bodyWords))
				{
					statusWords = bodyWords.c_str();   // a copy (status_words.h)
				}
			}
			else if (OnStrategyScreen() && !pickWithS)
			{
				StrategyListClick(picked, pickShift, pickX, pickY, pickInBox ? threeMainBox.width : view.right - view.left, pickInBox ? threeMainBox.height : view.bottom - view.top);
			}
			else if (pickWithS)
			{
				// Strategy mode's S + click (FUN_00525700 0x525db2): every module that is mostly the clicked polygon's texture joins the selection
				StrategySelectByTexture(picked);
			}
			else if (onTextureMap)
			{
				texturePickViewW = pickInBox ? threeMainBox.width : view.right - view.left;
				texturePickViewH = pickInBox ? threeMainBox.height : view.bottom - view.top;
				TextureMapClicked(picked, pickShift);
			}
			else if (PickAnEntryMarker(pickX, pickY, pickInBox ? threeMainBox.width : view.right - view.left, pickInBox ? threeMainBox.height : view.bottom - view.top))
			{
				// Waypoint mode, AI modules: the click took an entry point marker (statusWords says which)
			}
			else if (!pickShift && !pickCtrl && WaypointAllClick(picked, pickX, pickY, pickInBox ? threeMainBox.width : view.right - view.left, pickInBox ? threeMainBox.height : view.bottom - view.top)) {}   // THE WAYPOINT DISPLAY (Vasquez 11-19): mode 0, a box of any network opens its AI module in mode 1
			else if (OnWaypointScreen() && (waypointMode.Mode() == 1 || waypointMode.Mode() == 2))
			{
				// Waypoint mode's waypoints: the box nearest the click on the screen (FUN_00584ee0 0x58542d), not the current one or the base; Edit Extents' press in the 3D quarter the same
				// (FUN_00585750 0x585cff)
				WaypointMouseClick(picked, pickX, pickY, pickInBox ? threeMainBox.width : view.right - view.left, pickInBox ? threeMainBox.height : view.bottom - view.top, pickShift, pickCtrl);   // ours by mouse in mode 1 (alien list), else inteng's WaypointBoxClick
			}
			else if (OnALightScreen() && clickPicksLights)
			{
				// Light Sourcing's Select: Light: a placed light under the pointer, else the light whose centre is nearest it on the screen (FUN_004ab2c0, TB-L3)
				PickTheLight(picked, pickX, pickY, view.right - view.left, view.bottom - view.top);
			}
			else if (OnALightScreen())
			{
				// Light Sourcing's Select: Object: the object whose centre is nearest the pointer on the screen (FUN_004ab200, TB-L4)
				PickTheLightScreenObject(pickX, pickY, view.right - view.left, view.bottom - view.top);
			}
			else
			{
				// Module Linking's Select With Centres (0xcd) on: the click takes the module whose centre is nearest the pointer on the screen (FUN_004c3760)
				// Select by polygons OFF (Construction's Options, 0x1f4, FUN_004449f0; Adjacent Modules' 0xca, FUN_00405690): the click takes the object whose centre is nearest the pointer (named: placed objects are
				// not candidates here, as in Module Linking's)
				bool const byCentres = (selectWithCentres && OnModuleLinkingScreen()) || (!editorOptions.selectByPolygons && !OnALightScreen() && !onTextureMap && !onHierarchy);

				// Object Placement's own click (FUN_004d6520): among the PLACED objects only (modules are not selected there); by polygons the object whose block is under the pointer, else the nearest centre
				bool const onPlacement = barScreen < host::kIntengScreenCount && strcmp(host::kIntengScreens[barScreen].name, "Object Placement") == 0;
				host::PickReport used = picked;

				if (onPlacement)
				{
					// OP-120: one current object, the nearest projected centre among the placed and the special objects, Shift not read (PlacementClickPick)
					// unless it is a double click's second press and the water is the nearest thing on its line: then that water surface is selected instead
					// (water_gizmo.h WaterGizmo_DoubleClickTakesWater; added 2026-12-05 for the AvP port)
					int32_t const placementW = pickInBox ? threeMainBox.width : view.right - view.left;
					int32_t const placementH = pickInBox ? threeMainBox.height : view.bottom - view.top;
					PlacementPick const placementPick = PlacementClickPick(pickX, pickY, placementW, placementH);

					if (setParentPicking)
					{
						// SET PARENT (AvPx)'s Pick: the object clicked near is the parent, and nothing is selected; the link is made when the
						// window reads kSetParentPicked, after this frame (the write puts the level together again)
						setParentPicking = false;

						if (placementPick.what == 1 && placementPick.pixels >= 0.0 && placementPick.pixels <= kSetParentNear)
						{
							memcpy(setParentPickedId, placementPick.report.objectId, sizeof(setParentPickedId));
							EditorWindow_Post(hWndMain, kSetParentPicked, 0, 0);
						}
						else
						{
							statusWords = "Set Parent (AvPx): no placed object there; nothing changed";
						}
					}
					else if (!WaterGizmo_DoubleClickTakesWater(pickX, pickY, placementW, placementH, picked.hasHit, picked.hitPoint, placementPick.what != 0, placementPick.centre,
						placementPick.pixels))
					{
						PlacementClickUse(placementPick);
					}
				}
				else
				{
					if (byCentres)
					{
						used = PickTheNearestCentre(pickX, pickY, pickInBox ? threeMainBox.width : view.right - view.left, pickInBox ? threeMainBox.height : view.bottom - view.top);
					}

					if (OnAcousticScreen())
					{
						AcousticClick(picked, pickShift);   // AC-2: FUN_00559720, the block under the pointer, whatever the Options say
					}
					else if (OnModuleLinkingScreen())
					{
						LinkClick(used, pickShift, pickDelete);   // row ML-M-61
					}
					else
					{
						// With Module Overlaps on, the hub's click selects ONE whatever the Shift (FUN_00444750: DAT_0063126c lets go of the selection first, 0x444760) and shows that
						// module's overlaps only (TB-C11)
						bool const overlapsClick = barScreen == host::kIntengHub && moduleOverlapsOn;

						statusWords = pickShift && !overlapsClick ? host::Selection_UsePickToggling(used) : host::Selection_UsePick(used);

						if (overlapsClick)
						{
							// the picked one's object: a module the line met is held by its game module number, an object by its ID
							uint8_t pickedId[8];
							OpenLevelFile *const overlapsOpen = LevelObjects_OpenForEdit();
							bool const havePicked = (used.found == host::PickFound::Module && overlapsOpen && ModuleObject(overlapsOpen, used.moduleIndex, pickedId)) ||
								(used.found == host::PickFound::Object && (memcpy(pickedId, used.objectId, 8), true));

							if (havePicked)
							{
								ModuleOverlapsPicked(pickedId);
							}
						}

						// Waypoint's AI modules mode: inteng's click (FUN_00583d00 0x58402a): the pick and its colours (Shift is ours, for Entry points > Delete's two modules)
						if (!pickShift && OnWaypointModules())
						{
							OpenLevelFile *const open = LevelObjects_OpenForEdit();

							pickCtrl ? (void)waypointMode.SelectToggle(open, WaypointPickedObject(open)) : waypointMode.Click(open, WaypointPickedObject(open));   // Ctrl: ours, the multi-module set (waypoint_mode.h)
						}
					}
				}
			}
		}

		// The harness's answers, once the level and the panels are both shown (see THE HARNESS'S QUESTIONS)
		// The panels are in the game's own frame, so they are in its picture: the files the harness and a run's report call the panels'
		// picture are copies of that one (L-1: there is one picture, and the panels are not drawn anywhere else)
		bool panelsSavedNow = false;

		if (drawn && lastFrame)
		{
			panelsSavedNow = CopyFileA(picture, panelsPicture, FALSE) != 0;
		}
		else if (drawn && harnessPathsMade)
		{
			panelsSavedNow = CopyFileA(harnessPicturePath, harnessPanelsPath, FALSE) != 0;
		}

		if (lastFrame)
		{
			firstPanelsSaved = panelsSavedNow;
		}

		// THE PICTURE HELD (Drake 2026-11-23, Bishop 2's card): a frame that couldn't save the harness's picture (drawn false) keeps the ask for the next frame, so the
		// picture is taken on the first frame that can save it and nothing is said meanwhile. MEASURED: acceptance-all-stock-maps-refusals' picture 104, asked just after
		// the Ok while All stock maps closes one level and opens the next, lands now and then on the frame between them, when NO LEVEL IS OPEN (the level view's log:
		// "picture not saved: no level is open this frame"; no save step failed in any run): "NOT SAVED" in 2 of 8 runs on 980697e2, 8 of 8 on c76c9cca (the race's
		// odds follow each build's frame timing). Held, it was saved on the next frame each time (3 of 8 runs met that frame). Held at most kHarnessPictureMostHeldMs;
		// then answered as before, NOT SAVED
		ULONGLONG const pictureNow = GetTickCount64();
		bool const pictureHeld = harnessPicture && harnessPathsMade && !drawn && harnessPictureAsked == 0 &&
			(harnessPictureHeldSince == 0 || pictureNow - harnessPictureHeldSince < kHarnessPictureMostHeldMs);

		if (pictureHeld)
		{
			harnessPictureAsked = harnessPicture;
			harnessPictureHeldSince = harnessPictureHeldSince == 0 ? pictureNow : harnessPictureHeldSince;
			LogString("harness: picture " + std::to_string((long long)harnessPicture) + " held for the next frame (this one couldn't save it)");
		}
		else if (harnessPicture)
		{
			harnessPictureHeldSince = 0;
			ScreenPictureReport harnessScreen = { false, false, 0.0, 0.0 };
			ScreenCheckPatch const harnessPatch = ScreenCheck_Patch();   // a panel drawn on this frame, or none (above)

			bool const harnessHidden = !EditorWindow_IsShown(editorWindow);

			if (harnessPathsMade && !harnessHidden)
			{
				EditorWindow_Wait(100);
				ScreenPicture_Save(editorWindow, harnessScreenPath, layout.view, harnessPatch.box, harnessPatch.colour, &harnessScreen);
			}

			printf("AVP_OpenInteng: picture %d %s; the screen %d %s\n", harnessPicture, harnessPathsMade && drawn ? "saved" : "NOT SAVED",
				harnessPicture, harnessHidden ? "not taken, the window is hidden" : !harnessScreen.saved ? "NOT SAVED"
				: !harnessPatch.where ? "not checked, no panel is drawn on this frame" : (harnessScreen.panelsSeen ? "ok" : "NOT THE EDITOR'S WINDOW"));
			printf("AVP_OpenInteng: panels %d %s\n", harnessPicture, harnessPathsMade && panelsSavedNow ? "saved" : "NOT SAVED");
			printf("AVP_OpenInteng: selection: in play %s, green items drawn %d\n", LevelView_SelectedIsInPlay() ? "yes" : "no", LevelView_SelectedItemsDrawn());
			fflush(stdout);
		}

		if (harnessStateAsked)
		{
			// The view mode in -viewmode's own words, the whole of it: the draw mode, then "+unlit" with the Gouraud switch off and
			// "+headlight" with the headlight on, so a mix is never named by only one of its parts. At most 30 letters, inside the 31 the
			// harness reads (drive_editor.cpp). (Modified 2026-11-14 by Melanikus (Frost): inteng's own modes, view-state-table.md.)
			auto const now = ViewToggles_Now();
			const char *const drawWord = now.drawMode == host::DrawMode::Polyline ? "polyline" : now.drawMode == host::DrawMode::FilledPolyline
				? "filledpolyline" : now.drawMode == host::DrawMode::WireTextured ? "wire-textured" : "polygon";
			char modeWord[32];
			_snprintf_s(modeWord, sizeof(modeWord), _TRUNCATE, "%s%s%s", drawWord, now.gouraud == host::Gouraud::Off ? "+unlit" : "",
				now.headlight ? "+headlight" : "");
			char openMenu[16] = "none";
			char litItem[16] = "none";

			harnessStateAsked = false;

			if (menuBar.IsOpen())
			{
				_snprintf_s(openMenu, sizeof(openMenu), _TRUNCATE, "%d", menuBar.OpenMenu());
			}

			if (menuBar.IsOpen() && menuBar.LitItem() >= 0)
			{
				_snprintf_s(litItem, sizeof(litItem), _TRUNCATE, "%d", menuBar.LitItem());
			}

			printf("AVP_OpenInteng: state: menu %s item %s, camera %d %d %d %d %d, view mode %s, view %dx%d at %d,%d, window %dx%d, panels %ux%u\n",
				openMenu, litItem, camera.x, camera.y, camera.z, camera.turn, camera.look, modeWord, layout.view.width, layout.view.height,
				layout.view.x, layout.view.y, windowWidth, windowHeight, 0u, 0u);
			fflush(stdout);
		}

		if (harnessScenarioAsked)
		{
			// OP-26c: whether the current placed object is in the game's view (has its display block), for the harness: "yes" / "no", empty when no placed object is current
			host::ModuleLinkAvp_StateLine();
			StateLine_Add("inplay", host::Selection_Get().kind == host::SelectedKind::Object ? (LevelView_SelectedIsInPlay() ? "yes" : "no") : "");
			StateLine_Add("gravity", std::string("toggle ") + (placementGravity ? "1 " : "0 ") + LevelView_GravityWords());   // Object Placement's Gravity: the toggle, and whether the game's engine runs it
			StateLine_Add("chooserpreview", ShapePreview_StateWords());   // the Shape Chooser's preview block: none, ok, or stale (hierarchy_view.h)
			StateLine_Add("zoom", "stage " + std::to_string(zoomStage) + " scale " + std::to_string((long long)(zoomScale * 1000.0f + 0.5f)));   // Insert's zoom: stage 0 none, 1 the centre, 2 the rectangle; its scale x 1000 (Home's: 1000)
			GizmoScreen_StateLine();   // gizmo, gizmospace, gizmolast, gizmopoints
			host::MovableLive_StateLine();   // currenticon: where the current thing was drawn (movable_live.h)
			WaypointGizmo_StateLine();   // boxgizmo, boxgizmopoints, boxgizmolast, waypointbox
			WaterGizmo_StateLine();   // water, watercurrent, watergizmo, waterlast, waterpoints (water_gizmo.h)
			WaterPictureGrid_StateLine();   // waterpictures, waterpicturecells (water_picture_grid.h)
			WaterfallGizmo_StateLine();   // waterfall, waterfallcurrent, waterfallgizmo, waterfalllast, waterfalldrawn, waterfallpoints (waterfall_gizmo.h)
			host::GroundInset_StateLine();   // groundinset
			host::StarProof_StateLine(view.right - view.left, view.bottom - view.top);   // starproof, starmarks
			host::GroundInset_MarksStateLine(view.right - view.left, view.bottom - view.top);   // insetmarks
			StateLine_Add("sunlabel", (SunLight_Label() && *SunLight_Label()) ? "on" : "off");   // the game's sun caption: "on" is drawn over the editor's window
			StateLine_Add("sunlabeldrawn", std::to_string((long long)R_SunLabelFramesDrawn()));   // the frames the game DREW the caption in since the start: 0 always
			host::SkyShips_StateLine();   // skyships (sky_ships.h)
			StateLine_Add("skyclouds", SkyClouds_From());   // which picture the sky's clouds are (avpx d3d_hud.h THE SKY'S CLOUDS): ours by its fixed name
			// a proof probe (added 2026-12-14): each ship in the sky, where, and its pixels shown (avpx sun_light.h). Not named skyships: that is
			// the level's ship records' own field (SkyShips_StateLine, above), and a second field of the same name hid it
			StateLine_Add("skyshipseen", SunLight_SkyShipsWords());
			StateLine_Add("starlook", SunLight_StarLookWords());   // a proof probe (added 2026-12-14): the lattice numbers the sun pass was last given for the star (avpx sun_light.h)
			StateLine_Add("starsout", SunLight_StarsOutWords());   // a proof probe (added 2026-12-14): the numbers the stars' rule reads (avpx sun_light.h)
			StateLine_Add("pulsarsun", SunLight_PulsarSunWords());   // a proof probe (added 2026-12-14): a lone pulsar as the sun, its lean and flash (avpx sun_light.h)
			StateLine_Add("skyseen", SunLight_SeenWords());   // a proof probe (added 2026-12-14): each body of the last frame's sky: its bearing and height, where in the view, drawn or not
			StateLine_Add("skypulsars", SunLight_PulsarsWords());   // a proof probe (added 2026-12-14): every pulsar the sky draws, main or other, and its own turn (avpx sun_light.h)
			StateLine_Add("cloudlight", SunLight_CloudLightWords());   // a proof probe (added 2026-12-14): the light the clouds were given, the sky's or a black hole's gas (avpx sun_light.h)
			StateLine_Add("backdrop", LevelView_BackdropWays());   // a proof (2026-12-14): what the main view's and the inset's backdrops last did
			StateLine_Add("levelstars", LevelView_LevelHasStars() ? "1" : "0");   // the game's LevelHasStars: 1 the sky draws the starfield, 0 the clouds (level_view.h)
			host::WaterLook_StateLine();   // waterlook, watertiles, waterripples, waterrippled (water_look.h)
			StateLine_Add("levelimages", std::to_string(OpenLevelFile::ImagesMade()));   // level images made this run (level_file.h)
			host::AutoPlotGrid_ProbeStateLine();   // autoplotgrid, autoplotways (only with AutoPlotProbe=1)
			StateLine_Add("shaders", "built-in " + std::to_string(host::ShaderText_Served()) + " missing " + std::to_string(host::ShaderText_Missing()));   // shader_text.h: the renderer's asks, served from the editor's own set and not
			{
				host::ProcessCounters counters;   // process_counters.h: what this process holds, for the leak and handle runs

				StateLine_Add("process", host::ProcessCounters_Read(&counters) ? host::ProcessCounters_Words(counters) : std::string("unreadable"));
			}
			StateLine_Add("levelmemory", LevelView_MemoryWords());   // level_view.h: what the open level took of its 40 blocks of memory (Frost 2026-11-21)
			StateLine_Add("tracksounds", host::TrackPlay_HeldSoundsWords());   // track_play_game.h: the sounds the track player keeps, and whether the game freed them with the level (the reload audit, Frost 2026-11-24)
			std::string surfaceCopy = GizmoScreen_LiveCopyWords();

			if (snapLive && snapForSurface && snapSpecial)
			{
				// a player start has no live copy: the same words of the slide's pose in the world's units, "drawn 1" when this frame drew its icon there (to a unit; movable_live.h)
				double const scale = local_scale > 0.0 ? local_scale : 1.0;
				double drawnAt[3];
				bool drawnThere = host::MovableLive_DrawnAt(drawnAt);

				surfaceCopy.clear();

				for (int i = 0; i < 3; i++)
				{
					double const world = (double)snapNowPlace[i] * scale;

					drawnThere = drawnThere && fabs(drawnAt[i] - world) <= 1.0;
					surfaceCopy += std::to_string((long long)floor(world + 0.5)) + " ";
				}

				surfaceCopy += drawnThere ? "drawn 1" : "drawn 0";
			}

			StateLine_Add("surfaceflip", !(snapLive && snapForSurface) ? std::string() : std::to_string(surfaceFlip) + " " + host::SurfaceFlip_Words(surfaceFlip) + (surfaceAlignUp ? " up" : " closest"));   // F: the flip's index, its words and the align (CLOSEST once F is pressed)
			StateLine_Add("surfacelive", !(snapLive && snapForSurface) ? std::string() : (surfaceCopy.empty() ? std::string("on") : surfaceCopy));   // P3: while the object follows the surface (SurfaceLiveStart), its live copy: "x y z drawn 0|1" (as gizmolive)
			StateLine_Add("pickerattach", attachedNew && snapLive ? attachedName + " following" : std::string("off"));   // the picker's new object following the mouse (PlacementAttachStart)
			StateLine_Add("levelchanged", LevelChangedSinceSave() ? "1" : "0");   // the level changed since its last save: the very mark Exit's save reads (LevelChangedSinceSave)
			StateLine_Add("surfacelast", surfaceLast);   // P3: what placement mode's last cast met (SurfaceLiveFrame)
			StateLine_Add("fontpx", std::to_string((long long)host::TextScale_ToWindow(PanelPass_HasMenuFont() ? PanelPass_MenuFontHeight() : kPanelPassLineHeight)));   // the text's height in the window's pixels (text_scale.h)

			std::string titles1, titles2;

			// the titles of the two LOGICAL rows (inteng's row 1 with the editor's own menus, and its row 2), whatever physical rows they wrap into at this width
			for (size_t m = 0; m < barRows.logical[0].menuCount; m++)
			{
				titles1 += (m ? "|" : "") + std::string(barRows.logical[0].menus[m].title);
			}

			for (size_t m = 0; m < barRows.logical[1].menuCount; m++)
			{
				titles2 += (m ? "|" : "") + std::string(barRows.logical[1].menus[m].title);
			}

			harnessScenarioAsked = false;

			host::Selected const nowSelected = host::Selection_Get();
			std::string selectedWords = nowSelected.kind == host::SelectedKind::Module ? "module " + std::to_string(nowSelected.moduleIndex)
				: nowSelected.kind == host::SelectedKind::Object ? "object" : nowSelected.kind == host::SelectedKind::Light ? "light " + std::to_string(nowSelected.lightIndex) : "nothing";

			// The selected object AS THE GAME'S VIEW DRAWS IT: the middle of its block's box in the world, "x <x> y <y> z <z>" in millimetres, "" when no object is selected or it is not in play.
			// The view gap's acceptance reads it: the picture is of the editor's working bytes, not of the opened file (ShowTheWorkingBytes)
			std::string selectedAt;

			if (nowSelected.kind == host::SelectedKind::Object)
			{
				int32_t boxMins[3], boxMaxs[3];

				if (LevelView_ObjectBox(nowSelected.objectId, boxMins, boxMaxs))
				{
					// its box's middle, then its size (width x, height y, depth z: a same-size edit such as a Rescale shows in the size)
					selectedAt = "x " + std::to_string(((int64_t)boxMins[0] + boxMaxs[0]) / 2) + " y " + std::to_string(((int64_t)boxMins[1] + boxMaxs[1]) / 2) + " z " +
						std::to_string(((int64_t)boxMins[2] + boxMaxs[2]) / 2) + " width " + std::to_string((int64_t)boxMaxs[0] - boxMins[0]) + " height " +
						std::to_string((int64_t)boxMaxs[1] - boxMins[1]) + " depth " + std::to_string((int64_t)boxMaxs[2] - boxMins[2]);
				}
			}

			// The Hierarchy view's model: the box of its drawn points on the view's pixels ("x0 y0 x1 y1 viewWidth viewHeight"), "behind" when a point is behind the camera, "" when no model is shown. The scenario
			// verb expect-model-inside reads it: the framing of the model is proven by the numbers, not only by a picture.
			std::string modelBox;

			if (onHierarchy && HierarchyView_IsShown())
			{
				host::PickCamera boxCamera;
				std::vector<int32_t> boxPoints;

				if (PickGame_Camera(layout.view.width, layout.view.height, &boxCamera) && HierarchyView_WorldPoints(&boxPoints))
				{
					double x0 = 1e18, y0 = 1e18, x1 = -1e18, y1 = -1e18;
					bool behind = false;

					for (size_t i = 0; i + 2 < boxPoints.size(); i += 3)
					{
						int32_t const world[3] = { boxPoints[i], boxPoints[i + 1], boxPoints[i + 2] };
						double px = 0, py = 0, ahead = 0;

						if (!host::PickRay_Project(boxCamera, world, &px, &py, &ahead))
						{
							behind = true;
							continue;
						}

						x0 = px < x0 ? px : x0;
						y0 = py < y0 ? py : y0;
						x1 = px > x1 ? px : x1;
						y1 = py > y1 ? py : y1;
					}

					char box[160];

					int32_t wx0 = 0, wy0 = 0, wx1 = 0, wy1 = 0;   // the one rule (Tao 1): each side held to the world's range before it is whole (none drawn: 1e18 held too)
					bool const whole = host::PickRay_Whole(x0, &wx0) && host::PickRay_Whole(y0, &wy0) && host::PickRay_Whole(x1, &wx1) && host::PickRay_Whole(y1, &wy1);

					_snprintf_s(box, sizeof(box), _TRUNCATE, "%d %d %d %d %d %d", (int)wx0, (int)wy0, (int)wx1, (int)wy1, (int)layout.view.width, (int)layout.view.height);
					modelBox = behind || !whole ? "behind" : box;
				}
			}

			std::string dialogTitle, dialogRows, dialogRow1;

			// THE RIGHT-CLICK POP-UP CONTRACT of the acceptance harness (FUN_004b7c50 right press -> FUN_004b8350): while a pop-up is open, popup "<entry>|<entry>|..." (the entries of the level shown, in order);
			// popuprow1 "<x> <y> <width> <height>" (the first entry's box, in the layout's pixels as dialogrow1 is); popupstep "<dx> <dy>" (from one entry's box to the next one's: 0 and the entry height).
			// All three are empty when no pop-up is open.
			std::string popupEntries, popupRow1, popupStep;

			// A SUB-MENU SHOWN BESIDE THE POP-UP (editor_bar.cpp EditorBar_MakePopupLevel: a group's rows are its row's cascade, the pop-up staying, as inteng's): the
			// level shown is the cascade, so popup, popuprow1 and popupstep are its rows, and a scenario's next click-popup picks among them, as it did when they
			// replaced the pop-up; popupparent is then the pop-up's own entries (still open beside it), "none" while no cascade shows.
			std::string popupParent = "none";
			std::string popupOff = "none";   // no pop-up open, or every row on

			if (popupBar.IsOpen() && popupRoom.menuCount == 1)
			{
				// one level's entries, as "<entry>|<entry>|...": the words alone (the "  >" after an entry that opens more is ours, the cascade's mark)
				auto const entriesOf = [](ui::MenuItem const *items, size_t count)
				{
					std::string words;

					for (size_t i = 0; i < count; i++)
					{
						std::string entry = items[i].name ? items[i].name : "";

						if (entry.size() > 2 && entry.compare(entry.size() - 2, 2, " >") == 0)
						{
							entry.resize(entry.size() - 2);
						}

						for (char const letter : entry)
						{
							words += (letter == '"' || letter == '|') ? '?' : letter;
						}

						words += i + 1 < count ? "|" : "";
					}

					return words;
				};

				ui::Box const cascade = popupBar.CascadeBox();
				int const owner = popupBar.LitItem();
				bool const cascadeShown = cascade.width > 0 && cascade.height > 0 && owner >= 0 && owner == popupCascadeChosen && (size_t)owner < popupRoom.menus[0].count &&
					popupRoom.menus[0].items[owner].subCount > 0;
				ui::Box const drop = cascadeShown ? cascade : popupBar.DropBox();
				int32_t const entryHeight = host::MenuPaint_ItemHeight(kPanelPassLineHeight);

				popupEntries = cascadeShown ? entriesOf(popupRoom.menus[0].items[owner].subItems, popupRoom.menus[0].items[owner].subCount) :
					entriesOf(popupRoom.menus[0].items, popupRoom.menus[0].count);
				popupParent = cascadeShown ? entriesOf(popupRoom.menus[0].items, popupRoom.menus[0].count) : "none";
				popupRow1 = std::to_string(drop.x) + " " + std::to_string(drop.y) + " " + std::to_string(drop.width) + " " + std::to_string(entryHeight);
				popupStep = "0 " + std::to_string(entryHeight);

				// the pop-up's own rows that are off (grey, can't be picked), by number from 1 as click-popup counts them: "2 3", "none" when all are on
				// (added 2026-12-14 for Sky Map's pop-up, whose rows the rules turn off)
				popupOff.clear();

				for (size_t i = 0; !cascadeShown && i < popupRoom.menus[0].count; i++)
				{
					popupOff += popupBar.IsEnabled(0, i) ? "" : (popupOff.empty() ? "" : " ") + std::to_string(i + 1);
				}

				popupOff = popupOff.empty() ? "none" : popupOff;
			}

			StateLine_Add("popupparent", popupParent);
			StateLine_Add("popupoff", popupOff);

			// inteng's Hierarchy text of the frame: "<row>:<words>|..." (the words with no quote or bar; the one at x 200 is given as "<row>@200:<words>")
			std::string hierarchyLinesWord;

			for (HierarchyTextLine const &one : hierarchyTextNow)
			{
				hierarchyLinesWord += (hierarchyLinesWord.empty() ? "" : "|") + std::to_string(one.row) + (one.x ? "@" + std::to_string(one.x) : std::string()) + ":";

				for (char const letter : one.text)
				{
					hierarchyLinesWord += (letter == '"' || letter == '|') ? '?' : letter;
				}
			}

			host::DialogsState const dialogNow = host::Dialogs_State();
			StateLine_Add("dialogoverlist", dialogNow.overlist);   // the window's words painted over its open drop-down list (dialogs.cpp WordsOverTheOpenList)
			StateLine_Add("dialogpast", dialogNow.past);           // a form's parts reaching past its window (dialogs.cpp PastTheWindow), "none" when all fit
			StateLine_Add("dialogwindow", dialogNow.window);       // a form's own window box, "<x> <y> <width> <height>"
			StateLine_Add("dialoglabels", dialogNow.labels);       // a form's labels' words, in its order (Dietrich 11-27)
			StateLine_Add("dialogpictures", dialogNow.pictures);   // a form's pictures and where they are drawn (dialogs.h; added 2026-12-18 for the AvP port)
			StateLine_Add("dialogfocus", dialogNow.focus);         // a form's box in focus, "<n>" or "<n> whole" (dialogs.h; added 2026-12-04 for the AvP port)
			StateLine_Add("dialogbuttonsoff", dialogNow.buttonsOff);   // a form's off buttons, drawn grey (dialogs.h; added 2026-12-04 for the AvP port)

			if (!dialogNow.kind.empty())
			{
				dialogTitle = dialogNow.title;
				dialogRows = dialogNow.rows;
				dialogRow1 = dialogNow.row1;
			}

			// the view mode and the camera, for a scenario to check (expect-field viewmode / camera): the draw mode, then +unlit with the Gouraud switch off and +headlight
			auto const viewNow = ViewToggles_Now();
			// the opened level's name for the game, and the size of the file it is read from (a scenario can tell WHICH file opened: the double-clicked one, not a stock one of the same name)
			long long scenarioLevelBytes = -1;

			{
				WIN32_FILE_ATTRIBUTE_DATA levelFacts;

				if (!openLevelName.empty() && GetFileAttributesExA(("avp_rifs\\" + openLevelName + ".rif").c_str(), GetFileExInfoStandard, &levelFacts))
				{
					scenarioLevelBytes = ((long long)levelFacts.nFileSizeHigh << 32) | levelFacts.nFileSizeLow;
				}
			}

			char scenarioViewMode[48];
			_snprintf_s(scenarioViewMode, sizeof(scenarioViewMode), _TRUNCATE, "%s%s%s", viewNow.drawMode == host::DrawMode::Polyline ? "polyline" : viewNow.drawMode == host::DrawMode::FilledPolyline ? "filledpolyline" : viewNow.drawMode == host::DrawMode::WireTextured ? "wire-textured" : "polygon", viewNow.gouraud == host::Gouraud::Off ? "+unlit" : "", viewNow.headlight ? "+headlight" : "");


			// The list dialog's rows on the page shown ("words@x,y,width,height|..."): the scenario verb click-choice clicks one by its words (a list of many rows is paged: click-button Next shows the next page)
			std::string const choiceBoxes = dialogNow.cells;

			std::string const dialogKindWord = dialogNow.kind;

			// Stability flags: the six faces as letters, r red (stable) or g green, empty when the mode is not on (for expect-field stability)
			// THE BAR FOR THE ACCEPTANCE HARNESS's click-bar: barboxes "<title>~<x> <y> <w> <h>|..." the titles of every physical row, dropboxes "<item>~<x> <y> <w> <h>|..." the items shown in the open drop-down
			std::string barBoxesWord, dropBoxesWord, dropTickedWord;
			// droprows "<words>|<words>|...": the WORDS each shown row of the open drop-down draws, as menu_paint.cpp draws them (the item's name, then its tag right after it when
			// it has one), so a scenario reads the menu as it is on the screen (dropboxes names the items to click by, and leaves a tag out)
			std::string dropRowsWord;
			// textScreenWord: the first line of the full text screen shown over the view (inteng's FUN_004724f0: a Help page, "Click to continue."), quotes taken out; empty when none
			std::string textScreenWord = textPanelText ? std::string(textPanelText).substr(0, std::string(textPanelText).find('\n')) : std::string();

			for (char &c : textScreenWord)
			{
				c = (c == '"' || c == '\r' || c == '\t') ? ' ' : c;
			}
   // dropTickedWord: the open drop-down's ticked items (MenuBar::IsChecked), joined by |
			std::string volumeWord;

			if (volume.on)
			{
				char volumeText[256];

				_snprintf_s(volumeText, sizeof(volumeText), _TRUNCATE, "lo %d %d %d hi %d %d %d", (int)volume.lo[0], (int)volume.lo[1], (int)volume.lo[2], (int)volume.hi[0], (int)volume.hi[1], (int)volume.hi[2]);
				volumeWord = volumeText;
				// the record the left click picked (a level object or an icon: S-VOL-4), by its ID
				volumeWord += volume.objectPicked ? " picked " + HexOf(volume.object) : std::string(" picked none");
			}


			for (size_t row = 0; row < barRowCount && row < barRows.rowCount; row++)
			{
				ui::MenuBar &rowBar = BarRow(row);

				for (size_t m = 0; m < barRows.menuCount[row]; m++)
				{
					ui::Box const t = rowBar.TitleBox(m);

					barBoxesWord += (barBoxesWord.empty() ? "" : "|") + std::string(barRows.menus[row][m].title) + "~" + std::to_string(t.x) + " " + std::to_string(t.y) + " " + std::to_string(t.width) + " " + std::to_string(t.height);
				}

				if (rowBar.IsOpen())
				{
					ui::Box const d = rowBar.DropBox();
					ui::Menu const &openMenu = barRows.menus[row][rowBar.OpenMenu()];

					for (size_t k = 0; k < rowBar.ShownItems(); k++)
					{
						dropBoxesWord += (dropBoxesWord.empty() ? "" : "|") + std::string(openMenu.items[rowBar.FirstShownItem() + k].name) + "~" + std::to_string(d.x) + " " + std::to_string(d.y + (int32_t)k * rowBar.ItemHeight()) + " " + std::to_string(d.width) + " " + std::to_string(rowBar.ItemHeight());

						ui::MenuItem const &drawn = openMenu.items[rowBar.FirstShownItem() + k];

						dropRowsWord += (dropRowsWord.empty() ? "" : "|") + std::string(drawn.name) + (drawn.tag ? drawn.tag : "");

						if (rowBar.IsChecked((size_t)rowBar.OpenMenu(), rowBar.FirstShownItem() + k))
						{
							dropTickedWord += (dropTickedWord.empty() ? "" : "|") + std::string(openMenu.items[rowBar.FirstShownItem() + k].name);
						}
					}

					// the shown CASCADE's rows (BAR-11), each named "<its item>: <the row>" (the name the bar had for it before the cascades, so a scenario's click-bar keeps working)
					int const owner = rowBar.CascadeOf();

					if (owner >= 0)
					{
						ui::Box const c = rowBar.CascadeBox();
						ui::MenuItem const &holder = openMenu.items[owner];

						for (size_t k = 0; k < holder.subCount && c.height > 0; k++)
						{
							std::string const name = std::string(holder.name) + ": " + holder.subItems[k].name;

							dropBoxesWord += "|" + name + "~" + std::to_string(c.x) + " " + std::to_string(c.y + (int32_t)k * rowBar.ItemHeight()) + " " + std::to_string(c.width) + " " + std::to_string(rowBar.ItemHeight());

							if (rowBar.IsCascadeChecked(k))
							{
								dropTickedWord += (dropTickedWord.empty() ? "" : "|") + name;
							}
						}
					}
				}
			}

			std::string stabilityWord;

			for (int face = 0; stabilityActive && face < 6; face++)
			{
				stabilityWord += (stabilityFaces & (1u << face)) ? 'r' : 'g';
			}

			// Object Placement's sounds as the game's sound code holds them (placed_sounds_game.h): how many it holds, has loaded and plays; whether the current sound plays (-1: no current
			// sound), whether Sound Edit's Play plays, whether there is a sound device
			int const currentSounding = specialMode.haveCurrent && specialMode.kind == host::SpecialKind::Sound ? (host::PlacedSounds_SoundingAt(specialMode.number) ? 1 : 0) : -1;
			std::string const placedSoundsWord = "held " + std::to_string(host::PlacedSounds_Held()) + " loaded " + std::to_string(host::PlacedSounds_Loaded()) + " sounding " +
				std::to_string(host::PlacedSounds_Sounding()) + " current " + std::to_string(currentSounding) + " preview " + (host::SoundGame_PreviewSounding() ? "1" : "0") + " device " +
				(host::SoundGame_DeviceOn() ? "1" : "0") + " hierarchy " + std::to_string(host::HierarchySounds_Playing());   // PH-2/3/14: the placed hierarchy's sounds playing
			StateLine_Add("gamesounds", host::PlacedSounds_GameSoundsWords());   // every sound the game plays, by its sample (a held sound on another sample is seen)

			// the editor's window (startup-screen-frost.md SS-13): its client's width and height, and whether it is inteng's full screen (a popup over the monitor) or a framed window
			RECT windowClient = { 0, 0, 0, 0 };

			EditorWindow_Inside(editorWindow, &windowClient);

			std::string const windowWord = std::to_string(windowClient.right - windowClient.left) + " " + std::to_string(windowClient.bottom - windowClient.top) +
				(startPlace.popup ? " popup" : " window");

			// the flying object's place while one flies (MoveTheFlyingObject: the world's millimetres), else empty
			std::string const flyAtWords = flyOn ? "x " + std::to_string(flyWorld[0]) + " y " + std::to_string(flyWorld[1]) + " z " + std::to_string(flyWorld[2]) : std::string();

			// the orbit while the camera is linked to the flying object (V-17: pitch and yaw in 4096ths, the distance in mm), else empty
			std::string const orbitWords = flyOn && cameraLinked ? std::string("pitch ") + std::to_string(cameraOrbitPitch) + " yaw " + std::to_string(cameraOrbitYaw) + " distance " + std::to_string(cameraLinkDistance) : std::string();

			// the flying object's turn since F and its own matrix by rows (A-7), while it flies as itself; else empty
			std::string flyTurnedWords, flyMatrixWords;

			if (flyOn && flyReal)
			{
				flyTurnedWords = "x " + std::to_string(flyTurnAcc[1]) + " y " + std::to_string(flyTurnAcc[0]) + " z " + std::to_string(flyTurnAcc[2]);
				flyMatrixWords = "right " + std::to_string(flyMatrix[0]) + " " + std::to_string(flyMatrix[1]) + " " + std::to_string(flyMatrix[2]) + " down " + std::to_string(flyMatrix[3]) + " " +
					std::to_string(flyMatrix[4]) + " " + std::to_string(flyMatrix[5]) + " forward " + std::to_string(flyMatrix[6]) + " " + std::to_string(flyMatrix[7]) + " " + std::to_string(flyMatrix[8]);
			}

			// the camera's turn, look and roll (4096ths), for the camera turn's acceptance
			std::string const camAnglesWords = "turn " + std::to_string(camera.turn) + " look " + std::to_string(camera.look) + " roll " + std::to_string(camera.roll);

			// the rotation centre (CAM-3 / CAM-7 / CAM-8), for the orbit's acceptance: its place; the camera's distance to it (mm); the camera's bearing round it (65536ths of a turn: atan2 of the camera's x over its
			// z from the centre); where the camera SEES it (its place along the camera's own axes, the view matrix times centre - camera: an orbit keeps it, a turn in place moves it); waiting: 1 while
			// Scroll Lock's pick waits
			std::string rotCentreWords;
			{
				int32_t view[9];

				LevelView_MatrixOfAngles(camera.turn, camera.look, camera.roll, view);

				double const d[3] = { (double)rotationCentre[0] - camera.x, (double)rotationCentre[1] - camera.y, (double)rotationCentre[2] - camera.z };
				long long seen[3];

				for (int i = 0; i < 3; i++)
				{
					seen[i] = (long long)floor((view[3 * i] * d[0] + view[3 * i + 1] * d[1] + view[3 * i + 2] * d[2]) / 65536.0 + 0.5);
				}

				long long const distance = (long long)floor(sqrt(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]) + 0.5);
				// in 65536ths of a turn, so a scenario's 16-bit difference (expect-number-moved) wraps where the turn does
				int const bearing = (int)floor(atan2(-d[0], -d[2]) * 65536.0 / (2.0 * 3.14159265358979323846) + 0.5) & 65535;

				rotCentreWords = "x " + std::to_string(rotationCentre[0]) + " y " + std::to_string(rotationCentre[1]) + " z " + std::to_string(rotationCentre[2]) + " dist " + std::to_string(distance) +
					" bearing " + std::to_string(bearing) + " seenx " + std::to_string(seen[0]) + " seeny " + std::to_string(seen[1]) + " seenz " + std::to_string(seen[2]) + " waiting " +
					(rotationPickWaiting ? "1" : "0");
			}

			// Track Editing's two objects of the current section as the game draws them (T-3c): the object itself (the live copy) and the start marker (the second copy), the world's units; empty off the screen
			std::string trackObjectsWords;

			if (OnTheTrackScreen() && trackEd.state != host::TrackState::Off)
			{
				int32_t at[3] = { 0, 0, 0 }, radius = 0;
				bool active = false;

				if (LevelView_FlyCopyState(at, &radius, &active))
				{
					trackObjectsWords = "end " + std::to_string(at[0]) + " " + std::to_string(at[1]) + " " + std::to_string(at[2]);
				}

				if (LevelView_GhostWorld(at))
				{
					trackObjectsWords += (trackObjectsWords.empty() ? "" : " ") + std::string("start ") + std::to_string(at[0]) + " " + std::to_string(at[1]) + " " + std::to_string(at[2]);
				}
			}

			printf("AVP_OpenInteng: scenario: screen \"%s\"; bar1 \"%s\"; bar2 \"%s\"; selection \"%s\"; prompt %d; fieldsfresh \"%d\"; status \"%s\"; selected \"%zu\"; modelbox \"%s\"; choices \"%s\"; dialog \"%s\"; dialogrows \"%s\"; dialogrow1 \"%s\"; dialogkind \"%s\"; dialogbuttons \"%s\"; dialogtext \"%s\"; dialogchecks \"%s\"; dialogfields \"%s\"; dialogcombos \"%s\"; dialogcomborows \"%s\"; popup \"%s\"; popuprow1 \"%s\"; popupstep \"%s\"; viewmode \"%s\"; camera \"%d %d %d %d %d\"; level \"%s\"; levelbytes \"%lld\"; hierarchylines \"%s\"; barshown \"%d\"; stability \"%s\"; camspeed \"%d\"; barboxes \"%s\"; dropboxes \"%s\"; droprows \"%s\"; strategyview \"%s\"; volume \"%s\"; volumeface \"%d\"; volumemodule \"%d\"; screentext \"%s\"; viewdistance \"%d\"; dropticked \"%s\"; textscreen \"%s\"; linktree \"%s\"; placedsounds \"%s\"; pathlines \"%s\"; camerasaved \"%u\"; camerasaveddrawn \"%u\"; lightspin \"%s\"; linkmessage \"%s\"; window \"%s\"; selectedat \"%s\"; flyat \"%s\"; orbit \"%s\"; flyturned \"%s\"; flymatrix \"%s\"; camangles \"%s\"; rotcentre \"%s\"; trackobjects \"%s\"%s\n", barScreen < host::kIntengScreenCount ? host::kIntengScreens[barScreen].name : "?", titles1.c_str(), titles2.c_str(),
				selectedWords.c_str(), (int)promptFor, FieldsFresh() ? 1 : 0, statusWords ? statusWords : "", host::Selection_SetCount(), modelBox.c_str(), choiceBoxes.c_str(), dialogTitle.c_str(), dialogRows.c_str(), dialogRow1.c_str(), dialogKindWord.c_str(), dialogNow.buttons.c_str(), dialogNow.text.c_str(), dialogNow.checks.c_str(), dialogNow.fields.c_str(), dialogNow.combos.c_str(), dialogNow.comborows.c_str(), popupEntries.c_str(), popupRow1.c_str(), popupStep.c_str(), scenarioViewMode, camera.x, camera.y, camera.z, camera.turn, camera.look, openLevelName.c_str(), scenarioLevelBytes, hierarchyLinesWord.c_str(), barVisible ? 1 : 0, stabilityWord.c_str(), speedUnits, barBoxesWord.c_str(), dropBoxesWord.c_str(), dropRowsWord.c_str(), strategyViewWord.c_str(), volumeWord.c_str(), volume.on ? volume.face : -1, volume.on ? volume.module : -1, screenTextNow.c_str(), (int)(viewDistance / 500000), dropTickedWord.c_str(), textScreenWord.c_str(), LinkTreeStateWords().c_str(), placedSoundsWord.c_str(), pathLinesNow.c_str(), cameraSavedCount, cameraSavedDrawn, OnALightScreen() ? lightSpinWord.c_str() : "", linkMessageShown.c_str(), windowWord.c_str(), selectedAt.c_str(), flyAtWords.c_str(), orbitWords.c_str(), flyTurnedWords.c_str(), flyMatrixWords.c_str(), camAnglesWords.c_str(), rotCentreWords.c_str(), trackObjectsWords.c_str(), StateLine_Words().c_str());
			fflush(stdout);

			// the camera, for a run that moves it (hold Z, a turn): where it is, in the game's millimetres, and the frames drawn so far
			if (theCamera)
			{
				printf("AVP_OpenInteng: scenario camera: %d %d %d turn %d look %d after %ld frames\n", theCamera->x, theCamera->y, theCamera->z, theCamera->turn, theCamera->look, frames);
				fflush(stdout);
			}

			// the live Snap To Vertex, for a run that snaps: the place and turn shown now (file units, the file's turn) and the saved ones
			if (snapLive)
			{
				printf("AVP_OpenInteng: scenario snap: now %d %d %d turn %.4f %.4f %.4f %.4f; saved %d %d %d\n", snapNowPlace[0], snapNowPlace[1], snapNowPlace[2], (double)snapNowTurn[0], (double)snapNowTurn[1],
					(double)snapNowTurn[2], (double)snapNowTurn[3], snapSavedPlace[0], snapSavedPlace[1], snapSavedPlace[2]);
				fflush(stdout);
			}

			// the flying object (J), for a run that flies one: where it is, whether its own copy is what flies (real) and how the turn keys have turned it
			if (flyOn)
			{
				int32_t copyWorld[3] = { 0, 0, 0 }, copyRadius = 0;
				bool copyActive = false;
				bool const haveCopy = LevelView_FlyCopyState(copyWorld, &copyRadius, &copyActive);

				printf("AVP_OpenInteng: scenario fly: %d %d %d real %d special %d turned %d %d %d axes %d camlink %d; copy %d at %d %d %d radius %d active %d\n", flyWorld[0], flyWorld[1], flyWorld[2], flyReal ? 1 : 0, flyIsSpecial ? 1 : 0, flyTurnAcc[0], flyTurnAcc[1], flyTurnAcc[2], flyRelAxes ? 1 : 0, cameraLinked ? 1 : 0, haveCopy ? 1 : 0, copyWorld[0], copyWorld[1], copyWorld[2], copyRadius, copyActive ? 1 : 0);
				fflush(stdout);
			}

			// where the level's view and the three views' box are, in the window's own client pixels (what a posted click is given): the panels' pixels scaled to the window
			{
				RECT inside = { 0, 0, 0, 0 };
				int32_t panelsWidth = 0, panelsHeight = 0;

				// no panels' surface to ask (a hidden run may have none, and the Linux window never does): InThePanels then takes the window's pixels as the panels', so the scale is 1
				bool const haveChain = ViewSurface_PanelsSize(&panelsWidth, &panelsHeight);

				if (EditorWindow_Inside(editorWindow, &inside))
				{
					int64_t const cw = inside.right - inside.left, ch = inside.bottom - inside.top;
					int64_t const pw = haveChain ? (int64_t)panelsWidth : cw, ph = haveChain ? (int64_t)panelsHeight : ch;
					auto wx = [&](int64_t x) { return pw > 0 ? (long long)(x * cw / pw) : 0LL; };
					auto wy = [&](int64_t y) { return ph > 0 ? (long long)(y * ch / ph) : 0LL; };

					printf("AVP_OpenInteng: scenario-geometry: view %lld %lld %lld %lld; three %lld %lld %lld %lld; threeviews %s\n", wx(layout.view.x), wy(layout.view.y), wx(layout.view.width), wy(layout.view.height),
						wx(threeBox.x), wy(threeBox.y), wx(threeBox.width), wy(threeBox.height), ThreeViewsOn() ? "on" : "off");
					fflush(stdout);
				}
			}
		}

		// The last frame of a -picture run, once the level and the panels are both shown: the window as Windows shows it, as
		// first-screen.png (screen_picture.h). The screen's composer is given a moment to take in both, and the patch it's checked against
		// is the toolbar's right end, past every menu title, where only the panels' own colour is drawn. (Added 2026-11-14 by Melanikus
		// (Dietrich), F3.) A hidden run's window is never on the screen, so there's nothing of it to take: that's said on a line of its own
		// and isn't a failure, so a hidden run's result rests only on what it can prove, the level's and the panels' pictures. A shown run
		// keeps the self-check exactly as it is. (Modified 2026-11-14 by Melanikus (Dietrich), F3, at Apone's ask.)
		// Since 2026-12-19 the patch is no longer the toolbar's right end: it is a part of a panel drawn on this last frame, and when no panel is drawn the
		// check can't be made, which is said and isn't a failure, as for a hidden run (ScreenCheck_Patch says which panel, and why).
		if (lastFrame)
		{
			screenHidden = !EditorWindow_IsShown(editorWindow);
		}

		if (lastFrame && !screenHidden)
		{
			EditorWindow_Wait(100);
			screenPatch = ScreenCheck_Patch();
			ScreenPicture_Save(editorWindow, screenPicture, layout.view, screenPatch.box, screenPatch.colour, &screenReport);
		}

		if (lastFrame)
		{
			running = false;
		}
	}

	host::ShapesStartScreen_AtClose();   // the list of maps searched, written if it changed since (an editor closed mid-search keeps what it searched)
	CloseTheLevel(true, pictureAfter);
	ReleaseDirect3D();
	EditorWindow_Close(editorWindow);   // and the view's child window with it

	if (deviceBroken)
	{
		return Stop("the graphics device stopped working for good (Direct3D said so), so the editor closed; nothing was saved");
	}

	if (pictureAfter)
	{
		// The back buffer's size: Direct3D's own, or on OpenGL the window's frame, which is what OpenGL draws into (the window's inside as last drawn)
#ifdef _WIN32
		unsigned int const backBufferWidth = d3d.d3dpp.BackBufferWidth;
		unsigned int const backBufferHeight = d3d.d3dpp.BackBufferHeight;
#else
		unsigned int const backBufferWidth = (unsigned int)drawnWindowWidth;
		unsigned int const backBufferHeight = (unsigned int)drawnWindowHeight;
#endif
		int const dialogs = NobodyWatching_DialogsRefused();
		printf("AVP_OpenInteng: %ld frames of %s; the last one %s; the window %s; %d dialogs refused%s%s\n", frames, levelName,
			pictureSaved ? "is first-picture.png" : "COULD NOT BE SAVED", tookTheKeyboard ? "TOOK THE KEYBOARD" : (pictureShown ? "was shown (-shown), so its keyboard isn't checked" : "never took the keyboard"),
			dialogs, dialogs ? ", the last titled " : "", dialogs ? NobodyWatching_LastDialogTitle() : "");
		printf("AVP_OpenInteng: the last frame was drawn in a window %d by %d, with the view's box %d by %d at %d,%d and the device's back buffer "
			"%u by %u; %ld frames waited for the device\n", drawnWindowWidth, drawnWindowHeight, drawnView.width, drawnView.height, drawnView.x,
			drawnView.y, backBufferWidth, backBufferHeight, framesWaited);
		if (screenHidden)
		{
			printf("AVP_OpenInteng: screen: not taken, the window is hidden\n");
		}
		else if (!screenPatch.where)
		{
			printf("AVP_OpenInteng: the screen as Windows showed it %s; not checked against a panel's colour, as no panel is drawn on the last frame "
				"(the bar is hidden and this screen draws no status line); in the view's box, a mean brightness of %.1f with %.1f%% of its pixels "
				"above 16\n", screenReport.saved ? "is first-screen.png" : "COULD NOT BE SAVED", screenReport.viewMean, screenReport.viewLitShare * 100.0);
		}
		else
		{
			printf("AVP_OpenInteng: the screen as Windows showed it %s; the editor's own colour %s in %s at %d,%d (%d by %d); in the view's box, "
				"a mean brightness of %.1f with %.1f%% of its pixels above 16\n", screenReport.saved ? "is first-screen.png" : "COULD NOT BE SAVED",
				screenReport.panelsSeen ? "is there" : "IS NOT THERE, SO THE PICTURE ISN'T THE EDITOR'S WINDOW", screenPatch.where, screenPatch.box.x,
				screenPatch.box.y, screenPatch.box.width, screenPatch.box.height, screenReport.viewMean, screenReport.viewLitShare * 100.0);
		}

		printf("AVP_OpenInteng: the panels as drawn %s\n", firstPanelsSaved ? "are first-panels.png" : "COULD NOT BE SAVED");

		for (size_t m = 0; m < barRows.menuCount[0]; m++)
		{
			printf("AVP_OpenInteng: menu %s is hit in the box %d by %d at %d,%d\n", barRows.menus[0][m].title ? barRows.menus[0][m].title : "?", drawnTitles[m].width,
				drawnTitles[m].height, drawnTitles[m].x, drawnTitles[m].y);
		}

		// every row under the first (the bars' second row, and the rows the titles wrap onto)
		for (size_t row = 1; row < barRowCount; row++)
		{
			for (size_t m = 0; m < barRows.menuCount[row]; m++)
			{
				ui::Box const title = lowerBar[row - 1].TitleBox(m);

				printf("AVP_OpenInteng: second bar: menu %s is hit in the box %d by %d at %d,%d\n", barRows.menus[row][m].title ? barRows.menus[row][m].title : "?", title.width, title.height, title.x, title.y);
			}
		}

		bool const screenGood = screenHidden || (screenReport.saved && (screenReport.panelsSeen || !screenPatch.where));

		return pictureSaved && screenGood && !tookTheKeyboard && dialogs == 0 ? 0 : 1;
	}
	return 0;
}
