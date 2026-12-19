// See autolink_render_common.h. The code is autolink_render.cpp's (Written 2026-11-16 for AVP_OpenInteng), moved here 2026-12-19 unchanged but for what it held on the
// card. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".

#include "autolink_render_common.h"

#include <string.h>

#include "autolink_render.h"   // kAutoLinkMostRecords
#include "autolink_rules.h"

namespace host
{
	namespace
	{
		double const kCentreX = autolink_rules::kCentreX;   // FUN_0057f520's +0x2c (autolink_rules.h)
		double const kCentreY = autolink_rules::kCentreY;   // +0x30
		double const kLens = autolink_rules::kLens;         // +0x34 / +0x38: pixels to the unit of depth
		float const kNear = 100.0f;                          // NAMED (autolink_render.h)
		size_t const kMostTriangles = 4000000;               // 4 million (one stock level has under 100 000): a hostile shape can't make the buffer endless
	}

	void AutoLinkHeld::Clear()
	{
		corners.clear();
		firstOf.assign(1, 0);
	}

	bool AutoLinkHeld::Build(std::vector<PortalModule> const &records, size_t *leftOut, std::string *why)
	{
		size_t dropped = 0;

		Clear();

		// an ID is the record's number + 1 in the colour's low 24 bits; far fewer records than that are held (a hostile level could name millions), so no ID wraps onto another
		if (records.size() > kAutoLinkMostRecords)
		{
			*why = "AutoLink: the level has more than 1,000,000 records";
			return false;
		}

		// the origin: the first record's place, so every vertex is a difference of two numbers of the same level
		if (!records.empty())
		{
			for (int i = 0; i < 3; i++)
			{
				origin[i] = records[0].place[i];
			}
		}

		for (size_t n = 0; n < records.size(); n++)
		{
			PortalModule const &module = records[n];
			uint32_t const colour = 0xFF000000u | (uint32_t)((n + autolink_rules::kIdOfNumber) & 0x00FFFFFFu);   // FUN_004c6380: the number + 1

			for (size_t k = 0; module.shape && k < module.shape->polygons.size(); k++)
			{
				std::vector<int32_t> const &polygon = module.shape->polygons[k];
				std::vector<AutoLinkCorner> fan;

				for (int32_t const point : polygon)
				{
					if (point < 0 || (size_t)point * 3 + 2 >= module.shape->points.size())
					{
						fan.clear();
						dropped++;
						break;
					}

					AutoLinkCorner v;

					v.x = (float)((double)module.place[0] + module.shape->points[(size_t)point * 3] - origin[0]);
					v.y = (float)((double)module.place[1] + module.shape->points[(size_t)point * 3 + 1] - origin[1]);
					v.z = (float)((double)module.place[2] + module.shape->points[(size_t)point * 3 + 2] - origin[2]);
					v.colour = colour;
					fan.push_back(v);
				}

				// a polygon's corners as a fan of triangles (the shapes' polygons are flat and convex)
				for (size_t j = 1; j + 1 < fan.size(); j++)
				{
					if (corners.size() / 3 >= kMostTriangles)
					{
						*why = "AutoLink: the level has more than 4 million triangles";
						Clear();
						return false;
					}

					corners.push_back(fan[0]);
					corners.push_back(fan[j]);
					corners.push_back(fan[j + 1]);
				}
			}

			firstOf.push_back(corners.size() / 3);
		}

		if (leftOut)
		{
			*leftOut = dropped;
		}

		return true;
	}

	void AutoLink_PictureMatrices(AutoLinkView const &view, AutoLinkHeld const &held, std::vector<uint8_t> const &shown, float camera[4][4], float lens[4][4])
	{
		// The camera (AP-1..AP-6): a corner d (relative to the place) is seen at x = right . d, y = down . d, z = forward . d, the rows of the 16.16 matrix; Direct3D's y is up, so y is turned
		// over. The place is made relative to the vertices' origin.
		double row[9];

		for (int i = 0; i < 9; i++)
		{
			row[i] = view.turn[i] / 65536.0;
		}

		double const p[3] = { view.place[0] - held.origin[0], view.place[1] - held.origin[1], view.place[2] - held.origin[2] };

		memset(camera, 0, sizeof(float) * 16);

		// row-vector convention: (x y z 1) x M; column 0 the right row, 1 minus the down row, 2 the forward row
		for (int i = 0; i < 3; i++)
		{
			camera[i][0] = (float)row[i];
			camera[i][1] = (float)-row[3 + i];
			camera[i][2] = (float)row[6 + i];
		}

		camera[3][0] = (float)-(row[0] * p[0] + row[1] * p[1] + row[2] * p[2]);
		camera[3][1] = (float)(row[3] * p[0] + row[4] * p[1] + row[5] * p[2]);
		camera[3][2] = (float)-(row[6] * p[0] + row[7] * p[1] + row[8] * p[2]);
		camera[3][3] = 1.0f;

		// the far plane: the farthest drawn corner ahead of the camera (at least just past the near plane)
		double farthest = kNear * 2.0;

		for (size_t n = 0; n + 1 < held.firstOf.size() && n < shown.size(); n++)
		{
			if (!shown[n])
			{
				continue;
			}

			for (size_t v = held.firstOf[n] * 3; v < held.firstOf[n + 1] * 3; v++)
			{
				AutoLinkCorner const &c = held.corners[v];
				double const ahead = row[6] * (c.x - p[0]) + row[7] * (c.y - p[1]) + row[8] * (c.z - p[2]);

				farthest = ahead > farthest ? ahead : farthest;
			}
		}

		float const n = kNear, f = (float)(farthest * 1.01);

		memset(lens, 0, sizeof(float) * 16);

		// x on the screen = 160 + 160 x / z (FUN_0057f520: centre 160, 160 pixels to the unit): a clip x of x, with w = z, over the half width 160; y the same over the half height 120
		lens[0][0] = (float)(kLens / kCentreX);
		lens[1][1] = (float)(kLens / kCentreY);
		lens[2][2] = f / (f - n);
		lens[2][3] = 1.0f;
		lens[3][2] = -n * f / (f - n);
	}
}
