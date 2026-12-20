// edge_media.cpp: the editor's stand-ins for the Bink decoder (films, and since AvPx #348 the level music) and pthreads.
// Written 2026-11-14 by Melanikus (Hicks) for AVP_OpenInteng (R-INT-15). The Smacker decoder's stand-ins went on 2026-11-21 (Drake): the editor links
// Barry's real decoder now (projects/windows/libsmackerdec_static.vcxproj), for its FMV preview, so the game's Smacker player calls the real one.
// The libvorbis stand-ins went on 2026-12-02 (Frost, the alpha.11 pin): AvPx #348 took its Ogg Vorbis music player out, and make-edge.js
// named them as ones the game no longer calls. The level music now plays Bink files through BinkPlayback, so the Bink stand-ins cover it.
//
// WHY: the editor compiles the game's own film and music players (avpx/avpx/engine/film/BinkPlayback.cpp and SmackerPlayback.cpp,
// avpx/avpx/engine/sound/MusicPlayer.cpp, which plays the level music through BinkPlayback, avpx/avpx/engine/sound/openal_stream.cpp), because the rest of the game calls into them. But the editor never
// plays a film or a piece of music through the game's players, so it doesn't link the libraries that decode them (but the Smacker
// decoder, linked for the FMV preview, which never goes through the game's players): none of their code ever runs on a file in the
// editor. These stand-ins take the libraries' place, and each one does one of two things:
//   - QUIET: a call the game's players make on every file, even one that won't open, answers exactly what the real library answers for
//     a file that won't open. The game's players already have a "can't open" path, for a missing file, and they take it. These are the
//     opens, and the closes the players' destructors call either way.
//   - LOUD: every other call can only come after an open worked, which never happens here. Each of those stops the editor at once with
//     its own name (EdgeStop), so if a later AvPx ever reaches one some other way, nobody can miss it.
//
// tools/make-edge.js checks, at every pin move, that this file defines exactly the names the linker can't find among these libraries:
// one missing here fails it, and so does one here that the game no longer calls.

#include "BinkDecoder.h"
#include <pthread.h>
#include <string.h>
#include "edge_stop.h"

// Bink (avpx/dependencies/libbinkdec)

// LEFT OUT WHEN THE REAL DECODER IS LINKED (added 2026-12-20): the Linux editor reads the game's own .smk and .bik films through the real libbinkdec (OI_GAMEFILMS_DECODER, set by CMake: it opens a film from
// memory, Bink_OpenMemory), so the library's own BinkDecoder object is linked whole and defines every name below: these stand-ins would be a second definition of each (the link stops, "multiple
// definition of Bink_Open"). The Windows editor and a Linux build without the films decoder do not define it, and keep them.
#ifndef OI_GAMEFILMS_DECODER

// QUIET. The real one starts its handle as { not valid, place -1 } and hands back exactly that when the file doesn't open
// (libbinkdec/src/BinkDecoder.cpp:86-88). BinkPlayback::Open stops at once on it (avpx/avpx/engine/film/BinkPlayback.cpp:78-83).
BinkHandle Bink_Open(const char *)
{
	BinkHandle handle;

	handle.isValid = false;
	handle.instanceIndex = -1;
	return handle;
}

// QUIET. The real one does nothing at all for a handle that never opened (BinkDecoder.cpp:135-141), and BinkPlayback's destructor
// calls it even then (BinkPlayback.cpp:272).
void Bink_Close(BinkHandle &)
{
}

uint32_t Bink_GetNumAudioTracks(BinkHandle &)
{
	EdgeStop("Bink_GetNumAudioTracks");
}

void Bink_GetFrameSize(BinkHandle &, uint32_t &, uint32_t &)
{
	EdgeStop("Bink_GetFrameSize");
}

AudioInfo Bink_GetAudioTrackDetails(BinkHandle &, uint32_t)
{
	EdgeStop("Bink_GetAudioTrackDetails");
}

uint32_t Bink_GetAudioData(BinkHandle &, uint32_t, int16_t *)
{
	EdgeStop("Bink_GetAudioData");
}

float Bink_GetFrameRate(BinkHandle &)
{
	EdgeStop("Bink_GetFrameRate");
}

uint32_t Bink_GetNumFrames(BinkHandle &)
{
	EdgeStop("Bink_GetNumFrames");
}

uint32_t Bink_GetCurrentFrameNum(BinkHandle &)
{
	EdgeStop("Bink_GetCurrentFrameNum");
}

uint32_t Bink_GetNextFrame(BinkHandle &, YUVbuffer)
{
	EdgeStop("Bink_GetNextFrame");
}

void Bink_GotoFrame(BinkHandle &, uint32_t)
{
	EdgeStop("Bink_GotoFrame");
}

#endif   // OI_GAMEFILMS_DECODER

// pthreads (pthreads4w). The game's only thread user here is its streamed sound (avpx/avpx/engine/sound/openal_stream.cpp), and a stream is
// only made after a film or a piece of music opened (BinkPlayback.cpp:115, SmackerPlayback.cpp:231), which
// never happens here: Bink never opens (above), and the game's Smacker player, though its decoder is real now, is never
// started by the editor (none of its ways in, the intro, the menus or a level's film screens, is called; the FMV preview has its own). So every one of them is LOUD. They keep pthread.h's own C names and its __cdecl.
// WINDOWS ONLY: on Linux the pthreads are the system's own, which the C++ library, X11 and OpenGL use from the program's first moment, so a
// stand-in with the same name would take their place and stop the editor at its start. (Added 2026-12-19 for the Linux editor.)
#ifdef _WIN32

int __cdecl pthread_create(pthread_t *, const pthread_attr_t *, void *(__cdecl *)(void *), void *)
{
	EdgeStop("pthread_create");
}

int __cdecl pthread_join(pthread_t, void **)
{
	EdgeStop("pthread_join");
}

int __cdecl pthread_mutex_init(pthread_mutex_t *, const pthread_mutexattr_t *)
{
	EdgeStop("pthread_mutex_init");
}

int __cdecl pthread_mutex_destroy(pthread_mutex_t *)
{
	EdgeStop("pthread_mutex_destroy");
}

int __cdecl pthread_mutex_lock(pthread_mutex_t *)
{
	EdgeStop("pthread_mutex_lock");
}

int __cdecl pthread_mutex_unlock(pthread_mutex_t *)
{
	EdgeStop("pthread_mutex_unlock");
}

#endif
