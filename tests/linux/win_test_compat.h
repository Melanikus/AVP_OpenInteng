// win_test_compat.h: the Windows names the Windows tests of the level's save use (tests/host_level_save_test.cpp, host_level_save_replace_test.cpp), over POSIX, so that THE SAME TEST FILES run on Linux
// against the Linux stand-ins: a difference between the two systems is then a bug named by where it first shows. Written 2026-12-20 for the Open Inteng Linux release; force-included (-include) into
// those tests by CMakeLists.txt, never into the editor.
//   - a path written with backslashes is read with slashes, by fopen as the stand-ins' own file calls read it;
//   - SetFileAttributesA (read-only and normal: the file's write bits), CreateHardLinkA (link) and CreateSymbolicLinkA (symlink).
#pragma once
#ifdef __cplusplus   // the test list also holds a C file (md5.c), which is compiled with this header too and takes nothing from it

#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>

#include <string>

#include <windows.h>

inline std::string OiTestSlashes(char const *path)
{
	std::string text = path ? path : "";

	for (char &letter : text)
	{
		if (letter == '\\')
		{
			letter = '/';
		}
	}

	return text;
}

inline FILE *OiTestFopen(char const *path, char const *mode)
{
	return fopen(OiTestSlashes(path).c_str(), mode);
}

#define fopen OiTestFopen

#ifndef SYMBOLIC_LINK_FLAG_ALLOW_UNPRIVILEGED_CREATE
#define SYMBOLIC_LINK_FLAG_ALLOW_UNPRIVILEGED_CREATE 0x2
#endif

inline BOOL SetFileAttributesA(LPCSTR path, DWORD attributes)
{
	std::string const name = OiTestSlashes(path);
	struct stat about;

	if (stat(name.c_str(), &about) != 0)
	{
		return FALSE;
	}

	mode_t mode = about.st_mode & 07777;

	if (attributes & FILE_ATTRIBUTE_READONLY)
	{
		mode &= ~(mode_t)0222;
	}
	else
	{
		mode |= 0200;
	}

	return chmod(name.c_str(), mode) == 0 ? TRUE : FALSE;
}

inline BOOL CreateHardLinkA(LPCSTR newName, LPCSTR existing, void *)
{
	return link(OiTestSlashes(existing).c_str(), OiTestSlashes(newName).c_str()) == 0 ? TRUE : FALSE;
}

inline BOOLEAN CreateSymbolicLinkA(LPCSTR linkName, LPCSTR target, DWORD)
{
	return symlink(OiTestSlashes(target).c_str(), OiTestSlashes(linkName).c_str()) == 0 ? TRUE : FALSE;
}

#endif
