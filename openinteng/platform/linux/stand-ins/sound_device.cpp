// sound_device.cpp: the editor's part of "no sound device" on Linux (platform/shared/sound_device.h says what and why). Written 2026-12-20 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt,
// "AVP_OpenInteng's own code".
#ifdef OPEN_INTENG_LINUX

#include "sound_device.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <string>

#include "platform_sound_posix.h"

namespace
{
	bool prepared = false;
	bool none = false;
	bool said = false;
	void (*statusSayer)(char const *) = nullptr;

	char const kNoSoundWords[] = "no sound device: the editor runs without sound";
}

void host::SoundDevice_Prepare()
{
	if (prepared)
	{
		return;
	}

	prepared = true;

	// whoever started the editor and set ALSOFT_DRIVERS themselves has chosen: that is kept (the game's function keeps it too), and is not "no device"
	char const *const before = getenv("ALSOFT_DRIVERS");
	bool const chosenByTheUser = before != nullptr && before[0] != '\0';

	// the game's own choice: a Hudson run is a word of the game's command line (the editor has none: an empty line), so it is ALSA when "default" opens and the null system when it does not
	PlatformSound_ChooseDriver(std::string());

	char const *const after = getenv("ALSOFT_DRIVERS");

	none = !chosenByTheUser && after != nullptr && strcmp(after, "null") == 0;
}

bool host::SoundDevice_None()
{
	return none;
}

void host::SoundDevice_SayNone()
{
	if (!none || said)
	{
		return;
	}

	said = true;
	fprintf(stderr, "AVP_OpenInteng: %s\n", kNoSoundWords);

	if (statusSayer)
	{
		statusSayer(kNoSoundWords);
	}
}

void host::SoundDevice_SetStatusSayer(void (*say)(char const *words))
{
	statusSayer = say;
}

#endif
