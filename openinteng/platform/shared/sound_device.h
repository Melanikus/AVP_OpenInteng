// sound_device.h: THE EDITOR AND A MACHINE WITH NO SOUND DEVICE (Linux). Written 2026-12-20 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// THE FAULT IT ANSWERS: on a Linux machine with no sound device (WSL, a server, a container) the editor's first sound call made OpenAL Soft try ALSA's "default" device, and ALSA wrote about ten lines of its own
// on the terminal for each try; the game's sound code tries again at the next call when the first failed, so a screen that plays sounds (Object Placement's, Acoustic's) wrote 120 lines in 6 seconds, and the
// editor itself said nothing about sound.
// THE ANSWER: the game already chooses its sound system before its first sound call (avpx/platform/linux/platform_sound_posix.cpp, PlatformSound_ChooseDriver): ALSA when "default" opens, OpenAL Soft's own
// null system (no speaker) when it does not, and it asks the question with ALSA's own messages switched off. The editor asks it too, at the place it first opens sound (SoundDevice_Prepare, before the
// first SoundSys_Start); when the answer is "none" the editor says ONE line of its own on the terminal (stderr), in the editor's log file (avp_log.txt) and on the status line (SoundDevice_SayNone), and the sound it plays goes to the null system: silent, with no
// ALSA line at all. Nothing is hidden when a device exists (ALSA is chosen then and says what it says), or when whoever started the editor set ALSOFT_DRIVERS themselves (that choice is kept, and is not "none").
// On Windows these three do nothing: Windows' own sound has no such gap.
#pragma once

namespace host
{
#ifdef OPEN_INTENG_LINUX
	// Before the first SoundSys_Start, from every place that starts it: the game's own choice of sound system, once (later calls do nothing)
	void SoundDevice_Prepare();

	// True when SoundDevice_Prepare found no sound device and chose OpenAL Soft's null system for that (not when ALSOFT_DRIVERS was already set)
	bool SoundDevice_None();

	// After the sound system is started: when there is no device, says "no sound device: the editor runs without sound" once, on the terminal (stderr) and through the sayer below (which gives it to the status line and the log file); else nothing
	void SoundDevice_SayNone();

	// The function that puts the words on the editor's status line and in its log file (editor_main.cpp gives it one); without one the line goes on the terminal only
	void SoundDevice_SetStatusSayer(void (*say)(char const *words));
#else
	inline void SoundDevice_Prepare() {}
	inline bool SoundDevice_None() { return false; }
	inline void SoundDevice_SayNone() {}
	inline void SoundDevice_SetStatusSayer(void (*)(char const *)) {}
#endif
}
