// read_plain_file_test.cpp: the test of the Linux editor's one file reader, VideoImport_ReadPlainFile (openinteng/platform/linux/stand-ins/read_plain_file.cpp). Written 2026-12-20 for the
// Open Inteng Linux stand-ins. It is a program of its own and opens no window: CMakeLists.txt builds it with the editor, and "ctest --test-dir <build folder>" runs it.
// It works in a new folder that it makes inside the folder it runs in, and it takes that folder away at the end.
//
// WHAT IT CHECKS. The file is hostile input: its size is held to the most asked for (a file of exactly that is read, one byte more is refused before a byte is read), and the
// reading goes on in pieces of at most 16 MB, so a file over two pieces is the proof that the places reached add up (the markers written at the edges of the pieces come back
// where they were). A file that is empty, a link, a folder, a pipe or a second name of another file is refused, and a most of 0 or over the longest is a bad call.
#include <errno.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>

#include <string>
#include <vector>

#include "video_import.h"

static int checksRun = 0, checksFailed = 0;

static void ReadTest_Check(bool holds, const char *what)
{
	checksRun++;

	if (holds)
	{
		printf("  ok %s\n", what);
	}
	else
	{
		checksFailed++;
		printf("  FAILED %s\n", what);
	}
}

static std::wstring Wide(const std::string &text)
{
	return std::wstring(text.begin(), text.end());   // the names here are plain letters
}

// A file of `size` bytes (a hole, so a big one costs no disk), with the given letters written at the given places
static bool MakeFile(const std::string &name, uint64_t size, const std::vector<std::pair<uint64_t, char>> &marks)
{
	int const file = open(name.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0644);

	if (file < 0)
	{
		return false;
	}

	bool good = ftruncate(file, (off_t)size) == 0;

	for (auto const &mark : marks)
	{
		good = good && pwrite(file, &mark.second, 1, (off_t)mark.first) == 1;
	}

	return (close(file) == 0) && good;
}

using host::VideoImportResult;

static VideoImportResult Read(const std::string &name, std::vector<uint8_t> *bytes, std::string *why, uint64_t most)
{
	return host::VideoImport_ReadPlainFile(Wide(name), bytes, why, most, "Test read", "the file");
}

int main()
{
	char folderMade[] = "read_plain_file_test.XXXXXX";

	if (!mkdtemp(folderMade))
	{
		printf("  FAILED no folder to work in: %s\n", strerror(errno));
		printf("checks 1; failed 1\n");
		return 1;
	}

	char here[4096];

	if (!getcwd(here, sizeof here))
	{
		printf("  FAILED no folder name\n");
		return 1;
	}

	std::string const folder = std::string(here) + "/" + folderMade + "/";
	std::vector<uint8_t> bytes;
	std::string why;

	// 1. A small file, read whole
	{
		std::string const name = folder + "small.bin";

		MakeFile(name, 10, {{0, 'a'}, {9, 'z'}});
		VideoImportResult const result = Read(name, &bytes, &why, 1000);

		ReadTest_Check(result == VideoImportResult::Done && bytes.size() == 10 && bytes[0] == 'a' && bytes[9] == 'z', "a small file: read whole");
		unlink(name.c_str());
	}

	// 2. The most: a file of exactly that is read, one byte more is refused as too big
	{
		std::string const name = folder + "limit.bin";

		MakeFile(name, 1000, {{999, 'e'}});
		ReadTest_Check(Read(name, &bytes, &why, 1000) == VideoImportResult::Done && bytes.size() == 1000 && bytes[999] == 'e', "a file of exactly the most: read whole");
		unlink(name.c_str());

		MakeFile(name, 1001, {});
		bytes.assign(3, 7);
		ReadTest_Check(Read(name, &bytes, &why, 1000) == VideoImportResult::TooBig, "a file one byte over the most: refused as too big");
		ReadTest_Check(bytes.size() == 3, "a file one byte over the most: nothing is handed back");
		unlink(name.c_str());
	}

	// 3. A file over two pieces of 16 MB: the letters at the edges of the pieces come back where they were
	{
		std::string const name = folder + "pieces.bin";
		uint64_t const piece = 16ull * 1024 * 1024;
		uint64_t const size = 2 * piece + 12345;

		MakeFile(name, size, {{0, 'a'}, {piece - 1, 'b'}, {piece, 'c'}, {2 * piece - 1, 'd'}, {2 * piece, 'e'}, {size - 1, 'f'}});
		VideoImportResult const result = Read(name, &bytes, &why, 64ull * 1024 * 1024);

		ReadTest_Check(result == VideoImportResult::Done && bytes.size() == size, "a file over two 16 MB pieces: read whole");
		ReadTest_Check(bytes.size() == size && bytes[0] == 'a' && bytes[piece - 1] == 'b' && bytes[piece] == 'c' && bytes[2 * piece - 1] == 'd' && bytes[2 * piece] == 'e' && bytes[size - 1] == 'f',
			"a file over two 16 MB pieces: the letters at the edges of the pieces are where they were");
		unlink(name.c_str());
	}

	// 4. A huge file (2 GB and one byte, a hole): refused before it is read; no memory is asked for it
	{
		std::string const name = folder + "huge.bin";
		uint64_t const longest = host::kVideoImportLongestBytes;

		MakeFile(name, longest + 1, {});
		ReadTest_Check(Read(name, &bytes, &why, longest) == VideoImportResult::TooBig, "a file of 2 GB and one byte, the most asked 2 GB: refused as too big");
		unlink(name.c_str());
	}

	// 5. The call itself: a most of 0 or over the longest is a bad call
	{
		std::string const name = folder + "small.bin";

		MakeFile(name, 10, {});
		ReadTest_Check(Read(name, &bytes, &why, 0) == VideoImportResult::BadCall, "a most of 0: a bad call");
		ReadTest_Check(Read(name, &bytes, &why, host::kVideoImportLongestBytes + 1) == VideoImportResult::BadCall, "a most over the longest: a bad call");
		ReadTest_Check(Read(name, &bytes, &why, ~(uint64_t)0) == VideoImportResult::BadCall, "the biggest number as the most: a bad call");
		ReadTest_Check(host::VideoImport_ReadPlainFile(Wide(name), nullptr, &why, 1000, "Test read", "the file") == VideoImportResult::BadCall, "no place for the bytes: a bad call");
		unlink(name.c_str());
	}

	// 6. What is not a plain file with one name
	{
		std::string const empty = folder + "empty.bin", target = folder + "target.bin", link = folder + "link.bin", second = folder + "second.bin", dir = folder + "folder.d", pipe = folder + "pipe.fifo";

		MakeFile(empty, 0, {});
		ReadTest_Check(Read(empty, &bytes, &why, 1000) == VideoImportResult::Empty, "an empty file: refused as empty");

		MakeFile(target, 10, {});
		ReadTest_Check(symlink("target.bin", link.c_str()) == 0 && Read(link, &bytes, &why, 1000) == VideoImportResult::NotAFile, "a link: refused, not followed");
		ReadTest_Check(::link(target.c_str(), second.c_str()) == 0 && Read(target, &bytes, &why, 1000) == VideoImportResult::NotAFile, "a file with a second name: refused");
		ReadTest_Check(mkdir(dir.c_str(), 0755) == 0 && Read(dir, &bytes, &why, 1000) == VideoImportResult::NotAFile, "a folder: refused");
		ReadTest_Check(mkfifo(pipe.c_str(), 0644) == 0 && Read(pipe, &bytes, &why, 1000) == VideoImportResult::NotAFile, "a pipe: refused (and the read did not hang)");
		ReadTest_Check(Read(folder + "missing.bin", &bytes, &why, 1000) == VideoImportResult::NotAFile, "a file that is not there: refused");

		unlink(second.c_str());
		unlink(link.c_str());
		unlink(target.c_str());
		unlink(empty.c_str());
		unlink(pipe.c_str());
		rmdir(dir.c_str());
	}

	rmdir(folder.c_str());
	printf("checks %d; failed %d\n", checksRun, checksFailed);
	return checksFailed == 0 ? 0 : 1;
}
