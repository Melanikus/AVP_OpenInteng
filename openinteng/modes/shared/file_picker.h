// file_picker.h: THE EDITOR'S OWN FILE PICKER, for the systems whose file dialog is not Windows' (Linux): a list of the names in a folder, drawn by the editor's own dialogs (dialogs.h: the
// list chooser, and a form to type a name or a path into), run by the editor's own frames, so -keys and -picture drive and photograph it as they do every other dialog. Written 2026-12-19
// for the AvP port (Open Inteng on Linux). AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// WHAT IT STANDS IN FOR. Windows' GetOpenFileNameW / GetSaveFileNameW (the Load sound, Import texture and Video Browse buttons) and the shell's folder dialog (the first launch's "Set the game's
// folder now?"). The Linux build's stand-ins for them (openinteng/platform/linux/stand-ins/windows_calls.cpp, first_launch_screen.cpp) put a request here and wait for the answer, so no caller changed. Windows keeps its
// own dialogs: this file is not in its project.
//
// HOW IT RUNS. A picker is MODAL for its caller, as Windows' is: FilePicker_Run opens the first list and runs the editor's frames (FilePicker_UseFrame's, which pump the window, play the -keys script,
// draw the dialogs over a plain frame and show it) until the answer is given or the editor is closing. The frame is the editor's (editor_main.cpp), because the script and the shots are its own.
//
// WHAT THE LIST SHOWS. The folder's names in the order the list dialog gives (a byte-by-byte ascending order): first the rows that are not names ("  Type a name or path...", "  Up one folder",
// in the folder picker "  Use this folder"), then the folders (each with a "/" before it, so they come before the files), then the files that end as the caller's list says (".wav"). A choice
// is made by the keys (Up, Down, Page Up, Page Down, Home, End, Enter, Escape cancels) or a click. A folder opens; a file is the answer (Open) or fills the name (Save).
//
// EVERY NAME FROM THE DISK IS HOSTILE (CODING-STANDARD.md, rule 1; Tao 3). So, in FilePicker_List and FilePicker_Check, the rules, each ours and named:
//   - no shell, no program started, no library: only opendir / readdir / lstat on names that are never put in a command;
//   - a name is taken only when it is 1 to 255 bytes of the letters the editor's font draws (0x20 to 0x7e), has no "/" or NUL, is not "." or "..", and does not start or end with a space; the others are
//     left out and COUNTED, and the list says how many;
//   - a link is never followed: each name is asked with lstat, and only a plain folder opens and only a plain file is picked; a link, a device, a pipe or a socket is not shown;
//   - a folder is read to at most kFilePickerMostNames names; more are left out and said;
//   - a path typed or given is made absolute and cleaned of "." and ".." parts in the text alone (no link is looked through to do it), kept under kFilePickerMostPath bytes, and checked with lstat as
//     a listed name is;
//   - the editor's own refusal is said in words in a message box, and the list comes back.
// What the caller then does with the picked path is its own checks' (the drop's: a plain file, its ending, its size): the picker only never hands over a name it has not checked.
#pragma once

#include <stddef.h>
#include <stdint.h>

#include <functional>
#include <string>
#include <vector>

#include "dialog_box.h"   // DialogFormSpec

namespace host
{
	size_t const kFilePickerMostNames = 20000;     // the most names one folder's list holds
	size_t const kFilePickerMostName = 255;        // the most bytes in a name (the system's own limit)
	size_t const kFilePickerMostPath = 4000;       // the most bytes in a path

	enum class FilePickerMode
	{
		OpenFile,    // one existing file, with one of the endings (any when none are given)
		SaveFile,    // a name for a file in a folder; one that is there is asked about
		Folder,      // one existing folder
	};

	struct FilePickerRequest
	{
		std::string title;                    // the list's title (words as the caller says them)
		std::vector<std::string> endings;     // ".wav": lower case, each with its dot; none: every file
		FilePickerMode mode = FilePickerMode::OpenFile;
		std::string startFolder;              // an absolute folder to start in; none, or one that can't be read: the current folder, else the root
		std::string startName;                // SaveFile: the name first offered
	};

	enum class FilePickerAnswer
	{
		Picked,       // *picked is the path
		Cancelled,    // Escape, or the editor closing
		NoFrames,     // nothing was set to run the frames (FilePicker_UseFrame): no picker could be shown
	};

	// The editor's frame, called over and over while a picker is open: it pumps the window's messages, plays the -keys script, draws the open dialogs and shows the frame. False: the editor is closing, so
	// the picker gives up (Cancelled). Set once, by the editor, before any picker is asked for.
	typedef bool (*FilePickerFrame)(void *context);
	void FilePicker_UseFrame(FilePickerFrame frame, void *context);

	// Asks for one pick and waits for it. *words says why when it was not Picked and there is something to say; *picked is only set when Picked.
	FilePickerAnswer FilePicker_Run(FilePickerRequest const &request, std::string *picked, std::string *words);

	// THE FIRST LAUNCH has no window yet: the editor opens its window and its renderer only after it knows the game's folder, and the picker is what finds it out. So the editor hands over what the
	// first launch needs to show a window of its own (editor_main.cpp makes the three, FilePicker_UseScreen keeps them):
	//   open: the window and the renderer, as far as the dialogs need them (the editor's own font, no game file). False, with the reason, when nobody is at the screen or they can't be made.
	//   close: takes them away again (a "Not now" or a refusal); safe to call when open was never asked.
	//   startAgain: the editor starts itself again from the top, with the same arguments, now that the folder is written. It returns only when it could not.
	// Why start again and not go on: the window and the renderer are then made once, by the one start every run takes, and never twice in one program.
	struct FilePickerScreen
	{
		std::function<bool(std::string *why)> open;
		std::function<void()> close;
		std::function<void()> startAgain;
	};

	void FilePicker_UseScreen(FilePickerScreen const &screen);
	bool FilePicker_OpenScreen(std::string *why);
	void FilePicker_CloseScreen();
	void FilePicker_StartAgain();

	// A form (dialog_box.h) shown and waited for, as the picker is: false when the editor is closing or no frames were set; else *answer is the form's answer (a button's, kDialogOk, kDialogEscape)
	bool FilePicker_AskForm(DialogFormSpec const &spec, int32_t *answer);

	// The words in a message box with Ok, waited for. False when the editor is closing or no frames were set.
	bool FilePicker_Say(std::string const &words);

	// ---- the parts that need no window (tests/file_picker_test.cpp runs them) ----

	// A name from the disk or from a typed path's last part: the rules above
	bool FilePicker_NameIsPlain(std::string const &name);

	// Whether the name ends as one of the endings does, letters of either case (the endings are lower case); true when there are none
	bool FilePicker_HasEnding(std::string const &name, std::vector<std::string> const &endings);

	// A path made absolute (a relative one from `base`), with "." and ".." parts taken out in the text, no trailing "/" but the root's. False, with *why, for a path with a NUL, over kFilePickerMostPath
	// bytes, or a part that is not a plain name (FilePicker_NameIsPlain)
	bool FilePicker_Clean(std::string const &path, std::string const &base, std::string *out, std::string *why);

	// The folder above a clean path ("/" has none: the same back)
	std::string FilePicker_Above(std::string const &folder);

	// The path of a name in a clean folder
	std::string FilePicker_Join(std::string const &folder, std::string const &name);

	enum class FilePickerKind
	{
		Missing,   // nothing there (or no way to ask)
		File,      // a plain file
		Folder,    // a plain folder
		Other,     // a link, a device, a pipe, a socket
	};

	// What a clean path is, asked with lstat (a link is Other, never what it points at)
	FilePickerKind FilePicker_Check(std::string const &path);

	struct FilePickerEntry
	{
		std::string name;
		bool folder = false;
	};

	struct FilePickerListing
	{
		std::vector<FilePickerEntry> entries;   // the folders, then the files that end as asked, each by name in byte order
		size_t leftOutNames = 0;                // names that are not plain (the rules above)
		size_t leftOutKinds = 0;                // links, devices, pipes and sockets
		bool cut = false;                       // the folder held more than kFilePickerMostNames names
	};

	// The names of a clean folder, as the rules above take them. In folder mode only folders are listed. False, with *why, when the folder can't be read.
	bool FilePicker_List(std::string const &folder, FilePickerRequest const &request, FilePickerListing *out, std::string *why);
}
