// editor_sky_map_gl.cpp: the editor's sky map hooks of the game's renderer (renderer.h: R_SetEditorBalls, R_SetEditorBallWrap, R_SetEditorStarGlobe, R_EditorSkyMapDrawable), for
// the OpenGL renderer, which does not draw the sky map yet. Written 2026-12-19 by Vasquez for AVP_OpenInteng (the beta.0 plan, piece B: the editor's drawing behind the render seam).
// AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// THE SKY MAP IS NOT DRAWN ON OPENGL YET, AND SAYS SO. On Windows the four hooks are Direct3D 9's own (avpx renderer/direct3d9/editor_sky_map.cpp) and the editor's sky map
// mode draws its balls and its star globe through them. The game itself never calls them. Here nothing is kept and nothing is drawn: the balls and the globe are let go of in
// words (the setters do nothing), a ball's picture is refused, and R_EditorSkyMapDrawable says false, which SkyMapBalls_Frame (sky_map_balls.cpp) asks at every frame: it then
// draws no balls and says so to its caller. (The balls' own shaders for OpenGL are a later step of piece B of the beta.0 plan.)

#include "3dc.h"
#include "renderer.h"

void R_SetEditorBalls(const EditorBall *, int)
{
}

bool R_SetEditorBallWrap(int, const unsigned char *, size_t)
{
	return false;
}

void R_SetEditorStarGlobe(bool, unsigned int)
{
}

bool R_EditorSkyMapDrawable(void)
{
	return false;
}
