// boxes.js: a small reader of an MP4's boxes (ours, bounded: it is used on a file WE made, and still takes no size on trust). 2026-12-21.
'use strict';
const kContainers = new Set(['moov', 'trak', 'mdia', 'minf', 'stbl', 'edts', 'dinf', 'udta']);
function Parse(buf, start, end, depth, out) {
	let at = start;
	while (at + 8 <= end && depth < 12) {
		let size = buf.readUInt32BE(at);
		const type = buf.toString('latin1', at + 4, at + 8);
		let head = 8;
		if (size === 1) { size = Number(buf.readBigUInt64BE(at + 8)); head = 16; }
		if (size === 0) size = end - at;
		if (size < head || at + size > end) break;
		const box = { type, at, size, head, depth, kids: [] };
		out.push(box);
		if (kContainers.has(type)) Parse(buf, at + head, at + size, depth + 1, box.kids);
		else if (type === 'stsd') { box.kids = []; Parse(buf, at + head + 8, at + size, depth + 1, box.kids); }
		else if (type === 'avc1' || type === 'mp4a') { box.kids = []; Parse(buf, at + head + (type === 'avc1' ? 78 : 28), at + size, depth + 1, box.kids); }
		at += size;
	}
	return out;
}
function Find(boxes, path) {   // path 'moov/trak/mdia' : first match at each step
	const parts = path.split('/');
	let level = boxes, box = null;
	for (const part of parts) { box = level.find((b) => b.type === part); if (!box) return null; level = box.kids; }
	return box;
}
function All(boxes, type, acc = []) { for (const b of boxes) { if (b.type === type) acc.push(b); All(b.kids, type, acc); } return acc; }
module.exports = { Parse, Find, All };
if (require.main === module) {
	const fs = require('fs');
	const buf = fs.readFileSync(process.argv[2]);
	const tree = Parse(buf, 0, buf.length, 0, []);
	const show = (bs) => { for (const b of bs) { console.log('  '.repeat(b.depth) + b.type + ' at ' + b.at + ' size ' + b.size); show(b.kids); } };
	show(tree);
}
