// oi_video_system_versions.h: WHETHER THE FFMPEG FOUND AT RUN TIME MAY BE USED BY THE VIDEO LIBRARY (oi_video_system.so). Written 2026-12-21 for AVP_OpenInteng. AVP_OpenInteng's own code: see
// License.txt, "AVP_OpenInteng's own code".
//
// The video library is built against one FFmpeg's headers and then runs with whichever FFmpeg the user's system has. It reads FFmpeg's structs field by field, and FFmpeg adds fields at the END
// of a struct in a newer MINOR version of the same major. So a library built for 60.16 that runs on 60.3 would read a field that lies PAST the end of the older FFmpeg's struct: memory that is
// not the struct's. FFmpeg's own rule is the one kept here: the version found must be the SAME MAJOR as the one built against, and NOT OLDER than it (minor and micro together). A newer minor
// or micro of the same major is taken: it only adds. Anything else is refused in words that name the library and both versions.
//
// It is a file of its own, with no FFmpeg header in it, so that the rule can be tried on numbers by a test that has no FFmpeg (tests/linux/video_system_versions_test.cpp). A version is the
// number FFmpeg's own avformat_version() and its like give: major * 65536 + minor * 256 + micro.
#pragma once

#include <stddef.h>
#include <stdio.h>

namespace oi_video_system
{
	inline unsigned VersionNumber(unsigned major, unsigned minor, unsigned micro)
	{
		return (major << 16) | (minor << 8) | micro;
	}

	// 1 when a library of version `found` may be used by code built against version `built`: the same major, and not older. 0 with the sentence in why (at most whyRoom - 1 letters and the
	// NUL; nothing is written when there is no room). The sentence has no "Import video: " in front: the editor's loader puts it there.
	inline int VersionFits(char const *name, unsigned found, unsigned built, char *why, size_t whyRoom)
	{
		unsigned const foundMajor = found >> 16, foundMinor = (found >> 8) & 255, foundMicro = found & 255;
		unsigned const builtMajor = built >> 16, builtMinor = (built >> 8) & 255, builtMicro = built & 255;

		if (foundMajor != builtMajor)
		{
			if (why && whyRoom > 0)
			{
				snprintf(why, whyRoom, "this system's %s is version %u.%u.%u, and the video library was built for version %u: it is not used", name, foundMajor, foundMinor, foundMicro, builtMajor);
			}

			return 0;
		}

		if (found < built)
		{
			if (why && whyRoom > 0)
			{
				snprintf(why, whyRoom, "this system's %s is version %u.%u.%u, older than the %u.%u.%u the video library was built for: it is not used", name, foundMajor, foundMinor, foundMicro, builtMajor,
					builtMinor, builtMicro);
			}

			return 0;
		}

		if (why && whyRoom > 0)
		{
			why[0] = '\0';
		}

		return 1;
	}
}
