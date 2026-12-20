// compat.h: THE WINDOWS SAFE-STRING NAMES ONLY THE EDITOR USES, for the Linux build (force-included by tools/inteng-view/CMakeLists.txt). Written 2026-12-19 for AVP_OpenInteng.
// AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code". The game's platform layer already gives _snprintf, _snprintf_s, _stricmp and _strnicmp (avpx/platform/shared/platform_text.h);
// this gives the rest the editor's code names, by the rule MSVC states for each: a copy that does not fit leaves an empty string and says so.
#pragma once

#include <errno.h>
#include <string.h>

inline int strcpy_s(char *destination, size_t size, const char *source)
{
	if (!destination || !size)
	{
		return EINVAL;
	}

	if (!source)
	{
		destination[0] = '\0';
		return EINVAL;
	}

	size_t const length = strlen(source);

	if (length >= size)
	{
		destination[0] = '\0';
		return ERANGE;
	}

	memcpy(destination, source, length + 1);
	return 0;
}
