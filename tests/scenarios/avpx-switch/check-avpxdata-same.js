// check-avpxdata-same.js, run IN a folder holding opened.rif (the level as the scenario made it, before the editor opened it) and saved.rif (the copy
// the editor saved): passes (exit 0) when the two files hold the same AvPx data, byte for byte. Written 2026-12-18 for the AvPx switch's scene,
// acceptance-avpx-off-save-keeps-data.txt; it reads a packed level too since 2026-12-26, when every save of the editor's began to pack its file.
//   node check-avpxdata-same.js                 the two files' whole AVPXDATA chunks are the same, as AvPx=0 must keep them
//                                               (openinteng/engine/level/avpx_switch.h: a save with the switch off keeps the level's AvPx data as read)
//   node check-avpxdata-same.js AVPXSHIP 1000   only the records of that one kind are compared, in their order: both files hold the same number of
//                                               them, at least one, each the same bytes; the number, when given, is the fewest bytes the first one may
//                                               be (acceptance-sky-ship-record.txt: a ship's record holds its whole shape, so a short one is no ship)
// IT TAKES NO PATH (Snyk Code's path rule, javascript/PT, as water-surface/check-water.js): the scenario copies the two files into the editor's edited
// folder and runs it there. The kind is only ever compared with the files' own letters. Read only: it writes nothing.
// THE FILES ARE HOSTILE (Tao 3): each is read within a size limit, the unpack is bounded and must give exactly the size its header says, every top
// chunk's size must be at least its 12-byte heading and end inside the file, and a record's must also be a multiple of 4 and end inside AVPXDATA
// (openinteng/engine/level/avpx_data.h). The unpacker is the game's own (avpx/engine/files/huffman.cpp), as water-surface/check-water.js has it, unchanged.
'use strict';

const fs = require('fs');

const kFileMost = 64 * 1024 * 1024;
const kUnpackedMost = 256 * 1024 * 1024;

function refuse(why) {
	console.log('check-avpxdata-same: FAILED: ' + why);
	process.exit(1);
}

const kind = process.argv.length > 2 ? process.argv[2] : '';
const fewestBytes = process.argv.length > 3 ? Number(process.argv[3]) : 12;

if (process.argv.length > 4 || (kind !== '' && !/^AVPX[A-Z0-9]{4}$/.test(kind)) || !Number.isInteger(fewestBytes) || fewestBytes < 12) {
	console.log('check-avpxdata-same: bad call: node check-avpxdata-same.js [a record\'s kind, AVPX and four more letters [the fewest bytes of the first one]]');
	process.exit(2);
}

// ---- The game's Huffman package (huffman.hpp), unpacked the game's way; null when it isn't one (water-surface/check-water.js unpack, unchanged)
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

// The file's AVPXDATA chunk, heading included, exactly as the level holds it once unpacked; refused when the file isn't a level, a size lies, or it
// holds no AVPXDATA or more than one (AvPx reads the first; two would make "the same" mean nothing)
function avpxData(name) {
	let size = 0;

	try {
		size = fs.statSync(name).size;
	} catch (e) {
		refuse(name + ' can\'t be read: ' + e.code);
	}

	if (size > kFileMost) refuse(name + ' is ' + size + ' bytes, more than ' + kFileMost);
	const raw = fs.readFileSync(name);
	if (raw.length !== size) refuse(name + ' changed while it was read');
	const tag = raw.toString('latin1', 0, 8);
	const bytes = tag === 'REBINFF2' ? raw : tag === 'REBCRIF1' ? unpack(raw) : null;
	if (!bytes || bytes.length < 12 || bytes.toString('latin1', 0, 8) !== 'REBINFF2') refuse(name + ' is neither a packed nor a plain level, or doesn\'t unpack whole');
	if (bytes.readInt32LE(8) !== bytes.length) refuse(name + ' says it is ' + bytes.readInt32LE(8) + ' bytes, and it is ' + bytes.length);

	let found = null;
	let count = 0;

	for (let at = 12; at < bytes.length;) {
		if (bytes.length - at < 12) refuse(name + ': a chunk heading is cut short at byte ' + at);
		const chunkSize = bytes.readInt32LE(at + 8);
		if (chunkSize < 12 || chunkSize > bytes.length - at) refuse(name + ': the chunk at byte ' + at + ' has a size that lies (' + chunkSize + ')');
		if (bytes.toString('latin1', at, at + 8) === 'AVPXDATA') {
			count++;
			found = bytes.subarray(at, at + chunkSize);
		}
		at += chunkSize;
	}

	if (count !== 1) refuse(name + ' holds ' + count + ' AVPXDATA chunks, not one');
	return found;
}

// The records of the one kind asked for, each heading included, in the block's order; every record of the block is walked and its size checked
function recordsOfKind(block, name) {
	const found = [];

	for (let at = 12; at < block.length;) {
		if (block.length - at < 12) refuse(name + ': a record\'s heading is cut short at byte ' + at + ' of AVPXDATA');
		const recordSize = block.readInt32LE(at + 8);
		if (recordSize < 12 || recordSize % 4 !== 0 || recordSize > block.length - at) refuse(name + ': the record at byte ' + at + ' of AVPXDATA has a size that lies (' + recordSize + ')');
		if (block.toString('latin1', at, at + 8) === kind) found.push(block.subarray(at, at + recordSize));
		at += recordSize;
	}

	return found;
}

// Where two runs of bytes first differ, for the words of a refusal
function firstDifferent(a, b) {
	let first = 0;
	while (first < a.length && first < b.length && a[first] === b[first]) first++;
	return first;
}

const opened = avpxData('opened.rif');
const saved = avpxData('saved.rif');

if (kind === '') {
	if (!opened.equals(saved)) refuse('AVPXDATA is ' + opened.length + ' bytes as opened and ' + saved.length + ' as saved, first different at byte ' + firstDifferent(opened, saved) + ' of the chunk');
	console.log('check-avpxdata-same: AVPXDATA the same, byte for byte (' + saved.length + ' bytes)');
} else {
	const before = recordsOfKind(opened, 'opened.rif');
	const after = recordsOfKind(saved, 'saved.rif');

	if (before.length === 0) refuse('opened.rif holds no ' + kind + ' record: nothing to compare');
	if (before.length !== after.length) refuse('opened.rif holds ' + before.length + ' ' + kind + ' record(s) and saved.rif ' + after.length);
	if (before[0].length < fewestBytes) refuse('the first ' + kind + ' record is ' + before[0].length + ' bytes, fewer than ' + fewestBytes);

	before.forEach((record, n) => {
		if (!record.equals(after[n])) refuse(kind + ' record ' + (n + 1) + ' is ' + record.length + ' bytes as opened and ' + after[n].length + ' as saved, first different at byte ' + firstDifferent(record, after[n]) + ' of the record');
	});

	console.log('check-avpxdata-same: ' + before.length + ' ' + kind + ' record(s) the same, byte for byte (the first is ' + before[0].length + ' bytes)');
}
