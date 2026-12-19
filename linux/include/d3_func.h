// d3_func.h for the Linux editor (written 2026-12-19 for the Open Inteng Linux proof of concept): the game's own d3_func.h is Direct3D 9's header and holds nothing on Linux. What the editor's files
// take from it that does exist here is the renderer's own record (d3d: render_common.h), its handle names and its maths; a file that asks for Direct3D itself (the device, a surface) does not
// compile, and its Direct3D lines go behind the renderer's seam (the picture and screen functions of the beta.0 plan, piece B).
#ifndef EDITOR_LINUX_D3_FUNC_H
#define EDITOR_LINUX_D3_FUNC_H

#include <stdint.h>
#include <string>
#include <vector>

#include "render_math.h"
#include "d3d9_handles.h"
#include "render_common.h"
#include "renderer.h"

#endif
