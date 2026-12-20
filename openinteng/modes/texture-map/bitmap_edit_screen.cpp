// bitmap_edit_screen.cpp: TEXTURE MAP'S "RENAME TEXTURE..." AND "REPLACE TEXTURE..." (bitmap_edit_screen.h says what and why). Written 2026-11-29 by Melanikus
// (Vasquez) for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
#include "bitmap_edit_screen.h"

#include <windows.h>

#include <stdint.h>

#include <string>
#include <vector>

#include "bitmap_add.h"            // model::BitmapList_Entries, _EntryAt, _SizeOf, _ShortName
#include "bitmap_edit.h"           // BitmapEdit_IsOwn, _Rename, _Replace: the new file, and the entry pointed at it through the game's loader
#include "dialogs.h"               // Dialogs_Text (inteng's TEXT dialog), Dialogs_Form, Dialogs_Message
#include "editor_shared.h"         // statusWords, editedLevel, openLevelName, theGameFolder
#include "level_file.h"            // OpenLevelFile::BuildLevel
#include "level_file_name.h"       // LevelFileName_WhyRefused: the game's rule for a name from a level (a list's names are the level's: hostile)
#include "nobody_watching.h"       // NobodyWatching: a hidden run, where no dialog may appear
#include "panel_paint.h"           // PanelPaint_SafeText: a list's name shown only in the editor's safe text
#include "rim_save.h"              // RimSave_SuggestedName
#include "rim_write.h"             // model::RimWrite_SizeIsTaken
#include "texture_import.h"        // TextureImport_MakeRim: the RIM made at the texture's own size
#include "texture_import_screen.h" // the import's form (locked to a size), its picker and its widths

int32_t TextureCurrentListIndex(OpenLevelFile *open);   // texture_map_screen.cpp: the current texture's picture number in the level's list, -1 when it has none

namespace
{
	void Say(std::string const &words)
	{
		statusWords = words.c_str();
	}

	// A refusal said where it can't be missed, as the import's are (the owner on alpha.6, 2026-11-23: "a silent message on the bottom"): the status line and
	// inteng's message box
	void SayLoudly(std::string const &words)
	{
		Say(words);
		host::Dialogs_Message(words);
	}

	// A list's name as it is SHOWN (Drake's review of 2a77529c, NIT 2): the names are the level's, so hostile, and are shown only in the editor's safe text;
	// the calls are given the name itself
	std::string Shown(std::string const &name)
	{
		return host::PanelPaint_SafeText(name);
	}

	// THE CURRENT TEXTURE'S ENTRY in the open level's list, by the picture number its polygons give it. False, the reason on the status line, when no level is
	// open, the current texture is no picture of the level's list, or the list doesn't hold that number exactly once
	bool CurrentEntry(std::string const &what, model::BitmapListEntry *entry)
	{
		if (!editedLevel || openLevelName.empty())
		{
			Say(what + ": open a level first (the texture is the open level's)");
			return false;
		}

		int32_t const index = TextureCurrentListIndex(editedLevel);

		if (index < 0)
		{
			Say(what + ": the current texture isn't one of the level's own pictures (a model's own picture stays with its model); pick another with Next / Prev Texture");
			return false;
		}

		std::vector<char> image;
		std::vector<model::BitmapListEntry> entries;

		if (!editedLevel->BuildLevel(image) || !model::BitmapList_Entries(image, &entries) || !model::BitmapList_EntryAt(entries, index, entry))
		{
			Say(what + ": the level's list of pictures doesn't hold the current texture's number, " + std::to_string((long long)index) + ", exactly once");
			return false;
		}

		return true;
	}

	// WHAT A REPLACE IS FOR, from its command to its picture: the entry, its size, whether it is stock, and the level it was asked in
	struct ReplaceAsked
	{
		bool waiting = false;   // a hidden run's Replace waits for a dropped picture
		std::string entry;
		uint32_t width = 0;
		uint32_t height = 0;
		bool stock = false;
		bool unsafeName = false;   // the list's name for it is one the game won't open (level_file_name.h): its slot gets a picture of its own, said so
		std::string level;
	};

	ReplaceAsked replaceAsked;

	// THE LOCKED FORM for a picture: the import's own, at the entry's size; Ok makes the RIM at that size and points the entry at it
	void ReplaceWithPicture(ReplaceAsked const &asked, std::wstring const &picture)
	{
		host::TextureImportLock lock;

		lock.width = asked.width;
		lock.height = asked.height;
		lock.replacing = Shown(asked.entry);   // only for the form's words

		std::string const shown = host::TextureImportScreen_Shown(picture);

		host::Dialogs_Form(host::TextureImportScreen_Form(shown, host::RimSave_SuggestedName(shown), host::TextureImportScreen_LineWidth, lock),
			[picture, lock, asked](int32_t answer, std::vector<host::DialogWidget> const &widgets)
		{
			host::TextureImportAnswers answers;

			if (answer != host::kDialogOk)
			{
				Say("Replace texture: nothing replaced");
				return;
			}

			if (!host::TextureImportScreen_Read(widgets, &answers, lock))
			{
				Say("Replace texture: nothing replaced (the form lost its parts)");
				return;
			}

			// the level asked in, still open (Drake's review of 2a77529c, NIT 1): never an entry of the same name in another level
			if (!editedLevel || openLevelName != asked.level)
			{
				Say("Replace texture: nothing replaced: the level changed while the form was open");
				return;
			}

			model::ImageFitMode const mode = answers.mode == 1 ? model::ImageFitMode::Crop : answers.mode == 2 ? model::ImageFitMode::Stretch : model::ImageFitMode::Fit;
			std::vector<uint8_t> rim;
			host::TextureImportDone done;
			std::string why;
			host::TextureImportResult const made = host::TextureImport_MakeRim(picture, answers.width, answers.height, mode, answers.transparentBars,
				"Replace texture", &rim, &done, &why);

			if (made != host::TextureImportResult::Imported)
			{
				SayLoudly(std::string("Not replaced: ") + host::TextureImportResultWords(made) + (why.empty() ? std::string() : ": " + why));
				return;
			}

			std::string newEntry;

			why.clear();

			host::BitmapEditResult const result = host::BitmapEdit_Replace(editedLevel, theGameFolder, openLevelName, asked.entry, rim, answers.name, &newEntry,
				&why);

			if (result != host::BitmapEditResult::Done)
			{
				SayLoudly(std::string("Not replaced: ") + host::BitmapEditWords(result) + (why.empty() ? std::string() : ": " + Shown(why)));
				return;
			}

			std::string const was = Shown(asked.entry);
			std::string const said = asked.unsafeName ?
				"; the list named it in a way the game won't open, so the level now shows a picture of its own there" :
				asked.stock ? "; " + was + " is Rebellion's picture: this level shows its own in its place, and Steam AvP shows it from graphics\\Custom once the "
				"exported map is pasted" : std::string();

			Say("Replaced " + was + " with " + newEntry + (why.empty() ? std::string() : " (" + why + ")") + "; Texture Map shows the new picture at the next mode "
				"change" + said);
		});
	}
}

void host::BitmapEditScreen_Rename()
{
	model::BitmapListEntry entry;

	replaceAsked = ReplaceAsked();   // a Replace waiting for its picture is given up by another command

	if (!CurrentEntry("Rename texture", &entry))
	{
		return;
	}

	// A NAME THE GAME WON'T OPEN (Tao 3; Drake's review of 2a77529c, MUST 1): no path is made of it and nothing is read through it; its slot can still be given
	// a picture of its own by Replace
	if (char const *const refused = LevelFileName_WhyRefused(entry.name.c_str()))
	{
		Say("Rename texture: the level's list names this picture in a way the game won't open (" + Shown(entry.name) + ": " + refused + "), so it isn't read: "
			"Replace texture gives it a picture of its own");
		return;
	}

	if (!BitmapEdit_IsOwn(theGameFolder, openLevelName, entry.name))
	{
		Say("Rename texture: " + Shown(entry.name) + " is one of Rebellion's pictures, and they keep their names: Replace texture gives this level a picture of its "
			"own in its place");
		return;
	}

	DialogField field;

	field.text = model::BitmapList_ShortName(entry.name);

	std::string const old = entry.name;
	std::string const level = openLevelName;

	Dialogs_Text("Rename texture " + Shown(old) + " (a new file is made; the old one is left):", { field }, [old, level](int32_t answer,
		std::vector<std::string> const &texts)
	{
		if (answer != kDialogOk || texts.empty())
		{
			Say("Rename texture: nothing renamed");
			return;
		}

		// the level asked in, still open (Drake's review of 2a77529c, NIT 1): never an entry of the same name in another level
		if (!editedLevel || openLevelName != level)
		{
			Say("Rename texture: nothing renamed: the level changed while the box was open");
			return;
		}

		std::string newEntry, why;
		BitmapEditResult const result = BitmapEdit_Rename(editedLevel, theGameFolder, openLevelName, old, texts[0], &newEntry, &why);

		if (result != BitmapEditResult::Done)
		{
			SayLoudly(std::string("Not renamed: ") + BitmapEditWords(result) + (why.empty() ? std::string() : ": " + Shown(why)));
			return;
		}

		Say("Renamed " + Shown(old) + " to " + newEntry + (why.empty() ? std::string() : " (" + why + ")") + "; the old file is left in graphics\\Custom");
	});
}

void host::BitmapEditScreen_Replace()
{
	model::BitmapListEntry entry;

	if (!CurrentEntry("Replace texture", &entry))
	{
		return;
	}

	uint32_t width = 0, height = 0;

	model::BitmapList_SizeOf(entry.sizeWord, &width, &height);

	if (!model::RimWrite_SizeIsTaken(width, height))
	{
		Say("Replace texture: " + Shown(entry.name) + " is " + std::to_string((unsigned long long)width) + " x " + std::to_string((unsigned long long)height) +
			", a size no texture can be made at (each side 16 to 512, the width a multiple of 16), so it can't be replaced at its own size");
		return;
	}

	ReplaceAsked asked;

	asked.entry = entry.name;
	asked.width = width;
	asked.height = height;
	// Replace never reads by the old name (it writes a NEW file and points the entry at it), so a name the game won't open may still be given a picture of its own;
	// it is only said otherwise than a stock one
	asked.unsafeName = LevelFileName_WhyRefused(entry.name.c_str()) != nullptr;
	asked.stock = !asked.unsafeName && !BitmapEdit_IsOwn(theGameFolder, openLevelName, entry.name);   // a stock slot is modding: said, never blocked
	asked.level = openLevelName;

	// NOBODY AT THE SCREEN: no dialog may appear (nobody_watching.h), so the command waits for a picture dropped on the window
	if (NobodyWatching())
	{
		asked.waiting = true;
		replaceAsked = asked;
		Say("Replace texture: drop a picture on the window for " + Shown(entry.name) + " (Esc gives it up)");
		return;
	}

	std::wstring picture;

	if (!TextureImportScreen_Pick("Replace texture", &picture))
	{
		return;   // its words are on the status line
	}

	ReplaceWithPicture(asked, picture);
}

bool host::BitmapEditScreen_Waiting()
{
	return replaceAsked.waiting;
}

void host::BitmapEditScreen_Dropped(std::vector<std::wstring> const &paths, size_t listed)
{
	ReplaceAsked const asked = replaceAsked;

	replaceAsked = ReplaceAsked();   // one drop ends the wait, whatever it holds

	if (!asked.waiting)
	{
		return;
	}

	if (!editedLevel || openLevelName != asked.level)
	{
		Say("Replace texture: nothing replaced: the level changed while it waited for the picture");
		return;
	}

	std::wstring picture;

	if (TextureImportScreen_TakePicture(paths, listed, &picture))
	{
		ReplaceWithPicture(asked, picture);
	}
}

bool host::BitmapEditScreen_CancelWait()
{
	bool const was = replaceAsked.waiting;

	replaceAsked = ReplaceAsked();
	return was;
}

void host::BitmapEditScreen_ScreenChanged(size_t was, size_t now)
{
	if (was != now)
	{
		replaceAsked = ReplaceAsked();
	}
}
