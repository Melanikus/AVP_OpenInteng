// sound_device_linux_test.cpp: the editor's part of "no sound device" on Linux (platform/shared/sound_device.h, stand-ins/sound_device.cpp). Written 2026-12-20 for AVP_OpenInteng. AVP_OpenInteng's own
// code: see License.txt, "AVP_OpenInteng's own code".
//
// Each case is a CHILD of this program (fork), with the environment it is about, and the child's stderr is read from a pipe by the parent, so that what a person would see on the terminal is what is checked:
//   (1) NO DEVICE (ALSA_CONFIG_PATH is an empty file, so ALSA has no "default" PCM, on a machine with a card as on one without): SoundDevice_None is true, ALSOFT_DRIVERS is "null", the terminal holds the
//       game's one "[sound]" line and the editor's one "no sound device: the editor runs without sound" line and NO line of ALSA's own ("ALSA lib"), the status sayer is given the words ONCE, and a second
//       SayNone and a second Prepare add nothing;
//   (2) ALSOFT_DRIVERS set to "null" by whoever started the editor: kept, not "no device", nothing said by the editor;
//   (3) ALSOFT_DRIVERS set to "alsa": kept, not "no device", nothing said by the editor;
//   (4) SayNone before Prepare says nothing (no choice was made, so there is nothing to say);
//   (5) A DEVICE THAT OPENS (ALSA_CONFIG_PATH names a file that makes the PCM "default" the null one, which ALSA opens everywhere): not "no device", ALSA chosen, the editor says nothing: with a device nothing changes.
// A case that needs a real sound device to be heard is not here (a machine with a card is not assumed; the test never opens a device for playing).
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

#include <string>

#include "sound_device.h"

static int soundDeviceChecksRun = 0, soundDeviceChecksFailed = 0;

static void SoundDeviceCheck(bool good, std::string const &what)
{
	soundDeviceChecksRun++;
	printf("  %s  %s\n", good ? "ok" : "FAILED", what.c_str());

	if (!good)
	{
		soundDeviceChecksFailed++;
	}
}

static int soundDeviceSayerCalls = 0;
static std::string soundDeviceSayerWords;

static void SoundDeviceTestSayer(char const *words)
{
	soundDeviceSayerCalls++;
	soundDeviceSayerWords = words;
}

// the child's work: prints on stdout what the parent checks, after the parent has read stderr (two pipes)
static int SoundDeviceTestChild(int which)
{
	host::SoundDevice_SetStatusSayer(SoundDeviceTestSayer);

	if (which == 4)
	{
		host::SoundDevice_SayNone();   // before any Prepare
		printf("calls %d none %d\n", soundDeviceSayerCalls, host::SoundDevice_None() ? 1 : 0);
		return 0;
	}

	host::SoundDevice_Prepare();
	host::SoundDevice_Prepare();
	host::SoundDevice_SayNone();
	host::SoundDevice_SayNone();

	char const *const drivers = getenv("ALSOFT_DRIVERS");

	printf("none %d drivers %s calls %d words [%s]\n", host::SoundDevice_None() ? 1 : 0, drivers ? drivers : "-", soundDeviceSayerCalls, soundDeviceSayerWords.c_str());
	return 0;
}

// Everything a pipe holds, until it is closed: each read's count is checked against the buffer (0 < count <= its size) before the bytes are taken, and they are taken by that count, so the text made is
// exactly what was read, with an end byte of its own (a std::string), never a buffer used as a string
static void SoundDeviceReadAll(int fd, std::string *into)
{
	char buffer[512] = {};
	ssize_t got;

	while ((got = read(fd, buffer, sizeof buffer)) > 0 && (size_t)got <= sizeof buffer)
	{
		into->append(buffer, (size_t)got);
	}
}

static void SoundDeviceRunCase(int which, char const *drivers, char const *alsaConfig, std::string *out, std::string *err)
{
	int outPipe[2], errPipe[2];

	if (pipe(outPipe) != 0 || pipe(errPipe) != 0)
	{
		return;
	}

	fflush(stdout);   // what this program has printed so far must not be in the child's copy of the buffer (the child would print it again)
	fflush(stderr);

	pid_t const child = fork();

	if (child == 0)
	{
		dup2(outPipe[1], 1);
		dup2(errPipe[1], 2);
		close(outPipe[0]); close(outPipe[1]); close(errPipe[0]); close(errPipe[1]);

		if (drivers)
		{
			setenv("ALSOFT_DRIVERS", drivers, 1);
		}
		else
		{
			unsetenv("ALSOFT_DRIVERS");
		}

		if (alsaConfig)
		{
			setenv("ALSA_CONFIG_PATH", alsaConfig, 1);
		}

		int const result = SoundDeviceTestChild(which);

		fflush(stdout);
		fflush(stderr);
		_exit(result);
	}

	close(outPipe[1]);
	close(errPipe[1]);

	SoundDeviceReadAll(outPipe[0], out);
	SoundDeviceReadAll(errPipe[0], err);

	close(outPipe[0]);
	close(errPipe[0]);

	int status = 0;

	waitpid(child, &status, 0);
}

static int SoundDeviceLines(std::string const &text)
{
	int n = 0;

	for (char c : text)
	{
		n += c == '\n' ? 1 : 0;
	}

	return n;
}

int main()
{
	std::string out, err;
	std::string const words = "no sound device: the editor runs without sound";

	SoundDeviceRunCase(1, nullptr, "/dev/null", &out, &err);
	SoundDeviceCheck(out.find("none 1 drivers null calls 1 words [" + words + "]") != std::string::npos, "(1) no device: none, the null system chosen, the status words given once (" + out + ")");
	SoundDeviceCheck(err.find("ALSA lib") == std::string::npos, "(1) and not one line of ALSA's own on the terminal (" + std::to_string(SoundDeviceLines(err)) + " lines)");
	SoundDeviceCheck(SoundDeviceLines(err) == 2 && err.find("AVP_OpenInteng: " + words) != std::string::npos && err.find("[sound]") != std::string::npos, "(1) two lines: the game's \"[sound]\" line and the editor's own, once (" + err + ")");

	out.clear(); err.clear();
	SoundDeviceRunCase(2, "null", "/dev/null", &out, &err);
	SoundDeviceCheck(out.find("none 0 drivers null calls 0") != std::string::npos && err.find(words) == std::string::npos, "(2) ALSOFT_DRIVERS=null set by whoever started the editor: kept, not \"no device\", the editor says nothing");

	out.clear(); err.clear();
	SoundDeviceRunCase(3, "alsa", "/dev/null", &out, &err);
	SoundDeviceCheck(out.find("none 0 drivers alsa calls 0") != std::string::npos && err.find(words) == std::string::npos, "(3) ALSOFT_DRIVERS=alsa set by whoever started the editor: kept, not \"no device\", the editor says nothing");

	out.clear(); err.clear();
	SoundDeviceRunCase(4, nullptr, "/dev/null", &out, &err);
	SoundDeviceCheck(out.find("calls 0 none 0") != std::string::npos && err.empty(), "(4) SayNone before any choice was made says nothing");

	// (5) a device that opens: a config file that makes "default" the null PCM, which ALSA opens on every machine
	{
		char config[] = "/tmp/sound_device_test_XXXXXX";
		int const made = mkstemp(config);
		char const text[] = "pcm.!default {\n\ttype null\n}\n";

		if (made >= 0)
		{
			ssize_t const wrote = write(made, text, sizeof text - 1);

			close(made);
			out.clear(); err.clear();

			if (wrote == (ssize_t)(sizeof text - 1))
			{
				SoundDeviceRunCase(5, nullptr, config, &out, &err);
			}

			unlink(config);
		}

		SoundDeviceCheck(out.find("none 0 drivers alsa calls 0") != std::string::npos && err.find(words) == std::string::npos && err.find("ALSA lib") == std::string::npos,
			"(5) a device that opens (ALSA's default made the null PCM): not \"no device\", ALSA chosen, the editor says nothing (" + out + ")");
	}

	printf("checks %d; failed %d\n", soundDeviceChecksRun, soundDeviceChecksFailed);
	return soundDeviceChecksFailed == 0 ? 0 : 1;
}
