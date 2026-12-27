// water_options.h: WATER OPTIONS (AvPx), Object Placement's window for the water (the owner, 2026-12-01, through Bishop: "in object placement put 'Water
// Options' (AVPx)", "With texture only for now, but show texture also when creating it", the show and hide "Put it in Water Options too", and "We can control
// the water algorithm now... I want multiple options soon, for now just build the window and the picker when creating"). Written 2026-12-01 by Melanikus (Frost)
// for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// The window (Object Placement's bar, Water Options (AvPx) > Water Options...) says which water surface or waterfall is selected and its picture (or, with
// none selected, how many water surfaces the level has), and holds:
// - "Pick texture...": the selected one's picture, picked by seeing the pictures (water_picture_grid.h, the grid Create shows too); the window comes back after.
//   Off (grey) with none selected;
// - "Show every water surface and waterfall": ticked, they are drawn; unticked, none is (on Object Placement, Track Editing and Strategy Data, the modes that draw it) until it
//   is ticked again or the editor is opened again (Vasquez's water_look.h does the drawing side; nothing here saves it);
// - Apply and Close (below). Esc is Close; a tick or an untick has already taken effect by then.
// - THE SELECTED WATER SURFACE'S FOUR (added 2026-12-04 for the AvP port; AVPXWATR version 2, avpx_water.h): its quad size (how far apart its corners are
//   on the card, 100 to 1000 mm), its ripple spread and ripple fade (how fast its rings spread and fade), and its swell speed (how fast its two waves
//   run), each of the last three 25 to 400 percent of stock water's. The boxes show the numbers IN USE (stock's 500, 100, 100, 100 for what the record
//   keeps as 0; never 0 or blank: asked for on 2026-12-04, "set the defaults"), each box's range beside it with its default ("100 to 1000, default 500"),
//   and a DEFAULTS button types the defaults into the boxes, writing nothing until Apply ("I don't see the defaults"). A box still showing what the surface holds keeps
//   it as it is, even a number past those bounds (AvPx holds it within them); anything else typed must be within them (0 is taken as stock's too), or
//   nothing is written and the window opens again as typed, saying why in it. Stock's number is kept as 0 in the record, so all four at stock's make it
//   version 1 again, byte for byte the record an AvPx from before version 2 draws; any other is version 2, which such an AvPx leaves out.
//   A FIFTH BOX, THE HEIGHT (added 2026-12-04 for the AvP port; AVPXWATR version 3): how high its two waves and its rings stand, 25 to 400 percent of stock
//   water's (100), from shallow (molten metal) to huge waves, read and written the same way. At 100 the surface's record stays version 2 or 1, as above;
//   any other height makes it version 3, which an AvPx from before version 3 leaves out. AvPx's flat look in this editor follows it too (water.vsh).
//   Under the boxes the window says what AvPx draws ("AvPx draws it at squares of 250 mm: 1 x 1 tiles, the grid 17 x 17 lines", then its waves' and its
//   rings' pace). APPLY (its button, or Return; asked for on 2026-12-04: "let's add an apply button and make sure it's actually changing", then "apply
//   updates but doesn't close the window") writes them when a number in use changed, through the game's loader, one step of Ctrl+Z, and AvPx reads the
//   level's water again at once (water_look.h WaterLook_FollowNow); the window STAYS OPEN, showing the numbers in use, and the status line says what AvPx
//   draws now. Nothing changed, or a write refused, and the window opens again as typed, saying why on its own line. CLOSE (or Esc; "the other button is
//   "close" not cancel, if applied it's applied") only closes it: what was applied stays applied, a number typed and not applied is dropped, without a
//   question. While the window is open the selected surface's GRID is drawn over its textured water, a line every square AvPx draws it in (water_gizmo.h
//   WaterGizmo_ShowGrid; asked for as: "When the window for water config is up I would like to see wireframe water (with textures)"): the editor draws its
//   water flat, so the grid is how the quad size is seen.
// - WITH NO WATER SURFACE SELECTED, EVERY ONE AT ONCE (asked 2026-12-04: "if none is selected we mean all"): the window says "All <n> water surfaces (none
//   selected)", each box shows the number they all use, or "mixed" where they differ (a box left "mixed" is not written: each keeps its own), every
//   surface's grid is drawn, and waterfalls (which have none of these) are left as they are. Apply ASKS FIRST, "No specific water module is selected. Apply
//   to all water modules?" (asked: "I can see people making green water with death volumes": one pool is often set apart on purpose, so changing every one
//   is a choice): Yes writes the typed boxes to every surface, one step of Ctrl+Z, and the window stays open; No writes nothing, and the window comes back as
//   typed. Defaults only types the defaults in, and asks nothing.
// - NOTHING TO SET (a waterfall selected, or no water surface in the level): the boxes, Defaults and Apply are OFF, drawn grey, and the window says why
//   above the boxes and beside Apply; a press on an off part says why on the status line, and the window stays open.
// - THE VIEW STAYS LIVE under the window (asked 2026-12-04: "allow mouse to still deform water if window is up (it's small we can see real time effect on the
//   sides)"): a press in the view outside it dips the water and drags the selected surface's handles, so the numbers are watched at work. Nothing else in
//   the view is pressed while it is open (editor_main.cpp PressForTheLiveView says why), and every key is the window's: Esc during a drag puts the surface
//   back, and the window stays open.
//   THE SIXTH TO EIGHTH BOXES (added 2026-12-05 for the AvP port): the FLOOR (AVPXWATR layout 4), how far below the surface a trough stops, 1 to 2^24 mm,
//   default 800, drawn under the surface as a plane while its wire is drawn (water_gizmo.cpp), following the box as it is typed; the SHARPNESS (layout 5),
//   its waves' and rings' sine to this power, 25 to 400 percent (100 the sine itself, below rounder and fuller, above narrow peaked crests); and the RING
//   EDGE (layout 5), how much each ring eases to nothing at its rim, 0 (none: today's crease) to 100 (fully). A layout 4 or 5 surface is left as plain
//   water (no floor, today's shape) by an AvPx from before it that reads newer layouts.
//   LAYOUT 6 (added 2026-12-05 for the AvP port; asked for as "a Water colour group with three tick boxes, a colour picker plus amount, and a View
//   distance box", and the wind's rows): a group WIND ON IT, the surface's own wind toward 0 to 359 degrees, its strength 0 to 100 (0: the game's own
//   wind) and its sea's size 0 to 1000; and a group WATER COLOUR, three ticks that add up (its picture, what is behind it, the tint; the light on it always
//   counts), the tint as R G B (each 0 to 255, typed or picked with Windows' own colour picker, Pick...), its amount 0 to 100 percent, and the view
//   distance under it, 500 to 100000 mm (default 6000). The defaults (every tick, 120 170 255 at 15 percent) are written as 0s, so a surface left at
//   them keeps the oldest layout that holds the rest. What is typed and what the picker gives are held to their bounds (Tao 3). The window is 592
//   high since then (400 before): the press tests put the centre ball above it (acceptance-water-options-apply's look).
#pragma once

#include <stdint.h>

void WaterOptions_Open();

// THE FLOOR AS TYPED (added 2026-12-05 for the AvP port; the floor plane under the water follows it before Apply, water_gizmo.cpp): while Water Options is
// open, its Floor box's whole number, the record's way (0 for AvPx's 800); false when the window isn't open, or the box holds no whole number from 0 to
// 2^24 ("mixed", a letter, half typed)
bool WaterOptions_TypedFloor(int32_t *floor);

// Whether Water Options' own window is the one up now: not when it waits its turn behind another window, and not when another asker's window is up
bool WaterOptions_WindowUp();
