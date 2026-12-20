// file_picker_none.cpp: what a test that opens no window gives the file picker's one outside name (host::FilePicker_Run, which windows_calls.cpp's file dialogs call): the answer the editor gives when it
// has no frames to show a picker in. Written 2026-12-20 for the Linux tests.
#include <string>

#include "file_picker.h"

host::FilePickerAnswer host::FilePicker_Run(host::FilePickerRequest const &, std::string *, std::string *)
{
	return host::FilePickerAnswer::NoFrames;
}

// The path cleaner (host::FilePicker_Clean) that video_drop.cpp's Linux branch calls on a dropped name: file_picker.cpp, which holds the real one, also holds the picker's dialogs, which a test with no
// window does not link. This stand-in gives the path back as it came, so a test that drops a plain, already clean name (/tmp/film.mp4) reaches the checks after it; it does NOT try the cleaner.
bool host::FilePicker_Clean(std::string const &path, std::string const &, std::string *out, std::string *)
{
	*out = path;
	return true;
}
