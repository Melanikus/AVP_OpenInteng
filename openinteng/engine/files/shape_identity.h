// shape_identity.h: WHAT A SHAPE IS, known by its SHA-256 (Option C, the owner's design, 2026-11-23: "we extract those with a deterministic algorithm from
// stock file and... check their SHA and say 'This is a medpack' or 'a pulse rifle' based on extracted chunk signature"; "we don't want to say 'Oh doh, your
// medpack is this chair'"). Written 2026-11-23 by Melanikus (Frost) for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// HOW IT IS KNOWN: shape_extract.h makes each outside shape a stock level holds into its file, deterministically: the same stock bytes give the same file,
// so the same SHA-256, on every Steam install. The table (shape_identity_data.cpp) lists, for every such file made from Steam's own levels, its SHA-256, its
// name, and what the game makes of the objects placing it in those levels (shape_extract.h ShapeExtract_Placements), with the evidence ("health: 186 of 186
// placements"). EXACT MATCHES ONLY: a file whose SHA-256 is in the table is that shape; any other file (a stranger's map, an edited stock level) is UNKNOWN,
// and the mapper names it. No likeness is ever guessed, so a chair can never come out as a medpack. Many rows can name one object: every stock variant is
// its own row.
//
// ANCHORED: a row whose geometry (points, vertex and polygon normals, polygons, texture coordinates) is exactly that of one of Rebellion's own shape files
// we hold (the old tools' package, on our machine only) is "anchored": named by it, its name confirmed. The anchors stay on our side; only the rows ship.
// Every row is confirmed once at release time, by its evidence and a look.
//
// THE PACKAGE'S OWN FILES TOO (Modified 2026-12-09 for the AvP port, asked for as "know the package too"): a player may keep that package (the 'AvP Editing
// Tools v2.0' package's shape_rifs.zip, Fox 2000) in <game>\Tools\shape_rifs, which the lookup order reads before <game>\shape_rifs, so the placement
// picker shows the package's file of a name. Each package file that stands for a row with a green border is a row of its own (levels "Tools/shape_rifs"),
// keyed by its own bytes' SHA-256, with the kind and stock placement of the row it stands for: the very file of that row's geometry, or the same surface
// (the same points, its quads cut in triangles). The maker decides which from the anchors; the rows hold SHA-256s only. They are a LIST OF THEIR OWN
// (kShapeIdentityPackageRows): no stock shape, so only ShapeIdentity_Find reads them, never what counts Steam's shapes (the first launch's missing count).
//
// THE STOCK FILES: the same table lists the 63 levels of avp_rifs and the 23 files of avp_huds as Steam ships them, by size and SHA-256 (made from a copy
// checked against Steam's depot manifests outside the repo: the owner's ruling, "SHA-1 stays out of the repo"), so the first-launch scan can say which of a
// player's files are Steam's own bytes.
//
// MADE BY tests/scenarios/verify_shape_identities ("make" prints the table; "check" says whether the table in the build is what it would make), never by
// hand. Pure: no file, no Windows.
#pragma once

#include <stddef.h>
#include <stdint.h>

#include <string>

namespace host
{
	// ITS STOCK PLACEMENT (Dietrich 2026-11-24, typed placement's furniture: "each shape's own stock placement"): the fields of the stock objects of the row's
	// kind that place exactly that variant, the COMMONEST WHOLE SET of them (never the commonest of each field apart, so a row never mixes two placements),
	// among the kind 62 objects with no light and no target. Read at strategy_fields.cpp's SimpleObjectFields offsets. known false: no such object.
	struct ShapeIdentityPlacement
	{
		bool known;
		int32_t type;            // the strategy's Type (+20) ...
		int32_t extra;           // ... ExtraData (+24) ...
		int32_t mass;            // ... mass (+28), in 100 g ...
		uint32_t integrity;      // ... integrity word (+32), as the file holds it, top bit and all (0x80000002) ...
		uint32_t flags;          // ... and flags word (+36: the flags in bits 0x3, the explosion in 0x30)
		uint32_t same;           // how many of the kind's placements have exactly this set ...
		uint32_t of;             // ... of how many of that kind
	};

	struct ShapeIdentityRow
	{
		char const *sha256;      // of the extracted file: 64 small hex letters
		char const *fileName;    // its plain name ("medbox01.rif"), or a conflict's (<name>_<level>.rif)
		char const *kind;        // the commonest kind of the objects placing it ("health"), or "" when no object places it
		char const *evidence;    // "186 of 186 placements", with any disagreement ("; furniture 4"), or "no object places it"
		bool anchored;           // its geometry is exactly one of Rebellion's own shape files' of that name
		char const *levels;      // the stock levels holding it, ';'-separated ("avp_rifs/Derelict.RIF;avp_rifs/E3demo.rif")
		ShapeIdentityPlacement placement;   // its commonest stock placement (above)
	};

	struct ShapeIdentityStockFile
	{
		char const *folder;      // "avp_rifs" or "avp_huds"
		char const *fileName;    // in small letters ("derelict.rif")
		uint64_t size;
		char const *sha256;
	};

	extern ShapeIdentityRow const kShapeIdentityRows[];
	extern size_t const kShapeIdentityRowCount;
	extern ShapeIdentityRow const kShapeIdentityPackageRows[];   // the old tools' package's own files (above), never counted as stock shapes
	extern size_t const kShapeIdentityPackageRowCount;

	// WHAT A PACKAGE ROW STANDS FOR, one for each package row in the same order (made by the maker with the rows): the stock row whose model it is, and
	// whether it is that row's geometry exactly or the same points with the quads cut in triangles. The placement picker says it on a package tile.
	struct ShapeIdentityPackageOf
	{
		char const *standsFor;   // that stock row's file name ("cabinet_elevator.rif")
		bool sameSurface;        // false: exactly that row's geometry; true: the same points, its quads cut in triangles
	};

	extern ShapeIdentityPackageOf const kShapeIdentityPackageOf[];
	extern ShapeIdentityStockFile const kShapeIdentityStockFiles[];
	extern size_t const kShapeIdentityStockFileCount;

	// The row whose SHA-256 this is (64 small hex letters), a stock row or a package row, or null: unknown
	ShapeIdentityRow const *ShapeIdentity_Find(std::string const &sha256);

	// What a package row stands for (true, *of filled), or false: a stock row, or null. Only a row ShapeIdentity_Find gave from the package list is one.
	bool ShapeIdentity_PackageOf(ShapeIdentityRow const *row, ShapeIdentityPackageOf *of);

	// The stock file of that folder and name (any capitals), or null when Steam ships no file of that name there
	ShapeIdentityStockFile const *ShapeIdentity_StockFile(std::string const &folder, std::string const &fileName);

	// TYPED PLACEMENT (Dietrich 2026-11-23, Bishop's card for beta.0; the owner: "Yes, set the known type"). A new object of a KNOWN shape is made as the game
	// object its kind says, not as a static one. This says which: the game's Type and ExtraData for those kind words.
	// THE CLOSED LIST: only the pickups Steam's 63 levels place, measured by AvP-docs tools/dietrich/kind-fields-survey.js on 2026-11-23:
	//   - health (Type 4), armour (5) and field charge (15), ExtraData 0;
	//   - a weapon (Type 2): pulse rifle 0, smartgun 2, flamethrower 3, SADAR 5, grenade launcher 6, minigun 7, marine pistol 22, frisbee launcher 23;
	//   - its ammo (Type 3): pulse rifle 0, smartgun 2, flamethrower 3, SADAR 5, grenade launcher 6, minigun 7, pulse grenade 8;
	//   - the special pickup (Type 13, ExtraData 0), the security pass (asked for 2026-12-09: "make it a real pickup"). The only stock pair: the two objects of
	//     Type 13 in Steam's 86 files (Nost03_M's secpass01, Genshd1's bypass) are both 13/0. A stock one has a target that its pick-up tells (a door opens); a
	//     new one has none until the mapper gives it one in Strategy Data, so taken, it only disappears.
	// Every one of those stock placements but the special pickup's carries the fields the maker gives a new object anyway: mass 50, integrity 2, flags 1, no
	// target (object_make.h); the special pickup's are below (ShapeIdentity_PlacedWith).
	// The kind must be EXACTLY the words ShapeExtract_KindWords gives one of them. Any other words give false: "static", "furniture", "unknown", a light, a
	// track, words from anywhere else. Then the object stays static (Type 0).
	// So whatever words come in, only a pair from this list ever comes out.
	struct ShapePlacedAs
	{
		int32_t type = 0;    // the AVPSTRAT's Type (its payload's +20)
		int32_t extra = 0;   // its ExtraData (+24)
	};

	bool ShapeIdentity_PlacedAs(std::string const &kind, ShapePlacedAs *as);

	// THE WHOLE STRATEGY A KNOWN SHAPE'S NEW OBJECT IS MADE WITH (typed placement, Dietrich 2026-11-24: HAND 2 adds furniture). True for:
	//   - a pickup of the closed list above (ShapeIdentity_PlacedAs on the row's kind): its Type and ExtraData, and the maker's own fields, mass 50,
	//     integrity 0x80000002, flags 1, which every stock placement of those kinds has; the special pickup takes its stock ones instead, integrity
	//     0x80000015 (above 20: indestructible, as the game reads it) and flags 0x2, as both stock objects of Type 13 hold;
	//   - FURNITURE (Type 1, ExtraData 0): a row whose kind is exactly "furniture" and whose commonest stock placement is known and is Type 1, ExtraData 0, takes
	//     THAT placement's own mass, integrity word and flags word (each shape its own: a desk 1000, a chair 40, over 922 stock placements), each checked
	//     against what the game and the old editor allow first: mass 0 to 65535, the integrity word's top bit set and nothing between it and its low 8 bits,
	//     the flags word only its flags (0x3) and explosion (0x30) bits. A placement outside those is not used, and the object stays static.
	// Anything else gives false, *with left as a static object's (Type 0, ExtraData 0, mass 50, integrity 0x80000002, flags 1).
	struct ShapePlacedWith
	{
		int32_t type = 0, extra = 0, mass = 50;
		uint32_t integrity = 0x80000002u, flags = 1;
	};

	bool ShapeIdentity_PlacedWith(ShapeIdentityRow const *row, ShapePlacedWith *with);

	// What a new object of that row's shape is made as, in words for the status line and the placement picker (null: a shape the table doesn't know):
	//   "placed as health (the game's Type 4, ExtraData 0)"
	//   "placed as furniture (the game's Type 1, ExtraData 0; stock mass 1000, integrity 8, 2 of 2 placements)"
	//   "placed as static (Type 0), as stock places it"                                   (the kind is "static")
	//   "placed as static (Type 0): its stock kind is video screen, which placement doesn't set"   (any other kind)
	//   "placed as static (Type 0): no stock object places it"                          (a row with no kind)
	//   "placed as static (Type 0): its shape is not one the editor knows"               (null)
	std::string ShapeIdentity_PlacedAsWords(ShapeIdentityRow const *row);
}
