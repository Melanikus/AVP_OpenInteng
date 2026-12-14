// water_gizmo.h: THE WATER SURFACES ON OBJECT PLACEMENT (the owner's addition, 2026-11-29: Create > "Water Surface (AvPx)"; avpx_water.h (Drake) holds what a surface is
// and where the level keeps it, water_surface_gizmo.h the sums). Written 2026-11-29 by Melanikus (Dietrich) for AVP_OpenInteng, after Frost's waypoint-box gizmo
// (waypoint_gizmo.h). AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// - CREATE > Water Surface (AvPx): a surface 4 m by 4 m is made ahead of the view and a metre below it, written into the level (the game's loader checking it), and made
//   the CURRENT surface. The picture grid then opens at once to pick its picture (the owner, 2026-11-30 and 2026-12-01; water_picture_grid.h): AvPx's five
//   stock waters, then the level's own pictures, then every other environment picture of the game's. A pick is written at once (Ctrl+Z takes it back, one step);
//   Esc keeps Create's picture. The surface stays where it was placed either way.
// - Every surface shows as its outline and the cross at its middle (light blue; the current one brighter). A click on a surface's cross makes it the current one (no
//   pick then), and a pick of anything else (an object, a module, a special object) makes none current.
// - The current surface gets its gizmo (water_surface_gizmo.h): the arrows, the centre ball, four edge and four corner handles. A drag shows the surface live as it
//   goes (nothing written yet); the release WRITES it; Esc while dragging puts it back; Ctrl+Z takes the last written edit back (one step); Shift snaps.
// - Object > Edit opens the current surface's own window: its picture in words with Pick picture... (the same grid; plan step 4), and its repeat in metres
//   (special_windows.cpp SpecialRunCommand asks WaterGizmo_Edit first). Object > Delete takes it away (editor_main.cpp DeleteTheSelectedObject asks
//   WaterGizmo_Delete first).
// Nothing shows while the split screen, the placement picker, a dialog, prompt, menu or pop-up is open, the three views are up, F flies an object, or one of the
// modal waits holds the frame (Insert's zoom, Scroll Lock's pick, Move rel. to poly's), as Drake's gizmo (gizmo_screen.h).
// Each function is one line in editor_main.cpp, BEFORE Frost's WaypointGizmo_ one of the same kind (on its own screen each takes nothing). The pointer is in the
// editor's own pixels from the view's top left (text_scale.h ToOwn), as the pick takes it.

#pragma once

#include <stdint.h>

#include <functional>
#include <string>
#include <vector>

#include "pick_ray.h"
#include "track_view.h"

void WaterGizmo_Create();                                    // Object Placement's Create > Water Surface (AvPx)
bool WaterGizmo_PickPicture(std::function<void()> const &after);   // Water Options (AvPx): the current surface's picture, by the pictures themselves; false when none is current
// EVERY SURFACE'S PICTURE (added 2026-12-05 for the AvP port), for Water Options (AvPx) with none selected: WaterGizmo_PickEveryPicture opens the pictures
// (the one they all have framed, none when they differ); a pick is written to every water surface, one step of Ctrl+Z back to each one's own. Waterfalls
// keep theirs. after runs once the grid is done, written saying whether it wrote. False (nothing opened) when not on Object Placement, no level is open,
// it has no water surface, or a handle is being dragged. The caller asks first, as for every write to all of them. WaterGizmo_EveryLook: the picture they
// all have, in words, "mixed" where they differ, "" with none (or not on Object Placement)
bool WaterGizmo_PickEveryPicture(std::function<void(bool written)> const &after);
std::string WaterGizmo_EveryLook();
std::string WaterGizmo_CurrentWords();                       // Water Options (AvPx): "<its name>: <its look>" of the current surface, "" when none is
// Water Options (AvPx), added 2026-12-04 for the AvP port: the current surface's numbers (avpx_water.h: AVPXWATR version 2's quad size, ripple spread, ripple
// fade, swell speed, version 3's height, layout 4's floor depth and layout 5's sharpness and ring edge (added 2026-12-05); then layout 6's wind direction,
// wind strength, sea size, colour flags, tint colour, tint amount and view distance (added 2026-12-05); 0 is stock water's own) into numbers[], as the level
// holds them; false when no surface is current
int const kWaterNumbers = 15;
bool WaterGizmo_CurrentNumbers(int32_t numbers[kWaterNumbers]);
// and written: the current surface given these numbers, through the game's loader, with one step of Ctrl+Z; all of them 0 makes its record version 1 again
// (the height 0, version 2 or 1: avpx_water.h). The words go to the status line. False when nothing was written (none current, the same numbers, or the
// write refused)
bool WaterGizmo_SetNumbers(int32_t const numbers[kWaterNumbers]);
// Added 2026-12-04 for the AvP port, for Water Options' Apply: the current surface's name ("Water surface <n>", "" when none is current), and the current
// surface AS AvPx DRAWS IT (water_look_game.h: what AvPx holds, found by the box and height the level's record has once trimmed to the level, as AvPx cuts
// it): its squares, its tiles across and along, and its waves', rings' spread and rings' fade pace in percent of stock's; false when none is current or AvPx
// doesn't draw it
std::string WaterGizmo_CurrentName();
// EVERY WATER SURFACE AT ONCE (Water Options with no surface selected; added 2026-12-04 for the AvP port, asked as "if none is selected we mean all"):
// WaterGizmo_EveryNumbers: every surface's numbers as the level holds them (0 is stock's), kWaterNumbers a surface in the level's order (none: no water); false
// when not on Object Placement or no level is open. WaterGizmo_SetEveryNumbers: the boxes asked for (write[k]) set to numbers[k] on EVERY surface, each other
// number kept as each surface has it; one write through the game's loader, and one Ctrl+Z takes it all back while it is the level's last edit. False when
// nothing was written (the words then on the status line). Water Options asks the level maker first: one pool is often set apart on purpose
bool WaterGizmo_EveryNumbers(std::vector<int32_t> *numbers);
bool WaterGizmo_SetEveryNumbers(int32_t const numbers[kWaterNumbers], bool const write[kWaterNumbers]);
bool WaterGizmo_CurrentDrawn(int32_t *square, int32_t *tilesX, int32_t *tilesZ, int32_t *swell, int32_t *spread, int32_t *fade);
// THE GRID WHILE WATER OPTIONS IS OPEN (added 2026-12-04 for the AvP port, asked for as: "When the window for water config is up I would like to see wireframe
// water (with textures)"): on, AvPx draws the current surface's own squares again as lines over its textured water, moving with its waves and rings (the
// editor's wire, water_look_game.h WaterLookGame_Wire; changed 2026-12-05 for the AvP port, from flat lines over it), asked for with its outline
// (WaterGizmo_AddOutlines); the state line's watergrid says its squares, and waterwire what AvPx drew. Water Options turns it on while its window is open,
// and off when it closes.
// WaterGizmo_CurrentGridLines: the current surface's grid as AvPx draws it, its lines at x places and at z places (water_surface_gizmo.h
// WaterGizmo_GridLineCount); false when none is current or AvPx doesn't draw it
void WaterGizmo_ShowGrid(bool on);
bool WaterGizmo_CurrentGridLines(int32_t *across, int32_t *along);
bool WaterGizmo_Edit();                                      // Object > Edit: true when a current surface took it (its own window: its picture and repeat)
bool WaterGizmo_Delete();                                    // Object > Delete: true when a current surface took it (taken away, or the words say why not)
bool WaterGizmo_Press(int32_t x, int32_t y);                 // WM_LBUTTONDOWN on the view: true when a handle or a surface's cross took the press (nothing else picks)
bool WaterGizmo_PressOutline(int32_t x, int32_t y);          // the same press AFTER every gizmo, just before the pick: true when a surface's outline took it
bool WaterGizmo_Pointer(int32_t x, int32_t y, bool shift);   // WM_MOUSEMOVE on the view: true while a drag has the pointer
bool WaterGizmo_Release();                                   // WM_LBUTTONUP: true when a drag ended (and was written)
void WaterGizmo_ButtonUp();                                  // WM_MOUSEMOVE with the left button up: a drag let go outside the window ends there (Vasquez's SHOULD 1)

// A DOUBLE CLICK ON THE WATER SELECTS IT (added 2026-12-05 for the AvP port; asked for as "clicking the water surface selects it and displays the
// wireframe", then "Make it double click to select water surface"). On Object Placement, with the water shown, a double click whose line meets a water
// surface before anything else makes that surface current, and its wire shows. A single click and a drag do what they always did (the dip and the ripples,
// water_look.h, and the editor's pick); so does a double click when something else is nearer on its line. A double click is Windows' own: the second press
// within GetDoubleClickTime of the first and inside the SM_CXDOUBLECLK by SM_CYDOUBLECLK box around it. The three steps:
//   WaterGizmo_ViewPress: every left press on the editor's window (editor_main.cpp WM_LBUTTONDOWN), where (the window's own pixels) and when (its
//     message time, milliseconds): whether it is the second press of a double click.
//   WaterGizmo_PickPressed: that press asked for the editor's pick (the pick is made the next frame).
//   WaterGizmo_DoubleClickTakesWater: that frame, when the pick has looked: true when the press was a double click's and the water is the nearest thing
//     on its line (the surface is then made current, and Object Placement's own choice is NOT used). pickHit is where the level or a placed shape was met
//     (pickMet), objectCentre and objectPixels the nearest placed thing's centre and how far its picture is from the click (haveObject);
//     water_surface_gizmo.h WaterGizmo_ClickIsTheWaters weighs them.
// The state line's waterclick says what the last click did about the water.
void WaterGizmo_ViewPress(int32_t x, int32_t y, uint32_t time);
void WaterGizmo_PickPressed();
bool WaterGizmo_DoubleClickTakesWater(int32_t x, int32_t y, int32_t viewWidth, int32_t viewHeight, bool pickMet, int32_t const pickHit[3], bool haveObject,
	int32_t const objectCentre[3], double objectPixels);
bool WaterGizmo_Key(unsigned key, bool shift, bool ctrl);    // a key's first press: true when the gizmo took it (Esc while dragging, Ctrl+Z)
void WaterGizmo_Frame(int32_t viewWidth, int32_t viewHeight);   // each frame, AFTER GizmoScreen_Frame: the gizmo's lines (only while a surface is current)
void WaterGizmo_AfterEyes();                                 // the frame's camera is in: the lines made again, AFTER GizmoScreen_AfterEyes (which sends none of its own)
void WaterGizmo_AddOutlines(host::PickCamera const &camera, std::vector<host::TrackLine> *lines);   // Object Placement's world lines (editor_main.cpp AddSpecialMarkers); says watergrid
void WaterGizmo_StateLine();                                 // the harness's fields: water, watercurrent, watergizmo, waterlast, waterpoints (handles, and "pick <n>" crosses), waterfour
void WaterGizmo_Forget();                                    // no surface current (a waterfall was made current: waterfall_gizmo.h, never both)
