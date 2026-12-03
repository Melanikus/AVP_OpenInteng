// check-riders.js <how many track objects carry riders> [<number> <name>], run IN a folder holding saved.rif (the level the editor saved): what the save wrote
// of AvPx's riders, read from the file itself (Vasquez, 2026-12-02, the owner's train: Track Properties' fifth box, "Carries riders (AvPx)"; avpx_ride.h).
// IT TAKES NO PATH (Snyk Code's path rule, as rain/check-rain.js): the scenario copies the file into the editor's edited folder and runs it there. It passes
// (exit 0) when:
//   - the file reads: packed (REBCRIF1, unpacked the game's way) or plain (REBINFF2), its own size and every top chunk's honest;
//   - with riders: exactly ONE top chunk is AVPXDATA, it is the LAST, and it holds that many AVPXRIDE records; with none: no AVPXRIDE record at all;
//   - each AVPXRIDE record is Frost's version 1 (AvP-docs review/avpxride-record-frost.md section 1): 84 bytes, version 1, a number from 0 to 65535 named once,
//     and a name of 1 to 63 printable letters, a NUL, then zeros;
//   - with a number and a name: that record is there, and it is BYTE FOR BYTE the record Frost's golden writer makes for them (ghost-append.js "ride <index>
//     <name>": "AVPXRIDE", 84, 1, the number, the name padded with zeros to 64).
// Records of other kinds (the water's, the rain's) are counted and named, not checked. Read only: it writes nothing.
// THE FILES ARE HOSTILE (Tao 3): each is read within a size limit, the unpack is bounded and must give exactly the size its header says, and every chunk's size
// must lie inside its parent. The unpacker and the chunk walk are check-rain.js's, copied unchanged so the check travels with its scenario ({scenariodir}).
'use strict';

const fs = require('fs');

const kFileMost = 64 * 1024 * 1024;
const kUnpackedMost = 256 * 1024 * 1024;

function refuse(why) {
	console.log('check-riders: FAILED: ' + why);
	process.exit(1);
}

// ---- The game's Huffman package (huffman.hpp), unpacked the game's way; null when it isn't one (tools/make-message-numbers.js unpack, unchanged)
const MAX_DEPTH = 11, HEADER = 8 + 4 + 4 + 4 * MAX_DEPTH + 256;
function unpack(file) {
	if (file.length < HEADER) return null;
	const size = file.readInt32LE(12);
	const counts = []; for (let n = 0; n < MAX_DEPTH; n++) counts.push(file.readInt32LE(16 + 4 * n));
	const list = file.subarray(16 + 4 * MAX_DEPTH, HEADER);
	const dataBytes = file.length - HEADER;
	if (size < 0 || size > kUnpackedMost || size > dataBytes * 8) return null;
	let space = 0; for (let n = 0; n < MAX_DEPTH; n++) { if (counts[n] < 0) return null; space += counts[n] * 2 ** (MAX_DEPTH - 1 - n); }
	if (space < 2 ** MAX_DEPTH) return null;
	const table = new Int32Array(1 << MAX_DEPTH);
	(function makeTable() {
		let lenbits = 0, repcount = 1 << MAX_DEPTH, repspace = 1, thisdepth = 0, depthbit = 4, p = 255, o = 0, d = 0;
		for (;;) {
			do { lenbits++; depthbit <<= 1; repspace <<= 1; repcount >>= 1; } while (!(thisdepth = counts[d++]));
			do {
				let temp = p < 0 ? 0xff : (lenbits | (list[p--] << 8));
				let out = o >> 2, count = repcount;
				do { table[out] = temp; out += repspace; } while (--count);
				temp = depthbit;
				do { temp >>= 1; if (temp & 3) return; o ^= temp; } while (!(o & temp));
			} while (--thisdepth);
		}
	})();
	const words = Math.floor(dataBytes / 4);
	const out = Buffer.alloc(size);
	let dest = 0, available = 0, reserve = 0, wid = 0, bits = 0, resbits = 0, source = 0;
	do {
		available += wid;
		let fill = 31 - available;
		bits = (bits << fill) >>> 0;
		if (fill > reserve) {
			fill -= reserve;
			available += reserve;
			if (reserve) bits = ((bits >>> reserve) | (resbits << (32 - reserve))) >>> 0;
			resbits = source >= words ? 0 : file.readUInt32LE(HEADER + 4 * source++);
			reserve = 32;
		}
		bits = ((bits >>> fill) | (resbits << (32 - fill))) >>> 0;
		resbits = resbits >>> fill;
		reserve -= fill;
		available = 31;
		let entry = table[(bits >>> 1) & ((1 << MAX_DEPTH) - 1)];
		for (;;) {
			wid = entry & 0xff;
			available -= wid;
			if (!(available >= 0 && dest !== size)) break;
			bits = bits >>> wid;
			out[dest++] = (entry >> 8) & 0xff;
			entry = table[(bits >>> 1) & ((1 << MAX_DEPTH) - 1)];
		}
	} while (available > -32 && dest !== size);
	return dest === size ? out : null;
}

function level(file) {
	let raw;
	try {
		const st = fs.statSync(file);
		if (!st.isFile() || st.size > kFileMost) refuse(file + ' is no file, or bigger than ' + kFileMost + ' bytes');
		raw = fs.readFileSync(file);
	} catch (e) {
		refuse(file + ' can\'t be read (' + e.code + ')');
	}
	const tag = raw.toString('latin1', 0, 8);
	const data = tag === 'REBINFF2' ? raw : tag === 'REBCRIF1' ? unpack(raw) : null;
	if (!data || data.length < 12 || data.toString('latin1', 0, 8) !== 'REBINFF2') refuse(file + ' is neither a packed nor a plain level, or doesn\'t unpack whole');
	if (data.readInt32LE(8) !== data.length) refuse(file + ': its own size ' + data.readInt32LE(8) + ' is not its ' + data.length + ' bytes');
	return data;
}

// The chunks from start to end: name, place, size; every size at least 12 and inside the parent (a multiple of 4 where `four`)
function chunks(data, start, end, what, four) {
	const list = [];
	for (let at = start; at < end;) {
		if (end - at < 12) refuse(what + ': a chunk heading at byte ' + at + ' is cut short');
		const size = data.readInt32LE(at + 8);
		if (size < 12 || size > end - at || (four && size % 4 !== 0)) refuse(what + ': the chunk at byte ' + at + ' has a size (' + size + ') that can\'t be real');
		list.push({ name: data.toString('latin1', at, at + 8), at, size });
		at += size;
	}
	return list;
}

const kRideNameBytes = 64;                            // AVPXRIDE's name field: the name, a NUL, then zeros
const kRideRecordBytes = 12 + 2 * 4 + kRideNameBytes; // AVPXRIDE version 1, 84 bytes (src/host/avpx_ride.h, Frost's design)

// The record Frost's golden writer makes for this number and name (ghost-append.js ride): the heading, version 1, the number, the name padded to 64
function golden(index, name) {
	const b = Buffer.alloc(kRideRecordBytes);
	b.write('AVPXRIDE', 0, 'latin1');
	b.writeInt32LE(kRideRecordBytes, 8);
	b.writeInt32LE(1, 12);
	b.writeInt32LE(index, 16);
	b.write(name, 20, 'latin1');
	return b;
}

const countText = process.argv[2];
const firstText = process.argv[3];
const firstName = process.argv.slice(4).join(' ');
if (!/^[0-9]{1,2}$/.test(countText || '') || Number(countText) > 32 || (firstText !== undefined && (!/^[0-9]{1,5}$/.test(firstText) || !/^[ -~]{1,63}$/.test(firstName)))) {
	console.log('usage: check-riders.js <how many track objects carry riders, 0 to 32> [<number> <its name>], in a folder holding saved.rif');
	process.exit(2);
}
const wanted = Number(countText);
const saved = level('saved.rif');
const top = chunks(saved, 12, saved.length, 'the copy');
const containers = top.filter((c) => c.name === 'AVPXDATA');
let records = [];

if (containers.length > 1) refuse('the copy holds ' + containers.length + ' AVPXDATA chunks at the top, not one');

if (containers.length === 1) {
	const container = top[top.length - 1];
	if (container.name !== 'AVPXDATA') refuse('the copy\'s last top chunk is ' + container.name + ', not AVPXDATA');
	records = chunks(saved, container.at + 12, container.at + container.size, 'AVPXDATA', true);
} else if (wanted > 0) {
	refuse('the copy holds no AVPXDATA, so no riders');
}

const rides = records.filter((r) => r.name === 'AVPXRIDE');
const others = records.filter((r) => r.name !== 'AVPXRIDE');

if (rides.length !== wanted) refuse('AVPXDATA holds ' + rides.length + ' AVPXRIDE records, not ' + wanted);

const numbers = new Set();
let named = false;
rides.forEach((r, i) => {
	const version = r.size >= 16 ? saved.readInt32LE(r.at + 12) : null;
	if (version !== 1 || r.size !== kRideRecordBytes) refuse('riders record ' + (i + 1) + ' is ' + r.size + ' bytes, version ' + version + ': not version 1 of ' + kRideRecordBytes);
	const index = saved.readInt32LE(r.at + 16);
	if (index < 0 || index > 65535) refuse('riders record ' + (i + 1) + ': object number ' + index + ' is not 0 to 65535');
	if (numbers.has(index)) refuse('riders record ' + (i + 1) + ': object number ' + index + ' is named twice');
	numbers.add(index);
	const field = saved.subarray(r.at + 20, r.at + 20 + kRideNameBytes);
	const end = field.indexOf(0);
	if (end < 1 || end > kRideNameBytes - 1 || field.subarray(end).some((b) => b !== 0) || field.subarray(0, end).some((b) => b < 32 || b > 126)) {
		refuse('riders record ' + (i + 1) + ': its name field is not 1 to 63 printable letters, a NUL and zeros');
	}
	const name = field.toString('latin1', 0, end);
	console.log('check-riders: riders record ' + (i + 1) + ': object number ' + index + ', "' + name + '"');
	if (firstText !== undefined && index === Number(firstText)) {
		if (name !== firstName) refuse('object number ' + index + ' is "' + name + '", not "' + firstName + '"');
		if (!saved.subarray(r.at, r.at + r.size).equals(golden(index, firstName))) refuse('object number ' + index + ': its record is not byte for byte the golden writer\'s');
		named = true;
	}
});
if (firstText !== undefined && !named) refuse('no riders record for object number ' + firstText + ' "' + firstName + '"');

console.log('check-riders: PASSED: ' + top.length + ' top chunks, ' + rides.length + ' riders record(s)' + (named ? ', the named one byte for byte the golden writer\'s' : '') +
	(others.length ? ', and ' + others.length + ' record(s) of other kinds (' + [...new Set(others.map((r) => r.name.replace(/[^ -~]/g, '?')))].join(', ') + ')' : ''));
