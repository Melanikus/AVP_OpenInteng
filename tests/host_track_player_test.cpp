// host_track_player_test.cpp: ANOTHER TRACK PLAYING AT THE SAME TIME (openinteng/modes/track-editing/track_play_game.h, TrackPlayer). Written 2026-12-20 for AVP_OpenInteng. AVP_OpenInteng's own code:
// see License.txt, "AVP_OpenInteng's own code".
//
// The editor's Play Track used to keep its one controller in the file's own state. The state is now an object (a PlayerState), the editor's play is the default one and a TrackPlayer is another, so a rider
// that moves on its own track can play while its carrier plays. THE PROOF is that the refactor changed nothing and that two play as one: the game's own track code (avpx/game/level-objects/track.cpp)
// runs here on two tracks of different places, turns and times, and
//   - a track played ALONE by a TrackPlayer gives, frame by frame, the same pose as the same track played alone by the editor's own play (TrackPlay_Start / TrackPlay_Step);
//   - two TrackPlayers stepped together, and a TrackPlayer beside the editor's own play, each give exactly what the same track gives alone, every frame, at every step size tried;
//   - a track that ends stops playing and its pose stays; a player let go (Stop, or the object going away) lets go of its controller and a second Start on it begins again at the start;
//   - a track with no section is refused and plays nothing.
// The program gives back a non-zero result if any check failed.
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <string>
#include <vector>

#include "track_play_game.h"
#include "track_sections.h"

// the game's globals track_play_game.cpp names, with no sound system in this test (nothing here plays a sound: the sounds are never given)
int NormalFrameTime = 0;
int SoundSwitchedOn = 0;
int EffectsSoundVolume = 0;
char *Rif_Sound_Directory = nullptr;
double local_scale = 1.0;

static int checks = 0, checksFailed = 0;

static void Check(bool good, std::string const &what)
{
	checks++;
	checksFailed += good ? 0 : 1;
	printf("  %s  %s\n", good ? "ok" : "FAILED", what.c_str());
}

using namespace host;

static TrackData MakeTrack(int32_t x, int32_t z, int32_t secondsInThirtyTwoths, bool loop)
{
	TrackData track;

	for (int k = 0; k < 3; k++)
	{
		TrackSection s;

		memset(&s, 0, sizeof(s));
		s.quatStart[3] = 1.0f;
		s.quatEnd[0] = 0.0f;
		s.quatEnd[1] = (k % 2) ? 0.2588f : -0.2588f;   // a turn of about 30 degrees about y, the other way each section
		s.quatEnd[3] = 0.9659f;
		s.pivotStart[0] = x + k * 1000;
		s.pivotStart[2] = z;
		s.pivotEnd[0] = x + (k + 1) * 1000;
		s.pivotEnd[1] = -300 * (k + 1);
		s.pivotEnd[2] = z + 400 * k;
		s.offset[1] = -100;
		s.time = secondsInThirtyTwoths * 2048;   // 65536 is a second
		track.sections.push_back(s);
	}

	track.flags = loop ? 1u : 0u;
	return track;
}

struct Frame
{
	TrackPose pose;
	bool goes;
};

static bool Same(TrackPose const &a, TrackPose const &b)
{
	return memcmp(a.world, b.world, sizeof(a.world)) == 0 && memcmp(a.matrix, b.matrix, sizeof(a.matrix)) == 0 && memcmp(a.place, b.place, sizeof(a.place)) == 0 && a.section == b.section && a.timer == b.timer &&
		a.playing == b.playing && a.turned == b.turned;
}

static bool SameRuns(std::vector<Frame> const &a, std::vector<Frame> const &b)
{
	if (a.size() != b.size())
	{
		return false;
	}

	for (size_t i = 0; i < a.size(); i++)
	{
		if (!Same(a[i].pose, b[i].pose) || a[i].goes != b[i].goes)
		{
			return false;
		}
	}

	return true;
}

// A digest (FNV-1a) of a play's frames: every number of each pose and whether it goes on
static uint64_t Digest(std::vector<Frame> const &frames)
{
	uint64_t h = 1469598103934665603ull;
	auto add = [&h](void const *p, size_t n)
	{
		unsigned char const *c = (unsigned char const *)p;

		for (size_t i = 0; i < n; i++)
		{
			h ^= c[i];
			h *= 1099511628211ull;
		}
	};

	bool first = true;

	for (Frame const &f : frames)
	{
		add(&f.pose.world, sizeof(f.pose.world));
		add(&f.pose.matrix, sizeof(f.pose.matrix));
		add(&f.pose.place, sizeof(f.pose.place));
		add(&f.pose.section, 4);
		add(&f.pose.timer, 4);
		add(&f.goes, first ? 0 : 1);   // (the first frame is the start: the digests of the code before were taken with no "goes on" for it)
		first = false;
	}

	return h;
}

int main()
{
	TrackData const near = MakeTrack(0, 0, 40, false);      // 3 sections of 1.25 s: 3.75 s in all, then it ends
	TrackData const far = MakeTrack(50000, -20000, 64, true);   // 3 sections of 2 s, a loop
	int32_t const steps[] = { 1000, 2185, 65536 / 30, 7777 };   // frame times in 65536ths of a second, unlike each other
	double const scale = 1.0;

	for (int32_t step : steps)
	{
		int const frames = 140;
		std::vector<Frame> aloneDefault, alonePlayer, aloneFar;
		TrackPose pose;

		// the editor's own play, alone
		Frame f;

		Check(TrackPlay_Start(near, scale, &pose, nullptr), "the editor's own play starts on the near track");
		f.pose = pose;
		f.goes = TrackPlay_Playing();
		aloneDefault.push_back(f);

		for (int i = 0; i < frames; i++)
		{
			f.goes = TrackPlay_Step(step, &pose);
			f.pose = pose;
			aloneDefault.push_back(f);
		}

		TrackPlay_Stop();

		// THE PIN: the editor's own play gives the numbers it gave BEFORE it was made an object (these digests were taken from the code of the commit before: the same near track, 141 frames)
		{
			struct Golden { int32_t step; uint64_t digest; };
			Golden const goldens[] = { { 1000, 0x9094b1d6aeacb209ull }, { 2185, 0x729ee39b742b86afull }, { 2184, 0xd19d9cbd135bf5f5ull }, { 7777, 0x41d05cf446c6ea06ull } };
			uint64_t want = 0;

			for (Golden const &g : goldens)
			{
				want = g.step == step ? g.digest : want;
			}

			Check(Digest(aloneDefault) == want, "step " + std::to_string(step) + ": the editor's own play gives the numbers the code before the refactor gave (digest " + std::to_string(Digest(aloneDefault)) + ")");
		}

		// a TrackPlayer, alone, on the same track
		{
			TrackPlayer player;

			player.Start(near, scale, &pose);
			f.pose = pose;
			f.goes = player.Playing();
			alonePlayer.push_back(f);

			for (int i = 0; i < frames; i++)
			{
				f.goes = player.Step(step, &pose);
				f.pose = pose;
				alonePlayer.push_back(f);
			}
		}

		// the far track alone
		{
			TrackPlayer player;

			player.Start(far, scale, &pose);
			f.pose = pose;
			f.goes = player.Playing();
			aloneFar.push_back(f);

			for (int i = 0; i < frames; i++)
			{
				f.goes = player.Step(step, &pose);
				f.pose = pose;
				aloneFar.push_back(f);
			}
		}

		Check(SameRuns(aloneDefault, alonePlayer), "step " + std::to_string(step) + ": a TrackPlayer alone gives, frame by frame, what the editor's own play gives (" + std::to_string(aloneDefault.size()) + " frames, every number of the pose)");

		// two TrackPlayers together, their steps interleaved
		std::vector<Frame> bothNear, bothFar;
		{
			TrackPlayer a, b;

			a.Start(near, scale, &pose);
			f.pose = pose;
			f.goes = a.Playing();
			bothNear.push_back(f);
			b.Start(far, scale, &pose);
			f.pose = pose;
			f.goes = b.Playing();
			bothFar.push_back(f);

			for (int i = 0; i < frames; i++)
			{
				f.goes = a.Step(step, &pose);
				f.pose = pose;
				bothNear.push_back(f);
				f.goes = b.Step(step, &pose);
				f.pose = pose;
				bothFar.push_back(f);
			}
		}

		Check(SameRuns(bothNear, alonePlayer) && SameRuns(bothFar, aloneFar), "step " + std::to_string(step) + ": two TrackPlayers stepped together each give what the same track gives alone");

		// the editor's own play beside a TrackPlayer
		std::vector<Frame> defaultBeside, playerBeside;
		{
			TrackPlayer other;

			TrackPlay_Start(near, scale, &pose, nullptr);
			f.pose = pose;
			f.goes = TrackPlay_Playing();
			defaultBeside.push_back(f);
			other.Start(far, scale, &pose);
			f.pose = pose;
			f.goes = other.Playing();
			playerBeside.push_back(f);

			for (int i = 0; i < frames; i++)
			{
				f.goes = other.Step(step, &pose);
				f.pose = pose;
				playerBeside.push_back(f);
				f.goes = TrackPlay_Step(step, &pose);
				f.pose = pose;
				defaultBeside.push_back(f);
			}

			TrackPlay_Stop();
		}

		Check(SameRuns(defaultBeside, aloneDefault) && SameRuns(playerBeside, aloneFar), "step " + std::to_string(step) + ": the editor's own play beside a TrackPlayer, each as it is alone");

		// the near track ends after 3.75 s: where the frames reach past it it has stopped playing, the far one (a loop) never stops
		Check(aloneFar.back().goes && (step * (int64_t)frames < 4 * 65536 || !aloneDefault.back().goes), "step " + std::to_string(step) + ": the near track has stopped playing once its 3.75 s are past, the far one (a loop) still plays");
	}

	// A TrackPlayer started at another scale never moves the editor's own scale (what TrackPlay_ObjectPlace reads): the editor's play at 1.0, a player at 0.37 beside it, ObjectPlace still reads at 1.0
	{
		TrackPose pose;
		int32_t before[3], after[3];

		TrackData const odd = MakeTrack(12345, -6789, 40, false);   // places that a scale other than 1 cuts to a whole number differently, so a changed scale shows in PoseAtStart

		TrackPlay_Start(near, 1.0, &pose, nullptr);
		TrackPlay_ObjectPlace(odd, 1, true, before);

		TrackPlayer other;

		other.Start(near, 0.37, &pose);
		TrackPlay_ObjectPlace(odd, 1, true, after);
		TrackPlay_Stop();

		Check(memcmp(before, after, sizeof(before)) == 0 && before[0] != 0, "a TrackPlayer started at scale 0.37 beside the editor's play at 1 leaves the level scale the editor's play set (what ObjectPlace reads) at 1 (" + std::to_string(before[0]) + " before and " + std::to_string(after[0]) + " after)");
	}

	// let go, and again; and a track of no section
	{
		TrackPlayer player;
		TrackPose pose, first;
		TrackData empty;

		Check(!player.Start(empty, scale, &pose) && !player.Playing(), "a track with no section is refused and plays nothing");
		Check(player.Start(near, scale, &first), "a player starts");
		player.Step(65536, &pose);
		player.Stop();
		Check(!player.Playing() && !player.Step(1000, &pose), "after Stop it plays nothing and a Step says so");
		Check(player.Start(near, scale, &pose) && Same(pose, first), "and starts again at the start, as the first time");
	}

	printf("%d checks, %d failed\n", checks, checksFailed);
	return checksFailed == 0 ? 0 : 1;
}
