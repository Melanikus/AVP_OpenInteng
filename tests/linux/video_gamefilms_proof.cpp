// video_gamefilms_proof.cpp: A TOOL, NOT A TEST: one of the game's own films (.smk or .bik) imported through the editor's Linux import path, to see it and to compare it. Written 2026-12-20 for
// AVP_OpenInteng. It opens no window. It is built with the editor (CMakeLists.txt) and is not in "ctest".
//
//   video_gamefilms_proof <film> [<message film to write: a NEW .smk, never over a file> [<picture number> <picture file to write: a NEW .ppm>]]
//
// It reads the film as Import video does (VideoImport_ReadFile, VideoImport_ContentType, VideoImport_Probe, VideoImport_ReadBytes), prints what the decoder said about it, the FNV-1a sums of every
// decoded picture (as B, G, R, A, as the decoder gives them) and of the sound (22,050 Hz mono 16-bit) so that two systems' numbers can be put side by side, and the clip's size; with a second name it
// writes the message film Video mode would save (128 x 96, 15 a second, 8-bit sound) with the built-in Smacker encoder, and prints the status line Video mode shows.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <string>
#include <vector>

#include "smk_encoder.h"
#include "video_decode.h"
#include "video_import.h"

using namespace host;

namespace
{
	struct Fnv
	{
		uint64_t value = 1469598103934665603ull;

		void Add(uint8_t const *bytes, size_t count)
		{
			for (size_t k = 0; k < count; k++)
			{
				value = (value ^ bytes[k]) * 1099511628211ull;
			}
		}
	};

	std::wstring Wide(std::string const &narrow)
	{
		return std::wstring(narrow.begin(), narrow.end());
	}
}

int main(int argc, char **argv)
{
	if (argc != 2 && argc != 3 && argc != 5)
	{
		printf("video_gamefilms_proof <film> [<message film to write> [<picture number> <picture file to write>]]\n");
		return 2;
	}

	std::string const name = argv[1];
	std::wstring const path = Wide(name);
	std::vector<uint8_t> bytes;
	std::string why;

	wchar_t const *const type = VideoImport_ContentType(path);

	if (!type)
	{
		printf("%s: the name's ending is not one the import takes (%s)\n", name.c_str(), VideoImport_EndingsWords());
		return 1;
	}

	if (VideoImport_ReadFile(path, &bytes, &why) != VideoImportResult::Done)
	{
		printf("%s: not read: %s\n", name.c_str(), why.c_str());
		return 1;
	}

	VideoImportInfo info;

	if (VideoImport_Probe(bytes, type, &info, &why) != VideoImportResult::Done)
	{
		printf("%s: refused at the probe: %s\n", name.c_str(), why.c_str());
		return 1;
	}

	printf("%s: %zu bytes, picture %u x %u, length %lld ms, sound %s\n", name.c_str(), bytes.size(), info.width, info.height, (long long)(info.length / 10000), info.hasSound ? "yes" : "no");

	// the decoder's own pictures and sound, summed
	{
		VideoDecodeLimits limits;
		std::unique_ptr<VideoDecoder> film;
		std::string ending = name.substr(name.rfind('.'));

		for (char &letter : ending)
		{
			letter = (char)tolower((unsigned char)letter);
		}

		limits.ending = ending;

		if (VideoDecode_Open(bytes.data(), bytes.size(), limits, &film, &why) != VideoImportResult::Done)
		{
			printf("refused at the open: %s\n", why.c_str());
			return 1;
		}

		VideoDecodeInfo const &film_info = film->Info();
		Fnv pictures;
		int64_t count = 0;
		std::vector<uint8_t> picture;
		int64_t const wanted = argc == 5 ? atoll(argv[3]) : -1;

		for (int64_t n = 0;; n++)
		{
			int64_t start = 0;
			std::string reason;

			if (!film->Frame(n, &picture, &start, &reason))
			{
				if (!reason.empty())
				{
					printf("picture %lld refused: %s\n", (long long)n, reason.c_str());
					return 1;
				}

				break;
			}

			pictures.Add(picture.data(), picture.size());

			if (n == wanted)
			{
				// a NEW file (never over one that is there): the picture as a .ppm (R, G, B), to look at
				FILE *file = fopen(argv[4], "wbx");

				if (file)
				{
					fprintf(file, "P6\n%u %u\n255\n", film_info.width, film_info.height);

					for (size_t k = 0; k + 3 < picture.size(); k += 4)
					{
						fputc(picture[k + 2], file);
						fputc(picture[k + 1], file);
						fputc(picture[k], file);
					}

					fclose(file);
				}
			}
			count++;
		}

		Fnv sound;
		std::vector<int16_t> samples;

		for (int64_t from = 0; from < film_info.soundSamples; from += kVideoDecodeMostSoundCall)
		{
			std::string reason;
			int64_t const step = film_info.soundSamples - from < kVideoDecodeMostSoundCall ? film_info.soundSamples - from : kVideoDecodeMostSoundCall;

			if (!film->Sound(from, step, &samples, &reason))
			{
				printf("sound refused: %s\n", reason.c_str());
				return 1;
			}
		}

		sound.Add((uint8_t const *)samples.data(), samples.size() * 2);

		printf("decoder: %u x %u, %lld pictures at %.3f a second (%lld ms), sound %lld samples\n", film_info.width, film_info.height, (long long)film_info.frames, film_info.framesPerSecond,
			(long long)film_info.lengthMs, (long long)film_info.soundSamples);
		printf("sums: pictures %lld %016llx  sound %zu %016llx\n", (long long)count, (unsigned long long)pictures.value, samples.size(), (unsigned long long)sound.value);
	}

	// the clip Video mode makes of it, and the film it writes
	VideoImportClip clip;

	if (VideoImport_ReadBytes(bytes, type, VideoImportFit::Fit, &clip, &why) != VideoImportResult::Done)
	{
		printf("refused as a clip: %s\n", why.c_str());
		return 1;
	}

	Fnv clipFrames;
	Fnv clipSound;

	clipFrames.Add(clip.frames.data(), clip.frames.size());
	clipSound.Add(clip.sound.data(), clip.sound.size());
	printf("clip: %d frames of 128 x 96 (%zu bytes, sum %016llx), sound %zu samples of 8 bits (sum %016llx)\n", clip.frameCount, clip.frames.size(), (unsigned long long)clipFrames.value, clip.sound.size(),
		(unsigned long long)clipSound.value);

	if (argc >= 3)
	{
		SmkEncoder encoder;
		std::vector<uint8_t> smk;
		std::string encodeWhy;

		if (!SmkEncoder_BuiltIn(&encoder) || !SmkEncoder_EncodeFrames(encoder, clip.frames.data(), clip.frames.size(), clip.frameCount, clip.sound.empty() ? nullptr : clip.sound.data(), clip.sound.size(), &smk, &encodeWhy))
		{
			printf("the message film can't be made: %s\n", encodeWhy.c_str());
			return 1;
		}

		std::string writeWhy;

		if (!Smk_WriteNew(Wide(argv[2]), smk, &writeWhy))
		{
			printf("the message film is not written: %s\n", writeWhy.c_str());
			return 1;
		}

		printf("message film: %s, %zu bytes\n", argv[2], smk.size());
		printf("status line: Imported \"%s\": %s\n", name.c_str(), Smk_HeaderLine(smk, argv[2]).c_str());
	}

	return 0;
}
