// video_system_test_path.h: FOR TESTS ONLY, the one way to give the video library's loader (video_decode_system.cpp) another library than the one beside the editor. Written 2026-12-21 for AVP_OpenInteng.
// AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// The editor never takes a path from anywhere: it looks at oi_video_system.so beside its own file, by the full path from /proc/self/exe (video_system_loader.h). A test of the three ffmpeg:: names, or a tool that
// is never shipped (tests/linux/video_system_clip_run.cpp), gives the full path of a stand-in or a build of the library here instead. Declared (and defined, video_decode_system.cpp) ONLY under OI_VIDEO_SYSTEM_TEST_PATH, which the test and the tool define and the editor does not: the shipped editor has no way to name another library.
#pragma once

#include <string>

#ifdef OI_VIDEO_SYSTEM_TEST_PATH
namespace host
{
	// The full path of the library to use instead of the one beside the editor, and a forget of what was loaded (so the next MP4 loads again). "" restores the default.
	void VideoSystem_UsePathForTests(std::string const &path);
}
#endif
