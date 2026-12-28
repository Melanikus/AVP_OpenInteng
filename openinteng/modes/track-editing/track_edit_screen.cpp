// track_edit_screen.cpp: TRACK EDITING: a track's copy and paste, its play in the level, and Track Editing's edits, its lines in the world and its frame. Moved here
// whole from editor_main.cpp on 2026-11-18 by Melanikus (Frost), so that each file stays within what Snyk Code reads (editor_shared.h says why); nothing in it
// changed. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".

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

#include "avpx_parent_sums.h"   // a rider's carried pose, by the game's own maths
#include "avpx_parents.h"       // the objects parented to the track object that plays
#include "avpx_only_notice.h"   // #161: Carries riders (AvPx)'s notice, the first time it is ticked in a run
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
#include "world_overlay.h"   // the world lines of more than one owner, the gizmo's in front (P1)
#include "uv_project.h"
#include "hierarchy_player.h"
#include "hierarchy_view.h"
#include "object_edit.h"
#include "level_chunks.h"
#include "write_c_file.h"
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
#include "shape_import.h"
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
#include "movable_track_end.h"
#include "movable_live.h"   // where the gizmo's drag has the section end now: the object drawn there through the drag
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
#include "open_at.h"   // -at / -shot: the editor opened at a place (Drake 11-18)
#include "orbit_command.h"   // the harness's camera-orbit / camera-corner (Drake 11-18)
#include "editor_shared.h"   // what this file shares with the files moved out of it (editor_shared.h names them)
#include "gizmo_screen.h"    // GizmoScreen_HoldsTheCopy: a gizmo drag's live copy is not Track Editing's to take away
#include "placement_lighting.h"   // Object Placement's lighting (OP-3, OP-44)
#include "state_line.h"   // the state line's fields added by their owners (StateLine_Add)
#include "placement_special_alt.h"   // Alt Locations on the current special object (OP-34..38, OP-91; V-28)
#include "placement_hierarchy_fly.h"   // F on a placed hierarchy (V-6)

// Copy Track and Paste Track Absolute (Object Placement; track_edit.h, inteng's FUN_004f2ff0 and FUN_004f3330). The clipboard is the editor's, kept
// until the next copy, as inteng keeps its own.
static host::TrackClip trackClipboard;

void CopyTheTrack()
{
	host::Selected const selected = host::Selection_Get();

	if (selected.kind != host::SelectedKind::Object)
	{
		statusWords = "Copy Track: select an object first";
		return;
	}

	host::TrackEditResult const result = host::TrackCopy(LevelObjects_OpenForEdit(), selected.objectId, &trackClipboard);

	statusWords = result == host::TrackEditResult::Done ? "Track copied" : host::TrackEditWords(result);

	if (result == host::TrackEditResult::NoTrack)
	{
		DialogMessage(host::TrackEditWords(result));   // inteng: FUN_00474030 "Object doesn't have a track" shown by FUN_0057c800 (FUN_004f2ff0 0x4f303d)
	}
}

// inteng's Paste Track (FUN_004f3330 0x4f368f-0x4f36af) loads the pasted track into the track editor and shows page 2, state 2: the track is being edited
static void TrackEditAfterPaste(char const *what, bool followTheObject = true);

void PasteTheTrackAbsolute()
{
	host::Selected const selected = host::Selection_Get();

	if (selected.kind != host::SelectedKind::Object)
	{
		statusWords = "Paste Track: select an object first";
		return;
	}

	host::TrackEditResult const result = host::TrackPasteAbsolute(LevelObjects_OpenForEdit(), selected.objectId, trackClipboard);

	if (result == host::TrackEditResult::ClipboardEmpty)
	{
		DialogMessage(host::TrackEditWords(result));   // inteng: FUN_00474030 + FUN_0057c800 (FUN_004f3330 0x4f3373 / 0x4f33cc)
	}

	if (result == host::TrackEditResult::Done)
	{
		trackDirty = true;
		LoadTheObjectListAgain();
		ShowTheSelected(host::Selection_Get());
		statusWords = "Track pasted (absolute)";
		TrackEditAfterPaste("Track pasted (absolute)", false);
	}
	else
	{
		statusWords = host::TrackEditWords(result);
	}
}

void PasteTheTrackRelative()
{
	host::Selected const selected = host::Selection_Get();

	if (selected.kind != host::SelectedKind::Object)
	{
		statusWords = "Paste Track: select an object first";
		return;
	}

	host::TrackEditResult const result = host::TrackPasteRelative(LevelObjects_OpenForEdit(), selected.objectId, trackClipboard);

	if (result == host::TrackEditResult::ClipboardEmpty)
	{
		DialogMessage(host::TrackEditWords(result));   // inteng: FUN_00474030 + FUN_0057c800 (FUN_004f3330 0x4f3373 / 0x4f33cc)
	}

	if (result == host::TrackEditResult::Done)
	{
		trackDirty = true;
		LoadTheObjectListAgain();
		ShowTheSelected(host::Selection_Get());
		statusWords = "Track pasted (relative)";
		TrackEditAfterPaste("Track pasted (relative: turned and moved onto the object)");
	}
	else
	{
		statusWords = host::TrackEditWords(result);
	}
}

// ---- TRACK EDITING: inteng's Edit Track (0x36) and the pages 2 to 5 of its placement menu (track_editor.h has the state machine and the commands; track-menu-pairs.md the menus).
// This is the screen's part: the 3D cursor, the prompts, the screen change, and PLAYING with the game's own track code (track_play_game.h), shown as a cross in the three views.
bool trackShowStart = true;        // inteng's O: "Toggle display of section start position" (FUN_004f0c70 hides the start marker; 0x4dc8d7)
int trackFlyBase[3] = { 0, 0, 0 };   // the camera's turn, look and roll when the marker was last taken: how far it has turned since is how far the marker turned
int32_t trackFlyOffset[3] = { 0, 0, 0 };
bool trackTurnAboutPivot = false;   // inteng's P: "Switch between rotation about pivot and about centre": the Turn End's rotation
host::TrackEditor trackEd;
// The mouse gizmo moves a section end of the track held here (movable_track_end.h). Given at start-up: the adapter's pointer is a plain one, set to null before any start-up code runs.
static bool const trackEdGivenToTheGizmo = (host::MovableTrackEnd_UseEditor(&trackEd), true);

// ...and, in the end edit, the END MARKER the object is drawn at: the 3D cursor, turned as TrackWorldLines turns the marker (movable_track_end.h). Added 2026-12-17 for
// AVP_OpenInteng, issue #167: the gizmo moved the end the track held while the object stayed at the marker, and Finish End Pos Edit put the end back at the marker.
static bool TrackMarkerAt(int32_t place[3], float turn[4])
{
	float base[4];

	if (!host::TrackEdit_MarkerBase(trackEd, base) || !host::TrackPlay_TurnedBy(base, trackEd.markerTurn[0], trackEd.markerTurn[1], trackEd.markerTurn[2], turn))
	{
		return false;
	}

	for (int axis = 0; axis < 3; axis++)
	{
		place[axis] = threeCursor[axis];
	}

	return true;
}

static void TrackMarkerPut(int32_t const place[3])
{
	for (int axis = 0; axis < 3; axis++)
	{
		threeCursor[axis] = place[axis];
	}

	// WHILE THE MARKER FLIES (F). Added 2026-12-17 for AVP_OpenInteng (acceptance-track-gizmo-marker-fly): the fly puts the marker from the camera every frame (editor_main.cpp
	// UpdateCameraLink: the place the camera carries, and the turn the camera has made since F), so a gizmo move was put back on the next frame, and after a ring turn the
	// camera's turn since F was counted twice (once in the turn the gizmo gave the end, once more by the fly). The fly counts again from here, as Snap To Vertex's end does
	// (TrackMarkerSnapPut): the marker's turn now is the turn it is turned from, and the camera carries it from where the gizmo put it.
	if (!trackFly || !theCamera)
	{
		return;
	}

	float base[4], turned[4];

	if (host::TrackEdit_MarkerBase(trackEd, base) && host::TrackPlay_TurnedBy(base, trackEd.markerTurn[0], trackEd.markerTurn[1], trackEd.markerTurn[2], turned))
	{
		for (int i = 0; i < 4; i++)
		{
			trackEd.markerBase[i] = turned[i];
		}

		trackEd.markerBaseSet = true;
		trackEd.markerBaseSection = trackEd.current;
		trackEd.markerTurn[0] = trackEd.markerTurn[1] = trackEd.markerTurn[2] = 0.0;
		trackFlyBase[0] = theCamera->turn;
		trackFlyBase[1] = theCamera->look;
		trackFlyBase[2] = theCamera->roll;
	}

	// (with no turn to start from, the turn is left as it was, the fly's base with it: nothing was taken from it; only the place counts again from here)
	double const scale = local_scale > 0.0 ? local_scale : 1.0;

	for (int axis = 0; axis < 3; axis++)
	{
		int32_t const camera = axis == 0 ? theCamera->x : axis == 1 ? theCamera->y : theCamera->z;

		trackFlyOffset[axis] = (int32_t)floor((double)threeCursor[axis] * scale + 0.5) - camera;
	}
}

static bool const trackMarkerGivenToTheGizmo = (host::MovableTrackEnd_UseMarker(&TrackMarkerAt, &TrackMarkerPut), true);

bool TrackPivotEditing()
{
	return trackEd.state == host::TrackState::PivotEdit;
}
host::TrackPose trackPose = {};
bool trackPlaying = false;
static ULONGLONG trackPlayTick = 0;
std::vector<host::TrackLine> trackPlayBase;   // the lines of the track as they were when the play began
bool trackPlayBaseWanted = false;
std::string trackEditWords;
int trackPromptSound = 0;
static int32_t const kTrackPrompt[] = { 0, kPromptTrackTime, kPromptTrackFlags, kPromptTrackSound, kPromptTrackDelete };   // host::TrackPrompt -> the prompt numbers of editor_actions.h (by name: cut 9 renumbered Turn End to 46, and the bare 41 here stayed behind)

size_t ScreenOfName(char const *name)
{
	for (size_t s = 0; s < host::kIntengScreenCount; s++)
	{
		if (strcmp(host::kIntengScreens[s].name, name) == 0)
		{
			return s;
		}
	}

	return host::kIntengScreenCount;
}

size_t ScreenOfTable(char const *table)
{
	for (size_t s = 0; s < host::kIntengScreenCount; s++)
	{
		if (strcmp(host::kIntengScreens[s].table, table) == 0)
		{
			return s;
		}
	}

	return host::kIntengScreenCount;
}

// Object Placement's Acoustic Mode (its menu page 7 in inteng): the screen "Acoustic" (reassess/object-placement.md AC-1 .. AC-9)
bool IsTheAcousticScreen(size_t screen)
{
	return screen < host::kIntengScreenCount && strcmp(host::kIntengScreens[screen].name, "Acoustic") == 0;
}

bool OnAcousticScreen()
{
	return IsTheAcousticScreen(barScreen);
}

bool OnTheTrackScreen()
{
	return barScreen < host::kIntengScreenCount && strcmp(host::kIntengScreens[barScreen].name, "Track Editing") == 0;
}

// TE-4 (FUN_004f09e0): while a track plays, inteng moves THE OBJECT along it every frame, so it is seen moving in the view, and leaves it where the play stopped (the track's end) until Stop
// track play (0x515) calls FUN_004f0da0, which puts it back at the current section's end. Ours: the play holds the object's live copy (level_view.h's shared "fly the real object"; in Track
// Editing it is already flying at the section's end, T-3c, and the play takes it over) at the game's track pose, the object's own turn kept unless the track turns it; at the track's end it
// stays there; Stop track play or leaving lets it go and TrackWorldLines puts it at the section's end again. Nothing is written to the level. The state line's trackplayed field says what the
// play did: "moves <n> from <x y z> to <x y z>" (the file's units: the first and the last place it was put at).
static bool trackPlayFlying = false;
static int32_t trackPlayOwnMatrix[9];
static int32_t trackPlayMoves = 0;
static int32_t trackPlayFirst[3] = { 0, 0, 0 }, trackPlayLast[3] = { 0, 0, 0 };

// the riders: the objects parented to the track object that plays (Set Parent, AvPx) are carried with it, for the time of the play, as the game carries them (avpx_parent.cpp Place): each
// a live copy beside the object's own (level_view.h's riders), put every frame at its stored place and turn from the object's pose by the game's own sums (ParentSums_CarriedPose). Nothing is written
// to the level, and every copy goes when the play stops or the screen is left (TrackStopPlaying). A rider that has a track of its own is not moved by it here (it stands where it is carried).
static int32_t trackPlayCarrierStartPlace[3] = { 0, 0, 0 };                        // where the playing object stands at its track's start (file units), and its turn (the game's 16.16): a rider on its own track is carried from there
static int32_t trackPlayCarrierStartMatrix[9] = { 65536, 0, 0, 0, 65536, 0, 0, 0, 65536 };
// A rider on its OWN track whose track plays at the level's start is played along it while its carrier plays, as the game does (a TrackPlayer of its own, stepped with the carrier's time), and
// carried by the carrier from there; the pose it is at now is kept beside it. Aligned with trackPlayRiders: a null player is a rider that stands at its own start pose
static std::vector<std::unique_ptr<host::TrackPlayer>> trackPlayRiderPlayers;
static std::vector<host::TrackPose> trackPlayRiderPoses;
static std::vector<host::ParentRider> trackPlayRiders;   // the ones whose copies are up, in the order of LevelView_RiderPutMatrix's index

// what the play says of its riders goes to the editor's log and, for a harness run (tests/tours/track-riders.tour reads it), to the line the harness reads
static void TrackRidersSay(std::string const &words)
{
	LogString(words);
	printf("AVP_OpenInteng: %s\n", words.c_str());
	fflush(stdout);
}

static unsigned trackPlayChangesAtStart = 0;
static bool trackPlayLevelTouched = false;   // the level's edit count moved while the play ran (asked each frame of the play; Stop Track Edit's own write comes after the last frame)   // the level's own count of edits when the riders came up: a play writes nothing, so it is the same when they go

static void TrackPlayBeginRiders()
{
	// a second Play while one runs: the copies that are up stay, and are put at the pose from the start again by the caller (never a second set on top of the first)
	// the copies that are up, not this file's list of them, say whether a play is on: a level opened again lets the copies go (LevelView_Close) and leaves the list
	if (LevelView_RiderCount() > 0)
	{
		TrackRidersSay("Play Track: a play is on already, so its " + std::to_string(LevelView_RiderCount()) + " rider copies stay and are put at the start again");
		return;
	}

	trackPlayRiders.clear();
	trackPlayRiderPlayers.clear();
	trackPlayRiderPoses.clear();

	OpenLevelFile *const open = LevelObjects_OpenForEdit();

	trackPlayChangesAtStart = open ? open->Changes() : 0;
	trackPlayLevelTouched = false;

	std::string told;

	size_t more = 0;

	for (host::ParentRider const &rider : host::Parents_RidersOf(LevelObjects_OpenForEdit(), trackEd.id, kLevelViewMostRiders, &more))
	{
		bool const begun = LevelView_RiderBegin(rider.id);

		// a rider that has riders of its own (a chain): the game carries those too; here they are not, and the words say so
		size_t ownMore = 0;
		bool const hasOwn = begun && (!host::Parents_RidersOf(LevelObjects_OpenForEdit(), rider.id, 1, &ownMore).empty() || ownMore > 0);

		told += (told.empty() ? "" : ", ") + rider.name + (begun ? std::string(" carried") + (rider.ownMotion ? (rider.ownPlaysAtStart ? " and played on its own track" : " (its own track does not play at start)") : "") + (hasOwn ? " (its own riders are not carried)" : "") : std::string(" not drawn (") + LevelView_RiderRefused() + ")");

		if (begun)
		{
			extern double local_scale;

			trackPlayRiders.push_back(rider);
			trackPlayRiderPlayers.emplace_back();
			trackPlayRiderPoses.emplace_back();

			if (rider.ownMotion && rider.ownPlaysAtStart)
			{
				std::unique_ptr<host::TrackPlayer> player(new host::TrackPlayer());

				if (player->Start(rider.ownTrack, local_scale > 0.0 ? local_scale : 1.0, &trackPlayRiderPoses.back()))
				{
					trackPlayRiderPlayers.back() = std::move(player);
				}
			}
		}
	}

	if (more > 0)
	{
		told += ", and " + std::to_string(more) + " more not drawn (the most riders is " + std::to_string(kLevelViewMostRiders) + ")";
	}

	TrackRidersSay("Play Track: riders of the playing object: " + (told.empty() ? std::string("none") : told) + (trackPlayRiders.empty() ? std::string() : " (" + std::to_string(LevelView_RiderCount()) + " copies up)"));
}

static void TrackPlayPutRiders()
{
	extern double local_scale;

	for (size_t k = 0; k < trackPlayRiders.size() && k < LevelView_RiderCount(); k++)
	{
		int32_t world[3], matrix[9];

		if (trackPlayRiders[k].ownMotion)
		{
			// a rider on its own track keeps its own motion: carried from where its carrier stood at the start, as the game does; played along its own track when that plays at the start, else at its start pose
			host::TrackPose const &own = trackPlayRiderPoses[k];

			if (k < trackPlayRiderPlayers.size() && trackPlayRiderPlayers[k])
			{
				if (host::ParentSums_TrackRiderPoseNow(trackPlayCarrierStartPlace, trackPlayCarrierStartMatrix, trackPose.world, trackPose.turned ? trackPose.matrix : trackPlayOwnMatrix, own.world,
					own.turned ? own.matrix : trackPlayRiders[k].ownMatrix, local_scale > 0.0 ? local_scale : 1.0, world, matrix))
				{
					LevelView_RiderPutMatrix(k, world, matrix);
				}

				continue;
			}

			if (host::ParentSums_TrackRiderPose(trackPlayCarrierStartPlace, trackPlayCarrierStartMatrix, trackPose.world, trackPose.turned ? trackPose.matrix : trackPlayOwnMatrix, trackPlayRiders[k].ownPlace, trackPlayRiders[k].ownMatrix,
				local_scale > 0.0 ? local_scale : 1.0, world, matrix))
			{
				LevelView_RiderPutMatrix(k, world, matrix);
			}

			continue;
		}

		if (host::ParentSums_CarriedPose(trackPose.world, trackPose.turned ? trackPose.matrix : trackPlayOwnMatrix, trackPlayRiders[k].place, trackPlayRiders[k].turn, local_scale > 0.0 ? local_scale : 1.0, world, matrix))
		{
			LevelView_RiderPutMatrix(k, world, matrix);
		}
	}
}

static void TrackPlayPutCopy()
{
	if (trackPlayFlying)
	{
		LevelView_FlyPutMatrix(trackPose.world, trackPose.turned ? trackPose.matrix : trackPlayOwnMatrix);
		TrackPlayPutRiders();

		if (trackPlayMoves == 0)
		{
			memcpy(trackPlayFirst, trackPose.place, sizeof(trackPlayFirst));
		}

		memcpy(trackPlayLast, trackPose.place, sizeof(trackPlayLast));
		trackPlayMoves += trackPlayMoves < 0x7fffffff ? 1 : 0;
	}
}

static void TrackStopPlaying()
{
	if (trackPlaying)
	{
		host::TrackPlay_Stop();
		trackPlaying = false;
	}

	if (trackPlayFlying)
	{
		LevelView_FlyEnd();
		trackPlayFlying = false;
	}

	if (LevelView_RiderCount() > 0)
	{
		size_t const taken = LevelView_RiderCount();
		OpenLevelFile *const open = LevelObjects_OpenForEdit();
		unsigned const changesNow = open ? open->Changes() : 0;

		LevelView_RiderEnd();
		trackPlayRiders.clear();
		trackPlayRiderPlayers.clear();
		trackPlayRiderPoses.clear();
		TrackRidersSay("Play Track: " + std::to_string(taken) + " rider copies taken away; the level's edit count was " + std::to_string(trackPlayChangesAtStart) + " when they came up and " + std::to_string(changesNow) +
			" now (" + (trackPlayLevelTouched ? "THE LEVEL CHANGED DURING THE PLAY" : "nothing written to the level during the play") + ")");
	}

	LevelView_RiderEnd();
	trackPlayRiders.clear();
	trackPlayRiderPlayers.clear();
	trackPlayRiderPoses.clear();
}

// THE LEVEL GOES UNDER A PLAY (a level opened again, or closed): ONE PLACE stops everything the screen has running on the level, before the view lets go of anything and before the memory pool
// is cleared (LevelView_OnClose): the play, its sounds, every rider copy and every rider's own player. The editor's own close paths already let the DEFAULT play go first (LetGoOfTheLevelsSounds,
// editor_main.cpp, before LevelView_Close and before LevelView_ShowFile), and a run with a sound set on the track and the level opened again mid-play showed no crash (that a sound was loaded in it was not shown); this does not repair a bug that was seen. It makes the stop
// certain for the parts that call knows nothing of (the riders' players, the copies) and for a close that does not come through it, and says so in the log. Whether a rider's player stepped on a gone
// level before this was NOT seen in any run. A play that has ended (the track ran out) but still holds its copies is let go the same way, and the line then says the play had ended
static void TrackPlayLevelGone()
{
	if (!trackPlaying && !trackPlayFlying && LevelView_RiderCount() == 0 && trackPlayRiders.empty())
	{
		return;
	}

	bool const wasPlaying = trackPlaying || trackPlayFlying;
	size_t const copies = LevelView_RiderCount();

	TrackStopPlaying();
	TrackRidersSay(wasPlaying ? std::string("Play Track: the level was opened again or closed during the play: the play was stopped") + (copies > 0 ? " (" + std::to_string(copies) + " rider copies let go with it)" : std::string()) :
									"Play Track: the level was opened again or closed after the play had ended: " + std::to_string(copies) + " rider copies let go");
	trackEditWords = wasPlaying ? "Play Track: the level was opened again or closed, so its play was stopped" : "Play Track: the level was opened again or closed, so what the play had left was let go";
	statusWords = trackEditWords.c_str();
}

static bool const trackPlayHookGiven = LevelView_OnClose(&TrackPlayLevelGone);
// A refused hook (the view's list is full) means nothing would stop this screen's play when the level goes: so no play is started, and the screen says why (Play Track's start, below)

void ShowTheScreen(size_t screen)
{
	if (screen < host::kIntengScreenCount && screen != barScreen)
	{
		size_t const was = barScreen;

		barScreen = screen;
		OnScreenChanged(was, screen);

		// TE-F1: a screen with a first page of its own (Track Editing's page 2, where a pasted track is edited) starts on it, as ChangeTheScreen starts every screen on its first
		if (FirstPageOf(screen) != 0)
		{
			EditorBar_SetPage(FirstPageOf(screen));
		}

		if (strcmp(host::kIntengScreens[screen].name, "Strategy Data") == 0)
		{
			StrategyCleanNow();   // FUN_00522ab0 0x522ae2: DAT_00914950 = 0 on entry (Object Placement's Tab: FUN_00524ce0) (W-3)
		}

		if (!LoadTheMenus())
		{
			LogString("menus: the bar of screen " + std::to_string(barScreen) + " couldn't be made, so the editor closed");
			running = false;
			bRunning = false;
		}
	}
}

// What the command did, shown and done: the status line, the level's list, the 3D cursor, a prompt, the play, the way back to Object Placement
static void TrackEditApply(host::TrackAction const &a)
{
	trackEditWords = a.words;
	statusWords = trackEditWords.c_str();

	if (a.stopPlay)
	{
		TrackStopPlaying();
	}

	if (a.markerTurnTaken && theCamera)
	{
		trackFlyBase[0] = theCamera->turn;   // the marker's turn is the section's now: counted again from here
		trackFlyBase[1] = theCamera->look;
		trackFlyBase[2] = theCamera->roll;

		// ... and its place: the carry from where the marker is now (CAM-4: a swing about the pivot is in the place, not in the camera's offset)
		double const scale = local_scale > 0.0 ? local_scale : 1.0;
		int32_t const *const at = a.cursorSet ? a.cursor : threeCursor;

		trackFlyOffset[0] = (int32_t)floor((double)at[0] * scale + 0.5) - theCamera->x;
		trackFlyOffset[1] = (int32_t)floor((double)at[1] * scale + 0.5) - theCamera->y;
		trackFlyOffset[2] = (int32_t)floor((double)at[2] * scale + 0.5) - theCamera->z;
	}

	if (a.changed)
	{
		trackDirty = true;
		LoadTheObjectListAgain();
		ShowTheSelected(host::Selection_Get());
	}

	if (a.cursorSet)
	{
		for (int axis = 0; axis < 3; axis++)
		{
			threeCursor[axis] = a.cursor[axis];
		}
	}

	if (trackEd.state != host::TrackState::Off)
	{
		trackSection = (int32_t)trackEd.current;
		trackDirty = true;
	}

	// Edit Pivot Point: FUN_004f3770 turns the split screen off first (0x4f37aa), then makes the three views
	if (trackEd.state == host::TrackState::PivotEdit && placementSplit)
	{
		placementSplit = false;
		splitCentreOn = false;
	}

	if (a.startPlay && !trackPlayHookGiven)
	{
		// the view has no room for this screen's close hook: a play started now would not be stopped when the level goes, so none is started
		trackEditWords = "Play Track: not started: the view has no room for the play's close hook (level_view.h kLevelViewMostCloseHooks)";
		statusWords = trackEditWords.c_str();
		TrackRidersSay(trackEditWords);
		host::TrackEdit_PlayEnded(&trackEd);
	}

	if (a.startPlay && trackPlayHookGiven)
	{
		extern double local_scale;

		host::TrackPlay_UseLevelScale(local_scale > 0.0 ? local_scale : 1.0);
		host::TrackPlay_UseSoundDirectory(host::TrackLevelSoundDirectory(LevelObjects_OpenForEdit()));
		host::TrackPlay_UseSilence(host::SoundSwitch_Silent(editorHiddenRun, editorSoundOn));
		trackPlaying = host::TrackPlay_Start(a.playData, local_scale > 0.0 ? local_scale : 1.0, &trackPose, &a.playSounds);
		host::TrackPlay_PoseAtStart(a.playData, trackPlayCarrierStartPlace, trackPlayCarrierStartMatrix);   // riders on their own track are carried from here
		trackPlayTick = GetTickCount64();
		trackPlayBaseWanted = true;
		trackDirty = true;

		// TE-4: the object itself is seen moving: the play holds its live copy (Track Editing's own one at the section's end, taken over, or a new one), put at the pose from the start
		trackPlayMoves = 0;

		if (trackPlaying && !trackPlayFlying && !PlacementFlyHoldsTheCopy())
		{
			bool const begun = !LevelView_FlyActive() && LevelView_FlyBegin(trackEd.id);

			trackPlayFlying = LevelView_FlyActive() && LevelView_FlyMatrix(trackPlayOwnMatrix);

			if (trackPlayFlying)
			{
				TrackPlayBeginRiders();
				TrackPlayPutCopy();
			}
			else if (begun)
			{
				LevelView_FlyEnd();
			}
		}

		if (!trackPlaying)
		{
			trackEditWords = "Play Track: the game's track code could not start this track";
			statusWords = trackEditWords.c_str();
			host::TrackEdit_PlayEnded(&trackEd);
		}
	}

	if (a.prompt == host::TrackPrompt::TrackFlags)
	{
		// Track Properties (FUN_004f4090): a 400 x 200 form, four check boxes at (0x10, 0x28 + 0x14 x n) with their words at (0x20, ...), Ok at (100, 0xa0) and Cancel at (200, 0xa0), ticked as the track's flags are.
		// AVPX'S FIFTH BOX (the owner's, 2026-12-02; avpx_riders.h): on a track object AvPx can carry riders on, "Carries riders (AvPx)" under inteng's four, in the next row (0x78, clear of
		// Ok at 0xa0); letter R in the answer. Every other object gets inteng's four only.
		static char const *const labels[5] = { "Loop Track", "Loop back and forth", "Playing at start", "Use Track Smoothing", "Carries riders (AvPx)" };
		static char const letters[5] = { 'L', 'B', 'P', 'S', 'R' };
		int const boxes = a.ridersOffered ? 5 : 4;
		host::DialogFormSpec spec;

		spec.title = "Track Properties";
		spec.width = 400;
		spec.height = 200;

		for (int i = 0; i < boxes; i++)
		{
			host::DialogWidget check, words;

			check.type = host::DialogWidgetType::Check;
			check.box = host::DialogRect{ 0x10, 0x28 + 0x14 * i - 0x0, 12, 12 };
			check.checked = a.promptDefault.find(letters[i]) != std::string::npos;
			check.text = labels[i];
			words.type = host::DialogWidgetType::Label;
			words.box = host::DialogRect{ 0x20, 0x28 + 0x14 * i, 200, 0x12 };
			words.text = labels[i];
			spec.widgets.push_back(check);
			spec.widgets.push_back(words);
		}

		host::DialogWidget ok, cancel;

		ok.type = host::DialogWidgetType::Button;
		ok.box = host::DialogRect{ 100, 0xa0, 0x32, 0x10 };
		ok.text = "Ok";
		ok.answer = host::kDialogOk;
		cancel.type = host::DialogWidgetType::Button;
		cancel.box = host::DialogRect{ 200, 0xa0, 0x32, 0x10 };
		cancel.text = "Cancel";
		cancel.answer = host::kDialogEscape;
		spec.widgets.push_back(ok);
		spec.widgets.push_back(cancel);

		trackPromptSound = a.soundIndex;
		host::Dialogs_Form(spec, [](int32_t answer, std::vector<host::DialogWidget> const &widgets)
		{
			if (answer != host::kDialogOk)
			{
				Answer("Cancelled");
				return;
			}

			std::string typed;
			int box = 0;

			for (host::DialogWidget const &w : widgets)
			{
				if (w.type == host::DialogWidgetType::Check && box < 5)
				{
					typed += w.checked ? std::string(1, "LBPSR"[box]) : std::string();   // R: Carries riders (AvPx), the fifth box when it is there
					box++;
				}
			}

			auto const apply = [typed]()
			{
				promptFor = kPromptTrackFlags;
				promptText = typed.empty() ? std::string("0") : typed;
				RunThePrompt();
			};

			// #161 (avpx_only_notice.h): Ok with "Carries riders (AvPx)" ticked shows its AvPx-only notice first, the first time in this run, and the flags
			// are written when it is closed (one window at a time: the notice can't open over this one)
			if (typed.find('R') != std::string::npos)
			{
				host::AvpxOnlyNotice_Then(host::AvpxOnlyTool::CarriesRiders, apply);
			}
			else
			{
				apply();
			}
		});
	}
	else if (a.prompt == host::TrackPrompt::Sound)
	{
		// Sound / Start Sound / End Sound > Edit: inteng's FUN_004f2bf0, edobtype's Sound Edit window, the one the placed sounds and the particle generators open. In: the name; the two ranges in
		// inteng's units (the file's x 100 x the scale: FUN_004f2af0 0x4f2b41; a new sound's 500000 / 1000000 as FUN_004f2a60 made them) x 1e-5 m; pitch x 0.0078125; volume x 100 x 0.007874016 %;
		// Sound Loops the only live box (mask 2), ticked when the sound's bit 0 is set. Back after OK OR Cancel alike (not Cancel on a new sound: TB-T1 below): the four numbers through __ftol, bit 0 = Sound Loops, and the ranges into the
		// file's units as the save makes them (FUN_004f1300 0x4f17bd: ftol(mem / unit)). (Until 2026-11-17 a gray form of our own, track-edit-facts.md named deviation 3; T-1 of
		// reassess/track-editing-closeout-vasquez.md.)
		OpenLevelFile *const open = LevelObjects_OpenForEdit();
		double const unit = 100.0 * (local_scale > 0.0 ? local_scale : 1.0);
		auto const ftol = [](double v) { return !(v == v) ? 0 : (v >= 2147483647.0 ? 2147483647 : (v <= -2147483648.0 ? (int32_t)-2147483647 - 1 : (int32_t)v)); };
		host::TrackSound const sound = a.sound;
		uint32_t const memInner = a.soundNew ? 500000u : (uint32_t)ftol((double)sound.innerRange * unit);
		uint32_t const memOuter = a.soundNew ? 1000000u : (uint32_t)ftol((double)sound.outerRange * unit);
		host::SoundEditRecord const record = host::SoundEdit_IndexedRecord(sound.wav, memInner, memOuter, sound.pitch, sound.maxVolume, sound.flags, true);
		std::string const soundDirectory = host::TrackLevelSoundDirectory(open);
		std::string const folder = host::TrackLevelSoundFolder(theGameFolder, soundDirectory);   // the system's own separators (track_edit.h)
		int const index = a.soundIndex;

		trackPromptSound = index;
		SoundEditWindowOpen(record, folder, soundDirectory, [sound, index, unit, ftol, isNew = a.soundNew](host::SoundEditRecord const &back, bool ok)
		{
			// INTENG BUG TB-T1, FIXED (Bishop's ruling 11-17, track-editing-closeout-vasquez.md): inteng makes the new sound (FUN_004f2a60) before the window and keeps it on Cancel too, so
			// Edit + Cancel on a missing sound left a "Not Set" sound in the level (the game finds no wav of that name and plays nothing). Ours: Cancel on a sound this Edit made adds
			// nothing; OK on it, and OK or Cancel on a sound the track had, are inteng's
			if (isNew && !ok)
			{
				return;
			}

			host::TrackSound now = sound;
			int32_t inner = 0, outer = 0, pitch = 0, volume = 0, flags = 0;

			host::SoundEdit_IndexedBack(back, sound.flags, &inner, &outer, &pitch, &volume, &flags);
			now.wav = back.name;
			now.innerRange = (uint32_t)ftol((double)(uint32_t)inner / unit);
			now.outerRange = (uint32_t)ftol((double)(uint32_t)outer / unit);
			now.pitch = pitch;
			now.maxVolume = volume;
			now.flags = flags;

			host::TrackAction action;

			host::TrackEdit_SetSound(LevelObjects_OpenForEdit(), &trackEd, index, now, &action);
			TrackEditApply(action);
		});
	}
	else if (a.prompt == host::TrackPrompt::SectionTime)
	{
		// inteng asks it with its text dialog (FUN_00474bc0, "Time for section" 0x5e9340): the seconds, Ok / Cancel
		trackPromptSound = a.soundIndex;
		TextAs(kPromptTrackTime, "Time for section :", a.promptDefault);
	}
	else if (a.prompt == host::TrackPrompt::DeleteTrack)
	{
		// inteng asks Yes / No (FUN_00474a40)
		DialogConfirm("Delete this track?", [](bool yes)
		{
			if (yes)
			{
				promptFor = kPromptTrackDelete;
				promptText = "yes";
				RunThePrompt();
			}
		});
	}
	else if (a.prompt != host::TrackPrompt::None)
	{
		trackPromptSound = a.soundIndex;
		memset(keyDown, 0, sizeof(keyDown));
		promptFor = kTrackPrompt[(int)a.prompt];
		promptText = a.promptDefault;
	}

	if (a.leave)
	{
		TrackStopPlaying();
		ShowTheScreen(ScreenOfTable("0x5e51b8"));
	}
}

static OpenLevelFile *TrackLevel()
{
	extern double local_scale;

	host::TrackPlay_UseLevelScale(local_scale > 0.0 ? local_scale : 1.0);
	return LevelObjects_OpenForEdit();
}

// A Track Editing item (inteng's command number): what it does is track_editor.cpp's switch of FUN_004d9af0
void TrackEditCommand(int32_t command)
{
	OpenLevelFile *const open = TrackLevel();

	if (!open)
	{
		statusWords = "No level is held to work on";
		return;
	}

	host::TrackAction action;
	bool const pivotBefore = trackEd.state == host::TrackState::PivotEdit;

	host::TrackEdit_Command(open, &trackEd, command, threeCursor, &action);

	// Edit Pivot Point's start (FUN_004f3770: flies the object when it is not flying, then FUN_004704d0(10) at 0x4f3792; camera-saved-vasquez.md CS-18)
	if (!pivotBefore && trackEd.state == host::TrackState::PivotEdit)
	{
		CameraPositionSaved(10);
	}

	TrackEditApply(action);
}

// SHIFT+T, "Updating track positions" (inteng's FUN_004efd50, object-placement.md OP-83, T-2 of reassess/track-editing-closeout-vasquez.md; Vasquez 11-17): on Object Placement, sound placement and
// Track Editing alike (the key test 0x4dd0cd-0x4dd0e1 comes after FUN_004d9af0's state switch, so every state takes it). inteng's message box first (FUN_00474030 "Updating track positions"
// 0x5e9324 shown by FUN_0057c800(100, 100): Ok), then every object holding a track has it re-based onto where the object is now and written, in the list's order (track_editor.h
// TrackEdit_UpdatePositions); a track being edited is written first and Track Editing ends (INTENG BUG TB-T2, FIXED: inteng stays on Track Editing with no track)
void UpdateTrackPositions()
{
	DialogMessage("Updating track positions", []()
	{
		OpenLevelFile *const open = TrackLevel();

		if (!open)
		{
			statusWords = "No level is held to work on";
			return;
		}

		host::TrackAction action;

		host::TrackEdit_UpdatePositions(open, &trackEd, &action);
		TrackEditApply(action);
	});
}

// The screen "Track Editing" was chosen (Object Placement's Edit Track, 0x36): the selected object's track is loaded. Gives back false (the screen stays where it was) when it cannot.
bool TrackEditEnter(bool followTheObject)
{
	OpenLevelFile *const open = TrackLevel();
	host::Selected const selected = host::Selection_Get();

	if (!open || selected.kind != host::SelectedKind::Object)
	{
		statusWords = "Edit Track: select an object first (click it, or choose it in the object list)";
		return false;
	}

	host::TrackAction action;

	if (!host::TrackEdit_Enter(open, selected.objectId, &trackEd, &action, followTheObject))
	{
		trackEditWords = action.words;
		statusWords = trackEditWords.c_str();
		return false;
	}

	trackSection = 0;

	TrackEditApply(action);
	return true;
}

// Paste Track: the pasted track is the one being edited (the Track Edit screen, state 2), as inteng shows it after FUN_004f3330
static void TrackEditAfterPaste(char const *what, bool followTheObject)
{
	if (TrackEditEnter(followTheObject))
	{
		ShowTheScreen(ScreenOfName("Track Editing"));
		trackEditWords = std::string(what) + ": " + trackEditWords;
		statusWords = trackEditWords.c_str();
	}
}

// The Track Edit screen is left some other way than Stop Track Edit (Back to Construction, the Screens menu): the editing stops as Stop Track Edit does, and the screen change asks for this FIRST, before
// anything of it has run. TRUE when the editing is over (the track written, or nothing to write); FALSE when the game's loader refused the write: the unit's own contract (track_editor.cpp LetTheTrackGo) is that
// the editing goes on and the track in memory is kept, so the state stays as the unit left it, the words say why, and the screen change is given up. A track held with no level open can be written
// nowhere: it is let go, and the words say so. Nothing here sets the state to Off: only the unit's own command does
bool TrackEditLeftByOtherWay()
{
	if (trackEd.state == host::TrackState::Off)
	{
		return true;
	}

	OpenLevelFile *const open = TrackLevel();
	host::TrackAction action;

	if (!open)
	{
		TrackStopPlaying();
		trackEd = host::TrackEditor();
		trackEditWords = "Track Editing was left with no level open: the track being edited could not be written and is let go";
		statusWords = trackEditWords.c_str();
		return true;
	}

	// the pivot point's own edit takes no Stop Track Edit (track_editor.cpp OnPage): it is ended by its own item first, which stores the pivot, then the track is written. A pivot that item refuses (outside the
	// level, or its store refused) leaves the edit as it was: its words are the answer, and the track's write is not asked (it is not on that page)
	bool pivotWritten = false;

	if (trackEd.state == host::TrackState::PivotEdit)
	{
		host::TrackEdit_Command(open, &trackEd, 0x51e, threeCursor, &action);
		pivotWritten = action.changed;

		if (trackEd.state == host::TrackState::PivotEdit)
		{
			trackEditWords = action.words;
			statusWords = trackEditWords.c_str();
			return false;
		}

		action.changed = false;
	}

	host::TrackEdit_Command(open, &trackEd, 0x51c, threeCursor, &action);

	// what either write changed in the level stands, a refused track write or not: the list is read again. A refused leave goes on with the play (it is still flying); a leave that ends the editing stops the
	// play first (its flying copy and riders end in the view), and only then is the list read and the selection shown
	if (trackEd.state != host::TrackState::Off)
	{
		if (pivotWritten || action.changed)
		{
			trackDirty = true;
			LoadTheObjectListAgain();
			ShowTheSelected(host::Selection_Get());
		}

		trackEditWords = action.words;
		statusWords = trackEditWords.c_str();
		return false;
	}

	TrackStopPlaying();

	if (pivotWritten || action.changed)
	{
		trackDirty = true;
		LoadTheObjectListAgain();
		ShowTheSelected(host::Selection_Get());
	}

	return true;
}

// WHAT TRACK EDITING HOLDS FOR THE WINDOW'S CLOSE (level_holders.h): the track being edited is in memory only (trackEd.working) until Stop Track Edit writes it, so the
// close asks for it. Its write is Stop Track Edit itself (the item 0x51c, run as the bar's pick runs it), never a second way to write a track: a track the game's loader
// refuses keeps the editing on (LetTheTrackGo), and its words say why, so the editor stays open with the track still there. The pivot point's own edit takes no Stop
// Track Edit (track_editor.cpp OnPage): it is ended first, by its own items, and the close says so
// It holds whenever a track is open for editing, changed or not: the editor keeps no mark of the track in memory being changed since Edit Track loaded it (a
// TrackAction's changed is the level's bytes, per command), and Stop Track Edit writes it either way, so the close names it whenever editing is on
host::LevelHolder TrackEditing_Holder()
{
	host::LevelHolder row;

	row.who = "Track Editing";
	row.holds = [](std::string *what)
	{
		if (trackEd.state == host::TrackState::Off)
		{
			return false;
		}

		if (what)
		{
			*what = "the track you are editing";
		}

		return true;
	};
	row.write = [](host::LevelHolderDone const &then)
	{
		if (trackEd.state == host::TrackState::PivotEdit)
		{
			then(false, "Track Editing: the pivot point is being edited; end that edit first, then close the editor");
			return;
		}

		TrackEditCommand(0x51c);

		bool const stopped = trackEd.state == host::TrackState::Off;

		then(stopped, stopped ? std::string() : trackEditWords.empty() ? std::string("Stop Track Edit did not end the editing") : trackEditWords);
	};

	return row;
}

// The prompts of the track items: Enter
void RunTrackPrompt(int32_t kind, std::string const &typed)
{
	OpenLevelFile *const open = TrackLevel();
	host::TrackAction action;

	if (!open)
	{
		statusWords = "No level is held to work on";
		return;
	}

	if (kind == kTrackPrompt[(int)host::TrackPrompt::SectionTime])
	{
		host::TrackEdit_AnswerTime(open, &trackEd, typed, &action);
	}
	else if (kind == kTrackPrompt[(int)host::TrackPrompt::TrackFlags])
	{
		host::TrackEdit_AnswerFlags(open, &trackEd, typed, &action);
	}
	else if (kind == kTrackPrompt[(int)host::TrackPrompt::Sound])
	{
		host::TrackEdit_AnswerSound(open, &trackEd, trackPromptSound, typed, &action);
	}
	else
	{
		host::TrackEdit_AnswerDelete(open, &trackEd, typed, &action);
	}

	TrackEditApply(action);
}

// Each frame: a playing track is moved by the game's Update_Track_Position (frame time in 16.16 seconds, at most a quarter of a second so a slow frame does not skip a section)
// The track in the 3D view (inteng shows it in states 2 to 4 as the two marker objects and the track's other markers in the world): every section as dim lines, the current section's start and end as crosses with the line
// between (TrackView_Section, the same lines as the three views), the end marker (the 3D cursor) as a cross while the end is edited, and the object's place as a cross while the track plays. The track's numbers are the
// file's units, the world's are those times local_scale. Made again only when something it shows changed. (Added 2026-11-15 by Melanikus (Frost).)
// The track the screen draws: the one in memory while it is edited (the level's bytes keep the old one until Stop Track Edit), else the level's
host::TrackEditResult TrackClipNow(OpenLevelFile *open, uint8_t const *id, host::TrackClip *clip)
{
	if (host::TrackEdit_WorkingClip(trackEd, id, clip))
	{
		return host::TrackEditResult::Done;
	}

	return host::TrackCopy(open, id, clip);
}


// The harness's tracklines field (TrackPlayFrame): what TrackWorldLines last gave the 3D view, "lines <n> sum <x> <y> <z>" (added 2026-12-17, so a scene can see the lines move)
static std::string trackLinesWords;

// The object itself is shown at the current section's end (FUN_004f0da0): in the editing's states but the end edit (where it is the flying marker) and the play (T-3c)
static bool TrackObjectAtEndWanted()
{
	return OnTheTrackScreen() && trackEd.working && trackEd.current < trackEd.working->track.sections.size() &&
		(trackEd.state == host::TrackState::Loaded || trackEd.state == host::TrackState::PivotEdit) && !PlacementFlyHoldsTheCopy() && !trackPlayFlying;   // (the play holds it: TE-4)
}

// THE MOUSE GIZMO'S DRAG of the current section's end, drawn as it goes. Added 2026-12-17 for AVP_OpenInteng; reported on oi-fixes-1217, in Track Editing and in Edit Section
// End Position: "I mov the gizmo, let go and object then follows". The drag writes the end (or, in the end edit, the marker) only when it is let go, and the object was put
// only from what the track and the marker held, so it stood still through the drag. Where the drag has the end now (movable_live.h), the file's units, and its turn; the
// release puts the end, or the marker, at this very place and turn, so nothing jumps when the button is let go. false when no drag of this end is going on.
static bool TrackEndDragged(host::MovablePose *pose)
{
	return trackEd.working && trackEd.current < trackEd.working->track.sections.size() && host::MovableLive_PoseOfTrackEnd(trackEd.id, trackEd.current, pose);
}

// ...and the TRACK'S OWN LINES with it, in plain Track Editing (added 2026-12-17, the same report: the object went with the drag, the section's end cross and its line
// still waited for the release). The track as the release will leave it: a COPY of the track held, with the dragged end put the way the release puts it
// (TrackEdit_SetSectionEnd), so the lines drawn from it are the very lines the release shows. The held track is never touched. false when no drag of the current end is
// going on in plain Track Editing, or the track's own checks refuse the place (the lines then show the track as held, as the release would keep it). In the end edit a
// move puts the marker, not the track, and the marker's own cross and axes go with the drag (below); a turn there is the end's at the release (on kens-co-op's switch 1
// the lines were the same after it: acceptance-track-gizmo-drag-live).
static bool TrackDraggedClip(uint8_t const *objectId, host::TrackClip *clip)
{
	host::MovablePose dragged;

	if (trackEd.state != host::TrackState::Loaded || !TrackEndDragged(&dragged))
	{
		return false;
	}

	host::TrackEditor asReleased = trackEd;

	asReleased.working = std::make_shared<host::TrackLoaded>(*trackEd.working);
	return host::TrackEdit_SetSectionEnd(&asReleased, trackEd.current, dragged.place, dragged.turn) && host::TrackEdit_WorkingClip(asReleased, objectId, clip);
}

void TrackWorldLines()
{
	// THE END MARKER IS THE REAL OBJECT (inteng's end edit works with the object itself, flown with F: FUN_004dd280, 0x4dc9a6): while the end is edited it is drawn at the marker's place and turn, live
	{
		bool const flyWanted = OnTheTrackScreen() && trackEd.state == host::TrackState::EndEdit && trackEd.working && trackEd.current < trackEd.working->track.sections.size();

		if (flyWanted && !LevelView_FlyActive())
		{
			LevelView_FlyBegin(trackEd.id);
		}

		if (flyWanted && LevelView_FlyActive() && !TrackMarkerSnapping())   // (while V snaps the marker, the snap puts the live copy)
		{
			// in the middle of the gizmo's drag: where the drag has the marker (TrackEndDragged); else the marker itself
			host::MovablePose dragged;
			bool const isDragged = TrackEndDragged(&dragged);
			int32_t const *const marker = isDragged ? dragged.place : threeCursor;
			double const flyScale = local_scale > 0.0 ? local_scale : 1.0;
			int32_t const world[3] = { (int32_t)floor((double)marker[0] * flyScale + 0.5), (int32_t)floor((double)marker[1] * flyScale + 0.5), (int32_t)floor((double)marker[2] * flyScale + 0.5) };
			float turned[4], base[4];

			if (isDragged)
			{
				LevelView_FlyPut(world, dragged.turn);
			}
			// turned from the marker's base: the section's end turn, or the start's after Jump To Start (T-3a)
			else if (host::TrackEdit_MarkerBase(trackEd, base) && host::TrackPlay_TurnedBy(base, trackEd.markerTurn[0], trackEd.markerTurn[1], trackEd.markerTurn[2], turned))
			{
				LevelView_FlyPut(world, turned);
			}
		}
		else if (!flyWanted && LevelView_FlyActive() && !PlacementFlyHoldsTheCopy() && !GizmoScreen_HoldsTheCopy() && !TrackObjectAtEndWanted() && !trackPlayFlying)   // (Object Placement's F holds the copy itself; the play holds it: TE-4; a gizmo drag holds it: the owner 11-19, "the object doesn't move with it")
		{
			LevelView_FlyEnd();
		}
	}

	// INTENG'S TWO OBJECTS OF THE CURRENT SECTION (T-3c of reassess/track-editing-closeout-vasquez.md; Bishop's ruling (b): our lines and crosses below stay, a named addition): FUN_004f0da0 puts
	// the OBJECT itself at the current section's END (place +0x28..0x30, matrix +0x58) and the START MARKER, a copy of the object made when the track was loaded (FUN_004b2590 in FUN_004eff90), at
	// its START (+0x1c..0x24, +0x34), at every section change, in every state of the editing; O moves the start marker out of sight (0x4dc8d7). While the end is edited the object is the marker
	// above; while the track plays, and after its end until Stop track play, the play holds it at the game's track pose (TE-4, TrackPlayPutCopy; it was a cross only, fixed 11-18).
	{
		bool const editing = OnTheTrackScreen() && trackEd.state != host::TrackState::Off && trackEd.working && trackEd.current < trackEd.working->track.sections.size();
		double const scale = local_scale > 0.0 ? local_scale : 1.0;
		auto const world = [scale](int32_t const file[3], int32_t out[3])
		{
			for (int axis = 0; axis < 3; axis++)
			{
				out[axis] = (int32_t)floor((double)file[axis] * scale + 0.5);
			}
		};

		// the two poses are worked out again only when the track, the section or the state changed, or a copy was just made (each takes the game's track code twice)
		static std::vector<uint8_t> lastTrack;
		static size_t lastSection = ~(size_t)0;
		static int lastState = -1;
		std::vector<uint8_t> trackNow;

		if (editing)
		{
			host::TrackData_Bytes(trackEd.working->track, &trackNow);
		}

		bool const same = editing && trackNow == lastTrack && lastSection == trackEd.current && lastState == (int)trackEd.state;

		lastTrack = trackNow;
		lastSection = trackEd.current;
		lastState = editing ? (int)trackEd.state : -1;

		// the last frame put the object where a gizmo drag had it: it is put from the track again once the drag is over (a drag given up with Esc leaves the track as it was,
		// so the track alone would not say so)
		static bool lastDragged = false;

		if (TrackObjectAtEndWanted())
		{
			bool const begun = !LevelView_FlyActive() && LevelView_FlyBegin(trackEd.id);
			host::MovablePose dragged;

			// in the middle of the gizmo's drag: where the drag has the end (TrackEndDragged), every frame
			if (TrackEndDragged(&dragged))
			{
				int32_t at[3];

				world(dragged.place, at);
				LevelView_FlyPut(at, dragged.turn);
				lastDragged = true;
			}
			else if (!same || begun || lastDragged)
			{
				lastDragged = false;

				int32_t end[3], at[3];

				host::TrackData_MarkerAt(trackEd.working->track, trackEd.current, true, host::TrackPlay_ObjectPlace, end);
				world(end, at);
				LevelView_FlyPut(at, trackEd.working->track.sections[trackEd.current].quatEnd);
			}
		}

		if (editing && trackShowStart)
		{
			bool const begun = !LevelView_GhostActive() && LevelView_GhostBegin(trackEd.id);

			if (!same || begun)
			{
				int32_t start[3], at[3];

				host::TrackData_MarkerAt(trackEd.working->track, trackEd.current, false, host::TrackPlay_ObjectPlace, start);
				world(start, at);
				LevelView_GhostPut(at, trackEd.working->track.sections[trackEd.current].quatStart);
			}
		}
		else if (LevelView_GhostActive())
		{
			LevelView_GhostEnd();
		}
	}

	static bool shown = false;
	static uint64_t key = ~0ull;

	bool const want = OnTheTrackScreen() && trackEd.state != host::TrackState::Off;

	if (!want)
	{
		if (shown)
		{
			host::WorldOverlay_Lines(nullptr, 0);
			shown = false;
			key = ~0ull;
		}

		trackLinesWords.clear();
		return;
	}

	OpenLevelFile *const open = LevelObjects_OpenForEdit();
	host::Selected const picked = host::Selection_Get();
	uint64_t now = (uint64_t)host::Selection_Changes() * 1000003ull + (uint64_t)(trackSection + 1) * 7919ull + (trackShowStart ? 1ull : 0ull) + (uint64_t)trackEd.state * 31ull + (trackDirty ? 99991ull : 0ull);

	// the end marker's cross and axes: at the marker, or where the gizmo's drag has it (TrackEndDragged), so they go with the object drawn there
	host::MovablePose dragged;
	bool const anyDragged = TrackEndDragged(&dragged);   // the lines are made again as the drag goes (TrackDraggedClip)
	bool const isDragged = trackEd.state == host::TrackState::EndEdit && anyDragged;
	int32_t const *const marker = isDragged ? dragged.place : threeCursor;

	now = now * 1000003ull + (uint64_t)(uint32_t)marker[0] * 31ull + (uint64_t)(uint32_t)marker[1] * 17ull + (uint64_t)(uint32_t)marker[2];
	now = now * 1000003ull + (uint64_t)(int64_t)(trackEd.markerTurn[0] * 100.0) * 7ull + (uint64_t)(int64_t)(trackEd.markerTurn[1] * 100.0) * 13ull + (uint64_t)(int64_t)(trackEd.markerTurn[2] * 100.0);

	if (anyDragged)
	{
		now = now * 1000003ull + (uint64_t)(uint32_t)dragged.place[0] * 31ull + (uint64_t)(uint32_t)dragged.place[1] * 17ull + (uint64_t)(uint32_t)dragged.place[2];
		now = now * 1000003ull + (uint64_t)(int64_t)(dragged.turn[0] * 10000.0f) * 7ull + (uint64_t)(int64_t)(dragged.turn[1] * 10000.0f) * 13ull + (uint64_t)(int64_t)(dragged.turn[2] * 10000.0f) * 17ull +
			(uint64_t)(int64_t)(dragged.turn[3] * 10000.0f) + 1ull;
	}

	if (trackPlaying)
	{
		now = ~0ull - 1;   // every frame while it plays: the object moves
	}

	if (shown && now == key)
	{
		return;
	}

	key = now;

	double const scale = local_scale > 0.0 ? local_scale : 1.0;
	std::vector<host::TrackLine> file;
	host::TrackClip clip;

	// the track as held, or, in the middle of the gizmo's drag of its end, as the release will leave it (TrackDraggedClip)
	if (open && picked.kind == host::SelectedKind::Object && (TrackDraggedClip(picked.objectId, &clip) || TrackClipNow(open, picked.objectId, &clip) == host::TrackEditResult::Done) &&
		clip.track.size() > 12)
	{
		uint8_t const *const payload = (uint8_t const *)clip.track.data() + 12;
		size_t const length = clip.track.size() - 12;
		int32_t maxAbs[3] = { 0, 0, 0 };
		size_t count = 0;

		if (host::TrackView_Section(payload, length, 0, -1, &file, maxAbs, &count) && count > 0)
		{
			for (host::TrackLine &line : file)
			{
				line.colour = 0xFF808080u;   // the whole track, grey
			}

			int32_t const section = (int32_t)(((int64_t)trackSection % (int64_t)count + (int64_t)count) % (int64_t)count);
			std::vector<host::TrackLine> current;

			if (host::TrackView_Section(payload, length, (int32_t)(400.0 / scale), section, &current, maxAbs, nullptr, !trackShowStart))
			{
				file.insert(file.end(), current.begin(), current.end());
			}
		}
	}

	// the end marker while the end is edited (a cross at the cursor), and the object while the track plays
	auto const cross = [&](int32_t const place[3], uint32_t colour)
	{
		int32_t const half = (int32_t)(500.0 / scale);

		for (int axis = 0; axis < 3; axis++)
		{
			host::TrackLine line = {};

			memcpy(line.from, place, sizeof(line.from));
			memcpy(line.to, place, sizeof(line.to));
			line.from[axis] -= half;
			line.to[axis] += half;
			line.colour = colour;
			file.push_back(line);
		}
	};

	if (trackEd.state == host::TrackState::EndEdit)
	{
		cross(marker, host::kTrackPivotColour);

		// the marker's three axes, turned as the keys have turned it (red x, green y, blue z): the end turn Finish End Pos Edit takes; turned as the gizmo's drag has it
		if (trackEd.working && trackEd.current < trackEd.working->track.sections.size())
		{
			float turned[4], base[4];
			double axes[9];
			bool haveTurn = false;

			if (isDragged)
			{
				for (int i = 0; i < 4; i++)
				{
					turned[i] = dragged.turn[i];
				}

				haveTurn = true;
			}
			else
			{
				haveTurn = host::TrackEdit_MarkerBase(trackEd, base) && host::TrackPlay_TurnedBy(base, trackEd.markerTurn[0], trackEd.markerTurn[1], trackEd.markerTurn[2], turned);
			}

			if (haveTurn && host::TrackPlay_QuatAxes(turned, axes))
			{
				uint32_t const colours[3] = { 0xFFFF4040u, 0xFF40FF40u, 0xFF4040FFu };
				double const length = 900.0 / scale;

				for (int axis = 0; axis < 3; axis++)
				{
					host::TrackLine line = {};

					for (int k = 0; k < 3; k++)
					{
						line.from[k] = marker[k];
						line.to[k] = marker[k] + (int32_t)floor(axes[axis * 3 + k] * length + 0.5);
					}

					line.colour = colours[axis];
					file.push_back(line);
				}
			}
		}
	}

	if (trackPlaying)
	{
		cross(trackPose.place, host::kTrackOffsetColour);
	}

	std::vector<host::TrackLine> world = file;

	for (host::TrackLine &line : world)
	{
		for (int axis = 0; axis < 3; axis++)
		{
			line.from[axis] = (int32_t)floor((double)line.from[axis] * scale + 0.5);
			line.to[axis] = (int32_t)floor((double)line.to[axis] * scale + 0.5);
		}
	}

	host::WorldOverlay_Lines(world.data(), world.size());
	shown = true;

	// the harness's tracklines field (TrackPlayFrame): how many lines, and the sums of their ends on each axis, the world's units; any line that moves changes a sum
	int64_t sum[3] = { 0, 0, 0 };

	for (host::TrackLine const &line : world)
	{
		for (int axis = 0; axis < 3; axis++)
		{
			sum[axis] += (int64_t)line.from[axis] + (int64_t)line.to[axis];
		}
	}

	trackLinesWords = "lines " + std::to_string((unsigned long long)world.size()) + " sum " + std::to_string((long long)sum[0]) + " " + std::to_string((long long)sum[1]) + " " +
		std::to_string((long long)sum[2]);

	if (!TrackPivotEditing())
	{
		trackDirty = false;   // the three views (Pivot Edit) keep it for their own lines
	}
}

void TrackPlayFrame()
{
	StateLine_Add("trackplayed", trackPlayMoves > 0 ? "moves " + std::to_string(trackPlayMoves) + " from " + std::to_string(trackPlayFirst[0]) + " " + std::to_string(trackPlayFirst[1]) + " " +
		std::to_string(trackPlayFirst[2]) + " to " + std::to_string(trackPlayLast[0]) + " " + std::to_string(trackPlayLast[1]) + " " + std::to_string(trackPlayLast[2]) : std::string());   // TE-4
	StateLine_Add("trackriders", trackPlayRiders.empty() ? std::string() : std::to_string(trackPlayRiders.size()) + " carried, " + std::to_string(LevelView_RiderCount()) + " copies up");   // the riders
	StateLine_Add("tracklines", trackLinesWords);   // the track's lines as the last frame drew them (TrackWorldLines); empty off the screen

	// THE LEVEL WAS OPENED AGAIN UNDER THE EDITING (track_editor.h TrackEdit_LetGoOfAnotherOpens): the track in memory is another open's, and is let go now, with the
	// words, before a key or a frame of drawing uses it on the level open now
	if (trackEd.state != host::TrackState::Off)
	{
		host::TrackAction gone;

		if (host::TrackEdit_LetGoOfAnotherOpens(TrackLevel(), &trackEd, &gone))
		{
			TrackEditApply(gone);
		}
	}

	if (!trackPlaying)
	{
		return;
	}

	ULONGLONG const now = GetTickCount64();
	ULONGLONG elapsed = now - trackPlayTick;

	trackPlayTick = now;

	if (elapsed > 250)
	{
		elapsed = 250;
	}

	bool const goesOn = host::TrackPlay_Step((int32_t)(elapsed * 65536 / 1000), &trackPose);

	// the riders that move on their own track, a step of the same time: the game runs every track object's controller with the frame's time
	for (size_t k = 0; k < trackPlayRiderPlayers.size() && k < trackPlayRiderPoses.size(); k++)
	{
		if (trackPlayRiderPlayers[k])
		{
			trackPlayRiderPlayers[k]->Step((int32_t)(elapsed * 65536 / 1000), &trackPlayRiderPoses[k]);
		}
	}

	if (!trackPlayRiders.empty() && LevelObjects_OpenForEdit() && LevelObjects_OpenForEdit()->Changes() != trackPlayChangesAtStart)
	{
		trackPlayLevelTouched = true;
	}

	TrackPlayPutCopy();

	if (!goesOn)
	{
		// the game's controller is let go; the object STAYS where the track ended (FUN_004f09e0 leaves it at the controller's place) until Stop track play or leaving puts it back
		// (TrackStopPlaying ends the copy)
		host::TrackPlay_Stop();
		trackPlaying = false;
		// the editing stays in state 4 (page 4, Stop track play), as inteng's does: nothing in FUN_004f09e0 changes the state at the end. It was set back to 2 here while page 4 stayed, so
		// Stop track play was then refused ("not on this page ... (state 2)") and nothing could put the object back but leaving (fixed 11-18, TE-4)
		trackEditWords = "The track has reached its end (Stop track play goes back to editing it)";
		statusWords = trackEditWords.c_str();
	}
}
