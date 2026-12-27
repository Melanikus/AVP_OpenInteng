// water_tap_gizmo.h: THE WATER SOURCES AND DRAINS ON THE WEATHER SCREEN (weather_screen.h), the editor's side of a level's own taps (the record is avpx_water_taps.h: its reading and its writing). Written 2026-12-27
// for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// - CREATE'S PLACES are tap_places.h's: a drain only on a floor, a source only with a room under it (weather_screen.h).
// - CREATE > Water Source (AvPx): a round source of radius 500 (1 m across) is made 4 m ahead of the view, facing down (unturned), pouring 100 litres a second. CREATE > Water Drain (AvPx): a round
//   drain of radius 1000 (2 m across) is made where the view's middle meets the level (the pick ray surface placement uses); where nothing is met it is refused and nothing is written.
// - Each tap is drawn as its outline (a circle at its place, in its own plane by its turn), a source with an arrow along its own +y turned by its turn (y is down, so the unturned arrow points down),
//   and a cross at its middle; the current one brighter. A click on its cross, or within 2 pixels of its outline, makes it current (the outline AFTER every gizmo, as a waterfall's is).
// - The mouse gizmo moves the current tap through movable.h (movable_water_tap.cpp); Esc, Ctrl+Z and the live drag are gizmo_screen's.
// - Object > Edit on the current tap: its own window (litres a second, radius, name). Object > Delete takes it away. Mode > Save keeps them (the record's writer).
// - Making a tap current forgets the water surface and the waterfall, and they forget it.
// The harness's fields: taps (every tap of the level) and tapcurrent (the current one's id).

#pragma once

#include <stddef.h>
#include <stdint.h>

#include <string>
#include <vector>

namespace WaterTapRecord
{
	struct Tap;   // water_tap_record.h
}

namespace host
{
	struct PickCamera;   // pick_ray.h
	struct TrackLine;    // track_view.h
}

void WaterTapGizmo_Create(bool source);                           // the Weather screen's Create > Water Source (AvPx) / Water Drain (AvPx)
bool WaterTapGizmo_Edit();                                        // Object > Edit: true when a current tap took it (its own window)
bool WaterTapGizmo_Delete();                                      // Object > Delete: true when a current tap took it
bool WaterTapGizmo_Press(int32_t x, int32_t y);                   // kMsgLeftDown on the view: true when a tap's cross took the press
bool WaterTapGizmo_PressOutline(int32_t x, int32_t y);            // the same press AFTER every gizmo, just before the pick: true when a tap's outline took it
void WaterTapGizmo_Frame(int32_t viewWidth, int32_t viewHeight);  // each frame: the camera the outlines are made from
void WaterTapGizmo_AddOutlines(host::PickCamera const &camera, std::vector<host::TrackLine> *lines);   // the Weather screen's world lines
void WaterTapGizmo_StateLine();                                   // the harness's fields: taps, tapcurrent
void WaterTapGizmo_Forget();                                      // no tap current (a water surface or a waterfall was made current)
bool WaterTapGizmo_OnWeather();                                   // the Weather screen is the one shown (editor_main.cpp draws the outlines only there)
void WaterTapGizmo_ScreenChanged(size_t was, size_t now);         // the Weather screen entered or left: no tap is current, nothing else is (OnScreenChanged)
std::string WaterTapGizmo_WhyNotThere(WaterTapRecord::Tap const &tap);   // "" when the game takes the tap where it stands (inside the level's box at its scale; a source with a room under it), else the words why (Create and the drag use it)
void WaterTapGizmo_LevelGoes();                                   // the level the taps were read from goes (CloseTheLevel): none is current
int32_t WaterTapGizmo_Current();                                  // the current tap's id, 0 when none (gizmo_sources.cpp gives it to the mouse gizmo)
bool WaterTapGizmo_CurrentIsDrain();                              // whether the current tap is a drain (it turns no way: gizmo_sources.cpp)
