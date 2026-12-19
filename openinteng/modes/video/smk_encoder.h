// smk_encoder.h: a user's video (video_import.h's clip) made into an AvP message video through the Smacker encoder, libsmackerenc (Frost's, LGPL, AvPx's
// dependencies/libsmackerenc: Barry Duncan's libsmackerdec turned round), and written out, for the editor's Video mode (the owner's additions, 11-18).
// Written 2026-11-18 by Melanikus (Vasquez) for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// The encoder has three plain C calls (its SmackerEncoder.h). The editor links the encoder's own sources in (avpx dependencies/libsmackerenc, LGPL 2.1, its
// own static library: SMK_ENCODER_BUILT_IN), and SmkEncoder_BuiltIn hands their three calls over; nothing is loaded. A unit test built without SMK_ENCODER_BUILT_IN
// hands its own stand-in calls to SmkEncoder_Encode instead.
#pragma once

#include <stddef.h>
#include <stdint.h>

#include <string>
#include <vector>

#include "video_import.h"

namespace host
{
	// As SmackerEncoder.h declares it (AvPx dependencies/libsmackerenc/include): kept to its layout until avpx carries the header at the editor's pin, then included from there
	struct SmackerEncodeInput
	{
		uint32_t width;
		uint32_t height;
		uint32_t frameCount;
		uint32_t fps;
		uint8_t const *rgb;
		size_t rgbBytes;
		uint32_t sampleRate;
		uint8_t const *pcm;
		size_t pcmBytes;
	};

	typedef int(__cdecl *SmackerEncodeCall)(SmackerEncodeInput const *in, uint8_t **smk, size_t *smkBytes);
	typedef void(__cdecl *SmackerFreeCall)(uint8_t *smk);
	typedef char const *(__cdecl *SmackerWordsCall)(int result);

	// The encoder's three calls
	struct SmkEncoder
	{
		SmackerEncodeCall encode = nullptr;
		SmackerFreeCall freeEncoded = nullptr;
		SmackerWordsCall words = nullptr;
	};

#if defined(SMK_ENCODER_BUILT_IN)
	// The three calls of the encoder compiled into this program; false only when given nowhere to put them
	bool SmkEncoder_BuiltIn(SmkEncoder *encoder);
#endif

	// A film encoded (128 x 96 R G B frames at 15 a second, 22050 Hz 8-bit mono sound or none): *smk the .smk's bytes, false with the encoder's own words. The frames
	// are read where they are held (the Video mode's cut, video_make.h VideoMake_Cut: no copy of them is made; Vasquez's MEDIUM on b6956a3d): frameCount frames of
	// kVideoImportFrameBytes at rgb, out of rgbHeld bytes held there (from rgb to the end of the caller's buffer), and pcmBytes of 8-bit sound at pcm (null and 0
	// for none). False, the encoder never called, for no frames, a count whose bytes don't fit a size_t or are more than rgbHeld (Vasquez's SHOULD on 4db278d5: a
	// pointer and a count can't say how big the buffer is, so a short one is refused here, whoever calls), or a sound pointer and count that don't go together.
	// (It took a whole clip until 2026-11-29.)
	bool SmkEncoder_EncodeFrames(SmkEncoder const &encoder, uint8_t const *rgb, size_t rgbHeld, int32_t frameCount, uint8_t const *pcm, size_t pcmBytes,
		std::vector<uint8_t> *smk, std::string *why);

	// A .smk's header line, as AvP-docs/tools/po/smk-info.js prints it ("<name>: SMK2 128 x 96, 609 frames at 15.00 fps (40.6 s), flags none; track 0: 22050 Hz, 8-bit,
	// mono, compressed"); read as hostile input (the first 104 bytes, every field bounded)
	std::string Smk_HeaderLine(std::vector<uint8_t> const &smk, std::string const &name);

	// A NEW file with these bytes, never over one that is there (CREATE_NEW), all of them on the disk or none (a short write is deleted); false with words
	bool Smk_WriteNew(std::wstring const &path, std::vector<uint8_t> const &bytes, std::string *why);

	// The file at path replaced whole: the bytes written beside it first, then moved into its place; the old file stays if anything fails; false with words
	bool Smk_Replace(std::wstring const &path, std::vector<uint8_t> const &bytes, std::string *why);
}
