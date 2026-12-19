// The test for the RIM import page's form (openinteng/modes/texture-map/texture_import_screen.h: TextureImportScreen_Form, TextureImportScreen_Read, TextureImportScreen_IsPicture),
// pure: no Windows call, no editor. Written 2026-11-23 by Melanikus (Dietrich) for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt,
// "AVP_OpenInteng's own code".
//   THE FORM: titled Import texture, its words name the picture, its name box starts with the name given, 128 and Fit ticked and see-through not, Ok and Cancel
//   answering Ok and Escape, every part inside the window, no two parts over each other; 128 x 128 the one size ticked as it opens (Bishop 2, 2026-11-23:
//   the stock levels' habit; 256 and 512 offered plainly, the retail game drawing them at their size, plan R1 settled from its code)
//   READ BACK: as it opens, 128 / Fit / no; ticked otherwise, 512 / Stretch / yes, the name typed; a list that isn't the form's (one part missing) is refused
//   THE SIZE LOCK (Vasquez 2026-11-29, Replace texture): titled Replace texture, the same 19 parts, the size boxes and two labels hidden, the first label saying
//   the size; read back at 128 x 121; refused when read at another size, with a size ticked, with no lock, the import's form with a lock, and a lock no RIM takes
//   THE ENDINGS: .png, .bmp, .jpg and .jpeg, any capitals; .gif, .jpe, .mp4, no ending, and a dot in a folder's name only, refused (.jpg and .jpeg: Drake
//   2026-11-24, the owner's "Add JPEG in beta.0"; red on 2143de03, PNG and BMP only)
// The program gives back a non-zero result if any check failed.

#include <stdio.h>

#include <string>
#include <vector>

#include "texture_import_screen.h"

using namespace host;

static int checksFailed = 0;

static void Check(bool good, std::string const &what)
{
	printf("  %s  %s\n", good ? "ok" : "FAILED", what.c_str());

	if (!good)
	{
		checksFailed++;
	}
}

static bool Inside(DialogRect const &r, DialogFormSpec const &spec)
{
	return r.x >= 0 && r.y >= 0 && r.x + r.width <= spec.width && r.y + r.height <= spec.height;
}

static bool Over(DialogRect const &a, DialogRect const &b)
{
	return a.x < b.x + b.width && b.x < a.x + a.width && a.y < b.y + b.height && b.y < a.y + a.height;
}

int main()
{
	puts("the RIM import page's form");

	DialogFormSpec const spec = TextureImportScreen_Form("wall.png", "wall");

	Check(spec.title == "Import texture" && spec.widgets.size() == 19, "the form: Import texture, 19 parts (" + std::to_string(spec.widgets.size()) + ")");

	if (spec.widgets.size() != 19)
	{
		printf("SOME CHECKS FAILED\n");
		return 1;
	}

	Check(spec.widgets[0].type == DialogWidgetType::Label && spec.widgets[0].text.find("wall.png") != std::string::npos &&
		spec.widgets[0].text.find("graphics\\Custom") != std::string::npos, "its words name the picture and where the texture goes: \"" + spec.widgets[0].text + "\"");
	Check(spec.widgets[2].type == DialogWidgetType::Edit && spec.widgets[2].text == "wall" && spec.widgets[2].most == 32, "its name box starts with the name given, 32 letters at most");

	bool inside = true, apart = true;

	for (size_t i = 0; i < spec.widgets.size(); i++)
	{
		inside = inside && Inside(spec.widgets[i].box, spec);

		for (size_t j = i + 1; j < spec.widgets.size(); j++)
		{
			apart = apart && !Over(spec.widgets[i].box, spec.widgets[j].box);
		}
	}

	Check(inside, "every part inside the window (" + std::to_string(spec.width) + " x " + std::to_string(spec.height) + ")");
	Check(apart, "no two parts over each other");

	// AS WIDE AS ITS WORDS (Drake 2026-11-24: in inteng's own letters the second line ran 32 pixels past the window): with a font 8 pixels a letter, the longest
	// line's words (drawn from 0x12 + 1 in) end inside the window with 0x12 to spare, and the label's box reaches no further than the window; with none, 460
	auto const eight = [](std::string const &line) { return (int32_t)line.size() * 8; };
	DialogFormSpec const wide = TextureImportScreen_Form("a_very_long_picture_name_indeed.png", "wall", eight);
	std::string const second = "and saved under graphics\\Custom: it is offered in Texture Map at once";
	std::string const first = "A texture for the open level, made from a_very_long_picture_name_indeed.png";
	int32_t const longest = (int32_t)(first.size() > second.size() ? first.size() : second.size()) * 8;

	Check(wide.width == longest + 0x24 + 1 && 0x12 + 1 + longest + 0x12 <= wide.width && wide.widgets[0].box.x + wide.widgets[0].box.width <= wide.width,
		"with a font 8 pixels a letter the form is " + std::to_string(wide.width) + " wide: its longest line (" + std::to_string(longest) + ") ends inside, 0x12 to spare");
	Check(TextureImportScreen_Form("w.png", "w", [](std::string const &) { return (int32_t)10; }).width == 460, "words narrower than 460 leave it at 460");
	Check(spec.width == 460, "with no font given, 460 as before");
	Check(spec.widgets[17].type == DialogWidgetType::Button && spec.widgets[17].text == "Ok" && spec.widgets[17].answer == kDialogOk &&
		spec.widgets[18].type == DialogWidgetType::Button && spec.widgets[18].text == "Cancel" && spec.widgets[18].answer == kDialogEscape, "Ok answers Ok, Cancel answers Escape");

	Check(spec.widgets[3].checked && !spec.widgets[5].checked && !spec.widgets[7].checked, "128 x 128 is the size ticked as it opens, 256 and 512 not");

	// READ BACK
	TextureImportAnswers answers;

	Check(TextureImportScreen_Read(spec.widgets, &answers) && answers.name == "wall" && answers.side == 128 && answers.mode == 0 && !answers.transparentBars,
		"as it opens it reads 128, Fit, bars black, the name given");

	std::vector<DialogWidget> changed = spec.widgets;

	changed[2].text = "wall01";
	changed[3].checked = false;   // 128
	changed[7].checked = true;    // 512
	changed[9].checked = false;   // Fit
	changed[13].checked = true;   // Stretch
	changed[15].checked = true;   // see-through
	Check(TextureImportScreen_Read(changed, &answers) && answers.name == "wall01" && answers.side == 512 && answers.mode == 2 && answers.transparentBars,
		"ticked otherwise it reads 512, Stretch, see-through, the name typed");

	std::vector<DialogWidget> shorter(spec.widgets.begin(), spec.widgets.end() - 1);

	Check(!TextureImportScreen_Read(shorter, &answers), "a list of parts that isn't the form's is refused (then nothing is imported)");
	Check(TextureImportScreen_Read(spec.widgets, &answers) && answers.width == 128 && answers.height == 128, "the import's answers carry its side as the width and the height");

	// THE SIZE LOCK (Vasquez 2026-11-29, Texture Map's Replace texture...: design-vasquez-bitmaps-rename-replace.md, edge 1 agreed with Dietrich): a texture that
	// replaces one is made at that one's own size, here the one stock texture that isn't square, 128 x 121
	puts("the form locked to a size, for Replace texture");

	TextureImportLock lock;

	lock.width = 128;
	lock.height = 121;
	lock.replacing = "Custom\\lvl\\old.RIM";

	DialogFormSpec const locked = TextureImportScreen_Form("new.png", "new", nullptr, lock);

	Check(locked.title == "Replace texture" && locked.widgets.size() == 19, "the locked form: Replace texture, the same 19 parts (" + std::to_string(locked.widgets.size()) + ")");

	if (locked.widgets.size() != 19)
	{
		printf("SOME CHECKS FAILED\n");
		return 1;
	}

	Check(locked.widgets[0].text.find("new.png") != std::string::npos && locked.widgets[0].text.find("Custom\\lvl\\old.RIM") != std::string::npos &&
		locked.widgets[0].text.find("own size") != std::string::npos, "its words name the picture, the texture it replaces, and its size: \"" + locked.widgets[0].text + "\"");
	Check(!locked.widgets[3].visible && !locked.widgets[5].visible && !locked.widgets[7].visible && !locked.widgets[3].checked && !locked.widgets[5].checked &&
		!locked.widgets[7].checked, "its three size boxes are hidden, none ticked");
	Check(!locked.widgets[6].visible && !locked.widgets[8].visible && locked.widgets[4].visible && locked.widgets[4].type == DialogWidgetType::Label &&
		locked.widgets[4].text == "the texture's own size, 128 x 121", "the first size label says the size in words, the other two are hidden: \"" + locked.widgets[4].text + "\"");
	Check(locked.widgets[9].visible && locked.widgets[9].checked && locked.widgets[15].visible && locked.widgets[2].text == "new",
		"Fit, the see-through box and the name are as the import has them");

	bool lockedInside = true, lockedApart = true;

	for (size_t i = 0; i < locked.widgets.size(); i++)
	{
		if (!locked.widgets[i].visible)
		{
			continue;
		}

		lockedInside = lockedInside && Inside(locked.widgets[i].box, locked);

		for (size_t j = i + 1; j < locked.widgets.size(); j++)
		{
			lockedApart = lockedApart && (!locked.widgets[j].visible || !Over(locked.widgets[i].box, locked.widgets[j].box));
		}
	}

	Check(lockedInside && lockedApart, "every part shown inside the window, no two over each other");

	TextureImportAnswers lockedAnswers;

	Check(TextureImportScreen_Read(locked.widgets, &lockedAnswers, lock) && lockedAnswers.width == 128 && lockedAnswers.height == 121 && lockedAnswers.side == 0 &&
		lockedAnswers.mode == 0 && lockedAnswers.name == "new", "read with its lock: 128 x 121, Fit, the name given");

	// REFUSED, each for its own reason (then nothing is replaced)
	TextureImportLock square = lock;

	square.height = 128;
	Check(!TextureImportScreen_Read(locked.widgets, &lockedAnswers, square), "the form read with a lock of another size (128 x 128): refused, never read at that size");

	std::vector<DialogWidget> ticked = locked.widgets;

	ticked[5].checked = true;
	Check(!TextureImportScreen_Read(ticked, &lockedAnswers, lock), "the locked form with a size box ticked: refused");
	Check(!TextureImportScreen_Read(locked.widgets, &lockedAnswers), "the locked form read with no lock: refused (no size ticked)");
	Check(!TextureImportScreen_Read(spec.widgets, &lockedAnswers, lock), "the import's form read with a lock: refused (a size ticked, no size words)");

	struct NoRimSize
	{
		uint32_t width, height;
		char const *why;
	};

	NoRimSize const noRim[] = { { 120, 121, "a width not a multiple of 16" }, { 8, 8, "sides under 16" }, { 528, 16, "a width over 512" }, { 16, 513, "a height over 512" } };

	for (NoRimSize const &size : noRim)
	{
		TextureImportLock bad;

		bad.width = size.width;
		bad.height = size.height;
		bad.replacing = "x";
		Check(!TextureImportScreen_Read(TextureImportScreen_Form("p.png", "p", nullptr, bad).widgets, &lockedAnswers, bad),
			"a lock of " + std::to_string(size.width) + " x " + std::to_string(size.height) + " (" + size.why + "), no RIM's size: refused, even on its own form");
	}

	// THE ENDINGS
	Check(TextureImportScreen_IsPicture(L"C:\\pics\\wall.png") && TextureImportScreen_IsPicture(L"C:\\pics\\WALL.BMP") && TextureImportScreen_IsPicture(L"C:\\a.Png"),
		".png and .bmp are taken, any capitals");
	Check(TextureImportScreen_IsPicture(L"C:\\pics\\photo.jpg") && TextureImportScreen_IsPicture(L"C:\\pics\\PHOTO.JPEG") && TextureImportScreen_IsPicture(L"C:\\a.Jpg"),
		".jpg and .jpeg are taken too, any capitals (Drake 2026-11-24, the owner's \"Add JPEG in beta.0\")");
	Check(!TextureImportScreen_IsPicture(L"C:\\pics\\wall.gif") && !TextureImportScreen_IsPicture(L"C:\\pics\\wall.jpe") && !TextureImportScreen_IsPicture(L"C:\\clips\\a.mp4") &&
		!TextureImportScreen_IsPicture(L"C:\\pics\\wall") && !TextureImportScreen_IsPicture(L"C:\\my.png\\wall") && !TextureImportScreen_IsPicture(L"C:\\my.jpg\\wall"),
		".gif, .jpe, .mp4, no ending, and a dot only in a folder's name are not");

	printf(checksFailed ? "SOME CHECKS FAILED\n" : "All checks passed\n");
	return checksFailed ? 1 : 0;
}
