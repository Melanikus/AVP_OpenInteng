// shape_pane_gpu_gl.cpp: shape_pane_gpu.h on OpenGL (Linux). Written 2026-12-19 by Vasquez for AVP_OpenInteng (the beta.0 plan, piece B: the editor's drawing behind the render
// seam). AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// THE LIVE PANES ARE NOT ON OPENGL YET, AND SAY SO. On Windows the live, turning panes are drawn by Direct3D 9 into a picture of their own that the panels' pass lays over the
// level (shape_pane_gpu_d3d.cpp, shape_pane_store_d3d.cpp). Here every upload is refused in words, which is the way shape_pane_gpu.h was first written (its stand-in): the
// picker keeps its still pictures, which OpenGL does draw (shape_thumb_render_gl.cpp), and nothing is drawn live. The state line says so (pickerpanedraw ... live 0 ... why).
// Nothing is kept on the card, so there is nothing to forget.

#include "shape_pane_gpu.h"

#include "state_line.h"

#include <string>

namespace
{
	std::string const kWhy = "the live panes are not on OpenGL yet: the picker keeps its still pictures";
}

namespace host
{
	int ShapePaneGpu_Upload(ShapePaneModel const &, std::string *why)
	{
		if (why)
		{
			*why = kWhy;
		}

		return -1;
	}

	void ShapePaneGpu_Draw(int, int32_t const[4], float)
	{
	}

	void ShapePaneGpu_FrameEnd()
	{
	}

	void ShapePaneGpu_Composite()
	{
	}

	void ShapePaneGpu_Forget(int)
	{
	}

	void ShapePaneGpu_ForgetAll()
	{
	}

	void ShapePaneGpu_StateFields()
	{
		// the same fields as Direct3D's side, with nothing drawn: the card's clock is not asked, so its time is unknown
		StateLine_Add("pickerpanetime", "cpu 0 gpu unknown most 0");
		StateLine_Add("pickerpanedraw", "live 0 drawn 0 frame 0 atlas -1 valid 0 why " + kWhy);
	}

	void ShapePaneGpu_RefuseQueries()
	{
	}
}
