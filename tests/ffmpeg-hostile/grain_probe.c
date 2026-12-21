/* grain_probe.c: DOES THE H.264 DECODER APPLY A FILM-GRAIN SEI, AND DOES ASKING FOR THE GRAIN AS SIDE DATA STOP IT? Written 2026-12-21 for AVP_OpenInteng's tests. AVP_OpenInteng's own code: see License.txt.
 *
 *   grain_probe on  < clip.mp4      the decoder is asked for the film grain as side data (AV_CODEC_EXPORT_DATA_FILM_GRAIN), in the probe (every stream) and in the decoder: the editor's way
 *   grain_probe off < clip.mp4      the decoder is NOT asked: it applies the grain itself (the positive control: it proves the SEI in the test clip is one the decoder really would apply)
 *
 * The clip comes in on the standard input and no path is taken from the command line. It is read whole (at most 16 MB) and handed to FFmpeg through a memory reader that never reads or seeks past it
 * and never opens a second file, as the editor's decoder does (stand-ins/video_decode_ffmpeg.cpp). The first picture of the first video stream is decoded, one thread, and the line printed is
 *   picture <width> x <height> format <pixel format number> hash <64 bits of FNV-1a over the picture's rows of Y, U and V> grain_side_data <0 or 1>
 * where grain_side_data says whether the frame carries the film-grain parameters as side data (it does exactly when the decoder was asked for them and the clip has the SEI). Exit 0: a picture was made and
 * printed; 1: the clip could not be read or decoded (the words on the standard error). It is a test tool: built by the test's step beside the FFmpeg libraries, never shipped.
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <libavcodec/avcodec.h>
#include <libavformat/avformat.h>
#include <libavutil/dict.h>
#include <libavutil/frame.h>
#include <libavutil/mem.h>

#define MOST_BYTES (16 * 1024 * 1024)
#define IO_BYTES 32768

struct Memory
{
	const uint8_t *bytes;
	size_t size;
	size_t at;
};

static int ReadMemory(void *opaque, uint8_t *buffer, int wanted)
{
	struct Memory *const memory = (struct Memory *)opaque;
	size_t left;
	size_t now;

	if (wanted <= 0)
	{
		return 0;
	}

	if (memory->at >= memory->size)
	{
		return AVERROR_EOF;
	}

	left = memory->size - memory->at;
	now = left < (size_t)wanted ? left : (size_t)wanted;
	memcpy(buffer, memory->bytes + memory->at, now);
	memory->at += now;

	return (int)now;
}

static int64_t SeekMemory(void *opaque, int64_t offset, int whence)
{
	struct Memory *const memory = (struct Memory *)opaque;

	if (whence & AVSEEK_SIZE)
	{
		return (int64_t)memory->size;
	}

	whence &= ~AVSEEK_FORCE;

	if (whence != SEEK_SET || offset < 0 || offset > (int64_t)memory->size)
	{
		return -1;
	}

	memory->at = (size_t)offset;

	return offset;
}

/* io_open is how a MOV's "data reference" would open a second file: it never does here */
static int RefuseEveryOpen(AVFormatContext *format, AVIOContext **io, const char *url, int flags, AVDictionary **options)
{
	(void)format;
	(void)io;
	(void)url;
	(void)flags;
	(void)options;

	return AVERROR(EACCES);
}

static uint64_t Fnv(uint64_t hash, const uint8_t *bytes, size_t count)
{
	size_t i;

	for (i = 0; i < count; i++)
	{
		hash ^= bytes[i];
		hash *= UINT64_C(1099511628211);
	}

	return hash;
}

int main(int argc, char **argv)
{
	int asked = 0;
	uint8_t *file = NULL;
	size_t filled = 0;
	struct Memory memory;
	unsigned char *buffer = NULL;
	AVIOContext *io = NULL;
	AVFormatContext *format = NULL;
	AVDictionary *options = NULL;
	AVDictionary **perStream = NULL;
	int opened = 0;
	unsigned streamCount = 0;
	unsigned i;
	const AVCodec *codec = NULL;
	AVCodecContext *context = NULL;
	AVPacket *packet = NULL;
	AVFrame *frame = NULL;
	int best;
	int got = 0;
	int code = 1;

	if (argc != 2 || (strcmp(argv[1], "on") != 0 && strcmp(argv[1], "off") != 0))
	{
		fprintf(stderr, "usage: grain_probe on|off < clip.mp4\n");
		return 2;
	}

	asked = strcmp(argv[1], "on") == 0;

	file = (uint8_t *)malloc(MOST_BYTES);

	if (!file)
	{
		fprintf(stderr, "no memory for the clip\n");
		return 1;
	}

	for (;;)
	{
		const size_t n = fread(file + filled, 1, (size_t)MOST_BYTES - filled, stdin);

		if (n == 0)
		{
			break;
		}

		filled += n;

		if (filled >= (size_t)MOST_BYTES)
		{
			fprintf(stderr, "the clip is 16 MB or more: not taken\n");
			goto done;
		}
	}

	if (filled == 0)
	{
		fprintf(stderr, "the standard input is empty\n");
		goto done;
	}

	memory.bytes = file;
	memory.size = filled;
	memory.at = 0;

	buffer = (unsigned char *)av_malloc(IO_BYTES);
	io = buffer ? avio_alloc_context(buffer, IO_BYTES, 0, &memory, ReadMemory, NULL, SeekMemory) : NULL;
	format = io ? avformat_alloc_context() : NULL;

	if (!format)
	{
		fprintf(stderr, "no memory for the reader\n");
		goto done;
	}

	format->pb = io;
	format->io_open = RefuseEveryOpen;
	format->flags |= AVFMT_FLAG_CUSTOM_IO;

	if (av_dict_set(&options, "format_whitelist", "mov,mp4,m4a,3gp,3g2,mj2", 0) < 0 || av_dict_set(&options, "codec_whitelist", "h264,aac", 0) < 0 || av_dict_set(&options, "protocol_whitelist", "", 0) < 0)
	{
		fprintf(stderr, "no memory for the options\n");
		goto done;
	}

	if (avformat_open_input(&format, NULL, NULL, &options) < 0)
	{
		fprintf(stderr, "the clip is not one the build reads\n");
		goto done;
	}

	opened = 1;

	/* the probe decodes the first pictures of every stream itself: asked or not asked for the grain as side data, one thread, as the editor's decoder asks it */
	streamCount = format->nb_streams;
	perStream = (AVDictionary **)av_calloc(streamCount > 0 ? streamCount : 1, sizeof(AVDictionary *));

	if (!perStream)
	{
		fprintf(stderr, "no memory for the probe's options\n");
		goto done;
	}

	for (i = 0; i < streamCount; i++)
	{
		if (av_dict_set_int(&perStream[i], "threads", 1, 0) < 0 || (asked && av_dict_set(&perStream[i], "export_side_data", "film_grain", 0) < 0))
		{
			fprintf(stderr, "no memory for the probe's options\n");
			goto done;
		}
	}

	if (avformat_find_stream_info(format, perStream) < 0)
	{
		fprintf(stderr, "the clip's streams could not be read\n");
		goto done;
	}

	best = av_find_best_stream(format, AVMEDIA_TYPE_VIDEO, -1, -1, &codec, 0);

	if (best < 0 || !codec)
	{
		fprintf(stderr, "the clip has no picture\n");
		goto done;
	}

	context = avcodec_alloc_context3(codec);

	if (!context || avcodec_parameters_to_context(context, format->streams[best]->codecpar) < 0)
	{
		fprintf(stderr, "no memory for the decoder\n");
		goto done;
	}

	context->thread_count = 1;

	if (asked)
	{
		context->export_side_data |= AV_CODEC_EXPORT_DATA_FILM_GRAIN;
	}

	if (avcodec_open2(context, codec, NULL) < 0)
	{
		fprintf(stderr, "the decoder could not be started\n");
		goto done;
	}

	packet = av_packet_alloc();
	frame = av_frame_alloc();

	if (!packet || !frame)
	{
		fprintf(stderr, "no memory for a picture\n");
		goto done;
	}

	while (!got && av_read_frame(format, packet) >= 0)
	{
		if (packet->stream_index == best)
		{
			if (avcodec_send_packet(context, packet) >= 0 && avcodec_receive_frame(context, frame) == 0)
			{
				got = 1;
			}
		}

		av_packet_unref(packet);
	}

	if (!got)
	{
		/* the codec may hold the picture back: send the end and ask once more */
		if (avcodec_send_packet(context, NULL) >= 0 && avcodec_receive_frame(context, frame) == 0)
		{
			got = 1;
		}
	}

	if (!got)
	{
		fprintf(stderr, "no picture came out of the clip\n");
		goto done;
	}

	if (frame->format != AV_PIX_FMT_YUV420P || frame->width < 1 || frame->height < 1 || !frame->data[0] || !frame->data[1] || !frame->data[2])
	{
		fprintf(stderr, "the picture is not 4:2:0 planar 8-bit: the probe reads that one only\n");
		goto done;
	}

	{
		uint64_t hash = UINT64_C(14695981039346656037);
		int plane;
		int row;
		int grainSideData = 0;

		for (plane = 0; plane < 3; plane++)
		{
			const int width = plane == 0 ? frame->width : (frame->width + 1) / 2;
			const int height = plane == 0 ? frame->height : (frame->height + 1) / 2;

			if (frame->linesize[plane] < width)
			{
				fprintf(stderr, "a row of the picture is shorter than its width\n");
				goto done;
			}

			for (row = 0; row < height; row++)
			{
				hash = Fnv(hash, frame->data[plane] + (size_t)row * (size_t)frame->linesize[plane], (size_t)width);
			}
		}

		for (i = 0; i < (unsigned)frame->nb_side_data; i++)
		{
			if (frame->side_data[i]->type == AV_FRAME_DATA_FILM_GRAIN_PARAMS)
			{
				grainSideData = 1;
			}
		}

		printf("picture %d x %d format %d hash %016llx grain_side_data %d\n", frame->width, frame->height, frame->format, (unsigned long long)hash, grainSideData);
		code = 0;
	}

done:
	av_frame_free(&frame);
	av_packet_free(&packet);
	avcodec_free_context(&context);

	if (format && opened)
	{
		avformat_close_input(&format);   /* frees the format and sets it to null; the custom reader is ours to free, below */
	}
	else if (format)
	{
		avformat_free_context(format);   /* made but never opened */
	}

	if (io)
	{
		av_freep(&io->buffer);
		avio_context_free(&io);
	}
	else if (buffer)
	{
		av_free(buffer);
	}

	if (perStream)
	{
		for (i = 0; i < streamCount; i++)
		{
			av_dict_free(&perStream[i]);
		}

		av_free(perStream);
	}

	av_dict_free(&options);
	free(file);

	return code;
}
