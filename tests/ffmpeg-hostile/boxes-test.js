// boxes-test.js: the test of boxes.js's one file read and of its command line (the box-tree dump). Written 2026-12-21 for AVP_OpenInteng's tests. AVP_OpenInteng's own code: see License.txt.
// The dump is run as "node boxes.js out|source [file name]": the folder is one of two names the script holds itself (the argument is only compared with them), the files are the ones the folder's own listing gives, and each is read by ReadInside, which reads only a plain file of "out/<name>" or "source/<name>" in the folder of boxes.js itself: a path that leaves the folder, an absolute path, a name with
// a dot first or a letter outside A-Z a-z 0-9 . _ -, a third folder, a link and anything that is not a plain file are refused in words BEFORE anything is opened. The clip beside it is the positive control.
//   node boxes-test.js        gives back 0 when every row held
'use strict';
const fs = require('fs');
const os = require('os');
const path = require('path');
const childProcess = require('child_process');
const boxes = require('./boxes.js');

let failed = 0;
function Check(good, what) { console.log((good ? '  ok  ' : '  FAIL  ') + what); failed += good ? 0 : 1; }

Check(typeof boxes.ReadInside === 'function', 'boxes.js has the one function that reads a file for the dump');

const temp = fs.mkdtempSync(path.join(os.tmpdir(), 'boxes-test-'));
fs.mkdirSync(temp + '/out');
fs.mkdirSync(temp + '/source');
fs.mkdirSync(temp + '/elsewhere');
fs.writeFileSync(temp + '/out/one.mp4', Buffer.from('....ftypisom'));
fs.writeFileSync(temp + '/source/two.mp4', Buffer.from('....ftypisom'));
fs.writeFileSync(temp + '/secret.txt', 'not for the dump');
fs.writeFileSync(temp + '/elsewhere/three.mp4', Buffer.from('....ftypisom'));

const refuses = (arg) => { const r = boxes.ReadInside(temp, arg); return !!(r && r.refuse && !r.bytes); };

Check(boxes.ReadInside(temp, 'out/one.mp4').bytes.length === 12 && boxes.ReadInside(temp, 'source/two.mp4').bytes.length === 12, 'a plain file of out/ and one of source/ are read (the positive control)');
Check(refuses('../secret.txt') && refuses('out/../secret.txt') && refuses('out/../../secret.txt'), 'a path with ".." is refused');
Check(refuses(temp + '/secret.txt') && refuses('/etc/hostname') && refuses('C:/Windows/win.ini') && refuses('\\\\server\\share\\x.mp4'), 'an absolute path is refused');
Check(refuses('elsewhere/three.mp4') && refuses('out/sub/one.mp4') && refuses('one.mp4') && refuses(''), 'another folder, a deeper path, a bare name and nothing are refused');
Check(refuses('out/.hidden') && refuses('out/..') && refuses('out/one.mp4 ') && refuses('out/on e.mp4') && refuses('out/one.mp4\0') && refuses('out/one;rm.mp4'), 'a name with a dot first or a letter outside A-Z a-z 0-9 . _ - is refused');
Check(refuses(undefined) && refuses(42) && refuses(null), 'an argument that is not text is refused');
fs.mkdirSync(temp + '/out/folder.mp4');
Check(refuses('out/folder.mp4') && refuses('out/missing.mp4'), 'a folder and a file that is not there are refused');
fs.writeFileSync(temp + '/out/big.mp4', Buffer.alloc(64 * 1024 * 1024 + 1));
Check(refuses('out/big.mp4'), 'a file past 64 MB is refused');
let linkedFile = false;
let linkedFolder = false;
try { fs.symlinkSync(temp + '/secret.txt', temp + '/out/link.mp4'); linkedFile = true; } catch (e) { console.log('  (no file link can be made here: that row is not run)'); }
if (linkedFile) {
	Check(refuses('out/link.mp4'), 'a file that is a link is refused');
}
try {
	fs.rmSync(temp + '/out', { recursive: true, force: true });
	fs.symlinkSync(temp + '/elsewhere', temp + '/out', 'junction');
	linkedFolder = true;
} catch (e) { console.log('  (no folder link can be made here: that row is not run)'); }
if (linkedFolder) {
	Check(refuses('out/three.mp4'), 'a folder that is a link is refused');
}

// the command line, as a person runs it: the folder is one of two names, the clip beside the script is dumped, and anything else says why and reads nothing
const tool = path.join(__dirname, 'boxes.js');
const run = (...args) => childProcess.spawnSync(process.execPath, [tool, ...args], { encoding: 'utf8' });
const good = run('source');
Check(good.status === 0 && /== source\/clip.mp4/.test(good.stdout) && /ftyp at 0/.test(good.stdout), '"source" dumps the clip beside the script (ftyp first)');
const one = run('source', 'clip.mp4');
Check(one.status === 0 && one.stdout === good.stdout, '"source clip.mp4" picks that one file and gives the same dump');
const evil = run('../../../README.md');
Check(evil.status === 2 && /refused/.test(evil.stderr) && evil.stdout === '', 'a path as the first word: exit 2, the words on standard error, nothing printed');
const evil2 = run('source', '../clip.mp4');
const evil3 = run('source', '/etc/hostname');
Check(evil2.status === 2 && evil3.status === 2 && evil2.stdout === '' && evil3.stdout === '', 'a file name that is not in the folder\x27s own listing (a path, ..): exit 2, nothing printed');
const none = run();
Check(none.status === 2 && /usage/.test(none.stderr), 'no word: the usage, exit 2');
const many = run('source', 'clip.mp4', 'extra');
Check(many.status === 2, 'a third word: refused');

fs.rmSync(temp, { recursive: true, force: true });
console.log(failed + ' failed');
process.exitCode = failed === 0 ? 0 : 1;
