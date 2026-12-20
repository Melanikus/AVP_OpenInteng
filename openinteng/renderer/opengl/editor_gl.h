// editor_gl.h: what the editor's OpenGL drawing files share (shape_thumb_render_gl.cpp, autolink_render_gl.cpp): the OpenGL functions they call, found by name through the
// game's window; every setting they change asked first and put back, with the game's record of what is bound wiped; a program made from two shaders; a picture of their own
// to draw into. Written 2026-12-19 by Vasquez for AVP_OpenInteng (the beta.0 plan, piece B: the editor's drawing behind the render seam). AVP_OpenInteng's own code: see
// License.txt, "AVP_OpenInteng's own code".
//
// THE GAME'S CONTEXT, NOT A CONTEXT OF OUR OWN: one OpenGL 3.3 core context, current on the game's thread only (platform_gl.h). The game's renderer keeps a record of what it has
// bound and set (render_gl_binds.h), so a file that draws here changes what it must, puts every setting back exactly as it was (Save, PutBack), and PutBack wipes the
// renderer's record (RenderGL_ForgetTheBinds), so its next draw binds all it needs again.
// ONE EXCEPTION (2026-12-20): AutoLink's renderer draws on its worker thread, while the game's thread draws the view, so it has a context of its own there
// (platform_gl.h, PlatformGL_OpenWorkerContext). It finds the functions with LoadFrom and gives its picture back with ReleaseOnOwnContext. Nothing of the game's
// is on that context, so it saves nothing and puts nothing back.
#pragma once

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX   // windows.h would make min and max macros
#endif
#endif
#include <GL/glcorearb.h>   // the Khronos header (dependencies/khronos-opengl): OpenGL's types, its numbers and its functions' types

#include <stdint.h>

#include <string>

namespace host
{
	namespace editor_gl
	{
		// Each line is the function's type in glcorearb.h, then its name less "gl"
		#define AVP_EDITOR_GL_FUNCTIONS(X) \
			X(PFNGLGETERRORPROC, GetError) \
			X(PFNGLGETINTEGERVPROC, GetIntegerv) \
			X(PFNGLGETFLOATVPROC, GetFloatv) \
			X(PFNGLGETDOUBLEVPROC, GetDoublev) \
			X(PFNGLGETBOOLEANVPROC, GetBooleanv) \
			X(PFNGLISENABLEDPROC, IsEnabled) \
			X(PFNGLENABLEPROC, Enable) \
			X(PFNGLDISABLEPROC, Disable) \
			X(PFNGLVIEWPORTPROC, Viewport) \
			X(PFNGLCLEARCOLORPROC, ClearColor) \
			X(PFNGLCLEARDEPTHPROC, ClearDepth) \
			X(PFNGLCLEARPROC, Clear) \
			X(PFNGLDEPTHFUNCPROC, DepthFunc) \
			X(PFNGLDEPTHMASKPROC, DepthMask) \
			X(PFNGLCOLORMASKPROC, ColorMask) \
			X(PFNGLPOLYGONMODEPROC, PolygonMode) \
			X(PFNGLPIXELSTOREIPROC, PixelStorei) \
			X(PFNGLREADPIXELSPROC, ReadPixels) \
			X(PFNGLGENTEXTURESPROC, GenTextures) \
			X(PFNGLDELETETEXTURESPROC, DeleteTextures) \
			X(PFNGLBINDTEXTUREPROC, BindTexture) \
			X(PFNGLACTIVETEXTUREPROC, ActiveTexture) \
			X(PFNGLTEXIMAGE2DPROC, TexImage2D) \
			X(PFNGLTEXPARAMETERIPROC, TexParameteri) \
			X(PFNGLBINDSAMPLERPROC, BindSampler) \
			X(PFNGLCREATESHADERPROC, CreateShader) \
			X(PFNGLSHADERSOURCEPROC, ShaderSource) \
			X(PFNGLCOMPILESHADERPROC, CompileShader) \
			X(PFNGLGETSHADERIVPROC, GetShaderiv) \
			X(PFNGLGETSHADERINFOLOGPROC, GetShaderInfoLog) \
			X(PFNGLDELETESHADERPROC, DeleteShader) \
			X(PFNGLCREATEPROGRAMPROC, CreateProgram) \
			X(PFNGLATTACHSHADERPROC, AttachShader) \
			X(PFNGLLINKPROGRAMPROC, LinkProgram) \
			X(PFNGLGETPROGRAMIVPROC, GetProgramiv) \
			X(PFNGLGETPROGRAMINFOLOGPROC, GetProgramInfoLog) \
			X(PFNGLDELETEPROGRAMPROC, DeleteProgram) \
			X(PFNGLUSEPROGRAMPROC, UseProgram) \
			X(PFNGLGETUNIFORMLOCATIONPROC, GetUniformLocation) \
			X(PFNGLUNIFORMMATRIX4FVPROC, UniformMatrix4fv) \
			X(PFNGLUNIFORM1IPROC, Uniform1i) \
			X(PFNGLGENVERTEXARRAYSPROC, GenVertexArrays) \
			X(PFNGLBINDVERTEXARRAYPROC, BindVertexArray) \
			X(PFNGLDELETEVERTEXARRAYSPROC, DeleteVertexArrays) \
			X(PFNGLGENBUFFERSPROC, GenBuffers) \
			X(PFNGLBINDBUFFERPROC, BindBuffer) \
			X(PFNGLBUFFERDATAPROC, BufferData) \
			X(PFNGLDELETEBUFFERSPROC, DeleteBuffers) \
			X(PFNGLVERTEXATTRIBPOINTERPROC, VertexAttribPointer) \
			X(PFNGLVERTEXATTRIBIPOINTERPROC, VertexAttribIPointer) \
			X(PFNGLENABLEVERTEXATTRIBARRAYPROC, EnableVertexAttribArray) \
			X(PFNGLDRAWARRAYSPROC, DrawArrays) \
			X(PFNGLGENFRAMEBUFFERSPROC, GenFramebuffers) \
			X(PFNGLBINDFRAMEBUFFERPROC, BindFramebuffer) \
			X(PFNGLDELETEFRAMEBUFFERSPROC, DeleteFramebuffers) \
			X(PFNGLFRAMEBUFFERRENDERBUFFERPROC, FramebufferRenderbuffer) \
			X(PFNGLCHECKFRAMEBUFFERSTATUSPROC, CheckFramebufferStatus) \
			X(PFNGLGENRENDERBUFFERSPROC, GenRenderbuffers) \
			X(PFNGLBINDRENDERBUFFERPROC, BindRenderbuffer) \
			X(PFNGLRENDERBUFFERSTORAGEPROC, RenderbufferStorage) \
			X(PFNGLDELETERENDERBUFFERSPROC, DeleteRenderbuffers)

		struct Functions
		{
			#define AVP_EDITOR_GL_MEMBER(type, name) type name;
			AVP_EDITOR_GL_FUNCTIONS(AVP_EDITOR_GL_MEMBER)
			#undef AVP_EDITOR_GL_MEMBER
		};

		// Finds every function above. False, with *why, when there is no context yet or a name is not there.
		bool Load(Functions *gl, std::string *why);

		// The same, with the addresses from addressOf (a worker's own context: PlatformGL_WorkerProcAddress). False, with *why, when a name is not there.
		bool LoadFrom(Functions *gl, void *(*addressOf)(char const *name), std::string *why);

		// Everything the files change on the card, as it was, to put back
		struct Saved
		{
			GLint drawFramebuffer = 0, readFramebuffer = 0, viewport[4] = { 0, 0, 0, 0 }, program = 0, vertexArray = 0, arrayBuffer = 0, activeTexture = 0, texture = 0, sampler = 0;
			GLint polygonMode[2] = { 0, 0 }, depthFunc = 0, packAlignment = 0, unpackAlignment = 0;
			GLboolean depthTest = 0, cullFace = 0, blend = 0, scissor = 0, stencil = 0, dither = 0, depthMask = 0, colourMask[4] = { 0, 0, 0, 0 };
			GLfloat clearColour[4] = { 0, 0, 0, 0 };
			GLdouble clearDepth = 0;
		};

		// Asks the card for all of it (stage 0 is made the active stage, for the picture a draw puts there: PutBack puts the active stage back)
		void Save(Functions const &gl, Saved *saved);

		// Puts every one of them back, and wipes the game's record of what is bound
		void PutBack(Functions const &gl, Saved const &saved);

		// The settings a flat drawing into a picture of its own wants, as Direct3D's sides set them: both sides, nothing mixed, nothing cut, nothing dithered, depth tested
		// (less or equal) and written, every colour written, polygons filled, no sampler of the game's on stage 0, pixel rows packed
		void SetFlatDrawing(Functions const &gl);

		// Empties the card's list of errors, so the next GetError says only what the drawing after this did. Stops after 16 (a lost context says its error for ever).
		void ForgetErrors(Functions const &gl);

		// The camera and the lens as one matrix for a shader: Direct3D 9's are row-vector matrices (a point times the camera, then the lens), so their product, handed to
		// OpenGL as it is (transpose false), is the same camera in OpenGL's column-vector form. out is 16 floats, row by row.
		void CameraTimesLens(float const camera[4][4], float const lens[4][4], float out[16]);

		// A program made of two shaders, or 0 with *why saying what the driver said
		GLuint MakeProgram(Functions const &gl, char const *vertexShader, char const *fragmentShader, std::string *why);

		// A picture of our own to draw into: a framebuffer with an RGBA8 colour picture and a 24-bit depth buffer, width x height
		struct Picture
		{
			GLuint framebuffer = 0, colour = 0, depth = 0;

			// Made on the context as it is now; the bindings of the framebuffer and the renderbuffers are for the caller to put back (Save, PutBack). False, with *why, when it can't be.
			bool Make(Functions const &gl, int width, int height, std::string *why);

			// Gives them back (with a context; with none the context's own end has taken them)
			void Release(Functions const &gl);

			// Gives them back on a context of the caller's own, current on this thread, with no record of the game's to wipe
			void ReleaseOnOwnContext(Functions const &gl);
		};
	}
}
