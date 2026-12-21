// video_system_loader.h: THE EDITOR'S SIDE OF THE VIDEO LIBRARY (oi_video_system.h): load it, check it, and make a VideoDecoder (video_decode.h) of one of its films. Written 2026-12-21 for AVP_OpenInteng.
// AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// The editor ships no FFmpeg. An MP4 is read by oi_video_system.so, a small library of our own that is linked against the FFmpeg of the user's own Linux, and that the editor loads the first time an MP4 is
// opened, with no setting to turn on (video_decode_system.cpp makes the three names the dispatcher calls; this file is the loading and the words).
//
// WHAT LOADING CHECKS, in this order, each refusing in words (VideoSystem_Words below has every sentence):
//   0. the editor is a 64-bit program: the video library is 64-bit only, and a 32-bit editor (OI_32BIT) refuses in words before it looks at any file;
//   1. the file is there, is a plain file (no link, no folder), belongs to the user running the editor or to root, and nobody else can write to it: code is never loaded from a place others can change;
//      the file is opened ONCE and the loader takes it by that open file (/proc/self/fd), so what was checked is what is loaded and nothing can be swapped between the check and the load;
//   2. dlopen (RTLD_NOW | RTLD_LOCAL: every name the library needs is found now, none of its names joins the editor's): when a system library it needs is missing, the words name the missing file;
//   3. the one name it must export, oi_video_system_table: absent means "not a video library of this editor";
//   4. the table: its ABI number is the one wanted (OI_VIDEO_SYSTEM_ABI), its size covers every call the editor uses and each of those calls is there;
//   5. the library's own version check (table->check): the FFmpeg it finds is a major version it was built against.
// A library that passes is never unloaded while a film of it is open, and nothing is searched for: the one path is given.
#pragma once

#include <stddef.h>
#include <stdint.h>

#include <memory>
#include <string>
#include <vector>

#include "oi_video_system.h"
#include "video_decode.h"

namespace host
{
	// A loaded library. Made by VideoSystem_Load; shared by every film it opened, so it stays loaded while any of them is.
	class SystemFilm;

	class VideoSystem : public std::enable_shared_from_this<VideoSystem>
	{
	public:
		~VideoSystem();
		VideoSystem(VideoSystem const &) = delete;
		VideoSystem &operator=(VideoSystem const &) = delete;

		// Opens bytes[0 .. size) through the library, as VideoDecode_Open does: Done with *out set, or the result that says why not, and *why a sentence for the status line
		VideoImportResult Open(uint8_t const *bytes, size_t size, VideoDecodeLimits const &limits, std::unique_ptr<VideoDecoder> *out, std::string *why);

		// What the load had to say that is not a refusal (empty when nothing): for the editor's log
		std::string LoadNote() const;

		// The library's words about what it runs on (its versionWords), for a log line; "" when it has none
		std::string VersionWords() const;

	private:
		friend std::shared_ptr<VideoSystem> VideoSystem_Load(std::string const &path, std::string *why);
		friend class SystemFilm;
		VideoSystem() {}

		void *handle = nullptr;
		OiVideoSystemTable const *table = nullptr;
		std::string note;
	};

	// Loads the library at `path` (a full path), checks it as above. Null with *why (a sentence) when it is refused.
	std::shared_ptr<VideoSystem> VideoSystem_Load(std::string const &path, std::string *why);

	// THE RULE THAT A FILE OTHERS MAY CHANGE IS NOT LOADED, as a function of the file's mode bits alone (st_mode, the permission bits): true when the group or anyone else may write it (0020 or 0002). IT READS THE PERMISSION BITS ONLY, not an ACL or an extended attribute: a file system that grants write by those is not seen by it. The loader asks it of the
	// mode of the file it has open, and the test asks it of mode VALUES, so no file the test makes is ever writable by everyone.
	bool VideoSystem_ModeMayBeChangedByOthers(uint32_t mode);

	// THE ONE PATH: the folder of the running editor's own file (read from /proc/self/exe, never from the current folder or the environment) and the library's name. "" when the editor's own file cannot be found.
	std::string VideoSystem_DefaultPath();

	// THE WORDS, each a sentence for the status line (the first part of each is "Import video: "). They are here, and only here, so the tests and the release notes read the same ones.
	// `name` is the library's file name, `file` a system library the loader names (letters, digits and . _ + - only), `text` a number or word the loader checked.
	std::string VideoSystem_WordsNotThere(std::string const &folder);                     // no file at the path
	std::string VideoSystem_WordsNotSafe(std::string const &why);                         // there, but not a plain file of the user's or root's that no one else can write
	std::string VideoSystem_WordsMissingFile(std::string const &file);                    // a system library it needs is not installed
	std::string VideoSystem_WordsNotLoadable(std::string const &text);                    // dlopen said no for another reason (text: dlerror cut to plain characters)
	std::string VideoSystem_WordsNoEntry();                                               // it has no oi_video_system_table
	std::string VideoSystem_WordsWrongAbi(uint32_t found, uint32_t wanted);               // the table is of another ABI number, or none
	std::string VideoSystem_WordsShortTable(uint32_t size);                               // the table is too small, or a call in it is missing
	std::string VideoSystem_WordsSmallEditor();                                           // this editor is 32-bit: the video library is 64-bit only, so a 32-bit editor reads no MP4 (refused before any file is looked at)
	std::string VideoSystem_WordsWrongFfmpeg(std::string const &librarysWords);           // the library's own version check said no (its words, cut to plain characters)
}
