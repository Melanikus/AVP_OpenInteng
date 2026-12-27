// make-picture-zero-level.js: a stock level with ONE picture of its own list renumbered 0, for the scenes of the picture-0 repair (tests/scenarios/acceptance-picture-zero-*.txt).
// Written 2026-12-26 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// USE (a scene):  make-level node "{scenariodir}picture-zero/make-picture-zero-level.js" make <the stock level> {exedir}<name>.made.rif
//                 verify node "{scenariodir}picture-zero/make-picture-zero-level.js" same <the repaired level> <the stock level>
//   The output goes where the scene says (its run folder), never into the game's folder or anyone's map folder. The repository holds no level.
//
// WHY. A file made by an outside exporter can number its first picture 0, which the game takes and the original editor does not (openinteng/engine/files/picture_zero.h). No stock
// level does, so the scenes need one that does. "make" takes the picture named by the first textured polygon of the shape with the most pieces (its own polygons, not a piece's; among the shapes that use the
// level's own list), numbers it 0 in the list (BMPNAMES), and makes every polygon and animation frame of those shapes that named it name 0: the same pictures, numbered as such a
// file numbers them. No size changes. It stops with exit 1, saying so, when the level is not one it can do this to: a scene can never run on a level that was not changed and call
// that a pass.
// "same" is the scenes' compare of a repaired level with the stock one: both unpacked; the same size; every textured polygon and every animation frame of the shapes that use the
// level's own list names a picture of the same NAME in both; the two differ in no byte outside those picture numbers (a polygon's are the two low bytes of its colour word) and
// the list's own index numbers; and the repaired level
// numbers no picture 0 and names none (so the level as "make" made it, not repaired, does not pass). It reads the levels by itself (none of the editor's code), and stops with
// exit 1, saying which, when one of these does not hold.
// THE ARGUMENTS ARE CHECKED BEFORE ANY FILE IS OPENED, and only these are taken (anything else stops it with exit 1, in words):
//   a STOCK level: a file named by letters, digits and _ with .rif (any case), in a folder named avp_rifs: a copy of the game's own levels, only ever read;
//   a MADE level: a file named by letters, digits, _ and - ending .made.rif, in any folder but one named avp_rifs: the scene's own output, in its run folder.
// "make" takes a stock level, then a made one (written); "same" takes a made one, then a stock one (both read). No part of either may be "..".
'use strict';

const fs = require('fs');
const pathOf = require('path');

const kFileMost = 64 * 1024 * 1024;
const kUnpackedMost = 256 * 1024 * 1024;

// ---- The game's Huffman package (huffman.hpp), unpacked the game's way; null when it isn't one (shape-mode-hostile/make-hostile-level.js unpack, unchanged, so this tool travels with its scenes)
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

function fail(message) {
	console.error('make-picture-zero-level: ' + message);
	process.exit(1);
}

// A level's bytes as the game reads them: read within a size limit, a packed one unpacked to exactly the size its header gives
function levelBytes(path) {
	const stat = fs.statSync(path);

	if (!stat.isFile() || stat.size > kFileMost) {
		fail(path + ' is no file, or bigger than ' + kFileMost + ' bytes');
	}

	let bytes = fs.readFileSync(path);

	if (bytes.toString('latin1', 0, 8) === 'REBCRIF1') {
		bytes = unpack(bytes);

		if (!bytes) {
			fail(path + ' is packed and does not unpack');
		}
	}

	if (bytes.length < 12 || bytes.toString('latin1', 0, 8) !== 'REBINFF2') {
		fail(path + ' is not a level (REBINFF2 or the packed REBCRIF1)');
	}

	return bytes;
}

// The chunks from `from` to `to`, each inside them; null when one runs past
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

function inside(bytes, chunk) {
	const kids = children(bytes, chunk.at + 12, chunk.at + chunk.size);

	if (!kids) {
		fail('the chunk ' + chunk.name + ' at ' + chunk.at + ' does not walk');
	}

	return kids;
}

const TEXTURED = new Set([5, 6, 7, 21, 22, 23, 24, 25]);   // the game's eight textured polygon types

// Where each picture number of a shape lies: its polygons' colour words (SHPPOLYS, 36 bytes a polygon, the type at +0, the colour at +12; and those of its sub-shapes: the pieces
// in its SHPFRAGS, the skins in its ASALTTEX, the morph frames in its SHPMORPH) and
// its animations' frames (TEXTANIM: the count; 24 bytes a polygon, its sequences at +8; 20 bytes a sequence, its frames at +8; then one picture number a frame
// and 24 more bytes a frame)
function pictureUses(bytes, shapeKids) {
	const colours = [], frames = [];
	let own = 0;   // how many of the colours are the shape's own polygons' (not a piece's): they come first

	function polygons(chunk) {
		for (let at = chunk.at + 12; at + 36 <= chunk.at + chunk.size; at += 36) {
			if (TEXTURED.has(bytes.readInt32LE(at)) && !(bytes.readInt32LE(at + 12) & 0x8000)) {
				colours.push(at + 12);
			}
		}
	}

	shapeKids.filter((k) => k.name === 'SHPPOLYS').forEach(polygons);
	own = colours.length;

	for (const chunk of shapeKids) {
		if (chunk.name === 'SHPFRAGS' || chunk.name === 'ASALTTEX' || chunk.name === 'SHPMORPH') {
			for (const sub of inside(bytes, chunk).filter((k) => k.name === 'SUBSHAPE')) {
				inside(bytes, sub).filter((k) => k.name === 'SHPPOLYS').forEach(polygons);
			}
		} else if (chunk.name === 'TEXTANIM') {
			const end = chunk.at + chunk.size;
			let at = chunk.at + 12;
			const count = bytes.readInt32LE(at);

			at += 4;

			for (let i = 0; i < count; i++) {
				if (at + 24 > end) fail('a TEXTANIM does not fit its bytes');

				const sequences = bytes.readInt32LE(at + 8);

				at += 24;

				for (let j = 0; j < sequences; j++) {
					if (at + 20 > end) fail('a TEXTANIM does not fit its bytes');

					const count2 = bytes.readInt32LE(at + 8);

					at += 20;

					if (count2 < 1 || at + count2 * 28 > end) fail('a TEXTANIM does not fit its bytes');

					for (let k = 0; k < count2; k++) {
						frames.push(at + 4 * k);
					}

					at += count2 * 28;
				}
			}
		}
	}

	return { colours, frames, own };
}

if (process.argv.length !== 5 || !['make', 'same'].includes(process.argv[2])) {
	console.log('make-picture-zero-level make <stock level> <made level> | same <made level> <stock level>');
	process.exit(process.argv.length === 2 ? 0 : 1);
}

// ONE ARGUMENT, held to what it may be (the head's THE ARGUMENTS): its whole path, made again from its checked folder and its checked name, or exit 1
function argumentPath(word, kind) {
	const stock = kind === 'stock';
	const name = stock ? /^[A-Za-z0-9_]{1,64}\.rif$/i : /^[A-Za-z0-9_-]{1,64}\.made\.rif$/;

	if (typeof word !== 'string' || word.length === 0 || word.length > 1024 || word.split(/[\\/]/).includes('..')) {
		fail('the ' + kind + ' level is no path of a file (a part of it is "..", or it is empty or too long)');
	}

	const whole = pathOf.resolve(word);
	const folder = pathOf.dirname(whole), base = pathOf.basename(whole);

	if (!name.test(base)) {
		fail('the ' + kind + ' level\'s file is named "' + base + '": ' + (stock ? 'letters, digits and _ with .rif' : 'letters, digits, _ and - ending .made.rif'));
	}

	const inGameFolder = pathOf.basename(folder).toLowerCase() === 'avp_rifs';

	if (stock !== inGameFolder) {
		fail('the ' + kind + ' level must be ' + (stock ? 'in a folder named avp_rifs' : 'in a folder that is not the game\'s avp_rifs'));
	}

	return pathOf.join(folder, base);
}

// A level's own picture space: its list (each picture number: where its index lies, and its name), and where the shapes that use that list name pictures
function ownSpace(bytes, path) {
	const top = children(bytes, 12, bytes.length);

	if (!top) {
		fail(path + ' does not walk');
	}

	// the level's own picture list: BMPNAMES in its REBENVDT
	const env = top.find((c) => c.name === 'REBENVDT');
	const list = env ? inside(bytes, env).find((c) => c.name === 'BMPNAMES') : null;

	if (!list) {
		fail(path + ' has no picture list of its own (REBENVDT > BMPNAMES)');
	}

	const indexAt = new Map(), nameOf = new Map();
	const count = bytes.readInt32LE(list.at + 12) & 0xffff;
	let at = list.at + 16;

	for (let i = 0; i < count; i++) {
		if (at + 21 > list.at + list.size) {
			fail('the picture list of ' + path + ' does not fit its bytes');
		}

		let length = 0;

		while (at + 20 + length < list.at + list.size && bytes[at + 20 + length] !== 0) {
			length++;
		}

		indexAt.set(bytes.readInt32LE(at + 4), at + 4);
		nameOf.set(bytes.readInt32LE(at + 4), bytes.toString('latin1', at + 20, at + 20 + length));
		at += 20 + length + (4 - length % 4);
	}

	// the shapes that name pictures by that list (no list of their own), and of them the one with the most pieces
	let most = null;
	const uses = [];

	for (const chunk of top.filter((c) => c.name === 'REBSHAPE')) {
		const kids = inside(bytes, chunk);
		const outside = kids.find((k) => k.name === 'SHPEXTFL');

		if (outside && inside(bytes, outside).some((k) => k.name === 'BMPLSTST')) {
			continue;
		}

		if (kids.some((k) => k.name === 'SHPTEXFN')) {
			fail('a shape of ' + path + ' keeps its own picture names (SHPTEXFN): it is not a level this tool is for');
		}

		const found = pictureUses(bytes, kids);
		const frags = kids.find((k) => k.name === 'SHPFRAGS');
		const pieces = frags ? inside(bytes, frags).filter((k) => k.name === 'SUBSHAPE').length : 0;

		uses.push(found);

		if (found.own && (!most || pieces > most.pieces)) {
			most = { pieces, found };
		}
	}

	return { indexAt, nameOf, uses, most };
}

if (process.argv[2] === 'same') {
	const pathA = argumentPath(process.argv[3], 'made'), pathB = argumentPath(process.argv[4], 'stock');
	const a = levelBytes(pathA), b = levelBytes(pathB);

	if (a.length !== b.length) {
		fail('the two levels are not of one size unpacked: ' + a.length + ' and ' + b.length + ' bytes');
	}

	const spaceA = ownSpace(a, pathA), spaceB = ownSpace(b, pathB);
	const numberAt = new Set();   // every byte of a picture number or of a list index, in either level
	let named = 0, moved = 0, zeroInTheFirst = 0;

	function names(bytes, space) {
		const out = [];

		for (const found of space.uses) {
			for (const at of found.colours) {
				out.push(space.nameOf.get(bytes.readInt32LE(at) & 0x7fff));

				for (let k = 0; k < 2; k++) numberAt.add(at + k);   // the picture's number is the colour word's two low bytes: the two above stay
			}

			for (const at of found.frames) {
				out.push(space.nameOf.get(bytes.readInt32LE(at)));

				for (let k = 0; k < 4; k++) numberAt.add(at + k);
			}
		}

		for (const at of space.indexAt.values()) {
			for (let k = 0; k < 4; k++) numberAt.add(at + k);
		}

		return out;
	}

	const namesA = names(a, spaceA), namesB = names(b, spaceB);

	for (const found of spaceA.uses) {
		zeroInTheFirst += found.colours.filter((at) => (a.readInt32LE(at) & 0x7fff) === 0).length + found.frames.filter((at) => a.readInt32LE(at) === 0).length;
	}

	if (spaceA.indexAt.has(0) || zeroInTheFirst) {
		fail('the first level still numbers a picture 0 (' + (spaceA.indexAt.has(0) ? 'its list has one' : 'its list has none') + '; ' + zeroInTheFirst + ' places name it)');
	}

	if (namesA.length !== namesB.length) {
		fail('the two levels name pictures in ' + namesA.length + ' and ' + namesB.length + ' places');
	}

	for (let i = 0; i < namesA.length; i++) {
		if (namesA[i] !== namesB[i]) {
			fail('the two levels name another picture in place ' + i + ': "' + namesA[i] + '" and "' + namesB[i] + '"');
		}

		named += namesA[i] === undefined ? 0 : 1;
	}

	for (let i = 0; i < a.length; i++) {
		if (a[i] !== b[i]) {
			if (!numberAt.has(i)) {
				fail('the two levels differ at byte ' + i + ', which is no picture number and no list index');
			}

			moved++;
		}
	}

	console.log('make-picture-zero-level: the two levels name the same picture in each of ' + namesA.length + ' places (' + named + ' of them a picture the list holds), and differ only in ' +
		moved + ' bytes of picture numbers and list indexes');
	process.exit(0);
}

const sourcePath = argumentPath(process.argv[3], 'stock'), outPath = argumentPath(process.argv[4], 'made');

const bytes = levelBytes(sourcePath);
const { indexAt, uses, most } = ownSpace(bytes, sourcePath);

if (indexAt.has(0)) {
	fail('the source level already numbers a picture 0: it is not the level this tool is for');
}

if (!most) {
	fail('no shape of the source level names a picture by the level\'s own list');
}

for (const found of uses) {
	if (found.colours.some((at) => (bytes.readInt32LE(at) & 0x7fff) === 0) || found.frames.some((at) => bytes.readInt32LE(at) === 0)) {
		fail('a polygon or a frame of the source level already names picture 0: it is not the level this tool is for');
	}
}

const number = bytes.readInt32LE(most.found.colours[0]) & 0x7fff;

if (number === 0 || !indexAt.has(number)) {
	fail('the picture the shape names (' + number + ') is not one the level lists');
}

// THE CHANGE: that picture is numbered 0 in the list, and every polygon and animation frame that named it names 0
let polygons = 0, frames = 0, ofTheShape = 0, ofItsOwn = 0;

bytes.writeInt32LE(0, indexAt.get(number));

for (const found of uses) {
	for (const at of found.colours) {
		const colour = bytes.readInt32LE(at);

		if ((colour & 0x7fff) === number) {
			bytes.writeInt32LE(colour & ~0x7fff, at);
			polygons++;
			ofTheShape += found === most.found ? 1 : 0;
			ofItsOwn += found === most.found && found.colours.indexOf(at) < found.own ? 1 : 0;
		}
	}

	for (const at of found.frames) {
		if (bytes.readInt32LE(at) === number) {
			bytes.writeInt32LE(0, at);
			frames++;
		}
	}
}

if (polygons === 0 || ofTheShape === 0) {
	fail('nothing was changed');
}

fs.writeFileSync(outPath, bytes);
console.log('make-picture-zero-level: picture ' + number + ' of the level\'s own list is numbered 0: ' + polygons + ' polygons (' + ofTheShape + ' of them in the shape with ' + most.pieces +
	' pieces, ' + ofItsOwn + ' of those its own, not a piece\'s) and ' + frames + ' animation frames name it; wrote ' + outPath);
