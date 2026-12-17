// movable_track_end.cpp: movable.h's adapter for a TRACK SECTION END in Track Editing: the place the object takes at the end of a section, and that end's turn, read and
// set on the track the editor holds (track_editor.h TrackEdit_SectionEnd / TrackEdit_SetSectionEnd, which put it as Finish End Pos Edit does: TrackData_SetEndTurn, then
// TrackData_FinishEnd). The track stays in memory, as every Track Editing change does; Stop Track Edit writes it, and the game's loader checks it then. Written 2026-11-18 by
// Melanikus (Frost) for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// WHICH ONE: ref.id is the object whose track is edited (it must be the editor's), ref.number the section. Only a section's END is moved: a section's start is the end of the
// one before it, and the first section's start is the object's own place (the placed object adapter's).
// The editor comes from movable_track_end.h (track_edit_screen.cpp gives it). With none, or no track held, or another object's, every ref is NoSuchThing.

#include "movable_track_end.h"

#include "movable.h"

#include <math.h>
#include <string.h>

#include "track_editor.h"

namespace host
{
	namespace
	{
		TrackEditor *heldEditor = nullptr;
		bool (*heldMarkerAt)(int32_t place[3], float turn[4]) = nullptr;   // the end edit's marker (movable_track_end.h); null: none given
		void (*heldMarkerPut)(int32_t const place[3]) = nullptr;

		// The end edit of this ref's own section, with a marker given: the gizmo works on the marker (called after Check)
		bool OnTheMarker(MovableRef const &ref)
		{
			return heldMarkerAt && heldMarkerPut && heldEditor->state == TrackState::EndEdit && (size_t)ref.number == heldEditor->current;
		}

		// Two turns the same to a hair (a turn and its negative are the same turn), as TrackEdit_SetSectionEnd tells them apart
		bool SameTurn(float const a[4], float const b[4])
		{
			double same = 0.0, opposite = 0.0;

			for (int i = 0; i < 4; i++)
			{
				same += fabs((double)a[i] - (double)b[i]);
				opposite += fabs((double)a[i] + (double)b[i]);
			}

			return same <= 1e-5 || opposite <= 1e-5;
		}

		// NothingOpen with no level; NoSuchThing unless the editor holds this object's track and it has that section
		MovableResult Check(OpenLevelFile *file, MovableRef const &ref)
		{
			if (!file)
			{
				return MovableResult::NothingOpen;
			}

			if (!heldEditor || !heldEditor->working || ref.number < 0 || (size_t)ref.number >= heldEditor->working->track.sections.size() ||
				memcmp(heldEditor->id, ref.id, sizeof(heldEditor->id)) != 0)
			{
				return MovableResult::NoSuchThing;
			}

			return MovableResult::Done;
		}
	}

	void MovableTrackEnd_UseEditor(TrackEditor *editor)
	{
		heldEditor = editor;
	}

	void MovableTrackEnd_UseMarker(bool (*markerAt)(int32_t place[3], float turn[4]), void (*markerPut)(int32_t const place[3]))
	{
		heldMarkerAt = markerAt;
		heldMarkerPut = markerPut;
	}

	MovableResult MovableTrackEnd_Get(OpenLevelFile *file, MovableRef const &ref, MovablePose *pose)
	{
		MovableResult const checked = Check(file, ref);

		if (checked != MovableResult::Done)
		{
			return checked;
		}

		MovablePose read;

		// in the end edit: where the marker is, the object drawn with it
		if (OnTheMarker(ref))
		{
			if (!heldMarkerAt(read.place, read.turn))
			{
				return MovableResult::NoSuchThing;
			}

			*pose = read;
			return MovableResult::Done;
		}

		if (!TrackEdit_SectionEnd(*heldEditor, (size_t)ref.number, read.place, read.turn))
		{
			return MovableResult::NoSuchThing;
		}

		*pose = read;
		return MovableResult::Done;
	}

	MovableResult MovableTrackEnd_Set(OpenLevelFile *file, MovableRef const &ref, MovablePose const &pose)
	{
		MovableResult const checked = Check(file, ref);

		if (checked != MovableResult::Done)
		{
			return checked;
		}

		// In the end edit the marker moves; Finish End Pos Edit (or Add Section) makes its place the end. A turn is the end's own at once, as in the other states, and the
		// marker then shows it: the marker's key turn since and a Jump To Start's turn are let go, as Finish End Pos Edit lets them go once it has taken them.
		if (OnTheMarker(ref))
		{
			int32_t markerPlace[3];
			float markerTurn[4];

			if (!heldMarkerAt(markerPlace, markerTurn))
			{
				return MovableResult::NoSuchThing;
			}

			if (!SameTurn(markerTurn, pose.turn))
			{
				int32_t held[3];
				float heldTurn[4];

				if (!TrackEdit_SectionEnd(*heldEditor, (size_t)ref.number, held, heldTurn) || !TrackEdit_SetSectionEnd(heldEditor, (size_t)ref.number, held, pose.turn))
				{
					return MovableResult::WriterRefused;
				}

				heldEditor->markerTurn[0] = heldEditor->markerTurn[1] = heldEditor->markerTurn[2] = 0.0;
				heldEditor->markerBaseSet = false;
			}

			heldMarkerPut(pose.place);
			return MovableResult::Done;
		}

		return TrackEdit_SetSectionEnd(heldEditor, (size_t)ref.number, pose.place, pose.turn) ? MovableResult::Done : MovableResult::WriterRefused;
	}
}
