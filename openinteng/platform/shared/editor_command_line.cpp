// See editor_command_line.h. Written 2026-12-19 for AVP_OpenInteng (the beta.0 plan, piece C: the editor off Windows). AVP_OpenInteng's
// own code: see License.txt, "AVP_OpenInteng's own code".

#include "editor_command_line.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <windows.h>
#include <shellapi.h>   // CommandLineToArgvW
#endif

bool EditorCommandLine_WordFromUtf8(char const *word, wchar_t *out, unsigned long outRoom)
{
	unsigned char const *at = (unsigned char const *)word;
	unsigned long written = 0;

	while (*at)
	{
		uint32_t letter = 0;
		int more = 0;
		uint32_t least = 0;

		if (*at < 0x80)
		{
			letter = *at;
		}
		else if ((*at & 0xE0) == 0xC0)
		{
			letter = *at & 0x1F;
			more = 1;
			least = 0x80;
		}
		else if ((*at & 0xF0) == 0xE0)
		{
			letter = *at & 0x0F;
			more = 2;
			least = 0x800;
		}
		else if ((*at & 0xF8) == 0xF0)
		{
			letter = *at & 0x07;
			more = 3;
			least = 0x10000;
		}
		else
		{
			return false;   // a byte that starts no letter
		}

		at++;

		for (int i = 0; i < more; i++, at++)
		{
			if ((*at & 0xC0) != 0x80)
			{
				return false;   // the letter ends too soon (the word's end included)
			}

			letter = (letter << 6) | (*at & 0x3F);
		}

		if (letter < least || letter > 0x10FFFF || (letter >= 0xD800 && letter <= 0xDFFF))
		{
			return false;   // written longer than it needs, past Unicode's end, or a surrogate's number
		}

		// a wide letter is 4 bytes on Linux; Windows' 2-byte wide text never comes this way (it reads its own command line)
		if (sizeof(wchar_t) < 4 && letter > 0xFFFF)
		{
			return false;
		}

		if (written + 1 >= outRoom)
		{
			return false;
		}

		out[written++] = (wchar_t)letter;
	}

	if (outRoom == 0)
	{
		return false;
	}

	out[written] = 0;
	return true;
}

#ifdef _WIN32

wchar_t **EditorCommandLine_Read(int, char **, int *count)
{
	// The command line as the wide text Windows keeps for it; Windows gives the list back in memory of its own (LocalFree frees it)
	return CommandLineToArgvW(GetCommandLineW(), count);
}

void EditorCommandLine_Free(wchar_t **words)
{
	if (words)
	{
		LocalFree(words);
	}
}

#else

// One block: the list of words (and a null after the last), then the words' letters, so one free frees it all, as Windows' LocalFree does
wchar_t **EditorCommandLine_Read(int argc, char **argv, int *count)
{
	*count = 0;

	if (argc < 1 || argv == nullptr)
	{
		return nullptr;
	}

	// A wide word has at most as many letters as its UTF-8 has bytes. The most a command line holds on Linux is far below these sizes; a
	// size that would wrap round is refused.
	size_t letters = 0;

	for (int i = 0; i < argc; i++)
	{
		if (argv[i] == nullptr)
		{
			return nullptr;
		}

		size_t const bytes = strlen(argv[i]) + 1;

		if (bytes > (size_t)64 * 1024 * 1024 || letters > (size_t)SIZE_MAX / 2 - bytes)
		{
			return nullptr;
		}

		letters += bytes;
	}

	size_t const listBytes = ((size_t)argc + 1) * sizeof(wchar_t *);

	if (letters > (SIZE_MAX - listBytes) / sizeof(wchar_t))
	{
		return nullptr;
	}

	unsigned char *const block = (unsigned char *)malloc(listBytes + letters * sizeof(wchar_t));

	if (block == nullptr)
	{
		return nullptr;
	}

	wchar_t **const words = (wchar_t **)block;
	wchar_t *next = (wchar_t *)(block + listBytes);
	size_t left = letters;

	for (int i = 0; i < argc; i++)
	{
		size_t const room = strlen(argv[i]) + 1;

		if (room > left || !EditorCommandLine_WordFromUtf8(argv[i], next, (unsigned long)room))
		{
			free(block);
			return nullptr;
		}

		words[i] = next;
		next += room;
		left -= room;
	}

	words[argc] = nullptr;
	*count = argc;
	return words;
}

void EditorCommandLine_Free(wchar_t **words)
{
	free(words);
}

#endif
