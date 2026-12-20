// read_plain_file.cpp (Linux): VideoImport_ReadPlainFile, the editor's ONE reader for a file a user names or a level names (openinteng/modes/video/video_import.h), with Linux's own calls.
// Written 2026-12-19 for the Open Inteng Linux proof of concept. It is REAL, not a stand-in: it reads, and it refuses what the Windows one refuses.
//
// WHY IT MATTERS. Eight parts of the editor read the files they're handed through this one call: a picture for a texture, a sound, Fast Files, Export Map, the
// films' export, New File, a RIM, and the bitmap list. The file is hostile input (Tao 3): it can come from a downloaded map pack, and a pack can hold links.
// A link the user never sees, read and then written into an exported map, would carry a private file (a key, a password store) out of the computer.
//
// THE RULE (the Windows one in openinteng/modes/video/video_import.cpp, done the Linux way):
//   - the name has no 0 in it, and is made whole (the program's folder in front of a name that doesn't start at "/", "." and ".." worked out by the letters,
//     as Windows' GetFullPathNameW does), then spelled as the disk spells it (Posix_SpellPath: Linux tells capitals apart, the game's names don't);
//   - every folder on the way, from "/" down, is opened ITSELF, one at a time, each from the handle of the one above it (openat), and never followed if it is a
//     link (O_NOFOLLOW). A folder on the way that is a link is refused and nothing is opened through it. Because each step starts from the handle of the step
//     before, nobody can swap a folder for a link between the check and the open: there is no gap, unlike the Windows walk;
//   - the file is first opened only as a NAME (O_PATH: no reading, and no device is woken by it), never followed if it is a link; it must be a plain file
//     (not a link, a folder, a device, a pipe or a socket) with ONE name (a second name, a hard link, is refused: our rule, made 12-19 for this read; the Windows read
//     has none; the editor's .ini read has it);
//   - only then opened for reading, with O_NONBLOCK (a pipe swapped in at that moment can't hang the editor) and O_NOCTTY, and checked to be the same file;
//   - its size read on that handle, refused when empty or over mostBytes, and read whole, no more than that size.
// Refused, with the reason in words for the status line; nothing half-read is handed back.
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <sys/stat.h>
#include <unistd.h>

#include <new>
#include <string>
#include <vector>

#include "video_import.h"
#include "editor_compat.h"
#include "checked_size.h"   // SizeSub and SizeAdd: a size or a place worked out from a file says "no" where a plain - or + would wrap round

namespace
{
	using host::VideoImportResult;

	VideoImportResult Refuse(VideoImportResult result, std::string const &words, std::string *why)
	{
		if (why)
		{
			*why = words;
		}

		return result;
	}

	// A handle that closes itself when it goes out of use
	struct Handle
	{
		int fd = -1;

		explicit Handle(int opened) : fd(opened) {}
		Handle(Handle const &) = delete;
		Handle &operator=(Handle const &) = delete;
		~Handle()
		{
			if (fd >= 0)
			{
				close(fd);
			}
		}

		void Take(int opened)
		{
			if (fd >= 0)
			{
				close(fd);
			}

			fd = opened;
		}
	};

	// The wide name as UTF-8 (the game's WideCharToMultiByte); false when it can't be
	bool Utf8Of(std::wstring const &wide, std::string *text)
	{
		if (wide.empty() || wide.size() > 32768)
		{
			return false;
		}

		int const bytes = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, wide.c_str(), (int)wide.size(), nullptr, 0, nullptr, nullptr);

		if (bytes <= 0)
		{
			return false;
		}

		text->assign((size_t)bytes, '\0');
		return WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, wide.c_str(), (int)wide.size(), &(*text)[0], bytes, nullptr, nullptr) == bytes;
	}

	// The name made whole, by its letters only (nothing on the disk is asked): '\' read as '/', the program's folder in front of a name that doesn't start at "/",
	// "." dropped, ".." taking off the folder before it (never past "/"). Its parts, in order, into *parts; false when the program's folder can't be read
	bool WholeParts(std::string const &name, std::vector<std::string> *parts)
	{
		std::string path = name;

		for (char &letter : path)
		{
			if (letter == '\\')
			{
				letter = '/';
			}
		}

		if (path[0] != '/')
		{
			char here[PATH_MAX];

			if (!getcwd(here, sizeof(here)) || here[0] != '/')
			{
				return false;
			}

			path = std::string(here) + "/" + path;
		}

		parts->clear();
		size_t at = 0;

		while (at < path.size())
		{
			size_t const slash = path.find('/', at);
			size_t const end = slash == std::string::npos ? path.size() : slash;
			std::string const part = path.substr(at, end - at);

			if (part == "..")
			{
				if (!parts->empty())
				{
					parts->pop_back();
				}
			}
			else if (!part.empty() && part != ".")
			{
				parts->push_back(part);
			}

			at = end + 1;
		}

		return true;
	}

	std::string Joined(std::vector<std::string> const &parts, size_t count)
	{
		std::string path;

		for (size_t index = 0; index < count; ++index)
		{
			path += "/" + parts[index];
		}

		return path.empty() ? std::string("/") : path;
	}
}

host::VideoImportResult host::VideoImport_ReadPlainFile(std::wstring const &path, std::vector<uint8_t> *bytes, std::string *why, uint64_t mostBytes, char const *what, char const *noun)
{
	if (!bytes || !what || !noun)
	{
		return Refuse(VideoImportResult::BadCall, "no place for the file's bytes", why);
	}

	if (mostBytes < 1 || mostBytes > kVideoImportLongestBytes)
	{
		return Refuse(VideoImportResult::BadCall, std::string(what) + ": the most bytes asked is not 1 to " + std::to_string((unsigned long long)(kVideoImportLongestBytes >> 20)) + " MB", why);
	}

	std::string const say = std::string(what) + ": ";

	// a 0 inside the name would end it early and name another file
	if (path.find(L'\0') != std::wstring::npos)
	{
		return Refuse(VideoImportResult::NotAFile, say + "the name has a 0 in it", why);
	}

	std::string name;
	std::vector<std::string> parts;

	if (!Utf8Of(path, &name) || name.find('\0') != std::string::npos || !WholeParts(name, &parts) || parts.empty())
	{
		return Refuse(VideoImportResult::NotAFile, say + "Linux can't make a whole path of that name", why);
	}

	// spelled as the disk spells it; a name the game's finder refuses (two names in one folder that differ only in capitals) is refused here too
	char spelled[4096];
	std::string const whole = Joined(parts, parts.size());

	if (whole.size() >= sizeof(spelled) || !Posix_SpellPath(whole.c_str(), spelled, sizeof(spelled)))
	{
		return Refuse(VideoImportResult::NotAFile, say + whole + " is refused: its name is too long, or a folder on the way holds two names that differ only in capitals", why);
	}

	if (!WholeParts(spelled, &parts) || parts.empty())
	{
		return Refuse(VideoImportResult::NotAFile, say + "Linux can't make a whole path of that name", why);
	}

	std::string const full = Joined(parts, parts.size());
	std::string const &leaf = parts.back();

	// THE FOLDERS ON THE WAY: each opened itself from the one above it, never through a link
	Handle folder(open("/", O_PATH | O_DIRECTORY | O_CLOEXEC));

	if (folder.fd < 0)
	{
		return Refuse(VideoImportResult::CantRead, say + "Linux won't open the folder /", why);
	}

	for (size_t index = 0; index + 1 < parts.size(); ++index)
	{
		int const next = openat(folder.fd, parts[index].c_str(), O_PATH | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC);

		if (next < 0)
		{
			int const error = errno;
			std::string const there = Joined(parts, index + 1);
			struct stat seen = {};

			if (fstatat(folder.fd, parts[index].c_str(), &seen, AT_SYMLINK_NOFOLLOW) == 0 && S_ISLNK(seen.st_mode))
			{
				return Refuse(VideoImportResult::NotAFile, say + "the folder " + there + " on the way is a link, so nothing is opened through it (name the folder it leads to instead)", why);
			}

			if (error == ENOENT)
			{
				return Refuse(VideoImportResult::NotAFile, say + "there's no file " + full, why);
			}

			if (error == ENOTDIR)
			{
				return Refuse(VideoImportResult::NotAFile, say + there + " on the way is not a folder", why);
			}

			return Refuse(error == EACCES ? VideoImportResult::NotAFile : VideoImportResult::CantRead, say + "Linux won't open the folder " + there + " (error " + std::to_string(error) + ")", why);
		}

		folder.Take(next);
	}

	// THE FILE, as a name only first: no reading, no device woken, a link not followed
	Handle named(openat(folder.fd, leaf.c_str(), O_PATH | O_NOFOLLOW | O_CLOEXEC));

	if (named.fd < 0)
	{
		int const error = errno;

		if (error == ENOENT)
		{
			return Refuse(VideoImportResult::NotAFile, say + "there's no file " + full, why);
		}

		return Refuse(error == EACCES ? VideoImportResult::NotAFile : VideoImportResult::CantRead, say + "Linux won't open " + full + " (error " + std::to_string(error) + ")", why);
	}

	struct stat judged = {};

	if (fstat(named.fd, &judged) != 0)
	{
		return Refuse(VideoImportResult::CantRead, say + "Linux won't say what " + full + " is", why);
	}

	if (S_ISLNK(judged.st_mode))
	{
		return Refuse(VideoImportResult::NotAFile, say + full + " is a link (a shortcut Linux follows), not " + std::string(noun) + " itself", why);
	}

	if (S_ISDIR(judged.st_mode))
	{
		return Refuse(VideoImportResult::NotAFile, say + full + " is a folder, not a file", why);
	}

	if (!S_ISREG(judged.st_mode))
	{
		return Refuse(VideoImportResult::NotAFile, say + full + " is not a file on a disk (a device, a pipe or a socket)", why);
	}

	if (judged.st_nlink != 1)
	{
		return Refuse(VideoImportResult::NotAFile, say + full + " has more than one name on the disk (a hard link), so it isn't read", why);
	}

	// only now opened for reading; O_NONBLOCK so a pipe swapped in at this moment can't hang the editor, O_NOCTTY so a terminal can't become the editor's
	Handle file(openat(folder.fd, leaf.c_str(), O_RDONLY | O_NOFOLLOW | O_NONBLOCK | O_NOCTTY | O_CLOEXEC));

	if (file.fd < 0)
	{
		int const error = errno;

		return Refuse(error == EACCES || error == ELOOP ? VideoImportResult::NotAFile : VideoImportResult::CantRead, say + "Linux won't open " + full + " (error " + std::to_string(error) + ")", why);
	}

	struct stat opened = {};

	if (fstat(file.fd, &opened) != 0 || !S_ISREG(opened.st_mode) || opened.st_nlink != 1 || opened.st_dev != judged.st_dev || opened.st_ino != judged.st_ino)
	{
		return Refuse(VideoImportResult::NotAFile, say + full + " changed while it was being opened, so it isn't read", why);
	}

	if (opened.st_size < 0)
	{
		return Refuse(VideoImportResult::CantRead, say + "Linux won't tell the size of " + full, why);
	}

	if (opened.st_size == 0)
	{
		return Refuse(VideoImportResult::Empty, say + full + " is empty", why);
	}

	if ((uint64_t)opened.st_size > mostBytes)
	{
		return Refuse(VideoImportResult::TooBig, say + leaf + " is " + std::to_string((unsigned long long)((uint64_t)opened.st_size >> 20)) + " MB; at most " +
			std::to_string((unsigned long long)(mostBytes >> 20)) + " MB is taken", why);
	}

	// read whole: no more than the size said (a file growing meanwhile is cut there), and all of it
	std::vector<uint8_t> read;

	try
	{
		read.resize((size_t)opened.st_size);
	}
	catch (std::bad_alloc const &)
	{
		return Refuse(VideoImportResult::CantRead, say + "there is not the memory to hold " + leaf + " (" + std::to_string((unsigned long long)((uint64_t)opened.st_size >> 20)) + " MB)", why);
	}

	size_t done = 0;
	size_t const total = read.size();   // the size said, already held to mostBytes above

	while (done < total)
	{
		size_t left = 0;

		// what is left to read is worked out checked (done is never past the total), and asked for in pieces of at most 16 MB
		if (!SizeSub(total, done, &left))
		{
			return Refuse(VideoImportResult::CantRead, say + "Linux gave more of " + leaf + " than it said it held", why);
		}

		size_t const ask = left > (1u << 24) ? (size_t)(1u << 24) : left;
		ssize_t const part = ::read(file.fd, read.data() + done, ask);

		if (part < 0 && errno == EINTR)
		{
			continue;
		}

		if (part <= 0)
		{
			return Refuse(VideoImportResult::CantRead, say + "Linux stopped reading " + leaf + " after " + std::to_string((unsigned long long)done) + " bytes", why);
		}

		// a read that says it gave more than was asked is not believed; the place reached is worked out checked, and never passes the total
		if ((size_t)part > ask || !SizeAdd(done, (size_t)part, &done) || done > total)
		{
			return Refuse(VideoImportResult::CantRead, say + "Linux gave more of " + leaf + " than it said it held", why);
		}
	}

	bytes->swap(read);

	if (why)
	{
		why->clear();
	}

	return VideoImportResult::Done;
}
