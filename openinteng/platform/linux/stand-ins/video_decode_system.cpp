// video_decode_system.cpp: THE THREE ffmpeg:: NAMES (ffmpeg_decoder.h) MADE BY THE VIDEO LIBRARY, in the place of the static wrapper (video_decode_ffmpeg.cpp): the dispatcher (video_decode_dispatch.cpp)
// sees the same names and is not rewritten. Written 2026-12-21 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// Built only with OI_VIDEO_SYSTEM_LOADER, which stands in for OI_FFMPEG_DECODER (the two are never both built). The editor then holds NO FFmpeg, and THERE IS NO SWITCH: the first MP4 opened loads the library
// (once), and when it cannot be used the import says why in words (video_system_loader.h has them all: a 32-bit editor, no library beside the editor, a system library that is missing and named, another
// version, a library of another ABI). A library that could not be loaded is tried again at the next MP4 (the user may have installed the missing package since).
#ifdef OI_VIDEO_SYSTEM_LOADER

#include "ffmpeg_decoder.h"
#include "video_system_loader.h"
#include "video_system_test_path.h"

#include <ctype.h>
#include <string.h>

#include <mutex>

#ifndef OI_VIDEO_SYSTEM_TEST_PATH
#include "logstring.h"
#endif

namespace host
{
	namespace
	{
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

#ifdef OI_VIDEO_SYSTEM_TEST_PATH
		std::string &PathForTests()
		{
			static std::string path;

			return path;
		}
#endif

		// THE ENDINGS, in one place: the words of the status line are made from this list (with their dots, as the game's films decoder's ".smk, .bik" has them)
		char const *const kEndings[] = { ".mp4", ".m4v", ".mov" };
	}

#ifdef OI_VIDEO_SYSTEM_TEST_PATH
	void VideoSystem_UsePathForTests(std::string const &path)
	{
		std::lock_guard<std::mutex> hold(LoadLock());

		PathForTests() = path;
		Loaded().reset();
	}
#endif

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

			if (sizeof(void *) < 8)   // the library is 64-bit only: a 32-bit editor says so first, before any file is looked for
			{
				if (why)
				{
					*why = VideoSystem_WordsSmallEditor();
				}

				return VideoImportResult::NotAVideo;
			}

			std::shared_ptr<VideoSystem> system;

			{
				std::lock_guard<std::mutex> hold(LoadLock());

				if (!Loaded())
				{
#ifdef OI_VIDEO_SYSTEM_TEST_PATH
					std::string const path = PathForTests().empty() ? VideoSystem_DefaultPath() : PathForTests();
#else
					std::string const path = VideoSystem_DefaultPath();
#endif
					std::string words;

					Loaded() = VideoSystem_Load(path, &words);

#ifndef OI_VIDEO_SYSTEM_TEST_PATH   // the editor logs which FFmpeg it runs on, and a load that had something to say (a test has no log)
					if (Loaded())
					{
						LogString("video library: loaded, " + Loaded()->VersionWords());

						if (!Loaded()->LoadNote().empty())
						{
							LogString("video library: " + Loaded()->LoadNote());
						}
					}
#endif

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
