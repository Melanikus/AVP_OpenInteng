// check-rain.js <how many rain modules>, run IN a folder holding saved.rif (the copy the editor saved): what acceptance-rain-flag.txt's save wrote of the rain,
// read from the file itself (Drake, 2026-11-29, the owner's fifth module flag, Rain (AvPx); avpx_rain.h). IT TAKES NO PATH (Snyk Code's path rule, as
// water-surface/check-water.js): the scenario copies the file into the editor's edited folder and runs it there. It passes (exit 0) when:
//   - the file reads: packed (REBCRIF1, unpacked the game's way) or plain (REBINFF2), its own size and every top chunk's honest;
//   - with rain modules: exactly ONE top chunk is AVPXDATA, it is the LAST, and it holds that many AVPXRAIN records, each version 1 (84) or 2 (88, with an intensity of 1 to 10000), a
//     module number from 0 to 65535 and a name of 1 to 63 printable letters, a NUL, then zeros; with none: no AVPXRAIN record at all.
// Records of other kinds (the water's) are counted and named, not checked. It prints each rain module. Read only: it writes nothing.
// THE FILES ARE HOSTILE (Tao 3): each is read within a size limit, the unpack is bounded and must give exactly the size its header says, and every chunk's size
// must lie inside its parent. The unpacker and the chunk walk are Dietrich's check-water.js's (the game's own huffman.cpp, Vasquez's port), copied here so
// the check travels with its scenario ({scenariodir}).
'use strict';

const fs = require('fs');

const kFileMost = 64 * 1024 * 1024;
const kUnpackedMost = 256 * 1024 * 1024;
const kRainNameBytes = 64;                           // AVPXRAIN's name field: the name, a NUL, then zeros
const kRainRecordBytes = 12 + 2 * 4 + kRainNameBytes; // AVPXRAIN version 1, 84 bytes (src/host/avpx_rain.h, agreed with Frost)

function refuse(why) {
	console.log('check-rain: FAILED: ' + why);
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

// check-rain.js <how many rain modules, 0 to 1024> [i=<hundredths>] [rest=<hundredths>] [numbers=<n,n,...>] [<number> <name>]: with a number, a rain module of
// that number and that name must be there (Vasquez's NIT 1 on 95d5c33a: checked, not only printed); the name is the rest of the words, joined by single
// spaces (a module's name may hold one: "canyon 18"). i= its intensity, rest= every other rain module's, in hundredths of a drop per 100 square metres,
// each of them then version 2 (the owner's rain intensity, 2026-11-30: what the editor writes). numbers= the rain modules' numbers, every one and no other
// (the owner's one-click auto rain, on every room since 2026-11-30: the rooms one click ticked)
const countText = process.argv[2];
let wantI = null, wantRest = null, wantNumbers = null;
const plain = [];
for (const word of process.argv.slice(3)) {
	if (/^(i|rest)=[0-9]{1,5}$/.test(word)) {
		const [key, value] = word.split('=');
		if (key === 'i') wantI = Number(value); else wantRest = Number(value);
	} else if (/^numbers=[0-9]{1,5}(,[0-9]{1,5}){0,1023}$/.test(word)) {
		wantNumbers = word.slice(8).split(',').map(Number);
	} else {
		plain.push(word);
	}
}
const firstText = plain[0];
const firstName = plain.slice(1).join(' ');
if (!/^[0-9]{1,4}$/.test(countText || '') || Number(countText) > 1024 || (plain.length > 0 && (!/^[0-9]{1,5}$/.test(firstText) || !/^[ -~]{1,63}$/.test(firstName))) ||
	(wantI !== null && plain.length === 0)) {
	console.log('usage: check-rain.js <how many rain modules, 0 to 1024> [i=<hundredths>] [rest=<hundredths>] [numbers=<n,n,...>] [<number> <its name>], in a folder holding saved.rif');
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
	refuse('the copy holds no AVPXDATA, so no rain');
}

const rain = records.filter((r) => r.name === 'AVPXRAIN');
const others = records.filter((r) => r.name !== 'AVPXRAIN');

if (rain.length !== wanted) refuse('AVPXDATA holds ' + rain.length + ' AVPXRAIN records, not ' + wanted);

const numbers = new Set();
let named = false;
rain.forEach((r, i) => {
	const version = r.size >= 16 ? saved.readInt32LE(r.at + 12) : null;
	// version 1: 84 bytes, no intensity; version 2: 88, the intensity after the name (src/host/avpx_rain.h)
	if (!((version === 1 && r.size === kRainRecordBytes) || (version === 2 && r.size === kRainRecordBytes + 4))) {
		refuse('rain record ' + (i + 1) + ' is ' + r.size + ' bytes, version ' + version + ': not version 1 of ' + kRainRecordBytes + ' or version 2 of ' + (kRainRecordBytes + 4));
	}
	const index = saved.readInt32LE(r.at + 16);
	if (index < 0 || index > 65535) refuse('rain record ' + (i + 1) + ': module number ' + index + ' is not 0 to 65535');
	if (numbers.has(index)) refuse('rain record ' + (i + 1) + ': module number ' + index + ' is named twice');
	numbers.add(index);
	const field = saved.subarray(r.at + 20, r.at + 20 + kRainNameBytes);
	const end = field.indexOf(0);
	if (end < 1 || end > kRainNameBytes - 1 || field.subarray(end).some((b) => b !== 0) || field.subarray(0, end).some((b) => b < 32 || b > 126)) {
		refuse('rain record ' + (i + 1) + ': its name field is not 1 to 63 printable letters, a NUL and zeros');
	}
	const intensity = version === 2 ? saved.readInt32LE(r.at + 84) : null;
	if (version === 2 && (intensity < 1 || intensity > 100000)) refuse('rain record ' + (i + 1) + ': an intensity of ' + intensity + ' is not 1 to 100000 (0.01 to 1000 per 100 square metres)');
	const name = field.toString('latin1', 0, end);
	console.log('check-rain: rain module ' + (i + 1) + ': number ' + index + ', "' + name + '", version ' + version + (version === 2 ? ', intensity ' + intensity : ''));
	const isNamed = firstName && index === Number(firstText);
	if (isNamed) {
		if (name !== firstName) refuse('rain module number ' + index + ' is "' + name + '", not "' + firstName + '"');
		if (wantI !== null && (version !== 2 || intensity !== wantI)) refuse('rain module number ' + index + ': version ' + version + ', intensity ' + intensity + ', not version 2 at ' + wantI);
		named = true;
	} else if (wantRest !== null && (version !== 2 || intensity !== wantRest)) {
		refuse('rain module number ' + index + ': version ' + version + ', intensity ' + intensity + ', not version 2 at ' + wantRest);
	}
});
if (firstName && !named) refuse('no rain module number ' + firstText + ' "' + firstName + '"');
if (wantNumbers !== null) {
	const have = [...numbers].sort((x, y) => x - y).join(','), want = [...new Set(wantNumbers)].sort((x, y) => x - y).join(',');
	if (have !== want) refuse('the rain modules are numbers ' + have + ', not ' + want);
}

console.log('check-rain: PASSED: ' + top.length + ' top chunks, ' + rain.length + ' rain module(s)' + (others.length ? ', and ' + others.length + ' record(s) of other kinds (' +
	[...new Set(others.map((r) => r.name.replace(/[^ -~]/g, '?')))].join(', ') + ')' : ''));
