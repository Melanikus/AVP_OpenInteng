// window_ring.h: THE TEXTURE WINDOW'S OWN TAKE-BACK RING (TM-15). Written 2026-12-28 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code". Pure: no game header.
//
// WHAT inteng DOES (dump-full-4: FUN_0055ff60 [19741] starts it, FUN_0055f7c0 [19516] records, FUN_0055f960 [19570] steps back, FUN_0055fc60 [19656] steps forward): the texture window keeps a ring of
// records of its own, apart from the polygon screen's edits ring. A record holds the window as it stood BEFORE a change: the texture number, the area (four numbers), the view (four numbers) and each
// node's two numbers: 9 + 2 n numbers for n nodes (the stride). The ring has room for kNumbers (5000) numbers, so 5000 / stride records: 294 for four nodes (stride 17), 333 for three (stride 15).
//   - Start (at the window's entry): when the stride differs from the one the ring has, it starts empty (oldest = position = 0, nothing stepped back) at the new stride; the same stride leaves it as it is.
//   - Record: clears the count of steps taken back, writes the window at the position, moves the position on one record (round the ring), and when it meets the oldest, the oldest is lost (the ring
//     holds one record fewer than its room: a full ring has room for 293 steps back at four nodes).
//   - Step back (the key , ): only with something to step back to (the position is not the oldest): the count of steps back goes up, the position goes back one record (round), and the record there is
//     SWAPPED with the window as it stands now. Because it is a swap, what the record then holds is the state that was just taken back from.
//   - Step forward (the key . ): only after a step back (the count is above 0): the count goes down, the record at the position is swapped with the window, and the position moves on one record.
//   A record made after steps back clears the count, so what lay ahead cannot be stepped forward to any more.
// OURS: this is the rules only, on numbers. The screen reads its window into a WindowState, asks the ring, and writes the state back (and lays the window out again), as inteng's swap is followed by
// FUN_00555dd0 / FUN_00555ad0 / FUN_005567b0.
#pragma once

#include <stddef.h>
#include <stdint.h>

#include <vector>

namespace host
{
	// The window as the ring keeps it
	struct WindowState
	{
		int32_t texture = 0;
		int32_t area[4] = { 0, 0, 0, 0 };
		int32_t view[4] = { 0, 0, 0, 0 };
		std::vector<float> nodes;   // x, y of each node: twice the node count, as the floats they are (a record holds their bits, so a node with a fraction, or none, comes back as it went)
	};

	class WindowRing
	{
	public:
		static int32_t const kNumbers = 5000;   // the ring's room in numbers (inteng's DAT_005fd6b0 = 0x1388)

		// The window's entry, with this many nodes: starts the ring empty at stride 9 + 2 n when that stride is not the one it has (true), else leaves it (false). A node count whose records do
		// not fit even once in kNumbers leaves the ring with no room: nothing is recorded or stepped.
		bool Start(size_t nodeCount);

		// A record of the window as it stands, before a change. False when the ring has no room, or the state has not the node count the ring was started with
		bool Record(WindowState const &now);

		// Step back / forward: swaps the record with *state. False (and *state as it was) when there is nothing to step to, or the state has not the ring's node count
		bool StepBack(WindowState *state);
		bool StepForward(WindowState *state);

		// The ring let go: empty, with no stride, so the next Start begins it afresh. inteng allocates the ring at the texture mode's entry (0x54bc8c, with the steps back, the stride and the position
		// zeroed, 0x54bca6-0x54bcb8) and frees it at its exit (0x54c530): it lives no longer than the mode, and so no longer than the level it was made on
		void Clear();

		size_t Stride() const { return stride; }
		size_t Records() const { return stride ? room / stride : 0; }      // how many records the ring has room for
		size_t StepsForwardOpen() const { return back; }                  // how many steps forward are open: the steps taken back since the last record (inteng's count of steps back)
		size_t Held() const;                                               // how many steps back are open: the records between the oldest and the position

	private:
		std::vector<int32_t> numbers;
		size_t stride = 0;
		size_t room = 0;       // numbers: (kNumbers / stride) * stride
		size_t position = 0;   // numbers
		size_t oldest = 0;     // numbers
		size_t back = 0;
	};
}
