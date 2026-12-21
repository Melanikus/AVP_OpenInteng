// video_system_switch.h: THE SWITCH OF THE VIDEO LIBRARY (video_system_loader.h): whether the editor reads an MP4 through oi_video_system.so, OFF unless the user turned it on. Written 2026-12-21 for
// AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// THE LIBRARY IS CODE THE EDITOR DOES NOT SHIP AND DOES NOT SCAN: it stands on the FFmpeg of the user's own Linux, and that is the user's own risk to take, so it is taken only when asked for. The switch is
// ONE named setting of our own AVP_OpenInteng.ini, [Editor] VideoLibrary=, read only when it is exactly 0 or 1 (anything else keeps it OFF: the file is input from outside). Without it, or without
// the library, or without the system's libraries, an MP4 is refused in words that say which one is missing (video_system_loader.h's words), and nothing is loaded.
// Built only with OI_VIDEO_SYSTEM_LOADER (video_decode_system.cpp).
#pragma once

#include <string>

namespace host
{
	// The switch's setting key in [Editor] of the settings file
	char const *VideoSystem_SwitchKey();   // "VideoLibrary"

	// Reads the key from the settings file ("" or a missing file: OFF). Only exactly "0" and "1" are taken; anything else is OFF and *why names it (null: not wanted).
	bool VideoSystem_ReadSwitch(char const *settingsFile, std::string *why);

	// The switch now (OFF at the start of every run until the editor sets it from the file)
	void VideoSystem_SetOn(bool on);
	bool VideoSystem_IsOn();

	// FOR TESTS: the full path of the library to use instead of the one beside the editor, and a forget of what was loaded (so the next MP4 loads again). "" restores the default.
	void VideoSystem_UsePathForTests(std::string const &path);

	// The words of the refusal while the switch is OFF
	std::string VideoSystem_WordsOff();
}
