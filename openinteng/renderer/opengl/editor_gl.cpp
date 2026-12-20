// See editor_gl.h. Written 2026-12-19 by Vasquez for AVP_OpenInteng (the beta.0 plan, piece B: the editor's drawing behind the render seam). AVP_OpenInteng's own code: see
// License.txt, "AVP_OpenInteng's own code". Most of it is the thumbnail renderer's own code (shape_thumb_render_gl.cpp), moved here to be shared.

#include "editor_gl.h"

#include "platform_gl.h"        // PlatformGL_IsReady, PlatformGL_ProcAddress
#include "render_gl_binds.h"    // RenderGL_ForgetTheBinds

namespace host
{
	namespace editor_gl
	{
		namespace
		{
			void Set(Functions const &gl, GLenum what, GLboolean on)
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

			// A shader made and compiled, or 0 with *why saying what the driver said
			GLuint MakeShader(Functions const &gl, GLenum kind, char const *source, std::string *why)
			{
				GLuint const shader = gl.CreateShader(kind);

				if (!shader)
				{
					*why = "OpenGL gave no shader";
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
					*why = std::string("a shader didn't compile: ") + log;
					gl.DeleteShader(shader);
					return 0;
				}

				return shader;
			}
		}

		bool Load(Functions *gl, std::string *why)
		{
			if (!PlatformGL_IsReady())
			{
				*why = "there is no OpenGL window to draw on yet";
				return false;
			}

			return LoadFrom(gl, PlatformGL_ProcAddress, why);
		}

		bool LoadFrom(Functions *gl, void *(*addressOf)(char const *name), std::string *why)
		{
			bool all = true;

			#define AVP_EDITOR_GL_LOAD(type, name) \
				{ \
					void *const address = addressOf("gl" #name); \
					gl->name = reinterpret_cast<type>(address); \
					all = all && address != NULL; \
				}
			AVP_EDITOR_GL_FUNCTIONS(AVP_EDITOR_GL_LOAD)
			#undef AVP_EDITOR_GL_LOAD

			if (!all)
			{
				*why = "this OpenGL does not give every function the drawing needs";
				return false;
			}

			return true;
		}

		void Save(Functions const &gl, Saved *s)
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
			s->dither = gl.IsEnabled(GL_DITHER);
			gl.GetBooleanv(GL_DEPTH_WRITEMASK, &s->depthMask);
			gl.GetBooleanv(GL_COLOR_WRITEMASK, s->colourMask);
			gl.GetFloatv(GL_COLOR_CLEAR_VALUE, s->clearColour);
			gl.GetDoublev(GL_DEPTH_CLEAR_VALUE, &s->clearDepth);
		}

		void PutBack(Functions const &gl, Saved const &s)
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
			Set(gl, GL_DITHER, s.dither);
			gl.DepthMask(s.depthMask);
			gl.ColorMask(s.colourMask[0], s.colourMask[1], s.colourMask[2], s.colourMask[3]);
			gl.ClearColor(s.clearColour[0], s.clearColour[1], s.clearColour[2], s.clearColour[3]);
			gl.ClearDepth(s.clearDepth);
			RenderGL_ForgetTheBinds();
		}

		void SetFlatDrawing(Functions const &gl)
		{
			gl.PixelStorei(GL_UNPACK_ALIGNMENT, 1);
			gl.PixelStorei(GL_PACK_ALIGNMENT, 1);
			gl.BindSampler(0, 0);   // the game's own sampler on this stage would override a texture's settings
			gl.Disable(GL_CULL_FACE);
			gl.Disable(GL_BLEND);
			gl.Disable(GL_SCISSOR_TEST);
			gl.Disable(GL_STENCIL_TEST);
			gl.Disable(GL_DITHER);
			gl.Enable(GL_DEPTH_TEST);
			gl.DepthFunc(GL_LEQUAL);
			gl.DepthMask(GL_TRUE);
			gl.ColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
			gl.PolygonMode(GL_FRONT_AND_BACK, GL_FILL);
		}

		void ForgetErrors(Functions const &gl)
		{
			for (int i = 0; i < 16 && gl.GetError() != GL_NO_ERROR; i++)
			{
			}
		}

		void CameraTimesLens(float const camera[4][4], float const lens[4][4], float out[16])
		{
			for (int row = 0; row < 4; row++)
			{
				for (int column = 0; column < 4; column++)
				{
					float sum = 0.0f;

					for (int k = 0; k < 4; k++)
					{
						sum += camera[row][k] * lens[k][column];
					}

					out[row * 4 + column] = sum;
				}
			}
		}

		GLuint MakeProgram(Functions const &gl, char const *vertexShader, char const *fragmentShader, std::string *why)
		{
			GLuint const vertex = MakeShader(gl, GL_VERTEX_SHADER, vertexShader, why);
			GLuint const fragment = vertex ? MakeShader(gl, GL_FRAGMENT_SHADER, fragmentShader, why) : 0;
			GLuint program = 0;

			if (vertex && fragment)
			{
				program = gl.CreateProgram();

				if (program)
				{
					gl.AttachShader(program, vertex);
					gl.AttachShader(program, fragment);
					gl.LinkProgram(program);

					GLint linked = 0;

					gl.GetProgramiv(program, GL_LINK_STATUS, &linked);

					if (!linked)
					{
						char log[512] = "";

						gl.GetProgramInfoLog(program, (GLsizei)sizeof(log) - 1, NULL, log);
						*why = std::string("the shaders didn't link: ") + log;
						gl.DeleteProgram(program);
						program = 0;
					}
				}
				else
				{
					*why = "OpenGL gave no program";
				}
			}

			if (vertex) { gl.DeleteShader(vertex); }
			if (fragment) { gl.DeleteShader(fragment); }

			return program;
		}

		bool Picture::Make(Functions const &gl, int width, int height, std::string *why)
		{
			gl.GenFramebuffers(1, &framebuffer);
			gl.GenRenderbuffers(1, &colour);
			gl.GenRenderbuffers(1, &depth);

			if (!framebuffer || !colour || !depth)
			{
				*why = "OpenGL could not make a picture to draw on";
				ReleaseOnOwnContext(gl);   // on the context as it is now, whichever thread: Release asks the game's window and wipes the game renderer's record, which a worker must not
				return false;
			}

			gl.BindRenderbuffer(GL_RENDERBUFFER, colour);
			gl.RenderbufferStorage(GL_RENDERBUFFER, GL_RGBA8, width, height);
			gl.BindRenderbuffer(GL_RENDERBUFFER, depth);
			gl.RenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, width, height);
			gl.BindRenderbuffer(GL_RENDERBUFFER, 0);
			gl.BindFramebuffer(GL_FRAMEBUFFER, framebuffer);
			gl.FramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, colour);
			gl.FramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, depth);

			if (gl.CheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
			{
				*why = "OpenGL could not make a picture to draw on";
				ReleaseOnOwnContext(gl);   // on the context as it is now, whichever thread: Release asks the game's window and wipes the game renderer's record, which a worker must not
				return false;
			}

			return true;
		}

		void Picture::Release(Functions const &gl)
		{
			if (!PlatformGL_IsReady())
			{
				framebuffer = colour = depth = 0;
				return;
			}

			ReleaseOnOwnContext(gl);
			RenderGL_ForgetTheBinds();   // something was let go that the renderer may have thought bound
		}

		void Picture::ReleaseOnOwnContext(Functions const &gl)
		{
			if (framebuffer) { gl.DeleteFramebuffers(1, &framebuffer); }
			if (colour) { gl.DeleteRenderbuffers(1, &colour); }
			if (depth) { gl.DeleteRenderbuffers(1, &depth); }

			framebuffer = colour = depth = 0;
		}
	}
}
