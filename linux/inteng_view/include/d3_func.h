// d3_func.h (Linux stand-in): the editor's files say #include "d3_func.h" for the renderer's record (d3d: the field of view, the sizes). On Windows that file is
// Direct3D 9's own, which names d3d as its D3DInfo. Here, with no Direct3D 9, the record every renderer shares (render_common.h) is all there is. This folder
// comes first on the include path, so the editor's files need no change. Written 2026-12-19 by Vasquez for AVP_OpenInteng.
#pragma once

#include "render_common.h"
