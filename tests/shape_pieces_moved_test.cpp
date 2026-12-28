// The test for PieceMovedFrom in openinteng/engine/model/shape_pieces.h: whether a drag moved the piece it began on (SM-2: a press and release with no move is no hand edit). Written 2026-12-28 for
// AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code". Pure: no editor.

#include <stdio.h>

#include <string>

#include "shape_pieces.h"

using namespace model;

static int checks = 0;
static int failed = 0;

static void Check(bool good, char const *what)
{
	printf("  %s  %s\n", good ? "ok" : "FAILED", what);
	checks++;
	failed += good ? 0 : 1;
}

static ShapePiece Piece()
{
	ShapePiece piece;

	piece.place = { 100, 200, 300 };
	piece.mesh.points = { { 1, 2, 3 }, { 4, 5, 6 }, { 7, 8, 9 } };
	return piece;
}

int main()
{
	ShapePiece const start = Piece();
	int32_t const place[3] = { 100, 200, 300 };

	puts("a drag's piece against where the press found it");
	Check(!PieceMovedFrom(Piece(), place, start.mesh), "the piece where it was pressed, its points the same: no move");

	ShapePiece moved = Piece();

	moved.place.x += 1;
	Check(PieceMovedFrom(moved, place, start.mesh), "the place one unit along x: a move");
	moved = Piece();
	moved.place.y -= 1;
	Check(PieceMovedFrom(moved, place, start.mesh), "the place one unit along y: a move");
	moved = Piece();
	moved.place.z += 5000;
	Check(PieceMovedFrom(moved, place, start.mesh), "the place far along z: a move");

	moved = Piece();
	moved.mesh.points[2].z += 1;
	Check(PieceMovedFrom(moved, place, start.mesh), "one point of the mesh one unit off (a ring turned it): a move");
	moved = Piece();
	moved.mesh.points[0].x = 0;
	Check(PieceMovedFrom(moved, place, start.mesh), "the first point's x changed: a move");
	moved = Piece();
	moved.mesh.points.pop_back();
	Check(PieceMovedFrom(moved, place, start.mesh), "a point fewer: a move (the piece is not the one the press found)");

	moved = Piece();
	moved.place.x += 700;
	moved.place.x -= 700;
	Check(!PieceMovedFrom(moved, place, start.mesh), "dragged out and back to the same place: no net move, so no hand edit");

	moved = Piece();
	moved.mesh.points[1] = { 4, 5, 6 };
	Check(!PieceMovedFrom(moved, place, start.mesh), "a point set to the value it had: no move");

	ShapePiece none;
	int32_t const origin[3] = { 0, 0, 0 };

	none.place = { 0, 0, 0 };
	Check(!PieceMovedFrom(none, origin, none.mesh), "an empty piece against an empty start: no move");

	printf("%d checks, %d failed\n", checks, failed);

	return failed == 0 ? 0 : 1;
}
