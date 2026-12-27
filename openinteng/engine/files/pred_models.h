// pred_models.h: the Predator's weapons as pick-up models, cut from the game's own Predator model file (AvP #430). Written 2026-12-09 for the AvP
// port. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// WHY. A map can place the Predator's weapons as pick-ups (the game's object_setup.cpp, avpx 8fa78ff6: a data tape named WPPISTOL, WPSPEAR, ...).
// Only the disc has a model file of its own (avp_huds\Disk.RIF). The pistol and the speargun exist only as PARTS of the Predator's own model,
// avp_huds\hnpcpredator.rif (the team's plan for the four pick-up models, read from the player's own install): this cuts those parts out
// and makes them ONE shape a level takes, so Object Placement's Create > Predator Pick-up can put the weapon in a map. Nothing is written to the
// game's files, and nothing of Rebellion's is kept by the editor: the shape is made from the player's own file each time, into the map made.
//
// WHICH PARTS. Each weapon is one of the file's hierarchies, its root section and the sections under it (pistol: "pred + pistol", root "pistol",
// with "Pistol MECH", "Pistol C", "Pistol B", "Pistol A"; speargun: "Speargun", root "staff gun root", with "staff gun rear", "staff barrel",
// "staff pump", "staff spike l", "staff spike r", "staff sight"). A part is taken only when the hierarchy holds it under the root, so it is the
// right Predator's part; its object is found by its name (the file's 341 objects have 341 names: a section several hierarchies share names
// the one object), and its shape by the object's shape number.
//
// THE POSE. Each part as the model's makers built it: its own turn (its OBJHEAD1's) baked into its points, its place less the root's; then the
// parts merged into the root in the list's order (the editor's own Merge Objects sums, model::TurnShapeByTurn and model::MergeShapes, which
// re-centre the merged points on their middle); then the whole turned back by the inverse of the root's turn, so the weapon lies along its
// root's own axes; then times the model file's scale and divided by the level's (each 0.5 to 1: the loader multiplies every point by its own
// file's scale, so the weapon keeps its size in any level). Each turn cuts every coordinate to a whole number toward zero (inteng's sums,
// shape_maths.h RotateByTurn), so after the two turns of the root a point may lie up to 2 units nearer the middle than its file has it.
//
// THE SHAPE. One whole REBSHAPE chunk, made as the editor's Quick-create makes an imported one (shape_import.h ShapeImport_Build): SHPHEAD1 with
// the outside-shape flag 0x1000, no lock user, the given number, the merged counts, radius and extents, the root's version, and no user yet
// (the object's name is added where the object is made); SHPEXTFL with SHPEXTFN (the rescale the points had, the model's scale / the level's; the root's
// version; the file's name) and the file's own picture list (its BMPNAMES as BMPLSTST, its BMNAMEXT, BMNAMVER and RIFFNAME), so every polygon's
// picture number still names the right picture; then SHPCENTR (the middle of the extents and the radius about it, as Merge Objects remakes it),
// SHPRAWVT, SHPVNORM, SHPPNORM, SHPPOLYS and SHPUVCRD (the parts' UV lists in the parts' order, each part's polygons moved up by the lists before
// them, as MergeShapes does). One change of numbers (picture_zero.h): a picture the model file numbers 0 has a free number of that list in the shape, with the
// polygons that named it; `zero` (when asked for) tells what was moved and counted.
//
// THE FILE IS HOSTILE (Tao 3). It comes ALREADY UNPACKED by the caller (level_file.h LevelFile_Unpack, its size bounded first): this never
// unpacks. Every chunk's size is checked as it is walked; a hierarchy is walked at most kPredModelMostDepth deep; an OBJHEAD1 must hold at least
// 61 bytes and a SHPHEAD1 at least 68 before any of it is read; every shape is read by model::ReadShapeModel, which checks every count against
// its bytes. REFUSED in words, nothing given: a file that isn't an unpacked level, no picture list or name, no such hierarchy or root, a part
// the hierarchy doesn't hold under its root, a part with no object or no shape, a heading cut short, a shape that is itself an outside shape
// (SHPEXTFL) or has animation, a morph, a convex shape or merge data (ANIMSEQU, TEXTANIM, SHPMORPH, CONSHAPE, SHPMRGDT: none of the weapons'
// parts has any), UV lists that don't hold what their count says, a level scale outside 0.5 to 1, and any sum the model refuses.
#pragma once

#include <stdint.h>

#include <string>
#include <vector>

#include "picture_zero.h"   // PictureZeroDone: what the cut shape's pictures needed (a picture the file numbered 0)

namespace host
{
	enum class PredWeapon
	{
		Pistol,
		Speargun,
	};

	int const kPredModelMostDepth = 64;   // a hierarchy is walked no deeper (the Predator's is 11 deep)

	// A weapon's parts as this cuts them: its hierarchy, its root section, and every part (the root first), in the order they are merged
	struct PredWeaponParts
	{
		char const *hierarchy;
		char const *root;
		std::vector<char const *> parts;
	};

	PredWeaponParts const &PredModel_Parts(PredWeapon weapon);

	// The weapon's shape from hnpcpredator.rif's unpacked bytes (fileName: the file's name as the level will name it, "hnpcpredator.rif"), for a
	// level of scale levelScale, numbered newShapeNumber: the whole REBSHAPE chunk into *shapeChunk. False, with *why in words and *shapeChunk
	// untouched, on any refusal above
	bool PredModel_Shape(std::vector<char> const &hnpcUnpacked, std::string const &fileName, PredWeapon weapon, double levelScale, int32_t newShapeNumber,
		std::vector<char> *shapeChunk, std::string *why, PictureZeroDone *zero = nullptr);
}
