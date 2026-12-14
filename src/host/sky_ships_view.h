// sky_ships_view.h: ships on Sky Map (the record AVPXSHIP, avpx 3dc/ship_record.h): "Add a shape..." on the right-click menu, and each
// ship drawn on its orbit. Written 2026-12-14 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own
// code".
#pragma once

#include <stdint.h>

#include <string>
#include <vector>

#include "star_orbit_sums.h"   // StarOrbitLook, StarOrbitMark: how the bodies are drawn

struct LevelViewTriangle;

namespace ShipRecord
{
	struct Ship;
}

namespace host
{
	struct PickCamera;
	struct StarEditHost;

	// Whether "Add a shape..." can be picked now: a body is selected on a system the level holds. *whyOff: what a press says when not
	bool SkyShips_CanAdd(std::string *whyOff);

	// The row picked: a list of the shape files in the shape folders; the one picked is copied into the level as a ship going round the
	// selected body (folderSetting and gameFolder: the shape folders' order, shape_search.h)
	void SkyShips_Add(std::string const &folderSetting, std::string const &gameFolder, StarEditHost const &editor);

	// Whether "Edit a ship..." can be picked now: the level holds a ship
	bool SkyShips_CanEdit(std::string *whyOff);

	// The row picked: each ship with its apparent size (the least it shows in the preview, in degrees of sky) and its removal
	void SkyShips_Edit(StarEditHost const &editor);

	// The view's focal length in pixels, given each frame: the ships' sizes are in pixels
	void SkyShips_Focal(double pixels);

	// SELECTING A SHIP (added 2026-12-14): a click on a ship's icon selects it, as a click on a body selects that body. While a ship is
	// selected no body is (StarProof_Selected says none), so the right-click menu's Edit and Remove are the ship's.

	// The ship (its place among the level's ships) whose icon holds (x, y) as the last frame drew it, and *ahead how far its middle is in
	// front of the eye; -1 for none
	int SkyShips_At(PickCamera const &camera, double x, double y, double *ahead);

	// Whether the level has a ship as the home (avpx ship_record.h, layout 2): the map stands on it, with no ground under it (ground_proof_view.h
	// GroundInset_SetGround). Read again only when the level's bytes change
	bool SkyShips_HomeIsShip();

	// The ship that is the home, as the last frame drew it: where (a mark whose diamond goes round the ship) and "<ship>, round <body>" for
	// the HOME label. false with no home ship, or one not drawn
	bool SkyShips_HomeMark(StarOrbitMark *mark, std::string *said);

	void SkyShips_Select(int ship);              // -1: none
	int SkyShips_Selected();                     // -1 for none, or for one not drawn now
	std::string SkyShips_SelectedName();         // "" for none; its double quotes and box marks taken out
	bool SkyShips_SelectedMark(StarOrbitMark *mark);   // where the selected one was drawn, for the box round it

	// THE GROUND VIEW AIMED AT A SHIP (ground_proof_view.h, added 2026-12-14): how many ships the level holds, and one by its place among
	// them, with its name as SkyShips_SelectedName says it; null for a place it has no ship at. The record is good until the level changes
	int SkyShips_Count();
	ShipRecord::Ship const *SkyShips_Record(int ship, std::string *name);

	// TURNING THE SELECTED SHIP (added 2026-12-14, "I want to re-orient the ship badly"): three rings round it, as a placed object's
	// (gizmo.h): red turns it about the way to its parent (which way its nose points), green about its right (nose up or down), blue about
	// its nose (which face points at its parent). A drag turns it as it goes, Shift by 15 degrees; let go, the level keeps it; Esc gives it up
	bool SkyShips_RingPress(PickCamera const &camera, int32_t x, int32_t y, std::string *words);   // a ring taken: the drag starts
	bool SkyShips_Dragging();
	bool SkyShips_Drag(int32_t x, int32_t y, std::string *words);
	bool SkyShips_Release(StarEditHost const &editor, std::string *words);
	bool SkyShips_Escape(std::string *words);

	// AS A BODY (added 2026-12-14, "I want to be able to drag sulaco like all other planets"): the selected ship pressed and dragged goes
	// along its orbit (SkyShips_Drag and _Release as the grips'); its three rings show only once asked for ("Set orientation") and are put
	// away by Esc or a click elsewhere; and the camera goes round it as round a selected body
	bool SkyShips_BodyPress(PickCamera const &camera, int32_t x, int32_t y, std::string *words);
	void SkyShips_ShowRings(bool shown);
	bool SkyShips_RingsShown();
	bool SkyShips_FollowPlace(int ship, StarSystem::Way *km);   // where it is drawn, as a place of the system (kilometres); false when not drawn

	// The selected ship's Edit (its apparent size) and Remove, from the right-click menu
	void SkyShips_EditSelected(StarEditHost const &editor);
	void SkyShips_RemoveSelected(StarEditHost const &editor);

	// The state line's skyshipboxes ("<name>~<x> <y> <w> <h>|...", the view's pixels), skyshipselected, and skyshiprings (a place on each
	// ring of the selected ship, and one further round it: "yaw", "yawto", ...), for the harness
	void SkyShips_StateLine(PickCamera const *camera);

	// The level's ships drawn on the orbits, after the bodies: each at its place round its parent's mark, facing it, coloured from its
	// picture and lit by the system's star, as an icon of one size on the screen, with its orbit's line
	void SkyShips_Draw(StarSystem::System const &system, int64_t clock, StarOrbitLook const &look, std::vector<StarOrbitMark> const &marks,
	                   std::vector<TrackLine> *lines, std::vector<LevelViewTriangle> *triangles);
}
