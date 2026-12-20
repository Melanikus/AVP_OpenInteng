// texture_import_form.cpp: THE RIM IMPORT PAGE'S FORM, pure (texture_import_screen.h: its parts, their reading back, the picture endings; no Windows call, no
// editor state, so host_texture_import_form_test links only it). Written 2026-11-23 by Melanikus (Dietrich) for AVP_OpenInteng. AVP_OpenInteng's own code:
// see License.txt, "AVP_OpenInteng's own code".
#include "texture_import_screen.h"

#include "rim_write.h"   // model::RimWrite_SizeIsTaken: the size a RIM takes, which a locked form's size must be

namespace
{
	// THE FORM'S PARTS, by their place in the spec (TextureImportScreen_Form makes them in this order; TextureImportScreen_Read reads them back so)
	size_t const kWords = 0, kNameEdit = 2, kSideFirst = 3, kModeFirst = 9, kSeeThrough = 15, kParts = 19;
	uint32_t const kSides[3] = { 128, 256, 512 };
	char const *const kSideWords[3] = { "128 x 128", "256 x 256", "512 x 512" };
	char const *const kModeWords[3] = { "Fit (all of it, bars round it)", "Crop (the middle that fills it)", "Stretch (all of it, out of shape)" };

	host::DialogWidget Part(host::DialogWidgetType type, host::DialogRect box, std::string const &text)
	{
		host::DialogWidget w;

		w.type = type;
		w.box = box;
		w.text = text;
		return w;
	}

	// A lock of a size (texture_import_screen.h TextureImportLock): 0 x 0 is none, the import's own form
	bool Locked(host::TextureImportLock const &lock)
	{
		return lock.width != 0 || lock.height != 0;
	}
}

bool host::TextureImportScreen_IsPicture(std::wstring const &path)
{
	size_t const dot = path.find_last_of(L'.');

	if (dot == std::wstring::npos || path.find_first_of(L"\\/", dot) != std::wstring::npos)
	{
		return false;
	}

	std::wstring ending = path.substr(dot);

	for (wchar_t &c : ending)
	{
		c = (c >= L'A' && c <= L'Z') ? (wchar_t)(c - L'A' + L'a') : c;
	}

	// the import's own endings (image_import.h ImageImport_KindOfName: the engine decides again by the bytes): .jpg and .jpeg too since 2026-11-24 (Drake, the owner's
	// "Add JPEG in beta.0")
	return ending == L".png" || ending == L".bmp" || ending == L".jpg" || ending == L".jpeg";
}

std::string host::TextureImportScreen_LockWords(TextureImportLock const &lock)
{
	return "the texture's own size, " + std::to_string(lock.width) + " x " + std::to_string(lock.height);
}

host::DialogFormSpec host::TextureImportScreen_Form(std::string const &pictureWords, std::string const &name, std::function<int32_t(std::string const &)> const &lineWidth,
	TextureImportLock const &lock)
{
	// inteng's TEXT dialog's look (400 wide; a label 0x12 in, its edits 0x1e in at 0x12 a row; Ok and Cancel a quarter and a half across, 0x32 x 0x10),
	// widened to 460 for the three ways' words
	DialogFormSpec spec;
	bool const locked = Locked(lock);
	// REPLACE TEXTURE's words (a locked form): what is replaced, by what, and that the size is the replaced texture's own, so every polygon keeps its mapping
	std::string const words = locked ?
		"A texture to replace " + lock.replacing + ", made from " + pictureWords + "\nat that texture's own size and saved under graphics\\Custom: every polygon keeps its mapping" :
		"A texture for the open level, made from " + pictureWords + "\nand saved under graphics\\Custom: it is offered in Texture Map at once";

	// AS WIDE AS ITS WORDS (Drake 2026-11-24, as the Save video form, video_mode.cpp): the label's words start 0x12 + 1 in (Dialogs_Draw draws a label from its
	// box's x + 1), and its longest line must end inside the window with the same 0x12 to spare: so the width is that line's, in the font in use, plus 0x24 + 1,
	// and never under 460. Each line is measured on its own (a label is drawn a line under a line).
	int32_t width = 460;

	for (size_t start = 0; lineWidth && start <= words.size();)
	{
		size_t const end = words.find('\n', start);
		std::string const line = words.substr(start, end == std::string::npos ? std::string::npos : end - start);
		int32_t const needs = lineWidth(line) + 0x24 + 1;

		width = needs > width && needs < 4096 ? needs : width;   // a line can't make a window wider than a screen can be
		start = end == std::string::npos ? words.size() + 1 : end + 1;
	}

	spec.title = locked ? "Replace texture" : "Import texture";
	spec.width = width;
	spec.widgets.push_back(Part(DialogWidgetType::Label, { 0x12, 0x12, width - 0x24, 0x24 }, words));

	int32_t y = 0x3c;

	spec.widgets.push_back(Part(DialogWidgetType::Label, { 0x1e, y, 0x60, 0x12 }, "Name"));

	DialogWidget edit = Part(DialogWidgetType::Edit, { 0x80, y, 0x110, 0x12 }, name);

	edit.most = 32;   // RimSave_EntryName's most for a texture's name
	spec.widgets.push_back(edit);
	y += 0x1e;

	for (int s = 0; s < 3; s++)
	{
		DialogWidget box = Part(DialogWidgetType::Check, { 0x1e + s * 0x80, y, 12, 12 }, std::string());

		box.group = 0;
		box.checked = !locked && s == 0;   // 128, the default: the stock levels' habit (1,376 of the 1,377 textures their lists name); the retail game draws 256 and
		                                   // 512 at their size too (plan R1, settled from its code 2026-11-23: BMHD's width and height taken as they are)
		box.visible = !locked;             // LOCKED: no size to pick (dialog_box.h: a part not visible is not drawn, pressed or given to the harness)
		spec.widgets.push_back(box);

		DialogWidget label = Part(DialogWidgetType::Label, { 0x1e + s * 0x80 + 0x10, y, 0x6c, 0x12 }, kSideWords[s]);

		if (locked)
		{
			// the first label says the size in words, the whole row wide (where the three boxes were); the other two are hidden
			label.visible = s == 0;
			label.box = s == 0 ? DialogRect{ 0x1e, y, width - 0x3c, 0x12 } : label.box;
			label.text = s == 0 ? TextureImportScreen_LockWords(lock) : label.text;
		}

		spec.widgets.push_back(label);
	}

	y += 0x1e;

	for (int m = 0; m < 3; m++)
	{
		DialogWidget box = Part(DialogWidgetType::Check, { 0x1e, y, 12, 12 }, std::string());

		box.group = 1;
		box.checked = m == 0;   // Fit: nothing of the picture lost
		spec.widgets.push_back(box);
		spec.widgets.push_back(Part(DialogWidgetType::Label, { 0x1e + 0x10, y, 0x150, 0x12 }, kModeWords[m]));
		y += 0x14;
	}

	DialogWidget seeThrough = Part(DialogWidgetType::Check, { 0x1e, y + 4, 12, 12 }, std::string());

	seeThrough.checked = false;   // black bars, as the engine's default
	spec.widgets.push_back(seeThrough);
	spec.widgets.push_back(Part(DialogWidgetType::Label, { 0x1e + 0x10, y + 4, 0x150, 0x12 }, "Fit's bars see-through"));
	y += 0x24;

	DialogWidget ok = Part(DialogWidgetType::Button, { spec.width / 4, y, 0x32, 0x10 }, "Ok");
	DialogWidget cancel = Part(DialogWidgetType::Button, { spec.width / 2, y, 0x32, 0x10 }, "Cancel");

	ok.answer = kDialogOk;
	cancel.answer = kDialogEscape;
	spec.widgets.push_back(ok);
	spec.widgets.push_back(cancel);
	spec.height = y + 0x3c;
	return spec;
}

bool host::TextureImportScreen_Read(std::vector<DialogWidget> const &widgets, TextureImportAnswers *answers, TextureImportLock const &lock)
{
	bool const locked = Locked(lock);

	if (!answers || widgets.size() != kParts || widgets[kWords].type != DialogWidgetType::Label || widgets[kNameEdit].type != DialogWidgetType::Edit ||
		widgets[kSeeThrough].type != DialogWidgetType::Check)
	{
		return false;
	}

	// a lock of a size no RIM takes is no form's: nothing could be made at it (each side 16 to 512, the width a multiple of 16)
	if (locked && !model::RimWrite_SizeIsTaken(lock.width, lock.height))
	{
		return false;
	}

	answers->name = widgets[kNameEdit].text;
	answers->side = 0;
	answers->mode = -1;

	bool sizeTicked = false;

	for (int s = 0; s < 3; s++)
	{
		DialogWidget const &box = widgets[kSideFirst + (size_t)s * 2];
		bool const ticked = box.type == DialogWidgetType::Check && box.checked;

		sizeTicked = sizeTicked || ticked;
		answers->side = ticked ? kSides[s] : answers->side;
	}

	if (locked)
	{
		// THE LOCKED FORM ONLY: no size ticked, and its size words this lock's own (a form made for another size is refused, never read at this one's)
		DialogWidget const &sizeWords = widgets[kSideFirst + 1];

		if (sizeTicked || sizeWords.type != DialogWidgetType::Label || sizeWords.text != TextureImportScreen_LockWords(lock))
		{
			return false;
		}

		answers->side = 0;
		answers->width = lock.width;
		answers->height = lock.height;
	}
	else
	{
		answers->width = answers->side;
		answers->height = answers->side;
	}

	for (int m = 0; m < 3; m++)
	{
		DialogWidget const &box = widgets[kModeFirst + (size_t)m * 2];

		answers->mode = box.type == DialogWidgetType::Check && box.checked ? m : answers->mode;
	}

	answers->transparentBars = widgets[kSeeThrough].checked;
	return (locked || answers->side != 0) && answers->mode >= 0;
}
