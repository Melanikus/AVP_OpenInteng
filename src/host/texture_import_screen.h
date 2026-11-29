// texture_import_screen.h: THE RIM IMPORT PAGE (the owner, 2026-11-23, in alpha.6: "like it can hold drag and drop and create safe .smk videos we want it to drag and
// drop and create .rims"; AvP-docs director/plan-rim-import.md, the UI, Video mode's twin). Written 2026-11-23 by Melanikus (Dietrich) for AVP_OpenInteng, on
// Vasquez's engine (texture_import.h). AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// A PICTURE DROPPED on the editor's window anywhere but the Video screen (where a film goes: video_mode_screen.h), or picked by Texture Map's "Import texture...",
// is checked by the same path rules as a dropped film (video_drop.h VideoDrop_CheckPath: another computer, a device, a stream, a name not on a drive of this
// computer are refused from the letters, before anything opens it), then by its ending (.png, .bmp, .jpg or .jpeg: the engine's own). Then ONE FORM in inteng's look:
// the texture's name (the engine's suggestion first), its size (128, 256 or 512 square), how the picture is made that square (Fit: the whole picture, bars round
// it; Crop: the middle that fills it; Stretch: all of it, out of shape), and whether Fit's bars are see-through. Ok runs the engine's one call
// (TextureImport_Make: the picture read as hostile input, made a square, given a palette, written as a RIM under the data folder's graphics\Custom\<level>\, and
// named in the open level's list); its words go on the status line. Cancel imports nothing.
// THEN IT IS OFFERED IN TEXTURE MAP AT ONCE (plan step 8): the new RIM is loaded into the view (Tex_CreateFromRIM) and given to it with its list index
// (level_view.h LevelView_AddImportedPicture), so Next / Prev Texture and the chooser offer it before the level is saved; a polygon given it is written with
// that index. Once the level is saved and opened again, the game's own loader loads it from the list like any of the level's pictures.
// The level isn't saved here: the editor's own Save writes it, as every other edit.
#pragma once

#include <stddef.h>
#include <stdint.h>

#include <functional>
#include <string>
#include <vector>

#include "dialog_box.h"

namespace host
{
	// The picture endings the page takes (the engine's Stage 1: image_import.h), any capitals
	bool TextureImportScreen_IsPicture(std::wstring const &path);

	// What a drop handed over (VideoDrop_FromHdrop's list, `listed` in all): checked, then the form opened for the one picture; else why not, on the status line
	void TextureImportScreen_Dropped(std::vector<std::wstring> const &paths, size_t listed);

	// The form for that picture (its whole path), over whatever screen is shown; refused in words when no level is open
	void TextureImportScreen_Open(std::wstring const &picture);

	// Texture Map's "Import texture...": Windows' own Open dialog for one .png, .bmp, .jpg or .jpeg, then the form
	void TextureImportScreen_Browse();

	// Windows' own Open dialog for one .png, .bmp, .jpg or .jpeg, titled `title`, the picked file checked as a drop of one is (the drop's path rules, then its
	// ending): true and *picture its whole path; false when nothing was picked or it was refused, the reason on the status line ("Import texture..." and
	// Texture Map's "Replace texture...", bitmap_edit_screen.h)
	bool TextureImportScreen_Pick(char const *title, std::wstring *picture);

	// A drop's files checked as the import checks a picture (the drop's path rules, then its ending): true and *picture its whole path; false, the reason on
	// the status line (Texture Map's Replace texture... waiting for a dropped picture, bitmap_edit_screen.h)
	bool TextureImportScreen_TakePicture(std::vector<std::wstring> const &paths, size_t listed, std::wstring *picture);

	// How wide the font in use draws one line of words (inteng's menu font, else the small one: PanelPass_MenuWidth), for a form as wide as its words
	int32_t TextureImportScreen_LineWidth(std::string const &line);

	// A picture's name as a form shows it: the last part of its path, in the words a dropped file is said in
	std::string TextureImportScreen_Shown(std::wstring const &picture);

	// THE SIZE LOCK, for Texture Map's "Replace texture..." (Vasquez, 2026-11-29; AvP-docs director/design-vasquez-bitmaps-rename-replace.md, edge 1, agreed with
	// Dietrich 11-27): a texture that replaces one keeps that one's own size, so every polygon's mapping stays as it was. 0 x 0 is no lock: the import's own form,
	// as before. replacing is the texture replaced, as the level's list names it (for the form's words)
	struct TextureImportLock
	{
		uint32_t width = 0;
		uint32_t height = 0;
		std::string replacing;
	};

	// The words a locked form says its size in ("the texture's own size, 128 x 121"), the one line Read holds a locked form to
	std::string TextureImportScreen_LockWords(TextureImportLock const &lock);

	// THE FORM, pure (no Windows, no editor state; texture_import_screen_test checks it): pictureWords, the picture's name as shown; name, the texture's name
	// it starts with. Its parts, in this order: the words, the name's label and edit box, the size's three boxes (128 ticked), the way's three (Fit ticked), the
	// see-through box (unticked), Ok, Cancel. lineWidth, when given, is how wide the font in use draws one line of words (the editor's: texture_import_screen.cpp):
	// the form is then as wide as its longest line of words needs, and never narrower than inteng's 460 (Drake 2026-11-24: in inteng's own letters the
	// second line ran 32 pixels past the window, the state line's dialogpast "label 1: right 32", acceptance-texture-import and -jpeg).
	// LOCKED (a lock of a size): titled "Replace texture", its words name the picture and the texture it replaces, the three size boxes and the labels of the
	// second and third are hidden (not drawn, pressed or given to the harness: dialog_box.h's visible), none ticked, and the first size label says the size in
	// words (TextureImportScreen_LockWords). Its 19 parts keep their places, so Read's part numbers hold for both
	DialogFormSpec TextureImportScreen_Form(std::string const &pictureWords, std::string const &name, std::function<int32_t(std::string const &)> const &lineWidth = nullptr,
		TextureImportLock const &lock = TextureImportLock());

	// The form's answers read back from its parts as Dialogs_Form gives them: false when they aren't the form's (then nothing is imported)
	struct TextureImportAnswers
	{
		std::string name;
		uint32_t side = 128;        // the import's square side; 0 for a locked form (its size is width x height)
		uint32_t width = 128;       // the texture's size: the side twice for the import, the lock's own for a locked form
		uint32_t height = 128;
		int mode = 0;               // 0 Fit, 1 Crop, 2 Stretch
		bool transparentBars = false;
	};

	// Read with no lock takes only the import's form (a size ticked); with a lock, only that lock's form: false for a form whose size words aren't the lock's
	// (another size), a size box ticked, or a lock of a size no RIM takes (model/rim_write.h RimWrite_SizeIsTaken: each side 16 to 512, the width a multiple of 16)
	bool TextureImportScreen_Read(std::vector<DialogWidget> const &widgets, TextureImportAnswers *answers, TextureImportLock const &lock = TextureImportLock());
}
