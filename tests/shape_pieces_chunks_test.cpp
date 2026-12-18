// The test for src/model/shape_pieces_chunks.cpp: the slicer's pieces as the chunks a level holds a shape's own pieces in. Written 2026-12-18 for
// AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// The bytes are walked here by a walker of the test's own, and every expected number is worked out by hand or from the pieces given, never from
// the code under test:
//  1. one flat square piece, wound anticlockwise seen from +z: one SUBSHAPE holding SUBSHPHD, SHPRAWVT, SHPVNORM, SHPPNORM, SHPPOLYS, SHPUVCRD,
//     FRAGDATA, FRAGLOCN in that order, each of its size; the header's flags 0, number -1, counts, radius and box; the points as given; every
//     normal (0, 0, 1); the polygon's type and flags as given, its normal number 0, its corners then -1; FRAGDATA the count and 3 zeros;
//     FRAGLOCN the place and 4 zeros;
//  2. textured and untextured polygons mixed: each textured one gets a list of its own, numbered in polygon order, its colour word that number in
//     the top 16 bits and its picture in the low 15, the list holding its corners' u and v; an untextured one keeps its colour word;
//  3. a box cut into 6 by the slicer: one SUBSHAPE for each piece, each piece's points, counts, box and place as the piece holds them;
//  4. what is refused, each with words and the output left as it was: the slicer's own refusal, no pieces, a piece thrown 0 or 101 times, 101
//     throws in all, a piece with no polygon, a polygon of 2 or 5 corners, a corner that isn't a point, a textured polygon with no picture or one
//     past 32767, an untextured one with a picture, a u that isn't a number or lies too far, a point or a place past 2^24, a place within 16 mm of
//     the middle along every axis, too many points.

#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include <limits>
#include <string>
#include <vector>

#include "shape_pieces_chunks.h"
#include "shape_slicer.h"

using namespace model;

static int checksFailed = 0;
static int checksRun = 0;

static void Check(bool good, std::string const &what)
{
	printf("  %s  %s\n", good ? "ok" : "FAILED", what.c_str());
	checksRun++;

	if (!good)
	{
		checksFailed++;
	}
}

// ----- the test's own walk of the bytes -----

struct TestChunk
{
	std::string name;
	size_t payloadAt;
	size_t payloadSize;
};

static bool TestChildren(std::vector<char> const &bytes, size_t from, size_t to, std::vector<TestChunk> *out)
{
	out->clear();

	for (size_t at = from; at < to; )
	{
		if (to - at < 12)
		{
			return false;
		}

		int32_t size;
		memcpy(&size, bytes.data() + at + 8, 4);

		if (size < 12 || (size_t)size > to - at)
		{
			return false;
		}

		TestChunk const chunk = { std::string(bytes.data() + at, 8), at + 12, (size_t)size - 12 };
		out->push_back(chunk);
		at += (size_t)size;
	}

	return true;
}

static int32_t TestInt(std::vector<char> const &bytes, size_t at)
{
	int32_t value;
	memcpy(&value, bytes.data() + at, 4);
	return value;
}

static float TestFloat(std::vector<char> const &bytes, size_t at)
{
	float value;
	memcpy(&value, bytes.data() + at, 4);
	return value;
}

static std::string TestNames(std::vector<TestChunk> const &chunks)
{
	std::string names;

	for (TestChunk const &chunk : chunks)
	{
		names += (names.empty() ? "" : ",") + chunk.name;
	}

	return names;
}

// ----- pieces made by hand -----

static PiecePolygon TestPolygon(int corners, int32_t a, int32_t b, int32_t c, int32_t d)
{
	PiecePolygon polygon;
	int32_t const points[4] = { a, b, c, d };

	polygon.cornerCount = corners;

	for (int i = 0; i < corners && i < 4; i++)
	{
		polygon.corners[i].point = points[i];
	}

	polygon.engineType = 0;   // not textured
	polygon.flags = 0x20;
	polygon.colour = 0x1234;
	return polygon;
}

// One flat square, 0..10 on x and y at z 0, wound anticlockwise seen from +z
static ShapePiece TestSquare()
{
	ShapePiece piece;

	piece.mesh.points = { { 0, 0, 0 }, { 10, 0, 0 }, { 10, 10, 0 }, { 0, 10, 0 } };
	piece.mesh.polygons.push_back(TestPolygon(4, 0, 1, 2, 3));
	piece.place = { 100, -200, 300 };
	piece.count = 2;
	return piece;
}

static SliceResult TestResultOf(ShapePiece const &piece)
{
	SliceResult result;
	result.pieces.push_back(piece);
	return result;
}

// A refusal: false, words, and the output as it was
static void TestRefused(SliceResult const &result, std::string const &what)
{
	std::vector<char> chunks(5, 'k');
	std::string why;
	bool const made = PiecesAsChunks(result, &chunks, &why);

	Check(!made && !why.empty() && chunks == std::vector<char>(5, 'k'), "refused: " + what + " (" + why + ")");
}

// The box the slicer cuts: 0..400 x 0..200 x 0..100, every face textured with picture 3
static PieceMesh TestBox()
{
	PieceMesh box;
	box.points = { { 0, 0, 0 }, { 400, 0, 0 }, { 400, 200, 0 }, { 0, 200, 0 }, { 0, 0, 100 }, { 400, 0, 100 }, { 400, 200, 100 }, { 0, 200, 100 } };
	int32_t const faces[6][4] = { { 0, 3, 2, 1 }, { 4, 5, 6, 7 }, { 0, 1, 5, 4 }, { 3, 7, 6, 2 }, { 0, 4, 7, 3 }, { 1, 2, 6, 5 } };
	float const uv[4][2] = { { 0, 0 }, { 64, 0 }, { 64, 64 }, { 0, 64 } };

	for (int f = 0; f < 6; f++)
	{
		PiecePolygon polygon = TestPolygon(4, faces[f][0], faces[f][1], faces[f][2], faces[f][3]);

		polygon.engineType = 7;   // textured (chunk_type.cpp is_textured: 5, 6, 7, 21-25)
		polygon.picture = 3;
		polygon.colour = 0;

		for (int c = 0; c < 4; c++)
		{
			polygon.corners[c].u = uv[c][0];
			polygon.corners[c].v = uv[c][1];
		}

		box.polygons.push_back(polygon);
	}

	return box;
}

int main()
{
	printf("1. one flat square piece\n");
	{
		std::vector<char> chunks;
		std::string why;
		bool const made = PiecesAsChunks(TestResultOf(TestSquare()), &chunks, &why);
		std::vector<TestChunk> top, inside;

		Check(made, "the square is written (" + why + ")");
		Check(TestChildren(chunks, 0, chunks.size(), &top) && top.size() == 1 && top[0].name == "SUBSHAPE", "one SUBSHAPE, whole");

		if (top.size() == 1 && TestChildren(chunks, top[0].payloadAt, top[0].payloadAt + top[0].payloadSize, &inside) && inside.size() == 8)
		{
			Check(TestNames(inside) == "SUBSHPHD,SHPRAWVT,SHPVNORM,SHPPNORM,SHPPOLYS,SHPUVCRD,FRAGDATA,FRAGLOCN", "the children in order: " + TestNames(inside));
			Check(inside[0].payloadSize == 44 && inside[1].payloadSize == 48 && inside[2].payloadSize == 48 && inside[3].payloadSize == 12 &&
				inside[4].payloadSize == 36 && inside[5].payloadSize == 4 && inside[6].payloadSize == 16 && inside[7].payloadSize == 28,
				"the sizes: header 44, 4 points 48, 4 point normals 48, 1 polygon normal 12, 1 polygon 36, no list 4, FRAGDATA 16, FRAGLOCN 28");

			size_t const h = inside[0].payloadAt;
			Check(TestInt(chunks, h) == 0 && TestInt(chunks, h + 4) == -1 && TestInt(chunks, h + 8) == 4 && TestInt(chunks, h + 12) == 1,
				"the header: flags 0, number -1, 4 points, 1 polygon");
			// the radius: the farthest point from the origin, (10, 10, 0): sqrt(200)
			Check(fabs(TestFloat(chunks, h + 16) - (float)sqrt(200.0)) < 0.001f, "the header's radius is sqrt(200)");
			Check(TestInt(chunks, h + 20) == 10 && TestInt(chunks, h + 24) == 0 && TestInt(chunks, h + 28) == 10 && TestInt(chunks, h + 32) == 0 &&
				TestInt(chunks, h + 36) == 0 && TestInt(chunks, h + 40) == 0, "the header's box: x 10..0, y 10..0, z 0..0 (max then min)");

			int32_t const points[12] = { 0, 0, 0, 10, 0, 0, 10, 10, 0, 0, 10, 0 };
			bool samePoints = true;

			for (int i = 0; i < 12; i++)
			{
				samePoints = samePoints && TestInt(chunks, inside[1].payloadAt + 4 * (size_t)i) == points[i];
			}

			Check(samePoints, "the points as given");

			// (p1 - p0) x (p2 - p0) = (10, 0, 0) x (10, 10, 0) = (0, 0, 100): one long, (0, 0, 1), and every corner's normal the same
			bool allUp = true;

			for (int i = 0; i < 4; i++)
			{
				allUp = allUp && TestFloat(chunks, inside[2].payloadAt + 12 * (size_t)i) == 0.0f && TestFloat(chunks, inside[2].payloadAt + 12 * (size_t)i + 4) == 0.0f &&
					TestFloat(chunks, inside[2].payloadAt + 12 * (size_t)i + 8) == 1.0f;
			}

			Check(allUp, "every point normal is (0, 0, 1)");
			Check(TestFloat(chunks, inside[3].payloadAt) == 0.0f && TestFloat(chunks, inside[3].payloadAt + 4) == 0.0f && TestFloat(chunks, inside[3].payloadAt + 8) == 1.0f,
				"the polygon normal is (0, 0, 1)");

			size_t const p = inside[4].payloadAt;
			Check(TestInt(chunks, p) == 0 && TestInt(chunks, p + 4) == 0 && TestInt(chunks, p + 8) == 0x20 && TestInt(chunks, p + 12) == 0x1234,
				"the polygon: type 0, normal 0, flags 0x20, its colour word 0x1234 kept");
			Check(TestInt(chunks, p + 16) == 0 && TestInt(chunks, p + 20) == 1 && TestInt(chunks, p + 24) == 2 && TestInt(chunks, p + 28) == 3 && TestInt(chunks, p + 32) == -1,
				"the polygon's corners 0, 1, 2, 3, then -1");
			Check(TestInt(chunks, inside[5].payloadAt) == 0, "no texture list");
			Check(TestInt(chunks, inside[6].payloadAt) == 2 && TestInt(chunks, inside[6].payloadAt + 4) == 0 && TestInt(chunks, inside[6].payloadAt + 8) == 0 &&
				TestInt(chunks, inside[6].payloadAt + 12) == 0, "FRAGDATA: thrown 2 times, then 3 zeros");
			Check(TestInt(chunks, inside[7].payloadAt) == 100 && TestInt(chunks, inside[7].payloadAt + 4) == -200 && TestInt(chunks, inside[7].payloadAt + 8) == 300 &&
				TestInt(chunks, inside[7].payloadAt + 12) == 0 && TestInt(chunks, inside[7].payloadAt + 16) == 0 && TestInt(chunks, inside[7].payloadAt + 20) == 0 &&
				TestInt(chunks, inside[7].payloadAt + 24) == 0, "FRAGLOCN: (100, -200, 300), then 4 zeros");
		}
		else
		{
			Check(false, "the SUBSHAPE holds 8 chunks");
		}
	}

	printf("2. textured and untextured polygons mixed\n");
	{
		ShapePiece piece;
		piece.mesh.points = { { 0, 0, 0 }, { 10, 0, 0 }, { 10, 10, 0 }, { 0, 10, 0 }, { 0, 0, 10 } };

		PiecePolygon first = TestPolygon(3, 0, 1, 2, -1);
		first.engineType = 5;
		first.picture = 7;
		first.colour = 0;
		first.corners[0].u = 1.5f; first.corners[0].v = 2.5f;
		first.corners[1].u = 3.0f; first.corners[1].v = 4.0f;
		first.corners[2].u = -5.0f; first.corners[2].v = 6.0f;

		PiecePolygon second = TestPolygon(4, 0, 3, 4, 1);

		PiecePolygon third = TestPolygon(4, 3, 2, 4, 0);
		third.engineType = 24;
		third.picture = 0x7fff;
		third.colour = 0;
		third.corners[0].u = 10; third.corners[1].u = 11; third.corners[2].u = 12; third.corners[3].u = 13;
		third.corners[0].v = 20; third.corners[1].v = 21; third.corners[2].v = 22; third.corners[3].v = 23;

		piece.mesh.polygons = { first, second, third };
		piece.place = { 0, 16, 0 };

		std::vector<char> chunks;
		std::string why;
		std::vector<TestChunk> top, inside;
		bool const made = PiecesAsChunks(TestResultOf(piece), &chunks, &why);

		Check(made, "the mixed piece is written (" + why + ")");

		if (made && TestChildren(chunks, 0, chunks.size(), &top) && top.size() == 1 &&
			TestChildren(chunks, top[0].payloadAt, top[0].payloadAt + top[0].payloadSize, &inside) && inside.size() == 8)
		{
			size_t const p = inside[4].payloadAt;
			Check(TestInt(chunks, p + 12) == 7 && TestInt(chunks, p + 36 + 12) == 0x1234 && TestInt(chunks, p + 72 + 12) == ((1 << 16) | 0x7fff),
				"the colour words: list 0 and picture 7; 0x1234 kept; list 1 and picture 32767");
			Check(TestInt(chunks, p + 16 + 12) == -1 && TestInt(chunks, p + 16 + 16) == -1, "the triangle's corners end in -1, -1");

			// the lists: 2, then 3 corners (6 floats), then 4 corners (8 floats)
			size_t const l = inside[5].payloadAt;
			Check(inside[5].payloadSize == 4 + 4 + 24 + 4 + 32 && TestInt(chunks, l) == 2, "two lists, 68 bytes");
			Check(TestInt(chunks, l + 4) == 3 && TestFloat(chunks, l + 8) == 1.5f && TestFloat(chunks, l + 12) == 2.5f && TestFloat(chunks, l + 24) == -5.0f &&
				TestFloat(chunks, l + 28) == 6.0f, "list 0: the triangle's 3 corners' places");
			Check(TestInt(chunks, l + 32) == 4 && TestFloat(chunks, l + 36) == 10.0f && TestFloat(chunks, l + 40) == 20.0f && TestFloat(chunks, l + 60) == 13.0f &&
				TestFloat(chunks, l + 64) == 23.0f, "list 1: the textured quad's 4 corners' places");
		}
		else
		{
			Check(false, "the mixed piece walks");
		}
	}

	printf("3. a box cut into 6 by the slicer\n");
	{
		SliceSettings settings;
		settings.pieces = 6;
		settings.seed = 7;
		SliceResult const sliced = SliceShape(TestBox(), settings);

		Check(sliced.refused.empty() && sliced.pieces.size() >= 6, "the slicer gives " + std::to_string(sliced.pieces.size()) + " pieces (" + sliced.refused + ")");

		std::vector<char> chunks;
		std::string why;
		std::vector<TestChunk> top;
		bool const made = PiecesAsChunks(sliced, &chunks, &why);

		Check(made && TestChildren(chunks, 0, chunks.size(), &top) && top.size() == sliced.pieces.size(), "one SUBSHAPE for each piece (" + why + ")");

		bool allAgree = top.size() == sliced.pieces.size();

		for (size_t i = 0; allAgree && i < top.size(); i++)
		{
			ShapePiece const &piece = sliced.pieces[i];
			std::vector<TestChunk> inside;

			if (!TestChildren(chunks, top[i].payloadAt, top[i].payloadAt + top[i].payloadSize, &inside) || inside.size() != 8)
			{
				allAgree = false;
				break;
			}

			int32_t most[3] = { INT32_MIN, INT32_MIN, INT32_MIN }, least[3] = { INT32_MAX, INT32_MAX, INT32_MAX };
			int textured = 0;

			for (size_t k = 0; k < piece.mesh.points.size(); k++)
			{
				int32_t const xyz[3] = { piece.mesh.points[k].x, piece.mesh.points[k].y, piece.mesh.points[k].z };

				for (int a = 0; a < 3; a++)
				{
					allAgree = allAgree && TestInt(chunks, inside[1].payloadAt + 12 * k + 4 * (size_t)a) == xyz[a];
					most[a] = xyz[a] > most[a] ? xyz[a] : most[a];
					least[a] = xyz[a] < least[a] ? xyz[a] : least[a];
				}
			}

			for (PiecePolygon const &polygon : piece.mesh.polygons)
			{
				textured += polygon.engineType == 7 ? 1 : 0;
			}

			size_t const h = inside[0].payloadAt;
			allAgree = allAgree && TestInt(chunks, h + 8) == (int32_t)piece.mesh.points.size() && TestInt(chunks, h + 12) == (int32_t)piece.mesh.polygons.size() &&
				TestInt(chunks, h + 20) == most[0] && TestInt(chunks, h + 24) == least[0] && TestInt(chunks, h + 28) == most[1] && TestInt(chunks, h + 32) == least[1] &&
				TestInt(chunks, h + 36) == most[2] && TestInt(chunks, h + 40) == least[2] && TestInt(chunks, inside[5].payloadAt) == textured &&
				TestInt(chunks, inside[7].payloadAt) == piece.place.x && TestInt(chunks, inside[7].payloadAt + 4) == piece.place.y &&
				TestInt(chunks, inside[7].payloadAt + 8) == piece.place.z && TestInt(chunks, inside[6].payloadAt) == 1;
		}

		Check(allAgree, "each piece's points, counts, box, lists and place as the piece holds them");
	}

	printf("4. what is refused\n");
	{
		SliceResult refusedBySlicer = TestResultOf(TestSquare());
		refusedBySlicer.refused = "a reason";
		TestRefused(refusedBySlicer, "the slicer's own refusal");
		TestRefused(SliceResult(), "no pieces");

		ShapePiece piece = TestSquare();
		piece.count = 0;
		TestRefused(TestResultOf(piece), "a piece thrown 0 times");
		piece.count = 101;
		TestRefused(TestResultOf(piece), "a piece thrown 101 times");

		SliceResult many;
		piece.count = 50;
		many.pieces.push_back(piece);
		piece.count = 51;
		many.pieces.push_back(piece);
		TestRefused(many, "101 throws in all");

		piece = TestSquare();
		piece.mesh.polygons.clear();
		TestRefused(TestResultOf(piece), "a piece with no polygon");

		piece = TestSquare();
		piece.mesh.polygons[0].cornerCount = 2;
		TestRefused(TestResultOf(piece), "a polygon of 2 corners");
		piece.mesh.polygons[0].cornerCount = 5;
		TestRefused(TestResultOf(piece), "a polygon of 5 corners");

		piece = TestSquare();
		piece.mesh.polygons[0].corners[2].point = 4;
		TestRefused(TestResultOf(piece), "a corner past the points");
		piece.mesh.polygons[0].corners[2].point = -1;
		TestRefused(TestResultOf(piece), "a corner of -1");

		piece = TestSquare();
		piece.mesh.polygons[0].engineType = 7;
		piece.mesh.polygons[0].picture = -1;
		TestRefused(TestResultOf(piece), "a textured polygon with no picture");
		piece.mesh.polygons[0].picture = 0x8000;
		TestRefused(TestResultOf(piece), "a picture past 32767");
		piece.mesh.polygons[0].picture = 1;
		piece.mesh.polygons[0].corners[1].u = std::numeric_limits<float>::quiet_NaN();
		TestRefused(TestResultOf(piece), "a u that isn't a number");
		piece.mesh.polygons[0].corners[1].u = 16384.0f;
		TestRefused(TestResultOf(piece), "a u past 16383");

		piece = TestSquare();
		piece.mesh.polygons[0].picture = 5;
		TestRefused(TestResultOf(piece), "an untextured polygon with a picture");

		piece = TestSquare();
		piece.mesh.points[1].x = (1 << 24) + 1;
		TestRefused(TestResultOf(piece), "a point past 2^24");

		piece = TestSquare();
		piece.place.z = -(1 << 24) - 1;
		TestRefused(TestResultOf(piece), "a place past 2^24");

		piece = TestSquare();
		piece.place = { 15, -15, 15 };
		TestRefused(TestResultOf(piece), "a place within 16 mm of the middle along every axis (0 0 0 at a level's least scale, 1/16)");

		piece = TestSquare();
		piece.mesh.points.resize((size_t)kMostPiecePoints + 1, PiecePoint{ 1, 1, 1 });
		TestRefused(TestResultOf(piece), "more points than a shape may have");

		std::string why;
		bool const madeNowhere = PiecesAsChunks(TestResultOf(TestSquare()), nullptr, &why);   // called first, so the words below hold its answer
		Check(!madeNowhere && !why.empty(), "refused: nowhere to write (" + why + ")");
	}

	printf("%d checks, %d failed\n", checksRun, checksFailed);

	if (checksRun == 0)
	{
		printf("nothing was checked\n");
		return 1;
	}

	return checksFailed == 0 ? 0 : 1;
}
