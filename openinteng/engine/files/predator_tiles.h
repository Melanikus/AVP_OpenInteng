// predator_tiles.h: THE PREDATOR'S PICK-UPS AS TILES OF THE PLACEMENT PICKER (AvP #430). Asked 2026-12-09, "should we see the pred's extracted
// pickups too?" in Choose Shape, and answered "Both": Create > Predator Pick-up (AvPx)... stays, and the placement picker (Object Placement > Create > With
// shape > Choose) shows them as tiles too. Written 2026-12-09 for the AvP port. AVP_OpenInteng's own code: see License.txt,
// "AVP_OpenInteng's own code".
//
// WHAT THE TILES ARE. Three tiles, WPDISC, WPPISTOL and WPSPEAR (the names the game's rule reads, so the object made from one is WPDISC1, WPPISTOL1, ...),
// first in the picker's weapons & pickups group. They are not files of the picker's folders, nor shapes of the level. Each is drawn from the very shape
// Create makes, read from the player's own game folder the way Create reads it:
//   - the disc: avp_huds\Disk.RIF, the game's thrown-disc model. The game ships it packed (REBCRIF1), so it is unpacked by the level open's own reader
//     (level_file.h LevelFile_Unpack: the unpacked size is asked first and held to kShapeImportMostUnpackedBytes) and drawn as the file it then is;
//   - the pistol and the speargun: avp_huds\hnpcpredator.rif, unpacked the same way, cut by pred_models.h PredModel_Shape at the level's scale, as Create
//     cuts it, and that one shape made a file the picker draws (shape_file_parts.h).
// A tile is placed by Create's own maker (editor_main.cpp): a data tape named WP<WORD><n> with its parent-none link, following the pointer as every picker
// tile does.
//
// THE GREEN BORDER says the editor knows what the tile places. These tiles place a Predator pick-up because of what the tile is; their MODEL is known only
// when its file is Steam's own bytes: the identity table's row for that avp_huds file (shape_identity.h ShapeIdentity_StockFile), compared with the SHA-256
// of the file as it is on the disk (packed, as Steam ships it; the unpacked bytes have another SHA-256). A file with other bytes still gives its tile, placed
// the same way, with no green border and words saying why.
//
// MADE ONCE A VISIT, AFTER THE PICKER'S LOOK AT THE FILES: never inside kShapePickerMostLookMs, which is the stock tiles' time to be read and known. Measured
// 2026-12-09 with Steam's files: about 2 MB read, 3 MB unpacked and two cuts take under 0.1 s.
//
// THE FILES ARE HOSTILE (Tao 3): each is read on one handle by shape_import.h ShapeImport_Read (a plain file, one name, at most kShapeImportMostBytes),
// unpacked with its size bounded first, cut by PredModel_Shape (every size checked), and drawn by shape_thumb.h ShapeThumb_Read (every count checked). A
// tile whose model can't be made keeps its tile, with the words why, and is not placed.
#pragma once

#include <string>
#include <vector>

namespace host
{
	enum class PredatorTileWeapon
	{
		Disc,
		Pistol,
		Speargun,
	};

	struct PredatorTile
	{
		PredatorTileWeapon weapon = PredatorTileWeapon::Disc;
		std::string name;         // the tile's name and its objects' base: "WPDISC", "WPPISTOL", "WPSPEAR"
		std::string what;         // in words: "disc", "pistol", "speargun"
		std::string modelFile;    // its model's file in avp_huds, as the words name it: "Disk.RIF", "hnpcpredator.rif"
		bool steam = false;       // that file is Steam's own bytes: the tile has a green border
		std::vector<char> file;   // what its picture is drawn from (shape_thumb.h ShapeThumb_Read's bytes); empty when its model can't be made
		std::string why;          // why its model can't be made, or why it has no green border; "" when it is drawn with one
	};

	// The three tiles, in the order they are shown (disc, pistol, speargun), from <gameFolder>\avp_huds for a level of scale levelScale. It never fails as a
	// whole: a tile whose model can't be made has an empty file and says why
	std::vector<PredatorTile> PredatorTiles_Make(std::string const &gameFolder, double levelScale);

	// What the picker's tile says under the pointer, after "<name>: ": why it has a green border, or why not, or why it can't be placed
	std::string PredatorTiles_Words(PredatorTile const &tile);

	// What a placed one was made as, for the words when it is put down: "the Predator's disc, AvPx only: ..."
	std::string PredatorTiles_PlacedAs(std::string const &what);

	// The kind its tile shows in the picker's state line (pickertyped): "Predator pick-up (AvPx)"
	extern char const *const kPredatorTileKind;
}
