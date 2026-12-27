// check-only-avpx-changed.js: two copies of a level, each saved by the editor, one save apart, are the same level: every byte past the AvPx
// records (the top chunk AVPXDATA, avpx_data.h) is the same, except the save counters the level's own chunk library moves by one at each
// write (avpx avpx/engine/files/chunk_object.cpp Object_Header_Chunk::prepare_for_output, "version_no ++"; the shape's and the environment's
// headers alike): each must be exactly one more in the later copy. Written 2026-12-14 for acceptance-sky-ship-lineup.txt (lining the rooms up
// with the home ship). The ship's own numbers are not read here: the scene reads them as the game does (verify_ship.exe).
// USE: node check-only-avpx-changed.js <earlier copy> <later copy>   (both copies .rif files in the run's shard)
// Both are PLAIN levels (REBINFF2): the editor saves packed (REBCRIF1, as the original editor saves), so a scenario writes each copy plain first
// with verify_unpacked.exe (the editor's own decoder), and a packed one given here is refused, never compared byte by byte.
'use strict';
const fs = require('fs');
const path = require('path');
const [earlierGiven, laterGiven] = process.argv.slice(2);

// THE TWO COPIES' PATHS come from the command line, so they are held to the run's own folder (as tools/tree-path.js holds a tool's to the
// tree's root; Snyk Code's path traversal finding of 2026-12-14): this file is in the run's copy of the scenarios (run-shards.sh: <shard>/scen),
// and the editor's copies are in the same shard (<shard>/stock/run/... or <shard>/mel/run/...). Each part of the path, from the shard's folder
// on, must be a plain name (letters, digits, spaces and . _ - + ( ), never starting with a '.' or a space: never '..', no ':'), the file a .rif,
// and the path is made again from the shard's folder and those parts alone
const kPart = /^[A-Za-z0-9_+()-][A-Za-z0-9 ._+()-]{0,199}$/;
const shard = path.dirname(__dirname);

function aCopy(given, what) {
	const refuse = () => {
		console.log(what + ' must be a .rif inside the run\'s folder (' + shard + '), each part a plain name: ' + JSON.stringify(String(given)) + ' isn\'t');
		process.exit(2);
	};
	if (typeof given !== 'string' || given === '' || given.includes('\0')) refuse();
	const relative = path.relative(shard, path.resolve(shard, given));
	if (relative === '' || path.isAbsolute(relative)) refuse();
	const parts = relative.split(/[\\/]+/);
	if (!parts.every((part) => kPart.test(part)) || !/\.rif$/i.test(parts[parts.length - 1])) refuse();
	let made = shard;
	for (const part of parts) made = path.join(made, path.basename(part));
	return made;
}

const earlier = fs.readFileSync(aCopy(earlierGiven, 'The earlier copy')), later = fs.readFileSync(aCopy(laterGiven, 'The later copy'));
for (const [bytes, what] of [[earlier, 'The earlier copy'], [later, 'The later copy']]) {
	if (bytes.length < 12 || bytes.toString('latin1', 0, 8) !== 'REBINFF2') {
		console.log(what + ' is not a plain level (REBINFF2): a packed copy is written plain first (verify_unpacked.exe)');
		process.exit(1);
	}
}

// the save counter's place in each header chunk, from the chunk's start (its 12-byte heading counted)
const kCounterAt = { OBJHEAD1: 64, SHPHEAD1: 72, ENDTHEAD: 32 };

// a level's chunks between start and end, each { id, at, size }; null when a size lies
function chunks(bytes, start, end) {
	const list = [];
	for (let at = start; at + 12 <= end;) {
		const size = bytes.readInt32LE(at + 8);
		if (size < 12 || at + size > end) return null;
		list.push({ id: bytes.toString('latin1', at, at + 8), at, size });
		at += size;
	}
	return list;
}

const tops = [chunks(earlier, 12, earlier.length), chunks(later, 12, later.length)];
if (!tops[0] || !tops[1]) {
	console.log('a copy has a chunk whose size lies');
	process.exit(1);
}

const kept = tops.map((list) => list.filter((c) => c.id !== 'AVPXDATA'));
let counters = 0;
const wrong = [];

if (kept[0].length !== kept[1].length) {
	wrong.push('top chunks ' + kept[0].length + ' and ' + kept[1].length);
}

for (let i = 0; i < kept[0].length && i < kept[1].length && wrong.length < 10; i++) {
	const a = kept[0][i], b = kept[1][i];
	if (a.id !== b.id || a.size !== b.size) {
		wrong.push(i + ' ' + a.id + ' ' + a.size + ' became ' + b.id + ' ' + b.size);
		continue;
	}

	const x = Buffer.from(earlier.subarray(a.at, a.at + a.size)), y = Buffer.from(later.subarray(b.at, b.at + b.size));

	// its header's counter, one level in: one more, then taken out of the comparison
	for (const inner of chunks(x, 12, x.length) || []) {
		const place = kCounterAt[inner.id];
		if (place !== undefined && place + 4 <= inner.size) {
			const was = x.readInt32LE(inner.at + place), now = y.readInt32LE(inner.at + place);
			if (now !== was + 1) wrong.push(i + ' ' + a.id + '/' + inner.id + ' counter ' + was + ' became ' + now);
			x.writeInt32LE(0, inner.at + place);
			y.writeInt32LE(0, inner.at + place);
			counters++;
		}
	}

	if (!x.equals(y)) {
		let k = 0;
		while (x[k] === y[k]) k++;
		wrong.push(i + ' ' + a.id + ' differs at its byte ' + k);
	}
}

console.log('top chunks past AVPXDATA: ' + kept[0].length + ', save counters one more: ' + counters + ', anything else changed: '
	+ (wrong.length ? wrong.join('; ') : 'nothing'));
process.exit(wrong.length === 0 && counters > 0 ? 0 : 1);
