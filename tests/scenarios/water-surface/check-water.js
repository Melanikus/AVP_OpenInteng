// check-water.js <how many surfaces>, run IN a folder holding saved.rif (the copy the editor saved): what acceptance-water-surface.txt's save wrote of the
// water, read from the file itself (Dietrich, 2026-11-29, the owner's Water Surface (AvPx)). IT TAKES NO PATH (Snyk Code's path rule, javascript/PT, as
// sound-import/check-export.js): the scenario copies the file into the editor's edited folder and runs it there. That every OTHER chunk is as it was is
// verify_level_same's to say (the scenario's save before the water and after it, with AVPXDATA dropped: a save moves every header's version counter on, so
// no byte compare of two saves can be done here). It passes (exit 0) when:
//   - the file reads: packed (REBCRIF1, unpacked the game's way) or plain (REBINFF2), its own size and every top chunk's honest;
//   - exactly ONE top chunk is AVPXDATA, and it is the LAST (Frost's rule: design-frost-ghost-chunk.md section 2);
//   - AVPXDATA holds that many AVPXWATR records, each version 1 or 2 of its version's exact size (172 or 188), every size honest and a multiple of 4.
// It prints each surface's numbers. Read only: it writes nothing.
// Added 2026-12-04 for the AvP port: AVPXWATR VERSION 2 (src/host/avpx_water.h) is read too, and "four <quad> <spread> <fade> <swell>" checks surface 1's
// four as the record holds them: all four 0 means its record must be version 1 (the one an AvPx from before version 2 draws), any other version 2.
// THE FILES ARE HOSTILE (Tao 3): each is read within a size limit, the unpack is bounded and must give exactly the size its header says, and every chunk's size
// must lie inside its parent. The unpacker is the game's own (3dc/win95/huffman.cpp), as tools/make-message-numbers.js has it (Vasquez's port), copied here so the
// check travels with its scenario ({scenariodir}).
'use strict';

const fs = require('fs');

const kFileMost = 64 * 1024 * 1024;
const kUnpackedMost = 256 * 1024 * 1024;
const kWaterTextureBytes = 128;                            // AVPXWATR's texture field: the name, a NUL, then zeros
const kWaterRecordBytes = 12 + 8 * 4 + kWaterTextureBytes;  // AVPXWATR version 1, 172 bytes (Frost's design table; src/host/avpx_water.h)
const kWaterRecordBytesV2 = kWaterRecordBytes + 4 * 4;      // version 2: version 1's, then quad size, ripple spread, ripple fade, swell speed (188)
const kWaterStockPictures = 5;                             // stock_water 1 to 5: AvPx's built-in stock water pictures (0: the level's own texture, named)

function refuse(why) {
	console.log('check-water: FAILED: ' + why);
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

// <how many surfaces> [stock <1..5> <repeat> | texture <name> <repeat> [at <x_min> <z_min> <x_max> <z_max> <y>]]: what surface 1 must show
// (acceptance-water-look.txt), and where it must lie (acceptance-water-trim.txt, Vasquez's SHOULD 1 on fb4f829d: the trimmed numbers read from the file itself);
// a name is given exactly as the level holds it (one word: no spaces). None of them is a path.
const countText = process.argv[2];
const wanted = process.argv.slice(3);
const lookGiven = wanted.length >= 3 && (wanted[0] === 'stock' || wanted[0] === 'texture') && /^\d{1,8}$/.test(wanted[2]);
const placeGiven = wanted.length === 9 && wanted[3] === 'at' && wanted.slice(4).every((w) => /^-?\d{1,8}$/.test(w));
const fourGiven = wanted.length === 5 && wanted[0] === 'four' && wanted.slice(1).every((w) => /^-?\d{1,10}$/.test(w));
if (!/^\d{1,2}$/.test(countText || '') || Number(countText) > 64 || !(wanted.length === 0 || fourGiven || (lookGiven && (wanted.length === 3 || placeGiven)))) {
	console.log('usage: check-water.js <how many surfaces, 0 to 64> [stock <1..5> <repeat> | texture <name> <repeat> [at <x_min> <z_min> <x_max> <z_max> <y>] | four <quad> <spread> <fade> <swell>], in a folder holding saved.rif');
	process.exit(2);
}
const saved = level('saved.rif');
const top = chunks(saved, 12, saved.length, 'the copy');
const containers = top.filter((c) => c.name === 'AVPXDATA');

if (containers.length !== 1) refuse('the copy holds ' + containers.length + ' AVPXDATA chunks at the top, not one');

const container = top[top.length - 1];
if (container.name !== 'AVPXDATA') refuse('the copy\'s last top chunk is ' + container.name + ', not AVPXDATA');

const records = chunks(saved, container.at + 12, container.at + container.size, 'AVPXDATA', true);
if (records.length !== Number(countText)) refuse('AVPXDATA holds ' + records.length + ' records, not ' + countText);

records.forEach((r, i) => {
	const version = r.size >= 16 ? saved.readInt32LE(r.at + 12) : null;
	if (r.name !== 'AVPXWATR' || !((version === 1 && r.size === kWaterRecordBytes) || (version === 2 && r.size === kWaterRecordBytesV2))) {
		refuse('record ' + (i + 1) + ' is ' + r.name + ' of ' + r.size + ' bytes, version ' + version + ': not AVPXWATR version 1 of ' + kWaterRecordBytes +
			' or version 2 of ' + kWaterRecordBytesV2);
	}
	const n = []; for (let k = 0; k < 7; k++) n.push(saved.readInt32LE(r.at + 16 + 4 * k));   // x min, z min, x max, z max, y, repeat, stock_water
	// the texture field (Frost's table): with stock_water 0, 1 to 127 printable letters, a NUL, then zeros; with stock_water 1 to 5, all zeros
	const field = saved.subarray(r.at + 12 + 8 * 4, r.at + kWaterRecordBytes);
	// version 2's four, after the texture field (none in version 1)
	const four = [];
	if (version === 2) for (let k = 0; k < 4; k++) four.push(saved.readInt32LE(r.at + kWaterRecordBytes + 4 * k));
	const stock = n[6];
	let look;
	if (stock >= 1 && stock <= kWaterStockPictures) {
		if (field.some((b) => b !== 0)) refuse('record ' + (i + 1) + ': stock water ' + stock + ' with a texture field that is not all zeros');
		look = 'stock water ' + stock;
	} else if (stock === 0) {
		const end = field.indexOf(0);
		if (end < 1 || end > kWaterTextureBytes - 1 || field.subarray(end).some((b) => b !== 0) || field.subarray(0, end).some((b) => b < 32 || b > 126)) {
			refuse('record ' + (i + 1) + ': its texture field is not 1 to 127 printable letters, a NUL and zeros');
		}
		look = 'texture ' + field.toString('latin1', 0, end);
	} else {
		refuse('record ' + (i + 1) + ': stock_water ' + stock + ' is not 0 to ' + kWaterStockPictures);
	}
	console.log('check-water: surface ' + (i + 1) + ': x ' + n[0] + ' to ' + n[2] + ', z ' + n[1] + ' to ' + n[3] + ', height ' + n[4] + ', repeat ' + n[5] + ', ' + look +
		', version ' + version + (version === 2 ? ' (quad size ' + four[0] + ', ripple spread ' + four[1] + ', ripple fade ' + four[2] + ', swell speed ' + four[3] + ')' : ''));
	if (i === 0 && fourGiven) {
		const want = wanted.slice(1).map(Number);
		const wantVersion = want.every((v) => v === 0) ? 1 : 2;
		const has = version === 2 ? four : [0, 0, 0, 0];
		if (version !== wantVersion || want.some((v, k) => v !== has[k])) {
			refuse('surface 1 is version ' + version + ' with ' + has.join(' ') + ', not version ' + wantVersion + ' with ' + want.join(' '));
		}
	}
	if (i === 0 && lookGiven) {
		const wantLook = wanted[0] === 'stock' ? 'stock water ' + wanted[1] : 'texture ' + wanted[1];
		if (look !== wantLook || n[5] !== Number(wanted[2])) refuse('surface 1 shows ' + look + ' every ' + n[5] + ', not ' + wantLook + ' every ' + wanted[2]);
		// x min, z min, x max, z max, y, as the record holds them (n is x min, z min, x max, z max, y, ...)
		const place = wanted.slice(4).map(Number);
		if (placeGiven && place.some((v, k) => v !== n[k])) refuse('surface 1 lies at ' + n.slice(0, 5).join(' ') + ', not ' + place.join(' '));
	}
});

console.log('check-water: PASSED: ' + top.length + ' top chunks, AVPXDATA the last and the only one, with ' + records.length + ' water surface(s)');
