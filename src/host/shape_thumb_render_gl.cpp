// See shape_thumb_render.h. Written 2026-12-19 by Vasquez for AVP_OpenInteng (the beta.0 plan, piece B: the editor's drawing behind the render seam). AVP_OpenInteng's own
// code: see License.txt, "AVP_OpenInteng's own code".
//
// THE OPENGL SIDE (Linux; Windows builds shape_thumb_render_d3d.cpp). The same picture: the shape's batches drawn twice as large (192 x 192) with a depth buffer, both
// sides, the shade worked out already in the corners, each picture's pixels a texture for that drawing only, a texel whose alpha is under half left out; read back and
// every 2 x 2 pixels made one (ShapeThumb_HalveSmooth, shared with Direct3D's, in shape_thumb_matrices.cpp, which also holds the camera's two matrices).
//
// WHAT IS DIFFERENT FROM DIRECT3D'S. There is no device of its own and no hidden window: the picture is drawn into a framebuffer object of its own on the game's context
// (one OpenGL 3.3 core context, the game's thread only, platform_gl.h), so nothing is lost and nothing is reset, and *tryLater is always false. The game's renderer
// keeps a record of what it has bound and set (render_gl_binds.h), so every setting this changes is asked first and put back, the bound objects included, and the
// renderer's memory of its binds is wiped at the end (RenderGL_ForgetTheBinds) so it binds all it needs again.
//
// THE MATRICES are the Direct3D ones (row vectors: a point times the view times the lens). OpenGL takes a matrix for column vectors, and a row-major matrix handed to
// it unturned is its turned-over twin, so view x lens, handed over as it is, is the same camera. Direct3D's depth runs 0 to 1 and OpenGL's -1 to 1: the shader turns it
// (z' = 2z - w), so the near plane clips where Direct3D's does and the depth buffer holds the same order. The picture's rows come back bottom first and are turned over.

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX   // windows.h would make min and max macros
#endif
#endif
#include <GL/glcorearb.h>   // the Khronos header (dependencies/khronos-opengl): OpenGL's types, its numbers and its functions' types

#include "shape_thumb_render.h"

#include "platform_gl.h"        // PlatformGL_IsReady, PlatformGL_ProcAddress
#include "render_gl_binds.h"    // RenderGL_ForgetTheBinds

#include <math.h>
#include <string.h>

#include <string>
#include <vector>

namespace host
{
	namespace
	{
		// The OpenGL functions this file calls, looked up once by name through the window (as render_gl.cpp does), each line the function's type then its name less "gl"
		#define AVP_THUMB_GL_FUNCTIONS(X) \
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
			X(PFNGLFINISHPROC, Finish) \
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

		struct GLFunctions
		{
			#define AVP_THUMB_GL_MEMBER(type, name) type name;
			AVP_THUMB_GL_FUNCTIONS(AVP_THUMB_GL_MEMBER)
			#undef AVP_THUMB_GL_MEMBER
		};

		// One corner as the card is given it: the place, the shade as three bytes (the grey times the shade, as Direct3D's colour is), the place in its picture
		struct Vertex
		{
			float x, y, z;
			uint8_t red, green, blue, alpha;
			float u, v;
		};

		size_t const kTrianglesPerDraw = 10000;   // in one call, as Direct3D's side draws them

		// The vertex shader: the place times the one matrix (view x lens), its depth turned from Direct3D's 0 to 1 to OpenGL's -1 to 1; the colour and the place in the picture go on
		char const kVertexShader[] =
			"#version 330 core\n"
			"layout(location = 0) in vec3 position;\n"
			"layout(location = 1) in vec4 shade;\n"
			"layout(location = 2) in vec2 place;\n"
			"uniform mat4 cameraAndLens;\n"
			"out vec4 vShade;\n"
			"out vec2 vPlace;\n"
			"void main()\n"
			"{\n"
			"	vShade = shade;\n"
			"	vPlace = place;\n"
			"	vec4 clip = cameraAndLens * vec4(position, 1.0);\n"
			"	gl_Position = vec4(clip.xy, 2.0 * clip.z - clip.w, clip.w);\n"
			"}\n";

		// The fragment shader: a textured corner is the texel times its shade, and a texel whose alpha is under half (0x80 of 0xFF, Direct3D's alpha test) is left out;
		// a shaded one is its shade alone. The picture is opaque.
		char const kFragmentShader[] =
			"#version 330 core\n"
			"in vec4 vShade;\n"
			"in vec2 vPlace;\n"
			"uniform sampler2D picture;\n"
			"uniform int textured;\n"
			"out vec4 colour;\n"
			"void main()\n"
			"{\n"
			"	vec3 rgb = vShade.rgb;\n"
			"	if (textured != 0)\n"
			"	{\n"
			"		vec4 texel = texture(picture, vPlace);\n"
			"		if (texel.a < 0.5019608)\n"
			"		{\n"
			"			discard;\n"
			"		}\n"
			"		rgb = texel.rgb * rgb;\n"
			"	}\n"
			"	colour = vec4(rgb, 1.0);\n"
			"}\n";

		uint8_t Shaded(uint32_t grey, float shade)
		{
			float const s = shade < 0.0f ? 0.0f : (shade > 1.0f ? 1.0f : shade);
			return (uint8_t)((uint32_t)((float)grey * s + 0.5f));
		}

		// Everything this file changes on the card, as it was, to put back
		struct Saved
		{
			GLint drawFramebuffer = 0, readFramebuffer = 0, viewport[4] = { 0, 0, 0, 0 }, program = 0, vertexArray = 0, arrayBuffer = 0, activeTexture = 0, texture = 0, sampler = 0;
			GLint polygonMode[2] = { 0, 0 }, depthFunc = 0, packAlignment = 0, unpackAlignment = 0;
			GLboolean depthTest = 0, cullFace = 0, blend = 0, scissor = 0, stencil = 0, depthMask = 0, colourMask[4] = { 0, 0, 0, 0 };
			GLfloat clearColour[4] = { 0, 0, 0, 0 };
			GLdouble clearDepth = 0;
		};

		void Set(GLFunctions const &gl, GLenum what, GLboolean on)
		{
			if (on)
			{
				gl.Enable(what);
			}
			else
			{
				gl.Disable(what);
			}
		}

		void Save(GLFunctions const &gl, Saved *s)
		{
			gl.GetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &s->drawFramebuffer);
			gl.GetIntegerv(GL_READ_FRAMEBUFFER_BINDING, &s->readFramebuffer);
			gl.GetIntegerv(GL_VIEWPORT, s->viewport);
			gl.GetIntegerv(GL_CURRENT_PROGRAM, &s->program);
			gl.GetIntegerv(GL_VERTEX_ARRAY_BINDING, &s->vertexArray);
			gl.GetIntegerv(GL_ARRAY_BUFFER_BINDING, &s->arrayBuffer);
			gl.GetIntegerv(GL_ACTIVE_TEXTURE, &s->activeTexture);
			gl.ActiveTexture(GL_TEXTURE0);   // the picture goes on stage 0, whichever stage was active: put back below
			gl.GetIntegerv(GL_TEXTURE_BINDING_2D, &s->texture);
			gl.GetIntegerv(GL_SAMPLER_BINDING, &s->sampler);
			gl.GetIntegerv(GL_POLYGON_MODE, s->polygonMode);
			gl.GetIntegerv(GL_DEPTH_FUNC, &s->depthFunc);
			gl.GetIntegerv(GL_PACK_ALIGNMENT, &s->packAlignment);
			gl.GetIntegerv(GL_UNPACK_ALIGNMENT, &s->unpackAlignment);
			s->depthTest = gl.IsEnabled(GL_DEPTH_TEST);
			s->cullFace = gl.IsEnabled(GL_CULL_FACE);
			s->blend = gl.IsEnabled(GL_BLEND);
			s->scissor = gl.IsEnabled(GL_SCISSOR_TEST);
			s->stencil = gl.IsEnabled(GL_STENCIL_TEST);
			gl.GetBooleanv(GL_DEPTH_WRITEMASK, &s->depthMask);
			gl.GetBooleanv(GL_COLOR_WRITEMASK, s->colourMask);
			gl.GetFloatv(GL_COLOR_CLEAR_VALUE, s->clearColour);
			gl.GetDoublev(GL_DEPTH_CLEAR_VALUE, &s->clearDepth);
		}

		void PutBack(GLFunctions const &gl, Saved const &s)
		{
			gl.BindFramebuffer(GL_DRAW_FRAMEBUFFER, (GLuint)s.drawFramebuffer);
			gl.BindFramebuffer(GL_READ_FRAMEBUFFER, (GLuint)s.readFramebuffer);
			gl.Viewport(s.viewport[0], s.viewport[1], s.viewport[2], s.viewport[3]);
			gl.UseProgram((GLuint)s.program);
			gl.BindVertexArray((GLuint)s.vertexArray);
			gl.BindBuffer(GL_ARRAY_BUFFER, (GLuint)s.arrayBuffer);
			gl.ActiveTexture(GL_TEXTURE0);
			gl.BindTexture(GL_TEXTURE_2D, (GLuint)s.texture);
			gl.BindSampler(0, (GLuint)s.sampler);
			gl.ActiveTexture((GLenum)s.activeTexture);
			gl.PolygonMode(GL_FRONT_AND_BACK, (GLenum)s.polygonMode[0]);
			gl.DepthFunc((GLenum)s.depthFunc);
			gl.PixelStorei(GL_PACK_ALIGNMENT, s.packAlignment);
			gl.PixelStorei(GL_UNPACK_ALIGNMENT, s.unpackAlignment);
			Set(gl, GL_DEPTH_TEST, s.depthTest);
			Set(gl, GL_CULL_FACE, s.cullFace);
			Set(gl, GL_BLEND, s.blend);
			Set(gl, GL_SCISSOR_TEST, s.scissor);
			Set(gl, GL_STENCIL_TEST, s.stencil);
			gl.DepthMask(s.depthMask);
			gl.ColorMask(s.colourMask[0], s.colourMask[1], s.colourMask[2], s.colourMask[3]);
			gl.ClearColor(s.clearColour[0], s.clearColour[1], s.clearColour[2], s.clearColour[3]);
			gl.ClearDepth(s.clearDepth);
		}

		// A shader made and compiled, or 0 with *why saying what the driver said
		GLuint MakeShader(GLFunctions const &gl, GLenum kind, char const *source, std::string *why)
		{
			GLuint const shader = gl.CreateShader(kind);

			if (!shader)
			{
				*why = "the picker's pictures: OpenGL gave no shader";
				return 0;
			}

			gl.ShaderSource(shader, 1, &source, NULL);
			gl.CompileShader(shader);

			GLint compiled = 0;

			gl.GetShaderiv(shader, GL_COMPILE_STATUS, &compiled);

			if (!compiled)
			{
				char log[512] = "";

				gl.GetShaderInfoLog(shader, (GLsizei)sizeof(log) - 1, NULL, log);
				*why = std::string("the picker's pictures: a shader didn't compile: ") + log;
				gl.DeleteShader(shader);
				return 0;
			}

			return shader;
		}
	}

	struct ShapeThumbRenderer::Parts
	{
		GLFunctions gl = {};
		bool found = false;
		GLuint program = 0, vertexArray = 0, vertexBuffer = 0, framebuffer = 0, colour = 0, depth = 0;
		GLint cameraAndLens = -1, picture = -1, textured = -1;

		// Gives every object back (with a context; with none the context's own end has taken them)
		void Release()
		{
			if (!found || !PlatformGL_IsReady())
			{
				program = vertexArray = vertexBuffer = framebuffer = colour = depth = 0;
				return;
			}

			if (framebuffer) { gl.DeleteFramebuffers(1, &framebuffer); }
			if (colour) { gl.DeleteRenderbuffers(1, &colour); }
			if (depth) { gl.DeleteRenderbuffers(1, &depth); }
			if (vertexBuffer) { gl.DeleteBuffers(1, &vertexBuffer); }
			if (vertexArray) { gl.DeleteVertexArrays(1, &vertexArray); }
			if (program) { gl.DeleteProgram(program); }

			program = vertexArray = vertexBuffer = framebuffer = colour = depth = 0;
			RenderGL_ForgetTheBinds();   // something was let go that the renderer may have thought bound
		}
	};

	ShapeThumbRenderer::ShapeThumbRenderer() : parts(new Parts())
	{
	}

	ShapeThumbRenderer::~ShapeThumbRenderer()
	{
		Close();
		delete parts;
	}

	bool ShapeThumbRenderer::IsOpen() const
	{
		return parts->framebuffer != 0;
	}

	bool ShapeThumbRenderer::Open(std::string *why)
	{
		std::string ignored;

		why = why ? why : &ignored;
		Close();

		if (!PlatformGL_IsReady())
		{
			*why = "the picker's pictures: there is no OpenGL window to draw on yet";
			return false;
		}

		GLFunctions &gl = parts->gl;
		bool all = true;

		#define AVP_THUMB_GL_LOAD(type, name) \
			{ \
				void *const address = PlatformGL_ProcAddress("gl" #name); \
				gl.name = reinterpret_cast<type>(address); \
				all = all && address != NULL; \
			}
		AVP_THUMB_GL_FUNCTIONS(AVP_THUMB_GL_LOAD)
		#undef AVP_THUMB_GL_LOAD

		if (!all)
		{
			*why = "the picker's pictures: this OpenGL does not give every function they need";
			return false;
		}

		parts->found = true;

		Saved saved;

		Save(gl, &saved);

		// the shaders and the program
		GLuint const vertexShader = MakeShader(gl, GL_VERTEX_SHADER, kVertexShader, why);
		GLuint const fragmentShader = vertexShader ? MakeShader(gl, GL_FRAGMENT_SHADER, kFragmentShader, why) : 0;
		bool made = vertexShader && fragmentShader;

		if (made)
		{
			parts->program = gl.CreateProgram();

			if (parts->program)
			{
				gl.AttachShader(parts->program, vertexShader);
				gl.AttachShader(parts->program, fragmentShader);
				gl.LinkProgram(parts->program);

				GLint linked = 0;

				gl.GetProgramiv(parts->program, GL_LINK_STATUS, &linked);

				if (!linked)
				{
					char log[512] = "";

					gl.GetProgramInfoLog(parts->program, (GLsizei)sizeof(log) - 1, NULL, log);
					*why = std::string("the picker's pictures: their shaders didn't link: ") + log;
					made = false;
				}
			}
			else
			{
				*why = "the picker's pictures: OpenGL gave no program";
				made = false;
			}
		}

		if (vertexShader) { gl.DeleteShader(vertexShader); }
		if (fragmentShader) { gl.DeleteShader(fragmentShader); }

		if (made)
		{
			parts->cameraAndLens = gl.GetUniformLocation(parts->program, "cameraAndLens");
			parts->picture = gl.GetUniformLocation(parts->program, "picture");
			parts->textured = gl.GetUniformLocation(parts->program, "textured");
			made = parts->cameraAndLens >= 0 && parts->picture >= 0 && parts->textured >= 0;

			if (!made)
			{
				*why = "the picker's pictures: their shader's settings are not where they were put";
			}
		}

		// the corners' room: one vertex array and one buffer, filled at every draw
		if (made)
		{
			gl.GenVertexArrays(1, &parts->vertexArray);
			gl.GenBuffers(1, &parts->vertexBuffer);
			gl.BindVertexArray(parts->vertexArray);
			gl.BindBuffer(GL_ARRAY_BUFFER, parts->vertexBuffer);
			gl.VertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, (GLsizei)sizeof(Vertex), (const void *)offsetof(Vertex, x));
			gl.VertexAttribPointer(1, 4, GL_UNSIGNED_BYTE, GL_TRUE, (GLsizei)sizeof(Vertex), (const void *)offsetof(Vertex, red));
			gl.VertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, (GLsizei)sizeof(Vertex), (const void *)offsetof(Vertex, u));
			gl.EnableVertexAttribArray(0);
			gl.EnableVertexAttribArray(1);
			gl.EnableVertexAttribArray(2);
			made = parts->vertexArray && parts->vertexBuffer;

			if (!made)
			{
				*why = "the picker's pictures: OpenGL gave no room for their corners";
			}
		}

		// the picture's own framebuffer: a colour picture and a depth buffer, kShapeThumbDrawSide square
		if (made)
		{
			gl.GenFramebuffers(1, &parts->framebuffer);
			gl.GenRenderbuffers(1, &parts->colour);
			gl.GenRenderbuffers(1, &parts->depth);
			gl.BindRenderbuffer(GL_RENDERBUFFER, parts->colour);
			gl.RenderbufferStorage(GL_RENDERBUFFER, GL_RGBA8, kShapeThumbDrawSide, kShapeThumbDrawSide);
			gl.BindRenderbuffer(GL_RENDERBUFFER, parts->depth);
			gl.RenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, kShapeThumbDrawSide, kShapeThumbDrawSide);
			gl.BindFramebuffer(GL_FRAMEBUFFER, parts->framebuffer);
			gl.FramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, parts->colour);
			gl.FramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, parts->depth);
			made = parts->framebuffer && gl.CheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;

			if (!made)
			{
				*why = "the picker's pictures: OpenGL could not make a picture to draw on";
			}
		}

		gl.BindRenderbuffer(GL_RENDERBUFFER, 0);
		PutBack(gl, saved);
		RenderGL_ForgetTheBinds();

		if (!made)
		{
			Close();
			return false;
		}

		return true;
	}

	void ShapeThumbRenderer::Close()
	{
		parts->Release();
	}

	bool ShapeThumbRenderer::Draw(std::vector<ShapeThumbBatch> const &batches, std::vector<ShapeThumbTexture> const &textures, float const eye[3], float const at[3],
		float fieldOfView, uint32_t background, std::vector<uint8_t> *bgra, std::string *why, bool *tryLater)
	{
		std::string ignored;

		why = why ? why : &ignored;

		if (tryLater)
		{
			*tryLater = false;   // OpenGL has no lost device: a picture that fails here is not made again by waiting
		}

		if (!bgra || !parts->framebuffer || !PlatformGL_IsReady())
		{
			*why = "the picker's pictures: no device";
			return false;
		}

		// the near plane below holds a framed sphere only for a lens up to about 89 degrees across: a wider one is refused
		if (!(fieldOfView > 0.01f && fieldOfView <= kShapeThumbMostFieldOfView))
		{
			*why = "the picker's pictures: a lens wider than the renderer frames";
			return false;
		}

		float view[4][4], lens[4][4];
		float const distance = sqrtf((at[0] - eye[0]) * (at[0] - eye[0]) + (at[1] - eye[1]) * (at[1] - eye[1]) + (at[2] - eye[2]) * (at[2] - eye[2]));

		// the depth: from just in front of the shape's nearest possible point to past its farthest (the camera frames a sphere round the middle: the radius
		// is at most the distance times the lens' half-angle sine, so half the distance either side holds it)
		float const nearPlane = distance * 0.3f > 1.0f ? distance * 0.3f : 1.0f;

		if (!ShapeThumb_ViewMatrix(eye, at, view) || !ShapeThumb_LensMatrix(fieldOfView, nearPlane, distance * 2.0f + 1.0f, lens))
		{
			*why = "the picker's pictures: the camera can't be made (the shape has no size)";
			return false;
		}

		// view x lens, row by row (a point times the view, then the lens: Direct3D's order), handed to OpenGL as it is (see the top of this file)
		float both[16];

		for (int row = 0; row < 4; row++)
		{
			for (int column = 0; column < 4; column++)
			{
				float sum = 0.0f;

				for (int k = 0; k < 4; k++)
				{
					sum += view[row][k] * lens[k][column];
				}

				both[row * 4 + column] = sum;
			}
		}

		// EVERY ALLOCATION BEFORE THE DRAWING: the corners' room for the largest draw and the read-back's rows, so nothing between the first change of the card's
		// settings and the putting back of them can throw
		std::vector<Vertex> corners;
		std::vector<uint8_t> turned;

		try
		{
			corners.reserve(kTrianglesPerDraw * 3);
			turned.assign((size_t)kShapeThumbDrawSide * (size_t)kShapeThumbDrawSide * 4, 0);
		}
		catch (...)
		{
			*why = "the picker's pictures: no room to draw a picture";
			return false;
		}

		GLFunctions const &gl = parts->gl;
		Saved saved;

		Save(gl, &saved);

		// each picture's pixels a texture for this drawing only
		std::vector<GLuint> made(textures.size(), 0);

		gl.PixelStorei(GL_UNPACK_ALIGNMENT, 1);
		gl.PixelStorei(GL_PACK_ALIGNMENT, 1);
		gl.BindSampler(0, 0);   // the game's own sampler on this stage would override the texture's settings

		for (size_t i = 0; i < textures.size(); i++)
		{
			ShapeThumbTexture const &t = textures[i];

			if (t.width == 0 || t.height == 0 || t.width > kShapeThumbMostTextureSide || t.height > kShapeThumbMostTextureSide ||
				t.bgra.size() != (size_t)t.width * (size_t)t.height * 4)
			{
				continue;
			}

			GLuint name = 0;

			gl.GenTextures(1, &name);

			if (!name)
			{
				continue;
			}

			gl.BindTexture(GL_TEXTURE_2D, name);
			gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
			gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
			gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
			gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
			gl.TexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, (GLsizei)t.width, (GLsizei)t.height, 0, GL_BGRA, GL_UNSIGNED_BYTE, t.bgra.data());
			made[i] = name;
		}

		// the settings of this drawing, as Direct3D's side sets them: no light (the shade is in each corner), both sides, depth tested and written, nothing mixed
		gl.BindFramebuffer(GL_FRAMEBUFFER, parts->framebuffer);
		gl.Viewport(0, 0, kShapeThumbDrawSide, kShapeThumbDrawSide);
		gl.Disable(GL_CULL_FACE);
		gl.Disable(GL_BLEND);
		gl.Disable(GL_SCISSOR_TEST);
		gl.Disable(GL_STENCIL_TEST);
		gl.Enable(GL_DEPTH_TEST);
		gl.DepthFunc(GL_LEQUAL);
		gl.DepthMask(GL_TRUE);
		gl.ColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
		gl.PolygonMode(GL_FRONT_AND_BACK, GL_FILL);
		gl.ClearColor((float)((background >> 16) & 0xFF) / 255.0f, (float)((background >> 8) & 0xFF) / 255.0f, (float)(background & 0xFF) / 255.0f, 1.0f);
		gl.ClearDepth(1.0);
		gl.Clear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

		gl.UseProgram(parts->program);
		gl.UniformMatrix4fv(parts->cameraAndLens, 1, GL_FALSE, both);
		gl.Uniform1i(parts->picture, 0);
		gl.BindVertexArray(parts->vertexArray);
		gl.BindBuffer(GL_ARRAY_BUFFER, parts->vertexBuffer);

		while (gl.GetError() != GL_NO_ERROR)
		{
			// (errors the game left are not this drawing's: counted from here)
		}

		for (ShapeThumbBatch const &batch : batches)
		{
			GLuint const texture = batch.picture >= 0 && (size_t)batch.picture < made.size() ? made[(size_t)batch.picture] : 0;

			gl.BindTexture(GL_TEXTURE_2D, texture);
			gl.Uniform1i(parts->textured, texture ? 1 : 0);

			// a textured corner is the texel times its shade (white times the shade); a shaded one is a light grey times it
			uint32_t const grey = texture ? 255u : 200u;
			size_t const triangles = batch.corners.size() / 3;

			for (size_t first = 0; first < triangles; first += kTrianglesPerDraw)
			{
				size_t const count = triangles - first < kTrianglesPerDraw ? triangles - first : kTrianglesPerDraw;

				corners.resize(count * 3);   // (inside the room reserved before: never an allocation here)

				for (size_t k = 0; k < count * 3; k++)
				{
					ShapeThumbCorner const &c = batch.corners[first * 3 + k];
					uint8_t const level = Shaded(grey, c.shade);

					corners[k] = { c.x, c.y, c.z, level, level, level, 255, texture ? c.u : 0.0f, texture ? c.v : 0.0f };
				}

				gl.BufferData(GL_ARRAY_BUFFER, (GLsizeiptr)(corners.size() * sizeof(Vertex)), corners.data(), GL_STREAM_DRAW);
				gl.DrawArrays(GL_TRIANGLES, 0, (GLsizei)(count * 3));
			}
		}

		bool const drewAll = gl.GetError() == GL_NO_ERROR;

		// read the picture back (OpenGL's first row is the bottom; each row is turned over into place), blue green red alpha
		gl.ReadPixels(0, 0, kShapeThumbDrawSide, kShapeThumbDrawSide, GL_BGRA, GL_UNSIGNED_BYTE, turned.data());
		bool const readBack = gl.GetError() == GL_NO_ERROR;

		for (GLuint name : made)
		{
			if (name)
			{
				gl.DeleteTextures(1, &name);
			}
		}

		PutBack(gl, saved);
		RenderGL_ForgetTheBinds();

		if (!drewAll)
		{
			*why = "the picker's pictures: the card refused a part of the drawing";
			return false;
		}

		if (!readBack)
		{
			*why = "the picker's pictures: a picture could not be read back";
			return false;
		}

		// rows top first: the read-back's last row is the picture's first
		size_t const rowBytes = (size_t)kShapeThumbDrawSide * 4;
		std::vector<uint8_t> upright;

		try
		{
			upright.resize(turned.size());
		}
		catch (...)
		{
			*why = "the picker's pictures: no room to turn a picture over";
			return false;
		}

		for (size_t row = 0; row < (size_t)kShapeThumbDrawSide; row++)
		{
			memcpy(&upright[row * rowBytes], &turned[((size_t)kShapeThumbDrawSide - 1 - row) * rowBytes], rowBytes);
		}

		ShapeThumb_HalveSmooth(upright.data(), kShapeThumbDrawSide, (int32_t)rowBytes, bgra);
		return true;
	}
}
