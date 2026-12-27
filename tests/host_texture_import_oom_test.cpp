// Written 2026-12-14 for the AvP port.
// Import texture running out of memory just after the level has taken the new texture. The level must then still name a file that is there, and
// the editor must not say nothing was imported. TEST ONLY: this program's own operator new refuses one request; the editor's code is as it is.
//
// USE: host_texture_import_oom_test.exe <a stock level .rif> <a scratch folder>. The level is only read. Everything written goes in the scratch
// folder.
//
// Two imports into the same open level:
//  1. the control: the first memory request inside Import texture is refused, before the level is touched. It shows the refusal reaches the code;
//  2. the case: the first memory request after the level has taken the texture (its Generation has moved) is refused.

#include <windows.h>

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <new>
#include <string>
#include <vector>

#include "bitmap_add.h"    // model::BitmapList_Entries: the names the level lists
#include "chunk.hpp"
#include "given_paths.h"   // the level and the scratch folder from the command line, made whole and checked
#include "level_file.h"
#include "mishchnk.hpp"
#include "texture_import.h"
#include "FastFile.h"
#include "RimLoader.h"

using namespace host;

// ---- the refusal: one request, while armed
static bool armed = false;
static bool onlyAfterTheSwap = false;              // refuse only once the watched level's Generation has moved
static OpenLevelFile const *watched = nullptr;
static unsigned generationBefore = 0;
static int refusals = 0;

void *operator new(size_t bytes)
{
	if (armed && refusals == 0 && (!onlyAfterTheSwap || (unsigned)watched->Identity().swap != generationBefore))
	{
		refusals++;
		throw std::bad_alloc();
	}

	void *const memory = malloc(bytes ? bytes : 1);

	if (!memory)
	{
		throw std::bad_alloc();
	}

	return memory;
}

// Every delete below gives its block back here, the one place that frees.
static void GiveBack(void *memory) noexcept { free(memory); }

void *operator new[](size_t bytes) { return operator new(bytes); }
void operator delete(void *memory) noexcept { GiveBack(memory); }
void operator delete[](void *memory) noexcept { GiveBack(memory); }
void operator delete(void *memory, size_t) noexcept { GiveBack(memory); }
void operator delete[](void *memory, size_t) noexcept { GiveBack(memory); }

static int checksDone = 0;
static int checksFailed = 0;

static void Check(bool good, std::string const &what)
{
	printf("  %s  %s\n", good ? "ok" : "FAILED", what.c_str());
	checksDone++;

	if (!good)
	{
		checksFailed++;
	}
}

// ---- Stand-ins for the parts of the game the chunk code calls (as host_texture_import_test's)
HANDLE avp_CreateFile(const char *name, DWORD access, DWORD share, LPSECURITY_ATTRIBUTES security, DWORD creation, DWORD flags, HANDLE model)
{
	return CreateFileA(name, access, share, security, creation, flags, model);
}

DWORD avp_GetFileAttributes(const char *name)
{
	return GetFileAttributesA(name);
}

void avp_MessageBox(const char *message, int)
{
	printf("  the game's code says: %s\n", message ? message : "");
}

void avp_exit(int code)
{
	printf("  FAILED  the game's code stopped the program (code %d)\n", code);
	exit(code ? code : 1);
}

void LogErrorStringC(const char *)
{
}

void Sound_ForgetAddressesInside(const void *, size_t)
{
}

FastFileHandle *FF_Find(const std::string &)
{
	return 0;
}

const std::string &FF_GetFastFileName(int32_t)
{
	static std::string const none;
	return none;
}

namespace Util
{
	void FtoBslash(std::string &text)
	{
		for (char &letter : text)
		{
			letter = letter == '/' ? '\\' : letter;
		}
	}
}

// ---- the picture: a 24-bit .bmp, red on the left and blue on the right
static void Put(std::vector<uint8_t> *to, uint32_t value, int bytes)
{
	for (int i = 0; i < bytes; i++)
	{
		to->push_back((uint8_t)(value >> (8 * i)));
	}
}

static bool WriteHalves(std::string const &path)
{
	uint32_t const width = 64, height = 32, row = (width * 3 + 3) & ~3u;
	std::vector<uint8_t> bmp = { 'B', 'M' };

	Put(&bmp, 54 + row * height, 4);
	Put(&bmp, 0, 4);
	Put(&bmp, 54, 4);
	Put(&bmp, 40, 4);
	Put(&bmp, width, 4);
	Put(&bmp, height, 4);
	Put(&bmp, 1, 2);
	Put(&bmp, 24, 2);
	Put(&bmp, 0, 4);
	Put(&bmp, row * height, 4);
	Put(&bmp, 2835, 4);
	Put(&bmp, 2835, 4);
	Put(&bmp, 0, 4);
	Put(&bmp, 0, 4);

	for (uint32_t y = 0; y < height; y++)
	{
		for (uint32_t x = 0; x < width; x++)
		{
			bmp.push_back(x < width / 2 ? 0 : 255);   // blue
			bmp.push_back(0);                         // green
			bmp.push_back(x < width / 2 ? 255 : 0);   // red
		}

		for (uint32_t pad = width * 3; pad < row; pad++)
		{
			bmp.push_back(0);
		}
	}

	FILE *file = fopen(path.c_str(), "wb");

	if (!file)
	{
		return false;
	}

	bool const written = fwrite(bmp.data(), 1, bmp.size(), file) == bmp.size();

	return fclose(file) == 0 && written;
}

static bool LevelNames(OpenLevelFile &level, std::string const &name)
{
	std::vector<char> image;
	std::vector<model::BitmapListEntry> entries;

	if (!level.BuildLevel(image) || !model::BitmapList_Entries(image, &entries))
	{
		return false;
	}

	for (model::BitmapListEntry const &entry : entries)
	{
		if (_stricmp(entry.name.c_str(), name.c_str()) == 0)
		{
			return true;
		}
	}

	return false;
}

int main(int argc, char **argv)
{
	setvbuf(stdout, NULL, _IONBF, 0);

	std::string levelPath, levelName, scratch;

	if (argc < 3 || !GivenFile(argv[1], ".rif", &levelPath, &levelName) || !GivenScratchFolder(argv[2], &scratch))
	{
		printf("  FAILED  give a stock level (a .rif file that is there) and a scratch folder: nothing was tested\n");
		return 1;
	}

	std::string const data = scratch + "\\game-" + std::to_string(GetCurrentProcessId());
	std::string const picture = scratch + "\\halves-" + std::to_string(GetCurrentProcessId()) + ".bmp";
	OpenLevelFile level;

	Check(CreateDirectoryA(data.c_str(), nullptr) && WriteHalves(picture) && level.Open(levelPath.c_str()) == LevelOpenResult::Opened,
		"the game folder is made, the picture written and the stock level opened: " + levelPath);

	TextureImportChoice choice;

	choice.picture = std::wstring(picture.begin(), picture.end());
	choice.side = 128;
	choice.mode = model::ImageFitMode::Fit;
	watched = &level;

	// ---- 1. the control
	{
		std::string const file = data + "\\graphics\\Custom\\" + levelName + "\\OomControl.RIM";
		TextureImportDone done;
		std::string why;

		choice.name = "OomControl";
		generationBefore = (unsigned)level.Identity().swap;
		onlyAfterTheSwap = false;
		refusals = 0;
		armed = true;

		TextureImportResult const result = TextureImport_Make(&level, levelPath, data, choice, &done, &why);

		armed = false;
		Check(refusals == 1 && result != TextureImportResult::Imported && (unsigned)level.Identity().swap == generationBefore,
			"control: the first request refused: not imported, the level as it was (" + why + ")");
		Check(GetFileAttributesA(file.c_str()) == INVALID_FILE_ATTRIBUTES, "control: no file is left");
	}

	// ---- 2. the case
	{
		std::string const entry = "Custom\\" + levelName + "\\OomAfter.RIM";
		std::string const file = data + "\\graphics\\" + entry;
		TextureImportDone done;
		std::string why;

		choice.name = "OomAfter";
		generationBefore = (unsigned)level.Identity().swap;
		onlyAfterTheSwap = true;
		refusals = 0;
		armed = true;

		TextureImportResult const result = TextureImport_Make(&level, levelPath, data, choice, &done, &why);

		armed = false;
		printf("  memory asked for after the level took the texture: %s\n", refusals ? "yes, and it was refused" : "none");

		bool const taken = (unsigned)level.Identity().swap != generationBefore;
		bool const named = LevelNames(level, entry);

		Check(taken && named, "the level took the new texture and names " + entry);
		Check(!named || GetFileAttributesA(file.c_str()) != INVALID_FILE_ATTRIBUTES, "the file the level names is there");
		Check(!named || result == TextureImportResult::Imported,
			std::string("what it says is true: ") + TextureImportResultWords(result) + (why.empty() ? std::string() : " (" + why + ")"));

		DeleteFileA(file.c_str());
	}

	// ---- the test's own files go
	DeleteFileA(picture.c_str());
	RemoveDirectoryA((data + "\\graphics\\Custom\\" + levelName).c_str());
	RemoveDirectoryA((data + "\\graphics\\Custom").c_str());
	RemoveDirectoryA((data + "\\graphics").c_str());
	RemoveDirectoryA(data.c_str());

	printf("%d checks, %d failed\n", checksDone, checksFailed);
	return checksFailed == 0 ? 0 : 1;
}
