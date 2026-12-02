// water_options.h: WATER OPTIONS (AvPx), Object Placement's window for the water (the owner, 2026-12-01, through Bishop: "in object placement put 'Water
// Options' (AVPx)", "With texture only for now, but show texture also when creating it", the show and hide "Put it in Water Options too", and "We can control
// the water algorithm now... I want multiple options soon, for now just build the window and the picker when creating"). Written 2026-12-01 by Melanikus (Frost)
// for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// The window (Object Placement's bar, Water Options (AvPx) > Water Options...) says which water surface or waterfall is selected and its picture, and holds:
// - "Pick texture...": the selected one's picture, picked by seeing the pictures (water_picture_grid.h, the grid Create shows too); the window comes back after;
// - "Show every water surface and waterfall": ticked, they are drawn; unticked, none is (on Object Placement and Strategy Data, the modes that draw it) until it
//   is ticked again or the editor is opened again (Vasquez's water_look.h does the drawing side; nothing here saves it);
// - Close. Esc closes it too; a tick or an untick has already taken effect by then.
// Later, the water's own options (the owner: "multiple options soon") go in this window.
#pragma once

void WaterOptions_Open();
