// editor_screen_x11.h: the size of the X11 screen, asked before the editor's window is opened (editor_screen_x11.cpp says why). Written
// 2026-12-19 for AVP_OpenInteng (the beta.0 plan, piece C). AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".

#pragma once

// The default screen's width and height in pixels. False, with nothing written, when there is no X server to ask or its numbers are no
// screen's.
bool EditorScreenX11_Size(int *width, int *height);
