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
// - THE SELECTED WATER SURFACE'S FOUR (added 2026-12-04 for the AvP port; AVPXWATR version 2, avpx_water.h): its quad size (how far apart its corners are
//   on the card, 100 to 1000 units), its ripple spread and ripple fade (how fast its rings spread and fade), and its swell speed (how fast its two waves
//   run), each of the last three 25 to 400 percent of stock water's. 0 in a box is stock water's own. A box still showing what the surface holds keeps it
//   as it is, even a number past those bounds (AvPx holds it within them); anything else typed must be 0 or within them, or nothing is written and the
//   window opens again as typed. CLOSE writes them when one changed (through the game's loader, one step of Ctrl+Z, the words on the status line); Esc
//   writes none. With a waterfall selected, or nothing, the boxes are off. All four 0 makes the surface's record version 1 again, the one an AvPx from
//   before version 2 draws; any other is version 2, which such an AvPx leaves out.
#pragma once

void WaterOptions_Open();
