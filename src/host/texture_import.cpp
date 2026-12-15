// texture_import.cpp: a picture made a texture of the open level, end to end (texture_import.h says the steps and their order). Written 2026-11-23 by
// Melanikus (Vasquez) for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
// Modified 2026-12-14 for the AvP port: a refused import takes back the folders and the file it made (rim_save.h's RimSave_TakeBack).
#include "texture_import.h"

#include <windows.h>

#include <new>   // std::bad_alloc: out of memory refused, never the editor's end

#include <utility>   // std::move
#include <vector>

#include "bitmap_add.h"
#include "image_import.h"
#include "level_file.h"
#include "palette_quantize.h"
#include "rim_save.h"
#include "rim_write.h"

namespace host
{
	namespace
	{
		TextureImportResult Refuse(TextureImportResult result, std::string const &words, std::string *why)
		{
			*why = words;
			return result;
		}
	}

	namespace
	{
		// The steps, as TextureImport_Make says; *onDisk: what step 7 put on the disk (so the guard below can take it back again)
		TextureImportResult MakeUnguarded(OpenLevelFile *level, std::string const &levelFile, std::string const &dataFolder, TextureImportChoice const &choice,
			TextureImportDone *done, std::string *why, RimSaveMade *onDisk);

		// A step's words that start "Import texture" (image_import.cpp's own) said in the caller's: "Replace texture: ..."
		void AsCaller(char const *what, std::string *why)
		{
			static char const kImport[] = "Import texture";

			if (why->compare(0, sizeof(kImport) - 1, kImport) == 0)
			{
				why->replace(0, sizeof(kImport) - 1, what);
			}
		}

		// STEPS 2 TO 5, as TextureImport_MakeRim says: the picture made the bytes of a RIM width x height in *rim; the picture's facts in *done
		TextureImportResult MakeRimUnguarded(std::wstring const &pictureFile, uint32_t width, uint32_t height, model::ImageFitMode mode, bool transparentBars,
			char const *what, std::vector<uint8_t> *rim, TextureImportDone *done, std::string *why)
		{
			std::string const lead = std::string(what) + ": ";

			// THE SIZE FIRST, before it is multiplied: rim_write.h's limits, so the picture's bound below is at most 4 x 512 x 512 = 1,048,576 pixels. Unchecked, a
			// side of 2^31 would make 4 x width x height wrap to 0 in 64 bits, and 0 tells the reader "no bound" (Dietrich's review of 246a4502, SHOULD 1)
			if (!model::RimWrite_SizeIsTaken(width, height))
			{
				return Refuse(TextureImportResult::BadPicture, lead + "a texture is 16 to 512 on a side, its width a multiple of 16, not " + std::to_string(width) + " x " +
					std::to_string(height), why);
			}

			// 2. THE PICTURE, read as hostile input and decoded to at most twice each side, squared (Dietrich's review of e20ccef6, MUST 1, Bishop 2's ruling: the work
			// bounded from the picture's own size before a pixel is decoded): a larger one is scaled down by WIC's own scaler first, so the fit's planes are at most
			// (2 x 512)^2 pixels, 4 MB of BGRA and 32 MB of doubles, whatever the picture's size
			uint64_t const mostPixels = 4ull * width * height;   // in 64 bits: at most 1,048,576 with the size checked
			ImagePixels pixels;

			if (ImageImport_Read(pictureFile, &pixels, why, mostPixels) != ImageImportResult::Done)
			{
				AsCaller(what, why);
				return TextureImportResult::BadPicture;
			}

			done->pictureWidth = pixels.fileWidth;   // the picture's own size, for the words (the fit took it scaled when it was larger than it needed)
			done->pictureHeight = pixels.fileHeight;
			done->width = width;
			done->height = height;

			// 3. THE FIT (a square's sums are ImageFit_Square's own: model_image_fit_test (10))
			std::vector<uint8_t> fitted;
			std::string stepWhy;

			if (!model::ImageFit_Rect(pixels.bgra.data(), pixels.width, pixels.height, width, height, mode, transparentBars, &fitted, &stepWhy))
			{
				return Refuse(TextureImportResult::BadPicture, lead + stepWhy, why);
			}

			// 4. THE PALETTE
			model::QuantizedImage quantized;

			if (!model::PaletteQuantize(fitted.data(), width, height, &quantized, &stepWhy))
			{
				return Refuse(TextureImportResult::BadPicture, lead + stepWhy, why);
			}

			done->coloursIn = quantized.coloursIn;
			done->coloursOut = quantized.palette.size();
			done->reduced = quantized.reduced;
			done->transparent = quantized.transparent >= 0;
			done->partialAlpha = quantized.partialAlpha;

			// 5. THE RIM
			model::RimPicture picture;

			picture.width = width;
			picture.height = height;
			picture.indices = quantized.indices;
			picture.transparent = quantized.transparent;

			for (model::PaletteRgb const &colour : quantized.palette)
			{
				picture.palette.push_back(model::RimRgb{ colour.r, colour.g, colour.b });
			}

			if (model::RimWrite_Stock(picture, rim, &stepWhy) != model::RimWriteResult::Written)
			{
				return Refuse(TextureImportResult::BadPicture, lead + stepWhy, why);
			}

			return TextureImportResult::Imported;
		}
	}

	// OUT OF MEMORY, as TextureImport_Make's: a refusal in words, never the editor's end (nothing is saved here, so nothing is left behind)
	TextureImportResult TextureImport_MakeRim(std::wstring const &picture, uint32_t width, uint32_t height, model::ImageFitMode mode, bool transparentBars,
		char const *what, std::vector<uint8_t> *rim, TextureImportDone *done, std::string *why)
	{
		std::string notSaid;
		TextureImportDone facts;
		char const *const words = what && *what ? what : "Import texture";

		why = why ? why : &notSaid;
		why->clear();

		if (done)
		{
			*done = facts;
		}

		if (!rim)
		{
			return TextureImportResult::BadPicture;   // (a caller's mistake: no words, so nothing here can run out of memory)
		}

		rim->clear();

		try
		{
			TextureImportResult const made = MakeRimUnguarded(picture, width, height, mode, transparentBars, words, rim, &facts, why);

			if (made != TextureImportResult::Imported)
			{
				rim->clear();
			}
			else if (done)
			{
				*done = facts;
			}

			return made;
		}
		catch (std::bad_alloc const &)
		{
			rim->clear();

			try
			{
				*why = std::string(words) + ": there is not the memory to make it, so nothing was made";
			}
			catch (std::bad_alloc const &)
			{
				why->clear();   // (no memory even for the words: the result says it)
			}

			return TextureImportResult::BadPicture;
		}
	}

	// OUT OF MEMORY anywhere in the import (Dietrich's review of e20ccef6, MUST 1: the editor is 32-bit, 2 GB, and nothing caught it) is a refusal in words, never
	// the editor's end, as the level open's is (level_file.cpp OpenLevelFile::Open); what this import had put on the disk by then (the RIM and any folders made
	// for it, running out inside the save included) is taken back, and the level is as it was (it is swapped only in the last step, by ReplaceLevel, which keeps
	// the old level when it can't take the new)
	TextureImportResult TextureImport_Make(OpenLevelFile *level, std::string const &levelFile, std::string const &dataFolder, TextureImportChoice const &choice,
		TextureImportDone *done, std::string *why)
	{
		std::string notSaid;
		RimSaveMade onDisk;   // what this import put on the disk and the level doesn't name yet

		why = why ? why : &notSaid;

		try
		{
			return MakeUnguarded(level, levelFile, dataFolder, choice, done, why, &onDisk);
		}
		catch (std::bad_alloc const &)
		{
			bool const gone = RimSave_TakeBack(&onDisk);

			try
			{
				*why = gone ? "Import texture: there is not the memory to make it, so nothing was imported"
					: "Import texture: there is not the memory to make it: nothing was imported, but what this made on the disk couldn't all be removed";
			}
			catch (std::bad_alloc const &)
			{
				why->clear();   // (no memory even for the words: the result says it)
			}

			return TextureImportResult::BadPicture;
		}
	}

	namespace
	{
	TextureImportResult MakeUnguarded(OpenLevelFile *level, std::string const &levelFile, std::string const &dataFolder, TextureImportChoice const &choice,
		TextureImportDone *done, std::string *why, RimSaveMade *onDisk)
	{
		TextureImportDone result;

		why->clear();

		if (done)
		{
			*done = result;
		}

		if (!level || !level->Level())
		{
			return Refuse(TextureImportResult::NoLevel, "Import texture: no level is open", why);
		}

		// 1. THE NAME
		std::string nameWhy;

		if (!RimSave_EntryName(levelFile, choice.name, &result.entry, &nameWhy))
		{
			return Refuse(TextureImportResult::BadName, "Import texture: " + nameWhy, why);
		}

		// THE SIDE FIRST, before the picture is read (Dietrich's review of 246a4502, SHOULD 1): an import's texture is a square of 128, 256 or 512 (the words are
		// ImageFit_Square's own for a side it won't take); a side of 0 was once refused with no words. MakeRimUnguarded then bounds the picture by it
		if (!model::ImageFit_SideTaken(choice.side))
		{
			return Refuse(TextureImportResult::BadPicture, "Import texture: a texture is 128, 256 or 512 on a side, not " + std::to_string(choice.side), why);
		}

		// 2 TO 5. THE PICTURE MADE A RIM, side x side: the very steps Replace texture takes at an entry's own size (MakeRimUnguarded)
		std::vector<uint8_t> rim;
		TextureImportResult const made = MakeRimUnguarded(choice.picture, choice.side, choice.side, choice.mode, choice.transparentBars, "Import texture", &rim, &result,
			why);

		if (made != TextureImportResult::Imported)
		{
			return made;
		}

		// 6. THE LEVEL WITH THE ENTRY, before anything is saved
		std::string stepWhy;
		std::vector<char> image, withEntry;

		if (!level->BuildLevel(image))
		{
			return Refuse(TextureImportResult::ListRefused, "Import texture: the level's bytes couldn't be built to add the texture to", why);
		}

		model::BitmapAddResult const added = model::BitmapAdd_ToImage(image, result.entry, choice.side, choice.side, &withEntry, &result.index, &stepWhy);

		if (added != model::BitmapAddResult::Added)
		{
			// THE LEVEL NAMES IT ALREADY: said with how to go on (the owner's bug on alpha.6, 2026-11-23, his "silent message"): it is in Texture Map already, and a
			// different picture needs another name
			return Refuse(TextureImportResult::ListRefused, "Import texture: " + stepWhy + (added == model::BitmapAddResult::NameInList ?
				": it is in this level already (Texture Map offers it: Next / Prev Texture, or the chooser); a different picture needs another name in the form's Name" :
				std::string()) + "; nothing was saved", why);
		}

		// 7. THE FILE (its own words start with "Import texture: "). ALREADY THERE with these very bytes (rim_save.h AlreadyThere: the same picture imported
		// before, its level left unsaved, so the list lost the entry but the file stayed; the owner's bug on alpha.6, 2026-11-23): taken as it is, and NEVER
		// deleted below, since this import didn't make it
		// (what it makes is noted in *onDisk as it is made, so a throw from here on, inside the save too, takes it back: TextureImport_Make's guard)
		RimSaveResult const savedHow = RimSave_New(dataFolder, result.entry, rim, &result.savedPath, why, onDisk);

		if (savedHow != RimSaveResult::Saved && savedHow != RimSaveResult::AlreadyThere)
		{
			if (!RimSave_TakeBack(onDisk))
			{
				*why += "; what this made on the disk couldn't all be removed";
			}

			return TextureImportResult::CantSave;
		}

		result.alreadyThere = savedHow == RimSaveResult::AlreadyThere;

		// 8. THE LEVEL SWAPPED, the game's own loader first
		if (level->ReplaceLevel(withEntry) != LevelOpenResult::Opened)
		{
			// what this import made, taken back, so nothing is left half done; a file that was there already isn't noted, so it stays
			bool const gone = RimSave_TakeBack(onDisk);

			return Refuse(TextureImportResult::LevelRefused, "Import texture: the game's own loader wouldn't take the level with the new texture, so the level is as it was" +
				std::string(result.alreadyThere ? ", and graphics\\" + result.entry + " (there before) is left as it was" : gone ?
				", and the file made for it is deleted again" : "; what was made for it on the disk couldn't all be removed"), why);
		}

		// The level names the new file now: it and its folders stay. Nothing from here on asks for memory (the facts are moved, not copied), so nothing can
		// say "nothing was imported" about a texture the level already has
		*onDisk = RimSaveMade();

		if (done)
		{
			*done = std::move(result);
		}

		return TextureImportResult::Imported;
	}
	}

	std::string TextureImport_DoneWords(TextureImportDone const &done)
	{
		std::string words = "Imported " + done.entry + " as texture " + std::to_string(done.index) + (done.alreadyThere ?
			" (its file was already saved, the very same picture: the level's list names it again)" : "") + ": " + std::to_string(done.pictureWidth) + " x " +
			std::to_string(done.pictureHeight) + " made " + std::to_string(done.width) + " x " + std::to_string(done.height) + ", ";

		words += done.reduced ? std::to_string(done.coloursIn) + " colours made " + std::to_string(done.coloursOut) : std::to_string(done.coloursIn) + " colours kept exactly";

		if (done.transparent)
		{
			words += ", one see-through";
		}

		if (done.partialAlpha)
		{
			words += "; " + std::to_string(done.partialAlpha) + " half see-through pixels made wholly one or the other";
		}

		return words + ". Save the level to keep it";
	}

	char const *TextureImportResultWords(TextureImportResult result)
	{
		switch (result)
		{
		case TextureImportResult::Imported:
			return "imported";
		case TextureImportResult::NoLevel:
			return "no level open";
		case TextureImportResult::BadName:
			return "the name is refused";
		case TextureImportResult::BadPicture:
			return "the picture is refused";
		case TextureImportResult::ListRefused:
			return "the level's list can't take it";
		case TextureImportResult::CantSave:
			return "the file couldn't be saved";
		case TextureImportResult::LevelRefused:
			return "the game's loader refused the level";
		}

		return "unknown";
	}
}
