// water_options.h: WATER OPTIONS (AvPx), Object Placement's window for the water (the owner, 2026-12-01, through Bishop: "in object placement put 'Water
// Options' (AVPx)", "With texture only for now, but show texture also when creating it", the show and hide "Put it in Water Options too", and "We can control
// the water algorithm now... I want multiple options soon, for now just build the window and the picker when creating"). Written 2026-12-01 by Melanikus (Frost)
// for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// The window (Object Placement's bar, Water Options (AvPx) > Water Options...) says which water surface or waterfall is selected and its picture, and holds:
// - "Pick texture...": the selected one's picture, picked by seeing the pictures (water_picture_grid.h, the grid Create shows too); the window comes back after;
// - "Show every water surface and waterfall": ticked, they are drawn; unticked, none is (on Object Placement and Strategy Data, the modes that draw it) until it
//   is ticked again or the editor is opened again (Vasquez's water_look.h does the drawing side; nothing here saves it);
// - Apply and Cancel (below). Esc is Cancel; a tick or an untick has already taken effect by then.
// - THE SELECTED WATER SURFACE'S FOUR (added 2026-12-04 for the AvP port; AVPXWATR version 2, avpx_water.h): its quad size (how far apart its corners are
//   on the card, 100 to 1000 mm), its ripple spread and ripple fade (how fast its rings spread and fade), and its swell speed (how fast its two waves
//   run), each of the last three 25 to 400 percent of stock water's. The boxes show the numbers IN USE (stock's 500, 100, 100, 100 for what the record
//   keeps as 0; never 0 or blank: asked for on 2026-12-04, "set the defaults"), each box's range beside it with its default ("100 to 1000, default 500"),
//   and a DEFAULTS button types the defaults into the boxes, writing nothing until Apply ("I don't see the defaults"). A box still showing what the surface holds keeps
//   it as it is, even a number past those bounds (AvPx holds it within them); anything else typed must be within them (0 is taken as stock's too), or
//   nothing is written and the window opens again as typed, saying why in it. Stock's number is kept as 0 in the record, so all four at stock's make it
//   version 1 again, byte for byte the record an AvPx from before version 2 draws; any other is version 2, which such an AvPx leaves out.
//   Under the boxes the window says what AvPx draws ("AvPx draws it at squares of 250 mm: 1 x 1 tiles, the grid 17 x 17 lines", then its waves' and its
//   rings' pace). APPLY (its button, or Return; asked for on 2026-12-04: "let's add an apply button and make sure it's actually changing", then "Apply water
//   mode should apply and close") writes them when a number in use changed, through the game's loader, one step of Ctrl+Z, and AvPx reads the level's water
//   again at once (water_look.h WaterLook_FollowNow); the window closes and the status line says what AvPx draws now. Nothing changed, or a write refused,
//   and the window opens again as typed, saying why on its own line. CANCEL (or Esc) closes it, writing nothing typed. While the
//   window is open the selected surface's GRID is drawn over its textured water, a line every square AvPx draws it in (water_gizmo.h WaterGizmo_ShowGrid;
//   asked for as: "When the window for water config is up I would like to see wireframe water (with textures)"): the editor draws its water flat, so the
//   grid is how the quad size is seen. With a waterfall selected, or nothing, the boxes, Apply and the grid are off.
#pragma once

void WaterOptions_Open();
