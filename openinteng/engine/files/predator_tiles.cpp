// predator_tiles.cpp: the Predator's pick-ups as tiles of the placement picker (predator_tiles.h says what and why). Written 2026-12-09 for the AvP port.
// AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
#include "predator_tiles.h"

#include <new>

#include "level_file.h"         // LevelFile_Unpack: the game's packed files, unpacked by the level open's own reader
#include "pred_models.h"        // PredModel_Shape: the pistol and the speargun cut from the Predator's model
#include "shape_extract.h"      // ShapeExtract_Sha256
#include "shape_file_parts.h"   // a shape chunk made a file the picker draws
#include "shape_identity.h"     // ShapeIdentity_StockFile: Steam's own avp_huds files, by SHA-256
#include "shape_import.h"       // ShapeImport_Read, kShapeImportMostUnpackedBytes

namespace host
{
	char const *const kPredatorTileKind = "Predator pick-up (AvPx)";

	namespace
	{
		// One model file of avp_huds, read as Create reads it: on one handle, then unpacked when the game shipped it packed. *steam: its bytes on the disk are
		// the identity table's row for it. False with *why in words when it can't be used
		bool ReadModelFile(std::string const &gameFolder, char const *name, std::vector<char> *unpacked, std::string *fileName, bool *steam, std::string *why)
		{
			if (gameFolder.empty())
			{
				*why = "no game folder is set";
				return false;
			}

			std::string const folder = gameFolder + (gameFolder.back() == '\\' || gameFolder.back() == '/' ? "" : "\\") + "avp_huds";
			std::vector<char> file;
			ShapeImportResult const read = ShapeImport_Read(folder.c_str(), name, &file, fileName);

			if (read != ShapeImportResult::Done)
			{
				*why = std::string("avp_huds ") + name + ".rif can't be read: " + ShapeImportWords(read);
				return false;
			}

			ShapeIdentityStockFile const *const stock = ShapeIdentity_StockFile("avp_huds", std::string(name) + ".rif");

			*steam = stock && ShapeExtract_Sha256(file) == stock->sha256;

			LevelUnpackResult const unpack = LevelFile_Unpack(file, kShapeImportMostUnpackedBytes, unpacked);

			if (unpack == LevelUnpackResult::NotPacked)
			{
				unpacked->swap(file);
			}
			else if (unpack != LevelUnpackResult::Done)
			{
				*why = std::string("avp_huds ") + name + ".rif is packed, but doesn't unpack safely";
				return false;
			}

			return true;
		}

		// A tile's words when its model file isn't Steam's own bytes (the tile is drawn and placed, with no green border)
		std::string NotSteam(char const *modelFile)
		{
			return std::string("no green border: avp_huds ") + modelFile + " isn't Steam's own file (its SHA-256 isn't the one Steam ships)";
		}
	}

	std::vector<PredatorTile> PredatorTiles_Make(std::string const &gameFolder, double levelScale)
	{
		std::vector<PredatorTile> tiles(3);

		tiles[0].weapon = PredatorTileWeapon::Disc;
		tiles[0].name = "WPDISC";
		tiles[0].what = "disc";
		tiles[0].modelFile = "Disk.RIF";
		tiles[1].weapon = PredatorTileWeapon::Pistol;
		tiles[1].name = "WPPISTOL";
		tiles[1].what = "pistol";
		tiles[1].modelFile = "hnpcpredator.rif";
		tiles[2].weapon = PredatorTileWeapon::Speargun;
		tiles[2].name = "WPSPEAR";
		tiles[2].what = "speargun";
		tiles[2].modelFile = "hnpcpredator.rif";

		try
		{
			// THE DISC: its model file is a shape file already, once unpacked
			{
				std::vector<char> unpacked;
				std::string fileName, why;
				bool steam = false;

				if (ReadModelFile(gameFolder, "Disk", &unpacked, &fileName, &steam, &why))
				{
					tiles[0].file.swap(unpacked);
					tiles[0].steam = steam;
					tiles[0].why = steam ? std::string() : NotSteam("Disk.RIF");
				}
				else
				{
					tiles[0].why = why;
				}
			}

			// THE PISTOL AND THE SPEARGUN: each cut from the Predator's model as Create cuts it (the level's scale; the number is the shape's own, never seen
			// by the picture), then made a file the picker draws
			std::vector<char> model;
			std::string fileName, why;
			bool steam = false;
			bool const haveModel = ReadModelFile(gameFolder, "hnpcpredator", &model, &fileName, &steam, &why);

			for (size_t t = 1; t < tiles.size(); t++)
			{
				PredatorTile &tile = tiles[t];
				std::vector<char> chunk, drawn;
				std::string cutWhy;
				ShapeFileParts parts;

				if (!haveModel)
				{
					tile.why = why;
				}
				else if (!PredModel_Shape(model, fileName, tile.weapon == PredatorTileWeapon::Pistol ? PredWeapon::Pistol : PredWeapon::Speargun,
					levelScale > 0.0 ? levelScale : 1.0, 1, &chunk, &cutWhy))
				{
					tile.why = "its model can't be cut from avp_huds hnpcpredator.rif: " + cutWhy;
				}
				else if (!ShapeFile_PartsOfShapeChunk(chunk, &parts, &cutWhy) || !ShapeFile_FromParts(parts, &drawn))
				{
					tile.why = "its cut model can't be made a picture: " + (cutWhy.empty() ? std::string("a part is too big") : cutWhy);
				}
				else
				{
					tile.file.swap(drawn);   // (only a whole file: one cut short by a lack of memory is never kept)
					tile.steam = steam;
					tile.why = steam ? std::string() : NotSteam("hnpcpredator.rif");
				}
			}
		}
		catch (std::bad_alloc const &)
		{
			for (PredatorTile &tile : tiles)
			{
				if (tile.file.empty() && tile.why.empty())   // (a tile made before memory ran out keeps what it has; the one being made, and those after it, say so)
				{
					tile.steam = false;
					tile.why = "not enough memory to make its model";
				}
			}
		}

		return tiles;
	}

	std::string PredatorTiles_Words(PredatorTile const &tile)
	{
		std::string const placed = "placed as a data tape named " + tile.name + "<n> with no parent: AvPx places it where it stands as the level starts, and Steam's "
			"AvP never draws it";

		if (tile.file.empty())
		{
			return "the Predator's " + tile.what + ", an AvPx pick-up, can't be placed: " + tile.why;
		}

		if (!tile.steam)
		{
			return "the Predator's " + tile.what + ", an AvPx pick-up, " + placed + "; " + tile.why;
		}

		return "green border: the Predator's " + tile.what + ", an AvPx pick-up (its model from Steam's own avp_huds " + tile.modelFile + "), " + placed;
	}

	std::string PredatorTiles_PlacedAs(std::string const &what)
	{
		return "the Predator's " + what + ", AvPx only: a data tape with no parent, which AvPx places where it stands as the level starts (Steam's AvP never "
			"draws it)";
	}
}
