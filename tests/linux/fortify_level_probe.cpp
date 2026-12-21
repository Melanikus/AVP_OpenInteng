// fortify_level_probe.cpp (added 2026-12-21): not a program, one function for tests/linux/fortify_level_test.cmake to read. It is compiled with the editor's own
// settings (CMakeLists.txt, oi_apply_settings), so it is fortified as the editor's files are. It copies into a buffer whose size is known only when the program
// runs. glibc checks such a copy (__memcpy_chk) only at fortify level 3, which works the buffer's size out at run time (__builtin_dynamic_object_size); at level 2
// it stays a plain memcpy, unchecked. The copy never goes past the buffer: count is cut to size first, so this file has no overflow of its own.
#include <stdlib.h>
#include <string.h>

extern "C" char *FortifyLevelProbe_Copy(const char *from, size_t size, size_t count)
{
	if (count > size)
		count = size;
	char *to = static_cast<char *>(malloc(size));
	if (to != nullptr)
		memcpy(to, from, count);
	return to;
}
