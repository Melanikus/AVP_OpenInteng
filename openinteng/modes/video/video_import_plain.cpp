// video_import_plain.cpp: THE PLAIN SUMS OF VIDEO IMPORT, the part of video_import.h that no operating system is in: the stream's bounds, the letterbox (fit, crop, expand), the rectangle and its words, the
// ticks (a film's pictures placed 15 a second), and the sound's sums (16 bits to 8, the level). Moved here from video_import.cpp 2026-12-20, WORD FOR WORD, so that the Linux editor compiles them as they are:
// video_import.cpp keeps what is Windows' (the file read, the folders on the way, Media Foundation), and openinteng/platform/linux/ takes the decoder's place there. Both builds use this one copy.
// AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
#include "video_import.h"
#include "video_import_plain.h"

#include <math.h>
#include <string.h>

#include <algorithm>
#include <string>
#include <vector>

namespace host
{
	namespace
	{
		VideoImportResult Refuse(VideoImportResult result, std::string const &words, std::string *why)
		{
			if (why)
			{
				*why = words;
			}

			return result;
		}
	}

	VideoImportResult VideoImport_CheckStream(uint32_t width, uint32_t height, int64_t length, std::string *why, int64_t mostSeconds)
	{
		if (mostSeconds < 1 || mostSeconds > kVideoImportLongestSeconds)
		{
			return Refuse(VideoImportResult::BadCall, "Import video: the most seconds asked, " + std::to_string((long long)mostSeconds) + ", is not 1 to " + std::to_string((long long)kVideoImportLongestSeconds), why);
		}

		if (width == 0 || height == 0 || width > kVideoImportMostSide || height > kVideoImportMostSide)
		{
			return Refuse(VideoImportResult::TooLarge, "Import video: its picture is " + std::to_string(width) + " x " + std::to_string(height) + "; at most " + std::to_string(kVideoImportMostSide) +
				" a side is taken", why);
		}

		if (length > mostSeconds * kVideoImportTimeUnitsPerSecond)
		{
			// its length in tenths of a second, rounded UP, so a video a moment past the bound never reads as the bound itself ("600.1 s long; at most 600 s", not "600 s
			// long; at most 600 s"); one decimal at most, none on a whole number, as every length the editor says (model::SmkHeader_SecondsWords). Here the length is
			// past the bound, so above 0, and is never added to (a hostile file's length can be the biggest number there is)
			int64_t const tenth = kVideoImportTimeUnitsPerSecond / 10;
			int64_t const tenths = length / tenth + (length % tenth != 0 ? 1 : 0);
			std::string const said = std::to_string((long long)(tenths / 10)) + (tenths % 10 != 0 ? "." + std::to_string((long long)(tenths % 10)) : std::string());

			// (the words name no program's switch: the editor says them, and it has none)
			return Refuse(VideoImportResult::TooLong, "Import video: it is " + said + " s long; at most " + std::to_string((long long)mostSeconds) + " s is taken", why);
		}

		return VideoImportResult::Done;
	}

	bool VideoImport_ShownPartFits(int64_t left, int64_t top, int64_t width, int64_t height, uint32_t frameWidth, uint32_t frameHeight)
	{
		// each step only subtracts from numbers already known to be in range, so nothing here can wrap: the offset inside the frame first, then each side no
		// longer than what is left of the frame past it
		return left >= 0 && top >= 0 && width > 0 && height > 0 && left <= (int64_t)frameWidth && top <= (int64_t)frameHeight && width <= (int64_t)frameWidth - left &&
			height <= (int64_t)frameHeight - top;
	}

	bool VideoImport_LetterboxArea(uint32_t width, uint32_t height, uint32_t parWidth, uint32_t parHeight, int32_t area[4])
	{
		if (!area || width == 0 || height == 0 || width > kVideoImportMostSide || height > kVideoImportMostSide)
		{
			return false;
		}

		if (parWidth == 0 || parHeight == 0)
		{
			parWidth = parHeight = 1;
		}

		if (parWidth > 16 * (uint64_t)parHeight || parHeight > 16 * (uint64_t)parWidth)
		{
			return false;
		}

		// the picture's shape as it is seen (its pixels' shape counted), against 128 : 96
		double const shape = ((double)width * parWidth) / ((double)height * parHeight);
		int32_t fitWidth = kVideoImportWidth;
		int32_t fitHeight = kVideoImportHeight;

		if (shape * kVideoImportHeight >= (double)kVideoImportWidth)
		{
			fitHeight = (int32_t)floor((double)kVideoImportWidth / shape + 0.5);
		}
		else
		{
			fitWidth = (int32_t)floor((double)kVideoImportHeight * shape + 0.5);
		}

		fitWidth = fitWidth < 1 ? 1 : (fitWidth > kVideoImportWidth ? kVideoImportWidth : fitWidth);
		fitHeight = fitHeight < 1 ? 1 : (fitHeight > kVideoImportHeight ? kVideoImportHeight : fitHeight);
		area[0] = (kVideoImportWidth - fitWidth) / 2;
		area[1] = (kVideoImportHeight - fitHeight) / 2;
		area[2] = fitWidth;
		area[3] = fitHeight;
		return true;
	}

	// a colour as the nearest whole number from 0 to 255 (declared in video_import_plain.h: the Windows read's picture uses it too)
	uint8_t Byte(double value)
	{
		double const nearest = floor(value + 0.5);

		return (uint8_t)(nearest < 0.0 ? 0.0 : (nearest > 255.0 ? 255.0 : nearest));
	}

	// the part of the side used: from `start`, `span` long (the whole side, or crop's window); declared in video_import_plain.h, which the Windows read uses too
	std::vector<Share> Shares(double start, double span, uint32_t size, int32_t count)
	{
		std::vector<Share> shares((size_t)count);
		double const step = span / (double)count;

		for (int32_t at = 0; at < count; at++)
		{
			double const from = start + at * step;
			double const to = start + (at + 1) * step;
			uint32_t first = (uint32_t)floor(from);
			uint32_t last = (uint32_t)ceil(to);

			first = first >= size ? size - 1 : first;
			last = last > size ? size : last;
			last = last <= first ? first + 1 : last;
			shares[(size_t)at].first = first;

			for (uint32_t pixel = first; pixel < last; pixel++)
			{
				double const lo = (double)pixel > from ? (double)pixel : from;
				double const hi = (double)(pixel + 1) < to ? (double)(pixel + 1) : to;

				shares[(size_t)at].weights.push_back(hi > lo ? (hi - lo) / step : 0.0);
			}
		}

		return shares;
	}

	bool VideoImport_CropWindow(uint32_t width, uint32_t height, uint32_t parWidth, uint32_t parHeight, double window[4])
	{
		int32_t area[4];

		if (!window || !VideoImport_LetterboxArea(width, height, parWidth, parHeight, area))
		{
			return false;
		}

		if (parWidth == 0 || parHeight == 0)
		{
			parWidth = parHeight = 1;
		}

		// as seen, the picture is width x parWidth / parHeight wide; the part of 128 : 96's shape: the whole height of a wider picture, the whole width of a taller one
		double const seenWidth = (double)width * parWidth / parHeight;
		double const target = (double)kVideoImportWidth / (double)kVideoImportHeight;

		if (seenWidth >= (double)height * target)
		{
			double const used = (double)height * target * parHeight / parWidth;

			window[0] = ((double)width - used) / 2.0;
			window[1] = 0.0;
			window[2] = used;
			window[3] = (double)height;
		}
		else
		{
			double const used = seenWidth / target;

			window[0] = 0.0;
			window[1] = ((double)height - used) / 2.0;
			window[2] = (double)width;
			window[3] = used;
		}

		return true;
	}

	bool VideoImport_SourceRect(uint32_t width, uint32_t height, uint32_t parWidth, uint32_t parHeight, VideoImportFit fit, double rect[4])
	{
		int32_t area[4];

		if (!rect || !VideoImport_LetterboxArea(width, height, parWidth, parHeight, area))
		{
			return false;
		}

		if (fit == VideoImportFit::Crop)
		{
			return VideoImport_CropWindow(width, height, parWidth, parHeight, rect);
		}

		if (fit == VideoImportFit::Expand)
		{
			rect[0] = 0.0;
			rect[1] = 0.0;
			rect[2] = (double)width;
			rect[3] = (double)height;
			return true;
		}

		// Fit: the rectangle of 128 : 96's shape round the whole picture, from the exact shape as seen (not the rounded area: a 16:9 picture's rectangle is exactly 4:3)
		if (parWidth == 0 || parHeight == 0)
		{
			parWidth = parHeight = 1;
		}

		double const seenWidth = (double)width * parWidth / parHeight;
		double const target = (double)kVideoImportWidth / (double)kVideoImportHeight;

		if (seenWidth >= (double)height * target)
		{
			double const tall = seenWidth / target;

			rect[0] = 0.0;
			rect[1] = ((double)height - tall) / 2.0;
			rect[2] = (double)width;
			rect[3] = tall;
		}
		else
		{
			double const wide = (double)height * target * parHeight / parWidth;

			rect[0] = ((double)width - wide) / 2.0;
			rect[1] = 0.0;
			rect[2] = wide;
			rect[3] = (double)height;
		}

		return true;
	}

	std::string VideoImport_FitWords(uint32_t width, uint32_t height, uint32_t parWidth, uint32_t parHeight, VideoImportFit fit)
	{
		int32_t area[4];
		double rect[4];

		if (!VideoImport_LetterboxArea(width, height, parWidth, parHeight, area) || !VideoImport_SourceRect(width, height, parWidth, parHeight, fit, rect))
		{
			return std::string();
		}

		std::string const size = std::to_string(width) + " x " + std::to_string(height);
		std::string const avp = std::to_string(kVideoImportWidth) + " x " + std::to_string(kVideoImportHeight);

		if (fit == VideoImportFit::Crop)
		{
			return "crop: the middle " + std::to_string((long long)floor(rect[2] + 0.5)) + " x " + std::to_string((long long)floor(rect[3] + 0.5)) + " of " + size + " becomes " + avp;
		}

		if (fit == VideoImportFit::Expand)
		{
			return "expand: all of " + size + " stretched to " + avp;
		}

		if (area[2] == kVideoImportWidth && area[3] == kVideoImportHeight)
		{
			return "fit: all of " + size + " fills " + avp;
		}

		return "fit: all of " + size + " into " + std::to_string(area[2]) + " x " + std::to_string(area[3]) + ", black bars " +
			(area[3] < kVideoImportHeight ? "above and below" : "at the sides");
	}

	bool VideoImport_Letterbox(uint8_t const *top, uint32_t width, uint32_t height, int64_t pitch, uint32_t parWidth, uint32_t parHeight, VideoImportFit fit, uint8_t *out)
	{
		int32_t area[4];
		double window[4] = { 0.0, 0.0, (double)width, (double)height };

		if (!top || !out || !VideoImport_LetterboxArea(width, height, parWidth, parHeight, area))
		{
			return false;
		}

		if (fit == VideoImportFit::Crop)
		{
			if (!VideoImport_CropWindow(width, height, parWidth, parHeight, window))
			{
				return false;
			}

			area[0] = 0;
			area[1] = 0;
			area[2] = kVideoImportWidth;
			area[3] = kVideoImportHeight;
		}

		// Expand: the whole picture (the window as it is) over all of 128 x 96
		if (fit == VideoImportFit::Expand)
		{
			area[0] = 0;
			area[1] = 0;
			area[2] = kVideoImportWidth;
			area[3] = kVideoImportHeight;
		}

		int64_t const rowBytes = (int64_t)width * 4;

		if ((pitch >= 0 ? pitch : -pitch) < rowBytes)
		{
			return false;
		}

		std::vector<Share> const across = Shares(window[0], window[2], width, area[2]);
		std::vector<Share> const down = Shares(window[1], window[3], height, area[3]);

		// across first: each source row the window covers to area[2] pixels (B, G, R as doubles), then down
		uint32_t const firstRow = down.front().first;
		uint32_t const endRow = down.back().first + (uint32_t)down.back().weights.size();
		std::vector<double> rows((size_t)(endRow - firstRow) * area[2] * 3);

		for (uint32_t y = firstRow; y < endRow; y++)
		{
			uint8_t const *const row = top + (int64_t)y * pitch;

			for (int32_t x = 0; x < area[2]; x++)
			{
				Share const &share = across[(size_t)x];
				double sums[3] = { 0.0, 0.0, 0.0 };

				for (size_t i = 0; i < share.weights.size(); i++)
				{
					uint8_t const *const pixel = row + (size_t)(share.first + i) * 4;

					sums[0] += share.weights[i] * pixel[0];
					sums[1] += share.weights[i] * pixel[1];
					sums[2] += share.weights[i] * pixel[2];
				}

				double *const into = &rows[((size_t)(y - firstRow) * area[2] + x) * 3];

				into[0] = sums[0];
				into[1] = sums[1];
				into[2] = sums[2];
			}
		}

		memset(out, 0, (size_t)kVideoImportFrameBytes);

		for (int32_t y = 0; y < area[3]; y++)
		{
			Share const &share = down[(size_t)y];

			for (int32_t x = 0; x < area[2]; x++)
			{
				double sums[3] = { 0.0, 0.0, 0.0 };

				for (size_t i = 0; i < share.weights.size(); i++)
				{
					double const *const from = &rows[((size_t)(share.first + i - firstRow) * area[2] + x) * 3];

					sums[0] += share.weights[i] * from[0];
					sums[1] += share.weights[i] * from[1];
					sums[2] += share.weights[i] * from[2];
				}

				uint8_t *const pixel = out + ((size_t)(area[1] + y) * kVideoImportWidth + (size_t)(area[0] + x)) * 3;

				pixel[0] = Byte(sums[2]);   // R
				pixel[1] = Byte(sums[1]);   // G
				pixel[2] = Byte(sums[0]);   // B
			}
		}

		return true;
	}

	int64_t VideoImport_TicksBefore(int64_t *next, int64_t time)
	{
		if (!next)
		{
			return 0;
		}

		int64_t const most = (kVideoImportLongestSeconds + 1) * kVideoImportTimeUnitsPerSecond;

		time = time < 0 ? 0 : (time > most ? most : time);

		// tick k (at k x 10^7 / 15, cut to a whole 100 ns) is before time when k x 10^7 < 15 x time: so the ticks before it are 0 .. ceil(15 time / 10^7) - 1
		int64_t const scaled = time * kVideoImportFramesPerSecond;
		int64_t const end = (scaled + kVideoImportTimeUnitsPerSecond - 1) / kVideoImportTimeUnitsPerSecond;

		if (end <= *next)
		{
			return 0;
		}

		int64_t const count = end - *next;

		*next = end;
		return count;
	}

	VideoImportResult VideoImport_PlacePicture(int64_t *next, int64_t time, int64_t mostSeconds, int64_t *count)
	{
		if (!next || !count)
		{
			return VideoImportResult::BadCall;
		}

		*count = 0;

		if (mostSeconds < 1 || mostSeconds > kVideoImportLongestSeconds)
		{
			return VideoImportResult::BadCall;
		}

		// past the read's own bound: refused before a tick is filled (mostSeconds is at most kVideoImportLongestSeconds, so the product fits)
		if (time > mostSeconds * kVideoImportTimeUnitsPerSecond)
		{
			return VideoImportResult::TooLong;
		}

		*count = VideoImport_TicksBefore(next, time);
		return VideoImportResult::Done;
	}

	void VideoImport_SoundTo8(int16_t const *samples, size_t count, std::vector<uint8_t> *out)
	{
		if (!samples || !out)
		{
			return;
		}

		out->reserve(out->size() + count);

		for (size_t i = 0; i < count; i++)
		{
			int32_t const value = ((int32_t)samples[i] + 32768 + 128) >> 8;   // the nearest of 256 steps, a half going up

			out->push_back((uint8_t)(value > 255 ? 255 : value));
		}
	}

	namespace
	{
		// the largest 16-bit sample that still comes out below 255 + 1 in 8 bits ((s + 32896) >> 8 <= 255): the gain's ceiling, both ways
		double const kMostUnclipped = 32639.0;

		bool IsRealNumber(double value)
		{
			uint64_t bits;

			memcpy(&bits, &value, sizeof(bits));
			return (bits & 0x7ff0000000000000ull) != 0x7ff0000000000000ull;   // judged by its bits: /fp:fast may take NaN for a number
		}
	}

	double VideoImport_LevelGain(int16_t const *samples, size_t count, double targetRms)
	{
		if (!samples || count == 0 || !IsRealNumber(targetRms) || !(targetRms > 0.0))
		{
			return 1.0;
		}

		double power = 0.0;
		int32_t loudest = 0;

		for (size_t i = 0; i < count; i++)
		{
			int32_t const value = samples[i];
			int32_t const size = value < 0 ? -value : value;

			power += (double)value * value;
			loudest = size > loudest ? size : loudest;
		}

		double const rms = sqrt(power / (double)count);

		if (loudest == 0 || !(rms > 0.0))
		{
			return 1.0;
		}

		double const wanted = targetRms * 256.0 / rms;
		double const most = kMostUnclipped / (double)loudest;

		return wanted < most ? wanted : most;
	}

	void VideoImport_SoundTo8Gained(int16_t const *samples, size_t count, double gain, std::vector<uint8_t> *out)
	{
		if (!samples || !out)
		{
			return;
		}

		if (!IsRealNumber(gain) || !(gain > 0.0))
		{
			gain = 1.0;
		}

		out->reserve(out->size() + count);

		for (size_t i = 0; i < count; i++)
		{
			double const scaled = floor((double)samples[i] * gain + 0.5);
			int16_t const held = (int16_t)(scaled > 32767.0 ? 32767.0 : (scaled < -32768.0 ? -32768.0 : scaled));

			VideoImport_SoundTo8(&held, 1, out);
		}
	}

	double VideoImport_Loudness8(std::vector<uint8_t> const &sound)
	{
		if (sound.empty())
		{
			return 0.0;
		}

		double power = 0.0;

		for (uint8_t const value : sound)
		{
			power += ((double)value - 128.0) * ((double)value - 128.0);
		}

		return sqrt(power / (double)sound.size());
	}
}

// the sentence for a name that is not taken (video_import.h): ONE place, called by Import video and by a drop on Video mode, on both systems
std::string host::VideoImport_NameRefusedWords(std::wstring const &path)
{
	if (!VideoImport_TakesAnyEnding())
	{
		return "a video can't be read on Linux yet";
	}

	size_t const slash = path.find_last_of(L"\\/");
	std::wstring const name = slash == std::wstring::npos ? path : path.substr(slash + 1);
	std::string shown;

	for (wchar_t const c : name)
	{
		shown.push_back(c >= 0x20 && c < 0x7f ? (char)c : '?');
	}

	return shown + " is not a video the editor takes (" + VideoImport_EndingsWords() + ")";
}
