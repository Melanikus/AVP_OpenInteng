/* whitelist_probe.c: DOES THE PROBE OF A FILM'S STREAMS OBEY THE CODEC WHITELIST? Written 2026-12-21 for AVP_OpenInteng's tests. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
 *
 *   whitelist_probe formatonly < film.mp4    opened as the editor's library opened it before the per-stream option: the codec whitelist is given to the FORMAT only
 *   whitelist_probe perstream < film.mp4     the codec whitelist is given to the format AND to each stream's own probe (the option that makes the probe's decoder opens obey it)
 *
 * WHY IT EXISTS. avformat_find_stream_info opens a decoder for every stream the file names and decodes its first pictures (demux.c, try_decode_frame), before the editor's code looks at
 * one of them: a file that names a stream's codec as anything but H.264 or AAC would reach that decoder's code unless the whitelist holds in the probe too. Whether FFmpeg passes the format's
 * whitelist on to the probe's decoder opens is a thing of the FFmpeg build, so it is MEASURED here, on the FFmpeg the system has: FFmpeg says "not on whitelist" (AV_LOG_ERROR) when a
 * codec or a format is refused by it, and this program counts those lines. The file comes in on the standard input (at most 16 MB) and no path is taken from the command line; it is handed to
 * FFmpeg through a memory reader that never reads or seeks past it and never opens a second file, with the same options the editor's library gives (stand-ins/video_decode_ffmpeg.cpp).
 * The one line printed is
 *   probe <mode> opened <0 or 1> streams <n> refusals <k> codecs <the streams' codec names, comma between>
 * Exit 0: the line was printed (whatever it says: tools/ffmpeg-whitelist-check.sh judges it); 1: nothing could be read; 2: misuse. A test tool: built beside the FFmpeg libraries, never shipped.
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <libavcodec/avcodec.h>
#include <libavformat/avformat.h>
#include <libavutil/dict.h>
#include <libavutil/log.h>
#include <libavutil/mem.h>

#define MOST_BYTES (16 * 1024 * 1024)
#define IO_BYTES 32768

struct Memory
{
	const uint8_t *bytes;
	size_t size;
	size_t at;
};

static int refusals = 0;

/* every line FFmpeg says that holds the word whitelist, in any case: one refusal */
static void CountRefusals(void *context, int level, const char *format, va_list arguments)
{
	char line[1024];
	size_t i;
	const char *word = "whitelist";
	size_t at = 0;
	size_t found = 0;

	(void)context;

	if (level > AV_LOG_ERROR)
	{
		return;
	}

	vsnprintf(line, sizeof(line), format, arguments);

	for (i = 0; line[i] != 0; i++)
	{
		const char letter = (char)((line[i] >= 'A' && line[i] <= 'Z') ? line[i] + 32 : line[i]);

		if (letter == word[at])
		{
			at++;

			if (word[at] == 0)
			{
				found = 1;
				break;
			}
		}
		else
		{
			at = letter == word[0] ? 1 : 0;
		}
	}

	if (found)
	{
		refusals++;
	}
}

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

static int RefuseEveryOpen(AVFormatContext *format, AVIOContext **io, const char *url, int flags, AVDictionary **options)
{
	(void)format;
	(void)io;
	(void)url;
	(void)flags;
	(void)options;

	return AVERROR(EACCES);
}

int main(int argc, char **argv)
{
	int perStreamOption = 0;
	uint8_t *file = NULL;
	size_t filled = 0;
	struct Memory memory;
	unsigned char *buffer = NULL;
	AVIOContext *io = NULL;
	AVFormatContext *format = NULL;
	AVDictionary *options = NULL;
	AVDictionary **perStream = NULL;
	unsigned streamCount = 0;
	unsigned i;
	int opened = 0;
	char codecs[512];
	size_t codecsAt = 0;
	int code = 1;

	if (argc != 2 || (strcmp(argv[1], "formatonly") != 0 && strcmp(argv[1], "perstream") != 0))
	{
		fprintf(stderr, "usage: whitelist_probe formatonly|perstream < film.mp4\n");
		return 2;
	}

	perStreamOption = strcmp(argv[1], "perstream") == 0;
	codecs[0] = 0;

	file = (uint8_t *)malloc(MOST_BYTES);

	if (!file)
	{
		fprintf(stderr, "no memory for the film\n");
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
			fprintf(stderr, "the film is 16 MB or more: not taken\n");
			goto done;
		}
	}

	if (filled == 0)
	{
		fprintf(stderr, "the standard input is empty\n");
		goto done;
	}

	av_log_set_level(AV_LOG_ERROR);
	av_log_set_callback(CountRefusals);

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

	if (av_dict_set(&options, "format_whitelist", "mov,mp4,m4a,3gp,3g2,mj2", 0) < 0 || av_dict_set(&options, "codec_whitelist", "h264,aac", 0) < 0 || av_dict_set(&options, "protocol_whitelist", "", 0) < 0 ||
		av_dict_set_int(&options, "probesize", 8 * 1024 * 1024, 0) < 0 || av_dict_set_int(&options, "analyzeduration", 5000000, 0) < 0)
	{
		fprintf(stderr, "no memory for the options\n");
		goto done;
	}

	opened = avformat_open_input(&format, NULL, NULL, &options) >= 0;

	if (opened)
	{
		streamCount = format->nb_streams;

		if (streamCount > 64)
		{
			fprintf(stderr, "more than 64 streams: not taken\n");
			goto done;
		}

		perStream = (AVDictionary **)av_calloc(streamCount > 0 ? streamCount : 1, sizeof(AVDictionary *));

		if (!perStream)
		{
			fprintf(stderr, "no memory for the probe's options\n");
			goto done;
		}

		/* the editor's library gives the probe these three for every stream; "perstream" adds the whitelist to them */
		for (i = 0; i < streamCount; i++)
		{
			if (av_dict_set_int(&perStream[i], "max_pixels", (int64_t)4096 * 4096, 0) < 0 || av_dict_set(&perStream[i], "export_side_data", "film_grain", 0) < 0 || av_dict_set_int(&perStream[i], "threads", 1, 0) < 0 ||
				(perStreamOption && av_dict_set(&perStream[i], "codec_whitelist", "h264,aac", 0) < 0))
			{
				fprintf(stderr, "no memory for the probe's options\n");
				goto done;
			}
		}

		(void)avformat_find_stream_info(format, perStream);

		for (i = 0; i < streamCount; i++)
		{
			const char *const name = avcodec_get_name(format->streams[i]->codecpar->codec_id);
			const int wrote = snprintf(codecs + codecsAt, sizeof(codecs) - codecsAt, "%s%s", codecsAt ? "," : "", name ? name : "unknown");

			if (wrote < 0 || (size_t)wrote >= sizeof(codecs) - codecsAt)
			{
				break;
			}

			codecsAt += (size_t)wrote;
		}
	}

	printf("probe %s opened %d streams %u refusals %d codecs %s\n", argv[1], opened, streamCount, refusals, codecs[0] ? codecs : "none");
	code = 0;

done:
	if (perStream)
	{
		for (i = 0; i < streamCount; i++)
		{
			av_dict_free(&perStream[i]);
		}

		av_free(perStream);
	}

	av_dict_free(&options);

	if (format)
	{
		avformat_close_input(&format);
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

	free(file);

	return code;
}
