# inteng_view: THE EDITOR'S LEVEL VIEW ON LINUX, 64-bit, drawn by the game's OpenGL renderer. Written 2026-12-19 by Vasquez for AVP_OpenInteng (piece B of the beta.0 plan: the editor's drawing behind the
# render seam, then OpenGL). AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
#
# WHAT IT IS. A small program, not the editor: the editor's own level_view.cpp (the module that loads a level into the game's view and draws it from a camera) and what it stands on, linked with the game's
# portable files, its X11 window and its OpenGL renderer. It opens a level, draws it in a window (or hidden), and can save a frame as a PNG through the editor_render.h seam. It is the first thing of the editor
# that runs on Linux, and the proof that the seam's OpenGL side draws the editor's view.
#
# THE GAME'S OWN CMAKE (avpx/CMakeLists.txt) makes the objects, with its own settings; this file adds the editor's files to them. The game's own main() is in its portable files (main_posix.cpp, which
# comes first on the link line), so the link wraps main: the C runtime's call of main goes to __wrap_main, this program's.
#
#   cmake -S tools/inteng-view -B ~/inteng-view-build -G Ninja && ninja -C ~/inteng-view-build inteng_view
#   tools/inteng-view/run.sh ~/inteng-view-build Genshd1 [frames] [picture.png]

cmake_minimum_required(VERSION 3.20)

# On its own this file is the project; inside the editor's top-level CMakeLists.txt (which has the game's targets already) it is one more program
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
	project(IntengView LANGUAGES C CXX)
endif()

if(NOT CMAKE_SYSTEM_NAME STREQUAL "Linux")
	message(FATAL_ERROR "This file builds the editor's viewer on Linux only.")
endif()

# 64-bit x86: the editor is 64-bit on Linux from the first line (the plan's piece E)
set(AVP_64BIT ON CACHE BOOL "" FORCE)

get_filename_component(EDITOR_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../.." ABSOLUTE)
set(GAME_ROOT "${EDITOR_ROOT}/avpx")

# Only the targets the viewer links are built (the game's own programs are left out); not again when a parent file has taken the game in already
if(NOT TARGET avp_portable)
	add_subdirectory("${GAME_ROOT}" game EXCLUDE_FROM_ALL)
endif()

# The game's include folders (the list of avpx/CMakeLists.txt's avp_apply_game_settings: the same ones, in the same order), then the editor's own
set(GAME_INCLUDES "")
foreach(folder
		avpx/engine/core avpx/engine/files avpx/engine/film avpx/engine/maths avpx/engine/memory avpx/engine/network avpx/engine/sound avpx/engine/text avpx/engine/world
		avpx/game/alien-paths avpx/game/creatures avpx/game/effects avpx/game/hud avpx/game/level-objects avpx/game/levels avpx/game/main avpx/game/menus avpx/game/player
		avpx/game/weapons avpx/game/weather-water avpx/platform/linux avpx/platform/shared avpx/renderer/opengl avpx/renderer/shared avpx/testing/hudson avpx/testing/support
		dependencies/libbinkdec/include dependencies/libsmackerdec/include dependencies/khronos-opengl/include avpx/platform/linux/include)
	list(APPEND GAME_INCLUDES "${GAME_ROOT}/${folder}")
endforeach()

set(AVP_THIRD_PARTY_INCLUDE "" CACHE PATH "Folder with the third-party headers (AL/, enet/, fmt/ ...)")

# The editor's files the viewer needs (from openinteng/: the view and what it calls; the list grows as the link asks)
set(VIEW_SOURCES
	main_view.cpp
	${EDITOR_ROOT}/openinteng/modes/shared/level_view.cpp
	${EDITOR_ROOT}/openinteng/renderer/opengl/editor_render_gl.cpp
	${EDITOR_ROOT}/openinteng/renderer/opengl/view_surface_gl.cpp
	${EDITOR_ROOT}/openinteng/renderer/opengl/screen_picture_gl.cpp
	${EDITOR_ROOT}/openinteng/renderer/shared/screen_measure.cpp
	${EDITOR_ROOT}/openinteng/renderer/d3d9/panel_pass.cpp
	${EDITOR_ROOT}/openinteng/engine/core/panel_paint.cpp
	${EDITOR_ROOT}/openinteng/engine/core/menu_font.cpp
	text_scale_one.cpp
	${EDITOR_ROOT}/openinteng/renderer/d3d9/draw_chain_stand_in.cpp
	${EDITOR_ROOT}/openinteng/renderer/shared/shape_thumb.cpp
	${EDITOR_ROOT}/openinteng/renderer/shared/shape_thumb_matrices.cpp
	${EDITOR_ROOT}/openinteng/renderer/opengl/shape_thumb_render_gl.cpp
	${EDITOR_ROOT}/openinteng/renderer/opengl/editor_gl.cpp
	${EDITOR_ROOT}/openinteng/renderer/shared/autolink_render_common.cpp
	${EDITOR_ROOT}/openinteng/renderer/opengl/autolink_render_gl.cpp
	${EDITOR_ROOT}/openinteng/modes/shape-chooser/shape_picker_pictures.cpp
	${EDITOR_ROOT}/openinteng/engine/model/shape_model.cpp
	${EDITOR_ROOT}/openinteng/engine/model/uv_model.cpp
	${EDITOR_ROOT}/openinteng/engine/core/three_view.cpp
	${EDITOR_ROOT}/openinteng/engine/core/camera_start.cpp
	${EDITOR_ROOT}/openinteng/modes/hierarchy/hierarchy_view.cpp
)

add_executable(inteng_view ${VIEW_SOURCES})
# include/ first: its d3_func.h stands in for Direct3D 9's, so the editor's files that say #include "d3_func.h" need no change
target_include_directories(inteng_view BEFORE PRIVATE ${CMAKE_CURRENT_LIST_DIR}/include)
target_include_directories(inteng_view PRIVATE ${GAME_INCLUDES} "$<TARGET_PROPERTY:avp_openal,INTERFACE_INCLUDE_DIRECTORIES>"
	${EDITOR_ROOT}/openinteng/engine/core ${EDITOR_ROOT}/openinteng/engine/edge ${EDITOR_ROOT}/openinteng/engine/files ${EDITOR_ROOT}/openinteng/engine/harness ${EDITOR_ROOT}/openinteng/engine/level ${EDITOR_ROOT}/openinteng/modes/acoustic ${EDITOR_ROOT}/openinteng/modes/adjacent-modules ${EDITOR_ROOT}/openinteng/modes/construction ${EDITOR_ROOT}/openinteng/modes/hierarchy ${EDITOR_ROOT}/openinteng/modes/light-sourcing ${EDITOR_ROOT}/openinteng/modes/module-linking ${EDITOR_ROOT}/openinteng/modes/object-placement ${EDITOR_ROOT}/openinteng/modes/path ${EDITOR_ROOT}/openinteng/modes/point-editing ${EDITOR_ROOT}/openinteng/modes/shape-chooser ${EDITOR_ROOT}/openinteng/modes/shape-mode ${EDITOR_ROOT}/openinteng/modes/shared ${EDITOR_ROOT}/openinteng/modes/shared/fields ${EDITOR_ROOT}/openinteng/modes/sky-map ${EDITOR_ROOT}/openinteng/modes/strategy-data ${EDITOR_ROOT}/openinteng/modes/texture-map ${EDITOR_ROOT}/openinteng/modes/track-editing ${EDITOR_ROOT}/openinteng/modes/video ${EDITOR_ROOT}/openinteng/modes/waypoint ${EDITOR_ROOT}/openinteng/platform/linux ${EDITOR_ROOT}/openinteng/platform/shared ${EDITOR_ROOT}/openinteng/platform/windows ${EDITOR_ROOT}/openinteng/renderer/d3d9 ${EDITOR_ROOT}/openinteng/renderer/opengl ${EDITOR_ROOT}/openinteng/renderer/shared ${EDITOR_ROOT}/openinteng/modes/shared/widgets ${EDITOR_ROOT}/openinteng/engine/model)
if(AVP_THIRD_PARTY_INCLUDE)
	target_include_directories(inteng_view PRIVATE "${AVP_THIRD_PARTY_INCLUDE}")
endif()
# The game's own settings (avpx/CMakeLists.txt): -m64, SSE floating point, an unsigned plain char, no fused multiply-add, optimised, and what MSVC assumes
target_compile_definitions(inteng_view PRIVATE NDEBUG USE_OPENAL USE_NULL_RENDERER _FILE_OFFSET_BITS=64 _TIME_BITS=64)
target_compile_options(inteng_view PRIVATE -m64 -msse2 -mfpmath=sse -funsigned-char -ffp-contract=off -O2 -fno-strict-aliasing -fwrapv -w -include "${CMAKE_CURRENT_SOURCE_DIR}/compat.h")
set_target_properties(inteng_view PROPERTIES CXX_STANDARD 17 CXX_STANDARD_REQUIRED ON CXX_EXTENSIONS ON LINKER_LANGUAGE CXX)
target_link_libraries(inteng_view PRIVATE avp_portable avp_window_x11 avp_renderer_start avp_renderer_gl binkdec smackerdec avp_openal X11 GL pthread dl m)
target_link_options(inteng_view PRIVATE -m64 -Wl,--wrap=main)
