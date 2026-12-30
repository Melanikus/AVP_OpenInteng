// star_ring.h (written 2026-12-30 for the AvP port): A PLANET'S RING, set in Sky Map's settings form for a planet (star_edit.cpp EditSettings) and tuned in a form of
// its own (star_edit.cpp TuneTheRing). AVPXSYST layout 7 (avpx avpx/game/weather-water/star_system.h, struct Ring) carries it, and the game draws it on the
// sky (avpx sky_ring.h). This file is the forms' sums: the drop-down's rows, the numbers as text, and typed text back into a ring. AVP_OpenInteng's own code:
// see License.txt.
//
// A MATERIAL IS WHERE A RING STARTS: picking one copies the game's own numbers for it (sky_ring.h MaterialRing) into the planet, and every number can then be
// changed. The level keeps the numbers, not only the name, so a ring looks the same after a material is changed in a later AvPx. A ring whose material this
// editor doesn't know (made by a later one) is kept and shown under its own name, and its numbers can be tuned like any other's.
//
// WHAT IS TYPED IS HOSTILE, as everything typed is: a number is figures, with a point and as many figures after it as the row takes, inside the row's own range,
// and the whole ring is judged at the end by the game's own rule (StarSystem::RingProblem). Nothing here writes: the form's Ok hands the system to the one
// write (star_edit.h, WRITING).

#pragma once

#include <stddef.h>

#include <string>
#include <vector>

#include "star_system.h"

namespace host
{
	// THE DROP-DOWN'S ROWS: "None", the game's materials by their words, in the game's order, and, for a ring of a material this editor doesn't know, a last row with
	// that material's own name. StarRing_ChoiceOf: the row a ring is on
	std::vector<std::string> StarRing_Choices(StarSystem::Ring const &ring);
	int StarRing_ChoiceOf(StarSystem::Ring const &ring);

	// The box's words for a ring: its row's, and " (tuned)" after them when its numbers are no longer the material's own
	std::string StarRing_Words(StarSystem::Ring const &ring);

	// Whether any number of the ring differs from its material's own; never for no ring, nor for a material this editor doesn't know (it can't say)
	bool StarRing_Tuned(StarSystem::Ring const &ring);

	// The ring a pick in the drop-down makes: none for row 0, a material's own numbers for its row; the ring as it was for its unknown material's row, and
	// for a row the list doesn't have
	StarSystem::Ring StarRing_Picked(StarSystem::Ring const &ring, int choice);

	// THE TUNING FORM'S ROWS, in the form's order: inner edge, outer edge, tilt, its direction, colour, brightness, density, number of bands, gap width
	size_t const kStarRingRows = 9;
	std::vector<std::string> StarRing_Labels();
	std::vector<std::string> StarRing_Numbers(StarSystem::Ring const &ring);

	// The rows as typed put into *ring, everything else of it (its bands, its fine ringlets) left. True when the game would take the ring they make; false, with *why
	// naming the row that is wrong and *ring left as it was, for anything else
	bool StarRing_FromTyped(std::vector<std::string> const &typed, StarSystem::Ring *ring, std::string *why);

	// Whether body `body` can be given a ring in the form: a planet of the system. (The game draws a planet's alone. A moon's, in a level made elsewhere, is
	// kept as it is)
	bool StarRing_CanWear(StarSystem::System const &system, int body);

	// The ring of body `body` set in *system. False, with *words saying why and *system left as it was, for a body that can't wear one or a ring the game
	// refuses
	bool StarRing_Set(StarSystem::System *system, int body, StarSystem::Ring const &ring, std::string *words);

	// What changed between two rings, for the status line: "" when nothing did, "ring None to Saturn's" when the material did, "ring tuned" when only numbers did
	std::string StarRing_ChangeWords(StarSystem::Ring const &was, StarSystem::Ring const &now);
}
