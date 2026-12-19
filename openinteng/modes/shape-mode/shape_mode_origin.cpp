// shape_mode_origin.cpp: see shape_mode_origin.h.

#include "shape_mode_origin.h"

namespace
{
	bool fromPlacement = false;
}

void host::ShapeMode_SetFromPlacement(bool value)
{
	fromPlacement = value;
}

bool host::ShapeMode_CameFromPlacement()
{
	return fromPlacement;
}
