// windows_calls.cpp: the Windows calls the editor makes that the game's Linux stand-in (avpx/avpx/platform/linux) does not have, with what they do on Linux (declared in openinteng/platform/linux/include/editor_compat.h).
// Written 2026-12-19 for the Open Inteng Linux proof of concept. Each is one of three kinds, said beside it:
//   REAL: it does what the Windows call does, with Linux's own calls (a clock, a path, a rename).
//   WIDE: Windows' two-byte names: the editor's code is handed them, and here they are turned to UTF-8 (the editor's own file functions, piece C, will take UTF-8 from the editor itself).
//   NOT YET: says once, in plain words, that it isn't on Linux yet, and gives a failure. These are the file pickers, the colour picker and starting a program (the settings (.ini) calls are REAL now).
#include <errno.h>
#include <fcntl.h>
#include <fnmatch.h>
#include <limits.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <time.h>
#include <wchar.h>
#include <wctype.h>
#include <unistd.h>
#include <sys/stat.h>
#include <sys/syscall.h>

#include <mutex>
#include <set>
#include <string>
#include <vector>

#include <windows.h>
#include "commdlg.h"
#include "shellapi.h"
#include "editor_compat.h"
#include "checked_size.h"   // SizeSub and SizeAdd: a size or a place worked out from a file says "no" where a plain - or + would wrap round
#include "file_picker.h"   // the editor's own file picker (openinteng/modes/shared/file_picker.h), behind GetOpenFileNameW and GetSaveFileNameW

void OI_NotOnLinuxYet(const char *what)
{
	static std::set<std::string> said;

	if (said.insert(what).second)
	{
		fprintf(stderr, "Open Inteng on Linux: %s isn't on Linux yet.\n", what);
	}
}

// The number of the renameat2 system call (a rename that refuses to replace). It is not the same on every kind of machine: 316 on x86-64 but 353 on 32-bit x86
// (where 316 is vmsplice), so the system's own name for it is used, and the two known numbers only when an old header lacks that name. On any other machine
// the answer is -1, and the call then fails ("no such system call") instead of running another one.
static long RenameAt2Number()
{
#if defined(SYS_renameat2)
	return SYS_renameat2;
#elif defined(__x86_64__)
	return 316;
#elif defined(__i386__)
	return 353;
#else
	return -1;
#endif
}

// Hooks of the test (tests/linux/stand_ins_handle_test.cpp): 0 is the real thing; 1 makes renameat2 answer as a file system with no rename flags does (EINVAL: 9p, which is what WSL uses for /mnt/c, and NFS);
// 2 does that and makes hard links answer EPERM too (a disk with neither)
int OI_TestsRenameMode = 0;

// The number the rename above asks for, for the test (tests/linux/stand_ins_handle_test.cpp): it must be the system's own SYS_renameat2 on every kind of machine
long OI_TestsRenameAt2Number()
{
	return RenameAt2Number();
}

// A RENAME THAT MUST NOT REPLACE: 0 when from is now at to, which was free; else -1 with errno (EEXIST: to is taken, and nothing moved). renameat2 with RENAME_NOREPLACE does it in one step. A machine or a file system
// that has no such call or no flags for it (ENOSYS, EINVAL, ENOTSUP) gets a hard link made instead (link() never takes a name that is taken: EEXIST), the old name then taken away; and one with no hard links
// either looks at the name and then renames, which leaves one gap (a file made at that name between the look and the rename is replaced) that only a disk with neither can have.
static int RenameWithoutReplacing(const char *from, const char *to)
{
	if (OI_TestsRenameMode == 0 && syscall(RenameAt2Number(), AT_FDCWD, from, AT_FDCWD, to, 1 /* RENAME_NOREPLACE */) == 0)
	{
		return 0;
	}

	int const why = OI_TestsRenameMode == 0 ? errno : EINVAL;

	if (why != EINVAL && why != ENOSYS && why != ENOTSUP)
	{
		errno = why;
		return -1;
	}

	if (OI_TestsRenameMode == 2)
	{
		errno = EPERM;
	}
	else if (link(from, to) == 0)
	{
		if (unlink(from) != 0)
		{
			int const kept = errno;

			unlink(to);   // the name this call just made: the file keeps its own
			errno = kept;
			return -1;
		}

		return 0;
	}

	if (errno == EEXIST)
	{
		return -1;
	}

	struct stat taken;

	if (lstat(to, &taken) == 0)
	{
		errno = EEXIST;
		return -1;
	}

	if (errno != ENOENT)
	{
		return -1;
	}

	return rename(from, to);
}

// A path as the game's own file calls take it: the backslashes turned to slashes and each name spelled as the disk has it, whatever capitals the editor wrote (Windows does not mind them, Linux does).
// A name the game's finder refuses is refused here, the way its own calls refuse it (false, "access denied").
static bool Spelled(const std::string &path, std::string *into)
{
	char spelled[4096];

	if (!Posix_SpellPath(path.c_str(), spelled, sizeof spelled))
	{
		SetLastError(ERROR_ACCESS_DENIED);
		return false;
	}

	*into = spelled;
	return true;
}

// ---- REAL ----
unsigned long long GetTickCount64()
{
	timespec now = {};

	clock_gettime(CLOCK_MONOTONIC, &now);
	return (unsigned long long)now.tv_sec * 1000ULL + (unsigned long long)now.tv_nsec / 1000000ULL;
}

DWORD GetTickCount()
{
	return (DWORD)GetTickCount64();
}

void Sleep(DWORD milliseconds)
{
	usleep((useconds_t)milliseconds * 1000u);
}

DWORD GetCurrentProcessId()
{
	return (DWORD)getpid();
}

UINT GetACP()
{
	return 65001;   // UTF-8 is the code page here: names and text are UTF-8
}

void ExitProcess(UINT code)
{
	exit((int)code);
}

int GetSystemMetrics(int index)
{
	return (index == SM_CXDOUBLECLK || index == SM_CYDOUBLECLK) ? 4 : 0;   // the double click's box; Windows' other measures are the window layer's
}

short GetKeyState(int)
{
	return 0;   // no key is held: the keys are the window layer's (openinteng/platform/shared/editor_window.h), which says what is down
}

static std::string Utf8Of(const wchar_t *wide, int length = -1)
{
	if (!wide)
	{
		return std::string();
	}

	int const bytes = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, wide, length, nullptr, 0, nullptr, nullptr);

	if (bytes <= 0)
	{
		return std::string();
	}

	std::string text((size_t)bytes, '\0');

	WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, wide, length, &text[0], bytes, nullptr, nullptr);

	if (length == -1 && !text.empty() && text.back() == '\0')
	{
		text.pop_back();
	}

	return text;
}

static std::wstring WideOf(const std::string &text)
{
	int const chars = MultiByteToWideChar(CP_UTF8, 0, text.c_str(), (int)text.size(), nullptr, 0);

	if (chars <= 0)
	{
		return std::wstring();
	}

	std::wstring wide((size_t)chars, L'\0');

	MultiByteToWideChar(CP_UTF8, 0, text.c_str(), (int)text.size(), &wide[0], chars);
	return wide;
}

// The whole path of a name, from the folder the program runs in when it isn't one already; "." and ".." parts are taken out as Windows does. No link is followed (as GetFullPathName).
static std::string FullPathOf(const std::string &name)
{
	std::string path = name;

	if (path.empty() || path[0] != '/')
	{
		char here[PATH_MAX];

		path = std::string(getcwd(here, sizeof here) ? here : ".") + "/" + path;
	}

	std::string out;
	size_t at = 0;

	while (at <= path.size())
	{
		size_t end = path.find('/', at);

		if (end == std::string::npos)
		{
			end = path.size();
		}

		std::string const part = path.substr(at, end - at);

		if (part == "..")
		{
			size_t const slash = out.find_last_of('/');

			out = slash == std::string::npos ? std::string() : out.substr(0, slash);
		}
		else if (!part.empty() && part != ".")
		{
			out += "/" + part;
		}

		at = end + 1;
	}

	return out.empty() ? std::string("/") : out;
}

DWORD GetFullPathNameA(const char *name, DWORD room, char *into, char **filePart)
{
	std::string const full = FullPathOf(name ? name : "");

	if (full.size() + 1 > room)
	{
		return (DWORD)full.size() + 1;   // Windows: the room that is needed
	}

	memcpy(into, full.c_str(), full.size() + 1);

	if (filePart)
	{
		size_t const slash = full.find_last_of('/');

		*filePart = into + (slash == std::string::npos ? 0 : slash + 1);
	}

	return (DWORD)full.size();
}

// WIDE
DWORD GetFullPathNameW(const wchar_t *name, DWORD room, wchar_t *into, wchar_t **filePart)
{
	std::wstring const full = WideOf(FullPathOf(Utf8Of(name)));

	if (full.size() + 1 > room)
	{
		return (DWORD)full.size() + 1;
	}

	memcpy(into, full.c_str(), (full.size() + 1) * sizeof(wchar_t));

	if (filePart)
	{
		size_t const slash = full.find_last_of(L'/');

		*filePart = into + (slash == std::wstring::npos ? 0 : slash + 1);
	}

	return (DWORD)full.size();
}

// REAL (and WIDE): the path of an open file as the system has it, asked of the descriptor itself (/proc/self/fd), never of a name
DWORD GetFinalPathNameByHandleW(HANDLE file, wchar_t *into, DWORD room, DWORD)
{
	int const descriptor = Posix_PeekDescriptor(file);   // only looks: the HANDLE stays the caller's to use and to close
	char link[64], path[PATH_MAX];

	snprintf(link, sizeof link, "/proc/self/fd/%d", descriptor);

	ssize_t const length = descriptor >= 0 ? readlink(link, path, sizeof path - 1) : -1;

	if (length < 0)
	{
		SetLastError(ERROR_INVALID_HANDLE);
		return 0;
	}

	path[length] = 0;

	std::wstring const wide = WideOf(path);

	if (wide.size() + 1 > room)
	{
		return (DWORD)wide.size() + 1;
	}

	memcpy(into, wide.c_str(), (wide.size() + 1) * sizeof(wchar_t));
	return (DWORD)wide.size();
}

int CompareStringOrdinal(const wchar_t *first, int firstLength, const wchar_t *second, int secondLength, BOOL ignoreCase)
{
	size_t const a = firstLength < 0 ? wcslen(first) : (size_t)firstLength;
	size_t const b = secondLength < 0 ? wcslen(second) : (size_t)secondLength;
	size_t const most = a < b ? a : b;

	for (size_t i = 0; i < most; i++)
	{
		wint_t const x = ignoreCase ? towupper((wint_t)first[i]) : (wint_t)first[i];
		wint_t const y = ignoreCase ? towupper((wint_t)second[i]) : (wint_t)second[i];

		if (x != y)
		{
			return x < y ? CSTR_LESS_THAN : CSTR_GREATER_THAN;
		}
	}

	return a == b ? CSTR_EQUAL : (a < b ? CSTR_LESS_THAN : CSTR_GREATER_THAN);
}

// For a test (tests/linux/put_in_place_linux_test.cpp): called, when set, between the two moves of a replace with a backup, the place where a program that ends leaves the level in its half-way state
void (*OI_TestsBetweenReplaceMoves)() = nullptr;

// Called by GiveOldMode (below) with the new file's name, just before the file is opened to be given the old one's mode, when a test has set it: the place where a name can be swapped for a link
// after it was looked at (tests/linux/put_in_place_linux_test.cpp)
void (*OI_TestsBeforeGiveMode)(const char *replacement) = nullptr;

// All the bytes of the open file source written to the open file target, in pieces, every size worked out checked (SizeSub, SizeAdd); false when a read or a write fails or says something that can't be
static bool CopyAllBytes(int source, int target)
{
	char chunk[65536];
	ssize_t got;
	bool good = true;

	while (good && (got = read(source, chunk, sizeof chunk)) > 0)
	{
		size_t const have = (size_t)got;   // above 0 here

		if (have > sizeof chunk)
		{
			good = false;   // a read that says it gave more than the buffer holds: not trusted
			break;
		}

		for (size_t done = 0; done < have && good;)
		{
			size_t left = 0;

			// the part of the piece still to write is worked out checked (done is never past the piece); a write that says it wrote more than was left is a failure
			if (!SizeSub(have, done, &left))
			{
				good = false;
				break;
			}

			// the byte at place "done" of the piece (under "have" here: the loop asks, and "have" is not more than the buffer) and the "left" bytes from it
			ssize_t const wrote = write(target, &chunk[done], left);

			if (wrote <= 0 || (size_t)wrote > left || !SizeAdd(done, (size_t)wrote, &done))
			{
				good = false;
			}
		}
	}

	return good && got == 0;
}

// THE OLD FILE KEPT AS A COPY under holding (a name this call makes: O_EXCL, never a link followed), for the backup. The old file is opened as itself and must be the very file that was looked at (there),
// the copy is made private (0600) while it is written, flushed, and only then given the old file's mode, so it is never wider than the file it copies. 0 when made; else the error number (EEXIST: the name is
// taken, nothing was made). A copy that fails halfway is taken away again.
static int CopyOldFileAs(const char *replaced, const struct stat &there, const char *holding)
{
	int const source = open(replaced, O_RDONLY | O_NOFOLLOW | O_NONBLOCK | O_CLOEXEC);

	if (source < 0)
	{
		return errno ? errno : EIO;
	}

	struct stat now;

	if (fstat(source, &now) != 0 || !S_ISREG(now.st_mode) || now.st_dev != there.st_dev || now.st_ino != there.st_ino)
	{
		close(source);
		return EIO;
	}

	int const target = open(holding, O_WRONLY | O_CREAT | O_EXCL | O_NOFOLLOW | O_CLOEXEC, 0600);

	if (target < 0)
	{
		int const why = errno ? errno : EIO;

		close(source);
		return why;
	}

	bool good = CopyAllBytes(source, target) && fchmod(target, there.st_mode & 0777) == 0 && fsync(target) == 0;

	close(source);
	good = (close(target) == 0) && good;

	if (!good)
	{
		unlink(holding);   // the name this call just made
		return EIO;
	}

	return 0;
}

// THE NEW COPY TAKES THE OLD FILE'S MODE AT ONCE (put_in_place.h PutInPlace_MakeNewCopy calls this right after it makes "<target>.writing", before a byte is written): a settings file of mode 0600 never has its
// new bytes in a file of mode 0644, not while they are written, and not for good when the program ends first. The mode is given through the open file (never through a name that could have been swapped for a link).
// Only a plain file's mode is taken: a target that is a link, a folder or not there gives the new copy the mode it was made with. False when the mode was not given.
bool OI_NewCopyTakesModeOf(HANDLE newCopy, const char *target)
{
	int const descriptor = Posix_PeekDescriptor(newCopy);   // only looks: the HANDLE stays the caller's to use and to close
	std::string spelled;
	struct stat old, mine;

	if (descriptor < 0 || !target || !Spelled(target, &spelled) || lstat(spelled.c_str(), &old) != 0 || !S_ISREG(old.st_mode) || fstat(descriptor, &mine) != 0 || !S_ISREG(mine.st_mode))
	{
		return false;
	}

	return fchmod(descriptor, old.st_mode & 07777) == 0;
}

// THE OLD FILE'S MODE goes to the new one, as Windows' ReplaceFile merges the replaced file's attributes into the replacement (REPLACEFILE_IGNORE_MERGE_ERRORS, which the editor passes, says a failure of
// that merge is not a failure of the replace): a settings file of mode 0600 stays 0600, a level of 0664 stays so. A link has no mode of its own to give. The permission bits only: the set-user-id, set-group-id
// and sticky bits of the replaced file never go to the new one. It is given only after every refusal has been made, so that a refused replace changes nothing, the new file's mode included. The new file is
// opened as itself (never a link put there since it was looked at) and must be the very file looked at, and the mode is given through that open file. (Fixed 2026-12-20: the new file came with the
// default mode, so a private settings file became readable by others; tests/linux/put_in_place_linux_test.cpp.)
static void GiveOldMode(const char *replacement, const struct stat &there, const struct stat &fresh)
{
	if (!S_ISREG(there.st_mode))
	{
		return;
	}

	if (OI_TestsBeforeGiveMode)
	{
		OI_TestsBeforeGiveMode(replacement);
	}

	int const held = open(replacement, O_RDONLY | O_NOFOLLOW | O_NONBLOCK | O_CLOEXEC);

	if (held >= 0)
	{
		struct stat now;

		if (fstat(held, &now) == 0 && S_ISREG(now.st_mode) && now.st_dev == fresh.st_dev && now.st_ino == fresh.st_ino)
		{
			fchmod(held, there.st_mode & 0777);
		}

		close(held);
	}
}

// REAL: ReplaceFile puts the new file in the old one's place in one step (rename over it), the old one first kept as the backup when a backup is named
BOOL ReplaceFileA(const char *replacedName, const char *replacementName, const char *backupName, DWORD, void *, void *)
{
	std::string replacedSpelled, replacementSpelled, backupSpelled;

	if (!Spelled(replacedName, &replacedSpelled) || !Spelled(replacementName, &replacementSpelled) || (backupName && *backupName && !Spelled(backupName, &backupSpelled)))
	{
		return FALSE;
	}

	const char *const replaced = replacedSpelled.c_str();
	const char *const replacement = replacementSpelled.c_str();
	const char *const backup = backupName && *backupName ? backupSpelled.c_str() : nullptr;

	// What Windows' ReplaceFile does, and answers (put_in_place.h reads these numbers): the replaced file must be there, and so must the replacement; a failure before anything moved (1175) leaves both
	// names as they were. With a backup, the replaced file first moves to it, and a failure of the second move (1177) leaves the old file under the backup's name and the new one under its own.
	// Without a backup the one rename puts the new file over the old, whole or not at all, so its failure is a 1175.
	struct stat there, fresh;

	if (lstat(replaced, &there) != 0 || lstat(replacement, &fresh) != 0)
	{
		SetLastError(ERROR_FILE_NOT_FOUND);
		return FALSE;
	}

	// A FILE is replaced by a FILE, and nothing else moves. What is replaced is a plain file (or a link, whose NAME is then taken over: the file it points at is never written), what replaces it
	// is a plain file, and they are not the same file. A folder, a pipe, a device or a socket on either side is refused before anything moves (without this a folder named as the target
	// was moved to the backup's name, and the new file put in its place), and so is a file replaced by itself. 1175: both names keep what they had.
	// (Fixed 2026-12-20: a folder as the target was moved to the backup. tests/linux/put_in_place_linux_test.cpp.)
	if (!(S_ISREG(there.st_mode) || S_ISLNK(there.st_mode)) || !S_ISREG(fresh.st_mode) || (there.st_dev == fresh.st_dev && there.st_ino == fresh.st_ino))
	{
		SetLastError(ERROR_UNABLE_TO_REMOVE_REPLACED);
		return FALSE;
	}

	bool keptByLink = false;
	bool backupWas = false;

	if (!backup)
	{
		GiveOldMode(replacement, there, fresh);
	}

	if (backup)
	{
		struct stat older;

		backupWas = lstat(backup, &older) == 0;

		// The backup is not the file replaced, and not the new file, nor another name of either: a backup that is the new file would take the new bytes into the backup's name and then lose them under the
		// level's (Windows refuses these too). Nothing has moved: 1175. (Fixed 2026-12-20: tests/linux/put_in_place_linux_test.cpp.)
		if (backupWas && ((older.st_dev == there.st_dev && older.st_ino == there.st_ino) || (older.st_dev == fresh.st_dev && older.st_ino == fresh.st_ino)))
		{
			SetLastError(ERROR_UNABLE_TO_REMOVE_REPLACED);
			return FALSE;
		}

		GiveOldMode(replacement, there, fresh);   // every refusal is behind us

		// THE LEVEL'S NAME IS NEVER EMPTY, AND HAS ONE NAME. Windows' ReplaceFile moves the old file to the backup's name first and the new one into its name second, and a program that ends between the two leaves no
		// file under the level's name (both are whole, beside it). Here the old file is first COPIED to "<backup>.holding", which is moved over the backup's name in one step (an older backup replaced in that step,
		// never deleted first); then the new file is renamed over the level's name, in one step. At every moment the level's name holds a whole file, the old one or the new one, with one name (a file with two
		// names is one the editor refuses to save over). A copy that can't be made (the disk is full) gets a hard link (a second name for a moment, and the editor's save over it refused if the program ends
		// then: the lesser harm), and a disk that gives neither (nor a name for the copy to be made under) gets the two plain moves, with the window Windows has. (Closed 2026-12-20: tests/linux/put_in_place_linux_test.cpp.)
		// The first name is the same every time, so a copy a program that ended left is found again and its name taken away (only the name: a link there is never followed); a name that can't be cleared
		// (a folder is there) is not fought over: the second try is under a name made with this program's number.
		for (int attempt = 0; attempt < 2 && !keptByLink; attempt++)
		{
			std::string const holding = std::string(backup) + (attempt == 0 ? ".holding" : ".holding." + std::to_string((long)getpid()));
			int const made = S_ISREG(there.st_mode) ? CopyOldFileAs(replaced, there, holding.c_str()) : -1;

			if (made == 0 || (made != EEXIST && link(replaced, holding.c_str()) == 0))
			{
				if (rename(holding.c_str(), backup) == 0)
				{
					keptByLink = true;
				}
				else
				{
					unlink(holding.c_str());
					SetLastError(ERROR_UNABLE_TO_REMOVE_REPLACED);
					return FALSE;
				}
			}
			else if (made == EEXIST || (made == -1 && errno == EEXIST))
			{
				unlink(holding.c_str());   // a name this call makes, left by a program that ended: only the name is taken away

				if (attempt == 0)
				{
					continue;
				}

				break;
			}
			else
			{
				break;
			}
		}

		if (!keptByLink && rename(replaced, backup) != 0)
		{
			SetLastError(ERROR_UNABLE_TO_REMOVE_REPLACED);
			return FALSE;
		}
	}

	if (backup && OI_TestsBetweenReplaceMoves)
	{
		OI_TestsBetweenReplaceMoves();
	}

	if (rename(replacement, replaced) != 0)
	{
		if (keptByLink && !backupWas)
		{
			unlink(backup);   // the backup's name was made by this call and the old file never left its own: nothing moved
			SetLastError(ERROR_UNABLE_TO_REMOVE_REPLACED);
			return FALSE;
		}

		SetLastError(backup ? ERROR_UNABLE_TO_MOVE_REPLACEMENT_2 : ERROR_UNABLE_TO_REMOVE_REPLACED);
		return FALSE;
	}

	return TRUE;
}

// REAL, for the two things the editor asks of an open file: that it goes away when closed (FileDispositionInfo: the name is taken off the disk now, the open file stays usable), and that it is
// renamed (FileRenameInfo: to the new name, over an old one only when ReplaceIfExists says so; renameat2 with RENAME_NOREPLACE refuses to overwrite). FileRenameInfoEx is the same
// rename asked with a DWORD of flags in the BOOLEAN's place (Windows 10 1607; the level's save asks it first, level_file.cpp RenameHeld): replace if exists (1) and POSIX semantics (2),
// and Linux's rename IS the POSIX one (it replaces a file another program holds open), so 2 asks nothing more. A flag past those two is refused with ERROR_INVALID_PARAMETER, Windows' own
// answer for a rename it can't make that way, and the save then asks the plain rename. `size` is the bytes the caller gave: a name said to be longer than they hold is refused
BOOL SetFileInformationByHandle(HANDLE file, int what, void *info, DWORD size)
{
	int const descriptor = Posix_PeekDescriptor(file);   // only looks: the HANDLE stays the caller's to use and to close
	char link[64], path[PATH_MAX];

	snprintf(link, sizeof link, "/proc/self/fd/%d", descriptor);

	ssize_t const length = descriptor >= 0 ? readlink(link, path, sizeof path - 1) : -1;

	if (length < 0 || !info)
	{
		SetLastError(ERROR_INVALID_HANDLE);
		return FALSE;
	}

	path[length] = 0;

	// The open file is the one asked about; its name is only found by /proc, and a name can be taken by another file between that and the call. So the call is made only when the name is still
	// that very file (the same disk and file number, and no link: lstat does not follow one), and refused when it is not: never a delete or a rename of some other file.
	struct stat byName, byHandle;

	if (lstat(path, &byName) != 0 || fstat(descriptor, &byHandle) != 0 || S_ISLNK(byName.st_mode) || byName.st_dev != byHandle.st_dev || byName.st_ino != byHandle.st_ino)
	{
		SetLastError(ERROR_ACCESS_DENIED);
		return FALSE;
	}

	if (what == FileDispositionInfo)
	{
		if (((FILE_DISPOSITION_INFO *)info)->DeleteFile && unlink(path) != 0)
		{
			SetLastError(ERROR_ACCESS_DENIED);
			return FALSE;
		}

		return TRUE;
	}

	if (what == FileRenameInfo || what == FileRenameInfoEx)
	{
		FILE_RENAME_INFO const *const rename = (FILE_RENAME_INFO *)info;
		size_t const nameAt = offsetof(FILE_RENAME_INFO, FileName);
		std::string to;

		if (size < nameAt || rename->FileNameLength > size - nameAt)
		{
			SetLastError(ERROR_INVALID_PARAMETER);
			return FALSE;
		}

		bool replace = rename->ReplaceIfExists != 0;

		if (what == FileRenameInfoEx)
		{
			DWORD flags = 0;

			memcpy(&flags, info, sizeof(flags));

			if ((flags & ~(DWORD)3) != 0)
			{
				SetLastError(ERROR_INVALID_PARAMETER);
				return FALSE;
			}

			replace = (flags & 1) != 0;
		}

		if (!Spelled(Utf8Of(rename->FileName, (int)(rename->FileNameLength / sizeof(wchar_t))), &to))
		{
			return FALSE;
		}

		int const done = replace ? ::rename(path, to.c_str()) : RenameWithoutReplacing(path, to.c_str());

		if (done != 0)
		{
			SetLastError(errno == EEXIST ? ERROR_ALREADY_EXISTS : ERROR_ACCESS_DENIED);
			return FALSE;
		}

		return TRUE;
	}

	OI_NotOnLinuxYet("this kind of change to an open file");
	SetLastError(ERROR_CALL_NOT_IMPLEMENTED);
	return FALSE;
}

// WIDE: a folder's files, by the game's FindFirstFileA / FindNextFileA / FindClose (os_compat_posix.cpp), with each name turned from UTF-8 to wide
static void WideFind(WIN32_FIND_DATAA const &from, WIN32_FIND_DATAW *to)
{
	memset(to, 0, sizeof *to);
	to->dwFileAttributes = from.dwFileAttributes;
	to->ftCreationTime = from.ftCreationTime;
	to->ftLastAccessTime = from.ftLastAccessTime;
	to->ftLastWriteTime = from.ftLastWriteTime;
	to->nFileSizeHigh = from.nFileSizeHigh;
	to->nFileSizeLow = from.nFileSizeLow;

	std::wstring const name = WideOf(from.cFileName);

	wcsncpy(to->cFileName, name.c_str(), MAX_PATH - 1);
}

HANDLE FindFirstFileExW(const wchar_t *name, FINDEX_INFO_LEVELS, void *data, FINDEX_SEARCH_OPS, void *, DWORD)
{
	WIN32_FIND_DATAA found;
	HANDLE const search = FindFirstFileA(Utf8Of(name).c_str(), &found);

	if (search != INVALID_HANDLE_VALUE)
	{
		WideFind(found, (WIN32_FIND_DATAW *)data);
	}

	return search;
}

BOOL FindNextFileW(HANDLE search, WIN32_FIND_DATAW *data)
{
	WIN32_FIND_DATAA found;

	if (!FindNextFileA(search, &found))
	{
		return FALSE;
	}

	WideFind(found, data);
	return TRUE;
}

// ---- REAL: the settings (.ini) files (WritePrivateProfileStringA and the two that read) ----
// A settings file is lines of "[section]" and "key=value", names compared without regard to capitals, as Windows reads them. Read whole (at most 1 MB, exactly: a file of 1 MB is read, one byte more is not), changed in memory,
// and written new beside the old and moved over it (never written through a link: the file is opened with O_NOFOLLOW, and the new one is made with O_EXCL).
// False when the file was not read whole. *absent then says whether that was because no file has that name (the one case where the writer makes a new file).
static size_t const kIniMostBytes = 1024 * 1024;   // the most a settings file holds: a bigger one is not read, and a change that would make one is not written

static bool ReadIniFile(const char *name, std::string *text, bool *absent = nullptr)
{
	std::string spelled;

	if (absent)
	{
		*absent = false;
	}

	if (!name || !Spelled(name, &spelled))
	{
		return false;
	}

	// O_NONBLOCK: a pipe at this name would otherwise make the open wait for ever for someone to write to it; O_NOCTTY: a terminal is never taken as ours
	int const file = open(spelled.c_str(), O_RDONLY | O_NOFOLLOW | O_CLOEXEC | O_NONBLOCK | O_NOCTTY);

	if (file < 0)
	{
		if (absent)
		{
			*absent = errno == ENOENT;
		}

		return false;
	}

	// only a plain file is a settings file (not a pipe, a device or a folder)
	struct stat what = {};

	if (fstat(file, &what) != 0 || !S_ISREG(what.st_mode))
	{
		close(file);
		return false;
	}

	char chunk[8192];
	ssize_t got;
	bool whole = true;

	text->clear();

	while (whole && (got = read(file, chunk, sizeof chunk)) > 0)
	{
		size_t const have = (size_t)got;   // above 0 here, and read gives no more than the 8192 asked
		size_t room = 0;

		// what is already held, and what this piece adds, stay within the most: a piece that would pass it means the file is bigger than that, and it is not read
		if (have > sizeof chunk || !SizeSub(kIniMostBytes, text->size(), &room) || have > room)
		{
			whole = false;
			break;
		}

		text->append(chunk, have);
	}

	close(file);

	if (!whole || got != 0)
	{
		text->clear();   // never hand back part of a file
		return false;
	}

	return true;
}

static std::string Trimmed(std::string text)
{
	size_t const from = text.find_first_not_of(" \t\r");
	size_t const last = text.find_last_not_of(" \t\r");
	size_t length = 0;

	// no letter that is not a blank, or a last one before the first (cannot be): nothing is left
	if (from == std::string::npos || last == std::string::npos || !SizeSub(last, from, &length) || !SizeAdd(length, 1, &length))
	{
		return std::string();
	}

	return text.substr(from, length);
}

// The next line of the text from *at, with no new-line in it, and *at moved to the start of the line after it; false when *at is at or past the end (no line left).
// The line's end is the next "\n", or the end of the text; its length is worked out checked, and the place after it is checked not to wrap.
static bool NextLine(const std::string &text, size_t *at, std::string *line)
{
	if (*at >= text.size())
	{
		return false;
	}

	size_t end = text.find('\n', *at);
	size_t length = 0, next = 0;

	if (end == std::string::npos)
	{
		end = text.size();
	}

	if (!SizeSub(end, *at, &length) || !SizeAdd(end, 1, &next))
	{
		return false;
	}

	*line = text.substr(*at, length);
	*at = next;
	return true;
}

static bool SameName(const std::string &a, const char *b)
{
	return strcasecmp(Trimmed(a).c_str(), Trimmed(b ? b : "").c_str()) == 0;
}

// The value of key in section, or false when it isn't there. Windows takes a value wrapped in matching quotes without them.
static bool IniValue(const std::string &text, const char *section, const char *key, std::string *value)
{
	bool inSection = false;
	size_t at = 0;
	std::string raw;

	while (NextLine(text, &at, &raw))
	{
		std::string const line = Trimmed(raw);

		if (line.empty() || line[0] == ';')
		{
			continue;
		}

		if (line[0] == '[')
		{
			size_t const close = line.find(']');

			inSection = close != std::string::npos && SameName(line.substr(1, close - 1), section);
			continue;
		}

		size_t const equals = line.find('=');

		if (inSection && equals != std::string::npos && SameName(line.substr(0, equals), key))
		{
			*value = Trimmed(line.substr(equals + 1));

			if (value->size() >= 2 && (((*value)[0] == '"' && value->back() == '"') || ((*value)[0] == '\'' && value->back() == '\'')))
			{
				*value = value->substr(1, value->size() - 2);
			}

			return true;
		}
	}

	return false;
}

DWORD GetPrivateProfileStringA(const char *section, const char *key, const char *fallback, char *into, DWORD room, const char *file)
{
	if (!into || room == 0)
	{
		return 0;
	}

	std::string text, value;

	if (!(ReadIniFile(file, &text) && section && key && IniValue(text, section, key, &value)))
	{
		value = fallback ? fallback : "";
	}

	// The buffer holds room bytes; its last is for the closing 0 (room is at least 1 here: 0 was refused above). The copy is the value's own length, or what the buffer holds
	// less that 0 when the value is longer: never more than the buffer, whatever the file said.
	size_t const holds = (size_t)room - 1;
	size_t copied = value.size();

	if (copied > holds)
	{
		copied = holds;
	}

	value.copy(into, copied);   // the string's own copy of its first "copied" characters: the same bytes memcpy put there, and it adds no closing 0, so that is written below
	into[copied] = 0;
	return (DWORD)copied;
}

UINT GetPrivateProfileIntA(const char *section, const char *key, int fallback, const char *file)
{
	std::string text, value;

	if (!(ReadIniFile(file, &text) && section && key && IniValue(text, section, key, &value)) || value.empty())
	{
		return (UINT)fallback;
	}

	// The number is held to what a 32-bit value holds: from -2147483648 to 4294967295 (a negative one comes back as its unsigned value, as it always did). A number past
	// that, or past what a long long holds, is not wrapped round into another number: the fallback comes back.
	errno = 0;

	long long const number = strtoll(value.c_str(), nullptr, 10);

	if (errno == ERANGE || number < -2147483648LL || number > 4294967295LL)
	{
		return (UINT)fallback;
	}

	return (UINT)number;
}

// The words a settings line is made of, as the call is given them: a section, a key and a value are each one line's worth. A new-line in any of them would end the line it
// is written in and begin another that the caller never wrote (a value "a<new-line>[Other]<new-line>x=1" would write a section of its own into the file); a "]" in a section's
// name, a "=" in a key, or a key that begins with "[" or ";" would be read back as something else than what was written. Such words are refused, and nothing is written.
// "Begins" is as the READERS see it: both trim blanks and tabs off a line before they look at its first letter, so a key of " [x" or a tab and ";x" is refused too.
static bool IniWordsAreOneLine(const char *section, const char *key, const char *value)
{
	if (strpbrk(section, "\r\n]") != nullptr)
	{
		return false;
	}

	if (key)
	{
		std::string const first = Trimmed(key);   // what the readers see as the line's first letter

		if (strpbrk(key, "\r\n=") != nullptr || (!first.empty() && (first[0] == '[' || first[0] == ';')))
		{
			return false;
		}
	}

	return !value || strpbrk(value, "\r\n") == nullptr;
}

// The text of a settings file with ONE change made: key set to value in section (the key and the section added when they are not there), or the key taken out (value null), or the whole
// section (key null). The lines the change doesn't touch are kept byte for byte. False when the words can't be one line each (IniWordsAreOneLine), or when the result would be bigger than the reader
// reads back (kIniMostBytes): *changed is then left as it was. Nothing is read or written on the disk: the editor's settings writer on Linux (put_in_place.h) makes its change here, in memory, and
// puts the whole result in place in one step.
bool OI_IniTextChanged(const std::string &text, const char *section, const char *key, const char *value, std::string *changed)
{
	if (!section || !changed || !IniWordsAreOneLine(section, key, value))
	{
		return false;
	}

	std::string out;
	bool inSection = false, sectionSeen = false, wrote = false;
	size_t at = 0;
	std::string raw;

	auto const closeSection = [&]()
	{
		if (inSection && !wrote && key && value)
		{
			out += std::string(key) + "=" + value + "\n";   // the key was not in its section: added at the section's end
			wrote = true;
		}
	};

	while (NextLine(text, &at, &raw))
	{
		std::string const line = Trimmed(raw);

		if (!line.empty() && line[0] == '[')
		{
			closeSection();

			size_t const close = line.find(']');

			inSection = close != std::string::npos && SameName(line.substr(1, close - 1), section);
			sectionSeen = sectionSeen || inSection;

			if (inSection && !key)
			{
				continue;   // no key given: the whole section goes
			}

			out += raw + "\n";
			continue;
		}

		if (inSection && !key)
		{
			continue;
		}

		size_t const equals = line.find('=');

		if (inSection && !line.empty() && line[0] != ';' && equals != std::string::npos && SameName(line.substr(0, equals), key))
		{
			if (value)
			{
				out += std::string(key) + "=" + value + "\n";
			}

			wrote = true;   // (no value given: the key goes)
			continue;
		}

		out += raw + "\n";
	}

	closeSection();

	if (!sectionSeen && key && value)
	{
		out += std::string("[") + section + "]\n" + key + "=" + value + "\n";
	}

	// A file the reader would not read back is not made: it would leave every setting in it out of reach (kIniMostBytes: the reader's own limit)
	if (out.size() > kIniMostBytes)
	{
		return false;
	}

	*changed = out;
	return true;
}

BOOL WritePrivateProfileStringA(const char *section, const char *key, const char *value, const char *file)
{
	std::string spelled, text;

	if (!section || !file || !Spelled(file, &spelled))
	{
		return FALSE;
	}

	if (!IniWordsAreOneLine(section, key, value))
	{
		SetLastError(ERROR_INVALID_PARAMETER);
		return FALSE;
	}

	// The change is made to the whole file, so the whole file must be read first. A file that isn't there is made. A file that could not be read whole (bigger than
	// 1 MB, a read that failed, a link, a file this user may not read) is left as it is, and the call fails: written new from the part that was read, the rest of its
	// settings would be lost. (Fixed 2026-12-20: what the read said was not looked at, and such a file was written new from that part. tests/linux/stand_ins_ini_test.cpp.)
	bool absent = false;

	if (!ReadIniFile(file, &text, &absent) && !absent)
	{
		SetLastError(ERROR_ACCESS_DENIED);
		return FALSE;
	}

	// the lines again, with the one change (the same edit the editor's settings writer makes in memory on Linux: put_in_place.h)
	std::string out;

	if (!OI_IniTextChanged(text, section, key, value, &out))
	{
		SetLastError(ERROR_ACCESS_DENIED);   // a file the reader would not read back is not written (kIniMostBytes)
		return FALSE;
	}


	// The new file is made beside the old one under a name no file has: "<file>.<process number>.tmp", then ".1.tmp" and on. O_EXCL makes it
	// only when no file or link has that name, so a thing already there is never written, followed or reused. A name that is taken (a file
	// left by a run that stopped before it could tidy up, or anything else) is passed over for the next one, up to kIniTemporaryTries names;
	// the call fails only when every one of them is taken, or when the folder refuses a new file for another reason (no room, no right to write).
	// (Fixed 2026-12-20: there was one name only, so one file left under it made every later change of this file fail.
	// tests/linux/stand_ins_ini_test.cpp.)
	int const kIniTemporaryTries = 16;
	std::string temporary;
	int made = -1;

	for (int attempt = 0; attempt < kIniTemporaryTries && made < 0; attempt++)
	{
		temporary = spelled + "." + std::to_string((long long)getpid()) + (attempt == 0 ? std::string() : "." + std::to_string(attempt)) + ".tmp";
		made = open(temporary.c_str(), O_WRONLY | O_CREAT | O_EXCL | O_NOFOLLOW | O_CLOEXEC, 0644);

		if (made < 0 && errno != EEXIST)
		{
			break;   // not a taken name: another name would be refused for the same reason
		}
	}

	if (made < 0)
	{
		SetLastError(ERROR_ACCESS_DENIED);
		return FALSE;
	}

	bool good = true;

	for (size_t done = 0; done < out.size() && good;)
	{
		size_t left = 0;

		// what is left to write is worked out checked (done is never past the end); a write that says it wrote more than was left is a failure, not a step further
		if (!SizeSub(out.size(), done, &left))
		{
			good = false;
			break;
		}

		// the byte at place "done" (under the text's length here: the loop asks) and the "left" bytes from it
		ssize_t const put = write(made, &out[done], left);

		if (put <= 0 || (size_t)put > left || !SizeAdd(done, (size_t)put, &done))
		{
			good = false;
		}
	}

	good = (close(made) == 0) && good && rename(temporary.c_str(), spelled.c_str()) == 0;

	if (!good)
	{
		unlink(temporary.c_str());
		SetLastError(ERROR_ACCESS_DENIED);
	}

	return good ? TRUE : FALSE;
}

// ---- THE FILE PICKER (openinteng/modes/shared/file_picker.h): the editor's own, drawn by its dialogs and run by its frames; one file comes back, never several ----
static DWORD lastPickerError = 0;

// The endings a filter list names ("Sounds (*.wav)\0*.wav\0\0": the description, then its patterns), by the 1-based pair asked for (0: the first); none for "*.*"
static std::vector<std::string> EndingsOfTheFilter(const wchar_t *filter, DWORD pairAsked)
{
	std::vector<std::string> endings;

	if (!filter)
	{
		return endings;
	}

	DWORD pair = 1;
	size_t at = 0;
	size_t guard = 0;

	while (filter[at] != L'\0' && guard++ < 64)
	{
		std::wstring const description(filter + at);

		at += description.size() + 1;

		if (filter[at] == L'\0')
		{
			break;
		}

		std::string const patterns = Utf8Of(filter + at);

		at += wcslen(filter + at) + 1;

		if (pair++ != (pairAsked == 0 ? 1 : pairAsked))
		{
			continue;
		}

		size_t from = 0;

		while (from <= patterns.size())
		{
			size_t const semicolon = patterns.find(';', from);
			std::string token = patterns.substr(from, semicolon == std::string::npos ? std::string::npos : semicolon - from);

			if (token.size() > 2 && token.compare(0, 2, "*.") == 0 && token.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-", 2) == std::string::npos)
			{
				for (char &c : token)
				{
					c = (c >= 'A' && c <= 'Z') ? (char)(c - 'A' + 'a') : c;
				}

				endings.push_back(token.substr(1));   // ".wav"
			}
			else if (token == "*.*" || token == "*")
			{
				endings.clear();   // every file
				return endings;
			}

			if (semicolon == std::string::npos)
			{
				break;
			}

			from = semicolon + 1;
		}

		return endings;
	}

	return endings;
}

static BOOL PickWithTheEditorsOwn(OPENFILENAMEW *asked, host::FilePickerMode mode)
{
	lastPickerError = 0;

	if (!asked || asked->lStructSize < sizeof(OPENFILENAMEW) || !asked->lpstrFile || asked->nMaxFile < 4)
	{
		lastPickerError = 0x3002;   // CDERR_STRUCTSIZE-ish: a call that is not made as Windows takes it
		return FALSE;
	}

	host::FilePickerRequest request;

	request.title = asked->lpstrTitle ? Utf8Of(asked->lpstrTitle) : std::string();
	request.endings = EndingsOfTheFilter(asked->lpstrFilter, asked->nFilterIndex);
	request.mode = mode;
	request.startFolder = asked->lpstrInitialDir ? Utf8Of(asked->lpstrInitialDir) : std::string();

	if (mode == host::FilePickerMode::SaveFile)
	{
		request.startName = Utf8Of(asked->lpstrFile);
	}

	std::string picked, words;
	host::FilePickerAnswer const answer = host::FilePicker_Run(request, &picked, &words);

	if (answer != host::FilePickerAnswer::Picked)
	{
		if (answer == host::FilePickerAnswer::NoFrames)
		{
			OI_NotOnLinuxYet("the file picker (no editor frame to run it in)");
		}

		return FALSE;   // cancelled: CommDlgExtendedError says 0, as Windows does
	}

	std::wstring const wide = WideOf(picked);

	// the path, a zero, and the second zero a list of names ends with (one name here): all of it has to fit, or nothing is given
	if (wide.empty() || wide.size() + 2 > asked->nMaxFile)
	{
		lastPickerError = FNERR_BUFFERTOOSMALL;
		return FALSE;
	}

	memset(asked->lpstrFile, 0, (size_t)asked->nMaxFile * sizeof(wchar_t));
	memcpy(asked->lpstrFile, wide.c_str(), wide.size() * sizeof(wchar_t));

	size_t const slash = wide.rfind(L'/');
	size_t const dot = wide.rfind(L'.');

	asked->nFileOffset = (WORD)(slash == std::wstring::npos ? 0 : slash + 1);
	asked->nFileExtension = (WORD)(dot == std::wstring::npos || (slash != std::wstring::npos && dot < slash) ? 0 : dot + 1);
	return TRUE;
}

BOOL GetOpenFileNameW(OPENFILENAMEW *asked)
{
	return PickWithTheEditorsOwn(asked, host::FilePickerMode::OpenFile);
}

BOOL GetSaveFileNameW(OPENFILENAMEW *asked)
{
	return PickWithTheEditorsOwn(asked, host::FilePickerMode::SaveFile);
}

// ---- NOT YET ----

HINSTANCE ShellExecuteW(HWND, const wchar_t *, const wchar_t *, const wchar_t *, const wchar_t *, int)
{
	OI_NotOnLinuxYet("starting a program or opening a folder");
	return (HINSTANCE)(uintptr_t)0;   // Windows says 32 or less for a failure
}

HINSTANCE ShellExecuteA(HWND, const char *, const char *, const char *, const char *, int)
{
	OI_NotOnLinuxYet("starting a program or opening a folder");
	return (HINSTANCE)(uintptr_t)0;
}

// ---- REAL: dropped files (X11's drag and drop gives a list: editor_window_x11.cpp makes it with OI_DropMake) ----
namespace
{
	size_t const kMostDroppedNames = 256;          // platform_drop_uri.h's kDropMostLines: the window layer never gives more
	size_t const kMostDroppedLetters = 16384;      // a name longer than this (in bytes) is no name: the converter below is given an int, and no file of this computer has such a name to a plain read

	struct DropList
	{
		std::vector<std::wstring> names;
		std::string why;
	};

	// EVERY LIST THAT IS ALIVE, by its address and nothing else: a handle is looked up here and never read before it is found, so a handle that was freed (or never was one) gives nothing and no freed
	// memory is touched. Made by OI_DropMake, taken out by DragFinish.
	std::mutex dropMutex;
	std::set<const void *> liveDrops;

	DropList *ListOf(HDROP drop)
	{
		std::lock_guard<std::mutex> hold(dropMutex);

		return drop != nullptr && liveDrops.count(drop) != 0 ? static_cast<DropList *>(drop) : nullptr;
	}
}

HDROP OI_DropMake(const char *names, size_t bytes, const char *why)
{
	DropList *const list = new (std::nothrow) DropList();

	if (list == nullptr)
	{
		return nullptr;
	}

	if (why != nullptr)
	{
		list->why = why;
	}

	size_t at = 0;

	while (names != nullptr && at < bytes && list->names.size() < kMostDroppedNames)
	{
		size_t end = at;

		while (end < bytes && names[end] != '\n')
		{
			end++;
		}

		// A NAME IS AN EMPTY PLACE (refused later with the others) when it is longer than a name can be, has a zero inside (the look at it and its ending would read different names), or is not
		// UTF-8; the length given to the converter is an int, so no length over kMostDroppedLetters ever reaches it
		bool usable = end > at && end - at <= kMostDroppedLetters && memchr(names + at, '\0', end - at) == nullptr;
		int const chars = usable ? MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, names + at, (int)(end - at), nullptr, 0) : 0;
		std::wstring wide((size_t)(chars > 0 ? chars : 0), L'\0');

		if (chars > 0)
		{
			MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, names + at, (int)(end - at), &wide[0], chars);
		}

		list->names.push_back(wide);
		at = end + 1;
	}

	{
		std::lock_guard<std::mutex> hold(dropMutex);

		liveDrops.insert(list);
	}

	return list;
}

bool OI_DropIsLive(HDROP drop)
{
	return ListOf(drop) != nullptr;
}

const char *OI_DropWhy(HDROP drop)
{
	DropList const *const list = ListOf(drop);

	return list != nullptr ? list->why.c_str() : "";
}

UINT DragQueryFileW(HDROP drop, UINT index, wchar_t *into, UINT room)
{
	DropList const *const list = ListOf(drop);

	if (list == nullptr)
	{
		return 0;
	}

	if (index == 0xFFFFFFFFu)
	{
		return (UINT)list->names.size();   // as Windows: how many files
	}

	if (index >= list->names.size())
	{
		return 0;
	}

	std::wstring const &name = list->names[index];

	if (into == nullptr)
	{
		return (UINT)name.size();   // as Windows: the length, without the end
	}

	if (room == 0)
	{
		return 0;
	}

	size_t const copied = name.size() < (size_t)room - 1 ? name.size() : (size_t)room - 1;

	wmemcpy(into, name.data(), copied);
	into[copied] = L'\0';
	return (UINT)copied;
}

void DragFinish(HDROP drop)
{
	DropList *list = nullptr;

	{
		std::lock_guard<std::mutex> hold(dropMutex);

		if (drop != nullptr && liveDrops.erase(drop) != 0)
		{
			list = static_cast<DropList *>(drop);
		}
	}

	delete list;   // (nothing for a handle that was freed already, or never was one)
}

void DragAcceptFiles(HWND, BOOL)
{
}

// ---- REAL: the small calls the editor makes on files, folders, time and memory ----
BOOL QueryPerformanceCounter(LARGE_INTEGER *count)
{
	timespec now = {};

	clock_gettime(CLOCK_MONOTONIC, &now);
	count->QuadPart = (long long)now.tv_sec * 1000000000LL + now.tv_nsec;   // nanoseconds: the frequency says so
	return TRUE;
}

BOOL QueryPerformanceFrequency(LARGE_INTEGER *frequency)
{
	frequency->QuadPart = 1000000000LL;
	return TRUE;
}

HANDLE GetStdHandle(DWORD which)
{
	return Posix_HandleOfDescriptor(which == STD_INPUT_HANDLE ? 0 : (which == STD_OUTPUT_HANDLE ? 1 : 2));
}

HANDLE GetProcessHeap()
{
	return (HANDLE)1;   // the one heap there is: the C library's
}

void *HeapAlloc(HANDLE, DWORD flags, size_t bytes)
{
	return (flags & HEAP_ZERO_MEMORY) ? calloc(1, bytes) : malloc(bytes);
}

BOOL HeapFree(HANDLE, DWORD, void *memory)
{
	free(memory);
	return TRUE;
}

// REAL for the two things the editor asks of an open file's identity: which file it is (FileIdInfo: the disk and the file's number) and its attributes' tag (FileAttributeTagInfo: no reparse tag here)
BOOL GetFileInformationByHandleEx(HANDLE file, FILE_INFO_BY_HANDLE_CLASS what, void *info, DWORD size)
{
	int const descriptor = Posix_PeekDescriptor(file);   // only looks: the HANDLE stays the caller's to use and to close
	struct stat now;

	if (descriptor < 0 || fstat(descriptor, &now) != 0 || !info)
	{
		SetLastError(ERROR_INVALID_HANDLE);
		return FALSE;
	}

	if (what == FileIdInfo && size >= sizeof(FILE_ID_INFO))
	{
		FILE_ID_INFO *const id = (FILE_ID_INFO *)info;

		memset(id, 0, sizeof *id);
		id->VolumeSerialNumber = (unsigned long long)now.st_dev;
		memcpy(id->FileId, &now.st_ino, sizeof now.st_ino < sizeof id->FileId ? sizeof now.st_ino : sizeof id->FileId);
		return TRUE;
	}

	OI_NotOnLinuxYet("this kind of question about an open file");
	SetLastError(ERROR_NOT_SUPPORTED);
	return FALSE;
}

static BOOL CopyTheFile(const std::string &fromName, const std::string &toName, BOOL failIfExists)
{
	std::string from, to;

	if (!Spelled(fromName, &from) || !Spelled(toName, &to))
	{
		return FALSE;
	}

	// The source is opened with O_NONBLOCK (a pipe at that name would otherwise make the open wait for ever for someone to write to it) and O_NOCTTY, and must be a PLAIN FILE once it is open: a
	// pipe, a device (a link to /dev/zero gives bytes without end), a folder or a socket is refused. (A link to a plain file is followed, as Windows' CopyFile follows one.) The editor copies a level
	// named on its command line, so the source can be anything a hostile folder holds. (Fixed 2026-12-20: tests/linux/stand_ins_copy_test.cpp.)
	int const source = open(from.c_str(), O_RDONLY | O_CLOEXEC | O_NONBLOCK | O_NOCTTY);

	if (source < 0)
	{
		SetLastError(ERROR_FILE_NOT_FOUND);
		return FALSE;
	}

	struct stat sourceKind;

	if (fstat(source, &sourceKind) != 0 || !S_ISREG(sourceKind.st_mode))
	{
		close(source);
		SetLastError(ERROR_ACCESS_DENIED);
		return FALSE;
	}

	// The target is opened WITHOUT emptying it, so that it can first be told apart from the source. A copy of a file onto itself is refused,
	// as Windows' CopyFile refuses it (ERROR_SHARING_VIOLATION, measured on Windows 11 on 2026-12-20): emptied first, the one file would be
	// lost before it was read. "Itself" is the same file on the disk (the same device and inode) by any path: the same name, a link, a second
	// name of the file, a linked folder. The two compared are the very files opened, so nothing can swap a file in between the look and the copy.
	// (Fixed 2026-12-20: the target was opened with O_TRUNC, which emptied it at once. tests/linux/stand_ins_copy_test.cpp.)
	// A file this call MAKES is taken away again when the copy fails halfway (never a half file left under a name that looked like a copy); a file that was there already is only written into
	int target = open(to.c_str(), O_WRONLY | O_CREAT | O_EXCL | O_CLOEXEC, 0644);
	bool const made = target >= 0;

	if (target < 0 && errno == EEXIST && !failIfExists)
	{
		target = open(to.c_str(), O_WRONLY | O_CLOEXEC);   // a link there is followed, as Windows' CopyFile follows one (the same-file check below sees where it leads)
	}

	if (target < 0)
	{
		close(source);
		SetLastError(errno == EEXIST ? ERROR_FILE_EXISTS : ERROR_ACCESS_DENIED);
		return FALSE;
	}

	struct stat sourceIs, targetIs;
	bool const told = fstat(source, &sourceIs) == 0 && fstat(target, &targetIs) == 0;
	bool const itself = told && sourceIs.st_dev == targetIs.st_dev && sourceIs.st_ino == targetIs.st_ino;

	if (!told || itself || ftruncate(target, 0) != 0)
	{
		close(source);
		close(target);
		SetLastError(itself ? ERROR_SHARING_VIOLATION : ERROR_ACCESS_DENIED);
		return FALSE;
	}

	bool good = CopyAllBytes(source, target);
	close(source);
	good = (close(target) == 0) && good;

	if (!good && made)
	{
		unlink(to.c_str());   // the name this call made: a half copy is never left under it
	}

	SetLastError(good ? 0 : ERROR_ACCESS_DENIED);
	return good ? TRUE : FALSE;
}

// CopyFileA on Linux (editor_compat.h sends the editor's CopyFileA calls here, and says why the name is its own)
BOOL EditorStandIn_CopyFileA(const char *from, const char *to, BOOL failIfExists)
{
	return CopyTheFile(from, to, failIfExists);
}

// CopyFileW on Linux, the same way
BOOL EditorStandIn_CopyFileW(const wchar_t *from, const wchar_t *to, BOOL failIfExists)
{
	return CopyTheFile(Utf8Of(from), Utf8Of(to), failIfExists);
}

BOOL SetFileAttributesW(const wchar_t *, DWORD)
{
	return TRUE;   // the attributes Windows keeps (read only, hidden) have no twin here: nothing is changed, and nothing refused
}

BOOL RemoveDirectoryA(const char *name)
{
	std::string spelled;

	return Spelled(name, &spelled) && rmdir(spelled.c_str()) == 0 ? TRUE : FALSE;
}

BOOL RemoveDirectoryW(const wchar_t *name)
{
	std::string spelled;

	return Spelled(Utf8Of(name), &spelled) && rmdir(spelled.c_str()) == 0 ? TRUE : FALSE;
}

BOOL SetCurrentDirectoryA(const char *name)
{
	std::string spelled;

	return Spelled(name, &spelled) && chdir(spelled.c_str()) == 0 ? TRUE : FALSE;
}

DWORD GetTempPathA(DWORD room, char *into)
{
	char const *const folder = "/tmp/";

	if (strlen(folder) + 1 > room)
	{
		return (DWORD)strlen(folder) + 1;
	}

	strcpy(into, folder);
	return (DWORD)strlen(folder);
}

DWORD GetTempPathW(DWORD room, wchar_t *into)
{
	wchar_t const *const folder = L"/tmp/";

	if (wcslen(folder) + 1 > room)
	{
		return (DWORD)wcslen(folder) + 1;
	}

	wcscpy(into, folder);
	return (DWORD)wcslen(folder);
}

// The player's Documents folder: ~/Documents when it is there, else the home folder (the proof of concept's answer; where a player's maps live on Linux is a question of the plan, section 4 I)
HRESULT SHGetFolderPathA(HWND, int, HANDLE, DWORD, char *into)
{
	char const *const home = getenv("HOME");
	std::string folder = home ? home : "/tmp";
	struct stat now;

	if (stat((folder + "/Documents").c_str(), &now) == 0 && S_ISDIR(now.st_mode))
	{
		folder += "/Documents";
	}

	strncpy(into, folder.c_str(), MAX_PATH - 1);
	into[MAX_PATH - 1] = 0;
	return 0;   // S_OK
}

HANDLE FindFirstFileW(const wchar_t *name, WIN32_FIND_DATAW *data)
{
	return FindFirstFileExW(name, FindExInfoStandard, data, FindExSearchNameMatch, nullptr, 0);
}

UINT GetDriveTypeA(const char *)
{
	return DRIVE_FIXED;   // no drive letters here: every folder is on a fixed disk, as far as the editor asks
}

UINT GetDriveTypeW(const wchar_t *)
{
	return DRIVE_FIXED;
}

int CompareStringA(DWORD, DWORD flags, const char *first, int firstLength, const char *second, int secondLength)
{
	std::string const a = firstLength < 0 ? std::string(first) : std::string(first, (size_t)firstLength);
	std::string const b = secondLength < 0 ? std::string(second) : std::string(second, (size_t)secondLength);
	int const order = (flags & NORM_IGNORECASE) ? strcasecmp(a.c_str(), b.c_str()) : strcmp(a.c_str(), b.c_str());

	return order < 0 ? CSTR_LESS_THAN : (order > 0 ? CSTR_GREATER_THAN : CSTR_EQUAL);
}

DWORD QueryDosDeviceW(const wchar_t *, wchar_t *, DWORD)
{
	OI_NotOnLinuxYet("asking for a drive's device name");
	return 0;
}

DWORD CharUpperBuffW(wchar_t *text, DWORD length)
{
	for (DWORD i = 0; i < length; i++)
	{
		text[i] = (wchar_t)towupper((wint_t)text[i]);
	}

	return length;
}

BOOL AreFileApisANSI()
{
	return TRUE;   // the file names the "A" calls take are UTF-8 here
}

DWORD CommDlgExtendedError()
{
	return lastPickerError;   // 0 for a pick that was cancelled; FNERR_BUFFERTOOSMALL when the path did not fit the caller's room
}
