// make-hostile-level.js <source level> <output level> <case>: a stock level with ONE field of one shape changed, for the scenes that open it in Shape Mode
// (tests/scenarios/acceptance-shapemode-hostile-*.txt). Written 2026-12-18 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// USE (a scene): make-level node "{scenariodir}shape-mode-hostile/make-hostile-level.js" <the stock level> {exedir}Sulaco-<case>.made.rif <case>
//   The output goes where the scene says (its run folder), never into the game's folder or anyone's map folder.
//
// WHY. A level file is another person's bytes (Tao 3). Shape Mode reads a shape's own pieces (REBSHAPE > SHPFRAGS > SUBSHAPE), their places and counts, and the names and numbers of
// the pictures the shape's polygons use. Each case here is a FIELD OF THE GAME'S OWN FORMAT with a value its bytes can hold, in the shape with the most pieces (Sulaco_a's missile3, 95).
// The unit test tests/host_shape_mode_read_test.cpp tries the same fields on the reader alone under the address sanitizer; these cases are the ones the game's loader TAKES, so they
// reach the screen, and the scene says what the screen shows.
//
// EVERY EDIT KEEPS EACH CHUNK'S SIZE (a count, a number, a letter changed in place), and the program stops with exit 1, saying so, when the field it is asked to change is not in the
// level: a scene can never run on a level that was not spoiled and call that a pass.
//
// THE CASES (each is the field, then why a file can hold it):
//   pieces-left-out     the first SUBSHAPE's header chunk (SUBSHPHD) is called XUBSHPHD (a chunk the game does not know): a piece with no header
//                       and the second's place chunk (FRAGLOCN) and the third's count chunk (FRAGDATA) the same way: a piece with no place, a piece with no count
//   no-pieces           SHPFRAGS is called XHPFRAGS: a shape with no pieces of its own
//   counts-lie          the fourth SUBSHAPE's SUBSHPHD says 2^31-1 points and the fifth's says -1 polygons: counts that disagree with the chunks that follow
//   far-places          every FRAGLOCN x is 2^24 (the farthest place the game's loader takes) and every y is -2^24
//   one-place           every FRAGLOCN is the same place (0, 0, 0): 95 pieces on one spot
//   picture-numbers     every polygon of the shape that names a picture names picture number 32767 (the last number), whose picture the level does not list
//   picture-names       the names in the level's BMPNAMES of the first two pictures the shape uses are made "..\..\x" and "C:\x" (same lengths)
//   points-far          the first point of every piece is moved to x = 2^24 (the farthest the loader takes): pieces a million times wider than they are
// Run with no arguments it lists them.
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


const CASES = ['pieces-left-out', 'no-pieces', 'counts-lie', 'far-places', 'one-place', 'picture-numbers', 'picture-names', 'points-far'];

function fail(message) {
	console.error('make-hostile-level: ' + message);
	process.exit(1);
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

function named(list, name) {
	return list.find((c) => c.name === name) || null;
}

if (process.argv.length < 5) {
	console.log('make-hostile-level <source level> <output level> <case>; the cases: ' + CASES.join(', '));
	process.exit(process.argv.length === 2 ? 0 : 1);
}

const [, , sourcePath, outPath, caseName] = process.argv;

if (!CASES.includes(caseName)) {
	fail('no such case: ' + caseName + ' (the cases: ' + CASES.join(', ') + ')');
}

// THE LEVEL IS HOSTILE TOO (Tao 3): it is read within a size limit, unpacked within a size limit to exactly the size its header gives (the game's own decoder, copied from
// water-surface/make-water-level.js so this tool travels with its scenarios), and every top chunk must lie inside it
const stat = fs.statSync(sourcePath);

if (!stat.isFile() || stat.size > kFileMost) {
	fail(sourcePath + ' is no file, or bigger than ' + kFileMost + ' bytes');
}

let bytes = fs.readFileSync(sourcePath);

if (bytes.toString('latin1', 0, 8) === 'REBCRIF1') {
	const unpacked = unpack(bytes);

	if (!unpacked) {
		fail('the packed source level does not unpack');
	}

	bytes = unpacked;
}

if (bytes.toString('latin1', 0, 8) !== 'REBINFF2') {
	fail('the source level is not a level (REBINFF2 or the packed REBCRIF1)');
}

const top = children(bytes, 12, bytes.length);

if (!top) {
	fail('the source level does not walk');
}

// the shape with the most SUBSHAPEs
let best = null;

for (const chunk of top) {
	if (chunk.name !== 'REBSHAPE') {
		continue;
	}

	const inside = children(bytes, chunk.at + 12, chunk.at + chunk.size);
	const frags = inside ? named(inside, 'SHPFRAGS') : null;

	if (!inside || !frags || named(inside, 'SHPEXTFL')) {
		continue;
	}

	const kids = children(bytes, frags.at + 12, frags.at + frags.size);
	const subs = kids ? kids.filter((k) => k.name === 'SUBSHAPE') : [];

	if (subs.length >= 3 && (!best || subs.length > best.subs.length)) {
		best = { chunk, inside, frags, subs };
	}
}

if (!best) {
	fail('the source level has no shape with 3 or more pieces of its own');
}

const subInside = best.subs.map((s) => children(bytes, s.at + 12, s.at + s.size) || []);
let edits = 0;

function putInt(at, value) {
	bytes.writeInt32LE(value | 0, at);
	edits++;
}

function rename(chunk) {
	if (!chunk) {
		fail('a chunk the case changes is not in the shape');
	}

	bytes[chunk.at] = 'X'.charCodeAt(0);
	edits++;
}

function inSub(k, name) {
	const chunk = named(subInside[k], name);

	if (!chunk) {
		fail('the piece ' + k + ' has no ' + name);
	}

	return chunk;
}

switch (caseName) {
	case 'pieces-left-out':
		rename(inSub(0, 'SUBSHPHD'));
		rename(inSub(1, 'FRAGLOCN'));
		rename(inSub(2, 'FRAGDATA'));
		break;

	case 'no-pieces':
		rename(best.frags);
		break;

	case 'counts-lie':
		putInt(inSub(3, 'SUBSHPHD').at + 12 + 8, 0x7fffffff);
		putInt(inSub(4, 'SUBSHPHD').at + 12 + 12, -1);
		break;

	case 'far-places':
		for (let k = 0; k < best.subs.length; k++) {
			const at = inSub(k, 'FRAGLOCN').at + 12;

			putInt(at, 1 << 24);
			putInt(at + 4, -(1 << 24));
		}

		break;

	case 'one-place':
		for (let k = 0; k < best.subs.length; k++) {
			const at = inSub(k, 'FRAGLOCN').at + 12;

			putInt(at, 0);
			putInt(at + 4, 0);
			putInt(at + 8, 0);
		}

		break;

	case 'points-far':
		for (let k = 0; k < best.subs.length; k++) {
			putInt(inSub(k, 'SHPRAWVT').at + 12, 1 << 24);
		}

		break;

	case 'picture-numbers':
	case 'picture-names': {
		const polys = named(best.inside, 'SHPPOLYS');

		if (!polys) {
			fail('the shape has no SHPPOLYS');
		}

		const count = Math.floor((polys.size - 12) / 36);
		const used = [];

		for (let p = 0; p < count; p++) {
			const colour = bytes.readInt32LE(polys.at + 12 + p * 36 + 12);
			const type = bytes.readInt32LE(polys.at + 12 + p * 36);

			// a polygon that names a picture: the engine's textured types (uv_model.cpp EngineTypeIsTextured: 5 to 7 and 21 to 25), the picture number the low 15 bits of its colour word
			const textured = (type >= 5 && type <= 7) || (type >= 21 && type <= 25);

			if (textured && !used.includes(colour & 0x7fff)) {
				used.push(colour & 0x7fff);
			}

			if (caseName === 'picture-numbers' && textured) {
				putInt(polys.at + 12 + p * 36 + 12, (colour & ~0x7fff) | 0x7fff);
			}
		}

		if (caseName === 'picture-numbers') {
			if (edits === 0) {
				fail('the shape has no polygon that names a picture');
			}

			break;
		}

		if (used.length < 2) {
			fail('the shape uses fewer than two pictures');
		}

		// the level's BMPNAMES (inside the environment data): each entry is flags, index, version, priority, transparency (5 words) and a name ended by 0, padded to 4
		const lists = [];

		for (const chunk of top) {
			const inner = chunk.name === 'REBENVDT' ? children(bytes, chunk.at + 12, chunk.at + chunk.size) : null;

			for (const c of inner || []) {
				if (c.name === 'BMPNAMES') {
					lists.push(c);
				}
			}
		}

		if (lists.length === 0) {
			fail('the level has no BMPNAMES');
		}

		const patterns = ['..\\..\\x', 'C:\\x'];
		let done = 0;

		for (const list of lists) {
			let at = list.at + 12;
			const end = list.at + list.size;
			const total = bytes.readInt32LE(at) & 0xffff;

			at += 4;

			for (let i = 0; i < total && end - at >= 24; i++) {
				const index = bytes.readInt32LE(at + 4);
				let length = 0;

				while (at + 20 + length < end && bytes[at + 20 + length] !== 0) {
					length++;
				}

				const which = used.indexOf(index);

				if (which >= 0 && which < 2 && length >= 4) {
					// the pattern, then the rest of the name made 'x', the same length
					let name = patterns[which];

					while (name.length < length) {
						name += 'x';
					}

					name = name.slice(0, length);
					bytes.write(name, at + 20, length, 'latin1');
					edits++;
					done++;
				}

				at += 20 + length + (4 - length % 4);
			}
		}

		if (done === 0) {
			fail('no name of the pictures the shape uses could be changed');
		}

		break;
	}

	default:
		fail('unreachable');
}

if (edits === 0) {
	fail('nothing was changed');
}

fs.writeFileSync(outPath, bytes);
console.log('make-hostile-level: ' + caseName + ': ' + edits + ' fields changed in the shape of ' + best.subs.length + ' pieces; wrote ' + outPath);
