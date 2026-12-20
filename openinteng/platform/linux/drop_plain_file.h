// drop_plain_file.h: whether a file name dropped on the editor's window is a plain file, looked at without opening it. Written 2026-12-20 for AVP_OpenInteng
// (files dropped on the window on Linux: editor_window_x11.cpp). AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// THE NAME IS HOSTILE INPUT (Tao 3): whoever dragged it can point it at a pipe, a device, a folder or a link to somewhere else. So the file is never opened here (an open of a pipe or a
// device can wait for ever). Every part of the way from "/" is looked at itself with lstat, which follows no link:
//   - a link anywhere on the way is refused (our rule, 2026-12-20, because Windows' own check of a dropped film does the same: video_import.h VideoImport_FoldersOnTheWayTaken);
//   - every part before the last has to be a folder;
//   - the last part has to be a plain file: not a link, a folder, a device, a pipe or a socket.
// The answer is "" when the name is a plain file, else the words for the status line, with the name written in plain ASCII (every other letter a "?"), at most 60 letters.
// The looking and the later opening are two steps (a name can be swapped between them): whoever opens the file still opens it with the plain-file rules of the reader (plain_write.h).
#ifndef DROP_PLAIN_FILE_H
#define DROP_PLAIN_FILE_H

#include <sys/stat.h>

#include <string>

// WHETHER A NAME IS WELL-FORMED UTF-8: every letter in its shortest way, no half letter, no surrogate, none above U+10FFFF. The editor turns a dropped name into wide letters with a reader that
// is not strict (os_compat_posix.cpp MultiByteToWideChar: an overlong "C0 AF" comes out as "/"), so a name that is not well-formed is refused here, BEFORE it is looked at: what is looked at
// (these bytes) and what is opened later (the letters they make) must be the same name (Tao 3)
inline bool DropWellFormedUtf8(std::string const &text)
{
	size_t at = 0;

	while (at < text.size())
	{
		unsigned char const first = (unsigned char)text[at];
		size_t more = 0;
		unsigned long code = first;

		if (first < 0x80)
		{
			at++;
			continue;
		}

		if (first >= 0xC2 && first <= 0xDF) { more = 1; code = first & 0x1F; }
		else if (first >= 0xE0 && first <= 0xEF) { more = 2; code = first & 0x0F; }
		else if (first >= 0xF0 && first <= 0xF4) { more = 3; code = first & 0x07; }
		else { return false; }   // a half letter (80 to BF), an overlong start (C0, C1), or above F4

		if (at + more >= text.size())
		{
			return false;   // cut short
		}

		for (size_t k = 1; k <= more; k++)
		{
			unsigned char const next = (unsigned char)text[at + k];

			if ((next & 0xC0) != 0x80)
			{
				return false;
			}

			code = (code << 6) | (next & 0x3F);
		}

		if ((more == 2 && code < 0x800) || (more == 3 && code < 0x10000) || (code >= 0xD800 && code <= 0xDFFF) || code > 0x10FFFF)
		{
			return false;   // not the shortest way, a surrogate, or beyond Unicode
		}

		at += more + 1;
	}

	return true;
}

// A dropped name as words for the status line: plain ASCII only, at most 60 letters, never the name as it came
inline std::string DropNameInWords(std::string const &path)
{
	std::string shown;

	for (size_t i = 0; i < path.size() && shown.size() < 60; i++)
	{
		shown.push_back((unsigned char)path[i] >= 0x20 && (unsigned char)path[i] < 0x7f ? path[i] : '?');
	}

	return shown.size() < path.size() ? shown + "..." : shown;
}

// "" when `path` (a full name, starting with "/") is a plain file with no link on its way; else why not
inline std::string DropNotPlainWhy(std::string const &path)
{
	std::string const shown = DropNameInWords(path);

	if (path.empty() || path[0] != '/')
	{
		return shown + " is not a full name";
	}

	// no letter below a space, no DEL, and no zero (a zero would end the name for lstat and not for the extension check that reads the wide one): the window layer refuses them already; this is the
	// second guard at the editor's own boundary
	for (unsigned char const letter : path)
	{
		if (letter < 0x20 || letter == 0x7f)
		{
			return shown + " has a control character in its name";
		}
	}

	size_t at = 1;

	for (;;)
	{
		size_t const slash = path.find('/', at);
		bool const last = slash == std::string::npos;

		if (slash == at)
		{
			at = slash + 1;   // a "//": nothing between, the same place
			continue;
		}

		std::string const way = last ? path : path.substr(0, slash);
		struct stat info;

		if (lstat(way.c_str(), &info) != 0)
		{
			return shown + " can't be found";
		}

		if (S_ISLNK(info.st_mode))
		{
			return last ? shown + " is a link, not a plain file" : shown + " has a link in its folders, which the editor never goes through";
		}

		if (!last && !S_ISDIR(info.st_mode))
		{
			return shown + " has a part of its way that is not a folder";
		}

		if (last)
		{
			if (S_ISDIR(info.st_mode))
			{
				return shown + " is a folder, not a file";
			}

			return S_ISREG(info.st_mode) ? std::string() : shown + " is not a plain file (a device, a pipe or a socket)";
		}

		at = slash + 1;
	}
}

#endif
