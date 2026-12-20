// check-waterfall.js <water records> <waterfall records> [<the first waterfall's 12 numbers> [<its texture's name>]], run IN a folder holding saved.rif (the copy the editor saved): what
// acceptance-waterfall-save.txt wrote of the waterfalls (the owner's Waterfall (AvPx), 2026-11-29), read from the file itself, BESIDE the water (Dietrich, 2026-11-29).
// IT TAKES NO PATH (Snyk Code's path rule, javascript/PT, as check-water.js): the scenario copies the file into the editor's edited folder and runs it there.
// It passes (exit 0) when:
//   - the file reads: packed (REBCRIF1, unpacked the game's way) or plain (REBINFF2), its own size and every top chunk's honest;
//   - exactly ONE top chunk is AVPXDATA, and it is the LAST (Frost's rule: design-frost-ghost-chunk.md section 2);
//   - AVPXDATA holds that many AVPXWATR records and that many AVPXFALL records (no other kind), every size honest and a multiple of 4;
//   - each AVPXFALL is version 1 of 192 bytes (agreed with Frost, 11-29; openinteng/modes/object-placement/avpx_waterfall.h), its picture field as AVPXWATR's (1 to 127 printable letters, a
//     NUL and zeros with stock 0; all zeros with stock 1 to 5);
//   - given the 12 numbers (along, lip from, lip to, lip at, top y, bottom y, pours, scroll, alpha, spray, texture repeat, stock), the first waterfall holds exactly them;
//   - given a name after them (stock 0: the level's own picture, picked in the window Create opens, acceptance-waterfall-pick.txt), its texture is exactly that name, as
//     the level holds it (one word: no spaces; not a path).
// It prints each waterfall's numbers. Read only: it writes nothing.
// THE FILES ARE HOSTILE (Tao 3): read within a size limit, the unpack bounded and exactly the size its header says, every chunk inside its parent (check-water.js's
// reader, copied here so the check travels with its scenario).
'use strict';

const fs = require('fs');

const kFileMost = 64 * 1024 * 1024;
const kUnpackedMost = 256 * 1024 * 1024;
const kFallTextureBytes = 128;
const kFallRecordBytes = 12 + 13 * 4 + kFallTextureBytes;   // AVPXFALL version 1: 192
const kStockPictures = 5;

function refuse(why) {
	console.log('check-waterfall: FAILED: ' + why);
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

const args = process.argv.slice(2);
const numbersGiven = (args.length === 14 || args.length === 15) && args.slice(2, 14).every((w) => /^-?\d{1,9}$/.test(w));
const textureGiven = numbersGiven && args.length === 15 && /^[\x21-\x7e]{1,127}$/.test(args[14]);
if (!/^\d{1,2}$/.test(args[0] || '') || !/^\d{1,2}$/.test(args[1] || '') || !(args.length === 2 || (numbersGiven && (args.length === 14 || textureGiven)))) {
	console.log('usage: check-waterfall.js <water records> <waterfall records> [along from to at top bottom pours scroll alpha spray repeat stock [texture name]], in a folder holding saved.rif');
	process.exit(2);
}
const saved = level('saved.rif');
const top = chunks(saved, 12, saved.length, 'the copy');
const containers = top.filter((c) => c.name === 'AVPXDATA');

if (containers.length !== 1) refuse('the copy holds ' + containers.length + ' AVPXDATA chunks at the top, not one');

const container = top[top.length - 1];
if (container.name !== 'AVPXDATA') refuse('the copy\'s last top chunk is ' + container.name + ', not AVPXDATA');

const records = chunks(saved, container.at + 12, container.at + container.size, 'AVPXDATA', true);
const waters = records.filter((r) => r.name === 'AVPXWATR'), falls = records.filter((r) => r.name === 'AVPXFALL');
const others = records.filter((r) => r.name !== 'AVPXWATR' && r.name !== 'AVPXFALL');

if (others.length) refuse('AVPXDATA holds a record of another kind: ' + others.map((r) => r.name).join(' '));
if (waters.length !== Number(args[0])) refuse('AVPXDATA holds ' + waters.length + ' AVPXWATR records, not ' + args[0]);
if (falls.length !== Number(args[1])) refuse('AVPXDATA holds ' + falls.length + ' AVPXFALL records, not ' + args[1]);
console.log('check-waterfall: AVPXDATA is the last top chunk, holding ' + records.map((r) => r.name).join(' '));

falls.forEach((r, i) => {
	const version = r.size >= 16 ? saved.readInt32LE(r.at + 12) : null;
	if (r.size !== kFallRecordBytes || version !== 1) refuse('waterfall ' + (i + 1) + ' is ' + r.size + ' bytes, version ' + version + ': not AVPXFALL version 1 of ' + kFallRecordBytes);
	const n = []; for (let k = 0; k < 12; k++) n.push(saved.readInt32LE(r.at + 16 + 4 * k));
	const field = saved.subarray(r.at + 12 + 13 * 4, r.at + r.size);
	const stock = n[11];
	let look;
	if (stock >= 1 && stock <= kStockPictures) {
		if (field.some((b) => b !== 0)) refuse('waterfall ' + (i + 1) + ': stock ' + stock + ' with a texture field that is not all zeros');
		look = 'stock ' + stock;
	} else if (stock === 0) {
		const end = field.indexOf(0);
		if (end < 1 || end > kFallTextureBytes - 1 || field.subarray(end).some((b) => b !== 0) || field.subarray(0, end).some((b) => b < 32 || b > 126)) {
			refuse('waterfall ' + (i + 1) + ': its texture field is not 1 to 127 printable letters, a NUL and zeros');
		}
		look = 'texture ' + field.toString('latin1', 0, end);
	} else {
		refuse('waterfall ' + (i + 1) + ': stock ' + stock + ' is not 0 to ' + kStockPictures);
	}
	console.log('check-waterfall: waterfall ' + (i + 1) + ': ' + n.join(' ') + ' (along, lip from, to, at, top, bottom, pours, scroll, alpha, spray, repeat, stock), ' + look);
	if (i === 0 && numbersGiven && n.join(' ') !== args.slice(2, 14).map(Number).join(' ')) refuse('waterfall 1 holds ' + n.join(' ') + ', not ' + args.slice(2, 14).join(' '));
	if (i === 0 && textureGiven && look !== 'texture ' + args[14]) refuse('waterfall 1 shows ' + look + ', not texture ' + args[14]);
});
console.log('check-waterfall: OK');
