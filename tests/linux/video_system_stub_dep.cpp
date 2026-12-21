// video_system_stub_dep.cpp: THE SYSTEM LIBRARY A STAND-IN VIDEO LIBRARY NEEDS AND DOES NOT FIND (video_system_loader_test.cpp). Written 2026-12-21 for AVP_OpenInteng. AVP_OpenInteng's own code: see
// License.txt, "AVP_OpenInteng's own code". It is built as libvs_nothere.so.99 into a folder no search looks in, and stub_missingdep.so lists it, so loading that stand-in fails the way a library that needs an
// FFmpeg library this computer does not have fails.
extern "C" __attribute__((visibility("default"))) int vs_nothere_one(void)
{
	return 1;
}
