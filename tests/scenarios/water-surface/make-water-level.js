// make-water-level.js <recipe>, run IN the run's data folder:
//   make-level cmd /c cd /d "{datadir}" && node "{scenariodir}water-surface\make-water-level.js" <recipe>
// Makes the level a water scenario opens, from the game's own level in that folder's avp_rifs, so that no scenario opens a level made by hand (a stranger
// decades from now has the game's levels and this file, nothing else). It runs fresh before every run of the scenario (make-level). Written 2026-12-06 for
// the AvP port, for the 18 water scenarios that opened copies made by hand in a developer's folder.
//
// IT TAKES NO PATH (Snyk Code's path rule, javascript/PT, as check-water.js): the recipe is one of the six names below, and each has its own fixed file names,
// read and written inside the folder it is run in.
//   plain-derelict   avp_rifs/Derelict.RIF as it is, into water-made/plain/Derelict.RIF: the scenario's own copy, opened by its whole path from outside
//                    avp_rifs as a player opens their own map, so a Save written over the opened file lands on it, never on the data folder's level
//   plain-genshd1    avp_rifs/Genshd1.RIF the same way, into water-made/plain/Genshd1.RIF
//   pool-derelict    Derelict unpacked, with one water surface added at its end (x -7750 to 70672, z -142670 to 3708, at y 1014, the stock picture 4
//                    repeated every 16 m), into water-made/pool/Derelict.RIF
//   pool-genshd1     Genshd1 unpacked, with one water surface added at its end (x -57755 to -17755, z 108424 to 128424, at y -16758, the stock picture
//                    4 repeated every 16 m), into water-made/pool/Genshd1.rif. Its edge at z 108424 runs through the sound shftrn2
//   flood-layout2-derelict   Derelict unpacked, with one AVPXFLOD record (the level's look and play: avpx/game/weather-water/flood_settings.h) at its end in a LAYOUT
//                    NEWER than the game and the editor write (2): water, every field of the table -1, the four reserved numbers 0, and two numbers more as a later
//                    layout would hold them; into water-made/flood-layout2/Derelict.RIF. The editor's look and play form must refuse to write over it (avpx_flood.h)
//   flood-fog-derelict   Derelict unpacked, with one AVPXFLOD record of layout 1 at its end: water, the height fog ON (the field at body byte 12), every other field -1;
//                    into water-made/flood-fog/Derelict.RIF. The game's load puts the fog on, and the editor's form must still call the fog's "game's own" OFF
// The two surfaces are byte for byte the ones in the copies made by hand (an AVPXWATR version 1 record each, in one AVPXDATA chunk, the layout
// openinteng/modes/object-placement/avpx_water.h reads; tests/scenarios/water-surface/check-water.js reads it back the same way). The plain levels are byte for byte the copies
// made by hand. The pool levels are the game's own levels unpacked (REBINFF2), as AvPx and the editor read them, every chunk but the new one byte for byte
// the game's. They are not byte for byte the copies made by hand: those had been saved by an editor first (Derelict's packed again), and that save moved
// every chunk's save counter on, changed a few numbers in most objects, and wrote 340 of Genshd1's shapes in a bigger form. So a scenario moved onto a made
// level is proven again by its next run, and says so until then.
//
// THE LEVEL IS HOSTILE (Tao 3): it must be the very level the recipe was written for, known by its SHA-256 (another version of the game's level would put
// the water in the wrong place, and the scenario would test nothing), and even then it is read within a size limit, unpacked within a size limit to exactly
// the size its header gives, and every top chunk's size must lie inside the file. The unpacker is the game's own (avpx/engine/files/huffman.cpp), as check-water.js
// has it, copied here so the tool travels with its scenarios ({scenariodir}).
'use strict';

const crypto = require('crypto');
const fs = require('fs');

const kFileMost = 64 * 1024 * 1024;
const kUnpackedMost = 256 * 1024 * 1024;
const kWaterTextureBytes = 128;   // AVPXWATR's texture field: a name, or all zeros for a stock picture

// The game's levels as the Steam version's avp_rifs holds them (read from a stock data folder, 2026-12-06)
const kDerelict = { file: 'avp_rifs/Derelict.RIF', sha256: 'c4866febe73d3f54f1b8ff135220dcf20340a8fab7d302473b2ef279fab72b00' };
const kGenshd1 = { file: 'avp_rifs/Genshd1.RIF', sha256: '19f00eae1125a541f1e52b8246656775bfb525f3f0ba5c63d70fbf277a7ed9a2' };

// Each recipe: the level it starts from, where the made level goes, and its water surface (none for a plain copy): x_min, z_min, x_max, z_max, y,
// texture_repeat, stock picture, in the order AVPXWATR version 1 holds them after its version
const kRecipes = {
	'plain-derelict': { from: kDerelict, folder: 'water-made/plain', name: 'Derelict.RIF', water: null },
	'plain-genshd1': { from: kGenshd1, folder: 'water-made/plain', name: 'Genshd1.RIF', water: null },
	'pool-derelict': { from: kDerelict, folder: 'water-made/pool', name: 'Derelict.RIF', water: [-7750, -142670, 70672, 3708, 1014, 16000, 4] },
	'pool-genshd1': { from: kGenshd1, folder: 'water-made/pool', name: 'Genshd1.rif', water: [-57755, 108424, -17755, 128424, -16758, 16000, 4] },
	'flood-layout2-derelict': { from: kDerelict, folder: 'water-made/flood-layout2', name: 'Derelict.RIF', water: null, floodLayout: 2 },
	'flood-fog-derelict': { from: kDerelict, folder: 'water-made/flood-fog', name: 'Derelict.RIF', water: null, floodLayout: 1, floodSet: { at: 12, value: 1 } },
};

// AVPXFLOD's layout 1 (flood_settings.h THE LAYOUT): after the version and the material, the table's eleven fields, then four reserved numbers
const kFloodFields = 11;
const kFloodReserved = 4;


function refuse(why) {
	console.log('make-water-level: REFUSED: ' + why);
	process.exit(1);
}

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

// The level's file as it is on disk, if it is the very one asked for
function levelFile(from) {
	let raw;
	try {
		const st = fs.statSync(from.file);
		if (!st.isFile() || st.size > kFileMost) refuse(from.file + ' is no file, or bigger than ' + kFileMost + ' bytes');
		raw = fs.readFileSync(from.file);
	} catch (e) {
		refuse(from.file + ' can\'t be read here (' + e.code + '): run this in the data folder, {datadir}');
	}
	const sha256 = crypto.createHash('sha256').update(raw).digest('hex');
	if (sha256 !== from.sha256) refuse(from.file + ' is not the level this was written for (SHA-256 ' + sha256 + ', not ' + from.sha256 + ')');
	return raw;
}

// The level unpacked (REBINFF2), its own size honest and every top chunk inside it, and no AvPx chunk in it yet
function plainLevel(raw, file) {
	const tag = raw.toString('latin1', 0, 8);
	const data = tag === 'REBINFF2' ? raw : tag === 'REBCRIF1' ? unpack(raw) : null;
	if (!data || data.length < 12 || data.toString('latin1', 0, 8) !== 'REBINFF2') refuse(file + ' is neither a packed nor a plain level, or doesn\'t unpack whole');
	if (data.readInt32LE(8) !== data.length) refuse(file + ': its own size ' + data.readInt32LE(8) + ' is not its ' + data.length + ' bytes');
	for (let at = 12; at < data.length;) {
		if (data.length - at < 12) refuse(file + ': a chunk heading at byte ' + at + ' is cut short');
		const size = data.readInt32LE(at + 8);
		if (size < 12 || size > data.length - at) refuse(file + ': the chunk at byte ' + at + ' has a size (' + size + ') that can\'t be real');
		if (data.toString('latin1', at, at + 8) === 'AVPXDATA') refuse(file + ' holds AvPx\'s chunk already: not the game\'s own level');
		at += size;
	}
	return data;
}

// One AVPXDATA chunk holding one AVPXWATR version 1 record: the version, then the seven numbers, then the texture field, all zeros for a stock picture
function waterChunk(numbers) {
	const record = Buffer.alloc(12 + 8 * 4 + kWaterTextureBytes);
	record.write('AVPXWATR', 0, 'latin1');
	record.writeInt32LE(record.length, 8);
	record.writeInt32LE(1, 12);
	numbers.forEach((number, i) => record.writeInt32LE(number, 16 + 4 * i));
	const heading = Buffer.alloc(12);
	heading.write('AVPXDATA', 0, 'latin1');
	heading.writeInt32LE(12 + record.length, 8);
	return Buffer.concat([heading, record]);
}

// One AVPXDATA chunk holding one AVPXFLOD record of that layout (breaking number 0): water, every field -1 (the game's own) but the one set (its byte in the body, flood_settings.h
// THE LAYOUT, and its value), the reserved numbers 0, and for a layout past 1 two numbers more, 0, as a later layout's new fields would sit there
function floodChunk(layout, set) {
	const numbers = [layout, 1].concat(new Array(kFloodFields).fill(-1), new Array(kFloodReserved).fill(0), layout > 1 ? [0, 0] : []);
	if (set) numbers[set.at / 4] = set.value;
	const record = Buffer.alloc(12 + 4 * numbers.length);
	record.write('AVPXFLOD', 0, 'latin1');
	record.writeInt32LE(record.length, 8);
	numbers.forEach((number, i) => record.writeInt32LE(number, 12 + 4 * i));
	const heading = Buffer.alloc(12);
	heading.write('AVPXDATA', 0, 'latin1');
	heading.writeInt32LE(12 + record.length, 8);
	return Buffer.concat([heading, record]);
}

// the recipe asked for, found among the table's own names, so every file name used below is the table's and none comes from the command line
const asked = process.argv[2];
let recipeName = null;
for (const name of Object.keys(kRecipes)) {
	if (name === asked) recipeName = name;
}
if (!recipeName) refuse('no such recipe: it is one of ' + Object.keys(kRecipes).join(', '));
const recipe = kRecipes[recipeName];

const raw = levelFile(recipe.from);
let made = raw;

if (recipe.water || recipe.floodLayout) {
	const data = plainLevel(raw, recipe.from.file);
	made = Buffer.concat([data, recipe.water ? waterChunk(recipe.water) : floodChunk(recipe.floodLayout, recipe.floodSet)]);
	made.writeInt32LE(made.length, 8);
}

fs.mkdirSync(recipe.folder, { recursive: true });
fs.writeFileSync(recipe.folder + '/' + recipe.name, made);
console.log('make-water-level: ' + recipeName + ': ' + recipe.folder + '/' + recipe.name + ', ' + made.length + ' bytes, from ' + recipe.from.file +
	(recipe.water ? ', with one water surface' : recipe.floodLayout ? ', with one look and play record of layout ' + recipe.floodLayout : ', as it is'));
