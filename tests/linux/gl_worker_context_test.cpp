// gl_worker_context_test.cpp: the second OpenGL context that AutoLink's worker draws with on Linux (avpx/platform/shared/platform_gl.h, PlatformGL_OpenWorkerContext,
// made in avpx/platform/linux/platform_window_x11.cpp). Written 2026-12-20 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// WHY. AutoLink draws its pictures on a worker thread while the main thread goes on drawing the view. A GL context is current on one thread at a time, and the
// window's is the main thread's, so before 2026-12-20 the worker drew with no context at all: its first shader came back 0 ("OpenGL gave no shader") and
// AutoLink on Linux linked nothing. The worker now makes a context of its own. This test checks that such a context:
//   1. opens on a thread that is not the main one, is OpenGL 3.3 core or later, and draws: a framebuffer cleared to a colour reads back as that colour, exactly;
//   2. is never current on the main thread, before or after the worker has it;
//   3. is let go whole: after 20 opens and closes on one thread, the program holds as many open files as before (each open is a connection to the X server);
//   4. is the worker's alone: two workers at once, each clearing to its own colour 50 times, each read back only its own colour;
//   5. gives no address for a name that is not a GL function's word, and closing NULL does nothing.
// It makes no window: the context's surface is off-screen (a pbuffer), so nothing can reach a screen.
// It needs an X display with GLX. Where there is none (a build machine with no screen), it says so and ends with 77, which ctest counts as SKIPPED, not passed.

#include "platform_gl.h"

#include <GL/gl.h>
#include <GL/glx.h>
#include <X11/Xlib.h>

#include <dirent.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include <atomic>
#include <string>
#include <thread>

namespace
{
	int failures = 0;

	void Check(bool ok, const char *what)
	{
		printf("  %s: %s\n", ok ? "ok" : "FAILED", what);

		if (!ok)
		{
			failures++;
		}
	}

	// The program's open files now (each X connection is one)
	int OpenFiles()
	{
		int count = 0;
		DIR *folder = opendir("/proc/self/fd");

		if (folder == NULL)
		{
			return -1;
		}

		while (readdir(folder) != NULL)
		{
			count++;
		}

		closedir(folder);
		return count;
	}

	// The GL calls this test makes, found through the worker's own addresses (as the renderer finds them)
	struct Gl
	{
		void (*GetIntegerv)(GLenum, GLint *) = NULL;
		GLenum (*GetError)(void) = NULL;
		void (*GenFramebuffers)(GLsizei, GLuint *) = NULL;
		void (*BindFramebuffer)(GLenum, GLuint) = NULL;
		void (*DeleteFramebuffers)(GLsizei, const GLuint *) = NULL;
		void (*GenRenderbuffers)(GLsizei, GLuint *) = NULL;
		void (*BindRenderbuffer)(GLenum, GLuint) = NULL;
		void (*DeleteRenderbuffers)(GLsizei, const GLuint *) = NULL;
		void (*RenderbufferStorage)(GLenum, GLenum, GLsizei, GLsizei) = NULL;
		void (*FramebufferRenderbuffer)(GLenum, GLenum, GLenum, GLuint) = NULL;
		GLenum (*CheckFramebufferStatus)(GLenum) = NULL;
		void (*ClearColor)(GLfloat, GLfloat, GLfloat, GLfloat) = NULL;
		void (*Clear)(GLbitfield) = NULL;
		void (*Viewport)(GLint, GLint, GLsizei, GLsizei) = NULL;
		void (*PixelStorei)(GLenum, GLint) = NULL;
		void (*ReadPixels)(GLint, GLint, GLsizei, GLsizei, GLenum, GLenum, void *) = NULL;

		bool Load()
		{
			bool all = true;

			#define FIND(name) { void *const address = PlatformGL_WorkerProcAddress("gl" #name); name = reinterpret_cast<decltype(name)>(address); all = all && address != NULL; }
			FIND(GetIntegerv) FIND(GetError) FIND(GenFramebuffers) FIND(BindFramebuffer) FIND(DeleteFramebuffers) FIND(GenRenderbuffers) FIND(BindRenderbuffer)
			FIND(DeleteRenderbuffers) FIND(RenderbufferStorage) FIND(FramebufferRenderbuffer) FIND(CheckFramebufferStatus) FIND(ClearColor) FIND(Clear) FIND(Viewport)
			FIND(PixelStorei) FIND(ReadPixels)
			#undef FIND
			return all;
		}
	};

	// GL 3's own numbers (glcorearb.h), which the system's gl.h may not have
	GLenum const kMajorVersion = 0x821B, kMinorVersion = 0x821C, kProfileMask = 0x9126;
	GLint const kCoreProfileBit = 0x1;
	GLenum const kFramebuffer = 0x8D40, kRenderbuffer = 0x8D41, kColourAttachment0 = 0x8CE0, kFramebufferComplete = 0x8CD5, kRgba8 = 0x8058;

	// On the calling thread, with the worker context current: a 4 x 4 framebuffer cleared to (red, green, blue) 'times' times, each read back; true when every
	// read gave exactly that colour in all 16 pixels and GL said no error
	bool ClearAndReadBack(Gl const &gl, uint8_t red, uint8_t green, uint8_t blue, int times)
	{
		GLuint framebuffer = 0, colour = 0;

		gl.GenFramebuffers(1, &framebuffer);
		gl.GenRenderbuffers(1, &colour);
		gl.BindRenderbuffer(kRenderbuffer, colour);
		gl.RenderbufferStorage(kRenderbuffer, kRgba8, 4, 4);
		gl.BindFramebuffer(kFramebuffer, framebuffer);
		gl.FramebufferRenderbuffer(kFramebuffer, kColourAttachment0, kRenderbuffer, colour);

		bool ok = framebuffer != 0 && colour != 0 && gl.CheckFramebufferStatus(kFramebuffer) == kFramebufferComplete;

		gl.Viewport(0, 0, 4, 4);
		gl.PixelStorei(GL_PACK_ALIGNMENT, 1);

		for (int t = 0; ok && t < times; t++)
		{
			uint8_t pixels[4 * 4 * 4] = { 0 };

			gl.ClearColor(red / 255.0f, green / 255.0f, blue / 255.0f, 1.0f);
			gl.Clear(GL_COLOR_BUFFER_BIT);
			gl.ReadPixels(0, 0, 4, 4, GL_RGBA, GL_UNSIGNED_BYTE, pixels);

			for (int p = 0; p < 16; p++)
			{
				ok = ok && pixels[p * 4] == red && pixels[p * 4 + 1] == green && pixels[p * 4 + 2] == blue;
			}
		}

		ok = ok && gl.GetError() == GL_NO_ERROR;
		gl.BindFramebuffer(kFramebuffer, 0);
		gl.DeleteFramebuffers(1, &framebuffer);
		gl.DeleteRenderbuffers(1, &colour);
		return ok;
	}
}

int main()
{
	// Xlib is told first that threads will call it (as the editor's window does, X11Window_Open)
	XInitThreads();

	Display *probe = getenv("DISPLAY") != NULL ? XOpenDisplay(NULL) : NULL;
	int glxError = 0, glxEvent = 0;
	bool const glx = probe != NULL && glXQueryExtension(probe, &glxError, &glxEvent);

	if (probe != NULL)
	{
		XCloseDisplay(probe);
	}

	if (!glx)
	{
		printf("gl_worker_context_test: SKIPPED: no X display with GLX here (DISPLAY %s)\n", getenv("DISPLAY") != NULL ? "set, but no GLX there" : "not set");
		return 77;
	}

	printf("gl_worker_context_test\n");

	// 1 and 2: one worker
	Check(glXGetCurrentContext() == NULL, "the main thread has no context current before the worker");
	{
		std::string why;
		bool opened = false, version = false, drew = false, currentThere = false, goneAfter = false;
		GLint major = 0, minor = 0, profile = 0;

		std::thread worker([&]()
		{
			char refused[256] = "";
			PlatformGLWorkerContext *context = PlatformGL_OpenWorkerContext(refused, sizeof(refused));
			Gl gl;

			why = refused;
			opened = context != NULL;
			currentThere = opened && glXGetCurrentContext() != NULL;

			if (opened && gl.Load())
			{
				gl.GetIntegerv(kMajorVersion, &major);
				gl.GetIntegerv(kMinorVersion, &minor);
				gl.GetIntegerv(kProfileMask, &profile);
				version = (major > 3 || (major == 3 && minor >= 3)) && (profile & kCoreProfileBit) != 0;
				drew = ClearAndReadBack(gl, 0x12, 0x34, 0x56, 1);
			}

			PlatformGL_CloseWorkerContext(context);
			goneAfter = glXGetCurrentContext() == NULL;
		});
		worker.join();

		Check(opened, ("a worker context opens on a thread of its own" + (why.empty() ? std::string() : " (it said: " + why + ")")).c_str());
		Check(currentThere, "it is current on that thread");
		printf("    (it is OpenGL %d.%d, profile mask %d)\n", (int)major, (int)minor, (int)profile);
		Check(version, "it is OpenGL 3.3 core or later");
		Check(drew, "a framebuffer cleared to 12 34 56 reads back 12 34 56 in every pixel");
		Check(goneAfter, "after it is closed, nothing is current on that thread");
	}
	Check(glXGetCurrentContext() == NULL, "the main thread has no context current after the worker");

	// 3: let go whole
	{
		int const before = OpenFiles();
		bool all = true;

		std::thread worker([&]()
		{
			for (int i = 0; i < 20; i++)
			{
				PlatformGLWorkerContext *context = PlatformGL_OpenWorkerContext(NULL, 0);

				all = all && context != NULL;
				PlatformGL_CloseWorkerContext(context);
			}
		});
		worker.join();

		int const after = OpenFiles();

		printf("    (open files before %d, after 20 opens and closes %d)\n", before, after);
		Check(all, "20 opens on one thread, each closed, all open");
		Check(before > 0 && after == before, "the program holds as many open files after them as before");
	}

	// 4: two at once, each its own
	{
		std::atomic<int> good{ 0 };
		auto one = [&good](uint8_t red, uint8_t green, uint8_t blue)
		{
			PlatformGLWorkerContext *context = PlatformGL_OpenWorkerContext(NULL, 0);
			Gl gl;

			if (context != NULL && gl.Load() && ClearAndReadBack(gl, red, green, blue, 50))
			{
				good++;
			}

			PlatformGL_CloseWorkerContext(context);
		};

		std::thread first(one, 0xC0, 0x10, 0x20);
		std::thread second(one, 0x05, 0xE0, 0x70);

		first.join();
		second.join();
		Check(good.load() == 2, "two workers at once, 50 clears each, each read back only its own colour");
	}

	// 5: what is not a function, and closing nothing
	Check(PlatformGL_WorkerProcAddress(NULL) == NULL && PlatformGL_WorkerProcAddress("") == NULL && PlatformGL_WorkerProcAddress("gl Clear") == NULL &&
		PlatformGL_WorkerProcAddress("glClear;") == NULL, "no address for no name, an empty name, or a name that is not a word");
	PlatformGL_CloseWorkerContext(NULL);
	Check(true, "closing NULL does nothing");

	printf("checks failed: %d\n", failures);
	return failures == 0 ? 0 : 1;
}
