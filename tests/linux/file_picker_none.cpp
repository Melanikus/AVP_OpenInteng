// file_picker_none.cpp: what a test that opens no window gives the file picker's one outside name (host::FilePicker_Run, which windows_calls.cpp's file dialogs call): the answer the editor gives when it
// has no frames to show a picker in. Written 2026-12-20 for the Linux tests.
#include <string>

#include "file_picker.h"

host::FilePickerAnswer host::FilePicker_Run(host::FilePickerRequest const &, std::string *, std::string *)
{
	return host::FilePickerAnswer::NoFrames;
}
