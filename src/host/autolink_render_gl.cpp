// See autolink_render.h. Written 2026-12-19 by Vasquez for AVP_OpenInteng (the beta.0 plan, piece B: the editor's drawing behind the render seam). AVP_OpenInteng's own code:
// see License.txt, "AVP_OpenInteng's own code".
//
// THE OPENGL SIDE (Linux; Windows builds autolink_render_d3d.cpp). The same picture: each record's polygons (autolink_render_common.h) in one vertex buffer made once per scene,
// the records of shown[] drawn from the view's camera into a 320 x 240 picture of our own with a depth buffer, both sides, no light, no texture, each triangle the colour of its ID,
// read back in 32 bits. No device of its own and no hidden window: the picture is a framebuffer object on the game's context (editor_gl.h says what that means for the settings), so
// nothing is lost and nothing is reset.
//
// THE ID MUST COME BACK EXACT. It is a whole number that goes in as an unsigned integer attribute (a flat one: no triangle is mixed with another), is cut into its three bytes in the
// shader and written to an 8-bit picture, which comes back as it went in: nothing is blended, dithered or filtered (editor_gl.h SetFlatDrawing).
// THE DEPTH is turned from Direct3D's 0 to 1 to OpenGL's -1 to 1 in the shader (z' = 2z - w), so the near plane clips where Direct3D's does; the rows come back bottom first and are turned over.

#include "autolink_render.h"

#include "autolink_render_common.h"
#include "autolink_scene.h"

#include "editor_gl.h"
#include "platform_gl.h"        // PlatformGL_IsReady
#include "render_gl_binds.h"    // RenderGL_ForgetTheBinds

#include <string.h>

#include <string>
#include <vector>

namespace host
{
	namespace
	{
		size_t const kTrianglesPerDraw = 60000;   // in one call, as Direct3D's side draws them

		char const kVertexShader[] =
			"#version 330 core\n"
			"layout(location = 0) in vec3 position;\n"
			"layout(location = 1) in uint idColour;\n"
			"uniform mat4 cameraAndLens;\n"
			"flat out uint vId;\n"
			"void main()\n"
			"{\n"
			"	vId = idColour;\n"
			"	vec4 clip = cameraAndLens * vec4(position, 1.0);\n"
			"	gl_Position = vec4(clip.xy, 2.0 * clip.z - clip.w, clip.w);\n"
			"}\n";

		// the colour is 0xFFRRGGBB (Direct3D's D3DCOLOR, as autolink_render_common.h holds it): its three bytes, written as they are
		char const kFragmentShader[] =
			"#version 330 core\n"
			"flat in uint vId;\n"
			"out vec4 colour;\n"
			"void main()\n"
			"{\n"
			"	colour = vec4(float((vId >> 16) & 255u), float((vId >> 8) & 255u), float(vId & 255u), 255.0) / 255.0;\n"
			"}\n";
	}

	struct AutoLinkRenderer::Parts
	{
		editor_gl::Functions gl = {};
		bool found = false;
		GLuint program = 0, vertexArray = 0, vertexBuffer = 0;
		GLint cameraAndLens = -1;
		editor_gl::Picture target;   // kAutoLinkPictureWidth x kAutoLinkPictureHeight, with its depth
		AutoLinkHeld scene;          // the scene's triangles, and module n's: scene.firstOf

		// The scene's corners into the card's buffer, with the vertex array's layout (the caller has saved the settings and puts them back)
		bool Upload(std::string *why)
		{
			if (!vertexArray || !vertexBuffer)
			{
				return true;   // not open: Open does it
			}

			gl.BindVertexArray(vertexArray);
			gl.BindBuffer(GL_ARRAY_BUFFER, vertexBuffer);

			while (gl.GetError() != GL_NO_ERROR)
			{
				// (errors the game left are not this upload's: counted from here)
			}

			gl.BufferData(GL_ARRAY_BUFFER, (GLsizeiptr)(scene.corners.size() * sizeof(AutoLinkCorner)), scene.corners.empty() ? NULL : scene.corners.data(), GL_STATIC_DRAW);
			gl.VertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, (GLsizei)sizeof(AutoLinkCorner), (const void *)offsetof(AutoLinkCorner, x));
			gl.VertexAttribIPointer(1, 1, GL_UNSIGNED_INT, (GLsizei)sizeof(AutoLinkCorner), (const void *)offsetof(AutoLinkCorner, colour));
			gl.EnableVertexAttribArray(0);
			gl.EnableVertexAttribArray(1);

			if (gl.GetError() != GL_NO_ERROR)
			{
				*why = "AutoLink: no vertex buffer for the scene";
				return false;
			}

			return true;
		}

		void Release()
		{
			if (found && PlatformGL_IsReady())
			{
				target.Release(gl);

				if (vertexBuffer) { gl.DeleteBuffers(1, &vertexBuffer); }
				if (vertexArray) { gl.DeleteVertexArrays(1, &vertexArray); }
				if (program) { gl.DeleteProgram(program); }
				RenderGL_ForgetTheBinds();
			}

			target = editor_gl::Picture();
			program = vertexArray = vertexBuffer = 0;
		}
	};

	AutoLinkRenderer::AutoLinkRenderer() : parts(new Parts())
	{
	}

	AutoLinkRenderer::~AutoLinkRenderer()
	{
		Close();
		delete parts;
	}

	bool AutoLinkRenderer::Open(std::string *why)
	{
		std::string ignored;
		std::string said;

		why = why ? why : &ignored;
		Close();

		if (!editor_gl::Load(&parts->gl, &said))
		{
			*why = "AutoLink: " + said;
			return false;
		}

		parts->found = true;

		editor_gl::Functions const &gl = parts->gl;
		editor_gl::Saved saved;

		editor_gl::Save(gl, &saved);

		bool made = false;

		parts->program = editor_gl::MakeProgram(gl, kVertexShader, kFragmentShader, &said);

		if (parts->program)
		{
			parts->cameraAndLens = gl.GetUniformLocation(parts->program, "cameraAndLens");
			made = parts->cameraAndLens >= 0;

			if (!made)
			{
				said = "the picture's shader's setting is not where it was put";
			}
		}

		if (made)
		{
			gl.GenVertexArrays(1, &parts->vertexArray);
			gl.GenBuffers(1, &parts->vertexBuffer);
			made = parts->vertexArray && parts->vertexBuffer && parts->Upload(&said);
		}

		made = made && parts->target.Make(gl, kAutoLinkPictureWidth, kAutoLinkPictureHeight, &said);

		editor_gl::PutBack(gl, saved);

		if (!made)
		{
			*why = said.compare(0, 9, "AutoLink:") == 0 ? said : "AutoLink: " + said;
			Close();
			return false;
		}

		return true;
	}

	void AutoLinkRenderer::Close()
	{
		parts->Release();
	}

	size_t AutoLinkRenderer::ModuleCount() const
	{
		return parts->scene.firstOf.empty() ? 0 : parts->scene.firstOf.size() - 1;
	}

	bool AutoLinkRenderer::Load(AutoLinkScene const &scene, size_t *leftOut, std::string *why)
	{
		std::vector<PortalModule> records;

		records.reserve(scene.list.size());

		for (AutoLinkModule const &one : scene.list)
		{
			records.push_back(one.module);
		}

		return Load(records, leftOut, why);
	}

	bool AutoLinkRenderer::Load(std::vector<PortalModule> const &records, size_t *leftOut, std::string *why)
	{
		std::string ignored;

		why = why ? why : &ignored;

		if (!parts->scene.Build(records, leftOut, why))
		{
			return false;
		}

		if (!parts->vertexArray)
		{
			return true;   // not open yet: Open puts the corners on the card
		}

		editor_gl::Saved saved;

		editor_gl::Save(parts->gl, &saved);

		bool const uploaded = parts->Upload(why);

		editor_gl::PutBack(parts->gl, saved);
		return uploaded;
	}

	bool AutoLinkRenderer::Picture(AutoLinkView const &view, std::vector<uint8_t> const &shown, std::vector<uint32_t> *pixels, std::string *why)
	{
		std::string ignored;

		why = why ? why : &ignored;

		if (!pixels || !parts->target.framebuffer || !PlatformGL_IsReady())
		{
			*why = "AutoLink: no device";
			return false;
		}

		// the camera and the lens (autolink_render_common.h), as one matrix for the shader
		float camera[4][4], lens[4][4], both[16];

		AutoLink_PictureMatrices(view, parts->scene, shown, camera, lens);
		editor_gl::CameraTimesLens(camera, lens, both);

		// EVERY ALLOCATION BEFORE THE DRAWING: the read-back's room, so nothing between the first change of the card's settings and the putting back of them can throw
		size_t const width = (size_t)kAutoLinkPictureWidth, height = (size_t)kAutoLinkPictureHeight;
		std::vector<uint32_t> raw;

		try
		{
			raw.assign(width * height, 0);
			pixels->resize(width * height);
		}
		catch (...)
		{
			*why = "AutoLink: no room for the picture";
			return false;
		}

		editor_gl::Functions const &gl = parts->gl;
		editor_gl::Saved saved;

		editor_gl::Save(gl, &saved);
		editor_gl::SetFlatDrawing(gl);
		gl.BindFramebuffer(GL_FRAMEBUFFER, parts->target.framebuffer);
		gl.Viewport(0, 0, kAutoLinkPictureWidth, kAutoLinkPictureHeight);
		gl.ClearColor(0.0f, 0.0f, 0.0f, 1.0f);
		gl.ClearDepth(1.0);
		gl.Clear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

		gl.UseProgram(parts->program);
		gl.UniformMatrix4fv(parts->cameraAndLens, 1, GL_FALSE, both);
		gl.BindVertexArray(parts->vertexArray);

		while (gl.GetError() != GL_NO_ERROR)
		{
			// (errors the game left are not this picture's: counted from here)
		}

		for (size_t m = 0; m + 1 < parts->scene.firstOf.size() && m < shown.size(); m++)
		{
			if (!shown[m])
			{
				continue;
			}

			for (size_t first = parts->scene.firstOf[m]; first < parts->scene.firstOf[m + 1]; first += kTrianglesPerDraw)
			{
				size_t const left = parts->scene.firstOf[m + 1] - first;

				gl.DrawArrays(GL_TRIANGLES, (GLint)(first * 3), (GLsizei)((left < kTrianglesPerDraw ? left : kTrianglesPerDraw) * 3));
			}
		}

		bool const drewAll = gl.GetError() == GL_NO_ERROR;

		// blue green red and the unused byte, as one number each: the ID is in its low 24 bits (the first row read is the bottom's)
		gl.ReadPixels(0, 0, kAutoLinkPictureWidth, kAutoLinkPictureHeight, GL_BGRA, GL_UNSIGNED_BYTE, raw.data());

		bool const readBack = gl.GetError() == GL_NO_ERROR;

		editor_gl::PutBack(gl, saved);

		if (!drewAll)
		{
			*why = "AutoLink: the card refused a part of the drawing";
			return false;
		}

		if (!readBack)
		{
			*why = "AutoLink: the picture could not be read back";
			return false;
		}

		for (size_t r = 0; r < height; r++)
		{
			uint32_t const *const from = &raw[(height - 1 - r) * width];

			for (size_t c = 0; c < width; c++)
			{
				(*pixels)[r * width + c] = from[c] & 0x00FFFFFFu;
			}
		}

		return true;
	}
}
