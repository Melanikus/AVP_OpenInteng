// check-pieces-mark.js <a saved level> <shape number> <pieces> <file name key>: a saved level's shape holds that many pieces of its own (SUBSHAPEs in its SHPFRAGS), and the level's AVPXDATA holds an AVPXPCES
// record whose keys include one that begins with <file name key> and a bar. Written 2026-12-18 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
// Exit 0 when it all holds, 1 when not (and says what), 2 for a bad call. The level is read as hostile input: sizes checked, a file read whole within a size limit, a packed level unpacked by the game's own decoder
// (copied from water-surface/make-water-level.js, as make-hostile-level.js does).
'use strict';

const fs = require('fs');

const kFileMost = 64 * 1024 * 1024;
const kUnpackedMost = 256 * 1024 * 1024;

// ---- The game's Huffman package (huffman.hpp), unpacked the game's way; null when it isn't one (check-water.js unpack, unchanged)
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

function say(ok, text) {
	console.log((ok ? 'ok ' : 'FAILED ') + text);
	return ok;
}

function children(bytes, from, to) {
	const out = [];

	for (let at = from; at < to;) {
		if (to - at < 12) {
			return null;
		}

		const size = bytes.readInt32LE(at + 8);

		if (size < 12 || size > to - at) {
			return null;
		}

		out.push({ name: bytes.toString('latin1', at, at + 8), at, size });
		at += size;
	}

	return out;
}

if (process.argv.length < 6) {
	console.error('usage: check-pieces-mark.js <level> <shape number> <pieces> <file name key>');
	process.exit(2);
}

const [, , levelPath, numberText, piecesText, wanted] = process.argv;
const number = parseInt(numberText, 10), pieces = parseInt(piecesText, 10);
const stat = fs.statSync(levelPath);

if (!stat.isFile() || stat.size > kFileMost) {
	console.error('not a plain file within the size limit');
	process.exit(2);
}

let bytes = fs.readFileSync(levelPath);

if (bytes.toString('latin1', 0, 8) === 'REBCRIF1') {
	bytes = unpack(bytes);

	if (!bytes) {
		console.error('the packed level does not unpack');
		process.exit(2);
	}
}

const top = bytes.toString('latin1', 0, 8) === 'REBINFF2' ? children(bytes, 12, bytes.length) : null;

if (!top) {
	console.error('not a level that walks');
	process.exit(2);
}

let good = true;

// the shape of that number and its pieces
let found = 0, count = -1;

for (const chunk of top) {
	if (chunk.name !== 'REBSHAPE') {
		continue;
	}

	const inside = children(bytes, chunk.at + 12, chunk.at + chunk.size);
	const head = inside ? inside.find((c) => c.name === 'SHPHEAD1') : null;

	if (!head || bytes.readInt32LE(head.at + 12 + 20) !== number) {
		continue;
	}

	found++;

	const frags = inside.find((c) => c.name === 'SHPFRAGS');
	const kids = frags ? children(bytes, frags.at + 12, frags.at + frags.size) : [];

	count = kids ? kids.filter((c) => c.name === 'SUBSHAPE').length : -1;
}

good = say(found === 1, 'shape ' + number + ' is in the level once (' + found + ')') && good;
good = say(count === pieces, 'it holds ' + pieces + ' pieces of its own (' + count + ')') && good;

// the mark
const block = top.filter((c) => c.name === 'AVPXDATA');
let keys = [];

if (block.length === 1) {
	for (const record of children(bytes, block[0].at + 12, block[0].at + block[0].size) || []) {
		if (record.name !== 'AVPXPCES') {
			continue;
		}

		let at = record.at + 12 + 8;
		const total = bytes.readInt32LE(record.at + 12 + 4);
		const end = record.at + record.size;

		for (let k = 0; k < total && at + 4 <= end; k++) {
			const length = bytes.readInt32LE(at);

			if (length < 3 || length > 511 || at + 4 + length > end) {
				break;
			}

			keys.push(bytes.toString('latin1', at + 4, at + 4 + length));
			at += 4 + ((length + 3) & ~3);
		}
	}
}

good = say(keys.some((k) => k.startsWith(wanted + '|')), 'the level\'s AVPXPCES record holds a key "' + wanted + '|...": ' + JSON.stringify(keys)) && good;
process.exit(good ? 0 : 1);
