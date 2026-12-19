// The picker's pictures' pure part: the camera's two matrices (row-vector form as Direct3D 9 takes them) and the halving of a picture (shape_thumb_render.h says what each
// is). No Direct3D or OpenGL here, so every renderer (shape_thumb_render_d3d.cpp, shape_thumb_render_gl.cpp) and the tests use it as it is, and each can be tried
// without a card. Moved out of shape_thumb_render.cpp (now shape_thumb_render_d3d.cpp) 2026-12-19, unchanged.
#include "shape_thumb_render.h"

#include <math.h>
#include <string.h>

namespace host
{
	bool ShapeThumb_ViewMatrix(float const eye[3], float const at[3], float view[4][4])
	{
		// the camera's rows in the world: forward toward the target; right = down x forward and down = forward x right, as the world is (x right, y down, z
		// forward: right x down = forward); Direct3D's y is up, so the down row goes in turned over (as autolink_render.cpp does with the game's own rows)
		float f[3] = { at[0] - eye[0], at[1] - eye[1], at[2] - eye[2] };
		float const fl = sqrtf(f[0] * f[0] + f[1] * f[1] + f[2] * f[2]);

		if (!(fl > 1e-6f))
		{
			return false;
		}

		for (float &c : f)
		{
			c /= fl;
		}

		// down x forward with down (0, 1, 0): (1 * f2 - 0 * f1, 0 * f0 - 0 * f2, 0 * f1 - 1 * f0) = (f2, 0, -f0)
		float r[3] = { f[2], 0.0f, -f[0] };
		float const rl = sqrtf(r[0] * r[0] + r[2] * r[2]);

		if (!(rl > 1e-6f))
		{
			r[0] = 1.0f;   // looking straight down or up: any right will do
			r[2] = 0.0f;
		}
		else
		{
			r[0] /= rl;
			r[2] /= rl;
		}

		float const d[3] = { f[1] * r[2] - f[2] * r[1], f[2] * r[0] - f[0] * r[2], f[0] * r[1] - f[1] * r[0] };   // forward x right

		memset(view, 0, sizeof(float) * 16);

		for (int i = 0; i < 3; i++)
		{
			view[i][0] = r[i];
			view[i][1] = -d[i];
			view[i][2] = f[i];
		}

		view[3][0] = -(r[0] * eye[0] + r[1] * eye[1] + r[2] * eye[2]);
		view[3][1] = d[0] * eye[0] + d[1] * eye[1] + d[2] * eye[2];
		view[3][2] = -(f[0] * eye[0] + f[1] * eye[1] + f[2] * eye[2]);
		view[3][3] = 1.0f;
		return true;
	}

	bool ShapeThumb_LensMatrix(float fieldOfView, float nearPlane, float farPlane, float lens[4][4])
	{
		if (!(fieldOfView > 0.01f && fieldOfView < 3.0f) || !(nearPlane > 0.0f) || !(farPlane > nearPlane))
		{
			return false;
		}

		float const scale = 1.0f / tanf(fieldOfView / 2.0f);

		memset(lens, 0, sizeof(float) * 16);
		lens[0][0] = scale;
		lens[1][1] = scale;
		lens[2][2] = farPlane / (farPlane - nearPlane);
		lens[2][3] = 1.0f;
		lens[3][2] = -nearPlane * farPlane / (farPlane - nearPlane);
		return true;
	}

	void ShapeThumb_HalveSmooth(uint8_t const *pixels, int32_t side, int32_t pitch, std::vector<uint8_t> *out)
	{
		int32_t const half = side / 2;

		out->assign((size_t)half * (size_t)half * 4, 0);

		for (int32_t y = 0; y < half; y++)
		{
			uint8_t const *const top = pixels + (size_t)(2 * y) * (size_t)pitch;
			uint8_t const *const bottom = top + pitch;

			for (int32_t x = 0; x < half; x++)
			{
				uint8_t *const to = &(*out)[((size_t)y * (size_t)half + (size_t)x) * 4];

				for (int c = 0; c < 3; c++)
				{
					unsigned const sum = (unsigned)top[(2 * x) * 4 + c] + top[(2 * x + 1) * 4 + c] + bottom[(2 * x) * 4 + c] + bottom[(2 * x + 1) * 4 + c];
					to[c] = (uint8_t)((sum + 2) / 4);
				}

				to[3] = 255;
			}
		}
	}
}
