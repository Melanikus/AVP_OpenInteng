// sky_map_handles.h: SKY MAP'S HANDLES ON THE SELECTED BODY'S ORBIT, their sums alone (no editor state, no drawing of their own): where each handle
// is drawn, which one a press takes, and what a drag to the pointer makes of the body's numbers. Written 2026-12-12 for AVP_OpenInteng (the Sky
// Map redesign, a proof). AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// WHY (the ask of 2026-12-12, as the team's order of that day quotes it: "I want to drag planets snapped to their orbits and I wang gizmos for the
// apoapisis/periapisis and node"): typing an orbit's numbers is slow, so the selected planet or moon carries handles on its own orbit, in the view:
// - THE BODY ITSELF: dragged, it slides along its orbit and only along it ("snapped"): its place now is where the pointer's line meets its orbit's
//   plane, seen from its parent. The orbit's shape doesn't change; its start angle does (star_edit.h StarEdit_SetPlace).
// - PERIAPSIS and APOAPSIS (its closest and farthest points, the two grips at the ends of its long axis): each is dragged along that axis, out from its
//   parent or in toward it; the other end stays where it is, so the orbit's size and how stretched it is both follow (StarEdit_SetOrbit, its turn
//   then by Kepler's law). The closest point always clears its parent. THE TWO TRADE PLACES (2026-12-14, the user's ask as the team's order of that
//   day quotes it: "Periapisis and apoapisis should be interchangeable, if someone pulls a gizmo closer to planet that becames the periapisis and
//   other node apoapisis"): a grip dragged past the other end's distance becomes that end, on its own side of the parent (the closest point's
//   angle turned half a turn), and the grip under the hand goes on following it, named for what it is now.
// - THE NODE (the grip on the node line, the line from the parent through where the orbit rises through the system's flat, drawn in cyan):
//   dragged round its parent on the flat, it turns that line (the node angle); the lean stays. OUR CHOICE (2026-12-12): the grip sits out past
//   the orbit on that line, a quarter farther than the orbit is there, so it is never on the periapsis's grip (the first run of this proof drew
//   both on one pixel: an orbit's closest point starts at its node, closest angle 0), and at least five grip half-widths past it (2026-12-12:
//   a moon's small orbit had them 9 pixels apart). The tilt's arm is long enough to show that much from straight above too.
// - THE TILT (the grip at the end of the arm standing out of the node's grip, half way between the orbit's plane and square to it, since
//   2026-12-12: square to it alone, the arm pointed at the eye over a flat orbit seen from straight above): dragged, it leans the orbit about its node line,
//   -180 to 180 degrees (past 90 either way it goes round the other way; a minus lean is kept as set, star_system.h kLeastTilt, since
//   2026-12-14: before, it stopped at 0); the node stays. OUR CHOICE (2026-12-12, for this proof): the node's two numbers on two
//   grips, so each drag changes one number only and nothing moves that wasn't pulled.
// - THE DESCENDING NODE (added 2026-12-14; the ask of that day, as the team's lead relayed it: "So for easier effects/getting eclipses and planet
//   positions right we would like ascending/descending node edit on gizmos", then "Rigth now they seem fixed grey 3d + thingies?" and "I can't
//   drag them"). The node's grip above is the ASCENDING node's (where the orbit rises through the system's flat), labelled AN; a second grip in
//   the same cyan, labelled DN, stands on the same line on the parent's other side, as far past where the orbit falls through the flat as the
//   AN grip is past where it rises. Dragged round the parent on the flat, either one turns the same node line: the DN grip is that line's other
//   end, so the node angle is its angle less 180 degrees. The lean stays, and the tilt's arm stays on the AN grip. The grey "+" drawn on every
//   orbit are its periapsis and apoapsis marks (star_orbit_sums.cpp), not its nodes; on an orbit whose closest point is at its node (closest
//   angle 0, as a new orbit starts) they lie on the two nodes, which is why they read as the nodes. OUR CHOICES (2026-12-14): both node grips
//   past the orbit, not on it, so an orbit with its closest point at a node never has a node's grip on its periapsis's or apoapsis's (the 12-12
//   rule above); the labels' words, AN and DN.
// - THE PLANET STAYS PUT while either node's grip turns the node (added 2026-12-14, picked that day: "Planet stays put (Recommended)"): its start
//   angle is changed with the node, so at the clock shown it stands where it stood, or, on a leaning orbit that no longer passes there, on the
//   turned orbit's nearest point (sky_map_handles.cpp PlanetStaysPut).
// A drag that meets nothing usable (the pointer's line nearly along the axis, or nearly in the plane) holds the last numbers. Each number is
// inside the record's own limits before it is offered, and the game's own reader judges every change before it is kept (star_edit.cpp Keep).
//
// TWO MORE GRIPS ON THE BALL ITSELF (added 2026-12-14; the ask of that day, as the team's lead quoted it: "I would like a gizmo for the planet's own
// rotation so we can set "time of day" and I would like the planet's own axis inclination too"). Both change numbers the record already has, so the
// game reads them as it always did:
// - THE AXIS (the grip at the north end of the line drawn through the ball along its spin axis, in lime): dragged, it leans the spin axis -180 to
//   180 degrees from square to the body's own orbit (the body's axis tilt). The record has one number for it and no way it leans: the axis always
//   leans toward its orbit's quarter way (star_system.h CircleWays, as the game's GroundAt and SkyFrom turn it), a minus lean away from it, so the
//   grip goes round a whole circle in that one plane (the choices made 2026-12-14: "Tilt in its plane", and "I can do +/- 180 inclination (even
//   if they're quivalent/mirror/don't make much sense, this is for humans to deal better with the interface)"). The number is kept as set: -30
//   stays -30, though the game draws it as the mirror of 30 would be. On the home it changes the sun's path over the year in the game.
// - THE PLACE (the selected body is the home only: the grip over the map's own spot on the ball, where the circle of its latitude and its
//   meridian cross, both drawn in pink; asked for 2026-12-14 as the team's lead relayed it: "Ok we need latitude and logintude gizmo"; it was an
//   hour grip that moved the longitude only, the choice made earlier that day, "Longitude way"). Dragged over the ball, the spot follows the
//   pointer: north and south its latitude, -90 to 90 degrees, east and west its longitude, which is the home's spin at clock 0 (GroundAt turns the
//   ground by the longitude plus the day's turned part), so it sets the time of day the game starts at. Its words say both and the map's local
//   time: 12:00 when the sun crosses the map's meridian, the day split into 24 hours whatever its length. HOME moves round the ball with it, and
//   the game's sky (the ground inset) follows the drag (star_proof_view.cpp SkyFollows).
//
// THE PLACE'S TWO CIRCLES (added 2026-12-14; the ask of that day, as the team's lead relayed it: "lat/long, I wanted those to be a gizmo that you
// pull both at the same time, like a single gizmo resting on 2 circles (like our move gizmo) aligned to the planet's inclination. If you pick the
// gizmo both rotational axis move at the same time, if you highlight click and drag anywhere in the lat or long circles then they move the gizmo
// only on that axis"). The place's grip rests where its two circles cross, both set by the home's spin axis:
// - THE LATITUDE'S CIRCLE (Parallel): round the axis through the grip. Pressed anywhere on its line and dragged, the spot slides along it: the
//   longitude alone changes (so the time of day), the latitude stays as it was at the press.
// - THE MERIDIAN: through both poles and the grip, all the way round. Pressed anywhere on it and dragged, the latitude alone changes.
// - A circle's number moves by as much as the pointer goes round that circle from where it was pressed, as the move gizmo's rings turn: the
//   press itself moves nothing (the first build of the circles made the spot jump to the pressed point: 72 degrees of longitude in a 10 pixel pull).
// - The grip itself, dragged, moves both, as before.
// As the move gizmo does (gizmo.h), the circle under the pointer is drawn yellow, and the one dragged; a press within the move gizmo's reach of a
// circle's line takes it (kGizmoHitPixels), a grip's own reach first. The status line says which: "longitude only", "latitude only", or
// "latitude and longitude". On a pole the spot has no circle round the axis and no meridian: only the grip shows.
//
// GRIPS THAT STAY SMALL, AND THE TILT ON THE BALL (added 2026-12-14; the ask of that day, as the team's lead quoted it: "as close as I am to a planet
// I ant the gizmos to decrease size (when fine tuning say a moon of a really close planet is doing a partial eclypse I can't fine tune the
// inclination because home's (and other bodies) inclination is outside my screen"):
// - EVERY GRIP IS ONE SIZE ON THE SCREEN: each grip's half-width is a share of ITS OWN distance from the eye (before: of the body's parent's
//   distance, so close to the home, whose parent is the star, every grip was as big as the star's distance made it).
// - THE LEAN (OUR CHOICE, 2026-12-14): a second tilt grip on the ball itself, below it (square to the orbit's plane, on the side away from the
//   axis's grip), in the tilt's cyan. The orbit leans about its node line as one piece, so this grip rides with the body: dragged, it moves the
//   body up or down off its plane, and the lean follows. Close to the body a pixel is a small lean, so it is fine enough to set a partial eclipse,
//   and it is on the screen wherever the body is. The tilt's grip out on the node line stays as it was, for the whole orbit seen from afar.

#pragma once

#include <stdint.h>

#include <string>
#include <vector>

#include "pick_ray.h"
#include "star_edit.h"
#include "star_orbit_sums.h"

namespace host
{
	enum class SkyHandle
	{
		None,
		Body,
		Closest,
		Farthest,
		Node,
		Tilt,
		Axis,   // added 2026-12-14: the spin axis's lean
		Place,  // added 2026-12-14: where the map stands on the home, its latitude and longitude (the longitude is its time of day)
		Parallel,   // added 2026-12-14: the circle of the map's latitude round the home's axis; dragged, the longitude alone changes
		Meridian,   // added 2026-12-14: the map's meridian, pole to pole all the way round; dragged, the latitude alone changes
		Lean,   // added 2026-12-14: the orbit's tilt again, from a grip on the ball itself
		Falling,   // added 2026-12-14: the descending node, the node line's other end; dragged, it turns the same line as Node (the ascending one)
	};

	int const kSkyHandleKinds = 12;           // SkyHandle's numbers, None to Falling
	int32_t const kSkyHandlePixels = 12;      // a press this near a grip's middle on the screen takes it (or within its drawn half-width, if wider)

	// "none", "body", "periapsis", "apoapsis", "node", "tilt", "axis", "place", "parallel", "meridian", "lean", "descending" (the descending node's,
	// added 2026-12-14; "node" stays the ascending one's): the state line's and the harness's names
	char const *SkyHandle_Name(SkyHandle handle);

	// WHERE THE HANDLES ARE, for one body at this clock and look: in the level's millimetres (doubles), with the ways their drags are worked along
	struct SkyHandles
	{
		bool shown = false;                    // false: no orbit to hold (a star, a body left out, one standing still on its parent)
		bool on[kSkyHandleKinds] = {};         // each handle shown (added 2026-12-14: the place's only on the home; the axis's only with its ball drawn)
		double parent[3] = {};                 // its parent's drawn place: the orbit's focus
		double at[kSkyHandleKinds][3] = {};    // each handle's place, by SkyHandle's number (Body: the body on its drawn orbit now; a circle: a point of
		                                       // it a press can take, the side nearer the eye; the press's own point once pressed, SkyHandle_PressedOn)
		double grip = 0.0;                     // the grips' spacing unit: a grip's half-width at the body's distance from the eye, millimetres
		double half[kSkyHandleKinds] = {};     // each grip's own half-width, millimetres: a share of its own distance from the eye (2026-12-14)
		double scale = 0.0;                    // the orbit's millimetres for a kilometre
		double closestWay[3] = {};             // from the parent toward the closest point, 1 long
		double square[3] = {};                 // square to the orbit's plane, 1 long
		double up[3] = {};                     // square to the system's flat, 1 long
		// THE BALL'S OWN GRIPS (added 2026-12-14): the ball's drawn middle, the axis grip's distance from it, the orbit's quarter way (the way the
		// axis leans), the axis now, and the place grip's distance from it (its two lines are drawn at that distance)
		double ball[3] = {};
		double axisOut = 0.0;
		double quarter[3] = {};
		double axis[3] = {};
		double placeOut = 0.0;
		// THE LEAN'S PLACE (added 2026-12-14), in the orbit's own frame, so the drag can lean it: the body's way from its parent along the orbit's
		// along way and its quarter way, and how far below the ball the grip is (all millimetres, as drawn)
		double leanAlong = 0.0;
		double leanQuarter = 0.0;
		double leanOut = 0.0;
		// A PULSAR'S BEAMS (added 2026-12-14): the axis grip is on the line its beams spin about (sun_light.h SunSums::JetWay), leaned by its beam axis
		// tilt; that line is set from the way to the pulsar from the home, as drawn (beamFrom, 1 long), so the drag keeps the way of its press
		bool pulsar = false;
		double beamFrom[3] = {};
	};

	SkyHandles SkyHandle_Of(StarSystem::System const &system, int64_t clock, StarOrbitLook const &look, int body);

	// The grips' lines: a small diamond at each, the node line from the parent out to the node's grip, the tilt's arm out of that grip;
	// the dragged one (or None) white. The place's grip and its two circles (since 2026-12-14) as the move gizmo lights its own: yellow when
	// dragged, or else when under the pointer (hovered, None for none); the grip lights both circles
	void SkyHandle_Lines(SkyHandles const &handles, SkyHandle dragged, SkyHandle hovered, std::vector<TrackLine> *lines);

	// The grip under the pointer (x, y in the view's pixels): the nearest whose middle on the screen is within kSkyHandlePixels (or its drawn half-width);
	// else (since 2026-12-14) the place's circle whose drawn line is nearest, within kGizmoHitPixels; None for none. The body is never one here: its
	// press is the click on its disc (star_proof_view.cpp)
	SkyHandle SkyHandle_Hit(PickCamera const &camera, SkyHandles const &handles, double x, double y);

	// A CIRCLE PRESSED (added 2026-12-14): its place in *handles becomes the point of its drawn line nearest the press (x, y), so its drag keeps to
	// the side of the ball it was pressed on, as the grip's does. Nothing for any other handle
	void SkyHandle_PressedOn(PickCamera const &camera, SkyHandles *handles, SkyHandle circle, double x, double y);

	// How far (x, y) is from a handle's middle on the screen (the body's too), in pixels; -1 when it isn't on the view. Added 2026-12-12: a press
	// on the selected body clearly nearer its middle than a grip's takes the body (star_proof_view.cpp StarProof_HandlePress)
	double SkyHandle_PixelsFrom(PickCamera const &camera, SkyHandles const &handles, SkyHandle handle, double x, double y);

	// Each grip's middle on the screen, "<name> <x> <y>" joined by "|" (the harness's skyhandles: drag-gizmo finds a grip by it); "" when none shows
	std::string SkyHandle_Places(PickCamera const &camera, SkyHandles const &handles);

	// "least <pixels>": how near the nearest two of the grips (periapsis, apoapsis, node, tilt, and the ball's axis and place since 2026-12-14)
	// are drawn, middle to middle, in whole pixels (the harness's skygrips: a press takes a grip within kSkyHandlePixels, so two nearer than twice
	// that can take the wrong one); "" when fewer than two show. Added 2026-12-12: a moon's grips were drawn within 9 pixels of each other
	std::string SkyHandle_LeastApart(PickCamera const &camera, SkyHandles const &handles);

	// How many of the orbit's four grips a label covers: one drawn with its top left at (x, y), width x height (the view's pixels), over a grip's
	// drawn diamond or kLabelClear pixels round it. 0 when the handles aren't shown. Added 2026-12-12: HOME's words were drawn over a moon's grips
	int SkyHandle_UnderLabel(PickCamera const &camera, SkyHandles const &handles, double x, double y, double width, double height);

	// A GRIP IS NEVER UNDER A LABEL (added 2026-12-12): where a label width x height, meant to start at *x (its top at y), goes so it covers no grip.
	// 1. at *x, if it covers none there; 2. else moved right past each grip it covers, if it then covers none and ends inside the view's width;
	// 3. else on the other side of what it labels, its right end at leftEnd, moved left past each grip it covers, if it then covers none and
	// starts inside the view; 4. else at *x as it was (a view too narrow for it anywhere). Only *x moves: a label keeps its line
	void SkyHandle_LabelOffTheGrips(PickCamera const &camera, SkyHandles const &handles, double width, double height, double viewWidth, double leftEnd,
	                                double y, double *x);

	// THE NODES' LABELS (added 2026-12-14): where the top left of a node grip's label goes (node: Node, the ascending node's "AN", or Falling, the
	// descending node's "DN"), width x height, in the view's pixels: just right of the grip's drawn diamond, its middle level with the grip's, then
	// moved off the orbit's grips (SkyHandle_LabelOffTheGrips; its other side: just left of the diamond). False when that grip isn't shown or isn't
	// ahead of the camera
	bool SkyHandle_NodeLabelAt(PickCamera const &camera, SkyHandles const &handles, SkyHandle node, double width, double height, double viewWidth,
	                           double *x, double *y);

	// THE DRAG: the system with the handle at the pointer (x, y in the view's pixels), from the handles as they were at the press (so the frame of the
	// drag doesn't move under it). The periapsis and apoapsis of an orbit drawn short go only part of the way to the pointer (finer: since
	// 2026-12-12, sky_map_handles.cpp's FineShare). done false: the pointer's line met nothing usable, or the change isn't one the record can hold (the words say).
	// *holding: the grip under the hand now, the pressed one unless a periapsis or apoapsis was dragged past the other end (they trade places, above);
	// the drag goes on being worked from the press with the pressed handle, and the grip is drawn, labelled and named as *holding
	StarEditDone SkyHandle_Drag(StarSystem::System const &system, int64_t clock, int body, SkyHandle handle, SkyHandles const &atPress,
	                            PickCamera const &camera, int32_t x, int32_t y, SkyHandle *holding);

	// The words a drag shows by its grip, its numbers as the settings form takes them (changed 2026-12-12: digits only, no comma between
	// thousands): "periapsis 147095 thousand km (eccentricity 0.203)", "apoapsis ...", "node 28.65" (since 2026-12-14 the descending node's
	// "descending node 208.65, node 28.65": the record keeps the ascending one's), "inclination 33.64", or the body's
	// "mean anomaly 179.9" (degrees, at most two decimals); since 2026-12-14 "axis tilt 23.44" and the place's "latitude and longitude: latitude -53,
	// longitude 141.5, local time 09:57" (its latitude's circle's "longitude only: ...", its meridian's "latitude only: ...")
	std::string SkyHandle_Words(StarSystem::System const &system, int64_t clock, int body, SkyHandle handle);

	// THE MAP'S LOCAL TIME at this clock, in minutes 0 to 1439 (added 2026-12-14): where the map's sun (star_system.h SunOf, the one the game lights it
	// with) stands round the home's spin axis from the map's meridian, 12:00 when it crosses it, the home's day split into 24 hours. -1 when there is
	// none: no sun, the map at a pole (no meridian), or the sun straight along the axis
	int32_t SkyHandle_LocalMinutes(StarSystem::System const &system, int64_t clock);

	// The body's mean anomaly at this clock (the part of its turn gone by since its closest point, as an angle), in hundredths of a degree, 0 to
	// 35999, as the game's PlacesAt works it; -1 for a body with no orbit
	int32_t SkyHandle_MeanAnomaly(StarSystem::System const &system, int64_t clock, int body);
}
