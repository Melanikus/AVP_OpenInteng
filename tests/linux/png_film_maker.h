// png_film_maker.h: makes a PNG film in memory (platform/linux/stand-ins/video_decode_pngfilm.cpp's format) from solid-coloured pictures, for the Linux video tests. Written 2026-12-20 for AVP_OpenInteng.
// AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code". The pictures are PNG files with no compression (stored blocks): the simplest a decoder must take.
#pragma once

#include <stdint.h>

#include <algorithm>
#include <vector>

// ---- making films ---------------------------------------------------------------------------------------------------------------------------------------------

static inline uint32_t VideoTestCrc32(uint8_t const *data, size_t size, uint32_t crc = 0)
{
	crc = ~crc;

	for (size_t i = 0; i < size; i++)
	{
		crc ^= data[i];

		for (int k = 0; k < 8; k++)
		{
			crc = (crc >> 1) ^ (0xEDB88320u & (0u - (crc & 1u)));
		}
	}

	return ~crc;
}

static inline void VideoTestPut32(std::vector<uint8_t> *to, uint32_t value)   // big-endian, as PNG
{
	to->push_back((uint8_t)(value >> 24));
	to->push_back((uint8_t)(value >> 16));
	to->push_back((uint8_t)(value >> 8));
	to->push_back((uint8_t)value);
}

static inline void VideoTestPut32Little(std::vector<uint8_t> *to, uint32_t value)
{
	to->push_back((uint8_t)value);
	to->push_back((uint8_t)(value >> 8));
	to->push_back((uint8_t)(value >> 16));
	to->push_back((uint8_t)(value >> 24));
}

static inline void VideoTestChunk(std::vector<uint8_t> *png, char const *type, std::vector<uint8_t> const &body)
{
	VideoTestPut32(png, (uint32_t)body.size());

	std::vector<uint8_t> typed(type, type + 4);

	typed.insert(typed.end(), body.begin(), body.end());
	png->insert(png->end(), typed.begin(), typed.end());
	VideoTestPut32(png, VideoTestCrc32(typed.data(), typed.size()));
}

// A PNG of width x height, one colour, 8-bit RGB, no compression (stored blocks): the simplest picture a decoder must take
static inline std::vector<uint8_t> VideoTestSolidPng(uint32_t width, uint32_t height, uint8_t r, uint8_t g, uint8_t b)
{
	std::vector<uint8_t> raw;

	for (uint32_t y = 0; y < height; y++)
	{
		raw.push_back(0);   // filter: none

		for (uint32_t x = 0; x < width; x++)
		{
			raw.push_back(r);
			raw.push_back(g);
			raw.push_back(b);
		}
	}

	std::vector<uint8_t> zlib = { 0x78, 0x01 };

	for (size_t at = 0; at < raw.size() || at == 0;)
	{
		size_t const part = std::min<size_t>(raw.size() - at, 65535);
		bool const last = at + part >= raw.size();

		zlib.push_back(last ? 1 : 0);
		zlib.push_back((uint8_t)part);
		zlib.push_back((uint8_t)(part >> 8));
		zlib.push_back((uint8_t)~part);
		zlib.push_back((uint8_t)(~part >> 8));
		zlib.insert(zlib.end(), raw.begin() + (long)at, raw.begin() + (long)(at + part));
		at += part;

		if (last)
		{
			break;
		}
	}

	uint32_t a = 1, bb = 0;

	for (uint8_t const byte : raw)
	{
		a = (a + byte) % 65521;
		bb = (bb + a) % 65521;
	}

	VideoTestPut32(&zlib, (bb << 16) | a);

	std::vector<uint8_t> png = { 0x89, 'P', 'N', 'G', 0x0d, 0x0a, 0x1a, 0x0a };
	std::vector<uint8_t> header;

	VideoTestPut32(&header, width);
	VideoTestPut32(&header, height);
	header.push_back(8);   // depth
	header.push_back(2);   // colour type: RGB
	header.push_back(0);
	header.push_back(0);
	header.push_back(0);
	VideoTestChunk(&png, "IHDR", header);
	VideoTestChunk(&png, "IDAT", zlib);
	VideoTestChunk(&png, "IEND", std::vector<uint8_t>());
	return png;
}

// A PNG film (video_decode_pngfilm.cpp's format): the pictures, the rate, the sound's samples (16-bit mono: value `sound` for each, or none)
static inline std::vector<uint8_t> VideoTestFilm(std::vector<std::vector<uint8_t>> const &pictures, uint32_t rate, uint32_t soundSamples, int16_t sound, uint32_t claimedFrames = 0)
{
	std::vector<uint8_t> film = { 'P', 'N', 'G', 'F', 1, 0, 0, 0 };

	VideoTestPut32Little(&film, claimedFrames ? claimedFrames : (uint32_t)pictures.size());
	VideoTestPut32Little(&film, rate);
	VideoTestPut32Little(&film, soundSamples);

	for (std::vector<uint8_t> const &picture : pictures)
	{
		VideoTestPut32Little(&film, (uint32_t)picture.size());
		film.insert(film.end(), picture.begin(), picture.end());
	}

	for (uint32_t i = 0; i < soundSamples; i++)
	{
		film.push_back((uint8_t)sound);
		film.push_back((uint8_t)((uint16_t)sound >> 8));
	}

	return film;
}

