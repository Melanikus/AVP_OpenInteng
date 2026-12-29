# The Linux build of Open Inteng, the editor (written 2026-12-19 for the AvP port; a proof of concept: piece F of the Open Inteng beta.0 plan).
# Windows keeps Visual Studio's build (projects/windows/AVP_OpenInteng.vcxproj); this file never builds the Windows editor.
#
# WHAT IT BUILDS. The editor's own code (openinteng/) and the game's code it takes (avpx/avpx/), for 64-bit Linux, with gcc. The game's own CMake file (avpx/CMakeLists.txt) is taken in whole as a
# sub-project, for what it already builds: OpenAL Soft and the two film decoders. Its lists of compile units (avpx/cmake/avp_sources.cmake) say which game files compile on Linux, and
# its X11 window and OpenGL renderer are the Linux parts of the game this editor stands on. The editor's own list comes from the Windows project (projects/linux/make-sources.js writes it).
#
# HOW TO RUN IT (Ubuntu 24.04 in WSL, gcc 13, cmake, ninja, libx11-dev, libgl-dev, libasound2-dev):
#   cmake -S . -B ~/oi-build -G Ninja -DAVP_THIRD_PARTY_INCLUDE=<folder with AL/, enet/, fmt/ headers>
#   ninja -C ~/oi-build -k 0 oi_own oi_game 2> ~/oi-build/errors.txt    # -k 0: go on after an error, so the whole list of them is there
#   ninja -C ~/oi-build open_inteng                                       # the program
# (the third-party headers are the libraries' own, as the game's build asks for them; OpenAL Soft is built from the pinned source by the game's cmake/openal_soft.cmake.)
#
# THE SETTINGS are the game's (avpx/CMakeLists.txt says, for each, which line of the Windows project it matches), in 64 bits: the Linux editor is a 64-bit program, as the only kind that
# reaches a graphics card from WSL. What the editor changes is named below: it defines OPEN_INTENG_LINUX, and forces openinteng/platform/linux/include/editor_compat.h into every file.

cmake_minimum_required(VERSION 3.20)

project(OpenInteng LANGUAGES C CXX)

if(NOT CMAKE_SYSTEM_NAME STREQUAL "Linux")
	message(FATAL_ERROR "This file builds the editor on Linux only. Windows is built with projects/windows/AVP_OpenInteng.vcxproj.")
endif()

# 64 bits unless -DOI_32BIT=ON (the editor for 32-bit x86, as the Windows editor is built: a build folder of its own), before the game's file is read: its option, set here, makes every game part in this build the same word size too
option(OI_32BIT "Build the editor for 32-bit x86, the word size of the Windows editor (needs gcc multilib and the 32-bit X11 and OpenGL libraries)" OFF)
if(OI_32BIT)
	set(AVP_64BIT OFF CACHE BOOL "The editor is built 32-bit (OI_32BIT)" FORCE)
	set(OI_WORD_FLAG -m32)
else()
	set(AVP_64BIT ON CACHE BOOL "The Linux editor is 64-bit" FORCE)
	set(OI_WORD_FLAG -m64)
endif()
set(AVP_THIRD_PARTY_INCLUDE "" CACHE PATH "Folder with the third-party headers (AL/, enet/, fmt/ ...), until the libraries are built here")

# THE TESTS UNDER THE SANITIZERS (-DOI_SANITIZE=ON; added 2026-12-21, for the CI job "Unit tests on Linux under ASan and UBSan"): everything this file and the game's compile is
# built with the address sanitizer (a read or write outside what the code was given) and the undefined-behaviour sanitizer (a null or misaligned pointer, a shift too far, a
# value out of a bool's or an enum's range, ...), and the first report stops the program (-fno-sanitize-recover=all), so ctest counts it as failed. -g gives the report its
# file and line. A build folder of its own: never the one the package comes from (the shipped program is built without them).
# NAMED: -fwrapv (oi_apply_settings, the game's reason) makes signed overflow defined, so UBSan does not report it here.
option(OI_SANITIZE "Build with -fsanitize=address,undefined, for the tests (never for the package)" OFF)
if(OI_SANITIZE)
	add_compile_options(-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer -g)
	add_link_options(-fsanitize=address,undefined)
endif()

add_subdirectory(avpx EXCLUDE_FROM_ALL)   # OpenAL Soft (avp_openal), binkdec and smackerdec; its objects and programs are built only when asked for

include(avpx/cmake/avp_sources.cmake)
include(projects/linux/oi_sources.cmake)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS ON)

# The files of the game the Linux editor stands on (the game's own lists): the Linux body of each platform interface, the renderer's start-up and the OpenGL renderer, and of the game's window the X11 window
# and PlatformGL (platform_window_x11.cpp) with the input that reads nothing (platform_input_headless.cpp): the editor reads its own messages (openinteng/platform/linux/editor_window_x11.cpp). NOT taken: the game's own
# main (main_posix.cpp: the editor has its own), its window pump (platform_window_x11_game.cpp, which defines the names openinteng/platform/linux/editor_game_window_x11.cpp defines), its X11 input, and platform_window_posix.cpp
# (its PlatformGL_ names are platform_window_x11.cpp's).
set(OI_GAME_LINUX_PARTS ${AVP_SOURCES_POSIX} ${AVP_SOURCES_RENDERER_START} ${AVP_SOURCES_RENDERER_GL} avpx/platform/linux/platform_window_x11.cpp avpx/platform/linux/platform_input_headless.cpp)
list(REMOVE_ITEM OI_GAME_LINUX_PARTS avpx/platform/linux/main_posix.cpp)

function(oi_prefix var prefix)
	set(listed ${${var}})
	list(TRANSFORM listed PREPEND "${prefix}")
	set(${var} ${listed} PARENT_SCOPE)
endfunction()

# The editor's own PNG and BMP decoders (image_decode.cpp): no operating system's call in them, so the Windows project, which decodes with Windows' own imaging, does not list them; the Linux
# picture import (stand-ins/image_import.cpp) stands on them. The video import's plain sums (video_import_plain.cpp) are in the Windows project's videomake_static library, and the Linux editor compiles them too
set(OI_OWN_EXTRA openinteng/modes/texture-map/image_decode.cpp openinteng/modes/texture-map/image_decode_jpeg.cpp openinteng/modes/video/video_import_plain.cpp)
set(OI_OWN ${OI_SOURCES_OWN} ${OI_OWN_EXTRA})
# Game files the editor's Windows project does not name, that the game's Linux parts call (hudson_film_raw_posix.cpp asks hudson_video.cpp for its queue and its size rules)
set(OI_GAME_EXTRA avpx/avpx/testing/hudson/hudson_video.cpp)
set(OI_GAME ${OI_SOURCES_GAME} ${OI_GAME_EXTRA})
set(OI_GAME_LINUX ${OI_GAME_LINUX_PARTS})
oi_prefix(OI_OWN "${CMAKE_CURRENT_SOURCE_DIR}/")
oi_prefix(OI_GAME "${CMAKE_CURRENT_SOURCE_DIR}/")
oi_prefix(OI_GAME_LINUX "${CMAKE_CURRENT_SOURCE_DIR}/avpx/")

# A list that names a file that isn't there is wrong, and saying so here is plainer than the compiler's words for it
foreach(file IN LISTS OI_OWN OI_GAME OI_GAME_LINUX)
	if(NOT EXISTS "${file}")
		message(FATAL_ERROR "A list names ${file}, which isn't there (projects/linux/make-sources.js writes projects/linux/oi_sources.cmake)")
	endif()
endforeach()

# Files of openinteng/platform/linux/stand-ins/: what takes the place of the editor's Windows-only features (projects/linux/windows_only.txt) and of the Windows calls with no Linux side yet
file(GLOB OI_STAND_INS CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/openinteng/platform/linux/stand-ins/*.cpp")

add_library(oi_own OBJECT ${OI_OWN} ${OI_STAND_INS})

# The crash record (stand-ins/crash_report_linux.h) names the build's commit: read here, when CMake is configured, so a record can be matched with the unstripped copy of the same build.
# Nothing is claimed when git is not there: the record then says "unknown".
set(OI_BUILD_COMMIT "" CACHE STRING "the commit the crash record names (empty: read from git here; a source copy with no .git folder gives it with -DOI_BUILD_COMMIT=<hash>)")
if(OI_BUILD_COMMIT STREQUAL "")
	execute_process(COMMAND git -C ${CMAKE_CURRENT_SOURCE_DIR} rev-parse --short=12 HEAD OUTPUT_VARIABLE OI_BUILD_COMMIT_TEXT OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET RESULT_VARIABLE OI_BUILD_COMMIT_RESULT)
else()
	set(OI_BUILD_COMMIT_TEXT "${OI_BUILD_COMMIT}")
	set(OI_BUILD_COMMIT_RESULT 0)
endif()
if(OI_BUILD_COMMIT_RESULT EQUAL 0 AND OI_BUILD_COMMIT_TEXT MATCHES "^[0-9a-f]+$")
	target_compile_definitions(oi_own PRIVATE OI_BUILD_COMMIT="${OI_BUILD_COMMIT_TEXT}")
endif()

# TEST BUILDS ONLY: -DOI_CRASH_TEST=ON adds the editor's -crashnow switch (it crashes itself three frames in, to show the crash record of a real run). A release build never sets it, so the switch is
# compiled out and the editor does not know the word.
option(OI_CRASH_TEST "a test build whose editor has the -crashnow switch" OFF)
if(OI_CRASH_TEST)
	target_compile_definitions(oi_own PRIVATE OI_CRASH_TEST)
endif()
add_library(oi_game OBJECT ${OI_GAME} ${OI_GAME_LINUX})

# OpenAL Soft's headers (AL/al.h): the game's sub-project unpacks the pinned source and says where (AVP_OPENAL_INCLUDE); the objects wait for that unpacking
get_directory_property(OI_OPENAL_INCLUDE DIRECTORY avpx DEFINITION AVP_OPENAL_INCLUDE)
add_dependencies(oi_own avp_openal)
add_dependencies(oi_game avp_openal)

# THE HARDENING IS OURS, NOT THE RUNNER'S (Tao 1; added 2026-12-20): a position-independent executable, the stack protector on every function, fortified library calls (-U first, so that no
# default of the distribution's gcc, which defines its own, decides), a stack that is not executable, full RELRO with immediate binding. They are the family of FFmpeg's own hardened toolchain
# (--toolchain=hardened: -D_FORTIFY_SOURCE=2 -fstack-protector-all -Wl,-z,relro -Wl,-z,now) so that the Linux package has one policy. Ubuntu's gcc defaults happen to give most of them already;
# written here they hold on any compiler and any runner, and tools/check-elf-hardening.sh (run in the Linux build job and the release) reads the BUILT PROGRAM for every one of them and fails the job
# when one is missing.
# FORTIFY AT 3, NOT 2 (2026-12-21): Ubuntu 24.04's gcc-13, the pinned compiler, already fortifies at 3 by itself at -O2, so the 2 set here from 2026-12-20 LOWERED it: a copy into
# a buffer whose size is known only at run time is checked (__memcpy_chk) at 3 and left a plain memcpy at 2. ctest's fortify_level_test (below) fails at 2, since check-elf-hardening.sh
# can't see the level in a built program. glibc treats 3 as 2 on a gcc older than 12 (features.h), so an older compiler still builds the editor.
set(OI_HARDENING_COMPILE -fPIE -fstack-protector-all -U_FORTIFY_SOURCE -D_FORTIFY_SOURCE=3)
set(OI_HARDENING_LINK -pie -Wl,-z,relro,-z,now -Wl,-z,noexecstack)

function(oi_apply_settings target)
	set(game "${CMAKE_CURRENT_SOURCE_DIR}/avpx/avpx")
	# openinteng/platform/linux/include FIRST (its d3_func.h takes the place of the game's Direct3D one); then the game's folders, as the game's own CMake has them (avpx/CMakeLists.txt avp_apply_game_settings); the editor's folders; the game's Linux stand-in headers (windows.h) LAST
	target_include_directories(${target} PRIVATE
		${CMAKE_CURRENT_SOURCE_DIR}/openinteng/platform/linux/include
		${game}/engine/core ${game}/engine/files ${game}/engine/film ${game}/engine/maths ${game}/engine/memory ${game}/engine/network ${game}/engine/sound ${game}/engine/text ${game}/engine/world
		${game}/game/alien-paths ${game}/game/creatures ${game}/game/effects ${game}/game/hud ${game}/game/level-objects ${game}/game/levels ${game}/game/main ${game}/game/menus
		${game}/game/player ${game}/game/weapons ${game}/game/weather-water
		${game}/platform/linux ${game}/platform/shared ${game}/renderer/opengl ${game}/renderer/shared ${game}/testing/hudson ${game}/testing/support
		${CMAKE_CURRENT_SOURCE_DIR}/avpx/dependencies/libbinkdec/include ${CMAKE_CURRENT_SOURCE_DIR}/avpx/dependencies/libsmackerdec/include
		${CMAKE_CURRENT_SOURCE_DIR}/avpx/dependencies/khronos-opengl/include
		${CMAKE_CURRENT_SOURCE_DIR}/openinteng/engine/core ${CMAKE_CURRENT_SOURCE_DIR}/openinteng/engine/edge ${CMAKE_CURRENT_SOURCE_DIR}/openinteng/engine/files ${CMAKE_CURRENT_SOURCE_DIR}/openinteng/engine/harness ${CMAKE_CURRENT_SOURCE_DIR}/openinteng/engine/level ${CMAKE_CURRENT_SOURCE_DIR}/openinteng/modes/acoustic ${CMAKE_CURRENT_SOURCE_DIR}/openinteng/modes/adjacent-modules ${CMAKE_CURRENT_SOURCE_DIR}/openinteng/modes/construction ${CMAKE_CURRENT_SOURCE_DIR}/openinteng/modes/hierarchy ${CMAKE_CURRENT_SOURCE_DIR}/openinteng/modes/light-sourcing ${CMAKE_CURRENT_SOURCE_DIR}/openinteng/modes/module-linking ${CMAKE_CURRENT_SOURCE_DIR}/openinteng/modes/object-placement ${CMAKE_CURRENT_SOURCE_DIR}/openinteng/modes/path ${CMAKE_CURRENT_SOURCE_DIR}/openinteng/modes/point-editing ${CMAKE_CURRENT_SOURCE_DIR}/openinteng/modes/shape-chooser ${CMAKE_CURRENT_SOURCE_DIR}/openinteng/modes/shape-mode ${CMAKE_CURRENT_SOURCE_DIR}/openinteng/modes/shared ${CMAKE_CURRENT_SOURCE_DIR}/openinteng/modes/shared/fields ${CMAKE_CURRENT_SOURCE_DIR}/openinteng/modes/sky-map ${CMAKE_CURRENT_SOURCE_DIR}/openinteng/modes/strategy-data ${CMAKE_CURRENT_SOURCE_DIR}/openinteng/modes/texture-map ${CMAKE_CURRENT_SOURCE_DIR}/openinteng/modes/track-editing ${CMAKE_CURRENT_SOURCE_DIR}/openinteng/modes/video ${CMAKE_CURRENT_SOURCE_DIR}/openinteng/modes/waypoint ${CMAKE_CURRENT_SOURCE_DIR}/openinteng/platform/linux ${CMAKE_CURRENT_SOURCE_DIR}/openinteng/platform/shared ${CMAKE_CURRENT_SOURCE_DIR}/openinteng/platform/windows ${CMAKE_CURRENT_SOURCE_DIR}/openinteng/renderer/d3d9 ${CMAKE_CURRENT_SOURCE_DIR}/openinteng/renderer/opengl ${CMAKE_CURRENT_SOURCE_DIR}/openinteng/renderer/shared ${CMAKE_CURRENT_SOURCE_DIR}/openinteng/engine/model ${CMAKE_CURRENT_SOURCE_DIR}/openinteng/engine/common ${CMAKE_CURRENT_SOURCE_DIR}/openinteng/modes/shared/widgets
		${game}/platform/linux/include
	)
	if(OI_OPENAL_INCLUDE)
		target_include_directories(${target} PRIVATE "${OI_OPENAL_INCLUDE}")   # before any other folder's AL/, as the game's own CMake has it
	endif()
	if(AVP_THIRD_PARTY_INCLUDE)
		target_include_directories(${target} PRIVATE "${AVP_THIRD_PARTY_INCLUDE}")
	endif()
	# NDEBUG and USE_OPENAL as the game's Linux build; USE_D3D9 and _WINDOWS left out (no Direct3D here, not a Windows program); USE_NULL_RENDERER is the game's too (renderer.h's handle names)
	target_compile_definitions(${target} PRIVATE NDEBUG USE_OPENAL USE_NULL_RENDERER OPEN_INTENG_LINUX _FILE_OFFSET_BITS=64 _TIME_BITS=64)
	# -funsigned-char (AvP.vcxproj /J), SSE sums without fused multiply-add, and gcc kept to MSVC's meaning of aliasing and overflow: the game's reasons, avpx/CMakeLists.txt
	target_compile_options(${target} PRIVATE ${OI_WORD_FLAG} -msse2 -mfpmath=sse -funsigned-char -ffp-contract=off -O2 -fno-strict-aliasing -fwrapv -w
		-include ${CMAKE_CURRENT_SOURCE_DIR}/openinteng/platform/linux/include/editor_compat.h
		${OI_HARDENING_COMPILE})
endfunction()

foreach(library oi_own oi_game)
	oi_apply_settings(${library})
endforeach()
# Added by the folder move (2026-12-20). Before it, these files found avpx_data.h, game_folder.h BESIDE them (all in one folder), ahead of
# every folder of the list; the game's folders of the list hold headers of the same names, and the files are in other folders now.
# -iquote puts the folders that hold them now first for these files' #include "..." lines only (gcc looks there after the asking
# file's own folder and before every -I folder), so each line finds the file it found before.
set_source_files_properties(
	${CMAKE_CURRENT_SOURCE_DIR}/openinteng/modes/shape-mode/shape_search.cpp
	PROPERTIES COMPILE_OPTIONS "-iquote;${CMAKE_CURRENT_SOURCE_DIR}/openinteng/engine/files")
set_source_files_properties(
	${CMAKE_CURRENT_SOURCE_DIR}/openinteng/engine/core/editor_main.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/openinteng/engine/core/editor_questions.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/openinteng/engine/core/editor_commands.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/openinteng/engine/harness/editor_keys_runner.cpp
	PROPERTIES COMPILE_OPTIONS "-iquote;${CMAKE_CURRENT_SOURCE_DIR}/openinteng/engine/files;-iquote;${CMAKE_CURRENT_SOURCE_DIR}/openinteng/engine/level")
set_source_files_properties(
	${CMAKE_CURRENT_SOURCE_DIR}/openinteng/engine/core/editor_screen_keys.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/openinteng/modes/object-placement/avpx_flood.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/openinteng/modes/object-placement/avpx_flood_level.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/openinteng/modes/object-placement/avpx_rain.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/openinteng/modes/object-placement/avpx_rain_level.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/openinteng/modes/object-placement/avpx_water.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/openinteng/modes/object-placement/avpx_water_level.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/openinteng/modes/object-placement/avpx_water_taps.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/openinteng/modes/object-placement/avpx_water_taps_level.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/openinteng/modes/object-placement/avpx_waterfall.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/openinteng/modes/object-placement/avpx_waterfall_level.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/openinteng/modes/object-placement/water_look.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/openinteng/modes/sky-map/avpx_sun.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/openinteng/modes/sky-map/avpx_sun_level.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/openinteng/modes/sky-map/avpx_weather.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/openinteng/modes/sky-map/avpx_weather_level.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/openinteng/modes/sky-map/ground_proof_view.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/openinteng/modes/sky-map/sky_map_balls.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/openinteng/modes/sky-map/sky_map_handles.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/openinteng/modes/sky-map/sky_ships_view.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/openinteng/modes/sky-map/star_edit.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/openinteng/modes/sky-map/star_home.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/openinteng/modes/sky-map/star_orbit_sums.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/openinteng/modes/sky-map/star_proof_view.cpp
	PROPERTIES COMPILE_OPTIONS "-iquote;${CMAKE_CURRENT_SOURCE_DIR}/openinteng/engine/level")
target_include_directories(oi_own PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/avpx/avpx/renderer/opengl)

# The Smacker film encoder (Video mode), as the Windows editor holds it: built here from the game's dependency source as a static library, and declared by SMK_ENCODER_BUILT_IN (openinteng/modes/video/smk_encoder.h)
add_library(smackerenc STATIC ${CMAKE_CURRENT_SOURCE_DIR}/avpx/dependencies/libsmackerenc/src/BitWriter.cpp ${CMAKE_CURRENT_SOURCE_DIR}/avpx/dependencies/libsmackerenc/src/HuffmanTree.cpp ${CMAKE_CURRENT_SOURCE_DIR}/avpx/dependencies/libsmackerenc/src/SmackerEncoder.cpp)
target_include_directories(smackerenc PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/avpx/dependencies/libsmackerenc/include)
target_compile_options(smackerenc PRIVATE ${OI_WORD_FLAG} -msse2 -mfpmath=sse -ffp-contract=off -O2 -w ${OI_HARDENING_COMPILE})   # the hardening too (added 2026-12-21): it is linked into the program
target_include_directories(smackerenc PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/avpx/avpx/platform/linux/include)   # the encoder's own files are Windows calls (CreateFileW ...): the game's Linux stand-in windows.h answers them
target_compile_definitions(smackerenc PRIVATE _FILE_OFFSET_BITS=64)
target_compile_options(smackerenc PRIVATE -include ${CMAKE_CURRENT_SOURCE_DIR}/openinteng/platform/linux/include/editor_compat.h)
target_include_directories(smackerenc PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/openinteng/platform/linux/include ${CMAKE_CURRENT_SOURCE_DIR}/avpx/avpx/platform/shared)
target_include_directories(oi_own PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/avpx/dependencies/libsmackerenc/include)
target_compile_definitions(oi_own PRIVATE SMK_ENCODER_BUILT_IN)

# TEST BUILDS ONLY: -DOI_PNGFILM_STANDIN=ON makes the Linux video import read a PNG film (stand-ins/video_decode_pngfilm.cpp: one file of numbered PNG pictures and a sound, decoded with the editor's own PNG
# decoder) in place of a video decoder, so the whole import path is proved end to end with no third-party library. A release build leaves it OFF and has stand-ins/video_decode_none.cpp's refusal.
option(OI_PNGFILM_STANDIN "a test build whose video import reads PNG films" OFF)
if(OI_PNGFILM_STANDIN)
	target_compile_definitions(oi_own PRIVATE OI_PNGFILM_STANDIN)
endif()

# THE GAME'S OWN FILMS (added 2026-12-20): the Linux video import reads the films the game ships, .smk (Smacker) and .bik (Bink), through the game's libsmackerdec and libbinkdec (vendored source, built and
# scanned with the game; the program links them already), in stand-ins/video_decode_gamefilms.cpp, gamefilm_smk.cpp and gamefilm_bik.cpp. ON for a program, and left out of the PNG-film test build
# (which has a decoder of its own: exactly one decoder is built).
option(OI_GAMEFILMS_DECODER "the Linux video import reads the game's own .smk and .bik films" ON)
if(OI_GAMEFILMS_DECODER AND NOT OI_PNGFILM_STANDIN)
	target_compile_definitions(oi_own PRIVATE OI_GAMEFILMS_DECODER)
endif()

# THE VIDEO LIBRARY, oi_video_system.so (added 2026-12-21): the Linux editor ships NO FFmpeg. An MP4 (.mp4, .m4v, .mov) is read by this small library of our own code (stand-ins/oi_video_system_library.cpp,
# and the FFmpeg wrapper stand-ins/video_decode_ffmpeg.cpp behind it), linked against the FFmpeg of the user's own Linux: the four libraries of its signed packages (libavformat, libavcodec,
# libavutil, libswresample). The editor loads it with dlopen, beside its own file, the first time an MP4 is opened, with no setting to turn on (the loader: OI_VIDEO_SYSTEM_LOADER below; the seam:
# stand-ins/oi_video_system.h). The editor itself is built with no FFmpeg header or library at all. ON needs the four packages' -dev files (pkg-config finds them), of
# FFmpeg 6.1 or later (the oldest it is built and run against: Ubuntu 24.04's 6.1.1; it compiles against 9.1 too). Its one exported name is oi_video_system_table: -fvisibility=hidden, and the
# version script stand-ins/oi_video_system.map keeps every other name local, so the editor and the library can never take each other's names.
option(OI_VIDEO_SYSTEM_LIBRARY "build oi_video_system.so, the video library linked against the system's FFmpeg (needs its four -dev packages)" OFF)
if(OI_VIDEO_SYSTEM_LIBRARY)
	if(OI_32BIT)
		message(FATAL_ERROR "OI_VIDEO_SYSTEM_LIBRARY: the video library is built 64-bit only for now (a 32-bit one needs the system's 32-bit FFmpeg packages and their .pc files)")
	endif()
	if(OI_PNGFILM_STANDIN)
		message(FATAL_ERROR "OI_VIDEO_SYSTEM_LIBRARY is not built with the PNG-film test build")
	endif()
	find_package(PkgConfig REQUIRED)
	pkg_check_modules(OI_SYSTEM_FFMPEG REQUIRED IMPORTED_TARGET libavformat>=60.16 libavcodec>=60.31 libavutil>=58.29 libswresample>=4.12)
	message(STATUS "OI_VIDEO_SYSTEM_LIBRARY: the system's FFmpeg: libavformat ${OI_SYSTEM_FFMPEG_libavformat_VERSION}, libavcodec ${OI_SYSTEM_FFMPEG_libavcodec_VERSION}, libavutil ${OI_SYSTEM_FFMPEG_libavutil_VERSION}, libswresample ${OI_SYSTEM_FFMPEG_libswresample_VERSION}")
	set(OI_VIDEO_SYSTEM_MAP ${CMAKE_CURRENT_SOURCE_DIR}/openinteng/platform/linux/stand-ins/oi_video_system.map)
	add_library(oi_video_system MODULE
		${CMAKE_CURRENT_SOURCE_DIR}/openinteng/platform/linux/stand-ins/oi_video_system_library.cpp
		${CMAKE_CURRENT_SOURCE_DIR}/openinteng/platform/linux/stand-ins/video_decode_ffmpeg.cpp)
	# the file is oi_video_system.so (no "lib" in front: the name the loader asks for, OI_VIDEO_SYSTEM_LIBRARY_NAME), written beside the editor in the build folder
	set_target_properties(oi_video_system PROPERTIES PREFIX "" SUFFIX ".so" POSITION_INDEPENDENT_CODE ON CXX_VISIBILITY_PRESET hidden VISIBILITY_INLINES_HIDDEN ON
		LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR} LINK_DEPENDS ${OI_VIDEO_SYSTEM_MAP})
	target_compile_definitions(oi_video_system PRIVATE OI_VIDEO_SYSTEM_LIBRARY NDEBUG _FILE_OFFSET_BITS=64 _TIME_BITS=64)
	# only the folders its files read: the seam and the wrapper (stand-ins), video_decode.h (platform/linux), video_import.h (modes/video), and the names editor_compat.h gives the editor's
	# headers (the stand-in folders of the editor and the game: windows.h, guiddef.h, platform_text.h)
	target_include_directories(oi_video_system PRIVATE
		${CMAKE_CURRENT_SOURCE_DIR}/openinteng/platform/linux/include
		${CMAKE_CURRENT_SOURCE_DIR}/openinteng/platform/linux/stand-ins
		${CMAKE_CURRENT_SOURCE_DIR}/openinteng/platform/linux
		${CMAKE_CURRENT_SOURCE_DIR}/openinteng/modes/video
		${CMAKE_CURRENT_SOURCE_DIR}/avpx/avpx/platform/shared
		${CMAKE_CURRENT_SOURCE_DIR}/avpx/avpx/platform/linux/include)
	# the editor's word size and meaning of chars and overflow (oi_apply_settings), and the hardening of the program (OI_HARDENING_COMPILE, with -fPIC in place of -fPIE: this is a library).
	# Its warnings are ON, unlike the editor's files: it is built with none (-Wall -Wextra), and a new one shows in the build's log
	target_compile_options(oi_video_system PRIVATE ${OI_WORD_FLAG} -msse2 -mfpmath=sse -funsigned-char -ffp-contract=off -O2 -fno-strict-aliasing -fwrapv -Wall -Wextra
		-include ${CMAKE_CURRENT_SOURCE_DIR}/openinteng/platform/linux/include/editor_compat.h
		-fstack-protector-all -U_FORTIFY_SOURCE -D_FORTIFY_SOURCE=3)   # the same checks and the same fortify level as OI_HARDENING_COMPILE gives the program
	target_link_libraries(oi_video_system PRIVATE PkgConfig::OI_SYSTEM_FFMPEG)
	# every name it uses must be found when it is linked (--no-undefined), only the version script's one is exported, full RELRO with immediate binding, a stack that is not executable
	target_link_options(oi_video_system PRIVATE ${OI_WORD_FLAG} -Wl,--version-script=${OI_VIDEO_SYSTEM_MAP} -Wl,--no-undefined -Wl,-z,relro,-z,now -Wl,-z,noexecstack)
endif()

# THE VIDEO LIBRARY, LOADED (added 2026-12-21): the editor ships NO FFmpeg. With OI_VIDEO_SYSTEM_LOADER the Linux video import reads an MP4 through oi_video_system.so, a library of our own code linked against the
# FFmpeg of the user's own Linux, which the editor loads with dlopen the first time an MP4 is opened (there is no switch: when it cannot be loaded, Video mode says why). The seam is
# stand-ins/oi_video_system.h; the loader (video_system_loader.cpp) and the three ffmpeg:: names (video_decode_system.cpp) are built into the editor and need no FFmpeg header or library. Never
# built together with a second decoder of the same three names.
# ON for a program (the loader holds no FFmpeg, and an editor without it could never read an MP4), and left out of the PNG-film test build, as the game's films decoder is (changed 2026-12-21,
# when the static wrapper left: the jobs build the editor with its defaults).
option(OI_VIDEO_SYSTEM_LOADER "the Linux video import reads MP4 through the video library oi_video_system.so, loaded the first time an MP4 is opened" ON)
if(OI_VIDEO_SYSTEM_LOADER AND NOT OI_PNGFILM_STANDIN)
	if(NOT OI_GAMEFILMS_DECODER)
		message(FATAL_ERROR "OI_VIDEO_SYSTEM_LOADER goes with OI_GAMEFILMS_DECODER (the dispatcher chooses between the two)")
	endif()
	target_compile_definitions(oi_own PRIVATE OI_VIDEO_SYSTEM_LOADER)
endif()

# video_system_clip_run (only with OI_VIDEO_SYSTEM_LIBRARY): ONE REAL VIDEO FILE through Video mode's import (tests/linux/video_system_clip_run.cpp), with the video library loaded by the editor's own
# loader from beside the tool, as the editor loads it; run by hand on the file to look at, and by the jobs on the hostile files and the grain clip. It opens no window and is not in ctest (which has
# no video of its own to give it). It holds no FFmpeg: the library does.
if(OI_VIDEO_SYSTEM_LIBRARY)
	add_executable(video_system_clip_run
		${CMAKE_CURRENT_SOURCE_DIR}/tests/linux/video_system_clip_run.cpp
		${CMAKE_CURRENT_SOURCE_DIR}/openinteng/modes/video/video_drop.cpp
		${CMAKE_CURRENT_SOURCE_DIR}/openinteng/platform/linux/stand-ins/video_import_linux.cpp
		${CMAKE_CURRENT_SOURCE_DIR}/openinteng/platform/linux/stand-ins/video_decode_dispatch.cpp
		${CMAKE_CURRENT_SOURCE_DIR}/openinteng/platform/linux/stand-ins/video_decode_gamefilms.cpp
		${CMAKE_CURRENT_SOURCE_DIR}/openinteng/platform/linux/stand-ins/video_decode_system.cpp
		${CMAKE_CURRENT_SOURCE_DIR}/openinteng/platform/linux/stand-ins/video_system_loader.cpp
		${CMAKE_CURRENT_SOURCE_DIR}/openinteng/platform/linux/stand-ins/gamefilm_smk.cpp
		${CMAKE_CURRENT_SOURCE_DIR}/openinteng/platform/linux/stand-ins/gamefilm_bik.cpp
		${CMAKE_CURRENT_SOURCE_DIR}/openinteng/platform/linux/stand-ins/gamefilm_colours.cpp
		${CMAKE_CURRENT_SOURCE_DIR}/openinteng/platform/linux/stand-ins/read_plain_file.cpp
		${CMAKE_CURRENT_SOURCE_DIR}/openinteng/modes/video/video_import_plain.cpp
		${CMAKE_CURRENT_SOURCE_DIR}/openinteng/modes/texture-map/image_decode.cpp
		${CMAKE_CURRENT_SOURCE_DIR}/openinteng/modes/texture-map/image_decode_jpeg.cpp
		${CMAKE_CURRENT_SOURCE_DIR}/openinteng/platform/linux/stand-ins/windows_calls.cpp
		${CMAKE_CURRENT_SOURCE_DIR}/tests/linux/file_picker_none.cpp
		${CMAKE_CURRENT_SOURCE_DIR}/avpx/avpx/platform/linux/os_compat_posix.cpp)
	oi_apply_settings(video_system_clip_run)
	target_compile_definitions(video_system_clip_run PRIVATE OI_GAMEFILMS_DECODER OI_VIDEO_SYSTEM_LOADER OI_VIDEO_SYSTEM_TEST_PATH)
	target_include_directories(video_system_clip_run PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/openinteng/platform/linux/stand-ins)
	target_link_libraries(video_system_clip_run PRIVATE smackerdec binkdec pthread dl m)
	target_link_options(video_system_clip_run PRIVATE ${OI_WORD_FLAG} ${OI_HARDENING_LINK})
	add_dependencies(video_system_clip_run oi_video_system)   # the library it loads is built with it, beside it
endif()

# The program: everything above, with OpenAL Soft and the film decoders from the game's sub-project
add_executable(open_inteng)
target_link_libraries(open_inteng PRIVATE oi_own oi_game smackerenc binkdec smackerdec avp_openal X11 GL pthread dl m)
target_link_options(open_inteng PRIVATE ${OI_WORD_FLAG} ${OI_HARDENING_LINK})
set_target_properties(open_inteng PROPERTIES LINKER_LANGUAGE CXX)

# The tests of the Linux parts that open no window (added 2026-12-20): each is a program of its own, built with the editor, and
# "ctest --test-dir <build folder>" runs them all. Each tests/linux/<name>.cpp below tests some of the calls in
# openinteng/platform/linux/stand-ins/windows_calls.cpp, and is built with that file and the game's file layer it stands on:
#   stand_ins_ini_test: the settings (.ini) calls; stand_ins_copy_test: CopyFileA; stand_ins_handle_test: the three calls that ask
#   something of an open file (GetFileInformationByHandleEx, GetFinalPathNameByHandleW, SetFileInformationByHandle) leave its HANDLE open and whole;
#   put_in_place_linux_test: a new file put in an old one's place (put_in_place.h) over these stand-ins, every hostile way (links, folders, pipes, a full disk, a program killed at any moment);
#   save_folders_linux_test: the folders the editor writes in (SaveFolder_WhyNotUsable, CreateDirectoryA) and what is written in them (PlainWrite_FOpen, PlainWrite_WriteWholeFile, PlainWrite_CopyFile);
#   checked_size_test: SizeSub and SizeAdd (stand-ins/checked_size.h), which the file reads and writes of the stand-ins work their sizes out with;
#   yuv_to_bgra_test: YuvToBgra (stand-ins/yuv_to_bgra.h), a decoded film picture's Y, U and V made into B, G, R, A, against the colour standards' own sums, and its refusal of hostile planes;
#   read_plain_file_test: VideoImport_ReadPlainFile (stand-ins/read_plain_file.cpp), the one reader of a file a user names;
#   first_launch_ini_test: FirstLaunch_ReadIni (stand-ins/first_launch_screen.cpp), the read of AVP_OpenInteng.ini.
enable_testing()
function(oi_stand_ins_test name)
	add_executable(${name}
		${CMAKE_CURRENT_SOURCE_DIR}/tests/linux/${name}.cpp
		${CMAKE_CURRENT_SOURCE_DIR}/openinteng/platform/linux/stand-ins/windows_calls.cpp
		${CMAKE_CURRENT_SOURCE_DIR}/avpx/avpx/platform/linux/os_compat_posix.cpp)
	oi_apply_settings(${name})
	target_link_libraries(${name} PRIVATE pthread)
	target_link_options(${name} PRIVATE ${OI_WORD_FLAG})
	add_test(NAME ${name} COMMAND ${name})
endfunction()
oi_stand_ins_test(stand_ins_ini_test)
oi_stand_ins_test(stand_ins_copy_test)
oi_stand_ins_test(stand_ins_handle_test)
oi_stand_ins_test(put_in_place_linux_test)
oi_stand_ins_test(save_folders_linux_test)
# path_conversion_flag_test: reads the editor's sources: each call that makes a path from bytes or UTF-8 from wide letters asks for the strict reading (MB_ERR_INVALID_CHARS, WC_ERR_INVALID_CHARS)
add_executable(path_conversion_flag_test ${CMAKE_CURRENT_SOURCE_DIR}/tests/linux/path_conversion_flag_test.cpp)
target_compile_definitions(path_conversion_flag_test PRIVATE OI_SOURCE_ROOT="${CMAKE_CURRENT_SOURCE_DIR}")
target_compile_options(path_conversion_flag_test PRIVATE ${OI_WORD_FLAG})
target_link_options(path_conversion_flag_test PRIVATE ${OI_WORD_FLAG})
add_test(NAME path_conversion_flag_test COMMAND path_conversion_flag_test)

oi_stand_ins_test(drop_list_test)   # a dropped file's list (OI_DropMake / DragQueryFileW) and the look at its name (drop_plain_file.h)

# fortify_level_test (added 2026-12-21): the editor's files are fortified at level 3 (OI_HARDENING_COMPILE above). tests/linux/fortify_level_probe.cpp, compiled with
# the editor's own settings, copies into a buffer whose size is known only at run time; tests/linux/fortify_level_test.cmake reads its object with nm and fails
# unless that copy is a checked one (__memcpy_chk), which level 2 leaves a plain memcpy.
add_library(fortify_level_probe OBJECT ${CMAKE_CURRENT_SOURCE_DIR}/tests/linux/fortify_level_probe.cpp)
oi_apply_settings(fortify_level_probe)
add_test(NAME fortify_level_test COMMAND ${CMAKE_COMMAND} -DNM=${CMAKE_NM} "-DPROBE=$<TARGET_OBJECTS:fortify_level_probe>" -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/linux/fortify_level_test.cmake)

# x11_drop_send: a program that drops files on a window, as a file manager does (plain Xlib), for a hidden run to try the editor's drop with. Not a test of its own: the rows that use it are in tools.
add_executable(x11_drop_send ${CMAKE_CURRENT_SOURCE_DIR}/tests/linux/x11_drop_send.cpp)
oi_apply_settings(x11_drop_send)
target_link_libraries(x11_drop_send PRIVATE X11)
target_link_options(x11_drop_send PRIVATE ${OI_WORD_FLAG})
add_executable(checked_size_test ${CMAKE_CURRENT_SOURCE_DIR}/tests/linux/checked_size_test.cpp)
target_compile_options(checked_size_test PRIVATE ${OI_WORD_FLAG})
target_link_options(checked_size_test PRIVATE ${OI_WORD_FLAG})
add_test(NAME checked_size_test COMMAND checked_size_test)
add_executable(yuv_to_bgra_test ${CMAKE_CURRENT_SOURCE_DIR}/tests/linux/yuv_to_bgra_test.cpp)
target_compile_options(yuv_to_bgra_test PRIVATE ${OI_WORD_FLAG})
target_link_options(yuv_to_bgra_test PRIVATE ${OI_WORD_FLAG})
add_test(NAME yuv_to_bgra_test COMMAND yuv_to_bgra_test)
# video_system_versions_test (added 2026-12-21): which FFmpeg, found at run time, the video library may use (stand-ins/oi_video_system_versions.h): the same major and not older, tried on numbers. No FFmpeg in it.
add_executable(video_system_versions_test ${CMAKE_CURRENT_SOURCE_DIR}/tests/linux/video_system_versions_test.cpp)
target_compile_options(video_system_versions_test PRIVATE ${OI_WORD_FLAG})
target_link_options(video_system_versions_test PRIVATE ${OI_WORD_FLAG})
add_test(NAME video_system_versions_test COMMAND video_system_versions_test)

# THE LEVEL'S SAVE ON LINUX: the Windows test of it (tests/host_level_save_test.cpp), the same file, built from the same list of sources its .args names (the Windows time file taken for its POSIX twin),
# over the Linux stand-ins, with the Windows names it uses given by tests/linux/win_test_compat.h. It needs a stock level (the game's own, a file this machine has only where the game is), so it is NOT built with the
# rest and not run by ctest: ninja host_level_save_linux_test level_save_linux_test, then run each with the level's path (tests/linux/run-level-save-tests.sh does both). level_save_linux_test is the hostile
# cases the Windows test does not make (a folder, a pipe, a full disk, a program killed while it saves). Added 2026-12-20.
file(READ ${CMAKE_CURRENT_SOURCE_DIR}/tests/host_level_save_test.args LEVEL_SAVE_ARGS)
string(REGEX MATCHALL "[A-Za-z0-9_/.-]+\\.cpp" LEVEL_SAVE_FILES "${LEVEL_SAVE_ARGS}")
list(REMOVE_ITEM LEVEL_SAVE_FILES tests/host_level_save_test.cpp avpx/avpx/platform/windows/platform_time_win32.cpp)
list(TRANSFORM LEVEL_SAVE_FILES PREPEND "${CMAKE_CURRENT_SOURCE_DIR}/")
function(oi_level_save_target name testfile)
	add_executable(${name} EXCLUDE_FROM_ALL ${testfile} ${LEVEL_SAVE_FILES}
		${CMAKE_CURRENT_SOURCE_DIR}/avpx/avpx/platform/linux/platform_time_posix.cpp ${CMAKE_CURRENT_SOURCE_DIR}/avpx/avpx/platform/linux/platform_text_posix.cpp
		${CMAKE_CURRENT_SOURCE_DIR}/avpx/avpx/engine/files/md5.c ${CMAKE_CURRENT_SOURCE_DIR}/tests/linux/file_picker_none.cpp
		${CMAKE_CURRENT_SOURCE_DIR}/openinteng/platform/linux/stand-ins/windows_calls.cpp
		${CMAKE_CURRENT_SOURCE_DIR}/avpx/avpx/platform/linux/os_compat_posix.cpp)
	oi_apply_settings(${name})
	target_include_directories(${name} BEFORE PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/tests/linux/win_compat)
	target_compile_options(${name} PRIVATE "SHELL:-include ${CMAKE_CURRENT_SOURCE_DIR}/tests/linux/win_test_compat.h")
	target_link_libraries(${name} PRIVATE pthread)
	target_link_options(${name} PRIVATE ${OI_WORD_FLAG})
endfunction()
oi_level_save_target(host_level_save_linux_test ${CMAKE_CURRENT_SOURCE_DIR}/tests/host_level_save_test.cpp)
oi_level_save_target(level_save_linux_test ${CMAKE_CURRENT_SOURCE_DIR}/tests/linux/level_save_linux_test.cpp)
# read_plain_file_test is built with the Linux reader it tests (stand-ins/read_plain_file.cpp), not with windows_calls.cpp
add_executable(read_plain_file_test
	${CMAKE_CURRENT_SOURCE_DIR}/tests/linux/read_plain_file_test.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/openinteng/platform/linux/stand-ins/read_plain_file.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/avpx/avpx/platform/linux/os_compat_posix.cpp)
oi_apply_settings(read_plain_file_test)
target_link_libraries(read_plain_file_test PRIVATE pthread)
target_link_options(read_plain_file_test PRIVATE ${OI_WORD_FLAG})
add_test(NAME read_plain_file_test COMMAND read_plain_file_test)
# image_import_linux_test: the Linux picture import (stand-ins/image_import.cpp) with the editor's own decoders, over pictures the test makes itself (tests/image_fixtures.h)
add_executable(image_import_linux_test
	${CMAKE_CURRENT_SOURCE_DIR}/tests/linux/image_import_linux_test.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/openinteng/platform/linux/stand-ins/image_import.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/openinteng/platform/linux/stand-ins/read_plain_file.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/openinteng/modes/texture-map/image_decode.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/openinteng/modes/texture-map/image_decode_jpeg.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/avpx/avpx/platform/linux/os_compat_posix.cpp)
oi_apply_settings(image_import_linux_test)
target_link_libraries(image_import_linux_test PRIVATE pthread)
target_link_options(image_import_linux_test PRIVATE ${OI_WORD_FLAG})
add_test(NAME image_import_linux_test COMMAND image_import_linux_test)
# host_image_decode_test (the same file the Windows run compiles): our PNG and BMP decoders against the pixels the test's pictures were made from, and against hostile and cut-short bytes
add_executable(host_image_decode_test
	${CMAKE_CURRENT_SOURCE_DIR}/tests/host_image_decode_test.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/openinteng/modes/texture-map/image_decode.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/openinteng/modes/texture-map/image_decode_jpeg.cpp)
oi_apply_settings(host_image_decode_test)
target_link_options(host_image_decode_test PRIVATE ${OI_WORD_FLAG})
add_test(NAME host_image_decode_test COMMAND host_image_decode_test)
# first_launch_ini_test is built with the Linux first-launch part it tests (stand-ins/first_launch_screen.cpp) and the editor's files that part stands on
add_executable(first_launch_ini_test
	${CMAKE_CURRENT_SOURCE_DIR}/tests/linux/first_launch_ini_test.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/openinteng/platform/linux/stand-ins/first_launch_screen.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/openinteng/platform/linux/stand-ins/windows_calls.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/avpx/avpx/platform/linux/os_compat_posix.cpp)
oi_apply_settings(first_launch_ini_test)
target_link_libraries(first_launch_ini_test PRIVATE pthread)
target_link_options(first_launch_ini_test PRIVATE ${OI_WORD_FLAG})
add_test(NAME first_launch_ini_test COMMAND first_launch_ini_test)
# crash_report_linux_test (added 2026-12-20): the handler that writes the Linux editor's crash record (stand-ins/crash_report_linux.cpp). The program runs itself once for each way of crashing and reads
# what the child left in its log; it opens no window.
add_executable(crash_report_linux_test
	${CMAKE_CURRENT_SOURCE_DIR}/tests/linux/crash_report_linux_test.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/openinteng/platform/linux/stand-ins/crash_report_linux.cpp)
oi_apply_settings(crash_report_linux_test)
target_compile_definitions(crash_report_linux_test PRIVATE OI_CRASH_TEST)   # the test's own copy of the handler has its test hook (crash inside the handler); the editor's has it only in a test build
target_link_libraries(crash_report_linux_test PRIVATE pthread)
target_link_options(crash_report_linux_test PRIVATE ${OI_WORD_FLAG})
add_test(NAME crash_report_linux_test COMMAND crash_report_linux_test)
# oom_guard_linux_test (added 2026-12-20): the Linux editor's out-of-memory guard (stand-ins/oom_guard_linux.cpp): a refusal when nothing changed, the reserve, and the close that waits for a level save's replace.
# It runs itself once for each case, in a folder of its own, and opens no window. Linked with the crash record (the close writes its lines through it) and the stand-ins the replace uses.
add_executable(oom_guard_linux_test
	${CMAKE_CURRENT_SOURCE_DIR}/tests/linux/oom_guard_linux_test.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/openinteng/platform/linux/stand-ins/oom_guard_linux.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/openinteng/platform/linux/stand-ins/crash_report_linux.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/openinteng/platform/linux/stand-ins/windows_calls.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/tests/linux/file_picker_none.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/avpx/avpx/platform/linux/os_compat_posix.cpp)
oi_apply_settings(oom_guard_linux_test)
target_compile_definitions(oom_guard_linux_test PRIVATE OI_CRASH_TEST)
target_link_libraries(oom_guard_linux_test PRIVATE pthread)
target_link_options(oom_guard_linux_test PRIVATE ${OI_WORD_FLAG})
add_test(NAME oom_guard_linux_test COMMAND oom_guard_linux_test)
# Under the sanitizers (OI_SANITIZE) these two tests crash children ON PURPOSE to test the crash record, so the address sanitizer leaves the crash signals to the record's own
# handler (handle_segv=0 and the rest), as a program that installs its own does; it still watches every read and write, and a leak or a bad access still stops the test.
# The crashes themselves are in functions the undefined-behaviour sanitizer leaves alone (CrashByANullWrite, CrashByADivisionByZero). Added 2026-12-21.
if(OI_SANITIZE)
	set_tests_properties(crash_report_linux_test oom_guard_linux_test PROPERTIES ENVIRONMENT
		"ASAN_OPTIONS=handle_segv=0:handle_sigbus=0:handle_sigfpe=0:handle_abort=0:allow_user_segv_handler=1:detect_leaks=1:halt_on_error=1")
endif()
# editor_start_test (added 2026-12-20): starts the REAL editor program (open_inteng) with no display and no game, normal and with -sound, and reads its log and folders: the editor must get through its
# choice of the settings folder (a log line written before that choice stops it), and nothing may fall back to the folder it was started in. It copies the program into a folder of its own.
add_executable(editor_start_test
	${CMAKE_CURRENT_SOURCE_DIR}/tests/linux/editor_start_test.cpp)
oi_apply_settings(editor_start_test)
target_link_options(editor_start_test PRIVATE ${OI_WORD_FLAG})
add_dependencies(editor_start_test open_inteng)
target_compile_definitions(editor_start_test PRIVATE "OI_EDITOR_PATH=\"$<TARGET_FILE:open_inteng>\"" "OI_OPENAL_PATH=\"${CMAKE_BINARY_DIR}/third_party/install/lib/libopenal.so.1\"")   # the program it starts is fixed when the test is built: no path from the command line is opened
add_test(NAME editor_start_test COMMAND editor_start_test)
# sound_device_linux_test (added 2026-12-20): the editor's part of "no sound device" (stand-ins/sound_device.cpp, platform/shared/sound_device.h) with the game's own choice of sound system
# (avpx/platform/linux/platform_sound_posix.cpp). It runs a child of itself for each case, with the environment the case is about, and reads what the child wrote on the terminal. It opens no sound device for playing.
add_executable(sound_device_linux_test
	${CMAKE_CURRENT_SOURCE_DIR}/tests/linux/sound_device_linux_test.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/openinteng/platform/linux/stand-ins/sound_device.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/avpx/avpx/platform/linux/platform_sound_posix.cpp)
oi_apply_settings(sound_device_linux_test)
target_link_libraries(sound_device_linux_test PRIVATE dl)
target_link_options(sound_device_linux_test PRIVATE ${OI_WORD_FLAG})
add_test(NAME sound_device_linux_test COMMAND sound_device_linux_test)
# video_import_linux_test (added 2026-12-20): Video mode's import on Linux (stand-ins/video_import_linux.cpp) through the PNG-film stand-in decoder, so the whole path is proved with no third-party
# library: the file read, the ending, the probe, the clip, the still, and the hostile films. It makes its files in a folder of its own (mkdtemp) and opens no window.
add_executable(video_import_linux_test
	${CMAKE_CURRENT_SOURCE_DIR}/tests/linux/video_import_linux_test.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/openinteng/modes/video/video_drop.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/openinteng/platform/linux/stand-ins/video_import_linux.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/openinteng/platform/linux/stand-ins/video_decode_pngfilm.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/openinteng/platform/linux/stand-ins/read_plain_file.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/openinteng/modes/video/video_import_plain.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/openinteng/modes/texture-map/image_decode.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/openinteng/modes/texture-map/image_decode_jpeg.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/openinteng/platform/linux/stand-ins/windows_calls.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/tests/linux/file_picker_none.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/avpx/avpx/platform/linux/os_compat_posix.cpp)
oi_apply_settings(video_import_linux_test)
target_compile_definitions(video_import_linux_test PRIVATE OI_PNGFILM_STANDIN OI_VIDEO_IMPORT_TEST)
target_link_libraries(video_import_linux_test PRIVATE pthread)
target_link_options(video_import_linux_test PRIVATE ${OI_WORD_FLAG})
add_test(NAME video_import_linux_test COMMAND video_import_linux_test)
# video_film_golden_test (added 2026-12-20): the SAME FILM on both systems. tests/video_film_golden_test.cpp makes a clip (here through the Linux import path from a PNG film), levels its sound as Video mode
# does, encodes it with the built-in Smacker encoder, and checks the SHA-256 of the clip's bytes and of the film's bytes against the golden numbers the Windows editor's build of the same test made.
add_executable(video_film_golden_test
	${CMAKE_CURRENT_SOURCE_DIR}/tests/video_film_golden_test.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/openinteng/platform/linux/stand-ins/video_import_linux.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/openinteng/platform/linux/stand-ins/video_decode_pngfilm.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/openinteng/platform/linux/stand-ins/read_plain_file.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/openinteng/modes/video/video_import_plain.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/openinteng/modes/video/video_make.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/openinteng/modes/video/smk_encoder.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/openinteng/modes/texture-map/image_decode.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/openinteng/modes/texture-map/image_decode_jpeg.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/openinteng/platform/linux/stand-ins/windows_calls.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/tests/linux/file_picker_none.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/avpx/avpx/platform/linux/os_compat_posix.cpp)
oi_apply_settings(video_film_golden_test)
target_compile_definitions(video_film_golden_test PRIVATE OI_PNGFILM_STANDIN SMK_ENCODER_BUILT_IN)
target_link_libraries(video_film_golden_test PRIVATE smackerenc pthread)
target_link_options(video_film_golden_test PRIVATE ${OI_WORD_FLAG})
add_test(NAME video_film_golden_test COMMAND video_film_golden_test)

# double_click_time_test (added 2026-12-20): the double-click time from the X server's database (outside input) held to 200 to 900 ms (platform/shared/double_click_time.h). Pure: no window, no X server.
add_executable(double_click_time_test
	${CMAKE_CURRENT_SOURCE_DIR}/tests/linux/double_click_time_test.cpp)
oi_apply_settings(double_click_time_test)
target_link_options(double_click_time_test PRIVATE ${OI_WORD_FLAG})
add_test(NAME double_click_time_test COMMAND double_click_time_test)
# sound_switch_test (added 2026-12-20): -sound (engine/harness/sound_switch.h): refused without -picture, and a hidden run is silent unless it was given. Pure: no window.
add_executable(sound_switch_test
	${CMAKE_CURRENT_SOURCE_DIR}/tests/host_sound_switch_test.cpp)
oi_apply_settings(sound_switch_test)
target_link_options(sound_switch_test PRIVATE ${OI_WORD_FLAG})
add_test(NAME sound_switch_test COMMAND sound_switch_test)
# video_none_decoder_test (added 2026-12-20): the same import with NO decoder built (stand-ins/video_decode_none.cpp, what a release is until the FFmpeg decoder is in): the refusals are plain sentences
# of their own, with no empty list of endings in them.
add_executable(video_none_decoder_test
	${CMAKE_CURRENT_SOURCE_DIR}/tests/linux/video_none_decoder_test.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/openinteng/modes/video/video_drop.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/openinteng/platform/linux/stand-ins/video_import_linux.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/openinteng/platform/linux/stand-ins/video_decode_none.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/openinteng/platform/linux/stand-ins/read_plain_file.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/openinteng/modes/video/video_import_plain.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/openinteng/platform/linux/stand-ins/windows_calls.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/tests/linux/file_picker_none.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/avpx/avpx/platform/linux/os_compat_posix.cpp)
oi_apply_settings(video_none_decoder_test)
target_link_libraries(video_none_decoder_test PRIVATE pthread)
target_link_options(video_none_decoder_test PRIVATE ${OI_WORD_FLAG})
add_test(NAME video_none_decoder_test COMMAND video_none_decoder_test)

# video_gamefilms_test (added 2026-12-20): the game's own films' decoder (stand-ins/video_decode_gamefilms.cpp, gamefilm_smk.cpp, gamefilm_bik.cpp) over a film the editor's own Smacker encoder makes, then the whole
# import path, the name against the bytes, and the hostile films (every number a film can lie with, films cut at every length, films with bytes changed, garbage that begins as a Bink). It opens no window.
add_executable(video_gamefilms_test
	${CMAKE_CURRENT_SOURCE_DIR}/tests/linux/video_gamefilms_test.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/openinteng/platform/linux/stand-ins/video_import_linux.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/openinteng/platform/linux/stand-ins/video_decode_gamefilms.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/openinteng/platform/linux/stand-ins/video_decode_dispatch.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/openinteng/platform/linux/stand-ins/gamefilm_smk.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/openinteng/platform/linux/stand-ins/gamefilm_bik.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/openinteng/platform/linux/stand-ins/gamefilm_colours.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/openinteng/platform/linux/stand-ins/read_plain_file.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/openinteng/modes/video/video_import_plain.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/openinteng/modes/video/smk_encoder.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/openinteng/platform/linux/stand-ins/windows_calls.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/tests/linux/file_picker_none.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/avpx/avpx/platform/linux/os_compat_posix.cpp)
oi_apply_settings(video_gamefilms_test)
target_compile_definitions(video_gamefilms_test PRIVATE OI_GAMEFILMS_DECODER SMK_ENCODER_BUILT_IN)
target_include_directories(video_gamefilms_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/openinteng/platform/linux/stand-ins)   # gamefilm.h, the decoder's own parts, which the test reads
target_link_libraries(video_gamefilms_test PRIVATE smackerenc smackerdec binkdec pthread)
target_link_options(video_gamefilms_test PRIVATE ${OI_WORD_FLAG})
add_test(NAME video_gamefilms_test COMMAND video_gamefilms_test)
# video_dispatch_test (added 2026-12-20): the dispatcher (stand-ins/video_decode_dispatch.cpp) choosing between the game's films decoder and a stand-in second decoder made in the test, in the place the FFmpeg
# wrapper will take (both defines are set here: OI_GAMEFILMS_DECODER and OI_FFMPEG_DECODER). It opens no window.
add_executable(video_dispatch_test
	${CMAKE_CURRENT_SOURCE_DIR}/tests/linux/video_dispatch_test.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/openinteng/platform/linux/stand-ins/video_decode_dispatch.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/openinteng/platform/linux/stand-ins/video_decode_gamefilms.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/openinteng/platform/linux/stand-ins/gamefilm_smk.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/openinteng/platform/linux/stand-ins/gamefilm_bik.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/openinteng/platform/linux/stand-ins/gamefilm_colours.cpp)
oi_apply_settings(video_dispatch_test)
target_compile_definitions(video_dispatch_test PRIVATE OI_GAMEFILMS_DECODER OI_FFMPEG_DECODER)
target_include_directories(video_dispatch_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/openinteng/platform/linux/stand-ins)
target_link_libraries(video_dispatch_test PRIVATE smackerdec binkdec pthread)
target_link_options(video_dispatch_test PRIVATE ${OI_WORD_FLAG})
add_test(NAME video_dispatch_test COMMAND video_dispatch_test)
# video_system_loader_test (added 2026-12-21): the editor's side of the video library (stand-ins/video_system_loader.cpp, video_decode_system.cpp, oi_video_system.h) against STAND-IN LIBRARIES made here from
# tests/linux/video_system_stub.cpp (a good one, and one for each way a library can be wrong; no FFmpeg anywhere). The libraries are built into one folder, which the test is given. It opens no window.
set(OI_STUB_FOLDER ${CMAKE_BINARY_DIR}/video_system_stubs)
set(OI_STUB_DEP_FOLDER ${CMAKE_BINARY_DIR}/video_system_stub_dep)
add_library(vs_nothere SHARED ${CMAKE_CURRENT_SOURCE_DIR}/tests/linux/video_system_stub_dep.cpp)   # the system library a stand-in needs and the test does not let it find (libvs_nothere.so.99)
set_target_properties(vs_nothere PROPERTIES VERSION 99.0 SOVERSION 99 LIBRARY_OUTPUT_DIRECTORY ${OI_STUB_DEP_FOLDER})
target_compile_options(vs_nothere PRIVATE ${OI_WORD_FLAG} -fPIC)
target_link_options(vs_nothere PRIVATE ${OI_WORD_FLAG})
foreach(variant good:NONE abi2:STUB_ABI2 short:STUB_SHORT nullcall:STUB_NULL_CALL nulltable:STUB_NULL_TABLE checkfails:STUB_CHECK_FAILS noentry:STUB_NO_ENTRY missingdep:NONE)
	string(REPLACE ":" ";" parts "${variant}")
	list(GET parts 0 stubName)
	list(GET parts 1 stubDefine)
	add_library(stub_${stubName} SHARED ${CMAKE_CURRENT_SOURCE_DIR}/tests/linux/video_system_stub.cpp)
	set_target_properties(stub_${stubName} PROPERTIES PREFIX "" SUFFIX ".so" LIBRARY_OUTPUT_DIRECTORY ${OI_STUB_FOLDER})
	target_include_directories(stub_${stubName} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/openinteng/platform/linux/stand-ins)
	target_compile_options(stub_${stubName} PRIVATE ${OI_WORD_FLAG} -fPIC -fvisibility=hidden -O2)
	target_link_options(stub_${stubName} PRIVATE ${OI_WORD_FLAG})
	if(NOT stubDefine STREQUAL "NONE")
		target_compile_definitions(stub_${stubName} PRIVATE ${stubDefine})
	endif()
endforeach()
# the one that needs a library the loader cannot find: linked to vs_nothere (so its file lists libvs_nothere.so.99), with no search folder in the file
target_link_libraries(stub_missingdep PRIVATE vs_nothere)
target_link_options(stub_missingdep PRIVATE -Wl,--no-as-needed)
set_target_properties(stub_missingdep PROPERTIES SKIP_BUILD_RPATH TRUE INSTALL_RPATH "" BUILD_WITH_INSTALL_RPATH TRUE)
add_executable(video_system_loader_test
	${CMAKE_CURRENT_SOURCE_DIR}/tests/linux/video_system_loader_test.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/openinteng/platform/linux/stand-ins/video_system_loader.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/openinteng/platform/linux/stand-ins/video_decode_system.cpp
	)
oi_apply_settings(video_system_loader_test)
target_compile_definitions(video_system_loader_test PRIVATE OI_VIDEO_SYSTEM_LOADER OI_VIDEO_SYSTEM_TEST_PATH OI_STUB_FOLDER="${OI_STUB_FOLDER}")
target_include_directories(video_system_loader_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/openinteng/platform/linux/stand-ins)
target_link_libraries(video_system_loader_test PRIVATE pthread dl)
target_link_options(video_system_loader_test PRIVATE ${OI_WORD_FLAG})
add_dependencies(video_system_loader_test stub_good stub_abi2 stub_short stub_nullcall stub_nulltable stub_checkfails stub_noentry stub_missingdep)
add_test(NAME video_system_loader_test COMMAND video_system_loader_test)
# gl_worker_context_test (added 2026-12-20): the second OpenGL context AutoLink's worker draws with (avpx/platform/shared/platform_gl.h,
# PlatformGL_OpenWorkerContext), opened and closed on threads of its own, built with the game's X11 window file that makes it. It makes no window (its surface
# is off-screen), but it needs an X display with GLX: on a machine with none it says so and ends with 77, which ctest counts as skipped, not passed.
add_executable(gl_worker_context_test
	${CMAKE_CURRENT_SOURCE_DIR}/tests/linux/gl_worker_context_test.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/avpx/avpx/platform/linux/platform_window_x11.cpp)
oi_apply_settings(gl_worker_context_test)
target_link_libraries(gl_worker_context_test PRIVATE X11 GL pthread)
target_link_options(gl_worker_context_test PRIVATE ${OI_WORD_FLAG})
add_test(NAME gl_worker_context_test COMMAND gl_worker_context_test)
set_tests_properties(gl_worker_context_test PROPERTIES SKIP_RETURN_CODE 77)

# gl_picture_failure_test (added 2026-12-20): a picture that cannot be made on AutoLink's worker (editor_gl::Picture::Make) gives back what it made on the worker's own context and leaves the
# game renderer alone. Built with the editor's picture file and the game's X11 window file; needs an X display with GLX (77 = skipped without one).
add_executable(gl_picture_failure_test
	${CMAKE_CURRENT_SOURCE_DIR}/tests/linux/gl_picture_failure_test.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/openinteng/renderer/opengl/editor_gl.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/avpx/avpx/platform/linux/platform_window_x11.cpp)
oi_apply_settings(gl_picture_failure_test)
target_link_libraries(gl_picture_failure_test PRIVATE X11 GL pthread)
target_link_options(gl_picture_failure_test PRIVATE ${OI_WORD_FLAG})
add_test(NAME gl_picture_failure_test COMMAND gl_picture_failure_test)
set_tests_properties(gl_picture_failure_test PROPERTIES SKIP_RETURN_CODE 77)
