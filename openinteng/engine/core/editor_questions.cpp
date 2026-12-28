// editor_questions.cpp: THE QUESTIONS OF THE PLACEMENT AND CONSTRUCTION SCREENS: Module Linking's current module, Acoustic Mode, Alt Locations, Find Small Modules, the type questions, Stability, Copy, the one-line prompt and the Volume. Moved here whole from editor_main.cpp on 2026-12-20 for the AvP port, so that editor_main.cpp stays within what Snyk Code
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
#include "copy_place.h"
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
#include "stability_face.h"   // which face of the stability box a click takes
// ---- MODULE LINKING (P5): the current module and its links, exactly as inteng's Module Linking does (FUN_004c1a90, menu-reads-1-full.txt:8409-8940) ----
// inteng keeps the current module's links as a tree in memory (module_links.h) and writes them into the level only when another module is made
// current (FUN_004c10c0's write, here WriteTheLinks): the module's VMDARRAY is rebuilt from the tree when the tree was changed and has at least one
// link. Its list of picked modules is the selection set here (selection.h: Shift+click adds), in the order they were picked. (Added 2026-11-15 by
// Melanikus, P5.)
std::unique_ptr<host::LinkTree> linkTree;

// For the harness's state line only (the bot reads it, the screen does not show it): the current module's tree, "none" or "module M changed C links N"
std::string LinkTreeStateWords()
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
void AcousticEnter()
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
void AcousticLeave()
{
	acousticPicks.clear();
	acousticPointerOn = false;
}

// AC-2, a LEFT press on the view (FUN_004f57b0 0x4f57fe-0x4f5a7b): the module under the pointer; without Shift it is added at the end when it is not picked yet (and drawn red),
// with Shift it is taken out of the list (its red cleared); anything that is not a module: nothing
void AcousticClick(host::PickReport const &used, bool shift)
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
void AcousticPointerFrame(int32_t viewWidth, int32_t viewHeight)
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
std::string AcousticShown(float value)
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
bool AcousticTyped(std::string const &typed, float *value)
{
	return sscanf_s(typed.c_str(), "%f", value) == 1;
}

// After a write: a level swapped for a new one (a record made) has its object list made again; a refusal is said
static void AcousticAfter(host::AcousticResult result, LevelIdentity const &levelBefore)
{
	OpenLevelFile *const open = LevelObjects_OpenForEdit();

	if (open && LevelMoved(levelBefore, open->Identity()))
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

	LevelIdentity const before = open->Identity();

	AcousticAfter(host::Acoustic_SetModules(open, acousticPicks, field, type, reverb, make, nullptr), before);
}

static void AcousticSetLevel(host::AcousticField field, int32_t type, float reverb)
{
	OpenLevelFile *const open = LevelObjects_OpenForEdit();

	if (!open)
	{
		return;
	}

	LevelIdentity const before = open->Identity();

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
void AcousticCommand(int32_t command)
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
		LevelIdentity const before = open->Identity();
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
// 0x4c267d): the old VMDARRAY is LEFT, as inteng leaves it (the ruling 2026-11-16, rule 10b: the earlier named deviation that destroyed it is gone), so a module made current again
// loads its old links. Gives false when that was needed and could not be done (the level is then as it was). The level is swapped for a new one, so what was made of the old one is made again.
std::string linkWriteRefused;   // the words of WriteTheLinks's last refusal, for the holders' row (ModuleLinking_Holder)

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
		linkWriteRefused = open ? "Module links not written: the current module is no longer a module of the level" : "Module links not written: no level is open";   // (these two said nothing)
		Answer(linkWriteRefused);
		return false;
	}

	if (!linkTree->HasLinks())
	{
		// inteng takes the flag out and leaves the old VMDARRAY (0x4c267d; a module with links and no flag): the same here (row ML-M-19)
		host::BaseObjectResult const flagged = host::SetModuleObjectFlag(open, id, false);

		if (flagged != host::BaseObjectResult::Done)
		{
			linkWriteRefused = std::string("Module flag not changed: ") + host::BaseObjectWords(flagged);
			Answer(linkWriteRefused);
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
		linkWriteRefused = std::string("Module links not written: ") + host::ObjectEditWords(result);
		Answer(linkWriteRefused);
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

// WHAT MODULE LINKING HOLDS FOR THE WINDOW'S CLOSE AND EVERY REOPEN (level_holders.h): the current module's links, changed and not yet in the level (they go in only at Set Current,
// Exit and the other ways that call WriteTheLinks). Its write is WriteTheLinks itself, the write Module Linking's Exit makes (LinkExit), so the close's Yes writes the links as Exit
// does, and a refusal keeps the editor open with the write's own words. A reopen waits on it: the tree's numbers are this level's, and opened again under it the tree was let go
// of unsaid (LevelReopen_Open)
host::LevelHolder ModuleLinking_Holder()
{
	host::LevelHolder row;

	row.who = "Module Linking";
	row.holds = [](std::string *what)
	{
		if (!linkTree || !linkTree->Changed())
		{
			return false;
		}

		if (what)
		{
			*what = "the links of " + ModuleNameOfIndex(linkTree->RootModule());
		}

		return true;
	};
	row.write = [](host::LevelHolderDone const &then)
	{
		linkWriteRefused.clear();

		bool const ok = WriteTheLinks();

		then(ok, ok ? std::string() : (linkWriteRefused.empty() ? std::string("Module links not written") : linkWriteRefused));
	};

	return row;
}

// ---- Object Placement's Alt Locations items (inteng's &Alt Locations, P9): the list of one object's other places, and what each item does to it ----
// The rules are model::AltLocations_* (alt_locations.h: Add new FUN_004df820, Delete Current FUN_004df6b0, Next FUN_004df8c0, Prev FUN_004df990, Change
// shown location FUN_004dfb90, Assign Group Number FUN_004dfa60); the list is read from and written to the object's ALTLOCAT through the edit store
// (alt_locations_edit.h), and the object's place and turn are the current location's after Delete, Next and Prev, as FUN_004dfae0 does. The editor's
// current number for an object lives here, as inteng's lived in its object. NAMED GAPS: inteng's Add new only works for the object kinds 0, 1, 2, 3 and 7
// (FUN_004df820 :8141): here any object does; the object's turn is the file's four floats, not inteng's matrix. (Added 2026-11-15.)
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
model::AltLocations const *PlacementAltShown(OpenLevelFile *open, uint8_t const *id)
{
	static std::string failedKey;
	static LevelIdentity failedOn;   // which open, and which swap of it (level_file.h), the load failed on
	std::string const key = HexOf(id);
	const std::map<std::string, model::AltLocations>::const_iterator found = altLists.find(key);

	if (found != altLists.end())
	{
		return &found->second;
	}

	if (!open || (key == failedKey && SameLevel(failedOn, open->Identity())))
	{
		return nullptr;
	}

	model::AltLocations loaded;

	if (host::AlternateLocations_Load(open, id, &loaded) != host::AltLocationsResult::Done)
	{
		failedKey = key;
		failedOn = open->Identity();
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

// The name of the module that the object with this ID is, or nothing when it is no module: a module that a click or Find Object selected is held by its object ID, and the rows that change a module
// (Set Base Module, Delete Module's Data) say WHICH one in their words
std::string ModuleNameOfObjectId(uint8_t const *id)
{
	int32_t index = -1;

	return LevelObjects_Level() && host::ModuleIndexOfId(LevelObjects_Level(), id, &index) ? ModuleNameOfIndex(index) : std::string();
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

// ALTERNATE LOCATIONS IN THE VIEW (the owner on alpha.7, through Bishop; 2026-11-25). What is drawn is the game's own copy of the level, made by the game's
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
static LevelAsItWas shownLocationsLevel;   // the level as it stood when the list was made (level_file.h)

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

	if (!shownLocationsLevel.Still(open))
	{
		std::vector<uint8_t> ids;

		shownLocations.clear();
		shownLocationsLevel.Take(open);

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
bool viewObjectsProbe = false;

static std::string BadGuyBlocksWords(OpenLevelFile *open);   // the harness's viewbadguys field (below, where the generators' IDs are)

void SayTheViewsPlacedObjects()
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

void AltLocationCommand(int32_t command)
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
void AltAssignGroup(int64_t typed)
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
void AltChangeShown(int64_t typed)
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
// The prompt for the limit, the search, the chooser, and the view's move to the one chosen. (Added 2026-11-15.)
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
bool SmallModuleStep(bool back)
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
void SmallModulesForget()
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

void TurnTheSelectedQuarter()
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

// Construction's Object, Set Base Module (inteng's case 0x140, object_base.h): the selected object becomes the level's base object. (Added 2026-11-15.)
static std::string baseWords;

void SetTheBaseModule()
{
	OpenLevelFile *const open = LevelObjects_OpenForEdit();
	uint8_t id[8];
	std::string moduleName;
	bool moduleNotFound = false;

	// the selected object, or the module a click picked: a module is an object of the file too (found by its name and place), and it is what this row is for
	if (!open || !SelectedObjectOrModule(id, &moduleName, &moduleNotFound))
	{
		statusWords = moduleNotFound ? "Set Base Module: the picked module is not found as an object of the file" : "Set Base Module: select one object first";
		return;
	}

	if (moduleName.empty())
	{
		moduleName = ModuleNameOfObjectId(id);
	}

	int changed = 0;
	host::BaseObjectResult const result = host::SetBaseObject(open, id, &changed);

	if (result != host::BaseObjectResult::Done)
	{
		baseWords = std::string("Set Base Module: ") + host::BaseObjectWords(result);
		statusWords = baseWords.c_str();
		return;
	}

	baseWords = (moduleName.empty() ? std::string("The selected object") : "The module " + moduleName) + " is the base module now (" + std::to_string(changed) + " headers changed; kept in the editor's bytes until File > Save)";
	statusWords = baseWords.c_str();
}

// Construction's Object, Change Object Type: Module (0x12d) and Placed (0x12e): inteng's handlers run once for EVERY SELECTED OBJECT (object_type_edit.h).
// Placed asks "<name> has module linking data. Do you want to delete it?" for each object that has a MODULEDT, in the selection's order; yes destroys
// the data, anything else leaves THAT object as it was. Here the questions come first, then one change for all the objects (all or nothing).
// Esc answers "no" to the question it is on (inteng's dialog gave an answer that wasn't yes the same way). (Added 2026-11-15.)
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

void ChangeTheObjectType(int32_t which)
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

void StopTheTypeQuestions()
{
	// Esc: "no" to this object, and the questions go on
	RunTypeAnswer(std::string());
}

// Strategy mode (inteng's screen 9, FUN_00524e90): an item's command number comes here (strategy_mode.h; the numbers are strategy-menu-pairs.md's). Delete
// Strategy (0xc, FUN_00528790) asks inteng's question and, only on yes, destroys the current object's strategy chunk. Nothing else is built yet: any other number says
// so. (Added 2026-11-15.)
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

void StabilityToggleLines()
{
	stabilityPolygons = !stabilityPolygons;
}

// A click takes the face that is SEEN (inteng's FUN_00559750, 0x527443-0x5274bb: the nearest polygon under the pointer): the level's own pick says how far the nearest polygon is along the ray, and a box's face
// behind a nearer one is hidden by it and flips nothing (stability_face.h)
void StabilityClick(int32_t x, int32_t y, int32_t viewWidth, int32_t viewHeight)
{
	host::PickRay ray;

	if (!PickGame_RayAtClick(x, y, viewWidth, viewHeight, &ray))
	{
		return;
	}

	double from[3], direction[3];

	for (int a = 0; a < 3; a++)
	{
		from[a] = (double)ray.from[a];
		direction[a] = (double)ray.direction[a];
	}

	// where the nearest polygon of the level is along the ray, in the ray's own parameter (none: under 0)
	double polygonT = -1.0;
	host::PickReport const seen = PickGame_AtClick(x, y, viewWidth, viewHeight);

	if (seen.found == host::PickFound::Module || seen.found == host::PickFound::Object || seen.found == host::PickFound::NotInTheFile || seen.found == host::PickFound::IdShared || seen.found == host::PickFound::NumberRefused)
	{
		double const along = direction[0] * direction[0] + direction[1] * direction[1] + direction[2] * direction[2];

		if (seen.hasHit && along > 0.0)
		{
			polygonT = ((double)seen.hitPoint[0] - from[0]) * direction[0] / along + ((double)seen.hitPoint[1] - from[1]) * direction[1] / along + ((double)seen.hitPoint[2] - from[2]) * direction[2] / along;
		}
		else if (along > 0.0)
		{
			polygonT = (double)seen.distance / sqrt(along);
		}
	}

	int face = -1;
	double at = 0.0;

	if (!host::StabilityFace_Clicked(from, direction, stabilityMin, stabilityMax, polygonT, &face, &at))
	{
		return;
	}

	stabilityFaces ^= 1u << face;
}

void StabilityEnd()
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

void StabilityShapes(std::vector<host::TrackLine> *lines, std::vector<LevelViewTriangle> *triangles)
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
static void CopyListChanged();

static void CopyQuestion(size_t index, std::string const &name)
{
	if (index >= copyTargets.size())
	{
		CopyListChanged();
		return;
	}

	CopyTarget const asked = copyTargets[index];   // the answer finds this object again by its ID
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

	host::Dialogs_Form(spec, [asked](int32_t answer, std::vector<host::DialogWidget> const &)
	{
		size_t place = 0;

		copyAnswer = answer;

		if (!host::CopyPlaceOf(copyTargets, asked.id, &place))
		{
			CopyListChanged();
			return;
		}

		if (answer == 2 || answer == 0xb)
		{
			CopyNext(place + 1);
		}
		else
		{
			CopyDo(place);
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

// The list of targets has no such object now: what was copied stays, nothing more is copied, and the list is let go
static void CopyListChanged()
{
	LoadTheObjectListAgain();
	strategyWords = "Copy Strategy: the list of objects changed while the question was open; nothing more was copied";
	statusWords = strategyWords.c_str();
	copyTargets.clear();
}

// One target gets the copy (0x528567): the source kind's own copy (its +0xc; model::CopyStrategyAsTheOldEditor, close-out F-2: a Door, Placed Object or Light Object without the head's Type and
// ExtraData, a switch's links emptied, a Linked Switch kept a Linked Switch, INTENG BUG, FIXED), made from the source's strategy as edited so far and written through WriteStrategyBytes, so a
// VIRTUAL object (where most switches live) is a source or a target as a placed object or a module is (inteng's Copy takes any object that has a wrapper)
static void CopyDo(size_t index)
{
	if (index >= copyTargets.size())
	{
		CopyListChanged();
		return;
	}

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

void CopyCollectClick(host::PickReport const &report, bool shift, bool ctrl, int32_t x, int32_t y, int32_t viewWidth, int32_t viewHeight)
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
void CopyCollectEnd()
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
void RunVirtualName(std::string const &typed)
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
	host::RideObject rideBefore;   // AvPx's riders (avpx_riders.h): its record follows the new name (the rule, the MUST 1)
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

void PromptKey(UINT message, WPARAM key)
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
// holds 64 boxes and lines in all, the nearest ones in front of the camera first). (Added 2026-11-15; the comment corrected 2026-11-16: the 2D boxes are long gone.)
std::vector<host::SpecialObject> specialMarkers;
LevelAsItWas specialMarkersLevel;   // the level as it stood when they were read (level_file.h): which open, which swap of it and its count of edits

// An enemy's or a generator's ID by its name (the game's own, AVP_Generator_Chunk::CalculateID: the first of a name, as the game's lookups take the first), read again when the level changes
std::map<std::string, std::array<uint8_t, 8>> generatorIdsByName;
static LevelIdentity generatorIdsOn;   // which open, and which swap of it (level_file.h), they were read from

void GeneratorIdsRefresh(OpenLevelFile *open)
{
	if (!open || !open->Level() || SameLevel(generatorIdsOn, open->Identity()))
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

	generatorIdsOn = open->Identity();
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
std::vector<host::TrackLine> specialWorldLines;
static bool specialWorldLinesDrawn = false;

SpecialWorldLinesFlush::~SpecialWorldLinesFlush()   // (the struct is in editor_shared.h: editor_main.cpp makes one)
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

void AddCubeLines(int32_t const centre[3], int32_t half, uint32_t colour)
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
void VolumeAddLines()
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
void VolumeFrame()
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
void VolumeEnd()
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
bool VolumeKey(WPARAM key)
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
void VolumeClick(host::PickReport const &report, bool shift, int32_t x, int32_t y, int32_t viewWidth, int32_t viewHeight)
{
	if (!shift)
	{
		// FUN_00559720 gives the record under the pointer, module or object (0x527a5b): it is the picked one (strategy-data.md S-VOL-4). Its records are inteng's display blocks, the editor's
		// icons among them (a virtual object, a generator, a bad guy, a sound, a particle generator), so an icon nearer than what the level's pick met is the record, as on the screen's own
		// click (StrategyIconUnderClick; 11-17: the icons could not be picked here). S / X then take the icon's drawn box (StrategyIconBox; inteng's record box, 0x527b51-0x527ba4).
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

