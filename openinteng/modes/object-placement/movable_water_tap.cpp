// movable_water_tap.cpp: the mouse gizmo's adapter for a water source and a water drain (movable.h MovableKind::WaterSource and WaterDrain). Written 2026-12-27 for AVP_OpenInteng. AVP_OpenInteng's own code: see
// License.txt, "AVP_OpenInteng's own code".
//
// The ref's number is the tap's ID (the record's: unique in the level). Get reads the tap through WaterTaps_Read; Set changes that tap's place (and a source's turn) and writes the whole list through WaterTaps_Write, which
// refuses what the game's loader would leave out (a WriterRefused here: nothing was changed). A tap's place is held in the FILE'S units, the world's are the file's times the level's scale (local_scale).

#include "movable.h"

#include <math.h>

#include <vector>

#include "avpx_water_taps.h"
#include "water_tap_gizmo.h"   // WaterTapGizmo_WhyNotThere: a drag may not take a tap where the game would leave it out

extern double local_scale;   // the level's scale: the game's units are the file's times it (editor_shared.h)

namespace host
{
	namespace
	{
		double Scale()
		{
			return local_scale > 0.0 ? local_scale : 1.0;
		}
	}

	MovableResult MovableWaterTap_Get(OpenLevelFile *file, MovableRef const &ref, MovablePose *pose)
	{
		WaterTapsRead read;
		WaterTapsResult const result = WaterTaps_Read(file, &read);

		if (result == WaterTapsResult::NothingOpen)
		{
			return MovableResult::NothingOpen;
		}

		if (result != WaterTapsResult::Done)
		{
			return MovableResult::NoSuchThing;
		}

		for (WaterTapRecord::Tap const &tap : read.taps)
		{
			if (tap.id != ref.number)
			{
				continue;
			}

			MovablePose made;

			for (int i = 0; i < 3; i++)
			{
				double const world = (double)tap.place[i] * Scale();

				if (!(world >= -(double)kMovableMostPlace && world <= (double)kMovableMostPlace))
				{
					return MovableResult::PlaceRefused;
				}

				made.place[i] = (int32_t)lround(world);
			}

			if (tap.kind == WaterTapRecord::kSource)
			{
				for (int i = 0; i < 4; i++)
				{
					made.turn[i] = tap.turn[i];
				}
			}

			*pose = made;
			return MovableResult::Done;
		}

		return MovableResult::NoSuchThing;
	}

	MovableResult MovableWaterTap_Set(OpenLevelFile *file, MovableRef const &ref, MovablePose const &pose)
	{
		WaterTapsRead read;
		WaterTapsResult const result = WaterTaps_Read(file, &read);

		if (result == WaterTapsResult::NothingOpen)
		{
			return MovableResult::NothingOpen;
		}

		if (result != WaterTapsResult::Done)
		{
			return MovableResult::WriterRefused;
		}

		std::vector<WaterTapRecord::Tap> taps = read.taps;
		bool found = false;

		for (WaterTapRecord::Tap &tap : taps)
		{
			if (tap.id != ref.number)
			{
				continue;
			}

			for (int i = 0; i < 3; i++)
			{
				double const inFile = (double)pose.place[i] / Scale();

				tap.place[i] = (int32_t)lround(inFile);
			}

			if (tap.kind == WaterTapRecord::kSource)
			{
				for (int i = 0; i < 4; i++)
				{
					tap.turn[i] = pose.turn[i];
				}
			}

			found = true;
		}

		if (!found)
		{
			return MovableResult::NoSuchThing;
		}

		for (WaterTapRecord::Tap const &tap : taps)
		{
			if (tap.id != ref.number)
			{
				continue;
			}

			std::string const why = WaterTapGizmo_WhyNotThere(tap);

			if (!why.empty())
			{
				Movable_GiveWhyNot(why.c_str());   // outside the level's box, or a source with no room under it: the game leaves it out or pours nothing
				return MovableResult::WriterRefused;
			}
		}

		std::string why;

		return WaterTaps_Write(file, taps, &why) == WaterTapsResult::Done ? MovableResult::Done : MovableResult::WriterRefused;
	}
}
