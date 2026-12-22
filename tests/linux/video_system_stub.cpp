// video_system_stub.cpp: A STAND-IN VIDEO LIBRARY FOR THE LOADER'S TEST (video_system_loader_test.cpp). Written 2026-12-21 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
// It speaks oi_video_system.h and holds no FFmpeg. CMake builds it several times, each with one STUB_ define, as a library of its own: a good one, and one for each way a library can be wrong, so the loader's
// refusals are tried against real files that dlopen really loads (or refuses).
//   (none)          the good one: reads a file that begins "FAKE" as 2 pictures of 8 x 8 (picture n is filled with n + 1), with sound;
//   STUB_ABI2       the table says ABI 3 (another number than the editor's 2);            STUB_SHORT      the table says it is 16 bytes;     STUB_NULL_CALL   the table has no frame call;
//   STUB_NULL_TABLE the export gives no table;       STUB_CHECK_FAILS the version check says no (with a sentence full of control characters and too long);
//   STUB_NO_ENTRY   no oi_video_system_table at all (the file is a library, not ours).
// The good one reads a few more first bytes: "FAKX" is refused as too long, "FAKR" as not readable (CANT_READ), "FAKB" opens with a picture bigger than the limits, "FAKN" and "FAKM" say 4,000,000 and 4,000,001 pictures, "FAKZ" says it has a sound and counts none, "FAKS" asks keepGoing and gives Stopped when it says no, "FAKW" opens and
// then every picture is refused with a very long sentence of control characters, "FAKE" is the normal film; anything else is refused as not a video. The film's length is 100 + the ending's length, so
// a test can see the ending crossed. versionWords says how many films were closed ("stub library, closed N"), so a test can see the close.
#include "oi_video_system.h"

#include <stdio.h>
#include <string.h>

#include <atomic>

namespace
{
	std::atomic<int> closedCount(0);
	char versionText[64];

	struct StubFilm
	{
		bool refusesEveryPicture = false;
		bool look = false;         // opened with needSound false: the sound is not walked, so it says there is one and counts none
		int64_t frames = 2;        // "FAKN": 4,000,000 (the most the editor takes), "FAKM": 4,000,001
		bool soundCountsZero = false;   // "FAKZ": says there is a sound and counts none, whatever was asked
		uint32_t width = 8;
		uint32_t height = 8;
		uint32_t endingLength = 0;
		char otherSound = 0;       // "FAKA": the file has a sound of another kind ("mp3") and none the library takes; "FAKH": the same with a name no editor should believe
	};

	// Copies a text the library holds, and only what it holds: the literal's own letters (its length less the NUL), never more than the room it is given. A copy whose length came from a
	// number written beside the text (memcpy(to, "text", 11)) read past the end of the literal when the number was one too big: the sanitizer job found it (2026-12-21)
	template <size_t N>
	void CopyLiteral(char *to, size_t room, char const (&literal)[N])
	{
		memcpy(to, literal, N - 1 < room ? N - 1 : room);
	}

	void Say(char *why, size_t room, char const *text)
	{
		if (why && room > 0)
		{
			snprintf(why, room, "%s", text);
		}
	}

	int Check(char *why, size_t room)
	{
#ifdef STUB_CHECK_FAILS
		char text[600];

		memset(text, 'x', sizeof(text));
		// the literal is cut in two: "\x01found" would be ONE escape (\x01f, a hex escape takes every hex digit after it) and the f of "found" would be lost
		CopyLiteral(text, sizeof(text), "FFmpeg 7\n\x01" "found, built against 6 ");
		text[sizeof(text) - 1] = 0;
		Say(why, room, text);
		return 0;
#else
		(void)why;
		(void)room;
		return 1;
#endif
	}

	int Open(uint8_t const *bytes, size_t size, OiVideoSystemLimits const *limits, OiVideoSystemFilm **film, int32_t *result, char *why, size_t whyRoom)
	{
		*film = nullptr;
		*result = OI_VIDEO_SYSTEM_NOT_A_VIDEO;

		if (size < 4 || memcmp(bytes, "FAK", 3) != 0)
		{
			Say(why, whyRoom, "Import video: the stub library found no film in it");
			return 0;
		}

		if (bytes[3] == 'X')
		{
			*result = OI_VIDEO_SYSTEM_TOO_LONG;
			Say(why, whyRoom, "Import video: the stub library says the film is too long");
			return 0;
		}

		if (bytes[3] == 'R')
		{
			*result = OI_VIDEO_SYSTEM_CANT_READ;
			Say(why, whyRoom, "Import video: the stub library could not read it");
			return 0;
		}

		if (bytes[3] == 'S')
		{
			while (limits->keepGoing && limits->keepGoing(limits->keepGoingData))
			{
			}

			*result = OI_VIDEO_SYSTEM_STOPPED;
			Say(why, whyRoom, "Import video: stopped");
			return 0;
		}

		StubFilm *const made = new StubFilm();

		made->endingLength = (uint32_t)strlen(limits->ending);

		if (bytes[3] == 'B')
		{
			made->width = limits->mostSide + 1;   // more than the editor allowed
		}

		made->refusesEveryPicture = bytes[3] == 'W';
		made->look = limits->needSound == 0;
		made->soundCountsZero = bytes[3] == 'Z';
		made->otherSound = bytes[3] == 'A' || bytes[3] == 'H' || bytes[3] == 'U' ? (char)bytes[3] : 0;
		made->frames = bytes[3] == 'N' ? 4000000 : (bytes[3] == 'M' ? 4000001 : 2);
		*film = reinterpret_cast<OiVideoSystemFilm *>(made);
		*result = OI_VIDEO_SYSTEM_DONE;
		return 1;
	}

	int Info(OiVideoSystemFilm *film, OiVideoSystemInfo *info)
	{
		StubFilm const *const own = reinterpret_cast<StubFilm const *>(film);

		memset(info, 0, sizeof(*info));
		info->width = own->width;
		info->height = own->height;
		info->parWidth = 1;
		info->parHeight = 1;
		info->frames = own->frames;
		info->lengthMs = 100 + own->endingLength;
		info->framesPerSecond = 15;
		info->hasSound = own->otherSound ? 0 : 1;
		info->soundRate = own->otherSound ? 0 : 22050;
		info->soundChannels = own->otherSound ? 0 : 1;
		info->soundSamples = own->look || own->soundCountsZero || own->otherSound ? 0 : 1000;

		if (own->otherSound == 'A')
		{
			CopyLiteral(info->soundCodec, sizeof(info->soundCodec), "mp3");
		}
		else if (own->otherSound == 'H')
		{
			memset(info->soundCodec, 'x', sizeof(info->soundCodec));   // no NUL inside its room: no name at all
		}
		else if (own->otherSound == 'U')
		{
			CopyLiteral(info->soundCodec, sizeof(info->soundCodec), "M\x01p\n3<b>\xff");   // capitals, a control letter, a new line, a tag and a high byte: only the plain lower-case letters and digits stay
		}
		return 1;
	}

	int Frame(OiVideoSystemFilm *film, int64_t n, uint8_t *bgra, size_t room, int64_t *timeUnits, char *why, size_t whyRoom)
	{
		StubFilm const *const own = reinterpret_cast<StubFilm const *>(film);

		if (own->refusesEveryPicture)
		{
			char text[700];

			memset(text, 'w', sizeof(text));
			CopyLiteral(text, sizeof(text), "bad\r\n\x07 picture ");
			text[sizeof(text) - 1] = 0;
			Say(why, whyRoom, text);
			return 0;
		}

		if (n < 0 || n >= 2)
		{
			return 0;   // the film's end: a refusal with no words
		}

		if (room < (size_t)own->width * own->height * 4)
		{
			Say(why, whyRoom, "Import video: the stub library was given too little room");
			return 0;
		}

		memset(bgra, (int)(n + 1), (size_t)own->width * own->height * 4);
		*timeUnits = n * 10000000 / 15;
		return 1;
	}

	int Sound(OiVideoSystemFilm *, int64_t from, int64_t count, int16_t *out, size_t room, char *why, size_t whyRoom)
	{
		if (room < (size_t)count)
		{
			Say(why, whyRoom, "Import video: the stub library was given too little room for sound");
			return 0;
		}

		if (from == 777)
		{
			Say(why, whyRoom, "Import video: the stub library has no sound at 777");
			return 0;
		}

		for (int64_t k = 0; k < count; k++)
		{
			out[k] = (int16_t)((from + k) % 100);
		}

		return 1;
	}

	void Close(OiVideoSystemFilm *film)
	{
		delete reinterpret_cast<StubFilm *>(film);
		closedCount++;
	}

	char const *VersionWords()
	{
		snprintf(versionText, sizeof(versionText), "stub library, closed %d", closedCount.load());
		return versionText;
	}

	OiVideoSystemTable const theTable =
	{
#ifdef STUB_ABI2
		3,
#else
		OI_VIDEO_SYSTEM_ABI,
#endif
#ifdef STUB_SHORT
		16,
#else
		sizeof(OiVideoSystemTable),
#endif
		Check,
		Open,
		Info,
#ifdef STUB_NULL_CALL
		nullptr,
#else
		Frame,
#endif
		Sound,
		Close,
		VersionWords
	};
}

#ifdef STUB_NO_ENTRY
extern "C" OI_VIDEO_SYSTEM_EXPORT int oi_video_system_not_the_name(void)
{
	return 0;
}
#else
extern "C" OiVideoSystemTable const *oi_video_system_table(uint32_t abiWanted)
{
#ifdef STUB_NULL_TABLE
	(void)abiWanted;
	return nullptr;
#else
	(void)abiWanted;
	return &theTable;
#endif
}
#endif
