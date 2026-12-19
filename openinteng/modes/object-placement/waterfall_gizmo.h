// waterfall_gizmo.h: THE WATERFALLS ON OBJECT PLACEMENT (the owner's addition, 2026-11-29, through Bishop: Create > "Waterfall (AvPx)", "placed and sized with mouse
// handles like Water Surface"; avpx_waterfall.h holds what a waterfall is and where the level keeps it, waterfall_sheet_gizmo.h the sums). Written 2026-11-29 by
// Melanikus (Dietrich) for AVP_OpenInteng, after his own water_gizmo.h of the same day. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// - CREATE > Waterfall (AvPx): a sheet 4 m wide and 4 m high is made 6 m ahead of the view, its lip across the view (along x or z, whichever is nearer) 2 m above
//   the eye and its foot 2 m below it, pouring toward the camera, with AvPx's stock picture 1 (the fall's stream) and its spray on; written into the level (the
//   game's loader checking it) and made the CURRENT waterfall. The picture grid then opens at once to pick its picture (the owner, 2026-11-30 and 2026-12-01;
//   water_picture_grid.h): AvPx's five stock pictures, then the level's own, then every other environment picture of the game's. A pick is written at once
//   (Ctrl+Z takes it back, one step); Esc keeps stock 1. The sheet stays placed either way.
// - Every waterfall shows as its outline, the arrow of the side it pours to, and the cross at its middle (blue; the current one brighter). A click on its cross, or
//   within 2 pixels of its outline (the owner's rule for the water, be436146: after every gizmo, so a selected thing's handle wins), makes it the current one.
// - The current one gets its gizmo (waterfall_sheet_gizmo.h): the arrows, the centre ball, the two lip ends, top, bottom and pours. A drag shows it live; the
//   release WRITES it; Esc while dragging puts it back; Ctrl+Z takes the last written edit back (one step); Shift snaps.
// - Object > Edit opens its own window: its picture in words with Pick picture... (the same grid; plan step 4), the lip along x or z, the side it pours to, the repeat
//   (m), the scroll (m a second), how solid it is (0 to 255) and its spray. Object > Delete takes it away.
// - THE LEVEL'S RULES, as AvPx holds them (Frost's reader, 2026-11-29): the lip is cut to the level's box on its axis and the heights to its y, and a waterfall must
//   touch a module (level_view.h LevelView_AModuleHoldsSheet). The editor keeps every waterfall so: Create makes none outside, a drag stops at the box's edge and
//   never leaves every module, and a level read with one past the box has it trimmed IN THE RECORD (a Save keeps it).
// A water surface and a waterfall are never current together: making one current forgets the other (WaterGizmo_Forget, WaterfallGizmo_Forget).
// Each function is one line in editor_main.cpp, AFTER the water's of the same kind. The pointer is in the editor's own pixels from the view's top left.

#pragma once

#include <stdint.h>

#include <functional>
#include <string>
#include <vector>

#include "pick_ray.h"
#include "track_view.h"

void WaterfallGizmo_Create();                                    // Object Placement's Create > Waterfall (AvPx)
bool WaterfallGizmo_PickPicture(std::function<void()> const &after);   // Water Options (AvPx): the current waterfall's picture, by the pictures themselves; false when none is current
std::string WaterfallGizmo_CurrentWords();                       // Water Options (AvPx): "<its name>: <its picture>" of the current waterfall, "" when none is
bool WaterfallGizmo_Edit();                                     // Object > Edit: true when a current waterfall took it (its own window)
bool WaterfallGizmo_Delete();                                    // Object > Delete: true when a current waterfall took it
bool WaterfallGizmo_Press(int32_t x, int32_t y);                 // WM_LBUTTONDOWN on the view: true when a handle or a waterfall's cross took the press
bool WaterfallGizmo_PressOutline(int32_t x, int32_t y);          // the same press AFTER every gizmo, just before the pick: true when a waterfall's outline took it
bool WaterfallGizmo_Pointer(int32_t x, int32_t y, bool shift);   // WM_MOUSEMOVE on the view: true while a drag has the pointer
bool WaterfallGizmo_Release();                                   // WM_LBUTTONUP: true when a drag ended (and was written)
void WaterfallGizmo_ButtonUp();                                  // WM_MOUSEMOVE with the left button up: a drag let go outside the window ends there
bool WaterfallGizmo_Key(unsigned key, bool shift, bool ctrl);    // a key's first press: true when the gizmo took it (Esc while dragging, Ctrl+Z)
void WaterfallGizmo_Frame(int32_t viewWidth, int32_t viewHeight);   // each frame, AFTER WaterGizmo_Frame: the gizmo's lines (only while a waterfall is current)
void WaterfallGizmo_AfterEyes();                                 // the frame's camera is in: the lines made again, AFTER WaterGizmo_AfterEyes
void WaterfallGizmo_AddOutlines(host::PickCamera const &camera, std::vector<host::TrackLine> *lines);   // Object Placement's world lines
void WaterfallGizmo_StateLine();                                 // the harness's fields: waterfall, waterfallcurrent, waterfallgizmo, waterfalllast, waterfalldrawn, waterfallpoints
void WaterfallGizmo_Forget();                                    // no waterfall current (a water surface was made current: water_gizmo.cpp MakeCurrent)
