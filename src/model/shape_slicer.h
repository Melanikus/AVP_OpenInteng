// shape_slicer.h: breaks a shape into pieces with straight cuts (auto-frag), with no editor, game or Windows code, so it is tested alone
// (tests/shape_slicer_test.cpp). Written 2026-12-18 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// ONE CUT IS ONE STEP: a mesh and a plane give the part in front of the plane and the part behind it. Every look is only a way of choosing the
// planes (now: planes from the settings and the seed; later: cells, splinters, a pane's rings and rays). The numbers that cross to the screen
// are in shape_pieces.h.
#pragma once

#include "shape_model.h"
#include "shape_pieces.h"
#include "uv_model.h"

#include <string>
#include <vector>

namespace model
{
	// The shape as the editor reads it (shape_model.h, uv_model.h), as one mesh with each corner's texture place. False, with why, when a polygon
	// can't be taken as it is (more than 4 corners, a list of coordinates that doesn't exist or is too short).
	bool PieceMeshFromShape(ShapeModel const &shape, std::vector<UvList> const &uvLists, PieceMesh *mesh, std::string *why);

	// The shape cut into settings.pieces pieces by planes chosen from settings.seed: each piece about its own centre, with that centre's place in the shape's
	// space. The same mesh and settings give the same pieces, byte for byte.
	SliceResult SliceShape(PieceMesh const &shape, SliceSettings const &settings);
}
