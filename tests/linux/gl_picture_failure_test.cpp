// gl_picture_failure_test.cpp: a picture that cannot be made (editor_gl::Picture::Make) on AutoLink's worker thread must give back what it made, on the worker's own
// context, and leave the game's renderer alone. Written 2026-12-20 for AVP_OpenInteng, from a review finding of the same day on openinteng/renderer/opengl/editor_gl.cpp.
//
// WHAT WENT WRONG. Picture::Make's two failure paths called Release(gl), which asks the GAME's window whether it is ready (PlatformGL_IsReady, state of the main thread, read
// from the worker), and then wipes the game renderer's record of what is bound (RenderGL_ForgetTheBinds). On the worker, with a context of its own: with the window not ready
// the picture's names are only zeroed and nothing is deleted (the objects stay on the worker's context), and with it ready the game's record is written from the wrong thread.
//
// WHAT THIS CHECKS, on a worker thread with a context of its own, with a picture size the card must refuse (a billion pixels a side):
//   - Make says false, and says why;
//   - none of the picture's objects stay: no name from 1 to 8 is a framebuffer or a renderbuffer afterwards (a fresh context hands out the names from 1);
//   - the game renderer's record of what is bound was not touched: RenderGL_ForgetTheBinds, which this test stands in for, was never called.
// There is no game window here (PlatformGL_IsReady says no), which is the case where the old code let the objects stay; the OTHER case (a game window ready, the old code wiping the game's record from the worker) is NOT
// shown by this test, and the check on the count of wipes is only there to keep the fix from adding one. A control: a picture of a size the card takes is
// made, its three names ARE a framebuffer and renderbuffers, and ReleaseOnOwnContext takes them away, so the "none stay" above can see a difference.
// It needs an X display with GLX; where there is none it ends with 77 (ctest: skipped).
#include "editor_gl.h"
#include "platform_gl.h"

#include <GL/gl.h>
#include <GL/glx.h>
#include <X11/Xlib.h>

#include <stdio.h>
#include <stdlib.h>

#include <atomic>
#include <string>
#include <thread>

static std::atomic<int> forgotten(0);

// The game renderer's record of what is bound (render_gl_binds.h): this test has none, and counts the times it is asked to wipe it
void RenderGL_ForgetTheBinds()
{
	forgotten++;
}

namespace
{
	int failures = 0;

	void Check(bool ok, std::string const &what)
	{
		printf("  %s: %s\n", ok ? "ok" : "FAILED", what.c_str());

		if (!ok)
		{
			failures++;
		}
	}

	typedef GLboolean (*IsFn)(GLuint);

	// How many of the names 1 to 8 are, on the current context, a framebuffer or a renderbuffer
	int ObjectsLeft(host::editor_gl::Functions const &)
	{
		IsFn const isFramebuffer = (IsFn)PlatformGL_WorkerProcAddress("glIsFramebuffer");
		IsFn const isRenderbuffer = (IsFn)PlatformGL_WorkerProcAddress("glIsRenderbuffer");
		int left = 0;

		for (GLuint name = 1; name <= 8; name++)
		{
			left += (isFramebuffer && isFramebuffer(name)) ? 1 : 0;
			left += (isRenderbuffer && isRenderbuffer(name)) ? 1 : 0;
		}

		return left;
	}
}

int main()
{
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
		printf("gl_picture_failure_test: SKIPPED: no X display with GLX here\n");
		return 77;
	}

	printf("gl_picture_failure_test\n");

	bool opened = false, refused = false, hadWhy = false, controlMade = false;
	int leftAfterRefusal = -1, leftAfterControlMade = -1, leftAfterControlGone = -1;

	std::thread worker([&]()
	{
		char said[256] = "";
		PlatformGLWorkerContext *context = PlatformGL_OpenWorkerContext(said, sizeof(said));
		host::editor_gl::Functions gl;
		std::string why;

		opened = context != NULL && host::editor_gl::LoadFrom(&gl, PlatformGL_WorkerProcAddress, &why);

		if (opened)
		{
			host::editor_gl::Picture refusedPicture;
			std::string reason;

			refused = !refusedPicture.Make(gl, 1 << 30, 1 << 30, &reason);
			hadWhy = !reason.empty();
			leftAfterRefusal = ObjectsLeft(gl);

			host::editor_gl::Picture control;

			controlMade = control.Make(gl, 64, 64, &reason);
			leftAfterControlMade = ObjectsLeft(gl);
			control.ReleaseOnOwnContext(gl);
			leftAfterControlGone = ObjectsLeft(gl);
		}

		PlatformGL_CloseWorkerContext(context);
	});
	worker.join();

	Check(opened, "a worker context opens and its functions load");
	Check(refused && hadWhy, "a picture a billion pixels a side is refused, with a reason");
	Check(leftAfterRefusal == 0, "and none of its objects stay on the worker's context (names 1 to 8 left: " + std::to_string(leftAfterRefusal) + ")");
	Check(forgotten.load() == 0, "and the game renderer's record of what is bound was not touched (wiped " + std::to_string(forgotten.load()) + " times)");
	// relative to what the refusal left (the old code left 3), so the control reads the same whether or not that was fixed
	Check(controlMade && leftAfterControlMade - leftAfterRefusal == 3 && leftAfterControlGone == leftAfterRefusal,
		"control: a picture of 64 x 64 is made (3 more objects: " + std::to_string(leftAfterControlMade - leftAfterRefusal) + ") and ReleaseOnOwnContext takes them away (" + std::to_string(leftAfterControlGone - leftAfterRefusal) + " more left)");

	printf("%d failed\n", failures);
	return failures ? 1 : 0;
}
