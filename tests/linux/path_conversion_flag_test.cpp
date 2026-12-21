// path_conversion_flag_test.cpp: reads the editor's source files and says whether each call of the Windows text conversions that makes a PATH to open a file asks for the strict reading
// (MB_ERR_INVALID_CHARS for bytes to wide, WC_ERR_INVALID_CHARS for wide to UTF-8). Written 2026-12-20 for AVP_OpenInteng, after the game's Linux layer made both conversions strict
// (avpx/tests/linux/utf8_convert_test.cpp): a text that is not well-formed UTF-8 then becomes U+FFFD, one per bad stretch, when no flag says "refuse it", and a path built that way names a file
// the bytes never named. With the flag the call fails and the callers' own checks (an empty path, a count of 0) say "no name". It needs no window; CMakeLists.txt gives it OI_SOURCE_ROOT.
//
// THE RULE, by line: every line of the listed files that calls MultiByteToWideChar names MB_ERR_INVALID_CHARS; every line of the listed files that calls WideCharToMultiByte with CP_UTF8 names
// WC_ERR_INVALID_CHARS. A source-reading check, as render_list_cap_test is: it holds only while the call stays on ONE line with its flags, which is how the editor writes them. A control proves it
// can fail: the same check on a copy of a file's text with the flag taken out of each call must find each of them. Prints "N ok, M failed".
#include <stdio.h>
#include <string.h>

#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#ifndef OI_SOURCE_ROOT
#error "OI_SOURCE_ROOT is given by CMakeLists.txt"
#endif

static int checksRun = 0, checksFailed = 0;

static void Check(bool holds, const std::string &words)
{
	checksRun++;

	if (!holds)
	{
		checksFailed++;
		printf("  FAILED %s\n", words.c_str());
	}
}

static bool Read(const std::string &relative, std::string *text)
{
	std::ifstream in(std::string(OI_SOURCE_ROOT) + "/" + relative, std::ios::binary);

	if (!in)
	{
		return false;
	}

	std::stringstream all;

	all << in.rdbuf();
	*text = all.str();

	// the same text whatever the checkout's line ends are
	std::string clean;

	for (char c : *text)
	{
		if (c != '\r')
		{
			clean.push_back(c);
		}
	}

	*text = clean;
	return true;
}

// the lines (by number) of `text` that call `what` without naming `flag`; calls in a comment (a line whose first letters are //) are not calls
static std::vector<int> Unflagged(const std::string &text, const char *what, const char *flag, const char *also)
{
	std::vector<int> bad;
	std::istringstream lines(text);
	std::string line;
	int number = 0;

	while (std::getline(lines, line))
	{
		number++;

		size_t first = line.find_first_not_of(" \t");

		if (first == std::string::npos || line.compare(first, 2, "//") == 0)
		{
			continue;
		}

		size_t const call = line.find(what);

		if (call == std::string::npos || (also[0] != 0 && line.find(also) == std::string::npos))
		{
			continue;
		}

		size_t const comment = line.find("//");

		if (comment != std::string::npos && comment < call)
		{
			continue;
		}

		if (line.find(flag) == std::string::npos)
		{
			bad.push_back(number);
		}
	}

	return bad;
}

int main()
{
	// the files that make a path from bytes (a level's name, a game folder, a pattern, a picture's name ...): each call asks for MB_ERR_INVALID_CHARS
	const char *const toWide[] = {
		"openinteng/engine/core/all_stock_maps_host.cpp", "openinteng/engine/files/shapes_start.cpp", "openinteng/engine/files/shape_extract_files.cpp",
		"openinteng/modes/shape-chooser/shape_picker_screen.cpp", "openinteng/modes/sky-map/sky_map_balls.cpp", "openinteng/modes/sky-map/sky_ships_view.cpp",
		"openinteng/modes/video/video_mode.cpp", "openinteng/engine/files/fast_files_ui.cpp", "openinteng/engine/files/export_films.cpp", "openinteng/engine/files/export_map.cpp",
		"openinteng/engine/files/fast_files.cpp", "openinteng/engine/files/level_file.cpp", "openinteng/engine/files/new_file_save.cpp", "openinteng/engine/files/open_with.cpp",
		"openinteng/engine/files/rim_save.cpp", "openinteng/modes/shape-mode/shape_search.cpp", "openinteng/modes/texture-map/bitmap_edit.cpp", "openinteng/modes/video/video_drop.cpp"
	};
	// the files that make UTF-8 from wide letters to open a file by: each call with CP_UTF8 asks for WC_ERR_INVALID_CHARS
	const char *const toBytes[] = { "openinteng/platform/linux/stand-ins/windows_calls.cpp", "openinteng/platform/linux/stand-ins/read_plain_file.cpp", "openinteng/modes/video/smk_encoder.cpp" };

	for (const char *file : toWide)
	{
		std::string text;

		if (!Read(file, &text))
		{
			Check(false, std::string("could not read ") + file);
			continue;
		}

		std::vector<int> const bad = Unflagged(text, "MultiByteToWideChar(", "MB_ERR_INVALID_CHARS", "");
		std::string lines;

		for (int n : bad)
		{
			lines += " " + std::to_string(n);
		}

		Check(bad.empty(), std::string(file) + ": every MultiByteToWideChar asks for MB_ERR_INVALID_CHARS (not on lines:" + lines + ")");

		// THE CONTROL: with the flag taken out of the text, the check must find the calls
		std::string stripped = text;

		for (size_t at; (at = stripped.find("MB_ERR_INVALID_CHARS")) != std::string::npos;)
		{
			stripped.replace(at, strlen("MB_ERR_INVALID_CHARS"), "0");
		}

		size_t calls = 0;

		for (size_t at = 0; (at = text.find("MultiByteToWideChar(", at)) != std::string::npos; at += 8)
		{
			calls++;
		}

		Check(calls > 0 && Unflagged(stripped, "MultiByteToWideChar(", "MB_ERR_INVALID_CHARS", "").size() >= 1, std::string(file) + ": the check can fail (the flag taken out, it finds the calls)");
	}

	for (const char *file : toBytes)
	{
		std::string text;

		if (!Read(file, &text))
		{
			Check(false, std::string("could not read ") + file);
			continue;
		}

		std::vector<int> const bad = Unflagged(text, "WideCharToMultiByte(", "WC_ERR_INVALID_CHARS", "CP_UTF8");
		std::string lines;

		for (int n : bad)
		{
			lines += " " + std::to_string(n);
		}

		Check(bad.empty(), std::string(file) + ": every WideCharToMultiByte to UTF-8 asks for WC_ERR_INVALID_CHARS (not on lines:" + lines + ")");

		std::string stripped = text;

		for (size_t at; (at = stripped.find("WC_ERR_INVALID_CHARS")) != std::string::npos;)
		{
			stripped.replace(at, strlen("WC_ERR_INVALID_CHARS"), "0");
		}

		Check(Unflagged(stripped, "WideCharToMultiByte(", "WC_ERR_INVALID_CHARS", "CP_UTF8").size() >= 1, std::string(file) + ": the check can fail (the flag taken out, it finds the calls)");
	}

	printf("%d ok, %d failed\n", checksRun - checksFailed, checksFailed);
	return checksFailed == 0 ? 0 : 1;
}
