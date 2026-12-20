// sky_map_balls.h: SKY MAP'S ORBITS AS A LITTLE MODEL OF THE STAR SYSTEM: each body drawn as a small ball with its own look, as the game's
// sky draws it, and a globe of stars round the whole system in place of the sky's colour (asked for on 2026-12-08: "I want little spheres
// with versions of the shader, background should be star field"). The drawing is the renderer's (avpx avpx/renderer/shared/editor_sky_map.h, renderer.h
// R_SetEditorBalls and R_SetEditorStarGlobe); this says what each ball is. Written 2026-12-08 for AVP_OpenInteng. AVP_OpenInteng's own code:
// see License.txt, "AVP_OpenInteng's own code".
//
// WHAT EACH BALL IS, as the game's sky works it out for a body on its sky (avpx sun_light.cpp, DrawTheSystemsBodies), so a body looks the
// same in both:
// - where and how big: the orbits' own drawing of it (star_orbit_sums.h StarOrbitMark: its middle and its half-width), so a click on it and
//   the white box round the selected one keep meaning what they did;
// - a star glows in its own colour; a planet or a moon is lit on the side that faces the star giving it the most light (star_system.h
//   LightOf, on the true places at the clock, as SkyFrom picks it), its colour times that star's, its dark side keeping a fiftieth of the light;
//   a planet wider than 50,000 km is a gas giant, with bands round its spin axis (the record's axis tilt, as SkyFrom turns it);
// - A PLANET'S OR A MOON'S AIR (added 2026-12-08; AVPXSYST layout 3, Body::airKind and airTint): since 2026-12-14 over its face, no longer a
//   rim glow round it (avpx skyBodyLook.fxh, THE AIR SEEN FROM SPACE): the game's own numbers for that air (sun_light.h SunSums::AirOf: what
//   one thickness of it takes of each colour, and what its haze lets through), its clear sky in its tint, or its air's own day sky when the
//   tint is 0, and clouds over that from a clouds' picture beside the editor (sky_map_balls.cpp, ITS CLOUDS);
// - THE PULSAR (added 2026-12-08): the star the game's sky draws as the pulsar is its own kind of ball (avpx
//   editorPulsarBall.psh, the sky's own pulsarLook.fxh): its disc with the cells on its face, its glow, and its two beams, turning as the
//   sky's do. Its beams point as the game's do (sun_light.h SunSums::JetWay: once a turn one beam points straight at the world the map
//   stands on), from the way to it from HOME as drawn, so a beam sweeps over the home ball on the screen;
// - THE BLACK HOLE (added 2026-12-08): when the level's sun is a black hole (its sun record, as the game put it on:
//   SunLight_IsHole), the map's sun (star_system.h SunOf, the star the game makes the hole) is its own kind of ball (avpx
//   editorHoleBall.psh, the sky's own holeLook.fxh): its dark shadow, its disc of turning gas with the far half's arch, its rim and its
//   glow, in the colour and at the strength the level's sun gives it, drawn as the sky draws a hole at night (always, under a hole), so it
//   matches the gold standard at a sun record's own settings. Its gas turns as the
//   sky's does, 8 times a minute of real time (SunSums::HoleTurnedAt), the real time read from the clock, so a held clock holds it;
// - THE WAY TO ITS STAR is taken between the two as DRAWN, so the lit side faces the star on the screen.
// The stars round the system are seeded by the system's name: each system its own sky, the same every frame.

#pragma once

#include <stdint.h>

#include <vector>

#include "star_orbit_sums.h"
#include "star_system.h"

namespace host
{
	// Each frame the orbits are shown with a system read (star_proof_view.cpp, StarProof_Frame, after the orbits are drawn): the balls of the
	// bodies drawn (marks), at the clock the orbits were drawn at, and the star globe. False when the card can't draw them (the balls' shader
	// couldn't be made): then nothing is set, and the plain solids are drawn as before
	bool SkyMapBalls_Frame(StarSystem::System const &system, int64_t clock, std::vector<StarOrbitMark> const &marks);

	// No balls and no star globe: each frame before the orbits are drawn (so a level with no system shows none), and when the level is shown
	void SkyMapBalls_Off();

	// THE EMPTY VIEW (a level with no star system yet, before its first star): no balls, and the star globe all the same, with the number of a system
	// with no name, so the space the system will be made in is space, not the sky's colour
	void SkyMapBalls_EmptySpace();

	// THE SUMS, on their own (no renderer): one ball for each mark, as SkyMapBalls_Frame sends them. A mark whose body isn't one of the
	// system's is left out
	struct SkyMapBall
	{
		int body;             // its number in the system (the mark's)
		int32_t at[3];        // its middle, in the level's world places (the mark's)
		int32_t radius;       // the mark's half-width, at least 1
		int look;             // 0 a star, 1 a planet or a moon, 2 a gas giant (renderer.h kEditorBallStar, kEditorBallPlanet, kEditorBallGiant)
		uint32_t colour;      // ARGB
		float toLamp[3];      // to the star that lights it, between the two as drawn, in the level's world; 0s for a star or none
		float darkSide;       // a fiftieth, as the sky's
		float axis[3];        // its spin axis, in the level's world; the pulsar's: the way one of its beams points (0s: no beams)
		float reach;          // how far its drawing reaches, in its radii (renderer.h EditorBall::reach); 0: its look's own
		float beams;          // the pulsar's beams' size, in its radii on the card (avpx editorPulsarBall.psh), 0 for none or any other ball
		float extra[4];       // its kind's own four numbers (renderer.h EditorBall::extra); a black hole's: how far its gas has turned, 0 to
		                      // under 1, its disc's tilt, how many times its colour its disc is drawn less 1, and its shadow's share
		                      // of its radius. The
		                      // pulsar's first is its beams (SkyMapBalls_Frame gives it). A planet's or a moon's (since 2026-12-14): its
		                      // air's clear sky's colour, 0 to 1, and 1 for an air (0s for none)
		float airLoss[4];     // its air (added 2026-12-14): what one thickness of it takes of red, green and blue, and what its haze lets
		                      // through (SunSums::AirOf's lossInOneAir and raysKept); 0s for none
		float cloudColour[3]; // its clouds' colour, 0 to 1 (added 2026-12-14); 0s for no air
		float cloudTurn;      // how far its clouds have gone round it east by its wind (star_air.h StarAir_WindOf), 0 to under 1 (added 2026-12-14)
		float haze;           // how bright its haze's slightest halo is, 0 to 1, 0 for none (added 2026-12-14)
		float haloLook[4];    // its halo (added 2026-12-14): its colour, 0 to 1, and how far it reaches in its radii (sun_light.h SunSums::HaloLookOf)
	};

	// turnedOf: each body's turn as the game's sky draws it as a pulsar (sun_light.h SunLight_PulsarTurnedOf), 0 to under 1, by its number
	// in the system; -1 for a body the sky draws as no pulsar (any number of pulsars since 2026-12-14). sunIsAHole: the level's sun is a black hole (SunLight_IsHole), holeColour its colour (ARGB) and holeStrength
	// its strength as drawn (percent), as the game put the level's sun on. Given, not read here, so these sums stay on their own
	std::vector<SkyMapBall> SkyMapBalls_Make(StarSystem::System const &system, int64_t clock, std::vector<StarOrbitMark> const &marks,
		std::vector<float> const &turnedOf, bool sunIsAHole, uint32_t holeColour, int holeStrength);

	// THE STAR THAT LIGHTS a place of the system (kilometres, its frame, as StarSystem::PlacesAt gives them): the star or pulsar giving
	// it the most light on the true places (SkyFrom's rule; a black hole lights nothing); -1 for none. places: every body's, at the clock
	int SkyMapBalls_Lamp(StarSystem::System const &system, StarSystem::Way const places[], StarSystem::Way at);

	// A BALL'S LIGHT ON A FACE TURNED SO (added 2026-12-14, for the ships): facing, the cosine between the face and the way to its star;
	// toEye, between the face and the way to the eye. The same sum as the ball shader's (avpx shaders skyBodyLook.fxh BodyLook), which
	// a triangle coloured here can't run: the same dark side, soft day line and dimmer rim
	float SkyMapBalls_Light(float facing, float toEye);

	// The system's own number for its star globe: from its name, each letter mixed in (FNV-1a), so the same name always gives the same sky
	uint32_t SkyMapBalls_Seed(StarSystem::System const &system);
}
