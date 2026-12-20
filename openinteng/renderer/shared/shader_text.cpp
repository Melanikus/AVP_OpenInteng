// See shader_text.h. Written 2026-11-19 by Melanikus (Drake) for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
#include "shader_text.h"

#include <string.h>

namespace
{
	size_t served = 0, missing = 0;

	// the two names the same without case (ASCII: every shader name is letters, digits, "_" and "." (one, or two in a GLSL name: "vertex.vsh.glsl"))
	bool SameName(char const *a, char const *b)
	{
		for (;; a++, b++)
		{
			char x = *a, y = *b;

			x = (x >= 'A' && x <= 'Z') ? (char)(x - 'A' + 'a') : x;
			y = (y >= 'A' && y <= 'Z') ? (char)(y - 'A' + 'a') : y;

			if (x != y)
			{
				return false;
			}

			if (x == '\0')
			{
				return true;
			}
		}
	}
}

namespace host
{
	bool ShaderText_Find(char const *name, char const **text, size_t *length)
	{
		if (!name || !text || !length)
		{
			missing++;
			return false;
		}

		// Direct3D's HLSL on Windows; on Linux the OpenGL renderer's GLSL, the only shaders it asks for
#ifdef _WIN32
		ShaderTextEntry const *const table = kShaderTexts;
		size_t const count = kShaderTextCount;
#else
		ShaderTextEntry const *const table = kShaderTextsGlsl;
		size_t const count = kShaderTextGlslCount;
#endif

		for (size_t i = 0; i < count; i++)
		{
			if (SameName(table[i].name, name))
			{
				*text = table[i].text;
				*length = table[i].length;
				served++;
				return true;
			}
		}

		missing++;
		return false;
	}

	size_t ShaderText_Served()
	{
		return served;
	}

	size_t ShaderText_Missing()
	{
		return missing;
	}
}
