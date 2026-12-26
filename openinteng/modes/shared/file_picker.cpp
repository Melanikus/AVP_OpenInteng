// file_picker.cpp: see file_picker.h. Written 2026-12-19 for the AvP port (Open Inteng on Linux). AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".

#include "file_picker.h"

#include <dirent.h>
#include <errno.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include <algorithm>
#include <functional>

#include "dialog_box.h"
#include "dialogs.h"

namespace host
{
	namespace
	{
		size_t const kMostNamesScanned = 200000;   // the most names readdir is asked for in one folder, kept or not: a folder of millions can't hold the editor
		size_t const kMostShownLetters = 90;       // a row's words are cut here (the choice still names the whole name)
		size_t const kMostTitleFolder = 60;        // the folder's words in the list's title are cut to this many from the end
		size_t const kMostTypedLetters = 500;      // the letters the typed name or path takes

		std::string Lower(std::string text)
		{
			for (char &c : text)
			{
				if (c >= 'A' && c <= 'Z')
				{
					c = (char)(c - 'A' + 'a');
				}
			}

			return text;
		}

		// A name as a row shows it: cut, never changed otherwise (it is plain letters already)
		std::string Shown(std::string const &name)
		{
			return name.size() > kMostShownLetters ? name.substr(0, kMostShownLetters - 3) + "..." : name;
		}

		std::string FolderWords(std::string const &folder)
		{
			return folder.size() > kMostTitleFolder ? "..." + folder.substr(folder.size() - (kMostTitleFolder - 3)) : folder;
		}

		// ---- the picker's state, while one is open ----

		enum class RowKind
		{
			Type,
			Up,
			UseFolder,
			Note,
			Folder,
			File,
		};

		struct Row
		{
			RowKind kind = RowKind::Note;
			std::string name;   // a folder's or file's own name
		};

		struct State
		{
			bool active = false;
			bool done = false;
			bool picked = false;
			FilePickerRequest request;
			std::string folder;       // clean, absolute
			std::string result;
			std::string words;
			std::vector<Row> rows;    // as the list was given them
			uint32_t list = 0;        // the number of the list asked for last (dialogs.h; 0: refused)
		};

		State state;
		FilePickerFrame frameToRun = nullptr;
		void *frameContext = nullptr;

		void ShowFolder();

		void Finish(bool picked, std::string const &path)
		{
			state.done = true;
			state.picked = picked;
			state.result = path;
		}

		// A refusal in words, then the list comes back
		void Refuse(std::string const &words)
		{
			Dialogs_Message(words, []() { ShowFolder(); });
		}

		void Pick(std::string const &path)
		{
			Finish(true, path);
		}

		// A path that the picker has checked is a file or a name for one: asks about a name that is there, in the save mode; else picks it
		void PickFile(std::string const &path, std::string const &name)
		{
			if (state.request.mode == FilePickerMode::SaveFile && FilePicker_Check(path) == FilePickerKind::File)
			{
				Dialogs_Confirm("Replace " + Shown(name) + "?", [path](bool yes) { yes ? Pick(path) : ShowFolder(); }, "No");
				return;
			}

			Pick(path);
		}

		// What was typed in the name box
		void Typed(std::string const &given)
		{
			size_t from = 0, to = given.size();

			while (from < to && given[from] == ' ')
			{
				from++;
			}

			while (to > from && given[to - 1] == ' ')
			{
				to--;
			}

			std::string const text = given.substr(from, to - from);

			if (text.empty())
			{
				ShowFolder();
				return;
			}

			std::string path, why;

			if (!FilePicker_Clean(text, state.folder, &path, &why))
			{
				Refuse(why);
				return;
			}

			FilePickerKind const kind = FilePicker_Check(path);
			std::string const name = path.substr(path.rfind('/') + 1);

			if (kind == FilePickerKind::Other)
			{
				Refuse(Shown(name) + " is a link or a special file: it is not taken");
				return;
			}

			if (kind == FilePickerKind::Folder)
			{
				if (state.request.mode == FilePickerMode::Folder)
				{
					Pick(path);
				}
				else
				{
					state.folder = path;
					ShowFolder();
				}

				return;
			}

			if (state.request.mode == FilePickerMode::Folder)
			{
				Refuse(kind == FilePickerKind::File ? Shown(name) + " is a file; a folder is wanted" : "No folder is named " + Shown(path));
				return;
			}

			if (kind == FilePickerKind::File)
			{
				if (state.request.mode == FilePickerMode::OpenFile && !FilePicker_HasEnding(name, state.request.endings))
				{
					Refuse(Shown(name) + " does not end as " + (state.request.endings.empty() ? std::string("a file here must") : state.request.endings[0]) + " does");
					return;
				}

				PickFile(path, name);
				return;
			}

			// nothing is there: only the save mode makes a name, in a folder that is there, with the ending added when it has none
			if (state.request.mode == FilePickerMode::OpenFile)
			{
				Refuse("No file is named " + Shown(path));
				return;
			}

			std::string const above = FilePicker_Above(path);

			if (FilePicker_Check(above) != FilePickerKind::Folder)
			{
				Refuse("The folder " + Shown(above) + " is not there");
				return;
			}

			std::string made = path;

			if (!state.request.endings.empty() && !FilePicker_HasEnding(name, state.request.endings))
			{
				made += state.request.endings[0];
			}

			Pick(made);
		}

		void OpenTheTypeForm()
		{
			DialogFormSpec spec;

			spec.title = "Name or path";
			spec.width = 520;
			spec.height = 150;

			DialogWidget label;

			label.type = DialogWidgetType::Label;
			label.box = { 0x12, 0x12, spec.width - 0x24, 0x24 };
			label.text = state.request.mode == FilePickerMode::Folder ? "Type the folder's name or path:" : "Type the file's name or path (a name is in the folder shown):";
			spec.widgets.push_back(label);

			DialogWidget edit;

			edit.type = DialogWidgetType::Edit;
			edit.box = { 0x12, 0x3c, spec.width - 0x24, 0x12 };
			edit.text = state.request.mode == FilePickerMode::SaveFile ? state.request.startName : std::string();
			edit.most = kMostTypedLetters;
			spec.widgets.push_back(edit);

			DialogWidget ok;

			ok.type = DialogWidgetType::Button;
			ok.box = { spec.width / 4, 0x6e, 0x32, 0x10 };
			ok.text = "Ok";
			ok.answer = kDialogOk;
			spec.widgets.push_back(ok);

			DialogWidget cancel;

			cancel.type = DialogWidgetType::Button;
			cancel.box = { spec.width / 2, 0x6e, 0x32, 0x10 };
			cancel.text = "Cancel";
			cancel.answer = kDialogEscape;
			spec.widgets.push_back(cancel);

			Dialogs_Form(spec, [](int32_t answer, std::vector<DialogWidget> const &widgets)
			{
				if (answer == kDialogOk && widgets.size() > 1)
				{
					Typed(widgets[1].text);
				}
				else
				{
					ShowFolder();
				}
			});
		}

		void Chosen(int32_t place)
		{
			if (place < 0 || (size_t)place >= state.rows.size())
			{
				Finish(false, std::string());   // Escape
				return;
			}

			Row const row = state.rows[(size_t)place];

			switch (row.kind)
			{
				case RowKind::Type:
					OpenTheTypeForm();
					return;

				case RowKind::Up:
					state.folder = FilePicker_Above(state.folder);
					ShowFolder();
					return;

				case RowKind::UseFolder:
					Pick(state.folder);
					return;

				case RowKind::Note:
					ShowFolder();
					return;

				case RowKind::Folder:
				{
					std::string const child = FilePicker_Join(state.folder, row.name);

					if (FilePicker_Check(child) != FilePickerKind::Folder)
					{
						Refuse(Shown(row.name) + " is not a folder now (it changed, or it is a link)");
						return;
					}

					state.folder = child;
					ShowFolder();
					return;
				}

				case RowKind::File:
				{
					std::string const child = FilePicker_Join(state.folder, row.name);

					if (FilePicker_Check(child) != FilePickerKind::File)
					{
						Refuse(Shown(row.name) + " is not a plain file now (it changed, or it is a link)");
						return;
					}

					PickFile(child, row.name);
					return;
				}
			}
		}

		// The list of the folder in hand, open on the editor's dialogs
		void ShowFolder()
		{
			FilePickerListing listing;
			std::string why;

			if (!FilePicker_List(state.folder, state.request, &listing, &why))
			{
				// the folder can't be read: back up one, and say so; from the root there is nowhere to go, so the picker ends
				std::string const above = FilePicker_Above(state.folder);

				if (above == state.folder)
				{
					state.words = "The folder " + Shown(state.folder) + " can't be read: " + why;
					Finish(false, std::string());
					return;
				}

				state.folder = above;
				Refuse("That folder can't be read: " + why);
				return;
			}

			state.rows.clear();

			std::vector<std::string> shown;
			auto add = [&](RowKind kind, std::string const &name, std::string const &words)
			{
				Row row;

				row.kind = kind;
				row.name = name;
				state.rows.push_back(row);
				shown.push_back(words);
			};

			add(RowKind::Type, std::string(), " Type a name or path...");   // the rows that are not names start with a space, so they come first in the list's byte order

			if (FilePicker_Above(state.folder) != state.folder)
			{
				add(RowKind::Up, std::string(), " Up one folder");
			}

			if (state.request.mode == FilePickerMode::Folder)
			{
				add(RowKind::UseFolder, std::string(), " Use this folder");
			}

			if (listing.leftOutNames > 0)
			{
				add(RowKind::Note, std::string(), "~ (" + std::to_string(listing.leftOutNames) + " names with letters the editor can't draw are not shown)");   // the notes start with a tilde: after every name
			}

			if (listing.leftOutKinds > 0)
			{
				add(RowKind::Note, std::string(), "~ (" + std::to_string(listing.leftOutKinds) + " links and special files are not shown)");
			}

			if (listing.cut)
			{
				add(RowKind::Note, std::string(), "~ (only the first " + std::to_string(kFilePickerMostNames) + " names are shown)");
			}

			for (FilePickerEntry const &entry : listing.entries)
			{
				add(entry.folder ? RowKind::Folder : RowKind::File, entry.name, (entry.folder ? "/" : "") + Shown(entry.name));
			}

			std::string const title = (state.request.title.empty() ? std::string("Pick") : state.request.title) + ": " + FolderWords(state.folder);

			state.list = Dialogs_List(title, shown, [](int32_t place) { Chosen(place); });
		}
	}

	// ---- the parts that need no window ----

	bool FilePicker_NameIsPlain(std::string const &name)
	{
		if (name.empty() || name.size() > kFilePickerMostName || name == "." || name == ".." || name.front() == ' ' || name.back() == ' ')
		{
			return false;
		}

		for (char const c : name)
		{
			unsigned char const u = (unsigned char)c;

			if (u < 0x20 || u > 0x7e || u == '/')
			{
				return false;
			}
		}

		return true;
	}

	bool FilePicker_HasEnding(std::string const &name, std::vector<std::string> const &endings)
	{
		if (endings.empty())
		{
			return true;
		}

		std::string const lower = Lower(name);

		for (std::string const &ending : endings)
		{
			if (!ending.empty() && lower.size() > ending.size() && lower.compare(lower.size() - ending.size(), ending.size(), ending) == 0)
			{
				return true;
			}
		}

		return false;
	}

	bool FilePicker_Clean(std::string const &path, std::string const &base, std::string *out, std::string *why)
	{
		if (path.empty() || path.find('\0') != std::string::npos || path.size() > kFilePickerMostPath)
		{
			*why = path.empty() ? "Nothing was typed" : "That path has a zero in it or is too long";
			return false;
		}

		std::vector<std::string> parts;
		std::string const whole = (path[0] == '/' || base.empty()) ? path : base + "/" + path;

		if (whole.size() > 2 * kFilePickerMostPath)
		{
			*why = "That path is too long";
			return false;
		}

		size_t at = 0;

		while (at <= whole.size())
		{
			size_t const slash = whole.find('/', at);
			size_t const end = slash == std::string::npos ? whole.size() : slash;
			std::string const part = whole.substr(at, end - at);

			if (part.empty() || part == ".")
			{
			}
			else if (part == "..")
			{
				if (!parts.empty())
				{
					parts.pop_back();
				}
			}
			else if (!FilePicker_NameIsPlain(part))
			{
				*why = "A part of that path has letters the editor can't take, or is too long";
				return false;
			}
			else
			{
				parts.push_back(part);
			}

			if (slash == std::string::npos)
			{
				break;
			}

			at = slash + 1;
		}

		std::string clean;

		for (std::string const &part : parts)
		{
			clean += "/" + part;
		}

		if (clean.empty())
		{
			clean = "/";
		}

		if (clean.size() > kFilePickerMostPath)
		{
			*why = "That path is too long";
			return false;
		}

		*out = clean;
		return true;
	}

	std::string FilePicker_Above(std::string const &folder)
	{
		size_t const slash = folder.rfind('/');

		if (slash == std::string::npos || slash == 0)
		{
			return "/";
		}

		return folder.substr(0, slash);
	}

	std::string FilePicker_Join(std::string const &folder, std::string const &name)
	{
		return folder == "/" ? "/" + name : folder + "/" + name;
	}

	FilePickerKind FilePicker_Check(std::string const &path)
	{
		struct stat found;

		if (path.empty() || path[0] != '/' || lstat(path.c_str(), &found) != 0)
		{
			return FilePickerKind::Missing;
		}

		if (S_ISREG(found.st_mode))
		{
			return FilePickerKind::File;
		}

		if (S_ISDIR(found.st_mode))
		{
			return FilePickerKind::Folder;
		}

		return FilePickerKind::Other;
	}

	bool FilePicker_List(std::string const &folder, FilePickerRequest const &request, FilePickerListing *out, std::string *why)
	{
		*out = FilePickerListing();

		DIR *const dir = opendir(folder.c_str());

		if (!dir)
		{
			*why = std::string(strerror(errno));
			return false;
		}

		std::vector<FilePickerEntry> folders, files;
		size_t scanned = 0;

		for (;;)
		{
			errno = 0;

			struct dirent *const one = readdir(dir);

			if (!one)
			{
				break;
			}

			std::string const name(one->d_name);

			if (name == "." || name == "..")
			{
				continue;
			}

			if (++scanned > kMostNamesScanned)
			{
				out->cut = true;
				break;
			}

			if (!FilePicker_NameIsPlain(name))
			{
				out->leftOutNames++;
				continue;
			}

			if (folders.size() + files.size() >= kFilePickerMostNames)
			{
				out->cut = true;
				break;
			}

			FilePickerKind const kind = FilePicker_Check(FilePicker_Join(folder, name));

			if (kind == FilePickerKind::Folder)
			{
				FilePickerEntry entry;

				entry.name = name;
				entry.folder = true;
				folders.push_back(entry);
			}
			else if (kind == FilePickerKind::File)
			{
				if (request.mode != FilePickerMode::Folder && FilePicker_HasEnding(name, request.endings))
				{
					FilePickerEntry entry;

					entry.name = name;
					files.push_back(entry);
				}
			}
			else if (kind == FilePickerKind::Other)
			{
				out->leftOutKinds++;
			}
		}

		closedir(dir);

		auto byName = [](FilePickerEntry const &a, FilePickerEntry const &b) { return a.name.compare(b.name) < 0; };

		std::sort(folders.begin(), folders.end(), byName);
		std::sort(files.begin(), files.end(), byName);
		out->entries = folders;
		out->entries.insert(out->entries.end(), files.begin(), files.end());
		return true;
	}

	// ---- the modal run ----

	void FilePicker_UseFrame(FilePickerFrame frame, void *context)
	{
		frameToRun = frame;
		frameContext = context;
	}

	FilePickerAnswer FilePicker_Run(FilePickerRequest const &request, std::string *picked, std::string *words)
	{
		if (!frameToRun)
		{
			*words = "The file picker has no frames to run in";
			return FilePickerAnswer::NoFrames;
		}

		if (state.active)
		{
			*words = "A file picker is open already";
			return FilePickerAnswer::Cancelled;
		}

		state = State();
		state.active = true;
		state.request = request;

		// where it starts: the folder asked for, else the folder the program runs in, else the root
		std::string start, why;

		if (!request.startFolder.empty() && FilePicker_Clean(request.startFolder, "/", &start, &why) && FilePicker_Check(start) == FilePickerKind::Folder)
		{
			state.folder = start;
		}
		else
		{
			char here[4096];

			state.folder = "/";

			if (getcwd(here, sizeof(here)) && FilePicker_Clean(here, "/", &start, &why) && FilePicker_Check(start) == FilePickerKind::Folder)
			{
				state.folder = start;
			}
		}

		ShowFolder();

		while (!state.done)
		{
			if (!frameToRun(frameContext))
			{
				Dialogs_LetGoList(state.list);   // its own list, up or waiting; never another asker's
				state.done = true;
				state.picked = false;
			}
		}

		bool const picked_ = state.picked;

		if (picked_)
		{
			*picked = state.result;
		}

		*words = state.words;
		state.active = false;
		state.rows.clear();
		return picked_ ? FilePickerAnswer::Picked : FilePickerAnswer::Cancelled;
	}

	// ---- the first launch's window, and the boxes it asks in ----

	namespace
	{
		FilePickerScreen screenMade;

		// One box's answer, kept here and not in the caller's stack: a box left open when the editor closes must not write into a frame that is gone
		struct Asked
		{
			bool done = false;
			int32_t answer = 0;
		};

		Asked asked;

		// The frames run until the box is answered; false when the editor is closing
		bool RunUntilAnswered()
		{
			while (!asked.done)
			{
				if (!frameToRun || !frameToRun(frameContext))
				{
					return false;
				}
			}

			return true;
		}
	}

	void FilePicker_UseScreen(FilePickerScreen const &screen)
	{
		screenMade = screen;
	}

	bool FilePicker_OpenScreen(std::string *why)
	{
		if (!screenMade.open)
		{
			*why = "the editor gave no window for it";
			return false;
		}

		bool const opened = screenMade.open(why);

		// the window the first launch opened (or tried to) is closed by FilePicker_CloseScreen; one that did not open has nothing to close
		return opened;
	}

	void FilePicker_CloseScreen()
	{
		if (screenMade.close)
		{
			screenMade.close();
		}
	}

	void FilePicker_StartAgain()
	{
		if (screenMade.startAgain)
		{
			screenMade.startAgain();
		}
	}

	bool FilePicker_AskForm(DialogFormSpec const &spec, int32_t *answer)
	{
		if (!frameToRun || state.active)
		{
			return false;
		}

		asked = Asked();
		Dialogs_Form(spec, [](int32_t given, std::vector<DialogWidget> const &)
		{
			asked.answer = given;
			asked.done = true;
		});

		if (!RunUntilAnswered())
		{
			return false;
		}

		*answer = asked.answer;
		return true;
	}

	bool FilePicker_Say(std::string const &words)
	{
		if (!frameToRun || state.active)
		{
			return false;
		}

		asked = Asked();
		Dialogs_Message(words, []() { asked.done = true; });
		return RunUntilAnswered();
	}
}
