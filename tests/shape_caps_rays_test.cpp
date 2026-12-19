// A measure of the slicer's caps from outside the slicer: does each cap lie on the shape's material? Written 2026-12-18 for AVP_OpenInteng.
// AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// WHY: with "Close an open shape's cuts too" (SliceSettings::capOpenShapes) the slicer decides from the cut's own outline which faces of a cut
// are solid. A wrong decision is a lid across a room, worse than a cut left open. This test asks the shape itself, by another way: from the
// middle of a cap, 200 rays go out in every direction, and the first polygon of the shape each ray meets is looked at. A polygon met from
// behind (its outside faces away from the ray's start) says the start is inside material; one met from the front says it is in the open; a
// ray that meets nothing went out through a hole. A cap whose rays say "inside" more than "open" sits on material.
//
// It is a measure, not a proof: an open shape can fool it both ways (geometry inside other geometry, a face running on through another part's
// material). So it never fails a cap; it lists the caps it doubts, for a person to look at. What it does fail is its own controls: the hut
// (walls 50 mm thick, open at its floor) cut by the slicer must have every cap read inside, a point inside its wall inside, and the middle of
// its room in the open. A measure that can't tell those apart measures nothing.
//
// SEAMS: where an open shape's cut crossed itself, the slicer splits it at a new point (shape_slicer.h, CutMesh), the one corner of the caps
// that the faces the cut went through don't have: a seam. A cap with such a corner (one no face of its piece has, lying along a face's edge
// within 1.5 mm, away from its ends) is counted and measured on its own, so a rule that makes seams is measured as the rest are. Controls: the
// hut's caps have none (its joins, the open edges, are no seam); two slabs whose faces cross, cut across, have some, every one inside.
//
// USE: shape_caps_rays_test.exe [<level .rif>...]. With no level: the controls only (as the unit test runner runs it). With levels: every
// shape of each, sliced as the editor slices with the box ticked (12 pieces, seed 1, cuts closed, open shapes' cuts closed too), every cap
// measured; the counts, and each cap read as more in the open than inside, are printed (level, shape number, the cap's area and middle, the
// rays). Run on copies of levels: the test opens them only to read.

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <string>
#include <vector>

#include <windows.h>

#include "chunk.hpp"
#include "chunk_object.hpp"
#include "chunk_shape.hpp"
#include "mishchnk.hpp"
#include "level_file.h"
#include "shape_model.h"
#include "shape_pieces_chunks.h"
#include "avpx_pieces_mark.h"
#include "shape_update.h"
#include "shape_pieces_write.h"
#include "shape_slicer.h"
#include "uv_model.h"

using model::PieceMesh;
using model::PiecePoint;
using model::PiecePolygon;
using model::ShapePiece;
using model::SliceResult;
using model::SliceSettings;

static int checksFailed = 0;
static int checksRun = 0;

static void Check(bool good, std::string const &what)
{
	checksRun++;
	checksFailed += good ? 0 : 1;
	printf("  %s  %s\n", good ? "ok" : "FAILED", what.c_str());
}

// ---- Stand-ins for the parts of the game the chunk code calls: files are read by Windows' own

HANDLE avp_CreateFile(const char *name, DWORD access, DWORD share, LPSECURITY_ATTRIBUTES security, DWORD creation, DWORD flags, HANDLE model)
{
	return CreateFileA(name, access, share, security, creation, flags, model);
}

DWORD avp_GetFileAttributes(const char *name)
{
	return GetFileAttributesA(name);
}

void avp_MessageBox(const char *message, int)
{
	printf("  the game's code says: %s\n", message ? message : "");
}

void avp_exit(int code)
{
	printf("  FAILED  the game's code stopped the program (code %d)\n", code);
	exit(code ? code : 1);
}

void LogErrorStringC(const char *)
{
}

void Sound_ForgetAddressesInside(const void *, size_t)
{
}

// ---- the rays

int const kRays = 200;

// What the rays from one place say
struct Rays
{
	int inside = 0;    // met a polygon from behind
	int open = 0;      // met a polygon from the front
	int escaped = 0;   // met nothing
};

// The rays from (x, y, z) against every polygon of the mesh (each as a fan of triangles from its first corner). The ways are spread evenly over
// the whole sphere (a spiral by the golden angle), the same on every run. A meeting nearer than half a millimetre is the start's own polygon, not
// counted.
static Rays RaysFrom(PieceMesh const &mesh, double x, double y, double z)
{
	Rays rays;

	for (int r = 0; r < kRays; r++)
	{
		double const up = 1 - 2 * (r + 0.5) / kRays;
		double const round = sqrt(1 - up * up);
		double const turn = r * 2.399963229728653;
		double const way[3] = { round * cos(turn), round * sin(turn), up };
		double nearest = 1e300;
		int met = 0;

		for (PiecePolygon const &polygon : mesh.polygons)
		{
			PiecePoint const &p0 = mesh.points[(size_t)polygon.corners[0].point];

			for (int k = 1; k + 1 < polygon.cornerCount; k++)
			{
				PiecePoint const &p1 = mesh.points[(size_t)polygon.corners[k].point];
				PiecePoint const &p2 = mesh.points[(size_t)polygon.corners[k + 1].point];
				double const e1[3] = { (double)p1.x - p0.x, (double)p1.y - p0.y, (double)p1.z - p0.z };
				double const e2[3] = { (double)p2.x - p0.x, (double)p2.y - p0.y, (double)p2.z - p0.z };
				double const across[3] = { way[1] * e2[2] - way[2] * e2[1], way[2] * e2[0] - way[0] * e2[2], way[0] * e2[1] - way[1] * e2[0] };
				double const det = e1[0] * across[0] + e1[1] * across[1] + e1[2] * across[2];

				if (fabs(det) < 1e-9)
				{
					continue;   // the ray runs along the triangle
				}

				double const from[3] = { x - p0.x, y - p0.y, z - p0.z };
				double const u = (from[0] * across[0] + from[1] * across[1] + from[2] * across[2]) / det;

				if (u < 0 || u > 1)
				{
					continue;
				}

				double const up2[3] = { from[1] * e1[2] - from[2] * e1[1], from[2] * e1[0] - from[0] * e1[2], from[0] * e1[1] - from[1] * e1[0] };
				double const v = (way[0] * up2[0] + way[1] * up2[1] + way[2] * up2[2]) / det;

				if (v < 0 || u + v > 1)
				{
					continue;
				}

				double const t = (e2[0] * up2[0] + e2[1] * up2[1] + e2[2] * up2[2]) / det;

				if (t <= 0.5 || t >= nearest)
				{
					continue;
				}

				// the triangle's outside by the right hand (shape_hull.h): met from behind when it faces along the ray
				double const out[3] = { e1[1] * e2[2] - e1[2] * e2[1], e1[2] * e2[0] - e1[0] * e2[2], e1[0] * e2[1] - e1[1] * e2[0] };
				nearest = t;
				met = out[0] * way[0] + out[1] * way[1] + out[2] * way[2] > 0 ? 1 : -1;
			}
		}

		(met > 0 ? rays.inside : met < 0 ? rays.open : rays.escaped)++;
	}

	return rays;
}

// One cap of the slicer's pieces: its middle (the average of its corners) in the shape's own space, its area, and whether it has a seam
struct Cap
{
	double middle[3] = { 0, 0, 0 };
	double area = 0;
	bool seam = false;
};

// Whether the point p of mesh is a seam: no face of the mesh (a polygon that is not a cap) has it as a corner, and it lies along an edge of
// one, within 1.5 mm of it and more than a millimetre from both its ends
static bool Seam(PieceMesh const &mesh, int32_t p)
{
	for (PiecePolygon const &polygon : mesh.polygons)
	{
		for (int k = 0; !polygon.fromCut && k < polygon.cornerCount; k++)
		{
			if (polygon.corners[k].point == p)
			{
				return false;
			}
		}
	}

	PiecePoint const &at = mesh.points[(size_t)p];

	for (PiecePolygon const &polygon : mesh.polygons)
	{
		for (int k = 0; !polygon.fromCut && k < polygon.cornerCount; k++)
		{
			PiecePoint const &a = mesh.points[(size_t)polygon.corners[k].point];
			PiecePoint const &b = mesh.points[(size_t)polygon.corners[(k + 1) % polygon.cornerCount].point];
			double const d[3] = { (double)b.x - a.x, (double)b.y - a.y, (double)b.z - a.z };
			double const w[3] = { (double)at.x - a.x, (double)at.y - a.y, (double)at.z - a.z };
			double const length = sqrt(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);

			if (length < 3)
			{
				continue;
			}

			double const along = (w[0] * d[0] + w[1] * d[1] + w[2] * d[2]) / length;
			double const off = sqrt(fmax(0.0, w[0] * w[0] + w[1] * w[1] + w[2] * w[2] - along * along));

			if (along > 1 && along < length - 1 && off <= 1.5)
			{
				return true;
			}
		}
	}

	return false;
}

// The caps of one part (in its own space, moved by place into the shape's)
static void AddCapsOf(PieceMesh const &mesh, PiecePoint const &place, std::vector<Cap> *caps)
{
	for (PiecePolygon const &polygon : mesh.polygons)
	{
		if (!polygon.fromCut || polygon.cornerCount < 3)
		{
			continue;
		}

		Cap cap;
		PiecePoint const &a = mesh.points[(size_t)polygon.corners[0].point];

		for (int k = 0; k < polygon.cornerCount; k++)
		{
			PiecePoint const &p = mesh.points[(size_t)polygon.corners[k].point];
			cap.middle[0] += (double)(p.x + place.x) / polygon.cornerCount;
			cap.middle[1] += (double)(p.y + place.y) / polygon.cornerCount;
			cap.middle[2] += (double)(p.z + place.z) / polygon.cornerCount;
			cap.seam = cap.seam || Seam(mesh, polygon.corners[k].point);
		}

		for (int k = 1; k + 1 < polygon.cornerCount; k++)
		{
			PiecePoint const &b = mesh.points[(size_t)polygon.corners[k].point];
			PiecePoint const &c = mesh.points[(size_t)polygon.corners[k + 1].point];
			double const u[3] = { (double)b.x - a.x, (double)b.y - a.y, (double)b.z - a.z };
			double const v[3] = { (double)c.x - a.x, (double)c.y - a.y, (double)c.z - a.z };
			double const n[3] = { u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0] };
			cap.area += 0.5 * sqrt(n[0] * n[0] + n[1] * n[1] + n[2] * n[2]);
		}

		caps->push_back(cap);
	}
}

static std::vector<Cap> CapsOf(SliceResult const &result)
{
	std::vector<Cap> caps;

	for (ShapePiece const &piece : result.pieces)
	{
		AddCapsOf(piece.mesh, piece.place, &caps);
	}

	return caps;
}

// The editor's slice with "Close an open shape's cuts too" ticked: 12 pieces, seed 1
static SliceResult SlicedAsTheEditor(PieceMesh const &mesh, int pieces)
{
	SliceSettings settings;
	settings.pieces = pieces;
	settings.seed = 1;
	settings.closeCuts = true;
	settings.capOpenShapes = true;
	return model::SliceShape(mesh, settings);
}

// ---- the controls

static PiecePolygon MadeQuad(int32_t a, int32_t b, int32_t c, int32_t d)
{
	PiecePolygon polygon;
	polygon.cornerCount = 4;
	int32_t const corners[4] = { a, b, c, d };

	for (int i = 0; i < 4; i++)
	{
		polygon.corners[i].point = corners[i];
	}

	polygon.engineType = 0;
	polygon.colour = 0x1234;
	return polygon;
}

// A box from (low, low, low) to (high, floorY, high) with no face at y = floorY, each face's outside by the right hand pointing out of the box
// (or into it, otherWay)
static void AddFloorlessBox(PieceMesh *mesh, int32_t low, int32_t high, int32_t floorY, bool otherWay)
{
	int32_t const first = (int32_t)mesh->points.size();
	int32_t const x0 = low, y0 = low, z0 = low, x1 = high, y1 = floorY, z1 = high;
	mesh->points.insert(mesh->points.end(), {
		{ x0, y0, z0 }, { x1, y0, z0 }, { x1, y1, z0 }, { x0, y1, z0 },
		{ x0, y0, z1 }, { x1, y0, z1 }, { x1, y1, z1 }, { x0, y1, z1 },
	});
	int32_t const faces[5][4] = {
		{ 0, 3, 2, 1 },   // z0, facing -z
		{ 4, 5, 6, 7 },   // z1, facing +z
		{ 0, 1, 5, 4 },   // y0, facing -y
		{ 0, 4, 7, 3 },   // x0, facing -x
		{ 1, 2, 6, 5 },   // x1, facing +x
	};

	for (int32_t const *face : faces)
	{
		mesh->polygons.push_back(otherWay ? MadeQuad(first + face[3], first + face[2], first + face[1], first + face[0])
			: MadeQuad(first + face[0], first + face[1], first + face[2], first + face[3]));
	}
}

static void Controls()
{
	printf("the controls: the hut, walls and roof 50 mm thick, open at its floor (y = 1000)\n");
	PieceMesh hut;
	AddFloorlessBox(&hut, 0, 1000, 1000, false);
	AddFloorlessBox(&hut, 50, 950, 1000, true);

	Rays const wall = RaysFrom(hut, 25, 500, 500);
	Rays const room = RaysFrom(hut, 500, 500, 500);
	Check(wall.inside > wall.open, "a point inside the hut's wall reads inside (" + std::to_string(wall.inside) + " inside, " + std::to_string(wall.open) +
		" in the open, " + std::to_string(wall.escaped) + " out through a hole)");
	Check(room.open > room.inside, "the middle of the hut's room reads in the open (" + std::to_string(room.inside) + " inside, " + std::to_string(room.open) +
		" in the open, " + std::to_string(room.escaped) + " out through a hole)");

	SliceResult const sliced = SlicedAsTheEditor(hut, 6);
	std::vector<Cap> const caps = CapsOf(sliced);
	int insideCaps = 0;

	for (Cap const &cap : caps)
	{
		Rays const rays = RaysFrom(hut, cap.middle[0], cap.middle[1], cap.middle[2]);
		insideCaps += rays.inside > rays.open ? 1 : 0;
	}

	int seamCaps = 0;

	for (Cap const &cap : caps)
	{
		seamCaps += cap.seam ? 1 : 0;
	}

	Check(sliced.refused.empty() && !caps.empty() && insideCaps == (int)caps.size(), "the hut sliced into 6: every cap reads inside (" +
		std::to_string(insideCaps) + " of " + std::to_string(caps.size()) + ")");
	Check(seamCaps == 0, "the hut's caps have no seam: its joins, the open edges, are none (" + std::to_string(seamCaps) + ")");

	// two slabs whose faces cross (as shape_slicer_test 17): A from y 0 to 1000, its top from z 140 down to 100; B from y 200 to 800, z 120
	// to 220; each face a strip from x 0 to 1000. Cut across at x = 500, the two crossings are seams, and the caps with them read inside.
	printf("the controls: two slabs whose faces cross, cut across\n");
	int32_t const edges[8][4] = {
		{ 0, 0, 1000, 0 }, { 1000, 0, 1000, 100 }, { 1000, 100, 0, 140 }, { 0, 140, 0, 0 },
		{ 200, 120, 800, 120 }, { 800, 120, 800, 220 }, { 800, 220, 200, 220 }, { 200, 220, 200, 120 },
	};
	PieceMesh slabs;

	for (int32_t const *edge : edges)
	{
		int32_t const first = (int32_t)slabs.points.size();
		slabs.points.insert(slabs.points.end(), { { 0, edge[0], edge[1] }, { 0, edge[2], edge[3] }, { 1000, edge[2], edge[3] }, { 1000, edge[0], edge[1] } });
		slabs.polygons.push_back(MadeQuad(first, first + 1, first + 2, first + 3));
	}

	PieceMesh front, back;
	std::vector<model::CutLine> lines;
	std::string why;
	model::OpenCut open;
	bool const cut = model::CutMesh(slabs, model::SlicePlane{ 1, 0, 0, 500 }, true, &front, &back, &lines, &why, true, &open);
	std::vector<Cap> slabCaps;
	AddCapsOf(front, PiecePoint{ 0, 0, 0 }, &slabCaps);
	AddCapsOf(back, PiecePoint{ 0, 0, 0 }, &slabCaps);
	int slabSeams = 0, slabSeamsInside = 0;

	for (Cap const &cap : slabCaps)
	{
		if (cap.seam)
		{
			Rays const rays = RaysFrom(slabs, cap.middle[0], cap.middle[1], cap.middle[2]);
			slabSeams++;
			slabSeamsInside += rays.inside > rays.open ? 1 : 0;
		}
	}

	Check(cut && slabSeams > 0 && slabSeamsInside == slabSeams, "the slabs' caps with a seam all read inside (" + std::to_string(slabSeamsInside) + " of " +
		std::to_string(slabSeams) + ", of " + std::to_string(slabCaps.size()) + " caps)");
}

// ---- a level's shapes, by the level's own bytes: each REBSHAPE's number (its SHPHEAD1's file ID, +20 in its data)

static std::vector<int32_t> ShapeNumbers(std::vector<char> const &image)
{
	std::vector<int32_t> numbers;

	if (image.size() < 12 || memcmp(image.data(), "REBINFF2", 8) != 0)
	{
		return numbers;
	}

	for (size_t at = 12; at + 12 <= image.size(); )
	{
		int32_t size;
		memcpy(&size, image.data() + at + 8, 4);

		if (size < 12 || (size_t)size > image.size() - at)
		{
			break;   // the level's walk ends at a chunk that doesn't fit (the loader has read it already; this is only the test's own list)
		}

		if (memcmp(image.data() + at, "REBSHAPE", 8) == 0)
		{
			for (size_t child = at + 12; child + 12 <= at + (size_t)size; )
			{
				int32_t inner;
				memcpy(&inner, image.data() + child + 8, 4);

				if (inner < 12 || (size_t)inner > at + (size_t)size - child)
				{
					break;
				}

				if (memcmp(image.data() + child, "SHPHEAD1", 8) == 0 && inner >= 12 + 24)
				{
					int32_t number;
					memcpy(&number, image.data() + child + 12 + 20, 4);
					numbers.push_back(number);
					break;
				}

				child += (size_t)inner;
			}
		}

		at += (size_t)size;
	}

	return numbers;
}

static void Level(char const *path)
{
	printf("level %s\n", path);
	OpenLevelFile open;
	std::vector<char> image;

	if (open.Open(path) != LevelOpenResult::Opened || !open.Level() || !open.BuildLevel(image))
	{
		Check(false, std::string("the level opens: ") + path);
		return;
	}

	int shapes = 0, openShapes = 0, capsAll = 0, capsInside = 0, capsOpen = 0, capsEven = 0, seams = 0, seamsInside = 0, seamsOpen = 0, seamsEven = 0;
	double seamsOpenArea = 0;

	for (int32_t const number : ShapeNumbers(image))
	{
		PieceMesh mesh;
		std::string why;

		if (!host::ShapePieces_MeshOf(&open, number, &mesh, &why))
		{
			continue;
		}

		shapes++;
		SliceResult const sliced = SlicedAsTheEditor(mesh, 12);

		if (!sliced.refused.empty() || !sliced.openShell)
		{
			continue;
		}

		openShapes++;

		for (Cap const &cap : CapsOf(sliced))
		{
			Rays const rays = RaysFrom(mesh, cap.middle[0], cap.middle[1], cap.middle[2]);
			capsAll++;
			capsInside += rays.inside > rays.open ? 1 : 0;
			capsEven += rays.inside == rays.open ? 1 : 0;

			if (cap.seam)
			{
				seams++;
				seamsInside += rays.inside > rays.open ? 1 : 0;
				seamsEven += rays.inside == rays.open ? 1 : 0;
				seamsOpen += rays.open > rays.inside ? 1 : 0;
				seamsOpenArea += rays.open > rays.inside ? cap.area : 0;
			}

			if (rays.open > rays.inside)
			{
				capsOpen++;
				printf("  doubted%s: shape %d, a cap of %.0f mm2 at (%.0f %.0f %.0f): %d inside, %d in the open, %d out through a hole\n", cap.seam ? " (a seam)" : "",
					(int)number, cap.area, cap.middle[0], cap.middle[1], cap.middle[2], rays.inside, rays.open, rays.escaped);
			}
		}
	}

	printf("  %d shapes, %d of them open; %d caps: %d read inside, %d even, %d more in the open (listed above)\n", shapes, openShapes, capsAll, capsInside,
		capsEven, capsOpen);
	printf("  of them with a seam: %d caps: %d read inside, %d even, %d more in the open (%.0f mm2, listed above as \"a seam\")\n", seams, seamsInside,
		seamsEven, seamsOpen, seamsOpenArea);
	Check(shapes > 0, std::string("the level's shapes are read: ") + path);
}

int main(int argc, char **argv)
{
	printf("shape_caps_rays_test\n");
	Controls();

	for (int i = 1; i < argc; i++)
	{
		Level(argv[i]);
	}

	printf("%d checks, %d failed\n", checksRun, checksFailed);

	if (checksRun == 0)
	{
		printf("FAILED nothing was tested\n");
		return 1;
	}

	return checksFailed == 0 ? 0 : 1;
}
