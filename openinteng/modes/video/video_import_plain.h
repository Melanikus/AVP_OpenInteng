// video_import_plain.h: what video_import_plain.cpp (the plain sums of video import, in no operating system) shares with video_import.cpp (Windows' Media Foundation read). Written 2026-12-20 for AVP_OpenInteng.
// AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
#pragma once

#include <stdint.h>

#include <vector>

namespace host
{
	// The source pixels one of `count` output pixels covers along a side of `size`, each with the share of the output pixel it covers (the shares add to 1): the letterbox's own sharing, which the
	// Windows read's picture of the fitted rectangle uses too
	struct Share
	{
		uint32_t first;
		std::vector<double> weights;
	};

	// the part of the side used: from `start`, `span` long (the whole side, or crop's window)
	std::vector<Share> Shares(double start, double span, uint32_t size, int32_t count);

	// a colour as the nearest whole number from 0 to 255
	uint8_t Byte(double value);
}
