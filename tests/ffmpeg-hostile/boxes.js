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
const fs = require('fs');
const path = require('path');

// THE ONE FILE READ OF THIS TOOL (the box-tree dump below): the name it is given is taken as hostile text, so it is checked before anything is opened (the command line gives it only names from the folder's own listing, and this checks them again). It must be "out/<name>" or "source/<name>", the two folders beside this file,
// and the name must be plain (a letter or digit first, then A-Z a-z 0-9 . _ - only, and not a name Windows reads as a device): no "..", no absolute path, no third folder, no space or other letter. The file must be
// a plain file of at most 64 MB in a folder that is not a link, it is not a link itself, and it is opened with O_NOFOLLOW where the system has it, so a link made after the check is not opened either.
// Gives { bytes } or { refuse: words }.
const kMostDumpBytes = 64 * 1024 * 1024;
function ReadInside(root, argument) {
	if (typeof argument !== 'string' || argument === '') {
		return { refuse: 'give a file as out/<name> or source/<name>' };
	}
	const parts = argument.split('/');
	if (parts.length !== 2 || !(parts[0] === 'out' || parts[0] === 'source')) {
		return { refuse: 'the file must be out/<name> or source/<name>, beside this script (no other folder, no absolute path, no "..")' };
	}
	if (!/^[A-Za-z0-9][A-Za-z0-9._-]*$/.test(parts[1]) || /^(con|prn|aux|nul|com[0-9]|lpt[0-9])(\.|$)/i.test(parts[1])) {
		return { refuse: 'the name must begin with a letter or a digit and have only A-Z a-z 0-9 . _ - in it' };
	}
	const base = path.resolve(root);
	const folder = path.join(base, parts[0]);
	const full = path.join(folder, parts[1]);
	if (!full.startsWith(folder + path.sep) || !folder.startsWith(base + path.sep)) {
		return { refuse: 'the file is not inside the folder it belongs to' };
	}
	let s;
	try {
		const f = fs.lstatSync(folder);
		if (f.isSymbolicLink() || !f.isDirectory()) {
			return { refuse: parts[0] + ' is not a plain folder (a link is never followed)' };
		}
		s = fs.lstatSync(full);
	} catch (e) {
		return { refuse: 'there is no such file' };
	}
	if (s.isSymbolicLink() || !s.isFile()) {
		return { refuse: 'it is not a plain file (a link is never followed)' };
	}
	if (s.size > kMostDumpBytes) {
		return { refuse: 'it is bigger than 64 MB' };
	}
	let fd;
	try {
		fd = fs.openSync(full, fs.constants.O_RDONLY | (fs.constants.O_NOFOLLOW || 0));
	} catch (e) {
		return { refuse: 'it cannot be opened' };
	}
	try {
		const bytes = Buffer.alloc(s.size);
		let got = 0;
		while (got < bytes.length) {
			const n = fs.readSync(fd, bytes, got, bytes.length - got, null);
			if (n === 0) {
				break;
			}
			got += n;
		}
		return { bytes: bytes.subarray(0, got) };
	} finally {
		fs.closeSync(fd);
	}
}

module.exports = { Parse, Find, All, ReadInside };
if (require.main === module) {
	// THE COMMAND LINE: node boxes.js out|source [<file name>]. The folder is one of the two NAMES this file holds itself (the argument is only compared with them, and never made part of a path); the files are the
	// ones the folder's own listing gives, with plain names; a second word picks the one of them that is that name. Each is read by ReadInside, which checks it again.
	const which = process.argv[2];
	const folder = which === 'out' ? 'out' : which === 'source' ? 'source' : '';
	const wanted = process.argv[3];
	const refuse = (words) => { process.stderr.write('usage: node boxes.js out|source [file name]\nrefused: ' + words + '\n'); process.exitCode = 2; };
	if (process.argv.length < 3 || process.argv.length > 4 || folder === '') {
		refuse('the first word is out or source: the two folders beside this script');
	} else {
		let listed = [];
		try {
			listed = fs.readdirSync(path.join(__dirname, folder)).filter((n) => /^[A-Za-z0-9][A-Za-z0-9._-]*$/.test(n)).sort();
		} catch (e) {
			listed = [];
		}
		const names = wanted === undefined ? listed : listed.filter((n) => n === wanted);
		if (names.length === 0) {
			refuse('there is no such file in ' + folder + ' (the generator makes out/: node make-hostile-mp4.js)');
		}
		for (const name of names) {
			const read = ReadInside(__dirname, folder + '/' + name);
			if (read.refuse) {
				refuse(folder + '/' + name + ': ' + read.refuse);
				continue;
			}
			console.log('== ' + folder + '/' + name);
			const tree = Parse(read.bytes, 0, read.bytes.length, 0, []);
			const show = (bs) => { for (const b of bs) { console.log('  '.repeat(b.depth) + b.type + ' at ' + b.at + ' size ' + b.size); show(b.kids); } };
			show(tree);
		}
	}
}
