# fortify_level_test.cmake (added 2026-12-21): ctest's fortify_level_test. It reads the object of tests/linux/fortify_level_probe.cpp, compiled with the editor's
# own settings, and fails unless the probe's copy became a checked one (__memcpy_chk), which -D_FORTIFY_SOURCE=3 gives and 2 does not. Ubuntu 24.04's gcc-13
# fortifies at 3 by itself at -O2, so a setting of 2 lowers it. tools/check-elf-hardening.sh can't see the level in a built program: a program fortified at 2
# still has checked calls wherever a buffer's size is fixed, and the level is not written in the file.
#   cmake -DNM=<nm> -DPROBE=<the probe's object file> -P tests/linux/fortify_level_test.cmake
foreach(name NM PROBE)
	if(NOT DEFINED ${name} OR "${${name}}" STREQUAL "")
		message(FATAL_ERROR "fortify_level_test: -D${name}= is not given")
	endif()
endforeach()
if(NOT EXISTS "${PROBE}")
	message(FATAL_ERROR "fortify_level_test: there is no probe object at ${PROBE}: build the fortify_level_probe target first")
endif()

execute_process(COMMAND "${NM}" --undefined-only "${PROBE}" OUTPUT_VARIABLE calls ERROR_VARIABLE errors RESULT_VARIABLE result)
if(NOT result EQUAL 0)
	message(FATAL_ERROR "fortify_level_test: nm could not read ${PROBE}: ${errors}")
endif()

# nm prints one name a line, after a U: "                 U __memcpy_chk"
if(calls MATCHES "U __memcpy_chk(\n|$)")
	message(STATUS "fortify_level_test: the probe's copy is checked (__memcpy_chk): the editor's files are fortified at level 3")
elseif(calls MATCHES "U memcpy(\n|$)")
	message(FATAL_ERROR "fortify_level_test: the probe's copy is a plain memcpy, not checked: the editor's files are fortified below level 3 (CMakeLists.txt, OI_HARDENING_COMPILE)")
else()
	message(FATAL_ERROR "fortify_level_test: the probe calls neither memcpy nor __memcpy_chk, so it proves nothing: the probe itself is broken. nm read:\n${calls}")
endif()
