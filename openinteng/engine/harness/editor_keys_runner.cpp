// editor_keys_runner.cpp: THE -keys RUNNER: the script a -picture run plays a frame at a time (key, mouse, menu, pop-up, widget, camera, gizmo and orbit steps), the -frames film and the -fps measure. Moved here whole from editor_main.cpp on 2026-12-20 for the AvP port, so that editor_main.cpp stays within what Snyk Code
// reads (editor_shared.h says why); nothing in it changed but the names it now shares. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".

#include "3dc.h"
#include "inline.h"
#include "gameplat.h"
#include "platform.h"
#include "renderer.h"
#include "shader_text.h"
#include "shader_built_in.h"
#include "echo_sense.h"
#include "frame_timing.h"
#include "d3_func.h"

#include <windows.h>
#include <windowsx.h>
#include <shellapi.h>
#include <shlobj.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include <chrono>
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
#include "world_overlay.h"
#include "surface_turn.h"
#include "gizmo_screen.h"
#include "movable_live.h"
#include "movable_matrix.h"
#include "water_gizmo.h"
#include "ground_proof_view.h"
#include "star_proof_view.h"
#include "star_home.h"
#include "star_start.h"
#include "star_edit.h"

#include "water_look.h"
#include "waterfall_gizmo.h"
#include "water_options.h"
#include "water_picture_grid.h"
#include "avpx_riders.h"
#include "avpx_parents.h"
#include "avpx_cage.h"
#include "pred_models.h"
#include "predator_tiles.h"
#include "avpx_only_notice.h"
#include "waypoint_gizmo.h"
#include "autoplot_closers.h"
#include "autoplot_grid.h"
#include "autoplot_switch.h"
#include "avpx_switch.h"
#include "autoplot_budget.h"
#include "autoplot_command.h"
#include "autoplot_preview.h"
#include "plot_preview_state.h"
#include "plot_preview_view.h"
#include "floor_is_lava.h"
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
#include "put_in_place.h"
#include "nobody_watching.h"
#include "oom_guard.h"
#include "key_reader.h"
#include "one_editor.h"
#include "utilities.h"
#include "save_folder.h"
#include "plain_write.h"
#include "game_folder.h"
#include "first_launch_screen.h"
#include "video_drop.h"
#include "video_mode.h"
#ifdef __linux__
#include <unistd.h>
#include "file_picker.h"
#include "platform_gl.h"
#endif
#include "export_map.h"
#include "fast_files_ui.h"
#include "sound_import.h"
#include "texture_import_screen.h"
#include "bitmap_edit_screen.h"
#include "all_stock_maps_screen.h"
#include "shapes_start_screen.h"
#include "sky_map_screen.h"
#include "shape_mode.h"
#include "shape_mode_help.h"
#include "shape_mode_window.h"
#include "process_counters.h"
#include "save_changes_form.h"
#include "video_mode_screen.h"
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
#include "shot_context.h"
#include "png_meta.h"
#include "log_files.h"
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
#include "sha256_hex.h"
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
#include "waypoint_mouse.h"
#include "fmv_preview.h"
#include "track_pages.h"
#include "editor_options.h"
#include "shape_chooser.h"
#include "shape_pane_gpu.h"
#include "shape_picker_screen.h"
#include "shape_rescale_edit.h"
#include "shape_import.h"
#include "sky_clock_window.h"
#include "sky_ships.h"
#include "sky_ships_view.h"
#include "shape_search.h"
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
#include "menu_font_data.h"
#include "object_list.h"
#include "panel_layout.h"
#include "panel_pass.h"
#include "autolink_show.h"
#include "autolink_show_draw.h"
#include "inteng_text.h"
#include "inteng_options.h"
#include "inteng_options_file.h"
#include "texture_window_paint.h"
#include "screen_picture.h"
#include "pick_game.h"
#include "selection.h"
#include "key_script.h"
#include "key_orbit.h"
#include "frame_rate.h"
#include "pick_ray.h"
#include "view_surface.h"
#include "view_toggles.h"
#include "view_toggles_game.h"
#include "window_events.h"
#include "bar_letter.h"
#include "open_with.h"
#include "open_at.h"
#include "orbit_command.h"
#include "editor_shared.h"   // what this file shares with the files moved out of it (editor_shared.h names them)

extern HWND hWndMain;                   // win_proj.cpp:78: the window the game's renderer draws into: here, the view's child window
#include "camera_speed_step.h"
#include "film_grid.h"
#include "placement_lighting.h"
#include "state_line.h"
#include "surface_place.h"
#include "text_scale.h"
#include "placement_special_alt.h"
#include "placement_hierarchy_fly.h"
#include "star_air.h"
#include "editor_keys.h"
#include "editor_window.h"
#include "editor_command_line.h"
// -keys (key_script.h): in a run that plays a script, every frame counts as this long for the camera's step and its glide, whatever the
// machine and its frame rate, so the same keys move the camera the same distance on every system (the pictures taken along the way are
// compared pixel by pixel, Windows against Linux)
static double keyScriptFrameSeconds = kKeyScriptFrameSeconds;   // the next frame's: an orbit step's travel counts each frame as host::kKeyOrbitFastSeconds
bool keyScriptGiven = false;

// Called once at the top of each frame, before the camera moves: works the frame's step out from the time since the last (at most 0.1 s, as inteng)
void BeginTheFrameStep()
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
std::vector<host::KeyStep> keySteps;
static size_t keyStepAt = 0;     // the step being played
static int keyStepFrame = 0;     // that step's frames played so far
static int keyShotsTaken = 0;    // shot-01.png, shot-02.png, ...
int keyShotAsked = 0;     // a shot asked for: its number; the next frame drawn is saved as it
static size_t keyCameraPending = 0;   // a camera: step played last frame (its number, from 1; 0 for none): the camera is put at the start of this frame's script
long keyScriptEnd = 0;    // the frame the script ends by (0 until it starts)
long keyScriptDoneAt = 0; // the frame the script ended at (0 until then): the run ends two frames later
long keyPictureAsked = 0; // the run's own -picture frames, before the script made it longer
long keyFrameNow = 0;     // the frame the script is at, for the lines the window's messages print
// -frames <ms> (a -keys run): the editor's own picture of the whole run every <ms> of the script's clock (16 ms a script frame, as the game's fixed clock counts), saved as frames\\frame-NNNNN.png beside the program with a
// frames.tsv (frame, ms, the status line's words), so a person can make a film of the run. Written 2026-12-20 for the Shape Mode wiki run. The pictures are the same readback as a shot's, never a screen grab.
long videoEveryMs = 0;
long videoNextMs = 0;       // the script time the next frame is due at: its number x videoEveryMs
long videoCount = 0;        // the frames saved so far
bool videoStopped = false;  // the film is over (the most pictures, a folder it must not write in, a picture or the tsv that could not be written): said once, no more pictures, the script goes on

// The film is over: said once in the log, with the reason and the pictures saved (a film cut short must not look whole)
void VideoStop(std::string const &why)
{
	if (!videoStopped)
	{
		videoStopped = true;
		printf("AVP_OpenInteng: frames: stopped after %ld pictures: %s\n", videoCount, why.c_str());
		fflush(stdout);
	}
}

// The status line's words as one plain line (a tab, a return or a new line made a space), for the lines a run writes: a shot's, and a film frame's
std::string StatusLineOneLine()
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
void KeyScriptKey(uint8_t key, bool down, bool alt)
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
bool KeyScriptMouse(unsigned int message, WPARAM held, int x, int y)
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
		std::string subject = step.text;

		// "-selected" (key_orbit.h): the one object selected now, by its name, so the orbit follows what a step before it chose (Find Small Modules, Find Object)
		if (step.text == host::kKeyOrbitSelected)
		{
			host::Selected const now = host::Selection_Get();
			size_t const selectedObjects = now.kind == host::SelectedKind::Object ? host::Selection_SetCount() : 0;
			std::vector<host::LevelObject> rows;
			std::vector<host::KeyOrbitObject> objects;

			if (LevelObjects_Read(&rows))
			{
				for (host::LevelObject const &row : rows)
				{
					host::KeyOrbitObject one = { row.name, {} };

					memcpy(one.id, row.id, sizeof(one.id));
					objects.push_back(one);
				}
			}

			subject = host::KeyOrbit_SelectedName(selectedObjects, now.objectId, objects, &why);

			if (subject.empty())
			{
				printf("AVP_OpenInteng: keys: step %zu: orbit %s: refused: %s\n", keyStepAt + 1, host::kKeyOrbitSelected, why.c_str());
				fflush(stdout);
				return true;
			}

			printf("AVP_OpenInteng: keys: orbit %s: the one selected now is %s\n", host::kKeyOrbitSelected, subject.c_str());
		}

		if (!OrbitCommand_SubjectBox(subject, mins, maxs, &what))
		{
			printf("AVP_OpenInteng: keys: step %zu: orbit %s: refused: no object or module of that name is in the level, nor is it a light (light_<n>), a sound (sound_<n>) or a special object by its name or, on Waypoint and Path, a waypoint (waypoint_<n>); the level has %s\n", keyStepAt + 1, subject.c_str(),
				OrbitCommand_SomeNames(400).c_str());
			fflush(stdout);
			return true;
		}

		if (!host::KeyOrbit_Start(&keyOrbit, subject, mins, maxs, step.up, step.around, step.distance, step.from, seen, &why))
		{
			printf("AVP_OpenInteng: keys: step %zu: orbit %s: refused: %s\n", keyStepAt + 1, subject.c_str(), why.c_str());
			fflush(stdout);
			return true;
		}

		keyOrbitOn = true;
		printf("AVP_OpenInteng: keys: orbit %s: %s, its box %d..%d %d..%d %d..%d: %zu stops, %d up, %d round each, %.0f mm from its centre, from the stop at %.0f round; the camera at %d %d %d turn %d look %d\n",
			subject.c_str(), what.c_str(), mins[0], maxs[0], mins[1], maxs[1], mins[2], maxs[2], keyOrbit.stops.size(), step.up, step.around, keyOrbit.distance,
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

void FrameRate_Count(bool capOff)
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

bool fpsOrbitOver = false;   // -fpsorbit's measure has ended (or could not start): the run ends

// A frame of the -fpsorbit measure, called once the script has ended: the camera put round the last orbit's centre (or held still). True while it goes on.
bool FpsOrbit_Frame(FlyCamera *camera, long seconds, bool capOff)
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
bool keyMenuStopped = false;   // this step found nothing to press: the rest of its frames press nothing
static int keyMenuRow = -1;           // the bar row (physical) and the title in it that the step opened
static int keyMenuTitle = -1;
static bool keyMenuDirect = false;    // the title's menu has ONE row: pressing the title runs it, no drop-down opens (Strategy Data's Find Object, Find Errors, Help, and Mode > Exit on the flag page)

// A menu's or an item's words as a script names them: lower case, the & mark and any shortcut text after a tab taken out
std::string KeyScriptMenuWords(char const *shown)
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
void KeyScriptPanelsToWindow(int32_t ownX, int32_t ownY, int *windowX, int *windowY)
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
bool KeyScriptPressAt(int32_t ownX, int32_t ownY)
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

void PlayTheKeyScript(long frame, int viewWidth, int viewHeight)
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
			case host::KeyStepKind::Reopen:
				if (first)
				{
					EditorWindow_Post(editorWindow, kMsgOwn + 14, 0, 0);   // kHarnessReopen (editor_main.cpp): it answers with the line "reopen: ..."
				}

				break;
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

