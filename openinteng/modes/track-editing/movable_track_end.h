// movable_track_end.h: where movable.h's TRACK SECTION END adapter (movable_track_end.cpp) finds the track being edited. Written 2026-11-18 by Melanikus (Frost) for
// AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// Track Editing keeps the track in memory while it is edited (track_editor.h TrackEditor::working) and writes it to the level only at Stop Track Edit, so a section end is
// not in the file to be read or written. The screen that owns the editor (track_edit_screen.cpp) gives it here once; a test gives its own.
#pragma once

#include <stdint.h>

namespace host
{
	struct TrackEditor;   // track_editor.h

	// The editor whose held track the adapter reads and changes; null: none (every ref is then NoSuchThing)
	void MovableTrackEnd_UseEditor(TrackEditor *editor);

	// THE END EDIT'S MARKER (Edit Section End Position). While a section's end is edited, the object is drawn at the end marker (the 3D cursor), and Finish End Pos Edit
	// or Add Section makes the marker's place the section's end. So in the end edit the gizmo shows and moves the marker, not the end the track holds; a turn is still
	// the end's own at once, as in the other states. markerAt gives the marker's place and turn (x y z w), false when there is none; markerPut puts its place. Given by
	// the screen that keeps the cursor (track_edit_screen.cpp); null (a test's): the end edit moves the held end, as the other states do. (Added 2026-12-17 for
	// AVP_OpenInteng, issue #167: the gizmo moved the held end while the object stayed at the marker, and Finish End Pos Edit then put the end back at the marker.)
	void MovableTrackEnd_UseMarker(bool (*markerAt)(int32_t place[3], float turn[4]), void (*markerPut)(int32_t const place[3]));
}
