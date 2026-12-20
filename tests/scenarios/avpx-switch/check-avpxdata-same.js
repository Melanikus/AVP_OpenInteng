// check-avpxdata-same.js, run IN a folder holding opened.rif (the level as the scenario made it, before the editor opened it) and saved.rif (the copy
// the editor saved): passes (exit 0) when the two files' AVPXDATA chunks are the same, byte for byte, as AvPx=0 must keep them (openinteng/engine/level/avpx_switch.h:
// a save with the switch off keeps the level's AvPx data as it was read). Written 2026-12-18 for the AvPx switch's scene,
// acceptance-avpx-off-save-keeps-data.txt. IT TAKES NO PATH (Snyk Code's path rule, javascript/PT, as water-surface/check-water.js): the scenario copies
// the two files into the editor's edited folder and runs it there. Read only: it writes nothing.
// THE FILES ARE HOSTILE (Tao 3): each is read within a size limit, and every top chunk's size must be at least its 12-byte heading and end inside the
// file. Only a plain level (REBINFF2) is read: a packed one is refused in words, never guessed at.
'use strict';

const fs = require('fs');

const kFileMost = 64 * 1024 * 1024;

function refuse(why) {
	console.log('check-avpxdata-same: FAILED: ' + why);
	process.exit(1);
}

// The file's AVPXDATA chunk, heading included, exactly as it holds it; refused when the file isn't a plain level, a size lies, or it holds no AVPXDATA
// or more than one (AvPx reads the first; two would make "the same" mean nothing)
function avpxData(name) {
	let size = 0;

	try {
		size = fs.statSync(name).size;
	} catch (e) {
		refuse(name + ' can\'t be read: ' + e.code);
	}

	if (size > kFileMost) refuse(name + ' is ' + size + ' bytes, more than ' + kFileMost);
	const bytes = fs.readFileSync(name);
	if (bytes.length !== size) refuse(name + ' changed while it was read');
	if (bytes.length < 12 || bytes.toString('latin1', 0, 8) !== 'REBINFF2') refuse(name + ' is not a plain level (REBINFF2)');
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

const opened = avpxData('opened.rif');
const saved = avpxData('saved.rif');

if (!opened.equals(saved)) {
	let first = 0;
	while (first < opened.length && first < saved.length && opened[first] === saved[first]) first++;
	refuse('AVPXDATA is ' + opened.length + ' bytes as opened and ' + saved.length + ' as saved, first different at byte ' + first + ' of the chunk');
}

console.log('check-avpxdata-same: AVPXDATA the same, byte for byte (' + saved.length + ' bytes)');
