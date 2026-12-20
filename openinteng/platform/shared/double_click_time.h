// double_click_time.h: the double-click time a person's desktop gives, held to what the editor can use. Written 2026-12-20 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt,
// "AVP_OpenInteng's own code".
//
// On Linux the time comes from the X server's resource database (platform_x11.h, X11Window_MultiClickMilliseconds), where anyone who can set a property on the screen's root window can put a number:
// it is input from outside (Tao 3). The range is the one Windows' own double-click slider allows, 200 to 900 milliseconds (our reading of "the range Windows allows": the slider's, not the
// 1 to 5000 that SetDoubleClickTime would take, a time of 1 ms making every double click impossible); nothing set, or a number below 1, is Windows' own default, 500.
#pragma once

#include <stdint.h>

// THE DRAG BOX (Windows: the box round a press, this wide and high, that a press may move in and still be a click). The desktop's distance (X's Net/DndDragThreshold) is how far from the press a pointer
// may go: the box is twice it, held to 2 to 64 pixels (our range: a box of 200 would make a drag impossible); nothing set, or below 1, is Windows' own default, 4.
namespace host
{
	int const kDragBoxLeast = 2;
	int const kDragBoxMost = 64;
	int const kDragBoxDefault = 4;

	inline int DragBox_Held(int thresholdFromOutside)
	{
		if (thresholdFromOutside < 1)
		{
			return kDragBoxDefault;
		}

		int const box = thresholdFromOutside > kDragBoxMost ? kDragBoxMost : thresholdFromOutside * 2;   // (above 64 the doubling is not made: no overflow from a huge number)

		return box < kDragBoxLeast ? kDragBoxLeast : (box > kDragBoxMost ? kDragBoxMost : box);
	}

	uint32_t const kDoubleClickLeast = 200;
	uint32_t const kDoubleClickMost = 900;
	uint32_t const kDoubleClickDefault = 500;

	inline uint32_t DoubleClickTime_Held(int fromOutside)
	{
		if (fromOutside < 1)
		{
			return kDoubleClickDefault;
		}

		uint32_t const asked = (uint32_t)fromOutside;

		return asked < kDoubleClickLeast ? kDoubleClickLeast : (asked > kDoubleClickMost ? kDoubleClickMost : asked);
	}
}
