// video_decode_system.cpp: THE THREE ffmpeg:: NAMES (ffmpeg_decoder.h) MADE BY THE VIDEO LIBRARY, in the place of the static wrapper (video_decode_ffmpeg.cpp): the dispatcher (video_decode_dispatch.cpp)
// sees the same names and is not rewritten. Written 2026-12-21 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// Built only with OI_VIDEO_SYSTEM_LOADER, which stands in for OI_FFMPEG_DECODER (the two are never both built). The editor then holds NO FFmpeg: an MP4 is refused in words until the user has switched the
// library on (video_system_switch.h) and the library and the system's FFmpeg are there; the first MP4 after that loads the library, once, and a library that could not be loaded is tried again at the next MP4
// (the user may have installed the missing package since).
#ifdef OI_VIDEO_SYSTEM_LOADER

#include "ffmpeg_decoder.h"
#include "video_system_loader.h"
#include "video_system_switch.h"

#include <ctype.h>
#include <string.h>

#include <atomic>
#include <mutex>

#include <windows.h>   // GetPrivateProfileStringA, the settings file


namespace host
{
	namespace
	{
		std::atomic<bool> switchedOn(false);

		std::mutex &LoadLock()
		{
			static std::mutex lock;

			return lock;
		}

		std::shared_ptr<VideoSystem> &Loaded()
		{
			static std::shared_ptr<VideoSystem> system;

			return system;
		}

		std::string &PathForTests()
		{
			static std::string path;

			return path;
		}

		// THE ENDINGS, in one place: the words of the status line are made from this list (with their dots, as the game's films decoder's ".smk, .bik" has them)
		char const *const kEndings[] = { ".mp4", ".m4v", ".mov" };
	}

	char const *VideoSystem_SwitchKey()
	{
		return "VideoLibrary";
	}

	bool VideoSystem_ReadSwitch(char const *settingsFile, std::string *why)
	{
		if (!settingsFile || !settingsFile[0])
		{
			return false;
		}

		char text[16] = "";
		char const missing[] = "missing";

		// a text longer than the room is cut, so it is neither 0 nor 1
		GetPrivateProfileStringA("Editor", VideoSystem_SwitchKey(), missing, text, sizeof(text), settingsFile);

		if (strcmp(text, missing) == 0 || strcmp(text, "0") == 0)
		{
			return false;
		}

		if (strcmp(text, "1") == 0)
		{
			return true;
		}

		if (why && why->empty())
		{
			*why = VideoSystem_SwitchKey();   // not 0 and not 1: the switch stays OFF and the key is named
		}

		return false;
	}

	void VideoSystem_SetOn(bool on)
	{
		switchedOn = on;
	}

	bool VideoSystem_IsOn()
	{
		return switchedOn;
	}

	void VideoSystem_UsePathForTests(std::string const &path)
	{
		std::lock_guard<std::mutex> hold(LoadLock());

		PathForTests() = path;
		Loaded().reset();
	}

	std::string VideoSystem_WordsOff()
	{
		return "Import video: an MP4 is read through the video library of your own computer's FFmpeg, and that is switched off (the setting " + std::string("VideoLibrary") + " in [Editor] of AVP_OpenInteng.ini, 0 or 1)";
	}

	namespace ffmpeg
	{
		char const *EndingsWords()
		{
			static std::string const words = []()
			{
				std::string made;

				for (char const *const ending : kEndings)
				{
					made += made.empty() ? "" : ", ";
					made += ending;
				}

				return made;
			}();

			return words.c_str();
		}

		bool TakesEnding(std::string const &name)
		{
			for (char const *const ending : kEndings)
			{
				size_t const length = strlen(ending);

				if (name.size() >= length)
				{
					bool same = true;

					for (size_t k = 0; k < length; k++)
					{
						same = same && (char)tolower((unsigned char)name[name.size() - length + k]) == ending[k];
					}

					if (same)
					{
						return true;
					}
				}
			}

			return false;
		}

		VideoImportResult Open(uint8_t const *bytes, size_t size, VideoDecodeLimits const &limits, std::unique_ptr<VideoDecoder> *out, std::string *why)
		{
			if (out)
			{
				out->reset();
			}

			if (sizeof(void *) < 8)   // the library is 64-bit only: a 32-bit editor says so first (turning the switch on would change nothing)
			{
				if (why)
				{
					*why = VideoSystem_WordsSmallEditor();
				}

				return VideoImportResult::NotAVideo;
			}

			if (!VideoSystem_IsOn())
			{
				if (why)
				{
					*why = VideoSystem_WordsOff();
				}

				return VideoImportResult::NotAVideo;
			}

			std::shared_ptr<VideoSystem> system;

			{
				std::lock_guard<std::mutex> hold(LoadLock());

				if (!Loaded())
				{
					std::string const path = PathForTests().empty() ? VideoSystem_DefaultPath() : PathForTests();
					std::string words;

					Loaded() = VideoSystem_Load(path, &words);

					if (!Loaded())
					{
						if (why)
						{
							*why = words;
						}

						return VideoImportResult::NotAVideo;
					}
				}

				system = Loaded();
			}

			return system->Open(bytes, size, limits, out, why);
		}
	}
}

#endif
